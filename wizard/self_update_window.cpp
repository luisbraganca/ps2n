// SPDX-License-Identifier: GPL-3.0-or-later

#include "self_update_window.h"

#include "own_settings.h"
#include "self_update.h"

#include <QtCore/QDir>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <utility>

namespace ps2n::wizard
{
	namespace
	{
		// A download's size, in the megabytes a browser shows.
		QString Megabytes(qint64 bytes)
		{
			return QObject::tr("%1 MB").arg((bytes + (1 << 19)) >> 20);
		}
	} // namespace

	NewerRow::NewerRow(const Kit& kit, QWidget* parent)
		: QWidget(parent)
		, m_kit(kit)
	{
		auto* layout = new QVBoxLayout(this);
		layout->setContentsMargins(0, 0, 0, 0);
		auto* row = new QHBoxLayout;
		m_text = new QLabel(this);
		m_text->setTextFormat(Qt::RichText);
		m_text->setWordWrap(true);
		row->addWidget(m_text, 1);
		m_page = new QPushButton(tr("What is new"), this);
		m_page->setToolTip(tr("Its page on GitHub, in your browser."));
		row->addWidget(m_page);
		m_act = new QPushButton(this);
		row->addWidget(m_act);
		layout->addLayout(row);
		m_look = new QCheckBox(tr("Look for a newer PS2Native each time this opens"), this);
		m_look->setToolTip(tr("Asks GitHub for the list of PS2Native's releases, and says nothing of you, your computer or your games."));
		m_look->setChecked(OwnSettings()->value(QString::fromLatin1(kSettingLook), true).toBool());
		layout->addWidget(m_look);
		Say(QString());

		connect(m_page, &QPushButton::clicked, this, [this]() { QDesktopServices::openUrl(QUrl(self_update::PageOf(m_version))); });
		connect(m_act, &QPushButton::clicked, this, [this]() {
			// (It may offer something else before it returns.)
			const std::function<void()> then = m_then;
			if (then)
				then();
		});
		connect(m_look, &QCheckBox::toggled, this, [this](bool look) {
			OwnSettings()->setValue(QString::fromLatin1(kSettingLook), look);
			// Switched on, it looks at once. (Not over one that is there to be
			// installed already.)
			if (look && !m_then)
				Look(true);
		});
	}

	bool NewerRow::WindowIsThere(bool look)
	{
		const self_update::Left left = self_update::WindowIsThere(this, m_kit);
		m_not_installed = left.not_installed;
		m_why = left.why;
		if (!left.waiting.isEmpty())
		{
			Waits(left.waiting, left.not_installed == left.waiting ? left.why : QString());
			Settled(m_why.isEmpty());
			return false;
		}
		if (!left.installed_over.isEmpty())
			Say(tr("<b>This is PS2Native %1 now.</b> It was %2.").arg(self_update::VersionThere(m_kit).toHtmlEscaped(), left.installed_over.toHtmlEscaped()));
		else if (!left.not_installed.isEmpty())
			Say(tr("<b>PS2Native %1 was not installed:</b> %2.").arg(left.not_installed.toHtmlEscaped(), left.why.toHtmlEscaped()));
		if (look && m_look->isChecked())
			Look(false);
		else
			Settled(true);
		return !left.installed_over.isEmpty();
	}

	// Its line, with nothing to be done about it; nothing at all where the text is
	// empty.
	void NewerRow::Say(const QString& text)
	{
		m_text->setText(text);
		m_text->setVisible(!text.isEmpty());
		m_page->hide();
		m_act->hide();
		m_then = nullptr;
	}

	void NewerRow::Offer(const QString& button, std::function<void()> then)
	{
		m_act->setText(button);
		m_act->show();
		m_then = std::move(then);
	}

	// Asked for by the user it says what it finds; each time the wizard opens, only
	// where a newer one is out.
	void NewerRow::Look(bool asked)
	{
		if (m_looking)
			return;
		m_looking = true;
		if (asked)
			Say(tr("Looking for a newer PS2Native..."));
		const QString version = self_update::VersionThere(m_kit);
		self_update::Look(this, version, [this, asked, version](const self_update::Looked& looked) {
			m_looking = false;
			// (Switched off meanwhile.)
			if (!m_look->isChecked())
			{
				if (asked)
					Say(QString());
			}
			else if (looked.newer)
				Found(*looked.newer);
			else if (asked)
				Say(looked.ok ? tr("PS2Native %1 is the newest.").arg(version.toHtmlEscaped()) :
								tr("Whether a newer PS2Native is out could not be seen: %1.").arg(looked.error.toHtmlEscaped()));
			Settled(looked.ok);
		});
	}

	void NewerRow::Found(const Newer& newer)
	{
		m_version = QString::fromStdString(newer.version);
		const bool can = !newer.archive.empty() && self_update::CanInstall(m_kit);
		QString text = tr("<b>PS2Native %1 is out.</b> This is %2.").arg(m_version.toHtmlEscaped(), self_update::VersionThere(m_kit).toHtmlEscaped());
		if (m_not_installed == m_version && !m_why.isEmpty())
			text += tr(" It was not installed the last time: %1.").arg(m_why.toHtmlEscaped());
		if (!can)
			text += tr(" It is installed by hand: its page has it.");
		Say(text);
		m_page->show();
		if (!can)
			return;
		Offer(tr("Install (%1)").arg(Megabytes(static_cast<qint64>(newer.size))), [this, newer]() {
			InstallDialog dialog(m_kit, newer, this);
			if (m_check && m_automatic)
				dialog.Check(m_shots);
			dialog.exec();
			if (dialog.Waits())
				Waits(m_version, QString());
			if (dialog.RestartNow())
				Restart();
			else if (m_check && m_automatic)
				QCoreApplication::exit(1);
		});
	}

	void NewerRow::Waits(const QString& version, const QString& why)
	{
		m_version = version;
		Say(why.isEmpty() ? tr("<b>PS2Native %1 is ready.</b> It is put in place when PS2Native next starts.").arg(version.toHtmlEscaped()) :
							tr("<b>PS2Native %1 is ready, but could not be put in place:</b> %2. Close any other window of PS2Native, then restart.")
								.arg(version.toHtmlEscaped(), why.toHtmlEscaped()));
		m_page->show();
		Offer(tr("Restart now"), [this]() { Restart(); });
	}

	void NewerRow::Restart()
	{
		QString error;
		if (self_update::Restart(m_kit, &error))
			QCoreApplication::exit(0);
		else
			Say(error.toHtmlEscaped());
	}

	void NewerRow::Check(const QString& shots, bool automatic)
	{
		m_check = true;
		m_automatic = automatic;
		if (!shots.isEmpty())
		{
			QDir().mkpath(shots);
			m_shots = QDir(shots).filePath(QStringLiteral("newer-") + self_update::VersionThere(m_kit));
		}
	}

	// For checks: it has said what there is to say, all being `well`.
	void NewerRow::Settled(bool well)
	{
		if (!m_check)
			return;
		// (Drawn first; and not over the window of the games made earlier.)
		QTimer::singleShot(500, this, [this, well]() {
			if (QApplication::activeModalWidget())
			{
				Settled(well);
				return;
			}
			if (!m_shots.isEmpty())
				window()->grab().save(m_shots + QStringLiteral("-1.png"));
			if (!m_automatic)
				return;
			// (Not again what went wrong the last time.)
			if (m_then && m_why.isEmpty())
				m_act->click();
			else
				QCoreApplication::exit(well && m_why.isEmpty() ? 0 : 1);
		});
	}

	InstallDialog::InstallDialog(const Kit& kit, const Newer& newer, QWidget* parent)
		: QDialog(parent)
		, m_name(QStringLiteral("PS2Native ") + QString::fromStdString(newer.version))
	{
		setWindowTitle(tr("Installing %1").arg(m_name));
		auto* layout = new QVBoxLayout(this);
		m_text = new QLabel(tr("%1 is fetched from GitHub, checked, and unpacked beside this one. It is put in place when PS2Native next "
							   "starts. Your games, their saves and their settings stay as they are.")
								.arg(m_name),
			this);
		m_text->setWordWrap(true);
		layout->addWidget(m_text);
		m_bar = new QProgressBar(this);
		m_bar->setRange(0, 0);
		layout->addWidget(m_bar);
		m_stage = new QLabel(this);
		layout->addWidget(m_stage);
		layout->addStretch(1);
		auto* buttons = new QHBoxLayout;
		buttons->addStretch(1);
		m_restart_button = new QPushButton(tr("Restart now"), this);
		m_restart_button->hide();
		buttons->addWidget(m_restart_button);
		m_close = new QPushButton(tr("Cancel"), this);
		buttons->addWidget(m_close);
		layout->addLayout(buttons);
		setMinimumWidth(520);

		connect(m_close, &QPushButton::clicked, this, &QDialog::reject);
		connect(m_restart_button, &QPushButton::clicked, this, [this]() {
			m_restart = true;
			accept();
		});

		m_installer = new self_update::Installer(kit, newer, this);
		connect(m_installer, &self_update::Installer::stage, this, [this](const QString& what) { m_stage->setText(what); });
		connect(m_installer, &self_update::Installer::progress, this, [this](qint64 done, qint64 total) {
			// (In kilobytes: a progress bar counts in 32 bits.)
			m_bar->setRange(0, static_cast<int>(total >> 10));
			m_bar->setValue(static_cast<int>(done >> 10));
			if (total > 0)
				m_stage->setText(tr("Fetching %1: %2 of %3").arg(m_name, Megabytes(done), Megabytes(total)));
			if (total > 0 && done < total / 2)
				Shot("-2.png");
		});
		connect(m_installer, &self_update::Installer::ended, this, [this](bool ok, const QString& error) { Ended(ok, error); });
		m_installer->start();
	}

	void InstallDialog::Ended(bool ok, const QString& error)
	{
		m_installer->wait();
		m_waits = ok;
		// Cancelled: it has taken away what it had fetched, and that was all.
		if (!ok && error.isEmpty())
		{
			QDialog::reject();
			return;
		}
		m_bar->setVisible(false);
		m_stage->setText(QString());
		m_text->setText(ok ? tr("<b>%1 is ready.</b> Restart PS2Native to put it in place: this window closes, and the new one opens.").arg(m_name.toHtmlEscaped()) :
							 tr("<b>%1 was not installed.</b> %2").arg(m_name.toHtmlEscaped(), error.toHtmlEscaped()));
		m_restart_button->setVisible(ok);
		m_restart_button->setDefault(ok);
		m_close->setText(ok ? tr("Later") : tr("Close"));
		m_close->setEnabled(true);
		if (ok)
			m_restart_button->setFocus();
		if (m_check)
		{
			QTimer::singleShot(500, this, [this, ok]() {
				Shot("-3.png");
				(ok ? m_restart_button : m_close)->click();
			});
		}
	}

	void InstallDialog::Check(const QString& shots)
	{
		m_check = true;
		m_shots = shots;
	}

	void InstallDialog::Shot(const char* number)
	{
		if (!m_shots.isEmpty())
			grab().save(m_shots + QString::fromLatin1(number));
	}

	// Cancel, Escape and the window closed: while it is being fetched or unpacked,
	// that is stopped first, and Ended closes the window.
	void InstallDialog::reject()
	{
		if (!m_installer->isRunning() || m_waits)
		{
			QDialog::reject();
			return;
		}
		m_installer->cancel();
		m_stage->setText(tr("Cancelling..."));
		m_close->setEnabled(false);
	}
} // namespace ps2n::wizard
