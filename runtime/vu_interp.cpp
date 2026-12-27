// SPDX-License-Identifier: GPL-3.0-or-later
//
// See vu_interp.h. The names in the comments are microVU's (PCSX2 v2.9.198,
// pcsx2/x86/microVU*.{cpp,h,inl}, Copyright 2002-2026 PCSX2 Dev Team,
// GPL-3.0+), so that each piece can be read beside the code it follows.

#include "vu_interp.h"

#include "ps2n/ops_vu0.h"
#include "ps2n/vu_mvu.h"
#include "ps2n/vu_ops.h"
#include "ps2n/vu_plan.h"
#include "ps2n/vu_recomp.h"

#include "pcsx2/PrecompiledHeader.h"

#include "pcsx2/Common.h"
#include "pcsx2/Config.h"
#include "pcsx2/Dmac.h"
#include "pcsx2/MTVU.h"
#include "pcsx2/VU.h"
#include "pcsx2/VUmicro.h"

#include <algorithm>
#include <atomic>
#include <array>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <smmintrin.h>

namespace x86Emitter
{
extern bool use_avx; // PCSX2's emitter (common/emitter/x86types.h)
}

// PCSX2's own functions for an XGKICK, in microVU (microVU_Lower.inl).
void mVU_XGKICK_(u32 addr);
void _vuXGKICKTransfermVU(bool flush);

namespace ps2n::vu {

namespace {

// Set by PCSX2's VU thread, where VU1 has told the CPU thread something a
// program can wait for, and taken back by the CPU thread (TakeTold). It has a
// cache line of its own: the CPU thread reads it at every event test, and would
// wait for the line each time the other thread had written to a neighbour.
struct alignas(64)
{
	std::atomic<bool> it{false};
} s_told;

// After a packet of VU1's: whether it held a SIGNAL, FINISH or LABEL. On the VU
// thread PCSX2 leaves the CPU thread a mark of one (Gif_HandlerAD_MTVU). The
// CPU thread takes the mark away in its next event test and can be deep in one
// just then, asleep at the end of a frame: so it is noted here, by the thread
// that left it. (Where the CPU thread is awake, and has taken the mark before a
// long packet ends, it may have seen it itself: Vu1Marked() in ee_provider.cpp.)
void NoteTold()
{
	if (THREAD_VU1 && (vu1Thread.mtvuInterrupts.load(std::memory_order_relaxed) & ~static_cast<u32>(VU_Thread::InterruptFlagVUEBit)) &&
		!s_told.it.load(std::memory_order_relaxed)) [[unlikely]]
		s_told.it.store(true, std::memory_order_relaxed);
}

} // namespace

bool TakeTold()
{
	if (!s_told.it.load(std::memory_order_relaxed)) [[likely]]
		return false;
	s_told.it.store(false, std::memory_order_relaxed);
	return true;
}

void Xgkick(uint32_t address)
{
	mVU_XGKICK_(address);
	NoteTold();
}

// With the XGKICK game fix: the transfer on its way (step::XgkickSync).
void XgkickTransfer(uint32_t flush)
{
	_vuXGKICKTransfermVU(flush != 0);
	NoteTold();
}

// mVUwaitMTVU, which microVU's code calls where THREAD_VU1.
void WaitForVu1()
{
	if (THREAD_VU1)
		vu1Thread.WaitVU();
}

namespace {

// VU1 carried out on PCSX2's VU thread (its "MTVU": docs/adr/0051). The
// thread, the queue the main thread fills for it and the main thread's waits
// are PCSX2's core. What is different here then is what is different in
// microVU's code where it has THREAD_VU1: the end of a program is told to the
// main thread, which alone writes VU0's status register (mVUEBit, mVUTBit;
// VU_Thread::Get_MTVUChanges); TOP, ITOP and FBRST are the thread's own
// copies; the control register is always set; and the EE's cycles are left
// alone.
bool OnVuThread(bool vu1)
{
	return vu1 && THREAD_VU1;
}

using mvu::Block;
using mvu::OpInfo;
using mvu::PipeState;

namespace d = ps2n::ee::vu0::detail;

// ---- plans (ps2n/vu_plan.h) -----------------------------------------------------------------

// A plan's steps as the interpreter carries them out (docs/adr/0080): for each
// step the function of the runtime's own for its kind (IStepFns below), with
// its operands. Each of those functions carries its step out and then goes on
// to the next step's itself, in the place of returning, so that where the
// processor foresees which step comes next is the step before it, and not one
// place for every step (Exec's loop). Made from the plan when the plan is
// made; the plan's steps and its key are untouched, and this is never written
// down or compared: it is the interpreter's alone.
struct IStep;
// 0, or 1 + which of the block's T bits ended the program, as Exec.
using IStepFn = uint32_t(PS2N_VU_CC*)(step::Mem& a, const IStep* s);
struct IStep
{
	IStepFn fn;
	// The step's operands; for two steps carried out by one function (IStepPairs),
	// the first's and then the second's.
	uint32_t o[8];
};

struct ShadowBlock;

// A plan, kept once however many blocks of the record have it: its steps,
// the compiled function a build has for it, if any, and how often it ran.
struct PlanRecord
{
	PlanKey key;
	std::vector<Step> steps;
	std::vector<IStep> isteps; // the same, as the interpreter carries them out
	BlockFn fn = nullptr; // compiled ahead of time; null: the steps are interpreted
	// Whether it has one, for TakeNew() on the CPU thread, which may not read
	// `fn` itself while the other thread gives VU1's plans theirs (Bring).
	std::atomic<bool> has_fn{false};
	// How often its steps were interpreted. Counted by the thread that carries
	// the unit out alone; TakeNew(), on the CPU thread, only asks whether it is
	// zero, whatever the other thread does meanwhile (Ran()).
	std::atomic<uint64_t> runs{0};
	// Where it was first met and what its pairs were then, for a capture.
	uint32_t at = 0;
	std::vector<uint64_t> words;
	bool captured = false; // written to the capture file already
	bool taken = false; // given by TakeNew(), or compiled without it (TakeCompiled): the CPU thread's
	uint32_t xyz = 0; // of its IStep form's steps, those carried out by the function made for x, y and z (ForXyz)
	// The blocks of the record that have it (PlanBlock), for AddImages(): they
	// take its compiled function when a module brings one while the machine
	// runs. Emptied with the record of programs (ResetVu).
	std::vector<ShadowBlock*> blocks;
};

// `plan`'s steps were interpreted `times` more: one thread counts, so nothing
// is locked.
inline void Ran(PlanRecord& plan, uint64_t times)
{
	plan.runs.store(plan.runs.load(std::memory_order_relaxed) + times, std::memory_order_relaxed);
}

struct PlanKeyHash
{
	size_t operator()(const PlanKey& k) const { return static_cast<size_t>(k.a ^ (k.b * 0x9E3779B97F4A7C15ull)); }
};

constexpr uint32_t kIbit = 1u << 31;
constexpr uint32_t kEbit = 1u << 30;

// ---- the record of programs and blocks (microVU.cpp, microVU.h) ---------------------------

struct Range // microRange
{
	int32_t start;
	int32_t end;
};

struct Program;
struct ShadowBlock;

struct JumpCacheEntry // microJumpCache
{
	Program* prog = nullptr;
	ShadowBlock* block = nullptr;
};

// How a block's code ends: what mVUcompile's second pass generates last.
enum class Exit : uint8_t
{
	EBit, // mVUendProgram(isEbit 1): the program ends
	MBit, // VU0 stops after a pair with the M bit, its state kept for the next run
	Branch, // B, BAL (normBranch)
	BranchEBit, // B, BAL with the E bit: the program ends at the target
	CondBranch, // IBEQ ... (condBranch)
	CondBranchEBit, // a conditional branch with the E bit
	Jump, // JR, JALR (normJump, normJumpCompile)
	JumpEBit, // JR, JALR with the E bit
	EvilJump, // a block of one pair after a branch in a delay slot: on to that branch's target
	EvilJumpEBit, // the same pair with the E bit
	Unsupported, // something not carried out yet
};

// What an end of a program decided when it was compiled (mVUendProgram's
// mVUincCycles(100)): which Q and P instances are the registers', and
// whether a division's flags or an XGKICK are still to come.
struct EndInfo
{
	int qInst = 0;
	int pInst = 0;
	bool doDivFlag = false;
	bool doXGKICK = false;
};

// A pair with the T bit (mVUDoTBit): if the T bit is enabled in FBRST, the
// program ends after it, raising the VU's interrupt.
struct TBitEnd
{
	uint32_t pair = 0; // its index in the block
	uint32_t tpc = 0; // where the program would go on
	EndInfo end;
};

// A loop of one block or two that changes nothing but the count of cycles: it
// tests a VI register, or two against each other, and goes round until they
// are something else, which only the EE can bring about, between two runs. A
// program that streams what the EE gives it register by register waits so for
// every piece, and the EE's code brings it up to date at every transfer.
// Looked for where a run stops before one of its blocks (LookForWait), and
// from then on the rest of a run that comes to it passes at once (WaitBlock,
// Runner::Wait).
struct WaitLoop
{
	// What is tested: the low halves of VI[a], where `mask` has them, and
	// VI[b], exclusive or. The mask is 0 where one register is tested against
	// zero.
	struct Tested
	{
		uint8_t a = 0, b = 0;
		uint16_t mask = 0;
	};

	const ShadowBlock* other = nullptr; // the loop's other block, or the one block itself; null: the block is of no such loop
	uint32_t cycles = 0, blocks = 0, pairs = 0; // of one time round
	Tested tested;
	uint8_t stays = 0; // the values the program stays in the loop with: 1 zero, 2 below zero, 4 above
	bool looked = false; // looked for already
};

// microBlock, with what the second pass decided. It begins with what the
// block's code is given of it (Link in ps2n/vu_recomp.h, filled in by
// FinishBlock): the rest is for compiling it and the blocks after it, and for
// the provider when the program stops there.
struct ShadowBlock : Link
{
	ShadowBlock()
		: Link{}
	{
	}

	bool stop = true; // the run stops at it: it holds something not carried out
	// Its plan's last step, Leave, for the interpreter: how the program goes
	// on from it, the opcode of the conditional branch it ends with, what its
	// link does first.
	uint8_t leave = 0;
	uint8_t condOp = 0;
	uint32_t setup = 0;
	// The instances the flag registers take when the program stops at this
	// block ([0]) or ends in it ([1]): status, MAC, clip (getLastFlagInst).
	uint8_t lastInst[2][3] = {};
	WaitLoop wait; // the loop it is of, where a program only waits in it

	PipeState pState; // the state it was compiled for
	PipeState pStateEnd; // the state at its end, for an indirect jump
	Program* prog = nullptr; // the program it is of
	Block a; // the first pass
	Exit exit = Exit::EBit;
	uint32_t exitPC = 0; // TPC when the program ends here
	uint32_t target = 0; // the branch's target
	uint32_t notTakenPC = 0;
	ShadowBlock* taken = nullptr;
	ShadowBlock* notTaken = nullptr;
	int linkP = 0, linkQ = 0; // mVU.p, mVU.q where the block links on (shufflePQ)
	EndInfo end; // at an end with the E bit
	std::vector<TBitEnd> tBits;
	std::unique_ptr<JumpCacheEntry[]> jumpCache;
	std::string unsupported;
	std::vector<int8_t> preload; // what mvuPreloadRegisters loads (PreloadOf): VI n, or 16 + VF n
	PlanRecord* plan = nullptr; // how its pairs are carried out (null with `unsupported`)
};

class BlockManager // microBlockManager
{
public:
	ShadowBlock* search(const PipeState& s, bool flagHack)
	{
		if (s.needExactMatch)
		{
			for (size_t i = 0; i < fBlockList_.size(); i++)
			{
				if (fBlockList_[i]->pState == s)
				{
					ShadowBlock* b = fBlockList_[i];
					if (i != 0)
					{
						fBlockList_.erase(fBlockList_.begin() + static_cast<std::ptrdiff_t>(i));
						fBlockList_.insert(fBlockList_.begin(), b);
					}
					return b;
				}
			}
		}
		else
		{
			const uint64_t quick = s.quick64();
			for (const Ref& ref : quickLookup_)
			{
				if (flagHack)
				{
					if ((ref.quick & ~0x3002ull) != (quick & ~0x3002ull))
						continue;
				}
				else if (ref.quick != quick)
				{
					continue;
				}
				return ref.block;
			}
		}
		return nullptr;
	}

	ShadowBlock* add(const PipeState& s, bool flagHack)
	{
		if (ShadowBlock* found = search(s, flagHack))
			return found;
		blocks_.push_back(std::make_unique<ShadowBlock>());
		ShadowBlock* b = blocks_.back().get();
		b->pState = s;
		if (s.needExactMatch)
			fBlockList_.push_back(b);
		quickLookup_.push_back({b, s.quick64()});
		return b;
	}

	template <class F>
	void forEach(F&& f)
	{
		for (const std::unique_ptr<ShadowBlock>& b : blocks_)
			f(*b);
	}

private:
	struct Ref
	{
		ShadowBlock* block;
		uint64_t quick;
	};
	std::vector<ShadowBlock*> fBlockList_;
	std::vector<Ref> quickLookup_;
	std::vector<std::unique_ptr<ShadowBlock>> blocks_;
};

struct Program // microProgram
{
	int idx = 0;
	std::deque<Range> ranges;
	std::vector<uint8_t> data; // micro memory as compiled, where its ranges are
	uint32_t startPC = 0; // pair index
	std::vector<std::unique_ptr<BlockManager>> block; // per pair
};

// ---- one VU: microVU's struct, its program manager and its run-time variables ---------------

struct Vu
{
	int index = 0;
	uint32_t memSize = 0; // micro memory, bytes
	VURegs* R = nullptr;

	// microProgManager
	std::vector<std::deque<Program*>> prog; // per pair: the programs started there, most recently found first
	// What the last search at a start address found (microProgramQuick).
	// microVU clears all of them at every write into micro memory; here each
	// says which time round it is of (quickGen), and one of an earlier time
	// round counts as cleared (QuickAt). `last` and `foundAt` outlive that:
	// the program found there last, and the number of the last write into
	// micro memory before it was found (SearchProg).
	struct Quick
	{
		BlockManager* block = nullptr;
		Program* prog = nullptr;
		uint64_t gen = 0;
		Program* last = nullptr;
		uint64_t foundAt = 0;
	};
	std::vector<Quick> quick;
	uint64_t quickGen = 1;
	// The writes into micro memory, counted, and for each chunk of micro memory
	// (kWriteChunk bytes) the number of the last write into it.
	uint64_t writeGen = 0;
	std::vector<uint64_t> chunkWrite;
	Program* cur = nullptr;
	int cleared = 1;
	int isSame = -1;
	int total = 0;
	// mVU.prog.lpState, the state the next run goes on from: where it is kept,
	// in the block the last run stopped at, or here for one made for a block
	// being compiled.
	const PipeState* lpState = &kNoState;
	PipeState ownState;
	static constexpr PipeState kNoState{};
	// The block before which the last run stopped for its cycles (null where it
	// ended otherwise), the start address of its program, and the time round
	// (quickGen) that was in. Of a run that goes on from there, with nothing
	// written into micro memory since, SearchProg's quick path finds this block
	// again: the program is the one at that start address, the block is of it,
	// and of those of its manager it is the first whose state fits its own,
	// since it was only made where none did (BlockManager::add). That holds for
	// as long as blocks are compared one way: not once the flag hack's setting
	// has changed among them, which only the self-test does (ReadSettings).
	const ShadowBlock* paused = nullptr;
	uint32_t pausedPair = 0;
	uint64_t pausedGen = 0;
	bool comparedBothWays = false;
	// What SearchProg found for the start of a run (Runner::Run): the program
	// at the start address and its block at `startPC` for a state that needs no
	// exact match, `quick` the part of the state its block manager's search
	// compares. While nothing has been written into micro memory since
	// (quickGen), a run from the same start, address and state would find the
	// same by SearchProg's quick path: the program found there last, and the
	// first block of the manager's list, which is only added to, whose state
	// fits. gen 0: none (quickGen begins at 1).
	struct StartMemo
	{
		uint64_t gen = 0;
		uint64_t quick = 0;
		uint32_t startPair = 0;
		uint32_t startPC = 0;
		bool flagHack = false;
		Program* prog = nullptr;
		ShadowBlock* block = nullptr;
	};
	StartMemo startMemo;
	std::vector<std::unique_ptr<Program>> owned;
	mvu::InfoArray infos;
	mvu::Settings settings;
	// The settings a plan is made with, beside those: the VU clamp mode and
	// the game fixes that change what an instruction gives.
	d::Clamp clamp = {false, false, false};
	bool overflowHack = false; // Gamefixes.VUOverflowHack
	bool addSubHack = false; // Gamefixes.VuAddSubHack

	// microVU's variables, and what it keeps in host registers while it runs
	// (ps2n/vu_ops.h).
	Ctx c;
	uint32_t totalCycles = 0;
	int32_t cycles = 0;

	// The plans of the blocks met, each once, by their keys. A plan is not
	// thrown away with the record: the same code comes back.
	std::unordered_map<PlanKey, std::unique_ptr<PlanRecord>, PlanKeyHash> plans;

	InterpreterStats stats;
	std::string unsupported;
	// For whoever asks from another thread than the one that carries this VU
	// out, as the host does while VU1 is on PCSX2's VU thread (Work,
	// Unsupported): the blocks carried out and those interpreted as they
	// stood at the end of the last run, and whether `unsupported`, which is
	// written once, has been written.
	std::atomic<uint64_t> shownBlocks{0};
	std::atomic<uint64_t> shownInterpreted{0};
	std::atomic<bool> stopped{false};
	std::FILE* log = nullptr;
};

Vu s_vu[2];

// The compiled blocks the host was linked with, by their plans' keys, and
// whether they are used.
std::unordered_map<PlanKey, BlockFn, PlanKeyHash> s_compiled[2];
bool s_useCompiled = true;

// What the CPU thread and the thread that carries VU1 out hand each other while
// a game compiles beside itself (docs/adr/0102), so that neither waits for the
// other: PCSX2's VU thread, where the game has one, is at work for most of a
// frame, and on a computer that is behind for all of it.
//  - `s_made`: the plans made since TakeNew() last asked, each as its record
//    is made (PlanBlock), by whichever thread carries the unit out. A record
//    stays where it is for as long as the program runs.
//  - `s_brought`: the compiled functions for VU1's plans that AddImages() was
//    given: taken where a run of VU1 next begins (Provider::Execute), by the
//    thread that carries it out, whose VU1's records, blocks and s_compiled[1]
//    are while the machine runs.
std::mutex s_hand_mutex;
std::vector<PlanRecord*> s_made[2];
std::vector<std::pair<PlanKey, BlockFn>> s_brought;
std::atomic<bool> s_any_brought{false};
// How many plans each unit has made (PlansMade), counted beside the records:
// asked on the CPU thread while VU1's thread may be making one.
std::atomic<uint64_t> s_plans_made[2];
// The CPU thread's: the plans made and not given by TakeNew() yet.
std::vector<PlanRecord*> s_untaken[2];
void TakeBrought();

constexpr uint32_t kWriteChunk = 128; // sixteen pairs

void ReadSettings(Vu& V);

void ResetVu(Vu& V) // mVUreset
{
	V.R = V.index ? &VU1 : &VU0;
	V.memSize = V.index ? 0x4000 : 0x1000;
	const uint32_t pairs = V.memSize / 8;
	V.prog.assign(pairs, {});
	V.quick.assign(pairs, {});
	V.writeGen = 0;
	V.chunkWrite.assign(V.memSize / kWriteChunk, 0);
	V.owned.clear();
	for (auto& [key, record] : V.plans)
		record->blocks.clear();
	V.cur = nullptr;
	V.cleared = 1;
	V.isSame = -1;
	V.total = 0;
	V.lpState = &Vu::kNoState;
	V.paused = nullptr;
	V.comparedBothWays = false;
	V.R->nextBlockCycles = 0;
	V.infos.info.assign(pairs, OpInfo{});
	V.c.R = V.R;
	V.c.micro = reinterpret_cast<const uint32_t*>(V.R->Micro);
	V.c.memMask = V.memSize - 8;
	V.c.index = static_cast<uint32_t>(V.index);
	V.startMemo = {};
	// The settings a plan is made with, read when they can have changed: the
	// core resets both VUs' providers whenever a setting of the CPUs, a game
	// fix or a speed hack changes; and when a block is compiled (CompileBlock),
	// for the self-test, which changes them between its programs itself.
	ReadSettings(V);
}

void ClearVu(Vu& V) // mVUclear
{
	if (!V.cleared)
	{
		V.cleared = 1;
		V.lpState = &Vu::kNoState;
		V.quickGen++; // every quick reference cleared
	}
}

// The quick reference of a start address, cleared if it is from before the
// last write into micro memory.
Vu::Quick& QuickAt(Vu& V, uint32_t pair)
{
	Vu::Quick& q = V.quick[pair];
	if (q.gen != V.quickGen) [[unlikely]]
	{
		q.block = nullptr;
		q.prog = nullptr;
		q.gen = V.quickGen;
	}
	return q;
}

const uint8_t* Micro(const Vu& V) { return V.R->Micro; }
const uint32_t* MicroWords(const Vu& V) { return reinterpret_cast<const uint32_t*>(V.R->Micro); }

void CacheProg(Vu& V, Program& prog) // mVUcacheProg
{
	const Range& r = V.cur->ranges.front();
	if (r.end > r.start)
		std::memcpy(prog.data.data() + r.start, Micro(V) + r.start, static_cast<size_t>(r.end - r.start));
}

// mVUsetupRange
void SetupRange(Vu& V, int32_t pc, bool isStartPC)
{
	std::deque<Range>& ranges = V.cur->ranges;
	const int32_t memSize = static_cast<int32_t>(V.memSize);
	if (pc > memSize)
		return;
	const int32_t curPC = (!isStartPC && !ranges.empty() && ranges.front().start > pc && pc == 0) ? memSize : pc;
	if (isStartPC)
	{
		for (auto it = ranges.begin(); it != ranges.end(); ++it)
		{
			if (curPC >= it->start && curPC <= it->end && it->start != it->end)
			{
				const Range r = *it;
				ranges.erase(it);
				ranges.push_front(r);
				return;
			}
		}
		ranges.push_front({curPC, -1});
		return;
	}
	if (ranges.front().end >= curPC)
		return;
	Range& front = ranges.front();
	if (front.start <= curPC)
	{
		front.end = curPC;
		int32_t rStart = front.start;
		int32_t rEnd = front.end;
		for (auto it = ranges.begin() + 1; it != ranges.end();)
		{
			if ((it->start >= rStart && it->start <= rEnd) || (it->end >= rStart && it->end <= rEnd))
			{
				ranges.front().start = rStart = std::min(it->start, rStart);
				ranges.front().end = rEnd = std::max(it->end, rEnd);
				it = ranges.erase(it);
			}
			else
			{
				++it;
			}
		}
	}
	else
	{
		front.end = memSize;
		ranges.push_front({0, curPC});
	}
	CacheProg(V, *V.cur);
}

class Ranges final : public mvu::RangeSink
{
public:
	explicit Ranges(Vu& V)
		: V_(V)
	{
	}
	void setupRange(int32_t pc, bool isStartPC) override { SetupRange(V_, pc, isStartPC); }

private:
	Vu& V_;
};

// Whether nothing was written, after the write numbered `since`, into the
// micro memory the program was compiled from, by chunks.
bool Unwritten(const Vu& V, const Program& prog, uint64_t since)
{
	for (const Range& r : prog.ranges)
	{
		if (r.end < r.start)
			return false; // a range left open
		if (r.end == r.start)
			continue;
		const size_t last = std::min(static_cast<size_t>(r.end - 1) / kWriteChunk, V.chunkWrite.size() - 1);
		for (size_t chunk = static_cast<size_t>(r.start) / kWriteChunk; chunk <= last; chunk++)
		{
			if (V.chunkWrite[chunk] > since)
				return false;
		}
	}
	return true;
}

bool CmpProg(Vu& V, Program& prog) // mVUcmpProg
{
	for (const Range& r : prog.ranges)
	{
		if (r.end < r.start)
			return false; // a range left open; microVU would read past it
		if (std::memcmp(prog.data.data() + r.start, Micro(V) + r.start, static_cast<size_t>(r.end - r.start)) != 0)
			return false;
	}
	V.cleared = 0;
	V.cur = &prog;
	V.isSame = -1;
	return true;
}

Program* CreateProg(Vu& V, uint32_t startPC) // mVUcreateProg; startPC: pair index
{
	auto prog = std::make_unique<Program>();
	prog->idx = V.total++;
	prog->startPC = startPC;
	prog->data.assign(V.memSize, 0);
	prog->block.resize(V.memSize / 8);
	if (V.log)
	{
		std::fprintf(V.log, "microVU%d: Cached Prog = [%03d] [PC=%04x] [List=%02d]\n", V.index, prog->idx, startPC * 8,
			static_cast<int>(V.prog[startPC].size()) + 1);
	}
	V.stats.programs++;
	Program* p = prog.get();
	V.owned.push_back(std::move(prog));
	return p;
}

ShadowBlock* Compile(Vu& V, uint32_t startPC, const PipeState& pState, bool fromLp);

BlockManager& BlocksAt(Vu& V, uint32_t pair) // blockCreate
{
	std::unique_ptr<BlockManager>& bm = V.cur->block[pair];
	if (!bm)
		bm = std::make_unique<BlockManager>();
	return *bm;
}

ShadowBlock* EntryGet(Vu& V, BlockManager& bm, uint32_t startPC, const PipeState& pState, bool fromLp) // mVUentryGet
{
	if (ShadowBlock* b = bm.search(pState, V.settings.flagHack))
		return b;
	return Compile(V, startPC, pState, fromLp);
}

ShadowBlock* BlockFetch(Vu& V, uint32_t startPC, const PipeState& pState, bool fromLp) // mVUblockFetch
{
	startPC &= V.memSize - 8;
	return EntryGet(V, BlocksAt(V, startPC / 8), startPC, pState, fromLp);
}

// mVUsearchProg: the program micro memory holds at the start address
// (VURegs::start_pc), and its block at `startPC` for the state `pState`.
//
// After a write into micro memory microVU has forgotten which program is at
// each start (ClearVu), and compares the programs recorded for the start with
// micro memory, the one found last first, until one is equal. Where that one
// is still the first and nothing was written since into the memory it was
// compiled from, the comparison can only find it equal: it is not made, and
// what it would have done is done.
//
// `jumpProg`, `jumpBlock`: for an indirect jump, the program its block found
// here before and the block it found in it. In the same program the search
// for the block gives that block again (the blocks of a block manager are
// never taken away, and a search takes the first that fits), so it is not
// made.
ShadowBlock* SearchProg(Vu& V, uint32_t startPC, const PipeState& pState, bool fromLp, const Program* jumpProg = nullptr,
	ShadowBlock* jumpBlock = nullptr)
{
	const uint32_t startPair = V.R->start_pc / 8;
	Vu::Quick& quick = QuickAt(V, startPair);
	std::deque<Program*>& list = V.prog[startPair];
	if (!quick.prog)
	{
		Program* found = nullptr;
		if (quick.last && !list.empty() && list.front() == quick.last && Unwritten(V, *quick.last, quick.foundAt))
		{
			found = quick.last;
			V.stats.spared++;
			V.cleared = 0; // as mVUcmpProg leaves them
			V.cur = found;
			V.isSame = -1;
		}
		else
		{
			V.stats.searches++;
			for (auto it = list.begin(); it != list.end(); ++it)
			{
				V.stats.compares++;
				if (CmpProg(V, **it))
				{
					found = *it;
					list.erase(it);
					list.push_front(found);
					break;
				}
			}
		}
		if (!found)
		{
			V.cleared = 0;
			V.isSame = 1;
			V.cur = CreateProg(V, startPair);
			ShadowBlock* entry = BlockFetch(V, startPC, pState, fromLp);
			quick.block = V.cur->block[startPC / 8].get();
			quick.prog = V.cur;
			quick.last = V.cur;
			quick.foundAt = V.writeGen;
			list.push_front(V.cur);
			return entry;
		}
		quick.prog = found;
		quick.last = found;
		quick.foundAt = V.writeGen;
	}
	else
	{
		V.isSame = -1;
		V.cur = quick.prog;
	}
	quick.block = quick.prog->block[startPC / 8].get();
	if (jumpProg && jumpProg == quick.prog)
		return jumpBlock;
	if (!quick.block)
		return BlockFetch(V, startPC, pState, fromLp);
	return EntryGet(V, *quick.block, startPC, pState, fromLp);
}

// normBranchCompile
ShadowBlock* BranchCompile(Vu& V, uint32_t branchPC, const PipeState& regs)
{
	BlockManager& bm = BlocksAt(V, branchPC / 8);
	if (ShadowBlock* b = bm.search(regs, V.settings.flagHack))
		return b;
	return Compile(V, branchPC, regs, false);
}

// The host registers microVU keeps VI registers in (microRegAlloc's
// constructor and reset): not eax and ecx (gprT1, gprT2), esp, r12 to r15
// (the status flag's instances), nor rbx (RTEXTPTR: microVU sets the
// emitter's text pointer before it compiles); rbp (RFASTMEMBASE) in micro
// mode, yes.
constexpr bool kGprUsable[16] = {false, false, true, false, false, true, true, true, true, true, true, true, false, false, false, false};
// Those a call may change (xRegisterBase::IsCallerSaved).
#ifdef _WIN32
constexpr bool kGprCallerSaved[16] = {true, true, true, false, false, false, false, false, true, true, true, true, false, false, false, false};
#else
constexpr bool kGprCallerSaved[16] = {true, true, true, false, false, false, true, true, true, true, true, true, false, false, false, false};
#endif
// getFreeGPRCount, as microVU counts it: the registers it may not use.
constexpr int kFreeGprCount = 8;
// The XMM registers a call may change (xRegisterSSE::IsCallerSaved).
#ifdef _WIN32
constexpr bool kXmmCallerSaved[15] = {true, true, true, true, true, true, false, false, false, false, false, false, false, false, false};
#else
constexpr bool kXmmCallerSaved[15] = {true, true, true, true, true, true, true, true, true, true, true, true, true, true, true};
#endif
// Whether PCSX2's emitter writes AVX (VMManager sets it from the processor).
bool UseAvx()
{
	return ::x86Emitter::use_avx;
}

// Instructions whose result under microVU depends on what its allocator holds
// in XMM registers, which the interpreter does not follow: allocReg loads a
// register it does not hold as the instruction's field asks (one component
// alone in the first lane, VF00 without w as zeros) and copies or shuffles
// a whole one it holds. OPMULA, ESADD, ERSADD, ELENG, ERLENG and ESUM load
// their operand so and read its other lanes too (OPMSUB and the arctangents
// load theirs whole). Assemblers write xyz in their field (xyzw for ESUM),
// where all of this agrees.
const char* QuirkOf(int vu, uint32_t upper, uint32_t lower)
{
	auto single = [](uint32_t dest) { return dest == 8 || dest == 4 || dest == 2 || dest == 1; };
	if ((upper & 0x7ff) == 0x2fe && single((upper >> 21) & 0xf))
		return "OPMULA with one component in its field";
	if (vu == 0 || (upper & kIbit) || (lower >> 25) != 0x40 || (lower & 0x3c) != 0x3c)
		return nullptr;
	const uint32_t table = lower & 3, row = (lower >> 6) & 0x1f, dest = (lower >> 21) & 0xf;
	if ((row == 28 || (row == 29 && table == 2)) && single(dest))
		return "an EFU sum with one component in its field";
	if (row == 29 && table == 2 && ((lower >> 11) & 31) == 0 && !(dest & 1))
		return "ESUM of VF00 without w in its field";
	return nullptr;
}

// mvuPreloadRegisters: the VF and VI registers microVU loads at a block's
// start, from the record of the pairs from there on as it is when the block
// is compiled (beyond the block's end too: the scan stops at a branch or a
// pending XGKICK). 16 + n for VF register n, else the VI register, in order.
// canPreload() always holds: the counts never go below what it asks.
std::vector<int8_t> PreloadOf(const Vu& V, uint32_t startPC, bool onePair)
{
	std::vector<int8_t> seq;
	const uint32_t endCount = onePair ? 1 : V.memSize / 8;
	const uint32_t progMemMask = V.memSize / 4 - 1;
	uint32_t vfsLoaded = 0, visLoaded = 0;
	int freeRegs = 15, freeGprs = kFreeGprCount;
	auto preloadVF = [&](uint8_t reg) {
		if (freeRegs <= 3 || reg == 0 || (vfsLoaded & (1u << (reg & 31))) != 0)
			return;
		seq.push_back(static_cast<int8_t>(16 + reg));
		vfsLoaded |= 1u << (reg & 31);
		freeRegs--;
	};
	auto preloadVI = [&](uint8_t reg) {
		if (freeGprs <= 1 || reg == 0 || (visLoaded & (1u << reg)) != 0)
			return;
		seq.push_back(static_cast<int8_t>(reg));
		visLoaded |= 1u << reg;
		freeGprs--;
	};
	uint32_t iPC = startPC / 4;
	for (uint32_t x = 0; x < endCount; x++)
	{
		iPC = (iPC + 1) & progMemMask; // incPC(1): a pair is looked at twice, its words one at a time
		const OpInfo& info = V.infos.info[iPC / 2];
		if (info.doXGKICK)
			break;
		for (int i = 0; i < 2; i++)
		{
			preloadVF(info.uOp.VF_read[i].reg);
			preloadVF(info.lOp.VF_read[i].reg);
			if (info.lOp.VI_read[i].used)
				preloadVI(info.lOp.VI_read[i].reg);
		}
		const mvu::VFReg& u = info.uOp.VF_write;
		if (u.reg != 0 && (!u.x || !u.y || !u.z || !u.w))
			preloadVF(u.reg);
		const mvu::VFReg& l = info.lOp.VF_write;
		if (l.reg != 0 && (!l.x || !l.y || !l.z || !l.w))
			preloadVF(l.reg);
		if (info.lOp.branch)
			break;
	}
	return seq;
}

int FindFlagInst(const int* fFlag, int cycles)
{
	int j = 0, jValue = -1;
	for (int i = 0; i < 4; i++)
	{
		if (fFlag[i] <= cycles && fFlag[i] > jValue)
		{
			j = i;
			jValue = fFlag[i];
		}
	}
	return j;
}

// What mVUendProgram and mVUDTendProgram leave on the record of the pair
// they compile at (iPC), on top of what is there: mVUincCycles(100)'s marks
// from the state at the block's end, and, with the division flag to set,
// sFLAG.doFlag and sFLAG.write at the end's status instance. The rest of the
// block (after a T bit) runs with them, and later compiles read them.
void MarkEnd(OpInfo& info, const Block& a, uint32_t pairPC)
{
	if (a.end.q > 4)
		info.doDivFlag = true;
	if (a.end.xgkick)
	{
		info.doXGKICK = true;
		info.XGKICKPC = pairPC;
	}
	if (info.doDivFlag)
	{
		info.sFlag.doFlag = true;
		info.sFlag.write = FindFlagInst(a.flagCycles.xStatus, 0x7fffffff);
	}
}

// What mVUendProgram does to the record of the pair it compiles at: clears
// it (std::memset), then marks it.
void ClearAndMarkEnd(Vu& V, const Block& a, uint32_t pair)
{
	V.infos.info[pair] = OpInfo{};
	MarkEnd(V.infos.info[pair], a, pair * 8);
}

// What mVUendProgram's mVUincCycles(100) leaves, from the state at the end
// of the first pass.
EndInfo EndOf(const Block& a, int q, int p, bool vu1)
{
	EndInfo e;
	const PipeState& s = a.end;
	e.qInst = q;
	e.pInst = p;
	if (s.q)
	{
		if (s.q > 4)
			e.doDivFlag = true;
		e.qInst ^= 1;
	}
	if (s.p)
		e.pInst ^= 1;
	e.doXGKICK = s.xgkick != 0;
	if (!vu1)
		e.pInst = 0;
	return e;
}

uint32_t BranchTarget(const Vu& V, uint32_t branchPC, uint32_t lower) // branchAddr
{
	const int32_t imm11 = (lower & 0x400) ? static_cast<int32_t>(0xfffffc00u | (lower & 0x3ff)) : static_cast<int32_t>(lower & 0x3ff);
	const uint32_t mask = V.memSize / 4 - 1;
	return (((branchPC / 4 + 2) + static_cast<uint32_t>(imm11 * 2)) & mask) * 4;
}

void PlanBlock(Vu& V, ShadowBlock& b);

// mVUcompile: the first pass (ps2n/vu_mvu.h), then what the second pass
// does to the record: the ranges, and the blocks a branch leads to.
ShadowBlock* CompileBlock(Vu& V, uint32_t startPC, const PipeState& pState, bool fromLp)
{
	ReadSettings(V);
	V.stats.compiles++;
	SetupRange(V, static_cast<int32_t>(startPC), true);
	if (!fromLp)
	{
		V.ownState = pState; // mVUinitFirstPass
		V.lpState = &V.ownState;
	}
	BlockManager& bm = BlocksAt(V, startPC / 8);
	ShadowBlock* b = bm.add(pState, V.settings.flagHack);
	b->prog = V.cur;
	Ranges ranges(V);
	b->a = mvu::analyzeBlock(V.index, MicroWords(V), V.memSize, startPC, pState, V.settings, V.infos, &ranges);
	const Block& a = b->a;
	const bool vu1 = V.index != 0;
	const bool isEvilBlock = b->pState.blockType == 2;
	int p = a.endP, q = a.endQ;

	auto unsupported = [&](const char* what, uint32_t pc) {
		b->exit = Exit::Unsupported;
		char text[160];
		std::snprintf(text, sizeof(text), "VU%d: %s at %04x", V.index, what, pc);
		b->unsupported = text;
	};
	// What the interpreter does not follow, noted for the run to stop at
	// while the compile goes on as microVU's does.
	auto note = [&](const char* what, uint32_t pc) {
		if (!b->unsupported.empty())
			return;
		char text[160];
		std::snprintf(text, sizeof(text), "VU%d: %s at %04x", V.index, what, pc);
		b->unsupported = text;
	};

	// The second pass begins with the loads of mvuPreloadRegisters.
	b->preload = PreloadOf(V, startPC, pState.blockType != 0);

	for (uint32_t i = 0; i < a.count; i++)
	{
		const OpInfo& op = a.ops[i];
		const uint32_t pc = (startPC + i * 8) & (V.memSize - 8);
		const uint32_t upperWord = static_cast<uint32_t>(a.words[i] >> 32), lowerWord = static_cast<uint32_t>(a.words[i]);
		if (const char* what = QuirkOf(V.index, upperWord, lowerWord))
			note(what, pc);
		// mVU_XGKICK takes a pending XGKICK on itself and clears the mark.
		if (op.lOp.isKick && !op.lOp.isNOP)
			V.infos.info[pc / 8].doXGKICK = false;
		if (!op.isBdelay && !op.lOp.branch)
		{
			// The D bit microVU leaves alone (doDBitHandling is off).
			if (op.uOp.tBit)
			{
				// mVUDoTBit, mVUDTendProgram: compiled from the state at the
				// block's end, with mVUincCycles(100) on it. That turns P and Q
				// as the rest of the block compiles, and leaves its marks on
				// the next pair's analysis, which the rest of the block runs
				// with.
				const uint32_t nextPair = (pc / 8 + 1) % (V.memSize / 8);
				OpInfo& next = V.infos.info[nextPair];
				MarkEnd(next, a, nextPair * 8);
				if (a.end.q)
					q ^= 1;
				if (a.end.p)
					p ^= 1;
				if (i + 1 < a.count)
				{
					OpInfo& after = b->a.ops[i + 1];
					after.doDivFlag = next.doDivFlag;
					after.doXGKICK = next.doXGKICK;
					after.XGKICKPC = next.XGKICKPC;
					after.sFlag.doFlag = next.sFlag.doFlag;
					after.sFlag.write = next.sFlag.write;
				}
				TBitEnd t;
				t.pair = i;
				t.tpc = nextPair * 8;
				t.end.qInst = q;
				t.end.pInst = vu1 ? p : 0;
				t.end.doDivFlag = next.doDivFlag;
				t.end.doXGKICK = next.doXGKICK && nextPair * 8 >= next.XGKICKPC;
				// There mVU_XGKICK_DELAY empties the host registers a call may
				// change while the block compiles, on the path that ends: the
				// rest of the block, which does not end there, runs without
				// what it held in them.
				if (t.end.doXGKICK)
					note("the T bit with an XGKICK still to come", pc);
				b->tBits.push_back(t);
			}
			if (op.uOp.mBit && !op.uOp.eBit && !op.isEOB)
			{
				// The program stops after this pair; the next block is compiled
				// all the same.
				b->exit = Exit::MBit;
				b->exitPC = (pc + 8) & (V.memSize - 8);
				b->linkP = p;
				b->linkQ = q;
				b->pStateEnd = a.end;
				SetupRange(V, static_cast<int32_t>(b->exitPC), false);
				BranchCompile(V, b->exitPC, a.end);
				return b;
			}
		}
		if (isEvilBlock)
		{
			// normJumpCompile(isEvilJump): on to where the branch in the delay
			// slot goes (mVU.evilBranch), after linking as a jump does.
			SetupRange(V, static_cast<int32_t>(pc + 8), false);
			b->pStateEnd = a.end;
			b->linkP = p;
			b->linkQ = q;
			if (op.uOp.eBit)
			{
				b->exit = Exit::EvilJumpEBit;
				ClearAndMarkEnd(V, a, pc / 8);
				b->end = EndOf(a, 0, 0, vu1);
				return b;
			}
			b->exit = Exit::EvilJump;
			b->jumpCache = std::make_unique<JumpCacheEntry[]>(V.memSize / 8);
			return b;
		}
		if (!op.isBdelay)
		{
			if (pc + 8 == V.memSize)
			{
				SetupRange(V, static_cast<int32_t>(pc + 8), false);
				SetupRange(V, 0, true);
			}
			continue;
		}

		// The delay slot: the block ends at its branch (xPC after incPC(1), wrapped).
		SetupRange(V, static_cast<int32_t>((pc + 8) & (V.memSize - 8)), false);
		const uint32_t branchPC = (pc - 8) & (V.memSize - 8);
		const OpInfo& br = a.ops[i - 1];
		const uint32_t lower = static_cast<uint32_t>(a.words[i - 1]);
		// A branch in this delay slot: the blocks compiled from here are of one
		// pair each (the state at the end asks for that, blockType 2).
		if (br.uOp.tBit || br.uOp.mBit)
		{
			unsupported("the T or M bit on a branch", branchPC);
			return b;
		}
		// The D bit on a branch microVU leaves alone too, and a T bit in a
		// delay slot (only the branch's is looked at).
		b->linkP = p;
		b->linkQ = q;
		switch (br.lOp.branch)
		{
			case 1: // B
			case 2: // BAL (normBranch)
				b->target = BranchTarget(V, branchPC, lower);
				if (br.uOp.eBit)
				{
					b->exit = Exit::BranchEBit;
					ClearAndMarkEnd(V, a, b->target / 8); // mVUendProgram clears the pair it stands on
					b->exitPC = b->target;
					b->end = EndOf(a, q, p, vu1);
					return b;
				}
				b->exit = Exit::Branch;
				b->taken = BranchCompile(V, b->target, a.end);
				return b;
			case 9: // JR
			case 10: // JALR (normJump)
				b->pStateEnd = a.end;
				if (br.uOp.eBit)
				{
					b->exit = Exit::JumpEBit;
					ClearAndMarkEnd(V, a, branchPC / 8);
					b->end = EndOf(a, q, p, vu1);
					return b;
				}
				b->exit = Exit::Jump;
				b->jumpCache = std::make_unique<JumpCacheEntry[]>(V.memSize / 8);
				return b;
			default: // the conditional branches (condBranch)
			{
				b->target = BranchTarget(V, branchPC, lower);
				b->notTakenPC = (branchPC + 16) & (V.memSize - 8);
				if (br.uOp.eBit)
				{
					// condBranch links first (mVUsetupBranch: P and Q at their
					// first instances), then ends the program.
					b->exit = Exit::CondBranchEBit;
					ClearAndMarkEnd(V, a, branchPC / 8);
					b->end = EndOf(a, 0, 0, vu1);
					return b;
				}
				b->exit = Exit::CondBranch;
				const PipeState regs = a.end;
				if (ShadowBlock* nt = BlocksAt(V, b->notTakenPC / 8).search(regs, V.settings.flagHack))
				{
					b->notTaken = nt;
					b->taken = BranchCompile(V, b->target, regs);
				}
				else
				{
					b->notTaken = Compile(V, b->notTakenPC, regs, false);
					b->taken = BlockFetch(V, b->target, regs, false);
				}
				return b;
			}
		}
	}

	// The E bit's end.
	const uint32_t endPC = (startPC + a.count * 8) & (V.memSize - 8);
	SetupRange(V, static_cast<int32_t>(endPC), false); // xPC, wrapped; mVUsetupRange takes 0 for the end of memory
	b->exit = Exit::EBit;
	ClearAndMarkEnd(V, a, endPC / 8); // mVUendProgram clears the pair after the last
	b->exitPC = endPC;
	b->end = EndOf(a, q, p, vu1);
	return b;
}

// ---- a block's plan: what the second pass decides ---------------------------------------------
//
// microVU's second pass generates a block's host code with a register
// allocator: which host register holds which VI or VF register at each
// point is decided as the pass goes. Two things about that show in results,
// so the allocation is followed here, without values, as microVU makes it:
// the same count of allocations, in the same order.
//
// VI registers: inside a block microVU keeps them in host registers, all 32
// bits of them, and writes the low half back to VURegs at the block's end.
// What it does to the high half mostly does not show: branches compare 16
// bits and addresses are masked. Not all of it: FMEQ compares the whole
// register, ISW and ISWR store the whole of one MFIR sign-extended in place
// without saying so, and the integer instructions carry the high half on. So
// a plan has what each host register holds (the steps Vi...), and which VI
// register is in which is decided as microVU decides it: the least recently
// used register given up first, the loads at the block's start
// (mvuPreloadRegisters), the registers a call may change emptied before an
// XGKICK. A VI register in VURegs always holds its value (the low half of a
// host register holding it; the steps write both): microVU reads VURegs only
// for a register no host register holds.
//
// VF registers: which XMM register microVU gives each operand matters for
// one thing. With AVX, PCSX2's emitter swaps the two sources of a
// commutative instruction (ADDPS, MULPS) when the first is in xmm0 to xmm7
// and the second in xmm8 to xmm15, for a shorter encoding, and where both
// sources are NaN x86 gives the first one's. So a step says where the
// emitter would swap (mode::kSwap), and the values are the VF registers'.
// xmm15 is P and Q.

// The flag instances a block leaves for the code after it (getLastFlagInst).
int LastFlagInst(const PipeState& entry, const int* xFlag, int flagType, bool isEbit)
{
	if (isEbit)
		return FindFlagInst(xFlag, 0x7fffffff);
	if (entry.needExactMatch & (1 << flagType))
		return 3;
	return (((entry.flagInfo >> (2 * flagType + 2)) & 3) - 1) & 3;
}

void SortFlag(const int* fFlag, int* bFlag, int cycles) // sortFlag
{
	for (int i = 0; i < 4; i++)
	{
		bFlag[i] = FindFlagInst(fFlag, cycles);
		cycles++;
	}
}

// What a block's link does (mVUsetupBranch), for its plan's last step: which
// of the flags' instances are put in a new order and in which
// (mVUsetupFlags), and whether P and Q are exchanged with their other
// instances (shufflePQ). The bits are step::Setup's (ps2n/vu_ops.h).
uint32_t SetupOf(const ShadowBlock& b)
{
	const Block& a = b.a;
	const mvu::FlagCycles& mFC = a.flagCycles;
	const int* const flags[3] = {mFC.xStatus, mFC.xMac, mFC.xClip};
	uint32_t setup = 0;
	for (int k = 0; k < 3; k++)
	{
		if (!(a.end.needExactMatch & (1 << k)))
			continue;
		int order[4];
		SortFlag(flags[k], order, mFC.cycles);
		bool same = true;
		uint32_t bits = 0;
		for (int i = 0; i < 4; i++)
		{
			bits |= static_cast<uint32_t>(order[i]) << (2 * i);
			same = same && order[i] == i;
		}
		if (!same)
			setup |= (1u << k) | (bits << (8 + 8 * k));
	}
	if (b.linkQ)
		setup |= 8;
	if (b.linkP)
		setup |= 16;
	return setup;
}

class Planner
{
public:
	Planner(const Vu& V, const ShadowBlock& b, std::vector<Step>& out)
		: V(V)
		, b(b)
		, out(out)
		, vu1(V.index != 0)
		, evil(b.pState.blockType == 2)
		, ibitHack(V.settings.ibitHack)
		, clamp(V.clamp)
	{
	}

	// The block's plan, into `out`. False where the block holds something
	// that is not carried out; `what` says it.
	bool Run(std::string& what)
	{
		const Block& a = b.a;
		// The block's registers in host registers, from none (reset) and the
		// loads it begins with.
		ResetGprs();
		ResetXmms();
		Preload();
		const bool xgkickHack = vu1 && V.settings.xgkickHack;
		// With the XGKICK game fix, a T bit's end in microVU loses what the host
		// registers a call may change held unwritten, where the program goes on
		// (vu_steps.inc, SaveVf): the values to put back are kept in such a block.
		saveFirstWrites_ = xgkickHack && !b.tBits.empty();
		// What mVUDTendProgram leaves the pair after a T bit: kickcycles 99.
		uint32_t kickNext = 0;
		for (uint32_t i = 0; i < a.count; i++)
		{
			const OpInfo& op = a.ops[i];
			if (op.uOp.mBit)
				Emit(StepOp::MFlag);
			// With the XGKICK game fix, before a pair that ends a stretch of the
			// transfer's cycles (the analysis's kickcycles: a store, the block's
			// last pair; 99 after a T bit).
			const uint32_t kick = kickNext ? kickNext : op.lOp.kickcycles;
			kickNext = 0;
			if (xgkickHack && kick)
				XgkickSync(kick, false);
			if (!Execute(op, a.words[i], i))
			{
				what = what_;
				return false;
			}
			if (op.uOp.tBit && !op.isBdelay && !op.lOp.branch)
			{
				// mVUDoTBit: with the T bit enabled, the program ends here, and
				// microVU lets go the registers it caches without writing back the
				// ones it did not write: what they held clamped goes back first,
				// and is put back after, where the program goes on (UnholdVf
				// exchanges the two).
				for (size_t k = 0; k < b.tBits.size(); k++)
				{
					if (b.tBits[k].pair == i)
					{
						auto unholdAll = [&] {
							for (const HostXmm& x : xmm_)
							{
								if (x.held && x.vf > 0)
									Emit(StepOp::UnholdVf, static_cast<uint32_t>(x.vf), static_cast<uint32_t>(x.held));
							}
						};
						unholdAll();
						Emit(StepOp::TBit, static_cast<uint32_t>(k), vu1 ? 1 : 0);
						unholdAll();
						if (xgkickHack)
						{
							// mVUDTendProgram, compiled with the next pair as its
							// own (incPC): the transfer's flush there
							// (mVU_XGKICK_SYNC) empties the host registers a call
							// may change, writing back what they held only where
							// the program ends. Where it goes on, the values they
							// held unwritten are lost, and the registers hold
							// nothing; and the next pair's kickcycles are 99.
							for (int x = 0; x < kXmmTotal; x++)
							{
								const HostXmm& m = xmm_[x];
								if (kXmmCallerSaved[x] && m.vf > 0 && m.vf <= 32 && m.xyzw)
									Emit(StepOp::RestoreVf, static_cast<uint32_t>(m.vf), static_cast<uint32_t>(m.xyzw));
							}
							for (int g = 0; g < 16; g++)
							{
								if (kGprCallerSaved[g] && gpr_[g].vi > 0 && gpr_[g].dirty)
									Emit(StepOp::RestoreVi, static_cast<uint32_t>(gpr_[g].vi));
							}
							FlushCallerSavedXmms();
							FlushCallerSavedGprs();
							kickNext = 99;
						}
						break;
					}
				}
			}
			if (op.doXGKICK && !op.lOp.isKick)
				XgkickDelay();
		}
		// The block's end: microVU writes back what it wrote and lets go the
		// rest, what it held clamped there (LetGo).
		for (int x = 0; x < kXmmTotal; x++)
			LetGo(x);
		// How the program goes on from the block (the step Leave), and what
		// its link does first where it has one (mVUsetupBranch).
		const uint32_t setup = SetupOf(b);
		switch (b.exit)
		{
			case Exit::Branch: Emit(StepOp::Leave, 1, 0, setup); break;
			case Exit::CondBranch: Emit(StepOp::Leave, 2, a.count >= 2 ? static_cast<uint32_t>(a.words[a.count - 2]) >> 25 : 0, setup); break;
			case Exit::Jump: Emit(StepOp::Leave, 3, 0, setup); break;
			case Exit::EvilJump: Emit(StepOp::Leave, 4, 0, setup); break;
			// The program stops or ends here, which is the provider's; these
			// three link first all the same.
			case Exit::MBit:
			case Exit::CondBranchEBit:
			case Exit::EvilJumpEBit: Emit(StepOp::Leave, 0, 0, setup); break;
			default: Emit(StepOp::Leave, 0, 0, 0); break;
		}
		return true;
	}

private:
	void Emit(StepOp op, uint32_t o0 = 0, uint32_t o1 = 0, uint32_t o2 = 0, uint32_t o3 = 0, uint32_t o4 = 0)
	{
		Step s;
		s.op = op;
		s.o[0] = o0;
		s.o[1] = o1;
		s.o[2] = o2;
		s.o[3] = o3;
		s.o[4] = o4;
		out.push_back(s);
	}

	bool Fail(const char* reason, uint32_t code, uint32_t pair, std::string& what)
	{
		char text[160];
		std::snprintf(text, sizeof(text), "VU%d: %s (%08x) at %04x", V.index, reason, code, (b.a.startPC + pair * 8) & (V.memSize - 8));
		what = text;
		return false;
	}
	bool Fail(const char* reason, uint32_t code, uint32_t pair) { return Fail(reason, code, pair, what_); }

	// An encoding microVU knows nothing of (mVUunknown): the code it generates
	// for it is none, so the plan has no step for it. (Its first pass ends the
	// block after one, unless it is 8000033C, the lower NOP's word.) Counted,
	// for the report.
	bool Unknown()
	{
		unknown_++;
		return true;
	}

	// ---- VI registers in host registers (microRegAlloc's GPR side, microVU_IR.h) -----------
	struct HostGpr // microMapGPR
	{
		int vi = -1; // VIreg: -1 nothing (a temporary)
		int count = 0;
		bool needed = false;
		bool dirty = false;
		bool zext = false; // isZeroExtended
	};
	HostGpr gpr_[16];
	int counter_ = 0;

	void ResetGprs() // reset(false), at the block's compile
	{
		for (HostGpr& g : gpr_)
			g = HostGpr{};
		counter_ = 0;
	}
	// mvuPreloadRegisters, as the block's compile found it (ShadowBlock::preload).
	void Preload()
	{
		for (const int8_t e : b.preload)
		{
			if (e >= 16)
				DoneXmm(AllocXmm(e - 16));
			else
				Done(AllocGpr(e));
		}
	}
	int FindFreeGprRec(int start)
	{
		for (int i = start; i < 16; i++)
		{
			if (kGprUsable[i] && !gpr_[i].needed)
			{
				const int x = FindFreeGprRec(i + 1);
				if (x == -1)
					return i;
				return gpr_[i].count < gpr_[x].count ? i : x;
			}
		}
		return -1;
	}
	int FindFreeGpr()
	{
		for (int i = 0; i < 16; i++)
		{
			if (kGprUsable[i] && !gpr_[i].needed && gpr_[i].vi < 0)
				return i;
		}
		return FindFreeGprRec(0);
	}
	// writeBackReg: VURegs holds the value already.
	void WriteBackGpr(int i, bool clearDirty)
	{
		if (gpr_[i].dirty && clearDirty)
			gpr_[i].dirty = false;
	}
	void ClearGpr(int i) // clearGPR
	{
		HostGpr& g = gpr_[i];
		g.vi = -1;
		g.count = 0;
		g.needed = false;
		g.dirty = false;
		g.zext = false;
	}
	void UnbindVi(int vi, bool& backup) // unbindAnyVIAllocations
	{
		for (int i = 0; i < 16; i++)
		{
			HostGpr& g = gpr_[i];
			if (g.vi != vi)
				continue;
			if (backup)
			{
				Emit(StepOp::ViBackup, static_cast<uint32_t>(i)); // writeVIBackup
				backup = false;
			}
			if (g.needed)
			{
				g.vi = -1;
				g.dirty = false;
				g.zext = false;
			}
			else
			{
				ClearGpr(i);
			}
			break;
		}
	}
	// allocGPR: the host register for a VI register read (load), written
	// (write), both, or neither (a temporary); with backup, the value the
	// written register had kept for a branch (mVU.VIbackup, all 32 bits).
	// In a block with a T bit, with the XGKICK game fix (Run): a register's
	// value is kept at its first write that no host register holds unwritten
	// yet, which microVU's memory then has (SaveVi, SaveVf).
	bool saveFirstWrites_ = false;
	bool DirtyVi(int vi) const
	{
		for (const HostGpr& g : gpr_)
		{
			if (g.vi == vi && g.dirty)
				return true;
		}
		return false;
	}

	int AllocGpr(int load = -1, int write = -1, bool backup = false, bool zextIfDirty = false)
	{
		if (saveFirstWrites_ && write > 0 && !DirtyVi(write))
			Emit(StepOp::SaveVi, static_cast<uint32_t>(write));
		const int thisCounter = counter_++;
		if (write == 0)
		{
			// Writing VI00: a temporary holding zero, thrown away.
			const int x = FindFreeGpr();
			WriteBackGpr(x, true);
			HostGpr& g = gpr_[x];
			Emit(StepOp::ViZero, static_cast<uint32_t>(x));
			g.vi = -1;
			g.dirty = false;
			g.count = thisCounter;
			g.needed = true;
			g.zext = true;
			return x;
		}
		if (load >= 0)
		{
			for (int i = 0; i < 16; i++)
			{
				if (gpr_[i].vi != load)
					continue;
				gpr_[i].count = thisCounter;
				if (write >= 0)
				{
					if (load != write)
					{
						UnbindVi(write, backup);
						int x = FindFreeGpr();
						WriteBackGpr(x, true);
						if (backup && gpr_[x].vi != write)
						{
							Emit(StepOp::ViLoad, static_cast<uint32_t>(x), static_cast<uint32_t>(write));
							Emit(StepOp::ViBackup, static_cast<uint32_t>(x));
							backup = false;
						}
						Emit(zextIfDirty ? StepOp::ViCopyZ : StepOp::ViCopy, static_cast<uint32_t>(x), static_cast<uint32_t>(i));
						gpr_[x].zext = zextIfDirty;
						std::swap(x, i);
					}
					else
					{
						gpr_[i].zext = false;
					}
					gpr_[i].vi = write;
					gpr_[i].dirty = true;
				}
				else if (zextIfDirty && !gpr_[i].zext)
				{
					Emit(StepOp::ViZext, static_cast<uint32_t>(i));
					gpr_[i].zext = true;
				}
				gpr_[i].needed = true;
				if (backup)
					Emit(StepOp::ViBackup, static_cast<uint32_t>(i));
				return i;
			}
		}
		if (write >= 0)
			UnbindVi(write, backup);
		const int x = FindFreeGpr();
		WriteBackGpr(x, true);
		HostGpr& g = gpr_[x];
		if (backup && load >= 0 && write > 0 && load != write)
		{
			Emit(StepOp::ViLoad, static_cast<uint32_t>(x), static_cast<uint32_t>(write));
			Emit(StepOp::ViBackup, static_cast<uint32_t>(x));
			backup = false;
		}
		if (load > 0)
			Emit(StepOp::ViLoad, static_cast<uint32_t>(x), static_cast<uint32_t>(load));
		else if (load == 0)
			Emit(StepOp::ViZero, static_cast<uint32_t>(x));
		g.vi = load;
		g.zext = true;
		if (write >= 0)
		{
			g.vi = write;
			g.dirty = true;
			g.zext = false;
			if (backup)
			{
				if (load < 0 && write > 0)
					Emit(StepOp::ViLoad, static_cast<uint32_t>(x), static_cast<uint32_t>(write));
				Emit(StepOp::ViBackup, static_cast<uint32_t>(x));
			}
		}
		g.count = thisCounter;
		g.needed = true;
		return x;
	}
	void Done(int i) { gpr_[i].needed = false; } // clearNeeded
	// The VI register a host register holds, which a result written to it goes
	// to as well; 0 for none.
	uint32_t ViOf(int i) const { return gpr_[i].vi > 0 ? static_cast<uint32_t>(gpr_[i].vi) : 0; }
	// moveVIToGPR: the host register of a VI register that is only read, for
	// the step that reads it next; kNone for VI00.
	uint32_t MoveVi(uint32_t vi)
	{
		if (vi == 0)
			return kNone;
		const int s = AllocGpr(static_cast<int>(vi));
		Done(s);
		return static_cast<uint32_t>(s);
	}
	// The VI register written: a host register for it alone (allocGPR(-1, vi)),
	// given the value on its way (t0).
	void WriteVi(const OpInfo& op, uint32_t vi)
	{
		const int t = AllocGpr(-1, static_cast<int>(vi), op.lOp.backupVI);
		Emit(StepOp::ViSetT, static_cast<uint32_t>(t), ViOf(t));
		Done(t);
	}
	void FlushCallerSavedGprs() // flushCallerSavedRegisters, its VI half
	{
		for (int i = 0; i < 16; i++)
		{
			if (!kGprCallerSaved[i])
				continue;
			WriteBackGpr(i, true);
			if (!gpr_[i].needed)
				ClearGpr(i);
		}
	}

	// ---- VF registers in host registers (microRegAlloc's XMM side) --------------------------
	struct HostXmm // microMapXMM
	{
		int vf = -1; // VFreg: -1 a temporary, 0 VF00 (or a register written as it), 32 ACC
		int xyzw = 0; // the components written, to be written back
		int count = 0;
		bool needed = false;
		bool isZero = false;
		// Not microVU's: the components microVU clamped where the register holds
		// them, which the machine's register has clamped too while the ones it
		// had before are kept beside (HoldVf), until the host register is
		// written back (for good) or let go (they go back: LetGo). Clamped.
		int held = 0;
	};
	static constexpr int kXmmTotal = 15;
	static constexpr int kXmmPQ = 15;
	HostXmm xmm_[kXmmTotal];

	void ResetXmms()
	{
		for (HostXmm& x : xmm_)
			x = HostXmm{};
	}
	int FindFreeXmmRec(int start)
	{
		for (int i = start; i < kXmmTotal; i++)
		{
			if (!xmm_[i].needed)
			{
				const int x = FindFreeXmmRec(i + 1);
				if (x == -1)
					return i;
				return xmm_[i].count < xmm_[x].count ? i : x;
			}
		}
		return -1;
	}
	int FindFreeXmm()
	{
		for (int i = 0; i < kXmmTotal; i++)
		{
			if (!xmm_[i].needed && xmm_[i].vf < 0)
				return i;
		}
		return FindFreeXmmRec(0);
	}
	void ClearXmm(int i) // clearReg
	{
		LetGo(i);
		xmm_[i] = HostXmm{};
	}
	void WriteBackXmm(int i, bool invalidateRegs = true) // writeBackReg
	{
		HostXmm& x = xmm_[i];
		if (x.vf > 0 && x.xyzw)
		{
			if (invalidateRegs)
			{
				for (int j = 0; j < kXmmTotal; j++)
				{
					if (j == i || xmm_[j].needed)
						continue;
					if (xmm_[j].vf == x.vf)
						ClearXmm(j);
				}
			}
			if (x.xyzw == 0xf) // cached whole
			{
				x.count = counter_;
				x.xyzw = 0;
				x.needed = false;
				return;
			}
			ClearXmm(i);
		}
		else if (x.xyzw)
		{
			ClearXmm(i);
		}
	}
	void DoneXmm(int i) // clearNeeded
	{
		if (i < 0 || i >= kXmmTotal)
			return; // P and Q
		HostXmm& c = xmm_[i];
		c.needed = false;
		if (!c.xyzw)
			return;
		if (c.vf <= 0)
		{
			ClearXmm(i);
			return;
		}
		int mergeRegs = c.xyzw < 0xf ? 1 : 0;
		for (int j = 0; j < kXmmTotal; j++)
		{
			if (j == i || xmm_[j].vf != c.vf)
				continue;
			if (mergeRegs == 1)
			{
				// The components written are merged into the register that
				// caches the same VF register, which is then written back whole.
				Written(j);
				xmm_[j].xyzw = 0xf;
				xmm_[j].count = counter_;
				mergeRegs = 2;
			}
			else
			{
				ClearXmm(j);
			}
		}
		if (mergeRegs == 2)
			ClearXmm(i);
		else if (mergeRegs == 1)
			WriteBackXmm(i);
	}
	// allocReg: load VF `load` (32 ACC, 33 I), to be written as `write` (0: a
	// temporary written as VF00), components `xyzw`; without either, a
	// temporary.
	int AllocXmm(int load = -1, int write = -1, int xyzw = 0, bool cloneWrite = true)
	{
		if (saveFirstWrites_ && write > 0 && write <= 32 && xyzw && !DirtyVf(write))
			Emit(StepOp::SaveVf, static_cast<uint32_t>(write), static_cast<uint32_t>(HeldOf(write)));
		counter_++;
		if (load >= 0)
		{
			for (int i = 0; i < kXmmTotal; i++)
			{
				HostXmm& m = xmm_[i];
				if (m.vf == load && (!m.xyzw || (m.vf && m.xyzw == 0xf)))
				{
					int z = i;
					if (write >= 0)
					{
						if (cloneWrite)
						{
							z = FindFreeXmm();
							WriteBackXmm(z);
							LetGo(z);
							m.count = counter_;
						}
						else
						{
							if (load != write || xyzw != 0xf)
								WriteBackXmm(i);
							Written(z); // the cached register itself, to be written back
						}
						xmm_[z].vf = write;
						xmm_[z].xyzw = xyzw;
						xmm_[z].isZero = load == 0;
						Overwritten(z, write, xyzw);
					}
					xmm_[z].count = counter_;
					xmm_[z].needed = true;
					return z;
				}
			}
		}
		const int x = FindFreeXmm();
		WriteBackXmm(x);
		LetGo(x);
		if (write >= 0)
		{
			xmm_[x].vf = write;
			xmm_[x].xyzw = xyzw;
			Overwritten(x, write, xyzw);
		}
		else
		{
			xmm_[x].vf = load;
			xmm_[x].xyzw = 0;
		}
		xmm_[x].isZero = load == 0;
		xmm_[x].count = counter_;
		xmm_[x].needed = true;
		return x;
	}

	// ---- what microVU clamps where it holds it (the clamp modes Extra) ----------------------
	// clampOp (microVU_Misc.inl) clamps the operands of an addition,
	// subtraction, multiplication or division in the host registers that hold
	// them (mVUclamp3). Most are copies; two are the registers microVU caches a
	// register in: ACC's, the second operand of MADD's addition (FMACc), and
	// the divisor's where a DIV divides by its x component (DIV). What such a
	// register holds is then clamped: for the instructions after, which read
	// it there, and for the machine's register where it is written back. The
	// steps compute on the machine's registers, so it is clamped there now: for
	// good where the host register is to be written back (ClampVf), and else
	// with what it held kept beside (HoldVf), to go back where microVU lets
	// the host register go without writing it back (LetGo: evicted, cleared,
	// at the block's end, and before a T bit that may end the program).
	//
	// Components `lanes` of host register `i` clamped where microVU holds them;
	// `also`, mode::kUnlessZero where that is done only as the code runs.
	void Clamped(int i, int lanes, uint32_t also = 0)
	{
		if (i < 0 || i >= kXmmTotal || xmm_[i].vf <= 0 || xmm_[i].vf > 32 || xmm_[i].isZero)
			return;
		HostXmm& x = xmm_[i];
		const uint32_t r = static_cast<uint32_t>(x.vf);
		if (x.xyzw) // to be written back: those components, for good
		{
			if (lanes & x.xyzw)
				Emit(StepOp::ClampVf, r, static_cast<uint32_t>(lanes & x.xyzw), ClampBits() | also);
			return;
		}
		const int hold = lanes & ~x.held;
		if (hold)
		{
			Emit(StepOp::HoldVf, r, static_cast<uint32_t>(hold), ClampBits() | also, HeldOf(x.vf) ? 0 : 1);
			x.held |= hold;
		}
	}
	// Host register `i` is to be written back: what it holds clamped is the
	// machine's for good.
	void Written(int i) { xmm_[i].held = 0; }
	// Host register `i`, written as `vf`, components `xyzw`: the instruction's
	// step writes them in the machine's register, so another host register
	// that holds them clamped has nothing of them to give back.
	void Overwritten(int i, int vf, int xyzw)
	{
		if (vf <= 0)
			return;
		for (int k = 0; k < kXmmTotal; k++)
		{
			if (k != i && xmm_[k].vf == vf)
				xmm_[k].held &= ~xyzw;
		}
	}
	// microVU lets host register `i` go without writing it back: what it held
	// clamped goes back as it was.
	void LetGo(int i)
	{
		HostXmm& x = xmm_[i];
		if (x.held && x.vf > 0)
			Emit(StepOp::UnholdVf, static_cast<uint32_t>(x.vf), static_cast<uint32_t>(x.held));
		x.held = 0;
	}
	// Whether a host register holds VF register `vf` written and not written
	// back yet.
	bool DirtyVf(int vf) const
	{
		for (const HostXmm& x : xmm_)
		{
			if (x.vf == vf && x.xyzw)
				return true;
		}
		return false;
	}
	// The components of VF register `vf` held clamped, in any host register.
	int HeldOf(int vf) const
	{
		int lanes = 0;
		for (const HostXmm& x : xmm_)
		{
			if (x.vf == vf)
				lanes |= x.held;
		}
		return lanes;
	}
	void FlushCallerSavedXmms() // flushCallerSavedRegisters, its VF half
	{
		for (int i = 0; i < kXmmTotal; i++)
		{
			if (!kXmmCallerSaved[i])
				continue;
			WriteBackXmm(i);
			if (!xmm_[i].needed)
				ClearXmm(i);
		}
	}
	// Whether the emitter swaps the sources of a commutative instruction on
	// these two registers, when it writes AVX (EmitSIMDImpl: a two-byte VEX
	// prefix needs the second source in xmm0 to xmm7, the first may be any).
	static bool Swapped(int first, int second) { return second >= 8 && first < 8; }

	// The XMM allocations of the fourth table's lower instructions that have no
	// VI register, in microVU's order (microVU_Lower.inl); the others make
	// theirs among their VI allocations. ESUM's addition is a commutative one.
	bool esumSwap_ = false;
	void LowerXmm(const OpInfo& op, uint32_t code, int table, uint32_t row)
	{
		const int ft = static_cast<int>((code >> 16) & 31), fs = static_cast<int>((code >> 11) & 31);
		const int dest = static_cast<int>((code >> 21) & 0xF);
		const int fsf = static_cast<int>((code >> 21) & 3), ftf = static_cast<int>((code >> 23) & 3);
		auto one = [](int f) { return 1 << (3 - f); };
		auto threeTemps = [&](int first) {
			const int t1 = AllocXmm();
			const int t2 = AllocXmm();
			DoneXmm(first);
			DoneXmm(t1);
			DoneXmm(t2);
		};
		switch ((table << 5) | static_cast<int>(row))
		{
			case (0 << 5) | 12: // MOVE
				DoneXmm(AllocXmm(fs, ft, dest));
				break;
			case (0 << 5) | 14: // DIV
			{
				const int t = ftf ? AllocXmm(ft, 0, one(ftf)) : AllocXmm(ft);
				const int s = AllocXmm(fs, 0, one(fsf));
				const int t1 = AllocXmm();
				// The division clamps its operands where they are (clampOp): by x,
				// the divisor's is the register that caches it (Clamped). Where the
				// divisor compares equal to zero microVU divides not, and a
				// denormal divisor stays as it is (mode::kUnlessZero).
				if (!ftf && clamp.extra)
					Clamped(t, 8, mode::kUnlessZero);
				DoneXmm(s);
				DoneXmm(t);
				DoneXmm(t1);
				break;
			}
			case (1 << 5) | 14: // SQRT
				DoneXmm(AllocXmm(ft, 0, one(ftf)));
				break;
			case (2 << 5) | 14: // RSQRT
			{
				const int s = AllocXmm(fs, 0, one(fsf));
				const int t = AllocXmm(ft, 0, one(ftf));
				const int t1 = AllocXmm();
				DoneXmm(s);
				DoneXmm(t);
				DoneXmm(t1);
				break;
			}
			case (0 << 5) | 25: // MFP
				DoneXmm(AllocXmm(-1, ft, dest));
				break;
			case (1 << 5) | 12: // MR32
			{
				const int s = AllocXmm(fs);
				const int t = AllocXmm(-1, ft, dest);
				DoneXmm(t);
				DoneXmm(s);
				break;
			}
			case (1 << 5) | 16: // RGET
				if (!op.lOp.noWriteVF)
					DoneXmm(AllocXmm(-1, ft, dest));
				break;
			case (2 << 5) | 16: // RINIT
			case (3 << 5) | 16: // RXOR
				if (fs || fsf == 3)
					DoneXmm(AllocXmm(fs, 0, one(fsf)));
				break;
			case (0 << 5) | 28: // ESADD
			case (1 << 5) | 28: // ERSADD
			case (2 << 5) | 28: // ELENG
			case (3 << 5) | 28: // ERLENG
				DoneXmm(AllocXmm(fs, 0, dest));
				break;
			case (0 << 5) | 29: // EATANxy
			case (1 << 5) | 29: // EATANxz
			{
				const int whole = AllocXmm(fs, 0, 0xf);
				const int f = AllocXmm();
				const int t2 = AllocXmm();
				DoneXmm(f);
				DoneXmm(whole);
				DoneXmm(t2);
				break;
			}
			case (2 << 5) | 29: // ESUM
			{
				const int f = AllocXmm(fs, 0, dest);
				const int t1 = AllocXmm();
				esumSwap_ = Swapped(f, t1);
				DoneXmm(f);
				DoneXmm(t1);
				break;
			}
			case (0 << 5) | 30: // ESQRT
			case (1 << 5) | 30: // ERSQRT
			case (2 << 5) | 30: // ERCPR
				DoneXmm(AllocXmm(fs, 0, one(fsf)));
				break;
			case (0 << 5) | 31: // ESIN
			case (1 << 5) | 31: // EATAN
			case (2 << 5) | 31: // EEXP
				threeTemps(AllocXmm(fs, 0, one(fsf)));
				break;
			default:
				break; // with VI registers, or none
		}
	}

	// The temporaries of mVUupdateFlags, where the caller gives none.
	void FlagTemps(const OpInfo& op, uint32_t dest, bool t1Given, bool t2Given, bool modXYZW = true)
	{
		if (!op.sFlag.doFlag && !op.mFlag.doFlag)
			return;
		const int t1 = t1Given ? -1 : AllocXmm();
		const int t2 = (op.mFlag.doFlag && !(d::Single(dest) && modXYZW) && !t2Given) ? AllocXmm() : -1;
		if (t1 >= 0)
			DoneXmm(t1);
		if (t2 >= 0)
			DoneXmm(t2);
	}

	// ---- what the settings and the analysis decided, for a step's operands -------------------
	uint32_t ClampBits() const
	{
		return (clamp.overflow ? mode::kOverflow : 0) | (clamp.extra ? mode::kExtra : 0) | (clamp.sign ? mode::kSign : 0);
	}
	// Where an instruction's flags go (mVUupdateFlags); what it does not look
	// at is left out, so that the same code gives the same steps.
	uint32_t FlagBits(const OpInfo& op) const
	{
		uint32_t fl = 0;
		if (op.sFlag.doFlag)
		{
			fl |= flag::kStatus | (op.sFlag.doNonSticky ? flag::kNonSticky : 0) |
				  (static_cast<uint32_t>(op.sFlag.lastWrite) << flag::kStatusLastShift) |
				  (static_cast<uint32_t>(op.sFlag.write) << flag::kStatusWriteShift) | (V.overflowHack ? flag::kOverflowHack : 0);
		}
		if (op.mFlag.doFlag)
			fl |= flag::kMac | (static_cast<uint32_t>(op.mFlag.write) << flag::kMacWriteShift);
		return fl;
	}
	uint32_t FmacMode(const OpInfo& op, d::Second k, uint32_t clampOps) const
	{
		uint32_t m = (static_cast<uint32_t>(k) << mode::kSecondShift) | (clampOps << mode::kClampShift) | ClampBits();
		if (k == d::Second::Q && op.readQ)
			m |= mode::kReadQ;
		return m;
	}

	// ---- the upper instructions (microVU_Upper.inl) -----------------------------------------

	// setupFtReg's allocations: Ft's host register, and tempFt's (-1: none).
	struct FtRegs
	{
		int ft;
		int tempFt;
	};
	FtRegs SetupFt(const OpInfo& op, d::Second k, uint32_t clampOps, uint32_t dest, uint32_t ft)
	{
		const d::Clamp c = clamp;
		const bool single = d::Single(dest);
		switch (k)
		{
			case d::Second::Vector:
			{
				const bool willClamp = c.extra || ((clampOps & d::cFt) && !c.extra && (c.overflow || c.sign));
				if (single && dest != 8) // _XYZW_SS2
				{
					const int r = AllocXmm(static_cast<int>(ft), 0, static_cast<int>(dest));
					return {r, r};
				}
				if (willClamp)
				{
					const int r = AllocXmm(static_cast<int>(ft), 0, 0xf);
					return {r, r};
				}
				return {AllocXmm(static_cast<int>(ft)), -1};
			}
			case d::Second::Bc:
			{
				const int whole = AllocXmm(static_cast<int>(ft));
				const int r = AllocXmm();
				DoneXmm(whole);
				return {r, r};
			}
			case d::Second::I:
			{
				const int r = AllocXmm(33, 0, static_cast<int>(dest));
				return {r, r};
			}
			case d::Second::Q:
				break;
		}
		if (!c.extra && single && !op.readQ)
			return {kXmmPQ, -1};
		const int r = AllocXmm();
		return {r, r};
	}
	// MIN_MAX_SS and MIN_MAX_PS: their temporaries.
	void MinMaxTemps(bool single)
	{
		const int t1 = AllocXmm();
		const int t2 = single ? -1 : AllocXmm();
		DoneXmm(t1);
		if (t2 >= 0)
			DoneXmm(t2);
	}

	void FMACa(const OpInfo& op, d::Kind kind, d::Second k, bool toAcc, uint32_t clampOps, uint32_t code)
	{
		const uint32_t dest = (code >> 21) & 0xF, fd = (code >> 6) & 31, fs = (code >> 11) & 31, ft = (code >> 16) & 31;
		const bool single = d::Single(dest);
		const bool minMax = kind == d::Kind::Max || kind == d::Kind::Min;
		uint32_t m = FmacMode(op, k, clampOps) | static_cast<uint32_t>(kind) | (toAcc ? mode::kToAcc : 0);
		if (kind == d::Kind::AddI && single && V.addSubHack)
			m |= mode::kAddSubHack;
		if (kind == d::Kind::Sub && k == d::Second::Vector && fs == ft) // doSafeSub
		{
			const int r = AllocXmm(-1, toAcc ? 32 : static_cast<int>(fd), static_cast<int>(dest));
			FlagTemps(op, dest, false, false);
			DoneXmm(r);
			Emit(StepOp::FMACa, code, m, FlagBits(op));
			return;
		}
		// The host registers, as mVU_FMACa allocates them.
		const FtRegs f = SetupFt(op, k, clampOps, dest, ft);
		int sReg, accReg = -1;
		if (toAcc)
		{
			sReg = AllocXmm(static_cast<int>(fs), 0, static_cast<int>(dest));
			accReg = AllocXmm(dest == 0xf ? -1 : 32, 32, 0xf, false);
		}
		else
		{
			sReg = AllocXmm(static_cast<int>(fs), static_cast<int>(fd), static_cast<int>(dest));
		}
		if (minMax)
			MinMaxTemps(single);
		const bool swap = !single && (kind == d::Kind::Add || kind == d::Kind::Mul || kind == d::Kind::AddI) && Swapped(sReg, f.ft);
		if (toAcc)
		{
			FlagTemps(op, dest, true, f.tempFt >= 0);
			DoneXmm(accReg);
		}
		else if (!minMax)
		{
			FlagTemps(op, dest, f.tempFt >= 0, false);
		}
		DoneXmm(sReg);
		DoneXmm(f.ft);
		if (swap)
			m |= mode::kSwap;
		Emit(StepOp::FMACa, code, m, minMax ? 0 : FlagBits(op));
	}

	void FMACb(const OpInfo& op, bool subtract, d::Second k, uint32_t clampOps, uint32_t code) // MADDA, MSUBA
	{
		const uint32_t dest = (code >> 21) & 0xF, fs = (code >> 11) & 31, ft = (code >> 16) & 31;
		const bool single = d::Single(dest);
		const FtRegs f = SetupFt(op, k, clampOps, dest, ft);
		const int sReg = AllocXmm(static_cast<int>(fs), 0, static_cast<int>(dest));
		const int accReg = AllocXmm(32, 32, 0xf, false);
		const bool swapMul = !single && Swapped(sReg, f.ft);
		bool swapAdd = false;
		if (single || dest == 0xf)
		{
			swapAdd = !single && !subtract && Swapped(accReg, sReg);
			FlagTemps(op, dest, true, f.tempFt >= 0);
		}
		else
		{
			const int tempAcc = AllocXmm();
			swapAdd = !subtract && Swapped(tempAcc, sReg);
			FlagTemps(op, dest, true, f.tempFt >= 0);
			DoneXmm(tempAcc);
		}
		DoneXmm(accReg);
		DoneXmm(sReg);
		DoneXmm(f.ft);
		Emit(StepOp::FMACb, code,
			FmacMode(op, k, clampOps) | (subtract ? mode::kSubtract : 0) | (swapMul ? mode::kSwap : 0) | (swapAdd ? mode::kSwapAdd : 0), FlagBits(op));
	}

	void FMACc(const OpInfo& op, d::Second k, uint32_t clampOps, uint32_t code) // MADD
	{
		const uint32_t dest = (code >> 21) & 0xF, fd = (code >> 6) & 31, fs = (code >> 11) & 31, ft = (code >> 16) & 31;
		const bool single = d::Single(dest);
		const FtRegs f = SetupFt(op, k, clampOps, dest, ft);
		const int accReg = AllocXmm(32);
		const int sReg = AllocXmm(static_cast<int>(fs), static_cast<int>(fd), static_cast<int>(dest));
		const bool swapMul = !single && Swapped(sReg, f.ft);
		const bool swapAdd = !single && Swapped(sReg, accReg);
		FlagTemps(op, dest, f.tempFt >= 0, false);
		// In the clamp modes Extra the addition clamps both its operands where
		// they are (clampOp): ACC in the register that caches it, the
		// destination's component (moved to the first lane) or all four.
		if (clamp.extra)
			Clamped(accReg, single ? static_cast<int>(dest) : 0xf);
		DoneXmm(sReg);
		DoneXmm(f.ft);
		DoneXmm(accReg);
		Emit(StepOp::FMACc, code, FmacMode(op, k, clampOps) | (swapMul ? mode::kSwap : 0) | (swapAdd ? mode::kSwapAdd : 0), FlagBits(op));
	}

	void FMACd(const OpInfo& op, d::Second k, uint32_t clampOps, uint32_t code) // MSUB
	{
		const uint32_t dest = (code >> 21) & 0xF, fd = (code >> 6) & 31, fs = (code >> 11) & 31, ft = (code >> 16) & 31;
		const bool single = d::Single(dest);
		const FtRegs f = SetupFt(op, k, clampOps, dest, ft);
		const int sReg = AllocXmm(static_cast<int>(fs), 0, static_cast<int>(dest));
		const int dReg = AllocXmm(32, static_cast<int>(fd), static_cast<int>(dest));
		const bool swapMul = !single && Swapped(sReg, f.ft);
		FlagTemps(op, dest, true, f.tempFt >= 0);
		DoneXmm(dReg);
		DoneXmm(f.ft);
		DoneXmm(sReg);
		Emit(StepOp::FMACd, code, FmacMode(op, k, clampOps) | (swapMul ? mode::kSwap : 0), FlagBits(op));
	}

	bool Upper(const OpInfo& op, uint32_t code, uint32_t pair);
	bool Lower(const OpInfo& op, uint32_t code, uint32_t pair);
	bool LowerT3(const OpInfo& op, uint32_t code, uint32_t pair, int table);
	bool Execute(const OpInfo& op, uint64_t words, uint32_t pair);

	void DivSet(const OpInfo& op) // mVUdivSet
	{
		if (!op.doDivFlag)
			return;
		Emit(StepOp::DivSet, op.sFlag.write, op.sFlag.lastWrite, op.sFlag.doFlag ? 0 : 1);
	}

	// I, from the lower word of an I-bit pair (doIbit).
	void Ibit(uint32_t code, uint32_t pair)
	{
		if (ibitHack)
		{
			Emit(StepOp::IbitLive, pair);
			return;
		}
		uint32_t i = code;
		if (clamp.overflow && (i & 0x7fffffffu) >= 0x7f800000u)
			i = (0x80000000u & i) | 0x7f7fffffu;
		Emit(StepOp::IbitConst, i);
	}

	void XgkickDelay() // mVU_XGKICK_DELAY
	{
		FlushCallerSavedXmms();
		FlushCallerSavedGprs();
		Emit(StepOp::Xgkick);
	}
	// mVU_XGKICK_SYNC, with the XGKICK game fix: the host registers a call may
	// change emptied first (flushCallerSavedRegisters), as for any call.
	void XgkickSync(uint32_t cycles, bool flush)
	{
		FlushCallerSavedXmms();
		FlushCallerSavedGprs();
		Emit(StepOp::XgkickSync, cycles, flush ? 1 : 0);
	}

	// The address of a quadword: an address register and the instruction's
	// immediate, which with the I-bit game fix is read from micro memory as the
	// code runs.
	void EaOf(uint32_t reg, uint32_t code, uint32_t pair)
	{
		const uint32_t h = MoveVi(reg);
		if (ibitHack)
			Emit(StepOp::Ea, h, vu1 ? 1 : 0, 1, 0, pair);
		else
			Emit(StepOp::Ea, h, vu1 ? 1 : 0, 0, step::Imm11(code), 0);
	}

	const Vu& V;
	const ShadowBlock& b;
	std::vector<Step>& out;
	const bool vu1;
	const bool evil; // a block of one pair, run after a branch whose delay slot held another (isEvilBlock)
	const bool ibitHack;
	const d::Clamp clamp;
	std::string what_;
	uint32_t unknown_ = 0;

public:
	uint32_t unknown() const { return unknown_; }
};

bool Planner::Upper(const OpInfo& op, uint32_t code, uint32_t pair)
{
	using d::cACC;
	using d::cFs;
	using d::cFt;
	using K = d::Kind;
	using S = d::Second;
	const uint32_t dest = (code >> 21) & 0xF;
	const bool ps = dest == 0xF;
	const uint32_t op6 = code & 0x3f;
	const uint32_t fs = (code >> 11) & 31, ft = (code >> 16) & 31;
	if (op6 < 0x30)
	{
		const uint32_t col = op6 & 3;
		switch (op6 >> 2)
		{
			case 0x0: FMACa(op, K::Add, S::Bc, false, 0, code); return true; // ADDbc
			case 0x1: FMACa(op, K::Sub, S::Bc, false, ps ? (cFs | cFt) : 0, code); return true; // SUBbc
			case 0x2: FMACc(op, S::Bc, cFs, code); return true; // MADDbc (micro mode: MADDw too)
			case 0x3: FMACd(op, S::Bc, 0, code); return true; // MSUBbc
			case 0x4: FMACa(op, K::Max, S::Bc, false, 0, code); return true; // MAXbc
			case 0x5: FMACa(op, K::Min, S::Bc, false, 0, code); return true; // MINIbc
			case 0x6: FMACa(op, K::Mul, S::Bc, false, ps ? (cFs | cFt) : cFs, code); return true; // MULbc
			case 0x7:
				switch (col)
				{
					case 0: FMACa(op, K::Mul, S::Q, false, ps ? (cFs | cFt) : cFs, code); return true; // MULq
					case 1: FMACa(op, K::Max, S::I, false, 0, code); return true; // MAXi
					case 2: FMACa(op, K::Mul, S::I, false, ps ? (cFs | cFt) : cFs, code); return true; // MULi
					default: FMACa(op, K::Min, S::I, false, 0, code); return true; // MINIi
				}
			case 0x8:
				switch (col)
				{
					case 0: FMACa(op, K::Add, S::Q, false, 0, code); return true; // ADDq
					case 1: FMACc(op, S::Q, 0, code); return true; // MADDq
					case 2: FMACa(op, K::AddI, S::I, false, 0, code); return true; // ADDi
					default: FMACc(op, S::I, 0, code); return true; // MADDi
				}
			case 0x9:
				switch (col)
				{
					case 0: FMACa(op, K::Sub, S::Q, false, ps ? (cFs | cFt) : 0, code); return true; // SUBq
					case 1: FMACd(op, S::Q, 0, code); return true; // MSUBq
					case 2: FMACa(op, K::Sub, S::I, false, ps ? (cFs | cFt) : 0, code); return true; // SUBi
					default: FMACd(op, S::I, 0, code); return true; // MSUBi
				}
			case 0xA:
				switch (col)
				{
					case 0: FMACa(op, K::Add, S::Vector, false, 0, code); return true; // ADD
					case 1: FMACc(op, S::Vector, 0, code); return true; // MADD
					case 2: FMACa(op, K::Mul, S::Vector, false, ps ? (cFs | cFt) : cFs, code); return true; // MUL
					default: FMACa(op, K::Max, S::Vector, false, 0, code); return true; // MAX
				}
			default:
				switch (col)
				{
					case 0: FMACa(op, K::Sub, S::Vector, false, ps ? (cFs | cFt) : 0, code); return true; // SUB
					case 1: FMACd(op, S::Vector, 0, code); return true; // MSUB (micro mode: no clamp)
					case 2: // OPMSUB
					{
						const uint32_t fd = (code >> 6) & 31;
						const int tReg = AllocXmm(static_cast<int>(ft), 0, 0xf);
						const int sReg = AllocXmm(static_cast<int>(fs), 0, 0xf);
						const int accReg = AllocXmm(32, static_cast<int>(fd), static_cast<int>(dest));
						const bool swap = Swapped(sReg, tReg);
						DoneXmm(sReg);
						DoneXmm(tReg);
						FlagTemps(op, dest, false, false);
						DoneXmm(accReg);
						Emit(StepOp::Opmsub, code, ClampBits() | (swap ? mode::kSwap : 0), FlagBits(op));
						return true;
					}
					default: FMACa(op, K::Min, S::Vector, false, 0, code); return true; // MINI
				}
		}
	}
	if (op6 < 0x3C)
		return Unknown();

	const uint32_t row = (code >> 6) & 0x1f;
	const uint32_t col = op6 & 3;
	switch (row)
	{
		case 0: FMACa(op, K::Add, S::Bc, true, 0, code); return true; // ADDAbc
		case 1: FMACa(op, K::Sub, S::Bc, true, 0, code); return true; // SUBAbc
		case 2: FMACb(op, false, S::Bc, cFs, code); return true; // MADDAbc
		case 3: FMACb(op, true, S::Bc, 0, code); return true; // MSUBAbc
		case 4: // ITOF0/4/12/15
		{
			if (ft == 0)
				return true;
			DoneXmm(AllocXmm(static_cast<int>(fs), static_cast<int>(ft), static_cast<int>(dest), !(fs == ft && dest == 0xf)));
			static constexpr uint32_t kScale[4] = {0, 0x3D800000u, 0x39800000u, 0x38000000u};
			Emit(StepOp::Itof, code, kScale[col]);
			return true;
		}
		case 5: // FTOI0/4/12/15
		{
			if (ft == 0)
				return true;
			const int sReg = AllocXmm(static_cast<int>(fs), static_cast<int>(ft), static_cast<int>(dest), !(fs == ft && dest == 0xf));
			const int t1 = AllocXmm();
			DoneXmm(sReg);
			DoneXmm(t1);
			static constexpr uint32_t kScale[4] = {0, 0x41800000u, 0x45800000u, 0x47000000u};
			Emit(StepOp::Ftoi, code, kScale[col]);
			return true;
		}
		case 6: // MULAbc
			FMACa(op, K::Mul, S::Bc, true, col == 3 ? (ps ? (cFs | cFt) : cFs) : cFs, code);
			return true;
		default: break;
	}
	switch (col)
	{
		case 0:
			switch (row)
			{
				case 7: FMACa(op, K::Mul, S::Q, true, 0, code); return true; // MULAq
				case 8: FMACa(op, K::Add, S::Q, true, 0, code); return true; // ADDAq
				case 9: FMACa(op, K::Sub, S::Q, true, 0, code); return true; // SUBAq
				case 10: FMACa(op, K::Add, S::Vector, true, 0, code); return true; // ADDA
				case 11: FMACa(op, K::Sub, S::Vector, true, 0, code); return true; // SUBA
			}
			break;
		case 1:
			switch (row)
			{
				case 7: // ABS
					if (ft)
					{
						DoneXmm(AllocXmm(static_cast<int>(fs), static_cast<int>(ft), static_cast<int>(dest), !(fs == ft && dest == 0xf)));
						Emit(StepOp::Abs, code);
					}
					return true;
				case 8: FMACb(op, false, S::Q, 0, code); return true; // MADDAq
				case 9: FMACb(op, true, S::Q, 0, code); return true; // MSUBAq
				case 10: FMACb(op, false, S::Vector, 0, code); return true; // MADDA
				case 11: FMACb(op, true, S::Vector, 0, code); return true; // MSUBA
			}
			break;
		case 2:
			switch (row)
			{
				case 7: FMACa(op, K::Mul, S::I, true, 0, code); return true; // MULAi
				case 8: FMACa(op, K::Add, S::I, true, 0, code); return true; // ADDAi
				case 9: FMACa(op, K::Sub, S::I, true, 0, code); return true; // SUBAi
				case 10: FMACa(op, K::Mul, S::Vector, true, 0, code); return true; // MULA
				case 11: // OPMULA
				{
					const int tReg = AllocXmm(static_cast<int>(ft), 0, static_cast<int>(dest));
					const int sReg = AllocXmm(static_cast<int>(fs), 32, static_cast<int>(dest));
					const bool swap = Swapped(sReg, tReg);
					DoneXmm(tReg);
					FlagTemps(op, dest, false, false);
					DoneXmm(sReg);
					Emit(StepOp::Opmula, code, ClampBits() | (swap ? mode::kSwap : 0), FlagBits(op));
					return true;
				}
			}
			break;
		default:
			switch (row)
			{
				case 7: // CLIP
				{
					const int sReg = AllocXmm(static_cast<int>(fs), 0, 0xf);
					const int tReg = AllocXmm(static_cast<int>(ft), 0, 0x1);
					const int t1 = AllocXmm();
					const int t2 = AllocXmm();
					DoneXmm(sReg);
					DoneXmm(tReg);
					DoneXmm(t1);
					DoneXmm(t2);
					Emit(StepOp::Clip, code, op.cFlag.lastWrite, op.cFlag.write);
					return true;
				}
				case 8: FMACb(op, false, S::I, 0, code); return true; // MADDAi
				case 9: FMACb(op, true, S::I, 0, code); return true; // MSUBAi
				case 11: return true; // NOP
			}
			break;
	}
	return Unknown();
}

bool Planner::Lower(const OpInfo& op, uint32_t code, uint32_t pair)
{
	const uint32_t it = (code >> 16) & 0xF, is = (code >> 11) & 0xF, id = (code >> 6) & 0xF;
	const uint32_t ft = (code >> 16) & 31, fs = (code >> 11) & 31;
	const uint32_t dest = (code >> 21) & 0xF;
	const uint32_t lane = (dest & 8) ? 0 : ((dest & 4) ? 1 : ((dest & 2) ? 2 : 3));
	// The link of a BAL or JALR, on its way (t0).
	auto link = [&]() {
		if (!op.lOp.evilBranch)
			Emit(StepOp::T0Link, pair * 8 + 16);
		else
			Emit(StepOp::T0LinkEvil, evil ? 1 : 0);
	};
	// Where a B, BAL or conditional branch goes, from the block's start (branchAddr).
	const uint32_t target = pair * 8 + 8 + step::Imm11(code) * 8;

	switch (code >> 25)
	{
		// The address registers through moveVIToGPR (none for VI00); ILW and ISW
		// with VI00 take a constant address (mVUoptimizeConstantAddr), the same.
		case 0x00: // LQ
			EaOf(is, code, pair);
			DoneXmm(AllocXmm(-1, static_cast<int>(ft), static_cast<int>(dest)));
			if (!op.lOp.noWriteVF)
				Emit(StepOp::LoadQ, ft, dest);
			return true;
		case 0x01: // SQ
			EaOf(it, code, pair);
			DoneXmm(AllocXmm(static_cast<int>(fs), dest == 0xf ? -1 : 0, static_cast<int>(dest)));
			Emit(StepOp::StoreQ, fs, dest);
			return true;
		case 0x04: // ILW
			EaOf(is, code, pair);
			Emit(StepOp::T0Rd16, lane);
			WriteVi(op, it);
			return true;
		case 0x05: // ISW: all 32 bits of the host register (zero-extended if written in the block)
		{
			EaOf(is, code, pair);
			const int t = AllocGpr(static_cast<int>(it), -1, false, true);
			Emit(StepOp::Wr32, static_cast<uint32_t>(t), dest);
			Done(t);
			return true;
		}
		case 0x08: // IADDIU
		case 0x09: // ISUBIU
		{
			const bool add = (code >> 25) == 0x08;
			if (add && is == 0)
			{
				if (ibitHack)
					Emit(StepOp::T0Live, pair, 0);
				else
					Emit(StepOp::T0Const, step::Imm15(code));
				WriteVi(op, it);
				return true;
			}
			const int s = AllocGpr(static_cast<int>(is), static_cast<int>(it), op.lOp.backupVI);
			if (ibitHack)
				Emit(StepOp::ViAddLive, static_cast<uint32_t>(s), ViOf(s), pair, add ? 0 : 1);
			else
				Emit(StepOp::ViAddK, static_cast<uint32_t>(s), ViOf(s), add ? step::Imm15(code) : 0u - step::Imm15(code));
			Done(s);
			return true;
		}
		case 0x10: // FCEQ
			Emit(StepOp::T0Fceq, op.cFlag.read, code & 0xffffff);
			WriteVi(op, 1);
			return true;
		case 0x11: // FCSET
			Emit(StepOp::Fcset, op.cFlag.write, code & 0xffffff);
			return true;
		case 0x12: // FCAND
			Emit(StepOp::T0Fcand, op.cFlag.read, code & 0xffffff);
			WriteVi(op, 1);
			return true;
		case 0x13: // FCOR
			Emit(StepOp::T0Fcor, op.cFlag.read, code & 0xffffff);
			WriteVi(op, 1);
			return true;
		case 0x1C: // FCGET
			Emit(StepOp::T0Fcget, op.cFlag.read);
			WriteVi(op, it);
			return true;
		case 0x18: // FMEQ: all 32 bits of is's host register against the MAC flag
		case 0x1A: // FMAND
		case 0x1B: // FMOR
		{
			const int t = AllocGpr(static_cast<int>(is), static_cast<int>(it), op.lOp.backupVI);
			Emit(StepOp::Fmop, static_cast<uint32_t>(t), ViOf(t), op.mFlag.read, (code >> 25) == 0x18 ? 0 : (code >> 25) == 0x1A ? 1 : 2);
			Done(t);
			return true;
		}
		case 0x14: // FSEQ: the status flag, its groups set whole, compared with the immediate
		{
			const uint32_t imm12 = (((code >> 21) & 1) << 11) | (code & 0x7ff);
			uint32_t imm = 0;
			if (imm12 & 0x0001) imm |= 0x0000f00; // Z
			if (imm12 & 0x0002) imm |= 0x000f000; // S
			if (imm12 & 0x0004) imm |= 0x0010000; // U
			if (imm12 & 0x0008) imm |= 0x0020000; // O
			if (imm12 & 0x0010) imm |= 0x0040000; // I
			if (imm12 & 0x0020) imm |= 0x0080000; // D
			if (imm12 & 0x0040) imm |= 0x000000f; // ZS
			if (imm12 & 0x0080) imm |= 0x00000f0; // SS
			if (imm12 & 0x0100) imm |= 0x0400000; // US
			if (imm12 & 0x0200) imm |= 0x0800000; // OS
			if (imm12 & 0x0400) imm |= 0x1000000; // IS
			if (imm12 & 0x0800) imm |= 0x2000000; // DS
			Emit(StepOp::T0Fseq, op.sFlag.read, imm);
			WriteVi(op, it);
			return true;
		}
		case 0x15: // FSSET: the sticky bits from the immediate
		{
			const uint32_t imm12 = (((code >> 21) & 1) << 11) | (code & 0x7ff);
			uint32_t imm = 0;
			if (imm12 & 0x0040) imm |= 0x000000f; // ZS
			if (imm12 & 0x0080) imm |= 0x00000f0; // SS
			if (imm12 & 0x0100) imm |= 0x0400000; // US
			if (imm12 & 0x0200) imm |= 0x0800000; // OS
			if (imm12 & 0x0400) imm |= 0x1000000; // IS
			if (imm12 & 0x0800) imm |= 0x2000000; // DS
			Emit(StepOp::Fsset, op.sFlag.write, op.sFlag.lastWrite, (op.sFlag.doFlag || op.doDivFlag) ? 0 : 1, imm);
			return true;
		}
		case 0x16: // FSAND
		case 0x17: // FSOR
		{
			const uint32_t imm12 = (((code >> 21) & 1) << 11) | (code & 0x7ff);
			Emit((code >> 25) == 0x16 ? StepOp::T0Fsand : StepOp::T0Fsor, op.sFlag.read, imm12);
			WriteVi(op, it);
			return true;
		}
		case 0x20: // B: the block's end does it, but where a branch is in another's delay slot
		case 0x21: // BAL
		{
			if ((code >> 25) == 0x21)
			{
				link();
				WriteVi(op, it);
			}
			const uint32_t vars = (op.lOp.badBranch ? 2u : 0u) | (op.lOp.evilBranch ? (evil ? 8u : 4u) : 0u);
			if (vars)
				Emit(StepOp::BranchRel, vars, target);
			return true;
		}
		case 0x24: // JR
		case 0x25: // JALR
		{
			// normJumpPass2
			Emit(StepOp::T0Jump, MoveVi(is));
			Emit(StepOp::BranchT, (op.lOp.evilBranch ? (evil ? 8u : 4u) : 1u) | (op.lOp.badBranch ? 2u : 0u));
			if ((code >> 25) == 0x25)
			{
				link();
				WriteVi(op, it);
			}
			return true;
		}
		case 0x28: // IBEQ
		case 0x29: // IBNE
		case 0x2C: // IBLTZ
		case 0x2D: // IBGTZ
		case 0x2E: // IBLEZ
		case 0x2F: // IBGEZ
		{
			// Compared as 16 bits at the block's end (condBranch), so the high
			// halves do not matter; the allocations do.
			if (op.lOp.memReadIs)
				Emit(StepOp::T0Backup);
			else
				Emit(StepOp::T0FromH, MoveVi(is));
			if ((code >> 25) <= 0x29)
			{
				if (op.lOp.memReadIt)
				{
					Emit(StepOp::T0XorBackup);
				}
				else
				{
					const int t = AllocGpr(static_cast<int>(it));
					Emit(StepOp::T0XorH, static_cast<uint32_t>(t));
					Done(t);
				}
			}
			// condEvilBranch, where a branch is in another's delay slot: where
			// each of the two goes.
			const uint32_t kind = (!op.lOp.badBranch && !op.lOp.evilBranch) ? 0 : op.lOp.badBranch ? 1 : evil ? 2 : 3;
			if (kind == 0)
				Emit(StepOp::CondSet, 0, 0, 0, 0);
			else
				Emit(StepOp::CondSet, kind, code >> 25, target, pair * 8 + 16);
			return true;
		}
		case 0x40:
			switch (code & 0x3f)
			{
				case 0x30: // IADD
					if (is == 0 || it == 0)
					{
						const int s = AllocGpr(static_cast<int>(is ? is : it), -1);
						const int dst = AllocGpr(-1, static_cast<int>(id), op.lOp.backupVI);
						Emit(StepOp::ViMove, static_cast<uint32_t>(dst), ViOf(dst), static_cast<uint32_t>(s));
						Done(dst);
						Done(s);
						return true;
					}
					[[fallthrough]];
				case 0x34: // IAND
				case 0x35: // IOR
				{
					const int t = AllocGpr(static_cast<int>(it), -1);
					const int s = AllocGpr(static_cast<int>(is), static_cast<int>(id), op.lOp.backupVI);
					const uint32_t low = code & 0x3f;
					Emit(StepOp::ViAlu, static_cast<uint32_t>(s), static_cast<uint32_t>(t), ViOf(s),
						low == 0x30 ? 0 : (it == is) ? 4 : (low == 0x34 ? 2 : 3));
					Done(s);
					Done(t);
					return true;
				}
				case 0x31: // ISUB
					if (it != is)
					{
						const int t = AllocGpr(static_cast<int>(it), -1);
						const int s = AllocGpr(static_cast<int>(is), static_cast<int>(id), op.lOp.backupVI);
						Emit(StepOp::ViAlu, static_cast<uint32_t>(s), static_cast<uint32_t>(t), ViOf(s), 1);
						Done(s);
						Done(t);
					}
					else
					{
						Emit(StepOp::T0Const, 0);
						WriteVi(op, id);
					}
					return true;
				case 0x32: // IADDI: the immediate sign-extended to 32 bits
				{
					if (is == 0)
					{
						if (ibitHack)
							Emit(StepOp::T0Live, pair, 2);
						else
							Emit(StepOp::T0Const, step::Imm5(code));
						WriteVi(op, it);
						return true;
					}
					const int s = AllocGpr(static_cast<int>(is), static_cast<int>(it), op.lOp.backupVI);
					if (ibitHack)
						Emit(StepOp::ViAddLive, static_cast<uint32_t>(s), ViOf(s), pair, 2);
					else
						Emit(StepOp::ViAddK, static_cast<uint32_t>(s), ViOf(s), step::Imm5(code));
					Done(s);
					return true;
				}
				case 0x3C:
				case 0x3D:
				case 0x3E:
				case 0x3F:
				{
					const int table = static_cast<int>(code & 3);
					LowerXmm(op, code, table, (code >> 6) & 0x1f);
					return LowerT3(op, code, pair, table);
				}
			}
			break;
	}
	return Unknown();
}

bool Planner::LowerT3(const OpInfo& op, uint32_t code, uint32_t pair, int table)
{
	const uint32_t row = (code >> 6) & 0x1f;
	const uint32_t it = (code >> 16) & 0xF, is = (code >> 11) & 0xF;
	const uint32_t ft = (code >> 16) & 31, fs = (code >> 11) & 31;
	const uint32_t dest = (code >> 21) & 0xF;
	const uint32_t fsf = (code >> 21) & 3;
	const uint32_t lane = (dest & 8) ? 0 : ((dest & 4) ? 1 : ((dest & 2) ? 2 : 3));
	const uint32_t vu1Bit = vu1 ? 1 : 0;
	const uint32_t qMode = ClampBits() | (op.writeQ ? mode::kWriteQ : 0);
	// The EFU's instructions: P to its own instance. VU0 has no EFU.
	auto efu = [&](EfuOp which) {
		if (vu1)
			Emit(StepOp::Efu, static_cast<uint32_t>(which), code,
				ClampBits() | (op.writeP ? mode::kWriteP : 0) | ((which == EfuOp::Esum && esumSwap_) ? mode::kSwap : 0));
		return true;
	};

	switch (table)
	{
		case 0:
			switch (row)
			{
				case 12: Emit(StepOp::Move, code); return true; // MOVE
				case 13: // LQI
				{
					if (is)
					{
						const int r = AllocGpr(static_cast<int>(is), static_cast<int>(is), op.lOp.backupVI);
						Emit(StepOp::EaH, static_cast<uint32_t>(r), vu1Bit, 1);
						Emit(StepOp::ViAddK, static_cast<uint32_t>(r), ViOf(r), 1);
						Done(r);
					}
					else
					{
						Emit(StepOp::EaZero, vu1Bit);
					}
					if (!op.lOp.noWriteVF)
					{
						DoneXmm(AllocXmm(-1, static_cast<int>(ft), static_cast<int>(dest)));
						Emit(StepOp::LoadQ, ft, dest);
					}
					return true;
				}
				case 14: Emit(StepOp::Div, code, qMode); return true; // DIV
				case 15: // MTIR: the whole float in the host register
				{
					const int s = AllocXmm(static_cast<int>(fs), 0, 1 << (3 - fsf));
					Emit(StepOp::T0VfLane, fs, fsf);
					WriteVi(op, it);
					DoneXmm(s);
					return true;
				}
				case 16: // RNEXT: the next of R's sequence
				{
					const int temp = AllocGpr(); // a temporary for it
					if (!op.lOp.noWriteVF)
						DoneXmm(AllocXmm(-1, static_cast<int>(ft), static_cast<int>(dest)));
					Emit(StepOp::Rnext, code, op.lOp.noWriteVF ? 1 : 0);
					Done(temp);
					return true;
				}
				case 25: // MFP
					if (vu1)
						Emit(StepOp::Mfp, code, op.readP ? 1 : 0);
					return true;
				case 26: // XTOP
					if (vu1)
					{
						Emit(StepOp::T0Vif, 0);
						WriteVi(op, it);
					}
					return true;
				case 27: // XGKICK
					if (!vu1)
						return true;
					// With the game fix the transfer still on its way is made whole
					// first, as if 99 cycles had passed (mVU_XGKICK_SYNC); the new one
					// is begun where without it its address waits (VIxgkick) for the
					// transfer that mVU_XGKICK_DELAY makes at once.
					if (V.settings.xgkickHack)
						XgkickSync(99, true);
					if (op.doXGKICK)
						XgkickDelay();
					{
						const int r = AllocGpr(static_cast<int>(is), -1);
						Emit(V.settings.xgkickHack ? StepOp::XgkickStart : StepOp::SetXgkick, static_cast<uint32_t>(r));
						Done(r);
					}
					return true;
				case 28: return efu(EfuOp::Esadd);
				case 29: return efu(EfuOp::EatanXY);
				case 30: return efu(EfuOp::Esqrt);
				case 31: return efu(EfuOp::Esin);
			}
			break;
		case 1:
			switch (row)
			{
				case 12: Emit(StepOp::Mr32, code); return true; // MR32
				case 13: // SQI
				{
					if (it)
					{
						const int r = AllocGpr(static_cast<int>(it), static_cast<int>(it), op.lOp.backupVI);
						Emit(StepOp::EaH, static_cast<uint32_t>(r), vu1Bit, 0);
						Emit(StepOp::ViAddK, static_cast<uint32_t>(r), ViOf(r), 1);
						Done(r);
					}
					else
					{
						Emit(StepOp::EaZero, vu1Bit);
					}
					DoneXmm(AllocXmm(static_cast<int>(fs), dest == 0xf ? -1 : 0, static_cast<int>(dest)));
					Emit(StepOp::StoreQ, fs, dest);
					return true;
				}
				case 14: Emit(StepOp::Sqrt, code, qMode); return true; // SQRT
				case 15: // MFIR: sign-extends the host register in place, saying nothing
				{
					const int t = AllocXmm(-1, static_cast<int>(ft), static_cast<int>(dest));
					uint32_t h = kNone;
					if (is)
					{
						const int r = AllocGpr(static_cast<int>(is), -1);
						h = static_cast<uint32_t>(r);
						Done(r);
					}
					DoneXmm(t);
					Emit(StepOp::Mfir, h, code);
					return true;
				}
				case 16: // RGET
					if (!op.lOp.noWriteVF)
						Emit(StepOp::Rget, code);
					return true;
				case 26: // XITOP
					Emit(StepOp::T0Vif, vu1 ? 2 : 1);
					WriteVi(op, it);
					return true;
				case 28: return efu(EfuOp::Ersadd);
				case 29: return efu(EfuOp::EatanXZ);
				case 30: return efu(EfuOp::Ersqrt);
				case 31: return efu(EfuOp::Eatan);
			}
			break;
		case 2:
			switch (row)
			{
				case 13: // LQD: the address register decremented first
				{
					if (is || !vu1)
					{
						const int r = AllocGpr(static_cast<int>(is), static_cast<int>(is), op.lOp.backupVI); // VU0's VI00: a temporary
						Emit(StepOp::ViAddK, static_cast<uint32_t>(r), ViOf(r), 0xffffffffu);
						Emit(StepOp::EaH, static_cast<uint32_t>(r), vu1Bit, 1);
						Done(r);
					}
					else
					{
						Emit(StepOp::EaFixed); // as microVU addresses it
					}
					if (!op.lOp.noWriteVF)
					{
						DoneXmm(AllocXmm(-1, static_cast<int>(ft), static_cast<int>(dest)));
						Emit(StepOp::LoadQ, ft, dest);
					}
					return true;
				}
				case 14: Emit(StepOp::Rsqrt, code, qMode); return true; // RSQRT
				case 15: // ILWR
					Emit(StepOp::Ea, MoveVi(is), vu1Bit, 0, 0, 0);
					Emit(StepOp::T0Rd16, lane);
					WriteVi(op, it);
					return true;
				case 16: Emit(StepOp::Rinit, code); return true; // RINIT
				case 28: return efu(EfuOp::Eleng);
				case 29: return efu(EfuOp::Esum);
				case 30: return efu(EfuOp::Ercpr);
				case 31: return efu(EfuOp::Eexp);
			}
			break;
		default:
			switch (row)
			{
				case 13: // SQD: the address register decremented first
				{
					if (it || !vu1)
					{
						const int r = AllocGpr(static_cast<int>(it), static_cast<int>(it), op.lOp.backupVI); // VU0's VI00: a temporary
						Emit(StepOp::ViAddK, static_cast<uint32_t>(r), ViOf(r), 0xffffffffu);
						Emit(StepOp::EaH, static_cast<uint32_t>(r), vu1Bit, 0);
						Done(r);
					}
					else
					{
						Emit(StepOp::EaFixed); // as microVU addresses it
					}
					DoneXmm(AllocXmm(static_cast<int>(fs), dest == 0xf ? -1 : 0, static_cast<int>(dest)));
					Emit(StepOp::StoreQ, fs, dest);
					return true;
				}
				case 14: return true; // WAITQ: its stall is the analysis'
				case 15: // ISWR
				{
					Emit(StepOp::Ea, MoveVi(is), vu1Bit, 0, 0, 0);
					const int r = AllocGpr(static_cast<int>(it), -1, false, true); // all 32 bits, as ISW
					Emit(StepOp::Wr32, static_cast<uint32_t>(r), dest);
					Done(r);
					return true;
				}
				case 16: Emit(StepOp::Rxor, code); return true; // RXOR
				case 28: return efu(EfuOp::Erleng);
				case 30: return true; // WAITP
			}
			break;
	}
	return Unknown();
}

bool Planner::Execute(const OpInfo& op, uint64_t words, uint32_t pair) // mVUexecuteInstruction
{
	const uint32_t lower = static_cast<uint32_t>(words);
	const uint32_t upper = static_cast<uint32_t>(words >> 32);
	if (op.lOp.isNOP)
	{
		if (!Upper(op, upper, pair))
			return false;
		DivSet(op);
		if (op.uOp.iBit)
			Ibit(lower, pair);
		return true;
	}
	if (!op.swapOps)
	{
		if (!Upper(op, upper, pair))
			return false;
		DivSet(op);
		return Lower(op, lower, pair);
	}
	if (op.backupVF && !op.lOp.noWriteVF)
	{
		// doSwapOp: the lower instruction first, the upper reading the register
		// as it was, then the lower's result written over it whole.
		const uint32_t reg = op.lOp.VF_write.reg;
		const int t1 = AllocXmm(static_cast<int>(reg));
		const int t2 = AllocXmm();
		DoneXmm(t1);
		if (reg)
			Emit(StepOp::VfSave, reg);
		if (!Lower(op, lower, pair))
			return false;
		DoneXmm(AllocXmm(static_cast<int>(reg), static_cast<int>(reg), 0xf, false));
		if (reg)
			Emit(StepOp::VfSwap, reg);
		if (!Upper(op, upper, pair))
			return false;
		DivSet(op);
		DoneXmm(AllocXmm(-1, static_cast<int>(reg), 0xf));
		DoneXmm(t2);
		if (reg)
			Emit(StepOp::VfRestore, reg);
		return true;
	}
	if (!Lower(op, lower, pair))
		return false;
	if (!Upper(op, upper, pair))
		return false;
	DivSet(op);
	return true;
}

struct ShadowBlock;
BlockFn BlockFnOf(const ShadowBlock& b);

// What a block's code is given of it (Link), worked out once from its
// analysis: how it is carried out and the blocks after it; and which
// instances the flag registers take when the program stops or ends there.
void FinishBlock(ShadowBlock& b)
{
	const Block& a = b.a;
	b.cycles = a.cycles;
	b.base = a.startPC;
	b.pairs = a.count;
	b.stop = b.exit == Exit::Unsupported || !b.unsupported.empty() || !b.plan;
	b.fn = BlockFnOf(b);
	b.condOp = a.count >= 2 ? static_cast<uint8_t>(static_cast<uint32_t>(a.words[a.count - 2]) >> 25) : 0;
	const bool leaves = b.plan && !b.plan->steps.empty() && b.plan->steps.back().op == StepOp::Leave;
	b.leave = leaves ? static_cast<uint8_t>(b.plan->steps.back().o[0]) : 0;
	b.setup = leaves ? b.plan->steps.back().o[2] : 0;
	b.next[0] = b.notTaken;
	b.next[1] = b.taken;

	const mvu::FlagCycles& mFC = a.flagCycles;
	const int* const flags[3] = {mFC.xStatus, mFC.xMac, mFC.xClip};
	for (int k = 0; k < 3; k++)
	{
		b.lastInst[0][k] = static_cast<uint8_t>(LastFlagInst(b.pState, flags[k], k, false));
		b.lastInst[1][k] = static_cast<uint8_t>(LastFlagInst(b.pState, flags[k], k, true));
	}
}

void MakeISteps(PlanRecord& record, int vu);

// A block's plan, made when the block is compiled: its own record if no block
// before it had the same, and the compiled function a build has for it.
// (The block listed with its plan by a function of its own, so that planning
// a block, and Compile() with it, is the code it was: docs/adr/0102.)
[[gnu::noinline]] void ListWithPlan(ShadowBlock& b)
{
	b.plan->blocks.push_back(&b);
}

// A plan was made: one that no build has compiled is for TakeNew(), which asks
// on the CPU thread. (A function of its own, as ListWithPlan().)
[[gnu::noinline]] void NoteMade(int vu, PlanRecord* record)
{
	s_plans_made[vu].fetch_add(1, std::memory_order_relaxed);
	if (record->fn)
		return;
	std::lock_guard lock(s_hand_mutex);
	s_made[vu].push_back(record);
}

void PlanBlock(Vu& V, ShadowBlock& b)
{
	b.plan = nullptr;
	if (b.exit == Exit::Unsupported || !b.unsupported.empty())
	{
		FinishBlock(b);
		return; // a block the run stops at
	}
	std::vector<Step> steps;
	steps.reserve(b.a.count * 4);
	std::string what;
	Planner planner(V, b, steps);
	if (!planner.Run(what))
	{
		b.unsupported = what;
		FinishBlock(b);
		return;
	}
	V.stats.unknown += planner.unknown();
	const PlanKey key = planKey(V.index, steps.data(), steps.size());
	auto it = V.plans.find(key);
	if (it == V.plans.end())
	{
		auto record = std::make_unique<PlanRecord>();
		record->key = key;
		record->steps = std::move(steps);
		record->at = b.a.startPC;
		record->words = b.a.words;
		MakeISteps(*record, V.index);
		if (s_useCompiled)
		{
			const auto compiled = s_compiled[V.index].find(key);
			if (compiled != s_compiled[V.index].end())
			{
				record->fn = compiled->second;
				record->has_fn.store(true, std::memory_order_relaxed);
			}
		}
		it = V.plans.emplace(key, std::move(record)).first;
		NoteMade(V.index, it->second.get());
	}
	b.plan = it->second.get();
	ListWithPlan(b);
	FinishBlock(b);
}

// Every block of the record takes its plan's compiled function again: after
// the compiled blocks the host has, or whether they are used, changed.
void TakeCompiled(Vu& V)
{
	for (auto& [key, record] : V.plans)
	{
		const auto found = s_compiled[V.index].find(key);
		record->fn = (s_useCompiled && found != s_compiled[V.index].end()) ? found->second : nullptr;
		record->has_fn.store(record->fn != nullptr, std::memory_order_relaxed);
		// (Compiled without TakeNew(): no longer for it to give.)
		if (record->fn)
			record->taken = true;
	}
	for (const std::unique_ptr<Program>& prog : V.owned)
	{
		for (const std::unique_ptr<BlockManager>& bm : prog->block)
		{
			if (bm)
				bm->forEach([](ShadowBlock& b) { b.fn = BlockFnOf(b); });
		}
	}
}

ShadowBlock* Compile(Vu& V, uint32_t startPC, const PipeState& pState, bool fromLp)
{
	ShadowBlock* b = CompileBlock(V, startPC, pState, fromLp);
	PlanBlock(V, *b);
	return b;
}

// ---- carrying a plan out ---------------------------------------------------------------------

// A plan's steps, one after the other (ps2n/vu_ops.h), up to its last, Leave.
// 0, or 1 + which of the block's T bits ended the program.
uint32_t Exec(Ctx& c, const Step* s, const Step* end)
{
	step::Mem a{c};
	// The loop's head, where every step goes on to the next and is dispatched
	// (the switch's indirect jump), is a block of about 30 bytes, the hottest of
	// a first session. Across a cache line it made one 3.5% slower
	// (docs/adr/0077): aligned, it fits in one 32-byte window however a profile
	// lays the function out.
	[[clang::code_align(32)]] for (; s != end; ++s)
	{
		const uint32_t* o = s->o;
		switch (s->op)
		{
#define PS2N_VU_ARGS0
#define PS2N_VU_ARGS1 , o[0]
#define PS2N_VU_ARGS2 , o[0], o[1]
#define PS2N_VU_ARGS3 , o[0], o[1], o[2]
#define PS2N_VU_ARGS4 , o[0], o[1], o[2], o[3]
#define PS2N_VU_ARGS5 , o[0], o[1], o[2], o[3], o[4]
#define PS2N_VU_STEP(name, operands) \
	case StepOp::name: \
		step::name(a PS2N_VU_ARGS##operands); \
		break;
#define PS2N_VU_STEP_CONTROL(name, operands)
#include "ps2n/vu_steps.inc"
#undef PS2N_VU_STEP_CONTROL
#undef PS2N_VU_STEP
#undef PS2N_VU_ARGS0
#undef PS2N_VU_ARGS1
#undef PS2N_VU_ARGS2
#undef PS2N_VU_ARGS3
#undef PS2N_VU_ARGS4
#undef PS2N_VU_ARGS5
			case StepOp::TBit:
				if (step::TBit(a, o[0], o[1]))
					return o[0] + 1;
				break;
			case StepOp::Leave: // the block's end: the caller's
			case StepOp::Count:
				return 0;
		}
	}
	return 0;
}

// ---- a plan's IStep form, carried out ---------------------------------------------------------

// Whether InterpretBlock carries a plan out by its IStep form (the default),
// or by Exec's loop over its steps, the reference the IStep form is held to
// (docs/adr/0080).
bool s_threaded = true;

// Whether a plan's IStep form takes the functions made for a step's modes
// where it has them (the default), or the step's own for every step: to time
// the one against the other. Read when a plan is made.
bool s_madeForModes = true;

// Whether a plan's IStep form carries two steps that come one after the other
// by one function where it has one for them (IStepPairOf; the default), or each
// by its own: to time the one against the other. Read when a plan is made.
bool s_pairs = true;

#if defined(__clang__)
// A step's function going on to the next step's, in the place of returning:
// a jump, so that a block of any length takes no more of the host's stack.
#define PS2N_VU_ISTEP_NEXT(a, s) [[clang::musttail]] return (s)[1].fn((a), (s) + 1)
// Each at the start of a 64-byte line: where code lies changed the speed of
// the same steps by 5% (docs/adr/0077).
#define PS2N_VU_ISTEP_PLACE __attribute__((aligned(64)))

// The function of each kind of step: the step's own (ps2n/vu_ops.h), on the
// interpreter's accessor, with the operands the plan gave it.
namespace istep
{
#define PS2N_VU_IARGS0
#define PS2N_VU_IARGS1 , s->o[0]
#define PS2N_VU_IARGS2 , s->o[0], s->o[1]
#define PS2N_VU_IARGS3 , s->o[0], s->o[1], s->o[2]
#define PS2N_VU_IARGS4 , s->o[0], s->o[1], s->o[2], s->o[3]
#define PS2N_VU_IARGS5 , s->o[0], s->o[1], s->o[2], s->o[3], s->o[4]
#define PS2N_VU_STEP(name, operands) \
	PS2N_VU_ISTEP_PLACE uint32_t PS2N_VU_CC name(step::Mem& a, const IStep* s) \
	{ \
		step::name(a PS2N_VU_IARGS##operands); \
		PS2N_VU_ISTEP_NEXT(a, s); \
	}
#define PS2N_VU_STEP_CONTROL(name, operands)
#include "ps2n/vu_steps.inc"
#undef PS2N_VU_STEP_CONTROL
#undef PS2N_VU_STEP
#undef PS2N_VU_IARGS0
#undef PS2N_VU_IARGS1
#undef PS2N_VU_IARGS2
#undef PS2N_VU_IARGS3
#undef PS2N_VU_IARGS4
#undef PS2N_VU_IARGS5

	PS2N_VU_ISTEP_PLACE uint32_t PS2N_VU_CC TBit(step::Mem& a, const IStep* s)
	{
		if (step::TBit(a, s->o[0], s->o[1]))
			return s->o[0] + 1;
		PS2N_VU_ISTEP_NEXT(a, s);
	}

	// The block's end: the caller's.
	PS2N_VU_ISTEP_PLACE uint32_t PS2N_VU_CC Leave(step::Mem&, const IStep*)
	{
		return 0;
	}

	// ---- the upper instructions' steps, made for their modes ----

	// An upper instruction's step (FMACa to FMACd) asks, every time it runs,
	// which of its kinds it is, where its second operand comes from, whether
	// its result goes to ACC, and how the VU clamp mode clamps each operation.
	// For a step in the clamp modes None and Normal (PCSX2's default), a
	// function of its own for each of those, made by the compiler from the same
	// step with those bits as constants (the unchanged mode operand's bits in
	// `kFold` replaced by `Mode`, which MakeISteps has found them to be); and one
	// for a step that sets no flags, and one for a step that writes all four
	// components. What else the mode says (the operands clamped first, the
	// sources swapped, which Q) is still asked.
	inline constexpr uint32_t kClampModeBits = mode::kOverflow | mode::kExtra | mode::kSign;
	inline constexpr uint32_t kSecondBits = 3u << mode::kSecondShift;

	template <StepOp Op>
	inline constexpr uint32_t kFold = Op == StepOp::FMACa ? (mode::kKindMask | kSecondBits | mode::kToAcc | kClampModeBits)
								 : Op == StepOp::FMACb ? (kSecondBits | mode::kSubtract | kClampModeBits)
													   : (kSecondBits | kClampModeBits);

	// How many forms of each in one clamp mode: FMACa's kinds (6), second
	// operands (4) and whether to ACC (2); FMACb's second operands and whether
	// it subtracts; FMACc's and FMACd's second operands. Then as many again
	// for the other clamp mode: None first, Normal after.
	template <StepOp Op>
	inline constexpr uint32_t kFormsInMode = Op == StepOp::FMACa ? 6 * 4 * 2 : Op == StepOp::FMACb ? 4 * 2 : 4;
	template <StepOp Op>
	inline constexpr uint32_t kForms = 2 * kFormsInMode<Op>;

	// The mode bits of form `form`.
	template <StepOp Op>
	constexpr uint32_t ModeOfForm(uint32_t form)
	{
		const uint32_t clamp = form >= kFormsInMode<Op> ? mode::kOverflow : 0u;
		form %= kFormsInMode<Op>;
		if constexpr (Op == StepOp::FMACa)
			return (form % 6) | ((form / 6) % 4) << mode::kSecondShift | ((form / 24) ? mode::kToAcc : 0u) | clamp;
		else if constexpr (Op == StepOp::FMACb)
			return (form % 4) << mode::kSecondShift | ((form / 4) ? mode::kSubtract : 0u) | clamp;
		else
			return form << mode::kSecondShift | clamp;
	}

	// The form of mode bits `m`, or kForms<Op> where there is none.
	template <StepOp Op>
	uint32_t FormOfMode(uint32_t m)
	{
		uint32_t form;
		const uint32_t clamp = m & kClampModeBits;
		if (clamp == 0)
			form = 0;
		else if (clamp == mode::kOverflow)
			form = kFormsInMode<Op>;
		else
			return kForms<Op>;
		const uint32_t second = (m >> mode::kSecondShift) & 3;
		if constexpr (Op == StepOp::FMACa)
		{
			const uint32_t kind = m & mode::kKindMask;
			if (kind >= 6)
				return kForms<Op>;
			form += kind + 6 * second + ((m & mode::kToAcc) ? 24 : 0);
		}
		else if constexpr (Op == StepOp::FMACb)
		{
			form += second + ((m & mode::kSubtract) ? 4 : 0);
		}
		else
		{
			form += second;
		}
		return ModeOfForm<Op>(form) == (m & kFold<Op>) ? form : kForms<Op>;
	}

	// `Dest`: the components the step writes, made constant bits of its code
	// (x 8, y 4, z 2, w 1), or 0 where the code says which.
	template <StepOp Op, uint32_t Mode, bool Flags, uint32_t Dest>
	PS2N_VU_ISTEP_PLACE uint32_t PS2N_VU_CC Fmac(step::Mem& a, const IStep* s)
	{
		const uint32_t code = Dest ? ((s->o[0] & ~(0xFu << 21)) | (Dest << 21)) : s->o[0];
		const uint32_t m = (s->o[1] & ~kFold<Op>) | Mode;
		const uint32_t fl = Flags ? s->o[2] : 0u;
		if constexpr (Op == StepOp::FMACa)
			step::FMACa(a, code, m, fl);
		else if constexpr (Op == StepOp::FMACb)
			step::FMACb(a, code, m, fl);
		else if constexpr (Op == StepOp::FMACc)
			step::FMACc(a, code, m, fl);
		else
			step::FMACd(a, code, m, fl);
		PS2N_VU_ISTEP_NEXT(a, s);
	}

	// By form, then flags or none, then all four components or not.
	template <StepOp Op, size_t... I>
	constexpr std::array<IStepFn, sizeof...(I)> FmacFns(std::index_sequence<I...>)
	{
		return {{&Fmac<Op, ModeOfForm<Op>(static_cast<uint32_t>(I / 4)), ((I / 2) % 2) != 0, (I % 2) != 0 ? 0xFu : 0u>...}};
	}
	template <StepOp Op>
	inline constexpr auto kFmacFns = FmacFns<Op>(std::make_index_sequence<kForms<Op> * 4>{});

	// By form: for a step that writes x, y and z and updates no flag, the
	// commonest kind of VU1's steps in Killzone's first fight (docs/adr/0095).
	template <StepOp Op, size_t... I>
	constexpr std::array<IStepFn, sizeof...(I)> FmacXyzFns(std::index_sequence<I...>)
	{
		return {{&Fmac<Op, ModeOfForm<Op>(static_cast<uint32_t>(I)), false, 0xEu>...}};
	}
	template <StepOp Op>
	inline constexpr auto kFmacXyzFns = FmacXyzFns<Op>(std::make_index_sequence<kForms<Op>>{});

	// The function made for this upper instruction's step, or null. `xyz`: the
	// step writes x, y and z and updates no flag, and takes the one made for
	// that (ForXyz).
	template <StepOp Op>
	IStepFn FmacFnOf(const Step& s, bool xyz)
	{
		const uint32_t form = FormOfMode<Op>(s.o[1]);
		if (form >= kForms<Op>)
			return nullptr;
		if (xyz)
			return kFmacXyzFns<Op>[form];
		const bool flags = s.o[2] != 0, allFour = ((s.o[0] >> 21) & 0xF) == 0xF;
		return kFmacFns<Op>[form * 4 + (flags ? 2 : 0) + (allFour ? 1 : 0)];
	}
} // namespace istep

// Whether step `s` of VU `vu` takes the function made for an upper
// instruction that writes x, y and z and updates no flag, where its modes
// have one: VU1's only, as the maintainer asked (docs/adr/0095).
bool ForXyz(const Step& s, int vu)
{
	const bool upper = s.op == StepOp::FMACa || s.op == StepOp::FMACb || s.op == StepOp::FMACc || s.op == StepOp::FMACd;
	return vu == 1 && upper && ((s.o[0] >> 21) & 0xF) == 0xE && s.o[2] == 0;
}

// The function made for step `s`'s modes, or null where it has none. `xyz`:
// ForXyz.
IStepFn MadeForModes(const Step& s, bool xyz)
{
	switch (s.op)
	{
		case StepOp::FMACa: return istep::FmacFnOf<StepOp::FMACa>(s, xyz);
		case StepOp::FMACb: return istep::FmacFnOf<StepOp::FMACb>(s, xyz);
		case StepOp::FMACc: return istep::FmacFnOf<StepOp::FMACc>(s, xyz);
		case StepOp::FMACd: return istep::FmacFnOf<StepOp::FMACd>(s, xyz);
		default: return nullptr;
	}
}

// ---- two steps carried out by one function ----

// Steps of these kinds come one after the other wherever microVU's code does
// what they do: VI registers loaded where a block begins (ViLoad, ViLoad), an
// address and the quadword loaded or stored there (Ea, LoadQ; Ea, StoreQ;
// ViAddK, LoadQ), a VI register stepped on (EaH, ViAddK), a branch's
// comparison (T0FromH, T0XorH; T0XorH, CondSet), a component taken into a VI
// register (T0VfLane, ViSetT). One function carries out each such two, the
// first's step and then the second's, as their own functions would: a step's
// function less to go on to.
namespace istep
{
#define PS2N_VU_PAIR(A, B, ...) \
	PS2N_VU_ISTEP_PLACE uint32_t PS2N_VU_CC A##_##B(step::Mem& a, const IStep* s) \
	{ \
		__VA_ARGS__ \
		PS2N_VU_ISTEP_NEXT(a, s); \
	}
	PS2N_VU_PAIR(ViLoad, ViLoad, step::ViLoad(a, s->o[0], s->o[1]); step::ViLoad(a, s->o[2], s->o[3]);)
	PS2N_VU_PAIR(Ea, StoreQ, step::Ea(a, s->o[0], s->o[1], s->o[2], s->o[3], s->o[4]); step::StoreQ(a, s->o[5], s->o[6]);)
	PS2N_VU_PAIR(Ea, LoadQ, step::Ea(a, s->o[0], s->o[1], s->o[2], s->o[3], s->o[4]); step::LoadQ(a, s->o[5], s->o[6]);)
	PS2N_VU_PAIR(EaH, ViAddK, step::EaH(a, s->o[0], s->o[1], s->o[2]); step::ViAddK(a, s->o[3], s->o[4], s->o[5]);)
	PS2N_VU_PAIR(ViAddK, LoadQ, step::ViAddK(a, s->o[0], s->o[1], s->o[2]); step::LoadQ(a, s->o[3], s->o[4]);)
	PS2N_VU_PAIR(T0XorH, CondSet, step::T0XorH(a, s->o[0]); step::CondSet(a, s->o[1], s->o[2], s->o[3], s->o[4]);)
	PS2N_VU_PAIR(T0FromH, T0XorH, step::T0FromH(a, s->o[0]); step::T0XorH(a, s->o[1]);)
	PS2N_VU_PAIR(T0VfLane, ViSetT, step::T0VfLane(a, s->o[0], s->o[1]); step::ViSetT(a, s->o[2], s->o[3]);)
#undef PS2N_VU_PAIR
} // namespace istep

// The function for steps `s` and `t` one after the other, with how many
// operands the first has; null where there is none.
struct IStepPair
{
	IStepFn fn = nullptr;
	uint32_t first = 0;
};
IStepPair IStepPairOf(StepOp s, StepOp t)
{
	using O = StepOp;
	if (s == O::ViLoad && t == O::ViLoad) return {&istep::ViLoad_ViLoad, 2};
	if (s == O::Ea && t == O::StoreQ) return {&istep::Ea_StoreQ, 5};
	if (s == O::Ea && t == O::LoadQ) return {&istep::Ea_LoadQ, 5};
	if (s == O::EaH && t == O::ViAddK) return {&istep::EaH_ViAddK, 3};
	if (s == O::ViAddK && t == O::LoadQ) return {&istep::ViAddK_LoadQ, 3};
	if (s == O::T0XorH && t == O::CondSet) return {&istep::T0XorH_CondSet, 1};
	if (s == O::T0FromH && t == O::T0XorH) return {&istep::T0FromH_T0XorH, 1};
	if (s == O::T0VfLane && t == O::ViSetT) return {&istep::T0VfLane_ViSetT, 2};
	return {};
}

// By the step's number (StepOp).
constexpr IStepFn kIStepFns[] = {
#define PS2N_VU_STEP(name, operands) &istep::name,
#include "ps2n/vu_steps.inc"
#undef PS2N_VU_STEP
};
static_assert(sizeof(kIStepFns) / sizeof(kIStepFns[0]) == static_cast<size_t>(StepOp::Count), "a function for every kind of step");

void MakeISteps(PlanRecord& record, int vu)
{
	record.isteps.clear();
	record.xyz = 0;
	record.isteps.reserve(record.steps.size() + 1);
	for (size_t i = 0; i < record.steps.size(); i++)
	{
		const Step& s = record.steps[i];
		IStep is{};
		if (s_pairs && i + 1 < record.steps.size())
		{
			const Step& t = record.steps[i + 1];
			if (const IStepPair pair = IStepPairOf(s.op, t.op); pair.fn)
			{
				is.fn = pair.fn;
				std::memcpy(is.o, s.o, pair.first * sizeof(uint32_t));
				std::memcpy(is.o + pair.first, t.o, std::min<size_t>(kStepOperands, std::size(is.o) - pair.first) * sizeof(uint32_t));
				record.isteps.push_back(is);
				i++;
				continue;
			}
		}
		// Exec's loop ends a block at a step numbered past the last kind as at
		// Leave; so does this.
		is.fn = s.op < StepOp::Count ? kIStepFns[static_cast<size_t>(s.op)] : &istep::Leave;
		if (s_madeForModes)
		{
			const bool xyz = ForXyz(s, vu);
			if (const IStepFn made = MadeForModes(s, xyz))
			{
				is.fn = made;
				record.xyz += xyz ? 1 : 0;
			}
		}
		std::memcpy(is.o, s.o, sizeof(s.o));
		record.isteps.push_back(is);
	}
	// Every plan ends with Leave. Were one not to, its form would end there
	// all the same, as Exec's loop does at the end of the steps.
	if (record.steps.empty() || record.steps.back().op != StepOp::Leave)
		record.isteps.push_back(IStep{&istep::Leave, {}});
}
#else
// Without clang, no function goes on to the next in the place of returning:
// a plan is carried out by Exec's loop.
void MakeISteps(PlanRecord&, int)
{
}
#endif

// Where the function below lies: 48 bytes past a 64-byte boundary, whatever
// code comes before it, with those 48 bytes before its entry, never run. Its
// speed on a first session depended on where its hottest parts fell against
// the processor's 32- and 64-byte windows, 5% between two builds of the same
// code (docs/adr/0077). Of the four places it was measured at on Windows, 0, 16,
// 32 and 48 past a boundary, 48 was the fastest. To measure another, a build
// can be given PS2N_VU_INTERP_PREFIX (0 to 63).
#if !defined(PS2N_VU_INTERP_PREFIX)
#define PS2N_VU_INTERP_PREFIX 48
#endif
#if PS2N_VU_INTERP_PREFIX > 0
#define PS2N_VU_INTERP_PLACE \
	__attribute__((aligned(64), patchable_function_entry(PS2N_VU_INTERP_PREFIX, PS2N_VU_INTERP_PREFIX)))
#else
#define PS2N_VU_INTERP_PLACE __attribute__((aligned(64)))
#endif

// A block whose plan no build has compiled: its steps interpreted, and then
// on to the next block as a compiled one goes.
PS2N_VU_INTERP_PLACE const Link* PS2N_VU_CC InterpretBlock(Ctx& c, const Link* b)
{
	const ShadowBlock& block = *static_cast<const ShadowBlock*>(b);
	PlanRecord& plan = *block.plan;
	Ran(plan, 1);
	c.interpreted++;
	c.base = b->base;
	std::memset(c.h, 0, sizeof(c.h)); // the host registers hold nothing (reset)
	uint32_t ended;
#if defined(PS2N_VU_ISTEP_NEXT)
	if (s_threaded) [[likely]]
	{
		step::Mem a{c};
		const IStep* is = plan.isteps.data();
		ended = is->fn(a, is);
	}
	else
#endif
		ended = Exec(c, plan.steps.data(), plan.steps.data() + plan.steps.size());
	if (ended)
		return Stop(c, b, kStopTBit + ended - 1);
	const uint32_t how = block.leave, op = block.condOp, setup = block.setup;
	step::Mem a{c};
	PS2N_VU_LEAVE(how, op, setup);
}

// A block that holds something not carried out: the program stops at it.
const Link* PS2N_VU_CC StopBlock(Ctx& c, const Link* b)
{
	return Stop(c, b, kStopUnsupported);
}

// Whether the program stays in the loop, by what the registers it tests hold.
PS2N_VU_OP bool Stays(const WaitLoop& w, const VURegs& R)
{
	const uint32_t value = (R.VI[w.tested.a].US[0] & w.tested.mask) ^ R.VI[w.tested.b].US[0];
	return (w.stays & (value == 0 ? 1u : (value & 0x8000) ? 2u : 4u)) != 0;
}

// What InterpretBlock counts, for the blocks of a wait that passed at once:
// the block it began at `here` times, the loop's other one `there` times.
[[gnu::noinline]] void CountInterpreted(Ctx& c, const ShadowBlock& x, uint32_t here, uint32_t there)
{
	if (!x.plan->fn)
	{
		Ran(*x.plan, here);
		c.interpreted += here;
	}
	if (x.wait.other != &x && !x.wait.other->plan->fn)
	{
		Ran(*x.wait.other->plan, there);
		c.interpreted += there;
	}
}

// The times round that `cycles` (one at least) are enough for, from before
// block `x` of the loop it waits in, pass at once, with every block counted
// that would have been carried out. Returns the block before which the cycles
// are used, and in `cycles` what is left of them then: none, or less.
//
// A block is begun while there is a cycle left (Enter). So the loop goes round
// `rounds` times whole, `x` is begun once more with `rest` + 1 cycles left, and
// the other block too where `x` leaves one.
PS2N_VU_OP const ShadowBlock& GoRound(Ctx& c, const ShadowBlock& x, int32_t& cycles)
{
	const WaitLoop& w = x.wait;
	const uint32_t left = static_cast<uint32_t>(cycles) - 1;
	const uint32_t rounds = left / w.cycles, rest = left % w.cycles;
	const bool both = rest >= x.cycles;
	c.blocks += rounds * w.blocks + 1 + (both ? 1 : 0);
	c.pairs += rounds * w.pairs + (both ? w.pairs : x.pairs);
	if (!x.plan->fn || !w.other->plan->fn) [[unlikely]]
		CountInterpreted(c, x, rounds + 1, rounds + (both ? 1 : 0));
	cycles = static_cast<int32_t>(rest + 1) - static_cast<int32_t>(both ? w.cycles : x.cycles);
	return both ? x : *w.other;
}

// A block of a loop the program only waits in: the run's cycles are used there
// at once, as its blocks one after the other would use them, or the program
// goes on by the block's own code where what it waited for has come.
const Link* PS2N_VU_CC WaitBlock(Ctx& c, const Link* b)
{
	const ShadowBlock& x = *static_cast<const ShadowBlock*>(b);
	if (!c.syncHack && Stays(x.wait, *c.R)) [[likely]]
	{
		// Enter has taken the block's cycles and counted it already.
		c.cycles += static_cast<int32_t>(x.cycles);
		c.blocks--;
		c.pairs -= x.pairs;
		s_vu[c.index].stats.waits++;
		return Stop(c, &GoRound(c, x, c.cycles), kStopCycles);
	}
	const BlockFn own = x.plan->fn ? x.plan->fn : &InterpretBlock;
#if defined(__clang__)
	[[clang::musttail]]
#endif
	return own(c, b);
}

// How a block is carried out: by the compiled function a build has for its
// plan, or by the interpreter; and where a program only waits, at once.
BlockFn BlockFnOf(const ShadowBlock& b)
{
	if (b.stop)
		return &StopBlock;
	if (b.wait.other)
		return &WaitBlock;
	return b.plan->fn ? b.plan->fn : &InterpretBlock;
}

// What a block does that changes nothing the machine has.
enum class Only : uint8_t
{
	Else, // it does something else
	GoesOn, // nothing, and goes on to one block
	Tests, // tests VI registers and goes on to one of two blocks
};

// Whether a block's steps do nothing but that; and what it tests.
Only WhatBlockDoes(const ShadowBlock& b, WaitLoop::Tested& tested)
{
	if (b.stop || b.setup)
		return Only::Else;
	constexpr int kUnknown = -2, kZero = -1;
	int held[16]; // what the host registers hold: a VI register's low half, zero, or nothing known
	std::fill(std::begin(held), std::end(held), kUnknown);
	int first = kUnknown, second = kZero;
	bool set = false;
	for (const Step& s : b.plan->steps)
	{
		switch (s.op)
		{
			case StepOp::ViLoad:
				held[s.o[0] & 15] = static_cast<int>(s.o[1]);
				break;
			case StepOp::ViZero:
				held[s.o[0] & 15] = kZero;
				break;
			case StepOp::T0FromH:
				if (first != kUnknown)
					return Only::Else;
				first = s.o[0] == kNone ? kZero : held[s.o[0] & 15];
				if (first == kUnknown)
					return Only::Else;
				break;
			case StepOp::T0XorH:
				if (first == kUnknown || second != kZero || set || held[s.o[0] & 15] == kUnknown)
					return Only::Else;
				second = held[s.o[0] & 15];
				break;
			case StepOp::CondSet:
				if (s.o[0] != 0 || first == kUnknown)
					return Only::Else;
				set = true;
				break;
			case StepOp::Leave:
				if (s.o[0] == 1 && first == kUnknown)
					return Only::GoesOn;
				if (s.o[0] != 2 || !set || (first == kZero && second == kZero))
					return Only::Else;
				tested.mask = first != kZero && second != kZero ? 0xffff : 0;
				tested.a = static_cast<uint8_t>(first == kZero ? second : first);
				tested.b = static_cast<uint8_t>(second == kZero ? first : second);
				return Only::Tests;
			default:
				return Only::Else;
		}
	}
	return Only::Else;
}

// Whether a program that stopped before block `x` is in a loop it only waits
// in: kept in the block, whose links and plan are never changed.
void LookForWait(ShadowBlock& x)
{
	x.wait.looked = true;
	WaitLoop::Tested mine;
	const Only here = WhatBlockDoes(x, mine);
	if (here == Only::Else)
		return;
	for (const bool taken : {false, true})
	{
		const ShadowBlock* const other = taken ? x.taken : x.notTaken;
		if (!other || (here == Only::GoesOn && !taken))
			continue;
		WaitLoop loop;
		loop.tested = mine;
		const ShadowBlock* tests = &x; // the block of the two that tests, and
		bool way = taken; // which way it goes on in the loop
		if (other != &x)
		{
			WaitLoop::Tested its;
			const Only there = WhatBlockDoes(*other, its);
			if (there == Only::Else || there == here)
				continue;
			const bool back = other->taken == &x;
			if (!back && (there == Only::GoesOn || other->notTaken != &x))
				continue;
			if (there == Only::Tests)
			{
				loop.tested = its;
				tests = other;
				way = back;
			}
		}
		else if (here != Only::Tests)
		{
			continue;
		}
		constexpr uint32_t kZeroBelowAbove[3] = {0, 0xffff, 1};
		for (uint32_t kind = 0; kind < 3; kind++)
		{
			if (step::Taken(tests->condOp, kZeroBelowAbove[kind]) == way)
				loop.stays |= static_cast<uint8_t>(1u << kind);
		}
		const bool two = other != &x;
		loop.other = other;
		loop.cycles = x.cycles + (two ? other->cycles : 0);
		loop.blocks = two ? 2 : 1;
		loop.pairs = x.pairs + (two ? other->pairs : 0);
		loop.looked = true;
		x.wait = loop;
		x.fn = BlockFnOf(x);
		return;
	}
}

// ---- running programs: where they start and stop (microVU_Branch.inl) ------------------------

class Runner
{
public:
	explicit Runner(Vu& V)
		: V(V)
		, c(V.c)
		, R(*V.R)
		, vu1(V.index != 0)
		, threaded(OnVuThread(V.index != 0))
	{
	}

	void Run(uint32_t startPC, uint32_t cycles);

	// A run of a program that stopped before its last in a loop it only waits
	// in (WaitLoop), with what it waits for not there yet: the times round its
	// cycles are enough for pass at once, and everything is left as Run leaves
	// it where the loop's blocks are carried out one after the other until the
	// cycles are used. False: nothing was done, Run is to be called. (Nothing
	// keeps Ctx's copies of the flags, P and Q and the branch's value between
	// two runs or two blocks; they are left as they were.)
	bool Wait(uint32_t startPC, uint32_t cycles)
	{
		const ShadowBlock* const paused = V.paused;
		if (!paused || !paused->wait.other)
			return false;
		const ShadowBlock& x = *paused;
		if (V.pausedGen != V.quickGen || V.pausedPair != R.start_pc / 8 || x.base != (startPC & (vu1 ? 0x3ff8u : 0xff8u)))
			return false;
		int32_t left = static_cast<int32_t>(cycles);
		if (!Stays(x.wait, R) || left <= 0 || threaded || EmuConfig.Gamefixes.VUSyncHack)
			return false;

		const ShadowBlock& at = GoRound(c, x, left);
		V.stats.runs++;
		V.stats.waits++;
		V.isSame = -1;
		V.cur = x.prog;
		V.totalCycles = cycles;
		V.lpState = &at.pState;
		V.paused = &at; // of the same program and time round as before
		if (EmuConfig.Gamefixes.FullVU0SyncHack)
			R.nextBlockCycles = at.cycles;
		// EndProgram: the program pauses.
		R.VI[REG_STATUS_FLAG].UL = d::Normalize(R.micro_statusflags[at.lastInst[0][0]]);
		R.VI[REG_MAC_FLAG].UL = R.micro_macflags[at.lastInst[0][1]] & 0xffff;
		R.VI[REG_CLIP_FLAG].UL = R.micro_clipflags[at.lastInst[0][2]];
		R.VI[REG_TPC].UL = at.base;
		V.stats.pauses++;
		CleanUp(cycles);
		return true;
	}

private:
	// What the run counted, and mVUcleanUp: the cycles it used.
	void CleanUp(uint32_t used)
	{
		V.stats.blocks = c.blocks;
		V.stats.pairs = c.pairs;
		V.stats.interpreted = c.interpreted;
		// (For whoever watches from another thread while this one works: Work.)
		V.shownBlocks.store(c.blocks, std::memory_order_relaxed);
		V.shownInterpreted.store(c.interpreted, std::memory_order_relaxed);

		R.cycle += used;
		// (The EE's cycles are the main thread's: `if (!vuIndex || !THREAD_VU1)`.)
		const uint32_t passed = threaded ? 0 :
										   static_cast<uint32_t>(std::min(static_cast<int32_t>(used), 3000)) *
											   static_cast<uint32_t>(EmuConfig.Speedhacks.EECycleSkip);
		if (passed > 0)
		{
			const s64 vu0Offset = static_cast<s64>(VU0.cycle - cpuRegs.cycle);
			cpuRegs.cycle += passed;
			if (!vu1)
				VU0.cycle = cpuRegs.cycle + vu0Offset;
			else
				VU0.cycle += passed;
		}
	}

	// mVUendProgram; isEbit: 0 the program pauses, 1 or 2 it ends. `e`: what
	// the end was compiled with, when not the block's own end (mVUDTendProgram).
	void EndProgram(const ShadowBlock& b, int isEbit, uint32_t tpc, const EndInfo* e = nullptr)
	{
		if (!e)
			e = &b.end;
		const bool ebit = isEbit != 0;
		const int fStatus = b.lastInst[ebit][0];
		const int fMac = b.lastInst[ebit][1];
		const int fClip = b.lastInst[ebit][2];
		int qInst = 0, pInst = 0;
		if (ebit)
		{
			qInst = e->qInst;
			pInst = e->pInst;
			if (e->doDivFlag)
				c.statFlag[fStatus] = (c.statFlag[fStatus] & 0xfff3ffffu) | c.divFlag;
			if (e->doXGKICK)
				Xgkick(c.VIxgkick); // mVU_XGKICK_DELAY
			// With the XGKICK game fix the transfer on its way is made whole
			// (mVU_XGKICK_SYNC with 99 cycles, flushed).
			if (vu1 && V.settings.xgkickHack)
			{
				step::Mem m(c);
				step::XgkickSync(m, 99, 1);
			}
			if (!V.cleared)
				V.lpState = &Vu::kNoState; // mVU0clearlpStateJIT, mVU1clearlpStateJIT
		}
		// P and Q
		R.VI[REG_Q].UL = c.pq[qInst ? 1 : 0];
		R.pending_q = c.pq[qInst ? 0 : 1];
		if (vu1)
		{
			R.VI[REG_P].UL = c.pq[pInst ? 3 : 2];
			R.pending_p = c.pq[pInst ? 2 : 3];
		}
		// The flags
		R.VI[REG_STATUS_FLAG].UL = d::Normalize(c.statFlag[fStatus]);
		R.VI[REG_MAC_FLAG].UL = c.macFlag[fMac] & 0xffff;
		R.VI[REG_CLIP_FLAG].UL = c.clipFlag[fClip];
		if (!ebit)
		{
			std::memcpy(R.micro_macflags, c.macFlag, sizeof(c.macFlag));
			std::memcpy(R.micro_clipflags, c.clipFlag, sizeof(c.clipFlag));
			std::memcpy(R.micro_statusflags, c.statFlag, sizeof(c.statFlag));
		}
		else
		{
			const uint32_t clip = R.VI[REG_CLIP_FLAG].UL, mac = R.VI[REG_MAC_FLAG].UL, status = c.statFlag[fStatus];
			for (int i = 0; i < 4; i++)
			{
				R.micro_clipflags[i] = clip;
				R.micro_macflags[i] = mac;
				R.micro_statusflags[i] = status;
			}
		}
		if (ebit && (EmuConfig.Gamefixes.VUSyncHack || EmuConfig.Gamefixes.FullVU0SyncHack))
			R.nextBlockCycles = 0;
		R.VI[REG_TPC].UL = tpc;
		// (On PCSX2's VU thread the main thread clears it, told by the run's
		// end: Runner::Run.)
		if (ebit && !threaded)
			VU0.VI[REG_VPU_STAT].UL &= vu1 ? ~0x100u : ~0x001u;
	}

	// The program stopped at the end of block `b`: what the block's code does
	// there in microVU.
	void EndAt(const ShadowBlock& b)
	{
		switch (b.exit)
		{
			case Exit::EBit:
			case Exit::BranchEBit:
				EndProgram(b, 1, b.exitPC);
				break;
			case Exit::MBit: // the block has linked (mVUsetupBranch) already
				V.lpState = &b.pStateEnd;
				if (EmuConfig.Gamefixes.VUSyncHack || EmuConfig.Gamefixes.FullVU0SyncHack)
					R.nextBlockCycles = 0;
				EndProgram(b, 0, b.exitPC);
				break;
			case Exit::CondBranchEBit:
			{
				// condBranch links first (mVUsetupBranch), which the block has
				// done, then ends the program.
				const bool taken = step::Taken(b.condOp, c.branch);
				EndProgram(b, 2, taken ? b.target : b.notTakenPC);
				break;
			}
			case Exit::JumpEBit:
				EndProgram(b, 2, c.branch);
				break;
			case Exit::EvilJumpEBit:
			{
				const uint32_t target = c.evilBranch;
				c.evilBranch = c.evilevilBranch;
				EndProgram(b, 2, target);
				// normJumpCompile stores arg1regd in TPC after mVUendProgram.
#ifdef _WIN32
				// There that register is ecx, gprT2, which mVUendProgram has
				// used for the clip flag last.
				R.VI[REG_TPC].UL = R.VI[REG_CLIP_FLAG].UL;
#else
				// On Linux it is edi, which mVUendProgram does not use, and the
				// call to mVU0clearlpStateJIT or mVU1clearlpStateJIT in it, as
				// PCSX2's build compiles them, leaves as it was: TPC is the
				// branch's target, as EndProgram stored it (the self-test held
				// it to microVU on Linux, 2026-11-19).
#endif
				break;
			}
			default:
				break; // a block that links on does not stop the program at its end
		}
	}

	Vu& V;
	Ctx& c;
	VURegs& R;
	const bool vu1;
	const bool threaded; // VU1 on PCSX2's VU thread (OnVuThread)
};

void Runner::Run(uint32_t startPC, uint32_t cycles)
{
	V.stats.runs++;
	V.stats.threaded += threaded ? 1 : 0;
	// mVUexecute
	c.cycles = static_cast<int32_t>(cycles);
	V.totalCycles = cycles;
	const uint32_t vuLimit = vu1 ? 0x3ff8 : 0xff8;
	// The program and the block it begins at: the block the last run stopped
	// before for its cycles (Vu::paused), as VU0's do at every few cycles where
	// the EE's code asks how far it is; found again where nothing was written
	// into micro memory since the last search for the same start, address and
	// state (Vu::StartMemo); with what SearchProg's quick path does besides;
	// searched for otherwise. (ADR 0046)
	const uint32_t startAt = startPC & vuLimit;
	const uint32_t startPair = R.start_pc / 8;
	const ShadowBlock* const paused = std::exchange(V.paused, nullptr);
	const Link* b;
	if (paused && V.pausedGen == V.quickGen && V.pausedPair == startPair && paused->base == startAt) [[likely]]
	{
		V.isSame = -1;
		V.cur = paused->prog;
		b = paused;
	}
	else
	{
		const PipeState& state = *V.lpState;
		const bool flagHack = V.settings.flagHack;
		const uint64_t quick = state.quick64() & (flagHack ? ~uint64_t{0x3002} : ~uint64_t{0});
		Vu::StartMemo& memo = V.startMemo;
		if (!state.needExactMatch && memo.gen == V.quickGen && memo.startPC == startAt && memo.startPair == startPair && memo.quick == quick &&
			memo.flagHack == flagHack) [[likely]]
		{
			V.isSame = -1;
			V.cur = memo.prog;
			b = memo.block;
		}
		else
		{
			const bool exact = state.needExactMatch != 0;
			ShadowBlock* found = SearchProg(V, startAt, state, true);
			b = found;
			if (found && !exact)
				memo = {V.quickGen, quick, startPair, startAt, flagHack, V.cur, found};
		}
	}

	// What the program reads of what the main thread owns (Ctx): the VIF's
	// TOP and ITOP and FBRST themselves, or on PCSX2's VU thread that
	// thread's own copies (microVU's getVifRegs, and vuFBRST in its tests of
	// the T bit).
	if (threaded)
	{
		c.vifTop = &vu1Thread.vifRegs.top;
		c.vifItop = &vu1Thread.vifRegs.itop;
		c.fbrst = &vu1Thread.vuFBRST;
	}
	else
	{
		VIFregisters& vif = vu1 ? vif1Regs : vif0Regs;
		c.vifTop = &vif.top;
		c.vifItop = &vif.itop;
		c.fbrst = &VU0.VI[REG_FBRST].UL;
	}

	// mVUdispatcherAB: the control register (mvuNeedsFPCRUpdate: always on the
	// VU thread, elsewhere when it is not the EE's), P and Q, the flags.
	const uint32_t vuFPCR = vu1 ? EmuConfig.Cpu.VU1FPCR.bitmask : EmuConfig.Cpu.VU0FPCR.bitmask;
	const bool fpcr = threaded || EmuConfig.Cpu.FPUFPCR.bitmask != vuFPCR;
	if (fpcr)
		_mm_setcsr(vuFPCR);
	c.pq[0] = R.VI[REG_Q].UL;
	c.pq[1] = R.pending_q;
	c.pq[2] = R.VI[REG_P].UL;
	c.pq[3] = vu1 ? R.pending_p : R.VI[REG_P].UL;
	std::memcpy(c.macFlag, R.micro_macflags, sizeof(c.macFlag));
	std::memcpy(c.clipFlag, R.micro_clipflags, sizeof(c.clipFlag));
	std::memcpy(c.statFlag, R.micro_statusflags, sizeof(c.statFlag));

	// The blocks, each going on to the next by itself, until the program
	// stops: before a block whose cycles it has not (mVUtestCycles), at a
	// block's end, at a T bit.
	c.syncHack = EmuConfig.Gamefixes.VUSyncHack ? 1 : 0;
	c.stop = 0;
	c.at = nullptr;
	if (Enter(c, b))
	{
		do
			b = b->fn(c, b);
		while (b);
	}

	const ShadowBlock& at = *static_cast<const ShadowBlock*>(c.at);
	if (c.stop == kStopCycles)
	{
		V.lpState = &at.pState; // copyPLState
		// Where the program at this start address is known to be the block's, the
		// next run begins with it (Vu::paused).
		const uint32_t pair = R.start_pc / 8;
		if (const Vu::Quick& found = V.quick[pair]; found.gen == V.quickGen && found.prog == at.prog && !V.comparedBothWays) [[likely]]
		{
			V.paused = &at;
			V.pausedPair = pair;
			V.pausedGen = V.quickGen;
			if (!at.wait.looked) [[unlikely]]
				LookForWait(const_cast<ShadowBlock&>(at)); // a block of the provider's own record
		}
		if (c.syncHack || EmuConfig.Gamefixes.FullVU0SyncHack)
			R.nextBlockCycles = at.cycles;
		EndProgram(at, 0, at.base);
		V.stats.pauses++;
	}
	else if (c.stop == kStopEnd)
	{
		EndAt(at);
	}
	else if (c.stop >= kStopTBit)
	{
		// mVUDoTBit: the T bit enabled, the program ends there.
		const TBitEnd& t = at.tBits[c.stop - kStopTBit];
		c.pairs -= at.pairs - (t.pair + 1); // the pairs after it did not run
		if (!threaded)
		{
			VU0.VI[REG_VPU_STAT].UL |= vu1 ? 0x400u : 0x4u;
			R.flags |= VUFLAG_INTCINTERRUPT;
		}
		EndProgram(at, 1, t.tpc, &t.end);
	}
	else if (V.unsupported.empty())
	{
		V.unsupported = at.unsupported.empty() ? std::string("a block without a plan") : at.unsupported;
		V.stopped.store(true, std::memory_order_release);
	}

	// On PCSX2's VU thread the main thread is told how the run ended, as
	// microVU's code tells it wherever it leaves a program there: a T bit
	// (mVUTBit), or its end or a pause (mVUEBit). The main thread then does
	// with VU0's status register what the code above did not
	// (VU_Thread::Get_MTVUChanges).
	if (threaded)
	{
		if (c.stop >= kStopTBit)
		{
			vu1Thread.mtvuInterrupts.fetch_or(VU_Thread::InterruptFlagVUTBit, std::memory_order_release);
			s_told.it.store(true, std::memory_order_relaxed);
		}
		else if (c.stop == kStopCycles || c.stop == kStopEnd)
			vu1Thread.mtvuInterrupts.fetch_or(VU_Thread::InterruptFlagVUEBit, std::memory_order_release);
	}

	if (fpcr)
		_mm_setcsr(EmuConfig.Cpu.FPUFPCR.bitmask);
	CleanUp(static_cast<uint32_t>(static_cast<int32_t>(V.totalCycles) - std::max(0, c.cycles)));
}

// ---- the provider -------------------------------------------------------------------------

void ReadSettings(Vu& V)
{
	mvu::Settings& s = V.settings;
	V.comparedBothWays |= V.total > 0 && s.flagHack != EmuConfig.Speedhacks.vuFlagHack;
	s.flagHack = EmuConfig.Speedhacks.vuFlagHack;
	s.ibitHack = EmuConfig.Gamefixes.IbitHack;
	s.xgkickHack = EmuConfig.Gamefixes.XgKickHack;
	s.vuSyncHack = EmuConfig.Gamefixes.VUSyncHack;
	s.fullVu0SyncHack = EmuConfig.Gamefixes.FullVU0SyncHack;
	s.eeCycleRate = EmuConfig.Speedhacks.EECycleRate;
	const auto& rec = EmuConfig.Cpu.Recompiler;
	V.clamp = V.index ? d::Clamp{rec.vu1Overflow, rec.vu1ExtraOverflow, rec.vu1SignOverflow} :
						d::Clamp{rec.vu0Overflow, rec.vu0ExtraOverflow, rec.vu0SignOverflow};
	V.overflowHack = EmuConfig.Gamefixes.VUOverflowHack;
	V.addSubHack = EmuConfig.Gamefixes.VuAddSubHack;
	V.c.avx = UseAvx() ? 1 : 0;
}

class Provider final : public BaseVUmicroCPU
{
public:
	explicit Provider(int index)
	{
		m_Idx = index;
		IsInterpreter = false;
		s_vu[index].index = index;
	}
	const char* GetShortName() const override { return m_Idx ? "ps2nVU1" : "ps2nVU0"; }
	const char* GetLongName() const override { return m_Idx ? "PS2Native VU1 interpreter" : "PS2Native VU0 interpreter"; }
	// recMicroVU1::Shutdown: the VU thread is let finish first.
	void Shutdown() override
	{
		if (m_Idx == 1 && vu1Thread.IsOpen())
			vu1Thread.WaitVU();
	}
	void Reset() override
	{
		Vu& V = s_vu[m_Idx];
		V.index = m_Idx;
		if (m_Idx == 1 && vu1Thread.IsOpen())
		{
			// recMicroVU1::Reset: the VU thread is let finish, and what it
			// left for the main thread taken, first. Then mVUreset: with the
			// thread in use, a program of VU1 still under way is carried
			// through here, and VU1 is no longer busy.
			vu1Thread.WaitVU();
			vu1Thread.Get_MTVUChanges();
			if (THREAD_VU1)
			{
				if ((VU0.VI[REG_VPU_STAT].UL & 0x100) && V.R)
					Execute(vu1RunCycles);
				VU0.VI[REG_VPU_STAT].UL &= ~0x100u;
			}
		}
		ResetVu(V);
	}
	void Step() override {}
	void SetStartPC(u32 startPC) override { (m_Idx ? VU1 : VU0).start_pc = startPC; }
	void Execute(u32 cycles) override
	{
		Vu& V = s_vu[m_Idx];
		if (!V.R)
			Reset();
		VURegs& R = *V.R;
		if (m_Idx == 0)
			VU0.flags &= ~VUFLAG_MFLAGSET;
		// recMicroVU1::Execute: on PCSX2's VU thread a run was asked for by
		// the main thread, which keeps VU0's status register to itself and
		// raises VU1's interrupt itself (VU_Thread::ExecuteVU, Get_MTVUChanges).
		const bool threaded = OnVuThread(m_Idx != 0);
		if (!threaded && !(VU0.VI[REG_VPU_STAT].UL & (m_Idx ? 0x100u : 0x1u)))
			return;
		// What was compiled for VU1 while the game is played: taken here, by
		// the thread that carries VU1 out (AddImages), where anything was
		// brought. (Asked here, of VU1 alone, and not in a function called at
		// every run of either unit: this is carried out two million times a
		// second where a game runs VU0 so often, a seventh of the CPU thread's
		// work in Ratchet & Clank 2, and a call more in it is not for nothing.)
		if (m_Idx && s_any_brought.load(std::memory_order_relaxed)) [[unlikely]]
			TakeBrought();
		if (!V.unsupported.empty())
			return; // stopped at what it does not carry out
		R.VI[REG_TPC].UL <<= 3;
		Runner runner(V);
		if (!runner.Wait(R.VI[REG_TPC].UL, cycles))
			runner.Run(R.VI[REG_TPC].UL, cycles);
		R.VI[REG_TPC].UL >>= 3;
		if (!threaded && (R.flags & VUFLAG_INTCINTERRUPT))
		{
			R.flags &= ~VUFLAG_INTCINTERRUPT;
			hwIntcIrq(m_Idx ? 7 : 6);
		}
	}
	// A write into micro memory, announced before it is made.
	void Clear(u32 addr, u32 size) override
	{
		Vu& V = s_vu[m_Idx];
		if (size && !V.chunkWrite.empty())
		{
			// Which chunks it reaches, for the searches that need not be made
			// (SearchProg); past the end of micro memory, from its start again.
			V.writeGen++;
			const u32 chunks = static_cast<u32>(V.chunkWrite.size());
			const u32 first = (addr & (V.memSize - 1)) / kWriteChunk;
			const u32 count = std::min(chunks, ((addr & (kWriteChunk - 1)) + size + kWriteChunk - 1) / kWriteChunk);
			for (u32 i = 0; i < count; i++)
				V.chunkWrite[(first + i) & (chunks - 1)] = V.writeGen; // 32 or 128 of them
		}
		ClearVu(V);
	}
	void ResumeXGkick() override {}
};

Provider s_provider0(0);
Provider s_provider1(1);

} // namespace

// ---- what a block's code calls (ps2n/vu_recomp.h) -----------------------------------------

// mVUcompileJIT: an indirect jump's target, as the start of a program of its
// own, through the jump cache of the block it leaves.
const Link* JumpTo(Ctx& c, const Link* fromLink, uint32_t target)
{
	Vu& V = s_vu[c.index];
	ShadowBlock* from = const_cast<ShadowBlock*>(static_cast<const ShadowBlock*>(fromLink));
	V.stats.jumps++;
	V.R->start_pc = target;
	JumpCacheEntry& jc = from->jumpCache[target / 8];
	if (jc.prog && jc.prog == QuickAt(V, target / 8).prog) [[likely]]
		return jc.block;
	ShadowBlock* to = SearchProg(V, target, from->pStateEnd, false, jc.prog, jc.block);
	jc.prog = QuickAt(V, target / 8).prog;
	jc.block = to;
	return to;
}

// mVU_XGKICK's code with the XGKICK game fix: the transfer begun, nothing of
// it sent; the cycle it was begun at is VU1's at the program's start and the
// cycles the program has used, its block's among them (mVU.totalCycles less
// mVU.cycles, in 32 bits, then added to VU1.cycle).
void XgkickBegin(Ctx& c, uint32_t address)
{
	VURegs& r = *c.R;
	r.xgkickenable = 1;
	r.xgkickendpacket = 0;
	r.xgkicksizeremaining = 0;
	r.xgkickcyclecount = 0;
	r.xgkicklastcycle = r.cycle + static_cast<uint32_t>(s_vu[c.index].totalCycles - static_cast<uint32_t>(c.cycles));
	r.xgkickaddr = (address & 0x3ff) << 4;
}

BaseVUmicroCPU* Interpreter(int vu)
{
	return vu ? static_cast<BaseVUmicroCPU*>(&s_provider1) : static_cast<BaseVUmicroCPU*>(&s_provider0);
}

const InterpreterStats& Stats(int vu)
{
	return s_vu[vu ? 1 : 0].stats;
}

void Work(int vu, uint64_t* blocks, uint64_t* interpreted)
{
	const Vu& V = s_vu[vu ? 1 : 0];
	*blocks = V.shownBlocks.load(std::memory_order_relaxed);
	*interpreted = V.shownInterpreted.load(std::memory_order_relaxed);
}

void Finish()
{
	if (vu1Thread.IsOpen())
		vu1Thread.WaitVU();
}

const char* Unsupported(int vu)
{
	const Vu& V = s_vu[vu ? 1 : 0];
	return V.stopped.load(std::memory_order_acquire) ? V.unsupported.c_str() : nullptr;
}

void ClearUnsupported(int vu)
{
	Vu& V = s_vu[vu ? 1 : 0];
	V.stopped.store(false, std::memory_order_release);
	V.unsupported.clear();
}

bool LogPrograms(int vu, const char* path)
{
	Vu& V = s_vu[vu ? 1 : 0];
	if (V.log)
	{
		std::fclose(V.log);
		V.log = nullptr;
	}
	if (!path)
		return true;
	V.log = std::fopen(path, "wb");
	return V.log != nullptr;
}

void SetImages(const ImageInfo* const* images, size_t count)
{
	for (auto& map : s_compiled)
		map.clear();
	{
		// (What AddImages() brought and VU1 has not taken: these are all there is now.)
		std::lock_guard lock(s_hand_mutex);
		s_brought.clear();
		s_any_brought.store(false, std::memory_order_release);
	}
	for (size_t i = 0; i < count; i++)
	{
		const ImageInfo& image = *images[i];
		for (uint32_t k = 0; k < image.block_count; k++)
		{
			const BlockInfo& block = image.blocks[k];
			s_compiled[block.vu ? 1 : 0][PlanKey{block.key_a, block.key_b}] = block.fn;
		}
	}
	// The plans and blocks met so far take the compiled functions there are now.
	for (int vu = 0; vu < 2; vu++)
	{
		s_vu[vu].index = vu;
		TakeCompiled(s_vu[vu]);
	}
}

namespace
{
// A compiled function for the plan `key` of unit `vu`, brought while the
// machine runs: the plan's record and its blocks take it. By the thread that
// carries the unit out.
void Bring(int vu, const PlanKey& key, BlockFn fn)
{
	if (!s_compiled[vu].emplace(key, fn).second || !s_useCompiled)
		return;
	const auto met = s_vu[vu].plans.find(key);
	if (met == s_vu[vu].plans.end() || met->second->fn)
		return;
	PlanRecord& record = *met->second;
	record.fn = fn;
	record.has_fn.store(true, std::memory_order_relaxed);
	// The blocks that have it, of every program the record holds: those the
	// interpreter carried out. (By the plan's own list, and not by every block
	// of every program: this is done between two runs of a game that is played.)
	for (ShadowBlock* const b : record.blocks)
	{
		if (b->fn == &InterpretBlock)
			b->fn = BlockFnOf(*b);
	}
}

// What AddImages() brought for VU1, taken by the thread that carries VU1 out,
// where a run of it begins and something was brought (Provider::Execute).
[[gnu::noinline]] void TakeBrought()
{
	std::vector<std::pair<PlanKey, BlockFn>> brought;
	{
		std::lock_guard lock(s_hand_mutex);
		brought.swap(s_brought);
		s_any_brought.store(false, std::memory_order_release);
	}
	for (const auto& [key, fn] : brought)
		Bring(1, key, fn);
}
} // namespace

void AddImages(const ImageInfo* const* images, size_t count)
{
	// VU0's at once: it is the CPU thread's. VU1's are left for the thread that
	// carries VU1 out, which may be at work on its records now.
	std::vector<std::pair<PlanKey, BlockFn>> later;
	for (size_t i = 0; i < count; i++)
	{
		const ImageInfo& image = *images[i];
		for (uint32_t k = 0; k < image.block_count; k++)
		{
			const BlockInfo& block = image.blocks[k];
			const PlanKey key{block.key_a, block.key_b};
			if (block.vu)
				later.push_back({key, block.fn});
			else
				Bring(0, key, block.fn);
		}
	}
	if (later.empty())
		return;
	std::lock_guard lock(s_hand_mutex);
	s_brought.insert(s_brought.end(), later.begin(), later.end());
	s_any_brought.store(true, std::memory_order_release);
}

size_t TakeNew(std::function<bool(const char* path)>* write, std::function<void()>* back)
{
	// The records themselves, and no copy of them: a plan's record stays where
	// it is for as long as the program runs, and what is written of it (its
	// steps, where it was first met and its pairs then) is as it was made,
	// whatever either thread does with the record afterwards. A game may give
	// more than a thousand plans at once.
	// And they are asked of the list each thread adds to as it makes them
	// (s_made), not of the units' own records, which VU1's thread may be at
	// work on: nothing here waits for it.
	auto taken = std::make_shared<std::vector<std::pair<int, const PlanRecord*>>>();
	auto records = std::make_shared<std::vector<std::pair<int, PlanRecord*>>>();
	{
		std::lock_guard lock(s_hand_mutex);
		for (int vu = 0; vu < 2; vu++)
		{
			s_untaken[vu].insert(s_untaken[vu].end(), s_made[vu].begin(), s_made[vu].end());
			s_made[vu].clear();
		}
	}
	for (int vu = 0; vu < 2; vu++)
	{
		std::vector<PlanRecord*>& untaken = s_untaken[vu];
		size_t kept = 0;
		for (PlanRecord* const record : untaken)
		{
			// Compiled since: by a compile of all the session met; or by a module
			// of a compile whose other module then failed, which gave all of it back.
			if (record->taken || record->has_fn.load(std::memory_order_relaxed))
				continue;
			if (!record->runs.load(std::memory_order_relaxed))
			{
				untaken[kept++] = record; // made, and not carried out yet
				continue;
			}
			record->taken = true;
			taken->push_back({vu, record});
			records->push_back({vu, record});
		}
		untaken.resize(kept);
	}
	*back = [records]() {
		for (const auto& [vu, record] : *records)
		{
			record->taken = false;
			s_untaken[vu].push_back(record);
		}
	};
	*write = [taken](const char* path) {
		std::FILE* f = std::fopen(path, "wb");
		if (!f)
			return false;
		for (const auto& [vu, plan] : *taken)
		{
			const std::string text = planText(vu, plan->steps.data(), plan->steps.size(), plan->at, plan->words.data(), plan->words.size());
			std::fwrite(text.data(), 1, text.size(), f);
		}
		return std::fclose(f) == 0;
	};
	return taken->size();
}

void SetCompiledBlocksEnabled(bool enabled)
{
	s_useCompiled = enabled;
	for (int vu = 0; vu < 2; vu++)
	{
		s_vu[vu].index = vu;
		TakeCompiled(s_vu[vu]);
	}
}

void SetInterpreterWays(bool threaded, bool madeForModes, bool pairs)
{
	s_threaded = threaded;
	s_madeForModes = madeForModes;
	s_pairs = pairs;
}

bool WriteStepCounts(const char* path)
{
	std::FILE* f = std::fopen(path, "w");
	if (!f)
		return false;
	static const char* const names[] = {
#define PS2N_VU_STEP(name, operands) #name,
#include "ps2n/vu_steps.inc"
#undef PS2N_VU_STEP
	};
	constexpr size_t kinds = static_cast<size_t>(StepOp::Count);
	auto kindOf = [](StepOp op) { return op < StepOp::Count ? static_cast<size_t>(op) : kinds; };
	auto nameOf = [](size_t kind) { return kind < kinds ? names[kind] : "(none)"; };
	std::fputs("# How often each kind of step of the micro code's plans was carried out by the interpreter in a run\n"
			   "# (ps2n-host -vu-step-counts; docs/adr/0080): each interpreted plan's steps counted as often as the plan\n"
			   "# ran, its steps after a T bit that ended the program included.\n",
		f);
	for (int vu = 0; vu < 2; vu++)
	{
		const Vu& V = s_vu[vu];
		std::vector<uint64_t> byKind(kinds + 1, 0);
		std::unordered_map<uint32_t, uint64_t> twos; // the kinds of two steps one after the other
		std::unordered_map<uint64_t, uint64_t> fmac; // an upper instruction's step: its kind, mode and whether it sets flags, its components
		uint64_t blocks = 0, steps = 0, plans = 0;
		for (const auto& [key, record] : V.plans)
		{
			if (record->fn || !record->runs)
				continue;
			plans++;
			blocks += record->runs;
			size_t before = kinds;
			for (const Step& s : record->steps)
			{
				const size_t kind = kindOf(s.op);
				byKind[kind] += record->runs;
				steps += record->runs;
				if (before != kinds)
					twos[static_cast<uint32_t>(before << 16 | kind)] += record->runs;
				before = kind;
				if (s.op == StepOp::FMACa || s.op == StepOp::FMACb || s.op == StepOp::FMACc || s.op == StepOp::FMACd)
				{
					const uint64_t dest = (s.o[0] >> 21) & 0xF;
					fmac[static_cast<uint64_t>(kind) << 48 | static_cast<uint64_t>(s.o[1]) << 16 | (s.o[2] ? 1ull << 8 : 0) | dest] += record->runs;
				}
			}
		}
		std::fprintf(f, "\nVU%d: %llu plans interpreted, %llu blocks run, %llu steps, %.2f steps a block\n", vu,
			static_cast<unsigned long long>(plans), static_cast<unsigned long long>(blocks), static_cast<unsigned long long>(steps),
			blocks ? static_cast<double>(steps) / static_cast<double>(blocks) : 0.0);
		if (!steps)
			continue;
		std::vector<std::pair<uint64_t, size_t>> order;
		for (size_t k = 0; k <= kinds; k++)
			if (byKind[k])
				order.push_back({byKind[k], k});
		std::sort(order.rbegin(), order.rend());
		std::fputs("  by kind (share of the steps, steps):\n", f);
		for (const auto& [count, kind] : order)
			std::fprintf(f, "    %6.2f%% %14llu  %s\n", 100.0 * static_cast<double>(count) / static_cast<double>(steps),
				static_cast<unsigned long long>(count), nameOf(kind));
		std::vector<std::pair<uint64_t, uint32_t>> pairs;
		for (const auto& [two, count] : twos)
			pairs.push_back({count, two});
		std::sort(pairs.rbegin(), pairs.rend());
		std::fputs("  two kinds one after the other, the 60 most often (share of the steps, times):\n", f);
		for (size_t i = 0; i < pairs.size() && i < 60; i++)
			std::fprintf(f, "    %6.2f%% %14llu  %s, %s\n", 100.0 * static_cast<double>(pairs[i].first) / static_cast<double>(steps),
				static_cast<unsigned long long>(pairs[i].first), nameOf(pairs[i].second >> 16), nameOf(pairs[i].second & 0xFFFF));
		std::vector<std::pair<uint64_t, uint64_t>> forms;
		for (const auto& [form, count] : fmac)
			forms.push_back({count, form});
		std::sort(forms.rbegin(), forms.rend());
		std::fputs("  the upper instructions' steps by kind, mode (hex), flags set or not, components (x8 y4 z2 w1), the 60 most\n"
				   "  often (share of the steps, times):\n",
			f);
		for (size_t i = 0; i < forms.size() && i < 60; i++)
		{
			const uint64_t form = forms[i].second;
			std::fprintf(f, "    %6.2f%% %14llu  %s mode %05llx %s dest %llx\n", 100.0 * static_cast<double>(forms[i].first) / static_cast<double>(steps),
				static_cast<unsigned long long>(forms[i].first), nameOf(static_cast<size_t>(form >> 48)),
				static_cast<unsigned long long>((form >> 16) & 0xFFFFFFFFull), (form & (1ull << 8)) ? "flags" : "no-flags",
				static_cast<unsigned long long>(form & 0xF));
		}
	}
	const bool ok = std::ferror(f) == 0;
	return std::fclose(f) == 0 && ok;
}

size_t CompiledBlockCount(int vu)
{
	return s_compiled[vu ? 1 : 0].size();
}

uint64_t PlansMade(int vu)
{
	return s_plans_made[vu ? 1 : 0].load(std::memory_order_relaxed);
}

PlanStats Plans(int vu)
{
	PlanStats st;
	for (const auto& [key, record] : s_vu[vu ? 1 : 0].plans)
	{
		st.plans++;
		st.steps += record->steps.size();
		if (record->fn)
			st.compiled++;
		else if (record->runs)
		{
			st.interpreted++;
			st.xyzSteps += record->xyz;
		}
	}
	const InterpreterStats& run = s_vu[vu ? 1 : 0].stats;
	st.interpretedRuns = run.interpreted;
	st.compiledRuns = run.blocks - run.interpreted;
	return st;
}

bool WriteCapture(const char* path)
{
	std::FILE* f = std::fopen(path, "wb");
	if (!f)
		return false;
	std::fputs("# The blocks of micro code a run carried out by PS2Native's VU interpreter, as their plans\n"
			   "# (core/include/ps2n/vu_plan.h). Give this file to the recompiler (ps2n-recomp vu) to have\n"
			   "# them compiled.\n",
		f);
	for (int vu = 0; vu < 2; vu++)
	{
		// In the order of their keys, so that the same run writes the same file.
		// Those that ran interpreted (only InterpretBlock counts a plan's runs),
		// those given compiled code since among them: a game's folder compiling at
		// the menu (SetImages; docs/adr/0082).
		std::vector<const PlanRecord*> records;
		for (const auto& [key, record] : s_vu[vu].plans)
		{
			if (record->runs)
				records.push_back(record.get());
		}
		std::sort(records.begin(), records.end(), [](const PlanRecord* x, const PlanRecord* y) { return x->key < y->key; });
		for (const PlanRecord* record : records)
		{
			const std::string text =
				planText(vu, record->steps.data(), record->steps.size(), record->at, record->words.data(), record->words.size());
			std::fwrite(text.data(), 1, text.size(), f);
		}
	}
	return std::fclose(f) == 0;
}

} // namespace ps2n::vu
