# SPDX-License-Identifier: GPL-3.0-or-later
#
# Two loops that wait for the vertical blank by reading the interrupt
# controller's status register, INTC_STAT, over and over, four blanks each,
# with interrupts off so that no handler clears the register's bits first.
#
# PCSX2's INTC spin detection (its IntcStat speed hack, on by default) lets
# time pass to the next event where a read of INTC_STAT comes more than eight
# cycles after the last event (IntCHackCheck, pcsx2/HwRead.cpp): a loop that
# spins on the register then reads it a few times for each event, not once
# for each turn it would take. The first loop counts its reads. It is no idle
# loop (ps2n/waitloop.h), so that setting alone decides how often it reads:
# with it on, far fewer than 100,000 times a blank; with it off, more.
#
# The second loop does nothing but read the register, from an address it
# makes itself, and test it: an idle loop, which with PCSX2's wait loop
# detection (its WaitLoop speed hack, on by default) lets time pass to the
# next event at the end of each turn as well.
#
# The same-as-stock tests hold PS2Native to PCSX2's recompiler at every sync
# point with each of those settings on, as by default, and off
# (docs/adr/0069). There is no console recording of this program: what it
# prints is what PCSX2's recompiler makes of it. It talks to nothing but the
# interrupt controller and the EE's serial port, so ps2n-recomp assemble makes
# the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop
        di                            # no handler runs: a bit stays in INTC_STAT until the program clears it

        # ---- a loop that counts its reads: four blanks ----
        lui   $s1, 0x1000
        ori   $s1, $s1, 0xF000        # INTC_STAT
        addiu $s0, $zero, 4
        move  $s5, $zero              # reads of INTC_STAT
        addiu $t1, $zero, 4           # VBLANK_START's bit; writing it clears it
1:      sw    $t1, 0($s1)
2:      lw    $t0, 0($s1)
        andi  $t0, $t0, 4
        beq   $t0, $zero, 2b
        addiu $s5, $s5, 1             # the count makes it no idle loop
        addiu $s0, $s0, -1
        bne   $s0, $zero, 1b
        nop

        lui   $t2, 0x0006
        ori   $t2, $t2, 0x1A80        # 400,000: 100,000 a blank
        sltu  $s6, $s5, $t2
        la    $a0, msg_counting
        jal   puts
        nop
        la    $a0, msg_more
        beq   $s6, $zero, 3f
        nop
        la    $a0, msg_fewer
3:      jal   puts
        nop

        # ---- an idle loop: four blanks ----
        addiu $s0, $zero, 4
        addiu $s2, $zero, 4           # VBLANK_START's bit ($t1 is puts's)
4:      sw    $s2, 0($s1)
5:      lui   $t5, 0x1001
        lw    $t0, -0x1000($t5)       # INTC_STAT, at an address the loop makes itself
        andi  $t0, $t0, 4
        beq   $t0, $zero, 5b
        nop
        addiu $s0, $s0, -1
        bne   $s0, $zero, 4b
        nop

        la    $a0, msg_idle
        jal   puts
        nop

        la    $a0, msg_end
        jal   puts
        nop
6:      b     6b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# puts(text): writes a zero-terminated string to the serial port.
        .ent puts
puts:   lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180        # SIO_TXFIFO
1:      lbu   $t0, 0($a0)
        beqz  $t0, 2f
        addiu $a0, $a0, 1
        b     1b
        sb    $t0, 0($t1)
2:      jr    $ra
        nop
        .end puts

        .rodata
msg_begin:      .asciz "-- TEST BEGIN\n"
msg_counting:   .asciz "counting loop: 4 blanks waited for, "
msg_fewer:      .asciz "fewer than 100000 reads a blank\n"
msg_more:       .asciz "100000 reads a blank or more\n"
msg_idle:       .asciz "idle loop: 4 blanks waited for\n"
msg_end:        .asciz "-- TEST END\n"

        .bss
        .align 4
stack:  .space 4096
stack_top:
