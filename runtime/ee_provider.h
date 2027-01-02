// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "overlays.h"
#include "ps2n/r5900.h"
#include "ps2n/recomp.h"

#include <cstddef>
#include <cstdint>
#include <vector>

struct R5900cpu;

// PS2Native's EE provider: the object the PCSX2 core calls to run EE code,
// in the place of its own recompiler or interpreter (pcsx2/R5900.h).
//
// It dispatches to code compiled ahead of time where there is some for the
// program in memory, and interprets everything else: the BIOS, and whatever
// the recompiler did not see.
namespace ps2n::ee
{
	/// The provider. Install it by assigning its address to PCSX2's `Cpu` after
	/// VMManager::Initialize(), then call its Reset.
	R5900cpu* Provider();

	/// The code compiled ahead of time that this program contains. Of the
	/// executables', the one whose CRC is that of the executable the machine
	/// boots is used from its entry point on; the BIOS's, those made from the
	/// ROM the machine has, from the first instruction on. Call before
	/// execution starts; the array must stay valid.
	void SetImages(const ImageInfo* const* images, size_t count);

	/// After SetImages() while the machine runs, with images of the same code
	/// compiled again with more of it (a game's folder compiling at the menu,
	/// docs/adr/0082): puts in use, in the place of each image in use, the one
	/// of the new list that SetImages() would have chosen there, and leaves the
	/// frames of the code no longer in use. The record of the blocks PCSX2
	/// would have formed is kept as it is, so the run goes on as it would have.
	/// What was noted of the images replaced, for the capture and the order of
	/// the functions that ran, is carried to those in their place. On the CPU
	/// thread, between two blocks (at an event test); the images replaced must
	/// stay where they are until the machine stops.
	void ReplaceImagesInUse();

	/// While the machine runs: images of code the executable loaded, compiled
	/// from what of it the run met so far (overlays::TakeNew), put in use beside
	/// those in use (docs/adr/0102). Nothing in use is replaced and no frame is
	/// left: what ran compiled goes on so, and what an interpreter carried out
	/// for want of compiled code is looked for again. They are used until
	/// ReplaceImagesInUse(), a reboot among it. Images of another executable's
	/// code are passed over. On the CPU thread, between two blocks; they must
	/// stay where they are until the machine stops. Returns how many functions
	/// were put in use. `partial`: they are of blocks compiled by themselves,
	/// what the interpreter spent its time in (TakeHot; docs/adr/0103), and not
	/// of code as it was in memory together: an image that is (not `partial`)
	/// takes their place for every block it holds, when it comes.
	uint32_t AddImages(const ImageInfo* const* images, size_t count, bool partial = false);

	/// Of the images AddImages() put in use, for the run's report: how many are
	/// in use, how many of them are of blocks compiled by themselves, and how
	/// many of them have a function on one page of 4 KB at most and on
	/// average (what an address that no image has, and a block that is to be
	/// decided, are looked for in: docs/adr/0104).
	struct AddedImages
	{
		size_t in_use = 0;
		size_t of_blocks = 0;
		size_t most_on_a_page = 0;
		double on_a_page = 0.0;
	};
	AddedImages GetAddedImages();

	/// For checks: `hook` is called once, at event test number `event_test` of
	/// the run (the first is 1), before the core's event test: between two
	/// blocks, the IOP between two of its own, where modules can be put in the
	/// place of those in use as at a frame (ps2n-host -swap-modules-event,
	/// docs/adr/0082). A program too short for a frame has many event tests.
	void SetEventTestHook(uint64_t event_test, void (*hook)());

	/// Whether compiled code is used at all. Off, everything is interpreted,
	/// which a run must be indistinguishable from. On by default.
	void SetStaticCodeEnabled(bool enabled);

	/// Whether the interpreter carries code out as it did before it had ways of
	/// its own to go faster (docs/adr/0080): the reference those ways are held
	/// to, which a run must be indistinguishable from. Off by default.
	void SetInterpreterReference(bool reference);

	/// Whether dispatch() remembers the compiled function it found for a call
	/// whose target is only known at run time, so that compiled code makes the
	/// next call there itself (callSites in ps2n/recomp.h). On by default; off,
	/// every such call goes through dispatch(), as before there were any: to
	/// time the two in one build.
	void SetCallSitesEnabled(bool enabled);

	/// How much host stack compiled code may use below the point where the
	/// core calls Execute(). A guest call is a host call, so the thread that
	/// runs the core needs a large stack, and the provider has to know how
	/// much of it there is. Past the budget compiled frames are abandoned and
	/// execution continues from the dispatcher, which is always correct. The
	/// default suits a 1 MB stack.
	void SetHostStackBudget(size_t bytes);

	/// Writes one line per event test to `path`: its number, the PC, the EE
	/// cycle count and the fingerprint of the run so far (Stats::trace_hash).
	/// Two runs of the same program must write the same lines whether its code
	/// is compiled or interpreted. Returns false if the file cannot be made.
	bool StartTrace(const char* path);

	/// From event test number `event_test` on, each line StartTrace's file gets
	/// is followed by the registers, on lines that begin with a space.
	void SetTraceDetailFrom(uint64_t event_test);

	/// Compares this run's event tests, as they happen, with the file an
	/// earlier run wrote. Returns false if the file cannot be read.
	bool CompareTraceWith(const char* path);

	/// Where this run first differed from the one it is compared with, in
	/// words, or null if it has not. The whole comparison is only finished
	/// once StopTrace() has been called.
	const char* GetTraceMismatch();

	/// Closes the files of StartTrace and CompareTraceWith.
	void StopTrace();

	/// Where the BIOS's code lies, as far as the EE runs it (ps2n/romdir.h):
	/// where a block of it begins.
	enum BiosPlace : uint8_t
	{
		kBiosRom, // the ROM, through either mirror: the reset code and the memory's set-up run there
		kBiosKernel, // the kernel's file, where it runs (from 80000000)
		kBiosKernelOther, // the rest of RAM through the kernel's segment
		kBiosUncached, // RAM through its uncached mirror (from A0000000)
		kBiosIdle, // the idle thread's file (00081FC0)
		kBiosLoader, // the program loader's file (from 00082000)
		kBiosLowOther, // the rest of memory below 00100000
		kBiosPlaces,
	};

	/// The COP2 instructions compiled code hands to the runtime, by kind
	/// (Stats::cop2_runtime).
	enum Cop2Kind : uint8_t
	{
		kCop2Vu0, // a VU0 instruction PS2Native has semantics for
		kCop2Qmfc2,
		kCop2Qmtc2,
		kCop2Lqc2,
		kCop2Sqc2,
		kCop2Cfc2,
		kCop2Ctc2,
		kCop2Other, // VCALLMS, VCALLMSR, and anything else PCSX2's function carries out
		kCop2Kinds,
	};
	inline constexpr const char* kCop2KindNames[kCop2Kinds] = {
		"VU0 instructions", "QMFC2", "QMTC2", "LQC2", "SQC2", "CFC2", "CTC2", "VCALLMS, VCALLMSR and others"};

	/// Whether an event test looks ahead for a loop the program only waits in,
	/// whose times round up to the next event then pass at once (docs/adr/0106).
	/// On by default; a run without is indistinguishable but for its time.
	/// It rests while a program waits for nothing. `places`, for checks: it never
	/// does, notes where, for AheadPlaces(), and looks at a wait it knows again all
	/// the same: one that is none ends the run as failed.
	void SetLookAhead(bool on, bool places = false);

	/// Whether the kernel's handler of a system call is run where compiled code
	/// made the call, for as long as it stays in the kernel: where it comes back
	/// to the instruction after the call, compiled code goes on in place, its
	/// callers' frames still there (docs/adr/0109). On by default; a run without
	/// is indistinguishable but for its time: every system call then leaves
	/// compiled code, and its callers are each entered again by the dispatcher.
	void SetSyscallsInPlace(bool on);

	/// The loops of a program that may have times round pass at once, by who finds
	/// them: an event test looking ahead; compiled code, at the end of a loop of
	/// one block (skipFixedLoop) and at that of one of several blocks or with a
	/// count (waitLoopRounds).
	enum WaitKind
	{
		kWaitAhead,
		kWaitFixed,
		kWaitCounted,
		kWaitKinds
	};

	/// What ended a look ahead.
	enum AheadEnd : uint8_t
	{
		kAheadWait, // all as it was: a wait
		kAheadChanged, // it came by with other registers, as far as it was followed
		kAheadStore, // it stored something else than memory held, or beside code
		kAheadMemory, // it went to memory that is not plain
		kAheadOther, // an instruction that is not looked ahead over
		kAheadBlock, // a block not formed, or one with something to do at every execution
		kAheadIdle, // one of PCSX2's idle loops
		kAheadLong, // it did not come by, as far as it was followed
		kAheadEvent, // an event is due before it does
		kAheadEnds,
	};
	/// A place the program was at after an event test that was looked ahead from:
	/// the EE cycles that passed there at once, how many looks there were, how many
	/// found a wait, and what ended most of the others: how many, by what, and the
	/// address or the instruction it was at the last of them.
	struct AheadPlaceReport
	{
		uint32_t pc;
		uint64_t cycles;
		uint64_t looks;
		uint64_t waits;
		uint64_t ended;
		uint32_t what;
		uint8_t end;
	};
	/// All of them, by their address.
	std::vector<AheadPlaceReport> AheadPlaces();

	/// How the instructions executed so far were carried out. Nothing is
	/// interpreted or delegated without being counted here.
	struct Stats
	{
		/// Instructions the fallback interpreter executed.
		uint64_t interpreted = 0;
		/// Of those, inside the compiled executable's code range: what the
		/// recompiler did not cover.
		uint64_t interpreted_in_image = 0;
		/// Of the rest, by where the code is: in the kernel's segments
		/// (addresses from 80000000, the BIOS in RAM and in ROM); below
		/// 00100000, where the BIOS puts its program loader; and in the rest
		/// of user memory, which is code the executable does not hold: a module
		/// the program loaded, another executable, code it wrote.
		uint64_t interpreted_kernel = 0;
		uint64_t interpreted_loader = 0;
		uint64_t interpreted_elsewhere = 0;
		/// The BIOS's code among those, by where its blocks begin (BiosPlace):
		/// [0] at boot, until the executable reached its entry point; [1] after.
		uint64_t bios_interpreted[2][kBiosPlaces] = {};
		/// Distinct addresses there at which the interpreter carried out a
		/// whole block.
		uint64_t bios_block_starts[kBiosPlaces] = {};
		/// Instructions interpreted in blocks whose instructions were counted
		/// double (formed while COP0's Config said the EE issues one a cycle),
		/// which compiled code does not carry out; and the runs, compiled or
		/// interpreted, of the blocks PCSX2 hooks in the program loader for fast
		/// boot.
		uint64_t interpreted_doubled = 0;
		uint64_t hooked_block_runs = 0;
		/// The BIOS's compiled images in use, and their functions.
		uint64_t bios_images = 0;
		uint64_t bios_functions = 0;
		/// Of the interpreted ones, executed by calling PCSX2's interpreter
		/// function rather than PS2Native's own semantics.
		uint64_t delegated = 0;
		/// The delegated ones by instruction. Index 0 (Op::Invalid) counts the
		/// encodings PS2Native's decoder does not know.
		uint64_t delegated_by_op[static_cast<size_t>(r5900::Op::Count)] = {};

		/// EE cycles counted by the fallback interpreter; the rest of
		/// cpuRegs.cycle since the start was counted by compiled code.
		uint64_t interpreted_cycles = 0;
		/// Of those, inside the compiled executable's code range.
		uint64_t interpreted_cycles_in_image = 0;

		/// Times the dispatcher entered compiled code.
		uint64_t static_entries = 0;
		/// Event tests run (PCSX2's _cpuEventTest_Shared), from either.
		uint64_t event_tests = 0;
		/// Blocks that began at a label of compiled code and whose words were
		/// compared with what was compiled: all of them, and those that were
		/// neither a function's code nor one of its variants'.
		uint64_t blocks_checked = 0;
		uint64_t blocks_unknown = 0;
		/// Times compiled code asked about a block and was told to run it; times
		/// it asked and the interpreter carried the block out in its place (one
		/// compiled code cannot run as PCSX2's recompiler would, or code nothing
		/// was compiled from); times it asked about a timeout loop, which nothing
		/// runs: its time passes.
		uint64_t blocks_compiled = 0;
		/// Of the first, times the answer was one kept from the time before: for
		/// a block of a page that is not write-protected, whose words were
		/// compared with memory first (checkedAnswer(), or blockStart() where
		/// no record was free), and for a block of a variant.
		uint64_t blocks_compiled_known = 0;
		/// Where the asks come from, for the time they cost: times a label's
		/// record had a block of a page that is not write-protected compare its
		/// words (checkedAnswer()), and times a label of a variant asked, which
		/// it does at every execution (PS2N_BLOCK_START_VARIANT).
		uint64_t checked_runs = 0;
		uint64_t variant_asks = 0;
		uint64_t blocks_interpreted_at_labels = 0;
		uint64_t timeout_loop_entries = 0;
		/// Times compiled code could not run a block because the runtime's
		/// record of a COP2 instruction in it differed from what the recompiler
		/// decided of it and wrote into the code (ImageInfo::cop2): the
		/// interpreter carried the block out (counted with the times above).
		uint64_t cop2_differs = 0;
		/// The same because the block holds an instruction of the FPU's that its
		/// clamping mode Full changes, and the image's code (an executable's, the
		/// BIOS's) was made for the other modes where the machine is in Full
		/// ([0]), or for Full where it is in another ([1]) (ImageInfo::settings;
		/// docs/adr/0069).
		uint64_t fpu_mode_differs[2] = {};
		/// The same because the block holds one of VU0's instructions, and the
		/// image's code was made for another of VU0's clamp modes than the
		/// machine is in (ImageInfo::settings, kVu0ClampFixed; docs/adr/0097).
		uint64_t vu0_mode_differs = 0;
		/// Times a function was entered while one of its variants was the code
		/// in RAM (or the reverse), and that ran in its place.
		uint64_t redirected = 0;
		/// The same where another image of code run outside the executable held
		/// the version of it in RAM (ImageInfo::layers; docs/adr/0057).
		uint64_t redirected_versions = 0;
		/// Blocks of code run outside the executable that one of those other
		/// images was found to hold.
		uint64_t blocks_other_versions = 0;
		/// Code met for the first time that the run recorded for the recompiler,
		/// which the next compile takes in: a block start in an executable's
		/// code it had to interpret, code in the place of a function, a version
		/// of a block run outside the executable (the BIOS's block starts are
		/// not counted). Code compiled code cannot carry out for other reasons
		/// is interpreted without being recorded, every time; this does not
		/// count it (the notice over the picture: docs/adr/0055, 0057).
		uint64_t new_code = 0;
		/// Of those, the ones a compile beside the game is not given
		/// (docs/adr/0102; overlays::TakeNew): a block start in an executable
		/// the program loaded itself, code in the place of a function. The
		/// compile at the menu and the one after the session take them in.
		uint64_t new_code_left = 0;
		/// Times compiled frames were abandoned because another executable started.
		uint64_t forced_unwinds = 0;
		/// Times they were abandoned because the host stack had grown too deep.
		uint64_t stack_unwinds = 0;
		/// Times compiled code handed the rest of a block to the interpreter.
		uint64_t left = 0;
		/// EE cycles that passed in timeout loops without the loops being run
		/// (ps2n/waitloop.h), in compiled and in interpreted code.
		uint64_t timeout_loop_cycles = 0;
		/// Times sceMpegIsEnd was not run, v0 set to 1 in its place (PCSX2's MPEG
		/// skip game fix; blocks::kMpegSkip).
		uint64_t mpeg_skips = 0;
		/// Times round loops that had reached a fixed point which compiled code
		/// did not run, and the EE cycles that passed in them
		/// (PS2N_BLOCK_END_FIXED in ps2n/recomp.h); and how many times it
		/// skipped some.
		uint64_t fixed_loop_rounds = 0;
		uint64_t fixed_loop_cycles = 0;
		uint64_t fixed_loop_skips = 0;
		/// The same of the loops the program only waits in, of several blocks
		/// or with a count (PS2N_BLOCK_END_WAIT_BACK in ps2n/recomp.h): times
		/// round compiled code did not run, their EE cycles, and how many times
		/// it let some pass.
		uint64_t wait_loop_rounds = 0;
		uint64_t wait_loop_cycles = 0;
		uint64_t wait_loop_skips = 0;
		/// Waits looked ahead over at an event test (docs/adr/0106): the times
		/// round that passed at once and their EE cycles; the instructions carried
		/// out ahead for that; how many of those let pass were known again, without
		/// a look; and those let pass with the looks in vain, by what ended them
		/// (AheadEnd).
		uint64_t ahead_rounds = 0;
		uint64_t ahead_cycles = 0;
		uint64_t ahead_steps = 0;
		uint64_t ahead_known = 0;
		uint64_t ahead_ends[kAheadEnds] = {};
		/// Times a loop was left alone, by WaitKind, at most one of compiled code's
		/// from an event test to the next: because PCSX2's VU thread had work whose
		/// end the program may be waiting for, and because a network adapter or a
		/// hard disk is switched on.
		uint64_t waits_left_vu1[kWaitKinds] = {};
		uint64_t waits_left_devices[kWaitKinds] = {};
		/// The event tests at whose end PCSX2's VU thread was known to have told
		/// the program something since the one before (ps2n::vu::TakeTold).
		uint64_t vu1_told = 0;
		/// COP2 instructions, LQC2 and SQC2 that compiled code handed to the
		/// runtime (cop2Instruction, and vcallms for VCALLMS and VCALLMSR), by
		/// Cop2Kind; and of them, those at which VU0 was running a micro
		/// program.
		uint64_t cop2_runtime[kCop2Kinds] = {};
		uint64_t cop2_runtime_vu0_running[kCop2Kinds] = {};
		/// FlushCache calls that were not made, as PCSX2's recompiler does not
		/// make them; and blocks carried out at another address than they were
		/// formed at (a mirror of the same memory), which then run as if at the
		/// first.
		uint64_t syscalls_skipped = 0;
		uint64_t other_mirror = 0;
		/// System calls of compiled code whose handler was run where the call was
		/// made (SetSyscallsInPlace), and of them those after which compiled code
		/// went on in place, at the instruction after the call.
		uint64_t syscalls_in_place = 0;
		uint64_t syscalls_in_place_back = 0;
		/// Times an FPU instruction that follows the console (ps2n/ops_fpu.h) was
		/// given operands for which stock PCSX2's recompiler may leave something
		/// else in the register: ABS.S and NEG.S of bits it clamps; MAX.S and
		/// MIN.S of such bits or of a zero of each sign. From compiled and from
		/// interpreted code.
		uint64_t console_followed_abs_neg = 0;
		uint64_t console_followed_max_min = 0;
		/// SYSCALL instructions executed, by the number in $v1 (its low byte;
		/// the kernel's interrupt-safe variants have the negated number and are
		/// counted with the plain ones), from compiled and from interpreted code.
		uint64_t syscalls[256] = {};

		/// Fingerprint of the machine's state at every event test so far. Only
		/// kept while a run is recorded or compared (StartTrace,
		/// CompareTraceWith).
		uint64_t trace_hash = 14695981039346656037ull;

		/// The compiled executable in use, or null.
		const ImageInfo* image = nullptr;
	};

	const Stats& GetStats();

	/// What the interpreter spends its time in, of the code no compiled code was
	/// made from, to be compiled first while a game is played (docs/adr/0103):
	/// nine tenths of what it carries out of a level's code is a twentieth of
	/// that code.
	///  - MarkHot(): the counts begin anew, where an interpreter is first found
	///    to carry out enough to be worth a compile.
	///  - TakeHot(): of the blocks it has carried out some two hundred times
	///    over since the counts began, those with the highest counts, as far as
	///    they hold `share` of all it interpreted since and as far as `most`
	///    instructions go, as an overlay of their own with their words as memory
	///    holds them now. With each, the block compiled code needs a place in
	///    right after it (one cut short where another begins runs compiled only
	///    with that one); one whose next is not formed is left. Nothing where
	///    they come to less than `worth` of the EE's cycles since (an
	///    instruction for a cycle). A block is given once, and the counts begin
	///    anew.
	///  - GiveBackHot(): what TakeHot() gave is not compiled after all (its
	///    compile failed, or was stopped): for TakeHot() again.
	/// On the CPU thread, between two frames. Only the blocks that came to that
	/// many runs are looked at: a level's code is tens of thousands of blocks.
	struct Hot
	{
		overlays::Overlay overlay;
		std::vector<uint32_t> blocks; // where each begins
		uint32_t instructions = 0;
		uint64_t ran = 0; // instructions the interpreter carried out of them since the counts began
		uint64_t all = 0; // and all it carried out since
		uint64_t cycles = 0; // the EE's cycles since the counts began
	};
	void MarkHot();
	Hot TakeHot(double share, uint32_t most, double worth);
	void GiveBackHot(const std::vector<uint32_t>& blocks);

	/// Addresses inside the compiled executable's code range at which the
	/// interpreter had to start a block: entry points the recompiler missed,
	/// or code it did not compile. Sorted.
	std::vector<uint32_t> GetMissingEntries();

	/// Code found in memory in the place of a compiled function, when it was
	/// neither the function nor one of its variants: the words over the
	/// function's own range, as they were when it was about to be entered.
	/// `program`: zero for the executable's own function, or the CRC of the
	/// executable the program loaded itself whose function it was.
	struct CapturedCode
	{
		uint32_t start;
		std::vector<uint32_t> words;
		uint32_t program = 0;
	};
	const std::vector<CapturedCode>& GetCapturedCode();

	/// The executables the running one may load itself, compiled as images of
	/// their own (ImageInfo::kImageLoaded): how many times each was put in use
	/// because memory held its code, and the addresses in its code at which a
	/// block had to be interpreted, sorted.
	struct LoadedProgram
	{
		const ImageInfo* image;
		uint64_t uses;
		std::vector<uint32_t> missing;
	};
	std::vector<LoadedProgram> GetLoadedPrograms();

	/// The addresses in the BIOS's places (BiosPlace) at which the interpreter
	/// carried out a whole block, sorted: entries for the recompiler, in the
	/// form of a capture file's.
	std::vector<uint32_t> GetBiosBlockStarts();

	/// One of the BIOS's files as the ROM holds it, against what memory holds
	/// where the EE runs it (ps2n/romdir.h): the kernel, the idle thread, the
	/// program loader.
	struct BiosFileCheck
	{
		const char* file = nullptr; // its name in the ROM's directory
		uint32_t address = 0; // where it runs
		uint32_t words = 0; // its size in words; zero when the ROM has no such file
		uint32_t differing = 0; // words of memory that differ from the file's
		uint32_t first = 0, last = 0; // the addresses of the first and the last of them
		struct Word
		{
			uint32_t address, rom, memory;
		};
		std::vector<Word> sample; // the first 256 of them
	};
	/// As they were when the executable reached its entry point (none before
	/// then), and as they are now.
	const std::vector<BiosFileCheck>& GetBiosFilesAtEntry();
	std::vector<BiosFileCheck> CompareBiosFiles();

	/// Where compiled code handed over to the interpreter, and how often: the
	/// instruction from which the rest of a block was left to it
	/// (Stats::left), or the label at which a whole block was
	/// (Stats::blocks_interpreted_at_labels). Most frequent first.
	struct Handover
	{
		uint32_t pc;
		uint64_t count;
		bool whole_block;
	};
	std::vector<Handover> GetHandovers();

	/// The compiled functions whose code ran, by image (its id) and start,
	/// in the order they first ran: what a module's functions are placed by,
	/// those that ran together (ps2n-host -functions-ran).
	struct FunctionRan
	{
		const char* image;
		uint32_t start;
	};
	std::vector<FunctionRan> GetFunctionsRan();

	/// Carries out one instruction with PS2Native's own semantics, on the
	/// core's registers and memory. Returns false, having done nothing, when
	/// there are none for it: control flow, and what is still delegated. A
	/// VU0 instruction is carried out as in a block of that one instruction:
	/// its flags reach both of VU0's flag registers. For tests.
	bool ExecuteOwn(uint32_t code, uint32_t pc);
} // namespace ps2n::ee
