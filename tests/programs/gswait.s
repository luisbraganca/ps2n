# SPDX-License-Identifier: GPL-3.0-or-later
#
# Loops that wait for the GS by reading its status register.
#
# A program that waits for the vertical blank without an interrupt reads the
# GS's CSR until the bit for it is set: a film player between two pictures
# does. The register is not plain memory, so each read goes to the device.
# But a read of one of the GS's own registers changes nothing, and what it
# reads only changes when the machine handles an event or the program itself
# stores there: a time round of such a loop that has read only that, and
# plain memory, is one that changed nothing, and every time round after it
# does the same until the next event test. Compiled code does not run those
# times round: it lets their cycles pass at once and makes the event test at
# the cycle count at which PCSX2's recompiler, which runs them all, makes it
# (readChangesNothing(), PS2N_BLOCK_END_FIXED and PS2N_BLOCK_END_WAIT_BACK in
# runtime/include/ps2n/recomp.h; a read of any other device still keeps a
# time round from being such a one).
#
# The first loop is one block. The second is two, with a count taken down
# that would end the wait if it ran out (tests/programs/waitloop.s has the
# loops that count). Neither is a loop PCSX2's recompiler lets pass: each
# computes on the register it loads into (ps2n/waitloop.h).
#
# What is printed holds under PCSX2's interpreter too: how many blanks each
# kind waited for, and whether each wait took between four and seven million
# cycles of the EE's count register, a frame at either rate. A wait before the
# first puts the program at a blank.
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler makes of it. It talks to nothing but the GS's status
# register and the EE's serial port, so ps2n-recomp assemble makes the
# executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        lui   $s1, 0x1200
        ori   $s1, $s1, 0x1000        # GS_CSR
        lui   $s6, 0x3d
        ori   $s6, $s6, 0x0900        # four million
        lui   $s7, 0x2d
        ori   $s7, $s7, 0xc6c0        # and three million more

        # ---- one block: load, mask, branch back. Seven blanks; the first
        # wait, from wherever the frame is, is not looked at ----
        addiu $s0, $zero, 7
        move  $s5, $zero              # waits of a frame's length
1:      addiu $t0, $zero, 8
        sd    $t0, 0($s1)             # storing the bit takes VSINT back
        mfc0  $s2, $9
2:      ld    $v0, 0($s1)
        andi  $v0, $v0, 8
        beqz  $v0, 2b
        nop
        mfc0  $s3, $9
        addiu $t1, $zero, 7
        beq   $s0, $t1, 3f            # the first
        subu  $t0, $s3, $s2
        subu  $t0, $t0, $s6
        sltu  $t0, $t0, $s7
        addu  $s5, $s5, $t0
3:      addiu $s0, $s0, -1
        bnez  $s0, 1b
        nop

        la    $a0, msg_one
        jal   puts
        nop
        jal   putdec
        move  $a0, $s5
        la    $a0, msg_frames
        jal   puts
        nop

        # ---- two blocks, with a count that would end the wait: six blanks ----
        addiu $s0, $zero, 6
        move  $s5, $zero              # waits of a frame's length
        move  $s4, $zero              # waits the count did not end
4:      addiu $t0, $zero, 8
        sd    $t0, 0($s1)
        lui   $v1, 0x4c
        ori   $v1, $v1, 0x4b40        # five million
        mfc0  $s2, $9
5:      beqz  $v1, 6f
        nop
        ld    $v0, 0($s1)
        andi  $v0, $v0, 8
        beqzl $v0, 5b
        addiu $v1, $v1, -1
6:      mfc0  $s3, $9
        sltu  $t1, $zero, $v1
        addu  $s4, $s4, $t1
        subu  $t0, $s3, $s2
        subu  $t0, $t0, $s6
        sltu  $t0, $t0, $s7
        addu  $s5, $s5, $t0
        addiu $s0, $s0, -1
        bnez  $s0, 4b
        nop

        la    $a0, msg_two
        jal   puts
        nop
        jal   putdec
        move  $a0, $s5
        la    $a0, msg_frames_and
        jal   puts
        nop
        jal   putdec
        move  $a0, $s4
        la    $a0, msg_counted
        jal   puts
        nop

        la    $a0, msg_end
        jal   puts
        nop
7:      b     7b                      # the host stops the machine once it has seen the last line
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
msg_begin:      .asciz "-- TEST BEGIN\n"
msg_one:        .asciz "a loop of one block: of 6 waits for the blank, a frame long were "
msg_frames:     .asciz "\n"
msg_two:        .asciz "a loop of two blocks that counts: of 6 waits, a frame long were "
msg_frames_and: .asciz ", and the count did not end "
msg_counted:    .asciz "\n"
msg_end:        .asciz "-- TEST END\n"

        .bss
        .align 4
stack:  .space 4096
stack_top:
