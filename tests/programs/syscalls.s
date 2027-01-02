# SPDX-License-Identifier: GPL-3.0-or-later
#
# System calls made from compiled code three calls deep, as often as a
# program that makes one every few hundred cycles (docs/adr/0109). The
# kernel's handler of each is run where the call was made, and where it comes
# back to the instruction after the call the program's functions go on in
# place, their callers' frames still there; where the kernel comes back in
# another thread, what was waiting for the call is left.
#
#   1. GetThreadId 20,000 times, from leaf() called by middle() called by
#      outer(): the same thread every time, and each of the three returns to
#      where it was called from.
#   2. EnableIntc and DisableIntc of a line nobody uses, 20,000 times each:
#      each says whether it changed the line.
#   3. Two threads of one priority that wait for each other through one
#      function: WaitSema comes back in the other thread, at the same
#      instruction after it, 2,000 times each way, and the worker counts its
#      turns.
#
# There is no console recording of this program: what it prints is what
# PCSX2's recompiler and its interpreter make of it, with the kernel of the
# BIOS they run. It talks to nothing but the EE's serial port and the kernel,
# so ps2n-recomp assemble makes the executable.

        .text
        .globl _start
        .ent _start
_start: la    $sp, stack_top
        move  $a0, $zero              # SetupThread(gp, stack, size, args, root)
        la    $a1, stack
        li    $a2, 8192
        la    $a3, args
        la    $t0, root
        addiu $v1, $zero, 60
        syscall
        move  $sp, $v0

        la    $a0, msg_begin
        jal   puts
        nop

        # 1. The same thread's number, three calls deep.
        li    $s0, 20000
        move  $s1, $zero
1:      jal   outer
        nop
        addu  $s1, $s1, $v0
        addiu $s0, $s0, -1
        bnez  $s0, 1b
        nop
        la    $a0, msg_ids
        jal   puts
        nop
        move  $a0, $s1
        jal   puthex
        nop

        # 2. A line switched on and off.
        li    $s0, 20000
        move  $s1, $zero
        move  $s2, $zero
2:      addiu $a0, $zero, 10          # INTC line 10, timer 1: nobody has a handler for it
        addiu $v1, $zero, 20          # EnableIntc
        syscall
        addu  $s1, $s1, $v0
        addiu $a0, $zero, 10
        addiu $v1, $zero, 21          # DisableIntc
        syscall
        addu  $s2, $s2, $v0
        addiu $s0, $s0, -1
        bnez  $s0, 2b
        nop
        la    $a0, msg_on
        jal   puts
        nop
        move  $a0, $s1
        jal   puthex
        nop
        la    $a0, msg_off
        jal   puts
        nop
        move  $a0, $s2
        jal   puthex
        nop

        # 3. Two threads that hand over to each other.
        addiu $v1, $zero, 47          # GetThreadId
        syscall
        move  $a0, $v0
        addiu $a1, $zero, 64          # ChangeThreadPriority(this thread, 64)
        addiu $v1, $zero, 41
        syscall

        la    $a0, sema               # CreateSema: nothing to take yet, one at the most
        addiu $v1, $zero, 64
        syscall
        la    $t0, sema_a
        sw    $v0, 0($t0)
        la    $a0, sema
        addiu $v1, $zero, 64
        syscall
        la    $t0, sema_b
        sw    $v0, 0($t0)

        la    $a0, thread             # CreateThread, StartThread
        addiu $v1, $zero, 32
        syscall
        move  $s3, $v0
        move  $a0, $s3
        move  $a1, $zero
        addiu $v1, $zero, 34
        syscall

        li    $s0, 2000
3:      la    $t0, sema_b             # the worker's turn
        lw    $a0, 0($t0)
        jal   signal
        nop
        la    $t0, sema_a             # and this thread waits for its own
        lw    $a0, 0($t0)
        jal   wait
        nop
        addiu $s0, $s0, -1
        bnez  $s0, 3b
        nop

        la    $a0, msg_turns
        jal   puts
        nop
        la    $t0, turns
        lw    $a0, 0($t0)
        jal   puthex
        nop
        la    $a0, msg_thread
        jal   puts
        nop
        la    $t0, worker_id          # the number the worker found for itself, less the one it was given
        lw    $a0, 0($t0)
        subu  $a0, $a0, $s3
        jal   puthex
        nop

        la    $a0, msg_end
        jal   puts
        nop
4:      b     4b                      # the host stops the machine once it has seen the last line
        nop
        .end _start

# Where a thread that returns from its function ends: ExitThread.
        .ent root
root:   addiu $v1, $zero, 35
        syscall
1:      b     1b
        nop
        .end root

# The worker: it waits for its semaphore, counts the turn and gives the first
# thread its own, for ever.
        .ent worker
worker: addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        addiu $v1, $zero, 47          # GetThreadId
        syscall
        la    $t0, worker_id
        sw    $v0, 0($t0)
1:      la    $t0, sema_b
        lw    $a0, 0($t0)
        jal   wait
        nop
        la    $t0, turns
        lw    $t1, 0($t0)
        addiu $t1, $t1, 1
        sw    $t1, 0($t0)
        la    $t0, sema_a
        lw    $a0, 0($t0)
        jal   signal
        nop
        b     1b
        nop
        .end worker

# wait(sema), signal(sema): both threads call the kernel through these two.
        .ent wait
wait:   addiu $v1, $zero, 68          # WaitSema
        syscall
        jr    $ra
        nop
        .end wait

        .ent signal
signal: addiu $v1, $zero, 66          # SignalSema
        syscall
        jr    $ra
        nop
        .end signal

# outer() calls middle() calls leaf(), which asks the kernel which thread
# this is; each adds nothing and returns what it got.
        .ent outer
outer:  addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        jal   middle
        nop
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end outer

        .ent middle
middle: addiu $sp, $sp, -16
        sd    $ra, 0($sp)
        jal   leaf
        nop
        ld    $ra, 0($sp)
        jr    $ra
        addiu $sp, $sp, 16
        .end middle

        .ent leaf
leaf:   addiu $v1, $zero, 47          # GetThreadId
        syscall
        jr    $ra
        nop
        .end leaf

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

# puthex(value): its eight hexadecimal digits and a line end.
        .ent puthex
puthex: lui   $t1, 0x1000
        ori   $t1, $t1, 0xF180
        addiu $t2, $zero, 28
1:      srlv  $t0, $a0, $t2
        andi  $t0, $t0, 15
        slti  $t3, $t0, 10
        bnez  $t3, 2f
        addiu $t0, $t0, 48            # '0'
        addiu $t0, $t0, 7             # 'A' - '0' - 10
2:      sb    $t0, 0($t1)
        bnez  $t2, 1b
        addiu $t2, $t2, -4
        addiu $t0, $zero, 10
        jr    $ra
        sb    $t0, 0($t1)
        .end puthex

        .rodata
msg_begin:  .asciz "-- TEST BEGIN\n"
msg_ids:    .asciz "thread numbers, summed: "
msg_on:     .asciz "a line switched on, times it changed: "
msg_off:    .asciz "and off: "
msg_turns:  .asciz "the worker's turns: "
msg_thread: .asciz "the worker's number less the one CreateThread gave: "
msg_end:    .asciz "-- TEST END\n"

        .data
        .align 4
# CreateSema's structure: count, max_count, init_count, wait_threads, attr, option.
sema:   .word 0, 1, 0, 0, 0, 0
# CreateThread's: status, func, stack, stack_size, gp_reg, initial_priority, current_priority, attr, option.
thread: .word 0, worker, stack_2, 8192, 0, 64, 64, 0, 0

        .bss
        .align 4
sema_a:    .space 4
sema_b:    .space 4
turns:     .space 4
worker_id: .space 4
args:      .space 512
        .align 12
stack:  .space 8192
stack_top:
stack_2: .space 8192
