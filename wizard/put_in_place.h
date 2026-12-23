// SPDX-License-Identifier: GPL-3.0-or-later
//
// A newer PS2Native put in the place of the one in its folder (docs/adr/0100).
// The wizard fetches a release and unpacks it into the folder's update folder
// (self_update.cpp). A program that runs cannot be replaced on Windows, so the
// newer one is put in place when PS2Native next starts, by its launcher
// (host/launcher.cpp, wizard/launcher_main.cpp), before it starts the wizard:
// the parts of the PS2Native there are moved out and those of the newer one in,
// all of them, or, where one cannot be moved, none, and the PS2Native there is
// as it was. So it is too where the newer one's wizard does not come up. The
// games in the folder and PCSX2's archive of patches are no part of either, and
// are never touched.
//
// In PS2Native's folder:
//
//   version.txt               which PS2Native is there
//   update/about-this-folder.txt
//                             says that the update folder is PS2Native's own:
//                             written first by the wizard, and taken away last. A
//                             folder of that name without it is its user's, and
//                             nothing in it is read, changed or deleted
//   update/new/PS2Native      the newer one, as its download holds it
//   update/ready.txt          written last by the wizard: from= the version it
//                             was fetched over, to= its own, and a part= for
//                             each file and folder at its root. Taken away when
//                             it has been put in place, or when a later start
//                             takes the moves back: it is not tried again then,
//                             what was unpacked of it may have been written over
//   update/moves.txt          the moves, a line each, and from= and to=, written
//                             down before the first is made. While it is there,
//                             what is at the folder's root may be parts of both,
//                             or a newer one that has not come up yet: the next
//                             start takes the moves back before anything else,
//                             and nothing is started until it has. The newer
//                             one's wizard empties it once its window is there,
//                             and then deletes it: there is no way back from then
//                             on
//   update/old                the parts moved out (or update/old-2, and so on)
//   update/installed.txt      from= and to=, written when all are in, for the
//                             newer one's wizard to say so
//   update/not-installed.txt  from=, to=, and why= the newer one is not in place
//   update/starting.lock      held by the launcher that works in the folder, one at
//                             a time, until it ends
//   update/in-use.lock        likewise by the wizard's window that fetches one
//
// Its user may unpack a PS2Native over the folder by hand at any time, whatever an
// update left there, and that one stays, whole. version.txt tells it, which is
// moved last: where it says the newer version, and the one that was unpacked is
// still in update/new, no move brought it.
//
// The launcher that does this is the earlier PS2Native's, what it leaves is read
// by the later one's wizard, and a start cut short may be taken back by either's
// launcher: a later version keeps all of this as it is, or names its downloads
// otherwise (newer_release.h).
//
// The rules alone, the files themselves behind `Files` (put_in_place_disk.h has
// those on a disk) and the wizard behind `System` (Start, below), so that the
// unit tests can have every one of the steps fail, and every one be the last
// (tests/unit/wizard_tests.cpp). `Files` has, for names in PS2Native's folder
// with '/' between folders:
//
//   There Look(name)             whether a file or a folder is there, if the system
//                                can tell
//   bool Move(from, to)          a file, or a folder whole; `to` is not there
//   bool MakeFolder(name)
//   bool Remove(name)            a file; true where there is none
//   bool Read(name, text)        a file whole, and nothing where there is none; false
//                                where it cannot be read
//   bool Write(name, text)       a file made anew, on the disk when it returns
//   bool Same(a, b)              two files that hold the same
//   void Settle()                what was moved is on the disk itself, before
//                                anything done after this is
//   bool Alone()                 no other start of PS2Native works in the folder,
//                                and from now on none does until this one ends
//   std::string Running()        a program of the runtime's or the toolchain's
//                                that runs, whose folder both systems may move
//                                all the same, away from under it; empty: none
//   std::string Why()            what the system says of the last that failed
#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace ps2n::put_in_place
{
	inline constexpr const char* kVersion = "version.txt";
	inline constexpr const char* kFolder = "update";
	inline constexpr const char* kOurs = "update/about-this-folder.txt";
	inline constexpr const char* kNew = "update/new/PS2Native";
	inline constexpr const char* kReady = "update/ready.txt";
	inline constexpr const char* kMoves = "update/moves.txt";
	inline constexpr const char* kOld = "update/old";
	inline constexpr const char* kInstalled = "update/installed.txt";
	inline constexpr const char* kNotInstalled = "update/not-installed.txt";
	inline constexpr const char* kStarting = "update/starting.lock";

	// What this version has at the root of its folder (scripts/windows/kit.ps1,
	// scripts/linux/kit.sh), in the order it is moved: the runtime first, of which
	// the most may be in use, then as late as it can be the launcher, and last
	// version.txt.
#ifdef _WIN32
	inline constexpr const char* kLauncher = "PS2Native.exe";
	inline const std::vector<std::string> kOwnParts = {"runtime", "toolchain", "licences", "make-game.ps1", "README.txt", kLauncher, kVersion};
#else
	inline constexpr const char* kLauncher = "PS2Native";
	inline const std::vector<std::string> kOwnParts = {"runtime", "toolchain", "licences", "qt.conf", "README.txt", kLauncher, kVersion};
#endif

	// What the wizard starts the launcher with to be started again with a newer
	// PS2Native put in place: the launcher then gives the wizard longer to close.
	inline constexpr const char* kRestarted = "--restarted";

	// Set in the environment of the wizard a launcher starts. One started without
	// it, as by Windows' taskbar, which keeps the program whose window it is and not
	// its launcher, leaves to the launcher what waits for that
	// (self_update.h, HandOver).
	inline constexpr const char* kLaunched = "PS2N_LAUNCHED";

	// PS2Native's folder, from the one a launcher's own file is in, with a separator
	// at the end of each: that one, or where it is update/old, the one that is in. Its
	// user starts it from there where the computer was switched off between the
	// launcher's own two moves; and on Linux a program that runs is told where its
	// file has been moved to since.
	template <class String>
	String RootOf(const String& folder)
	{
		// The name before the separator that is before `at`, which is then where it begins.
		size_t at = folder.size();
		const auto last_name = [&]() {
			std::string name;
			for (at -= at > 0 ? 1 : 0; at > 0 && folder[at - 1] != '/' && folder[at - 1] != '\\'; at--)
				name.insert(name.begin(), static_cast<unsigned>(folder[at - 1]) < 0x80u ? static_cast<char>(folder[at - 1]) : '?');
			return name;
		};
		const std::string old = last_name();
		const bool moved_out = old == "old" || (old.size() > 4 && old.rfind("old-", 0) == 0 && old.find_first_not_of("0123456789", 4) == std::string::npos);
		return moved_out && last_name() == kFolder ? folder.substr(0, at) : folder;
	}

	// Whether something is there. What the system cannot tell, as of a folder on
	// a network that does not answer for a moment, is no answer.
	enum class There
	{
		No,
		Yes,
		Unknown,
	};

	// What at the folder's root is the user's, or the update's own.
	inline bool NeverAPart(const std::string& name)
	{
		return name.empty() || name == "." || name == ".." || name == "games" || name == "patches" || name == kFolder ||
			   name.find_first_of("/\\\t\r\n") != std::string::npos;
	}

	// What ready.txt, moves.txt, installed.txt and not-installed.txt say.
	struct Note
	{
		std::string from; // the version that was in the folder
		std::string to; // the newer one
		std::vector<std::string> parts; // ready.txt: what the newer one has at its root
		std::string why; // not-installed.txt: in the user's words
	};

	inline std::vector<std::string> Lines(const std::string& text)
	{
		std::vector<std::string> lines;
		for (size_t start = 0; start < text.size();)
		{
			size_t end = text.find('\n', start);
			if (end == std::string::npos)
				end = text.size();
			std::string line = text.substr(start, end - start);
			while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
				line.pop_back();
			if (!line.empty() && line.front() != '#')
				lines.push_back(line);
			start = end + 1;
		}
		return lines;
	}

	inline Note ReadNote(const std::string& text)
	{
		Note note;
		for (const std::string& line : Lines(text))
		{
			if (line.rfind("from=", 0) == 0)
				note.from = line.substr(5);
			else if (line.rfind("to=", 0) == 0)
				note.to = line.substr(3);
			else if (line.rfind("part=", 0) == 0)
				note.parts.push_back(line.substr(5));
			else if (line.rfind("why=", 0) == 0)
				note.why = line.substr(4);
		}
		return note;
	}

	inline std::string WriteNote(const Note& note)
	{
		std::string text = "from=" + note.from + "\nto=" + note.to + "\n";
		for (const std::string& part : note.parts)
			text += "part=" + part + "\n";
		if (!note.why.empty())
		{
			std::string why = note.why;
			std::replace(why.begin(), why.end(), '\n', ' ');
			text += "why=" + why + "\n";
		}
		return text;
	}

	// What moves.txt says.
	struct Moves
	{
		struct One
		{
			std::string from, to;
			bool in = false; // a part of the newer one's moved in, or else one of the earlier one's moved out
		};
		std::vector<One> all; // in the order they are made
		Note note; // from and to

		// What comes in the place of a part moved out; null where nothing does.
		const One* InThePlaceOf(const One& out) const
		{
			const auto found = std::find_if(all.begin(), all.end(), [&out](const One& one) { return one.in && one.to == out.from; });
			return found == all.end() ? nullptr : &*found;
		}
	};

	inline Moves ReadMoves(const std::string& text)
	{
		Moves moves;
		for (const std::string& line : Lines(text))
		{
			const size_t tab = line.find('\t');
			if (tab != std::string::npos)
				moves.all.push_back({line.substr(0, tab), line.substr(tab + 1), line.rfind(std::string(kNew) + "/", 0) == 0});
		}
		moves.note = ReadNote(text);
		return moves;
	}

	// (The versions at its end: one cut short while it was written has none.)
	inline std::string WriteMoves(const Moves& moves)
	{
		std::string text;
		for (const Moves::One& one : moves.all)
			text += one.from + "\t" + one.to + "\n";
		return text + WriteNote({moves.note.from, moves.note.to, {}, {}});
	}

	enum class Outcome
	{
		Nothing, // none waits to be put in place
		Done, // it is in place, and its wizard has yet to come up
		NotNow, // something could not be moved: all is as it was, and the next start tries again
		Dropped, // what waited is not whole, or was fetched over another version than the one there: all is as it was
		Back, // one put in place earlier did not come up, or not all of it was: the one before it is there again
		Stuck, // what an earlier start had moved could not be taken back: nothing is to be started from the folder
		Busy, // another start is at work in the folder: likewise
	};

	struct Result
	{
		Outcome outcome = Outcome::Nothing;
		Note note; // from and to; and why, but where it is done or there is nothing
	};

	inline Result With(Result result, Outcome outcome, const std::string& why)
	{
		result.outcome = outcome;
		result.note.why = why;
		return result;
	}

	template <class Files>
	std::string CouldNot(Files& files, const std::string& name, const char* what)
	{
		return name + " could not be " + what + " (" + files.Why() + ")";
	}

	// Whether the update folder is PS2Native's own.
	template <class Files>
	bool Ours(Files& files)
	{
		std::string text;
		return files.Read(kOurs, &text) && !text.empty();
	}

	// Whether the newer PS2Native is at the folder's root, whole: each part of its own
	// moved in, and none left there that it has no more.
	template <class Files>
	bool AllMade(Files& files, const Moves& moves)
	{
		return std::all_of(moves.all.begin(), moves.all.end(), [&](const Moves::One& one) {
			if (one.in)
				return files.Look(one.to) == There::Yes && files.Look(one.from) == There::No;
			return moves.InThePlaceOf(one) || files.Look(one.from) == There::No;
		});
	}

	// The moves taken back, as far as they were made, the last first: the PS2Native
	// that was there is there again, whole, and moves.txt gone. False where that
	// cannot be, and *why: moves.txt stays, for the next try.
	template <class Files>
	bool TakeBack(Files& files, const Moves& moves, std::string* why)
	{
		// False where it cannot be told, and *why.
		const auto look = [&](const std::string& name, bool* there) {
			const There seen = files.Look(name);
			*there = seen == There::Yes;
			if (seen == There::Unknown)
				*why = CouldNot(files, name, "looked for");
			return seen != There::Unknown;
		};
		// Each part of it is somewhere, before the first is moved: at the root, not moved
		// out yet, or where it was moved to.
		for (const Moves::One& one : moves.all)
		{
			if (one.in)
				continue;
			const Moves::One* const other = moves.InThePlaceOf(one);
			bool out = false, at_root = false, other_waits = true;
			if (!look(one.to, &out) || !look(one.from, &at_root) || (other && !look(other->from, &other_waits)))
				return false;
			if (!out && (!at_root || !other_waits))
			{
				*why = one.to + " is gone";
				return false;
			}
		}
		for (size_t i = moves.all.size(); i-- > 0;)
		{
			const Moves::One& one = moves.all[i];
			bool made = false, back = false;
			if (!look(one.to, &made) || !look(one.from, &back))
				return false;
			// Not there: never made, or taken back already. Both there: never made
			// either, or someone put another in its place by hand since, which stays.
			if (!made || back)
				continue;
			if (!files.Move(one.to, one.from))
			{
				*why = CouldNot(files, one.to, "moved back");
				return false;
			}
		}
		files.Settle();
		if (files.Remove(kMoves))
			return true;
		*why = CouldNot(files, kMoves, "deleted");
		return false;
	}

	// What a start had moved taken back, where moves.txt is there. Nothing: it is not, or
	// its user has put another version there by hand since. Back: the one before is there
	// again, and it is said that the newer one did not come up, `why` where that is known.
	// `own`: this very start had, a moment ago, and what waits is whole still.
	template <class Files>
	Result Undo(Files& files, const std::string& why, bool own = false)
	{
		Result result;
		if (files.Look(kMoves) == There::No)
			return result;
		std::string text, version;
		if (!files.Read(kMoves, &text))
			return With(result, Outcome::Stuck, CouldNot(files, kMoves, "read"));
		const Moves moves = ReadMoves(text);
		const auto done = [&]() { return files.Remove(kMoves) ? result : With(result, Outcome::Stuck, CouldNot(files, kMoves, "deleted")); };
		// Cut short while it was written, before the first move; or emptied by the newer
		// one, which came up.
		if (moves.note.to.empty())
			return done();
		result.note = moves.note;
		if (const std::string running = files.Running(); !running.empty())
			return With(result, Outcome::Stuck, running + " is running");
		if (!files.Read(kVersion, &version))
			return With(result, Outcome::Stuck, CouldNot(files, kVersion, "read"));

		// Another PS2Native unpacked over the folder by hand since is the one there now,
		// and it stays: a third version, or the newer one, whose version.txt no move
		// brought. (The earlier one again, as this makes it whole in any case.)
		const std::string unpacked = std::string(kNew) + "/" + kVersion;
		const There waits = files.Look(unpacked);
		if (waits == There::Unknown)
			return With(result, Outcome::Stuck, CouldNot(files, unpacked, "looked for"));
		const std::vector<std::string> there = Lines(version);
		// What waited then may have been written over since.
		if (!own && !files.Remove(kReady))
			return With(result, Outcome::Stuck, CouldNot(files, kReady, "deleted"));
		if (!there.empty() && there.front() != moves.note.from && (there.front() != moves.note.to || waits == There::Yes))
			return done();

		std::string why_not;
		if (!TakeBack(files, moves, &why_not))
			return With(result, Outcome::Stuck, why_not);
		files.Remove(kInstalled);
		return With(result, Outcome::Back,
			!why.empty()        ? why :
			waits == There::Yes ? "putting it in place was cut short" :
								  "its window had not come up when PS2Native was started again");
	}

	// Puts the newer PS2Native that waits in the folder in place, where one does.
	// `own`: the parts the launcher's own version has at the folder's root, in the
	// order they are moved, its own program and version.txt last: one of them that
	// the newer version has no more is moved out too. What else stands where a part
	// of the newer one goes is someone's, and nothing is moved. `wait`, as AtStart has
	// it: for what this moved itself and cannot move back at once.
	template <class Files, class Wait>
	Result PutInPlace(Files& files, const std::vector<std::string>& own, Wait wait)
	{
		// (With neither there, what is at the root is whole, whatever another start does.)
		if (!Ours(files) || (files.Look(kReady) == There::No && files.Look(kMoves) == There::No))
			return {};
		// Two starts at once, each waiting for the same: one of them moves things, and
		// the other finds it done.
		if (!files.Alone())
			return With({}, Outcome::Busy, "another start of PS2Native is at work in its folder");

		// A start cut short is taken back first, whatever it had come to.
		Result result = Undo(files, {});
		if (result.outcome != Outcome::Nothing || files.Look(kReady) == There::No)
			return result;
		std::string text, version;
		if (!files.Read(kReady, &text))
			return With(result, Outcome::NotNow, CouldNot(files, kReady, "read"));
		const Note ready = ReadNote(text);
		result.note = {ready.from, ready.to, {}, {}};

		// The wizard that asked for this may still be closing, or another be open.
		if (const std::string running = files.Running(); !running.empty())
			return With(result, Outcome::NotNow, running + " is running");

		// Fetched over the PS2Native that is there, and whole.
		if (!files.Read(kVersion, &version))
			return With(result, Outcome::NotNow, CouldNot(files, kVersion, "read"));
		const auto dropped = [&](const std::string& why) {
			files.Remove(kReady);
			return With(result, Outcome::Dropped, why);
		};
		const std::vector<std::string> there = Lines(version);
		// (Another version unpacked over the folder by hand since, the newer one it may be:
		// what waits has had its day, and its user needs no telling.)
		if (!ready.from.empty() && !there.empty() && there.front() != ready.from)
		{
			files.Remove(kReady);
			return {};
		}
		if (ready.from.empty() || ready.to.empty() || ready.parts.empty() || there.empty())
			return dropped("what was written down of it, or version.txt, is not whole");
		const auto comes = [&ready](const std::string& name) { return std::find(ready.parts.begin(), ready.parts.end(), name) != ready.parts.end(); };
		std::vector<std::string> needed(own.end() - 2, own.end());
		needed.insert(needed.end(), ready.parts.begin(), ready.parts.end());
		for (const std::string& part : needed)
		{
			if (NeverAPart(part) || !comes(part) || files.Look(std::string(kNew) + "/" + part) == There::No)
				return dropped("what was unpacked of it is not whole (" + part + ")");
		}

		// The parts in the order they are moved: this version's, and before the
		// launcher itself those only the newer one has.
		std::vector<std::string> names = own;
		for (const std::string& part : ready.parts)
		{
			if (std::find(names.begin(), names.end(), part) == names.end())
				names.insert(names.end() - 2, part);
		}

		// Where those moved out go: a folder that has none of them yet.
		std::string old = kOld;
		const auto taken = [&files, &names](const std::string& folder) {
			return std::any_of(names.begin(), names.end(), [&](const std::string& name) { return files.Look(folder + "/" + name) != There::No; });
		};
		for (int i = 2; taken(old); i++)
		{
			if (i > 100)
				return With(result, Outcome::NotNow, std::string(kOld) + " is in the way");
			old = std::string(kOld) + "-" + std::to_string(i);
		}

		Moves moves;
		moves.note = result.note;
		for (const std::string& name : names)
		{
			const std::string incoming = std::string(kNew) + "/" + name;
			const There is_there = files.Look(name);
			if (is_there == There::Unknown)
				return With(result, Outcome::NotNow, CouldNot(files, name, "looked for"));
			// The same file, as the launcher itself is from most versions to the
			// next, stays where it is.
			if (comes(name) && is_there == There::Yes && files.Same(incoming, name))
				continue;
			if (is_there == There::Yes)
			{
				if (std::find(own.begin(), own.end(), name) == own.end())
					return With(result, Outcome::NotNow, name + " in PS2Native's folder is in the way, and is not PS2Native's");
				moves.all.push_back({name, old + "/" + name, false});
			}
			if (comes(name))
				moves.all.push_back({incoming, name, true});
		}

		if (files.Look(old) != There::Yes && !files.MakeFolder(old))
			return With(result, Outcome::NotNow, CouldNot(files, old, "made"));
		// Written down whole first, so that nothing but the moves themselves is
		// between the first and the last.
		std::string why;
		if (!files.Write(kMoves, WriteMoves(moves)))
			why = CouldNot(files, kMoves, "written");
		for (size_t i = 0; i < moves.all.size() && why.empty(); i++)
		{
			const Moves::One& one = moves.all[i];
			if (files.Look(one.to) != There::No || !files.Move(one.from, one.to))
				why = CouldNot(files, one.from, "moved");
		}
		// With ready.txt gone it is done.
		if (why.empty())
		{
			files.Settle();
			files.Remove(kNotInstalled);
			if (!files.Write(kInstalled, WriteNote(result.note)))
			{
				why = CouldNot(files, kInstalled, "written");
			}
			else if (!files.Remove(kReady))
			{
				why = CouldNot(files, kReady, "deleted");
			}
			else
			{
				result.outcome = Outcome::Done;
				return result;
			}
		}
		// Not all of it: what was moved goes back, and what waits waits on. (A file of it may
		// be open for a moment, as a virus scanner has one that has just run.)
		Result back;
		do
			back = Undo(files, why, true);
		while (back.outcome == Outcome::Stuck && wait(back.outcome));
		return back.outcome == Outcome::Stuck ? back : With(result, Outcome::NotNow, why);
	}

	// What a launcher does before it starts the wizard: the newer PS2Native that
	// waits put in place, tried again for as long as something is in the way and
	// `wait`, which is told the outcome and waits a moment, says so. Where it is not
	// in place, not-installed.txt says why, for the wizard to say.
	template <class Files, class Wait>
	Result AtStart(Files& files, const std::vector<std::string>& own, Wait wait)
	{
		Result result = PutInPlace(files, own, wait);
		while ((result.outcome == Outcome::NotNow || result.outcome == Outcome::Stuck || result.outcome == Outcome::Busy) && wait(result.outcome))
			result = PutInPlace(files, own, wait);
		if (result.outcome == Outcome::NotNow || result.outcome == Outcome::Dropped || result.outcome == Outcome::Back)
			files.Write(kNotInstalled, WriteNote(result.note));
		return result;
	}

	// The newer one's wizard has its window up. True where moves.txt is gone, by which
	// the launcher knows it, and with which the way back is. It stays where what is
	// there is not all of the newer one, its wizard having been started by hand among
	// moves half made: the next start takes them back.
	template <class Files>
	bool CameUp(Files& files)
	{
		std::string text;
		// (Empty on the disk itself before anything it could take back is deleted.)
		return files.Look(kMoves) == There::No ||
			   (files.Read(kMoves, &text) && AllMade(files, ReadMoves(text)) && files.Write(kMoves, {}) && files.Remove(kMoves));
	}

	// How a start of PS2Native goes on.
	struct Next
	{
		enum class Do
		{
			StartWizard, // the one there, which is whole
			Nothing, // the newer one's wizard is up, or may still come up
			Say, // nothing can be started: why
		};
		Do what = Do::StartWizard;
		std::string why;
	};

	// A whole start of PS2Native but for the wizard started last: a newer one put in
	// place where one waits, its wizard started and watched until its window is there,
	// and the PS2Native that was there put back where it ends before. `restarted`: by
	// a wizard that is closing. `System` has the time and that wizard:
	//
	//   void Moment()                a tenth of a second passes
	//   bool StartWizard(why)        the newer one's wizard is started; or not, and *why
	//   bool Ended(why)              it has ended, and *why says how
	template <class Files, class System>
	Next Start(Files& files, const std::vector<std::string>& own, bool restarted, System& system)
	{
		constexpr int kSecond = 10;
		// For another start, longer than one takes. For what is in use, longer where nothing
		// can be started until it is free than where the PS2Native there can be.
		int waited = 0;
		bool busy = false;
		const auto wait = [&](Outcome outcome) {
			if (busy && outcome != Outcome::Busy)
				waited = 0;
			busy = outcome == Outcome::Busy;
			if (waited++ >= (busy ? 120 : restarted ? 30 : outcome == Outcome::Stuck ? 10 : 2) * kSecond)
				return false;
			system.Moment();
			return true;
		};

		Result result = AtStart(files, own, wait);
		if (result.outcome == Outcome::Done)
		{
			std::string why;
			bool ended = !system.StartWizard(&why);
			for (int i = 0; i < 60 * kSecond && !ended && files.Look(kMoves) != There::No; i++)
			{
				system.Moment();
				ended = system.Ended(&why);
			}
			// (After a minute it may still come up. Where it does not, the next start puts the
			// one before it back.)
			if (!ended)
				return {Next::Do::Nothing, {}};
			waited = 0;
			do
				result = Undo(files, why);
			while (result.outcome == Outcome::Stuck && wait(result.outcome));
			// (It had come up, and its user has closed it already.)
			if (result.outcome == Outcome::Nothing)
				return {Next::Do::Nothing, {}};
			if (result.outcome == Outcome::Back)
				files.Write(kNotInstalled, WriteNote(result.note));
		}
		if (result.outcome == Outcome::Busy)
			return {Next::Do::Say, "An earlier start of PS2Native is still at work on an update of it. Restart the computer, and start PS2Native again."};
		if (result.outcome != Outcome::Stuck)
			return {};
		return {Next::Do::Say,
			"PS2Native's last update did not finish. It has to be undone before PS2Native can start, and that could not be done yet: " +
				result.note.why +
				".\n\nClose every window of PS2Native and whatever else has its folder open, or restart the computer, and start PS2Native again. "
				"If that does not help, delete the folder \"update\" in PS2Native's folder, and unpack a download of PS2Native over the rest of "
				"it: your games stay as they are."};
	}
} // namespace ps2n::put_in_place
