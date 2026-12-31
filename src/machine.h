#ifndef EUREKA_MACHINE_FULL_H
#define EUREKA_MACHINE_FULL_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "diagnostics.h"
#include "serial_link.h"
#include "sliders.h"
#include "virtual_disk.h"

extern "C" {
#include "z80.h"
}

class EurekaMachine {
 public:
  static constexpr uint32_t kCpuHz = 6144000;
  static constexpr uint32_t kAudioHz = 48000;
  // The HD64180 drives 19 address lines, so physical addresses wrap at 80000h.
  // Every memory map in the Technical Manual (Appendix E) fits inside that
  // window, and the highest bank value this ROM ever loads is 70h.
  static constexpr uint32_t kPhysicalMask = 0x7ffff;
  static constexpr std::size_t kPhysicalSize = kPhysicalMask + 1;
  static constexpr std::size_t kRomSize = 0x40000;
  // Lowest physical address the machine treats as writable RAM.  Every memory
  // map in Appendix E puts RAM at 50000h, but this Czech image is its own
  // layout: it loads bank values up to 70h and --diag reports no dropped
  // writes with RAM here, so RAM occupies the top 64K of the 19-bit space.
  static constexpr uint32_t kRamBase = 0x70000;
  // The same 64K answers at 50000h, where SYSJUMPS.11 puts the RAM of every
  // Standard Eureka.  The firmware never goes there (HANDOFF 6.44), but a
  // program from disk may: MEM.COM lands its DMA reads of the EPROM in bank 5
  // and picks the byte up from its own variables at 7xxxxh, and it works on a
  // real Czech machine (HANDOFF 6.48).  memory_ keeps the one copy at kRamBase.
  static constexpr uint32_t kRamMirrorBase = 0x50000;
  static constexpr uint32_t kRamWindowMask = 0x70000;
  // An optional second 64K at 40000h.  No Eureka left the factory with it; a
  // service fitted it into some machines, and programs from disk that know
  // about it map it in through CBR or BBR -- the firmware never does (HANDOFF
  // 6.44).  A17 is not decoded for it either, so it answers at 60000h the way
  // the standard RAM answers at 50000h, and memory_ keeps the one copy at
  // kExtraRamBase.  Off unless the host asks for it (SetExtraRam).
  static constexpr uint32_t kExtraRamBase = 0x40000;
  static constexpr uint32_t kExtraRamMirrorBase = 0x60000;
  static constexpr std::size_t kExtraRamBytes = 0x10000;
  // How much of memory_ a snapshot carries: everything from kRamBase up.
  static constexpr std::size_t kRamSnapshotBytes = kPhysicalSize - kRamBase;

  bool LoadRom(const std::filesystem::path& path, std::wstring& error);
  // Fits or removes the extra 64K at 40000h (kExtraRamBase).  Removing it
  // clears it, as pulling the module would; fitting it finds it empty.
  void SetExtraRam(bool fitted);
  bool extra_ram() const { return extraRam_; }
  // tooBig is passed straight through to VirtualDisk::Mount: see there for
  // why the one refusal the host can act on is a value and not a string.
  bool MountDisk(const std::filesystem::path& folder, std::wstring& error,
                 bool* tooBig = nullptr);
  void CreateEmptyDisk(bool formatted = true) {
    disk_.CreateEmpty(formatted);
    ForgetFormattedTrack();
  }
  void EjectDisk();
  // Puts a whole diskette in, image and all.  This is how one comes back out
  // of the stash: an unsaved diskette exists nowhere else, so
  // taking it out of the drive has to mean putting it somewhere, not
  // destroying it.  Everything a mount resets is reset here too.
  void InsertDisk(const VirtualDisk& disk) {
    disk_ = disk;
    ForgetFormattedTrack();
  }
  bool FlushDisk(std::wstring& error) { return disk_.Flush(error); }
  // Save As: writes the diskette out and keeps that folder as its home.  See
  // VirtualDisk::SaveAs -- after this the diskette is saved, not merely
  // copied, and the caller has to say so.
  bool SaveDiskAs(const std::filesystem::path& folder, std::wstring& error) {
    return disk_.SaveAs(folder, error);
  }
  // The write protect notch.  Reaching the guest through the controller's
  // status bit 6, so the firmware finds out the way it does on the hardware
  // and says "disk je chraneno proti zapisu" itself (the string is at 13D5E).
  void SetDiskWriteProtected(bool protect) { disk_.set_write_protected(protect); }
  bool DiskWriteProtected() const { return disk_.write_protected(); }
  // True once the guest has written and then left the disk alone long enough
  // that the image is a consistent filesystem again.  Writing it back on a
  // fixed timer instead would catch CP/M mid-update, and a directory entry
  // erased on the way to being rewritten reads as a deleted file.
  bool DiskSettled() const;
  // True when the host may swap the diskette without tearing anything.  Not
  // the same question as DiskSettled, which is about there being something to
  // write back: a clean disk is swappable and never settles.
  bool DiskSwappable() const;
  // A cold start: the RAM above the ROM window, the clock chip's eight bytes
  // and the cycle counter all go, so the firmware initialises from scratch.
  // The hardware has one of these too, and it is not the on/off chord: the
  // power cut-off switch of INSTALL.2, the recessed "piano key" that disables
  // the battery, after which "all memory and the Real Time Clock will be
  // cleared when the machine is next switched on".  That sentence is why this
  // clears rtcRam_ as well as memory_.
  void Reset();
  // A warm start: the same as Reset for everything on the switched supply --
  // MMU, timers, peripherals, the CPU -- but memory_ above the ROM, rtcRam_
  // and the cycle counter survive it.  That is the hardware: on the real
  // Eureka the RAM and the clock have a supply of their own that switching
  // off never cuts (GLOSSARY.TXT), so the boot code finds magic 55AAh still at
  // C45Bh, skips the wipe at 1805E and comes up where the user left it.
  //
  // It is a separate entry point rather than a flag on Reset because the two
  // differ in what they keep, not in what they do; see HANDOFF 6.15 and 6.31.
  void PowerOn();

  // The clock chip's own interrupt pin closing the power switch: on the real
  // hardware the RTC's line does not reach the CPU at all, it reaches pwr_stb,
  // which is why .go_to_sleep programs the RTC before it cuts the supply and
  // a switched-off machine can still be found by an alarm (HARDWARE.1.txt,
  // GLOSSARY.TXT, SYSJUMPS.11).  A no-op while the machine is on, or while
  // rtc_mask bit 0 or the interrupt enable in rtc_command is off (HANDOFF
  // 6.63); otherwise the same edge test
  // UpdateRtcEvents uses, so a comparator that stays true for a whole minute
  // wakes the machine once, not every poll.  Returns true on the tick it
  // switched the machine on, so the caller can keep whatever it announces
  // quiet -- this is the Eureka speaking, not a mode change.
  bool WakeOnAlarm();

  // Replaces this machine's whole state with a copy of another's: memory,
  // CPU, ports, disk, queues, everything.  Every member is a value type, so
  // the copy is memberwise; the one thing it cannot carry across is
  // cpu_.userdata, which has to point at whichever machine now owns the
  // state -- the same fixup Reset does at 184.
  //
  // This is for tests that need a machine in a known state without paying for
  // a boot to get there.  CheckKeyboard presses 38 keys and each one has to
  // start from the same place, which used to mean 38 boots.
  void CopyStateFrom(const EurekaMachine& other);

  // How LoadSnapshot fared.  Only kOk means RAM and the clock bytes were put
  // back and the caller should PowerOn(); on anything else the machine is
  // untouched and the caller cold-starts, asking the user first for
  // kRomMismatch and kCorrupt (ea4-9fq).
  enum class SnapshotResult { kOk, kMissing, kCorrupt, kRomMismatch };

  // Writes RAM (everything above kRamBase), the clock chip's eight bytes and an
  // MD5 of the loaded ROM to path.  The host calls this once the machine has
  // switched itself off: on the real Eureka that supply is never cut, so the
  // state has to outlive the process too (HANDOFF 6.15).
  bool SaveSnapshot(const std::filesystem::path& path,
                    std::wstring& error) const;

  // Reads one back.  On kOk memory_ above kRamBase and rtcRam_ hold the saved
  // bytes; the caller should then PowerOn() rather than Reset(), so the boot
  // finds magic 55AAh still at C45Bh, skips the wipe at 1805E and comes up
  // where the user left it.  A snapshot written under a different ROM is
  // refused: it is full of pointers into FCBs and the directory that would now
  // aim elsewhere.  The clock's eight bytes ride along because they are not in
  // memory_ and PowerOn would otherwise leave last boot's alarm in them.
  SnapshotResult LoadSnapshot(const std::filesystem::path& path,
                              std::wstring& error);

  // The extra module (SetExtraRam) keeps its contents across power-off as the
  // standard RAM does, but in a file of its own: the main snapshot has to stay
  // byte for byte what versions without the module accept, or they would call
  // it corrupt and offer to delete it (HANDOFF 6.51).  Nothing ties the two
  // files together on purpose -- a version without the module cannot write
  // bank 4, so the file still holds what the module last held.
  bool SaveExtraRamSnapshot(const std::filesystem::path& path,
                            std::wstring& error) const;
  // kOk fills the module; kMissing and kCorrupt leave it as it was, which at
  // start-up is empty.  Only with the module fitted -- without it the file is
  // not read and kMissing comes back.
  SnapshotResult LoadExtraRamSnapshot(const std::filesystem::path& path,
                                      std::wstring& error);

  // False only once the machine has switched itself off.  The CPU is never
  // parked otherwise: the ROM waits for a key by spinning in its own event
  // dispatcher, exactly as the hardware does, so nothing here has to guess
  // when the machine is idle.
  bool Step();

  // True once the firmware has touched pwr_stb (port B8h) and the machine has
  // cut its own power.  Nothing runs after that until Reset(); on the real
  // Eureka the power supply is off and only RAM and the clock stay alive.
  bool powered_off() const { return poweredOff_; }
  // What the firmware left in C45Ah on the way out.  FFh means it powered down
  // deliberately (1D141).  It does NOT mean "resume": the boot code reads it at
  // 180CB only after finding an alarm event in rtc_status (bit 0, saved to
  // 0040h at 18011), and then JP NZ,CFD9h goes to the power-down routine again
  // -- an alarm wakes a switched-off machine, the firmware serves it and puts
  // it back to sleep.  A key answering the alarm clears the byte first, so an
  // answered alarm stays on (HANDOFF 6.32).  Switching on by hand takes the
  // other branch and clears
  // the byte at 180D6.  What actually makes a machine resume where the user
  // was is RAM surviving with magic 55AAh intact at C45Bh; see HANDOFF 6.15.
  uint8_t power_down_marker() const { return Peek(0xc45a); }
  // Presses one of the twenty keys the machine has: the Eureka key codes of
  // KB.LIB, all of which have bit 7 set.  Anything else is not a key on this
  // machine and is ignored -- text is typed with QueueText.
  void QueueKey(uint8_t key);
  // Optional counterpart of QueueKey for hosts that see key releases: it ends
  // the emulated press early.  Without it a key still comes up on its own.
  void ReleaseKey(uint8_t key);
  // All four cursor keys at once (8Fh, k_udlr): the machine's off switch, from
  // the Main Menu, checked at 18154.  A host that offers "switch off" as a
  // command calls this rather than building the chord itself -- there is one
  // way to get it wrong and it is quiet.  Following the press with ReleaseKey
  // takes the "let go before the first scan" branch there, which cuts the
  // press from kPressMs to kMinPressMs; measured while that was 40 ms, the
  // ROM then never saw the chord at all and C45Ah stayed 00 instead of FFh
  // (the four-tick count of HANDOFF 6.57).  Nobody is holding a key
  // when a menu item is chosen, so there is nothing to let go of: the press
  // ends on its own.
  void PressPowerOffChord() { QueueKey(0x8f); }
  // Presses a braille chord on the dot keys: bit 0 is dot 3, bit 1 dot 2,
  // bit 2 dot 1, bit 3 dot 4, bit 4 dot 5, bit 5 dot 6, bit 7 the space bar.
  // Shift is the keyboard's own twentieth key on row 8Ch and is part of the
  // chord: it capitalises a letter and turns the bare space bar into Escape.
  // The machine turns the pattern into a character itself.
  void PressBraille(uint8_t dots, bool shift = false);
  // Sets which of the nineteen non-shift membrane keys the host currently
  // believes are physically down, as the port rows they read as: row0 is
  // 89h's six dots plus the space bar in bit 7, row1 is 8Ah's eight function
  // keys, row2 is 8Ch's four cursor bits.  Unlike PressMembraneKey and
  // PressBraille this is not a deliberate act with a beginning and an end --
  // it is the matrix state itself, generalising what membraneShift_ has
  // always done for the twentieth key: ORed onto the ports at read time
  // rather than played out as a scripted press and release, because the ROM's
  // own scan at 1D1AE is what decides what a live matrix state means, not
  // this call.  Queued through the same debounce gate as the frame queue --
  // see the implementation -- so a state that lasted less than one scan is
  // never dropped, only made to last exactly one.
  void HoldMembrane(uint8_t row0, uint8_t row1, uint8_t row2);
  // Holds the shift key down, or lets it go.  It is a key of its own and the
  // machine watches it as one: the speech sample loop at 0063D compares all
  // three rows against their shadows on every DAC sample and aborts the
  // utterance the moment a row carries a bit its shadow lacks (spabrt, C620h,
  // set at 1D21F on the same edge).  SYSJUMPS.11 names that use outright --
  // the word processor works out from it which word it had reached when
  // "continuous speak" was stopped.  A shift that only ever rides along inside
  // a chord never makes that edge, so pausing speech with it needs the key to
  // be held, not passed as a flag.  Kept as its own bit, ORed onto row 8Ch
  // beside HoldMembrane's queue rather than folded into it, because nothing
  // above debounces it: shift has never needed the minimum-dwell queue the
  // other nineteen keys do, and giving it one would only add a step between a
  // press and the ROM noticing it stopped speech.
  //
  // Ends a TapShift still in progress, whichever way it sets the key: the host
  // calls this on every key event to bring shift in line with what is really
  // held, and a key typed right after a tap must not come out shifted.
  void HoldShift(bool down) {
    membraneShift_ = down;
    shiftTapUntil_ = 0;
  }
  // Presses shift and lets it go again on its own, in guest time.  This is the
  // emulator's tap on Ctrl (HANDOFF 6.35): pausing NVDA with it is a reflex,
  // and on either keyboard the machine has one key that stops speech and a
  // tune without doing anything else -- shift on the membrane.  The PC keyboard
  // has none; its shift and Ctrl deliver no code, so nothing gets stopped
  // (hardware-map.md, "Aj externá klávesnica zastaví reč").  The membrane is
  // still there with the PC keyboard plugged in, so the tap works for both.
  void TapShift();
  // Hands one IBM PC scan code to the optional QWERTY keyboard on the clocked
  // serial port: XT set 1, so a make code is below 80h, a break code is the
  // make code with bit 7 set, and E0h prefixes the grey keys.  The ROM does
  // the whole translation itself, layout and modifiers included.
  void QueueScanCode(uint8_t code);
  // Types text on that same keyboard.  The characters are in the machine's own
  // charset (Kamenicky), and the keys they sit on come from the ROM's tables,
  // not from a layout of ours -- see BuildKeyboardLayout.  A character with no
  // key anywhere in them is refused: the call types *nothing*, returns false
  // and leaves the offending byte in *unmapped.  Typing the rest of the line
  // around it would leave the machine holding half a command and the caller
  // chasing the failure somewhere else entirely.
  bool QueueText(const std::string& text, uint8_t* unmapped = nullptr);
  std::vector<uint8_t> TakeConsoleOutput();
  std::vector<uint8_t> TakeSpeechInput();
  std::vector<int16_t> TakeAudio();

  // What the drive's mechanics did, for a drive sound to be built on
  // (HANDOFF 6.54).  It is the drive, not the controller: ordinary file I/O
  // never reaches the WD1772 because InterceptBios answers BIOS 13 and 14
  // itself, so both paths report here in one vocabulary, and a consumer never
  // has to reconcile two sources.  Recording changes nothing the guest sees.
  struct DriveEvent {
    enum class Kind : uint8_t {
      kSeek,    // the head moved from `from` to `to`
      kRead,    // a transfer off the surface at `to`, `side`
      kWrite,   // a transfer onto it
      kFormat,  // Write Track: one whole revolution laid down
      // A stopped motor starting to spin up, with the drive's timing on: the
      // controller waits six revolutions before it does anything else.
      kSpinUp,
    };
    Kind kind;
    uint64_t cycle;
    uint8_t from;
    uint8_t to;
    uint8_t side;
    // r1r0 of the Type I command that moved the head, kSeek only.  Kept raw
    // rather than in milliseconds: on the WD1772-02 (SERVICE.3, U14) 00 is
    // 6 ms per step, but the meaning is the chip's, and a consumer should
    // translate it in one place.
    uint8_t stepRate;
    // Bytes that pass under the head, for a transfer: what turns the event
    // into rotation time.  The two paths move very different amounts -- a
    // BIOS record is 128, a controller sector 512, a verify only the six of
    // an ID field and Write Track the whole raw track -- so one fixed time
    // per event would be wrong by a factor of four on one of them.
    uint16_t bytes;
  };
  std::vector<DriveEvent> TakeDriveEvents();

  uint64_t cycles() const { return cycles_; }
  uint64_t instructions() const { return instructions_; }
  uint16_t pc() const { return cpu_.pc; }
  uint8_t cbar() const { return cbar_; }
  uint8_t cbr() const { return cbr_; }
  uint8_t bbr() const { return bbr_; }
  uint32_t physical_pc() const { return PhysicalAddress(cpu_.pc); }
  uint16_t sp() const { return cpu_.sp; }
  uint8_t a() const { return cpu_.a; }
  bool zero_flag() const { return cpu_.zf; }
  std::size_t queued_keys() const {
    // holdState_ itself does not count: a finger resting on a key is not
    // something still in flight, it is the matrix sitting in a steady state,
    // and a "run until idle" loop must be able to see that state as idle.
    return membraneFrames_.size() + holdQueue_.size() + csioRx_.size();
  }
  // Moves the clock the RTC reports, in seconds, without touching the host's.
  // The Eureka's clock is the host clock, which is what a user wants and what
  // makes anything waiting for a time untestable: a test for the alarm would
  // have to sit out the wait in real time.  Nothing but tests sets this.
  void SetRtcOffset(int64_t seconds) { rtcOffset_ = seconds; }
  // The two sliders (sliders.h).  The rate pot is an input the firmware reads
  // through comparator vm1, given here on the DAC's scale; the volume is a
  // gain after the whole output stage, which the firmware cannot see.  Neither
  // Reset nor PowerOn touches them: they stay where the fingers left them.
  void SetRatePot(uint8_t level) { ratePot_ = level; }
  void SetVolume(double gain) { volume_ = gain; }
  // A make-believe phone line: while it is on, the modem's carrier detect
  // (A8h bit 5) reports a tone all the time.  That is what the dialler waits
  // for at 19095 before it sends a single digit, so with it off the phone book
  // gives up with "neni oznamovaci ton" and nothing is heard.  A real line
  // would stop the tone once dialling starts, and a dial tone is not a
  // carrier; this one does neither, on purpose -- the owner chose it so the
  // mid-instruction entry MEM.COM reaches from 00000h, which never takes the
  // line off hook, gets past the wait as well (HANDOFF 6.49).  Neither Reset
  // nor PowerOn touches it: it is the socket, not the machine.
  void SetPhoneLine(bool connected) { phoneLine_ = connected; }
  // Whether InterceptBios answers the disk calls (BIOS 8, 10 to 14 and 16)
  // itself, at once and without the controller, or lets the ROM's own driver
  // run them through the WD1772.  On by default: it is fast and every test
  // was written against it.  Off is the way to the real drive's pace (HANDOFF
  // 6.54, step 4), and only safe to switch between disk calls -- a driver
  // half way through a transfer would lose the track or sector it was told.
  // Neither Reset nor PowerOn touches it.
  void SetBiosDiskBypass(bool on) { biosDiskBypass_ = on; }
  bool bios_disk_bypass() const { return biosDiskBypass_; }
  // The same switch for a running machine, which is the window's way (the
  // faithful drive in Settings, HANDOFF 6.54 step 4c): the change waits for
  // the firmware's key check at 18675h, which runs only while the machine
  // waits for a key -- never inside a disk operation, so never between the
  // track or sector a driver was told and the transfer -- and for no
  // controller command to be under way.  The ROM's driver keeps nothing over
  // from one operation to the next (it rereads the directory after a disk
  // swap, measured 4. 10. 2026), so that is as safe as swapping the diskette.
  // A machine that is switched off takes it at once.
  void RequestBiosDiskBypass(bool on);
  // What a new machine starts with, for a test that runs a whole mode
  // through the ROM's driver without finding every place it makes one.
  static void SetDefaultBiosDiskBypass(bool on) { defaultBiosDiskBypass_ = on; }
  // Plugs a cable into the RS-232 socket, or pulls it out with nullptr.  The
  // machine does not own it.  Without one CTS stays deasserted, which is the
  // right answer for a machine with nothing attached: "tiskarna neni
  // pripravena", "neni odezva".  Neither Reset nor PowerOn touches it: it is
  // the socket, not the machine.
  void SetSerialLink(SerialLink* link);

  uint8_t debug_peek(uint16_t address) const { return Peek(address); }
  // The alarm the firmware last armed: registers 190h-197h in port order, the
  // interrupt mask at 290h, and the events waiting to be read from it.
  uint8_t debug_rtc_ram(unsigned index) const { return rtcRam_[index & 7]; }
  uint8_t debug_rtc_mask() const { return rtcMask_; }
  uint8_t debug_rtc_status() const { return rtcStatus_; }
  // What the clock shows this instant, offset above included, in the same port
  // order as the alarm registers.  The question of ea4-oti is the gap between
  // the two, so whoever asks it has to be able to read both sides of it.
  std::array<uint8_t, 8> debug_rtc_now() const { return CurrentRtcRegisters(); }
  uint8_t debug_io(uint8_t port) const { return io_[port]; }
  // The DAC is not in io_ -- it is the one port whose value the model keeps
  // as sound rather than as a register -- so watching it needs its own way in.
  uint8_t debug_dac() const { return dac_; }
  // Writes, not changes: the tone generator hands the DAC a sample on every
  // PRT0 interrupt whether or not the value moved, so a dropped interrupt can
  // only be seen by counting the writes themselves.
  uint64_t debug_dac_writes() const { return dacWrites_; }
  // Drives the DAC by hand: puts value on the pin and lets it sit there for
  // the given number of CPU cycles, rendering audio as if the machine had
  // spent them.  Nothing else moves, so a test can feed the output stage a
  // waveform it chose and measure what came out -- which is the only way to
  // ask what the reconstruction does without the firmware's own signal in the
  // answer.  See CheckDacReconstruction.
  void debug_feed_dac(uint8_t value, uint32_t cycles) {
    dac_ = value;
    ++dacWrites_;
    RenderAudio(cycles);
  }
  // An OUT as a program would issue it, without assembling one into RAM.
  void debug_out(uint16_t port, uint8_t value) { WritePort(&cpu_, port, value); }
  // The matching IN.  Reading a port is not always free -- rtc_status clears
  // itself when read -- so this issues a real input cycle, side effects and all.
  uint8_t debug_in(uint16_t port) { return ReadPort(&cpu_, port); }
  // Hooks for the interrupt-sampling rule of HANDOFF 6.33 and 6.42.  They
  // exist to *build* the one situation that tells the right rule from the
  // wrong one -- timer 0 pending and enabled, with the very next instruction
  // switching it off -- because waiting for it is not an option: it arose 3
  // times in 542 824 interrupts and never once while a tune plays.
  void debug_set_pc(uint16_t address) { cpu_.pc = address; }
  void debug_set_a(uint8_t value) { cpu_.a = value; }
  void debug_set_hl(uint16_t value) {
    cpu_.h = static_cast<uint8_t>(value >> 8);
    cpu_.l = static_cast<uint8_t>(value);
  }
  bool debug_iff1() const { return cpu_.iff1 != 0; }
  // Accepting an interrupt clears IFF1, so two armed scenarios in a row need
  // this between them or the second one measures nothing.
  void debug_set_iff1(bool on) { cpu_.iff1 = on ? 1 : 0; }
  void debug_make_timer0_pending();
  // Writes through the MMU exactly as the guest would, so a test can put an
  // instruction somewhere and run it.  Reaching for one in the ROM instead
  // does not work: with the firmware's own mapping, logical 027Ch is physical
  // 7027Ch and the routine there is not reachable at all.
  void debug_poke(uint16_t address, uint8_t value);
  uint64_t debug_bios_reads() const { return biosReads_; }
  uint16_t debug_bios_track() const { return biosTrack_; }
  uint16_t debug_bios_sector() const { return biosSector_; }
  const VirtualDisk& disk() const { return disk_; }
  Diagnostics& diagnostics() { return diag_; }

 private:
  void PowerDown();
  // Sets cpu_.m1_wait to what the board's M1 wait adds on top of MWI, from
  // OMCR and DCNTL.  Called after z80_init and on every write to either.
  void UpdateM1Wait();

  static uint8_t ReadMemory(void* context, uint16_t logical);
  static void WriteMemory(void* context, uint16_t logical, uint8_t value);
  static uint8_t ReadPort(z80* cpu, uint16_t port);
  static uint8_t ReadPortInner(z80* cpu, uint16_t port);
  static void WritePort(z80* cpu, uint16_t port, uint8_t value);
  // What the CPU core calls: the port access plus its wait states.  The DMA
  // calls ReadPort and WritePort directly.
  static uint8_t CpuReadPort(z80* cpu, uint16_t port);
  static void CpuWritePort(z80* cpu, uint16_t port, uint8_t value);
  static void ChargeIoWaits(z80* cpu, uint16_t port);

  uint32_t PhysicalAddress(uint16_t logical) const;
  // Maps a mirror address onto the copy memory_ keeps: 5xxxxh onto 7xxxxh
  // always, 6xxxxh onto 4xxxxh when the extra RAM is fitted.
  uint32_t Fold(uint32_t physical) const {
    switch (physical & kRamWindowMask) {
      case kRamMirrorBase:
        return physical + (kRamBase - kRamMirrorBase);
      case kExtraRamMirrorBase:
        return extraRam_ ? physical - (kExtraRamMirrorBase - kExtraRamBase)
                         : physical;
      default:
        return physical;
    }
  }
  // Every memory access, CPU or DMA, goes through these two, so the RAM mirror
  // has only one place to be forgotten in.
  uint8_t ReadPhysical(uint32_t physical) const { return memory_[Fold(physical)]; }
  void WritePhysical(uint32_t physical, uint8_t value, uint16_t pc);
  uint8_t Peek(uint16_t logical) const;
  void Poke(uint16_t logical, uint8_t value);
  uint16_t PeekWord(uint16_t logical) const;
  void ReturnFromCall();
  bool InterceptBios();
  uint8_t DiskFailure(bool writing) const;
  void Advance(uint32_t cpuCycles);
  uint32_t RefreshCycles(uint32_t cpuCycles);
  void ScheduleInterrupt();
  void RenderAudio(uint32_t cpuCycles);
  uint16_t TimerReload(unsigned channel) const;
  uint8_t ReadTimerData(unsigned channel, bool high);
  void WriteTimerData(unsigned channel, bool high, uint8_t value);
  void RunDma0();
  void RunDma1();
  bool FdcWantsDma() const;
  void MaybeRunDma1();

  void StartFdcCommand(uint8_t command);
  // What the command does, carried out at once.  StartFdcCommand calls it
  // straight away, or -- with the drive's timing on -- leaves the controller
  // BUSY and Step calls it when the WD1772 would have finished (HANDOFF 6.54,
  // step 4b).
  void ExecuteFdcCommand(uint8_t command);
  // How long the WD1772 takes over `command` from now: spin-up, steps, the
  // wait for the sector to come round and the bytes that pass under the head.
  uint64_t FdcCommandTime(uint8_t command) const;
  // Cycles from `at` until byte `position` of the raw track (index = 0) is
  // under the head.
  static uint64_t CyclesUntilTrackByte(uint64_t at, unsigned position);
  // Whether the index hole is passing the sensor at this moment.
  bool IndexPulse() const;
  bool FdcTimed() const { return !biosDiskBypass_; }
  void ForgetFormattedTrack();
  uint8_t TypeOneStatus(uint8_t command) const;
  uint8_t ReadFdcData();
  void WriteFdcData(uint8_t value);
  uint8_t ReadRtc(uint16_t port) const;
  void SampleRtc() const;
  std::array<uint8_t, 8> CurrentRtcRegisters() const;
  bool RtcAlarmMatches(const std::array<uint8_t, 8>& now) const;
  void UpdateRtcEvents();
  uint8_t ReadInputBuffer() const;
  void PumpCsio();
  uint32_t Asci1BitCycles() const;
  uint32_t Asci1CharacterCycles() const;
  uint8_t Asci1DataMask() const;
  LineFormat Asci1LineFormat() const;
  void NotifyLineFormat();
  uint8_t ReadAsci1Status() const;
  bool Asci1Interrupt() const;
  void PumpAsci1();
  uint8_t ReadMembraneKeyboard(uint8_t port);
  void PressMembraneKey(uint8_t key);
  bool MembraneBusy() const;
  // Which of the ROM's three translation tables a scan code is looked up in.
  enum class ScanModifier { kNone, kShift, kAltGr };
  // What the ROM would make of one scan code held with one modifier, or 0 if
  // that combination produces no character at all.  It follows the decoder at
  // 1DD63 branch for branch rather than just indexing a table, because the
  // branches are where the layout really lives.
  uint8_t TranslatedScanCode(uint8_t code, ScanModifier modifier) const;
  // Runs the decoder backwards over every scan code and every modifier, so
  // typing a character means pressing the key the ROM itself would have read
  // it from.  Called once the image is loaded; the tables are in it.
  void BuildKeyboardLayout();

  z80 cpu_{};
  std::array<uint8_t, kPhysicalSize> memory_{};
  std::array<uint8_t, 256> io_{};
  // Alarm registers, ports 190h-197h: the time the RTC compares the clock
  // against, in the same order as the clock registers.  80h in a field means
  // "do not compare this one".
  std::array<uint8_t, 8> rtcRam_{};
  // Snapshot of the clock taken when the firmware reads rtc_100th; see ReadRtc.
  mutable std::array<uint8_t, 8> rtcRegisters_{};
  mutable bool rtcLatched_ = false;
  uint8_t rtcMask_ = 0;      // 290h written: which events raise the interrupt
  uint8_t rtcCommand_ = 0;   // 291h: crystal, 12/24h, run, interrupt pin
  uint8_t rtcStatus_ = 0;    // 290h read: events since the last read
  bool rtcAlarmMatched_ = false;
  bool rtcEventsPrimed_ = false;
  std::array<uint8_t, 8> rtcPrevious_{};
  uint64_t rtcNextPoll_ = 0;
  int64_t rtcOffset_ = 0;
  VirtualDisk disk_;
  uint64_t lastDiskWrite_ = 0;
  Diagnostics diag_;

  uint8_t cbar_ = 0xf0;
  uint8_t cbr_ = 0;
  uint8_t bbr_ = 0;
  uint8_t outputLatch_ = 0;
  uint8_t dac_ = 0x80;
  uint64_t dacWrites_ = 0;
  bool romLoaded_ = false;
  bool extraRam_ = false;

  uint64_t cycles_ = 0;
  uint64_t instructions_ = 0;
  uint64_t timerAccum_[2]{};
  // Clocks since the last DRAM refresh cycle; see RefreshCycles.
  uint32_t refreshTimer_ = 0;
  uint16_t timerCurrent_[2]{0xffff, 0xffff};
  bool timerControlRead_[2]{};
  bool timerPending_[2]{};
  uint64_t audioPhase_ = 0;
  // The DAC's held level integrated over the output sample being built, in
  // level times CPU cycles; see RenderAudio for why it is not sampled.
  double audioAcc_ = 0.0;
  std::vector<int16_t> audio_;

  // One scanned state of the 20-key braille keyboard.  The rows are the three
  // read-only ports of Appendix H; the ROM decides which is which, and it
  // disagrees with the manual's prose: 1D41F masks 89h with 3Fh to get the six
  // braille dots and 1D206 masks 8Ch with 0Fh to ignore the shift key, which
  // is the row order KEYSCAN.MAC and the IOPORT.LIB equates describe.
  struct MembraneFrame {
    uint8_t row0 = 0;  // 89h: braille dots 1-6, bit 7 = space bar (ALT)
    uint8_t row1 = 0;  // 8Ah: function keys 1-8
    uint8_t row2 = 0;  // 8Ch: the four cursor keys, bit 6 = shift
    uint32_t cycles = 0;
    uint8_t key = 0;  // the Eureka code this frame presses; 0 = release
  };
  std::deque<MembraneFrame> membraneFrames_;
  MembraneFrame membraneState_;
  uint64_t membraneUntil_ = 0;
  // One requested state of HoldMembrane's live layer: the same three rows as
  // MembraneFrame, minus the fields that only mean something for a scripted
  // press (cycles, key).  A separate type rather than reusing MembraneFrame
  // so the two layers cannot be confused at a call site.
  struct MembraneHold {
    uint8_t row0 = 0;
    uint8_t row1 = 0;
    uint8_t row2 = 0;
    bool operator==(const MembraneHold&) const = default;
    // Every key `other` holds is held here too.
    bool Contains(const MembraneHold& other) const {
      return (row0 & other.row0) == other.row0 &&
             (row1 & other.row1) == other.row1 &&
             (row2 & other.row2) == other.row2;
    }
  };
  uint64_t membraneMinUntil_ = 0;
  uint8_t membraneHeldKey_ = 0;
  // Outside the frame queue on purpose: the frames are a sequence the machine
  // plays out, shift is a key the user is holding across all of them.
  bool membraneShift_ = false;
  // Shift reads as down until the cycle counter reaches this; set by TapShift.
  // Apart from membraneShift_ so that a tap does not stand in for a held key:
  // HoldShift ends it without having to know one is running.
  uint64_t shiftTapUntil_ = 0;
  // The live matrix state HoldMembrane sets, for the nineteen keys that are
  // not shift.  Only row0 and row1 and the low nibble of row2 are ever
  // written here -- HoldMembrane never touches row2 bit 6, which is
  // membraneShift_'s alone.  A small queue rather than one variable, because
  // a state change can arrive faster than the ROM's own scan: two changes
  // inside one heartbeat tick would otherwise let the ROM see only the
  // second.  Only a chord's peak and the trough between chords stay long
  // enough for the ROM to decode them (kHoldTurnMs); states on the way pass
  // at once -- holding every state 40 ms made the ROM wait 40 ms per finger
  // and sometimes take a partial chord (ea4-atx).  Ungrouped: this is the
  // fingers on the matrix right now, not a sequence the machine is playing
  // out, so
  // MembraneBusy and queued_keys count the queue, never holdState_ itself --
  // a finger left resting on a key must not stall a test's "run until idle"
  // loop the way a key actually in flight does.
  std::deque<MembraneHold> holdQueue_;
  MembraneHold holdState_;
  // When holdState_ went on the ports, and whether it was reached by adding
  // fingers -- together they say whether it is a turning point.
  uint64_t holdSince_ = 0;
  bool holdRising_ = false;
  bool poweredOff_ = false;
  std::vector<uint8_t> consoleOutput_;
  std::vector<uint8_t> speechInput_;
  static inline bool defaultBiosDiskBypass_ = true;
  bool biosDiskBypass_ = defaultBiosDiskBypass_;
  uint16_t biosTrack_ = 0;
  uint16_t biosSector_ = 0;
  uint16_t biosDma_ = 0x80;
  uint64_t biosReads_ = 0;

  uint8_t fdcStatus_ = 0;
  uint8_t fdcTrack_ = 0;
  uint8_t fdcSector_ = 1;
  uint8_t fdcCommand_ = 0;
  std::vector<uint8_t> fdcBuffer_;
  std::size_t fdcPosition_ = 0;
  bool fdcWriting_ = false;
  // The controller's INTRQ line.  It is tracked but deliberately not
  // readable anywhere: no external port carries it (Appendix H), and A8h
  // bit 1 in particular is the battery comparator, where reporting INTRQ
  // made every disk command fail as "slaba baterie".  Kept because it
  // records when the controller would actually raise the line, which is
  // what a future wiring to the Z180 interrupt inputs would need.
  bool fdcIntrq_ = false;
  // DE1 was set while the controller had no data to move; see MaybeRunDma1.
  bool dma1Armed_ = false;
  // Last direction a Type I step moved the head; a bare Step repeats it.
  int fdcStepDirection_ = 1;
  // Where the head physically is, which is not fdcTrack_.  That register is
  // the controller's belief and goes stale behind InterceptBios, which moves
  // nothing through it; the head is what the drive sound has to follow.
  // Nothing the guest can read depends on it.
  uint8_t headCylinder_ = 0;
  // Bounded: tests and the probe run for hundreds of millions of cycles
  // without ever draining it.  A format is about 400 events, so the cap only
  // ever drops what nobody was listening to.
  static constexpr std::size_t kMaxDriveEvents = 4096;
  std::deque<DriveEvent> driveEvents_;
  void RecordDrive(DriveEvent::Kind kind, uint8_t side, uint16_t bytes);
  void MoveHead(int cylinder, uint8_t stepRate);
  // Position of the last Write Track, so a verify read of it always succeeds.
  int fdcFormattedCylinder_ = -1;
  int fdcFormattedSide_ = -1;
  // Until when the WD1772's motor runs: nine index pulses at 300 rpm after
  // the last command, 1.8 s (StartFdcCommand).
  uint64_t fdcMotorUntil_ = 0;
  // One revolution at 300 rpm, and the motor's run-on of nine of them.
  static constexpr uint64_t kFdcRevolution = kCpuHz / 5;
  static constexpr uint64_t kFdcMotorRun = 9 * kFdcRevolution;
  // A command waiting for the moment the WD1772 would finish it.
  bool fdcPending_ = false;
  uint64_t fdcDoneAt_ = 0;
  // RequestBiosDiskBypass, until the machine is somewhere safe to take it.
  std::optional<bool> requestedBypass_;
  // When the head starts stepping for the pending command, after any
  // spin-up.  The seek is recorded with this time rather than the moment the
  // command ends, so the drive sound steps while the head does.
  uint64_t fdcStepsAt_ = 0;
  uint64_t seekEventAt_ = 0;
  // The clocked serial port, which is where the optional IBM PC keyboard
  // hangs.  CNTR bit 7 is EF (a byte has arrived and waits in TRDR), bit 6
  // EIE, bit 5 RE, bit 4 TE.
  std::deque<uint8_t> csioRx_;
  uint8_t csioData_ = 0;
  bool csioPending_ = false;
  uint64_t csioReadyAt_ = 0;
  // ASCI channel 1, the RS-232 socket.  The transmitter is double buffered as
  // on the chip: TDR holds what was written, the shift register what is going
  // out, and TDRE reads set while TDR is free.  Channel 0 (the modem) is still
  // only the idle status the ROM needs to boot.
  SerialLink* serialLink_ = nullptr;
  std::optional<uint8_t> asci1Tdr_;
  std::optional<uint8_t> asci1Shift_;
  uint64_t asci1ShiftDoneAt_ = 0;
  uint8_t asci1Rdr_ = 0;
  bool asci1Rdrf_ = false;
  uint64_t asci1RxReadyAt_ = 0;
  // What the cable was last told, so that it hears about a change only once.
  std::optional<LineFormat> linkFormat_;
  // The keyboard the ROM expects, worked out from its own tables: for each
  // character of the machine's charset, the scan code that types it and the
  // modifier that has to be held down.  code 0 means the character is not on
  // this keyboard at all.
  struct TypedKey {
    uint8_t code = 0;
    ScanModifier modifier = ScanModifier::kNone;
  };
  std::array<TypedKey, 256> typedKeys_{};
  // Positions of the two modifiers themselves, also taken from the tables and
  // not assumed; 0 means the image has no such key and the characters that
  // need it stay unreachable.
  uint8_t shiftScanCode_ = 0;
  uint8_t altGrScanCode_ = 0;
  // Reconstruction filter state; see RenderAudio.
  double audioState_[2] = {};
  double couplingState_[2] = {};
  uint8_t ratePot_ = sliders::RatePotLevel(sliders::kRateDefault);
  double volume_ = 1.0;
  bool phoneLine_ = false;
};

#endif
