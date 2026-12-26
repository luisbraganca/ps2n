// SPDX-License-Identifier: GPL-3.0-or-later
//
// When what a game meets for the first time is compiled while it is played, and
// on which of the computer's processors (docs/adr/0102). The rules alone,
// without the core and without the system, so that unit tests hold them
// (tests/unit/host_tests.cpp); host/compile_beside.cpp carries them out.

#pragma once

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace ps2n::host
{
	/// When a compile begins. A game may meet new code for as long as it is
	/// played, most of it a few instructions run a few times (Jak 3 met some in
	/// 76 to 99% of every five seconds of the maintainer's sessions, and kept the
	/// console's pace): that is left for the compile after the session. One
	/// begins only where an interpreter carries out a part of the game's work that
	/// is worth it, once the game has had a moment to show what it spends its
	/// time in; and then again as soon as the one before is in use, for as long
	/// as what is left is worth one (docs/adr/0103): each takes the code the
	/// interpreter spends most of its time in, which is little, and what is
	/// left shows only once that is compiled.
	class BesidePlan
	{
	public:
		using Clock = std::chrono::steady_clock;

		/// The part of the EE's cycles, or of the vector units' blocks, that is
		/// worth a compile, and of the IOP's blocks, which are a tenth of the
		/// work.
		static constexpr double kWorthEe = 0.01;
		static constexpr double kWorthVu = 0.01;
		static constexpr double kWorthIop = 0.05;
		/// And the part of the EE's cycles that is worth a compile of what its
		/// interpreter spends its time in where no compile of all the code met
		/// runs or is owed (docs/adr/0104). A level goes on meeting code after
		/// its own is compiled, a few dozen blocks at a time that each run
		/// hundreds of times a frame: under kWorthEe at every reading, and
		/// some fiftieth of the CPU thread's work for the rest of the session
		/// (Ratchet & Clank 2's first level: 0.2% of the EE's cycles). While a
		/// compile of all the code runs or is owed, kWorthEe holds: that
		/// compile brings such code itself, and every compile that comes
		/// first holds it back.
		static constexpr double kWorthEeLater = 0.001;
		/// How long after the first reading worth one it begins: what the
		/// interpreter spends its time in is counted from that reading
		/// (Counts()).
		static constexpr Clock::duration kSettle = std::chrono::milliseconds(1500);
		/// The least time from the end of one to the beginning of the next: two
		/// readings, the second of which is of the game with that code in use.
		static constexpr Clock::duration kApart = std::chrono::seconds(1);
		/// For so long after that the next begins at the first reading worth
		/// one, without the moment to settle: it goes on from the one before.
		static constexpr Clock::duration kAgain = std::chrono::seconds(2);
		/// And between two compiles of all the EE's code met, which follow the
		/// others (compile_beside.cpp): as docs/adr/0102 had it, and never one on
		/// from the last.
		static constexpr Clock::duration kWholeApart = std::chrono::seconds(5);

		/// The plan of the compiles that come first; and, with kWholeApart, none,
		/// kWholeNothingApart and kNothingDoublings, of those of all the code met.
		/// `worth_ee_later`: the part of the EE's cycles worth a compile where
		/// Read() is told that the other kind of compile is not under way.
		explicit BesidePlan(Clock::duration apart = kApart, Clock::duration again = kAgain, Clock::duration nothing_apart = kNothingApart,
			int nothing_doublings = 0, double worth_ee_later = kWorthEe)
			: m_apart(apart)
			, m_again_for(again)
			, m_nothing_apart(nothing_apart)
			, m_nothing_doublings(nothing_doublings)
			, m_worth_ee_later(worth_ee_later)
		{
		}
		/// The least time to the next asking where there was nothing to take.
		/// For the compiles that come first, the same every time: asking costs
		/// the CPU thread next to nothing, and what there is to take changes
		/// from one second to the next (a fight begins, with micro code of its
		/// own). For those of all the code met, longer each time in a row
		/// (kNothingDoublings): there is nothing until the game meets more.
		static constexpr Clock::duration kNothingApart = std::chrono::seconds(2);
		static constexpr Clock::duration kWholeNothingApart = std::chrono::seconds(5);
		/// Of the EE's code, a compile is given the blocks that hold this part
		/// of what its interpreter carried out since the counts began, as far
		/// as so many instructions to each processor it is kept to go (a
		/// second or two of compiling), and nothing where they come to less
		/// than this part of the EE's cycles: such a compile comes first for
		/// what is worth it, and the rest is the other's.
		static constexpr double kHotShare = 0.9;
		static constexpr uint32_t kHotToAProcessor = 1000;
		static constexpr double kHotWorth = 0.005;
		/// A tenth of that where the lesser measure is the one in force for the
		/// EE's part (Later()): the same part of what is worth a compile.
		static constexpr double kHotWorthLater = 0.0005;
		/// Whether a reading's part of the EE's cycles goes by the lesser
		/// measure: under kWorthEe, and the other kind of compile idle.
		static constexpr bool Later(double ee, bool other_idle) { return other_idle && ee < kWorthEe; }
		static constexpr double HotWorth(bool later) { return later ? kHotWorthLater : kHotWorth; }
		/// Whether a taking of blocks is one of the lesser measure's, after
		/// which no compile of all the code is owed: due by it, and its blocks
		/// hold less of the EE's cycles since the counts began (`held`) than
		/// the first measure asks of a taking. A burst of new code that is
		/// over before the moment to settle has passed leaves a reading under
		/// kWorthEe, and blocks that are a level's hot code all the same
		/// (Gran Turismo 3's first minute: a half second at 16%, then under
		/// 1%, and 1,081 blocks in three takings): those go by the first
		/// measure, and all of their code follows.
		static constexpr bool LesserTaking(bool due_later, double held) { return due_later && held < kHotWorth; }
		/// After one that failed: longer each time, and after kFailures in a row
		/// no more.
		static constexpr Clock::duration kAfterFailure = std::chrono::seconds(60);
		static constexpr int kFailures = 3;
		/// The most code a session may be given so, by the size of the modules
		/// loaded, which stay loaded until the game ends: past it, no more. (Jak
		/// 3's first eight minutes come to 8 MB; this is for what goes wrong.)
		static constexpr uint64_t kMostBytes = 1ull << 30;
		/// How often in a row the time to the next asking doubles where there
		/// was nothing to compile, for the compiles of all the code met: what
		/// is interpreted may be nothing a compile would help (code compiled
		/// code cannot carry out). From kWholeNothingApart to sixteen times it.
		static constexpr int kNothingDoublings = 4;
		/// The longest a compile may take: one that has not ended by then hangs,
		/// and is stopped as one that failed.
		static constexpr Clock::duration kLongest = std::chrono::minutes(60);

		/// A reading: the parts interpreters carried out since the one before,
		/// and the time played. True where a compile is to begin now, if there is
		/// anything to compile. `other_idle`: the other kind of compile neither
		/// runs nor is owed, so that less of the EE's cycles is worth one
		/// (the constructor's `worth_ee_later`).
		bool Read(double ee, double iop, double vu, Clock::time_point played, bool other_idle = false)
		{
			m_counts = false;
			if (m_running || GaveUp())
				return false;
			const bool worth = ee >= (other_idle ? m_worth_ee_later : kWorthEe) || vu >= kWorthVu || iop >= kWorthIop || m_owed;
			// (Worth one a moment ago, and no longer: what the game did for less
			// than the time it is given to settle was over by itself.)
			if (!worth)
			{
				m_since.reset();
				m_again.reset();
				return false;
			}
			// Right after one that brought code: on from it.
			const bool again = m_again && played <= *m_again;
			if (!m_since)
			{
				m_since = played;
				m_counts = !again;
			}
			if (m_not_before && played < *m_not_before)
				return false;
			return again || played - *m_since >= kSettle;
		}
		/// Whether the reading just given was the first worth a compile after
		/// one that was not: what the interpreter spends its time in is counted
		/// from here.
		bool Counts() const { return m_counts; }
		/// One is owed whatever the readings say: code was compiled in part, and
		/// the whole of it is to follow.
		void Owe()
		{
			m_owed = true;
			// (A wait after a taking of nothing was for something to take: there
			// is something now.)
			if (m_nothing)
			{
				m_not_before.reset();
				m_nothing = 0;
			}
		}
		bool Owes() const { return m_owed; }
		/// Neither under way nor to come: not running, and none owed that will
		/// begin (one that is owed where no more are tried, GaveUp(), will not).
		/// While the plan of the compiles of all the code met is so, the other
		/// kind goes by the lesser measure (Read()'s `other_idle`).
		bool Idle() const { return !m_running && (!m_owed || GaveUp()); }

		void Began()
		{
			m_running = true;
			m_nothing = 0;
			m_owed = false;
		}
		/// There was nothing to compile after all: not asked again at once, and
		/// later each time in a row.
		void Nothing(Clock::time_point played)
		{
			m_since.reset();
			m_again.reset();
			m_owed = false;
			m_not_before = played + m_nothing_apart * (1 << std::min(m_nothing, m_nothing_doublings));
			m_nothing++;
		}
		/// It ended, its code in use or not.
		void Ended(bool compiled, Clock::time_point played)
		{
			m_running = false;
			m_since.reset();
			m_failures = compiled ? 0 : m_failures + 1;
			m_not_before = played + (compiled ? m_apart : kAfterFailure * m_failures);
			m_again.reset();
			if (compiled && m_again_for > Clock::duration::zero())
				m_again = played + m_apart + m_again_for;
		}
		/// Stopped from outside (the game compiles at the menu, or ends): what
		/// comes after begins as a session does, but for what was loaded and
		/// what failed, which stay counted (GaveUp()).
		void Stopped()
		{
			m_running = false;
			m_since.reset();
			m_again.reset();
			m_not_before.reset();
			m_nothing = 0;
			m_owed = false;
		}
		/// A module of so many bytes was loaded.
		void Loaded(uint64_t bytes) { m_bytes += bytes; }
		bool Running() const { return m_running; }
		bool GaveUp() const { return m_failures >= kFailures || m_bytes >= kMostBytes; }

	private:
		Clock::duration m_apart;
		Clock::duration m_again_for;
		Clock::duration m_nothing_apart;
		int m_nothing_doublings;
		double m_worth_ee_later;
		bool m_running = false;
		bool m_counts = false;
		bool m_owed = false;
		int m_failures = 0;
		int m_nothing = 0; // times in a row there was nothing to compile
		uint64_t m_bytes = 0;
		std::optional<Clock::time_point> m_since;
		std::optional<Clock::time_point> m_not_before;
		std::optional<Clock::time_point> m_again; // until when the next goes on from the last
	};

	/// A logical processor, as the system describes it: its number, the core it
	/// is of, and its core's kind, a higher one the faster (all the same where
	/// the cores are alike).
	struct LogicalProcessor
	{
		uint32_t number = 0;
		uint32_t core = 0;
		uint32_t kind = 0;
	};

	/// Those a compile beside the game is kept to, so that the game's threads
	/// (the CPU's, the vector unit's, the GS's, each busy) have cores of their
	/// own: the slower cores where there are four or more; otherwise the last
	/// third of the cores, at least one, where that leaves the game three. None
	/// where the computer has too few: there is no compile beside the game then.
	inline std::vector<uint32_t> ProcessorsBeside(const std::vector<LogicalProcessor>& all)
	{
		std::map<std::pair<uint32_t, uint32_t>, std::vector<uint32_t>> cores; // by kind, then by number
		uint32_t fastest = 0;
		for (const LogicalProcessor& p : all)
			fastest = std::max(fastest, p.kind);
		for (const LogicalProcessor& p : all)
			cores[{p.kind, p.core}].push_back(p.number);
		std::vector<std::vector<uint32_t>> slow, fast;
		for (const auto& [which, processors] : cores)
			(which.first < fastest ? slow : fast).push_back(processors);

		std::vector<uint32_t> chosen;
		const auto take = [&chosen](const std::vector<uint32_t>& processors) { chosen.insert(chosen.end(), processors.begin(), processors.end()); };
		if (slow.size() >= 4 && fast.size() >= 3)
		{
			for (const auto& processors : slow)
				take(processors);
		}
		else
		{
			const size_t count = std::max<size_t>(1, fast.size() / 3);
			if (fast.size() < count + 3)
				return {};
			for (size_t i = fast.size() - count; i < fast.size(); i++)
				take(fast[i]);
		}
		std::sort(chosen.begin(), chosen.end());
		return chosen;
	}
} // namespace ps2n::host
