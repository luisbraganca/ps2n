// SPDX-License-Identifier: GPL-3.0-or-later
//
// See self_update.h. Fetched with PCSX2's own downloader (WinHTTP on Windows,
// libcurl on Linux), as PCSX2's archive of patches is (patches.cpp), and unpacked
// with the system's own tar: nothing new to depend on.

#include "self_update.h"

#include "platform.h"
#include "put_in_place.h"
#include "put_in_place_disk.h"

// PS2Native's version: version.txt at the repository's root, which the build
// writes into this header (cmake/ps2n-inject.cmake).
#include "ps2n_version.h"

#include "common/HTTPDownloader.h"
#include "common/ProgressCallback.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QElapsedTimer>
#include <QtCore/QEventLoop>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QLockFile>
#include <QtCore/QProcess>
#include <QtCore/QProcessEnvironment>
#include <QtCore/QSaveFile>
#include <QtCore/QStorageInfo>
#include <QtCore/QTimer>

#include <cstdio>
#include <memory>
#include <utility>

#ifdef _WIN32
#include "common/RedtapeWindows.h"
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace ps2n::wizard::self_update
{
	namespace place = ps2n::put_in_place;

	namespace
	{
		using Data = HTTPDownloader::Request::Data;

		// Held by whoever works in the update folder: one window at a time.
		const QString kLock = QStringLiteral("in-use.lock");

		// What everything in a folder is listed with.
		constexpr QDir::Filters kAll = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System;

		// For checks: where the list and the files are taken from (empty: GitHub),
		// and what PS2Native started again is given.
		QString s_from;
		QStringList s_passed_on;

		bool IsAddress(const QString& from)
		{
			return from.startsWith(QStringLiteral("https://")) || from.startsWith(QStringLiteral("http://"));
		}

		QString ListsAddress()
		{
			return s_from.isEmpty() ? QString::fromLatin1(kReleasesList) : s_from + QStringLiteral("/releases.json");
		}

		QString FilesAddress(const Newer& newer)
		{
			const QString name = QString::fromStdString(newer.archive);
			return s_from.isEmpty() ? QString::fromLatin1(kReleaseFiles) + QStringLiteral("v%1/%2").arg(QString::fromStdString(newer.version), name) :
									  s_from + QLatin1Char('/') + name;
		}

		// A downloader of PCSX2's. It is never taken down: where a request was given
		// up, or the wizard closed during one, Windows may call back into it later.
		HTTPDownloader* NewDownloader()
		{
			HTTPDownloader* const downloader = HTTPDownloader::Create("PS2Native").release();
			if (downloader)
				downloader->SetTimeout(60.0f); // without a byte
			return downloader;
		}

		// Why nothing came, in the user's words.
		QString WhyNot(s32 status)
		{
			return status == HTTPDownloader::HTTP_STATUS_TIMEOUT              ? QObject::tr("it took too long") :
				   status == HTTPDownloader::HTTP_STATUS_ERROR || status == 0 ? QObject::tr("there is no connection, or it was lost") :
																				QObject::tr("the answer was %1").arg(status);
		}

		// GitHub's list of the releases. False where it is none.
		bool ReadList(const QByteArray& json, std::vector<Release>* releases)
		{
			const QJsonDocument document = QJsonDocument::fromJson(json);
			if (!document.isArray())
				return false;
			for (const QJsonValue& value : document.array())
			{
				const QJsonObject object = value.toObject();
				Release release;
				release.tag = object.value(QStringLiteral("tag_name")).toString().toStdString();
				release.draft = object.value(QStringLiteral("draft")).toBool();
				for (const QJsonValue& asset : object.value(QStringLiteral("assets")).toArray())
				{
					const QJsonObject file = asset.toObject();
					if (file.value(QStringLiteral("state")).toString() != QStringLiteral("uploaded"))
						continue;
					release.files.push_back({file.value(QStringLiteral("name")).toString().toStdString(),
						static_cast<uint64_t>(file.value(QStringLiteral("size")).toInteger()),
						file.value(QStringLiteral("digest")).toString().toStdString()});
				}
				releases->push_back(std::move(release));
			}
			return true;
		}

		// How far a download has got, and whether it goes on, as the downloader asks.
		class Following final : public BaseProgressCallback
		{
		public:
			Following(const std::atomic<bool>& cancelled, std::function<void(qint64)> at)
				: m_given_up(cancelled)
				, m_at(std::move(at))
			{
			}
			bool IsCancelled() const override { return m_given_up; }
			void SetProgressValue(u32 value) override { m_at(value); }
			void SetTitle(const char*) override {}
			void DisplayError(const char*) override {}
			void DisplayWarning(const char*) override {}
			void DisplayInformation(const char*) override {}
			void DisplayDebugMessage(const char*) override {}
			void ModalError(const char*) override {}
			bool ModalConfirmation(const char*) override { return false; }
			void ModalInformation(const char*) override {}

		private:
			const std::atomic<bool>& m_given_up;
			std::function<void(qint64)> m_at;
		};

		QString InRoot(const QString& root, const char* name)
		{
			return QDir(root).filePath(QString::fromLatin1(name));
		}

		QString ReadText(const QString& path)
		{
			QFile file(path);
			return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
		}

		place::Note NoteAt(const QString& path)
		{
			return place::ReadNote(ReadText(path).toStdString());
		}

		// PS2Native's folder, as put_in_place.h has it.
		place::Disk::Path FolderOf(const QString& root)
		{
#ifdef _WIN32
			return QDir::toNativeSeparators(root + QLatin1Char('/')).toStdWString();
#else
			return QFile::encodeName(root + QLatin1Char('/')).toStdString();
#endif
		}

		// Whether the update folder is PS2Native's own: one of that name its user made
		// is theirs, and nothing in it is read, changed or deleted.
		bool Ours(const QString& root)
		{
			place::Disk files(FolderOf(root));
			return place::Ours(files);
		}

		// Whatever an update made in its folder deleted, but its lock and what says
		// whose the folder is. Nothing while moves.txt is there: what is in it may
		// have to go back.
		bool Clear(const QString& root)
		{
			if (place::Disk(FolderOf(root)).Look(place::kMoves) != place::There::No)
				return false;
			const QDir update(InRoot(root, place::kFolder));
			const QString ours = QFileInfo(QString::fromLatin1(place::kOurs)).fileName();
			bool all = true;
			for (const QFileInfo& entry : update.entryInfoList(kAll))
			{
				if (entry.fileName() != kLock && entry.fileName() != ours)
					all = platform::RemoveTree(entry.absoluteFilePath()) && all;
			}
			return all;
		}

		// PS2Native's launcher started. (With the mark it gives its wizard, for one that
		// does not know it: 0.14's or an earlier one's, left beside a newer PS2Native
		// unpacked over it by hand, whose wizard would hand over to it again without end.)
		bool StartLauncher(const QString& launcher, const QStringList& options)
		{
			QProcess process;
			process.setProgram(launcher);
			process.setArguments(options + s_passed_on);
			process.setWorkingDirectory(QFileInfo(launcher).path());
			QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
			environment.insert(QString::fromLatin1(place::kLaunched), QStringLiteral("1"));
			process.setProcessEnvironment(environment);
			return process.startDetached();
		}

		// The update folder, cleared, taken away by whoever holds its lock.
		void TakeAway(const QString& root, QLockFile* lock)
		{
			QFile::remove(InRoot(root, place::kOurs));
			lock->unlock();
			QDir(root).rmdir(QString::fromLatin1(place::kFolder));
		}

		// The launcher told that this window is there, where it could not be at once; and
		// then the update folder taken away.
		class Cleaner final : public QThread
		{
		public:
			Cleaner(const QString& root, QObject* parent)
				: QThread(parent)
				, m_root(root)
			{
			}
			~Cleaner() override
			{
				m_enough = true;
				wait();
			}

		protected:
			void run() override
			{
				// (A virus scanner may have a file open for a moment, and the launcher
				// that was moved out runs until it sees that this window is there.)
				place::Disk files(FolderOf(m_root));
				bool up = place::CameUp(files);
				for (int i = 0; i < 300 && !m_enough && !up; i++)
				{
					msleep(200);
					up = place::CameUp(files);
				}
				if (!up)
					return;
				QLockFile lock(QDir(InRoot(m_root, place::kFolder)).filePath(kLock));
				lock.setStaleLockTime(0);
				if (!lock.tryLock(0))
					return;
				bool clear = false;
				for (int i = 0; i < 10 && !clear && !m_enough && !QFileInfo::exists(InRoot(m_root, place::kReady)); i++)
				{
					if (i > 0)
						msleep(300);
					clear = Clear(m_root);
				}
				if (clear)
					TakeAway(m_root, &lock);
			}

		private:
			QString m_root;
			std::atomic<bool> m_enough = false;
		};

		// What was unpacked is that version of PS2Native, whole, which its launcher
		// can put in place; *parts: what it has at its root.
		bool IsWhole(const QDir& top, const std::string& version, std::vector<std::string>* parts)
		{
			for (const QString& name : top.entryList(kAll, QDir::Name))
			{
				parts->push_back(name.toStdString());
				if (place::NeverAPart(parts->back()))
					return false;
			}
			const std::vector<std::string> says = place::Lines(ReadText(top.filePath(QString::fromLatin1(place::kVersion))).toStdString());
			bool whole = !says.empty() && says.front() == version && QFileInfo(top.filePath(QString::fromLatin1(place::kLauncher))).isFile() &&
						 QFileInfo(top.filePath(QStringLiteral("toolchain"))).isDir();
			for (const char* program : {"ps2n-wizard", "ps2n-host", "ps2n-remake"})
				whole = whole && QFileInfo(top.filePath(QStringLiteral("runtime/") + platform::Program(QString::fromLatin1(program)))).isFile();
			return whole;
		}

		// All that is in the folder on the disk itself, not only on its way there:
		// a computer switched off after this finds it whole.
		void Settle(const QString& folder)
		{
#ifdef _WIN32
			QDirIterator it(folder, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
			while (it.hasNext())
			{
				const QString path = QDir::toNativeSeparators(it.next());
				const HANDLE file = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
					OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
				if (file == INVALID_HANDLE_VALUE)
					continue;
				FlushFileBuffers(file);
				CloseHandle(file);
			}
#else
			const int at = open(QFile::encodeName(folder).constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
			if (at < 0)
				return;
			syncfs(at);
			close(at);
#endif
		}
	} // namespace

	void TakeFrom(const QString& where)
	{
		s_from = where.isEmpty() || IsAddress(where) ? where : QDir(where).absolutePath();
		while (s_from.endsWith(QLatin1Char('/')) || s_from.endsWith(QLatin1Char('\\')))
			s_from.chop(1);
	}

	void PassOn(const QStringList& options)
	{
		s_passed_on = options;
	}

	QString VersionThere(const Kit& kit)
	{
		const std::vector<std::string> says = place::Lines(ReadText(InRoot(kit.root, place::kVersion)).toStdString());
		return says.empty() ? QStringLiteral(PS2N_VERSION) : QString::fromStdString(says.front());
	}

	bool CanInstall(const Kit& kit)
	{
		return QFileInfo(InRoot(kit.root, place::kVersion)).isFile() && QFileInfo(InRoot(kit.root, place::kLauncher)).isFile();
	}

	QString PageOf(const QString& version)
	{
		return QString::fromLatin1(kReleasePages) + QLatin1Char('v') + version;
	}

	void Look(QObject* context, const QString& version, std::function<void(const Looked&)> done)
	{
		const auto told = [version = version.toStdString()](s32 status, const QByteArray& json) {
			Looked looked;
			std::vector<Release> releases;
			if (status != HTTPDownloader::HTTP_STATUS_OK)
				looked.error = WhyNot(status);
			else if (!ReadList(json, &releases))
				looked.error = QObject::tr("the answer was not the list of its releases");
			else
				looked.ok = true;
			looked.newer = NewestAfter(releases, version);
			return looked;
		};

		const QString address = ListsAddress();
		HTTPDownloader* const downloader = IsAddress(address) ? NewDownloader() : nullptr;
		if (!downloader)
		{
			QFile file(address);
			const bool there = !IsAddress(address) && file.open(QIODevice::ReadOnly);
			const QByteArray json = there ? file.readAll() : QByteArray();
			const Looked looked = told(there ? HTTPDownloader::HTTP_STATUS_OK : HTTPDownloader::HTTP_STATUS_ERROR, json);
			QTimer::singleShot(0, context, [looked, done = std::move(done)]() { done(looked); });
			return;
		}
		auto answer = std::make_shared<std::optional<Looked>>();
		downloader->CreateRequest(address.toStdString(), [answer, told](s32 status, const std::string&, Data data) {
			*answer = told(status, QByteArray(reinterpret_cast<const char*>(data.data()), static_cast<qsizetype>(data.size())));
		});
		// The downloader calls back from PollRequests, here on this thread.
		auto* timer = new QTimer(context);
		QObject::connect(timer, &QTimer::timeout, context, [downloader, answer, told, timer, done = std::move(done)]() {
			downloader->PollRequests();
			// (Not where Windows would not even make the request.)
			if (!answer->has_value() && !downloader->HasAnyRequests())
				*answer = told(HTTPDownloader::HTTP_STATUS_ERROR, QByteArray());
			if (!answer->has_value())
				return;
			timer->stop();
			timer->deleteLater();
			done(**answer);
		});
		timer->start(20);
	}

	Left WindowIsThere(QObject* context, const Kit& kit)
	{
		Left left;
		if (!Ours(kit.root))
			return left;
		place::Disk files(FolderOf(kit.root));
		place::CameUp(files);
		const QString installed = InRoot(kit.root, place::kInstalled), not_installed = InRoot(kit.root, place::kNotInstalled);
		if (QFileInfo::exists(installed))
		{
			// (Not where the earlier one was put back and this was not taken away.)
			const place::Note note = NoteAt(installed);
			if (QString::fromStdString(note.to) == VersionThere(kit))
				left.installed_over = QString::fromStdString(note.from);
		}
		if (QFileInfo::exists(not_installed))
		{
			// (Nor where its user has unpacked that version over the folder by hand since.)
			const place::Note note = NoteAt(not_installed);
			if (QString::fromStdString(note.to) != VersionThere(kit))
			{
				left.not_installed = QString::fromStdString(note.to);
				left.why = QString::fromStdString(note.why);
			}
			QFile::remove(not_installed);
		}
		const QString ready = InRoot(kit.root, place::kReady);
		if (QFileInfo::exists(ready))
			left.waiting = QString::fromStdString(NoteAt(ready).to);
		else
			(new Cleaner(kit.root, context))->start();
		return left;
	}

	Installer::Installer(const Kit& kit, const Newer& newer, QObject* parent)
		: QThread(parent)
		, m_kit(kit)
		, m_newer(newer)
	{
	}

	Installer::~Installer()
	{
		cancel();
		wait();
	}

	void Installer::run()
	{
		QString error;
		const bool ok = Install(&error);
		emit ended(ok, ok || m_cancelled ? QString() : error);
	}

	bool Installer::Install(QString* error)
	{
		const QString version = QString::fromStdString(m_newer.version);
		const QString shown = QDir::toNativeSeparators(m_kit.root);
		const QDir update(InRoot(m_kit.root, place::kFolder));
		if (!CanInstall(m_kit) || m_newer.archive.empty())
		{
			*error = tr("PS2Native %1 cannot be installed into %2 by itself.").arg(version, shown);
			return false;
		}
		const QString nothing = tr("Nothing can be written in %1.").arg(shown);
		if (!QDir().mkpath(update.path()))
		{
			*error = nothing;
			return false;
		}
		QLockFile lock(update.filePath(kLock));
		lock.setStaleLockTime(0);
		if (!lock.tryLock(10000))
		{
			*error = lock.error() == QLockFile::LockFailedError ? tr("Another PS2Native window is fetching it.") : nothing;
			return false;
		}
		if (!Ours(m_kit.root))
		{
			QStringList inside = update.entryList(kAll);
			inside.removeOne(kLock);
			inside.removeOne(QFileInfo(QString::fromLatin1(place::kStarting)).fileName());
			if (!inside.isEmpty())
			{
				*error = tr("There is a folder in the way, %1, which PS2Native did not make. Give it another name, then install again.")
							 .arg(QDir::toNativeSeparators(update.path()));
				return false;
			}
			QSaveFile says(InRoot(m_kit.root, place::kOurs));
			if (!says.open(QIODevice::WriteOnly) || says.write("PS2Native made this folder to bring itself up to date. When it is done with it, it "
															   "deletes it, with everything in it.\n") < 0 || !says.commit())
			{
				*error = nothing;
				lock.unlock();
				QDir(m_kit.root).rmdir(QString::fromLatin1(place::kFolder));
				return false;
			}
		}
		const QString ready = InRoot(m_kit.root, place::kReady);
		const auto left_behind = [&]() {
			if (Clear(m_kit.root))
				TakeAway(m_kit.root, &lock);
			return false;
		};
		// (This window's own clean-up deletes them at once where all is well.)
		if (QFileInfo::exists(InRoot(m_kit.root, place::kMoves)))
		{
			*error = tr("An earlier update of PS2Native was cut short: close PS2Native and start it again first.");
			lock.unlock();
			return false;
		}
		// What an earlier one left goes. (Of what was moved out then, a file may
		// still be open: it stays, in no one's way.)
		QFile::remove(ready);
		Clear(m_kit.root);
		const QString top = InRoot(m_kit.root, place::kNew);
		if (QFileInfo::exists(ready) || QFileInfo::exists(top))
		{
			*error = tr("What an earlier update left in %1 cannot be deleted.").arg(QDir::toNativeSeparators(update.path()));
			lock.unlock();
			return false;
		}
		// The download and what is unpacked of it: 3.7 times its size on Windows, 5.2 on
		// Linux.
		const QStorageInfo drive(update.path());
		const qint64 needed = static_cast<qint64>(m_newer.size) * 6;
		if (drive.isValid() && drive.bytesAvailable() < needed)
		{
			*error = tr("There is not enough room for it: %1 MB are needed where PS2Native is.").arg(needed / 1000000 + 1);
			return left_behind();
		}

		const auto unpacked = [&]() {
			const QString archive = update.filePath(QString::fromStdString(m_newer.archive));
			emit stage(tr("Fetching PS2Native %1...").arg(version));
			std::vector<unsigned char> data;
			if (!Fetch(FilesAddress(m_newer), &data, error))
				return false;

			emit stage(tr("Checking what came..."));
			emit progress(0, 0);
			if (data.size() != m_newer.size)
			{
				*error = tr("What came is not whole: %1 bytes of %2. Nothing was installed.").arg(data.size()).arg(m_newer.size);
				return false;
			}
			QCryptographicHash hash(QCryptographicHash::Sha256);
			hash.addData(QByteArrayView(data.data(), static_cast<qsizetype>(data.size())));
			if (hash.result().toHex().toStdString() != m_newer.sha256)
			{
				*error = tr("What came is not the file GitHub has: its SHA-256 is another. Nothing was installed.");
				return false;
			}

			emit stage(tr("Unpacking it..."));
			QSaveFile file(archive);
			const qint64 size = static_cast<qint64>(data.size());
			if (!file.open(QIODevice::WriteOnly) || file.write(reinterpret_cast<const char*>(data.data()), size) != size || !file.commit())
			{
				*error = tr("Cannot write %1.").arg(QDir::toNativeSeparators(archive));
				return false;
			}
			data = std::vector<unsigned char>();
			if (m_cancelled || !Unpack(update.path(), QString::fromStdString(m_newer.archive), error))
				return false;
			place::Note note{VersionThere(m_kit).toStdString(), m_newer.version, {}, {}};
			if (!IsWhole(QDir(top), m_newer.version, &note.parts))
			{
				*error = tr("What was unpacked is not PS2Native %1 as this one can install it.").arg(version);
				return false;
			}
			QFile::remove(archive);
			Settle(top);
			if (m_cancelled)
				return false;
			// With this it waits to be put in place.
			QSaveFile says(ready);
			if (!says.open(QIODevice::WriteOnly) || says.write(QByteArray::fromStdString(place::WriteNote(note))) < 0 || !says.commit())
			{
				*error = tr("Cannot write %1.").arg(QDir::toNativeSeparators(ready));
				return false;
			}
			return true;
		};
		return unpacked() || left_behind();
	}

	bool Installer::Fetch(const QString& address, std::vector<unsigned char>* data, QString* error)
	{
		const qint64 total = static_cast<qint64>(m_newer.size);
		emit progress(0, total);
		if (!IsAddress(address))
		{
			QFile file(address);
			if (!file.open(QIODevice::ReadOnly))
			{
				*error = tr("Cannot read %1.").arg(QDir::toNativeSeparators(address));
				return false;
			}
			while (!file.atEnd() && !m_cancelled)
			{
				const QByteArray part = file.read(1 << 20);
				data->insert(data->end(), part.begin(), part.end());
				emit progress(static_cast<qint64>(data->size()), total);
			}
			return !m_cancelled;
		}

		HTTPDownloader* const downloader = NewDownloader();
		std::optional<s32> answer;
		bool more = false;
		QElapsedTimer said;
		said.start();
		Following following(m_cancelled, [&](qint64 done) {
			more = true;
			if (said.elapsed() < 50)
				return;
			said.start();
			emit progress(done, total);
		});
		if (downloader)
		{
			downloader->CreateRequest(
				address.toStdString(),
				[&answer, data](s32 status, const std::string&, Data came) {
					answer = status;
					*data = std::move(came);
				},
				&following);
		}
		// (Windows calls back about every request but one it would not even make.)
		while (downloader && !answer.has_value() && downloader->HasAnyRequests())
		{
			more = false;
			downloader->PollRequests();
#ifndef _WIN32
			// Here it comes only while it is asked for, 16 KB each time: asked again at
			// once for as long as there is more.
			if (more)
				continue;
#endif
			msleep(2);
		}
		if (m_cancelled)
			return false;
		const s32 status = answer.value_or(HTTPDownloader::HTTP_STATUS_ERROR);
		if (status == HTTPDownloader::HTTP_STATUS_OK)
			return true;
		*error = tr("It could not be fetched from %1: %2.").arg(address, WhyNot(status));
		return false;
	}

	bool Installer::Unpack(const QString& update, const QString& archive, QString* error)
	{
#ifdef _WIN32
		// Windows' own, which reads zip archives too.
		const QString program = QDir(qEnvironmentVariable("SystemRoot", QStringLiteral("C:\\Windows"))).filePath(QStringLiteral("System32/tar.exe"));
		const QStringList options = {QStringLiteral("-x"), QStringLiteral("-f"), archive, QStringLiteral("-C"), QStringLiteral("new")};
#else
		const QString program = QStringLiteral("tar");
		const QStringList options = {QStringLiteral("--no-same-owner"), QStringLiteral("-x"), QStringLiteral("-f"), archive, QStringLiteral("-C"),
			QStringLiteral("new")};
#endif
		QDir(update).mkpath(QStringLiteral("new"));
		// In the folder, by names in it: a path may have more than tar takes.
		QProcess tar;
		tar.setWorkingDirectory(update);
		tar.setProcessChannelMode(QProcess::MergedChannels);
		tar.setStandardInputFile(QProcess::nullDevice());
		tar.start(program, options);
		if (!tar.waitForStarted(30000))
		{
			*error = tr("It could not be unpacked: %1 did not start.").arg(QDir::toNativeSeparators(program));
			return false;
		}
		while (tar.state() != QProcess::NotRunning && !tar.waitForFinished(50))
		{
			if (m_cancelled)
				tar.kill();
		}
		if (m_cancelled)
			return false;
		if (tar.exitStatus() == QProcess::NormalExit && tar.exitCode() == 0)
			return true;
		*error = tr("It could not be unpacked: %1").arg(QString::fromLocal8Bit(tar.readAll()).trimmed().right(500));
		return false;
	}

	bool Restart(const Kit& kit, QString* error)
	{
		const QString launcher = InRoot(kit.root, place::kLauncher);
		if (StartLauncher(launcher, {QString::fromLatin1(place::kRestarted)}))
			return true;
		*error = QObject::tr("%1 did not start: close PS2Native and start it again.").arg(QDir::toNativeSeparators(launcher));
		return false;
	}

	bool HandOver(const Kit& kit)
	{
		// (Said of this program alone, and not of what it starts.)
		const bool launched = qEnvironmentVariableIsSet(place::kLaunched);
		qunsetenv(place::kLaunched);
		if (launched)
			return false;
		place::Disk files(FolderOf(kit.root));
		const bool left = files.Look(place::kReady) == place::There::Yes || files.Look(place::kMoves) == place::There::Yes;
		return left && place::Ours(files) && StartLauncher(InRoot(kit.root, place::kLauncher), {});
	}

	int InstallWithoutWindow(const Kit& kit)
	{
		const auto say = [](const QString& text) { std::fprintf(stderr, "ps2n-wizard: %s\n", text.toLocal8Bit().constData()); };
		QEventLoop loop;
		Looked looked;
		const QString version = VersionThere(kit);
		say(QStringLiteral("this is PS2Native %1; looking for a newer one at %2").arg(version, ListsAddress()));
		Look(&loop, version, [&](const Looked& found) {
			looked = found;
			loop.quit();
		});
		loop.exec();
		if (!looked.ok)
		{
			say(QStringLiteral("could not look: %1").arg(looked.error));
			return 1;
		}
		if (!looked.newer)
		{
			say(QStringLiteral("this is the newest"));
			return 2;
		}
		say(QStringLiteral("PS2Native %1 is out: %2").arg(QString::fromStdString(looked.newer->version),
			looked.newer->archive.empty() ? QStringLiteral("nothing in it for this one to install") :
											QStringLiteral("%1, %2 bytes, SHA-256 %3")
												.arg(QString::fromStdString(looked.newer->archive))
												.arg(looked.newer->size)
												.arg(QString::fromStdString(looked.newer->sha256))));

		Installer installer(kit, *looked.newer);
		bool done = false;
		QElapsedTimer took;
		took.start();
		QObject::connect(&installer, &Installer::stage, &loop, [&](const QString& what) { say(QStringLiteral("%1 ms: %2").arg(took.elapsed()).arg(what)); });
		QObject::connect(&installer, &Installer::ended, &loop, [&](bool ok, const QString& error) {
			done = ok;
			say(ok ? QStringLiteral("%1 ms: it waits to be put in place when PS2Native next starts").arg(took.elapsed()) : error);
			loop.quit();
		});
		installer.start();
		loop.exec();
		return done ? 0 : 1;
	}
} // namespace ps2n::wizard::self_update
