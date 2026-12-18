# SPDX-License-Identifier: GPL-3.0-or-later
#
# A program whose code has, in one place, the same words as that of an
# executable it may load itself, at the same addresses (tests/programs/
# samestart/other.s), as Jak II's has with the movie player it loads: the
# start of their C runtime. It never loads it. Where a block is formed whose
# words memory holds as that one's, the runtime takes the other for loaded and
# puts its compiled code in use beside the program's (AdoptLoaded). What must
# happen:
#
#   - the program's own code runs its blocks, the one both have too: nothing
#     of it is interpreted, nor anything in the other's code
#     (programs/loaded/samestart). Run by the other's code, the block both
#     have went on to a label of the other's, which found its own code not in
#     memory, and the program's next block was interpreted (ADR 0091);
#   - under every configuration it prints what a console prints.
#
# It talks to nothing but the EE's serial port (which the core logs as
# console output).

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top          # 00100000
        la    $a0, msg_begin          # 00100008
        jal   puts                    # 00100010
        nop
same:   addiu $t0, $zero, 3           # 00100018: from here to `apart`, the other's words too
        addiu $t1, $zero, 4
        b     apart
        addu  $t2, $t0, $t1
apart:  lui   $t3, 0x1000             # 00100028: the program's own again
        ori   $t3, $t3, 0xF180        # SIO_TXFIFO
        addiu $t2, $t2, 48            # '0' + 7
        sb    $t2, 0($t3)
        addiu $t2, $zero, 10
        sb    $t2, 0($t3)
        la    $a0, msg_end
        jal   puts
        nop
1:      b     1b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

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
msg_begin:  .asciz "-- TEST BEGIN\n"
msg_end:    .asciz "-- TEST END\n"

        .bss
        .align 4
stack:  .space 4096
stack_top:
