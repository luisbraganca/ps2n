// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a game's modules are made with, told by contents (docs/adr/0072): the
// toolchain of a game's folder, or of the folder a game is made with. A file of
// it is what it holds, by its SHA-256, and not when it was written: a build of
// PS2Native writes the import library again every time it links the runtime,
// the same bytes, and a game's folder told one toolchain from another by files'
// sizes and times until 0.6, so that each update had it compile its game again
// whole.
//
// What was made with what is kept for each step of a compile apart:
//
//   translating (ps2n-recomp)   the recompiler
//   a file compiled             the compiler and its flags, the counts it is
//                               compiled with, and the headers that file
//                               includes, itself or through others
//                               (wizard/include_closure.h), each by contents;
//                               where one of those is another, what its source
//                               comes to in the front half of its compile
//                               (docs/adr/0073)
//   linking                     nothing: it takes a second, and is done again
//                               whenever anything else is
//
// so that a step is done again only where what it takes is another.

#pragma once

#include <QtCore/QHash>
#include <QtCore/QMap>
#include <QtCore/QString>
#include <QtCore/QStringList>

namespace ps2n::wizard
{
	class Toolchain
	{
	public:
		Toolchain() = default;
		/// The toolchain at `folder` (bin, include, lib, src). `digests`: a file
		/// that keeps what its files held, with their sizes and times, so that
		/// what has not been written since is not read again (the compiler and
		/// the linker are 180 MB); empty for none.
		explicit Toolchain(const QString& folder, const QString& digests = QString());

		const QString& folder() const { return m_folder; }

		/// What a file of it holds, as hexadecimal; "-" where there is none.
		QString digest(const QString& file);
		/// Everything a compile to play with takes, or one that counts as well,
		/// a line to a file, with the compiler's and the linker's flags: the
		/// same for two toolchains that make the same modules.
		QString everything(bool count);
		/// The recompiler.
		QString translator();
		/// What the object of `source` is made with, as a short hexadecimal
		/// string: the compiler and `flags`, and the headers `source` includes.
		/// A `source` of the toolchain's own (src) is part of it by its contents
		/// too; one that ps2n-recomp wrote is told by its time, as it writes a
		/// file only when that changes.
		QString made(const QString& source, const QStringList& flags);

		/// Writes the file that keeps the digests, where they changed.
		void keep();

		/// The headers of `include` that the files named (found there, or beside
		/// the file that names them) are and include, a line to each: "name
		/// digest", or "name -" for one that is not there. Sorted, with a line of
		/// its own for an #include that cannot be followed, where every header is
		/// named.
		QString headers(const QStringList& roots);

	private:
		struct Known
		{
			qint64 size = -1;
			qint64 time = -1;
			QString digest;
		};

		QString m_folder;
		QString m_digests;
		QHash<QString, Known> m_known;
		bool m_changed = false;
		QMap<QString, QString> m_headers; // what a list of roots comes to
	};

	/// What a file holds, as hexadecimal; empty where there is none.
	QString FileDigest(const QString& path);

	/// What compiles a module's source, without the paths: part of what an object
	/// is made with. `count`, `counts`: compiled to count, or with the counts of
	/// that digest (nothing for none).
	QStringList CompileFlags(bool count, const QString& counts);

	/// What is said of an object, in a file of its own beside it (its name, with
	/// .made): what it was made with (Toolchain::made), and what its source came to
	/// when it was made (CodeOf). Taken away before the object is written anew and
	/// written again after: one that is there is of the object that is there.
	struct ObjectNote
	{
		QString made;
		QString code;
	};
	ObjectNote ReadNote(const QString& object);
	bool WriteNote(const QString& object, const ObjectNote& note);
	/// False where it is there still.
	bool RemoveNote(const QString& object);

	/// What an object is, by what its source came to in the front half of its
	/// compile (`bitcode`) and what the back half made it an object with: where
	/// these are what they were, so is the object. Empty where it cannot be read.
	QString CodeOf(Toolchain& tools, const QStringList& flags, const QString& bitcode);

	/// Whether a PS2Native that knows nothing of these notes compiled a folder of
	/// objects last: it left a file of its own there (toolchain.txt up to 0.6,
	/// made-with.txt since until ADR 0073). Whatever else is said of those objects,
	/// and of the C++, is of what was there before it.
	bool CompiledByEarlier(const QString& objects);

	/// Where one did, the notes beside the objects are taken away, and then that
	/// file. False where they cannot be.
	bool ForgetEarlier(const QString& objects);
} // namespace ps2n::wizard
