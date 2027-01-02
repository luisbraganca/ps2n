# How things are done

How PS2Native is built, tested, measured, packaged and released: one section
to a task. Read the section for what you are about to do. The rules that hold
whatever the task are in [`CLAUDE.md`](../CLAUDE.md).

Most of it was `CLAUDE.md`'s "Layout, build and test" until 2026-11-27
([ADR 0061](adr/0061-maintenance-tools-a-newer-pcsx2-tried-by-one-command-the-releases-scripts-in-the-repository-claude-md-cut.md)),
moved here word for word. The sections after "The website" are new with that
step: they describe the scripts that came into the repository then.

## Contents

| To do this | Read |
|---|---|
| Find something in the tree | [Layout](#layout) |
| Build; try another PCSX2 source tree; carry a change to PCSX2's code | [Build](#build) |
| Run the tests, read what they say, find why one fails | [Test](#test), [The tests: suites and configurations](#the-tests-suites-and-configurations), [When a test fails](#when-a-test-fails), [Known differences](#known-differences), [What the host reports after a run](#what-the-host-reports-after-a-run) |
| Time or profile a run | [Timing and profiling a run](#timing-and-profiling-a-run) |
| Build the runtime as a release has it; make its profile of play | [The runtime itself](#the-runtime-itself-link-time-optimization-and-a-profile-of-play) |
| Change what a module and the runtime share; the generated code's headers | [The compiled code in modules of its own](#the-compiled-code-in-modules-of-its-own), [Looking at the generated code](#looking-at-the-generated-code) |
| Make the PS2Native folder; make a game with it or with the wizard; a game's folder and its own compile | [The PS2Native folder, a game's folder and the wizard](#the-ps2native-folder-a-games-folder-and-the-wizard) |
| Compile a game, the BIOS, micro code or IOP code into the host | [A game compiled into the host](#a-game-compiled-into-the-host), [The BIOS's EE code](#the-bioss-ee-code), [The vector units' micro code](#the-vector-units-micro-code), [The IOP's code](#the-iops-code) |
| Play a game, check its window, run a session again | [Playing a game, and running a session again](#playing-a-game-and-running-a-session-again) |
| Try games as a player has them: in a window, compiling beside themselves, VU1 on PCSX2's VU thread | [Games as they are played](#games-as-they-are-played) |
| Work on Linux | [Linux](#linux), [Linux inside WSL, from Windows](#linux-inside-wsl-from-windows) |
| Change the website or the README | [The website](#the-website) |
| Run anything long on a computer someone may be playing on | [Batches on a computer someone is playing on](#batches-on-a-computer-someone-is-playing-on) |
| Know what an update has a game compile again; change what a game is made with | [What an update compiles again](#what-an-update-compiles-again) |
| Change how PS2Native finds and installs a newer version of itself; add something to its folder's root | [PS2Native bringing itself up to date](#ps2native-bringing-itself-up-to-date) |
| Give the maintainer's game folders new programs | [The maintainer's game folders brought up to date](#the-maintainers-game-folders-brought-up-to-date) |
| Measure speed against stock PCSX2 | [Compiled games timed against stock PCSX2](#compiled-games-timed-against-stock-pcsx2) |
| Make a release | [A release](#a-release) |
| Try a newer PCSX2, or move to it | [A newer PCSX2 tried, and the move to it](#a-newer-pcsx2-tried-and-the-move-to-it) |

## Layout

```
third_party/pcsx2         PCSX2 v2.9.198 (ADR 0062), a pinned submodule. Never edit it; what PS2Native changes of PCSX2's code is in patches/pcsx2
patches/pcsx2             PS2Native's changes to PCSX2's code (ADR 0050), one patch to a change, each decided by the
                          maintainer and saying at its top what it changes and why; its README lists them (one so far:
                          PCSX2's VU thread is not woken where it is not in use)
third_party/ps2autotests  hardware-verified PS2 test programs, a pinned submodule
cmake/ps2n-inject.cmake   adds PS2Native's targets to PCSX2's own CMake project without touching it; and
                          ps2n-pcsx2-patches.cmake, which applies patches/pcsx2 to copies of the files they change, in the
                          build tree, and gives PCSX2's targets the copies to compile
CMakeLists.txt, core/     build-time tools, a project of their own with no PCSX2 dependency: the
                          instruction decoder, disassembler, assembler, ELF/IRX/SNR2 readers, the reader of a
                          BIOS image's directory (romdir) and of a disc image's files (iso9660); for the
                          vector units, the first pass of PCSX2's VU
                          recompiler (ps2n/vu_mvu.h) and a block of micro code as a list of steps, its plan
                          (ps2n/vu_plan.h; the steps themselves, which compiled micro code needs, in
                          ps2n/vu_step.h and vu_steps.inc); for the IOP, its instructions as PCSX2's IOP
                          recompiler treats them and what a block of them is (ps2n/r3000a.h); all used by the
                          runtime too, and vu_step.h and r3000a.h by compiled code as well
recompiler/               ps2n-recomp, in that same project: analysis and C++ generation for EE executables
                          and for the BIOS's EE code (bios.cpp), and C++ generation for the blocks of micro
                          code (vu_codegen.cpp) and of IOP code (iop_codegen.cpp) that runs captured
runtime/                  what PS2Native adds to the core at run time: the EE provider (dispatcher,
                          fallback interpreter), the record of the blocks PCSX2's recompiler would have formed
                          (rec_blocks), instruction semantics, the contract for generated code; the VU
                          provider (vu_interp), which follows PCSX2's VU recompiler: its record of programs
                          and blocks, the planner, the interpreter of plans; the steps' semantics
                          (ps2n/vu_ops.h) and the contract for compiled micro code (ps2n/vu_recomp.h); the
                          IOP provider (iop_provider), which follows PCSX2's IOP recompiler: its record of
                          blocks, the interpreter; the IOP's instructions carried out (ps2n/iop_ops.h) and the
                          contract for compiled IOP code (ps2n/iop_recomp.h); what a module of compiled code
                          and the host share (game_module.h, module_entry.cpp, ps2n/module.h); what compiled
                          code reaches of PCSX2's core, PCSX2's own in the runtime and PS2Native's description
                          of it in a module (ps2n/pcsx2.h, ps2n/pcsx2_layout.h), and the description compared
                          with PCSX2's when the runtime is built and when the host starts (pcsx2_check.cpp)
host/                     ps2n-host: console frontend for the PCSX2 core, the test bench (the self-test of the
                          instruction semantics, of the VU provider and of the IOP provider; the watches on the
                          core's providers: sync_trace, vu_report, iop_report); with -window, where a game
                          is played (window.cpp: a Win32 window on Windows, an X11 one on Linux; on Linux
                          shm_names.cpp gives PCSX2's one shared memory name for every process the process's
                          number), with PS2Native's menu over the game, opened with Esc (menu.cpp: the controls,
                          the graphics card, quitting; its sounds in menu_sound.cpp; ADR 0060); a game's
                          launcher on Windows (launcher.cpp:
                          the program a game's folder is started from, which starts the runtime beside it,
                          never with anything left to compile: ADR 0040);
                          and a disc image's files read through PCSX2's own readers of every format it plays
                          (disc.cpp: -disc-executables, -disc-extract; step P4.8, ADR 0036)
wizard/                   ps2n-wizard, the application a game is made with (Phase 4, step P4.5; ADR 0032):
                          its five steps (wizard_window.cpp), the recompile (pipeline.cpp), the game's folder
                          (package.cpp), PCSX2's archive of patches fetched or given where PCSX2 is not installed
                          (patches.cpp; step P4.8), the games made with an earlier PS2Native brought up to date
                          (update_window.cpp; ADR 0048), and PS2Native itself: a newer release found, fetched and
                          put in place by its launcher (newer_release.h, self_update.cpp, self_update_window.cpp,
                          put_in_place.h; ADR 0100); what a game's modules are made with, told by contents
                          (toolchain.cpp, include_closure.h; ADR 0072), and how they are made, as make.txt says
                          (recipe.cpp); and ps2n-remake (remake_main.cpp; step P4.6, ADR 0034), the same
                          recompile in a small window of its own, with which a game's folder compiles what its
                          sessions met for the first time itself, after a session and before the game starts (ADR
                          0040); a game's launcher on Linux (launcher_main.cpp, Qt's
                          windows; step P4.7), and what differs between the two systems for the wizard, the
                          recompile and a game's folder (platform.h: the files' names, the toolchain's compiler and
                          linker and what they are given); PCSX2's own settings pages, compiled from the submodule unchanged, in
                          a window of its own (settings_window.cpp: PCSX2's SettingsWindow class with the pages a
                          game has), with what they call of the rest of PCSX2's frontend (stand_ins.cpp,
                          pcsx2-qt/MainWindow.h, found before PCSX2's) and of the core (host_interface.cpp)
tests/unit/               unit tests of the build-time tools, and of rules that need nothing of PCSX2 (host_tests.cpp:
                          when the pointer hides over a game, host/pointer_hiding.h, and when the notice of new code
                          shows, host/new_code_notice.h; wizard_tests.cpp: what a file of C++ includes,
                          wizard/include_closure.h, which records of sessions a compile merges, wizard/merge_plan.h,
                          and how a newer PS2Native is told and put in place, wizard/newer_release.h, put_in_place.h)
tests/module/             what a module defines for itself, tested (stack_probe.cpp: its __chkstk)
tests/disc/               a small disc of our own in three formats, for the runtime's reading of a disc (disc/formats)
tests/                    CTest registration for programs booted on the core, the driver script, the recorded
                          baselines; recompiles the test programs into the build tree and links them into the host
tests/programs/           our own test programs, in assembly for core's assembler: selfmod (rewrites its code), bench,
                          timeout (a delay loop that PCSX2 does not run), countcarry (the count register's addition,
                          32 bits wide since PCSX2 corrected its recompiler), loader (loads the two programs in loader/
                          itself, over the same addresses, as a game of several executables does), overlay (copies two
                          routines in turns to one address outside its executable, as Jak and Daxter loads code: ADR 0057),
                          levels (loads two levels' code in turns over functions of its own, as Ratchet & Clank 2 does:
                          ADR 0091), vuwait (hands data register by register to VU0's micro programs, which wait for
                          each piece in every kind of loop a run can let pass at once: ADR 0091), samestart (has in one
                          place the words of the program in samestart/, at the same addresses, as Jak II's code has its
                          movie player's, and never loads it: ADR 0091), revisit (changes a compiled function's words
                          and calls it again, its delay slot too: ADR 0093), branches (the branches and jumps the
                          console-recorded tests leave out, taken or not, with their delay slots: ADR 0094), entries
                          (calls a function whose labels hand their blocks to the interpreter, entered from the
                          dispatcher at each: ADR 0094); a program a test may load is assembled at 0x00200000, or where
                          a line "# base:" in it says
tests/sdk/                C test programs built with ps2sdk (prebuilt in bin/), their sources, what stock PCSX2 prints
tests/games/              controller scripts for runs of a game (button presses we wrote; nothing from a game)
scripts/windows, linux    build and test entry points
assets/                   branding/ (the logo, the icons, the colours; its README says which to use where) and
                          ps2n.rc (the icon of the Windows executables)
docs/                     brief, assessment, decisions (adr/), proof-of-concept log, game log, Phase 3 report, Phase 4
                          proposal and log (app-log.md); and the website,
                          which GitHub Pages serves from this folder: index.html, 404.html, .nojekyll, site/
                          (site/README.md says what belongs to it and where each of its numbers comes from)
version.txt               PS2Native's version (0.4), which the build gives the programs as ps2n_version.h (ADR 0042;
                          not VERSION: the root is on the include path, and Windows would find it for <version>)
build/, deps/             build trees and downloaded dependency packages; git-ignored
```


## Build

Build: `scripts\windows\build.ps1` (add `-Reconfigure` after changing any
CMake file). It enters the Visual Studio developer shell by itself.
`-Pcsx2Source <dir> -BuildDir build\<name>` builds against another PCSX2
source tree in a build tree of its own (and `test.ps1 -BuildDir` tests
it): to try a newer PCSX2, or a change someone made to PCSX2
(`build.sh --pcsx2-source` on Linux). A change of the session's own to
PCSX2 is tried so, on a copy of the submodule in the build tree, never in
the submodule (`build\measure\vif-trial.ps1` is one such trial). A change
the maintainer has decided PS2Native carries (ADR 0050) is a patch in
`patches\pcsx2`: when a tree is configured, each file a patch changes is
copied into it (`ps2n-pcsx2\src`), the patches are applied to the copies,
and PCSX2's targets compile the copies in the place of the files they came
from (`cmake/ps2n-pcsx2-patches.cmake`; a patch that does not apply, or
changes a file no target compiles, a header among them, stops the
configuration). Every tree has them but the one stock PCSX2 is timed on:
`build.ps1 -Pcsx2Patches off` (`build.sh --pcsx2-patches off`) builds PCSX2
as it is, but for a change that only lets its source compile here and whose
header says so (`patches/pcsx2/README.md`), and the build tree remembers it. `ps2n-host -help` says in its
second line which a runtime has, and a release's `licences` folder carries
the patches. So in every other tree the tests' "stock" configurations run
PCSX2 with PS2Native's changes: a change that would alter a result of a
run is not one to carry this way without the maintainer's word on that
too. Three do so far. With change 0005 (ADR 0087) a VU0 micro program
starts with the current status flags, as on the console, and the tests'
"stock" configurations print the console's line where PCSX2 itself does
not (`tests/ps2autotests-known-differences.cmake`); with 0006 (ADR 0088) a
masked unpack past the end of a VU's memory writes what its masks say; and
with 0008 (ADR 0105) such an unpack writes zero as a vector's last word
where PCSX2 writes what a register happened to hold.

A change the session is trying, not yet decided, is a patch in a folder of
its own in the build tree (`build\measure\pcsx2-trial\<set>`), given to a
tree by `build.ps1 -Pcsx2Trial <folder>` (`build.sh --pcsx2-trial`; `none`
takes it away, and the tree remembers it). Its patches are applied after
`patches\pcsx2`'s, exactly as they would be if they were kept, and named
`trial:<name>` among the runtime's changes (`ps2n-host -help`, second line).
The configuration refuses one in a tree without PS2Native's changes, one
named as a kept patch, and one whose header says stock PCSX2's tree is built
with it; `kit.ps1` and `kit.sh` refuse a tree that has one, and
`runtime-profile.ps1 -Pcsx2Trial` (`runtime-profile.sh --pcsx2-trial`) gives
the count tree the folder explicitly, `none` unless it is asked for, so a
release's profile of play is never counted with a trial's changes (ADR
0078). A patch is made from two copies of the files with LF line endings,
the original and the changed: the submodule's checkout on Windows has CRLF,
and the patches in `patches\pcsx2` have LF.

Whatever `-BuildDir` it is given, `build.ps1` first builds the tools tree
every other tree shares, `build\tools-windows` (`build/tools-linux`: the
recompiler and its unit tests), from the sources as they stand. A trial
tree built from other sources, an older version's files checked out for it,
so rebuilds the recompiler that every tree, `build\kit` and the maintainer's
game folders take from there. Once the sources are given back, build the
tools again at once (`build.ps1 -ToolsOnly`, `build.sh --tools-only`): on
2026-12-04 a recompiler built from 0.6's files went into the maintainer's
PS2Native folder, and was found by comparing that folder with the download
before any game compiled with it (docs/app-log.md, 0.7). The link stamps
its time into a program: built again from the same sources, the recompiler
differs from the one before in those bytes alone.

## Test

Test: `scripts\windows\test.ps1 -Bios <BIOS image>`, optionally
`-Filter <regex>`. The BIOS is the maintainer's `SCPH-70004` dump in
`Documents\PCSX2\bios`. Tests are skipped, not passed, without one.

## Timing and profiling a run

### Frame times during play

Give `scripts/windows/game.ps1` a `-Pace <file>` or
`scripts/linux/game.sh` a `--pace <file>` to keep the usual 300-frame
record and print a `ps2n-host: frame pacing:` line at the end of the run.
Use `-PaceFrom 59700 -Frames 64500` (Linux `--pace-from 59700 --frames 64500`)
to time the 4,800 intervals between those boundaries. The pace file still
starts at boot. In `time-games.ps1` and `time-turns.ps1`, `-FramePacing`
adds the figures to each result and writes a `.pace.txt` beside each run's
log. Older runtimes can write the file without reporting percentiles.

The CPU thread timestamps the start of each emulated frame. A replay without
a window runs uncapped. A game can draw fewer distinct pictures, and the
display can present them at different times. Compare runs with the same
renderer, speed limit, VU thread, inputs and starting modules. Keep a first
visit to a level separate from a replay with that level already compiled.

- `p50_ms`, `p95_ms`, `p99_ms` and `p99_9_ms` use the nearest rank, rounding
  the rank up. Smaller values mean shorter waits.
- `low_1_fps` and `low_0_1_fps` are 1,000 divided by the mean duration in
  milliseconds of the slowest 1% and 0.1% of the intervals. The sample
  counts round up. Read `low_1_n` and `low_0_1_n` alongside them, especially
  on short runs.
- The last partial stretch counts too. `longest_at` is the frame ending
  the longest interval. `skipped` counts interruptions by the menu, a
  scripted compile, a module swap or a reboot, and nonpositive intervals.
  Ordinary stalls count in full. Without a positive interval the summary
  says `unavailable`.

`-ConsolePaceFrom <n>` (Linux `--console-pace-from <n>`) holds a run
without a window to the console's pace from frame n on, by PCSX2's frame
limiter as a window has it, and lets it run as fast as it can before that.
The limiter's first wait is a whole frame, so the interval that ends at
frame n + 1 is longer than the rest: give `-PaceFrom` n + 1. Each interval
is measured after the limiter's wait, where the frame has gone to the GS
thread: at the console's pace it is one console frame, and a longer one is
a frame handed on late. `-PaceIntervals <file>` (Linux `--pace-intervals
<file>`) writes every interval measured, one line to a frame: the frame it
ends at and its milliseconds. ADR 0094 counted Ratchet & Clank 2's late
frames so (`build\measure\g94\batch-cp.ps1`).

### Timing and CPU profiles

Speed: `scripts\windows\bench.ps1 -Bios <BIOS image> -Repeat 3` runs
`tests/programs/bench.s` under each configuration and prints the times.
A run that is timed is kept on the processor's fast cores (`ps2n-host
-fast-cores`; `bench.ps1` and `game.ps1` pass it): left to Windows, the
same run takes up to twice as long the next time. `game.ps1 -TimeProfile`
(`ps2n-host -profile`) writes where the CPU thread's time went, by kind
of code and by function, into `profile.txt` among the run's files; for
the compiled code also by kind of generated line, its FPU's lines by
instruction, and its hottest
instructions by function and offset, to read beside the function's
disassembly (`llvm-objdump --disassemble-symbols`, in the Visual Studio
install's `VC\Tools\Llvm\x64\bin`); for the runtime and PCSX2's core, their
200 lines with most of the samples and their 60 instructions with most, as
function and offset (ADR 0077). Where a hot function lies can decide its
speed: the vector units' interpreter took 5% longer on a first session at one
place than at another, the same code (ADR 0077), and it is now pinned (48
bytes past a 64-byte boundary, its loop's head aligned). After a change to
the interpreter, a first session is timed with it at the four places within
64 bytes (`PS2N_VU_INTERP_PREFIX`, given to a trial tree's build through
clang-cl's `CL` variable, the file touched so that it alone compiles again:
`build\measure\vuplace-a.ps1`), to see that the place kept is still a fast
one. A trial tree is the release's runtime alone: `build.ps1 -BuildDir
build\measure\<tree> -Module on -RuntimeLto on -RuntimePgo use
-RuntimePgoData build\pgo\runtime-windows.profdata -Game none -GameMore
none -GameCapture none -Bios none -BiosCapture none -VuCapture none
-VuSelftestCapture none -IopCapture none -IopSelftestCapture none -Wizard
off` (ADR 0077's, `tree-p07`, was deleted after it).

The interpreters' own ways to go faster (ADR 0080: the VU's steps and the EE's
by functions of their own, each going on to the next; the VU's upper
instructions' steps made for their modes, VU1's that write x, y and z and
update no flag for that too (ADR 0095), and two steps by one function; the
EE's blocks going on to the block that followed them) can each be put back as
they were, in one build: `ps2n-host -interpreters reference` (all of them),
`reference-ee`, `reference-vu`, `generic-vu` (the VU's steps each by its own
function, none made for modes or pairs), `unpaired-vu` (none made for pairs);
`game.ps1 -Interpreters`, `time-turns.ps1` side option
`+arg:Interpreters:<way>`. So one build times each against the reference, in
turns, and holds it to the reference (`build\measure\first80-gate.ps1`: the
four timed sessions as first sessions, both ways, every fingerprint, sync
point, count and capture the same). `ps2n-host -vu-step-counts <file>`
(`game.ps1 -VuStepCounts`) writes how often the VU interpreter carried out
each kind of step, two kinds one after the other, and the upper instructions'
steps by their modes. A build without a profile of play takes the interpreters
as they were 27% longer on Jak and Daxter's first session than 0.8's release:
the gain of a change to the interpreters is measured in the end on runtimes
built with profiles counted anew from their own code.

On Linux `ps2n-host -profile` (through
`tests/guest_test.cmake -DPROFILE=1`) says it by kind of code and by
function, without lines, a sample for every millisecond the thread ran,
and names what called each of the system's functions, with where in the
host's file the call returns to (`llvm-symbolizer --inlines -e` the host
says what was compiled into there); to see what the two systems' compilers
make of one generated file, compile it for both on Linux (`clang
--driver-mode=cl --target=x86_64-pc-windows-msvc` with a Windows folder's
options; docs/app-log.md, "Linux's speed"). Over the level run, two builds of
the same code, or the same build an hour apart, can differ by a second:
a change worth less than that does not show, and a ratio needs a stock
run timed beside it. `docs/game-log.md`, "G5" and "G6", has what was
measured. `game.ps1 -Marks 6600 -ProfileFrom 6600` notes the time at
chosen frames and profiles from one on: the level run's startup apart
from its play ("G10"). Profile-guided optimization of the generated code:
`build.ps1 -Pgo generate`, a run with `LLVM_PROFILE_FILE` set (the level
is trained on `tests/games/killzone/level1-train.pad`, not the timed
script), `llvm-profdata merge` (in the Visual Studio install's
`VC\Tools\Llvm\x64\bin`), then `build.ps1 -Pgo use -PgoData <file>`; the
counts stay in the build tree, and are made again after the generated
code changes ("G10", "Profile-guided optimization"). `build.ps1 -Lto
thin` links PS2Native's own code (the generated code, the runtime) with
link-time optimization, PCSX2's code compiled as before; it gave nothing
over the level run, and `-Lto off` is how the build is used ("G10",
"Link-time optimization"). What the vector units run: `game.ps1
-VuReport` (`ps2n-host -vu-report`) writes `vu-report.txt` among the
run's files (what was written into each VU's micro memory, where, with
how many contents, where programs were started, how long each ran), with
the counts frame by frame and the contents written beside it, which are
the game's and stay in the build tree ("G11"). What the IOP runs:
`game.ps1 -IopReport` (`ps2n-host -iop-report`) writes `iop-report.txt`
(how much IOP time passed and how long the host took for it, how often
the IOP's memory was written, which modules its kernel listed where and
when, and, under PCSX2's IOP recompiler, how many blocks it formed in
each), with the counts frame by frame beside it ("G12"). How much host code
each kind of generated line became: `ps2n-host -code-size <file>` (from
the host's own debugging information; no machine, about 20 s). To try a
change to a header on one generated file, compile that file alone with
the flags `build\windows-clang\build.ninja` gives it (without `/Yu` and
`/Fp`) and an include directory searched first, into a scratch folder
outside the build, and read `llvm-size -A` of the object. `game.ps1 -CallSites off` times one
build with calls through a register sent to the runtime's dispatcher.
A game's folder as users get it (the speed step, ADR 0043): copies made
with `make-game.ps1` into `build\measure\<kit>\games` (`-LineTables`
compiles the modules with line tables, for `-TimeProfile` to name their
functions and lines; `-ExtraFlags` and `-ExtraLink` try other compiler and
linker options; all three for measurements only), a session of the
maintainer's run again from a copy with `game.ps1 -Runtime
<copy>\ps2n-host.exe -Replay <session> -Marks 1`, in turns with
`-Config stock-jit`; `build\measure` keeps the scripts (`replay.ps1`,
`variant.ps1`, `flags.ps1`, `relink.ps1`, the batches) and
`results.txt`. Batches run on a desktop of their own
(`build\measure\hidden.ps1`), one at a time. `game.ps1 -FunctionsRan`
(`ps2n-host -functions-ran`) writes the compiled functions a run ran, for
`lld-link /ORDER`, and `ps2n-host -iop-functions-ran` the IOP's compiled
blocks it ran, those it ran most first (ADR 0097); a module made to count what of its code runs (compiled
with `-fprofile-generate`, linked with LLVM's profile runtime and
`runtime/module_counts.cpp`, as a game's folder makes it: ADR 0045) has
its counts written by the host at the run's end (`ps2n-host -module-counts
<dir>`, with `-modules <dir>` to load such modules from elsewhere than
beside the host). `game.ps1 -SampleProfile`
(`ps2n-host -sample-profile`) writes the profiler's samples of the modules
(made with `-LineTables`) as a sampled profile for clang's
`-fprofile-sample-use`: tried on 2026-11-21, it gave nothing that shows
(docs/app-log.md, "A profile sampled while the game plays, tried").
Clang's `-mllvm -sample-profile-check-record-coverage=100` says how much
of a sampled profile a file's functions took.

## The runtime itself: link-time optimization and a profile of play

The runtime itself (ADR 0046; docs/app-log.md, "The runtime itself"):
`build.ps1 -RuntimeLto on` builds `ps2n-host`, PCSX2's core and what
PS2Native adds to it, with link-time optimization, as PCSX2's own releases
are built (`build.ps1` otherwise leaves it out); `-RuntimePgo generate`
builds it to count what it runs, in a tree without the wizard (a run then
writes its counts where `LLVM_PROFILE_FILE` says), `llvm-profdata merge
-sparse` puts the runs' counts together without the functions no run ran,
and `-RuntimePgo use -RuntimePgoData <file>` builds it with them
(`build.sh --runtime-lto`, `--runtime-pgo`, `--runtime-pgo-data`). The
build tree remembers them; `off` takes them out. The modules of compiled
code, the launcher and the wizard's own code are built as before
(`ps2n_not_the_runtime`, `cmake/ps2n-inject.cmake`). The counts come from
playing games and stay in the build tree. At the maintainer's word (ADR
0047) a release's runtime is built with both, so the tree the folder is
made from is: `build.ps1 -BuildDir build\windows-clang-module -RuntimeLto on
-RuntimePgo use -RuntimePgoData build\pgo\runtime-windows.profdata`; the
development tree, `build\windows-clang`, stays without either. The profile
is made again for a release, from the tree released, by
`scripts\windows\runtime-profile.ps1 -Bios <BIOS image>`
(`scripts/linux/runtime-profile.sh`): the runtime built to count in
`build\windows-clang-count`, the training runs of `build\pgo\training.txt`
(one to a line: a name, the disc image, a game's folder whose modules the
run takes, a session to run again or `-`, the frames, and `vu-thread` for
a sixth part where the run is to have VU1 on PCSX2's VU thread, as a game
is played where that thread is on; a session that is timed against stock
PCSX2 never among them) each through `game.ps1
-Modules <game folder>`, and the counts merged sparse; about 10 minutes on
Windows, 18 on Linux under WSL 2, where each game's folder has to be one
made on Linux. A new training run's folder is made from its disc by the
wizard of a PS2Native folder made for it from the tree a release is made
from (`kit.ps1 -Out` elsewhere, `kit.sh --out`), then moved among the
others: the measurement folders' own programs (`build\measure\kit15`,
`build/kit-measure`) are 0.2's, their wizards make modules for an old
runtime, and only their game folders are brought up to date by each
release (ADR 0065, Primal's boot; `build\measure\primal-boot-65.ps1`).
The runs count alike. Weighed, the four plays ten times the first sessions
and the boot, gave nothing that ten rounds could show on compiled play; the
plays alone made a first session 15% slower (ADR 0071;
`build\measure\release-06-profile.ps1`).
The build gives the compiler a copy of the profile named
after what it holds, so a profile made again under the same name is
compiled with (what was compiled with two profiles does not link). `kit.ps1`
and `kit.sh` say how the tree's runtime was built, and warn when it is not a
release's. Stock PCSX2 is timed built as its releases are, on the runtime of
a tree of its own with link-time optimization, no profile and none of
PS2Native's changes to PCSX2's code (`build.ps1 -BuildDir
build\windows-clang-stock -Module on -RuntimeLto on -RuntimePgo off
-Pcsx2Patches off`; built with link-time optimization it takes 1.5 to 4%
less time than built as the trees are by default), never on the runtime
with the profile. Every run of `ps2n-host` has VU1 on the CPU thread, stock
PCSX2's too, so that runs repeat; PCSX2's own default where there are three
cores or more is its VU thread ("MTVU"), which `game.ps1 -Config stock-jit
-Pcsx2VuThread` (`ps2n-host -pcsx2-vu-thread`, `-DPCSX2_VU_THREAD=1`
through `tests/guest_test.cmake`) switches on, for timing stock PCSX2 as
its users mostly have it (ADR 0050). Until 2026-12-11, with a runtime
built with link-time optimization, the comparisons of two runs of
`dma/vif/stcycl` were disabled, for a defect of PCSX2's that made its runs
differ there; PCSX2's own correction, carried as change 0006 (ADR 0088),
ended that, and a program whose runs do not repeat in such a runtime would
be listed in `tests/same-as-stock-known-differences.cmake` again.
`build\measure\rpgo.ps1` is the trial that measured both,
`build\measure\batch26.ps1` the measurement as 0.2 has it.

**Two builds of one source are not one program** (ADR 0104). The profile of
play counted twice is the same to 99.99%, and the compiler still places a
few blocks otherwise, or chooses another register, in half a dozen stretches
of the hot part each time. Most of that changes nothing that can be timed;
one build of ADR 0103's commit was 0.9% slower in Ratchet & Clank 2 than six
others, and the dispatcher (`ps2n::ee::dispatch`) was the one stretch it
alone had otherwise, two blocks of three instructions in the other order.
Moving the hot part as a whole, filler before it, changes nothing. So:

- a difference under 1% between two builds is not a property of their
  sources: it is settled by one program with a switch (the sides of
  `build\measure\play102\proto102.ps1` take a `programs\<name>\env.txt`),
  or by several builds of each side;
- a build that is to go to the maintainer's folders or into a release is
  timed in turns against the one it replaces, from a folder compiled
  beforehand (Ratchet & Clank 2's first level is where the slow build showed;
  Killzone's first fight did not show it), and built again from another count of the profile where it is slower
  with nothing in its source to say why;
- `build\measure\left104\hotfn.sh <one> <other> <from> <to>` says in which
  stretches of the hot part two builds are other instructions (their
  programs and debug information kept in `build\measure\left104\programs`),
  and `pad104.ps1` links a tree's objects again with the hot part moved.

## The compiled code in modules of its own

The compiled code in modules of its own (Phase 4, steps P4.1 and P4.2):
`scripts\windows\build.ps1 -BuildDir build\windows-clang-module -Module on`
with the main tree's game settings builds everything the host would hold
compiled into four modules beside `ps2n-host.exe`, one for each kind of
code (`ps2n-game.dll`, the programs' EE code; `ps2n-bios.dll`;
`ps2n-vu.dll`, the micro code; `ps2n-iop.dll`), which the host loads when
it starts (`runtime/game_module.h`); what crosses between them is
`runtime/include/ps2n/module.h`. A module is compiled with PS2Native's own
headers and nothing else, no system header, no standard library, nothing
of PCSX2's (`ps2n/pcsx2.h` gives it `ps2n/pcsx2_layout.h` in their place),
and linked with the host's import library and nothing else; what the
compiler asks of a C runtime it defines itself (`_fltused`, and
`__chkstk`, which a function whose locals take more than a page calls:
`runtime/module_entry.cpp`). So a header
the generated code includes takes PS2Native's own headers, `<stdint.h>`,
`<stddef.h>` and the SSE intrinsics' headers, and nothing of PCSX2's but
through `ps2n/pcsx2.h`; a field of PCSX2's that compiled code comes to use
goes into `pcsx2_layout.h` and its check, `runtime/pcsx2_check.cpp`. Inline
assembly goes into `ps2n/asm.h` and no other header (ADR 0073, "What an update
compiles again" below; `unit/wizard` looks). `test.ps1` and
`game.ps1` take the same `-BuildDir`. Without `-Module on` the code is
built into the host as before. `-Module imports` (in a tree of its own,
`build\windows-clang-imports`) compiles the code as for a module and
links it into the host all the same: what reaching the core through the
import table costs, alone. What it costs is in
[docs/app-log.md](app-log.md), "P4.1" and "P4.2".

## The PS2Native folder, a game's folder and the wizard

What a computer with nothing else installed compiles and plays a game
from (Phase 4, steps P4.3 and P4.4): `scripts\windows\kit.ps1` puts it
together in `build\kit` from the module tree, LLVM's own release (ADR
0030; fetched into `deps\llvm-22.1.3` when not there, its SHA-256
checked) and Visual Studio's redistributable C++ runtime (ADR 0031); its
one command, `make-game.ps1 -Image <disc image> -Bios <BIOS image>
[-Title <name>] [-More <names on the disc>] [-Captures <folder>] [-Play]`
(`scripts\windows\kit\`), makes the game into a folder of its own there,
`games\<name>`, that plays it: `<name>.exe`, the launcher
(`host/launcher.cpp`), starts the runtime beside it with `settings.txt`
(`ps2n-host -settings`, one option to a line, `%GAME%` the folder; the
runtime started with no options reads it by itself), which writes each
session down in the folder's `sessions` (`-sessions`) and names the
window (`-title`); `last-run.log` has what the runtime said, and the
launcher says why in a message box when it could not play. It takes the
game's executables from the disc image, in any format PCSX2 plays, through
the runtime (`ps2n-host -disc-extract`, PCSX2's own readers; a `.cue`
stands for the image it names; step P4.8), and the
next time it runs compiles what the folder's sessions had to interpret
too. `game.ps1 -Runtime <folder>\ps2n-host.exe` runs a packaged game as
it is, a session again among them. Run it from the folder with nothing
but Windows on `PATH` to check that it needs nothing else; what it makes
stays in the build tree, as everything made from a game does. The
wizard (P4.5) does the same in five steps: built with `build.ps1
-BuildDir build\windows-clang-module -Wizard on` (Qt from PCSX2's
dependency package), it goes into the folder's `runtime` with Qt and its
plugins (`runtime\wizard-files.txt` lists what a game's folder leaves
out), and `PS2Native.exe` at the folder's root starts it. It finds a
disc's executables itself (`ps2n-host -disc-executables`), each compiled
unless the user leaves it out, writes the game's
own settings file and patch file into its folder's data, and makes the
folder with `-packaged`: the runtime then takes the game's settings from
that file, over the defaults the wizard showed, which are the runtime's
too (`host/game_settings.h`, `ps2n::game::SetDefaults`), and refuses to
start when the file sets what PS2Native fixes (`kFixedSections`,
`kFixedKeys`, the list the wizard keeps out of it; step P4.8). Where
PCSX2 is not installed, its settings step offers to fetch PCSX2's archive
of patches, or to take one the user gives, kept in the folder's
`patches\` (ADR 0036). `kit.ps1` writes `licences\`, the licence of
everything the folder carries and where its source is
(`licences\README.txt`; Qt's notice made from the SBOMs in PCSX2's
dependency package, with the texts of Qt's source, fetched into
`deps\qt-<version>-licences`); the folder for others is made with
`-Out` into a folder of its own, from a tree committed and pushed. A game's
folder, whichever made it, also has a copy of the toolchain, Qt and
`ps2n-remake.exe`, and `make.txt`, how its modules are made (step P4.6,
ADR 0034; with `cop2-full-sync=on` where PCSX2's GameDB has the game played
with the full VU0 sync, ADR 0046, `cop2-flag-hack=off` where the game's
settings or PCSX2's GameDB over them switch the mVU flag hack off, and
`fpu-full=on` where they have the EE FPU's clamping mode Full, ADR 0069:
what the recompiler decides the game's COP2 instructions with and makes its
FPU instructions for, as the runtime plays it; the wizard's update gives an
older folder the line where
PCSX2's GameDB has it; and `vu0-clamp=` and VU0's clamp mode, `none`,
`normal`, `extra` or `extra-sign`, the one they play it in, which its VU0
instructions are made for, ADR 0097: the wizard's update gives every older
folder the line, from PCSX2's GameDB and the folder's own settings file): when a session ends, its launcher starts `ps2n-remake`, which
merges what the sessions met into the folder's captures and, when that is
more than the modules were compiled from (`work\compiled-from.txt`),
compiles only what changed ("What an update compiles again" below) into
`work\next-<time>`, in a window of its own in front, with how far it has
got and Later, which closing it is too (ADR 0040; `work\remake.log` says
what each run did); the launcher puts those modules in place at the next
start. A session also writes the compiled functions it ran
(`functions-ran.txt`), which the compile adds to the folder's
(`captures\functions-ran.txt`) and links the game's and the BIOS's
modules in that order (ADR 0044: `/ORDER` on Windows,
`--symbol-ordering-file` on Linux), a session that ran new ones having
the modules linked again; and the IOP's compiled blocks it ran, those it
ran most first (`iop-functions-ran.txt`), added to the folder's likewise
(`captures\iop-functions-ran.txt`: its first session's order, each later
session's new blocks after it), by which the IOP's module is linked (ADR
0097). Once for a game, after a session of at least
3 minutes of the game's own time (9,000 frames where the console shows the
game at 50 frames a second, 10,800 at 60: the runtime writes a session's
`frames-a-second` down when it ends, ADR 0047; a session written down before
it did is taken for one at 60), `ps2n-remake` then compiles the game for how its
user plays it, in the same window (ADR 0045): the modules compiled to count
(`work\count`), the session run again with them, up to its first 10 minutes
(ADR 0109), by the folder's runtime without a window (`-modules`, `-module-counts`,
`-progress`; the session's memory cards, NVRAM and settings copied into
`work\count\run`), the counts merged by the toolchain's `llvm-profdata`,
and the modules compiled again with them (`work\objects-profiled`, then the
folder's objects), the counts kept in `captures\profile.profdata`, which
every compile after takes. Later puts it off to another session's end; a
game started meanwhile stops it (`work\stop-profile`); when it fails,
`work\count\failed.txt` says why and it is not tried again. A game's folder
made with an earlier PS2Native is brought up to date by the wizard (ADR
0048; `wizard/update_window.cpp`, `BringUpToDate` in `wizard/package.cpp`):
"Games made earlier..." in its first step lists the games of the folder's
own `games` and of any folder added, and gives those ticked this
PS2Native's runtime, launcher and toolchain; `programs.txt` in a game's
folder says which PS2Native's its programs are (the version, and a
fingerprint of the runtime and toolchain they were copied from; a folder
`make-game.ps1` made says nothing, and is listed as an earlier one's). What
the newer programs change of the game (ADR 0072) is compiled again there and
then, one game after the other (ADR 0100), by the folder's own recompile
without a window (`ps2n-remake --now`, which writes on its output what
`--paused` does, below), the wizard's window showing how far it has got. Stop,
or the window closed, asks it to stop (`work\stop-now`), what it compiled
kept; that, and whatever could not be compiled, the folder compiles before its
next start, in its own window, saying why (`work\brought-up-to-date.txt`).
Where that is the game's own code and the folder had its counts, it counts
once more after a session (`work\count-again.txt`). A folder added in the
window is remembered (`wizard/own_settings.h`, with whatever else the wizard
keeps for its user). For checks, `ps2n-wizard --update <folder>` brings folders
up to date without a window and compiles nothing, a line written for each game,
and `--updates <folder> --shots <folder> [--auto]` opens the window and saves
it as a picture, with `--auto` brings what it lists up to date and compiles it.
What the wizard remembers for its user, the folders they added among it, no
check reads or writes: each has a file of its own for it, or the one
`--settings <file>` names.

The wizard plays a new game's opening by itself and compiles what it met
(ADR 0080; `wizard/opening.cpp`, its rules in `wizard/opening_plan.h` with
unit tests). After the recompile, and before the folder is packaged, the
kit's runtime runs the game from boot with the recompile's modules
(`-modules`), out of sight: on Windows on a desktop of its own
(`ps2n-opening`). It runs on copies in `work\opening\run`: the BIOS images,
the game's settings and patch files, and two memory cards formatted empty
(folder cards, each `_pcsx2_superblock` the first block of a formatted 8 MB
card). VU1 is on the CPU thread, the picture drawn with Vulkan; START is
pressed at frame 600, then CROSS and START in turn every 300 frames (`-pad`).
It ends at 10,800 frames or 270 s, sooner where it has met nothing new for
2,400 frames past frame 4,800 (`-progress-met`, whose progress line counts
the code met), or at Skip (`-stop-file`). What it met is written down as a
session's is, into `captures\opening-<time>`, which `mergeCaptures` takes
before the sessions. An incremental compile then links modules into
`work\opening\modules`, which take the recompile's place. A watchdog ends a
run silent for 90 s (150 before its first progress line) or past its time
by 60 s. Where the run or that compile fails, the captures, `merged.txt`,
`functions-ran.txt`, `iop-functions-ran.txt` and `work\compiled-from.txt` are put back from
`work\opening\before`, and the folder is as made from the disc alone. Only a
folder no session has been merged into runs it. `ps2n-wizard --no-opening`
leaves it out: for checks, and for a first session compared with a release
before it, whose folders had no opening.

A new game's folder gets two memory cards, formatted and empty (ADR 0105;
`wizard/memory_card.h`, written by `WriteCards` in `wizard/package.cpp` where
the folder has none: `data\PCSX2\memcards\Mcd001.ps2` and `Mcd002.ps2`), as the
opening is played with. PCSX2's own new cards are not formatted, and so were a
folder's until then: a first session began with the game's "not formatted"
screens, which the opening had not met, and a game that does not format a card
stopped there. They hold what the PS2's own code writes when a game has it
format an 8 MB card, each page with its error correction (held to a card DOA 2
had formatted), and nothing of any game. A folder brought up to date keeps the
cards it has.

A game compiles at the menu over it, at the player's word, what the session
has met that is not compiled yet (ADR 0082; `host/compile_at_menu.cpp`,
`ps2n-remake --paused`). The menu offers "Compile new code" where the session
has met code no module in use has (the EE's pieces recorded for the next
compile, the plans and IOP blocks run interpreted). Chosen, with the machine
held as the menu holds it:
- **The record:** what the session met so far is written down into a record of
  its own, `captures\paused-<time>`, the five files a session writes (written in
  `work` and moved there whole). The folder's merge takes it among the sessions,
  in the order of their times. Not into the session's own folder: a session
  named in `merged.txt` is not merged again, and its whole record, written when
  it ends, would be left out. Nor is that folder merged or named while the
  session is played: it holds none of its record then, and the merge takes a
  record only once one of its files is there (`wizard/merge_plan.h`). 0.10
  named it at the first compile at the menu, and so passed over what the
  session met after the last one (ADR 0084).
- **The compile:** the folder's own, without a window, writes what it does on its
  output (`stage <what>`, `progress <done> <total>`, `ready <folder>`,
  `nothing`, `later`, `failed <why>`), which the menu shows, and links the
  modules into `work\next-<time>`. Cancel, or Esc, asks it to stop
  (`work\stop-paused`); what it compiled is kept. It is run with everything it
  starts in a job object on Windows, a process group of its own on Linux
  (`host/child_process.cpp`).
- **The switch:** the modules linked are loaded beside those in use, which stay
  loaded until the game ends, and put in their place (`SwapGameModules` in
  `host/main.cpp`): the EE's provider puts in use, in the place of each image it
  had in use, that image of the new modules (`ee::ReplaceImagesInUse`), the
  record of the blocks PCSX2 would have formed kept as it is and the frames of the
  code replaced left; the vector units' and the IOP's providers give the blocks
  they have met the compiled code there is now (`SetImages`). The run goes on as
  it would have, and a session in which the player compiled so runs again as
  itself.
- **After the session:** its own record is written whole, what was compiled at
  the menu included (the VU's plans that ran interpreted, the IOP's blocks marked
  so, the EE's block starts carried to the new images). The compile after it
  compiles only what came after the switch, and the launcher puts the newest
  modules in place at the next start, as before.

For checks: `ps2n-host -swap-modules <frame> <folder>` loads the modules of a
folder at a frame and puts them in place (`game.ps1 -SwapModules
'<frame>=<folder>'`); `-compile-at <frame>` does at a frame what the menu's
item does, without the menu, in the game's folder the runtime is in
(`game.ps1 -CompileAt <frame>`). A check of a session's end makes the session's
folder before the run, as the runtime makes it at a session's start, and puts
the run's record into it when the run has ended
(`build\measure\merge84-check.ps1`). Made only after the run, as ADR 0082's
check made it, the folder hid ADR 0084's defect.

A game compiles what it meets for the first time while it is played, and plays
it compiled from then on, without being asked (ADR 0102, ADR 0103, ADR 0104;
`host/compile_beside.cpp`, its rules in `host/beside_plan.h` with unit tests;
`ps2n-remake --more`, `wizard/more.cpp`). In a window, where the game's folder
can compile and the computer has processors to spare. There are two compiles,
each one at a time, the second beside the first:
- **First, what the interpreters spend their time in** (ADR 0103). At a
  reading of what the interpreters carried out (every 30 frames,
  `WatchNewCode`), where that was 1% or more of the EE's cycles or of the
  vector units' blocks, or 5% of the IOP's blocks, and still is a second and a
  half later:
  - of the EE's code that no compiled code was made from, the blocks its
    interpreter carried out some two hundred times over since the first of
    those readings, those with the highest counts, as far as they hold nine
    tenths of what it interpreted since and as far as 1,000 instructions go to
    each processor of the compile (`ee::MarkHot`, `ee::TakeHot`; the choice in
    `ps2n/hot_blocks.h`, with unit tests), and with each the block compiled
    code needs right after it: nine tenths of what the interpreter carries out
    of a level's code is a twentieth of that code;
  - the plans of micro code and the shapes of the IOP's blocks met since the
    last time.

  It is in use a second or two after it was taken, five to eight on a slow
  computer. And again two readings after the one before is in use, for as long
  as what is left is worth it. A taking of nothing but a plan or a block or two
  of a processor whose interpreter is not what was worth it is given back.

  **And what a level goes on to meet** (ADR 0104): while no compile of all the
  code runs or is owed, a tenth of that part of the EE's cycles is worth such
  a compile (0.1%, `BesidePlan::kWorthEeLater`), and what it is given has to
  come to a tenth of what it has to otherwise (0.05% of the EE's cycles since
  the counts began, `kHotWorthLater`). A level meets code for as long as it
  is played, a few dozen blocks at a time that each run hundreds of times a
  frame: under 1% at every reading, 0.2% of the EE's cycles in Ratchet &
  Clank 2's first level, and 1 to 2% of the CPU thread's work wherever it
  runs. No compile of all the code is owed after such a compile: its blocks
  stay in their module. Which measure a taking is of goes by what it holds,
  not by the reading it fell due at (`BesidePlan::LesserTaking`): blocks that
  hold as much of the EE's cycles since the counts began as the first
  measure asks of a taking (0.5%) are that measure's, and all of their code
  follows. A burst of new code that is over before the moment to settle has
  passed leaves a reading under 1% and a level's hot code all the same (Gran
  Turismo 3's first minute: half a second at 16%, and 1,081 blocks in the
  three takings after it).
- **Beside it, all of the EE's code met** since the last time, as it was in
  memory together (`ee::overlays::TakeNew`; ADR 0102), where the EE's
  interpreter is what is worth a compile, or blocks were compiled by themselves
  since by the first measure; five seconds apart. Half a minute's compile for
  a level on eight efficiency cores, minutes on a slow computer. Its images
  are looked at first when they come, and take over the blocks that were
  compiled by themselves (`ee::AddImages`), one they cannot carry out too: a
  block cut short where code given at an earlier taking begins is interpreted
  from then on (left so: 26 blocks, 0.07% of what is interpreted, in a
  settled level of Ratchet & Clank 2; ADR 0104).
- **Either:** after three in a row that failed, none of that kind in that
  session, and none once the modules loaded so in a session come to 1 GB.
  Where the runtime has nothing to give, it is asked again two seconds later
  for the first (what there is changes from one second to the next, and asking
  costs next to nothing), and for the second twice as long after each time in
  a row, from 5 s up to 80 s; one that is owed does not wait that out. Less
  than those parts is left to the compile after the session.
- **What is owed stays owed:** a compile of all the code that failed is owed
  again, after the time a failure leaves; and one that was under way or owed
  when the game stopped both to compile at the menu is owed again when the
  game goes on, unless that compile put its modules in place
  (`compile_beside::Stop`, `Replaced`). Otherwise blocks compiled by
  themselves would wait for an image nothing brings (ADR 0104).
- **What is taken** is taken between two frames (`TakeNewCode`,
  `TakeWholeNewCode` in `host/main.cpp`; docs/execution-model.md, "Images
  added while the machine runs"), on the CPU thread, which waits for no other:
  the thread that carries VU1 out lists the plans it makes as it makes them
  (`vu::TakeNew`). A thread of its own, one to each of the two compiles, writes
  it down, as a session's record is written, into
  `work\more-<time>-<n>\record`.
- **The compile:** the folder's own, `ps2n-remake --more <folder> <that folder>
  --processors <list>`, without a window, at the lowest priority. The first of
  the two comes before the other on the processors they share: while it runs
  the game has a file there, `work\more-first-busy`, and the second starts no
  compiler of its own meanwhile (`--yield-to`). Each is kept to those
  processors with everything it starts: the slower cores where the processor
  has four or more of them and three faster ones; otherwise the last third of
  its cores, at least one, where that leaves the game three; where neither,
  nothing is compiled beside the game (`ProcessorsBeside`). It translates
  what was written down and nothing
  else (`ps2n-recomp vu`, `iop` and `compile --outside-only`), compiles the
  files of its modules together, a file of each in turn and as many at a time
  as it has processors (another started as soon as one ends, or as soon as
  the first compile's file is gone: where one compiler runs alone and
  another is to be started, it is waited for 20 ms at a time), and links each
  module as soon as its own files are
  done: the micro code and the IOP's code into `ps2n-more-first`, the EE's into
  `ps2n-more-ee`. It says each on its output as soon as it is there (`ready
  <module>`; `failed <why>`; and `at <ms> ms, ...`, how far it is, which the
  game writes into its log). What a module was made from is deleted once it is
  linked. It is run as the compile at the menu is (`host/child_process.cpp`,
  which on Windows gives a child its own three handles and no other of the
  game's: a record one compile's thread is writing would otherwise stay open
  in the other's `ps2n-remake`), and ends with the game: stopped where the game
  ends or compiles at the menu, and ended by the system where the game ends
  without stopping it (Windows: the job object it is in; Linux: it asks to be
  told of its parent's end, and ends its process group then). One that has
  not ended after an hour is stopped as one that failed. **What was taken for
  a compile that fails or is stopped is given back to the runtime**
  (`compile_beside::Taken::back`), and taken again with the next: after one
  that failed no sooner than a minute later, longer each time.
- **Put in use:** each module is loaded on that thread, on Windows read whole so
  that the game waits for no page of it, and its images put in use between two
  frames beside those there are (`PutMoreInUse`: `ee::AddImages`,
  `vu::AddImages`, `iop::AddImages`). One taking or one module put in use at
  a frame's end, over both compiles, the first one's before the other's: each
  is the CPU thread's time between two frames, and what is left is done at
  the next (`compile_beside::Frame`); a compile's end is noted once all it
  made is in use, and what a compile that failed took is given back at the
  frame its end is noted, whatever else is done there. Nothing in use is
  replaced. The run goes
  on as it would have, and a session in which code was compiled so runs again
  as itself. The EE's and the IOP's code and VU0's micro code are the CPU
  thread's, and are given at once; VU1's micro code is taken by the thread that
  carries VU1 out, where a run of VU1 next begins. Nothing waits for PCSX2's VU
  thread.
- **The notice and the menu** are as they were. The notice shows where the game
  falls behind while such code is at least 0.1% of a processor's work in one of
  the last six half seconds (ADR 0084, ADR 0105), and says then that the code
  is being compiled. "Compile new code" is offered where anything the session
  met is not in use compiled; chosen, it stops a compile beside the game and
  compiles all the session met. What a compile beside the game is not given (a
  block start in an executable the program loads itself, code in a function's
  place: `ee::Stats::new_code_left`) keeps the offer there until the menu or
  the compile after the session compiles it.
- **After the session:** its record holds what it would have held, and the
  compile after it makes the game's modules from it, as before, the same code.
  The folders `work\more-*` are deleted at the game's next start.

For checks: `ps2n-host -compile-beside on|off` (`game.ps1 -CompileBeside`,
`tests/guest_test.cmake`'s `COMPILE_BESIDE`); without a window it is off unless
asked for, so that a session run again is as before. The run's report has what
was compiled so, how long it took to be in use, what taking it and putting
it in use took of the CPU thread's time, and how many of the images added
are in use, how many of them are of blocks compiled by themselves, and how
many have a function on one page of 4 KB (`ee::GetAddedImages`).
`-add-images-event <n>` withholds
compiled code and puts it in use while the program runs, without a compile
(the `images-added` tests).

The game never starts with anything left to compile: before the
runtime, the launcher runs `ps2n-remake --before-play`, which compiles
what is left in the same window (and waits for a compile already
running), and starts the game only when it ends with 0; Later there
leaves the game unstarted. For checks,
`ps2n-wizard --kit build\kit --image <iso> --bios <bin> --shots <folder>
--auto [--until <step>] [--without-pcsx2 [--fetch-patches]]` fills the
first steps in, saves each step (the settings, each category) as a
picture, and presses Next itself (`--without-pcsx2`: as on a computer
without PCSX2; `--fetch-patches`: the archive fetched unasked); run from
the build tree it needs `deps\windows-x64\deps\bin` on `PATH` and
`QT_PLUGIN_PATH` set to `deps\windows-x64\deps\plugins`.

## What an update compiles again

A game's folder that the wizard brought up to date compiles again, before the
game next starts, only what its newer programs change of the game
([ADR 0072](adr/0072-an-update-compiles-again-only-what-it-changes.md),
[ADR 0073](adr/0073-a-file-is-compiled-again-only-where-its-code-changes.md);
`wizard/toolchain.h`, `wizard/pipeline.cpp`). The same rule holds for a
session's new code, which changes only the files of its own code
([ADR 0074](adr/0074-after-a-session-only-what-it-met-is-compiled.md)).

| Step | Done again where this is another | Said in the folder |
|---|---|---|
| Anything at all | a file of the toolchain (the compiler, the linker, the recompiler, a header, the entry's source, the import library) by its contents, the flags, the captures, the order of the functions, the executables, the settings the code is made for | `work\compiled-from.txt` |
| Translating a piece (each executable, the BIOS, the micro code, the IOP code, each module's list) | the recompiler, the captures of its kind, and as it takes them the settings, the BIOS image's contents, the disc image's name, size or time; or a file it wrote is not there, or of another size | `work\translated-from.txt`, a line to a piece |
| Compiling a file's front half | the compiler, the flags, the counts, the headers that file includes itself or through others; or the file is newer than its object | the note beside the object (`.made`), its first word |
| Its back half | what the front half came to, the compiler, the flags, the counts | the same, its second word |
| Linking | whenever anything at all is: it takes a second | |

- **A file of the toolchain is what it holds** (SHA-256), not when it was
  written. `work\toolchain-digests.txt` keeps the digests with each file's size
  and time, so that a start of the game reads none of the toolchain; an update
  removes it, and all of it is read again once.
- **What a file includes** is read from its `#include` lines, every branch of an
  `#if` counted as taken (`wizard/include_closure.h`; `unit/wizard`). An
  `#include` whose name is not written there (a macro) counts as every header:
  in the headers a game's code includes, write the name.
- **A file is compiled in two halves.** The front half makes LLVM's own code of
  it (bitcode), before any optimizing: an eighth of the work, about. The back
  half makes that an object, and is left out where the front half comes to what
  it came to when the object was made, by the same compiler with the same flags
  and counts. The two together make, byte for byte, what one step makes.
- **All inline assembly is in `ps2n/asm.h`,** which the front half reads before
  any other header. LLVM's code has in it where each piece of inline assembly
  stands, counted over everything read by then: a piece in another header would
  have every file that uses it compiled again after any change of a header's
  length. `unit/wizard` fails where there is one.
- **A file of a game's code is what it is whatever the others hold**
  ([ADR 0074](adr/0074-after-a-session-only-what-it-met-is-compiled.md)): it
  holds the table of what the runtime says of its own functions' blocks
  (`FunctionInfo::blocks`), names a block to the runtime by its address, and
  declares the functions its code names, with no header shared by all. And the
  code a game ran outside its executable or loaded over it, whose functions
  come and go as sessions capture more of it, is in a file for each 64 KB of
  addresses in which one begins
  (`work\generated\game_outside\game_outside_at00140000.cpp`, a level's
  `game_outside\game_outside_overlay_1_at002A0000.cpp`; a folder an earlier
  PS2Native given the game's folder back takes nothing from; an image of fewer
  than 10,000 instructions in one file beside the folder). So what a session
  meets changes the files
  of its own code and the tables, and no other: nothing may give a file's code
  a number counted over the whole image, or put a function in a file by what
  the others are.
- **The translating takes seconds:** the recompiler looks an address up by
  halves in an image made of pieces (the code outside an executable is
  thousands of them), and generates the functions on every core, the same text
  as one after another would.
- **So a change costs a user what it touches:** nothing for the runtime alone; a
  look at each file that includes it for a header, and then the files whose code
  it changes; the translating, and the files whose code comes out otherwise, for
  the recompiler, its version too (as long as that is of the same length: the
  version is in every file, and the source's length counts as well).
- **What has to stay so when this code changes:** an object is never taken for
  one that a whole compile would make otherwise. Try it as ADR 0072 did: an
  incremental compile and a whole one of the same programs in the same folder,
  and every object of the two the same, byte for byte. The change that is tried
  has to be one the compiler emits something for (a function marked
  `[[gnu::used]]`), or an object that was passed over cannot be told from one
  compiled again. A copy in another place is compiled whole there first: LLVM
  names a static function of a profile by its source's path, and the BIOS's
  four objects come out otherwise at another one. Try also a folder given back
  to an earlier PS2Native's programs, which compile it, and forward again: what
  they do not know of, they leave behind.
- **A newer compiler, or other flags:** first that the two halves still make, of
  every file of a few games' folders, with counts and without, the object that
  one step makes.
- **A folder of 0.6 or earlier,** or one `make-game.ps1` made, says nothing of
  what its objects came to and is compiled whole, once. Where a PS2Native that
  knows nothing of the notes compiled it last (`work\objects\toolchain.txt` up to
  0.6, `made-with.txt` with ADR 0072 alone), whatever else is said of its objects
  and its C++ is of those before, and goes.

## PS2Native bringing itself up to date

Each time it opens, the wizard looks whether a newer PS2Native is out, and at
its user's word fetches it and puts it in its own place
([ADR 0100](adr/0100-ps2native-brings-itself-up-to-date.md)). A game's own
programs never do. The rules are apart from what carries them out, so that
`unit/wizard` holds them:

| File | What it has |
|---|---|
| `wizard/newer_release.h` | Which release is newer, from GitHub's list of them, and which of its files is this system's |
| `wizard/self_update.cpp` | The list and the file fetched with PCSX2's own downloader, held to the size and the SHA-256 in the list, unpacked into `update\new` with the system's `tar`; `ready.txt` written last |
| `wizard/put_in_place.h`, `put_in_place_disk.h` | The parts of the folder exchanged when PS2Native next starts, by its launcher before the wizard (`host/launcher.cpp`, `wizard/launcher_main.cpp`, which share the whole of it, `Start`): all of them or none, whatever fails and wherever it is cut short. The files of the `update` folder are listed there |
| `wizard/self_update_window.cpp` | What the first step shows, and the window it is installed in |

- **One rule holds the exchange together: `update\moves.txt`.** While it is
  there, what is at the folder's root may be parts of both versions, or a newer
  one that has not come up yet. The next start takes the moves back before
  anything else, and starts nothing until it has: where it cannot yet, a program
  of the folder still running or a file held, it says so in a box. The newer
  one's wizard empties it once its window is there, and then deletes it: from
  then on there is no way back. What cannot be read, or be told, is never taken
  for what is not there.
- **A PS2Native its user unpacks over the folder by hand stays whole,** of
  whichever version and whatever an update left there. `version.txt` tells it,
  which is moved last: where it says the newer version and the one that was
  unpacked is still in `update\new`, no move brought it. And what waited is
  dropped once a later start has taken moves back, as it may have been written
  over: it is offered again, and fetched again.
- **A start that cannot move all of it takes back what it moved itself,** tried
  again for as long as it waits, and what waits stays for the next one. On
  Windows that is needed at any time: something there has a file of `runtime`
  open for a moment, a second or two after a program has run from it.
- **The wizard leaves to its launcher what waits for that.** One that no
  launcher started (`PS2N_LAUNCHED` in its environment says that one did), as
  from Windows' taskbar, which keeps the program whose window it is, starts the
  launcher and ends, where a newer PS2Native waits or moves are to be taken
  back. And wherever it was started, the wizard works in PS2Native's own folder
  and not in `runtime`: what it starts, as a browser, begins there, and Windows
  moves no folder a program is in.
- **The launcher watches the newer wizard** for up to a minute. Where it ends
  before its window is there, the PS2Native that was there is put back, and says
  why. One that still runs after the minute is left to come up; where it never
  does, the start after it has ended puts the earlier one back. So that a newer
  one that lost a program after it was unpacked does not stay, the wizard looks
  for each program a game is made with before its window (`wizard/main.cpp`).
- **The `update` folder is PS2Native's own only with `about-this-folder.txt` in
  it.** One of that name without it is its user's, and nothing in it is read,
  changed or deleted.
- **A folder its user may have put a link in, or in its place, is deleted by
  `platform::RemoveTree`:** the `update` folder's, with what was moved out into
  it, and a game's `toolchain`. Qt's `QDir::removeRecursively` goes through a
  junction on Windows, and on both systems through a link in the folder's own
  place, and empties what it leads to; it is for what a compile makes for itself
  in a game's `work` and `captures`. `RemoveTree` takes the link away alone.
- **Nothing is moved while a program of the folder's `runtime` or `toolchain`
  runs.** Windows moves such a folder all the same, away from under the program
  (only a file open in it keeps it where it is), so both systems look first. And
  one start at a time works in the folder: two at once took back each other's
  moves, and left a folder with parts of both versions (`starting.lock`). A
  second start waits for the first, two minutes at most, and then says so and
  starts nothing.
- **What it takes the place of** is `kOwnParts`, the root of the folder as
  `kit.ps1` and `kit.sh` make it: what is added there is added to it. Whatever
  else is in the folder is its user's, and stays.
- **An earlier PS2Native installs a later one,** so a release keeps: its tag, `v`
  and the version; its files' names (`ArchiveName`); one folder in them,
  `PS2Native`, with `version.txt`, the launcher under its name, `runtime` with
  the wizard, the host and the recompile, and `toolchain`; the `update` folder's
  files as they are. A release that an earlier PS2Native could not install names
  its files otherwise: the earlier one then says that it is there, with a button
  to its page. 0.14 and earlier look for nothing, and are replaced by hand.
- **On Linux the launcher needs Qt's libraries, which are in `runtime`:** its
  search path has `update/old/runtime` too, or a start cut short with `runtime`
  moved out could not be taken back (`kit.sh`).
- **PCSX2's downloader on Linux** fetches only while it is asked, 16 KB each
  time: asked every 2 ms it came to 7 MB a second. It is asked again at once for
  as long as there is more.
- **One gap is left.** The launcher is moved in two steps, where it changed at
  all: a computer switched off between them leaves no `PS2Native.exe`
  (`PS2Native`) at the folder's root. The one in `update\old`, started there,
  does as well: it knows PS2Native's folder from where it is (`WorksIn`), and
  takes everything back.

For checks, all on a copy of a PS2Native folder, started through its launcher
(`PS2Native.exe`, whose options the wizard gets):

    PS2Native.exe --newer [--auto] --shots <folder> --settings <file> --releases <folder>
    runtime\ps2n-wizard.exe --install --settings <file> --releases <folder>

`--releases` is a folder with a `releases.json` in the form of GitHub's list and
the files it names, or an address that serves them (whole paths: started again,
the wizard is in PS2Native's folder). `--newer` saves what the first step says as a
picture, and with `--auto` presses what it offers: installed, started again, the
games brought up to date, closed. `--install` fetches and unpacks without a
window, a line for each step (0: it waits to be put in place; 2: this is the
newest; 1: it could not). The folder counts as the version its `version.txt`
says, so a folder made older by hand takes any release. The release scripts'
`update` part does this with every download ("A release"). What else was tried,
and what it found, is in [docs/app-log.md](app-log.md), "PS2Native brings itself
up to date (ADR 0100)": more than 40 cases a system, a fault planted at each
step. Do as much again after a change to these files or to a launcher.

## A game compiled into the host

The game: `scripts\windows\build.ps1 -Game <its boot executable>` compiles
it into the host (the build tree remembers it; `-GameCapture <file>` adds
what runs reported). A game made of several executables, whose boot
executable loads the others itself without the BIOS's loader (Agent Under
Fire's), gets them with `-GameMore '<path>|<path>'`: each is compiled as an
image the runtime puts in use while memory holds its code (ADR 0026; the
execution model's "Executables a program loads itself"). A build holds
one game's EE code: the build tree now holds Agent Under Fire's, with the
micro code and IOP code of both games; Killzone comes back with `-Game
<its executable> -GameMore none -GameCapture build\game\killzone\capture.toml`
and its profile (`-Pgo use -PgoData build\pgo\game.profdata`). `scripts\windows\game.ps1 -Image <disc image> -Config
<configuration> -Frames <n>` runs it, with `-Pad` for a controller script
(`tests/games/<game>/*.pad`), `-FrameEvery` for pictures along the way and
`-Capture` to collect what had to be interpreted. `docs/game-log.md`, "How
to run it", has the commands. A run's files are in
`build\windows-clang\ps2n\tests\game\<name>\<configuration>`.
`scripts\windows\sheets.ps1 -Name <name> -Config <configuration>` puts the
pictures a run saved on contact sheets, sixty to an image: the way to look
a whole run over, and to find out what a controller script has to press
when (look at a sheet with the Read tool).

A picture says something of a run only where it repeats. PCSX2's software
renderer, on the threads it has by default, does not give every game's picture
the same twice, with stock PCSX2's processors either: so far Silent Hill –
Shattered Memories (ADR 0105) and The Matrix – Path of Neo (ADR 0106). Where a
picture differs and all else is the same, run both sides with
`-Pcsx2Setting EmuCore/GS/extrathreads=0`, one thread for it, before looking
further.

## The BIOS's EE code

The BIOS's EE code (step G8): `scripts\windows\build.ps1 -Bios <BIOS
image> -BiosCapture build\bios\capture.toml` compiles it into the host as
four images, from the maintainer's dump read in place, into
`build\windows-clang\ps2n\generated\bios`; the build tree remembers both.
Every test run with compiled code writes what it had to interpret of the
BIOS to `bios-capture.toml` among its files (`ps2n-host -bios-capture`);
`ps2n-recomp capture --out build\bios\capture.toml build\bios\capture.toml
<those files>` puts them into the BIOS's capture for the next build.
Without -Bios the BIOS is interpreted. Nothing generated from the BIOS
may leave the build tree (ADR 0007). `ps2n-recomp bios-info <BIOS image>`
says what the analysis finds in it.

## The vector units' micro code

The vector units' micro code (step G11): in PS2Native's configurations
both VUs run on PS2Native's VU provider (`ps2n-host -vu-ps2n both`;
`game.ps1 -VuPs2n none` puts PCSX2's VU recompiler back under them; the
stock run of a comparison never has PS2Native's). It carries a block of
micro code out by the function a build compiled for it, found by a
fingerprint of what the block does (its plan's key), and by its
interpreter otherwise.
`game.ps1 -VuCapture build\game\<name>\vu-capture.toml` adds the blocks a
run had to interpret to that file (`ps2n-host -vu-capture`, `ps2n-recomp
vu-capture`), and `scripts\windows\build.ps1 -VuCapture <file>` compiles
them into the host, into `build\windows-clang\ps2n\generated\vu` (the
build tree remembers the file; `-VuCapture none` forgets it). After a run
the host says, for each VU, how many different blocks of micro code ran,
how many of them compiled and how many interpreted, and how often: for
the level run "interpreted" must be zero. `game.ps1 -VuStatic off`
(`ps2n-host -vu-static off`) has every block interpreted, the reference
for the compiled ones. `scripts\windows\vu-selftest.ps1 -Bios <BIOS
image>` captures the self-test's first random programs and builds them
in (`build.ps1 -VuSelftestCapture`), for the test `selftest/vu-compiled`:
run it again whenever that test says blocks had to be interpreted, which
is what any change to how blocks are planned does. On Linux it is
`scripts/linux/vu-selftest.sh --build-dir <tree>` (`PS2N_BIOS` set), once
for each tree: a tree it was never run for skips the test, and ctest counts
a skipped test among those that did not fail, so look for "Skipped" in a
test run's output before saying that every test passed. So does a game's
capture go stale: run the game with `-VuCapture` again and rebuild. The
captures are derived from the game and stay in the build tree. The
execution model's "The vector units' micro programs" says how it works.

## The IOP's code

The IOP's code (step G12): in PS2Native's configurations the IOP runs on
PS2Native's IOP provider (`ps2n-host -iop-ps2n`; `game.ps1 -IopPs2n off`
puts PCSX2's IOP recompiler back under them; the stock run of a
comparison never has PS2Native's). It carries a block of IOP code out by
the function a build compiled for it, found by a fingerprint of the
block's instructions wherever they are loaded, and by its interpreter
otherwise. `game.ps1 -IopCapture build\game\<name>\iop-capture.toml`
adds the blocks a run had to interpret to that file (`ps2n-host
-iop-capture`, `ps2n-recomp iop-capture`), and
`scripts\windows\build.ps1 -IopCapture <file>` compiles them into the
host, into `build\windows-clang\ps2n\generated\iop` (the build tree
remembers the file; `-IopCapture none` forgets it). After a run the host
says how many different blocks the IOP ran, how many of them compiled
and how many interpreted, and how often, and how many blocks PCSX2's IOP
recompiler holds: for the level run "interpreted" and that must be
zero. `game.ps1 -IopStatic off` (`ps2n-host -iop-static off`) has every
block interpreted, the reference for the compiled ones.
`scripts\windows\iop-selftest.ps1 -Bios <BIOS image>` captures the
blocks of the self-test's random IOP programs and builds them in
(`build.ps1 -IopSelftestCapture`), for the test `selftest/iop-compiled`:
run it again whenever that test says blocks had to be interpreted, which
is what a change to the programs the self-test makes does (on Linux,
`scripts/linux/iop-selftest.sh --build-dir <tree>`, as for the VUs). The
captures are derived from the BIOS and the game and stay in the build tree. What
the provider does not carry out it stops at, with an error that names it
(`r3000a::shape`, `Refuse` in `runtime/iop_provider.cpp`). The execution
model's "The I/O processor's code" says how it works.

## Playing a game, and running a session again

Playing the game: `scripts\windows\game.ps1 -Image <disc image> -Play
-Name <name>` opens it on PCSX2's Vulkan renderer at three times the
console's resolution, with a picture of 1920 by 1080: full screen on a
screen that size, in a window on a larger one (Alt+Enter or F11
switches; ADR 0025, step G14; `-Renderer`, `-Upscale` and `-WindowSize`
change them), with the game's widescreen and frame-rate patches where
the installed PCSX2's archive has them, its films kept at 4:3, and the EE
overclock the frame-rate patch asks for (steps G15 to G17; `-Patches
none` leaves both out, `-Patches widescreen` the frame-rate one,
`-EeCycleRate 0` the overclock; the game's patch file is copied into the
run's data folder), at the
console's speed, with sound, the keyboard and the first controller, and a
second controller for a second player, in port 2 (ADR 0064; `ps2n-host
-help` has the keys), until the window is closed; `-Config
stock-jit` puts stock PCSX2 in the same window. In a window VU1 is carried
out on PCSX2's own VU thread where the settings have it, as in PCSX2 (ADR
0051: its default where the computer has three processor cores or more, a
game's own setting over it, PCSX2's game database over both); every run
without a window has VU1 on the CPU thread, so that it repeats, whatever a
game's own settings file says (`OnSettingsLoaded`, `host/main.cpp`), unless
`game.ps1 -Pcsx2VuThread` (`ps2n-host -pcsx2-vu-thread on`) asks for the
thread. The setting is decided once for a run, when the game's disc is
read, PCSX2's game database heard then, and nothing switches the thread on
while a game runs: `patches/pcsx2`'s first change holds only so (a run's
report says how many of VU1's runs were on the thread: all of them or
none). A session written down says when it was played with the thread
on (`vu-thread on`): a run of it again need not be it then (Agent Under
Fire's is not, with the thread or without: with the thread on its run does
not repeat). To check what a played game gets without a window on the
maintainer's screen, a game's window runs on the measurement's hidden
desktop, muted (`build\measure\vut-04.ps1`). A controller connected to this
computer is given to such a game too, as to any played (one was, on
2026-11-28): a check that must not make it vibrate writes the game's controls
beforehand, keys only (`data\PCSX2\inputprofiles\controls.ini` in its play
folder; `build\measure\players-64.ps1`). `game.ps1 -Patches
widescreen,fps` gives a comparison's two runs the patches and the
overclock their note asks for. A session
in the window takes `-Pad`, `-Frames` and `-Marks` as a scripted run
does: the game log's "How to run it" has the session that measures the
pace in play. What a game keeps between sessions (memory card, the
console's settings) is in `build\game\<name>\play`, and so is what the
last session had to interpret of the game (`capture.toml`; `-Capture
<file>` adds it to the file `build.ps1 -GameCapture` takes), of its
micro code (`vu-capture.toml`; `-VuCapture <file>` likewise) and of the
IOP's code (`iop-capture.toml`; `-IopCapture <file>`). Every session is
written down to be run again, in `build\game\<name>\play\sessions\<time>`
(its controllers frame by frame, port 2's from the frame a controller was
put into it, the clock it started at, its memory
cards and NVRAM as they were, a new card where a slot had none, the
patches it was played with; `ps2n-host -record`), and `game.ps1 -Replay
<that folder>` runs it again without a window, in any configuration,
`same-as-stock` included, with those patches (a session written down
before they were is given them: `-Patches`); each run says whether it is
the session at every fingerprint of its registers (ADR 0024, step G13).
`-Pcsx2Setting` gives a run, and both runs of a comparison, one of PCSX2's
settings by its name in PCSX2's settings file
(`EmuCore/Speedhacks/WaitLoop=false`; `ps2n-host -pcsx2-setting`, ADR 0069):
a setting the wizard lets be changed is checked so on a game.
`game.ps1 -Replay <session> -Sync` also writes the run's sync points
(`sync.txt` among its files, about 110 bytes a sync point: some 3.7 million
in Gran Turismo 3's first 600 frames), and a run with `-SyncAgainst
<sync.txt>` is held to them at every one, VU1 on the CPU thread: two
runtimes, one with a change to PCSX2's code and one without, compared so
(`build\measure\same-78.ps1`, ADR 0078). Where a session is too long for
that, `game.ps1 -Trace NUL` ends the run with a fingerprint of the
registers at every event test ("fingerprint of the run"; `-Trace <file>`
writes the record of them too, `ps2n-host -trace`), VU1 on the CPU thread:
two runtimes ran ADR 0094's scenes so, up to 811 million event tests a
run, and were held to each other by that line and the pictures and sounds
on the way (`build\measure\g94\runs94.ps1 -Gate`). In a
window the console's clock starts at this computer's time of day; every
other run starts it at one fixed time (`ps2n-host -clock fixed`), or at
the replayed session's, so that two runs are the same machine. Windows
only so far.
A session that checks the window does it with the sound off, because the
sound comes out of the maintainer's speakers:
`scripts\windows\window-check.ps1 -Image <disc image> -Name <name> -Steps
'5 shot a.png', '8 key K', '14 close'` starts a muted session in a window
of 1280 by 720 (`-WindowSize ''` for the game's own default), has the
host write the picture on display at each `shot` and photographs the
window beside it (`a-window.png`: a picture Vulkan presents comes out
white in a photograph on this computer), presses keys in it and closes
it (look at the pictures with the Read tool). A `pointer hidden` or
`pointer shown` step asks the window whether the pointer is hidden over
the picture (ADR 0068), and fails the check where it is not: the hidden
desktop has no pointer to photograph (`build\measure\pointer-68.ps1`).

## Games as they are played

A comparison of two runs has VU1 on the CPU thread, no window, no pace and
nothing compiled meanwhile, so that a run repeats. A game is not played so.
Twice a fault got past every test and every comparison and showed only in a
run as a player has it: a taking of blocks that left a level's code
uncompiled (ADR 0104), and waits let pass while PCSX2's VU thread was at work
(ADR 0106). Three things hold runs of that kind since ADR 0108.

**In the tests,** a compile beside a running program:
`programs/beside/compiled-while-it-runs` ("The tests", below).

**With games,** `scripts\windows\play-games.ps1`: each game of a list made by
a PS2Native folder's own wizard, played in a window on the hidden desktop
with a list of presses, and its session looked at again in four ways.

    & scripts\windows\hidden.ps1 -Script play-games.ps1 -Output build\measure\play-games\play-games.log -Arguments '-Bios <BIOS image> -Kit <a PS2Native folder made for it>'

- **The list** is in the build tree (`build\measure\play-games.txt`: `<key> |
  <disc image>` a line), as the discs are the maintainer's. **The presses**
  are in the repository, `tests/games/<key>/play.pad`: they hold nothing of a
  game. A line of the file says how long the session is and where its play
  begins (`# session: <frames> frames, in play from frame <frame>`); `# held
  to stock: registers (fpu, general): ...` names the kinds of a game's
  registers that are known to differ from stock PCSX2's, with the cause.
- **`-Kit`** is the folder whose programs are tried, and the games are made
  in it: a release's download unpacked, or one `kit.ps1 -Out` made, never
  `build\kit`, which the script refuses. `-Out` takes the copies played
  from, the logs and the results: a line for each part of each game in
  `results.txt` (PASSED or FAILED, and what was found), and `table.md`. It
  ends with 1 where a part of a game failed, one that left no line among
  them.
- **Its parts,** and what passes:
  - `make`: the folder's wizard makes the game, every default accepted, with
    nothing but Windows on `PATH`.
  - `first`: a copy of the game's folder started as its launcher starts it,
    in a window, at the console's pace, VU1 on PCSX2's VU thread, compiling
    beside itself what it meets: a player's first session, with the presses.
    Passed where it ran to its last frame, wrote its session down, no
    compile beside it failed, and what it met did not stay interpreted: no
    more than `-StaysInterpreted` stretches of 300 frames in a row, in play,
    with more than a hundredth of the EE's cycles or a twentieth of the
    vector units' or the IOP's blocks carried out by an interpreter. (In the
    31 sessions of ADR 0108 that was never more than one stretch; in one
    played while every processor was busy with other work it was 35, the
    compile having the lowest priority there is.) Where the computer has no
    processors to spare for it the runtime compiles nothing beside a game:
    what stays interpreted is not judged then, and the line says "no
    processors to spare". The pace it kept is in the line too, over the
    session and in play, and is not part of the verdict: it is the
    computer's as much as the game's.
  - `gate`: the session again without a window, VU1 on the CPU thread, from
    a folder made without the opening, held to the console's pace, with the
    compile beside the game, against the first's folder with nothing
    compiled meanwhile. Passed where the two are the same run, both ran to
    the last frame, and a module compiled beside the game was put in use.
    The same run is: the fingerprint of the registers at every event test
    (`game.ps1 -Trace NUL`, which makes a run some five times as long), a
    picture and the sound hardware's state at most 58 times on the way, the
    EE's cycles at the end, and what each replay says of the session's own
    fingerprints. (A session played with VU1 on PCSX2's VU thread need not be
    the run with VU1 on the CPU thread: both runs then part from it at the
    same frame, and the line says where.)
  - `after`: the folder's own compile as its launcher starts it when a
    session has ended (`ps2n-remake`): what the session met, and the game
    compiled for how it is played, its modules made to count and the
    session run again with them, up to its first ten minutes (ADR 0045,
    ADR 0109). Passed
    where it ends with 0, its log says that modules are ready for the next
    start, or that nothing is new, and of nothing that it was not compiled
    (it ends with 0 where it cannot read how the folder is made, too), and
    the folder has its counts (`captures\profile.profdata`). **A player's
    folder has those counts from its second start on:** what the parts
    after this one hold to stock PCSX2, and what is timed, is the code
    compiled with them. The part was `ps2n-remake --before-play` at first,
    as the launcher has a folder compile before a start, which never counts:
    ADR 0108's 31 sessions were held to stock PCSX2 and timed so, a step
    short of what a player has (ADR 0109).
  - `stock`: stock PCSX2's recompilers, then the compiled game, held to each
    other at every sync point, in a picture and in the sound hardware's
    state every 600 frames. Passed where they are the same (where only
    registers differ, for a game whose presses name every kind that does)
    and the compiled run interpreted next to nothing: after the part
    `after`, no more of the whole run than a hundredth of the EE's cycles or
    a twentieth of the IOP's or the vector units' blocks. **The stock run
    writes every sync point down,** some 108 bytes each: 9 to 44 GB for 30
    of ADR 0108's sessions of six minutes, by their counts of sync points,
    and 134 GB for Dog's Life, deleted when the part is over. So these go
    `-StockAtOnce` at a time (each a turn that the system gives back where
    its process is stopped) whatever `-AtOnce` says (one by default), none
    begins with less than `-StockRoom` GB free on the disk of the runs, and
    one that leaves that disk less than `-RoomFloor` GB is stopped and
    failed.
  - `thread`: the session again with VU1 on PCSX2's VU thread, with the look
    ahead (ADR 0106) and without it, `-ThreadRounds` times each way, a
    game's runs `-ThreadAtOnce` at the same time (all six by default), each
    from a twin of its folder, the games one after another. What that thread
    tells a program comes in the computer's time, so no two such runs are
    the same; what is counted is how many of VU1's programs the game starts,
    which is the pictures it draws. Passed where the median of the runs with
    the look ahead is at least `-ThreadLeast` percent of the median without,
    and all of those programs were on PCSX2's VU thread in every run. A game
    whose first runs do not all start the same count gets as many again: of ADR
    0108's 31 games 28 start the same count in all six, and the runs of the
    other three differ by a factor of nearly three (three runs each way of
    0.16's own Pro Skater 4 gave 87.0% once, six gave 99.8% and 110.8%).
    **How busy the computer is decides what the check can see.** ADR 0106's
    fault showed with six sessions at a time and nothing else, and was
    within what two runs differ by with one: so a game's own six runs make
    the load, and
    the check is the same with one game in the list as with thirty. With
    five other runs beside those six, the program that has the fault passed
    in the very sessions it was found in (95.6% and 86.6% of the count
    without, where alone 61% and 48%): the thread is late both ways then,
    both start fewer programs, and the difference goes. With two other runs
    beside, a fifth of the processors' time, it failed as it should (68.8%
    and 71.7%), and with one (74.7% and 29.1%). So each lot of a game's runs
    begins only where other work has at most `-ThreadBusy` percent of the
    processors' time (a quarter), which is waited for, `-ThreadWait` minutes
    at the longest; else the part fails and says that it was not run, as it
    does where that cannot be read (`-ThreadBusy 100` runs it without
    looking). The script's own parts go one after another: it is a session
    that puts something else beside it, and a control with a known fault
    belongs under the same load as the run it
    vouches for. **How far the part tells the fault from none depends on
    the game:** in Underground 2 the program with the fault has 29 to 72%
    and 0.16's own 90 to 113%; in Pro Skater 4 69 to 81% and 87 to 111%. A
    verdict near `-ThreadLeast` wants more runs (`-ThreadRounds 9`). The
    control is a program kept on the development computer
    (`build\measure\full106\programs\P`, with
    `build\measure\play108\neg108.ps1`): a change to the part is tried
    against it.
- **The programs tried are `-Kit`'s.** A game's folder has its own copy of
  them: one made already by other programs, or a copy played from one,
  fails its part and says so, and the folder the games are made in without
  the opening is made again where its programs, the recompiler or the
  toolchain's sources differ from `-Kit`'s.
- **A copy of a game's folder has its BIOS images as links,** as the folder
  has them (`Copy-GameFolder`, `scripts\windows\common.ps1`): `robocopy`
  alone makes files of the copy's own of them, the maintainer's dumps a
  second time. `release.ps1` and `try-pcsx2.ps1` copied so until ADR 0108,
  whose own step had made 292 such files before a second reader saw it. A
  folder's twin (`New-FolderTwin`) is links throughout and never did.
- **The gate and the stock part run PCSX2's software renderer on one
  thread** (`-Pcsx2Setting EmuCore/GS/extrathreads=0`): on the threads it has
  by default a picture need not repeat ("A game compiled into the host",
  above), and the gate's first trial had three pictures of 34 differ in a run
  whose registers were the same at every one of 187 million event tests.
- **`game.ps1` leaves the lines of the pictures along the way out of what it
  says where there are more than 60:** a script that compares them from its
  output asks for no more than that, and counts the lines it got. The gate
  compared none of a long session's until a second reader saw it.
- **First sessions run one at a time** by default (`-FirstAtOnce`): the pace
  they keep is looked at. The runs again are checks, and several go at a
  time (`-AtOnce`).
- **A list of presses is worked out on stock PCSX2's recompilers,** without
  a window, where a run repeats and goes as fast as the computer does (the
  folder's runtime with `-ee jit`, `-pad`, `-frame-every`, the pictures put
  together on sheets): by PS2Native's contract the compiled game makes the
  same run of the same presses, and a game that does not is a finding. The
  session in the window has the same clock (`-Clock`) and the cards the
  wizard made. The 31 of ADR 0108 have their way into play found by a helper
  from the pictures, and then 18,000 frames of play written by a fixed
  sequence (the stick one way after another, a button every half second;
  `build\measure\play108\drive108.ps1`, `playgen108.ps1`): the game's engine
  at work in its first level, not progress through the game.
- **A game whose registers differ from stock PCSX2's** fails its `stock`
  part until its presses say so, and they say so only once the cause has
  been seen: the registers at the sync point the report names, written by
  both sides (`-DSYNC=1 -DSYNC_DETAIL=<sync point>`, "When a test fails",
  below; `build\measure\play108\regs108.ps1`, and `trace108.ps1` for a sync
  point late in a session), and the instruction they lead back to
  (`ps2n-recomp disasm <executable> --at <address>`). A sync point is an
  event test: some hundreds of cycles of blocks lie between two, and the
  place the report names is where the test was, not the instruction. The
  line names the kinds that differ (of `general`, `fpu`, `cop0`, `vu0`,
  `vu1`, `iop`): a kind it does not name fails the part, and the result's
  line has at how many sync points each kind differed, to be read against
  the cause named. (As first written a line passed whatever registers
  differed, and a game listed for its HI had the FPU's differ at 12,312
  sync points besides.)
- **Every register written down is 5 KB a sync point, from the one asked
  for to the end of the run.** Ask for the frame the sync point is in and
  two more (the EE cycle of the report by the cycles a frame has: 4,920,115
  at 59.94 frames a second, 5,898,240 at 50). Sixty-five frames too many
  were 19 GB a side.

**At a release,** the part `played` of `release.ps1` ("A release", below).

## The tests: suites and configurations

Tests are named `<suite>/<configuration>/<program>`. Suites: `ps2autotests`
(console recordings), `programs` (our own, `tests/programs/*.s`, built with
`ps2n-recomp assemble`) and `sdk` (C programs built with ps2sdk, binaries in
`tests/sdk/bin`). Configurations: `stock-jit`, `stock-interp`
(PCSX2 as it ships), `ps2n-ee` (our providers, the EE's, the IOP's and
the VUs', interpreting), `ps2n-static` (our providers, the program
compiled ahead of time; a test program's micro code is interpreted, no
build having captured it, and its IOP code runs compiled where the host
has the block, as it has the BIOS's modules' with a game's capture built
in), `lockstep` (the compiled run compared with the interpreted one at
every event test, the IOP's state in the fingerprint), `interpreters` (ADR
0080: every processor's code interpreted, first by the interpreters as they
were, `ps2n-host -interpreters reference`, then by the ways of their own they
have since to go faster, the second run compared with the first at every
event test; the first run of this and of `lockstep` carries out every time
round a loop the program only waits in, `-look-ahead off`, ADR 0106; the run
that is checked, in every comparison of two runs, looks ahead for such loops at
every event test, `-look-ahead places`), in the trees that make modules
`modules-swapped` (ADR 0082: the
program run compiled, then again with the tree's modules, copied once into
`ps2n\bin\swap-modules`, put in the place of those in use at the event test
halfway, `ps2n-host -swap-modules-event`; the second run compared with the
first at every event test), `images-added` (ADR 0102: the program run compiled,
then again with the compiled code it runs outside its executable, its micro
code's and its IOP code's withheld and put in use while it runs, beside the
rest, `ps2n-host -add-images-event`: the IOP's at the event test halfway, the
others once code of theirs has run; the second run compared with the first at
every event test; and, the two runs being the same whatever carries the
blocks out, required by the host's report to have run the IOP's blocks
interpreted before and compiled after, where the tree has that BIOS's IOP
code compiled at all, and its compiled micro code where the program runs
it often), `same-as-stock`
(ADR 0011: the compiled run compared with a stock run at every sync
point: place, cycle count, the IOP's PC and cycle count, and the
registers, VU0's, VU1's and the IOP's among them), for the `programs`
and `sdk` suites `same-as-stock-ee130`, `-ee180`, `-ee300`, `-ee75` and
`-ee50` (the same comparison with PCSX2's EE cycle rate at that setting
on both sides, step G17), and one for each setting of PCSX2's that a game's
settings may change and PS2Native follows, on both sides
(`PS2N_SETTING_COMPARISONS` in `tests/tests.cmake`, ADR 0069):
`same-as-stock-no-waitloop`, `-no-intcspin`, `-eeskip1` to `-eeskip3`,
`-no-vu1instant`, `-no-flaghack` (the mVU flag hack off: the programs'
compiled code was decided with it on, so their blocks with VU0
instructions run interpreted), `-no-fastmem`, `-round-nearest`, `-round-down` and
`-round-up` (the EE FPU's, its division's and both VUs' rounding together),
`-clamp-none`, `-clamp-extra` and `-clamp-extrasign` (both VUs' clamping
mode of that name), `-fpu-full` (the EE FPU's clamping mode Full; a program
that has an image compiled for it, `PS2N_FPU_FULL_IMAGES`, is run with that
one, the others with the code compiled for the other modes, whose blocks the
mode changes run interpreted), and `-fix-eetiming`,
`-fix-instantdma`, `-fix-dmabusy`, `-fix-giffifo`, `-fix-viffifo`,
`-fix-vif1stall`, `-fix-ophflag`, `-fix-fpumul`, `-fix-vuaddsub`,
`-fix-ibit`, `-fix-vuoverflow`, `-fix-vusync`, `-fix-xgkick`,
`-fix-fullvu0sync` and `-fix-skipmpeg` (PCSX2's game fix of that name on;
`tests/programs/mpegskip.s` holds the pattern the last looks for); for the
console-recorded programs too where the
setting acts on them: the VU programs with `-eeskip3`, `-no-vu1instant`,
`-no-flaghack`, each `-round-` and `-clamp-` one and `-fix-vuaddsub`,
`-fix-ibit`, `-fix-vuoverflow` and `-fix-xgkick` (not `-fix-vusync` nor
`-fix-fullvu0sync`: there the stock run depends on where the system put
PCSX2's memory, ADR 0056; nor for our own `vuwait`, for the same reason), the VU0
macro programs with `-no-flaghack`, the FPU's
that compute (but `arithmetic`) with each `-round-` one and `-fix-fpumul`,
the FPU's (but `branchdelay`) with `-fpu-full`,
the DMA programs with each `-fix-` one of the DMA, GIF, VIF and timing, the
VIF's with `-no-vu1instant` as well; and `programs/vu0-clamp/<mode>/`, our
own `vu0clamp` in each of VU0's clamp modes (ADR 0097): compiled for it, the
same as stock sync point by sync point and printing what stock prints
(`vu0clamp.<mode>.expected`), compiled for another mode, whose blocks with
VU0 instructions then run interpreted, and in its ordinary image, which
reads the mode as it runs;
`never-further`
(ADR 0005: the compiled run's output against the stock run's, line by
line; CTest runs the two it compares first), and for the console-recorded
VU programs `ps2n-static-microvu` (compiled EE code with PCSX2's VU and
IOP recompilers under it, as before G11: tells a fault of the VU provider
or of the IOP provider from one of the EE's) and `ps2n-static-vu-thread`
(PS2Native's providers with VU1 carried out on PCSX2's own VU thread, ADR
0051: held to the recordings as `ps2n-static` is; the picture a test
program's VU1 draws has it too, `frames/software/ps2n-static-vu-thread/vu`,
beside `stock-jit-vu-thread`, PCSX2's VU recompiler on that thread). Every
other configuration has VU1 on the CPU thread: a run with the thread on is
not compared with another sync point by sync point. For the programs of ours
that change their code or load some (those with a `<name>.capture.toml` beside
them) `first-build` (compiled from the executable alone, the run interprets that
code and reports it exactly as that file has it), `rebuilt` (compiled with that
file, the run interprets nothing of the program) and, for those with a
`<name>.earlier-capture.toml`, `earlier-capture` (compiled with a capture as it
was written before ADR 0091, the run interprets nothing of the program either,
and reports the code it loaded as `first-build` does).
Also
`selftest/tables-and-semantics`: our instruction semantics
against PCSX2's interpreter and recompiler (the FPU's and VU0's in each
rounding and clamping mode PS2Native follows, and with the game fixes that
change what they compute), the routines PCSX2 makes as it starts for an
`UNPACK` that runs past the end of a VU's memory, each called with numbers
in every vector register (they pass with PS2Native's change 0008 to them,
and fail without it: ADR 0105. A check made for a correction is run on the
code without it too: this one passed there at first, its call made once
the registers had been given back), and PS2Native's VU provider
against PCSX2's VU recompiler on random micro programs
(`host/selftest_vu.cpp`: 2,000 per VU in each of sixteen settings: the
clamp modes None, Normal, Extra and Extra + Preserve Sign, the last two and
one each of the first two with a third of the floats NaN; None with the
I-bit game fix, and with encodings PCSX2's VU recompiler knows nothing of;
Normal rounding to the nearest, down and up; Normal with the VU add/sub, VU
overflow, VU sync and full VU0 sync game fixes (what the last two leave in
`nextBlockCycles` compared too); Normal with the mVU flag hack off; and for
VU1 two more: as on PCSX2's VU
thread, where what a program's end tells the main thread is compared with
the rest, and with the VU XGKick sync game fix, its programs holding XGKICKs
of GIF packets that write nothing but NOPs, the transfer's registers
compared with the rest; a program that
differs is made as small as it still differs in and printed with the
registers it uses); and `selftest/vu-compiled`, the first 150 of those
programs per VU and setting with every block compiled ahead of time
(skipped without the self-test's capture in the build, failed when a
block had to be interpreted). The same self-test holds PS2Native's IOP
provider to PCSX2's IOP recompiler on 4,000 random IOP programs
(`host/selftest_iop.cpp`: registers, memory and cycle counts after every
stretch of time, and the addresses at which each holds a block; a
program that differs is made as small as it still differs in and
printed), and `selftest/iop-compiled` runs the first 1,500 of them with
every block compiled ahead of time (skipped and failed likewise). The
module tree has one test more, `selftest/module-stack-probe`: the stack
probe a module defines for itself (`__chkstk`, `runtime/module_entry.cpp`,
which no test program's code calls), on functions whose locals take up to
fifty pages, on a thread whose stack Windows commits a page at a time.

One test compiles beside a running program (ADR 0108), in the trees whose
compiled code is in modules and that build the wizard:
`programs/beside/compiled-while-it-runs`. `tests/beside_folder.cmake` makes a
game's folder for it in the build tree (`ps2n\beside-folder`: the host with
PCSX2's resources, `ps2n-remake`, a `make.txt`, the test program as the
executable its disc would boot, and a toolchain put together as the folder
for others has it, from LLVM's release in `deps`). `tests/programs/beside.s`
spends 3,000 frames in code it has put beside its executable, as a game is
in a level it has just loaded: its first build interprets that code, 4% of
the EE's cycles. The test (`tests/guest_test.cmake`, BESIDE) runs that build
with the code interpreted to its end, then again from the folder, held to
the console's pace, with `-compile-beside on`: the folder's own `ps2n-remake
--more` compiles the code, the host puts the modules in use, and the second
run is held to the first at every event test. It passes where a module was
put in use, no compile failed, and the interpreter carried out at most nine
tenths of what it did in the first run. It is skipped, and says so, where
`deps` has no LLVM release (a PS2Native folder made once fetches it) or the
computer has no processors to spare for the compile (`ProcessorsBeside`). No
other test runs beside it (`RUN_SERIAL`); other work on the computer is not
kept away so, and the compile has the lowest priority there is: where it has
linked nothing by the program's end the test fails, as it should. The
program is kept out of the configurations every other program goes through,
for its length (`PS2N_PROGRAMS_APART`), and has `stock-jit`, `ps2n-static`,
`same-as-stock`, `first-build` and `rebuilt` of its own in every tree.

## When a test fails

A failing test's files are in `build\windows-clang\ps2n\tests\<test name>`:
`core.log` (PCSX2's log), `guest.txt`, `actual.txt`.

A `lockstep`, `interpreters`, `modules-swapped` or `images-added` failure names the event test
where the runs part, a `same-as-stock` failure the sync point. The execution model's "Comparing
two runs" says how to go from there (`ps2n-host -sync`, `-sync-against`,
`-sync-detail`; they work under stock PCSX2 too).

## Looking at the generated code

Generated C++ is in `build\windows-clang\ps2n\generated`. To look at what
the recompiler makes of one program without building:
`build\tools-windows\bin\ps2n-recomp.exe info <elf>`. To read code at an
address, of an executable or of a raw image such as a BIOS:
`ps2n-recomp.exe disasm <file> --at <address> [--count n] [--base address]`.

## Known differences

A test that differs from the console recording goes into
`tests/ps2autotests-known-differences.cmake` only after its cause is known;
one whose run differs from the stock run, into
`tests/same-as-stock-known-differences.cmake`, likewise.

## What the host reports after a run

After a run, `ps2n-host` reports what the interpreter did. For a game whose
image is complete, "instructions inside the executable's code" must be
zero; when it is not, the line "compiled code handed over to the
interpreter" names the addresses. "The BIOS interpreted" says, piece by
piece, what of the BIOS was; with the BIOS compiled, that is 48
instructions at boot (blocks counted double) and one `di`/`eret` at
`8000517C`. "VU0's blocks of micro code" and "VU1's" say how many
different ones ran, compiled and interpreted; a line of its own says how
many instructions of encodings PCSX2's VU recompiler knows nothing of
the blocks held (carried out as it carries them out: not at all), and
another names what the VU provider does not carry out, where the run
stopped at it. "PS2Native's VU0 provider" and "VU1 provider" say how many
runs each had, of how many blocks and pairs, how many stopped because their
cycles were used, and how many of those used the last of them in a loop the
program only waited in, which passed at once (ADR 0091). "PS2Native's IOP provider" and "the IOP's blocks" say the
same for the IOP: its stretches of time, the blocks begun, formed and
thrown away, how many different blocks ran compiled and interpreted, how
many blocks PCSX2's IOP recompiler holds (none, when it carried out
nothing), and what the provider stopped at, if anything. Where compiled
code let times round of a loop pass, a line says so for each kind: loops of
one block that had reached a fixed point, and loops the program only waited
in, of several blocks or with a count (ADR 0075), each with the times round
not run and their EE cycles (`docs/execution-model.md`). "Loops the program
only waited in, found by looking ahead at an event test" (ADR 0106) are those
the runtime finds itself, in compiled code and interpreted: the times round not
run, their EE cycles, how often some were let pass, and how many of those times
the wait was known again; the line after it says how often it looked in vain, and
what ended those looks. In a game that PCSX2's
VU thread tells of its packets two more say before how many event tests it had,
and how often a loop was left alone because that thread was at work, by the look
ahead and by compiled code's two rules; and one, how often because a network
adapter or a hard disk is switched on
(`docs/execution-model.md`, "Waits an event test lets pass").
`-look-ahead places` (`game.ps1 -LookAhead places`) adds the places, each with
what ended most of its looks (an instruction shown as `nop` stands for a block
an earlier look found one in), and looks at every event test, where a game's run
rests while it finds nothing, at a wait it knows again too: one that is none ends
the run as failed, and so does one let pass while the VU thread was at work in a game
it tells of its packets. It is for checks, not for timings. With
`-look-ahead off` no event test looks, which is the same run and takes longer: so
one program is timed with it and without (`time-turns.ps1` side option
`+arg:LookAhead:off`), and held to itself. With VU1 on PCSX2's VU thread it is as
it was before ADR 0106 in one thing more: compiled code's own rules do not ask
what that thread is at. `programs/look-ahead/*` hold the test program `lookahead`
to the places it is to let time pass at, and to none beside them, and `vufinish`
to its waits for the VU thread being left alone, and to next to all of its packets
being noted, as fast as it goes and at the console's pace. A loop of `lookahead`
for a wait known again shows a mistake only where the wait is known at that place by
then, and to a place where it found nothing the look ahead comes back later and
later: where a change moves when it looks, or one of those loops, the mistakes they
are there for are made again, each on purpose
(`build\measure\full106\mutants106.ps1`).

"System calls of compiled code whose handler was run where the call was made"
(ADR 0109) is how many of a program's system calls had the kernel's code
entered from where compiled code made the call, and after how many of them
compiled code went on in place, at the instruction after the call
(`docs/execution-model.md`, "Events, system calls, threads"); the line about
the compiled code in use has the dispatcher's entries, which those calls no
longer make. With `-syscalls-in-place off` (`game.ps1 -SyscallsInPlace off`,
`time-turns.ps1` side option `+arg:SyscallsInPlace:off`) every system call
leaves compiled code as before, which is the same run and takes longer in a
program that makes many: so one program is timed with it and without, and
held to itself (`build\measure\play109\r1check109.ps1`: the fingerprint at
every event test, three runs at once). `programs/syscalls-in-place/*` hold
the test program `syscalls`, which makes 68,000 system calls, 20,000 of them
three calls deep and 8,000 from two threads through one function, to saying
so of them, to printing the same without, and to being the stock run without
too.

**A change to when a program's time passes is looked at with VU1 on PCSX2's VU
thread too** (`game.ps1 -Pcsx2VuThread`), as games are played. Every comparison
of two runs has VU1 on the EE's thread, where a run repeats, and shows nothing of
what that thread tells the program in the computer's time: ADR 0106's step was
the stock run in 35 sessions of 35 while two of those games lost pictures as
they are played. What shows it is how many micro programs a session starts
("PS2Native's VU1 provider: ... runs"), against the same program with the change
switched off. Such runs do not repeat, so it takes several of each, and no more
at once than the computer has cores for: with six at a time every way of running
Agent Under Fire's session starts 6% fewer. And it is looked at held to the
console's pace as well as without (`-ConsolePaceFrom 1`): only there does the
EE's thread sleep at the end of a frame, within an event test, and the rule that
had passed every other run missed what the VU thread told it meanwhile.
`play-games.ps1`'s part `thread` counts so for the games of its list, and says
whether each passed ("Games as they are played").

With `-mark` (`game.ps1 -Marks`), two lines give the same frames, the first
and the last among them: the wall-clock time at each, and the processor time
each of the three threads that carry a run had used by then, the CPU thread,
PCSX2's VU thread (0 where VU1 is not on it) and the GS thread (ADR 0075).
Between two frames, a thread that used as much processor time as wall-clock
time passed is the one the others waited for: where that is the GS thread, a
run's time says nothing of the game's code.

## Linux

Linux (step P4.7): `scripts/linux/build.sh` (its options are `build.ps1`'s)
and `test.sh` (`PS2N_BIOS=<BIOS image>`, `--build-dir` as `test.ps1
-BuildDir`, half the processors unless `--jobs`) are run in WSL 2 with Ubuntu 22.04 on this computer (ADR
0038), in a clone of the repository inside it, never on `/mnt/c` (Git for
Windows gives the working tree CRLF line endings, which PCSX2's shell
scripts do not run with). It needs CMake 3.25 or later (Qt 6.12), LLVM's
22.1.3 in `deps/llvm-22.1.3-linux`, and builds PCSX2's dependencies with
PCSX2's own script the first time. `scripts/linux/kit.sh` puts the Linux
folder together in `build/kit-linux` from the module tree built with
`--module on --wizard on` (`--archive`: a `.tar.xz` of it as well, which
keeps who may run a program): `kit.ps1`'s counterpart, with the libraries
a desktop Linux may not have taken from Ubuntu 22.04 into it (all but
those AppImages leave to the system, as PCSX2's own Linux release), each
finding the others beside it (`$ORIGIN`), and their licences
(`licences/Ubuntu`); `patchelf` does the run paths. Linux is reported as working only after
the maintainer's run on their own machine (ADR 0004); their run inside
this computer's WSL counts for P4.7, Linux then described as tested under
WSL 2 (ADR 0041). Inside WSL, Vulkan is the CPU's (llvmpipe) and OpenGL
the RTX through Mesa's D3D12 driver: a game played there takes OpenGL. A game the
maintainer may be playing on this computer keeps its pace: Linux builds and
tests on half the processors, Windows ones at below-normal priority.

## PCSX2's own programs

Never run stock `pcsx2-gsrunner` here: it writes into the maintainer's own
`Documents\PCSX2`.

## The website

The website: `scripts\windows\site.ps1 -Open` serves `docs` on this
machine as GitHub Pages serves it. It has no build step. The page repeats
numbers and states from `docs/game-log.md`, `docs/poc-log.md` and
`CLAUDE.md`'s "Where things stand": when one of those changes, change `docs/index.html` and the
date at its foot too (`docs/site/README.md` lists what comes from where).
It goes live when `main` is pushed. The repository's `README.md` repeats
the fewest of them (the version to download and its two files, the games
tried, where each system stands, the number of tests): a release, or a
change of one of those, changes it with the page.

## Batches on a computer someone is playing on

The development computer is the maintainer's, and they play on it. Whatever
runs for more than a moment keeps out of a game's way:

- **Look first.** Before anything heavy, see whether a game is running from
  `build\kit\games`, and read the answer before starting. The long scripts do
  it themselves, before each part (`Wait-NoGame`, `scripts\windows\common.ps1`),
  and wait until the game is closed.
- **Never stop a process a script did not start.** On 2026-11-21 a check
  stopped every `ps2n-host` it found and closed the maintainer's game. A
  script stops only a runtime started from its own folders (`Stop-StrayHost`).
- **On Windows: below-normal priority** (`Set-QuietPriority`), and **on a
  desktop of their own**, so that no window comes up over a game:

      & scripts\windows\hidden.ps1 -Script update-games.ps1 -Arguments '-Bios <BIOS image>' -Output build\measure\update-games.log

  Everything the script says goes to `-Output`; `hidden.ps1` writes "exit
  <code>" beside it (`...-hidden.log`) when it has ended, and, where it
  stopped a `ps2n-host` that had a box open there, what the box said: an
  assertion of PCSX2's (`pxFailRel`, a run that ends with -1) is told nowhere
  else. Call it with `&` from a PowerShell that stays, not through
  `powershell -File`. A session starts it in the background and reads the log
  when told it has ended.
- **Inside WSL: half the processors, at a lower priority**
  (`scripts/linux/common.sh`: `half`, `quiet`). `wsl.ps1` waits for a game
  played on Windows before it starts anything there.
- **A batch that builds** calls `build.ps1` in a process of its own, its output
  caught by `cmd` (`cmd /c "powershell -NoProfile -ExecutionPolicy Bypass -File
  scripts\windows\build.ps1 -BuildDir build\measure\<tree> > <log> 2>&1"`),
  never with PowerShell's `*>`: under that, a warning CMake writes to stderr
  stops `build.ps1`. `-BuildDir` is relative to the repository's root, which
  the script joins it onto.
- **One batch at a time** on each system, and a timing alone on the computer.
- **Look at the disk's room too.** A run held to another at every sync point
  has each of them written down, some 108 bytes: 9 to 44 GB for 30 of ADR
  0108's sessions of six minutes and 134 GB for one. Four such records at
  once, of a batch six games wide, and a trace beside them filled the
  system's disk on 2026-12-31, twice, for a minute or two each, and
  whatever else on the computer was writing then could not. Reckon a
  record by the session's event tests, all of them (`game.ps1 -Trace NUL`
  counts them). A script that writes such records looks at the room before
  each and stops the run that leaves less than a floor (`play-games.ps1`:
  `-StockAtOnce`, `-StockRoom`, `-RoomFloor`); a session does the same
  before a run of its own that writes them.
- **Writing that much can cost Windows its restore points.** The shadow
  copies of a drive, which System Restore's points and a file's "Previous
  versions" are made of, have a limit of their own on the disk. Windows keeps
  there what is written over, and past the limit it throws away the oldest
  copy (the System log, `volsnap` 33) or all of them (36). All of drive C's
  went at 21:34 of 2027-01-01, twelve minutes after a record of 141 GB was
  written beside a batch, and on five days before it, from 2026-11-28 on.
  Look at that log after such a batch and tell the maintainer what it says: a
  new restore point is theirs to make, and takes an administrator.
- **A window that has to be looked at** is opened muted (`window-check.ps1`),
  or on the hidden desktop: the sound comes out of the maintainer's speakers.

What is this computer's or a game's is not in the repository. The long
scripts take disc images, sessions and folders from their parameters and
from lists in the build tree, one line to an item, parts separated by `|`,
lines that begin with `#` left out:

| List | For | A line |
|---|---|---|
| `build\pgo\training.txt` | the runtime's profile of play (`runtime-profile.ps1`) | `<name> \| <disc image> \| <game folder> \| <session, or -> \| <frames, or 0> [\| vu-thread]` |
| `build\measure\timed.txt` | a timing, and the sessions a trial of PCSX2 runs again | `<name> \| <disc image> \| <measurement folder> \| <session> \| <renderer>` |
| `build\measure\update-sessions.txt` | the session a game folder is checked with, where the rule is not wanted | `<folder's name> \| <session's name or path, or ->` |
| `build/pgo/training.txt`, `build/timed.txt`, `build/update-sessions.txt` | the same inside WSL (`timed.txt` without the renderer) | |

A measurement folder is a copy of a game's folder, never the folder someone
plays from (`build\measure\<kit>\games`). `build\` holds all of this, the
maintainer's game folders with their memory cards and sessions, and the
profiles of play: it is never deleted or cleaned whole.

## Linux inside WSL, from Windows

`scripts\windows\wsl.ps1` runs one of `scripts/linux` in the clone inside WSL
(`~/ps2n` in Ubuntu 22.04), everything it says in a log on the Windows side:

    scripts\windows\wsl.ps1 -Script test.sh -Bios <BIOS image> -Log build\wsl\test.log
    scripts\windows\wsl.ps1 -Script build.sh -Sync tree -Arguments '--build-dir build/linux-clang-module' -Log build\wsl\build.log

- **`-Sync commit`** (the default) moves the clone's git to this tree's commit
  first (`scripts/linux/sync.sh`). The clone is left as it was where it has
  changes of its own, and the script says which.
- **`-Sync tree`** carries the working tree as it is, changes not committed
  too: to try a change on Linux before it is committed. Only files whose
  content differs are written, so nothing is built again for nothing. After
  the commit, `-Sync commit` finds the clone's files to be that commit's
  already.
- **Paths in `-Arguments` are Linux paths.** `C:\a\b` is `/mnt/c/a/b` there.
  Quote a path with spaces in single quotes.
- **Never sync while a script runs there.** A shell reads its script as it
  goes: a file changed under it breaks the run.
- **The clone's `origin` is GitHub's.** `kit.sh` names it in a folder's
  licences as where the source is.
- **For one command of your own,** write it into a file in the scratch folder
  and run `wsl.exe -d Ubuntu-22.04 -- bash /mnt/c/<that file>`: a command line
  given to `wsl.exe` loses its quotes on the way.
- **Ubuntu updates itself there** (`unattended-upgrade`;
  `/var/log/apt/history.log` says when). Where it replaces system headers,
  a tree that was not built since refuses to: "file '/usr/include/...' has
  been modified since the precompiled header ... was built". Delete that
  tree's precompiled headers (`find build/<tree> -name cmake_pch.hxx.pch
  -delete`) and build it again; the tree is compiled whole (2026-12-25:
  `linux-libc-dev` at 17:20, between two builds of the same afternoon).
- **Space freed inside WSL stays in its disk file** until the file is
  compacted. With nothing running there:
  - `wsl.exe -d Ubuntu-22.04 -u root -- fstrim -av`;
  - `wsl.exe --terminate Ubuntu-22.04`;
  - `wsl.exe --manage Ubuntu-22.04 --compact`.

  The file is `%LOCALAPPDATA%\wsl\{...}\ext4.vhdx` (ADR 0065).

## The maintainer's game folders brought up to date

After a change the maintainer wants in their games, their folders get the new
programs the way a user's do, by the wizard (ADR 0048), and each is checked:
`scripts\windows\update-games.ps1`, and `scripts/linux/update-games.sh`
inside WSL. Their help has the parts.

- **Which folders.** On Windows, those of `build\kit\games`. Inside WSL, those
  of `build/PS2Native/games`, where there have been none since Jak and
  Daxter's was deleted (ADR 0065). Asked about "my game folders",
  say both places.
- **Only at the maintainer's word,** and after the commit: the PS2Native
  folder is made from a tree with nothing left to commit, since its licences
  name the commit and say so when the tree had changes.
- **A trial first where the change is new:** the same script on copies
  (`-Games <a folder of copies>`, without the `build` and `kit` parts).
- **What is checked:** each folder compiles what the new programs change of its
  game (nothing, or minutes); the start of one of its sessions, run again with
  the new programs, is the session at every fingerprint compared; the wizard
  asked again finds it up to date and changes nothing; its memory cards are the
  bytes they were.
- **Say so when reporting:** what each folder compiled ("What an update compiles
  again" above), and which of those that have counted how their game is played
  count once more after their next session of three minutes: those whose game's
  own code was compiled again (ADR 0049, ADR 0072). Up to 0.6 every update had
  every game compile again whole.

      & scripts\windows\hidden.ps1 -Script update-games.ps1 -Arguments '-Bios <BIOS image>' -Output build\measure\update-games.log
      scripts\windows\wsl.ps1 -Script update-games.sh -Bios <BIOS image> -Log build\wsl\update-games.log

## Compiled games timed against stock PCSX2

`scripts\windows\time-games.ps1` times the sessions of `build\measure\timed.txt`,
stock PCSX2 and the compiled game in turns; inside WSL, `release.sh --parts
stock,time` does it for `build/timed.txt`.

- **Stock PCSX2 is built as its releases are,** in a tree of its own
  (`build\windows-clang-stock`: link-time optimization, no profile, none of
  PS2Native's changes to PCSX2's code), never timed on the runtime with the
  profile. After a move to another PCSX2 that tree is built again, from
  nothing where PCSX2's dependencies changed.
- **Both sides run with PCSX2's VU thread on,** as PCSX2 has it by default
  where there are three cores or more. Say which stock PCSX2 a number is
  against whenever one is quoted (ADR 0051). Agent Under Fire's runs with the
  thread on part from their session, stock and compiled alike: its numbers
  are still times of the same work.
- **Nothing may run interpreted in the compiled run.** The script's lines say
  it of the EE's code only. Of the I/O processor's and the vector units' the
  run's log does ("blocks of micro code: ... 0 interpreted"): read it. After
  a change of how blocks are planned, a folder's captures lack the changed
  ones until a session has been played with the new programs and the folder
  has compiled itself again. Timed before that, on 2026-11-30, Agent Under
  Fire (played in the VUs' Extra mode, whose plans ADR 0069's third step
  changed) took 12% less time than it takes: its VU1 code was slower on the
  VU thread, and the game went another way, with 6.7 million VU1 programs
  where there are 10.4 million. A copy's captures are made anew from a run of
  its session: what the run wrote down (`vu-capture.toml`, beside its log)
  into a folder of its own under the copy's `sessions`, then the copy's
  `ps2n-remake --before-play`, and that folder taken away again.
- **A measurement folder has its own counts,** taken on another session than
  the one timed, and a session that is timed is never among the profile's
  training runs. They are of one shape of code: a header or the recompiler
  that changed since leaves the counts of the functions it changed unused,
  and a copy does not count anew by itself as a folder someone plays from
  does. Before a release is timed, `work\count-again.txt` in the copy and
  `ps2n-remake` without `--before-play` (its session has to say
  `frames-a-second`). On 2026-11-30 the copies' counts were eight days old:
  made anew, Killzone stood at 0.936 of stock PCSX2's time, where the old
  ones gave 0.948 (ADR 0070).
- **Alone on the computer,** two rounds at least, the order turned round every
  other round. A difference smaller than the rounds' spread is not one. Two
  runtimes, or two ways of compiling, that stand less than 2% apart are run in
  ten alternating rounds or more, with the difference's standard error: on
  Jak and Daxter 1.5% in six rounds was chance in the ten after (ADR 0071),
  and 0.8% in four rounds likewise (ADR 0070).
- **Before a release's notes quote a number,** its own runtime is timed.

### More than two sides, and a change against the tree without it

`scripts\windows\time-turns.ps1` times any number of sides on the same list's
sessions, round after round, the order turned by one every round, and gives
for every two of them the difference round by round with its standard error
(ADR 0075). Its help has the form of a side: a name, `stock-jit` or
`ps2n-static`, where its runtime is, and optionally another copy of the
folder and options.

- **What a compiled game owes to how the runtime is built, and what to its own
  code:** three sides. Stock PCSX2; PCSX2's own recompilers on the release's
  runtime; the compiled game on it:

      & scripts\windows\hidden.ps1 -Script time-turns.ps1 -Output build\measure\turns.log -Arguments '-Bios <BIOS image> -Rounds 10 -Sides stock=stock-jit@build\windows-clang-stock,jit=stock-jit@build\windows-clang-module,ps2n=ps2n-static@build\windows-clang-module'

  The first against the third is what `time-games.ps1` gives. The second
  against the third leaves out what the profile of play gives the release's
  runtime, which stock PCSX2 does not have.
- **By processor:** the options `+iop-jit` and `+vu-jit` (`+vu0-jit`,
  `+vu1-jit`) have a side run the compiled game with PCSX2's IOP or VU
  recompiler in the place of PS2Native's provider (`game.ps1 -IopPs2n off`,
  `-VuPs2n`).
- **A change to the runtime:** the runtime of the tree without it put aside
  first (`ps2n-host.exe` and `ps2n-host.pdb`, in a folder of
  `build\measure\runtimes`), and two sides, that folder and the tree. Both
  are built the same way, each with a profile of play made from its own
  source. Two builds of the same source can differ by 1% (a profile made
  again, where the linker puts things): under that, a second pair of builds,
  or what the change was to remove counted in the run's report and seen gone
  from the profile.
- **A change to the generated code or its headers:** two copies of each
  measurement folder, each compiled by its own toolchain and counted anew
  ("A measurement folder has its own counts", above); a side names its copy
  by what follows the list's folder's name (`@<suffix>`). ADR 0075 put the
  copies as they were aside (`kit75\games\<game>-asis-base75`) before the
  rehearsal brought the folders up to date, and timed them with the runtime put
  aside with them (`@build\measure\runtimes\base75@-base75`).
- **Where the module version changes, every runtime the timing uses is built
  again, stock PCSX2's tree too:** a runtime loads a folder's modules under
  PCSX2's recompilers as well, and refuses those of another version ("cannot
  load the module of compiled code ... (error 127)", 2026-12-04): its side gives
  no time while the others run. Try every side on a few hundred frames first.
- **`-Marks`** has the parts of a session between those frames compared too,
  and every run's line has the three threads' processor time ("What the host
  reports after a run").

### Line tables in a folder's own compile, for a profile

`game.ps1 -TimeProfile` names a module's functions and generated lines only
where the module has line tables. A folder's own compile leaves them out, and
`make-game.ps1 -LineTables` compiles without the folder's counts of play, so
that its modules are not the ones timed. With `PS2N_LINE_TABLES` set in the
environment, `ps2n-remake` (and the wizard) compile with them and link a
`.pdb` beside each module (`wizard/platform.h`, `LineTables`): for
measurements only, on a copy of a measurement folder. Every file compiles
again, since what a file is compiled with is part of what its object is made
from, and again once it is no longer set. The copy keeps its counts
(`work\count-again.txt` taken away before its `ps2n-remake --before-play`),
and `Use-ReadyModules` puts the `.pdb` files in place with the modules.

- **Its code is the code timed,** but for functions with no name outside their
  file: their counts are filed under the path of the folder that counted, so a
  copy compiles them without (ADR 0075 found one object of 96 of Gran Turismo 3's
  module and one of 78 of Killzone's so). Compare the objects' instructions
  (`llvm-objdump -d` of `work\objects` in both folders, leaving out the lines
  that name sections); the modules' bytes differ wherever their code is placed
  differently.
- **The profile looks for each module's `.pdb` beside it** (`host/profile.cpp`,
  since 2026-12-04): a runtime built before looks only where the module was
  linked, a work folder that is gone, and needs `_NT_SYMBOL_PATH` set to the
  folder.
- **A compiled function the compiler put into another is named as itself,**
  with its own generated line and "in" the function it stands in. Without
  that, a third to a half of a game's compiled code was filed under the lines
  that call functions.
- **What the compiler put into a function,** where a module grows: its
  address from the `.pdb` (`llvm-pdbutil dump --publics`: an offset in section
  1, past `0x1000` and the image base `0x180000000`), the addresses of its
  instructions (`llvm-objdump -d --start-address --stop-address` of the
  module), and each named by the function its line is in, the innermost
  (`llvm-symbolizer --inlines --obj=<module>`), counted by name; all three in
  the Visual Studio install's `VC\Tools\Llvm\x64\bin`. To try a change on one
  generated file of a folder, compile it alone with the folder's own
  `toolchain\bin\clang-cl.exe`, the options `CompileArguments` gives
  (`wizard/platform.h`), its counts (`/clang:-fprofile-use=` its
  `captures\profile.profdata`; left without `-Wno-profile-instr-out-of-date`,
  the compiler says where they no longer match) and `/FIps2n/asm.h`, and count
  each function's instructions (`llvm-objdump -d` of the object); from Git
  Bash with `MSYS_NO_PATHCONV=1`, or its `/` options become paths. How ADR
  0089's compiler was found putting whole functions into others
  (docs/app-log.md).

## A release

A release is made from a tree that is committed and pushed, its version in
`version.txt`, never a file named `VERSION` (ADR 0042). Both systems go
through the same parts (`scripts\windows\release.ps1`,
`scripts/linux/release.sh`; their help has them).

1. **The version and the commit.** `version.txt`, the documents, then commit
   and push, at the maintainer's word. From here until both downloads are
   made, nothing in the tree changes, documents neither: the folders'
   licences name the commit and say so when the tree had changes.
2. **Windows:**

       & scripts\windows\hidden.ps1 -Script release.ps1 -Output build\release\release.log -Arguments '-Bios <BIOS image> -Training <list> -Image "<disc image>" -Session "<a session of it>" -Disc "<a disc in another format>" -Earlier "<that game's folder as the release before made it>"'

3. **Linux,** at the same time or after:

       scripts\windows\wsl.ps1 -Script release.sh -Bios <BIOS image> -Log build\wsl\release.log -Arguments "--training <list> --patch-archive '<PCSX2's patches.zip>' --image '<disc image>' --session '<session>' --disc '<disc>' --earlier '<folder>' --to /mnt/c/<this tree>/build/release/<version>"

4. **Read both logs.** Every test passes in the trees the downloads are made
   from, none skipped; each download, unpacked, makes a game and runs a session
   again as itself; the PS2Native of the release before brings itself up to date
   with it, and its game; a folder of the release before is brought up to date.
5. **Time it,** alone on the computer: `time-games.ps1`, and `release.sh
   --parts stock,time`. The copies timed have counts, and captures, of this
   code ("Compiled games timed against stock PCSX2"): made anew after the
   `training` part has given them this tree's programs and before the
   `profile` part, where the code has changed since they were made.
   Where nothing that runs a game changed since the last release (0.15, ADR
   0101), this step and the parts `first`, `training` and `profile` are left
   out: the profile of play is of this code already. Each download's `ps2n-host`
   is then held to the last release's, its instructions function by function with
   the addresses in them taken out (`build\measure\su100\same-functions.sh`,
   `same-functions-linux.sh`, half a minute each), and the notes say whose speed
   figures they give.
   Where the last step's program was timed and checked whole just before the
   release (0.16, ADR 0107), its own profile of play is put in
   `build\pgo\runtime-windows.profdata`, the part `profile` is left out on
   Windows, and the release's `ps2n-host` is held to that program the same way
   (`build\measure\full106\samecode.sh`, 15 s): counted again, the profile gives
   another program, which can be 0.9% slower. The timing has the last release's
   runtime as a third side in the turns (`build\measure\release-16-time.ps1`).
   What a game compiles beside itself no part of the scripts tried until 0.16,
   whose download's game was played in a window by hand
   (`build\measure\window-16.ps1`); the part `played` does it since (below).
6. **The notes,** `build\release\notes-<version>.md`: what it is, the two
   downloads with their SHA-256, how it works, what it needs, the games tried,
   known limits, the licences. Each speed claim says which stock PCSX2. The
   maintainer reads them first.
7. **The draft:** `scripts\windows\release.ps1 -Parts draft`. Nothing is
   public yet.
8. **Published at the maintainer's word,** by them or by the session: `gh
   release edit v<version> --draft=false`. The tag is made then. From that
   moment every PS2Native that opens offers it (ADR 0100). One that has to be
   held back is made a draft again (`gh release edit v<version> --draft`), at
   the maintainer's word: by GitHub's documentation its list shows drafts only
   to those who may write to the repository, so no PS2Native finds it any more.
   (Not tried here on a release. With only its files taken away it would still
   be named, as one to install by hand.)
   Then what only a published release can show: both files fetched without
   signing in are the ones made here, and a PS2Native in a folder of its own, of
   the release before or said to be, finds the release in GitHub's list, fetches
   it, and is the download to the byte (`build\measure\published-16.ps1`,
   `published-16.sh`, half a minute).
9. **After it is published:** at the maintainer's word their own PS2Native
   folders are made again from the release's commit (`-Parts theirs`,
   `--parts theirs`) and their game folders brought up to date (`-Parts
   saves,update,remake,check,again`). Then the website's downloads and the
   README move to the version, in a commit of its own with the records (a
   draft's files are not public before). `-Parts theirs` refuses a tree with
   changes not committed, and `--parts theirs` a clone whose commit is no
   longer the one pushed: records written since the release's commit are set
   aside while it runs, and put back.

`-Rehearsal` (`--rehearsal`) goes through it on any tree, into
`build\release\rehearsal`: it makes no draft and leaves the maintainer's
PS2Native folder alone.

**The part `played`** (Windows; ADR 0108) unpacks the download once more, into
`<release>\played`, and runs `play-games.ps1` on it for the games of `-Played`
(`build\measure\play-games.txt` by default): each made by the download's own
wizard, played in a window as a player has it, and its session looked at again
("Games as they are played"). The game the part `unpacked` made is the next
release's `-Earlier` and is played by nothing. A part of a game that did not
pass fails the release's run, and `played\results.txt` has which and why.
Without the list the part says that the download was not tried as a game is
played, and goes on. A game takes half an hour of the computer, with nothing
else on it (DOA 2 on 0.16's download: 1,952 s, the wizard's two minutes
among them), and two to twelve minutes more since the part `after` makes its
counts of play (ADR 0109; DOA 2's: two), and one whose session is held to
stock PCSX2 in a record of
tens of gigabytes takes longer: the list is the maintainer's to choose. On
Linux no part does it: the hidden desktop is Windows'.

**What an earlier PS2Native reads of a release stays as it is** (ADR 0100;
"PS2Native bringing itself up to date", above): the tag, the downloads' names,
what is at their root, `version.txt`. The scripts' `update` part has the release
before's own PS2Native install the new one, so `-Earlier` is that release's game
where its download made it, in `build\release\<version>\check\PS2Native\games`.

What has gone wrong before:

- **The training folders' modules have to be this tree's.** Where the module
  version changed, the training runs would not load them: the `training` part
  brings each folder up to date and compiles it first. On Linux each training
  folder is one made on Linux.
- **A header's line ends made every game look at each of its files.** The
  wizard knows a compiled file by the bytes of the headers it is compiled with,
  and git writes a file it changes with Windows' line ends: between 0.15 and
  0.16 `ops_fpu_full.h` had come to have them, its text the same, and every game
  on Windows would have looked at each file of its EE code again at the update
  (14 s for Jak and Daxter, none of them compiled). Linux said "Nothing to
  compile" where Windows did not, which is how it was found; for 0.16 the header
  was given 0.15's bytes by hand. Since ADR 0108 the scripts that make a
  PS2Native folder (`kit.ps1`, `kit.sh`) write PS2Native's own sources of the
  toolchain with Unix line ends whatever the tree has, so that the same text is
  the same bytes. (To see what an update does to a game, bring it up to date
  where it is. A copy in another place compiles every file there first, LLVM's
  code having the source's path in it, and that was once taken for the headers'
  doing.)
- **A profile made again under the same name** is compiled with: the build
  gives the compiler a copy named after what the profile holds. What was
  compiled with two profiles does not link.
- **A rehearsal writes over the profile of play,** and keeps the one before
  only where no rehearsal has kept one yet
  (`build\pgo\runtime-windows-before-rehearsal.profdata`, of 2026-11-25): put
  the current one aside by hand first (0.6's is
  `runtime-windows-0.6.profdata`, ADR 0075; inside WSL
  `build/pgo/runtime-linux-0.6.profdata`).
- **A training session played with the game's patches needs PCSX2's archive
  of them** (Agent Under Fire's): on Windows `game.ps1` takes the installed
  PCSX2's own, `C:\Program Files\PCSX2\resources\patches.zip`; inside WSL,
  `release.sh` is given it, a rehearsal too (`--patch-archive '/mnt/c/Program
  Files/PCSX2/resources/patches.zip'`). Without it the run ends at once with
  4, "the game's patches need PCSX2's archive of them" (2026-12-04).
- **A session run again whole from a freshly made folder is a first session:**
  what the game's opening did not meet is interpreted (until ADR 0080 the
  wizard played no opening, and most of the code was). It is a check, not a
  timing. To compare a first session with the release before, run both
  versions' check folders alone on the computer, in turns
  (`build\measure\release-07-first2.ps1`), this version's made again with
  `ps2n-wizard --no-opening` where the one before had no opening: 0.7's took
  5% longer on Windows than 0.6's, the vector units' interpreter the same
  code at another address (docs/app-log.md, 0.7).
- **The PS2Native folders made from the release are compared with the
  downloads,** file for file, their games and PCSX2's patches aside: the
  zip's entries hashed against `build\kit`, the tarball unpacked against
  `build/PS2Native` inside WSL. On 2026-12-04 that found a recompiler a
  trial build had made in the shared tools tree ("Build", above).
- **`build\release\PS2Native` is 0.1's own folder,** kept to try updates on. A
  version's files are in `build\release\<version>`. Only the last release's
  are kept: the game its download made, in `check`, is the next release's
  `-Earlier` (ADR 0065).
- **Jak and Daxter's timed session** is in `build\measure\sessions\jak`, since
  the maintainer's folder of it was deleted (ADR 0065). It is the `-Session`
  the downloads of 0.5 were tried with.
- **The disc in another format** (`-Disc`, `--disc`) is Primal's `.chd`, in
  `C:\ps2\primal`, since Silent Hill 3's was deleted (ADR 0065).
- **GitHub shows a file's size in binary megabytes,** rounded to the nearest
  (145,253,068 bytes, 138.52 of them, show as 139 MB).
- **The draft's tag is made on the commit checked out** (`--target` is
  `HEAD`), and `-Parts draft`, like `theirs`, refuses a tree with changes. Make
  the draft before committing anything after the release's commit, and set
  aside the records written since (`git stash push -- <files>`) while it runs
  (0.10, 2026-12-08).
- **A correction to a published release's notes** is marked as a correction,
  and nothing else of the release is touched.

## A newer PCSX2 tried, and the move to it

PS2Native follows one version of PCSX2, the submodule's. Trying a newer one
moves nothing (ADR 0053, ADR 0061):

    scripts\windows\try-pcsx2.ps1
    & scripts\windows\hidden.ps1 -Script try-pcsx2.ps1 -Arguments '-Tag <tag> -Bios <BIOS image> -Parts all' -Output build\pcsx2-try\<tag>\all.log

- **The check,** the first line above, takes a minute and builds nothing. It
  says what PCSX2 changed since the version followed, and which of the files
  changed PS2Native follows or compiles: `scripts/pcsx2-watch.txt` lists
  those, each with what follows it. Add a file to that list when PS2Native
  comes to follow it.
- **The trial** is made in a worktree beside the repository, on a branch of
  its own, with build trees of its own. A tree built before PCSX2's
  dependency package changed mixes objects of both and the wizard built so
  crashed: never build a newer PCSX2 in the trees of the one followed.
- **Following what PCSX2 changed** is work done in the worktree, between its
  `build` and its `test`, until every test passes: semantics follow PCSX2's
  recompiler, and the console where a recording shows the recompiler wrong
  (ADR 0005). A list of known differences changes only with the cause known.
  Nothing is committed.
- **Where PS2Native's description of PCSX2's structures changes**
  (`runtime/include/ps2n/pcsx2_layout.h`), the module version is raised
  (`kGameModuleVersion`, `runtime/game_module.h`). The move to v2.9.189 forgot
  it, and modules compiled before crashed on the new runtime. The `build`
  part says so when the one changed and the other did not.
- **Where PCSX2's own code does not build here** (v2.9.198 left out an
  include that only a newer standard library than Ubuntu 22.04's brings in),
  the fix is a patch in the worktree's `patches/pcsx2`, in the form of the
  others, and is reported: whether PS2Native carries it is the maintainer's
  to decide (ADR 0050). The submodule is never edited.
- **A test that expects a difference fails when the difference ends.** A
  correction of PCSX2's turns up there: the run then says which entry of the
  lists of known differences to take off, and why.
- **Where PCSX2's scripts for its dependencies changed,** the worktree needs
  the package made from them: `-FetchDeps` fetches PCSX2's own, about 170 MB,
  at the maintainer's word. That path has not run yet.
- **The report,** `build\pcsx2-try\<tag>\report.md`, goes to the maintainer,
  who decides whether PS2Native moves.

A move, at their word, is the worktree's changes brought into `main` and
committed there (ADR 0054):

- the submodule at the tag, here and inside WSL (`sync.sh` fetches PCSX2's
  commit into the clone's own);
- PCSX2's dependency package in `deps`, where it changed, the one before kept
  beside it, and every build tree built again from nothing;
- the places that say which version PS2Native follows
  (`build\pcsx2-try\<tag>\names.txt` lists where the old one is named):
  comments that say what a file was transcribed from, the README, the website,
  `CLAUDE.md`'s "Where things stand";
- stock PCSX2's trees built again at the new version, before anything is timed;
- the worktree and its branch taken away: `try-pcsx2.ps1 -Tag <tag> -Remove`.

PCSX2's GitHub is read without signing in, and never written to
(`CLAUDE.md`, "PCSX2"): `git ls-remote` and `git fetch` for its source, the
API's `repos/PCSX2/pcsx2/...` for an issue or a pull request, sixty requests
an hour.
