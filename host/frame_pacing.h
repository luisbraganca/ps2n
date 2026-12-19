// SPDX-License-Identifier: GPL-3.0-or-later
// Frame statistics for -pace. The CPU thread already reads the clock at
// every guest frame. Keep the intervals, each with the frame it ends at, in
// the frames' order (-pace-intervals), and sort a copy once after the run.
#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

namespace ps2n::host
{
	class FramePacing
	{
	public:
		using Clock = std::chrono::steady_clock;

		struct Summary
		{
			std::size_t samples = 0, skipped = 0;
			double p50_ms = 0, p95_ms = 0, p99_ms = 0, p99_9_ms = 0;
			double low_1_fps = 0, low_0_1_fps = 0;
			std::size_t low_1_n = 0, low_0_1_n = 0;
			double longest_ms = 0;
			std::uint32_t longest_at = 0;
		};

		explicit FramePacing(std::uint32_t frames = 0)
		{
			// Preallocate for timed replays. A very large frame limit should
			// not reserve the memory of the entire run before it begins.
			m_ms.reserve(std::min(frames, 1'000'000u));
			m_at.reserve(std::min(frames, 1'000'000u));
		}

		// Omit the interval spanning a menu, scripted compile, swap or
		// reboot. More than one interruption can fall in the same interval.
		void Interrupt() { m_interrupted = true; }

		// Frame 1 establishes the baseline. Each measured interval ends at
		// the named frame, including those after the final 300-frame report.
		void Frame(std::uint32_t frame, Clock::time_point now)
		{
			if (m_started)
			{
				if (m_interrupted || now <= m_previous)
					m_summary.skipped++;
				else
				{
					const double ms = std::chrono::duration<double, std::milli>(now - m_previous).count();
					m_ms.push_back(ms);
					m_at.push_back(frame);
					if (ms > m_summary.longest_ms)
					{
						m_summary.longest_ms = ms;
						m_summary.longest_at = frame;
					}
				}
			}
			m_started = true;
			m_interrupted = false;
			m_previous = now;
		}

		// Every interval kept, in the frames' order: f(frame it ends at, ms).
		// Before Finish or after it alike.
		template <typename F>
		void ForEachInterval(F&& f) const
		{
			for (std::size_t i = 0; i < m_ms.size(); i++)
				f(m_at[i], m_ms[i]);
		}

		// Nearest rank: sorted sample ceil(p * n), counting from 1.
		// A low is 1000 / mean(ms) of the slowest ceil(fraction * n)
		// intervals. Report that count too, particularly for short runs.
		// With no samples, none of the timings is defined.
		Summary Finish()
		{
			const std::size_t n = m_ms.size();
			if (!n)
				return m_summary;
			std::vector<double> sorted(m_ms);
			std::sort(sorted.begin(), sorted.end());
			const auto percentile = [&](std::uint64_t per_thousand) {
				return sorted[(n * per_thousand + 999) / 1000 - 1];
			};
			const auto low = [&](std::size_t count) {
				const double sum = std::accumulate(sorted.end() - count, sorted.end(), 0.0);
				return 1000.0 * static_cast<double>(count) / sum;
			};
			m_summary.samples = n;
			m_summary.p50_ms = percentile(500);
			m_summary.p95_ms = percentile(950);
			m_summary.p99_ms = percentile(990);
			m_summary.p99_9_ms = percentile(999);
			m_summary.low_1_n = (n + 99) / 100;
			m_summary.low_0_1_n = (n + 999) / 1000;
			m_summary.low_1_fps = low(m_summary.low_1_n);
			m_summary.low_0_1_fps = low(m_summary.low_0_1_n);
			return m_summary;
		}

	private:
		std::vector<double> m_ms;
		std::vector<std::uint32_t> m_at;
		Clock::time_point m_previous{};
		bool m_started = false;
		bool m_interrupted = false;
		Summary m_summary;
	};
} // namespace ps2n::host
