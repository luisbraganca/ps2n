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

#include <cstddef>
#include <cstdint>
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
} // namespace ps2n::ee::overlays
