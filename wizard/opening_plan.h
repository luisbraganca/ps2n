// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the wizard plays of a new game before it is first played (docs/adr/0080):
// its opening, run by the game's folder's own code from boot without a window,
// so that what the game ran there is compiled before anyone plays it. These
// are the parts of it that are plain rules, apart from the Qt that runs it
// (opening.cpp), so that the unit tests take them (tests/unit/wizard_tests.cpp).
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace ps2n::wizard::opening
{
	// How far the opening goes: 3 minutes of a game shown at 60 frames a second;
	// on the development computer about 4.5 minutes with nothing compiled, and
	// less on a faster one. The maintainer's "Up to about 5 minutes" for making a
	// game's folder take longer (docs/adr/0080) is the run and the compile after it.
	inline constexpr int kFrames = 10800;
	inline constexpr int kSeconds = 270;

	// The controller: START at frame 600, then CROSS and START in turn every 300
	// frames, each held 4 frames: past a "Press START" screen, a language to
	// choose, a menu's first choice (measured: Gran Turismo 3's opening got into
	// a race so). Lines of ps2n-host -pad's script.
	inline std::vector<std::string> PadScript(int frames = kFrames)
	{
		std::vector<std::string> lines = {"# The controller for a game's opening the wizard runs (docs/adr/0080): START, then CROSS",
			"# and START in turn every 300 frames. Nothing in it comes from a game.", "# frame  input  frames held"};
		bool start = true;
		for (int frame = 600; frame <= frames; frame += 300)
		{
			lines.push_back(std::to_string(frame) + (start ? " start 4" : " cross 4"));
			start = !start;
		}
		return lines;
	}

	// When the opening has met all it is going to: nothing new for kQuietFrames
	// frames, past kLeastFrames. A film plays without meeting new code, so not
	// before the presses have had time to get past one (Jak and Daxter's title
	// screen goes on meeting none for minutes; Gran Turismo 3's menus meet some
	// at every new screen).
	inline constexpr int kLeastFrames = 4800;
	inline constexpr int kQuietFrames = 2400;

	class Quiet
	{
	public:
		// The run's progress: at `frame`, `met` pieces of code met so far. True
		// when the run may stop.
		bool Note(int frame, uint64_t met)
		{
			if (met != m_met || m_since < 0)
			{
				m_met = met;
				m_since = frame;
			}
			return frame >= kLeastFrames && frame - m_since >= kQuietFrames;
		}

	private:
		uint64_t m_met = 0;
		int m_since = -1;
	};

	// The memory cards the opening plays on: new, empty and formatted, so that a
	// game asks nothing about them (Agent Under Fire stops at "memory card (8MB)
	// is unformatted" otherwise). PCSX2 plays a folder as a memory card (a
	// "folder memory card"), formatted where its _pcsx2_superblock file holds
	// the card's first block with the superblock in it, its files then the
	// folder's (pcsx2/SIO/Memcard/MemoryCardFolder.cpp, LoadMemoryCardData: it
	// reads the whole block, 8 KB). This is that block of an 8 MB card as the PS2
	// formats one: the superblock's fixed values of the format, nothing of
	// anyone's; the rest of the block as erased flash holds it.
	inline constexpr size_t kCardBlock = 0x2000;
	inline std::vector<uint8_t> FormattedSuperblock()
	{
		std::vector<uint8_t> b(kCardBlock, 0xFF);
		std::memset(b.data(), 0, 0x154);
		const char magic[] = "Sony PS2 Memory Card Format ";
		std::memcpy(b.data(), magic, sizeof(magic) - 1);
		const char version[] = "1.2.0.0";
		std::memcpy(b.data() + 0x1c, version, sizeof(version) - 1);
		const auto put16 = [&b](size_t at, uint16_t v) {
			b[at] = static_cast<uint8_t>(v);
			b[at + 1] = static_cast<uint8_t>(v >> 8);
		};
		const auto put32 = [&b](size_t at, uint32_t v) {
			for (int i = 0; i < 4; i++)
				b[at + i] = static_cast<uint8_t>(v >> (8 * i));
		};
		put16(0x28, 512); // page_len
		put16(0x2a, 2); // pages_per_cluster
		put16(0x2c, 16); // pages_per_block
		put16(0x2e, 0xFF00); // unused
		put32(0x30, 8192); // clusters_per_card
		put32(0x34, 41); // alloc_offset
		put32(0x38, 8135); // alloc_end
		put32(0x3c, 0); // rootdir_cluster
		put32(0x40, 1023); // backup_block1
		put32(0x44, 1022); // backup_block2
		put32(0x50, 8); // ifc_list[0]
		for (size_t at = 0xd0; at < 0x150; at += 4)
			put32(at, 0xFFFFFFFFu); // bad_block_list: none
		b[0x150] = 2; // card_type: PS2
		b[0x151] = 0x52; // card_flags
		return b;
	}
} // namespace ps2n::wizard::opening
