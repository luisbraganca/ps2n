// SPDX-License-Identifier: GPL-3.0-or-later
//
// PS2Native's EE provider for the PCSX2 core: the dispatcher of code compiled
// ahead of time, and the fallback interpreter for everything else.
//
// docs/execution-model.md describes the model; runtime/include/ps2n/recomp.h
// defines the contract with compiled code.
//
// Both count time, and test for events, exactly as PCSX2's EE recompiler
// does: by the blocks it would have formed, which rec_blocks.h keeps. The
// interpreter carries those blocks out instruction by instruction; compiled
// code asks at every label where the block it is in ends. Each function here
// that stands for a part of the recompiler's generated code names it (PCSX2
// v2.9.198, pcsx2/x86, Copyright 2002-2026 PCSX2 Dev Team, GPL-3.0+).
//
// An instruction is carried out with PS2Native's own semantics where those
// exist (runtime/include/ps2n/ops_*.h). Every other instruction is carried
// out by PCSX2's interpreter function for it, reached through PCSX2's opcode
// table, and counted as delegated.
//
// Not implemented, and so different from PCSX2's recompiler (the list is in
// docs/execution-model.md):
//  - GoemonTlbHack (a game fix PCSX2 applies at JAL and JR);
//  - its throwing away of every block when it runs out of room for code.

#include "ee_provider.h"
#include "overlays.h"
#include "rec_blocks.h"
#include "vu_interp.h"

#include "ps2n/hot_blocks.h"

#include "ps2n/codehash.h"
#include "ps2n/ops_int.h"
#include "ps2n/ops_vu0.h"
#include "ps2n/r5900.h"
#include "ps2n/rec_cop2.h"
#include "ps2n/rec_rules.h"
#include "ps2n/recomp.h"
#include "ps2n/romdir.h"

#include "pcsx2/PrecompiledHeader.h"

#include "pcsx2/Common.h"
#include "pcsx2/Dmac.h"
#include "pcsx2/MTVU.h"
#include "pcsx2/R3000A.h"
#include "pcsx2/R5900OpcodeTables.h"
#include "pcsx2/VMManager.h"
#include "pcsx2/VU.h"
#include "pcsx2/VUmicro.h"

#include "common/FastJmp.h"

#include "fmt/format.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

// Defined in pcsx2/VU0.cpp; PCSX2 declares it in no header.
void _vu0WaitMicro(); // runs VU0's micro program until it ends or stops at an M bit

using ps2n::ee::FunctionInfo;
using ps2n::ee::ImageInfo;
using ps2n::ee::kUnwind;
using ps2n::ee::StaticFn;
using ps2n::ee::blocks::Block;
using ps2n::ee::blocks::Step;
using ps2n::r5900::Insn;
using ps2n::r5900::Op;
namespace blocks = ps2n::ee::blocks;

namespace
{
	ps2n::ee::Stats s_stats;

	// What the interpreter has counted, in eighths of a cycle: everything, and
	// inside the compiled executable's code. Where the block being carried out
	// belongs.
	u64 s_interpreted_eighths = 0;
	u64 s_interpreted_eighths_in_image = 0;
	bool s_interpreting_image = false;

	// Where Execute() returns to when execution is to stop (value 1) or the
	// current instruction is abandoned (value 0).
	fastjmp_buf s_jmp;

	bool s_exit_requested = false;
	bool s_executing = false;

	// Every block is to be thrown away before the next one is formed (the
	// recompiler's eeRecNeedsReset).
	bool s_blocks_need_reset = false;

	// The cost of a block of each number of eighths below kCycleTable, and
	// what a flush keeps of them, at the rate ps2n::ee::cycleRate says.
	void MakeCycleTable()
	{
		for (uint32_t eighths = 0; eighths < ps2n::ee::kCycleTable; eighths++)
			ps2n::ee::cycleTable[eighths] = ps2n::ee::scaledBlockCycles(eighths);
		const int32_t rate = ps2n::ee::cycleRate;
		ps2n::ee::remainderMask = rate > 1 ? (1u << (rate + 2)) - 1 : 7u;
	}

	// recResetRaw(): every block thrown away. Those formed from here on count
	// by the EE cycle rate setting as it is now (ps2n/recomp.h): the
	// recompiler reads it whenever it forms one, and the core throws every
	// block away whenever it changes.
	void ResetBlocks()
	{
		const int32_t rate = EmuConfig.Speedhacks.EECycleRate;
		if (rate != ps2n::ee::cycleRate)
		{
			ps2n::ee::cycleRate = rate;
			MakeCycleTable();
		}
		blocks::Reset();
	}

	// ---- compiled code -------------------------------------------------------
	const ImageInfo* const* s_images = nullptr;
	size_t s_image_count = 0;
	bool s_static_enabled = true;

	// The images in use: the BIOS's (ImageInfo::kind), from the first
	// instruction on, while the ROM is the one they were made from; the
	// executable's, from its entry point on; and of the executables it loads
	// itself, the one whose code memory holds, at most one over any address.
	// Their code ranges do not overlap.
	struct InUse
	{
		const ImageInfo* image;
		// Put in use beside the others while the machine ran (UseAdded,
		// docs/adr/0102): what it lacks is noted of the others alone
		// (RecordMissing), as it was before it came.
		bool added = false;
	};
	std::vector<InUse> s_in_use;
	bool s_bios_looked_for = false;

	// For each image that has been in use, one bit per instruction of its
	// code range: a block had to be interpreted from there. Kept when the
	// image goes out of use, for the capture.
	std::map<const ImageInfo*, std::vector<u64>> s_missing;

	// The executables the running one loads itself (ps2n::ee::kImageLoaded,
	// tied to it by its CRC), any of which is put in use when memory holds its
	// code (AdoptLoaded); and how many times each was.
	std::vector<const ImageInfo*> s_loaded;
	std::map<const ImageInfo*, u64> s_loaded_uses;

	// The executable's image among them, when there is one; and whether
	// compiled code is dispatched to at all.
	const ImageInfo* s_image = nullptr;
	bool s_dispatching = false;

	// Set when another executable has started: every compiled frame has to be
	// left, since it belongs to the one before.
	bool s_unwind_requested = false;

	// The code found in memory in the place of a function, when nothing
	// compiled matched it.
	std::vector<ps2n::ee::CapturedCode> s_captured;

	// Where compiled code handed over to the interpreter, and how often: the
	// rest of a block (by the instruction it left at), a whole block (by its
	// label).
	std::unordered_map<u32, u64> s_left_at;
	std::unordered_map<u32, u64> s_interpreted_at;

	// The compiled functions whose code ran, a bit for each of an image's
	// functions, and in the order they first did (GetFunctionsRan).
	std::map<const ImageInfo*, std::vector<u64>> s_ran_bits;
	std::vector<ps2n::ee::FunctionRan> s_ran_order;

	// ---- the BIOS ----------------------------------------------------------------
	// Whether the executable has reached its entry point: what ran before it
	// is the boot.
	bool s_after_entry = false;

	// The addresses in the BIOS's places at which the interpreter formed a
	// block; and the BIOS's files against memory when the executable reached
	// its entry point.
	std::unordered_set<u32> s_bios_starts;
	std::vector<ps2n::ee::BiosFileCheck> s_bios_at_entry;

	// The ROM's directory (ps2n/romdir.h) places the files the EE runs from RAM
	// where PCSX2 has them.
	static_assert(ps2n::bios::kRamPieces[0].address == (0x80000000u | EEKERNEL_START) &&
				  ps2n::bios::kRamPieces[1].address == EENULL_START && ps2n::bios::kRamPieces[2].address == EELOAD_START);

	// The files of the ROM's directory that the EE runs, read from the ROM in
	// memory the first time they are needed.
	struct BiosLayout
	{
		bool read = false;
		std::vector<ps2n::bios::RomFile> files;
		u32 kernel_size = 0, idle_size = 0, loader_size = 0; // in bytes
	};
	BiosLayout s_bios;

	const BiosLayout& Bios()
	{
		if (!s_bios.read && eeMem)
		{
			s_bios.read = true;
			s_bios.files = ps2n::bios::readRomDirectory(eeMem->ROM, Ps2MemSize::Rom);
			const auto size = [](const char* name) {
				const std::optional<ps2n::bios::RomFile> f = ps2n::bios::findRomFile(s_bios.files, name);
				return f ? f->size : 0u;
			};
			s_bios.kernel_size = size("KERNEL");
			s_bios.idle_size = size("EENULL");
			s_bios.loader_size = size("EELOAD");
		}
		return s_bios;
	}

	// Which of the BIOS's places (ps2n::ee::BiosPlace) a block that begins at
	// `pc` lies in, or kBiosPlaces when it is none of them: user memory from
	// 00100000, where the executable is.
	u8 BiosPlaceOf(u32 pc)
	{
		const u32 hw = blocks::Physical(pc);
		if (hw == ~0u)
			return ps2n::ee::kBiosPlaces;
		if (hw >= 0x1E000000u) // the ROMs, as blocks::Physical() files them
			return ps2n::ee::kBiosRom;
		const BiosLayout& bios = Bios();
		if (pc >= 0xA0000000u)
			return ps2n::ee::kBiosUncached;
		if (pc >= 0x80000000u)
			return (hw - EEKERNEL_START) < bios.kernel_size ? ps2n::ee::kBiosKernel : ps2n::ee::kBiosKernelOther;
		if (pc >= 0x00100000u)
			return ps2n::ee::kBiosPlaces;
		if (pc - EENULL_START < bios.idle_size)
			return ps2n::ee::kBiosIdle;
		if (pc - EELOAD_START < bios.loader_size)
			return ps2n::ee::kBiosLoader;
		return ps2n::ee::kBiosLowOther;
	}

	// The BIOS's files that the EE runs from RAM, each against what memory
	// holds where it runs.
	std::vector<ps2n::ee::BiosFileCheck> CompareBiosFilesNow()
	{
		std::vector<ps2n::ee::BiosFileCheck> checks;
		if (!eeMem)
			return checks;
		const BiosLayout& bios = Bios();
		for (const ps2n::bios::RamPiece& piece : ps2n::bios::kRamPieces)
		{
			const u32 hw = blocks::Physical(piece.address);
			ps2n::ee::BiosFileCheck check;
			check.file = piece.file;
			check.address = piece.address;
			if (const std::optional<ps2n::bios::RomFile> f = ps2n::bios::findRomFile(bios.files, piece.file))
			{
				check.words = std::min<u32>(f->size, Ps2MemSize::MainRam - hw) / 4;
				for (u32 i = 0; i < check.words; i++)
				{
					u32 rom, ram;
					std::memcpy(&rom, eeMem->ROM + f->offset + i * 4, 4);
					std::memcpy(&ram, eeMem->Main + hw + i * 4, 4);
					if (rom != ram)
					{
						if (!check.differing++)
							check.first = piece.address + i * 4;
						check.last = piece.address + i * 4;
						if (check.sample.size() < 256)
							check.sample.push_back({piece.address + i * 4, rom, ram});
					}
				}
			}
			checks.push_back(check);
		}
		return checks;
	}

	// The host stack: where Execute() was entered, and how far below that
	// compiled code may go before its frames are abandoned.
	uptr s_stack_base = 0;
	size_t s_stack_budget = 256 * 1024;

	// The record of event tests, for comparing one run with another: the file
	// being written, the file of an earlier run being compared with, where the
	// two first differed, and from which event test on the written lines are
	// followed by the registers.
	std::FILE* s_trace_file = nullptr;
	std::FILE* s_trace_reference = nullptr;
	std::string s_trace_mismatch;
	u64 s_trace_detail_from = ~0ull;

	// PC -> the image in use with an entry there and the function's index in
	// it, or -1.
	struct CacheEntry
	{
		u32 pc;
		s32 index;
		const ImageInfo* image;
	};
	constexpr u32 kCacheSize = 1u << 14;
	CacheEntry s_cache[kCacheSize];
	// Whether the label at the PC of s_cache's entry handed its block to the
	// interpreter, the last time one did (InterpretAtLabel): there the
	// dispatcher looks whether it would again before it enters the function
	// (docs/adr/0094). Only a hint, so that the dispatcher does not look up the
	// block at every other entry: what the block was told decides.
	bool s_cache_interprets[kCacheSize];

	// Which of a function's compiled forms a block's code is (Block::body).
	constexpr u8 kBodyFunction = 0; // the function as the executable has it; 1 + n: its variant n
	constexpr u8 kBodyNone = blocks::kBodyNone;
	constexpr u8 kBodyUnknown = blocks::kBodyUnknown;

	// A block of a page that is not write-protected, in a function's own code:
	// the image's table names it by the number of its record
	// (ps2n::ee::checkedRecords, ps2n::ee::kCheckedLimit), and compiled code
	// compares the block's words with memory at every execution itself
	// (ps2n::ee::askAbout), as PCSX2's code for the block does, without the
	// runtime looking the block up or deciding about it again. A record is in
	// use for as long as the place in the table it was given to still holds its
	// number: the place is zeroed when the block is thrown away (Block::cache),
	// and when its image is put in use again (Use()).
	using Checked = ps2n::ee::Checked;
	Checked (&s_checked)[ps2n::ee::kCheckedLimit] = ps2n::ee::checkedRecords;
	u32 s_checked_next = 1;

	// The number of a record that is not in use, or zero when all are.
	u32 NewChecked()
	{
		for (int round = 0; round < 2; round++)
		{
			while (s_checked_next < ps2n::ee::kCheckedLimit)
			{
				const u32 id = s_checked_next++;
				const Checked& c = s_checked[id];
				if (!c.place || *c.place != id)
					return id;
			}
			s_checked_next = 1;
		}
		return 0;
	}

	// Whether dispatch() fills ps2n::ee::callSites (SetCallSitesEnabled).
	bool s_call_sites_enabled = true;

	// What an empty place of ps2n::ee::callSites holds: the call goes to
	// dispatch(), as it would without them.
	uint32_t PS2N_CC CallThroughDispatch(uint32_t pc)
	{
		return ps2n::ee::dispatch(pc);
	}

	// Empties the places where dispatch() remembers the compiled function it
	// found for a call (ps2n/recomp.h). None may outlive a change of what
	// Lookup() would answer: of the images in use, of whether compiled code
	// runs at all. Every compiled function is entered through Lookup() first,
	// and every way that puts an image in use comes here, so the places are
	// emptied before compiled code first reads them.
	void FlushCallSites()
	{
		for (ps2n::ee::CallSite& site : ps2n::ee::callSites)
			site = {0xFFFFFFFFu, &CallThroughDispatch};
	}

	// Counts up whenever what Lookup() answers may change, which is also when
	// the images in use may: what the interpreter noted of a block for its
	// report (Block::noted, Block::missing_noted) holds while it stays the same.
	u64 s_images_epoch = 1;

	// Whether the interpreter carries code out as it did before it had ways of
	// its own to go faster (docs/adr/0080), the reference those ways are held
	// to: every block looked up, its steps by RunRecSteps' loop. Otherwise it
	// goes on from a block to the one that followed it the last time without
	// looking it up (ProviderExecute), and carries a block's steps out by its
	// own form of them (RunRecSteps).
	bool s_reference = false;

	void FlushCache()
	{
		s_images_epoch++;
		for (CacheEntry& e : s_cache)
			e = {0xFFFFFFFFu, -1, nullptr};
		std::fill(std::begin(s_cache_interprets), std::end(s_cache_interprets), false);
		FlushCallSites();
	}

	// Inside the executable's code.
	bool InImage(u32 pc)
	{
		return s_image && (pc - s_image->text_start) < (s_image->text_end - s_image->text_start);
	}

	// (Where each was found the last time, if it is still there: a session that
	// compiles as it is played, docs/adr/0102, has an image more in use for
	// every compile, and compiled code asks this each time it asks about a
	// block. Looked through only where that fails.)
	bool InUseImage(const ImageInfo* image)
	{
		static u32 s_found[64];
		u32& at = s_found[(reinterpret_cast<uintptr_t>(image) * 0x9E3779B97F4A7C15ull) >> 58];
		if (at < s_in_use.size() && s_in_use[at].image == image)
			return true;
		for (size_t i = 0; i < s_in_use.size(); i++)
		{
			if (s_in_use[i].image == image)
			{
				at = static_cast<u32>(i);
				return true;
			}
		}
		return false;
	}

	// The images in use of code the program ran outside its executable, or
	// loaded over it (ps2n::ee::kImageOutside), and which of them have a
	// function on a page of 4 KB, by the page's number. `standing`: how lately
	// one was found to hold code of which another, with other code there, was
	// looked at first (Identify): of two that both hold a block, the one whose
	// code is in memory, and not the one whose place it has taken.
	struct Outside
	{
		const ImageInfo* image;
		u64 standing = 0;
		bool added = false; // put in use beside the others while the machine ran (UseAdded)
	};
	std::vector<std::unique_ptr<Outside>> s_outside;
	std::unordered_map<u32, std::vector<Outside*>> s_outside_on_page;
	std::unordered_map<const ImageInfo*, Outside*> s_outside_of; // each by its image
	u64 s_standing = 0;

	// Those of the images put in use while the machine ran (AddImages) that are
	// of blocks compiled by themselves, what the interpreter spent its time in
	// (TakeHot), and not of all the code that was in memory together.
	std::unordered_set<const ImageInfo*> s_partial;

	void AddOutside(const ImageInfo& image, bool added = false)
	{
		s_outside.push_back(std::make_unique<Outside>(Outside{&image, 0, added}));
		Outside* const outside = s_outside.back().get();
		s_outside_of[&image] = outside;
		// One of all the code met, put in use while the machine ran: looked at
		// before the others on its pages, those of blocks compiled by themselves
		// among them, which it then takes the place of (AddImages). It is the
		// code that was last found in memory.
		const bool ahead = added && !s_partial.count(&image);
		if (ahead)
			outside->standing = ++s_standing;
		for (u32 i = 0; i < image.function_count; i++)
		{
			for (u32 page = image.functions[i].start >> 12; page <= (image.functions[i].end - 1) >> 12; page++)
			{
				std::vector<Outside*>& list = s_outside_on_page[page];
				if (ahead)
				{
					if (list.empty() || list.front() != outside)
						list.insert(list.begin(), outside);
				}
				else if (list.empty() || list.back() != outside)
					list.push_back(outside);
			}
		}
	}

	void ForgetOutside()
	{
		s_outside_on_page.clear();
		s_outside_of.clear();
		s_outside.clear();
	}

	// The images put in use beside those the host gave at first, while the
	// machine ran (AddImages), in that order; and how often any were: a block
	// that was nobody's before is looked at again.
	std::vector<const ImageInfo*> s_added;
	u32 s_additions = 0;

	// Puts `image` in use. Nothing is known of any of its blocks yet.
	void Use(const ImageInfo& image)
	{
		for (u32 i = 0; i < image.function_count; i++)
			std::memset(image.functions[i].blocks, 0, image.functions[i].leader_count * sizeof(u32));
		s_in_use.push_back({&image});
		if (image.kind == ps2n::ee::kImageOutside)
			AddOutside(image);
		s_missing[&image].resize(((image.text_end - image.text_start) / 4 + 63) / 64, 0);
		s_dispatching = s_static_enabled;
		FlushCache();
	}

	// The images of the executable whose CRC is `crc`, of those the host gave:
	// its own, that of the code it ran outside its own (as runs captured it),
	// and those of the executables it loads itself.
	struct ExecutableImages
	{
		const ImageInfo* image = nullptr;
		const ImageInfo* outside = nullptr;
		std::vector<const ImageInfo*> loaded;
	};

	ExecutableImages ImagesOf(u32 crc)
	{
		ExecutableImages found;
		for (size_t i = 0; i < s_image_count; i++)
		{
			const ImageInfo* image = s_images[i];
			if (image->crc != crc)
				continue;
			if (image->kind == ps2n::ee::kImageExecutable)
				found.image = image;
			else if (image->kind == ps2n::ee::kImageOutside)
				found.outside = image;
			else if (image->kind == ps2n::ee::kImageLoaded)
				found.loaded.push_back(image);
		}
		return found;
	}

	// Puts in use the image of the code the executable ran outside its own,
	// and after it those of other versions of that code at the same addresses
	// (docs/adr/0057). Returns how many functions those others have.
	u32 UseOutside(const ImageInfo& outside)
	{
		Use(outside);
		u32 other_functions = 0;
		for (u32 i = 0; i < outside.layer_count; i++)
		{
			Use(*outside.layers[i]);
			other_functions += outside.layers[i]->function_count;
		}
		return other_functions;
	}

	// Puts those of s_added that are of the executable's code in use beside what
	// is. The caches are emptied once, by whoever calls this. Returns how many
	// functions they have.
	u32 UseAdded(size_t from = 0)
	{
		u32 functions = 0;
		for (size_t i = from; i < s_added.size(); i++)
		{
			const ImageInfo& image = *s_added[i];
			if (!s_image || image.crc != s_image->crc || InUseImage(&image))
				continue;
			for (u32 k = 0; k < image.function_count; k++)
				std::memset(image.functions[k].blocks, 0, image.functions[k].leader_count * sizeof(u32));
			// (No record of what it lacks, a bit to each instruction from its
			// first function to its last: a session may be given hundreds of
			// such images, each megabytes wide.)
			s_in_use.push_back({&image, true});
			AddOutside(image, true);
			functions += image.function_count;
		}
		return functions;
	}

	// Chooses the image of the executable that has just reached its entry
	// point. The BIOS's stay in use.
	void SelectImage()
	{
		const u32 crc = VMManager::GetCurrentCRC();

		std::erase_if(s_in_use, [](const InUse& u) { return u.image->kind != ps2n::ee::kImageBios; });
		ForgetOutside();
		const ExecutableImages found = ImagesOf(crc);
		s_image = found.image;
		s_loaded = found.loaded;
		const ImageInfo* outside = found.outside;
		s_dispatching = s_static_enabled && !s_in_use.empty();
		s_stats.image = s_image;
		FlushCache();

		// Frames of the image used until now must not continue.
		s_unwind_requested = true;

		if (!s_image)
		{
			Console.WriteLn(Color_StrongOrange, "ps2n: no compiled code for the executable with CRC %08X; it is interpreted", crc);
			return;
		}

		Use(*s_image);
		static constexpr const char* kVu0Clamp[] = {"None", "Normal", "Extra", "Extra + Preserve Sign"};
		const bool vu0_clamp = (s_image->settings & ps2n::ee::kVu0ClampFixed) != 0;
		Console.WriteLn(Color_StrongGreen, "ps2n: %s compiled code of %s (CRC %08X): %u functions at %08X-%08X, by %s%s%s%s",
			s_dispatching ? "using" : "NOT using (switched off)", s_image->name, crc, s_image->function_count, s_image->text_start,
			s_image->text_end, s_image->generator,
			(s_image->settings & ps2n::ee::kFpuFull) ? ", its FPU instructions those of the clamping mode Full" : "",
			vu0_clamp ? ", its VU0 instructions those of the clamp mode " : "",
			vu0_clamp ? kVu0Clamp[ps2n::ee::Vu0ClampOf(s_image->settings)] : "");
		if (outside && (outside->function_count || outside->layer_count))
		{
			const u32 other_functions = UseOutside(*outside);
			Console.WriteLn(Color_StrongGreen, "ps2n: and of the code it ran outside its executable: %u functions at %08X-%08X%s",
				outside->function_count, outside->text_start, outside->text_end,
				outside->layer_count ?
					fmt::format("; other versions of it at the same addresses: {} images, {} functions", outside->layer_count, other_functions).c_str() :
					"");
		}
		if (UseAdded())
			FlushCache();
		for (const ImageInfo* loaded : s_loaded)
		{
			Console.WriteLn(Color_StrongGreen, "ps2n: and of %s, which it may load itself (CRC %08X): %u functions at %08X-%08X, used while in memory",
				loaded->name, loaded->program_crc, loaded->function_count, loaded->text_start, loaded->text_end);
		}
	}

	// The CRC the BIOS's images are chosen by: the whole ROM's.
	u32 RomCrc()
	{
		u32 crc = 0;
		for (u32 i = 0; i + 4 <= Ps2MemSize::Rom; i += 4)
		{
			u32 word;
			std::memcpy(&word, eeMem->ROM + i, 4);
			crc ^= word;
		}
		return crc;
	}

	// Puts the BIOS's images in use, from the first instruction on: those
	// made from the ROM the machine has, which the CRC of the whole ROM tells.
	void UseBios()
	{
		s_bios_looked_for = true;
		if (!eeMem)
			return;

		const u32 crc = RomCrc();
		bool any = false;
		for (size_t i = 0; i < s_image_count; i++)
		{
			const ImageInfo& image = *s_images[i];
			if (image.kind != ps2n::ee::kImageBios)
				continue;
			any = true;
			if (image.crc != crc)
				continue;
			Use(image);
			s_stats.bios_images++;
			s_stats.bios_functions += image.function_count;
		}
		s_dispatching = s_static_enabled && !s_in_use.empty();
		if (s_stats.bios_images)
		{
			Console.WriteLn(Color_StrongGreen, "ps2n: %s compiled code of the BIOS (CRC %08X): %u images, %u functions",
				s_dispatching ? "using" : "NOT using (switched off)", crc, static_cast<unsigned>(s_stats.bios_images),
				static_cast<unsigned>(s_stats.bios_functions));
		}
		else if (any)
		{
			Console.WriteLn(Color_StrongOrange, "ps2n: no compiled code for the BIOS with CRC %08X; its code is interpreted", crc);
		}
	}

	// The function of `image` that holds `pc`, or null.
	const FunctionInfo* FunctionOf(const ImageInfo& image, u32 pc)
	{
		if ((pc - image.text_start) >= (image.text_end - image.text_start))
			return nullptr;

		const FunctionInfo* begin = image.functions;
		const FunctionInfo* end = begin + image.function_count;
		const FunctionInfo* it = std::upper_bound(begin, end, pc, [](u32 a, const FunctionInfo& f) { return a < f.start; });
		if (it == begin)
			return nullptr;
		--it;
		return pc < it->end ? it : nullptr;
	}

	// The index of `pc` among the leaders of `image`, or -1 when it is not one.
	s32 LeaderIndex(const ImageInfo& image, u32 pc)
	{
		const u32* begin = image.leaders;
		const u32* end = begin + image.leader_count;
		const u32* it = std::lower_bound(begin, end, pc);
		return (it != end && *it == pc) ? static_cast<s32>(it - begin) : -1;
	}

	// Compiled code asked about a block at an address that is no leader of its
	// image. This cannot happen unless the recompiler and the runtime disagree;
	// it stops the run.
	[[noreturn, gnu::noinline]] void NotALeader(const ImageInfo& image, u32 pc)
	{
		Console.Error("ps2n: compiled code of %s asked about a block at %08X, where it has no leader", image.name, pc);
		pxFailRel("ps2n: compiled code asked about a block where its image has no leader");
		std::abort();
	}

	// The function of the image that can be entered at `pc`, or -1.
	s32 FindEntry(const ImageInfo& image, u32 pc)
	{
		const FunctionInfo* f = FunctionOf(image, pc);
		if (!f)
			return -1;

		const u32* leaders = image.leaders + f->first_leader;
		if (!std::binary_search(leaders, leaders + f->leader_count, pc))
			return -1;
		return static_cast<s32>(f - image.functions);
	}

	// The image in use and the function of it that can be entered at `pc`.
	__fi const CacheEntry& LookupEntry(u32 pc)
	{
		CacheEntry& e = s_cache[(pc >> 2) & (kCacheSize - 1)];
		if (e.pc != pc)
		{
			e = {pc, -1, nullptr};
			s_cache_interprets[(pc >> 2) & (kCacheSize - 1)] = false;
			// The image that holds the block there, where that is known.
			if (const Block* const block = blocks::Find(pc); block && block->start == pc && block->owner && block->body != kBodyUnknown &&
				block->body != kBodyNone && InUseImage(static_cast<const ImageInfo*>(block->owner)))
			{
				const ImageInfo& owner = *static_cast<const ImageInfo*>(block->owner);
				if (const s32 index = FindEntry(owner, pc); index >= 0)
				{
					e.index = index;
					e.image = &owner;
					return e;
				}
			}
			// Those the host gave at first, in their order; then those put in use
			// beside them since (docs/adr/0102), in theirs, of which only the ones
			// with a function on that page are looked at: there may be hundreds.
			for (const InUse& u : s_in_use)
			{
				if (u.added)
					continue;
				const s32 index = FindEntry(*u.image, pc);
				if (index >= 0)
				{
					e.index = index;
					e.image = u.image;
					return e;
				}
			}
			if (const auto page = s_outside_on_page.find(pc >> 12); page != s_outside_on_page.end())
			{
				for (const Outside* const outside : page->second)
				{
					if (!outside->added)
						continue;
					const s32 index = FindEntry(*outside->image, pc);
					if (index >= 0)
					{
						e.index = index;
						e.image = outside->image;
						return e;
					}
				}
			}
		}
		return e;
	}

	// The compiled function to enter at `pc`, or null.
	__fi StaticFn Lookup(u32 pc)
	{
		if (!s_dispatching)
			return nullptr;

		const CacheEntry& e = LookupEntry(pc);
		return e.index < 0 ? nullptr : e.image->functions[e.index].fn;
	}

	// The block at `pc` where the label there of `image`'s function would only
	// hand it to the interpreter, as it was told the last time it asked
	// (Block::told, AnsweredBefore), or null.
	__fi Block* InterpretedAtEntry(const ImageInfo* image, u32 pc)
	{
		Block* const block = blocks::Find(pc);
		if (!block || block->start != pc)
			return nullptr;
		const blocks::Told& told = block->told;
		return (told.other && told.image == image && told.body == kBodyFunction && told.images == s_images_epoch) ? block : nullptr;
	}

	// Whether `pc` is in one of the BIOS's files, where the BIOS's images have
	// their code (ps2n/romdir.h): the ROM, the kernel's, the idle thread's, the
	// program loader's. RAM through the uncached mirror is taken where the
	// kernel's segment has it.
	bool InBiosFile(u32 pc)
	{
		u32 at = pc;
		if (pc >= 0xA0000000u && pc < 0xC0000000u && blocks::Physical(pc) < Ps2MemSize::MainRam)
			at = pc - 0x20000000u;
		const u8 place = BiosPlaceOf(at);
		return place == ps2n::ee::kBiosRom || place == ps2n::ee::kBiosKernel || place == ps2n::ee::kBiosIdle ||
			   place == ps2n::ee::kBiosLoader;
	}

	// Notes that compiled code ran a block of the function of `image` that
	// holds `pc` (asked once for each block it runs, by blockStart()).
	void MarkRan(const ImageInfo& image, u32 pc)
	{
		// (What was compiled beside the game, docs/adr/0102, is in none of the
		// modules the order is for: the compile after the session has it as
		// another image's.)
		if (std::strncmp(image.id, "more_", 5) == 0)
			return;
		const FunctionInfo* f = FunctionOf(image, pc);
		if (!f)
			return;
		const size_t i = static_cast<size_t>(f - image.functions);
		std::vector<u64>& bits = s_ran_bits[&image];
		if (bits.empty())
			bits.resize((image.function_count + 63) / 64, 0);
		if (bits[i / 64] & (1ull << (i % 64)))
			return;
		bits[i / 64] |= 1ull << (i % 64);
		s_ran_order.push_back({image.id, f->start});
	}

	// Whether an image in use has a function that holds `pc`.
	bool HeldByImage(u32 pc)
	{
		for (const InUse& u : s_in_use)
		{
			if (FunctionOf(*u.image, pc))
				return true;
		}
		return false;
	}

	// Whether an executable the program loaded itself, in use, has a function
	// that holds `pc`: what runs there is that executable's, which its own
	// capture names (CaptureCode, RecordMissing).
	bool HeldByLoaded(u32 pc)
	{
		for (const InUse& u : s_in_use)
		{
			// (One put in use beside the others is of code outside the executables.)
			if (!u.added && u.image->kind == ps2n::ee::kImageLoaded && FunctionOf(*u.image, pc))
				return true;
		}
		return false;
	}

	void RecordMissing(u32 pc);

	// RecordMissing() for the block about to be interpreted at `pc`, `block`
	// when it has been formed already: once for as long as the images in use
	// stay what they are, since marking it again changes nothing.
	__fi void NoteMissing(Block* block, u32 pc)
	{
		if (block && block->missing_noted == s_images_epoch && block->start == pc) [[likely]]
			return;
		RecordMissing(pc);
		if (block && s_dispatching && block->start == pc)
			block->missing_noted = s_images_epoch;
	}

	bool CodeInMemory(const ImageInfo& image, u32 pc, bool its_own = false);

	// A block of the executable's own code begins at `pc`, where the code
	// compiled of it cannot be entered, noted for the first time: kept by
	// itself, for what is compiled while the game is played (docs/adr/0102).
	[[gnu::noinline]] bool KeepAlone(u32 pc)
	{
		Block* const block = blocks::Find(pc);
		if (!block || block->start != pc)
			return false;
		block->flags |= blocks::kNewCode; // (for TakeHot())
		ps2n::ee::overlays::MetAlone(pc, std::max(block->nominal_end, pc + block->size * 4));
		return true;
	}

	// Such a block formed again, after the first time it was noted: for
	// TakeHot() as it was.
	[[gnu::noinline]] void FlagAlone(u32 pc)
	{
		Block* const block = blocks::Find(pc);
		if (block && block->start == pc)
			block->flags |= blocks::kNewCode;
	}

	void RecordMissing(u32 pc)
	{
		if (!s_dispatching)
			return;
		for (const InUse& u : s_in_use)
		{
			if (u.added)
				continue;
			const u32 offset = pc - u.image->text_start;
			if (offset < u.image->text_end - u.image->text_start)
			{
				// Other code in the executable's place is kept as what it is
				// (overlays::Met): where it begins is no entry of the executable's.
				if (u.image == s_image && !CodeInMemory(*u.image, pc, true))
					return;
				const u32 bit = offset / 4;
				u64& bits = s_missing[u.image][bit / 64];
				const bool first = !(bits & (1ull << (bit % 64)));
				if (first && u.image->kind != ps2n::ee::kImageBios)
					s_stats.new_code++;
				bits |= 1ull << (bit % 64);
				// (Kept alone, a compile beside the game is given it; any other is
				// left for the compile at the menu or after the session.)
				bool kept = false;
				if (first && u.image == s_image)
					kept = KeepAlone(pc);
				else if (u.image == s_image)
					FlagAlone(pc);
				if (first && !kept && u.image->kind != ps2n::ee::kImageBios)
					s_stats.new_code_left++;
				return;
			}
		}
	}

	// The fingerprint of the code in guest memory at [start, end), or 0 when
	// it is not all plain memory.
	u64 HashOfMemory(u32 start, u32 end)
	{
		ps2n::CodeHash hash;
		for (u32 addr = start; addr < end;)
		{
			const auto entry = vtlb_private::vtlbdata.vmap[addr >> vtlb_private::VTLB_PAGE_BITS];
			if (entry.isHandler(addr))
				return 0;

			const u32 page_end = std::min(end, (addr | vtlb_private::VTLB_PAGE_MASK) + 1);
			const u8* p = reinterpret_cast<const u8*>(entry.assumePtr(addr));
			for (; addr < page_end; addr += 4, p += 4)
			{
				u32 word;
				std::memcpy(&word, p, 4);
				hash.add(word);
			}
		}
		return hash.value;
	}

	// Keeps the words in memory in the place of function `f` of `image`, for
	// the host to hand to the recompiler: for an executable the program loads
	// itself, named by that executable's CRC.
	void CaptureCode(const ImageInfo& image, const FunctionInfo& f)
	{
		ps2n::ee::CapturedCode code;
		code.start = f.start;
		code.program = image.kind == ps2n::ee::kImageLoaded ? image.program_crc : 0;
		for (u32 addr = f.start; addr < f.end; addr += 4)
		{
			const auto entry = vtlb_private::vtlbdata.vmap[addr >> vtlb_private::VTLB_PAGE_BITS];
			if (entry.isHandler(addr))
				return;

			u32 word;
			std::memcpy(&word, reinterpret_cast<const void*>(entry.assumePtr(addr)), 4);
			code.words.push_back(word);
		}

		for (const ps2n::ee::CapturedCode& have : s_captured)
		{
			if (have.program == code.program && have.start == code.start && have.words == code.words)
				return;
		}
		s_captured.push_back(std::move(code));
		s_stats.new_code++;
		s_stats.new_code_left++;
	}

	// Whether memory holds `image`'s code at `pc`: the words of the segment
	// of its function that `pc` is in, from the leader at or before it to the
	// next, are those the function or, unless `its_own`, one of its variants was
	// compiled from.
	bool CodeInMemory(const ImageInfo& image, u32 pc, bool its_own)
	{
		const FunctionInfo* f = FunctionOf(image, pc);
		if (!f)
			return false;
		const u32* first = image.leaders + f->first_leader;
		const u32* last = first + f->leader_count;
		const u32* next = std::upper_bound(first, last, pc);
		if (next == first)
			return false;
		const u32 index = static_cast<u32>(next - 1 - image.leaders);
		const u64 hash = HashOfMemory(image.leaders[index], next != last ? *next : f->end);
		if (hash == 0)
			return false;
		if (hash == image.segment_hashes[index])
			return true;
		for (u32 v = 0; v < f->variant_count && !its_own; v++)
		{
			if (hash == image.variants[f->first_variant + v].segment_hashes[index - f->first_leader])
				return true;
		}
		return false;
	}

	// The executable the program loaded itself, in use, that has a function at
	// `pc`, or null.
	const ImageInfo* LoadedAt(u32 pc)
	{
		for (const InUse& u : s_in_use)
		{
			if (!u.added && u.image->kind == ps2n::ee::kImageLoaded && FunctionOf(*u.image, pc))
				return u.image;
		}
		return nullptr;
	}

	// Whether code the program loaded ends at `pc`, where the recompiler's
	// image of something else has its code (overlays::Held): the BIOS's files,
	// an executable the program loaded itself, and a function of the
	// executable's of which memory holds every word.
	bool HeldElsewhere(u32 pc)
	{
		if (InBiosFile(pc) || HeldByLoaded(pc))
			return true;
		const FunctionInfo* const f = InImage(pc) ? FunctionOf(*s_image, pc) : nullptr;
		if (!f)
			return false;
		for (u32 i = 0; i < f->leader_count; i++)
		{
			const u32 index = f->first_leader + i;
			const u64 hash = HashOfMemory(s_image->leaders[index], i + 1 < f->leader_count ? s_image->leaders[index + 1] : f->end);
			if (hash == 0 || hash != s_image->segment_hashes[index])
				return false;
		}
		return true;
	}

	// `block` is code no compiled code was made from, or (`is_new` false) only as
	// a version of a function of the executable's whose place it is in, or of
	// single blocks: kept for the recompiler, with all it leads to
	// (runtime/overlays.h).
	void NoteOverlay(Block& block, bool is_new)
	{
		if (!s_image)
			return;
		// (For TakeHot(), whatever is kept of it below.)
		if (is_new)
			block.flags |= blocks::kNewCode;
		// The words the runtime compares with memory before compiled code runs
		// the block (IdentifyBody): from its start to where the scan for its end
		// stopped, past a block cut short there, or to its last instruction
		// where that is further.
		if (ps2n::ee::overlays::Met(block.start, std::max(block.nominal_end, block.start + block.size * 4), &HeldElsewhere, is_new) && is_new)
			s_stats.new_code++;
	}

	// A block was just formed at `pc`. Where the executable loads others
	// itself (ps2n::ee::kImageLoaded) and the one of them whose code memory
	// holds there is not in use, it is put in use, and any other of them over
	// the same addresses taken out of use; compiled code of one taken out
	// that is running is left. Nothing else tells which of them is in memory:
	// the core does not see the executable change. Each block is still
	// compared with memory before compiled code runs it (IdentifyBody).
	void AdoptLoaded(u32 pc)
	{
		if (s_loaded.empty() || !s_static_enabled)
			return;
		for (const InUse& u : s_in_use)
		{
			if (!u.added && u.image->kind == ps2n::ee::kImageLoaded && CodeInMemory(*u.image, pc))
				return;
		}
		for (const ImageInfo* image : s_loaded)
		{
			if (InUseImage(image) || !CodeInMemory(*image, pc))
				continue;
			const size_t replaced = std::erase_if(s_in_use, [image](const InUse& u) {
				return u.image->kind == ps2n::ee::kImageLoaded && u.image->text_start < image->text_end && image->text_start < u.image->text_end;
			});
			Use(*image);
			s_loaded_uses[image]++;
			if (replaced)
				s_unwind_requested = true;
			Console.WriteLn(Color_StrongGreen, "ps2n: using compiled code of %s, which the executable loaded itself (CRC %08X), from %08X",
				image->name, image->program_crc, pc);
			return;
		}
	}

	// ---- time and events -----------------------------------------------------
	// Folds the machine's state at an event test into the run's fingerprint.
	// Event tests happen at the same instructions and cycle counts whether a
	// block was compiled or interpreted, so two runs of one program must
	// produce the same sequence, and the first difference says where they
	// part.
	void RecordEventTest()
	{
		// Only when a run is being recorded or compared: this reads a kilobyte
		// and a half of registers, at every event test.
		if (!s_trace_file && !s_trace_reference)
			return;

		u64 h = s_stats.trace_hash;
		const auto fold = [&h](const void* data, size_t size) {
			const u8* p = static_cast<const u8*>(data);
			for (size_t i = 0; i < size; i++)
				h = (h ^ p[i]) * 1099511628211ull;
		};
		fold(&cpuRegs.pc, sizeof(cpuRegs.pc));
		fold(&cpuRegs.cycle, sizeof(cpuRegs.cycle));
		fold(&cpuRegs.GPR, sizeof(cpuRegs.GPR));
		fold(&cpuRegs.HI, sizeof(cpuRegs.HI));
		fold(&cpuRegs.LO, sizeof(cpuRegs.LO));
		fold(&cpuRegs.sa, sizeof(cpuRegs.sa));
		fold(&cpuRegs.CP0, sizeof(cpuRegs.CP0));
		fold(&fpuRegs, sizeof(fpuRegs));
		fold(&VU0.VF, sizeof(VU0.VF));
		fold(&VU0.VI, sizeof(VU0.VI));
		// The IOP's place, its time and its registers (step G12): it is between
		// two of its blocks here, whatever carries them out.
		fold(&psxRegs.pc, sizeof(psxRegs.pc));
		fold(&psxRegs.cycle, sizeof(psxRegs.cycle));
		fold(&psxRegs.GPR, sizeof(psxRegs.GPR));
		fold(&psxRegs.CP0, sizeof(psxRegs.CP0));
		s_stats.trace_hash = h;

		using ull = unsigned long long;
		char line[96];
		std::snprintf(line, sizeof(line), "%llu %08X %llu %016llX", static_cast<ull>(s_stats.event_tests), cpuRegs.pc,
			static_cast<ull>(cpuRegs.cycle), static_cast<ull>(h));

		if (s_trace_file)
		{
			std::fprintf(s_trace_file, "%s\n", line);
			if (s_stats.event_tests >= s_trace_detail_from)
			{
				// Lines that begin with a space are for reading, not comparing.
				for (u32 r = 0; r < 32; r++)
				{
					std::fprintf(s_trace_file, "%s%s=%016llX%s", (r % 8) ? " " : "  ", ps2n::r5900::gprName(r),
						static_cast<ull>(cpuRegs.GPR.r[r].UD[0]), (r % 8 == 7) ? "\n" : "");
				}
				std::fprintf(s_trace_file, "  hi=%016llX lo=%016llX hi1=%016llX lo1=%016llX sa=%X fcr31=%08X status=%08X epc=%08X\n",
					static_cast<ull>(cpuRegs.HI.UD[0]), static_cast<ull>(cpuRegs.LO.UD[0]), static_cast<ull>(cpuRegs.HI.UD[1]),
					static_cast<ull>(cpuRegs.LO.UD[1]), cpuRegs.sa, fpuRegs.fcr31, cpuRegs.CP0.n.Status.val, cpuRegs.CP0.n.EPC);
			}
		}

		if (s_trace_reference && s_trace_mismatch.empty())
		{
			char reference[1024];
			bool have = false;
			while (std::fgets(reference, sizeof(reference), s_trace_reference))
			{
				if (reference[0] != ' ')
				{
					have = true;
					break;
				}
			}
			if (have)
				reference[std::strcspn(reference, "\r\n")] = 0;

			if (!have)
				s_trace_mismatch = fmt::format("the reference run had no event test {}; this run: {}", s_stats.event_tests, line);
			else if (std::strcmp(reference, line) != 0)
				s_trace_mismatch = fmt::format("at event test {}: reference \"{}\", this run \"{}\"", s_stats.event_tests, reference, line);

			if (!s_trace_mismatch.empty())
				Console.Error("ps2n: this run parts from the reference run %s", s_trace_mismatch.c_str());
		}
	}

	// What is called once at an event test, for checks (SetEventTestHook).
	void (*s_event_hook)() = nullptr;
	u64 s_event_hook_at = 0;

	bool Vu1Marked();
	void NoteVu1Thread(bool marked);
	void PassWait();

	// Runs the core's event test. cpuRegs.pc is the next instruction.
	void RunEventTest()
	{
		// No block is being carried out here: those thrown away since the last
		// time can go for good.
		blocks::Collect();

		s_stats.event_tests++;
		RecordEventTest();
		if (s_event_hook && s_stats.event_tests == s_event_hook_at) [[unlikely]]
		{
			const auto hook = s_event_hook;
			s_event_hook = nullptr;
			hook();
		}
		const bool marked = Vu1Marked();
		_cpuEventTest_Shared();

		if (s_exit_requested)
		{
			s_exit_requested = false;
			fastjmp_jmp(&s_jmp, 1);
		}
		NoteVu1Thread(marked);
		PassWait();
	}

	// After an event test reached from compiled code: whether its frames have
	// to be left. Either another executable has started, or the host stack has
	// grown too deep, which guest code can cause without growing its own stack
	// (a function that is called, and jumps back into its caller instead of
	// returning). No frame holds guest state, so leaving them is always safe.
	bool MustUnwind()
	{
		if (s_unwind_requested)
		{
			s_unwind_requested = false;
			s_stats.forced_unwinds++;
			return true;
		}

		char here;
		if (s_stack_base - reinterpret_cast<uptr>(&here) > s_stack_budget) [[unlikely]]
		{
			s_stats.stack_unwinds++;
			return true;
		}
		return false;
	}

	// Counts a SYSCALL about to be carried out, by its number.
	__fi void CountSyscall()
	{
		const s32 number = cpuRegs.GPR.n.v1.SL[0];
		s_stats.syscalls[static_cast<u8>(number < 0 ? -number : number)]++;
	}

	// PCSX2's fourth clamp mode for the EE's FPU, "Full", is a recompiler of
	// its own (x86/iFPUd.cpp), which ps2n/ops_fpu_full.h reproduces as
	// ps2n/ops_fpu.h does the other modes' (docs/adr/0069). Compiled code has
	// the one or the other built in: CompiledCodeCanRun().
	__fi bool FullFpuClampMode()
	{
		return EmuConfig.Cpu.Recompiler.fpuFullMode;
	}

	// VU0's clamp mode, by PCSX2's numbers (0 None, 1 Normal, 2 Extra, 3 Extra
	// + Preserve Sign), or -1 where its three settings are none of the four
	// together (nothing in PCSX2 makes them agree: RecompilerOptions::
	// ApplySanityCheck is called nowhere). Code a game's own compile made for
	// one has it built in (ImageInfo::settings, kVu0ClampFixed; docs/adr/0097):
	// CompiledCodeCanRun().
	int Vu0ClampMode()
	{
		const auto& r = EmuConfig.Cpu.Recompiler;
		const int mode = r.vu0SignOverflow ? 3 : r.vu0ExtraOverflow ? 2 : r.vu0Overflow ? 1 : 0;
		return r.vu0Overflow == (mode >= 1) && r.vu0ExtraOverflow == (mode >= 2) ? mode : -1;
	}

	bool ExecuteFpuFull(const Insn& in);

	// Carries out `in` with PS2Native's own semantics. False when it has none
	// for this instruction. Inlined where the interpreter carries a block's
	// plain steps out (RunRecSteps), a call less for each instruction.
	__fi bool ExecuteOwn(const Insn& in)
	{
		using namespace ps2n::ee::ops;

		// The setting first: what the instruction is takes a call (r5900::info()).
		if (FullFpuClampMode() && in.is(ps2n::r5900::F_FPU)) [[unlikely]]
			return ExecuteFpuFull(in);

#define RD in.rd()
#define RS in.rs()
#define RT in.rt()
#define SA in.sa()
#define SIMM in.simm()
#define UIMM in.uimm()
#define FD in.fd()
#define FS in.fs()
#define FT in.ft()
#define PERF in.perfReg()
#define CREG in.rd()
#define S(op, fn, args) \
	case Op::op: \
		fn args; \
		return true;

		switch (in.op)
		{
#include "ps2n/r5900_sem_int.inc"
#include "ps2n/r5900_sem_cop1.inc"
#include "ps2n/r5900_sem_mmi.inc"
#include "ps2n/r5900_sem_cop2_ctl.inc"
#include "ps2n/r5900_sem_cop0.inc"
			default:
				return false;
		}

#undef S
#undef CREG
#undef PERF
#undef FT
#undef FS
#undef FD
#undef UIMM
#undef SIMM
#undef SA
#undef RT
#undef RS
#undef RD
	}

	// The FPU's instructions in the clamping mode Full. False for what is in
	// no list of them (the branches).
	[[gnu::noinline]] bool ExecuteFpuFull(const Insn& in)
	{
		namespace full = ps2n::ee::ops::full;

#define RS in.rs()
#define RT in.rt()
#define SIMM in.simm()
#define FD in.fd()
#define FS in.fs()
#define FT in.ft()
#define S(op, fn, args) \
	case Op::op: \
		full::fn args; \
		return true;

		switch (in.op)
		{
#include "ps2n/r5900_sem_cop1.inc"
			default:
				return false;
		}

#undef S
#undef FT
#undef FS
#undef FD
#undef SIMM
#undef RT
#undef RS
	}

	// A VU0 instruction (COP2 with rs from 020) by PS2Native's semantics, with
	// `flags` saying where its flags reach VU0's flag registers (vu0::kStatus,
	// vu0::kMac). Returns false for VCALLMS, VCALLMSR and what PS2Native's
	// decoder does not know, which are PCSX2's functions.
	bool ExecuteVu0(const Insn& in, u32 flags)
	{
		// Named in full: PCSX2's VU interpreter has functions of the same names
		// in the global namespace.
#define VUFLAGS flags
#define DEST in.dest()
#define FD in.fd()
#define FS in.fs()
#define FT in.ft()
#define BC in.bc()
#define FSF in.fsf()
#define FTF in.ftf()
#define IMM5 in.imm5()
#define S(op, fn, args) \
	case Op::op: \
		ps2n::ee::ops::fn args; \
		return true;

		switch (in.op)
		{
#include "ps2n/r5900_sem_cop2.inc"
			default:
				return false;
		}

#undef S
#undef IMM5
#undef FTF
#undef FSF
#undef BC
#undef FT
#undef FS
#undef FD
#undef DEST
#undef VUFLAGS
	}

	// ---- carrying out the recompiler's blocks ------------------------------------
	// recSafeExitExecution(): execution is to stop at an event test, and one is
	// to come at the end of the block being carried out. Inside an event test,
	// the IOP is stopped short instead.
	void SafeExitExecution()
	{
		s_exit_requested = true;
		if (!eeEventTestIsActive)
		{
			cpuRegs.nextEventCycle = 0;
		}
		else if (psxRegs.iopCycleEE > 0)
		{
			psxRegs.iopBreak += psxRegs.iopCycleEE;
			psxRegs.iopCycleEE = 0;
		}
	}

	// recRecompile(), the part before the block itself: the executable's
	// entry point is noticed when its block is formed, and a reset asked for
	// while executing is carried out here.
	Block* FormRecBlock(u32 pc)
	{
		if (blocks::Physical(pc) == VMManager::Internal::GetCurrentELFEntryPoint())
		{
			const bool booted = VMManager::Internal::HasBootedELF();
			VMManager::Internal::EntryPointCompilingOnCPUThread();
			if (!booted)
			{
				SelectImage();
				s_after_entry = true;
				s_bios_at_entry = CompareBiosFilesNow();
			}
		}

		if (s_blocks_need_reset)
		{
			s_blocks_need_reset = false;
			ResetBlocks();
		}

		Block* block = blocks::Form(pc);
		if (!block) [[unlikely]]
		{
			Console.Error("ps2n: execution reached %08X, which is neither RAM nor ROM", pc);
			pxFailRel("ps2n: execution left RAM and ROM");
		}

		// Perhaps an executable the program loaded itself.
		AdoptLoaded(pc);
		return block;
	}

	// recSkipTimeoutLoop(): one entry into the block of a timeout loop
	// (ps2n/waitloop.h). Eight cycles pass for each count left in `reg`, but
	// time goes no further than the next event; the count comes down by the
	// cycles that passed, divided by eight. Returns true when the count has
	// reached zero: the loop is over, and execution continues after it without
	// an event test. Otherwise an event test is due with cpuRegs.pc at the
	// loop's first instruction, after which the block is entered again.
	bool AdvanceTimeoutLoop(u32 reg)
	{
		// The recompiler tests this first, before it lets any time pass.
		if (ps2n::ee::eventDue())
			return false;

		const u64 before = cpuRegs.cycle;
		const u64 count = cpuRegs.GPR.r[reg].UL[0];
		u64 after = before + count * 8;
		if (cpuRegs.nextEventCycle < after)
			after = cpuRegs.nextEventCycle;
		cpuRegs.cycle = after;
		s_stats.timeout_loop_cycles += after - before;

		// The recompiler writes bits 0 to 31 of the register and leaves the rest.
		const u32 left = static_cast<u32>(count - ((after - before) >> 3));
		cpuRegs.GPR.r[reg].UL[0] = left;
		return left == 0;
	}

	// VU0 is running. Bring it up to the EE's time if the EE is far enough
	// ahead. An earlier interlocked transfer changes how far VU0 may run.
	__fi void SyncVu0(bool interlocked)
	{
		s64 cycles = static_cast<s64>(cpuRegs.cycle - VU0.cycle);
		// The recompiler reads 64 bits there (xSUB(rax, ptr64[&VU0.nextBlockCycles])),
		// and compares all 64 with 4. The field is 32 bits since PCSX2 v2.9.174,
		// and the four bytes after it are the low half of VU0.Mem, the address of
		// VU0's memory. PS2Native subtracts the field alone, zero-extended, which
		// is what the recompiler did while the field was 64 bits (v2.9.170).
		// Where one of these two game fixes is on, the two comparisons differ unless
		// that half is zero (docs/app-log.md, "The 64-bit read of nextBlockCycles").
		if (EmuConfig.Gamefixes.VUSyncHack || EmuConfig.Gamefixes.FullVU0SyncHack)
			cycles -= static_cast<u32>(VU0.nextBlockCycles);
		if (cycles >= 4)
			BaseVUmicroCPU::ExecuteBlockJIT(CpuVU0, interlocked);
	}

	// What the recompiler's code does about VU0 before a COP2 instruction it
	// has marked (COP2_Interlock, mVUSyncVU0, mVUFinishVU0 in
	// x86/microVU_Macro.inl). The cycles of the block so far have been added
	// already where it adds them. `transfer`: it moves a register between VU0
	// and the general registers, and its word can ask for an interlock;
	// `gives`: to VU0 (QMTC2, CTC2).
	__fi void Cop2Prologue(const Step& step, bool transfer, bool gives)
	{
		if (!(VU0.VI[REG_VPU_STAT].UL & 1))
			return; // VU0 is not running a micro program

		if (transfer && step.insn.interlock())
		{
			// An interlocked transfer, which only waits where it is marked for a
			// sync. CTC2 and QMTC2 let the micro program run as far as an M bit;
			// CFC2 and QMFC2 to its end.
			if (!(step.info & blocks::kCop2Sync))
				return;
			if (gives)
			{
				SyncVu0(true);
				_vu0WaitMicro();
			}
			else
			{
				_vu0FinishMicro();
			}
		}
		else if (step.info & blocks::kCop2Sync)
		{
			SyncVu0((step.info & blocks::kCop2Interlocked) != 0);
		}
		else
		{
			_vu0FinishMicro();
		}
	}

	void Cop2Prologue(const Step& step)
	{
		const bool transfer = step.insn.opcode() == 022 && step.insn.rs() < 020;
		Cop2Prologue(step, transfer, transfer && (step.insn.rs() == 005 || step.insn.rs() == 006));
	}

	// A COP2 instruction, LQC2 or SQC2 itself, with nothing more done about
	// VU0 (Cop2Prologue has done that). A VU0 instruction's flags reach VU0's
	// flag registers where the block says (blocks::kCop2Status, kCop2Mac).
	void Cop2Operation(const Step& step)
	{
		using namespace ps2n::ee::ops;
		const Insn& in = step.insn;
		const u32 code = in.raw;
		const u32 opcode = code >> 26, rs = in.rs();

		if (opcode == 066)
		{
			LQC2(in.rt(), rs, in.simm());
		}
		else if (opcode == 076)
		{
			SQC2(in.rt(), rs, in.simm());
		}
		else if (rs == 001)
		{
			QMFC2(in.rt(), in.rd());
		}
		else if (rs == 002)
		{
			CFC2(in.rt(), in.rd());
		}
		else if (rs == 005)
		{
			QMTC2(in.rt(), in.rd());
		}
		else if (rs == 006)
		{
			CTC2(in.rt(), in.rd());
		}
		else
		{
			// A VU0 instruction: PS2Native's semantics (ps2n/ops_vu0.h).
			if (rs >= 020)
			{
				const u32 flags = ((step.info & blocks::kCop2Status) ? ps2n::ee::vu0::kStatus : 0u) |
								  ((step.info & blocks::kCop2Mac) ? ps2n::ee::vu0::kMac : 0u);
				if (ExecuteVu0(in, flags)) [[likely]]
					return;
			}

			// VCALLMS and VCALLMSR: PCSX2's function, which the recompiler
			// calls too (the one past the function that would run VU0's micro
			// program to its end first).
			cpuRegs.code = code;
			cpuRegs.pc = in.addr + 4;
			s_stats.delegated++;
			s_stats.delegated_by_op[static_cast<size_t>(in.op)]++;
			if (rs < 020)
			{
				R5900::GetInstruction(code).interpret();
				return;
			}
			Int_COP2SPECIAL1PrintTable[code & 63]();
		}
	}

	// A load or store the recompiler compiled as a direct access to host
	// memory has hit memory that is not plain: its code would fault, be
	// patched, and its block be thrown away (vtlb_BackpatchLoadStore in
	// pcsx2/vtlb.cpp). Once for each such piece of code.
	void FastmemFault(Step& step)
	{
		// The address vtlb's code generator knows the instruction by: the one
		// after it, or its own in a delay slot.
		step.info &= ~blocks::kFastmem;
		blocks::MemoryFault((step.info & blocks::kDelaySlot) ? step.insn.addr : step.insn.addr + 4);
	}

	// A plain step that is a load or store the recompiler compiled as a direct
	// access to host memory (kFastmem): the first time it hits memory that is
	// not plain, its block is thrown away as the recompiler's code is patched
	// (RunRecStep does the same for the others).
	__fi void PlainFastmem(Step& step)
	{
		if ((step.info & blocks::kFastmem) && EmuConfig.Cpu.Recompiler.EnableFastmem)
		{
			const Insn& in = step.insn;
			if (ps2n::ee::notPlainMemory(cpuRegs.GPR.r[in.rs()].UL[0] + static_cast<u32>(in.simm())))
				FastmemFault(step);
		}
	}

	// An instruction PS2Native has no semantics of its own for, carried out by
	// PCSX2's interpreter function for it.
	[[gnu::noinline]] void Delegate(const Insn& in)
	{
		s_stats.delegated++;
		s_stats.delegated_by_op[static_cast<size_t>(in.op)]++;
		if (in.op == Op::SYSCALL)
			CountSyscall();
		cpuRegs.code = in.raw;
		cpuRegs.pc = in.addr + 4;
		cpuRegs.branch = 0;
		R5900::GetInstruction(in.raw).interpret();
	}

	// Carries out a step that is not a branch. `eighths`: the cost of the
	// block so far.
	void RunRecStep(Step& step, u32& eighths)
	{
		const Insn& in = step.insn;
		const u32 info = step.info;

		eighths += step.eighths;
		s_interpreted_eighths += step.eighths;
		if (s_interpreting_image)
			s_interpreted_eighths_in_image += step.eighths;

		// Most instructions: nothing but the instruction itself (blocks::kPlain).
		if (info & blocks::kPlain) [[likely]]
		{
			PlainFastmem(step);
			if (ExecuteOwn(in)) [[likely]]
				return;
			Delegate(in);
			return;
		}

		if (info & blocks::kCostOnly)
			return;

		if (info & blocks::kDisableInterrupts)
		{
			// recDI: where the recompiler put the instruction's effect.
			ps2n::ee::ops::DI();
			return;
		}

		if (info & blocks::kSkippedSyscall)
		{
			// recSYSCALL: what the BIOS's routine is taken to cost.
			eighths += ps2n::r5900::kSkippedSyscallEighths;
			s_stats.syscalls_skipped++;
			return;
		}

		// scaleblockcycles_clear()
		if (info & blocks::kFlush)
		{
			cpuRegs.cycle += ps2n::ee::blockCycles(eighths);
			eighths = ps2n::ee::blockRemainder(eighths);
		}

		if (info & (blocks::kCop2Sync | blocks::kCop2Finish | blocks::kFastmem | blocks::kForcesEventTest | blocks::kEndsBlock)) [[unlikely]]
		{
			if (info & (blocks::kCop2Sync | blocks::kCop2Finish))
				Cop2Prologue(step);
			if ((info & blocks::kFastmem) && EmuConfig.Cpu.Recompiler.EnableFastmem &&
				ps2n::ee::notPlainMemory(cpuRegs.GPR.r[in.rs()].UL[0] + static_cast<u32>(in.simm())))
			{
				FastmemFault(step);
			}
			// recBranchCall
			if (info & blocks::kForcesEventTest)
				cpuRegs.nextEventCycle = cpuRegs.cycle;
			// Where execution continues, unless the instruction says otherwise.
			if (info & blocks::kEndsBlock)
				cpuRegs.pc = in.addr + 4;
		}

		const u32 opcode = in.raw >> 26;
		if (opcode == 022 || opcode == 066 || opcode == 076)
		{
			Cop2Operation(step);
			return;
		}

		if (ExecuteOwn(in))
			return;
		Delegate(in);
	}

	// iBranchTest(): the end of a block. The idle loop's way of ending is in
	// RunRecBranch().
	__fi void EndRecBlock(u32 eighths, bool test)
	{
		cpuRegs.cycle += ps2n::ee::blockCycles(eighths);
		if (test && ps2n::ee::eventDue())
			RunEventTest();
	}

	// Whether the branch or jump `in` is taken, and where to: `fixed` when that is
	// in the instruction. Writes its link.
	__fi bool TakesBranch(const Insn& in, u32& target, bool& fixed)
	{
		const u32 next = in.addr + 8;

		// The link is written first, and for the conditional ones before the
		// register is compared.
		switch (in.op)
		{
			case Op::JAL:
			case Op::BLTZAL: case Op::BLTZALL: case Op::BGEZAL: case Op::BGEZALL:
				cpuRegs.GPR.r[31].UD[0] = next;
				break;
			default:
				break;
		}

		const s64 s = cpuRegs.GPR.r[in.rs()].SD[0];
		const s64 t = cpuRegs.GPR.r[in.rt()].SD[0];

		target = in.is(ps2n::r5900::F_BRANCH) ? in.branchTarget() : 0;
		bool taken = false;
		fixed = true;

		switch (in.op)
		{
			case Op::J:
			case Op::JAL:
				target = in.jumpTarget();
				taken = true;
				break;
			case Op::JR:
				target = cpuRegs.GPR.r[in.rs()].UL[0];
				taken = true;
				fixed = false;
				break;
			case Op::JALR:
				target = cpuRegs.GPR.r[in.rs()].UL[0];
				if (in.rd())
					cpuRegs.GPR.r[in.rd()].UD[0] = next;
				taken = true;
				fixed = false;
				break;

			case Op::BEQ: case Op::BEQL: taken = (s == t); break;
			case Op::BNE: case Op::BNEL: taken = (s != t); break;
			case Op::BLEZ: case Op::BLEZL: taken = (s <= 0); break;
			case Op::BGTZ: case Op::BGTZL: taken = (s > 0); break;
			case Op::BLTZ: case Op::BLTZL: case Op::BLTZAL: case Op::BLTZALL: taken = (s < 0); break;
			case Op::BGEZ: case Op::BGEZL: case Op::BGEZAL: case Op::BGEZALL: taken = (s >= 0); break;

			case Op::BC0F: case Op::BC0FL: taken = !ps2n::ee::cop0Condition(); break;
			case Op::BC0T: case Op::BC0TL: taken = ps2n::ee::cop0Condition(); break;
			case Op::BC1F: case Op::BC1FL: taken = !ps2n::ee::fpuCondition(); break;
			case Op::BC1T: case Op::BC1TL: taken = ps2n::ee::fpuCondition(); break;
			case Op::BC2F: case Op::BC2FL: taken = !ps2n::ee::cop2Condition(); break;
			case Op::BC2T: case Op::BC2TL: taken = ps2n::ee::cop2Condition(); break;

			default:
				pxFailRel("ps2n: TakesBranch() was given an instruction that is not a branch");
				return false;
		}
		return taken;
	}

	// Carries out the branch or jump that ends a block, with its delay slot
	// (`delay`, or null when the recompiler dropped it), and ends the block.
	__fi void RunRecBranch(const Block& block, Step& step, Step* delay, u32 eighths)
	{
		const Insn& in = step.insn;
		const u32 next = in.addr + 8;
		eighths += step.eighths;
		s_interpreted_eighths += step.eighths;
		if (s_interpreting_image)
			s_interpreted_eighths_in_image += step.eighths;

		u32 target;
		bool fixed; // the target is in the instruction
		const bool taken = TakesBranch(in, target, fixed);

		// A likely branch that is not taken has no delay slot.
		if (delay && (taken || !in.isLikely()))
			RunRecStep(*delay, eighths);

		// Whatever the delay slot did to the PC, the branch decides it.
		cpuRegs.pc = taken ? target : next;

		if (taken && fixed && (block.flags & blocks::kIdleLoop) && target == block.start && EmuConfig.Speedhacks.WaitLoop)
		{
			// An idle loop: time moves on to the next event, which is then
			// handled whatever the time.
			cpuRegs.cycle += ps2n::ee::blockCycles(eighths);
			if (!ps2n::ee::eventDue())
				cpuRegs.cycle = cpuRegs.nextEventCycle;
			RunEventTest();
		}
		else
		{
			EndRecBlock(eighths, true);
		}
	}

	// ---- a wait looked ahead over (docs/adr/0106) -----------------------------------

	// A program with nothing to do until the next interrupt goes round and round,
	// looking at a word the interrupt's handler writes: itself or in a function it
	// calls, with whatever else it does on the way. Between two event tests nothing
	// runs but the EE. So where one time round, from an event test on, comes back
	// to where it began with every register as it was, has stored only what memory
	// held, and has read only memory, the next finds all it depends on as this one
	// did: it goes the same way, in the same time, and leaves the same behind. So
	// does each one after it, until an event is due where one of its blocks ends.
	//
	// That is looked for at the event test itself, before the program goes on: one
	// time round is carried out ahead, through the blocks PCSX2's recompiler would
	// have formed, by the interpreter's own functions for its instructions, and
	// nothing of it is kept. Its stores are compared with memory in the place of
	// being made, and the registers are put back. Where it is such a time round, all
	// those that end short of the next event pass at once: only the cycle count
	// moves, by as many times what the blocks of one count. What runs then, compiled
	// code or the interpreter, is the time round in which the event comes due. It is
	// tested for at the block and the cycle it would have been, on the same registers
	// and memory.
	//
	// A time round that does anything else than compute in general registers, load,
	// store and branch ends the look, and so does what would change the record of the
	// blocks: one not formed yet, one whose words are compared with memory at each
	// execution, a store to a page protected for the code in it.
	//
	// To carry a time round out so takes several times what compiled code takes for
	// it, and the next event is seldom more than 3,000 cycles away: a wait of a
	// hundred instructions a time round would be looked at for longer than it takes
	// to run. So a wait is looked at once, and then known again (KnownWait).

	// The most instructions a time round is followed for.
	constexpr u32 kMostAhead = 512;
	// The least time to the next event that is worth the asking, in EE cycles.
	constexpr u64 kLeastAhead = 256;
	constexpr u32 kNotAheadBlock = blocks::kTimeoutLoop | blocks::kManual | blocks::kCounted | blocks::kHookMain | blocks::kHookExec |
								   blocks::kMpegSkip;
	constexpr u16 kNotAheadStep = blocks::kDisableInterrupts | blocks::kFlush | blocks::kSkippedSyscall | blocks::kForcesEventTest |
								  blocks::kCop2Sync | blocks::kCop2Finish | blocks::kCop2Interlocked | blocks::kCop2Status |
								  blocks::kCop2Mac;

	// What a time round may hold beside branches: instructions that work on
	// general registers, HI and LO alone, and loads and stores of them, by how
	// many bytes they access.
	enum class AheadKind : u8
	{
		kNot,
		kNothing,
		kRegisters,
		kHiLo, // and of HI or LO
		kLoad,
		kStore,
	};
	struct AheadOp
	{
		AheadKind kind;
		u8 bytes;
	};
	AheadOp AheadOpOf(Op op)
	{
		switch (op)
		{
			case Op::LB: case Op::LBU: return {AheadKind::kLoad, 1};
			case Op::LH: case Op::LHU: return {AheadKind::kLoad, 2};
			case Op::LW: case Op::LWU: return {AheadKind::kLoad, 4};
			case Op::LD: return {AheadKind::kLoad, 8};
			case Op::LQ: return {AheadKind::kLoad, 16};
			case Op::SB: return {AheadKind::kStore, 1};
			case Op::SH: return {AheadKind::kStore, 2};
			case Op::SW: return {AheadKind::kStore, 4};
			case Op::SD: return {AheadKind::kStore, 8};
			case Op::SQ: return {AheadKind::kStore, 16};
			case Op::SYNC: return {AheadKind::kNothing, 0};
			case Op::ADD: case Op::ADDU: case Op::SUB: case Op::SUBU:
			case Op::DADD: case Op::DADDU: case Op::DSUB: case Op::DSUBU:
			case Op::ADDI: case Op::ADDIU: case Op::DADDI: case Op::DADDIU:
			case Op::SLTI: case Op::SLTIU: case Op::ANDI: case Op::ORI: case Op::XORI: case Op::LUI:
			case Op::AND: case Op::OR: case Op::XOR: case Op::NOR: case Op::SLT: case Op::SLTU:
			case Op::MOVZ: case Op::MOVN:
			case Op::SLL: case Op::SRL: case Op::SRA: case Op::SLLV: case Op::SRLV: case Op::SRAV:
			case Op::DSLL: case Op::DSRL: case Op::DSRA: case Op::DSLL32: case Op::DSRL32: case Op::DSRA32:
			case Op::DSLLV: case Op::DSRLV: case Op::DSRAV:
				return {AheadKind::kRegisters, 0};
			case Op::MULT: case Op::MULTU: case Op::DIV: case Op::DIVU:
			case Op::MULT1: case Op::MULTU1: case Op::DIV1: case Op::DIVU1:
			case Op::MFHI: case Op::MFLO: case Op::MTHI: case Op::MTLO:
			case Op::MFHI1: case Op::MFLO1: case Op::MTHI1: case Op::MTLO1:
				return {AheadKind::kHiLo, 0};
			default: return {AheadKind::kNot, 0};
		}
	}

	// What the time round looked at goes by, beside its blocks: the general registers
	// its instructions name, a bit for each, and in $zero's place HI and LO; which of
	// the coprocessors' conditions it branches on; where it loads from and stores to.
	struct RoundNotes
	{
		static constexpr u32 kMost = 128;
		static constexpr u8 kCop0Condition = 1;
		static constexpr u8 kFpuCondition = 2;

		u32 registers;
		u32 accesses; // where there are more than kMost, not all of them are here
		u8 conditions;
		struct Access
		{
			u32 address;
			u32 bytes;
		};
		std::array<Access, kMost> access;

		void Clear()
		{
			registers = accesses = conditions = 0;
		}
		void Went(u32 address, u32 bytes)
		{
			if (accesses < kMost)
				access[accesses] = {address, bytes};
			accesses++;
		}
		// The registers and conditions an instruction reads or writes.
		void Named(const Insn& in)
		{
			const u32 s = 1u << in.rs(), t = 1u << in.rt(), d = 1u << in.rd();
			u32 names = 0;
			switch (in.raw >> 26)
			{
				case 0x00: case 0x1C: names = s | t | d; break; // SPECIAL, MMI
				case 0x01: names = s | (in.raw >> 20 & 1) << 31; break; // REGIMM: BLTZ and its like, some with a link
				case 0x02: break; // J
				case 0x03: names = 1u << 31; break; // JAL
				case 0x10: conditions |= kCop0Condition; break;
				case 0x11: conditions |= kFpuCondition; break;
				default: names = s | t; break;
			}
			registers |= names & ~1u;
		}
	};
	RoundNotes s_round;

	// What ended a look, for the report where: the address of the load or store, or
	// the instruction; and how many instructions it took.
	struct AheadStop
	{
		ps2n::ee::AheadEnd end = ps2n::ee::kAheadLong;
		u32 what = 0;
		u32 steps = 0;
	};

	// One instruction of a time round looked at, no branch. False, and `stop` says
	// why, where it is none a wait may hold.
	bool StepAhead(const Step& step, AheadStop& stop)
	{
		const Insn& in = step.insn;
		const auto stopped = [&stop](ps2n::ee::AheadEnd end, u32 what) {
			stop = {end, what};
			return false;
		};
		if (step.info & kNotAheadStep)
			return stopped(ps2n::ee::kAheadOther, in.raw);
		if ((step.info & blocks::kCostOnly) || in.isNop())
			return true;
		const AheadOp what = AheadOpOf(in.op);
		if (what.kind == AheadKind::kNothing)
			return true;
		if (what.kind == AheadKind::kNot || (step.info & blocks::kEndsBlock))
			return stopped(ps2n::ee::kAheadOther, in.raw);
		s_round.Named(in);
		if (what.kind == AheadKind::kRegisters || what.kind == AheadKind::kHiLo)
		{
			s_round.registers |= what.kind == AheadKind::kHiLo;
			return ExecuteOwn(in) || stopped(ps2n::ee::kAheadOther, in.raw);
		}

		u32 address = cpuRegs.GPR.r[in.rs()].UL[0] + static_cast<u32>(in.simm());
		if (what.bytes == 16)
			address &= ~15u;
		if (address & (what.bytes - 1))
			return stopped(ps2n::ee::kAheadMemory, address);
		const auto entry = vtlb_private::vtlbdata.vmap[address >> vtlb_private::VTLB_PAGE_BITS];
		if (what.kind == AheadKind::kLoad)
		{
			// (Where the recompiler's code had yet to find that this is no plain
			// memory, its block would go: a change. And of 16 bytes PCSX2's
			// function for some registers returns what its stack held.)
			if (entry.isHandler(address) &&
				((step.info & blocks::kFastmem) || what.bytes == 16 || !ps2n::ee::readChangesNothing(address)))
				return stopped(ps2n::ee::kAheadMemory, address);
			s_round.Went(address, what.bytes);
			return ExecuteOwn(in) || stopped(ps2n::ee::kAheadOther, in.raw);
		}
		if (entry.isHandler(address))
			return stopped(ps2n::ee::kAheadMemory, address);
		const u8* const host = reinterpret_cast<const u8*>(entry.assumePtr(address));
		if (std::memcmp(host, &cpuRegs.GPR.r[in.rt()], what.bytes) != 0)
			return stopped(ps2n::ee::kAheadStore, address);
		const uptr ram = reinterpret_cast<uptr>(host) - reinterpret_cast<uptr>(eeMem->Main);
		if (ram < Ps2MemSize::ExposedRam && mmap_GetRamPageInfo(static_cast<u32>(ram)) == ProtMode_Write)
			return stopped(ps2n::ee::kAheadStore, address);
		s_round.Went(address, what.bytes);
		return true;
	}

	// The block that begins at `pc`, or null and `stop` says why, where the record
	// has none there that a time round looked at may go through.
	Block* BlockAhead(u32 pc, AheadStop& stop)
	{
		Block* const block = blocks::Find(pc);
		if (!block || block->start != pc || (block->flags & kNotAheadBlock))
			stop = {ps2n::ee::kAheadBlock, pc};
		else if (block->no_wait)
			stop = {ps2n::ee::kAheadOther, 0};
		else
			return block;
		return nullptr;
	}

	// Carries out one time round from cpuRegs.pc, `left` cycles before the next
	// event, and keeps nothing of it. `stop` is kAheadWait where it is one that
	// changes nothing, and `round` is then its time.
	//
	// The place it began at may come by with other registers first, in a loop
	// inside the loop: what counts is when all is as it was.
	void LookAhead(u64 left, u64& round, AheadStop& stop)
	{
		const u32 start = cpuRegs.pc;
		Block* block = BlockAhead(start, stop);
		if (!block)
			return;
		const auto gpr = cpuRegs.GPR;
		const auto hi = cpuRegs.HI;
		const auto lo = cpuRegs.LO;

		u64 time = 0;
		u32 pc = start;
		u32 steps = 0;
		bool goes_on = true;
		s_round.Clear();
		while (true)
		{
			bool always = true; // the instruction it is at is carried out at each time through the block
			u32 eighths = 0;
			pc = block->start + block->size * 4;
			const size_t count = block->steps.size();
			for (size_t i = 0; goes_on && i < count; i++)
			{
				const Step& step = block->steps[i];
				const Insn& in = step.insn;
				steps++;
				eighths += step.eighths;
				if (!(step.info & blocks::kBranch))
				{
					goes_on = StepAhead(step, stop);
					continue;
				}

				u32 target;
				bool fixed;
				if (in.op == Op::BC2F || in.op == Op::BC2FL || in.op == Op::BC2T || in.op == Op::BC2TL)
				{
					stop = {ps2n::ee::kAheadOther, in.raw};
					goes_on = false;
					break;
				}
				s_round.Named(in);
				const bool taken = TakesBranch(in, target, fixed);
				if (i + 1 < count && (block->steps[i + 1].info & blocks::kDelaySlot) && (taken || !in.isLikely()))
				{
					steps++;
					eighths += block->steps[i + 1].eighths;
					goes_on = StepAhead(block->steps[i + 1], stop);
					always = !in.isLikely();
				}
				pc = taken ? target : in.addr + 8;
				// (One of PCSX2's idle loops: its time passes by PCSX2's rule.)
				if (goes_on && taken && fixed && (block->flags & blocks::kIdleLoop) && target == block->start)
				{
					stop = {ps2n::ee::kAheadIdle, pc};
					goes_on = false;
				}
				break;
			}
			if (!goes_on)
			{
				// (A loop left by a likely branch goes round without its delay slot.)
				if (stop.end == ps2n::ee::kAheadOther && always)
					block->no_wait = true;
				break;
			}

			time += ps2n::ee::blockCycles(eighths);
			if (time >= left)
			{
				stop = {ps2n::ee::kAheadEvent, pc};
				break;
			}
			if (pc == start)
			{
				if (std::memcmp(&gpr, &cpuRegs.GPR, sizeof(gpr)) == 0 && std::memcmp(&hi, &cpuRegs.HI, sizeof(hi)) == 0 &&
					std::memcmp(&lo, &cpuRegs.LO, sizeof(lo)) == 0)
				{
					stop = {ps2n::ee::kAheadWait, pc};
					break;
				}
				stop = {ps2n::ee::kAheadChanged, pc};
			}
			if (steps >= kMostAhead || !(block = BlockAhead(pc, stop)))
				break;
		}
		if (stop.end != ps2n::ee::kAheadWait)
		{
			cpuRegs.GPR = gpr;
			cpuRegs.HI = hi;
			cpuRegs.LO = lo;
		}
		round = time;
		stop.steps = steps;
		s_stats.ahead_steps += steps;
	}

	// A wait a look found, kept with the place it was found at and known there again
	// without another. A time round that begins with the registers it names as they
	// were, goes through the same blocks, and finds what was there where it loads from
	// and stores to, does at every step what it did: it is that wait, and takes as
	// long. To compare those few takes a fraction of carrying the time round out, and
	// the same wait is met hundreds of times a frame, frame after frame.
	//
	// The blocks are the same ones for as long as none has been formed or thrown away
	// (blocks::epoch): PCSX2 write-protects the page of each, or it is one that ends a
	// look. And a page a store goes to comes to be protected for the code in it only
	// where a block is formed there, or the blocks there are thrown away for it.
	struct KnownWait
	{
		static constexpr u32 kMostWords = 48;
		static constexpr u32 kMostDevices = 6;

		// Eight bytes of plain memory, where they were in the computer's (the console
		// can map others there), and which of them the time round goes by.
		struct Word
		{
			u64 value;
			u64 bytes;
			const u8* host;
			u32 address;
		};
		// A register of the machine, as wide as the time round reads it.
		struct Device
		{
			u64 value;
			u32 address;
			u32 bytes;
		};

		u64 epoch;
		u64 round; // its time
		u32 registers; // RoundNotes::registers
		u32 words;
		u32 devices;
		u8 conditions; // RoundNotes::conditions,
		u8 conditions_were; // and which of them held
		GPR_reg hi, lo;
		std::array<GPR_reg, 31> gpr; // as many as `registers` names, in their order
		std::array<Word, kMostWords> word;
		std::array<Device, kMostDevices> device;
	};

	__fi bool SameReg(const GPR_reg& a, const GPR_reg& b)
	{
		return ((a.UD[0] ^ b.UD[0]) | (a.UD[1] ^ b.UD[1])) == 0;
	}

	u8 ConditionsNow()
	{
		return static_cast<u8>((ps2n::ee::cop0Condition() ? RoundNotes::kCop0Condition : 0) |
							   (ps2n::ee::fpuCondition() ? RoundNotes::kFpuCondition : 0));
	}

	u64 ReadDevice(u32 address, u32 bytes)
	{
		switch (bytes)
		{
			case 1: return memRead8(address);
			case 2: return memRead16(address);
			case 4: return memRead32(address);
			default: return memRead64(address);
		}
	}

	// Keeps the wait just looked at, `round` its time: the registers are as it began
	// and ended, and memory as it was all the while. False where it goes by more than
	// is kept.
	bool Remember(KnownWait& wait, u64 round)
	{
		if (s_round.accesses > RoundNotes::kMost)
			return false;
		wait.words = wait.devices = 0;
		const auto word = [&wait](u32 address, u64 bytes) {
			const u8* const host = reinterpret_cast<const u8*>(
				vtlb_private::vtlbdata.vmap[address >> vtlb_private::VTLB_PAGE_BITS].assumePtr(address));
			u64 value;
			std::memcpy(&value, host, sizeof(value));
			u32 i = 0;
			while (i < wait.words && wait.word[i].address != address)
				i++;
			if (i == KnownWait::kMostWords)
				return false;
			if (i == wait.words)
				wait.word[wait.words++] = {0, 0, host, address};
			KnownWait::Word& w = wait.word[i];
			w.bytes |= bytes;
			w.value = value & w.bytes;
			return true;
		};
		for (u32 i = 0; i < s_round.accesses; i++)
		{
			const auto [address, bytes] = s_round.access[i];
			if (vtlb_private::vtlbdata.vmap[address >> vtlb_private::VTLB_PAGE_BITS].isHandler(address))
			{
				if (wait.devices == KnownWait::kMostDevices)
					return false;
				wait.device[wait.devices++] = {ReadDevice(address, bytes), address, bytes};
			}
			else if (bytes == 16)
			{
				if (!word(address, ~u64{0}) || !word(address + 8, ~u64{0}))
					return false;
			}
			else
			{
				const u64 of_them = bytes == 8 ? ~u64{0} : ((u64{1} << bytes * 8) - 1) << (address & 7) * 8;
				if (!word(address & ~7u, of_them))
					return false;
			}
		}
		wait.registers = s_round.registers;
		wait.hi = cpuRegs.HI;
		wait.lo = cpuRegs.LO;
		GPR_reg* to = wait.gpr.data();
		for (u32 left = wait.registers & ~1u; left; left &= left - 1)
			*to++ = cpuRegs.GPR.r[std::countr_zero(left)];
		wait.conditions = s_round.conditions;
		wait.conditions_were = ConditionsNow() & wait.conditions;
		wait.epoch = blocks::epoch;
		wait.round = round;
		return true;
	}

	enum class Known : u8
	{
		kNot,
		kButForBlocks, // all is as it was, but some block was formed or thrown away
		kAgain,
	};

	// Whether the program is at that wait again, with cpuRegs.pc where it begins.
	Known KnownAgain(const KnownWait& wait)
	{
		const GPR_reg* was = wait.gpr.data();
		for (u32 left = wait.registers & ~1u; left; left &= left - 1)
		{
			if (!SameReg(cpuRegs.GPR.r[std::countr_zero(left)], *was++))
				return Known::kNot;
		}
		if ((wait.registers & 1) && !(SameReg(cpuRegs.HI, wait.hi) && SameReg(cpuRegs.LO, wait.lo)))
			return Known::kNot;
		for (u32 i = 0; i < wait.words; i++)
		{
			const KnownWait::Word& w = wait.word[i];
			const auto entry = vtlb_private::vtlbdata.vmap[w.address >> vtlb_private::VTLB_PAGE_BITS];
			if (entry.isHandler(w.address) || reinterpret_cast<const u8*>(entry.assumePtr(w.address)) != w.host)
				return Known::kNot;
			u64 value;
			std::memcpy(&value, w.host, sizeof(value));
			if ((value & w.bytes) != w.value)
				return Known::kNot;
		}
		for (u32 i = 0; i < wait.devices; i++)
		{
			const KnownWait::Device& d = wait.device[i];
			if (!vtlb_private::vtlbdata.vmap[d.address >> vtlb_private::VTLB_PAGE_BITS].isHandler(d.address) ||
				!ps2n::ee::readChangesNothing(d.address) || ReadDevice(d.address, d.bytes) != d.value)
				return Known::kNot;
		}
		if (wait.conditions && (ConditionsNow() & wait.conditions) != wait.conditions_were)
			return Known::kNot;
		return wait.epoch == blocks::epoch ? Known::kAgain : Known::kButForBlocks;
	}

	// Where event tests left the program: at which event test last; whether a wait
	// is known there; how many of the next times there is no look for another; and how
	// often in a row it was none. What is looked at is a place the program keeps
	// coming back to, and with the registers it had the time before: a program that
	// waits does, one at work seldom, and to see that takes a hundredth of a look.
	// Work is looked at less and less, and a look is paid for by as many times
	// without one as it took kLookPays instructions.
	struct AheadPlace
	{
		u32 pc = 1;
		u32 last = 0;
		u32 print = 0; // RegistersPrint() the time before, where `printed`
		u16 skip = 0;
		u8 in_vain = 0;
		bool printed : 1 = false;
		bool known : 1 = false;
	};
	static_assert(sizeof(AheadPlace) == 16);
	std::array<AheadPlace, 1024> s_ahead_places;
	std::array<KnownWait, s_ahead_places.size()> s_known_waits; // of the place with the same number
	constexpr u32 kWaitReach = 64;
	constexpr u8 kMostUnlike = 5; // 2^5 - 1 times without: it came with other registers
	constexpr u8 kMostInVain = 10; // 2^10 - 1: a look found no wait
	constexpr u32 kLookPays = 16;
	constexpr u16 kMostPaid = kMostAhead / kLookPays;

	// A number that tells the general registers of one time from those of another, but
	// for the two that the kernel's handlers leave as they like.
	u32 RegistersPrint()
	{
		u64 sum = 0;
		for (u32 i = 1; i < 32; i++)
		{
			if (i != 26 && i != 27)
				sum += cpuRegs.GPR.r[i].UD[0] * (0x9E3779B97F4A7C15ull * (2 * i + 1));
		}
		return static_cast<u32>(sum >> 32);
	}

	// Counts one more time in a row at `place` that was no wait, at most `most`.
	void NoWaitAt(AheadPlace& place, u8 most)
	{
		place.in_vain = std::max<u8>(place.in_vain, std::min<u8>(place.in_vain + 1, most));
		place.skip = static_cast<u16>((1u << place.in_vain) - 1);
	}

	// Most games do no such waiting, and have thousands of event tests a frame. To
	// look one's place up costs a few nanoseconds, and a wait let pass saves half a
	// microsecond: so each pays for the places of the next kAheadPays to be looked
	// up, and the look ahead costs less than it saves in any game. A program that
	// waits in every frame has them looked up all the time (up to kAheadMost are
	// paid for beforehand, some frames' worth). When nothing is left, no place is
	// looked up for a while, and then for a window of kAheadWindow event tests
	// they are, in which a program that has begun to wait is found. That while is
	// kAheadRest event tests after a wait let pass, and twice as long after each
	// window without one, up to kAheadRestMost, some frames' worth. (For a check
	// it never rests: SetLookAhead.)
	constexpr u64 kAheadPays = 32;
	constexpr u64 kAheadMost = 65536;
	constexpr u64 kAheadRest = 1024;
	constexpr u64 kAheadRestMost = 65536;
	constexpr u64 kAheadWindow = 64;
	u64 s_ahead_from = 0; // the event test from which places are looked up; the last there can be, for never (SetLookAhead)
	u64 s_ahead_until = kAheadWindow; // and the one up to which, if nothing passes
	u64 s_ahead_rest = kAheadRest; // how long the next rest is
	u64 s_ahead_rest_first = kAheadRest; // and the first one after a wait let pass
	// VU1 on PCSX2's own thread (docs/adr/0051) tells the program things in the
	// computer's time, not in the EE's: a SIGNAL, FINISH or LABEL in a packet for
	// the GS, and the T bit of a micro program, reach it at the first event test
	// after that thread has got there, or as VIF1 starts the next micro program
	// (Get_MTVUChanges() in pcsx2/MTVU.cpp). A program waits for one in a loop like
	// any other. Let pass at once, that wait would take the console to the next
	// frame, or some frames on where nothing holds the game to a pace, and the
	// computer next to nothing: the game would draw fewer pictures. So in a program
	// that thread has lately told anything, waits are left alone for as long as it
	// has work, and what it tells comes when it would have. With no work left it
	// has nothing more to tell. Other programs, most of them, it tells nothing.
	//
	// That it did is noted by PS2Native's VU1 after each of its packets
	// (ps2n::vu::TakeTold): the core's own mark of it may come while the event test
	// is asleep at the end of a frame, and is taken by the time that ends. And the
	// mark is looked for before each event test: a packet that goes on for long
	// after its SIGNAL has it taken before it ends. Lately is in the last five
	// seconds of the console's time.
	constexpr u64 kToldLately = 5ull * PS2CLK;
	// Where it had work it is not asked again for so many event tests: that costs it
	// and this thread a cache line they share.
	constexpr u64 kLeftAlone = 4;
	u64 s_vu1_told = 0; // the EE cycle at which it last had; 0 for none
	u64 s_vu1_asked_from = 0; // the event test from which it is asked again

	bool Vu1Marked()
	{
		// (The end of every micro program has a mark of its own there.)
		return (vu1Thread.mtvuInterrupts.load(std::memory_order_relaxed) & ~static_cast<u32>(VU_Thread::InterruptFlagVUEBit)) != 0;
	}

	void NoteVu1Thread(bool marked)
	{
		if (ps2n::vu::TakeTold() | marked) [[unlikely]]
		{
			s_vu1_told = cpuRegs.cycle;
			s_stats.vu1_told++;
		}
	}

	// Why a wait is run as it is, and none of it let pass at once.
	enum class Held : u8
	{
		kNot,
		kForVu1, // PCSX2's VU thread, above
		// A network adapter or a hard disk, for a player who has switched one on:
		// at work in the computer's time too, and telling nobody here when.
		kForDevices,
	};

	Held HeldBack(ps2n::ee::WaitKind kind, u64 cycle)
	{
		if (s_vu1_told && cycle - s_vu1_told < kToldLately && THREAD_VU1) [[unlikely]]
		{
			const bool ask = s_stats.event_tests >= s_vu1_asked_from;
			if (!ask || !vu1Thread.IsDone())
			{
				if (ask)
					s_vu1_asked_from = s_stats.event_tests + kLeftAlone;
				s_stats.waits_left_vu1[kind]++;
				return Held::kForVu1;
			}
		}
		if (EmuConfig.DEV9.EthEnable || EmuConfig.DEV9.HddEnable) [[unlikely]]
		{
			s_stats.waits_left_devices[kind]++;
			return Held::kForDevices;
		}
		return Held::kNot;
	}

	// Compiled code's own loops ask it as well (skipFixedLoop, waitLoopRounds). One
	// held back asks every time round: the answer is good until the next event test,
	// before which nothing reaches the program. (Where the program itself gives the
	// thread work after it was asked, a wait may pass up to that event test, and is
	// held back from there. With the look ahead switched off none is, as it was
	// before docs/adr/0106: SetLookAhead.)
	bool s_hold_compiled = true;
	bool s_compiled_held = false;
	u64 s_compiled_asked = 0; // at which event test
	// Compiled code asks for an event test after skipFixedLoop() whatever that let
	// pass: true from there to there where it was nothing, and none is due.
	bool s_none_due = false;

	bool CompiledHeldBack(ps2n::ee::WaitKind kind, u64 cycle)
	{
		if (s_compiled_asked != s_stats.event_tests)
		{
			s_compiled_asked = s_stats.event_tests;
			s_compiled_held = s_hold_compiled && HeldBack(kind, cycle) != Held::kNot;
		}
		return s_compiled_held;
	}

	// How often compiled code had let time pass in a loop it knows itself, at the
	// last event test at which a place was looked up.
	u64 s_ahead_own = 0;

	// For the report (-look-ahead places): what was found at each place.
	bool s_note_ahead = false;
	struct AheadNote
	{
		u64 cycles = 0, looks = 0;
		u64 ends[ps2n::ee::kAheadEnds] = {};
		u32 what[ps2n::ee::kAheadEnds] = {};
	};
	std::unordered_map<u32, AheadNote> s_ahead_notes;

	// For a check (-look-ahead places): a wait known again has to be what a look
	// finds, or the run is one that failed.
	void CheckKnown(u64 left, u64 round, ps2n::ee::AheadEnd end)
	{
		u64 looked_at = 0;
		AheadStop stop;
		LookAhead(left, looked_at, stop);
		if (stop.end == end && (end != ps2n::ee::kAheadWait || looked_at == round))
			return;
		if (s_trace_mismatch.empty())
		{
			s_trace_mismatch = fmt::format("at event test {}: a wait known again at {:08X}, {} cycles a time round, is none: a look ended by {} after {} cycles",
				s_stats.event_tests, cpuRegs.pc, round, static_cast<u32>(stop.end), looked_at);
		}
	}

	// And none may pass while PCSX2's VU thread has work the program may be waiting
	// for. (It had none when HeldBack() was asked, and nobody but this thread gives
	// it any.)
	void CheckVu1Idle(u64 cycle, u32 pc)
	{
		if (s_vu1_told && cycle - s_vu1_told < kToldLately && THREAD_VU1 && !vu1Thread.IsDone() && s_trace_mismatch.empty())
		{
			s_trace_mismatch = fmt::format("at event test {}: a wait at {:08X} was let pass while PCSX2's VU thread, which had told the program of its packets, was at work",
				s_stats.event_tests, pc);
		}
	}

	// Lets the program's wait pass, where it is at one: known at `place`, or, where
	// one is due, found by a look.
	[[gnu::noinline]] void LookFrom(AheadPlace& place, bool due)
	{
		const u64 cycle = cpuRegs.cycle;
		const u64 next = cpuRegs.nextEventCycle;
		KnownWait& known = s_known_waits[static_cast<size_t>(&place - s_ahead_places.data())];
		const Known is = place.known ? KnownAgain(known) : Known::kNot;
		if (is != Known::kAgain && !due)
			return;
		if (const Held held = HeldBack(ps2n::ee::kWaitAhead, cycle); held != Held::kNot) [[unlikely]]
		{
			// (The places go on being looked up while a wait goes on.)
			if (is != Known::kNot)
				s_ahead_until = std::max(s_ahead_until, s_stats.event_tests + kAheadWindow);
			if (held == Held::kForDevices)
				place.skip = UINT16_MAX;
			return;
		}

		u64 round = 0;
		AheadStop stop;
		if (is == Known::kAgain)
		{
			round = known.round;
			stop.end = round < next - cycle ? ps2n::ee::kAheadWait : ps2n::ee::kAheadEvent;
			place.in_vain = 0;
			place.skip = std::min(place.skip, kMostPaid);
			if (s_note_ahead) [[unlikely]]
				CheckKnown(next - cycle, round, stop.end);
			if (stop.end != ps2n::ee::kAheadWait)
				return;
			s_stats.ahead_known++;
		}
		else
		{
			if (is == Known::kNot)
			{
				const u32 print = RegistersPrint();
				place.printed = !place.printed;
				if (place.printed)
				{
					place.print = print;
					return;
				}
				if (print != place.print)
				{
					NoWaitAt(place, kMostUnlike);
					return;
				}
			}
			LookAhead(next - cycle, round, stop);
			const u16 paid = static_cast<u16>(stop.steps / kLookPays);
			if (is == Known::kButForBlocks && stop.end == ps2n::ee::kAheadEvent)
			{
				// (It ended before the time round did, and settled nothing.)
				place.skip = paid;
			}
			else if (stop.end == ps2n::ee::kAheadWait && Remember(known, round))
			{
				place.known = true;
				place.in_vain = 0;
				place.skip = paid;
			}
			else
			{
				// (Or one that goes by more than is kept: a look at it can take longer
				// than to run it, so it is looked at no more often than what is none.)
				place.known = false;
				NoWaitAt(place, kMostInVain);
				place.skip = std::max(place.skip, paid);
			}
		}
		s_stats.ahead_ends[stop.end]++;
		// The last block of the nth time round from here ends at cycle + n * round,
		// every other one before that: none of those short of the next event has a
		// block end at which one is due (as waitLoopRounds() has it).
		const u64 rounds = stop.end == ps2n::ee::kAheadWait ? (next - cycle - 1) / round : 0;
		if (rounds)
		{
			cpuRegs.cycle = cycle + rounds * round;
			s_stats.ahead_rounds += rounds;
			s_stats.ahead_cycles += rounds * round;
			s_ahead_until = std::min(s_ahead_until + kAheadPays, s_stats.event_tests + kAheadMost);
			s_ahead_rest = s_ahead_rest_first;
		}
		if (s_note_ahead) [[unlikely]]
		{
			if (rounds)
				CheckVu1Idle(cycle, place.pc);
			AheadNote& note = s_ahead_notes[place.pc];
			note.cycles += rounds * round;
			note.looks++;
			note.ends[stop.end]++;
			note.what[stop.end] = stop.what;
		}
	}

	// At the end of an event test, with the program about to go on at cpuRegs.pc
	// and its registers in the core.
	void PassWait()
	{
		if (s_stats.event_tests < s_ahead_from)
			return;
		if (s_stats.event_tests > s_ahead_until) [[unlikely]]
		{
			s_ahead_from = s_stats.event_tests + s_ahead_rest;
			s_ahead_until = s_ahead_from + kAheadWindow;
			s_ahead_rest = std::min(s_ahead_rest * 2, kAheadRestMost);
			if (s_ahead_from != s_stats.event_tests)
				return;
		}
		// (In some games most events are nearer than any wait is worth.)
		if (cpuRegs.nextEventCycle <= cpuRegs.cycle + kLeastAhead)
			return;
		// Where compiled code has just let time pass itself (PS2N_BLOCK_END_FIXED,
		// _WAIT, _WAIT_BACK) it will again, for less than asking costs.
		const u64 own = s_stats.fixed_loop_skips + s_stats.wait_loop_skips;
		const bool passed = own != s_ahead_own;
		s_ahead_own = own;
		// (With one branch, which nearly always goes the same way. In a program at
		// work each of these conditions holds one time and not the next, and a
		// wrong guess of the processor's costs more than all of them together.)
		const u32 pc = cpuRegs.pc;
		const u32 now = static_cast<u32>(s_stats.event_tests);
		AheadPlace& place = s_ahead_places[(pc >> 2) % s_ahead_places.size()];
		const bool same = place.pc == pc;
		const bool again = same & (now - place.last <= kWaitReach);
		const bool due = again & (place.skip == 0);
		const bool ask = (due | (same & place.known)) & !passed;
		place.skip = same ? static_cast<u16>(place.skip - (again & (place.skip != 0))) : 0;
		place.in_vain = same ? place.in_vain : u8{0};
		place.printed &= same;
		place.known &= same;
		place.pc = pc;
		place.last = now;
		if (ask) [[unlikely]]
			LookFrom(place, due);
	}

	// Where a block lies, for the report (Block::where).
	enum Where : u8
	{
		kWhereImage, // inside the executable's code
		kWhereKernel, // from 80000000
		kWhereLoader, // below 00100000
		kWhereElsewhere,
	};

	// Notes where `block` lies, for as long as the images in use stay what they
	// are: what CountRecSteps() would otherwise work out at every execution.
	[[gnu::noinline]] void NoteBlock(Block& block)
	{
		const u32 pc = block.start;
		block.where = InImage(pc) ? kWhereImage : pc >= 0x80000000u ? kWhereKernel : pc < 0x00100000u ? kWhereLoader : kWhereElsewhere;
		block.bios_place = block.where == kWhereImage ? ps2n::ee::kBiosPlaces : BiosPlaceOf(pc);
		block.noted = s_images_epoch;
	}

	// What the interpreter spends its time in, for TakeHot(): the blocks of
	// which it has carried out their instructions kHotRuns times over since the
	// counts last began anew (MarkHot), each where it begins, listed when it
	// comes to that; and the EE's cycle and the instructions interpreted in all
	// when the counts began. A block that ran so often in the second or two
	// before a taking is worth compiling while the game is played; one that did
	// not is left for the compile after the session.
	constexpr u32 kHotRuns = 200;
	// The most blocks listed between two beginnings of the counts (where nothing
	// asks, nothing begins them anew); how often a block that begins at one
	// address is given (a program that writes its code anew again and again
	// has another block there each time, as overlays::Met's kMostBegunAt has
	// it); and how many blocks may follow one another where each needs the
	// next (WithWhatFollows).
	constexpr size_t kMostListed = 1u << 16;
	constexpr u8 kMostTimesGiven = 8;
	constexpr int kMostFollowing = 8;
	u32 s_hot_epoch = 1;
	u32 s_hot_taking = 0; // which taking, for the blocks it has in it already (Block::hot_taking)
	std::vector<u32> s_hot_starts;
	// Those TakeHot() gave that no image of all the code they are of has taken
	// yet (AddImages).
	std::vector<u32> s_hot_given;
	// How often a block was given, by where it begins: counted in a place its
	// address comes to among 65,536, which a few other addresses may share (one
	// of them is then given fewer times, no more). A place given eight times
	// is left to the compile of all the code; the counts are halved for every
	// so many of the EE's cycles that passed (eight minutes of play at the
	// console's pace), so that a session of hours, whose levels load at the
	// same addresses, goes on having what it spends its time in compiled
	// first, and begin anew where the machine does. So code a program writes
	// anew again and again at one address, and runs hot each time, is given
	// eight times and then four times more in every eight minutes; each is a
	// compile of a few blocks and a module that stays (docs/adr/0104).
	u8 s_hot_times[1u << 16];
	constexpr u64 kHotTimesAge = u64{1} << 37;
	u64 s_hot_times_aged = 0; // the EE's cycle the counts of givings are aged up to
	u64 s_hot_cycle = 0;
	u64 s_hot_interpreted = 0;

	// The counts of givings, where the blocks' counts begin anew (MarkHot, which
	// every taking ends with and the reading before a first taking calls):
	// begun anew where the machine was since the last time (its cycles count
	// from nothing again), halved once for each age that passed since.
	void AgeHotTimes()
	{
		if (cpuRegs.cycle < s_hot_cycle)
		{
			std::memset(s_hot_times, 0, sizeof(s_hot_times));
			s_hot_times_aged = cpuRegs.cycle;
			return;
		}
		// (Aged up to a cycle of this machine's, no later than the counts began.)
		const u64 ages = (cpuRegs.cycle - s_hot_times_aged) / kHotTimesAge;
		if (ages == 0)
			return;
		if (ages >= 8)
			std::memset(s_hot_times, 0, sizeof(s_hot_times));
		else
		{
			for (u8& times : s_hot_times)
				times = static_cast<u8>(times >> ages);
		}
		s_hot_times_aged += ages * kHotTimesAge;
	}

	// `block` is carried out for the first time since the counts began anew.
	[[gnu::noinline]] void BeginHotCount(Block& block)
	{
		block.hot_epoch = s_hot_epoch;
		block.hot_ran = 0;
		block.hot_at = u64{kHotRuns} * std::max<u32>(block.size, 1);
	}

	// `block` has come to what makes it one the interpreter spends its time in:
	// listed, if a compile of it by itself helps it (no compiled code was made
	// from it, it was not given to one before, and it is not one that cannot be
	// compiled so, kNotAlone).
	[[gnu::noinline]] void ListHot(Block& block)
	{
		block.hot_listed = s_hot_epoch;
		if ((block.flags & blocks::kNewCode) && !(block.flags & (blocks::kGivenHot | blocks::kNotAlone)) && s_hot_starts.size() < kMostListed)
			s_hot_starts.push_back(block.start);
	}

	// Counts `steps` interpreted instructions of `block`.
	__fi void CountRecSteps(Block& block, u64 steps)
	{
		if (block.noted != s_images_epoch) [[unlikely]]
			NoteBlock(block);
		if (block.hot_epoch != s_hot_epoch) [[unlikely]]
			BeginHotCount(block);
		block.hot_ran += steps;
		if (block.hot_ran >= block.hot_at && block.hot_listed != s_hot_epoch) [[unlikely]]
			ListHot(block);
		s_stats.interpreted += steps;
		switch (block.where)
		{
			case kWhereImage:
				s_stats.interpreted_in_image += steps;
				return;
			case kWhereKernel:
				s_stats.interpreted_kernel += steps;
				break;
			case kWhereLoader:
				s_stats.interpreted_loader += steps;
				break;
			default:
				s_stats.interpreted_elsewhere += steps;
				break;
		}
		if (block.bios_place < ps2n::ee::kBiosPlaces)
			s_stats.bios_interpreted[s_after_entry][block.bios_place] += steps;
	}

#if defined(__clang__)
	// ---- a block's steps as the interpreter's own form of them carries them out ----

	// For each step of a block, the function of the runtime's own that carries
	// it out (docs/adr/0080), chosen when the form is made: for an instruction
	// with nothing more to it (blocks::kPlain), one made for that instruction;
	// for every other step, one that does what RunRecSteps' loop does with it.
	// Each goes on to the next step's itself, in the place of returning, so that
	// where the processor foresees which instruction comes next is the one
	// before it, and not one place for all. Nothing is added up as the steps
	// run: what the steps before a point count for is worked out there from
	// FormStep::cum, counted when the form is made. The form is made when the
	// interpreter first carries the block out, and goes with the block; the
	// block's steps are untouched.
	using EStep = blocks::FormStep;
	struct EState
	{
		const Block* block;
		// The eighths counted so far less those of the steps before the one being
		// carried out (EStep::cum): what `cum` is added to, modulo 2^32.
		u32 base;
		// EStep::cum of the first step whose eighths the interpreter's count
		// (s_interpreted_eighths) does not have yet.
		u32 counted;
		bool image; // the block is the executable's
		bool ended; // by an instruction that ends a block without being a branch
		// Of the branch that ends the block (BranchStep), for BranchEnd after its
		// delay slot: where execution goes on, and whether the branch was taken to
		// a target in the instruction.
		bool fixed_taken;
		u32 next;
	};
	using EStepFn = void(PS2N_CC*)(EState& st, const EStep* s);

	// A step's function going on to the next step's: a jump.
#define PS2N_EE_NEXT(st, s) [[clang::musttail]] return reinterpret_cast<EStepFn>((s)[1].fn)((st), (s) + 1)

	// The interpreter's count brought up to the steps before `cum`, where
	// something may look at it: as the reference has it at every step.
	__fi void CountTo(EState& st, u32 cum)
	{
		const u32 more = cum - st.counted;
		s_interpreted_eighths += more;
		if (st.image)
			s_interpreted_eighths_in_image += more;
		st.counted = cum;
	}

	// An instruction PCSX2's interpreter carries out, which may abandon it
	// (ProviderCancelInstruction): the count first, the instruction's own too.
	[[gnu::noinline]] void DelegateStep(EState& st, const EStep* s)
	{
		CountTo(st, s->cum + s->step->eighths);
		Delegate(s->step->insn);
	}

	// A plain step whose instruction PS2Native has semantics of its own for, as
	// ExecuteOwn carries it out, made for that instruction. `Fastmem`: a load or
	// store the recompiler compiled as a direct access (PlainFastmem). `Fpu`: an
	// FPU instruction, which the clamping mode Full carries out otherwise.
#define RD in.rd()
#define RS in.rs()
#define RT in.rt()
#define SA in.sa()
#define SIMM in.simm()
#define UIMM in.uimm()
#define FD in.fd()
#define FS in.fs()
#define FT in.ft()
#define PERF in.perfReg()
#define CREG in.rd()
#define S(op, fn, args) \
	template <bool Fastmem, bool Fpu> \
	void PS2N_CC Plain_##op(EState& st, const EStep* s) \
	{ \
		if constexpr (Fastmem) \
			PlainFastmem(*s->step); \
		if constexpr (Fpu) \
		{ \
			if (FullFpuClampMode()) [[unlikely]] \
			{ \
				if (!ExecuteFpuFull(s->step->insn)) \
					DelegateStep(st, s); \
				PS2N_EE_NEXT(st, s); \
			} \
		} \
		using namespace ps2n::ee::ops; \
		Insn in; \
		in.raw = s->raw; \
		fn args; \
		PS2N_EE_NEXT(st, s); \
	}
#include "ps2n/r5900_sem_int.inc"
#include "ps2n/r5900_sem_cop1.inc"
#include "ps2n/r5900_sem_mmi.inc"
#include "ps2n/r5900_sem_cop2_ctl.inc"
#include "ps2n/r5900_sem_cop0.inc"
#undef S
#undef CREG
#undef PERF
#undef FT
#undef FS
#undef FD
#undef UIMM
#undef SIMM
#undef SA
#undef RT
#undef RS
#undef RD

	// A VU0 instruction of the EE's (COP2) that RunRecStep would carry out with
	// nothing done first (no sync with VU0's micro program, no cycles taken
	// into the count, nothing else the step's flags ask for): the instruction
	// alone, as Cop2Operation carries it out, its flags where the block says
	// (blocks::kCop2Status, kCop2Mac). Nothing it does looks at what the
	// interpreter has counted, so the step's eighths are counted where the next
	// step counts them, as a plain step's are.
	inline constexpr u16 kCop2Asks = blocks::kCostOnly | blocks::kDisableInterrupts | blocks::kSkippedSyscall | blocks::kFlush |
									 blocks::kCop2Sync | blocks::kCop2Finish | blocks::kFastmem | blocks::kForcesEventTest |
									 blocks::kEndsBlock | blocks::kBranch | blocks::kPlain;
#define VUFLAGS flags
#define DEST in.dest()
#define FD in.fd()
#define FS in.fs()
#define FT in.ft()
#define BC in.bc()
#define FSF in.fsf()
#define FTF in.ftf()
#define IMM5 in.imm5()
#define S(op, fn, args) \
	void PS2N_CC Cop2_##op(EState& st, const EStep* s) \
	{ \
		const u16 info = s->step->info; \
		const u32 flags = ((info & blocks::kCop2Status) ? ps2n::ee::vu0::kStatus : 0u) | ((info & blocks::kCop2Mac) ? ps2n::ee::vu0::kMac : 0u); \
		Insn in; \
		in.raw = s->raw; \
		ps2n::ee::ops::fn args; \
		PS2N_EE_NEXT(st, s); \
	}
#include "ps2n/r5900_sem_cop2.inc"
#undef S
#undef IMM5
#undef FTF
#undef FSF
#undef BC
#undef FT
#undef FS
#undef FD
#undef DEST
#undef VUFLAGS

	// A register or memory transfer. The interpreter already has a step
	// function for each move. Do the work that precedes it in RunRecStep
	// here, without dispatching the instruction again in Cop2Operation.
	template <Op op, EStepFn move>
	void PS2N_CC TransferStep(EState& st, const EStep* s)
	{
		const Step& step = *s->step;
		const u32 after = s[1].cum;
		CountTo(st, after);
		if (step.info & blocks::kFlush)
		{
			const u32 eighths = st.base + after;
			cpuRegs.cycle += ps2n::ee::blockCycles(eighths);
			st.base = ps2n::ee::blockRemainder(eighths) - after;
		}
		if (step.info & (blocks::kCop2Sync | blocks::kCop2Finish))
			Cop2Prologue(step, op != Op::LQC2 && op != Op::SQC2, op == Op::QMTC2 || op == Op::CTC2);
		[[clang::musttail]] return move(st, s);
	}

	// The function for a VU0 instruction step, or null.
	EStepFn Cop2FnOf(const Step& step)
	{
		constexpr u16 other = blocks::kCostOnly | blocks::kDisableInterrupts | blocks::kSkippedSyscall |
							  blocks::kForcesEventTest | blocks::kEndsBlock | blocks::kBranch;
		if (!(step.info & other))
		{
			switch (step.insn.op)
			{
#define S(o, fn, args) \
	case Op::o: \
		return &TransferStep<Op::o, &Plain_##o<Op::o == Op::LQC2 || Op::o == Op::SQC2, false>>;
#include "ps2n/r5900_sem_cop2_ctl.inc"
#undef S
				default:
					break;
			}
		}
		const u32 code = step.insn.raw;
		if ((step.info & kCop2Asks) || (code >> 26) != 022 || ((code >> 21) & 31) < 020)
			return nullptr;
		switch (step.insn.op)
		{
#define S(o, fn, args) \
	case Op::o: \
		return &Cop2_##o;
#include "ps2n/r5900_sem_cop2.inc"
#undef S
			default:
				return nullptr;
		}
	}

	// Any other plain step: as RunRecSteps' loop carries it out.
	template <bool Fastmem>
	void PS2N_CC GenericPlainStep(EState& st, const EStep* s)
	{
		Step& step = *s->step;
		if constexpr (Fastmem)
			PlainFastmem(step);
		if (!ExecuteOwn(step.insn)) [[unlikely]]
			DelegateStep(st, s);
		PS2N_EE_NEXT(st, s);
	}

	// A step that only takes its time (blocks::kCostOnly): NOP, in a delay slot
	// or elsewhere, and the cost of DI where its effect comes after the next
	// instruction. Its eighths are counted where the next step counts them, as
	// a plain step's are (docs/adr/0094).
	void PS2N_CC CostOnlyStep(EState& st, const EStep* s)
	{
		PS2N_EE_NEXT(st, s);
	}

	// A step that is not plain: as RunRecSteps' loop carries it out. A branch
	// ends the block with its delay slot.
	void PS2N_CC OtherStep(EState& st, const EStep* s)
	{
		Step& step = *s->step;
		CountTo(st, s->cum);
		u32 eighths = st.base + s->cum;
		if (step.info & blocks::kBranch)
		{
			Step* delay = (s[1].step && (s[1].step->info & blocks::kDelaySlot)) ? s[1].step : nullptr;
			RunRecBranch(*st.block, step, delay, eighths);
			return;
		}
		RunRecStep(step, eighths);
		// RunRecStep counted the step's eighths itself, and may have taken those
		// so far into the cycle count (blocks::kFlush).
		const u32 after = s->cum + step.eighths;
		st.counted = after;
		st.base = eighths - after;
		st.ended |= (step.info & blocks::kEndsBlock) != 0;
		PS2N_EE_NEXT(st, s);
	}

	// Past the last step: the block's end, as RunRecSteps' loop has it.
	void PS2N_CC EndSteps(EState& st, const EStep* s)
	{
		CountTo(st, s->cum);
		const u32 eighths = st.base + s->cum;
		const Block& block = *st.block;
		if (st.ended)
		{
			EndRecBlock(eighths, true);
		}
		else
		{
			cpuRegs.pc = block.start + block.size * 4;
			EndRecBlock(eighths, block.size > 6);
		}
	}

	// A branch or jump that ends the block, made for its instruction
	// (docs/adr/0094): what RunRecBranch does before the delay slot. The delay
	// slot is then carried out by its own step's function, as any other step of
	// its kind, and the block ended by BranchEnd, which follows it in the form;
	// a likely branch not taken goes to BranchEnd past it.
	template <Op op>
	inline constexpr bool kLikelyBranch = op == Op::BEQL || op == Op::BNEL || op == Op::BLEZL || op == Op::BGTZL || op == Op::BLTZL ||
										  op == Op::BLTZALL || op == Op::BGEZL || op == Op::BGEZALL || op == Op::BC0FL ||
										  op == Op::BC0TL || op == Op::BC1FL || op == Op::BC1TL || op == Op::BC2FL || op == Op::BC2TL;
	template <Op op>
	void PS2N_CC BranchStep(EState& st, const EStep* s)
	{
		const Insn& in = s->step->insn;
		const u32 next = in.addr + 8;
		// The branch's own eighths, with those of the steps before it, as
		// RunRecBranch counts them before the delay slot.
		CountTo(st, s[1].cum);

		// The link is written first, and for the conditional ones before the
		// register is compared.
		if constexpr (op == Op::JAL || op == Op::BLTZAL || op == Op::BLTZALL || op == Op::BGEZAL || op == Op::BGEZALL)
			cpuRegs.GPR.r[31].UD[0] = next;

		bool taken;
		u32 target = 0;
		bool fixed = true; // the target is in the instruction
		if constexpr (op == Op::J || op == Op::JAL)
		{
			target = in.jumpTarget();
			taken = true;
		}
		else if constexpr (op == Op::JR)
		{
			target = cpuRegs.GPR.r[in.rs()].UL[0];
			taken = true;
			fixed = false;
		}
		else if constexpr (op == Op::JALR)
		{
			target = cpuRegs.GPR.r[in.rs()].UL[0];
			if (in.rd())
				cpuRegs.GPR.r[in.rd()].UD[0] = next;
			taken = true;
			fixed = false;
		}
		else
		{
			target = in.branchTarget();
			const s64 rs = cpuRegs.GPR.r[in.rs()].SD[0];
			if constexpr (op == Op::BEQ || op == Op::BEQL)
				taken = rs == cpuRegs.GPR.r[in.rt()].SD[0];
			else if constexpr (op == Op::BNE || op == Op::BNEL)
				taken = rs != cpuRegs.GPR.r[in.rt()].SD[0];
			else if constexpr (op == Op::BLEZ || op == Op::BLEZL)
				taken = rs <= 0;
			else if constexpr (op == Op::BGTZ || op == Op::BGTZL)
				taken = rs > 0;
			else if constexpr (op == Op::BLTZ || op == Op::BLTZL || op == Op::BLTZAL || op == Op::BLTZALL)
				taken = rs < 0;
			else if constexpr (op == Op::BGEZ || op == Op::BGEZL || op == Op::BGEZAL || op == Op::BGEZALL)
				taken = rs >= 0;
			else if constexpr (op == Op::BC0F || op == Op::BC0FL)
				taken = !ps2n::ee::cop0Condition();
			else if constexpr (op == Op::BC0T || op == Op::BC0TL)
				taken = ps2n::ee::cop0Condition();
			else if constexpr (op == Op::BC1F || op == Op::BC1FL)
				taken = !ps2n::ee::fpuCondition();
			else if constexpr (op == Op::BC1T || op == Op::BC1TL)
				taken = ps2n::ee::fpuCondition();
			else if constexpr (op == Op::BC2F || op == Op::BC2FL)
				taken = !ps2n::ee::cop2Condition();
			else
			{
				static_assert(op == Op::BC2T || op == Op::BC2TL, "a branch RunRecBranch knows");
				taken = ps2n::ee::cop2Condition();
			}
		}
		st.next = taken ? target : next;
		st.fixed_taken = taken && fixed;

		// A likely branch that is not taken has no delay slot: its step is passed
		// over, uncounted.
		if constexpr (kLikelyBranch<op>)
		{
			if (!taken && s[1].step)
			{
				st.counted = s[2].cum;
				st.base -= s[2].cum - s[1].cum;
				[[clang::musttail]] return reinterpret_cast<EStepFn>(s[2].fn)(st, s + 2);
			}
		}
		PS2N_EE_NEXT(st, s);
	}

	// Past the delay slot of the branch that ends the block (BranchStep): the
	// block's end, as RunRecBranch has it.
	void PS2N_CC BranchEnd(EState& st, const EStep* s)
	{
		CountTo(st, s->cum);
		const u32 eighths = st.base + s->cum;
		const Block& block = *st.block;

		// Whatever the delay slot did to the PC, the branch decides it.
		cpuRegs.pc = st.next;

		if (st.fixed_taken && (block.flags & blocks::kIdleLoop) && st.next == block.start && EmuConfig.Speedhacks.WaitLoop)
		{
			// An idle loop: time moves on to the next event, which is then
			// handled whatever the time.
			cpuRegs.cycle += ps2n::ee::blockCycles(eighths);
			if (!ps2n::ee::eventDue())
				cpuRegs.cycle = cpuRegs.nextEventCycle;
			RunEventTest();
		}
		else
		{
			EndRecBlock(eighths, true);
		}
	}

	// The function made for a branch's instruction, or null.
	EStepFn BranchFnOf(Op op)
	{
		switch (op)
		{
#define PS2N_BRANCH_FN(o) \
	case Op::o: \
		return &BranchStep<Op::o>;
			PS2N_BRANCH_FN(J) PS2N_BRANCH_FN(JAL) PS2N_BRANCH_FN(JR) PS2N_BRANCH_FN(JALR)
			PS2N_BRANCH_FN(BEQ) PS2N_BRANCH_FN(BEQL) PS2N_BRANCH_FN(BNE) PS2N_BRANCH_FN(BNEL)
			PS2N_BRANCH_FN(BLEZ) PS2N_BRANCH_FN(BLEZL) PS2N_BRANCH_FN(BGTZ) PS2N_BRANCH_FN(BGTZL)
			PS2N_BRANCH_FN(BLTZ) PS2N_BRANCH_FN(BLTZL) PS2N_BRANCH_FN(BLTZAL) PS2N_BRANCH_FN(BLTZALL)
			PS2N_BRANCH_FN(BGEZ) PS2N_BRANCH_FN(BGEZL) PS2N_BRANCH_FN(BGEZAL) PS2N_BRANCH_FN(BGEZALL)
			PS2N_BRANCH_FN(BC0F) PS2N_BRANCH_FN(BC0FL) PS2N_BRANCH_FN(BC0T) PS2N_BRANCH_FN(BC0TL)
			PS2N_BRANCH_FN(BC1F) PS2N_BRANCH_FN(BC1FL) PS2N_BRANCH_FN(BC1T) PS2N_BRANCH_FN(BC1TL)
			PS2N_BRANCH_FN(BC2F) PS2N_BRANCH_FN(BC2FL) PS2N_BRANCH_FN(BC2T) PS2N_BRANCH_FN(BC2TL)
#undef PS2N_BRANCH_FN
			default:
				return nullptr;
		}
	}

	// The function made for a plain step's instruction, or null.
	EStepFn PlainFnOf(Op op, bool fastmem, bool fpu)
	{
		switch (op)
		{
#define S(o, fn, args) \
	case Op::o: \
		return fpu ? nullptr : (fastmem ? &Plain_##o<true, false> : &Plain_##o<false, false>);
#include "ps2n/r5900_sem_int.inc"
#include "ps2n/r5900_sem_mmi.inc"
#include "ps2n/r5900_sem_cop2_ctl.inc"
#include "ps2n/r5900_sem_cop0.inc"
#undef S
#define S(o, fn, args) \
	case Op::o: \
		return fastmem ? (fpu ? &Plain_##o<true, true> : &Plain_##o<true, false>) : (fpu ? &Plain_##o<false, true> : &Plain_##o<false, false>);
#include "ps2n/r5900_sem_cop1.inc"
#undef S
			default:
				return nullptr;
		}
	}

	EStepFn FormFnOf(const Step& step)
	{
		if (!(step.info & blocks::kPlain))
		{
			if ((step.info & ~blocks::kDelaySlot) == blocks::kCostOnly)
				return &CostOnlyStep;
			if (const EStepFn fn = Cop2FnOf(step))
				return fn;
			return &OtherStep;
		}
		const bool fastmem = (step.info & blocks::kFastmem) != 0;
		if (const EStepFn fn = PlainFnOf(step.insn.op, fastmem, step.insn.is(ps2n::r5900::F_FPU)))
			return fn;
		return fastmem ? &GenericPlainStep<true> : &GenericPlainStep<false>;
	}

	[[gnu::noinline]] void MakeForm(Block& block)
	{
		const size_t count = block.steps.size();
		block.form.resize(count + 1);
		u32 cum = 0;
		bool branch = false; // the block ends with a branch made for its instruction (BranchStep)
		for (size_t i = 0; i < count; i++)
		{
			Step& step = block.steps[i];
			EStepFn fn = FormFnOf(step);
			// A branch whose delay slot, if it has one, is the block's last step.
			if ((step.info & blocks::kBranch) &&
				(i + 1 == count || (i + 2 == count && (block.steps[i + 1].info & blocks::kDelaySlot))))
			{
				if (const EStepFn made = BranchFnOf(step.insn.op))
				{
					fn = made;
					branch = true;
				}
			}
			block.form[i] = {reinterpret_cast<void*>(fn), &step, cum, step.insn.raw};
			cum += step.eighths;
		}
		block.form[count] = {branch ? reinterpret_cast<void*>(&BranchEnd) : reinterpret_cast<void*>(&EndSteps), nullptr, cum, 0};
	}
#endif

	// Carries out the steps of `block` from step `first` on, with `eighths`
	// counted so far, and ends the block.
	void RunRecSteps(Block& block, size_t first, u32 eighths)
	{
		const size_t count = block.steps.size();
		CountRecSteps(block, count - first);
		if (block.factor != 1) [[unlikely]]
			s_stats.interpreted_doubled += count - first;
		s_interpreting_image = block.where == kWhereImage;

#if defined(__clang__)
		// By the interpreter's own form of the steps, unless it is the reference.
		if (!s_reference) [[likely]]
		{
			if (block.form.empty()) [[unlikely]]
				MakeForm(block);
			const EStep* at = &block.form[first];
			EState st{&block, eighths - at->cum, at->cum, s_interpreting_image, false};
			reinterpret_cast<EStepFn>(at->fn)(st, at);
			return;
		}
#endif

		bool ended = false; // by an instruction that ends a block without being a branch
		for (size_t i = first; i < count; i++)
		{
			Step& step = block.steps[i];

			// Most instructions: nothing but the instruction itself
			// (blocks::kPlain), carried out here rather than through
			// RunRecStep(), a call less for each. A plain step does not end the
			// block.
			if (step.info & blocks::kPlain) [[likely]]
			{
				eighths += step.eighths;
				s_interpreted_eighths += step.eighths;
				if (s_interpreting_image)
					s_interpreted_eighths_in_image += step.eighths;
				PlainFastmem(step);
				if (!ExecuteOwn(step.insn)) [[unlikely]]
					Delegate(step.insn);
				continue;
			}

			if (step.info & blocks::kBranch)
			{
				Step* delay = (i + 1 < count && (block.steps[i + 1].info & blocks::kDelaySlot)) ? &block.steps[i + 1] : nullptr;
				RunRecBranch(block, step, delay, eighths);
				return;
			}

			RunRecStep(step, eighths);
			ended |= (step.info & blocks::kEndsBlock) != 0;
		}

		if (ended)
		{
			// Where the instruction left the PC: after itself, or at an
			// exception's handler.
			EndRecBlock(eighths, true);
		}
		else
		{
			// The block was cut short (a page boundary, another block, the
			// target of its own branch, a FlushCache call that is not made). A
			// short one links to the next without an event test.
			cpuRegs.pc = block.start + block.size * 4;
			EndRecBlock(eighths, block.size > 6);
		}
	}

	// Carries out one block, as the code the recompiler would have compiled
	// for it does. A block that is thrown away while it runs stays good until
	// the next event test (blocks::Collect).
	void RunRecBlock(Block& block)
	{
		if (cpuRegs.pc != block.start) [[unlikely]]
			s_stats.other_mirror++;

		// The BIOS's block starts the interpreter carries out, for the
		// recompiler; and the words of every block it carries out outside the
		// executable, the BIOS's files and the executables the program loaded
		// itself that no compiled code ran (none held it, or none held what
		// memory holds), every version of it (docs/adr/0057).
		if (!(block.flags & blocks::kInterpreted)) [[unlikely]]
		{
			block.flags |= blocks::kInterpreted;
			if (BiosPlaceOf(block.start) < ps2n::ee::kBiosPlaces)
				s_bios_starts.insert(block.start);
			if ((block.body == kBodyNone || block.body == kBodyUnknown) && !InBiosFile(block.start) && !HeldByLoaded(block.start) &&
				(block.body == kBodyNone || !s_image || !CodeInMemory(*s_image, block.start, true)))
				NoteOverlay(block, true);
		}

		// What the BIOS's program loader is hooked for.
		if (block.flags & (blocks::kHookMain | blocks::kHookExec)) [[unlikely]]
		{
			s_stats.hooked_block_runs++;
			if (block.flags & blocks::kHookMain)
				eeloadHook();
			if (block.flags & blocks::kHookExec)
				eeloadHook2();
		}

		// A block in a page that is not write-protected checks itself first.
		if ((block.flags & blocks::kManual) && !blocks::EnterManual(block))
			return;

		if (block.flags & blocks::kTimeoutLoop)
		{
			if (AdvanceTimeoutLoop(block.timeout_reg))
				cpuRegs.pc = block.nominal_end;
			else
				RunEventTest();
			return;
		}

		// skipMPEG_By_Pattern's code: v0's bits 0 to 63 are 1, the PC is ra's,
		// and iBranchTest adds the block's cycles, none made one.
		if (block.flags & blocks::kMpegSkip)
		{
			s_stats.mpeg_skips++;
			cpuRegs.GPR.n.v0.UD[0] = 1;
			cpuRegs.pc = cpuRegs.GPR.n.ra.UL[0];
			EndRecBlock(0, true);
			return;
		}

		RunRecSteps(block, 0, 0);
	}

	// ---- compiled code and the recompiler's blocks ---------------------------------
	// Which compiled code the words of `block`, which begins at leader `index`
	// of `image`, are: the function's own, one of its variants', or none.
	// Compared by the leader segments the block lies in; a block that reaches
	// outside the image's code, or begins where no leader is, is nobody's.
	u8 IdentifyBody(const ImageInfo& image, const Block& block, u32 index)
	{
		const FunctionInfo* first = FunctionOf(image, block.start);
		if (!first)
			return kBodyNone;

		const u32 stop = std::max(block.nominal_end, block.start + block.size * 4);

		struct Segment
		{
			u32 index;
			u64 hash;
			bool in_first;
		};
		std::vector<Segment> segments;

		const FunctionInfo* f = first;
		u32 i = index;
		for (u32 a = block.start; a < stop;)
		{
			if (a >= f->end)
			{
				// On into the function that follows, if one does.
				f++;
				if (f == image.functions + image.function_count || f->start != a)
					return kBodyNone;
			}
			if (i >= image.leader_count || image.leaders[i] != a)
				return kBodyNone;

			const u32 end = (i + 1 < f->first_leader + f->leader_count) ? image.leaders[i + 1] : f->end;
			segments.push_back({i, HashOfMemory(a, end), f == first});
			a = end;
			i++;
		}

		const auto matches = [&](const u64* variant_hashes) {
			for (const Segment& s : segments)
			{
				const u64 expected =
					(variant_hashes && s.in_first) ? variant_hashes[s.index - first->first_leader] : image.segment_hashes[s.index];
				if (s.hash == 0 || s.hash != expected)
					return false;
			}
			return true;
		};

		if (matches(nullptr))
			return kBodyFunction;
		for (u32 v = 0; v < first->variant_count; v++)
		{
			if (matches(image.variants[first->first_variant + v].segment_hashes))
				return static_cast<u8>(1 + v);
		}
		return kBodyNone;
	}

	// Which compiled code in use holds the words of `block`, asked about at
	// leader `index` of `asker`: the image, and which of its function's
	// compiled forms (kBodyNone: none, and the image is `asker`).
	struct Holder
	{
		const ImageInfo* image;
		u8 body;
	};
	Holder Identify(const ImageInfo& asker, const Block& block, u32 index)
	{
		// The BIOS's, and an executable's the program loaded itself, first.
		if (asker.kind == ps2n::ee::kImageBios || asker.kind == ps2n::ee::kImageLoaded)
		{
			if (const u8 body = IdentifyBody(asker, block, index); body != kBodyNone)
				return {&asker, body};
		}

		// Code the program ran outside its executable, or loaded over it: of
		// several that hold this, the one found to be in memory last. So does
		// the program's own version of code in a place of the BIOS's, which it
		// patched there (the program loader's, in Gran Turismo 3).
		if (const auto page = s_outside_on_page.find(block.start >> 12); page != s_outside_on_page.end())
		{
			std::vector<Outside*>& list = page->second;
			const auto later = [](const Outside* a, const Outside* b) { return a->standing > b->standing; };
			if (!std::is_sorted(list.begin(), list.end(), later))
				std::stable_sort(list.begin(), list.end(), later);
			bool other_code = false; // in one looked at before
			for (Outside* const outside : list)
			{
				const s32 i = LeaderIndex(*outside->image, block.start);
				if (i < 0)
					continue;
				const u8 body = IdentifyBody(*outside->image, block, static_cast<u32>(i));
				if (body != kBodyNone)
				{
					if (other_code)
						outside->standing = ++s_standing;
					if (outside->image != &asker)
						s_stats.blocks_other_versions++;
					return {outside->image, body};
				}
				other_code = true;
			}
		}
		if (asker.kind == ps2n::ee::kImageBios)
			return {&asker, kBodyNone};

		// The executable's own code; then an executable the program loaded itself
		// over it. Before the second because both may have the same words in a
		// place, where memory holds either: the start of their C runtime, in
		// Jak II and the movie player it loads. Run there by the other's code, the
		// program's next block would be asked about by a label of the other's,
		// where memory does not hold its code.
		if (s_image && InImage(block.start))
		{
			if (const s32 i = &asker == s_image ? static_cast<s32>(index) : LeaderIndex(*s_image, block.start); i >= 0)
			{
				if (const u8 body = IdentifyBody(*s_image, block, static_cast<u32>(i)); body != kBodyNone)
					return {s_image, body};
			}
		}
		if (const ImageInfo* const loaded = LoadedAt(block.start); loaded && loaded != &asker)
		{
			if (const s32 i = LeaderIndex(*loaded, block.start); i >= 0)
			{
				if (const u8 body = IdentifyBody(*loaded, block, static_cast<u32>(i)); body != kBodyNone)
					return {loaded, body};
			}
		}
		return {&asker, kBodyNone};
	}

	// How lately `image` was found to be in memory (Outside::standing).
	u64 StandingOf(const ImageInfo* image)
	{
		// (By its image where there are many: docs/adr/0102.)
		if (s_outside.size() > 4)
		{
			const auto found = s_outside_of.find(image);
			return found != s_outside_of.end() ? found->second->standing : 0;
		}
		for (const std::unique_ptr<Outside>& outside : s_outside)
		{
			if (outside->image == image)
				return outside->standing;
		}
		return 0;
	}

	// Whether compiled code can carry out `block` as the recompiler's code
	// would. Not: a block whose instructions count double (formed while the EE
	// issued one instruction a cycle; compiled code counts single); one that
	// is not run at all; one cut short where compiled code has no label to
	// notice it; one that ends after a load that compiled code does not expect
	// to end a block. (One that runs a hook can: blockStart() runs the hook.)
	bool CompiledCodeCanRun(const ImageInfo& image, const Block& block)
	{
		if (block.factor != 1 || (block.flags & (blocks::kTimeoutLoop | blocks::kMpegSkip)))
			return false;
		if ((block.flags & blocks::kCutShort) && LeaderIndex(image, block.nominal_end) < 0)
			return false;
		for (const Step& step : block.steps)
		{
			if ((step.info & blocks::kEndsBlock) && ps2n::r5900::isNarrowLoad(step.insn) && LeaderIndex(image, step.insn.addr + 4) < 0)
				return false;
		}
		// The FPU's instructions are those of the clamping mode the image's code
		// was made for, Full or the others (ImageInfo::settings; ADR 0069). Where
		// the machine is in the other, a block that holds one the mode changes is
		// not for it.
		if (((image.settings & ps2n::ee::kFpuFull) != 0) != FullFpuClampMode()) [[unlikely]]
		{
			for (const Step& step : block.steps)
			{
				if (ps2n::r5900::fpuFullChanges(step.insn.op))
				{
					s_stats.fpu_mode_differs[(image.settings & ps2n::ee::kFpuFull) ? 1 : 0]++;
					return false;
				}
			}
		}
		// VU0's instructions are those of the clamp mode the image's code was
		// made for, where it was made for one (ImageInfo::settings; ADR 0097).
		// Where the machine is in another, a block that holds one is not for it.
		if ((image.settings & ps2n::ee::kVu0ClampFixed) && ps2n::ee::Vu0ClampOf(image.settings) != Vu0ClampMode()) [[unlikely]]
		{
			for (const Step& step : block.steps)
			{
				if (ps2n::r5900::cop2::clampMatters(step.insn.raw))
				{
					s_stats.vu0_mode_differs++;
					return false;
				}
			}
		}
		// What the recompiler decided of the block's COP2 instructions, where it
		// wrote that into the function's code (ImageInfo::cop2; ADR 0046), has
		// to be what the record says of them here.
		if (image.cop2_count && block.body == kBodyFunction)
		{
			const ps2n::ee::Cop2Decided* const first = image.cop2;
			const ps2n::ee::Cop2Decided* const last = image.cop2 + image.cop2_count;
			for (const Step& step : block.steps)
			{
				if (!ps2n::r5900::cop2::decided(step.insn.raw))
					continue;
				const ps2n::ee::Cop2Decided* const it = std::lower_bound(first, last, step.insn.addr,
					[](const ps2n::ee::Cop2Decided& d, u32 pc) { return d.pc < pc; });
				if (it != last && it->pc == step.insn.addr && (step.info & ps2n::r5900::cop2::kDecided) != it->info)
				{
					s_stats.cop2_differs++;
					return false;
				}
			}
		}
		return true;
	}

	// What compiled code is told of `block` (recomp.h).
	u32 PackBlock(const Block& block)
	{
		u32 word = block.nominal_end & ps2n::ee::kBlockEndMask;
		if (block.size > 6)
			word |= ps2n::ee::kBlockTestsAtSplit;
		if ((block.flags & blocks::kIdleLoop) && EmuConfig.Speedhacks.WaitLoop)
			word |= ps2n::ee::kBlockIdleLoop;
		return word;
	}

	// The step of the block that began at `start` which is the instruction at
	// `pc`: its position among the block's steps, or -1. Compiled code only
	// knows where its block began; the block may have been thrown away since.
	struct StepRef
	{
		Block* block;
		s64 index;
	};
	StepRef FindStep(u32 start, u32 pc)
	{
		Block* block = blocks::FindRunning(start);
		if (!block) [[unlikely]]
			return {nullptr, -1};

		// Usually there is a step an instruction; then it is at this one.
		const size_t count = block->steps.size();
		size_t guess = (pc - block->start) / 4;
		if (guess < count && block->steps[guess].insn.addr == pc && !(block->steps[guess].info & blocks::kDisableInterrupts))
			return {block, static_cast<s64>(guess)};
		for (size_t i = 0; i < count; i++)
		{
			// DI has two steps; the first is the one that stands for the instruction.
			if (block->steps[i].insn.addr == pc)
				return {block, static_cast<s64>(i)};
		}
		return {block, -1};
	}

	[[noreturn]] void NoSuchStep(u32 start, u32 pc)
	{
		Console.Error("ps2n: compiled code is at %08X in a block that began at %08X, and the runtime has no such instruction in it",
			pc, start);
		pxFailRel("ps2n: compiled code and the runtime disagree about a block");
		std::abort();
	}

	void ProviderReserve()
	{
	}

	void ProviderShutdown()
	{
		// A machine started after this one may have another ROM.
		s_in_use.clear();
		ForgetOutside();
		s_image = nullptr;
		s_loaded.clear();
		s_dispatching = false;
		s_bios_looked_for = false;
		FlushCache();
	}

	// "Forget what you know about the code in memory." The core calls this
	// when an executable starts and when CPU settings change, also while
	// Execute() is running (recResetEE): then every block is thrown away
	// before the next one is formed, and execution is left as soon as it can
	// be.
	void ProviderReset()
	{
		// The settings may be what changed. What compiled code can run of a block
		// depends on some of them (CompiledCodeCanRun()), which is asked anew of
		// each block formed after this.
		if (s_executing)
		{
			s_blocks_need_reset = true;
			SafeExitExecution();
		}
		else
		{
			s_blocks_need_reset = false;
			ResetBlocks();
			s_exit_requested = false;
		}
	}

	void ProviderStep()
	{
	}

	// recExecute(), and the dispatcher the recompiler's blocks return to.
	void ProviderExecute()
	{
		// Zero the first time and when an instruction is cancelled; non-zero
		// when execution is to stop. Either way no compiled frame is left.
		if (fastjmp_set(&s_jmp) != 0)
		{
			s_executing = false;
			return;
		}

		s_executing = true;

		char here;
		s_stack_base = reinterpret_cast<uptr>(&here);

		if (s_blocks_need_reset)
		{
			s_blocks_need_reset = false;
			ResetBlocks();
		}
		if (!s_bios_looked_for)
			UseBios();

		// The block the interpreter carried out last (null after compiled code),
		// and blocks::epoch when it ended: while that stays what it was, the
		// block has not gone (blocks::Collect counts it up), and the block it
		// went on to the last time it looked one up (Block::next) is still the
		// one at that PC, if it was looked up while what the provider has in use
		// was what it is (docs/adr/0080). Set here, past fastjmp_set, so that an
		// instruction abandoned (ProviderCancelInstruction) begins without it.
		Block* last = nullptr;
		u64 last_epoch = 0;

		for (;;)
		{
			s_unwind_requested = false;

			const u32 pc = cpuRegs.pc;
			Block* block;
			if (last && last_epoch == blocks::epoch && last->next_epoch == last_epoch && last->next_pc == pc &&
				last->next_images == s_images_epoch && last->next_dispatching == s_dispatching && !s_reference) [[likely]]
			{
				// Lookup(pc) gave no compiled code then, and blocks::Find(pc)
				// that block.
				block = last->next;
			}
			else
			{
				if (s_dispatching)
				{
					if (const CacheEntry& e = LookupEntry(pc); e.index >= 0)
					{
						s_stats.static_entries++;
						// Where the function's label at `pc` would only hand the
						// block to the interpreter (InterpretAtLabel), the block is
						// carried out here, counted as the label counts it, without
						// the function entered and left again for it: a level's
						// code over a compiled executable's goes from block to
						// block so (docs/adr/0094). The block it goes on to is
						// remembered as after the interpreter's own.
						if (bool& interprets = s_cache_interprets[(pc >> 2) & (kCacheSize - 1)]; interprets)
						{
							if (Block* const at = InterpretedAtEntry(e.image, pc))
							{
								s_stats.blocks_interpreted_at_labels++;
								(*static_cast<u64*>(at->told.other))++;
								const u64 before = blocks::epoch;
								RunRecBlock(*at);
								if (s_unwind_requested)
								{
									// As MustUnwind() has it where no compiled frame is
									// left: the loop goes on at cpuRegs.pc.
									s_unwind_requested = false;
									s_stats.forced_unwinds++;
								}
								last = blocks::epoch == before ? at : nullptr;
								last_epoch = before;
								continue;
							}
							interprets = false;
						}
						last = nullptr;
						const u32 next = e.image->functions[e.index].fn(pc);
						if (next != kUnwind)
							cpuRegs.pc = next;
						continue;
					}
				}

				block = blocks::Find(pc);
				if (!block)
				{
					block = FormRecBlock(pc);
					// Forming the block at an executable's entry point is what
					// chooses its image: its compiled code runs from this very
					// block on.
					if (Lookup(pc))
					{
						last = nullptr;
						continue;
					}
				}
				// A block that ended before blocks::epoch last moved is still
				// there to be written to, even if it has been thrown away: only
				// Collect() makes a block go, and it counts the epoch up.
				if (last && last_epoch == blocks::epoch)
				{
					last->next_pc = pc;
					last->next = block;
					last->next_epoch = blocks::epoch;
					last->next_images = s_images_epoch;
					last->next_dispatching = s_dispatching;
				}
			}
			NoteMissing(block, pc);
			// The block may be thrown away as it runs, and go at the event test
			// it ends with (blocks::Collect): it is then not the one carried out
			// last for this.
			const u64 before = blocks::epoch;
			RunRecBlock(*block);
			last = blocks::epoch == before ? block : nullptr;
			last_epoch = before;
		}
	}

	// Stops execution at the next event test, where the machine's state is
	// whole.
	void ProviderExitExecution()
	{
		SafeExitExecution();
	}

	// PCSX2's interpreter functions abandon an instruction this way, for
	// example a load from a misaligned address. cpuRegs.pc is past it.
	void ProviderCancelInstruction()
	{
		fastjmp_jmp(&s_jmp, 0);
	}

	// The core reports that guest memory holding code may have changed: a
	// write hit a page that was write-protected, or the address mapping
	// changed. `size` is in words. The blocks over it are thrown away
	// (recClear); compiled code finds out at its next label.
	void ProviderClear(u32 addr, u32 size)
	{
		blocks::Clear(addr, size);
	}

	R5900cpu s_provider = {
		ProviderReserve,
		ProviderShutdown,
		ProviderReset,
		ProviderStep,
		ProviderExecute,
		ProviderExitExecution,
		ProviderCancelInstruction,
		ProviderClear,
	};
} // namespace

// ---- for the host ----------------------------------------------------------------

R5900cpu* ps2n::ee::Provider()
{
	return &s_provider;
}

void ps2n::ee::SetImages(const ImageInfo* const* images, size_t count)
{
	s_images = images;
	s_image_count = count;
	FlushCache();
}

namespace
{
	// The block starts interpreted in the code of `from`, noted for the
	// capture, noted in that of `to`, which takes its place: the session's
	// capture says what it had to interpret, whatever was compiled meanwhile.
	void CarryMissing(const ImageInfo* from, const ImageInfo* to)
	{
		if (!from || !to || from == to)
			return;
		const auto it = s_missing.find(from);
		if (it == s_missing.end())
			return;
		std::vector<u64>& bits = s_missing[to];
		bits.resize(((to->text_end - to->text_start) / 4 + 63) / 64, 0);
		for (size_t i = 0; i < it->second.size(); i++)
		{
			for (u64 word = it->second[i]; word; word &= word - 1)
			{
				u32 bit = 0;
				for (u64 b = word; !(b & 1); b >>= 1)
					bit++;
				const u32 pc = from->text_start + static_cast<u32>(i * 64 + bit) * 4;
				const u32 offset = (pc - to->text_start) / 4;
				if (pc - to->text_start < to->text_end - to->text_start)
					bits[offset / 64] |= 1ull << (offset % 64);
			}
		}
	}

	// The functions of `image` that ran while another image of the same code
	// was in use, by the image's id and the function's start (MarkRan): each
	// is listed once among the functions that ran.
	void TakeFunctionsRan(const ImageInfo& image)
	{
		std::vector<u64>& bits = s_ran_bits[&image];
		bits.assign((image.function_count + 63) / 64, 0);
		for (const ps2n::ee::FunctionRan& ran : s_ran_order)
		{
			if (std::strcmp(ran.image, image.id) != 0)
				continue;
			const FunctionInfo* f = FunctionOf(image, ran.start);
			if (!f || f->start != ran.start)
				continue;
			const size_t i = static_cast<size_t>(f - image.functions);
			bits[i / 64] |= 1ull << (i % 64);
		}
	}
} // namespace

void ps2n::ee::ReplaceImagesInUse()
{
	const std::vector<InUse> before = s_in_use;
	const ImageInfo* const image_before = s_image;

	// The executable whose images SelectImage() chose, by its CRC, which every
	// image of its has (ImageInfo::crc), its own, the code it ran outside it and
	// the executables it loads itself; none before its entry point.
	std::optional<u32> crc;
	for (const InUse& was : before)
	{
		if (was.image->kind != ps2n::ee::kImageBios)
		{
			crc = was.image->crc;
			break;
		}
	}
	if (!crc && !s_loaded.empty())
		crc = s_loaded.front()->crc;
	if (!crc && s_after_entry)
		crc = VMManager::GetCurrentCRC();

	s_in_use.clear();
	ForgetOutside();
	s_image = nullptr;
	s_loaded.clear();
	// (The images that take their place were compiled from all the run met.)
	s_added.clear();
	s_partial.clear();
	s_hot_given.clear();

	// The BIOS's, as UseBios() chose them: by the CRC of the ROM, once it has
	// looked.
	u32 bios = 0;
	if (s_bios_looked_for && eeMem)
	{
		const u32 crc = RomCrc();
		for (size_t i = 0; i < s_image_count; i++)
		{
			if (s_images[i]->kind == ps2n::ee::kImageBios && s_images[i]->crc == crc)
			{
				Use(*s_images[i]);
				bios++;
			}
		}
	}

	// The executable's, as SelectImage() chose them at its entry point. And of
	// the executables it loads itself, those that were in use, each by its own
	// CRC.
	u32 outside_functions = 0;
	if (crc)
	{
		const ExecutableImages found = ImagesOf(*crc);
		s_image = found.image;
		s_loaded = found.loaded;
		if (s_image)
		{
			Use(*s_image);
			if (found.outside && (found.outside->function_count || found.outside->layer_count))
				outside_functions = found.outside->function_count + UseOutside(*found.outside);
		}
		for (const InUse& was : before)
		{
			if (was.image->kind != ps2n::ee::kImageLoaded)
				continue;
			for (const ImageInfo* image : s_loaded)
			{
				if (image->program_crc != was.image->program_crc || std::strcmp(image->id, was.image->id) != 0 ||
					InUseImage(image))
					continue;
				Use(*image);
				s_loaded_uses[image] += s_loaded_uses[was.image];
				CarryMissing(was.image, image);
				break;
			}
		}
	}

	// What was noted of the images replaced, carried to those in their place.
	CarryMissing(image_before, s_image);
	for (const InUse& u : s_in_use)
		TakeFunctionsRan(*u.image);

	// What compiled code of images no longer in use was told of blocks whose
	// words it compares itself (Checked): the records go free.
	for (u32 id = 1; id < ps2n::ee::kCheckedLimit; id++)
	{
		Checked& c = s_checked[id];
		if (!c.place || *c.place != id || InUseImage(c.image))
			continue;
		*c.place = 0;
		if (Block* block = static_cast<Block*>(c.block); block && block->cache == c.place)
			block->cache = nullptr;
	}

	s_dispatching = s_static_enabled && !s_in_use.empty();
	s_stats.image = s_image;
	FlushCache();

	// Frames of the images used until now must not continue: each block they
	// would go on to is asked about again, of the images now in use.
	s_unwind_requested = true;

	Console.WriteLn(Color_StrongGreen, "ps2n: compiled code put in the place of what was in use: %s%s; %u images of the BIOS",
		s_image ? fmt::format("{}, {} functions", s_image->name, s_image->function_count).c_str() : "no executable's",
		outside_functions ? fmt::format(", and {} functions of the code it ran outside its executable", outside_functions).c_str() : "",
		bios);
}

uint32_t ps2n::ee::AddImages(const ImageInfo* const* images, size_t count, bool partial)
{
	const size_t from = s_added.size();
	for (size_t i = 0; i < count; i++)
	{
		const ImageInfo* const image = images[i];
		if (!image || image->kind != ps2n::ee::kImageOutside)
			continue;
		if (image->function_count)
			s_added.push_back(image);
		for (u32 k = 0; k < image->layer_count; k++)
		{
			if (image->layers[k]->function_count)
				s_added.push_back(image->layers[k]);
		}
	}
	if (partial)
		s_partial.insert(s_added.begin() + static_cast<std::ptrdiff_t>(from), s_added.end());
	const u32 functions = UseAdded(from);
	if (functions)
	{
		s_additions++;
		s_dispatching = s_static_enabled;
		FlushCache();
	}
	if (functions && !partial)
	{
		// All of the code met: a block that was compiled by itself before
		// (TakeHot) is looked at again where it is next carried out, and this is
		// looked at first (AddOutside), so that what runs of that code is in one
		// image, as it was in memory together.
		size_t kept = 0;
		for (const u32 start : s_hot_given)
		{
			Block* const block = blocks::Find(start);
			if (!block || block->start != start)
				continue; // gone
			// (One that is nobody's, kBodyNone, was asked about by a label before
			// the image of blocks it was given for came: that image takes it when
			// it comes, and the block is still one given by itself. It stays
			// listed, for the image of all its code that comes after.)
			if (block->owner && block->body != kBodyUnknown && block->body != kBodyNone)
			{
				// Not with an image of blocks compiled by themselves: an image of
				// all its code has it.
				if (!s_partial.count(static_cast<const ImageInfo*>(block->owner)))
					continue;
				block->body = kBodyUnknown;
				block->owner = nullptr;
			}
			// (Still listed: where this image does not hold it, one of blocks
			// compiled by themselves takes it again, until another comes.)
			s_hot_given[kept++] = start;
		}
		s_hot_given.resize(kept);
	}
	return functions;
}

ps2n::ee::AddedImages ps2n::ee::GetAddedImages()
{
	AddedImages added;
	for (const InUse& u : s_in_use)
	{
		if (!u.added)
			continue;
		added.in_use++;
		if (s_partial.count(u.image))
			added.of_blocks++;
	}
	size_t pages = 0, on_pages = 0;
	for (const auto& [number, list] : s_outside_on_page)
	{
		const size_t here = static_cast<size_t>(std::count_if(list.begin(), list.end(), [](const Outside* o) { return o->added; }));
		if (!here)
			continue;
		pages++;
		on_pages += here;
		added.most_on_a_page = std::max(added.most_on_a_page, here);
	}
	added.on_a_page = pages ? static_cast<double>(on_pages) / static_cast<double>(pages) : 0.0;
	return added;
}

void ps2n::ee::SetEventTestHook(uint64_t event_test, void (*hook)())
{
	s_event_hook_at = event_test;
	s_event_hook = hook;
}

void ps2n::ee::SetStaticCodeEnabled(bool enabled)
{
	s_static_enabled = enabled;
	FlushCache();
}

void ps2n::ee::SetInterpreterReference(bool reference)
{
	s_reference = reference;
}

void ps2n::ee::SetLookAhead(bool on, bool places)
{
	s_note_ahead = places;
	s_ahead_from = on ? 0 : UINT64_MAX;
	s_ahead_rest = s_ahead_rest_first = places ? 0 : kAheadRest;
	s_hold_compiled = on;
}

std::vector<ps2n::ee::AheadPlaceReport> ps2n::ee::AheadPlaces()
{
	std::vector<AheadPlaceReport> all;
	for (const auto& [pc, note] : s_ahead_notes)
	{
		u8 most = kAheadChanged; // of what ended the looks that found no wait
		for (u8 k = kAheadChanged; k < kAheadEnds; k++)
		{
			if (note.ends[k] > note.ends[most])
				most = k;
		}
		all.push_back({pc, note.cycles, note.looks, note.ends[kAheadWait], note.ends[most], note.what[most], most});
	}
	std::sort(all.begin(), all.end(), [](const AheadPlaceReport& a, const AheadPlaceReport& b) { return a.pc < b.pc; });
	return all;
}

void ps2n::ee::SetCallSitesEnabled(bool enabled)
{
	s_call_sites_enabled = enabled;
	FlushCallSites();
}

void ps2n::ee::SetHostStackBudget(size_t bytes)
{
	s_stack_budget = bytes;
}

bool ps2n::ee::StartTrace(const char* path)
{
	StopTrace();
	s_trace_file = std::fopen(path, "wb");
	if (!s_trace_file)
		return false;
	std::setvbuf(s_trace_file, nullptr, _IOFBF, 1 << 20);
	return true;
}

bool ps2n::ee::CompareTraceWith(const char* path)
{
	if (s_trace_reference)
		std::fclose(s_trace_reference);
	s_trace_mismatch.clear();
	s_trace_reference = std::fopen(path, "rb");
	return s_trace_reference != nullptr;
}

void ps2n::ee::SetTraceDetailFrom(uint64_t event_test)
{
	s_trace_detail_from = event_test;
}

const char* ps2n::ee::GetTraceMismatch()
{
	return s_trace_mismatch.empty() ? nullptr : s_trace_mismatch.c_str();
}

void ps2n::ee::StopTrace()
{
	if (s_trace_file)
	{
		std::fclose(s_trace_file);
		s_trace_file = nullptr;
	}
	if (s_trace_reference)
	{
		// A reference run that went on after this one stopped is a difference too.
		char reference[1024];
		while (s_trace_mismatch.empty() && std::fgets(reference, sizeof(reference), s_trace_reference))
		{
			if (reference[0] != ' ')
			{
				reference[std::strcspn(reference, "\r\n")] = 0;
				s_trace_mismatch = fmt::format("this run stopped after event test {}; the reference run went on: \"{}\"",
					s_stats.event_tests, reference);
			}
		}
		std::fclose(s_trace_reference);
		s_trace_reference = nullptr;
	}
}

// ps2n/ops_fpu.h
uint64_t ps2n::ee::ops::fpu::console_followed[2] = {0, 0};

void ps2n::ee::MarkHot()
{
	AgeHotTimes();
	s_hot_epoch++;
	s_hot_starts.clear();
	s_hot_cycle = cpuRegs.cycle;
	s_hot_interpreted = s_stats.interpreted;
}

namespace
{
// Where compiled code needs a place of its own to go on at after `block`, to
// carry it out (CompiledCodeCanRun): where it was cut short, and after a load
// it ends with. Compiled code of an image runs the block only where that image
// has those places, which it has where the blocks that begin there are compiled
// with it. How many, at most two.
int PlacesAfter(const Block& block, u32 after[2])
{
	int count = 0;
	if (block.flags & blocks::kCutShort)
		after[count++] = block.nominal_end;
	for (const Step& step : block.steps)
	{
		if ((step.info & blocks::kEndsBlock) && ps2n::r5900::isNarrowLoad(step.insn) && count < 2 && (count == 0 || after[0] != step.insn.addr + 4))
			after[count++] = step.insn.addr + 4;
	}
	return count;
}

// `block` and, after it, every block compiled code needs a place of its own in
// to carry `block` out (PlacesAfter). Added to `given`, each once in a taking
// (Block::hot_taking). False where one of them is not formed, or they go on
// too long: `block` cannot be compiled by itself then, and is left for the
// compile of all the code it is of.
bool WithWhatFollows(Block& block, std::vector<Block*>& given, int depth)
{
	if (block.hot_taking == s_hot_taking)
		return true;
	block.hot_taking = s_hot_taking;
	given.push_back(&block);
	u32 after[2];
	const int count = PlacesAfter(block, after);
	for (int i = 0; i < count; i++)
	{
		Block* const next = blocks::Find(after[i]);
		// (After one that is in no overlay of blocks, kNotAlone: nor can this
		// one be compiled by itself, then or later.)
		if (next && next->start == after[i] && (next->flags & blocks::kNotAlone))
		{
			block.flags |= blocks::kNotAlone;
			return false;
		}
		if (!next || next->start != after[i] || depth >= kMostFollowing || !WithWhatFollows(*next, given, depth + 1))
			return false;
	}
	return true;
}
} // namespace

namespace
{
// Whether `block` can be compiled by itself: what compiled code needs a place
// in after it, and after that, is formed (as WithWhatFollows() finds it,
// nothing taken). `seen`: those looked at already, each once.
bool FollowersFormed(const Block& block, std::vector<const Block*>& seen, int depth)
{
	if (std::find(seen.begin(), seen.end(), &block) != seen.end())
		return true;
	// (One memory gave no plain word of is in no overlay of blocks.)
	if (block.flags & blocks::kNotAlone)
		return false;
	seen.push_back(&block);
	u32 after[2];
	const int count = PlacesAfter(block, after);
	for (int i = 0; i < count; i++)
	{
		const Block* const next = blocks::Find(after[i]);
		if (!next || next->start != after[i] || depth >= kMostFollowing || !FollowersFormed(*next, seen, depth + 1))
			return false;
	}
	return true;
}
} // namespace

ps2n::ee::Hot ps2n::ee::TakeHot(double share, uint32_t most, double worth)
{
	static std::vector<Block*> s_blocks;
	static std::vector<ps2n::hot::Count> s_counts;
	static std::vector<const Block*> s_seen;
	s_blocks.clear();
	s_counts.clear();
	Hot hot;
	// (The machine began anew since the counts did: so do they.)
	if (cpuRegs.cycle < s_hot_cycle)
	{
		MarkHot();
		return hot;
	}
	hot.all = s_stats.interpreted - s_hot_interpreted;
	const u64 cycles = cpuRegs.cycle - s_hot_cycle;
	hot.cycles = cycles;
	u64 listed = 0;
	for (const u32 start : s_hot_starts)
	{
		// (One thrown away since, or compiled by other means, is not for this.)
		Block* const block = blocks::Find(start);
		if (!block || block->start != start || block->hot_epoch != s_hot_epoch || block->hot_listed != s_hot_epoch ||
			(block->flags & (blocks::kNewCode | blocks::kGivenHot | blocks::kNotAlone)) != blocks::kNewCode ||
			(block->body != kBodyNone && block->body != kBodyUnknown))
			continue;
		// (Nor one that would not be given: where it begins was given too often,
		// or it was cut short and what follows it is not formed. It takes no
		// part of what a compile may be given, and none of what makes a compile
		// worth it. What follows a load that ends a block is looked for only
		// once the block is chosen, WithWhatFollows(): that asks every step of
		// a block, and thousands are listed where a level begins.)
		if (s_hot_times[(block->start >> 2) & 0xFFFFu] >= kMostTimesGiven)
			continue;
		if (block->flags & blocks::kCutShort)
		{
			s_seen.clear();
			if (!FollowersFormed(*block, s_seen, 0))
				continue;
		}
		s_blocks.push_back(block);
		s_counts.push_back({block->hot_ran, block->size});
		listed += block->hot_ran;
	}
	// (Too little of the EE's work for a compile: an instruction for a cycle.)
	if (listed != 0 && static_cast<double>(listed) >= worth * static_cast<double>(cycles))
	{
		static std::vector<Block*> s_given;
		static std::vector<Block*> s_chosen;
		std::vector<Block*>& given = s_given;
		given.clear();
		s_chosen.clear();
		// (0 is no taking's: a block formed since has it.)
		if (++s_hot_taking == 0)
			s_hot_taking = 1;
		for (const u32 i : ps2n::hot::Choose(s_counts, hot.all, share, most))
		{
			Block& block = *s_blocks[i];
			if (block.hot_taking == s_hot_taking)
			{
				hot.ran += block.hot_ran; // given with one before it, which it follows
				continue;
			}
			if (s_hot_times[(block.start >> 2) & 0xFFFFu] >= kMostTimesGiven)
				continue;
			const size_t before = given.size();
			if (!WithWhatFollows(block, given, 0))
			{
				for (size_t k = before; k < given.size(); k++)
					given[k]->hot_taking = 0;
				given.resize(before);
				continue;
			}
			s_chosen.push_back(&block);
			hot.ran += block.hot_ran;
		}
		// The overlay of them. One of which memory gave no plain word is not in
		// it, and then neither may one be that needs a place after it in such a
		// block: its compiled code could not be entered (CompiledCodeCanRun).
		// Those are the compile of all the code's, and not listed again
		// (kNotAlone); the overlay is made of what is left.
		std::vector<std::pair<u32, u32>> ranges;
		for (;;)
		{
			ranges.clear();
			ranges.reserve(given.size());
			for (const Block* const block : given)
				ranges.push_back({block->start, std::max(block->nominal_end, block->start + block->size * 4)});
			hot.overlay = overlays::OfBlocks(std::move(ranges));
			if (hot.overlay.entries.size() == given.size())
				break;
			for (bool more = true; more;)
			{
				more = false;
				for (Block* const block : given)
				{
					if (block->flags & blocks::kNotAlone)
						continue;
					bool out = !std::binary_search(hot.overlay.entries.begin(), hot.overlay.entries.end(), block->start);
					u32 after[2];
					const int count = out ? 0 : PlacesAfter(*block, after);
					for (int i = 0; i < count; i++)
					{
						const Block* const next = blocks::Find(after[i]);
						out = out || !next || next->start != after[i] || (next->flags & blocks::kNotAlone);
					}
					if (out)
					{
						block->flags |= blocks::kNotAlone;
						more = true;
					}
				}
			}
			std::erase_if(given, [](const Block* block) { return (block->flags & blocks::kNotAlone) != 0; });
		}
		for (Block* const block : given)
		{
			block->flags |= blocks::kGivenHot;
			s_hot_given.push_back(block->start);
			hot.blocks.push_back(block->start);
			hot.instructions += block->size;
		}
		// (Counted as given where it is, and as part of what the taking holds.)
		for (const Block* const block : s_chosen)
		{
			u8& times = s_hot_times[(block->start >> 2) & 0xFFFFu];
			if (!(block->flags & blocks::kGivenHot))
				hot.ran -= std::min(hot.ran, block->hot_ran);
			else if (times < 0xFF)
				times++;
		}
	}
	// What is left shows in the counts from here.
	MarkHot();
	return hot;
}

void ps2n::ee::GiveBackHot(const std::vector<uint32_t>& starts)
{
	for (const u32 start : starts)
	{
		Block* const block = blocks::Find(start);
		if (block && block->start == start)
			block->flags &= ~blocks::kGivenHot;
	}
}

const ps2n::ee::Stats& ps2n::ee::GetStats()
{
	// What compiled code counted itself (askAbout()) since the last time.
	static u64 s_checked_runs_counted = 0;
	const u64 checked = checkedRuns - s_checked_runs_counted;
	s_checked_runs_counted = checkedRuns;
	s_stats.blocks_compiled += checked;
	s_stats.blocks_compiled_known += checked;
	s_stats.checked_runs += checked;

	s_stats.interpreted_cycles = s_interpreted_eighths / 8;
	s_stats.interpreted_cycles_in_image = s_interpreted_eighths_in_image / 8;
	s_stats.console_followed_abs_neg = ops::fpu::console_followed[0];
	s_stats.console_followed_max_min = ops::fpu::console_followed[1];
	std::fill(std::begin(s_stats.bios_block_starts), std::end(s_stats.bios_block_starts), 0);
	for (const u32 pc : s_bios_starts)
	{
		const u8 place = BiosPlaceOf(pc);
		if (place < kBiosPlaces)
			s_stats.bios_block_starts[place]++;
	}
	return s_stats;
}

std::vector<uint32_t> ps2n::ee::GetBiosBlockStarts()
{
	std::vector<uint32_t> starts(s_bios_starts.begin(), s_bios_starts.end());
	std::sort(starts.begin(), starts.end());
	return starts;
}

const std::vector<ps2n::ee::BiosFileCheck>& ps2n::ee::GetBiosFilesAtEntry()
{
	return s_bios_at_entry;
}

std::vector<ps2n::ee::BiosFileCheck> ps2n::ee::CompareBiosFiles()
{
	return CompareBiosFilesNow();
}

namespace
{
	// The addresses in `image`'s code at which a block had to be interpreted,
	// sorted.
	std::vector<uint32_t> MissingIn(const ImageInfo* image)
	{
		std::vector<uint32_t> entries;
		const auto it = image ? s_missing.find(image) : s_missing.end();
		if (it == s_missing.end())
			return entries;
		for (size_t i = 0; i < it->second.size(); i++)
		{
			for (u64 bits = it->second[i]; bits; bits &= bits - 1)
			{
				u32 bit = 0;
				for (u64 b = bits; !(b & 1); b >>= 1)
					bit++;
				entries.push_back(image->text_start + static_cast<u32>(i * 64 + bit) * 4);
			}
		}
		return entries;
	}
} // namespace

std::vector<uint32_t> ps2n::ee::GetMissingEntries()
{
	return MissingIn(s_image);
}

std::vector<ps2n::ee::LoadedProgram> ps2n::ee::GetLoadedPrograms()
{
	std::vector<LoadedProgram> programs;
	for (const ImageInfo* image : s_loaded)
	{
		const auto uses = s_loaded_uses.find(image);
		programs.push_back({image, uses == s_loaded_uses.end() ? 0 : uses->second, MissingIn(image)});
	}
	return programs;
}

const std::vector<ps2n::ee::CapturedCode>& ps2n::ee::GetCapturedCode()
{
	return s_captured;
}

std::vector<ps2n::ee::FunctionRan> ps2n::ee::GetFunctionsRan()
{
	return s_ran_order;
}

std::vector<ps2n::ee::Handover> ps2n::ee::GetHandovers()
{
	std::vector<Handover> handovers;
	for (const auto& [pc, count] : s_left_at)
		handovers.push_back({pc, count, false});
	for (const auto& [pc, count] : s_interpreted_at)
		handovers.push_back({pc, count, true});
	std::sort(handovers.begin(), handovers.end(), [](const Handover& a, const Handover& b) {
		return a.count != b.count ? a.count > b.count : a.pc < b.pc;
	});
	return handovers;
}

bool ps2n::ee::ExecuteOwn(uint32_t code, uint32_t pc)
{
	const Insn in(code, pc);
	// A VU0 instruction as in a block of that one instruction, at whose end
	// its flags reach both flag registers.
	if (in.opcode() == 022 && in.rs() >= 020)
		return ExecuteVu0(in, ps2n::ee::vu0::kStatus | ps2n::ee::vu0::kMac);
	return ::ExecuteOwn(in);
}

// ---- for compiled code -----------------------------------------------------------

uint32_t ps2n::ee::blockExit = 0;

namespace
{
	// A block handed to the interpreter by a label. RunRecBlock still does
	// the manual page check and can throw the block away, even on a cache hit.
	[[gnu::noinline]] u32 InterpretAtLabel(Block& block, u64& count)
	{
		s_stats.blocks_interpreted_at_labels++;
		count++;
		if (const u32 i = (block.start >> 2) & (kCacheSize - 1); s_cache[i].pc == block.start)
			s_cache_interprets[i] = true;
		RunRecBlock(block);
		return MustUnwind() ? kUnwind : cpuRegs.pc;
	}

	// What blockStart() answered a label before, while the block and the
	// images in use stay the same (Block::told, Block::passed).
	enum class Before : u8
	{
		Unknown, // nothing: it is looked into (BlockStartAsked)
		Runs, // the label's own code runs the block; `answer` is what it needs
		Interpreted, // no image held its words; `answer` is where to go next
		Passed, // `other` runs it
	};

	__fi Before AnsweredBefore(const ImageInfo& image, u32 addr, u32 body, u32* answer, StaticFn* other)
	{
		Block* const block = blocks::Find(addr);
		if (!block || !s_dispatching || block->start != addr) [[unlikely]]
			return Before::Unknown;
		if (const blocks::Told& told = block->told; told.image == &image && told.body == body && told.images == s_images_epoch) [[likely]]
		{
			cpuRegs.pc = addr;
			if (told.other)
			{
				*answer = InterpretAtLabel(*block, *static_cast<u64*>(told.other));
				return Before::Interpreted;
			}
			// What is left to do is what the recompiler's code for it does at
			// every execution, for a block of a page that is not write-protected.
			const u32 kept = told.answer;
			if ((block->flags & blocks::kManual) && !blocks::EnterManual(*block)) [[unlikely]]
				return Before::Unknown; // thrown away: its words changed, or its page is protected again
			*answer = kept;
			s_stats.blocks_compiled++;
			s_stats.blocks_compiled_known++;
			return Before::Runs;
		}
		if (blocks::Told& passed = block->passed; passed.image == &image && passed.body == body && passed.images == s_images_epoch &&
			(++passed.count & 0xFFF)) [[likely]]
		{
			// (Looked into again now and then: by then this image may be the one to
			// run it.)
			cpuRegs.pc = addr;
			(passed.answer ? s_stats.redirected : s_stats.redirected_versions)++;
			*other = reinterpret_cast<StaticFn>(passed.other);
			return Before::Passed;
		}
		return Before::Unknown;
	}

	// `other` carried out at `addr`, in the place of the label that asked. A
	// compiled function keeps no registers for its caller (PS2N_CC), so what calls
	// one saves them all: in a function of its own, so that this frame is all the
	// runtime leaves on the stack each time. A loop whose blocks two images hold
	// between them comes through here at every turn, from inside the turn before.
	[[gnu::noinline]] u32 PassOn(StaticFn other, u32 addr)
	{
		return other(addr);
	}
	[[gnu::noinline]] u32 PassOnAsked(StaticFn other, u32 addr)
	{
		ps2n::ee::blockExit = other(addr);
		return 0;
	}

	[[gnu::noinline]] u32 BlockStartAsked(const ImageInfo& image, u32 addr, u32 body, u32* out);
	[[gnu::noinline]] u32 BlockAskAsked(const ImageInfo& image, u32 pc)
	{
		u32 block = 0;
		const u32 next = BlockStartAsked(image, pc, kBodyFunction, &block);
		if (block == 0)
			ps2n::ee::blockExit = next;
		return block;
	}
} // namespace

uint32_t ps2n::ee::blockAsk(const ImageInfo& image, uint32_t pc)
{
	u32 answer;
	StaticFn other;
	switch (AnsweredBefore(image, pc, kBodyFunction, &answer, &other))
	{
		case Before::Runs: return answer;
		case Before::Interpreted: blockExit = answer; return 0;
		case Before::Passed: return PassOnAsked(other, pc);
		default: return BlockAskAsked(image, pc);
	}
}

ps2n::ee::Checked ps2n::ee::checkedRecords[ps2n::ee::kCheckedLimit];
uint64_t ps2n::ee::checkedRuns = 0;

namespace
{
	// What follows when a record no longer holds, out of checkedAnswer()'s
	// way so that it needs no frame of its own: the block thrown away, as
	// PCSX2's code for it throws it away, and what is formed there now asked
	// about.
	[[gnu::noinline]] u32 CheckedChanged(Checked& c)
	{
		blocks::DiscardManual(*static_cast<Block*>(c.block));
		return ps2n::ee::blockAsk(*c.image, c.pc);
	}
	[[gnu::noinline]] u32 CheckedPageProtected(Checked& c)
	{
		blocks::ResetManualPage(*static_cast<Block*>(c.block));
		return ps2n::ee::blockAsk(*c.image, c.pc);
	}
} // namespace

uint32_t ps2n::ee::checkedChanged(uint32_t id)
{
	return CheckedChanged(s_checked[id]);
}

uint32_t ps2n::ee::checkedPageProtected(uint32_t id)
{
	return CheckedPageProtected(s_checked[id]);
}

// What a module compiled before askAbout() compared the words itself calls
// (2026-11-20).
uint32_t ps2n::ee::checkedAnswer(uint32_t id)
{
	Checked& c = s_checked[id];

	// As blocks::EnterManual() does: the words, against what the block was
	// formed from; then the execution counted.
	for (u32 i = 0; i < c.count; i++)
	{
		u32 word;
		std::memcpy(&word, c.memory + i * 4, 4);
		if (word != c.words[i]) [[unlikely]]
			return CheckedChanged(c);
	}
	if (c.page)
	{
		const u32 sum = static_cast<u32>(*c.page) + c.size;
		*c.page = static_cast<u16>(sum);
		if (sum > 0xFFFFu) [[unlikely]]
			return CheckedPageProtected(c);
	}
	s_stats.blocks_compiled++;
	s_stats.blocks_compiled_known++;
	s_stats.checked_runs++;
	return c.answer;
}

uint32_t ps2n::ee::blockStart(const ImageInfo& image, uint32_t addr, uint32_t body, uint32_t* out)
{
	if (body != kBodyFunction)
		s_stats.variant_asks++;
	u32 answer;
	StaticFn other;
	switch (AnsweredBefore(image, addr, body, &answer, &other))
	{
		case Before::Runs: *out = answer; return addr;
		case Before::Interpreted: *out = 0; return answer;
		case Before::Passed: *out = 0; return PassOn(other, addr);
		default: return BlockStartAsked(image, addr, body, out);
	}
}

namespace
{
// blockStart() where nothing is known of the block, or no longer. (Kept out of
// it with all it calls: what is asked again and again needs no such frame.)
u32 BlockStartAsked(const ImageInfo& image, u32 addr, u32 body, u32* out)
{
	*out = 0;

	// The leader's place among the image's, which compiled code does not
	// name (ADR 0074), and its function's, whose table holds what compiled
	// code is told of the block.
	const s32 leader = LeaderIndex(image, addr);
	if (leader < 0) [[unlikely]]
		NotALeader(image, addr);
	const u32 index = static_cast<u32>(leader);

	for (;;)
	{
		cpuRegs.pc = addr;

		// Only the images in use are ever dispatched to: the BIOS's, and the
		// executable's in memory.
		if (!InUseImage(&image) || !s_dispatching) [[unlikely]]
			return kUnwind;

		Block* block = blocks::Find(addr);
		if (!block)
		{
			block = FormRecBlock(addr);
			// Forming it may have been what started another executable.
			if (!InUseImage(&image) || !s_dispatching)
				return kUnwind;
		}

		// What the block's words are was decided against an image no longer in
		// use: decided again.
		if (block->body != kBodyUnknown && block->owner && block->owner != &image &&
			!InUseImage(static_cast<const ImageInfo*>(block->owner))) [[unlikely]]
			block->body = kBodyUnknown;
		// Nobody's, before images were put in use beside those there were.
		if (block->body == kBodyNone && block->looked != s_additions) [[unlikely]]
			block->body = kBodyUnknown;

		// Two images of code the program loaded may hold the same block, what is
		// the same in two of a game's levels: the one whose code was found to be
		// in memory later runs it, where its own label asks, so that what runs
		// stays in one image.
		if (block->body != kBodyUnknown && block->body != kBodyNone && block->owner != &image && block->start == addr &&
			image.kind == ps2n::ee::kImageOutside &&
			StandingOf(&image) > StandingOf(static_cast<const ImageInfo*>(block->owner)) &&
			IdentifyBody(image, *block, index) == kBodyFunction)
		{
			block->body = kBodyFunction;
			block->owner = &image;
		}

		if (block->body == kBodyUnknown)
		{
			const Holder holder = block->start == addr ? Identify(image, *block, index) : Holder{&image, kBodyNone};
			block->body = holder.body;
			block->owner = holder.image;
			block->looked = s_additions;
			s_stats.blocks_checked++;
			if (block->start == addr && holder.body == kBodyNone)
			{
				// Memory holds code nothing was compiled from: kept for the
				// recompiler. In a function's place of an executable the program
				// loaded itself, or of the BIOS's, the function's words; any
				// other, as the interpreter carries it out (RunRecBlock).
				s_stats.blocks_unknown++;
				const ImageInfo* const place = image.kind == ps2n::ee::kImageExecutable ? LoadedAt(addr) : &image;
				if (place && place->kind != ps2n::ee::kImageOutside)
				{
					if (const FunctionInfo* f = FunctionOf(*place, addr))
						CaptureCode(*place, *f);
				}
				RecordMissing(addr);
			}
			else if (holder.body != kBodyFunction && holder.image == s_image)
			{
				// Compiled only as a version of the executable's function in whose
				// place it is: kept as what it is.
				NoteOverlay(*block, false);
			}
			else if (holder.body != kBodyNone && holder.image->kind == ps2n::ee::kImageOutside && !(holder.image->settings & ps2n::ee::kTogether) &&
					 !InBiosFile(addr) && !HeldByLoaded(addr))
			{
				// Compiled from a capture of single blocks, as they were kept before
				// docs/adr/0091, where two images may hold a loop between them:
				// kept with the code it was in memory with.
				NoteOverlay(*block, false);
			}
		}

		const ImageInfo& holder = block->owner ? *static_cast<const ImageInfo*>(block->owner) : image;
		if (block->body != kBodyNone && CompiledCodeCanRun(holder, *block))
		{
			if (&holder != &image || block->body != body)
			{
				// Other compiled code is in this function's place: its variant
				// when the function itself was entered, or the reverse; or
				// another image's version of code run outside the executable.
				// That runs; its own label will ask here again.
				const FunctionInfo& f = *FunctionOf(holder, addr);
				const StaticFn other = (block->body == kBodyFunction) ? f.fn : holder.variants[f.first_variant + block->body - 1].fn;
				// Kept, so that this label does not look the block up again for
				// as long as the block is there.
				block->passed = {&image, s_images_epoch, body, &holder == &image, reinterpret_cast<void*>(other)};
				if (&holder != &image)
				{
					// And the dispatcher, and compiled code where it goes there
					// through a register, enter the other image here from now on.
					s_stats.redirected_versions++;
					const s32 entry = FindEntry(holder, addr);
					CacheEntry& e = s_cache[(addr >> 2) & (kCacheSize - 1)];
					if (entry >= 0 && e.pc == addr)
						e = {addr, entry, &holder};
					ps2n::ee::CallSite& site = ps2n::ee::callSites[(addr >> 2) & (ps2n::ee::kCallSites - 1)];
					if (entry >= 0 && site.pc == addr)
						site.fn = f.fn;
				}
				else
				{
					s_stats.redirected++;
				}
				return PassOn(other, addr);
			}

			// The program loader's blocks PCSX2 hooks for fast boot: its
			// recompiler calls the hook at the block's start, at every
			// execution, and then runs the block's code.
			if (block->flags & (blocks::kHookMain | blocks::kHookExec)) [[unlikely]]
			{
				s_stats.hooked_block_runs++;
				if (block->flags & blocks::kHookMain)
					eeloadHook();
				if (block->flags & blocks::kHookExec)
					eeloadHook2();
			}

			// A block in a page that is not write-protected checks itself at
			// every execution, and is formed anew when it has changed.
			if ((block->flags & blocks::kManual) && !blocks::EnterManual(*block))
				continue;

			*out = PackBlock(*block);
			const bool hooked = (block->flags & (blocks::kHookMain | blocks::kHookExec)) != 0;
			const bool manual = (block->flags & blocks::kManual) != 0;
			const bool in_table = body == kBodyFunction && !hooked && *out >= ps2n::ee::kCheckedLimit;
			u32 checked = 0;
			const FunctionInfo& own = *FunctionOf(image, addr);
			u32* const place = &own.blocks[index - own.first_leader];
			// One place at a time knows a block: the one zeroed when it is
			// thrown away. Another that knew it (of an image over the same
			// addresses, used before) asks again.
			if (in_table && block->cache && block->cache != place)
				*block->cache = 0;
			if (in_table && !manual)
			{
				// From now on the function's label need not ask, until the
				// block is thrown away.
				*place = *out;
				block->cache = place;
			}
			else if (in_table && block->host && (checked = NewChecked()) != 0)
			{
				// From now on the function's label compares the block's words
				// itself, until the block is thrown away.
				s_checked[checked] = {block->host, block->words.data(), static_cast<u32>(block->words.size()),
					static_cast<u32>(block->words.size()) & 0xFFFFu, blocks::ManualCount(*block), *out, addr, &image, place, block};
				*place = checked;
				block->cache = place;
			}
			else if (!hooked)
			{
				// Its label asks every time: the answer is kept with the block,
				// for as long as it is there.
				block->told = {&image, s_images_epoch, body, *out, nullptr};
			}
			MarkRan(image, addr);
			s_stats.blocks_compiled++;
			return addr;
		}

		// Not one compiled code can carry out: the interpreter does. (A
		// timeout loop is not run by anything, nor is sceMpegIsEnd with the MPEG
		// skip game fix, which RunRecBlock counts.)
		if (block->flags & blocks::kTimeoutLoop)
		{
			s_stats.timeout_loop_entries++;
		}
		else if (!(block->flags & blocks::kMpegSkip))
		{
			// A level may put new code at an old label millions of times
			// over. Remember a miss only when no image holds these words,
			// never when the code was unsuitable for some other reason.
			// The map never erases a count; rehashing keeps its address.
			u64& count = s_interpreted_at[addr];
			if (block->body == kBodyNone && block->start == addr && !s_reference)
				block->told = {&image, s_images_epoch, body, 0, &count};
			return InterpretAtLabel(*block, count);
		}
		RunRecBlock(*block);
		return MustUnwind() ? kUnwind : cpuRegs.pc;
	}
}
} // namespace

namespace
{
	// A system call of compiled code has raised its exception: cpuRegs.pc is the
	// kernel's handler. Returning that PC, as before, makes every compiled frame
	// return, and after the kernel's ERET the dispatcher enters the program again
	// at the instruction after the call, and again at each place one of those
	// frames would have gone on at, each time taking from the core the registers
	// its code holds. A program that makes a system call every few hundred
	// cycles spends more on that than on the calls (docs/adr/0109: Dog's Life,
	// 19,000 a frame). So the handler is run from here, as a call is: the
	// kernel's code is entered as the dispatcher would enter it, for as long as
	// the PC it comes back with is in the kernel's segment; and where that PC is
	// the instruction after the call, compiled code goes on there in place.
	// Anything else (the kernel went on in another thread, or to a handler of the
	// program's) is a PC nobody here waits for, and travels up as it did.
	// Nothing of the run changes by it: the same blocks at the same times, the
	// same event tests. No frame holds a register of the program's across it.
	bool s_syscalls_in_place = true;

	__fi bool InKernelSegment(u32 pc)
	{
		return pc >= 0x80000000u && pc < 0xA0000000u;
	}

	u32 RunKernelHere(u32 after)
	{
		u32 at = cpuRegs.pc;
		// The few calls the core answers itself raise no exception: there is no
		// handler to run, and compiled code goes on.
		if (at == after)
			return at;
		s_stats.syscalls_in_place++;
		while (at != after && InKernelSegment(at))
		{
			at = ps2n::ee::dispatch(at);
			if (at == ps2n::ee::kUnwind)
				return ps2n::ee::kUnwind;
		}
		if (at == after)
			s_stats.syscalls_in_place_back++;
		return at;
	}
} // namespace

uint32_t ps2n::ee::eventTest(uint32_t next)
{
	if (s_none_due) [[unlikely]]
	{
		s_none_due = false;
		return next;
	}
	cpuRegs.pc = next;
	RunEventTest();
	return MustUnwind() ? kUnwind : cpuRegs.pc;
}

uint32_t ps2n::ee::systemInstruction(uint32_t pc, uint32_t code, uint32_t eighths)
{
	const Insn in(code, pc);

	// recBranchCall: ERET, EI and the traps are followed by an event test
	// whatever the time. BREAK (recBREAK) is not.
	if (ps2n::r5900::forcesEventTest(in))
		cpuRegs.nextEventCycle = cpuRegs.cycle;

	// The core's function reads the instruction word and the PC. ERET and EI
	// are nearly all of them (a program has an ERET for each of its system
	// calls and interrupts): the core's function for each is called as PCSX2's
	// recompiler calls it, without the walk of the core's tables to it.
	cpuRegs.code = code;
	cpuRegs.pc = pc + 4;
	cpuRegs.branch = 0;
	if (in.op == ps2n::r5900::Op::ERET)
		R5900::Interpreter::OpcodeImpl::COP0::ERET();
	else if (in.op == ps2n::r5900::Op::EI)
		R5900::Interpreter::OpcodeImpl::COP0::EI();
	else
		R5900::GetInstruction(code).interpret();

	EndRecBlock(eighths, true);
	return MustUnwind() ? kUnwind : cpuRegs.pc;
}

uint32_t ps2n::ee::syscallInstruction(uint32_t pc, uint32_t code, uint32_t start, uint32_t eighths)
{
	const StepRef ref = FindStep(start, pc);
	if (ref.index < 0) [[unlikely]]
		NoSuchStep(start, pc);

	if (ref.block->steps[ref.index].info & blocks::kSkippedSyscall)
	{
		// recSYSCALL: a FlushCache call is not made. Its block is cut short
		// after it, as RunRecSteps() ends one.
		s_stats.syscalls_skipped++;
		cpuRegs.pc = pc + 4;
		EndRecBlock(eighths + ps2n::r5900::kSkippedSyscallEighths, ref.block->size > 6);
		return MustUnwind() ? kUnwind : cpuRegs.pc;
	}

	CountSyscall();
	cpuRegs.code = code;
	cpuRegs.pc = pc + 4;
	cpuRegs.branch = 0;
	R5900::Interpreter::OpcodeImpl::SYSCALL();

	EndRecBlock(eighths, true);
	if (MustUnwind())
		return kUnwind;
	return s_syscalls_in_place ? RunKernelHere(pc + 4) : cpuRegs.pc;
}

void ps2n::ee::SetSyscallsInPlace(bool on)
{
	s_syscalls_in_place = on;
}

// The step compiled code asked for the last time at each of so many places,
// so that a COP2 instruction that comes round again in the same block finds
// its step without looking the block up. An answer holds for as long as no
// block has been formed or thrown away since. Compiled code reads the copy of
// the step's info (PS2N_VU0); a step's info changes afterwards only in a
// load or store whose fault throws its block away (FastmemFault), which
// counts the epoch up. The epoch starts at zero, which is never the blocks'
// own: they begin at one.
ps2n::ee::Cop2Site ps2n::ee::cop2Sites[ps2n::ee::kCop2Sites];

static_assert(ps2n::ee::kStepFlush == blocks::kFlush && ps2n::ee::kStepCop2Sync == blocks::kCop2Sync &&
			  ps2n::ee::kStepCop2Finish == blocks::kCop2Finish && ps2n::ee::kStepCop2Status == blocks::kCop2Status &&
			  ps2n::ee::kStepCop2Mac == blocks::kCop2Mac);

namespace
{
	// A program feeding a running VU0 can reach the same transfers billions of
	// times. Keep the two register addresses with the step, so the common
	// moves need no opcode dispatch or decoding of operands. Only the addresses
	// are kept: the micro program can change the value up to the move itself.
	// The separate array keeps Cop2Site as compiled code knows it.
	struct Cop2Move
	{
		const void* from;
		void* to;
		ps2n::ee::Cop2Kind kind;
		bool interlocked; // an earlier instruction interlocked this block
	};
	Cop2Move s_cop2_moves[ps2n::ee::kCop2Sites];

	Cop2Move MoveOf(const Step& step)
	{
		using namespace ps2n::ee;
		const Insn& in = step.insn;
		// Only plain transfers that add cycles and sync. An interlock on the
		// transfer itself, a finish, the control registers and all memory
		// accesses still go through CarryOutCop2.
		constexpr u32 sync = blocks::kFlush | blocks::kCop2Sync;
		if ((step.info & (sync | blocks::kCop2Finish)) != sync || in.interlock())
			return {};
		const bool interlocked = (step.info & blocks::kCop2Interlocked) != 0;
		const u32 rt = in.rt(), fs = in.rd();
		if (in.op == Op::QMFC2 && rt)
			return {&VU0.VF[fs], &cpuRegs.GPR.r[rt], kCop2Qmfc2, interlocked};
		if (in.op == Op::QMTC2 && fs)
			return {&cpuRegs.GPR.r[rt], &VU0.VF[fs], kCop2Qmtc2, interlocked};
		if (in.op == Op::CTC2 && fs && fs < REG_STATUS_FLAG)
			return {&cpuRegs.GPR.r[rt].US[0], &VU0.VI[fs].US[0], kCop2Ctc2, interlocked};
		return {};
	}

	[[gnu::noinline]] Step& FindCop2Step(u32 start, u32 pc, size_t index)
	{
		const StepRef ref = FindStep(start, pc);
		if (ref.index < 0) [[unlikely]]
			NoSuchStep(start, pc);
		Step& step = ref.block->steps[ref.index];
		s_cop2_moves[index] = MoveOf(step);
		ps2n::ee::cop2Sites[index] = {pc, start, blocks::epoch, &step, step.info};
		return step;
	}

	__fi Step& StepAt(u32 start, u32 pc, size_t index)
	{
		const ps2n::ee::Cop2Site& site = ps2n::ee::cop2Sites[index];
		if (site.pc == pc && site.start == start && site.epoch == blocks::epoch) [[likely]]
			return *static_cast<Step*>(site.step);
		return FindCop2Step(start, pc, index);
	}
} // namespace

uint32_t ps2n::ee::cop2InfoSlow(uint32_t pc, uint32_t start)
{
	return StepAt(start, pc, (pc >> 2) & (kCop2Sites - 1)).info;
}


int32_t ps2n::ee::cycleRate = 0;
uint32_t ps2n::ee::cycleTable[kCycleTable];
uint32_t ps2n::ee::remainderMask = 7;

namespace
{
	// The default rate's, before anything runs (the self-test counts by it
	// too, without a reset).
	struct CycleTableAtStart
	{
		CycleTableAtStart() { MakeCycleTable(); }
	} s_cycle_table_at_start;
} // namespace

uint32_t ps2n::ee::scaledBlockCycles(uint32_t eighths)
{
	// scaleblockcycles_calculation(), pcsx2/x86/ix86-32/iR5900.cpp, as it is
	// written there: a block of five cycles or fewer (40 eighths) counts as at
	// the default rate; 1 divides the cycles by 1.3 in single precision, 2 and
	// 3 shift the eighths by 4 and 5, -1 to -3 multiply them by 5 to 9 32nds.
	const int32_t rate = cycleRate;
	uint32_t cycles;
	if (rate == 0 || eighths <= 40 || rate < -99 || rate > 3)
		cycles = eighths >> 3;
	else if (rate > 1)
		cycles = eighths >> (2 + rate);
	else if (rate == 1)
		cycles = static_cast<uint32_t>(static_cast<float>(eighths >> 3) / 1.3f);
	else if (rate == -1)
		cycles = (eighths <= 80 || eighths > 168 ? 5u : 7u) * eighths / 32;
	else
		cycles = (static_cast<uint32_t>(5 + (-2 * (rate + 1))) * eighths) >> 5;
	return cycles < 1 ? 1 : cycles;
}

namespace
{
	// cop2Instruction() for one kind of instruction, as RunRecStep() does it;
	// the instruction's own count is in `eighths`. A program that exchanges
	// data with a running micro program has thousands of transfers a frame
	// come here: which one it is is asked once.
	template <ps2n::ee::Cop2Kind kind>
	__fi u32 CarryOutCop2(Step& step, u32 eighths)
	{
		using namespace ps2n::ee;
		const Insn& in = step.insn;
		s_stats.cop2_runtime[kind]++;
		if (VU0.VI[REG_VPU_STAT].UL & 1)
			s_stats.cop2_runtime_vu0_running[kind]++;

		if (step.info & blocks::kFlush)
		{
			cpuRegs.cycle += blockCycles(eighths);
			eighths = blockRemainder(eighths);
		}
		if (step.info & (blocks::kCop2Sync | blocks::kCop2Finish))
		{
			constexpr bool gives = kind == kCop2Qmtc2 || kind == kCop2Ctc2;
			if constexpr (kind == kCop2Other)
				Cop2Prologue(step);
			else
				Cop2Prologue(step, gives || kind == kCop2Qmfc2 || kind == kCop2Cfc2, gives);
		}

		if constexpr (kind == kCop2Qmfc2)
			ops::QMFC2(in.rt(), in.rd());
		else if constexpr (kind == kCop2Cfc2)
			ops::CFC2(in.rt(), in.rd());
		else if constexpr (kind == kCop2Qmtc2)
			ops::QMTC2(in.rt(), in.rd());
		else if constexpr (kind == kCop2Ctc2)
			ops::CTC2(in.rt(), in.rd());
		else
		{
			if ((step.info & blocks::kFastmem) && EmuConfig.Cpu.Recompiler.EnableFastmem &&
				notPlainMemory(cpuRegs.GPR.r[in.rs()].UL[0] + static_cast<u32>(in.simm())))
			{
				FastmemFault(step);
			}
			Cop2Operation(step);
		}
		return eighths;
	}
} // namespace

uint32_t ps2n::ee::cop2Instruction(uint32_t pc, uint32_t start, uint32_t eighths)
{
	const size_t index = (pc >> 2) & (kCop2Sites - 1);
	Step& step = StepAt(start, pc, index);
	const Cop2Move move = s_cop2_moves[index];
	if (move.from)
	{
		s_stats.cop2_runtime[move.kind]++;
		cpuRegs.cycle += blockCycles(eighths);
		eighths = blockRemainder(eighths);
		if (VU0.VI[REG_VPU_STAT].UL & 1)
		{
			s_stats.cop2_runtime_vu0_running[move.kind]++;
			SyncVu0(move.interlocked);
		}
		if (move.kind == kCop2Ctc2)
			std::memcpy(move.to, move.from, sizeof(u16));
		else
			std::memcpy(move.to, move.from, sizeof(GPR_reg));
		return eighths;
	}
	switch (step.insn.op)
	{
		case Op::QMFC2: return CarryOutCop2<kCop2Qmfc2>(step, eighths);
		case Op::CFC2: return CarryOutCop2<kCop2Cfc2>(step, eighths);
		case Op::QMTC2: return CarryOutCop2<kCop2Qmtc2>(step, eighths);
		case Op::CTC2: return CarryOutCop2<kCop2Ctc2>(step, eighths);
		case Op::LQC2: return CarryOutCop2<kCop2Lqc2>(step, eighths);
		case Op::SQC2: return CarryOutCop2<kCop2Sqc2>(step, eighths);
		default: break;
	}
	if (step.insn.rs() >= 020 && step.insn.op != Op::VCALLMS && step.insn.op != Op::VCALLMSR)
		return CarryOutCop2<kCop2Vu0>(step, eighths);
	return CarryOutCop2<kCop2Other>(step, eighths);
}

void ps2n::ee::vcallms(uint32_t pc, uint32_t code)
{
	// What cop2Instruction() comes to for these two: their record says only
	// that the cycles are added first, which compiled code has done (the
	// record of a block, rec_blocks.cpp, gives VCALLMS and VCALLMSR kFlush and
	// nothing about VU0), and Cop2Operation() hands them to PCSX2's function.
	s_stats.cop2_runtime[kCop2Other]++;
	if (VU0.VI[REG_VPU_STAT].UL & 1)
		s_stats.cop2_runtime_vu0_running[kCop2Other]++;
	s_stats.delegated++;
	s_stats.delegated_by_op[static_cast<size_t>((code & 63) == 071 ? ps2n::r5900::Op::VCALLMSR : ps2n::r5900::Op::VCALLMS)]++;

	cpuRegs.code = code;
	cpuRegs.pc = pc + 4;
	Int_COP2SPECIAL1PrintTable[code & 63]();
}

uint64_t ps2n::ee::skipFixedLoop(uint64_t cycle, uint32_t cycles)
{
	// No event is due at `cycle`; after n more times round the count is
	// cycle + n * cycles, and the first n at which one is due is the time
	// round whose end tests for it.
	if (CompiledHeldBack(kWaitFixed, cycle)) [[unlikely]]
	{
		s_none_due = true;
		return cycle;
	}
	const uint64_t left = cpuRegs.nextEventCycle - cycle;
	const uint64_t rounds = (left + cycles - 1) / cycles;
	cycle += rounds * cycles;
	cpuRegs.cycle = cycle;
	s_stats.fixed_loop_rounds += rounds;
	s_stats.fixed_loop_cycles += rounds * cycles;
	s_stats.fixed_loop_skips++;
	return cycle;
}

uint64_t ps2n::ee::waitLoopRounds(uint64_t cycle, uint32_t round, uint64_t most)
{
	// No event is due at `cycle`, where a time round begins. The last block of
	// the nth time round from here ends at cycle + n * round, and every block
	// end before that one is earlier: as long as that is short of the next
	// event, none of those times round has a block end at which one is due.
	// The time round in which one comes due is run, and the event test made
	// where it falls.
	if (CompiledHeldBack(kWaitCounted, cycle)) [[unlikely]]
		return 0;
	const uint64_t left = cpuRegs.nextEventCycle - cycle;
	uint64_t rounds = (left - 1) / round;
	if (rounds > most)
		rounds = most;
	if (rounds == 0)
		return 0;

	cpuRegs.cycle = cycle + rounds * round;
	s_stats.wait_loop_rounds += rounds;
	s_stats.wait_loop_cycles += rounds * round;
	s_stats.wait_loop_skips++;
	return rounds;
}

bool ps2n::ee::readChangesNothing(uint32_t address)
{
	// One of the GS's own registers. PCSX2's functions for a read there
	// (gsRead8() to gsRead64() in pcsx2/GS.cpp, which its handlers for these
	// two pages come to) return what its copy of the registers holds and do
	// nothing else. That copy (g_RealGSMem) is written by the CPU thread
	// alone: by the program's stores to the registers, and where an event is
	// handled (the blanks in Counters.cpp; FINISH, SIGNAL and LABEL as a path
	// is carried out, Gif_Unit.cpp; what the VU thread reported, taken on the
	// CPU thread at an event test, MTVU.cpp). The GS thread works on a copy of
	// its own. So between two event tests a loop that stores nothing reads
	// the same there every time.
	const auto entry = vtlb_private::vtlbdata.vmap[address >> vtlb_private::VTLB_PAGE_BITS];
	if (!entry.isHandler(address))
		return true;
	const u32 paddr = entry.assumeHandlerGetPAddr(address);
	if ((paddr & 0xFFFFE000u) == 0x12000000u)
		return true;
	// The same is so of these of the EE's own (_hwRead32() in HwRead.cpp, which
	// reads of 1 to 8 bytes come to, dmacRead32(), vifRead32()): what eeHw holds,
	// which the program's stores and the DMA's and the IOP's events write, and
	// PCSX2's VU thread never. A program waits so for a transfer to end.
	const u32 offset = paddr & 0xFFFu;
	switch (paddr >> 12)
	{
		// The DMA controller's channels and its own registers.
		case 0x10008: case 0x10009: case 0x1000A: case 0x1000B: case 0x1000C: case 0x1000D: case 0x1000E:
			return true;
		// The GIF's, but its status where a game fix has each read of that
		// change what the next one gives; and the VIFs', but their rows and
		// columns, for which PCSX2 waits for its VU thread.
		case 0x10003:
			return offset < 0x800 ? !(CHECK_OPHFLAGHACK && (offset & ~3u) == 0x020) : (offset & 0x300) != 0x100;
		// The words the EE and the IOP leave each other.
		case 0x1000F:
			return offset >= 0x200 && offset < 0x240;
		default:
			return false;
	}
}

namespace
{
	// The steps of the loads and stores compiled code last reached memory that
	// is not plain with, as cop2Sites keeps the COP2 instructions' (apart from
	// them, which a game of many VU0 instructions keeps busy): good for as long
	// as no block has been formed or thrown away (blocks::epoch).
	//
	// Every access of compiled code to memory that is not plain asks here, and
	// only the first of each instruction's changes anything (in a replay of Jak
	// and Daxter, 2026-11-20, looking the step up in its block every time took
	// 1.7% of the run, 8.0% of Agent Under Fire's). Gran Turismo 3's timed
	// session makes 178 million such accesses (2026-12-04), so what is asked
	// every time is as little as can be: `step` is null once nothing is left
	// to do at the
	// instruction, and then the place alone answers. A function that finds it
	// so goes on to the core's function for the access without a frame of its
	// own; whatever else there is to do is in functions of their own
	// (MemoryFaultFirst and the ones named First below), so that it costs the
	// usual way nothing.
	struct FaultSite
	{
		u32 pc;
		u32 start;
		u64 epoch;
		// The step, while it is still marked as a direct access to host memory
		// (kFastmem) with PCSX2's fast memory switched off: it is looked at
		// every time then, in case that is switched on. Otherwise null.
		Step* step;
		bool ends; // the block ends after the instruction (kEndsBlock)
	};
	constexpr u32 kFaultSites = 4096;
	FaultSite s_fault_sites[kFaultSites];

	__fi FaultSite& FaultSiteOf(u32 pc)
	{
		return s_fault_sites[(pc >> 2) & (kFaultSites - 1)];
	}

	// Whether the place holds the instruction at `pc` of the block that began
	// at `start`, with nothing left to do at it.
	__fi bool Settled(const FaultSite& site, u32 pc, u32 start)
	{
		return site.pc == pc && site.start == start && site.epoch == blocks::epoch && !site.step;
	}

	// The rest: the step found, where the place does not hold it; what its
	// first access to such memory has to do; and the place filled in. Returns
	// what memoryFault() returns.
	[[gnu::noinline]] bool MemoryFaultFirst(u32 pc, u32 start)
	{
		FaultSite& site = FaultSiteOf(pc);
		Step* step = (site.pc == pc && site.start == start && site.epoch == blocks::epoch) ? site.step : nullptr;
		if (!step)
		{
			const StepRef ref = FindStep(start, pc);
			if (ref.index < 0) [[unlikely]]
				NoSuchStep(start, pc);
			step = &ref.block->steps[ref.index];
		}

		const bool ends = (step->info & blocks::kEndsBlock) != 0;
		if (step->info & blocks::kFastmem)
		{
			if (EmuConfig.Cpu.Recompiler.EnableFastmem)
			{
				// Its block is thrown away with this, and every place that
				// held one of its steps is out of date (blocks::epoch).
				FastmemFault(*step);
				return ends;
			}
			site = {pc, start, blocks::epoch, step, ends};
			return ends;
		}
		site = {pc, start, blocks::epoch, nullptr, ends};
		return ends;
	}

	template <typename T>
	[[gnu::noinline]] T SlowReadFirst(u32 address, u32 pc, u32 start)
	{
		MemoryFaultFirst(pc, start);
		return vtlb_memRead<T>(address);
	}

	template <typename T>
	[[gnu::noinline]] T SlowReadEndsFirst(u32 address, u32 pc, u32 start, bool* ends)
	{
		*ends = MemoryFaultFirst(pc, start);
		return vtlb_memRead<T>(address);
	}

	template <typename T>
	[[gnu::noinline]] void SlowWriteFirst(u32 address, T value, u32 pc, u32 start)
	{
		MemoryFaultFirst(pc, start);
		vtlb_memWrite<T>(address, value);
	}

	[[gnu::noinline]] RETURNS_R128 SlowRead128First(u32 address, u32 pc, u32 start)
	{
		MemoryFaultFirst(pc, start);
		return vtlb_memRead128(address);
	}

	[[gnu::noinline]] void TAKES_R128 SlowWrite128First(u32 address, r128 value, u32 pc, u32 start)
	{
		MemoryFaultFirst(pc, start);
		vtlb_memWrite128(address, value);
	}
} // namespace

bool ps2n::ee::memoryFault(uint32_t pc, uint32_t start)
{
	const FaultSite& site = FaultSiteOf(pc);
	if (Settled(site, pc, start)) [[likely]]
		return site.ends;
	return MemoryFaultFirst(pc, start);
}

template <typename T>
T ps2n::ee::slowRead(uint32_t address, uint32_t pc, uint32_t start)
{
	if (Settled(FaultSiteOf(pc), pc, start)) [[likely]]
		return vtlb_memRead<T>(address);
	return SlowReadFirst<T>(address, pc, start);
}

template <typename T>
T ps2n::ee::slowReadEnds(uint32_t address, uint32_t pc, uint32_t start, bool* ends)
{
	const FaultSite& site = FaultSiteOf(pc);
	if (Settled(site, pc, start)) [[likely]]
	{
		*ends = site.ends;
		return vtlb_memRead<T>(address);
	}
	return SlowReadEndsFirst<T>(address, pc, start, ends);
}

template <typename T>
void ps2n::ee::slowWrite(uint32_t address, T value, uint32_t pc, uint32_t start)
{
	if (Settled(FaultSiteOf(pc), pc, start)) [[likely]]
		return vtlb_memWrite<T>(address, value);
	return SlowWriteFirst<T>(address, value, pc, start);
}

RETURNS_R128 ps2n::ee::slowRead128(uint32_t address, uint32_t pc, uint32_t start)
{
	if (Settled(FaultSiteOf(pc), pc, start)) [[likely]]
		return vtlb_memRead128(address);
	return SlowRead128First(address, pc, start);
}

void TAKES_R128 ps2n::ee::slowWrite128(uint32_t address, r128 value, uint32_t pc, uint32_t start)
{
	if (Settled(FaultSiteOf(pc), pc, start)) [[likely]]
		return vtlb_memWrite128(address, value);
	return SlowWrite128First(address, value, pc, start);
}

// The sizes in which compiled code loads and stores general and FPU registers
// (PS2N_LOAD, PS2N_STORE).
template mem8_t ps2n::ee::slowRead<mem8_t>(uint32_t, uint32_t, uint32_t);
template mem16_t ps2n::ee::slowRead<mem16_t>(uint32_t, uint32_t, uint32_t);
template mem32_t ps2n::ee::slowRead<mem32_t>(uint32_t, uint32_t, uint32_t);
template mem64_t ps2n::ee::slowRead<mem64_t>(uint32_t, uint32_t, uint32_t);
template mem8_t ps2n::ee::slowReadEnds<mem8_t>(uint32_t, uint32_t, uint32_t, bool*);
template mem16_t ps2n::ee::slowReadEnds<mem16_t>(uint32_t, uint32_t, uint32_t, bool*);
template mem32_t ps2n::ee::slowReadEnds<mem32_t>(uint32_t, uint32_t, uint32_t, bool*);
template mem64_t ps2n::ee::slowReadEnds<mem64_t>(uint32_t, uint32_t, uint32_t, bool*);
template void ps2n::ee::slowWrite<mem8_t>(uint32_t, mem8_t, uint32_t, uint32_t);
template void ps2n::ee::slowWrite<mem16_t>(uint32_t, mem16_t, uint32_t, uint32_t);
template void ps2n::ee::slowWrite<mem32_t>(uint32_t, mem32_t, uint32_t, uint32_t);
template void ps2n::ee::slowWrite<mem64_t>(uint32_t, mem64_t, uint32_t, uint32_t);

namespace
{
	__fi void Delegate(u32 pc, u32 code, u32 branch)
	{
		// The core's function reads the instruction word, and may read the PC
		// and whether it is in a delay slot.
		cpuRegs.code = code;
		cpuRegs.pc = pc + 4;
		cpuRegs.branch = branch;
		R5900::GetInstruction(code).interpret();
		cpuRegs.branch = 0;

		// Compiled code continues with the next instruction unconditionally.
		// Nothing delegated in PCSX2 v2.9.198 redirects the PC; if that ever
		// changes, it must not go unnoticed.
		if (cpuRegs.pc != pc + 4) [[unlikely]]
		{
			Console.Error("ps2n: the delegated instruction %08X at %08X changed the PC to %08X", code, pc, cpuRegs.pc);
			pxFailRel("ps2n: a delegated instruction changed the PC");
		}
	}
} // namespace

void ps2n::ee::delegate(uint32_t pc, uint32_t code)
{
	Delegate(pc, code, 0);
}

void ps2n::ee::delegateInDelaySlot(uint32_t pc, uint32_t code)
{
	// PCSX2's recompiler does not tell its interpreter functions that an
	// instruction is in a delay slot.
	Delegate(pc, code, 0);
}

// Where dispatch() remembers the compiled function it found for a call whose
// target is only known at run time (PS2N_CALL_DYNAMIC). Emptied by
// FlushCallSites(), which every way that puts an image in use goes through,
// before compiled code can first read it.
ps2n::ee::CallSite ps2n::ee::callSites[ps2n::ee::kCallSites];

uint32_t ps2n::ee::dispatch(uint32_t pc)
{
	// Where the program loads executables itself, forming the block here may
	// put the one in memory in use (AdoptLoaded) before its first block runs,
	// and take another out, whose compiled frames are then left.
	if (!s_loaded.empty() && !blocks::Find(pc))
	{
		FormRecBlock(pc);
		if (MustUnwind())
		{
			cpuRegs.pc = pc;
			return kUnwind;
		}
	}

	if (const StaticFn fn = Lookup(pc))
	{
		// The next call there goes to the function from compiled code itself
		// (PS2N_CALL_DYNAMIC).
		if (s_call_sites_enabled)
			callSites[(pc >> 2) & (kCallSites - 1)] = {pc, fn};
		return fn(pc);
	}

	// Interpret until compiled code is reached again. Its caller then decides,
	// by the PC, whether that is where it expected to continue.
	cpuRegs.pc = pc;
	do
	{
		// Noted before the block is formed, as before: forming it may change
		// the images in use.
		const u32 at = cpuRegs.pc;
		Block* block = blocks::Find(at);
		NoteMissing(block, at);
		if (!block)
			block = FormRecBlock(at);
		RunRecBlock(*block);

		if (MustUnwind())
			return kUnwind;
	} while (!Lookup(cpuRegs.pc));

	return cpuRegs.pc;
}

uint32_t PS2N_CC ps2n::ee::jump(uint32_t pc)
{
	// To the start of a compiled function: a call that will not come back
	// here (a tail call). The function runs on top of this frame's caller,
	// and what it returns is for that caller to judge.
	if (const StaticFn fn = Lookup(pc))
	{
		const CacheEntry& e = LookupEntry(pc);
		if (e.image->functions[e.index].start == pc)
			return fn(pc);
	}

	// Anything else is perhaps a return through a register other than $ra, in
	// which case a caller is waiting for exactly this PC; or it goes back to
	// the dispatcher.
	return pc;
}

uint32_t ps2n::ee::leave(uint32_t pc, uint32_t eighths, uint32_t start)
{
	s_stats.left++;
	s_left_at[pc]++;

	// The interpreter carries out the rest of the block compiled code began.
	const StepRef ref = FindStep(start, pc);
	if (ref.index < 0) [[unlikely]]
		NoSuchStep(start, pc);
	RunRecSteps(*ref.block, static_cast<size_t>(ref.index), eighths);

	return MustUnwind() ? kUnwind : cpuRegs.pc;
}

void ps2n::ee::badEntry(const ImageInfo& image, uint32_t start, uint32_t pc)
{
	const FunctionInfo* f = FunctionOf(image, start);
	Console.Error("ps2n: compiled function %08X-%08X of %s was entered at %08X, where it has no label", start, f ? f->end : start,
		image.name, pc);
	pxFailRel("ps2n: a compiled function was entered at an address it has no label for");
	std::abort();
}

bool ps2n::ee::cop0Condition()
{
	// CPCOND0, pcsx2/COP0.cpp
	return ((dmacRegs.stat.CIS | ~dmacRegs.pcr.CPC) & 0x3FF) == 0x3FF;
}

bool ps2n::ee::cop2Condition()
{
	// CP2COND, pcsx2/COP2.cpp
	return ((VU0.VI[REG_VPU_STAT].US[0] >> 8) & 1) != 0;
}
