// SPDX-License-Identifier: GPL-3.0-or-later

#include "compile_beside.h"

#include "beside_plan.h"
#include "child_process.h"

#include "common/FileSystem.h"
#include "common/Path.h"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#include "common/RedtapeWindows.h"
#else
#include <fstream>
#include <pthread.h>
#include <sched.h>
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace ps2n::host::compile_beside
{
	namespace
	{
		using Clock = std::chrono::steady_clock;

#ifdef _WIN32
		constexpr const char* kRemake = "ps2n-remake.exe";
#else
		constexpr const char* kRemake = "ps2n-remake";
#endif

		Runner s_runner;
		bool s_set = false;
		BesidePlan s_plan;
		std::vector<uint32_t> s_processors; // those a compile is kept to
		Report s_report;

		// One compile: what the CPU thread hands to the other thread, and what
		// that gives back. One at a time.
		struct Job
		{
			Taken taken;
			std::string folder; // work/more-<time>-<number>
		};
		struct Result
		{
			bool compiled = false; // every module it made is loaded
			std::string why;
			bool stopped = false;
		};
		// The modules loaded so far of the job under way, each as what puts it in
		// use, with its file's size: the CPU thread takes them between two frames,
		// as they come.
		struct Ready
		{
			std::function<void()> put;
			uint64_t bytes = 0;
			bool micro = false; // it brings micro code of VU1's
			QuietTurn turn;
		};
		std::mutex s_ready_mutex;
		std::vector<Ready> s_ready;
		// Those taken from s_ready and not put in use yet. CPU thread.
		std::vector<Ready> s_pending;
		// A reading said that a compile is to begin, and the code is not taken
		// yet: the parts interpreters carried out at that reading. CPU thread.
		bool s_due = false;
		QuietTurn s_due_turn;
		double s_due_parts[3] = {};
		std::atomic<bool> s_any_ready{false};
		std::mutex s_mutex;
		std::condition_variable s_wake;
		std::optional<Job> s_job;
		bool s_quit = false;
		std::thread s_thread;
		std::atomic<bool> s_stop{false}; // the one under way is to be stopped
		std::atomic<bool> s_done{false}; // s_result is there for the CPU thread
		Result s_result;

		// What gives back to the runtime what the one under way was made from
		// (Taken::back). CPU thread.
		std::function<void()> s_back;
		void GiveBack()
		{
			if (s_back)
			{
				s_back();
				s_report.given_back++;
			}
			s_back = nullptr;
		}

		// Of the one under way, for the report. CPU thread.
		uint32_t s_number = 0;
		Clock::time_point s_began;
		size_t s_pieces[3] = {};
		uint32_t s_put = 0; // modules of it put in use

		double MillisecondsSince(Clock::time_point then)
		{
			return std::chrono::duration<double, std::milli>(Clock::now() - then).count();
		}

		// The computer's logical processors, as the system describes them.
		std::vector<LogicalProcessor> Processors()
		{
			std::vector<LogicalProcessor> all;
#ifdef _WIN32
			ULONG length = 0;
			GetSystemCpuSetInformation(nullptr, 0, &length, GetCurrentProcess(), 0);
			std::vector<uint8_t> buffer(length);
			if (length == 0 ||
				!GetSystemCpuSetInformation(reinterpret_cast<PSYSTEM_CPU_SET_INFORMATION>(buffer.data()), length, &length, GetCurrentProcess(), 0))
				return all;
			for (ULONG offset = 0; offset + sizeof(SYSTEM_CPU_SET_INFORMATION) <= length;)
			{
				const auto* const info = reinterpret_cast<const SYSTEM_CPU_SET_INFORMATION*>(buffer.data() + offset);
				if (info->Size == 0)
					break;
				// (The first group's: a mask of processors is of one group.)
				if (info->Type == CpuSetInformation && info->CpuSet.Group == 0)
					all.push_back({info->CpuSet.LogicalProcessorIndex, info->CpuSet.CoreIndex, info->CpuSet.EfficiencyClass});
				offset += info->Size;
			}
			// Those this process may run on.
			DWORD_PTR mine = 0, system = 0;
			if (GetProcessAffinityMask(GetCurrentProcess(), &mine, &system) && mine)
				std::erase_if(all, [mine](const LogicalProcessor& p) { return p.number >= 64 || !((static_cast<uint64_t>(mine) >> p.number) & 1); });
#else
			cpu_set_t mine;
			CPU_ZERO(&mine);
			if (sched_getaffinity(0, sizeof(mine), &mine) != 0)
				return all;
			// Intel's processors of two kinds of core say which are the slower.
			std::vector<bool> slow(CPU_SETSIZE, false);
			{
				std::ifstream file("/sys/devices/cpu_atom/cpus");
				for (std::string part; std::getline(file, part, ',');)
				{
					unsigned first = 0, last = 0;
					const int n = std::sscanf(part.c_str(), "%u-%u", &first, &last);
					if (n < 1)
						continue;
					for (unsigned i = first; i <= (n == 2 ? last : first) && i < slow.size(); i++)
						slow[i] = true;
				}
			}
			for (uint32_t i = 0; i < CPU_SETSIZE; i++)
			{
				if (!CPU_ISSET(i, &mine))
					continue;
				const std::string topology = "/sys/devices/system/cpu/cpu" + std::to_string(i) + "/topology/";
				uint32_t core = i, package = 0;
				std::ifstream(topology + "core_id") >> core;
				std::ifstream(topology + "physical_package_id") >> package;
				all.push_back({i, package * 4096 + core, slow[i] ? 0u : 1u});
			}
#endif
			return all;
		}

		// This thread out of the way of the game's: it writes files, waits for the
		// compile and loads what it made.
		void StepBack()
		{
#ifdef _WIN32
			SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
#else
			sched_param none = {};
			pthread_setschedparam(pthread_self(), SCHED_BATCH, &none);
#endif
		}

		// The job carried out: what was taken written down, compiled by the game's
		// folder's compile, the module it made loaded.
		Result Carry(const Job& job)
		{
			Result result;
			const auto failed = [&](std::string why) {
				result.why = std::move(why);
				return result;
			};
			const std::string record = Path::Combine(job.folder, "record");
			if (!FileSystem::CreateDirectoryPath(record.c_str(), true) || !job.taken.write(record))
				return failed("what was met could not be written down in " + record);

			std::string processors;
			for (const uint32_t p : s_processors)
				processors += (processors.empty() ? "" : ",") + std::to_string(p);
			ChildProcess process;
			std::string error;
			const std::string program = Path::Combine(s_runner.folder, kRemake);
			if (!process.Start(program, {"--more", s_runner.folder, job.folder, "--processors", processors}, s_runner.folder, &error))
				return failed(program + ": " + error);

			// Each module as soon as it is said: loaded here, then the CPU thread's
			// to put in use, while the rest compiles.
			std::string why;
			uint32_t loaded = 0;
			bool unloaded = false;
			const auto take = [&](const std::vector<std::string>& lines) {
				for (const std::string& line : lines)
				{
					if (line.starts_with("ready "))
					{
						const std::string module = line.substr(6);
						Loaded made = s_runner.load(module, &why);
						if (!made.put)
						{
							unloaded = true;
							continue;
						}
						loaded++;
						const s64 size = FileSystem::GetPathFileSize(module.c_str());
						std::lock_guard lock(s_ready_mutex);
						s_ready.push_back({std::move(made.put), size > 0 ? static_cast<uint64_t>(size) : 0, made.micro, {}});
						s_any_ready.store(true, std::memory_order_release);
					}
					else if (line.starts_with("failed "))
						why = line.substr(7);
				}
			};
			const Clock::time_point began = Clock::now();
			while (process.Running())
			{
				take(process.ReadLines());
				if (s_stop.load())
				{
					process.Kill();
					result.stopped = true;
					return result;
				}
				if (Clock::now() - began > BesidePlan::kLongest)
				{
					process.Kill();
					return failed("the compile had not ended after an hour, and was stopped");
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(20));
			}
			take(process.ReadLines());
			if (process.ExitCode() != 0 || unloaded || !loaded)
				return failed(why.empty() ? "the compile ended with " + std::to_string(process.ExitCode()) : why);
			result.compiled = true;
			return result;
		}

		void Work()
		{
			StepBack();
			for (;;)
			{
				Job job;
				{
					std::unique_lock lock(s_mutex);
					s_wake.wait(lock, [] { return s_quit || s_job; });
					if (s_quit)
						return;
					job = std::move(*s_job);
					s_job.reset();
				}
				// (Its folder stays: a module of it may be loaded.)
				s_result = Carry(job);
				s_done.store(true, std::memory_order_release);
				s_done.notify_all();
			}
		}

		std::string Now()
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
			return name;
		}
	} // namespace

	bool Set(Runner runner)
	{
		s_runner = std::move(runner);
		s_set = false;
		if (s_runner.folder.empty() || !s_runner.take || !s_runner.load ||
			!FileSystem::FileExists(Path::Combine(s_runner.folder, kRemake).c_str()) ||
			!FileSystem::FileExists(Path::Combine(s_runner.folder, "make.txt").c_str()) ||
			!FileSystem::DirectoryExists(Path::Combine(s_runner.folder, "toolchain").c_str()))
			return false;
		s_processors = ProcessorsBeside(Processors());
		if (s_processors.empty())
		{
			std::fputs("ps2n-host: nothing is compiled beside the game: the computer has no processors to spare for it\n", stderr);
			return false;
		}
		std::string list;
		for (const uint32_t p : s_processors)
			list += (list.empty() ? "" : ",") + std::to_string(p);
		std::fprintf(stderr, "ps2n-host: new code is compiled beside the game, on the processors %s\n", list.c_str());
		// What an earlier session's left (its modules were in use when it ended).
		FileSystem::FindResultsArray left;
		FileSystem::FindFiles(Path::Combine(s_runner.folder, "work").c_str(), "more-*", FILESYSTEM_FIND_FOLDERS | FILESYSTEM_FIND_HIDDEN_FILES, &left);
		for (const FILESYSTEM_FIND_DATA& folder : left)
			FileSystem::RecursiveDeleteDirectory(folder.FileName.c_str());
		s_set = true;
		return true;
	}

	bool Available()
	{
		return s_set;
	}

	bool Running()
	{
		return s_plan.Running();
	}

	// What a reading said is due: the code the run met since it was last asked
	// taken, and its compile begun, at a frame's end (Frame()). Put off while
	// PCSX2's VU thread is at work (QuietTurn): asked again at the next frame.
	static void Take(uint32_t frame, Clock::time_point played);

	void Read(uint32_t frame, double ee, double iop, double vu, Clock::time_point played)
	{
		if (!s_set)
			return;
		// (No longer worth one, or one under way: nothing is due.)
		if (!s_plan.Read(ee, iop, vu, played))
		{
			s_due = false;
			return;
		}
		if (!std::exchange(s_due, true))
			s_due_turn = QuietTurn();
		s_due_parts[0] = ee;
		s_due_parts[1] = iop;
		s_due_parts[2] = vu;
		static_cast<void>(frame);
	}

	static void Take(uint32_t frame, Clock::time_point played)
	{
		const bool quiet = !s_runner.quiet || s_runner.quiet();
		if (!s_due_turn.Now(quiet))
		{
			s_report.put_off++;
			return;
		}
		if (!quiet)
			s_report.waited_for++;
		s_due = false;
		const double ee = s_due_parts[0], iop = s_due_parts[1], vu = s_due_parts[2];
		const Clock::time_point began = Clock::now();
		Job job;
		job.taken = s_runner.take();
		const double taking = MillisecondsSince(began);
		s_report.taking += taking;
		s_report.longest_taking = std::max(s_report.longest_taking, taking);
		if (!job.taken.ee && !job.taken.vu && !job.taken.iop)
		{
			// What is interpreted is nothing a compile would help.
			s_report.nothing++;
			s_plan.Nothing(played);
			return;
		}
		s_report.taken++;
		s_back = job.taken.back;
		s_began = began;
		s_put = 0;
		s_pieces[0] = job.taken.ee;
		s_pieces[1] = job.taken.vu;
		s_pieces[2] = job.taken.iop;
		job.folder = Path::Combine(Path::Combine(s_runner.folder, "work"), "more-" + Now() + "-" + std::to_string(++s_number));
		std::fprintf(stderr,
			"ps2n-host: frame %u: interpreted %.2f%% of the EE's cycles, %.2f%% of the IOP's blocks and %.2f%% of the vector units': %zu pieces of "
			"the EE's code, %zu of micro code and %zu of the IOP's taken in %.2f ms (%.2f waiting for VU1's thread, the EE's %.2f, the micro "
			"code's %.2f, the IOP's %.2f), to be compiled beside the game; put off %u frames for VU1's thread to be done%s\n",
			frame, ee * 100.0, iop * 100.0, vu * 100.0, s_pieces[0], s_pieces[1], s_pieces[2], taking, job.taken.waited, job.taken.took_ee,
			job.taken.took_vu, job.taken.took_iop, s_due_turn.Frames(), quiet ? "" : ", and waited for all the same");
		s_plan.Began();
		s_stop.store(false);
		s_done.store(false);
		if (!s_thread.joinable())
			s_thread = std::thread(Work);
		{
			std::lock_guard lock(s_mutex);
			s_job = std::move(job);
		}
		s_wake.notify_one();
	}

	unsigned Frame(uint32_t frame, Clock::time_point played)
	{
		if (!s_set)
			return 0;
		if (s_due && !s_plan.Running())
			Take(frame, played);
		if (!s_plan.Running())
			return 0;
		unsigned did = 0;
		// (Before the modules of it are looked for: one said after this is then
		// taken at the next frame, the job's end with it.)
		const bool ended = s_done.load(std::memory_order_acquire);
		if (s_any_ready.exchange(false, std::memory_order_acq_rel))
		{
			std::lock_guard lock(s_ready_mutex);
			for (Ready& module : s_ready)
				s_pending.push_back(std::move(module));
			s_ready.clear();
		}
		if (!s_pending.empty())
		{
			// Those with micro code of VU1's only when PCSX2's VU thread is done
			// with what it has, or after their turn's frames (QuietTurn); the
			// others at once.
			std::vector<Ready> pending;
			pending.swap(s_pending);
			for (Ready& module : pending)
			{
				if (module.micro)
				{
					const bool quiet = !s_runner.quiet || s_runner.quiet();
					if (!module.turn.Now(quiet))
					{
						s_report.put_off++;
						s_pending.push_back(std::move(module));
						continue;
					}
					if (!quiet)
						s_report.waited_for++;
				}
				const Clock::time_point began = Clock::now();
				module.put();
				const double putting = MillisecondsSince(began);
				const double seconds = MillisecondsSince(s_began) / 1000.0;
				s_report.modules++;
				s_report.bytes += module.bytes;
				s_plan.Loaded(module.bytes);
				s_report.putting += putting;
				s_report.longest_putting = std::max(s_report.longest_putting, putting);
				if (s_put++ == 0)
				{
					s_report.firsts++;
					s_report.first += seconds;
					s_report.longest_first = std::max(s_report.longest_first, seconds);
				}
				std::fprintf(stderr, "ps2n-host: frame %u: a module compiled beside the game put in use in %.2f ms, %.1f s after its code was taken\n", frame,
					putting, seconds);
				did |= kPut;
			}
		}
		// (Its end only once every module of it is in use.)
		if (!ended || !s_pending.empty())
			return did;
		s_done.store(false);
		const Result result = std::exchange(s_result, Result());
		if (!result.compiled)
		{
			// (What it was made from is taken again, with the next: a module of
			// it that is in use has its part compiled, which is then left out.)
			GiveBack();
			s_plan.Ended(false, played);
			s_report.failed++;
			s_report.why = result.why;
			std::fprintf(stderr, "ps2n-host: frame %u: not compiled beside the game: %s%s\n", frame, result.why.c_str(),
				s_plan.GaveUp() ? "; it is not tried again in this session" : "");
			return did;
		}
		if (s_plan.GaveUp())
		{
			std::fprintf(stderr, "ps2n-host: frame %u: %.0f MB of code compiled beside the game are loaded: no more in this session\n", frame,
				static_cast<double>(s_report.bytes) / 1048576.0);
		}
		s_back = nullptr;
		const double seconds = MillisecondsSince(s_began) / 1000.0;
		s_report.compiled++;
		s_report.ee += s_pieces[0];
		s_report.vu += s_pieces[1];
		s_report.iop += s_pieces[2];
		s_report.seconds += seconds;
		s_report.longest = std::max(s_report.longest, seconds);
		s_plan.Ended(true, played);
		return did | kEnded;
	}

	void Stop()
	{
		s_due = false;
		if (!s_thread.joinable())
			return;
		if (s_plan.Running())
		{
			s_stop.store(true);
			s_done.wait(false, std::memory_order_acquire);
			s_done.store(false);
			// (What was loaded as it was asked to stop is never put in use.)
			s_result = Result();
			{
				std::lock_guard lock(s_ready_mutex);
				s_ready.clear();
			}
			s_any_ready.store(false);
			s_pending.clear();
			s_plan.Stopped();
			// (What it was made from is not compiled: for the next to take, or
			// for the compile at the menu that stops this one.)
			GiveBack();
		}
		{
			std::lock_guard lock(s_mutex);
			s_quit = true;
		}
		s_wake.notify_one();
		s_thread.join();
		s_quit = false;
	}

	const Report& GetReport()
	{
		return s_report;
	}
} // namespace ps2n::host::compile_beside
