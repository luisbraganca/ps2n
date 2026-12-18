# SPDX-License-Identifier: GPL-3.0-or-later
#
# Programs whose compiled run is not the run of stock PCSX2 with its
# recompilers, sync point by sync point (the <suite>/same-as-stock/* tests,
# ADR 0011). These tests still run; they are expected to fail by parting from
# the stock run, and CTest reports it when one starts to pass, or fails in
# another way (tests/tests.cmake, ps2n_expect_failure).
#
# Time is counted as PCSX2's recompiler counts it, so a run only parts from
# the stock run where something is computed differently on purpose (ADR 0005:
# the console is followed where a recording shows the recompiler wrong), or
# where the stock run itself goes wrong. Each entry says which, and where the
# runs were seen to part. Do not add a name to make a failure go away: find
# out why it differs first.
#
# Found on 2026-11-11 with PCSX2 v2.9.170 and BIOS SCPH-70004 v2.00: 59 of the
# 63 programs are the same as stock at every sync point. With v2.9.198, whose
# recompiler's LWR and CTC2 to FBRST are the console's too (2026-11-27), 61:
# cpu/ee/lsu and cpu/vu0_macro/transfer came off the list.
#
# Variables are named <SUITE>_DIFFERS_same-as-stock.

set(PS2AUTOTESTS_DIFFERS_same-as-stock
	# ABS.S, NEG.S, MAX.S and MIN.S are the console's here (ops_fpu.h). 48 of
	# the program's 293 lines differ from stock's; the FPU registers differ
	# from sync point 25,857 and the runs part at 26,066.
	cpu/ee_fpu/arithmetic

	# Stock PCSX2 does not get through this program: its recompiler crashes on
	# an FPU branch in an FPU branch's delay slot (endless recursion in recBC1T,
	# x86/iFPU.cpp), so there is no whole stock run to compare with.
	cpu/ee_fpu/branchdelay
)

set(SDK_DIFFERS_same-as-stock)
set(PROGRAMS_DIFFERS_same-as-stock)

# Comparisons that are not made, because stock PCSX2's own run is not the same
# twice: <SUITE>_UNSTEADY_same-as-stock-<setting>, the setting by its name in
# PS2N_SETTING_COMPARISONS (tests/tests.cmake).
#
# With either of these two game fixes, PCSX2's EE recompiler reads 64 bits
# where VURegs::nextBlockCycles has 32, before a COP2 transfer while VU0 runs
# (COP2_Interlock and mVUSyncVU0, pcsx2/x86/microVU_Macro.inl, since v2.9.174).
# The other half is that of the address of VU0's memory, which the system gives
# anew at every start: whether VU0 is brought up to the EE's time there depends
# on one bit of it. PS2Native reads the field alone (ADR 0056; docs/app-log.md,
# "The 64-bit read of nextBlockCycles"). Seen on 2026-12-17 with vuwait, the
# first program here whose EE code and a running micro program exchange data:
# the stock run's record came out one of two ways from one start to the next,
# parting at its sync point 23,730, and PS2Native's, made to read the 64 bits
# for a trial, did the same.
set(PROGRAMS_UNSTEADY_same-as-stock-fix-vusync vuwait)
set(PROGRAMS_UNSTEADY_same-as-stock-fix-fullvu0sync vuwait)

# Programs whose run does not repeat from one run to the next when the runtime
# is built with link-time optimization (PS2N_RUNTIME_LTO, cmake/ps2n-inject.cmake),
# under stock PCSX2 as under PS2Native. The comparisons of two runs of them
# (same-as-stock, lockstep, lockstep-no-stack, interpreters) are then disabled, and CTest
# lists them as not run; without link-time optimization they run and pass.
# Found on 2026-11-21 (docs/app-log.md, "The runtime itself"). None since
# 2026-12-11.
#
# dma/vif/stcycl was the one, from 2026-11-21 to 2026-12-11, through a defect
# of PCSX2's (v2.9.170 to v2.9.203, x86). An UNPACK with masks that would run
# past the end of a VU's memory is carried out by PCSX2's interpreted unpack
# routines (dVifUnpack, pcsx2/x86/Vif_Dynarec.cpp, falls back to them). Their
# masked write (VifUnpackSSE_Simple::doMaskWrite, pcsx2/x86/Vif_UnpackSSE.cpp)
# loaded the address of nVifMask and counted the places of its three tables
# from nVifMask[2]: it took the data mask and the write-protect mask from the
# 128 bytes before nVifMask, and the row and column values from the data
# mask's table. What those 128 bytes hold is the linker's to say. Without
# link-time optimization it is the end of nVifUpk, pointers to the unpack
# routines, whose low bits are the same on every run: the program printed the
# same wrong values every time, and the comparisons passed. With it, it is the
# end of nVif, pointers into the heap, whose low bits are not: the program's
# VIF0 cases with a CL of 253 to 255 came out one of two ways, under stock
# PCSX2 too, and a comparison of two runs failed whenever its two runs
# differed. The maintainer told PCSX2 of it on 2026-11-22 (PCSX2's issue
# 15223), and PCSX2 corrected it in v2.9.204 (2026-11-29). PS2Native carries
# that correction since 2026-12-11 (patches/pcsx2, change 0006; docs/adr/0088):
# the program prints the console's output in every configuration, and its
# comparisons run in every tree.
set(PS2AUTOTESTS_UNSTEADY_WITH_RUNTIME_LTO)
