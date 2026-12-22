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
	# PCSX2's VU interpreter makes every operand of an ADD with an exponent of 255 the largest number of its sign before it
	# adds (_vuOpADD and vuDouble, VUops.cpp), where VU overflow clamping is on; its recompiler, which PS2Native follows,
	# leaves an ADD's operands as they are (mVU_ADD, clamp type 0, microVU_Upper.inl) and adds them as the x86's NaN and
	# infinity. Two of the program's lines on each VU print another word: 0x7FFFFFFF plus itself and plus 0.25 give
	# 0x7F7FFFFF there, not 0x7FFFFFFF, and 0xFF800000 plus 100 gives 0xFF7FFFFE (the largest negative number plus 100,
	# rounded toward zero), not 0xFF800000 (2026-12-20).
	vuxyz
	# PCSX2's VU interpreter computes VU0's arithmetic otherwise than its recompiler, which PS2Native follows: it sets the
	# MAC and status flags' overflow and underflow bits, which the recompiler never sets (VU_MAC_UPDATE, VUflags.cpp,
	# against mVUupdateFlags, microVU_Upper.inl: the sign and zero flags only), it makes a result with an exponent of 0
	# zero, and where VU0's overflow clamping is on, every operand and result with an exponent of 255 the largest number
	# of its sign (vuDouble, VUops.cpp). Of the program's 17 lines 13 print another checksum, in the default mode,
	# Normal, and in None alike: all that add, subtract, multiply, divide or take a root; the maximum, the minimum, the
	# conversion to integers and the clip flags print the same (2026-12-22).
	vu0clamp
)
