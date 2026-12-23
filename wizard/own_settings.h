// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the wizard keeps for its user from one time to the next, in the
// system's own place for it (the registry on Windows, ~/.config on Linux):
//
//   bios               the BIOS image chosen last
//   look-for-newer     whether to look for a newer PS2Native each time the
//                      wizard opens; on where it is not there (docs/adr/0100)
//   game-folders       the folders of games made elsewhere the user added to
//                      the window of the games made earlier (update_window.h)
//
// A check has a file of its own instead (main.cpp; ps2n-wizard --settings names
// one), so that it leaves the user's own alone, and their games' folders.
#pragma once

#include <QtCore/QSettings>
#include <QtCore/QString>

#include <memory>

namespace ps2n::wizard
{
	inline constexpr const char* kSettingBios = "bios";
	inline constexpr const char* kSettingLook = "look-for-newer";
	inline constexpr const char* kSettingFolders = "game-folders";

	// A check's file; empty: the system's own place.
	inline QString& SettingsFile()
	{
		static QString file;
		return file;
	}

	inline std::unique_ptr<QSettings> OwnSettings()
	{
		if (!SettingsFile().isEmpty())
			return std::make_unique<QSettings>(SettingsFile(), QSettings::IniFormat);
		return std::make_unique<QSettings>(QStringLiteral("PS2Native"), QStringLiteral("Wizard"));
	}
} // namespace ps2n::wizard
