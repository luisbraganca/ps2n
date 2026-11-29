// SPDX-License-Identifier: GPL-3.0-or-later
//
// R5900 floating-point (COP1) semantics in the fourth of PCSX2's clamping
// modes for the EE's FPU, Full (docs/adr/0069).
//
// In that mode PCSX2's EE recompiler compiles the FPU's arithmetic with code
// of its own (pcsx2/x86/iFPUd.cpp, PCSX2 v2.9.198, Copyright 2002-2026 PCSX2
// Dev Team, GPL-3.0+), which this file reproduces. An operand becomes a
// double with the value the EE gives its bits, for which an exponent of 255
// is an exponent like any other. It computes with doubles. What comes out
// becomes a float of the EE's: one too large for it, its largest number, with
// FCR31's overflow flags; one too small, zero, with the underflow flags, but
// that an addition keeps the bits of its mantissa. The accumulator has a flag
// of its own (fpuRegs.ACCflag), whether what was last put there had
// overflowed, which the multiply-adds look at. ABS.S, NEG.S, MAX.S and MIN.S
// work on the bits, as the console's do. MOV.S, the conversions, C.F.S, the
// transfers, and the loads and stores are the other modes' (ops_fpu.h).
//
// The recompiler copies its operands before it changes them, so what an
// instruction computes depends on its operands, FCR31 and that flag, and on
// nothing of its register allocation: nothing here differs from it. The
// host's -selftest compares every function with it, in every rounding mode.
//
// Each function that computes, but RSQRT_S, does so in the host's single
// precision first, as the other modes' do, and takes that where it is what the
// doubles would give. The sum and the product of two floats are exact in a
// double (the operands of a sum are no more than 24 places apart: the guard
// bit's masks), so the double is rounded once, as ADDSS and MULSS round. A
// quotient and a square root are rounded twice, to a double's 53 bits and then
// to a float's 24, which for operands of 24 bits comes to rounding once (53 is
// more than twice 24 and two). Where something is out of the ordinary the
// result shows it: an operand of exponent 255 is an infinity or a NaN to the
// host and makes the result one, or zero, and a result too large or too small
// for a float has the host's largest exponents, or its smallest. So where the
// result's exponent is one of 2 to 253, it is the recompiler's, with neither
// flag set. Anything else is handed over out of line. Nearly all of that is
// zero, from a factor of zero or from equal numbers (in Killzone's and Agent
// Under Fire's play a fifth and two fifths of the products, one sum in twelve
// and in eighteen), which is zero with doubles too and is given so at once (the
// functions that end in "Elsewhere"). The rest, one in five hundred of
// Killzone's instructions and next to none of Agent Under Fire's, the functions
// that end in "Exact" compute as the recompiler does. The self-test holds both
// ways to each other too.
//
// Compiled code is made with these functions or with ops_fpu.h's, as the game
// is played (ps2n-recomp --fpu-full; ImageInfo::settings in recomp.h).
#pragma once

#include "ps2n/ops_fpu.h"

namespace ps2n::ee::ops::fpu::full
{
	// FCR31's flags that the other modes never touch.
	inline constexpr uint32_t kFlagO = 0x00008000u; // overflow
	inline constexpr uint32_t kFlagU = 0x00004000u; // underflow
	inline constexpr uint32_t kFlagSO = 0x00000010u; // sticky overflow
	inline constexpr uint32_t kFlagSU = 0x00000008u; // sticky underflow

	inline constexpr uint32_t kLargest = 0x7FFFFFFFu; // the largest number the EE has, but for its sign
	inline constexpr uint32_t kOneExponent = 0x00800000u; // one more in a float's exponent

	// The same of doubles: their sign, one more in the exponent, and the bits
	// of 2^128, which a float of the host's does not reach; of 2^129, which the
	// EE's do not; and of 2^-126, below which a float has no exponent left.
	inline constexpr uint64_t kDoubleSign = 1ull << 63;
	inline constexpr uint64_t kDoubleOneExponent = 1ull << 52;
	inline constexpr uint64_t kCvtOverflow = 1151ull << 52;
	inline constexpr uint64_t kPs2Overflow = 1152ull << 52;
	inline constexpr uint64_t kUnderflow = 897ull << 52;

	PS2N_FPU_INLINE __m128d opaque(__m128d v) { return _mm_castps_pd(fpu::opaque(_mm_castpd_ps(v))); }
	inline __m128d fromDoubleBits(uint64_t bits) { return _mm_castsi128_pd(_mm_cvtsi64_si128(static_cast<long long>(bits))); }
	inline uint64_t toDoubleBits(__m128d v) { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_castpd_si128(v))); }

	// Whether a result computed in single precision is the recompiler's, with
	// neither the overflow nor the underflow flag: its exponent one of 2 to 253
	// (above).
	PS2N_FPU_INLINE bool plain(val::Fpr result) { return (toBits(result) & ~kSign) - 0x01000000u < 0x7E000000u; }

	// CLEAR_OU_FLAGS. They are seldom set: looking first costs less than
	// writing every time, an instruction after another in the same place.
	PS2N_FPU_INLINE void clearOverUnder()
	{
		if (fpuRegs.fcr31 & (kFlagO | kFlagU)) [[unlikely]]
			fpuRegs.fcr31 &= ~(kFlagO | kFlagU);
	}
	PS2N_FPU_INLINE void clearAccOverflow()
	{
		if (fpuRegs.ACCflag & 1) [[unlikely]]
			fpuRegs.ACCflag &= ~1u;
	}

	// ---- as the recompiler's code does it -------------------------------------------------

	// ToDouble: the value the EE gives the bits. Where the exponent is 255 it
	// is lowered by one for the conversion, and the double's raised by one.
	inline __m128d toDouble(uint32_t bits)
	{
		if ((bits & 0x7F800000u) != 0x7F800000u)
			return opaque(_mm_cvtss_sd(_mm_setzero_pd(), fpu::opaque(fromBits(bits))));
		const __m128d lowered = opaque(_mm_cvtss_sd(_mm_setzero_pd(), fpu::opaque(fromBits(bits - kOneExponent))));
		return opaque(fromDoubleBits(toDoubleBits(lowered) + kDoubleOneExponent));
	}

	// The host's own conversion, rounded as the control register says.
	inline uint32_t convert(__m128d v) { return toBits(fpu::opaque(_mm_cvtsd_ss(_mm_setzero_ps(), opaque(v)))); }

	// ToPS2FPU_Full: what came out as a float of the EE's. With kFlags it sets
	// FCR31's overflow and underflow flags, and with kAcc the accumulator's;
	// kSum: of an addition or a subtraction. (No infinity and no NaN comes
	// here, and no double too small to have an exponent.)
	template <bool kFlags, bool kAcc, bool kSum>
	inline uint32_t toSingle(__m128d v)
	{
		if constexpr (kFlags)
		{
			fpuRegs.fcr31 &= ~(kFlagO | kFlagU);
			if constexpr (kAcc)
				fpuRegs.ACCflag &= ~1u;
		}

		const uint64_t bits = toDoubleBits(v);
		const uint64_t magnitude = bits & ~kDoubleSign;
		const uint32_t sign = static_cast<uint32_t>(bits >> 32) & kSign;
		if (magnitude >= kPs2Overflow)
		{
			if constexpr (kFlags)
			{
				fpuRegs.fcr31 |= kFlagO | kFlagSO;
				if constexpr (kAcc)
					fpuRegs.ACCflag |= 1u;
			}
			return sign | kLargest;
		}
		if (magnitude >= kCvtOverflow)
			return convert(fromDoubleBits(bits - kDoubleOneExponent)) + kOneExponent;
		if (magnitude < kUnderflow)
		{
			if constexpr (kFlags)
			{
				if (magnitude != 0)
				{
					fpuRegs.fcr31 |= kFlagU | kFlagSU;
					if constexpr (kSum)
						return sign | static_cast<uint32_t>((bits << 12) >> 41);
				}
			}
			return sign;
		}
		return convert(v);
	}

	// FPU_ADD_SUB, the same masks as ops_fpu.h's addSub().
	struct Guarded
	{
		uint32_t d, t;
	};
	inline Guarded guarded(uint32_t d, uint32_t t)
	{
		const int32_t diff = static_cast<int32_t>((d >> 23) & 0xFF) - static_cast<int32_t>((t >> 23) & 0xFF);
		const uint64_t masks = kGuardMasks[static_cast<size_t>(diff + 255)];
		return {d & static_cast<uint32_t>(masks), t & static_cast<uint32_t>(masks >> 32)};
	}

	template <bool kSubtract>
	inline __m128d sumOfDoubles(uint32_t d, uint32_t t)
	{
		const __m128d a = toDouble(d), b = toDouble(t);
		return opaque(kSubtract ? _mm_sub_sd(a, b) : _mm_add_sd(a, b));
	}

	// recFPUOp.
	template <bool kSubtract, bool kAcc>
	[[gnu::noinline]] uint32_t sumExact(uint32_t s, uint32_t t)
	{
		const Guarded g = guarded(s, t);
		return toSingle<true, kAcc, true>(sumOfDoubles<kSubtract>(g.d, g.t));
	}

	// FPU_MUL, with the game fix PCSX2 applies in it when it is switched on,
	// which leaves the flags as they were.
	template <bool kAcc>
	[[gnu::noinline]] uint32_t productExact(uint32_t s, uint32_t t)
	{
		if (EmuConfig.Gamefixes.FpuMulHack && s == 0x3E800000u && t == 0x40490FDBu)
			return 0x3F490FDAu;
		return toSingle<true, kAcc, false>(opaque(_mm_mul_sd(toDouble(s), toDouble(t))));
	}

	// recMaddsub: where the product overflowed, or else what the accumulator
	// was given last had, the result is the largest number, with the sign of
	// that one.
	template <bool kSubtract, bool kAcc>
	[[gnu::noinline]] uint32_t multiplyAddExact(uint32_t acc, uint32_t s, uint32_t t)
	{
		const Guarded g = guarded(acc, productExact<false>(s, t));
		uint32_t largest;
		if (fpuRegs.fcr31 & kFlagO)
			largest = kSubtract ? g.t ^ kSign : g.t;
		else if (fpuRegs.ACCflag & 1)
			largest = g.d;
		else
			return toSingle<true, kAcc, true>(sumOfDoubles<kSubtract>(g.d, g.t));

		fpuRegs.fcr31 = (fpuRegs.fcr31 & ~(kFlagO | kFlagU)) | kFlagO | kFlagSO;
		if constexpr (kAcc)
			fpuRegs.ACCflag |= 1u;
		return largest | kLargest;
	}

	// The last step of recDIV_S_xmm, recSQRT_S_xmm and recRSQRT_S_xmm, under
	// the control register each sets: neither flag is theirs.
	[[gnu::noinline]] inline uint32_t quotientExact(uint32_t s, uint32_t t)
	{
		return toSingle<false, false, false>(opaque(_mm_div_sd(toDouble(s), toDouble(t))));
	}
	[[gnu::noinline]] inline uint32_t rootExact(uint32_t t)
	{
		return toSingle<false, false, false>(opaque(_mm_sqrt_sd(_mm_setzero_pd(), toDouble(t))));
	}
	[[gnu::noinline]] inline uint32_t quotientByRootExact(uint32_t s, uint32_t t)
	{
		const __m128d root = opaque(_mm_sqrt_sd(_mm_setzero_pd(), toDouble(t)));
		return toSingle<false, false, false>(opaque(_mm_div_sd(toDouble(s), root)));
	}

	// recCMP: negative, zero or positive as `s` is less than, equal to or
	// greater than `t`.
	[[gnu::noinline]] inline int compareExact(uint32_t s, uint32_t t)
	{
		const __m128d a = toDouble(s), b = toDouble(t);
		return _mm_ucomieq_sd(a, b) ? 0 : _mm_ucomilt_sd(a, b) ? -1 : 1;
	}

	// ---- what single precision does not do ----------------------------------------------------

	// `r`: what single precision gives. Where it is zero because both are, or
	// because they are equal, so is the doubles', with the same sign, and
	// nothing overflowed or underflowed.
	template <bool kSubtract, bool kAcc>
	[[gnu::noinline]] uint32_t sumElsewhere(uint32_t s, uint32_t t, uint32_t r)
	{
		if ((r & ~kSign) == 0 && (((s | t) & ~kSign) == 0 || s == (kSubtract ? t : t ^ kSign)))
		{
			fpuRegs.fcr31 &= ~(kFlagO | kFlagU);
			if constexpr (kAcc)
				fpuRegs.ACCflag &= ~1u;
			return r;
		}
		return sumExact<kSubtract, kAcc>(s, t);
	}

	// A factor of zero makes zero of any other, the EE having no infinity.
	template <bool kAcc>
	[[gnu::noinline]] uint32_t productElsewhere(uint32_t s, uint32_t t)
	{
		if ((s & ~kSign) == 0 || (t & ~kSign) == 0)
		{
			fpuRegs.fcr31 &= ~(kFlagO | kFlagU);
			if constexpr (kAcc)
				fpuRegs.ACCflag &= ~1u;
			return (s ^ t) & kSign;
		}
		return productExact<kAcc>(s, t);
	}

	// And adds nothing to an accumulator that has not overflowed and has an
	// exponent (what looks like a denormal does not keep its bits).
	template <bool kSubtract, bool kAcc>
	[[gnu::noinline]] uint32_t multiplyAddElsewhere(uint32_t acc, uint32_t s, uint32_t t)
	{
		if (((s & ~kSign) == 0 || (t & ~kSign) == 0) && (acc & 0x7F800000u) != 0 && !(fpuRegs.ACCflag & 1))
		{
			fpuRegs.fcr31 &= ~(kFlagO | kFlagU);
			return acc;
		}
		return multiplyAddExact<kSubtract, kAcc>(acc, s, t);
	}

	// ---- in single precision where that is the same -----------------------------------------

	template <bool kSubtract, bool kAcc>
	PS2N_FPU_INLINE val::Fpr sum(val::Fpr s, val::Fpr t)
	{
		const val::Fpr r = addSub(s, t, kSubtract);
		if (!plain(r)) [[unlikely]]
			return fromBits(sumElsewhere<kSubtract, kAcc>(toBits(s), toBits(t), toBits(r)));
		clearOverUnder();
		if constexpr (kAcc)
			clearAccOverflow();
		return r;
	}

	// (The conditions one by one, each with its own call: put together, the
	// compiler computes each into a register to combine them; and a closure for
	// the call keeps the operands in memory, on the way that needs none.)
	template <bool kAcc>
	PS2N_FPU_INLINE val::Fpr product(val::Fpr s, val::Fpr t)
	{
		if (EmuConfig.Gamefixes.FpuMulHack) [[unlikely]]
			return fromBits(productElsewhere<kAcc>(toBits(s), toBits(t)));
		const val::Fpr r = _mm_mul_ss(fpu::opaque(s), fpu::opaque(t));
		if (!plain(r)) [[unlikely]]
			return fromBits(productElsewhere<kAcc>(toBits(s), toBits(t)));
		clearOverUnder();
		if constexpr (kAcc)
			clearAccOverflow();
		return r;
	}

	// The accumulator's flag is clear where this takes the single precision's
	// result, and a multiply-add into the accumulator leaves it so.
	template <bool kSubtract, bool kAcc>
	PS2N_FPU_INLINE val::Fpr multiplyAdd(val::Fpr acc, val::Fpr s, val::Fpr t)
	{
		if (EmuConfig.Gamefixes.FpuMulHack) [[unlikely]]
			return fromBits(multiplyAddElsewhere<kSubtract, kAcc>(toBits(acc), toBits(s), toBits(t)));
		if (fpuRegs.ACCflag & 1) [[unlikely]]
			return fromBits(multiplyAddElsewhere<kSubtract, kAcc>(toBits(acc), toBits(s), toBits(t)));
		const val::Fpr p = _mm_mul_ss(fpu::opaque(s), fpu::opaque(t));
		if (!plain(p)) [[unlikely]]
			return fromBits(multiplyAddElsewhere<kSubtract, kAcc>(toBits(acc), toBits(s), toBits(t)));
		const val::Fpr r = addSub(acc, p, kSubtract);
		if (!plain(r)) [[unlikely]]
			return fromBits(multiplyAddElsewhere<kSubtract, kAcc>(toBits(acc), toBits(s), toBits(t)));
		clearOverUnder();
		return r;
	}

	// Two floats in order, which the host's comparison has but where it takes
	// one for a NaN. (What it takes for infinities are greater than every
	// float below them, and equal to themselves, as the EE has them.)
	PS2N_FPU_INLINE bool incomparable(__m128 s, __m128 t) { return __builtin_isunordered(_mm_cvtss_f32(s), _mm_cvtss_f32(t)); }
} // namespace ps2n::ee::ops::fpu::full

// ---- the instructions, on values ----------------------------------------------------
// Those that the mode changes; the others are ps2n::ee::val's. The ones into
// the accumulator are functions of their own, for its flag.
namespace ps2n::ee::val::full
{
	PS2N_FPU_INLINE Fpr ABS_S(Fpr s)
	{
		ops::fpu::full::clearOverUnder();
		return _mm_and_ps(s, ops::fpu::fromBits(~ops::fpu::kSign));
	}
	PS2N_FPU_INLINE Fpr NEG_S(Fpr s)
	{
		ops::fpu::full::clearOverUnder();
		return _mm_xor_ps(s, ops::fpu::fromBits(ops::fpu::kSign));
	}

	// The EE's floats order like sign-and-magnitude integers (recMINMAX).
	PS2N_FPU_INLINE Fpr MAX_S(Fpr fs, Fpr ft)
	{
		ops::fpu::full::clearOverUnder();
		const int32_t s = static_cast<int32_t>(ops::fpu::toBits(fs)), t = static_cast<int32_t>(ops::fpu::toBits(ft));
		return ops::fpu::fromBits(static_cast<uint32_t>((s < 0 && t < 0) ? (s < t ? s : t) : (s > t ? s : t)));
	}
	PS2N_FPU_INLINE Fpr MIN_S(Fpr fs, Fpr ft)
	{
		ops::fpu::full::clearOverUnder();
		const int32_t s = static_cast<int32_t>(ops::fpu::toBits(fs)), t = static_cast<int32_t>(ops::fpu::toBits(ft));
		return ops::fpu::fromBits(static_cast<uint32_t>((s < 0 && t < 0) ? (s > t ? s : t) : (s < t ? s : t)));
	}

	PS2N_FPU_INLINE Fpr ADD_S(Fpr s, Fpr t) { return ops::fpu::full::sum<false, false>(s, t); }
	PS2N_FPU_INLINE Fpr SUB_S(Fpr s, Fpr t) { return ops::fpu::full::sum<true, false>(s, t); }
	PS2N_FPU_INLINE Fpr MUL_S(Fpr s, Fpr t) { return ops::fpu::full::product<false>(s, t); }
	PS2N_FPU_INLINE Fpr ADDA_S(Fpr s, Fpr t) { return ops::fpu::full::sum<false, true>(s, t); }
	PS2N_FPU_INLINE Fpr SUBA_S(Fpr s, Fpr t) { return ops::fpu::full::sum<true, true>(s, t); }
	PS2N_FPU_INLINE Fpr MULA_S(Fpr s, Fpr t) { return ops::fpu::full::product<true>(s, t); }
	PS2N_FPU_INLINE Fpr MADD_S(Fpr acc, Fpr s, Fpr t) { return ops::fpu::full::multiplyAdd<false, false>(acc, s, t); }
	PS2N_FPU_INLINE Fpr MSUB_S(Fpr acc, Fpr s, Fpr t) { return ops::fpu::full::multiplyAdd<true, false>(acc, s, t); }
	PS2N_FPU_INLINE Fpr MADDA_S(Fpr acc, Fpr s, Fpr t) { return ops::fpu::full::multiplyAdd<false, true>(acc, s, t); }
	PS2N_FPU_INLINE Fpr MSUBA_S(Fpr acc, Fpr s, Fpr t) { return ops::fpu::full::multiplyAdd<true, true>(acc, s, t); }

	// Rounded as the core's "FPU division" control register says. A zero
	// divisor gives the EE's largest number with the sign of the quotient, and
	// the invalid flag for 0/0, the division-by-zero flag otherwise.
	inline Fpr DIV_S(Fpr s, Fpr t)
	{
		namespace fpu = ops::fpu;
		const fpu::ScopedControl control(EmuConfig.Cpu.FPUDivFPCR.bitmask);

		fpuRegs.fcr31 &= ~(fpu::kFlagI | fpu::kFlagD);
		if (fpu::isZero(t))
		{
			fpuRegs.fcr31 |= fpu::isZero(s) ? (fpu::kFlagI | fpu::kFlagSI) : (fpu::kFlagD | fpu::kFlagSD);
			return fpu::fromBits(((fpu::toBits(s) ^ fpu::toBits(t)) & fpu::kSign) | fpu::full::kLargest);
		}

		const Fpr quotient = fpu::opaque(_mm_div_ss(fpu::opaque(s), fpu::opaque(t)));
		if (!fpu::full::plain(quotient)) [[unlikely]]
			return fpu::fromBits(fpu::full::quotientExact(fpu::toBits(s), fpu::toBits(t)));
		return quotient;
	}

	// The square root of the magnitude, rounded to nearest; a negative operand
	// (including -0) sets the invalid flag.
	inline Fpr SQRT_S(Fpr t)
	{
		namespace fpu = ops::fpu;
		const uint32_t nearest = (EmuConfig.Cpu.FPUFPCR.bitmask & ~ps2n::pcsx2::kRoundingControlBits) | ps2n::pcsx2::kRoundNearest;
		const fpu::ScopedControl control(nearest);

		fpuRegs.fcr31 &= ~(fpu::kFlagI | fpu::kFlagD);
		uint32_t bits = fpu::toBits(t);
		if (bits & fpu::kSign)
		{
			fpuRegs.fcr31 |= fpu::kFlagI | fpu::kFlagSI;
			bits &= ~fpu::kSign;
		}

		const Fpr root = fpu::opaque(_mm_sqrt_ss(fpu::opaque(fpu::fromBits(bits))));
		if (!fpu::full::plain(root)) [[unlikely]]
			return fpu::fromBits(fpu::full::rootExact(bits));
		return root;
	}

	// d / sqrt(|t|), rounded to nearest (the other modes' is under the standing
	// control register). The root stays a double between the two, so single
	// precision would not give the same.
	inline Fpr RSQRT_S(Fpr d, Fpr t)
	{
		namespace fpu = ops::fpu;
		const uint32_t nearest = (EmuConfig.Cpu.FPUFPCR.bitmask & ~ps2n::pcsx2::kRoundingControlBits) | ps2n::pcsx2::kRoundNearest;
		const fpu::ScopedControl control(nearest);

		fpuRegs.fcr31 &= ~(fpu::kFlagI | fpu::kFlagD);
		uint32_t bits = fpu::toBits(t);
		if (bits & fpu::kSign)
		{
			fpuRegs.fcr31 |= fpu::kFlagI | fpu::kFlagSI;
			bits &= ~fpu::kSign;
		}
		if (fpu::isZero(fpu::fromBits(bits)))
		{
			fpuRegs.fcr31 |= fpu::isZero(d) ? (fpu::kFlagI | fpu::kFlagSI) : (fpu::kFlagD | fpu::kFlagSD);
			return fpu::fromBits((fpu::toBits(d) & fpu::kSign) | fpu::full::kLargest);
		}
		return fpu::fromBits(fpu::full::quotientByRootExact(fpu::toBits(d), bits));
	}

	// The condition, which the instruction puts in FCR31.
	PS2N_FPU_INLINE bool C_EQ_S(Fpr s, Fpr t)
	{
		const __m128 a = ops::fpu::opaque(s), b = ops::fpu::opaque(t);
		if (ops::fpu::full::incomparable(a, b)) [[unlikely]]
			return ops::fpu::full::compareExact(ops::fpu::toBits(s), ops::fpu::toBits(t)) == 0;
		return _mm_ucomieq_ss(a, b) != 0;
	}
	PS2N_FPU_INLINE bool C_LT_S(Fpr s, Fpr t)
	{
		const __m128 a = ops::fpu::opaque(s), b = ops::fpu::opaque(t);
		if (ops::fpu::full::incomparable(a, b)) [[unlikely]]
			return ops::fpu::full::compareExact(ops::fpu::toBits(s), ops::fpu::toBits(t)) < 0;
		return _mm_ucomilt_ss(a, b) != 0;
	}
	PS2N_FPU_INLINE bool C_LE_S(Fpr s, Fpr t)
	{
		const __m128 a = ops::fpu::opaque(s), b = ops::fpu::opaque(t);
		if (ops::fpu::full::incomparable(a, b)) [[unlikely]]
			return ops::fpu::full::compareExact(ops::fpu::toBits(s), ops::fpu::toBits(t)) <= 0;
		return _mm_ucomile_ss(a, b) != 0;
	}
} // namespace ps2n::ee::val::full

// ---- the instructions, on the core's registers ----------------------------------------
// All of COP1's, for the interpreter: those the mode does not change are the
// other modes'.
namespace ps2n::ee::ops::full
{
	using ops::C_F_S;
	using ops::CFC1;
	using ops::CTC1;
	using ops::CVT_S_W;
	using ops::CVT_W_S;
	using ops::LWC1;
	using ops::MFC1;
	using ops::MOV_S;
	using ops::MTC1;
	using ops::SWC1;

	inline void ABS_S(uint32_t fd, uint32_t fs) { fpu::set(fd, val::full::ABS_S(fpu::reg(fs))); }
	inline void NEG_S(uint32_t fd, uint32_t fs) { fpu::set(fd, val::full::NEG_S(fpu::reg(fs))); }
	inline void MAX_S(uint32_t fd, uint32_t fs, uint32_t ft) { fpu::set(fd, val::full::MAX_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void MIN_S(uint32_t fd, uint32_t fs, uint32_t ft) { fpu::set(fd, val::full::MIN_S(fpu::reg(fs), fpu::reg(ft))); }

	inline void ADD_S(uint32_t fd, uint32_t fs, uint32_t ft) { fpu::set(fd, val::full::ADD_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void SUB_S(uint32_t fd, uint32_t fs, uint32_t ft) { fpu::set(fd, val::full::SUB_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void MUL_S(uint32_t fd, uint32_t fs, uint32_t ft) { fpu::set(fd, val::full::MUL_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void ADDA_S(uint32_t fs, uint32_t ft) { fpu::setAccumulator(val::full::ADDA_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void SUBA_S(uint32_t fs, uint32_t ft) { fpu::setAccumulator(val::full::SUBA_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void MULA_S(uint32_t fs, uint32_t ft) { fpu::setAccumulator(val::full::MULA_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void MADD_S(uint32_t fd, uint32_t fs, uint32_t ft)
	{
		fpu::set(fd, val::full::MADD_S(fpu::accumulator(), fpu::reg(fs), fpu::reg(ft)));
	}
	inline void MSUB_S(uint32_t fd, uint32_t fs, uint32_t ft)
	{
		fpu::set(fd, val::full::MSUB_S(fpu::accumulator(), fpu::reg(fs), fpu::reg(ft)));
	}
	inline void MADDA_S(uint32_t fs, uint32_t ft)
	{
		fpu::setAccumulator(val::full::MADDA_S(fpu::accumulator(), fpu::reg(fs), fpu::reg(ft)));
	}
	inline void MSUBA_S(uint32_t fs, uint32_t ft)
	{
		fpu::setAccumulator(val::full::MSUBA_S(fpu::accumulator(), fpu::reg(fs), fpu::reg(ft)));
	}

	inline void DIV_S(uint32_t fd, uint32_t fs, uint32_t ft) { fpu::set(fd, val::full::DIV_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void SQRT_S(uint32_t fd, uint32_t ft) { fpu::set(fd, val::full::SQRT_S(fpu::reg(ft))); }
	inline void RSQRT_S(uint32_t fd, uint32_t fs, uint32_t ft) { fpu::set(fd, val::full::RSQRT_S(fpu::reg(fs), fpu::reg(ft))); }

	inline void C_EQ_S(uint32_t fs, uint32_t ft) { fpu::setCondition(val::full::C_EQ_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void C_LT_S(uint32_t fs, uint32_t ft) { fpu::setCondition(val::full::C_LT_S(fpu::reg(fs), fpu::reg(ft))); }
	inline void C_LE_S(uint32_t fs, uint32_t ft) { fpu::setCondition(val::full::C_LE_S(fpu::reg(fs), fpu::reg(ft))); }
} // namespace ps2n::ee::ops::full
