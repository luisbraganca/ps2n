// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the wizard's first step shows of a newer PS2Native (self_update.h,
// docs/adr/0100): a line that says one is out, waits to be put in place, or has
// just been, with a button for what can be done about it; under it, whether to
// look for one each time the wizard opens. And the window one is fetched and
// unpacked in.

#pragma once

#include "newer_release.h"
#include "wizard_window.h"

#include <QtCore/QString>
#include <QtWidgets/QDialog>
#include <QtWidgets/QWidget>

#include <functional>
#include <optional>

class QCheckBox;
class QLabel;
class QProgressBar;
class QPushButton;

namespace ps2n::wizard
{
	namespace self_update
	{
		class Installer;
	}

	class NewerRow final : public QWidget
	{
		Q_OBJECT

	public:
		explicit NewerRow(const Kit& kit, QWidget* parent = nullptr);

		// The wizard's window is there: says what the launcher left to be said,
		// and with `look` looks for a newer one, where the user has not switched
		// that off. True where a newer PS2Native was just put in place.
		bool WindowIsThere(bool look);

		// For checks: once it has said what there is to say, the wizard's window
		// saved as a picture into `shots` (newer-<version>-1.png); and with
		// `automatic` what it offers done, the window that does it saved too (-2
		// while it fetches, -3 when it has ended), and the wizard closed: 0 where
		// this is the newest, or was restarted for a newer one, 1 where it could
		// not look or install.
		void Check(const QString& shots, bool automatic);

	private:
		void Settled(bool well);
		void Say(const QString& text);
		void Offer(const QString& button, std::function<void()> then);
		void Look(bool asked);
		void Found(const Newer& newer);
		void Waits(const QString& version, const QString& why);
		void Restart();

		Kit m_kit;
		QLabel* m_text;
		QPushButton* m_page;
		QPushButton* m_act;
		QCheckBox* m_look;
		std::function<void()> m_then; // what m_act does
		QString m_version; // the newer one's, for m_page
		QString m_not_installed; // the version that was not installed the last time, and why
		QString m_why;
		bool m_looking = false;

		// For checks.
		bool m_check = false;
		bool m_automatic = false;
		QString m_shots;
	};

	class InstallDialog final : public QDialog
	{
		Q_OBJECT

	public:
		InstallDialog(const Kit& kit, const Newer& newer, QWidget* parent = nullptr);

		// It is fetched and unpacked, and waits to be put in place.
		bool Waits() const { return m_waits; }
		// And PS2Native is to be started again now.
		bool RestartNow() const { return m_restart; }

		// For checks: the window saved as pictures, <shots>-2.png and -3.png, and
		// its button pressed when it has ended.
		void Check(const QString& shots);

		void reject() override;

	private:
		void Ended(bool ok, const QString& error);
		void Shot(const char* number);

		QString m_name; // "PS2Native 0.15"
		QLabel* m_text;
		QLabel* m_stage;
		QProgressBar* m_bar;
		QPushButton* m_restart_button;
		QPushButton* m_close;
		self_update::Installer* m_installer;
		bool m_waits = false;
		bool m_restart = false;

		// For checks.
		bool m_check = false;
		QString m_shots;
	};
} // namespace ps2n::wizard
