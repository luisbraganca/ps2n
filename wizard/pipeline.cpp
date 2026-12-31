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

#include "merge_plan.h"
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
			if (input.vu0_clamp >= 0)
				hash.addData(QStringLiteral("vu0 clamp %1\n").arg(input.vu0_clamp).toUtf8());
		}

		QString Hash(const QString& text)
		{
			return QString::fromLatin1(QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256).toHex());
		}

		// A piece of the translating, which needs nothing of the others: what
		// ps2n-recomp is run with for it, what it is translated from and with, and
		// what it writes.
		struct Piece
		{
			QString name;
			QStringList arguments;
			QString describe; // what the log says it is
			QString from;
			QStringList files; // in work/generated: "game_part*", "bios/*"
			bool disc = false; // it takes an executable from the disc image
		};

		// The files a piece wrote, each by its name and its size: not by its time,
		// which a folder copied elsewhere may have anew.
		QString Written(const QString& folder, const Piece& piece)
		{
			const QDir gen(QDir(folder).filePath(QStringLiteral("work/generated")));
			QStringList files;
			for (const QString& pattern : piece.files)
			{
				const qsizetype slash = pattern.indexOf(QLatin1Char('/'));
				const QString where = pattern.left(slash + 1);
				for (const QFileInfo& file : QDir(gen.filePath(where)).entryInfoList({pattern.mid(slash + 1)}, QDir::Files))
					files.push_back(QStringLiteral("%1%2 %3").arg(where, file.fileName()).arg(file.size()));
			}
			files.sort();
			return Hash(files.join(QLatin1Char('\n')));
		}

		// The pieces, in the order they are listed in. One that takes an executable
		// from the disc image has its arguments whole once that is extracted.
		std::vector<Piece> PiecesOf(const PipelineInput& input, Toolchain& tools)
		{
			const QDir folder(input.folder);
			const QString disc = folder.filePath(QStringLiteral("work/disc"));
			const QDir gen(folder.filePath(QStringLiteral("work/generated")));
			const QDir own(folder.filePath(QStringLiteral("captures")));
			const auto captured = [&](const char* kind) {
				const QString file = own.filePath(QString::fromLatin1(kind) + QStringLiteral(".toml"));
				return QFileInfo::exists(file) ? file : QString();
			};
			const QString capture = captured("capture");
			const QString bios_capture = captured("bios-capture");
			const QString vu_capture = captured("vu-capture");
			const QString iop_capture = captured("iop-capture");
			const QString boot = QDir(disc).filePath(Leaf(input.executables.front()));

			// The settings the game is played with that its code is made for: what
			// the recompiler decides COP2 instructions with (ADR 0046), the mVU flag
			// hack among it, and the EE FPU's clamping mode Full (ADR 0069); and
			// VU0's clamp mode (ADR 0097).
			QStringList made_for;
			if (input.cop2_full_sync)
				made_for += {QStringLiteral("--cop2-full-sync"), QStringLiteral("on")};
			if (!input.cop2_flag_hack)
				made_for += {QStringLiteral("--cop2-flag-hack"), QStringLiteral("off")};
			if (input.fpu_full)
				made_for += {QStringLiteral("--fpu-full"), QStringLiteral("on")};
			if (input.vu0_clamp >= 0)
				made_for += {QStringLiteral("--vu0-clamp"), QLatin1String(kVu0ClampNames[input.vu0_clamp])};
			const QString recompiler = tools.translator();
			const QString settings = made_for.join(QLatin1Char(' '));
			// The disc image, of which the whole is not read for this, by its name,
			// its size and its time: one that is moved is the same.
			const QFileInfo image(input.image);
			const QString from_disc =
				QStringLiteral("disc %1 %2 %3").arg(image.fileName()).arg(image.size()).arg(image.lastModified().toMSecsSinceEpoch());
			const QString captured_code = FileDigest(capture);

			std::vector<Piece> pieces;
			// As the development build does (tests/tests.cmake): the boot executable
			// in 64 files, one the game loads itself in one file for each 64 KB of
			// it, at most 64, the micro code and the IOP code in 16. And the code
			// sessions met outside the executable, which is all of a game's own code
			// when its executable is a loader (Gran Turismo 3's), in a file for each
			// 64 KB of addresses that holds some, so that what a session adds to it
			// changes the files of its addresses and no other (ADR 0074): those in
			// game_outside\, where an earlier PS2Native given the folder back looks
			// for nothing.
			QStringList ids = {QStringLiteral("game")};
			Piece piece;
			piece.name = QStringLiteral("game");
			piece.arguments = {QStringLiteral("compile"), boot, QStringLiteral("--id"), QStringLiteral("game"), QStringLiteral("--out"),
				gen.filePath(QStringLiteral("game.cpp")), QStringLiteral("--parts"), QStringLiteral("64")};
			piece.arguments += made_for;
			if (!capture.isEmpty())
			{
				piece.arguments += {QStringLiteral("--capture"), capture, QStringLiteral("--outside"), gen.filePath(QStringLiteral("game_outside.cpp")),
					QStringLiteral("--outside-apart")};
				ids.push_back(QStringLiteral("game_outside"));
			}
			piece.describe = QObject::tr("translate %1").arg(Leaf(boot));
			piece.from = Hash(QStringList{recompiler, settings, from_disc, input.executables.front(), captured_code}.join(QLatin1Char('\n')));
			piece.files = {QStringLiteral("game.*"), QStringLiteral("game_part*"), QStringLiteral("game_outside*"), QStringLiteral("game_outside/*")};
			piece.disc = true;
			pieces.push_back(piece);
			for (qsizetype i = 1; i < input.executables.size(); i++)
			{
				const QString file = QDir(disc).filePath(Leaf(input.executables[i]));
				const QString id = LoadedId(input.executables[i]);
				const qint64 parts = std::min<qint64>(64, QFileInfo(file).size() / 65536 + 1);
				piece.name = id;
				piece.arguments = {QStringLiteral("compile"), file, QStringLiteral("--id"), id, QStringLiteral("--out"),
					gen.filePath(id + QStringLiteral(".cpp")), QStringLiteral("--loaded-by"), boot};
				piece.arguments += made_for;
				if (parts > 1)
					piece.arguments += {QStringLiteral("--parts"), QString::number(parts)};
				if (!capture.isEmpty())
					piece.arguments += {QStringLiteral("--capture"), capture};
				piece.describe = QObject::tr("translate %1").arg(Leaf(file));
				piece.from = Hash(
					QStringList{recompiler, settings, from_disc, input.executables.front(), input.executables[i], captured_code}.join(QLatin1Char('\n')));
				piece.files = {id + QStringLiteral(".*"), id + QStringLiteral("_part*")};
				pieces.push_back(piece);
				ids.push_back(id);
			}
			piece.disc = false;
			piece.name = QStringLiteral("bios");
			piece.arguments = {QStringLiteral("bios"), input.bios, QStringLiteral("--out-dir"), gen.filePath(QStringLiteral("bios"))};
			piece.arguments += made_for;
			if (!bios_capture.isEmpty())
				piece.arguments += {QStringLiteral("--capture"), bios_capture};
			piece.describe = QObject::tr("translate the BIOS");
			piece.from = Hash(QStringList{recompiler, settings, FileDigest(input.bios), FileDigest(bios_capture)}.join(QLatin1Char('\n')));
			piece.files = {QStringLiteral("bios/*")};
			pieces.push_back(piece);
			if (!vu_capture.isEmpty())
			{
				piece.name = QStringLiteral("vu");
				piece.arguments = {QStringLiteral("vu"), vu_capture, QStringLiteral("--id"), QStringLiteral("game"), QStringLiteral("--out"),
					gen.filePath(QStringLiteral("vu/vu_game.cpp")), QStringLiteral("--parts"), QStringLiteral("16")};
				piece.describe = QObject::tr("translate the micro code met so far");
				piece.from = Hash(QStringList{recompiler, FileDigest(vu_capture)}.join(QLatin1Char('\n')));
				piece.files = {QStringLiteral("vu/*")};
				pieces.push_back(piece);
			}
			if (!iop_capture.isEmpty())
			{
				piece.name = QStringLiteral("iop");
				piece.arguments = {QStringLiteral("iop"), iop_capture, QStringLiteral("--id"), QStringLiteral("game"), QStringLiteral("--out"),
					gen.filePath(QStringLiteral("iop/iop_game.cpp")), QStringLiteral("--parts"), QStringLiteral("16")};
				piece.describe = QObject::tr("translate the IOP code met so far");
				piece.from = Hash(QStringList{recompiler, FileDigest(iop_capture)}.join(QLatin1Char('\n')));
				piece.files = {QStringLiteral("iop/*")};
				pieces.push_back(piece);
			}
			const auto registry = [&](const char* kind_name, const QStringList& list) {
				const QString kind = QString::fromLatin1(kind_name);
				const QString file = QStringLiteral("registry_%1.cpp").arg(kind);
				piece.name = QStringLiteral("registry_") + kind;
				piece.arguments = QStringList{QStringLiteral("registry"), QStringLiteral("--out"), gen.filePath(file)} + list;
				piece.describe = QObject::tr("list the %1 module's code").arg(kind);
				piece.from = Hash(QStringList{recompiler, list.join(QLatin1Char(' '))}.join(QLatin1Char('\n')));
				piece.files = {file};
				pieces.push_back(piece);
			};
			registry("game", ids);
			registry("bios", {QStringLiteral("bios_rom0"), QStringLiteral("bios_rom1"), QStringLiteral("bios_kernel"), QStringLiteral("bios_loader")});
			registry("vu", vu_capture.isEmpty() ? QStringList{} : QStringList{QStringLiteral("--vu"), QStringLiteral("game")});
			registry("iop", iop_capture.isEmpty() ? QStringList{} : QStringList{QStringLiteral("--iop"), QStringLiteral("game")});
			return pieces;
		}

		// work/translated-from.txt: "<piece> <what from and with> <what it wrote>", a
		// line to each piece whose files are what its translating left.
		QString TranslatedFile(const QString& folder)
		{
			return QDir(folder).filePath(QStringLiteral("work/translated-from.txt"));
		}
		QMap<QString, QString> ReadTranslated(const QString& folder)
		{
			QMap<QString, QString> said;
			for (const QString& line : ReadText(TranslatedFile(folder)).split(QLatin1Char('\n'), Qt::SkipEmptyParts))
			{
				const qsizetype space = line.indexOf(QLatin1Char(' '));
				if (space > 0)
					said.insert(line.left(space), line.mid(space + 1).trimmed());
			}
			return said;
		}
		bool WriteTranslated(const QString& folder, const QMap<QString, QString>& said)
		{
			QString text;
			for (auto it = said.constBegin(); it != said.constEnd(); ++it)
				text += it.key() + QLatin1Char(' ') + it.value() + QLatin1Char('\n');
			return WriteText(TranslatedFile(folder), text);
		}

		// What a file's front half writes: beside its object, while it is compiled.
		QString BitcodeOf(const QString& object)
		{
			const QFileInfo file(object);
			return file.dir().filePath(file.completeBaseName() + platform::kBitcode);
		}

		// An object that is found to be what it would be made into is written
		// again as far as its time goes: newer than its source.
		void Touch(const QString& object)
		{
			QFile file(object);
			if (file.open(QIODevice::ReadWrite))
				file.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);
		}
	} // namespace

	QString FingerprintOf(const PipelineInput& input, Toolchain& tools)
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
		// The order the IOP's compiled blocks are placed in (ADR 0097), likewise:
		// a session that ran blocks no session ran before has them placed.
		QFile iop_order(own.filePath(QStringLiteral("iop-functions-ran.txt")));
		if (iop_order.open(QIODevice::ReadOnly))
		{
			hash.addData(QByteArrayView("iop-functions-ran\n"));
			hash.addData(iop_order.readAll());
			hash.addData(QByteArrayView("\n--\n"));
		}
		hash.addData(input.executables.join(QLatin1Char('\n')).toUtf8());
		// What the C++ is translated and compiled with: a folder whose programs
		// were brought up to date compiles again what they change of it before its
		// next start, the modules of an older recompiler and runtime being no
		// longer the ones its runtime loads (ADR 0046). By contents (ADR 0072):
		// the same programs built again, or changed only where no game's code is
		// made from them, change nothing of it.
		hash.addData(QByteArrayView("\n--made with\n"));
		hash.addData(tools.everything(input.count).toUtf8());
		AddSettings(hash, input);
		return QString::fromLatin1(hash.result().toHex());
	}

	bool ModulesStand(const PipelineInput& input, Toolchain& tools)
	{
		return ReadText(QDir(input.folder).filePath(QStringLiteral("work/compiled-from.txt"))).trimmed() == FingerprintOf(input, tools);
	}

	QStringList Pipeline::toTranslate()
	{
		// (An earlier PS2Native that compiled since said nothing of this.)
		const QMap<QString, QString> said =
			m_in.incremental && !CompiledByEarlier(m_objects) ? ReadTranslated(m_in.folder) : QMap<QString, QString>();
		QStringList names;
		for (const Piece& piece : PiecesOf(m_in, m_tools))
		{
			if (said.value(piece.name) != piece.from + QLatin1Char(' ') + Written(m_in.folder, piece))
				names.push_back(piece.name);
		}
		return names;
	}

	void Pipeline::start(const PipelineInput& input)
	{
		m_in = input;
		m_run++;
		m_compile_processes.clear();
		m_running = true;
		m_cancelled = false;
		m_nothing_new = false;
		m_fingerprint.clear();
		m_compiles.clear();
		m_todo.clear();
		m_next_compile = 0;
		m_compiles_done = 0;
		m_compiles_running = 0;
		m_pieces.clear();
		m_back_halves = 0;
		m_code_compiled = 0;
		m_records_taken = 0;
		m_said_compiling = false;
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
		const QString iop_order = QDir(own).filePath(QStringLiteral("iop-functions-ran.txt"));
		// Where what was met is written down: each session's folder; and, before
		// them, the record of the game's opening the wizard ran before the game
		// was first played (captures/opening-<time>, docs/adr/0080), which came
		// first. Among the sessions, in the order of their times, what a session
		// had met when the player compiled it at the menu over the game
		// (captures/paused-<time>, docs/adr/0082). Each by the name merged.txt
		// knows it by.
		std::vector<std::pair<QString, QString>> sources;
		const QDir captures(own);
		for (const QString& opening : captures.entryList({QStringLiteral("opening-*")}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
			sources.push_back({opening, captures.filePath(opening)});
		std::vector<std::pair<QString, std::pair<QString, QString>>> timed; // by the time in the name
		for (const QString& session : sessions.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
			timed.push_back({session, {session, sessions.filePath(session)}});
		for (const QString& paused : captures.entryList({QStringLiteral("paused-*")}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
			timed.push_back({paused.mid(7), {paused, captures.filePath(paused)}});
		std::stable_sort(timed.begin(), timed.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		for (const auto& [time, source] : timed)
			sources.push_back(source);
		// Which of the record's files the folder's captures held when this
		// compile began.
		std::set<std::string> folder_holds;
		for (const std::string& file : merge::RecordFiles())
		{
			if (QFileInfo::exists(QDir(own).filePath(QString::fromStdString(file))))
				folder_holds.insert(file);
		}
		for (const auto& [session, where] : sources)
		{
			const QDir from_dir(where);
			std::set<std::string> holds;
			for (const std::string& file : merge::RecordFiles())
			{
				if (QFileInfo::exists(from_dir.filePath(QString::fromStdString(file))))
					holds.insert(file);
			}
			// A session still being played holds none of its record yet, and is
			// neither merged nor named (merge_plan.h; ADR 0084).
			if (!merge::Takes(merged.count(session) != 0, holds, folder_holds))
				continue;
			const QString ran = from_dir.filePath(QStringLiteral("functions-ran.txt"));
			merged.insert(session);
			m_records_taken++;
			// The functions it ran, in the order they first ran, after those of
			// the sessions before it (ADR 0044): the order the next link places
			// the game's functions in.
			if (QFileInfo::exists(ran) && !MergeOrder(order, ran))
			{
				fail(tr("Cannot write %1.").arg(QDir::toNativeSeparators(order)));
				return;
			}
			// The IOP's compiled blocks it ran, those it ran most first, after
			// those of the sessions before it (ADR 0097): the order the next link
			// places the IOP's in.
			const QString iop_ran = from_dir.filePath(QStringLiteral("iop-functions-ran.txt"));
			if (QFileInfo::exists(iop_ran) && !MergeOrder(iop_order, iop_ran))
			{
				fail(tr("Cannot write %1.").arg(QDir::toNativeSeparators(iop_order)));
				return;
			}
			for (const auto& [kind, command] : kinds)
			{
				const QString name = QString::fromLatin1(kind) + QStringLiteral(".toml");
				const QString from = from_dir.filePath(name);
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
			m_pieces = toTranslate();
			const std::vector<Piece> pieces = PiecesOf(m_in, m_tools);
			const bool disc = std::any_of(
				pieces.begin(), pieces.end(), [this](const Piece& piece) { return piece.disc && m_pieces.contains(piece.name); });
			// What ps2n-recomp would write is there already: only what it is compiled
			// with is another, or the order the functions are placed in.
			if (m_pieces.isEmpty())
			{
				emit line(tr("what the C++ is translated from and with is as it was: not translated again"));
				compileAll();
			}
			else if (disc)
				extract();
			else
				translate();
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
		const QDir folder(m_in.folder);
		const QString gen = folder.filePath(QStringLiteral("work/generated"));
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
		const std::vector<Piece> pieces = PiecesOf(m_in, m_tools);
		// What is said of a piece translated now is said once all of them have
		// ended well; the others' stands.
		QMap<QString, QString> said = m_in.incremental ? ReadTranslated(m_in.folder) : QMap<QString, QString>();
		QMap<QString, QString> kept, from;
		std::deque<Job> jobs;
		const QString recomp = tool(platform::Program(QStringLiteral("ps2n-recomp")));
		for (const Piece& piece : pieces)
		{
			if (m_pieces.contains(piece.name))
			{
				from.insert(piece.name, piece.from);
				jobs.push_back({recomp, piece.arguments, piece.describe});
			}
			else
				kept.insert(piece.name, said.value(piece.name));
		}
		if (!WriteTranslated(m_in.folder, kept))
		{
			fail(tr("Cannot write %1.").arg(TranslatedFile(m_in.folder)));
			return;
		}
		emit stage(kept.isEmpty() ? tr("Translating the game's code and the BIOS's to C++") :
									tr("Translating what is new of the game's code to C++"));
		runAtOnce(std::move(jobs), [this, kept, from]() {
			QMap<QString, QString> now = kept;
			for (const Piece& piece : PiecesOf(m_in, m_tools))
			{
				if (from.contains(piece.name))
					now.insert(piece.name, from.value(piece.name) + QLatin1Char(' ') + Written(m_in.folder, piece));
			}
			// (Not written, the next compile translates them again.)
			WriteTranslated(m_in.folder, now);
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
			{"game", Files(gen, QStringLiteral("game*.cpp")) + Files(QDir(gen).filePath(QStringLiteral("game_outside")), QStringLiteral("*.cpp"))},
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
		// An object stands where it is there, made with what it would be made with
		// now and not older than its source (docs/adr/0072). Of the others the front
		// half is compiled: what their source comes to (docs/adr/0073).
		if (m_in.incremental && !ForgetEarlier(obj))
		{
			fail(tr("%1 cannot be written.").arg(QDir::toNativeSeparators(obj)));
			return;
		}
		m_plain_flags = CompileFlags(false, QString());
		m_flags = CompileFlags(m_in.count, m_profile.isEmpty() ? QString() : QString::fromLatin1(Sha256(m_profile).toHex()));
		for (size_t i = 0; i < m_compiles.size(); i++)
		{
			Compile& c = m_compiles[i];
			// (One that was stopped may have left it.)
			QFile::remove(BitcodeOf(c.object));
			c.made = m_tools.made(c.source, c.plain ? m_plain_flags : m_flags);
			const bool there = m_in.incremental && QFileInfo::exists(c.object) && (c.tools || !Stale(c.source, c.object));
			const ObjectNote note = there ? ReadNote(c.object) : ObjectNote();
			if (!there || note.made != c.made)
				m_todo.push_back(i);
		}
		m_tools.keep();
		if (m_todo.empty())
			emit stage(tr("Nothing to compile: the %1 files are as they were").arg(m_compiles.size()));
		else if (m_todo.size() == m_compiles.size())
			emit stage(tr("Compiling %1 files, %2 at a time").arg(m_todo.size()).arg(m_jobs));
		else
			emit stage(tr("Compiling what changes of %1 of %2 files, the others as they were, %3 at a time")
						   .arg(m_todo.size())
						   .arg(m_compiles.size())
						   .arg(m_jobs));
		emit progress(0, static_cast<int>(m_todo.size()));
		startCompiles();
	}

	void Pipeline::startCompiles()
	{
		if (!m_running)
			return;
		if (m_compiles_done == static_cast<int>(m_todo.size()))
		{
			if (!m_todo.empty())
				emit line(tr("%1 of the %2 files came to other code than before and were compiled").arg(m_back_halves).arg(m_todo.size()));
			link();
			return;
		}
		while (m_running && m_compiles_running < m_jobs && m_next_compile < m_todo.size())
			startFront(m_todo[m_next_compile++]);
	}

	void Pipeline::startFront(size_t index)
	{
		m_compiles_running++;
		const Compile& c = m_compiles[index];
		runCompiler(c, platform::FrontArguments(m_in.toolchain, BitcodeOf(c.object), c.source), [this, index]() {
			const Compile& c = m_compiles[index];
			const QString code = CodeOf(m_tools, c.plain ? m_plain_flags : m_flags, BitcodeOf(c.object));
			if (code.isEmpty())
			{
				fail(tr("%1 cannot be read.").arg(QDir::toNativeSeparators(BitcodeOf(c.object))));
				return;
			}
			const ObjectNote note = m_in.incremental && QFileInfo::exists(c.object) ? ReadNote(c.object) : ObjectNote();
			// The object is what the back half would make again.
			if (!note.code.isEmpty() && note.code == code)
			{
				if (!WriteNote(c.object, {c.made, code}))
				{
					fail(tr("%1 cannot be written.").arg(QDir::toNativeSeparators(c.object)));
					return;
				}
				Touch(c.object);
				compiled(index);
				return;
			}
			startBack(index, code);
		});
	}

	void Pipeline::startBack(size_t index, const QString& code)
	{
		const Compile& c = m_compiles[index];
		if (!c.tools && !QFileInfo(c.source).completeBaseName().startsWith(QStringLiteral("registry_")))
		{
			m_code_compiled++;
			if (!m_said_compiling)
			{
				m_said_compiling = true;
				emit compiling();
			}
		}
		m_back_halves++;
		if (!RemoveNote(c.object) || (QFileInfo::exists(c.object) && !QFile::remove(c.object)))
		{
			fail(tr("%1 cannot be written.").arg(QDir::toNativeSeparators(c.object)));
			return;
		}
		runCompiler(c, platform::BackArguments(m_in.toolchain, c.object, BitcodeOf(c.object), c.plain ? QStringList() : m_profile_arguments),
			[this, index, code]() {
				const Compile& c = m_compiles[index];
				if (!WriteNote(c.object, {c.made, code}))
				{
					fail(tr("%1 cannot be written.").arg(QDir::toNativeSeparators(c.object)));
					return;
				}
				compiled(index);
			});
	}

	void Pipeline::compiled(size_t index)
	{
		QFile::remove(BitcodeOf(m_compiles[index].object));
		m_compiles_running--;
		m_compiles_done++;
		emit progress(m_compiles_done, static_cast<int>(m_todo.size()));
		startCompiles();
	}

	void Pipeline::runCompiler(const Compile& c, const QStringList& arguments, std::function<void()> next)
	{
		QProcess* p = new QProcess(this);
		m_compile_processes.push_back(p);
		p->setProcessChannelMode(QProcess::MergedChannels);
		p->setProgram(tool(platform::kCompiler));
		p->setArguments(arguments);
		const QString source = QFileInfo(c.source).fileName();
		connect(p, &QProcess::finished, this, [this, p, source, next, run = m_run](int code, QProcess::ExitStatus status) {
			const QString output = QString::fromLocal8Bit(p->readAll()).trimmed();
			std::erase(m_compile_processes, p);
			p->deleteLater();
			// One stopped because another failed, or because the user stopped it all.
			if (!m_running || run != m_run)
				return;
			if (m_cancelled)
			{
				fail(tr("Stopped."));
				return;
			}
			if (status != QProcess::NormalExit || code != 0)
			{
				emit line(tr("%1 did not compile:").arg(source));
				if (!output.isEmpty())
					emit line(output);
				fail(tr("%1 did not compile (%2 exit code %3).").arg(source, platform::kCompiler).arg(code));
				return;
			}
			next();
		});
		connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError error) {
			if (error != QProcess::FailedToStart)
				return;
			std::erase(m_compile_processes, p);
			p->deleteLater();
			fail(tr("%1 did not start.").arg(p->program()));
		});
		p->start();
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
		// The IOP's compiled blocks, those the sessions ran most first, after
		// those of the sessions before (ADR 0097): what runs most, together. The
		// micro code is blocks no session lists.
		const QString order = QDir(m_in.folder).filePath(QStringLiteral("captures/functions-ran.txt"));
		const bool ordered = QFileInfo::exists(order);
		const QString iop_order = QDir(m_in.folder).filePath(QStringLiteral("captures/iop-functions-ran.txt"));
		const bool iop_ordered = QFileInfo::exists(iop_order);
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
			const bool iop_placed = iop_ordered && kind == QStringLiteral("iop");
			jobs.push_back({tool(platform::LinkProgram()),
				platform::LinkArguments(m_in.toolchain, kind, QDir(modules).filePath(platform::Module(kind)), rsp,
					QDir(obj).filePath(QStringLiteral("ps2n-%1.lib").arg(kind)), placed ? order : iop_placed ? iop_order : QString(),
					m_in.count),
				placed ? tr("link %1, its functions in the order the sessions ran them").arg(platform::Module(kind)) :
				iop_placed ? tr("link %1, the functions the sessions ran most first").arg(platform::Module(kind)) :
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
			connect(p, &QProcess::finished, this, [this, p, job, run = m_run](int code, QProcess::ExitStatus status) {
				const QString output = QString::fromLocal8Bit(p->readAll()).trimmed();
				std::erase(m_compile_processes, p);
				p->deleteLater();
				// One stopped because another failed, or because the user stopped it all.
				if (!m_running || run != m_run)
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
				std::erase(m_compile_processes, p);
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
