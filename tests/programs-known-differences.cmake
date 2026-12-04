# SPDX-License-Identifier: GPL-3.0-or-later
#
# PS2Native's own test programs (tests/programs) whose output differs from
# their expected output under a CPU configuration. These tests still run;
# CTest expects them to fail and reports it when one starts to match.
#
# Variables are named PROGRAMS_DIFFERS_<configuration>.

# Stock PCSX2 with its interpreters (v2.9.189; v2.9.198 the same on 2026-11-27).
set(PROGRAMS_DIFFERS_stock-interp
	timeout     # only PCSX2's recompiler skips timeout loops; its interpreter runs the loop at what it costs
	# PCSX2's interpreter, with its WaitLoop setting on, brings the cycle count up to date twice at a taken branch to the
	# target of the taken branch before it, and adds at least one cycle each time (_doBranch_shared and doBranch,
	# Interpreter.cpp): a loop takes a cycle more a time round under it than under PCSX2's recompiler, which PS2Native
	# follows, and the program prints 7, 8 and 6 cycles a time round where the recompiler makes it 6, 7 and 5 (6.75,
	# 7.875 and 5.375 from the instructions' eighths, carried from one time round to the next, and one more; 2026-12-04).
	waitloop
	# Only PCSX2's recompiler lets INTC spin detection shorten the program's counting loop: its interpreter
	# makes an event test at every branch (intDoBranch, Interpreter.cpp), so in a loop of four instructions a
	# read of INTC_STAT never comes more than eight cycles after the last event test, and IntCHackCheck
	# (HwRead.cpp) never lets time pass. The loop then reads the register 100,000 times a blank or more (2026-11-28).
	intcspin
	# PCSX2's interpreter computes the FPU's arithmetic otherwise than its recompiler, which PS2Native follows
	# (FPU.cpp, ops_fpu.h): no guard bit in an addition, every operand clamped before it is used, overflow and underflow
	# flags. Of the program's 25 instructions and chains of them 17 print another checksum: all that add, multiply, divide
	# or take a root (2026-11-30).
	fpufull
)
