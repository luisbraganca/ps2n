// SPDX-License-Identifier: GPL-3.0-or-later
//
// Games made earlier (docs/adr/0048): a game's folder carries its own copy of
// PS2Native's programs, so one made with an earlier PS2Native keeps the
// programs it was made with. This window lists the game folders of this
// PS2Native's games folder, and of any folder the user adds (an earlier
// PS2Native's folder, a game's folder moved elsewhere), which it remembers, with
// how each one's programs stand to this PS2Native's, and brings those ticked up
// to date (wizard/package.h, BringUpToDate). What that changes of a game is
// compiled again there and then, by the game's own recompile (ps2n-remake --now,
// docs/adr/0100), one game after the other; what is stopped, or cannot be, the
// game compiles before it next starts.

#pragma once

#include "wizard_window.h"

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtWidgets/QDialog>

#include <string>

class QLabel;
class QListWidget;
class QProcess;
class QProgressBar;
class QPushButton;
class QTimer;

namespace ps2n::wizard
{
	// Whether PCSX2's GameDB has the game played with FullVU0SyncHack (a
	// gamefix, which PS2Native fixes at what the GameDB says), which the
	// recompiler decides the game's COP2 instructions with (ADR 0046).
	bool FullVu0Sync(const std::string& serial);

	// Whether the game is played with FullVU0SyncHack: PCSX2's GameDB, or the
	// game's own settings file (`settings`, a path) where the GameDB does not
	// switch it on (ADR 0069).
	bool PlayedWithFullVu0Sync(const std::string& serial, const std::string& settings = {});

	// Whether the game is played with PCSX2's mVU flag hack, which the
	// recompiler decides its COP2 instructions with too (ADR 0069): PCSX2's
	// GameDB where it sets it, otherwise the game's own settings file
	// (`settings`, a path; none: PCSX2's default, on).
	bool PlayedWithFlagHack(const std::string& serial, const std::string& settings = {});

	// Whether the game is played with the EE FPU's clamping mode Full, which its
	// FPU instructions are compiled for (ADR 0069): PCSX2's GameDB where it
	// gives the game a mode, otherwise the game's own settings file (`settings`,
	// a path; none: PCSX2's default, Normal).
	bool PlayedWithFullFpu(const std::string& serial, const std::string& settings = {});

	// VU0's clamp mode the game is played in, by PCSX2's numbers (0 None, 1
	// Normal, 2 Extra, 3 Extra + Preserve Sign), which its VU0 instructions are
	// made for (ADR 0097): PCSX2's GameDB where it gives the game a mode,
	// otherwise the game's own settings file (`settings`, a path; none: PCSX2's
	// default, Normal). -1 where the file's three keys are none of the four
	// modes together.
	int PlayedVu0Clamp(const std::string& serial, const std::string& settings = {});

	// A game's serial from the name of the executable its disc boots, as PCSX2
	// makes it: "SCES_503.61" is SCES-50361.
	QString SerialOf(const QString& boot);

	// How many of the games it knows, those of this kit's games folder and of the
	// folders the user added, have an earlier PS2Native's programs than this kit's.
	// `opening`, as the wizard opens: without the folders on another computer, which
	// may not answer, and the wizard would open that much later.
	int GamesMadeEarlier(const Kit& kit, bool opening);

	// For checks, without a window (ps2n-wizard --update <folder>): every game's
	// folder at `where` that has an earlier PS2Native's programs brought up to
	// date, a line written for each (standard error), and none compiled: each does
	// that itself before it next starts. 0 when none failed.
	int UpdateWithoutWindow(const Kit& kit, const QString& where);

	class UpdateDialog final : public QDialog
	{
		Q_OBJECT

	public:
		explicit UpdateDialog(const Kit& kit, QWidget* parent = nullptr);
		~UpdateDialog() override;

		// The game folders at `where` added to the list (those not in it yet).
		void Add(const QString& where);

		// For checks: the window saved as a picture into `shots` as it is shown
		// (updates-1.png), and with `automatic` those ticked brought up to date and
		// compiled, the window saved while the first is (updates-while.png) and at
		// the end (updates-2.png), and closed.
		void Check(const QString& shots, bool automatic);

		// Closed, or Close pressed: while a game is brought up to date or compiled,
		// that is stopped first.
		void reject() override;

	private:
		void Refresh();
		// Those ticked, one after the other: each given the programs, and then
		// compiled by its own recompile, which writes what it does.
		void BringTicked();
		void Next();
		void Bring();
		void Compile();
		void Read(const QString& line);
		void Compiled(const QString& instead);
		void Ended();
		void Stop();
		void Say(const QString& what);
		void Shot(const QString& name);

		Kit m_kit;
		QStringList m_folders;
		QStringList m_said; // what was done about each, once something was
		QListWidget* m_list = nullptr;
		QLabel* m_status = nullptr;
		QProgressBar* m_bar = nullptr;
		QPushButton* m_add = nullptr;
		QPushButton* m_bring = nullptr;
		QPushButton* m_close = nullptr;

		// While those ticked are brought up to date.
		bool m_busy = false;
		bool m_stopping = false;
		bool m_closing = false; // closed once it has stopped
		QStringList m_queue; // those still to come
		QString m_folder; // the one now
		QString m_title;
		QProcess* m_remake = nullptr; // its own recompile
		QByteArray m_output; // what that wrote and was not read yet
		QString m_ended_with; // what that said last: "ready <folder>", "nothing", "later" or "failed <why>"
		int m_compiled = -1; // how many files of the game's code it said it compiled ("compiled <files>"); -1: it did not say
		QTimer* m_stop = nullptr; // asks it to stop, until it has
		int m_brought = 0, m_failed = 0, m_left = 0; // m_left: of those brought up to date, not compiled yet

		// For checks.
		QString m_shots;
		bool m_automatic = false;
		bool m_shot_while = false;
	};
} // namespace ps2n::wizard
