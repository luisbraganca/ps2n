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
		std::vector<uint32_t> s_processors; // those a compile is kept to
		uint32_t s_number = 0; // of the compiles begun, either kind
		// When both were stopped (Stop()), a compile of all the code met was
		// under way or owed, or blocks were being compiled by themselves that
		// one was to follow: owed again at the next reading, unless what
		// stopped them has put modules of all the session met in the place of
		// those in use meanwhile (Replaced()). CPU thread.
		bool s_owed_when_stopped = false;

		// One compile: what the CPU thread hands to the other thread, and what
		// that gives back.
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
		// A module loaded of the job under way, as what puts it in use, with its
		// file's size: the CPU thread takes them between two frames, as they come.
		struct Ready
		{
			std::function<void()> put;
			uint64_t bytes = 0;
		};

		// The two kinds of compile, each one at a time and with a thread of its
		// own: the one that comes first (what the interpreters spend their time
		// in), and the one of all the EE's code met, at the lowest priority.
		struct Lane
		{
			const bool whole;
			BesidePlan plan;
			Report report;

			std::mutex ready_mutex;
			std::vector<Ready> ready;
			std::atomic<bool> any_ready{false};
			// A reading said that one is to begin, and its code is not taken yet:
			// the parts interpreters carried out at that reading. CPU thread.
			bool due = false;
			double due_parts[3] = {};
			std::mutex mutex;
			std::condition_variable wake;
			std::optional<Job> job;
			bool quit = false;
			std::thread thread;
			std::atomic<bool> stop{false}; // the one under way is to be stopped
			std::atomic<bool> done{false}; // `result` is there for the CPU thread
			Result result;

			// What gives back to the runtime what the one under way was made from
			// (Taken::back). CPU thread.
			std::function<void()> back;
			// Of the one under way, for the report. CPU thread.
			Clock::time_point began;
			size_t pieces[3] = {};
			size_t instructions = 0; // in the EE's blocks of it
			uint32_t put = 0; // modules of it put in use
			// Due by the lesser measure, if by the EE's part at all
			// (BesidePlan::Later), as the last reading had it; and whether the
			// one under way is a taking of that measure's
			// (BesidePlan::LesserTaking): what a level went on to meet, a few
			// dozen blocks, after which no compile of all the code met is owed.
			bool due_later = false;
			bool later = false;

			Lane(bool is_whole, BesidePlan a_plan)
				: whole(is_whole)
				, plan(a_plan)
			{
			}
			void GiveBack()
			{
				if (back)
				{
					back();
					report.given_back++;
				}
				back = nullptr;
			}
		};
		Lane s_first{false, BesidePlan(BesidePlan::kApart, BesidePlan::kAgain, BesidePlan::kNothingApart, 0, BesidePlan::kWorthEeLater)};
		Lane s_whole{true, BesidePlan(BesidePlan::kWholeApart, Clock::duration::zero(), BesidePlan::kWholeNothingApart, BesidePlan::kNothingDoublings)};

		// While the compile that comes first runs, this file is there (the game's
		// work\more-first-busy): the compile of all the code met, which may run
		// for minutes on the same processors, starts no compiler of its own
		// meanwhile (ps2n-remake --more --yield-to). Both are at the lowest
		// priority, under everything of the game's.
		std::string BusyMark()
		{
			return Path::Combine(Path::Combine(s_runner.folder, "work"), "more-first-busy");
		}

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
		// folder's compile, each module it made loaded.
		Result Carry(Lane& lane, const Job& job)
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
			// (The one that comes first before the one of all the code, on the
			// processors they share: BusyMark().)
			std::vector<std::string> arguments = {"--more", s_runner.folder, job.folder, "--processors", processors};
			const std::string busy = BusyMark();
			struct Busy
			{
				std::string path;
				~Busy()
				{
					if (!path.empty())
						FileSystem::DeleteFilePath(path.c_str());
				}
			} marked;
			if (lane.whole)
			{
				arguments.push_back("--yield-to");
				arguments.push_back(busy);
			}
			else if (std::FILE* const mark = FileSystem::OpenCFile(busy.c_str(), "wb"))
			{
				std::fclose(mark);
				marked.path = busy;
			}
			if (!process.Start(program, arguments, s_runner.folder, &error))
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
						Loaded made = s_runner.load(module, lane.whole, &why);
						if (!made.put)
						{
							unloaded = true;
							continue;
						}
						loaded++;
						const s64 size = FileSystem::GetPathFileSize(module.c_str());
						std::lock_guard lock(lane.ready_mutex);
						lane.ready.push_back({std::move(made.put), size > 0 ? static_cast<uint64_t>(size) : 0});
						lane.any_ready.store(true, std::memory_order_release);
					}
					else if (line.starts_with("failed "))
						why = line.substr(7);
					else if (line.starts_with("at "))
						std::fprintf(stderr, "ps2n-host: compiling beside the game%s, %s\n", lane.whole ? " all it met" : "", line.c_str());
				}
			};
			const Clock::time_point began = Clock::now();
			while (process.Running())
			{
				take(process.ReadLines());
				if (lane.stop.load())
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

		void Work(Lane* lane)
		{
			StepBack();
			for (;;)
			{
				Job job;
				{
					std::unique_lock lock(lane->mutex);
					lane->wake.wait(lock, [lane] { return lane->quit || lane->job; });
					if (lane->quit)
						return;
					job = std::move(*lane->job);
					lane->job.reset();
				}
				// (Its folder stays: a module of it may be loaded.)
				lane->result = Carry(*lane, job);
				lane->done.store(true, std::memory_order_release);
				lane->done.notify_all();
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

		// What a reading said is due: what the lane's compile is made from taken,
		// and the compile begun, at a frame's end (Frame()).
		void Take(Lane& lane, uint32_t frame, Clock::time_point played)
		{
			lane.due = false;
			const double ee = lane.due_parts[0], iop = lane.due_parts[1], vu = lane.due_parts[2];
			const Clock::time_point began = Clock::now();
			Job job;
			job.taken = lane.whole ? s_runner.take_whole() :
								 s_runner.take(BesidePlan::kHotToAProcessor * static_cast<uint32_t>(s_processors.size()), BesidePlan::HotWorth(lane.due_later));
			const double taking = MillisecondsSince(began);
			lane.report.taking += taking;
			lane.report.longest_taking = std::max(lane.report.longest_taking, taking);
			// Nothing a compile would help; or only a little of the code of a
			// processor whose interpreter is not what was worth one (a plan or two
			// met while the EE's interpreter is at work on code that runs too
			// seldom to be given): left for the next that is worth it.
			if (!(job.taken.ee || (job.taken.vu && vu >= BesidePlan::kWorthVu) || (job.taken.iop && iop >= BesidePlan::kWorthIop)))
			{
				if (job.taken.back)
					job.taken.back();
				lane.report.nothing++;
				lane.plan.Nothing(played);
				return;
			}
			lane.report.taken++;
			lane.back = job.taken.back;
			lane.began = began;
			lane.put = 0;
			lane.pieces[0] = job.taken.ee;
			lane.pieces[1] = job.taken.vu;
			lane.pieces[2] = job.taken.iop;
			lane.instructions = job.taken.ee_instructions;
			lane.later = !lane.whole && BesidePlan::LesserTaking(lane.due_later, job.taken.ee_held);
			// (Counted where it holds blocks of the EE's code: one due by the
			// micro code's or the IOP's part alone goes by no lesser measure.)
			if (lane.later)
				lane.report.later += static_cast<uint32_t>(lane.pieces[0] != 0);
			job.folder = Path::Combine(Path::Combine(s_runner.folder, "work"), "more-" + Now() + "-" + std::to_string(++s_number));
			if (lane.whole)
			{
				std::fprintf(stderr,
					"ps2n-host: frame %u: interpreted %.2f%% of the EE's cycles: %zu pieces of the EE's code, all of it met since the last time, "
					"taken in %.2f ms, to be compiled beside the game\n",
					frame, ee * 100.0, lane.pieces[0], taking);
			}
			else
			{
				std::fprintf(stderr,
					"ps2n-host: frame %u: interpreted %.2f%% of the EE's cycles, %.2f%% of the IOP's blocks and %.2f%% of the vector units': %zu "
					"blocks of the EE's code (%zu instructions, %.1f%% of what its interpreter carried out since the counts began), %zu plans of "
					"micro code and %zu of the IOP's blocks taken in %.2f ms (the EE's %.2f, the micro code's %.2f, the IOP's %.2f), to be "
					"compiled beside the game first\n",
					frame, ee * 100.0, iop * 100.0, vu * 100.0, lane.pieces[0], lane.instructions, job.taken.ee_part * 100.0, lane.pieces[1],
					lane.pieces[2], taking, job.taken.took_ee, job.taken.took_vu, job.taken.took_iop);
			}
			lane.plan.Began();
			lane.stop.store(false);
			lane.done.store(false);
			if (!lane.thread.joinable())
				lane.thread = std::thread(Work, &lane);
			{
				std::lock_guard lock(lane.mutex);
				lane.job = std::move(job);
			}
			lane.wake.notify_one();
		}

		// A frame's end for one lane: what is due taken, what was compiled since
		// put in use, the end of its compile noted. `work`: no taking and no
		// putting in use was done at this frame's end yet; one of them is, at
		// most, each being the CPU thread's time between two frames.
		unsigned FrameOf(Lane& lane, uint32_t frame, Clock::time_point played, bool* work)
		{
			if (lane.due && !lane.plan.Running() && *work)
			{
				Take(lane, frame, played);
				*work = false;
			}
			if (!lane.plan.Running())
				return 0;
			unsigned did = 0;
			Report& report = lane.report;
			// (Before the modules of it are looked for: one said after this is then
			// taken at the next frame, the job's end with it.)
			const bool ended = lane.done.load(std::memory_order_acquire);
			bool left = false; // modules of it loaded and not yet in use
			if (lane.any_ready.load(std::memory_order_acquire))
			{
				std::optional<Ready> module;
				{
					std::lock_guard lock(lane.ready_mutex);
					if (*work && !lane.ready.empty())
					{
						module = std::move(lane.ready.front());
						lane.ready.erase(lane.ready.begin());
					}
					left = !lane.ready.empty();
					if (!left)
						lane.any_ready.store(false, std::memory_order_release);
				}
				if (module)
				{
					*work = false;
					const Clock::time_point began = Clock::now();
					module->put();
					const double putting = MillisecondsSince(began);
					const double seconds = MillisecondsSince(lane.began) / 1000.0;
					report.modules++;
					report.bytes += module->bytes;
					// (The most code a session may be given counts for both.)
					s_first.plan.Loaded(module->bytes);
					s_whole.plan.Loaded(module->bytes);
					report.putting += putting;
					report.longest_putting = std::max(report.longest_putting, putting);
					if (lane.put++ == 0)
					{
						report.firsts++;
						report.first += seconds;
						report.longest_first = std::max(report.longest_first, seconds);
					}
					std::fprintf(stderr, "ps2n-host: frame %u: a module compiled beside the game%s put in use in %.2f ms, %.1f s after its code was taken\n",
						frame, lane.whole ? ", of all it met," : "", putting, seconds);
					did |= kPut;
				}
			}
			// (Its end is noted once all it made is in use.)
			if (!ended || left)
				return did;
			lane.done.store(false);
			const Result result = std::exchange(lane.result, Result());
			if (!result.compiled)
			{
				// (What it was made from is taken again, with the next: a module of
				// it that is in use has its part compiled, which is then left out.)
				lane.GiveBack();
				lane.plan.Ended(false, played);
				// (All of the code is still to come, blocks of it may wait for
				// it: owed, after the time a failure leaves.)
				if (lane.whole)
					lane.plan.Owe();
				report.failed++;
				report.why = result.why;
				std::fprintf(stderr, "ps2n-host: frame %u: not compiled beside the game: %s%s\n", frame, result.why.c_str(),
					lane.plan.GaveUp() ? "; it is not tried again in this session" : "");
				return did;
			}
			if (lane.plan.GaveUp())
			{
				std::fprintf(stderr, "ps2n-host: frame %u: %.0f MB of code compiled beside the game are loaded: no more in this session\n", frame,
					static_cast<double>(s_first.report.bytes + s_whole.report.bytes) / 1048576.0);
			}
			lane.back = nullptr;
			const double seconds = MillisecondsSince(lane.began) / 1000.0;
			report.compiled++;
			report.ee += lane.pieces[0];
			report.ee_instructions += lane.instructions;
			report.vu += lane.pieces[1];
			report.iop += lane.pieces[2];
			report.seconds += seconds;
			report.longest = std::max(report.longest, seconds);
			lane.plan.Ended(true, played);
			// Blocks of the EE's code were compiled by themselves: all of the code
			// they are of is to follow, whatever the readings say by then. Not
			// after the few a level went on to meet: all the code met since is
			// then mostly code that runs seldom, a compile of which costs the
			// game more than the blocks it would take over gain by it.
			if (!lane.whole && lane.pieces[0] && !lane.later)
				s_whole.plan.Owe();
			return did | kEnded | (lane.whole ? kEndedWhole : 0);
		}

		void StopLane(Lane& lane)
		{
			lane.due = false;
			const bool running = lane.plan.Running();
			if (running)
			{
				lane.stop.store(true);
				lane.done.wait(false, std::memory_order_acquire);
				lane.done.store(false);
				// (What was loaded as it was asked to stop is never put in use.)
				lane.result = Result();
				{
					std::lock_guard lock(lane.ready_mutex);
					lane.ready.clear();
				}
				lane.any_ready.store(false);
			}
			// What comes after begins as a session does, whether it was compiling
			// or not: what it waited for was of the session as it was. (A compile
			// of all the code that was owed is owed again where the compile at
			// the menu did not bring all of it: Stop(), Read().)
			lane.plan.Stopped();
			// (What it was made from is not compiled: for the next to take, or
			// for the compile at the menu that stops this one.)
			if (running)
				lane.GiveBack();
			if (!lane.thread.joinable())
				return;
			{
				std::lock_guard lock(lane.mutex);
				lane.quit = true;
			}
			lane.wake.notify_one();
			lane.thread.join();
			lane.quit = false;
		}
	} // namespace

	bool Set(Runner runner)
	{
		s_runner = std::move(runner);
		s_set = false;
		if (s_runner.folder.empty() || !s_runner.take || !s_runner.take_whole || !s_runner.load ||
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
		if (FileSystem::FileExists(BusyMark().c_str()))
			FileSystem::DeleteFilePath(BusyMark().c_str());
		s_set = true;
		return true;
	}

	bool Available()
	{
		return s_set;
	}

	bool Running()
	{
		return s_first.plan.Running() || s_whole.plan.Running();
	}

	void Read(uint32_t frame, double ee, double iop, double vu, Clock::time_point played)
	{
		if (!s_set)
			return;
		// (The game goes on after both were stopped, and nothing took the place
		// of the modules in use: what was owed then still is.)
		if (std::exchange(s_owed_when_stopped, false))
			s_whole.plan.Owe();
		// What the interpreters spend their time in, first: where no compile of
		// all the code met runs or is owed, also the little that a level goes on
		// to meet after its code is compiled (BesidePlan::kWorthEeLater,
		// BesidePlan::Idle).
		const bool other_idle = s_whole.plan.Idle();
		s_first.due = s_first.plan.Read(ee, iop, vu, played, other_idle);
		s_first.due_later = BesidePlan::Later(ee, other_idle);
		// (The first reading worth one: what the EE's interpreter spends its time
		// in is counted from here.)
		if (s_first.plan.Counts() && s_runner.mark)
			s_runner.mark();
		// And all of the EE's code met, where its interpreter is what is worth it,
		// or blocks of it were compiled by themselves since by the first measure.
		s_whole.due = s_whole.plan.Read(ee, 0.0, 0.0, played);
		for (Lane* const lane : {&s_first, &s_whole})
		{
			lane->due_parts[0] = ee;
			lane->due_parts[1] = iop;
			lane->due_parts[2] = vu;
		}
		static_cast<void>(frame);
	}

	unsigned Frame(uint32_t frame, Clock::time_point played)
	{
		if (!s_set)
			return 0;
		// One taking or one putting in use at a frame's end, the first kind's
		// before the other's: each is the CPU thread's time between two frames,
		// and what is left is done at the next.
		bool work = true;
		const unsigned first = FrameOf(s_first, frame, played, &work);
		return first | FrameOf(s_whole, frame, played, &work);
	}

	void Stop()
	{
		// (Before the plans begin anew: blocks compiled by themselves by the
		// first measure are followed by all of the code they are of.)
		s_owed_when_stopped = s_set && (s_whole.plan.Running() || s_whole.plan.Owes() ||
										   (s_first.plan.Running() && s_first.pieces[0] != 0 && !s_first.later));
		StopLane(s_first);
		StopLane(s_whole);
	}

	void Replaced()
	{
		s_owed_when_stopped = false;
	}

	const Report& GetReport(bool whole)
	{
		return whole ? s_whole.report : s_first.report;
	}
} // namespace ps2n::host::compile_beside
