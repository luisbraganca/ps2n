# SPDX-License-Identifier: GPL-3.0-or-later
#
# Calls a function made of ps2sdk's sceMpegIsEnd (lw reg, 0x40(a0); jr ra;
# lw v0, 0(reg): whether the film the record at a0 describes has ended) eight
# times, on a record that says it has not (0), and prints what each call
# returned as a digit; then likewise a function whose first load is from
# another offset, which is not that pattern.
#
# PCSX2's MPEG skip fix (Gamefixes.SkipMPEGHack, for games that wait for a
# film to end) finds those three instructions where a block of its EE
# recompiler begins and, in their place, sets v0 to 1 and returns, the block
# counting one cycle (skipMPEG_By_Pattern, pcsx2/x86/ix86-32/iR5900.cpp). With
# it on, the first function returns 1; the second still returns what it
# loads. The same-as-stock test with the fix on holds PS2Native to PCSX2's
# recompiler there (docs/adr/0069).
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler makes of it. It talks to nothing but memory and the EE's
# serial port, so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop

        # The record: the end flag's address at 0x40, and again at 0x44.
        la    $s3, record
        la    $t0, flag
        sw    $t0, 0x40($s3)
        sw    $t0, 0x44($s3)

        la    $a0, msg_isend
        jal   puts
        nop
        lui   $s2, 0x1000
        ori   $s2, $s2, 0xF180        # SIO_TXFIFO
        addiu $s0, $zero, 8
1:      move  $a0, $s3
        jal   isend
        nop
        addiu $t0, $v0, 48            # '0' + what it returned
        sb    $t0, 0($s2)
        addiu $s0, $s0, -1
        bne   $s0, $zero, 1b
        nop

        la    $a0, msg_other
        jal   puts
        nop
        addiu $s0, $zero, 8
2:      move  $a0, $s3
        jal   notend
        nop
        addiu $t0, $v0, 48
        sb    $t0, 0($s2)
        addiu $s0, $s0, -1
        bne   $s0, $zero, 2b
        nop

        la    $a0, msg_nl
        jal   puts
        nop
        la    $a0, msg_end
        jal   puts
        nop
3:      b     3b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# isend(record): sceMpegIsEnd's three instructions, the pattern PCSX2's fix finds.
        .ent isend
isend:  lw    $v1, 0x40($a0)
        jr    $ra
        lw    $v0, 0($v1)
        .end isend

# notend(record): the same with the flag's address taken from another offset.
        .ent notend
notend: lw    $v1, 0x44($a0)
        jr    $ra
        lw    $v0, 0($v1)
        .end notend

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
msg_begin:      .asciz "-- TEST BEGIN\n"
msg_isend:      .asciz "sceMpegIsEnd's three instructions, eight calls: "
msg_other:      .asciz "\nthe same from another offset, eight calls: "
msg_nl:         .asciz "\n"
msg_end:        .asciz "-- TEST END\n"

        .bss
        .align 4
record: .space 0x50
flag:   .space 16
stack:  .space 4096
stack_top:
