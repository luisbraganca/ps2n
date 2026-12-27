// SPDX-License-Identifier: GPL-3.0-or-later
//
// A new game's memory cards (docs/adr/0105): 8 MB cards, formatted and empty,
// as files. Until then a new game's folder had none, and the core made two at
// the game's first start, blank as they leave a factory: each game then began
// with its own screens about a card that is not formatted, which the opening
// the wizard plays (opening_plan.h), on formatted cards, never goes through.
//
// The file is what PCSX2 keeps of a card: 16,384 pages of 512 bytes, each
// with the 16 bytes beside it that hold its error correction code. What is in
// them is what the PS2's own code writes when it formats such a card, the
// format's fixed values and nothing of anyone's. Held to a card one of the
// games formatted (tests/unit/wizard_tests.cpp).
//
// The bytes alone, without Qt, so that a unit test holds them.

#pragma once

#include "opening_plan.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace ps2n::wizard::memory_card
{
	inline constexpr size_t kPage = 512; // a page's data
	inline constexpr size_t kSpare = 16; // its error correction code, 12 bytes and 4 of zero
	inline constexpr size_t kPages = 16384; // 8 MB
	inline constexpr size_t kFile = kPages * (kPage + kSpare);

	/// When a card was formatted, by the console's clock, which runs on Japan's
	/// time wherever the console is.
	struct Time
	{
		uint16_t year = 2000;
		uint8_t month = 1, day = 1, hour = 0, minute = 0, second = 0;
	};

	/// The error correction code of a page: for each 128 bytes of it a parity of
	/// their columns and two of their lines (a Hamming code).
	inline std::array<uint8_t, 12> ErrorCorrection(const uint8_t* page)
	{
		std::array<uint8_t, 12> code{};
		for (size_t part = 0; part < 4; part++)
		{
			uint8_t column = 0, line_0 = 0, line_1 = 0;
			for (int i = 0; i < 128; i++)
			{
				const uint8_t b = page[part * 128 + static_cast<size_t>(i)];
				// The parity of the bits of `b` that `mask` has.
				const auto parity = [b](int mask) {
					int v = b & mask;
					v ^= v >> 4;
					v ^= v >> 2;
					v ^= v >> 1;
					return v & 1;
				};
				column ^= static_cast<uint8_t>(parity(0x55) | (parity(0x33) << 1) | (parity(0x0F) << 2) | (parity(0xAA) << 4) |
											   (parity(0xCC) << 5) | (parity(0xF0) << 6));
				if (parity(0xFF))
				{
					line_0 ^= static_cast<uint8_t>(~i & 0x7F);
					line_1 ^= static_cast<uint8_t>(i);
				}
			}
			code[part * 3] = static_cast<uint8_t>(~column & 0x77);
			code[part * 3 + 1] = static_cast<uint8_t>(~line_0 & 0x7F);
			code[part * 3 + 2] = static_cast<uint8_t>(~line_1 & 0x7F);
		}
		return code;
	}

	/// An 8 MB card, formatted at `made` and empty: the file PCSX2 plays it from.
	inline std::vector<uint8_t> Formatted(const Time& made)
	{
		std::vector<uint8_t> file(kFile, 0xFF);
		const auto write = [&file](size_t page, const uint8_t* data) {
			uint8_t* const at = file.data() + page * (kPage + kSpare);
			std::memcpy(at, data, kPage);
			const std::array<uint8_t, 12> code = ErrorCorrection(data);
			std::memcpy(at + kPage, code.data(), code.size());
			std::memset(at + kPage + code.size(), 0, kSpare - code.size());
		};
		const auto put32 = [](uint8_t* at, uint32_t v) {
			for (int i = 0; i < 4; i++)
				at[i] = static_cast<uint8_t>(v >> (8 * i));
		};

		// The first block, sixteen pages: the superblock, the rest of it as
		// erased. (The card's flags as the PS2 writes them on a card PCSX2 plays
		// from a file, one with its error correction code beside each page; the
		// folder the opening plays as a card has none.)
		std::vector<uint8_t> superblock = opening::FormattedSuperblock();
		superblock[0x151] = 0x2B;
		for (size_t page = 0; page < 16; page++)
			write(page, superblock.data() + page * kPage);

		// The table of the tables, cluster 8 (a cluster is two pages): where the
		// 32 clusters of the file allocation table are.
		std::array<uint8_t, 2 * kPage> cluster;
		const auto write_cluster = [&](size_t number) {
			write(number * 2, cluster.data());
			write(number * 2 + 1, cluster.data() + kPage);
		};
		constexpr uint32_t kFirstTable = 9, kTables = 32, kEntries = 256;
		cluster.fill(0xFF);
		for (uint32_t i = 0; i < kTables; i++)
			put32(cluster.data() + 4 * i, kFirstTable + i);
		write_cluster(8);

		// The file allocation table, an entry to a cluster that can hold files:
		// the first is the root directory's only one; every other is free, up to
		// the last the superblock lets files have (alloc_end).
		constexpr uint32_t kLastOfAFile = 0xFFFFFFFFu, kFree = 0x7FFFFFFFu, kAllocEnd = 8135;
		for (uint32_t table = 0; table < kTables; table++)
		{
			for (uint32_t i = 0; i < kEntries; i++)
			{
				const uint32_t entry = table * kEntries + i;
				put32(cluster.data() + 4 * i, entry == 0 || entry >= kAllocEnd ? kLastOfAFile : kFree);
			}
			write_cluster(kFirstTable + table);
		}

		// The root directory, the first cluster files can have (alloc_offset): its
		// own entry, two in it, and its parent's, itself.
		cluster.fill(0);
		const auto entry = [&](uint8_t* at, uint32_t mode, uint32_t length, const char* name) {
			put32(at, mode);
			put32(at + 4, length);
			for (const size_t time : {size_t{8}, size_t{0x18}}) // made, and last written
			{
				at[time + 1] = made.second;
				at[time + 2] = made.minute;
				at[time + 3] = made.hour;
				at[time + 4] = made.day;
				at[time + 5] = made.month;
				at[time + 6] = static_cast<uint8_t>(made.year);
				at[time + 7] = static_cast<uint8_t>(made.year >> 8);
			}
			std::memcpy(at + 0x40, name, std::strlen(name));
		};
		entry(cluster.data(), 0x8427, 2, ".");
		entry(cluster.data() + kPage, 0xA426, 0, "..");
		write_cluster(41);
		return file;
	}
} // namespace ps2n::wizard::memory_card
