// SPDX-License-Identifier: GPL-3.0-or-later

#include "update_window.h"

#include "game_settings.h"
#include "own_settings.h"
#include "package.h"
#include "pipeline.h"
#include "platform.h"

// PS2Native's version: version.txt at the repository's root, which the build
// writes into this header (cmake/ps2n-inject.cmake).
#include "ps2n_version.h"

#include "pcsx2/Config.h"
#include "pcsx2/GameDatabase.h"
#include "pcsx2/INISettingsInterface.h"

#include "common/FileSystem.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QProcess>
#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cstdio>

#ifdef _WIN32
#include "common/RedtapeWindows.h"
#endif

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

		// A game in the list: its name, what was done about it or how its programs
		// stand, and its folder.
		QString Listed(const GameFolder& game, const QString& said)
		{
			return QStringLiteral("%1\n%2\n%3").arg(game.title.isEmpty() ? QDir(game.folder).dirName() : game.title,
				said.isEmpty() ? Standing(game) : said, QDir::toNativeSeparators(game.folder));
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

		// Where the games it knows are: this PS2Native's games folder, and the
		// folders the user added.
		QStringList KnownPlaces(const Kit& kit)
		{
			return QStringList{QDir(kit.root).filePath(QStringLiteral("games"))} +
				   OwnSettings()->value(QString::fromLatin1(kSettingFolders)).toStringList();
		}

		// A folder on another computer, by what Windows knows of its drive without
		// asking the other: one that does not answer is waited for, half a minute and
		// more. (On Linux a folder does not say it so.)
		bool OnAnotherComputer([[maybe_unused]] const QString& folder)
		{
#ifdef _WIN32
			const QString path = QDir::toNativeSeparators(folder);
			return path.startsWith(QStringLiteral("\\\\")) || GetDriveTypeW(reinterpret_cast<LPCWSTR>(path.left(3).utf16())) == DRIVE_REMOTE;
#else
			return false;
#endif
		}

		// The file that asks a game's own recompile to stop (ps2n-remake --now).
		QString StopFile(const QString& folder)
		{
			return QDir(folder).filePath(QStringLiteral("work/stop-now"));
		}

		void AskToStop(const QString& folder)
		{
			QFile stop(StopFile(folder));
			if (!stop.exists() && stop.open(QIODevice::WriteOnly))
				stop.close();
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

	int GamesMadeEarlier(const Kit& kit, bool opening)
	{
		QStringList folders;
		int earlier = 0;
		for (const QString& where : KnownPlaces(kit))
		{
			if (opening && OnAnotherComputer(where))
				continue;
			for (const QString& folder : FindGameFolders(where))
			{
				if (folders.contains(folder, Qt::CaseInsensitive))
					continue;
				folders.push_back(folder);
				earlier += ReadGameFolder(kit.runtime, kit.toolchain, folder).programs == GameFolder::Programs::Earlier ? 1 : 0;
			}
		}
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
			   "<p><b>Bringing it up to date</b> gives its folder the programs of PS2Native %1, and compiles again what they change of "
			   "the game, which can take some minutes for each, and can be nothing. Its saves, its settings and its sessions stay as "
			   "they are.</p>")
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
		m_bar = new QProgressBar(this);
		m_bar->hide();
		layout->addWidget(m_bar);

		auto* buttons = new QHBoxLayout;
		m_add = new QPushButton(tr("Add a folder..."), this);
		m_add->setToolTip(tr("A game's folder, or a folder that holds games: an earlier PS2Native's folder, or its games folder."));
		m_bring = new QPushButton(tr("Bring up to date"), this);
		m_bring->setDefault(true);
		m_close = new QPushButton(tr("Close"), this);
		buttons->addWidget(m_add);
		buttons->addStretch(1);
		buttons->addWidget(m_bring);
		buttons->addWidget(m_close);
		layout->addLayout(buttons);

		connect(m_add, &QPushButton::clicked, this, [this]() {
			const QString folder = QFileDialog::getExistingDirectory(this, tr("A game's folder, or a folder that holds games"));
			if (folder.isEmpty())
				return;
			const qsizetype before = m_folders.size();
			Add(folder);
			if (m_folders.size() == before)
			{
				m_status->setText(tr("No game's folder that PS2Native made is in %1, or they are all listed already.")
									  .arg(QDir::toNativeSeparators(folder)));
				return;
			}
			// Remembered, for a later PS2Native to find its games too.
			const auto settings = OwnSettings();
			QStringList added = settings->value(QString::fromLatin1(kSettingFolders)).toStringList();
			added.push_back(QDir(folder).absolutePath());
			settings->setValue(QString::fromLatin1(kSettingFolders), added);
		});
		connect(m_bring, &QPushButton::clicked, this, [this]() { BringTicked(); });
		connect(m_close, &QPushButton::clicked, this, [this]() {
			if (m_busy)
				Stop();
			else
				reject();
		});
		m_stop = new QTimer(this);
		connect(m_stop, &QTimer::timeout, this, [this]() { AskToStop(m_folder); });
		connect(m_list, &QListWidget::itemChanged, this, [this]() {
			bool any = false;
			for (int i = 0; i < m_list->count(); i++)
				any |= m_list->item(i)->checkState() == Qt::Checked;
			m_bring->setEnabled(any && !m_busy);
		});

		for (const QString& where : KnownPlaces(m_kit))
			Add(where);
		resize(760, 560);
	}

	UpdateDialog::~UpdateDialog()
	{
		if (!m_remake)
			return;
		m_remake->disconnect(this);
		AskToStop(m_folder);
		m_remake->waitForFinished(10000);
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
			auto* item = new QListWidgetItem(Listed(game, m_said[i]), m_list);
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
		m_queue.clear();
		for (int i = 0; i < m_list->count(); i++)
		{
			if (m_list->item(i)->checkState() == Qt::Checked)
				m_queue.push_back(m_list->item(i)->data(Qt::UserRole).toString());
		}
		m_brought = m_failed = m_left = 0;
		m_busy = true;
		m_stopping = false;
		m_list->setEnabled(false);
		m_add->setEnabled(false);
		m_bring->setEnabled(false);
		m_close->setText(tr("Stop"));
		m_bar->show();
		Next();
	}

	void UpdateDialog::Next()
	{
		if (m_stopping || m_queue.isEmpty())
		{
			Ended();
			return;
		}
		m_folder = m_queue.takeFirst();
		m_title = ReadGameFolder(m_kit.runtime, m_kit.toolchain, m_folder).title;
		m_status->setText(tr("Bringing %1 up to date...").arg(m_title));
		m_bar->setRange(0, 0);
		// (Once that is on the screen: its programs are copied on this thread.)
		QTimer::singleShot(50, this, [this]() { Bring(); });
	}

	void UpdateDialog::Bring()
	{
		if (m_stopping)
		{
			m_queue.push_front(m_folder);
			Ended();
			return;
		}
		QString error;
		bool same = false;
		QGuiApplication::setOverrideCursor(Qt::WaitCursor);
		const bool ok = BringUpToDate(InputFor(m_kit, ReadGameFolder(m_kit.runtime, m_kit.toolchain, m_folder)), &error, &same);
		QGuiApplication::restoreOverrideCursor();
		if (!ok)
		{
			m_failed++;
			Say(tr("Not brought up to date: %1").arg(error));
			Next();
			return;
		}
		m_brought++;
		Compile();
	}

	void UpdateDialog::Compile()
	{
		m_status->setText(tr("Compiling %1 again...").arg(m_title));
		m_output.clear();
		m_ended_with.clear();
		m_compiled = -1;
		m_remake = new QProcess(this);
		m_remake->setWorkingDirectory(m_folder);
		m_remake->setStandardInputFile(QProcess::nullDevice());
		m_remake->setStandardErrorFile(QProcess::nullDevice());
		connect(m_remake, &QProcess::readyReadStandardOutput, this, [this]() {
			m_output += m_remake->readAllStandardOutput();
			for (qsizetype end; (end = m_output.indexOf('\n')) >= 0;)
			{
				const QString line = QString::fromUtf8(m_output.left(end)).trimmed();
				m_output.remove(0, end + 1);
				Read(line);
			}
		});
		connect(m_remake, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
			Compiled(status == QProcess::NormalExit ? tr("its recompile ended with exit code %1.").arg(code) : tr("its recompile crashed."));
		});
		connect(m_remake, &QProcess::errorOccurred, this, [this](QProcess::ProcessError what) {
			if (what == QProcess::FailedToStart)
				Compiled(tr("its recompile did not start."));
		});
		m_remake->start(QDir(m_folder).filePath(platform::Program(QStringLiteral("ps2n-remake"))), {QStringLiteral("--now"), m_folder});
	}

	// A line it wrote (remake_main.cpp, RunWithoutWindow).
	void UpdateDialog::Read(const QString& line)
	{
		if (line.startsWith(QStringLiteral("stage ")))
		{
			if (!m_stopping)
				m_status->setText(tr("%1: %2").arg(m_title, line.mid(6)));
		}
		else if (line.startsWith(QStringLiteral("progress ")))
		{
			const QStringList numbers = line.split(QLatin1Char(' '));
			const int done = numbers.value(1).toInt(), total = numbers.value(2).toInt();
			m_bar->setRange(0, total);
			m_bar->setValue(done);
			if (m_automatic && !m_shot_while && done >= total / 3)
			{
				m_shot_while = true;
				Shot(QStringLiteral("updates-while.png"));
			}
		}
		else if (line.startsWith(QStringLiteral("compiled ")))
		{
			m_compiled = line.mid(9).toInt();
		}
		else if (!line.isEmpty())
		{
			m_ended_with = line;
		}
	}

	// It has ended; `instead`: why it compiled nothing, where it did not say.
	void UpdateDialog::Compiled(const QString& instead)
	{
		if (!m_remake)
			return;
		m_remake->deleteLater();
		m_remake = nullptr;
		m_stop->stop();
		QFile::remove(StopFile(m_folder));
		if (m_ended_with.startsWith(QStringLiteral("ready ")))
		{
			// Its code can stand as it was compiled, and only the modules be linked
			// again: with the same code placed in another order, or with the newer
			// programs' own files.
			Say(m_compiled == 0 ? tr("Brought up to date: its game's code is as it was compiled, and its modules were linked again.") :
								  tr("Brought up to date, and compiled again."));
		}
		else if (m_ended_with == QStringLiteral("nothing"))
		{
			Say(tr("Brought up to date: the newer programs change nothing of its game's code."));
		}
		else
		{
			m_left++;
			Say(m_ended_with == QStringLiteral("later") ?
					tr("Brought up to date. The rest of it is compiled before it next starts.") :
					tr("Brought up to date, but not compiled again: %1 It is tried again before the game next starts.")
						.arg(m_ended_with.startsWith(QStringLiteral("failed ")) ? m_ended_with.mid(7) : instead));
		}
		Next();
	}

	void UpdateDialog::Ended()
	{
		m_busy = false;
		m_bar->hide();
		m_list->setEnabled(true);
		m_add->setEnabled(true);
		m_close->setText(tr("Close"));
		m_close->setEnabled(true);
		Refresh();
		QString what = m_brought == 0 ? tr("No game was brought up to date.") :
					   m_brought == 1 ? tr("One game was brought up to date.") :
										tr("%1 games were brought up to date.").arg(m_brought);
		if (m_left > 0)
			what += tr(" What is left to compile is compiled before the game next starts.");
		if (m_failed > 0)
			what += tr(" %1 could not be: the list says why. Try again once that is put right.").arg(m_failed);
		if (!m_queue.isEmpty())
			what += tr(" The others are as they were.");
		m_status->setText(what);
		if (m_closing)
		{
			QDialog::reject();
		}
		else if (m_automatic)
		{
			QApplication::processEvents();
			Shot(QStringLiteral("updates-2.png"));
			accept();
		}
	}

	// The games not reached stay as they were; the one being compiled keeps what
	// was compiled of it.
	void UpdateDialog::Stop()
	{
		m_stopping = true;
		m_close->setEnabled(false);
		m_status->setText(tr("Stopping..."));
		if (!m_remake)
			return;
		// (Again until it has: it takes the file away when it starts.)
		AskToStop(m_folder);
		m_stop->start(300);
	}

	void UpdateDialog::reject()
	{
		if (!m_busy)
		{
			QDialog::reject();
			return;
		}
		m_closing = true;
		if (!m_stopping)
			Stop();
	}

	// What was done about the one now, in the list.
	void UpdateDialog::Say(const QString& what)
	{
		if (const qsizetype at = m_folders.indexOf(m_folder); at >= 0)
			m_said[at] = what;
		for (int i = 0; i < m_list->count(); i++)
		{
			if (m_list->item(i)->data(Qt::UserRole).toString() == m_folder)
				m_list->item(i)->setText(Listed(ReadGameFolder(m_kit.runtime, m_kit.toolchain, m_folder), what));
		}
	}

	void UpdateDialog::Shot(const QString& name)
	{
		if (m_shots.isEmpty())
			return;
		QDir().mkpath(m_shots);
		grab().save(QDir(m_shots).filePath(name));
	}

	void UpdateDialog::Check(const QString& shots, bool automatic)
	{
		m_shots = shots;
		m_automatic = automatic;
		QTimer::singleShot(700, this, [this]() {
			Shot(QStringLiteral("updates-1.png"));
			if (m_automatic)
				BringTicked();
		});
	}
} // namespace ps2n::wizard
