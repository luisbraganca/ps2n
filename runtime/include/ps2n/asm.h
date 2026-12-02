// SPDX-License-Identifier: GPL-3.0-or-later
//
// Every piece of inline assembly the instruction semantics are made of: one
// host instruction each, or none.
//
// They are in a header of their own, which includes nothing of PS2Native's, for
// the compiles of a game's folder (docs/adr/0073). What the compiler makes of a
// source before it optimizes any of it has in it where each piece of inline
// assembly stands, counted over everything it had read by then. A folder's
// compile has this header read before any other (wizard/platform.h,
// FrontArguments), so that a change of another header moves none of them, and a
// source comes to the same where its code is the same. A piece of inline
// assembly in another header would have every file that uses it compiled again
// after any change: unit/wizard looks for one.
#pragma once

#include <emmintrin.h>
#include <smmintrin.h>
#include <stdint.h>
#include <xmmintrin.h>

// Inlined wherever they are called, as what they are part of is
// (PS2N_FPU_INLINE, PS2N_VU0_INLINE, PS2N_VU_OP).
#define PS2N_ASM_INLINE [[gnu::always_inline]] inline

// ---- ps2n/ops_fpu.h -------------------------------------------------------------
namespace ps2n::ee::ops::fpu
{
	// The bits of a register's value: MOVD. (Written as an intrinsic, it becomes
	// EXTRACTPS, twice the micro-operations.)
	PS2N_ASM_INLINE uint32_t toBits(__m128 v)
	{
#if defined(__clang__) || defined(__GNUC__)
		uint32_t bits;
		__asm__("movd %1, %0" : "=r"(bits) : "x"(v));
		return bits;
#else
		return static_cast<uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(v)));
#endif
	}

	// Hides a value from the C++ compiler, and fixes the point at which it is
	// computed.
	//
	// The host's FP control register (rounding toward zero, denormals as zero) is
	// something the compiler knows nothing about. Given a constant operand it
	// would fold an operation at compile time, rounding to nearest; and it is free
	// to move an operation across a change of the control register. Every operand
	// of an FP operation in ps2n/ops_fpu.h goes through here, and so does a result
	// computed under a temporary control register, before it is restored.
	PS2N_ASM_INLINE __m128 opaque(__m128 v)
	{
#if defined(__clang__) || defined(__GNUC__)
		__asm__ volatile("" : "+x"(v));
		return v;
#else
		volatile uint32_t hidden = toBits(v);
		return _mm_castsi128_ps(_mm_cvtsi32_si128(static_cast<int>(hidden)));
#endif
	}
} // namespace ps2n::ee::ops::fpu

#if defined(__clang__) || defined(__GNUC__)

// ---- ps2n/ops_vu0.h -------------------------------------------------------------
namespace ps2n::ee::vu0::detail
{
	// The host's floating-point instructions as microVU emits them: the first
	// operand is the destination and the first source, which decides which NaN
	// comes out of two. They are written as assembly so that the C++ compiler
	// neither swaps the operands of an addition or a multiplication nor computes
	// anything itself: it would round to nearest and keep denormals, where the
	// host's control register (the EE's, under which PCSX2's EE recompiler runs
	// these too) says otherwise.

	PS2N_ASM_INLINE __m128 ADDPS(__m128 a, __m128 b)
	{
		__asm__("addps %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 ADDSS(__m128 a, __m128 b)
	{
		__asm__("addss %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 SUBPS(__m128 a, __m128 b)
	{
		__asm__("subps %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 MULPS(__m128 a, __m128 b)
	{
		__asm__("mulps %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 DIVSS(__m128 a, __m128 b)
	{
		__asm__("divss %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 MINPS(__m128 a, __m128 b)
	{
		__asm__("minps %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 MAXPS(__m128 a, __m128 b)
	{
		__asm__("maxps %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 MINSS(__m128 a, __m128 b)
	{
		__asm__("minss %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 SQRTSS(__m128 a)
	{
		__asm__("sqrtss %0, %0" : "+x"(a));
		return a;
	}
	PS2N_ASM_INLINE __m128 CMPEQPS(__m128 a, __m128 b)
	{
		__asm__("cmpeqps %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128 CMPNLTPS(__m128 a, __m128 b)
	{
		__asm__("cmpnltps %1, %0" : "+x"(a) : "x"(b));
		return a;
	}
	PS2N_ASM_INLINE __m128i CVTTPS2DQ(__m128 a)
	{
		__m128i r;
		__asm__("cvttps2dq %1, %0" : "=x"(r) : "x"(a));
		return r;
	}
	PS2N_ASM_INLINE __m128 CVTDQ2PS(__m128i a)
	{
		__m128 r;
		__asm__("cvtdq2ps %1, %0" : "=x"(r) : "x"(a));
		return r;
	}
} // namespace ps2n::ee::vu0::detail

// ---- ps2n/vu_ops.h --------------------------------------------------------------
namespace ps2n::vu::step
{
	PS2N_ASM_INLINE __m128 DPPS71(__m128 v)
	{
		__asm__("dpps $0x71, %0, %0" : "+x"(v));
		return v;
	}
} // namespace ps2n::vu::step

#endif
