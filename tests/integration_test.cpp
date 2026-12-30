#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "eureka_io.h"
#include "eureka_session.h"
#include "machine.h"
#include "com_link.h"
#include "md5.h"
#include "serial_socket.h"
#include "tcp_link.h"

namespace {

namespace fs = std::filesystem;

bool Contains(const std::vector<uint8_t>& data, const std::string& needle) {
  return std::search(data.begin(), data.end(), needle.begin(), needle.end()) !=
         data.end();
}

// Boots the machine once and hands back a copy of that state.  Every check
// that starts from a plain boot re-enters it instead of booting again, which
// is 8M instructions each.  CheckPcKeyboard is the exception and has to keep
// its own Reset -- see there.
std::unique_ptr<EurekaMachine> BootedSnapshot(EurekaMachine& machine) {
  machine.Reset();
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step()) break;
  auto snapshot = std::make_unique<EurekaMachine>();
  snapshot->CopyStateFrom(machine);
  return snapshot;
}

// Every key code the host keyboard can produce, pressed one at a time and
// checked against what the ROM made of it.  Nothing on the machine's ports
// carries a key code: it scans a twenty-key braille keyboard and works the
// code out at D4B0, so a row read from the wrong port or a press too short for
// the 75 Hz scan turns a cursor key into a braille letter with no error
// anywhere.  C638 is where the decoder leaves its answer (1D513).
bool CheckKeyboard(EurekaMachine& machine, const EurekaMachine& booted) {
  static const uint8_t kCodes[] = {
      0x81, 0x82, 0x84, 0x88,  // the four cursor keys
      0x85, 0x86, 0x89, 0x8a,  // home, end, page up, page down
      0x8b, 0x8c,              // insert, delete
      0x91, 0x92, 0x94, 0x98,  // the same with shift
      0xa1, 0xa2, 0xa4, 0xa8,  // with ALT, which is the space bar
      0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7,
      0xc8, 0xc9,              // F9 and F10, chords of space and braille dots
      0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9,
  };
  // Each key has to be pressed on a machine nothing else has touched, and
  // that is not caution for its own sake: these keys act.  Before the cursor
  // keys moved to port 8Ch they decoded as braille dots and the application
  // did what the dot meant -- left arrow was dot 3, which in the disk
  // directory is "leave the directory" (06d62c1).  One wrongly decoded key
  // therefore carried the machine somewhere the next key could not be decoded
  // at all, and a single fault came back as thirty-eight.  The isolation is
  // what keeps a regression readable.
  //
  // Getting it by rebooting cost 8M instructions per key, about 300M in all
  // and two thirds of the whole kbd run.  Re-entering one booted state does
  // the same thing: measured, all 38 keys decode identically either way.
  bool ok = true;
  for (uint8_t code : kCodes) {
    machine.CopyStateFrom(booted);
    machine.QueueKey(code);
    uint8_t seen = 0;
    for (int step = 0; step < 6'000'000 && seen != code; ++step) {
      if (!machine.Step() && machine.queued_keys() == 0) break;
      seen = machine.debug_peek(0xc638);
    }
    if (seen == code) continue;
    std::cout << "  klaves " << std::hex << static_cast<unsigned>(code)
              << " dekodovany ako " << static_cast<unsigned>(seen) << std::dec
              << "\n";
    ok = false;
  }
  return ok;
}

// Types a word on the braille dot keys and has the machine read it back.  The
// emulator sends only the six bits; the ROM does the translation (1D79C
// indexes table D7A0 with the row byte), so this checks the one thing the host
// can get wrong: the bit order, which runs in key order and not in dot number
// order.  Reading the line back afterwards is what proves the letters arrived
// as letters and in the right sequence.
//
// The first chord is shifted, which is why the word comes back capitalised.
// Shift is the keyboard's twentieth key and sits on row 8Ch, not beside the
// chord: the decoder reads it at 1D60C and sends the letter through D72D.  A
// host that presses only the dot row can never make a capital letter at all.
bool CheckBraille(EurekaMachine& machine, const EurekaMachine& booted) {
  static const uint8_t kAhoj[] = {
      0x04,  // dot 1       -> a
      0x16,  // dots 1,2,5  -> h
      0x15,  // dots 1,3,5  -> o
      0x1a,  // dots 2,4,5  -> j
  };
  machine.CopyStateFrom(booted);
  machine.QueueKey(0xd0);  // Shift+F1, the word processor
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  bool shifted = true;  // only the first chord, so the word comes back "Ahoj"
  for (uint8_t dots : kAhoj) {
    machine.PressBraille(dots, shifted);
    shifted = false;
    for (int step = 0; step < 8'000'000; ++step)
      if (!machine.Step() && machine.queued_keys() == 0) break;
  }
  machine.TakeSpeechInput();
  machine.QueueKey(0x85);  // Home, which speaks the line
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  const auto spoken = machine.TakeSpeechInput();
  if (Contains(spoken, "Ahoj")) return true;
  std::cout << "  braillovske akordy precitane ako \"";
  for (uint8_t byte : spoken)
    std::cout << (byte >= 0x20 && byte < 0x7f ? static_cast<char>(byte) : '.');
  std::cout << "\"\n";
  return false;
}

// Runs the machine a fixed budget of steps, enough for one HoldMembrane
// state to clear the debounce queue (kHoldTurnMs at a turning point) and for
// the ROM to scan and react to it.  Not "until quiet" the way diag_probe waits -- this is a
// model-level test, not a probe session, and a fixed budget keeps it fast.
void RunHeldState(EurekaMachine& machine) {
  for (int step = 0; step < 2'000'000; ++step) machine.Step();
}

// Whether the DAC moved since the last TakeAudio call.  Silence in this
// model is exactly zero, not a low hiss (RenderAudio's own coupling
// capacitor model settles a genuinely idle channel to nothing), so any
// nonzero sample is a real event -- matching what "zvuk" showed by hand
// while this bead's live-matrix layer was being measured (ea4-91z).
bool DacMoved(EurekaMachine& machine) {
  const auto samples = machine.TakeAudio();
  return std::any_of(samples.begin(), samples.end(),
                     [](int16_t sample) { return sample != 0; });
}

// Pins the owner's own two measurements of ea4-91z (HANDOFF, "Braillovská
// klávesnica"), driven through HoldMembrane rather than a finished
// PressBraille chord -- the entire point of the fix is that the ROM sees
// each state on the way up, not only the pattern the fingers end on.
//
// Case 1: hold dot 1 (the owner heard "a"), add dot 2 ("b"), add dot 4 ("f"),
// then let go of all three together.  Each addition has to produce a sound
// -- proof the ROM saw a new state, not proof of which letter, since the
// echo goes through .spchar and never reaches the transcript (HANDOFF
// section 3).
//
// Case 2: the same build-up, then let go of dot 4 alone while 1 and 2 stay
// down.  The matrix returns to a state already seen (dots 1 and 2), so
// nothing new is heard -- silence is as much the point here as sound was in
// case 1, the difference between "the ROM sees a change" and "the ROM sees a
// new dot".  What commits to the text once 1 and 2 also let go, measured
// here rather than assumed: the union of every dot reached during the one
// continuous press, "f" -- the same letter as case 1, not "b", which how
// this was first recalled by hand did not survive being pinned down with an
// instrument.  Released one at a time with a pause between each release in
// diag_probe's own measurement, "f" still came out no matter the order --
// see HANDOFF 6.18.
bool CheckChordBuilding(EurekaMachine& machine, const EurekaMachine& booted) {
  machine.CopyStateFrom(booted);
  machine.QueueKey(0xd0);  // Shift+F1, the word processor
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;

  bool ok = true;
  machine.TakeAudio();
  machine.HoldMembrane(hw::kBkbDot1, 0, 0);
  RunHeldState(machine);
  if (!DacMoved(machine)) {
    std::cout << "  bod 1 samotny nevyvolal ziadny zvuk\n";
    ok = false;
  }
  machine.HoldMembrane(hw::kBkbDot1 | hw::kBkbDot2, 0, 0);
  RunHeldState(machine);
  if (!DacMoved(machine)) {
    std::cout << "  pridanie bodu 2 nevyvolalo ziadny zvuk\n";
    ok = false;
  }
  machine.HoldMembrane(hw::kBkbDot1 | hw::kBkbDot2 | hw::kBkbDot4, 0, 0);
  RunHeldState(machine);
  if (!DacMoved(machine)) {
    std::cout << "  pridanie bodu 4 nevyvolalo ziadny zvuk\n";
    ok = false;
  }
  // Let go of dot 4 alone: back to a state already seen, so this must be
  // quiet.
  machine.HoldMembrane(hw::kBkbDot1 | hw::kBkbDot2, 0, 0);
  RunHeldState(machine);
  if (DacMoved(machine)) {
    std::cout << "  uvolnenie bodu 4 (1 a 2 drzane dalej) nemalo zniet\n";
    ok = false;
  }
  // Let go of the rest together.
  machine.HoldMembrane(0, 0, 0);
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;

  machine.TakeSpeechInput();
  machine.QueueKey(0x85);  // Home, which speaks the line back
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  const auto spoken = machine.TakeSpeechInput();
  if (!Contains(spoken, "f")) {
    std::cout << "  po akorde 1-2-4 s uvolnenym bodom 4 sa nenapisalo \"f\": \"";
    for (uint8_t byte : spoken)
      std::cout << (byte >= 0x20 && byte < 0x7f ? static_cast<char>(byte) : '.');
    std::cout << "\"\n";
    ok = false;
  }
  return ok;
}

// Runs the machine for `ms` milliseconds of guest time.
void RunMs(EurekaMachine& machine, uint32_t ms) {
  const uint64_t until =
      machine.cycles() + uint64_t{ms} * EurekaMachine::kCpuHz / 1000;
  while (machine.cycles() < until) machine.Step();
}

// Pins ea4-atx: chords typed the way fingers type, through HoldMembrane.  The
// fingers of each chord land 10 ms apart and lift 10 ms apart, the chord is
// held 60 ms and the next one starts 15 ms after the last finger lifted.  The
// ROM debounces by itself -- every change re-arms C61Eh with 3 (1D1FA) and
// the chord is decoded after three quiet ticks -- so the host must pass the
// states on the way through at once and keep only the peak and the trough
// long enough to be decoded.  Holding every state 40 ms instead made the ROM
// see each finger 40 ms after the previous one, and of q, l, p typed like
// this only "q" came through.
bool CheckFastChords(EurekaMachine& machine, const EurekaMachine& booted) {
  using namespace hw;
  static const std::vector<uint8_t> kChords[] = {
      {kBkbDot1, kBkbDot2, kBkbDot3, kBkbDot4, kBkbDot5},  // q
      {kBkbDot1, kBkbDot2, kBkbDot3},                      // l
      {kBkbDot1, kBkbDot2, kBkbDot3, kBkbDot4},            // p
  };
  machine.CopyStateFrom(booted);
  machine.QueueKey(0xd0);  // Shift+F1, the word processor
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;

  for (const auto& dots : kChords) {
    uint8_t held = 0;
    for (uint8_t dot : dots) {
      held |= dot;
      machine.HoldMembrane(held, 0, 0);
      RunMs(machine, 10);
    }
    RunMs(machine, 50);
    for (uint8_t dot : dots) {
      held &= static_cast<uint8_t>(~dot);
      machine.HoldMembrane(held, 0, 0);
      RunMs(machine, 10);
    }
    RunMs(machine, 5);
  }
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;

  machine.TakeSpeechInput();
  machine.QueueKey(0x85);  // Home, which speaks the line back
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  const auto spoken = machine.TakeSpeechInput();
  if (Contains(spoken, "qlp")) return true;
  std::cout << "  rychlo pisane akordy q l p precitane ako \"";
  for (uint8_t byte : spoken)
    std::cout << (byte >= 0x20 && byte < 0x7f ? static_cast<char>(byte) : '.');
  std::cout << "\"\n";
  return false;
}

// Runs the machine and collects every key code the ROM takes, in the order it
// takes them.  The codes land in the ROM's key ring, 32 two-byte entries at
// C67Bh with the write index at C67Ah; 1DCCC-1DCD8 advances the index and
// stores one, so by 1DCD9 the newest is in place.  Reading the ring there
// rather than C638 catches two chords taken between two looks, and a chord
// that never came.
class KeyRecorder {
 public:
  explicit KeyRecorder(EurekaMachine& machine) : machine_(machine) {}

  void RunMs(unsigned ms) {
    const uint64_t until = machine_.cycles() + EurekaMachine::kCpuHz / 1000 * ms;
    while (machine_.cycles() < until) {
      if (machine_.physical_pc() == 0x1dcd9) {
        // C67Ah already holds the index after the entry (1DCD3).
        const unsigned index = (machine_.debug_peek(0xc67a) - 1u) & 0x1f;
        const uint16_t at = static_cast<uint16_t>(0xc67b + 2 * index);
        codes_.push_back(static_cast<uint16_t>(machine_.debug_peek(at) << 8 |
                                               machine_.debug_peek(at + 1)));
      }
      // Switched off, the machine stops counting cycles, and this would spin.
      if (!machine_.Step()) break;
      if ((++steps_ & 0xfff) == 0) {
        machine_.TakeAudio();
        machine_.TakeSpeechInput();
        machine_.TakeConsoleOutput();
      }
    }
  }

  // Lays the dots of `mask` down one finger at a time, `apartMs` from each
  // other, lowest dot first or last, holds the whole chord `holdMs`, and lifts
  // the fingers in the opposite order, `liftApartMs` from each other.  This is
  // what the window sends: one HoldMembrane call per key message.
  void Fingers(uint8_t mask, unsigned apartMs, unsigned holdMs,
               unsigned liftApartMs, bool highFirst = false) {
    std::vector<uint8_t> dots;
    for (unsigned bit = 0; bit < 6; ++bit)
      if (mask & (1u << bit)) dots.push_back(static_cast<uint8_t>(1u << bit));
    if (highFirst) std::reverse(dots.begin(), dots.end());
    uint8_t down = 0;
    for (uint8_t dot : dots) {
      down |= dot;
      machine_.HoldMembrane(down, 0, 0);
      RunMs(apartMs);
    }
    RunMs(holdMs);
    std::reverse(dots.begin(), dots.end());
    for (uint8_t dot : dots) {
      down &= static_cast<uint8_t>(~dot);
      machine_.HoldMembrane(down, 0, 0);
      RunMs(liftApartMs);
    }
  }

  std::vector<uint16_t> Take() { return std::exchange(codes_, {}); }

 private:
  EurekaMachine& machine_;
  std::vector<uint16_t> codes_;
  uint64_t steps_ = 0;
};

void PrintCodes(const std::vector<uint16_t>& codes) {
  for (uint16_t code : codes) std::cout << ' ' << std::hex << code << std::dec;
}

// The breadth CheckFastChords leaves out: every one of the 63 dot patterns
// typed finger by finger, against the code the ROM gives the same dots pressed
// as one finished chord (PressBraille), and the cases where a turning point
// matters most -- the same chord over and over with no gap, a finger lifted
// out of the middle of a chord, and a long run of brisk typing.  The cases
// follow the regression set Jiří Zadražil measured ea4-atx on before it was
// fixed; on the 40 ms layer 359 of his 448 failed (HANDOFF 6.57).
bool CheckEveryChordAtSpeed(EurekaMachine& machine, const EurekaMachine& booted) {
  machine.CopyStateFrom(booted);
  machine.QueueKey(0xd0);  // Shift+F1, the word processor
  for (int step = 0; step < 8'000'000; ++step) machine.Step();
  auto editor = std::make_unique<EurekaMachine>();
  editor->CopyStateFrom(machine);
  KeyRecorder keys(machine);

  std::array<std::vector<uint16_t>, 64> expected;
  for (unsigned mask = 1; mask < 64; ++mask) {
    machine.CopyStateFrom(*editor);
    keys.Take();
    machine.PressBraille(static_cast<uint8_t>(mask));
    keys.RunMs(650);
    expected[mask] = keys.Take();
    // Five chords queue nothing on their own -- dot 5, dot 6, 4-6, 4-5-6 and
    // 3-4-5-6, measured: prefixes for computer braille, capitals, control
    // characters and numbers, which act on the chord after them (HANDOFF
    // 6.57) -- so "no code" is a valid answer to match too.
    if (expected[mask].size() > 1) {
      std::cout << "  hotovy akord " << std::hex << mask << std::dec
                << " dal viac kodov:";
      PrintCodes(expected[mask]);
      std::cout << "\n";
      return false;
    }
  }

  bool ok = true;
  const auto expect = [&](const std::vector<uint16_t>& want, const char* what,
                          unsigned mask) {
    const auto got = keys.Take();
    if (got == want) return;
    std::cout << "  " << what << " " << std::hex << mask << std::dec
              << ": cakane";
    PrintCodes(want);
    std::cout << ", prislo";
    PrintCodes(got);
    std::cout << "\n";
    ok = false;
  };

  // Every chord three ways: a tap with all fingers at once and no hold of its
  // own, fingers 5 ms apart held 25 ms, and high dot first 15 ms apart, all
  // lifted at once.
  for (unsigned mask = 1; mask < 64; ++mask) {
    const auto dots = static_cast<uint8_t>(mask);
    machine.CopyStateFrom(*editor);
    keys.Take();
    keys.Fingers(dots, 0, 0, 0);
    keys.RunMs(950);
    expect(expected[mask], "tuknutie", mask);
    machine.CopyStateFrom(*editor);
    keys.Fingers(dots, 5, 25, 5);
    keys.RunMs(950);
    expect(expected[mask], "prsty po 5 ms", mask);
    machine.CopyStateFrom(*editor);
    keys.Fingers(dots, 15, 50, 0, true);
    keys.RunMs(950);
    expect(expected[mask], "prsty po 15 ms", mask);
  }

  // The same chord twelve times with no gap: all keys up is the trough that
  // separates two characters, and lost, the twelve merge into fewer.
  for (unsigned mask : {0x3du, 0x3fu}) {
    machine.CopyStateFrom(*editor);
    keys.Take();
    for (int k = 0; k < 12; ++k)
      keys.Fingers(static_cast<uint8_t>(mask), 2, 25, 0, k % 2 != 0);
    keys.RunMs(2000);
    expect(std::vector<uint16_t>(12, expected[mask][0]), "12x za sebou", mask);
  }

  // CheckChordBuilding's 1-2-4 with dot 4 let go first, at speed: still the
  // union, "f", whatever the timing.
  const uint8_t f = hw::kBkbDot1 | hw::kBkbDot2 | hw::kBkbDot4;
  const uint8_t b = hw::kBkbDot1 | hw::kBkbDot2;
  for (unsigned apart : {0u, 10u})
    for (unsigned rest : {0u, 30u}) {
      machine.CopyStateFrom(*editor);
      keys.Take();
      machine.HoldMembrane(hw::kBkbDot1, 0, 0);
      keys.RunMs(apart);
      machine.HoldMembrane(b, 0, 0);
      keys.RunMs(apart);
      machine.HoldMembrane(f, 0, 0);
      keys.RunMs(30);
      machine.HoldMembrane(b, 0, 0);
      keys.RunMs(rest);
      machine.HoldMembrane(0, 0, 0);
      keys.RunMs(950);
      expect(expected[f], "1-2-4 a rychlo pusteny bod 4", f);
    }

  // Brisk typing: twenty chords, y and the six-dot in turn, fingers 10 ms
  // apart, held 60 ms, 80 ms between characters.  All twenty must arrive, in
  // order, and not long after the last finger: a queue that falls behind
  // shows here as typing still going on.
  machine.CopyStateFrom(*editor);
  keys.Take();
  std::vector<uint16_t> stream;
  for (int k = 0; k < 20; ++k) {
    const unsigned mask = k % 2 ? 0x3f : 0x3d;
    keys.Fingers(static_cast<uint8_t>(mask), 10, 60, 10, k % 2 != 0);
    keys.RunMs(80);
    stream.push_back(expected[mask][0]);
  }
  keys.RunMs(250);
  expect(stream, "plynule pisanie", 0x3d);
  return ok;
}

// Shift with the bare space bar is Escape, decided at 1D52F: the decoder finds
// no dots on row 89h, looks at row 8Ch bit 6 and emits 1Bh instead of a space.
// It is the only key code on this machine that needs two rows held at once, so
// it is also the sharpest check that the host presses shift as a key and not
// as a flag it keeps to itself.
bool CheckBrailleShiftSpace(EurekaMachine& machine,
                            const EurekaMachine& booted) {
  machine.CopyStateFrom(booted);
  machine.PressBraille(0x80, true);
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  const uint8_t seen = machine.debug_peek(0xc638);
  if (seen == 0x1b) return true;
  std::cout << "  shift plus medzernik dekodovany ako " << std::hex
            << static_cast<unsigned>(seen) << std::dec << ", nie 1B\n";
  return false;
}

// What SpeakUntilDone does with shift while the machine speaks.
enum class ShiftFinger { kNone, kHeld, kTapped };

// Says "where am I" and returns how many steps the utterance lasted, putting a
// finger on shift `after` steps into it.  C621h is FFh only while speech is
// playing -- armed at 002D5, cleared at 0055E -- so it is both the "is it
// speaking" flag and the value a new key press copies into spabrt (C620h) to
// stop it.  With pcKeyboard the question is asked on the PC keyboard, F10 being
// scan code 44h there, so the check covers a machine that is being typed on
// with it rather than on the membrane.
long SpeakUntilDone(EurekaMachine& machine, const EurekaMachine& booted,
                    ShiftFinger finger, long after, bool pcKeyboard = false) {
  machine.CopyStateFrom(booted);
  if (pcKeyboard) {
    machine.QueueScanCode(0x44);
    machine.QueueScanCode(0xc4);
  } else {
    machine.QueueKey(0xc9);  // F10, "where am I"
  }
  bool armed = false;
  for (long step = 0; step < 6'000'000 && !armed; ++step) {
    machine.Step();
    armed = machine.debug_peek(0xc621) == 0xff;
  }
  if (!armed) {
    std::cout << "  rec sa vobec nerozbehla\n";
    return -1;
  }
  for (long step = 0; step < 8'000'000; ++step) {
    machine.Step();
    if (step == after && finger == ShiftFinger::kHeld) machine.HoldShift(true);
    if (step == after && finger == ShiftFinger::kTapped) machine.TapShift();
    if (machine.debug_peek(0xc621) != 0xff) {
      machine.HoldShift(false);
      return step;
    }
  }
  machine.HoldShift(false);
  std::cout << "  rec neskoncila do 8M krokov\n";
  return -1;
}

// Pressing shift on its own stops speech, which is how continuous reading in
// the word processor has always been paused; SYSJUMPS.11 names that use of
// spabrt outright.  Nothing here is a translation of ours: the sample loop at
// 0063D compares the three rows against their shadows on every DAC sample and
// aborts on any bit the shadow lacks, so this only checks that the host holds
// shift as a key.  It cannot be faked by a chord -- a chord's shift arrives
// together with dots the shadow is about to learn anyway.
bool CheckBrailleShiftStopsSpeech(EurekaMachine& machine,
                                  const EurekaMachine& booted) {
  const long full = SpeakUntilDone(machine, booted, ShiftFinger::kNone, 0);
  if (full <= 0) return false;
  const long cut =
      SpeakUntilDone(machine, booted, ShiftFinger::kHeld, full / 4);
  if (cut <= 0) return false;
  // Generous on purpose: the point is that speech stopped early, not where.
  if (cut < full / 2) return true;
  std::cout << "  shift rec nezastavil: cela " << full << " krokov, so shiftom "
            << cut << "\n";
  return false;
}

// The emulator's tap on Ctrl: shift pressed for a moment and let go by itself
// (TapShift, HANDOFF 6.35).  It has to stop speech on both keyboards -- the PC
// keyboard above all, which has no key of its own that does only that -- and
// it has to end.  A shift left down would be silent: nothing would say so
// until the next bare space bar came out as Escape (1D52F) and every letter as
// a capital, and that is what the second half looks at.
bool CheckShiftTap(EurekaMachine& machine, const EurekaMachine& booted) {
  bool ok = true;
  for (const bool pcKeyboard : {false, true}) {
    const long full = SpeakUntilDone(machine, booted, ShiftFinger::kNone, 0,
                                     pcKeyboard);
    if (full <= 0) return false;
    const long cut = SpeakUntilDone(machine, booted, ShiftFinger::kTapped,
                                    full / 4, pcKeyboard);
    if (cut <= 0) return false;
    if (cut >= full / 2) {
      std::cout << "  tuknutie na shift rec nezastavilo"
                << (pcKeyboard ? " (externa klavesnica)" : "") << ": cela "
                << full << " krokov, s tuknutim " << cut << "\n";
      ok = false;
    }
  }
  machine.CopyStateFrom(booted);
  machine.TapShift();
  const uint64_t until = machine.cycles() + EurekaMachine::kCpuHz / 2;
  while (machine.cycles() < until) machine.Step();
  machine.PressBraille(0x80);  // the bare space bar
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  // Only Escape is asked about.  A bare space bar leaves C638h at 00 here, so
  // there is no "right" value to expect -- but a shift still down makes it
  // 1Bh, exactly as CheckBrailleShiftSpace measures, and that is the failure
  // this is for.  Checked by making the tap last two seconds: it rang.
  const uint8_t seen = machine.debug_peek(0xc638);
  if (seen == 0x1b) {
    std::cout << "  medzernik pol sekundy po tuknuti dekodovany ako Escape"
                 " -- shift zostal dole\n";
    ok = false;
  }
  return ok;
}

// A quick tap of F10 the way the window sends F9-F11 in braille mode: queued
// as one finished chord and released at once (ReleaseKey), so the press is
// cut to kMinPressMs.  The ROM takes a state only after four ticks of the
// 75 Hz heartbeat, up to 53.3 ms depending on phase; at 40 ms every one of
// these taps was lost (ea4-rwq, HANDOFF 6.57).  Twenty phases across 13.3 ms,
// each from the Main Menu, where F10 is decoded at C638 (1D513).
bool CheckQuickTap(EurekaMachine& machine, const EurekaMachine& booted) {
  constexpr uint8_t kF10 = 0xc9;
  constexpr uint64_t kPerMs = EurekaMachine::kCpuHz / 1000;
  unsigned lost = 0;
  for (unsigned phase = 0; phase < 20; ++phase) {
    machine.CopyStateFrom(booted);
    uint64_t until = machine.cycles() + phase * kPerMs * 2 / 3;
    while (machine.cycles() < until) machine.Step();
    machine.QueueKey(kF10);
    until = machine.cycles() + kPerMs;
    while (machine.cycles() < until) machine.Step();
    machine.ReleaseKey(kF10);
    bool taken = false;
    for (int step = 0; step < 6'000'000 && !taken; ++step) {
      machine.Step();
      taken = machine.debug_peek(0xc638) == kF10;
    }
    lost += !taken;
  }
  if (lost == 0) return true;
  std::cout << "  rychle tuknutie F10 sa stratilo v " << lost
            << " fazach z 20\n";
  return false;
}

// Types the same word on the optional IBM PC keyboard.  The emulator sends
// nothing but XT scan codes down the serial port; the ROM's own tables (DF05
// and its shifted and AltGr siblings) decide what letters they are, and its
// own table maps the PC's function keys and arrows onto Eureka key codes.  So
// this checks the wire and the interrupt path -- CNTR, TRDR, vector C18C ->
// CD62 -> DD2E -- not a translation of ours.
bool CheckPcKeyboard(EurekaMachine& machine) {
  // The layout the ROM expects is Czech QWERTZ, so these are the positions of
  // a, h, o, j on it; 47h is Home, which speaks the line back.
  static const uint8_t kAhoj[] = {0x1e, 0x23, 0x18, 0x24};
  // This is the one check that cannot re-enter the shared booted state: its
  // boot is the thing under test.  The two break codes below have to be
  // waiting before the first instruction runs, and by the time a snapshot
  // exists the ROM has long since decided whether a keyboard is there.
  machine.Reset();
  // Two break codes before the machine has run one instruction, which is what
  // really happens: the Enter that launched the emulator and the Escape before
  // it are released into a window that is already listening.  They must not
  // survive the ROM's Reset command -- when they did, the ROM read 9Ch instead
  // of the AAh, decided no keyboard was there and never listened again.
  machine.QueueScanCode(0x9c);
  machine.QueueScanCode(0x81);
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step()) break;
  machine.QueueKey(0xd0);  // Shift+F1, the word processor
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  for (uint8_t code : kAhoj) {
    machine.QueueScanCode(code);
    for (int step = 0; step < 4'000'000; ++step)
      if (!machine.Step() && machine.queued_keys() == 0) break;
    machine.QueueScanCode(static_cast<uint8_t>(code | 0x80));
    for (int step = 0; step < 4'000'000; ++step)
      if (!machine.Step() && machine.queued_keys() == 0) break;
  }
  machine.TakeSpeechInput();
  // Home the way a PC keyboard really sends it: E0 first, because the key is
  // an extended one.  The bare 47h works too and hid a bug for a while -- the
  // second byte of every extended key was being eaten, so letters typed fine
  // and not one arrow ever moved the cursor.
  machine.QueueScanCode(0xe0);
  machine.QueueScanCode(0x47);
  machine.QueueScanCode(0xe0);
  machine.QueueScanCode(0xc7);
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  const auto spoken = machine.TakeSpeechInput();
  if (Contains(spoken, "ahoj")) return true;
  std::cout << "  scan kody precitane ako \"";
  for (uint8_t byte : spoken)
    std::cout << (byte >= 0x20 && byte < 0x7f ? static_cast<char>(byte) : '.');
  std::cout << "\"\n";
  return false;
}

// AltGr, pressed and let go, must leave nothing behind.  The right Alt is the
// one modifier on this keyboard that lives behind an E0 prefix (DFD6 lists 38h
// and B8h, and 1DD48 only looks there when the previous byte was E0), so a
// break sent without that prefix clears the *left* Alt bit in C670h and leaves
// the right one set for good -- after which the machine reads every key
// through the AltGr table.  Windows makes that easy to do by accident: it
// reports ENHANCED_KEY on the AltGr press and not on its release.
//
// Typed here in BASIC, which echoes: AltGr with the "2" key of the Czech
// layout is '@', and the same key on its own is 'ě' (88h in Kamenicky).  So a
// stuck AltGr shows up as a second '@' where the letter should be.
bool CheckAltGr(EurekaMachine& machine, const EurekaMachine& booted) {
  machine.CopyStateFrom(booted);
  machine.QueueKey(0xc5);  // F6, Eureka BASIC
  for (int step = 0; step < 12'000'000; ++step) machine.Step();
  machine.TakeConsoleOutput();

  for (uint8_t code : {0xe0, 0x38, 0x03, 0x83, 0xe0, 0xb8})
    machine.QueueScanCode(code);
  for (int step = 0; step < 12'000'000; ++step) machine.Step();
  for (uint8_t code : {0x03, 0x83}) machine.QueueScanCode(code);
  for (int step = 0; step < 12'000'000; ++step) machine.Step();

  const auto echoed = machine.TakeConsoleOutput();
  if (echoed.size() == 2 && echoed[0] == 0x40 && echoed[1] == 0x88) return true;
  std::cout << "  po AltGr a nasledujucom klavese prislo";
  for (uint8_t byte : echoed)
    std::cout << " " << std::hex << static_cast<unsigned>(byte) << std::dec;
  std::cout << ", cakalo sa 40 88\n";
  return false;
}

// The four cursor keys at once (8Fh, k_udlr) are the Eureka's off switch, and
// the inactivity timeout takes the same road.  Both end at a single instruction
// -- IN A,(B8h) at 1D144 -- so the whole thing is checked here from the outside:
// the machine says "konec", stops executing, and leaves FFh in C45Ah, the
// marker its own boot code reads at 180CB to put itself back to sleep when an
// alarm wakes it -- not, as this said until 6 Sep 2026, to resume instead of
// initialise (HANDOFF 6.15).  The byte checked here is the same either way.
// Without this the strobe can go back to being a no-op and nothing would say
// so: an emulator that ignores it just spins in the two instructions after it,
// with interrupts off, which is silence and looks like any other hang.
// What the machine looked like the moment it switched itself off, for the
// mode's summary line.  The check goes on to switch it back on warm and then
// cold, so asking the machine afterwards would report the last start instead.
struct PowerOffState {
  bool off = false;
  uint8_t marker = 0;
};

bool CheckPowerOff(EurekaMachine& machine, PowerOffState& seen) {
  machine.Reset();
  const uint64_t kQuiet = EurekaMachine::kCpuHz / 2;
  uint64_t lastOut = EurekaMachine::kCpuHz * 3;
  bool pressed = false;
  std::vector<uint8_t> spoken;
  for (uint64_t step = 0; step < 40'000'000; ++step) {
    if (!machine.TakeConsoleOutput().empty()) lastOut = machine.cycles();
    const auto said = machine.TakeSpeechInput();
    spoken.insert(spoken.end(), said.begin(), said.end());
    if (!pressed && machine.cycles() > lastOut + kQuiet) {
      // The same call the emulator's "Vypnúť Eureku" command makes, so this
      // test covers the host's path and not just the machine's.
      machine.PressPowerOffChord();
      pressed = true;
    }
    if (!machine.Step()) break;
  }
  const auto said = machine.TakeSpeechInput();
  spoken.insert(spoken.end(), said.begin(), said.end());

  seen.off = machine.powered_off();
  seen.marker = machine.power_down_marker();

  bool ok = true;
  if (!pressed) {
    std::cout << "  stroj sa neustalil, klaves sa vobec nestlacil\n";
    ok = false;
  }
  if (!Contains(spoken, "konec")) {
    std::cout << "  nepovedal \"konec\"\n";
    ok = false;
  }
  if (!machine.powered_off()) {
    std::cout << "  stroj bezi dalej, pwr_stb sa neozval\n";
    ok = false;
  }
  if (machine.power_down_marker() != 0xff) {
    std::cout << "  C45Ah je " << std::hex
              << static_cast<unsigned>(machine.power_down_marker())
              << " namiesto ff\n" << std::dec;
    ok = false;
  }
  // The counters must be frozen: everything that drives this machine loops on
  // them, so a Step() that still burned a cycle would turn every such loop into
  // a spin instead of an end.
  const uint64_t cycles = machine.cycles();
  for (int step = 0; step < 1000; ++step) machine.Step();
  if (machine.cycles() != cycles) {
    std::cout << "  vypnuty stroj este tika\n";
    ok = false;
  }

  // Runs a start out and hands back everything the machine said on the way.
  const auto boot = [&machine] {
    uint64_t lastOut = machine.cycles() + EurekaMachine::kCpuHz * 3;
    std::vector<uint8_t> said;
    for (uint64_t step = 0; step < 40'000'000; ++step) {
      if (!machine.TakeConsoleOutput().empty()) lastOut = machine.cycles();
      const auto heard = machine.TakeSpeechInput();
      said.insert(said.end(), heard.begin(), heard.end());
      if (machine.cycles() > lastOut + kQuiet) break;
      if (!machine.Step()) break;
    }
    return said;
  };

  // Switching on again, warm.  RAM, the clock chip's eight bytes and the cycle
  // counter survive it, so the boot code finds magic 55AAh still at C45Bh,
  // skips the wipe of the permanent data at 1805E and comes up without saying
  // "inicializace eureky".  That line is the whole observable: it is the one
  // thing the firmware says when the user's state has been thrown away, so a
  // warm start that quietly turned into a cold one would be caught here and
  // nowhere else.  Measured 9 Sep 2026 with diag_probe's vypni/zapni tokens.
  machine.PowerOn();
  if (Contains(boot(), "inicializace")) {
    std::cout << "  teple zapnutie zmazalo RAM, povedalo \"inicializace\"\n";
    ok = false;
  }
  if (machine.powered_off()) {
    std::cout << "  po teplom zapnuti stroj nebezi\n";
    ok = false;
  }
  // The contrast, without which the check above would also pass on a machine
  // that never came up at all.
  machine.Reset();
  if (!Contains(boot(), "inicializace")) {
    std::cout << "  studeny start nepovedal \"inicializace\"\n";
    ok = false;
  }
  return ok;
}

// Defined below with the other typing helpers; CheckSnapshot arms an alarm the
// same way CheckAlarm does, and that code sits further down the file.
void Grind(EurekaMachine& machine, uint64_t instructions);
void TypeScan(EurekaMachine& machine, uint8_t code);
void TypeDigit(EurekaMachine& machine, int value);

// The RAM snapshot at the machine level.  SaveSnapshot writes RAM, the clock
// chip's eight bytes and an MD5 of the ROM to a file; a fresh machine loads it
// and PowerOn() comes up where the first one stopped instead of saying
// "inicializace eureky".  main.cpp only wires these two calls into start-up
// and exit -- the contract they keep is here.  HANDOFF 6.15.
bool CheckSnapshot(EurekaMachine& source, const wchar_t* romPath,
                   const wchar_t* diskPath) {
  bool ok = true;

  // The hash the ROM fingerprint rides on.  A broken MD5 would not fail any
  // round trip -- both sides compute it the same wrong way -- so it is pinned
  // here against RFC 1321 instead.
  const auto hex = [](const std::array<uint8_t, 16>& d) {
    std::string s;
    for (uint8_t b : d) {
      const char* k = "0123456789abcdef";
      s += k[b >> 4];
      s += k[b & 15];
    }
    return s;
  };
  if (hex(Md5("", 0)) != "d41d8cd98f00b204e9800998ecf8427e" ||
      hex(Md5("abc", 3)) != "900150983cd24fb0d6963f7d28e17f72") {
    std::cout << "  md5 nesedi s RFC 1321\n";
    ok = false;
  }

  std::error_code ec;
  const fs::path dir = fs::temp_directory_path(ec);
  const fs::path file = dir / L"ea4_snimka.bin";
  const fs::path echo = dir / L"ea4_snimka_echo.bin";
  const fs::path badMagic = dir / L"ea4_snimka_zle.bin";
  const fs::path badRom = dir / L"ea4_snimka_rom.bin";
  const fs::path missing = dir / L"ea4_snimka_niet.bin";
  for (const fs::path& p : {file, echo, badMagic, badRom, missing})
    fs::remove(p, ec);

  // Cold boot, then arm an alarm so rtcRam_ carries something: it is the one
  // part of the snapshot that is not in memory_, and only zeros travelling
  // would not prove it moves.  This is the first half of CheckAlarm, stopping
  // before the alarm fires.
  source.Reset();
  Grind(source, 12'000'000);
  source.QueueKey(0xc1);   // F2, clock and calendar
  Grind(source, 8'000'000);
  source.QueueKey(0xd2);   // Shift+F3, "vlož čas buzení"
  Grind(source, 8'000'000);
  const std::time_t target = std::time(nullptr) + 120;
  std::tm local{};
  localtime_s(&local, &target);
  if (local.tm_hour >= 10) TypeDigit(source, local.tm_hour / 10);
  TypeDigit(source, local.tm_hour % 10);
  TypeScan(source, 0x39);  // space between the two numbers
  TypeDigit(source, local.tm_min / 10);
  TypeDigit(source, local.tm_min % 10);
  Grind(source, 8'000'000);
  TypeScan(source, 0x1c);  // Enter
  Grind(source, 20'000'000);

  std::array<uint8_t, 8> armed{};
  for (unsigned i = 0; i < 8; ++i) armed[i] = source.debug_rtc_ram(i);
  if (armed[1] == 0 && armed[2] == 0) {
    std::cout << "  budik sa nenastavil, rtcRam by v snimke bola sama nula\n";
    ok = false;
  }

  std::wstring err;
  if (!source.SaveSnapshot(file, err)) {
    std::wcout << L"  SaveSnapshot zlyhal: " << err << L"\n";
    return false;
  }
  if (!fs::exists(file, ec) ||
      fs::file_size(file, ec) <= EurekaMachine::kRamSnapshotBytes) {
    std::cout << "  snimka nie je vacsia nez samotna RAM\n";
    ok = false;
  }

  // A fresh machine loads it back.  On the heap: EurekaMachine is half a
  // megabyte of RAM array and two of them would overflow the stack.
  auto restoredHolder = std::make_unique<EurekaMachine>();
  EurekaMachine& restored = *restoredHolder;
  if (!restored.LoadRom(romPath, err) || !restored.MountDisk(diskPath, err)) {
    std::wcout << L"  druhy stroj sa nezostavil: " << err << L"\n";
    return false;
  }
  if (restored.LoadSnapshot(file, err) !=
      EurekaMachine::SnapshotResult::kOk) {
    std::wcout << L"  LoadSnapshot nevratil kOk: " << err << L"\n";
    return false;
  }
  for (unsigned i = 0; i < 8; ++i)
    if (restored.debug_rtc_ram(i) != armed[i]) {
      std::cout << "  rtcRam[" << i << "] sa neprenieslo\n";
      ok = false;
    }

  // Every byte the snapshot carries, checked without depending on the MMU
  // state: a second save from the restored machine has to reproduce the file
  // exactly -- same ROM MD5, same clock bytes, same RAM.
  if (!restored.SaveSnapshot(echo, err)) {
    std::wcout << L"  druhy SaveSnapshot zlyhal: " << err << L"\n";
    return false;
  }
  {
    std::ifstream a(file, std::ios::binary);
    std::ifstream b(echo, std::ios::binary);
    const std::vector<char> ba((std::istreambuf_iterator<char>(a)),
                               std::istreambuf_iterator<char>());
    const std::vector<char> bb((std::istreambuf_iterator<char>(b)),
                               std::istreambuf_iterator<char>());
    if (ba != bb) {
      std::cout << "  snimka sa po nacitani a znovuulozeni zmenila\n";
      ok = false;
    }
  }

  // Functional resume: PowerOn on the restored RAM must skip "inicializace",
  // the one thing the firmware says when the user's state is gone.  The
  // contrast is a cold Reset on the same machine, which must say it.
  const auto bootOut = [](EurekaMachine& m) {
    std::vector<uint8_t> said;
    uint64_t lastOut = m.cycles() + EurekaMachine::kCpuHz * 3;
    for (uint64_t step = 0; step < 40'000'000; ++step) {
      m.TakeConsoleOutput();
      const auto heard = m.TakeSpeechInput();
      said.insert(said.end(), heard.begin(), heard.end());
      if (m.cycles() > lastOut + EurekaMachine::kCpuHz / 2) break;
      if (!m.Step()) break;
    }
    return said;
  };
  restored.PowerOn();
  if (Contains(bootOut(restored), "inicializace")) {
    std::cout << "  obnovena RAM aj tak povedala \"inicializace\"\n";
    ok = false;
  }
  if (restored.powered_off()) {
    std::cout << "  obnoveny stroj po PowerOn nebezi\n";
    ok = false;
  }
  restored.Reset();
  if (!Contains(bootOut(restored), "inicializace")) {
    std::cout << "  studeny start druheho stroja nepovedal \"inicializace\"\n";
    ok = false;
  }

  // The three refusals.  A missing file is a first run; a short or
  // wrong-magic file is corruption; a good file whose ROM MD5 has been
  // altered is a snapshot from another firmware.
  auto probeHolder = std::make_unique<EurekaMachine>();
  EurekaMachine& probe = *probeHolder;
  if (!probe.LoadRom(romPath, err)) return false;
  if (probe.LoadSnapshot(missing, err) !=
      EurekaMachine::SnapshotResult::kMissing) {
    std::cout << "  chybajuci subor nevratil kMissing\n";
    ok = false;
  }
  { std::ofstream(badMagic, std::ios::binary) << "toto nie je snimka"; }
  if (probe.LoadSnapshot(badMagic, err) !=
      EurekaMachine::SnapshotResult::kCorrupt) {
    std::cout << "  poskodeny subor nevratil kCorrupt\n";
    ok = false;
  }
  {
    std::ifstream in(file, std::ios::binary);
    std::vector<char> bytes((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());
    bytes.at(8) ^= 0xff;  // first byte of the ROM MD5 in the header
    std::ofstream(badRom, std::ios::binary)
        .write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  }
  if (probe.LoadSnapshot(badRom, err) !=
      EurekaMachine::SnapshotResult::kRomMismatch) {
    std::cout << "  cudzia ROM nevratila kRomMismatch\n";
    ok = false;
  }

  for (const fs::path& p : {file, echo, badMagic, badRom}) fs::remove(p, ec);
  return ok;
}

uint8_t PeekPhysical(EurekaMachine& machine, uint32_t physical);
void PokePhysical(EurekaMachine& machine, uint32_t physical, uint8_t value);

// The extra RAM module across power-off (HANDOFF 6.51).  Its contents go to a
// file of their own, and the main snapshot has to stay exactly what versions
// without the module read: same magic, same size.  That is the check which
// holds the promise that fitting the module harms nothing older.  Then the
// module round-trips, a snapshot without its file loads into a fitted machine
// with the module empty, a machine without the module ignores the file, and a
// damaged file is refused without touching the module.
bool CheckExtraRamSnapshot(const wchar_t* romPath) {
  bool ok = true;
  auto expect = [&](bool good, const char* what) {
    if (!good) {
      std::cout << "  banka4: " << what << "\n";
      ok = false;
    }
  };
  std::error_code ec;
  const fs::path dir = fs::temp_directory_path(ec);
  const fs::path file = dir / L"ea4_snimka_b4.bin";
  const fs::path extra = dir / L"ea4_snimka_b4_modul.bin";
  const fs::path missing = dir / L"ea4_snimka_b4_niet.bin";
  const fs::path damaged = dir / L"ea4_snimka_b4_zle.bin";
  for (const fs::path& p : {file, extra, missing, damaged}) fs::remove(p, ec);

  std::wstring err;
  auto fresh = [&](bool fitted) {
    auto machine = std::make_unique<EurekaMachine>();
    if (!machine->LoadRom(romPath, err)) return std::unique_ptr<EurekaMachine>{};
    machine->SetExtraRam(fitted);
    // Wires the CPU to the machine, which PokePhysical's port writes need.
    // Unlike Reset it leaves memory_ alone, so the loads below still land.
    machine->PowerOn();
    return machine;
  };
  constexpr uint32_t kFirst = 0x40000, kMiddle = 0x48123, kLast = 0x4ffff;
  constexpr uint32_t kStandard = 0x70123;

  auto source = fresh(true);
  if (!source) {
    std::wcout << L"  banka4: stroj sa nezostavil: " << err << L"\n";
    return false;
  }
  PokePhysical(*source, kFirst, 0x11);
  PokePhysical(*source, kMiddle, 0x22);
  PokePhysical(*source, kLast, 0x33);
  PokePhysical(*source, kStandard, 0x44);
  if (!source->SaveSnapshot(file, err) ||
      !source->SaveExtraRamSnapshot(extra, err)) {
    std::wcout << L"  banka4: ulozenie zlyhalo: " << err << L"\n";
    return false;
  }

  {
    std::ifstream in(file, std::ios::binary);
    const std::vector<char> bytes((std::istreambuf_iterator<char>(in)),
                                  std::istreambuf_iterator<char>());
    expect(bytes.size() == 8 + 16 + 8 + EurekaMachine::kRamSnapshotBytes &&
               std::string(bytes.data(), 8) == "EA4RAM01",
           "pamat.bin s modulom nie je to, co cita starsia verzia");
  }

  auto restored = fresh(true);
  expect(restored->LoadSnapshot(file, err) == EurekaMachine::SnapshotResult::kOk,
         "snimka s modulom sa nenacitala");
  expect(restored->LoadExtraRamSnapshot(extra, err) ==
             EurekaMachine::SnapshotResult::kOk,
         "subor modulu sa nenacital");
  expect(PeekPhysical(*restored, kFirst) == 0x11 &&
             PeekPhysical(*restored, kMiddle) == 0x22 &&
             PeekPhysical(*restored, kLast) == 0x33,
         "obsah modulu neprezil ulozenie a nacitanie");
  expect(PeekPhysical(*restored, kMiddle + 0x20000) == 0x22,
         "obnoveny modul nie je vidiet na 6xxxxh");
  expect(PeekPhysical(*restored, kStandard) == 0x44,
         "standardna RAM neprezila vedla modulu");

  auto noFile = fresh(true);
  expect(noFile->LoadSnapshot(file, err) == EurekaMachine::SnapshotResult::kOk &&
             noFile->LoadExtraRamSnapshot(missing, err) ==
                 EurekaMachine::SnapshotResult::kMissing,
         "bez suboru modulu nevratil kOk a kMissing");
  expect(PeekPhysical(*noFile, kMiddle) == 0, "modul bez suboru nie je prazdny");

  auto withoutModule = fresh(false);
  expect(withoutModule->LoadSnapshot(file, err) ==
             EurekaMachine::SnapshotResult::kOk,
         "stroj bez modulu snimku nenacital");
  expect(withoutModule->LoadExtraRamSnapshot(extra, err) ==
                 EurekaMachine::SnapshotResult::kMissing &&
             PeekPhysical(*withoutModule, kMiddle) == 0,
         "stroj bez modulu cital subor modulu");

  { std::ofstream(damaged, std::ios::binary) << "toto nie je modul"; }
  auto broken = fresh(true);
  expect(broken->LoadExtraRamSnapshot(damaged, err) ==
                 EurekaMachine::SnapshotResult::kCorrupt &&
             PeekPhysical(*broken, kMiddle) == 0,
         "poskodeny subor modulu nevratil kCorrupt");

  for (const fs::path& p : {file, extra, missing, damaged}) fs::remove(p, ec);
  return ok;
}

// The output has to settle to silence once the machine stops talking, whatever
// the DAC is left holding.  It holds its last written value for as long as
// nothing writes it again, and after an utterance that is wherever the final
// sample happened to land -- so without the coupling capacitor modelled the
// stream carries a standing DC offset, and every interruption of it steps
// between that offset and zero.  Those steps are audible as clicking, which is
// the one kind of bug this machine cannot report: it is all sound.
//
// The check is worth nothing if every application happens to leave the DAC at
// mid scale, so that is reported rather than assumed.
bool CheckSettlesToSilence(EurekaMachine& machine) {
  // The recorder, the calculator, BASIC and "where am I": four different exits
  // from the speech engine, which is what varies the resting value.
  static const uint8_t kApps[] = {0xc0, 0xc2, 0xc5, 0xc9};
  const uint64_t kQuiet = EurekaMachine::kCpuHz / 2;
  bool ok = true;
  bool exercised = false;

  for (uint8_t app : kApps) {
    machine.Reset();
    uint64_t lastOut = EurekaMachine::kCpuHz * 3;
    bool pressed = false;
    for (uint64_t step = 0; step < 40'000'000; ++step) {
      if (!machine.TakeConsoleOutput().empty()) lastOut = machine.cycles();
      if (machine.cycles() > lastOut + kQuiet) {
        if (pressed) break;
        machine.QueueKey(app);
        pressed = true;
        lastOut = machine.cycles();
      }
      if (!machine.Step()) break;
    }
    // Console output stops well before the speech engine does -- the text goes
    // out in one go and is then rendered sample by sample -- so give the
    // announcement time to finish before looking at what is left behind.
    const uint64_t spoken = machine.cycles() + EurekaMachine::kCpuHz * 9;
    while (machine.cycles() < spoken && machine.Step()) {}
    machine.TakeAudio();

    // A second of guest time with nobody speaking: far longer than the filter's
    // 5.3 ms time constant, so anything still there is standing, not decaying.
    const uint64_t until = machine.cycles() + EurekaMachine::kCpuHz;
    while (machine.cycles() < until && machine.Step()) {}
    const auto tail = machine.TakeAudio();
    const uint8_t resting = machine.debug_io(0x88);
    if (resting != 0x80) exercised = true;

    int16_t worst = 0;
    for (std::size_t i = tail.size() / 2; i < tail.size(); ++i)
      if (std::abs(tail[i]) > std::abs(worst)) worst = tail[i];
    // One LSB of the DAC is 256 here, so 64 is a quarter of the smallest step
    // the hardware can make: comfortably below anything audible, and far below
    // the offsets measured without the filter (up to -4352).
    if (std::abs(worst) > 64) {
      std::cout << "  po klavese " << std::hex << static_cast<unsigned>(app)
                << std::dec << " zostava vychylka " << worst << " (DAC "
                << static_cast<unsigned>(resting) << ")\n";
      ok = false;
    }
  }
  if (!exercised) {
    std::cout << "  ziadna aplikacia nenechala DAC mimo stredu, test nic "
                 "neoveril\n";
    ok = false;
  }
  return ok;
}

// The DAC answers on all of 88h-8Fh, not on 88h alone (eureka_io.h,
// DecodedPort).  The EUROU demo writes its samples to 8Ch, and a model that
// ignored that played the whole demo as silence -- which nothing here noticed,
// because the ROM itself only ever writes 88h.
//
// Each alias gets a full-scale step after a second of quiet, and has to be
// heard.  A step on 8Fh with the filter and coupling capacitor in the way is
// still thousands of units, so "any nonzero sample" is not a lenient bar.
// A bare core with eight bytes of memory and a port that only remembers which
// address it was asked for.  Nothing here needs the ROM or the machine: the
// question is what the instruction puts on A8-A15, and that is the core's
// business alone.
struct BarePorts {
  uint8_t code[8] = {};
  uint16_t asked = 0xffff;
  uint8_t gives = 0x00;  // what a read of any port hands back
  uint8_t sent = 0x00;   // what the last write put on the bus
};

uint8_t BareRead(void* context, uint16_t address) {
  const auto* probe = static_cast<const BarePorts*>(context);
  return address < sizeof probe->code ? probe->code[address] : 0x00;
}

void BareWrite(void* context, uint16_t address, uint8_t value) {}

uint8_t BareIn(z80* cpu, uint16_t port) {
  auto* probe = static_cast<BarePorts*>(cpu->userdata);
  probe->asked = port;
  return probe->gives;
}

void BareOut(z80* cpu, uint16_t port, uint8_t value) {
  auto* probe = static_cast<BarePorts*>(cpu->userdata);
  probe->asked = port;
  probe->sent = value;
}

// TSTIO, IN0, OUT0 and the block-I/O instructions all put 00h on A8-A15
// instead of B (UM005004, Table 46; HANDOFF 6.33 and 6.40).  IN and OUT (C)
// are the ones that really do use B, and they are here as the control: a core
// that forced every address to 00h would pass the rest of this on its own.
//
// It matters because this machine decodes the upper byte.  With a non-zero B
// the address an on-chip register lands on is one nobody answers at all
// (hw::IsUndecodedIo), so the read would come back as FFh instead of the
// register.  The ROM has TSTIO twice, at 185FC and 1E0A2, and neither runs in
// any test here -- measured 22 September 2026 -- so nothing else covers this.
bool CheckZ180IoAddressHighByte() {
  struct Case {
    const char* name;
    std::vector<uint8_t> code;
    uint16_t expected;
  };
  // B is E1h throughout, so a leak is loud rather than subtle.
  const std::vector<Case> cases = {
      {"tstio 04h", {0xed, 0x74, 0x04}, 0x0004},
      {"in0 a,(04h)", {0xed, 0x38, 0x04}, 0x0004},
      {"out0 (04h),a", {0xed, 0x39, 0x04}, 0x0004},
      {"otim", {0xed, 0x83}, 0x0004},
      {"in a,(c)", {0xed, 0x78}, 0xe104},
      {"out (c),a", {0xed, 0x79}, 0xe104},
  };
  bool ok = true;
  for (const auto& item : cases) {
    BarePorts probe;
    std::copy(item.code.begin(), item.code.end(), probe.code);
    z80 cpu;
    z80_init(&cpu);
    cpu.read_byte = BareRead;
    cpu.write_byte = BareWrite;
    cpu.port_in = BareIn;
    cpu.port_out = BareOut;
    cpu.userdata = &probe;
    cpu.b = 0xe1;
    cpu.c = 0x04;
    z80_step(&cpu);
    if (probe.asked != item.expected) {
      std::cout << "  " << item.name << " siahol na " << std::hex
                << probe.asked << " namiesto " << item.expected << std::dec
                << "\n";
      ok = false;
    }
  }
  return ok;
}

// CCF, DAA, RLD and RRD the way the real Eureka does them, not the way a Z80
// does (HANDOFF 6.64).  Run on the machine rather than on a bare core, so it
// also holds that the machine switches z180_alu on.  The CCF rows and the DAA
// digest are copied from a physical machine's log, not computed by the rule
// the core implements.  The log has no raw table for the rotates, only that
// S, Z and P follow the byte left in (HL), as Zilog AN971800100 says.
bool CheckZ180Alu(EurekaMachine& machine) {
  constexpr uint16_t kCode = 0x8000, kStack = 0x8100, kResult = 0x8200,
                     kOperand = 0x8300;
  struct Result {
    uint8_t a, f, m;
  };
  const bool interrupts = machine.debug_iff1();
  machine.debug_set_iff1(false);
  // LD SP/BC, PUSH BC, POP AF puts any A and F there; LD HL; the instruction
  // under test; PUSH AF, POP BC, LD (kResult),BC takes them out again.
  const auto run = [&](std::initializer_list<uint8_t> opcode, uint8_t a,
                       uint8_t f, uint8_t m) {
    std::vector<uint8_t> code = {0x31, kStack & 0xff, kStack >> 8, 0x01, f, a,
                                 0xc5, 0xf1, 0x21, kOperand & 0xff,
                                 kOperand >> 8};
    code.insert(code.end(), opcode);
    code.insert(code.end(), {0xf5, 0xc1, 0xed, 0x43, kResult & 0xff,
                             kResult >> 8});
    for (std::size_t i = 0; i < code.size(); ++i)
      machine.debug_poke(static_cast<uint16_t>(kCode + i), code[i]);
    machine.debug_poke(kOperand, m);
    machine.debug_set_pc(kCode);
    // Nine instructions, the one under test among them.
    for (unsigned i = 0; i < 9; ++i) machine.Step();
    return Result{machine.debug_peek(kResult + 1), machine.debug_peek(kResult),
                  machine.debug_peek(kOperand)};
  };
  bool ok = true;

  struct Ccf {
    uint8_t a, f, out;
  };
  const Ccf kCcf[] = {
      {0x00, 0x00, 0x01}, {0x00, 0x01, 0x00}, {0x00, 0x02, 0x01},
      {0x00, 0x03, 0x00}, {0x00, 0x10, 0x01}, {0x00, 0x11, 0x00},
      {0x00, 0x12, 0x01}, {0x00, 0x13, 0x00}, {0xff, 0xc4, 0xc5},
      {0xff, 0xc5, 0xc4}, {0xff, 0xc6, 0xc5}, {0xff, 0xc7, 0xc4},
      {0xff, 0xd4, 0xc5}, {0xff, 0xd5, 0xc4}, {0xff, 0xd6, 0xc5},
      {0xff, 0xd7, 0xc4}};
  for (const Ccf& row : kCcf) {
    const Result got = run({0x3f}, row.a, row.f, 0);
    if (got.a != row.a || got.f != row.out) {
      std::printf("  CCF %02X/%02X: %02X/%02X\n", row.a, row.f, got.a, got.f);
      ok = false;
      break;
    }
  }

  // FNV-1a over the 2048 A,F pairs in the order the log lists them.
  uint64_t digest = 0xcbf29ce484222325ull;
  const auto add = [&digest](uint8_t byte) {
    digest = (digest ^ byte) * 0x100000001b3ull;
  };
  for (unsigned a = 0; a < 0x100; ++a) {
    for (const uint8_t f : {0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13}) {
      const Result got = run({0x27}, static_cast<uint8_t>(a), f, 0);
      add(got.a);
      add(got.f);
    }
  }
  if (digest != 0x691f6d4264486055ull) {
    std::printf("  DAA: odtlacok %016llx\n",
                static_cast<unsigned long long>(digest));
    ok = false;
  }

  for (const bool left : {false, true}) {
    for (const uint8_t a : {0x00, 0x0f, 0x80}) {
      for (unsigned m = 0; m < 0x100 && ok; ++m) {
        const uint8_t carry = m & 1;
        const Result got =
            run({0xed, static_cast<uint8_t>(left ? 0x6f : 0x67)}, a,
                static_cast<uint8_t>(0xd6 | carry), static_cast<uint8_t>(m));
        const uint8_t wantA =
            static_cast<uint8_t>((a & 0xf0) | (left ? m >> 4 : m & 0x0f));
        const uint8_t wantM = static_cast<uint8_t>(
            left ? m << 4 | (a & 0x0f) : m >> 4 | a << 4);
        unsigned bits = wantM;
        bits ^= bits >> 4;
        bits ^= bits >> 2;
        bits ^= bits >> 1;
        const uint8_t wantF = static_cast<uint8_t>(
            (wantM & 0x80) | (wantM == 0 ? 0x40 : 0) | (bits & 1 ? 0 : 0x04) |
            carry);
        // Bits 3 and 5 were not measured.
        if (got.a != wantA || got.m != wantM || (got.f & 0xd7) != wantF) {
          std::printf("  %s A=%02X M=%02X: %02X/%02X M=%02X\n",
                      left ? "RLD" : "RRD", a, m, got.a, got.f, got.m);
          ok = false;
        }
      }
    }
  }
  machine.debug_set_iff1(interrupts);
  return ok;
}

// MWI, the other half of DCNTL: bits 7-6 put 0 to 3 wait states into every
// memory cycle, the opcode fetch included (UM005004 Table 4).  The firmware
// writes 38h once at 00012 and never touches it again, so on this machine MWI
// is always 0 -- but the built-in BASIC can change it, and `OUT 50,240` is
// exactly that write (HANDOFF 6.39, 6.43).
//
// Charged per memory **access**, not per instruction, which is why the cases
// below differ: NOP fetches and nothing more, while LD A,(HL) and LD (HL),A
// each touch memory twice.  An implementation that added the penalty once per
// instruction would pass the first case and fail the others.
//
// The opcode fetch has a second source, the board's wait on /M1, which OMCR's
// M1E switches off and which overlaps MWI instead of adding to it (HANDOFF
// 6.59): a fetch waits max(board, MWI), any other access MWI.  Each case is
// measured against a pass with both off.  DCNTL=60h with M1E on is the case
// the real Eureka timed; adding the two would cost one more T per fetch there.
// The prefixed instructions are there because each prefix is an M1 of its
// own, charged at a separate place in the core.
bool CheckMemoryWaitStates(EurekaMachine& machine) {
  constexpr uint16_t kScratch = 0x8000;
  struct Case {
    const char* name;
    std::vector<uint8_t> code;
    unsigned fetches;
    unsigned others;
  };
  const std::vector<Case> cases = {
      {"nop", {0x00}, 1, 0},
      {"ld a,(hl)", {0x7e}, 1, 1},
      {"ld (hl),a", {0x77}, 1, 1},
      {"neg", {0xed, 0x44}, 2, 0},
      {"rlc a", {0xcb, 0x07}, 2, 0},
      // The displacement is a memory read but not an M1.
      {"ld a,(ix+0)", {0xdd, 0x7e, 0x00}, 2, 2},
  };
  struct Setting {
    bool m1e;
    unsigned mwi;
  };
  const std::vector<Setting> settings = {
      {true, 0}, {true, 1}, {true, 3}, {false, 3}};
  bool ok = true;
  const uint8_t settled = machine.debug_in(hw::kDcntl);
  // Only a register whose value changes is written, so that going from the
  // bare pass to M1E alone has nothing but the OMCR write to recompute the
  // wait, and going to MWI alone nothing but the DCNTL write.  Writing both
  // every time would let either one cover for the other's missing update.
  int lastM1e = -1;
  int lastMwi = -1;
  const auto run = [&](const Case& item, bool m1e, unsigned mwi) {
    if (lastM1e != static_cast<int>(m1e))
      machine.debug_out(hw::kOmcr, m1e ? hw::kOmcrReset : 0x00);
    if (lastMwi != static_cast<int>(mwi))
      machine.debug_out(
          hw::kDcntl,
          static_cast<uint8_t>((settled & ~hw::kDcntlMwi) |
                               (mwi << hw::kDcntlMwiShift)));
    lastM1e = m1e;
    lastMwi = static_cast<int>(mwi);
    for (std::size_t i = 0; i < item.code.size(); ++i)
      machine.debug_poke(static_cast<uint16_t>(kScratch + i), item.code[i]);
    machine.debug_set_pc(kScratch);
    // HL into scratch RAM as well, so the memory operand is somewhere
    // harmless rather than wherever HL happened to point.
    machine.debug_set_hl(kScratch + 0x10);
    const uint64_t before = machine.cycles();
    machine.Step();
    return machine.cycles() - before;
  };

  for (const auto& item : cases) {
    const uint64_t bare = run(item, false, 0);
    for (const auto& setting : settings) {
      const unsigned board = setting.m1e ? 1 : 0;
      const uint64_t want =
          item.fetches * std::max(board, setting.mwi) +
          item.others * setting.mwi;
      const uint64_t added = run(item, setting.m1e, setting.mwi) - bare;
      if (added != want) {
        std::cout << "  " << item.name << ": M1E=" << board
                  << " MWI=" << setting.mwi << " pridalo " << added
                  << " T namiesto " << want << "\n";
        ok = false;
      }
    }
  }

  machine.debug_out(hw::kOmcr, hw::kOmcrReset);
  machine.debug_out(hw::kDcntl, settled);
  return ok;
}

// DRAM refresh as BASIC's `OUT 54,252` switches it on (ea4-e2m).  A thousand
// NOPs take P clocks of program; refresh has to add its share of wall time on
// top, counted with the refresh cycles inside the interval.  FCh is 3 in every
// 10, so the program gets 7 of them and refresh adds P * 3/7.  83h is 2 in
// every 80: P * 2/78.  7Ch has every bit but REFE and must add nothing.  The
// other reading of the interval -- 3 after every 10 of program -- would add
// P * 3/10 for FCh, which is what the first case is there to catch.
bool CheckRefreshCycles(EurekaMachine& machine) {
  constexpr uint16_t kScratch = 0x8000;
  constexpr unsigned kNops = 1000;
  struct Case {
    uint8_t rcr;
    unsigned length, interval;  // refresh clocks per interval, 0 when off
  };
  const Case cases[] = {{0xfc, 3, 10}, {0x83, 2, 80}, {0x7c, 0, 10}};
  const uint8_t settled = machine.debug_in(hw::kRcr);
  const bool interrupts = machine.debug_iff1();
  // No interrupt may land in the middle and bring its handler's clocks along.
  machine.debug_set_iff1(false);
  for (unsigned i = 0; i < kNops; ++i) machine.debug_poke(kScratch + i, 0x00);

  auto run = [&](uint8_t rcr) {
    machine.debug_out(hw::kRcr, rcr);
    machine.debug_set_pc(kScratch);
    const uint64_t before = machine.cycles();
    for (unsigned i = 0; i < kNops; ++i) machine.Step();
    return static_cast<unsigned long long>(machine.cycles() - before);
  };
  bool ok = true;
  const unsigned long long plain = run(0x00);
  for (const auto& item : cases) {
    const unsigned long long added = run(item.rcr) - plain;
    const unsigned long long want =
        plain * item.length / (item.interval - item.length);
    // Refresh lands per instruction, so the last few clocks may fall either
    // side of the end of the run.
    if (added + 3 < want || added > want + 3) {
      std::cout << "  RCR=" << std::hex << static_cast<unsigned>(item.rcr)
                << std::dec << ": obnovovanie pridalo " << added
                << " T namiesto " << want << " (bez neho " << plain << ")\n";
      ok = false;
    }
  }
  machine.debug_out(hw::kRcr, settled);
  machine.debug_set_iff1(interrupts);
  return ok;
}

// CPU access to a physical address the way a program makes it: through CBR
// and common area 1, whatever BBR is.  CBAR is set so that common area 1
// starts at D000h, as the firmware leaves it -- a machine that has only been
// powered on still has the reset value there.  Both are put back afterwards.
class CbrWindow {
 public:
  CbrWindow(EurekaMachine& machine, uint32_t physical)
      : machine_(machine),
        cbar_(machine.debug_in(hw::kCbar)),
        cbr_(machine.debug_in(hw::kCbr)) {
    machine.debug_out(hw::kCbar, static_cast<uint8_t>(kWindow >> 8));
    machine.debug_out(hw::kCbr, static_cast<uint8_t>(((physical & ~0xfffu) - kWindow) >> 12));
    logical_ = static_cast<uint16_t>(kWindow + (physical & 0xfff));
  }
  ~CbrWindow() {
    machine_.debug_out(hw::kCbr, cbr_);
    machine_.debug_out(hw::kCbar, cbar_);
  }
  uint16_t logical() const { return logical_; }

 private:
  static constexpr uint16_t kWindow = 0xd000;  // common area 1
  EurekaMachine& machine_;
  const uint8_t cbar_;
  const uint8_t cbr_;
  uint16_t logical_ = 0;
};

uint8_t PeekPhysical(EurekaMachine& machine, uint32_t physical) {
  const CbrWindow window(machine, physical);
  return machine.debug_peek(window.logical());
}

void PokePhysical(EurekaMachine& machine, uint32_t physical, uint8_t value) {
  const CbrWindow window(machine, physical);
  machine.debug_poke(window.logical(), value);
}

// One byte over DMA channel 0, set up the way MEM.COM does it (HANDOFF 6.48).
void DmaByte(EurekaMachine& machine, uint32_t from, uint32_t to) {
  machine.debug_out(hw::kSar0l, static_cast<uint8_t>(from));
  machine.debug_out(hw::kSar0h, static_cast<uint8_t>(from >> 8));
  machine.debug_out(hw::kSar0b, static_cast<uint8_t>(from >> 16));
  machine.debug_out(hw::kDar0l, static_cast<uint8_t>(to));
  machine.debug_out(hw::kDar0h, static_cast<uint8_t>(to >> 8));
  machine.debug_out(hw::kDar0b, static_cast<uint8_t>(to >> 16));
  machine.debug_out(hw::kBcr0l, 1);
  machine.debug_out(hw::kBcr0h, 0);
  machine.debug_out(hw::kDmode, 0x02);  // what MEM.COM writes
  // DWE1 set leaves channel 1 alone; DWE0 clear lets DE0 through.
  machine.debug_out(hw::kDstat, hw::kDstatDe0 | hw::kDstatDwe1);
}

// RAM answers at 50000h as well as 70000h (HANDOFF 6.48).  MEM.COM reads the
// EPROM a byte at a time by DMA into bank 5 and takes the byte from its own
// variable, which the CPU sees at 7xxxxh; with writes below kRamBase dropped
// the editor showed nothing but NULs.  Its DMA helper also copies out of
// bank 5, and a program may point CBR there, so all four paths are checked:
// DMA into and out of the mirror, CPU read and CPU write through it.  The ROM
// byte is first copied into bank 7, so the reference does not lean on the
// mirror under test.
bool CheckRamMirror(EurekaMachine& machine) {
  constexpr uint32_t kRomByte = 0x1d3a0;  // first SYSJUMPS entry, C3h
  constexpr uint32_t kReference = 0x78010;
  constexpr uint32_t kDmaTarget = 0x58020;  // lands at 78020h
  constexpr uint32_t kDmaCopy = 0x78030;    // copied back from 58020h
  constexpr uint32_t kCpuTarget = 0x58040;  // lands at 78040h
  constexpr uint32_t kMirrorOffset = 0x20000;

  auto peek = [&](uint32_t physical) { return PeekPhysical(machine, physical); };
  auto poke = [&](uint32_t physical, uint8_t value) {
    PokePhysical(machine, physical, value);
  };
  auto dma = [&](uint32_t from, uint32_t to) { DmaByte(machine, from, to); };

  for (uint32_t at : {kReference, kDmaTarget + kMirrorOffset, kDmaCopy,
                      kCpuTarget + kMirrorOffset})
    poke(at, 0);
  dma(kRomByte, kReference);
  const uint8_t rom = peek(kReference);
  if (rom == 0) {
    std::cout << "  zrkadlo: bajt ROM sa neskopiroval ani do banky 7\n";
    return false;
  }

  bool ok = true;
  auto expect = [&](bool good, const char* what) {
    if (!good) {
      std::cout << "  zrkadlo: " << what << "\n";
      ok = false;
    }
  };
  dma(kRomByte, kDmaTarget);
  expect(peek(kDmaTarget + kMirrorOffset) == rom, "DMA do banky 5 nedoslo do RAM");
  dma(kDmaTarget, kDmaCopy);
  expect(peek(kDmaCopy) == rom, "DMA z banky 5 necita RAM");
  expect(peek(kDmaTarget) == rom, "CPU cez banku 5 necita RAM");
  poke(kCpuTarget, 0x5a);
  expect(peek(kCpuTarget + kMirrorOffset) == 0x5a, "zapis CPU cez banku 5 nedosiel do RAM");
  return ok;
}

// The make-believe phone line (HANDOFF 6.49).  Carrier detect is active low
// on A8h bit 5, and the dialler at 19095 wants it low for a whole second
// before it dials; unplugged it has to read high, or the terminal would see a
// carrier on a line that is not there.  The other bits of the port must not
// move with it.
bool CheckPhoneLine(EurekaMachine& machine) {
  const uint8_t unplugged = machine.debug_in(hw::kInputBuffer);
  machine.SetPhoneLine(true);
  const uint8_t plugged = machine.debug_in(hw::kInputBuffer);
  machine.SetPhoneLine(false);
  const uint8_t again = machine.debug_in(hw::kInputBuffer);
  bool ok = true;
  if ((unplugged & hw::kDcd0Mask) == 0 || (again & hw::kDcd0Mask) == 0) {
    std::cout << "  linka: bez linky hlasi nosnu\n";
    ok = false;
  }
  if ((plugged & hw::kDcd0Mask) != 0) {
    std::cout << "  linka: s linkou nehlasi ton\n";
    ok = false;
  }
  if ((plugged | hw::kDcd0Mask) != (unplugged | hw::kDcd0Mask)) {
    std::cout << "  linka: pohli sa aj ine bity A8h\n";
    ok = false;
  }
  return ok;
}

// The extra 64K at 40000h that a service fitted into some machines
// (EurekaMachine::kExtraRamBase).  Without it 4xxxxh and 6xxxxh must stay the
// hole they are on a stock machine -- writes dropped, reads zero -- because
// RAM4B tells the two apart.  With it both answer as one bank, by CPU and by
// DMA, and neither lands in the standard RAM at 7xxxxh.  Removing the module
// has to take its contents with it.  Leaves the machine without it.
// The WD1772's timing with the BIOS bypass off (HANDOFF 6.54, step 4b): the
// controller driven directly through its ports while the CPU sits on DI;
// JR $, so no firmware touches it in between.  What it holds is what nothing
// else would notice -- with the timing broken the suite only runs faster:
// a stopped motor spins up for six revolutions, the motor bit stays on for
// nine after the last command, the index comes round once a revolution, and
// a sector read ends when that sector has passed under the head.
bool CheckDriveTiming(EurekaMachine& machine) {
  constexpr uint16_t kScratch = 0x8000;
  constexpr uint64_t kRev = EurekaMachine::kCpuHz / 5;
  // One pass of the waiting loop is a few dozen cycles; the margins are wider
  // than that and far narrower than anything they tell apart.
  constexpr uint64_t kSlack = 2000;
  machine.SetBiosDiskBypass(false);
  machine.debug_poke(kScratch, 0xf3);      // di
  machine.debug_poke(kScratch + 1, 0x18);  // jr $
  machine.debug_poke(kScratch + 2, 0xfe);
  machine.debug_set_pc(kScratch);
  auto status = [&machine] { return machine.debug_in(hw::kFdcStatus); };
  auto run = [&machine](uint64_t cycles) {
    const uint64_t end = machine.cycles() + cycles;
    while (machine.cycles() < end) machine.Step();
  };
  // Cycles until BUSY drops, or ~0 after `limit`.
  auto untilReady = [&](uint64_t limit) {
    const uint64_t start = machine.cycles();
    while (machine.cycles() - start < limit) {
      if ((status() & hw::kFdcStatusBusy) == 0) return machine.cycles() - start;
      machine.Step();
    }
    return ~0ull;
  };
  bool ok = true;
  auto fail = [&ok](const std::string& what) {
    std::cout << "  casovanie mechaniky: " << what << "\n";
    ok = false;
  };

  // Let any motor still running from the boot stop, then home the head.
  run(3 * EurekaMachine::kCpuHz);
  machine.debug_out(hw::kFdcData, 0);
  machine.debug_out(hw::kFdcCommand, hw::kFdcCmdSeek);
  const uint64_t spinUp = untilReady(10 * kRev);
  if (spinUp < 6 * kRev || spinUp > 6 * kRev + kSlack)
    fail("roztocenie trvalo " + std::to_string(spinUp) + " cyklov namiesto 6 otacok");

  // The motor bit: on 1.7 s after the command, off by 1.9 s.
  if ((status() & hw::kFdcStatusMotorOn) == 0) fail("po prikaze motor nebezi");
  run(EurekaMachine::kCpuHz * 17 / 10);
  if ((status() & hw::kFdcStatusMotorOn) == 0) fail("motor zastal pred 9 otackami");
  machine.debug_out(hw::kFdcCommand, hw::kFdcCmdSeek);  // keep it going
  untilReady(kRev);

  // The index: two rising edges, one revolution apart.
  auto nextIndex = [&](uint64_t limit) {
    const uint64_t start = machine.cycles();
    bool was = (status() & hw::kFdcStatusIndex) != 0;
    while (machine.cycles() - start < limit) {
      machine.Step();
      const bool now = (status() & hw::kFdcStatusIndex) != 0;
      if (now && !was) return machine.cycles();
      was = now;
    }
    return 0ull;
  };
  const uint64_t first = nextIndex(2 * kRev);
  const uint64_t second = first ? nextIndex(2 * kRev) : 0;
  if (!first || !second) {
    fail("indexovy impulz neprisiel");
  } else if (second - first < kRev - kSlack || second - first > kRev + kSlack) {
    fail("index raz za " + std::to_string(second - first) + " cyklov namiesto " +
         std::to_string(kRev));
  }

  // Sector 5 read right at the index: done when its ID (byte 151 + 4 * 607)
  // and its data (558 bytes more) have gone by, in bytes of 6250 a turn.
  if (second) {
    machine.debug_out(hw::kFdcSector, 5);
    machine.debug_out(hw::kFdcCommand, hw::kFdcCmdReadSector);
    const uint64_t read = untilReady(2 * kRev);
    const uint64_t want = (151 + 4 * 607 + 558) * kRev / 6250;
    if (read == ~0ull || read + kSlack < want || read > want + kSlack)
      fail("sektor 5 od indexu za " + std::to_string(read) + " cyklov namiesto " +
           std::to_string(want));
  }

  // And the motor stops nine revolutions after the last command.
  run(EurekaMachine::kCpuHz * 19 / 10);
  if ((status() & hw::kFdcStatusMotorOn) != 0) fail("motor bezi aj 1,9 s po prikaze");

  machine.SetBiosDiskBypass(true);
  return ok;
}

bool CheckExtraRam(EurekaMachine& machine) {
  constexpr uint32_t kRomByte = 0x1d3a0;  // first SYSJUMPS entry, C3h
  constexpr uint32_t kBank4 = 0x42000;
  constexpr uint32_t kBank6 = 0x6a000;    // lands at 4A000h when fitted
  constexpr uint32_t kDmaTarget = 0x68020;  // lands at 48020h
  constexpr uint32_t kDmaCopy = 0x78050;    // copied back from 48020h
  constexpr uint32_t kMirrorOffset = 0x20000;

  auto peek = [&](uint32_t physical) { return PeekPhysical(machine, physical); };
  auto poke = [&](uint32_t physical, uint8_t value) {
    PokePhysical(machine, physical, value);
  };
  bool ok = true;
  auto expect = [&](bool good, const char* what) {
    if (!good) {
      std::cout << "  banka4: " << what << "\n";
      ok = false;
    }
  };

  machine.SetExtraRam(false);
  const uint8_t standard = peek(kBank4 + 2 * kMirrorOffset);  // 72000h
  poke(kBank4, 0xa5);
  poke(kBank6, 0x3c);
  expect(peek(kBank4) == 0 && peek(kBank6) == 0 &&
             peek(kBank4 + kMirrorOffset) == 0,
         "bez modulu sa zapis na 4xxxxh alebo 6xxxxh neztratil");

  machine.SetExtraRam(true);
  poke(kBank4, 0xa5);
  poke(kBank6, 0x3c);
  expect(peek(kBank4) == 0xa5, "zapis CPU na 42000h sa neprecital");
  expect(peek(kBank4 + kMirrorOffset) == 0xa5, "62000h nezrkadli 42000h");
  expect(peek(kBank6 - kMirrorOffset) == 0x3c, "zapis na 6A000h nedosiel na 4A000h");
  expect(peek(kBank4 + 2 * kMirrorOffset) == standard,
         "zapis do banky 4 prepisal standardnu RAM");

  poke(kDmaCopy, 0);
  DmaByte(machine, kRomByte, kDmaTarget);
  const uint8_t rom = peek(kDmaTarget - kMirrorOffset);
  expect(rom != 0, "DMA do banky 6 nedoslo do banky 4");
  DmaByte(machine, kDmaTarget - kMirrorOffset, kDmaCopy);
  expect(peek(kDmaCopy) == rom, "DMA z banky 4 necita modul");

  machine.SetExtraRam(false);
  expect(peek(kBank4) == 0 && peek(kBank6 - kMirrorOffset) == 0,
         "vybraty modul si nechal obsah");
  return ok;
}

// A Z180 samples its interrupt inputs at the **end** of an instruction
// (UM005004 Table 47, note 7).  Step used to decide the request before the
// instruction, so an instruction that switched a source off could still take
// an interrupt from it -- three times in a sweep, always from timer 0 behind
// the OUT0 (TCR),A at 0027C (HANDOFF 6.33).
//
// The situation is *built*, not waited for, and that is the point.  Watching
// the firmware reach 0027C looks like the obvious test and is worthless: it
// was tried, and it passed with the bug put back, because the collision needs
// timer 0 to expire during the AND at 0027A and that never happens while a
// tune plays.  Three times in 542 824 interrupts is not something to sample.
//
// So: one ED-prefixed instruction in RAM, timer 0 pending and enabled, and A
// holding EEh.  With OUT0 (TCR),A the interrupt must not be taken, because
// that instruction is what forbids it.  With IN0 A,(TCR) -- same state, same
// two-byte length, but it disables nothing -- it must be taken.  The second
// half is not decoration: without it a machine that never took an interrupt
// at all would pass the first.
bool CheckInterruptSampledAtEndOfInstruction(EurekaMachine& machine) {
  // Somewhere in RAM, out of the way of anything the firmware is in the
  // middle of.  This is the last check in the mode, so the machine is not
  // needed afterwards.
  constexpr uint16_t kScratch = 0x8000;
  bool ok = true;

  machine.Reset();
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step()) break;
  if (!machine.debug_iff1()) {
    std::cout << "  stroj ma po nabehu zakazane prerusenia, scenar by nemeral "
                 "nic\n";
    return false;
  }

  // Both halves start from the same armed state: timer 0 counting, its
  // interrupt enabled and its flag already up, and A holding EEh -- the value
  // the firmware's own AND at 0027A leaves there, which clears TDE0 and TIE0.
  const auto arm = [&machine](uint8_t second) {
    machine.debug_poke(kScratch + 0, 0xed);
    machine.debug_poke(kScratch + 1, second);
    machine.debug_poke(kScratch + 2, hw::kTcr);
    machine.debug_out(hw::kTcr, hw::kTcrTde0 | hw::kTcrTie0);
    machine.debug_make_timer0_pending();
    machine.debug_set_a(0xee);
    machine.debug_set_pc(kScratch);
    // The halves have to be independent: if the first one does accept an
    // interrupt -- which is the failure it is there to catch -- that clears
    // IFF1, and the second would then report "not armed" about a state the
    // first one broke.
    machine.debug_set_iff1(true);
  };

  if (machine.debug_poke(kScratch, 0xed), machine.debug_peek(kScratch) != 0xed) {
    std::cout << "  do 8000h sa neda zapisat, tam RAM nie je\n";
    return false;
  }

  // OUT0 (TCR),A with A=EEh switches timer 0's interrupt off, so the
  // instruction that forbids the source must not be the one that takes an
  // interrupt from it.  Sampling after the instruction is what makes that
  // true; sampling before it does not.
  arm(0x39);  // out0 (m),a
  machine.Step();
  if (machine.pc() != kScratch + 3) {
    std::cout << "  prerusenie prislo za OUT0 (TCR),A: PC=" << std::hex
              << machine.pc() << " namiesto " << (kScratch + 3) << std::dec
              << "\n";
    ok = false;
  }

  // The control, and the whole reason the check above means anything: the
  // same armed state in front of an instruction that leaves TIE0 alone has to
  // be taken.  Without it a machine that never accepted the interrupt at all
  // would sail through, and that is exactly how the earlier attempt at this
  // test passed while the bug was back in place.
  arm(0x38);  // in0 a,(m)
  machine.Step();
  if (machine.pc() == kScratch + 3) {
    std::cout << "  prerusenie neprislo ani za IN0 A,(TCR), scenar nie je "
                 "nabity\n";
    ok = false;
  }
  return ok;
}

// MLT rr, the Z180's 8 x 8 multiply: the high byte of the pair times the low
// byte, the 16-bit product back into the pair, and no flag touched
// (UM005004).  ZEXDOC knows only the Z80 and cannot see it, and a wrong
// product would only ever show as a wrong number far from its cause.  So every
// operand pair, for all four register pairs: 262 144 cases, a fraction of a
// second.  The flags start as a pattern taken from the operands, so a core
// that cleared them or set them would not pass by luck.  Taken over from the
// test in Jiri Zadrazil's package (HANDOFF 6.60).
bool CheckMultiply() {
  static const char* const kPairs[4] = {"bc", "de", "hl", "sp"};
  for (unsigned pair = 0; pair < 4; ++pair) {
    for (unsigned operands = 0; operands < 0x10000; ++operands) {
      BarePorts probe;
      probe.code[0] = 0xed;
      probe.code[1] = static_cast<uint8_t>(0x4c + 0x10 * pair);
      z80 cpu;
      z80_init(&cpu);
      cpu.read_byte = BareRead;
      cpu.write_byte = BareWrite;
      cpu.port_in = BareIn;
      cpu.port_out = BareOut;
      cpu.userdata = &probe;
      cpu.z180_traps = true;
      const uint8_t high = static_cast<uint8_t>(operands >> 8);
      const uint8_t low = static_cast<uint8_t>(operands);
      cpu.b = cpu.d = cpu.h = high;
      cpu.c = cpu.e = cpu.l = low;
      cpu.sp = static_cast<uint16_t>(operands);
      const uint8_t flags = static_cast<uint8_t>(operands * 0x9d >> 3);
      const auto pack = [&cpu] {
        return static_cast<uint8_t>(cpu.sf << 7 | cpu.zf << 6 | cpu.yf << 5 |
                                    cpu.hf << 4 | cpu.xf << 3 | cpu.pf << 2 |
                                    cpu.nf << 1 | cpu.cf);
      };
      cpu.sf = flags >> 7 & 1;
      cpu.zf = flags >> 6 & 1;
      cpu.yf = flags >> 5 & 1;
      cpu.hf = flags >> 4 & 1;
      cpu.xf = flags >> 3 & 1;
      cpu.pf = flags >> 2 & 1;
      cpu.nf = flags >> 1 & 1;
      cpu.cf = flags & 1;
      z80_step(&cpu);
      const unsigned product = pair == 0   ? (cpu.b << 8 | cpu.c)
                               : pair == 1 ? (cpu.d << 8 | cpu.e)
                               : pair == 2 ? (cpu.h << 8 | cpu.l)
                                           : cpu.sp;
      if (product != unsigned(high) * low || pack() != flags ||
          cpu.pc != 2 || cpu.trap) {
        std::cout << "  mlt " << kPairs[pair] << " " << std::hex
                  << unsigned(high) << "h*" << unsigned(low) << "h: " << product
                  << "h, priznaky " << unsigned(pack()) << "h namiesto "
                  << unsigned(flags) << "h, pc=" << cpu.pc << std::dec << "\n";
        return false;
      }
    }
  }
  return true;
}

// Flags of the block-I/O instructions, from UM005004 Table 46 and its two
// notes: (5) Z is 1 when B-1 is 0, (6) **N is the top bit of the byte
// transferred** -- not the constant 1 this core wrote for years.  Hitachi's
// manual matches Zilog's symbol for symbol.
//
// OTIMR and OTDMR are the exception in the group: their flags are fixed
// (S=0, Z=1, H=0, P/V=1, C=0) rather than computed, because they cannot
// finish with B at anything but zero.
//
// Nothing else can hold this.  The ROM has OTIMR six times and reads the
// flags after none of them, INI and OUTI never run in any test here, and
// ZEXDOC has no I/O instructions at all -- so zex_test is blind to it too.
bool CheckBlockIoFlags() {
  struct Case {
    const char* name;
    uint8_t opcode;  // second byte of the ED prefix
    uint8_t data;    // byte at (HL) for the OUT forms, or what the port gives
    uint8_t b;
    bool expectN;
    bool expectZ;
  };
  // 80h and 7Fh differ in exactly the bit note (6) is about; B of 1 empties
  // the counter and B of 2 does not, which is what note (5) is about.
  const std::vector<Case> cases = {
      {"outi data=80h", 0xa3, 0x80, 2, true, false},
      {"outi data=7Fh", 0xa3, 0x7f, 1, false, true},
      {"ini data=80h", 0xa2, 0x80, 2, true, false},
      {"ini data=7Fh", 0xa2, 0x7f, 1, false, true},
      {"otim data=80h", 0x83, 0x80, 2, true, false},
      {"otdm data=7Fh", 0x8b, 0x7f, 1, false, true},
  };
  bool ok = true;
  for (const auto& item : cases) {
    BarePorts probe;
    probe.code[0] = 0xed;
    probe.code[1] = item.opcode;
    probe.code[4] = item.data;  // where HL points, for the OUT forms
    probe.gives = item.data;    // and what the port hands back, for INI
    z80 cpu;
    z80_init(&cpu);
    cpu.read_byte = BareRead;
    cpu.write_byte = BareWrite;
    cpu.port_in = BareIn;
    cpu.port_out = BareOut;
    cpu.userdata = &probe;
    cpu.b = item.b;
    cpu.c = 0x40;
    cpu.h = 0;
    cpu.l = 4;
    z80_step(&cpu);
    if (static_cast<bool>(cpu.nf) != item.expectN) {
      std::cout << "  " << item.name << ": N=" << int(cpu.nf) << " namiesto "
                << int(item.expectN) << "\n";
      ok = false;
    }
    if (static_cast<bool>(cpu.zf) != item.expectZ) {
      std::cout << "  " << item.name << ": Z=" << int(cpu.zf) << " namiesto "
                << int(item.expectZ) << "\n";
      ok = false;
    }
  }

  // OTIMR with B=1 finishes in one step, so what it leaves behind is what the
  // table prescribes.  Every flag starts at the opposite value, or "set to 0"
  // would pass on a core that simply never touched them.
  {
    BarePorts probe;
    probe.code[0] = 0xed;
    probe.code[1] = 0x93;  // otimr
    probe.code[4] = 0x80;
    z80 cpu;
    z80_init(&cpu);
    cpu.read_byte = BareRead;
    cpu.write_byte = BareWrite;
    cpu.port_in = BareIn;
    cpu.port_out = BareOut;
    cpu.userdata = &probe;
    cpu.b = 1;
    cpu.c = 0x40;
    cpu.h = 0;
    cpu.l = 4;
    cpu.sf = 1;
    cpu.zf = 0;
    cpu.hf = 1;
    cpu.pf = 0;
    cpu.cf = 1;
    z80_step(&cpu);
    if (cpu.sf != 0 || cpu.zf != 1 || cpu.hf != 0 || cpu.pf != 1 ||
        cpu.cf != 0 || cpu.nf != 1) {
      std::cout << "  otimr nechal S=" << int(cpu.sf) << " Z=" << int(cpu.zf)
                << " H=" << int(cpu.hf) << " P=" << int(cpu.pf)
                << " N=" << int(cpu.nf) << " C=" << int(cpu.cf)
                << ", cakalo sa S=0 Z=1 H=0 P=1 N=1 C=0\n";
      ok = false;
    }
  }

  // And the other half of the decision: S, H, P/V and C are "x -- Undefined"
  // for INI and OUTI (Table 36), so the core leaves them as they were instead
  // of inventing the undocumented Z80 rule.  This pins that choice down --
  // if somebody later fills them in, this is what will ask them to read the
  // comment in z80.c first.
  {
    BarePorts probe;
    probe.code[0] = 0xed;
    probe.code[1] = 0xa3;  // outi
    probe.code[4] = 0x80;
    z80 cpu;
    z80_init(&cpu);
    cpu.read_byte = BareRead;
    cpu.write_byte = BareWrite;
    cpu.port_in = BareIn;
    cpu.port_out = BareOut;
    cpu.userdata = &probe;
    cpu.b = 2;
    cpu.c = 0x40;
    cpu.h = 0;
    cpu.l = 4;
    cpu.sf = 1;
    cpu.hf = 1;
    cpu.pf = 1;
    cpu.cf = 1;
    z80_step(&cpu);
    if (cpu.sf != 1 || cpu.hf != 1 || cpu.pf != 1 || cpu.cf != 1) {
      std::cout << "  outi siahol na nedefinovany priznak: S=" << int(cpu.sf)
                << " H=" << int(cpu.hf) << " P=" << int(cpu.pf)
                << " C=" << int(cpu.cf) << ", vsetky mali zostat 1\n";
      ok = false;
    }
  }
  return ok;
}

// The other half of port decoding, and the one the firmware cannot test for
// us.  The 64180 answers on its on-chip registers only when the top eight bits
// of the I/O address are zero (TECHMAN1/64180.4, "Programming the Input/Output
// Ports"), and no Eureka peripheral sits below 40h, so an address like 0132h
// reaches nobody at all.
//
// The firmware never gets there: it uses OUT0, which forces those bits to
// zero.  The built-in BASIC does, though -- it compiles OUT to OUT (C),A with
// the whole port in BC (0B5C1) and INP to IN A,(C) (0B5B7), so OUT 306,240 is
// a line somebody can type.  DCNTL is the register to check it on because it
// is the one the story is about: OUT 50,240 reaches it and would slow the real
// machine down (ea4-vii), and OUT 306,240 must not reach it at all.
//
// Both directions are checked on purpose.  Rejecting the high-byte address
// alone would also pass on a model that had quietly stopped decoding DCNTL.
bool CheckInternalRegistersNeedZeroHighByte(EurekaMachine& machine) {
  bool ok = true;
  const uint16_t decoded = hw::kDcntl;
  const uint16_t shadowed = static_cast<uint16_t>(0x0100 | hw::kDcntl);
  const uint8_t settled = machine.debug_in(decoded);

  if (machine.debug_in(shadowed) != hw::kUndecodedIoRead) {
    std::cout << "  citanie z 0132h nevratilo prazdnu zbernicu\n";
    ok = false;
  }
  // A value the firmware would never leave in DCNTL, so finding it there means
  // the write landed where nothing should have answered.
  const uint8_t intruder = static_cast<uint8_t>(~settled);
  machine.debug_out(shadowed, intruder);
  if (machine.debug_in(decoded) != settled) {
    std::cout << "  zapis na 0132h sa dostal do DCNTL\n";
    ok = false;
  }
  machine.debug_out(decoded, intruder);
  if (machine.debug_in(decoded) != intruder) {
    std::cout << "  zapis na 0032h sa do DCNTL nedostal\n";
    ok = false;
  }
  // DCNTL drives the DMA and the I/O wait states, so it does not stay poked.
  machine.debug_out(decoded, settled);
  return ok;
}

// The unused bits of RCR, ICR and OMCR read as ones on the real Eureka
// (HANDOFF 6.58).  Every value here is one EUTEST13 read on the machine;
// nothing is derived from the data sheet alone.  OMCR goes first because the
// firmware never writes it, so what a booted machine reads is the reset value.
bool CheckRegisterReadback(EurekaMachine& machine) {
  bool ok = true;
  const auto expect = [&](const char* what, uint16_t port, uint8_t want) {
    const uint8_t got = machine.debug_in(port);
    if (got == want) return;
    std::cout << "  " << what << ": precitane " << std::hex
              << static_cast<unsigned>(got) << "h namiesto "
              << static_cast<unsigned>(want) << "h" << std::dec << "\n";
    ok = false;
  };
  expect("OMCR po zapnuti", hw::kOmcr, 0xff);
  machine.debug_out(hw::kOmcr, 0x01);
  expect("OMCR po OUT 62,1", hw::kOmcr, 0x5f);
  machine.debug_out(hw::kOmcr, hw::kOmcrReset);
  expect("OMCR po OUT 62,255", hw::kOmcr, 0xff);

  // 00h is what the firmware writes to both at 00018 and 0001C.
  machine.debug_out(hw::kRcr, 0x00);
  expect("RCR po OUT 54,0", hw::kRcr, 0x3c);
  machine.debug_out(hw::kRcr, hw::kRcrReset);
  expect("RCR po OUT 54,252", hw::kRcr, 0xfc);
  machine.debug_out(hw::kRcr, 0x00);
  machine.debug_out(hw::kIcr, 0x00);
  expect("ICR po OUT 63,0", hw::kIcr, 0x1f);
  return ok;
}

bool CheckDacDecodesWholeBlock(EurekaMachine& machine) {
  bool ok = true;
  uint8_t level = 0x80;
  for (uint16_t port = 0x88; port <= 0x8f; ++port) {
    const uint64_t quiet = machine.cycles() + EurekaMachine::kCpuHz;
    while (machine.cycles() < quiet && machine.Step()) {}
    machine.TakeAudio();
    level = level == 0xff ? 0x00 : 0xff;
    machine.debug_out(static_cast<uint16_t>(0x0700 | port), level);
    const uint64_t heard = machine.cycles() + EurekaMachine::kCpuHz / 50;
    while (machine.cycles() < heard && machine.Step()) {}
    if (!DacMoved(machine)) {
      std::cout << "  zapis na port " << std::hex << port << std::dec
                << " nebolo pocut\n";
      ok = false;
    }
  }
  return ok;
}

// The music composer's jingle, and what does and does not silence it.
//
// The player's own stop test is at 10F13 and 10F1C: it reads rows 8Ch and 89h
// straight off the keyboard and takes any bit it finds as "stop".  It never
// looks at the ROM's key queue, so a character handed to that queue -- which
// is what the emulator's default mode and the serial keyboard both do -- is
// invisible to it and the tune plays on.  A key that reaches the rows stops it.
//
// Two runs, because one proves nothing: the same window is measured with the
// space bar pressed on row 89h and with nothing pressed at all.  Without the
// second the check would pass just as happily on a tune that ended by itself.
// A third taps shift, as a tap on Ctrl does in the window: the player stops
// only on a bit its previous read of row 8Ch lacked (10F16, shadow refreshed at
// 10F1B), so a pulse too short to span one of its reads would miss.
// What the output stage does to a waveform the test chose itself.
//
// The DAC steps every 540 cycles while a tune plays, which is 4.22 output
// samples at 48 kHz -- not a whole number, and that is the whole point.  Read
// at the instant each output sample falls, one step comes out four samples
// wide and the next five, so the edge jitters by up to a full sample period.
// The jitter is not in the machine, it is in the act of reading it, and it
// lands as noise spread under the signal: measured 43.3 dB below the
// fundamental sampled, 63.5 dB integrated (HANDOFF 6.38).  Music is where it
// was heard, because music is where the DAC runs fastest.
//
// Nothing here involves the firmware.  A 440 Hz sine is fed to the pin at the
// tune's own DAC rate and the output is asked one question: how much energy
// sits away from the fundamental and its harmonics.  A return to point
// sampling drops that by twenty decibels, so the threshold has ten to spare
// in both directions and does not need retuning when the filters move.
bool CheckDacReconstruction(EurekaMachine& machine) {
  constexpr double kPi = 3.14159265358979323846;
  constexpr double kDacPeriodCycles = 540.0;  // RLDR0 = 26, HANDOFF 6.10
  const double dacHz = EurekaMachine::kCpuHz / kDacPeriodCycles;
  constexpr double kToneHz = 440.0;
  constexpr std::size_t kWanted = 1 << 15;

  machine.SetVolume(1.0);
  machine.TakeAudio();
  std::vector<int16_t> samples;
  for (uint64_t step = 0; samples.size() < kWanted; ++step) {
    const double t = static_cast<double>(step) / dacHz;
    const double v = 128.0 + 127.0 * std::sin(2.0 * kPi * kToneHz * t);
    machine.debug_feed_dac(
        static_cast<uint8_t>(std::clamp(std::lround(v), 0L, 255L)),
        static_cast<uint32_t>(kDacPeriodCycles));
    for (int16_t sample : machine.TakeAudio()) samples.push_back(sample);
  }
  samples.resize(kWanted);

  // Hann window, then one Goertzel per frequency asked about.  A full FFT
  // would answer questions nobody has: only the fundamental and a sparse comb
  // across the audible band are needed.
  std::vector<double> windowed(kWanted);
  for (std::size_t i = 0; i < kWanted; ++i)
    windowed[i] = samples[i] *
                  (0.5 - 0.5 * std::cos(2.0 * kPi * i / kWanted));
  const double binHz = static_cast<double>(EurekaMachine::kAudioHz) / kWanted;
  auto magnitude = [&](double hz) {
    const double w = 2.0 * kPi * hz / EurekaMachine::kAudioHz;
    const double coeff = 2.0 * std::cos(w);
    double s1 = 0.0, s2 = 0.0;
    for (double x : windowed) {
      const double s0 = x + coeff * s1 - s2;
      s2 = s1;
      s1 = s0;
    }
    return std::sqrt(s1 * s1 + s2 * s2 - coeff * s1 * s2);
  };

  double fundamental = 0.0;
  for (int offset = -1; offset <= 1; ++offset)
    fundamental = std::max(fundamental, magnitude(kToneHz + offset * binHz));
  double noise = 0.0;
  for (double hz = 100.0; hz < 8000.0; hz += 50.0) {
    bool harmonic = false;
    for (int h = 1; h <= 18; ++h)
      if (std::abs(hz - h * kToneHz) < 40.0) harmonic = true;
    if (harmonic) continue;
    const double m = magnitude(hz);
    noise += m * m;
  }
  noise = std::sqrt(noise);

  const double db = 20.0 * std::log10(fundamental / noise);
  const bool ok = db > 55.0;
  if (!ok)
    std::cout << "  rekonstrukcia DAC: odstup sumu " << db
              << " dB, ocakava sa nad 55 (bodove vzorkovanie dava 43)\n";
  return ok;
}

bool CheckMusicStops(EurekaMachine& machine) {
  // Measured: the jingle runs about 6.3 s of guest time from the F7 press, so
  // pressing at 1 s and looking at 2.5-3.0 s is well inside it either way.
  const uint64_t kPressAt = EurekaMachine::kCpuHz;
  const uint64_t kWindowFrom = EurekaMachine::kCpuHz * 5 / 2;
  const uint64_t kWindowTo = EurekaMachine::kCpuHz * 3;

  double level[3] = {0, 0, 0};
  for (int run = 0; run < 3; ++run) {
    const bool press = run != 1;
    machine.Reset();
    for (int step = 0; step < 8'000'000; ++step)
      if (!machine.Step()) break;
    machine.TakeAudio();
    machine.QueueKey(0xc6);  // F7, the music composer, which plays on entry
    const uint64_t started = machine.cycles();
    bool pressed = false;
    double sum = 0;
    std::size_t samples = 0;
    while (machine.cycles() < started + kWindowTo) {
      if (press && !pressed && machine.cycles() > started + kPressAt) {
        if (run == 0)
          machine.PressBraille(0x80);  // the space bar alone, row 89h bit 7
        else
          machine.TapShift();  // row 8Ch bit 6, for a moment
        pressed = true;
      }
      const bool measuring = machine.cycles() >= started + kWindowFrom;
      for (int16_t sample : machine.TakeAudio()) {
        if (!measuring) continue;
        sum += static_cast<double>(sample) * sample;
        ++samples;
      }
      machine.TakeSpeechInput();
      machine.TakeConsoleOutput();
      if (!machine.Step() && machine.powered_off()) break;
    }
    level[run] = samples ? std::sqrt(sum / samples) : 0.0;
  }

  bool ok = true;
  // One LSB of the DAC is 256 in these units, so 64 is a quarter of the
  // smallest step the hardware can take; with the space bar it measures 0.
  if (level[0] > 64) {
    std::cout << "  medzernik na riadku 89h hranie nezastavil, RMS "
              << level[0] << "\n";
    ok = false;
  }
  if (level[2] > 64) {
    std::cout << "  tuknutie na shift hranie nezastavilo, RMS " << level[2]
              << "\n";
    ok = false;
  }
  // Measured without the press: around 5000.  A tune that is not playing here
  // would make the check above pass without proving anything.
  if (level[1] < 1000) {
    std::cout << "  znelka v okne nehrala ani bez klavesu, RMS " << level[1]
              << " -- test nic neoveril\n";
    ok = false;
  }
  return ok;
}

// Runs a fixed stretch of instructions, draining what the machine produces so
// the buffers cannot grow without bound.  Pacing on silence, the way the other
// checks here do, does not work in the clock application: it says nothing at
// all, so "quiet" is its normal state and the wait would end before it had
// finished opening a dialogue.
// Defined further down, next to the other typing helpers; needed here because
// formatting asks a question and waits for the answer to be typed.
bool Type(EurekaMachine& machine, const std::string& text);

// What the drive's mechanics went through during a format, as the drive sound
// will hear it (HANDOFF 6.54).  Measured with diag_probe's "mechanika" before
// it was written: one Write Track per side of every cylinder, and between
// cylinders one Step In (50h at 19EE8) -- a step of exactly one, inward.
// The format walks with Step In and not with Seek, and the head is recorded
// apart from the update flag, so a model that moved it only with the track
// register would still pass every other check here and fall silent in this
// one.
bool CheckFormatMovedTheHead(const std::vector<EurekaMachine::DriveEvent>& events) {
  using Kind = EurekaMachine::DriveEvent::Kind;
  bool formatted[80][2]{};
  unsigned steps = 0;
  for (const auto& event : events) {
    if (event.kind == Kind::kFormat && event.to < 80) formatted[event.to][event.side] = true;
    if (event.kind != Kind::kSeek) continue;
    if (event.to != event.from + 1) {
      std::cout << "  formatovanie pohlo hlavickou z " << unsigned(event.from) << " na "
                << unsigned(event.to) << ", nie o jeden cylinder dnu\n";
      return false;
    }
    ++steps;
  }
  for (unsigned cylinder = 0; cylinder < 80; ++cylinder) {
    for (unsigned side = 0; side <= 1; ++side) {
      if (formatted[cylinder][side]) continue;
      std::cout << "  mechanika nehlasila formatovanie stopy " << cylinder << "/" << side
                << "\n";
      return false;
    }
  }
  if (steps < 79) {
    std::cout << "  pri formatovani sa hlavicka pohla len " << steps << "-krat\n";
    return false;
  }
  return true;
}

// Formatting a diskette that has never been formatted.
//
// Until now the format routine only ever ran against a host folder, where it
// is a no-op on purpose -- the diskette is the user's own folder and the
// emulated machine formatting is no reason to delete their files (6.5).  So
// the routine was known to run to the end and say "formatovani dokonceno",
// but nothing it did was ever observable.  An unsaved diskette created unformatted
// is the first medium where it has to work for real: every track answers
// Record Not Found until Write Track has been over it.
//
// Shift+F8 is "formatovat disk" in the main menu.  The shifted function keys
// are D0h..D9h for F1..F10, so it is D7h: D8h is Shift+F9 and answers with the
// battery state, which is how this test first found out it was off by one.
bool CheckFormatsBlankDiskette(EurekaMachine& machine) {
  // Booted with the blank already in the drive, rather than re-entering the
  // shared snapshot: that one was booted with a real diskette, and the
  // firmware carries what it learned about it in RAM.
  machine.CreateEmptyDisk(false);
  machine.Reset();
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step()) break;
  if (machine.disk().TrackFormatted(0, 0) || machine.disk().has_format()) {
    std::cout << "  cerstva nenaformatovana disketa uz je naformatovana\n";
    return false;
  }

  machine.TakeSpeechInput();
  machine.TakeDriveEvents();
  machine.QueueKey(0xd7);
  // It asks first -- "mam formatovat disk, ano nebo ne?" -- and waits.  Not a
  // detail worth skipping past: a format that started on a keystroke alone
  // would be a very expensive misprint.
  //
  // The answer is "y", not "a": the question is Czech but the key is the
  // English one, which is what GETYN.H in the technical manual is named after.
  // Answering "a" is taken as no and the machine says "prikaz zrusen".
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  if (!Type(machine, "y")) return false;
  // And it asks a second time -- "disk je uz naformatovan, preformatovat?" --
  // whatever is in the drive.  Measured: over the whole run the ROM issues
  // three FDC commands, all Type I seeks, and not one BIOS read, so it never
  // looks at the medium at all.  The line is a second confirmation of a
  // destructive act, not a finding about the diskette.
  for (int step = 0; step < 8'000'000; ++step)
    if (!machine.Step() && machine.queued_keys() == 0) break;
  if (!Type(machine, "y")) return false;

  // Formatting walks 160 tracks and verifies each one, so this is long: the
  // ceiling is a stop for a machine that has hung, not a measure of the work.
  std::vector<uint8_t> spoken;
  bool finished = false;
  for (int step = 0; step < 120'000'000 && !finished; ++step) {
    const auto said = machine.TakeSpeechInput();
    spoken.insert(spoken.end(), said.begin(), said.end());
    machine.TakeConsoleOutput();
    machine.TakeAudio();
    if (!machine.Step() && machine.powered_off()) break;
    finished = machine.disk().TrackFormatted(79, 1);
  }
  if (!finished) {
    // What the machine said matters more than the bare failure: this routine
    // has its own refusals, and "vadny disk" and silence mean different
    // things.
    std::cout << "  posledna stopa (79/1) sa nenaformatovala, stroj povedal \"";
    for (uint8_t byte : spoken)
      std::cout << (byte >= 0x20 && byte < 0x7f ? static_cast<char>(byte) : '.');
    std::cout << "\"\n";
    return false;
  }

  // Every track, not just the last: a routine that skipped a cylinder in the
  // middle would leave a diskette that works until the day something is
  // written there.
  for (unsigned cylinder = 0; cylinder < 80; ++cylinder) {
    for (unsigned side = 0; side <= 1; ++side) {
      if (machine.disk().TrackFormatted(cylinder, side)) continue;
      std::cout << "  stopa " << cylinder << "/" << side
                << " zostala nenaformatovana\n";
      return false;
    }
  }
  // And the diskette is usable afterwards, through the controller and through
  // the BIOS stub alike.
  uint8_t sector[512]{};
  if (!machine.disk().ReadPhysicalSector(0, 0, 1, sector)) {
    std::cout << "  naformatovana disketa sa neda citat\n";
    return false;
  }
  // The flag the window title hangs on: "nenaformátovaná" has to stop being
  // true the moment the guest has laid a format down, or the title would go
  // on calling a working diskette blank.
  if (!machine.disk().has_format()) {
    std::cout << "  has_format() zostalo false aj po formatovani\n";
    return false;
  }
  return CheckFormatMovedTheHead(machine.TakeDriveEvents());
}

// Runs for a fixed stretch and hands back everything the machine said in it.
// Waiting for silence instead would cut a question in half: the ROM emits a
// line in bursts with gaps between them, and half a second of quiet happens
// inside "disk je uz naformatovan, preformatovat" rather than after it.  The
// stretch has to be long enough for a whole question and is then spent idling
// at the prompt, which costs nothing.
std::vector<uint8_t> RunAndListen(EurekaMachine& machine, uint64_t budget) {
  std::vector<uint8_t> spoken;
  const uint64_t deadline = machine.instructions() + budget;
  while (machine.instructions() < deadline) {
    const auto said = machine.TakeSpeechInput();
    spoken.insert(spoken.end(), said.begin(), said.end());
    machine.TakeConsoleOutput();
    machine.TakeAudio();
    if (!machine.Step() && machine.powered_off()) break;
  }
  const auto said = machine.TakeSpeechInput();
  spoken.insert(spoken.end(), said.begin(), said.end());
  return spoken;
}

// The write protect notch.  Bit 6 of the controller status is the whole of the
// model's side of it (DEVICES.10 has it as bit 6 of fdc_ctl_chkdsk), so what
// this check is really about is that the firmware is the one enforcing it:
// nothing here refuses a write on the host's behalf and then claims the ROM
// did.  Measured with diag_probe before it was written -- Shift+F8 on a
// protected diskette says "disk je chranen proti zapisu" (13D5E) instead of
// asking the second question.
//
// Reading has to go on working.  SYSEQU.LIB draws that line itself:
// write_error_mask is 11011110b and includes bit 6, read_error_mask is
// 10011110b and does not.
bool CheckProtectedDiskStillReads(EurekaMachine& machine) {
  machine.SetDiskWriteProtected(true);
  machine.Reset();
  machine.TakeDriveEvents();
  const uint64_t kQuiet = EurekaMachine::kCpuHz / 2;
  std::vector<uint8_t> console;
  uint64_t lastOut = EurekaMachine::kCpuHz * 3;  // nechaj stroj nabehnut
  unsigned fed = 0;
  // A ceiling; the loop leaves once the prompt is there.  The ROM's own disk
  // driver (EA4_BEZ_SKRATKY, HANDOFF 6.54) needs about twenty seconds of
  // machine time for this load and pauses for over half a second at a time
  // in the middle of it, so the first quiet is not the end.
  while (machine.instructions() < 400'000'000) {
    auto chunk = machine.TakeConsoleOutput();
    if (!chunk.empty()) {
      console.insert(console.end(), chunk.begin(), chunk.end());
      lastOut = machine.cycles();
    }
    if (fed < 2 && machine.cycles() > lastOut + kQuiet) {
      lastOut = machine.cycles();
      // Shift+F7 is "spustit program z disku", then the program's name.
      if (fed == 0) machine.QueueKey(0xd6);
      else if (!Type(machine, "READ\r")) return false;
      ++fed;
    }
    if (!machine.Step() && machine.powered_off()) break;
    if (fed >= 2 && machine.cycles() > lastOut + 3 * kQuiet &&
        Contains(console, "Read which file?"))
      break;
  }
  if (!Contains(console, "Read which file?")) {
    std::cout << "  READ.COM sa z chranenej diskety nespustil\n";
    return false;
  }
  // Loading a 16K program is what those reads are: a protected diskette that
  // answered the prompt without them would mean the file came from somewhere
  // other than the medium.
  if (machine.debug_bios_reads() < 150) {
    std::cout << "  chranena disketa dala len " << machine.debug_bios_reads()
              << " citani BIOSu\n";
    return false;
  }
  // The same load as the drive hears it (HANDOFF 6.54).  With the bypass
  // those reads never reach the controller -- InterceptBios answers them --
  // so this is the one check that the drive sound is not deaf to ordinary
  // file I/O.  Measured with diag_probe: the directory on cylinder 0, then
  // out to the data on 1 and 2, and back.
  //
  // Counted in bytes, not reads: the bypass reports 196 records of 128, the
  // ROM's own driver (EA4_BEZ_SKRATKY) 52 sectors of 512, since it keeps the
  // last sector and takes four records out of it (step 4b).  Either way a
  // 16K program is at least 16 KiB off the surface.
  using Kind = EurekaMachine::DriveEvent::Kind;
  unsigned bytes = 0;
  unsigned outward = 0;
  for (const auto& event : machine.TakeDriveEvents()) {
    if (event.kind == Kind::kRead) bytes += event.bytes;
    if (event.kind == Kind::kSeek && event.from == 0 && event.to > 0) ++outward;
  }
  if (bytes < 16 * 1024 || outward == 0) {
    std::cout << "  mechanika pri nacitani programu: precitanych bajtov " << bytes
              << ", presunov z adresara " << outward << "\n";
    return false;
  }
  return true;
}

void Say(const char* label, const std::vector<uint8_t>& spoken) {
  std::cout << "  " << label << " \"";
  for (uint8_t byte : spoken)
    std::cout << (byte >= 0x20 && byte < 0x7f ? static_cast<char>(byte) : '.');
  std::cout << "\"\n";
}

// The other half: a write the firmware has to refuse.  Formatting is the
// cleanest one to ask for, because a refusal is observable in the model as
// well -- not one track may be laid down.
//
// The refusal comes at the end of the dialogue, not at the keystroke: the ROM
// asks "mam formatovat disk" first, and the notch is answered for only once
// that is.  On a diskette with a format on it a second question, "disk je uz
// naformatovan, preformatovat", comes in between; this blank has none, so one
// answer is all it takes (measured with the probe 25. 9. 2026).  The refusal
// is waited for by what it says, not by when it falls inside the dialogue --
// that is the firmware's business, and pinning it would make this a test of
// key timing rather than of the notch.
bool CheckProtectedDiskRefusesFormat(EurekaMachine& machine) {
  using namespace eureka;
  using keys::F8;
  using keys::Shift;
  Session eureka(machine);
  try {
    eureka.InsertBlank(false);
    eureka.Protect(true);
    eureka.Reset();
    eureka.WaitIdle(10s);

    eureka.Press(Shift | F8);  // "formatovat disk"
    eureka.WaitSaid("ano nebo ne");
    eureka.WaitIdle();
    eureka.Type("y");
    eureka.WaitSaid("chráněn proti zápisu", 20s);
    eureka.WaitIdle();
    if (machine.disk().has_format()) {
      std::cout << "  chranena disketa sa napriek odmietnutiu naformatovala\n";
      return false;
    }

    // And the lock is a lock, not a wall: taking it off lets the very same
    // keystrokes through.  Only the first track is waited for -- the whole
    // format is the format mode's job, this one is about the notch.
    eureka.Protect(false);
    eureka.Press(Shift | F8);
    eureka.WaitSaid("ano nebo ne");
    eureka.WaitIdle();
    eureka.Type("y");
    eureka.WaitUntil([&] { return machine.disk().TrackFormatted(0, 0); }, 20s,
                     "po zruseni ochrany prvu naformatovanu stopu");
  } catch (const Failure& failure) {
    std::cout << "  " << failure.what() << "\n";
    return false;
  }
  return true;
}

// Saving on a protected diskette, which is where the lock matters most.  A save
// goes through BIOS 14, and InterceptBios serves that without the controller,
// so neither the Write Sector branch nor the status bit is involved (HANDOFF
// 6.47).  Two things stand in the way: VirtualDisk::WriteRecord refuses, which
// disk_test holds, and DiskFailure(true) turns the refusal into status 2 --
// which nothing held.  Without it the machine told a user who had only locked
// the diskette that it was "vadny disk", the sentence that means a damaged one
// (6.30).
bool CheckProtectedDiskRefusesSave(EurekaMachine& machine) {
  using namespace eureka;
  Session eureka(machine);
  try {
    eureka.InsertBlank(true);
    eureka.Protect(true);
    eureka.Reset();
    eureka.WaitIdle(10s);
    eureka.Press(keys::F6);  // BASIC
    eureka.WaitIdle();
    const Recording saving = eureka.Record([&] {
      eureka.Type("SAVE \"X\"\r");
      eureka.WaitSaid("chráněn proti zápisu", 20s);
      eureka.WaitIdle();
    });
    if (saving.Heard("vadn")) {
      std::cout << "  pri ukladani na chranenu disketu zaznelo \"vadny disk\": \""
                << saving.Said() << "\"\n";
      return false;
    }
  } catch (const Failure& failure) {
    std::cout << "  " << failure.what() << "\n";
    return false;
  }
  if (machine.disk().StoredFiles() != 0) {
    std::cout << "  na chranenej diskete pribudol subor\n";
    return false;
  }
  return true;
}

// What the machine says about a drive it cannot read, which is three different
// sentences and used to be one.
//
// "vadny disk" is BDOS speaking (1BB56), and it is the answer to every BIOS
// disk status the firmware does not recognise.  The ones it does recognise are
// 2, 3 and 4 (1BB45), and the ROM has its own questions in front of that: the
// disk functions ask fdc_ctl_disk_in and fdc_ctl_disk_test first, and those
// two tell an empty drive from an unformatted diskette by issuing one Seek
// with verify (14h at 1980A) and reading it three ways.  With the model
// answering every verify with success and every BIOS failure with 1, all of
// that collapsed into "vadny disk" -- the sentence that on a real machine
// means the diskette is damaged.
//
// So this is one check per sentence, plus the one that matters most: none of
// them may be "vadny disk" -- except F8 on an unformatted diskette, where the
// real machine says exactly that (HANDOFF 6.30, measured 7. 9. 2026).
//
// The cases are the owner's table from the real machine, entry point by entry
// point, and three things in it are easy to get wrong without noticing: one
// medium says different sentences depending on where it is reached from, the
// unformatted diskette too, and formatting asks before it looks.  That last
// one is why a case is a sequence of steps, each with what must and what must
// not be heard by then -- the question has to come, and "v jednotce neni disk"
// must not, until the answer is given.
//
// Two lines of the table differ from the model in words, and the ROM sides
// with the model on both: the word processor says "<name> neni ulozen" (the
// only string it has, 75534) where the owner remembers "nebyl ulozen", and
// "zadny soubor nebyl precten" where the owner remembers "nacten".  The
// checks follow the ROM.
bool CheckSaysWhichDiskProblem(EurekaMachine& machine) {
  struct Step {
    uint8_t key;       // a key code, or 0 to type `text` instead
    const char* text;  // "\r" is Enter
    // Stretches of the Kamenicky speech that have to be heard by the end of
    // this step, and ones that must not have been.  A step listens until the
    // case so far has said all of `expected`, and then a little longer; one
    // with something forbidden listens its whole budget, because what it
    // checks is a silence.
    std::vector<const char*> expected;
    std::vector<const char*> forbidden;
  };
  struct Case {
    const char* what;   // how the drive is set up and what is asked of it
    bool eject;         // empty drive, or an unformatted diskette
    bool damaged;       // "vadny disk" is the right answer here
    std::vector<Step> steps;
  };
  const uint8_t kF6 = 0xc5, kF8 = 0xc7, kShiftF1 = 0xd0, kShiftF6 = 0xd5,
                kShiftF8 = 0xd7;
  // Shift+F1 inside the word processor asks "vloz souborovy prikaz"; r reads
  // a file and s saves one (the ROM's own help text, 73752).
  const Case cases[] = {
      {"prazdna mechanika, adresar", true, false,
       {{kF8, nullptr, {"disk nen"}, {}}}},
      {"prazdna mechanika, diskove funkcie", true, false,
       {{kShiftF6, nullptr, {"jednotce nen"}, {}}}},
      {"prazdna mechanika, textovy procesor, citanie", true, false,
       {{kShiftF1, nullptr, {}, {}},
        {kShiftF1, nullptr, {}, {}},
        {0, "r", {}, {}},
        {0, "X\r", {"disk nen", "nebyl p"}, {}}}},
      {"prazdna mechanika, textovy procesor, ukladanie", true, false,
       {{kShiftF1, nullptr, {}, {}},
        {kShiftF1, nullptr, {}, {}},
        {0, "s", {}, {}},
        {0, "X\r", {"disk nen", "X nen", "ulo"}, {}}}},
      {"prazdna mechanika, BASIC, LOAD", true, false,
       {{kF6, nullptr, {}, {}},
        {0, "LOAD \"X\"\r", {"disk nen", "chyba 21"}, {}}}},
      {"prazdna mechanika, BASIC, SAVE", true, false,
       {{kF6, nullptr, {}, {}},
        {0, "SAVE \"X\"\r", {"disk nen", "chyba 21"}, {}}}},
      {"prazdna mechanika, formatovanie", true, false,
       {{kShiftF8, nullptr, {"nebo ne"}, {"jednotce nen"}},
        {0, "y", {"jednotce nen"}, {}}}},
      {"nenaformatovana disketa, adresar", false, true,
       {{kF8, nullptr, {"vadn"}, {}}}},
      {"nenaformatovana disketa, diskove funkcie", false, false,
       {{kShiftF6, nullptr, {"naform"}, {}}}},
  };

  bool passed = true;
  for (const Case& item : cases) {
    // The firmware keeps what it learned about the medium in RAM, so each case
    // gets its own boot with the medium already in the drive.
    if (item.eject) machine.EjectDisk();
    else machine.CreateEmptyDisk(false);
    machine.Reset();
    for (int step = 0; step < 8'000'000; ++step)
      if (!machine.Step()) break;
    machine.TakeSpeechInput();

    std::vector<uint8_t> spoken;
    bool failed = false;
    for (const Step& step : item.steps) {
      if (step.key) machine.QueueKey(step.key);
      else if (!Type(machine, step.text)) return false;

      auto heard = [&] {
        for (const char* stretch : step.expected)
          if (!Contains(spoken, stretch)) return false;
        return true;
      };
      // An empty drive is the slow case on purpose: the firmware finds out by
      // timing the controller out -- it polls the status two thousand times
      // (19A16) before it gives up -- and that wait is the shape of the
      // answer.  Measured, every expected sentence is out within 5M
      // instructions of the key, so 120M is only a ceiling for a model gone
      // slow.  A silence is listened to for 30M, fifteen times what the
      // format dialogue takes to find the drive empty once answered; a step
      // that only moves the dialogue on gets 12M.
      const uint64_t budget = !step.forbidden.empty() ? 30'000'000
                              : !step.expected.empty() ? 120'000'000
                                                       : 12'000'000;
      const uint64_t deadline = machine.instructions() + budget;
      uint64_t tail = 0;
      while (machine.instructions() < deadline) {
        const auto chunk = RunAndListen(machine, 1'000'000);
        spoken.insert(spoken.end(), chunk.begin(), chunk.end());
        if (machine.powered_off()) break;
        // What comes after the expected sentence is still listened to: a
        // "vadny disk" said right after it is the very regression this is for.
        if (!step.expected.empty() && step.forbidden.empty() && heard() &&
            ++tail > 10)
          break;
      }

      for (const char* stretch : step.expected)
        if (!Contains(spoken, stretch)) {
          std::cout << "  " << item.what << ": necakal som \"" << stretch
                    << "\"\n";
          failed = true;
        }
      for (const char* stretch : step.forbidden)
        if (Contains(spoken, stretch)) {
          std::cout << "  " << item.what << ": \"" << stretch
                    << "\" zaznelo priskoro\n";
          failed = true;
        }
      if (failed) break;
    }
    if (!failed && !item.damaged && Contains(spoken, "vadn")) {
      std::cout << "  " << item.what << ": stroj povedal aj \"vadny disk\","
                << " co znamena poskodenu disketu\n";
      failed = true;
    }
    if (failed) {
      Say("  stroj povedal", spoken);
      passed = false;
    }
  }
  return passed;
}

void Grind(EurekaMachine& machine, uint64_t instructions) {
  const uint64_t deadline = machine.instructions() + instructions;
  while (machine.instructions() < deadline) {
    machine.TakeSpeechInput();
    machine.TakeConsoleOutput();
    machine.TakeAudio();
    if (!machine.Step() && machine.powered_off()) return;
  }
}

// XT set 1 make codes for the top digit row, 0 to 9.
const uint8_t kDigitScan[10] = {0x0b, 0x02, 0x03, 0x04, 0x05,
                                0x06, 0x07, 0x08, 0x09, 0x0a};

void TypeScan(EurekaMachine& machine, uint8_t code) {
  machine.QueueScanCode(code);
  machine.QueueScanCode(static_cast<uint8_t>(code | 0x80));
}

// The ROM's own keyboard table is Czech QWERTZ (DF05), where the unshifted top
// row is the accented letters -- typing the digits needs shift, and without it
// "10 33" arrives as "+e s s" and the alarm dialogue only beeps.
void TypeDigit(EurekaMachine& machine, int value) {
  machine.QueueScanCode(0x2a);
  TypeScan(machine, kDigitScan[value]);
  machine.QueueScanCode(0xaa);
}

// The clock and calendar application tells the time the moment it opens, in
// two sentences: the hours, and about a million instructions later, once the
// first has been said, the minutes.  Neither goes through .speak -- both are
// spoken from the conversion buffer by .spconv, and while the capture took
// .speak alone this looked exactly like an application that says nothing on
// entry.  Both sentences are required, in order, because the second is the one
// that hangs on timing.  The ROM declines the words ("1 HODINA", "2 HODINY",
// "5 MINUT"), so only the stems are matched.
//
// The clock is put at seven minutes and twenty seconds past the hour: at a
// full hour the minutes sentence is empty (the buffer holds a bare zero), and a
// check on the host's own clock would fail once an hour.
bool CheckAnnouncesTime(EurekaMachine& machine) {
  using namespace eureka;
  const std::time_t now = std::time(nullptr);
  std::tm local{};
  localtime_s(&local, &now);
  Session eureka(machine);
  std::string said;
  try {
    eureka.Reset();
    eureka.ShiftClock(std::chrono::seconds((7 - local.tm_min) * 60 +
                                           (20 - local.tm_sec)));
    eureka.WaitIdle(10s);
    said = eureka.Record([&] {
      eureka.Press(keys::F2);  // clock and calendar
      eureka.WaitIdle();
    }).Said();
  } catch (const Failure& failure) {
    std::cout << "  " << failure.what() << "\n";
  }
  // The alarm check that follows types the host's own time.
  eureka.ShiftClock(-eureka.clock_shift());
  const std::size_t hours = said.find("HODIN");
  if (hours != std::string::npos &&
      said.find("MINUT", hours) != std::string::npos)
    return true;
  std::cout << "  F2 neohlasil cas, prepis \"" << said << "\"\n";
  return false;
}

// The clock chip as a real Eureka showed it (CLKTEST, HANDOFF 6.63), driven
// through its ports while the processor sits on DI; JR $ so that the firmware
// cannot read the status away.  The clock is the host's: it is put in the
// middle of an hour and moved by whole seconds instead of being waited for.
bool CheckRtcChip(EurekaMachine& machine) {
  constexpr uint16_t kScratch = 0x8000;
  constexpr uint8_t kArmed = 0x1c, kQuiet = 0x0c;  // the ROM's two commands
  constexpr uint8_t kAny = hw::kRtcAlarmIgnore;
  machine.Reset();
  Grind(machine, 12'000'000);
  machine.debug_poke(kScratch, 0xf3);      // di
  machine.debug_poke(kScratch + 1, 0x18);  // jr $
  machine.debug_poke(kScratch + 2, 0xfe);
  machine.debug_set_pc(kScratch);

  const std::time_t now = std::time(nullptr);
  std::tm local{};
  localtime_s(&local, &now);
  int64_t offset = (30 - local.tm_min) * 60 + (30 - local.tm_sec);
  machine.SetRtcOffset(offset);
  const uint8_t hour = machine.debug_rtc_now()[hw::kRtcHour];
  const uint8_t wrong = static_cast<uint8_t>((hour + 5) % 24);

  auto run = [&machine](uint64_t cycles) {
    const uint64_t end = machine.cycles() + cycles;
    while (machine.cycles() < end) machine.Step();
  };
  // Long enough for several polls, and for the pause after an alarm write.
  auto settle = [&run] { run(EurekaMachine::kCpuHz / 50); };
  auto status = [&machine] { return machine.debug_in(hw::kRtcStatus); };
  auto alarm = [&machine](uint8_t hourValue, uint8_t minute) {
    const uint8_t values[] = {kAny, hourValue, minute, kAny,
                              kAny, kAny,      kAny,   kAny};
    for (unsigned i = 0; i < hw::kRtcRegisters; ++i)
      machine.debug_out(static_cast<uint16_t>(hw::kRtcRamBase + i), values[i]);
  };
  bool ok = true;
  auto fail = [&ok](const std::string& what) {
    std::cout << "  hodiny: " << what << "\n";
    ok = false;
  };
  // The status left by one second passing.
  auto tick = [&](uint8_t mask, uint8_t command) {
    machine.debug_out(hw::kRtcMask, mask);
    machine.debug_out(hw::kRtcCommand, command);
    settle();
    status();
    machine.SetRtcOffset(++offset);
    settle();
    return status();
  };

  alarm(wrong, kAny);
  uint8_t got = tick(0, kQuiet);
  if (!(got & hw::kRtcEventSecond))
    fail("pri nulovej maske chyba stavovy bit sekundy");
  if (tick(hw::kRtcEventSecond, kQuiet) & hw::kRtcInterrupted)
    fail("bit 7 bez povoleneho prerusenia");
  if (!(tick(hw::kRtcEventSecond, kArmed) & hw::kRtcInterrupted))
    fail("bit 7 chyba s maskou aj povolenim");
  if (tick(0, kArmed) & hw::kRtcInterrupted) fail("bit 7 bez masky");

  // Each candidate follows an alarm that does not match, so it is a new match.
  struct Case {
    const char* name;
    uint8_t written;
    bool rings;
  };
  const Case cases[] = {
      {"spravna hodina", hour, true},
      {"zla hodina", wrong, false},
      {"zla s bitom 6", static_cast<uint8_t>(wrong | 0x40), true},
      {"zla s bitom 7", static_cast<uint8_t>(wrong | 0x80), false},
  };
  machine.debug_out(hw::kRtcMask, 0);
  for (const Case& test : cases) {
    alarm(wrong, kAny);
    settle();
    status();
    alarm(test.written, kAny);
    settle();
    if (bool(status() & hw::kRtcEventAlarm) != test.rings)
      fail(std::string("budik, ") + test.name);
    const uint8_t stored = machine.debug_rtc_ram(hw::kRtcHour);
    if (stored != (test.written & hw::kRtcHourRamMask))
      fail(std::string("register hodiny, ") + test.name);
  }

  // Once, although the hundredths are masked and the match goes on.
  alarm(wrong, kAny);
  settle();
  status();
  alarm(hour, kAny);
  settle();
  status();
  machine.SetRtcOffset(++offset);
  settle();
  if (status() & hw::kRtcEventAlarm) fail("budik sa opakuje kazdu sekundu");

  // Half written it matches, finished it does not: nothing may ring.
  alarm(wrong, kAny);
  settle();
  status();
  machine.debug_out(hw::kRtcRamBase + hw::kRtcHour, hour);
  // Just under the 5 ms between two polls: a model that does not put the
  // comparison off after a write polls somewhere in here and rings.  With
  // 1 ms it usually did not, and the check passed without the rule.
  run(EurekaMachine::kCpuHz / 205);
  machine.debug_out(hw::kRtcRamBase + hw::kRtcMinute, 31);
  settle();
  if (status() & hw::kRtcEventAlarm) fail("napoly zapisany budik zazvonil");

  machine.SetRtcOffset(0);
  return ok;
}

// The alarm, end to end: set one in the clock and calendar application and
// then let the clock reach it.
//
// This is the whole of section 6.13.  The RTC raises no interrupt on this
// machine -- its interrupt pin goes to the power switch, not to the CPU -- so
// an alarm is found only by polling rtc_status, which the heartbeat does at
// CF61 on every tick.  While that port answered a hard zero, the poll could
// never see anything and the alarm, the chime and the diary were all dead
// together.  The check would pass with the port still dead only if the ROM
// found the alarm some other way, and it has no other way.
bool CheckAlarm(EurekaMachine& machine) {
  machine.Reset();
  Grind(machine, 12'000'000);
  machine.QueueKey(0xc1);  // F2, clock and calendar
  Grind(machine, 8'000'000);
  machine.QueueKey(0xd2);  // Shift+F3, "vloz cas buzeni"
  Grind(machine, 8'000'000);

  // Two minutes ahead, so typing cannot spill over into the alarm's own minute.
  const std::time_t target = std::time(nullptr) + 120;
  std::tm local{};
  localtime_s(&local, &target);
  if (local.tm_hour >= 10) TypeDigit(machine, local.tm_hour / 10);
  TypeDigit(machine, local.tm_hour % 10);
  // A space, and it has to be one: the skip loop at E40D is CP 30h / RET NC,
  // so only a character below '0' separates the two numbers.  A colon is 3Ah,
  // which the loop hands straight to the digit test that then rejects it.
  TypeScan(machine, 0x39);
  TypeDigit(machine, local.tm_min / 10);
  TypeDigit(machine, local.tm_min % 10);
  Grind(machine, 8'000'000);
  TypeScan(machine, 0x1c);  // Enter
  Grind(machine, 20'000'000);

  std::array<uint8_t, 8> armed{};
  for (unsigned index = 0; index < 8; ++index)
    armed[index] = machine.debug_rtc_ram(index);

  bool ok = true;
  if (armed[1] != local.tm_hour || armed[2] != local.tm_min) {
    std::cout << "  budik sa nenastavil: 191h=" << std::hex
              << static_cast<unsigned>(armed[1]) << " 192h="
              << static_cast<unsigned>(armed[2]) << std::dec << " namiesto "
              << local.tm_hour << " a " << local.tm_min << "\n";
    ok = false;
  }
  // 80h in a field means "do not compare"; the alarm writer at 0DA5B puts it
  // in the hundredths, the seconds and the day of week.
  if ((armed[0] & 0x80) == 0 || (armed[3] & 0x80) == 0) {
    std::cout << "  sekundy alebo stotiny nie su oznacene ako lubovolne\n";
    ok = false;
  }
  if ((machine.debug_rtc_mask() & 0x01) == 0) {
    std::cout << "  rtc_mask nema povoleny budik\n";
    ok = false;
  }
  if (!ok) return false;

  // Ten seconds into the alarm's minute.  Waiting for it in real time would
  // cost two minutes per run; the clock is the host's, so it is moved instead.
  machine.SetRtcOffset(static_cast<int64_t>(target - target % 60 + 10 -
                                            std::time(nullptr)));
  for (int slice = 0; slice < 12; ++slice) {
    Grind(machine, 8'000'000);
    if (machine.debug_rtc_ram(5) != armed[5]) break;
  }
  // Servicing an alarm ends in .schedule_alarm, which arms the next one: for a
  // daily alarm that is the same time tomorrow, so the date register moves.
  // Nothing else in the ROM rewrites these registers on its own.
  std::array<uint8_t, 8> rearmed{};
  for (unsigned index = 0; index < 8; ++index)
    rearmed[index] = machine.debug_rtc_ram(index);
  if (rearmed == armed) {
    std::cout << "  budik nezazvonil: alarmove registre zostali nedotknute\n";
    ok = false;
  }
  return ok;
}

// The other half of the alarm: not a machine that is on and finds the time,
// but one that is off and has to switch itself back on to find it -- the
// whole point of HANDOFF 6.32.
bool CheckAlarmWake(EurekaMachine& machine) {
  machine.Reset();
  Grind(machine, 12'000'000);
  machine.QueueKey(0xc1);  // F2, clock and calendar
  Grind(machine, 8'000'000);
  machine.QueueKey(0xd2);  // Shift+F3, "vloz cas buzeni"
  Grind(machine, 8'000'000);

  // Two minutes ahead, same margin CheckAlarm uses and for the same reason:
  // typing must not spill into the alarm's own minute.
  const std::time_t target = std::time(nullptr) + 120;
  std::tm local{};
  localtime_s(&local, &target);
  if (local.tm_hour >= 10) TypeDigit(machine, local.tm_hour / 10);
  TypeDigit(machine, local.tm_hour % 10);
  TypeScan(machine, 0x39);
  TypeDigit(machine, local.tm_min / 10);
  TypeDigit(machine, local.tm_min % 10);
  Grind(machine, 8'000'000);
  TypeScan(machine, 0x1c);  // Enter
  Grind(machine, 20'000'000);

  std::array<uint8_t, 8> armed{};
  for (unsigned index = 0; index < 8; ++index)
    armed[index] = machine.debug_rtc_ram(index);
  if ((machine.debug_rtc_mask() & 0x01) == 0) {
    std::cout << "  budik sa nenastavil, rtc_mask nema povoleny budik\n";
    return false;
  }

  // Off the Main Menu, the only place 8Fh means anything (HANDOFF, "Vypinanie
  // stroja"): the alarm just armed is still whatever left the clock and
  // calendar application, so this is the same Escape CheckAlarm's own probe
  // measurement needed to reach it.
  machine.QueueScanCode(0x01);
  machine.QueueScanCode(0x81);
  Grind(machine, 8'000'000);
  machine.PressPowerOffChord();
  for (int slice = 0; slice < 20 && !machine.powered_off(); ++slice)
    Grind(machine, 4'000'000);
  if (!machine.powered_off()) {
    std::cout << "  stroj sa nevypol, chord 8Fh nezabral z hlavneho menu\n";
    return false;
  }

  // The alarm registers and the mask must have survived the power-down
  // untouched: PowerDown() does not touch rtcRam_/rtcMask_/rtcCommand_, on
  // the hardware because the clock chip's supply is separate (GLOSSARY.TXT).
  bool ok = true;
  std::array<uint8_t, 8> stillArmed{};
  for (unsigned index = 0; index < 8; ++index)
    stillArmed[index] = machine.debug_rtc_ram(index);
  if (stillArmed != armed) {
    std::cout << "  budik sa zmenil pocas vypnutia\n";
    ok = false;
  }
  if ((machine.debug_rtc_mask() & 0x01) == 0) {
    std::cout << "  rtc_mask nepreziva vypnutie\n";
    ok = false;
  }
  if (!ok) return false;

  // Ten seconds into the alarm's minute, exactly as CheckAlarm does it: the
  // clock is the host's, so reaching that instant is a jump, not a wait.
  machine.SetRtcOffset(static_cast<int64_t>(target - target % 60 + 10 -
                                            std::time(nullptr)));
  // The interrupt line needs rtc_command's enable bit as well as the mask.
  machine.debug_out(hw::kRtcCommand, 0x0c);
  const bool wokenDisabled = machine.WakeOnAlarm();
  machine.debug_out(hw::kRtcCommand, 0x1c);
  if (wokenDisabled) {
    std::cout << "  stroj sa zobudil bez povoleneho prerusenia\n";
    return false;
  }
  if (!machine.WakeOnAlarm()) {
    std::cout << "  WakeOnAlarm() nezobudilo stroj na nastaveny cas\n";
    return false;
  }
  if (machine.powered_off()) {
    std::cout << "  stroj zostal vypnuty aj po WakeOnAlarm()==true\n";
    return false;
  }

  // The mask must still be armed the instant the machine comes back --
  // that is the bug this test exists to pin: PowerOn() used to zero
  // rtc_mask/rtc_command on every call, which this path never re-arms the
  // way a hand switch-on's schedule_alarm does, silently disarming the
  // alarm after its first ring (HANDOFF 6.32).
  if ((machine.debug_rtc_mask() & 0x01) == 0) {
    std::cout << "  rtc_mask bolo vynulovane pri zobudeni budikom\n";
    return false;
  }

  // Woken is heard, not just seen: the samples are what the test asserts on,
  // the transcript is not proof of speech (HANDOFF section 3, "zvuk").
  // Collected on the way rather than taken after Grind, which throws the
  // samples away on every step.
  machine.TakeAudio();
  int32_t low = 0;
  int32_t high = 0;
  const uint64_t listenUntil = machine.instructions() + 8'000'000;
  while (machine.instructions() < listenUntil) {
    machine.TakeSpeechInput();
    machine.TakeConsoleOutput();
    for (int16_t sample : machine.TakeAudio()) {
      if (sample < low) low = sample;
      if (sample > high) high = sample;
    }
    if (!machine.Step() && machine.powered_off()) break;
  }
  if (high - low < 1000) {
    std::cout << "  budik po zobudeni nebolo pocut, rozkmit len " << (high - low)
              << "\n";
    return false;
  }

  // No key is sent from here, and that is the case this pins: an alarm
  // nobody answers.  service_alarm1 (CALL CFEBh at 180C8) rings, re-arms the
  // alarm for its next occurrence and returns with C45Ah still FFh, so
  // 180CB-180CF takes JP NZ,CFD9h back to .go_to_sleep.  Measured with the
  // probe: off again within 150M instructions.  An answered alarm is the
  // other branch -- the key clears C45Ah and the machine stays in the Main
  // Menu -- which the owner confirmed by hand (HANDOFF 6.32).
  for (int slice = 0; slice < 40 && !machine.powered_off(); ++slice)
    Grind(machine, 8'000'000);
  std::array<uint8_t, 8> rearmed{};
  for (unsigned index = 0; index < 8; ++index)
    rearmed[index] = machine.debug_rtc_ram(index);
  bool served = true;
  if (rearmed == armed) {
    std::cout << "  budik po zobudeni sa neprestavil na dalsi vyskyt\n";
    served = false;
  }
  if (!machine.powered_off()) {
    std::cout << "  neodkliknuty budik stroj znovu neuspal\n";
    served = false;
  }
  if (machine.power_down_marker() != 0xff) {
    std::cout << "  C45Ah po uspati je " << std::hex
              << static_cast<unsigned>(machine.power_down_marker())
              << " namiesto ff\n" << std::dec;
    served = false;
  }
  if ((machine.debug_rtc_mask() & 0x01) == 0) {
    std::cout << "  po uspati nie je budik ozbrojeny na dalsi vyskyt\n";
    served = false;
  }
  return served;
}

// An undefined op code has to trap, not run as a Z80 would.  TRAP.COM says
// "pred", executes ED 77, which a Z180 does not know, and says "po"; the owner
// ran these exact bytes on a real Eureka on 18.9.2026 and heard "pred", then
// "ahoj" and the Main Menu (HANDOFF 6.33, point 5).  Without the trap the
// emulator said "pred po ahoj".  The program gets a folder of its own because
// the shared test diskette is mounted by every mode at once.
bool CheckUndefinedOpcodeTraps(EurekaMachine& machine) {
  static constexpr uint8_t kTrapCom[] = {
      0x11, 0x15, 0x01, 0x0e, 0x09, 0xcd, 0x05, 0x00,  // ld de,pred / bdos 9
      0xed, 0x77,                                      // undefined on a Z180
      0x11, 0x1c, 0x01, 0x0e, 0x09, 0xcd, 0x05, 0x00,  // ld de,po / bdos 9
      0xc3, 0x00, 0x00,                                // jp 0
      'p', 'r', 'e', 'd', '\r', '\n', '$', 'p', 'o', '\r', '\n', '$'};
  std::error_code ec;
  const fs::path dir = fs::temp_directory_path(ec) / L"ea4_trap";
  fs::remove_all(dir, ec);
  fs::create_directories(dir, ec);
  {
    std::ofstream out(dir / L"TRAP.COM", std::ios::binary);
    out.write(reinterpret_cast<const char*>(kTrapCom), sizeof kTrapCom);
    if (!out) {
      std::cout << "  TRAP.COM sa do " << dir.string() << " nezapisal\n";
      return false;
    }
  }
  std::wstring err;
  if (!machine.MountDisk(dir.wstring(), err)) {
    std::wcout << L"  priecinok s TRAP.COM sa nepripojil: " << err << L"\n";
    fs::remove_all(dir, ec);
    return false;
  }
  machine.Reset();

  const uint64_t kQuiet = EurekaMachine::kCpuHz / 2;
  std::vector<uint8_t> spoken;
  uint64_t lastOut = EurekaMachine::kCpuHz * 3;  // nechaj stroj nabehnut
  unsigned fed = 0;
  bool typed = true;
  // A ceiling; the loop leaves once the machine has said goodbye.  Through
  // the ROM's own disk driver (EA4_BEZ_SKRATKY, HANDOFF 6.54) the load has
  // pauses longer than a quiet of its own, so silence alone ended it early.
  const std::string goodbye = "ahoj";
  while (machine.instructions() < 400'000'000) {
    const auto said = machine.TakeSpeechInput();
    if (!said.empty()) {
      spoken.insert(spoken.end(), said.begin(), said.end());
      lastOut = machine.cycles();
    }
    machine.TakeConsoleOutput();
    machine.TakeAudio();
    if (fed < 2 && machine.cycles() > lastOut + kQuiet) {
      lastOut = machine.cycles();
      // Shift+F7 is "spustit program z disku", then the program's name.
      if (fed == 0) machine.QueueKey(0xd6);
      else typed = Type(machine, "TRAP\r");
      if (!typed) break;
      ++fed;
    }
    if (!machine.Step() && machine.powered_off()) break;
    if (fed >= 2 && machine.cycles() > lastOut + 3 * kQuiet &&
        std::search(spoken.begin(), spoken.end(), goodbye.begin(), goodbye.end()) !=
            spoken.end())
      break;
  }
  fs::remove_all(dir, ec);
  if (!typed) return false;

  // "po" is short enough to hide in other words, so only the stretch between
  // the program's first line and the machine's goodbye is searched for it.
  const std::string pred = "pred", ahoj = "ahoj", po = "po";
  const auto start = std::search(spoken.begin(), spoken.end(), pred.begin(),
                                 pred.end());
  const auto end = start == spoken.end()
      ? spoken.end()
      : std::search(start + pred.size(), spoken.end(), ahoj.begin(), ahoj.end());
  const bool passed =
      end != spoken.end() &&
      std::search(start, end, po.begin(), po.end()) == end;
  if (!passed) Say("TRAP.COM povedal", spoken);
  return passed;
}

// Typing goes on the keys the ROM's own tables put the characters on, so a
// character that is on none of them cannot be typed at all.  That has to be
// said out loud: dropping it silently, or worse typing whatever is near it,
// would leave the machine holding a command nobody wrote, and the failure
// would then surface as a puzzling wrong answer three steps later.
bool Type(EurekaMachine& machine, const std::string& text) {
  uint8_t unmapped = 0;
  if (machine.QueueText(text, &unmapped)) return true;
  std::cout << "  znak " << std::hex << static_cast<unsigned>(unmapped)
            << std::dec << "h";
  if (unmapped >= 0x20 && unmapped < 0x7f)
    std::cout << " ('" << static_cast<char>(unmapped) << "')";
  std::cout << " nie je v ziadnej z tabuliek DF05, DF5E a DF98, takze \""
            << text << "\" sa neda napisat" << std::endl;
  return false;
}

// EurekaSession itself (eureka.md), above all its waiting.  The waits are the
// most fragile part of it and the quietest: a WaitIdle that stops listening to
// the synthesiser makes every scenario built on it fail somewhere else -- in
// the clock, in the diskettes -- and the search starts in the wrong place.
// This says it outright.  Each part names what it guards.
bool CheckSession(EurekaMachine& machine) {
  using namespace eureka;
  Session eureka(machine);
  bool passed = true;
  const auto expect = [&](bool ok, const char* what) {
    if (!ok) std::cout << "  " << what << "\n";
    passed = passed && ok;
  };
  try {
    eureka.Reset();
    eureka.WaitIdle(10s);
    expect(eureka.Transcript().find("inicializace") != std::string::npos,
           "prepis nema nabeh");

    // A recording holds the speech, with and without diacritics, and the
    // sound; a watch sees the speech flag go up and come down.
    int flips = 0;
    const int watch = eureka.Watch(0xc621, [&](uint8_t, uint8_t) { ++flips; });
    const Recording menu = eureka.Record([&] {
      eureka.Press(keys::F10);
      eureka.WaitIdle();
    });
    eureka.Unwatch(watch);
    expect(menu.Heard("hlavni menu") && menu.Heard("hlavní menu"),
           "zaznam F10 nema \"hlavní menu\"");
    expect(!menu.audio.empty(), "zaznam F10 nema zvuk");
    expect(flips >= 2, "Watch nevidel priznak reci hore aj dole");

    eureka.Press(keys::F10);
    eureka.WaitUntil([&] { return eureka.Speaking(); }, 2s, "rec nezacala");
    eureka.WaitUntil([&] { return !eureka.Speaking(); }, 5s, "rec neskoncila");
    expect(eureka.TryWaitSilent(10s), "WaitSilent sa nedockal ticha");

    // WaitSaid hears the answer to the last key, not everything since the
    // speech was last taken: "hlavní menu" has been said twice above and
    // nothing here took it, yet it must not count as F2's answer.
    eureka.Press(keys::F2);
    expect(!eureka.TryWaitSaid("hlavní menu", 1s),
           "WaitSaid nasiel odpoved spred klavesu");
    eureka.WaitIdle();
    eureka.Pc(pc::Esc);
    eureka.WaitIdle();

    // The case the synthesiser flag is there for: the clock says the hour,
    // and a second later the minutes.  A wait that only counted new speech
    // bytes ended between the two (eureka.md, 24. 9. 2026).
    const Recording time = eureka.Record([&] {
      eureka.Press(keys::F2);
      eureka.WaitIdle();
    });
    expect(time.Heard("HODIN") && time.Heard("MINUT"),
           ("WaitIdle nepockal na minuty po F2: \"" + time.Said() + "\"").c_str());
    // Escape out of the clock says "ahoj", then sits in a delay loop for more
    // than half a second, and only then plays the Main Menu's two tones.  A
    // key sent in that gap is lost, and a wait that judged by silence ended
    // in it.  WaitIdle asks the ROM whether it is checking for a key, so the
    // F10 below has to be heard (eureka.md, "Čakanie na kláves").
    eureka.Pc(pc::Esc);
    eureka.WaitIdle();
    const Recording back = eureka.Record([&] {
      eureka.Press(keys::F10);
      eureka.WaitIdle();
    });
    expect(back.Heard("hlavní menu"),
           ("po Escape z hodin sa F10 stratil: \"" + back.Said() + "\"").c_str());

    // A recording across a reset keeps both sides of it.
    const RecordingMark mark = eureka.StartRecording();
    eureka.Press(keys::F10);
    eureka.WaitIdle();
    eureka.Reset();
    eureka.WaitIdle(10s);
    const Recording across = eureka.StopRecording(mark);
    expect(across.Heard("menu") && across.Heard("inicializace"),
           ("zaznam cez reset stratil jednu stranu: \"" + across.Said() + "\"").c_str());

    // A wait that runs out is an exception, and it says what was heard.
    bool threw = false;
    try {
      eureka.WaitSaid("toto nikdy nepovie", 1s);
    } catch (const Failure& failure) {
      threw = std::string(failure.what()).find("inicializace") != std::string::npos;
    }
    expect(threw, "WaitSaid nevyhodil Failure s tym, co sa pocul");
  } catch (const Failure& failure) {
    std::cout << "  necakana vynimka: " << failure.what() << "\n";
    return false;
  }
  return passed;
}

// One end of an RS-232 cable in memory.  Two of them joined by `peer` are a
// null-modem cable between two machines, each end's RTS arriving on the
// other's CTS; one alone is a printer whose readiness the test decides.  Every
// character sent is kept with the cycle it left at, so the pacing can be
// checked as well as the bytes.
class CableEnd : public SerialLink {
 public:
  explicit CableEnd(const EurekaMachine& clock) : clock_(clock) {}

  CableEnd* peer = nullptr;
  // Without a peer: whether the printer holds CTS, and from which cycle on.
  bool ready = true;
  uint64_t readyFrom = 0;
  bool rts = false;
  std::deque<uint8_t> inbox;
  std::vector<uint8_t> sent;
  std::vector<uint64_t> sentAt;
  std::vector<LineFormat> formats;

  void SetLineFormat(const LineFormat& format) override { formats.push_back(format); }
  bool ClearToSend() override {
    if (peer != nullptr) return peer->rts;
    return ready && clock_.cycles() >= readyFrom;
  }
  void SetRequestToSend(bool asserted) override { rts = asserted; }
  void Transmit(uint8_t character) override {
    sent.push_back(character);
    sentAt.push_back(clock_.cycles());
    if (peer != nullptr) peer->inbox.push_back(character);
  }
  std::optional<uint8_t> Receive() override {
    if (inbox.empty()) return std::nullopt;
    const uint8_t character = inbox.front();
    inbox.pop_front();
    return character;
  }

 private:
  const EurekaMachine& clock_;
};

// Shift+F1, a word, Shift+F1, P, Y, N: the owner's way to print from the word
// processor (HANDOFF 6.3).  The answers go through Type, not Press -- a code
// queued ready-made is not taken at these prompts (ea4-7zw.5).
void StartPrinting(eureka::Session& eureka) {
  using namespace eureka;
  eureka.Press(keys::Shift | keys::F1);
  eureka.WaitSaid("textový procesor");
  eureka.Type("ahoj\r");
  eureka.WaitIdle();
  eureka.Press(keys::Shift | keys::F1);
  eureka.WaitSaid("souborový příkaz");
  eureka.Type("p");
  eureka.WaitSaid("vytisknout");
  eureka.Type("y");
  eureka.WaitSaid("strany");
  eureka.Type("n");
}

// Printing over ASCI1 (HANDOFF 6.3).  Three things at once, because they share
// the setup: with nothing in the socket the machine gives up after ten
// seconds; with a printer the whole page arrives, one character per character
// time at 9600 Bd 8N1; and a printer that drops CTS for a second part way
// through gets the page whole, nothing lost and nothing twice.
bool CheckPrinter(EurekaMachine& machine) {
  using namespace eureka;
  Session eureka(machine);
  bool passed = true;
  const auto expect = [&](bool ok, const std::string& what) {
    if (!ok) std::cout << "  " << what << "\n";
    passed = passed && ok;
  };
  // 10 bits of 640 cycles each, CNTLB1 = 12h from the boot (18390).
  constexpr uint64_t kCharacterCycles = 6400;
  // The page the measurement saw: three blank lines, an eight-space margin,
  // the word, CR LF down to the foot, the page number and a form feed.
  const std::string head = "\r\n\r\n\r\n        ahoj\r\n";
  try {
    eureka.Reset();
    eureka.WaitIdle(10s);
    StartPrinting(eureka);
    eureka.WaitSaid("tiskárna není připravena", 20s);

    CableEnd printer(machine);
    machine.SetSerialLink(&printer);
    eureka.Reset();
    eureka.WaitIdle(10s);
    StartPrinting(eureka);
    eureka.WaitSaid("tisk ukončen", 20s);
    const std::vector<uint8_t>& page = printer.sent;
    expect(page.size() == 174,
           "strana ma " + std::to_string(page.size()) + " bajtov, cakalo sa 174");
    expect(page.size() >= head.size() &&
               std::equal(head.begin(), head.end(), page.begin()),
           "zaciatok strany nesedi");
    expect(!page.empty() && page.back() == 0x0c, "strana nekonci znakom 0Ch");
    expect(std::find(page.begin(), page.end(), 0x1b) == page.end(),
           "v strane je ESC");
    uint64_t closest = UINT64_MAX;
    for (std::size_t i = 1; i < printer.sentAt.size(); ++i)
      closest = std::min(closest, printer.sentAt[i] - printer.sentAt[i - 1]);
    expect(closest >= kCharacterCycles,
           "znaky idu rychlejsie nez 9600 Bd: " + std::to_string(closest) + " cyklov");
    // A real port at the other end makes the bits itself from this (ea4-7zw.3),
    // so the format it is told must be the one the characters were timed by.
    const LineFormat line{9600, 8, LineFormat::Parity::kNone, 1};
    expect(!printer.formats.empty() && printer.formats.back() == line,
           "kabel nedostal format 9600 8N1");
    // Plugged in before the reset, it was told 8N1 at once; the boot after it
    // sets the channel up again, passing through 7 bits (CNTLA1 is written
    // twice), and the cable has to hear that, not just the plug-in.
    expect(printer.formats.size() >= 2,
           "kabel sa o nastaveni kanala po resete nedozvedel");

    CableEnd stalling(machine);
    machine.SetSerialLink(&stalling);
    eureka.Reset();
    eureka.WaitIdle(10s);
    StartPrinting(eureka);
    eureka.WaitUntil([&] { return stalling.sent.size() >= 20; }, 20s);
    stalling.readyFrom = machine.cycles() + EurekaMachine::kCpuHz;
    eureka.WaitSaid("tisk ukončen", 20s);
    expect(stalling.sent == page, "strana po vypadku CTS sa lisi od celej strany");
    machine.SetSerialLink(nullptr);
  } catch (const Failure& failure) {
    std::cout << "  " << failure.what() << "\n";
    machine.SetSerialLink(nullptr);
    return false;
  }
  return passed;
}

// Komunikace between two machines on a null-modem cable (HANDOFF 6.53): one
// sends a file with XMODEM, the other receives it, and the file that lands
// must be the one that left.  1340 bytes is eleven blocks, the last one padded
// with 1Ah, so the checksums, the ACKs, the padding and EOT all take part.
//
// overTcp puts the same transfer through two TcpLinks on 127.0.0.1 instead of
// the cable in memory (ea4-7zw.4): link_test holds the bytes, this holds that
// Komunikace still gets through when they arrive on another thread, a little
// later than the machine expected them.
//
// comPair puts it through two ComLinks on a null-modem pair of host ports
// instead (ea4-7zw.3), plugged the way the emulator plugs them: the machine is
// wired to a SerialSocket from the start and the port goes in later, so RTS
// and the format reach it only because the socket kept them.
enum class Wire { kMemory, kTcp, kCom };

bool CheckCable(const wchar_t* romPath, Wire wire,
                const std::pair<std::wstring, std::wstring>& comPair = {}) {
  using namespace eureka;
  using namespace std::chrono_literals;
  const bool overTcp = wire == Wire::kTcp;
  std::error_code ec;
  const fs::path root =
      fs::temp_directory_path(ec) / (overTcp            ? L"ea4_kabel_tcp"
                                     : wire == Wire::kCom ? L"ea4_kabel_com"
                                                          : L"ea4_kabel");
  fs::remove_all(root, ec);
  fs::create_directories(root / L"a", ec);
  fs::create_directories(root / L"b", ec);
  std::string text;
  for (int line = 0; text.size() < 1340; ++line)
    text += "Riadok " + std::to_string(line) + " prenosu cez seriovy kabel.\r\n";
  text.resize(1340);
  {
    std::ofstream out(root / L"a" / L"PRENOS.TXT", std::ios::binary);
    out << text;
  }

  auto sender = std::make_unique<EurekaMachine>();
  auto receiver = std::make_unique<EurekaMachine>();
  std::wstring error;
  if (!sender->LoadRom(romPath, error) || !receiver->LoadRom(romPath, error) ||
      !sender->MountDisk(root / L"a", error) ||
      !receiver->MountDisk(root / L"b", error)) {
    std::wcout << L"  " << error << L"\n";
    return false;
  }
  CableEnd senderEnd(*sender);
  CableEnd receiverEnd(*receiver);
  TcpLink senderSocket;
  TcpLink receiverSocket;
  SerialSocket senderPlug;
  SerialSocket receiverPlug;
  ComLink senderCom;
  ComLink receiverCom;
  if (wire == Wire::kCom) {
    sender->SetSerialLink(&senderPlug);
    receiver->SetSerialLink(&receiverPlug);
    if (!senderCom.Open(comPair.first, error) || !receiverCom.Open(comPair.second, error)) {
      std::wcout << L"  " << error << L"\n";
      return false;
    }
    senderPlug.Plug(&senderCom);
    receiverPlug.Plug(&receiverCom);
  } else if (overTcp) {
    if (!receiverSocket.Listen(0, error)) {
      std::wcout << L"  " << error << L"\n";
      return false;
    }
    senderSocket.Connect(L"127.0.0.1", receiverSocket.port());
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (senderSocket.state() != TcpLink::State::kConnected ||
           receiverSocket.state() != TcpLink::State::kConnected) {
      if (std::chrono::steady_clock::now() > deadline) {
        std::cout << "  socket sa nespojil\n";
        return false;
      }
      std::this_thread::sleep_for(1ms);
    }
    sender->SetSerialLink(&senderSocket);
    receiver->SetSerialLink(&receiverSocket);
  } else {
    senderEnd.peer = &receiverEnd;
    receiverEnd.peer = &senderEnd;
    sender->SetSerialLink(&senderEnd);
    receiver->SetSerialLink(&receiverEnd);
  }

  Session a(*sender);
  Session b(*receiver);
  bool passed = true;
  try {
    a.Reset();
    b.Reset();
    a.WaitIdle(10s);
    b.WaitIdle(10s);
    // The receiver first, as a person would start it: F4, F3, the name.
    b.Press(keys::F4);
    b.WaitSaid("komunikace");
    b.Press(keys::F3);
    b.WaitSaid("jméno");
    b.Type("PRENOS.TXT\r");
    b.WaitSaid("přijímám");
    a.Press(keys::F4);
    a.WaitSaid("komunikace");
    a.Press(keys::Shift | keys::F3);
    a.WaitSaid("jméno");
    a.Type("PRENOS.TXT\r");
    // In lock step from here on: whichever machine is behind in its own time
    // runs next, so neither can time out waiting for the other.
    const std::size_t fromA = a.Transcript().size();
    const std::size_t fromB = b.Transcript().size();
    const auto done = [](Session& s, std::size_t from) {
      return s.Transcript().find("provedeno", from) != std::string::npos;
    };
    const uint64_t deadline = sender->cycles() + 60ull * EurekaMachine::kCpuHz;
    while (!(done(a, fromA) && done(b, fromB)) && sender->cycles() < deadline) {
      for (int i = 0; i < 20000; ++i) {
        if (sender->cycles() <= receiver->cycles()) a.Step();
        else b.Step();
      }
    }
    if (!done(a, fromA) || !done(b, fromB)) {
      std::cout << "  prenos nedobehol: odosielatel \"" << a.Transcript().substr(fromA)
                << "\", prijimatel \"" << b.Transcript().substr(fromB) << "\"\n";
      passed = false;
    }
    b.WaitIdle(10s);
  } catch (const Failure& failure) {
    std::cout << "  " << failure.what() << "\n";
    passed = false;
  }
  if (passed) {
    if (!receiver->FlushDisk(error)) {
      std::wcout << L"  " << error << L"\n";
      passed = false;
    } else {
      std::ifstream in(root / L"b" / L"PRENOS.TXT", std::ios::binary);
      const std::string got((std::istreambuf_iterator<char>(in)),
                            std::istreambuf_iterator<char>());
      if (got != text) {
        std::cout << "  prijaty subor sa lisi: " << got.size() << " bajtov z "
                  << text.size() << "\n";
        passed = false;
      }
    }
  }
  sender->SetSerialLink(nullptr);
  receiver->SetSerialLink(nullptr);
  fs::remove_all(root, ec);
  return passed;
}

// The pair from EA4_COM_PAIR, "COM8,COM9"; nothing when it is not set, and
// the kabel mode then says it skipped rather than that it passed.
std::optional<std::pair<std::wstring, std::wstring>> ComPairFromEnvironment() {
  const char* value = std::getenv("EA4_COM_PAIR");
  if (value == nullptr) return std::nullopt;
  const std::string narrow(value);
  const std::wstring text(narrow.begin(), narrow.end());
  const std::size_t comma = text.find(L',');
  if (comma == std::wstring::npos) return std::nullopt;
  return std::make_pair(text.substr(0, comma), text.substr(comma + 1));
}

// The faithful drive switched on a running machine (HANDOFF 6.54, step 4c),
// as the window does it: RequestBiosDiskBypass.  Run after the com mode has
// brought READ.COM to its prompt, so the machine is waiting for a key and the
// switch has to go through at once.  Then READ again, asked back half way
// through the load: the switch must wait until the last disk access is over
// -- taken in the middle, a driver would be handed a transfer for a track it
// was never told -- and the program must still load.  The suite runs both
// ways (EA4_BEZ_SKRATKY), so each direction is covered by one of the runs.
bool CheckFaithfulSwitch(EurekaMachine& machine, eureka::Session& session) {
  using eureka::Budget;
  const bool before = machine.bios_disk_bypass();
  bool ok = true;
  auto fail = [&ok](const std::string& what) {
    std::cout << "  prepnutie mechaniky: " << what << "\n";
    ok = false;
  };

  machine.RequestBiosDiskBypass(!before);
  if (!session.TryWaitUntil([&] { return machine.bios_disk_bypass() != before; },
                            Budget::Instructions(5'000'000)))
    fail("pri cakani na klaves sa neprepol");

  session.Pc(eureka::pc::Esc);
  if (!session.TryWaitIdle(Budget::Instructions(100'000'000))) fail("READ sa neukoncil");
  machine.QueueKey(0xd6);
  if (!session.TryWaitIdle(Budget::Instructions(100'000'000))) fail("nepytal sa na program");
  if (!ok) return false;
  machine.TakeDriveEvents();
  session.TakeConsole();
  if (!Type(machine, "READ\r")) return false;

  std::vector<EurekaMachine::DriveEvent> events;
  auto collect = [&] {
    for (const auto& event : machine.TakeDriveEvents()) events.push_back(event);
  };
  if (!session.TryWaitUntil([&] { collect(); return !events.empty(); },
                            Budget::Instructions(100'000'000))) {
    fail("nacitanie nesiahlo na disketu");
    return false;
  }
  machine.RequestBiosDiskBypass(before);
  uint64_t switchedAt = 0;
  std::vector<uint8_t> console;
  const bool prompted = session.TryWaitUntil(
      [&] {
        collect();
        if (!switchedAt && machine.bios_disk_bypass() == before) switchedAt = machine.cycles();
        auto chunk = session.TakeConsole();
        console.insert(console.end(), chunk.begin(), chunk.end());
        return switchedAt && Contains(console, "Read which file?") && session.WaitingForKey();
      },
      Budget::Instructions(400'000'000));
  unsigned bytes = 0;
  for (const auto& event : events)
    if (event.kind == EurekaMachine::DriveEvent::Kind::kRead) bytes += event.bytes;
  if (!prompted) fail("READ sa po druhom spusteni neozval alebo sa neprepol");
  if (bytes < 16 * 1024) fail("precitanych len " + std::to_string(bytes) + " bajtov");
  if (switchedAt && switchedAt < events.back().cycle)
    fail("prepol uprostred nacitania, " + std::to_string(events.back().cycle - switchedAt) +
         " cyklov pred poslednym pristupom na disketu");
  return ok;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
  // Every mode through the ROM's own disk driver instead of the BIOS bypass
  // (HANDOFF 6.54, step 4a).  A variable rather than a mode, because the
  // question is whether the modes that exist pass that way.
  if (_wgetenv(L"EA4_BEZ_SKRATKY")) EurekaMachine::SetDefaultBiosDiskBypass(false);
  if (argc != 4 ||
      (std::wstring(argv[3]) != L"com" && std::wstring(argv[3]) != L"bas" &&
       std::wstring(argv[3]) != L"kbd" && std::wstring(argv[3]) != L"power" &&
       std::wstring(argv[3]) != L"dc" && std::wstring(argv[3]) != L"rtc" &&
       std::wstring(argv[3]) != L"hudba" &&
       std::wstring(argv[3]) != L"zvuk" &&
       std::wstring(argv[3]) != L"format" && std::wstring(argv[3]) != L"wp" &&
       std::wstring(argv[3]) != L"hlaseni" &&
       std::wstring(argv[3]) != L"snimka" &&
       std::wstring(argv[3]) != L"akord" &&
       std::wstring(argv[3]) != L"budik" &&
       std::wstring(argv[3]) != L"trap" &&
       std::wstring(argv[3]) != L"session" &&
       std::wstring(argv[3]) != L"tlac" &&
       std::wstring(argv[3]) != L"kabel")) {
    std::wcerr << L"usage: integration_test ROM DISK_FOLDER "
                  L"com|bas|kbd|power|dc|rtc|hudba|zvuk|format|wp|hlaseni|snimka|"
                  L"akord|budik|trap|session|tlac|kabel\n";
    return 2;
  }
  // Two machines of its own on diskettes of its own; the shared one is not
  // touched, so the other modes running beside it cannot see this one.
  if (std::wstring(argv[3]) == L"kabel") {
    const bool inMemory = CheckCable(argv[1], Wire::kMemory);
    const bool overTcp = CheckCable(argv[1], Wire::kTcp);
    // Only where a null-modem pair of ports exists (com0com); elsewhere the
    // line says so, so that a skip is never read as a pass.
    const auto pair = ComPairFromEnvironment();
    const bool overCom = !pair || CheckCable(argv[1], Wire::kCom, *pair);
    const bool passed = inMemory && overTcp && overCom;
    std::cout << (passed ? "PASS" : "FAIL") << " mode=KABEL pamat=" << (inMemory ? "ok" : "chyba")
              << " tcp=" << (overTcp ? "ok" : "chyba")
              << " com=" << (!pair ? "preskocene" : overCom ? "ok" : "chyba") << "\n";
    return passed ? 0 : 1;
  }
  const bool basic = std::wstring(argv[3]) == L"bas";
  auto machine = std::make_unique<EurekaMachine>();
  std::wstring error;
  if (!machine->LoadRom(argv[1], error) || !machine->MountDisk(argv[2], error)) {
    std::wcerr << error << L"\n";
    return 2;
  }
  machine->Reset();

  if (std::wstring(argv[3]) == L"hudba") {
    const bool passed = CheckMusicStops(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=HUDBA\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"zvuk") {
    const bool passed = CheckDacReconstruction(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=ZVUK\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"wp") {
    // Reading first, while the host folder is still the medium: the refusal
    // check needs a blank in memory and cannot give it back.
    const bool reads = CheckProtectedDiskStillReads(*machine);
    const bool refuses = CheckProtectedDiskRefusesFormat(*machine);
    const bool save = CheckProtectedDiskRefusesSave(*machine);
    const bool passed = reads && refuses && save;
    std::cout << (passed ? "PASS" : "FAIL") << " mode=WP"
              << " citanie=" << (reads ? "ok" : "chyba")
              << " odmietnutie=" << (refuses ? "ok" : "chyba")
              << " ukladanie=" << (save ? "ok" : "chyba") << "\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"hlaseni") {
    const bool passed = CheckSaysWhichDiskProblem(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=HLASENI\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"format") {
    const bool passed = CheckFormatsBlankDiskette(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=FORMAT\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"rtc") {
    const bool announces = CheckAnnouncesTime(*machine);
    const bool alarm = CheckAlarm(*machine);
    const bool passed = announces && alarm;
    std::cout << (passed ? "PASS" : "FAIL") << " mode=RTC"
              << " cas=" << (announces ? "ok" : "chyba")
              << " budik=" << (alarm ? "ok" : "chyba")
              << " maska=" << std::hex
              << static_cast<unsigned>(machine->debug_rtc_mask()) << std::dec
              << "\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"budik") {
    const bool passed = CheckAlarmWake(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=BUDIK\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"session") {
    const bool passed = CheckSession(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=SESSION\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"tlac") {
    const bool passed = CheckPrinter(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=TLAC\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"trap") {
    const bool passed = CheckUndefinedOpcodeTraps(*machine);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=TRAP\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"dc") {
    const bool settles = CheckSettlesToSilence(*machine);
    const bool aliases = CheckDacDecodesWholeBlock(*machine);
    const bool internal = CheckInternalRegistersNeedZeroHighByte(*machine);
    const bool readback = CheckRegisterReadback(*machine);
    const bool highByte = CheckZ180IoAddressHighByte();
    const bool blockFlags = CheckBlockIoFlags();
    const bool multiply = CheckMultiply();
    const bool waits = CheckMemoryWaitStates(*machine);
    const bool refresh = CheckRefreshCycles(*machine);
    const bool sampling = CheckInterruptSampledAtEndOfInstruction(*machine);
    const bool mirror = CheckRamMirror(*machine);
    const bool line = CheckPhoneLine(*machine);
    const bool extra = CheckExtraRam(*machine);
    const bool drive = CheckDriveTiming(*machine);
    const bool clock = CheckRtcChip(*machine);
    const bool alu = CheckZ180Alu(*machine);
    const bool passed = settles && aliases && internal && readback &&
                        highByte && blockFlags && multiply && waits &&
                        refresh && sampling && mirror && line && extra &&
                        drive && clock && alu;
    std::cout << (passed ? "PASS" : "FAIL") << " mode=DC"
              << " ticho=" << (settles ? "ok" : "chyba")
              << " porty=" << (aliases ? "ok" : "chyba")
              << " interne=" << (internal ? "ok" : "chyba")
              << " citanie=" << (readback ? "ok" : "chyba")
              << " hornybajt=" << (highByte ? "ok" : "chyba")
              << " priznaky=" << (blockFlags ? "ok" : "chyba")
              << " nasobenie=" << (multiply ? "ok" : "chyba")
              << " cakacie=" << (waits ? "ok" : "chyba")
              << " obnovovanie=" << (refresh ? "ok" : "chyba")
              << " vzorkovanie=" << (sampling ? "ok" : "chyba")
              << " zrkadlo=" << (mirror ? "ok" : "chyba")
              << " linka=" << (line ? "ok" : "chyba")
              << " banka4=" << (extra ? "ok" : "chyba")
              << " mechanika=" << (drive ? "ok" : "chyba")
              << " hodiny=" << (clock ? "ok" : "chyba")
              << " alu=" << (alu ? "ok" : "chyba") << "\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"power") {
    PowerOffState seen;
    const bool passed = CheckPowerOff(*machine, seen);
    std::cout << (passed ? "PASS" : "FAIL") << " mode=POWER"
              << " vypnute=" << (seen.off ? "ano" : "nie") << " C45A=" << std::hex
              << static_cast<unsigned>(seen.marker) << std::dec << "\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"snimka") {
    const bool snapshot = CheckSnapshot(*machine, argv[1], argv[2]);
    const bool extra = CheckExtraRamSnapshot(argv[1]);
    const bool passed = snapshot && extra;
    std::cout << (passed ? "PASS" : "FAIL") << " mode=SNIMKA"
              << " ram=" << (snapshot ? "ok" : "chyba")
              << " banka4=" << (extra ? "ok" : "chyba") << "\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"kbd") {
    const auto booted = BootedSnapshot(*machine);
    const bool keys = CheckKeyboard(*machine, *booted);
    const bool braille = CheckBraille(*machine, *booted) &&
                         CheckBrailleShiftSpace(*machine, *booted) &&
                         CheckBrailleShiftStopsSpeech(*machine, *booted);
    const bool tap = CheckShiftTap(*machine, *booted);
    const bool quick = CheckQuickTap(*machine, *booted);
    const bool pc = CheckPcKeyboard(*machine);
    const bool altgr = CheckAltGr(*machine, *booted);
    const bool passed = keys && braille && tap && quick && pc && altgr;
    std::cout << (passed ? "PASS" : "FAIL") << " mode=KBD"
              << " klavesy=" << (keys ? "ok" : "chyba")
              << " braille=" << (braille ? "ok" : "chyba")
              << " tuknutie=" << (tap ? "ok" : "chyba")
              << " rychle=" << (quick ? "ok" : "chyba")
              << " pc=" << (pc ? "ok" : "chyba")
              << " altgr=" << (altgr ? "ok" : "chyba") << "\n";
    return passed ? 0 : 1;
  }

  if (std::wstring(argv[3]) == L"akord") {
    const auto booted = BootedSnapshot(*machine);
    const bool building = CheckChordBuilding(*machine, *booted);
    const bool fast = CheckFastChords(*machine, *booted);
    const bool every = CheckEveryChordAtSpeed(*machine, *booted);
    const bool passed = building && fast && every;
    std::cout << (passed ? "PASS" : "FAIL") << " mode=AKORD"
              << " skladanie=" << (building ? "ok" : "chyba")
              << " rychle=" << (fast ? "ok" : "chyba")
              << " vsetky=" << (every ? "ok" : "chyba") << "\n";
    return passed ? 0 : 1;
  }

  // Emulator uz neparkuje -- ROM na klaves caka tocenim ako skutocny stroj --
  // takze "Step() vratil false" uz nie je signal, ze si stroj pyta vstup.
  // Nahradou je ticho: dalsi klaves ide az ked stroj pol sekundy nic nevypisal.
  const uint64_t kQuiet = EurekaMachine::kCpuHz / 2;
  const unsigned kSteps = basic ? 3u : 2u;
  // Stepped through a session only for WaitingForKey: it is what tells when
  // LOAD is over.  Console, speech and audio come from the session too, since
  // its Step takes them out of the machine.
  eureka::Session session(*machine);
  std::vector<uint8_t> console;
  uint64_t lastOut = EurekaMachine::kCpuHz * 3;  // nechaj stroj nabehnut
  unsigned fed = 0;
  bool typed = true;
  uint64_t runStarted = 0;
  // RUN waits for LOAD to be over -- the firmware waiting for a key again --
  // not for a pause.  Through the ROM's own disk driver (EA4_BEZ_SKRATKY,
  // HANDOFF 6.54) a load has pauses of its own, over half a second each, and
  // BASIC says "hotovo" for the typed line before it has even searched, so
  // neither silence nor that word marks the end.
  std::size_t runConsoleAt = 0;
  // A ceiling for a machine that never gets there; the loop leaves as soon as
  // it has what it waits for, so the BIOS bypass is no slower for it.
  constexpr uint64_t kLimit = 400'000'000;
  while (machine->instructions() < kLimit) {
    auto chunk = session.TakeConsole();
    if (!chunk.empty()) {
      console.insert(console.end(), chunk.begin(), chunk.end());
      lastOut = machine->cycles();
    }
    const bool loaded = fed != 2 || session.WaitingForKey();
    if (fed < kSteps && machine->cycles() > lastOut + kQuiet && loaded) {
      lastOut = machine->cycles();
      if (fed == 0) machine->QueueKey(basic ? 0xc5 : 0xd6);
      else if (fed == 1)
        typed = Type(*machine, basic ? "LOAD \"BEEP\"\r" : "READ\r");
      else {
        typed = Type(*machine, "RUN\r");
        runStarted = machine->instructions();
        runConsoleAt = console.size();
      }
      if (!typed) break;
      ++fed;
    }
    // A machine that has switched itself off never executes again, so the
    // instruction and cycle counters stop moving: without this the loop's own
    // deadlines can never come due and the test hangs instead of failing.
    if (!session.Step() && machine->powered_off()) break;
    // Five million after RUN once BASIC has said "hotovo" to it, up to fifty
    // if it has not: the ROM's own disk driver (EA4_BEZ_SKRATKY) takes
    // longer.  The search runs only once five million have passed, not on
    // every instruction.
    if (basic && runStarted) {
      const uint64_t after = machine->instructions() - runStarted;
      if (after > 50'000'000) break;
      if (after > 5'000'000 &&
          Contains(std::vector<uint8_t>(console.begin() + runConsoleAt, console.end()), "hotovo"))
        break;
    }
    // Done once the program has asked its question and gone quiet -- not at
    // the first quiet, which the ROM's own driver has in the middle of a load.
    if (!basic && fed >= kSteps && machine->cycles() > lastOut + 3 * kQuiet &&
        Contains(console, "Read which file?"))
      break;
  }

  const auto speech = session.TakeSpeech();
  const auto audio = session.TakeAudio();
  // The console is checked by content, not by length.  A byte count passed
  // happily while every character was being emitted twice ("hhoottoovvoo").
  const bool passed = typed && (basic
      ? fed >= 3 && machine->debug_bios_reads() >= 60 &&
            Contains(speech, "hotovo") && Contains(console, "hotovo") &&
            Contains(console, "RUN") && runStarted != 0 && audio.size() > 200000
      : fed >= 2 && machine->debug_bios_reads() >= 150 &&
            Contains(speech, "Read which file?") &&
            Contains(console, "Read which file?"));
  const bool switched = basic || (passed && CheckFaithfulSwitch(*machine, session));
  std::cout << (passed && switched ? "PASS" : "FAIL")
            << " mode=" << (basic ? "BAS" : "COM")
            << (basic ? "" : switched ? " prepnutie=ok" : " prepnutie=chyba")
            << " instructions=" << machine->instructions()
            << " bios_reads=" << machine->debug_bios_reads()
            << " console=" << console.size()
            << " speech=" << speech.size()
            << " audio=" << audio.size() << "\n";
  return passed && switched ? 0 : 1;
}
