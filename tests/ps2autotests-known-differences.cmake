# SPDX-License-Identifier: GPL-3.0-or-later
#
# ps2autotests programs whose output differs from the console recording, per
# CPU configuration. These tests still run; they are expected to fail by
# printing something else than the recording, and CTest reports it when one
# starts to match, or fails in another way (tests/tests.cmake,
# ps2n_expect_failure).
#
# Each list is what a run found, not what was assumed. docs/poc-log.md records
# the run each list came from. Do not add a name to make a failure go away:
# find out why it differs first.
#
# Variables are named PS2AUTOTESTS_DIFFERS_<configuration>.

# The one program stock PCSX2 with its recompilers does not get through: the
# host ends without the program's marker, so its stock-jit test fails before
# any output is compared, and its same-as-stock test for want of a stock run.
set(PS2AUTOTESTS_NO_STOCK_RUN
	cpu/ee_fpu/branchdelay      # the recompiler crashes: endless recursion in recBC1T (x86/iFPU.cpp)
)

# Stock PCSX2 with its recompilers, BIOS SCPH-70004 v2.00 (v2.9.170 on
# 2026-11-10, v2.9.189 the same on 2026-11-22; v2.9.198 on 2026-11-27): 42 of
# 55 programs match the console since 2026-12-11. "Stock" here is PCSX2 with
# PS2Native's changes to its code (patches/pcsx2), as in every tree but the one
# stock PCSX2 is timed on. (cpu/ee/lsu matches since v2.9.198, whose
# recompiler's LWR keeps the upper half; vu/lower/integer since change 0005,
# with which a VU0 micro program starts with the current status flags, as on
# the console. PCSX2's own code starts it without them, docs/adr/0087, and
# prints one line of that program otherwise: the zero flag lost.
# dma/vif/stcycl since change 0006, PCSX2's own correction from v2.9.204: a
# masked UNPACK that would run past the end of a VU's memory took two of its
# three mask tables from the 128 bytes before them, docs/adr/0088, and the
# program printed for its VIF0 cases with a CL of 253 to 255 what those held.)
set(PS2AUTOTESTS_DIFFERS_stock-jit
	cpu/ee/branchdelay          # a branch in a branch's delay slot
	cpu/ee_cop0/performance     # performance counter control register bits
	cpu/ee_fpu/arithmetic       # the console keeps NaN operands; PCSX2 clamps them to the largest float
	cpu/ee_fpu/branchdelay      # the recompiler crashes: endless recursion in recBC1T (x86/iFPU.cpp)
	cpu/ee_fpu/compare          # comparisons of NaN operands
	cpu/ee_fpu/fcr              # FPU control registers
	cpu/ee_fpu/muldiv           # 0/0 gives NaN on the console, the largest float here
	cpu/ee_fpu/sqrt             # RSQRT of zero, as above
	cpu/vu0_macro/transfer      # CTC2 writes to masked VU control registers
	dma/vif/intstall            # VIF interrupt stall
	dma/vif/unpack              # UNPACK with no data
	vu/games/triace             # one result differs in its last bit
	vu/lower/efu                # EATAN
)

# Stock PCSX2 with its interpreters, the same BIOS, versions and dates:
# 39 of 55 programs match the console (dma/vif/stcycl since change 0006, as
# above).
#
# Against the recompilers: cpu/ee_simd/funnel, cpu/ee_simd/muldiv and
# vu/lower/integer do not match the console here; PCSX2's two implementations
# disagree on those three (on the third since change 0005, which corrects what
# the recompilers start a micro program with; the interpreter's difference is
# another defect, below).
# (Until v2.9.198 they also disagreed on cpu/ee/lsu and vu/lower/integer,
# which matched here, and cpu/ee_fpu/transfer, which did not.)
set(PS2AUTOTESTS_DIFFERS_stock-interp
	cpu/ee/branchdelay
	cpu/ee_cop0/performance
	cpu/ee_fpu/arithmetic
	cpu/ee_fpu/branchdelay      # no crash here; the output differs
	cpu/ee_fpu/compare
	cpu/ee_fpu/fcr
	cpu/ee_fpu/muldiv
	cpu/ee_fpu/sqrt
	cpu/ee_simd/funnel          # MFSA
	cpu/ee_simd/muldiv          # PMADDW with -2147483648 * -1
	cpu/vu0_macro/transfer
	dma/vif/intstall
	dma/vif/unpack
	vu/games/triace
	vu/lower/efu
	# Since v2.9.198, whose CTC2 leaves the current status flags here too, as on
	# the console: every line of this program shows the zero flag's sticky copy
	# set (st=+0040). PCSX2's VU interpreter puts in its FMAC pipeline, beside the
	# arithmetic, lower instructions that compute no flags (LQ and SQ and their
	# D and I forms, MFIR, MTIR, MR32, MFP, the R register's and the flag
	# instructions: the _vuRegs functions of VUops.cpp), and every entry leaving
	# the pipeline writes the status flag from the flags the VU computed last,
	# setting the sticky copies of the current ones (_vuFMACflush, _vuFlushAll).
	# At a micro program's start those are the status register's (VU0micro.cpp,
	# vu0ExecMicro). The program clears the sticky flags with CTC2 while the zero
	# flag stays set, and its exit code stores the vector registers with SQ
	# before it reads the flags with FCGET, FMOR and FSOR: the first store's
	# entry sets the zero flag's sticky copy. On the console a store or a flag
	# read sets no flag. Confirmed on 2026-12-11 by trial changes to PCSX2's
	# code, never kept (docs/adr/0087): with no pipeline entry for SQ, FCGET,
	# FMOR and FSOR the program prints the console's output here, and no other
	# program of this configuration changes its result; with none for the three
	# flag reads alone, nothing changes. Until then this entry named change
	# 0005's defect as the cause, which that change, to what the recompilers
	# start a micro program with, did not alter here.
	vu/lower/integer
)

# PS2Native's EE provider, with the IOP and the VUs on PCSX2's recompilers,
# same BIOS and date. Stage: the provider carries out the integer
# instructions, loads and stores, the FPU, the multimedia instructions, the
# COP0 transfers and the transfers to and from VU0 itself; the VU0
# instructions and the rest of COP0 call PCSX2's interpreter functions.
# 42 of 55 programs match the console, as many as stock-jit (more than either
# stock configuration until v2.9.198).
#
# Against stock-jit (the output differs on one of the 54 programs it
# completes; tests/same-as-stock-known-differences.cmake has the same one):
#  - cpu/ee_fpu/arithmetic differs from the console on fewer lines here:
#    ABS.S, NEG.S, MAX.S and MIN.S are the console's, the rest is identical
#    to stock-jit's.
# (Until v2.9.198 also cpu/ee/lsu, which matched the console here and not
# there, and cpu/vu0_macro/transfer, whose FBRST read back as on the console
# here and not there.)
# Every other program below prints exactly what stock-jit prints. For those
# marked "the core", what differs from the console is PCSX2's hardware model
# or its VU recompiler, which run them here as well.
#
# ADR 0005: on no line of any of these is this further from the console than
# stock-jit. The ps2autotests/never-further/* tests check that.
set(PS2AUTOTESTS_DIFFERS_ps2n-ee
	cpu/ee/branchdelay          # as stock-jit since 2026-11-11: a branch in a delay slot is dropped, as PCSX2's
	                            # recompiler drops it (ADR 0011). Not what the console does
	cpu/ee_cop0/performance     # as stock-jit: performance counter control register bits
	cpu/ee_fpu/arithmetic       # ADD.S and SUB.S of values the host takes for NaN or infinity, as stock-jit
	cpu/ee_fpu/branchdelay      # an FPU branch in an FPU branch's delay slot; stock-jit crashes on it
	cpu/ee_fpu/compare          # as stock-jit: comparisons of NaN operands
	cpu/ee_fpu/fcr              # as stock-jit: FPU control registers
	cpu/ee_fpu/muldiv           # as stock-jit: 0/0 and operands the host takes for NaN or infinity
	cpu/ee_fpu/sqrt             # as stock-jit: RSQRT of zero, and of such operands
	cpu/vu0_macro/transfer      # CTC2 to registers that neither PCSX2 implementation masks as the console does
	dma/vif/intstall            # the core: VIF interrupt stall
	dma/vif/unpack              # the core: UNPACK with no data
	vu/games/triace             # the core: one result of the VU recompiler differs in its last bit
	vu/lower/efu                # the core: EATAN and other EFU results of the VU recompiler
	# vu/lower/integer matches since 2026-12-11, with change 0005. Until then it
	# printed one line as stock-jit did: PCSX2's vu0DenormalizeMicroStatus
	# (pcsx2/VU0micro.cpp) shifts right by 11 and 14 where mVUallocSFLAGd, which
	# it was copied from, shifts left, so a VU0 micro program started without
	# the current status flags, which CTC2 leaves in the register, as on the
	# console (cpu/vu0_macro/transfer): the EE and the micro program read
	# different values. Confirmed by experiment on 2026-11-11; the change shifts
	# left (docs/adr/0010, 0087).
	# dma/vif/stcycl matches since 2026-12-11, with change 0006, PCSX2's own
	# correction (v2.9.204) of a masked unpack the core carries out here as
	# under stock PCSX2. Until then the program printed, as stock-jit did, for
	# its VIF0 cases with a CL of 253 to 255, what the 128 bytes before PCSX2's
	# mask tables held (docs/adr/0088; tests/same-as-stock-known-differences.cmake).
)

# The same provider running each program's code compiled ahead of time. A
# compiled run has to be the interpreted run exactly (the lockstep tests hold
# it to that), so the list is ps2n-ee's.
set(PS2AUTOTESTS_DIFFERS_ps2n-static ${PS2AUTOTESTS_DIFFERS_ps2n-ee})
