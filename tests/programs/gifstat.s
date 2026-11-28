# SPDX-License-Identifier: GPL-3.0-or-later
#
# Reads the GIF's status register, GIF_STAT, eight times, and prints for each
# read the path the GIF is said to be busy with and whether it is said to be
# outputting (its bits APATH, 10 and 11, and OPH, 9), as a digit.
#
# With the GIF idle, as here, those bits are clear. PCSX2's OPH flag fix
# (Gamefixes.OPHFlagHack, for a game that waits on them) makes every read of
# GIF_STAT give them from a counter instead, cycling the paths and the flag
# (dmacRead32 in pcsx2/Dmac.cpp). The same-as-stock test with the fix on holds
# PS2Native to PCSX2's recompiler there, whose reads go through the same
# handler (docs/adr/0069).
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler makes of it. It talks to nothing but the GIF's registers
# and the EE's serial port, so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        la    $a0, msg_begin
        jal   puts
        nop
        la    $a0, msg_reads
        jal   puts
        nop

        lui   $s1, 0x1000
        ori   $s1, $s1, 0x3020        # GIF_STAT
        lui   $s2, 0x1000
        ori   $s2, $s2, 0xF180        # SIO_TXFIFO
        addiu $s0, $zero, 8
1:      lw    $t0, 0($s1)
        srl   $t0, $t0, 9
        andi  $t0, $t0, 7             # OPH, and APATH above it
        addiu $t0, $t0, 48            # '0' + those three bits
        sb    $t0, 0($s2)
        addiu $s0, $s0, -1
        bne   $s0, $zero, 1b
        nop

        la    $a0, msg_nl
        jal   puts
        nop
        la    $a0, msg_end
        jal   puts
        nop
2:      b     2b                      # the host stops the machine once it has seen the last line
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
msg_begin:      .asciz "-- TEST BEGIN\n"
msg_reads:      .asciz "GIF_STAT's OPH and APATH, read eight times: "
msg_nl:         .asciz "\n"
msg_end:        .asciz "-- TEST END\n"

        .bss
        .align 4
stack:  .space 4096
stack_top:
