// SPDX-License-Identifier: GPL-3.0-or-later

#include "recipe.h"

#include "pipeline.h"

#include <QtCore/QFile>

namespace ps2n::wizard
{
	bool ReadRecipe(const QDir& folder, Recipe* recipe, QString* error)
	{
		QFile file(folder.filePath(QStringLiteral("make.txt")));
		if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
		{
			*error = QStringLiteral("%1 cannot be read").arg(QDir::toNativeSeparators(file.fileName()));
			return false;
		}
		const QString here = QDir::toNativeSeparators(folder.absolutePath());
		for (QString line : QString::fromUtf8(file.readAll()).split(QLatin1Char('\n')))
		{
			line = line.trimmed();
			const qsizetype equals = line.indexOf(QLatin1Char('='));
			if (line.isEmpty() || line.startsWith(QLatin1Char('#')) || equals < 0)
				continue;
			const QString key = line.left(equals).trimmed();
			QString value = line.mid(equals + 1).trimmed();
			value.replace(QStringLiteral("%GAME%"), here, Qt::CaseInsensitive);
			if (key == QStringLiteral("title"))
				recipe->title = value;
			else if (key == QStringLiteral("image"))
				recipe->image = value;
			else if (key == QStringLiteral("bios"))
				recipe->bios = value;
			else if (key == QStringLiteral("executable"))
				recipe->executables.push_back(value);
			else if (key == QStringLiteral("cop2-full-sync"))
				recipe->cop2FullSync = value == QStringLiteral("on");
			else if (key == QStringLiteral("cop2-flag-hack"))
				recipe->cop2FlagHack = value != QStringLiteral("off");
			else if (key == QStringLiteral("fpu-full"))
				recipe->fpuFull = value == QStringLiteral("on");
			else if (key == QStringLiteral("vu0-clamp"))
				recipe->vu0Clamp = Vu0ClampFromName(value);
		}
		if (recipe->image.isEmpty() || recipe->bios.isEmpty() || recipe->executables.isEmpty())
		{
			*error = QStringLiteral("%1 does not say how the game is made (image, bios, executable)").arg(QDir::toNativeSeparators(file.fileName()));
			return false;
		}
		if (recipe->title.isEmpty())
			recipe->title = folder.dirName();
		return true;
	}

	PipelineInput InputOf(const QDir& folder, const Recipe& recipe)
	{
		PipelineInput input;
		input.toolchain = folder.filePath(QStringLiteral("toolchain"));
		input.runtime = folder.path();
		input.image = recipe.image;
		input.bios = recipe.bios;
		input.executables = recipe.executables;
		input.folder = folder.path();
		input.incremental = true;
		input.cop2_full_sync = recipe.cop2FullSync;
		input.cop2_flag_hack = recipe.cop2FlagHack;
		input.fpu_full = recipe.fpuFull;
		input.vu0_clamp = recipe.vu0Clamp;
		return input;
	}
} // namespace ps2n::wizard
