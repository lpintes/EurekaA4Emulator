; CLKTEST.COM -- asks the clock chip of a real Eureka A4 (ICM7170, U17) how it
; behaves where its datasheet and the emulator's model disagree (HANDOFF 6.63).
; It logs raw register values to CLKnn.TXT and gives no verdicts.
;
; Build: tools/clktest/build.sh (GNU binutils for Z80, -march=z180).
;
; Safety:
;  - the time counters 90h-97h are only read, never written;
;  - the command register only gets 0Ch or 1Ch, so the clock never stops;
;  - interrupts are off while the alarm and mask registers hold test values,
;    or the heartbeat would read (and clear) the status and serve a test alarm
;    to the diary;
;  - afterwards the old alarm registers go back and the ROM's schedule_alarm
;    sets the clock up again from the diary.

        .equ    BDOS, 0x0005
        .equ    PRINT, 9                ; BDOS: print string up to '$'
        .equ    FOPEN, 15
        .equ    FCLOSE, 16
        .equ    FWRITE, 21              ; write sequential, 128 bytes
        .equ    FMAKE, 22
        .equ    SETDMA, 26

        ; HD64180 MMU registers
        .equ    BBR, 0x39
        .equ    CBAR, 0x3a

        ; ICM7170, IOPORT.LIB.  16-bit port numbers.
        .equ    RTC_100TH, 0x0090       ; reading it latches the other counters
        .equ    ALARM_RAM, 0x0190
        .equ    RTC_STATUS, 0x0290      ; read
        .equ    RTC_MASK, 0x0290        ; write
        .equ    RTC_COMMAND, 0x0291
        .equ    CMD_RUN, 0x0c           ; run, 24 h, 32 kHz, interrupt off
        .equ    CMD_RUN_INT, 0x1c       ; the same, interrupt on

        ; SYSJUMPS .schedule_alarm in a Standard Eureka: jump_table (CFA0h,
        ; SYSEQU.LIB) + 12 * 3.  In the Czech ROM it is JP CF79h; anything
        ; else is left alone.
        .equ    SCHEDULE_ALARM, 0xcfc4
        .equ    SCHEDULE_TARGET, 0xcf79

        ; Above the program; build.sh checks that the code ends below LOG.
        .equ    LOG, 0x2000
        .equ    STACK, 0x4000

        ; Alarm kinds of a test: what goes into the hour register.
        .equ    A_NONE, 0               ; keep the alarm that cannot match
        .equ    A_HOUR, 1               ; the current hour
        .equ    A_WRONG, 2              ; a wrong hour
        .equ    A_WRONG40, 3            ; a wrong hour + bit 6
        .equ    A_WRONG80, 4            ; a wrong hour + bit 7

        .equ    MAXHITS, 8

        .text
start:
        ld      (v_entry_sp), sp
        ld      sp, STACK
        ; Every Eureka has a JP at 0008h (a4_check in A4.INC).
        ld      a, (0x0008)
        cp      0xc3
        ld      de, msg_not_eureka
        jp      nz, finish
        ; CBAR = F0h and BBR = 40h while a program runs: Advanced English,
        ; whose jump table lies elsewhere (A4.INC).
        in0     a, (CBAR)
        cp      0xf0
        jr      nz, 1f
        in0     a, (BBR)
        cp      0x40
        ld      de, msg_advanced
        jp      z, finish
1:      ld      hl, LOG
        ld      (v_log), hl

        ld      de, msg_intro
        call    print
        ; Speech runs on timer interrupts, so let it finish before DI.
        ld      hl, 900
        call    sleep
        ld      a, (v_stuck)
        or      a
        ld      de, msg_stuck
        jp      nz, finish

        ; The hour tests compare the hour: do not let it change under them.
2:      call    gettime
        ld      a, (v_now + 2)
        cp      59
        jr      nz, 3f
        ld      a, (v_now + 3)
        cp      20
        jr      c, 3f
        ld      hl, 100
        call    sleep
        jr      2b
3:
        di
        ld      hl, str_header
        call    puts
        ld      bc, ALARM_RAM
        ld      hl, v_saved
        call    read8
        ld      hl, str_old
        call    puts
        ld      hl, v_saved
        call    put8
        call    gettime
        ld      hl, str_now
        call    puts
        ld      hl, v_now
        call    put8
        call    newline

        ld      ix, tests
4:      ld      a, (ix+0)
        or      (ix+1)
        jr      z, 5f
        call    run_test
        ld      a, (v_stuck)
        or      a
        jr      nz, 5f
        ld      de, TEST_SIZE
        add     ix, de
        jr      4b
5:
        ; Put the clock back.  Interrupts go on only once the mask is zero and
        ; the status has been read, so the heartbeat finds nothing to serve.
        di
        ld      a, CMD_RUN
        call    set_command
        xor     a
        call    set_mask
        ld      hl, v_saved
        call    write_alarm
        call    read_status
        ei

        ; SYSJUMPS.11 wants the stack in C000h-CFFFh before such a call, so
        ; use the one CP/M entered the program with.  It reads C000h, so the
        ; pushes go just below that; they stay mapped, because the thunk this
        ; call reaches (1D37Ch) changes CBR and CBAR and leaves BBR alone.
        ld      a, (v_entry_sp + 1)
        and     0xf0
        cp      0xc0
        jr      nz, 6f
        ld      a, (SCHEDULE_ALARM)
        cp      0xc3
        jr      nz, 6f
        ld      hl, (SCHEDULE_ALARM + 1)
        ld      de, SCHEDULE_TARGET
        or      a
        sbc     hl, de
        jr      nz, 6f
        ld      sp, (v_entry_sp)
        call    SCHEDULE_ALARM
        ld      sp, STACK
        ; Say "restored" only if the alarm registers read as they did before.
        ld      hl, str_new
        call    puts
        ld      bc, ALARM_RAM
        ld      hl, v_readback
        call    read8
        ld      hl, v_readback
        call    put8
        call    newline
        ld      hl, v_readback
        ld      de, v_saved
        ld      b, 8
9:      ld      a, (de)
        cp      (hl)
        jr      nz, 5f
        inc     de
        inc     hl
        djnz    9b
        ld      hl, str_restored
        ld      de, msg_restored
        jr      7f
5:      ld      hl, str_differs
        ld      de, msg_check
        jr      7f
6:      ld      hl, str_not_restored
        ld      de, msg_switch_off
7:      push    de
        call    puts
        ld      hl, str_entry_sp
        call    puts
        ld      a, (v_entry_sp + 1)
        call    puthex
        ld      a, (v_entry_sp)
        call    puthex
        call    newline
        ld      a, (v_stuck)
        or      a
        jr      z, 8f
        ld      hl, str_stuck
        call    puts
        ld      de, msg_stuck
        call    print
8:      pop     de
        call    print
        call    write_log
        jp      finish

; ------------------------------------------------------------------ one test

; IX = test entry: name, command, mask, alarm kind, hundredths, duration.
; Logs "name C= M= A=<alarm registers read back> ST=<OR of every status read>
; N=<status reads with bit 0> <second><hundredths>..." and leaves the clock
; with the mask zero.
run_test:
        ; First an alarm that cannot match, so that the test alarm is a fresh
        ; match for whoever signals only the edge.
        xor     a
        call    set_mask
        ld      a, A_WRONG
        ld      b, 0x80
        call    make_alarm
        ld      hl, v_alarm
        call    write_alarm
        ld      hl, 20
        call    sleep

        ld      a, (ix+2)
        call    set_command
        ld      a, (ix+3)
        call    set_mask
        call    read_status             ; clears what is left over
        ld      a, (ix+4)
        cp      A_NONE
        jr      z, 1f
        ld      b, (ix+5)
        call    make_alarm
        ld      hl, v_alarm
        call    write_alarm
1:
        xor     a
        ld      (v_status), a
        ld      (v_hits), a
        ld      (v_stored), a
        ld      hl, 0xffff              ; no time recorded yet
        ld      (v_last), hl
        ld      hl, v_hitlist
        ld      (v_hitptr), hl
        ld      l, (ix+6)
        ld      h, (ix+7)
        ld      a, 1
        ld      (v_polling), a
        call    sleep
        xor     a
        ld      (v_polling), a

        ld      a, CMD_RUN
        call    set_command
        xor     a
        call    set_mask

        ld      l, (ix+0)
        ld      h, (ix+1)
        call    puts
        ld      hl, str_c
        call    puts
        ld      a, (ix+2)
        call    puthex
        ld      hl, str_m
        call    puts
        ld      a, (ix+3)
        call    puthex
        ld      hl, str_a
        call    puts
        ld      bc, ALARM_RAM
        ld      hl, v_readback
        call    read8
        ld      hl, v_readback
        call    put8
        ld      hl, str_st
        call    puts
        ld      a, (v_status)
        call    puthex
        ld      hl, str_n
        call    puts
        ld      a, (v_hits)
        call    puthex
        ld      a, (v_stored)
        or      a
        jr      z, 4f
        ld      b, a
        ld      hl, v_hitlist
3:      push    bc
        push    hl
        ld      a, ' '
        call    putc
        pop     hl
        ld      a, (hl)
        inc     hl
        push    hl
        call    puthex
        pop     hl
        ld      a, (hl)
        inc     hl
        push    hl
        call    puthex
        pop     hl
        pop     bc
        djnz    3b
4:      jp      newline

; A = alarm kind, B = value of the hundredths register.  Every other register
; but the hour is masked with 80h.
make_alarm:
        push    af
        ld      hl, v_alarm
        ld      (hl), b
        inc     hl
        inc     hl
        ld      c, 6
1:      ld      (hl), 0x80
        inc     hl
        dec     c
        jr      nz, 1b
        call    gettime
        ld      a, (v_now + 1)          ; hour
        ld      c, a
        add     a, 5                    ; the wrong hour, 5 hours away
        cp      24
        jr      c, 2f
        sub     24
2:      ld      d, a
        pop     af
        cp      A_HOUR
        jr      z, 3f
        ld      c, d
        cp      A_WRONG40
        jr      nz, 4f
        set     6, c
4:      cp      A_WRONG80
        jr      nz, 3f
        set     7, c
3:      ld      a, c
        ld      (v_alarm + 1), a
        ret

; ------------------------------------------------------------------- the clock

gettime:
        ld      bc, RTC_100TH
        ld      hl, v_now
        jp      read8

; BC = first port, HL = buffer: reads eight registers.
read8:
        ld      e, 8
1:      in      a, (c)
        ld      (hl), a
        inc     hl
        inc     bc
        dec     e
        jr      nz, 1b
        ret

; HL = eight bytes for 190h-197h.
write_alarm:
        ld      bc, ALARM_RAM
        ld      e, 8
1:      ld      a, (hl)
        out     (c), a
        inc     hl
        inc     bc
        dec     e
        jr      nz, 1b
        ret

set_command:
        ld      bc, RTC_COMMAND
        out     (c), a
        ret

set_mask:
        ld      bc, RTC_MASK
        out     (c), a
        ret

read_status:
        ld      bc, RTC_STATUS
        in      a, (c)
        ret

hundredths:
        ld      bc, RTC_100TH
        in      a, (c)
        ret

; Waits HL hundredths of a second by the clock itself, so that it needs no
; interrupts.  While v_polling is set it also reads the status all the time.
; Gives up, setting v_stuck, when the hundredths stop changing: the limit is
; per change, several seconds on the real machine.
sleep:
        ld      (v_left), hl
        call    hundredths
        ld      (v_prev), a
1:      ld      hl, 0
        ld      a, 8
        ld      (v_patience), a
2:      push    hl
        ld      a, (v_polling)
        or      a
        call    nz, poll
        call    hundredths
        pop     hl
        ld      e, a
        ld      a, (v_prev)
        cp      e
        jr      nz, 3f
        dec     hl
        ld      a, h
        or      l
        jr      nz, 2b
        ld      a, (v_patience)
        dec     a
        ld      (v_patience), a
        jr      nz, 2b
        ld      a, 1
        ld      (v_stuck), a
        ret
3:      ; E = new value, A = old one; the difference is taken modulo 100.
        ld      d, a
        ld      a, e
        ld      (v_prev), a
        sub     d
        jr      nc, 4f
        add     a, 100
4:      ld      e, a
        ld      d, 0
        ld      hl, (v_left)
        or      a
        sbc     hl, de
        ret     c
        ret     z
        ld      (v_left), hl
        jr      1b

poll:
        call    read_status
        ld      c, a
        ld      a, (v_status)
        or      c
        ld      (v_status), a
        bit     0, c
        ret     z
        ld      a, (v_hits)
        cp      0xff
        jr      z, 1f
        inc     a
        ld      (v_hits), a
1:      ; The second and hundredths of this hit; reading 90h latches 93h.  A
        ; comparator that stays true is read many times in one hundredth, so a
        ; time is listed once, or one instant would fill the whole list.
        call    hundredths
        ld      e, a
        ld      bc, RTC_100TH + 3
        in      a, (c)
        ld      d, a
        ld      hl, (v_last)
        or      a
        sbc     hl, de
        ret     z
        ld      (v_last), de
        ld      a, (v_stored)
        cp      MAXHITS
        ret     nc
        inc     a
        ld      (v_stored), a
        ld      hl, (v_hitptr)
        ld      (hl), d
        inc     hl
        ld      (hl), e
        inc     hl
        ld      (v_hitptr), hl
        ret

; ------------------------------------------------------------------- the log

putc:
        ld      hl, (v_log)
        ld      (hl), a
        inc     hl
        ld      (v_log), hl
        ret

; HL = zero-terminated string.
puts:
        ld      a, (hl)
        or      a
        ret     z
        inc     hl
        push    hl
        call    putc
        pop     hl
        jr      puts

puthex:
        push    af
        rrca
        rrca
        rrca
        rrca
        call    1f
        pop     af
1:      and     0x0f
        add     a, 0x90
        daa
        adc     a, 0x40
        daa
        jp      putc

; HL = eight bytes, logged in hex.
put8:
        ld      b, 8
1:      ld      a, (hl)
        inc     hl
        push    hl
        push    bc
        call    puthex
        pop     bc
        pop     hl
        djnz    1b
        ret

newline:
        ld      a, 13
        call    putc
        ld      a, 10
        jp      putc

; Writes the log to the first free CLK00.TXT ... CLK99.TXT.
write_log:
        ; pad the last record with ^Z
1:      ld      hl, (v_log)
        ld      a, l
        and     0x7f
        jr      z, 2f
        ld      a, 0x1a
        call    putc
        jr      1b
2:      call    clear_fcb
        ld      de, fcb
        ld      c, FOPEN
        call    BDOS
        inc     a
        jr      z, 4f                   ; not there: ours
        ld      hl, fcb + 5             ; next number
        inc     (hl)
        ld      a, (hl)
        cp      '9' + 1
        jr      nz, 2b
        ld      (hl), '0'
        dec     hl
        inc     (hl)
        ld      a, (hl)
        cp      '9' + 1
        jr      nz, 2b
        jr      8f
4:      call    clear_fcb
        ld      de, fcb
        ld      c, FMAKE
        call    BDOS
        inc     a
        jr      z, 8f
        ld      hl, LOG
5:      ld      de, (v_log)
        push    hl
        or      a
        sbc     hl, de
        pop     hl
        jr      nc, 6f
        push    hl
        ex      de, hl
        ld      c, SETDMA
        call    BDOS
        ld      de, fcb
        ld      c, FWRITE
        call    BDOS
        pop     hl
        or      a
        jr      nz, 8f
        ld      de, 128
        add     hl, de
        jr      5b
6:      ld      de, fcb
        ld      c, FCLOSE
        call    BDOS
        inc     a
        jr      z, 8f
        ; say which file it is
        ld      a, (fcb + 4)
        ld      (msg_number), a
        ld      a, (fcb + 5)
        ld      (msg_number + 1), a
        ld      de, msg_written
        jp      print
8:      ld      de, msg_no_file
        jp      print

clear_fcb:
        ld      hl, fcb + 12
        ld      b, 24
1:      ld      (hl), 0
        inc     hl
        djnz    1b
        ret

print:
        ld      c, PRINT
        jp      BDOS

finish:
        call    print
        jp      0

; ------------------------------------------------------------------- the tests

        .equ    TEST_SIZE, 8

        .macro  test name, command, mask, alarm, hund, duration
        .word   \name
        .byte   \command, \mask, \alarm, \hund
        .word   \duration
        .endm

tests:
        ; Are the status flags set for events the mask does not enable?
        test    n_f0, CMD_RUN, 0x00, A_NONE, 0x00, 150
        test    n_f1, CMD_RUN, 0x00, A_HOUR, 0x00, 150
        ; What does bit 7 follow?  Hundredth events, interrupt off and on.
        test    n_b1, CMD_RUN, 0x02, A_NONE, 0x00, 30
        test    n_b2, CMD_RUN_INT, 0x02, A_NONE, 0x00, 30
        test    n_b3, CMD_RUN_INT, 0x00, A_NONE, 0x00, 30
        ; Which bit of the hour register masks it?
        test    n_h1, CMD_RUN, 0x01, A_HOUR, 0x00, 150
        test    n_h2, CMD_RUN, 0x01, A_WRONG, 0x00, 150
        test    n_h3, CMD_RUN, 0x01, A_WRONG40, 0x00, 150
        test    n_h4, CMD_RUN, 0x01, A_WRONG80, 0x00, 150
        ; What do masked hundredths compare as, and how often does the alarm
        ; come when the seconds are masked too?
        test    n_m1, CMD_RUN, 0x01, A_HOUR, 0x80, 320
        test    n_m2, CMD_RUN, 0x01, A_HOUR, 0x00, 320
        test    n_m3, CMD_RUN, 0x01, A_HOUR, 0x50, 320
        .word   0

n_f0:   .asciz  "F0"
n_f1:   .asciz  "F1"
n_b1:   .asciz  "B1"
n_b2:   .asciz  "B2"
n_b3:   .asciz  "B3"
n_h1:   .asciz  "H1"
n_h2:   .asciz  "H2"
n_h3:   .asciz  "H3"
n_h4:   .asciz  "H4"
n_m1:   .asciz  "M1"
n_m2:   .asciz  "M2"
n_m3:   .asciz  "M3"

str_header:       .asciz "CLKTEST 1\r\n"
str_old:          .asciz "OLD="
str_now:          .asciz " NOW="
str_c:            .asciz " C="
str_m:            .asciz " M="
str_a:            .asciz " A="
str_st:           .asciz " ST="
str_n:            .asciz " N="
str_restored:     .asciz "RESTORE=schedule_alarm"
str_not_restored: .asciz "RESTORE=none"
str_differs:      .asciz "RESTORE=differs"
str_new:          .asciz "NEW="
str_entry_sp:     .asciz " SP="
str_stuck:        .asciz "CLOCK STUCK\r\n"

; What Eureka speaks.  Czech without diacritics.
msg_intro:
        .ascii  "Test hodin. Trva asi pul minuty. "
        .ascii  "Nic nemackej, dokud neuslysis konec.\r\n$"
msg_not_eureka:   .ascii "Toto neni Eureka.\r\n$"
msg_advanced:     .ascii "Na anglicke Eurece Advanced test nebezi.\r\n$"
msg_stuck:        .ascii "Hodiny nebezi. Vypni a zapni Eureku.\r\n$"
msg_restored:     .ascii "Konec. Budik je obnoveny.\r\n$"
msg_switch_off:   .ascii "Konec. Vypni a zapni Eureku, obnovi se budik.\r\n$"
msg_check:        .ascii "Konec. Zkontroluj si budik, neni jako predtim.\r\n$"
msg_no_file:      .ascii "Vysledek se nepodarilo ulozit.\r\n$"
msg_written:      .ascii "Vysledek je v souboru CLK"
msg_number:       .ascii "00 TXT.\r\n$"

fcb:    .byte   0
        .ascii  "CLK00   TXT"
        .space  24

v_entry_sp:     .word   0
v_log:          .word   0
v_left:         .word   0
v_hitptr:       .word   0
v_prev:         .byte   0
v_patience:     .byte   0
v_polling:      .byte   0
v_stuck:        .byte   0
v_status:       .byte   0
v_hits:         .byte   0
v_stored:       .byte   0
v_last:         .word   0
v_hitlist:      .space  2 * MAXHITS
v_now:          .space  8
v_saved:        .space  8
v_alarm:        .space  8
v_readback:     .space  8
