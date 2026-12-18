# SPDX-License-Identifier: GPL-3.0-or-later
#
# VU0 micro programs that wait for what the EE gives them.
#
# A program can keep a micro program running on VU0 and give it its data a
# piece at a time: the micro program goes round a loop of one or two blocks
# that only tests a VI register, until the EE's code writes that register.
# At every transfer between the two, PCSX2's recompiler first brings VU0 up
# to the EE's time, so the micro program is stopped for its cycles and gone
# on with in the middle of that loop again and again (Ratchet & Clank 2
# makes thousands of such transfers a frame). The runtime lets the times
# round of one such run pass at once (WaitLoop in runtime/vu_interp.cpp):
# the micro program then has to be where it would have been, with the same
# flags and the same cycles used.
#
# The nine micro programs below differ in how they wait: in one block or in
# two, for a register against zero or against another, for each of the six
# conditions a branch can have; and the last goes on from its wait to a block
# that only tests a register too. Each takes its pieces one by one, adds a
# number and a vector up, and divides by a component, so that the flags and Q
# are on their way where it waits again. The EE gives the pieces after a
# while that is another for each, and between two it reads where the micro
# program is (TPC) and its flags, whatever they are, into $s7: the
# comparisons with stock PCSX2 hold that register, and all of VU0's, to
# stock's at every event test.
#
# What is printed holds under PCSX2's interpreters too: how many pieces each
# micro program took and what they add up to, and whether each of eight passes
# with other whiles gave the same.
#
# There is no console recording of this program: what it prints follows from
# what it gives the micro programs. It talks to nothing but VU0 and the EE's
# serial port, so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        # ---- the micro programs, into VU0's micro memory ----
        la    $t0, micro
        la    $t1, micro_end
        lui   $t2, 0x1100
1:      ld    $t3, 0($t0)
        addiu $t0, $t0, 8
        sd    $t3, 0($t2)
        bne   $t0, $t1, 1b
        addiu $t2, $t2, 8

        la    $s3, piece
        move  $s7, $zero              # what is read while the micro programs wait
        move  $s6, $zero              # the pass
        move  $fp, $zero              # results that were not the first pass's

next_pass:
        la    $s0, kinds
        move  $s1, $zero              # which micro program

next_kind:
        # ---- its registers as it wants them, and its start ----
        lhu   $t0, 2($s0)
        ctc2  $t0, $vi1
        lhu   $t0, 4($s0)
        ctc2  $t0, $vi4
        ctc2  $zero, $vi2             # pieces taken
        ctc2  $zero, $vi3
        ctc2  $zero, $vi5             # their sum
        addiu $t0, $zero, 1
        ctc2  $t0, $vi6               # what the ninth tests after its wait
        qmtc2 $zero, $vf3
        lhu   $t0, 0($s0)
        ctc2  $t0, $vi27              # CMSAR0
        vcallmsr $vi27
        move  $s2, $zero              # pieces given

next_piece:
        # ---- a while, another for each piece, program and pass ----
        sll   $t0, $s2, 3
        subu  $t0, $t0, $s2
        sll   $t1, $s1, 1
        addu  $t0, $t0, $t1
        sll   $t1, $s6, 2
        addu  $t1, $t1, $s6
        addu  $t0, $t0, $t1
        andi  $t0, $t0, 63
1:      bnez  $t0, 1b
        addiu $t0, $t0, -1
        jal   look
        nop

        # ---- until the micro program has taken what it was given ----
2:      cfc2  $t1, $vi2
        sll   $t2, $s7, 5
        srl   $t3, $s7, 27
        or    $t2, $t2, $t3
        bne   $t1, $s2, 2b
        xor   $s7, $t2, $t1

        # ---- the next piece, n: the vector (n, 2n, 1, 1) and the number n,
        # or 0 in the fortieth, the last ----
        addiu $s2, $s2, 1
        mtc1  $s2, $f0
        cvt.s.w $f0, $f0
        add.s $f1, $f0, $f0
        swc1  $f0, 0($s3)
        swc1  $f1, 4($s3)
        andi  $t0, $s2, 1
        beqz  $t0, 3f
        nop
        b     4f
        lqc2  $vf1, 0($s3)
3:      lq    $t2, 0($s3)
        qmtc2 $t2, $vf1
4:      slti  $t1, $s2, 40
        move  $t0, $zero
        movn  $t0, $s2, $t1
        ctc2  $t0, $vi3

        # ---- and the word that it is there ----
        lhu   $t0, 12($s0)
        bnez  $t0, 5f                 # the piece's number
        move  $t3, $s2
        andi  $t2, $s2, 1
        sll   $t2, $t2, 1
        addu  $t2, $s0, $t2
        lhu   $t3, 8($t2)             # one of two values, in turn
5:      lhu   $t0, 6($s0)
        beqz  $t0, 6f
        nop
        b     7f
        ctc2  $t3, $vi4
6:      ctc2  $t3, $vi1
7:      slti  $t0, $s2, 40
        bnez  $t0, next_piece
        nop

        # ---- the last piece ends the micro program ----
8:      cfc2  $t0, $vi29              # VPU_STAT
        andi  $t0, $t0, 1
        bnez  $t0, 8b
        nop
        jal   look
        nop
        la    $s4, result
        cfc2  $t0, $vi2
        sw    $t0, 0($s4)
        cfc2  $t0, $vi5
        sw    $t0, 4($s4)
        vftoi0.xyzw $vf4, $vf3
        sqc2  $vf4, 16($s4)

        # ---- the first pass prints it; the others compare with the first ----
        sll   $t0, $s1, 5
        la    $s5, first
        addu  $s5, $s5, $t0
        beqz  $s6, print
        nop
        ld    $t0, 0($s4)
        ld    $t1, 0($s5)
        bne   $t0, $t1, other
        ld    $t0, 16($s4)
        ld    $t1, 16($s5)
        bne   $t0, $t1, other
        ld    $t0, 24($s4)
        ld    $t1, 24($s5)
        beq   $t0, $t1, kind_done
        nop
other:  b     kind_done
        addiu $fp, $fp, 1

print:  lq    $t0, 0($s4)
        sq    $t0, 0($s5)
        lq    $t0, 16($s4)
        sq    $t0, 16($s5)
        lw    $a0, 16($s0)            # how it waits
        jal   puts
        nop
        jal   putdec
        lw    $a0, 0($s4)
        la    $a0, msg_pieces
        jal   puts
        nop
        jal   putdec
        lw    $a0, 4($s4)
        addiu $s5, $s4, 16
9:      la    $a0, msg_space
        jal   puts
        nop
        jal   putdec
        lw    $a0, 0($s5)
        addiu $s5, $s5, 4
        addiu $t0, $s4, 32
        bne   $s5, $t0, 9b
        nop
        la    $a0, msg_line
        jal   puts
        nop

kind_done:
        addiu $s1, $s1, 1
        addiu $t0, $zero, 9
        bne   $s1, $t0, next_kind
        addiu $s0, $s0, 20
        addiu $s6, $s6, 1
        addiu $t0, $zero, 8
        bne   $s6, $t0, next_pass
        nop

        la    $a0, msg_passes
        jal   puts
        nop
        jal   putdec
        move  $a0, $fp
        la    $a0, msg_line
        jal   puts
        nop
        la    $a0, msg_end
        jal   puts
        nop
10:     b     10b                     # the host stops the machine once it has seen the last line
        nop
        .end _start

# look(): where the micro program is and its flags, into $s7.
        .ent look
look:   cfc2  $t0, $vi26              # TPC
        sll   $t2, $s7, 5
        srl   $t3, $s7, 27
        or    $t2, $t2, $t3
        xor   $s7, $t2, $t0
        cfc2  $t0, $vi16              # the status flag
        sll   $t2, $s7, 5
        srl   $t3, $s7, 27
        or    $t2, $t2, $t3
        xor   $s7, $t2, $t0
        cfc2  $t0, $vi17              # the MAC flag
        sll   $t2, $s7, 5
        srl   $t3, $s7, 27
        or    $t2, $t2, $t3
        xor   $s7, $t2, $t0
        cfc2  $t0, $vi18              # the clip flag
        sll   $t2, $s7, 5
        srl   $t3, $s7, 27
        or    $t2, $t2, $t3
        xor   $s7, $t2, $t0
        cfc2  $t0, $vi26
        sll   $t2, $s7, 5
        srl   $t3, $s7, 27
        or    $t2, $t2, $t3
        jr    $ra
        xor   $s7, $t2, $t0
        .end look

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
        # The micro programs, 128 bytes apart, each pair the lower instruction
        # first. All but the waits and the lower instruction of the second pair
        # that follows are the same: the sums (IADD vi05, vi05, vi03; ADD.xyzw
        # vf03, vf03, vf01), the wait made ready again (and CLIPw.xyz vf01,
        # vf01w), one piece more taken (IADDIU vi02, vi02, 1), DIV Q, vf00w,
        # vf01x, and back to the wait unless the piece's number was 0.
        .align 4
micro:
        .word 0x520107FF, 0x000002FF  # 0: IBNE vi01, vi00, itself
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10010001, 0x01C109FF  #    IADDIU vi01, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F9, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 48
        .word 0x50010003, 0x000002FF  # 1: IBEQ vi01, vi00, out; B back
        .word 0x8000033C, 0x000002FF
        .word 0x400007FD, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10010001, 0x01C109FF  #    IADDIU vi01, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F7, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 32
        .word 0x520127FF, 0x000002FF  # 2: IBNE vi01, vi04, itself
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10010801, 0x01C109FF  #    IADDIU vi01, vi01, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F9, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 48
        .word 0x5E000FFF, 0x000002FF  # 3: IBGEZ vi01, itself
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10010001, 0x01C109FF  #    IADDIU vi01, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F9, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 48
        .word 0x5C000803, 0x000002FF  # 4: IBLEZ vi01, out; B back
        .word 0x8000033C, 0x000002FF
        .word 0x400007FD, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10010001, 0x01C109FF  #    IADDIU vi01, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F7, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 32
        .word 0x500127FF, 0x000002FF  # 5: IBEQ vi01, vi04, itself
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10040001, 0x01C109FF  #    IADDIU vi04, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F9, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 48
        .word 0x58000FFF, 0x000002FF  # 6: IBLTZ vi01, itself
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x12010001, 0x01C109FF  #    ISUBIU vi01, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F9, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 48
        .word 0x5A000FFF, 0x000002FF  # 7: IBGTZ vi01, itself
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10010001, 0x01C109FF  #    IADDIU vi01, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F9, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
        .space 48
        .word 0x520107FF, 0x000002FF  # 8: IBNE vi01, vi00, itself; then
        .word 0x8000033C, 0x000002FF
        .word 0x52060001, 0x000002FF  #    IBNE vi06, vi00, the pair after the next
        .word 0x8000033C, 0x000002FF
        .word 0x80032970, 0x01E118E8
        .word 0x10010001, 0x01C109FF  #    IADDIU vi01, vi00, 1
        .word 0x10021001, 0x000002FF
        .word 0x806103BC, 0x000002FF
        .word 0x520307F7, 0x000002FF
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x400002FF
        .word 0x8000033C, 0x000002FF
micro_end:

        # Of each: where it starts (in pairs), VI01 and VI04 before it starts,
        # whether VI04 is what the EE writes when a piece is there (0: VI01), the
        # two values it writes there in turn, or 1 for the piece's number in
        # their place; and its line.
kinds:  .half 0x00, 1, 0, 0, 0, 0, 0, 0
        .word msg_0
        .half 0x10, 1, 0, 0, 0, 0, 0, 0
        .word msg_1
        .half 0x20, 1, 0, 1, 0, 0, 1, 0
        .word msg_2
        .half 0x30, 1, 0, 0, 0xFFFF, 0x8000, 0, 0
        .word msg_3
        .half 0x40, 1, 0, 0, 0, 0xFFFB, 0, 0
        .word msg_4
        .half 0x50, 1, 1, 1, 0, 7, 0, 0
        .word msg_5
        .half 0x60, 0xFFFF, 0, 0, 0, 9, 0, 0
        .word msg_6
        .half 0x70, 1, 0, 0, 0, 0xFFFD, 0, 0
        .word msg_7
        .half 0x80, 1, 0, 0, 0, 0, 0, 0
        .word msg_8

msg_begin:  .asciz "-- TEST BEGIN\n"
msg_0:      .asciz "one block, while the register is not zero: "
msg_1:      .asciz "two blocks, until the register is zero: "
msg_2:      .asciz "one block, while two registers differ: "
msg_3:      .asciz "one block, while the register is not below zero: "
msg_4:      .asciz "two blocks, until the register is not above zero: "
msg_5:      .asciz "one block, while two registers are the same: "
msg_6:      .asciz "one block, while the register is below zero: "
msg_7:      .asciz "one block, while the register is above zero: "
msg_8:      .asciz "one block, then one that tests another register: "
msg_pieces: .asciz " pieces, "
msg_space:  .asciz " "
msg_line:   .asciz "\n"
msg_passes: .asciz "in seven more passes, results that were not these: "
msg_end:    .asciz "-- TEST END\n"

        .data
        .align 4
piece:  .word 0, 0, 0x3F800000, 0x3F800000

        .bss
        .align 4
result: .space 32
first:  .space 288
stack:  .space 4096
stack_top:
