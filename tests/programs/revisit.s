# SPDX-License-Identifier: GPL-3.0-or-later
#
# Revisit a compiled label whose instructions have changed. The first call
# protects the page. The first write to it makes the following blocks check
# their own words at every entry. Only the original answer is compiled, so
# the second and third answers exercise the interpreter's cached misses.
# A change in the delay slot must still be noticed on the very next call.
#
# Each EI forces an event test. The loop gives modules-swapped 40,000 such
# tests with the second answer installed, so that on the test BIOS the swap
# halfway through the run falls in this loop, after the miss is cached.
# The two-word block runs fewer than 32,768 times on its manually checked
# page, keeping the page below its threshold for write protection.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        jal   answer
        nop
        addiu $t0, $v0, -1
        bnez  $t0, bad
        nop

        la    $s0, changes
        la    $s1, changes_end
change: lw    $t1, 0($s0)
        lw    $s3, 4($s0)
        andi  $s2, $t1, 0xffff        # expected answer in the immediate
        la    $t0, answer
        sw    $t1, 4($t0)
        addiu $a0, $zero, 2           # FlushCache(INVALIDATE_ICACHE)
        addiu $v1, $zero, 100
        syscall

again:  jal   answer
        nop
        bne   $v0, $s2, bad
        addiu $s3, $s3, -1
        ei
        ei
        bnez  $s3, again
        nop
        addiu $s0, $s0, 8
        bne   $s0, $s1, change
        nop

        la    $a0, msg_ok
        b     done
        nop
bad:    la    $a0, msg_bad
done:   jal   puts
        nop
        la    $a0, msg_end
        jal   puts
        nop
1:      b     1b
        nop
        .end _start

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

        .align 12
        .ent answer
answer: jr    $ra
        addiu $v0, $zero, 1
        .end answer

        .rodata
changes:                              # addiu $v0, $zero, n and number of calls
        .word 0x24020002, 20000
        .word 0x24020003, 4
        .word 0x24020001, 4
changes_end:
msg_begin: .asciz "-- TEST BEGIN\n"
msg_ok:    .asciz "all calls matched\n"
msg_bad:   .asciz "wrong answer\n"
msg_end:   .asciz "-- TEST END\n"

        .bss
        .align 12
stack:  .space 4096
stack_top:
