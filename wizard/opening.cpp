// SPDX-License-Identifier: GPL-3.0-or-later
//
// See opening.h.

#include "opening.h"

#include "platform.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QRegularExpression>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ps2n::wizard
{
	namespace
	{
		bool CopyInto(const QString& from, const QString& to)
		{
			QFile::remove(to);
			return QFile::copy(from, to);
		}

		bool WriteBytes(const QString& path, const QByteArray& bytes)
		{
			QFile file(path);
			return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(bytes) == bytes.size();
		}

		QString Native(const QString& path)
		{
			return QDir::toNativeSeparators(path);
		}

#if defined(_WIN32)
		// The desktop the run is on (as scripts\windows\hidden.ps1's): a window or
		// a message box there is nobody's to see.
		wchar_t kDesktop[] = L"ps2n-opening";
#endif

		// The kinds of what a run writes down of the code it met, as a session's
		// (Pipeline::mergeCaptures merges them).
		const char* const kRecorded[] = {"capture.toml", "vu-capture.toml", "iop-capture.toml", "bios-capture.toml"};
	} // namespace

	Opening::Opening(QObject* parent)
		: QObject(parent)
	{
		m_watch.setInterval(5000);
		connect(&m_watch, &QTimer::timeout, this, [this]() {
			if (!m_process)
				return;
			// A run that has said nothing of its progress for a minute and a half
			// (two and a half before its first frame line: the machine starts and
			// the BIOS boots), or that has gone a minute past its time, is stopped:
			// a message box waiting on its desktop, or a game gone wrong.
			const QDateTime now = QDateTime::currentDateTime();
			const qint64 silent = m_heard.secsTo(now);
			const qint64 ran = m_started.secsTo(now);
			const bool heard_any = m_heard != m_started;
			if (silent > (heard_any ? 90 : 150) || ran > m_in.seconds + 60)
			{
				emit line(tr("The opening's run said nothing for %1 seconds, after %2 in all: it is stopped.").arg(silent).arg(ran));
				m_killed = true;
				m_process->kill();
			}
		});
	}

	Opening::~Opening()
	{
		// The wizard closed while the run goes on: the page this would tell is
		// being destroyed with it (a widget deletes its children before its
		// connections go), so the run is stopped and cleared away unannounced.
		blockSignals(true);
		cancel();
	}

	bool Opening::prepare(QString* error)
	{
		const QDir folder(m_in.folder);
		m_run = folder.filePath(QStringLiteral("work/opening/run"));
		QDir(m_run).removeRecursively();
		const QDir r(m_run);
		for (const char* dir : {"bios", "memcards/Mcd001.ps2", "memcards/Mcd002.ps2", "data/PCSX2/gamesettings", "data/PCSX2/patches"})
		{
			if (!QDir().mkpath(r.filePath(QString::fromLatin1(dir))))
			{
				*error = tr("Cannot make %1.").arg(Native(r.filePath(QString::fromLatin1(dir))));
				return false;
			}
		}

		// The BIOS image, and the images beside it the core loads (ROM1, ROM2,
		// EROM): the console's NVRAM is then written beside the copy.
		const QFileInfo bios(m_in.bios);
		bool copied = CopyInto(m_in.bios, r.filePath(QStringLiteral("bios/") + bios.fileName()));
		for (const QFileInfo& beside : bios.dir().entryInfoList(QDir::Files))
		{
			const QString kind = beside.suffix().toLower();
			if (beside.completeBaseName().compare(bios.completeBaseName(), Qt::CaseInsensitive) != 0 ||
				!(kind == QStringLiteral("rom1") || kind == QStringLiteral("rom2") || kind == QStringLiteral("erom")))
				continue;
			// Under the extension in lower case, the one the core asks for.
			copied &= CopyInto(beside.absoluteFilePath(), r.filePath(QStringLiteral("bios/%1.%2").arg(bios.completeBaseName(), kind)));
		}

		// Two memory cards, formatted and empty (opening_plan.h).
		const std::vector<uint8_t> block = opening::FormattedSuperblock();
		const QByteArray card(reinterpret_cast<const char*>(block.data()), static_cast<qsizetype>(block.size()));
		copied &= WriteBytes(r.filePath(QStringLiteral("memcards/Mcd001.ps2/_pcsx2_superblock")), card);
		copied &= WriteBytes(r.filePath(QStringLiteral("memcards/Mcd002.ps2/_pcsx2_superblock")), card);

		// The game's own settings file and patch file, as the wizard wrote them:
		// the run meets the code the game is played with.
		const QDir settings(folder.filePath(QStringLiteral("data/PCSX2/gamesettings")));
		for (const QString& ini : settings.entryList({QStringLiteral("*.ini")}, QDir::Files))
			copied &= CopyInto(settings.filePath(ini), r.filePath(QStringLiteral("data/PCSX2/gamesettings/") + ini));
		const QDir patches(folder.filePath(QStringLiteral("data/PCSX2/patches")));
		for (const QString& pnach : patches.entryList({QStringLiteral("*.pnach")}, QDir::Files))
			copied &= CopyInto(patches.filePath(pnach), r.filePath(QStringLiteral("data/PCSX2/patches/") + pnach));

		// The controller's presses.
		QByteArray pad;
		for (const std::string& text : opening::PadScript(m_in.frames))
			pad += QByteArray::fromStdString(text) + '\n';
		copied &= WriteBytes(r.filePath(QStringLiteral("press.pad")), pad);

		// Where what it met is written down.
		m_record = folder.filePath(QStringLiteral("captures/opening-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")));
		QDir(m_record).removeRecursively();
		copied &= QDir().mkpath(m_record);
		if (!copied)
		{
			*error = tr("Cannot put what the opening's run plays with into %1.").arg(Native(m_run));
			return false;
		}
		return true;
	}

	void Opening::start(const OpeningInput& input)
	{
		m_in = input;
		m_quiet = opening::Quiet();
		m_stop_written = false;
		m_killed = false;
		m_cancelled = false;
		m_pending.clear();
		QString error;
		if (!prepare(&error))
		{
			fail(error);
			return;
		}

		// The runtime's options as the game's launcher has them (package.cpp,
		// settings.txt), but a window's, and where it keeps what it plays with,
		// which the run has copies of; and what a run without a window is given
		// to write down what it met.
		const QDir r(m_run);
		const QDir out(m_record);
		QStringList arguments = {QStringLiteral("-modules"), Native(m_in.folder), QStringLiteral("-bios"),
			Native(r.filePath(QStringLiteral("bios/") + QFileInfo(m_in.bios).fileName())), QStringLiteral("-data"), Native(r.filePath(QStringLiteral("data"))),
			QStringLiteral("-log"), Native(r.filePath(QStringLiteral("core.log"))), QStringLiteral("-out"), Native(r.filePath(QStringLiteral("guest.txt"))),
			QStringLiteral("-memcards"), Native(r.filePath(QStringLiteral("memcards"))), QStringLiteral("-ee"), QStringLiteral("ps2n"), QStringLiteral("-iop"),
			QStringLiteral("jit"), QStringLiteral("-vu"), QStringLiteral("jit"), QStringLiteral("-static"), QStringLiteral("on"), QStringLiteral("-vu-ps2n"),
			QStringLiteral("both"), QStringLiteral("-iop-ps2n"), QStringLiteral("-image"), QStringLiteral("game"), QStringLiteral("-until"),
			QStringLiteral("@@ no such line @@"), QStringLiteral("-packaged"), QStringLiteral("-frames"), QString::number(m_in.frames), QStringLiteral("-seconds"),
			QString::number(m_in.seconds), QStringLiteral("-upscale"), QStringLiteral("1"),
			// It draws: drawing nothing is not safe for every game (docs/adr/0045).
			QStringLiteral("-renderer"), QStringLiteral("vulkan"), QStringLiteral("-progress-met"), QStringLiteral("-stop-file"),
			Native(r.filePath(QStringLiteral("stop"))), QStringLiteral("-pad"), Native(r.filePath(QStringLiteral("press.pad"))), QStringLiteral("-capture"),
			Native(out.filePath(QStringLiteral("capture.toml"))), QStringLiteral("-bios-capture"), Native(out.filePath(QStringLiteral("bios-capture.toml"))),
			QStringLiteral("-vu-capture"), Native(out.filePath(QStringLiteral("vu-capture.toml"))), QStringLiteral("-iop-capture"),
			Native(out.filePath(QStringLiteral("iop-capture.toml"))), QStringLiteral("-functions-ran"), Native(out.filePath(QStringLiteral("functions-ran.txt"))),
			QStringLiteral("-iop-functions-ran"), Native(out.filePath(QStringLiteral("iop-functions-ran.txt")))};
#if defined(_WIN32)
		// On a processor with fast and slow cores, the fast ones.
		arguments += QStringLiteral("-fast-cores");
#endif
		arguments += Native(m_in.image);

		m_process = new QProcess(this);
		m_process->setProgram(QDir(m_in.runtime).filePath(platform::Program(QStringLiteral("ps2n-host"))));
		m_process->setArguments(arguments);
		m_process->setWorkingDirectory(m_run);
		m_process->setProcessChannelMode(QProcess::MergedChannels);
#if defined(_WIN32)
		m_desktop = CreateDesktopW(kDesktop, nullptr, nullptr, 0, GENERIC_ALL, nullptr);
		if (m_desktop)
		{
			m_process->setCreateProcessArgumentsModifier(
				[](QProcess::CreateProcessArguments* process) { process->startupInfo->lpDesktop = kDesktop; });
		}
#endif
		connect(m_process, &QProcess::readyRead, this, &Opening::onOutput);
		connect(m_process, &QProcess::finished, this, &Opening::onFinished);
		connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError what) {
			if (what == QProcess::FailedToStart && m_process)
			{
				const QString why = m_process->errorString();
				m_process->deleteLater();
				m_process = nullptr;
				fail(tr("The runtime did not start: %1").arg(why));
			}
		});
		emit line(QStringLiteral("%1 %2").arg(Native(m_process->program()), arguments.join(QLatin1Char(' '))));
		m_started = m_heard = QDateTime::currentDateTime();
		m_watch.start();
		m_process->start();
	}

	void Opening::onOutput()
	{
		if (!m_process)
			return;
		m_pending += m_process->readAll();
		static const QRegularExpression progressLine(QStringLiteral("^ps2n-host: frame (\\d+) of (\\d+); code met (\\d+)"));
		for (qsizetype end = m_pending.indexOf('\n'); end >= 0; end = m_pending.indexOf('\n'))
		{
			const QString text = QString::fromUtf8(m_pending.left(end)).trimmed();
			m_pending.remove(0, end + 1);
			const QRegularExpressionMatch match = progressLine.match(text);
			if (match.hasMatch())
			{
				m_heard = QDateTime::currentDateTime();
				const int frame = match.captured(1).toInt();
				emit progress(frame, match.captured(2).toInt());
				if (m_quiet.Note(frame, match.captured(3).toULongLong()) && !m_stop_written)
				{
					emit line(tr("The opening has met nothing new for a while: it ends here, at frame %1.").arg(frame));
					stopFile();
				}
				continue;
			}
			if (!text.isEmpty())
				emit line(text);
		}
	}

	void Opening::stopFile()
	{
		if (m_stop_written || m_run.isEmpty())
			return;
		m_stop_written = WriteBytes(QDir(m_run).filePath(QStringLiteral("stop")), QByteArray());
	}

	void Opening::skip()
	{
		if (m_process)
		{
			emit line(tr("Skipped: the opening ends here; what it met so far is compiled."));
			stopFile();
		}
	}

	void Opening::cancel()
	{
		if (!m_process)
			return;
		m_cancelled = true;
		m_process->kill();
		m_process->waitForFinished(5000);
	}

	void Opening::onFinished(int code, QProcess::ExitStatus status)
	{
		m_watch.stop();
		onOutput();
		if (!m_pending.isEmpty())
			emit line(QString::fromUtf8(m_pending).trimmed());
		m_pending.clear();
		if (m_process)
		{
			m_process->deleteLater();
			m_process = nullptr;
		}
#if defined(_WIN32)
		if (m_desktop)
		{
			CloseDesktop(static_cast<HDESK>(m_desktop));
			m_desktop = nullptr;
		}
#endif
		// What the run played with goes; what it met stays where it ran to its end.
		QDir(m_run).removeRecursively();
		if (m_cancelled)
		{
			QDir(m_record).removeRecursively();
			emit finished(false, tr("The opening was stopped."));
			return;
		}
		// 2: its frame limit, or the stop file; 3: its time limit. Either way the
		// run ended as a run does, and wrote down what it met.
		const bool ended = !m_killed && status == QProcess::NormalExit && (code == 2 || code == 3);
		bool written = false;
		for (const char* name : kRecorded)
			written |= QFileInfo::exists(QDir(m_record).filePath(QString::fromLatin1(name)));
		if (!ended || !written)
		{
			QDir(m_record).removeRecursively();
			emit finished(false, ended ? tr("The opening's run wrote nothing down.") :
									  tr("The opening's run ended with %1.").arg(status == QProcess::NormalExit ? QString::number(code) : tr("a crash")));
			return;
		}
		emit finished(true, QString());
	}

	void Opening::fail(const QString& error)
	{
		m_watch.stop();
#if defined(_WIN32)
		if (m_desktop)
		{
			CloseDesktop(static_cast<HDESK>(m_desktop));
			m_desktop = nullptr;
		}
#endif
		if (!m_run.isEmpty())
			QDir(m_run).removeRecursively();
		if (!m_record.isEmpty())
			QDir(m_record).removeRecursively();
		emit finished(false, error);
	}
} // namespace ps2n::wizard
