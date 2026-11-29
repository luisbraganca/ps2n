# SPDX-License-Identifier: GPL-3.0-or-later
#
# The FPU's instructions over every pair of a table of numbers, ordinary ones
# and those at its ends: the largest, the smallest, those with an exponent of
# 255 (infinities and NaNs to the host, numbers to the EE), zeros and what
# looks like a denormal. For each instruction it prints a checksum of every
# result and of FCR31 after it.
#
# It is for PCSX2's clamping mode Full of the EE's FPU, in which its
# recompiler computes with numbers of the EE's range and sets FCR31's overflow
# and underflow flags (pcsx2/x86/iFPUd.cpp; docs/adr/0069): the same-as-stock
# tests hold PS2Native to it there, in code compiled for that mode, in code
# compiled for the others, which the interpreter then stands in for, and
# interpreted whole. What it prints in another mode is something else: the
# first line says which it found. In the others ABS.S, NEG.S, MAX.S and MIN.S
# get the ordinary numbers alone, PS2Native having the console's result where
# PCSX2's recompiler clamps (runtime/include/ps2n/ops_fpu.h).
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

        # ---- which mode: only Full says that the largest number doubled overflows ----
        ctc1  $zero, $31
        mtc1  $zero, $f9              # 0, for setting the accumulator
        la    $t0, largest
        lwc1  $f0, 0($t0)
        lwc1  $f1, 4($t0)             # 2
        mul.s $f2, $f0, $f1
        cfc1  $t1, $31
        srl   $t1, $t1, 15            # its overflow flag
        andi  $s7, $t1, 1
        la    $a0, msg_other
        beq   $s7, $zero, 1f
        nop
        la    $a0, msg_full
1:      jal   puts
        nop

        # ---- every instruction, over every pair ----
        la    $s6, tests
2:      lw    $s5, 4($s6)             # what carries it out; none, the end of the list
        beq   $s5, $zero, 6f
        nop
        lw    $s4, 8($s6)             # over how many numbers, outside Full
        beq   $s7, $zero, 3f
        nop
        addiu $s4, $zero, 32          # in Full, all of them
3:      ctc1  $zero, $31
        mtc1  $zero, $f2
        adda.s $f9, $f9               # the accumulator and its flag, the same for every test
        move  $s3, $zero              # the checksum
        move  $s1, $zero
4:      move  $s2, $zero
5:      sll   $t0, $s1, 2
        la    $t1, numbers
        addu  $t0, $t0, $t1
        lwc1  $f0, 0($t0)             # fs
        sll   $t2, $s2, 2
        addu  $t2, $t2, $t1
        lwc1  $f1, 0($t2)             # ft
        addu  $t3, $s1, $s2
        addiu $t3, $t3, 7
        andi  $t3, $t3, 31
        sll   $t3, $t3, 2
        addu  $t3, $t3, $t1
        jalr  $s5
        lwc1  $f3, 0($t3)             # for the accumulator
        mfc1  $t0, $f2
        cfc1  $t1, $31
        sll   $t2, $s3, 5             # checksum = rotate(checksum, 5) + result, rotate 7, ^ FCR31
        srl   $t3, $s3, 27
        or    $t2, $t2, $t3
        addu  $t2, $t2, $t0
        sll   $t4, $t2, 7
        srl   $t5, $t2, 25
        or    $t4, $t4, $t5
        xor   $s3, $t4, $t1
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
        addiu $s6, $s6, 12

6:      la    $a0, msg_end
        jal   puts
        nop
7:      b     7b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# ---- the instructions: $f2 from $f0 and $f1, with $f3 for the accumulator ----
        .ent op_add
op_add: jr    $ra
        add.s $f2, $f0, $f1
        .end op_add

        .ent op_sub
op_sub: sub.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_sub

        .ent op_mul
op_mul: mul.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_mul

        .ent op_div
op_div: div.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_div

        .ent op_sqrt
op_sqrt:
        sqrt.s $f2, $f1
        jr    $ra
        nop
        .end op_sqrt

        .ent op_rsqrt
op_rsqrt:
        rsqrt.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_rsqrt

# Into the accumulator, which a multiply-add of zero then brings out; the flags
# are read between.
        .ent op_adda
op_adda:
        adda.s $f0, $f1
        cfc1  $t6, $31
        madd.s $f2, $f9, $f9
        jr    $ra
        addu  $s3, $s3, $t6
        .end op_adda

        .ent op_suba
op_suba:
        suba.s $f0, $f1
        cfc1  $t6, $31
        madd.s $f2, $f9, $f9
        jr    $ra
        addu  $s3, $s3, $t6
        .end op_suba

        .ent op_mula
op_mula:
        mula.s $f0, $f1
        cfc1  $t6, $31
        msub.s $f2, $f9, $f9
        jr    $ra
        addu  $s3, $s3, $t6
        .end op_mula

# The multiply-adds, the accumulator a number of the table's.
        .ent op_madd
op_madd:
        adda.s $f3, $f9
        madd.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_madd

        .ent op_msub
op_msub:
        adda.s $f3, $f9
        msub.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_msub

# The same with the accumulator that number doubled, which may overflow.
        .ent op_madd2
op_madd2:
        adda.s $f3, $f3
        madd.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_madd2

        .ent op_msub2
op_msub2:
        suba.s $f9, $f3
        suba.s $f9, $f3
        madda.s $f3, $f9
        msub.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_msub2

# The accumulator carried from one instruction to the next, and from one pair
# to the next.
        .ent op_madda
op_madda:
        madda.s $f0, $f1
        cfc1  $t6, $31
        madd.s $f2, $f9, $f9
        jr    $ra
        addu  $s3, $s3, $t6
        .end op_madda

        .ent op_msuba
op_msuba:
        msuba.s $f0, $f1
        madd.s $f2, $f9, $f0
        jr    $ra
        nop
        .end op_msuba

# A dot product, and the flags read between.
        .ent op_dot
op_dot: mula.s $f0, $f1
        madda.s $f1, $f3
        cfc1  $t6, $31
        msuba.s $f3, $f0
        madd.s $f2, $f0, $f3
        cfc1  $t7, $31
        xor   $t6, $t6, $t7
        jr    $ra
        addu  $s3, $s3, $t6
        .end op_dot

# A product used in a sum, and what comes of it in a quotient: results in
# registers of their own, one of them a source as well.
        .ent op_chain
op_chain:
        mul.s $f4, $f0, $f1
        add.s $f5, $f4, $f3
        sub.s $f4, $f5, $f0
        div.s $f5, $f4, $f1
        add.s $f5, $f5, $f5
        jr    $ra
        mov.s $f2, $f5
        .end op_chain

        .ent op_abs
op_abs: abs.s $f2, $f0
        jr    $ra
        nop
        .end op_abs

        .ent op_neg
op_neg: mul.s $f4, $f0, $f1           # sets flags, which the negation clears in Full
        jr    $ra
        neg.s $f2, $f1
        .end op_neg

        .ent op_max
op_max: max.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_max

        .ent op_min
op_min: mul.s $f4, $f0, $f1
        min.s $f2, $f0, $f1
        jr    $ra
        nop
        .end op_min

# The comparisons, and a branch on each: $f2 is fs where the condition holds, ft where not.
        .ent op_eq
op_eq:  c.eq.s $f0, $f1
        bc1t  1f
        mov.s $f2, $f0
        mov.s $f2, $f1
1:      jr    $ra
        nop
        .end op_eq

        .ent op_lt
op_lt:  c.lt.s $f0, $f1
        bc1fl 1f
        mov.s $f2, $f1
        mov.s $f2, $f0
1:      jr    $ra
        nop
        .end op_lt

        .ent op_le
op_le:  mul.s $f4, $f0, $f1
        c.le.s $f0, $f1
        bc1f  1f
        mov.s $f2, $f1
        mov.s $f2, $f0
1:      jr    $ra
        nop
        .end op_le

# What no mode changes, beside what it does.
        .ent op_cvt
op_cvt: cvt.w.s $f4, $f0
        cvt.s.w $f5, $f1
        c.f.s $f0, $f1
        mfc1  $t6, $f4
        addu  $s3, $s3, $t6
        jr    $ra
        mov.s $f2, $f5
        .end op_cvt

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
largest:
        .word 0x7FFFFFFF, 0x40000000

# A name, what carries it out, and over how many of the numbers outside Full.
tests:
        .word name_add, op_add, 32
        .word name_sub, op_sub, 32
        .word name_mul, op_mul, 32
        .word name_div, op_div, 32
        .word name_sqrt, op_sqrt, 32
        .word name_rsqrt, op_rsqrt, 32
        .word name_adda, op_adda, 32
        .word name_suba, op_suba, 32
        .word name_mula, op_mula, 32
        .word name_madd, op_madd, 32
        .word name_msub, op_msub, 32
        .word name_madd2, op_madd2, 32
        .word name_msub2, op_msub2, 32
        .word name_madda, op_madda, 32
        .word name_msuba, op_msuba, 32
        .word name_dot, op_dot, 32
        .word name_chain, op_chain, 32
        .word name_abs, op_abs, 16
        .word name_neg, op_neg, 16
        .word name_max, op_max, 16
        .word name_min, op_min, 16
        .word name_eq, op_eq, 32
        .word name_lt, op_lt, 32
        .word name_le, op_le, 32
        .word name_cvt, op_cvt, 32
        .word 0, 0, 0

msg_begin:  .asciz "-- TEST BEGIN\n"
msg_full:   .asciz "the clamping mode Full\n"
msg_other:  .asciz "a clamping mode other than Full\n"
msg_nl:     .asciz "\n"
msg_end:    .asciz "-- TEST END\n"
name_add:   .asciz "add.s    "
name_sub:   .asciz "sub.s    "
name_mul:   .asciz "mul.s    "
name_div:   .asciz "div.s    "
name_sqrt:  .asciz "sqrt.s   "
name_rsqrt: .asciz "rsqrt.s  "
name_adda:  .asciz "adda.s   "
name_suba:  .asciz "suba.s   "
name_mula:  .asciz "mula.s   "
name_madd:  .asciz "madd.s   "
name_msub:  .asciz "msub.s   "
name_madd2: .asciz "madd.s, the accumulator doubled   "
name_msub2: .asciz "msub.s, the accumulator carried   "
name_madda: .asciz "madda.s  "
name_msuba: .asciz "msuba.s  "
name_dot:   .asciz "a dot product   "
name_chain: .asciz "a chain of them "
name_abs:   .asciz "abs.s    "
name_neg:   .asciz "neg.s    "
name_max:   .asciz "max.s    "
name_min:   .asciz "min.s    "
name_eq:    .asciz "c.eq.s   "
name_lt:    .asciz "c.lt.s   "
name_le:    .asciz "c.le.s   "
name_cvt:   .asciz "cvt.w.s and cvt.s.w   "

        .bss
        .align 4
stack:  .space 4096
stack_top:
