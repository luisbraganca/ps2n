# SPDX-License-Identifier: GPL-3.0-or-later
#
# A program that plays for 3,000 frames and spends a part of each in code
# it has put beside its executable: as a game does in a level it has just
# loaded, whose code no compile has seen.
#
# What must happen:
#
#   - compiled ahead of time from the executable alone, that code is
#     interpreted for as long as the program runs, and reported as what it is
#     (an [[overlay]] in the capture); compiled again with that report, nothing
#     is interpreted;
#   - in a game's folder that compiles beside itself (ps2n-host -compile-beside
#     on; docs/adr/0102, docs/adr/0108), held to the console's pace, the code is
#     taken while the program runs, compiled by the folder's own ps2n-remake
#     --more, put in use beside the modules there are and run compiled from
#     then on: the same run, event test for event test.
#
# Each frame it waits for the vertical blank at the GS's status register, as
# gswait.s does, and calls `work` beside the executable: 8,000 times round a
# loop of several blocks, odd and even times by different ways, each calling a
# second function there. That is some twenty-fifth of a frame's cycles, well
# over what a compile beside the game begins for (BesidePlan::kWorthEe, a
# hundredth), and a minute of the console's time: the compile of what the
# interpreter spends its time in and the compile of all the code met both come
# within ten seconds on a computer with nothing else to do, and have six times
# that. Every 200 frames it prints the frame and what it has summed.
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler makes of it. It talks to nothing but the GS's status
# register, the EE's serial port and the kernel's FlushCache, so ps2n-recomp
# assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        la    $a0, beside             # what goes beside the executable
        la    $a1, beside_end
        lui   $a2, 0x0018
        jal   install
        nop

        lui   $s1, 0x1200
        ori   $s1, $s1, 0x1000        # GS_CSR
        move  $s0, $zero              # frames
        move  $s4, $zero              # what is summed

frame:  addiu $t0, $zero, 8
        sd    $t0, 0($s1)             # storing the bit takes VSINT back
1:      ld    $v0, 0($s1)
        andi  $v0, $v0, 8
        beqz  $v0, 1b
        nop

        lui   $t9, 0x0018             # work(frame, sum), beside the executable
        move  $a0, $s0
        jalr  $t9
        move  $a1, $s4
        move  $s4, $v0

        addiu $s0, $s0, 1
        addiu $t0, $zero, 200
        divu  $s0, $t0
        mfhi  $t0
        bnez  $t0, 2f
        nop
        la    $a0, msg_frame
        jal   puts
        nop
        jal   putdec
        move  $a0, $s0
        la    $a0, msg_sum
        jal   puts
        nop
        jal   putdec
        move  $a0, $s4
        la    $a0, msg_line
        jal   puts
        nop
2:      addiu $t0, $zero, 3000
        bne   $s0, $t0, frame
        nop

        la    $a0, msg_end
        jal   puts
        nop
3:      b     3b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# install(from, to, at): copies the words in [from, to) to `at`, and tells the
# kernel that code was written, as a game's loader does.
        .ent install
install:
1:      lw    $t1, 0($a0)
        sw    $t1, 0($a2)
        addiu $a0, $a0, 4
        bne   $a0, $a1, 1b
        addiu $a2, $a2, 4
        addiu $a0, $zero, 2           # FlushCache(INVALIDATE_ICACHE)
        addiu $v1, $zero, 100
        syscall
        jr    $ra
        nop
        .end install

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

# putdec(n): writes the low 32 bits of n, unsigned, in decimal.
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

# What goes beside the executable, at 00180000. Its branches are relative, and
# its call goes to where `mix` is then, 0x100 on.
beside:                               # + 0x000: work(frame, sum)
        addiu $sp, $sp, -32
        sd    $ra, 0($sp)
        sd    $s0, 8($sp)
        sd    $s1, 16($sp)
        addu  $s1, $a1, $a0
        addiu $s0, $zero, 8000        # times round
1:      andi  $t0, $s0, 1
        beqz  $t0, 2f                 # odd and even times round go different ways
        nop
        sll   $t1, $s1, 3
        b     3f
        xor   $s1, $s1, $t1
2:      srl   $t1, $s1, 5
        addu  $s1, $s1, $t1
3:      lui   $t9, 0x0018
        ori   $t9, $t9, 0x0100        # mix
        jalr  $t9
        move  $a0, $s1
        move  $s1, $v0
        addiu $s0, $s0, -1
        bnez  $s0, 1b
        nop
        move  $v0, $s1
        ld    $s1, 16($sp)
        ld    $s0, 8($sp)
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 32
        .space 0x90
                                      # + 0x100: mix(x)
        sll   $t0, $a0, 13
        xor   $v0, $a0, $t0
        srl   $t0, $v0, 17
        xor   $v0, $v0, $t0
        sll   $t0, $v0, 5
        xor   $v0, $v0, $t0
        jr    $ra
        addiu $v0, $v0, 1
beside_end:

        .rodata
msg_begin:      .asciz "-- TEST BEGIN\n"
msg_frame:      .asciz "frame "
msg_sum:        .asciz ": "
msg_line:       .asciz "\n"
msg_end:        .asciz "-- TEST END\n"

        .bss
        .align 4
stack:  .space 4096
stack_top:
