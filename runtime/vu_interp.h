// SPDX-License-Identifier: GPL-3.0-or-later
//
// PS2Native's VU provider: VU0's and VU1's micro programs carried out by
// PS2Native's own code, in the place of PCSX2's VU recompiler (microVU),
// giving its results and taking its time
// (docs/adr/0022-vu-micro-programs-compiled-as-step-g11.md).
//
// It follows microVU as far as microVU decides anything: the first pass over
// a block is ps2n/vu_mvu.h; the record of programs and blocks microVU keeps
// is kept the same way, filled in the same order, because what microVU
// compiled first decides the stalls a block is run with; what its second
// pass decides (the host registers its allocator gives each operand, where
// that shows in results) is decided the same way, once for each block, and
// written down as the block's plan (ps2n/vu_plan.h).
//
// A block is carried out by its plan: by the function a build has compiled
// from that plan ahead of time (ps2n-recomp vu, ps2n/vu_recomp.h), found by
// the plan's key, or, where a build has none, step by step by the
// interpreter here. Both are the same code for each step (ps2n/vu_ops.h),
// with the host instructions microVU generates, on the same operands, under
// the VU's floating-point control register. A run can write the plans it
// had to interpret to a capture file, for the next build (WriteCapture).
//
// It is a provider of the core's, as microVU is (BaseVUmicroCPU): the host
// puts it in the place of the core's (`ps2n-host -vu-ps2n`). What it does not
// carry out yet it reports and stops on, rather than guess.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>

class BaseVUmicroCPU;

namespace ps2n::vu {

struct ImageInfo;

/// The provider for VU `vu` (0 or 1).
BaseVUmicroCPU* Interpreter(int vu);

/// What the provider has done, for the host's report.
struct InterpreterStats
{
	uint64_t runs = 0; // calls of Execute that ran
	uint64_t threaded = 0; // of them, those on PCSX2's own VU thread (VU1's, where that thread is on)
	uint64_t blocks = 0; // blocks carried out
	uint64_t interpreted = 0; // of them, those carried out step by step, no build having compiled their plan
	uint64_t pairs = 0; // instruction pairs carried out
	uint64_t compiles = 0; // blocks analysed (microVU's compiles)
	uint64_t programs = 0; // programs created (microVU's "Cached Prog")
	uint64_t jumps = 0; // indirect jumps looked up
	uint64_t searches = 0; // starts and jumps whose program had to be looked for among the recorded ones
	uint64_t compares = 0; // recorded programs compared with micro memory for that
	uint64_t spared = 0; // searches not made: nothing had been written where the program found last was compiled from
	uint64_t pauses = 0; // runs that stopped because their cycles were used
	uint64_t waits = 0; // of them, those whose last cycles went in a loop the program only waits in, let pass at once
	// Instructions of encodings PCSX2's VU recompiler knows nothing of, in the
	// blocks analysed: carried out as it carries them out, which is not at all.
	uint64_t unknown = 0;
};
const InterpreterStats& Stats(int vu);

/// The blocks VU `vu` has carried out and those of them it interpreted, as
/// they stood when its last run ended. Unlike Stats, it may be asked from
/// another thread than the one that carries the VU out: VU1 can be carried
/// out on PCSX2's VU thread (docs/adr/0051).
void Work(int vu, uint64_t* blocks, uint64_t* interpreted);

/// Whether VU1, carried out on PCSX2's VU thread (docs/adr/0051), has told the
/// CPU thread something a program can wait for since this was last asked: a
/// SIGNAL, FINISH or LABEL in a packet for the GS, or a T bit. Asked by the CPU
/// thread. Of a packet it is known only if the CPU thread has not taken PCSX2's
/// mark of it before the packet ended.
bool TakeTold();

/// Waits until PCSX2's VU thread has carried out what it was given, where it
/// is running: before the host reads what the provider counted, or writes
/// its capture, at a run's end.
void Finish();

/// Null while everything it met was carried out; otherwise the first thing
/// it met and does not carry out yet. The VU stops there.
const char* Unsupported(int vu);

/// Forgets what stopped VU `vu`, for the self-test's next case.
void ClearUnsupported(int vu);

/// Writes a line for every program created, as microVU writes them to the
/// core's log ("Cached Prog"), to `path`; null stops.
bool LogPrograms(int vu, const char* path);

/// The blocks compiled ahead of time that the host was linked with
/// (ps2n/vu_recomp.h): a block whose plan has the key of one runs compiled.
void SetImages(const ImageInfo* const* images, size_t count);

/// Whether compiled blocks are used at all (they are, unless switched off):
/// off, every block is interpreted, as the reference to compare with.
void SetCompiledBlocksEnabled(bool enabled);

/// Compiled blocks beside those there are, while the machine runs
/// (docs/adr/0102): the plans met that had none take theirs. On the CPU
/// thread, whatever PCSX2's VU thread does: VU0's plans take theirs at once,
/// and VU1's where a run of VU1 next begins, by the thread that carries it out.
void AddImages(const ImageInfo* const* images, size_t count);

/// The plans that ran interpreted and were not taken before, for a compile of
/// them alone: how many, and, in `write`, what writes them to a path as
/// WriteCapture() does, on any thread, whatever has become of the machine by
/// then. On the CPU thread, whatever PCSX2's VU thread does: each thread
/// lists the plans it makes as it makes them, and nothing waits for the other.
/// In `back`, what gives them back where that compile failed or was stopped,
/// so that they are taken again: on the thread that asks this.
size_t TakeNew(std::function<bool(const char* path)>* write, std::function<void()>* back);

/// How many compiled blocks the host has for VU `vu`.
size_t CompiledBlockCount(int vu);

/// The plans of the blocks VU `vu` has met, each counted once however many
/// blocks of however many programs had it.
struct PlanStats
{
	uint64_t plans = 0; // plans made
	uint64_t steps = 0; // their steps
	uint64_t compiled = 0; // of the plans, those a build had compiled
	uint64_t interpreted = 0; // those it had not, and that ran
	uint64_t compiledRuns = 0; // how often a block ran compiled
	uint64_t interpretedRuns = 0; // and interpreted
	uint64_t xyzSteps = 0; // of the interpreted ones' steps, those the function made for x, y and z carries out (docs/adr/0095)
};
PlanStats Plans(int vu);

/// How many plans VU `vu` has made so far (PlanStats::plans), kept beside the
/// records: for a thread that asks while the unit's own is at work, which
/// Plans() is not for (PCSX2's VU thread, where it carries VU1 out).
uint64_t PlansMade(int vu);

/// Writes the plans of both VUs that ran interpreted to `path`, for the
/// recompiler (ps2n-recomp vu).
bool WriteCapture(const char* path);

/// How the interpreter carries a plan's steps out (docs/adr/0080): by its own
/// form of the plan, each step's function going on to the next itself
/// (`threaded`, the default), or by its loop over the steps, the reference the
/// other is held to; and in that form, by functions made for the modes of the
/// steps that have them (`madeForModes`, the default), or by each step's own;
/// and two steps that come one after the other by one function where it has
/// one for them (`pairs`, the default). Set before the machine runs: a plan's
/// form is made with the plan.
void SetInterpreterWays(bool threaded, bool madeForModes, bool pairs);

/// Writes to `path` how often the interpreter carried out each kind of step,
/// two kinds one after the other, and the upper instructions' steps by their
/// modes, for measuring the interpreter (docs/adr/0080).
bool WriteStepCounts(const char* path);

} // namespace ps2n::vu
