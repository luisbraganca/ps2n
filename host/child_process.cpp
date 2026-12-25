// SPDX-License-Identifier: GPL-3.0-or-later

#include "child_process.h"

#include "common/StringUtil.h"

#include <algorithm>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace ps2n::host
{
#ifdef _WIN32
	struct ChildProcess::Impl
	{
		HANDLE job = nullptr;
		HANDLE process = nullptr;
		HANDLE out = nullptr; // the read end of its output
		std::string pending; // what was read of a line not yet whole
		bool ended = false;
		DWORD code = 0;
	};

	namespace
	{
		// An argument quoted so that the program's CommandLineToArgvW reads it
		// back as it was.
		std::wstring Quoted(const std::wstring& argument)
		{
			if (!argument.empty() && argument.find_first_of(L" \t\"") == std::wstring::npos)
				return argument;
			std::wstring out = L"\"";
			size_t backslashes = 0;
			for (const wchar_t c : argument)
			{
				if (c == L'\\')
				{
					backslashes++;
					continue;
				}
				out.append(c == L'"' ? backslashes * 2 + 1 : backslashes, L'\\');
				backslashes = 0;
				out.push_back(c);
			}
			out.append(backslashes * 2, L'\\');
			out.push_back(L'"');
			return out;
		}
	} // namespace

	ChildProcess::ChildProcess()
		: m(std::make_unique<Impl>())
	{
	}

	ChildProcess::~ChildProcess()
	{
		Kill();
		if (m->out)
			CloseHandle(m->out);
		if (m->job)
			CloseHandle(m->job);
	}

	bool ChildProcess::Start(const std::string& program, const std::vector<std::string>& arguments, const std::string& directory, std::string* why)
	{
		SECURITY_ATTRIBUTES inherit = {sizeof(inherit), nullptr, TRUE};
		HANDLE read = nullptr, write = nullptr;
		if (!CreatePipe(&read, &write, &inherit, 1 << 16))
		{
			*why = "a pipe could not be made (error " + std::to_string(GetLastError()) + ")";
			return false;
		}
		SetHandleInformation(read, HANDLE_FLAG_INHERIT, 0);
		HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, 0, nullptr);

		// Everything it starts goes with it, and dies without Windows' error box
		// where an exception is not handled.
		m->job = CreateJobObjectW(nullptr, nullptr);
		if (m->job)
		{
			JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};
			limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE | JOB_OBJECT_LIMIT_DIE_ON_UNHANDLED_EXCEPTION;
			SetInformationJobObject(m->job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
		}

		std::wstring command = Quoted(StringUtil::UTF8StringToWideString(program));
		for (const std::string& argument : arguments)
			command += L" " + Quoted(StringUtil::UTF8StringToWideString(argument));
		const std::wstring folder = StringUtil::UTF8StringToWideString(directory);

		// Its own handles alone go to it, and not every handle of this process
		// that may be inherited: a file another thread is writing just then would
		// stay open in it, and in all it starts, for as long as they run, and
		// nobody else could open it (two compiles beside a game begin on two
		// threads, each with a record it has just written: docs/adr/0103).
		HANDLE handles[2];
		DWORD count = 0;
		if (nul != INVALID_HANDLE_VALUE)
			handles[count++] = nul;
		handles[count++] = write;
		SIZE_T size = 0;
		InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
		std::vector<uint8_t> list(size);
		const auto attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list.data());
		const bool listed = size != 0 && InitializeProcThreadAttributeList(attributes, 1, 0, &size) &&
							UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handles, count * sizeof(HANDLE), nullptr, nullptr);

		STARTUPINFOEXW startup = {};
		startup.StartupInfo.cb = listed ? sizeof(startup) : sizeof(STARTUPINFOW);
		startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
		startup.StartupInfo.hStdInput = nul;
		startup.StartupInfo.hStdOutput = write;
		startup.StartupInfo.hStdError = write;
		startup.lpAttributeList = listed ? attributes : nullptr;
		PROCESS_INFORMATION info = {};
		const BOOL started = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
			CREATE_NO_WINDOW | CREATE_SUSPENDED | (listed ? EXTENDED_STARTUPINFO_PRESENT : 0), nullptr, folder.empty() ? nullptr : folder.c_str(),
			&startup.StartupInfo, &info);
		const DWORD error = GetLastError();
		if (listed)
			DeleteProcThreadAttributeList(attributes);
		CloseHandle(write);
		if (nul != INVALID_HANDLE_VALUE)
			CloseHandle(nul);
		if (!started)
		{
			CloseHandle(read);
			*why = "it could not be started (error " + std::to_string(error) + ")";
			return false;
		}
		if (m->job)
			AssignProcessToJobObject(m->job, info.hProcess);
		ResumeThread(info.hThread);
		CloseHandle(info.hThread);
		m->process = info.hProcess;
		m->out = read;
		return true;
	}

	std::vector<std::string> ChildProcess::ReadLines()
	{
		std::vector<std::string> lines;
		for (;;)
		{
			DWORD available = 0;
			if (!m->out || !PeekNamedPipe(m->out, nullptr, 0, nullptr, &available, nullptr) || available == 0)
				break;
			char buffer[4096];
			DWORD got = 0;
			if (!ReadFile(m->out, buffer, std::min<DWORD>(available, sizeof(buffer)), &got, nullptr) || got == 0)
				break;
			m->pending.append(buffer, got);
		}
		for (size_t end; (end = m->pending.find('\n')) != std::string::npos;)
		{
			std::string line = m->pending.substr(0, end);
			if (!line.empty() && line.back() == '\r')
				line.pop_back();
			lines.push_back(std::move(line));
			m->pending.erase(0, end + 1);
		}
		if (!Running() && !m->pending.empty())
		{
			// What it wrote last, without a line end.
			lines.push_back(std::move(m->pending));
			m->pending.clear();
		}
		return lines;
	}

	bool ChildProcess::Running()
	{
		if (!m->process || m->ended)
			return false;
		if (WaitForSingleObject(m->process, 0) != WAIT_OBJECT_0)
			return true;
		GetExitCodeProcess(m->process, &m->code);
		m->ended = true;
		CloseHandle(m->process);
		m->process = nullptr;
		return false;
	}

	int ChildProcess::ExitCode() const
	{
		return static_cast<int>(m->code);
	}

	void ChildProcess::Kill()
	{
		if (!m->process || m->ended)
			return;
		if (m->job)
			TerminateJobObject(m->job, 1);
		else
			TerminateProcess(m->process, 1);
		WaitForSingleObject(m->process, 10000);
		Running();
	}
#else
	struct ChildProcess::Impl
	{
		pid_t pid = -1;
		int out = -1; // the read end of its output
		std::string pending;
		bool ended = false;
		int code = 0;
	};

	ChildProcess::ChildProcess()
		: m(std::make_unique<Impl>())
	{
	}

	ChildProcess::~ChildProcess()
	{
		Kill();
		if (m->out >= 0)
			close(m->out);
	}

	bool ChildProcess::Start(const std::string& program, const std::vector<std::string>& arguments, const std::string& directory, std::string* why)
	{
		int pipe_ends[2];
		if (pipe(pipe_ends) != 0)
		{
			*why = std::string("a pipe could not be made: ") + std::strerror(errno);
			return false;
		}
		fcntl(pipe_ends[0], F_SETFD, FD_CLOEXEC);
		fcntl(pipe_ends[0], F_SETFL, fcntl(pipe_ends[0], F_GETFL) | O_NONBLOCK);

		posix_spawn_file_actions_t actions;
		posix_spawn_file_actions_init(&actions);
		posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
		posix_spawn_file_actions_adddup2(&actions, pipe_ends[1], STDOUT_FILENO);
		posix_spawn_file_actions_adddup2(&actions, pipe_ends[1], STDERR_FILENO);
		posix_spawn_file_actions_addclose(&actions, pipe_ends[1]);
		if (!directory.empty())
			posix_spawn_file_actions_addchdir_np(&actions, directory.c_str());
		// A process group of its own, which Kill() ends whole.
		posix_spawnattr_t attributes;
		posix_spawnattr_init(&attributes);
		posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP);
		posix_spawnattr_setpgroup(&attributes, 0);

		std::vector<std::string> owned;
		owned.push_back(program);
		owned.insert(owned.end(), arguments.begin(), arguments.end());
		std::vector<char*> argv;
		for (std::string& argument : owned)
			argv.push_back(argument.data());
		argv.push_back(nullptr);
		pid_t pid = -1;
		const int result = posix_spawn(&pid, program.c_str(), &actions, &attributes, argv.data(), environ);
		posix_spawn_file_actions_destroy(&actions);
		posix_spawnattr_destroy(&attributes);
		close(pipe_ends[1]);
		if (result != 0)
		{
			close(pipe_ends[0]);
			*why = std::string("it could not be started: ") + std::strerror(result);
			return false;
		}
		m->pid = pid;
		m->out = pipe_ends[0];
		return true;
	}

	std::vector<std::string> ChildProcess::ReadLines()
	{
		std::vector<std::string> lines;
		char buffer[4096];
		for (;;)
		{
			if (m->out < 0)
				break;
			const ssize_t got = read(m->out, buffer, sizeof(buffer));
			if (got <= 0)
				break;
			m->pending.append(buffer, static_cast<size_t>(got));
		}
		for (size_t end; (end = m->pending.find('\n')) != std::string::npos;)
		{
			lines.push_back(m->pending.substr(0, end));
			m->pending.erase(0, end + 1);
		}
		if (!Running() && !m->pending.empty())
		{
			lines.push_back(std::move(m->pending));
			m->pending.clear();
		}
		return lines;
	}

	bool ChildProcess::Running()
	{
		if (m->pid < 0 || m->ended)
			return false;
		int status = 0;
		const pid_t done = waitpid(m->pid, &status, WNOHANG);
		if (done == 0)
			return true;
		m->ended = true;
		m->code = (done == m->pid && WIFEXITED(status)) ? WEXITSTATUS(status) : 1;
		return false;
	}

	int ChildProcess::ExitCode() const
	{
		return m->code;
	}

	void ChildProcess::Kill()
	{
		if (m->pid < 0 || m->ended)
			return;
		kill(-m->pid, SIGKILL);
		int status = 0;
		waitpid(m->pid, &status, 0);
		m->ended = true;
		m->code = 1;
	}
#endif
} // namespace ps2n::host
