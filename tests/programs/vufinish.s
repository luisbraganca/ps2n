# SPDX-License-Identifier: GPL-3.0-or-later
#
# Waits for what VU1 tells the GS.
#
# A micro program on VU1 works for a while and then sends the GS a packet that
# writes its FINISH register. The EE clears the bit that stands for it in the
# GS's status register, starts the micro program, and goes round a loop until
# the bit is set. Sixteen times over in each of three loops: one that asks a
# function whether it is; one of one block, and one of two with a count that
# would give up, which compiled code lets pass by itself (the loops of gswait.s).
#
# With VU1 on the EE's thread the bit is set as the micro program is started,
# in PS2Native as in PCSX2, and the loop is gone round once. On PCSX2's own VU
# thread, as games are played, it is set at the first event test after that
# thread has got there: when that is depends on the computer, not on the
# EE's time. An event test that finds a program waiting lets the time up to the
# next event pass at once (PassWait in runtime/ee_provider.cpp,
# docs/adr/0106), and so does compiled code at the end of a loop it knows
# (skipFixedLoop and waitLoopRounds there, docs/adr/0075). Each has to leave the
# wait alone for as long as that thread has work: otherwise frames of the
# console's time go by while the micro program runs, and a game that waits so
# draws fewer pictures. programs/look-ahead/vu-thread checks that they do, and
# vu-thread-paced that they do at the console's pace too, where the EE's thread is
# asleep at the end of a frame when the bit comes.
#
# What is printed is how often the bit came: sixteen times in each loop, whatever
# carries VU1 out.
#
# There is no console recording of this program: what it prints follows from
# what it does. It talks to nothing but VU1, VIF1's FIFO, the GIF's control
# register, the GS's status register and the EE's serial port, so ps2n-recomp
# assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        # ---- the micro program and its packet, into VU1's memories ----
        la    $t0, micro
        la    $t1, micro_end
        lui   $t2, 0x1100
        ori   $t2, $t2, 0x8000        # VU1's micro memory
1:      ld    $t3, 0($t0)
        addiu $t0, $t0, 8
        sd    $t3, 0($t2)
        bne   $t0, $t1, 1b
        addiu $t2, $t2, 8
        la    $t0, packet
        lui   $t2, 0x1100
        ori   $t2, $t2, 0xc000        # VU1's data memory
        ld    $t3, 0($t0)
        sd    $t3, 0($t2)
        ld    $t3, 8($t0)
        sd    $t3, 8($t2)
        ld    $t3, 16($t0)
        sd    $t3, 16($t2)
        ld    $t3, 24($t0)
        sd    $t3, 24($t2)

        # The BIOS leaves the GIF with a packet of its own begun: VU1's would wait
        # behind it. GIF_CTRL's RST.
        lui   $t0, 0x1000
        addiu $t1, $zero, 1
        sw    $t1, 0x3000($t0)

        lui   $s0, 0x1200
        ori   $s0, $s0, 0x1000        # GS_CSR
        la    $s1, mscal
        lui   $s2, 0x1000
        ori   $s2, $s2, 0x5000        # VIF1_FIFO

        # ---- a loop that asks a function ----
        addiu $s3, $zero, 16          # how often
        move  $s4, $zero              # how often the bit came
2:      jal   start
        nop
3:      jal   finished
        nop
        beqz  $v0, 3b
        nop
        addu  $s4, $s4, $v0
        addiu $s3, $s3, -1
        bnez  $s3, 2b
        nop
        la    $a0, msg_function
        jal   tell
        nop

        # ---- a loop of one block: load, mask, branch back ----
        addiu $s3, $zero, 16
        move  $s4, $zero
4:      jal   start
        nop
5:      ld    $v0, 0($s0)
        andi  $v0, $v0, 2
        beqz  $v0, 5b
        nop
        srl   $v0, $v0, 1
        addu  $s4, $s4, $v0
        addiu $s3, $s3, -1
        bnez  $s3, 4b
        nop
        la    $a0, msg_block
        jal   tell
        nop

        # ---- of two blocks, with a count that would give up, after more times
        # round than any computer takes for the micro program ----
        addiu $s3, $zero, 16
        move  $s4, $zero
6:      jal   start
        nop
        lui   $v1, 0x7fff
7:      beqz  $v1, 8f
        nop
        ld    $v0, 0($s0)
        andi  $v0, $v0, 2
        beqzl $v0, 7b
        addiu $v1, $v1, -1
8:      sltu  $v0, $zero, $v1
        addu  $s4, $s4, $v0
        addiu $s3, $s3, -1
        bnez  $s3, 6b
        nop
        la    $a0, msg_count
        jal   tell
        nop

        la    $a0, msg_end
        jal   puts
        nop
9:      b     9b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# start(): takes FINISH back, by storing its bit, and starts the micro program.
        .ent start
start:  addiu $t0, $zero, 2
        sd    $t0, 0($s0)
        lq    $t1, 0($s1)
        jr    $ra
        sq    $t1, 0($s2)             # MSCAL 0
        .end start

# tell(loop): "<loop>: the bit came <$s4> times".
        .ent tell
tell:   addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        jal   puts
        nop
        jal   putdec
        move  $a0, $s4
        la    $a0, msg_times
        jal   puts
        nop
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end tell

# finished(): 1 if the GS's status has FINISH.
        .ent finished
finished: ld  $v0, 0($s0)
        andi  $v0, $v0, 2
        jr    $ra
        srl   $v0, $v0, 1
        .end finished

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
        .align 4
mscal:  .word 0x14000000, 0, 0, 0     # MSCAL 0, then three NOPs

        # A GIFtag for one quadword of register writes, the last of its packet,
        # and the write: FINISH.
packet: .word 0x00008001, 0x10000000, 0x0000000E, 0
        .word 0, 0, 0x00000061, 0

        # The micro program, each pair the lower instruction first: twelve times
        # 32,767 rounds of four pairs, some million and a half cycles, and the packet
        # sent. (PCSX2 lets a run of VU1 go on for three million at most.)
        .align 4
micro:  .word 0x1002000C, 0x000002FF  #    IADDIU vi02, vi00, 12
1:      .word 0x11E107FF, 0x000002FF  # 1: IADDIU vi01, vi00, 0x7FFF
        .word 0x12010801, 0x000002FF  # 2: ISUBIU vi01, vi01, 1
        .word 0x8000033C, 0x000002FF
        .word 0x520107FD, 0x000002FF  #    IBNE vi01, vi00, 2b
        .word 0x8000033C, 0x000002FF
        .word 0x12021001, 0x000002FF  #    ISUBIU vi02, vi02, 1
        .word 0x8000033C, 0x000002FF
        .word 0x520207F8, 0x000002FF  #    IBNE vi02, vi00, 1b
        .word 0x8000033C, 0x000002FF
        .word 0x800006FC, 0x000002FF  #    XGKICK vi00
        .word 0x8000033C, 0x400002FF  #    and the end
        .word 0x8000033C, 0x000002FF
        .word 0x8000033C, 0x000002FF
micro_end:

msg_begin:      .asciz "-- TEST BEGIN\n"
msg_function:   .asciz "asked by a function: the bit came "
msg_block:      .asciz "in a loop of one block: the bit came "
msg_count:      .asciz "in a loop with a count: the bit came "
msg_times:      .asciz " times\n"
msg_end:        .asciz "-- TEST END\n"

        .bss
        .align 4
stack:  .space 4096
stack_top:
