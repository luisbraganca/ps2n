// SPDX-License-Identifier: GPL-3.0-or-later

#include "compile_at_menu.h"

#include "child_process.h"

#include "common/FileSystem.h"
#include "common/Path.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <memory>
#include <optional>
#include <thread>

namespace ps2n::host::compile_at_menu
{
	namespace
	{
		using Clock = std::chrono::steady_clock;

#ifdef _WIN32
		constexpr const char* kRemake = "ps2n-remake.exe";
#else
		constexpr const char* kRemake = "ps2n-remake";
#endif

		// How long a compile asked to stop may take to stop before it is ended.
		constexpr auto kStopTime = std::chrono::seconds(15);

		Runner s_runner;
		bool s_set = false;

		// The counts when modules were last put in place: none at the start.
		Met s_base;
		Met s_at_record; // when the record was written

		std::unique_ptr<ChildProcess> s_process;
		Status s_status;
		Clock::time_point s_started;
		std::optional<Clock::time_point> s_stop_asked;
		std::string s_ready; // the folder it linked the modules into ("ready <folder>")
		bool s_nothing = false; // "nothing"
		std::string s_failed; // "failed <why>"

		std::string Work()
		{
			return Path::Combine(s_runner.folder, "work");
		}

		// The time now, for a record's name: as a session's folder is named.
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

		// A line the folder's compile wrote (wizard/remake_main.cpp, RunWithoutWindow).
		void Take(const std::string& line)
		{
			const auto rest = [&line](size_t from) { return line.size() > from ? line.substr(from) : std::string(); };
			if (line.starts_with("stage "))
			{
				s_status.what = rest(6);
			}
			else if (line.starts_with("progress "))
			{
				int done = 0, total = 0;
				if (std::sscanf(line.c_str() + 9, "%d %d", &done, &total) == 2)
				{
					s_status.done = done;
					s_status.total = total;
				}
			}
			else if (line.starts_with("ready "))
			{
				s_ready = rest(6);
			}
			else if (line == "nothing")
			{
				s_nothing = true;
			}
			else if (line.starts_with("failed "))
			{
				s_failed = rest(7);
			}
		}

		void Ended(Status::Stage stage, std::string what)
		{
			s_status.stage = stage;
			s_status.what = std::move(what);
			s_process.reset();
		}
	} // namespace

	void Set(Runner runner)
	{
		s_runner = std::move(runner);
		s_set = !s_runner.folder.empty() && s_runner.met && s_runner.write_record && s_runner.put_in_place;
	}

	bool Available()
	{
		return s_set && FileSystem::FileExists(Path::Combine(s_runner.folder, kRemake).c_str()) &&
			   FileSystem::FileExists(Path::Combine(s_runner.folder, "make.txt").c_str());
	}

	void CompiledBeside(uint64_t given)
	{
		// (The base's own count of those it is given, no lower than this.)
		s_base.ee = std::max(s_base.ee, given + s_base.ee_left);
	}

	bool Pending()
	{
		if (!Available() || s_status.stage == Status::Stage::Running)
			return false;
		const Met now = s_runner.met();
		// The EE's: pieces a compile beside the game is given, met since the last
		// of them was compiled; and pieces it is not given, met since the last
		// compile at the menu.
		return now.ee - now.ee_left > s_base.ee - s_base.ee_left || now.ee_left > s_base.ee_left || now.vu > s_base.vu || now.iop > s_base.iop;
	}

	bool Start(std::string* why)
	{
		if (s_status.stage == Status::Stage::Running)
			return true;
		if (!Available())
		{
			*why = "This game's folder cannot compile: its compile, or how its modules are made, is not there.";
			return false;
		}

		// The record: written in work, then put among the captures whole, so that
		// a merge never takes half of one.
		const std::string name = "paused-" + Now();
		const std::string written = Path::Combine(Work(), name);
		const std::string record = Path::Combine(Path::Combine(s_runner.folder, "captures"), name);
		if (FileSystem::DirectoryExists(written.c_str()))
			FileSystem::RecursiveDeleteDirectory(written.c_str());
		if (!FileSystem::CreateDirectoryPath(written.c_str(), true) || !s_runner.write_record(written))
		{
			*why = "What the session met could not be written down in " + written + ".";
			return false;
		}
		FileSystem::CreateDirectoryPath(Path::Combine(s_runner.folder, "captures").c_str(), true);
		if (FileSystem::DirectoryExists(record.c_str()))
			FileSystem::RecursiveDeleteDirectory(record.c_str());
		if (!FileSystem::RenamePath(written.c_str(), record.c_str()))
		{
			*why = "What the session met could not be put among the game's captures, in " + record + ".";
			return false;
		}
		s_at_record = s_runner.met();

		// The folder's own compile, without a window.
		FileSystem::DeleteFilePath(Path::Combine(Work(), "stop-paused").c_str());
		auto process = std::make_unique<ChildProcess>();
		std::string error;
		const std::string program = Path::Combine(s_runner.folder, kRemake);
		if (!process->Start(program, {"--paused", s_runner.folder}, s_runner.folder, &error))
		{
			*why = "The game's compile (" + program + "): " + error + ".";
			return false;
		}
		s_process = std::move(process);
		s_status = {};
		s_status.stage = Status::Stage::Running;
		s_status.what = "Gathering what this session met for the first time";
		s_started = Clock::now();
		s_stop_asked.reset();
		s_ready.clear();
		s_nothing = false;
		s_failed.clear();
		std::fprintf(stderr, "ps2n-host: compiling at the menu: what the session met written down in %s, %s started\n", record.c_str(),
			program.c_str());
		return true;
	}

	Status Poll()
	{
		if (s_status.stage != Status::Stage::Running || !s_process)
			return s_status;
		s_status.seconds = std::chrono::duration<double>(Clock::now() - s_started).count();
		for (const std::string& line : s_process->ReadLines())
			Take(line);
		if (s_process->Running())
		{
			// Asked to stop, and not stopped: ended.
			if (s_stop_asked && Clock::now() - *s_stop_asked > kStopTime)
				s_process->Kill();
			else
				return s_status;
		}
		for (const std::string& line : s_process->ReadLines())
			Take(line);
		const int code = s_process->ExitCode();

		// (Asked to stop just as it had linked the modules: they are used.)
		if (s_stop_asked && !(code == 0 && !s_ready.empty()))
		{
			std::fprintf(stderr, "ps2n-host: compiling at the menu: stopped after %.1f s\n", s_status.seconds);
			Ended(Status::Stage::Cancelled, std::string());
		}
		else if (code == 0 && !s_ready.empty())
		{
			if (s_runner.put_in_place(s_ready))
			{
				std::fprintf(stderr, "ps2n-host: compiling at the menu: compiled in %.1f s, the modules of %s in use\n", s_status.seconds,
					s_ready.c_str());
				s_base = s_runner.met();
				Ended(Status::Stage::Done, std::string());
			}
			else
			{
				// Not for the launcher to put in place either: the next compile
				// compiles it all again.
				FileSystem::DeleteFilePath(Path::Combine(s_ready, "ready").c_str());
				FileSystem::DeleteFilePath(Path::Combine(Work(), "compiled-from.txt").c_str());
				std::fprintf(stderr, "ps2n-host: compiling at the menu: the modules of %s could not be put in place\n", s_ready.c_str());
				Ended(Status::Stage::Failed, "The modules it compiled could not be loaded.");
			}
		}
		else if (code == 0 && s_nothing)
		{
			s_base = s_runner.met();
			Ended(Status::Stage::Nothing, std::string());
		}
		else
		{
			std::fprintf(stderr, "ps2n-host: compiling at the menu: not compiled (exit %d): %s\n", code, s_failed.c_str());
			Ended(Status::Stage::Failed, s_failed.empty() ? "The game's compile ended with " + std::to_string(code) + "." : s_failed);
		}
		return s_status;
	}

	void Cancel()
	{
		if (s_status.stage != Status::Stage::Running || s_stop_asked)
			return;
		FileSystem::WriteStringToFile(Path::Combine(Work(), "stop-paused").c_str(), "\n");
		s_stop_asked = Clock::now();
		s_status.what = "Stopping";
	}

	const Status& Current()
	{
		return s_status;
	}

	void Acknowledge()
	{
		if (s_status.stage != Status::Stage::Running)
			s_status = {};
	}

	void Finish()
	{
		if (s_status.stage == Status::Stage::Running)
		{
			Cancel();
			while (Poll().stage == Status::Stage::Running)
				std::this_thread::sleep_for(std::chrono::milliseconds(50));
		}
		s_status = {};
	}
} // namespace ps2n::host::compile_at_menu
