# SPDX-License-Identifier: GPL-3.0-or-later
#
# Loops that wait and count while they wait.
#
# A handler of the vertical blank's start clears a word. The program sets the
# word and waits for it to be cleared, in loops that also count: a count taken
# down from five million that ends the wait when it runs out, as a game's
# library waits for an interrupt and gives up after a while; a count that only
# goes up; a count that is the whole of the wait.
#
# None of them is a loop PCSX2's recompiler lets pass: each writes a register
# it reads, so it is no idle loop, and each loads from memory, so it is no
# timeout loop (ps2n/waitloop.h). The recompiler runs every time round. But
# nothing in a time round changes except the count: once one has gone by
# without an event test, every time round after it does the same until an
# event is due at the end of one of its blocks, or until the count comes to
# the value a branch out of the loop waits for. Compiled code does not run
# those times round. It lets their cycles pass at once, takes the count to
# where they would have left it, and goes on from there, so that every event
# test is made at the cycle count and with the count at which PCSX2's
# recompiler makes it (PS2N_BLOCK_END_WAIT_BACK in
# runtime/include/ps2n/recomp.h). The same-as-stock tests hold it to that at
# every sync point, at six EE cycle rates, and the lockstep test to the
# interpreter, which runs them all too, at every event test.
#
# What is printed: how each wait ended, and for the waits a count ends, the
# cycles a time round took, to the cycle below. PCSX2's interpreter counts a
# cycle more a time round in a loop, and prints those three so
# (tests/programs-known-differences.cmake says why).
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler makes of it. It talks to the kernel, for the handler, and
# to the EE's serial port, so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        # AddIntcHandler(INTC_VBLANK_S, vblank, 0, 0); EnableIntc(INTC_VBLANK_S).
        addiu $a0, $zero, 2
        la    $a1, vblank
        move  $a2, $zero
        move  $a3, $zero
        addiu $v1, $zero, 0x10
        syscall
        nop
        addiu $a0, $zero, 2
        addiu $v1, $zero, 0x14
        syscall
        nop
        # Interrupts on (tests/programs/fixedloop.s says why here).
        ei

        la    $s1, word

        # ---- A: the count tested first, taken down in the delay slot of the
        # likely branch back. Seven waits; the first, from wherever the frame
        # is, is not looked at ----
        addiu $s0, $zero, 7
        move  $s5, $zero              # waits the handler ended
        move  $s7, $zero              # waits of more than a hundred thousand times round
1:      lui   $v1, 0x4c
        ori   $v1, $v1, 0x4b40        # five million
        move  $s6, $v1
        addiu $t0, $zero, 1
        sw    $t0, 0($s1)
        move  $a0, $s1
2:      beqz  $v1, 3f
        nop
        lw    $v0, 0($a0)
        bnezl $v0, 2b
        addiu $v1, $v1, -1
3:      addiu $t1, $zero, 7
        beq   $s0, $t1, 5f            # the first
        lw    $t0, 0($s1)
        bnez  $t0, 4f                 # still set: the count ran out
        nop
        beqz  $v1, 4f
        nop
        addiu $s5, $s5, 1
4:      subu  $t0, $s6, $v1           # times round
        lui   $t1, 0x1
        ori   $t1, $t1, 0x86a0
        sltu  $t0, $t1, $t0
        addu  $s7, $s7, $t0
5:      addiu $s0, $s0, -1
        bnez  $s0, 1b
        nop

        la    $a0, msg_a
        jal   puts
        nop
        jal   putdec
        move  $a0, $s5
        la    $a0, msg_ended
        jal   puts
        nop
        jal   putdec
        move  $a0, $s7
        la    $a0, msg_long
        jal   puts
        nop

        # ---- B: the same loop with a count that runs out first: a hundred
        # thousand times round, well before the next blank ----
        lui   $s6, 0x1
        ori   $s6, $s6, 0x86a0
        move  $v1, $s6
        addiu $t0, $zero, 1
        sw    $t0, 0($s1)
        move  $a0, $s1
        mfc0  $s2, $9
6:      beqz  $v1, 7f
        nop
        lw    $v0, 0($a0)
        bnezl $v0, 6b
        addiu $v1, $v1, -1
7:      mfc0  $s3, $9
        move  $s4, $v1

        la    $a0, msg_b
        jal   report
        nop

        # ---- C: the count taken down and tested in the block that loads the
        # word. One wait the handler ends (the word is still set, from B), one
        # the count ends: four hundred thousand times round, well short of a
        # frame ----
        lui   $v1, 0x4c
        ori   $v1, $v1, 0x4b40
        move  $a0, $s1
8:      lw    $v0, 0($a0)
        addiu $v1, $v1, -1
        beqz  $v1, 9f
        nop
        bnez  $v0, 8b
        nop
9:      lw    $t0, 0($s1)
        sltiu $t0, $t0, 1             # the word is clear
        sltu  $t1, $zero, $v1         # and the count has not run out
        and   $s5, $t0, $t1

        lui   $s6, 0x6
        ori   $s6, $s6, 0x1a80        # four hundred thousand
        move  $v1, $s6
        addiu $t0, $zero, 1
        sw    $t0, 0($s1)
        mfc0  $s2, $9
1:      lw    $v0, 0($a0)
        addiu $v1, $v1, -1
        beqz  $v1, 2f
        nop
        bnez  $v0, 1b
        nop
2:      mfc0  $s3, $9
        move  $s4, $v1

        la    $a0, msg_c
        jal   puts
        nop
        jal   putdec
        move  $a0, $s5
        la    $a0, msg_c_then
        jal   report
        nop

        # ---- D: a loop of one block whose count only goes up, and is tested
        # nowhere; the handler ends the wait (the word is still set, from C) ----
        move  $v1, $zero
        move  $a0, $s1
3:      lw    $v0, 0($a0)
        bnez  $v0, 3b
        addiu $v1, $v1, 1
        sltiu $s5, $v1, 1001          # 0: more than a thousand times round

        la    $a0, msg_d
        jal   puts
        nop
        jal   putdec
        move  $a0, $s5
        la    $a0, msg_newline
        jal   puts
        nop

        # ---- E: a loop of one block that counts up to zero, its branch back
        # the test of the count: seventy thousand times round ----
        lui   $s6, 0x1
        ori   $s6, $s6, 0x1170
        lui   $v1, 0xfffe
        ori   $v1, $v1, 0xee90        # -70,000
        move  $a0, $s1
        mfc0  $s2, $9
4:      lw    $v0, 0($a0)
        addiu $v1, $v1, 1
        bnez  $v1, 4b
        nop
        mfc0  $s3, $9
        move  $s4, $v1

        la    $a0, msg_e
        jal   report
        nop

        la    $a0, msg_end
        jal   puts
        nop
5:      b     5b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# The handler of the vertical blank's start: clears the word.
        .ent vblank
vblank: la    $t0, word
        sw    $zero, 0($t0)
        sync.l
        ei
        jr    $ra
        move  $v0, $zero
        .end vblank

# report(text): text, then the cycles a time round took, from the count
# register before ($s2) and after ($s3) and the times round ($s6), to the
# cycle below with a little to spare for what else ran between the two reads;
# what is left of the count ($s4); and the word.
        .ent report
report: addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        jal   puts
        nop
        subu  $a0, $s3, $s2
        addiu $a0, $a0, 5000
        divu  $a0, $s6
        jal   putdec
        mflo  $a0
        la    $a0, msg_cycles
        jal   puts
        nop
        jal   putdec
        move  $a0, $s4
        la    $a0, msg_left
        jal   puts
        nop
        la    $t0, word
        jal   putdec
        lw    $a0, 0($t0)
        la    $a0, msg_newline
        jal   puts
        nop
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end report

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

# putdec(n): writes n, unsigned, in decimal.
        .ent putdec
putdec: addiu $sp, $sp, -16
        addiu $t2, $sp, 16            # the digits are stored downwards from here
        addiu $t3, $zero, 10
1:      divu  $a0, $t3
        mfhi  $t0
        mflo  $a0
        addiu $t0, $t0, 48            # '0' + digit
        addiu $t2, $t2, -1
        bne   $a0, $zero, 1b
        sb    $t0, 0($t2)
        lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180        # SIO_TXFIFO
        addiu $t3, $sp, 16
2:      lbu   $t0, 0($t2)
        addiu $t2, $t2, 1
        bne   $t2, $t3, 2b
        sb    $t0, 0($t1)
        jr    $ra
        addiu $sp, $sp, 16
        .end putdec

        .rodata
msg_begin:   .asciz "-- TEST BEGIN\n"
msg_a:       .asciz "A, the count tested first: of 6 waits the handler ended "
msg_ended:   .asciz ", and "
msg_long:    .asciz " took more than a hundred thousand times round\n"
msg_b:       .asciz "B, the same with a count that runs out: "
msg_cycles:  .asciz " cycles a time round, "
msg_left:    .asciz " left of the count, the word "
msg_c:       .asciz "C, the count tested after it is taken down: a wait the handler ended ("
msg_c_then:  .asciz "), then a count that runs out: "
msg_d:       .asciz "D, a count that only goes up: a wait of a thousand times round or fewer (0 if more): "
msg_e:       .asciz "E, a count up to zero: "
msg_newline: .asciz "\n"
msg_end:     .asciz "-- TEST END\n"

        # A page of its own: in the code's page the stores to the word would
        # keep that page from being write-protected, and a block there is
        # checked against memory every time it runs, which is no time round
        # to let pass.
        .data
        .align 12
word:   .word 0

        .bss
        .align 4
stack:  .space 4096
stack_top:
