// SPDX-License-Identifier: GPL-3.0-or-later

#include "update_window.h"

#include "game_settings.h"
#include "package.h"
#include "pipeline.h"

// PS2Native's version: version.txt at the repository's root, which the build
// writes into this header (cmake/ps2n-inject.cmake).
#include "ps2n_version.h"

#include "pcsx2/Config.h"
#include "pcsx2/GameDatabase.h"
#include "pcsx2/INISettingsInterface.h"

#include "common/FileSystem.h"

#include <QtCore/QDir>
#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cstdio>

namespace ps2n::wizard
{
	namespace
	{
		// How a folder's programs stand, in the user's words.
		QString Standing(const GameFolder& game)
		{
			const QString ours = QStringLiteral(PS2N_VERSION);
			switch (game.programs)
			{
				case GameFolder::Programs::Current:
					return QObject::tr("Up to date.");
				case GameFolder::Programs::Later:
					return QObject::tr("Made with PS2Native %1, later than this one (%2): left as it is.").arg(game.version, ours);
				case GameFolder::Programs::Earlier:
					break;
			}
			if (game.version.isEmpty())
				return QObject::tr("Made with an earlier PS2Native.");
			if (game.version == ours)
				return QObject::tr("Made with another build of PS2Native %1.").arg(ours);
			return QObject::tr("Made with PS2Native %1.").arg(game.version);
		}

		// The game's own settings file in its folder: the first by name of
		// data/PCSX2/gamesettings/<serial>_*.ini, one for each CRC of the
		// executable the disc boots; empty where there is none.
		std::string GameSettingsIn(const GameFolder& game)
		{
			const QDir dir(QDir(game.folder).filePath(QStringLiteral("data/PCSX2/gamesettings")));
			const QStringList files = dir.entryList({SerialOf(game.boot) + QStringLiteral("_*.ini")}, QDir::Files, QDir::Name);
			return files.isEmpty() ? std::string() : QDir::toNativeSeparators(dir.filePath(files.front())).toStdString();
		}

		UpdateInput InputFor(const Kit& kit, const GameFolder& game)
		{
			UpdateInput input;
			input.runtime = kit.runtime;
			input.toolchain = kit.toolchain;
			input.folder = game.folder;
			input.cop2_full_sync = FullVu0Sync(SerialOf(game.boot).toStdString());
			// (A game's own settings could not switch the flag hack off in a
			// folder made before ADR 0069: only PCSX2's GameDB can have.)
			input.cop2_flag_hack = PlayedWithFlagHack(SerialOf(game.boot).toStdString());
			// (Nor set the EE FPU's clamping mode: likewise.)
			input.fpu_full = PlayedWithFullFpu(SerialOf(game.boot).toStdString());
			// (A folder's own settings may have set VU0's clamp mode, which it
			// could change before ADR 0097 too.)
			input.vu0_clamp = PlayedVu0Clamp(SerialOf(game.boot).toStdString(), GameSettingsIn(game));
			return input;
		}
	} // namespace

	bool FullVu0Sync(const std::string& serial)
	{
		const GameDatabaseSchema::GameEntry* game = GameDatabase::findGame(serial);
		return game && std::find(game->gameFixes.begin(), game->gameFixes.end(), Fix_FullVU0Sync) != game->gameFixes.end();
	}

	bool PlayedWithFullVu0Sync(const std::string& serial, const std::string& settings)
	{
		// PCSX2's GameDB switches its game fixes on, never off, over the game's
		// own settings (applyGameFixes).
		if (FullVu0Sync(serial))
			return true;
		if (!settings.empty() && FileSystem::FileExists(settings.c_str()))
		{
			INISettingsInterface ini(settings);
			if (ini.Load())
				return ini.GetBoolValue("EmuCore/Gamefixes", "FullVU0SyncHack", false);
		}
		return false;
	}

	bool PlayedWithFlagHack(const std::string& serial, const std::string& settings)
	{
		// PCSX2's GameDB over the game's own settings: VMManager applies its
		// speed hacks after the settings are loaded, where game fixes are
		// enabled, which PS2Native fixes so.
		if (const GameDatabaseSchema::GameEntry* game = GameDatabase::findGame(serial))
		{
			for (const auto& [id, value] : game->speedHacks)
			{
				if (id == SpeedHack::MVUFlag)
					return value != 0;
			}
		}
		if (!settings.empty() && FileSystem::FileExists(settings.c_str()))
		{
			INISettingsInterface ini(settings);
			if (ini.Load())
				return ini.GetBoolValue("EmuCore/Speedhacks", "vuFlagHack", true);
		}
		return true;
	}

	bool PlayedWithFullFpu(const std::string& serial, const std::string& settings)
	{
		// PCSX2's GameDB over the game's own settings, where game fixes are
		// enabled, which PS2Native fixes so (applyGameFixes).
		const GameDatabaseSchema::GameEntry* game = GameDatabase::findGame(serial);
		if (game && game->eeClampMode != GameDatabaseSchema::ClampMode::Undefined)
			return game->eeClampMode == GameDatabaseSchema::ClampMode::Full;
		if (!settings.empty() && FileSystem::FileExists(settings.c_str()))
		{
			INISettingsInterface ini(settings);
			if (ini.Load())
				return ps2n::game::FpuClampMode(ini) == ps2n::game::kFpuClampFull;
		}
		return false;
	}

	int PlayedVu0Clamp(const std::string& serial, const std::string& settings)
	{
		// PCSX2's GameDB over the game's own settings, where game fixes are
		// enabled, which PS2Native fixes so (applyGameFixes).
		const GameDatabaseSchema::GameEntry* game = GameDatabase::findGame(serial);
		if (game && game->vu0ClampMode != GameDatabaseSchema::ClampMode::Undefined)
			return static_cast<int>(game->vu0ClampMode);
		Pcsx2Config::RecompilerOptions options;
		if (!settings.empty() && FileSystem::FileExists(settings.c_str()))
		{
			INISettingsInterface ini(settings);
			if (ini.Load())
			{
				options.vu0Overflow = ini.GetBoolValue("EmuCore/CPU/Recompiler", "vu0Overflow", options.vu0Overflow);
				options.vu0ExtraOverflow = ini.GetBoolValue("EmuCore/CPU/Recompiler", "vu0ExtraOverflow", options.vu0ExtraOverflow);
				options.vu0SignOverflow = ini.GetBoolValue("EmuCore/CPU/Recompiler", "vu0SignOverflow", options.vu0SignOverflow);
			}
		}
		// As the runtime reads them (Vu0ClampMode()): nothing in PCSX2 makes
		// the three agree.
		const int mode = options.vu0SignOverflow ? 3 : options.vu0ExtraOverflow ? 2 : options.vu0Overflow ? 1 : 0;
		return options.vu0Overflow == (mode >= 1) && options.vu0ExtraOverflow == (mode >= 2) ? mode : -1;
	}

	QString SerialOf(const QString& boot)
	{
		QString serial = boot.toUpper();
		serial.replace(QLatin1Char('_'), QLatin1Char('-'));
		serial.remove(QLatin1Char('.'));
		return serial;
	}

	int GamesMadeEarlier(const Kit& kit, const QString& where)
	{
		int earlier = 0;
		for (const QString& folder : FindGameFolders(where))
			earlier += ReadGameFolder(kit.runtime, kit.toolchain, folder).programs == GameFolder::Programs::Earlier ? 1 : 0;
		return earlier;
	}

	int UpdateWithoutWindow(const Kit& kit, const QString& where)
	{
		const QStringList folders = FindGameFolders(where);
		if (folders.isEmpty())
		{
			std::fprintf(stderr, "ps2n-wizard: no game's folder at %s\n", QDir::toNativeSeparators(where).toLocal8Bit().constData());
			return 1;
		}
		int failed = 0;
		for (const QString& folder : folders)
		{
			const GameFolder game = ReadGameFolder(kit.runtime, kit.toolchain, folder);
			const QByteArray name = QDir::toNativeSeparators(folder).toLocal8Bit();
			if (game.programs != GameFolder::Programs::Earlier)
			{
				std::fprintf(stderr, "ps2n-wizard: %s: %s\n", name.constData(), Standing(game).toLocal8Bit().constData());
				continue;
			}
			QString error;
			const UpdateInput input = InputFor(kit, game);
			bool same = false;
			if (BringUpToDate(input, &error, &same))
			{
				std::fprintf(stderr, "ps2n-wizard: %s: %s Brought up to date (PS2Native %s)%s%s%s%s%s%s.\n", name.constData(),
					Standing(game).toLocal8Bit().constData(), PS2N_VERSION,
					input.cop2_full_sync && !game.cop2_full_sync ? ", its make.txt given cop2-full-sync" : "",
					!input.cop2_flag_hack && !game.cop2_flag_hack_off ? ", its make.txt given cop2-flag-hack=off" : "",
					input.fpu_full && !game.fpu_full ? ", its make.txt given fpu-full=on" : "",
					input.vu0_clamp >= 0 && game.vu0_clamp < 0 ? ", its make.txt given vu0-clamp=" : "",
					input.vu0_clamp >= 0 && game.vu0_clamp < 0 ? kVu0ClampNames[input.vu0_clamp] : "",
					same ? ", what its game is made with as it was" : "");
			}
			else
			{
				std::fprintf(stderr, "ps2n-wizard: %s: not brought up to date: %s\n", name.constData(), error.toLocal8Bit().constData());
				failed++;
			}
		}
		return failed == 0 ? 0 : 1;
	}

	UpdateDialog::UpdateDialog(const Kit& kit, QWidget* parent)
		: QDialog(parent)
		, m_kit(kit)
	{
		setWindowTitle(tr("Games made earlier"));
		auto* layout = new QVBoxLayout(this);
		auto* what = new QLabel(
			tr("<p>A game's folder has its own copy of PS2Native's programs, so a game made with an earlier PS2Native keeps the "
			   "programs it was made with.</p>"
			   "<p><b>Bringing it up to date</b> gives its folder the programs of PS2Native %1. What they change of the game is compiled "
			   "again before it next starts, which can take some minutes, and can be nothing. Its saves, its settings and its sessions "
			   "stay as they are.</p>")
				.arg(QStringLiteral(PS2N_VERSION)),
			this);
		what->setWordWrap(true);
		what->setTextFormat(Qt::RichText);
		layout->addWidget(what);

		m_list = new QListWidget(this);
		m_list->setSelectionMode(QAbstractItemView::NoSelection);
		m_list->setWordWrap(true);
		layout->addWidget(m_list, 1);

		m_status = new QLabel(this);
		m_status->setWordWrap(true);
		layout->addWidget(m_status);

		auto* buttons = new QHBoxLayout;
		auto* add = new QPushButton(tr("Add a folder..."), this);
		add->setToolTip(tr("A game's folder, or a folder that holds games: an earlier PS2Native's folder, or its games folder."));
		m_bring = new QPushButton(tr("Bring up to date"), this);
		m_bring->setDefault(true);
		auto* close = new QPushButton(tr("Close"), this);
		buttons->addWidget(add);
		buttons->addStretch(1);
		buttons->addWidget(m_bring);
		buttons->addWidget(close);
		layout->addLayout(buttons);

		connect(add, &QPushButton::clicked, this, [this]() {
			const QString folder = QFileDialog::getExistingDirectory(this, tr("A game's folder, or a folder that holds games"));
			if (folder.isEmpty())
				return;
			const qsizetype before = m_folders.size();
			Add(folder);
			if (m_folders.size() == before)
				m_status->setText(tr("No game's folder that PS2Native made is in %1, or they are all listed already.")
									  .arg(QDir::toNativeSeparators(folder)));
		});
		connect(m_bring, &QPushButton::clicked, this, [this]() { BringTicked(); });
		connect(close, &QPushButton::clicked, this, &QDialog::accept);
		connect(m_list, &QListWidget::itemChanged, this, [this]() {
			bool any = false;
			for (int i = 0; i < m_list->count(); i++)
				any |= m_list->item(i)->checkState() == Qt::Checked;
			m_bring->setEnabled(any);
		});

		Add(QDir(m_kit.root).filePath(QStringLiteral("games")));
		resize(760, 560);
	}

	void UpdateDialog::Add(const QString& where)
	{
		for (const QString& folder : FindGameFolders(where))
		{
			if (m_folders.contains(folder, Qt::CaseInsensitive))
				continue;
			m_folders.push_back(folder);
			m_said.push_back(QString());
		}
		Refresh();
	}

	void UpdateDialog::Refresh()
	{
		m_list->blockSignals(true);
		m_list->clear();
		int earlier = 0;
		for (qsizetype i = 0; i < m_folders.size(); i++)
		{
			const GameFolder game = ReadGameFolder(m_kit.runtime, m_kit.toolchain, m_folders[i]);
			const bool can = game.programs == GameFolder::Programs::Earlier;
			earlier += can ? 1 : 0;
			auto* item = new QListWidgetItem(QStringLiteral("%1\n%2\n%3")
												 .arg(game.title.isEmpty() ? QDir(game.folder).dirName() : game.title,
													 m_said[i].isEmpty() ? Standing(game) : m_said[i], QDir::toNativeSeparators(game.folder)),
				m_list);
			item->setData(Qt::UserRole, game.folder);
			// One that can be brought up to date is ticked; the others cannot be.
			item->setFlags(can ? (Qt::ItemIsEnabled | Qt::ItemIsUserCheckable) : Qt::ItemIsEnabled);
			item->setCheckState(can ? Qt::Checked : Qt::Unchecked);
			QFont font = item->font();
			font.setBold(can);
			item->setFont(font);
		}
		m_list->blockSignals(false);
		m_bring->setEnabled(earlier > 0);
		if (m_folders.isEmpty())
			m_status->setText(tr("There are no games in %1. Add the folder of a game made earlier, or the folder that holds them.")
								  .arg(QDir::toNativeSeparators(QDir(m_kit.root).filePath(QStringLiteral("games")))));
		else if (earlier == 0)
			m_status->setText(tr("Every game listed is up to date."));
		else if (earlier == 1)
			m_status->setText(tr("One game can be brought up to date."));
		else
			m_status->setText(tr("%1 games can be brought up to date.").arg(earlier));
	}

	void UpdateDialog::BringTicked()
	{
		QStringList ticked;
		for (int i = 0; i < m_list->count(); i++)
		{
			if (m_list->item(i)->checkState() == Qt::Checked)
				ticked.push_back(m_list->item(i)->data(Qt::UserRole).toString());
		}
		int done = 0, failed = 0, nothing = 0;
		QGuiApplication::setOverrideCursor(Qt::WaitCursor);
		setEnabled(false);
		for (const QString& folder : ticked)
		{
			const GameFolder game = ReadGameFolder(m_kit.runtime, m_kit.toolchain, folder);
			m_status->setText(tr("Bringing %1 up to date...").arg(game.title));
			QApplication::processEvents();
			QString error;
			bool same = false;
			const bool ok = BringUpToDate(InputFor(m_kit, game), &error, &same);
			const qsizetype at = m_folders.indexOf(folder);
			if (at >= 0)
			{
				m_said[at] = !ok ? tr("Not brought up to date: %1").arg(error) :
							 same ? tr("Brought up to date: the newer programs change nothing of its game's code.") :
									tr("Brought up to date: what the newer programs change of its game is compiled again before it next starts.");
			}
			(ok ? done : failed)++;
			nothing += ok && same ? 1 : 0;
		}
		setEnabled(true);
		QGuiApplication::restoreOverrideCursor();
		Refresh();
		if (failed == 0 && done == 1)
			m_status->setText(nothing == 1 ? tr("One game brought up to date. Nothing of its code changes.") :
											 tr("One game brought up to date. What changes of it is compiled again before it next starts."));
		else if (failed == 0)
			m_status->setText(nothing == done ? tr("%1 games brought up to date. Nothing of their code changes.").arg(done) :
												tr("%1 games brought up to date. What changes of each is compiled again before it next starts.").arg(done));
		else
			m_status->setText(tr("%1 brought up to date, %2 not: the list says why. Bring those up to date again once that is put right.")
								  .arg(done)
								  .arg(failed));
	}

	void UpdateDialog::Check(const QString& shots, bool automatic)
	{
		QTimer::singleShot(700, this, [this, shots, automatic]() {
			if (!shots.isEmpty())
			{
				QDir().mkpath(shots);
				grab().save(QDir(shots).filePath(QStringLiteral("updates-1.png")));
			}
			if (!automatic)
				return;
			BringTicked();
			QApplication::processEvents();
			if (!shots.isEmpty())
				grab().save(QDir(shots).filePath(QStringLiteral("updates-2.png")));
			accept();
		});
	}
} // namespace ps2n::wizard
