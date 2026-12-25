// SPDX-License-Identifier: GPL-3.0-or-later
//
// The code a program loads, over its executable's or beside it, that no
// compiled code was made from, kept for the recompiler (docs/adr/0091).
//
// A game that loads a level's code where the last one's was has other code at
// the same addresses each time, with functions of its own that begin and end
// where the executable's do not. What ran of it is not kept block by block,
// nor by the executable's functions, but as what it is: from a block that ran,
// the code is followed (ps2n/follow.h) through everything it goes on to,
// branches to, jumps to and calls, as memory holds it at that moment. That is
// an overlay: code that was in memory together, which the recompiler compiles
// as an image of its own.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace ps2n::ee::overlays
{
	struct Run
	{
		uint32_t start;
		std::vector<uint32_t> words; // one after another from there
	};
	struct Overlay
	{
		std::vector<uint32_t> entries; // where blocks of it ran, sorted
		std::vector<Run> runs; // its words, by address
		bool is_new = false; // a block of it ran that nothing was compiled from
	};

	/// Whether an image made from other code than this holds the code at `pc`,
	/// and memory holds what it was made from: the BIOS's, the executable's own.
	/// Code followed leaves there.
	using Held = bool (*)(uint32_t pc);

	/// A block over [start, end) ran that no compiled code was made from, or
	/// (`is_new` false) only code that is no overlay of its own. Keeps the code
	/// from there, all it leads to; in the overlay it belongs to, where memory
	/// still holds that. Returns whether this kept anything that was not kept
	/// before.
	bool Met(uint32_t start, uint32_t end, Held held, bool is_new);

	/// What was kept so far, in the order it was met.
	std::vector<Overlay> Get();
	size_t Count();

	/// A block over [start, end) of the executable's own code ran that begins
	/// where the code compiled of it cannot be entered: kept for TakeNew() alone,
	/// itself and nothing it leads to, which is compiled.
	void MetAlone(uint32_t start, uint32_t end);

	/// Of the code kept because nothing was compiled from it, what was not taken
	/// before: the words met since, and with them the whole of every block that
	/// began there since, so that what is compiled of this alone can run each
	/// (docs/adr/0102). Only what is new is looked at: a session of hours asks as
	/// little as its first minute. And it is given as it is kept, by the page,
	/// which costs the thread that asks a copy of the words wanted and no more
	/// (a game may load its code as a thousand small pieces at once): this is
	/// asked between two frames of a game that is played. ToOverlay() makes an
	/// overlay of each, on any thread.
	struct Taken
	{
		struct Page
		{
			uint32_t number; // its address / 4 KB
			std::array<uint64_t, 16> wanted; // which of its 1,024 words
			std::array<uint64_t, 16> first; // of those, the ones given for the first time (GiveBack)
			std::vector<uint32_t> words; // those wanted, in their order
		};
		std::vector<uint32_t> entries; // where blocks of it began since, in no order
		std::vector<Page> pages; // by number
		/// For GiveBack(): those blocks, each from its start to the end of its
		/// words, and whether they are of the executable's own (MetAlone).
		std::vector<std::pair<uint32_t, uint32_t>> blocks;
		bool alone = false;
	};
	std::vector<Taken> TakeNew();
	Overlay ToOverlay(const Taken& taken);

	/// An overlay of the blocks given alone, each from its start to its end,
	/// with their words as memory holds them now: what the interpreter spends
	/// its time in, to be compiled first (ee::TakeHot). A block of which memory
	/// has no plain word is left out.
	Overlay OfBlocks(std::vector<std::pair<uint32_t, uint32_t>> blocks);
	/// What TakeNew() gave is not compiled after all (its compile failed, or
	/// was stopped): it is for TakeNew() again, with what was met since. The
	/// thread that asks TakeNew().
	void GiveBack(const std::vector<Taken>& all);
} // namespace ps2n::ee::overlays
