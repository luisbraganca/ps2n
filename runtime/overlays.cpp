// SPDX-License-Identifier: GPL-3.0-or-later
//
// See overlays.h.

#include "overlays.h"

#include "ps2n/follow.h"

#include "pcsx2/PrecompiledHeader.h"

#include "pcsx2/Common.h"
#include "pcsx2/vtlb.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <unordered_map>

namespace
{
	// A page of 4 KB: the words kept of it, and which they are.
	struct Page
	{
		std::array<u32, 1024> words{};
		std::array<u64, 16> kept{};
		std::array<u64, 16> passed{}; // of those kept, those the code was not followed on from: in a delay slot
		std::array<u64, 16> taken{}; // of those kept, those TakeNew() gave

		const u32* Find(u32 at) const
		{
			const u32 i = (at & 0xFFFu) / 4;
			return (kept[i / 64] >> (i % 64)) & 1 ? &words[i] : nullptr;
		}
		bool Followed(u32 at) const
		{
			const u32 i = (at & 0xFFFu) / 4;
			return ((kept[i / 64] & ~passed[i / 64]) >> (i % 64)) & 1;
		}
		void Set(u32 at, u32 word, bool followed)
		{
			const u32 i = (at & 0xFFFu) / 4;
			const u64 bit = 1ull << (i % 64);
			if (followed)
				passed[i / 64] &= ~bit;
			else if (!(kept[i / 64] & bit))
				passed[i / 64] |= bit;
			kept[i / 64] |= bit;
			words[i] = word;
		}
	};

	// An overlay as it is put together.
	struct Piece
	{
		std::map<u32, std::unique_ptr<Page>> pages; // by address / 4 KB
		std::set<u32> entries;
		bool is_new = false;
		// The blocks that began in it since TakeNew() last gave of it, each from
		// its start to the end of its words; and the pages with words since.
		std::vector<std::pair<u32, u32>> fresh;
		std::set<u32> fresh_pages;

		const u32* Find(u32 at) const
		{
			const auto page = pages.find(at >> 12);
			return page != pages.end() ? page->second->Find(at) : nullptr;
		}
		bool Followed(u32 at) const
		{
			const auto page = pages.find(at >> 12);
			return page != pages.end() && page->second->Followed(at);
		}
		void Set(u32 at, u32 word, bool followed)
		{
			std::unique_ptr<Page>& page = pages[at >> 12];
			if (!page)
				page = std::make_unique<Page>();
			page->Set(at, word, followed);
		}
		// Whether anything in it is for TakeNew().
		bool Fresh() const { return is_new && !fresh.empty(); }
		size_t Count() const
		{
			size_t count = 0;
			for (const auto& [number, page] : pages)
			{
				for (const u64 kept : page->kept)
					count += static_cast<size_t>(std::popcount(kept));
			}
			return count;
		}
	};

	// What was met, in order; null where one was put together with another.
	std::vector<std::unique_ptr<Piece>> s_pieces;
	// Those with words on a page, the one used last at the end.
	std::unordered_map<u32, std::vector<size_t>> s_on_page;
	size_t s_words = 0;
	// The executable's own blocks that MetAlone() was told of.
	Piece s_alone;

	// How many words are kept in all, 64 MB of them: past it nothing more is.
	// And from how many overlays begun at one address on no further one is: code
	// that a program writes anew every time it runs it.
	constexpr size_t kMostWords = size_t{16} << 20;
	constexpr u32 kMostBegunAt = 256;
	std::unordered_map<u32, u32> s_begun_at;

	// Memory, a page at a time. False for what is not plain memory.
	class Memory
	{
	public:
		bool Read(u32 at, u32* word)
		{
			const u8* const page = PageOf(at >> 12);
			if (!page)
				return false;
			std::memcpy(word, page + (at & 0xFFFu), 4);
			return true;
		}
		const u8* PageOf(u32 number)
		{
			static_assert(vtlb_private::VTLB_PAGE_BITS == 12);
			if (number != m_number)
			{
				const u32 at = number << 12;
				const auto entry = vtlb_private::vtlbdata.vmap[number];
				m_number = number;
				m_page = entry.isHandler(at) ? nullptr : reinterpret_cast<const u8*>(entry.assumePtr(at));
			}
			return m_page;
		}

	private:
		u32 m_number = ~0u;
		const u8* m_page = nullptr;
	};

	// Whether `piece` keeps every word of [start, end) and memory holds them.
	bool Holds(const Piece& piece, u32 start, u32 end, Memory& memory)
	{
		for (u32 at = start; at < end; at += 4)
		{
			const u32* const kept = piece.Find(at);
			u32 word;
			if (!kept || !memory.Read(at, &word) || *kept != word)
				return false;
		}
		return true;
	}

	// How much of `piece` memory still holds: all of it; most, so that it is a
	// piece in which the program changed something (ps2n/follow.h); or not that,
	// so that other code is where it was.
	enum class Stands
	{
		Whole,
		Most,
		Gone
	};
	Stands StandsIn(const Piece& piece, Memory& memory)
	{
		const size_t most = piece.Count() / ps2n::r5900::kChangedInPlaces;
		size_t differing = 0;
		for (const auto& [number, page] : piece.pages)
		{
			const u8* const held = memory.PageOf(number);
			for (u32 i = 0; i < 16; i++)
			{
				u64 kept = page->kept[i];
				if (!kept)
					continue;
				if (!held)
				{
					differing += static_cast<size_t>(std::popcount(kept));
					continue;
				}
				if (std::memcmp(held + i * 256, &page->words[i * 64], 256) == 0)
					continue;
				for (; kept; kept &= kept - 1)
				{
					const u32 word = i * 64 + static_cast<u32>(std::countr_zero(kept));
					differing += std::memcmp(held + word * 4, &page->words[word], 4) != 0;
				}
			}
			if (differing > most)
				return Stands::Gone;
		}
		return differing ? Stands::Most : Stands::Whole;
	}

	// The code from a block on, as follow() asks for it (ps2n/follow.h).
	struct Follower
	{
		Piece& fresh; // what is found
		ps2n::ee::overlays::Held held;
		Memory memory{};
		std::vector<u32> work{}; // where the code goes that was not followed yet
		std::vector<size_t> joined{}; // the overlays met before it leads into, which memory holds whole
		std::unordered_map<size_t, Stands> stands{}; // of those looked at

		bool read(u32 at, u32* word) { return memory.Read(at, word); }
		bool reached(u32 at) const
		{
			if (fresh.Followed(at))
				return true;
			for (const size_t i : joined)
			{
				if (s_pieces[i]->Followed(at))
					return true;
			}
			return false;
		}
		void reach(u32 at, u32 word) { fresh.Set(at, word, true); }
		void slot(u32 at, u32 word) { fresh.Set(at, word, false); }
		void goesTo(u32 target, bool) { Go(target, false); }
		void calls(u32 target, bool) { Go(target, true); }

		void Go(u32 target, bool call)
		{
			u32 word;
			if ((target & 3) || reached(target) || !memory.Read(target, &word) || held(target))
				return;
			if (const auto page = s_on_page.find(target >> 12); page != s_on_page.end())
			{
				for (auto i = page->second.rbegin(); i != page->second.rend(); ++i)
				{
					const Piece* const piece = s_pieces[*i].get();
					if (!piece || !piece->Followed(target) || *piece->Find(target) != word)
						continue;
					auto [it, first] = stands.try_emplace(*i, Stands::Gone);
					if (first)
						it->second = StandsIn(*piece, memory);
					if (it->second == Stands::Whole)
					{
						joined.push_back(*i);
						return;
					}
					// A function of one in which the program only changed something
					// is still that one's where it is unchanged: not the whole of it
					// is kept again for a word that differs somewhere.
					if (it->second == Stands::Most && call && SameFrom(*piece, target))
						return;
				}
			}
			work.push_back(target);
		}

		// Whether memory holds what `piece` keeps from `at` on, 64 words or as
		// far as it goes.
		bool SameFrom(const Piece& piece, u32 at)
		{
			for (const u32 end = at + 64 * 4; at < end; at += 4)
			{
				const u32* const kept = piece.Find(at);
				if (!kept)
					return true;
				u32 word;
				if (!memory.Read(at, &word) || word != *kept)
					return false;
			}
			return true;
		}
	};

	// `i` the one used last of those on page `number`.
	void UsedLast(u32 number, size_t i)
	{
		std::vector<size_t>& list = s_on_page[number];
		if (!list.empty() && list.back() == i)
			return;
		std::erase_if(list, [i](size_t other) { return other == i || !s_pieces[other]; });
		list.push_back(i);
	}

	// Puts what `from` keeps into the piece `i`.
	void Put(const Piece& from, size_t i)
	{
		Piece& into = *s_pieces[i];
		for (const auto& [number, page] : from.pages)
		{
			for (u32 group = 0; group < 16; group++)
			{
				for (u64 kept = page->kept[group]; kept; kept &= kept - 1)
				{
					const u32 at = (number << 12) + (group * 64 + static_cast<u32>(std::countr_zero(kept))) * 4;
					const u32* const have = into.Find(at);
					into.Set(at, have ? *have : *page->Find(at), page->Followed(at));
				}
			}
			// (It has the page now: every page kept has a word.)
			Page& to = *into.pages[number];
			for (u32 group = 0; group < 16; group++)
				to.taken[group] |= page->taken[group];
			into.fresh_pages.insert(number);
			UsedLast(number, i);
		}
		into.entries.insert(from.entries.begin(), from.entries.end());
		into.is_new |= from.is_new;
		into.fresh.insert(into.fresh.end(), from.fresh.begin(), from.fresh.end());
	}
} // namespace

bool ps2n::ee::overlays::Met(uint32_t start, uint32_t end, Held held, bool is_new)
{
	// One that keeps the block: that it begins there is all there is to note.
	Memory memory;
	if (const auto page = s_on_page.find(start >> 12); page != s_on_page.end())
	{
		for (auto i = page->second.rbegin(); i != page->second.rend(); ++i)
		{
			Piece* const piece = s_pieces[*i].get();
			if (piece && Holds(*piece, start, end, memory))
			{
				const size_t found = *i;
				UsedLast(start >> 12, found);
				piece->is_new |= is_new;
				const bool first = piece->entries.insert(start).second;
				// (Nothing was compiled from it, or not so that a block can begin there.)
				if (first && is_new)
					piece->fresh.push_back({start, end});
				return first;
			}
		}
	}
	if (s_words >= kMostWords || s_begun_at[start]++ >= kMostBegunAt)
		return false;

	Piece fresh;
	Follower code{fresh, held};
	code.work.push_back(start);
	while (!code.work.empty())
	{
		const u32 at = code.work.back();
		code.work.pop_back();
		ps2n::r5900::follow(at, code);
	}
	// The block's own words, whatever following it made of them: what the
	// runtime compares with memory before compiled code runs it.
	for (u32 at = start; at < end; at += 4)
	{
		u32 word;
		if (memory.Read(at, &word))
			fresh.Set(at, word, false);
	}
	fresh.entries.insert(start);
	fresh.is_new = is_new;
	if (is_new)
		fresh.fresh.push_back({start, end});

	size_t into;
	if (code.joined.empty())
	{
		into = s_pieces.size();
		s_pieces.push_back(std::make_unique<Piece>());
	}
	else
	{
		into = *std::min_element(code.joined.begin(), code.joined.end());
		for (const size_t i : code.joined)
		{
			if (i == into || !s_pieces[i])
				continue;
			const std::unique_ptr<Piece> other = std::move(s_pieces[i]);
			s_words -= other->Count();
			s_words -= s_pieces[into]->Count();
			Put(*other, into);
			s_words += s_pieces[into]->Count();
		}
		s_words -= s_pieces[into]->Count();
	}
	Put(fresh, into);
	s_words += s_pieces[into]->Count();
	return true;
}

std::vector<ps2n::ee::overlays::Overlay> ps2n::ee::overlays::Get()
{
	std::vector<Overlay> all;
	for (const std::unique_ptr<Piece>& piece : s_pieces)
	{
		if (!piece)
			continue;
		Overlay& overlay = all.emplace_back();
		overlay.entries.assign(piece->entries.begin(), piece->entries.end());
		overlay.is_new = piece->is_new;
		for (const auto& [number, page] : piece->pages)
		{
			for (u32 i = 0; i < 1024; i++)
			{
				const u32 at = (number << 12) + i * 4;
				const u32* const word = page->Find(at);
				if (!word)
					continue;
				if (overlay.runs.empty() || overlay.runs.back().start + overlay.runs.back().words.size() * 4 != at)
					overlay.runs.push_back({at, {}});
				overlay.runs.back().words.push_back(*word);
			}
		}
	}
	return all;
}

void ps2n::ee::overlays::MetAlone(uint32_t start, uint32_t end)
{
	Memory memory;
	for (u32 at = start; at < end; at += 4)
	{
		u32 word;
		if (memory.Read(at, &word))
			s_alone.Set(at, word, false);
	}
	s_alone.is_new = true;
	s_alone.fresh.push_back({start, end});
}

std::vector<ps2n::ee::overlays::Taken> ps2n::ee::overlays::TakeNew()
{
	std::vector<Taken> all;
	std::vector<Piece*> pieces = {&s_alone};
	for (const std::unique_ptr<Piece>& piece : s_pieces)
		pieces.push_back(piece.get());
	for (Piece* const piece : pieces)
	{
		if (!piece || !piece->Fresh())
			continue;
		// Which words of which pages: those of the pages with words since that
		// were not given, and every word of the blocks that began since.
		std::map<u32, std::array<u64, 16>> wanted;
		std::map<u32, std::array<u64, 16>> first; // those given for the first time
		for (const u32 number : piece->fresh_pages)
		{
			const auto found = piece->pages.find(number);
			if (found == piece->pages.end())
				continue;
			Page& page = *found->second;
			std::array<u64, 16>& want = wanted[number];
			for (u32 group = 0; group < 16; group++)
				want[group] = page.kept[group] & ~page.taken[group];
			first[number] = want;
			page.taken = page.kept;
		}
		Taken& taken = all.emplace_back();
		taken.alone = piece == &s_alone;
		taken.blocks = piece->fresh;
		taken.entries.reserve(piece->fresh.size());
		// (A block's words by the groups of 64 they are kept in, and the page
		// looked for once for all the blocks on it one after the other: there
		// are thousands of blocks in a level's code.)
		u32 last = ~0u;
		const Page* page = nullptr;
		std::array<u64, 16>* want = nullptr;
		for (const auto& [start, end] : piece->fresh)
		{
			taken.entries.push_back(start);
			for (u32 at = start; at < end;)
			{
				const u32 number = at >> 12;
				const u32 stop = number == 0xFFFFFu ? end : std::min(end, (number + 1) << 12);
				if (number != last)
				{
					last = number;
					const auto found = piece->pages.find(number);
					page = found == piece->pages.end() ? nullptr : found->second.get();
					want = page ? &wanted[number] : nullptr;
				}
				if (page)
				{
					// The words from `at` up to `stop`, which is past the last of them.
					const u32 first = (at & 0xFFFu) / 4;
					const u32 past = first + (stop - at + 3) / 4;
					for (u32 group = first / 64; group < 16 && group * 64 < past; group++)
					{
						u64 mask = ~0ull;
						if (group == first / 64)
							mask &= ~0ull << (first % 64);
						if (past < (group + 1) * 64)
							mask &= ~(~0ull << (past % 64));
						(*want)[group] |= page->kept[group] & mask;
					}
				}
				at = stop;
			}
		}
		taken.pages.reserve(wanted.size());
		for (const auto& [number, which] : wanted)
		{
			if (std::all_of(which.begin(), which.end(), [](u64 bits) { return bits == 0; }))
				continue;
			const auto given = first.find(number);
			Taken::Page& page = taken.pages.emplace_back(Taken::Page{number, which, given != first.end() ? given->second : std::array<u64, 16>{}, {}});
			// (Its words wanted, and not the page: pieces are often a few
			// hundred words on a page or two.)
			const std::array<u32, 1024>& words = piece->pages.find(number)->second->words;
			size_t count = 0;
			for (const u64 bits : which)
				count += static_cast<size_t>(std::popcount(bits));
			page.words.reserve(count);
			for (u32 group = 0; group < 16; group++)
			{
				for (u64 bits = which[group]; bits; bits &= bits - 1)
					page.words.push_back(words[group * 64 + static_cast<u32>(std::countr_zero(bits))]);
			}
		}
		piece->fresh.clear();
		piece->fresh_pages.clear();
	}
	return all;
}

void ps2n::ee::overlays::GiveBack(const std::vector<Taken>& all)
{
	for (const Taken& taken : all)
	{
		if (taken.blocks.empty())
			continue;
		// The piece that keeps it now: the one asked, or the one it was put
		// together with since, which has every block start of it.
		Piece* piece = taken.alone ? &s_alone : nullptr;
		if (!piece)
		{
			const u32 start = taken.blocks.front().first;
			if (const auto page = s_on_page.find(start >> 12); page != s_on_page.end())
			{
				for (auto i = page->second.rbegin(); i != page->second.rend() && !piece; ++i)
				{
					if (s_pieces[*i] && s_pieces[*i]->entries.count(start))
						piece = s_pieces[*i].get();
				}
			}
		}
		if (!piece)
			continue;
		// Its words not given, those that were given for the first time, and
		// its blocks begun anew.
		for (const Taken::Page& page : taken.pages)
		{
			const auto found = piece->pages.find(page.number);
			if (found == piece->pages.end())
				continue;
			bool any = false;
			for (u32 group = 0; group < 16; group++)
			{
				found->second->taken[group] &= ~page.first[group];
				any = any || page.first[group] != 0;
			}
			if (any)
				piece->fresh_pages.insert(page.number);
		}
		piece->fresh.insert(piece->fresh.end(), taken.blocks.begin(), taken.blocks.end());
	}
}

ps2n::ee::overlays::Overlay ps2n::ee::overlays::ToOverlay(const Taken& taken)
{
	Overlay overlay;
	overlay.is_new = true;
	overlay.entries = taken.entries;
	std::sort(overlay.entries.begin(), overlay.entries.end());
	overlay.entries.erase(std::unique(overlay.entries.begin(), overlay.entries.end()), overlay.entries.end());
	u32 next = 1; // the address after the last word (no address of one)
	for (const Taken::Page& page : taken.pages)
	{
		size_t k = 0; // of the page's words wanted, in their order
		for (u32 group = 0; group < 16; group++)
		{
			for (u64 bits = page.wanted[group]; bits; bits &= bits - 1)
			{
				const u32 i = group * 64 + static_cast<u32>(std::countr_zero(bits));
				const u32 at = (page.number << 12) + i * 4;
				if (at != next)
					overlay.runs.push_back({at, {}});
				overlay.runs.back().words.push_back(page.words[k++]);
				next = at + 4;
			}
		}
	}
	return overlay;
}

ps2n::ee::overlays::Overlay ps2n::ee::overlays::OfBlocks(std::vector<std::pair<uint32_t, uint32_t>> blocks)
{
	Overlay overlay;
	overlay.is_new = true;
	std::sort(blocks.begin(), blocks.end());
	Memory memory;
	u32 next = 1; // the address after the last word kept (no address of one)
	std::vector<u32> words;
	for (const auto& [start, end] : blocks)
	{
		// (All of it or none: a block is compiled whole.)
		words.clear();
		bool whole = end > start;
		for (u32 at = start; whole && at < end; at += 4)
		{
			u32 word;
			whole = memory.Read(at, &word);
			if (whole)
				words.push_back(word);
		}
		if (!whole)
			continue;
		if (overlay.entries.empty() || overlay.entries.back() != start)
			overlay.entries.push_back(start);
		// Blocks may lie in one another (one that begins inside another's words)
		// or one after the other: the words past what is kept already.
		u32 at = start;
		if (!overlay.runs.empty() && start < next && start >= overlay.runs.back().start)
			at = std::min(next, end);
		if (at >= end)
			continue;
		if (at != next)
			overlay.runs.push_back({at, {}});
		overlay.runs.back().words.insert(overlay.runs.back().words.end(), words.begin() + static_cast<std::ptrdiff_t>((at - start) / 4), words.end());
		next = end;
	}
	return overlay;
}

size_t ps2n::ee::overlays::Count()
{
	return static_cast<size_t>(std::count_if(s_pieces.begin(), s_pieces.end(), [](const std::unique_ptr<Piece>& p) { return p != nullptr; }));
}
