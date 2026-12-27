// SPDX-License-Identifier: GPL-3.0-or-later
// The host's rules that need nothing of PCSX2: when the pointer hides over a
// game's picture (host/pointer_hiding.h, docs/adr/0068), when the notice of
// code met for the first time shows (host/new_code_notice.h, docs/adr/0084),
// when such code is compiled beside the game and on which processors
// (host/beside_plan.h, docs/adr/0102),
// and the timing of guest frames (host/frame_pacing.h).
#include "testing.h"

#include "beside_plan.h"
#include "frame_pacing.h"
#include "new_code_notice.h"
#include "pointer_hiding.h"

#include <chrono>
#include <cstdint>
#include <utility>
#include <vector>

using ps2n::host::FramePacing;
using ps2n::host::window::PointerHiding;
using namespace std::chrono_literals;

namespace {

const PointerHiding::Clock::time_point t0{};

} // namespace

TEST_CASE(pointer_never_hides_in_a_window) {
    PointerHiding p;
    p.SetFullscreen(false, t0);
    CHECK(!p.Until());
    CHECK(p.Moved(10, 10, t0));
    CHECK(!p.Until());
    p.Tick(false, t0 + 60s);
    CHECK(!p.Hidden());
    p.Pressed(false);
    CHECK(!p.Hidden());
}

TEST_CASE(pointer_hides_once_still_in_full_screen) {
    PointerHiding p;
    p.SetFullscreen(true, t0);
    CHECK(p.Until() == t0 + PointerHiding::kStill);
    CHECK(PointerHiding::kStill == 2s);
    p.Tick(false, t0 + 1999ms);
    CHECK(!p.Hidden());
    p.Tick(false, t0 + 2s);
    CHECK(p.Hidden());
    CHECK(!p.Until());
}

TEST_CASE(pointer_shows_when_it_moves_and_is_still_from_then) {
    PointerHiding p;
    p.SetFullscreen(true, t0);
    p.Tick(false, t0 + 2s);
    CHECK(p.Hidden());
    CHECK(p.Moved(100, 100, t0 + 5s));
    CHECK(!p.Hidden());
    CHECK(p.Until() == t0 + 7s);
    // Moved again before its time is up: two seconds from the last move.
    CHECK(p.Moved(101, 100, t0 + 6500ms));
    p.Tick(false, t0 + 7s);
    CHECK(!p.Hidden());
    p.Tick(false, t0 + 8499ms);
    CHECK(!p.Hidden());
    p.Tick(false, t0 + 8500ms);
    CHECK(p.Hidden());
}

TEST_CASE(pointer_where_it_already_was_has_not_moved) {
    // The window moved under it, or the same place was said twice: the same
    // place on the screen.
    PointerHiding p;
    p.SetFullscreen(true, t0);
    CHECK(p.Moved(50, 60, t0));
    p.Tick(false, t0 + 2s);
    CHECK(p.Hidden());
    CHECK(!p.Moved(50, 60, t0 + 3s));
    CHECK(p.Hidden());
    CHECK(!p.Until());
    CHECK(p.Moved(50, 61, t0 + 4s));
    CHECK(!p.Hidden());
}

TEST_CASE(pointer_hides_at_once_at_a_click_in_full_screen) {
    PointerHiding p;
    p.SetFullscreen(true, t0);
    CHECK(p.Moved(1, 1, t0 + 500ms));
    p.Pressed(false);
    CHECK(p.Hidden());
    CHECK(!p.Until());
    CHECK(p.Moved(2, 1, t0 + 1s));
    CHECK(!p.Hidden());
    CHECK(p.Until() == t0 + 3s);
}

TEST_CASE(pointer_used_is_never_hidden) {
    // The menu open: neither a click nor the time hides it, which waits as
    // long again, and hides when its time is up after the menu has closed.
    PointerHiding p;
    p.SetFullscreen(true, t0);
    CHECK(p.Moved(5, 5, t0));
    p.Pressed(true);
    CHECK(!p.Hidden());
    p.Tick(true, t0 + 2s);
    CHECK(!p.Hidden());
    CHECK(p.Until() == t0 + 4s);
    p.Tick(false, t0 + 3s);
    CHECK(!p.Hidden());
    p.Tick(false, t0 + 4s);
    CHECK(p.Hidden());
}

TEST_CASE(pointer_hidden_stays_hidden_when_used_until_it_moves) {
    // Hidden when the menu opens: it stays hidden until it moves.
    PointerHiding p;
    p.SetFullscreen(true, t0);
    p.Tick(false, t0 + 2s);
    CHECK(p.Hidden());
    p.Tick(true, t0 + 10s);
    p.Pressed(true);
    CHECK(p.Hidden());
    CHECK(p.Moved(9, 9, t0 + 11s));
    CHECK(!p.Hidden());
}

TEST_CASE(pointer_shows_when_the_window_stops_covering_the_screen) {
    PointerHiding p;
    p.SetFullscreen(true, t0);
    p.Tick(false, t0 + 2s);
    CHECK(p.Hidden());
    p.SetFullscreen(false, t0 + 3s);
    CHECK(!p.Hidden());
    CHECK(!p.Until());
    CHECK(p.Moved(3, 3, t0 + 4s));
    CHECK(!p.Until());
    // Covering it again, still from then.
    p.SetFullscreen(true, t0 + 5s);
    CHECK(!p.Hidden());
    CHECK(p.Until() == t0 + 7s);
}

// When the notice of code met for the first time shows (host/new_code_notice.h,
// docs/adr/0084 and 0105): where the game falls behind the console's pace over
// the last few seconds while such code is at least a thousandth of a
// processor's work, at most once a minute.

namespace {

using ps2n::host::NewCodeNotice;

// A game played: a reading every 30 frames, as WatchNewCode takes them, the
// time played and the wall clock going on together unless told otherwise.
struct Played {
    NewCodeNotice notice;
    double console = 60.0;
    std::uint32_t frame = 0;
    NewCodeNotice::Clock::time_point played{}, wall{};
    int shown = 0;
    int behind = 0;

    // One reading, `seconds` after the one before.
    void Reading(double seconds, const NewCodeNotice::Interpreted& ran, double menu = 0.0) {
        const auto step = std::chrono::duration_cast<NewCodeNotice::Clock::duration>(std::chrono::duration<double>(seconds));
        const auto menu_step = std::chrono::duration_cast<NewCodeNotice::Clock::duration>(std::chrono::duration<double>(menu));
        frame += 30;
        played += step;
        wall += step + menu_step;
        if (notice.Read(frame, played, ran, console, wall))
            shown++;
        if (notice.Behind())
            behind++;
    }
    // The same, all the EE did new code or none of anything.
    void Reading(double seconds, bool new_code, double menu = 0.0) { Reading(seconds, All(new_code), menu); }

    static NewCodeNotice::Interpreted All(bool new_code) {
        return new_code ? NewCodeNotice::Interpreted{true, 1.0, 0.0, 0.0} : NewCodeNotice::Interpreted{};
    }

    // `count` readings at `fps` frames a second.
    void Run(int count, double fps, bool new_code) {
        for (int i = 0; i < count; i++)
            Reading(30.0 / fps, new_code);
    }
    void Run(int count, double fps, const NewCodeNotice::Interpreted& ran) {
        for (int i = 0; i < count; i++)
            Reading(30.0 / fps, ran);
    }
};

} // namespace

TEST_CASE(notice_not_shown_at_the_consoles_pace) {
    // Jak 3's session: new code met at nearly every reading, the game at the
    // console's pace throughout.
    Played p;
    p.Run(2000, 60.0, true);
    CHECK(p.shown == 0);
    CHECK(p.behind == 0);
}

TEST_CASE(notice_shown_where_the_game_falls_behind_running_new_code) {
    Played p;
    p.Run(10, 60.0, true);
    CHECK(p.shown == 0);
    // 55 frames a second: behind once the readings looked at are slower
    // than 98% of the console's pace, the second of them.
    p.Run(1, 55.0, true);
    CHECK(p.shown == 0);
    p.Run(1, 55.0, true);
    CHECK(p.shown == 1);
    CHECK(p.notice.Behind());
    // Not again within the minute, however long it stays behind.
    p.Run(90, 55.0, true);
    CHECK(p.shown == 1);
    CHECK(p.behind == 91);
    // Again once the minute is up, and not twice in it.
    p.Run(30, 55.0, true);
    CHECK(p.shown == 2);
}

TEST_CASE(notice_not_shown_behind_the_pace_without_new_code) {
    // Slower for something else than new code: compiling would not help.
    Played p;
    p.Run(10, 60.0, false);
    p.Run(30, 45.0, false);
    CHECK(p.shown == 0);
    CHECK(p.behind == 0);
}

TEST_CASE(notice_not_shown_for_new_code_before_the_readings) {
    // New code met, then none for longer than the readings looked at, then
    // slower: not its doing.
    Played p;
    p.Run(10, 60.0, true);
    p.Run(static_cast<int>(NewCodeNotice::kReadings), 60.0, false);
    p.Run(30, 45.0, false);
    CHECK(p.shown == 0);
    // Met within them, it counts.
    p.Run(1, 45.0, true);
    CHECK(p.shown == 1);
}

TEST_CASE(notice_not_shown_for_a_frame_or_two_late) {
    // A hitch that loses two frames' time: the three seconds at 59.3 frames a
    // second, 98.9% of the console's pace. Two of them in three seconds, 97.8%,
    // and it is behind.
    Played p;
    p.Run(10, 60.0, true);
    p.Reading(0.5 + 2.0 / 60.0, true);
    p.Run(10, 60.0, true);
    CHECK(p.shown == 0);
    CHECK(p.behind == 0);
    p.Reading(0.5 + 2.0 / 60.0, true);
    p.Reading(0.5 + 2.0 / 60.0, true);
    CHECK(p.shown == 1);
}

TEST_CASE(notice_not_shown_for_next_to_no_new_code) {
    // Late at a load, with the odd piece of new code in it: at most a
    // ten-thousandth of a processor's work, as in 7 of 31 games' first
    // sessions (docs/adr/0105). Not what makes the game late.
    using Ran = NewCodeNotice::Interpreted;
    for (const Ran& ran : {Ran{true, 0.0001, 0.0, 0.0}, Ran{false, 0.0, 0.0001, 0.0}, Ran{false, 0.0, 0.0, 0.0001}, Ran{true, 0.0009, 0.0009, 0.0009}}) {
        Played p;
        p.Run(10, 60.0, ran);
        p.Run(200, 45.0, ran);
        CHECK(p.shown == 0);
        CHECK(p.behind == 0);
    }
}

TEST_CASE(notice_shown_from_a_thousandth_of_any_processors_work) {
    // Each processor's share for itself, and 0.37% of the EE's cycles, the most
    // in the session whose player asked for the notice (docs/adr/0055).
    using Ran = NewCodeNotice::Interpreted;
    for (const Ran& ran : {Ran{true, 0.001, 0.0, 0.0}, Ran{false, 0.0, 0.001, 0.0}, Ran{false, 0.0, 0.0, 0.001}, Ran{true, 0.0037, 0.0, 0.0}}) {
        Played p;
        p.Run(10, 60.0, ran);
        p.Run(5, 45.0, ran);
        CHECK(p.shown == 1);
    }
    // In one of the readings is enough.
    Played p;
    p.Run(10, 60.0, false);
    p.Reading(30.0 / 45.0, Ran{false, 0.0, 0.0, 0.4});
    p.Run(static_cast<int>(NewCodeNotice::kReadings) - 1, 45.0, false);
    CHECK(p.shown == 1);
}

TEST_CASE(notice_goes_by_the_ees_new_code_not_all_it_interprets) {
    // What the EE interprets that no compile takes in (docs/adr/0057) is no new
    // code, however much of it runs.
    using Ran = NewCodeNotice::Interpreted;
    Played p;
    p.Run(10, 60.0, Ran{false, 0.5, 0.0, 0.0});
    p.Run(30, 45.0, Ran{false, 0.5, 0.0, 0.0});
    CHECK(p.shown == 0);
    CHECK(p.behind == 0);
    // A piece met at the end of a half second does its work in the next: the
    // two readings go together.
    p.Reading(30.0 / 45.0, Ran{true, 0.0001, 0.0, 0.0});
    p.Reading(30.0 / 45.0, Ran{false, 0.1, 0.0, 0.0});
    CHECK(p.shown == 1);
}

TEST_CASE(notice_takes_the_pace_without_the_menus_time) {
    // The menu over the game open for half a minute between two readings: the
    // time played leaves it out, and the game is not behind.
    Played p;
    p.Run(10, 60.0, true);
    p.Reading(0.5, true, 30.0);
    p.Run(10, 60.0, true);
    CHECK(p.shown == 0);
    CHECK(p.behind == 0);
}

TEST_CASE(notice_at_a_console_of_50_frames_a_second) {
    Played p;
    p.console = 50.0;
    p.Run(20, 50.0, true);
    p.Run(20, 49.5, true);
    CHECK(p.shown == 0);
    p.Run(20, 48.0, true);
    CHECK(p.shown == 1);
}

TEST_CASE(notice_readings_begin_again_after_a_reset) {
    // After a reboot, or modules put in place of those in use: the readings
    // begin again, kReadings of them and the one they are taken from, and the
    // minute since the last notice still counts.
    Played p;
    p.Run(10, 60.0, true);
    p.notice.Reset();
    p.Run(static_cast<int>(NewCodeNotice::kReadings), 30.0, true);
    CHECK(p.shown == 0);
    CHECK(p.behind == 0);
    p.Run(1, 30.0, true);
    CHECK(p.shown == 1);
    p.notice.Reset();
    p.Run(20, 30.0, true);
    CHECK(p.shown == 1);
    p.Run(60, 30.0, true);
    CHECK(p.shown == 2);
}

TEST_CASE(notice_nothing_without_the_consoles_pace) {
    // No pace to hold the game to (no frequency known yet): nothing.
    Played p;
    p.console = 0.0;
    p.Run(30, 20.0, true);
    CHECK(p.shown == 0);
    CHECK(p.behind == 0);
}

TEST_CASE(pacing_needs_two_frames_and_a_positive_interval) {
    FramePacing pace;
    CHECK(pace.Finish().samples == 0);
    pace.Frame(1, t0);
    CHECK(pace.Finish().samples == 0);
    pace.Frame(2, t0);
    const auto p = pace.Finish();
    CHECK(p.samples == 0);
    CHECK(p.skipped == 1);
    CHECK(p.low_1_n == 0);
    CHECK(p.low_0_1_n == 0);
}

TEST_CASE(pacing_excludes_interruptions_and_keeps_real_hitches) {
    FramePacing pace;
    pace.Frame(1, t0);
    pace.Frame(2, t0 + 10ms);
    pace.Interrupt();
    pace.Interrupt(); // A menu and a swap during the same pause.
    pace.Frame(3, t0 + 60s);
    pace.Frame(4, t0 + 60s + 500ms);
    pace.Frame(5, t0 + 60s + 520ms);
    const auto p = pace.Finish();
    CHECK(p.samples == 3);
    CHECK(p.skipped == 1);
    CHECK(p.p50_ms == 20.0);
    CHECK(p.p99_9_ms == 500.0);
    CHECK(p.low_1_n == 1);
    CHECK(p.low_0_1_n == 1);
    CHECK(p.low_1_fps == 2.0);
    CHECK(p.low_0_1_fps == 2.0);
    CHECK(p.longest_at == 4);
    CHECK(p.longest_ms == 500.0);
}

TEST_CASE(pacing_nearest_rank_and_reciprocal_of_mean_duration) {
    FramePacing pace(1001);
    auto now = t0;
    pace.Frame(1, now);
    // Exactly 1,000 intervals in descending order, including a partial
    // stretch after frame 900. The two tails contain 10 and 1 intervals.
    for (std::uint32_t i = 0; i < 1000; i++) {
        now += std::chrono::milliseconds(1000 - i);
        pace.Frame(i + 2, now);
    }
    const auto p = pace.Finish();
    CHECK(p.samples == 1000);
    CHECK(p.skipped == 0);
    CHECK(p.p50_ms == 500.0);
    CHECK(p.p95_ms == 950.0);
    CHECK(p.p99_ms == 990.0);
    CHECK(p.p99_9_ms == 999.0);
    CHECK(p.low_1_n == 10);
    CHECK(p.low_1_fps == 10000.0 / 9955.0);
    CHECK(p.low_0_1_n == 1);
    CHECK(p.low_0_1_fps == 1.0);
    CHECK(p.longest_at == 2);
}

TEST_CASE(pacing_rounds_each_tail_up_and_counts_the_last_interval) {
    FramePacing pace;
    for (std::uint32_t i = 0; i <= 1000; i++)
        pace.Frame(i + 1, t0 + i * 10ms);
    pace.Frame(1002, t0 + 10s + 30ms);
    const auto p = pace.Finish();
    CHECK(p.samples == 1001);
    CHECK(p.low_1_n == 11);
    CHECK(p.low_0_1_n == 2);
    CHECK(p.low_1_fps == 11000.0 / 130.0);
    CHECK(p.low_0_1_fps == 50.0);
    CHECK(p.longest_at == 1002);
}

TEST_CASE(pacing_keeps_each_interval_with_its_frame_in_order) {
    // -pace-intervals: the intervals in the frames' order, each with the
    // frame it ends at; an interrupted one left out; Finish sorts a copy.
    FramePacing pace;
    pace.Frame(10, t0);
    pace.Frame(11, t0 + 30ms);
    pace.Frame(12, t0 + 40ms);
    pace.Interrupt();
    pace.Frame(13, t0 + 5s);
    pace.Frame(14, t0 + 5s + 20ms);
    std::vector<std::pair<std::uint32_t, double>> seen;
    const auto collect = [&](std::uint32_t frame, double ms) { seen.emplace_back(frame, ms); };
    pace.ForEachInterval(collect);
    CHECK(seen.size() == 3);
    CHECK(seen[0].first == 11);
    CHECK(seen[0].second == 30.0);
    CHECK(seen[1].first == 12);
    CHECK(seen[1].second == 10.0);
    CHECK(seen[2].first == 14);
    CHECK(seen[2].second == 20.0);
    const auto p = pace.Finish();
    CHECK(p.samples == 3);
    CHECK(p.skipped == 1);
    CHECK(p.longest_at == 11);
    seen.clear();
    pace.ForEachInterval(collect);
    CHECK(seen.size() == 3);
    CHECK(seen[0].first == 11);
    CHECK(seen[1].second == 10.0);
    CHECK(seen[2].first == 14);
}

int main(int argc, char** argv) { return ::testing::runAll(argc, argv); }

// ---- compiling beside the game (host/beside_plan.h) ------------------------------------------

using ps2n::host::BesidePlan;
using ps2n::host::LogicalProcessor;
using ps2n::host::ProcessorsBeside;

TEST_CASE(beside_begins_once_new_code_has_been_worth_it_for_a_moment) {
    BesidePlan plan;
    CHECK(!plan.Read(0.30, 0.0, 0.0, t0));
    CHECK(!plan.Read(0.30, 0.0, 0.0, t0 + 1000ms));
    CHECK(plan.Read(0.30, 0.0, 0.0, t0 + BesidePlan::kSettle));
}

TEST_CASE(beside_leaves_what_is_not_worth_it_for_after_the_session) {
    BesidePlan plan;
    for (int i = 0; i < 1000; i++)
        CHECK(!plan.Read(0.0099, 0.049, 0.0099, t0 + i * 500ms));
}

TEST_CASE(beside_takes_each_processors_part_as_worth_it) {
    for (int which = 0; which < 3; which++) {
        BesidePlan plan;
        const double ee = which == 0 ? BesidePlan::kWorthEe : 0.0;
        const double iop = which == 1 ? BesidePlan::kWorthIop : 0.0;
        const double vu = which == 2 ? BesidePlan::kWorthVu : 0.0;
        CHECK(!plan.Read(ee, iop, vu, t0));
        CHECK(plan.Read(ee, iop, vu, t0 + BesidePlan::kSettle));
    }
}

TEST_CASE(beside_forgets_what_was_over_before_it_settled) {
    BesidePlan plan;
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0));
    CHECK(!plan.Read(0.0, 0.0, 0.0, t0 + 500ms));
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + BesidePlan::kSettle));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + BesidePlan::kSettle * 2));
}

TEST_CASE(beside_runs_one_at_a_time_and_waits_between_two) {
    BesidePlan plan;
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 2s));
    plan.Began();
    CHECK(plan.Running());
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 60s));
    plan.Ended(true, t0 + 60s);
    CHECK(!plan.Running());
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 60s));
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 60s + BesidePlan::kApart - 1ms));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 60s + BesidePlan::kApart));
}

TEST_CASE(beside_asks_again_later_where_there_was_nothing_to_compile) {
    BesidePlan plan;
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 2s));
    plan.Nothing(t0 + 2s);
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 2500ms));
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 2s + BesidePlan::kNothingApart - 1ms));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 2s + BesidePlan::kNothingApart));
}

TEST_CASE(beside_asks_as_soon_again_for_what_comes_first_however_often_there_was_nothing) {
    // What there is to take for the compiles that come first changes from one
    // second to the next: the wait after a taking of nothing is the same every
    // time, and the counts begin anew at the first reading after it.
    BesidePlan plan;
    auto now = t0;
    CHECK(!plan.Read(0.5, 0.0, 0.0, now));
    now += BesidePlan::kSettle;
    for (int i = 0; i < 12; i++) {
        CHECK(plan.Read(0.5, 0.0, 0.0, now));
        plan.Nothing(now);
        CHECK(!plan.Read(0.5, 0.0, 0.0, now + 500ms));
        CHECK(plan.Counts());
        CHECK(!plan.Read(0.5, 0.0, 0.0, now + BesidePlan::kNothingApart - 1ms));
        now += BesidePlan::kNothingApart;
    }
    CHECK(plan.Read(0.5, 0.0, 0.0, now));
}

TEST_CASE(beside_counts_from_the_first_reading_worth_a_compile) {
    BesidePlan plan;
    // What the interpreter spends its time in is counted from the first reading
    // worth a compile, and from no other until one was not worth it.
    CHECK(!plan.Read(0.0, 0.0, 0.0, t0));
    CHECK(!plan.Counts());
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 500ms));
    CHECK(plan.Counts());
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 1000ms));
    CHECK(!plan.Counts());
    CHECK(!plan.Read(0.0, 0.0, 0.0, t0 + 1500ms));
    CHECK(!plan.Counts());
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 2000ms));
    CHECK(plan.Counts());
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 2000ms + BesidePlan::kSettle));
    CHECK(!plan.Counts());
}

TEST_CASE(beside_goes_on_at_once_after_one_that_brought_code) {
    BesidePlan plan;
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 2s));
    plan.Began();
    plan.Ended(true, t0 + 5s);
    // What is left is still worth one: the next begins two readings later, with
    // no moment to settle, and the counts go on from the one before.
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 5500ms));
    CHECK(!plan.Counts());
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 5s + BesidePlan::kApart));
    CHECK(!plan.Counts());
    plan.Began();
    plan.Ended(true, t0 + 8s);
    // Not worth one at a reading in between: from the start again.
    CHECK(!plan.Read(0.0, 0.0, 0.0, t0 + 8500ms));
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 9s));
    CHECK(plan.Counts());
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 10s));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 9s + BesidePlan::kSettle));
    plan.Began();
    plan.Ended(true, t0 + 12s);
    // And only for a moment after it: later, from the start again.
    const auto late = t0 + 12s + BesidePlan::kApart + BesidePlan::kAgain + 500ms;
    CHECK(!plan.Read(0.5, 0.0, 0.0, late));
    CHECK(plan.Counts());
    CHECK(plan.Read(0.5, 0.0, 0.0, late + BesidePlan::kSettle));
}

TEST_CASE(beside_owes_all_of_the_code_once_blocks_of_it_were_compiled) {
    // The plan of the compiles of all the EE's code met: five seconds apart, and
    // never one on from the last at once.
    BesidePlan whole(BesidePlan::kWholeApart, BesidePlan::Clock::duration::zero(), BesidePlan::kWholeNothingApart, BesidePlan::kNothingDoublings);
    // Not worth one by the readings, and owed one: after the moment to settle.
    CHECK(!whole.Read(0.0, 0.0, 0.0, t0));
    whole.Owe();
    CHECK(!whole.Read(0.0, 0.0, 0.0, t0 + 500ms));
    CHECK(whole.Read(0.0, 0.0, 0.0, t0 + 500ms + BesidePlan::kSettle));
    whole.Began();
    whole.Ended(true, t0 + 30s);
    // Owed no longer; worth one by the readings, five seconds after the last.
    CHECK(!whole.Read(0.5, 0.0, 0.0, t0 + 31s));
    CHECK(!whole.Read(0.5, 0.0, 0.0, t0 + 30s + BesidePlan::kWholeApart - 1ms));
    CHECK(whole.Read(0.5, 0.0, 0.0, t0 + 30s + BesidePlan::kWholeApart));
    CHECK(!whole.Read(0.0, 0.0, 0.0, t0 + 36s));
    // Owed, and nothing to take after all: owed no longer.
    whole.Owe();
    CHECK(!whole.Read(0.0, 0.0, 0.0, t0 + 37s));
    CHECK(whole.Read(0.0, 0.0, 0.0, t0 + 37s + BesidePlan::kSettle));
    whole.Nothing(t0 + 39s);
    CHECK(!whole.Read(0.0, 0.0, 0.0, t0 + 39s + BesidePlan::kWholeNothingApart + 10s));
}

TEST_CASE(beside_takes_what_a_level_meets_later_where_no_other_compile_is_under_way) {
    // The plan of the compiles that come first (docs/adr/0104): a thousandth
    // of the EE's cycles is worth one where the compile of all the code met
    // neither runs nor is owed.
    BesidePlan first(BesidePlan::kApart, BesidePlan::kAgain, BesidePlan::kNothingApart, 0, BesidePlan::kWorthEeLater);
    const double little = BesidePlan::kWorthEeLater;
    // The other under way: not worth one, however long.
    for (int i = 0; i < 100; i++)
        CHECK(!first.Read(little, 0.0, 0.0, t0 + i * 500ms, false));
    // The other idle: after the moment to settle.
    CHECK(!first.Read(little, 0.0, 0.0, t0 + 60s, true));
    CHECK(first.Read(little, 0.0, 0.0, t0 + 60s + BesidePlan::kSettle, true));
    // Under that part: nothing.
    BesidePlan other(BesidePlan::kApart, BesidePlan::kAgain, BesidePlan::kNothingApart, 0, BesidePlan::kWorthEeLater);
    for (int i = 0; i < 100; i++)
        CHECK(!other.Read(little * 0.99, 0.0, 0.0, t0 + i * 500ms, true));
    // What is worth one by the first measure is, whatever the other does.
    CHECK(!other.Read(BesidePlan::kWorthEe, 0.0, 0.0, t0 + 100s, false));
    CHECK(other.Read(BesidePlan::kWorthEe, 0.0, 0.0, t0 + 100s + BesidePlan::kSettle, false));
    // And a plan made without that part keeps the first measure, told the
    // other is idle or not.
    BesidePlan plain;
    for (int i = 0; i < 100; i++)
        CHECK(!plain.Read(BesidePlan::kWorthEe * 0.99, 0.0, 0.0, t0 + i * 500ms, true));
}

TEST_CASE(beside_begins_the_settling_of_what_comes_later_anew_where_the_other_compile_begins) {
    BesidePlan first(BesidePlan::kApart, BesidePlan::kAgain, BesidePlan::kNothingApart, 0, BesidePlan::kWorthEeLater);
    CHECK(!first.Read(0.002, 0.0, 0.0, t0, true));
    CHECK(!first.Read(0.002, 0.0, 0.0, t0 + 1000ms, false));
    CHECK(!first.Read(0.002, 0.0, 0.0, t0 + BesidePlan::kSettle, true));
    CHECK(first.Read(0.002, 0.0, 0.0, t0 + BesidePlan::kSettle * 2, true));
}

TEST_CASE(beside_asks_less_of_what_is_given_where_the_lesser_measure_is_in_force) {
    // By the lesser measure: the EE's part under what is worth a compile by
    // the first, and the other kind of compile idle. A compile due by micro
    // code while the other kind runs goes by the first, however little the
    // EE's interpreter carries out.
    CHECK(BesidePlan::Later(BesidePlan::kWorthEe * 0.99, true));
    CHECK(BesidePlan::Later(0.0, true));
    CHECK(!BesidePlan::Later(BesidePlan::kWorthEe, true));
    CHECK(!BesidePlan::Later(0.5, true));
    CHECK(!BesidePlan::Later(BesidePlan::kWorthEe * 0.99, false));
    CHECK(!BesidePlan::Later(0.0, false));
    CHECK(BesidePlan::HotWorth(false) == BesidePlan::kHotWorth);
    CHECK(BesidePlan::HotWorth(true) == BesidePlan::kHotWorthLater);
    // The same part of what is worth a compile, by either measure.
    const double by_first = BesidePlan::kHotWorth / BesidePlan::kWorthEe;
    const double by_later = BesidePlan::kHotWorthLater / BesidePlan::kWorthEeLater;
    CHECK(by_first - by_later < 1e-9 && by_later - by_first < 1e-9);
}

TEST_CASE(beside_holds_a_taking_to_the_first_measure_by_what_it_holds) {
    // The plan of the compiles that come first, as host/compile_beside.cpp has it.
    BesidePlan first(BesidePlan::kApart, BesidePlan::kAgain, BesidePlan::kNothingApart, 0, BesidePlan::kWorthEeLater);
    auto now = t0;
    // A burst of new code, a sixth of the EE's cycles for half a second, and
    // then a little: under the first measure before the moment to settle has
    // passed, and still worth a compile by the lesser one, the other kind idle.
    CHECK(!first.Read(0.16, 0.0, 0.0, now, true));
    CHECK(first.Counts());
    CHECK(!first.Read(0.006, 0.0, 0.0, now + 500ms, true));
    CHECK(!first.Counts());
    CHECK(!first.Read(0.006, 0.0, 0.0, now + 1s, true));
    CHECK(first.Read(0.006, 0.0, 0.0, now + BesidePlan::kSettle, true));
    CHECK(BesidePlan::Later(0.006, true));
    // What it takes was counted from the burst's reading on: blocks that hold
    // as much of the EE's cycles as the first measure asks of a taking are that
    // measure's, and all of their code follows; a few that hold less are the
    // lesser one's, after which nothing is owed.
    CHECK(!BesidePlan::LesserTaking(true, 0.04));
    CHECK(!BesidePlan::LesserTaking(true, BesidePlan::kHotWorth));
    CHECK(BesidePlan::LesserTaking(true, 0.002));
    CHECK(BesidePlan::LesserTaking(true, BesidePlan::kHotWorthLater));
    // One due by the first measure is never a lesser one's.
    CHECK(!BesidePlan::LesserTaking(false, 0.002));
    // (While the other kind runs or is owed, such a burst is over by itself,
    // as before.)
    BesidePlan busy(BesidePlan::kApart, BesidePlan::kAgain, BesidePlan::kNothingApart, 0, BesidePlan::kWorthEeLater);
    CHECK(!busy.Read(0.16, 0.0, 0.0, now, false));
    CHECK(!busy.Read(0.006, 0.0, 0.0, now + 500ms, false));
    CHECK(!busy.Read(0.006, 0.0, 0.0, now + BesidePlan::kSettle, false));
    CHECK(!busy.Read(0.006, 0.0, 0.0, now + BesidePlan::kSettle + 2s, false));
}

TEST_CASE(beside_owed_one_does_not_wait_out_a_taking_of_nothing) {
    // The plan of the compiles of all the code met.
    BesidePlan whole(BesidePlan::kWholeApart, BesidePlan::Clock::duration::zero(), BesidePlan::kWholeNothingApart, BesidePlan::kNothingDoublings);
    auto now = t0;
    CHECK(!whole.Read(0.5, 0.0, 0.0, now));
    now += BesidePlan::kSettle;
    // Worth one all along and nothing to take, time after time: the next
    // asking is more than a minute away.
    for (int i = 0; i < 4; i++) {
        CHECK(whole.Read(0.5, 0.0, 0.0, now));
        whole.Nothing(now);
        CHECK(!whole.Read(0.5, 0.0, 0.0, now));
        now += BesidePlan::kWholeNothingApart * (1 << i);
    }
    CHECK(whole.Read(0.5, 0.0, 0.0, now));
    whole.Nothing(now);
    CHECK(!whole.Owes());
    CHECK(!whole.Read(0.0, 0.0, 0.0, now + 30s));
    // Blocks of the code were compiled by themselves: all of it is owed, after
    // the moment to settle and not after that wait.
    whole.Owe();
    CHECK(whole.Owes());
    CHECK(!whole.Read(0.0, 0.0, 0.0, now + 31s));
    CHECK(whole.Read(0.0, 0.0, 0.0, now + 31s + BesidePlan::kSettle));
    whole.Began();
    CHECK(!whole.Owes());
    // After one that ended, the time apart holds for one that is owed too.
    whole.Ended(true, now + 40s);
    whole.Owe();
    CHECK(!whole.Read(0.0, 0.0, 0.0, now + 40s));
    CHECK(!whole.Read(0.0, 0.0, 0.0, now + 40s + BesidePlan::kWholeApart - 1ms));
    CHECK(whole.Read(0.0, 0.0, 0.0, now + 40s + BesidePlan::kWholeApart));
}

TEST_CASE(beside_owed_one_waits_out_the_time_after_a_failure) {
    BesidePlan whole(BesidePlan::kWholeApart, BesidePlan::Clock::duration::zero(), BesidePlan::kWholeNothingApart, BesidePlan::kNothingDoublings);
    auto now = t0;
    whole.Owe();
    CHECK(!whole.Read(0.0, 0.0, 0.0, now));
    now += BesidePlan::kSettle;
    CHECK(whole.Read(0.0, 0.0, 0.0, now));
    whole.Began();
    whole.Ended(false, now);
    // It failed, and the blocks compiled by themselves still wait for it: owed
    // again at once, and begun no sooner than after any failure.
    whole.Owe();
    CHECK(!whole.Read(0.0, 0.0, 0.0, now));
    CHECK(!whole.Read(0.0, 0.0, 0.0, now + BesidePlan::kAfterFailure - 1ms));
    CHECK(whole.Read(0.0, 0.0, 0.0, now + BesidePlan::kAfterFailure));
}

TEST_CASE(beside_is_idle_where_none_runs_and_none_that_will_begin_is_owed) {
    BesidePlan whole(BesidePlan::kWholeApart, BesidePlan::Clock::duration::zero(), BesidePlan::kWholeNothingApart, BesidePlan::kNothingDoublings);
    auto now = t0;
    CHECK(whole.Idle());
    // Owed, then under way: not idle until it has ended.
    whole.Owe();
    CHECK(!whole.Idle());
    CHECK(!whole.Read(0.0, 0.0, 0.0, now));
    now += BesidePlan::kSettle;
    CHECK(whole.Read(0.0, 0.0, 0.0, now));
    whole.Began();
    CHECK(!whole.Owes());
    CHECK(!whole.Idle());
    whole.Ended(true, now);
    CHECK(whole.Idle());
    // Stopped from outside while one is owed: as a session begins.
    whole.Owe();
    whole.Stopped();
    CHECK(!whole.Owes());
    CHECK(whole.Idle());
    // One that failed three times in a row is tried no more: owed, it holds
    // nothing back, and never begins.
    for (int i = 0; i < BesidePlan::kFailures; i++) {
        CHECK(!whole.GaveUp());
        whole.Owe();
        CHECK(!whole.Idle());
        CHECK(!whole.Read(0.0, 0.0, 0.0, now));
        now += BesidePlan::kAfterFailure * (i + 1) + BesidePlan::kSettle;
        CHECK(whole.Read(0.0, 0.0, 0.0, now));
        whole.Began();
        whole.Ended(false, now);
    }
    whole.Owe();
    CHECK(whole.GaveUp());
    CHECK(whole.Owes());
    CHECK(whole.Idle());
    CHECK(!whole.Read(0.5, 0.0, 0.0, now + 1h));
}

TEST_CASE(beside_gives_up_after_three_failures_in_a_row) {
    BesidePlan plan;
    auto now = t0;
    const auto fail = [&] {
        CHECK(!plan.Read(0.5, 0.0, 0.0, now));
        CHECK(plan.Read(0.5, 0.0, 0.0, now + 2s));
        plan.Began();
        plan.Ended(false, now + 2s);
        now += 600s;
    };
    fail();
    fail();
    CHECK(!plan.GaveUp());
    // One that compiles in between: counted from the start again.
    CHECK(!plan.Read(0.5, 0.0, 0.0, now));
    CHECK(plan.Read(0.5, 0.0, 0.0, now + 2s));
    plan.Began();
    plan.Ended(true, now + 2s);
    now += 600s;
    fail();
    fail();
    CHECK(!plan.GaveUp());
    fail();
    CHECK(plan.GaveUp());
    CHECK(!plan.Read(0.5, 0.0, 0.0, now));
    CHECK(!plan.Read(0.5, 0.0, 0.0, now + 600s));
}

TEST_CASE(beside_ends_at_the_most_code_a_session_may_be_given) {
    BesidePlan plan;
    auto now = t0;
    // Compiled, each time a module short of the most: it goes on.
    CHECK(!plan.Read(0.5, 0.0, 0.0, now));
    now += BesidePlan::kSettle;
    for (int i = 0; i < 3; i++) {
        CHECK(plan.Read(0.5, 0.0, 0.0, now));
        plan.Began();
        plan.Loaded(BesidePlan::kMostBytes / 4);
        plan.Ended(true, now);
        CHECK(!plan.GaveUp());
        CHECK(!plan.Read(0.5, 0.0, 0.0, now));
        now += BesidePlan::kApart;
    }
    // The module that takes it to the most: no more in this session.
    CHECK(plan.Read(0.5, 0.0, 0.0, now));
    plan.Began();
    plan.Loaded(BesidePlan::kMostBytes / 4);
    plan.Ended(true, now);
    CHECK(plan.GaveUp());
    for (int i = 1; i < 100; i++)
        CHECK(!plan.Read(0.9, 0.9, 0.9, now + i * 60s));
}

TEST_CASE(beside_stopped_from_outside_is_no_failure) {
    BesidePlan plan;
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 2s));
    plan.Began();
    plan.Stopped();
    CHECK(!plan.Running());
    CHECK(!plan.GaveUp());
    CHECK(!plan.Read(0.5, 0.0, 0.0, t0 + 3s));
    CHECK(plan.Read(0.5, 0.0, 0.0, t0 + 5s));
    // And what waited is forgotten: a wait after there was nothing, one owed.
    BesidePlan whole(BesidePlan::kWholeApart, BesidePlan::Clock::duration::zero(), BesidePlan::kWholeNothingApart, BesidePlan::kNothingDoublings);
    CHECK(!whole.Read(0.5, 0.0, 0.0, t0));
    CHECK(whole.Read(0.5, 0.0, 0.0, t0 + 2s));
    whole.Nothing(t0 + 2s);
    whole.Owe();
    whole.Stopped();
    CHECK(!whole.Read(0.0, 0.0, 0.0, t0 + 3s));
    CHECK(!whole.Read(0.5, 0.0, 0.0, t0 + 3500ms));
    CHECK(whole.Read(0.5, 0.0, 0.0, t0 + 3500ms + BesidePlan::kSettle));
}

TEST_CASE(beside_asks_less_often_while_there_is_nothing_to_compile) {
    // The plan of the compiles of all the code met.
    BesidePlan plan(BesidePlan::kWholeApart, BesidePlan::Clock::duration::zero(), BesidePlan::kWholeNothingApart, BesidePlan::kNothingDoublings);
    auto now = t0;
    CHECK(!plan.Read(0.5, 0.0, 0.0, now));
    now += BesidePlan::kSettle;
    // Worth a compile all along, and nothing to take each time: the next asking
    // no sooner than the least time apart, then twice as long each time, up to
    // sixteen times it.
    for (int i = 0; i <= BesidePlan::kNothingDoublings + 2; i++) {
        CHECK(plan.Read(0.5, 0.0, 0.0, now));
        plan.Nothing(now);
        const auto apart = BesidePlan::kWholeNothingApart * (1 << std::min(i, BesidePlan::kNothingDoublings));
        CHECK(!plan.Read(0.5, 0.0, 0.0, now));
        CHECK(!plan.Read(0.5, 0.0, 0.0, now + apart - 1ms));
        now += apart;
    }
    CHECK(plan.Read(0.5, 0.0, 0.0, now));
    // One that finds something: from the least again.
    plan.Began();
    plan.Ended(true, now);
    CHECK(!plan.Read(0.5, 0.0, 0.0, now));
    now += BesidePlan::kWholeApart;
    CHECK(plan.Read(0.5, 0.0, 0.0, now));
    plan.Nothing(now);
    CHECK(!plan.Read(0.5, 0.0, 0.0, now));
    CHECK(!plan.Read(0.5, 0.0, 0.0, now + BesidePlan::kWholeNothingApart - 1ms));
    CHECK(plan.Read(0.5, 0.0, 0.0, now + BesidePlan::kWholeNothingApart));
}

namespace {

// `cores` cores of `threads` logical processors each, numbered on from `first`.
void AddCores(std::vector<LogicalProcessor>& all, uint32_t cores, uint32_t threads, uint32_t kind) {
    for (uint32_t c = 0; c < cores; c++) {
        const auto core = static_cast<uint32_t>(all.size());
        for (uint32_t t = 0; t < threads; t++)
            all.push_back({static_cast<uint32_t>(all.size()), core, kind});
    }
}

} // namespace

TEST_CASE(beside_is_kept_to_the_slower_cores) {
    // Six cores of two threads and eight slower ones: an i5-14600KF.
    std::vector<LogicalProcessor> all;
    AddCores(all, 6, 2, 1);
    AddCores(all, 8, 1, 0);
    CHECK(ProcessorsBeside(all) == (std::vector<uint32_t>{12, 13, 14, 15, 16, 17, 18, 19}));
}

TEST_CASE(beside_takes_a_third_of_cores_that_are_alike) {
    std::vector<LogicalProcessor> six, eight, four;
    AddCores(six, 6, 2, 0);
    AddCores(eight, 8, 1, 0);
    AddCores(four, 4, 2, 0);
    CHECK(ProcessorsBeside(six) == (std::vector<uint32_t>{8, 9, 10, 11}));
    CHECK(ProcessorsBeside(eight) == (std::vector<uint32_t>{6, 7}));
    CHECK(ProcessorsBeside(four) == (std::vector<uint32_t>{6, 7}));
}

TEST_CASE(beside_needs_three_cores_left_for_the_game) {
    std::vector<LogicalProcessor> two, three;
    AddCores(two, 2, 2, 0);
    AddCores(three, 3, 2, 0);
    CHECK(ProcessorsBeside(two).empty());
    CHECK(ProcessorsBeside(three).empty());
    CHECK(ProcessorsBeside({}).empty());
    // Two fast cores and eight slow ones: the slow ones cannot be told to be
    // the game's or the compile's, so there is none.
    std::vector<LogicalProcessor> small;
    AddCores(small, 2, 2, 1);
    AddCores(small, 8, 1, 0);
    CHECK(ProcessorsBeside(small).empty());
}
