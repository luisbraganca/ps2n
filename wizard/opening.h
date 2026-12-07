// SPDX-License-Identifier: GPL-3.0-or-later
//
// A new game's opening, run by itself before the game is first played
// (docs/adr/0080): the wizard runs the game from boot with the folder's own
// compiled code, without a window and with no one at the controller, pressing
// START and CROSS now and then (opening_plan.h), for up to about 5 minutes;
// what the game ran there that no compile had seen is written down as a
// played session's is, and the wizard then compiles it. The game's first
// session then finds that code compiled: on the maintainer's sessions, Jak and
// Daxter's in 35.7 s where it took 114.4, Gran Turismo 3's in 18.6 where 54.8.
//
// The run is the kit's runtime with the folder's modules (-modules), on copies
// of all it plays with in work/opening/run: the BIOS image and the images
// beside it, the game's own settings file and patch file, and two memory cards
// made for it, formatted and empty, thrown away after. Nothing of the folder's
// own is written but the record of what it met, captures/opening-<time>, which
// the folder's compiles take as they take a session's (Pipeline::mergeCaptures).
// On Windows the run is on a desktop of its own: a message box of PCSX2's (an
// assertion) waits there, out of anyone's way, until the run is stopped.
#pragma once

#include "opening_plan.h"

#include <QtCore/QDateTime>
#include <QtCore/QObject>
#include <QtCore/QProcess>
#include <QtCore/QString>
#include <QtCore/QTimer>

namespace ps2n::wizard
{
	struct OpeningInput
	{
		QString runtime; // the kit's runtime folder (ps2n-host)
		QString folder; // the game's folder: its modules, its data's settings file and patch file
		QString image; // the disc image
		QString bios; // the BIOS image
		int frames = opening::kFrames;
		int seconds = opening::kSeconds;
	};

	class Opening : public QObject
	{
		Q_OBJECT

	public:
		explicit Opening(QObject* parent = nullptr);
		~Opening() override;

		void start(const OpeningInput& input);
		// Ends the run where it is, as at its frame limit: what it met so far is
		// written down and kept.
		void skip();
		// Stops the run, nothing kept.
		void cancel();
		bool running() const { return m_process != nullptr; }
		// Where the run wrote what it met: captures/opening-<time> in the folder.
		QString record() const { return m_record; }

	Q_SIGNALS:
		// How far the run has got.
		void progress(int frame, int frames);
		// A line for the log.
		void line(const QString& text);
		// Done: whether what it met is written down in record(), or why not.
		void finished(bool ok, const QString& error);

	private:
		bool prepare(QString* error);
		void onOutput();
		void onFinished(int code, QProcess::ExitStatus status);
		void fail(const QString& error);
		void stopFile();

		OpeningInput m_in;
		QString m_run; // work/opening/run
		QString m_record; // captures/opening-<time>
		QProcess* m_process = nullptr;
		QTimer m_watch; // a run that says nothing for too long, or runs too long, is stopped
		QDateTime m_started;
		QDateTime m_heard;
		opening::Quiet m_quiet;
		bool m_stop_written = false;
		bool m_killed = false;
		bool m_cancelled = false;
		QByteArray m_pending; // output not yet a whole line
		void* m_desktop = nullptr; // Windows: the desktop the run is on
	};
} // namespace ps2n::wizard
