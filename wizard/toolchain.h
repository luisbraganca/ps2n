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
//                               (wizard/include_closure.h), each by contents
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

	/// Whether a PS2Native up to 0.6 compiled a folder of objects last: it says
	/// there what its toolchain was, by files' sizes and times (toolchain.txt), and
	/// nothing of the rest, so that whatever else is said of them is older.
	bool CompiledUpTo06(const QString& objects);

	/// `work/objects` (or another folder of objects) says of each of its objects
	/// what it was made with: made-with.txt, a line to each, "<kind>/<file> <what>".
	/// Nothing where a PS2Native up to 0.6 compiled them since.
	QMap<QString, QString> ReadMadeWith(const QString& objects);
	bool WriteMadeWith(const QString& objects, const QMap<QString, QString>& made);

	/// A game's folder whose objects one of 0.2 to 0.6 compiled. Where that is the
	/// toolchain the folder has still, by sizes and times, and each of them has its
	/// source there, what it holds is what they were made with, and is written down
	/// as it is now. Nothing otherwise, nor where the folder does not say whose its
	/// programs are (0.1's did not): they are then compiled again, as they would
	/// have been. True when it was written, with what they told that toolchain by
	/// in *stamp.
	bool KeepEarlierObjects(const QString& folder, QString* stamp);
} // namespace ps2n::wizard
