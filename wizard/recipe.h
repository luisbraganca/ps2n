// SPDX-License-Identifier: GPL-3.0-or-later
//
// How a game's folder's modules are made: make.txt in it, which the wizard
// (wizard/package.cpp) and make-game.ps1 write, and which the folder's own
// recompile (wizard/remake_main.cpp) and the wizard's update of it read.

#pragma once

#include <QtCore/QDir>
#include <QtCore/QString>
#include <QtCore/QStringList>

namespace ps2n::wizard
{
	struct PipelineInput;

	/// The game's title, its disc image and the BIOS image, the executables
	/// compiled, the one the disc boots first; whether the game is played with
	/// FullVU0SyncHack (ADR 0046), with the mVU flag hack off, and with the EE
	/// FPU's clamping mode Full (ADR 0069), its own settings or PCSX2's GameDB
	/// over them saying so; and VU0's clamp mode, where make.txt names one (ADR
	/// 0097; -1: none).
	struct Recipe
	{
		QString title;
		QString image;
		QString bios;
		QStringList executables;
		bool cop2FullSync = false;
		bool cop2FlagHack = true;
		bool fpuFull = false;
		int vu0Clamp = -1;
	};

	/// False, with why, when the folder does not say how its modules are made.
	bool ReadRecipe(const QDir& folder, Recipe* recipe, QString* error);

	/// What the folder's own recompile compiles with: its own toolchain and
	/// runtime, as make.txt says the game is made, keeping what the last compile
	/// left.
	PipelineInput InputOf(const QDir& folder, const Recipe& recipe);
} // namespace ps2n::wizard
