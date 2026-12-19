# SPDX-License-Identifier: GPL-3.0-or-later
#
# Changed code at compiled labels, entered from the dispatcher. The program
# changes a word in each block of a function after its code was compiled from
# the executable, so that its labels hand their blocks to the interpreter
# (docs/adr/0093). After the first block of a call the function goes back to
# the dispatcher at every block, which enters it again at the next label:
# since docs/adr/0094 the dispatcher carries such a block out itself where the
# label would only hand it on, counted as the label counts it. The program
# calls the function 20,000 times, with an EI after each call so that an event
# test follows, and checks what each call returns.
#
# The function's page is not write-protected once it has been written to, so
# its blocks compare their words at every execution, until the page has run
# 65,536 words of them (some 3,900 calls) and is protected again: its blocks
# are then thrown away and formed again as blocks of a protected page.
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

        jal   work                    # the words compiled: 3 * 1 + 10
        nop
        addiu $t0, $v0, -13
        bnez  $t0, bad
        nop

        la    $t0, step               # addiu v0, v0, 1 becomes addiu v0, v0, 2
        lw    $t1, 0($t0)
        addiu $t1, $t1, 1
        sw    $t1, 0($t0)
        la    $t0, tail               # addiu v0, v0, 10 becomes addiu v0, v0, 20
        lw    $t1, 0($t0)
        addiu $t1, $t1, 10
        sw    $t1, 0($t0)
        move  $a0, $zero              # FlushCache(WRITEBACK_DCACHE)
        addiu $v1, $zero, 100
        syscall
        addiu $a0, $zero, 2           # FlushCache(INVALIDATE_ICACHE)
        addiu $v1, $zero, 100
        syscall

        li    $s3, 20000
again:  jal   work                    # now 3 * 2 + 20
        nop
        addiu $t0, $v0, -26
        bnez  $t0, bad
        addiu $s3, $s3, -1
        ei
        bnez  $s3, again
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
1:      b     1b                      # the host stops the machine once it has seen the last line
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

# work(): three blocks, each holding a word the program changes: the one
# from the function's start, the loop's, and the one after it.
        .align 12
        .ent work
work:   move  $v0, $zero
        addiu $t2, $zero, 3
loop:
step:   addiu $v0, $v0, 1
        addiu $t2, $t2, -1
        bnez  $t2, loop
        nop
tail:   addiu $v0, $v0, 10
        jr    $ra
        nop
        .end work

        .rodata
msg_begin: .asciz "-- TEST BEGIN\n"
msg_ok:    .asciz "all calls matched\n"
msg_bad:   .asciz "wrong answer\n"
msg_end:   .asciz "-- TEST END\n"

        .bss
        .align 12
stack:  .space 4096
stack_top:
