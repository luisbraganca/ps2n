// SPDX-License-Identifier: GPL-3.0-or-later
//
// Everything statically compiled EE code needs: the registers and memory of
// the PCSX2 core, the instruction semantics, and the contract by which
// compiled code, the fallback interpreter and the core's scheduler work
// together. docs/execution-model.md explains the contract; this header is
// its definition.
#pragma once

#include "ps2n/module.h"

#include "ps2n/ee_memory.h"
#include "ps2n/ee_state.h"
#include "ps2n/ops_cop0.h"
#include "ps2n/ops_cop2.h"
#include "ps2n/ops_fpu.h"
#include "ps2n/ops_fpu_full.h"
#include "ps2n/ops_int.h"
#include "ps2n/ops_mmi.h"
#include "ps2n/ops_vu0.h"
#include "ps2n/pcsx2.h"

#include <stddef.h>
#include <stdint.h>

// The calling convention of compiled functions. Under clang they keep no
// registers for their caller (preserve_none). A compiled function holds
// nothing in host registers across a call of another that it does not take
// again from the core afterwards, so saving registers for it is wasted; and
// the eight a function saved on entry and restored on leaving were most of
// what a call between compiled functions cost. The runtime's own functions
// keep the platform's convention, so a compiled function may still keep
// values in registers across a call of the runtime. Elsewhere, and with a
// compiler that does not have the attribute, it is the platform's own.
#if defined(__clang__) && defined(__has_attribute)
#if __has_attribute(preserve_none)
#define PS2N_CC __attribute__((preserve_none))
#endif
#endif
#ifndef PS2N_CC
#define PS2N_CC
#endif

namespace ps2n::ee
{
	// A guest function compiled ahead of time.
	//
	// `pc` is where to enter it: its first instruction or another of its block
	// leaders. It returns the PC at which execution continues, which its
	// caller compares with the address it expects the function to return to;
	// on a mismatch the caller returns the value in turn, so that the host
	// stack unwinds to the dispatcher. That is sound because a host frame
	// holds no guest state: the registers are the core's, in memory.
	//
	// kUnwind is returned in place of a PC when every compiled frame has to be
	// left whatever the PC is. The dispatcher then continues at cpuRegs.pc.
	using StaticFn = uint32_t(PS2N_CC*)(uint32_t pc);
	inline constexpr uint32_t kUnwind = 1; // never the address of an instruction

	struct FunctionInfo
	{
		uint32_t start; // guest address of its first instruction
		uint32_t end; // one past the last instruction it owns; its entries are in [start, end)
		StaticFn fn;
		uint32_t first_leader; // its slice of ImageInfo::leaders; the first is `start`
		uint32_t leader_count;
		uint32_t first_variant; // its slice of ImageInfo::variants
		uint32_t variant_count;
		// For each of its leaders: zero, or what compiled code needs to know of
		// the block that begins there (PS2N_BLOCK_START). In the file its code
		// is in, which names nothing of another file's but its functions, so
		// that what a session adds to one function changes one file (ADR 0074).
		uint32_t* blocks;
	};

	// Other code that an earlier run found in a function's place in memory (a
	// program that rewrites itself, a patch), compiled as well. It has the
	// function's range and leaders; which of them runs a block is decided by
	// what is in memory when the block is formed.
	struct VariantInfo
	{
		StaticFn fn;
		const uint64_t* segment_hashes; // one for each leader of its function, as ImageInfo::segment_hashes
	};

	// What an image holds: the code of an executable, used once the machine
	// boots it; a piece of the BIOS's code, used from reset on while the ROM
	// is the one it was made from (docs/game-log.md, "G8"); the code an
	// executable ran outside its own, where it had copied or loaded it (into
	// kernel memory, for one), as runs captured it, used with the
	// executable's; or an executable that one loads itself, without the
	// BIOS's loader (a game made of several executables; ADR 0026), used
	// while memory holds its code.
	inline constexpr uint32_t kImageExecutable = 0;
	inline constexpr uint32_t kImageBios = 1;
	inline constexpr uint32_t kImageOutside = 2;
	inline constexpr uint32_t kImageLoaded = 3;

	// A COP2 instruction of an image's functions (not of a variant's) of which
	// the recompiler found PCSX2's recompiler to decide the same in every block
	// compiled code can run it in, and wrote that into the code
	// (PS2N_VU0_DECIDED, PS2N_COP2_MOVE_DECIDED; ps2n/rec_cop2.h,
	// docs/adr/0046): its address, and those bits of its record (kStepFlush,
	// kStepCop2Sync, kStepCop2Finish, kStepCop2Status, kStepCop2Mac). Before
	// compiled code runs a block, the runtime compares its own record of each
	// such instruction in it with this, and has the block interpreted where the
	// two differ.
	struct Cop2Decided
	{
		uint32_t pc;
		uint32_t info;
	};
	// The settings of PCSX2's an image's code was made for
	// (ImageInfo::settings): those its COP2 instructions were decided with,
	// vuFlagHack and FullVU0SyncHack; and the EE FPU's clamping mode Full, whose
	// instructions are ps2n/ops_fpu_full.h's (docs/adr/0069). A block that holds
	// one the mode changes (ps2n::r5900::fpuFullChanges) runs compiled only
	// where the machine is in that mode, or, without the bit, in another. (An
	// image made before the bit was is for the other modes.)
	inline constexpr uint32_t kCop2DecidedFlagHack = 1;
	inline constexpr uint32_t kCop2DecidedFullSync = 2;
	inline constexpr uint32_t kFpuFull = 4;
	// And, beside the settings: the image is of code the program loaded, kept as
	// what was in memory together (docs/adr/0091), not of single blocks, as
	// captures had it before.
	inline constexpr uint32_t kTogether = 8;
	// And VU0's clamp mode, where the code was made for the one the game is
	// played in (ps2n-recomp --vu0-clamp; docs/adr/0097): kVu0ClampFixed, with
	// the mode by PCSX2's numbers (0 None, 1 Normal, 2 Extra, 3 Extra + Preserve
	// Sign) in the two bits from kVu0ClampShift. Its VU0 instructions then have
	// the mode as a constant (ps2n/ops_vu0.h, PS2N_VU0_CLAMP), and a block that
	// holds one (ps2n::r5900::cop2::clampMatters) runs compiled only where the
	// machine is in that mode. Without the bit, as in an image made before it
	// was, they read the mode as they run.
	inline constexpr uint32_t kVu0ClampFixed = 16;
	inline constexpr uint32_t kVu0ClampShift = 5;
	inline constexpr int Vu0ClampOf(uint32_t settings) { return static_cast<int>((settings >> kVu0ClampShift) & 3); }

	// The code of one executable, or of a piece of the BIOS, compiled ahead of
	// time.
	struct ImageInfo
	{
		const char* id; // names it among the images of a program
		const char* name; // the executable's file name; for the BIOS, the ROM's and the piece's
		uint32_t crc; // of the executable, as PCSX2 computes a game's CRC; for the BIOS, of the whole ROM the same way;
		              // for code run outside an executable, and an executable another loads itself, that other's
		uint32_t text_start; // lowest compiled address
		uint32_t text_end; // one past the highest
		const FunctionInfo* functions; // sorted by start
		uint32_t function_count;
		const uint32_t* leaders; // every address at which a block of compiled code can begin, sorted
		const uint64_t* segment_hashes; // for each: of the words from it to the next leader or to its function's end
		                                // (ps2n::CodeHash). The image holds these fingerprints, not the code.
		uint32_t leader_count;
		const VariantInfo* variants;
		uint32_t variant_count;
		const char* generator; // the recompiler that wrote it
		uint32_t kind = kImageExecutable;
		uint32_t program_crc = 0; // kImageLoaded: the CRC of its own executable, which names it in a capture
		const Cop2Decided* cop2 = nullptr; // sorted by address
		uint32_t cop2_count = 0;
		uint32_t settings = 0; // kCop2DecidedFlagHack and the rest, above
		// For the first image of the code an executable ran outside its own:
		// the images of other versions of that code at the same addresses, of
		// the same kind, used with it (a game that loads other code into
		// memory it ran code from before; docs/adr/0057). The runtime runs a
		// block with whichever of them holds what memory holds.
		const ImageInfo* const* layers = nullptr;
		uint32_t layer_count = 0;
	};

	// ---- time ---------------------------------------------------------------
	// The core keeps time in EE cycles and schedules everything else against
	// them. PS2Native counts them exactly as PCSX2's EE recompiler does: by
	// the blocks that recompiler would have formed (runtime/rec_blocks.h).
	// Where a block begins is decided by execution, and where it ends by what
	// existed when it first ran, so compiled code learns both at run time:
	//
	//  - a block can only begin at a label (a leader). There the function
	//    looks up what the runtime knows of the block (PS2N_BLOCK_START): its
	//    end, and two things about how it ends;
	//  - reaching a label from the instruction before it, in the middle of a
	//    block, the function compares the label with that end. If they are
	//    equal the block is over there (PS2N_SPLIT_END) and another begins;
	//  - a block's cost is the sum of its instructions' counts
	//    (ps2n::r5900::cycles, in eighths of a cycle) divided by eight and
	//    rounded down, never less than one. At some instructions the count so
	//    far is added before the block ends (PS2N_FLUSH); the remainder stays.
	//
	// The function keeps four things in locals: `acc`, the eighths counted
	// since the block began or since the last PS2N_FLUSH, apart from those the
	// recompiler has folded into the macros' arguments; `ps2n_start`, the
	// address the block began at; `ps2n_end`, the word described below; and
	// `ps2n_cycle`, the core's cycle count. The count in the core is always
	// right: whenever the function adds to its own it writes the sum there,
	// and after anything that may have changed the core's it takes it again
	// (PS2N_TIME). What the local saves is reading the count back from memory
	// at the end of every block, which is where a short loop spends its time.
	//
	// PCSX2's EE cycle rate setting (Speedhacks.EECycleRate, its overclock and
	// underclock) changes the cost of a block of more than five cycles. Its
	// recompiler reads the setting whenever it forms a block, and any change
	// to it throws every block away before the next is formed
	// (VMManager::CheckForCPUConfigChanges), so the runtime reads it whenever
	// it throws its record of blocks away, and counts by it from then on.
	extern PS2N_API int32_t cycleRate;

	// scaleblockcycles_calculation() in PCSX2's iR5900.cpp, at the rate the
	// runtime last read (ee_provider.cpp).
	PS2N_API uint32_t scaledBlockCycles(uint32_t eighths);

	// What it gives for a block of fewer than kCycleTable eighths, made
	// whenever the runtime reads the rate. The recompiler works a block's cost
	// out once, when it forms the block; compiled code finds it here at the end
	// of every block (at 130%, calling scaledBlockCycles() there took an eighth
	// of the level run).
	inline constexpr uint32_t kCycleTable = 4096;
	extern PS2N_API uint32_t cycleTable[kCycleTable];

	inline uint32_t blockCycles(uint32_t eighths)
	{
		if (eighths < kCycleTable) [[likely]]
			return cycleTable[eighths];
		return scaledBlockCycles(eighths);
	}

	// What scaleblockcycles_clear() keeps of the count when the cycles so far
	// are added before the block ends: the eighths below a cycle, and at a
	// rate above 1, in a block of more than five cycles so far, more of them
	// (remainderMask, made with cycleTable).
	extern PS2N_API uint32_t remainderMask;

	inline uint32_t blockRemainder(uint32_t eighths)
	{
		return eighths & (eighths > 40 ? remainderMask : 7u);
	}

	// What compiled code knows of a block (FunctionInfo::blocks, `ps2n_end`):
	// the address at which it ends, and in the two low bits how. Zero in the
	// table: nothing is known, or the block is not one compiled code may run
	// without asking; blockStart() says.
	inline constexpr uint32_t kBlockTestsAtSplit = 1; // cut short at its end address, it tests for events there
	inline constexpr uint32_t kBlockIdleLoop = 2; // its branch back to its own start skips to the next event
	inline constexpr uint32_t kBlockEndMask = ~3u;

	// Below this the table holds no such word (no block ends that low). Zero:
	// nothing is known. Any other number: a block of a page that is not
	// write-protected, whose words have to be compared with memory at every
	// execution, as PCSX2's code for the block compares them; the number names
	// the runtime's record of what to compare (checkedAnswer()).
	inline constexpr uint32_t kCheckedLimit = 4096;

	// Whether the core has an event to handle; the second form for a caller
	// that has the cycle count at hand.
	inline bool eventDue()
	{
		return static_cast<int64_t>(cpuRegs.cycle - cpuRegs.nextEventCycle) >= 0;
	}
	inline bool eventDueAt(uint64_t cycle)
	{
		return static_cast<int64_t>(cycle - cpuRegs.nextEventCycle) >= 0;
	}

	// ---- runtime entry points for compiled code ------------------------------
	// A block begins at the leader of `image` at `pc`, in the function's own
	// code (`body` 0) or in its variant n (`body` 1 + n), and the function's
	// table says nothing of it. Forms the block if there is none yet, and
	// checks that the code it was formed from is the code this body was
	// compiled from. If compiled code is to run it, *block is what
	// PS2N_BLOCK_START needs. If not, *block is zero and the runtime has dealt
	// with it some other way (interpreted it, run the body that does match,
	// let its time pass): the caller returns the value returned, a PC or
	// kUnwind. (Compiled code names a leader by its address, and nothing by
	// where it is among the image's: ADR 0074.)
	PS2N_API uint32_t blockStart(const ImageInfo& image, uint32_t pc, uint32_t body, uint32_t* block);

	// The same for the function's own code, with the answer returned: what
	// PS2N_BLOCK_START needs, or zero, and then blockExit holds the value to
	// return.
	PS2N_API uint32_t blockAsk(const ImageInfo& image, uint32_t pc);
	extern PS2N_API uint32_t blockExit;

	// A block of a page that is not write-protected, which the image's table
	// names by `id` (kCheckedLimit): compares its words with memory and counts
	// the execution towards protecting the page again, as PCSX2's code for the
	// block does at every execution, and answers as blockAsk() does. Where
	// the words have changed, or the page is protected again, the block is
	// thrown away and what is formed there now answers.
	PS2N_API uint32_t checkedAnswer(uint32_t id);

	// The runtime's record of such a block, which compiled code reads to
	// compare the words itself (askAbout()), calling the runtime only when they
	// have changed or the page is to be protected again: checkedAnswer() did
	// the same through a second call, 80 million times in a replay of Gran
	// Turismo 3 (2026-11-20).
	struct Checked
	{
		const uint8_t* memory; // where the block's words are in the host's memory
		const uint32_t* words; // what they were when it was formed
		uint32_t count; // how many
		uint32_t size; // what an execution adds to its page's count
		uint16_t* page; // that count, when the block counts towards protecting its page again; else null
		uint32_t answer; // what PS2N_BLOCK_START needs
		uint32_t pc; // the leader of `image` it was asked about at
		const ImageInfo* image;
		uint32_t* place; // the place in the function's table that holds its number
		void* block; // the runtime's record of the block itself
	};
	extern PS2N_API Checked checkedRecords[kCheckedLimit];
	// Times compiled code found a block's words unchanged itself, for the
	// runtime's report.
	extern PS2N_API uint64_t checkedRuns;
	// The block's words have changed, or its page is to be protected again
	// (the page's count has run over): the block is thrown away as PCSX2's code
	// throws it away, and what is formed there now answers, as blockAsk().
	PS2N_API uint32_t checkedChanged(uint32_t id);
	PS2N_API uint32_t checkedPageProtected(uint32_t id);

	// What PS2N_BLOCK_START calls when the function's table holds no answer
	// for the leader at `pc`: `entry` is what it holds, zero or the number of
	// a record. One function for one image, called in two arguments from one
	// place at each label, so that each of the many places compiled code asks
	// from, a way it seldom takes, is small (game log, "G10" and "G18").
	template <const ImageInfo& Image>
	[[gnu::noinline, gnu::cold]] uint32_t askAbout(uint32_t pc, uint32_t entry)
	{
		if (entry != 0)
		{
			// As blocks::EnterManual() does: the words, against what the block
			// was formed from; then the execution counted. Four words at a
			// time, then the rest one by one: some blocks are compared tens of
			// millions of times a session (the EE's idle thread in Gran
			// Turismo 3, the code Jak and Daxter loads; docs/adr/0075).
			const Checked& c = checkedRecords[entry];
			uint32_t i = 0;
			for (; i + 4 <= c.count; i += 4)
			{
				const __m128i now = _mm_loadu_si128(reinterpret_cast<const __m128i*>(c.memory + i * 4));
				const __m128i then = _mm_loadu_si128(reinterpret_cast<const __m128i*>(c.words + i));
				if (_mm_movemask_epi8(_mm_cmpeq_epi32(now, then)) != 0xFFFF) [[unlikely]]
					return checkedChanged(entry);
			}
			for (; i < c.count; i++)
			{
				uint32_t word;
				__builtin_memcpy(&word, c.memory + i * 4, 4);
				if (word != c.words[i]) [[unlikely]]
					return checkedChanged(entry);
			}
			if (c.page)
			{
				const uint32_t sum = static_cast<uint32_t>(*c.page) + c.size;
				*c.page = static_cast<uint16_t>(sum);
				if (sum > 0xFFFFu) [[unlikely]]
					return checkedPageProtected(entry);
			}
			checkedRuns++;
			return c.answer;
		}
		return blockAsk(Image, pc);
	}

	// Lets the core handle its events: interrupts, timers, DMA, the IOP, the
	// VUs. `next` is the instruction execution continues at. Returns the PC to
	// continue at: `next`, unless an exception was taken; or kUnwind.
	PS2N_API uint32_t eventTest(uint32_t next);

	// BREAK, ERET, EI or a trap at `pc`, carried out by the core's own
	// function for it. `eighths` is the cost of the block this instruction
	// ends. Returns the PC to continue at (pc + 4 when nothing was raised), or
	// kUnwind.
	PS2N_API uint32_t systemInstruction(uint32_t pc, uint32_t code, uint32_t eighths);

	// SYSCALL at `pc`, in the block that began at `start` and that it ends.
	// `eighths`: the cost of the block up to and including it. PCSX2's
	// recompiler does not make a FlushCache call whose number the block has
	// made a constant; it counts a fixed cost instead, and the runtime knows
	// which those are. Either way the block has ended when this returns, its
	// cost counted. Returns the PC to continue at (pc + 4 when no exception was
	// raised: a call not made, or one the core answers itself), or kUnwind.
	PS2N_API uint32_t syscallInstruction(uint32_t pc, uint32_t code, uint32_t start, uint32_t eighths);

	// A COP2 instruction, LQC2 or SQC2 at `pc`, in the block that began at
	// `start`, with `eighths` counted up to and including it. Whether VU0 has
	// to be brought up to date first, and whether the cycles so far are added
	// before that, PCSX2's recompiler decides from the whole block, so the
	// runtime does it all. Returns the eighths that remain counted.
	PS2N_API uint32_t cop2Instruction(uint32_t pc, uint32_t start, uint32_t eighths);

	// VCALLMS or VCALLMSR at `pc`, whose word is `code`: PCSX2's function for
	// it, which starts a micro program on VU0. The cycles of the block so far
	// have been added (PS2N_VCALLMS).
	PS2N_API void vcallms(uint32_t pc, uint32_t code);

	// What PCSX2's recompiler decided about an instruction of its block, as
	// the runtime records it (blocks::StepInfo in runtime/rec_blocks.h): the
	// bits compiled code looks at.
	inline constexpr uint32_t kStepFlush = 1u << 2; // the cycles of the block so far are added first
	inline constexpr uint32_t kStepCop2Sync = 1u << 7; // VU0 is brought up to date with the EE first
	inline constexpr uint32_t kStepCop2Finish = 1u << 8; // VU0's micro program is run to its end first
	inline constexpr uint32_t kStepCop2Status = 1u << 13; // the instruction's flags reach VU0's status register
	inline constexpr uint32_t kStepCop2Mac = 1u << 14; // and its MAC register
	// What makes a COP2 instruction the runtime's to carry out (cop2Instruction)
	// when VU0 is running a micro program: then there is something to do about
	// VU0 first (Cop2Prologue in runtime/ee_provider.cpp). When it is not,
	// there is nothing, and compiled code goes on by itself (PS2N_COP2_ASKS).
	inline constexpr uint32_t kStepCop2Vu0First = kStepCop2Sync | kStepCop2Finish;
	// PS2N_VU0_FLAGS turns the two flag bits into vu0::kStatus and vu0::kMac.
	static_assert((kStepCop2Status >> 13) == vu0::kStatus && (kStepCop2Mac >> 13) == vu0::kMac);

	// Where the runtime last found the record of a COP2 instruction, by its
	// address: in the block that began at `start`, while blocks::epoch was
	// `epoch`. For as long as no block has been formed or thrown away since,
	// the record is the same (rec_blocks.h). `info` is its StepInfo.
	struct Cop2Site
	{
		uint32_t pc;
		uint32_t start;
		uint64_t epoch;
		void* step; // the runtime's record itself
		uint32_t info;
	};
	inline constexpr size_t kCop2Sites = 4096;
	extern PS2N_API Cop2Site cop2Sites[kCop2Sites];
	namespace blocks
	{
		extern PS2N_API uint64_t epoch;
	}

	// The StepInfo of the COP2 instruction at `pc` in the block that began at
	// `start`, found in the runtime's record when it is not at hand. Inlined
	// even into a generated function so large that the compiler would not
	// inline it by itself: what is left of it then is a few compares.
	PS2N_API uint32_t cop2InfoSlow(uint32_t pc, uint32_t start);
	PS2N_VU0_INLINE uint32_t cop2Info(uint32_t pc, uint32_t start)
	{
		const Cop2Site& site = cop2Sites[(pc >> 2) & (kCop2Sites - 1)];
		if (site.pc == pc && site.start == start && site.epoch == blocks::epoch) [[likely]]
			return site.info;
		return cop2InfoSlow(pc, start);
	}

	// The load or store at `pc`, in the block that began at `start`, is about
	// to touch memory that is not plain. The code PCSX2's recompiler makes for
	// one whose address it did not know faults there the first time, and its
	// block is compiled again; the runtime keeps count of that. Returns true
	// when the block ends after this instruction: a read of an EE timer
	// register through an address the recompiler knew.
	PS2N_API bool memoryFault(uint32_t pc, uint32_t start);

	// A load or store of a general or an FPU register (PS2N_LOAD, PS2N_STORE)
	// whose address turned out not to be plain memory: memoryFault(), then the
	// core's own function for the access, in one call where there were two.
	// Every load and store carries this way, which compiled code almost never
	// takes, beside the one it takes, and the less code there is of it, the
	// less the host has to get through (game log, "G6", "G10").
	// slowReadEnds() also says, as memoryFault() does, whether the block ends
	// after the load.
	template <typename T>
	PS2N_API T slowRead(uint32_t address, uint32_t pc, uint32_t start);
	template <typename T>
	PS2N_API T slowReadEnds(uint32_t address, uint32_t pc, uint32_t start, bool* ends);
	template <typename T>
	PS2N_API void slowWrite(uint32_t address, T value, uint32_t pc, uint32_t start);
	// The same for LQ and SQ (PS2N_LQ, PS2N_SQ): sixteen bytes at `address`,
	// whose low four bits are clear.
	PS2N_API RETURNS_R128 slowRead128(uint32_t address, uint32_t pc, uint32_t start);
	PS2N_API void TAKES_R128 slowWrite128(uint32_t address, r128 value, uint32_t pc, uint32_t start);

	// An instruction PS2Native has no semantics of its own for yet, carried out
	// by the core's interpreter function for it. The second form is for an
	// instruction in a delay slot.
	PS2N_API void delegate(uint32_t pc, uint32_t code);
	PS2N_API void delegateInDelaySlot(uint32_t pc, uint32_t code);

	// A loop that has reached a fixed point is at the end of a time round, at
	// `cycle`, short of the next event; each time round adds `cycles`. Lets
	// the times round pass up to the first at whose end an event is due, and
	// returns the cycle count there, which cpuRegs.cycle has then too
	// (PS2N_BLOCK_END_FIXED).
	PS2N_API uint64_t skipFixedLoop(uint64_t cycle, uint32_t cycles);

	// A loop the program only waits in is at the end of a time round, at
	// `cycle`, with no event due; each time round adds `round` cycles, and at
	// most `most` more of them leave the loop's count short of the value its
	// branch waits for. Lets the times round pass that end short of the next
	// event, up to `most`: the cycle count in the core is theirs then, and
	// their number is returned, which may be none (PS2N_BLOCK_END_WAIT_BACK).
	PS2N_API uint64_t waitLoopRounds(uint64_t cycle, uint32_t round, uint64_t most);

	// A count of 32 bits, as ADDIU leaves it, after `rounds` more times of
	// adding `step` (1 or -1) to it.
	inline uint64_t countedOn(uint64_t count, uint64_t rounds, int32_t step)
	{
		const uint32_t low = static_cast<uint32_t>(count) + static_cast<uint32_t>(rounds) * static_cast<uint32_t>(step);
		return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(low)));
	}

	// Whether a read at `address`, which is not plain memory, changes nothing
	// and reads what only an event of the machine or a store of the program's
	// own changes: one of the GS's own registers (ee_provider.cpp says why
	// those, and no others). A time round of a loop that waits is still one
	// that changed nothing after such a read (PS2N_LOAD's `slow_`).
	PS2N_API bool readChangesNothing(uint32_t address);

	// A call whose target is only known at run time. Runs what is at `pc`,
	// compiled or not, as far as a compiled function goes or until interpreted
	// code reaches compiled code. Returns the PC to continue at, or kUnwind.
	PS2N_API uint32_t dispatch(uint32_t pc);

	// Where dispatch() last found compiled code for such a call, by its
	// target: the function to enter there. Compiled code looks here first
	// (PS2N_CALL_DYNAMIC) and calls the function itself when the target is
	// the one remembered, which spares it the call of the runtime and its
	// lookup; otherwise dispatch() does what it always did, and remembers what
	// it found. An empty place holds a function that hands the call to
	// dispatch(), so that a target that happens to match it is still right.
	// What a place holds stays good for as long as the images in use and the
	// core's settings are what they were when dispatch() put it there: the
	// runtime empties every place whenever either may change.
	struct CallSite
	{
		uint32_t pc;
		StaticFn fn;
	};
	inline constexpr size_t kCallSites = size_t{1} << 14;
	extern PS2N_API CallSite callSites[kCallSites];

	// A jump whose target is only known at run time and is not one of the
	// jumping function's own blocks. Returns the PC to continue at, or kUnwind.
	// It has compiled functions' calling convention: they jump to it.
	PS2N_API uint32_t PS2N_CC jump(uint32_t pc);

	// Leaves compiled code in the middle of the block that began at `start`:
	// the interpreter carries out the rest of it, from `pc`, with `eighths`
	// counted so far. For what the recompiler does not translate: an unknown
	// encoding; a branch whose delay slot holds what cannot be compiled there;
	// DI before a branch or before an instruction at which a block can begin.
	// Returns the PC to continue at, or kUnwind.
	PS2N_API uint32_t leave(uint32_t pc, uint32_t eighths, uint32_t start);

	// The function of `image` that begins at `start` was entered at an address
	// it has no label for. This cannot happen unless the recompiler and the
	// runtime disagree; it stops the run.
	[[noreturn]] PS2N_API void badEntry(const ImageInfo& image, uint32_t start, uint32_t pc);

	// The conditions of BC0x, BC1x and BC2x.
	PS2N_API bool cop0Condition();
	PS2N_API bool cop2Condition();
	inline bool fpuCondition()
	{
		return (fpuRegs.fcr31 & 0x00800000u) != 0; // the C flag of FCR31
	}

	// The return address a call leaves in a register.
	inline void setLink(uint32_t reg, uint32_t address)
	{
		setU64(reg, address);
	}
} // namespace ps2n::ee

// ---- what generated code is written with --------------------------------------
// These are macros only so that the `return` inside them leaves the generated
// function, and so that they can use its locals `ps2n_start`, `ps2n_end` and
// `ps2n_cycle`. `acc_` is the function's `acc`.

// The function's copy of the cycle count, taken again: after every call out
// of the function that comes back into it, since any of them may have let
// time pass.
#define PS2N_TIME() ps2n_cycle = cpuRegs.cycle

// A jump to another compiled function. Without the attribute it still works,
// but may leave a host frame behind for each such jump.
#if defined(__clang__)
#define PS2N_MUSTTAIL [[clang::musttail]]
#elif defined(__GNUC__) && __GNUC__ >= 15
#define PS2N_MUSTTAIL [[gnu::musttail]]
#else
#define PS2N_MUSTTAIL
#endif

// At a label, where a block begins: the leader at `addr_`, whose place in the
// function's table (FunctionInfo::blocks) is `slot_`, in the file the
// function is in: the answer, or a number below kCheckedLimit, zero when
// nothing is known, else that of a block whose words are compared with memory
// first. (What the runtime answers goes through a variable of its own: were
// `ps2n_end` handed over, it would have to live in memory, and every block
// would begin by writing it there.)
#define PS2N_BLOCK_START(slot_, addr_) \
	do \
	{ \
		ps2n_start = (addr_); \
		ps2n_end = (slot_); \
		if (ps2n_end < ::ps2n::ee::kCheckedLimit) [[unlikely]] \
		{ \
			ps2n_end = ::ps2n::ee::askAbout<image>(addr_, ps2n_end); \
			if (ps2n_end == 0) \
				return ::ps2n::ee::blockExit; \
			PS2N_TIME(); \
		} \
	} while (0)

// The same in variant `variant_` of a function, which always asks.
#define PS2N_BLOCK_START_VARIANT(addr_, variant_) \
	do \
	{ \
		ps2n_start = (addr_); \
		uint32_t ps2n_block = 0; \
		const uint32_t ps2n_pc = ::ps2n::ee::blockStart(image, addr_, 1 + (variant_), &ps2n_block); \
		if (ps2n_block == 0) \
			return ps2n_pc; \
		ps2n_end = ps2n_block; \
		PS2N_TIME(); \
	} while (0)

// The block was cut short at `next_`, a label reached from the instruction
// before it: its cost is counted, and events are tested for if it is long
// enough for PCSX2's recompiler to do so.
#define PS2N_SPLIT_END(acc_, eighths_, next_) \
	do \
	{ \
		ps2n_cycle += ::ps2n::ee::blockCycles((acc_) + (eighths_)); \
		cpuRegs.cycle = ps2n_cycle; \
		(acc_) = 0; \
		if ((ps2n_end & ::ps2n::ee::kBlockTestsAtSplit) && ::ps2n::ee::eventDueAt(ps2n_cycle)) [[unlikely]] \
		{ \
			const uint32_t ps2n_next = ::ps2n::ee::eventTest(next_); \
			if (ps2n_next != (next_)) \
				return ps2n_next; \
			PS2N_TIME(); \
		} \
	} while (0)

// The end of a block at a branch, a jump or an instruction that ends one,
// with execution continuing at `next_`.
#define PS2N_BLOCK_END(acc_, eighths_, next_) \
	do \
	{ \
		const uint32_t ps2n_expected = (next_); \
		ps2n_cycle += ::ps2n::ee::blockCycles((acc_) + (eighths_)); \
		cpuRegs.cycle = ps2n_cycle; \
		(acc_) = 0; \
		if (::ps2n::ee::eventDueAt(ps2n_cycle)) [[unlikely]] \
		{ \
			const uint32_t ps2n_next = ::ps2n::ee::eventTest(ps2n_expected); \
			if (ps2n_next != ps2n_expected) \
				return ps2n_next; \
			PS2N_TIME(); \
		} \
	} while (0)

// The same at a branch that may close an idle loop (ps2n/waitloop.h): taken
// (`back_`), in a block the runtime found to be one, time moves on to the
// next event, which is then handled whatever the time.
#define PS2N_BLOCK_END_LOOP(acc_, eighths_, next_, back_) \
	do \
	{ \
		const uint32_t ps2n_expected = (next_); \
		ps2n_cycle += ::ps2n::ee::blockCycles((acc_) + (eighths_)); \
		cpuRegs.cycle = ps2n_cycle; \
		(acc_) = 0; \
		bool ps2n_test = ::ps2n::ee::eventDueAt(ps2n_cycle); \
		if ((back_) && (ps2n_end & ::ps2n::ee::kBlockIdleLoop)) \
		{ \
			if (!ps2n_test) \
				cpuRegs.cycle = cpuRegs.nextEventCycle; \
			ps2n_test = true; \
		} \
		if (ps2n_test) [[unlikely]] \
		{ \
			const uint32_t ps2n_next = ::ps2n::ee::eventTest(ps2n_expected); \
			if (ps2n_next != ps2n_expected) \
				return ps2n_next; \
			PS2N_TIME(); \
		} \
	} while (0)

// The same at the branch that closes a loop of one block which may reach a
// fixed point (the generator's FunctionEmitter::fixedLoopBranch says which):
// from its start `head_`, the leader whose place is `slot_`, straight to the
// branch, computing general registers and loading and storing them in plain
// memory, without writing a register it reads before writing it.
// `ps2n_same` says whether this time round loaded and stored plain memory
// only, or read what a read does not change (readChangesNothing()), and
// stored only what memory held (PS2N_LOAD's `slow_`,
// PS2N_STORE_SAME). If so, and the block
// began at the loop's start and is still the one the runtime knows, and the
// branch goes back, then this time round left the machine as it found it:
// the next one, which depends on nothing else, does exactly the same, and
// so does every one after it until the end of a time round at which an event
// is due. Nothing else runs on the machine before that event test. So those
// times round are not run: their cycles pass at once, and the event test is
// made at the cycle count it would have been made at, on the same registers
// and memory. Out of the loop `ps2n_same` no longer holds, as after a loop
// the program only waits in (PS2N_BLOCK_END_WAIT_BACK, which says why).
#define PS2N_BLOCK_END_FIXED(acc_, eighths_, next_, head_, slot_) \
	do \
	{ \
		const uint32_t ps2n_expected = (next_); \
		const uint32_t ps2n_cycles = ::ps2n::ee::blockCycles((acc_) + (eighths_)); \
		ps2n_cycle += ps2n_cycles; \
		cpuRegs.cycle = ps2n_cycle; \
		(acc_) = 0; \
		bool ps2n_test = ::ps2n::ee::eventDueAt(ps2n_cycle); \
		if (!ps2n_test && ps2n_same && ps2n_expected == (head_) && ps2n_start == (head_) && (slot_) == ps2n_end) \
		{ \
			ps2n_cycle = ::ps2n::ee::skipFixedLoop(ps2n_cycle, ps2n_cycles); \
			ps2n_test = true; \
		} \
		if (ps2n_test) [[unlikely]] \
		{ \
			const uint32_t ps2n_next = ::ps2n::ee::eventTest(ps2n_expected); \
			if (ps2n_next != ps2n_expected) \
				return ps2n_next; \
			PS2N_TIME(); \
		} \
		if (ps2n_expected != (head_)) \
			ps2n_same = false; \
	} while (0)

// The end of a block of a loop the program only waits in (the generator's
// FunctionEmitter::waitLoop says which loops: of one block or of several,
// with a count or without), at one of its branches out on the way: as
// PS2N_BLOCK_END, and `ps2n_same` holds on only if the loop goes on (`on_`),
// no event is handled here, and the block is the one that begins at
// `start_`, whose place is `slot_`, as the runtime knows it.
#define PS2N_BLOCK_END_WAIT(acc_, eighths_, next_, on_, start_, slot_) \
	do \
	{ \
		const uint32_t ps2n_expected = (next_); \
		ps2n_cycle += ::ps2n::ee::blockCycles((acc_) + (eighths_)); \
		cpuRegs.cycle = ps2n_cycle; \
		(acc_) = 0; \
		ps2n_same = ps2n_same && (on_) && ps2n_start == (start_) && (slot_) == ps2n_end; \
		if (::ps2n::ee::eventDueAt(ps2n_cycle)) [[unlikely]] \
		{ \
			ps2n_same = false; \
			const uint32_t ps2n_next = ::ps2n::ee::eventTest(ps2n_expected); \
			if (ps2n_next != ps2n_expected) \
				return ps2n_next; \
			PS2N_TIME(); \
		} \
	} while (0)

// The same at the branch that closes the loop, which goes back to its start
// when `back_` holds. If it does, and `ps2n_same` still holds, and this block
// too is the one the runtime knows, and no event is due, then this time
// round did nothing but count: every load was of plain memory or a read that
// changes nothing (readChangesNothing()), every store put back what memory
// held (PS2N_STORE_SAME), no event was handled on the way, and each block
// began where its label is. The next time round, which depends on nothing
// else, does the same with the count one step on, and so does every one
// after it until an event is due at the end of one of its blocks or the
// count comes to zero where a branch looks at it. Nothing else runs on the
// machine before that. So those times round are not run: `round_` cycles
// pass for each (the cycles of its blocks, each counted as a block is), and
// the count goes to where they leave it (`counted_`, with `ps2n_rounds` the
// times round; `most_`, how many the count allows before that branch turns,
// or all there are). They stop short of the time round in which an event
// comes due or the count runs out (waitLoopRounds()), which is run as any
// other: every event test is made at the block end and the cycle count at
// which PCSX2's recompiler, which runs them all, makes it, with the count it
// has there. Out of the loop, `ps2n_same` no longer holds: a block of the
// loop that is entered some other way finds it so.
#define PS2N_BLOCK_END_WAIT_BACK(acc_, eighths_, next_, back_, start_, slot_, round_, most_, counted_) \
	do \
	{ \
		const uint32_t ps2n_expected = (next_); \
		ps2n_cycle += ::ps2n::ee::blockCycles((acc_) + (eighths_)); \
		cpuRegs.cycle = ps2n_cycle; \
		(acc_) = 0; \
		if (::ps2n::ee::eventDueAt(ps2n_cycle)) [[unlikely]] \
		{ \
			const uint32_t ps2n_next = ::ps2n::ee::eventTest(ps2n_expected); \
			if (ps2n_next != ps2n_expected) \
				return ps2n_next; \
			PS2N_TIME(); \
		} \
		else if ((back_) && ps2n_same && ps2n_start == (start_) && (slot_) == ps2n_end) \
		{ \
			const uint64_t ps2n_rounds = ::ps2n::ee::waitLoopRounds(ps2n_cycle, (round_), (most_)); \
			if (ps2n_rounds) \
			{ \
				PS2N_TIME(); \
				counted_; \
			} \
		} \
		if (!(back_)) \
			ps2n_same = false; \
	} while (0)

// Before an instruction at which PCSX2's recompiler adds the cycles of the
// block so far to the cycle count (ps2n::r5900::flushesCycles). `eighths_`
// includes the instruction.
#define PS2N_FLUSH(acc_, eighths_) \
	do \
	{ \
		const uint32_t ps2n_eighths = (acc_) + (eighths_); \
		ps2n_cycle += ::ps2n::ee::blockCycles(ps2n_eighths); \
		cpuRegs.cycle = ps2n_cycle; \
		(acc_) = ::ps2n::ee::blockRemainder(ps2n_eighths); \
	} while (0)

// A call of a compiled function that is expected to return to `ret_`.
#define PS2N_CALL(fn_, target_, ret_) \
	do \
	{ \
		const uint32_t ps2n_pc = fn_(target_); \
		if (ps2n_pc != (ret_)) \
			return ps2n_pc; \
		PS2N_TIME(); \
	} while (0)

// A call whose target is only known at run time: the compiled function
// dispatch() last found there (callSites), or dispatch().
#define PS2N_CALL_DYNAMIC(target_, ret_) \
	do \
	{ \
		const uint32_t ps2n_target = (target_); \
		const ::ps2n::ee::CallSite& ps2n_site = ::ps2n::ee::callSites[(ps2n_target >> 2) & (::ps2n::ee::kCallSites - 1)]; \
		uint32_t ps2n_pc; \
		if (ps2n_site.pc == ps2n_target) [[likely]] \
			ps2n_pc = ps2n_site.fn(ps2n_target); \
		else \
			ps2n_pc = ::ps2n::ee::dispatch(ps2n_target); \
		if (ps2n_pc != (ret_)) \
			return ps2n_pc; \
		PS2N_TIME(); \
	} while (0)

// A jump to an entry of another compiled function.
#define PS2N_JUMP(fn_, target_) PS2N_MUSTTAIL return fn_(target_)

// BREAK, ERET, EI or a trap at `pc_`, which ends the block.
#define PS2N_SYSTEM(acc_, eighths_, pc_, code_) \
	do \
	{ \
		const uint32_t ps2n_pc = ::ps2n::ee::systemInstruction(pc_, code_, (acc_) + (eighths_)); \
		(acc_) = 0; \
		if (ps2n_pc != (pc_) + 4) \
			return ps2n_pc; \
		PS2N_TIME(); \
	} while (0)

// SYSCALL at `pc_`, which ends the block whether the call is made or not.
#define PS2N_SYSCALL(acc_, eighths_, pc_, code_) \
	do \
	{ \
		const uint32_t ps2n_pc = ::ps2n::ee::syscallInstruction(pc_, code_, ps2n_start, (acc_) + (eighths_)); \
		(acc_) = 0; \
		if (ps2n_pc != (pc_) + 4) \
			return ps2n_pc; \
		PS2N_TIME(); \
	} while (0)

// A COP2 instruction, LQC2 or SQC2 at `pc_`.
#define PS2N_COP2(acc_, eighths_, pc_) \
	do \
	{ \
		(acc_) = ::ps2n::ee::cop2Instruction(pc_, ps2n_start, (acc_) + (eighths_)); \
		PS2N_TIME(); \
	} while (0)

// Whether a COP2 instruction whose record says `ps2n_info` is the runtime's
// to carry out: its block has VU0 brought up to date first, and VU0 is
// running a micro program. Otherwise nothing is done about VU0 first
// (Cop2Prologue in runtime/ee_provider.cpp looks at the same bit before
// anything else), and compiled code goes on by itself: it adds the cycles of
// the block so far where the block says (PS2N_COP2_CYCLES), as
// cop2Instruction() does first, and carries the instruction out.
#define PS2N_COP2_ASKS() \
	((ps2n_info & ::ps2n::ee::kStepCop2Vu0First) != 0 && (VU0.VI[REG_VPU_STAT].UL & 1u) != 0)
#define PS2N_COP2_CYCLES(acc_, eighths_) \
	do \
	{ \
		if (ps2n_info & ::ps2n::ee::kStepFlush) \
		{ \
			const uint32_t ps2n_eighths = (acc_) + (eighths_); \
			ps2n_cycle += ::ps2n::ee::blockCycles(ps2n_eighths); \
			cpuRegs.cycle = ps2n_cycle; \
			(acc_) = ::ps2n::ee::blockRemainder(ps2n_eighths); \
		} \
		else \
		{ \
			(acc_) += (eighths_); \
		} \
	} while (0)

// A VU0 instruction at `pc_`: `call_`, a function of ps2n::ee::vu0
// (ps2n/ops_vu0.h) with the instruction's fields. Unless the runtime has
// something to do about VU0 first (PS2N_COP2_ASKS), compiled code carries it
// out itself; it touches no register of the EE's. PS2N_VU0_FLAGS, in
// `call_`: where the block lets its flags go.
#define PS2N_VU0_FLAGS ((ps2n_info >> 13) & 3u)
#define PS2N_VU0(acc_, eighths_, pc_, call_) \
	do \
	{ \
		const uint32_t ps2n_info = ::ps2n::ee::cop2Info(pc_, ps2n_start); \
		if (PS2N_COP2_ASKS()) [[unlikely]] \
		{ \
			(acc_) = ::ps2n::ee::cop2Instruction(pc_, ps2n_start, (acc_) + (eighths_)); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			PS2N_COP2_CYCLES(acc_, eighths_); \
			::ps2n::ee::vu0::call_; \
		} \
	} while (0)

// The same where the recompiler decided what PCSX2's recompiler decides of
// the instruction, `info_` (Cop2Decided): nothing is looked up, and the
// compiler drops what does not apply (the test whether VU0 is running, the
// adding of cycles, the flags that go nowhere). The runtime has compared its
// own record with `info_` before compiled code runs the block.
#define PS2N_VU0_DECIDED(acc_, eighths_, pc_, info_, call_) \
	do \
	{ \
		constexpr uint32_t ps2n_info = (info_); \
		if (PS2N_COP2_ASKS()) [[unlikely]] \
		{ \
			(acc_) = ::ps2n::ee::cop2Instruction(pc_, ps2n_start, (acc_) + (eighths_)); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			PS2N_COP2_CYCLES(acc_, eighths_); \
			::ps2n::ee::vu0::call_; \
		} \
	} while (0)

// VCALLMS or VCALLMSR at `pc_`, whose word is `code_`. PCSX2's recompiler
// adds the cycles of the block so far before either, in every block, and
// calls the interpreter's function (INTERPRETATE_COP2_FUNC in
// x86/microVU_Macro.inl); the runtime's record of the block says nothing
// else of them. The function starts a micro program on VU0 and touches no
// register of the EE's, so nothing is put back for it.
#define PS2N_VCALLMS(acc_, eighths_, pc_, code_) \
	do \
	{ \
		PS2N_FLUSH(acc_, eighths_); \
		::ps2n::ee::vcallms(pc_, code_); \
		PS2N_TIME(); \
	} while (0)

// A transfer between VU0's registers and the general registers or memory at
// `pc_` (QMFC2, QMTC2, LQC2, SQC2, and CFC2 and CTC2 but for the control
// registers whose writing does more than store): `move_`, which compiled
// code makes itself, unless the runtime has something to do about VU0
// first, as PS2N_VU0 decides. Then the runtime carries it out whole, as
// PS2N_COP2 does, with the changed registers put back first (`put_`) and the
// general register it writes taken from the core again afterwards (`get_`).
// The move is the runtime's (ps2n/ops_cop2.h): the locals of the general
// registers hold their bits 0 to 63, and bits 64 to 127 are always the
// core's (PS2N_GPR_HIGH).
#define PS2N_GPR_HIGH(n_) cpuRegs.GPR.r[n_].UD[1]
#define PS2N_COP2_MOVE(acc_, eighths_, pc_, put_, get_, move_) \
	do \
	{ \
		const uint32_t ps2n_info = ::ps2n::ee::cop2Info(pc_, ps2n_start); \
		if (PS2N_COP2_ASKS()) [[unlikely]] \
		{ \
			put_; \
			(acc_) = ::ps2n::ee::cop2Instruction(pc_, ps2n_start, (acc_) + (eighths_)); \
			PS2N_TIME(); \
			get_; \
		} \
		else \
		{ \
			PS2N_COP2_CYCLES(acc_, eighths_); \
			move_; \
		} \
	} while (0)
// The same where the recompiler decided `info_`, as PS2N_VU0_DECIDED.
#define PS2N_COP2_MOVE_DECIDED(acc_, eighths_, pc_, info_, put_, get_, move_) \
	do \
	{ \
		constexpr uint32_t ps2n_info = (info_); \
		if (PS2N_COP2_ASKS()) [[unlikely]] \
		{ \
			put_; \
			(acc_) = ::ps2n::ee::cop2Instruction(pc_, ps2n_start, (acc_) + (eighths_)); \
			PS2N_TIME(); \
			get_; \
		} \
		else \
		{ \
			PS2N_COP2_CYCLES(acc_, eighths_); \
			move_; \
		} \
	} while (0)

// LQC2 and SQC2 as `move_`: VU0's register `ft_` from or to the sixteen bytes
// at `addr_` with its low four bits cleared, through the address table; when
// that is not plain memory, as PS2N_LOAD and PS2N_STORE have it (`put_`, the
// runtime told, the core's function). A load into register 0 still reads a
// device's register.
#define PS2N_LQC2(ft_, addr_, pc_, put_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_) & ~15u; \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			put_; \
			::ps2n::ee::memoryFault(pc_, ps2n_start); \
			const r128 ps2n_q = vtlb_memRead128(ps2n_a); \
			if ((ft_) != 0) \
				r128_store(&VU0.VF[ft_], ps2n_q); \
			PS2N_TIME(); \
		} \
		else if ((ft_) != 0) \
		{ \
			__builtin_memcpy(&VU0.VF[ft_], reinterpret_cast<const void*>(ps2n_e.assumePtr(ps2n_a)), 16); \
		} \
	} while (0)
#define PS2N_SQC2(ft_, addr_, pc_, put_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_) & ~15u; \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			put_; \
			::ps2n::ee::memoryFault(pc_, ps2n_start); \
			vtlb_memWrite128(ps2n_a, r128_load(&VU0.VF[ft_])); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			__builtin_memcpy(reinterpret_cast<void*>(ps2n_e.assumePtr(ps2n_a)), &VU0.VF[ft_], 16); \
		} \
	} while (0)

// An instruction the core's interpreter function carries out, at `pc_`; the
// second form for one in a delay slot.
#define PS2N_DELEGATE(pc_, code_) \
	do \
	{ \
		::ps2n::ee::delegate(pc_, code_); \
		PS2N_TIME(); \
	} while (0)
#define PS2N_DELEGATE_IN_SLOT(pc_, code_) \
	do \
	{ \
		::ps2n::ee::delegateInDelaySlot(pc_, code_); \
		PS2N_TIME(); \
	} while (0)

// The load or store `op_` at `pc_`, carried out through register numbers, of
// the address in general register `base_` plus `offset_`. (The loads and
// stores of whole general registers, `lq` and `sq` among them, are not
// written this way: PS2N_LOAD, PS2N_STORE, PS2N_LQ and PS2N_SQ, below.) The
// runtime is told first when it is about to touch memory that is not
// plain. `op_` is written out on both sides so that on the
// plain side the compiler already has the answer to what kind of memory it
// is, and asks only once. The second form is for a load after which the
// block may end: `ends_` is set when it does.
#define PS2N_ACCESS(base_, offset_, pc_, op_) \
	do \
	{ \
		if (::ps2n::ee::notPlainMemory(::ps2n::ee::ru32(base_) + static_cast<uint32_t>(offset_))) [[unlikely]] \
		{ \
			::ps2n::ee::memoryFault(pc_, ps2n_start); \
			op_; \
			PS2N_TIME(); \
		} \
		else \
		{ \
			op_; \
		} \
	} while (0)
#define PS2N_ACCESS_ENDS(ends_, base_, offset_, pc_, op_) \
	do \
	{ \
		if (::ps2n::ee::notPlainMemory(::ps2n::ee::ru32(base_) + static_cast<uint32_t>(offset_))) [[unlikely]] \
		{ \
			(ends_) = ::ps2n::ee::memoryFault(pc_, ps2n_start); \
			op_; \
			PS2N_TIME(); \
		} \
		else \
		{ \
			op_; \
		} \
	} while (0)

// ---- registers in local variables ---------------------------------------------
// A generated function keeps the registers it works on in local variables,
// which the C++ compiler can keep in host registers: nothing else can reach
// them, so a store into the console's memory does not make it read them
// again. The general registers are `g1` to `g31`, bits 0-63 of each; the
// FPU's are `f0` to `f31` and, for its accumulator, `facc`, each a
// register's 32 bits in the lowest lane of a host SSE register (val::Fpr in
// ops_fpu.h), where the FPU's instructions take them from and leave them. The
// generator knows at every point which locals hold a register's value and
// which of those differ from the core's copy. It puts the changed ones back
// (PS2N_PUT, PS2N_PUT_F, PS2N_PUT_ACC) before anything outside the function
// can look at a register or change one: the end of a block (an event test
// may follow), a call, an instruction carried out through register numbers.
// It takes a register (PS2N_GET, PS2N_GET_F, PS2N_GET_ACC) when the local
// does not hold it. After a call of another function, which may change any
// register, the locals hold nothing. At a label they hold what every way
// into it holds, and none of it changed: each way in brings them to that
// first, and an entry from outside the function (`E_` and the label's
// address) takes it from the core.
#define PS2N_GPR(n_) cpuRegs.GPR.r[n_].UD[0]
#define PS2N_GET(n_) g##n_ = PS2N_GPR(n_)
#define PS2N_PUT(n_) PS2N_GPR(n_) = g##n_
#define PS2N_GET_F(n_) f##n_ = ::ps2n::ee::ops::fpu::fromBits(fpuRegs.fpr[n_].UL)
#define PS2N_PUT_F(n_) ::ps2n::ee::ops::fpu::store(&fpuRegs.fpr[n_].UL, f##n_)
#define PS2N_GET_ACC() facc = ::ps2n::ee::ops::fpu::fromBits(fpuRegs.ACC.UL)
#define PS2N_PUT_ACC() ::ps2n::ee::ops::fpu::store(&fpuRegs.ACC.UL, facc)

namespace ps2n::ee
{
	// Whether `address` is anything other than plain memory: a device's
	// registers, or nothing at all.
	inline bool notPlainMemory(uint32_t address)
	{
		return vtlb_private::vtlbdata.vmap[address >> vtlb_private::VTLB_PAGE_BITS].isHandler(address);
	}

	// The address table of the core, for a function to keep the address of
	// (`ps2n_vmap`). The table's entries change as the kernel maps memory;
	// where the table is does not, for as long as the machine exists.
	inline const vtlb_private::VTLBVirtual* addressTable()
	{
		return vtlb_private::vtlbdata.vmap;
	}

	// A load from, and a store to, plain memory through its table entry.
	template <typename T>
	inline T plainRead(const vtlb_private::VTLBVirtual entry, uint32_t address)
	{
		T value;
		__builtin_memcpy(&value, reinterpret_cast<const void*>(entry.assumePtr(address)), sizeof(T));
		return value;
	}
	template <typename T>
	inline void plainWrite(const vtlb_private::VTLBVirtual entry, uint32_t address, T value)
	{
		__builtin_memcpy(reinterpret_cast<void*>(entry.assumePtr(address)), &value, sizeof(T));
	}
} // namespace ps2n::ee


// A value read from memory as an `as_` (int8_t for LB, uint8_t for LBU, and
// so on), widened to a general register.
#define PS2N_WIDEN(as_, value_) static_cast<uint64_t>(static_cast<int64_t>(static_cast<as_>(value_)))

// A load at `pc_` into the local `dst_`: a `T_` (mem8_t to mem64_t) read at
// `addr_` and widened as an `as_`. The address table is looked at once. When
// the address is not plain memory, the runtime makes the read (slowRead): it
// is told, and the core's own function does it. `slow_` comes first on that
// way: nothing, or in a loop that may reach a fixed point, and in one the
// program only waits in, what notes whether this time round is still one
// that changed nothing (PS2N_BLOCK_END_FIXED, PS2N_BLOCK_END_WAIT_BACK): it
// may name the address, which the macro holds in `ps2n_a`
// (readChangesNothing()).
//
// The registers the function holds in locals stay there on that way, changed
// or not: nothing on it reads the EE's registers. The runtime looks at its
// record of blocks, and the core's function for a device's register at that
// device; it raises no exception, as PS2Native's provider is not PCSX2's
// interpreter (vtlb_Miss in pcsx2/vtlb.cpp). PCSX2's recompiler does the
// same: before such a call it writes back only the registers it holds in
// host registers that the call may overwrite (iFlushCall(FLUSH_FULLVTLB) in
// x86/ix86-32/recVTLB.cpp), so the core's functions there never see the
// EE's registers whole either. Putting them back made each load and store's
// rarely taken way most of its code (game log, "G10").
//
// PS2N_LOAD_ENDS is for a load after which the block may end: `ends_` is set
// when it does. PS2N_LOAD_F is a load of 32 bits into the local of an FPU
// register, which takes them into its SSE register directly.
#define PS2N_LOAD(dst_, as_, T_, addr_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_); \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			(dst_) = PS2N_WIDEN(as_, ::ps2n::ee::slowRead<T_>(ps2n_a, pc_, ps2n_start)); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			(dst_) = PS2N_WIDEN(as_, ::ps2n::ee::plainRead<T_>(ps2n_e, ps2n_a)); \
		} \
	} while (0)
#define PS2N_LOAD_ENDS(ends_, dst_, as_, T_, addr_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_); \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			(dst_) = PS2N_WIDEN(as_, ::ps2n::ee::slowReadEnds<T_>(ps2n_a, pc_, ps2n_start, &(ends_))); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			(dst_) = PS2N_WIDEN(as_, ::ps2n::ee::plainRead<T_>(ps2n_e, ps2n_a)); \
		} \
	} while (0)
#define PS2N_LOAD_F(dst_, addr_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_); \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			(dst_) = ::ps2n::ee::ops::fpu::fromBits(::ps2n::ee::slowRead<mem32_t>(ps2n_a, pc_, ps2n_start)); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			(dst_) = ::ps2n::ee::ops::fpu::fromBits(::ps2n::ee::plainRead<mem32_t>(ps2n_e, ps2n_a)); \
		} \
	} while (0)

// A store at `pc_` of the low bits of `value_` as a `T_` at `addr_`, in the
// same way (slowWrite). PS2N_STORE_F stores the 32 bits of an FPU register's
// local, from its SSE register directly.
#define PS2N_STORE(T_, addr_, value_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_); \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			::ps2n::ee::slowWrite<T_>(ps2n_a, static_cast<T_>(value_), pc_, ps2n_start); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			::ps2n::ee::plainWrite<T_>(ps2n_e, ps2n_a, static_cast<T_>(value_)); \
		} \
	} while (0)
#define PS2N_STORE_F(addr_, value_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_); \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			::ps2n::ee::slowWrite<mem32_t>(ps2n_a, ::ps2n::ee::ops::fpu::toBits(value_), pc_, ps2n_start); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			::ps2n::ee::ops::fpu::store(reinterpret_cast<uint32_t*>(ps2n_e.assumePtr(ps2n_a)), (value_)); \
		} \
	} while (0)

// The same in a loop that may reach a fixed point (PS2N_BLOCK_END_FIXED): a
// store of a value other than the one memory holds, or to memory that is not
// plain, keeps this time round from being one that changed nothing.
#define PS2N_STORE_SAME(T_, addr_, value_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_); \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			ps2n_same = false; \
			::ps2n::ee::slowWrite<T_>(ps2n_a, static_cast<T_>(value_), pc_, ps2n_start); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			const T_ ps2n_v = static_cast<T_>(value_); \
			ps2n_same &= ::ps2n::ee::plainRead<T_>(ps2n_e, ps2n_a) == ps2n_v; \
			::ps2n::ee::plainWrite<T_>(ps2n_e, ps2n_a, ps2n_v); \
		} \
	} while (0)

// LQ and SQ at `pc_`: the sixteen bytes at `addr_` with its low four bits
// cleared, and general register `n_`, in the same way (slowRead128,
// slowWrite128). A general register's local holds its bits 0 to 63, and the
// core bits 64 to 127 (PS2N_GPR_HIGH), as for the COP2 transfers.
//
// PS2N_LQ writes all sixteen bytes to the core at once, and `low_`, the
// register's local, takes bits 0 to 63 unchanged from what the core has: an
// instruction that reads the register whole from the core next, as the
// parallel instructions do, finds it in one store. (Written half to the core
// and half to the local, the two halves met in the core only when the local
// was put back, and a read of sixteen bytes over two stores of eight waits
// until both have left the processor.) A load into register 0 still reads,
// into `ps2n_unused`: a device's register can have effects.
//
// PS2N_SQ stores the register's local with bits 64 to 127 from the core, for
// a local that holds bits 0 to 63 changed; PS2N_SQ_CORE the sixteen bytes the
// core has, for one that holds nothing changed.
#define PS2N_LQ(low_, n_, addr_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_) & ~15u; \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		r128 ps2n_q; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			ps2n_q = ::ps2n::ee::slowRead128(ps2n_a, pc_, ps2n_start); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			ps2n_q = _mm_loadu_si128(reinterpret_cast<const __m128i*>(ps2n_e.assumePtr(ps2n_a))); \
		} \
		if ((n_) != 0) \
			r128_store_unaligned(&cpuRegs.GPR.r[n_], ps2n_q); \
		(low_) = r128_to_u64(ps2n_q); \
	} while (0)
#define PS2N_SQ(low_, n_, addr_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_) & ~15u; \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		const uint64_t ps2n_low = (low_); \
		const uint64_t ps2n_high = (n_) != 0 ? PS2N_GPR_HIGH(n_) : uint64_t{0}; \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			::ps2n::ee::slowWrite128(ps2n_a, _mm_set_epi64x(static_cast<int64_t>(ps2n_high), static_cast<int64_t>(ps2n_low)), pc_, ps2n_start); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			::ps2n::ee::plainWrite<mem64_t>(ps2n_e, ps2n_a, ps2n_low); \
			::ps2n::ee::plainWrite<mem64_t>(ps2n_e, ps2n_a + 8, ps2n_high); \
		} \
	} while (0)
#define PS2N_SQ_CORE(n_, addr_, pc_, slow_) \
	do \
	{ \
		const uint32_t ps2n_a = (addr_) & ~15u; \
		const vtlb_private::VTLBVirtual ps2n_e = ps2n_vmap[ps2n_a >> vtlb_private::VTLB_PAGE_BITS]; \
		const r128 ps2n_q = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&cpuRegs.GPR.r[n_])); \
		if (ps2n_e.isHandler(ps2n_a)) [[unlikely]] \
		{ \
			slow_; \
			::ps2n::ee::slowWrite128(ps2n_a, ps2n_q, pc_, ps2n_start); \
			PS2N_TIME(); \
		} \
		else \
		{ \
			_mm_storeu_si128(reinterpret_cast<__m128i*>(ps2n_e.assumePtr(ps2n_a)), ps2n_q); \
		} \
	} while (0)
