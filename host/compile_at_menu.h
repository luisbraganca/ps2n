// SPDX-License-Identifier: GPL-3.0-or-later
//
// A game's folder compiling, at the menu over the game and at the player's word,
// what the session has met that is not compiled yet, while the game waits
// (docs/adr/0082). What the session met is written down as a record of its own
// (captures/paused-<time>, the five files a session writes), the folder's own
// compile is run on it without a window (ps2n-remake --paused), and the modules
// it links are put in the place of those in use: the game goes on running that
// code compiled. Nothing of the machine changes, so the session still runs again
// as itself.
//
// The menu (menu.cpp) starts it and shows how far it has got; the runner
// (main.cpp) says how a record is written and modules are put in place. CPU
// thread, with the machine held.

#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace ps2n::host::compile_at_menu
{
	/// How much of what the session met runs interpreted, compiled by no module
	/// in use: each count grows as the session meets more, and comes down only
	/// where modules are put in place.
	struct Met
	{
		uint64_t ee = 0; // pieces of the EE's code recorded for the next compile (ee::Stats::new_code)
		uint64_t ee_left = 0; // of those, the ones a compile beside the game is not given (ee::Stats::new_code_left)
		uint64_t vu = 0; // plans of micro code that ran interpreted
		uint64_t iop = 0; // IOP blocks, by their instructions, that ran interpreted
	};

	/// What the runner gives it, before the machine starts.
	struct Runner
	{
		std::string folder; // the game's folder: ps2n-remake beside the runtime, its captures, its work
		std::function<Met()> met;
		std::function<bool(const std::string& folder)> write_record; // what the session met, written into that folder
		std::function<bool(const std::string& modules)> put_in_place; // the modules there put in the place of those in use
	};
	void Set(Runner runner);

	/// Whether the folder can compile at all: its compile and how its modules
	/// are made (make.txt) are there.
	bool Available();

	/// Of the EE's pieces the session had met that a compile beside the game is
	/// given (Met::ee less Met::ee_left), the first so many are compiled so
	/// (docs/adr/0102): what is left to offer is what it met since, and what
	/// such a compile is not given.
	void CompiledBeside(uint64_t given);

	/// Whether the session has met code that is not compiled yet, since the
	/// machine started or since modules were last put in place.
	bool Pending();

	/// Where a compile has got.
	struct Status
	{
		enum class Stage
		{
			Idle,
			Running,
			Done, // compiled, the modules in place
			Nothing, // the modules had all of it already
			Failed,
			Cancelled,
		};
		Stage stage = Stage::Idle;
		int done = 0, total = 0; // files compiled, of those to compile (total 0: not compiling files yet)
		std::string what; // what it does now; why not, when it failed
		double seconds = 0.0; // since it began
	};

	/// Begins: the record written, the folder's compile started. False, with
	/// why, where it cannot.
	bool Start(std::string* why);

	/// What has happened since, read at each of the menu's frames. When the
	/// folder's compile has linked the modules, they are put in place here.
	Status Poll();

	/// Asks the compile to stop: what it compiled is kept for the next compile.
	/// Poll() says when it has.
	void Cancel();

	/// Where it has got, as Poll() last said.
	const Status& Current();

	/// A compile that has ended, as Poll() said, forgotten once its page is
	/// left: the page offers to compile again. Not one still running.
	void Acknowledge();

	/// The game ends, or the menu closes: a compile still running is stopped and
	/// waited for, and what it said is forgotten.
	void Finish();
} // namespace ps2n::host::compile_at_menu
