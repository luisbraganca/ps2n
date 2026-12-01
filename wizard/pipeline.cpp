// SPDX-License-Identifier: GPL-3.0-or-later

#include "pipeline.h"

#include <QtCore/QCryptographicHash>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>
#include <QtCore/QSaveFile>
#include <QtCore/QThread>

#include "platform.h"

#include <algorithm>
#include <set>

namespace ps2n::wizard
{
	namespace
	{
		// An executable's file name on the disc, "ACTION.UK" of "DATA/ACTION.UK".
		QString Leaf(const QString& path)
		{
			return QFileInfo(path).fileName();
		}

		// The name of the image an executable the game loads itself is
		// compiled as, as make-game.ps1 names it: game_loads_action_uk.
		QString LoadedId(const QString& path)
		{
			QString id = Leaf(path).toLower();
			for (QChar& c : id)
			{
				const ushort u = c.unicode();
				if (!((u >= 'a' && u <= 'z') || (u >= '0' && u <= '9')))
					c = QLatin1Char('_');
			}
			return QStringLiteral("game_loads_") + id;
		}

		QStringList Files(const QString& folder, const QString& pattern)
		{
			QStringList out;
			const QDir dir(folder);
			for (const QString& name : dir.entryList({pattern}, QDir::Files, QDir::Name))
				out.push_back(dir.filePath(name));
			return out;
		}

		// Whether an object is older than what it is compiled from: its source,
		// and for an image's tables and parts the image's header, which they
		// include (ps2n-recomp writes a file only when it changes).
		bool Stale(const QString& source, const QString& object)
		{
			const QFileInfo built(object);
			if (!built.exists())
				return true;
			const QFileInfo from(source);
			QDateTime newest = from.lastModified();
			QString image = from.completeBaseName();
			image.remove(QRegularExpression(QStringLiteral("_part\\d{3}$")));
			const QFileInfo header(from.dir().filePath(image + QStringLiteral(".h")));
			if (header.exists())
				newest = std::max(newest, header.lastModified());
			return built.lastModified() < newest;
		}

		bool WriteText(const QString& path, const QString& text)
		{
			QSaveFile file(path);
			if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
				return false;
			file.write(text.toUtf8());
			return file.commit();
		}

		QString ReadText(const QString& path)
		{
			QFile file(path);
			return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
		}

		// The compiled functions a session ran (`from`, the runtime's
		// functions-ran.txt) added to the folder's list (`mine`), each once, in
		// the order they first ran: the list's own first, then the session's
		// new ones (ADR 0044). False when the list cannot be written.
		bool MergeOrder(const QString& mine, const QString& from)
		{
			QStringList list;
			std::set<QString> seen;
			for (const QString& file : {mine, from})
			{
				for (const QString& line : ReadText(file).split(QLatin1Char('\n'), Qt::SkipEmptyParts))
				{
					const QString name = line.trimmed();
					if (!name.isEmpty() && seen.insert(name).second)
						list.push_back(name);
				}
			}
			return WriteText(mine, list.join(QLatin1Char('\n')) + QLatin1Char('\n'));
		}

		QByteArray Sha256(const QString& path)
		{
			QFile file(path);
			if (!file.open(QIODevice::ReadOnly))
				return {};
			QCryptographicHash hash(QCryptographicHash::Sha256);
			hash.addData(&file);
			return hash.result();
		}

		// The BIOS's captures of the other games' folders beside `folder` (the
		// folders the wizard made into the same games folder) whose BIOS is the
		// image `bios`, byte for byte: what of the BIOS's code their sessions
		// met, as addresses in it (ADR 0043). They stay on this computer, as
		// everything made from a BIOS does.
		QStringList BiosCapturesBeside(const QString& folder, const QString& bios)
		{
			QStringList out;
			const QFileInfo image(bios);
			const QByteArray mine = Sha256(bios);
			if (mine.isEmpty())
				return out;
			QDir games(folder);
			if (!games.cdUp())
				return out;
			const QString self = QDir::cleanPath(QDir(folder).absolutePath());
			for (const QString& name : games.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
			{
				const QDir other(games.filePath(name));
				if (QDir::cleanPath(other.absolutePath()) == self)
					continue;
				const QString capture = other.filePath(QStringLiteral("captures/bios-capture.toml"));
				if (!QFileInfo::exists(capture))
					continue;
				const QDir their_bios(other.filePath(QStringLiteral("bios")));
				for (const QFileInfo& file : their_bios.entryInfoList(QDir::Files))
				{
					if (file.size() == image.size() && Sha256(file.absoluteFilePath()) == mine)
					{
						out.push_back(capture);
						break;
					}
				}
			}
			return out;
		}
	} // namespace

	Pipeline::Pipeline(QObject* parent)
		: QObject(parent)
	{
	}

	QString Pipeline::tool(const QString& name) const
	{
		return QDir::toNativeSeparators(QDir(m_in.toolchain).filePath(QStringLiteral("bin/") + name));
	}

	namespace
	{
		// What the folder's captures hold, each kind.
		void AddCaptures(QCryptographicHash& hash, const PipelineInput& input)
		{
			const QDir own(QDir(input.folder).filePath(QStringLiteral("captures")));
			for (const char* kind : {"capture", "bios-capture", "vu-capture", "iop-capture"})
			{
				hash.addData(QByteArray(kind) + "\n");
				QFile file(own.filePath(QString::fromLatin1(kind) + QStringLiteral(".toml")));
				if (file.open(QIODevice::ReadOnly))
					hash.addData(file.readAll());
				hash.addData(QByteArrayView("\n--\n"));
			}
		}

		// The settings the game is played with that its code is made for.
		void AddSettings(QCryptographicHash& hash, const PipelineInput& input)
		{
			if (input.cop2_full_sync)
				hash.addData(QByteArrayView("cop2 full sync\n"));
			if (!input.cop2_flag_hack)
				hash.addData(QByteArrayView("cop2 flag hack off\n"));
			if (input.fpu_full)
				hash.addData(QByteArrayView("fpu full\n"));
		}

		// The folder's captures, the order its functions are placed in and its
		// executables, with what they are compiled with (`tools`).
		QString FingerprintWith(const PipelineInput& input, const QByteArray& tools)
		{
			QCryptographicHash hash(QCryptographicHash::Sha256);
			const QDir own(QDir(input.folder).filePath(QStringLiteral("captures")));
			AddCaptures(hash, input);
			// The order the game's functions are placed in (ADR 0044): a session
			// that ran functions no session ran before has the modules linked again.
			// Only where there is one, so that a folder without it is as it was.
			QFile order(own.filePath(QStringLiteral("functions-ran.txt")));
			if (order.open(QIODevice::ReadOnly))
			{
				hash.addData(QByteArrayView("functions-ran\n"));
				hash.addData(order.readAll());
				hash.addData(QByteArrayView("\n--\n"));
			}
			hash.addData(input.executables.join(QLatin1Char('\n')).toUtf8());
			hash.addData(tools);
			AddSettings(hash, input);
			return QString::fromLatin1(hash.result().toHex());
		}

		// What is in work/generated, each file by its name and its size: not by
		// its time, which a folder copied elsewhere may have anew.
		QString Generated(const QString& folder)
		{
			const QDir gen(QDir(folder).filePath(QStringLiteral("work/generated")));
			QStringList files;
			QDirIterator it(gen.path(), QDir::Files, QDirIterator::Subdirectories);
			while (it.hasNext())
			{
				it.next();
				files.push_back(QStringLiteral("%1 %2").arg(gen.relativeFilePath(it.filePath())).arg(it.fileInfo().size()));
			}
			files.sort();
			return QString::fromLatin1(QCryptographicHash::hash(files.join(QLatin1Char('\n')).toUtf8(), QCryptographicHash::Sha256).toHex());
		}

		// What work/translated-from.txt holds once the C++ is translated: what
		// from and with, and what came of it.
		QString TranslatedFrom(const QString& folder, const QString& from)
		{
			return from + QLatin1Char('\n') + Generated(folder) + QLatin1Char('\n');
		}
	} // namespace

	QString FingerprintOf(const PipelineInput& input, Toolchain& tools)
	{
		// What the C++ is translated and compiled with: a folder whose programs
		// were brought up to date compiles again what they change of it before its
		// next start, the modules of an older recompiler and runtime being no
		// longer the ones its runtime loads (ADR 0046). By contents (ADR 0072):
		// the same programs built again, or changed only where no game's code is
		// made from them, change nothing of it.
		return FingerprintWith(input, QByteArray("\n--made with\n") + tools.everything(input.count).toUtf8());
	}

	QString TranslationOf(const PipelineInput& input, Toolchain& tools)
	{
		QCryptographicHash hash(QCryptographicHash::Sha256);
		hash.addData(tools.translator().toUtf8());
		AddCaptures(hash, input);
		hash.addData(input.executables.join(QLatin1Char('\n')).toUtf8());
		// The BIOS image by what it holds, and the disc image, of which the whole
		// is not read for this, by its name, its size and its time: a folder that
		// is moved, or a disc image that is, is translated from the same.
		const QFileInfo disc(input.image);
		hash.addData(QStringLiteral("\n%1\n%2 %3 %4")
						 .arg(FileDigest(input.bios), disc.fileName())
						 .arg(disc.size())
						 .arg(disc.lastModified().toMSecsSinceEpoch())
						 .toUtf8());
		hash.addData(QByteArrayView("\n--settings\n"));
		AddSettings(hash, input);
		return QString::fromLatin1(hash.result().toHex());
	}

	bool ModulesStand(const PipelineInput& input, Toolchain& tools)
	{
		return ReadText(QDir(input.folder).filePath(QStringLiteral("work/compiled-from.txt"))).trimmed() == FingerprintOf(input, tools);
	}

	void KeepEarlier(const PipelineInput& input)
	{
		const QDir folder(input.folder);
		if (!CompiledUpTo06(folder.filePath(QStringLiteral("work/objects"))))
			return;
		// (Of a later PS2Native's compile before that one, if there is one.)
		QFile::remove(folder.filePath(QStringLiteral("work/translated-from.txt")));
		QString stamp;
		if (!KeepEarlierObjects(folder.path(), &stamp))
			return;
		// What they were compiled from, as 0.6 wrote it: where the captures are
		// those still, with its toolchain, the C++ is theirs and so are the modules.
		const QString compiled = folder.filePath(QStringLiteral("work/compiled-from.txt"));
		if (ReadText(compiled).trimmed() != FingerprintWith(input, QByteArray("\n--toolchain\n") + stamp.toUtf8()))
			return;
		Toolchain tools(input.toolchain);
		WriteText(folder.filePath(QStringLiteral("work/translated-from.txt")), TranslatedFrom(input.folder, TranslationOf(input, tools)));
		WriteText(compiled, FingerprintOf(input, tools) + QLatin1Char('\n'));
	}

	bool Pipeline::translated()
	{
		// (A PS2Native up to 0.6 that compiled since said nothing of this.)
		return !CompiledUpTo06(m_objects) && ReadText(QDir(m_in.folder).filePath(QStringLiteral("work/translated-from.txt"))) ==
												 TranslatedFrom(m_in.folder, TranslationOf(m_in, m_tools));
	}

	void Pipeline::start(const PipelineInput& input)
	{
		m_in = input;
		m_running = true;
		m_cancelled = false;
		m_nothing_new = false;
		m_fingerprint.clear();
		m_compiles.clear();
		m_todo.clear();
		m_next_compile = 0;
		m_compiles_done = 0;
		m_compiles_running = 0;
		m_program_ids.clear();
		m_have_vu = m_have_iop = false;
		m_jobs = std::max(1, QThread::idealThreadCount());
		const QDir folder(m_in.folder);
		m_objects = folder.filePath(QStringLiteral("work/") + (m_in.objects.isEmpty() ? QStringLiteral("objects") : m_in.objects));
		m_tools = Toolchain(m_in.toolchain, folder.filePath(QStringLiteral("work/toolchain-digests.txt")));
		// The folder's counts of its user's play, once it has them (docs/adr/0045),
		// in every compile to play with.
		m_profile = m_in.profile;
		const QString own_profile = folder.filePath(QStringLiteral("captures/profile.profdata"));
		if (m_profile.isEmpty() && !m_in.count && QFileInfo::exists(own_profile))
			m_profile = own_profile;
		m_profile_arguments = platform::ProfileArguments(m_in.count, m_profile);
		QStringList needed = {QStringLiteral("bin/") + platform::Program(QStringLiteral("ps2n-recomp")), QStringLiteral("bin/") + platform::kCompiler,
			QStringLiteral("bin/") + platform::kLinker};
		if (m_in.count)
			needed += {platform::kProfileRuntime, platform::kCountsSource};
		for (const QString& name : needed)
		{
			const QString path = QDir::toNativeSeparators(QDir(m_in.toolchain).filePath(name));
			if (!QFileInfo::exists(path))
			{
				fail(tr("The toolchain is not whole: %1 is missing.").arg(path));
				return;
			}
		}
		if (!m_profile.isEmpty() && !QFileInfo::exists(m_profile))
		{
			fail(tr("There are no counts at %1.").arg(QDir::toNativeSeparators(m_profile)));
			return;
		}
		if (m_in.compile_only)
		{
			// What the captures hold is translated already: compiled and linked.
			m_fingerprint = FingerprintOf(m_in, m_tools);
			m_tools.keep();
			compileAll();
			return;
		}
		mergeCaptures();
	}

	void Pipeline::cancel()
	{
		m_cancelled = true;
		if (m_process)
			m_process->kill();
		for (QProcess* p : m_compile_processes)
			p->kill();
	}

	void Pipeline::fail(const QString& error)
	{
		if (!m_running)
			return;
		m_running = false;
		for (QProcess* p : m_compile_processes)
			p->kill();
		emit finished(false, error);
	}

	// What the sessions in the game's folder had to interpret, put into its
	// captures, which the compile takes: each kind merged by ps2n-recomp,
	// every block or address once.
	void Pipeline::mergeCaptures()
	{
		emit stage(tr("Gathering what earlier sessions met for the first time"));
		const QString own = QDir(m_in.folder).filePath(QStringLiteral("captures"));
		QDir().mkpath(own);
		const std::pair<const char*, const char*> kinds[] = {
			{"capture", "capture"}, {"vu-capture", "vu-capture"}, {"iop-capture", "iop-capture"}, {"bios-capture", "capture"}};
		std::deque<Job> jobs;
		std::set<QString> will_exist;
		// A game's first compile, the wizard's: the BIOS's code the other games'
		// sessions met as well (BiosCapturesBeside), so that its first session
		// finds what of the BIOS's kernel they have in common compiled (ADR
		// 0043). A game's own recompile does not take them again: a session of
		// another game would then have this one compile before it plays.
		if (!m_in.incremental)
		{
			const QString mine = QDir(own).filePath(QStringLiteral("bios-capture.toml"));
			for (const QString& from : BiosCapturesBeside(m_in.folder, m_in.bios))
			{
				QStringList arguments = {QStringLiteral("capture"), QStringLiteral("--out"), mine};
				if (QFileInfo::exists(mine) || will_exist.count(mine))
					arguments.push_back(mine);
				arguments.push_back(from);
				const QString game = QFileInfo(QFileInfo(from).absolutePath()).dir().dirName();
				jobs.push_back({tool(platform::Program(QStringLiteral("ps2n-recomp"))), arguments,
					tr("adding the BIOS's code %1 met").arg(game)});
				will_exist.insert(mine);
			}
		}
		// The sessions merged before (merged.txt among the captures), which the
		// captures hold already, are not merged again: a recompile of the game's
		// own knows within moments whether the last session met anything new.
		// One whose kind of capture is missing from the folder's is merged again.
		const QString merged_list = QDir(own).filePath(QStringLiteral("merged.txt"));
		std::set<QString> merged;
		for (const QString& line : ReadText(merged_list).split(QLatin1Char('\n'), Qt::SkipEmptyParts))
			merged.insert(line.trimmed());
		const QDir sessions(QDir(m_in.folder).filePath(QStringLiteral("sessions")));
		const QString order = QDir(own).filePath(QStringLiteral("functions-ran.txt"));
		for (const QString& session : sessions.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
		{
			bool held = merged.count(session) != 0;
			for (const auto& [kind, command] : kinds)
			{
				const QString name = QString::fromLatin1(kind) + QStringLiteral(".toml");
				if (QFileInfo::exists(QDir(sessions.filePath(session)).filePath(name)) && !QFileInfo::exists(QDir(own).filePath(name)))
					held = false;
			}
			const QString ran = QDir(sessions.filePath(session)).filePath(QStringLiteral("functions-ran.txt"));
			if (QFileInfo::exists(ran) && !QFileInfo::exists(order))
				held = false;
			if (held)
				continue;
			merged.insert(session);
			// The functions it ran, in the order they first ran, after those of
			// the sessions before it (ADR 0044): the order the next link places
			// the game's functions in.
			if (QFileInfo::exists(ran) && !MergeOrder(order, ran))
			{
				fail(tr("Cannot write %1.").arg(QDir::toNativeSeparators(order)));
				return;
			}
			for (const auto& [kind, command] : kinds)
			{
				const QString name = QString::fromLatin1(kind) + QStringLiteral(".toml");
				const QString from = QDir(sessions.filePath(session)).filePath(name);
				if (!QFileInfo::exists(from))
					continue;
				// The first one too as the merge writes it, so that the file
				// changes only when a session adds to it (fingerprint()).
				const QString mine = QDir(own).filePath(name);
				QStringList arguments = {QString::fromLatin1(command), QStringLiteral("--out"), mine};
				if (QFileInfo::exists(mine) || will_exist.count(mine))
					arguments.push_back(mine);
				arguments.push_back(from);
				jobs.push_back({tool(platform::Program(QStringLiteral("ps2n-recomp"))), arguments, tr("adding %1 of %2").arg(name, session)});
				will_exist.insert(mine);
			}
		}
		runInTurn(std::move(jobs), [this, merged_list, merged]() {
			QStringList names(merged.begin(), merged.end());
			WriteText(merged_list, names.join(QLatin1Char('\n')) + QLatin1Char('\n'));
			// A game's own recompile has nothing to do when the sessions met
			// nothing its modules were not compiled from.
			m_fingerprint = FingerprintOf(m_in, m_tools);
			m_tools.keep();
			if (m_in.incremental &&
				ReadText(QDir(m_in.folder).filePath(QStringLiteral("work/compiled-from.txt"))).trimmed() == m_fingerprint)
			{
				m_nothing_new = true;
				m_running = false;
				emit finished(true, QString());
				return;
			}
			emit newCode();
			// What ps2n-recomp would write is there already: only what it is compiled
			// with is another, or the order the functions are placed in.
			if (m_in.incremental && translated())
			{
				emit line(tr("what the C++ is translated from and with is as it was: not translated again"));
				compileAll();
				return;
			}
			extract();
		});
	}

	void Pipeline::extract()
	{
		emit stage(tr("Taking the game's executables from its disc image"));
		const QString disc = QDir(m_in.folder).filePath(QStringLiteral("work/disc"));
		QDir().mkpath(disc);
		// The runtime reads the disc, through PCSX2's own readers (host/disc.h).
		QStringList arguments = {QStringLiteral("-disc-extract"), QDir::toNativeSeparators(m_in.image), QDir::toNativeSeparators(disc)};
		arguments += m_in.executables;
		runInTurn({{QDir(m_in.runtime).filePath(platform::Program(QStringLiteral("ps2n-host"))), arguments,
					  tr("extract %1").arg(m_in.executables.join(QStringLiteral(", ")))}},
			[this]() { translate(); });
	}

	void Pipeline::translate()
	{
		emit stage(tr("Translating the game's code and the BIOS's to C++"));
		const QDir folder(m_in.folder);
		const QString disc = folder.filePath(QStringLiteral("work/disc"));
		const QString gen = folder.filePath(QStringLiteral("work/generated"));
		const QString own = folder.filePath(QStringLiteral("captures"));
		if (!m_in.incremental)
		{
			// What an earlier compile left is no guide to this one, nor are the
			// modules a recompile of the game's own left for its next start, nor
			// what it made to count with.
			QDir(gen).removeRecursively();
			const QDir work(folder.filePath(QStringLiteral("work")));
			for (const QString& left : work.entryList({QStringLiteral("next-*"), QStringLiteral("objects*"), QStringLiteral("count")},
					 QDir::Dirs | QDir::NoDotAndDotDot))
				QDir(work.filePath(left)).removeRecursively();
		}
		QDir().mkpath(gen);
		// What is there is of this translating once all of it has ended well.
		QFile::remove(folder.filePath(QStringLiteral("work/translated-from.txt")));
		const QString from = TranslationOf(m_in, m_tools);

		const auto captured = [&](const char* kind) {
			const QString file = QDir(own).filePath(QString::fromLatin1(kind) + QStringLiteral(".toml"));
			return QFileInfo::exists(file) ? file : QString();
		};
		const QString capture = captured("capture");
		const QString bios_capture = captured("bios-capture");
		const QString vu_capture = captured("vu-capture");
		const QString iop_capture = captured("iop-capture");

		std::deque<Job> jobs;
		const QString recomp = tool(platform::Program(QStringLiteral("ps2n-recomp")));
		const QString boot = QDir(disc).filePath(Leaf(m_in.executables.front()));

		// As the development build does (tests/tests.cmake): the boot executable
		// in 64 files, one the game loads itself in one file for each 64 KB of
		// it, at most 64, the micro code and the IOP code in 16. And the code
		// sessions met outside the executable in 16 as well, which is all of a
		// game's own code when its executable is a loader (Gran Turismo 3's).
		m_program_ids = {QStringLiteral("game")};
		// The settings the game is played with that its code is made for: what
		// the recompiler decides COP2 instructions with (ADR 0046),
		QStringList made_for;
		if (m_in.cop2_full_sync)
			made_for += {QStringLiteral("--cop2-full-sync"), QStringLiteral("on")};
		// the mVU flag hack among it, and the EE FPU's clamping mode Full (ADR
		// 0069).
		if (!m_in.cop2_flag_hack)
			made_for += {QStringLiteral("--cop2-flag-hack"), QStringLiteral("off")};
		if (m_in.fpu_full)
			made_for += {QStringLiteral("--fpu-full"), QStringLiteral("on")};
		QStringList arguments = {QStringLiteral("compile"), boot, QStringLiteral("--id"), QStringLiteral("game"), QStringLiteral("--out"),
			QDir(gen).filePath(QStringLiteral("game.cpp")), QStringLiteral("--parts"), QStringLiteral("64")};
		arguments += made_for;
		if (!capture.isEmpty())
		{
			arguments += {QStringLiteral("--capture"), capture, QStringLiteral("--outside"), QDir(gen).filePath(QStringLiteral("game_outside.cpp")),
				QStringLiteral("--outside-parts"), QStringLiteral("16")};
			m_program_ids.push_back(QStringLiteral("game_outside"));
		}
		jobs.push_back({recomp, arguments, tr("translate %1").arg(Leaf(boot))});
		for (int i = 1; i < m_in.executables.size(); i++)
		{
			const QString file = QDir(disc).filePath(Leaf(m_in.executables[i]));
			const QString id = LoadedId(m_in.executables[i]);
			const qint64 parts = std::min<qint64>(64, QFileInfo(file).size() / 65536 + 1);
			arguments = {QStringLiteral("compile"), file, QStringLiteral("--id"), id, QStringLiteral("--out"), QDir(gen).filePath(id + QStringLiteral(".cpp")),
				QStringLiteral("--loaded-by"), boot};
			arguments += made_for;
			if (parts > 1)
				arguments += {QStringLiteral("--parts"), QString::number(parts)};
			if (!capture.isEmpty())
				arguments += {QStringLiteral("--capture"), capture};
			jobs.push_back({recomp, arguments, tr("translate %1").arg(Leaf(file))});
			m_program_ids.push_back(id);
		}
		arguments = {QStringLiteral("bios"), m_in.bios, QStringLiteral("--out-dir"), QDir(gen).filePath(QStringLiteral("bios"))};
		arguments += made_for;
		if (!bios_capture.isEmpty())
			arguments += {QStringLiteral("--capture"), bios_capture};
		jobs.push_back({recomp, arguments, tr("translate the BIOS")});
		m_have_vu = !vu_capture.isEmpty();
		if (m_have_vu)
		{
			jobs.push_back({recomp, {QStringLiteral("vu"), vu_capture, QStringLiteral("--id"), QStringLiteral("game"), QStringLiteral("--out"),
										QDir(gen).filePath(QStringLiteral("vu/vu_game.cpp")), QStringLiteral("--parts"), QStringLiteral("16")},
				tr("translate the micro code met so far")});
		}
		m_have_iop = !iop_capture.isEmpty();
		if (m_have_iop)
		{
			jobs.push_back({recomp, {QStringLiteral("iop"), iop_capture, QStringLiteral("--id"), QStringLiteral("game"), QStringLiteral("--out"),
										QDir(gen).filePath(QStringLiteral("iop/iop_game.cpp")), QStringLiteral("--parts"), QStringLiteral("16")},
				tr("translate the IOP code met so far")});
		}
		const auto registry = [&](const char* kind, QStringList list) {
			list.prepend(QDir(gen).filePath(QStringLiteral("registry_%1.cpp").arg(QString::fromLatin1(kind))));
			list.prepend(QStringLiteral("--out"));
			list.prepend(QStringLiteral("registry"));
			jobs.push_back({recomp, list, tr("list the %1 module's code").arg(QString::fromLatin1(kind))});
		};
		registry("game", m_program_ids);
		registry("bios", {QStringLiteral("bios_rom0"), QStringLiteral("bios_rom1"), QStringLiteral("bios_kernel"), QStringLiteral("bios_loader")});
		registry("vu", m_have_vu ? QStringList{QStringLiteral("--vu"), QStringLiteral("game")} : QStringList{});
		registry("iop", m_have_iop ? QStringList{QStringLiteral("--iop"), QStringLiteral("game")} : QStringList{});
		runAtOnce(std::move(jobs), [this, from]() {
			// (Not written, the next compile translates again.)
			WriteText(QDir(m_in.folder).filePath(QStringLiteral("work/translated-from.txt")), TranslatedFrom(m_in.folder, from));
			compileAll();
		});
	}

	void Pipeline::compileAll()
	{
		const QDir folder(m_in.folder);
		const QString gen = folder.filePath(QStringLiteral("work/generated"));
		const QString obj = m_objects;
		const QString entry = QDir(m_in.toolchain).filePath(QStringLiteral("src/module_entry.cpp"));
		const QString counts = QDir(m_in.toolchain).filePath(platform::kCountsSource);
		const std::pair<const char*, QStringList> kinds[] = {
			{"game", Files(gen, QStringLiteral("game*.cpp"))},
			{"bios", Files(QDir(gen).filePath(QStringLiteral("bios")), QStringLiteral("*.cpp"))},
			{"vu", Files(QDir(gen).filePath(QStringLiteral("vu")), QStringLiteral("*.cpp"))},
			{"iop", Files(QDir(gen).filePath(QStringLiteral("iop")), QStringLiteral("*.cpp"))},
		};
		for (const auto& [kind_name, sources] : kinds)
		{
			const QString kind = QString::fromLatin1(kind_name);
			const QString dir = QDir(obj).filePath(kind);
			QDir().mkpath(dir);
			QStringList all = sources;
			all += {QDir(gen).filePath(QStringLiteral("registry_%1.cpp").arg(kind)), entry};
			for (const QString& source : all)
				m_compiles.push_back({kind, source, QDir(dir).filePath(QFileInfo(source).completeBaseName() + platform::kObject), false, source == entry});
			// A module made to count hands the host its counts (docs/adr/0045).
			if (m_in.count)
				m_compiles.push_back({kind, counts, QDir(dir).filePath(QFileInfo(counts).completeBaseName() + platform::kObject), true, true});
		}
		// An object made with something else (another compiler, other flags, a
		// header of those its source includes; to count, or with other counts, or
		// without) goes, and the folder says of every object what it is made with
		// before the first is compiled: an object that is there is so made. A
		// game's own recompile then compiles only what is not there, or is newer
		// than its object (docs/adr/0072).
		const QStringList plain = CompileFlags(false, QString());
		const QStringList flags = CompileFlags(m_in.count, m_profile.isEmpty() ? QString() : QString::fromLatin1(Sha256(m_profile).toHex()));
		const QMap<QString, QString> before = m_in.incremental ? ReadMadeWith(obj) : QMap<QString, QString>();
		QMap<QString, QString> now;
		for (const Compile& c : m_compiles)
		{
			const QString name = c.kind + QLatin1Char('/') + QFileInfo(c.object).fileName();
			const QString made = m_tools.made(c.source, c.plain ? plain : flags);
			now.insert(name, made);
			if (before.value(name) == made || !QFileInfo::exists(c.object))
				continue;
			if (!QFile::remove(c.object))
			{
				fail(tr("%1 cannot be written.").arg(QDir::toNativeSeparators(c.object)));
				return;
			}
		}
		m_tools.keep();
		if (!WriteMadeWith(obj, now))
		{
			fail(tr("Cannot write %1.").arg(QDir(obj).filePath(QStringLiteral("made-with.txt"))));
			return;
		}
		// What a PS2Native up to 0.6 said of them.
		QFile::remove(QDir(obj).filePath(QStringLiteral("toolchain.txt")));
		for (size_t i = 0; i < m_compiles.size(); i++)
		{
			const Compile& c = m_compiles[i];
			if (!m_in.incremental || (c.tools ? !QFileInfo::exists(c.object) : Stale(c.source, c.object)))
				m_todo.push_back(i);
		}
		int of_the_game = 0;
		for (const size_t i : m_todo)
		{
			const Compile& c = m_compiles[i];
			of_the_game += c.tools || QFileInfo(c.source).completeBaseName().startsWith(QStringLiteral("registry_")) ? 0 : 1;
		}
		emit compiling(of_the_game);
		if (m_todo.empty())
			emit stage(tr("Nothing to compile: the %1 files are as they were").arg(m_compiles.size()));
		else if (m_todo.size() == m_compiles.size())
			emit stage(tr("Compiling %1 files, %2 at a time").arg(m_todo.size()).arg(m_jobs));
		else
			emit stage(tr("Compiling %1 of %2 files, the others as they were, %3 at a time").arg(m_todo.size()).arg(m_compiles.size()).arg(m_jobs));
		emit progress(0, static_cast<int>(m_todo.size()));
		startCompiles();
	}

	void Pipeline::startCompiles()
	{
		if (!m_running)
			return;
		if (m_compiles_done == static_cast<int>(m_todo.size()))
		{
			link();
			return;
		}
		while (m_compiles_running < m_jobs && m_next_compile < m_todo.size())
		{
			const Compile c = m_compiles[m_todo[m_next_compile++]];
			QProcess* p = new QProcess(this);
			m_compile_processes.push_back(p);
			p->setProcessChannelMode(QProcess::MergedChannels);
			p->setProgram(tool(platform::kCompiler));
			p->setArguments(platform::CompileArguments(m_in.toolchain, c.object, c.source, c.plain ? QStringList() : m_profile_arguments));
			m_compiles_running++;
			connect(p, &QProcess::finished, this, [this, p, c](int code, QProcess::ExitStatus status) {
				m_compiles_running--;
				m_compile_processes.erase(std::find(m_compile_processes.begin(), m_compile_processes.end(), p));
				const QString output = QString::fromLocal8Bit(p->readAll()).trimmed();
				p->deleteLater();
				// One stopped because another failed, or because the user stopped it all.
				if (!m_running)
					return;
				if (m_cancelled)
				{
					fail(tr("Stopped."));
					return;
				}
				if (status != QProcess::NormalExit || code != 0)
				{
					emit line(tr("%1 did not compile:").arg(QFileInfo(c.source).fileName()));
					if (!output.isEmpty())
						emit line(output);
					fail(tr("%1 did not compile (%2 exit code %3).").arg(QFileInfo(c.source).fileName(), platform::kCompiler).arg(code));
					return;
				}
				m_compiles_done++;
				emit progress(m_compiles_done, static_cast<int>(m_todo.size()));
				startCompiles();
			});
			connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError error) {
				if (error == QProcess::FailedToStart)
					fail(tr("%1 did not start.").arg(p->program()));
			});
			p->start();
		}
	}

	void Pipeline::link()
	{
		emit stage(tr("Linking the game's four modules"));
		const QString obj = m_objects;
		const QString modules = m_in.modules.isEmpty() ? m_in.folder : m_in.modules;
		if (!QDir().mkpath(modules))
		{
			fail(tr("Cannot make %1.").arg(QDir::toNativeSeparators(modules)));
			return;
		}
		std::deque<Job> jobs;
		// The game's functions, and the BIOS's, placed in the order its sessions
		// ran them (ADR 0044): the functions that run together near one another.
		// The micro code and the IOP's code are blocks no session lists.
		const QString order = QDir(m_in.folder).filePath(QStringLiteral("captures/functions-ran.txt"));
		const bool ordered = QFileInfo::exists(order);
		for (const char* kind_name : {"game", "bios", "vu", "iop"})
		{
			const QString kind = QString::fromLatin1(kind_name);
			const QString rsp = QDir(obj).filePath(kind + QStringLiteral(".rsp"));
			QFile file(rsp);
			if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
			{
				fail(tr("Cannot write %1.").arg(rsp));
				return;
			}
			for (const Compile& c : m_compiles)
			{
				if (c.kind == kind)
					file.write((QStringLiteral("\"") + QDir::toNativeSeparators(c.object) + QStringLiteral("\"\n")).toUtf8());
			}
			file.close();
			const bool placed = ordered && (kind == QStringLiteral("game") || kind == QStringLiteral("bios"));
			jobs.push_back({tool(platform::LinkProgram()),
				platform::LinkArguments(m_in.toolchain, kind, QDir(modules).filePath(platform::Module(kind)), rsp,
					QDir(obj).filePath(QStringLiteral("ps2n-%1.lib").arg(kind)), placed ? order : QString(), m_in.count),
				placed ? tr("link %1, its functions in the order the sessions ran them").arg(platform::Module(kind)) :
						 tr("link %1").arg(platform::Module(kind))});
		}
		runInTurn(std::move(jobs), [this]() {
			// What these modules were compiled from, for a recompile of the
			// game's own to tell whether a session met anything new: modules to
			// play with, not those made to count.
			if (!m_in.count &&
				!WriteText(QDir(m_in.folder).filePath(QStringLiteral("work/compiled-from.txt")), m_fingerprint + QLatin1Char('\n')))
			{
				fail(tr("Cannot write %1.").arg(QDir(m_in.folder).filePath(QStringLiteral("work/compiled-from.txt"))));
				return;
			}
			m_running = false;
			emit finished(true, QString());
		});
	}

	void Pipeline::runAtOnce(std::deque<Job> jobs, std::function<void()> next)
	{
		m_turn = std::move(jobs);
		m_after_turn = std::move(next);
		startAtOnce();
	}

	void Pipeline::startAtOnce()
	{
		if (!m_running)
			return;
		if (m_cancelled)
		{
			fail(tr("Stopped."));
			return;
		}
		if (m_turn.empty() && m_compile_processes.empty())
		{
			std::function<void()> next = std::move(m_after_turn);
			m_after_turn = nullptr;
			next();
			return;
		}
		while (m_running && !m_turn.empty() && static_cast<int>(m_compile_processes.size()) < m_jobs)
		{
			const Job job = std::move(m_turn.front());
			m_turn.pop_front();
			emit line(job.describe);
			QProcess* p = new QProcess(this);
			m_compile_processes.push_back(p);
			p->setProcessChannelMode(QProcess::MergedChannels);
			p->setProgram(job.program);
			p->setArguments(job.arguments);
			connect(p, &QProcess::finished, this, [this, p, job](int code, QProcess::ExitStatus status) {
				const QString output = QString::fromLocal8Bit(p->readAll()).trimmed();
				m_compile_processes.erase(std::find(m_compile_processes.begin(), m_compile_processes.end(), p));
				p->deleteLater();
				// One stopped because another failed, or because the user stopped it all.
				if (!m_running)
					return;
				if (m_cancelled)
				{
					fail(tr("Stopped."));
					return;
				}
				if (status != QProcess::NormalExit || code != 0)
				{
					if (!output.isEmpty())
						emit line(output);
					fail(tr("%1 failed (exit code %2).").arg(job.describe).arg(code));
					return;
				}
				startAtOnce();
			});
			connect(p, &QProcess::errorOccurred, this, [this, p, job](QProcess::ProcessError error) {
				if (error != QProcess::FailedToStart)
					return;
				// (It does not end then, having never begun.)
				m_compile_processes.erase(std::find(m_compile_processes.begin(), m_compile_processes.end(), p));
				p->deleteLater();
				fail(tr("%1: %2 did not start.").arg(job.describe, job.program));
			});
			p->start();
		}
	}

	void Pipeline::runInTurn(std::deque<Job> jobs, std::function<void()> next)
	{
		m_turn = std::move(jobs);
		m_after_turn = std::move(next);
		runNextInTurn();
	}

	void Pipeline::runNextInTurn()
	{
		if (!m_running)
			return;
		if (m_cancelled)
		{
			fail(tr("Stopped."));
			return;
		}
		if (m_turn.empty())
		{
			std::function<void()> next = std::move(m_after_turn);
			m_after_turn = nullptr;
			next();
			return;
		}
		const Job job = std::move(m_turn.front());
		m_turn.pop_front();
		emit line(job.describe);
		m_process = new QProcess(this);
		m_process->setProcessChannelMode(QProcess::MergedChannels);
		m_process->setProgram(job.program);
		m_process->setArguments(job.arguments);
		connect(m_process, &QProcess::finished, this, [this, job](int code, QProcess::ExitStatus status) {
			const QString output = QString::fromLocal8Bit(m_process->readAll()).trimmed();
			m_process->deleteLater();
			m_process = nullptr;
			if (m_cancelled)
			{
				fail(tr("Stopped."));
				return;
			}
			if (status != QProcess::NormalExit || code != 0)
			{
				if (!output.isEmpty())
					emit line(output);
				fail(tr("%1 failed (exit code %2).").arg(job.describe).arg(code));
				return;
			}
			runNextInTurn();
		});
		connect(m_process, &QProcess::errorOccurred, this, [this, job](QProcess::ProcessError error) {
			if (error == QProcess::FailedToStart)
				fail(tr("%1: %2 did not start.").arg(job.describe, job.program));
		});
		m_process->start();
	}
} // namespace ps2n::wizard
