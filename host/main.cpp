// SPDX-License-Identifier: GPL-3.0-or-later
//
// ps2n-host: boots a PS2 executable on the PCSX2 core without any user
// interface, captures what the program prints, and stops at a marker, a frame
// count or a time limit. It is the proof of concept's test bench: the same
// run can be repeated with different CPU providers and the outputs compared.
//
// With -window it is also where a game is played: the same machine in a
// window, at the console's speed, with sound, the keyboard and a controller.
//
// The start-up sequence follows pcsx2-gsrunner/Main.cpp of PCSX2 v2.9.198,
// Copyright 2002-2026 PCSX2 Dev Team, GPL-3.0+.

#include "disc.h"
#include "beside_plan.h"
#include "compile_at_menu.h"
#include "compile_beside.h"
#include "frame_pacing.h"
#include "host_state.h"
#include "menu.h"
#include "menu_sound.h"
#include "new_code_notice.h"
#include "profile.h"

// PS2Native's version: version.txt at the repository's root, which the build
// writes into this header (cmake/ps2n-inject.cmake).
#include "ps2n_version.h"
// PS2Native's changes to PCSX2's code this runtime is built with, by name
// (patches/pcsx2; cmake/ps2n-pcsx2-patches.cmake writes the header).
#include "ps2n_pcsx2_changes.h"
#include "selftest.h"
#include "game_settings.h"
#include "session_record.h"
#include "sync_trace.h"
#include "iop_report.h"
#include "vu_report.h"
#include "window.h"

#include "runtime/ee_provider.h"
#include "runtime/iop_provider.h"
#include "runtime/overlays.h"
#include "runtime/pcsx2_check.h"
#include "runtime/vu_interp.h"

#include "ps2n/iop_recomp.h"
#include "ps2n/r5900.h"
#include "ps2n/vu_recomp.h"
#include "runtime/rec_blocks.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <ctime>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#include "common/RedtapeWindows.h"
#else
#include <dlfcn.h>
#include <link.h>
#endif

#include "common/Console.h"
#include "common/CrashHandler.h"
#include "common/FileSystem.h"
#include "common/Image.h"
#include "common/ZipHelpers.h"
#include "common/MemorySettingsInterface.h"
#include "common/Path.h"
#include "common/StringUtil.h"
#include "common/Threading.h"

#include "fmt/format.h"

#include "pcsx2/PrecompiledHeader.h"

#include "pcsx2/Config.h"
#include "pcsx2/Counters.h"
#include "pcsx2/GS/GSUtil.h"
#include "pcsx2/GameDatabase.h"
#include "pcsx2/Host.h"
#include "pcsx2/INISettingsInterface.h"
#include "pcsx2/ImGui/ImGuiManager.h"
#include "pcsx2/Input/InputManager.h"
#include "pcsx2/MTGS.h"
#include "pcsx2/MTVU.h"
#include "pcsx2/PerformanceMetrics.h"
#include "pcsx2/R3000A.h"
#include "pcsx2/R5900.h"
#include "pcsx2/SIO/Pad/Pad.h"
#include "pcsx2/SIO/Pad/PadDualshock2.h"
#include "pcsx2/SPU2/defs.h"
#include "pcsx2/VMManager.h"
#include "pcsx2/VUmicro.h"

#if defined(PS2N_GAME_MODULE)

#include "runtime/game_module.h"

// The compiled code is in modules of its own beside the host
// (runtime/game_module.h), which main() (wmain() on Windows) loads before
// anything else. Their
// lists, put together in the modules' order, each ending with a null entry
// as below.
struct ModuleLists
{
	std::vector<const ps2n::ee::ImageInfo*> ee;
	std::vector<const ps2n::vu::ImageInfo*> vu;
	std::vector<const ps2n::iop::ImageInfo*> iop;
	std::vector<const ps2n::ee::ImageInfo*> ee_chosen; // of `ee`, those the EE's provider is given (ChooseEeImages)
};
static ModuleLists s_module_lists;
// Those of modules loaded while the machine runs, in the place of those in
// use (SwapGameModules; docs/adr/0082), each set kept until the program ends:
// the providers hold on to them, and compiled code of an earlier set may still
// be on the stack when it is put out of use.
static std::deque<ModuleLists> s_swapped_lists;
static bool SwapGameModules(const std::string& directory);
// The module compiled beside the game there, loaded, and what puts it in use
// beside those there are (docs/adr/0102).
static ps2n::host::compile_beside::Loaded LoadMoreModule(const std::string& path, bool whole, std::string* why);
static const ps2n::ee::ImageInfo* const* ps2n_images = nullptr;
static size_t ps2n_image_count = 0;
static const ps2n::vu::ImageInfo* const* ps2n_vu_images = nullptr;
static size_t ps2n_vu_image_count = 0;
static const ps2n::iop::ImageInfo* const* ps2n_iop_images = nullptr;
static size_t ps2n_iop_image_count = 0;

#else

// The executables compiled ahead of time that this host is linked with: a list
// the recompiler writes (tests/tests.cmake). The array ends with a null entry.
extern const ps2n::ee::ImageInfo* const ps2n_images[];
extern const size_t ps2n_image_count;

// The blocks of micro code compiled ahead of time that this host is linked
// with, listed the same way.
extern const ps2n::vu::ImageInfo* const ps2n_vu_images[];
extern const size_t ps2n_vu_image_count;

// The blocks of IOP code compiled ahead of time, likewise.
extern const ps2n::iop::ImageInfo* const ps2n_iop_images[];
extern const size_t ps2n_iop_image_count;

#endif

namespace
{
	// Guest calls become host calls in compiled code, so the CPU thread gets a
	// large stack. Compiled code may use all of it but the reserve, which is
	// for the core underneath and for what compiled code calls.
	constexpr u32 kCpuThreadStackSize = 64 * 1024 * 1024;
	constexpr u32 kCpuThreadStackReserve = 16 * 1024 * 1024;

	enum ExitCode : int
	{
		EXIT_MARKER = 0, // the guest printed the stop marker, or the window was closed
		EXIT_ERROR = 1, // the machine could not be set up or booted
		EXIT_FRAME_LIMIT = 2, // the frame limit passed first
		EXIT_TIME_LIMIT = 3, // the wall-clock limit passed first
		EXIT_USAGE = 4,
	};

	enum class EEProvider
	{
		Jit, // PCSX2's EE recompiler
		Interp, // PCSX2's EE interpreter
		Ps2n, // PS2Native's provider (runtime/ee_provider.h)
	};

	const char* EEProviderName(EEProvider provider)
	{
		switch (provider)
		{
			case EEProvider::Jit: return "jit";
			case EEProvider::Interp: return "interp";
			default: return "ps2n";
		}
	}

	// What PS2Native's IOP provider did, and what it had to interpret, written
	// for the recompiler where the run asked for that.
	void ReportIop();

	// How the blocks of micro code were carried out on PS2Native's VU provider:
	// compiled ahead of time, or interpreted (`which`: bit 0 VU0, bit 1 VU1).
	void ReportVuPlans(u32 which)
	{
		for (int vu = 0; vu < 2; vu++)
		{
			if (!(which & (1u << vu)))
				continue;
			const ps2n::vu::PlanStats st = ps2n::vu::Plans(vu);
			if (!st.plans)
				continue;
			std::fprintf(stderr,
				"ps2n-host: VU%d's blocks of micro code: %llu different ones as they are carried out (%llu steps); %llu of them compiled "
				"ahead of time (this host has %zu), which ran %llu times; %llu interpreted, which ran %llu times, %llu of their "
				"steps by the function made for those that write x, y and z and update no flag\n",
				vu, static_cast<unsigned long long>(st.plans), static_cast<unsigned long long>(st.steps),
				static_cast<unsigned long long>(st.compiled), ps2n::vu::CompiledBlockCount(vu),
				static_cast<unsigned long long>(st.compiledRuns), static_cast<unsigned long long>(st.interpreted),
				static_cast<unsigned long long>(st.interpretedRuns), static_cast<unsigned long long>(st.xyzSteps));
		}
	}

	struct Options
	{
		std::string boot_path; // the ELF or disc image to boot
		std::string bios_path; // the BIOS image file
		std::string data_dir; // private data directory; never PCSX2's own
		std::string out_path; // where the guest's console output goes
		std::string times_path; // where it goes with the frame and EE cycle count of every line
		std::string log_path; // where the core's whole log goes
		std::string marker = "-- TEST END";
		EEProvider ee = EEProvider::Jit;
		bool clock_fixed = true; // the console's clock starts at a fixed time, not at the host's time of day
		std::optional<ps2n::host::session::Clock> clock_at; // -clock <date and time>, or a replay's
		std::string record_dir; // with -window: where the session is written down to be run again
		std::string sessions_dir; // with -window: each session written down in a folder of its own in this one (-sessions)
		bool make_session_folder = false; // record_dir is that folder, to be made when the machine can be set up
		std::string window_title; // with -window: the window's title, whatever the game is (-title)
		std::string input_path; // a session written down, to run again (-input)
		std::string memcards_dir; // without -window: the memory cards to put in the slots (Mcd001.ps2, Mcd002.ps2)
		bool patch_widescreen = false; // apply the game's widescreen patch (-patches; the default with -window)
		bool patch_fps = false; // and its frame-rate patch (the same)
		bool packaged = false; // the game's own settings file and patch file are in the data folder, as the wizard leaves them (-packaged)
		std::string patch_archive; // the PCSX2 archive of patches the game's patch file is taken from (-patch-archive)
		int ee_cycle_rate = 0; // PCSX2's EE cycle rate setting (-ee-cycle-rate): 0 its default, 1 to 3 an overclock
		bool ee_cycle_rate_given = false; // then a patch's note does not change it
		// PCSX2's settings given for this run (-pcsx2-setting), "<section>/<key>=<value>" each, in the order given: a
		// replayed session's first, then the options'
		std::vector<std::string> pcsx2_settings;
		bool clock_given = false;
		bool iop_jit = true;
		bool iop_ps2n = false; // PS2Native's IOP provider in the place of the core's
		bool iop_static = true; // whether it runs the blocks compiled ahead of time that the host has
		std::string iop_capture_path; // where the blocks it had to interpret are written, for the recompiler
		std::string iop_functions_ran_path; // where the compiled blocks that ran are written, as the linker names their functions
		bool vu_jit = true;
		// VU1 carried out on PCSX2's own VU thread, or on the CPU thread (-pcsx2-vu-thread [on|off]). Not given: as
		// the settings have it where a game is played in a window, on the CPU thread in every other run.
		std::optional<bool> pcsx2_vu_thread;
		u32 vu_ps2n = 0; // bit 0 VU0, bit 1 VU1: PS2Native's VU provider in the place of the core's
		std::string vu_programs_path; // where that provider writes a line for each program it records
		bool vu_static = true; // whether it runs the blocks compiled ahead of time that the host has
		std::string vu_capture_path; // where the plans of the blocks it had to interpret are written, for the recompiler
		std::string vu_step_counts_path; // where how often its interpreter carried out each kind of step is written
		// The interpreters carry code out by their own forms of it (the default), or by their loops, the reference
		// (-interpreters reference; docs/adr/0080): the EE's, the VUs', or both; or the VUs' without their steps'
		// functions made for the steps' modes and for two steps one after the other, or without the latter alone.
		bool ee_interpreter_reference = false;
		bool vu_interpreter_reference = false;
		bool vu_interpreter_generic = false;
		bool vu_interpreter_unpaired = false;
		bool vu_require_compiled = false; // the self-test fails if a block of micro code had to be interpreted
		bool iop_require_compiled = false; // and if a block of IOP code had to be
		GSRendererType renderer = GSRendererType::Null;
		u32 max_frames = 3600;
		u32 max_seconds = 60;
		bool echo = false; // copy the core's log to this process's console
		bool selftest = false; // run the self-test instead of a program
		bool static_code = true; // with -ee ps2n: run code compiled ahead of time where there is some
		bool bios_static = true; // and of that, the BIOS's, when the host has it for the machine's ROM
		bool call_sites = true; // compiled code makes a call through a register itself where dispatch() found its target before
		std::string capture_path; // where the block starts that had to be interpreted are written
		std::string bios_capture_path; // where the block starts formed in the BIOS are written
		std::string functions_ran_path; // where the compiled functions whose code ran are written, as the linker names them
		std::string trace_path; // where the record of event tests is written
		std::string trace_against_path; // an earlier run's record, to compare this run with
		std::optional<u64> trace_detail_from; // the event test from which the record includes the registers
		std::string sync_path; // where the record of sync points is written (sync_trace.h)
		std::string sync_against_path; // an earlier run's record of them, to compare this run with
		std::optional<u64> sync_detail_from; // the sync point from which the record includes the registers
		std::optional<u64> stack_budget; // host stack compiled code may use, when not the default
		std::string image_id; // the one compiled image to use, when not all of them
		bool host_fs = false; // let the guest open files beside its executable ("host:")
		u32 upscale = 1; // internal resolution, for the hardware renderers (3 with -window unless given)
		u32 window_width = 1920; // with -window: the area the picture goes into, at a display scaling of 100%;
		u32 window_height = 1080; // a window that would not fit on its screen covers the screen instead
		u32 settle_frames = 0; // frames to run on after the marker before stopping
		std::string frame_path; // where the last displayed frame is written, as an image
		u32 frame_every = 0; // when not zero: the frame on display is also fingerprinted every so many frames
		std::string pad_path; // a script of controller input for port 1
		std::string pace_path; // -pace: the pace written down in a run without a window too (KeepPace)
		u32 pace_from = 1; // first frame boundary for individual intervals, independent of KeepPace
		std::string pace_intervals_path; // -pace-intervals: every interval -pace measured, with the frame it ends at
		u32 console_pace_from = 0; // -console-pace-from: a run without a window held to the console's pace from this frame
		std::string profile_path; // where the report of where the CPU thread's time went is written
		std::string sample_profile_path; // where the same samples are written as a sampled profile of the compiled code, for clang
		std::string code_size_path; // where the report of how much host code the compiled images became is written
		std::string menu_sounds_dir; // -menu-sounds: where the menu's sounds are written as WAV files (host/menu_sound.h)
		u32 profile_from = 1; // the frame from which the profile looks (startup left out when later than 1)
		std::string vu_report_path; // where the report of what the vector units ran is written (vu_report.h)
		std::string iop_report_path; // where the report of what the IOP ran is written (iop_report.h)
		std::vector<u32> marks; // frames at which the wall-clock time is noted, for the report
		bool fast_cores = false; // keep the run on the processor's fastest cores, so that its time repeats
		bool progress = false; // say how far the run has got, every 60 frames (a game's folder counting, ADR 0045)
		bool met = false; // with -progress: how much code the run has met so far too (-progress met; docs/adr/0080)
		std::string stop_path; // with -progress: the run ends, as at its frame limit, once this file is there
		u32 swap_frame = 0; // -swap-modules: at this frame, the modules of compiled code in swap_dir put in place of those in use
		u64 swap_event = 0; // -swap-modules-event: the same at this event test
		u64 add_event = 0; // -add-images-event: images withheld, then put in use beside the others; the IOP's at this event test
		std::string swap_dir;
		std::vector<u32> compile_frames; // -compile-at: at these frames, what a compile at the menu does (docs/adr/0082), for checks
		std::optional<bool> compile_beside; // -compile-beside: what is met for the first time compiled beside the game
		                                    // (docs/adr/0102); left out, in a window
		bool window = false; // play in a window: the console's speed, sound, the keyboard, a controller, a memory card
		bool mute = false; // with -window: no sound
		bool osd = false; // with -window: let the core draw its messages and figures over the picture
		ps2n::selftest::Options selftest_options;
	};

	// The window's title before the core knows the game, and after its name
	// once it does (docs/adr/0012-ps2native-branding-not-pcsx2s.md).
	constexpr const char* kWindowTitle = "PS2Native";


	Options s_options;
	ps2n::host::session::Clock s_clock_used{}; // what the console's clock was set to when the machine started
	std::string s_patch_line; // what was done about the game's patches, for the report
	MemorySettingsInterface s_settings;

	// The guest's console output, one line per entry, in the order the core
	// logged it. EE lines and IOP lines are told apart by the colour the core
	// gives them.
	std::mutex s_guest_mutex;
	std::vector<std::string> s_guest_lines;

	// For each of those lines, when the core logged it: frames shown so far,
	// and the EE's cycle count.
	struct GuestLineTime
	{
		u32 frames;
		u64 cycle;
	};
	std::vector<GuestLineTime> s_guest_times;

	std::atomic<bool> s_marker_seen{false};
	std::atomic<bool> s_time_limit_passed{false};
	std::atomic<bool> s_close_requested{false}; // the window's close button
	std::atomic<u32> s_shot_requested{0}; // a check asked for the picture on display, by this number (0: none)
	std::atomic<bool> s_cpu_thread_done{false};
	std::atomic<int> s_exit_code{EXIT_ERROR};

	// CPU thread only.
	std::thread::id s_cpu_thread_id;
	u32 s_frames = 0;
	bool s_stop_requested = false;
	bool s_provider_replaced = false;
	bool s_vu_unsupported = false; // PS2Native's VU interpreter met what it does not carry out yet
	bool s_iop_unsupported = false; // PS2Native's IOP provider met what it does not carry out

	std::mutex s_queue_mutex;
	std::deque<std::function<void()>> s_queue;

	// The frame on display when the run was stopped: its size and fingerprint,
	// in words, for the report. Before it, the same for the frames looked at
	// along the way (-frame-every). CPU thread only.
	std::string s_frame_line;
	std::vector<std::string> s_frame_lines;
	u32 s_frames_since_marker = 0;

	// The same for the sound: a fingerprint of the sound hardware when the run
	// was stopped and, before it, at the frames looked at along the way.
	std::string s_sound_line;
	std::vector<std::string> s_sound_lines;

	// Scripted controller input (-pad): what the controller in port 1 is made
	// to report from a given frame on, in frame order, and how far the run has
	// got in it. CPU thread only once the machine runs.
	struct PadEvent
	{
		u32 frame;
		u32 input; // PadDualshock2::Inputs
		float value; // 0 released, 1 fully pressed or pushed
	};
	std::vector<PadEvent> s_pad_events;
	size_t s_pad_next = 0;

	// With -window: the controllers connected since the last frame, to be given
	// to the players at the next (GiveControllers). Under s_queue_mutex.
	std::vector<std::string> s_controllers_connected;

	// Whether port 2 has a controller in it, for a second player
	// (docs/adr/0064): put in between two frames once player 2 has something to
	// play with, or where a session run again had one put in; there until the
	// run ends. CPU thread only.
	bool s_port2_connected = false;

	// With -window: when the first and the latest frame were shown, to report
	// the pace the session kept. CPU thread only.
	std::chrono::steady_clock::time_point s_first_frame_time;
	std::chrono::steady_clock::time_point s_latest_frame_time;

	// With -window: how often the menu over the game was opened, and for how
	// long in all. The frames' times leave that out (s_latest_frame_time is the
	// time played), so that the pace a session writes down is the game's, not
	// the menu's (docs/adr/0060). CPU thread only.
	u32 s_menu_opened = 0;
	u32 s_reboots = 0;
	std::chrono::steady_clock::duration s_menu_time{0};
	// When the last frame began (steady_clock's count): whether the game runs its
	// frames, for the window's close button (OnWindowCloseRequested). Any thread.
	std::atomic<long long> s_last_frame_ns{0};
	std::string s_game_title; // the game's name, as the core found it on the disc (OnGameChanged), for the menu

	// What WatchNewCode saw of code met for the first time, interpreted, for the
	// run's report: how many half seconds it looked at, in how many of them a
	// processor ran such code and the first of those, the most of each
	// processor's work interpreted in one, in how many readings the game was
	// behind the console's pace while it ran such code, and how often the notice
	// was due (host/new_code_notice.h) and shown. CPU thread only.
	struct NewCodeSeen
	{
		u32 halves = 0;
		u32 over = 0;
		u32 first_over = 0; // the frame, 0 for none
		double most_ee = 0.0, most_iop = 0.0, most_vu = 0.0; // fractions of the work
		u32 behind = 0;
		u32 due = 0;
		u32 shown = 0;
	} s_new_code;

	// What the processors have done since the start, and how much of it was
	// interpreted (NewCodeCounts): for the notice and for the pace a session
	// kept. CPU thread only.
	struct NewCodeCounts
	{
		u64 ee = 0, ee_interpreted = 0; // EE cycles
		u64 ee_new = 0; // pieces of the EE's code met for the first time, recorded for the next compile (ee::Stats::new_code)
		u64 iop = 0, iop_interpreted = 0; // blocks begun
		u64 vu = 0, vu_interpreted = 0; // blocks carried out
	};

	// With a session written down in a window: the pace it kept (KeepPace),
	// written every kPaceEvery frames into pace.txt beside its input.txt, and the
	// worst of it for the run's report (docs/adr/0055). CPU thread only.
	constexpr u32 kPaceEvery = 300;
	struct Pace
	{
		std::FILE* file = nullptr;
		std::string path;
		// The stretch being measured: where it began, the frame before, the
		// longest frame of the CPU thread and the longest PCSX2 showed, and what
		// the processors had done when it began.
		std::chrono::steady_clock::time_point start, previous;
		u32 start_frame = 0;
		double longest = 0.0; // milliseconds
		float longest_shown = 0.0f; // milliseconds (PerformanceMetrics: the GS thread's frames)
		double game_pictures = 0.0; // the game's own new pictures to each frame shown, summed over the samples
		u32 game_samples = 0;
		NewCodeCounts counts;
		// The worst of the session.
		u32 stretches = 0, behind = 0; // behind: under 99% of the console's frames a second
		double slowest = 0.0;
		u32 slowest_at = 0;
		double fewest_pictures = 0.0; // the game's own, a second, at the console's pace
		u32 fewest_pictures_at = 0;
		double longest_all = 0.0;
		u32 longest_at = 0;
		float longest_shown_all = 0.0f;
		u32 longest_shown_at = 0;
	} s_pace;

	// Only explicit -pace collects individual intervals. An ordinary game
	// continues to write just the 300-frame stretches beside the session.
	std::optional<ps2n::host::FramePacing> s_frame_pacing;

	void InterruptFramePacing()
	{
		if (s_frame_pacing)
			s_frame_pacing->Interrupt();
	}

	void ReportFramePacing()
	{
		if (!s_options.pace_intervals_path.empty())
		{
			// Every interval measured, in the frames' order (-pace-intervals).
			std::FILE* f = FileSystem::OpenCFile(s_options.pace_intervals_path.c_str(), "wb");
			if (!f)
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.pace_intervals_path.c_str());
			else
			{
				std::fputs("# Every interval -pace measured (ps2n-host -pace-intervals): the frame it ends at, its milliseconds.\n", f);
				s_frame_pacing->ForEachInterval([f](u32 frame, double ms) { std::fprintf(f, "%u %.4f\n", frame, ms); });
				std::fclose(f);
			}
		}
		const auto p = s_frame_pacing->Finish();
		if (!p.samples)
		{
			std::fprintf(stderr, "ps2n-host: frame pacing: samples=0 skipped=%zu unavailable\n", p.skipped);
			return;
		}
		std::fprintf(stderr,
			"ps2n-host: frame pacing: samples=%zu skipped=%zu"
			" p50_ms=%.4f p95_ms=%.4f p99_ms=%.4f p99_9_ms=%.4f low_1_fps=%.3f low_0_1_fps=%.3f"
			" low_1_n=%zu low_0_1_n=%zu longest_ms=%.4f longest_at=%u\n",
			p.samples, p.skipped, p.p50_ms, p.p95_ms, p.p99_ms, p.p99_9_ms, p.low_1_fps, p.low_0_1_fps,
			p.low_1_n, p.low_0_1_n, p.longest_ms, p.longest_at);
	}

	// When the host started, when the profile began looking (-profile-from),
	// and the wall-clock time at the frames asked for with -mark, in seconds
	// since the host started. CPU thread only, after the start.
	const std::chrono::steady_clock::time_point s_host_start = std::chrono::steady_clock::now();
	std::chrono::steady_clock::time_point s_profile_start_time;
	std::vector<std::pair<u32, double>> s_frame_marks;

	// With -mark, the processor time the threads that carry a run have used
	// by each of those frames, in seconds: the CPU thread; PCSX2's VU thread,
	// where VU1 is on it; and the GS thread. A run's time is the time of
	// whichever of them the others wait for, and the wall-clock time alone
	// does not say which (docs/adr/0075). The core keeps the threads' handles
	// and their time (its own figures of processor use are made of them:
	// pcsx2/PerformanceMetrics.cpp). CPU thread only.
	struct ThreadSeconds
	{
		u32 frame = 0;
		double cpu = 0.0;
		double vu = 0.0;
		double gs = 0.0;
	};
	Threading::ThreadHandle s_cpu_thread_handle;
	ThreadSeconds s_latest_thread_seconds;
	std::vector<ThreadSeconds> s_thread_marks;

	ThreadSeconds ThreadSecondsAt(u32 frame)
	{
		const u64 ticks = Threading::GetThreadTicksPerSecond();
		const auto seconds = [ticks](const Threading::ThreadHandle& thread) {
			return (thread && ticks) ? static_cast<double>(thread.GetCPUTime()) / static_cast<double>(ticks) : 0.0;
		};
		return {frame, seconds(s_cpu_thread_handle), THREAD_VU1 ? seconds(vu1Thread.GetThreadHandle()) : 0.0, seconds(MTGS::GetThreadHandle())};
	}

	// The workload a benchmark program is running, and what has been measured.
	std::string s_bench_name;
	std::chrono::steady_clock::time_point s_bench_start;
	u64 s_bench_start_cycle = 0;
	std::vector<std::string> s_bench_lines;

	void PrintUsage()
	{
		std::fputs("ps2n-host, the runtime of PS2Native " PS2N_VERSION "\n", stderr);
		// How PCSX2's core in it was built (docs/adr/0050): a run that is timed as
		// stock PCSX2 is one on a runtime that says "as PCSX2 has it".
		if (PS2N_PCSX2_CHANGES[0] != '\0')
			std::fputs("PCSX2's core in it has PS2Native's changes: " PS2N_PCSX2_CHANGES "\n", stderr);
		else
			std::fputs("PCSX2's core in it is as PCSX2 has it, with none of PS2Native's changes\n", stderr);
		std::fputs(
			"\n"
			"Usage: ps2n-host -bios <file> -data <dir> [options] <file.elf | disc image>\n"
			"\n"
			"  -bios <file>       PS2 BIOS image. It is opened read-only.\n"
			"  -data <dir>        Private data directory for logs and caches.\n"
			"  -out <file>        Write the program's console output here.\n"
			"  -times <file>      Write it here as well with, before each line, the number\n"
			"                     of frames shown and the EE's cycle count when the line\n"
			"                     was printed: to see where two runs part in time.\n"
			"  -log <file>        Write the core's whole log here.\n"
			"  -ee jit|interp|ps2n  PCSX2's EE recompiler, its interpreter, or PS2Native's\n"
			"                     own EE provider (default jit).\n"
			"  -iop jit|interp    PCSX2's IOP recompiler or interpreter (default jit).\n"
			"  -clock fixed|host|<date and time>  What the console's clock is set to\n"
			"                     when the machine starts: one fixed time (2020-03-04,\n"
			"                     midnight), so that two runs are the same machine; this\n"
			"                     computer's time of day; or a time given as\n"
			"                     2026-11-14T23:45:07. Default fixed; host with -window;\n"
			"                     with -input, the session's.\n"
			"  -record <dir>      With -window: write the session down in <dir>/input.txt,\n"
			"                     to be run again (host/session_record.h): the controllers\n"
			"                     frame by frame (port 2's from the frame it was put in),\n"
			"                     the clock it started at, its patches and the EE cycle\n"
			"                     rate it was given, and a fingerprint of the registers\n"
			"                     every 50 frames. The memory\n"
			"                     cards and the NVRAM it began with go beside it\n"
			"                     (game.ps1 -Play copies them there; -sessions does it).\n"
			"  -sessions <dir>    With -window: write each session down in a folder of its\n"
			"                     own in <dir>, named after the time it began (-record\n"
			"                     there), with the memory cards and the NVRAM it began with\n"
			"                     beside it, and what it had to interpret (-capture,\n"
			"                     -bios-capture, -vu-capture, -iop-capture there, for the\n"
			"                     providers that are PS2Native's) and the compiled\n"
			"                     functions that ran (-functions-ran, -iop-functions-ran):\n"
			"                     what a game's folder does.\n"
			"  -title <text>      With -window: the window's title, whatever the game is.\n"
			"  -settings <file>   Read options from <file>, one to a line (a line beginning\n"
			"                     with # is left out), in the place of this one; %GAME% in\n"
			"                     them is the folder <file> is in. Started with no options\n"
			"                     at all, the host reads settings.txt beside it, where there\n"
			"                     is one: a game's folder (docs/app-log.md, P4.4).\n"
			"  -input <file>      Run a session written down with -record again, without a\n"
			"                     window: its controllers, its clock, its number of frames,\n"
			"                     its patches and its EE cycle rate, unless -clock,\n"
			"                     -frames, -patches or -ee-cycle-rate say otherwise.\n"
			"                     Reports whether the run is the session at every\n"
			"                     fingerprint.\n"
			"  -patches none|widescreen,fps  Apply the game's widescreen patch and its\n"
			"                     frame-rate patch (the group of its patch file whose name\n"
			"                     says FPS; none where several do), where PCSX2's archive\n"
			"                     has them (-patch-archive), with the EE overclock a\n"
			"                     group applied asks for in its note (130% where it names\n"
			"                     no figure), unless -ee-cycle-rate is given. Default\n"
			"                     none; both with -window.\n"
			"  -patch-archive <zip>  PCSX2's archive of patches (patches.zip of an installed\n"
			"                     PCSX2), from which the game's own patch file is taken\n"
			"                     into the run's data folder when the game has booted.\n"
			"  -packaged          A game's folder the wizard made (docs/adr/0032): the\n"
			"                     game's own settings file (PCSX2's, in the data folder's\n"
			"                     gamesettings) and its patch file (in patches) say how it\n"
			"                     is played, over PS2Native's defaults for a game\n"
			"                     (host/game_settings.h), the widescreen patch among them;\n"
			"                     no archive is read. A session is written down with both\n"
			"                     beside it, and run again with them.\n"
			"  -ee-cycle-rate <n> PCSX2's EE cycle rate setting, -3 to 3: 0 its default, 1,\n"
			"                     2 and 3 its overclock of 130%, 180% and 300%, -1 to -3\n"
			"                     75%, 60% and 50%; given, a patch does not change it.\n"
			"  -pcsx2-setting <section>/<key>=<value>  One of PCSX2's settings for this run,\n"
			"                     named as in PCSX2's settings file\n"
			"                     (EmuCore/Speedhacks/WaitLoop=false): to run stock PCSX2\n"
			"                     and PS2Native at a setting a game's own settings may\n"
			"                     give, and compare the two (docs/adr/0069). Once for each\n"
			"                     setting. Not for what the host sets itself, as its own\n"
			"                     options say (the providers, the EE cycle rate, VU1's\n"
			"                     thread, the clock, the sound, the log); a game's own\n"
			"                     settings file is read over them. A session written down\n"
			"                     keeps them, and is run again with them.\n"
			"  -memcards <dir>    Without -window: put Mcd001.ps2 and Mcd002.ps2 from <dir>\n"
			"                     in the two slots, and where <dir> lacks one, a new card,\n"
			"                     as a window makes. The run writes to them: give it copies.\n"
			"  -iop-ps2n          Run the IOP's code on PS2Native's IOP provider, which\n"
			"                     follows PCSX2's IOP recompiler (runtime/iop_provider.h):\n"
			"                     by the blocks compiled ahead of time that this host has,\n"
			"                     and by its interpreter elsewhere. The run stops with an\n"
			"                     error at what it does not carry out.\n"
			"  -iop-static on|off With -iop-ps2n: run the blocks of IOP code compiled ahead\n"
			"                     of time that this host has (default on). Off, PS2Native's\n"
			"                     IOP interpreter carries every block out.\n"
			"  -iop-capture <file>  With -iop-ps2n: write what the recompiler needs to\n"
			"                     compile the blocks of IOP code that had to be interpreted\n"
			"                     (ps2n-recomp iop).\n"
			"  -iop-functions-ran <file>  With -iop-ps2n: write the compiled blocks of IOP\n"
			"                     code that ran, those that ran most first, one to a line\n"
			"                     by the name the linker knows their functions by\n"
			"                     (lld-link /order).\n"
			"  -vu jit|interp     PCSX2's VU recompilers or interpreters (default jit).\n"
			"  -pcsx2-vu-thread [on|off]  VU1 carried out on PCSX2's own VU thread (its\n"
			"                     \"MTVU\" setting; on where nothing follows), or on the CPU\n"
			"                     thread: by PCSX2's VU recompiler, or by PS2Native's VU\n"
			"                     provider with -vu-ps2n 1 or both (docs/adr/0051). Not\n"
			"                     given: with -window as the settings have it, which is\n"
			"                     PCSX2's default (on where there are three processor cores\n"
			"                     or more) unless the game's own settings or PCSX2's game\n"
			"                     database say otherwise; in every other run on the CPU\n"
			"                     thread, so that runs repeat and can be compared. Not on\n"
			"                     with -sync, -sync-against, -trace, -trace-against or\n"
			"                     -vu-report.\n"
			"  -vu-ps2n 0|1|both  Run VU0's, VU1's or both VUs' micro programs on\n"
			"                     PS2Native's VU provider, which follows PCSX2's VU\n"
			"                     recompiler (runtime/vu_interp.h): by the blocks compiled\n"
			"                     ahead of time that this host has, and by its interpreter\n"
			"                     elsewhere. The run stops with an error at what it does\n"
			"                     not carry out yet.\n"
			"  -vu-programs <file>  With -vu-ps2n: write a line for each micro program it\n"
			"                     records, as PCSX2's recompiler writes them to its log.\n"
			"  -vu-static on|off  With -vu-ps2n: run the blocks of micro code compiled ahead\n"
			"                     of time that this host has (default on). Off, PS2Native's\n"
			"                     VU interpreter carries every block out.\n"
			"  -vu-capture <file>  With -vu-ps2n (or -selftest): write what the recompiler\n"
			"                     needs to compile the blocks of micro code that had to be\n"
			"                     interpreted (ps2n-recomp vu).\n"
			"  -vu-step-counts <file>  With -vu-ps2n: write how often the VU interpreter\n"
			"                     carried out each kind of step, for measuring it.\n"
			"  -look-ahead <how>  Whether an event test looks ahead for a loop the program\n"
			"                     only waits in, whose times round up to the next event then\n"
			"                     pass at once: on (default; seldom, while there are none),\n"
			"                     off (the run is the same), or places: always, for checks;\n"
			"                     the report says where, and each wait known again is looked\n"
			"                     at all the same: one that is none ends the run as failed.\n"
			"  -syscalls-in-place <how>  Whether the kernel's handler of a system call is run\n"
			"                     where compiled code made the call, which then goes on in\n"
			"                     place: on (default) or off (the run is the same; every\n"
			"                     system call leaves compiled code, as before).\n"
			"  -interpreters <ways>  PS2Native's interpreters carry code out as they did\n"
			"                     before they had ways of their own to go faster, the\n"
			"                     reference those ways are held to: reference (all of\n"
			"                     them), reference-ee, reference-vu; or generic-vu, the\n"
			"                     VUs' steps each by its own function, none made for its\n"
			"                     modes or for two steps; or unpaired-vu, none made for\n"
			"                     two steps. Several separated by commas.\n"
			"  -static on|off     With -ee ps2n: run code compiled ahead of time where there\n"
			"                     is some for the executable (default on). Off, PS2Native's\n"
			"                     interpreter runs everything.\n"
			"  -capture <file>    With -ee ps2n: write what the recompiler needs to compile\n"
			"                     what had to be interpreted: the addresses inside the\n"
			"                     executable at which a block was interpreted, and the code\n"
			"                     found in memory where a function had been compiled from\n"
			"                     other code.\n"
			"  -bios-capture <file>  With -ee ps2n: write the addresses in the BIOS at which\n"
			"                     the interpreter formed a block, in the form of a capture\n"
			"                     file's entries.\n"
			"  -functions-ran <file>  With -ee ps2n: write the compiled functions whose code\n"
			"                     ran, in the order they first did, one to a line by the\n"
			"                     name the linker knows them by (lld-link /order).\n"
			"  -bios-static on|off  With -ee ps2n and -static on: run the BIOS's code\n"
			"                     compiled ahead of time, when this host has it for the\n"
			"                     machine's ROM (default on). Off, the interpreter runs the\n"
			"                     BIOS.\n"
			"  -call-sites on|off  With -ee ps2n: compiled code makes a call through a\n"
			"                     register itself where the runtime found its target\n"
			"                     before (default on). Off, every such call goes through\n"
			"                     the runtime's dispatcher: to time the two in one build.\n"
			"  -image <id>        With -ee ps2n: of the compiled images this host is linked\n"
			"                     with, use only the one with this id.\n"
			"  -trace <file>      With -ee ps2n: write one line per event test (its number,\n"
			"                     the PC, the cycle count, a fingerprint of the registers).\n"
			"  -trace-against <file>  With -ee ps2n: compare this run's event tests with\n"
			"                     the file an earlier run wrote with -trace, and stop with\n"
			"                     an error at the first that differs.\n"
			"  -trace-detail <n>  With -trace: from event test n on, write the registers too.\n"
			"  -sync <file>       With any -ee: write one line for every moment the core lets\n"
			"                     the IOP catch up with the EE (a sync point): where the EE\n"
			"                     is, its cycle count, its registers folded. A stock run can\n"
			"                     write it too, so it is what compares a run with stock.\n"
			"  -sync-against <file>  Compare this run's sync points with the file an\n"
			"                     earlier run wrote with -sync, and report the first that\n"
			"                     differs in place or time and the first in registers.\n"
			"  -sync-detail <n>   With -sync: from sync point n on, write the registers too.\n"
			"  -stack-budget <n>  With -ee ps2n: bytes of host stack compiled code may use\n"
			"                     before its frames are abandoned (default: most of the\n"
			"                     CPU thread's stack). 0 abandons them at every event test,\n"
			"                     which must not change a run.\n"
			"  -hostfs            Let the program open files on this computer through the\n"
			"                     core's \"host:\" device, relative to its executable. Off\n"
			"                     unless given: only for programs you trust.\n"
			"  -window            Play: the machine in a window, at the console's speed, with\n"
			"                     sound, a memory card in the data directory, and the pad in\n"
			"                     port 1 on the keyboard and on the first controller, all as\n"
			"                     PCSX2 sets them up by default. The second controller is\n"
			"                     player 2's: a pad is put into port 2 for it when it\n"
			"                     connects, and stays. Keys: arrows (d-pad), W A S D\n"
			"                     (left stick), T F G H (right stick), I J K L (triangle,\n"
			"                     square, cross, circle), Q E (L1 R1), 1 3 (L2 R2), 2 4 (L3\n"
			"                     R3), Return (start), Backspace (select). Alt+Enter or F11\n"
			"                     covers the screen, where the pointer hides once it has\n"
			"                     been still for 2 s, or at a click, until it moves. Esc\n"
			"                     opens PS2Native's menu over the game, which waits\n"
			"                     meanwhile: Resume, Controls (each player's keys and\n"
			"                     controller, kept in the data directory's\n"
			"                     inputprofiles\\controls.ini), Graphics card, Reboot, Quit;\n"
			"                     the last two, and the window's close button, ask first.\n"
			"                     The picture is drawn on Vulkan at three times the\n"
			"                     console's resolution, into an area of 1920 by 1080, which\n"
			"                     covers the screen where a window that size would not fit\n"
			"                     (-renderer, -upscale, -window-size). The run ends when the\n"
			"                     window is closed; -frames and -seconds only apply when\n"
			"                     given. Windows only.\n"
			"  -window-size <w>x<h>  With -window: the area the picture goes into, at a\n"
			"                     display scaling of 100% (default 1920x1080).\n"
			"  -mute              With -window: no sound.\n"
			"  -osd               With -window: let the core draw its messages and performance\n"
			"                     figures over the picture, as PCSX2 shows them. Off unless\n"
			"                     given: a game shows none of it.\n"
			"  -renderer <name>   GS renderer: null (nothing is drawn; the default without a\n"
			"                     window), sw (PCSX2's software renderer), vulkan, opengl,\n"
			"                     dx11, dx12, auto (the one PCSX2 chooses for this computer).\n"
			"                     With -window the default is vulkan. Without a window\n"
			"                     nothing is shown; the last displayed frame is\n"
			"                     fingerprinted.\n"
			"  -upscale <n>       Internal resolution multiplier for a hardware renderer\n"
			"                     (default 1, and 3 with -window: about 1080p).\n"
			"  -frame <file>      Write the last displayed frame to this image file (.png).\n"
			"  -frame-every <n>   Fingerprint the frame on display every n frames as well,\n"
			"                     to see where two runs show different pictures. With\n"
			"                     -frame, each is also written, with its frame number in\n"
			"                     the file name. The sound hardware (its registers and its\n"
			"                     memory, which holds what it last mixed) is fingerprinted\n"
			"                     at the same frames, and always at the last one.\n"
			"  -settle <n>        Run this many frames on after the marker line before\n"
			"                     stopping, so that what was drawn last is displayed.\n"
			"  -pace <file>       Write down the pace the run keeps, every 300 frames, as a\n"
			"                     session in the window does beside itself (pace.txt): in a\n"
			"                     run without a window, which goes as fast as it can, what\n"
			"                     the game itself drew a second, at the console's pace, and\n"
			"                     the interpreted parts mean what they say; not the rest.\n"
			"                     Also report intervals between guest frame starts on the\n"
			"                     CPU thread (uncapped without a window), including the\n"
			"                     final partial stretch. Skip interrupted or nonpositive\n"
			"                     intervals. Percentiles use nearest rank. Low FPS is 1000\n"
			"                     divided by mean ms of the slowest 1% and 0.1%, rounding\n"
			"                     each sample count up. longest_at is the ending frame.\n"
			"  -pace-from <n>     With -pace, measure individual intervals from frame n.\n"
			"                     The 300-frame log still covers the whole run.\n"
			"  -pace-intervals <file>  With -pace, write every interval measured to this\n"
			"                     file when the run ends, one line to a frame: the frame\n"
			"                     it ends at and its milliseconds, in the frames' order.\n"
			"  -console-pace-from <n>  A run without a window held to the console's pace\n"
			"                     from frame n on, as a window holds it (PCSX2's frame\n"
			"                     limiter); before it, as fast as the host goes. The\n"
			"                     limiter starts at n, so the interval that ends at frame\n"
			"                     n + 1 is longer than the others: with -pace, give\n"
			"                     -pace-from n + 1 or later. An interval longer than the\n"
			"                     console's frame is then a frame handed on late.\n"
			"  -pad <file>        Controller input for port 1, from a script: one line for\n"
			"                     each press, \"<frame> <input> [<frames held> [<value>]]\".\n"
			"                     Inputs: up down left right triangle circle cross square\n"
			"                     select start l1 l2 r1 r2 l3 r3, and for the sticks l_up\n"
			"                     l_down l_left l_right r_up r_down r_left r_right. Held\n"
			"                     for 2 frames unless said; the value, 0 to 1, is how far a\n"
			"                     stick is pushed. The input changes at frame boundaries, so\n"
			"                     that every run gets it at the same moments.\n"
			"  -profile <file>    Look where the CPU thread is executing about a thousand\n"
			"                     times a second, from the first frame to the last, and\n"
			"                     write to this file how much of the time went to the game's\n"
			"                     compiled code, to PS2Native's runtime, to PCSX2's core, to\n"
			"                     the code PCSX2's recompilers generated and to the system,\n"
			"                     with the functions that had most of it. Windows only.\n"
			"  -profile-from <n>  With -profile: look from frame n on, not from the first,\n"
			"                     to leave out what comes before (a game's startup).\n"
			"  -sample-profile <file>  Look as -profile does, and write to this file what\n"
			"                     the samples say of the modules of compiled code, where\n"
			"                     they have line tables, as a sampled profile in LLVM's\n"
			"                     text format, for clang's -fprofile-sample-use: the\n"
			"                     samples on each line of each generated function. With or\n"
			"                     without -profile. Windows only.\n"
			"  -vu-report <file>  Watch the core's two VU providers and write to this file\n"
			"                     what was written into each VU's micro memory, where, with\n"
			"                     how many different contents, at which addresses programs\n"
			"                     were started, and how long each ran. Beside it go the same\n"
			"                     counts frame by frame (-frames.csv) and each distinct\n"
			"                     content written (-uploads.bin), which are the program's.\n"
			"  -iop-report <file> Watch the core's IOP provider and write to this file how\n"
			"                     much IOP time passed, how often the IOP's memory was\n"
			"                     written, which modules its kernel listed where and when,\n"
			"                     and how many blocks PCSX2's IOP recompiler formed in each.\n"
			"                     Beside it go the counts frame by frame (-frames.csv).\n"
			"  -mark <n>          Note the wall-clock time at frame n, and report it after\n"
			"                     the run with the time of the first and the last frame,\n"
			"                     each since the host started. May be given more than once:\n"
			"                     to time a game's startup and its play apart.\n"
			"  -fast-cores        Keep the run on the processor's fastest cores. On a\n"
			"                     processor with fast and slow cores the system otherwise\n"
			"                     moves a run between them, and the same run takes up to\n"
			"                     twice as long from one time to the next. For runs that\n"
			"                     are timed. Windows only; elsewhere it changes nothing.\n"
			"  -progress          Say every 60 frames how many the run has had, on a line\n"
			"                     of its own: \"ps2n-host: frame <n> of <frames>\".\n"
			"  -progress-met      The same, and how much code the run has met so far, each\n"
			"                     piece once: \"...; code met <n>\" (docs/adr/0080).\n"
			"  -stop-file <file>  With -progress: the run ends, as at its frame limit,\n"
			"                     once <file> is there (looked for every 60 frames).\n"
			"  -swap-modules <frame> <dir>  At that frame, load the modules of compiled\n"
			"                     code in <dir> and put them in the place of those in use,\n"
			"                     as a game's folder compiling at the menu does\n"
			"                     (docs/adr/0082): the run goes on as it would have. For\n"
			"                     checks; in a host whose compiled code is in modules.\n"
			"  -swap-modules-event <n> <dir>  The same at the run's event test n (the\n"
			"                     first is 1), between two blocks: for test programs\n"
			"                     too short for a frame.\n"
			"  -add-images-event <n>  The compiled code a program ran outside its\n"
			"                     executable, its micro code's and its IOP code's are\n"
			"                     withheld (interpreted) and put in use while it runs,\n"
			"                     beside the rest, as what is compiled while a game is\n"
			"                     played is (docs/adr/0102): the IOP's at the run's event\n"
			"                     test n, each of the others at the first event test\n"
			"                     after code of its kind ran interpreted. The run goes on\n"
			"                     as it would have. For checks.\n"
			"  -compile-at <frames>  At that frame, or at each of several separated by\n"
			"                     commas, what the menu's Compile new code does,\n"
			"                     without the menu: what the run met written down among\n"
			"                     the captures of the game's folder the host is in\n"
			"                     (captures/paused-<time>), the folder's compile run on it\n"
			"                     (ps2n-remake --paused), its modules put in place, the\n"
			"                     machine held meanwhile. For checks.\n"
			"  -compile-beside on|off  What the run meets for the first time compiled\n"
			"                     while it goes on, by the compile of the game's folder\n"
			"                     the host is in (ps2n-remake --more), and put in use\n"
			"                     beside its modules (docs/adr/0102). As by default in a\n"
			"                     window; without one, for checks.\n"
			"  -modules <dir>     Before any other option: load the modules of compiled\n"
			"                     code from <dir>, not from beside the host's executable.\n"
			"  -module-counts <dir>  Before any other option: when the run is over, write\n"
			"                     what each module made to count what of its code runs\n"
			"                     counted (module_counts.cpp; docs/adr/0045) as LLVM's raw\n"
			"                     profile, <dir>/<module>.profraw, for llvm-profdata. The\n"
			"                     two are what a game's folder counts with.\n"
			"  -until <text>      Stop once the program prints a line containing this\n"
			"                     (default \"-- TEST END\").\n"
			"  -frames <n>        Stop after this many frames (default 3600).\n"
			"  -seconds <n>       Stop after this much wall-clock time (default 60).\n"
			"  -echo              Copy the core's log to the console.\n"
			"  -selftest          Instead of booting a file, check PS2Native's instruction\n"
			"                     tables and semantics against the PCSX2 core.\n"
			"  -selftest-vu <n>   Instead of booting a file, run the self-test's random\n"
			"                     micro programs alone, the first n for each VU and\n"
			"                     setting, on PCSX2's VU recompiler and on PS2Native's\n"
			"                     VU provider. With -vu-capture: for the build that\n"
			"                     compiles them (scripts/windows/vu-selftest.ps1,\n"
			"                     scripts/linux/vu-selftest.sh).\n"
			"  -vu-require-compiled  With -selftest-vu: fail if a block of those programs\n"
			"                     had to be interpreted; skipped (PS2N_SKIP) by a host\n"
			"                     that was not built with them.\n"
			"  -selftest-iop <n>  Instead of booting a file, run the self-test's random\n"
			"                     IOP programs alone, n of them, on PCSX2's IOP recompiler\n"
			"                     and on PS2Native's IOP provider. With -iop-capture: for\n"
			"                     the build that compiles their blocks\n"
			"                     (scripts/windows/iop-selftest.ps1,\n"
			"                     scripts/linux/iop-selftest.sh).\n"
			"  -iop-require-compiled  With -selftest-iop: fail if a block of those\n"
			"                     programs had to be interpreted; skipped (PS2N_SKIP) by a\n"
			"                     host that was not built with them.\n"
			"  -selftest-trials <n>  Random cases per instruction against PCSX2's\n"
			"                     recompiler (default 400); ten times as many against\n"
			"                     its interpreter.\n"
			"  -code-size <file>  Instead of booting a file, write to this file how much\n"
			"                     host code each compiled image this host holds became,\n"
			"                     by the kind of generated line, from the host's own\n"
			"                     debugging information. Needs nothing else. Windows only.\n"
			"  -menu-sounds <folder>  Instead of booting a file, write the sounds of the\n"
			"                     menu over a game (Esc, with -window) into this folder as\n"
			"                     WAV files, to be listened to. Needs nothing else.\n"
			"\n"
			"A disc image's files, read through PCSX2's own readers of every format it\n"
			"plays (.iso, .bin, .img, .mdf, .chd, .cso, .zso, .gz), each a mode of its own:\n"
			"  -disc-executables <image>  The EE's executables on the disc: \"boot <path>\"\n"
			"                     for the one SYSTEM.CNF boots, \"loads <path>\" for each\n"
			"                     other.\n"
			"  -disc-extract <image> <folder> [<path>...]  The files named (the boot\n"
			"                     executable when none is) written into the folder.\n"
			"\n"
			"Exit code: 0 marker seen, 1 error, 2 frame limit, 3 time limit, 4 usage.\n",
			stderr);
	}

	bool ParseProvider(const char* name, const char* value, bool* jit)
	{
		if (!std::strcmp(value, "jit"))
			*jit = true;
		else if (!std::strcmp(value, "interp"))
			*jit = false;
		else
		{
			std::fprintf(stderr, "ps2n-host: %s takes jit or interp, not '%s'\n", name, value);
			return false;
		}
		return true;
	}

	// The game's patches as -patches takes them and a session writes them down:
	// none, or widescreen and fps, separated by a comma.
	bool ParsePatches(std::string_view value, bool* widescreen, bool* fps)
	{
		*widescreen = false;
		*fps = false;
		if (value == "none")
			return true;
		for (const std::string_view kind : StringUtil::SplitString(value, ',', true))
		{
			if (kind == "widescreen")
				*widescreen = true;
			else if (kind == "fps")
				*fps = true;
			else
				return false;
		}
		return true;
	}

	std::string PatchesText(bool widescreen, bool fps)
	{
		if (widescreen && fps)
			return "widescreen,fps";
		return widescreen ? "widescreen" : fps ? "fps" : "none";
	}

	// One of PCSX2's settings as -pcsx2-setting takes it and a session writes it
	// down: "<section>/<key>=<value>", the section's own name holding slashes
	// ("EmuCore/Speedhacks/WaitLoop=false"). False where it is not one.
	struct Pcsx2Setting
	{
		std::string section, key, value;
	};
	bool SplitPcsx2Setting(std::string_view text, Pcsx2Setting* setting)
	{
		const size_t equals = text.find('=');
		if (equals == std::string_view::npos)
			return false;
		const std::string_view name = text.substr(0, equals);
		const size_t slash = name.rfind('/');
		if (slash == std::string_view::npos || slash == 0 || slash + 1 == name.size())
			return false;
		setting->section = name.substr(0, slash);
		setting->key = name.substr(slash + 1);
		setting->value = text.substr(equals + 1);
		return true;
	}

	bool ParseCommandLine(int argc, char* argv[])
	{
		Options& o = s_options;
		bool renderer_given = false, frames_given = false, seconds_given = false, upscale_given = false, patches_given = false;
		for (int i = 1; i < argc; i++)
		{
			const char* arg = argv[i];
			const bool has_value = (i + 1) < argc;
			const auto is = [arg](const char* name) { return !std::strcmp(arg, name); };

			if (is("-help") || is("--help") || is("-h"))
				return false;
			else if (is("-echo"))
				o.echo = true;
			else if (is("-window"))
				o.window = true;
			else if (is("-mute"))
				o.mute = true;
			else if (is("-packaged"))
				o.packaged = true;
			else if (is("-osd"))
				o.osd = true;
			else if (is("-hostfs"))
				o.host_fs = true;
			else if (is("-selftest"))
				o.selftest = true;
			else if (is("-capture") && has_value)
				o.capture_path = argv[++i];
			else if (is("-bios-capture") && has_value)
				o.bios_capture_path = argv[++i];
			else if (is("-functions-ran") && has_value)
				o.functions_ran_path = argv[++i];
			else if (is("-times") && has_value)
				o.times_path = argv[++i];
			else if (is("-pad") && has_value)
				o.pad_path = argv[++i];
			else if (is("-pace") && has_value)
				o.pace_path = argv[++i];
			else if (is("-pace-intervals") && has_value)
				o.pace_intervals_path = argv[++i];
			else if (is("-record") && has_value)
				o.record_dir = argv[++i];
			else if (is("-sessions") && has_value)
				o.sessions_dir = argv[++i];
			else if (is("-title") && has_value)
				o.window_title = argv[++i];
			else if (is("-input") && has_value)
				o.input_path = argv[++i];
			else if (is("-memcards") && has_value)
				o.memcards_dir = argv[++i];
			else if (is("-patches") && has_value)
			{
				if (!ParsePatches(argv[++i], &o.patch_widescreen, &o.patch_fps))
				{
					std::fprintf(stderr, "ps2n-host: -patches takes none, or widescreen and fps, not '%s'\n", argv[i]);
					return false;
				}
				patches_given = true;
			}
			else if (is("-patch-archive") && has_value)
				o.patch_archive = argv[++i];
			else if (is("-ee-cycle-rate") && has_value)
			{
				const std::optional<s32> rate = StringUtil::FromChars<s32>(argv[++i]);
				if (!rate || *rate < -3 || *rate > 3)
				{
					std::fprintf(stderr, "ps2n-host: -ee-cycle-rate takes -3 to 3, not '%s'\n", argv[i]);
					return false;
				}
				o.ee_cycle_rate = *rate;
				o.ee_cycle_rate_given = true;
			}
			else if (is("-pcsx2-setting") && has_value)
			{
				Pcsx2Setting setting;
				if (!SplitPcsx2Setting(argv[++i], &setting))
				{
					std::fprintf(stderr, "ps2n-host: -pcsx2-setting takes <section>/<key>=<value>, as PCSX2's settings file names a setting, not '%s'\n",
						argv[i]);
					return false;
				}
				o.pcsx2_settings.emplace_back(argv[i]);
			}
			else if (is("-profile") && has_value)
				o.profile_path = argv[++i];
			else if (is("-sample-profile") && has_value)
				o.sample_profile_path = argv[++i];
			else if (is("-code-size") && has_value)
				o.code_size_path = argv[++i];
			else if (is("-menu-sounds") && has_value)
				o.menu_sounds_dir = argv[++i];
			else if (is("-vu-report") && has_value)
				o.vu_report_path = argv[++i];
			else if (is("-iop-report") && has_value)
				o.iop_report_path = argv[++i];
			else if ((is("-profile-from") || is("-pace-from") || is("-mark") || is("-console-pace-from")) && has_value)
			{
				const bool mark = is("-mark");
				const bool pace = is("-pace-from");
				const bool console_pace = is("-console-pace-from");
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0)
				{
					std::fprintf(stderr, "ps2n-host: %s takes a positive frame number\n", argv[i - 1]);
					return false;
				}
				if (mark)
					o.marks.push_back(*n);
				else if (console_pace)
					o.console_pace_from = *n;
				else if (pace)
					o.pace_from = *n;
				else
					o.profile_from = *n;
			}
			else if (is("-fast-cores"))
				o.fast_cores = true;
			else if (is("-progress"))
				o.progress = true;
			else if (is("-progress-met"))
				o.progress = o.met = true;
			else if (is("-stop-file") && has_value)
				o.stop_path = argv[++i];
			else if ((is("-swap-modules") || is("-swap-modules-event")) && i + 2 < argc)
			{
#if defined(PS2N_GAME_MODULE)
				const bool at_event = is("-swap-modules-event");
				const unsigned long long when = std::strtoull(argv[++i], nullptr, 10);
				o.swap_dir = argv[++i];
				if (at_event)
					o.swap_event = when;
				else
					o.swap_frame = static_cast<u32>(when);
				if (when == 0)
				{
					std::fprintf(stderr, "ps2n-host: %s takes a %s from 1 on, and a folder\n", arg, at_event ? "event test" : "frame");
					return false;
				}
#else
				std::fprintf(stderr, "ps2n-host: %s is for a host whose compiled code is in modules\n", arg);
				return false;
#endif
			}
			else if (is("-add-images-event") && has_value)
			{
				o.add_event = std::strtoull(argv[++i], nullptr, 10);
				if (o.add_event == 0)
				{
					std::fputs("ps2n-host: -add-images-event takes an event test from 1 on\n", stderr);
					return false;
				}
			}
			else if (is("-compile-at") && has_value)
			{
#if defined(PS2N_GAME_MODULE)
				// One frame, or several separated by commas: compiled at each.
				for (const std::string_view frame : StringUtil::SplitString(argv[++i], ',', true))
				{
					const u32 at = static_cast<u32>(std::strtoul(std::string(frame).c_str(), nullptr, 10));
					if (at == 0)
					{
						std::fputs("ps2n-host: -compile-at takes frames from 1 on, separated by commas\n", stderr);
						return false;
					}
					o.compile_frames.push_back(at);
				}
#else
				std::fputs("ps2n-host: -compile-at is for a host whose compiled code is in modules\n", stderr);
				return false;
#endif
			}
			else if (is("-compile-beside") && has_value)
			{
				const std::string_view v = argv[++i];
				if (v != "on" && v != "off")
				{
					std::fputs("ps2n-host: -compile-beside takes on or off\n", stderr);
					return false;
				}
				o.compile_beside = v == "on";
#if !defined(PS2N_GAME_MODULE)
				std::fputs("ps2n-host: -compile-beside is for a host whose compiled code is in modules\n", stderr);
				return false;
#endif
			}
			else if (is("-image") && has_value)
				o.image_id = argv[++i];
			else if (is("-trace") && has_value)
				o.trace_path = argv[++i];
			else if (is("-trace-against") && has_value)
				o.trace_against_path = argv[++i];
			else if (is("-sync") && has_value)
				o.sync_path = argv[++i];
			else if (is("-sync-against") && has_value)
				o.sync_against_path = argv[++i];
			else if (is("-sync-detail") && has_value)
			{
				o.sync_detail_from = StringUtil::FromChars<u64>(argv[++i]);
				if (!o.sync_detail_from)
				{
					std::fputs("ps2n-host: -sync-detail takes the number of a sync point\n", stderr);
					return false;
				}
			}
			else if (is("-stack-budget") && has_value)
			{
				o.stack_budget = StringUtil::FromChars<u64>(argv[++i]);
				if (!o.stack_budget)
				{
					std::fputs("ps2n-host: -stack-budget takes a number of bytes\n", stderr);
					return false;
				}
			}
			else if (is("-trace-detail") && has_value)
			{
				o.trace_detail_from = StringUtil::FromChars<u64>(argv[++i]);
				if (!o.trace_detail_from)
				{
					std::fputs("ps2n-host: -trace-detail takes the number of an event test\n", stderr);
					return false;
				}
			}
			else if (is("-bios-static") && has_value)
			{
				const char* value = argv[++i];
				if (!std::strcmp(value, "on"))
					o.bios_static = true;
				else if (!std::strcmp(value, "off"))
					o.bios_static = false;
				else
				{
					std::fprintf(stderr, "ps2n-host: -bios-static takes on or off, not '%s'\n", value);
					return false;
				}
			}
			else if (is("-call-sites") && has_value)
			{
				const char* value = argv[++i];
				if (!std::strcmp(value, "on"))
					o.call_sites = true;
				else if (!std::strcmp(value, "off"))
					o.call_sites = false;
				else
				{
					std::fprintf(stderr, "ps2n-host: -call-sites takes on or off, not '%s'\n", value);
					return false;
				}
			}
			else if (is("-static") && has_value)
			{
				const char* value = argv[++i];
				if (!std::strcmp(value, "on"))
					o.static_code = true;
				else if (!std::strcmp(value, "off"))
					o.static_code = false;
				else
				{
					std::fprintf(stderr, "ps2n-host: -static takes on or off, not '%s'\n", value);
					return false;
				}
			}
			else if (is("-selftest-trials") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0)
				{
					std::fputs("ps2n-host: -selftest-trials takes a positive number\n", stderr);
					return false;
				}
				o.selftest_options.interp_trials = *n * 10;
				o.selftest_options.jit_trials = *n;
			}
			else if (is("-selftest-vu") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0)
				{
					std::fputs("ps2n-host: -selftest-vu takes a positive number\n", stderr);
					return false;
				}
				o.selftest = true;
				o.selftest_options.vu_only = true;
				o.selftest_options.vu_run = *n;
			}
			else if (is("-vu-require-compiled"))
				o.vu_require_compiled = true;
			else if (is("-selftest-iop") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0)
				{
					std::fputs("ps2n-host: -selftest-iop takes a positive number\n", stderr);
					return false;
				}
				o.selftest = true;
				o.selftest_options.iop_only = true;
				o.selftest_options.iop_trials = *n;
			}
			else if (is("-iop-require-compiled"))
				o.iop_require_compiled = true;
			else if (is("-bios") && has_value)
				o.bios_path = argv[++i];
			else if (is("-data") && has_value)
				o.data_dir = argv[++i];
			else if (is("-out") && has_value)
				o.out_path = argv[++i];
			else if (is("-log") && has_value)
				o.log_path = argv[++i];
			else if (is("-until") && has_value)
				o.marker = argv[++i];
			else if (is("-ee") && has_value)
			{
				const char* value = argv[++i];
				if (!std::strcmp(value, "jit"))
					o.ee = EEProvider::Jit;
				else if (!std::strcmp(value, "interp"))
					o.ee = EEProvider::Interp;
				else if (!std::strcmp(value, "ps2n"))
					o.ee = EEProvider::Ps2n;
				else
				{
					std::fprintf(stderr, "ps2n-host: -ee takes jit, interp or ps2n, not '%s'\n", value);
					return false;
				}
			}
			else if (is("-iop") && has_value)
			{
				if (!ParseProvider("-iop", argv[++i], &o.iop_jit))
					return false;
			}
			else if (is("-vu") && has_value)
			{
				if (!ParseProvider("-vu", argv[++i], &o.vu_jit))
					return false;
			}
			else if (is("-pcsx2-vu-thread"))
			{
				// "on" where nothing says which.
				o.pcsx2_vu_thread = true;
				if (i + 1 < argc && (!std::strcmp(argv[i + 1], "on") || !std::strcmp(argv[i + 1], "off")))
					o.pcsx2_vu_thread = !std::strcmp(argv[++i], "on");
			}
			else if (is("-vu-ps2n") && has_value)
			{
				const char* which = argv[++i];
				if (!std::strcmp(which, "0"))
					o.vu_ps2n = 1;
				else if (!std::strcmp(which, "1"))
					o.vu_ps2n = 2;
				else if (!std::strcmp(which, "both"))
					o.vu_ps2n = 3;
				else
				{
					std::fprintf(stderr, "ps2n-host: -vu-ps2n takes 0, 1 or both, not %s\n", which);
					return false;
				}
			}
			else if (is("-clock") && has_value)
			{
				const char* value = argv[++i];
				if (!std::strcmp(value, "fixed"))
					o.clock_fixed = true;
				else if (!std::strcmp(value, "host"))
					o.clock_fixed = false;
				else if (const std::optional<ps2n::host::session::Clock> at = ps2n::host::session::ParseClock(value))
					o.clock_at = at;
				else
				{
					std::fprintf(stderr, "ps2n-host: -clock takes fixed, host or a date and time (2026-11-14T23:45:07), not '%s'\n", value);
					return false;
				}
				o.clock_given = true;
			}
			else if (is("-iop-ps2n"))
				o.iop_ps2n = true;
			else if (is("-iop-capture") && has_value)
				o.iop_capture_path = argv[++i];
			else if (is("-iop-functions-ran") && has_value)
				o.iop_functions_ran_path = argv[++i];
			else if (is("-iop-static") && has_value)
			{
				const char* value = argv[++i];
				if (!std::strcmp(value, "on"))
					o.iop_static = true;
				else if (!std::strcmp(value, "off"))
					o.iop_static = false;
				else
				{
					std::fprintf(stderr, "ps2n-host: -iop-static takes on or off, not '%s'\n", value);
					return false;
				}
			}
			else if (is("-vu-programs") && has_value)
				o.vu_programs_path = argv[++i];
			else if (is("-vu-capture") && has_value)
				o.vu_capture_path = argv[++i];
			else if (is("-vu-step-counts") && has_value)
				o.vu_step_counts_path = argv[++i];
			else if (is("-look-ahead") && has_value)
			{
				const std::string_view value(argv[++i]);
				if (value != "on" && value != "off" && value != "places")
				{
					std::fprintf(stderr, "ps2n-host: -look-ahead takes on, off or places, not '%s'\n", argv[i]);
					return false;
				}
				ps2n::ee::SetLookAhead(value != "off", value == "places");
			}
			else if (is("-syscalls-in-place") && has_value)
			{
				const std::string_view value(argv[++i]);
				if (value != "on" && value != "off")
				{
					std::fprintf(stderr, "ps2n-host: -syscalls-in-place takes on or off, not '%s'\n", argv[i]);
					return false;
				}
				ps2n::ee::SetSyscallsInPlace(value == "on");
			}
			else if (is("-interpreters") && has_value)
			{
				const std::string ways = argv[++i];
				size_t from = 0;
				while (from <= ways.size())
				{
					const size_t comma = std::min(ways.find(',', from), ways.size());
					const std::string way = ways.substr(from, comma - from);
					from = comma + 1;
					if (way == "reference")
						o.ee_interpreter_reference = o.vu_interpreter_reference = true;
					else if (way == "reference-ee")
						o.ee_interpreter_reference = true;
					else if (way == "reference-vu")
						o.vu_interpreter_reference = true;
					else if (way == "generic-vu")
						o.vu_interpreter_generic = true;
					else if (way == "unpaired-vu")
						o.vu_interpreter_unpaired = true;
					else
					{
						std::fprintf(stderr,
							"ps2n-host: -interpreters takes reference, reference-ee, reference-vu, generic-vu or unpaired-vu, not '%s'\n",
							way.c_str());
						return false;
					}
				}
			}
			else if (is("-vu-static") && has_value)
			{
				const char* value = argv[++i];
				if (!std::strcmp(value, "on"))
					o.vu_static = true;
				else if (!std::strcmp(value, "off"))
					o.vu_static = false;
				else
				{
					std::fprintf(stderr, "ps2n-host: -vu-static takes on or off, not '%s'\n", value);
					return false;
				}
			}
			else if (is("-renderer") && has_value)
			{
				const char* value = argv[++i];
				renderer_given = true;
				if (!std::strcmp(value, "null"))
					o.renderer = GSRendererType::Null;
				else if (!std::strcmp(value, "auto"))
					o.renderer = GSRendererType::Auto;
				else if (!std::strcmp(value, "sw"))
					o.renderer = GSRendererType::SW;
				else if (!std::strcmp(value, "vulkan"))
					o.renderer = GSRendererType::VK;
				else if (!std::strcmp(value, "opengl"))
					o.renderer = GSRendererType::OGL;
				else if (!std::strcmp(value, "dx11"))
					o.renderer = GSRendererType::DX11;
				else if (!std::strcmp(value, "dx12"))
					o.renderer = GSRendererType::DX12;
				else
				{
					std::fprintf(stderr, "ps2n-host: unknown renderer '%s'\n", value);
					return false;
				}
			}
			else if (is("-upscale") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0 || *n > 16)
				{
					std::fputs("ps2n-host: -upscale takes a whole number from 1 to 16\n", stderr);
					return false;
				}
				o.upscale = *n;
				upscale_given = true;
			}
			else if (is("-window-size") && has_value)
			{
				const std::string_view value = argv[++i];
				const size_t x = value.find('x');
				const std::optional<u32> w = x == std::string_view::npos ? std::nullopt : StringUtil::FromChars<u32>(value.substr(0, x));
				const std::optional<u32> h = x == std::string_view::npos ? std::nullopt : StringUtil::FromChars<u32>(value.substr(x + 1));
				if (!w || !h || *w < 64 || *h < 64 || *w > 16384 || *h > 16384)
				{
					std::fprintf(stderr, "ps2n-host: -window-size takes a width and a height, as 1920x1080, not '%s'\n", argv[i]);
					return false;
				}
				o.window_width = *w;
				o.window_height = *h;
			}
			else if (is("-settle") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n)
				{
					std::fputs("ps2n-host: -settle takes a number of frames\n", stderr);
					return false;
				}
				o.settle_frames = *n;
			}
			else if (is("-frame") && has_value)
				o.frame_path = argv[++i];
			else if (is("-frame-every") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0)
				{
					std::fputs("ps2n-host: -frame-every takes a positive number of frames\n", stderr);
					return false;
				}
				o.frame_every = *n;
			}
			else if (is("-frames") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0)
				{
					std::fputs("ps2n-host: -frames takes a positive number\n", stderr);
					return false;
				}
				o.max_frames = *n;
				frames_given = true;
			}
			else if (is("-seconds") && has_value)
			{
				const std::optional<u32> n = StringUtil::FromChars<u32>(argv[++i]);
				if (!n || *n == 0)
				{
					std::fputs("ps2n-host: -seconds takes a positive number\n", stderr);
					return false;
				}
				o.max_seconds = *n;
				seconds_given = true;
			}
			else if (arg[0] == '-')
			{
				std::fprintf(stderr, "ps2n-host: unknown option '%s', or its value is missing\n", arg);
				return false;
			}
			else if (o.boot_path.empty())
				o.boot_path = arg;
			else
			{
				std::fprintf(stderr, "ps2n-host: more than one file to boot ('%s')\n", arg);
				return false;
			}
		}

		// The menu's sounds, written to be listened to: no machine.
		if (!o.menu_sounds_dir.empty())
		{
			if (!o.boot_path.empty() || o.selftest || o.window)
			{
				std::fputs("ps2n-host: -menu-sounds takes nothing else\n", stderr);
				return false;
			}
			return true;
		}

		// A report on the host itself, which runs no machine.
		if (!o.code_size_path.empty())
		{
			if (!o.boot_path.empty() || o.selftest || o.window || !o.profile_path.empty() || !o.sample_profile_path.empty() ||
				!ps2n::host::profile::Available())
			{
				std::fputs("ps2n-host: -code-size takes nothing else, and is not available on this platform yet\n", stderr);
				return false;
			}
			return true;
		}

		if ((o.boot_path.empty() && !o.selftest) || o.bios_path.empty() || o.data_dir.empty())
		{
			std::fputs("ps2n-host: a file to boot (or -selftest), -bios and -data are all required\n", stderr);
			return false;
		}
		if (o.selftest && (!o.boot_path.empty() || o.ee != EEProvider::Jit))
		{
			std::fputs("ps2n-host: -selftest takes no file to boot and needs PCSX2's EE recompiler (-ee jit)\n", stderr);
			return false;
		}
		if (o.add_event && o.swap_event)
		{
			std::fputs("ps2n-host: -add-images-event and -swap-modules-event are each for a run of their own\n", stderr);
			return false;
		}
		if (o.add_event && o.ee != EEProvider::Ps2n)
		{
			std::fputs("ps2n-host: -add-images-event needs PS2Native's EE provider (-ee ps2n): it puts the images in use\n", stderr);
			return false;
		}
		if (o.window)
		{
			if (o.selftest)
			{
				std::fputs("ps2n-host: -selftest has nothing to show in a window\n", stderr);
				return false;
			}
			if (!ps2n::host::window::Available())
			{
				std::fputs("ps2n-host: -window is not available on this platform yet\n", stderr);
				return false;
			}

			// Someone is playing: the run ends when they close the window, and
			// the picture is drawn on Vulkan at three times the console's
			// resolution, about 1080p (ADR 0025). (0 frames or seconds: no limit.)
			if (!frames_given)
				o.max_frames = 0;
			if (!seconds_given)
				o.max_seconds = 0;
			if (!renderer_given)
				o.renderer = GSRendererType::VK;
			if (!upscale_given)
				o.upscale = 3;
			// And with the game's widescreen and frame-rate patches, where PCSX2
			// has them.
			if (!patches_given)
			{
				o.patch_widescreen = true;
				o.patch_fps = true;
			}
			// And the console has the day it is.
			if (!o.clock_given)
				o.clock_fixed = false;
		}
		else if (o.mute || o.osd || !o.record_dir.empty() || !o.sessions_dir.empty() || !o.window_title.empty())
		{
			std::fputs("ps2n-host: -mute, -osd, -record, -sessions and -title are for -window\n", stderr);
			return false;
		}
		if (o.window && (!o.input_path.empty() || !o.memcards_dir.empty()))
		{
			std::fputs("ps2n-host: -input and -memcards are for a run without a window\n", stderr);
			return false;
		}
		if (o.window && o.console_pace_from)
		{
			std::fputs("ps2n-host: -console-pace-from is for a run without a window: a window keeps the console's pace throughout\n", stderr);
			return false;
		}
		if (!o.pace_intervals_path.empty() && o.pace_path.empty())
		{
			std::fputs("ps2n-host: -pace-intervals needs -pace\n", stderr);
			return false;
		}
		if ((!o.profile_path.empty() || !o.sample_profile_path.empty()) && (o.selftest || !ps2n::host::profile::Available()))
		{
			std::fputs("ps2n-host: -profile and -sample-profile are for a run of a program, and are not available on this platform yet\n", stderr);
			return false;
		}
		if ((!o.vu_report_path.empty() || !o.iop_report_path.empty()) && o.selftest)
		{
			std::fputs("ps2n-host: -vu-report and -iop-report are for a run of a program\n", stderr);
			return false;
		}

		// On Windows the core's file functions turn an absolute path into an
		// extended-length one (\\?\C:\...), which does not take forward slashes
		// (FileSystem::GetWin32Path in common/FileSystem.cpp). Build tools pass
		// forward slashes, so every path is put in the platform's form here.
		for (std::string* path : {&o.boot_path, &o.bios_path, &o.data_dir, &o.out_path, &o.times_path, &o.log_path, &o.capture_path,
				 &o.bios_capture_path, &o.functions_ran_path, &o.trace_path, &o.trace_against_path, &o.sync_path, &o.sync_against_path,
				 &o.frame_path, &o.pad_path, &o.pace_path, &o.pace_intervals_path, &o.stop_path, &o.swap_dir,
				 &o.profile_path, &o.sample_profile_path, &o.vu_report_path, &o.iop_report_path, &o.vu_programs_path, &o.vu_capture_path,
				 &o.vu_step_counts_path, &o.iop_capture_path, &o.iop_functions_ran_path,
				 &o.record_dir, &o.sessions_dir, &o.input_path, &o.memcards_dir, &o.patch_archive})
			Path::ToNativePath(path);

		if (!o.input_path.empty())
		{
			// A session run again: its clock, as many frames as it had, its
			// patches and the EE cycle rate it was given, unless told
			// otherwise. (The overclock a patch's note asks for is not written
			// down: the note asks for it again, at the same moment.)
			ps2n::host::session::ReplayInfo info;
			if (!ps2n::host::session::LoadReplay(o.input_path, &info))
				return false;
			if (!o.clock_given && info.clock)
				o.clock_at = info.clock;
			if (!frames_given && info.frames)
				o.max_frames = *info.frames;
			if (!patches_given && info.patches && !ParsePatches(*info.patches, &o.patch_widescreen, &o.patch_fps))
			{
				std::fprintf(stderr, "ps2n-host: %s: patches '%s' are not ones -patches takes\n", o.input_path.c_str(),
					info.patches->c_str());
				return false;
			}
			if (!o.ee_cycle_rate_given && info.ee_cycle_rate)
			{
				if (*info.ee_cycle_rate < -3 || *info.ee_cycle_rate > 3)
				{
					std::fprintf(stderr, "ps2n-host: %s: ee-cycle-rate %d is not -3 to 3\n", o.input_path.c_str(), *info.ee_cycle_rate);
					return false;
				}
				o.ee_cycle_rate = *info.ee_cycle_rate;
				o.ee_cycle_rate_given = true;
			}
			// The PCSX2 settings it was given, before those given now, which are
			// set after them and so stand where both name the same setting.
			for (const std::string& given : info.pcsx2_settings)
			{
				Pcsx2Setting setting;
				if (!SplitPcsx2Setting(given, &setting))
				{
					std::fprintf(stderr, "ps2n-host: %s: pcsx2-setting '%s' is not <section>/<key>=<value>\n", o.input_path.c_str(),
						given.c_str());
					return false;
				}
			}
			o.pcsx2_settings.insert(o.pcsx2_settings.begin(), info.pcsx2_settings.begin(), info.pcsx2_settings.end());
			// The images beside the BIOS make the machine another one: a session
			// run again with others would part from it at once.
			if (info.bios_roms)
			{
				const std::string here = ps2n::host::session::BiosRoms(o.bios_path);
				if (here != *info.bios_roms)
				{
					std::fprintf(stderr,
						"ps2n-host: %s was played with the BIOS's images %s beside it; this BIOS has %s (give it a BIOS image "
						"with the same beside it)\n",
						o.input_path.c_str(), info.bios_roms->c_str(), here.c_str());
					return false;
				}
			}
			// One played from a game's folder the wizard made is run again as one,
			// its settings file and patch file in the data folder (the test driver
			// puts them there).
			if (info.packaged)
				o.packaged = true;
		}

		// A game's folder the wizard made (docs/adr/0032): under the game's own
		// settings are the defaults the wizard showed (ps2n::game::SetDefaults),
		// the widescreen patch among them, and the game's settings name its other
		// patches and the overclock they ask for; its patch file is already in
		// the data folder, where the core reads it. So nothing is taken from an
		// archive, and -patches has nothing to say.
		if (o.packaged)
		{
			if (patches_given)
			{
				std::fputs("ps2n-host: -patches is not for -packaged: the game's own settings say which patches\n", stderr);
				return false;
			}
			o.patch_widescreen = true;
			o.patch_fps = false;
			o.patch_archive.clear();
		}

		// With VU1 on PCSX2's VU thread, VU1's registers are that thread's while
		// it works: nothing that reads them from the main thread goes with it (a
		// record of sync points or of event tests, the VU report). Two runs are
		// compared with VU1 on the CPU thread.
		if (!o.sync_path.empty() || !o.sync_against_path.empty() || !o.trace_path.empty() || !o.trace_against_path.empty() ||
			!o.vu_report_path.empty())
		{
			if (o.pcsx2_vu_thread.value_or(false))
			{
				std::fputs("ps2n-host: -pcsx2-vu-thread on does not go with -sync, -sync-against, -trace, -trace-against or -vu-report, "
						   "which read VU1's registers from the main thread\n",
					stderr);
				return false;
			}
			o.pcsx2_vu_thread = false;
		}

		// An archive named that is not there (a game's folder made where PCSX2
		// was installed, played where it no longer is) is none.
		if (!o.patch_archive.empty() && !FileSystem::FileExists(o.patch_archive.c_str()))
		{
			std::fprintf(stderr, "ps2n-host: there is no archive of PCSX2's patches at %s\n", o.patch_archive.c_str());
			o.patch_archive.clear();
		}

		// The game's patches come from PCSX2's archive of them (-patch-archive;
		// PS2Native ships none, ADR 0028). Without one there is nothing to apply.
		// A window, which asks for them by default, then plays without them, and
		// writes the session down as it is played: with none. A run told to
		// apply them, or a session played with them run again, could not be
		// what it was asked to be.
		if ((o.patch_widescreen || o.patch_fps) && o.patch_archive.empty() && !o.packaged)
		{
			if (patches_given || !o.input_path.empty())
			{
				std::fputs("ps2n-host: the game's patches need PCSX2's archive of them (-patch-archive)\n", stderr);
				return false;
			}
			o.patch_widescreen = false;
			o.patch_fps = false;
			std::fputs("ps2n-host: no archive of PCSX2's patches (-patch-archive): the game is played without them\n", stderr);
		}

		// A session in a folder of its own (-sessions): what game.ps1 -Play does
		// around the host, done by the host, which in a game's folder nothing
		// else starts. The folder is named after the time the session began, and
		// what the session has to interpret is written there too; it is made,
		// with the memory cards and the console's NVRAM, once the machine can be
		// set up (MakeSessionFolder).
		if (!o.sessions_dir.empty() && o.record_dir.empty())
		{
			const std::time_t now = std::time(nullptr);
			std::tm local = {};
#ifdef _WIN32
			localtime_s(&local, &now);
#else
			localtime_r(&now, &local);
#endif
			char name[32];
			std::strftime(name, sizeof(name), "%Y%m%d-%H%M%S", &local);
			o.record_dir = Path::Combine(o.sessions_dir, name);
			o.make_session_folder = true;
			if (o.capture_path.empty() && o.ee == EEProvider::Ps2n)
				o.capture_path = Path::Combine(o.record_dir, "capture.toml");
			// What it interpreted of the BIOS too, which the next compile of the
			// game's folder compiles into its BIOS module (wizard/pipeline.cpp,
			// make-game.ps1: "bios-capture").
			if (o.bios_capture_path.empty() && o.ee == EEProvider::Ps2n)
				o.bios_capture_path = Path::Combine(o.record_dir, "bios-capture.toml");
			if (o.vu_capture_path.empty() && o.vu_ps2n != 0)
				o.vu_capture_path = Path::Combine(o.record_dir, "vu-capture.toml");
			if (o.iop_capture_path.empty() && o.iop_ps2n)
				o.iop_capture_path = Path::Combine(o.record_dir, "iop-capture.toml");
			// And the compiled functions whose code ran, in the order they first
			// did, by which the folder's next compile places the game's functions
			// in its modules (ADR 0044).
			if (o.functions_ran_path.empty() && o.ee == EEProvider::Ps2n)
				o.functions_ran_path = Path::Combine(o.record_dir, "functions-ran.txt");
			// And the IOP's compiled blocks that ran, those that ran most first,
			// by which it places the IOP's (ADR 0097).
			if (o.iop_functions_ran_path.empty() && o.iop_ps2n)
				o.iop_functions_ran_path = Path::Combine(o.record_dir, "iop-functions-ran.txt");
		}
		return true;
	}

	// The folder of a session under -sessions, made once the machine can be set
	// up, so that a start that stops before (an option the host does not take,
	// a BIOS or disc image that is not there) leaves none behind; and in it,
	// before the machine opens them, the memory cards and the console's NVRAM
	// as they are now (the core keeps the NVRAM beside the BIOS image:
	// <image>.nvm and .mec), as game.ps1 -Play puts them beside a record.
	bool MakeSessionFolder()
	{
		const Options& o = s_options;
		if (!FileSystem::CreateDirectoryPath(o.record_dir.c_str(), true))
		{
			std::fprintf(stderr, "ps2n-host: cannot make %s\n", o.record_dir.c_str());
			return false;
		}
		for (const char* card : {"Mcd001.ps2", "Mcd002.ps2"})
		{
			const std::string from = Path::Combine(Path::Combine(Path::Combine(o.data_dir, "PCSX2"), "memcards"), card);
			if (FileSystem::FileExists(from.c_str()))
				FileSystem::CopyFilePath(from.c_str(), Path::Combine(o.record_dir, card).c_str(), false);
		}
		for (const char* extension : {"nvm", "mec"})
		{
			const std::string from = Path::ReplaceExtension(o.bios_path, extension);
			if (FileSystem::FileExists(from.c_str()))
				FileSystem::CopyFilePath(from.c_str(), Path::Combine(o.record_dir, Path::GetFileName(from)).c_str(), false);
		}
		// From a game's folder the wizard made, the game's own settings file and
		// patch file too, which a replay puts back in its data folder.
		if (o.packaged)
		{
			const std::string pcsx2 = Path::Combine(o.data_dir, "PCSX2");
			for (const auto& [folder, pattern] : {std::pair{"gamesettings", "*.ini"}, std::pair{"patches", "*.pnach"}})
			{
				FileSystem::FindResultsArray found;
				FileSystem::FindFiles(Path::Combine(pcsx2, folder).c_str(), pattern, FILESYSTEM_FIND_FILES, &found);
				for (const FILESYSTEM_FIND_DATA& file : found)
					FileSystem::CopyFilePath(file.FileName.c_str(), Path::Combine(o.record_dir, Path::GetFileName(file.FileName)).c_str(), false);
			}
		}
		return true;
	}

	// A game's folder the wizard made (-packaged): its own settings file sets
	// nothing PS2Native fixes (game_settings.h; docs/adr/0033, step P4.8). The
	// wizard keeps those out; one edited in by hand is refused, with what it
	// sets, before anything runs.
	bool CheckGameSettingsFiles()
	{
		FileSystem::FindResultsArray found;
		FileSystem::FindFiles(Path::Combine(Path::Combine(s_options.data_dir, "PCSX2"), "gamesettings").c_str(), "*.ini",
			FILESYSTEM_FIND_FILES, &found);
		for (const FILESYSTEM_FIND_DATA& file : found)
		{
			INISettingsInterface ini(file.FileName);
			if (!ini.Load())
			{
				std::fprintf(stderr, "ps2n-host: cannot read the game's settings file %s\n", file.FileName.c_str());
				return false;
			}
			const std::vector<std::string> fixed = ps2n::game::FixedSettingsIn(ini);
			if (!fixed.empty())
			{
				std::fprintf(stderr,
					"ps2n-host: the game's settings file %s sets what PS2Native fixes: %s. PS2Native carries it out in "
					"PCSX2's place as PCSX2 has it by default, which the game's code was checked against; take it out of "
					"the file, or make the game again with PS2Native.exe\n",
					file.FileName.c_str(), StringUtil::JoinString(fixed.begin(), fixed.end(), ", ").c_str());
				return false;
			}
		}
		return true;
	}

	// The options, with the files -settings names read in the place of
	// `-settings <file>`: one option to a line, a line beginning with # left
	// out, %GAME% the file's folder. Started with no options at all, the host
	// reads settings.txt beside it, where there is one: in a game's folder it
	// then plays the game as the game's launcher has it play (host/launcher.cpp
	// gives -settings itself; docs/phase4-proposal.md, step P4.4).
	bool ExpandSettings(int argc, char* argv[], std::vector<std::string>* out)
	{
		out->emplace_back(argc > 0 ? argv[0] : "ps2n-host");
		std::vector<std::string> given(argv + std::min(argc, 1), argv + argc);
		if (given.empty())
		{
			const std::string beside = Path::Combine(Path::GetDirectory(FileSystem::GetProgramPath()), "settings.txt");
			if (FileSystem::FileExists(beside.c_str()))
				given = {"-settings", beside};
		}
		for (size_t i = 0; i < given.size(); i++)
		{
			if (given[i] != "-settings" || i + 1 >= given.size())
			{
				out->push_back(given[i]);
				continue;
			}
			std::string file = given[++i];
			if (!Path::IsAbsolute(file))
				file = Path::Canonicalize(Path::Combine(FileSystem::GetWorkingDirectory(), file));
			const std::optional<std::string> text = FileSystem::ReadFileToString(file.c_str());
			if (!text)
			{
				std::fprintf(stderr, "ps2n-host: cannot read %s\n", file.c_str());
				return false;
			}
			const std::string folder(Path::GetDirectory(file));
			for (std::string_view line : StringUtil::SplitString(*text, '\n', false))
			{
				line = StringUtil::StripWhitespace(line);
				if (line.empty() || line.front() == '#')
					continue;
				out->push_back(StringUtil::ReplaceAll(line, "%GAME%", folder));
			}
		}
		return true;
	}

	// Reads a script of controller input (-pad; PrintUsage() has the format).
	bool LoadPadScript(const std::string& path)
	{
		static const struct
		{
			const char* name;
			u32 input;
		} kInputs[] = {
			{"up", PadDualshock2::PAD_UP}, {"right", PadDualshock2::PAD_RIGHT}, {"down", PadDualshock2::PAD_DOWN},
			{"left", PadDualshock2::PAD_LEFT}, {"triangle", PadDualshock2::PAD_TRIANGLE}, {"circle", PadDualshock2::PAD_CIRCLE},
			{"cross", PadDualshock2::PAD_CROSS}, {"square", PadDualshock2::PAD_SQUARE}, {"select", PadDualshock2::PAD_SELECT},
			{"start", PadDualshock2::PAD_START}, {"l1", PadDualshock2::PAD_L1}, {"l2", PadDualshock2::PAD_L2},
			{"r1", PadDualshock2::PAD_R1}, {"r2", PadDualshock2::PAD_R2}, {"l3", PadDualshock2::PAD_L3},
			{"r3", PadDualshock2::PAD_R3}, {"l_up", PadDualshock2::PAD_L_UP}, {"l_right", PadDualshock2::PAD_L_RIGHT},
			{"l_down", PadDualshock2::PAD_L_DOWN}, {"l_left", PadDualshock2::PAD_L_LEFT}, {"r_up", PadDualshock2::PAD_R_UP},
			{"r_right", PadDualshock2::PAD_R_RIGHT}, {"r_down", PadDualshock2::PAD_R_DOWN}, {"r_left", PadDualshock2::PAD_R_LEFT},
		};

		const std::optional<std::string> text = FileSystem::ReadFileToString(path.c_str());
		if (!text)
		{
			std::fprintf(stderr, "ps2n-host: cannot read %s\n", path.c_str());
			return false;
		}

		u32 line_number = 0;
		for (std::string_view line : StringUtil::SplitString(*text, '\n', false))
		{
			line_number++;
			if (const size_t hash = line.find('#'); hash != std::string_view::npos)
				line = line.substr(0, hash);
			std::string columns(line);
			for (char& c : columns)
			{
				if (c == '\t' || c == '\r')
					c = ' ';
			}
			const std::vector<std::string_view> words = StringUtil::SplitString(columns, ' ', true);
			if (words.empty())
				continue;

			const std::optional<u32> frame = StringUtil::FromChars<u32>(words[0]);
			const std::optional<u32> held = words.size() > 2 ? StringUtil::FromChars<u32>(words[2]) : std::optional<u32>(2);
			const std::optional<float> value = words.size() > 3 ? StringUtil::FromChars<float>(words[3]) : std::optional<float>(1.0f);
			std::optional<u32> input;
			if (words.size() > 1)
			{
				for (const auto& known : kInputs)
				{
					if (words[1] == known.name)
						input = known.input;
				}
			}
			if (!frame || !input || !held || *held == 0 || !value || *value < 0.0f || *value > 1.0f || words.size() > 4)
			{
				std::fprintf(stderr, "ps2n-host: %s, line %u: expected \"<frame> <input> [<frames held> [<value from 0 to 1>]]\"\n",
					path.c_str(), line_number);
				return false;
			}

			s_pad_events.push_back({*frame, *input, *value});
			s_pad_events.push_back({*frame + *held, *input, 0.0f});
		}

		// In frame order; at the same frame, as the script has them.
		std::stable_sort(s_pad_events.begin(), s_pad_events.end(), [](const PadEvent& a, const PadEvent& b) { return a.frame < b.frame; });
		return true;
	}

	// Every log line of the core comes through here, on whichever thread wrote
	// it. The guest's own output is the lines in the two colours the core
	// reserves for the EE and IOP consoles (pcsx2/DebugTools/Debug.h).
	void LogCallback(LOGLEVEL level, ConsoleColors color, std::string_view message)
	{
		if (color != Color_Cyan && color != Color_Yellow)
			return;

		{
			// The guest prints on the CPU thread, so the frame count and the cycle
			// count read here are those of that moment.
			std::lock_guard lock(s_guest_mutex);
			s_guest_lines.emplace_back(message);
			s_guest_times.push_back({s_frames, cpuRegs.cycle});
		}

		// Only note it here. This can run in the middle of a guest instruction,
		// so the machine is stopped from the frame callback instead.
		if (!s_options.marker.empty() && message.find(s_options.marker) != std::string_view::npos)
			s_marker_seen.store(true);

		// A program that times its own workloads prints "bench <name> start"
		// before one and "bench <name> = <result>" after it (tests/programs/
		// bench.s). The guest prints on the CPU thread, so the clock and the
		// cycle count read here are those of that moment.
		if (message.starts_with("bench "))
		{
			std::string_view rest = message.substr(6);
			while (!rest.empty() && (rest.back() == '\n' || rest.back() == '\r'))
				rest.remove_suffix(1);

			const auto now = std::chrono::steady_clock::now();
			if (rest.ends_with(" start"))
			{
				s_bench_name = std::string(rest.substr(0, rest.size() - 6));
				s_bench_start = now;
				s_bench_start_cycle = cpuRegs.cycle;
			}
			else if (const size_t equals = rest.find(" = "); equals != std::string_view::npos && rest.substr(0, equals) == s_bench_name)
			{
				const double ms = std::chrono::duration<double, std::milli>(now - s_bench_start).count();
				const u64 cycles = cpuRegs.cycle - s_bench_start_cycle;
				s_bench_lines.push_back(fmt::format("ps2n-host: bench {}: {:.1f} ms, {} EE cycles, {:.0f} million cycles per second",
					s_bench_name, ms, cycles, ms > 0.0 ? static_cast<double>(cycles) / ms / 1000.0 : 0.0));
				s_bench_name.clear();
			}
		}
	}

	bool WriteGuestOutput()
	{
		if (s_options.out_path.empty())
			return true;

		std::FILE* fp = FileSystem::OpenCFile(s_options.out_path.c_str(), "wb");
		if (!fp)
		{
			std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.out_path.c_str());
			return false;
		}

		std::lock_guard lock(s_guest_mutex);
		for (const std::string& line : s_guest_lines)
		{
			std::fwrite(line.data(), 1, line.size(), fp);
			std::fputc('\n', fp);
		}
		std::fclose(fp);

		if (!s_options.times_path.empty())
		{
			fp = FileSystem::OpenCFile(s_options.times_path.c_str(), "wb");
			if (!fp)
			{
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.times_path.c_str());
				return false;
			}
			std::fputs("# frames shown, EE cycle count, line\n", fp);
			for (size_t i = 0; i < s_guest_lines.size(); i++)
			{
				std::fprintf(fp, "%5u %12llu  ", s_guest_times[i].frames, static_cast<unsigned long long>(s_guest_times[i].cycle));
				std::fwrite(s_guest_lines[i].data(), 1, s_guest_lines[i].size(), fp);
				std::fputc('\n', fp);
			}
			std::fclose(fp);
		}
		return true;
	}

	bool InitializeConfig()
	{
		const Options& o = s_options;

		if (!FileSystem::FileExists(o.bios_path.c_str()))
		{
			std::fprintf(stderr, "ps2n-host: BIOS image not found: %s\n", o.bios_path.c_str());
			return false;
		}
		if (!o.selftest && !FileSystem::FileExists(o.boot_path.c_str()))
		{
			std::fprintf(stderr, "ps2n-host: file to boot not found: %s\n", o.boot_path.c_str());
			return false;
		}

		EmuFolders::SetAppRoot();
		if (!EmuFolders::SetResourcesDirectory())
			return false;

		// Without this the core would use the user's own PCSX2 data directory
		// (Documents\PCSX2 on Windows): its settings, memory cards and logs.
		if (!FileSystem::EnsureDirectoryExists(o.data_dir.c_str(), true))
		{
			std::fprintf(stderr, "ps2n-host: cannot create data directory %s\n", o.data_dir.c_str());
			return false;
		}
		EmuConfig.CustomDataPath = Path::RealPath(o.data_dir);
		if (!EmuFolders::SetDataDirectory(nullptr))
		{
			std::fprintf(stderr, "ps2n-host: cannot use data directory %s\n", o.data_dir.c_str());
			return false;
		}
		if (!EmuFolders::DataRoot.starts_with(EmuConfig.CustomDataPath))
		{
			// A portable.ini beside the executable takes priority over the custom
			// path. Refuse rather than write somewhere unexpected.
			std::fprintf(stderr, "ps2n-host: the core chose data directory %s instead of %s\n",
				EmuFolders::DataRoot.c_str(), EmuConfig.CustomDataPath.c_str());
			return false;
		}

		CrashHandler::SetWriteDirectory(EmuFolders::DataRoot);

		const char* error;
		if (!VMManager::PerformEarlyHardwareChecks(&error))
		{
			std::fprintf(stderr, "ps2n-host: %s\n", error);
			return false;
		}

		// The core's on-screen display needs a font even when nothing is shown.
		{
			const std::string font_path =
				EmuFolders::GetOverridableResourcePath("fonts" FS_OSPATH_SEPARATOR_STR "Roboto-Regular.ttf");
			const auto font_data = FileSystem::MapBinaryFileForRead(font_path.c_str());
			if (font_data.empty())
			{
				std::fprintf(stderr, "ps2n-host: cannot load font %s\n", font_path.c_str());
				return false;
			}

			std::vector<ImGuiManager::FontInfo> fonts;
			ImGuiManager::FontInfo fi{};
			fi.data = font_data;
			fi.exclude_ranges = {};
			fi.face_name = nullptr;
			fi.is_emoji_font = false;
			fonts.push_back(fi);
			ImGuiManager::SetFonts(std::move(fonts));
		}

		MemorySettingsInterface& si = s_settings;
		Host::Internal::SetBaseSettingsLayer(&si);
		// From a game's folder the wizard made, under the game's own settings,
		// the defaults the wizard showed for them (docs/adr/0032); what follows
		// sets the same values again, as the options have them.
		if (o.packaged)
			ps2n::game::SetDefaults(si);
		else
			VMManager::SetDefaultSettings(si, true, true, true, true, true);

		// PCSX2's settings given for this run (-pcsx2-setting; docs/adr/0069),
		// before what the host sets itself, which they must leave as the host's
		// own options have it (checked at the end).
		for (const std::string& given : o.pcsx2_settings)
		{
			Pcsx2Setting setting;
			SplitPcsx2Setting(given, &setting); // checked when given
			si.SetStringValue(setting.section.c_str(), setting.key.c_str(), setting.value.c_str());
		}

		// The BIOS is used where it is. The core keeps the console's NVRAM in
		// files beside this path, so a link given here is deliberately not
		// resolved to what it points at.
		const std::string bios_path = Path::Canonicalize(
			Path::IsAbsolute(o.bios_path) ? o.bios_path : Path::Combine(FileSystem::GetWorkingDirectory(), o.bios_path));
		si.SetStringValue("Folders", "Bios", std::string(Path::GetDirectory(bios_path)).c_str());
		si.SetStringValue("Filenames", "BIOS", std::string(Path::GetFileName(bios_path)).c_str());

		// CPU providers. VU1 stays on the CPU thread so that runs repeat: PCSX2's
		// own default, on a computer with three cores or more, is its VU thread
		// ("MTVU"), which only -pcsx2-vu-thread switches on here: for stock
		// PCSX2 as its users mostly have it, and for PS2Native's VU provider on
		// that thread (docs/adr/0050, docs/adr/0051).
		//
		// With PS2Native's EE provider the core is told its recompiler is in
		// use: code shared by all providers then behaves as it does for the
		// recompiler, which is the configuration games are tested with (no
		// cache emulation, TLB misses logged rather than raised).
		si.SetBoolValue("EmuCore/CPU/Recompiler", "EnableEE", o.ee != EEProvider::Interp);
		si.SetBoolValue("EmuCore/CPU/Recompiler", "EnableIOP", o.iop_jit);
		si.SetBoolValue("EmuCore/CPU/Recompiler", "EnableVU0", o.vu_jit);
		si.SetBoolValue("EmuCore/CPU/Recompiler", "EnableVU1", o.vu_jit);
		// VU1 on PCSX2's own VU thread (docs/adr/0051). Where a game is played in
		// a window: as the settings have it, which is PCSX2's own default for the
		// computer (on with three processor cores or more), a game's own setting
		// over it, and PCSX2's game database over both. In every other run: on
		// the CPU thread, unless the option asks for the thread.
		if (o.pcsx2_vu_thread)
			si.SetBoolValue("EmuCore/Speedhacks", "vuThread", *o.pcsx2_vu_thread);
		else if (!o.window)
			si.SetBoolValue("EmuCore/Speedhacks", "vuThread", false);

		si.SetBoolValue("EmuCore", "HostFs", o.host_fs);

		// The console's clock, which the IOP's modules read: two runs started a
		// minute apart are not the same machine unless it starts at the same
		// time in both. So a run that is not played in a window starts at one
		// fixed time (the one PCSX2 gives its input recordings: 2020-03-04,
		// midnight), unless -clock says otherwise; someone playing gets this
		// computer's time of day. The host sets it in every case, rather than
		// leave the time of day to the core, so that a session can write down
		// the time it started at, and a replay start at it again.
		if (o.clock_at)
		{
			s_clock_used = *o.clock_at;
		}
		else if (o.clock_fixed)
		{
			s_clock_used = {2020, 3, 4, 0, 0, 0};
		}
		else
		{
			const std::time_t now = std::time(nullptr);
			std::tm local = {};
#ifdef _WIN32
			localtime_s(&local, &now);
#else
			localtime_r(&now, &local);
#endif
			s_clock_used = {local.tm_year + 1900, local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec};
		}
		si.SetBoolValue("EmuCore", "ManuallySetRealTimeClock", true);
		si.SetIntValue("EmuCore", "RtcYear", s_clock_used[0] - 2000);
		si.SetIntValue("EmuCore", "RtcMonth", s_clock_used[1]);
		si.SetIntValue("EmuCore", "RtcDay", s_clock_used[2]);
		si.SetIntValue("EmuCore", "RtcHour", s_clock_used[3]);
		si.SetIntValue("EmuCore", "RtcMinute", s_clock_used[4]);
		si.SetIntValue("EmuCore", "RtcSecond", s_clock_used[5]);

		// The game's patches (ADR 0025): the widescreen group of its patch file,
		// which the host takes from PCSX2's archive when the game has booted.
		// With it, the game's films, made for the console's own picture, keep
		// their proportions in the middle of the wide one (the maintainer's
		// choice), as PCSX2 can show them; it changes only how the picture is
		// shown. 4:3 and not "Auto 4:3/3:2", which the renderer turns back into
		// the patch's own 16:9 (CalculateDrawDstRect in GSRenderer.cpp).
		si.SetBoolValue("EmuCore", "EnableWideScreenPatches", o.patch_widescreen);
		if (o.patch_widescreen)
			si.SetStringValue("EmuCore/GS", "FMVAspectRatioSwitch", "4:3");

		// PCSX2's EE cycle rate: its overclock, which a game's patch may ask for.
		si.SetIntValue("EmuCore/Speedhacks", "EECycleRate", o.ee_cycle_rate);

		si.SetIntValue("EmuCore/GS", "Renderer", static_cast<int>(o.renderer));
		si.SetFloatValue("EmuCore/GS", "upscale_multiplier", static_cast<float>(o.upscale));

		// None of PCSX2's hotkeys, with a window or without: they open its own
		// interface, save states, change settings. A game has none of that.
		si.ClearSection("Hotkeys");

		if (o.window)
		{
			// Someone is playing. Everything else stays as PCSX2 sets it up by
			// default (VMManager::SetDefaultSettings above): the frame limiter
			// holds the machine to the console's speed, the sound goes to the
			// system's output, the pad in port 1 is on the keyboard, port 2 is
			// empty, controllers are looked for, and slot 1 holds a memory card,
			// which the core makes in the data directory when there is none.
			si.SetBoolValue("SPU2/Output", "OutputMuted", o.mute);

#ifdef _WIN32
			// Exclusive full screen disallowed (ps2n::game::SetDefaults has why);
			// a game's own settings file may allow it.
			si.SetIntValue("EmuCore/GS", "ExclusiveFullscreenControl", 0);
#endif

			// The player's own controls, where they set them in the menu over the
			// game: in the place of the defaults (host/menu.h, docs/adr/0060).
			if (ps2n::host::menu::LoadControls(si, EmuFolders::DataRoot))
				std::fputs("ps2n-host: the controls are the player's own (inputprofiles/controls.ini)\n", stderr);

			// Port 2 empty when the machine starts, whatever the controls give
			// player 2: a second player's controller is put in between two
			// frames, once it has something to play with, so that a session
			// written down has the moment (ConnectSecondController,
			// docs/adr/0064).
			si.SetStringValue("Pad2", "Type", Pad::GetControllerInfo(Pad::ControllerType::NotConnected)->name);

			// What the core can draw over the picture: none of it, unless asked
			// for (docs/adr/0012-ps2native-branding-not-pcsx2s.md).
			if (!o.osd)
			{
				si.SetIntValue("EmuCore/GS", "OsdMessagesPos", 0);
				si.SetIntValue("EmuCore/GS", "OsdPerformancePos", 0);
				for (const char* name : {"OsdShowSpeed", "OsdShowFPS", "OsdShowVPS", "OsdShowCPU", "OsdShowGPU", "OsdShowGPUDebug",
						 "OsdShowGPUStats", "OsdShowGPUShadersStats", "OsdShowResolution", "OsdShowGSStats", "OsdShowIndicators",
						 "OsdShowSettings", "OsdshowPatches", "OsdShowInputs", "OsdShowFrameTimes", "OsdShowVersion",
						 "OsdShowHardwareInfo", "OsdShowVideoCapture", "OsdShowInputRec", "OsdShowTextureReplacements"})
				{
					si.SetBoolValue("EmuCore/GS", name, false);
				}
			}
		}
		else
		{
			// Run as fast as the host allows, with nothing presented.
			si.SetBoolValue("EmuCore/GS", "FrameLimitEnable", false);
			si.SetIntValue("EmuCore/GS", "VsyncEnable", 0);

			// No sound device, no input devices, and no memory cards unless a
			// folder of them is given (-memcards: a session run again has the
			// cards it began with). Then both slots hold one, as they always do
			// in a window: where the session began without a card, the core
			// made a new one when the machine started, and it makes one here
			// the same way (8 MB, unformatted).
			si.SetStringValue("SPU2/Output", "Backend", "Null");
			si.SetBoolValue("InputSources", "SDL", false);
			si.SetBoolValue("InputSources", "XInput", false);
			Pad::ClearPortBindings(si, 0);
			const bool cards = !o.memcards_dir.empty();
			if (cards)
				si.SetStringValue("Folders", "MemoryCards", o.memcards_dir.c_str());
			for (u32 i = 0; i < 2; i++)
			{
				const std::string name = fmt::format("Mcd{:03}.ps2", i + 1);
				si.SetBoolValue("MemoryCards", fmt::format("Slot{}_Enable", i + 1).c_str(), cards);
				si.SetStringValue("MemoryCards", fmt::format("Slot{}_Filename", i + 1).c_str(), cards ? name.c_str() : "");
			}
		}

		// The core only forwards the guest's console output when one of its own
		// log sinks is on, so the file log is always written.
		if (!o.log_path.empty())
			VMManager::Internal::SetFileLogPath(o.log_path);
		si.SetBoolValue("Logging", "EnableSystemConsole", o.echo);
		si.SetBoolValue("Logging", "EnableFileLogging", true);
		si.SetBoolValue("Logging", "EnableTimestamps", false);
		si.SetBoolValue("Logging", "EnableVerbose", false);
		si.SetBoolValue("Logging", "EnableEEConsole", true);
		si.SetBoolValue("Logging", "EnableIOPConsole", true);

		// Each PCSX2 setting given is still as last given (a replayed session's
		// and the options' may name the same one): what the host sets itself is
		// its options' to say.
		std::map<std::pair<std::string, std::string>, std::string> last_given;
		for (const std::string& given : o.pcsx2_settings)
		{
			Pcsx2Setting setting;
			SplitPcsx2Setting(given, &setting);
			last_given[{setting.section, setting.key}] = setting.value;
		}
		for (const auto& [name, value] : last_given)
		{
			if (si.GetStringValue(name.first.c_str(), name.second.c_str()) != value)
			{
				std::fprintf(stderr, "ps2n-host: -pcsx2-setting %s/%s=%s: the host sets that itself, as its own options say\n",
					name.first.c_str(), name.second.c_str(), value.c_str());
				return false;
			}
		}

		VMManager::Internal::LoadStartupSettings();
		Log::SetHostOutputLevel(LOGLEVEL_INFO, &LogCallback);
		return true;
	}

	void DrainQueue()
	{
		for (;;)
		{
			std::function<void()> function;
			{
				std::lock_guard lock(s_queue_mutex);
				if (s_queue.empty())
					return;
				function = std::move(s_queue.front());
				s_queue.pop_front();
			}
			function();
		}
	}

	// What the window passes on (window.h). Each of these is called on the main
	// thread; what it has for the machine goes to the CPU thread, which takes it
	// up between two frames.
	void OnWindowKey(u32 code, bool pressed)
	{
		// Esc, and every key while the menu over the game is open, are the
		// menu's (host/menu.h); the others the controller's.
		ps2n::host::RunOnCPUThread(
			[code, pressed]() {
				if (!ps2n::host::menu::OnKey(code, pressed))
					InputManager::InvokeEvents(InputManager::MakeHostKeyboardKey(code), pressed ? 1.0f : 0.0f);
			},
			false);
	}

	// The pointer, which only the menu uses.
	void OnWindowPointerMoved(float x, float y)
	{
		ps2n::host::RunOnCPUThread([x, y]() { ps2n::host::menu::OnPointerMoved(x, y); }, false);
	}

	void OnWindowPointerButton(u32 button, bool pressed)
	{
		ps2n::host::RunOnCPUThread([button, pressed]() { ps2n::host::menu::OnPointerButton(button, pressed); }, false);
	}

	void OnWindowWheel(float dx, float dy)
	{
		ps2n::host::RunOnCPUThread([dx, dy]() { ps2n::host::menu::OnWheel(dx, dy); }, false);
	}

	// The pointer is used over the picture while the menu is open: it does not
	// hide then (host/pointer_hiding.h). Main thread.
	bool OnWindowPointerUsed()
	{
		return ps2n::host::menu::IsOpen();
	}

	void OnWindowPointerHidden()
	{
		ps2n::host::RunOnCPUThread([]() { ps2n::host::menu::OnPointerHidden(); }, false);
	}

	void OnWindowResized(u32 width, u32 height, float scale)
	{
		ps2n::host::RunOnCPUThread(
			[width, height, scale]() {
				if (MTGS::IsOpen())
					MTGS::ResizeDisplayWindow(width, height, scale);
			},
			false);
	}

	void OnWindowFocusLost()
	{
		// The keys that are down will come up in some other window.
		ps2n::host::RunOnCPUThread(
			[]() {
				InputManager::ClearBindStateFromSource(InputManager::MakeHostKeyboardKey(0));
				ps2n::host::menu::OnFocusLost();
			},
			false);
	}

	void OnWindowShotRequested(uint32_t number)
	{
		if (number != 0)
			s_shot_requested.store(number);
	}

	// The window's close button or Alt+F4 (`ask`) open the menu over the game on
	// Quit's question (host/menu.h, docs/adr/0060): what was not saved in the
	// game is lost. Pressed again while that question shows, they are Quit chosen
	// there. While the game is not running its frames (still starting, or held
	// up: the menu could not come), they close it at once, as before. The menu's
	// own Quit, and a check, close it without asking. Main thread.
	void OnWindowCloseRequested(bool ask)
	{
		const long long now_ns =
			std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
		const bool running = s_last_frame_ns.load() != 0 && now_ns - s_last_frame_ns.load() < 1'000'000'000;
		if (!ask || (!running && !ps2n::host::menu::IsOpen()))
		{
			s_close_requested.store(true);
			return;
		}
		if (ps2n::host::menu::IsAskingQuit())
			ps2n::host::RunOnCPUThread([]() { ps2n::host::menu::ConfirmQuit(); }, false);
		else
			ps2n::host::RunOnCPUThread([]() { ps2n::host::menu::AskQuit(); }, false);
	}

	// A controller put into port 2 for a second player (docs/adr/0064), as PCSX2
	// puts one in when a port's type changes while a game runs (Pad::LoadConfig):
	// the console sees one plugged in. Between two frames, on the CPU thread;
	// written down where a session is (session::NoteConnect), and put in at the
	// same frame where a session is run again (session::ConnectAt). There until
	// the run ends: a player's controller that goes (put down, its battery flat)
	// leaves it in, as it leaves the one in port 1.
	void ConnectSecondController()
	{
		if (s_port2_connected)
			return;
		s_port2_connected = true;
		{
			std::unique_lock<std::mutex> lock = Host::GetSettingsLock();
			// In the settings too: the core reads the ports' types from them again
			// (when a game's executable starts, VMManager::ApplyCoreSettings), and
			// binds the inputs of a port only where it takes one to be there
			// (InputManager::AddPadBindings).
			s_settings.SetStringValue("Pad2", "Type", Pad::GetControllerInfo(Pad::ControllerType::DualShock2)->name);
			EmuConfig.Pad.Ports[1].Type = Pad::ControllerType::DualShock2;
			Pad::LoadConfig(*Host::GetSettingsInterface());
		}
		VMManager::ReloadInputBindings(true);
		ps2n::host::session::NoteConnect(s_frames, 1);
		std::fprintf(stderr, "ps2n-host: a controller put into port 2 at frame %u, for a second player\n", s_frames);
	}

	// Gives the controllers connected since the last frame to the players
	// (host/menu.h, GiveController; docs/adr/0064): the first to player 1,
	// beside the keyboard, where the controls are the defaults, as before; the
	// next to player 2, whose controller is then put into port 2. Each gets the
	// mapping PCSX2 would make for it automatically. Those connected together
	// in the order of their numbers ("SDL-0" before "SDL-1"). CPU thread,
	// between two frames.
	void GiveControllers()
	{
		std::vector<std::string> devices;
		{
			std::lock_guard lock(s_queue_mutex);
			devices.swap(s_controllers_connected);
		}
		std::sort(devices.begin(), devices.end(),
			[](const std::string& a, const std::string& b) { return a.size() != b.size() ? a.size() < b.size() : a < b; });
		bool given = false;
		for (const std::string& device : devices)
		{
			const std::vector<std::pair<std::string, std::string>> connected = InputManager::EnumerateDevices();
			std::optional<ps2n::host::menu::Given> to;
			{
				std::unique_lock<std::mutex> lock = Host::GetSettingsLock();
				to = ps2n::host::menu::GiveController(s_settings, device, connected);
			}
			if (to)
			{
				given = true;
				std::fprintf(stderr, "ps2n-host: %s plays for player %u (%u inputs)%s\n", device.c_str(), to->port + 1, to->inputs,
					to->port == 0 ? ", beside the keyboard" : "");
			}
		}
		if (given)
			VMManager::ReloadInputBindings(true);
		ps2n::host::ConnectSecondControllerIfPlayed();
		ps2n::host::menu::Refresh();
	}

	// Writes the picture the GS has on display, at the internal resolution,
	// for a check that asked for it through the window (window::kShotMessage):
	// shot-<number>.png beside the session's last frame. Any renderer: a
	// picture Vulkan presents cannot be photographed from the screen here.
	void WriteShot(u32 number)
	{
		if (s_options.renderer == GSRendererType::Null || s_options.frame_path.empty())
			return;
		u32 width = 0, height = 0;
		std::vector<u32> pixels;
		const std::string path = Path::Combine(Path::GetDirectory(s_options.frame_path), fmt::format("shot-{}.png", number));
		if (!MTGS::SaveMemorySnapshot(0, 0, false, false, &width, &height, &pixels) || pixels.empty())
		{
			std::fprintf(stderr, "ps2n-host: shot %u: nothing on display\n", number);
			return;
		}
		for (u32& pixel : pixels)
			pixel |= 0xFF000000u;
		// Written under another name first: the check waits for this one. (The
		// name given to SaveToFile only chooses the format.)
		const std::string part = path + ".part";
		const RGBA8Image image(width, height, pixels.data());
		std::FILE* file = FileSystem::OpenCFile(part.c_str(), "wb");
		const bool written = file && image.SaveToFile(path.c_str(), file);
		if (file)
			std::fclose(file);
		if (!written || !FileSystem::RenamePath(part.c_str(), path.c_str()))
			std::fprintf(stderr, "ps2n-host: cannot write %s\n", path.c_str());
	}

	// The images the EE's provider is given, of those the host has: of the
	// executables', all of them or the one -image names, with the image of the
	// code it ran outside its own and those of the executables it loads itself
	// (<id>_loads_<name>); the BIOS's, unless -bios-static off. `found`: false
	// when -image names none.
	std::vector<const ps2n::ee::ImageInfo*> ChooseEeImages(const ps2n::ee::ImageInfo* const* images, size_t count, bool* found)
	{
		std::vector<const ps2n::ee::ImageInfo*> chosen;
		*found = s_options.image_id.empty();
		for (size_t i = 0; i < count; i++)
		{
			const ps2n::ee::ImageInfo* image = images[i];
			if (image->kind == ps2n::ee::kImageBios)
			{
				if (s_options.bios_static)
					chosen.push_back(image);
			}
			else if (s_options.image_id.empty() || s_options.image_id == image->id)
			{
				chosen.push_back(image);
				*found = true;
			}
			else if (image->kind == ps2n::ee::kImageOutside && image->id == s_options.image_id + "_outside")
			{
				chosen.push_back(image);
			}
			else if (image->kind == ps2n::ee::kImageLoaded && std::string_view(image->id).starts_with(s_options.image_id + "_loads_"))
			{
				chosen.push_back(image);
			}
		}
		return chosen;
	}

	// The menu over the game (host/menu.h; docs/adr/0060), opened with Esc. The
	// machine is held here while it is open, between two frames, where the
	// window's requests are taken up (OnGuestFrame). The core is told it is
	// paused (its sound and vibration paused, its frame limiter started again
	// after) and running again before the frame's event test ends, so that
	// execution is never left: nothing of the machine changes, and a session in
	// which the menu was opened runs again as itself. What was held of the
	// controller comes up as the menu opens and as it closes: in between, the
	// keys and the controllers are the menu's. CPU thread.
	void HoldForMenu()
	{
		InterruptFramePacing();
		const auto opened = std::chrono::steady_clock::now();
		s_menu_opened++;
		VMManager::SetState(VMState::Paused);
		Pad::ResetAllControllerInputs();
		ps2n::host::menu::Open(!s_options.window_title.empty() ? s_options.window_title :
							   !s_game_title.empty()           ? s_game_title :
																 std::string(kWindowTitle));

		// The menu's frames, about 60 a second, until it closes or the window is.
		auto next = std::chrono::steady_clock::now();
		while (!s_close_requested.load())
		{
			DrainQueue();
			InputManager::PollSources();
			if (const u32 shot = s_shot_requested.exchange(0))
				WriteShot(shot);
			if (!ps2n::host::menu::Tick())
				break;
			next += std::chrono::microseconds(16667);
			const auto now = std::chrono::steady_clock::now();
			if (next < now)
				next = now;
			std::this_thread::sleep_until(next);
		}

		ps2n::host::menu::Close();
		Pad::ResetAllControllerInputs();
		bool reboot = false;
		if (ps2n::host::menu::QuitChosen())
		{
			// Quit: as the window's close button, the session ending at this frame.
			s_close_requested.store(true);
			ps2n::host::window::RequestClose();
		}
		else if (ps2n::host::menu::RebootChosen() && !s_close_requested.load())
		{
			// Reboot: the machine reset as PCSX2 resets it, once this frame's event
			// test is over and execution has been left (VMManager::Reset; the run's
			// loop in CPUThreadMain). Written down at this frame, so that the session
			// runs again as itself.
			reboot = true;
			ps2n::host::session::NoteReboot(s_frames);
		}
		VMManager::SetState(VMState::Running);
		if (reboot)
			VMManager::Reset(); // running: only marks the machine to be reset (VMState::Resetting)
		s_menu_time += std::chrono::steady_clock::now() - opened;
	}

	// Reads back the frame the GS has on display and fingerprints it, so that
	// two runs can be held to having drawn the same picture. At the internal
	// resolution, without the aspect-ratio correction a window would apply.
	// `along_the_way`: one of the frames looked at before the run stops
	// (-frame-every), reported and named with its frame number.
	void CaptureFrame(bool along_the_way = false)
	{
		if (s_options.renderer == GSRendererType::Null)
			return;

		const std::string label = along_the_way ? fmt::format("frame {}: ", s_frames) : std::string("frame ");
		std::string& line = along_the_way ? s_frame_lines.emplace_back() : s_frame_line;

		u32 width = 0, height = 0;
		std::vector<u32> pixels;
		if (!MTGS::SaveMemorySnapshot(0, 0, false, false, &width, &height, &pixels) || pixels.empty())
		{
			line = along_the_way ? fmt::format("ps2n-host: {}nothing on display", label) : std::string("ps2n-host: no frame was on display");
			return;
		}

		// What is seen is the colour; the fourth byte is whatever the program
		// left in the frame buffer's alpha.
		u64 hash = 14695981039346656037ull;
		for (const u32 pixel : pixels)
		{
			for (u32 shift = 0; shift < 24; shift += 8)
				hash = (hash ^ ((pixel >> shift) & 0xFFu)) * 1099511628211ull;
		}
		line = fmt::format("ps2n-host: {}{}x{}, fingerprint {:016X}", label, width, height, hash);

		if (!s_options.frame_path.empty())
		{
			// Along the way: the file's name with the frame number before its extension.
			std::string path = s_options.frame_path;
			if (along_the_way)
			{
				const std::string_view extension = Path::GetExtension(path);
				const std::string stem(Path::StripExtension(path));
				path = fmt::format("{}-{:06}{}{}", stem, s_frames, extension.empty() ? "" : ".", extension);
			}

			for (u32& pixel : pixels)
				pixel |= 0xFF000000u;
			const RGBA8Image image(width, height, pixels.data());
			if (!image.SaveToFile(path.c_str()))
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", path.c_str());
		}
	}

	// Fingerprints the sound hardware, so that two runs can be held to making
	// the same sound, whether anything plays it or not. It covers the SPU2's
	// registers and its memory. That memory holds the samples the program gave
	// it, the working memory of its reverberation, and the last 512 samples of
	// everything it mixed: its mixer writes them there, as the console's does
	// (pcsx2/SPU2/Mixer.cpp). The SPU2 runs on the CPU thread, in the IOP's
	// time, so two runs that are at the same place at the same time and made
	// the same sound have the same fingerprint.
	void CaptureSound(bool along_the_way = false)
	{
		u64 hash = 14695981039346656037ull;
		const auto add = [&hash](const s16* words, size_t count) {
			for (size_t i = 0; i < count; i++)
				hash = (hash ^ static_cast<u16>(words[i])) * 1099511628211ull;
		};
		add(spu2regs, std::size(spu2regs));
		add(_spu2mem, std::size(_spu2mem));

		if (along_the_way)
			s_sound_lines.push_back(fmt::format("ps2n-host: sound at frame {}: fingerprint {:016X}", s_frames, hash));
		else
			s_sound_line = fmt::format("ps2n-host: sound at the last frame: fingerprint {:016X}", hash);
	}

	bool WriteIopFunctionsRan(const char* path, size_t* count);

	void ReportIop()
	{
		using ull = unsigned long long;
		const ps2n::iop::Stats st = ps2n::iop::GetStats();
		std::fprintf(stderr,
			"ps2n-host: PS2Native's IOP provider: %llu stretches of IOP time, %llu blocks begun, %llu instructions in them; %llu blocks "
			"formed, %llu thrown away because their memory was written, the whole record %llu times; %llu SYSCALL and BREAK "
			"instructions; %llu times a wait loop let time pass; %llu imports of modules for which the core has a function, which did "
			"%llu of them itself\n",
			ull(st.stretches), ull(st.runs), ull(st.instructions), ull(st.formed), ull(st.thrown), ull(st.resets), ull(st.exceptions),
			ull(st.waits), ull(st.imports), ull(st.importsDone));
		std::fprintf(stderr,
			"ps2n-host: the IOP's blocks: %llu different ones by their instructions (%llu instructions); %llu of them compiled ahead of "
			"time (this host has %zu), which ran %llu times; %llu interpreted, which ran %llu times\n",
			ull(st.shapes), ull(st.shapeWords), ull(st.shapesCompiled), ps2n::iop::CompiledBlockCount(),
			ull(st.runs - st.runsInterpreted), ull(st.shapesInterpreted), ull(st.runsInterpreted));
		if (st.unknown)
		{
			std::fprintf(stderr,
				"ps2n-host: PS2Native's IOP provider: the blocks formed held %llu instructions of encodings PCSX2's IOP recompiler has "
				"nothing for; they are carried out as it carries them out, which is not at all\n",
				ull(st.unknown));
		}
		if (const char* what = ps2n::iop::Unsupported())
			std::fprintf(stderr, "ps2n-host: PS2Native's IOP provider does not carry out: %s\n", what);
		// That PCSX2's IOP recompiler carried out nothing, by its own table
		// (which it has only where the core was set up with it).
		if (s_options.iop_jit)
		{
			std::fprintf(stderr, "ps2n-host: PCSX2's IOP recompiler holds %u blocks after this run\n",
				ps2n::host::iopreport::RecompilerBlocks());
		}
		if (!s_options.iop_capture_path.empty())
		{
			if (ps2n::iop::WriteCapture(s_options.iop_capture_path.c_str()))
				std::fprintf(stderr, "ps2n-host: the blocks of IOP code that were interpreted, for the recompiler: %s\n",
					s_options.iop_capture_path.c_str());
			else
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.iop_capture_path.c_str());
		}
		if (!s_options.iop_functions_ran_path.empty())
		{
			size_t ran = 0;
			if (WriteIopFunctionsRan(s_options.iop_functions_ran_path.c_str(), &ran))
				std::fprintf(stderr, "ps2n-host: the %zu compiled blocks of IOP code that ran: %s\n", ran,
					s_options.iop_functions_ran_path.c_str());
			else
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.iop_functions_ran_path.c_str());
		}
	}

	// Code the program loaded, as a capture has it.
	void WriteOverlay(std::FILE* fp, const ps2n::ee::overlays::Overlay& overlay)
	{
		std::fprintf(fp,
			"\n# Code the program loaded, what was in memory together, followed from where it ran: %zu runs of words.\n"
			"[[overlay]]\n"
			"entries = [\n",
			overlay.runs.size());
		for (const uint32_t pc : overlay.entries)
			std::fprintf(fp, "  0x%08x,\n", pc);
		std::fputs("]\n", fp);
		for (const ps2n::ee::overlays::Run& run : overlay.runs)
		{
			std::fprintf(fp, "start = 0x%08x\nwords = [", run.start);
			for (size_t i = 0; i < run.words.size(); i++)
				std::fprintf(fp, "%s0x%08x,", (i % 8) ? " " : "\n  ", run.words[i]);
			std::fputs("\n]\n", fp);
		}
	}

	// What PS2Native's EE provider had to interpret of the executable, for the
	// recompiler (ps2n-recomp compile --capture), written to `path`: where the
	// executable has compiled code. At the run's end, and at the menu over the
	// game where the player compiles what the session met (docs/adr/0082):
	// `only_new` then, without the code the program loaded that runs compiled,
	// as single blocks, and is captured again for the compile after the session
	// (docs/adr/0091), for which no one is to wait there. False when it cannot
	// be written.
	bool WriteEeCapture(const char* path, bool only_new = false)
	{
		const ps2n::ee::Stats& stats = ps2n::ee::GetStats();
		if (!stats.image)
			return true;
		const std::vector<uint32_t> missing = ps2n::ee::GetMissingEntries();
		const std::vector<ps2n::ee::CapturedCode>& captured = ps2n::ee::GetCapturedCode();
		const std::vector<ps2n::ee::LoadedProgram> loaded = ps2n::ee::GetLoadedPrograms();
		std::FILE* fp = FileSystem::OpenCFile(path, "wb");
		if (!fp)
			return false;
		std::fprintf(fp,
			"# What PS2Native had to interpret of %s (CRC %08X).\n"
			"# Give this file to the recompiler (ps2n-recomp compile --capture) to have it compiled.\n"
			"\n"
			"# Addresses at which a block was interpreted.\n"
			"entries = [\n",
			stats.image->name, stats.image->crc);
		for (const uint32_t pc : missing)
			std::fprintf(fp, "  0x%08x,\n", pc);
		std::fputs("]\n", fp);

		// The same in each executable it loaded itself (ps2n-recomp compile
		// --loaded-by), by that executable's CRC.
		for (const ps2n::ee::LoadedProgram& p : loaded)
		{
			if (p.missing.empty())
				continue;
			std::fprintf(fp,
				"\n# The same in %s, which it loaded itself.\n"
				"[[program]]\n"
				"crc = 0x%08x\n"
				"entries = [\n",
				p.image->name, p.image->program_crc);
			for (const uint32_t pc : p.missing)
				std::fprintf(fp, "  0x%08x,\n", pc);
			std::fputs("]\n", fp);
		}

		for (const ps2n::ee::CapturedCode& code : captured)
		{
			std::fprintf(fp,
				"\n# Code found in memory in the place of the function at 0x%08x.\n"
				"[[code]]\n",
				code.start);
			if (code.program)
				std::fprintf(fp, "program = 0x%08x\n", code.program);
			std::fprintf(fp,
				"start = 0x%08x\n"
				"words = [",
				code.start);
			for (size_t i = 0; i < code.words.size(); i++)
				std::fprintf(fp, "%s0x%08x,", (i % 8) ? " " : "\n  ", code.words[i]);
			std::fputs("\n]\n", fp);
		}

		// The code the program loaded, over its executable's or beside it, that
		// nothing was compiled from, what was in memory together, followed from
		// where it ran (ps2n-recomp compile --outside; runtime/overlays.h).
		for (const ps2n::ee::overlays::Overlay& overlay : ps2n::ee::overlays::Get())
		{
			if (!only_new || overlay.is_new)
				WriteOverlay(fp, overlay);
		}
		const bool written = std::ferror(fp) == 0;
		return std::fclose(fp) == 0 && written;
	}

#if defined(PS2N_GAME_MODULE)
	// All of the EE's code the run met since it was last asked that no compiled
	// code was made from, as it was in memory together, taken for a compile of
	// it alone beside the game (compile_beside::Runner; docs/adr/0102). CPU
	// thread, between two frames.
	u64 s_ee_taken = 0; // how much of the EE's code that such a compile is given had been met then (ee::Stats)
	ps2n::host::compile_beside::Taken TakeWholeNewCode()
	{
		ps2n::host::compile_beside::Taken taken;
		auto ee = std::make_shared<std::vector<ps2n::ee::overlays::Taken>>();
		if (s_options.ee == EEProvider::Ps2n)
		{
			*ee = ps2n::ee::overlays::TakeNew();
			const ps2n::ee::Stats& stats = ps2n::ee::GetStats();
			s_ee_taken = stats.new_code - stats.new_code_left;
		}
		taken.ee = ee->size();
		taken.back = [ee]() { ps2n::ee::overlays::GiveBack(*ee); };
		taken.write = [ee](const std::string& folder) {
			std::FILE* fp = FileSystem::OpenCFile(Path::Combine(folder, "capture.toml").c_str(), "wb");
			if (!fp)
				return false;
			// (Made into overlays here, on the thread that writes them.)
			for (const ps2n::ee::overlays::Taken& part : *ee)
				WriteOverlay(fp, ps2n::ee::overlays::ToOverlay(part));
			const bool written = std::ferror(fp) == 0;
			return std::fclose(fp) == 0 && written;
		};
		return taken;
	}

	// What is taken for the compile beside the game that comes first
	// (compile_beside::Runner; docs/adr/0103): of the EE's code that no compiled
	// code was made from, the blocks its interpreter spends its time in, as far
	// as `most` instructions go, and none of them where they come to less than
	// `worth` of the EE's cycles since the counts began; the plans of micro
	// code and the shapes of the IOP's blocks met since it was last asked. CPU
	// thread, between two frames, whatever PCSX2's VU thread does.
	ps2n::host::compile_beside::Taken TakeNewCode(uint32_t most, double worth)
	{
		using Clock = std::chrono::steady_clock;
		const auto since = [](Clock::time_point* from) {
			const Clock::time_point now = Clock::now();
			const double ms = std::chrono::duration<double, std::milli>(now - *from).count();
			*from = now;
			return ms;
		};
		ps2n::host::compile_beside::Taken taken;
		Clock::time_point at = Clock::now();
		auto hot = std::make_shared<ps2n::ee::Hot>();
		if (s_options.ee == EEProvider::Ps2n)
		{
			*hot = ps2n::ee::TakeHot(ps2n::host::BesidePlan::kHotShare, most, worth);
			// (None of them with a word memory gives plainly: nothing to compile.)
			if (hot->overlay.entries.empty())
				hot->blocks.clear();
		}
		taken.ee = hot->blocks.size();
		taken.ee_instructions = hot->blocks.empty() ? 0 : hot->instructions;
		taken.ee_part = hot->all && !hot->blocks.empty() ? static_cast<double>(hot->ran) / static_cast<double>(hot->all) : 0.0;
		// (An instruction for a cycle, as TakeHot() holds them to `worth`.)
		taken.ee_held = hot->cycles && !hot->blocks.empty() ? static_cast<double>(hot->ran) / static_cast<double>(hot->cycles) : 0.0;
		taken.took_ee = since(&at);
		std::function<bool(const char*)> vu, iop;
		std::function<void()> vu_back, iop_back;
		if (s_options.vu_ps2n)
			taken.vu = ps2n::vu::TakeNew(&vu, &vu_back);
		taken.took_vu = since(&at);
		if (s_options.iop_ps2n)
			taken.iop = ps2n::iop::TakeNew(&iop, &iop_back);
		taken.took_iop = since(&at);
		// Where its compile fails or is stopped: each provider has it to give
		// again. CPU thread.
		taken.back = [hot, vu_back, iop_back]() {
			ps2n::ee::GiveBackHot(hot->blocks);
			if (vu_back)
				vu_back();
			if (iop_back)
				iop_back();
		};
		taken.write = [hot, vu, iop, has_vu = taken.vu != 0, has_iop = taken.iop != 0](const std::string& folder) {
			bool written = true;
			if (!hot->blocks.empty())
			{
				std::FILE* fp = FileSystem::OpenCFile(Path::Combine(folder, "capture.toml").c_str(), "wb");
				if (!fp)
					return false;
				WriteOverlay(fp, hot->overlay);
				written = std::ferror(fp) == 0;
				written = std::fclose(fp) == 0 && written;
			}
			if (has_vu)
				written = vu(Path::Combine(folder, "vu-capture.toml").c_str()) && written;
			if (has_iop)
				written = iop(Path::Combine(folder, "iop-capture.toml").c_str()) && written;
			return written;
		};
		return taken;
	}
#endif

	// -add-images-event, for checks (docs/adr/0102): the compiled code withheld
	// when the machine was set up, put in use beside the rest while the program
	// runs, as what is compiled while a game is played is. The IOP's, which
	// runs from the boot on, at the event test asked for; the vector units' and
	// that of what the program runs outside its executable each at the first
	// event test after code of its kind was carried out interpreted, so that a
	// short program's is put in use while the program uses it and not after.
	// Called at an event test; asks to be called at the next while anything is
	// still withheld.
	std::vector<const ps2n::ee::ImageInfo*> s_withheld_ee;
	bool s_withheld[3] = {}; // the EE's, the vector units', the IOP's: still withheld
	void AddWithheldImages()
	{
		using ull = unsigned long long;
		const ps2n::ee::Stats& stats = ps2n::ee::GetStats();
		if (s_withheld[0] && stats.new_code != 0)
		{
			const u32 functions = ps2n::ee::AddImages(s_withheld_ee.data(), s_withheld_ee.size());
			s_withheld[0] = false;
			std::fprintf(stderr,
				"ps2n-host: event test %llu: the images withheld of the code run outside the executable put in use beside the others: %zu, "
				"%u functions in use at once, after %llu pieces of it were met interpreted\n",
				static_cast<ull>(stats.event_tests), s_withheld_ee.size(), functions, static_cast<ull>(stats.new_code));
		}
		if (s_withheld[1])
		{
			// (The vector units' provider's record is the CPU thread's to read and
			// to change then.)
			if (THREAD_VU1)
				vu1Thread.WaitVU();
			const u64 runs = ps2n::vu::Plans(0).interpretedRuns + ps2n::vu::Plans(1).interpretedRuns;
			if (runs != 0)
			{
				ps2n::vu::AddImages(ps2n_vu_images, ps2n_vu_image_count);
				s_withheld[1] = false;
				std::fprintf(stderr,
					"ps2n-host: event test %llu: the images withheld of micro code put in use beside the others, after %llu runs of its "
					"blocks interpreted\n",
					static_cast<ull>(stats.event_tests), static_cast<ull>(runs));
			}
		}
		if (s_withheld[2] && stats.event_tests >= s_options.add_event)
		{
			ps2n::iop::AddImages(ps2n_iop_images, ps2n_iop_image_count);
			s_withheld[2] = false;
			std::fprintf(stderr, "ps2n-host: event test %llu: the images withheld of the IOP's code put in use beside the others\n",
				static_cast<ull>(stats.event_tests));
		}
		if (s_withheld[0] || s_withheld[1] || s_withheld[2])
			ps2n::ee::SetEventTestHook(stats.event_tests + 1, AddWithheldImages);
	}

	// The addresses in the BIOS at which PS2Native's interpreter formed a
	// block, for the recompiler, written to `path`; as WriteEeCapture().
	bool WriteBiosCapture(const char* path)
	{
		std::FILE* fp = FileSystem::OpenCFile(path, "wb");
		if (!fp)
			return false;
		std::fputs("# The addresses in the BIOS at which PS2Native's interpreter formed a block.\n"
				   "entries = [\n",
			fp);
		for (const uint32_t pc : ps2n::ee::GetBiosBlockStarts())
			std::fprintf(fp, "  0x%08x,\n", pc);
		std::fputs("]\n", fp);

		// The words of the BIOS's files that memory held otherwise, for whoever
		// reads this file; the recompiler takes them for comments.
		const auto words = [fp](const char* when, const std::vector<ps2n::ee::BiosFileCheck>& checks) {
			for (const ps2n::ee::BiosFileCheck& c : checks)
			{
				if (!c.differing)
					continue;
				std::fprintf(fp, "\n# %s, %u words of %s (at %08X) differed from the ROM's file; the first %zu:\n", when, c.differing,
					c.file, c.address, c.sample.size());
				for (const ps2n::ee::BiosFileCheck::Word& w : c.sample)
					std::fprintf(fp, "#   %08X  ROM %08X  memory %08X\n", w.address, w.rom, w.memory);
			}
		};
		words("When the executable reached its entry point", ps2n::ee::GetBiosFilesAtEntry());
		words("At the end", ps2n::ee::CompareBiosFiles());
		const bool written = std::ferror(fp) == 0;
		return std::fclose(fp) == 0 && written;
	}

	// The compiled functions whose code ran, in the order they first did, by
	// the names the linker knows them by: what a module's functions can be
	// placed by (lld-link /order, ld.lld --symbol-ordering-file). Written to
	// `path`; how many in *count. As WriteEeCapture().
	bool WriteFunctionsRan(const char* path, size_t* count)
	{
		std::FILE* fp = FileSystem::OpenCFile(path, "wb");
		if (!fp)
			return false;
		const std::vector<ps2n::ee::FunctionRan> ran = ps2n::ee::GetFunctionsRan();
		for (const ps2n::ee::FunctionRan& f : ran)
		{
#if defined(_WIN32)
			std::fprintf(fp, "?fn_%08X@ps2n_image_%s@@YVII@Z\n", f.start, f.image);
#else
			const std::string space = std::string("ps2n_image_") + f.image;
			std::fprintf(fp, "_ZN%zu%s11fn_%08XEj\n", space.size(), space.c_str(), f.start);
#endif
		}
		*count = ran.size();
		const bool written = std::ferror(fp) == 0;
		return std::fclose(fp) == 0 && written;
	}

	// The compiled blocks of IOP code that ran, those that ran most first, by
	// the names the linker knows their functions by (ps2n-recomp iop: iopb_ and
	// the key's two halves, in ps2n_iop_image_<id>): what the IOP module's
	// functions are placed by (ADR 0097). As WriteFunctionsRan().
	bool WriteIopFunctionsRan(const char* path, size_t* count)
	{
		using ull = unsigned long long;
		std::FILE* fp = FileSystem::OpenCFile(path, "wb");
		if (!fp)
			return false;
		const std::vector<ps2n::iop::FunctionRan> ran = ps2n::iop::GetFunctionsRan();
		for (const ps2n::iop::FunctionRan& f : ran)
		{
#if defined(_WIN32)
			std::fprintf(fp, "?iopb_%016llX%016llX@ps2n_iop_image_%s@@YV_NPEAUBlock@iop@ps2n@@@Z\n", ull(f.key_a), ull(f.key_b), f.image);
#else
			const std::string space = std::string("ps2n_iop_image_") + f.image;
			std::fprintf(fp, "_ZN%zu%s37iopb_%016llX%016llXEPN4ps2n3iop5BlockE\n", space.size(), space.c_str(), ull(f.key_a), ull(f.key_b));
#endif
		}
		*count = ran.size();
		const bool written = std::ferror(fp) == 0;
		return std::fclose(fp) == 0 && written;
	}

#if defined(PS2N_GAME_MODULE)
	// How much of what the session met runs interpreted, compiled by no module
	// in use (compile_at_menu::Met). CPU thread, the machine held: VU1's thread
	// done with what it was given first, its plans being read.
	ps2n::host::compile_at_menu::Met MetNotCompiled()
	{
		ps2n::host::compile_at_menu::Met met;
		if (THREAD_VU1)
			vu1Thread.WaitVU();
		if (s_options.ee == EEProvider::Ps2n)
		{
			met.ee = ps2n::ee::GetStats().new_code;
			met.ee_left = ps2n::ee::GetStats().new_code_left;
		}
		for (int vu = 0; vu < 2; vu++)
		{
			if (s_options.vu_ps2n & (1u << vu))
				met.vu += ps2n::vu::Plans(vu).interpreted;
		}
		if (s_options.iop_ps2n)
			met.iop = ps2n::iop::GetStats().shapesInterpreted;
		return met;
	}

	// What the session has met so far, written down into `folder` as a session
	// writes it when it ends (MakeSessionFolder's files): a record a game's
	// folder compiles at the menu (docs/adr/0082). CPU thread, the machine held.
	bool WritePausedRecord(const std::string& folder)
	{
		// (It holds all the session met: what was being compiled beside the game too.)
		ps2n::host::compile_beside::Stop();
		if (THREAD_VU1)
			vu1Thread.WaitVU();
		bool written = true;
		if (s_options.ee == EEProvider::Ps2n)
		{
			size_t ran = 0;
			written = WriteEeCapture(Path::Combine(folder, "capture.toml").c_str(), true) && written;
			written = WriteBiosCapture(Path::Combine(folder, "bios-capture.toml").c_str()) && written;
			written = WriteFunctionsRan(Path::Combine(folder, "functions-ran.txt").c_str(), &ran) && written;
		}
		if (s_options.vu_ps2n)
			written = ps2n::vu::WriteCapture(Path::Combine(folder, "vu-capture.toml").c_str()) && written;
		if (s_options.iop_ps2n)
		{
			size_t ran = 0;
			written = ps2n::iop::WriteCapture(Path::Combine(folder, "iop-capture.toml").c_str()) && written;
			written = WriteIopFunctionsRan(Path::Combine(folder, "iop-functions-ran.txt").c_str(), &ran) && written;
		}
		return written;
	}

	// Compiling at the menu (compile_at_menu.h): in a window, and for checks
	// (-compile-at), where the runtime is in a game's folder that can compile
	// (compile_at_menu::Available: its ps2n-remake and make.txt beside it).
	void SetUpCompileAtMenu()
	{
		if (!s_options.window && s_options.compile_frames.empty())
			return;
		ps2n::host::compile_at_menu::Runner runner;
		runner.folder = std::string(Path::GetDirectory(FileSystem::GetProgramPath()));
		runner.met = MetNotCompiled;
		runner.write_record = WritePausedRecord;
		runner.put_in_place = [](const std::string& modules) {
			if (!SwapGameModules(modules))
				return false;
			// (They hold all the session met: nothing that was being compiled
			// beside the game when this compile stopped it is owed any more.)
			ps2n::host::compile_beside::Replaced();
			return true;
		};
		ps2n::host::compile_at_menu::Set(std::move(runner));
	}

	// Compiling beside the game (compile_beside.h): in a window, and where it is
	// asked for (-compile-beside), where the runtime is in a game's folder that
	// can compile.
	void SetUpCompileBeside()
	{
		if (!s_options.compile_beside.value_or(s_options.window) || !s_options.static_code)
			return;
		ps2n::host::compile_beside::Runner runner;
		runner.folder = std::string(Path::GetDirectory(FileSystem::GetProgramPath()));
		runner.take = TakeNewCode;
		runner.take_whole = TakeWholeNewCode;
		runner.mark = [] {
			if (s_options.ee == EEProvider::Ps2n)
				ps2n::ee::MarkHot();
		};
		runner.load = [](const std::string& module, bool whole, std::string* why) { return LoadMoreModule(module, whole, why); };
		ps2n::host::compile_beside::Set(std::move(runner));
	}
#endif

	// What event tests found looking ahead for a loop the program only waits in
	// (docs/adr/0106): the time that passed at once, what the looks that found
	// none ended by, and with -look-ahead places where all that was.
	void ReportLookAhead(const ps2n::ee::Stats& stats)
	{
		using namespace ps2n::ee;
		using ull = unsigned long long;
		static constexpr const char* kEnds[] = {"a wait", "other registers", "a store", "memory that is not plain", "an instruction",
			"a block", "an idle loop", "a long way round", "an event due"};
		static_assert(std::size(kEnds) == kAheadEnds);

		if (stats.ahead_rounds)
		{
			std::fprintf(stderr,
				"ps2n-host: loops the program only waited in, found by looking ahead at an event test: %llu times round not run, %llu EE"
				" cycles, let pass %llu times, %llu of them known again without a look\n",
				static_cast<ull>(stats.ahead_rounds), static_cast<ull>(stats.ahead_cycles), static_cast<ull>(stats.ahead_ends[kAheadWait]),
				static_cast<ull>(stats.ahead_known));
		}
		std::string line;
		uint64_t vain = 0;
		for (size_t k = kAheadChanged; k < kAheadEnds; k++)
		{
			if (stats.ahead_ends[k])
				line += fmt::format("{}{} {}", line.empty() ? "" : ", ", kEnds[k], stats.ahead_ends[k]);
			vain += stats.ahead_ends[k];
		}
		if (vain)
		{
			std::fprintf(stderr, "ps2n-host: looked ahead for such a loop in vain %llu times, ended by %s; %llu instructions looked at in all\n",
				static_cast<ull>(vain), line.c_str(), static_cast<ull>(stats.ahead_steps));
		}

		if (stats.vu1_told)
		{
			std::fprintf(stderr,
				"ps2n-host: PCSX2's VU thread told the program something (a SIGNAL, FINISH or LABEL in a packet, a T bit) before %llu event"
				" tests\n",
				static_cast<ull>(stats.vu1_told));
		}
		const auto left_alone = [](const char* why, const uint64_t (&times)[kWaitKinds]) {
			if (times[kWaitAhead] + times[kWaitFixed] + times[kWaitCounted] == 0)
				return;
			std::fprintf(stderr,
				"ps2n-host: a loop left alone %s: %llu times looking ahead, %llu at the end of a compiled loop of one block, %llu of"
				" another compiled loop\n",
				why, static_cast<ull>(times[kWaitAhead]), static_cast<ull>(times[kWaitFixed]), static_cast<ull>(times[kWaitCounted]));
		};
		left_alone("while PCSX2's VU thread, which had told the program of its packets, was at work", stats.waits_left_vu1);
		left_alone("because a network adapter or a hard disk is switched on", stats.waits_left_devices);

		std::vector<AheadPlaceReport> places = AheadPlaces();
		if (places.empty())
			return;
		line.clear();
		for (const AheadPlaceReport& r : places)
		{
			if (r.cycles)
				line += fmt::format("{}{:08X}", line.empty() ? "" : ", ", r.pc);
		}
		std::fprintf(stderr, "ps2n-host: waits let pass at: %s.\n", line.c_str());
		std::stable_sort(places.begin(), places.end(), [](const AheadPlaceReport& a, const AheadPlaceReport& b) {
			return a.cycles != b.cycles ? a.cycles > b.cycles : a.looks > b.looks;
		});
		size_t waits = 0, others = 0;
		for (const AheadPlaceReport& r : places)
		{
			if (r.cycles ? waits++ >= 40 : others++ >= 40)
				continue;
			std::fprintf(stderr, "ps2n-host:   ahead %08X: %llu cycles, %llu looks, %llu of them waits", r.pc, static_cast<ull>(r.cycles),
				static_cast<ull>(r.looks), static_cast<ull>(r.waits));
			if (r.ended)
			{
				const std::string what = r.end == kAheadOther ? ps2n::r5900::disassemble(r.what, 0) : fmt::format("{:08X}", r.what);
				std::fprintf(stderr, "; %llu ended by %s (%s)", static_cast<ull>(r.ended), kEnds[r.end], what.c_str());
			}
			std::fputs("\n", stderr);
		}
	}

	// What PS2Native's EE provider did, so that nothing is interpreted or
	// delegated without it showing.
	void ReportProvider()
	{
		using ull = unsigned long long;
		const ps2n::ee::Stats& stats = ps2n::ee::GetStats();
		const auto percent = [](u64 part, u64 whole) { return whole ? 100.0 * static_cast<double>(part) / static_cast<double>(whole) : 0.0; };

		const u64 total_cycles = cpuRegs.cycle;
		const u64 other_cycles = total_cycles > stats.interpreted_cycles ? total_cycles - stats.interpreted_cycles : 0;

		if (stats.image)
		{
			std::fprintf(stderr,
				"ps2n-host: compiled code of %s: %s; %llu dispatcher entries; blocks compared with what was compiled %llu, found to be"
				" code nothing was compiled from %llu; times compiled code was told to run a block %llu (%llu of them with an answer"
				" kept from the time before; asked by the record of a block of a page that is not write-protected %llu, by a"
				" variant's label %llu), times the interpreter carried one out at a label instead %llu, times it was a timeout"
				" loop's turn %llu; calls passed on to a variant %llu, to another version of code run outside the executable %llu"
				" (blocks found in one %llu); frames abandoned: %llu for another executable, %llu for stack depth; blocks finished by"
				" the interpreter %llu\n",
				stats.image->name, s_options.static_code ? "in use" : "switched off", static_cast<ull>(stats.static_entries),
				static_cast<ull>(stats.blocks_checked), static_cast<ull>(stats.blocks_unknown), static_cast<ull>(stats.blocks_compiled),
				static_cast<ull>(stats.blocks_compiled_known), static_cast<ull>(stats.checked_runs), static_cast<ull>(stats.variant_asks),
				static_cast<ull>(stats.blocks_interpreted_at_labels), static_cast<ull>(stats.timeout_loop_entries),
				static_cast<ull>(stats.redirected), static_cast<ull>(stats.redirected_versions), static_cast<ull>(stats.blocks_other_versions),
				static_cast<ull>(stats.forced_unwinds), static_cast<ull>(stats.stack_unwinds), static_cast<ull>(stats.left));
			if (stats.cop2_differs)
			{
				std::fprintf(stderr,
					"ps2n-host: blocks compiled code could not run because what the recompiler decided of a COP2 instruction in them is not"
					" what the runtime's record says (they were interpreted): %llu times\n",
					static_cast<ull>(stats.cop2_differs));
			}
			for (const int full : {0, 1})
			{
				if (!stats.fpu_mode_differs[full])
					continue;
				std::fprintf(stderr,
					"ps2n-host: blocks compiled code could not run because their FPU instructions were compiled for %s, which the machine was"
					" not in (they were interpreted): %llu times\n",
					full ? "the EE FPU's clamping mode Full" : "the EE FPU's clamping modes but Full",
					static_cast<ull>(stats.fpu_mode_differs[full]));
			}
			if (stats.vu0_mode_differs)
			{
				std::fprintf(stderr,
					"ps2n-host: blocks compiled code could not run because their VU0 instructions were compiled for another clamp mode"
					" than the machine was in (they were interpreted): %llu times\n",
					static_cast<ull>(stats.vu0_mode_differs));
			}

			// Where compiled code handed over to the interpreter most often.
			const std::vector<ps2n::ee::Handover> handovers = ps2n::ee::GetHandovers();
			if (!handovers.empty())
			{
				std::string places;
				for (size_t i = 0; i < handovers.size() && i < 8; i++)
				{
					places += fmt::format("{}{:08X} {} times{}", i ? ", " : "", handovers[i].pc, handovers[i].count,
						handovers[i].whole_block ? " (the block at this label)" : " (the rest of a block from here)");
				}
				std::fprintf(stderr, "ps2n-host: compiled code handed over to the interpreter in %zu places, most often: %s\n",
					handovers.size(), places.c_str());
			}
		}
		else
		{
			std::fputs("ps2n-host: no compiled code for this executable: everything was interpreted\n", stderr);
		}

		// What the interpreter did not count is compiled code, plus the idle time
		// the core itself skips: a read of INTC_STAT in a waiting loop moves the
		// cycle count to the next event (IntCHackCheck, pcsx2/HwRead.cpp).
		std::fprintf(stderr,
			"ps2n-host: EE cycles %llu: interpreter %llu (%.2f%%), of which inside the executable's code %llu (%.2f%% of all);"
			" compiled code and idle time the core skips %llu (%.2f%%)\n",
			static_cast<ull>(total_cycles), static_cast<ull>(stats.interpreted_cycles), percent(stats.interpreted_cycles, total_cycles),
			static_cast<ull>(stats.interpreted_cycles_in_image), percent(stats.interpreted_cycles_in_image, total_cycles),
			static_cast<ull>(other_cycles), percent(other_cycles, total_cycles));
		std::fprintf(stderr,
			"ps2n-host: interpreter: %llu instructions (%llu inside the executable's code); carried out by PCSX2's interpreter"
			" functions, for the interpreter or for compiled code (VCALLMS, VCALLMSR), %llu\n",
			static_cast<ull>(stats.interpreted), static_cast<ull>(stats.interpreted_in_image), static_cast<ull>(stats.delegated));
		std::fprintf(stderr,
			"ps2n-host: interpreted outside the executable's code: %llu instructions in the kernel's segments (the BIOS), %llu below"
			" 00100000 (the BIOS's program loader), %llu elsewhere in user memory (code the executable does not hold)\n",
			static_cast<ull>(stats.interpreted_kernel), static_cast<ull>(stats.interpreted_loader),
			static_cast<ull>(stats.interpreted_elsewhere));
		{
			// The BIOS's code, piece by piece (ps2n/romdir.h; docs/game-log.md, "G8").
			static constexpr const char* kPlaces[ps2n::ee::kBiosPlaces] = {"the ROM", "the kernel's file", "the rest of kernel memory",
				"RAM through its uncached mirror", "the idle thread's file", "the program loader's file", "the rest below 00100000"};
			std::string places;
			for (size_t p = 0; p < ps2n::ee::kBiosPlaces; p++)
			{
				const u64 boot = stats.bios_interpreted[0][p];
				const u64 after = stats.bios_interpreted[1][p];
				if (!boot && !after && !stats.bios_block_starts[p])
					continue;
				places += fmt::format("{}{} {} at boot and {} after ({} block starts)", places.empty() ? "" : "; ", kPlaces[p], boot,
					after, stats.bios_block_starts[p]);
			}
			std::fprintf(stderr, "ps2n-host: the BIOS's compiled code: %s\n",
				!stats.bios_images ? "none (none for this ROM in the host, or -bios-static off)" :
				s_options.static_code ?
									 fmt::format("{} images in use, {} functions", stats.bios_images, stats.bios_functions).c_str() :
									 fmt::format("{} images, switched off (-static off)", stats.bios_images).c_str());
			std::fprintf(stderr,
				"ps2n-host: the BIOS interpreted, by where its blocks begin, at boot (until the executable's entry point) and after:"
				" %s; instructions in blocks counted double %llu; runs of the program loader's hooked blocks %llu\n",
				places.empty() ? "nothing" : places.c_str(), static_cast<ull>(stats.interpreted_doubled),
				static_cast<ull>(stats.hooked_block_runs));

			const auto files = [](const std::vector<ps2n::ee::BiosFileCheck>& checks) {
				std::string text;
				for (const ps2n::ee::BiosFileCheck& c : checks)
				{
					text += fmt::format("{}{} at {:08X}, ", text.empty() ? "" : "; ", c.file, c.address);
					if (!c.words)
						text += "not in the ROM's directory";
					else if (!c.differing)
						text += fmt::format("{} words, all the same", c.words);
					else
						text += fmt::format("{} words, {} differ, from {:08X} to {:08X}", c.words, c.differing, c.first, c.last);
				}
				return text.empty() ? std::string("not compared") : text;
			};
			std::fprintf(stderr,
				"ps2n-host: the BIOS's files against memory: when the executable reached its entry point, %s; at the end, %s\n",
				files(ps2n::ee::GetBiosFilesAtEntry()).c_str(), files(ps2n::ee::CompareBiosFiles()).c_str());
		}
		{
			const ps2n::ee::blocks::Stats& blocks = ps2n::ee::blocks::GetStats();
			std::fprintf(stderr,
				"ps2n-host: time counted as PCSX2's recompiler counts it: %llu blocks formed (%llu in pages that are not"
				" write-protected); every block thrown away %llu times; %llu requests to clear a range threw away %llu blocks;"
				" blocks found changed at execution %llu, pages put back under write protection %llu, older blocks found"
				" changed when a new one was formed %llu\n",
				static_cast<ull>(blocks.formed), static_cast<ull>(blocks.manual), static_cast<ull>(blocks.resets),
				static_cast<ull>(blocks.clears), static_cast<ull>(blocks.cleared), static_cast<ull>(blocks.discarded),
				static_cast<ull>(blocks.page_resets), static_cast<ull>(blocks.stale));
			std::fprintf(stderr,
				"ps2n-host: FlushCache calls not made %llu; loads and stores that hit memory that is not plain, each once, %llu;"
				" blocks carried out at another address than they were formed at %llu; branches dropped from delay slots %llu;"
				" other things in delay slots that are not reproduced %llu\n",
				static_cast<ull>(stats.syscalls_skipped), static_cast<ull>(blocks.fastmem_faults), static_cast<ull>(stats.other_mirror),
				static_cast<ull>(blocks.delay_slot_branches), static_cast<ull>(blocks.delay_slot_oddities));
		}
		if (stats.timeout_loop_cycles)
		{
			std::fprintf(stderr, "ps2n-host: %llu EE cycles passed in timeout loops that were not run\n",
				static_cast<ull>(stats.timeout_loop_cycles));
		}
		if (stats.mpeg_skips)
		{
			std::fprintf(stderr, "ps2n-host: sceMpegIsEnd answered that the film has ended %llu times, not run (PCSX2's MPEG skip game fix)\n",
				static_cast<ull>(stats.mpeg_skips));
		}
		if (stats.fixed_loop_skips)
		{
			std::fprintf(stderr,
				"ps2n-host: loops that had reached a fixed point: %llu times round not run, %llu EE cycles, at %llu event tests\n",
				static_cast<ull>(stats.fixed_loop_rounds), static_cast<ull>(stats.fixed_loop_cycles),
				static_cast<ull>(stats.fixed_loop_skips));
		}
		if (stats.wait_loop_skips)
		{
			std::fprintf(stderr,
				"ps2n-host: loops the program only waited in, of several blocks or with a count: %llu times round not run, %llu EE"
				" cycles, let pass %llu times\n",
				static_cast<ull>(stats.wait_loop_rounds), static_cast<ull>(stats.wait_loop_cycles),
				static_cast<ull>(stats.wait_loop_skips));
		}
		ReportLookAhead(stats);
		{
			// What compiled code still hands to the runtime of COP2: PS2N_COP2,
			// PS2N_VCALLMS, and PS2N_VU0 and PS2N_COP2_MOVE where the runtime has
			// something to do about VU0 first (PS2N_COP2_ASKS).
			std::string line;
			uint64_t total = 0;
			for (size_t k = 0; k < ps2n::ee::kCop2Kinds; k++)
			{
				if (!stats.cop2_runtime[k])
					continue;
				total += stats.cop2_runtime[k];
				line += fmt::format("{}{} {} ({} with VU0 running)", line.empty() ? "" : ", ", ps2n::ee::kCop2KindNames[k],
					stats.cop2_runtime[k], stats.cop2_runtime_vu0_running[k]);
			}
			if (total)
				std::fprintf(stderr, "ps2n-host: COP2 instructions compiled code handed to the runtime: %llu: %s\n",
					static_cast<ull>(total), line.c_str());
		}
		if (stats.console_followed_abs_neg || stats.console_followed_max_min)
		{
			// Where a register may differ from a stock run's on purpose (ADR 0005).
			std::fprintf(stderr,
				"ps2n-host: the console was followed where stock PCSX2 may leave something else in an FPU register: max.s and"
				" min.s of +0 and -0 or of bits PCSX2 clamps %llu times, abs.s and neg.s of such bits %llu times\n",
				static_cast<ull>(stats.console_followed_max_min), static_cast<ull>(stats.console_followed_abs_neg));
		}

		// The system calls made most often, by number.
		{
			std::vector<std::pair<u64, size_t>> calls;
			u64 total = 0;
			for (size_t i = 0; i < std::size(stats.syscalls); i++)
			{
				total += stats.syscalls[i];
				if (stats.syscalls[i])
					calls.emplace_back(stats.syscalls[i], i);
			}
			std::sort(calls.rbegin(), calls.rend());
			std::string line;
			for (size_t i = 0; i < calls.size() && i < 10; i++)
				line += fmt::format("{}number {} {} times", i ? ", " : "", calls[i].second, calls[i].first);
			if (total)
				std::fprintf(stderr, "ps2n-host: %llu system calls: %s\n", static_cast<ull>(total), line.c_str());
			if (stats.syscalls_in_place)
			{
				std::fprintf(stderr,
					"ps2n-host: system calls of compiled code whose handler was run where the call was made: %llu, after %llu of"
					" them compiled code went on in place\n",
					static_cast<ull>(stats.syscalls_in_place), static_cast<ull>(stats.syscalls_in_place_back));
			}
		}
		if (!s_options.trace_path.empty() || !s_options.trace_against_path.empty())
		{
			std::fprintf(stderr, "ps2n-host: %llu event tests, fingerprint of the run %016llX\n", static_cast<ull>(stats.event_tests),
				static_cast<ull>(stats.trace_hash));
		}
		else
		{
			std::fprintf(stderr, "ps2n-host: %llu event tests\n", static_cast<ull>(stats.event_tests));
		}

		// The instructions most often left to PCSX2's functions.
		std::vector<std::pair<u64, size_t>> delegated;
		for (size_t i = 0; i < std::size(stats.delegated_by_op); i++)
		{
			if (stats.delegated_by_op[i])
				delegated.emplace_back(stats.delegated_by_op[i], i);
		}
		std::sort(delegated.rbegin(), delegated.rend());
		std::string line;
		for (size_t i = 0; i < delegated.size() && i < 12; i++)
		{
			const auto op = static_cast<ps2n::r5900::Op>(delegated[i].second);
			line += fmt::format("{}{} {}", i ? ", " : "", op == ps2n::r5900::Op::Invalid ? "(unknown)" : ps2n::r5900::mnemonic(op),
				delegated[i].first);
		}
		if (!line.empty())
			std::fprintf(stderr, "ps2n-host: most delegated: %s\n", line.c_str());

		const std::vector<uint32_t> missing = ps2n::ee::GetMissingEntries();
		const std::vector<ps2n::ee::CapturedCode>& captured = ps2n::ee::GetCapturedCode();
		if (stats.image && s_options.static_code)
		{
			size_t overlays = 0, overlay_entries = 0, overlay_words = 0;
			for (const ps2n::ee::overlays::Overlay& overlay : ps2n::ee::overlays::Get())
			{
				overlays++;
				overlay_entries += overlay.entries.size();
				for (const ps2n::ee::overlays::Run& run : overlay.runs)
					overlay_words += run.words.size();
			}
			const bool anything = !missing.empty() || !captured.empty() || overlays;
			std::fprintf(stderr,
				"ps2n-host: %zu block starts inside the executable's code had to be interpreted; in the place of %zu functions memory"
				" held code that nothing was compiled from; of code the program loaded that nothing was compiled from, or only as versions"
				" of the executable's functions or as single blocks, %zu blocks ran: %zu overlays, %zu instructions%s\n",
				missing.size(), captured.size(), overlay_entries, overlays, overlay_words,
				(anything && s_options.capture_path.empty()) ? " (pass -capture <file> to record them for the recompiler)" : "");
		}
		const std::vector<ps2n::ee::LoadedProgram> loaded = ps2n::ee::GetLoadedPrograms();
		if (!loaded.empty() && s_options.static_code)
		{
			std::string line;
			for (const ps2n::ee::LoadedProgram& p : loaded)
			{
				line += fmt::format("{}{} (CRC {:08X}) put in use {} times, {} block starts in its code interpreted", line.empty() ? "" : "; ",
					p.image->name, p.image->program_crc, p.uses, p.missing.size());
			}
			std::fprintf(stderr, "ps2n-host: the executables it loads itself: %s\n", line.c_str());
		}
		if (!s_options.capture_path.empty() && stats.image && !WriteEeCapture(s_options.capture_path.c_str()))
			std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.capture_path.c_str());
		if (!s_options.bios_capture_path.empty() && !WriteBiosCapture(s_options.bios_capture_path.c_str()))
			std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.bios_capture_path.c_str());
		if (!s_options.functions_ran_path.empty())
		{
			size_t ran = 0;
			if (WriteFunctionsRan(s_options.functions_ran_path.c_str(), &ran))
				std::fprintf(stderr, "ps2n-host: the %zu compiled functions whose code ran: %s\n", ran, s_options.functions_ran_path.c_str());
			else
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.functions_ran_path.c_str());
		}
	}

#ifndef _WIN32
	bool UsesOpenGL(GSRendererType renderer);
	void PinLoadedLibraries();
#endif

	void CPUThreadMain()
	{
		s_cpu_thread_id = std::this_thread::get_id();
		s_cpu_thread_handle = Threading::ThreadHandle::GetForCallingThread();

		if (VMManager::Internal::CPUThreadInitialize())
		{
			VMManager::ApplySettings();

			// The core lets the BIOS loader open the boot ELF only when the path it
			// asks for equals this one exactly, and it asks with an absolute path
			// (host_path() in pcsx2/IopBios.cpp).
			VMBootParameters params;
			if (!s_options.selftest)
				params.filename = Path::RealPath(s_options.boot_path);

			const bool booted = VMManager::Initialize(params) == VMBootResult::StartupSuccess;
#ifndef _WIN32
			// What the renderer has loaded stays loaded (PinLoadedLibraries).
			if (booted)
				PinLoadedLibraries();
#endif
			if (booted && s_options.selftest)
			{
				// The machine is whole but has executed nothing: the state the
				// self-test needs.
				VMManager::SetState(VMState::Running);
				ps2n::vu::SetCompiledBlocksEnabled(s_options.vu_static);
				ps2n::vu::SetInterpreterWays(!s_options.vu_interpreter_reference, !s_options.vu_interpreter_generic,
					!s_options.vu_interpreter_generic && !s_options.vu_interpreter_unpaired);
				ps2n::vu::SetImages(ps2n_vu_images, ps2n_vu_image_count);
				ps2n::iop::SetCompiledBlocksEnabled(s_options.iop_static);
				ps2n::iop::SetImages(ps2n_iop_images, ps2n_iop_image_count);
				// The self-test's own micro programs compiled, as a build with their
				// capture has them (the image "selftest"); and its IOP programs'
				// blocks, likewise.
				bool compiled_selftest = false;
				for (size_t i = 0; i < ps2n_vu_image_count; i++)
					compiled_selftest = compiled_selftest || !std::strcmp(ps2n_vu_images[i]->id, "selftest");
				bool compiled_iop_selftest = false;
				for (size_t i = 0; i < ps2n_iop_image_count; i++)
					compiled_iop_selftest = compiled_iop_selftest || !std::strcmp(ps2n_iop_images[i]->id, "selftest");
				int failures = 0;
				if (s_options.vu_require_compiled && !compiled_selftest)
				{
					std::fputs("PS2N_SKIP: this host was not built with the self-test's micro programs compiled "
							   "(scripts/windows/vu-selftest.ps1 builds them in, scripts/linux/vu-selftest.sh on Linux)\n",
						stderr);
				}
				else if (s_options.iop_require_compiled && !compiled_iop_selftest)
				{
					std::fputs("PS2N_SKIP: this host was not built with the blocks of the self-test's IOP programs compiled "
							   "(scripts/windows/iop-selftest.ps1 builds them in, scripts/linux/iop-selftest.sh on Linux)\n",
						stderr);
				}
				else
				{
					failures = ps2n::selftest::Run(s_options.selftest_options);
					if (!s_options.selftest_options.vu_only)
					{
						const ps2n::iop::Stats st = ps2n::iop::GetStats();
						std::fprintf(stderr,
							"ps2n-host: the IOP's blocks: %llu different ones by their instructions (%llu instructions); %llu of them "
							"compiled ahead of time (this host has %zu), which ran %llu times; %llu interpreted, which ran %llu times\n",
							static_cast<unsigned long long>(st.shapes), static_cast<unsigned long long>(st.shapeWords),
							static_cast<unsigned long long>(st.shapesCompiled), ps2n::iop::CompiledBlockCount(),
							static_cast<unsigned long long>(st.runs - st.runsInterpreted),
							static_cast<unsigned long long>(st.shapesInterpreted), static_cast<unsigned long long>(st.runsInterpreted));
						if (s_options.iop_require_compiled && st.shapesInterpreted)
						{
							std::fprintf(stderr,
								"ps2n-host: %llu blocks of the self-test's IOP programs had to be interpreted: the compiled ones this host "
								"has are of other programs. Make them again (scripts/windows/iop-selftest.ps1, "
								"scripts/linux/iop-selftest.sh).\n",
								static_cast<unsigned long long>(st.shapesInterpreted));
							failures++;
						}
						if (!s_options.iop_capture_path.empty() && !ps2n::iop::WriteCapture(s_options.iop_capture_path.c_str()))
						{
							std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.iop_capture_path.c_str());
							failures++;
						}
					}
					ReportVuPlans(3);
					const u64 interpreted = ps2n::vu::Plans(0).interpreted + ps2n::vu::Plans(1).interpreted;
					if (s_options.vu_require_compiled && interpreted)
					{
						std::fprintf(stderr,
							"ps2n-host: %llu blocks of the self-test's micro programs had to be interpreted: the compiled ones this host has "
							"are of other plans. Make them again (scripts/windows/vu-selftest.ps1, "
							"scripts/linux/vu-selftest.sh).\n",
							static_cast<unsigned long long>(interpreted));
						failures++;
					}
				}
				if (!s_options.vu_capture_path.empty() && !ps2n::vu::WriteCapture(s_options.vu_capture_path.c_str()))
				{
					std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.vu_capture_path.c_str());
					failures++;
				}
				VMManager::Shutdown(false);
				s_exit_code.store(failures ? EXIT_ERROR : EXIT_MARKER);
			}
			else if (VMManager::HasValidVM())
			{
				// The core has just chosen its own EE provider. Replace it. It
				// only chooses again when a recompiler is switched on or off
				// (VMManager::CheckForCPUConfigChanges), which a fixed
				// configuration never does; OnGuestFrame() checks that it did not.
				bool trace_ok = true;
				if (s_options.ee == EEProvider::Ps2n)
				{
					static std::vector<const ps2n::ee::ImageInfo*> chosen;
					bool found = false;
					chosen = ChooseEeImages(ps2n_images, ps2n_image_count, &found);
					if (!found)
					{
						std::fprintf(stderr, "ps2n-host: this host has no compiled image '%s'\n", s_options.image_id.c_str());
						trace_ok = false;
					}
					// -add-images-event: the code the program ran outside its executable
					// is given later, beside the rest (AddWithheldImages), the vector
					// units' and the IOP's with it.
					if (s_options.add_event != 0)
					{
						const auto outside = std::stable_partition(chosen.begin(), chosen.end(),
							[](const ps2n::ee::ImageInfo* image) { return image->kind != ps2n::ee::kImageOutside; });
						s_withheld_ee.assign(outside, chosen.end());
						chosen.erase(outside, chosen.end());
						s_withheld[0] = !s_withheld_ee.empty();
						s_withheld[1] = s_options.vu_ps2n != 0 && ps2n_vu_image_count != 0;
						s_withheld[2] = s_options.iop_ps2n && ps2n_iop_image_count != 0;
						ps2n::ee::SetEventTestHook(1, AddWithheldImages);
					}
					ps2n::ee::SetImages(chosen.data(), chosen.size());
					ps2n::ee::SetStaticCodeEnabled(s_options.static_code);
					ps2n::ee::SetCallSitesEnabled(s_options.call_sites);
					ps2n::ee::SetInterpreterReference(s_options.ee_interpreter_reference);
					ps2n::ee::SetHostStackBudget(
						s_options.stack_budget ? static_cast<size_t>(*s_options.stack_budget) : kCpuThreadStackSize - kCpuThreadStackReserve);
					if (!s_options.trace_path.empty() && !ps2n::ee::StartTrace(s_options.trace_path.c_str()))
					{
						std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.trace_path.c_str());
						trace_ok = false;
					}
					if (s_options.trace_detail_from)
						ps2n::ee::SetTraceDetailFrom(*s_options.trace_detail_from);
					if (!s_options.trace_against_path.empty() && !ps2n::ee::CompareTraceWith(s_options.trace_against_path.c_str()))
					{
						std::fprintf(stderr, "ps2n-host: cannot read %s\n", s_options.trace_against_path.c_str());
						trace_ok = false;
					}
					Cpu = ps2n::ee::Provider();
					Cpu->Reset();
				}

				// PS2Native's IOP provider in the place of the core's (-iop-ps2n).
				// Nothing of the IOP's has run yet.
				if (s_options.iop_ps2n)
				{
					ps2n::iop::SetCompiledBlocksEnabled(s_options.iop_static);
					ps2n::iop::SetImages(ps2n_iop_images, s_options.add_event != 0 ? 0 : ps2n_iop_image_count);
					psxCpu = ps2n::iop::Provider();
					psxCpu->Reset();
				}

				// What the IOP runs, in any configuration: its provider watched,
				// not changed (iop_report.h). Before the record of sync points,
				// which then stands in front of the watch.
				if (!s_options.iop_report_path.empty())
				{
					if (ps2n::host::iopreport::Start(s_options.iop_report_path.c_str()))
					{
						ps2n::host::iopreport::Install();
					}
					else
					{
						std::fprintf(stderr, "ps2n-host: cannot open the files of %s\n", s_options.iop_report_path.c_str());
						trace_ok = false;
					}
				}

				// The record of sync points, in any configuration.
				if (!s_options.sync_path.empty() || !s_options.sync_against_path.empty())
				{
					if (ps2n::host::StartSyncTrace(s_options.sync_path.empty() ? nullptr : s_options.sync_path.c_str(),
							s_options.sync_against_path.empty() ? nullptr : s_options.sync_against_path.c_str(),
							s_options.sync_detail_from.value_or(~0ull)))
					{
						ps2n::host::InstallSyncTrace();
					}
					else
					{
						std::fputs("ps2n-host: cannot open the files of the record of sync points\n", stderr);
						trace_ok = false;
					}
				}

				// PS2Native's VU interpreter in the place of the core's VU providers
				// (-vu-ps2n). The core chose its providers with the machine, and
				// chooses again only when a recompiler is switched on or off.
				ps2n::vu::SetCompiledBlocksEnabled(s_options.vu_static);
				ps2n::vu::SetInterpreterWays(!s_options.vu_interpreter_reference, !s_options.vu_interpreter_generic,
					!s_options.vu_interpreter_generic && !s_options.vu_interpreter_unpaired);
				ps2n::vu::SetImages(ps2n_vu_images, s_options.add_event != 0 ? 0 : ps2n_vu_image_count);
				for (int vu = 0; vu < 2; vu++)
				{
					if (!(s_options.vu_ps2n & (1u << vu)))
						continue;
					BaseVUmicroCPU* ours = ps2n::vu::Interpreter(vu);
					ours->Reset();
					(vu ? CpuVU1 : CpuVU0) = ours;
					if (!s_options.vu_programs_path.empty())
					{
						const std::string path = vu ? s_options.vu_programs_path + "1" : s_options.vu_programs_path + "0";
						if (!ps2n::vu::LogPrograms(vu, path.c_str()))
						{
							std::fprintf(stderr, "ps2n-host: cannot write %s\n", path.c_str());
							trace_ok = false;
						}
					}
				}

				// What the vector units run, in any configuration: their providers
				// watched, not changed (vu_report.h).
				if (!s_options.vu_report_path.empty())
				{
					if (ps2n::host::vureport::Start(s_options.vu_report_path.c_str()))
					{
						ps2n::host::vureport::Install();
					}
					else
					{
						std::fprintf(stderr, "ps2n-host: cannot open the files of %s\n", s_options.vu_report_path.c_str());
						trace_ok = false;
					}
				}

#if defined(PS2N_GAME_MODULE)
				SetUpCompileAtMenu();
				SetUpCompileBeside();
				// For checks: the modules in a folder put in place at an event test.
				if (s_options.swap_event != 0 && s_options.ee == EEProvider::Ps2n)
				{
					ps2n::ee::SetEventTestHook(s_options.swap_event, []() {
						InterruptFramePacing();
						if (SwapGameModules(s_options.swap_dir))
							std::fprintf(stderr, "ps2n-host: event test %llu: the modules of compiled code in %s put in the place of those in use\n",
								static_cast<unsigned long long>(s_options.swap_event), s_options.swap_dir.c_str());
						else
							std::fprintf(stderr, "ps2n-host: event test %llu: the modules of compiled code in %s could not be put in place\n",
								static_cast<unsigned long long>(s_options.swap_event), s_options.swap_dir.c_str());
					});
				}
#endif

				// As fast as the host goes: the core otherwise holds the machine to
				// the console's speed, however little work a frame is. With a
				// window someone is playing, and the console's speed is the point.
				VMManager::SetState(VMState::Running);
				VMManager::SetLimiterMode(s_options.window ? LimiterModeType::Nominal : LimiterModeType::Unlimited);
				for (;;)
				{
					const VMState state = VMManager::GetState();
					if (trace_ok && state == VMState::Running)
					{
						VMManager::Execute();
					}
					else if (trace_ok && state == VMState::Resetting)
					{
						// The game rebooted (the menu's Reboot, or a session's run
						// again, docs/adr/0060): PCSX2's reset, now that execution has
						// been left, as its own frontend does it; the machine then runs
						// on from the BIOS.
						InterruptFramePacing();
						VMManager::Reset();
						s_reboots++;
						std::fprintf(stderr, "ps2n-host: the game rebooted at frame %u\n", s_frames);
					}
					else
					{
						break;
					}
				}

				if (s_options.ee == EEProvider::Ps2n)
					ps2n::ee::StopTrace();
				ps2n::host::StopSyncTrace();
				if (!s_options.iop_report_path.empty())
				{
					if (ps2n::host::iopreport::Stop(s_frames))
						std::fprintf(stderr, "ps2n-host: what the IOP ran: %s\n", s_options.iop_report_path.c_str());
					else
						std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.iop_report_path.c_str());
				}
				if (!s_options.vu_report_path.empty())
				{
					if (ps2n::host::vureport::Stop(s_frames))
						std::fprintf(stderr, "ps2n-host: what the vector units ran: %s\n", s_options.vu_report_path.c_str());
					else
						std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.vu_report_path.c_str());
				}

				int code = EXIT_FRAME_LIMIT;
				const char* reason = "frame limit";
				if (!trace_ok)
				{
					code = EXIT_ERROR;
					reason = "an error: the run could not be set up as asked";
				}
				else if (s_provider_replaced)
				{
					code = EXIT_ERROR;
					reason = "an error: the core put a provider of its own back where the host had put one";
				}
				else if (s_iop_unsupported)
				{
					code = EXIT_ERROR;
					reason = "an error: PS2Native's IOP provider met what it does not carry out";
				}
				else if (s_vu_unsupported)
				{
					code = EXIT_ERROR;
					reason = "an error: PS2Native's VU interpreter met what it does not carry out yet";
				}
				else if (s_options.ee == EEProvider::Ps2n && ps2n::ee::GetTraceMismatch())
				{
					code = EXIT_ERROR;
					reason = "an error: the run differs from the one it was compared with";
					std::fprintf(stderr, "ps2n-host: %s\n", ps2n::ee::GetTraceMismatch());
				}
				else if (s_marker_seen.load())
				{
					code = EXIT_MARKER;
					reason = "marker";
				}
				else if (s_close_requested.load())
				{
					code = EXIT_MARKER;
					reason = "the closing of the window";
				}
				else if (s_time_limit_passed.load())
				{
					code = EXIT_TIME_LIMIT;
					reason = "time limit";
				}
				// PCSX2's VU thread, where it carried VU1 out, is let finish what
				// it was given before anything of the VUs is read.
				ps2n::vu::Finish();
#if defined(PS2N_GAME_MODULE)
				// What was being compiled beside the game goes with it: the compile
				// after the session has all of it (docs/adr/0102).
				ps2n::host::compile_beside::Stop();
#endif
				std::fprintf(stderr, "ps2n-host: stopped at %s after %u frames, EE cycle %llu, EE %s, IOP %s, VU %s%s\n", reason,
					s_frames, static_cast<unsigned long long>(cpuRegs.cycle), EEProviderName(s_options.ee),
					s_options.iop_ps2n ? "ps2n" : s_options.iop_jit ? "jit" : "interp",
					s_options.vu_ps2n == 3 ? "ps2n" :
					s_options.vu_ps2n == 1 ? "ps2n for VU0" :
					s_options.vu_ps2n == 2 ? "ps2n for VU1" :
					s_options.vu_jit ? "jit" :
										 "interp",
					THREAD_VU1 ? ", VU1 on PCSX2's VU thread" : "");
				std::fprintf(stderr, "ps2n-host: EE COP0 Config %08x (double issue %s), Status %08x, EE cycle rate setting %d\n",
					cpuRegs.CP0.n.Config, (cpuRegs.CP0.n.Config >> 18) & 1 ? "on" : "off", cpuRegs.CP0.n.Status.val,
					static_cast<int>(EmuConfig.Speedhacks.EECycleRate));
				for (int vu = 0; vu < 2; vu++)
				{
					if (!(s_options.vu_ps2n & (1u << vu)))
						continue;
					const ps2n::vu::InterpreterStats& st = ps2n::vu::Stats(vu);
					std::fprintf(stderr,
						"ps2n-host: PS2Native's VU%d provider: %llu runs, %llu blocks, %llu instruction pairs; %llu blocks analysed, "
						"%llu programs recorded, %llu indirect jumps, %llu runs stopped for their cycles (%llu of them in a loop the "
						"program only waited in, let pass at once); %llu times the program at a "
						"start or a jump had to be looked for, %llu recorded programs compared with micro memory for that, and %llu "
						"times it had not: nothing was written where the program found last was compiled from\n",
						vu, static_cast<unsigned long long>(st.runs), static_cast<unsigned long long>(st.blocks),
						static_cast<unsigned long long>(st.pairs), static_cast<unsigned long long>(st.compiles),
						static_cast<unsigned long long>(st.programs), static_cast<unsigned long long>(st.jumps),
						static_cast<unsigned long long>(st.pauses), static_cast<unsigned long long>(st.waits),
						static_cast<unsigned long long>(st.searches),
						static_cast<unsigned long long>(st.compares), static_cast<unsigned long long>(st.spared));
					if (st.threaded)
					{
						// (All of them or none, unless the setting changed while the game ran.)
						std::fprintf(stderr, "ps2n-host: PS2Native's VU%d provider: %llu of its %llu runs were on PCSX2's VU thread\n", vu,
							static_cast<unsigned long long>(st.threaded), static_cast<unsigned long long>(st.runs));
					}
					if (st.unknown)
					{
						std::fprintf(stderr,
							"ps2n-host: PS2Native's VU%d provider: the blocks analysed held %llu instructions of encodings PCSX2's VU "
							"recompiler knows nothing of; they are carried out as it carries them out, which is not at all\n",
							vu, static_cast<unsigned long long>(st.unknown));
					}
					if (const char* what = ps2n::vu::Unsupported(vu))
						std::fprintf(stderr, "ps2n-host: PS2Native's VU%d interpreter does not carry out yet: %s\n", vu, what);
					ps2n::vu::LogPrograms(vu, nullptr);
				}
				if (s_options.iop_ps2n)
					ReportIop();
				ReportVuPlans(s_options.vu_ps2n);
				if (s_options.vu_ps2n && !s_options.vu_capture_path.empty())
				{
					if (ps2n::vu::WriteCapture(s_options.vu_capture_path.c_str()))
						std::fprintf(stderr, "ps2n-host: the blocks of micro code that were interpreted, for the recompiler: %s\n",
							s_options.vu_capture_path.c_str());
					else
						std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.vu_capture_path.c_str());
				}
				if (s_options.vu_ps2n && !s_options.vu_step_counts_path.empty())
				{
					if (ps2n::vu::WriteStepCounts(s_options.vu_step_counts_path.c_str()))
						std::fprintf(stderr, "ps2n-host: how often the VU interpreter carried out each kind of step: %s\n",
							s_options.vu_step_counts_path.c_str());
					else
						std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.vu_step_counts_path.c_str());
				}
				if (s_options.window && s_frames > 1)
				{
					// The pace the session kept, against the console's. A machine that
					// cannot keep up shows fewer frames a second than the console.
					const double seconds = std::chrono::duration<double>(s_latest_frame_time - s_first_frame_time).count();
					std::fprintf(stderr, "ps2n-host: in the window, %u frames in %.1f s: %.2f a second, where the console shows %.2f\n",
						s_frames - 1, seconds, seconds > 0.0 ? static_cast<double>(s_frames - 1) / seconds : 0.0,
						static_cast<double>(GetVerticalFrequency()));
				}
				if (s_menu_opened > 0)
				{
					// The menu over the game (host/menu.h), left out of the time above.
					std::fprintf(stderr, "ps2n-host: the menu was opened %u times, for %.1f s in all; its sounds asked for: %s%s\n",
						s_menu_opened, std::chrono::duration<double>(s_menu_time).count(),
						ps2n::host::menu::sound::Counts().c_str(), EmuConfig.SPU2.OutputMuted ? " (muted: none played)" : "");
				}
				if (s_reboots > 0)
					std::fprintf(stderr, "ps2n-host: the game was rebooted %u times\n", s_reboots);
				if (s_pace.file)
				{
					// The worst of the pace the session kept (KeepPace), and where.
					std::fclose(s_pace.file);
					s_pace.file = nullptr;
					if (s_pace.stretches > 0)
					{
						const std::string drew = s_pace.fewest_pictures_at != 0 ?
							fmt::format("; the game itself drew {:.1f} pictures a second at the fewest, in the stretch to frame {}",
								s_pace.fewest_pictures, s_pace.fewest_pictures_at) :
							std::string();
						std::fprintf(stderr,
							"ps2n-host: the pace, every %u frames: %u stretches, %u of them under 99%% of the console's frames a second; "
							"the slowest %.2f a second, to frame %u; the longest frame %.1f ms, in the stretch to frame %u; the longest "
							"PCSX2 showed %.1f ms, in the stretch to frame %u%s (%s)\n",
							kPaceEvery, s_pace.stretches, s_pace.behind, s_pace.slowest, s_pace.slowest_at, s_pace.longest_all,
							s_pace.longest_at, static_cast<double>(s_pace.longest_shown_all), s_pace.longest_shown_at, drew.c_str(),
							s_pace.path.c_str());
					}
				}
				if (s_frame_pacing)
					ReportFramePacing();
				if (s_new_code.halves > 0)
				{
					// When code met for the first time ran interpreted (WatchNewCode),
					// how much of the work it was at most, at how many readings the
					// game was behind the console's pace while it ran enough of it
					// (NewCodeNotice::kLeastShare), and how often the notice was due
					// and shown.
					const std::string first =
						s_new_code.over > 0 ? fmt::format(", the first at frame {}", s_new_code.first_over) : std::string();
					std::fprintf(stderr,
						"ps2n-host: code met for the first time, interpreted: in %u of %u half seconds%s; at most %.2f%% of the EE's "
						"cycles, %.2f%% of the IOP's blocks and %.2f%% of the vector units' blocks in one; behind the console's "
						"pace with at least %.1f%% of a processor's work at %u of them; the notice due %u times, shown %u times\n",
						s_new_code.over, s_new_code.halves, first.c_str(), s_new_code.most_ee * 100.0, s_new_code.most_iop * 100.0,
						s_new_code.most_vu * 100.0, ps2n::host::NewCodeNotice::kLeastShare * 100.0, s_new_code.behind, s_new_code.due,
						s_new_code.shown);
				}
#if defined(PS2N_GAME_MODULE)
				if (ps2n::host::compile_beside::Available())
				{
					const ps2n::host::compile_beside::Report& r = ps2n::host::compile_beside::GetReport();
					std::fprintf(stderr,
						"ps2n-host: compiled beside the game first: %u times, in %u modules, %zu blocks of the EE's code (%zu instructions), %zu "
						"plans of micro code and %zu of the IOP's blocks; from taken to the first module in use %.1f s on average, the longest %.1f "
						"s, to all of it %.1f s, the longest %.1f s; of the CPU thread's time, taking it %.2f ms in all, at most %.2f, putting it in "
						"use %.2f ms, at most %.2f; failed %u times%s%s; taken %u times, a module of it in use %u times; the modules %.1f MB; asked "
						"%u times with nothing to take; given back %u times\n",
						r.compiled, r.modules, r.ee, r.ee_instructions, r.vu, r.iop, r.firsts ? r.first / r.firsts : 0.0, r.longest_first,
						r.compiled ? r.seconds / r.compiled : 0.0, r.longest, r.taking, r.longest_taking, r.putting, r.longest_putting, r.failed,
						r.failed ? ": " : "", r.why.c_str(), r.taken, r.firsts, static_cast<double>(r.bytes) / 1048576.0, r.nothing, r.given_back);
					const ps2n::host::compile_beside::Report& w = ps2n::host::compile_beside::GetReport(true);
					std::fprintf(stderr,
						"ps2n-host: and all of the EE's code met compiled beside the game: %u times, in %u modules, %zu pieces of it; from taken to "
						"in use %.1f s on average, the longest %.1f s; of the CPU thread's time, taking it %.2f ms in all, at most %.2f, putting it "
						"in use %.2f ms, at most %.2f; failed %u times%s%s; taken %u times; the modules %.1f MB; asked %u times with nothing to "
						"take; given back %u times\n",
						w.compiled, w.modules, w.ee, w.compiled ? w.seconds / w.compiled : 0.0, w.longest, w.taking, w.longest_taking, w.putting,
						w.longest_putting, w.failed, w.failed ? ": " : "", w.why.c_str(), w.taken, static_cast<double>(w.bytes) / 1048576.0, w.nothing,
						w.given_back);
					if (s_options.ee == EEProvider::Ps2n)
					{
						const ps2n::ee::AddedImages added = ps2n::ee::GetAddedImages();
						std::fprintf(stderr,
							"ps2n-host: images of the EE's code put in use beside the others: %zu in use, %zu of them of blocks compiled by "
							"themselves; on a page of 4 KB that has any, %.2f on average, %zu at most; of the takings that came first, %u "
							"were of blocks a level went on to meet, taken by the lesser measure\n",
							added.in_use, added.of_blocks, added.on_a_page, added.most_on_a_page, r.later);
					}
				}
#endif
				if (!s_options.marks.empty() && s_frames > 0)
				{
					// The first frame, those asked for, and the last, each with its
					// wall-clock time since the host started: what lies between two of
					// them is the time of that part of the run.
					std::string line;
					const auto add = [&line](u32 frame, double seconds) {
						line += fmt::format("{}frame {} at {:.3f} s", line.empty() ? "" : ", ", frame, seconds);
					};
					for (const auto& [frame, seconds] : s_frame_marks)
						add(frame, seconds);
					if (s_frame_marks.empty() || s_frame_marks.back().first != s_frames)
						add(s_frames, std::chrono::duration<double>(s_latest_frame_time - s_host_start).count());
					std::fprintf(stderr, "ps2n-host: wall-clock time since the host started: %s\n", line.c_str());

					// The same frames, with the processor time each thread had
					// used by then: between two of them, a thread that used as
					// much as the wall-clock time that passed is the one the
					// others waited for (docs/adr/0075).
					std::string threads;
					const auto add_threads = [&threads](const ThreadSeconds& t) {
						threads += fmt::format("{}frame {}: {:.3f}, {:.3f}, {:.3f} s", threads.empty() ? "" : "; ", t.frame, t.cpu, t.vu, t.gs);
					};
					for (const ThreadSeconds& t : s_thread_marks)
						add_threads(t);
					if (s_thread_marks.empty() || s_thread_marks.back().frame != s_latest_thread_seconds.frame)
						add_threads(s_latest_thread_seconds);
					std::fprintf(stderr,
						"ps2n-host: processor time since the host started, the CPU thread, PCSX2's VU thread (0 where VU1 is not on "
						"it) and the GS thread: %s\n",
						threads.c_str());
				}
				if (s_options.ee == EEProvider::Ps2n)
					ReportProvider();
				if (!s_options.sync_path.empty() || !s_options.sync_against_path.empty())
				{
					std::fprintf(stderr, "ps2n-host: %llu sync points\n", static_cast<unsigned long long>(ps2n::host::GetSyncPointCount()));
					if (!s_options.sync_against_path.empty())
					{
						const char* time = ps2n::host::GetSyncTimeMismatch();
						const char* state = ps2n::host::GetSyncStateMismatch();
						if (!time && !state)
							std::fputs("ps2n-host: sync: the same as the reference run at every sync point\n", stderr);
						else if (!time)
							std::fputs("ps2n-host: sync: place and time are the same as the reference run's at every sync point\n", stderr);
						if (state)
							std::fprintf(stderr, "ps2n-host: sync: registers first differ %s\n", state);
						for (int kind = 0; kind < ps2n::host::kSyncRegisterKinds; kind++)
						{
							const char* name = nullptr;
							const char* first = nullptr;
							if (const u64 differing = ps2n::host::GetSyncRegisterDifferences(kind, &name, &first))
							{
								std::fprintf(stderr, "ps2n-host: sync: %s differ at %llu sync points, first %s\n", name,
									static_cast<unsigned long long>(differing), first);
							}
						}
						if (time)
							std::fprintf(stderr, "ps2n-host: sync: place or time first differs %s\n", time);
					}
				}
				for (const std::string& line : s_bench_lines)
					std::fprintf(stderr, "%s\n", line.c_str());
				for (const std::string& line : ps2n::host::session::Finish(s_frames))
					std::fprintf(stderr, "%s\n", line.c_str());
				if (!s_patch_line.empty())
					std::fprintf(stderr, "%s\n", s_patch_line.c_str());
				for (const std::string& line : s_frame_lines)
					std::fprintf(stderr, "%s\n", line.c_str());
				if (!s_frame_line.empty())
					std::fprintf(stderr, "%s\n", s_frame_line.c_str());
				for (const std::string& line : s_sound_lines)
					std::fprintf(stderr, "%s\n", line.c_str());
				if (!s_sound_line.empty())
					std::fprintf(stderr, "%s\n", s_sound_line.c_str());

				VMManager::Shutdown(false);
				s_exit_code.store(code);
			}
			else
			{
				std::fputs("ps2n-host: the machine failed to boot\n", stderr);
			}
		}
		else
		{
			std::fputs("ps2n-host: the CPU thread failed to initialize\n", stderr);
		}

		DrainQueue();
		VMManager::Internal::CPUThreadShutdown();
		s_cpu_thread_done.store(true);
	}

#ifndef _WIN32
	// Whether the core will draw with OpenGL: asked for, or what it picks for
	// the renderers that leave the graphics device to it (GetAPIForRenderer in
	// GS.cpp): Vulkan, unless the first device's is a software one or Intel's.
	bool UsesOpenGL(GSRendererType renderer)
	{
		switch (renderer)
		{
			case GSRendererType::OGL:
				return true;
			case GSRendererType::VK:
				return false;
			default:
				return GSUtil::GetPreferredRenderer() == GSRendererType::OGL;
		}
	}

	// The libraries loaded by now, the renderer's among them, kept loaded until
	// the process ends. PCSX2 unloads its graphics library when it closes the
	// renderer (libEGL, and with it the driver; libvulkan, and with it every
	// Vulkan driver), before the GS thread ends; some of those libraries left a
	// destructor of that thread's own data behind (libglvnd's libEGL does, and
	// the drivers it loads under WSL), which glibc calls as the thread ends,
	// in code no longer there: the process ended with a crash after every run
	// with OpenGL. Each is marked never to be unloaded (RTLD_NODELETE).
	void PinLoadedLibraries()
	{
		std::vector<std::string> names;
		dl_iterate_phdr(
			[](dl_phdr_info* info, size_t, void* data) {
				if (info->dlpi_name && info->dlpi_name[0] != '\0')
					static_cast<std::vector<std::string>*>(data)->emplace_back(info->dlpi_name);
				return 0;
			},
			&names);
		for (const std::string& name : names)
			dlopen(name.c_str(), RTLD_NOW | RTLD_NOLOAD | RTLD_NODELETE);
	}
#endif

	// Keeps the process on the processor's fastest cores (-fast-cores). A
	// processor with performance and efficiency cores runs the same work about
	// twice as fast on the first, and the system moves a process that is not in
	// front between them as it sees fit: the same run of a game took between 75
	// and 150 s (docs/game-log.md, "G5"). A processor whose cores are all alike
	// is left as it is.
	void UseFastCores()
	{
#ifdef _WIN32
		ULONG length = 0;
		GetSystemCpuSetInformation(nullptr, 0, &length, GetCurrentProcess(), 0);
		std::vector<u8> buffer(length);
		if (length == 0 ||
			!GetSystemCpuSetInformation(reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data()), length, &length, GetCurrentProcess(), 0))
		{
			std::fputs("ps2n-host: -fast-cores: the system does not say which cores it has; the run goes where it is put\n", stderr);
			return;
		}

		// A core with a higher efficiency class is the faster one.
		const auto each = [&buffer, length](const auto& function) {
			for (ULONG offset = 0; offset + sizeof(SYSTEM_CPU_SET_INFORMATION) <= length;)
			{
				const SYSTEM_CPU_SET_INFORMATION* info = reinterpret_cast<const SYSTEM_CPU_SET_INFORMATION*>(buffer.data() + offset);
				if (info->Size == 0)
					break;
				if (info->Type == CpuSetInformation)
					function(info->CpuSet.Id, info->CpuSet.EfficiencyClass);
				offset += info->Size;
			}
		};
		BYTE fastest = 0;
		size_t all = 0;
		each([&fastest, &all](ULONG id, BYTE efficiency_class) {
			fastest = std::max(fastest, efficiency_class);
			all++;
		});
		std::vector<ULONG> ids;
		each([&ids, fastest](ULONG id, BYTE efficiency_class) {
			if (efficiency_class == fastest)
				ids.push_back(id);
		});

		if (ids.size() == all)
		{
			std::fprintf(stderr, "ps2n-host: -fast-cores: the %zu logical processors are all alike\n", all);
			return;
		}
		if (SetProcessDefaultCpuSets(GetCurrentProcess(), ids.data(), static_cast<ULONG>(ids.size())))
			std::fprintf(stderr, "ps2n-host: kept to the processor's fastest cores: %zu of %zu logical processors\n", ids.size(), all);
		else
			std::fputs("ps2n-host: -fast-cores: the system refused; the run goes where it is put\n", stderr);
#else
		std::fputs("ps2n-host: -fast-cores is not available on this platform yet; the run goes where it is put\n", stderr);
#endif
	}

	// Ends the process if the machine does not stop on its own: a guest that
	// never reaches a frame boundary cannot be stopped from the frame callback.
	void WatchdogMain()
	{
		const auto start = std::chrono::steady_clock::now();
		const auto limit = std::chrono::seconds(s_options.max_seconds);
		const auto grace = std::chrono::seconds(20);
		std::optional<std::chrono::steady_clock::time_point> close_seen;

		while (!s_cpu_thread_done.load())
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
			const auto now = std::chrono::steady_clock::now();
			const auto elapsed = now - start;

			// No limit when someone is playing in a window (0 seconds).
			if (s_options.max_seconds != 0)
			{
				if (elapsed >= limit)
					s_time_limit_passed.store(true);
				if (elapsed >= limit + grace)
				{
					std::fputs("ps2n-host: the machine did not stop after the time limit; ending the process\n", stderr);
					WriteGuestOutput();
					std::fflush(nullptr);
					std::_Exit(EXIT_TIME_LIMIT);
				}
			}

			// A closed window must not leave a process behind either.
			if (s_close_requested.load())
			{
				if (!close_seen)
					close_seen = now;
				else if (now - *close_seen >= grace)
				{
					std::fputs("ps2n-host: the machine did not stop after the window was closed; ending the process\n", stderr);
					WriteGuestOutput();
					std::fflush(nullptr);
					std::_Exit(EXIT_ERROR);
				}
			}
		}
	}

	int Run(int argc, char* argv[])
	{
		// PS2Native's description of PCSX2's structures, which a module of
		// compiled code is built against (ps2n/pcsx2_layout.h): what a
		// compiler could not compare with PCSX2's when the runtime was built.
		if (const std::string differs = ps2n::pcsx2::CheckLayout(); !differs.empty())
		{
			std::fprintf(stderr, "ps2n-host: PS2Native's description of PCSX2's structures differs from PCSX2's: %s\n",
				differs.c_str());
			return EXIT_ERROR;
		}

		// The options as given, or as a game's folder has them (-settings,
		// settings.txt).
		std::vector<std::string> arguments;
		if (!ExpandSettings(argc, argv, &arguments))
			return EXIT_USAGE;
		std::vector<char*> pointers;
		for (std::string& argument : arguments)
			pointers.push_back(argument.data());
		pointers.push_back(nullptr);
		if (!ParseCommandLine(static_cast<int>(arguments.size()), pointers.data()))
		{
			PrintUsage();
			return EXIT_USAGE;
		}

		// The menu's sounds, to be listened to: no machine needed.
		if (!s_options.menu_sounds_dir.empty())
		{
			if (!ps2n::host::menu::sound::WriteFiles(s_options.menu_sounds_dir))
			{
				std::fprintf(stderr, "ps2n-host: cannot write the menu's sounds into %s\n", s_options.menu_sounds_dir.c_str());
				return EXIT_ERROR;
			}
			std::fprintf(stderr, "ps2n-host: the menu's sounds: %s\n", s_options.menu_sounds_dir.c_str());
			return EXIT_MARKER;
		}

		// How much host code the compiled images became: no machine needed.
		if (!s_options.code_size_path.empty())
		{
			std::vector<ps2n::host::profile::ImageCode> images;
			for (size_t i = 0; i < ps2n_image_count; i++)
			{
				const ps2n::ee::ImageInfo& image = *ps2n_images[i];
				u64 instructions = 0;
				for (u32 f = 0; f < image.function_count; f++)
					instructions += (image.functions[f].end - image.functions[f].start) / 4;
				images.push_back({image.id, instructions});
			}
			if (!ps2n::host::profile::WriteCodeSize(s_options.code_size_path.c_str(), images))
			{
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.code_size_path.c_str());
				return EXIT_ERROR;
			}
			std::fprintf(stderr, "ps2n-host: how much host code the compiled images became: %s\n", s_options.code_size_path.c_str());
			return EXIT_MARKER;
		}

		CrashHandler::Install();

		// Before any other thread exists: they all take the choice over.
		if (s_options.fast_cores)
			UseFastCores();

		if (s_options.packaged && !CheckGameSettingsFiles())
			return EXIT_ERROR;
		if (!InitializeConfig())
			return EXIT_ERROR;
		if (s_options.make_session_folder && !MakeSessionFolder())
			return EXIT_ERROR;
		if (!s_options.record_dir.empty() &&
			!ps2n::host::session::StartRecording(s_options.record_dir, s_clock_used,
				PatchesText(s_options.patch_widescreen, s_options.patch_fps),
				s_options.ee_cycle_rate_given ? std::optional<int>(s_options.ee_cycle_rate) : std::nullopt, s_options.pcsx2_settings,
				ps2n::host::session::BiosRoms(s_options.bios_path), s_options.packaged))
			return EXIT_ERROR;
		if (!s_options.pace_path.empty() || (!s_options.record_dir.empty() && s_options.window))
		{
			// The pace the run keeps (KeepPace; docs/adr/0055): beside a session in
			// the window, or where -pace says.
			s_pace.path = !s_options.pace_path.empty() ? s_options.pace_path : Path::Combine(s_options.record_dir, "pace.txt");
			// Others may read it while the run writes it (OpenCFile's file is not shared on Windows).
			s_pace.file = FileSystem::OpenSharedCFile(s_pace.path.c_str(), "wb", FileSystem::FileShareMode::DenyWrite);
			if (!s_pace.file)
			{
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_pace.path.c_str());
				return EXIT_ERROR;
			}
			if (!s_options.pace_path.empty())
				s_frame_pacing.emplace(s_options.max_frames);
			// How fast the run went, which says which of the columns mean what they say.
			const std::string how = s_options.window ? std::string(" in the window") :
				s_options.console_pace_from ?
				fmt::format(", without a window: as fast as the machine goes up to frame {}, so that only what the game drew and the "
							"interpreted parts mean what they say there, and at the console's pace from there on, as a window holds "
							"it (-console-pace-from)",
					s_options.console_pace_from) :
				std::string(", without a window: as fast as the machine goes, so only what the game drew and the interpreted parts "
							"mean what they say");
			std::fprintf(s_pace.file,
				"# The pace this run kept, every %u frames (ps2n-host; docs/adr/0055)%s. Each line: the frame; the seconds\n"
				"# since the first frame; the frames a second over the stretch that ends there (the console shows about 59.94\n"
				"# or 50); the longest frame of the stretch on the CPU thread, in milliseconds; the longest frame PCSX2 showed\n"
				"# in it (its GS thread's, as its performance figures measure them each half second); what the game itself drew\n"
				"# a second in it, at the console's pace (new pictures, as PCSX2 counts them; -1 where it cannot tell); and\n"
				"# the part of the EE's cycles, of the IOP's blocks and of the vector units' blocks carried out by an\n"
				"# interpreter in it, in percent (code met for the first time, which closing the window compiles).\n",
				kPaceEvery, how.c_str());
		}
		if (!s_options.pad_path.empty() && !LoadPadScript(s_options.pad_path))
			return EXIT_ERROR;

#ifndef _WIN32
		// The graphics device the core picks for itself, decided here, on this
		// thread, which ends only with the process: to decide, the core loads
		// every Vulkan driver there is and unloads them again, and keeps what it
		// found (GSUtil::GetPreferredRenderer). A driver that left a destructor
		// of the thread's own data behind (PinLoadedLibraries) would otherwise
		// have left it on the GS thread.
		const bool uses_opengl = UsesOpenGL(s_options.renderer);
#endif

		// The window belongs to this thread, which serves its messages below
		// while the machine runs on its own.
		if (s_options.window)
		{
			const ps2n::host::window::Listener listener = {&OnWindowKey, &OnWindowResized, &OnWindowFocusLost,
				&OnWindowCloseRequested, &OnWindowShotRequested, &OnWindowPointerMoved, &OnWindowPointerButton, &OnWindowWheel,
				&OnWindowPointerUsed, &OnWindowPointerHidden};
			if (!ps2n::host::window::Create(s_options.window_title.empty() ? std::string(kWindowTitle) : s_options.window_title,
					s_options.window_width, s_options.window_height, listener))
			{
				std::fputs("ps2n-host: cannot make the window\n", stderr);
				return EXIT_ERROR;
			}
		}
#ifndef _WIN32
		else if (uses_opengl && !ps2n::host::window::CreateHidden())
		{
			// PCSX2's OpenGL on Linux draws only into a window, and it is what
			// PCSX2 picks where the first graphics device's Vulkan is a software
			// one or Intel's (GSDeviceVK::IsSuitableDefaultRenderer).
			std::fputs("ps2n-host: this computer's renderer is OpenGL, which needs a window even to draw nothing, and there is "
					   "no X display to make one on\n",
				stderr);
		}
#endif

		std::thread watchdog(WatchdogMain);

		// Compiled guest code calls compiled guest code: a guest call is a host
		// call, so the guest's call depth is the host's.
		Threading::Thread cpu_thread;
		cpu_thread.SetStackSize(kCpuThreadStackSize);
		if (!cpu_thread.Start(CPUThreadMain))
		{
			std::fputs("ps2n-host: cannot start the CPU thread\n", stderr);
			s_cpu_thread_done.store(true);
			watchdog.join();
			ps2n::host::window::Destroy();
			return EXIT_ERROR;
		}

#ifdef _WIN32
		// The game's window, when there is one, and windows that components of
		// the core may create are owned by this thread; keep its message queue
		// served while the machine runs.
		HANDLE handle = static_cast<HANDLE>(static_cast<void*>(cpu_thread));
		if ((!s_options.profile_path.empty() || !s_options.sample_profile_path.empty()) && !ps2n::host::profile::Start(handle))
			std::fputs("ps2n-host: cannot look at the CPU thread: there will be no profile\n", stderr);
		for (;;)
		{
			const DWORD wait = MsgWaitForMultipleObjects(1, &handle, FALSE, INFINITE, QS_ALLINPUT);
			if (wait != WAIT_OBJECT_0 + 1)
				break;

			MSG msg;
			while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
			{
				TranslateMessage(&msg);
				DispatchMessageW(&msg);
			}
		}
#else
		// (On Linux the CPU thread says which thread it is itself, when the
		// profile begins: host/profile.cpp.)
		if ((!s_options.profile_path.empty() || !s_options.sample_profile_path.empty()) && !ps2n::host::profile::Start(nullptr))
			std::fputs("ps2n-host: cannot look at the CPU thread: there will be no profile\n", stderr);
		// The game's window, when there is one, is served by this thread until
		// the machine has stopped.
		if (s_options.window)
			ps2n::host::window::ServeUntil(s_cpu_thread_done);
#endif

		cpu_thread.Join();
		watchdog.join();
		ps2n::host::window::Destroy();
		ps2n::host::menu::sound::Shutdown();

		if (!s_options.profile_path.empty() || !s_options.sample_profile_path.empty())
		{
			// The CPU thread has ended: what it kept for itself can be read here.
			ps2n::host::profile::Stop();
			// From the frame at which it began looking to the last.
			const bool looked = s_frames >= s_options.profile_from;
			const double seconds = looked ? std::chrono::duration<double>(s_latest_frame_time - s_profile_start_time).count() : 0.0;
			const u32 frames = looked ? s_frames - s_options.profile_from : 0;
			if (!s_options.profile_path.empty())
			{
				if (ps2n::host::profile::Write(s_options.profile_path.c_str(), s_options.profile_from, frames, seconds))
					std::fprintf(stderr, "ps2n-host: where the CPU thread's time went: %s\n", s_options.profile_path.c_str());
				else
					std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.profile_path.c_str());
			}
			if (!s_options.sample_profile_path.empty() && !ps2n::host::profile::WriteSampleProfile(s_options.sample_profile_path.c_str()))
				std::fprintf(stderr, "ps2n-host: cannot write %s\n", s_options.sample_profile_path.c_str());
		}

		if (!WriteGuestOutput())
			return EXIT_ERROR;
		return s_exit_code.load();
	}
} // namespace

namespace
{
	// Takes the booted game's patch file out of PCSX2's archive into the folder
	// where the core looks for patch files (ADR 0025): the core loads it just
	// after this, and applies the groups asked for. Only that one file is
	// copied, for this run; the archive stays where it is.
	void TakePatchFile(std::string_view serial, u32 crc)
	{
		std::string error;
		const std::optional<ps2n::game::PatchFile> file = ps2n::game::ReadPatchFile(s_options.patch_archive, serial, crc, &error);
		if (!file)
		{
			s_patch_line = error.empty() ?
				fmt::format("ps2n-host: patches: {} has none for {} {:08X}", s_options.patch_archive, serial, crc) :
				fmt::format("ps2n-host: patches: {}", error);
			return;
		}
		const std::string path = Path::Combine(EmuFolders::Patches, file->name);
		if (!FileSystem::EnsureDirectoryExists(EmuFolders::Patches.c_str(), false) ||
			!FileSystem::WriteStringToFile(path.c_str(), file->text))
		{
			s_patch_line = fmt::format("ps2n-host: patches: cannot write {}", path);
			return;
		}

		// The widescreen group is PCSX2's own setting: the group named
		// "Widescreen 16:9", read when the machine started. A frame-rate group
		// has no name PCSX2 knows ("50/60 FPS", "60 FPS"): the one group whose
		// name says FPS is put in the list of enabled patches, which the core
		// reads again here (ps2n::game::FrameRateGroup).
		std::vector<std::string> applied;
		std::string left_out;
		if (s_options.patch_widescreen &&
			std::find(file->groups.begin(), file->groups.end(), ps2n::game::kWidescreenGroup) != file->groups.end())
		{
			applied.emplace_back(ps2n::game::kWidescreenGroup);
		}
		if (s_options.patch_fps)
		{
			std::vector<std::string> fps;
			if (const std::optional<std::string> group = ps2n::game::FrameRateGroup(*file, &fps))
			{
				{
					std::unique_lock<std::mutex> lock = Host::GetSettingsLock();
					s_settings.AddToStringList("Patches", "Enable", group->c_str());
				}
				VMManager::ReloadPatches(true, true, false, false);
				applied.push_back(*group);
			}
			else if (fps.size() > 1)
			{
				left_out = fmt::format("; {} groups say FPS, so none of them is applied: {}", fps.size(),
					StringUtil::JoinString(fps.begin(), fps.end(), ", "));
			}
		}

		// What a group applied asks for in its note is applied with it (the
		// maintainer's answer, ADR 0025): the EE overclock. The core reads it
		// with the game's other settings just after this
		// (VMManager::HandleELFChange), and throws every block away for it, as
		// its recompiler and PS2Native's EE provider both do then.
		std::string overclock;
		int asked = 0;
		for (const std::string& group : applied)
			asked = std::max(asked, ps2n::game::OverclockAsked(file->group_lines.at(group)));
		if (asked != 0)
		{
			static constexpr int kPercent[] = {100, 130, 180, 300};
			if (s_options.ee_cycle_rate_given)
			{
				overclock = fmt::format("; the EE overclock asked for ({}%) left out: -ee-cycle-rate {} given", kPercent[asked],
					s_options.ee_cycle_rate);
			}
			else
			{
				{
					std::unique_lock<std::mutex> lock = Host::GetSettingsLock();
					s_settings.SetIntValue("EmuCore/Speedhacks", "EECycleRate", asked);
				}
				overclock = fmt::format("; with the EE overclock asked for, {}% (EE cycle rate {})", kPercent[asked], asked);
			}
		}

		s_patch_line = fmt::format("ps2n-host: patches: {} taken from {} for this run; groups applied: {}{}{}", file->name,
			s_options.patch_archive, applied.empty() ? std::string("none") : StringUtil::JoinString(applied.begin(), applied.end(), ", "),
			left_out, overclock);
	}
} // namespace

void ps2n::host::OnGameChanged(std::string_view title, std::string_view serial, uint32_t crc)
{
	// A game's folder names its window itself (-title).
	s_game_title = title;
	if (s_options.window && s_options.window_title.empty())
		window::SetTitle(title.empty() ? std::string(kWindowTitle) : fmt::format("{} - {}", title, kWindowTitle));
	if (crc != 0 && (s_options.patch_widescreen || s_options.patch_fps) && !s_options.patch_archive.empty())
	{
		TakePatchFile(serial, crc);
	}
	else if (crc != 0 && s_options.packaged)
	{
		// What the game's own settings apply (-packaged), as the core has them
		// now: it loaded the game's settings when it read the disc.
		const std::vector<std::string> enabled = Host::GetStringListSetting("Patches", "Enable");
		s_patch_line = fmt::format("ps2n-host: patches: the game's own settings and patch file, in {}; widescreen patches {}; "
								   "groups enabled: {}; EE cycle rate {}",
			EmuFolders::Patches, EmuConfig.EnableWideScreenPatches ? "on" : "off",
			enabled.empty() ? std::string("none") : StringUtil::JoinString(enabled.begin(), enabled.end(), ", "),
			static_cast<int>(EmuConfig.Speedhacks.EECycleRate));
	}
}

void ps2n::host::OnSettingsLoaded()
{
	// VU1 on PCSX2's own VU thread or not (docs/adr/0051). The host's settings
	// have it already as the options decide (InitializeConfig), but a game's
	// own settings file, which the core reads over them, may say otherwise: a
	// run without a window has VU1 on the CPU thread whatever that file says,
	// so that the run repeats and VU1's registers can be read from the main
	// thread, and -pcsx2-vu-thread is carried out as given. Only where a game
	// is played in a window without that option does the game's own setting
	// decide.
	std::optional<bool> thread = s_options.pcsx2_vu_thread;
	if (!thread && !s_options.window)
		thread = false;

	// PCSX2's game database switches the thread off for some games, over
	// every setting, but only from the moment a game's executable starts, and
	// not while the next one is being loaded: the thread would be off, on and
	// off again within a run. Here such a game has it off from the moment its
	// disc is read, before anything runs, so that the thread is never switched
	// on while a game runs: PS2Native's change to PCSX2's code number 1 keeps
	// the thread's copy of the VIF's row and column up to date only while the
	// thread is in use (patches/pcsx2). (No entry of the database pinned here
	// switches the thread on.)
	if (!thread || *thread)
	{
		const std::string serial = VMManager::GetDiscSerial();
		if (const GameDatabaseSchema::GameEntry* entry = serial.empty() ? nullptr : GameDatabase::findGame(serial))
		{
			for (const auto& [hack, value] : entry->speedHacks)
			{
				if (hack == SpeedHack::MTVU && value == 0)
					thread = false;
			}
		}
	}
	if (!thread)
		return;

	// Decided: into the configuration the core has just read, and into the
	// settings it reads again later without telling the host, when a game's
	// executable starts (VMManager::ApplyCoreSettings): the host's own, and
	// the game's own as the core holds them in memory where they name the
	// thread. The game's file is not written. (The core calls this after
	// every time it has read that file, holding its settings.)
	EmuConfig.Speedhacks.vuThread = *thread;
	Host::Internal::GetBaseSettingsLayer()->SetBoolValue("EmuCore/Speedhacks", "vuThread", *thread);
	if (SettingsInterface* game = Host::Internal::GetGameSettingsLayer();
		game && game->ContainsValue("EmuCore/Speedhacks", "vuThread"))
		game->SetBoolValue("EmuCore/Speedhacks", "vuThread", *thread);
}

void ps2n::host::OnInputDeviceConnected(std::string_view identifier)
{
	// Controllers, and only when someone is playing. Not at once: the core may
	// be holding its settings. Between two frames, with those connected
	// meanwhile (GiveControllers).
	if (!s_options.window || identifier == "Keyboard" || identifier == "Mouse")
		return;

	std::lock_guard lock(s_queue_mutex);
	if (s_controllers_connected.empty())
		s_queue.push_back([]() { GiveControllers(); });
	s_controllers_connected.emplace_back(identifier);
}

void ps2n::host::OnInputDeviceDisconnected()
{
	// The menu, where it is open, no longer offers it. Between two frames.
	if (!s_options.window)
		return;
	std::lock_guard lock(s_queue_mutex);
	s_queue.push_back([]() { ps2n::host::menu::Refresh(); });
}

void ps2n::host::ConnectSecondControllerIfPlayed()
{
	// Only where someone is playing: a session run again has its controller
	// put in where the session had it (OnGuestFrame).
	if (s_port2_connected || !s_options.window)
		return;
	const std::vector<std::pair<std::string, std::string>> connected = InputManager::EnumerateDevices();
	bool played = false;
	{
		std::unique_lock<std::mutex> lock = Host::GetSettingsLock();
		played = ps2n::host::menu::PlaysWithSomething(s_settings, 1, connected);
	}
	if (played)
		ConnectSecondController();
}

bool ps2n::host::SecondControllerConnected()
{
	return s_port2_connected;
}

// What the processors have done since the start, and how much of it was
// interpreted. CPU thread, where the providers count.
static NewCodeCounts ReadNewCodeCounts()
{
	NewCodeCounts now;
	if (s_options.ee == EEProvider::Ps2n)
	{
		const ps2n::ee::Stats& ee = ps2n::ee::GetStats();
		now.ee = cpuRegs.cycle;
		now.ee_interpreted = ee.interpreted_cycles;
		// Code met for the first time: what the run recorded for the next
		// compile. Not every instruction interpreted: code compiled code cannot
		// carry out for other reasons, the BIOS's at boot among it, is
		// interpreted every time, and no compile takes it in (docs/adr/0057).
		now.ee_new = ee.new_code;
	}
	if (s_options.iop_ps2n)
	{
		const ps2n::iop::Stats iop = ps2n::iop::GetStats();
		now.iop = iop.runs;
		now.iop_interpreted = iop.runsInterpreted;
	}
	for (int vu = 0; vu < 2; vu++)
	{
		if (s_options.vu_ps2n & (1 << vu))
		{
			// (As the VU's last run left them: VU1 may be on PCSX2's VU thread.)
			u64 blocks = 0, interpreted = 0;
			ps2n::vu::Work(vu, &blocks, &interpreted);
			now.vu += blocks;
			now.vu_interpreted += interpreted;
		}
	}
	return now;
}

// A part of a processor's work, from two readings.
static double InterpretedShare(u64 all, u64 interpreted)
{
	return all > 0 ? static_cast<double>(interpreted) / static_cast<double>(all) : 0.0;
}

// The notice over the picture while the game runs code it met for the first
// time interpreted, code that closing its window has compiled (docs/adr/0035):
// in a game's folder (-sessions in a window, which the wizard and make-game.ps1
// write into its settings), where the game has fallen behind the console's
// pace over the last three seconds or so while the EE met code the run records
// for the next compile (ee::Stats::new_code, not every instruction
// interpreted: docs/adr/0057), or the IOP or a vector unit ran blocks of such
// code, and it was at least a thousandth of that processor's work in one of
// the half seconds (host/new_code_notice.h, docs/adr/0084 and 0105; at first
// where it was at least 1% of a processor's work, then for any such code,
// docs/adr/0055); for five seconds, at most once a minute. What it sees is
// kept for the run's report (s_new_code), in a session run again (-input) too,
// where there is no notice to show, and without a window no pace to hold the
// game to (the run goes as fast as it can). CPU thread, where the providers
// count.
// Set where modules were put in place of those in use (SwapGameModules): the
// IOP's counts of what ran interpreted are of the blocks it has compiled now,
// so the next reading begins anew. A reboot begins them anew too.
static bool s_new_code_counts_anew = false;
// Set where modules were put in use beside those in use (compile_beside): the
// same holds of the counts, for one reading, but the time between two
// readings is the game's, so the pace the notice goes by is kept. (A game that
// compiles what its interpreters spend their time in has such a module every
// second or two for a while: docs/adr/0103.)
static bool s_new_code_put_beside = false;

static void WatchNewCode()
{
	static NewCodeCounts s_last;
	static bool s_have_last = false;
	static ps2n::host::NewCodeNotice s_notice;
	static u32 s_reboots_seen = 0;
#if defined(PS2N_GAME_MODULE)
	// (Or a run that compiles beside the game, which goes by these readings.)
	const bool beside_set = ps2n::host::compile_beside::Available();
#else
	const bool beside_set = false;
#endif
	if ((s_options.sessions_dir.empty() && s_options.input_path.empty() && !beside_set) || s_frames % 30 != 0)
		return;
	const bool anew = std::exchange(s_new_code_counts_anew, false);
	const bool put_beside = std::exchange(s_new_code_put_beside, false);
	const bool rebooted = std::exchange(s_reboots_seen, s_reboots) != s_reboots;
	if (anew || rebooted)
	{
		s_have_last = false;
		s_notice.Reset();
	}

	const NewCodeCounts now = ReadNewCodeCounts();
	const NewCodeCounts last = s_last;
	s_last = now;
	if (!std::exchange(s_have_last, true))
		return;

	ps2n::host::NewCodeNotice::Interpreted ran;
	ran.ee_met = now.ee_new != last.ee_new;
	ran.ee = InterpretedShare(now.ee - last.ee, now.ee_interpreted - last.ee_interpreted);
	// (Where compiled code came since the reading before for some of what was
	// interpreted, the counts of the IOP's and the vector units' blocks are of
	// other code than they were, and say nothing of the parts. The readings
	// before it saw what ran interpreted until it came.)
	if (!put_beside)
	{
		const double ee = ran.ee;
		const double iop = InterpretedShare(now.iop - last.iop, now.iop_interpreted - last.iop_interpreted);
		const double vu = InterpretedShare(now.vu - last.vu, now.vu_interpreted - last.vu_interpreted);
		ran.iop = iop;
		ran.vu = vu;
		s_new_code.halves++;
		s_new_code.most_ee = std::max(s_new_code.most_ee, ee);
		s_new_code.most_iop = std::max(s_new_code.most_iop, iop);
		s_new_code.most_vu = std::max(s_new_code.most_vu, vu);
		if (ran.ee_met || now.iop_interpreted != last.iop_interpreted || now.vu_interpreted != last.vu_interpreted)
		{
			s_new_code.over++;
			if (s_new_code.first_over == 0)
				s_new_code.first_over = s_frames;
		}
#if defined(PS2N_GAME_MODULE)
		ps2n::host::compile_beside::Read(s_frames, ee, iop, vu, s_latest_frame_time);
#endif
	}
	const double console = static_cast<double>(GetVerticalFrequency());
	const bool due = s_notice.Read(s_frames, s_latest_frame_time, ran, console, std::chrono::steady_clock::now());
	if (s_notice.Behind())
		s_new_code.behind++;
	if (!due)
		return;
	s_new_code.due++;
	const bool show = s_options.window && !s_options.sessions_dir.empty();
	std::fprintf(stderr,
		"ps2n-host: frame %u: behind the console's pace while running code met for the first time, %.2f frames a second over "
		"the last %.1f s where the console shows %.2f%s\n",
		s_frames, s_notice.Rate(), s_notice.Seconds(), console, show ? ": the notice shown" : "");
	if (!show)
		return;
	s_new_code.shown++;
	// (Where it is being compiled beside the game, docs/adr/0102, the notice says
	// so: it is slower only until that is done.)
#if defined(PS2N_GAME_MODULE)
	const bool beside = ps2n::host::compile_beside::Running();
#else
	const bool beside = false;
#endif
	ps2n::host::window::ShowNotice("Running code met for the first time, interpreted",
		beside ? "It may be slower for a moment: PS2Native is compiling it while you play. Press Esc to compile it now." :
		ps2n::host::compile_at_menu::Available() ?
			"It may be slower now. Press Esc to compile it, or PS2Native compiles it when you close the game." :
			"It may be slower now. PS2Native compiles it when you close the game.",
		5);
}

// The pace a session in the window keeps (docs/adr/0055), or any run given
// -pace, at every frame: the time since the frame before, the longest of a
// stretch of kPaceEvery frames; every half second the longest frame PCSX2
// showed and the game's own new pictures to each frame shown (PerformanceMetrics,
// which measures the GS thread's frames each half second); and at the end of
// each stretch a line in pace.txt: the frame, the seconds since the first
// frame, the frames a second over the stretch, its longest frame on the CPU
// thread and the longest shown, what the game itself drew a second at the
// console's pace, and the part of each processor's work interpreted. CPU
// thread only.
static void KeepPace()
{
	if (!s_pace.file)
		return;
	const auto now = s_latest_frame_time;
	if (s_pace.start_frame == 0)
	{
		s_pace.start = s_pace.previous = now;
		s_pace.start_frame = s_frames;
		s_pace.counts = ReadNewCodeCounts();
		return;
	}
	s_pace.longest = std::max(s_pace.longest, std::chrono::duration<double, std::milli>(now - s_pace.previous).count());
	s_pace.previous = now;
	if (s_frames % 30 == 0)
	{
		s_pace.longest_shown = std::max(s_pace.longest_shown, PerformanceMetrics::GetMaximumFrameTime());
		// The game's own new pictures to each frame shown, over PCSX2's last half
		// second: what it draws a second at the console's pace, however fast the
		// run goes.
		const float shown = PerformanceMetrics::GetFPS();
		if (shown > 0.0f && PerformanceMetrics::IsInternalFPSValid())
		{
			s_pace.game_pictures += static_cast<double>(PerformanceMetrics::GetInternalFPS() / shown);
			s_pace.game_samples++;
		}
	}
	if (s_frames % kPaceEvery != 0 || s_frames == s_pace.start_frame)
		return;

	const double seconds = std::chrono::duration<double>(now - s_pace.start).count();
	const double rate = seconds > 0.0 ? static_cast<double>(s_frames - s_pace.start_frame) / seconds : 0.0;
	const double console = static_cast<double>(GetVerticalFrequency());
	const double pictures = s_pace.game_samples > 0 ? s_pace.game_pictures / s_pace.game_samples * console : -1.0;
	const NewCodeCounts counts = ReadNewCodeCounts();
	const double ee = InterpretedShare(counts.ee - s_pace.counts.ee, counts.ee_interpreted - s_pace.counts.ee_interpreted);
	const double iop = InterpretedShare(counts.iop - s_pace.counts.iop, counts.iop_interpreted - s_pace.counts.iop_interpreted);
	const double vu = InterpretedShare(counts.vu - s_pace.counts.vu, counts.vu_interpreted - s_pace.counts.vu_interpreted);
	std::fprintf(s_pace.file, "%u %.1f %.2f %.1f %.1f %.1f %.3f %.3f %.3f\n", s_frames,
		std::chrono::duration<double>(now - s_first_frame_time).count(), rate, s_pace.longest,
		static_cast<double>(s_pace.longest_shown), pictures, ee * 100.0, iop * 100.0, vu * 100.0);
	std::fflush(s_pace.file);

	s_pace.stretches++;
	if (rate < 0.99 * console)
		s_pace.behind++;
	if (s_pace.slowest_at == 0 || rate < s_pace.slowest)
	{
		s_pace.slowest = rate;
		s_pace.slowest_at = s_frames;
	}
	if (pictures >= 0.0 && (s_pace.fewest_pictures_at == 0 || pictures < s_pace.fewest_pictures))
	{
		s_pace.fewest_pictures = pictures;
		s_pace.fewest_pictures_at = s_frames;
	}
	if (s_pace.longest > s_pace.longest_all)
	{
		s_pace.longest_all = s_pace.longest;
		s_pace.longest_at = s_frames;
	}
	if (s_pace.longest_shown > s_pace.longest_shown_all)
	{
		s_pace.longest_shown_all = s_pace.longest_shown;
		s_pace.longest_shown_at = s_frames;
	}
	s_pace.start = now;
	s_pace.start_frame = s_frames;
	s_pace.longest = 0.0;
	s_pace.longest_shown = 0.0f;
	s_pace.game_pictures = 0.0;
	s_pace.game_samples = 0;
	s_pace.counts = counts;
}

#if defined(PS2N_GAME_MODULE)
// -compile-at: what the menu's Compile new code does (docs/adr/0082), at a
// frame, without the menu: the machine held between two frames until it has
// ended, as the menu holds it.
static void CompileAtFrame()
{
	InterruptFramePacing();
	namespace cam = ps2n::host::compile_at_menu;
	std::string why;
	if (!cam::Start(&why))
	{
		std::fprintf(stderr, "ps2n-host: frame %u: compiling at the menu could not begin: %s\n", s_frames, why.c_str());
		return;
	}
	cam::Status status;
	while ((status = cam::Poll()).stage == cam::Status::Stage::Running)
		std::this_thread::sleep_for(std::chrono::milliseconds(50));
	static constexpr const char* kEnded[] = {"not begun", "still running", "compiled, its modules in use", "nothing new to compile",
		"not compiled", "cancelled"};
	std::fprintf(stderr, "ps2n-host: frame %u: compiling at the menu: %s, in %.1f s%s%s\n", s_frames,
		kEnded[static_cast<int>(status.stage)], status.seconds, status.what.empty() ? "" : ": ", status.what.c_str());
	cam::Finish();
}
#endif

void ps2n::host::OnGuestFrame()
{
	s_frames++;
	const bool profiling = !s_options.profile_path.empty() || !s_options.sample_profile_path.empty();
	// The time played: the time the menu over the game was open left out.
	const auto now = std::chrono::steady_clock::now();
	s_latest_frame_time = now - s_menu_time;
	if (s_frame_pacing && s_frames >= s_options.pace_from)
		s_frame_pacing->Frame(s_frames, now);
	if (s_options.console_pace_from && s_frames == s_options.console_pace_from)
	{
		// From here on, the console's pace, as a window keeps it: PCSX2's
		// frame limiter. Its next wait is a whole frame from now, so the
		// interval that ends at the next frame is longer than the rest.
		VMManager::SetLimiterMode(LimiterModeType::Nominal);
		std::fprintf(stderr, "ps2n-host: frame %u: held to the console's pace from here on\n", s_frames);
	}
	s_last_frame_ns.store(std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count());
	if (s_frames == 1)
	{
		// From the first frame on: the machine exists now.
		s_first_frame_time = s_latest_frame_time;
	}
	if (profiling && s_frames == s_options.profile_from)
	{
		s_profile_start_time = s_latest_frame_time;
		ps2n::host::profile::Enable(true);
	}
	if (!s_options.marks.empty())
	{
		// Taken at every frame, so that the last frame's is at hand when the
		// run ends: the VU thread and the GS thread may be gone by then.
		s_latest_thread_seconds = ThreadSecondsAt(s_frames);
		if (s_frames == 1 || std::find(s_options.marks.begin(), s_options.marks.end(), s_frames) != s_options.marks.end())
		{
			s_frame_marks.emplace_back(s_frames, std::chrono::duration<double>(s_latest_frame_time - s_host_start).count());
			s_thread_marks.push_back(s_latest_thread_seconds);
		}
	}
	// A session being written down, or run again (-record, -input): before
	// this frame's input is taken in.
	ps2n::host::session::FrameStart(s_frames);
	DrainQueue();

	if (s_stop_requested || s_options.selftest)
		return;

	// Player 2's own keys, kept with the controls (host/menu.h): a controller
	// put into port 2 for them at the first frame (docs/adr/0064). Controllers
	// come later, as the core finds them (GiveControllers).
	if (s_options.window && s_frames == 1)
		ps2n::host::ConnectSecondControllerIfPlayed();

	// Esc in the window: the menu over the game, the machine held while it is
	// open (HoldForMenu).
	if (s_options.window && ps2n::host::menu::Requested() && !s_close_requested.load())
		HoldForMenu();

#if defined(PS2N_GAME_MODULE)
	// For checks: the modules in a folder put in the place of those in use at
	// a frame, as a game's folder compiling at the menu does (docs/adr/0082).
	if (s_options.swap_frame != 0 && s_frames == s_options.swap_frame)
	{
		InterruptFramePacing();
		if (SwapGameModules(s_options.swap_dir))
			std::fprintf(stderr, "ps2n-host: frame %u: the modules of compiled code in %s put in the place of those in use\n", s_frames,
				s_options.swap_dir.c_str());
		else
			std::fprintf(stderr, "ps2n-host: frame %u: the modules of compiled code in %s could not be put in place\n", s_frames,
				s_options.swap_dir.c_str());
	}
	if (std::find(s_options.compile_frames.begin(), s_options.compile_frames.end(), s_frames) != s_options.compile_frames.end())
		CompileAtFrame();
	// What was compiled beside the game since (docs/adr/0102).
	if (const unsigned did = ps2n::host::compile_beside::Frame(s_frames, s_latest_frame_time))
	{
		// (All of the EE's code met by then is compiled: the menu has that much
		// less to offer. What the compile that comes first brings is a part.)
		if (did & ps2n::host::compile_beside::kEndedWhole)
			ps2n::host::compile_at_menu::CompiledBeside(s_ee_taken);
		if (did & ps2n::host::compile_beside::kPut)
			s_new_code_put_beside = true;
	}
#endif

	// Scripted controller input: what the script has for the frames up to this
	// one. It changes here, between two frames, in every run alike.
	while (s_pad_next < s_pad_events.size() && s_pad_events[s_pad_next].frame <= s_frames)
	{
		const PadEvent& event = s_pad_events[s_pad_next++];
		Pad::SetControllerState(0, event.input, event.value);
	}

	// A session run again: a controller put into port 2 where the session had
	// one put in (docs/adr/0064), the controllers as the session had them from
	// this frame on, and the game rebooted where the session rebooted it
	// (HoldForMenu).
	while (const std::optional<u32> port = ps2n::host::session::ConnectAt(s_frames))
	{
		if (*port == 1)
			ConnectSecondController();
	}
	ps2n::host::session::ApplyInput(s_frames);
	if (ps2n::host::session::RebootAt(s_frames))
		VMManager::Reset(); // running: only marks the machine to be reset

	// What the vector units did during the frame (-vu-report), and the IOP
	// (-iop-report).
	ps2n::host::vureport::Frame(s_frames);
	ps2n::host::iopreport::Frame(s_frames);

	// Code met for the first time, interpreted: said over the picture. And the
	// pace a session in the window keeps, written down beside it.
	WatchNewCode();
	KeepPace();

	// Never run on with a provider other than the one that was asked for. The
	// VU report's watch stands in front of the VU interpreter when both are
	// asked for, and checks itself.
	const bool vuWatched = !s_options.vu_report_path.empty();
	if ((s_options.ee == EEProvider::Ps2n && Cpu != ps2n::ee::Provider()) || !ps2n::host::SyncTraceInstalled() ||
		!ps2n::host::vureport::Installed() || !ps2n::host::iopreport::Installed() ||
		(s_options.iop_ps2n && ps2n::host::iopreport::Under(ps2n::host::SyncTraceUnder(psxCpu)) != ps2n::iop::Provider()) ||
		(!vuWatched && (s_options.vu_ps2n & 1) && CpuVU0 != ps2n::vu::Interpreter(0)) ||
		(!vuWatched && (s_options.vu_ps2n & 2) && CpuVU1 != ps2n::vu::Interpreter(1)))
		s_provider_replaced = true;

	// PS2Native's VU interpreter stops a VU where it meets what it does not
	// carry out yet; the run stops with it.
	if (((s_options.vu_ps2n & 1) && ps2n::vu::Unsupported(0)) || ((s_options.vu_ps2n & 2) && ps2n::vu::Unsupported(1)))
		s_vu_unsupported = true;

	// So does PS2Native's IOP provider.
	if (s_options.iop_ps2n && ps2n::iop::Unsupported())
		s_iop_unsupported = true;

	// A run that has parted from the one it is compared with has nothing more to
	// show.
	const bool parted = s_options.ee == EEProvider::Ps2n && ps2n::ee::GetTraceMismatch() != nullptr;

	// After the marker the machine may be asked to run a few frames more, so
	// that what the program drew last has reached the display.
	bool marker = s_marker_seen.load();
	if (marker && s_frames_since_marker < s_options.settle_frames)
	{
		s_frames_since_marker++;
		marker = false;
	}

	// A check asked for the picture on display (window-check.ps1).
	if (const u32 shot = s_shot_requested.exchange(0))
		WriteShot(shot);

	// How far the run has got, for what waits on it (a game's folder counting,
	// wizard/remake_main.cpp).
	// -stop-file: the run ends here, as at its frame limit, once the file is
	// there (a game's opening the wizard runs, skipped: docs/adr/0080). Looked
	// for where the progress is said.
	bool stop_asked = false;
	if (s_options.progress && s_frames % 60 == 0)
	{
		if (s_options.met)
		{
			// How much code the run has met so far, each piece once: what of the EE's,
			// the vector units' and the IOP's code it recorded for the next compile.
			// It stops growing where the run meets nothing new.
			u64 met = 0;
			if (s_options.ee == EEProvider::Ps2n)
				met += ps2n::ee::GetStats().new_code;
			for (int vu = 0; vu < 2; vu++)
			{
				// (Counted beside the plans: PCSX2's VU thread may be making one.)
				if (s_options.vu_ps2n & (1u << vu))
					met += ps2n::vu::PlansMade(vu);
			}
			if (s_options.iop_ps2n)
				met += ps2n::iop::GetStats().shapes;
			std::fprintf(stderr, "ps2n-host: frame %u of %u; code met %llu\n", s_frames, s_options.max_frames, static_cast<unsigned long long>(met));
		}
		else
		{
			std::fprintf(stderr, "ps2n-host: frame %u of %u\n", s_frames, s_options.max_frames);
		}
		std::fflush(stderr);
		if (!s_options.stop_path.empty() && FileSystem::FileExists(s_options.stop_path.c_str()))
		{
			std::fputs("ps2n-host: the stop file is there: the run ends here\n", stderr);
			stop_asked = true;
		}
	}

	// 0 frames: no limit (someone is playing in a window).
	const bool frames_done = stop_asked || (s_options.max_frames != 0 && s_frames >= s_options.max_frames);

	if (s_provider_replaced || s_vu_unsupported || s_iop_unsupported || parted || marker || s_time_limit_passed.load() || frames_done ||
		s_close_requested.load())
	{
		if (profiling)
			ps2n::host::profile::Enable(false);
		CaptureFrame();
		CaptureSound();
		s_stop_requested = true;
		VMManager::SetState(VMState::Stopping);
	}
	else if (s_options.frame_every != 0 && s_frames % s_options.frame_every == 0)
	{
		CaptureFrame(true);
		CaptureSound(true);
	}
}

void ps2n::host::RunOnCPUThread(std::function<void()> function, bool block)
{
	if (std::this_thread::get_id() == s_cpu_thread_id)
	{
		function();
		return;
	}

	if (!block)
	{
		std::lock_guard lock(s_queue_mutex);
		s_queue.push_back(std::move(function));
		return;
	}

	std::mutex done_mutex;
	std::condition_variable done_cv;
	bool done = false;
	{
		std::lock_guard lock(s_queue_mutex);
		s_queue.push_back([&]() {
			function();
			std::lock_guard done_lock(done_mutex);
			done = true;
			done_cv.notify_one();
		});
	}
	std::unique_lock done_lock(done_mutex);
	done_cv.wait(done_lock, [&done]() { return done; });
}

#if defined(PS2N_GAME_MODULE)
// Puts the lists of a module just loaded after those of the modules loaded
// before it into `lists`. False, with what went wrong on stderr, when it was
// not built for this host.
static bool TakeGameModule(ps2n::GameModuleEntry entry, const std::string& shown, ModuleLists* lists)
{
	ps2n::GameModuleImages images{};
	entry(&images);
	if (images.version != ps2n::kGameModuleVersion)
	{
		std::fprintf(stderr, "ps2n-host: %s was built for another host (version %u, this host's %u)\n", shown.c_str(),
			images.version, ps2n::kGameModuleVersion);
		return false;
	}
	lists->ee.insert(lists->ee.end(), images.ee, images.ee + images.ee_count);
	lists->vu.insert(lists->vu.end(), images.vu, images.vu + images.vu_count);
	lists->iop.insert(lists->iop.end(), images.iop, images.iop + images.iop_count);
	return true;
}

// The modules' lists put together, each ending with a null entry, where the
// runtime looks for compiled code.
static void PublishGameModules(ModuleLists* lists)
{
	ps2n_image_count = lists->ee.size();
	ps2n_vu_image_count = lists->vu.size();
	ps2n_iop_image_count = lists->iop.size();
	lists->ee.push_back(nullptr);
	lists->vu.push_back(nullptr);
	lists->iop.push_back(nullptr);
	ps2n_images = lists->ee.data();
	ps2n_vu_images = lists->vu.data();
	ps2n_iop_images = lists->iop.data();
}

// What puts the lists of a module compiled beside the game (docs/adr/0102) in
// use beside those there are, called on the CPU thread between two frames,
// whatever PCSX2's VU thread does: the EE's and the IOP's code and VU0's micro
// code are the CPU thread's, and VU1's micro code is taken by the thread that
// carries VU1 out, where a run of it next begins (vu::AddImages). `whole`: its
// EE code is all of what was met, and not blocks of it compiled by themselves.
static ps2n::host::compile_beside::Loaded PutMoreInUse(std::shared_ptr<ModuleLists> lists, bool whole)
{
	ps2n::host::compile_beside::Loaded loaded;
	loaded.put = [lists, whole]() {
		using Clock = std::chrono::steady_clock;
		const auto since = [](Clock::time_point* from) {
			const Clock::time_point now = Clock::now();
			const double ms = std::chrono::duration<double, std::milli>(now - *from).count();
			*from = now;
			return ms;
		};
		Clock::time_point at = Clock::now();
		if (s_options.ee == EEProvider::Ps2n)
			ps2n::ee::AddImages(lists->ee.data(), lists->ee.size(), !whole);
		const double ee = since(&at);
		if (s_options.vu_ps2n)
			ps2n::vu::AddImages(lists->vu.data(), lists->vu.size());
		const double vu = since(&at);
		if (s_options.iop_ps2n)
			ps2n::iop::AddImages(lists->iop.data(), lists->iop.size());
		const double iop = since(&at);
		// (What of the CPU thread's time it took, by its parts.)
		std::fprintf(stderr,
			"ps2n-host: frame %u: putting a module in use: the EE's images %.2f ms, the micro code's %.2f, the IOP's %.2f\n", s_frames, ee, vu,
			iop);
	};
	return loaded;
}

// The lists of modules just loaded while the machine runs, put in the place of
// those in use (SwapGameModules): each provider given its list, as when the
// machine was set up, and the EE's putting in use, in the place of each image
// it had in use, that image as compiled again. CPU thread, between two frames,
// with VU1's thread, where it has one, done with what it was given.
static void PutModulesInPlace(ModuleLists* lists)
{
	PublishGameModules(lists);
	if (s_options.ee == EEProvider::Ps2n)
	{
		bool found = false;
		lists->ee_chosen = ChooseEeImages(ps2n_images, ps2n_image_count, &found);
		ps2n::ee::SetImages(lists->ee_chosen.data(), lists->ee_chosen.size());
		ps2n::ee::ReplaceImagesInUse();
		// (They were compiled from all the run met: none of it is left for a
		// compile beside the game to be given, docs/adr/0102.)
		static_cast<void>(ps2n::ee::overlays::TakeNew());
	}
	ps2n::vu::SetImages(ps2n_vu_images, ps2n_vu_image_count);
	if (s_options.iop_ps2n)
		ps2n::iop::SetImages(ps2n_iop_images, ps2n_iop_image_count);
	s_new_code_counts_anew = true;
}
#endif

#if defined(PS2N_GAME_MODULE)
// -modules and -module-counts, taken from the command line before the rest of
// it is read: the modules are loaded first.
static std::string s_modules_dir;
static std::string s_module_counts_dir;

// Takes -modules <dir> and -module-counts <dir> out of `args` (the program's
// name first). False, with why on stderr, when one has no folder after it.
static bool TakeModuleOptions(std::vector<std::string>* args)
{
	for (size_t i = 1; i < args->size();)
	{
		const std::string& option = (*args)[i];
		std::string* dir = option == "-modules" ? &s_modules_dir : option == "-module-counts" ? &s_module_counts_dir : nullptr;
		if (!dir)
		{
			i++;
			continue;
		}
		if (i + 1 >= args->size())
		{
			std::fprintf(stderr, "ps2n-host: %s takes a folder\n", option.c_str());
			return false;
		}
		*dir = (*args)[i + 1];
		args->erase(args->begin() + static_cast<std::ptrdiff_t>(i), args->begin() + static_cast<std::ptrdiff_t>(i) + 2);
	}
	return true;
}

// What a module made to count what of its code runs gives the host when the
// run is over (runtime/module_counts.cpp, docs/adr/0045): what it counted, as
// LLVM's raw profile, a piece at a time, which the host writes to
// <-module-counts>/<module>.profraw. A module that does not count gives
// nothing. False when one that counts could not be written.
using ModuleCountsPut = void (*)(void* context, const void* data, size_t size);
using ModuleCountsWrite = int (*)(ModuleCountsPut put, void* context);
static bool WriteModuleCounts(const std::string& module, ModuleCountsWrite write)
{
	if (!write)
		return true;
	std::vector<char> profile;
	const ModuleCountsPut put = [](void* context, const void* data, size_t size) {
		std::vector<char>& to = *static_cast<std::vector<char>*>(context);
		const size_t at = to.size();
		to.resize(at + size);
		if (data)
			std::memcpy(to.data() + at, data, size);
	};
	const std::string path = Path::Combine(s_module_counts_dir, std::string(Path::GetFileTitle(module)) + ".profraw");
	if (write(put, &profile) != 0 || !FileSystem::WriteBinaryFile(path.c_str(), profile.data(), profile.size()))
	{
		std::fprintf(stderr, "ps2n-host: cannot write what %s counted to %s\n", module.c_str(), path.c_str());
		return false;
	}
	std::fprintf(stderr, "ps2n-host: what %s counted: %s (%zu bytes)\n", module.c_str(), path.c_str(), profile.size());
	return true;
}
#endif

#ifdef _WIN32

#if defined(PS2N_GAME_MODULE)
// The modules of compiled code, as loaded, with their files.
static std::vector<std::pair<HMODULE, std::string>> s_game_modules;

// When the run is over, what the modules made to count counted (-module-counts).
static bool WriteGameModuleCounts()
{
	if (s_module_counts_dir.empty())
		return true;
	if (!FileSystem::CreateDirectoryPath(s_module_counts_dir.c_str(), true))
	{
		std::fprintf(stderr, "ps2n-host: cannot make %s\n", s_module_counts_dir.c_str());
		return false;
	}
	bool written = true;
	for (const auto& [module, file] : s_game_modules)
		written &= WriteModuleCounts(file, reinterpret_cast<ModuleCountsWrite>(GetProcAddress(module, "ps2n_module_counts_write")));
	return written;
}

// Loads the modules of compiled code beside the host's executable, or from
// -modules, and puts their lists together. False, with what went wrong on
// stderr, when one is missing or was not built for this host.
static bool LoadGameModules()
{
	std::wstring directory(MAX_PATH, L'\0');
	for (;;)
	{
		const DWORD length = GetModuleFileNameW(nullptr, directory.data(), static_cast<DWORD>(directory.size()));
		if (length == 0)
		{
			std::fprintf(stderr, "ps2n-host: cannot find its own executable (error %lu)\n", GetLastError());
			return false;
		}
		if (length < directory.size())
		{
			directory.resize(length);
			break;
		}
		directory.resize(directory.size() * 2);
	}
	directory.erase(directory.find_last_of(L"\\/") + 1);
	if (!s_modules_dir.empty())
	{
		directory = StringUtil::UTF8StringToWideString(Path::Canonicalize(
			Path::IsAbsolute(s_modules_dir) ? s_modules_dir : Path::Combine(FileSystem::GetWorkingDirectory(), s_modules_dir)));
		directory += L'\\';
	}

	for (const wchar_t* file : ps2n::kGameModuleFiles)
	{
		const std::wstring path = directory + file;
		const std::string shown = StringUtil::WideStringToUTF8String(path);
		const HMODULE module = LoadLibraryExW(path.c_str(), nullptr,
			LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
		if (!module)
		{
			std::fprintf(stderr, "ps2n-host: cannot load the module of compiled code %s (error %lu)\n", shown.c_str(),
				GetLastError());
			return false;
		}
		const auto entry = reinterpret_cast<ps2n::GameModuleEntry>(GetProcAddress(module, ps2n::kGameModuleEntry));
		if (!entry)
		{
			std::fprintf(stderr, "ps2n-host: %s is not a module of compiled code: it has no %s\n", shown.c_str(),
				ps2n::kGameModuleEntry);
			return false;
		}
		if (!TakeGameModule(entry, shown, &s_module_lists))
			return false;
		s_game_modules.emplace_back(module, StringUtil::WideStringToUTF8String(file));
	}
	PublishGameModules(&s_module_lists);
	return true;
}

// The handles of the modules loaded while the machine runs (SwapGameModules).
static std::vector<HMODULE> s_swapped_modules;
// (Read on the threads that load what is compiled beside the game too, LoadMoreModule.)
static std::mutex s_swapped_mutex;

// The modules of compiled code in `directory`, loaded while the machine runs
// and put in the place of those in use (PutModulesInPlace): a game's folder
// compiling at the menu (docs/adr/0082), or -swap-modules. Those in use before
// stay loaded. False, with why on stderr, when one cannot be loaded, is one
// loaded already, or was not built for this host: then nothing in use has
// changed. CPU thread, between two frames.
static bool SwapGameModules(const std::string& directory)
{
	// VU1's thread done with what it was given: what the vector units' provider
	// holds is then the CPU thread's to change.
	if (THREAD_VU1)
		vu1Thread.WaitVU();

	// A file that is not a module Windows can load is said so here, on stderr
	// and in the menu, never in a box of Windows' own over the game.
	struct QuietErrors
	{
		DWORD before = 0;
		QuietErrors() { SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &before); }
		~QuietErrors() { SetThreadErrorMode(before, nullptr); }
	} quiet;

	ModuleLists lists;
	std::vector<HMODULE> loaded;
	for (const wchar_t* file : ps2n::kGameModuleFiles)
	{
		const std::wstring path = StringUtil::UTF8StringToWideString(Path::Combine(directory, StringUtil::WideStringToUTF8String(file)));
		const std::string shown = StringUtil::WideStringToUTF8String(path);
		const HMODULE module = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
		if (!module)
		{
			std::fprintf(stderr, "ps2n-host: cannot load the module of compiled code %s (error %lu)\n", shown.c_str(), GetLastError());
			return false;
		}
		// Windows may answer with a module it has loaded already, of the same
		// name: that is not the one asked for.
		const auto same = [module](HMODULE other) { return other == module; };
		if (std::any_of(s_game_modules.begin(), s_game_modules.end(), [module](const auto& m) { return m.first == module; }) ||
			std::any_of(s_swapped_modules.begin(), s_swapped_modules.end(), same) || std::any_of(loaded.begin(), loaded.end(), same))
		{
			std::fprintf(stderr, "ps2n-host: %s came as a module loaded already, not as one of its own\n", shown.c_str());
			return false;
		}
		loaded.push_back(module);
		const auto entry = reinterpret_cast<ps2n::GameModuleEntry>(GetProcAddress(module, ps2n::kGameModuleEntry));
		if (!entry)
		{
			std::fprintf(stderr, "ps2n-host: %s is not a module of compiled code: it has no %s\n", shown.c_str(), ps2n::kGameModuleEntry);
			return false;
		}
		if (!TakeGameModule(entry, shown, &lists))
			return false;
	}
	{
		std::lock_guard lock(s_swapped_mutex);
		s_swapped_modules.insert(s_swapped_modules.end(), loaded.begin(), loaded.end());
	}
	PutModulesInPlace(&s_swapped_lists.emplace_back(std::move(lists)));
	return true;
}

// The module compiled beside the game at `path`, loaded on the thread that
// waited for its compile while the game goes on, and read once whole, so that
// the game does not wait for a page of it. It stays loaded until the program
// ends. Given back: what puts it in use (PutMoreInUse); nothing, with why, where
// it cannot be loaded or was not built for this host.
static ps2n::host::compile_beside::Loaded LoadMoreModule(const std::string& path, bool whole, std::string* why)
{
	// (One at a time: each of the two compiles beside the game loads its own on a
	// thread of its own.)
	static std::mutex s_more_mutex;
	std::lock_guard more_lock(s_more_mutex);
	DWORD before = 0;
	SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &before);
	const HMODULE module = LoadLibraryExW(
		StringUtil::UTF8StringToWideString(path).c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
	const DWORD error = GetLastError();
	SetThreadErrorMode(before, nullptr);
	if (!module)
	{
		*why = fmt::format("{} cannot be loaded (error {})", path, error);
		return {};
	}
	// Windows may answer with a module it has loaded already, of the same name,
	// and every compile's are named alike: that is not the one asked for, and
	// its code would be taken for in use where none of it is. (Those loaded so,
	// under s_more_mutex; those put in place of the ones in use, which the CPU
	// thread may add to meanwhile, under s_swapped_mutex; the game's own do
	// not change while it runs.)
	static std::vector<HMODULE> s_more_modules;
	const auto same = [module](HMODULE other) { return other == module; };
	bool swapped;
	{
		std::lock_guard lock(s_swapped_mutex);
		swapped = std::any_of(s_swapped_modules.begin(), s_swapped_modules.end(), same);
	}
	if (std::any_of(s_game_modules.begin(), s_game_modules.end(), [module](const auto& m) { return m.first == module; }) ||
		swapped || std::any_of(s_more_modules.begin(), s_more_modules.end(), same))
	{
		*why = path + " came as a module loaded already, not as one of its own";
		FreeLibrary(module);
		return {};
	}
	const auto entry = reinterpret_cast<ps2n::GameModuleEntry>(GetProcAddress(module, ps2n::kGameModuleEntry));
	auto lists = std::make_shared<ModuleLists>();
	if (!entry || !TakeGameModule(entry, path, lists.get()))
	{
		*why = path + " is not a module for this host";
		FreeLibrary(module);
		return {};
	}
	const u8* at = reinterpret_cast<const u8*>(module);
	MEMORY_BASIC_INFORMATION region;
	while (VirtualQuery(at, &region, sizeof(region)) && region.AllocationBase == module)
	{
		if (region.State == MEM_COMMIT && !(region.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
		{
			for (size_t i = 0; i < region.RegionSize; i += 4096)
				static_cast<void>(*const_cast<const volatile u8*>(at + i));
		}
		at += region.RegionSize;
	}
	s_more_modules.push_back(module);
	return PutMoreInUse(std::move(lists), whole);
}
#endif

// File names are only handled correctly on Windows when they arrive as UTF-16.
int wmain(int argc, wchar_t** argv)
{
	std::vector<std::string> u8_args;
	u8_args.reserve(static_cast<size_t>(argc));
	for (int i = 0; i < argc; i++)
		u8_args.push_back(StringUtil::WideStringToUTF8String(argv[i]));

	// A disc image's files (host/disc.h): no module of compiled code, which the
	// wizard's folder has none of, and no machine.
	if (const std::optional<int> code = ps2n::host::disc::Run(u8_args))
		return *code;

#if defined(PS2N_GAME_MODULE)
	if (!TakeModuleOptions(&u8_args) || !LoadGameModules())
		return EXIT_ERROR;
#endif

	std::vector<char*> u8_argptrs;
	u8_argptrs.reserve(u8_args.size() + 1);
	for (std::string& arg : u8_args)
		u8_argptrs.push_back(arg.data());
	u8_argptrs.push_back(nullptr);

	const int code = Run(static_cast<int>(u8_args.size()), u8_argptrs.data());
#if defined(PS2N_GAME_MODULE)
	if (!WriteGameModuleCounts())
		return EXIT_ERROR;
#endif
	return code;
}

#else

#if defined(PS2N_GAME_MODULE)
// The modules of compiled code, as loaded, with their files.
static std::vector<std::pair<void*, std::string>> s_game_modules;

// When the run is over, what the modules made to count counted (-module-counts).
static bool WriteGameModuleCounts()
{
	if (s_module_counts_dir.empty())
		return true;
	if (!FileSystem::CreateDirectoryPath(s_module_counts_dir.c_str(), true))
	{
		std::fprintf(stderr, "ps2n-host: cannot make %s\n", s_module_counts_dir.c_str());
		return false;
	}
	bool written = true;
	for (const auto& [module, file] : s_game_modules)
		written &= WriteModuleCounts(file, reinterpret_cast<ModuleCountsWrite>(dlsym(module, "ps2n_module_counts_write")));
	return written;
}

// Loads the modules of compiled code beside the host's executable, or from
// -modules, and puts their lists together, as on Windows. Each is bound whole
// when it is loaded (RTLD_NOW), so that no import is looked up while compiled
// code runs.
static bool LoadGameModules()
{
	std::string directory = std::string(Path::GetDirectory(FileSystem::GetProgramPath()));
	if (directory.empty())
	{
		std::fputs("ps2n-host: cannot find its own executable\n", stderr);
		return false;
	}
	if (!s_modules_dir.empty())
	{
		directory = Path::Canonicalize(
			Path::IsAbsolute(s_modules_dir) ? s_modules_dir : Path::Combine(FileSystem::GetWorkingDirectory(), s_modules_dir));
	}
	for (const char* file : ps2n::kGameModuleFiles)
	{
		const std::string path = Path::Combine(directory, file);
		void* module = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
		if (!module)
		{
			std::fprintf(stderr, "ps2n-host: cannot load the module of compiled code %s (%s)\n", path.c_str(), dlerror());
			return false;
		}
		const auto entry = reinterpret_cast<ps2n::GameModuleEntry>(dlsym(module, ps2n::kGameModuleEntry));
		if (!entry)
		{
			std::fprintf(stderr, "ps2n-host: %s is not a module of compiled code: it has no %s\n", path.c_str(),
				ps2n::kGameModuleEntry);
			return false;
		}
		if (!TakeGameModule(entry, path, &s_module_lists))
			return false;
		s_game_modules.emplace_back(module, file);
	}
	PublishGameModules(&s_module_lists);
	return true;
}

// The handles of the modules loaded while the machine runs (SwapGameModules).
static std::vector<void*> s_swapped_modules;
// (Read on the threads that load what is compiled beside the game too, LoadMoreModule.)
static std::mutex s_swapped_mutex;

// The modules of compiled code in `directory`, loaded while the machine runs
// and put in the place of those in use, as on Windows. Each is bound whole when
// it is loaded (RTLD_NOW), as those loaded at the start are.
static bool SwapGameModules(const std::string& directory)
{
	// VU1's thread done with what it was given: what the vector units' provider
	// holds is then the CPU thread's to change.
	if (THREAD_VU1)
		vu1Thread.WaitVU();

	ModuleLists lists;
	std::vector<void*> loaded;
	for (const char* file : ps2n::kGameModuleFiles)
	{
		const std::string path = Path::Combine(directory, file);
		void* module = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
		if (!module)
		{
			std::fprintf(stderr, "ps2n-host: cannot load the module of compiled code %s (%s)\n", path.c_str(), dlerror());
			return false;
		}
		// The loader may answer with an object it has loaded already: that is
		// not the one asked for.
		const auto same = [module](void* other) { return other == module; };
		if (std::any_of(s_game_modules.begin(), s_game_modules.end(), [module](const auto& m) { return m.first == module; }) ||
			std::any_of(s_swapped_modules.begin(), s_swapped_modules.end(), same) || std::any_of(loaded.begin(), loaded.end(), same))
		{
			std::fprintf(stderr, "ps2n-host: %s came as a module loaded already, not as one of its own\n", path.c_str());
			return false;
		}
		loaded.push_back(module);
		const auto entry = reinterpret_cast<ps2n::GameModuleEntry>(dlsym(module, ps2n::kGameModuleEntry));
		if (!entry)
		{
			std::fprintf(stderr, "ps2n-host: %s is not a module of compiled code: it has no %s\n", path.c_str(), ps2n::kGameModuleEntry);
			return false;
		}
		if (!TakeGameModule(entry, path, &lists))
			return false;
	}
	{
		std::lock_guard lock(s_swapped_mutex);
		s_swapped_modules.insert(s_swapped_modules.end(), loaded.begin(), loaded.end());
	}
	PutModulesInPlace(&s_swapped_lists.emplace_back(std::move(lists)));
	return true;
}

// The module compiled beside the game at `path`, as on Windows. Bound whole when
// it is loaded (RTLD_NOW), as the others are.
static ps2n::host::compile_beside::Loaded LoadMoreModule(const std::string& path, bool whole, std::string* why)
{
	// (One at a time: each of the two compiles beside the game loads its own on a
	// thread of its own.)
	static std::mutex s_more_mutex;
	std::lock_guard more_lock(s_more_mutex);
	void* const module = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
	if (!module)
	{
		*why = fmt::format("{} cannot be loaded ({})", path, dlerror());
		return {};
	}
	// (As on Windows: one loaded already, answered for the one asked for.)
	static std::vector<void*> s_more_modules;
	const auto same = [module](void* other) { return other == module; };
	bool swapped;
	{
		std::lock_guard lock(s_swapped_mutex);
		swapped = std::any_of(s_swapped_modules.begin(), s_swapped_modules.end(), same);
	}
	if (std::any_of(s_game_modules.begin(), s_game_modules.end(), [module](const auto& m) { return m.first == module; }) ||
		swapped || std::any_of(s_more_modules.begin(), s_more_modules.end(), same))
	{
		*why = path + " came as a module loaded already, not as one of its own";
		dlclose(module);
		return {};
	}
	const auto entry = reinterpret_cast<ps2n::GameModuleEntry>(dlsym(module, ps2n::kGameModuleEntry));
	auto lists = std::make_shared<ModuleLists>();
	if (!entry || !TakeGameModule(entry, path, lists.get()))
	{
		*why = path + " is not a module for this host";
		dlclose(module);
		return {};
	}
	s_more_modules.push_back(module);
	return PutMoreInUse(std::move(lists), whole);
}
#endif

int main(int argc, char* argv[])
{
	// A disc image's files (host/disc.h): no module of compiled code, which the
	// wizard's folder has none of, and no machine.
	if (const std::optional<int> code = ps2n::host::disc::Run(std::vector<std::string>(argv, argv + argc)))
		return *code;

#if defined(PS2N_GAME_MODULE)
	std::vector<std::string> args(argv, argv + argc);
	if (!TakeModuleOptions(&args) || !LoadGameModules())
		return EXIT_ERROR;
	std::vector<char*> argptrs;
	argptrs.reserve(args.size() + 1);
	for (std::string& arg : args)
		argptrs.push_back(arg.data());
	argptrs.push_back(nullptr);
	const int code = Run(static_cast<int>(args.size()), argptrs.data());
	if (!WriteGameModuleCounts())
		return EXIT_ERROR;
	return code;
#else
	return Run(argc, argv);
#endif
}

#endif
