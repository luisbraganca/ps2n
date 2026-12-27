# SPDX-License-Identifier: GPL-3.0-or-later
#
# Waits found by looking ahead at an event test, and loops that are none.
#
# A handler of the vertical blank's start clears a word. The program sets the
# word and waits for it to be cleared, in one loop after another, each of a
# shape PCSX2's recompiler lets no time pass in and PS2Native's compiled code
# does not know for a wait (tests/programs/fixedloop.s and waitloop.s have
# those it does): a function called every time round, a callback with a stack
# frame, a register carried from one time round to the next, a loop inside the
# loop. In the first thirteen a time round leaves every register and all of
# memory as it found them, and reads nothing but memory and registers of the
# machine that only an event changes: at an event test the runtime carries one
# out ahead and lets all those short of the next event pass at once (PassWait
# in runtime/ee_provider.cpp, docs/adr/0106).
# A wait it has found so it knows again at its place without another look, by the
# few things the time round goes by. The next are for that. Thirteen are a count, a
# wait and a count again, by one of those things alone: a register, by each way an
# instruction names one, HI, LO and their second pair, a halfword of memory, the
# memory an address is mapped to, a register of the machine, the FPU's condition.
# (The count comes first so that no block is formed when it comes again: that alone
# would have the wait looked at. The wait goes on for four blanks: at a place where
# looks found none, as at the count's, the next look is long in coming, and only a
# wait that is known there can be taken for one wrongly.) Three are begun with
# another register than a time round leaves, one it only writes. Three go by more than
# is kept, and have to be looked at again. And in two the handler of the blank changes
# one of those things while the program waits: what the loop stores, and its code.
# The others look much alike and are none: they count in memory, in LO or in
# HI1, read a clock or ask it whether it is time, store beside the program's own
# code, have that code changed under them, take longer than is looked ahead,
# make a system call, switch the interrupts off and on. Each of those is run
# whole.
#
# The same-as-stock tests hold all of them to PCSX2's recompiler at every sync
# point, at six EE cycle rates and with its game fixes (with one of them, for
# the GIF's status, two are no waits: a read there changes what the next one
# gives), and the lockstep test to the interpreter. That time passes at once
# in each of the waits, and in none of the others, is what
# programs/look-ahead checks, by the place: every loop begins at a multiple of
# 256 bytes, the waits from 00101000 on, those that are none from 00104000 on.
# (All of these run with ps2n-host -look-ahead places, which never rests, and
# looks at each wait it knows again all the same: one that is none ends the run.)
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

        # What two of the waits wait for: 64 KB of nops for VIF1, sent by the
        # DMA controller, and a micro program for VU0.
        la    $t0, nops
        ori   $t1, $zero, 0x1000
1:      sq    $zero, 0($t0)
        addiu $t1, $t1, -1
        bnez  $t1, 1b
        addiu $t0, $t0, 16
        lui   $t0, 0x1000
        ori   $t0, $t0, 0xe000        # D_CTRL
        lw    $t1, 0($t0)
        ori   $t1, $t1, 1
        sw    $t1, 0($t0)
        la    $t0, micro
        la    $t1, micro_end
        lui   $t2, 0x1100
1:      ld    $t3, 0($t0)
        addiu $t0, $t0, 8
        sd    $t3, 0($t2)
        bne   $t0, $t1, 1b
        addiu $t2, $t2, 8

        # Every wait three times, from just after a blank to the next, where each
        # of them ends: the first time it may still store something new. The one in
        # the middle as often as the table says.
        la    $s1, word
        la    $s2, table
        la    $s3, waits
        jal   blank
        addiu $s6, $zero, 1
1:      lw    $s4, 0($s3)
        beqz  $s4, 2f
        nop
        jal   afresh
        addiu $a1, $zero, 1
        jalr  $s4
        nop
        lw    $s0, 8($s3)
3:      jal   afresh
        move  $a1, $zero              # the one in the middle
        jalr  $s4
        nop
        addiu $s0, $s0, -1
        bgtz  $s0, 3b
        nop
        jal   afresh
        addiu $a1, $zero, 1
        jalr  $s4
        nop
        jal   puts
        lw    $a0, 4($s3)
        lw    $t0, 0($s1)             # 0: the handler ended the wait
        jal   putdec
        move  $a0, $t0
        la    $a0, msg_newline
        jal   puts
        nop
        b     1b
        addiu $s3, $s3, 12

        # A count in memory, taken up to a hundred thousand: the cycles each
        # time round took. Four instructions and a load that is used at once
        # take between four and nine, whatever makes them.
2:      sw    $zero, 24($s1)
        lui   $s6, 0x1
        ori   $s6, $s6, 0x86a0
        mfc0  $s4, $9
        jal   none_count
        nop
        mfc0  $s5, $9
        subu  $t0, $s5, $s4
        divu  $t0, $s6
        mflo  $t0
        sltiu $t1, $t0, 10
        sltiu $t2, $t0, 4
        subu  $s4, $t1, $t2
        la    $a0, msg_count
        jal   puts
        nop
        jal   putdec
        move  $a0, $s4
        la    $a0, msg_newline
        jal   puts
        nop

        la    $a0, msg_end
        jal   puts
        nop
3:      b     3b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# blank(): returns just after a blank, with the word set for the next.
        .ent blank
blank:  addiu $t0, $zero, 1
        sw    $t0, 0($s1)
1:      lw    $t0, 0($s1)
        bnez  $t0, 1b
        nop
        addiu $t0, $zero, 1
        jr    $ra
        sw    $t0, 0($s1)
        .end blank

# afresh(): sets the word, just after a blank, for the next; and zeros what some of
# the loops go by.
        .ent afresh
afresh: sw    $s6, 0($s1)
        move  $a2, $zero
        move  $a3, $zero
        move  $t4, $zero
        move  $t5, $zero
        move  $t6, $zero
        mthi  $zero
        mtlo  $zero
        mthi1 $zero
        jr    $ra
        mtlo1 $zero
        .end afresh

# count(): one more in memory, and every register but $ra as it was: $t0 is zero
# in the loops that call it.
        .ent count
count:  lw    $t0, 28($s1)
        addiu $t0, $t0, 1
        sw    $t0, 28($s1)
        jr    $ra
        move  $t0, $zero
        .end count

# transfer(): 64 KB for VIF1 on their way, for long enough that nothing is due soon.
        .ent transfer
transfer:
        lui   $t1, 0x1000
        ori   $t1, $t1, 0x9000        # D1_CHCR
        la    $t2, nops
        sw    $t2, 0x10($t1)          # D1_MADR
        ori   $t3, $zero, 0x1000
        sw    $t3, 0x20($t1)          # D1_QWC
        addiu $t3, $zero, 0x101
        sw    $t3, 0($t1)             # from memory, all at once, begin
        sync.l
        addiu $t3, $zero, 200
1:      addiu $t3, $t3, -1
        bnez  $t3, 1b
        nop
        jr    $ra
        nop
        .end transfer

# The handler of the vertical blank's start: clears the word. Where a loop has
# something to be changed, its code or a word, it changes that, and clears the word
# at the next.
        .ent vblank
vblank: la    $t0, word
        la    $t1, to_change
        lw    $t2, 0($t1)
        beqz  $t2, 1f
        nop
        lw    $t3, 4($t1)
        sw    $t3, 0($t2)
        b     2f
        sw    $zero, 0($t1)
1:      sw    $zero, 0($t0)
2:      sync.l
        ei
        jr    $ra
        move  $v0, $zero
        .end vblank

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

# ---- the waits, from 00101000 ----
        .align 12

# A function called every time round returns the word.
        .ent wait_call
wait_call:
        move  $s7, $ra
1:      jal   get
        nop
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end wait_call
        .ent get
get:    jr    $ra
        lw    $v0, 0($s1)
        .end get

# A callback called through its pointer where there is one, with a frame on the
# stack and a function of its own; it stores what is there. Another is not set.
        .align 8
        .ent wait_callback
wait_callback:
        move  $s7, $ra
1:      lw    $v0, 0($s1)
        beqz  $v0, 4f
        nop
        lw    $v0, 4($s1)
        beqz  $v0, 2f
        nop
        jalr  $v0
        nop
2:      lw    $v0, 8($s1)
        beqz  $v0, 1b
        nop
        jalr  $v0
        nop
        b     1b
        nop
4:      jr    $s7
        nop
        .end wait_callback
        .ent callback
callback:
        addiu $sp, $sp, -32
        sd    $ra, 0($sp)
        sq    $s4, 16($sp)
        jal   leaf
        lw    $s4, 12($s1)
        sw    $s4, 16($s1)
        ld    $ra, 0($sp)
        lq    $s4, 16($sp)
        jr    $ra
        addiu $sp, $sp, 32
        .end callback
        .ent leaf
leaf:   jr    $ra
        addiu $s4, $s4, 7
        .end leaf

# The word loaded in the delay slot of the branch back, a likely one, for the
# next time round.
        .align 8
        .ent wait_carried
wait_carried:
        lw    $v0, 0($s1)
1:      beqz  $v0, 2f
        nop
        nop
        nop
        bnezl $v0, 1b
        lw    $v0, 0($s1)
2:      jr    $ra
        nop
        .end wait_carried

# A loop inside the loop: the sum of a table, stored every time.
        .align 8
        .ent wait_inner
wait_inner:
1:      move  $t0, $s2
        addiu $t1, $zero, 4
        move  $t2, $zero
2:      lw    $t3, 0($t0)
        addiu $t1, $t1, -1
        addu  $t2, $t2, $t3
        bnez  $t1, 2b
        addiu $t0, $t0, 4
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        sw    $t2, 20($s1)
        jr    $ra
        nop
        .end wait_inner

# HI, LO and their second pair, shifts, conditional moves, comparisons.
        .align 8
        .ent wait_arithmetic
wait_arithmetic:
        addiu $t4, $zero, 77
1:      lw    $t0, 0($s2)
        lw    $t1, 4($s2)
        mult  $t2, $t0, $t1
        multu1 $t3, $t0, $t1
        div   $t2, $t4
        mfhi  $t5
        mfhi1 $t6
        dsll32 $t7, $t0, 3
        dsra32 $t7, $t7, 1
        sltu  $t8, $t7, $t0
        movn  $t9, $t1, $t8
        movz  $t9, $t0, $t8
        xori  $t8, $t9, 0x5a5a
        nor   $t8, $t8, $t7
        lw    $v0, 0($s1)
        bgtz  $v0, 1b
        nop
        jr    $ra
        nop
        .end wait_arithmetic

# Loads and stores of every width, of what is there.
        .align 8
        .ent wait_widths
wait_widths:
1:      lb    $t0, 32($s1)
        lbu   $t1, 33($s1)
        lh    $t2, 34($s1)
        lhu   $t3, 36($s1)
        lwu   $t4, 40($s1)
        ld    $t5, 48($s1)
        lq    $t6, 64($s1)
        sb    $t0, 32($s1)
        sb    $t1, 33($s1)
        sh    $t2, 34($s1)
        sh    $t3, 36($s1)
        sw    $t4, 40($s1)
        sd    $t5, 48($s1)
        sq    $t6, 64($s1)
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end wait_widths

# The word read past the cache, and a copy of it kept in the scratchpad: new
# once, then what is there.
        .align 8
        .ent wait_mirror
wait_mirror:
        move  $s7, $ra
        lui   $t0, 0x2000
        or    $t0, $s1, $t0
        lui   $t1, 0x7000
1:      lw    $v0, 0($t0)
        jal   nothing
        sw    $v0, 0x100($t1)
        lw    $v0, 0x100($t1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end wait_mirror
        .ent nothing
nothing:
        jr    $ra
        nop
        .end nothing

# The GS's status register read in a function: its reads change nothing.
        .align 8
        .ent wait_gs
wait_gs:
        move  $s7, $ra
1:      jal   gsrev
        nop
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end wait_gs
        .ent gsrev
gsrev:  lui   $t0, 0x1200
        ld    $t1, 0x1000($t0)
        jr    $ra
        dsrl  $t1, $t1, 24            # its revision and number
        .end gsrev

# A register that is one thing and the other in turn: every second time round
# is the same.
        .align 8
        .ent wait_turns
wait_turns:
        move  $t1, $zero
1:      xori  $t1, $t1, 1
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end wait_turns

# The registers a program waits at for a transfer to end: a DMA channel's, the
# GIF's status, VIF1's, a word of the SIF's. Nothing is on its way here.
        .align 8
        .ent wait_transfer
wait_transfer:
        lui   $t0, 0x1000
        ori   $t1, $t0, 0xa000        # D2_CHCR
        ori   $t2, $t0, 0xf230        # SBUS_SMFLG
1:      lw    $t3, 0($t1)
        andi  $t3, $t3, 0x100
        bnez  $t3, 1b
        lw    $t4, 0x3020($t0)        # GIF_STAT
        lw    $t5, 0x3c00($t0)        # VIF1_STAT
        lw    $t6, 0($t2)
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end wait_transfer

# One transfer to VIF1 after the other, each waited for by the channel's
# registers and the VIF's and the GIF's status, read in a function and by
# other widths. A hundred at most, then the word alone: with PCSX2's game fix
# for instant DMA each is over at once, and a frame of them is gigabytes.
        .align 8
        .ent wait_dma
wait_dma:
        move  $s7, $ra
        lui   $t0, 0x1000
        ori   $t1, $t0, 0x9000        # D1_CHCR
        la    $t2, nops
        addiu $s5, $zero, 100
1:      sw    $t2, 0x10($t1)          # D1_MADR
        ori   $t3, $zero, 0x1000
        sw    $t3, 0x20($t1)          # D1_QWC
        addiu $t3, $zero, 0x101
        sw    $t3, 0($t1)             # from memory, all at once, begin
        sync.l
2:      jal   transferring
        nop
        bnez  $v0, 2b
        nop
        addiu $s5, $s5, -1
        bgtz  $s5, 1b
        nop
3:      lw    $v0, 0($s1)
        bnez  $v0, 3b
        nop
        jr    $s7
        nop
        .end wait_dma
        .ent transferring
transferring:
        ld    $t4, 0($t1)
        lhu   $t5, 0x3c00($t0)        # VIF1_STAT
        lbu   $t6, 0x3021($t0)        # GIF_STAT, its second byte
        lh    $t7, 0x20($t1)
        jr    $ra
        andi  $v0, $t4, 0x100
        .end transferring

# Transfers to the scratchpad, waited for by the condition of COP0's branches,
# which holds once every channel named in D_PCR is done. How many are left is in
# memory: an event test finds the program at one of them with the registers it had
# at the last.
        .align 8
        .ent wait_condition
wait_condition:
        move  $s7, $ra
        lui   $t0, 0x1000
        ori   $t1, $t0, 0xd400        # D9_CHCR
        ori   $t8, $t0, 0xe010        # D_STAT, and D_PCR after it
        la    $t2, nops
        addiu $t4, $zero, 100         # as many at most, as above
        sw    $t4, 24($s1)
        lw    $t9, 0x10($t8)          # as the kernel left it, put back after
        addiu $t3, $zero, 0x200
        sw    $t3, 0x10($t8)          # channel 9
1:      sw    $t3, 0($t8)             # not done
        sw    $t2, 0x10($t1)          # D9_MADR
        sw    $zero, 0x80($t1)        # D9_SADR
        addiu $t4, $zero, 0x400
        sw    $t4, 0x20($t1)          # D9_QWC
        addiu $t4, $zero, 0x100
        sw    $t4, 0($t1)
        sync.l
2:      jal   nothing
        nop
        bc0f  2b
        nop
        lw    $t4, 24($s1)
        addiu $t4, $t4, -1
        bgtz  $t4, 1b
        sw    $t4, 24($s1)
3:      lw    $v0, 0($s1)
        bnez  $v0, 3b
        nop
        sw    $t9, 0x10($t8)
        jr    $s7
        nop
        .end wait_condition

# A word in VU0's data memory, which a micro program clears when it has counted
# to its end; and in the loop a likely branch that is not taken. Its delay slot,
# carried out on the way out alone, has an instruction no wait may hold: a look that
# goes out by it says nothing of the loop.
        .align 8
        .ent wait_vu0
wait_vu0:
        move  $s7, $ra
        lui   $t0, 0x1100
        ori   $t0, $t0, 0x4000        # VU0's data memory
1:      addiu $t1, $zero, 1
        sw    $t1, 0($t0)
        ctc2  $zero, $vi27            # CMSAR0
        vcallmsr $vi27
2:      jal   vu0word
        nop
        beqzl $v0, 3f
        mtc1  $zero, $f0
        b     2b
        nop
3:      lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end wait_vu0
        .ent vu0word
vu0word:
        jr    $ra
        lw    $v0, 0($t0)
        .end vu0word

# ---- a count, a wait and a count again, by one thing they go by ----

# A register: the first an instruction names, the second, one it adds a constant
# to, the second that a branch compares, and one it compares with zero.
        .align 8
        .ent turns_first
turns_first:
        b     turns_register
        move  $a2, $a1
        .end turns_first
        .ent turns_second
turns_second:
        b     turns_register
        move  $a3, $a1
        .end turns_second
        .ent turns_added
turns_added:
        b     turns_register
        move  $t4, $a1
        .end turns_added
        .ent turns_compared
turns_compared:
        b     turns_register
        move  $t5, $a1
        .end turns_compared
        .ent turns_sign
turns_sign:
        b     turns_register
        subu  $t6, $zero, $a1
        .end turns_sign
        .ent turns_register
turns_register:
        move  $s7, $ra
        move  $t0, $zero
1:      or    $t8, $a2, $zero
        or    $t9, $zero, $a3
        or    $t8, $t8, $t9
        addiu $t9, $t4, 0
        or    $t8, $t8, $t9
        move  $t9, $zero
        bne   $zero, $t5, 2f
        nop
        bltz  $t6, 2f
        nop
        beqz  $t8, 3f
        nop
2:      jal   count
        nop
3:      move  $t8, $zero
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end turns_register

# LO, HI, and the second pair.
        .align 8
        .ent turns_lo
turns_lo:
        b     turns_hilo
        mtlo  $a1
        .end turns_lo
        .ent turns_hi
turns_hi:
        b     turns_hilo
        mthi  $a1
        .end turns_hi
        .ent turns_lo1
turns_lo1:
        b     turns_hilo
        mtlo1 $a1
        .end turns_lo1
        .ent turns_hi1
turns_hi1:
        b     turns_hilo
        mthi1 $a1
        .end turns_hi1
        .ent turns_hilo
turns_hilo:
        move  $s7, $ra
        move  $t0, $zero
1:      mflo  $t8
        mfhi  $t9
        or    $t8, $t8, $t9
        mflo1 $t9
        or    $t8, $t8, $t9
        mfhi1 $t9
        or    $t8, $t8, $t9
        beqz  $t8, 2f
        move  $t9, $zero
        jal   count
        nop
2:      move  $t8, $zero
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end turns_hilo

# The last halfword of eight bytes of memory.
        .align 8
        .ent turns_half
turns_half:
        move  $s7, $ra
        move  $t0, $zero
        sh    $a1, 110($s1)
1:      lhu   $t8, 110($s1)
        beqz  $t8, 2f
        nop
        jal   count
        nop
2:      move  $t8, $zero
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end turns_half

# A register of a DMA channel nothing is sent through.
        .align 8
        .ent turns_device
turns_device:
        move  $s7, $ra
        move  $t0, $zero
        lui   $t7, 0x1000
        ori   $t7, $t7, 0xd000        # D8_CHCR
        sll   $t8, $a1, 4
        sw    $t8, 0x80($t7)          # D8_SADR
1:      lw    $t8, 0x80($t7)
        beqz  $t8, 2f
        nop
        jal   count
        nop
2:      move  $t8, $zero
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end turns_device

# The FPU's condition.
        .align 8
        .ent turns_fpu
turns_fpu:
        move  $s7, $ra
        move  $t0, $zero
        sll   $t8, $a1, 30            # 0 or 2.0
        mtc1  $t8, $f0
        mtc1  $zero, $f1
        c.eq.s $f0, $f1
        nop
1:      bc1t  2f
        nop
        jal   count
        nop
2:      lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end turns_fpu

# The memory an address is mapped to: a page of zeros, then this program's words.
        .align 8
        .ent turns_mapped
turns_mapped:
        move  $s7, $ra
        move  $t0, $zero
        la    $t1, nops
        la    $t2, word
        movn  $t1, $t2, $a1
        srl   $t1, $t1, 6
        ori   $t1, $t1, 0x1f          # the page, cached, to be written to, valid, for every program
        lui   $t3, 0x4000
        addiu $t4, $zero, 47
        mtc0  $t4, $0                 # Index: the TLB's last entry
        mtc0  $zero, $5               # PageMask: 4 KB
        mtc0  $t3, $10                # EntryHi
        mtc0  $t1, $2                 # EntryLo0
        addiu $t1, $zero, 1
        mtc0  $t1, $3                 # EntryLo1: none
        sync.p
        tlbwi
        sync.p
1:      lw    $t8, 12($t3)
        beqz  $t8, 2f
        nop
        jal   count
        nop
2:      move  $t8, $zero
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end turns_mapped

# ---- waits, begun at times with another register than they leave ----

# A register an instruction only writes; and the one a call and a branch that is a
# call leave the return address in, where nothing returns by it. A hundred transfers,
# with an event test before the first time round of each: EI makes one. The other
# registers are there as a time round leaves them. (How many transfers are left is in
# memory, as in the wait for COP0's condition.)
        .align 8
        .ent turns_written
turns_written:
        move  $s7, $ra
        addiu $t0, $zero, 100         # as many at most, as above
        sw    $t0, 24($s1)
        move  $t0, $zero
1:      jal   transfer
        nop
        addiu $t3, $zero, 0x100
        la    $ra, 3f
        move  $t8, $a1
        ei
2:      jal   3f
        slt   $t8, $t2, $zero         # zero, whatever it was
3:      lw    $t3, 0($t1)
        andi  $t3, $t3, 0x100
        bnez  $t3, 2b
        nop
        lw    $t0, 24($s1)
        addiu $t0, $t0, -1
        sw    $t0, 24($s1)
        bgtz  $t0, 1b
        move  $t0, $zero
4:      lw    $v0, 0($s1)
        bnez  $v0, 4b
        nop
        jr    $s7
        nop
        .end turns_written
        .align 8
        .ent turns_linked
turns_linked:
        move  $s7, $ra
        addiu $t0, $zero, 100
        sw    $t0, 24($s1)
        move  $t0, $zero
1:      jal   transfer
        nop
        addiu $t3, $zero, 0x100
        la    $ra, 3f
        movn  $ra, $zero, $a1
        ei
2:      jal   3f
        nop
3:      lw    $t3, 0($t1)
        andi  $t3, $t3, 0x100
        bnez  $t3, 2b
        nop
        lw    $t0, 24($s1)
        addiu $t0, $t0, -1
        sw    $t0, 24($s1)
        bgtz  $t0, 1b
        move  $t0, $zero
4:      lw    $v0, 0($s1)
        bnez  $v0, 4b
        nop
        jr    $s7
        nop
        .end turns_linked
        .align 8
        .ent turns_branched
turns_branched:
        move  $s7, $ra
        addiu $t0, $zero, 100
        sw    $t0, 24($s1)
        move  $t0, $zero
1:      jal   transfer
        nop
        addiu $t3, $zero, 0x100
        la    $ra, 3f
        movn  $ra, $zero, $a1
        ei
2:      bgezal $zero, 3f
        nop
3:      lw    $t3, 0($t1)
        andi  $t3, $t3, 0x100
        bnez  $t3, 2b
        nop
        lw    $t0, 24($s1)
        addiu $t0, $t0, -1
        sw    $t0, 24($s1)
        bgtz  $t0, 1b
        move  $t0, $zero
4:      lw    $v0, 0($s1)
        bnez  $v0, 4b
        nop
        jr    $s7
        nop
        .end turns_branched

# ---- waits, by more than is kept of one to know it again ----

# Fifty times eight bytes, and the word after them: lq $t2, 0($t3), then 16($t3)
# and so on to 384($t3).
        .align 8
        .ent wait_wide
wait_wide:
        move  $s7, $ra
        la    $t3, nops
1:
        .word 0x796a0000, 0x796a0010, 0x796a0020, 0x796a0030, 0x796a0040, 0x796a0050, 0x796a0060, 0x796a0070
        .word 0x796a0080, 0x796a0090, 0x796a00a0, 0x796a00b0, 0x796a00c0, 0x796a00d0, 0x796a00e0, 0x796a00f0
        .word 0x796a0100, 0x796a0110, 0x796a0120, 0x796a0130, 0x796a0140, 0x796a0150, 0x796a0160, 0x796a0170
        .word 0x796a0180
        jal   nothing
        nop
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end wait_wide

# Seven registers of the machine, and the last of them has it a wait or a count.
        .align 8
        .ent turns_seventh
turns_seventh:
        move  $s7, $ra
        lui   $t7, 0x1000
        ori   $t7, $t7, 0xd000        # D8_CHCR
        sll   $t8, $a1, 4
        sw    $t8, 0x80($t7)          # D8_SADR
1:      lw    $t0, 0($t7)
        lw    $t0, 0x10($t7)          # D8_MADR
        lw    $t0, 0x20($t7)          # D8_QWC
        lw    $t0, 0x400($t7)         # D9_CHCR
        lw    $t0, 0x410($t7)         # D9_MADR
        lw    $t0, 0x420($t7)         # D9_QWC
        lw    $t8, 0x80($t7)
        move  $t0, $zero
        beqz  $t8, 2f
        nop
        jal   count
        nop
2:      move  $t8, $zero
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end turns_seventh

# A hundred and thirty loads, and the word after them: lw $t2, 0($s2).
        .align 8
        .ent wait_many
wait_many:
        move  $s7, $ra
1:
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000, 0x8e4a0000
        .word 0x8e4a0000, 0x8e4a0000
        jal   nothing
        nop
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end wait_many

# ---- waits in which the handler changes something at the first blank ----

# What the loop stores: once it stores what is not there, and then goes on as it was.
        .align 8
        .ent wait_restored
wait_restored:
        move  $s7, $ra
        la    $t0, to_change
        addiu $t1, $s1, 112
        sw    $t1, 0($t0)
        addiu $t1, $zero, 1234
1:      jal   nothing
        sw    $t1, 112($s1)
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end wait_restored

# The loop's own code, the second time: a count from then on. Its page is protected
# until that store.
        .align 12
        .ent wait_rewritten
wait_rewritten:
        move  $s7, $ra
        la    $t0, to_change
        la    $t1, rewritten
        movn  $t1, $zero, $a1
        sw    $t1, 0($t0)
        move  $t3, $zero
rewritten:
        addiu $t3, $t3, 0
        jal   nothing
        nop
        lw    $v0, 0($s1)
        bnez  $v0, rewritten
        nop
        jr    $s7
        nop
        .end wait_rewritten

# ---- and loops that are no waits, from 00104000 ----
        .align 12

# A count kept in memory.
        .ent none_counted
none_counted:
1:      lw    $t0, 28($s1)
        addiu $t0, $t0, 1
        sw    $t0, 28($s1)
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end none_counted

# A count in LO: every general register is as it was.
        .align 8
        .ent none_lo
none_lo:
        mtlo  $zero
1:      mflo  $t0
        addiu $t0, $t0, 1
        mtlo  $t0
        move  $t0, $zero
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end none_lo

# The wait above that carries the word over the branch back, with a count in memory
# added. It goes by all that one does, at a place 12 KB from it: the runtime keeps the
# waits it knows in a table, and there the two have one number. It is run before that
# one and after it.
        .align 8
        .ent none_carried
none_carried:
        lw    $v0, 0($s1)
1:      beqz  $v0, 2f
        nop
        lw    $t0, 24($s1)
        addiu $t0, $t0, 1
        sw    $t0, 24($s1)
        bnezl $v0, 1b
        lw    $v0, 0($s1)
2:      jr    $ra
        nop
        .end none_carried

# A count in the second pair's HI, in a function.
        .align 8
        .ent none_hi1
none_hi1:
        move  $s7, $ra
        mthi1 $zero
1:      jal   onemore
        nop
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $s7
        nop
        .end none_hi1
        .ent onemore
onemore:
        mfhi1 $t0
        addiu $t0, $t0, 1
        mthi1 $t0
        jr    $ra
        move  $t0, $zero
        .end onemore

# The count in memory up to where it is told to end.
        .align 8
        .ent none_count
none_count:
1:      lw    $t0, 24($s1)
        addiu $t0, $t0, 1
        bne   $t0, $s6, 1b
        sw    $t0, 24($s1)
        jr    $ra
        nop
        .end none_count

# The processor's clock.
        .align 8
        .ent none_clock
none_clock:
1:      mfc0  $t0, $9
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end none_clock

# A timer, which the program starts.
        .align 8
        .ent none_timer
none_timer:
        lui   $t2, 0x1000
        addiu $t0, $zero, 0x82        # counts the bus clock over 256
        sw    $t0, 0x0810($t2)        # T1_MODE
1:      lw    $t0, 0x0800($t2)        # T1_COUNT
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        sw    $zero, 0x0810($t2)
        jr    $ra
        nop
        .end none_timer

# The same timer, asked in a function whether it has counted so far: until it
# has, every register is as it was at each time round, and yet the clock is what
# the loop waits for. Then the word alone.
        .align 8
        .ent none_elapsed
none_elapsed:
        move  $s7, $ra
        lui   $t2, 0x1000
        addiu $t0, $zero, 0x82
        sw    $zero, 0x0800($t2)      # T1_COUNT
        sw    $t0, 0x0810($t2)        # T1_MODE
1:      jal   early
        nop
        bnez  $v0, 1b
        nop
        sw    $zero, 0x0810($t2)
2:      lw    $v0, 0($s1)
        bnez  $v0, 2b
        nop
        jr    $s7
        nop
        .end none_elapsed
        .ent early
early:
        lw    $v0, 0x0800($t2)
        jr    $ra
        sltiu $v0, $v0, 500
        .end early

# Sixteen bytes of a DMA channel's registers. It is a wait, and none is let pass:
# of the words the EE and the IOP leave each other PCSX2's function returns what
# its stack held, so no load of sixteen bytes of a register is taken for one that
# changes nothing.
        .align 8
        .ent none_quad
none_quad:
        lui   $t2, 0x1000
        ori   $t2, $t2, 0xa000        # D2_CHCR
        la    $t3, nops               # zeros
1:      lq    $t0, 0($t2)
        lq    $t0, 0($t3)
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end none_quad

# Longer than is looked ahead.
        .align 8
        .ent none_long
none_long:
1:      addiu $t0, $zero, 300
2:      addiu $t0, $t0, -1
        lw    $t1, 0($s2)
        bnez  $t0, 2b
        nop
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end none_long

# A system call every time round: GetThreadId().
        .align 8
        .ent none_syscall
none_syscall:
1:      addiu $v1, $zero, 0x2f
        syscall
        nop
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end none_syscall

# The interrupts switched off and on again.
        .align 8
        .ent none_interrupts
none_interrupts:
1:      di
        sync.p
        lw    $v0, 0($s1)
        ei
        bnez  $v0, 1b
        nop
        jr    $ra
        nop
        .end none_interrupts

# A transfer waited for in a straight loop with a count, which compiled code
# knows for a wait itself (tests/programs/waitloop.s); the count makes each time
# round another, so an event test lets none pass.
        .align 8
        .ent none_timeout
none_timeout:
        lui   $t0, 0x1000
        ori   $t1, $t0, 0x9000        # D1_CHCR
        la    $t2, nops
        addiu $s5, $zero, 100         # as many at most, as above
1:      sw    $t2, 0x10($t1)          # D1_MADR
        ori   $t3, $zero, 0x1000
        sw    $t3, 0x20($t1)          # D1_QWC
        addiu $t3, $zero, 0x101
        sw    $t3, 0($t1)
        sync.l
        lui   $t5, 0x10
2:      beqz  $t5, 3f
        lw    $t4, 0($t1)
        andi  $t4, $t4, 0x100
        bnez  $t4, 2b
        addiu $t5, $t5, -1
3:      addiu $s5, $s5, -1
        bgtz  $s5, 1b
        nop
4:      lw    $v0, 0($s1)
        bnez  $v0, 4b
        nop
        jr    $ra
        nop
        .end none_timeout

# What is there stored in the page the loop itself is in: that page is protected
# for its code, and once it was written to, every block in it is compared with
# memory each time it runs.
        .align 12
        .ent none_beside
none_beside:
        la    $t0, beside
1:      lw    $t1, 0($t0)
        lw    $v0, 0($s1)
        bnez  $v0, 1b
        sw    $t1, 0($t0)
        jr    $ra
        nop
        .end none_beside
beside: .word 1234

# A loop that would be a wait, until the handler makes it a count by another
# instruction in it. Its page is written to before that, and code in it run, as
# often as it takes until PCSX2 no longer protects the page again: from then on
# a block of it is compared with memory each time it runs, and nothing else
# tells that the one on record is not what is there.
        .align 12
        .ent none_changed
none_changed:
        la    $t0, changed
        la    $t1, to_change
        lw    $t2, 8($t1)
        addiu $t4, $zero, 5
1:      sw    $t2, 0($t0)             # a wait, at first
        ori   $t5, $zero, 0x5000
2:      addiu $t5, $t5, -1
        sw    $t5, 24($s1)
        bnez  $t5, 2b
        nop
        addiu $t4, $t4, -1
        bnez  $t4, 1b
        nop
        sw    $t0, 0($t1)
        move  $t3, $zero
changed:
        addiu $t3, $t3, 0
        lw    $v0, 0($s1)
        bnez  $v0, changed
        nop
        jr    $ra
        nop
        .end none_changed

        .rodata
        .align 2
waits:       .word wait_call, msg_call, 1
             .word wait_callback, msg_callback, 1
             .word none_carried, msg_carried2, 1
             .word wait_carried, msg_carried, 1
             .word none_carried, msg_carried2, 1
             .word wait_inner, msg_inner, 1
             .word wait_arithmetic, msg_arithmetic, 1
             .word wait_widths, msg_widths, 1
             .word wait_mirror, msg_mirror, 1
             .word wait_gs, msg_gs, 1
             .word wait_turns, msg_turns, 1
             .word wait_transfer, msg_transfer, 1
             .word wait_dma, msg_dma, 1
             .word wait_condition, msg_condition, 1
             .word wait_vu0, msg_vu0, 1
             .word turns_first, msg_first, 4
             .word turns_second, msg_second, 4
             .word turns_added, msg_added, 4
             .word turns_compared, msg_compared, 4
             .word turns_sign, msg_sign, 4
             .word turns_lo, msg_by_lo, 4
             .word turns_hi, msg_by_hi, 4
             .word turns_lo1, msg_by_lo1, 4
             .word turns_hi1, msg_by_hi1, 4
             .word turns_half, msg_half, 4
             .word turns_device, msg_device, 4
             .word turns_fpu, msg_fpu, 4
             .word turns_mapped, msg_mapped, 4
             .word turns_written, msg_written, 4
             .word turns_linked, msg_linked, 4
             .word turns_branched, msg_branched, 4
             .word wait_wide, msg_wide, 4
             .word turns_seventh, msg_seventh, 4
             .word wait_many, msg_many, 4
             .word wait_restored, msg_restored, 1
             .word wait_rewritten, msg_rewritten, 1
             .word none_counted, msg_counted, 1
             .word none_lo, msg_lo, 1
             .word none_hi1, msg_hi1, 1
             .word none_clock, msg_clock, 1
             .word none_timer, msg_timer, 1
             .word none_elapsed, msg_elapsed, 1
             .word none_quad, msg_quad, 1
             .word none_long, msg_long, 1
             .word none_syscall, msg_syscall, 1
             .word none_interrupts, msg_interrupts, 1
             .word none_timeout, msg_timeout, 1
             .word none_beside, msg_beside, 1
             .word none_changed, msg_changed, 1
             .word 0
msg_begin:   .asciz "-- TEST BEGIN\n"
msg_call:       .asciz "a function that returns the word: "
msg_callback:   .asciz "a callback with a frame: "
msg_carried:    .asciz "the word carried over the branch back: "
msg_carried2:   .asciz "the word carried over, and a count in memory: "
msg_inner:      .asciz "a loop inside the loop: "
msg_arithmetic: .asciz "arithmetic: "
msg_widths:     .asciz "loads and stores of every width: "
msg_mirror:     .asciz "past the cache, and the scratchpad: "
msg_gs:         .asciz "the GS's status: "
msg_turns:      .asciz "one thing and the other in turn: "
msg_transfer:   .asciz "the registers of a transfer: "
msg_dma:        .asciz "a transfer on its way: "
msg_condition:  .asciz "the condition of COP0's branches: "
msg_vu0:        .asciz "a word VU0 writes: "
msg_first:      .asciz "by the first register: "
msg_second:     .asciz "by the second register: "
msg_added:      .asciz "by a register and a constant: "
msg_compared:   .asciz "by the second register a branch compares: "
msg_sign:       .asciz "by a register's sign: "
msg_by_lo:      .asciz "by LO: "
msg_by_hi:      .asciz "by HI: "
msg_by_lo1:     .asciz "by LO1: "
msg_by_hi1:     .asciz "by HI1: "
msg_half:       .asciz "by a halfword of memory: "
msg_device:     .asciz "by a register of the machine: "
msg_fpu:        .asciz "by the FPU's condition: "
msg_mapped:     .asciz "by where an address is mapped: "
msg_written:    .asciz "begun with another register that it writes: "
msg_linked:     .asciz "begun with another return address, a call: "
msg_branched:   .asciz "begun with another return address, a branch: "
msg_wide:       .asciz "by fifty times eight bytes: "
msg_seventh:    .asciz "by seven registers of the machine: "
msg_many:       .asciz "by a hundred and thirty loads: "
msg_restored:   .asciz "what it stores changed: "
msg_rewritten:  .asciz "its code changed: "
msg_counted:    .asciz "a count in memory: "
msg_lo:         .asciz "a count in LO: "
msg_hi1:        .asciz "a count in HI1: "
msg_clock:      .asciz "the clock: "
msg_timer:      .asciz "a timer: "
msg_elapsed:    .asciz "a timer asked whether it is time: "
msg_quad:       .asciz "sixteen bytes of a register: "
msg_long:       .asciz "a long way round: "
msg_syscall:    .asciz "a system call: "
msg_interrupts: .asciz "the interrupts off and on: "
msg_timeout:    .asciz "a transfer and a count: "
msg_beside:     .asciz "a store beside the code: "
msg_changed:    .asciz "the code changed: "
msg_count:      .asciz "a count in memory of a hundred thousand took as long as it does: "
msg_newline: .asciz "\n"
msg_end:     .asciz "-- TEST END\n"

        # The micro program: counts vi01 down from 3,000 and clears the first
        # word of VU0's data memory. Each pair is the lower instruction, then
        # the upper.
        .align 3
micro:  .word 0x102103b8, 0x000002ff  #    IADDIU vi01, vi00, 3000
        .word 0x12010801, 0x000002ff  # 1: ISUBIU vi01, vi01, 1
        .word 0x8000033c, 0x000002ff
        .word 0x520107fd, 0x000002ff  #    IBNE vi01, vi00, 1b
        .word 0x8000033c, 0x000002ff
        .word 0x0b000000, 0x400002ff  #    ISW.x vi00, 0(vi00), and the end
        .word 0x8000033c, 0x000002ff
micro_end:

        # A page of its own (tests/programs/waitloop.s says why).
        .data
        .align 12
word:   .word 0                       #  0: what the waits wait for
        .word callback                #  4
        .word 0                       #  8: a callback nobody set
        .word 41                      # 12
        .word 0                       # 16: the callback stores 48 here
        .word 0                       # 20: the table's sum
        .word 0                       # 24: a count
        .word 0                       # 28: another
        .word 0x8badf00d, 0xdeadbeef, 0x01234567, 0x89abcdef
        .word 0x00112233, 0x44556677, 0x8899aabb, 0xccddeeff
        .word 0x0f1e2d3c, 0x4b5a6978, 0x8796a5b4, 0xc3d2e1f0
table:  .word 1234567, 89, 42, 7
to_change:
        .word 0                       # 96: where the handler is to store the next word, once
        .word 0x256b0001              # addiu $t3, $t3, 1
        .word 0x256b0000              # addiu $t3, $t3, 0
        .word 0                       # 108: a halfword of it
        .word 0                       # 112: what a loop stores

        .bss
        .align 4
stack:  .space 4096
stack_top:
        .align 12
nops:   .space 65536
