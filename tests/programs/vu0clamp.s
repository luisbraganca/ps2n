# SPDX-License-Identifier: GPL-3.0-or-later
#
# VU0's instructions, as the EE issues them (COP2), over every pair of a table
# of numbers: ordinary ones and those at the ends of the range, the largest,
# those with an exponent of 255 (infinities and NaNs to the host, numbers to
# the VU), zeros and what looks like a denormal. Each vector is four of them.
# For each instruction it prints a checksum of every result, with the status
# and MAC flags after it, or Q, or the clip flags.
#
# It is for VU0's clamp modes (docs/adr/0097): what PCSX2's recompiler computes
# depends on the mode, and code a game's own compile makes for the mode the
# game is played in has it built in. The tests hold PS2Native to stock PCSX2
# in code compiled for the mode the machine is in, in code compiled for
# another, which the interpreter then stands in for, and in code that reads
# the mode as it runs. What it prints is something else in each of the four
# modes.
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler makes of it. It talks to nothing but the EE's serial
# port, so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        # ---- every instruction, over every pair ----
        addiu $s4, $zero, 32
        la    $s6, tests
2:      lw    $s5, 4($s6)             # what carries it out; none, the end of the list
        beq   $s5, $zero, 6f
        nop
        move  $s3, $zero              # the checksum
        move  $s1, $zero
4:      move  $s2, $zero
        # vf1 = (n[i], n[j], n[i+j+7], n[i+13]), vf2 = (n[j], n[i], n[i+j+3],
        # n[j+5]), vf4 = (n[i+j+7], n[j+9], n[i+1], n[j]), the indices modulo 32
5:      la    $t8, operands
        move  $a0, $s1
        jal   number
        nop
        sw    $v0, 0($t8)
        sw    $v0, 20($t8)
        addiu $a0, $s1, 1
        jal   number
        nop
        sw    $v0, 40($t8)
        move  $a0, $s2
        jal   number
        nop
        sw    $v0, 4($t8)
        sw    $v0, 16($t8)
        sw    $v0, 44($t8)
        addu  $a0, $s1, $s2
        jal   number
        addiu $a0, $a0, 7
        sw    $v0, 8($t8)
        sw    $v0, 32($t8)
        addu  $a0, $s1, $s2
        jal   number
        addiu $a0, $a0, 3
        sw    $v0, 24($t8)
        jal   number
        addiu $a0, $s1, 13
        sw    $v0, 12($t8)
        jal   number
        addiu $a0, $s2, 5
        sw    $v0, 28($t8)
        jal   number
        addiu $a0, $s2, 9
        sw    $v0, 36($t8)
        lqc2  $vf1, 0($t8)
        lqc2  $vf2, 16($t8)
        lqc2  $vf4, 32($t8)
        vsub.xyzw $vf3, $vf0, $vf0    # what an instruction leaves of it is the same each time
        move  $t6, $zero
        jalr  $s5                     # vf3, and in t6 and t7 the flags, Q or the clip flags
        move  $t7, $zero
        la    $t8, out
        sqc2  $vf3, 0($t8)
        jal   mix
        lw    $a1, 0($t8)
        jal   mix
        lw    $a1, 4($t8)
        jal   mix
        lw    $a1, 8($t8)
        jal   mix
        lw    $a1, 12($t8)
        jal   mix
        move  $a1, $t6
        jal   mix
        move  $a1, $t7
        addiu $s2, $s2, 1
        bne   $s2, $s4, 5b
        nop
        addiu $s1, $s1, 1
        bne   $s1, $s4, 4b
        nop

        lw    $a0, 0($s6)
        jal   puts
        nop
        jal   puthex
        move  $a0, $s3
        la    $a0, msg_nl
        jal   puts
        nop
        b     2b
        addiu $s6, $s6, 8

6:      la    $a0, msg_end
        jal   puts
        nop
7:      b     7b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# number(k): the table's number k modulo 32, in v0.
        .ent number
number: andi  $v0, $a0, 31
        sll   $v0, $v0, 2
        la    $t0, numbers
        addu  $v0, $v0, $t0
        jr    $ra
        lw    $v0, 0($v0)
        .end number

# mix(word): the checksum, rotated by 5, plus the word, rotated by 7, xor the
# word.
        .ent mix
mix:    sll   $t0, $s3, 5
        srl   $t1, $s3, 27
        or    $t0, $t0, $t1
        addu  $t0, $t0, $a1
        sll   $t1, $t0, 7
        srl   $t2, $t0, 25
        or    $t1, $t1, $t2
        jr    $ra
        xor   $s3, $t1, $a1
        .end mix

# ---- the instructions: vf3 from vf1, vf2 and vf4 ----
        .ent op_add
op_add: vadd.xyzw $vf3, $vf1, $vf2
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_add

        .ent op_sub
op_sub: vsub.xyzw $vf3, $vf1, $vf2
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_sub

        .ent op_mul
op_mul: vmul.xyzw $vf3, $vf1, $vf2
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_mul

        .ent op_addbc
op_addbc:
        vaddx.xyzw $vf3, $vf1, $vf2x
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_addbc

        .ent op_mulbc
op_mulbc:
        vmulw.xyzw $vf3, $vf1, $vf2w
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_mulbc

# The multiply-adds, the accumulator vf4 times one.
        .ent op_madd
op_madd:
        vmulaw.xyzw $ACC, $vf4, $vf0w
        vmadd.xyzw $vf3, $vf1, $vf2
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_madd

        .ent op_msub
op_msub:
        vmulaw.xyzw $ACC, $vf4, $vf0w
        vmsub.xyzw $vf3, $vf1, $vf2
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_msub

# Into the accumulator twice, which may overflow, and out.
        .ent op_chain
op_chain:
        vmula.xyzw $ACC, $vf1, $vf2
        vmadda.xyzw $ACC, $vf4, $vf4
        vmaddx.xyzw $vf3, $vf2, $vf1x
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_chain

# The outer product, the way a cross product is computed.
        .ent op_outer
op_outer:
        vopmula.xyz $ACC, $vf1, $vf2
        vopmsub.xyz $vf3, $vf2, $vf1
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_outer

# Division and the square roots: Q, and the status flags.
        .ent op_div
op_div: vdiv  $Q, $vf1x, $vf2y
        vwaitq
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi22
        .end op_div

        .ent op_sqrt
op_sqrt:
        vsqrt $Q, $vf2z
        vwaitq
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi22
        .end op_sqrt

        .ent op_rsqrt
op_rsqrt:
        vrsqrt $Q, $vf1w, $vf2x
        vwaitq
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi22
        .end op_rsqrt

# And Q into a vector.
        .ent op_mulq
op_mulq:
        vdiv  $Q, $vf4y, $vf2w
        vwaitq
        vmulq.xyzw $vf3, $vf1, $Q
        cfc2  $t6, $vi16
        jr    $ra
        cfc2  $t7, $vi17
        .end op_mulq

# Those that set no flags.
        .ent op_max
op_max: jr    $ra
        vmax.xyzw $vf3, $vf1, $vf2
        .end op_max

        .ent op_mini
op_mini:
        jr    $ra
        vmini.xyzw $vf3, $vf1, $vf2
        .end op_mini

        .ent op_ftoi
op_ftoi:
        jr    $ra
        vftoi0.xyzw $vf3, $vf1
        .end op_ftoi

# The clip flags.
        .ent op_clip
op_clip:
        vclipw.xyz $vf1, $vf2w
        jr    $ra
        cfc2  $t6, $vi18
        .end op_clip

# puts(string): writes it to the EE's serial port.
        .ent puts
puts:   lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180
1:      lbu   $t0, 0($a0)
        beqz  $t0, 2f
        addiu $a0, $a0, 1
        b     1b
        sb    $t0, 0($t1)
2:      jr    $ra
        nop
        .end puts

# puthex(word): writes it as eight hexadecimal digits.
        .ent puthex
puthex: lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180
        addiu $t2, $zero, 8
1:      srl   $t0, $a0, 28
        sltiu $t3, $t0, 10
        bne   $t3, $zero, 2f
        addiu $t0, $t0, 48            # '0'
        addiu $t0, $t0, 7             # 'A' - '9' - 1
2:      sb    $t0, 0($t1)
        addiu $t2, $t2, -1
        bne   $t2, $zero, 1b
        sll   $a0, $a0, 4
        jr    $ra
        nop
        .end puthex

        .rodata
        .align 4
# Ordinary numbers, sixteen; then those at the ends of the range.
numbers:
        .word 0x3F800000, 0x40000000, 0xBF800000, 0x40490FDB
        .word 0x3E800000, 0x3F800001, 0xC1200000, 0x42C80000
        .word 0x3EAAAAAB, 0x4B7FFFFF, 0xBEAAAAAA, 0x3DCCCCCD
        .word 0xC0A00001, 0x47800003, 0x358637BD, 0x3F7FFFFF
        .word 0x7F7FFFFF, 0xFF7FFFFF, 0x7F000000, 0xFF000001
        .word 0x7F800000, 0xFF800000, 0x7FFFFFFF, 0xFFFFFFFF
        .word 0x7FC00000, 0xFF800001, 0x00800000, 0x80800001
        .word 0x00FFFFFF, 0x00000000, 0x80000000, 0x007FFFFF
# A name and what carries it out.
tests:
        .word name_add, op_add
        .word name_sub, op_sub
        .word name_mul, op_mul
        .word name_addbc, op_addbc
        .word name_mulbc, op_mulbc
        .word name_madd, op_madd
        .word name_msub, op_msub
        .word name_chain, op_chain
        .word name_outer, op_outer
        .word name_div, op_div
        .word name_sqrt, op_sqrt
        .word name_rsqrt, op_rsqrt
        .word name_mulq, op_mulq
        .word name_max, op_max
        .word name_mini, op_mini
        .word name_ftoi, op_ftoi
        .word name_clip, op_clip
        .word 0, 0

msg_begin:   .asciz "-- TEST BEGIN\n"
msg_nl:      .asciz "\n"
msg_end:     .asciz "-- TEST END\n"
name_add:    .asciz "vadd     "
name_sub:    .asciz "vsub     "
name_mul:    .asciz "vmul     "
name_addbc:  .asciz "vaddx    "
name_mulbc:  .asciz "vmulw    "
name_madd:   .asciz "vmadd    "
name_msub:   .asciz "vmsub    "
name_chain:  .asciz "vmula, vmadda, vmaddx   "
name_outer:  .asciz "vopmula, vopmsub   "
name_div:    .asciz "vdiv     "
name_sqrt:   .asciz "vsqrt    "
name_rsqrt:  .asciz "vrsqrt   "
name_mulq:   .asciz "vdiv, vmulq   "
name_max:    .asciz "vmax     "
name_mini:   .asciz "vmini    "
name_ftoi:   .asciz "vftoi0   "
name_clip:   .asciz "vclipw   "

        .bss
        .align 4
operands:
        .space 48
out:    .space 16
stack:  .space 4096
stack_top:
