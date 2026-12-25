// SPDX-License-Identifier: GPL-3.0-or-later
//
// Which of the blocks of code an interpreter carries out are what it spends
// its time in: the rule alone, so that unit tests hold it (docs/adr/0103). The
// runtime gives the counts and takes the choice (runtime/ee_provider.cpp,
// TakeHot): what a game meets for the first time is compiled while it is
// played, the blocks chosen here first.
//
// Nine tenths of what the interpreter carries out of a level's code is a
// twentieth of that code. So the blocks are not put in order, of which there
// may be thousands, on the thread a game is played on: each is filed under
// the power of two its count is below, and the highest powers are taken until
// they hold the part asked for.

#pragma once

#include <bit>
#include <cstdint>
#include <vector>

namespace ps2n::hot
{
	struct Count
	{
		uint64_t ran; // instructions of the block the interpreter carried out
		uint32_t size; // the block's instructions
	};

	/// Of `counts`, those under the highest powers of two that together hold
	/// `share` of `all` (what the interpreter carried out in all, of these and
	/// of anything else), the higher powers first, as far as `most`
	/// instructions go: where each is in `counts`. All of them where they do
	/// not come to that share. None with a count of zero.
	inline std::vector<uint32_t> Choose(const std::vector<Count>& counts, uint64_t all, double share, uint32_t most)
	{
		uint64_t in_bucket[65] = {};
		uint32_t count_in_bucket[65] = {};
		for (const Count& c : counts)
		{
			const int bucket = std::bit_width(c.ran);
			in_bucket[bucket] += c.ran;
			count_in_bucket[bucket]++;
		}
		// The lowest power taken.
		const auto wanted = static_cast<uint64_t>(share * static_cast<double>(all));
		int least = 64;
		for (uint64_t sum = 0; least > 1; least--)
		{
			sum += in_bucket[least];
			if (sum >= wanted)
				break;
		}
		// Each put where its power comes, the highest powers first.
		uint32_t from[66];
		from[65] = 0;
		for (int bucket = 64; bucket >= 0; bucket--)
			from[bucket] = from[bucket + 1] + count_in_bucket[bucket];
		std::vector<uint32_t> ordered(from[least]);
		uint32_t next[65];
		for (int bucket = 0; bucket <= 64; bucket++)
			next[bucket] = from[bucket + 1];
		for (uint32_t i = 0; i < counts.size(); i++)
		{
			const int bucket = std::bit_width(counts[i].ran);
			if (bucket >= least)
				ordered[next[bucket]++] = i;
		}
		uint64_t instructions = 0;
		uint32_t taken = 0;
		while (taken < ordered.size() && instructions < most)
			instructions += counts[ordered[taken++]].size;
		ordered.resize(taken);
		return ordered;
	}
} // namespace ps2n::hot
