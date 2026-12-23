// SPDX-License-Identifier: GPL-3.0-or-later
//
// PS2Native brought up to date by itself (docs/adr/0100). Each time it opens the
// wizard looks whether a newer release is there (newer_release.h); at the
// user's word it fetches this system's download of it, holds it to the size and
// the SHA-256 GitHub gives for it, and unpacks it into the update folder of
// PS2Native's own; and PS2Native's launcher puts it in place when it next starts
// (put_in_place.h, where what is in that folder is).
//
// What it asks GitHub for is the list of the releases and the file, and it says
// nothing of the user, of their computer or of their games; it is as trustworthy
// as the download fetched by hand, being the same file from the same place. Only
// the wizard does this: a game's own programs ask nothing of anyone.

#pragma once

#include "newer_release.h"
#include "wizard_window.h"

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QThread>

#include <atomic>
#include <functional>
#include <optional>
#include <vector>

namespace ps2n::wizard::self_update
{
	// For checks (ps2n-wizard --releases): the list of the releases, as
	// releases.json, and their files taken from an address or a folder and not
	// from GitHub.
	void TakeFrom(const QString& where);

	// For checks: options PS2Native is given when it is started again (Restart).
	void PassOn(const QStringList& options);

	// Which PS2Native is in the folder, as its version.txt says; this program's
	// own version where it has none (a build tree).
	QString VersionThere(const Kit& kit);

	// Whether a newer one can be put in place in this folder: it is one a download
	// was unpacked to, with its version.txt and its launcher.
	bool CanInstall(const Kit& kit);

	// The page of a version on GitHub: what is new in it, and its downloads.
	QString PageOf(const QString& version);

	struct Looked
	{
		bool ok = false;
		QString error; // why it could not look
		std::optional<Newer> newer; // none where the one there is the newest
	};

	// Looks for a release newer than `version`, and calls `done` on this thread
	// once it has; for as long as `context` lives.
	void Look(QObject* context, const QString& version, std::function<void(const Looked&)> done);

	// What the launcher left in the update folder (put_in_place.h).
	struct Left
	{
		QString installed_over; // the version a newer one was just put in the place of
		QString waiting; // the version that waits to be put in place
		QString not_installed; // the version that was to be put in place and is not,
		QString why; // and why
	};

	// The wizard's window is there. A newer PS2Native just put in place has come up,
	// by which there is no way back any more (put_in_place.h, CameUp); what the
	// launcher left is read; and, unless one waits to be put in place, the update
	// folder is deleted, out of sight, `context` waiting for that where it ends
	// before.
	Left WindowIsThere(QObject* context, const Kit& kit);

	// Fetches a newer PS2Native and unpacks it, on a thread of its own, so that it
	// waits to be put in place. Whatever goes wrong, or cancelled, it leaves
	// nothing behind and PS2Native as it was.
	class Installer final : public QThread
	{
		Q_OBJECT

	public:
		Installer(const Kit& kit, const Newer& newer, QObject* parent = nullptr);
		~Installer() override;

		void cancel() { m_cancelled = true; }

	signals:
		void stage(const QString& what);
		// Of the download, in bytes; a total of 0 while there is nothing to count.
		void progress(qint64 done, qint64 total);
		// `error` is empty where it was cancelled.
		void ended(bool ok, const QString& error);

	protected:
		void run() override;

	private:
		bool Install(QString* error);
		bool Fetch(const QString& address, std::vector<unsigned char>* data, QString* error);
		bool Unpack(const QString& update, const QString& archive, QString* error);

		Kit m_kit;
		Newer m_newer;
		std::atomic<bool> m_cancelled = false;
	};

	// PS2Native's launcher started, which waits for this program to close, puts
	// what waits in place and starts the wizard again: for this program to end now.
	bool Restart(const Kit& kit, QString* error);

	// The same as this program starts, where it was not that launcher that started it
	// and something is left for it to do, a newer PS2Native to put in place or one to
	// take back: what is there may be parts of both. True where this program is to end.
	bool HandOver(const Kit& kit);

	// For checks, without a window (ps2n-wizard --install): looks for a newer one,
	// fetches it and unpacks it, a line written for each step (standard error). 0
	// when one waits to be put in place, 2 when this is the newest, 1 when it could
	// not.
	int InstallWithoutWindow(const Kit& kit);
} // namespace ps2n::wizard::self_update
