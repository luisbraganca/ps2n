# SPDX-License-Identifier: GPL-3.0-or-later
# base: 0x00100000
#
# The executable tests/programs/samestart.s may load itself, at its own
# addresses (the line above: the build assembles it there, where the others a
# program loads go to 0x00200000). From 00100018 to 00100028 it has the
# program's words; before and after, its own. The program never loads it.

        .text
        .globl _start
        .ent _start
_start: addiu $sp, $sp, -16           # 00100000
        sd    $ra, 0($sp)
        addiu $a0, $zero, 1
        addiu $a1, $zero, 2
        jal   twice                   # 00100010: returns where the program's call does
        nop
same:   addiu $t0, $zero, 3           # 00100018: the program's words, to `apart`
        addiu $t1, $zero, 4
        b     apart
        addu  $t2, $t0, $t1
apart:  addu  $v0, $v0, $t2           # 00100028: its own again
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end _start

# twice(n): 2n.
        .ent twice
twice:  jr    $ra
        addu  $v0, $a0, $a0
        .end twice
