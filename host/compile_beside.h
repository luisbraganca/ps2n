// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a game meets for the first time compiled while it is played, out of the
// game's way (docs/adr/0102). Where an interpreter carries out a part of the
// game's work that is worth it (host/beside_plan.h), what the run met since the
// last time is taken between two frames, and only that is compiled, by the
// game's folder's own compile (ps2n-remake --more) at the lowest priority on
// processors the game does without, into one small module of its own. That is
// loaded on a thread of its own, and put in use beside the modules there are
// between two frames: nothing in use is replaced, and nothing of the machine
// changes, so that a session played so runs again as itself.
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
	/// What the run met that no compiled code was made from, since it was last
	/// asked: how many pieces of each processor's code, and what writes them down
	/// into a folder, on another thread, whatever the machine does meanwhile.
	struct Taken
	{
		size_t ee = 0, vu = 0, iop = 0;
		std::function<bool(const std::string& folder)> write;
		/// What gives it back to the runtime where its compile failed or was
		/// stopped, so that it is taken again with what is met since. Called on
		/// the CPU thread.
		std::function<void()> back;
		/// Of the CPU thread's time, in milliseconds: waiting for PCSX2's VU thread
		/// to be done with what it was given, and taking each processor's.
		double waited = 0.0, took_ee = 0.0, took_vu = 0.0, took_iop = 0.0;
	};

	/// A module loaded: what puts it in use, to be called on the CPU thread
	/// between two frames; and whether it brings micro code of VU1's, which is
	/// given only when PCSX2's VU thread is done with what it has.
	struct Loaded
	{
		std::function<void()> put;
		bool micro = false;
	};

	/// What the runner gives it, before the machine starts.
	struct Runner
	{
		std::string folder; // the game's folder: ps2n-remake beside the runtime, its work
		std::function<Taken()> take;
		/// On another thread: the module there loaded; without `put`, with why,
		/// where it cannot be.
		std::function<Loaded(const std::string& module, std::string* why)> load;
		/// Whether PCSX2's VU thread is done with what it was given, or the game
		/// has none: `take` and a module with micro code wait for it otherwise
		/// (beside_plan.h, QuietTurn).
		std::function<bool()> quiet;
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
	/// kPut, a module put in use; kEnded, all of what was taken last is in use.
	inline constexpr unsigned kPut = 1, kEnded = 2;
	unsigned Frame(uint32_t frame, std::chrono::steady_clock::time_point played);

	/// Whether one is under way.
	bool Running();

	/// Stops one that is under way, and waits for it: the game ends, or compiles
	/// at the menu all it met.
	void Stop();

	/// What was done, for the run's report.
	struct Report
	{
		uint32_t taken = 0; // times new code was taken to be compiled
		uint32_t firsts = 0; // of those, the times a module of it was put in use
		uint32_t compiled = 0; // and the times all of it was compiled and put in use
		uint32_t modules = 0; // the modules that came to
		uint64_t bytes = 0; // and their files' sizes
		uint32_t failed = 0;
		size_t ee = 0, vu = 0, iop = 0; // pieces compiled
		double seconds = 0.0, longest = 0.0; // from the taking of it to the use of all of it, in all and the longest
		double first = 0.0, longest_first = 0.0; // and to the use of its first module
		double taking = 0.0, longest_taking = 0.0; // of the CPU thread's time, in milliseconds
		double putting = 0.0, longest_putting = 0.0;
		uint32_t put_off = 0; // frames a taking or a module was put off, PCSX2's VU thread being at work
		uint32_t waited_for = 0; // and the times it was done all the same, waiting for it
		uint32_t nothing = 0; // times the runtime was asked and had nothing new
		uint32_t given_back = 0; // times what was taken was given back: its compile failed or was stopped
		std::string why; // the last one failed
	};
	const Report& GetReport();
} // namespace ps2n::host::compile_beside
