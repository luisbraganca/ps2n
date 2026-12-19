# SPDX-License-Identifier: GPL-3.0-or-later
#
# The branches and jumps the console-recorded branch tests leave out, with
# their delay slots: those on the coprocessors' conditions (BC0, BC1, BC2,
# each likely or not), JR and JALR with the link in other registers or none,
# and the branches that link and compare the link register itself. Since
# docs/adr/0094 the interpreter carries a branch that ends a block out by a
# function made for its instruction, and the delay slot by the delay slot's own
# step; these are its other cases.
#
# For each case the program prints its name, T where the branch was taken (N
# where not; L where a jump left the wrong return address), and D where the
# delay slot was carried out (- where it was passed over, as a likely branch
# not taken passes over it). Then a loop of such branches, likely ones not
# taken among them, with an EI in each round so that an event test follows it,
# and what their delay slots added up to: so that the cycles counted for the
# slots passed over show where the event tests fall.
#
# The condition BC0 tests (CPCOND0) is DMAC_PCR's channels' interrupt bits all
# set or not watched (PCSX2's COP0.cpp): with no channel watched it holds,
# with every one watched it does not, for no program here has had all ten
# channels finish. BC2 tests whether VU1 runs (CP2COND), and here it never
# does.
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler and its interpreter make of it. It talks to nothing but
# the EE's serial port, so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        # ---- J, JAL, JR, JALR ----
        li    $s2, 0
        j     1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78                 # 'N'
1:      li    $a1, 84                 # 'T'
2:      la    $a0, n_j
        jal   report
        nop

        la    $s5, 3f                 # where the return address should point
        li    $s2, 0
        jal   1f
        addiu $s2, $s2, 1
3:      b     2f
        li    $a1, 78
1:      li    $a1, 84
        beq   $ra, $s5, 2f
        nop
        li    $a1, 76                 # 'L'
2:      la    $a0, n_jal
        jal   report
        nop

        la    $t9, 1f
        li    $s2, 0
        jr    $t9
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_jr
        jal   report
        nop

        la    $t9, 1f
        la    $s5, 3f
        li    $s2, 0
        jalr  $t9                     # the link in ra
        addiu $s2, $s2, 1
3:      b     2f
        li    $a1, 78
1:      li    $a1, 84
        beq   $ra, $s5, 2f
        nop
        li    $a1, 76
2:      la    $a0, n_jalr_ra
        jal   report
        nop

        la    $t9, 1f
        la    $s5, 3f
        li    $t8, 0
        li    $s2, 0
        jalr  $t8, $t9                # the link in t8
        addiu $s2, $s2, 1
3:      b     2f
        li    $a1, 78
1:      li    $a1, 84
        beq   $t8, $s5, 2f
        nop
        li    $a1, 76
2:      la    $a0, n_jalr_t8
        jal   report
        nop

        la    $t9, 1f
        li    $s2, 0
        jalr  $zero, $t9              # no link
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_jalr_zero
        jal   report
        nop

        la    $t9, 1f
        la    $s5, 3f
        li    $s2, 0
        jalr  $t9, $t9                # the target read before the link is written over it
        addiu $s2, $s2, 1
3:      b     2f
        li    $a1, 78
1:      li    $a1, 84
        beq   $t9, $s5, 2f
        nop
        li    $a1, 76
2:      la    $a0, n_jalr_same
        jal   report
        nop

        # ---- branches that link, comparing ra: the link is written first ----
        li    $ra, -1
        li    $s2, 0
        bltzal $ra, 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bltzal_ra
        jal   report
        nop

        li    $ra, -1
        li    $s2, 0
        bltzall $ra, 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bltzall_ra
        jal   report
        nop

        li    $ra, -1
        li    $s2, 0
        bgezall $ra, 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bgezall_ra
        jal   report
        nop

        # ---- BC1: the C flag set by c.eq.s, 0 against 0, or cleared, 2 against 0 ----
        mtc1  $zero, $f0
        lui   $t0, 0x4000
        mtc1  $t0, $f1                # 2.0

        c.eq.s $f0, $f0
        li    $s2, 0
        bc1t  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1t_set
        jal   report
        nop

        c.eq.s $f1, $f0
        li    $s2, 0
        bc1t  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1t_clear
        jal   report
        nop

        c.eq.s $f1, $f0
        li    $s2, 0
        bc1f  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1f_clear
        jal   report
        nop

        c.eq.s $f0, $f0
        li    $s2, 0
        bc1f  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1f_set
        jal   report
        nop

        c.eq.s $f0, $f0
        li    $s2, 0
        bc1tl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1tl_set
        jal   report
        nop

        c.eq.s $f1, $f0
        li    $s2, 0
        bc1tl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1tl_clear
        jal   report
        nop

        c.eq.s $f1, $f0
        li    $s2, 0
        bc1fl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1fl_clear
        jal   report
        nop

        c.eq.s $f0, $f0
        li    $s2, 0
        bc1fl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc1fl_set
        jal   report
        nop

        # ---- BC0: CPCOND0, with no channel watched (holds) and every one (does not) ----
        li    $s6, 0x1000E020         # DMAC_PCR
        lw    $s7, 0($s6)             # as the kernel left it, put back after
        li    $t0, -1024
        and   $t0, $s7, $t0
        sw    $t0, 0($s6)             # no channel watched
        sync.l

        li    $s2, 0
        bc0t  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc0t_holds
        jal   report
        nop

        li    $s2, 0
        bc0f  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc0f_holds
        jal   report
        nop

        li    $s2, 0
        bc0fl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc0fl_holds
        jal   report
        nop

        ori   $t0, $s7, 0x3FF
        sw    $t0, 0($s6)             # every channel watched
        sync.l

        li    $s2, 0
        bc0t  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc0t_not
        jal   report
        nop

        li    $s2, 0
        bc0tl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc0tl_not
        jal   report
        nop

        li    $s2, 0
        bc0f  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc0f_not
        jal   report
        nop

        sw    $s7, 0($s6)
        sync.l

        # ---- BC2: VU1 does not run ----
        li    $s2, 0
        bc2f  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc2f
        jal   report
        nop

        li    $s2, 0
        bc2t  1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc2t
        jal   report
        nop

        li    $s2, 0
        bc2fl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc2fl
        jal   report
        nop

        li    $s2, 0
        bc2tl 1f
        addiu $s2, $s2, 1
        b     2f
        li    $a1, 78
1:      li    $a1, 84
2:      la    $a0, n_bc2tl
        jal   report
        nop

        # ---- a loop of them, an event test in each of its 4096 rounds ----
        # Even rounds: beql taken (1). Rounds with bit 1 set: bnel taken (16).
        # C set on even rounds: bc1tl taken there (256), bc1fl on odd ones
        # (4096). bltzall never: its slot (1000) never added. In all 0x00888800.
        li    $s4, 4096
        li    $s3, 0
loop:   andi  $t0, $s4, 1
        beql  $t0, $zero, 1f
        addiu $s3, $s3, 1
1:      andi  $t1, $s4, 2
        bnel  $t1, $zero, 2f
        addiu $s3, $s3, 16
2:      sll   $t2, $t0, 30
        mtc1  $t2, $f2                # 0, or 2.0 on odd rounds
        c.eq.s $f2, $f0
        bc1tl 3f
        addiu $s3, $s3, 256
3:      bc1fl 4f
        addiu $s3, $s3, 4096
4:      bltzall $s4, 5f
        addiu $s3, $s3, 1000
5:      ei
        addiu $s4, $s4, -1
        bnez  $s4, loop
        nop

        la    $a0, msg_sum
        jal   puts
        nop
        jal   puthex
        move  $a0, $s3

        la    $a0, msg_end
        jal   puts
        nop
1:      b     1b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# report(a0: the case's name, a1: 'T', 'N' or 'L'; s2: whether the delay slot ran)
        .ent report
report: lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180        # SIO_TXFIFO
1:      lbu   $t0, 0($a0)
        beqz  $t0, 2f
        addiu $a0, $a0, 1
        b     1b
        sb    $t0, 0($t1)
2:      addiu $t0, $zero, 32          # ' '
        sb    $t0, 0($t1)
        sb    $a1, 0($t1)
        sb    $t0, 0($t1)             # ' ' again
        beqz  $s2, 3f
        addiu $t0, $zero, 45          # '-'
        addiu $t0, $zero, 68          # 'D'
3:      sb    $t0, 0($t1)
        addiu $t0, $zero, 10
        jr    $ra
        sb    $t0, 0($t1)
        .end report

# puthex(a0): eight hexadecimal digits and a new line.
        .ent puthex
puthex: lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180
        addiu $t2, $zero, 28
1:      srlv  $t0, $a0, $t2
        andi  $t0, $t0, 15
        sltiu $t3, $t0, 10
        bnez  $t3, 2f
        addiu $t0, $t0, 48            # '0'
        addiu $t0, $t0, 39            # 'a' - '0' - 10
2:      sb    $t0, 0($t1)
        bnez  $t2, 1b
        addiu $t2, $t2, -4
        addiu $t0, $zero, 10
        jr    $ra
        sb    $t0, 0($t1)
        .end puthex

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
msg_begin:     .asciz "-- TEST BEGIN\n"
msg_sum:       .asciz "the loop's delay slots added "
msg_end:       .asciz "-- TEST END\n"
n_j:           .asciz "j"
n_jal:         .asciz "jal"
n_jr:          .asciz "jr"
n_jalr_ra:     .asciz "jalr, link in ra"
n_jalr_t8:     .asciz "jalr, link in t8"
n_jalr_zero:   .asciz "jalr, no link"
n_jalr_same:   .asciz "jalr, link in its own target register"
n_bltzal_ra:   .asciz "bltzal ra, ra negative before"
n_bltzall_ra:  .asciz "bltzall ra, ra negative before"
n_bgezall_ra:  .asciz "bgezall ra, ra negative before"
n_bc1t_set:    .asciz "bc1t, C set"
n_bc1t_clear:  .asciz "bc1t, C clear"
n_bc1f_clear:  .asciz "bc1f, C clear"
n_bc1f_set:    .asciz "bc1f, C set"
n_bc1tl_set:   .asciz "bc1tl, C set"
n_bc1tl_clear: .asciz "bc1tl, C clear"
n_bc1fl_clear: .asciz "bc1fl, C clear"
n_bc1fl_set:   .asciz "bc1fl, C set"
n_bc0t_holds:  .asciz "bc0t, CPCOND0 holds"
n_bc0f_holds:  .asciz "bc0f, CPCOND0 holds"
n_bc0fl_holds: .asciz "bc0fl, CPCOND0 holds"
n_bc0t_not:    .asciz "bc0t, CPCOND0 does not hold"
n_bc0tl_not:   .asciz "bc0tl, CPCOND0 does not hold"
n_bc0f_not:    .asciz "bc0f, CPCOND0 does not hold"
n_bc2f:        .asciz "bc2f, VU1 not running"
n_bc2t:        .asciz "bc2t, VU1 not running"
n_bc2fl:       .asciz "bc2fl, VU1 not running"
n_bc2tl:       .asciz "bc2tl, VU1 not running"

        .bss
        .align 4
stack:  .space 4096
stack_top:
