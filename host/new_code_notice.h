// SPDX-License-Identifier: GPL-3.0-or-later
//
// When the notice of code met for the first time is shown over a game's
// picture (docs/adr/0084). A game runs such code interpreted until it is
// compiled, at the menu over the game or when the game is closed
// (docs/adr/0082, docs/adr/0040). The notice shows only where the game has
// fallen behind the console's pace over the last few seconds while it ran such
// code, at most once a minute. A game that keeps the console's pace shows
// nothing, however much new code it meets: Jak 3, which loads its code as it
// plays, met some in 5,447 of the 18,902 half seconds of a session of 158
// minutes, at the console's pace, and the notice, shown for any new code until
// then (docs/adr/0055), came back 138 times.
//
// The rule alone, without the core, so that a unit test holds it
// (tests/unit/host_tests.cpp). host/main.cpp reads the processors' work every
// 30 frames (WatchNewCode) and asks it.

#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace ps2n::host
{
	class NewCodeNotice
	{
	public:
		using Clock = std::chrono::steady_clock;

		/// The readings the pace is taken over: the last kReadings, one every 30
		/// frames, about three seconds (3.6 at 50 frames a second). A frame or two
		/// late in them is not behind; a game slower for seconds is.
		static constexpr std::size_t kReadings = 6;
		/// Behind: fewer frames a second over them than this part of the
		/// console's.
		static constexpr double kBehind = 0.98;
		/// The least time between two notices.
		static constexpr Clock::duration kEvery = std::chrono::minutes(1);

		/// A reading: the frame; the time played until it, the time the menu over
		/// the game was open left out; whether code met for the first time ran
		/// interpreted since the reading before; the console's frames a second;
		/// and the time now, for the minute between two notices. True when the
		/// notice is to be shown now. Behind() says after it whether the game
		/// was behind the console's pace with new code run over the readings,
		/// whether or not the notice is shown.
		bool Read(std::uint32_t frame, Clock::time_point played, bool new_code, double console, Clock::time_point now)
		{
			m_readings[m_next] = {frame, played, new_code};
			m_next = (m_next + 1) % m_readings.size();
			if (m_count < m_readings.size())
				m_count++;
			m_behind = false;
			if (m_count < m_readings.size() || console <= 0.0)
				return false;
			// The oldest held is kReadings readings before this one: where the
			// span begins. What its own reading saw was before it.
			const Reading& from = m_readings[m_next];
			bool met = false;
			for (std::size_t i = 1; i < m_readings.size(); i++)
				met = met || m_readings[(m_next + i) % m_readings.size()].new_code;
			const double seconds = std::chrono::duration<double>(played - from.played).count();
			if (!met || seconds <= 0.0 || frame <= from.frame)
				return false;
			const double rate = static_cast<double>(frame - from.frame) / seconds;
			m_rate = rate;
			m_seconds = seconds;
			m_behind = rate < kBehind * console;
			if (!m_behind || (m_shown && now - *m_shown < kEvery))
				return false;
			m_shown = now;
			return true;
		}

		/// Whether the last reading found the game behind the console's pace
		/// with new code run over the readings.
		bool Behind() const { return m_behind; }
		/// The frames a second over the readings, and the seconds they span, as
		/// the last reading that could tell found them.
		double Rate() const { return m_rate; }
		double Seconds() const { return m_seconds; }

		/// The readings begin again: after a reboot, or where modules were put
		/// in the place of those in use (the time between two readings is not
		/// the game's then). The minute since the last notice still counts.
		void Reset()
		{
			m_count = 0;
			m_next = 0;
			m_behind = false;
		}

	private:
		struct Reading
		{
			std::uint32_t frame = 0;
			Clock::time_point played{};
			bool new_code = false;
		};
		std::array<Reading, kReadings + 1> m_readings{};
		std::size_t m_next = 0;
		std::size_t m_count = 0;
		bool m_behind = false;
		double m_rate = 0.0;
		double m_seconds = 0.0;
		std::optional<Clock::time_point> m_shown;
	};
} // namespace ps2n::host
