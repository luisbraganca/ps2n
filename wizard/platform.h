// SPDX-License-Identifier: GPL-3.0-or-later
//
// What differs between the systems a game is made and played on, for the
// wizard, its recompile and a game's folder (step P4.7): the file names of
// programs and of the modules of compiled code, and the toolchain's compiler
// and linker, with what they are given. A module is compiled as the
// development build compiles it (tests/tests.cmake, ps2n_compile_freestanding,
// with the flags PCSX2's build gives every file), so that the two make the
// same code.
#pragma once

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QString>
#include <QtCore/QStringList>

namespace ps2n::wizard::platform
{
	// A file deleted, or a folder with all that is in it; true where nothing is
	// left of it. A link, in the folder or in its own place, goes as the link it is.
	// (QDir::removeRecursively follows a junction of Windows' and, on both systems,
	// a link in the folder's own place, and empties the folder it leads to.)
	inline bool RemoveTree(const QString& path)
	{
		const QFileInfo at(path);
		if (at.isSymbolicLink() || at.isJunction())
			return QFile::remove(path) || QDir().rmdir(path);
		if (!at.isDir())
		{
			// (Windows does not delete a file that may only be read.)
			return !at.exists() || QFile::remove(path) ||
				   (QFile::setPermissions(path, QFile::permissions(path) | QFileDevice::WriteUser) && QFile::remove(path));
		}
		bool all = true;
		for (const QFileInfo& entry : QDir(path).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System))
			all = RemoveTree(entry.absoluteFilePath()) && all;
		return QDir().rmdir(path) && all;
	}

#if defined(_WIN32)
	// A program's file, by its name: "ps2n-host.exe".
	inline QString Program(const QString& name)
	{
		return name + QStringLiteral(".exe");
	}
	// A module of compiled code's file, by its kind: "ps2n-game.dll".
	inline QString Module(const QString& kind)
	{
		return QStringLiteral("ps2n-%1.dll").arg(kind);
	}
	inline const QString kObject = QStringLiteral(".obj");
	// What the front half of a compile writes (FrontArguments), told by its name.
	inline const QString kBitcode = QStringLiteral(".bc");
	inline const QString kCompiler = QStringLiteral("clang-cl.exe");
	inline const QString kLinker = QStringLiteral("lld-link.exe");
	// The toolchain's files a module needs beyond its headers and the compiler
	// and linker: the runtime's import library, and the module's entry.
	inline const QStringList kToolchainFiles = {QStringLiteral("lib/ps2n-host.lib"), QStringLiteral("src/module_entry.cpp")};
	// LLVM's profile runtime, which a module made to count what of its code
	// runs is linked with (docs/adr/0045).
	inline const QString kProfileRuntime = QStringLiteral("lib/clang_rt.profile-x86_64.lib");
#else
	inline QString Program(const QString& name)
	{
		return name;
	}
	inline QString Module(const QString& kind)
	{
		return QStringLiteral("ps2n-%1.so").arg(kind);
	}
	inline const QString kObject = QStringLiteral(".o");
	inline const QString kBitcode = QStringLiteral(".bc");
	// clang links too, through ld.lld beside it, as the development build does.
	inline const QString kCompiler = QStringLiteral("clang");
	inline const QString kLinker = QStringLiteral("ld.lld");
	// A module's undefined symbols are the runtime's executable's, bound when
	// it loads it: no import library.
	inline const QStringList kToolchainFiles = {QStringLiteral("src/module_entry.cpp")};
	inline const QString kProfileRuntime = QStringLiteral("lib/libclang_rt.profile.a");
#endif

	// What a module made to count what of its code runs is built from beyond its
	// own sources (runtime/module_counts.cpp), and the program its counts are
	// merged with (docs/adr/0045).
	inline const QString kCountsSource = QStringLiteral("src/module_counts.cpp");
	inline QString ProfileTool()
	{
		return QStringLiteral("bin/") + Program(QStringLiteral("llvm-profdata"));
	}

	// For measurements only (docs/adr/0075): with PS2N_LINE_TABLES in the
	// environment of a compile, a module carries line tables and its functions'
	// names, and is linked with them (on Windows a .pdb beside it), so that the
	// runtime's profile (ps2n-host -profile) can say which of its functions and
	// generated lines a run's time went to, of a folder compiled by its own
	// compile with its own counts. The code is the same. What a file is
	// compiled with is part of what its object is made from (docs/adr/0072),
	// so every file compiles again where it is set, and again where it no
	// longer is.
	inline bool LineTables()
	{
		return qEnvironmentVariableIsSet("PS2N_LINE_TABLES");
	}

	// What a module's source is compiled with besides, to count what of its code
	// runs (clang's -fprofile-generate: counted where LLVM's optimizer has the
	// code, the targets of calls through a pointer and the sizes copied among
	// it), or with the counts of a run (-fprofile-use, a profile llvm-profdata
	// merged; docs/adr/0045). A function whose code the counts do not know, or no
	// longer match, is compiled as it would be without, without a word.
	inline QStringList ProfileArguments(bool count, const QString& profile)
	{
#if defined(_WIN32)
		const QString prefix = QStringLiteral("/clang:");
		const QString path = QDir::toNativeSeparators(profile);
#else
		const QString prefix;
		const QString& path = profile;
#endif
		if (count)
			return {prefix + QStringLiteral("-fprofile-generate")};
		if (profile.isEmpty())
			return {};
		return {prefix + QStringLiteral("-fprofile-use=") + path, prefix + QStringLiteral("-Wno-profile-instr-out-of-date"),
			prefix + QStringLiteral("-Wno-profile-instr-unprofiled"), prefix + QStringLiteral("-Wno-backend-plugin")};
	}

	// What a module's source is compiled with, its object and itself last;
	// `extra` (ProfileArguments) before them.
	inline QStringList CompileArguments(const QString& toolchain, const QString& object, const QString& source,
		const QStringList& extra = QStringList())
	{
		const QString include = QDir::toNativeSeparators(QDir(toolchain).filePath(QStringLiteral("include")));
#if defined(_WIN32)
		QStringList arguments = {QStringLiteral("/nologo"), QStringLiteral("/c"), QStringLiteral("/X"), QStringLiteral("/clang:-ffreestanding"),
			QStringLiteral("/Zl"), QStringLiteral("/GS-"), QStringLiteral("/O2"), QStringLiteral("/Ob2"), QStringLiteral("-std:c++20"),
			QStringLiteral("-msse4.1"), QStringLiteral("/DNDEBUG"), QStringLiteral("/DPS2N_MODULE"), QStringLiteral("-I") + include,
			QStringLiteral("-Werror=global-constructors"), QStringLiteral("-Werror=exit-time-destructors")};
		if (LineTables())
			arguments += {QStringLiteral("/Z7"), QStringLiteral("-gline-tables-only")};
		arguments += extra;
		arguments += {QStringLiteral("/Fo") + QDir::toNativeSeparators(object), QDir::toNativeSeparators(source)};
		return arguments;
#else
		// Each function in a section of its own, which the linker can place
		// (LinkArguments, `order`); clang-cl's /O2 does it on Windows (/Gy).
		QStringList arguments = {QStringLiteral("-c"), QStringLiteral("-O3"), QStringLiteral("-DNDEBUG"), QStringLiteral("-std=gnu++20"),
			QStringLiteral("-fPIC"), QStringLiteral("-msse"), QStringLiteral("-msse2"), QStringLiteral("-msse4.1"),
			QStringLiteral("-mfxsr"), QStringLiteral("-fvisibility=hidden"), QStringLiteral("-fno-exceptions"),
			QStringLiteral("-nostdlibinc"), QStringLiteral("-ffreestanding"), QStringLiteral("-fno-stack-protector"),
			QStringLiteral("-ffunction-sections"), QStringLiteral("-DPS2N_MODULE"), QStringLiteral("-I") + include,
			QStringLiteral("-Werror=global-constructors"), QStringLiteral("-Werror=exit-time-destructors")};
		if (LineTables())
			arguments.push_back(QStringLiteral("-gline-tables-only"));
		arguments += extra;
		arguments += {QStringLiteral("-o"), object, source};
		return arguments;
#endif
	}

	// A source is compiled in two halves (docs/adr/0073), each with everything
	// CompileArguments gives. The front half makes LLVM's own code of it
	// (bitcode), before any of it is optimized: what the source comes to, with
	// nothing in it of the counts, of line numbers, or of what it includes and
	// does not use. The back half makes that an object. Together they make the
	// object that the one step of CompileArguments makes, byte for byte.
	//
	// LLVM's own code has in it where each piece of inline assembly stands in the
	// source, counted over everything read by then: the header that has them all
	// is read before any other, so that no other's change moves them. (By its
	// name, not its path, whose length would count.)
	inline const QString kFirstHeader = QStringLiteral("ps2n/asm.h");
	inline QStringList FrontArguments(const QString& toolchain, const QString& bitcode, const QString& source)
	{
#if defined(_WIN32)
		const QStringList only = {QStringLiteral("/FI") + kFirstHeader, QStringLiteral("-Xclang"), QStringLiteral("-emit-llvm-bc")};
#else
		const QStringList only = {QStringLiteral("-include"), kFirstHeader, QStringLiteral("-emit-llvm")};
#endif
		return CompileArguments(toolchain, bitcode, source, only + QStringList{QStringLiteral("-Xclang"), QStringLiteral("-disable-llvm-passes")});
	}
	inline QStringList BackArguments(const QString& toolchain, const QString& object, const QString& bitcode, const QStringList& extra = QStringList())
	{
		return CompileArguments(toolchain, object, bitcode, QStringList{QStringLiteral("-Qunused-arguments")} + extra);
	}

	// What a module is linked with: its objects listed in a response file;
	// with `order`, a file of function names one to a line, its functions
	// placed first, in that order (ADR 0044). A name the module does not
	// define is passed over without a word: the list is the game's sessions'
	// for all of its modules. `count`: a module made to count what of its code
	// runs, linked with LLVM's profile runtime (docs/adr/0045).
	inline QStringList LinkArguments(const QString& toolchain, const QString& kind, const QString& module, const QString& objects,
		const QString& import_library, const QString& order = QString(), bool count = false)
	{
		const QString profile_runtime = QDir::toNativeSeparators(QDir(toolchain).filePath(kProfileRuntime));
#if defined(_WIN32)
		QStringList arguments = {QStringLiteral("/nologo"), QStringLiteral("/DLL"), QStringLiteral("/NOENTRY"), QStringLiteral("/NODEFAULTLIB"),
			QStringLiteral("/MACHINE:X64"), QStringLiteral("/OPT:REF"), QStringLiteral("/OPT:ICF"),
			QStringLiteral("/OUT:") + QDir::toNativeSeparators(module), QStringLiteral("/IMPLIB:") + QDir::toNativeSeparators(import_library),
			QStringLiteral("@") + QDir::toNativeSeparators(objects),
			QDir::toNativeSeparators(QDir(toolchain).filePath(QStringLiteral("lib/ps2n-host.lib")))};
		if (count)
			arguments.push_back(profile_runtime);
		if (!order.isEmpty())
			arguments += {QStringLiteral("/ORDER:@") + QDir::toNativeSeparators(order), QStringLiteral("/ignore:4037")};
		// (/OPT:REF and /OPT:ICF are given above: /DEBUG alone would switch them off.)
		if (LineTables())
			arguments.push_back(QStringLiteral("/DEBUG"));
		return arguments;
#else
		(void)import_library;
		QStringList arguments = {QStringLiteral("-shared"), QStringLiteral("-nostdlib"), QStringLiteral("-fuse-ld=lld"),
			QStringLiteral("-Wl,-soname,") + Module(kind), QStringLiteral("-o"), module, QStringLiteral("@") + objects};
		if (count)
			arguments.push_back(profile_runtime);
		// (-Xlinker: -Wl, would cut a path with a comma in it.)
		if (!order.isEmpty())
			arguments += {QStringLiteral("-Xlinker"), QStringLiteral("--symbol-ordering-file"), QStringLiteral("-Xlinker"), order,
				QStringLiteral("-Xlinker"), QStringLiteral("--no-warn-symbol-ordering")};
		return arguments;
#endif
	}

	// The program a module is linked by: on Windows the linker, on Linux the
	// compiler, which runs ld.lld beside it.
	inline const QString& LinkProgram()
	{
#if defined(_WIN32)
		return kLinker;
#else
		return kCompiler;
#endif
	}
} // namespace ps2n::wizard::platform
