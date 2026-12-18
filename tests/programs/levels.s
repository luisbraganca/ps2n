# SPDX-License-Identifier: GPL-3.0-or-later
#
# A program that loads other code in turn over functions of its own, and
# beside its executable, and runs it: as a game does that loads each level's
# code where the last one's was (Ratchet & Clank 2; docs/adr/0091).
#
# What must happen:
#
#   - compiled ahead of time from the executable alone, its own functions there
#     run compiled while memory holds them, and each level's code, once loaded,
#     is interpreted and reported as what it is: one piece a level, with all it
#     leads to and nothing of the executable's that is as it was ([[overlay]]
#     in the capture);
#   - compiled again with that report, each level is compiled as code of its
#     own, its functions beginning and ending where they do and not where the
#     executable's did, and the one in memory runs: nothing is interpreted.
#
# The levels share a function, at the same address, that calls one that
# differs; a loop of the first lies across the end of a function of the
# executable's; it begins where no function of the executable's does; and it
# ends in a jump to a function of the executable's that nothing was loaded
# over. Everything is run twice, the executable's own functions put back
# between. It prints what a console prints, and talks to nothing but the EE's
# serial port and the kernel's FlushCache, as selfmod.s does.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        la    $a0, place              # its own functions there, kept
        la    $a1, place_end
        la    $a2, kept
        jal   install
        nop

        addiu $s1, $zero, 2           # two rounds
round:  la    $a0, kept               # its own, put back
        la    $a1, kept_end
        la    $a2, place
        jal   install
        nop
        la    $a0, own_long
        jal   run
        nop

        la    $a0, level_one
        la    $a1, level_one_end
        la    $a2, place
        jal   install
        nop
        la    $a0, beside_one         # and what it has beside the executable
        la    $a1, beside_one_end
        lui   $a2, 0x0018
        jal   install
        nop
        la    $a0, place + 0x10
        jal   run
        nop

        la    $a0, level_two
        la    $a1, level_two_end
        la    $a2, place
        jal   install
        nop
        la    $a0, place
        jal   run
        nop

        addiu $s1, $s1, -1
        bnez  $s1, round
        nop

        la    $a0, msg_end
        jal   puts
        nop
1:      b     1b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# install(from, to, at): copies the words in [from, to) to `at`, and tells the
# kernel, as a program must on a console before it runs code it has written.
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

# run(code): calls the code there and shows what it returns.
        .ent run
run:    addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        move  $t9, $a0
        jalr  $t9
        nop
        jal   show
        move  $a0, $v0
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end run

# twice(n): what both levels call, or jump to, of the executable's.
        .ent twice
twice:  jr    $ra
        addu  $v0, $a0, $a0
        .end twice

# show(n): prints "answer = n" for a single digit.
        .ent show
show:   addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        sd    $s0, 8($sp)
        move  $s0, $a0
        la    $a0, msg_answer
        jal   puts
        nop
        lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180
        addiu $t0, $s0, 48            # '0' + n
        sb    $t0, 0($t1)
        addiu $t0, $zero, 10
        sb    $t0, 0($t1)
        ld    $ra, 0($sp)
        ld    $s0, 8($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end show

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

# Where the levels are loaded: 0x98 bytes, with two functions of the
# executable's own in them. On a page that nothing is written to but by
# `install`.
        .align 12
place:
        .ent own_short
own_short:                            # place + 0x00: 1
        jr    $ra
        addiu $v0, $zero, 1
        .end own_short
        .ent own_long
own_long:                             # place + 0x08: 1 + 1 = 2
        addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        jal   own_short
        nop
        addiu $v0, $v0, 1
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end own_long                 # place + 0x28
        .space 0x70
place_end:                            # place + 0x98

        .rodata
msg_begin:  .asciz "-- TEST BEGIN\n"
msg_answer: .asciz "answer = "
msg_end:    .asciz "-- TEST END\n"

# The levels, as they are loaded to `place`.
        .data
        .align 12
level_one:                            # ((2 + 1) + 0 + 1) * 2 = 8
        .space 0x10
        addiu $sp, $sp, -16           # + 0x10: where it is called
        sd    $ra, 0($sp)
        addiu $t0, $zero, 2
        move  $a0, $zero
1:      addu  $a0, $a0, $t0           # + 0x20
        addiu $t0, $t0, -1
        bnez  $t0, 1b                 # + 0x28: own_long ended here
        nop
        jal   place + 0x60
        nop
        jal   0x00180000
        move  $a0, $v0
        move  $a0, $v0                # + 0x40
        ld    $ra, 0($sp)
        j     twice
        addiu $sp, $sp, 16
        .space 0x10
        addiu $sp, $sp, -16           # + 0x60: the same in both
        sd    $ra, 0($sp)
        jal   place + 0x90
        nop
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .space 0x14
        jr    $ra                     # + 0x90: this level's
        addiu $v0, $a0, 0
level_one_end:
beside_one:                           # at 0x00180000
        jr    $ra
        addiu $v0, $a0, 1
beside_one_end:

        .align 4
level_two:                            # (2 + 1) * 2 = 6
        addiu $sp, $sp, -16           # + 0x00: where it is called
        sd    $ra, 0($sp)
        jal   place + 0x60
        addiu $a0, $zero, 2
        jal   twice
        move  $a0, $v0
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16            # + 0x20
        .space 0x3C
        addiu $sp, $sp, -16           # + 0x60: the same in both
        sd    $ra, 0($sp)
        jal   place + 0x90
        nop
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .space 0x14
        jr    $ra                     # + 0x90: this level's
        addiu $v0, $a0, 1
level_two_end:

        .bss
        .align 4
kept:   .space 0x98
kept_end:
        .align 4
stack:  .space 4096
stack_top:
