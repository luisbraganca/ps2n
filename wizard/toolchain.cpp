// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolchain.h"

#include "include_closure.h"
#include "platform.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QSaveFile>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace ps2n::wizard
{
	namespace
	{
		QByteArray ReadBytes(const QString& path)
		{
			QFile file(path);
			return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
		}

		bool WriteBytes(const QString& path, const QByteArray& bytes)
		{
			QSaveFile file(path);
			return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(bytes) >= 0 && file.commit();
		}

		QString Sha256OfText(const QString& text)
		{
			return QString::fromLatin1(QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256).toHex());
		}

		// The programs a compile runs.
		QString Recompiler()
		{
			return QStringLiteral("bin/") + platform::Program(QStringLiteral("ps2n-recomp"));
		}
		QString Compiler()
		{
			return QStringLiteral("bin/") + platform::kCompiler;
		}
		QString Linker()
		{
			return QStringLiteral("bin/") + platform::kLinker;
		}

		// PS2Native's headers in a toolchain, by their names from its folder.
		QStringList HeaderFiles(const QString& toolchain)
		{
			QStringList files;
			const QDir dir(toolchain);
			QDirIterator it(dir.filePath(QStringLiteral("include")), QDir::Files, QDirIterator::Subdirectories);
			while (it.hasNext())
				files.push_back(dir.relativeFilePath(it.next()));
			std::sort(files.begin(), files.end());
			return files;
		}

		// What is at the beginning of a file ps2n-recomp wrote: as much as holds
		// its #include lines, which come before its first line of code.
		std::string Head(const QString& path)
		{
			QFile file(path);
			return file.open(QIODevice::ReadOnly) ? file.read(64 * 1024).toStdString() : std::string();
		}
	} // namespace

	QString FileDigest(const QString& path)
	{
		QFile file(path);
		if (!file.open(QIODevice::ReadOnly))
			return QString();
		QCryptographicHash hash(QCryptographicHash::Sha256);
		if (!hash.addData(&file))
			return QString();
		return QString::fromLatin1(hash.result().toHex());
	}

	Toolchain::Toolchain(const QString& folder, const QString& digests)
		: m_folder(folder)
		, m_digests(digests)
	{
		if (m_digests.isEmpty())
			return;
		for (const QString& line : QString::fromUtf8(ReadBytes(m_digests)).split(QLatin1Char('\n'), Qt::SkipEmptyParts))
		{
			// "<digest> <size> <time> <name>"
			const QStringList parts = line.split(QLatin1Char(' '));
			if (parts.size() != 4 || parts[0].size() != 64)
				continue;
			Known known;
			known.digest = parts[0];
			known.size = parts[1].toLongLong();
			known.time = parts[2].toLongLong();
			m_known.insert(parts[3], known);
		}
	}

	QString Toolchain::digest(const QString& file)
	{
		const QFileInfo info(QDir(m_folder).filePath(file));
		if (!info.exists())
			return QStringLiteral("-");
		const qint64 size = info.size();
		const qint64 time = info.lastModified().toMSecsSinceEpoch();
		if (const auto known = m_known.constFind(file); known != m_known.constEnd() && known->size == size && known->time == time)
			return known->digest;
		Known now;
		now.size = size;
		now.time = time;
		now.digest = FileDigest(info.absoluteFilePath());
		if (now.digest.isEmpty())
			return QStringLiteral("-");
		m_known.insert(file, now);
		m_changed = true;
		return now.digest;
	}

	void Toolchain::keep()
	{
		if (!m_changed || m_digests.isEmpty())
			return;
		QStringList names = m_known.keys();
		std::sort(names.begin(), names.end());
		QString text;
		for (const QString& name : names)
		{
			// A name with a space in it, which none has, would not be read back.
			if (name.contains(QLatin1Char(' ')))
				continue;
			const Known& known = m_known[name];
			text += QStringLiteral("%1 %2 %3 %4\n").arg(known.digest).arg(known.size).arg(known.time).arg(name);
		}
		if (WriteBytes(m_digests, text.toUtf8()))
			m_changed = false;
	}

	QString Toolchain::translator()
	{
		return QStringLiteral("%1 %2\n").arg(Recompiler(), digest(Recompiler()));
	}

	QString Toolchain::everything(bool count)
	{
		QStringList files = {Recompiler(), Compiler(), Linker()};
		files += platform::kToolchainFiles;
		files += HeaderFiles(m_folder);
		// A module made to count is built from LLVM's profile runtime and
		// module_counts.cpp as well.
		if (count)
			files += {platform::kProfileRuntime, platform::kCountsSource};
		std::sort(files.begin(), files.end());
		QString text;
		for (const QString& file : files)
			text += QStringLiteral("%1 %2\n").arg(file, digest(file));
		text += QStringLiteral("compiled with %1\n").arg(CompileFlags(false, QString()).join(QLatin1Char(' ')));
		text += QStringLiteral("linked with %1\n")
					.arg(platform::LinkArguments(QString(), QStringLiteral("game"), QString(), QString(), QString()).join(QLatin1Char(' ')));
		return text;
	}

	QString Toolchain::headers(const QStringList& given)
	{
		QStringList roots = given;
		std::sort(roots.begin(), roots.end());
		roots.removeDuplicates();
		const QString key = roots.join(QLatin1Char('\n'));
		if (const auto found = m_headers.constFind(key); found != m_headers.constEnd())
			return *found;

		const QDir include(QDir(m_folder).filePath(QStringLiteral("include")));
		// Where a file that includes `name` finds it: beside itself, for a name
		// in quotes of one of them, or in the include folder.
		const auto find = [&include](const std::string& from, const std::string& name) -> std::optional<std::string> {
			const QString plain = QString::fromStdString(name);
			const QString beside = QDir::cleanPath(QFileInfo(QString::fromStdString(from)).path() + QLatin1Char('/') + plain);
			for (const QString& candidate : {beside, plain})
			{
				if (!candidate.startsWith(QStringLiteral("..")) && QFileInfo(include.filePath(candidate)).isFile())
					return candidate.toStdString();
			}
			return std::nullopt;
		};
		const auto text = [&include](const std::string& name) -> std::optional<std::string> {
			QFile file(include.filePath(QString::fromStdString(name)));
			if (!file.open(QIODevice::ReadOnly))
				return std::nullopt;
			return file.readAll().toStdString();
		};
		std::vector<std::string> names;
		for (const QString& root : roots)
			names.push_back(root.toStdString());
		const Included included = Closure(names, find, text);

		QStringList lines;
		std::set<QString> files;
		for (const auto& [name, there] : included.files)
		{
			const QString file = QString::fromStdString(name);
			files.insert(file);
			lines.push_back(QStringLiteral("%1 %2").arg(file, there ? digest(QStringLiteral("include/") + file) : QStringLiteral("-")));
		}
		if (included.unknown)
		{
			lines.push_back(QStringLiteral("(an #include of no name: every header)"));
			for (const QString& header : HeaderFiles(m_folder))
			{
				const QString file = header.mid(static_cast<int>(sizeof("include/") - 1));
				if (files.count(file) == 0)
					lines.push_back(QStringLiteral("%1 %2").arg(file, digest(header)));
			}
		}
		std::sort(lines.begin(), lines.end());
		const QString result = lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
		m_headers.insert(key, result);
		return result;
	}

	QString Toolchain::made(const QString& source, const QStringList& flags)
	{
		QString text = QStringLiteral("compiler %1\nflags %2\n").arg(digest(Compiler()), flags.join(QLatin1Char(' ')));
		const QDir toolchain(m_folder);
		const QString within = toolchain.relativeFilePath(QFileInfo(source).absoluteFilePath());
		QStringList roots;
		if (within.startsWith(QStringLiteral("src/")))
		{
			// The toolchain's own: a copy, whose time says nothing.
			text += QStringLiteral("source %1 %2\n").arg(within, digest(within));
			for (const std::string& name : IncludesIn(ReadBytes(source).toStdString(), false))
				roots.push_back(QString::fromStdString(name));
		}
		else
		{
			// ps2n-recomp's: what it includes itself, and what the header of its
			// image beside it does.
			std::vector<QString> todo = {source};
			std::set<QString> seen;
			while (!todo.empty())
			{
				const QString file = todo.back();
				todo.pop_back();
				if (!seen.insert(file).second)
					continue;
				for (const std::string& name : IncludesIn(Head(file), true))
				{
					const QString beside = QFileInfo(file).dir().filePath(QString::fromStdString(name));
					if (!name.empty() && QFileInfo(beside).isFile())
						todo.push_back(beside);
					else
						roots.push_back(QString::fromStdString(name));
				}
			}
		}
		if (roots.isEmpty())
			roots.push_back(QString()); // nothing that can be followed: every header
		text += QStringLiteral("headers\n") + headers(roots);
		return Sha256OfText(text);
	}

	QStringList CompileFlags(bool count, const QString& counts)
	{
		QStringList flags = platform::CompileArguments(
			QString(), QString(), QString(), platform::ProfileArguments(count, counts.isEmpty() ? QString() : QStringLiteral("counts")));
		if (!counts.isEmpty())
			flags.push_back(QStringLiteral("counts ") + counts);
		return flags;
	}

	namespace
	{
		// What 0.2 to 0.6 compiled a module's source with: written down here, so
		// that what they compiled is told from what a later PS2Native compiles,
		// whatever platform.h comes to say. A change there makes these differ,
		// and those objects are compiled again. (0.1 gave no function a section of
		// its own on Linux.)
		QStringList FlagsUpTo06(const QString& counts)
		{
#if defined(_WIN32)
			QStringList flags = {QStringLiteral("/nologo"), QStringLiteral("/c"), QStringLiteral("/X"), QStringLiteral("/clang:-ffreestanding"),
				QStringLiteral("/Zl"), QStringLiteral("/GS-"), QStringLiteral("/O2"), QStringLiteral("/Ob2"), QStringLiteral("-std:c++20"),
				QStringLiteral("-msse4.1"), QStringLiteral("/DNDEBUG"), QStringLiteral("/DPS2N_MODULE"),
				QStringLiteral("-I") + QDir::toNativeSeparators(QDir(QString()).filePath(QStringLiteral("include"))),
				QStringLiteral("-Werror=global-constructors"), QStringLiteral("-Werror=exit-time-destructors")};
			const QString prefix = QStringLiteral("/clang:");
#else
			QStringList flags = {QStringLiteral("-c"), QStringLiteral("-O3"), QStringLiteral("-DNDEBUG"), QStringLiteral("-std=gnu++20"),
				QStringLiteral("-fPIC"), QStringLiteral("-msse"), QStringLiteral("-msse2"), QStringLiteral("-msse4.1"),
				QStringLiteral("-mfxsr"), QStringLiteral("-fvisibility=hidden"), QStringLiteral("-fno-exceptions"),
				QStringLiteral("-nostdlibinc"), QStringLiteral("-ffreestanding"), QStringLiteral("-fno-stack-protector"),
				QStringLiteral("-ffunction-sections"), QStringLiteral("-DPS2N_MODULE"),
				QStringLiteral("-I") + QDir::toNativeSeparators(QDir(QString()).filePath(QStringLiteral("include"))),
				QStringLiteral("-Werror=global-constructors"), QStringLiteral("-Werror=exit-time-destructors")};
			const QString prefix;
#endif
			if (!counts.isEmpty())
			{
				flags += {prefix + QStringLiteral("-fprofile-use=counts"), prefix + QStringLiteral("-Wno-profile-instr-out-of-date"),
					prefix + QStringLiteral("-Wno-profile-instr-unprofiled"), prefix + QStringLiteral("-Wno-backend-plugin")};
			}
#if defined(_WIN32)
			flags += {QStringLiteral("/Fo"), QString()};
#else
			flags += {QStringLiteral("-o"), QString(), QString()};
#endif
			if (!counts.isEmpty())
				flags.push_back(QStringLiteral("counts ") + counts);
			return flags;
		}

		// What 0.6 told its toolchain by: the size and the time of each file.
		QString StampUpTo06(const QString& toolchain)
		{
			QStringList files = {Recompiler(), Compiler(), Linker()};
			files += platform::kToolchainFiles;
			files += HeaderFiles(toolchain);
			std::sort(files.begin(), files.end());
			QString stamp;
			for (const QString& file : files)
			{
				const QFileInfo info(QDir(toolchain).filePath(file));
				stamp += QStringLiteral("%1 %2 %3\n").arg(file).arg(info.size()).arg(info.lastModified().toMSecsSinceEpoch());
			}
			return stamp;
		}

		// Where the source of an object is: `generated` (what ps2n-recomp wrote)
		// for the kind's, the toolchain for module_entry and module_counts.
		QString SourceOf(const QString& kind, const QString& object, const QString& generated, const QString& toolchain)
		{
			const QString base = QFileInfo(object).completeBaseName();
			if (base == QStringLiteral("module_entry") || base == QStringLiteral("module_counts"))
				return QDir(toolchain).filePath(QStringLiteral("src/%1.cpp").arg(base));
			if (base == QStringLiteral("registry_") + kind || kind == QStringLiteral("game"))
				return QDir(generated).filePath(base + QStringLiteral(".cpp"));
			return QDir(generated).filePath(kind + QLatin1Char('/') + base + QStringLiteral(".cpp"));
		}

		const QString kMadeWith = QStringLiteral("made-with.txt");
		const QString kStampUpTo06 = QStringLiteral("toolchain.txt");
	} // namespace

	bool CompiledUpTo06(const QString& objects)
	{
		return QFileInfo::exists(QDir(objects).filePath(kStampUpTo06));
	}

	QMap<QString, QString> ReadMadeWith(const QString& objects)
	{
		QMap<QString, QString> made;
		if (CompiledUpTo06(objects))
			return made;
		for (const QString& line : QString::fromUtf8(ReadBytes(QDir(objects).filePath(kMadeWith))).split(QLatin1Char('\n'), Qt::SkipEmptyParts))
		{
			const qsizetype space = line.indexOf(QLatin1Char(' '));
			if (space > 0)
				made.insert(line.left(space), line.mid(space + 1).trimmed());
		}
		return made;
	}

	bool WriteMadeWith(const QString& objects, const QMap<QString, QString>& made)
	{
		QString text;
		for (auto it = made.constBegin(); it != made.constEnd(); ++it)
			text += it.key() + QLatin1Char(' ') + it.value() + QLatin1Char('\n');
		return WriteBytes(QDir(objects).filePath(kMadeWith), text.toUtf8());
	}

	bool KeepEarlierObjects(const QString& folder, QString* stamp)
	{
		const QDir dir(folder);
		const QString objects = dir.filePath(QStringLiteral("work/objects"));
		const QString stamp_file = QDir(objects).filePath(kStampUpTo06);
		const QString written = QString::fromUtf8(ReadBytes(stamp_file));
		if (written.isEmpty())
			return false;
		// Not one 0.1 compiled, whose flags were others: it wrote no programs.txt.
		if (!QFileInfo::exists(dir.filePath(QStringLiteral("programs.txt"))))
			return false;
		const QString toolchain = dir.filePath(QStringLiteral("toolchain"));
		*stamp = StampUpTo06(toolchain);
		QString counts;
		if (written != *stamp)
		{
			counts = FileDigest(dir.filePath(QStringLiteral("captures/profile.profdata")));
			if (counts.isEmpty() || written != *stamp + QStringLiteral("compiled with the counts %1\n").arg(counts))
				return false;
		}
		Toolchain tools(toolchain);
		const QString generated = dir.filePath(QStringLiteral("work/generated"));
		const QStringList flags = FlagsUpTo06(counts);
		QMap<QString, QString> made;
		for (const char* kind_name : {"game", "bios", "vu", "iop"})
		{
			const QString kind = QString::fromLatin1(kind_name);
			const QDir of_kind(QDir(objects).filePath(kind));
			for (const QString& object : of_kind.entryList({QStringLiteral("*") + platform::kObject}, QDir::Files))
			{
				// An object without its source, and what is in the folder is not
				// what its compile left there.
				const QString source = SourceOf(kind, object, generated, toolchain);
				if (!QFileInfo::exists(source))
					return false;
				made.insert(kind + QLatin1Char('/') + object, tools.made(source, flags));
			}
		}
		if (made.isEmpty() || !WriteMadeWith(objects, made))
			return false;
		QFile::remove(stamp_file);
		return true;
	}
} // namespace ps2n::wizard
