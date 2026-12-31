// SPDX-License-Identifier: GPL-3.0-or-later
//
// What the wizard's recompile step does (docs/phase4-proposal.md, step P4.5),
// as scripts/windows/kit/make-game.ps1 does it: what the game's folder's
// sessions had to interpret put into its captures; the game's executables
// taken from its disc image (by the runtime, ps2n-host -disc-extract, through
// PCSX2's own readers of every format PCSX2 plays; step P4.8); them, the
// BIOS's code and the captured micro code
// and IOP code translated to C++ (ps2n-recomp); the files compiled with the
// toolchain's clang-cl, as many at once as the computer has processors, and
// linked with its lld-link into the game's four modules. Each program is run
// as a process of its own, one after another but for the compiles, so that
// the window stays awake, and what each says when it fails is passed on.
//
// The same recompile is a game's own, when its sessions met new code (step
// P4.6, docs/adr/0034; remake_main.cpp): then it keeps what the last compile
// left and compiles only what changed since, and does nothing at all when the
// captures are those the modules were compiled from (work/compiled-from.txt,
// which every compile to play with that ends well writes), and what they are
// compiled with is what it was, by contents (docs/adr/0072; toolchain.h). Where
// it is not, it does again only the steps that take what changed: the pieces of
// the translating whose recompiler, captures or disc did
// (work/translated-from.txt); and the files whose headers, compiler or counts
// did (the note beside each object). Of those it compiles the front half, and
// the back half only where the source comes to something else than it did
// (docs/adr/0073).
//
// And it is how a game's folder takes a profile of its user's play
// (docs/adr/0045): the modules compiled to count what of their code runs,
// with objects of their own, for a run again of a session; then compiled with
// what that run counted, which every compile after takes too
// (captures/profile.profdata).

#pragma once

#include "toolchain.h"

#include <QtCore/QObject>
#include <QtCore/QProcess>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <deque>
#include <functional>
#include <vector>

namespace ps2n::wizard
{
	struct PipelineInput
	{
		QString toolchain; // the toolchain folder: bin, include, lib, src
		QString runtime; // the folder of the runtime that reads the disc (ps2n-host.exe): the kit's, or the game's folder
		QString image; // the disc image, in any format PCSX2 plays
		QString bios; // the BIOS image
		QStringList executables; // on the disc: the one it boots first, then those it loads itself
		QString folder; // the game's folder: its work in work, its captures in captures
		QString modules; // where the four modules are linked: the game's folder when empty
		bool incremental = false; // the game's own recompile (above)
		QString objects; // where the objects are kept, in the folder's work: "objects" when empty
		// Compiled to count what of the code runs, and linked with LLVM's
		// profile runtime: modules for a run that counts, not to play with.
		bool count = false;
		// The counts compiled with (-fprofile-instr-use). When empty, the
		// folder's own (captures/profile.profdata), where it has one; none to count.
		QString profile;
		// Only compiled and linked, from the C++ the last compile left, which
		// has what the captures hold: no captures merged, nothing translated.
		bool compile_only = false;
		// PCSX2's FullVU0SyncHack, a gamefix its GameDB sets for a few games and
		// a game's own settings may set (ADR 0069): what the recompiler decides
		// COP2 instructions with (ADR 0046), as the runtime will play the game.
		bool cop2_full_sync = false;
		// PCSX2's mVU flag hack as the game is played with it, its own setting
		// with PCSX2's GameDB over it: likewise (ADR 0069).
		bool cop2_flag_hack = true;
		// Whether it is played with the EE FPU's clamping mode Full, its own
		// setting with PCSX2's GameDB over it: what its FPU instructions are
		// compiled as (ADR 0069).
		bool fpu_full = false;
		// VU0's clamp mode the game is played in, its own settings with PCSX2's
		// GameDB over them, by PCSX2's numbers (0 None to 3 Extra + Preserve
		// Sign): what its VU0 instructions are made for (ADR 0097). -1, as for a
		// folder made before: none, and they read the mode as they run.
		int vu0_clamp = -1;
	};

	/// VU0's clamp modes, 0 to 3, as make.txt and ps2n-recomp --vu0-clamp name
	/// them (ADR 0097).
	inline constexpr const char* kVu0ClampNames[] = {"none", "normal", "extra", "extra-sign"};

	/// The mode `name` names; -1 for none of them.
	inline int Vu0ClampFromName(const QString& name)
	{
		for (int mode = 0; mode < 4; mode++)
		{
			if (name == QLatin1String(kVu0ClampNames[mode]))
				return mode;
		}
		return -1;
	}

	/// What the captures are, with the executables they are for and what they are
	/// compiled with: what work/compiled-from.txt holds once they are compiled.
	QString FingerprintOf(const PipelineInput& input, Toolchain& tools);

	/// Whether a game's modules are compiled from what its folder holds, with
	/// `tools`: a compile has nothing to do.
	bool ModulesStand(const PipelineInput& input, Toolchain& tools);

	class Pipeline : public QObject
	{
		Q_OBJECT

	public:
		explicit Pipeline(QObject* parent = nullptr);

		void start(const PipelineInput& input);
		void cancel();
		bool running() const { return m_running; }
		// After an incremental run that finished well: whether it found the
		// captures to be those the modules were compiled from, and did nothing.
		bool nothingNew() const { return m_nothing_new; }
		// From newCode() on: how many records of play (a session's, the opening's,
		// one written at the menu) this run took into the folder's captures. None:
		// the modules are made again for another reason, the programs they are made
		// with being others or a compile before this one not having ended.
		int recordsTakenIn() const { return m_records_taken; }
		// After a run that finished well: how many files of the game's own code
		// (those compiling() is for) came to other code than their objects held and
		// were compiled. None: its code stands as it was compiled, and the modules
		// were linked again.
		int compiledFiles() const { return m_code_compiled; }

	Q_SIGNALS:
		// The captures hold what the modules were not compiled from, or what they
		// are compiled with is another: it goes on to compile.
		void newCode();
		// A file of the game's own code is compiled again, before the first of them
		// is: one that ps2n-recomp wrote, not the module's entry or its list of
		// images.
		void compiling();
		// What it is doing now, in a few words.
		void stage(const QString& what);
		// How many of the files are compiled.
		void progress(int done, int total);
		// A line for the log: what was run, what a program said.
		void line(const QString& text);
		// Done: ok, or why not.
		void finished(bool ok, const QString& error);

	private:
		struct Job
		{
			QString program;
			QStringList arguments;
			QString describe; // what the log says it is
		};

		// The steps, each started when the one before has ended well.
		void mergeCaptures();
		void extract();
		void translate();
		void compileAll();
		void link();

		// Runs jobs one after another, then `next`.
		void runInTurn(std::deque<Job> jobs, std::function<void()> next);
		void runNextInTurn();
		// Runs jobs that need nothing of each other, as many at once as the
		// computer has processors, then `next`.
		void runAtOnce(std::deque<Job> jobs, std::function<void()> next);
		void startAtOnce();
		// Runs the compiles, so many at once: the front half of each, and then its
		// back half where what the source comes to is not what it came to.
		void startCompiles();
		void startFront(size_t index);
		void startBack(size_t index, const QString& code);
		void compiled(size_t index);

		void fail(const QString& error);
		QString tool(const QString& name) const;
		// The pieces of the translating whose files are not what they would be.
		QStringList toTranslate();

		PipelineInput m_in;
		Toolchain m_tools;
		bool m_running = false;
		bool m_cancelled = false;
		bool m_nothing_new = false;
		QString m_fingerprint;
		QString m_objects; // the objects' folder
		QString m_profile; // the counts compiled with, if any
		QStringList m_profile_arguments; // what the compiler is given for them, or to count
		QStringList m_pieces; // what to translate, by its pieces' names

		std::deque<Job> m_turn;
		std::function<void()> m_after_turn;
		QProcess* m_process = nullptr;

		struct Compile
		{
			QString kind; // game, bios, vu, iop
			QString source;
			QString object;
			bool plain = false; // compiled without counting or counts: module_counts.cpp
			bool tools = false; // a source of the toolchain's own, told by its contents and not by its time
			QString made; // what an object of it is made with now (Toolchain::made)
		};
		// Runs the compiler on one, then `next` where it ended well.
		void runCompiler(const Compile& c, const QStringList& arguments, std::function<void()> next);

		std::vector<Compile> m_compiles; // every object a module is linked from
		std::vector<size_t> m_todo; // of them, those to compile now
		size_t m_next_compile = 0; // in m_todo
		int m_compiles_done = 0;
		int m_compiles_running = 0;
		int m_back_halves = 0; // the objects written anew
		int m_code_compiled = 0; // of them, those of the game's own code
		int m_records_taken = 0; // the records of play merged into the captures by this run
		bool m_said_compiling = false;
		QStringList m_flags; // what an object is made with, of the flags and the counts
		QStringList m_plain_flags; // the same without counts
		int m_jobs = 1;
		std::vector<QProcess*> m_compile_processes;
		int m_run = 0; // which start this is: a program of the one before has nothing to say in it
	};
} // namespace ps2n::wizard
