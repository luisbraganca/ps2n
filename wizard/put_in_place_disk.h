// SPDX-License-Identifier: GPL-3.0-or-later
//
// PS2Native's folder on a disk, as put_in_place.h moves things in it
// (docs/adr/0100), for the two launchers (host/launcher.cpp,
// wizard/launcher_main.cpp) and the unit tests. The system's own calls and
// nothing else: the launcher on Windows needs nothing but Windows, and what is
// written has to be on the disk itself before the move it tells of is made, so
// that a computer switched off in between finds it. What cannot be told or read
// is never taken for what is not there: a folder on a network may not answer for
// a moment.
#pragma once

#include "put_in_place.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstring>
#endif

namespace ps2n::put_in_place
{
	class Disk
	{
	public:
#ifdef _WIN32
		using Path = std::wstring;
#else
		using Path = std::string;
#endif
		// `folder`: PS2Native's, whole and with its separator at the end.
		explicit Disk(Path folder)
			: m_folder(std::move(folder))
		{
		}
		Disk(const Disk&) = delete;
		Disk& operator=(const Disk&) = delete;

		// Where a name in the folder is. (The names are the update's own and those
		// of a release's parts: ASCII.)
		Path Of(const std::string& name) const
		{
			Path path = m_folder;
			for (const char c : name)
			{
#ifdef _WIN32
				path.push_back(c == '/' ? L'\\' : static_cast<wchar_t>(static_cast<unsigned char>(c)));
#else
				path.push_back(c);
#endif
			}
			return path;
		}

#ifdef _WIN32
		~Disk()
		{
			if (m_alone != INVALID_HANDLE_VALUE)
				CloseHandle(m_alone);
		}

		There Look(const std::string& name)
		{
			if (Did(GetFileAttributesW(Of(name).c_str()) != INVALID_FILE_ATTRIBUTES))
				return There::Yes;
			return NotThere(m_error) ? There::No : There::Unknown;
		}

		// (A name changed and never a copy: without MOVEFILE_COPY_ALLOWED one to
		// another drive fails.)
		bool Move(const std::string& from, const std::string& to) { return Did(MoveFileExW(Of(from).c_str(), Of(to).c_str(), 0)); }
		bool MakeFolder(const std::string& name) { return Did(CreateDirectoryW(Of(name).c_str(), nullptr)); }

		bool Remove(const std::string& name)
		{
			return Did(DeleteFileW(Of(name).c_str())) || NotThere(m_error);
		}

		bool Read(const std::string& name, std::string* text)
		{
			text->clear();
			const HANDLE file = Open(name);
			if (file == INVALID_HANDLE_VALUE)
				return Did(FALSE) || NotThere(m_error);
			char buffer[4096];
			DWORD got = 0;
			bool read = true;
			while ((read = Did(ReadFile(file, buffer, sizeof(buffer), &got, nullptr))) && got > 0)
				text->append(buffer, got);
			CloseHandle(file);
			return read;
		}

		bool Write(const std::string& name, const std::string& text)
		{
			const HANDLE file = CreateFileW(Of(name).c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (file == INVALID_HANDLE_VALUE)
				return Did(FALSE);
			DWORD written = 0;
			const bool whole = Did(WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) && FlushFileBuffers(file)) &&
							   written == text.size();
			CloseHandle(file);
			return whole;
		}

		bool Same(const std::string& a, const std::string& b)
		{
			const HANDLE x = Open(a), y = Open(b);
			bool same = x != INVALID_HANDLE_VALUE && y != INVALID_HANDLE_VALUE;
			LARGE_INTEGER x_size = {}, y_size = {};
			same = same && GetFileSizeEx(x, &x_size) && GetFileSizeEx(y, &y_size) && x_size.QuadPart == y_size.QuadPart;
			std::vector<char> ours(1 << 16), theirs(1 << 16);
			for (LONGLONG left = x_size.QuadPart; same && left > 0;)
			{
				DWORD got = 0, got_too = 0;
				same = ReadFile(x, ours.data(), static_cast<DWORD>(ours.size()), &got, nullptr) &&
					   ReadFile(y, theirs.data(), static_cast<DWORD>(theirs.size()), &got_too, nullptr) && got > 0 && got == got_too &&
					   std::equal(ours.begin(), ours.begin() + got, theirs.begin());
				left -= got;
			}
			if (x != INVALID_HANDLE_VALUE)
				CloseHandle(x);
			if (y != INVALID_HANDLE_VALUE)
				CloseHandle(y);
			return same;
		}

		// (NTFS keeps to the order in which names were changed.)
		void Settle() {}

		// (Its file open for no one else. Where it cannot be for another reason, as
		// where nothing can be written, that is no other start.)
		bool Alone()
		{
			if (m_alone == INVALID_HANDLE_VALUE)
				m_alone = CreateFileW(Of(kStarting).c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			return m_alone != INVALID_HANDLE_VALUE || GetLastError() != ERROR_SHARING_VIOLATION;
		}

		// (A program that runs cannot be opened to be written.)
		std::string Running()
		{
			std::string running;
			for (const char* part : {"runtime", "toolchain/bin"})
			{
				WIN32_FIND_DATAW found;
				const HANDLE search = FindFirstFileW((Of(part) + L"\\*.exe").c_str(), &found);
				for (BOOL more = search != INVALID_HANDLE_VALUE; more && running.empty(); more = FindNextFileW(search, &found))
				{
					const HANDLE file = CreateFileW((Of(part) + L"\\" + found.cFileName).c_str(), GENERIC_WRITE,
						FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
					if (file != INVALID_HANDLE_VALUE)
					{
						CloseHandle(file);
					}
					else if (GetLastError() == ERROR_SHARING_VIOLATION)
					{
						running = std::string(part) + "/";
						for (const wchar_t* c = found.cFileName; *c; c++)
							running.push_back(*c < 0x80 ? static_cast<char>(*c) : '?');
					}
				}
				if (search != INVALID_HANDLE_VALUE)
					FindClose(search);
			}
			return running;
		}

		std::string Why() const
		{
			const std::string number = "Windows error " + std::to_string(m_error);
			return m_error == ERROR_ACCESS_DENIED || m_error == ERROR_SHARING_VIOLATION || m_error == ERROR_LOCK_VIOLATION ?
					   "a program may have it open: " + number :
					   number;
		}

	private:
		static bool NotThere(DWORD error) { return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND || error == ERROR_INVALID_NAME; }

		HANDLE Open(const std::string& name)
		{
			return CreateFileW(Of(name).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
				FILE_ATTRIBUTE_NORMAL, nullptr);
		}

		bool Did(BOOL did)
		{
			if (!did)
				m_error = GetLastError();
			return did != FALSE;
		}

		DWORD m_error = 0;
		HANDLE m_alone = INVALID_HANDLE_VALUE;
#else
		~Disk()
		{
			if (m_alone >= 0)
				close(m_alone);
		}

		There Look(const std::string& name)
		{
			struct stat info;
			if (Did(lstat(Of(name).c_str(), &info)))
				return There::Yes;
			return NotThere() ? There::No : There::Unknown;
		}

		bool Move(const std::string& from, const std::string& to) { return Did(rename(Of(from).c_str(), Of(to).c_str())); }
		bool MakeFolder(const std::string& name) { return Did(mkdir(Of(name).c_str(), 0777)); }
		bool Remove(const std::string& name) { return unlink(Of(name).c_str()) == 0 || NotThere() || Did(-1); }

		bool Read(const std::string& name, std::string* text)
		{
			text->clear();
			const int file = open(Of(name).c_str(), O_RDONLY | O_CLOEXEC);
			if (file < 0)
				return NotThere() || Did(-1);
			char buffer[4096];
			ssize_t got = 0;
			while ((got = read(file, buffer, sizeof(buffer))) > 0)
				text->append(buffer, static_cast<size_t>(got));
			const bool whole = Did(got == 0 ? 0 : -1);
			close(file);
			return whole;
		}

		bool Write(const std::string& name, const std::string& text)
		{
			const int file = open(Of(name).c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);
			if (file < 0)
				return Did(-1);
			bool whole = Did(write(file, text.data(), text.size()) == static_cast<ssize_t>(text.size()) ? 0 : -1);
			whole = Did(fsync(file)) && whole;
			close(file);
			// Its name too, where the file is new.
			const int folder = open(Of(name.substr(0, name.rfind('/'))).c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
			if (folder >= 0)
			{
				fsync(folder);
				close(folder);
			}
			return whole;
		}

		bool Same(const std::string& a, const std::string& b)
		{
			struct stat x_info, y_info;
			if (stat(Of(a).c_str(), &x_info) != 0 || stat(Of(b).c_str(), &y_info) != 0 || !S_ISREG(x_info.st_mode) || !S_ISREG(y_info.st_mode) ||
				x_info.st_size != y_info.st_size || x_info.st_mode != y_info.st_mode)
				return false;
			FILE* const x = std::fopen(Of(a).c_str(), "rbe");
			FILE* const y = std::fopen(Of(b).c_str(), "rbe");
			bool same = x && y;
			std::vector<char> ours(1 << 16), theirs(1 << 16);
			for (off_t left = x_info.st_size; same && left > 0;)
			{
				const size_t got = std::fread(ours.data(), 1, ours.size(), x);
				same = got > 0 && std::fread(theirs.data(), 1, theirs.size(), y) == got && std::memcmp(ours.data(), theirs.data(), got) == 0;
				left -= static_cast<off_t>(got);
			}
			if (x)
				std::fclose(x);
			if (y)
				std::fclose(y);
			return same;
		}

		// (Not every file system keeps to the order in which names were changed.)
		void Settle()
		{
			const int folder = open(m_folder.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
			if (folder < 0)
				return;
			syncfs(folder);
			close(folder);
		}

		// (A lock on its file, which a program becoming another gives up. Where it
		// cannot be had for another reason, as where nothing can be written, that is
		// no other start.)
		bool Alone()
		{
			if (m_alone < 0)
				m_alone = open(Of(kStarting).c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0666);
			return m_alone < 0 || flock(m_alone, LOCK_EX | LOCK_NB) == 0 || errno != EWOULDBLOCK;
		}

		// The processes say which file each is (/proc).
		std::string Running()
		{
			std::string found;
			DIR* const processes = opendir("/proc");
			while (const dirent* entry = processes ? readdir(processes) : nullptr)
			{
				if (entry->d_name[0] < '0' || entry->d_name[0] > '9')
					continue;
				char target[PATH_MAX];
				const ssize_t length = readlink(("/proc/" + std::string(entry->d_name) + "/exe").c_str(), target, sizeof(target));
				const std::string program(target, length > 0 ? static_cast<size_t>(length) : 0);
				for (const char* part : {"runtime/", "toolchain/"})
				{
					if (program.rfind(m_folder + part, 0) == 0)
						found = program.substr(m_folder.size());
				}
				if (!found.empty())
					break;
			}
			if (processes)
				closedir(processes);
			return found;
		}

		std::string Why() const { return std::strerror(m_error); }

	private:
		static bool NotThere() { return errno == ENOENT || errno == ENOTDIR; }

		bool Did(int result)
		{
			if (result != 0)
				m_error = errno;
			return result == 0;
		}

		int m_error = 0;
		int m_alone = -1;
#endif
		Path m_folder;
	};

	// The folder a launcher works in, from its own file's path, with its separator at
	// the end: the one it is in; or PS2Native's, where an update has moved it out of
	// there (RootOf). (A game's folder may have any name, and be anywhere.)
	inline Disk::Path WorksIn(const Disk::Path& launcher)
	{
		Disk::Path folder = launcher;
		while (!folder.empty() && folder.back() != '/' && folder.back() != '\\')
			folder.pop_back();
		const Disk::Path root = RootOf(folder);
		Disk files(root);
		return root != folder && Ours(files) ? root : folder;
	}
} // namespace ps2n::put_in_place
