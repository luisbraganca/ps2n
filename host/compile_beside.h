// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a game meets for the first time compiled while it is played, out of the
// game's way (docs/adr/0102), by the game's folder's own compile (ps2n-remake
// --more) on processors the game does without, into small modules of its own.
// Two compiles, each begun where an interpreter carries out a part of the
// game's work that is worth it (host/beside_plan.h), and what each is made
// from taken between two frames:
//  - first, and again every few seconds while it is worth it, what the
//    interpreters spend their time in (docs/adr/0103): of the EE's code, the
//    blocks that hold nine tenths of what its interpreter carries out, a
//    twentieth of a level's code, in use a second or two later; and the micro
//    code and the IOP's code met since the last time;
//  - beside it, all of the EE's code met since the last time, as it was in
//    memory together: half a minute's compile for a level, minutes on a slow
//    computer, and it starts no compiler while the first runs. Its code takes
//    the place of what the first compiled of it. (None follows the few blocks
//    a level goes on to meet once its code is compiled, which the first kind
//    compiles by a lesser measure while this one is idle, docs/adr/0104:
//    those stay in their module.)
// Each module is loaded on a thread of its own, and put in use beside the
// modules there are between two frames: nothing of the machine changes, so
// that a session played so runs again as itself. Nothing here waits for
// another thread of the game's.
//
// No compiler of the PS2's code is in the game's process (docs/adr/0003). What
// was compiled so serves until the game ends: the compile after the session
// takes everything the session met into the game's modules, as before
// (docs/adr/0040), and so does a compile at the menu (docs/adr/0082).
//
// All of it is called from the CPU thread, between two frames.

#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace ps2n::host::compile_beside
{
	/// What is taken for a compile: of the EE's code, the blocks its interpreter
	/// spends its time in (how many, their instructions, and the part they are
	/// of all it carried out since the counts began); the plans of micro code
	/// and the shapes of the IOP's blocks met since. And what writes
	/// them down into a folder, on another thread, whatever the machine does
	/// meanwhile.
	struct Taken
	{
		size_t ee = 0, vu = 0, iop = 0;
		size_t ee_instructions = 0;
		double ee_part = 0.0;
		/// And the part of the EE's cycles since the counts began that the
		/// interpreter spent in those blocks (BesidePlan::LesserTaking).
		double ee_held = 0.0;
		std::function<bool(const std::string& folder)> write;
		/// What gives it back to the runtime where its compile failed or was
		/// stopped, so that it is taken again with what is met since. Called on
		/// the CPU thread.
		std::function<void()> back;
		/// Of the CPU thread's time, in milliseconds: taking each processor's.
		double took_ee = 0.0, took_vu = 0.0, took_iop = 0.0;
	};

	/// A module loaded: what puts it in use, to be called on the CPU thread
	/// between two frames.
	struct Loaded
	{
		std::function<void()> put;
	};

	/// What the runner gives it, before the machine starts.
	struct Runner
	{
		std::string folder; // the game's folder: ps2n-remake beside the runtime, its work
		/// What is taken now for the compile that comes first, the EE's blocks as
		/// far as `most` instructions go, and none where they come to less than
		/// `worth` of the EE's cycles since the counts began.
		std::function<Taken(uint32_t most, double worth)> take;
		/// And for the compile of all the EE's code met since it was last asked
		/// (`ee` counts its pieces; no micro code, none of the IOP's).
		std::function<Taken()> take_whole;
		/// An interpreter was just found to carry out enough to be worth a
		/// compile: what it spends its time in is counted from here.
		std::function<void()> mark;
		/// On another thread: the module there loaded; without `put`, with why,
		/// where it cannot be. `whole`: it is of all the code met, and takes the
		/// place of what was compiled of that code in part.
		std::function<Loaded(const std::string& module, bool whole, std::string* why)> load;
	};
	/// False where the folder cannot compile, or the computer has no
	/// processors to spare for it: nothing is compiled beside the game then.
	bool Set(Runner runner);
	bool Available();

	/// A reading, every 30 frames: the parts of the EE's cycles, of the IOP's
	/// blocks and of the vector units' blocks that interpreters carried out
	/// since the one before (0 to 1), and the time played.
	void Read(uint32_t frame, double ee, double iop, double vu, std::chrono::steady_clock::time_point played);

	/// At every frame: puts in use what has been compiled since. What it did:
	/// kPut, a module put in use; kEnded, all of what a compile was given is in
	/// use; kEndedWhole, and that compile was one of all the EE's code met.
	inline constexpr unsigned kPut = 1, kEnded = 2, kEndedWhole = 4;
	unsigned Frame(uint32_t frame, std::chrono::steady_clock::time_point played);

	/// Whether one is under way.
	bool Running();

	/// Stops one that is under way, and waits for it: the game ends, or compiles
	/// at the menu all it met. Both kinds then begin as a session does, but
	/// that a compile of all the code met which was under way or owed is owed
	/// again at the next reading, unless Replaced() was called meanwhile.
	void Stop();
	/// Modules of all the session met were put in the place of those in use
	/// (the compile at the menu's): nothing of before is owed.
	void Replaced();

	/// What was done, for the run's report: by the compiles that come first,
	/// and by those of all the EE's code met (GetReport's two).
	struct Report
	{
		uint32_t taken = 0; // times new code was taken to be compiled
		uint32_t later = 0; // of those, the ones of blocks of the EE's code taken by the lesser measure (what a level went on to meet; the compiles that come first alone)
		uint32_t firsts = 0; // of those, the times a module of it was put in use
		uint32_t compiled = 0; // and the times all of it was compiled and put in use
		uint32_t modules = 0; // the modules that came to
		uint64_t bytes = 0; // and their files' sizes
		uint32_t failed = 0;
		size_t ee = 0, vu = 0, iop = 0; // blocks of the EE's code, plans and shapes of the IOP's blocks compiled
		size_t ee_instructions = 0; // in those blocks
		double seconds = 0.0, longest = 0.0; // from the taking of it to the use of all of it, in all and the longest
		double first = 0.0, longest_first = 0.0; // and to the use of its first module
		double taking = 0.0, longest_taking = 0.0; // of the CPU thread's time, in milliseconds
		double putting = 0.0, longest_putting = 0.0;
		uint32_t nothing = 0; // times the runtime was asked and had nothing new
		uint32_t given_back = 0; // times what was taken was given back: its compile failed or was stopped
		std::string why; // the last one failed
	};
	const Report& GetReport(bool whole = false);
} // namespace ps2n::host::compile_beside
