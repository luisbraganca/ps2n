# SPDX-License-Identifier: GPL-3.0-or-later
#
# Upper instructions that write x, y and z of their result and update no
# flag, on both VUs.
#
# PS2Native's VU interpreter carries out such a step of VU1's by a function
# made for it, the components it writes constant (docs/adr/0095): the
# commonest kind of VU1's steps in Killzone's first fight. VU0's, a step that
# updates a flag, one that writes other components, and one in a clamp mode
# no function is made for are carried out as before. Of the 123 pairs of the
# micro program below, 27 are such steps when VU1 runs them: every kind of
# upper instruction that writes a VF register or ACC (MAX, MINI, ADD, SUB,
# MUL, MADD, MSUB, ADDA, SUBA, MULA, MADDA, MSUBA), and each kind of second
# operand (a register, one of its components, I, Q). They write registers
# that held something else first, so that what they keep shows: w, and ACC's
# w, which an ADDA of all four set before. Among them one whose result goes
# to the register it reads, one that reads a register three times, VF00 read
# and written, and the extremes of the PS2's numbers: the largest, a pattern
# of all ones, a denormal, minus infinity's pattern, both zeros. Then other
# masks, and a step that writes x, y and z but updates the flags: FMAND and
# FSAND read them four pairs after it, past a step that updates them too and
# two that update none. PCSX2's flag hack is what leaves the 27's flags
# alone (mVU's, on by default): with it off, only MAX's and MINI's ten are
# such steps, since they update no flag. In the clamp modes Extra and
# Extra + Sign none are: no function is made for them.
#
# The EE writes the micro program into both VUs' micro memory and its
# numbers into both data memories, runs it on VU1 (MSCAL through VIF1's
# FIFO) and then on VU0 (VCALLMS), waits for each, and prints what each
# stored: every word of every result, ACC twice, VF00, the MAC flag and the
# status flag. Every word, and how many times it asked whether each VU had
# ended, goes into $s7 too, which the comparisons of two runs hold at every
# event test.
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompilers compute. It talks to nothing but the VUs, VIF1's FIFO
# and the EE's serial port, so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop
        move  $s7, $zero

        # ---- the micro program, into both VUs' micro memory ----
        la    $t0, micro
        la    $t1, micro_end
        lui   $t2, 0x1100              # VU0's micro memory
        lui   $t3, 0x1100
        ori   $t3, $t3, 0x8000         # VU1's
1:      ld    $t4, 0($t0)
        addiu $t0, $t0, 8
        sd    $t4, 0($t2)
        sd    $t4, 0($t3)
        addiu $t2, $t2, 8
        bne   $t0, $t1, 1b
        addiu $t3, $t3, 8

        # ---- its numbers, into both data memories, the results' room cleared ----
        lui   $s0, 0x1100
        jal   fill
        ori   $s0, $s0, 0x4000         # VU0's data memory
        lui   $s0, 0x1100
        jal   fill
        ori   $s0, $s0, 0xC000         # VU1's

        # ---- VU1: MSCAL 0 through VIF1's FIFO, and until it has ended ----
        la    $t0, mscal
        lq    $t1, 0($t0)
        lui   $t2, 0x1000
        sq    $t1, 0x5000($t2)         # VIF1_FIFO
        move  $t3, $zero
2:      cfc2  $t0, $vi29               # VPU_STAT: VU1 running
        andi  $t0, $t0, 0x100
        beqz  $t0, 3f
        nop
        b     2b
        addiu $t3, $t3, 1
3:      jal   fold
        move  $a0, $t3

        # ---- VU0: the same program, from the same address ----
        # The EE counts down long enough for VU0 to have ended at an event
        # test before it first asks: with the game fix VUSyncHack or
        # FullVU0SyncHack, stock PCSX2's run is not the same twice where the
        # EE makes a COP2 transfer while VU0 runs
        # (tests/same-as-stock-known-differences.cmake).
        ctc2  $zero, $vi27             # CMSAR0
        vcallmsr $vi27
        lui   $t3, 1                   # 65,536 times round
7:      bnez  $t3, 7b
        addiu $t3, $t3, -1
        move  $t3, $zero
4:      cfc2  $t0, $vi29               # VPU_STAT: VU0 running
        andi  $t0, $t0, 1
        beqz  $t0, 5f
        nop
        b     4b
        addiu $t3, $t3, 1
5:      jal   fold
        move  $a0, $t3

        # ---- what each stored ----
        la    $a0, msg_vu1
        jal   puts
        nop
        lui   $s0, 0x1100
        jal   results
        ori   $s0, $s0, 0xC000
        la    $a0, msg_vu0
        jal   puts
        nop
        lui   $s0, 0x1100
        jal   results
        ori   $s0, $s0, 0x4000

        la    $a0, msg_end
        jal   puts
        nop
6:      b     6b                       # the host stops the machine once it has seen the last line
        nop
        .end _start

# fill(): the numbers at the start of the data memory at $s0, and the
# quadwords 0x10 to 0x3F cleared.
        .ent fill
fill:   la    $t0, numbers
        la    $t1, numbers_end
        move  $t2, $s0
1:      ld    $t3, 0($t0)
        addiu $t0, $t0, 8
        sd    $t3, 0($t2)
        bne   $t0, $t1, 1b
        addiu $t2, $t2, 8
        addiu $t2, $s0, 0x100
        addiu $t1, $s0, 0x400
2:      sd    $zero, 0($t2)
        addiu $t2, $t2, 8
        bne   $t2, $t1, 2b
        nop
        jr    $ra
        nop
        .end fill

# results(): each line of `lines` with the four words of its quadword in the
# data memory at $s0, in hexadecimal, each folded into $s7.
        .ent results
results: addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        la    $s1, lines
1:      lw    $a0, 4($s1)              # the line's text
        beqz  $a0, 3f
        nop
        jal   puts
        nop
        lw    $t0, 0($s1)              # its quadword
        sll   $t0, $t0, 4
        addu  $s2, $s0, $t0
        addiu $s3, $s2, 16
2:      jal   fold
        lw    $a0, 0($s2)
        lw    $a0, 0($s2)
        jal   puthex
        addiu $s2, $s2, 4
        bne   $s2, $s3, 2b
        nop
        la    $a0, msg_line
        jal   puts
        nop
        b     1b
        addiu $s1, $s1, 8
3:      ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end results

# fold(n): n into $s7.
        .ent fold
fold:   sll   $t2, $s7, 5
        srl   $t3, $s7, 27
        or    $t2, $t2, $t3
        jr    $ra
        xor   $s7, $t2, $a0
        .end fold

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

# puthex(n): a space and n's 32 bits in hexadecimal.
        .ent puthex
puthex: lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180        # SIO_TXFIFO
        addiu $t0, $zero, 32          # ' '
        sb    $t0, 0($t1)
        addiu $t2, $zero, 28
1:      srlv  $t0, $a0, $t2
        andi  $t0, $t0, 15
        sltiu $t3, $t0, 10
        bnez  $t3, 2f
        addiu $t0, $t0, 48            # '0' + digit
        addiu $t0, $t0, 7             # 'A' - '0' - 10
2:      sb    $t0, 0($t1)
        bnez  $t2, 1b
        addiu $t2, $t2, -4
        jr    $ra
        nop
        .end puthex

        .rodata
        .align 4
mscal:  .word 0x14000000, 0, 0, 0     # MSCAL 0, then three NOPs

        # The numbers, from quadword 0 of the data memory: A, B, C, D, the
        # marker M a destination holds before, E.
        .align 4
numbers: .word 0x3FC00000, 0xC0000000, 0x00000000, 0x40E00000   # 1.5, -2, +0, 7
        .word 0x80000000, 0x40500000, 0x80000000, 0xC0A00000    # -0, 3.25, -0, -5
        .word 0x7F7FFFFF, 0x7FFFFFFF, 0x00000001, 0xFF800000    # the largest, all ones, a denormal, minus infinity's pattern
        .word 0x3F000000, 0x3E800000, 0xBF800000, 0x42C80000    # 0.5, 0.25, -1, 100
        .word 0x11111111, 0x22222222, 0x33333333, 0x44444444    # M
        .word 0x40000000, 0x40800000, 0x41000000, 0x41800000    # 2, 4, 8, 16
numbers_end:

        # The micro program, each pair the lower instruction first. vf01 to
        # vf05 are A, B, C, D and E; vf10 to vf28, M where nothing else is
        # said; Q is 0.5, I 3.0, ACC (2, 4, 8, 17).
        .align 4
micro:
        .word 0x01E10000, 0x000002FF  # LQ vf01, 0(vi00): A
        .word 0x01E20001, 0x000002FF  # LQ vf02, 1(vi00): B
        .word 0x01E30002, 0x000002FF  # LQ vf03, 2(vi00): C
        .word 0x01E40003, 0x000002FF  # LQ vf04, 3(vi00): D
        .word 0x01E50005, 0x000002FF  # LQ vf05, 5(vi00): E
        .word 0x12010001, 0x000002FF  # ISUBIU vi01, vi00, 1
        .word 0x01EA0004, 0x000002FF  # LQ vf10, 4(vi00): M
        .word 0x01EB0004, 0x000002FF  # LQ vf11, 4(vi00): M
        .word 0x01EC0004, 0x000002FF  # LQ vf12, 4(vi00): M
        .word 0x01ED0004, 0x000002FF  # LQ vf13, 4(vi00): M
        .word 0x01EE0004, 0x000002FF  # LQ vf14, 4(vi00): M
        .word 0x01EF0000, 0x000002FF  # LQ vf15, 0(vi00): A
        .word 0x01F00003, 0x000002FF  # LQ vf16, 3(vi00): D
        .word 0x01F10004, 0x000002FF  # LQ vf17, 4(vi00): M
        .word 0x01F20004, 0x000002FF  # LQ vf18, 4(vi00): M
        .word 0x01F30004, 0x000002FF  # LQ vf19, 4(vi00): M
        .word 0x01F40004, 0x000002FF  # LQ vf20, 4(vi00): M
        .word 0x01F50004, 0x000002FF  # LQ vf21, 4(vi00): M
        .word 0x01F60004, 0x000002FF  # LQ vf22, 4(vi00): M
        .word 0x01F70004, 0x000002FF  # LQ vf23, 4(vi00): M
        .word 0x01F80003, 0x000002FF  # LQ vf24, 3(vi00): D
        .word 0x01F90004, 0x000002FF  # LQ vf25, 4(vi00): M
        .word 0x01FA0004, 0x000002FF  # LQ vf26, 4(vi00): M
        .word 0x01FB0004, 0x000002FF  # LQ vf27, 4(vi00): M
        .word 0x01FC0004, 0x000002FF  # LQ vf28, 4(vi00): M
        .word 0x80852BBC, 0x000002FF  # DIV Q, vf05x, vf05y: 0.5
        .word 0x800003BF, 0x000002FF  # WAITQ
        .word 0x40400000, 0x800002FF  # I = 3.0
        .word 0x8000033C, 0x01E502BC  # ADDA.xyzw ACC, vf00, vf05
        .word 0x8000033C, 0x01C20AAB  # MAX.xyz vf10, vf01, vf02
        .word 0x8000033C, 0x01C20AEF  # MINI.xyz vf11, vf01, vf02
        .word 0x8000033C, 0x01C21B11  # MAXy.xyz vf12, vf03, vf02y
        .word 0x8000033C, 0x01C01B5F  # MINIi.xyz vf13, vf03, I
        .word 0x8000033C, 0x01C103AB  # MAX.xyz vf14, vf00, vf01
        .word 0x8000033C, 0x01C27BEB  # MAX.xyz vf15, vf15, vf02 (vf15 A)
        .word 0x8000033C, 0x01D0142F  # MINI.xyz vf16, vf02, vf16 (vf16 D)
        .word 0x8000033C, 0x01C40C68  # ADD.xyz vf17, vf01, vf04
        .word 0x8000033C, 0x01C124AC  # SUB.xyz vf18, vf04, vf01
        .word 0x8000033C, 0x01C40CEA  # MUL.xyz vf19, vf01, vf04
        .word 0x8000033C, 0x01C52518  # MULx.xyz vf20, vf04, vf05x
        .word 0x8000033C, 0x01C50D43  # ADDw.xyz vf21, vf01, vf05w
        .word 0x8000033C, 0x01C0259E  # MULi.xyz vf22, vf04, I
        .word 0x8000033C, 0x01C025DC  # MULq.xyz vf23, vf04, Q
        .word 0x8000033C, 0x01D8C62A  # MUL.xyz vf24, vf24, vf24 (vf24 D)
        .word 0x8000033C, 0x01C122FC  # SUBA.xyz ACC, vf04, vf01
        .word 0x8000033C, 0x01E0018C  # MSUBx.xyzw vf06, vf00, vf00x: ACC
        .word 0x8000033C, 0x01C5103F  # ADDAw.xyz ACC, vf02, vf05w
        .word 0x8000033C, 0x01E001CC  # MSUBx.xyzw vf07, vf00, vf00x: ACC
        .word 0x8000033C, 0x01C40ABE  # MULA.xyz ACC, vf01, vf04
        .word 0x8000033C, 0x01E0074C  # MSUBx.xyzw vf29, vf00, vf00x: ACC
        .word 0x8000033C, 0x01C520BD  # MADDAy.xyz ACC, vf04, vf05y
        .word 0x8000033C, 0x01C508FC  # MSUBAx.xyz ACC, vf01, vf05x
        .word 0x8000033C, 0x01C40E69  # MADD.xyz vf25, vf01, vf04
        .word 0x8000033C, 0x01C5268E  # MSUBz.xyz vf26, vf04, vf05z
        .word 0x8000033C, 0x01C31EE8  # ADD.xyz vf27, vf03, vf03
        .word 0x8000033C, 0x01C41F2A  # MUL.xyz vf28, vf03, vf04
        .word 0x8000033C, 0x01E0078C  # MSUBx.xyzw vf30, vf00, vf00x: ACC
        .word 0x8000033C, 0x01C2082B  # MAX.xyz vf00, vf01, vf02
        .word 0x03E05010, 0x000002FF  # SQ vf10, 0x10(vi00)
        .word 0x03E05811, 0x000002FF  # SQ vf11, 0x11(vi00)
        .word 0x03E06012, 0x000002FF  # SQ vf12, 0x12(vi00)
        .word 0x03E06813, 0x000002FF  # SQ vf13, 0x13(vi00)
        .word 0x03E07014, 0x000002FF  # SQ vf14, 0x14(vi00)
        .word 0x03E07815, 0x000002FF  # SQ vf15, 0x15(vi00)
        .word 0x03E08016, 0x000002FF  # SQ vf16, 0x16(vi00)
        .word 0x03E08817, 0x000002FF  # SQ vf17, 0x17(vi00)
        .word 0x03E09018, 0x000002FF  # SQ vf18, 0x18(vi00)
        .word 0x03E09819, 0x000002FF  # SQ vf19, 0x19(vi00)
        .word 0x03E0A01A, 0x000002FF  # SQ vf20, 0x1a(vi00)
        .word 0x03E0A81B, 0x000002FF  # SQ vf21, 0x1b(vi00)
        .word 0x03E0B01C, 0x000002FF  # SQ vf22, 0x1c(vi00)
        .word 0x03E0B81D, 0x000002FF  # SQ vf23, 0x1d(vi00)
        .word 0x03E0C01E, 0x000002FF  # SQ vf24, 0x1e(vi00)
        .word 0x03E0C81F, 0x000002FF  # SQ vf25, 0x1f(vi00)
        .word 0x03E0D020, 0x000002FF  # SQ vf26, 0x20(vi00)
        .word 0x03E0D821, 0x000002FF  # SQ vf27, 0x21(vi00)
        .word 0x03E0E022, 0x000002FF  # SQ vf28, 0x22(vi00)
        .word 0x03E0E823, 0x000002FF  # SQ vf29, 0x23(vi00)
        .word 0x03E0F024, 0x000002FF  # SQ vf30, 0x24(vi00)
        .word 0x03E00025, 0x000002FF  # SQ vf00, 0x25(vi00)
        .word 0x03E03026, 0x000002FF  # SQ vf06, 0x26(vi00)
        .word 0x03E03827, 0x000002FF  # SQ vf07, 0x27(vi00)
        .word 0x01EA0004, 0x000002FF  # LQ vf10, 4(vi00): M
        .word 0x01EB0004, 0x000002FF  # LQ vf11, 4(vi00): M
        .word 0x01EC0004, 0x000002FF  # LQ vf12, 4(vi00): M
        .word 0x01ED0004, 0x000002FF  # LQ vf13, 4(vi00): M
        .word 0x01EE0004, 0x000002FF  # LQ vf14, 4(vi00): M
        .word 0x01EF0004, 0x000002FF  # LQ vf15, 4(vi00): M
        .word 0x01F00004, 0x000002FF  # LQ vf16, 4(vi00): M
        .word 0x01F10004, 0x000002FF  # LQ vf17, 4(vi00): M
        .word 0x01F20004, 0x000002FF  # LQ vf18, 4(vi00): M
        .word 0x01F30004, 0x000002FF  # LQ vf19, 4(vi00): M
        .word 0x01F40004, 0x000002FF  # LQ vf20, 4(vi00): M
        .word 0x01F50004, 0x000002FF  # LQ vf21, 4(vi00): M
        .word 0x8000033C, 0x01040AA8  # ADD.x vf10, vf01, vf04
        .word 0x8000033C, 0x01840AE8  # ADD.xy vf11, vf01, vf04
        .word 0x8000033C, 0x00E40B2A  # MUL.yzw vf12, vf01, vf04
        .word 0x8000033C, 0x00220B6B  # MAX.w vf13, vf01, vf02
        .word 0x8000033C, 0x01E20BAB  # MAX.xyzw vf14, vf01, vf02
        .word 0x8000033C, 0x01420BEF  # MINI.xz vf15, vf01, vf02
        .word 0x8000033C, 0x01E20C28  # ADD.xyzw vf16, vf01, vf02
        .word 0x8000033C, 0x01E1246C  # SUB.xyzw vf17, vf04, vf01
        .word 0x8000033C, 0x01C41CAA  # MUL.xyz vf18, vf03, vf04: its flags read
        .word 0x8000033C, 0x01E41CE8  # ADD.xyzw vf19, vf03, vf04
        .word 0x8000033C, 0x01C20D2B  # MAX.xyz vf20, vf01, vf02
        .word 0x8000033C, 0x01C20D6F  # MINI.xyz vf21, vf01, vf02
        .word 0x34020800, 0x000002FF  # FMAND vi02, vi01
        .word 0x2C2307FF, 0x000002FF  # FSAND vi03, 0xfff
        .word 0x03E05028, 0x000002FF  # SQ vf10, 0x28(vi00)
        .word 0x03E05829, 0x000002FF  # SQ vf11, 0x29(vi00)
        .word 0x03E0602A, 0x000002FF  # SQ vf12, 0x2a(vi00)
        .word 0x03E0682B, 0x000002FF  # SQ vf13, 0x2b(vi00)
        .word 0x03E0702C, 0x000002FF  # SQ vf14, 0x2c(vi00)
        .word 0x03E0782D, 0x000002FF  # SQ vf15, 0x2d(vi00)
        .word 0x03E0802E, 0x000002FF  # SQ vf16, 0x2e(vi00)
        .word 0x03E0882F, 0x000002FF  # SQ vf17, 0x2f(vi00)
        .word 0x03E09030, 0x000002FF  # SQ vf18, 0x30(vi00)
        .word 0x03E09831, 0x000002FF  # SQ vf19, 0x31(vi00)
        .word 0x03E0A032, 0x000002FF  # SQ vf20, 0x32(vi00)
        .word 0x03E0A833, 0x000002FF  # SQ vf21, 0x33(vi00)
        .word 0x0B020034, 0x000002FF  # ISW.x vi02, 0x34(vi00)
        .word 0x0B030035, 0x400002FF  # ISW.x vi03, 0x35(vi00); the E bit
        .word 0x8000033C, 0x000002FF  # 
micro_end:

        # What is printed: each quadword stored, and its line's text.
        .align 2
lines:  .word 0x10, msg_10
        .word 0x11, msg_11
        .word 0x12, msg_12
        .word 0x13, msg_13
        .word 0x14, msg_14
        .word 0x15, msg_15
        .word 0x16, msg_16
        .word 0x17, msg_17
        .word 0x18, msg_18
        .word 0x19, msg_19
        .word 0x1A, msg_1a
        .word 0x1B, msg_1b
        .word 0x1C, msg_1c
        .word 0x1D, msg_1d
        .word 0x1E, msg_1e
        .word 0x1F, msg_1f
        .word 0x20, msg_20
        .word 0x21, msg_21
        .word 0x22, msg_22
        .word 0x23, msg_23
        .word 0x24, msg_24
        .word 0x25, msg_25
        .word 0x26, msg_26
        .word 0x27, msg_27
        .word 0x28, msg_28
        .word 0x29, msg_29
        .word 0x2A, msg_2a
        .word 0x2B, msg_2b
        .word 0x2C, msg_2c
        .word 0x2D, msg_2d
        .word 0x2E, msg_2e
        .word 0x2F, msg_2f
        .word 0x30, msg_30
        .word 0x31, msg_31
        .word 0x32, msg_32
        .word 0x33, msg_33
        .word 0x34, msg_34
        .word 0x35, msg_35
        .word 0, 0

msg_begin:  .asciz "-- TEST BEGIN\n"
msg_vu1:    .asciz "VU1:\n"
msg_vu0:    .asciz "VU0:\n"
msg_10:     .asciz "MAX.xyz A, B:"
msg_11:     .asciz "MINI.xyz A, B:"
msg_12:     .asciz "MAXy.xyz C, B.y:"
msg_13:     .asciz "MINIi.xyz C, I:"
msg_14:     .asciz "MAX.xyz VF00, A:"
msg_15:     .asciz "MAX.xyz into its first source, A, B:"
msg_16:     .asciz "MINI.xyz into its second source, B, D:"
msg_17:     .asciz "ADD.xyz A, D:"
msg_18:     .asciz "SUB.xyz D, A:"
msg_19:     .asciz "MUL.xyz A, D:"
msg_1a:     .asciz "MULx.xyz D, E.x:"
msg_1b:     .asciz "ADDw.xyz A, E.w:"
msg_1c:     .asciz "MULi.xyz D, I:"
msg_1d:     .asciz "MULq.xyz D, Q:"
msg_1e:     .asciz "MUL.xyz into both its sources, D, D:"
msg_1f:     .asciz "MADD.xyz ACC, A, D:"
msg_20:     .asciz "MSUBz.xyz ACC, D, E.z:"
msg_21:     .asciz "ADD.xyz C, C:"
msg_22:     .asciz "MUL.xyz C, D:"
msg_23:     .asciz "ACC after MULA.xyz A, D:"
msg_24:     .asciz "ACC after MADDAy.xyz D, E.y and MSUBAx.xyz A, E.x:"
msg_25:     .asciz "VF00 after MAX.xyz into it:"
msg_26:     .asciz "ACC after SUBA.xyz D, A:"
msg_27:     .asciz "ACC after ADDAw.xyz B, E.w:"
msg_28:     .asciz "ADD.x A, D:"
msg_29:     .asciz "ADD.xy A, D:"
msg_2a:     .asciz "MUL.yzw A, D:"
msg_2b:     .asciz "MAX.w A, B:"
msg_2c:     .asciz "MAX.xyzw A, B:"
msg_2d:     .asciz "MINI.xz A, B:"
msg_2e:     .asciz "ADD.xyzw A, B:"
msg_2f:     .asciz "SUB.xyzw D, A:"
msg_30:     .asciz "MUL.xyz C, D, its flags read:"
msg_31:     .asciz "ADD.xyzw C, D:"
msg_32:     .asciz "MAX.xyz A, B, after it:"
msg_33:     .asciz "MINI.xyz A, B, after it:"
msg_34:     .asciz "the MAC flag (FMAND):"
msg_35:     .asciz "the status flag (FSAND):"
msg_line:   .asciz "\n"
msg_end:    .asciz "-- TEST END\n"

        .bss
        .align 4
stack:  .space 4096
stack_top:
