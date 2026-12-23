// SPDX-License-Identifier: GPL-3.0-or-later
//
// ps2n-wizard, the application a game is made with (docs/phase4-proposal.md,
// step P4.5): the brief's five steps in one window (wizard_window.h). It lives
// in the runtime folder of the folder scripts/windows/kit.ps1 puts together,
// beside the runtime whose libraries and resources it shares, and makes games
// into that folder's games folder, with the toolchain beside it.
//
//   ps2n-wizard [--kit <folder>] [--image <disc image>] [--bios <BIOS image>]
//               [--shots <folder>] [--auto [--until <step>]]
//               [--without-pcsx2 [--fetch-patches]] [--no-opening]
//               [--update <folder> | --updates <folder> | --newer | --install]
//               [--releases <folder or address>] [--settings <file>]
//
// --kit names the folder kit.ps1 made, where this program is not in it (a
// build tree). --image and --bios fill the first two steps in; --shots saves
// each step as a picture once it is complete; --auto goes on to the next step
// whenever one is complete, and closes at the end without playing, or after
// the step --until names (1 to 5); --without-pcsx2 does not look for an
// installed PCSX2's archive of patches, as on a computer without PCSX2, and
// --fetch-patches then fetches it as if the user had asked: for checks.
// --no-opening leaves out the game's opening the wizard runs by itself after the
// recompile (opening.h, docs/adr/0080): a folder made from the disc alone, for
// checks that want one.
// --update brings the games made earlier at a folder (a game's folder, or one
// that holds games) up to date without a window, a line written for each, and
// ends with 0 when none failed; --updates opens the window of the games made
// earlier with those of that folder listed too, saved into --shots, and with
// --auto brings them up to date, compiles them, saves it again and closes: for
// checks (update_window.h, docs/adr/0048).
// Opened by its user, and in none of the checks above, it looks whether a newer
// PS2Native is out (docs/adr/0100). For checks of that: --newer saves what the
// first step says of it into --shots, and with --auto has it installed and
// PS2Native restarted (self_update_window.h); --install fetches and unpacks it
// without a window, a line written for each step, for the launcher to put in
// place at its next start; --releases takes the list of the releases, as
// releases.json, and their files from a folder or an address and not from
// GitHub.
// What the wizard remembers for its user (own_settings.h), the folders of their
// games among it, is no check's: each has a file of its own for it, which goes
// when it ends, or the one --settings names, which stays.

#include "game_settings.h"
#include "own_settings.h"
#include "platform.h"
#include "put_in_place.h"
#include "self_update.h"
#include "update_window.h"
#include "wizard_window.h"

#include "common/MemorySettingsInterface.h"

#include "pcsx2/Config.h"
#include "pcsx2/Host.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QTemporaryDir>
#include <QtCore/QTimer>
#include <QtGui/QIcon>
#include <QtGui/QImage>
#include <QtGui/QPixmap>
#include <QtGui/QStyleHints>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>

#include <optional>
#include <string>

#ifdef _WIN32
#include "common/RedtapeWindows.h"
#endif

namespace
{
	// The defaults the settings pages show, and a game's settings are written
	// over: PS2Native's for a game, the runtime's (docs/adr/0032).
	MemorySettingsInterface s_base;

	// PS2Native's icon, for every window of the wizard (docs/adr/0066). On
	// Windows the executable's (assets/ps2n.rc, resource 1): Qt takes an
	// executable's icon by itself only when it is named IDI_ICON1, so without
	// this the windows had Windows' default icon. Elsewhere a resource of Qt's
	// (wizard/targets.cmake). As ps2n-remake takes it.
	QIcon OwnIcon()
	{
#ifdef _WIN32
		QIcon result;
		for (const int size : {GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CXICON)})
		{
			if (const HICON icon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, size, size, 0)))
			{
				result.addPixmap(QPixmap::fromImage(QImage::fromHICON(icon)));
				DestroyIcon(icon);
			}
		}
		return result;
#else
		return QIcon(QStringLiteral(":/ps2native/icon.png"));
#endif
	}
} // namespace

int main(int argc, char* argv[])
{
	QApplication app(argc, argv);
	QApplication::setApplicationName(QStringLiteral("PS2Native"));
	QApplication::setWindowIcon(OwnIcon());
	// The icons of PCSX2's pages, from its theme for the window's colours, as
	// PCSX2 chooses it (pcsx2-qt/Themes.cpp).
	QIcon::setThemeName(QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? QStringLiteral("white") :
																									QStringLiteral("black"));

	QString kit_root, image, bios, shots, update, updates, releases, settings;
	bool automatic = false;
	bool newer = false;
	bool install = false;
	bool without_pcsx2 = false;
	bool fetch_patches = false;
	bool opening = true;
	int until = 5;
	const QStringList arguments = QCoreApplication::arguments();
	// (A path from the folder this was started in, which it leaves below.)
	const auto path = [&arguments](qsizetype i) {
		return QDir::isRelativePath(arguments[i]) ? QDir::current().absoluteFilePath(arguments[i]) : arguments[i];
	};
	for (qsizetype i = 1; i < arguments.size(); i++)
	{
		const QString& arg = arguments[i];
		const bool has_value = i + 1 < arguments.size();
		if (arg == QStringLiteral("--kit") && has_value)
			kit_root = path(++i);
		else if (arg == QStringLiteral("--image") && has_value)
			image = path(++i);
		else if (arg == QStringLiteral("--bios") && has_value)
			bios = path(++i);
		else if (arg == QStringLiteral("--shots") && has_value)
			shots = path(++i);
		else if (arg == QStringLiteral("--auto"))
			automatic = true;
		else if (arg == QStringLiteral("--until") && has_value)
			until = arguments[++i].toInt();
		else if (arg == QStringLiteral("--without-pcsx2"))
			without_pcsx2 = true;
		else if (arg == QStringLiteral("--fetch-patches"))
			fetch_patches = true;
		else if (arg == QStringLiteral("--no-opening"))
			opening = false;
		else if (arg == QStringLiteral("--update") && has_value)
			update = path(++i);
		else if (arg == QStringLiteral("--updates") && has_value)
			updates = path(++i);
		else if (arg == QStringLiteral("--newer"))
			newer = true;
		else if (arg == QStringLiteral("--install"))
			install = true;
		else if (arg == QStringLiteral("--releases") && has_value)
			releases = arguments[++i];
		else if (arg == QStringLiteral("--settings") && has_value)
			settings = arguments[++i];
	}
	const bool check = automatic || newer || install || !shots.isEmpty() || !update.isEmpty() || !updates.isEmpty();
	std::optional<QTemporaryDir> own;
	if (!settings.isEmpty())
		ps2n::wizard::SettingsFile() = QDir(settings).absolutePath();
	else if (check)
		ps2n::wizard::SettingsFile() = own.emplace().filePath(QStringLiteral("settings.ini"));
	// PS2Native started again after an update is checked as this one is.
	ps2n::wizard::self_update::TakeFrom(releases);
	ps2n::wizard::self_update::PassOn(arguments.mid(1));

	// The folder kit.ps1 made: this program in its runtime folder.
	ps2n::wizard::Kit kit;
	const QDir here(QCoreApplication::applicationDirPath());
	kit.root = kit_root.isEmpty() ? QDir::cleanPath(here.filePath(QStringLiteral(".."))) : QDir(kit_root).absolutePath();
	kit.runtime = kit_root.isEmpty() ? here.absolutePath() : QDir(kit.root).filePath(QStringLiteral("runtime"));
	kit.toolchain = QDir(kit.root).filePath(QStringLiteral("toolchain"));
	// (Not in its runtime folder, wherever it was started: a browser this starts would
	// keep that one from being moved.)
	QDir::setCurrent(kit.root);
	// (Not without a window: a script waits for what that does.)
	if (kit_root.isEmpty() && !install && update.isEmpty() && ps2n::wizard::self_update::HandOver(kit))
		return 0;

	// The core's resources (its databases of games and of patches) beside this
	// program, as beside the runtime.
	EmuFolders::SetAppRoot();
	if (!EmuFolders::SetResourcesDirectory())
	{
		QMessageBox::critical(nullptr, QStringLiteral("PS2Native"), QObject::tr("PS2Native's folder is not whole: its resources are missing."));
		return 1;
	}
	ps2n::game::SetDefaults(s_base);
	Host::Internal::SetBaseSettingsLayer(&s_base);

	// Each program a game is made with is there. (A newer PS2Native that has lost one
	// since it was unpacked, to a virus scanner for one, does not come up, and the one
	// before it is put back: put_in_place.h. For that its launcher too.)
	namespace platform = ps2n::wizard::platform;
	namespace place = ps2n::put_in_place;
	QStringList programs = {QStringLiteral("bin/") + platform::Program(QStringLiteral("ps2n-recomp")), QStringLiteral("bin/") + platform::kCompiler,
		QStringLiteral("bin/") + platform::kLinker};
	for (QString& program : programs)
		program = QDir(kit.toolchain).filePath(program);
	for (const char* program : {"ps2n-host", "ps2n-remake", "ps2n-launcher"})
		programs.append(QDir(kit.runtime).filePath(platform::Program(QString::fromLatin1(program))));
	if (QFileInfo::exists(QDir(kit.root).filePath(QString::fromLatin1(place::kMoves))))
		programs.append(QDir(kit.root).filePath(QString::fromLatin1(place::kLauncher)));
	for (const QString& program : programs)
	{
		if (QFileInfo::exists(program))
			continue;
		QMessageBox::critical(nullptr, QStringLiteral("PS2Native"),
			QObject::tr("PS2Native's folder is not whole: %1 is missing.").arg(QDir::toNativeSeparators(program)));
		return 1;
	}

	// For checks: the games made earlier at a folder brought up to date, without
	// a window.
	if (!update.isEmpty())
		return ps2n::wizard::UpdateWithoutWindow(kit, QDir(update).absolutePath());
	// Likewise, a newer PS2Native fetched and unpacked.
	if (install)
		return ps2n::wizard::self_update::InstallWithoutWindow(kit);

	ps2n::wizard::WizardWindow window(kit);
	if (without_pcsx2)
		window.WithoutPcsx2(fetch_patches);
	window.state().opening = opening;
	window.show();
	if (newer)
		window.ShowNewer(shots, automatic);
	else if (!updates.isEmpty())
		window.ShowUpdates(QDir(updates).absolutePath(), shots, automatic);
	else
		window.Prepare(image, bios, shots, automatic, until);
	// The window is there, by which PS2Native's launcher knows that one it has just
	// put in place came up (put_in_place.h).
	const bool look = newer || !check;
	QTimer::singleShot(0, &window, [&window, look]() { window.IsThere(look); });
	return app.exec();
}
