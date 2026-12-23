// SPDX-License-Identifier: GPL-3.0-or-later
//
// Which of PS2Native's releases is newer than this one (docs/adr/0100): the
// rules by which the wizard, each time it opens, tells it from GitHub's list of
// them, and which of a release's files this system's PS2Native is. Apart from
// the Qt that fetches and reads the list (self_update.cpp), so that the unit
// tests take them (tests/unit/wizard_tests.cpp).
//
// It is an earlier PS2Native that reads a later one's release by these, so a
// release keeps to them: its tag is "v" and its version, its files are named
// as ArchiveName names them, and GitHub publishes the SHA-256 of each. One that
// an earlier PS2Native could not put in place by itself (put_in_place.h) names
// its files otherwise: the earlier one then says that it is there, and where.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ps2n::wizard
{
	// GitHub's list of the releases, the newest made first, drafts left out for
	// whoever is not signed in. (Its address for "the latest release" leaves
	// pre-releases out, which every version so far is.)
	inline constexpr const char* kReleasesList = "https://api.github.com/repos/luisbraganca/ps2n/releases?per_page=10";
	// A release's files, and its page, each under its tag. They are made from its
	// version: no address is taken from the list.
	inline constexpr const char* kReleaseFiles = "https://github.com/luisbraganca/ps2n/releases/download/";
	inline constexpr const char* kReleasePages = "https://github.com/luisbraganca/ps2n/releases/tag/";

	// 0.2 against 0.10: the numbers between the dots, one after the other. What is
	// no number counts as 0.
	inline int CompareVersions(std::string_view a, std::string_view b)
	{
		const auto next = [](std::string_view& rest) {
			const size_t dot = rest.find('.');
			const std::string_view part = rest.substr(0, dot);
			rest = dot == std::string_view::npos ? std::string_view() : rest.substr(dot + 1);
			int number = 0;
			for (const char c : part)
			{
				if (c < '0' || c > '9' || number > 99999999)
					return 0;
				number = number * 10 + (c - '0');
			}
			return number;
		};
		while (!a.empty() || !b.empty())
		{
			const int x = next(a), y = next(b);
			if (x != y)
				return x < y ? -1 : 1;
		}
		return 0;
	}

	// The version a release's tag names, "v0.15": numbers with dots between them.
	// Empty for any other tag, whose release is passed over.
	inline std::string VersionOfTag(std::string_view tag)
	{
		if (tag.size() < 2 || tag.size() > 32 || tag[0] != 'v')
			return std::string();
		const std::string_view version = tag.substr(1);
		char before = '.';
		for (const char c : version)
		{
			if (c == '.' ? before == '.' : (c < '0' || c > '9'))
				return std::string();
			before = c;
		}
		return before == '.' ? std::string() : std::string(version);
	}

	enum class System
	{
		Windows,
		Linux,
	};
#if defined(_WIN32)
	inline constexpr System kThisSystem = System::Windows;
#else
	inline constexpr System kThisSystem = System::Linux;
#endif

	// The download a release has for a system, as scripts/windows/release.ps1 and
	// scripts/linux/release.sh name it.
	inline std::string ArchiveName(const std::string& version, System system = kThisSystem)
	{
		return "PS2Native-" + version + (system == System::Windows ? "-windows-x64.zip" : "-linux-x64.tar.xz");
	}

	// The SHA-256 of a digest as GitHub writes it, "sha256:" and 64 hexadecimal
	// digits, in lower case; empty for any other.
	inline std::string Sha256Of(std::string_view digest)
	{
		constexpr std::string_view kKind = "sha256:";
		if (digest.substr(0, kKind.size()) != kKind || digest.size() != kKind.size() + 64)
			return std::string();
		std::string hex(digest.substr(kKind.size()));
		for (char& c : hex)
		{
			if (c >= 'A' && c <= 'F')
				c = static_cast<char>(c - 'A' + 'a');
			if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
				return std::string();
		}
		return hex;
	}

	// A release as the list has it.
	struct ReleaseFile
	{
		std::string name;
		uint64_t size = 0;
		std::string digest;
	};
	struct Release
	{
		std::string tag;
		bool draft = false;
		std::vector<ReleaseFile> files; // those uploaded whole
	};

	// One newer than this PS2Native.
	struct Newer
	{
		std::string version;
		// The download this system's PS2Native is put in place from, its size and
		// its SHA-256; no name where the release has none that could be.
		std::string archive;
		uint64_t size = 0;
		std::string sha256;
	};

	// A download is held in memory while it comes, and is a hundred and some
	// megabytes: one of a gigabyte is not PS2Native's.
	inline constexpr uint64_t kLargestDownload = uint64_t(1) << 30;

	// The newest of the releases, where it is newer than `version`. A pre-release
	// counts as any other: every version so far is one.
	inline std::optional<Newer> NewestAfter(const std::vector<Release>& releases, std::string_view version, System system = kThisSystem)
	{
		std::optional<Newer> newest;
		for (const Release& release : releases)
		{
			const std::string its = VersionOfTag(release.tag);
			if (release.draft || its.empty() || CompareVersions(its, newest ? std::string_view(newest->version) : version) <= 0)
				continue;
			newest = Newer();
			newest->version = its;
			for (const ReleaseFile& file : release.files)
			{
				const std::string sha256 = Sha256Of(file.digest);
				if (file.name != ArchiveName(its, system) || sha256.empty() || file.size == 0 || file.size > kLargestDownload)
					continue;
				newest->archive = file.name;
				newest->size = file.size;
				newest->sha256 = sha256;
			}
		}
		return newest;
	}
} // namespace ps2n::wizard
