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
	/// is worth it, once the game has had a moment to meet the rest of what it
	/// just loaded, and never right after another.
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
		/// How long after the first reading worth one it begins.
		static constexpr Clock::duration kSettle = std::chrono::milliseconds(1500);
		/// The least time from the end of one to the beginning of the next.
		static constexpr Clock::duration kApart = std::chrono::seconds(5);
		/// After one that failed: longer each time, and after kFailures in a row
		/// no more.
		static constexpr Clock::duration kAfterFailure = std::chrono::seconds(60);
		static constexpr int kFailures = 3;
		/// The most code a session may be given so, by the size of the modules
		/// loaded, which stay loaded until the game ends: past it, no more. (Jak
		/// 3's first eight minutes come to 8 MB; this is for what goes wrong.)
		static constexpr uint64_t kMostBytes = 1ull << 30;
		/// How often in a row the time to the next asking doubles where there
		/// was nothing to compile: what is interpreted may be nothing a compile
		/// would help (code compiled code cannot carry out), and asking costs
		/// the CPU thread a look, and a wait where PCSX2's VU thread is behind.
		/// From kApart to sixteen times it.
		static constexpr int kNothingDoublings = 4;
		/// The longest a compile may take: one that has not ended by then hangs,
		/// and is stopped as one that failed.
		static constexpr Clock::duration kLongest = std::chrono::minutes(60);

		/// A reading: the parts interpreters carried out since the one before,
		/// and the time played. True where a compile is to begin now, if there is
		/// anything to compile.
		bool Read(double ee, double iop, double vu, Clock::time_point played)
		{
			if (m_running || GaveUp())
				return false;
			const bool worth = ee >= kWorthEe || vu >= kWorthVu || iop >= kWorthIop;
			if (worth && !m_since)
				m_since = played;
			// (Worth one a moment ago, and no longer: what the game did for less
			// than the time it is given to settle was over by itself.)
			if (!worth)
			{
				m_since.reset();
				return false;
			}
			if (played - *m_since < kSettle || (m_not_before && played < *m_not_before))
				return false;
			return true;
		}

		void Began()
		{
			m_running = true;
			m_nothing = 0;
		}
		/// There was nothing to compile after all: not asked again at once, and
		/// later each time in a row.
		void Nothing(Clock::time_point played)
		{
			m_since.reset();
			m_not_before = played + kApart * (1 << std::min(m_nothing, kNothingDoublings));
			m_nothing++;
		}
		/// It ended, its code in use or not.
		void Ended(bool compiled, Clock::time_point played)
		{
			m_running = false;
			m_since.reset();
			m_failures = compiled ? 0 : m_failures + 1;
			m_not_before = played + (compiled ? kApart : kAfterFailure * m_failures);
		}
		/// Stopped from outside (the game compiles at the menu, a reboot).
		void Stopped()
		{
			m_running = false;
			m_since.reset();
		}
		/// A module of so many bytes was loaded.
		void Loaded(uint64_t bytes) { m_bytes += bytes; }
		bool Running() const { return m_running; }
		bool GaveUp() const { return m_failures >= kFailures || m_bytes >= kMostBytes; }

	private:
		bool m_running = false;
		int m_failures = 0;
		int m_nothing = 0; // times in a row there was nothing to compile
		uint64_t m_bytes = 0;
		std::optional<Clock::time_point> m_since;
		std::optional<Clock::time_point> m_not_before;
	};

	/// Taking code, and giving the vector units a module of micro code, need
	/// PCSX2's VU thread done with what it was given, where the game has one. On
	/// a computer that keeps the game's pace it is done at most frames' ends; on
	/// one that is behind it may have a twentieth of a second of work, which the
	/// CPU thread would wait for with a frame of its own. So what needs it is put
	/// off a frame at a time while that thread is at work, and after kMostFrames
	/// it is done whatever the thread does, waiting for it: the code is compiled
	/// all the same. (Half a second of frames: a computer that is behind has the
	/// thread at work at every frame's end, and needs that code the most.)
	class QuietTurn
	{
	public:
		static constexpr unsigned kMostFrames = 30;

		/// At a frame: whether it is done now. `quiet`: the thread is done with
		/// what it was given, or there is none.
		bool Now(bool quiet)
		{
			if (quiet || m_frames >= kMostFrames)
				return true;
			m_frames++;
			return false;
		}
		/// The frames it was put off.
		unsigned Frames() const { return m_frames; }

	private:
		unsigned m_frames = 0;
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
