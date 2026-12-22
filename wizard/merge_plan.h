// SPDX-License-Identifier: GPL-3.0-or-later
//
// Which of a game's folder's records its compile merges into the folder's
// captures (wizard/pipeline.cpp, Pipeline::mergeCaptures): a session's folder,
// the record of the game's opening the wizard ran (captures/opening-<time>,
// docs/adr/0080), and what a session had met when the player compiled it at the
// menu over the game (captures/paused-<time>, docs/adr/0082). This is the plain
// rule of it, apart from the Qt that reads the folder and runs the merges, so
// that the unit tests take it (tests/unit/wizard_tests.cpp).
#pragma once

#include <set>
#include <string>
#include <vector>

namespace ps2n::wizard::merge
{
	// The files of a record, as a run writes them (host/main.cpp: a session's
	// when it ends, a compile at the menu's in WritePausedRecord), and as the
	// folder's own captures are named.
	inline const std::vector<std::string>& RecordFiles()
	{
		static const std::vector<std::string> files = {
			"capture.toml", "vu-capture.toml", "iop-capture.toml", "bios-capture.toml", "functions-ran.txt", "iop-functions-ran.txt"};
		return files;
	}

	// Whether the compile merges a record now, and names it in merged.txt:
	// `named`, merged.txt names it already; `holds`, which of RecordFiles() it
	// holds; `folder_holds`, which of them the folder's captures hold.
	//
	// A record that holds none of its files is not merged, nor named. That is
	// a session still being played: the runtime writes its record when it ends.
	// A compile at the menu runs while it is played, and named then, the session
	// would be passed over when its record is written, and what it met after
	// the player's last compile at the menu would never be compiled (ADR 0084).
	//
	// A record named already is not merged again: the folder's captures hold
	// it, and a compile knows within moments whether the last session met
	// anything new. It is merged again where it holds a file the folder's
	// captures lack.
	inline bool Takes(bool named, const std::set<std::string>& holds, const std::set<std::string>& folder_holds)
	{
		if (holds.empty())
			return false;
		if (!named)
			return true;
		for (const std::string& file : holds)
		{
			if (!folder_holds.count(file))
				return true;
		}
		return false;
	}
} // namespace ps2n::wizard::merge
