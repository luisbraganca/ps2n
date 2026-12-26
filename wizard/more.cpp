// SPDX-License-Identifier: GPL-3.0-or-later

#include "more.h"

#include "pipeline.h"
#include "platform.h"
#include "recipe.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QElapsedTimer>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QProcess>
#include <QtCore/QThread>

#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <sched.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace ps2n::wizard
{
	namespace
	{
		// This process, and all it starts in turn, out of the game's way: the
		// lowest priority, which runs only where nothing else wants to, on the
		// processors named.
		void StepBack(const std::vector<int>& processors)
		{
#ifdef _WIN32
			SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
			DWORD_PTR mask = 0;
			for (const int p : processors)
			{
				if (p >= 0 && p < 64)
					mask |= DWORD_PTR{1} << p;
			}
			if (mask)
				SetProcessAffinityMask(GetCurrentProcess(), mask);
#else
			setpriority(PRIO_PROCESS, 0, 19);
			sched_param none = {};
			sched_setscheduler(0, SCHED_IDLE, &none);
			cpu_set_t set;
			CPU_ZERO(&set);
			for (const int p : processors)
			{
				if (p >= 0 && p < CPU_SETSIZE)
					CPU_SET(p, &set);
			}
			if (CPU_COUNT(&set))
				sched_setaffinity(0, sizeof(set), &set);
#endif
		}

#ifndef _WIN32
		// Where the game ends without stopping this (it crashed, or its watchdog
		// ended it), this ends too, and the compilers it started with it: the
		// game started this as a process group of its own
		// (host/child_process.cpp), and only as that does it end the group. On
		// Windows the game's job object does it.
		void EndWithTheGame()
		{
			std::signal(SIGTERM, [](int) {
				if (getpgrp() == getpid())
					kill(0, SIGKILL);
				_exit(143);
			});
			prctl(PR_SET_PDEATHSIG, SIGTERM);
		}
#endif

		struct Program
		{
			QString program;
			QStringList arguments;
			QString what;
			int lot = 0; // which of the lots given to RunAll() together it is one of
		};

		// The programs run, `most` of them at a time. False, with what one that
		// failed said. `done`, where given, is called as soon as the last program
		// of a lot has ended, and ends all of it by returning false. `yield_to`,
		// where given, is a file: while it is there none is started (the game
		// has it there while another compile of its own runs, which comes first
		// on these processors: docs/adr/0103); those running go on.
		bool RunAll(const std::vector<Program>& programs, size_t most, QString* why, const std::function<bool(int lot)>& done = nullptr,
			const QString& yield_to = QString())
		{
			std::vector<std::pair<std::unique_ptr<QProcess>, const Program*>> running;
			std::map<int, size_t> left;
			for (const Program& p : programs)
				left[p.lot]++;
			size_t next = 0;
			QElapsedTimer looked;
			bool yields = false;
			while (next < programs.size() || !running.empty())
			{
				// (Looked for every twentieth of a second at most.)
				if (!yield_to.isEmpty() && (!looked.isValid() || looked.elapsed() >= 50))
				{
					yields = QFileInfo::exists(yield_to);
					looked.start();
				}
				if (yields && running.empty())
					QThread::msleep(20);
				while (next < programs.size() && running.size() < most && !yields)
				{
					const Program& p = programs[next++];
					auto process = std::make_unique<QProcess>();
					process->setProcessChannelMode(QProcess::MergedChannels);
					process->start(p.program, p.arguments);
					running.emplace_back(std::move(process), &p);
				}
				// (Each is waited for a moment in turn: which ends first is not known.
				// A single one for as long as it takes, unless another is to be
				// started: at once, where one ended in this very turn, or when the
				// file is gone, which is looked for meanwhile.)
				for (size_t i = 0; i < running.size();)
				{
					QProcess& process = *running[i].first;
					const bool another = next < programs.size() && running.size() < most;
					if (process.state() != QProcess::NotRunning && !process.waitForFinished(running.size() > 1 ? 5 : another ? 20 : -1))
					{
						i++;
						continue;
					}
					if (process.error() == QProcess::FailedToStart)
					{
						*why = QStringLiteral("%1: %2 could not be started").arg(running[i].second->what, QDir::toNativeSeparators(running[i].second->program));
						return false;
					}
					if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
					{
						*why = QStringLiteral("%1 (%2): %3").arg(running[i].second->what).arg(process.exitCode()).arg(QString::fromLocal8Bit(process.readAll()).trimmed());
						return false; // the others go with their QProcess
					}
					const int lot = running[i].second->lot;
					running.erase(running.begin() + static_cast<std::ptrdiff_t>(i));
					if (--left[lot] == 0 && done && !done(lot))
						return false;
				}
			}
			return true;
		}

		// A module to make: the C++ in `gen`, each file's compile (the largest
		// first, so that the last to end is a small one), and what its link with
		// the module's entry into the module `kind` in `own` needs.
		struct Module
		{
			QString kind;
			QDir gen;
			QDir obj;
			std::vector<Program> compile;
			QByteArray objects;
			qint64 bytes = 0;
		};

		Module Prepare(const PipelineInput& input, const QDir& own, const QDir& gen, const QString& kind, int lot)
		{
			const auto tool = [&input](const QString& name) {
				return QDir::toNativeSeparators(QDir(input.toolchain).filePath(QStringLiteral("bin/") + name));
			};
			Module m;
			m.kind = kind;
			m.gen = gen;
			m.obj = QDir(own.filePath(QStringLiteral("objects-") + kind));
			QDir().mkpath(m.obj.path());
			std::vector<QFileInfo> sources;
			for (QDirIterator it(gen.path(), {QStringLiteral("*.cpp")}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();)
				sources.push_back(it.nextFileInfo());
			sources.push_back(QFileInfo(QDir(input.toolchain).filePath(QStringLiteral("src/module_entry.cpp"))));
			std::sort(sources.begin(), sources.end(), [](const QFileInfo& a, const QFileInfo& b) { return a.size() > b.size(); });
#ifdef _WIN32
			const QStringList first = {QStringLiteral("/FI") + platform::kFirstHeader};
#else
			const QStringList first = {QStringLiteral("-include"), platform::kFirstHeader};
#endif
			for (const QFileInfo& source : sources)
			{
				const QString object = m.obj.filePath(source.completeBaseName() + platform::kObject);
				m.compile.push_back(
					{tool(platform::kCompiler), platform::CompileArguments(input.toolchain, object, source.filePath(), first), source.fileName(), lot});
				m.objects += (QLatin1Char('"') + QDir::toNativeSeparators(object) + QStringLiteral("\"\n")).toUtf8();
				m.bytes += source.size();
			}
			return m;
		}

		// Its files compiled, `m` linked. Returns the module's path; empty, with
		// why, where it fails. `said` is told how far it is.
		QString Link(const PipelineInput& input, const QDir& own, const Module& m, QString* why, const std::function<void(const QString&)>& said)
		{
			const auto tool = [&input](const QString& name) {
				return QDir::toNativeSeparators(QDir(input.toolchain).filePath(QStringLiteral("bin/") + name));
			};
			said(QStringLiteral("%1: %2 files of %3 KB compiled").arg(m.kind).arg(m.compile.size()).arg(m.bytes / 1024));
			const QString list = m.obj.filePath(m.kind + QStringLiteral(".rsp"));
			QFile file(list);
			if (!file.open(QIODevice::WriteOnly) || file.write(m.objects) != m.objects.size())
			{
				*why = QStringLiteral("%1 cannot be written").arg(QDir::toNativeSeparators(list));
				return QString();
			}
			file.close();
			const QString module = own.filePath(platform::Module(m.kind));
			if (!RunAll({{tool(platform::LinkProgram()),
							platform::LinkArguments(input.toolchain, m.kind, module, list, m.obj.filePath(QStringLiteral("ps2n-%1.lib").arg(m.kind))), QStringLiteral("linking")}},
					1, why))
				return QString();
			said(QStringLiteral("%1: linked").arg(m.kind));
			// What it was made from goes: a session may compile so many times, and
			// only the module is used. (Where one fails, all of it stays until the
			// game's next start, with what was met.)
			QDir(m.obj.path()).removeRecursively();
			QDir(m.gen.path()).removeRecursively();
			return module;
		}
	} // namespace

	int RunMore(int argc, char* argv[])
	{
		QCoreApplication app(argc, argv);
		QStringList given;
		std::vector<int> processors;
		QString yield_to;
		const QStringList arguments = QCoreApplication::arguments();
		for (qsizetype i = 1; i < arguments.size(); i++)
		{
			if (arguments[i] == QStringLiteral("--more"))
				continue;
			if (arguments[i] == QStringLiteral("--yield-to") && i + 1 < arguments.size())
			{
				yield_to = arguments[++i];
				continue;
			}
			if (arguments[i] == QStringLiteral("--processors") && i + 1 < arguments.size())
			{
				for (const QString& p : arguments[++i].split(QLatin1Char(','), Qt::SkipEmptyParts))
					processors.push_back(p.toInt());
			}
			else
				given.push_back(arguments[i]);
		}
		const auto tell = [](const QString& line) {
			const QByteArray bytes = (QString(line).replace(QLatin1Char('\n'), QLatin1Char(' ')) + QLatin1Char('\n')).toUtf8();
			std::fwrite(bytes.constData(), 1, static_cast<size_t>(bytes.size()), stdout);
			std::fflush(stdout);
		};
		const auto failed = [&tell](const QString& why) {
			tell(QStringLiteral("failed ") + why);
			return 1;
		};
		// How far it is, with the time since it began: for the game's report.
		QElapsedTimer since;
		since.start();
		const auto said = [&tell, &since](const QString& what) { tell(QStringLiteral("at %1 ms, %2").arg(since.elapsed()).arg(what)); };
		if (given.size() != 2)
			return failed(QStringLiteral("--more takes the game's folder and a folder of its own"));
		StepBack(processors);
#ifndef _WIN32
		EndWithTheGame();
#endif

		const QDir folder(QDir(given[0]).absolutePath());
		const QDir own(QDir(given[1]).absolutePath());
		Recipe recipe;
		QString error;
		if (!ReadRecipe(folder, &recipe, &error))
			return failed(error);
		const PipelineInput input = InputOf(folder, recipe);
		const QDir record(own.filePath(QStringLiteral("record")));
		const QString recomp = QDir::toNativeSeparators(QDir(input.toolchain).filePath(QStringLiteral("bin/") + platform::Program(QStringLiteral("ps2n-recomp"))));
		const size_t jobs = std::max<size_t>(1, processors.size());
		const QString parts = QString::number(std::clamp<size_t>(jobs, 1, 32));

		// The EE's code is translated from the start, beside the rest.
		const QDir ee_gen(own.filePath(QStringLiteral("generated-ee")));
		const QString capture = record.filePath(QStringLiteral("capture.toml"));
		std::unique_ptr<QProcess> ee;
		if (QFileInfo::exists(capture))
		{
			// The executable, as the folder's compile took it from the disc: what the
			// code it loaded is tied to by its CRC.
			const QString boot = folder.filePath(QStringLiteral("work/disc/") + QFileInfo(QString(input.executables.front()).replace(QLatin1Char('\\'), QLatin1Char('/'))).fileName());
			if (!QFileInfo::exists(boot))
				return failed(QStringLiteral("%1 is not there").arg(QDir::toNativeSeparators(boot)));
			QDir().mkpath(ee_gen.path());
			QStringList a = {QStringLiteral("compile"), boot, QStringLiteral("--id"), QStringLiteral("more"), QStringLiteral("--out"), ee_gen.filePath(QStringLiteral("more.cpp")),
				QStringLiteral("--capture"), capture, QStringLiteral("--outside"), ee_gen.filePath(QStringLiteral("more_outside.cpp")),
				QStringLiteral("--outside-apart"), QStringLiteral("--outside-only"), QStringLiteral("--no-comments")};
			if (input.cop2_full_sync)
				a += {QStringLiteral("--cop2-full-sync"), QStringLiteral("on")};
			if (!input.cop2_flag_hack)
				a += {QStringLiteral("--cop2-flag-hack"), QStringLiteral("off")};
			if (input.fpu_full)
				a += {QStringLiteral("--fpu-full"), QStringLiteral("on")};
			if (input.vu0_clamp >= 0)
				a += {QStringLiteral("--vu0-clamp"), QLatin1String(kVu0ClampNames[input.vu0_clamp])};
			ee = std::make_unique<QProcess>();
			ee->setProcessChannelMode(QProcess::MergedChannels);
			ee->start(recomp, a);
		}

		// The micro code and the IOP's code, a module of their own: little of it,
		// and where a game's first minutes in a new place spend their time
		// (Killzone's first fight: nine tenths of VU1's blocks). The IOP's image is
		// named as the game's own is, so that the blocks a session lists as run are
		// those its next link places.
		std::vector<Module> modules;
		{
			const QDir gen(own.filePath(QStringLiteral("generated-first")));
			std::vector<Program> translate;
			QStringList registry = {QStringLiteral("registry"), QStringLiteral("--out"), gen.filePath(QStringLiteral("registry.cpp"))};
			for (const auto& [kind, id] : {std::pair{"vu", "more"}, std::pair{"iop", "game"}})
			{
				const QString name = QString::fromLatin1(kind);
				const QString from = record.filePath(name + QStringLiteral("-capture.toml"));
				if (!QFileInfo::exists(from))
					continue;
				QDir().mkpath(gen.path());
				translate.push_back({recomp,
					{name, from, QStringLiteral("--id"), QString::fromLatin1(id), QStringLiteral("--out"), gen.filePath(QStringLiteral("more_%1.cpp").arg(name)), QStringLiteral("--parts"), parts,
						QStringLiteral("--no-comments")},
					QStringLiteral("translating the %1's code").arg(name)});
				registry += {QStringLiteral("--") + name, QString::fromLatin1(id)};
			}
			if (!translate.empty())
			{
				translate.push_back({recomp, registry, QStringLiteral("listing what is compiled")});
				if (!RunAll(translate, jobs, &error))
					return failed(error);
				said(QStringLiteral("more-first: translated"));
				modules.push_back(Prepare(input, own, gen, QStringLiteral("more-first"), static_cast<int>(modules.size())));
			}
		}
		if (ee)
		{
			ee->waitForFinished(-1);
			if (ee->error() == QProcess::FailedToStart || ee->exitStatus() != QProcess::NormalExit || ee->exitCode() != 0)
				return failed(QStringLiteral("translating the EE's code (%1): %2").arg(ee->exitCode()).arg(QString::fromLocal8Bit(ee->readAll()).trimmed()));
			if (!RunAll({{recomp, {QStringLiteral("registry"), QStringLiteral("--out"), ee_gen.filePath(QStringLiteral("registry.cpp")), QStringLiteral("more_outside")},
							QStringLiteral("listing what is compiled")}},
					1, &error))
				return failed(error);
			said(QStringLiteral("more-ee: translated"));
			modules.push_back(Prepare(input, own, ee_gen, QStringLiteral("more-ee"), static_cast<int>(modules.size())));
		}

		// Their files compiled together, a file of each in turn, so that neither
		// waits for the other's (of the EE's code, what its interpreter spends its
		// time in is a few files: docs/adr/0103); and each module linked, and said,
		// as soon as its own are done.
		int made = 0;
		std::vector<Program> compile;
		for (size_t i = 0;; i++)
		{
			bool any = false;
			for (const Module& m : modules)
			{
				if (i < m.compile.size())
				{
					compile.push_back(m.compile[i]);
					any = true;
				}
			}
			if (!any)
				break;
		}
		const auto linked = [&](int lot) {
			const QString module = Link(input, own, modules[static_cast<size_t>(lot)], &error, said);
			if (module.isEmpty())
				return false;
			tell(QStringLiteral("ready ") + QDir::toNativeSeparators(module));
			made++;
			return true;
		};
		if (!compile.empty() && !RunAll(compile, jobs, &error, linked, yield_to))
			return failed(error);
		if (!made)
			return failed(QStringLiteral("nothing is written down in %1").arg(QDir::toNativeSeparators(record.path())));
		QDir(record.path()).removeRecursively();
		return 0;
	}
} // namespace ps2n::wizard
