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
			UsedLast(number, i);
		}
		into.entries.insert(from.entries.begin(), from.entries.end());
		into.is_new |= from.is_new;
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
				return piece->entries.insert(start).second;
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

size_t ps2n::ee::overlays::Count()
{
	return static_cast<size_t>(std::count_if(s_pieces.begin(), s_pieces.end(), [](const std::unique_ptr<Piece>& p) { return p != nullptr; }));
}
