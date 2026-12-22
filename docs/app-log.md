# Phase 4 log: the user application

What Phase 4 does and measures, step by step. The design and the steps are
[phase4-proposal.md](phase4-proposal.md), as the maintainer decided it on
2026-11-16 ([ADR 0028](adr/0028-phase-4s-design-a-shipped-compiler-and-game-modules.md)).
Every number is from a run on this computer (Windows 11, i5-14600KF), with
its date. Nothing here comes from a game or a BIOS but counts and times.

| Step | Pass criterion | State |
|---|---|---|
| P4.1 The module's cost | Every test passes; the game's time measured against today's build, and the cost put to the maintainer | **Measured** (2026-11-16): every test passes with the compiled code in a module of its own; Agent Under Fire takes the time it takes with the code built into the host (its script 1.17 times stock PCSX2's time against 1.18; the maintainer's second session replayed, 0.98 of the built-in code's time, its fourth mission 0.95); the generated code is 4 to 8% larger. **Done** (2026-11-17): put to the maintainer, who chose a loader of PS2Native's own if it made the game faster; the code it would give, which reaches the core directly, measured slower, so a module reaches the runtime through its import table ([ADR 0029](adr/0029-a-games-module-reaches-the-runtime-through-its-import-table.md)) |
| P4.2 Freestanding generated code | A game module compiled with nothing but `clang`, `lld` and PS2Native's own headers; every test passes; a game is still the stock run | **Done** (2026-11-17): the generated code compiled against PS2Native's description of PCSX2's structures, which the runtime checks against PCSX2's own (636 assertions when it is built, the settings' bits when it starts), with no system header and no standard library, into four modules (the programs' EE code, the BIOS's, the micro code, the IOP's code) linked with the host's import library and nothing else; every test passes (533) in the three build trees; Agent Under Fire's script is the stock run at every sync point from the modules, and the maintainer's sessions replayed are the sessions at every fingerprint; the modules take what P4.1's module took (the script 1.17 times stock PCSX2's time, built in 1.19) |
| P4.3 The shipped toolchain | A game compiled and run on a computer with nothing else installed (a fresh Windows user, without Visual Studio) | **Done** (2026-11-17): the toolchain is LLVM's own 22.1.3 ([ADR 0030](adr/0030-the-wizards-compiler-is-llvms-own-release.md)), whose code is the code the development builds make, byte for byte; a folder of 254 MB (`scripts\windows\kit.ps1`) and one command in it (`make-game.ps1`) compile Agent Under Fire from its disc image and the BIOS (101 seconds here); on the maintainer's Windows 10 laptop, without Visual Studio, in about 8 minutes into the same code, byte for byte, and the game played there for 15 minutes within 3% of the console's pace, a run this computer replays at every fingerprint. The run found the session record missing two things (the patches as applied, the BIOS's ROM images), put right |
| P4.4 The packaged game | Killzone and Agent Under Fire run from their folders, at the console's pace, the same runs as from the development host | **Done** (2026-11-17): a game is a folder that plays it (`make-game.ps1 -Title`), started from a launcher named after the game, which starts the runtime beside it with the folder's settings, without a console, and says why when it cannot play; the sessions written down in the folder. Killzone and Agent Under Fire, started from their launchers, played at the console's pace (50.00 frames a second in play), nothing of their code interpreted; the maintainer's four sessions of Agent Under Fire and three of Killzone's from the development host, run again from the folders, and the launchers' sessions run again by the development host, are the sessions at every fingerprint. Killzone's code needed a module to have its own stack probe (`__chkstk`), which a test of the module tree holds |
| P4.5 The wizard | A game packaged from the disc image and the BIOS with every default accepted, without a command line | **Under way** (2026-11-17): the maintainer's word that it goes through all of PCSX2's settings, and how ([ADR 0032](adr/0032-the-wizard-goes-through-pcsx2s-settings.md)); PCSX2's own per-game settings pages work in `ps2n-wizard`, compiled unchanged, what PS2Native carries out in PCSX2's place fixed; a game's settings are a file in its folder that the runtime reads (`-packaged`), and a session played so is run again at every fingerprint; the five steps, from the disc image to a folder that plays the game, in `PS2Native.exe` at the root of the folder `kit.ps1` makes: Agent Under Fire made with every default accepted in 336 seconds, and played from its folder at the console's pace. **Done** (2026-11-18): the maintainer made a game the project had never run, Gran Turismo 3, without a command line (three settings changed, the rest accepted), which counts for the criterion ([ADR 0033](adr/0033-the-wizards-step-ends-what-the-folder-needs-for-others-is-a-step-of-its-own.md)); its code, loaded from its own data, was interpreted in its first session, which wrote it down, and the folder made again from that played at the console's pace. What was left of the step is P4.8's |
| P4.6 New code in play | A session that meets new code finds it compiled at its next start | **Criterion met** (2026-11-18): a game's folder carries its own toolchain, and when a session ends its launcher starts `ps2n-remake`, which compiles what the session met, only what changed, in the background, with an icon and a notification, for the next start ([ADR 0034](adr/0034-a-game-compiles-new-code-with-its-own-toolchain-and-says-so.md)); a fresh folder of Gran Turismo 3: what its first session interpreted (5,871 blocks of its code, 7,846 of the IOP's, 15 of VU1's, the BIOS's kernel) all compiled at the next start, the third session interpreting nothing of it; the code met outside the executables compiled in 16 parts (that compile 151 s to 27 s); the maintainer's fourth game, Jak and Daxter, played from a folder the wizard made for 39 and then 23 minutes at the console's pace, 0.17% and then 0.04% of the EE's cycles interpreted, what each session met compiled about a minute after it |
| P4.7 Linux | The maintainer's own run inside the Ubuntu 22.04 of WSL 2 on this computer ([ADR 0041](adr/0041-p4-7s-run-inside-wsl-on-the-development-computer.md); at first their Linux laptop, [ADR 0038](adr/0038-p4-7-built-and-tested-on-a-linux-inside-the-development-computer-first.md), which is not theirs to use; [ADR 0004](adr/0004-proof-of-concept-environment.md)): a game made with the wizard from its disc image plays from its folder at the console's pace, and what a session meets for the first time is compiled for its next start (the session's proposal, accepted). Linux is then described as tested under WSL 2 until a Linux machine of its own runs it | **Under way** (2026-11-19), at the maintainer's word ([ADR 0037](adr/0037-p4-8-done-a-game-does-not-play-while-it-compiles.md)), built and tested first on a Linux inside this computer, WSL 2 with Ubuntu 22.04 ([ADR 0038](adr/0038-p4-7-built-and-tested-on-a-linux-inside-the-development-computer-first.md)): every test passes on Linux (534; two of them, the self-tests on blocks compiled ahead of time, were skipped there and counted so until 2026-11-22: "The tests on Linux, and the self-tests' compiled blocks there"), the compiled code in the host and in shared objects of its own; the game's window an X11 one, with the notice over its picture; the launcher, the wizard and the recompile working there, and the folder for Linux put together (`scripts/linux/kit.sh`): with it, inside that Linux, Silent Hill 3 made from the maintainer's `.chd` as without PCSX2 in 123 s, played from its folder by its own launcher at the console's pace (49.72 frames a second of 50), what its first session met compiled in the background, and the next session interpreting none of the IOP's code and 0.00% of the EE's cycles. **Done** (2026-11-19), with the maintainer's run inside WSL ([ADR 0041](adr/0041-p4-7s-run-inside-wsl-on-the-development-computer.md)): Jak and Daxter made with the Linux wizard from its `.iso` and played from its folder for five sessions, what each met compiled in its window when it ended, the later ones on compiled code alone at about 90% of the console's pace there (Silent Hill 3 99.3%); the transparent parts of characters on WSL's OpenGL are not there on PCSX2's software renderer. The maintainer's words: "I guess it's good", then "Let's create releases on Github" ([ADR 0042](adr/0042-releases-on-github-beginning-with-0-1.md)) |
| P4.8 The folder for others | On a computer without PCSX2, a game made with the wizard from a `.chd` image, its patches fetched at the user's word, and the folder carrying the licence of everything in it (the session's proposal, [ADR 0033](adr/0033-the-wizards-step-ends-what-the-folder-needs-for-others-is-a-step-of-its-own.md)) | **Under way** (2026-11-18), before P4.7, at the maintainer's word ([ADR 0036](adr/0036-the-folder-for-others-how-p4-8-is-done.md)): a disc in any format PCSX2 plays, read through PCSX2's own readers; the executables chosen; PCSX2's archive of patches fetched at the user's word or given; a fixed setting in a game's settings file refused; the licence of everything in the folder, Qt's made from Qt's own SBOMs. On this computer the wizard made Silent Hill 3, a game the project had never run, from the maintainer's `.chd`, as without PCSX2, its patches fetched, in 155 s, once a function the recompiler made of a megabyte of its data was cut into pieces. **Done** (2026-11-18): on the maintainer's Windows 10 computer, which has no PCSX2, Silent Hill 3 made with the wizard from its `.chd`, PCSX2's patches fetched at the button, and played from its folder for four sessions: "Everything went flawlessly" ([ADR 0037](adr/0037-p4-8-done-a-game-does-not-play-while-it-compiles.md)). At the maintainer's word with it, a game does not play while it compiles: started while its own recompile compiles, its launcher waits for it, in a window that says so, and then plays with what it compiled |

## How to run it

The compiled code in modules of its own, in a build tree of its own beside
the usual one, with the same game, BIOS and captures:

```powershell
scripts\windows\build.ps1 -BuildDir build\windows-clang-module -Module on -Game <boot executable> `
    -GameMore '<executable>|<executable>' -GameCapture <file> -Bios <BIOS image> -BiosCapture <file> `
    -VuCapture <file> -IopCapture <file> -Pgo off
scripts\windows\test.ps1 -Bios <BIOS image> -BuildDir build\windows-clang-module
scripts\windows\game.ps1 -Image <disc image> -BuildDir build\windows-clang-module ...
```

The tree remembers `-Module` as it remembers `-Game`; `build.ps1` then
builds the four modules (`ps2n-modules`: `ps2n-game`, `ps2n-bios`,
`ps2n-vu`, `ps2n-iop`) with `ps2n-host`. Without `-Module on` the compiled
code is built into the host as before (P4.2, "Every test"). `-Module
imports` compiles the generated code as for a module and links it into the
host all the same, whose linker fills the import table's entries itself:
what reaching the core through the import table costs, alone, the modules'
files apart (below).

## P4.1 The module's cost

The question: what it costs in speed for a game's compiled code to be a
module of its own, loaded by a runtime built without it, as a user's
computer will build it (ADR 0028), before anything else depends on the
answer.

### What was built (2026-11-16)

- **The module.** With `-Module on` (`PS2N_GAME_MODULE`, tests/tests.cmake)
  everything the host held compiled is built into `ps2n-game.dll`: the
  game's EE code (Agent Under Fire's four executables), the BIOS's, the
  micro code, the IOP's code, and the test programs'. It is linked with the
  host's import library and with nothing of the core or the runtime, which
  it reaches through what the host exports. It exports one function, which
  hands the host the lists of compiled code the recompiler writes
  (`runtime/game_module.h`, `runtime/module_entry.cpp`); the host loads the
  module first thing (`LoadGameModule()` in `host/main.cpp`) and refuses to
  start without it.
- **The boundary.** What the generated code reaches outside itself, read
  from its objects' undefined symbols: 7 of PCSX2's variables (the EE's
  registers with the FPU's, the address table, the VUs' registers, the
  settings, the hardware registers, the IOP's registers, the IOP's memory),
  14 of the runtime's, about 35 of the runtime's functions and 19 of
  PCSX2's (the slow ways of the memory accesses, COP0's, the IOP's memory
  and events), and the C runtime's (`memcpy`, the allocator, a few of the
  standard library's, from PCSX2's precompiled header). The runtime's are
  declared `PS2N_API` (`runtime/include/ps2n/module.h`): exported by the
  host, imported by the module. PCSX2's variables are exported under names
  of PS2Native's own, which that header puts in the place of PCSX2's in a
  module, and its functions under their own, reached through the import
  library's thunks. PCSX2 is not changed.
- **The code.** The same generated C++; in a module, each of the core's
  variables is reached through its address in the import table, loaded
  first (`mov rsi, [__imp_...]`, then `[rsi+offset]`), where the host's own
  copy reaches it directly. The first link missed one symbol, the record of
  blocks' `epoch`, whose definition saw only a declaration without
  `PS2N_API`.

### Every test

533 of 533 pass with the compiled code in the module, in 3 minutes, and
533 of 533 in the usual build with the same sources (2026-11-16). In the
`bench` test from the module, the program's compiled code, the BIOS's four
images and 1,944 blocks of IOP code were in use, and no instruction of the
program's own code was interpreted.

Built into the host, the generated code is what it was before the change:
its objects' code is the same size to the byte, and so is the host
(203,372,032 bytes).

### The time

Agent Under Fire's script into its first mission (9,000 frames, nothing
drawn, `tests/games/agent-under-fire/start.pad`), three rounds, each round
stock PCSX2, the code built into the host and the code in the module in
turn, on the processor's fast cores. Times from frame 1; play is the last
2,250 frames, the first 45 seconds in the mission (from frame 6,750):

| | Stock PCSX2 | Built into the host | In a module |
|---|---:|---:|---:|
| From frame 1 | 26.59, 26.77, 26.51 s | 31.22, 31.22, 31.90 s | 31.30, 31.18, 31.20 s |
| Against stock PCSX2 (means) | 1 | 1.18 | 1.17 |
| Its play | 8.18, 8.38, 8.11 s | 9.04, 9.01, 9.52 s | 8.82, 8.95, 8.79 s |
| Against stock PCSX2 (means) | 1 | 1.12 | 1.08 |

Neither compiled run met code no build had compiled: their captures of the
game's code, the micro code and the IOP's code are empty, and those of the
BIOS's alike. Over the whole run the module takes the time the built-in
code takes, within the noise of these runs (about a second over a level
run, game log "G5"); its play came out shorter, which is not counted as a
gain without a cause.

**The maintainer's second session**, replayed (`game.ps1 -Replay`, 105,784
frames, on Vulkan at three times the console's resolution, timed every 500
frames), once in each build, one after the other. Both runs are the session
at every one of its 2,115 fingerprints; both interpreted the same 87
instructions, 24 of them in the game's executable, where compiled code
handed a block over to the interpreter at the same 12 places, and no block
of micro code or IOP code:

| | Built into the host | In a module | In a module / built in |
|---|---:|---:|---:|
| To frame 80,000 | 370.6 s | 365.3 s | 0.986 (median of the 500-frame stretches 0.981) |
| From frame 80,000, the fourth mission | 146.1 s | 139.4 s | 0.954 (0.949) |
| The whole, from frame 1 | 516.7 s | 504.7 s | 0.977 (0.972) |

The fourth mission is where compiled code calls the runtime most often: at
every time round the wait loop of "G18", whose page is not write-protected,
it calls `checkedAnswer()`, a call that from the module goes through the
import table. It took no longer. One run each: that the module came out
shorter everywhere is not counted as a gain without a cause.

**What the module costs**, then: nothing that shows in time, in the run
that calls the runtime least and in the one that calls it most; its
generated code is 4 to 8% larger (below).

### The size

The generated code's machine code (`.text` of its objects), built into the
host and in the module:

| | Built into the host | In the module | |
|---|---:|---:|---:|
| `ACTION.UK` | 46,796,002 | 50,363,765 | +7.6% |
| `DRIVING.ELF` | 37,128,688 | 39,508,077 | +6.4% |
| `MOVIE.ELF` | 4,397,842 | 4,618,697 | +5.0% |
| The boot executable | 1,243,014 | 1,312,981 | +5.6% |
| The BIOS | 1,136,395 | 1,181,701 | +4.0% |
| The IOP's code | 6,113,635 | 6,391,249 | +4.5% |
| The micro code | 1,084,505 | 1,091,957 | +0.7% |

The loads of the import table's addresses. The files: `ps2n-game.dll`
203,023,872 bytes and `ps2n-host.exe` 11,215,872, where the host with the
code built in is 203,372,032.

### What it found for the steps after

- **The module imports from the host by the host's file name**
  (`ps2n-host.exe`). A launcher named after the game (P4.4) needs the
  runtime in a library of its own that the launcher and the module both
  import from, or the module linked against an import library that names
  the launcher, which the wizard can make with `lld` from a list of the
  runtime's exports. For P4.4 to decide.
- **The C runtime and pieces of Microsoft's standard library** are in the
  module only because the generated code includes PCSX2's precompiled
  header; P4.2's freestanding code needs neither.
- **Not tried with the module**: profile-guided optimization's training
  build (`-Pgo generate`) and link-time optimization (the build refuses
  both with `-Module on` for now), and the profiler and `-code-size`,
  which read the host's own debugging information.

### The maintainer's answer

Put to the maintainer on 2026-11-16, with the recommendation to go on to
P4.2 on this design; the other way, a loader of PS2Native's own that places
the module beside the runtime, so that compiled code reaches the core's
variables directly, without the import table. The maintainer: "If the
custom loader makes the game faster, I'd go with the custom loader. If not,
your recommendation." And: "If it doesn't affect game speed, only compile
speed, I'd also go with your recommendation."

### Would a loader of PS2Native's own make the game faster?

Such a loader would change one thing: compiled code would reach the core's
variables directly, as code built into the host does. Measured alone
(2026-11-17): the same generated code compiled as for a module and linked
into the host all the same (`build.ps1 -BuildDir build\windows-clang-imports
-Module imports`), timed beside the code built into the host as usual. Its
generated code is the module's, to the byte (the sizes above).

The first build of it stopped at the BIOS's first compiled function, at a
call to the start of the host's image: the linker kept a function that only
the import table's entries named, here filled by the linker itself, only
when something else named it too, and dropped the rest. The host now exports
them, as for a module (tests/tests.cmake); then every test passed (533 of
533, as in the usual build and with the module, all three built from the
same sources on 2026-11-17).

| Agent Under Fire | Stock PCSX2 | Built into the host (direct) | The same, through the import table |
|---|---:|---:|---:|
| Its script, from frame 1 | 26.69, 26.33, 26.43 s | 31.21, 31.08, 31.26 s | 30.75, 30.67, 30.77 s |
| Against stock PCSX2 (means) | 1 | 1.18 | 1.16 |
| Its play | 8.20, 8.13, 8.18 s | 9.01, 8.98, 8.99 s | 8.70, 8.72, 8.75 s |
| Against stock PCSX2 (means) | 1 | 1.10 | 1.07 |

| The second session replayed | Built into the host (direct) | Through the import table | |
|---|---:|---:|---:|
| To frame 80,000 | 366.2 s | 361.2 s | 0.987 |
| From frame 80,000, the fourth mission | 146.1 s | 139.4 s | 0.954 |
| The whole, from frame 1 | 512.3 s | 500.6 s | 0.977 |

Both replays are the session at every fingerprint and interpreted the same
87 instructions. The code that reaches the core directly is the slower one,
in every part. The module, timed the same night against the built-in code
once more, came out as before: the session 0.979 of its time, the fourth
mission 0.959, the part before it 0.987; its script runs 31.37, 31.22, 31.07
s against 31.45, 31.44, 30.98, its play 8.85, 8.79, 8.75 s against 9.07,
9.11, 8.92. So the module is as fast as the code that goes through the
import table inside the host: what it gains is not its being a file of its
own.

Why the import table's code is faster is not known. In the fourth mission's
wait loop the two differ only in how the core's register block is addressed
(`[rip+offset]` against `[rbp+offset]`, the address loaded once), the same
instructions otherwise; it may come from where the code falls in memory
rather than from the import table itself. That is for the speed step left
for later.

**The outcome**, by the maintainer's rule: a loader of PS2Native's own
would not make the game faster, so a module reaches the runtime through its
import table, as an ordinary DLL does
([ADR 0029](adr/0029-a-games-module-reaches-the-runtime-through-its-import-table.md)).
P4.1 is done; P4.2 goes on on this design.

## P4.2 Freestanding generated code

The question: can a game's compiled code be built with what the wizard is
to bring, `clang` and `lld`, and PS2Native's own headers, and nothing else
(ADR 0028, decision 1); with the host a runtime built once that loads the
compiled code as modules: the game's, the BIOS's, the micro code's, the
IOP code's.

### What was built (2026-11-17)

- **What compiled code reaches of the core, described by PS2Native**
  (`runtime/include/ps2n/pcsx2_layout.h`): PCSX2's structures that compiled
  code reads or writes, transcribed field for field into a namespace of
  their own: the EE's registers with the FPU's, the vector units' (the
  whole of `VURegs`, since there are two side by side), the IOP's, the
  VIFs' (compiled micro code reads `itop` and `top`), the IOP's memory, the
  address table (of which compiled code reads only where the entries are),
  and of PCSX2's settings the words compiled code reads (the FPU's and
  VU0's clamping, three game fixes, the FPU's two rounding settings), with
  where they are among the settings; the numbers it uses (the VI registers'
  numbers, a bit of a VU's flags, the address table's page size); and the
  types of the 19 functions of the core it calls.
- **PCSX2's names, either way** (`ps2n/pcsx2.h`). In the runtime, built with
  PCSX2's headers, they are PCSX2's own. In a module (`PS2N_MODULE`) they
  are PS2Native's description under PCSX2's names, and the core's
  variables and functions are imported under the symbols PCSX2's compiler
  gives them, which the host exports. The semantics and the generated code
  are the same text either way; the generator is unchanged but for one
  line of the lists it writes (`<stddef.h>` where it was `<cstddef>`).
- **The description checked against PCSX2's** (`runtime/pcsx2_check.cpp`).
  When the runtime is built, 636 assertions compare it with PCSX2's
  headers: the size and alignment of 29 structures, the place and type of
  269 fields, every number, the type of every function and variable
  compiled code reaches. A change to any of them upstream stops the
  runtime's build. The settings are words of bit-fields, whose bits a
  compiler cannot place; the host compares the eight that compiled code
  reads when it starts, with where the VIFs' registers are, and refuses to
  go on if any differs (`ps2n::pcsx2::CheckLayout()`). The check caught its
  own first draft: where the CPU options and the game fixes are among
  PCSX2's settings had been left as guesses, and the runtime's build
  stopped with the true places (4 and 552 bytes in).
- **No standard library in the semantics.** `std::memcpy` and `std::memset`
  became the compiler's own (`__builtin_memcpy`, `__builtin_memset`), which
  is what they were compiled as; the FPU's guard-bit masks a structure of
  their own instead of `std::array`; the MMI's saturation limits a small
  table instead of `std::numeric_limits`; PLZCW's count of leading zeros
  the compiler's builtin instead of `std::countl_zero`, whose version in
  Microsoft's library looks at a variable of the C runtime's
  (`__isa_available`) each time to choose its instruction; two loops over
  braced lists loops over arrays; `<cstdint>` and `<cstddef>`, `<stdint.h>`
  and `<stddef.h>`. What compiled micro code needs of a plan, its steps and
  its key, moved into a header without `std::string`
  (`core/include/ps2n/vu_step.h`).
- **Four modules** (tests/tests.cmake): `ps2n-game` (the programs' EE code:
  the game's four executables, and in this build the test programs'),
  `ps2n-bios`, `ps2n-vu` (the micro code) and `ps2n-iop` (the IOP's code),
  each with a list of its own (`ps2n-recomp registry`). Each is compiled
  with none of the system's include directories (`/X`), freestanding, with
  no library named in its objects (`/Zl`), no security cookies (`/GS-`),
  and nothing of what PCSX2's build gives its own files; code that would
  have to run when a module is loaded is an error
  (`-Werror=global-constructors`), since nothing would run it. Each is
  linked with the host's import library and nothing else (`/NODEFAULTLIB`),
  with no entry point (`/NOENTRY`). The one name the compiler asks of a C
  runtime, `_fltused` (named by any file that does floating-point
  arithmetic), the module defines itself (`runtime/module_entry.cpp`). The
  host loads the four in that order and puts their lists together
  (`LoadGameModules()` in `host/main.cpp`).

### What a module needs

- **To compile:** generated files of each kind compiled outside the
  developer shell, with `-I` to PS2Native's directories, `/X` and
  `-ffreestanding`, include 19 of PS2Native's headers (`runtime/include`,
  `core/include`) and 18 of the compiler's own, 569 KB: `<stdint.h>`,
  `<stddef.h>` and its pieces, and the SSE intrinsics as far as SSE4.1
  (the compiler's whole include folder is 15.6 MB here).
- **To link:** the four linked again by `lld-link` alone, outside the
  developer shell (no `LIB`, no `INCLUDE`), from the objects the build
  links, with the host's import library and nothing else: all four link,
  to within a kilobyte of the build's own files (which also name their
  debugging information).
- **What each imports**, from its import table: from `ps2n-host.exe` and
  nothing else; `ps2n-game` 55 symbols, `ps2n-bios` 52, `ps2n-vu` 4,
  `ps2n-iop` 20.

### Every test

533 of 533 pass in each of the three trees, built from the same sources on
2026-11-17: the compiled code built into the host as usual, in the four
modules, and compiled as for a module and linked into the host
(`-Module imports`).

Built into the host, the EE code's objects (the game's four executables,
the BIOS's, the test programs') came out the same size to the byte. The
IOP code's are 700 bytes larger each, which is not their code: the whole
list of PCSX2's headers that the semantics now include brings two
functions of Microsoft's standard library into each
(`time_get::_Getvals`), which the linker keeps once. The host is 1,536
bytes larger (the check, the loader of four modules, and the session's new
micro code and IOP code, below).

### The game

The maintainer played Agent Under Fire on 2026-11-17, on the build of
P4.1 with the code in the host: 27.6 minutes (82,844 frames, at 49.99
frames a second, where the console shows 50.00). The session met no new EE
code of the game's, and one block each of VU1's micro code and of the
IOP's code that no build had compiled, each run once; both are compiled in
since.

From the modules:

- **Agent Under Fire's script into its first mission** (9,000 frames,
  `tests/games/agent-under-fire/start.pad`), held to stock PCSX2
  (`same-as-stock`): the stock run at every one of its 49,981,658 sync
  points, with the same picture at the frame compared and the sound
  hardware in the same state; nothing of the game's EE code, of its micro
  code or of its IOP code interpreted.
- **The session of 2026-11-17**, replayed: the session at every one of its
  1,656 fingerprints, the sound at its last frame as it was in play;
  nothing of its micro code or IOP code interpreted.
- **The maintainer's second session**, replayed (below): the session at
  every one of its 2,115 fingerprints, as from the host.

### The time

As P4.1 timed it (2026-11-17, every run fully compiled). Agent Under Fire's
script, three rounds, stock PCSX2, the code built into the host and the
code in the modules in turn, on the fast cores; times from frame 1, and
its play, the last 2,250 frames:

| | Stock PCSX2 | Built into the host | In the modules |
|---|---:|---:|---:|
| From frame 1 | 26.27, 26.43, 26.30 s | 31.37, 31.24, 31.08 s | 30.82, 30.74, 30.54 s |
| Against stock PCSX2 (means) | 1 | 1.19 | 1.17 |
| Its play | 8.16, 8.14, 8.13 s | 8.99, 8.99, 8.94 s | 8.82, 8.75, 8.67 s |
| Against stock PCSX2 (means) | 1 | 1.10 | 1.07 |

The maintainer's second session replayed (105,784 frames, on Vulkan at
three times the console's resolution, timed every 500 frames):

| | Built into the host | In the modules | In the modules / built in |
|---|---:|---:|---:|
| To frame 80,000 | 364.2 s | 359.7 s | 0.988 (median of the 500-frame stretches 0.986) |
| From frame 80,000, the fourth mission | 143.4 s | 139.1 s | 0.970 (0.967) |
| The whole, from frame 1 | 507.6 s | 498.9 s | 0.983 (0.978) |

What P4.1 measured, then: the modules take no longer than the code built
into the host, as P4.1's one module did (0.977 and 0.979 of its time over
the session), and as the code reached through the import table did inside
the host (ADR 0029).

### The size

Machine code of the generated objects (`.text`), built into the host and
in the modules, from the same sources:

| | Built into the host | In the modules | |
|---|---:|---:|---:|
| `ACTION.UK` | 46,796,702 | 50,360,618 | +7.6% |
| `DRIVING.ELF` | 37,129,388 | 39,524,227 | +6.4% |
| `MOVIE.ELF` | 4,398,542 | 4,620,251 | +5.0% |
| The boot executable | 1,244,414 | 1,272,679 | +2.3% |
| The test programs | 71,831,164 | 75,978,540 | +5.8% |
| The BIOS | 1,136,395 | 1,179,403 | +3.8% |
| The IOP's code, the game's and the self-test's | 6,125,739 and 2,854,835 | 6,431,675 and 2,957,567 | +5.0% and +3.6% |
| The micro code, the game's and the self-test's | 1,086,408 and 902,332 | 1,081,967 and 897,226 | -0.4% and -0.6% |

The loads of the import table's addresses, as in P4.1; the game's code in
the modules is what it was in P4.1's module (`ACTION.UK` 50,363,765 bytes
then): PS2Native's description of the core gives the code PCSX2's own
headers gave. The files: `ps2n-game.dll` 189,061,632 bytes,
`ps2n-bios.dll` 1,328,128, `ps2n-vu.dll` 2,119,168, `ps2n-iop.dll`
10,037,760, together 202,546,688 where P4.1's one module was 203,023,872;
`ps2n-host.exe` 11,218,432.

### What it found for the steps after

- **P4.3 has its list**: what a module needs of the compiler is `clang`
  (as `clang-cl`), `lld-link` and those 18 headers; of PS2Native, its 19
  headers and the runtime's import library.
- **The symbols a module imports PCSX2's variables and functions under are
  Windows's** (the names Microsoft's ABI gives them, in `ps2n/pcsx2.h`):
  P4.7 needs Linux's beside them.
- **The test programs' EE code is in `ps2n-game`** in this build; a
  packaged game's holds only the game's (P4.4), as the modules still import
  from `ps2n-host.exe` by name (P4.1).
- **Not tried with the modules**, as with P4.1's: profile-guided
  optimization's training build and link-time optimization.

## P4.3 The shipped toolchain

The question: can a game be compiled and played on a computer with nothing
else installed, from its disc image and a BIOS image, with what PS2Native
ships. The maintainer chose the compiler, LLVM's own release, and where the
step's criterion is checked, another computer of theirs without Visual
Studio ([ADR 0030](adr/0030-the-wizards-compiler-is-llvms-own-release.md)).

### What was built (2026-11-17)

- **The compiler**: LLVM's own 22.1.3 for Windows on x64, its archive
  (861,872,156 bytes) fetched from LLVM's release into `deps` and checked
  against the SHA-256 the release publishes, and of it `clang-cl` (108 MB),
  `lld-link` (72 MB) and the compiler's headers. Both programs need nothing
  but Windows's own libraries. Their version is the one Visual Studio
  brings, from the same commit of LLVM's (`e9846648fd61`): the same
  generated files compiled by both, with the same flags, gave the same
  objects, every section byte for byte. LLVM's licence, which the archive
  does not carry, is taken from its source at the same tag.
- **A game's executables from its disc image**: `ps2n-recomp extract`
  (`core/include/ps2n/iso9660.h`, with a unit test on a small image built
  in memory) reads the disc's ISO 9660 file system a sector at a time and
  writes out the files named, or the executable `SYSTEM.CNF` boots. From
  Agent Under Fire's image, its four executables came out the same, byte
  for byte, as the copies extracted before, in a tenth of a second.
- **The folder** (`scripts\windows\kit.ps1`, into `build\kit`): the runtime
  (`ps2n-host.exe` from a tree built with `-Module on`, the libraries of
  PCSX2's it imports, and theirs, the Vulkan renderer's shader compiler,
  which PCSX2 loads while it runs, Microsoft's C++ runtime, and PCSX2's
  resources: 55.6 MB); the toolchain (`clang-cl`, `lld-link`, the
  compiler's headers, `ps2n-recomp`, PS2Native's headers the generated code
  includes, the runtime's import library: 198.5 MB); the licences; and the
  one command, `make-game.ps1`. 254 MB, nothing in it from a game or a
  BIOS. `kit.ps1` fetches LLVM's archive when `deps` has not got it.
- **The command** (`make-game.ps1 -Image <disc image> -Bios <BIOS image>`;
  for Agent Under Fire also `-More MOVIE.ELF,ACTION.UK,DRIVING.ELF`; with
  `-Captures <folder>` what earlier runs had to interpret): it takes the
  game's executables from the disc image, translates them, the BIOS's code
  and the captured micro code and IOP code to C++ as the development build
  does, compiles the files with `clang-cl`, as many at once as the
  computer has processors, links the four modules with `lld-link` into
  `games\<name>` beside a copy of the runtime, and with `-Play` opens the
  game in a window, as `game.ps1 -Play` does: the session written down to
  be run again, and what it had to interpret added to the game's own
  captures, which the next compile takes.

The Microsoft C++ runtime's libraries come from Visual Studio's files
meant for redistribution; PCSX2's own libraries need them, so linking the
host with the C runtime built in would not do without them. They are in
the folder for the maintainer's own computers; whether a packaged game
given to others may carry them is put to the maintainer at P4.4.

### On this computer

`make-game.ps1` run from `build\kit` in a process whose `PATH` holds only
Windows's own folders, with Visual Studio's `LIB`, `INCLUDE` and `LIBPATH`
unset, from Agent Under Fire's disc image, the BIOS and the captures of the
maintainer's sessions: 101 seconds, of which 12 to translate, 86 to compile
205 files 20 at a time, 3 to link. The modules: `ps2n-game.dll` 104,018,432
bytes (the game's code alone), `ps2n-bios.dll` 1,327,104, `ps2n-vu.dll`
1,139,200, `ps2n-iop.dll` 6,871,552.

- **The same code**: the 197 objects of generated code it compiled are,
  in every code section, the bytes the development build's module tree
  compiled from the same files.
- **It runs**: the host started from the game's folder with nothing but
  Windows on the path finds every library it imports, loads the four
  modules and passes the check of PS2Native's description of PCSX2's
  structures.
- **It plays the game**: the maintainer's session of 2026-11-17 replayed
  from the game's folder (its host, its modules, its libraries) is the
  session at every one of its 1,656 fingerprints, the sound at its last
  frame as it was in play; nothing of its micro code or IOP code was
  interpreted.
- **It plays in a window**: `make-game.ps1 -PlayOnly` from the folder,
  again with nothing but Windows on the path, muted and stopped after 900
  frames for the check: the game on Vulkan in its window, with its
  widescreen patch from the installed PCSX2's archive, 49.07 frames a
  second over those 18 seconds of its start (the console shows 50.00); the
  session written down, and what it had to interpret added to the game's
  captures.

### On another computer of the maintainer's

The folder `build\p43\for-another-computer` (the kit, made again without a
game in it, and beside it the captures of the maintainer's sessions) was
run by the maintainer on 2026-11-17 on the only other Windows computer they
have ("It's the only windows machine I have besides this one"): a laptop
with Windows 10, an Intel Core i7-7700HQ (4 cores, 8 threads), 16 GB of
memory and an NVIDIA GeForce GTX 1050 (Vulkan 1.3), without Visual Studio,
the folder, the disc image and the BIOS image on a USB stick.

- **It compiled the game**, in about 8 minutes (the times of the files it
  wrote): the 205 objects it compiled are, in every code section, the bytes
  this computer's compile of the same files gave, and the four modules are
  the same size to the byte.
- **It played the game**: 44,249 frames (14 minutes 45 seconds of the
  game's) in at most 15 minutes 14 seconds (from the session's folder being
  made to the console's settings being saved as the window closed): within
  3% of the console's pace over the whole session, its start included.
- **It was the same run**: the session, replayed here from the same
  modules, is the session at every one of its 884 fingerprints, once the
  BIOS image here had nothing beside it, as on the laptop.

P4.3's criterion is met. The run found two things wrong, both put right
since (below):

- **The patches.** The laptop has no PCSX2, and so no archive of its
  patches: the game played as its disc has it, in 4:3, without the
  widescreen patch the window asks for (the maintainer: "btw it wasn't
  1920x1080"), and the session was written down as played with the patches
  asked for, which a replay elsewhere would have applied. Now, without an
  archive, the host plays without them, says so, and writes the session
  down as played with none; a run told to apply them, or a session played
  with them run again, stops instead of being another run.
  `make-game.ps1 -PatchArchive <file>` gives an archive where PCSX2 is not
  installed (the one in the resources folder of PCSX2's release, ADR 0028;
  PS2Native ships none).
- **What the machine starts from.** The images the core loads from beside
  the BIOS image, ROM1 and ROM2, make it another machine: with them beside
  the BIOS image here, the replay parted from the session at its first
  fingerprint (frame 50, a second in). A session now writes down which it
  had (`bios-roms`), a replay is given those (`tests/guest_test.cmake`),
  and the host refuses to run a session again with a BIOS that has others.
  `make-game.ps1` also keeps the console's NVRAM beside a session, as
  `game.ps1 -Play` does, which the laptop's session, its first, did not
  need.

## P4.4 The packaged game

The question: can a game be played from a folder of its own, started as any
program is started, and be there the game it is from the development host:
Killzone and Agent Under Fire at the console's pace, the same runs. Microsoft's
C++ runtime travels in the folder, the maintainer's choice at the step's start
([ADR 0031](adr/0031-microsofts-c-runtime-travels-in-the-folder.md)).

### What was built (2026-11-17)

- **The game's folder** (`make-game.ps1 -Title <name>`, into
  `games\<name>`): the four modules, the runtime as the kit has it, the
  game's launcher, `<name>.exe`, and `settings.txt`, what the launcher
  starts the runtime with, one option to a line: the disc image and the
  BIOS image, read where they are (the BIOS image linked into the folder
  with the ROM1, ROM2 and EROM images beside it, where it can be, so that
  the console's settings are kept there), the folder's own places for the
  rest, the archive of PCSX2's patches an installed PCSX2 has, the
  window's title; `%GAME%` stands for the folder. In the folder too: the
  game's memory cards and the console's settings (`data`), every session
  played (`sessions`), and `last-run.log`, what the runtime said the last
  time. `-PlayOnly` writes the settings again, with another `-Renderer` or
  `-PatchArchive`.
- **The launcher** (`host/launcher.cpp`; `ps2n-launcher.exe` in the kit's
  runtime, copied under the game's name): a Windows program without a
  console, with Microsoft's C runtime built in, so that it imports from
  `KERNEL32`, `USER32` and `SHELL32` alone and can say what is missing when
  the rest of the folder is not whole. It starts the runtime beside it,
  `ps2n-host.exe -settings settings.txt` and whatever it was given itself,
  without a console window, keeps what the runtime wrote in
  `last-run.log`, and, when the runtime could not play the game (its exit
  codes 1 and 4), says so in a message box with the runtime's own last
  lines.
- **What the runtime does for it** (`host/main.cpp`): `-settings <file>`
  reads options from a file in its place, one to a line, `#` lines left
  out, `%GAME%` the file's folder; started with no options at all, the
  runtime reads `settings.txt` beside it. `-sessions <folder>` writes each
  session down in a folder of its own there, named after the time it
  began, with the memory cards and the console's NVRAM as they were and
  what the session had to interpret: what `game.ps1 -Play` and
  `make-game.ps1 -Play` did around the host, done by the host, which in a
  game's folder nothing else starts. `-title` names the window. An archive
  of patches named that is not there counts as none: the game then plays
  as its disc has it, as on a computer without PCSX2 (P4.3).
- **A packaged game run as it is**: `game.ps1 -Runtime
  <folder>\ps2n-host.exe` puts a game folder's runtime, with its modules,
  in the place of the build tree's, for any run, a session run again among
  them.
- **The stack probe.** Killzone's folder did not link at first:
  `__chkstk` was missing, which one of its functions calls
  (`fn_003E73F0`, whose locals take 4,256 bytes, more than a page). A
  function whose locals take more than a page of the stack calls it before
  it moves the stack pointer down, so that each page is touched in order:
  Windows commits a thread's stack a page at a time, as the page below the
  last is touched. Microsoft's C runtime has it, and a module has no C
  runtime (P4.2, which found `_fltused` the one name a module's code asks
  of one: Agent Under Fire's code has no function that large). A module
  now defines its own beside `_fltused` (`runtime/module_entry.cpp`): it
  touches a byte in each page from the caller's stack pointer down to the
  size asked, and changes no register but R10, R11 and the flags. No test
  program's code calls it, so the module tree has a test of its own,
  `selftest/module-stack-probe` (`tests/module/stack_probe.cpp`): built as
  a module is, it runs functions whose locals take one to fifty pages and a
  bit on a thread whose stack Windows commits a page at a time. With the
  module's `__chkstk` the thread's stack grows from 2 pages to 51 and every
  sum is right; with a `__chkstk` that does nothing, the program stops at
  an access violation.

### The two games from their folders

- **Made** from the kit with the captures the development tree is built
  from (Agent Under Fire's in `build\game\aut`, Killzone's in
  `build\game\killzone`, the BIOS's in `build\bios`): Agent Under Fire in
  99 seconds (205 files compiled, 20 at a time), Killzone in 108 (112
  files). A folder takes 172.4 MB (Agent Under Fire) and 147.3 MB
  (Killzone) without its sessions, its data and the BIOS image's link: the
  runtime, 55.7 MB with the launcher, and the four modules, 113.4 and
  90.0 MB. The generated code and objects (`work`, which can be deleted)
  take 382 and 325 MB more.

| | Agent Under Fire | Killzone |
|---|---:|---:|
| `ps2n-game.dll`, the game's EE code | 104,018,432 bytes | 83,660,800 bytes |
| `ps2n-bios.dll`, the BIOS's | 1,327,104 | 1,327,104 |
| `ps2n-vu.dll`, the micro code | 1,139,200 | 394,240 |
| `ps2n-iop.dll`, the IOP's code | 6,871,552 | 4,603,392 |

- **Started from their launchers** as Explorer starts a program, in the
  folder, given only what the check needed: no sound, a window of 1280 by
  720, the controller script the window's pace was measured with in Phase
  3, and a frame to stop at. Each time the launcher started the runtime
  with the folder's settings; one window opened, the game's, titled with
  the game's name, and no console window; the runtime played the game with
  its patches from the installed PCSX2's archive (Agent Under Fire's
  widescreen patch; Killzone's widescreen and frame-rate patches, with the
  130% EE overclock the latter asks for), interpreted nothing of the game's
  EE code, micro code or IOP code (of the EE's instructions, as on the
  development host, the BIOS's 51 at boot, and in Agent Under Fire 12
  where compiled code hands the rest of a block over on purpose, step
  G18), and wrote the session down in the folder; the launcher gave back
  the runtime's exit code.

| | Agent Under Fire | Killzone |
|---|---|---|
| Controller script | into its first mission (`start.pad`, step G18) | into its first level (`level1.pad`, step G16) |
| The whole session | 8,999 frames in 180.0 s: 49.96 a second | 9,299 frames in 186.2 s: 49.92 a second |
| Its play | frames 6,750 to 9,000 in 45.000 s: 50.00 a second | frames 6,600 to 9,300 in 54.000 s: 50.00 a second |

The console shows 50.00 frames a second; the whole session has its start
in it, the runtime loading and the console booting.

- **The same runs.** The sessions the development host wrote down, run
  again from the folders (`game.ps1 -Replay -Runtime`, on Vulkan at three
  times the console's resolution, as they were played), and the sessions
  the launchers wrote down, run again by the development host:

| Session | Written down by | Run again by | Frames | The session at every fingerprint |
|---|---|---|---:|---:|
| The maintainer's first (2026-11-16) | the development host | Agent Under Fire's folder | 42,322 | 846 of 846 |
| The maintainer's second (2026-11-16) | the development host | Agent Under Fire's folder | 105,784 | 2,115 of 2,115 |
| The maintainer's third (2026-11-16) | the development host | Agent Under Fire's folder | 68,497 | 1,369 of 1,369 |
| The maintainer's of 2026-11-17 | the development host | Agent Under Fire's folder | 82,844 | 1,656 of 1,656 |
| Killzone's start, with both patches, with the EE overclock and without (G17, two sessions) | the development host | Killzone's folder | 2,000 each | 40 of 40 each |
| Killzone's level script in the window (G17; given the patches it was played with, which its record is older than) | the development host | Killzone's folder | 9,300 | 186 of 186 |
| Agent Under Fire's, above | its launcher | the development host | 9,000 | 180 of 180 |
| Killzone's, above | its launcher | the development host | 9,300 | 186 of 186 |

The development host ran Killzone's with the game's EE code interpreted,
its build holding Agent Under Fire's; the run ends on the same picture and
the same sound as the development host's session of the same script two
days before (`g17-win`), which Killzone's folder ran again too.
- **One block of micro code** was interpreted in the folder's runs of the
  maintainer's first two sessions, and in no run of the development
  host's: VU1's block at `0x0D98`, two instruction pairs that end a
  program, run 3,199 and 5,507 times, the run still the session at every
  fingerprint. The development host holds it from the VU self-test's
  capture, which has a random program with the same plan, so no run of the
  game there ever had to interpret it, and none of the game's captures had
  it; the folder is made from the game's captures alone. It is in Agent
  Under Fire's capture now (`build\game\aut\vu-capture.toml`, 1,625 of
  VU1's blocks), which the development trees compile too, and the first
  session, run again from the folder made with it, interpreted none of its
  micro code and is the session at every one of its 846 fingerprints. A
  game's captures made on the development host can miss what the host
  holds from elsewhere; a packaged game's own sessions write it down, for
  the next compile (P4.6 does that compile by itself).
- **Moved**: Killzone's folder copied elsewhere
  (`build\p44\moved\Killzone`, without its generated code and its
  sessions) and started from its launcher there: the runtime ran from the
  copy, with the copy's settings, BIOS, data and sessions, 600 frames at
  49.66 a second with its start, and wrote the session down in the copy's
  `sessions`, with the memory cards and the console's NVRAM as they were.
  The settings name the disc image and the archive of patches where they
  are; the rest is the folder's.
- **When it cannot play**, the launcher says so with what the runtime
  said: given an option the runtime does not take, its message box read
  "ps2n-host: unknown option '-no-such-option', or its value is missing"
  (the runtime's exit code 4; the first version showed the end of the help
  that follows that line, and now shows the runtime's own last lines);
  given a BIOS image that is not there, "ps2n-host: BIOS image not found:
  C:\no such folder\SCPH-70004.BIN" (exit code 1). That start left a
  session's folder behind, with copies of the memory cards and no record:
  the runtime made it while it read its options. It now makes it once the
  machine can be set up (`MakeSessionFolder()`): the same start leaves
  none, and a session played still gets its folder, with the memory cards,
  the console's NVRAM and the record.
- **Every test passes**: 533 in the usual tree and in the imports tree,
  534 in the module tree (`selftest/module-stack-probe` the one more).

P4.4's criterion is met: Killzone and Agent Under Fire run from their
folders, at the console's pace, the same runs as from the development host.

### What it leaves for the steps after

- A folder names the disc image and PCSX2's archive of patches where they
  were when it was made; taken to another computer, its `settings.txt`
  needs them where they are there, or `make-game.ps1` run there. The
  wizard (P4.5) writes the same folder and settings.
- What a session in the folder had to interpret is written down in it,
  and the next `make-game.ps1` compiles it; compiling it by itself in the
  background, for the game's next start, is P4.6.

## P4.5 The wizard

The question: can a game be packaged from its disc image and the BIOS by an
application with every default accepted, without a command line. At the
step's start the maintainer said what its settings step is: "the wizard
should go through all the PCSX2 settings", PCSX2's defaults but for the
window's, and chose, on the session's recommendations, how
([ADR 0032](adr/0032-the-wizard-goes-through-pcsx2s-settings.md)): every
setting of PCSX2's that applies to a game; those that change how the
processors are emulated shown but fixed at what PS2Native follows; the
core's on-screen display not offered (ADR 0012); PCSX2's own per-game
settings pages inside the wizard if they build into it without changing
PCSX2; PCSX2's program settings, hotkeys and RetroAchievements left out.

### What has been built so far (2026-11-17)

- **PCSX2's own settings pages in a wizard of PS2Native's**
  (`ps2n-wizard`, `wizard/`, `build.ps1 -Wizard on`, Qt 6.12 from PCSX2's
  dependency package): the pages a game has (Summary, Emulation, Patches,
  Cheats, Game Fixes, Graphics, Audio, Memory Cards, Network & HDD,
  Advanced) and the dialogs they open, compiled from the submodule
  unchanged. Compiling PCSX2's own settings window would have brought in
  every page, and with the pages left out (Interface, Debug, Hotkeys) its
  updater, its debugger and its controller windows; so the window that
  holds the pages is PS2Native's (`wizard/settings_window.cpp`: PCSX2's
  `SettingsWindow` class, from its header, implemented from PCSX2's own
  file with only the pages a game has). What the pages call of the rest of
  PCSX2's frontend, where no machine runs, is PS2Native's too: the
  machine's thread told that a setting changed, a game list rescanned,
  three of `QtHost`'s helpers (`wizard/stand_ins.cpp`), and a
  `MainWindow.h` of the wizard's own, found before PCSX2's
  (`wizard/pcsx2-qt`), which declares the two things the pages use of it;
  and the callbacks PCSX2's core asks of a frontend
  (`wizard/host_interface.cpp`, the runtime's list with nothing to show a
  game in). The wizard recognizes a game from its disc image with PCSX2's
  own code and databases (`GameList::PopulateEntryFromPath`): Killzone,
  `SCES-52004`, CRC `6624A78C`, PAL-M, "Playable" with four stars. The
  pages look and work as in PCSX2; their category icons are not there yet
  (PCSX2's icon theme is not loaded).
- **A game's settings are a file in its folder.** The pages write what
  is changed into the game's own settings file, where PCSX2's core loads
  it as the game's layer over the defaults when it reads the disc
  (`data\PCSX2\gamesettings\<serial>_<crc>.ini`). So that a default
  accepted in the wizard is the one the game is played with, the defaults
  the pages show and the runtime's are one definition
  (`host/game_settings.h`, `ps2n::game::SetDefaults`: PCSX2's, with
  Vulkan, three times the console's resolution, the widescreen patch with
  the films at 4:3, none of the on-screen display, none of PCSX2's
  hotkeys). The game's patch file is taken from PCSX2's archive into the
  folder (as ADR 0028 has it: the game keeps the one patch file it uses),
  and the settings file is made the first time with the frame-rate group
  enabled and the EE overclock the groups applied ask for, by the
  runtime's own rules, now shared (`ps2n::game::FrameRateGroup`,
  `OverclockAsked`): for Killzone, "50/60 FPS" and the EE cycle rate at
  130%.
- **The runtime plays such a folder** (`ps2n-host -packaged`): the
  defaults under the game's settings are the wizard's, the patch file is
  read from the folder, and no archive of PCSX2's is needed any more. A
  session played so writes `packaged` in its record and has the game's
  settings file and patch file beside it; a replay puts them in its data
  folder (`tests/guest_test.cmake`) and runs packaged.

Measured, with Killzone's folder given the wizard's settings and played
through its launcher with the level script (9,300 frames): 49.95 frames a
second in the window, the patches and the overclock as the game's
settings have them ("widescreen patches on; groups enabled: 50/60 FPS; EE
cycle rate 1"), and the session, run again by the development host, is
the session at every one of its 186 fingerprints, ending on the same
picture and the same sound. It is not the session of the same script
played with `-patches` (P4.4): the runtime applied the overclock a patch
asks for when the game's executable started, and PCSX2 applies a game's
own settings, the overclock among them, when it reads the disc, during
the BIOS's boot; from the same start (no memory card, no NVRAM), the two
part at the first fingerprint (frame 50), and the packaged run ends on the
same picture and sound whichever start it has. The new timing met 3
blocks of IOP code and 22 of VU1's micro code no compile had seen, which
the session wrote down for the next. Every test passes: 533 in the usual
tree, 534 in the module tree.

### The wizard's five steps (2026-11-17)

- **Its window** (`wizard/wizard_window.cpp`), one page for each of the
  brief's steps: the game, the BIOS, the settings, the recompile, the
  game's folder. Every default can be accepted as it is.
  1. **The game**: its disc image, recognized by PCSX2's own code and
     database (title, serial, CRC, region, PCSX2's compatibility rating),
     and its executables, found by their ELF headers
     (`ps2n-recomp executables`, `iso::executables` with a unit test): the
     one the disc boots, and every other program of the EE's on it, which a
     game made of several executables loads itself and the wizard compiles
     all of. For Agent Under Fire, the three `make-game.ps1 -More` named by
     hand, and `ACTION.UK`'s five other languages; for Killzone, a
     `LOADER.ELF` nothing compiled before. The game's name gives its folder,
     under the folder's `games`.
  2. **The BIOS**: recognized by PCSX2's own code, and remembered.
  3. **The settings**: PCSX2's pages for the game, in its own folder (above),
     with a button that goes back to the defaults; PCSX2's own buttons, which
     close its window or open another, are not there.
  4. **The recompile** (`wizard/pipeline.cpp`): what `make-game.ps1` does,
     each program a process of its own, the compiles as many at once as the
     computer has processors, with what it is doing, a bar of the files
     compiled, and what a program said when it failed.
  5. **The game's folder** (`wizard/package.cpp`): the runtime, the launcher
     under the game's name, the BIOS image linked in where it can be, and
     `settings.txt` with `-packaged`; and what may be done with it: "This
     folder is yours alone. It holds code translated from your game and from
     your console's BIOS: do not give it to anyone, nor put it where others
     can take it." With "Play it now", it starts the game.
- **What is fixed** (ADR 0032, decision 2): what PS2Native carries out in
  PCSX2's place, the EE, its FPU, the VUs, the IOP and the time they count,
  and what the runtime decides itself, is shown disabled at PCSX2's value,
  each saying why in its help and its tooltip: the rounding and clamping
  modes, the recompilers, wait loop and INTC spin detection, fast memory,
  the EE cache, the mVU flag hack, instant VU1, extended RAM, the game
  fixes (all of them, at what PCSX2's database gives the game) and the
  compatibility patches, save states, PINE, EE cycle skipping, MTVU, the
  console's clock. The EE's cycle rate, checked at every rate (G17), is
  not among them. They are taken out of a game's settings file too, so
  that a value written there before does not stand.
- **In the folder** `kit.ps1` makes: the wizard in `runtime`, beside the
  runtime whose libraries and resources it shares, with Qt's libraries and
  the five plugins it loads (`qt\plugins`, `qt.conf`); and `PS2Native.exe`
  at the root, the launcher, which there starts the wizard. What only the
  wizard needs is listed in `runtime\wizard-files.txt` (the wizard, Qt,
  and what they import: `harfbuzz.dll` beside Qt's own), which a game's
  folder leaves out, whether the wizard or `make-game.ps1` made it. The
  folder is 292 MB. Started from it with nothing but Windows on the path,
  `PS2Native.exe` opens the wizard's window in half a second. Its first
  version did not open: Qt's `Qt6Gui.dll` imports `harfbuzz.dll`, which
  the folder did not have, and Windows' box saying so belongs to a process
  of the system's, so the wizard sat waiting; the folder takes what the
  wizard and its plugins import as it takes the runtime's now.
- **The icons** of PCSX2's pages: its two icon themes, compiled into the
  wizard from where they are in the submodule (none of PCSX2's logo), the
  white one for a dark window, as PCSX2 chooses.

Measured. **Agent Under Fire made by the wizard**, every default accepted
(the wizard driven by its own check, `--auto`, which presses Next whenever
a page is complete): 336 seconds from the disc image to the folder, 333 of
them the recompile (419 files, 20 at a time); its EE code 379 MB, against
104 MB with the four executables `make-game.ps1` was given, for the five
other languages' `ACTION` files. Its folder, started from its launcher
with the controller script into the first mission: the console's pace,
50.00 frames a second in play, 49.94 with the start, with all of its IOP
code and micro code interpreted (no session had met any of it yet), which
the session wrote down for the next compile.

### The maintainer's run (2026-11-18)

The maintainer made a game the project had never run, *Gran Turismo 3:
A-Spec* (`SCES-50294`, PAL), with `PS2Native.exe` from the folder
`kit.ps1` makes, without a command line: its disc image and the BIOS
chosen, three settings changed (the aspect ratio to 16:9, and the patch
groups "No-Interlacing" and "Adjustable units" beside the "60 FPS" group
the wizard enables), the rest accepted. The recompile took 7 seconds, and
"Play it now" played the game from its folder: 8,678 frames in 182.2 s,
47.59 a second where the console shows 60 (the "60 FPS" patch). In the
maintainer's words, "The game is all slowed down".

Why. The disc's one executable, the program it boots (`SCES_502.94`,
39,647 instructions at `01000000`), is a loader: the game's code is loaded
by it from the game's data while it runs, and is on the disc as no
executable, so nothing had compiled it. The session interpreted 8.36
billion instructions of it (25,727 blocks), and, as a game's first session
does, all of the IOP's code it met (8,485 blocks) and VU1's micro code
(283 blocks); and 1.27 billion instructions of the BIOS's kernel (510
block starts), which a folder's BIOS module, compiled with no capture, has
not got. The session wrote down what it interpreted, the game's code with
its words (`capture.toml`, as G8's code in kernel memory is written down),
but not what it interpreted of the BIOS: a session in a game's folder
wrote no BIOS capture, although the compile of a folder takes one
(`bios-capture.toml`). It does now (`host/main.cpp`, `-sessions`).

The game made again from what the session wrote down (`make-game.ps1
-Captures`, into a folder of its own: 111 s, the game's module 15.2 MB
from 3.1 MB), then with the BIOS's capture as well, which the session run
again wrote (151 s), and the session run again from each folder without a
window, on Vulkan at three times the console's resolution:

| The folder | The session's 8,678 frames | Interpreted: the game's code | The IOP's blocks | VU1's blocks | The BIOS's kernel |
|---|---:|---:|---:|---:|---:|
| As the wizard made it | 113.6 s | 8.36 billion instructions | 8,485 | 283 | 1.27 billion instructions |
| Made again with the session's captures | 36.2 s | none | none | none | 1.27 billion instructions |
| And the BIOS's capture | 28.5 s | none | none | none | 51 instructions, at boot |

Each run is the session at every one of its 173 fingerprints, and ends on
the same picture and the same sound. At the console's pace those frames
take 144.6 s; the folder made again runs them in a fifth of that. Of the
second make's 151 s, 146 are one file: the game's code found outside its
executable, 28.7 MB of C++ (`game_outside.cpp`), which the recompiler
writes whole where it writes an executable's code in parts; every other
file was compiled within 10 s.

After this run, at the maintainer's word, the aspect ratio's default is
16:9 for every game (ADR 0032).

The maintainer then made the game again in the wizard, from the same disc
image (its settings and its session kept, and the BIOS's capture that the
session run again wrote put among the folder's captures), and played it
again: 13,581 frames in 227.5 s, 59.69 a second where the console shows
60, its start and loading included ("Looks good"). It interpreted 546
blocks of the game's code the first session had not met (3.3 million
instructions), one block of IOP code and one of VU1's micro code, and 51
instructions of the BIOS, at boot, and wrote them down for the next make,
the BIOS's among them now (`bios-capture.toml`).

### The step done (2026-11-18)

Asked what next, the session recommended counting the maintainer's run
for the criterion, the rest of the list below a step of its own before the
folder goes to anyone else, and then P4.6; the maintainer answered "Agree"
([ADR 0033](adr/0033-the-wizards-step-ends-what-the-folder-needs-for-others-is-a-step-of-its-own.md)).
P4.5 is done.

### What it leaves for the steps after

For P4.6:

- **Code a game loads from its data** (Gran Turismo 3's) is compiled only
  once a session has met it: such a game's first session is slow, and its
  folder has to be made again in the wizard; P4.6 is to compile it by
  itself. The recompiler could write that code in parts, as it does an
  executable's.
- **A game's first session** interprets its micro code and IOP code, which
  no session had met; compiling what it wrote down for the game's next
  start, by itself, is P4.6.

For P4.8, the folder for others:

- **Disc images** other than `.iso` files of 2048-byte sectors (`.bin` and
  `.cue`, `.chd`, `.cso`): PCSX2 recognizes them, PS2Native's reader of a
  disc's files does not read them yet.
- **PCSX2's archive of patches** where PCSX2 is not installed: fetched at
  the user's word, as ADR 0028 has it, or given; the wizard has no way to
  do either yet.
- **The licences** of the libraries the folder carries beside PS2Native's,
  PCSX2's and LLVM's (Qt's, and PCSX2's dependencies'), most of which
  PCSX2's dependency package has not got: to be gathered before the folder
  goes to anyone but the maintainer.
- **A settings file edited by hand** could still give a fixed setting
  another value; the runtime does not refuse one yet.
- **Every executable on the disc is compiled**, a game's other languages
  among them (Agent Under Fire's module four times as large); a choice in
  the first step could leave some out.

## P4.6 New code in play

Pass criterion: a session that meets new code finds it compiled at its
next start. As ADR 0028 has it, the game compiles what a session had to
interpret itself, in the background, with the toolchain the wizard brought,
and uses it from its next start; nothing is compiled while the game runs
(ADR 0003). Begun on 2026-11-18, at the maintainer's word (ADR 0033), with
the compile that P4.6 would run after a session like Gran Turismo 3's
first.

### The code met outside the executables, in parts (2026-11-18)

The code a game's sessions met outside its executables, which is all of a
game's own code when its executable is a loader, was translated into one
file. The recompiler now spreads it over parts as it does an executable's
code (`ps2n-recomp compile --outside-parts`, with a unit test, an image
that holds nothing among it), and the wizard and `make-game.ps1` ask for
16, as for the micro code and the IOP code; the development build, whose
games' outside code is small, keeps one file. Gran Turismo 3 made again
from its first session's captures, the four kinds:

| | The make | Of it, the compile | The session run again |
|---|---:|---:|---:|
| The outside code in one file | 151.4 s | 146.5 s (112 files, that one the last, at 146 s) | 28.5 s |
| In 16 parts | 27.4 s | 21.1 s (128 files, 20 at a time) | 28.2 s |

The session run again is the session at every one of its 173
fingerprints from both, ending on the same picture and the same sound,
nothing of the game's code interpreted. Every test passes: 533 in the
usual tree, 534 in the module tree.

### A game compiling what its sessions meet itself (2026-11-18)

As the maintainer chose it (ADR 0034): every game's folder carries a copy
of the toolchain (198.5 MB), and with it `ps2n-remake.exe`, the wizard's
recompile without its window (`wizard/remake_main.cpp`, Qt alone, none of
PCSX2's code), Qt, and `make.txt`, how its modules are made (the title, the
disc image, the BIOS image, the executables), which the wizard and
`make-game.ps1` write. Only the wizard itself stays out of a game's folder.

- **When a session ends**, the launcher starts `ps2n-remake` at below-normal
  priority (`host/launcher.cpp`). It merges what the folder's sessions met
  into the folder's captures; when they are what the modules were compiled
  from (a fingerprint of them, `work\compiled-from.txt`, which every compile
  that ends well writes), it stops there and shows nothing. Otherwise it
  shows PS2Native's icon in the notification area, translates again,
  compiles only the files newer than their objects (the recompiler writes a
  file only when it changes; the objects are kept with a stamp of the
  toolchain that compiled them, and thrown away under another), links the
  four modules into `work\next-<time>`, writes `ready` there last, and says
  so in a notification. One runs at a time in a folder; a session that ends
  while one compiles is taken by another round of it. `work\remake.log`
  says what it did.
- **At the next start** the launcher puts the newest ready modules in place
  before the runtime loads them, and takes every ready folder away.

Checked with a fresh folder of Gran Turismo 3 (`make-game.ps1`, nothing
compiled from any session; 310 MB) and three sessions of 1,500 frames
through its launcher, muted, in a window:

| | First session | Second | Third |
|---|---:|---:|---:|
| The game's code interpreted | 5,871 blocks, 94.6 million instructions | 1,631 blocks met for the first time, 580 million instructions | none |
| The IOP's blocks interpreted | 7,846, all of them | 477 met for the first time; 7,846 compiled | none; 7,846 compiled |
| VU1's blocks interpreted | 15 | none | none |
| The BIOS's kernel interpreted | 98.5 million instructions | 51 instructions, at boot | 51, at boot |
| In the window | 57.13 frames a second | 55.46 | 57.66 |
| The recompile after it | 128 files compiled (no stamp yet), 13 s | 34 of 128 files, 7 s | nothing new, 1 s, nothing shown |

The second session's blocks are none of the first's but one: the code the
game writes over the BIOS's program loader, at `00082000`, which no module
compiles (the game's executable does not hold the address, and the BIOS's
module is compiled from the ROM's own loader), about ten thousand
instructions at boot in every session, Gran Turismo 3's from the first;
left for later. A folder `make-game.ps1` made has no fingerprint and no
stamp yet, so the first recompile after a session compiles everything; one
the wizard made has both. The wizard's folder step checked on Killzone
(`ps2n-wizard --auto`, 120 s, its folder from P4.4 made again): `make.txt`
with both of its executables, the fingerprint and the stamp written, the
toolchain copied with its files' times (the 328 files of a copy have the
kit's sizes and times, so a game's first recompile keeps the objects the
wizard compiled), Qt and `ps2n-remake.exe` beside the runtime, the wizard
itself left out; `ps2n-remake` run then found nothing new in 0.6 s. Every
test passes: 533 in the usual tree, 534 in the module tree.

### Said at once, and over the picture (2026-11-18)

The maintainer tried it: "The compilation notification was really
delayed... It should show right after closing the game showing that is
compiling, than a different one saying it's compiled. Also when the game is
running on interpreted code that can be compiled, there should show an
overlayed notification saying so" (ADR 0035). The first notification was
late because the recompile merged every session's captures before it knew
whether there was anything new (three sessions of Gran Turismo 3, twelve
merges of a 5.6 MB file), and what it showed then was an icon, which
Windows 11 keeps in the notification area's overflow, with no notification
before the end.

- **The recompile merges only the sessions it has not merged**
  (`captures\merged.txt`; one whose kind of capture the folder's captures
  lack is merged again), and shows a notification as soon as it finds new
  code, "Compiling what your session met for the first time, for the
  game's next start", and a different one at the end, "Compiled: the game's
  next start has what your session met for the first time".
- **A notice over the picture** while the game runs code a compile would
  compile, interpreted: PS2Native's own, a window of PS2Native's laid over
  the game's top left corner, letting clicks through (`host/window.cpp`,
  `ShowNotice`), never PCSX2's on-screen display. The runtime looks every
  30 frames, on the CPU thread, at what its providers count (the EE's
  interpreted cycles, the IOP's and the VUs' interpreted blocks), and shows
  it, "Running code met for the first time, interpreted. It may be slower
  now. PS2Native compiles it when you close the game.", for five seconds
  at most once a minute, when at least 1% of a processor's work over the
  last half second was interpreted; in a game's folder only (`-sessions`).
- **The executables say they are PS2Native** (a version resource in
  `assets/ps2n.rc`), which Windows puts at the head of the notifications in
  the place of `ps2n-remake.exe`.

Checked with a fresh folder of Gran Turismo 3 and one session of 900 frames
through its launcher, muted: the notice over the picture 2.7 seconds into
the session (at its boot, the IOP's code interpreted), gone five seconds
later; the window closed, the recompile knew there was new code 0.4
seconds after the launcher had ended, and its first notification was on
the screen a second later; the second 11 seconds after, when the compile
of 128 files was done. Both photographed.

### The maintainer's run with Jak and Daxter (2026-11-18)

The maintainer made a fourth game the project had never run, *Jak and
Daxter: The Precursor Legacy* (`SCES-50361`, PAL), with `PS2Native.exe`,
and played three sessions from its folder around noon (about 11 minutes
together); at 14:29 made it again in the wizard from the same disc image,
with the kit that has the notice (its sessions kept), and played a session
of 20 seconds and two long ones from its launcher, with the patch groups
"Widescreen 16:9", "No-Interlacing" and "NTSC Mode". Like Gran Turismo 3,
it runs code it loads from its data, which no executable on the disc
holds. In the maintainer's words, "Looks good" and "I tested with Jak and
Daxter". From the folder's own logs (`last-run.log`, `work\remake.log`):

| | The first long session | The second |
|---|---:|---:|
| Its modules | compiled from what the sessions before it met | the recompile's after the first |
| In the window | 141,248 frames in 2,358.1 s: 59.89 a second, where the console shows 59.93 | 82,638 frames in 1,380.5 s: 59.86 a second |
| The EE's cycles interpreted | 0.17%: 886 million instructions, none in the executable, all but 51 (the BIOS's, at boot) of code the executable does not hold | 0.04%: 142 million instructions, likewise |
| The IOP's blocks interpreted | 112 of 8,985 | 53 of 9,018 |
| VU1's blocks interpreted | 17 | 24 |
| VU0's blocks interpreted | none | none |
| The recompile after it | new code known within a second of the session's end; 51 of 128 files compiled; ready 58 s after it began | likewise; 51 of 128 files; 63 s |

The first recompile's modules were put in place at the next start, the
second long session's; the second's wait, ready, for the game's next start.

Asked what next, the session recommended P4.8, the folder for others,
before P4.7, Linux, which needs the maintainer's Linux machine for every
run; the maintainer answered "Yep".

## P4.8 The folder for others

Pass criterion: on a computer without PCSX2, a game made with the wizard
from a `.chd` image, its patches fetched at the user's word, and the folder
carrying the licence of everything in it. Begun on 2026-11-18 at the
maintainer's word ("Yep"), with the maintainer's `.chd` of a game the
project had never run, *Silent Hill 3* (`SLES-51434`, PAL; "I do, there's
a chd file for silent hill 3"). How each part is done is the session's, for
the maintainer to decide otherwise ([ADR 0036](adr/0036-the-folder-for-others-how-p4-8-is-done.md)).

### What was built (2026-11-18)

- **A disc in any format PCSX2 plays.** PS2Native's reader of a disc's
  files read `.iso` images of 2048-byte sectors alone. The runtime now
  reads a disc through PCSX2's own readers (`ps2n-host -disc-executables
  <image>`, `-disc-extract <image> <folder> [<path>...]`,
  `host/disc.cpp`): `.iso`, raw `.bin`, `.img` and `.mdf`, `.chd`, `.cso`
  and `.zso`, `.gz`, each sector's 2048 bytes of data as PCSX2's own reader
  of a disc's files asks for them. What is looked for on the disc is still
  PS2Native's (`ps2n/iso9660.h`), made free of C++ exceptions so that the
  runtime compiles it (PCSX2's build switches them off). They are modes of
  their own, which load no module and run no machine, so that the runtime
  in the wizard's folder, which has no game's modules beside it, reads a
  disc too. The wizard, a game's own recompile and `make-game.ps1` use
  them; `ps2n-recomp extract` stays for `.iso` files in development. A
  `.cue` sheet stands for the image its first `FILE` line names, which
  PCSX2 opens (PCSX2 opens no sheet itself). A test of its own,
  `disc/formats`: a small disc of ours written as an `.iso`, a raw `.bin`
  and a `.cso` (`tests/disc/make_images.cpp`), each listed and extracted
  the same, a file the disc has not got and a file that is no disc refused.
- **The executables chosen.** The first step lists the disc's executables,
  each ticked; the one the disc boots cannot be left out. One left out runs
  interpreted, captured, until the game's own recompile has compiled what a
  session met of it (P4.6).
- **PCSX2's archive of patches where PCSX2 is not installed.** The
  settings step offers, at a button, to fetch it from the latest release of
  PCSX2's patches project (the file PCSX2's own builds put among their
  resources), with PCSX2's own downloader (WinHTTP; libcurl on Linux), or
  to take a `patches.zip` the user chooses (`wizard/patches.cpp`). It is
  checked to be a zip of patch files and kept in the wizard's folder,
  `patches\patches.zip`, for the games made after; a game's folder gets the
  game's own patch file from it, as from an installed PCSX2's.
- **A fixed setting refused.** In a folder the wizard made (`-packaged`),
  the runtime will not start when the game's settings file sets what
  PS2Native fixes, and says which, before anything runs; the launcher shows
  it, as any reason it could not play. The list is the one the wizard keeps
  out of the file (`ps2n::game::kFixedSections`, `kFixedKeys`), now shared
  by both. The settings files of the maintainer's four folders set none.
- **The licences.** `kit.ps1` writes `licences\`: PS2Native's and PCSX2's
  (GPL-3.0); PCSX2's own list of its third-party licences
  (`ThirdPartyLicenses.html`), which covers PCSX2's dependency package and
  what PCSX2 builds in, but not SDL and Qt; SDL's; LLVM's; `Qt-NOTICE.txt`;
  where Microsoft's terms for its C++ runtime are, as Visual Studio's own
  `Redist.txt` names them; and `README.txt`, which is which and where the
  source of each is (PS2Native's commit, PCSX2's tag). Qt's notice is made
  from Qt's own SBOMs in PCSX2's dependency package: the nine Qt files the
  folder carries (four libraries, five plugins), the code of others built
  into each (32 components: PCRE2, double-conversion, TinyCBOR, MD4C, the
  memory allocators of Vulkan and Direct3D 12, ...), each with its licence
  and copyright and its own licence file, and every licence text named (17),
  from Qt's source of the same release, `qtbase-everywhere-src-6.12.0.zip`
  (fetched into `deps\qt-6.12.0-licences` when not there, checked against
  the SHA-256 in PCSX2's script for its dependency package). Qt is carried
  under the LGPL, version 3, its libraries files of their own. `kit.ps1`
  says when the tree has changes not committed: the folder for others is
  made from a tree committed and pushed, into a folder of its own (`-Out`),
  without `games\` or `patches\`.

### Checked on this computer (2026-11-18)

- **The formats.** Jak and Daxter's `.iso` written again as a `.cso` (998
  MB, raw deflate blocks of 2048 bytes) and as a raw `.bin` of 2352-byte
  sectors (1.68 GB, with a `.cue`), in the build tree for the check and
  deleted after it: the runtime lists the same executable from all three
  and extracts it byte for byte the same. Silent Hill 3's
  `.chd` (2.2 GB, made for CDs: the codecs `cdlz`, `cdzl` and `cdfl`, units
  of 2448 bytes): its executable, `SLES_514.34` (3.4 MB, 848,094
  instructions), listed in 0.14 s and extracted whole.
- **Silent Hill 3 from its `.chd`, as on a computer without PCSX2**
  (`ps2n-wizard --auto --without-pcsx2 --fetch-patches`, from the folder
  `kit.ps1` made, the wizard's folder without an archive of patches). The
  first step recognized it (`SLES-51434`, CRC `5088CCDB`, PAL-M) and listed
  its one executable; the settings step fetched PCSX2's archive of patches
  (2.18 MB) into `patches\` and took the game's from it, "Widescreen 16:9"
  and "50 FPS", which the wizard enables, with the EE overclock its note
  asks for (130%).
- **What it found.** The recompile did not end: one file, 16.9 MB of C++,
  had not compiled after 29 minutes and 2.6 GB. Silent Hill 3's executable
  is one segment (`00100000` to `0043C380`, read, write and execute), its
  data with its code and none of its sections named, and its code ends near
  `0034C000` (from `00350000` on, not one `jr $ra`): nothing after its last
  function starts another, which took in the data, 187,835 words, as one
  C++ function. The recompiler now cuts a function longer than 16,384
  instructions into pieces (ADR 0036, 7): Silent Hill 3's 8,449 functions
  became 8,462, and the analysis of every executable of the four games run
  before (Killzone's two, Agent Under Fire's nine, Gran Turismo 3's, Jak
  and Daxter's) is the same as before, word for word.
- **Then.** The wizard made the game in 154.7 s (the recompile 149 s, 77
  files; the game's module 57.5 MB), with no box of Windows' for a missing
  library. Its `settings.txt` and `make.txt` name the `.chd`. Started from
  its folder, muted, the runtime played 90 frames from the `.chd`; and the
  game's own recompile after that session took the executable from the
  `.chd` through the folder's runtime and compiled what the session met (40
  of 111 files), ready 13 s after it began.
- **A fixed setting by hand.** Two lines written into that folder's
  settings file (`EnableEE` under `EmuCore/CPU/Recompiler`, `WaitLoop` under
  `EmuCore/Speedhacks`): the runtime stopped after 0.23 s, before anything
  ran, saying "the game's settings file ... sets what PS2Native fixes:
  EmuCore/CPU/Recompiler/EnableEE, EmuCore/Speedhacks/WaitLoop"; with the
  file as the wizard wrote it, it played.
- **The command line with a `.cue`.** `make-game.ps1 -Image` the `.cue`
  beside Jak and Daxter's raw `.bin`: the folder made in 9.5 s, its settings
  naming the `.bin`, the executable read through the kit's runtime, which
  has no game's modules beside it.
- **The licences.** `licences\` as above, `Qt-NOTICE.txt` 198 KB: nine Qt
  files, 32 components, 17 licence texts.
- **Every test passes**: 534 in the usual tree, 535 in the module tree,
  `disc/formats` among them, and the unit tests (the cut of a long function
  among the recompiler's, the reader of a disc's files without exceptions
  among the core's).

### The maintainer's run (2026-11-18)

The maintainer ran the criterion the same evening on their Windows 10
computer, P4.3's, which has no PCSX2 ("It doesn't have PCSX2"): the folder
for others made from `fbb2e77`, on a drive of its own there, with the
`.chd` and the BIOS beside it. They brought the folder back to this
computer (`build\kit-for-others`) and said: "Everything went flawlessly,
however I think running the game while compilation is running in the
background shouldn't be allowed." From the folder's own files, by the
laptop's clock:

- **The wizard.** PCSX2's archive of patches fetched at the settings step's
  button at 23:12 (`patches\patches.zip`, 2.18 MB); the game's own settings
  file enables the groups "50 FPS" and "Widescreen 16:9", and the EE
  overclock the first asks for, nothing else. The game's executable taken
  from the `.chd` at 23:12:36, and the folder written at 23:19:56: about
  seven minutes and twenty seconds for the recompile (149 s on this
  computer).
- **Four sessions** from the game's folder, each written down in its
  `sessions` with what it met for the first time (and each a few places in
  the BIOS at boot, 656 the first):

| Session | Began | Frames | Ended | What it met for the first time |
|---|---|---:|---|---|
| 1 | 23:20:04 | 3,407 | 23:22:00 | 28 places in the game's code; 9,526 blocks of the IOP's code; 31 blocks of VU0's micro code and 281 of VU1's |
| 2 | 23:28:30 | 1,891 | 23:29:14 | 112 blocks of the IOP's code |
| 3 | 23:30:18 | 4,582 | 23:31:54 | 5 places in the game's code; 186 blocks of the IOP's code; 24 blocks of VU0's micro code and 23 of VU1's |
| 4 | 23:31:57 | 136 | 23:32:06 | nothing |

- **The recompiles.** The first session, which met the most, played its
  3,407 frames (68 s of the console's time) in the 116 s from its start to
  its end. The modules the game runs now were finished at 23:29:56 and put
  in place at the third session's start. The recompile after the third
  session (`work\remake.log`) translated the game's code in 28 s and
  compiled 116 of 128 files, eight at a time, ready at 23:38:06, 6 minutes
  13 seconds after it began; its modules wait in `work\` for the next
  start. The reports of the earlier sessions and recompiles were written
  over by the later ones (`last-run.log` and `remake.log` are each the
  last one's).
- **The fourth session** began three seconds after the third had ended,
  while that recompile was under way, and was closed after 136 frames: 3.2
  s in the window, at 41.41 frames a second where the console shows 50,
  nothing of the game's code interpreted.

### A game does not play while it compiles (2026-11-18)

At the maintainer's word ([ADR 0037](adr/0037-p4-8-done-a-game-does-not-play-while-it-compiles.md)),
a game's launcher (`host/launcher.cpp`) no longer starts the game while
the folder's own recompile compiles. It waits for it in a window of its own
(Windows' task dialog: "Compiling what your last session met for the first
time", a moving bar, Cancel), and plays as soon as the compile is done,
with what was compiled put in place; cancelled, it does not start the
game, and the compile goes on. The recompile (`wizard/remake_main.cpp`)
now lets go of its lock, `work\remake.lock`, as soon as its modules are
ready or could not be made, before the notification it then shows for ten
seconds. The launcher counts as compiling a recompile that holds the lock,
or one started less than 20 seconds before that runs still, which may not
have taken it yet, found among the programs running by its file (the
folder's `ps2n-remake.exe`). It shows its window only after a second and a
half of waiting, which a recompile that finds nothing new does not reach.
The window is drawn at the screen's scale; the launcher looks up Windows'
function for it (the common controls of version 6, which its manifest now
names) and says in a message box where it cannot show it, so that it starts
on any Windows all the same.

Checked on this computer, twice, the second time with the window's text as
it is now, in the Silent Hill 3 folder made here with the new launcher and
recompile put in it, each session 120 frames through the launcher, muted,
in a window of 1280 by 720 (the figures are the second time's):

- **Started before the recompile has taken its lock.** The recompile
  started and held suspended, the launcher 54 ms after it: three seconds
  later its window was up and the runtime not started. The recompile let
  go on, the window stayed until the compile was done, 17 s later, and the
  runtime started 19 ms after it closed.
- **Cancelled.** The launcher started two seconds after a recompile: its
  window up 1.7 s later, closed 1.4 s after that; the launcher ended with
  code 0, no runtime started, no session written, and the compile went on
  to its end.
- **A recompile that finds nothing new**, the launcher 13 ms after it: no
  window; the runtime started 230 ms after the launcher, against 117 ms
  with no recompile at all, one wait of 100 ms more (such a recompile ends
  50 to 60 ms after it starts).
- **No recompile**: the runtime started 117 ms after the launcher, no
  window.

The test suites were not run again: neither program is part of what they
run.

### The step done (2026-11-18)

P4.8's criterion is met with the maintainer's run (ADR 0037). What it
leaves:

- **The folder for others** is to be made again with `kit.ps1 -Out` from a
  tree committed and pushed with the launcher that waits, before it goes to
  anyone.
- **Microsoft's terms** for its C++ runtime are online
  (`https://aka.ms/vs/18/redistribution`, as Visual Studio's own
  `Redist.txt` names them): what they ask of whoever gives the folder to
  others is the maintainer's to read.

### The maintainer's answers (2026-11-19)

Asked four things the next morning, each with the session's
recommendation, the maintainer answered "1. Yes 2. Yes 3. Yes 4. Ok": the
work committed and pushed; the game waits for the compile and then plays,
as above, rather than being refused or played at once with the compile
stopped (the maintainer's since, ADR 0037); the new launcher put into the
folders of the maintainer's games made before it; and P4.7, Linux, next.

The new launcher went into the two such folders that compile what their
sessions meet themselves, Killzone's and Jak and Daxter's, the old ones
kept in `build\launchers-before-adr-0037`. Started in each with the
folder's `work\remake.lock` held as `ps2n-remake` holds it, it showed its
window 1.7 s later and started nothing; closed, it ended with code 0, no
session written. Their recompile stays as it was: the new `ps2n-remake.exe`
takes the executables from the disc through the folder's runtime
(`-disc-extract`, P4.8), which their runtimes are older than. Theirs takes
the same lock, but lets go of it only when it ends, ten seconds after its
last notification, which a game started meanwhile waits for too. The
folders made before P4.6 do not compile by themselves, and keep their
launcher.

## P4.7 Linux

Pass criterion: on the maintainer's Linux machine, a laptop with Linux Mint
and, as the maintainer thinks, NVIDIA's GTX 1660, a game made with the
wizard from its disc image plays from its folder at the console's pace, and
what a session meets for the first time is compiled in the background for
its next start (the session's proposal, accepted: "3. Yes"). Built and
tested first on a Linux inside this computer, WSL 2 with Ubuntu 22.04 (ADR
0038: "1. Sure."). Linux is reported as working only after the
maintainer's run (ADR 0004).

### The Linux inside this computer (2026-11-19)

- **WSL 3.0.5 with Ubuntu 22.04.5**, which the maintainer installed:
  20 processors and 31 GB inside it.
- **PCSX2's build packages** as PCSX2's own Linux build installs them
  (`.github/workflows/linux_build_qt.yml`), and **PCSX2's dependencies**
  built by its own script as its CI builds them (`BUILD_FFMPEG=1`): Qt
  6.12.0, FFmpeg 9.0.1, SDL 3.4.20, shaderc and the rest, in about 8.5
  minutes. Qt 6.12 asks for CMake 3.25 or later, where Ubuntu 22.04 has
  3.22: Kitware's own CMake 3.31.12, its SHA-256 checked. **LLVM's own
  22.1.3** for Linux, the version the Windows builds and the wizard's
  toolchain use (ADR 0030), its SHA-256 the one GitHub publishes for it.
  For the tests, Mesa's Vulkan drivers; for a crash, `gdb`.
- **The repository** inside it is a clone of the Windows one, with git's
  line endings: Git for Windows gives the working tree CRLF ones, with which
  PCSX2's shell scripts do not run. The working tree's changes are carried
  over before each build, only the files whose content changed written.

### Built and tested on Linux (2026-11-19)

- **The build-time tools** and their unit tests: built with no warning,
  both suites pass.
- **The runtime**, with `scripts/linux/build.sh` (rewritten: its options are
  `build.ps1`'s): 918 steps, no error, at the first build.
- **Every test passes on Linux**: 534 in the usual tree (2 skipped, as on
  Windows without the self-test's captures), in 110 s on half the
  processors; 534 in the module tree, the compiled code in shared objects of
  its own (Windows' 535th, the stack probe a module defines for itself, is
  Windows' alone: Linux asks for no such probe). Windows still passes all
  of its own after the changes, 534 and 535.

What it took, Linux's alone:

- **A module of compiled code is a shared object** (`ps2n-game.so` and the
  three others), compiled freestanding with clang (`-nostdlibinc
  -ffreestanding`, every symbol hidden but its entry), linked with no C
  library; it needs no library at all. The host loads it with `dlopen`,
  bound whole as it is loaded. PCSX2's build hides every symbol of its own
  on Linux (`-fvisibility=hidden`), which a hidden symbol's own name cannot
  be exported under: the host's linker gives the 26 of PCSX2's variables
  and functions that compiled code reaches names of PS2Native's,
  `ps2n_pcsx2_` and PCSX2's name (`--defsym`), which the executable
  exports with the runtime's (`ps2n/pcsx2.h`, `tests/tests.cmake`). Every
  symbol the game's module asks for, the host exports.
- **A run without a window has a window never shown where its renderer is
  OpenGL.** PCSX2 picks OpenGL for its null and software renderers where
  the first Vulkan device is a software one (llvmpipe, as under WSL) or
  Intel's, and its OpenGL on Linux makes no context without an X11 or
  Wayland window (`window::CreateHidden`).
- **Every run with OpenGL ended in a crash**, after its last word: PCSX2
  unloads its graphics library when it closes the renderer, before its GS
  thread ends, and libglvnd's `libEGL` (and the drivers it loads under WSL)
  had left destructors of that thread's own data behind, which glibc called
  in code no longer there. The host keeps every library loaded by the time
  the machine is set up (`RTLD_NODELETE`), and has PCSX2 choose its graphics
  device on the main thread, which ends with the process.
- **Two runtimes setting their machines up at once collided** (6 of 534
  tests the first time): PCSX2 makes the GS's memory under one name for
  every process (`/GS.mem`). The host gives that name its process's number,
  as PCSX2's other shared memory has (`host/shm_names.cpp`); serializing
  the machines' setting up instead took the tests from 114 s to 390 s.
- **A difference from microVU on Linux**, found by the self-test in 3 of
  6,000 random micro programs: where a program ends at a branch in a
  branch's delay slot (an "evil jump" with the E bit), TPC is the branch's
  target on Linux and the clip flag on Windows, by which register each
  system's calling convention gives microVU's `arg1regd`
  (`runtime/vu_interp.cpp`).
- **Linux tells the cases of file names apart**: the tests link the BIOS's
  ROM1, ROM2 and EROM under the lower-case extension PCSX2 looks for (the
  maintainer's are `.ROM1` and `.ROM2`).
- **The software renderer's picture** is put together and read back on the
  graphics device, whose arithmetic is the platform's: under WSL 46 of its
  143,360 pixels came out one step from Windows', stock PCSX2's and
  PS2Native's alike. On Linux each configuration's frame is compared with
  stock PCSX2's on the same computer, in the same suite.
- **The game's window** is an X11 one (under Wayland through XWayland, as
  PCSX2's own Linux build draws): the same keys, full screen through the
  window manager (Alt+Enter, F11), the notice over the picture a window
  inside the game's, its text Xft's (loaded when the first is shown; X's
  "fixed" font where there is no Xft). Under WSLg it showed a test program's
  picture on Vulkan and on OpenGL, and the notice over it, photographed.
- **The launcher, the wizard and the recompile build on Linux**: the
  launcher (`wizard/launcher_main.cpp`) Qt's windows where Windows'
  (`host/launcher.cpp`) has Windows' own; the wizard with Qt's private
  platform module, as PCSX2's own Linux build. What the wizard and the
  recompile do on Linux (the toolchain's programs, the modules' names, the
  folder) is next, then the folder made for Linux (`kit.sh`).

### The notice over a full-screen game (2026-11-19)

The maintainer asked whether the notice over the picture (ADR 0035) had
stopped working: Jak and Daxter had slowed down, and closing it the
recompile's notification said it was compiling, but no notice had shown.
Found ([ADR 0039](adr/0039-the-notice-over-a-full-screen-game-exclusive-full-screen-disallowed.md)):

- **The runtime now reports how near the notice's line a run came** (in how
  many half seconds a processor's work interpreted was over it, the first,
  the most in one, and how often it was shown). The maintainer's session of
  12:14 (109,508 frames), run again without a window from its folder's own
  modules, the session at every one of its 2,190 fingerprints: over the
  line in 12 of 3,649 half seconds, the first at frame 2,640, at most
  10.70% of the EE's cycles interpreted in one. The notice was due.
- **Over a game covering the screen, it reached the screen only at a
  session's start.** Its window was there and shown in every check. The
  maintainer watched a scratch copy of Jak and Daxter's folder, its own
  runtime started by its own launcher, interpreting from the start: shown at
  3 s and at 63 s, only the first seen; with PCSX2's
  `ExclusiveFullscreenControl = 0`, both. PCSX2's default lets the graphics
  driver take such a game over (Vulkan's full-screen exclusive), which
  NVIDIA's does once it has run a moment.
- **Exclusive full screen is disallowed by default on Windows**, and the
  game folders on this computer got the line in their settings files.
- The session's own work on the same computer, Linux test suites on all 20
  threads, had slowed the maintainer's earlier session: Linux builds and
  tests now use half the processors, Windows' run at below-normal priority.

### The wizard, the recompile and the folder on Linux (2026-11-19)

- **What the wizard and the recompile do on Linux** (`wizard/platform.h`):
  they compile a module with the toolchain's `clang`, with the flags the
  development build compiles one with (`-O3 -fPIC -msse4.1 -nostdlibinc
  -ffreestanding -fvisibility=hidden`), and link it with the same `clang`,
  which runs `ld.lld` beside it, with no library and no import library
  (`ps2n-game.so` and the three others, whose undefined symbols are the
  runtime's, bound when it loads them). Programs have no `.exe`, and the
  folder's text files Linux's line ends and separators.
- **A BIOS image on another file system than the game's folder** (a hard
  link cannot cross one) is linked into the folder symbolically, its ROM1,
  ROM2 and EROM under the lower-case extensions PCSX2 looks for; Windows,
  which lets no user make a symbolic link, still reads such a BIOS where it
  is.
- **PCSX2's archive of patches** is taken from a PCSX2 installed from a
  distribution's packages or from Flathub, where there is one (an AppImage
  keeps its own inside itself), and otherwise fetched or given, as on
  Windows.
- **The folder** (`scripts/linux/kit.sh`, `kit.ps1`'s counterpart, in
  `build/kit-linux`): `PS2Native` at its root, the launcher, which starts
  the wizard; the runtime, with Qt's windows on X11 (on Wayland through
  XWayland, as the game's window) and the libraries its programs need,
  PCSX2's dependencies and 57 of Ubuntu 22.04's: every one but those
  AppImages leave to the system (pkg2appimage's list, which linuxdeploy
  follows, with which PCSX2 makes its own Linux release on the same Ubuntu
  22.04), from libcurl and OpenSSL to the X11 utilities Qt's plugin needs,
  each library finding the others beside it (`$ORIGIN`, set with
  `patchelf`); what is left to the system is glibc 2.35 or later, libstdc++,
  the graphics driver, X11, fonts and ALSA. The toolchain: LLVM's own
  `clang` and `ld.lld`, their symbol tables stripped (100 MB of 470;
  nothing reads them), with the compiler's headers and the libraries
  `ld.lld` needs (libxml2 and ICU). The licences as `kit.ps1` writes them,
  Qt's notice made from the SBOMs of PCSX2's Linux build of Qt, with the
  texts from Qt's source; and each Ubuntu package's own copyright file,
  with where Ubuntu keeps the source of that very version. The runtime is
  154 MB and the toolchain 401 MB, which a game's folder copies (ADR 0034);
  `--archive` packs the folder into a `.tar.xz`, which keeps who may run a
  program where a copy through a stick formatted for Windows does not.
- **A game made with it inside that Linux**, in an environment of nothing
  but the folder (no library path, the system's programs alone), on half the
  processors: Silent Hill 3 from the maintainer's `.chd`, as on a computer
  without PCSX2, its patches fetched: in 123 seconds, 116 of them compiling
  77 files, 10 at a time. Played from its folder by its own launcher (a
  minute, muted, in a small window without a renderer): 49.72 frames a
  second, the console's 50.00; its IOP code all interpreted (7,784 blocks,
  none compiled yet) and 2.23% of the EE's cycles (the BIOS's kernel), the
  notice due all the time and shown twice. When the session ended, the
  launcher started the folder's recompile, which compiled what it met (128
  files) in two minutes; the next start took its modules, and the same
  minute interpreted none of the IOP's code and 0.00% of the EE's cycles,
  at 49.93 frames a second.
- **Started while its recompile compiled** (the game module's 84 objects
  made again), the launcher waited for it in its window ("Compiling what
  your last session met for the first time", photographed under WSLg), two
  minutes, and then played with what it compiled. Having shown that window,
  it crashed as it ended, after the session: Qt's application, left to go
  with the program's static data, went after Qt's own (`gdb`:
  `~QGuiApplication` from the exit handlers). It goes before `main` returns
  now (`wizard/launcher_main.cpp`), and the same start ends as a session
  does.

### Compiled in a window of its own (2026-11-19)

At the maintainer's word ([ADR 0040](adr/0040-a-game-compiles-in-a-window-of-its-own-and-never-starts-with-anything-left-to-compile.md)):
"Compiling shouldn't be done on the background, but yes on a foreground
modal/window (whatever you recommend). Also, the user is able to click
"Later" or close the modal/window (which is the same thing). What this does
is, next time the game runs, it will first compile pending compilations
before actually running." And: "It shouldn't be possible to run the game
without compiling pending compilations first."

- **`ps2n-remake` compiles in a window of its own** (`wizard/remake_main.cpp`),
  shown only when there is something to compile, at normal priority on
  every processor: what it compiles and for what ("Compiling what this
  session met for the first time", "So that Silent Hill 3 runs it at full
  speed from its next start"), how many of the files it has compiled, what
  it is doing, and Later, which closing the window is too. Later stops it;
  the objects compiled are kept. Done after a session, it says "Compiled"
  for three seconds. A compile that fails says why, with where its log is.
  The icon in the notification area and the notifications are gone.
- **The game never starts with anything left to compile**: before the
  runtime, the launcher (`host/launcher.cpp`, `wizard/launcher_main.cpp`)
  runs `ps2n-remake --before-play`, which compiles what is left in the same
  window ("Silent Hill 3 starts when it is done") and, a compile already
  running after a session, waits for it first; the game starts only when it
  ends with 0. Later there, or a compile that fails, leaves the game
  unstarted. The launcher's own wait (ADR 0037) is gone with it.
- **In front**: on Windows the game's window gives, as it closes, the right
  to bring a window to the front, and `ps2n-remake` asks Qt to activate its
  window whatever started it (Qt's `AlwaysActivateWindow`): without that, a
  window started by another program stayed behind the one in front.
- **`work/remake.log`** keeps every run, one before each start and one
  after each session, started again past a megabyte.

Checked on Windows, in a scratch folder of Silent Hill 3 with the new
launcher, recompile and runtime, each start muted in a small window without
a renderer: with nothing left to compile, the game started at once and no
window showed; with the game module's 84 objects to compile again, the
window, in front, and then the game; Later 40 seconds into that compile,
the game not started and 30 objects kept, the next start compiling the
other 54 and then playing; after a session that met what was not compiled,
the window, and Later there, the next start compiling it first; after a
session with only a link left, "Compiled" for three seconds. Inside the
Linux, the same folder of the Linux one: the window before the game and the
game after it; Later (the window asked to close as a window manager's close
button asks) leaving the game unstarted and 37 objects kept, the next start
compiling the other 47 and then playing; and "Compiled" after a session.
The window's secondary lines, first drawn as disabled text, which Qt's
Linux style draws nearly white, have a colour between the text's and the
window's. Every test passes on Windows, 534 in the usual tree and 535 in
the module tree.

The maintainer's answers: "1. Yes 2. Yes to all games 3. Yes" (committed
and pushed; the game folders on this computer given the new programs; the
Linux folder for their laptop made again from the commit). Jak and Daxter's,
Killzone's and Silent Hill 3's folders got the launcher, the recompile and
the runtime; Agent Under Fire's two and Gran Turismo 3's, made before a
game's folder compiled anything itself, the launcher and the runtime, and
compile nothing until they are made again with the wizard. Each folder's
runtime loads its modules.

### The run inside WSL (2026-11-19)

The Linux laptop is not the maintainer's to use. Asked whether the tests
could be made inside this computer's Ubuntu, the session ran Silent Hill 3
from the Linux folder there on PCSX2's OpenGL renderer, which inside WSL is
Mesa's D3D12 driver on this computer's RTX 4070 SUPER: 1,799 frames at
49.67 a second, the console's 50, at three times the console's resolution,
0.00% of the EE's cycles interpreted. Vulkan inside WSL is the CPU's
(llvmpipe), and the first controller does not reach WSL. At the
maintainer's "Yes" (ADR 0041) their own run there counts for the
criterion, and Linux is described as tested under WSL 2 until a Linux
machine of its own runs it.

For the run: the Linux folder made from the committed tree (`f30e7cc`,
`build/PS2Native` inside the Ubuntu); a shortcut on the maintainer's
desktop, "PS2Native (Linux)", which starts its `PS2Native` through
`wslg.exe`, without a console window (checked: it starts the wizard; Qt
says it has no Wayland plugin and takes X11's); in the wizard's settings
OpenGL, PCSX2's patches fetched at the button; the keyboard.

### The maintainer's run (2026-11-19)

Jak and Daxter (`SCES-50361`), made by the maintainer with the Linux wizard
from its `.iso` (OpenGL), played from its folder for five sessions, each
started by its launcher (a second desktop shortcut, "Jak and Daxter
(Linux)"):

| Session | Frames | Renderer | Frames a second (the console's 59.94) | Interpreted |
|---|---|---|---|---|
| 1 | 1,971 | OpenGL | 47.18 | 19.73% of the EE's cycles (Jak's code, loaded from its data); the IOP's and the VUs' code all |
| 3 | 1,133 | OpenGL | 55.39 | 0.00% of the EE's cycles; 176 of the IOP's 7,929 blocks |
| 5 | 3,380 | software | 54.13 | 0.00% of the EE's cycles; none of the IOP's code; 3 blocks of VU1's, 8 times |

(The second and fourth sessions, 4,085 and 4,004 frames, are written down in
the folder; `last-run.log` keeps only the last session's report.) After the
first, its compile window compiled what it met, 128 files on 20 processors,
in 18 seconds; after each later one, what it added. Inside WSL, on compiled
code, Jak and Daxter keeps about 90% of the console's pace, where it keeps
the console's pace on Windows and Silent Hill 3 kept 99.3% inside WSL.

The maintainer: "I guess it's good. Some characters have transparent parts
but I guess it's just OpenGL." OpenGL inside WSL is Mesa's translation to
Direct3D 12; on PCSX2's software renderer, which draws on the processor,
the characters are whole ("Yep software render seems to fix it"). Then:
"Let's create releases on Github." P4.7 is done (ADR 0041), and with it
every step of Phase 4; the first release, 0.1, follows (ADR 0042). The
maintainer published it on 2026-11-19 (tag `v0.1`, a pre-release).

## The speed step (ADR 0043)

At the maintainer's word on 2026-11-20 ("How come our compiled games are
running slower than PCSX2's ...? We need to check why and fix it"; "How
come when our games are running in interpreted mode ... they're far slower
than when running in PCSX2?"), a step of its own: first measure, in the
configuration users get, then make what the profiles show smaller, one
change at a time ([ADR 0043](adr/0043-a-speed-step-compiled-code-against-pcsx2-and-faster-interpreters.md)).

### How it is measured

A copy of each game's folder is made by `make-game.ps1` from the disc image
and the folder's own captures, into `build\measure\kit\games` (never the
maintainer's own folders), its modules compiled exactly as a game's folder
compiles them, without a profile, but with line tables beside them
(`make-game.ps1 -LineTables`, for measurements only), so that a profile
names their functions and lines (`ps2n-host -profile` now tells the four
modules apart). A session the maintainer played in that game's folder is
run again from the copy (`game.ps1 -Runtime <copy>\ps2n-host.exe -Replay
<session>`), without a window, under stock PCSX2 (`stock-jit`, the same
runtime with PCSX2's recompilers) and as compiled (`ps2n-static`), in turns,
three rounds each on the fast cores, the time taken from frame 1 to the
session's last (`-Marks 1`), and a fourth round of each profiled. Every
run is the session at every fingerprint. Jak and Daxter is run with
nothing drawn; the others on Vulkan at the console's resolution, since
PCSX2's null renderer stops at an assertion when Gran Turismo 3 draws (a
box that came up on the maintainer's screen once; the runs have since been
made on a desktop of their own that nobody sees, `build\measure\hidden.ps1`).

### Compiled code against PCSX2's recompilers (2026-11-20)

| Game, session | Frames | Stock PCSX2 | Compiled | Ratio |
|---|---:|---|---|---:|
| Jak and Daxter, `20261119-110909` (nothing drawn) | 8,357 | 58.94, 58.16, 57.49 s | 72.56, 71.68, 72.18 s | 1.24 |
| Gran Turismo 3, `20261118-102727` | 13,582 | 50.69, 50.90, 50.08 s | 58.98, 58.37, 58.90 s | 1.16 |
| Agent Under Fire, `20261117-185759` | 9,000 | 27.54, 27.53, 27.41 s | 32.38, 31.66, 31.86 s | 1.16 |
| Killzone, `20261117-221825` | 9,300 | 44.93, 45.28, 45.14 s | 48.21, 48.11, 48.32 s | 1.07 |

(Silent Hill 3's sessions are a few seconds each; from boot, without one,
its first 3,000 frames took 3.19 to 3.23 s under stock PCSX2 and 4.32 to
4.33 s compiled: start-up, the IOP's code met there interpreted.)

Where the difference is, by the profiles (seconds of the CPU thread):

| | Jak and Daxter | Gran Turismo 3 | Agent Under Fire | Killzone |
|---|---|---|---|---|
| The game's EE code: PCSX2's recompiler's, compiled | 8.6, 16.0 | 11.6, 13.5 | 10.9, 12.7 | 15.7, 18.1 |
| The IOP's code: PCSX2's recompiler's, compiled | 2.5, 4.4 | 3.9, 6.3 | 1.3, 1.8 | 2.7, 4.6 |
| The micro code: PCSX2's recompiler's, compiled | 16.2, 16.6 | 6.9, 6.7 | 2.7, 2.3 | 6.6, 6.8 |
| Where compiled code reaches memory that is not plain (`memoryFault`, `FindStep`, `FindRunning`) | 1.2 | 2.2 | 2.6 | 0.6 |

- **Every access of compiled code to memory that is not plain** (a device's
  registers) looked its instruction up in its block (`memoryFault` →
  `FindStep` → `FindRunning`), although only the first access of each
  instruction changes anything: 8.0% of Agent Under Fire's run (a loop that
  waits on a GS register), 3.7% of Gran Turismo 3's, 1.7% of Jak and
  Daxter's, 1.2% of Killzone's.
- **The IOP's compiled code takes 1.4 to 1.7 times the time of the code
  PCSX2's IOP recompiler makes**, in every game, and its provider's
  `ExecuteBlock` 0.9 to 1.7% of the run more.
- **Jak and Daxter's own code**: the multimedia instructions (128 bits)
  carried out on the core's copy of the registers (`PMADDH`, `PAND`,
  `PEXTUB`, `PSRAW`, `PADDW`, ... about 15% of its compiled code's samples),
  where PCSX2's recompiler keeps the registers in host registers; and the
  VU0 instructions (17%), with their flags computed by a call
  (`vu0::detail::Flags`, 1.2% of the run).
- **The six loops of `bench.s`** (the site's chart), timed in the module
  tree before the changes, `bench.ps1 -Repeat 3`, the best of three, in
  milliseconds: under stock PCSX2's recompilers, compiled, under PCSX2's
  interpreters, under PS2Native's:

  | Loop | Stock PCSX2 | Compiled | Ratio | PCSX2's interpreters | PS2Native's |
  |---|---:|---:|---:|---:|---:|
  | sum | 70.6 | 65.2 | 0.92 | 1,363.1 | 1,020.6 |
  | mem | 18.9 | 18.1 | 0.96 | 369.9 | 291.4 |
  | call | 29.4 | 28.3 | 0.96 | 608.3 | 493.9 |
  | fpu | 49.6 | 49.4 | 1.00 | 441.2 | 311.8 |
  | mmi | 8.7 | 10.1 | 1.16 | 208.1 | 163.0 |
  | jump | 49.0 | 49.9 | 1.02 | 1,314.5 | 857.0 |

  On the loops compiled code is at stock PCSX2's time or below it, but for
  the 128-bit instructions; and PS2Native's interpreter is faster than
  PCSX2's on every one (it was slower at the proof of concept, before the
  record of blocks: it decodes a block's instructions once now). What a
  game does that the loops do not (devices, the IOP, VU0) is where the gap
  in the games is.
- **What compiled code asks the runtime about at every execution**: a block
  of a page that is not write-protected compares its words through two
  calls (`askAbout`, `checkedAnswer`): 80 million times in Gran Turismo 3's
  run, 40 million in Jak and Daxter's, 23 million in Killzone's. A
  variant's label asks too (counted apart now): 13,366 times in Jak and
  Daxter's, about none in the others: nothing to gain there.

### Code met for the first time (2026-11-20)

The first session of each, run again from a folder made from the disc alone,
so that what it met for the first time is interpreted again, as it was:

| First session | Frames | Stock PCSX2 | PS2Native | Ratio | Interpreted |
|---|---:|---|---|---:|---|
| Gran Turismo 3, `20261118-095532` | 8,678 | 21.48, 21.74, 21.49 s | 108.54, 111.61, 108.66 s | 5.0 | 31.84% of the EE's cycles; the IOP's and VU1's code |
| Jak and Daxter, `20261118-120020` | 2,564 | 14.01, 13.98, 14.03 s | 60.49, 59.64, 60.18 s | 4.3 | 31.83% of the EE's cycles; the IOP's and the VUs' code |

The interpreters alone, against PCSX2's own (`ps2n-ee` and `stock-interp`,
every processor interpreted), on Gran Turismo 3's first 3,000 frames:
PS2Native 7.56 s, PCSX2 16.66 s. **PS2Native's interpreters are 2.2 times
as fast as PCSX2's**; what PCSX2 does with new code is compile it at once,
which no build of PS2Native's ships (ADR 0003). PCSX2's interpreters fetch
every instruction from memory each time (`iopMemRead32`, 21% of that run)
and test for events at every branch; PS2Native's decode a block once and
follow the record of blocks.

Where Gran Turismo 3's first session spends its time (88% of it in
PS2Native's interpreters): the EE's about 62% (`RunRecStep`, `RunRecSteps`,
`ExecuteOwn`, `ProviderExecute`, of which 6.0% in `r5900::info`, an
out-of-line lookup made for every instruction, and 1.3% in `Bios` and
`Physical`, made for every block); the VUs' 14%; the IOP's 9% (2.2% in
`r3000a::decode`, an out-of-line decode made for every instruction, every
time).

### The changes, each timed against the runtime before it (2026-11-20)

Each set of changes built into both trees, every test passing in each (535
and 534); then a copy of each measurement folder with the new runtime in the
place of the old (the same modules, `build\measure\variant.ps1`), the two
run in turns on the same session, two rounds; every run the session at every
fingerprint.

The first set:

- **Compiled code's accesses to memory that is not plain** find their
  instruction's step in a table of the last few thousand, as a COP2
  instruction's is found (`memoryFault`), and look it up in its block only
  when it is not there.
- **The EE's interpreter**: what an instruction is (`r5900::info`) inlined,
  and asked only where it decides something; what the report notes of a
  block (where it lies, the BIOS's place, the start compiled code lacks)
  worked out once for as long as the images in use are the same
  (`NoteBlock`, `NoteMissing`), not at every execution; the steps that
  are only carried out (`kPlain`, decided when the block is formed) taken
  straight to their instruction.
- **The IOP's interpreter**: each instruction decoded once, when its block
  is formed, kept after the block's words (`OpsOf`), where it was decoded at
  every execution.

| Run | Before | After |
|---|---|---|
| Agent Under Fire | 32.15, 32.00 s | 30.65, 31.09 s |
| Gran Turismo 3 | 58.69, 58.68 s | 57.28, 58.28 s |
| Killzone | 48.01, 48.46 s | 47.65, 48.03 s |
| Jak and Daxter | 71.08, 70.60 s | 71.19, 70.76 s |
| Gran Turismo 3's first session | 109.04, 108.51 s | 92.37, 91.98 s |
| Jak and Daxter's first session | 59.57, 60.02 s | 55.26, 54.99 s |

In Jak and Daxter, whose code has many VU0 instructions, the steps of
those and of the accesses took each other's places in the one table; the
second set gives the accesses a table of their own.

The second set: that table; and in the EE's interpreter the plain steps
carried out in the loop over a block's steps, `ExecuteOwn` inlined there (a
call less for each instruction).

| Run | First set | Second set |
|---|---|---|
| Agent Under Fire | 30.96, 31.06 s | 30.71, 31.12 s |
| Gran Turismo 3 | 57.35, 57.30 s | 57.26, 56.98 s |
| Killzone | 47.80, 47.75 s | 47.83, 47.96 s |
| Jak and Daxter | 70.18, 71.23 s | 70.45, 71.71 s |
| Gran Turismo 3's first session | 92.40, 92.36 s | 85.42, 85.78 s |
| Jak and Daxter's first session | 55.17, 54.78 s | 53.83, 53.28 s |

Gran Turismo 3's first session now takes 85.6 s, where it took 108.8 s (21%
less), Jak and Daxter's 53.6 s, where 59.8 s (10% less). The compiled games
gained 1 to 4% (Agent Under Fire most, the loop that waits on a GS register):
less than the profiles had put in `memoryFault` and the lookups under it,
which was not looked into further.

The second set also changed what modules are compiled with: the flags of
VU0's instructions computed inline (`WriteFlags`, where they were a call of
the runtime's, 1.2% of Jak and Daxter's run), and a block of a page that is
not write-protected compared with memory by compiled code itself
(`askAbout` reads the runtime's records, `checkedRecords`), with one call
where there were two. (The runtime still has both functions, for modules
compiled before.) Timed with the folders' modules compiled again from the
same captures (`build\measure\kit2`), against the same runtime on the
modules before (two rounds each):

| Run | Modules before | Modules after |
|---|---|---|
| Agent Under Fire | 30.81, 31.19 s | 30.69, 31.05 s |
| Gran Turismo 3 | 57.23, 57.66 s | 57.45, 57.11 s |
| Killzone | 47.80, 48.22 s | 47.75, 48.08 s |
| Jak and Daxter | 71.15, 71.59 s | 70.78, 71.71 s |

No difference that shows: the flags' work is now on the lines of the VU0
instructions in the profile (21% of the game's compiled code, from 17%).

The third set, in the EE's interpreter: a load or store that may fault
(`kFastmem`) among the plain steps, its memory looked at in the loop
(`PlainFastmem`), where it went through `RunRecStep`; the branch that ends a
block (`RunRecBranch`) inlined; the record's `Find` and `Physical` inlined
(in `rec_blocks.h`), where each was a call for every block. And the host
writes, when asked, the compiled functions whose code a run ran
(`-functions-ran`, `game.ps1 -FunctionsRan`), to place a module's functions
by. Every test passing in both trees (535, 534):

| Run | Second set | Third set |
|---|---|---|
| Gran Turismo 3's first session | 84.90, 85.12 s | 77.27, 77.71 s |
| Jak and Daxter's first session | 54.00, 54.37 s | 52.30, 52.66 s |

Gran Turismo 3's first session takes 77.5 s now, where it took 108.8 s (29%
less); Jak and Daxter's 52.5 s, where it took 59.8 s (12% less). Where the
first takes its time now: the EE's interpreter about 51%, the loop over a
block's steps (`RunRecSteps`) 37% of it all, with the instructions carried
out in it; the VUs' 20%; the IOP's 9%.

The third set also changed what modules are compiled with: the parallel
instructions that only move lanes about (`PEXTLH`, `PCPYLD`, `PAND`,
`PMFHI`, ...) and `PMULTH`, `PMADDH` and `PMSUBH` written with SSE on a
register's sixteen bytes at once (`ops_mmi.h`), where compilers had made
their loops into partial loads of registers just stored whole, and the
other way round. Jak and Daxter's folder compiled again with it
(`build\measure\kit3`), against the folder before (`kit2`), and the
folder before run by the new runtime (`kit2\games\jak-rt3`), to tell the
two apart:

| Jak and Daxter, two rounds each, in turns | Before | After |
|---|---|---|
| Modules and runtime | 71.10, 71.30 s | 69.01, 69.81 s |
| Modules, the runtime after both times | 70.32, 71.13 s | 68.67, 69.55 s |

The modules gave most of it, 2.3%.

### Two ways of compiling the same code (2026-11-20)

Each timed on Jak and Daxter's session, two rounds, the folder's modules
compiled again from the same captures (`build\measure\flags.ps1`,
`relink.ps1`):

- **For this computer's processor** (`-march=native`, with
  `-ffp-contract=off` so that no multiplication and addition become one):
  231.51 and 231.91 s, against 69.76 and 69.35 s, 3.3 times as long, every
  run still the session at every fingerprint. Not looked into further (the
  processor's AVX instructions next to PCSX2's code, compiled without them,
  would be the first thing to look at). Not used.
- **A module's functions in the order a session ran them** (`lld-link
  /ORDER`), from the list the runtime writes of the compiled functions a
  run ran (`ps2n-host -functions-ran`, `game.ps1 -FunctionsRan`), taken from
  another of the maintainer's sessions than the one timed (the first 9,000
  frames of `20261118-120316`: 3,685 of the game's functions; the BIOS's 230
  are in a module of their own and were left out): 68.68 and 68.93 s,
  against 69.86 and 70.60 s, 2.0% less, every run the session at every
  fingerprint. A folder that did this would place its functions by its
  user's own sessions: a profile of their play (ADR 0043, decision 4).
  (Measured again on 2026-11-21, four rounds each on the same objects, it
  is about 0.4%: the two unordered rounds here were slower than every other
  round of the same folder, 68.7 to 69.8 s. "The order of a folder's
  functions, built (2026-11-21)", below.)

### Stores of sixteen bytes, tried and taken out (2026-11-20)

Jak and Daxter's hottest compiled function showed a QMTC2 writing VU0's
register in two stores of eight bytes and the next VU0 instruction reading
it whole, which waits until both stores have left the processor; the
parallel instructions read a register whole just after compiled code put
its bits 0 to 63 back in a store of eight. A fourth set wrote those in one
store of sixteen bytes (QMTC2, QMFC2, SQ, the registers put back before a
parallel instruction) and had the parallel instructions that read only half
of a register read that half alone. Every test passed in both trees (535,
534); Jak and Daxter's folder compiled with it (`build\measure\kit4`),
against the one before (`kit3`), three rounds:

| Run | Round 1 | Round 2 | Round 3 |
|---|---|---|---|
| Before (kit3) | 69.18 s | 69.57 s | 69.37 s |
| With the fourth set (kit4) | 69.70 s | 70.62 s | 69.77 s |

Its profile said why: the instructions that now read the upper half of a
register alone (`PEXTUB`, `PCPYUD`, `PEXTUH`, `PEXTUW`) took ten to twenty
times the samples they took before. On this processor a load of eight bytes
from the upper half of a store of sixteen waits for the store as well; the
lower half does not. Nothing else in the set gained (the VU0 instructions
took 2,491 samples where they took 2,506). Taken out whole.

### Profile-guided optimization from another of the maintainer's sessions (2026-11-20)

Jak and Daxter's four modules compiled to count what of their code runs
(clang's `-fprofile-instr-generate`, linked with LLVM's profile runtime; a
module is loaded without its C runtime's start, so the host has it write its
counts when the run is over, `WriteGameModuleProfiles` in `host/main.cpp`),
the first 9,000 frames of another of the maintainer's sessions run with
them (`20261118-120316`: 146.93 s, about 2.7 times as long as without the
counting), the counts merged (`llvm-profdata`), and the modules compiled
again with them (`-fprofile-instr-use`); timed against the same build
without the profile on the session timed throughout, three rounds
(`build\measure\batch7.ps1`):

| Run | Round 1 | Round 2 | Round 3 |
|---|---|---|---|
| Without the profile | 69.70 s | 70.62 s | 69.77 s |
| With it | 65.51 s | 64.13 s | 64.75 s |

7.5% less, every run the session at every fingerprint: Jak and Daxter at
1.11 times stock PCSX2's time (58.2 s), where the same build without the
profile was at 1.20. A session
played with the counting would take 2.7 times as long, which no one could
play; a folder would take its profile another way (sampled while the game
plays, as `ps2n-host -profile` samples), and whether a folder uses its
user's own play for this is the maintainer's to decide (ADR 0043, decision
4).

### The BIOS's kernel compiled for a game's first session (2026-11-20)

A game's folder compiles the BIOS's code from the dump as far as the
analysis finds it, and what its own sessions met of it (its
`captures\bios-capture.toml`): a new game's first session meets much of the
kernel's code only by running it, interpreted (Gran Turismo 3's interpreted
1.27 billion of the kernel's instructions). The wizard now begins a new
game's captures with the BIOS's captures of the other games' folders in the
same games folder whose BIOS is the same image, byte for byte
(`BiosCapturesBeside` in `wizard/pipeline.cpp`): addresses in the BIOS,
which stay on the computer, as everything made from a BIOS does (ADR 0007).
A game's own recompile does not take them again, so that a session of one
game never has another compile before it plays. Of the 646 block starts in
the BIOS that Gran Turismo 3's own sessions met, the other four games'
folders had 600; of Jak and Daxter's 519, 515.

The two first sessions run again from folders made from the disc alone
(`build\measure\kit4`), without and with the other games' capture
(`make-game.ps1 -Captures`, given that capture alone):

| First session | Without | With |
|---|---|---|
| Gran Turismo 3 | 77.99, 77.70 s | 73.57, 73.17, 73.17 s |
| Jak and Daxter | 54.67, 54.96 s | 55.01, 54.80 s |

(A first round of Gran Turismo 3's without it was stopped at 19 s by the
batch before, whose last check stops any runtime still running; another
was run in its place.)

Gran Turismo 3's first session takes 6% less (27.43% of the EE's cycles
interpreted, where 31.84%); Jak and Daxter's, which met little of the
kernel, the same. (kit4's runtime had the fourth set in its interpreter,
which made Jak and Daxter's first session take 54.8 s, where the third set's
took 52.5 s.)

### Where the step stands (2026-11-20)

Compiled games, in the configuration users get (a folder's modules, no
profile), against stock PCSX2's recompilers on the same session:

| Game | Before the step | Now | With a profile of another session |
|---|---:|---:|---:|
| Jak and Daxter | 1.24 | 1.19 | 1.11 |
| Gran Turismo 3 | 1.16 | 1.13 | (not measured) |
| Agent Under Fire | 1.16 | 1.12 | (not measured) |
| Killzone | 1.07 | 1.06 | (not measured) |

(Now: Jak and Daxter from kit3's three rounds, 69.4 s; the others from the
second set, `kit2`, not timed again since the third.)

What is left between compiled code and PCSX2's recompilers, by the
profiles: the game's EE code (Jak and Daxter 15.4 s against 8.6 s; its VU0
instructions each ask the runtime's record of their block what to do,
`cop2Info`, where PCSX2's recompiler knows it when it compiles), the IOP's
compiled code (1.4 to 1.7 times the time of PCSX2's in every game, about 2
s of each session), the VU provider's work around each micro program
(about 1.7 s of Jak and Daxter's), and a profile, which these modules lack
(7.5% of Jak and Daxter's time); the placing of their functions gives
little (about 0.4%, measured on 2026-11-21).

First sessions: Gran Turismo 3's 77.5 s where 108.8 s (29% less), and 6%
less again where other games' folders have met the BIOS's kernel; Jak and
Daxter's 52.5 s where 59.8 s (12% less). Stock PCSX2 runs them in 21.6 s
and 14.0 s, compiling what it meets at once: no build of PS2Native's
compiles PS2 code while a game plays (ADR 0003), and PS2Native's
interpreters are 2.2 times as fast as PCSX2's.

### The maintainer's answer (2026-11-20)

Asked whether a game's folder should learn from its user's own play to
compile its code better, with the session's recommendation (the order of
its functions first, then a profile sampled while the game plays, built and
measured before it ships), the maintainer answered "1. Yes."
([ADR 0044](adr/0044-a-games-folder-learns-from-its-users-own-play.md)),
and "2. Commit and push." to committing what the step had done so far.

### The order of a folder's functions, built (2026-11-21)

ADR 0044's first part, through a game's folder's own path:

- **A session writes what ran.** A session in a game's folder (`ps2n-host
  -sessions`) writes, beside what it had to interpret, the compiled
  functions whose code ran, in the order they first did
  (`sessions\<time>\functions-ran.txt`, as `-functions-ran` writes it).
- **The folder's compile places them.** The compile after a session and
  before a start (`ps2n-remake`, and the wizard's, `wizard/pipeline.cpp`)
  adds each session's list to the folder's (`captures\functions-ran.txt`),
  every function once, in the order they first ran, and links the game's
  module and the BIOS's with their functions in that order: `lld-link
  /ORDER` on Windows (a name a module does not define passed over,
  `/ignore:4037`), `ld.lld --symbol-ordering-file` on Linux, where a
  module's functions are now compiled each in a section of its own
  (`-ffunction-sections`; clang-cl's `/O2` does it on Windows). The list is
  part of what tells a compile whether anything is new: a session that ran
  functions no session had run has the modules linked again, its objects as
  they were (only where a folder has a list, so that one without is as it
  was).
- **`make-game.ps1` the same:** a `functions-ran.txt` among `-Captures` or
  in a session of the folder goes into the folder's list, and the game's and
  the BIOS's modules are linked with it.

Every test passes in both trees on Windows (535, 534) and on Linux under
WSL 2 (534, 534).

What it gives, measured on Jak and Daxter's session, the folder made with
`make-game.ps1` from its captures and the list another session's first
9,000 frames ran (`build\measure\kit6\games\jak-o`, its functions read back
from its symbols in the list's order: 1,999 of the first 2,000 one after
another), against the same objects linked again without the list
(`jak-u`), so that the two differ in where their functions are and in
nothing else; four rounds each, which went first alternating:

| Run | Round 1 | Round 2 | Round 3 | Round 4 | Mean |
|---|---|---|---|---|---|
| Without the order | 69.20 s | 69.38 s | 69.50 s | 69.32 s | 69.35 s |
| In the order sessions ran them | 69.21 s | 69.22 s | 68.90 s | 68.85 s | 69.05 s |

About 0.4% less, every run the session at every fingerprint: much less
than the 2.0% of the link by hand, whose two rounds without the order were
slower than every other round of that folder. Small, as the profile's 7.5%
is not: what a profile gives is mostly not where the functions are.

Through the folder's own path: a session of 900 frames played from a
folder's launcher (`kit6\games\jak`, on a desktop of its own, muted) wrote
the 2,261 compiled functions it ran; its `ps2n-remake` then added them to the
folder's list, compiled the 17 files the session's new code changed, and
linked the game's and the BIOS's modules "in the order the sessions ran
them". On Linux the same (`build/kit-linux-adr44`, no window: the wizard
and `ps2n-remake` on Qt's offscreen platform, the sessions runs without a
window): Silent Hill 3 made with the wizard, a run's 1,639 functions added
to the folder's list, the modules linked with it, the game's module opening
with the list's functions in the list's order (1,489 of 1,490), and a run
on them as the launcher puts them in place.

Found on the way: on Linux, a game's folder's copy of the toolchain did not
keep its files' times (a copy there does not; on Windows it does), so the
folder's first recompile after a session took the wizard's objects for
another toolchain's and compiled them all again (Silent Hill 3: 77 files,
124 s). The copy now keeps them (`wizard/package.cpp`): made again, the
folder's first recompile after a session compiled 0 of the 77 files and
linked the modules in the sessions' order, in 8 s. Every test passes on
Windows with it (535 in the module tree, which builds the wizard).

### A profile sampled while the game plays, tried (2026-11-21)

ADR 0044's second part, measured before anything goes into a folder. The
runtime writes the samples its profiler takes (about a thousand a second)
as a sampled profile in LLVM's text format (`ps2n-host -sample-profile`,
`game.ps1 -SampleProfile`; `host/profile.cpp`, `WriteSampleProfile`): for
each generated function of the four modules, by the name the compiler gives
it, the samples on each of its lines, counted from the line that declares
it, for clang's `-fprofile-sample-use`. Jak and Daxter's folder made with
line tables (`build\measure\kit7\games\jak`), the first 9,000 frames of
another of the maintainer's sessions run on it with the sampling (56.33 s:
the sampling costs nothing that shows, where the counting took 146.93 s),
3,061 functions and 19,047 samples in the profile; the folder made again
with it (`jak-sp`), the two timed on the session timed throughout, four
rounds each, which went first alternating:

| Run | Round 1 | Round 2 | Round 3 | Round 4 | Mean |
|---|---|---|---|---|---|
| Without the profile | 69.29 s | 69.22 s | 68.42 s | 69.73 s | 69.17 s |
| With the sampled profile | 69.02 s | 69.03 s | 68.91 s | 69.20 s | 69.04 s |

0.2%, within the noise, where the counted profile gave 7.5%. Clang says why
(`-mllvm -sample-profile-check-record-coverage=100` on the file that holds
the hottest function): it could place 216 of the profile's 846 records for
that file's functions (19 of 145 for `fn_00721F48`), and the same profile
moved a line either way does no better (300 and 259): not an offset, but
lines it cannot place. My reading, not measured further: clang keys a
sampled profile by line and by discriminator, the number that tells apart
the blocks on one line, and the line tables of Windows' debugging format
(CodeView) have no discriminators, while a generated line is mostly a macro
of several blocks. More samples would not change that.

What does give the counted profile's 7.5% without making play slower:
counting not while the game plays but after, on a run again of the
session the folder has written down (deterministic: the session at every
fingerprint), with modules compiled to count, and compiling the folder
again with the counts. The 7.5% came from 9,000 frames of another session:
a few minutes of a session counted once would do. Not built: it is not
what ADR 0044 named, and is put to the maintainer, with its cost (on the
development computer, for Jak and Daxter, the folders made with
`make-game.ps1`: the folder compiled to count, 98 s; the run again, 147 s
for 9,000 frames, two and a half minutes of play; the folder compiled with
the counts, 63 s; longer on a slower computer), and what it adds to a
game's folder: LLVM's `llvm-profdata` (5.9 MB on Windows) and its profile
runtime (0.15 MB).

### The maintainer's answer (2026-11-21)

Asked whether a game's folder should take its profile by counting on a run
again of part of a session after play, instead of sampling while the game
plays, with the session's recommendation (once per game, after a session of
at least 3 minutes; never keeping the game from starting, Later putting it
off to the next session's end; measured on a second game before it goes into
a folder), the maintainer answered "1. Yes"
([ADR 0045](adr/0045-a-games-folder-counts-its-profile-on-a-run-again-of-a-session-after-play.md)),
and "2. Commit and push" to committing what had been done since ADR 0044.
Every test passes with it on Windows (535, 534) and on Linux under WSL 2
(534, 534).

### The counted profile on a second game, and further into the first (2026-11-21)

ADR 0045's measurement before anything goes into a folder, as a folder would
count: the first 3 minutes (10,800 frames) of one of the maintainer's
sessions run again with the modules compiled to count, the counts merged, the
modules compiled again with them, against the same captures compiled without;
in turns, which went first alternating, every run the session at every
fingerprint (`build\measure\batch15.ps1`, the runtime as committed in
`433eb77`):

| Game, the session counted, the session timed | Without | With the counts | Less |
|---|---|---|---|
| Gran Turismo 3, `20261118-102727`, `20261118-095532` (8,678 frames, Vulkan at the console's resolution, four rounds) | 23.61, 24.10, 23.69, 23.82 s | 22.79, 23.12, 23.00, 23.01 s | 3.5% |
| Jak and Daxter, `20261118-120316`, `20261119-110909` (8,357 frames, nothing drawn, four rounds) | 68.99, 69.71, 69.90, 68.67 s | 63.83, 64.37, 64.32, 63.67 s | 7.6% |
| Jak and Daxter, `20261118-120316`, the first 20,000 frames of `20261121-000955` (nothing drawn, three rounds) | 162.90, 163.45, 162.56 s | 151.58, 150.36, 151.56 s | 7.2% |

Gran Turismo 3 gains less (its replay draws as well: PCSX2's null renderer
stops at an assertion on its drawing; why it gains less was not looked into
further). The last row is a session of 2026-11-21, played two days after the
one counted and further into the game: a profile of 3 minutes near a game's
start serves its later play nearly as well. What counting cost (the folders
made with `make-game.ps1`, the compile's time with taking the executables
from the disc and translating them): Jak and Daxter compiled to count in
102 s, its 3 minutes run again in 187 s, compiled with the counts in 67 s;
Gran Turismo 3 in 32 s, 92 s and 24 s.

clang counts in two ways: in its front end (`-fprofile-instr-generate`, what
the 7.5% and the table above had), or where LLVM's optimizer has the code
(`-fprofile-generate`, the IR level), which counts after the first inlining
and counts the targets of calls through a pointer and the sizes of copies
too. The second, on the same 3 minutes of Jak and Daxter, against the first
and against none, three rounds each, in turns, every run the session at
every fingerprint (`build\measure\batch16.ps1`):

| Jak and Daxter, `20261119-110909` | Rounds | Mean | Less |
|---|---|---|---|
| No profile | 69.09, 68.40, 67.42 s | 68.30 s | |
| Counted in the front end | 63.43, 64.09, 63.61 s | 63.71 s | 6.7% |
| Counted at the IR level | 62.39, 62.52, 62.82 s | 62.58 s | 8.4% |

And it counts at less cost: the 3 minutes run again in 83 s where 187 s, the
modules compiled to count in 78 s where 102 s. A folder counts at the IR
level. Its counts of the targets of calls through a pointer are written with
the rest only by the profile runtime's own writer (its buffer leaves them
out, and llvm-profdata then takes the profile for one cut short): a module
made to count hands the host its counts through that writer
(`runtime/module_counts.cpp`), which defines what the profile runtime asks of
a C runtime on Windows, where a module has none (the C runtime's warnings
and its environment empty, memory from an arena of the module's own).

### A game's folder compiles its game for how it is played, built (2026-11-21)

ADR 0045 in a game's folder:

- **When.** After a session, once the folder's compile has compiled what the
  sessions met (ADR 0040), its `ps2n-remake` goes on, in the same window,
  when the folder has no counts yet and has a session that lasted at least
  3 minutes (10,800 frames; the newest such one is counted), or has counts it
  has not compiled with yet. Never before the game starts.
- **The modules made to count.** The game's four modules compiled from the
  C++ the last compile left (`compile_only`), with clang's `-fprofile-generate`,
  into objects of their own (`work\count\objects`), each linked with LLVM's
  profile runtime and `runtime/module_counts.cpp` (`work\count\modules`).
- **The run again.** The folder's own runtime with the folder's own options
  but a window's, on copies of what the session began with (its memory cards,
  the console's NVRAM, the BIOS's images it had, the game's settings and patch
  file: `work\count\run`), the modules made to count loaded in place of the
  folder's (`ps2n-host -modules`), what they counted written when the run is
  over (`-module-counts`), its first 10,800 frames, at the console's
  resolution, on Vulkan where the folder's options name no renderer (a run
  that draws nothing is not safe for every game), how far it has got said
  every 60 frames (`-progress`) for the window's bar.
- **The counts.** The four modules' raw profiles merged by the toolchain's
  `llvm-profdata`, the game's modules compiled again with them
  (`-fprofile-use`, into `work\objects-profiled`) and linked into
  `work\next-<time>`, which the launcher puts in place at the next start; the
  objects are then the folder's own, and the counts are kept with its
  captures (`captures\profile.profdata`), which every later compile takes
  (the objects' stamp, `work\objects\toolchain.txt`, says with which counts
  they were compiled). Code a later session meets, or changes, is compiled
  without counts, as clang does when the counts do not know a function.
- **Later, a game started, a failure.** Later puts the rest off to the end of
  another session, what was done kept. The game started meanwhile has its
  `ps2n-remake --before-play` ask the round to stop (`work\stop-profile`),
  which it does at once: it never keeps the game from starting. When it
  fails, its window says why, the game plays as it was, and the folder does
  not try again (`work\count\failed.txt`).
- **What a folder carries for it.** LLVM's `llvm-profdata` (5.9 MB on
  Windows) and its profile runtime (0.15 MB), and
  `runtime/module_counts.cpp`, in the toolchain (`kit.ps1`, `kit.sh`).

Every test passes in both trees on Windows (535, 534). Through a folder's own
path (`build\measure\batch17.ps1`): Jak and Daxter made with `make-game.ps1`
from the maintainer's folder's captures, as users get it, a session of the
maintainer's that lasted 26,413 frames put into its sessions, then its own
`ps2n-remake` as its launcher starts it after a session: nothing new to
compile, then the round, 174 s on the development computer (compiled to
count, 132 files, 49 s; the 3 minutes run again, 84 s; the counts merged,
under a second; compiled with them, 40 s). Its modules put in place as the
launcher puts them, against the same folder made without, on the session
timed throughout, in turns, every run the session at every fingerprint:

| Jak and Daxter, `20261119-110909` | Rounds | Mean |
|---|---|---|
| Without counts | 69.21, 68.36, 68.09 s | 68.55 s |
| After the folder's own round | 63.00, 62.46, 63.65 s | 63.04 s, 8.0% less |

A compile after another session kept the objects compiled with the counts
(`work\compiled-from.txt` taken away, as when a session met new code: "Compiling
0 of 128 files, the others as they were", the modules linked again), and
started no round again; before the game started there was nothing to do
(`build\measure\batch19.ps1`). Gran Turismo 3 the same way
(`build\measure\batch18.ps1`), a session of the maintainer's that lasted
13,582 frames counted: the round 95 s (compiled to count, 22 s; the 3 minutes
run again, 52 s; compiled with the counts, 21 s), and on its other session
(Vulkan at the console's resolution, four rounds):

| Gran Turismo 3, `20261118-095532` | Rounds | Mean |
|---|---|---|
| Without counts | 23.34, 23.92, 23.94, 23.62 s | 23.71 s |
| After the folder's own round | 22.80, 22.83, 22.91, 22.90 s | 22.86 s, 3.6% less |

On Linux under WSL 2 every test passes in both trees (534, 534), and the
same path runs (a Linux folder of its own, `build/kit-linux-adr45`, no
window: the wizard and `ps2n-remake` on Qt's offscreen platform, half the
processors): Jak and Daxter made with the Linux wizard from its disc image,
the same session of the maintainer's put into its sessions, then its own
`ps2n-remake`: what the session met compiled, then the round, 336 s
(compiled to count, 20 s; the 3 minutes run again, 300 s, on WSL's Vulkan,
which is the processor's, with the BIOS's code a folder made from the disc
alone has not compiled yet interpreted; compiled with the counts, 16 s), the
modules linked with LLVM's profile runtime by `ld.lld` and the C library's
functions it asks for bound when the runtime loads them; the counts kept,
and a run on the modules compiled with them to its last frame. Not timed
there.

The maintainer's answer (2026-11-21): "1. Commit and push"; "2. All game
folders" (ADR 0045): the new programs go into every game folder of the
maintainer's on this computer, each compiling its game for how it is played
after its next session of 3 minutes or more.

Done the same afternoon (`build\measure\update-folders.ps1`, and inside WSL
the same by hand), as the wizard puts the programs into a folder it makes:
the kit made again (`build\kit`, and `build/PS2Native` inside WSL, their
games and patches kept), then in each game folder every file of the kit's
runtime but the wizard's, the launcher under the game's name and the kit's
toolchain; nothing else of a folder touched (sessions, memory cards, NVRAM,
settings, captures). Jak and Daxter, Killzone and Silent Hill 3 had their own
recompile already, and nothing new to compile. Gran Turismo 3 and the two
folders of Agent Under Fire were made before a game compiled what its
sessions met itself: they got `make.txt` too, naming the executables each had
compiled, and each then compiled its game whole with the current toolchain
before its next start (`ps2n-remake --before-play`: 128, 221 and 470 files),
and so has the speed step's changes as well. A run again of the start of one
of each folder's sessions with its new programs was the session at every
fingerprint compared, in all six, and in the folder inside WSL. (`SLES_505.39`,
a folder of P4.4's checks with no launcher and no settings, was left as it
was.)

## Compiled games against PCSX2, as users get them (ADR 0046)

At the maintainer's word on 2026-11-21 ("Speed: match PCSX2", asked what to
work on next): every game's sessions at or below stock PCSX2's time in the
configuration users get, a game's folder with the profile it counts itself
(ADR 0045). First measured so, then the costs the profiles show, one change at
a time, each kept only if it gains
([ADR 0046](adr/0046-compiled-games-at-least-as-fast-as-stock-pcsx2-as-users-get-them.md)).

### Where things stand (2026-11-21)

Each game's folder made with `make-game.ps1` from the maintainer's folder's
captures, in a kit of its own (`build\measure\kit9`), and counted as a folder
counts: a session of the maintainer's put into its sessions, then its own
`ps2n-remake`, as its launcher starts it after a session
(`build\measure\batch20.ps1`). Jak and Daxter was counted on
`20261118-120316`, Gran Turismo 3 on `20261118-102727`, Agent Under Fire on
`20261117-103006`, one of the maintainer's four sessions in the development
tree (82,844 frames; recorded before a session kept the game's settings and
patch file, its first 3 minutes were run again in the folder all the same,
the session at every fingerprint). Killzone and Silent Hill 3 have no session
of 3 minutes, and were not counted. Each was then timed against stock PCSX2
(the same runtime, `stock-jit`) on a session other than the one counted,
three rounds in turns, every run the session at every fingerprint:

| Game, the session timed | Stock PCSX2 | Compiled, as users get it | Ratio |
|---|---|---|---:|
| Jak and Daxter, `20261119-110909` (nothing drawn) | 56.63, 56.76, 56.24 s | 62.49, 63.02, 62.64 s | 1.11 |
| Gran Turismo 3, `20261118-095532` | 21.65, 21.28, 21.33 s | 22.81, 22.72, 22.85 s | 1.06 |
| Agent Under Fire, `20261117-185759` | 27.34, 27.44, 27.31 s | 29.71, 29.78, 29.57 s | 1.09 |
| Killzone, `20261117-221825` (not counted) | 44.36, 44.27, 44.58 s | 47.08, 47.15, 46.98 s | 1.06 |
| Silent Hill 3, its first 3,000 frames from boot (not counted) | 3.07, 3.16, 3.15 s | 3.92, 3.92, 3.91 s | 1.25 |

(Silent Hill 3's start-up interprets what none of its sessions, of a few
seconds each, has met.)

Where the difference is, by a profiled round of each (the compiled one from a
copy of the folder compiled with line tables and the same counts), in
seconds of the CPU thread, compiled against stock PCSX2:

| | Jak and Daxter | Gran Turismo 3 | Agent Under Fire | Killzone |
|---|---|---|---|---|
| The game's EE code | 11.7, 8.6 | 4.7, 4.3 | 12.3, 10.9 | 18.6, 16.0 |
| The IOP's code, its blocks found, and PCSX2's functions for its stores | 4.0, 3.5 | 2.9, 2.4 | 1.9, 1.8 | 4.9, 3.8 |
| Micro programs found, entered and left | 3.6, 2.2 | under 0.2 | under 0.2 | 2.4, 2.4 |
| Accesses to devices' registers, compiled (`memoryFault`, `FindStep`, `slowRead`) | 0.7 | 0.5 | 1.3 | 0.3 |

- **The counts** took Jak and Daxter's EE code from 15.4 s (2026-11-20, kit3,
  without them) to 11.7 s. With them clang puts the hottest functions inside
  those that call or jump to them, and the profile names the line of the
  call or jump for what it put there: the kinds of generated line say less
  than they did without counts.
- **Jak and Daxter's VU0 instructions and COP2 transfers** still ask the
  runtime what their block does at every execution (1,279 samples, 2.0 s, on
  those lines).
- **The IOP**: with PCSX2's functions for its stores counted on its side
  (compiled IOP code makes them itself), compiled IOP code takes 0.5 s more in
  Jak and Daxter and Gran Turismo 3, 0.1 s in Agent Under Fire, 1.2 s in
  Killzone.
- **Micro programs**: entering and leaving them costs Jak and Daxter 1.4 s
  more than microVU (its VU0 runs a short program at a time); in Killzone the
  two are even.

The changes, in the order these give: COP2 instructions' information decided
when the code is generated (Jak and Daxter); accesses to devices (Agent Under
Fire, Gran Turismo 3, Jak and Daxter); micro programs entered and left (Jak
and Daxter); the IOP's blocks (Killzone, Jak and Daxter, Gran Turismo 3); the
EE's block starts and ends (Agent Under Fire, Killzone).

### What PCSX2's recompiler decides of a COP2 instruction, decided when the code is generated (2026-11-21)

What PCSX2's recompiler decides of a COP2 instruction from the rest of its
block (whether VU0 is brought up to date first, COP2MicroFinishPass; whether
its flags reach VU0's registers, COP2FlagHackPass; whether the cycles so far
are added first) compiled code asked the runtime at every execution
(`cop2Info`: a table of 4,096 places, emptied whenever any block was formed or
thrown away). It depends on the block's range, its start and where the scan
for its end stopped, which the runtime only knows when it forms the block;
but the recompiler knows where a block of compiled code can begin and end
(its leaders), and can work out what every such range decides:

- **One copy of the rules.** The two passes, what follows from them for an
  instruction, and the scan for a block's end are in `core/include/ps2n/rec_cop2.h`,
  which the runtime forms its blocks with (`runtime/rec_blocks.cpp`) and the
  recompiler decides with.
- **Decided where every range agrees.** `ps2n-recomp` goes through every
  range a block of compiled code can have (from each leader, to where the
  scan stops by itself or to a leader before that where a block may exist
  already) and, where all the ranges an instruction is in decide the same,
  writes that into its code (`PS2N_VU0_DECIDED`, `PS2N_COP2_MOVE_DECIDED`): no
  lookup, and the compiler drops what does not apply. Elsewhere the
  instruction asks, as before.
- **Compared before compiled code runs a block.** The image lists what was
  decided (`ImageInfo::cop2`); before compiled code runs a block, the runtime
  compares its own record of each such instruction in it with that
  (`CompiledCodeCanRun`), and where they differ the block is interpreted and
  the host says so after the run. So what was decided is right by
  construction, whatever ranges the recompiler did not foresee.
- **The settings the passes read.** PCSX2's vuFlagHack (on, which PS2Native
  fixes) and its GameDB's FullVU0SyncHack (three games of its GameDB, none of
  the five): the wizard looks the game up and writes `cop2-full-sync=on` in
  `make.txt` where the GameDB sets it, and the folder's compile tells the
  recompiler (`--cop2-full-sync`).
- What a module and the host share changed: `kGameModuleVersion` 3, the
  recompiler 0.11.0.

Every test passes in both trees (535, 534; two of the recompiler's unit tests
new: one block whose COP2 instructions are decided, two whose ranges disagree,
which ask). Measured with the same runtime on the same captures, each game made
twice without counts (`build\measure\batch21.ps1`, `build\measure\kit10`): with
the recompiler's deciding off (`--cop2-decide off`, every COP2 instruction
asking, as before) and on; in turns, which went first alternating, every run
the session at every fingerprint, no block refused:

| Game, the session timed | Decided | Asking | Asking | Decided | Less |
|---|---:|---:|---|---|---:|
| Jak and Daxter, `20261119-110909` | 11,317 | 158 | 68.21, 69.14, 68.60 s | 63.17, 62.73, 63.26 s | 8.2% |
| Gran Turismo 3, `20261118-095532` | 1,093 | 14 | 23.66, 23.57 s | 23.35, 23.70 s | (within the rounds) |
| Agent Under Fire, `20261117-185759` | 28,248 | 589 | 30.44, 30.43 s | 29.97, 29.82 s | 1.8% |
| Killzone, `20261117-221825` | 4,581 | 8 | 46.92, 47.08 s | 45.79, 46.69 s | 1.6% |

(The second and third columns count the COP2 instructions and transfers in
each game's generated code that were decided and that ask.) Kept.

With it, a folder's compile takes what it translates and compiles with into
account when it decides whether there is anything new (`work\compiled-from.txt`
now holds the toolchain's stamp as well): a folder whose programs are brought
up to date compiles itself whole before its next start, where before it kept
the modules of the recompiler it had, which a runtime of another module
version would not load.

### Accesses to devices' registers asking only where they may fault, tried and taken out (2026-11-21)

Every access of compiled code to memory that is not plain asks the runtime
about its step (`memoryFault`: 1.0 s of Agent Under Fire's run, which reads a
GS register in a loop), although after each step's first fault it changes
nothing. The runtime kept, for every word of RAM, how many steps of the blocks
not yet gone for good may still fault there, and the slow paths of loads and
stores asked only where that was not zero. Every test passed in both trees
(535, 534); the same modules run by the runtime before and after it
(`build\measure\batch22.ps1`, kit10's folders), three rounds in turns, every
run the session at every fingerprint:

| Game | Before | After |
|---|---|---|
| Agent Under Fire | 30.17, 29.88, 30.06 s | 30.05, 30.28, 30.00 s |
| Gran Turismo 3 | 23.63, 23.51, 23.70 s | 23.21, 23.42, 23.56 s |
| Jak and Daxter | 62.76, 62.60, 62.98 s | 62.58, 63.36, 62.58 s |
| Killzone | 46.66, 46.71, 46.69 s | 46.93, 46.55, 46.69 s |

Nothing that shows. A profile of Agent Under Fire after it has no samples in
`memoryFault`, and as many again in the read of the GS register around it
(`slowRead`, `gsRead64`, the address table): what the profile had put in
`memoryFault` was the read's own time, which PCSX2's code for the loop spends
too. Taken out whole.

### A micro program's run entered at less cost (2026-11-21)

The VU provider's work at the start of each run of a micro program (VU0 runs
short programs many times a frame in Jak and Daxter):

- **The settings a plan is made with** (the clamp mode, the game fixes, the
  flag hack) were read from PCSX2's settings at every run (`ReadSettings`,
  about twelve fields). They are read when the provider is reset, which the
  core does whenever such a setting changes, and when a block is compiled (for
  the self-test, which changes them between its programs itself).
- **The program and the block a run begins at** were searched for at every
  run (`SearchProg`, and the block manager's search for the pipeline's state).
  Where nothing was written into micro memory since the last search for the
  same start, address and state, the search can only find the same: the
  program found there last (microVU's "quick" reference, which only a write
  clears), and the first block of a list that is only added to whose state
  fits. That is kept (`Vu::StartMemo`) and taken, with what the search's quick
  path does besides (the current program); a state that needs an exact match
  is searched for as before.

Every test passes in both trees (535, 534: the self-test's 20,000 random
micro programs held to microVU, runs sliced over many calls among them). The
same modules run by the runtime before and after it
(`build\measure\batch23.ps1`, kit10's folders), in turns, every run the session
at every fingerprint:

| Game | Before | After |
|---|---|---|
| Jak and Daxter, six rounds | 63.55, 63.40, 64.90, 63.35, 63.69, 62.94 s | 62.27, 62.67, 62.51, 62.13, 62.73, 62.17 s |
| Killzone | 47.02, 46.89, 46.49 s | 46.47, 46.70, 46.47 s |
| Gran Turismo 3 | 23.49, 23.45, 23.36 s | 23.52, 23.46, 23.32 s |
| Agent Under Fire | 29.93, 29.90, 30.05 s | 29.81, 30.04, 29.87 s |

Jak and Daxter 1.5 to 2% less, every round after faster than every round
before; the others within their rounds. Kept.

### Where things stand with the two changes kept (2026-11-21)

As at the start, the folders made again in a kit of their own from the
current module tree (`build\measure\kit11`, `build\measure\batch24.ps1`), the
same sessions counted by each folder's own `ps2n-remake` (again: the code
changed), and timed against stock PCSX2 on the same sessions as before, three
rounds in turns, every run the session at every fingerprint:

| Game, the session timed | Stock PCSX2 | Compiled, as users get it | Ratio | At the start |
|---|---|---|---:|---:|
| Jak and Daxter, `20261119-110909` (nothing drawn) | 57.05, 56.40, 56.43 s | 59.89, 58.82, 58.63 s | 1.04 | 1.11 |
| Gran Turismo 3, `20261118-095532` | 21.44, 21.63, 21.50 s | 22.94, 22.90, 22.84 s | 1.06 | 1.06 |
| Agent Under Fire, `20261117-185759` | 27.45, 27.45, 27.28 s | 29.75, 29.55, 29.45 s | 1.08 | 1.09 |
| Killzone, `20261117-221825` (not counted) | 44.52, 44.82, 44.74 s | 46.94, 46.74, 46.57 s | 1.05 | 1.06 |
| Silent Hill 3, its first 3,000 frames from boot (not counted) | 3.05, 3.13, 3.15 s | 3.90, 3.91, 3.88 s | 1.25 | 1.25 |

By a profiled round of each, in seconds of the CPU thread, compiled against
stock PCSX2: the micro code now takes less than PCSX2's in all four (Jak and
Daxter 15.1 against 15.9); the game's EE code takes 1.2 s more in Jak and
Daxter (9.5, 8.3), 0.3 s in Gran Turismo 3, 1.4 s in Agent Under Fire and in
Killzone; the IOP's (with PCSX2's functions for its stores on its side) 0.55
s, 0.43 s, 0.12 s and 1.27 s; accesses to devices' registers 1.3 s of Agent
Under Fire's (its loop that reads a GS register).

### An IOP block's way out at less cost, tried and taken out (2026-11-21)

Compiled IOP blocks already go on to each other by themselves (a jump to the
next one's function); what each does more than PCSX2's linked blocks is small
and on every block. A way out checked the next block's own record (thrown
away or not) in the place of a count of the blocks thrown away anywhere,
which compiled code read through the import table; blocks thrown away were
kept until the whole record was (2,800 to 10,400 of them over a session); a
block's record was put in one line of the host's cache; and a branch that
does not go back to its own block's start was not asked whether it is a wait
loop. Every test passed in both trees (535, 534); each game made again without
counts (`build\measure\kit12`), against the changes kept so far on the same
captures (kit10's folders with the runtime of the change before), in turns,
every run the session at every fingerprint (`build\measure\batch25.ps1`):

| Game | Before | After |
|---|---|---|
| Jak and Daxter | 62.04, 62.55, 62.49 s | 61.97, 61.95, 62.68 s |
| Gran Turismo 3 | 23.20, 23.39, 23.49 s | 23.38, 23.65, 23.61 s |
| Agent Under Fire | 29.87, 30.01, 29.89 s | 29.87, 30.00, 30.23 s |
| Killzone | 46.31, 46.55, 46.67 s | 46.30, 46.72, 46.62 s |

Nothing that shows. With the counts, clang already makes the jump to a
block's most frequent next block a direct one (the IOP's idle loop jumps to
itself so); what is left of the IOP's time is spread over thousands of small
blocks. Taken out whole.

### What is left, and the maintainer's answers (2026-11-21)

Compiled games take 1.04 to 1.08 times stock PCSX2's time as users get them
(the table under "Where things stand with the two changes kept"); the goal,
no more than its time, is not reached. By the profiled rounds of that
measurement, what is left:

- **In the game's EE code,** 1.2 to 1.4 s more than PCSX2's in three games,
  spread over kinds of line that each take a fraction of a second: the
  128-bit instructions' lines 0.7 s of Jak and Daxter's run (467 samples);
  the starts and ends of blocks 3.8 s of Agent Under Fire's and 3.4 s of
  Killzone's, much of it in loops that wait, which PCSX2's code spends time
  in too.
- **In the IOP's code,** 0.1 to 1.3 s more, over thousands of small blocks.
- **In PS2Native's runtime and PCSX2's core,** the largest part of every
  run, which no change so far has been aimed at as a whole:

| The profiled round | Jak and Daxter | Gran Turismo 3 | Agent Under Fire | Killzone |
|---|---:|---:|---:|---:|
| The compiled run, the processor thread | 59.2 s | 23.1 s | 30.2 s | 47.5 s |
| PS2Native's runtime and PCSX2's core in it | 23.6 s, 39.8% | 11.6 s, 50.4% | 12.3 s, 40.8% | 16.0 s, 33.7% |
| PCSX2's core in the stock run | 23.3 s | 11.1 s | 11.0 s | 16.3 s |

The session put three decisions to the maintainer with the numbers,
recommending yes to the first two and, of what could come next, the runtime
itself built with a profile of play before the smaller changes (the 128-bit
registers kept whole, for Jak and Daxter; loops that wait let off their
blocks' checks at every turn, for Agent Under Fire and Killzone). The
maintainer's answers: "1. Yes", "2. Yes", "3. Ok"
([ADR 0046](adr/0046-compiled-games-at-least-as-fast-as-stock-pcsx2-as-users-get-them.md)):
committed and pushed; the new programs into the maintainer's game folders;
and the runtime built with a profile next, measured first, against stock
PCSX2 built without one.

The folders the same evening (`build\measure\update-folders.ps1`, as on
2026-11-21 for ADR 0045; inside WSL the same by hand). First tried on a copy
of the Jak and Daxter folder as it was, its old programs and modules
(`build\measure\update-trial.ps1`): given the new programs, its own
`ps2n-remake --before-play` compiled the game whole (the toolchain's stamp in
what it compiled from), and the start of a session run again with it was the
session at every fingerprint compared. Then the six folders: the kit made
again, each folder given the runtime, the launcher and the toolchain, and
each compiling its game whole before its next start:

| Folder | Files compiled | Time |
|---|---:|---:|
| Jak and Daxter | 128 | 53 s |
| Killzone | 138 | 114 s |
| Silent Hill 3 | 128 | 90 s |
| Gran Turismo 3 | 128 | 23 s |
| Agent Under Fire | 221 | 97 s |
| 007 - Agent Under Fire (every language's executable) | 470 | 351 s |

(The Linux folder inside WSL, Jak and Daxter: 128 files, ten at a time, 72 s.)
A run again of the start of one of each folder's sessions with its new
programs was the session at every fingerprint compared, in all six and inside
WSL. None of the folders has counted its profile yet: each does after its next
session of 3 minutes.

### The runtime itself: link-time optimization, and a profile of play (2026-11-21)

At the maintainer's "3. Ok": the runtime, `ps2n-host` (PS2Native's runtime
and PCSX2's core, 34% to 50% of a run's processor thread), built with a
profile of play, measured before anything of it goes into a release.

**What PCSX2's own releases are built with.** Looking at how PCSX2's build
takes such options showed something else first. PCSX2's releases are built
with link-time optimization: its Windows and Linux builds ask CMake for
`CMAKE_INTERPROCEDURAL_OPTIMIZATION`, its Visual Studio projects for whole
program optimization. `scripts\windows\build.ps1` has left that out since
Phase 2 ("minus the Qt interface and link-time optimization"), and
`scripts/linux/build.sh` after it. Every "stock PCSX2" timed so far is the
same runtime run with `-Config stock-jit`: PCSX2's core built without it. So
it was measured beside the profile.

**The trial** (`build\measure\rpgo.ps1`) changed nothing of the repository:
build trees of their own, configured as `build.ps1` configures the module
tree, with other options given to every file compiled, and only `ps2n-host`
built in them. The modules of compiled code are each game folder's own
(kit11's folders, with their counts).

- **Built to count** (`-fprofile-generate`, clang's IR level, linked with
  LLVM's profile runtime): 44 s; the runtime 24.7 MB.
- **The training:** seven runs with it, none of them a session that is timed,
  6 minutes in all, each run the session at every fingerprint compared:
  - the first 3 minutes (10,800 frames) of a session of Jak and Daxter
    (`20261118-120316`), of Gran Turismo 3 (`20261118-102727`) and of Agent
    Under Fire (`20261117-103006`), and Killzone's other session whole (9,300
    frames), from the folders with their counts;
  - Silent Hill 3's first 3,000 frames from boot;
  - two first sessions, from folders made from the disc alone, where the
    game's code is interpreted: Jak and Daxter's (2,564 frames, 31.83% of the
    EE's cycles interpreted) and 3,000 frames of Gran Turismo 3 (64.46%).
- **The counts merged** (`llvm-profdata merge`): 6.6 MB, 25,861 functions, of
  which 5,087 ran in a training run.
- **Built with them** (`-fprofile-use`): 40 s; the runtime 10.5 MB, where 11.3
  MB without.
- **Built with link-time optimization** and no profile (ThinLTO): 50 s; 13.1
  MB. With both: 60 s; 12.2 MB.

**Each alone** (the first set of turns). Every game's session timed in turns,
three rounds, the order turned round every second round, every run the session
at every fingerprint; stock PCSX2 is `stock-jit` on the runtime named, the
compiled game its kit11 folder's modules on it. Means, in seconds:

| Game, the session timed | Stock PCSX2, built as before | Stock PCSX2, link-time optimized | Compiled, the runtime as before | Compiled, link-time optimized | Compiled, built with the counts |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter, `20261119-110909` (nothing drawn) | 57.26 | 54.98 | 58.95 | 58.17 | 56.40 |
| Gran Turismo 3, `20261118-095532` | 21.39 | 20.78 | 22.80 | 22.09 | 21.63 |
| Agent Under Fire, `20261117-185759` | 27.24 | 26.61 | 29.57 | 28.92 | 27.74 |
| Killzone, `20261117-221825` (its folder not counted) | 44.48 | 43.81 | 46.72 | 46.06 | 44.69 |

(The rounds: Jak and Daxter 57.85, 57.84, 56.08; 55.37, 55.42, 54.15; 58.87,
59.14, 58.83; 58.27, 57.55, 58.70; 56.30, 56.24, 56.67. Gran Turismo 3 21.24,
21.50, 21.42; 20.57, 20.85, 20.91; 23.01, 22.65, 22.75; 22.22, 21.96, 22.08;
21.36, 21.89, 21.65. Agent Under Fire 27.21, 27.33, 27.17; 26.51, 26.76,
26.56; 29.51, 29.69, 29.51; 29.04, 28.92, 28.81; 27.69, 27.68, 27.84.
Killzone 44.08, 44.70, 44.65; 43.64, 43.98, 43.81; 46.72, 46.80, 46.65; 46.22,
45.95, 46.01; 44.78, 44.72, 44.56.)

- **Stock PCSX2 built as its releases are takes 1.5 to 4.0% less time** than
  the stock PCSX2 every comparison so far was made with (Jak and Daxter 4.0%,
  Gran Turismo 3 2.9%, Agent Under Fire 2.3%, Killzone 1.5%). Against it, the
  compiled games as users get them today take 1.07 (Jak and Daxter), 1.10
  (Gran Turismo 3), 1.11 (Agent Under Fire) and 1.07 (Killzone) times its
  time, where 1.03, 1.07, 1.09 and 1.05 against stock PCSX2 as built here.
- **Link-time optimization** takes 1.3 to 3.1% off the compiled games' time.
- **The counts** take 4.3 to 6.2% off it (Jak and Daxter 4.3%, Gran Turismo 3
  5.1%, Agent Under Fire 6.2%, Killzone 4.4%).

**Both together, and a game the profile never saw** (the second set of turns,
`build\measure\rpgo-chain2.ps1`). The runtime built with the counts and
link-time optimization (no function's counts failed to fit its code); and,
for each game, a runtime built with counts taken without that game's runs.
Three rounds in turns as before, means in seconds:

| Game | Stock PCSX2, link-time optimized | Compiled, counts | Compiled, counts and link-time optimization | Compiled, counts taken without this game |
|---|---:|---:|---:|---:|
| Jak and Daxter | 55.97 | 56.71 | 55.20 | 56.98 |
| Gran Turismo 3 | 21.04 | 21.78 | 20.72 | 21.68 |
| Agent Under Fire | 26.66 | 27.71 | 26.55 | 27.82 |
| Killzone | 43.70 | 44.89 | 44.14 | 45.20 |

(The rounds: Jak and Daxter 56.33, 55.40, 56.18; 57.33, 56.07, 56.72; 55.19,
55.59, 54.81; 57.54, 56.71, 56.69. Gran Turismo 3 21.06, 21.00, 21.07; 21.99,
21.90, 21.45; 20.51, 20.74, 20.90; 21.51, 21.74, 21.79. Agent Under Fire
26.67, 26.71, 26.59; 27.65, 27.56, 27.92; 26.39, 26.48, 26.79; 27.57, 28.02,
27.88. Killzone 43.71, 43.59, 43.80; 44.94, 44.93, 44.79; 43.98, 44.22, 44.22;
45.19, 45.36, 45.05.)

- **With both, compiled games take 0.99 (Jak and Daxter), 0.98 (Gran Turismo
  3), 1.00 (Agent Under Fire) and 1.01 (Killzone) times the time of stock
  PCSX2 built as its releases are.**
- **A game the profile never saw gets nearly all of it:** with counts taken
  without its runs a game takes from 0.5% less to 0.7% more time than with
  counts that had them.

**Code the training never ran.** Of the runtime's 25,861 functions 5,087 ran
in a training run. With the whole profile the compiler takes the other 20,774
for code that never runs, and compiles it for size: the other renderers,
PCSX2's code for processors without AVX2 (this computer has it), whatever a
game the training did not play would be first to use. `llvm-profdata merge
-sparse` leaves the functions no run ran out of the profile (1.4 MB), and the
compiler then takes them as it does without one. The third set of turns
(`build\measure\rpgo-chain3.ps1`): the runtime with link-time optimization and
the whole profile, with the sparse one, and with a sparse one taken without
the game's runs; three rounds in turns, means in seconds:

| Game | Stock PCSX2, link-time optimized | Compiled, the whole profile | Compiled, the sparse profile | Compiled, a sparse profile taken without this game |
|---|---:|---:|---:|---:|
| Jak and Daxter | 55.40 | 55.05 | 55.09 | 54.70 |
| Gran Turismo 3 | 20.91 | 20.95 | 20.95 | 20.71 |
| Agent Under Fire | 26.84 | 26.55 | 26.46 | 26.79 |
| Killzone | 43.88 | 44.14 | 43.98 | 43.84 |

(The rounds: Jak and Daxter 55.73, 54.74, 55.73; 55.19, 55.25, 54.70; 54.89,
55.39, 55.00; 54.13, 55.30, 54.68. Gran Turismo 3 20.88, 20.76, 21.09; 20.94,
20.93, 20.99; 20.59, 20.79, 21.47; 20.68, 20.59, 20.86. Agent Under Fire
26.93, 26.90, 26.70; 26.48, 26.84, 26.34; 26.21, 26.90, 26.27; 26.78, 26.87,
26.71. Killzone 44.00, 43.56, 44.08; 43.78, 44.22, 44.42; 43.78, 44.01, 44.16;
43.63, 44.08, 43.81.)

The sparse profile gives what the whole one gives, to within the rounds, and
one taken without a game's runs gives that game from 1.1% less to 1.2% more
time than one that had them (in the second set, from 0.5% less to 0.7% more).
**With
it and link-time optimization, compiled games take 0.99 (Jak and Daxter), 1.00
(Gran Turismo 3), 0.99 (Agent Under Fire) and 1.00 (Killzone) times the time
of stock PCSX2 built as its releases are**; in the second set, with the whole
profile, 0.99, 0.98, 1.00 and 1.01.

Two games drawn by PCSX2's software renderer, which no training run used,
compiled, two rounds in turns: Gran Turismo 3 22.16 s on the link-time
optimized runtime without a profile, 21.56 s with the whole profile, 21.61 s
with the sparse one; Killzone 69.00 s, 68.12 s and 68.16 s. Neither profile
costs anything there, and both still gain.

**A game's first session,** where its code is interpreted
(`build\measure\rpgo-first.ps1`): Gran Turismo 3's first session
(`20261118-095532`, 8,678 frames, 31.84% of the EE's cycles interpreted; no
training run ran it) from a folder made from the disc alone, two rounds in
turns, each the session at every fingerprint: 77.36 and 77.11 s on the runtime
as built today, 68.61 and 68.78 s with link-time optimization and the sparse
profile, 11.1% less (stock PCSX2, which compiles as it meets, took 21.6 s on
2026-11-20).

**Built into the build scripts,** off by default: `build.ps1 -RuntimeLto on`
and `-RuntimePgo generate|use -RuntimePgoData <file>` (`build.sh
--runtime-lto`, `--runtime-pgo`, `--runtime-pgo-data`; CMake's
`PS2N_RUNTIME_LTO`, `PS2N_RUNTIME_PGO` and `PS2N_RUNTIME_PGO_DATA`,
`cmake/ps2n-inject.cmake`). They are given to every target of the project
before PCSX2's own exist, and taken off again what is not the runtime where it
is declared (`ps2n_not_the_runtime`: the modules of compiled code, the
launcher, the wizard's and the tests' own programs). A tree built so has the
runtime the trial timed, to the byte's count (15,674,880 bytes with link-time
optimization and the sparse profile, where 11,337,216 today).

**Every test with such a runtime** (`build\measure\rt-check.ps1`): a build
tree of its own given everything the module tree was given, the runtime with
link-time optimization and the sparse profile, built whole in 171 s. 534 of
its 535 tests passed; `ps2autotests/same-as-stock/dma/vif/stcycl` failed, and
run again alone it failed three times in four, its two runs parting at sync
point 31,305.

**Why: a defect of PCSX2's, which link-time optimization moves.** Each of the
test's two runs made six times with its record of sync points written
(`build\measure\rt-stcycl.ps1`): on the new runtime the program runs one of
two ways (61,544 or 61,546 sync points), under stock PCSX2 as compiled; on the
runtime as built today it runs one way every time (61,532). What it prints
differs in its VIF0 cases with a CL of 251 and more, which PCSX2 is already
listed as getting wrong (`tests/ps2autotests-known-differences.cmake`), and
between the new runtime's two ways in eight of them (CL 253 to 255):

- An UNPACK with masks that would run past the end of a VU's memory is carried
  out by PCSX2's interpreted unpack routines (`dVifUnpack`,
  `pcsx2/x86/Vif_Dynarec.cpp`, falls back to them; VU0's memory is 4 KB, and
  with these CLs the writes wrap).
- Their masked write (`VifUnpackSSE_Simple::doMaskWrite`,
  `pcsx2/x86/Vif_UnpackSSE.cpp`) loads the address of `nVifMask` and counts the
  places of its three tables from `nVifMask[2]`: it takes the data mask and the
  write-protect mask from the 128 bytes before `nVifMask`, and the row and
  column values from the data mask's table. (PCSX2's arm64 routine counts from
  `nVifMask` itself. PCSX2's `master` had the same lines on 2026-11-21.)
- What those 128 bytes hold is the linker's to say (each runtime's debugging
  information, `build\measure\rt-neighbours.ps1`). Built as today, `nVifUpk`
  ends there: pointers to the unpack routines, whose low bits are the same on
  every run, so the program prints the same wrong values every time and two
  runs agree. With link-time optimization `nVif` ends there: pointers into the
  heap, whose low bits are not the same from run to run (the values printed
  differ by bit 4 of a data word let through).

So the comparison fails for what stock PCSX2 itself does, in a case PCSX2
gets wrong either way; nothing of PS2Native's is in it. The three comparisons
of two runs of that program (same-as-stock, lockstep, lockstep-no-stack) are
disabled where the runtime is built with link-time optimization, by name and
with this cause (`PS2AUTOTESTS_UNSTEADY_WITH_RUNTIME_LTO`,
`tests/same-as-stock-known-differences.cmake`), and CTest lists them as not
run: **532 of 532 pass, three not run.** Without link-time optimization they
run and pass as before.

**On Linux** (WSL 2, half the processors), the same options through
`build.sh`, in build trees of their own given what the Linux module tree was
given. Not timed there.

- The runtime built to count: 197 s, with its tree's modules.
- One session of the maintainer's Linux folder's game (Jak and Daxter,
  `20261119-225148`, 4,085 frames) run again with it and the folder's own
  modules (`ps2n-host -modules`), the session at every fingerprint, and on
  past its end to 10,800 frames; the counts merged sparse (4,171 functions).
  One game's one session, to see it work: a Linux release's profile needs the
  training runs made there, with each game's folder made on Linux.
- The whole tree built with link-time optimization and those counts: 219 s.
  The names the host exports PCSX2's symbols under (`--defsym`) hold under it.
- Every test: 531 of 531 pass, the same three not run (534).

**What it costs.** For a release, on the computer that has the games, for each
system: the runtime built to count (44 s on Windows), the training runs (seven,
6 minutes), the counts merged (under a second), the runtime built with them and
link-time optimization (about a minute; the whole module tree 171 s): about 8
minutes. The profile stays in the build tree (`build\pgo`): a build from the
repository alone can give the runtime link-time optimization (`-RuntimeLto
on`), not the profile.
The runtime is 4.3 MB larger (15.7 MB, where 11.3 MB). Three comparisons of one
console-recorded program are not run with it, for the defect of PCSX2's above.

With the options off, as by default, every test passes as before from the
same working tree: 535 and 534 on Windows, 534 and 534 on Linux under WSL 2.

### The maintainer's answers (2026-11-22)

The session put seven decisions to the maintainer with these numbers, with
its recommendation for each. Their answers: "1. Yes", "2. Yes", "3. Yes",
"4. Yes, write the text, I'll change it", "5. Yes", "6. Yes", "7. Ok do it"
([ADR 0047](adr/0047-the-runtime-built-as-pcsx2s-releases-are-and-with-a-profile-of-play.md)):

1. **Stock PCSX2 is timed built as its releases are** from now on, with
   link-time optimization and without a profile, and the website's chart is
   corrected to it: the compiled games in their folders at 1.07, 1.10, 1.11
   and 1.07 times its time with the runtime as built before (the first set of
   turns), and at 0.99, 1.00, 0.99 and 1.00 with the runtime built with
   link-time optimization and the sparse profile (the third).
2. **A release's runtime is built with link-time optimization and the profile
   of play,** on each system from training runs made there.
3. **The maintainer's game folders get that runtime,** nothing compiled again.
4. **The maintainer tells PCSX2 of the defect themselves.** The session wrote
   no text for it
   ([ADR 0010](adr/0010-pcsx2-fix-goes-upstream-through-the-maintainer.md)),
   and gave where the defect is, when it shows and how it is seen. They
   opened it the same day: PCSX2's issue 15223.
5. **Committed and pushed.**
6. **A folder counts its profile after a session of 3 minutes of the game's
   own time,** 9,000 frames at 50 frames a second, where it took 10,800 for
   every game.
7. **0.2 next,** with a way to bring the game folders of an earlier version up
   to date.

**The tree the folder is made from, built so** (the session's choice, ADR
0047): `build.ps1 -BuildDir build\windows-clang-module -RuntimeLto on
-RuntimePgo use -RuntimePgoData build\pgo\runtime-windows.profdata`, the
sparse profile of the measurement above, the whole tree compiled again in
86 s. Its runtime is the one timed, to the byte's count (15,674,880 bytes).
Every test in it: 532 of 532 pass, the three comparisons of `dma/vif/stcycl`
not run (190 s). The development tree with the compiled code in the host
stays as it was, and runs them.

**The maintainer's game folders given that runtime**
(`build\measure\runtime-into-folders.ps1`). The kit made again from the tree
built so. First on a copy of the Jak and Daxter folder: given the kit's
`ps2n-host.exe` and nothing else, its own `ps2n-remake --before-play` found
nothing to compile ("nothing new: the modules have all the sessions met", its
modules untouched), and 900 frames of one of its sessions run again were the
session at every one of 18 fingerprints compared. Then the six folders on
Windows, the same way: in each the runtime of 15,674,880 bytes in the place of
the one of 11,337,216, nothing compiled again (the modules those of
2026-11-21), and the start of one of its sessions run again the session at
every fingerprint compared (Silent Hill 3's sessions are of a few seconds: 90
frames, one fingerprint). The second Agent Under Fire folder interprets 1.01%
of the EE's cycles, the BIOS's program loader, as before (its one session is
older than the BIOS's captures in folders). A seventh folder there,
`SLES_505.39`, one of the session's own early checks with programs of its
time, was left as it is.

### Three minutes of the game's own time (2026-11-22)

The maintainer's "6. Yes". A folder counted its profile after a session of
10,800 frames, 3 minutes at 60 frames a second. A European game is shown at
50 unless a patch of it puts the console in its 60 mode: of the maintainer's,
Killzone and Agent Under Fire are shown at 50, for which 10,800 frames are
3.6 minutes, and Killzone's two sessions (9,300 frames, 3.1 minutes) never
counted; Gran Turismo 3 with its "60 FPS" patch, and Jak and Daxter with its
"NTSC Mode" patch enabled, are shown at 60.

- **The runtime writes a session's frames a second down** when the session
  ends (`host/session_record.cpp`): `frames-a-second 50` or `60` in the
  session's `input.txt`, what the console showed most of the session's frames
  at, by the video mode the game had it in (50 in its PAL modes, 60 in every
  other; the frames before the BIOS has set a mode are neither). A session run
  again reads the line and has no use for it.
- **A folder counts by it** (`wizard/remake_main.cpp`, `CountFrames`): a
  session of 180 times that many frames at least, its first 3 minutes run
  again, 9,000 frames at 50. A session written down before the runtime wrote
  the line is taken for one at 60, as before: the maintainer's own folders
  count after their next session of 3 minutes.

Tried: a session of 700 frames in a window of Gran Turismo 3, out of sight,
from a folder brought up to date (below), wrote `frames-a-second 60`, and ran
again as the session at every fingerprint. In the measurement folders of
2026-11-22 (below) the copies of the maintainer's sessions, written down
before the runtime wrote the line, were given it by hand, by what each count
run's EE cycles a frame say (5,897,588 at 50, 4,944,695 at 60): 50 for Jak
and Daxter's session (played before its "NTSC Mode" patch was enabled), Agent
Under Fire's and Killzone's, which counted on 9,000 frames, Killzone's folder
for the first time, on 9,000 of its session's 9,300; 60 for Gran Turismo 3's,
10,800 frames. (Gran Turismo 3's was first given 50, the session's mistake,
and its folder counted on 9,000 frames, 2.5 minutes: counted again and timed
again, below.)

### The runtime's profile made again, by the repository's own scripts (2026-11-22)

The maintainer's "2. Yes": what the trial of 2026-11-21 did by hand is
`scripts\windows\runtime-profile.ps1` (`scripts/linux/runtime-profile.sh`). It
builds the runtime to count in a tree of its own (`build\windows-clang-count`),
runs the training runs named in a file of the build tree
(`build\pgo\training.txt`: a run's name, the disc image, the game's folder
whose modules it runs, the session run again or none, how many frames), each
through `game.ps1` with the modules of the game's own folder (`game.ps1
-Modules`, `ps2n-host -modules`), and puts the counts together without the
functions no run ran. A run of a session that is not the session at every
fingerprint compared stops it.

**The training runs** are those of 2026-11-21 but one: the first 10,800 frames
of a session of Jak and Daxter (`20261118-120316`), of Gran Turismo 3
(`20261118-102727`) and of Agent Under Fire (`20261117-103006`); Killzone's
other session whole (9,300 frames); Silent Hill 3's first 3,000 frames from
boot; and, from folders made from the disc alone, where the game's code is
interpreted, 3,000 frames of each of those sessions of Jak and Daxter and of
Gran Turismo 3. (On 2026-11-21 the folder of Jak and Daxter made from the disc
alone ran the game's first session, which is timed below and so is no longer
trained on.) The folders are those of the measurement below, with their
counts.

**On Windows:** 604 s in all, the tree built whole to count and the seven
runs, each the session at every fingerprint compared; the profile 1,427,352
bytes, 5,093 functions (5,087 on 2026-11-21).

**A profile made again under the same name was not compiled with.** The module
tree, built with the profile of 2026-11-21 under
`build\pgo\runtime-windows.profdata`, did not link once the new one was
written there: nothing told the build that the file had changed, one file of
PCSX2's that is compiled at every configuration took the new profile, and the
linker refuses modules whose profile summaries differ ("linking module flags
'ProfileSummary': IDs have conflicting values"). The build now gives the
compiler a copy of the profile in the build tree named after what it holds
(`cmake/ps2n-inject.cmake`): another profile is another file to every compile
command, everything the runtime is built from is compiled again with it, and
CMake runs again when the profile changes. Built so, the whole module tree in
125 s; its runtime 15,617,024 bytes; every test: 532 of 532 pass, the three
comparisons of `dma/vif/stcycl` not run.

**On Linux** (WSL 2, half the processors). The training runs need each game's
folder made on Linux. Seven were made in a folder of the build tree of their
own (`build/kit-measure`), each by the Linux wizard as a user makes it
(`--auto`), without a window (Qt's offscreen platform): two from the disc
alone (Jak and Daxter 18 s, Gran Turismo 3 13 s), and five that found in
their captures folder what the maintainer's sessions of the game met on
Windows, which is PS2 code, the same on both systems (Jak and Daxter 75 s,
Gran Turismo 3 63 s, Killzone 147 s, Silent Hill 3 169 s, Agent Under Fire,
all nine of its executables, 810 s). The same seven runs, the sessions the
maintainer's own from their Windows folders, drawn by OpenGL: 1,053 s with the
tree built whole to count; **every session written down on Windows, run again
on Linux with modules compiled on Linux, is the session at every fingerprint
compared**; the profile 1,216,368 bytes, 4,750 functions. The module tree
built with it and link-time optimization in 110 s; every test: 531 of 531
pass, the same three not run, and 534 of 534 in the development tree. Nothing
was timed on Linux.

### As the release has it (2026-11-22)

Everything measured again as 0.2 has it (`build\measure\batch26.ps1`): the
runtime built with link-time optimization and the profile the repository's
script made from this tree; each game's folder (kit13) made from the
maintainer's captures and counted by its own `ps2n-remake` on a session other
than the one timed, the first 3 minutes of it (9,000 frames, Gran Turismo 3's
10,800), Killzone's too; two folders made from the disc alone, for first
sessions. Stock PCSX2 is `stock-jit` on the runtime
of a tree of its own built with link-time optimization and no profile
(`build\windows-clang-stock`: 234 s to build, 13,075,968 bytes). Jak and
Daxter with nothing drawn, the others on Vulkan at the console's resolution.
Three rounds in turns, the order turned round every second round, nothing
else running; every one of the 57 runs, and of the 12 of Gran Turismo 3's
second set, the session at every fingerprint written down. Means, in seconds:

| Game, the session timed | Stock PCSX2, built as released | Compiled, as 0.2 has it | Times stock PCSX2's time |
|---|---:|---:|---:|
| Jak and Daxter, `20261119-110909` (8,357 frames) | 55.74 | 54.75 | 0.98 |
| Gran Turismo 3, `20261118-095532` (8,678 frames) | 21.08 | 20.99 | 1.00 |
| Agent Under Fire, `20261117-185759` (9,000 frames) | 27.09 | 26.78 | 0.99 |
| Killzone, `20261117-221825` (9,300 frames) | 43.91 | 40.54 | 0.92 |

(The rounds: Jak and Daxter 56.03, 55.77, 55.43; 54.85, 54.55, 54.85. Gran
Turismo 3 21.08, 21.12, 21.03; 21.13, 21.02, 20.83. Agent Under Fire 26.81,
27.29, 27.17; 26.51, 26.88, 26.94. Killzone 43.55, 44.27, 43.90; 40.19, 40.67,
40.75.)

Gran Turismo 3's row is from a second set of turns
(`build\measure\batch26-gt3.ps1`), its folder counted again on 10,800 frames,
the session's first 3 minutes at 60 frames a second. In the first set, its
folder counted on 9,000 frames (above: "Three minutes of the game's own
time"), it took 20.92 s (20.74, 21.13, 20.89) against stock PCSX2's 20.81 s
(20.58, 20.96, 20.88), 1.01.

**Killzone's counts fit the session timed better than a user's would:** its
two sessions are two runs of one controller script, so the session it counted
on is nearly the play it is timed on. Without counts its folder takes 44.12 s
(44.14, 43.78, 44.45), 1.00 times stock PCSX2's time, as on 2026-11-21.

**What a folder's own counts give** with this runtime (the same folders
compiled again without their counts, in the same turns): Jak and Daxter 58.46
s without (58.45, 57.76, 59.17), 6.3% less with; Gran Turismo 3 21.48 s
(21.49, 21.46, 21.48, the second set), 2.3% less; Agent Under Fire 27.05 s
(27.15, 27.02, 26.99), 1.0% less; Killzone 8.1% less.

**A game's first session,** from a folder made from the disc alone, the game's
code interpreted (31.83% and 31.84% of the EE's cycles), no training run of
the runtime's profile having run either session:

| First session | Stock PCSX2, built as released | PS2Native 0.2 | On 2026-11-20 | Before the speed work |
|---|---:|---:|---:|---:|
| Jak and Daxter, `20261118-120020` (2,564 frames) | 13.09 | 44.83 | 52.5 | 59.8 |
| Gran Turismo 3, `20261118-095532` (8,678 frames) | 20.81 | 69.59 | 77.5 | 108.8 |

(The rounds: Jak and Daxter 12.90, 13.15, 13.21; 44.65, 45.35, 44.49. Gran
Turismo 3 20.62, 20.98, 20.83; 69.09, 69.73, 69.96.) Against 2026-11-20, Jak
and Daxter's first session takes 14.6% less time and Gran Turismo 3's 10.2%
less; against stock PCSX2, which compiles as it meets, 3.4 and 3.3 times its
time.

## 0.2: a game's folder brought up to date (ADR 0048)

The maintainer's "7. Ok do it" (ADR 0047): 0.2, with a way to bring the game
folders of an earlier version up to date. A game's folder has its own copy of
PS2Native's programs, so a game made with 0.1 would stay on 0.1's.

### What was built (2026-11-22)

- **The wizard's first step** has a line and a button, "Games made
  earlier...": the line says how many games of this PS2Native's own `games`
  folder have an earlier PS2Native's programs.
- **The window it opens** (`wizard/update_window.cpp`) lists those games, and
  those of any folder added (a game's folder, or one that holds games: an
  earlier PS2Native's folder, or its `games` folder), each with how its
  programs stand: up to date, made with an earlier PS2Native, or made with a
  later one. Those made earlier are ticked; "Bring up to date" does it.
- **Bringing a folder up to date** (`BringUpToDate`, `wizard/package.cpp`,
  which shares the copying with the making of a folder) gives it every file
  of the runtime a game's folder has, the launcher under the game's name and
  the toolchain in the place of its own, and writes `programs.txt`: the
  version, and a fingerprint of the files the programs were copied from.
  Nothing else of the folder is touched. It is refused while a program of the
  folder runs or its recompile compiles, and for a folder a later PS2Native
  made. Where PCSX2's GameDB plays the game with FullVU0SyncHack, `make.txt`
  gets the line a folder made before 2026-11-21 lacks.
- **The folder's own recompile** (`wizard/remake_main.cpp`) then finds
  everything left to compile before the game next starts, the toolchain being
  another, and its window says why: "Compiling <game> again with PS2Native
  0.2" (`work\brought-up-to-date.txt`, which the wizard leaves and the compile
  takes away).
- **For checks:** `ps2n-wizard --update <folder>` without a window, and
  `--updates <folder> --shots <folder> [--auto]` through the window.
- **The version** is 0.2 (`version.txt`).

### Tried on a folder made by 0.1 as released (2026-11-22)

`build\measure\update-from-01.ps1` and `update-more.ps1`, with the programs as
they are now in a folder of their own (kit14), everything out of sight.

- **A 0.1 folder.** 0.1 as released (the folder its download was made from)
  copied; its own wizard made Gran Turismo 3 from the maintainer's disc image
  (`--auto`, 12 s); the first session the maintainer played of the game
  (`20261118-095532`, 8,678 frames) put into the folder's sessions; and 0.1's
  own `ps2n-remake`, as after a session, compiled what the session met (54 of
  128 files, 22 s).
- **Brought up to date** by the new wizard without a window: 3.3 s. The
  runtime of 15,617,024 bytes in the place of 0.1's of 11,272,192, the
  toolchain of 331 files in the place of 328, `programs.txt` saying 0.2; its
  session and its captures as they were.
- **Its own `ps2n-remake --before-play`,** as its launcher runs it before the
  game starts: "the folder was brought up to date (PS2Native 0.2)", all 128
  files compiled, 30 s.
- **Its session run again whole:** the session at every one of 173
  fingerprints; nothing of the executable's code interpreted, no block of the
  IOP's or of the vector units'; 4.40% of the EE's cycles interpreted
  (1,891,555,820), the BIOS's kernel, to the cycle what the same folder
  interprets with 0.1's programs and the modules 0.1 compiled (the session is
  older than the BIOS's captures in folders, and a folder alone has no other
  game's beside it).
- **Through the window** (`--updates --auto`, a copy of the 0.1 folder as it
  was): listed as "Made with an earlier PS2Native.", ticked, brought up to
  date in 3.0 s, then "Brought up to date: it compiles its game again before
  it next starts."
- **A second time:** "Up to date.", and no file of the folder's root changed.
- **A folder whose runtime is in use:** refused ("is running (ps2n-host.exe):
  close it first."), nothing changed.
- **A session in its window** from a folder brought up to date (700 frames,
  muted, out of sight): written down with `frames-a-second 60`, and run again
  the session at every one of 14 fingerprints.

### A folder's counts after it was brought up to date (2026-11-22)

ADR 0046's point 6, put to the maintainer with this. A folder's counts are of
the code the recompiler made when it counted; where a later recompiler makes
other code for a function, the compiler drops that function's counts. Measured
with the counts the folders of 2026-11-21 took before that day's two changes
(`build\measure\kit9`: before the COP2 information was decided when the code
is generated), given to today's folders in the place of their own and each
compiled again whole by its own `ps2n-remake`; in the same turns as above,
means in seconds:

| Game | Its own counts | An earlier recompiler's counts | No counts |
|---|---:|---:|---:|
| Jak and Daxter | 54.75 | 56.54 | 58.46 |
| Gran Turismo 3 (the second set) | 20.99 | 21.04 | 21.48 |
| Agent Under Fire | 26.78 | 26.85 | 27.05 |

(The rounds with the earlier counts: Jak and Daxter 56.53, 56.60, 56.48; Gran
Turismo 3 21.12, 21.05, 20.96; Agent Under Fire 26.87, 26.77, 26.91.) Jak and
Daxter, whose hot functions are full of COP2 instructions, keeps about half of
what its counts give (3.3% more time than with its own); the other two keep
all of it, to within the rounds.

**Built so, for the maintainer to decide otherwise:** a folder brought up to
date with another toolchain is compiled with the counts it has, and counts
once more after a session (`work\count-again.txt`, which the wizard leaves
where the folder's toolchain changed and the folder has counts; its window
says "Once more, now that its folder was brought up to date"). A game an
earlier PS2Native could not count for is tried again. Tried on a copy of a
folder with its counts, given a toolchain of another time and brought up to
date: its `ps2n-remake` after a session compiled the game again, counted on
its session (the run the session at every fingerprint compared) and compiled
with the new counts, 111 s in all; after the next session it found nothing to
do.

### On Linux (2026-11-22)

Under WSL 2, half the processors, nothing shown (Qt's offscreen platform).

- **The Linux folder** made from the module tree, its runtime built as a
  release's (`scripts/linux/kit.sh`, which says so).
- **A 0.1 folder.** 0.1's Linux download unpacked; its own wizard made Gran
  Turismo 3 from the maintainer's disc image (19 s); the same session of the
  maintainer's put into its sessions; 0.1's own `ps2n-remake`, as after a
  session, compiled what it met (128 files, ten at a time, 34 s).
- **Brought up to date** by the new wizard without a window: 2.1 s;
  `programs.txt` saying 0.2, the toolchain of 336 files in the place of 333.
- **Its own `ps2n-remake --before-play`:** "the folder was brought up to date
  (PS2Native 0.2)", all 128 files compiled, 24 s.
- **Its session run again whole,** drawn by OpenGL: the session at every one
  of 173 fingerprints, in 47 s; no block of the IOP's or of the vector units'
  interpreted. (With nothing drawn the run of this game does not reach its
  end, on any PS2Native: PCSX2's null renderer stops at an assertion of its
  own, `GSState::IsCoverageAlphaSupported(): Not implemented`, some way in.
  Its first 900 frames, twice: the session at every fingerprint compared.)
- **A second time:** "Up to date.", the folder unchanged.

**The maintainer's game folders given the final runtime** (their "3. Yes").
On Windows, the six folders again, the same way as in the morning
(`build\measure\runtime-into-folders.ps1`, tried on a copy first): the
runtime built with the profile made again, 15,617,024 bytes, in the place of
the morning's; nothing compiled again; the start of a session of each run
again the session at every fingerprint compared. Their Windows PS2Native
folder (`build\kit`) made again from the same tree: its wizard is the one
with "Games made earlier...". On Linux, their PS2Native folder made again,
and their one game folder, Jak and Daxter: first a copy given the runtime
alone (its `ps2n-remake --before-play` found nothing to compile, 600 frames
of a session the session at every one of 12 fingerprints compared), then the
folder itself, the same. Their folders have the runtime of 0.2 and, of the
rest, the programs of 2026-11-21: they count by the game's own frame rate
once they are brought up to date, which is theirs to do or to ask for.

### Times on Linux, under WSL 2 (2026-11-22)

Nothing had been timed on Linux. Under WSL 2 Windows places the processors
where it will, and a run's time was not expected to repeat; it does, to
about 1% here. Jak and Daxter's session `20261119-110909` (8,357 frames) run
again with nothing drawn, the folder the one made on Linux for the training
runs, in turns, three rounds, every run the session at every fingerprint
written down; stock PCSX2 is `stock-jit` on the runtime of a tree built with
link-time optimization and no profile (`build/linux-clang-stock`, 209 s to
build). Means, in seconds:

| Jak and Daxter on Linux | Seconds | Times stock PCSX2's time |
|---|---:|---:|
| Stock PCSX2, built as released | 76.53 | 1.00 |
| Compiled, without counts, the runtime built without either (as 0.1's) | 94.05 | 1.23 |
| Compiled, without counts, the runtime as 0.2 has it | 85.57 | 1.12 |
| Compiled, with the folder's own counts, the runtime as 0.2 has it (a second set: stock PCSX2 75.85) | 79.38 | 1.05 |

(The rounds: 77.05, 76.76, 75.77; 94.22, 94.36, 93.58; 85.15, 85.65, 85.90;
and, the folder counted by its own `ps2n-remake` on 9,000 frames of the
maintainer's session `20261118-120316`, 406 s in all for the round, stock
PCSX2 76.71, 75.69, 75.15 and the compiled game 79.44, 79.47, 79.24.)

- **The runtime as 0.2 has it takes 9.0% off the compiled game's time on
  Linux,** and the folder's own counts 7.2% more.
- **On Linux the compiled game is not at PCSX2's time:** 1.05 times it as 0.2
  has it, where 0.98 on Windows for the same session. Without counts the two
  systems are further apart (1.12 on Linux with the runtime as 0.2 has it,
  1.05 on Windows). Why is not known yet: the compiled code is the same C++
  on both, compiled for another calling convention and into shared objects.
  One game, one session, inside WSL: it says where Linux stands, and that it
  is worth measuring on its own.

### The maintainer's answers, and the release (2026-11-22)

The session put five decisions to the maintainer with what this chapter and
the one before it measured, with its recommendation for each. Their answers:
"1. Yes", "2. Yes, prepare the release", "3. Yes", "4. Do all seven",
"5. After"
([ADR 0049](adr/0049-0-2-is-released-a-folder-brought-up-to-date-counts-once-more-linuxs-speed-after-it.md)):

1. **Committed and pushed.**
2. **0.2 is released from that commit:** both downloads made from it, and the
   release a draft on GitHub with its notes, for the maintainer to read and
   publish.
3. **A folder brought up to date with another toolchain counts its profile
   once more after a session,** as it was built.
4. **The session brings the maintainer's own game folders up to date,** the
   six on Windows and the one inside WSL, with the release's programs.
5. **Linux's speed after 0.2:** why a compiled game takes more than stock
   PCSX2's time there is looked for once the release is out.

Neither system's profile of play is made again for the release: the runtime's
source is as it was when each was made. Of `host`, `runtime`, `core` and
`cmake`, the one file newer than the profiles is `cmake/ps2n-inject.cmake`,
changed in how the build hands the profile to the compiler (a copy named
after what it holds), not in what the compiler is given.

### 0.2 made and published (2026-11-22)

From the commit `4b45373`, pushed (`build\measure\release-02.ps1`, and the
same steps inside WSL), the working tree as committed:

| | Windows | Linux, under WSL 2 |
|---|---|---|
| The module tree at the commit | built in 47 s, the runtime 15,617,024 bytes | nothing to build: only documents had changed since it was built, the runtime 42,344,672 bytes |
| Every test in it | 532 of 532 pass, the three comparisons of `dma/vif/stcycl` not run (189 s) | 531 of 531, the same three not run (133 s) |
| The folder for others | 487 files, 307,600,007 bytes | 592 files, 599,363,362 bytes |
| The download | `PS2Native-0.2-windows-x64.zip`, 115,248,300 bytes | `PS2Native-0.2-linux-x64.tar.xz`, 144,150,520 bytes |
| Its SHA-256 | `134e0d5fd1fc88b31eb07fd9199b59718fe0c6bc09177cc8841c82189286d7b9` | `fe7face23c112258d40b172e85573049652800b696488f80014bdfd317ebb0da` |

Both folders say their runtime is built with link-time optimization and with
a profile of play, and their licences name the commit.

**Each download unpacked elsewhere and tried,** with nothing but the system
on `PATH` (on Linux Qt's offscreen platform as well, so that nothing shows):
its runtime read the maintainer's `.chd` (`-disc-executables`: "boot
SLES_514.34"); its wizard made Jak and Daxter from its disc image with every
default (`--auto`: 17 s on Windows, 12 s on Linux, the disc's executable being
small and the game's code coming from its data); the wizard, asked to bring
that folder up to date, found it up to date; and the maintainer's session
`20261119-110909` run again whole from it was the session at every one of the
167 fingerprints written down, on both systems, 58.6% of the EE's cycles
interpreted, as in a game's first session (275 s on Windows, 285 s on Linux,
other work running beside both: a check, not a timing).

**The draft.** `gh release create v0.2 --draft --prerelease --target` the
commit, with both downloads and the notes; GitHub's sizes and SHA-256 of the
two files are those above.

**Published.** Asked whether they would publish it themselves, as they had
0.1, or have the session do it, and whether the website's move to 0.2 should
then be committed and pushed with this record, the maintainer answered
"1. Yes, publish" and "2. Yes do it". The session published the draft (`gh
release edit v0.2 --draft=false`): 0.2 is public since 2026-11-22 10:17 UTC,
a pre-release, the tag `v0.2` on `4b45373`, both files answering at their
addresses. The website's downloads, its roadmap and what it says of each
system then moved to 0.2 (`docs/index.html`, `docs/site/README.md`).

### The maintainer's game folders brought up to date (2026-11-22)

The maintainer's "4. Do all seven" (`build\measure\folders-02.ps1`; first on a
copy of the Jak and Daxter folder, which went as its folder did after it).
`build\kit` made again from the released tree, then each of the six folders:
its memory cards copied aside; `build\kit\runtime\ps2n-wizard.exe --update
<folder>` ("Made with an earlier PS2Native. Brought up to date (PS2Native
0.2)."); its own `ps2n-remake --before-play`, which compiled the game again
whole, and its modules put in place as the launcher puts them; the start of
one of its sessions run again with its new programs; and the wizard asked
again ("Up to date.", nothing changed).

| Folder | Brought up to date in | Files compiled | In | The start of a session run again |
|---|---:|---:|---:|---|
| Jak and Daxter | 2.0 s | 128 | 53 s | 900 frames of `20261119-110909`: the session at every one of 18 fingerprints |
| Killzone | 1.8 s | 138 | 126 s | 900 frames of `20261117-190101`: 18 of 18 |
| Silent Hill 3 | 2.0 s | 128 | 89 s | 90 frames of `20261118-171819`: 1 of 1 |
| Gran Turismo 3 | 2.0 s | 128 | 23 s | 900 frames of `20261118-095532`: 18 of 18 |
| Agent Under Fire | 2.1 s | 221 | 94 s | 900 frames of `20261117-185759`: 18 of 18 |
| 007 - Agent Under Fire (nine executables) | 2.0 s | 470 | 323 s | 900 frames of `20261117-224454`: 18 of 18 |
| Jak and Daxter, inside WSL | | 128, ten at a time | 45 s | 600 frames of `20261119-225148`: 12 of 12 |

(The times to compile are a whole `ps2n-remake --before-play`: its analysis
and code generation, then the files.) Nothing of a game's executables was
interpreted but the 4 instructions Agent Under Fire always has; its second
folder interprets 1.01% of the EE's cycles, the BIOS's program loader, as
before. In every folder the memory cards are the bytes they were, every
session is there, and nothing is left to compile. The folder inside WSL
(`~/ps2n/build/PS2Native`, made again from the released tree too) went the
same way. None of the seven has counts: each counts after its next session of
3 minutes of the game's own time, Killzone's among them now. A seventh folder
in `build\kit\games`, `SLES_505.39`, one of the session's own early checks, is
not a game's folder to the wizard (no `make.txt`) and stays as it is.

## Linux's speed (ADR 0049, ADR 0050)

The maintainer's "5. After" (ADR 0049): why a compiled game takes more than
stock PCSX2's time on Linux is looked for once 0.2 is out. What was known:
under WSL 2, Jak and Daxter's session `20261119-110909` (8,357 frames, nothing
drawn) took 76.5 s on stock PCSX2 and 79.4 s compiled, with the folder's own
counts: 1.05 times stock PCSX2's time, where Windows takes 55.7 s and 54.8 s,
0.98.

### The runtime's profile, on Linux too (2026-11-22)

`ps2n-host -profile` looked at the CPU thread on Windows only. On Linux now
(`host/profile.cpp`): a thread of the profile's own wakes every millisecond
and, when the CPU thread has run for most of it by its own processor time,
sends it a signal, whose handler notes where it was and the six words on top
of its stack; a thread that waits is left alone. The names come from the
symbol tables of the files the process has loaded, so there are no lines: the
report says where the time went by kind of code and by function, for compiled
code by function and offset, and for the system's functions by what called
them, as far as the stack's top says, with where in the host's file the call
returns to, for `llvm-symbolizer --inlines` to say what was compiled into
there. `tests/guest_test.cmake -DPROFILE=1` asks for it, as on Windows. (A
first version used a timer of the thread's own processor time: this kernel
looks at those at its tick, 250 times a second.)

### Where the time goes, Linux beside Windows (2026-11-22)

One profiled run of each, as 0.2 has them, in seconds (on Windows a sample is a
millisecond of the clock, on the fast cores; on Linux a millisecond the thread
ran, which it did for 99.9% of the run):

| Seconds | Windows, stock | Windows, compiled | Linux, stock | Linux, compiled |
|---|---:|---:|---:|---:|
| The whole run | 56.2 | 56.2 | 75.1 | 79.8 |
| Code PCSX2 generated | 27.3 | | 27.8 | |
| The game's compiled code | | 9.3 | | 11.4 |
| The compiled micro code | | 15.7 | | 17.4 |
| The IOP's compiled code | | 3.5 | | 4.7 |
| PS2Native's runtime and PCSX2's core | 21.9 | 20.3 | 23.6 | 21.6 |
| The system's libraries and the kernel | 5.5 | 5.8 | 21.7 | 22.8 |
| Not identified | 1.5 | 1.6 | 1.8 | 1.8 |

- **Under WSL 2 more than a quarter of either run is one function of the
  system's, `sem_post`,** which wakes a thread that waits: 19.6 s of stock
  PCSX2's 75.1 s, 20.7 s of the compiled game's 79.8 s. On Windows its
  counterpart, `ZwReleaseSemaphore`, takes 3.3 s and 3.6 s.
- **Whose calls they are** (the stack's top, then `llvm-symbolizer`): 17.7 s
  of stock PCSX2's and 18.4 s of the compiled game's come from
  `vifCode_STRow`, through `VU_Thread::WriteRow` and `VU_Thread::KickStart`
  (`pcsx2/Vif_Codes.cpp:667`, `pcsx2/MTVU.cpp:542` and `:427`): PCSX2's VU
  thread, which neither run uses. The rest, about 2 s, wakes the GS thread
  for its packets.
- **The compiled code takes longer on Linux, kind by kind,** where the code
  PCSX2's recompilers generate takes the same: the game's 23% more, the micro
  code 11%, the IOP's 34%.

### What costs more inside WSL 2 than on Windows itself: a probe (2026-11-22)

The same small measurements built by the same compiler (clang 22.1.3) for both
and run on this computer (`build\measure\probe\probe.c`): calls through a
pointer to code packed tight and to code a page apart, in an order that
repeats and in one that does not; reads of a byte a page; and waking a thread
that waits.

| | Windows | WSL 2 |
|---|---:|---:|
| A call through a pointer, 2,048 places packed tight | 6.4 ns | 6.9 ns |
| The same, a page apart: 2,048 pages | 26.6 ns | 26.2 ns |
| 8,192 pages (32 MB of code) | 106 ns | 115 ns |
| 131,072 pages (512 MB) | 145 ns | 192 ns |
| A call whose place cannot be foreseen, of 1,024 | 6.7 ns | 7.0 ns |
| A read of one byte a page, 131,072 pages | 9.1 ns | 9.9 ns |
| Waking a thread that waits: the call alone | 1.2 µs | 7.2 µs |
| The same, until the thread has answered | 4.7 µs | 22 µs |

- **Waking a thread costs six times as much inside WSL 2:** 7.2 µs where
  1.2 µs. At that price the 17.7 s are about 2.4 million wakes, 290 a frame,
  which on Windows come to 3 s: what its profile has.
- **Code and data cost the same on both** until they spread over more than
  the 8 MB the processor's second table of pages reaches; beyond, code costs
  8% more inside WSL 2 at 32 MB and a third more at 512 MB.
- A busy thread inside WSL 2 runs on a fast core: a loop that only the clock's
  rate bounds took 1.17 ns a turn there, 5.1 GHz (a slow core's 4.0 GHz would
  make it 1.5 ns).

### PCSX2 wakes its VU thread at every STROW and STCOL of VIF1 (2026-11-22)

PCSX2 can carry VU1 out on a thread of its own (its "MTVU" speed hack), which
PS2Native has fixed off (`vuThread`, `host/game_settings.h`): VU1's micro code
is compiled code's, on the CPU thread. The thread exists all the same, asleep.
And two of VIF1's commands, STROW and STCOL, which set the row and the column
an unpack fills in, are mirrored into that thread's own copy of them whether
it is in use or not: `vifCode_STRow` and `vifCode_STCol` (`pcsx2/Vif_Codes.cpp`),
and a write of the row and column registers (`pcsx2/Vif.cpp`), call
`VU_Thread::WriteRow` and `WriteCol` (`pcsx2/MTVU.cpp`), which put a command
into the thread's queue and wake it (`KickStart`). The thread wakes, copies
16 bytes and goes back to sleep. Every other use of the thread in those files
is under `THREAD_VU1`. Jak and Daxter sends about 290 of these commands a
frame.

**A trial without it,** PCSX2's source not touched: a copy of the submodule in
the build tree (`build/pcsx2-trial`), where the ten calls are made only when
the thread is in use (`&& THREAD_VU1`), built in trees of its own
(`build.sh --pcsx2-source`, which the Linux script now has as `build.ps1` has
`-Pcsx2Source`). On Linux, three rounds in turns, every run the session at
every one of its 167 fingerprints:

| Jak and Daxter, Linux under WSL 2 | Seconds | Rounds |
|---|---:|---|
| Stock PCSX2 | 75.43 | 74.78, 75.69, 75.82 |
| Stock PCSX2 without the wakes | 54.06 | 53.98, 54.04, 54.17 |
| The compiled game | 79.52 | 79.31, 79.76, 79.49 |
| The compiled game without the wakes | 56.73 | 56.83, 56.69, 56.66 |

- **Without the wakes both take 28% less time under WSL 2:** 21.4 s and
  22.8 s less, more than the 17.7 s and 18.4 s the calls themselves took.
- **Stock PCSX2 inside WSL 2 then takes what it takes on Windows** (54.1 s;
  Windows, with its own wakes, 55.7 s), and in its profile the code PCSX2
  generates, PCSX2's core and the compiled micro code take what they take on
  Windows (27.0 s, 21.9 s, 15.7 s). What was slower in them was what a wake
  leaves behind in the processor's caches, 30,000 times a second.
- **The compiled game's distance to stock PCSX2 stays:** 1.05 times its time
  with the wakes and without. What is left of it is in the game's compiled
  code (11.1 s where Windows 9.3 s) and the IOP's (4.4 s where 3.5 s).

### What Linux's compiler made of the same code (2026-11-22)

One generated file of the game (`game_outside_part003.cpp`, 452 functions)
compiled by the same compiler for both systems, as each one's folder compiles
it, without counts (`clang --driver-mode=cl --target=x86_64-pc-windows-msvc`
makes Windows's on Linux): 8.8% more code for Linux. Two causes, both in how
Linux passes values between functions:

- **The 128-bit instructions' lanes.** `ops_mmi.h` writes them as loops over a
  register's lanes, held in a small struct (`Lanes`, 16 bytes) that a helper
  returns by value, and leaves it to the compiler to make host SIMD of the
  loops. Windows returns 16 bytes through memory. Linux returns them in two
  general registers, and the compiler, left to put the lanes together again
  out of two 64-bit values, did not: in `fn_00721160`, PSRLH and PMINH came
  out a lane at a time, with eight 16-bit stores read back as one register,
  where Windows's build has `psrlw` and `pminsw`. That function took 0.63 s
  of the run on Linux and 0.31 s on Windows. **Kept:** `Lanes` has a
  destructor that does nothing, with which it goes through memory on Linux
  too; Linux's build then has the same instructions, and the function takes
  0.31 s. (Windows's build of the file is the same size to the byte with it.)
- **The registers a call keeps.** Windows's convention keeps xmm6 to xmm15 for
  the caller, Linux's none, so compiled code that holds FPU and VU0 values in
  them saved them around every call of the runtime: the worst function,
  `fn_007C324C`, was 7,175 instructions on Linux where 5,149 on Windows, with
  1,080 saves of an SSE register where 12. **Tried and taken out:** the
  runtime's 33 functions that compiled EE code calls given Windows's
  convention on Linux (clang's `ms_abi`). The function came to 5,185
  instructions and the game's module to 36.4 MB from 38.1 MB, but what
  compiled code no longer saved, the runtime's functions now saved themselves
  at every call: in the profile the game's code took 0.9 s less with both
  changes, and the runtime's functions for loads, stores and VU0 calls 0.3 s
  more; the whole run 80.09 s against stock PCSX2's 76.34 s (1.049), where
  79.52 s against 75.43 s before (1.054). The calls are on ways seldom taken,
  and the compiler had put the saves there.

### The measurement folder's own micro code (2026-11-22)

The Linux run interpreted 28 of VU1's 1,776 blocks (4.7 million of 1,738
million block runs, 0.7 s), where the Windows run interprets none: the Linux
folder was made from the Windows folder's captures, and the plans of those
blocks differ between the two systems (60,508 steps where 60,489). A user's
folder compiles them after its first session, as anything a session meets;
the measurement's had not played. So 20,000 frames of the session it counted
on, not the one timed, were run again from it, what it interpreted put into
its captures (1,750 of VU1's blocks, from 1,722) and compiled (17 of 128
files); the timed run then interprets none.

### Code on large pages, tried and taken out (2026-11-22)

The modules' code and the runtime's own moved onto the processor's 2 MB pages
when a run starts (memory of no file that asks for large pages, moved over the
file's with `mremap`: 32 of the game's 34 MB, 2 of the IOP's 4.7 MB, 10 of the
runtime's 13 MB). Three rounds in turns: stock PCSX2 76.14 s, and 75.23 s
with the runtime's code on large pages; the compiled game 78.40 s, 78.20 s
with its modules' code on them, 78.90 s with the runtime's as well. Nothing
for the compiled game: taken out.

### Where Linux stands (2026-11-22)

| Jak and Daxter, Linux under WSL 2 | Stock PCSX2 | Compiled | Times stock PCSX2's time |
|---|---:|---:|---:|
| As 0.2 has it | 75.43 s | 79.52 s | 1.05 |
| With the lanes, and the folder's own micro code | 76.14 s | 78.40 s | 1.03 |
| Without PCSX2's wake of its VU thread (a trial: not in) | 54.06 s | 56.73 s | 1.05 |

(The rounds of the second line: 75.79, 75.79, 76.84 and 78.05, 78.83, 78.31,
every run the session at every one of 167 fingerprints. The third line's
change is built in since, at the maintainer's word: "PS2Native's first change
to PCSX2's code", below, has it timed again.)

- **What is left, 3%, is in the game's compiled code and the IOP's,** and its
  cause was not found. The IOP's blocks are the same instructions on both
  systems and do the same work (324 million block runs of 1,810 million
  instructions), in 4.4 s where 3.5 s. Looked at and ruled out: the calling
  convention and the pages the code is on (above); what the kernel does against
  speculation (nothing on jumps in a program's own code); which of the
  processor's cores the run is on (a fast one); what lies beside the IOP's and
  the EE's registers in the runtime's data (nothing another thread writes).
- **The larger matter is not Linux's:** PCSX2's wake of a thread that is not
  in use, which costs both runs 28% inside WSL 2. It is put to the maintainer
  (below), with what it costs on Windows.

### The wake on Windows, game by game (2026-11-22)

The same trial on Windows (`build\measure\vif-trial.ps1`: `build\pcsx2-trial`,
the trees `build\windows-clang-trial` and `-trial-stock`, kit13's folders with
those runtimes), each game's timed session, two rounds in turns, every run
the session at every fingerprint written down. Means, in seconds:

| | Stock PCSX2 | Without the wakes | The compiled game | Without the wakes |
|---|---:|---:|---:|---:|
| Jak and Daxter | 56.20 | 51.40 | 55.10 | 50.21 |
| Gran Turismo 3 | 21.10 | 20.72 | 21.00 | 20.97 |
| Agent Under Fire | 26.76 | 27.45 | 26.94 | 26.93 |
| Killzone | 43.89 | 43.99 | 40.69 | 40.81 |

(The rounds, in that order of columns: 56.14, 56.25; 51.25, 51.54; 54.56,
55.64; 49.89, 50.53. 21.10, 21.09; 20.62, 20.81; 21.03, 20.96; 20.85, 21.08.
26.70, 26.82; 27.27, 27.63; 26.76, 27.11; 26.78, 27.07. 43.89, 43.88; 43.68,
44.29; 40.67, 40.70; 40.65, 40.96.)

- **Jak and Daxter takes 9% less without the wakes on Windows too,** stock
  PCSX2 (8.5%) and the compiled game (8.9%) alike: more than the 3.3 s and
  3.6 s the calls themselves take there. Against stock PCSX2 as it is
  released, the compiled game without them takes 0.89 times its time, where
  0.98.
- **The other three games do not change:** they send few of these commands.
  (Their stock PCSX2 from the trial's tree differs from the other tree's by
  up to 2.6% either way, Agent Under Fire's the wrong way: two builds of the
  same code, without a profile, laid out differently.)
- **PCSX2's source today has the same lines** (`master` read on 2026-11-22),
  and none of its issues or pull requests mentions them (three searches).

**Put to the maintainer:** whether PS2Native's own builds leave those wakes
out, which would be the first change it carries to PCSX2's code (the
submodule as it is, the change applied to a copy when the runtime is built,
stock PCSX2 timed without it as before); and whether PCSX2 is told. Answered
the same day, yes to both ("The maintainer's answers", below).

### The tests, with what is kept (2026-11-22)

What is kept of the day: the profile on Linux (`host/profile.cpp`, and the
host starting it there), the lanes' struct (`ops_mmi.h`), `build.sh
--pcsx2-source`. Every test with it: on Windows 532 of 532 in the tree
releases are made from (the three comparisons of `dma/vif/stcycl` not run) and
534 of 534 in the development tree; on Linux 531 of 531 and 534 of 534. On
Windows the runtime and the modules of that tree are the size they were, to
the byte.

### The maintainer's answers (2026-11-22, ADR 0050)

To the four decisions put with the above: "1. Yes", with their reason; "2.
Yes, write an issue as a guide I'll write it myself."; "3. Yes"; "Stop."

- **PS2Native's builds leave PCSX2's wakes of its VU thread out,** the first
  change PS2Native carries to PCSX2's code: a patch in this repository,
  applied to a copy of PCSX2's source when the runtime is built, the
  submodule as it is, stock PCSX2 timed as released. Built next.
- **The maintainer tells PCSX2 themselves.** Asked for an issue written as a
  guide, the session wrote none (ADR 0010) and gave where it is, how it is
  seen and what limits it (ADR 0050 has all three).
- **Committed and pushed.**
- **The last 3% on Linux is left for now.**

### What "stock PCSX2" has had switched off: its VU thread (2026-11-22)

Found while the answers were written down:

- **PCSX2 switches its VU thread on by default** on a computer with three
  processor cores or more, on Windows and on Linux
  (`VMManager::SetHardwareDependentDefaultSettings`, `pcsx2/VMManager.cpp`).
  With it on, the thread is in use and the STROW and STCOL commands are its
  work: the wakes cost where it is off. That is PS2Native, always, and stock
  PCSX2 on a computer of two cores or where its user switched it off.
- **Every run of `ps2n-host` has had that thread off, stock PCSX2's among
  them** (`host/main.cpp`: "VU1 stays on the CPU thread so that runs
  repeat"). "Stock PCSX2's time" in these logs is the time of PCSX2's
  recompilers with VU1 carried out on the CPU thread, as PS2Native carries
  it out. Against stock PCSX2 with its VU thread on, as most of its users
  have it, no compiled game has been timed. Put to the maintainer, with a
  measurement to come.

## PS2Native's first change to PCSX2's code (ADR 0050)

The maintainer's "1. Yes" (ADR 0050): PS2Native's builds leave out PCSX2's
wakes of its VU thread where that thread is not in use, the first change
PS2Native carries to PCSX2's code. Until now the core was PCSX2 as released
(ADR 0002); ADR 0010 had said that a first patch would be recorded with how it
is applied and how it is dropped again.

### The change, carried by the build (2026-11-22)

- **The change** is one patch, `patches/pcsx2/0001-the-vu-thread-is-not-woken-where-it-is-not-in-use.patch`:
  the ten calls of `VU_Thread::WriteRow` and `WriteCol` in `pcsx2/Vif.cpp`
  and `pcsx2/Vif_Codes.cpp` are made only while the thread is in use
  (`THREAD_VU1`), as the trial had them. It says at its top what it changes,
  why, and when it was made; `patches/pcsx2/README.md` lists what the folder
  holds.
- **How a build tree gets it** (`cmake/ps2n-pcsx2-patches.cmake`, included
  once PCSX2's own CMake file has finished, when its targets exist): each
  file a patch changes is copied into the tree (`ps2n-pcsx2/src`), the
  patches are applied to the copies by git, and PCSX2's own targets are given
  the copies to compile in the place of the files they came from, each as the
  file it came from (what PCSX2's build says of that file alone, and its own
  folder searched first for what it includes by name). The submodule is not
  touched, and nothing else of PCSX2's build changes: a tree built before
  compiles two files again and links, 8 s for the development tree and 49 s
  for the release's with its link-time optimization. The assessment had it
  so ("a patch queue ... applied at configure time", 9.5).
- **Line endings.** The copies are patched in a small repository of their
  own in the build tree, whose one attribute has git read and write them with
  Unix line endings: a first try on Windows did not apply, the submodule's
  files having Windows line endings in this checkout and the patch Unix
  ones. The patch has Unix line endings on every system (`.gitattributes`),
  and so have the copies.
- **What stops a configuration, saying which patch and why:** a patch that
  does not apply; a patch that leaves a file as it was; a patch that changes
  a file no target of PCSX2's compiles. A header is such a file: the files
  beside it include it by name from their own folder and would not see a
  copy, so this way carries changes to compiled sources only (`.cpp`, `.c`).
- **Which trees have it:** every one but the tree stock PCSX2 is timed on,
  which is built with `build.ps1 -Pcsx2Patches off` (`build.sh
  --pcsx2-patches off`) and remembers it. In every other tree the tests'
  "stock" configurations therefore run PCSX2 with the change.
- **A runtime says which it is:** the second line of `ps2n-host -help` is
  "PCSX2's core in it has PS2Native's changes: 0001-..." or "PCSX2's core in
  it is as PCSX2 has it, with none of PS2Native's changes". And a release
  says so: `kit.ps1` and `kit.sh` put the patches into the folder's
  `licences/PCSX2-changes` and have `licences/README.txt` say that PCSX2's
  core in it is changed, as the GPL asks of a changed version; they warn
  when a tree's runtime was not built with the patches as they are.
- **Stock PCSX2 with its VU thread on** can now be timed: `ps2n-host
  -pcsx2-vu-thread` (`game.ps1 -Config stock-jit -Pcsx2VuThread`,
  `-DPCSX2_VU_THREAD=1` through `tests/guest_test.cmake`), refused with
  PS2Native's VU provider on VU1.

### The tests with it (2026-11-22)

- **Windows.** The three trees built: the release's (`build\windows-clang-module`,
  with the change), the development tree (with it), and the tree stock PCSX2
  is timed on (`build\windows-clang-stock`, built with `-Pcsx2Patches off`);
  each runtime's `-help` says which it is, and the submodule has no file
  changed. Every test: 532 of 532 in the release's tree (the three
  comparisons of `dma/vif/stcycl` not run, as before) and 534 of 534 in the
  development tree. A folder made from the release's tree in a scratch place
  (`kit.ps1 -Out`) has the patch in `licences\PCSX2-changes`, and its
  `licences\README.txt` says that PS2Native changed PCSX2's core in it.
- **Linux, under WSL 2.** The same three trees, the build's step unchanged
  there (the release's tree compiled the two copies and linked in 32 s):
  531 of 531 in the release's tree (the same three comparisons not run) and
  534 of 534 in the development tree.

### Timed on Windows (2026-11-22)

`build\measure\patch-01.ps1`: kit13's folders, each game as 0.2 has it (its
modules compiled with its own counts), each game's timed session, three
rounds in turns, the order turned round every second round. The runtimes:
stock PCSX2's, built again without the change (`build\windows-clang-stock`);
0.2's own; and the release tree's with the change, built as a release's is,
with 0.2's profile of play (the functions of the two changed files have no
counts in it until the profile is made again for a release). Means, in
seconds:

| | Stock PCSX2 | The compiled game as 0.2 has it | With the change | Times stock PCSX2's time, with the change |
|---|---:|---:|---:|---:|
| Jak and Daxter | 55.90 | 55.31 | 50.23 | 0.90 |
| Gran Turismo 3 | 20.96 | 20.91 | 20.83 | 0.99 |
| Agent Under Fire | 26.80 | 26.79 | 26.79 | 1.00 |
| Killzone | 43.92 | 40.79 | 40.71 | 0.93 |

(The rounds, in that order of columns: 56.17, 55.88, 55.65; 55.24, 55.58,
55.10; 50.48, 50.09, 50.13. 20.89, 21.08, 20.90; 20.78, 20.91, 21.04; 20.75,
20.95, 20.80. 26.82, 26.68, 26.91; 26.87, 26.59, 26.92; 26.73, 26.78, 26.86.
43.88, 43.96, 43.92; 41.09, 40.74, 40.54; 40.73, 40.64, 40.75. Every one of
these 36 runs is its session at every fingerprint written down: 167, 173, 180
and 186.)

- **Jak and Daxter takes 9.2% less time with the change,** 50.23 s where
  55.31 s, as the trial had it: 0.90 times the time of stock PCSX2 as these
  logs time it, where 0.99. The other three do not change (0.4%, 0.0% and
  0.2%, within the spread of their rounds).
- **The wake is gone from the profile:** in Jak and Daxter's compiled run
  with the change, `ZwReleaseSemaphore` takes 0.5 s (the GS thread's packets)
  where 3.6 s, and `vifCode_STRow` 0.06 s.

### Stock PCSX2 with its VU thread on (2026-11-22)

What the section "What 'stock PCSX2' has had switched off" owed: the same
sessions on stock PCSX2 with its own VU thread carrying VU1 out
(`game.ps1 -Config stock-jit -Pcsx2VuThread`), as PCSX2 has it by default on
this computer (the installed PCSX2's own settings file here has
`vuThread = true`). In the same turns as the timings above, three rounds,
means in seconds:

| | Stock PCSX2, VU1 on the CPU thread | Stock PCSX2, its VU thread on | | The compiled game, with the change | Times the time of stock PCSX2 with its VU thread on |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter | 55.90 | 33.49 | 0.60 | 50.23 | 1.50 |
| Gran Turismo 3 | 20.96 | 18.43 | 0.88 | 20.83 | 1.13 |
| Agent Under Fire | 26.80 | 26.27 | 0.98 | 26.79 | 1.02 |
| Killzone | 43.92 | 33.33 | 0.76 | 40.71 | 1.22 |

(The rounds with the VU thread on: 33.45, 33.41, 33.62; 18.36, 18.39, 18.53;
26.44, 26.25, 26.11; 33.28, 33.47, 33.25.)

- **With its VU thread on, stock PCSX2 takes 40% less time on Jak and
  Daxter's session,** 24% less on Killzone's, 12% less on Gran Turismo 3's
  and 2% less on Agent Under Fire's: what a second processor core gives a
  game whose micro code is a large part of its run.
- **So the compiled games stand at 1.02 to 1.50 times the time of stock
  PCSX2 as most of its users have it,** where the logs, the website and
  0.2's notes say 0.98 to 1.00 (Killzone 0.92) against stock PCSX2 with VU1
  on the CPU thread. Both are true of what they compare; only the first is
  what someone who has PCSX2 beside PS2Native would see. These are runs
  without a frame limiter, nothing drawn or drawn at the console's
  resolution: how fast each can go. At the console's pace all of them play at
  full speed on this computer either way.
- **Runs with the VU thread on do not all repeat.** Jak and Daxter's, Gran
  Turismo 3's and Killzone's were their sessions at every fingerprint, all
  nine. Agent Under Fire's three were the session at 37 fingerprints and
  parted from it at frame 1,900, each with another fingerprint there: its
  time above is of runs that were no longer the session. It is why every
  run here has VU1 on the CPU thread.
- **PS2Native's VU provider cannot simply be put on that thread.** It
  follows PCSX2's VU recompiler as that behaves with the thread off: it
  takes a program's start from VU0's status register and clears it there at
  the program's end (`runtime/vu_interp.cpp`), where the recompiler with the
  thread on does neither (`recMicroVU1::Execute`, and the `THREAD_VU1` cases
  of `microVU_Branch.inl`); switched on as it is, it would carry nothing out.
  Carrying VU1 out on a thread of its own is a step of its own, put to the
  maintainer.
- **The CPU thread of stock PCSX2 with the VU thread on,** profiled once on
  Jak and Daxter (34.1 s): PCSX2's core 55.5%, the code PCSX2 generates
  36.5%, Windows 8.0%.

### Timed on Linux, under WSL 2 (2026-11-22)

A scratch script (`patch-01.sh`, kept in `build\measure\linux-tools`): Jak and
Daxter's timed session, nothing drawn, three rounds in turns on half the
processors, from the measurement folder as it was kept this morning (the
lanes, its own micro code, its counts). The runtimes: stock PCSX2's tree,
built again without the change; the release tree's as it was this morning,
put aside before the change; and the release tree's with the change. Means,
in seconds:

| Jak and Daxter, Linux under WSL 2 | Seconds | Rounds |
|---|---:|---|
| Stock PCSX2 | 76.01 | 76.31, 75.61, 76.10 |
| Stock PCSX2, its VU thread on | 36.13 | 36.22, 36.39, 35.79 |
| The compiled game before the change | 79.13 | 78.71, 79.52, 79.16 |
| The compiled game with the change | 57.34 | 57.19, 57.40, 57.43 |

(Every one of the twelve runs is the session at every one of its 167
fingerprints; the compiled runs interpret none of VU1's blocks.)

- **With the change the compiled game takes 27.5% less time under WSL 2,**
  57.34 s where 79.13 s, as the trial had it (56.73 s where 79.52 s). Against
  stock PCSX2 as these logs time it, which pays for the wakes there, that is
  0.75 times its time, where 1.04 without the change (1.03 this morning: the
  same two builds a few hours apart, 78.40 s and 76.14 s then).
- **With its VU thread on, stock PCSX2 takes 36.13 s there,** less than half
  its time with VU1 on the CPU thread (0.48), and near what it takes on
  Windows (33.49 s), where with the thread off the two systems are 36% apart
  (76.01 s and 55.90 s). Going by the times, and not looked at in a profile:
  a thread that is at work is seldom asleep when a command comes, so little
  is left of what waking it costs. Against stock PCSX2 so, the compiled game
  with the change takes 1.59 times its time under WSL 2.

### Where the compiled games stand to stock PCSX2, both ways (2026-11-22)

With the change, on the sessions above, a compiled game's time as a multiple
of stock PCSX2's:

| | Stock PCSX2 with VU1 on the CPU thread, as every comparison here has had it | Stock PCSX2 with its VU thread on, as it is by default |
|---|---:|---:|
| Jak and Daxter, Windows | 0.90 | 1.50 |
| Gran Turismo 3, Windows | 0.99 | 1.13 |
| Agent Under Fire, Windows | 1.00 | 1.02 (runs that left the session) |
| Killzone, Windows | 0.93 | 1.22 |
| Jak and Daxter, Linux under WSL 2 | 0.75 | 1.59 |

**Put to the maintainer, with these numbers:** whether the change and what
was built for it are committed and pushed; whether the website, the README
and 0.2's notes say which stock PCSX2 they compare with, and what it takes
with its VU thread on; whether the next speed step is VU1 carried out on a
thread of its own, held to stock PCSX2 with its VU thread on; and whether the
maintainer's own game folders get the runtime with the change now, a release
with it now or with that step.

### The maintainer's answers, and the comparison corrected (2026-11-22, ADR 0051)

To the six decisions put with the above: "1. Yes", "2. Yes", "3. Yes",
"4. Yes", "5. Wait for that step", "6. Leave it as it is".

- **Committed and pushed,** the change and what was built for it.
- **The public comparison corrected.**
  - The website: the first chart of "Measured" has a third bar for each game,
    stock PCSX2 with its VU thread on (0.60, 0.88, 0.98 and 0.76 of stock
    PCSX2's time with VU1 on the main thread), and its title, its
    explanation, its axis and its note say which stock PCSX2 the ratios are
    against, with the seconds and the compiled games' 1.65, 1.13, 1.02 and
    1.22 against stock PCSX2 as it is by default; the section's opening says
    it for every number of the page; the roadmap and the Linux platform's
    note likewise. Looked at as a browser draws it, at a desktop's width and
    a phone's.
  - The README's status says it for Windows and for Linux.
  - 0.2's notes on GitHub: two passages added, each marked "Corrected on
    2026-11-22", to the paragraph on speed and to the Linux limit (`gh
    release edit`, at the maintainer's word). The release's tag, its two
    downloads and the rest of its notes are as published; the text as
    published and as corrected is kept in `build\release`.
- **Next, VU1 on a thread of its own,** as PCSX2 does by default, measured
  against stock PCSX2 with its VU thread on (ADR 0051 has how the session
  proposes to take the step).
- **The maintainer's seven game folders get the runtime with the change;** no
  release with the change alone.

### The maintainer's game folders given the runtime with the change (2026-11-22)

At the maintainer's "4. Yes" (ADR 0051), from the committed tree (`004a1d6`),
the wizard's own way, as for 0.2 (`build\measure\folders-03.ps1`, which makes
`build\kit` again and runs `folders-02.ps1`; inside WSL the scratch
`release-02.sh theirs`):

- **The maintainer's own PS2Native folders made again,** on Windows
  (`build\kit`) and inside WSL (`~/ps2n/build/PS2Native`), their games left
  as they were: each now has the patch in `licences/PCSX2-changes`.
- **A trial first,** on the copy of the Jak and Daxter folder kept from the
  morning's (at 0.2's programs): `ps2n-wizard --update` said "Made with
  another build of PS2Native 0.2. Brought up to date", the version being the
  same and the programs' fingerprint another; the folder's own `ps2n-remake
  --before-play` compiled the game again (52 s), a toolchain header having
  changed (`ops_mmi.h`'s lanes); 900 frames of a session run again were the
  session at every fingerprint.
- **The six folders on Windows,** each the same way, its memory cards copied
  aside first and the same bytes after: Jak and Daxter (compiled again in
  52 s), Killzone (113 s), Silent Hill 3 (89 s), Gran Turismo 3 (22 s),
  Agent Under Fire (96 s) and 007 - Agent Under Fire (321 s). The start of
  one of each folder's sessions run again with its new programs is the
  session at every fingerprint compared (18 of them; Silent Hill 3's 90
  frames, 1); asked again, the wizard says "Up to date" and changes nothing;
  nothing is left to compile. None has counts yet.
- **The one inside WSL,** Jak and Daxter: compiled again in 27 s, 600 frames
  of its longest session the session at every one of 12 fingerprints.
- **Each folder's runtime says what it is:** the second line of its
  `ps2n-host -help` names the change.

## VU1 on a thread of its own (ADR 0051)

The maintainer's "3. Yes" (ADR 0051): the next speed step is VU1 carried out
on a thread of its own, as PCSX2 does by default, measured against stock
PCSX2 with its VU thread on. Where things stood: with that thread on, stock
PCSX2 takes 33.49 s for Jak and Daxter's session where the compiled game
takes 50.23 s (1.50 times its time), 33.33 s where 40.71 s for Killzone's
(1.22), 18.43 s where 20.83 s for Gran Turismo 3's (1.13).

### What the thread is, and what PS2Native's VU provider does differently on it (2026-11-22)

- **The thread and its machinery are PCSX2's core, and stay.** The main
  thread puts VU1's work into a queue (`VU_Thread`, `pcsx2/MTVU.cpp`: a
  program to run, with the VIF's TOP and ITOP and FBRST as they are then;
  what is written into VU1's micro and data memory; an unpack) and waits for
  the thread where it needs VU1's state. The thread takes the work and calls
  whichever VU1 provider is installed (`CpuVU1`): it is there whether PCSX2's
  VU recompiler is the provider or PS2Native's, and with the setting off it
  sleeps.
- **What PCSX2's VU recompiler does differently where the thread carries VU1
  out** (the places of `THREAD_VU1` in `pcsx2/x86/microVU*`), the provider
  now does too (`runtime/vu_interp.cpp`, `OnVuThread`):
  - a run is carried out when it is asked for, whatever VU0's status register
    says of VU1 (`recMicroVU1::Execute`);
  - where a program ends, pauses or stops at a T bit, VU0's status register
    is left alone and VU1's interrupt is not raised: the main thread is told
    (`VU_Thread::mtvuInterrupts`, as `mVUEBit` and `mVUTBit` tell it) and
    does both (`Get_MTVUChanges`);
  - XTOP and XITOP read the thread's own copy of the VIF's TOP and ITOP, and
    a pair with the T bit the thread's own copy of FBRST;
  - the floating-point control register is set at every run's start and put
    back at its end, not only where it differs from the EE's;
  - the EE's cycles are left alone at a run's end;
  - a reset and a shutdown let the thread finish first;
  - and VU0, where it reaches VU1's registers, waits for the thread
    (`WaitForVu1`, microVU's `mVUwaitMTVU`).
- **Compiled micro code reads TOP, ITOP and FBRST through three pointers**
  that whoever runs the program sets (`vu::Ctx`), so that the same compiled
  block serves both ways. What a module and the host share changed with it:
  the module version is 4, and a game's modules are compiled again. A block's
  plan did not change: the micro code captured so far is as good as it was.
- **The host.** `ps2n-host -pcsx2-vu-thread` now goes with PS2Native's VU
  provider (`game.ps1 -Pcsx2VuThread` with `ps2n-static`), and is refused
  with what reads VU1's registers from the main thread (`-sync`,
  `-sync-against`, `-trace`, `-trace-against`, `-vu-report`). What the host
  asks of the provider while a game runs (how much of the VUs' work was
  interpreted, for the notice; whether it stopped at something) it now asks
  in a way that is safe from another thread, and before a run's report it
  lets the thread finish. Every run without a window and without the option
  has VU1 on the CPU thread, as before; what a game played in a window has
  is below ("Where the thread is on").

### Held to PCSX2's VU recompiler, and the tests (2026-11-22)

- **The self-test has a mode more for VU1: as on PCSX2's VU thread.** The
  setting on, both sides run on the self-test's own thread as that thread
  would run them, the T bit's enable and TOP and ITOP in the thread's copies,
  and what the program's end tells the main thread compared with everything
  else: 2,000 random programs, 21,016 instruction pairs, none differing from
  PCSX2's VU recompiler. With a fault planted (the end not told), 1,662 of
  the 2,000 differ, each saying so ("what the end told the main thread:
  microVU 08, PS2Native 00").
- **Nine tests more, with VU1 on PCSX2's VU thread:** the seven
  console-recorded VU programs on PS2Native's providers
  (`ps2autotests/ps2n-static-vu-thread`), held to the recordings as
  `ps2n-static` is; and the picture a test program's VU1 draws, its packets
  reaching the GS from that thread, by PS2Native's VU provider and by
  PCSX2's VU recompiler (`frames/software/ps2n-static-vu-thread/vu`,
  `stock-jit-vu-thread`).
- **Every test passes with the step as it ends,** in the four trees: on
  Windows 543 of 543 in the development tree and 541 of 541 in the release's
  (the three comparisons of `dma/vif/stcycl` not run there, as before), on
  Linux 543 of 543 and 540 of 540, none skipped ("The tests on Linux",
  below). The 534 of before are among them.

### Timed on Windows, with the profile of play as 0.2 had it (2026-11-22)

`build\measure\vut-01.ps1`. The release's tree built with the step (every
test in it passing: 541 of 541, the three comparisons of `dma/vif/stcycl`
not run), a folder for others made from it (`build\measure\kit15`), and in it
a copy of each game's folder of kit13 brought up to date by that folder's
wizard and compiled by its own `ps2n-remake --before-play` with the counts
it has: what a user's folder goes through (Jak and Daxter compiled in 56 s,
Gran Turismo 3 in 27 s, Agent Under Fire in 110 s). Stock PCSX2 from the
folders of the timing before (`rpstock`, `rpstockt`). Each game's timed
session, three rounds in turns, the order turned round every second round;
means in seconds:

| | Stock PCSX2, VU1 on the CPU thread | Stock PCSX2, its VU thread on | The compiled game, VU1 on the CPU thread | The compiled game, VU1 on PCSX2's VU thread | Times the time of stock PCSX2 with its VU thread on |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter | 55.94 | 33.44 | 50.89 | 32.89 | 0.98 |
| Gran Turismo 3 | 20.97 | 18.39 | 20.77 | 18.65 | 1.01 |
| Agent Under Fire | 26.79 | 26.23 | 27.01 | 25.92 | 0.99 |
| Killzone | 43.78 | 33.41 | 41.04 | 31.76 | 0.95 |

(The rounds, in that order of columns: 56.06, 55.47, 56.28; 33.24, 33.28,
33.79; 50.91, 51.18, 50.58; 32.71, 32.97, 33.00. 21.01, 20.95, 20.94; 18.51,
18.27, 18.39; 20.91, 20.73, 20.68; 18.63, 18.58, 18.75. 26.75, 26.77, 26.84;
26.24, 26.22, 26.24; 27.26, 26.91, 26.85; 26.14, 25.81, 25.80. 43.71, 44.04,
43.60; 33.30, 33.58, 33.36; 41.24, 41.06, 40.81; 32.52, 31.24, 31.53.)

- **With VU1 on PCSX2's VU thread a compiled game takes 0.95 to 1.01 times
  the time of stock PCSX2 with its VU thread on,** where in the same turns it
  takes 1.03 to 1.52 with VU1 on the CPU thread: Jak and Daxter 35% less time
  than without the
  thread, Killzone 23% less, Gran Turismo 3 10% less, Agent Under Fire 4%
  less. Gran Turismo 3 is 0.26 s behind stock PCSX2 so (1.4%).
- **The runs are the sessions where stock PCSX2's are.** Jak and Daxter's,
  Gran Turismo 3's and Killzone's runs with the thread on, stock and
  compiled, are their sessions at every fingerprint (167, 173 and 186), all
  eighteen, nothing interpreted. Agent Under Fire's part from the session at
  frame 1,900 on stock PCSX2 and on the compiled game alike, as before: its
  two times are of runs that were no longer the session.
- **One thing is not as a release would have it:** the runtime's profile of
  play is 0.2's, in which the functions this step changed (the VU
  provider's way into and out of a program among them) have no counts. With
  VU1 on the CPU thread the compiled games take up to 1% more than in the
  timing before for it (50.89 s where 50.23 s, 41.04 s where 40.71 s, 27.01 s
  where 26.79 s; Gran Turismo 3 20.77 s where 20.83 s).
- **A first run of the same folder,** one round alone before these: Jak and
  Daxter 32.07 s with the thread, 50.76 s without, stock PCSX2 33.37 s and
  56.55 s.

### Timed on Linux, under WSL 2 (2026-11-22)

The scratch `vut-01.sh`, as the timings before on Linux: the release's tree
built with the step (link-time optimization, the profile of play as 0.2 had
it there), the Linux folder made from it, and a copy of the measurement's
folder of Jak and Daxter brought up to date by that folder's wizard and
compiled by its own `ps2n-remake --before-play` with the counts it has (128
files, 70 s at ten at a time). Stock PCSX2 from the tree left as it was
built for ADR 0050, as released. The session of the Windows timing, nothing
drawn, three rounds in turns, the order turned round in the second; seconds:

| | Rounds | Mean |
|---|---|---:|
| Stock PCSX2, VU1 on the CPU thread | 75.88, 74.06, 74.22 | 74.72 |
| Stock PCSX2, its VU thread on | 37.41, 37.35, 37.18 | 37.31 |
| The compiled game, VU1 on the CPU thread | 56.14, 56.01, 56.21 | 56.12 |
| The compiled game, VU1 on PCSX2's VU thread | 36.80, 37.16, 36.75 | 36.90 |

- **With VU1 on PCSX2's VU thread the compiled game takes 0.99 times the
  time of stock PCSX2 with its VU thread on** under WSL 2, where 1.50 with
  VU1 on the CPU thread (56.12 s against 37.31 s), and 34% less time than
  without the thread.
- **All twelve runs are the session at every one of its 167 fingerprints,**
  nothing of the micro code interpreted.
- **The same caveat as on Windows:** the profile of play is 0.2's. And it
  was timed before the step's last changes to the host (how the thread's
  setting is decided at a run's start, below), which are on no run's path;
  it was not timed again.

### Where the thread is on: a game played in a window, by default (2026-11-22)

- **In a window, as in PCSX2.** The host leaves the setting as the settings
  have it: PCSX2's default for the computer (on where it has three processor
  cores or more), a game's own setting over it, and PCSX2's game database
  over both (67 of its entries switch the thread off, none of them one of
  the five games tried). In the wizard's settings step PCSX2's own box for
  it, "Enable Multithreaded VU1 (MTVU)" on the Emulation page, is the
  user's: it was shown fixed off until now, and `vuThread` is no longer among
  the settings a game's settings file may not set (`host/game_settings.h`).
- **Every other run has VU1 on the CPU thread,** unless `ps2n-host
  -pcsx2-vu-thread on` asks for the thread (`game.ps1 -Pcsx2VuThread`): every
  test and comparison, a session run again, the run a game's folder counts
  its profile on. A run without a window is to repeat.
- **The host's word holds over a game's own settings file.** The core reads a
  game's settings over the host's, and reads them again when the game's
  executable starts, without telling the host. So the host puts what it
  decided into the configuration each time the core has read its settings,
  and into the game's settings as the core holds them in memory, never into
  the file (`OnSettingsLoaded`, `host/main.cpp`). The check below found it:
  before, a settings file that said `vuThread = true` put a run without a
  window on the thread, a comparison with a stock run among them, and one
  that said `false` undid `-pcsx2-vu-thread on`.
- **Decided once for a run.** PCSX2 hears its game database only from the
  moment a game's executable starts, and not while the next one is being
  loaded: for a game the database switches the thread off for, the thread
  would be on, off, on and off again within one run. PS2Native's change to
  PCSX2's code (ADR 0050) keeps the thread's copy of the VIF's row and
  column up to date only while the thread is in use, so the thread must
  never be switched on while a game runs; it was written when PS2Native
  never used the thread, and its note says so. So the host decides when the
  game's disc is read, before anything runs, the database heard then too,
  and the thread stays as decided for the run: such a game has it off from
  the start. A run's report says how many of VU1's runs were on the thread.
  The note at the top of the change, and the list of PS2Native's changes
  (`patches/pcsx2`), say what holds now; the change itself is as it was.
- **A session written down says when it was played with the thread on**
  (`vu-thread on` in its record), and a run of it again that parts from it
  says so.

Checked (`build\measure\vut-04.ps1`, `vut-05.ps1`; a game's window on the
measurement's own desktop, which nobody sees, muted):

- **Jak and Daxter played in a window,** 1,500 frames from its folder
  (kit15's, the release tree's runtime as the step ends), no word on the
  thread anywhere: VU1 on PCSX2's VU thread, all 171,118 of its runs, the
  session's record saying so, none of its micro code interpreted. That
  session run again
  without a window is the session at every one of its 30 fingerprints, with
  VU1 on the CPU thread and with the thread on.
- **The same as a folder the wizard made** (`-packaged`, a game settings
  file): the file saying nothing of the thread, VU1 on the thread (all
  129,196 runs) and the record saying so; the file saying `vuThread =
  false`, none of VU1's runs on the thread and the record saying nothing.
- **A game PCSX2's database switches the thread off for** (a line more for
  this game in a copy of the database, in a copy of its folder), played in a
  window the same way: none of VU1's runs on the thread, from the start, the
  record saying nothing of it, and PCSX2's own log saying that it set its
  switch off.
- **A session of the maintainer's run again without a window from a copy
  whose settings file names the thread,** 600 frames: the file saying
  `true`, VU1 on the CPU thread and the run the session; with
  `-pcsx2-vu-thread on`, on the thread whether the file says `true` or
  `false`, the run the session each time; and compared with a stock run
  (`same-as-stock`, 300 frames), the file saying `true`, both runs with VU1
  on the CPU thread and the same at every one of 1,005,323 sync points.
- **The wizard's settings step,** saved as pictures: the box for the thread
  is live on PCSX2's Emulation page, beside the ones still shown fixed (the
  EE's cycle skipping).

### A game whose run does not repeat with the thread on: Agent Under Fire (2026-11-22)

The timings above had Agent Under Fire's session, played without the
thread, part from itself at frame 1,900 when run again with it. Looked at
the other way round (`vut-04.ps1`, parts `aut` and `autagain`):

- **A session played with the thread on.** Its folder (kit15's, the release
  tree's runtime) played in a window by the script into its first mission
  (`tests/games/agent-under-fire/start.pad`), 4,600 frames, VU1 on PCSX2's
  VU thread as a window has it by default: its record says so, and none of
  VU1's micro code was interpreted.
- **That session run again without a window, three times:** twice with the
  thread on, once with VU1 on the CPU thread. Each is the session at its
  first 37 fingerprints and parts from it at frame 1,900, each with another
  state there (fingerprints `FEB3B93A71327CF7`, `1573A15D895E2AE7` and
  `5BCE05B31427FA0C`, where the session had `20919A98E1AFBE3C`).
- **So with the thread on this game's run is not one run:** the same input
  gave three different machines at frame 1,900, two of them with the thread
  on both times. Between frames 1,850 and 1,900 from power-on, something of
  what the main thread sees depends on when the thread did its work; what,
  was not looked for. Jak and Daxter's, Gran Turismo 3's and Killzone's
  sessions repeat with the thread on, at every fingerprint.
- **What follows for a game like it:** a session played with the thread on
  cannot be run again as itself, with the thread or without. A run of it
  again still runs (it is the same input from the same start), so a folder
  still counts its profile on it, but on a run that leaves what was played
  where the game's run first depends on the thread; and such a session is no
  session to compare runs on or to time. The sessions written down until now
  were all played without the thread, and are what they were.

### The tests on Linux, and the self-tests' compiled blocks there (2026-11-22)

- **Two tests had never run on Linux.** `selftest/vu-compiled` and
  `selftest/iop-compiled` run the self-test's random programs on blocks
  compiled ahead of time, from a capture that is made on the system and
  built in; without it they are skipped, and the Linux trees never had one.
  Every count of Linux's tests until now ("534, all passing") had those two
  skipped, not passed: ctest counts a skipped test among those that did not
  fail. It was in the test runs' own logs and in no report.
- **Linux has the scripts for them now:** `scripts/linux/vu-selftest.sh` and
  `scripts/linux/iop-selftest.sh`, the counterparts of the Windows ones (the
  programs run with every block interpreted and written down, the tree
  built with the capture). On Linux the IOP's 1,500 programs give 6,366
  different blocks, all compiled.
- **With both captures in both trees,** every test of the development tree
  passes there, 543 of 543, none skipped, and 540 of 540 in the release's
  tree (the three comparisons of `dma/vif/stcycl` not run, as on Windows),
  the nine with VU1 on PCSX2's VU thread among them.

### The runtime's profile of play made again, with the thread (2026-11-22)

A release's runtime is built with a profile of play (ADR 0047), and 0.2's
was counted with VU1 on the CPU thread: what the VU provider does on the
thread, and what the main thread does beside it, had no counts.

- **A training run can have VU1 on the thread:** a sixth part of its line,
  `vu-thread` (`scripts\windows\runtime-profile.ps1`,
  `scripts/linux/runtime-profile.sh`). Such a run of a session need not be
  the session; the script says so where it is not, and goes on.
- **Made again on Windows** (`-Training build\pgo\training-vut.txt -Out
  build\pgo\runtime-windows-vut.profdata`; 731 s with the runtime built to
  count): the seven runs of 0.2's profile, from the measurement's folders
  with the step's programs, six of them with the thread (Jak and Daxter's,
  Gran Turismo 3's and Killzone's play, Silent Hill 3's boot, and the first
  sessions of Jak and Daxter and of Gran Turismo 3, their micro code
  interpreted, VU1's on the thread), and Agent Under Fire's play without it,
  whose run with the thread leaves its session, which keeps the other way
  counted too. Every run of a session was the session at every fingerprint
  compared (216, 216, 216, 186, 60 and 60). The profile has 5,105
  functions.
- **Not made again on Linux:** the Linux timing above is with 0.2's profile
  there, and the profile is made again on each system for a release, from
  the tree released.

### Timed on Windows, as a release would have it (2026-11-22)

`build\measure\vut-06.ps1`, then `vut-01.ps1 -Parts time -Variant rv`, alone
on the computer. Two things are as a release's would be that were not in the
first timing above:

- **The runtime** is the release's tree's as the step ends, built with
  link-time optimization and the profile of play made again with the thread
  (every test passing in it: 541 of 541).
- **Each game's folder has its own counts, taken with these programs.** A
  folder brought up to date counts once more after its next session of three
  minutes (ADR 0049): each of the four folders did, by its own `ps2n-remake`
  as after a session, on its count session, never the one timed: Jak and
  Daxter in 196 s, Gran Turismo 3 in 95 s, Agent Under Fire in 396 s,
  Killzone in 345 s, each run it counted on the session at every fingerprint
  compared.

Stock PCSX2 from the folders of the timings before, as released (`rpstock`,
`rpstockt`). Each game's timed session, three rounds in turns, the order
turned round in the second; means in seconds:

| | Stock PCSX2, VU1 on the CPU thread | Stock PCSX2, its VU thread on | The compiled game, VU1 on the CPU thread | The compiled game, VU1 on PCSX2's VU thread | Times the time of stock PCSX2 with its VU thread on |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter | 55.99 | 33.68 | 50.37 | 32.35 | 0.96 |
| Gran Turismo 3 (its second set) | 20.94 | 18.51 | 20.92 | 18.76 | 1.01 |
| Agent Under Fire | 26.91 | 26.31 | 26.85 | 25.83 | 0.98 |
| Killzone | 44.21 | 33.12 | 40.95 | 31.39 | 0.95 |

(The rounds, in that order of columns: 56.04, 56.03, 55.90; 33.70, 33.83,
33.52; 50.39, 50.38, 50.35; 32.20, 32.49, 32.37. 20.86, 20.84, 21.12; 18.48,
18.50, 18.56; 20.89, 20.95, 20.93; 18.79, 18.71, 18.79. 26.69, 27.05, 26.99;
26.07, 26.42, 26.45; 26.72, 26.92, 26.91; 25.78, 25.91, 25.79. 43.99, 44.44,
44.20; 32.76, 33.36, 33.24; 40.30, 41.38, 41.16; 31.31, 31.46, 31.41.)

- **With VU1 on PCSX2's VU thread a compiled game takes 0.95 to 1.01 times
  the time of stock PCSX2 with its VU thread on:** three of the four games
  less than it (4%, 2% and 5% less), Gran Turismo 3 1.4% more. With VU1 on
  the CPU thread the same folders take 1.50, 1.13, 1.02 and 1.24 times that
  stock PCSX2's time in these turns, and 0.90, 1.00, 1.00 and 0.93 times the
  time of stock PCSX2 with VU1 on the CPU thread.
- **The step's criterion (ADR 0051) is met by three games and not by Gran
  Turismo 3,** which is 0.25 s behind in 18.5 s; where its time goes is
  below.
- **What a player sees and hears is the same.** The last picture and the
  sound at the last frame are the same in all twelve runs of Gran Turismo 3
  and in all twelve of Killzone, and the sound in all twelve of Jak and
  Daxter (nothing drawn): stock PCSX2 and compiled, with the thread and
  without. All thirty-six are their sessions at every fingerprint.
- **Agent Under Fire's runs with the thread are no longer its session,** as
  before, stock PCSX2's three and the compiled game's three: each of the six
  ends with another picture and another sound; its six without the thread
  end with the same. Its two times with the thread are of runs that differ.
- **Gran Turismo 3 was timed twice.** The measurement's script first had its
  folder count on 9,000 frames, having given its copy of the session 50
  frames a second by hand, where this game is shown at 60 and three minutes
  are 10,800 (the same slip as in 0.2's measurement, "As the release has
  it"): timed so, 18.72 s with the thread (18.69, 18.82, 18.64) against stock
  PCSX2's 18.40 s (18.11, 18.63, 18.45), 1.02, and 21.08 s against 20.87 s
  without. Counted on its 10,800 frames (the run it counted on the session
  at all 216 fingerprints compared), the row above. A user's folder is not
  open to the slip: the runtime writes a session's frames a second down
  itself.
- **With VU1 on the CPU thread nothing was lost:** 50.37 s for Jak and Daxter
  where 50.23 s before the step, 20.92 s where 20.83 s, 26.85 s where 26.79 s,
  40.95 s where 40.71 s ("Timed on Windows", in the chapter before), each
  within what two sets of turns differ by.

### Where Gran Turismo 3's time goes with the thread (2026-11-22)

One profiled run of each side with the thread on (`vut-01.ps1 -Parts
profile`): the compiled game's main thread 19.1 s, stock PCSX2's 18.8 s. With
VU1 on a thread of its own, what the main thread carries is the EE's and the
IOP's code and the core's devices. In seconds of the main thread:

| | The compiled game | Stock PCSX2 |
|---|---:|---:|
| The game's EE code (PCSX2's: its EE recompiler's) | 4.4 | 4.2 |
| The EE's event test | 1.8 | 2.0 |
| The IOP's code, with its stores into IOP memory | 2.8 | 2.4 |
| The EE's accesses to devices (the runtime's and the core's functions for them) | 0.7 | 0.2 |
| System instructions carried out by the runtime, and the provider's loop | 0.6 | 0.1 |
| The sound | 2.6 | 2.8 |
| The films' decoder (IPU) | 2.1 | 2.1 |

- **The compiled side takes more** for the IOP's code, for the EE's accesses
  to devices (while its films play, this game reads the IPU's registers in a
  loop, and compiled code goes through the runtime for them), for the system
  instructions and for the EE's code itself; and less for the event test and
  the sound. Net, 0.3 s of 18.8 s.
- **They are costs ADR 0046 listed,** two of them tried then and taken out
  for want of a gain (accesses to devices asking only where they may fault,
  an IOP block's way out). With VU1 on the main thread they were made up for
  there: the thread takes 2.43 s of this session off stock PCSX2's main
  thread and 2.16 s off the compiled game's, PS2Native's compiled micro code
  being the cheaper of the two.

### What a profile is worth when its run left the session (2026-11-22)

A folder counts its profile on a run again of a session (ADR 0045), and a
session of a game like Agent Under Fire played with the thread on cannot be
run again as itself. Measured the other way round (`vut-06.ps1`, parts
`copy`, `drift` and `timedrift`): a copy of Agent Under Fire's folder counted
once more on the same session as its folder above, but with the thread on in
the run it counts on, which left the session at frame 2,300 of its 9,000
(the other's run was the session at all 180 fingerprints compared). Its
timed session then, the thread on, three rounds in turns:

| The folder's counts are of | Rounds | Mean |
|---|---|---:|
| a run that was its session | 26.03, 26.14, 25.85 | 26.01 |
| a run that left its session at frame 2,300 | 25.39, 25.95, 25.66 | 25.67 |

No loss shows: the difference is the other way, and within what this game's
runs with the thread differ by (no two of them are the same run; the first
folder took 25.83 s in the turns above).

### A game's first session, with the thread (2026-11-22)

`vut-06.ps1`, part `timefirst`: the first sessions the maintainer played of
Gran Turismo 3 and of Jak and Daxter, from folders made from the disc alone
(the game's code interpreted where the game loads it from its data, the
micro code interpreted), the release tree's runtime, two rounds in turns;
seconds:

| | VU1 on the CPU thread | VU1 on PCSX2's VU thread | |
|---|---:|---:|---:|
| Gran Turismo 3's first session (8,678 frames) | 68.44 (68.26, 68.62) | 55.56 (56.03, 55.09) | 19% less |
| Jak and Daxter's (2,564 frames) | 41.56 (41.24, 41.88) | 28.23 (28.41, 28.05) | 32% less |

All eight runs are the session at every fingerprint, the micro code of both
vector units interpreted at once on two threads. (As 0.2 has them: 69.6 s
and 44.8 s. Stock PCSX2 with VU1 on the CPU thread takes 20.8 s and 13.1 s;
with its VU thread on it was not timed on these.)

### Where the step stands, and what is put to the maintainer (2026-11-22)

- **Built, tested and measured;** in no folder of the maintainer's and in no
  release, and not committed.
- **Not tried:** a game in a window on Linux with the thread (inside WSL its
  window would have come up on the maintainer's screen; without a window the
  thread was run and timed there); any game but the five; the maintainer's
  own play.
- **Left as it is:** what in Agent Under Fire depends on the thread; Gran
  Turismo 3's 1.4%; the Linux profile of play, which a release makes again.
- **Put to the maintainer:** whether it is committed and pushed; whether
  their seven game folders get these programs (each compiles its game
  again); and whether the next release, 0.3, is prepared with it, after they
  have played with it or at once.

### The maintainer's answers (2026-11-22, ADR 0052)

"1. Yes", "2. Yes", "3. Yes", and "Do whatever needs doing from your side
(from your "Not done" category)":

1. **The step is committed and pushed.**
2. **The maintainer's seven game folders get these programs,** the release's
   own, made from 0.3's tree, each compiling its game again before it next
   starts.
3. **0.3 is prepared with it:** both downloads from the committed and pushed
   tree, the runtime's profile of play made again on each system, each
   download tried, a draft on GitHub that the maintainer publishes. The
   session had recommended it after the maintainer had played with the step;
   their answer is read as now, the draft leaving them free to play first.
   The version is 0.3 (`version.txt`).
4. **What the session had not done is done** (below, as it is done): its last
   edits carried into the Linux tree and the website looked at again (it
   renders as before, the changed passages where they belong); the Linux
   runtime's profile of play made again with the thread; and a game in a
   window on Linux with the thread.

## 0.3 (ADR 0052)

### Committed and pushed (2026-11-22)

At the maintainer's "1. Yes": the step, this log, ADR 0052 and the version,
0.3, in the commit `d10604d`, pushed.

### The maintainer's game folders given 0.3's programs (2026-11-22)

At their "2. Yes", from the release's own programs (below), the wizard's own
way, as for 0.2 (`build\measure\folders-03.ps1`, `folders-02.ps1`; inside WSL
the scratch `release-03.sh theirs`):

- **Their PS2Native folders made again** from the tree released, on Windows
  (`build\kit`) and inside WSL (`~/ps2n/build/PS2Native`), their games left
  as they were.
- **A trial first,** on the copy of the Jak and Daxter folder kept for it:
  brought up to date, compiled again (56 s), 900 frames of a session the
  session at every one of 18 fingerprints.
- **The six folders on Windows,** each the same way, its memory cards copied
  aside first and the same bytes after: Jak and Daxter compiled again in
  56 s, Killzone in 123 s, Silent Hill 3 in 98 s, Gran Turismo 3 in 24 s,
  Agent Under Fire in 103 s, 007 - Agent Under Fire in 352 s. The start of
  one of each folder's sessions run again with its new programs is the
  session at every fingerprint compared (18 of them each; Silent Hill 3's 90
  frames, 1); asked again, the wizard says "Up to date" and changes nothing;
  nothing is left to compile. None has counts yet, so none counts again.
- **The one inside WSL,** Jak and Daxter: brought up to date and compiled
  again in 27 s (128 files at ten at a time), 600 frames of its longest
  session the session at every one of 12 fingerprints, its memory cards the
  same bytes after; asked again, up to date.

### 0.3 prepared (2026-11-22)

At their "3. Yes", from `d10604d`, as 0.2 was (`build\measure\release-03.ps1`;
inside WSL the scratch `release-03.sh`, a copy of which is kept as
`build\measure\release-03-linux.sh`):

- **The runtime's profile of play made again on each system** from the tree
  released, the runs that are play with VU1 on PCSX2's VU thread, Agent Under
  Fire's without: on Windows the seven runs of `build\pgo\training-vut.txt`
  (475 s, 5,105 functions); on Linux the same seven from the Linux
  measurement's folders, each brought up to date by that tree's wizard and
  compiled again first (Agent Under Fire's nine executables in 611 s at ten
  at a time), in 1,168 s, 4,763 functions. Every run of a session was the
  session at every fingerprint compared. 0.2's profiles are kept beside them
  (`runtime-windows-02.profdata`, `runtime-linux-02.profdata`).
- **Every test passes in the trees the downloads are made from,** none
  skipped: on Windows 541 of the 544 (the three comparisons of
  `dma/vif/stcycl` not run), on Linux 540 of 543 likewise, and 543 of 543 in
  Linux's development tree.
- **The downloads:** `PS2Native-0.3-windows-x64.zip`, 115,257,596 bytes,
  SHA-256 `5e646b4f6ebce5bb0e1596fe039812a57c8945d597b5b0289bd48b43225fa67d`;
  `PS2Native-0.3-linux-x64.tar.xz`, 144,293,140 bytes, SHA-256
  `7ddad1842833d93f23fcc0fd239563cb7d644d7f9ff370d35096df2b5821bce3`. Each
  folder's licences name the commit, and say that PCSX2's core in it carries
  PS2Native's change number 1, with the patch in `licences/PCSX2-changes`.
- **Each tried unpacked elsewhere,** with nothing but the system on the
  path: its runtime reads Silent Hill 3's `.chd`; its wizard makes Jak and
  Daxter from its disc image with every default (16 s on Windows, 12 s on
  Linux, the game's code to be met in its first session), and asked again
  finds it up to date; the maintainer's session `20261119-110909` run again
  whole from that folder, as a first session (58.6% of the EE's cycles
  interpreted), is the session at every one of its 167 fingerprints (282 s on
  Windows, 215 s on Linux).
- **A game's folder made with 0.2 brought up to date,** on each system: a
  copy of the Jak and Daxter folder 0.2's own download made, given 0.3's
  programs by 0.3's wizard ("Made with PS2Native 0.2. Brought up to date
  (PS2Native 0.3)"), compiled again by its own `ps2n-remake` before it plays
  (10 s and 7 s, 77 files), the start of that session run again the session
  at every fingerprint compared (18 and 12), and, asked again, up to date.
- **The release's runtime timed again,** VU1 on PCSX2's VU thread on both
  sides, two rounds in turns, the same folders as in "Timed on Windows, as a
  release would have it" with the release's runtime
  (`build\measure\release-03-time.ps1`; inside WSL `vut-01.sh time`, Jak and
  Daxter's folder there); seconds:

  | | Stock PCSX2, its VU thread on | The compiled game, VU1 on PCSX2's VU thread | Times its time |
  |---|---:|---:|---:|
  | Jak and Daxter | 33.74 (33.90, 33.58) | 32.61 (32.97, 32.24) | 0.97 |
  | Gran Turismo 3 | 18.37 (18.26, 18.48) | 18.42 (18.22, 18.61) | 1.00 |
  | Agent Under Fire | 26.82 (26.98, 26.66) | 25.54 (25.45, 25.63) | 0.95 |
  | Killzone | 32.99 (32.82, 33.16) | 31.07 (30.68, 31.46) | 0.94 |
  | Jak and Daxter under WSL 2 | 35.90 (35.78, 36.02) | 35.50 (35.41, 35.59) | 0.99 |

  As the three rounds with the runtime before it, to within the rounds.
  Every run is its session at every fingerprint but Agent Under Fire's, whose
  runs with the thread are not one run, stock PCSX2's as the compiled game's.
  These are the numbers 0.3's notes give.
- **A game in a window on Linux with the thread,** inside WSL on this
  computer, the window on the maintainer's screen for its 28 seconds: a copy
  of the maintainer's Linux Jak and Daxter folder, brought up to date as
  above, its runtime started with the folder's own settings, muted, for
  1,500 frames. VU1 on PCSX2's VU thread as PCSX2 has it by default there
  (all 129,017 of its runs), drawn on OpenGL, none of the micro code
  interpreted, 56.51 frames a second where the console shows 59.94 (inside
  WSL, as before, a little under the console's pace); the session's record
  says `vu-thread on`. Run again without a window, with VU1 on the CPU thread
  and with the thread on, it is the session at every one of its 30
  fingerprints both times.
- **The draft:** a pre-release on GitHub, "PS2Native 0.3", its tag `v0.3`
  to be made on `d10604d` when it is published, with both downloads and its
  notes (`build\release\notes-0.3.md`), which say against which stock PCSX2
  each speed figure is, that Agent Under Fire's run with the thread on is not
  the same twice, and how a game made with 0.1 or 0.2 is brought up to date.
  It is published at the maintainer's word; until then the website's
  downloads and the README stay 0.2's.

### 0.3 published (2026-11-22)

The maintainer's answers to "Publish 0.3?" and "Then the website and the
README moved to 0.3, and the record committed and pushed?": "1. Publish",
"2. Yes".

- **Published** at 21:26 UTC (`gh release edit v0.3 --draft=false`), a
  pre-release, the tag `v0.3` made on `d10604d`, both downloads as they were
  made (GitHub gives their sizes as 110 MB and 138 MB).
- **The website's downloads moved to 0.3:** the section's title, text,
  buttons, file names, sizes and SHA-256s, the hero's button and line, the
  page's descriptions and its closing words; the roadmap has "0.3, the third
  release", and its "VU1 on a thread of its own" gives the numbers 0.3's notes
  give; the platforms' notes name 0.3. The README's Download and Status the
  same.

## PCSX2 2.9.189 tried (ADR 0053)

### What PCSX2 changed since the pinned version (2026-11-22)

At the maintainer's "Do 2" (ADR 0053), PS2Native was built and tested on PCSX2
v2.9.189 (`5977c525`, 2026-11-21), the newest when they were asked, nineteen
nightly versions after the pinned v2.9.170 (`a886f8ef`, 2026-11-10). PCSX2's
39 commits between the two were read in a clone of PCSX2 in the build tree
(`build\pcsx2-2.9.189`, its last 300 commits). Most are its renderers'
(depth buffers as targets and depth feedback in the Vulkan renderer, the
texture cache's choice of a target, Direct3D 12 and Metal), its interface's
(the big-picture interface's controller settings, the achievements' sidebar),
its game database's (699 lines; none of the five games' entries, nor those of
the maintainer's three untried games) and its translations'. What reaches
what PS2Native follows:

- **The count register** (`recMFC0`, `pcsx2/x86/iCOP0.cpp`), from v2.9.173,
  PCSX2's pull request 15187, its correction of the maintainer's issue 15186:
  a 32-bit addition, nothing carried into EntryHi.
- **`VURegs::nextBlockCycles`** (`pcsx2/VU.h`), from v2.9.174: 32 bits again,
  "an offset, not an absolute cycle" (save states of earlier versions refused).
  microVU writes it 32 bits wide, as before; its macro mode still reads 64 bits
  there (`xSUB(rax, ptr64[&VU0.nextBlockCycles])`, `microVU_Macro.inl`): the
  field and the four bytes of padding after it, which nothing writes.
  (*Corrected on 2026-11-23:* there is no padding after it. The four bytes
  that read takes past the field are the low half of `Mem`: "The 64-bit read
  of nextBlockCycles", below.)
- **microVU's XGKICK under the "XGKick Sync" game fix** (`microVU_Lower.inl`),
  from v2.9.174: the cycle it began at kept in 64 bits. PS2Native's VU provider
  refuses that game fix, so nothing follows from it.
- **PCSX2's VU1 interpreter** (`VU1microInterp.cpp`), from v2.9.174: its
  stalls counted against a 64-bit cycle. PS2Native follows microVU; only the
  tests' `stock-interp` runs have that interpreter.
- **The IOP recompiler's JR and JALR** (`rpsxJR`, `rpsxJALR`,
  `pcsx2/x86/iR3000Atables.cpp`), from v2.9.183, PCSX2's pull request 15198,
  which closed the maintainer's issue 15192 (ADR 0023): the jump's target kept
  in a host register of the IOP's own kind, so a delay slot that gives up every
  host register no longer loses it.
- **Its Windows dependencies:** DirectX-Headers and the Agility SDK 1.620.2,
  its CMake asking for DirectX-Headers 1.620.1 or later; Qt the same 6.12.0.
  Its Linux dependencies did not change.

### The branch (2026-11-22)

A git worktree beside the repository, `..\ps2n-pcsx2-189`, on a branch of its
own, `pcsx2-2.9.189`, from `4126455`; inside WSL the same as
`~/ps2n-pcsx2-189`. There the submodule is moved to `5977c525`, and on
Windows `deps\windows-x64` is PCSX2's rolling dependency package of
2026-11-21 (SHA-256 `c74f3608e7aba8f10aea7b71e829667de2d282ab1d98ca4e8ba04749697a4da6`,
the digest GitHub gives for it); inside WSL `~/ps2n`'s dependencies are used.
The main tree and its build trees are as 0.3 left them. PS2Native's changes,
ten files, nothing committed (`build\measure\p189.patch`):

- `runtime/include/ps2n/pcsx2_layout.h`: `nextBlockCycles` an `int32_t`,
  which the build's check against PCSX2's own structure holds
  (`runtime/pcsx2_check.cpp`).
- `runtime/ee_provider.cpp`: where microVU's macro mode reads 64 bits of it,
  the field zero-extended, which is what that read gives. The values
  PS2Native's VU provider writes there are never negative, so it gives what
  it gave. (*Corrected on 2026-11-23:* that read gives the field and the low
  half of `Mem`, not the field alone: "The 64-bit read of nextBlockCycles",
  below.)
- `runtime/include/ps2n/ops_cop0.h`: MFC0 of the count register a 32-bit
  addition. `tests/programs/countcarry.s` now expects "EntryHi moved by 0"
  under every configuration, and its known difference under PCSX2's
  interpreter is gone (`tests/programs-known-differences.cmake`);
  `host/selftest.cpp`'s note follows.
- `core/include/ps2n/r3000a.h`: the refusal of a JR or JALR whose delay slot
  gives up every host register taken out. PS2Native's IOP provider and the
  code it compiles already take the target before the delay slot, as the
  corrected recompiler does. The unit test that held the refusal holds the
  pair carried out (`tests/unit/core_tests.cpp`), and the IOP self-test's
  random programs include such pairs now (`host/selftest_iop.cpp`), so its
  capture for `selftest/iop-compiled` is made again on each system.

PS2Native's own change to PCSX2 (`patches/pcsx2/0001-…`) applies to v2.9.189
as it is. The runtime's profile of play, made with v2.9.170, is taken as it
is: the compiler sets aside what it has of 23 functions whose code changed, all
of them in PCSX2's Vulkan renderer and texture cache. A release on v2.9.189
would make the profile again, as every release does.

### Built and tested (2026-11-22)

`build\measure\p189-01.ps1` on Windows, `p189-linux.sh` inside WSL (a copy
kept as `build\measure\p189-linux.sh`):

| Tree | Built in | Tests |
|---|---:|---|
| Windows, development | 258 s | 543 of 543 |
| Windows, the one a release is made from | 393 s | 541 of 544: the three comparisons of `dma/vif/stcycl` disabled, as in 0.3's |
| Linux, development | 474 s | 543 of 543 |
| Linux, the one a release is made from | 264 s | 540 of 543: the same three disabled |

None skipped: the counts 0.3's trees give. The IOP self-test's capture made
again in 29 s on Windows, 25 s on Linux. `programs/stock-interp/countcarry`
passes as an ordinary test now, where it was an expected difference.

### The maintainer's sessions played back (2026-11-22)

The folder for others made from the Windows tree (`kit.ps1 -Out build\kit189`;
inside WSL `kit.sh`), and with it, as a user's computer would have it
(`build\measure\p189-02.ps1`):

- **A game made fresh:** its wizard made Jak and Daxter from its disc image
  with every default in 23 s, and asked again, found it up to date. The
  maintainer's session `20261119-110909` run again whole from that folder, as
  a first session, is the session at every one of its 167 fingerprints
  (330 s).
- **0.3's measurement folders brought up to date:** copies of the five
  folders 0.3's timing used (`build\measure\kit15\games`: the VU thread step's
  programs on PCSX2 v2.9.170, each with its own counts but Silent Hill 3's),
  given the new programs by the new wizard and compiled again by their own
  `ps2n-remake` before they play: Jak and Daxter 128 files in 86 s, Gran
  Turismo 3 128 in 41 s, Agent Under Fire 221 in 163 s, Killzone 138 in 108 s,
  Silent Hill 3 128 in 100 s. Inside WSL the Linux measurement folder of Jak
  and Daxter likewise, 128 files in 160 s.
- **Each game's timed session run again whole,** stock PCSX2 and the compiled
  game, from the folder on v2.9.170 and from its copy on v2.9.189, VU1 on the
  CPU thread and then with PCSX2's VU thread on (Agent Under Fire not with the
  thread: its runs with it do not repeat). Inside WSL, Jak and Daxter's: all
  eight runs the session at every one of its 167 fingerprints, the EE's
  cycles the same on both versions (41,554,654,904), and with the thread on
  all 27,162,857 of VU1's runs on PCSX2's VU thread on both. On Windows every
  run likewise:

  | Game | Session | Fingerprints | Runs | The session at every one |
  |---|---|---:|---:|---:|
  | Jak and Daxter (nothing drawn) | `20261119-110909` | 167 | 8 | 8 |
  | Gran Turismo 3 | `20261118-095532` | 173 | 8 | 8 |
  | Agent Under Fire | `20261117-185759` | 180 | 4 | 4 |
  | Killzone | `20261117-221825` | 186 | 8 | 8 |
  | Silent Hill 3 | `20261118-171819` | 1 | 8 | 8 |

  The compiled games' EE cycles are the same on both versions, to the cycle
  (Jak and Daxter 41,554,654,904, Gran Turismo 3 42,919,556,668, Agent Under
  Fire 53,078,292,439, Killzone 54,847,762,075). Silent Hill 3's session is a
  few seconds long, one fingerprint: it says little. Not a timing: one run of
  each, the computer busy with the other system's work meanwhile.

The kit's runtime started from the kit's own `runtime` folder with `-help`
says it cannot load `ps2n-game.dll` (`.so` on Linux): there is no game there.
0.3's download says the same; from a game's folder it answers, and says that
PCSX2's core in it has PS2Native's change 0001.

### Where it stands, and what is put to the maintainer (2026-11-23)

On PCSX2 v2.9.189, with the branch's ten changes, PS2Native passes every test
it passes on v2.9.170, on both systems; a game's folder is made and brought up
to date as before; and the maintainer's sessions run again on it are the
sessions at every fingerprint, stock PCSX2's runs and the compiled games', with
VU1 on the CPU thread and on PCSX2's VU thread, as on v2.9.170. Nothing was
timed.

Moving would take: the submodule moved to v2.9.189 and the branch's changes
into the main tree; PCSX2's newer Windows dependency package in `deps` (and
`docs/poc-log.md`'s record of it); and the places that name v2.9.170 as the
version PS2Native is built on brought up to date (52 files name it, 35 of them
code and tests whose notes say which PCSX2 a semantic follows; the logs and
decisions keep it where it was true). A release on it makes its profile of
play again and is timed, as 0.3 was. Put to the maintainer: whether PS2Native
moves to v2.9.189.

### Moved (2026-11-23)

The maintainer's answers: "1. Yes", "2. Yes", "3. I will, after. Make sure
they're all ready" (ADR 0054). In the main tree (`build\measure\p189-03.ps1`):

- **The branch's ten changes** applied (`build\measure\p189.patch`, the patch
  the Linux worktree had); **the submodule** moved to v2.9.189 (`5977c525`,
  fetched from the clone in the build tree); **PCSX2's dependency package of
  2026-11-21** in `deps\windows-x64`, the earlier one kept as
  `deps\windows-x64-2.9.170`, its archive beside it.
- **The version named where PS2Native says which PCSX2 it follows:** v2.9.189
  in the notes of 26 files (the code's, the README's, the website's), in the
  tests' notes on what stock PCSX2 gives, in the execution model's two lists
  of rules and in what it says the IOP provider does not carry out, in
  `docs/poc-log.md`'s record of the dependency package and in
  `docs/site/README.md`. The logs and decisions keep v2.9.170 where it was so.
- **Both trees built again and tested:** the development tree in 234 s, 543
  of 543; the IOP self-test's capture made again (19 s); the tree a release is
  made from in 272 s, 541 of 544, the three comparisons of `dma/vif/stcycl`
  disabled as before. None skipped. (Both were built again whole after the
  commit: below.)
- **Committed and pushed** at the maintainer's "2. Yes" (`6bc8a40`).
- **Inside WSL** (`build\measure\p189-move.sh`): `~/ps2n` at the commit, its
  PCSX2 at v2.9.189 (fetched from the worktree's clone of it); its Linux
  dependencies as they were. The development tree 543 of 543, the IOP
  self-test's capture made again, the tree a release is made from 540 of 543
  (the same three disabled); none skipped.
- **ADR 0053's worktrees and branch removed** on both systems, once the main
  trees had everything of them (on Windows its two links to the main tree's
  LLVM and Qt sources taken away first, by themselves).
- **The module version, found missing the same afternoon:** the move changed
  what a module of compiled code and the runtime share, the place of what
  follows `VURegs::nextBlockCycles`, but not `kGameModuleVersion`. At 32 bits
  the field follows `clipflag` directly, so `Mem`, the address of the VU's
  memory, and everything after it are eight bytes nearer: byte 1200 of the
  structure, where 1208 (PS2Native's description of both versions, compiled
  and printed; the build's check holds each to its PCSX2). `pcsx2_layout.h`'s
  comment had said the field had four bytes of padding after it, which is why
  the version was left. A copy of the maintainer's Jak and Daxter folder, its
  modules compiled by 0.3, given the new runtime for a measurement, stopped
  within 300 frames (with VU1 on PCSX2's VU thread and without; stock PCSX2
  from the same copy ran on). With this morning's runtime beside the libraries
  it was built with, those modules stopped the same way
  (`build\measure\jakmix.ps1`), so it was the modules, not the libraries. The
  runtime should have refused them. No folder of the maintainer's met it: a
  folder brought up to date compiles its game again before it next plays. The
  version is 5 since (`runtime/game_module.h`).

### The tree a release is made from, built again whole (2026-11-23)

The wizard of the maintainer's PS2Native folder, made again from that tree,
crashed (heap corruption, 0xC0000374) on all three new games: at or after its
settings step, Resident Evil – Code: Veronica X's folder made before it did,
the other two leaving empty folders. 0.3's own wizard took the same disc
through its settings step without a fault, the new one crashed there on Jak
and Daxter too, and the wizard built the night before in ADR 0053's worktree
had made Jak and Daxter whole. The cause was the build, not PCSX2: swapping
the dependency package under the existing trees recompiled only what PCSX2 or
PS2Native had changed (ninja does not track the package's headers, and 7-Zip
gives its files the archive's dates, older than the objects), so the trees
mixed objects compiled against both packages. The tests still passed; the
wizard did not. Windows' crash dumps, read with dbghelp
(`build\measure\dumpstack.ps1`), showed the corruption found when one of the
wizard's group boxes was deleted at a change of step.

Built again from nothing with its settings (`build\measure\p189-06.ps1`), the
tree passes 541 of 544 again; the development tree, cleaned and built again,
543 of 543. (A `cmake --build --target clean` had lost the release tree's
settings, and the build after it had made a default tree; that one went
nowhere.) The new wizard then takes Secret Agent Clank and Jak and Daxter
through its settings step without a fault. The maintainer's PS2Native folder
was made again from that tree; the three folders the crashed runs had left in
its `games` were removed, and the crash dumps Windows had kept of them.
Nothing in the commit changes: no binary is in the repository.

### The maintainer's three new games made ready (2026-11-23)

Each made by the wizard of their PS2Native folder (`build\kit`) from its disc
image with every default, as they would make it (`build\measure\games3.ps1`):

| Game | Serial | Made in | PCSX2's patches |
|---|---|---:|---|
| Resident Evil – Code: Veronica X | `SLUS-20184` | 43 s | its widescreen patch, applied; three other groups, not |
| Secret Agent Clank | `SCUS-97623` | 58 s | none |
| SSX Tricky | `SLUS-20326` | 61 s | none; PCSX2's game database rounds its EE's FPU to nearest |

They are the first discs from the USA PS2Native has run, on the maintainer's
European BIOS. Their folders are as the wizard made them; each was checked on
a copy (`build\measure\kit-new3`):

- **Played as its launcher plays it** (its own settings: a window, Vulkan,
  VU1 on PCSX2's VU thread), muted, out of sight, 5,400 frames, a controller
  script pressing START and then CROSS every 300 frames
  (`build\measure\press-start.pad`): each ran to its end. Its first session
  interpreted what a first session does (the IOP's code; Secret Agent Clank's
  code it loads from its data, 4.7% of the EE's cycles, as Gran Turismo 3's);
  the folder's own compile took it in (9, 58 and 10 s); the second session ran
  on compiled code, the notice "code met for the first time" in none of its
  half seconds.
- **Pictures** (no window, every 450 frames): Resident Evil – Code: Veronica X
  from its memory card notice through its logos, its intro film and title
  screen to a new game's opening text; Secret Agent Clank through its logos
  and title screen to its main menu, then a notice that a new game needs a
  memory card (the run has none); SSX Tricky through its intro film and title
  screen, the choice of rider, event, difficulty and venue, to a race's
  loading screen.
- **Against stock PCSX2** (same-as-stock, the first 1,800 frames, the same
  input): Resident Evil – Code: Veronica X and SSX Tricky the stock run at
  every sync point (SSX Tricky's 11,370,788), with the same picture and sound
  hardware. Secret Agent Clank at the same place at the same time at every
  sync point, and in every register but one: VU0's FBRST, from sync point
  2,623,746 on, `0x404` in the stock run and `0` in the compiled one, as in
  Agent Under Fire (docs/game-log.md, "G13"). The game resets VU0 and VU1 the
  way Sony's library does while the register's two D-bit enables are set, and
  PS2Native follows the console there (ADR 0005). Written out on both sides at
  that sync point and at the run's last (`build\measure\syncdetail.ps1`), it
  is the only register that differs.

### The 64-bit read of nextBlockCycles (2026-11-23)

Found while looking for why the module version had not changed ("Moved",
above). Since v2.9.174 PCSX2's `VURegs` has `u32 clipflag; s32
nextBlockCycles; u8* Mem;`, the field at byte 1196 and `Mem`, the address of
VU0's memory, at 1200. In v2.9.170 the field was 64 bits, at 1200 after four
bytes of padding, and `Mem` at 1208. These offsets come from PS2Native's
description of both versions, compiled and printed; the build's check holds
each to its PCSX2 (`runtime/pcsx2_check.cpp`, `clipflag`, `nextBlockCycles`,
`Mem`, `Micro`).

microVU's macro mode reads 64 bits at the field in two places (`COP2_Interlock`
and `mVUSyncVU0`, `pcsx2/x86/microVU_Macro.inl`, the same lines in both
versions). Where PCSX2's VUSyncHack or FullVU0SyncHack game fix is on, it
subtracts them from how far the EE is ahead of VU0 (`cpuRegs.cycle` and
`VU0.cycle`, both 64 bits) and compares the whole result with 4, to decide
whether VU0 runs on before a COP2 instruction. In v2.9.170 that was the field.
In v2.9.189 it is the field with the low half of `Mem` as its high half.
Unless that half is zero, the comparison then comes out the same whatever the
cycles: always under 4 where the half is below 2^31, never where it is above.
So it depends on where the system put PCSX2's memory. That is a defect of
PCSX2's since v2.9.174, in how its recompiler reads the field, not in what it
computes with it.

PS2Native's runtime subtracts the field alone, zero-extended (`Cop2Prologue`,
`runtime/ee_provider.cpp`). That is what v2.9.170's code gave, not what
v2.9.189's gives. It was written so on the belief that the four bytes after
the field were padding nothing writes; the comments now say what is there,
and the code is as it was.

Which games: PCSX2's game database gives VUSyncHack to 25 entries and
FullVU0SyncHack to 3, and none of them is one of the maintainer's eight games
(`SLES-50539`, `SCES-50294`, `SCES-50361`, `SCES-52004`, `SLES-51434`,
`SLUS-20184`, `SLUS-20326`, `SCUS-97623`). No test program has an entry in
it, so no test and no session has run that path on either side. Put to the
maintainer: whether PS2Native reads the field as v2.9.189 does (as it
reproduced the count register's carry, ADR 0013) or keeps the field alone,
and whether PCSX2 is told, which is theirs to do (ADR 0010).

Where the system put that memory, as PCSX2's log of three runs here gives it
(the area that holds the EE's, the IOP's and the VUs' memory): VU0's and
VU1's memory began at `0x0000022511000000`, `0x0000012311000000` and
`0x000002AB94740000`. So that half was below 2^31 in two runs and above it in
the third: in stock PCSX2 v2.9.189, under those game fixes, the comparison
would have come out one way in two of the runs and the other way in the
third.

Decided the same day (ADR 0056, "Agree"): PS2Native keeps the field alone,
listed in the execution model's "What is not reproduced". Telling PCSX2 is
the maintainer's.

## The pace a session kept, and the notice for any new code (ADR 0055)

### Built (2026-11-23)

At the maintainer's answers (ADR 0055), in `host/main.cpp`:

- **The pace written down** (`KeepPace`): for a session in the window in
  `pace.txt` beside its `input.txt`, and for any run in the file `-pace`
  names (`game.ps1 -Pace`; `PACE` in `tests/guest_test.cmake`). Every 300
  frames a line: the frame; the seconds since the first frame; the frames a
  second over the stretch; its longest frame on the CPU thread; the longest
  frame PCSX2 showed (its performance figures' maximum over each half second,
  read every 30 frames); what the game itself drew a second, at the console's
  pace; and the part of the EE's cycles, of the IOP's blocks and of the vector
  units' blocks an interpreter carried out. What the game drew is PCSX2's count
  of the game's new pictures (`PerformanceMetrics::GetInternalFPS`) to each
  frame shown (`GetFPS`), over the same half second, averaged over the stretch
  and multiplied by the console's frames a second, so that a run without a
  window says it too; -1 where PCSX2 cannot tell. The run's report gives the
  worst: the stretches under 99% of the console's frames a second, the
  slowest, the longest frames and the fewest pictures the game drew, each
  with where.
- **The notice for any new code** (`WatchNewCode`): shown when in the last
  half second the EE interpreted any instruction but the BIOS's at boot, or
  the IOP or a vector unit any block; still for five seconds, at most once a
  minute. The report's line says in how many half seconds such code ran, the
  most of each processor's work in one, and how often the notice was shown.
- **The module version** 5 (`runtime/game_module.h`; "Moved", above).

Every test passes: on Windows 543, and 541 with the same three disabled; on
Linux, inside WSL, 543 and 540; none skipped.

### Jak and Daxter's session run again with its pace (2026-11-23)

The maintainer's session of 09:47 UTC (44½ minutes, "laggy as hell,
specially during boss fight"; then "the boss fight was laggy even when
playing complied") was run again whole from a copy of their folder brought up
to date (`build\measure\jaklag`, `jakpace.ps1`). It ran as played (VU1 on
PCSX2's VU thread, Vulkan at three times the console's resolution), with
`-pace`, and was the session at every one of its 3,205 fingerprints, in 563
s.

What the game itself drew a second, at the console's 59.94:

- **Minutes 1 to 38:** 60 in every minute (one stretch of 300 frames at 51.9,
  at minute 31.8).
- **Minute 39.4 to the end:** about 30, in bursts of 15 to 30 seconds (minutes
  40.2 to 40.6, 41.0 to 41.5, 42.0 to 42.6, 44.0 to 44.5), and 35 to 50
  between them; minute 43 at 59.

Of the 534 stretches:

| Pictures a second | Stretches |
|---|---:|
| 59 or more | 484 |
| 50 to 59 | 21 |
| 40 to 50 | 4 |
| 30 to 40 | 15 |
| under 30 | 10 (the boot's two, the intro's one, seven in those bursts) |

The emulation never fell behind: no stretch ran slower than 2.7 times the
console's pace. Nothing interpreted weighed: at most 0.205% of the EE's
cycles in a stretch.

The game's settings enable PCSX2's patch "NTSC Mode", which shows this
European game at 60 frames a second where a European console shows it at 50.
A picture so has a sixtieth of a second of the console's time; where one
takes longer, the game shows it for two frames, 30 a second. That is the
boss fight's lag: the game's own, in the console's time as PCSX2 counts it,
which the compiled game counts as stock PCSX2 does. Stock PCSX2 was not run
on the session.

### The window check (2026-11-23)

Copies of two folders were given the new runtime and run in a window on the
measurement's hidden desktop, muted, 3,600 frames each, with the START and
CROSS script (`build\measure\pacecheck.ps1`).

- **Secret Agent Clank, as the wizard made it (never played):**
  - Pace: 59.87 frames a second where the console shows 59.93; its first
    stretch, its start, at 59.14.
  - New code: met in all 119 half seconds. It is its first session: up to
    10.1% of the EE's cycles, and all of the IOP's and the micro code's
    blocks, none of them compiled yet.
  - The notice: shown once (the run lasted a minute).
  - The game drew about 30 pictures a second in its menus, which is its own
    rate.
- **Jak and Daxter's copy:**
  - Pace: 58.37 frames a second; its first two stretches, its start, at 49.5
    and 54.5.
  - New code: met in 113 of 119 half seconds, at most 0.04% of the EE's
    cycles. The script took the game where the maintainer's sessions had not.
  - The notice: shown once.

Each session's `pace.txt` was written beside it, 12 lines. It could not be
read while the session ran ("being used by another process": the C runtime's
`fopen_s` opens it unshared), so the runtime now opens it with
`FileSystem::OpenSharedCFile`, letting others read. Built again with that
(`build\measure\p55-03.ps1`), both sessions' files were read while they ran,
and each run was otherwise the same as before, to the EE cycle (17,707,512,539
and 18,149,644,064). The three games the maintainer has not played yet were
then brought up to date from that tree, each compiling its game again (39,
54 and 58 s).

### Code Jak and Daxter keeps interpreting (2026-11-23)

The run again of the maintainer's session used modules compiled from
everything the folder's sessions met, that session among them
(`captures\merged.txt`). It still interpreted EE code in 427 of its 534
stretches: none in minutes 13 to 20, at most 0.205% of the EE's cycles in
one.

It wrote a capture of 1,006 pieces of code; its session's had 4,162:

- 531 of them are in the folder's capture word for word, so the folder's
  compile had taken them in.
- The other 475 are not, although the run is the session.

So part of what Jak and Daxter loads from its data stays interpreted however
often its folder compiles. Why has not been looked for. With the notice for
any new code, a session of it would show the notice about once a minute
through most of its length. Put to the maintainer, who made finding out why
the next step (ADR 0056: "2. Yes").

### The maintainer's answers (2026-11-23)

ADR 0056: "1. Ok 2. Yes 3. Agree 4. Commit and push."

- Their Jak and Daxter folder is to play the game at a 130% EE cycle rate,
  brought up to date so that its next session writes its pace down.
- Why part of Jak and Daxter's loaded code stays interpreted is the next
  step.
- PS2Native keeps `nextBlockCycles` alone.
- Their other earlier folders keep their programs until then (not answered,
  as recommended).

### Why Jak and Daxter's loaded code stays interpreted (2026-11-23)

Looked for the same afternoon, at the maintainer's word (ADR 0056, "2. Yes").

The runtime captures the code a game runs outside its executables in two
ways:

- **A block run where no image has compiled code** ("outside its executable,
  where nothing was compiled").
- **The words over a compiled function's whole range,** where that function
  is in memory's place but memory holds other words ("in the place of the
  function").

The recompile puts every piece captured outside the executable into one image
of its own, a word at each address (`codeOutside`,
`recompiler/src/analysis.cpp`). Where two pieces disagree, "the first is
kept": the piece with the lowest start. That image has no variants. Each of
the executable's functions can have up to 253 versions, chosen at run time by
what memory holds; the code outside it can have one.

Jak and Daxter puts different code at the same addresses as it goes through
its world. Here is each folder's capture, translated as its compile
translates it, into a scratch folder (`build\measure\outside-conflicts.ps1`):

| Folder | Sessions | Pieces captured | Code outside the executable | Words captured with another value |
|---|---:|---:|---|---:|
| Jak and Daxter | 15 | 65,322 | 9,356 functions, 447,935 instructions | 1,006,464 notes at 83,085 addresses |
| Gran Turismo 3 | 2 | 26,274 | 6,297 functions, 158,869 instructions | 0 |
| Killzone, Silent Hill 3 | 3, 7 | 9, 8 | 2 functions, 24 instructions each | 0 |
| Agent Under Fire (two folders) | 1, 1 | 1, 4 | none | 0 |

Gran Turismo 3 loads its code from its data too, and leaves it where it put
it.

In Jak and Daxter, every version at those 83,085 addresses (about 330 KB)
but the first runs interpreted:

- it is captured again at the end of each session;
- it makes the folder compile after the session, for nothing. Its own log
  has a compile after nearly every session since 2026-11-21.

So its captures grow with every session.

Compiling every captured version would not settle it. A piece "in the place
of the function" holds the whole range of the function compiled there
before, most of it memory around the code that ran:

- At `0x011a13e4`, the busiest start, 419 versions were captured, 417 of
  them 752 words long.
- By their first eight words they fall into 16 groups, most of which are not
  code at all: zeros, colours, tags for the graphics hardware.
- Within the largest group, only the first 59 words agree.

All the pieces together hold 1.65 million words, against the 0.45 million
instructions compiled outside the executable now. Put to the maintainer: how
to fix it.

## Code run outside an executable, every version compiled (ADR 0057)

### Built (2026-11-23)

At the maintainer's "Yes implement the recommendation" (ADR 0057):

- **What is captured.** A block the interpreter runs outside the executable,
  the BIOS's files and the executables a program loads itself, where no
  compiled code ran it, goes into the capture as a `[[block]]`
  (`RunRecBlock`; `host/main.cpp`). It holds the words the runtime compares
  with memory before compiled code runs that block: from its start to where
  the scan for its end stopped, past a block PCSX2 cut short there. Where
  memory held other code at the same address at other times, every version
  is captured.
  - Before, such code was captured as the words over the whole range of the
    compiled function in its place (`[[code]]`), most of it memory around the
    code that ran, and only one version a run.
- **What is compiled** (`codeOutside`, `ps2n-recomp compile --outside`):
  - The first image of code run outside the executable is what it was: every
    `[[code]]` piece of earlier captures, the first word kept where two
    disagree, and the blocks that agree with it.
  - A block that disagrees goes into the first further image it agrees with
    (`<id>_outside_2` and on). Its end is followed from as well as its start,
    so that what the runtime compares for a block never runs on into another
    version's words.
  - The first image lists the others (`ImageInfo::layers`, module version 6).
  - With parts, as a folder's compile asks, each further image is a file of
    its own. Without them (the development build), all are in the one file.
- **What runs** (`blockStart`):
  - Every image is in use. A block the image compiled code asked from does
    not hold is identified against the others, and run by the one that holds
    it (`Block::owner`).
  - The label that asked keeps that answer (`Known::other`), and the
    dispatcher enters that image there from then on.
  - The same is tried where a BIOS image's code is not what memory holds, for
    the program's own version of code in a place of the BIOS's.
- **The notice over the picture** (ADR 0055) counts what a run records for
  the next compile (`ee::Stats::new_code`): a block start an executable's
  compiled code missed, code in the place of a function, a version of a
  block run outside the executable. The BIOS's own block starts are not
  counted.
  - It no longer counts every instruction interpreted. Code compiled code
    cannot carry out exactly as PCSX2's would is interpreted every time
    without being new, and no compile takes it in.
- **Tests.**
  - `tests/programs/overlay.s` copies two routines in turns to the same
    address outside its executable. Its first build reports what
    `overlay.capture.toml` holds: six blocks, two versions at one address,
    since PCSX2 had formed one routine's first block shorter where the
    other's had begun. Rebuilt with it, nothing is interpreted
    (`programs/rebuilt/overlay`).
  - Every rebuilt test program must now interpret nothing outside its
    executable either.
  - Unit tests of the layering and of `[[block]]`.
  - Every test passes: on Windows 556, and 554 with the same three disabled;
    on Linux, inside WSL, 556 and 553; none skipped.

### Measured on Jak and Daxter (2026-11-23)

The maintainer's session of 09:47 UTC (44½ minutes) was run again whole from
copies of their folder (`build\measure\jak57`, `p57-03.ps1` to
`p57-05.ps1`, a PS2Native folder of its own, `build\measure\kit57`). Each
ran as played (VU1 on PCSX2's VU thread, Vulkan at three times), and each run
was the session at every one of its 3,205 fingerprints.

| Programs, and what the folder had compiled | EE cycles interpreted | Instructions interpreted outside the executable | Recorded for the next compile |
|---|---:|---:|---|
| These, from its captures as they were | 580,691,693 (0.07%) | 389,564,108 | 23,549 blocks |
| ... with those blocks (the first round) | 87,583 | 63,445 | 761 blocks, all of them recorded before |
| ... with those blocks (as built) | 48,071 | 32,929 | nothing |

- **5eade8c's programs on the folder as it was** (the run of the afternoon)
  had interpreted code in 427 of the 534 five-second stretches and recorded
  894 pieces in a function's place and 112 blocks. The second row's run did
  the same in its stretches. Neither of the last two had code interpreted in
  any stretch, to the thousandth of a percent.
- **The first round's 761 blocks** were blocks PCSX2 had cut short, compared
  past their last instruction. They were found once a block was captured over
  the span compared and its end made a boundary.
- **What is left** is known code the runtime interprets because compiled code
  cannot carry it out exactly as PCSX2's would: 14,750 times a label handed
  its block to the interpreter, at 377 places. It is never recorded, and the
  notice does not count it. Counted as interpreted instructions, as this
  afternoon's rule counted, it would have shown the notice's code in 435 of
  the session's 5,341 half seconds; counted as what is recorded, in none.
- **The code:** 205 further images, 17 MB of C++ against the first image's
  75 MB. The game's module grew from 36.5 MB to 44.0 MB. The copy compiled
  them in 62 s (225 of its 336 files).
- **Times:** the runs took 546 to 583 s, and 848 s while Linux built beside
  them. That is not a timing.

### Gran Turismo 3, Killzone and Agent Under Fire (2026-11-23)

- **Gran Turismo 3.**
  - Its folder's captures (26,274 pieces) were translated by 5eade8c's
    recompiler and by the new one. The code it ran outside its executable is
    the same 6,297 functions and 158,869 instructions. Of the 82 C++ files,
    two differ, by the table of further images (five lines each, empty).
  - Its session of 2026-11-18 09:55 was run again from a copy brought up to
    date, on Vulkan at the console's resolution (PCSX2's null renderer
    asserts on its AA1 drawing).
  - The run was the session at every one of its 173 fingerprints, recorded
    nothing, and found no new code in any of its 288 half seconds.
  - The code it patches into the BIOS's program loader (`00082000`) had been
    interpreted every session, 10,135 instructions in this one, and captured
    again every time. Now it runs compiled from the game's own image, and the
    run interprets only the BIOS's 51 instructions at boot.
- **Killzone:** its session of 2026-11-17 22:18, run again from a copy, was
  the session at every one of its 186 fingerprints. It recorded nothing, and
  interpreted the BIOS's 51 instructions at boot.
- **Agent Under Fire** (the folder with all nine of its executables): its
  session of 2026-11-17 22:44 was the session at every one of its 180
  fingerprints, and recorded nothing.
  - It interpreted 0.56% of the EE's cycles, 219 million instructions of the
    BIOS's kernel after boot, as the folder's own last session did on 0.3's
    programs (the same count). That folder has no capture of what was
    interpreted of the BIOS (`captures\bios-capture.toml`). The maintainer's
    other Agent Under Fire folder and Killzone's have one (22,374 bytes), and
    their runs interpret only the 51 instructions at boot.
  - Under this afternoon's rule the notice would have counted that; now it
    does not.

### The maintainer's answers (2026-11-23)

ADR 0058: "1. Yes", "2. Yes", "3. Yes".

- Committed and pushed.
- Their game folders are brought up to date with these programs, their
  PS2Native folders made again from the committed tree first.
- 0.4 is prepared once they have played a session or two with the updated
  folders.

### The maintainer's folders brought up to date (2026-11-23)

From `2cc8125`, the wizard's own way (`build\measure\folders-58.ps1`; inside
WSL the scratchpad's `wsl\p58-linux.sh`, after `release-03-linux.sh theirs`):

- **Their PS2Native folders,** on Windows and inside WSL, were made again from
  the tree, their games kept.
- **The nine game folders on Windows** were given its programs and compiled
  their games again. Agent Under Fire's folder with all nine of its
  executables took 319 s, the others 23 to 163 s.
- **Six of them have a session played with VU1 on the CPU thread.** Its first
  900 frames (Silent Hill 3's 90), run again with the new programs, were the
  session at every fingerprint compared.
- **Resident Evil – Code: Veronica X and Secret Agent Clank** have no session
  yet. SSX Tricky's one session was played with VU1 on PCSX2's VU thread.
- **Asked again,** the wizard found every folder up to date and changed nothing.
  The memory cards are as they were, and every session is there.
- **Jak and Daxter inside WSL:** brought up to date and compiled in 34 s. The
  first 600 frames of its longest session were the session at every
  fingerprint compared.
  - Those 600 frames ran 15,157 blocks outside the executable by
    interpreter, which its earlier captures could not keep as versions. They
    are recorded as blocks now.
- **The maintainer's next Jak and Daxter session,** on either system, records
  them, shows the notice, and compiles once more after it.
- **`SLES_505.39`,** a folder a session made for P4.4's check, is left as it
  is.

## 0.4 (ADR 0059)

### What it holds, and how it is made (2026-11-25)

The maintainer, having played with their folders brought up to date: "I did
some play tests, everything looks smooth. Let's release 0.4."

Since 0.3, 0.4 holds:

- PCSX2 v2.9.189 (ADR 0054);
- the pace a session keeps written down, and the notice for any new code
  (ADR 0055);
- every version of code run outside an executable compiled, the runtime
  picking the one memory holds (ADR 0057; module version 6).

It is made as 0.3 was:

1. The version 0.4, committed and pushed.
2. The runtime's profile of play made again on each system, the training
   folders brought up to date first.
3. The trees the downloads come from built with it and tested.
4. Both downloads made and tried, a folder of 0.3's download brought up to
   date among the tries.
5. The release's runtime timed again.
6. A draft for the maintainer to publish.

### Made and tried (2026-11-25)

From `a243df4` (`build\measure\release-04.ps1`, `release-04-all.ps1` and
`release-04-time.ps1` on Windows; the scratchpad's `wsl\release-04.sh` in WSL).

**The training folders.**
- **Windows:** kit15's seven were brought up to date by `build\kit`'s wizard and
  compiled by their own `ps2n-remake --before-play`, in 14 to 161 s each. That
  wizard is `2cc8125`'s, whose programs are this tree's but for the version they
  say. The folders' modules had been module version 4.
- **Linux:** `build/kit-measure`'s seven, with `build/kit-linux` made at the
  commit, in 8 to 802 s each. Agent Under Fire's nine executables took the 802 s,
  on ten threads beside the Windows build.

**The runtime's profile of play.**
- **Windows:** 925 s. Its counting tree, last built before PCSX2's dependency
  package changed under it (ADR 0054), was moved aside as
  `build\windows-clang-count-2.9.170` and built from nothing within those 925 s.
- **Linux:** 959 s. Its dependencies had not changed, so its counting tree was
  built on from where it was.
- **Every training run of a session** was the session at every fingerprint
  compared: 216 over 10,800 frames, 186 over Killzone's whole session, and 60
  over 3,000 frames of the first sessions.
- **The release trees** compiled every object again with the new profiles: 754 on
  Windows, 736 on Linux.

**The tests,** none skipped:
- Windows' release tree, 554 of 554;
- Linux's release tree, 553 of 553; its development tree, 556 of 556;
- with the runtime built with link-time optimization, the three comparisons of
  `dma/vif/stcycl` are disabled and did not run.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.4-windows-x64.zip` | 115,300,159 | `d957095a1d00fe908ac1c14f60feb65ea2e0e2443b720661d281fb08bab70402` |
| `PS2Native-0.4-linux-x64.tar.xz` | 144,266,640 | `808596f90de792320b5d6c49e80e111eccd9127b1d7fafdbc8468504f2c7801b` |

Their licences name PS2Native 0.4, commit `a243df4`, and PCSX2 v2.9.189 with
PS2Native's one change.

**Each download, unpacked elsewhere:**
- **Its runtime** read Silent Hill 3's `.chd` with nothing but the system on
  `PATH`.
- **Its wizard** made Jak and Daxter from the disc image (15 s on Windows, 11 s on
  Linux, the executable alone), and then found that folder up to date.
- **The maintainer's session `20261119-110909`,** run again whole from that
  folder, was the session at every one of its 167 fingerprints on both systems:
  - 202 s on Windows, 215 s on Linux;
  - the same 41,554,654,904 EE cycles on both, 58.6% of them interpreted, as in a
    first session.
- **The pace record on Linux:** that run wrote down its pace (`-pace`), the first
  Linux run of ADR 0055's record. It wrote 27 stretches and the runtime's summary
  of the worst of them. A run without a window goes as fast as the machine does,
  so only what the game drew and the interpreted parts mean what they say.
- **The update path:** a copy of the Jak and Daxter folder 0.3's own download made
  was brought up to date by 0.4's wizard and compiled again (9 s on Windows, 7 s
  on Linux). The start of the session run again from it was the session at every
  fingerprint compared (18 over 900 frames, 12 over 600), and the wizard, asked
  again, found it up to date.

**The maintainer's PS2Native folders,** `build\kit` and inside WSL
`build/PS2Native`, were made again from the release's tree. Their game folders
are as they were, with `2cc8125`'s programs:
- on Windows, by their programs and their files' dates;
- inside WSL, by fingerprints of their programs, modules and memory cards.

**Since the update of 2026-11-23,** the maintainer's one session is SSX Tricky's
of the morning:
- 90,377 frames, with VU1 on PCSX2's VU thread;
- 59.93 frames a second over its 301 stretches, the lowest 58.95 in the first;
- nothing interpreted in any stretch;
- after it, the folder counted its profile once more (ADR 0049) and compiled the
  game with the counts.

**The release's runtime, timed.**

Stock PCSX2's trees were built as PCSX2's releases are, at v2.9.189: link-time
optimization, no profile, none of PS2Native's changes. Windows' was built from
nothing, the earlier one, v2.9.170's, kept as `build\windows-clang-stock-2.9.170`.

The comparisons:
- **On Windows:** copies of kit15's four folders, with their own counts as taken
  for 0.3, ran on the release's runtime (`<game>-r4`) and on stock PCSX2's
  (`<game>-s4`).
- **Inside WSL:** both took `jak-vut`'s modules.
- **How:** two rounds in turns, both sides with VU1 on PCSX2's VU thread, the
  maintainer's timed sessions, alone on the computer.

| Game | Stock PCSX2 v2.9.189 | 0.4 | Ratio | 0.3's (against v2.9.170) |
|---|---:|---:|---:|---:|
| Jak and Daxter | 34.38, 33.69 s | 31.84, 31.69 s | 0.93 | 0.97 |
| Gran Turismo 3 | 18.10, 18.80 s | 18.28, 18.65 s | 1.00 | 1.00 |
| Agent Under Fire | 26.28, 26.56 s | 25.58, 25.80 s | 0.97 | 0.95 |
| Killzone | 33.06, 33.75 s | 31.09, 31.41 s | 0.94 | 0.94 |
| Jak and Daxter, under WSL 2 | 37.45, 37.50 s | 36.21, 36.05 s | 0.96 | 0.99 |

- **Agent Under Fire's runs,** on both sides, part from the session at frame
  1,900: its runs with the thread on do not repeat (ADR 0051).
- **Every other run** was the session at every fingerprint.
- **Killzone's counts** were taken on a run of the same controller script as its
  timed session, so they fit it better than a user's would.

**The draft.** `gh release create v0.4 --draft --prerelease` on `a243df4`, with
both files and `build\release\notes-0.4.md`; the tag is made when it is
published.

### Published, and the maintainer's folders given its programs (2026-11-25)

The maintainer's answers: "1. Yes, publish yourself", "2. Yes do that", "3. Yes
please. When you say my game folders you mean build/kit/games?"

- **Published** at 12:42 UTC (`gh release edit v0.4 --draft=false`), a
  pre-release, the tag `v0.4` on `a243df4`. GitHub gives the files' sizes as
  110 MB and 138 MB.
- **The website and the README** moved to it: the downloads, the eight games
  tried, Phase 5's paragraph, the platforms' lines and the games tile. The charts
  are dated measurements and stay as they were.
- **Their game folders:** on Windows, the nine of `build\kit\games`
  (`SLES_505.39` aside, a folder a session made for P4.4's check, which no round
  has updated); inside WSL, Jak and Daxter's in `build/PS2Native/games`. Each was
  given 0.4's programs by the wizard of their PS2Native folder, made from the
  release's tree, and compiled its game again (`build\measure\folders-59.ps1`;
  the scratchpad's `wsl\p59-linux.sh`, kept in `build\measure`).

| Folder | Compiled in | Its start run again |
|---|---:|---|
| Jak and Daxter | 66 s | 900 frames, 18 of 18 fingerprints |
| Killzone | 115 s | 900 frames, 18 of 18 |
| Silent Hill 3 | 88 s | 90 frames, 1 of 1 |
| Gran Turismo 3 | 23 s | 900 frames, 18 of 18 |
| Agent Under Fire | 95 s | 900 frames, 18 of 18 |
| 007 - Agent Under Fire (nine executables) | 317 s | 900 frames, 18 of 18 |
| Resident Evil – Code: Veronica X | 38 s | no session yet |
| Secret Agent Clank | 55 s | no session yet |
| SSX Tricky | 58 s | its sessions played with VU1 on PCSX2's VU thread |
| Jak and Daxter, inside WSL | 27 s | 600 frames, 12 of 12 |

- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were.
- **Counting once more:** Jak and Daxter's folder on Windows and SSX Tricky's had
  counted their profiles; each counts once more after a session of 3 minutes
  (ADR 0049).
- **Jak and Daxter inside WSL,** not played since 2026-11-23, still ran 15,157
  blocks outside its executable by interpreter in those 600 frames. Its next
  session records them, and the compile after it takes them in.

## A menu over the game (ADR 0060)

### Built (2026-11-25)

At the maintainer's words ("I want to add an overlay that opens when pressing
Esc, allowing the user to Quit (loose progress warning), Edit keybinds and
controllers and which GPU is in use ...", then "Use a fancy sound when it opens,
when it closes and when clicking/hovering the menu items."):

- **Opening it** (`host/main.cpp`, `HoldForMenu`): Esc in the game's window
  asks for the menu; between two frames, where the window's requests are taken
  up (`OnGuestFrame`), the machine is held while it is open.
  - The core is told it is paused (`VMManager::SetState`): its sound and the
    controllers' vibration stop, its frame limiter starts again after.
  - It is told it runs again before the frame's event test ends, so the
    processors' execution is never left (`Cpu->ExitExecution()` is not called)
    and nothing of the machine changes.
  - What was held of the controller comes up as the menu opens and as it closes
    (`Pad::ResetAllControllerInputs`): the session written down has that
    release at that frame, and its replay gives it back there.
  - The time the menu is open is left out of the frames' times
    (`s_latest_frame_time`): the pace a session writes down (ADR 0055) and the
    run's report are the game's. The report says how often the menu was opened
    and for how long.
- **Drawing it** (`host/menu.cpp`): each of the menu's frames is one task of
  the GS thread, the menu drawn with the ImGui of PCSX2's renderer and the
  game's last picture presented under it (`GSPresentCurrentFrame`), about 60 a
  second. Four pages, each a window of its own in the middle of the picture:
  - the first: the game's name, Resume, Controls, Graphics card, Quit;
  - Quit: "Quit <the game>? Anything you have not saved in the game will be
    lost.", Quit and Back, Back reached first; its Quit closes the window as
    its close button does (`window::RequestClose`);
  - Controls and Graphics card, below.
  - The keys and controllers move in it as ImGui moves (arrows, Enter, Tab; a
    controller's D-pad or stick, Cross, Circle back); the mouse points and
    clicks, the window passing it on (`Listener::pointer_moved`,
    `pointer_button`, `wheel`; on Linux X11's motion and button events). Esc
    goes back a page, and out from the first.
- **Controls:** the controller in port 1 (the one a session writes down).
  - A line for each of the DualShock 2's inputs (its two motors aside), with
    what it is on the keyboard and on a controller, as PCSX2 writes a binding,
    a controller's button as its glyph (PCSX2's icon fonts).
  - Choosing one waits five seconds for a key, a button or a stick, taken by
    PCSX2's input hook (`InputManager::SetHook`) as PCSX2's own fullscreen
    interface takes it: held, and made the binding when let go, in the place of
    what the line had of that kind. Esc leaves it as it was. Delete,
    Backspace, a controller's Square or a right click clears one side.
  - "Play with" a connected controller: its inputs the mapping PCSX2 makes for
    it (`GetGenericBindingMapping`), the keys kept, its motors the vibration.
  - "Default controls": PCSX2's keys, and the first controller beside them.
  - Each change is taken by the core at once (`VMManager::ReloadInputBindings`)
    and kept: `inputprofiles\controls.ini` in the core's data folder (a game's
    folder: `data\PCSX2\inputprofiles\controls.ini`), PCSX2's own format for an
    input profile (`Pad::CopyConfiguration`), read when the game starts. "Default
    controls" removes it. While a game has its own, the first controller
    connected is no longer added by itself (`MapFirstController`).
- **Graphics card:** the card drawing the game and its graphics interface, as
  the renderer names them; the cards PCSX2 lists for that interface
  (`GSGetAdapterInfo`), Windows' software renderer left out. A choice goes into
  the core's settings and its configuration, and PCSX2 makes its renderer
  again on that card (`MTGS::ApplySettings`, then PCSX2's `GSreopen`). If the
  card then drawing is the one chosen, it is written into the game's settings
  file (`EmuCore/GS/Adapter`); otherwise PCSX2 has gone back to the card before,
  and so does the setting.
- **Sounds** (`host/menu_sound.cpp`), at the maintainer's "Use PS2 style
  sounds" after a first set (bell-like notes in a small room): in the manner of
  the PlayStation 2's own menus, made by the code when first needed, nothing of
  Sony's. Played through SDL's audio (one device; for each sound one to four
  streams taken in turn, mixed by SDL, so that a sound played again while it
  rings is not cut short) beside the game's sound, at its volume
  (`StandardVolume`), none where it is muted.
  - The tones: glassy bells by frequency modulation (a modulator three or two
    times the note's frequency, its depth dying away faster than the note), the
    right side 4 cents above the left so that the two shimmer; soft held tones
    with a slight vibrato; a low sine swell; breaths of band-passed noise; then
    Jezar's Freeverb (eight combs, four allpasses) with a short pre-delay.
  - Opening: a swell from 68 to 104 Hz and air rising from 220 to 3,400 Hz,
    bells on D6, A6, E7 and F♯6 90 ms apart over a soft D5–A5 fifth, in a large
    room; closing: the air falling, a swell from 104 to 60 Hz, bells on E7, A6
    and D6; an item reached: a soft high tick (about 3.1 kHz, 22 ms) with a
    little room; chosen: A6 then E7 and a faint A7; back, cleared or given up:
    E6 then B5, duller.
  - `ps2n-host -menu-sounds <folder>` writes them as WAV files: opening 3.59 s
    (within 20 dB of its loudest for its first 1.6 s), closing 2.16 s, chosen
    1.38 s, back 1.24 s, reached 0.41 s (26 dB down after 0.1 s), each ended
    where it has died away 56 dB; at most 0.32 of full scale.
- **Checks** (`scripts\windows\window-check.ps1`): the keys Escape, Delete,
  Tab and Space, and `click`, `rclick` and `move` steps for the pointer. A
  session that does not end is stopped with its whole tree (`taskkill /T`): it
  had left `ps2n-host` running on the hidden desktop.

### Checked (2026-11-25)

On Windows, with the development tree's runtime (Agent Under Fire's code built
in), each session in a window of 1280 by 720 on the measurement's hidden
desktop, muted, on Direct3D 12 so that a photograph of the window shows the
picture (`build\measure\menu-60.ps1`). On that desktop the window is drawn
about 12 times a second with the menu, and the game at 35 frames a second of
50: the steps are a second apart.

- **The keys:** Esc opened the menu over the dimmed picture of the game's
  language screen; Down and Enter opened Controls; D-Pad Up's key set to P, the
  controller's D-pad kept beside it (`Up = SDL-0/DPadUp`, `Up = Keyboard/P` in
  `controls.ini`); Esc back, the focus on Controls; the Graphics card page named
  the RTX 4070 SUPER and Direct3D 12; Esc twice to the game; the menu opened
  again, and Quit, asked, ended the session as the close button does. The run's
  report: the menu opened twice, for 24.3 s; its sounds asked for: opening 2,
  closing 2, reached 7, chosen 5, back 2 (muted: none played).
- **The replay:** that session, 556 frames with the menu open for 24.3 s in
  two openings, run again without a window: the session at every one of its
  11 fingerprints.
- **The next session** started with the player's own controls ("the controls
  are the player's own"); the pointer clicked Controls, then Default controls,
  which put PCSX2's keys back and removed `controls.ini`.
- **The card changed:** with Windows' software renderer let into the list for
  the check (a build of its own), the menu's Graphics card page changed to it:
  PCSX2 made its renderer again there ("The game is drawn by Microsoft Basic
  Render Driver from now on"), then back to the RTX, which the game's settings
  file then named. The menu showed over a black picture after each change.
- **Found on the way:**
  - ImGui 1.93 leaves an invisible button out of keyboard and controller
    navigation unless asked (`ImGuiButtonFlags_EnableNav`): the menu drew, Esc
    worked, the arrows did nothing.
  - Focusing the page's window at every frame took the focus back out of the
    controls' table (a child window): the window is focused only when no
    window is.
  - The Enter that chooses a control comes up during the wait, which took it:
    ImGui kept it held and ignored the next Enter. What comes up without having
    gone down during the wait now goes on to the menu.
- **With the final programs** (the PS2-style sounds; ImGui's keys let go when
  the window loses the keyboard while the menu is open): the keys' session
  again, the menu open 24.2 s in two openings, the same steps carried out; its
  replay the session at every one of its 9 fingerprints.
- **Tests:** every test passes: on Windows 556, and 554 in the module tree with
  the same three comparisons disabled; on Linux, inside WSL, 556 and 553; none
  skipped.
- **On Linux** the menu and its window's pointer are built, and the Linux
  runtime writes the same sounds (the same lengths to the sample), but no game
  was opened in a window there: a window inside WSL shows on the maintainer's
  screen.

### The maintainer's answers, and their folders given the menu (2026-11-25)

The maintainer's answers: "1. Yes", "2. Yes", "3. No" (to a controller opening
the menu too).

- **Committed and pushed:** `e616401`, 17:12 UTC.
- **Their PS2Native folders** made again from it: `build\kit` (`games3.ps1 -Parts
  kit`, its games kept), and inside WSL `build/PS2Native` (`kit.sh --out`, after
  `~/ps2n` was brought to the commit and its module tree built there).
- **Their game folders** given its programs by that folder's wizard
  (`ps2n-wizard --update`), each compiling its game again before its next start
  (`ps2n-remake --before-play`), the start of one of its sessions run again with
  them, the wizard asked again (`build\measure\folders-60.ps1`; inside WSL the
  scratchpad's `wsl\p60-linux.sh`):

| Folder | Compiled in | Its start run again |
|---|---:|---|
| Jak and Daxter | 79 s | 900 frames, 18 of 18 fingerprints |
| Killzone | 113 s | 900 frames, 18 of 18 |
| Silent Hill 3 | 88 s | 90 frames, 1 of 1 |
| Gran Turismo 3 | 22 s | 900 frames, 18 of 18 |
| Agent Under Fire | 93 s | 900 frames, 18 of 18 |
| 007 - Agent Under Fire (nine executables) | 324 s | 900 frames, 18 of 18 |
| Resident Evil – Code: Veronica X | 43 s | no session yet |
| Secret Agent Clank | 55 s | no session yet |
| SSX Tricky | 60 s | its sessions played with VU1 on PCSX2's VU thread |
| Jak and Daxter, inside WSL | 53 s | 600 frames, 12 of 12 |

- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were.
- **Counting once more:** Jak and Daxter's folder on Windows and SSX Tricky's
  still count their profiles once more after a session of 3 minutes, as since
  0.4's update (that this update would have added none was written here at
  first, and is not so: the next day's section).

### A border on the right in SSX Tricky: not the menu (2026-11-25)

The maintainer, after a session of SSX Tricky with these programs (13 minutes,
the menu opened twice): "I noticed a small border on the right. I think it
wasn't there before but I'm not sure. Can you make sure it's not related to our
new overlay feature?"

- **That session run again** from two copies of their folder, the same in
  everything but the runtime: 0.4's as released (no menu) and `e616401`'s, on
  Vulkan at three times the console's resolution as they play it, 24,000
  frames, a picture every 3,000 (`build\measure\ssx-border.ps1`). Both runs
  were the session at every one of 480 fingerprints, and their eight pictures
  are the same byte for byte.
- **The border is in the game's picture as PCSX2's renderer draws it:** in
  seven of the eight, the picture's last column of pixels (of 1,536) is one
  grey (115 of 255) whatever is beside it; in the other, the last two are
  darker. 0.4's runtime draws it the same. The menu draws nothing when it is
  not open, and nothing of the game's drawing changed with it.
- **The maintainer then ran the game on PCSX2 itself,** the next day: "No you're
  right, I just wan PCSX2 and the issue is there, nvm then."

### Reboot, and the close button asking first (2026-11-26)

The maintainer's words: "To finish this feature, can you add an additional
overlay button for "Reboot" that allows rebooting the game? Also show a warning
message because unsaved progress may be list. This warning should also be shown
when closing the game through the X button on the window (not sure if you added
it there as well)." It had not been: the close button closed at once.

- **Reboot** (`host/menu.cpp`): the first page is Resume, Controls, Graphics
  card, Reboot, Quit. Reboot's question: "Reboot <the game>? The game starts
  again from the beginning. Anything you have not saved in it will be lost.",
  Reboot and Back, Back reached first, as Quit's.
- **The reboot itself** (`host/main.cpp`): PCSX2's own reset, as its frontend's
  "Reset System" does it.
  - When the menu closes with Reboot, the runner calls `VMManager::Reset`, which
    with the machine running only marks it (`VMState::Resetting`).
  - The frame's event test ends and execution is left. The run's loop, which
    used to end whenever the machine was not running, then calls it again, and
    PCSX2 resets the machine, which runs on from the BIOS.
  - The report says how often the game was rebooted, and at which frame.
- **A session written down** marks the frame (`<frame> reboot` in `input.txt`,
  `session::NoteReboot`), and a run of it again reboots there
  (`session::RebootAt`, after the controller's state for that frame), so that
  it runs again as itself; its report says how many of the session's reboots it
  made.
- **The close button** (`host/window.cpp`): the window tells the runner whether
  to ask (`Listener::close_requested(bool ask)`).
  - On Windows, `WM_CLOSE` asks, unless its `wParam` is
    `window::kCloseWithoutAsking`, which the menu's Quit sends
    (`window::RequestClose`) and a check's `close` step. Alt+F4 is a `WM_CLOSE`.
  - On Linux, the window manager's `WM_DELETE_WINDOW` asks; the menu's Quit
    closes without asking.
- **What asking is** (`OnWindowCloseRequested`, `menu::AskQuit`,
  `menu::ConfirmQuit`):
  - The menu opens over the game on Quit's question, at the next frame. Its
    hint says "Esc: back to the game", and Back or Esc goes back to the game,
    not to the first page.
  - With the menu open already, it goes to Quit's question; a control waiting
    for its key is left as it was.
  - Pressed again while Quit's question shows, it is Quit chosen there.
  - Where no frame has begun for a second and the menu is not open (the game
    still starting, or held up), the window closes at once, as before: a game
    that hangs can still be closed.
- **Not while the game saves:** Quit and Reboot are refused while PCSX2 counts a
  memory card busy, which is for 300 frames after each write or erase
  (`MemcardBusy`), with "The game is saving to its memory card, or has just
  saved: go back to the game for a few seconds, then try again." on the
  question, the menu staying open.
  - PCSX2 refuses a reset then (`VMManager::RequestReset`). Its own window warns
    before shutting down that the card can be corrupted, and lets the user
    insist (`MainWindow::requestShutdown`); the menu refuses.
  - The count runs down at each frame of the game, which the menu holds: hence
    back to the game first.
- **Checks** (`scripts\windows\window-check.ps1`): `close` closes the window
  without the game asking, and a new step, `close-button`, presses the close
  button as a player does.

Checked on Windows as the day before (`build\measure\menu-60.ps1`, Agent Under
Fire on the hidden desktop, muted, Direct3D 12), once the maintainer's session
of SSX Tricky had ended:

- **The keys' session again**, Quit now a step further down: the menu opened
  twice for 25.2 s, Quit asked and ended the session (554 frames); its replay
  the session at every one of its 11 fingerprints.
- **Reboot:** Esc, down to Reboot, Enter showed its question, Back reached first;
  up to Reboot and Enter closed the menu.
  - The game rebooted at frame 471. A photograph 2 seconds after showed the
    window black as the console started again; one 11 seconds after showed the
    game's language screen again. The window was closed at frame 982.
  - The EE's cycle count at the end, 3,008,102,400, is 510 of the console's
    frames (5,898,240 cycles each): it began again at the reboot.
  - The session written down has `471 reboot`. Its replay rebooted at frame
    471 ("1 of 1 reboots") and is the session at every one of its 19
    fingerprints.
- **The close button**, pressed in the game: the menu on Quit's question ("Esc:
  back to the game"); Esc back to the game; pressed again, the question again;
  pressed a third time while it showed, the window closed (509 frames). The run
  again with the second press made Quit chosen there: the same.
- **The card busy,** with a trial build that took it for busy (taken out
  after): Quit refused with the message on its question; the close button
  pressed on that question refused too; Reboot refused likewise; Esc twice back
  to the game.
- **The close button while a control waited for its key** (D-Pad Up): Quit's
  question, no message; K pressed on it bound nothing (`controls.ini`
  unchanged); Esc back to the game.
- **Tests:** every test passes: on Windows 556, and 554 in the module tree with
  the same three comparisons disabled; on Linux, inside WSL, 556 and 553; none
  skipped. The module trees' runtime, built with 0.4's profile of play, takes
  no counts for the functions that changed (`OnGuestFrame`, `CPUThreadMain`,
  the session's reading and report): its profile is made again for the next
  release, as always.
- **After the tests** the comment at the top of a session's `input.txt` was
  wrapped again (its text unchanged; a replay reads nothing after a `#`), all
  four trees built again, and the reboot's check run again: the game rebooted
  at frame 475, and the session's replay rebooted there and was the session at
  every one of its 19 fingerprints.
- **On Linux** it is built and tested, but no game was opened in a window there
  (a window inside WSL shows on the maintainer's screen). There the close
  button is the window manager's `WM_DELETE_WINDOW`, which always asks: a
  scripted close needs it twice.

### The maintainer's answers, and their folders given Reboot (2026-11-26)

The maintainer's answers: "1. Yes" (to committing and pushing), "2. Yes" (to
their game folders given these programs, as the day before).

- **Committed and pushed:** `224d896`, 16:34 UTC.
- **Their PS2Native folders** made again from it, as the day before: `build\kit`
  (its licences name the commit; the module tree had nothing left to build), and
  inside WSL `build/PS2Native`, after `~/ps2n` was brought to the commit and its
  module tree built there.
- **Their game folders** given its programs by that folder's wizard, each
  compiling its game again before its next start, the start of one of its
  sessions run again with them, the wizard asked again
  (`build\measure\folders-60b.ps1`; inside WSL the scratchpad's
  `wsl\p60b-linux.sh`):

| Folder | Compiled in | Its start run again |
|---|---:|---|
| Jak and Daxter | 80 s | 900 frames, 18 of 18 fingerprints |
| Killzone | 113 s | 900 frames, 18 of 18 |
| Silent Hill 3 | 88 s | 90 frames, 1 of 1 |
| Gran Turismo 3 | 23 s | 900 frames, 18 of 18 |
| Agent Under Fire | 92 s | 900 frames, 18 of 18 |
| 007 - Agent Under Fire (nine executables) | 319 s | 900 frames, 18 of 18 |
| Resident Evil – Code: Veronica X | 38 s | no session yet |
| Secret Agent Clank | 55 s | no session yet |
| SSX Tricky | 58 s | 900 frames of its session of 2026-11-25 17:56, 18 of 18 |
| Jak and Daxter, inside WSL | 49 s | 600 frames, 12 of 12 |

- **SSX Tricky's session** was played with VU1 on PCSX2's VU thread and run again
  with VU1 on the CPU thread, as every run without a window has it; its run
  again for the border had been the session at every fingerprint so too.
- **What each run interpreted** is what it was the day before, to the cycle, for
  every folder checked then (all but SSX Tricky).
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were.
- **Counting once more:** SSX Tricky's folder now counts its profile once more
  after a session of 3 minutes, as Jak and Daxter's on Windows still does.
  - The wizard takes a folder's toolchain for another when a file's size or time
    differs (`ToolchainFingerprint`, `wizard/package.cpp`), and a folder with
    counts then counts once more (ADR 0049).
  - The toolchain holds the host's import library (`toolchain\lib\ps2n-host.lib`),
    which every link of the runtime writes again. So every update gives such a
    folder one more round, the generated code the same or not.
  - The day before, both folders had one waiting already; what was written then,
    that the update would add none, is corrected there.
  - The round takes a minute or two at the end of a session, in the compile
    window, whose Later puts it off.

## Maintenance tools (ADR 0061)

On 2026-11-27, asked what was next, the maintainer chose "Maintenance tools"
of four options, and, for PCSX2 v2.9.198, "Follow them in a branch" (ADR 0061
has the options and the words): a newer PCSX2 tried by one command; the
release's scripts in the repository; `CLAUDE.md` cut to what a session needs;
and v2.9.198 tried in a worktree of its own.

### The scripts, in the repository (2026-11-27)

What had been done by scripts copied from one release to the next in
`build\measure` (git-ignored) and in a session's scratch folder is in
`scripts\windows` and `scripts/linux`, described in `docs/development.md`:

| Script | Made from | What it does |
|---|---|---|
| `common.ps1`, `common.sh` | `build\measure\common.ps1`, `replay.ps1`, `variant.ps1`, and the helpers each Linux script repeated | what the others share: waiting while a game is played, a program run without a console, a tree's tests counted, a game folder brought up to date and compiled, a session run again and its verdict read, a folder's twin with another runtime |
| `hidden.ps1` | `build\measure\hidden.ps1` | a command run on a desktop of its own that nobody sees |
| `wsl.ps1`, `sync.sh` | `build\measure\wsl-sync.ps1` and its `.sh`, `wsl-after-commit.sh`, `run-04-linux.sh` | the clone inside WSL brought to this tree's commit, or to the working tree as it is, and one of `scripts/linux` run there |
| `update-games.ps1`, `update-games.sh` | `folders-60b.ps1`, the scratch `p60b-linux.sh` | the maintainer's game folders given this tree's programs and checked |
| `time-games.ps1` | `release-04-time.ps1` | compiled games timed against stock PCSX2 built as its releases are |
| `release.ps1`, `release.sh` | `release-04.ps1`, `release-04-all.ps1`, `release-04-linux.sh` | a release's download made from the committed and pushed tree and tried; its draft on GitHub |
| `try-pcsx2.ps1`, `try-pcsx2.sh`, `pcsx2-watch.txt` | `p189-01.ps1`, `p189-02.ps1`, `p189-linux.sh`, `p189-move.sh` | a newer PCSX2 tried in a worktree, and a report |

What is this computer's or a game's comes from parameters and from lists in
the build tree (`build\measure\timed.txt`, `build\pgo\training.txt`;
`build/timed.txt` inside WSL), not from the scripts.

Put right on the way:

- **A release stops** where the tree has changes not committed, is not pushed
  or does not say the version; it used to say so and go on. `-Rehearsal`
  goes through it on any tree, into `build\release\rehearsal`, and makes no
  draft.
- **The training folders** are brought up to date with a first PS2Native
  folder of the tree's own, on both systems; Windows had borrowed the
  maintainer's `build\kit` for it.
- **Linux's test step** goes through `test.sh`: it had run ctest twice itself,
  and only the second run's failure stopped it.
- **A Linux batch waits** for a game played on Windows (`wsl.ps1`).
- **The clone inside WSL is never overwritten** where it has changes of its
  own; the folder update's script had discarded them.
- **A folder's session to check with** is chosen by a rule, its newest of 900
  frames or more (600 inside WSL), not by a table of the maintainer's games.
- **A tree's tests are counted** from what ctest said of the tree itself,
  skipped and disabled apart, the tools' two unit tests beside them.

### Each script tried (2026-11-27)

At `224d896` with the new scripts beside it, on copies and in rehearsals;
none of the maintainer's own folders was touched.

- **`update-games.ps1`**, on copies of three folders:
  - Gran Turismo 3, a measurement folder with 0.3's programs and its own
    counts: brought up to date, compiled in 27 s, 900 frames of its session
    the session at 18 of 18 fingerprints, the wizard asked again changing
    nothing, `count-again.txt` left for its next session;
  - Jak and Daxter, the folder 0.4's download made: compiled in 8 s, 900
    frames of a session of the maintainer's at 18 of 18;
  - Silent Hill 3, a copy of the maintainer's, with two memory cards and seven
    sessions, none of 900 frames: up to date already, the longest session run
    again whole (120 frames, 2 of 2), its memory cards the bytes they were.
- **`update-games.sh`**, inside WSL, on a copy of the folder 0.4's archive
  made (compiled in 8 s, 600 frames at 12 of 12) and on a copy of the
  maintainer's own Linux folder (up to date already; its newest session of
  600 frames or more run again at 12 of 12; its two memory cards the same).
- **`release.ps1 -Rehearsal`**, the whole chain but the draft, in 28 minutes:
  - the seven training folders brought up to date and compiled (14 to 165 s);
  - the runtime's profile of play made again (517 s), and the tree built with it;
  - 554 tests passed, none failed, none skipped, three disabled; the tools'
    unit tests passed;
  - the folder for others, 489 files, no game and no patches in it; its
    download, 115,348,508 bytes;
  - unpacked, with nothing but Windows on `PATH`: its runtime read a `.chd`,
    its wizard made Jak and Daxter in 14 s, and a session of the maintainer's
    run again whole from that folder was the session at every one of its 167
    fingerprints, 41,554,654,904 EE cycles, as 0.4's check had it;
  - the folder 0.4's download made, brought up to date by it and compiled
    (9 s): 900 frames at 18 of 18.
- **`release.sh --rehearsal`**, inside WSL, in 40 minutes:
  - the seven training folders (7 to 694 s), each training run of a session
    the session at every fingerprint compared, the profile made again (682 s);
  - 553 tests passed in the tree a release is made from, 556 in the
    development tree, none failed, none skipped;
  - the archive, 594 files, 144,431,288 bytes, nothing of this computer's
    paths in its texts;
  - unpacked: its runtime read the `.chd`, its wizard made Jak and Daxter in
    11 s, and the same session whole was the session at all 167 fingerprints,
    the same machine as on Windows to the cycle, its pace written down;
  - the folder 0.4's archive made, brought up to date and compiled (7 s): 600
    frames at 12 of 12.
- **`time-games.ps1`**, and `release.sh --parts stock,time` inside WSL: one
  round of Jak and Daxter each, stock PCSX2's tree built at the commit first;
  every run the session at all 167 fingerprints. One round is not a timing:
  its numbers are quoted nowhere.
- **`try-pcsx2.ps1`'s check** of v2.9.198: 18 commits and 34 files since
  v2.9.189, 19 of those files on the watch list, PCSX2's dependency scripts
  unchanged, PS2Native's change to PCSX2's code still applying.
- **`try-pcsx2.ps1 -Tag v2.9.189 -Parts all`, the control run** on the version
  followed, where nothing may differ (40 minutes): the worktree made, both
  trees built in it from nothing (259 and 300 s), every test passing as in the
  main tree (556, and 554 with three disabled; none skipped), a PS2Native
  folder made from it, and the four timed games' sessions run again whole, by
  stock PCSX2 and by the compiled game, from the measurement folders and from
  copies brought up to date by the worktree's wizard: every run the session at
  every fingerprint, the same EE cycles from both. Then `-Remove` took the
  worktree and its branch away, this tree's `deps` untouched.
- **Found by running them, and put right:** inside WSL, the copy that brings
  a worktree's changes over (`sync.sh`, `rsync --delete`) set aside `.git`,
  `deps`, `build` and `third_party` only where they are folders, and so
  deleted a worktree's `.git` file and its link to the clone's `deps` (the
  link, not what it points to). Only the trial's own worktree was harmed; it
  was made again. And the console's test programs are cloned into a trial's
  worktree from the clone's own copy, as PCSX2 is: the submodule's own clone
  failed there. And a test's line in ctest's summary ends with its labels on
  Linux, which the patterns that count tests had not allowed for: failed tests
  went unnamed, and a skipped one would have gone uncounted. Every test log of
  the day, searched again loosely, has no skipped test.

Left by the rehearsals: the runtime's profile of play made again on both
systems from this tree, the trees a release is made from built with it (the
profile before kept as `runtime-windows-before-rehearsal.profdata` and
`runtime-linux-before-rehearsal.profdata`), and the training folders brought
up to date. The maintainer's PS2Native folders keep their programs; their next
update gives their games a runtime built with this profile.

### `CLAUDE.md` cut to what a session needs (2026-11-27)

`CLAUDE.md` had 23,888 words; it has 2,627. What left it was moved, word for
word, into three documents: its history into `docs/history.md` (8,136 words,
in the order things happened), the decisions' digests into
`docs/adr/README.md` (with a map by subject), and "Layout, build and test"
into `docs/development.md`, one section to a task, beside new sections for the
scripts above. It keeps the brief's pointers, a snapshot of where things
stand, the rules that bind every session, a table of what to read before what,
the layout, and the commands of every day.

Checked by a script (in the session's scratch folder):

- **Of the old file's 144 items,** paragraphs and bullets one by one, every
  one is in the four files, links' targets and the new headings aside, but
  one: the website's note, which named "the status above" and now names
  "Where things stand". The rule on `pcsx2-gsrunner` is in two places: among
  the short file's rules, and in its how-to section.
- **The 40 rules** an independent read of the old file found binding every
  session whatever its task (23 of them only inside the history, a digest or a
  how-to), and four more, are each in the short file.
- **Every one of the 117 relative links** in the four files leads to a file
  that exists, and every anchor to a heading.

### PCSX2 v2.9.198 tried in its worktree (2026-11-27)

At the maintainer's "Follow them in a branch", with `try-pcsx2.ps1 -Tag
v2.9.198` (its report: `build\pcsx2-try\v2.9.198\report.md`; the worktree's
changes there as `branch\tree.patch`), in the worktree `..\ps2n-pcsx2-198` on
the branch `pcsx2-2.9.198`, and inside WSL in `~/ps2n-pcsx2-198`. Nothing in
`main` changed, nothing is committed.

What PCSX2 changed since v2.9.189: 18 commits, 34 files, 19 of them on the
watch list. Six change what PS2Native follows; what followed each:

| PCSX2's change | What PS2Native does in the worktree |
|---|---|
| Core: Remove FP control registers that don't exist (`fpuRegs.fprc[32]` is one `fcr31`) | Its description of PCSX2's structures follows (`pcsx2_layout.h`, the check in `pcsx2_check.cpp`, `FPU_REVISION` for what CFC1 reads below 16); `ACC` and `ACCflag` are 124 bytes nearer, so the module version is 7 |
| EE:Rec: Fix unaligned LWR | Nothing: PS2Native kept bits 32 to 63 already, as the console does. The self-test now holds it to the recompiler too, and `cpu/ee/lsu` comes off two lists: stock PCSX2's recompiler matches the console, and PS2Native's run is stock's at every sync point |
| microVU: Fix FBRST ordering | Nothing: PS2Native stored FBRST before the resets already, as the console does. The self-test holds it to the recompiler, and `cpu/vu0_macro/transfer` comes off the list of runs that part from stock's |
| VU: Fix flag handling of v[r]sqrt (`microVU_Lower.inl`: the division flag joins a negative operand's invalid flag) | `vu_ops.h` and `ops_vu0.h` follow it |
| Interpreter: Fix flag and sign handling of [r]sqrt.s | Nothing: PS2Native follows the recompiler, which did not change. CFC1, which the interpreter now reads as the recompiler does, is held to the interpreter too |
| Interpreter: CTC2 Status only updates sticky flags | Nothing: PS2Native did so already. The self-test holds CTC2 to the status flag to the interpreter too |

Found on the way:

- **PCSX2's own code does not compile on Linux here.**
  `pcsx2/ImGui/FullscreenUI_Settings.cpp` uses `std::istringstream` without
  including `<sstream>`, which `common/StringUtil.h` stopped bringing in with
  v2.9.196. PCSX2's own builds of v2.9.198, Linux's among them, compile it,
  most likely with a newer libstdc++ than Ubuntu 22.04's. The trial carried a
  one-line patch adding the include (`patches/pcsx2/0002-...`, in the worktree
  only): whether PS2Native carries it is the maintainer's to decide (ADR 0050).
- **A console recording PCSX2's interpreter matched no longer matches it:**
  `vu/lower/integer` under `stock-interp` shows the zero sticky flag set after
  each instruction. Its cause is the defect of PCSX2's the maintainer reported
  on 2026-11-11, issue 15185 (`vu0DenormalizeMicroStatus` shifts the wrong way,
  so a VU0 micro program starts without the current status flags), which the
  recompiler and PS2Native already show on this program: the interpreter's
  CTC2 hid it by overwriting all 32 bits, and v2.9.198 corrected that. The
  program joins the interpreter's list with that cause. Issue 15185 had no
  reply on 2026-11-27.

The results, on both systems:

| | Windows | Inside WSL |
|---|---|---|
| The development tree | built (341 s); 556 tests passed, none skipped | built; 556 passed, none skipped |
| The tree a release is made from | built (285 s); 554 passed, three disabled, none skipped | built; 553 passed, three disabled, none skipped |
| Sessions run again whole, from copies of the measurement folders brought up to date by the worktree's wizard and compiled | Jak and Daxter, Gran Turismo 3, Agent Under Fire, Killzone: on v2.9.189 and on v2.9.198, stock PCSX2 and the compiled game, each the session at every fingerprint (167, 173, 180 and 186) | Jak and Daxter: the same, at all 167 |
| The compiled games' EE cycles | the same on both versions, to the cycle (41,554,654,904; 42,919,556,668; 53,078,292,439; 54,847,762,075) | the same, 41,554,654,904 |

The first test run inside WSL, before the lists were corrected, had six tests
fail: five whose entries the lists above lose or gain, and one that waits on
two of them. With the lists corrected, none.

No timing: a move is decided on what runs, as for v2.9.189 (ADR 0053).

### The maintainer's answers (2026-11-27)

"1. Yes", "2. Yes", "3. Yes", "4. Yes" (ADR 0061 has the questions):

- **This step committed and pushed,** with the records of 2026-11-26.
- **The rule kept:** `build\` is never deleted or cleaned whole.
- **PS2Native moves to v2.9.198,** carrying the patch for the missing include:
  a step of its own, made in `main` from the worktree's changes.
- **The worktree of Phase 3 removed:** `..\ps2n-vu0` held three junctions
  into this tree (`deps` and both submodules), taken away alone first, so
  that nothing of what they point to was touched; then the folder, and its
  branch `perf`, which `main` held whole.

### PCSX2 v2.9.198: moved (2026-11-27)

At the maintainer's "3. Yes" (ADR 0062), in `main`, from the trial's
worktree:

- **Its changes** applied to `main` as they were tried (16 files), with
  PS2Native's second change to PCSX2's code,
  `patches/pcsx2/0002-fullscreenui-settings-includes-sstream.patch`, whose
  header now says it is carried, and that stock PCSX2's tree is built with it
  too.
- **The stock trees.** They are built with none of PS2Native's changes to
  PCSX2's code, and without the include stock PCSX2 v2.9.198 does not compile
  on Linux here. A change whose header says, on a line of its own, "Stock
  PCSX2's tree is built with it too." is now applied there as well
  (`cmake/ps2n-pcsx2-patches.cmake`); the build says so ("built as it is, but
  for the changes that only let it compile here"). Only the include is such a
  change.
- **The submodule** at v2.9.198 (`51e3036b`), fetched from the copy of PCSX2's
  repository the trial had read, on Windows and, through `wsl.ps1 -Sync tree
  -Pcsx2`, inside WSL.
- **What names the PCSX2 followed** says v2.9.198: the source comments that
  name the PCSX2 file a file transcribes (25, in 24 files), each unchanged in
  v2.9.198 or followed; the README, the website (its date with it), the layout in
  `docs/development.md`, the execution model's two lists of rules, the notes of
  the test lists. Speed figures measured against v2.9.189, and what is
  history, stay as they were.

Built and tested, every tree configured again:

| | Windows | Inside WSL |
|---|---|---|
| The development tree | built (307 s); 556 tests passed, none failed, none skipped | built (467 s); 556 passed, none failed, none skipped |
| The tree a release is made from | built (367 s); 554 passed, three disabled, none skipped | built (419 s); 553 passed, three disabled, none skipped |
| Stock PCSX2's tree, built as its releases are | built (261 s), with the include alone | built (345 s), with the include alone |

The trial's worktree on Windows and its branch were removed afterwards, its
changes saved first (`build\pcsx2-try\v2.9.198\removed`); inside WSL, the
trial's worktree and its branch likewise, the clone's `deps` untouched. The
clone's PCSX2, fetched by its commit alone, had no tags, so that its version
printed empty: `sync.sh` now fetches the tags of the copy of PCSX2 it is given.

### The maintainer's answers to the move, and their folders given its programs (2026-11-27)

"1. Yes", "2. Yes" (ADR 0062): the move committed and pushed; their game
folders given these programs, on Windows and inside WSL, by the repository's
`update-games` scripts, their PS2Native folders made again from the commit
first.

- **Committed and pushed:** `d50ef76`, 21:11 UTC.
- **Their PS2Native folders** made again from it by the scripts' first parts:
  `build\kit`, and inside WSL `build/PS2Native`, after `~/ps2n` was brought to
  the commit (no file differing from it). The licences in each name the commit,
  and PCSX2's core in each carries both of PS2Native's changes.
- **Their game folders** given its programs by that folder's wizard, the
  scripts' first run on the maintainer's own folders: each compiled its game
  again before its next start; the start of a session chosen by the scripts'
  rule (its newest of 900 frames or more, 600 inside WSL; else its longest,
  whole) was run again with the new programs; the wizard was asked again; the
  memory cards were compared.

| Folder | Compiled in | Its start run again |
|---|---:|---|
| 007 - Agent Under Fire (nine executables) | 341 s | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | 95 s | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | 23 s | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Jak and Daxter | 62 s | 900 frames of 2026-11-23 10:47, 18 of 18 |
| Killzone | 113 s | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Resident Evil – Code: Veronica X | 38 s | no session yet |
| Secret Agent Clank | 54 s | no session yet |
| Silent Hill 3 | 88 s | its longest session, of 2026-11-19 00:00, whole: 120 frames, 2 of 2 |
| SSX Tricky | 59 s | 900 frames of 2026-11-27 15:42, 18 of 18 |
| Jak and Daxter, inside WSL | 27 s | 600 frames of 2026-11-19 23:01, 12 of 12 |

- **What each run interpreted.** Where the session is the one checked the day
  before (both Agent Under Fire folders), the run interpreted what it did then,
  to the cycle: 54,009,560 and 117 EE cycles of 5,302,517,764. The sessions
  the rule chose in the other folders are not those checked then. Gran
  Turismo 3's, Jak and Daxter's and SSX Tricky's reach the frame at the same EE
  cycle as those did and interpreted as much (111, 104,514 and 111 cycles);
  Killzone's and Silent Hill 3's interpreted 111, as theirs did. Inside WSL,
  86,174 cycles, as the session checked at 0.4's update (2026-11-25), another
  of the same evening, did.
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were: two cards in each folder that
  has been played, none changed; the two never played have none.
- **Counting once more:** SSX Tricky's folder counts its profile once more
  after its next session of 3 minutes. Jak and Daxter's on Windows still does:
  its round was waiting before this update too. The other folders have no
  counts.

## 0.5 (ADR 0063)

### What it holds, and how it is made (2026-11-27)

The maintainer's words: "Handle release 0.5".

Since 0.4, 0.5 holds:

- the menu over the game, opened with Esc, with Reboot, and the window's close
  button asking first (ADR 0060);
- PCSX2 v2.9.198, with PS2Native's second change to PCSX2's code, a missing
  include (ADR 0062; module version 7).

It is made as 0.4 was, by the scripts in the repository for the first time
(ADR 0061: `release.ps1`, `release.sh`, `time-games.ps1`):

1. The version 0.5, committed and pushed.
2. The runtime's profile of play made again on each system, the training
   folders brought up to date first. The last profile was made at v2.9.189.
3. The trees the downloads come from built with it and tested.
4. Both downloads made and tried, a folder of 0.4's download brought up to
   date among the tries.
5. The release's runtime timed against stock PCSX2 v2.9.198.
6. A draft for the maintainer.

### Made and tried (2026-11-27)

The version committed and pushed as `bbe4e56` (23:26 UTC). Both downloads
made from it at the same time by the repository's scripts: `release.ps1` on
the hidden desktop, 23:27 to 00:01 UTC; `release.sh` inside WSL, 23:27 to
00:13. The logs are in `build\release\0.5\logs` and, inside WSL, in
`build/release/0.5/logs`.

**The training folders.**
- **Windows:** kit15's seven were brought up to date by the wizard of a first
  PS2Native folder made from the tree, and compiled by their own `ps2n-remake
  --before-play`, in 14 to 163 s each. Their modules had been module version
  6, compiled at ADR 0061's rehearsal.
- **Linux:** `build/kit-measure`'s seven, in 8 to 784 s each. Agent Under
  Fire's nine executables took the 784 s, beside the Windows build.

**The runtime's profile of play.**
- **Windows:** 746 s, its counting tree built again at v2.9.198 within them
  (474 steps).
- **Linux:** 905 s, likewise (456 steps).
- **Every training run of a session** was the session at every fingerprint
  compared: 216 over 10,800 frames, 186 over Killzone's whole session, and 60
  over 3,000 frames of the first sessions.
- **The release trees** compiled every object again with the new profiles: 753
  on Windows, 738 on Linux.

**The tests,** none skipped:
- Windows' release tree, 554 of 554;
- Linux's release tree, 553 of 553; its development tree, 556 of 556;
- the tools' unit tests, 2 of 2 on each;
- with the runtime built with link-time optimization, the three comparisons of
  `dma/vif/stcycl` are disabled and did not run.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.5-windows-x64.zip` | 115,355,565 | `a46f0ec03f49daca042b1d1c7f56c371e26938bdb9bc3d96a3727d16335a6395` |
| `PS2Native-0.5-linux-x64.tar.xz` | 144,399,968 | `e25a07c349557b73cefa0068dd2c1be8554f77828d505e93c2eac1e62136ecce` |

- **Their licences** name PS2Native 0.5, commit `bbe4e56`, and PCSX2 v2.9.198
  with PS2Native's two changes, whose patches are in `licences\PCSX2-changes`.
- **The folders:** 490 files on Windows, 595 on Linux, one more than at the
  rehearsal (the second patch); 0.4's Windows folder had 489. Neither holds a game or PCSX2's patches. The
  Linux folder's texts name no path of this computer.

**Each download, unpacked elsewhere:**
- **Its runtime** read Silent Hill 3's `.chd` with nothing but the system on
  `PATH`.
- **Its wizard** made Jak and Daxter from the disc image (14 s on Windows, 12 s
  on Linux, the executable alone), and then found that folder up to date.
- **The maintainer's session `20261119-110909`,** run again whole from that
  folder, was the session at every one of its 167 fingerprints on both systems:
  - 209 s on Windows, 204 s on Linux;
  - the same 41,554,654,904 EE cycles on both, 58.6% of them interpreted, as in
    a first session: the same as 0.4's downloads.
- **The pace record on Linux:** that run wrote down its pace, 27 stretches.
- **The update path:** a copy of the Jak and Daxter folder 0.4's own download
  made was brought up to date by 0.5's wizard ("Made with PS2Native 0.4.
  Brought up to date (PS2Native 0.5).") and compiled again (9 s on Windows, 7 s
  on Linux). The start of the session run again from it was the session at
  every fingerprint compared (18 over 900 frames, 12 over 600), and the wizard,
  asked again, found it up to date.

**The maintainer's own folders** were not touched: their PS2Native folders and
game folders hold `d50ef76`'s programs.

**The release's runtime, timed** alone on the computer, twice: `time-games.ps1`
on the hidden desktop, then inside WSL `release.sh --parts stock,time`, 00:14
to 00:26 UTC; and again with `-Parts time` and `--parts time`, 00:39 to 00:50.

- **Stock PCSX2's trees** were built as PCSX2's releases are, at v2.9.198:
  link-time optimization, no profile, none of PS2Native's changes but the one
  that only lets PCSX2's source compile here. Both had been built at v2.9.198
  for the move (ADR 0062); each built again in about 20 s.
- **On Windows:** copies of kit15's four folders, with their own counts, ran on
  the release's runtime (`<game>-release`) and on stock PCSX2's
  (`<game>-stock`). **Inside WSL** both took `jak-vut`'s modules.
- **How:** two rounds in turns each time, both sides with VU1 on PCSX2's VU
  thread, the maintainer's timed sessions. Why a second timing is below. The
  ratios are of the means of both, four rounds, as decided before the second
  was run.

| Game | Stock PCSX2 v2.9.198 | 0.5 | Ratio | 0.4's (against v2.9.189) |
|---|---:|---:|---:|---:|
| Jak and Daxter | 33.70, 33.21; 33.69, 32.94 s | 33.02, 32.87; 32.94, 32.58 s | 0.98 | 0.93 |
| Gran Turismo 3 | 18.04, 18.42; 18.18, 18.46 s | 18.23, 18.65; 18.59, 18.66 s | 1.01 | 1.00 |
| Agent Under Fire | 26.12, 26.19; 26.20, 25.99 s | 25.43, 25.55; 25.60, 25.50 s | 0.98 | 0.97 |
| Killzone | 32.65, 32.71; 33.11, 33.20 s | 30.91, 31.39; 31.27, 30.95 s | 0.95 | 0.94 |
| Jak and Daxter, under WSL 2 | 36.67, 36.57; 36.46, 36.50 s | 35.74, 35.86; 35.66, 35.92 s | 0.98 | 0.96 |

- **Each timing alone** gave 0.98, 1.01, 0.97, 0.95 and 0.98, then 0.98, 1.02,
  0.98, 0.94 and 0.98.
- **Agent Under Fire's runs,** on both sides, part from the session at frame
  1,900, as in 0.4's timing: its runs with the thread on do not repeat (ADR
  0051).
- **Every other run** was the session at every fingerprint.
- **Gran Turismo 3's difference** is smaller than its rounds' spread.

**Jak and Daxter on Windows, looked at.** In the first timing its compiled run
took 32.95 s on average, where 0.4's took 31.77 s on the same session, and stock
PCSX2 33.45 s, where it took 34.04 s on 0.4's day. The other three games'
compiled runs were within 0.2 s of 0.4's. Under WSL 2 the compiled run was 0.33
s faster than 0.4's, its ratio rising because stock PCSX2 there was faster.

- **Before the move:** ADR 0061's rehearsal (`224d896`, PCSX2 v2.9.189, one
  round) had measured 33.02 s already.
- **Not the runtime's profile of play.** The same code was built twice in a
  runtime-only tree, as the counting tree is: with 0.4's profile
  (`runtime-windows-before-rehearsal.profdata`), and with 0.5's as a control.
  Each ran Jak and Daxter's session on the same modules, in turns with the
  release's runtime, two rounds (`build\measure\trial-prof`):
  - with 0.4's profile, 32.19 and 32.49 s;
  - with 0.5's, 32.03 and 32.38 s;
  - the release's runtime, 32.44 and 32.14 s.
- **A timing differs from the next by about 2%.** There the release's runtime
  took 32.29 s, 20 minutes after the same runtime, folder and session had taken
  32.95 s. Hence the second timing.
- **What stays:** over both timings the compiled run took 32.85 s, about 3% more
  than 0.4's 31.77 s, and stock PCSX2 33.39 s, about 2% less than on 0.4's day.
  0.4's two runs (31.84 and 31.69 s) are the fastest of this session's timed
  compiled runs with the thread on in `build\measure\results.txt`. Those of
  2026-11-22 took 32.07 to 33.00 s, today's 32.03 to 33.02 s. Whether 0.5 lost
  something 0.4 had, or 0.4's timing fell well, is not known: 0.4's runtime
  cannot load modules of version 7 to be timed beside 0.5's.

### Published, and the maintainer's folders given its programs (2026-11-28)

The maintainer's answers: "1. Yes", "2. Yes", "3. Yes", "4. No" (ADR 0063).

- **Published** at 08:23 UTC by the session (`gh release edit v0.5
  --draft=false`), a pre-release, the tag `v0.5` on `bbe4e56`. GitHub gives the
  files' sizes as 110 MB and 138 MB. Fetched without signing in, each comes
  whole (115,355,565 and 144,399,968 bytes).
- **The website and the README** moved to it: the downloads, the platforms'
  lines, Phase 5's paragraph with 0.5's figures and why Jak and Daxter's rose,
  the roadmap's lead, and PS2Native's two changes to PCSX2's code where the
  page still said one. The charts are dated measurements and stay as they were.
- **Their PS2Native folders** made again from `bbe4e56` (`release.ps1 -Parts
  theirs`, `release.sh --parts theirs`), in 3 s each. `build\kit` holds the
  Windows download's 490 files and `build/PS2Native` inside WSL the Linux
  download's 595, the same bytes, their games and PCSX2's patches aside. The
  licences in each name 0.5 and the commit. On Windows the three records
  written since the commit were set aside while `build\kit` was made (the part
  refuses a tree with changes), and put back the same bytes.
- **Their game folders** given its programs by that folder's wizard and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again -Except
  SLES_505.39`, and `update-games.sh` with the same parts): each compiled its
  game again; the start of the session the scripts' rule chose was run again
  with the new programs; the wizard was asked again; the memory cards were
  compared.

| Folder | Compiled in | Its start run again |
|---|---:|---|
| 007 - Agent Under Fire (nine executables) | 327 s | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | 94 s | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | 22 s | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Jak and Daxter | 58 s | 900 frames of 2026-11-23 10:47, 18 of 18 |
| Killzone | 112 s | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Resident Evil – Code: Veronica X | 38 s | no session yet |
| Secret Agent Clank | 55 s | no session yet |
| Silent Hill 3 | 88 s | its longest session, of 2026-11-19 00:00, whole: 120 frames, 2 of 2 |
| SSX Tricky | 59 s | 900 frames of 2026-11-27 15:42, 18 of 18 |
| Jak and Daxter, inside WSL | 27 s | 600 frames of 2026-11-19 23:01, 12 of 12 |

- **What each run interpreted** is what the same sessions' runs interpreted at
  the update of 2026-11-27, to the cycle: 54,009,560 and 117 EE cycles in the
  two Agent Under Fire folders, 104,514 in Jak and Daxter's, 111 in the other
  four that were checked, 86,174 inside WSL.
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were: two cards in each folder that
  has been played, none changed; the two never played have none.
- **Counting once more:** Jak and Daxter's folder on Windows and SSX Tricky's
  count their profiles once more after their next session of 3 minutes, as
  both were waiting to before this update. The other folders have no counts.
- **Jak and Daxter's 3%** is not looked into further, at the maintainer's word.

## A second controller (ADR 0064)

### Built (2026-11-28)

At the maintainer's words ("Can you add 2 controllers support? I think
currently we only support 1 controller but I could be wrong"). Until then port 2
was empty, as PCSX2 has it by default; only the controller called `SDL-0` was
given to port 1; the menu set port 1's controls only; and a session kept port
1's controller only, which is why ADR 0060 had left a second player out.

- **Port 2's controller** (`host/main.cpp`, `ConnectSecondController`): put in
  between two frames as PCSX2 puts one in when a port's type changes while a
  game runs. The type goes into the core's settings and its configuration
  (`Pad2/Type`, `EmuConfig.Pad.Ports[1]`), then `Pad::LoadConfig` makes the
  DualShock 2 with PCSX2's 50 "eject ticks", so that the console sees one
  plugged in; then the bindings are loaded again.
  - In the settings too: the core reads the ports' types from them again when
    a game's executable starts (`VMManager::ApplyCoreSettings`), and binds a
    port's inputs only where it takes a controller to be there
    (`InputManager::AddPadBindings`).
  - When: at the first frame, where player 2's own keys came with the
    controls; when a controller player 2 plays with connects; when the menu
    gives player 2 something to play with. Port 2 is set empty when the machine
    starts, whatever the controls say, so that each of those is a moment a
    session writes down. It stays until the run ends.
- **Controllers given out** (`GiveControllers`, `menu::GiveController`):
  those connected since the last frame, at the next, in the order of their
  numbers. One that a player's controls already name is theirs. Otherwise:
  player 1's, beside the keys, where the controls are the defaults and player 1
  has no controller connected; player 2's, where player 1 plays with another
  controller that is connected and player 2 with none. Each gets the mapping
  PCSX2 makes for it (`GetGenericBindingMapping`) and its motors. Any
  controller now, where only `SDL-0` was before.
- **The menu** (`host/menu.cpp`):
  - "Player 1" and "Player 2" at the top of the Controls page; the page shows
    and sets the one chosen, player 1 each time the menu opens. A controller's
    L1 and R1 go from one to the other.
  - "Play with" lines name the player each controller plays for.
  - For player 2 before port 2 has its controller, the page says what is
    missing: "Player 2 has nothing to play with yet. Give them a controller
    below, or keys: the game sees a second controller from then on."
  - An input, and a controller, play for one player at a time: a key or button
    set for one is taken from the other's controls (`TakeFromOther`), and a
    controller chosen to play for one is taken from the other
    (`TakeController`).
  - "Default controls" puts back PCSX2's keys for player 1 and nothing for
    player 2, and gives out the controllers connected again in order.
  - The page is shown again when a controller connects or goes while the menu
    is open (`menu::Refresh`); before, it showed them as they were when it
    opened.
- **Player 2's controls kept:** read and written as a DualShock 2's whatever
  the settings say port 2 holds, since `Pad::CopyConfiguration` copies only
  the inputs of the type they name. The file calls port 2 a DualShock 2's where
  player 2 has any input.
- **A session** (`host/session_record.cpp`):
  - `<frame> connect 2` where port 2 got its controller, `<frame> pad2 <18
    bytes>` for its changes.
  - A run of it again puts the controller in at that frame (`session::ConnectAt`,
    in `OnGuestFrame`), before giving the controllers their states.
    `PadData` gives port 2 its bytes as it gives port 1 its own.
  - The run's report says how many of port 2's changes were written down, and
    at which frame it was put in; a replay's, that it was put in.
- `ps2n-host -help` says so.

### Checked (2026-11-28)

On Windows, with the development tree's runtime (Agent Under Fire's code built
in), each session in a window of 1280 by 720 on the measurement's hidden
desktop, muted, on Direct3D 12 (`build\measure\players-64.ps1`).

- **The menu:**
  - Esc, Controls, Player 2: the page said that player 2 had nothing to play
    with yet.
  - Two keys set for player 2. The check meant Cross and Start; they went to
    Circle and Select, because a controller connected to this computer added a
    "Play with" line the steps had not counted.
  - With the first key, the page said player 2's controller is connected to
    the game from now on, and the session has `457 connect 2`. `controls.ini`
    has `[Pad2]` with `Type = DualShock2` and the two keys.
  - The two keys pressed in the game are in the session's `pad2` lines.
  - Again with the final programs, the controls written beforehand with
    player 1 on keys only: player 2's Cross set to K, which is player 1's
    Cross key, and Start to N. K left player 1's Cross, as an input plays for
    one player. The session has `439 connect 2`, and player 2's K and N
    pressed in the game.
- **A controller of the computer's:** an XInput controller connected to this
  computer (`SDL-0`) was given to player 1 by the default controls, as a
  player would have it. The checks after wrote the controls beforehand with
  keys only, so that a check never makes it vibrate. docs/development.md says
  so.
- **Player 2's own keys at the start:** with the controls written beforehand,
  player 2 on keys of their own, the controller went into port 2 at frame 1
  (`1 connect 2`). Player 2's presses are in 13 `pad2` lines.
- **Run again without a window** (`game.ps1 -Replay`), with the final
  programs: the three sessions are the session at every fingerprint, 19 of 19,
  20 of 20 and 13 of 13, compiled (`ps2n-static`) and on stock PCSX2's
  recompilers (`stock-jit`) alike.
- **The console reads port 2:** the second session run again with its
  `connect 2` and `pad2` lines taken out parts from it at frame 200. With
  them, it is the session throughout.
- **Sessions written down before,** two of the menu's check of 2026-11-26 (982
  and 988 frames, a reboot in each), run again with these programs: the
  session at every one of 19 fingerprints, each.
- **The games' own pages:** Agent Under Fire's language page and Gran Turismo
  3's take player 1's controller only.
  - On Gran Turismo 3's, played on stock PCSX2's recompilers, player 2's Down
    pressed eight times did not move it; player 1's, once, did. On a console
    too, many games read only the first controller in their menus.
  - No game's mode for two players was reached in these checks: getting there
    with keys sent blind, through the intro films, takes more runs than it was
    worth. It is the maintainer's to try, with two controllers.
- **Tests:** every test passes: on Windows 556, and 554 in the module tree;
  on Linux, inside WSL, 556 and 553. The module trees have the same three
  comparisons disabled; none skipped. Linux was built and tested only: its
  window was not opened.
- **The runtime's profile of play** no longer fits six of the host's functions
  changed here: `OnGuestFrame`, `OnInputDeviceConnected`, and the session's
  `LoadReplay`, `FrameStart`, `ApplyInput` and `Finish`. The module trees'
  compiler says so, and compiles them without it. Each runs at most once a
  frame, none is the game's code, and the next release makes the profile
  again.

### The maintainer's answers, and their folders given a second controller (2026-11-28)

The maintainer's answers: "1. Yes" (to committing and pushing), "2. Yes" (to
their game folders given these programs, so that they can try two
controllers).

- **The development tree's tests run again** before the commit: the 556 above
  had run on a build from before the last change to the menu (its page shown
  again when a controller connects or goes). On the final programs: 556, every
  one passing, none skipped.
- **Committed and pushed:** `1993dc8`, 11:07 UTC.
- **Their PS2Native folders** made again from it by the scripts' first parts:
  `build\kit`, and inside WSL `build/PS2Native`, after `~/ps2n` was brought to
  the commit (no file differing from it). The licences in each name the
  commit.
- **Their game folders** given its programs by that folder's wizard and checked
  (`update-games.ps1 -Except SLES_505.39`, `update-games.sh`, every part): each
  compiled its game again; the start of the session the scripts' rule chose was
  run again with the new programs; the wizard was asked again; the memory cards
  were compared.

| Folder | Compiled in | Its start run again |
|---|---:|---|
| 007 - Agent Under Fire (nine executables) | 341 s | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | 93 s | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | 23 s | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Jak and Daxter | 59 s | 900 frames of 2026-11-23 10:47, 18 of 18 |
| Killzone | 112 s | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Resident Evil – Code: Veronica X | 38 s | no session yet |
| Secret Agent Clank | 54 s | no session yet |
| Silent Hill 3 | 88 s | its longest session, of 2026-11-19 00:00, whole: 120 frames, 2 of 2 |
| SSX Tricky | 59 s | 900 frames of 2026-11-27 15:42, 18 of 18 |
| Jak and Daxter, inside WSL | 26 s | 600 frames of 2026-11-19 23:01, 12 of 12 |

- **What each run interpreted** is what the same sessions' runs interpreted at
  0.5's update, to the cycle: 54,009,560 and 117 EE cycles in the two Agent
  Under Fire folders, 104,514 in Jak and Daxter's, 111 in the other four that
  were checked, 86,174 inside WSL. None of these sessions has port 2 in it.
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were: two cards in each folder that
  has been played, none changed; the two never played have none.
- **Counting once more:** Jak and Daxter's folder on Windows and SSX Tricky's
  count their profiles once more after their next session of 3 minutes, as
  both were waiting to before this update. The other folders have no counts.
- **Two players** are the maintainer's to try. None of their folders keeps
  controls of its own, so two controllers connected, before the game or while
  it plays, go to player 1 and player 2 in turn; or player 2's keys are set in
  the menu (Esc, Controls, Player 2).

## The project's files cleaned up (ADR 0065)

### What was deleted, and what was kept (2026-11-28)

The maintainer's words: "Everything related to this project is taking a lot of
space. Can you do some clean-up? Games, old tests that aren't used anymore...
Also fyi, I finished Jak and Daxter 100% so, unless you still use my recordings
for tests, you can delete it."

- **What is still read was found first:**
  - the scripts' defaults;
  - the lists in the build tree: `build\measure\timed.txt` and
    `build\pgo\training*.txt`, and inside WSL `build/timed.txt` and
    `build/pgo/training*.txt`;
  - the captures and profiles the build trees are configured with (their
    `CMakeCache.txt`);
  - docs/development.md's procedures.

  Everything else in the build tree had been left by trials, measurements and
  checks.
- **Jak and Daxter's two sessions still in use** were copied to
  `build\measure\sessions\jak`. Each file was compared with its original (its
  SHA-256 and its time). The lists that named the originals now name the copies:
  - `timed.txt` and `training-vut.txt` on Windows;
  - `timed.txt` and `training-03.txt` inside WSL.

  Then every disc, folder and session the lists name was found to be there.
- **Deleted on Windows,** one folder at a time, at below-normal priority. Before
  each one the deletion waited while a game was played; none was. Sizes are
  counted from the files' sizes before (GB of 2^30 bytes, as Windows counts
  them):

| What | Counted |
|---|---:|
| 34 measurement folders no list names (`build\measure`: `kit` to `kit14`, `kit57`, `kit-new3`, `kit-wiz`, `jak57`, `jaklag`, `pace`, `syncdetail-clank`, `v01`, trials of updates and of profiles) | 95.5 GB |
| Game runs' files in the development tree (`ps2n\tests\game`, 1,321 runs since 2026-11-10; `sync`, `sync-all`) | 43.9 GB |
| Eleven build trees of trials (`windows-clang-imports`, `-rt-check`, `-vu0fix`, `-trial`, `-trial-prof`, `-trial-stock`, the three `-rpgo-` trees, and the two at v2.9.170) | 15.2 GB |
| One-off checks and copies (`kit-for-others`, `kit-check`, `notice-folder`, `notice-replay`, `p43`, `release-check`, `trial`, three copies of PCSX2's source) | 6.0 GB |
| Releases 0.2 to 0.4 and the rehearsal's files, and 0.1's two downloads, all of them on GitHub | 5.9 GB |
| Seventeen old runs' folders in `build\game` | 0.9 GB |
| Their Jak and Daxter folder | 0.9 GB |
| `SLES_505.39`, an early check's folder in `build\kit\games` | 0.6 GB |
| 344 old logs at the root of `build` | 0.01 GB |

- **Free space on C:**
  - 258.2 GB before;
  - 439.8 GB after the first pass;
  - 441.3 GB after their folder, the early check's and the logs;
  - 461.3 GB at the end, after WSL's disk was compacted and the session's own
    old scratch files (0.7 GB) were deleted.

  The two passes gave 183.1 GB, 14 GB more than their counts add up to. Why
  was not looked into.
- **Deleted inside WSL,** by a script that stopped if anything of PS2Native ran
  there (nothing did). Sizes are counted the same way:

| What | Counted |
|---|---:|
| Releases 0.2 to 0.4 and the rehearsal's files, and 0.1's archive | 10.1 GB |
| Folders of trials and checks (`v01`, `kit-linux-adr44`, `kit-linux-adr45`, `trial-update`, `update-trial`, `patch-01-before`, `pcsx2-trial`, `linux-variants`, `check-jak`, `window-check`, an archive of 0.1) | 7.0 GB |
| Four build trees of trials (`linux-clang-rt-check`, `-rt-count`, `-trial`, `-trial-stock`) | 4.0 GB |
| LLVM's download (the toolchain unpacked from it stays) | 1.8 GB |
| `kit-linux`, the folder `kit.sh` makes when given none, made again by it | 1.7 GB |
| Two measurement folders no list names (`kit-measure`'s `Jak and Daxter - The Precursor Legacy` and `jak-new`) | 1.6 GB |
| Their Jak and Daxter folder | 0.8 GB |
| 101 old logs at the root of `build` | 0.01 GB |

- **Inside WSL,** 59 GB was used before and 32 GB after.
- **WSL's disk file** then went from 63.9 GB to 35.8 GB, in four steps:
  - `fstrim -av` as root told the virtual disk which of its blocks are free;
  - the distribution was stopped. Nothing ran there but what this session's
    own check had started;
  - `wsl --manage Ubuntu-22.04 --compact` (WSL 3.0.5);
  - WSL was looked at again. The clone was at `1993dc8` with nothing
    differing from it, `git fsck --connectivity-only` found no fault, clang
    22.1.3 ran, and the four build trees were there.
- **Kept:**
  - the trees in use, the captures they are built with, the profiles of play,
    and the measurement folders the lists name (`build\measure\kit15`;
    `build/kit-measure` inside WSL, but for the two above);
  - the copies of the maintainer's memory cards each update made, 0.7 GB, with
    Jak and Daxter's cards as they were in its folder
    (`build\measure\update-games\saves`);
  - 0.5's files, where the Jak and Daxter folder its download made is the next
    release's `-Earlier`;
  - 0.1's own folder;
  - the old scripts of `build\measure`.

  Outside the build tree nothing was touched:
  - their discs, and the folders extracted from them, in `C:\ps2`, 45 GB then
    (Silent Hill 3's disc image went later, below);
  - the old project, 1.9 GB;
  - `deps`, 3.9 GB.
- **Their game folders now:** eight on Windows: 007 – Agent Under Fire, Agent
  Under Fire, Gran Turismo 3, Killzone, Resident Evil – Code: Veronica X,
  Secret Agent Clank, Silent Hill 3, SSX Tricky. None inside WSL.
- **The default lists of training runs** (`build\pgo\training.txt` on both
  systems) had named folders now deleted (`kit13`, and a folder of
  `kit-measure`). They now hold the runs 0.4 and 0.5 were trained on, the
  same as `training-vut.txt` and `training-03.txt`.

### Silent Hill 3, and Primal's disc in its place (2026-11-28)

The maintainer's words: "Also I don't think silent hill 3 is used by me, if
it's not useful for tests, feel free to delete it. If you only use it because
it's a different file type, don't worry I'm preparing Primal game that will
also be CHF file type".

- **What used it:** two things, both because its disc image was the one `.chd`
  among the maintainer's games:
  - a release's check that the runtime of its downloads reads such a disc
    (`-Disc`: 0.5's log says "boot SLES_514.34");
  - one of the seven training runs of the profile of play, on each system:
    `sh3-boot`, 3,000 frames without a session.

  Their game folder of it was used by nothing.
- **Primal's disc read in its place:** `ps2n-host -disc-executables` was run
  as `release.ps1` runs it, from 0.5's unpacked download, with nothing but
  Windows on `PATH`.
  - Primal's `.chd` gave "boot SCES_511.35", exit 0.
  - Silent Hill 3's, before it was deleted, gave "boot SLES_514.34", exit 0.
- **Deleted:**
  - their game folder of it, 0.7 GB, and the copy of its memory cards;
  - `kit15\games\sh3`, 0.6 GB;
  - `kit-measure/games/Silent Hill 3` inside WSL, 0.8 GB;
  - its run in the four lists of training runs;
  - `C:\ps2\silent-hill-3`, its `.chd`, 2.0 GB.
- **Deleted from `kit15` too:** 37 folders no list names, 5.0 GB of files of
  their own, the rest of their files hard links to the measured folders:
  - older timings' twins (`-r3`, `-r4`, `-s4`, `-rv`);
  - the last timing's `-release` and `-stock`, which `time-games.ps1` makes
    again at every timing;
  - trials' copies (`-drift`, `-win`, `-chk`, `-db`, `-pkg`, `-pkgfalse`,
    `-c05`, `-p04`) and an empty folder.
- **Free space on C:** 460.8 GB before, 467.7 GB after the build tree's part,
  469.8 GB after the disc image, 470.1 GB after WSL's disk was compacted
  again, to 35.0 GB.
- **The lists:** six training runs on each system. Every disc, folder and
  session the lists and `timed.txt` name is there.
- **Primal's folder** in `build\kit\games` was made by the maintainer that
  morning, with their PS2Native folder's wizard. It has no session yet. A
  measurement folder made from its disc, for its boot among the training
  runs, waits until it plays.

## The wizard's icon (ADR 0066)

### Built and checked (2026-11-28)

The maintainer's words, with two pictures of the wizard making Primal, its
title bar and its taskbar button showing Windows' default icon: "why isnt our
ps2n icon being used buy the wizard?". Then, to fixing it: "2. Yes".

- **Why it had none:** `ps2n-wizard.exe` carries PS2Native's icon as resource
  1 (`assets/ps2n.rc`). Qt's window class takes an executable's icon only when
  it is named `IDI_ICON1` (`QWindowsContext::registerWindowClass`), and
  otherwise takes Windows' default application icon. The game's window and
  ps2n-remake's load resource 1 themselves; the wizard did not. On Linux the
  icon, a resource of Qt's, had been given to ps2n-remake and the launcher only.
- **The change:** `wizard/main.cpp` sets the icon as the application's when
  the wizard starts, taken as `wizard/remake_main.cpp` takes it (resource 1 at
  the small and large sizes; elsewhere `:/ps2native/icon.png`).
  `wizard/targets.cmake` compiles that resource into the wizard on Linux.
- **Built:**
  - `build\windows-clang-module` in 46 s, the wizard's `main.cpp` compiled
    again and the programs linked;
  - inside WSL, `build/linux-clang-module` in 34 s, the icon's resource and
    `main.cpp` compiled into the wizard.
- **Checked on the hidden desktop.** A copy of 0.5's runtime held the new
  wizard and 0.5's. Each was opened in turn, its window found, the icons read
  back from it (`WM_GETICON`, and its window class's), saved as pictures and
  looked at:

| Wizard | Its window's own icons | Its window class's icon |
|---|---|---|
| This tree's | 32×32 and 16×16, PS2Native's blue emblem | 32×32 |
| 0.5's | none | 32×32, Windows' default application icon, as in the maintainer's pictures |

- **Not looked at on Linux:** a window opened inside WSL appears on the
  maintainer's screen. The build is the check there.
- **No test runs the wizard,** so the test suites were not run for this
  change.
- **The maintainer's answers:** "1. Yes" to committing and pushing it; "2.
  Agree" to their PS2Native folder getting the new wizard with the next
  release, since an update now would compile their eight games again for the
  icon alone.

## The pointer hidden in full screen (ADR 0068)

### Built (2026-11-28)

The maintainer's words: "Can you hide the mouse when on full-screen? I'm not
sure what's the best policy to avoid messing with Mouse1 or mouse swipes if
it's used as keybinds. Maybe hide it when clicking the game view? And show it
if the mouse moves?"

- **What the mouse reaches,** read first: the window passes the pointer, its
  buttons and its wheel to the menu over the game alone (`host/main.cpp`,
  `OnWindowPointer*`), which takes them only while it is open
  (`host/menu.cpp`); the menu's control capture leaves the pointer's events to
  the menu; the wizard has none of PCSX2's controller pages. No game gets a
  click or a move.
- **The rule,** `host/pointer_hiding.h`, without a platform's window: covering
  the screen, the pointer hides once still for two seconds, and at once when
  one of its three buttons goes down over the picture, unless the pointer is
  used (the menu open: then it waits two seconds again); a move shows it, a
  move being a new place on the screen; the window covering the screen, or no
  longer, shows it.
- **Windows** (`host/window.cpp`): a move is told by the place on the screen
  (`ClientToScreen`), so that the window covering the screen under a still
  pointer is not one; the pointer is hidden by answering `WM_SETCURSOR` over
  the picture with none, and set at once where it is over the picture when
  the rule changes its mind; a timer of the window's asks the rule again when
  it wants to be. The window answers `window::kPointerMessage` (`WM_APP +
  0x51`) with whether the pointer is hidden, for a check.
- **Linux** (X11): a move by `MotionNotify`'s place on the screen (`x_root`,
  `y_root`); hidden, the window is given a cursor with no pixels (a 1-by-1
  bitmap with an empty mask), shown, none of its own, the desktop's as before;
  the loop that serves the window wakes when the rule wants to be asked. Its
  covering the screen is followed whoever asked for it (`_NET_WM_STATE`).
- **The runner** tells the window that the pointer is used while the menu is
  open (`Listener::pointer_used`, `menu::IsOpen`), and the window tells the
  menu when the pointer hides (`Listener::pointer_hidden`,
  `menu::OnPointerHidden`): the menu forgets where it was, so that, opened
  meanwhile, it shows no item as pointed at by a pointer no one sees.
- **The unit test,** `tests/unit/host_tests.cpp` (`unit/host`), in the tools'
  tree, which needs no PCSX2: eight cases (never hidden in a window; hidden
  after two seconds still, not after 1.999; shown by a move and still from
  then; the same place said again not a move; hidden at once at a click; never
  hidden while used, hidden two seconds after; hidden when the menu opens,
  until moved; shown when the window stops covering the screen).
- **`ps2n-host -help`** says it under `-window`, and `window-check.ps1` has a
  `pointer` step, which asks the window and fails the check where the answer
  is not the one given.
- **Built:** `build\windows-clang` (with `-Reconfigure`: the unit test is new)
  and `build\tools-windows`; inside WSL, `~/ps2n` given this working tree as a
  patch (15 files differing from `2b28b49`), `build/linux-clang` and
  `build/tools-linux`. No warning on either.

### Checked (2026-11-28)

- **The unit tests:** 3 of 3 in the tools' tree on Windows and inside WSL,
  `unit/host`'s eight cases among them.
- **In a window on the hidden desktop** (`build\measure\pointer-68.ps1`,
  through `hidden.ps1`): a muted session of Agent Under Fire with the
  development tree's runtime, its controls written beforehand on keys only, so
  that no controller of this computer was given anything. The script moved,
  clicked and pressed keys in the window, and asked it 22 times whether the
  pointer was hidden (`pointer` steps). Every answer was the one expected:

| Seconds | Done before | The window's answer |
|---:|---|---|
| 10, 11.5 | in a window of 1280 by 720; moved, then a click | shown, shown |
| 13, 15 | F11 at 12.2: covering the screen | shown, hidden |
| 16.5, 17.5, 19.5 | moved at 16 | shown, shown, hidden |
| 20.6 | moved at 20, a click there at 20.3 | hidden |
| 23 | Esc at 21.2: the menu open | hidden |
| 24.5, 28 | moved at 24 | shown, shown |
| 29 | a click beside the menu's panel at 28.5 | shown |
| 33.5 | Esc at 30.2: the menu closed | hidden |
| 34.5 | moved at 34 | shown |
| 35.5, 38.5, 39.5 | F11 at 35.2: a window again; a click at 39 | shown, shown, shown |

- **The session it wrote down** (1,498 frames, the menu open once for 9.0 s)
  runs again without a window as itself: at every one of its 29 fingerprints,
  to the same EE cycle (8,829,665,287) and the same sound at its last frame.
- **Every test of the development tree** (`test.ps1`, 196 s): 556 passed, 0
  failed, 0 skipped, 0 disabled; the tools' unit tests 3 of 3.
- **Not seen on a screen:** the hidden desktop has no pointer to see, and a
  check on the maintainer's own screen would take their mouse. Inside WSL a
  window appears on that screen: there the build and the unit test are the
  check.

### The maintainer's answers, and their folders given the pointer's rule (2026-11-28)

"1. Ok, we might need to change the rule in the future. I'm not sure how it
works on PCSX2, but if it allows to bind mouse movement or mouse clicks, we may
need to change things." "2. Yes" (to committing and pushing). "3. Sure" (to
their game folders given these programs after the commit).

- **What PCSX2 allows,** read in its source for them
  (`pcsx2-qt/Settings/InputBindingWidget.cpp`): while one of a controller's
  inputs waits for its binding, a click binds that mouse button
  (`MakePointerButtonKey`), and a turn of the wheel the wheel's direction,
  always; a move of 50 pixels or more binds the mouse's moves, X or Y, only
  where "Enable Mouse Mapping" is ticked (`UI/EnableMouseMapping`, off by
  default). With moves bound, `InputManager::UpdateHostMouseMode` asks the
  frontend for relative mode with the pointer hidden. PS2Native's menu sets
  none of these, and its window gives the core no pointer events.
- **Committed and pushed:** `0eb94a6`, 13:33 UTC.
- **Their PS2Native folders** made again from it by the scripts' first parts:
  `build\kit`, from `build\windows-clang-module` built again (49 s: the
  runtime linked with link-time optimization and the profile of play, as a
  release has it), and inside WSL `build/PS2Native`, after `~/ps2n` was
  brought to the commit. The licences in each name the commit, no file
  differing from it. The wizard's icon (ADR 0066) came with them.
- **Their game folders** given its programs by that folder's wizard and checked
  (`update-games.ps1`, every part): each compiled its game again; the start of
  the session the scripts' rule chose was run again with the new programs; the
  wizard was asked again; the memory cards were compared.

| Folder | Compiled in | Its start run again |
|---|---:|---|
| 007 - Agent Under Fire (nine executables) | 321 s | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | 94 s | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | 22 s | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Killzone | 112 s | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Primal | 67 s | 900 frames of 2026-11-28 12:06, 18 of 18 |
| Resident Evil – Code: Veronica X | 39 s | no session yet |
| Secret Agent Clank | 54 s | no session yet |
| SSX Tricky | 59 s | 900 frames of 2026-11-27 15:42, 18 of 18 |

- **What each run interpreted** is what the same sessions' runs interpreted at
  the last update, to the cycle: 54,009,560 and 117 EE cycles in the two Agent
  Under Fire folders, 111 in Gran Turismo 3's, Killzone's and SSX Tricky's.
  Primal's, checked for the first time, the maintainer's session of 12:06,
  interpreted 111.
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were: two cards in each folder that
  has been played, none changed; the two never played have none.
- **Counting once more:** Primal's folder, which has counted how it is played
  (its counts written at 12:19), counts once more after its next session of
  three minutes, as every update has a folder with counts do (ADR 0049); SSX
  Tricky's was waiting to already. The other folders have no counts.
- **Inside WSL** (`update-games.sh`): `build/linux-clang-module` built again in
  23 s and `build/PS2Native` made again, which has no game folder. The step had
  first stopped by itself, before doing anything: the clone still held this
  session's tree sync of 13:05, older copies of the records and the new files,
  and `sync.sh` leaves a clone whose changes are not the commit's as it was.
  Nothing else differed and every one of those files is in the commit, so the
  clone was reset to `0eb94a6` and the step run again.

## Primal's boot among the training runs (ADR 0065)

### Its folders made, and its run tried (2026-11-28)

After ADR 0068's update the session offered: "Primal plays now, so its start
could also join the runs the runtime's profile is trained on; ADR 0065 left
that until it played. Say if you want it." The maintainer's answer: "Yes do
it".

- **The run:** Primal's boot, 3,000 frames with VU1 on PCSX2's VU thread, in
  Silent Hill 3's former place (`sh3-boot`): the lists' only run from boot,
  and the only one of a disc in another format, a `.chd`.
- **First, a folder made by kit15's own wizard:** its programs turned out to be
  0.2's (`kit15\runtime`, 2026-11-22). Each release's training part brings the
  measurement folder's game folders up to date, never the folder's own
  programs. The folder that wizard made had modules for runtime version 4, and
  the run stopped at once ("was built for another host (version 4, this host's
  7)"). That folder was taken away.
- **Then a PS2Native folder made for it** from `build\windows-clang-module` at
  `0eb94a6` (`kit.ps1 -Out build\measure\kit68`, a path relative to the
  repository: a full one stopped `kit.ps1`). Its wizard made Primal from the
  disc, every default accepted (`--auto`, on the hidden desktop): 62 s, 650
  files, 0.5's programs, modules for version 7. The folder was moved to
  `kit15\games\primal` and `kit68` taken away. Inside WSL the same from
  `build/linux-clang-module` (`kit.sh --out build/kit-68`), the wizard on Qt's
  offscreen platform: 85 s, 693 files, moved to `kit-measure/games/primal`.
- **The run tried alone** on each system, with the counting runtime 0.5 was
  trained with (`runtime-profile.ps1 -SkipBuild`, `runtime-profile.sh
  --skip-build`), into a profile of its own that nothing is built with
  (`build\measure\primal-boot-65.profdata`; inside WSL, `build/primal-boot-65`).
  Each loaded Primal's executable (`SCES_511.35`) and ran its 3,000 frames:
  Windows 7.2 MB of counts, 4,109 functions, in 10 s; Linux 3.5 MB, 3,813
  functions, in 9 s. The tries cleared the counting trees' raw counts of 0.5's
  training, as every training does; the profiles made from them are untouched.
- **The lists:** `primal-boot` after `killzone-play` in `build\pgo\training.txt`
  on each system: seven runs, every disc, folder and session they name there.
  The profile itself is made again for the next release, from the tree
  released.
- **Scripts:** `build\measure\primal-boot-65.ps1` and `primal-boot-65.sh`.

## Three of PCSX2's speed hacks made changeable (ADR 0069)

### Built (2026-11-28)

The maintainer's words: "From what I remember, some of the hacks/settings
(from PCSX2) aren't yet all supported by ps2n. Let's work on them, maybe
start with the most simple one(s)?"

- **What was fixed, read first:** the settings the wizard greys out
  (`wizard/settings_window.cpp`) and the runtime refuses in a game's settings
  file (`host/game_settings.h`, `kFixedSections`, `kFixedKeys`). For each, what
  PS2Native's code does with it, and where PCSX2 carries it out; and from
  PCSX2's game database (`GameIndex.yaml`, as pinned), how many games it sets
  each for. ADR 0069 lists them by what each would take.
- **The three that needed only a check:**
  - INTC spin detection (`IntcStat`): PCSX2 binds the handler of the hardware
    page that holds INTC_STAT to one that lets time pass
    (`memBindConditionalHandlers`, `IntCHackCheck` in `pcsx2/HwRead.cpp`).
    PS2Native's compiled and interpreted code read hardware registers through
    the core's handlers (`vtlb_memRead`), so they follow it at both values;
    with it off, PCSX2's recompiler reads the register directly
    (`recVTLB.cpp`), which gives the same value.
  - Wait loop detection (`WaitLoop`): PS2Native's EE reads it whenever it
    tells compiled code about a block (`PackBlock`) and at every idle loop it
    interprets; its record of a block takes a timeout loop only with it on
    (`rec_blocks.cpp`); its IOP marks a wait loop only with it on
    (`iop_provider.cpp`).
  - EE cycle skipping (`EECycleSkip`): the VU provider moves the EE's clock on
    at the end of every program, on the CPU thread, as `mVUcleanUp` does
    (`runtime/vu_interp.cpp`); with VU1 on PCSX2's VU thread, PCSX2's own
    `VU_Thread::ExecuteVU` does it.
- **`ps2n-host -pcsx2-setting <section>/<key>=<value>`:** one of PCSX2's
  settings for the run, set in the host's settings before what the host sets
  itself; at the end each must still be as given, or the run is refused
  ("the host sets that itself"). A session written down keeps them
  (`pcsx2-setting` lines in `input.txt`), and a replay is given them, those of
  the command line after them. `game.ps1 -Pcsx2Setting` (separated by
  commas) and `PCSX2_SETTINGS` in `tests/guest_test.cmake` give them to every
  run, both runs of a comparison included.
- **The tests** (`tests/tests.cmake`): for the `programs` and `sdk` suites,
  `same-as-stock-no-waitloop`, `-no-intcspin`, `-eeskip1`, `-eeskip2` and
  `-eeskip3`, beside G17's rates; for the seven console-recorded VU programs,
  `ps2autotests/same-as-stock-eeskip3`.
- **`tests/programs/intcspin.s`,** a new program: with interrupts off, it
  waits for four vertical blanks reading INTC_STAT in a loop that counts its
  reads (no idle loop, `ps2n/waitloop.h`), and says whether it read the
  register fewer than 100,000 times a blank; then for four more in an idle
  loop that only reads and tests it. In every configuration but one it says
  "fewer than 100000 reads a blank" (`intcspin.expected`).
- **The wizard** greys out the three no longer (Advanced: wait loop
  detection, INTC spin detection; Emulation: EE cycle skipping), nor keeps
  them out of a game's settings file; the runtime does not refuse them.
- **Built:** `build\windows-clang` (with `-Reconfigure`: a new program) and
  `build\windows-clang-module`, the wizard with it. The module tree's runtime
  is built with 0.5's profile of play: for the functions changed it discards
  their counts and says so, as after any change (the profile is made again
  for a release).

### Checked (2026-11-28)

- **The new tests,** 83 of them: every one passes but
  `programs/stock-interp/intcspin`. Under PCSX2's interpreter the program read
  INTC_STAT "100000 reads a blank or more". Its interpreter makes an event
  test at every branch (`intDoBranch` → `intEventTest` →
  `_cpuEventTest_Shared`, which sets `lastEventCycle`), so in a loop of four
  instructions a read never comes more than eight cycles after the last event
  test, and `IntCHackCheck` never lets time pass. The program is listed so
  (`tests/programs-known-differences.cmake`), beside `timeout`, whose loop
  only PCSX2's recompiler skips as well. Listed, its tests pass: 16 of 16.
- **Each setting reached both runs:** PCSX2 warns of each in its log, in the
  stock run and in the compiled one alike ("EE Wait Loop Detection is not
  enabled", "INTC Spin Detection is not enabled", "Cycle rate/skip is not at
  default"), and in no run at the defaults.
- **Each setting changes the stock run** (`build\measure\speedhacks-69-effect2.ps1`,
  stock PCSX2 with its recompiler, the EE cycle at which every line is
  printed, `-times`):

| Program | Wait loop detection off | INTC spin detection off | EE cycle skipping 3 |
|---|---|---|---|
| `sdk/vu` | 89 of 90 lines printed at another cycle | 81 | 28 |
| `sdk/mc` | 87 of 88 | 79 | none: no micro code |
| `vu/lower/branch` | 60 of 61 | 52 | 1 |
| `vu/games/triace` | 62 of 63 | 54 | 4 |
| `bench` | 70 of 71 | 62 | none |
| `timeout` | 59 of 60; its timeout loop 17 cycles a count, not 8 | 51 | none |

  The reads of INTC_STAT in `intcspin`'s counting loop, over its four blanks
  (a copy of the program that prints the count, `build\measure\intcspin-count.s`):

| Run | Reads |
|---|---:|
| Stock PCSX2's recompiler | 29,963 |
| The same, INTC spin detection off | 3,900,441 |
| The same, wait loop detection off | 29,965 |
| Stock PCSX2's interpreter | 3,057,389 |
| PS2Native's interpreter | 29,963 |
| The same, INTC spin detection off | 3,900,441 |

- **A game's own settings file** (`-packaged`, the file in the data folder's
  `PCSX2\gamesettings`): one that sets the three is played; one that sets the
  microVU flag hack is refused, the setting named, as before
  (`build\measure\speedhacks-69-packaged.ps1`).
- **A session's `pcsx2-setting` lines** (a session file written by hand,
  `build\measure\speedhacks-69-replay.ps1`): run again, the program ran with
  both settings off; given INTC spin detection on the command line as well,
  the command line's stood; `-pcsx2-setting EmuCore/Speedhacks/EECycleRate=2`
  was refused ("the host sets that itself, as its own options say"). A
  session written down in a window with them was not tried: the lines are
  written as the EE cycle rate's are.
- **Every test of the development tree,** before the program was listed: 638
  passed, 1 failed (`programs/stock-interp/intcspin`), 0 skipped, 0 disabled,
  of 639, in 243 s; the tools' unit tests 3 of 3.
- **Every test of the module tree:** 637 passed, 0 failed, 0 skipped, 3
  disabled (`dma/vif/stcycl`'s comparisons, as before); the tools' unit tests
  3 of 3.
- **On a game,** as G17 checked the overclock: the first 3,000 frames of
  Killzone's session of 2026-11-17 (the maintainer's, read where it is, with
  the game's own settings file and patch file it was played with, the EE
  overclock of 130% among them), run by stock PCSX2 and by
  the compiled game with the module tree's runtime and the modules of the
  measurement folder `kit15\games\killzone`, compared at every sync point,
  both runs at the setting (`game.ps1 -Config same-as-stock -Pcsx2Setting`;
  `build\measure\speedhacks-69-game.ps1`):

| Setting | Each run against the session written down | Compiled against stock | Sound at the last frame |
|---|---|---|---|
| The defaults | the session at 60 of 60 fingerprints | the same at every sync point, registers too | `D0AFFC86F746BF65`, both |
| Wait loop detection off | parts from it at frame 50 | the same at every sync point, registers too | `EDD699225D6A6549`, both |
| INTC spin detection off | parts from it at frame 50 | the same at every sync point, registers too | `68B6157AB13C95F9`, both |
| EE cycle skipping 3 | the session at 7 fingerprints, parts from it at frame 400 | the same at every sync point, registers too | `547B9EAB851E50E3`, both |

  A run at another setting is not the session: time passes otherwise than
  when it was played, and the game with it. Each took about a minute.
- **Every test of the development tree** once more, the program listed: 639
  passed, 0 failed, 0 skipped, 0 disabled, in 244 s; the tools' unit tests 3
  of 3.
- **Inside WSL** (`build\measure\speedhacks-69-wsl.ps1`): `~/ps2n` given this
  working tree (`wsl.ps1 -Sync tree`: 19 files differing from `0eb94a6`),
  `build/linux-clang` and `build/linux-clang-module` built, the wizard with
  the latter. Every test of `build/linux-clang`: 639 passed, 0 failed, 0
  skipped, 0 disabled; of `build/linux-clang-module`: 636 passed, 0 failed, 0
  skipped, 3 disabled; the tools' unit tests 3 of 3 each time.

### The maintainer's answers (2026-11-28)

"1. Yes" (to committing and pushing), "2. Nah" (to giving their game folders
these programs now), "3  ok agreed" (to the settings probably followed already
as the next step: Instant VU1 off, the game fixes that live in PCSX2's core,
fast memory access). Committed and pushed; their folders keep their programs.

### The second step: Instant VU1, fast memory access, the core's game fixes (2026-11-28)

- **Read first,** where PCSX2 carries each out:
  - Instant VU1 off: `vu1ExecMicro` starts VU1 with `ExecuteBlock(1)` instead
    of running it to its end, and every event test runs it on by the EE's time
    since (`BaseVUmicroCPU::ExecuteBlock`, at least 16 cycles a stretch); also
    the VIF's MSCAL and VIF1's DMA, and with VU1 on its thread, `MTVU.cpp`. No
    file of PCSX2's VU recompiler reads the setting. PS2Native's VU provider
    takes `Execute(cycles)` as VU0's programs always have it.
  - Fast memory access off: PS2Native's EE marks a load or store that PCSX2's
    recompiler compiles as a direct access (`kFastmem`, `rec_blocks.cpp`), and
    throws its block away at the first fault as PCSX2 does, only with the
    setting on (`FastmemFault`, `ee_provider.cpp`).
  - The game fixes: `CPU_INT` (the EE timing hack), `R5900.cpp` (instant
    DMA), `Dmac.cpp` (DMA busy on a write of a DMA channel's register, the OPH
    flag on a read of GIF_STAT), `Gif.cpp` (the GIF FIFO), `HwRead.cpp` (the
    VIF FIFO), `Vif1_Dma.cpp` and `Vif_Transfer.cpp` (the VIF1 stall),
    `Counters.cpp` (the software renderer for films, with a hardware renderer
    only), `PerformanceMetrics.cpp` (the internal frame rate). PS2Native's
    providers raise interrupts and send VU1's packets through the core's
    functions (`hwIntcIrq`, `_vuXGKICKTransfermVU`), and schedule nothing.
- **Made changeable:** `vu1Instant` out of `kFixedKeys`; in the sections fixed
  otherwise, `kChangeableKeys` (`host/game_settings.h`): `EnableFastmem` and
  the nine fixes, which `FixedSettingsIn` leaves out. The wizard greys out
  neither Instant VU1 nor fast memory access, nor the nine fixes' boxes (each
  named after its setting), and deletes from a game's file only the keys still
  fixed; its pages' notes say which are changeable.
- **The tests:** `PS2N_SETTING_COMPARISONS` in `tests/tests.cmake`, the
  first step's five and nine more, for the `programs` and `sdk` suites;
  `ps2n_add_setting_comparison` for the console-recorded programs: the VU
  programs with `eeskip3` and `no-vu1instant`, the DMA programs with the seven
  fixes of the DMA, GIF, VIF and timing, the VIF programs with `no-vu1instant`.
  207 tests more; `dma/vif/stcycl`'s eight are disabled where the runtime has
  link-time optimization, as its others are.
- **The new comparisons:** 207 of 207 passed in the development tree.
- **What each setting changes in stock runs** (`build\measure\speedhacks-69c.ps1`,
  lines printed at another EE cycle than at the defaults, `-times`; and
  `speedhacks-69d.ps1`, the whole record of sync points, registers and all,
  for the three no line showed):

| Program | Instant VU1 off | Fast memory off | EE timing | Instant DMA | DMA busy | GIF FIFO | VIF FIFO | VIF1 stall | OPH flag |
|---|---|---|---|---|---|---|---|---|---|
| `sdk/vu` (90 lines) | 0 lines; 2,835 of 28,470 lines of sync points | 0 | 5 | 8 | 0 | 0 lines; 2,836 lines of sync points | 0 | 0 | 0; none |
| `sdk/mc` (88) | 0 | 0 | 7 | 14 | 0 | 0 | 0 | 0 | 0 |
| `sdk/iop_rpc` (69) | 0 | 0 | 1 | 2 | 0 | 0 | 0 | 0 | 0 |
| `dma/dmac/cpcond` (65) | 0 | 0 | 4 | 1 | 0 | 0 | 0 | 0 | 0 |
| `dma/dmac/tagintr` (67) | 0 | 0 | 0 | 5 | 0 | 0 | 0 | 0 | 0 |
| `dma/spr/chain` (82) | 0 | 1 | 21 | 22 | 0 | 0 | 0 | 0 | 0 |
| `dma/vif/basic` (69) | 0; none | 0 | 3 | 6 | 0 | 0; none | 6 | 0 | 0; none |
| `dma/vif/intstall` (85) | 0 | 0 | 3 | 12 | 10 | 0 | 17 | 26 | 0 |
| `dma/vif/mskpath3` (62) | 0; none | 0 | 0 | 0 | 0 | 0; none | 7 | 0 | 0; none |
| `vu/lower/branch` (61) | 0; none | 0 | 0 | 1 | 0 | 0; none | 0 | 0 | 0; none |
| `bench` (71) | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

  Instant VU1 off reached the core (PCSX2's log: "Instant VU1 is disabled").
  The two fixes of the picture changed nothing in any of these, drawn with no
  renderer. The OPH flag fix changed none of the programs: none read GIF_STAT.
- **A game's own settings file** setting all eleven is played; one setting
  fast memory access and the EE timing hack, which may be changed, with
  `EnableEE` and `VuAddSubHack`, which may not, is refused for those two alone
  ("sets what PS2Native fixes: EmuCore/CPU/Recompiler/EnableEE,
  EmuCore/Gamefixes/VuAddSubHack").
- **On Killzone,** its session's first 3,000 frames as in the first step
  (with PCSX2's null renderer, `game.ps1 -Renderer null`, which draws
  nothing; this said "drawn with Direct3D 12, a hardware renderer" until
  2026-11-29: the null renderer opens a Direct3D 12 device all the same, and
  the device's lines in PCSX2's log were taken for drawing. So the two fixes
  of the picture did not act in these runs; "The third step" below has them
  with Direct3D 12), stock and compiled at each setting:

| Setting | Against the session written down | Compiled against stock |
|---|---|---|
| Instant VU1 off | parts from it at frame 400 | the same at every sync point, registers too |
| Fast memory access off | parts from it at frame 2,350 | the same |
| The EE timing hack | parts from it at frame 400 | the same |
| Instant DMA | parts from it at frame 400 | the same |
| DMA busy | the session at 60 of 60 fingerprints | the same |
| The GIF FIFO | the session at 60 of 60 | the same |
| The VIF FIFO | the session at 60 of 60 | the same |
| The VIF1 stall | the session at 60 of 60 | the same |
| The OPH flag | parts from it at frame 400 | the same |
| The software renderer for films | the session at 60 of 60 | the same |
| The internal frame rate | the session at 60 of 60 | the same |

  The sound hardware alike at the end in each. The game reads GIF_STAT: there
  the OPH flag fix acts.
- **Every test,** this step's comparisons in: the development tree 846 passed,
  0 failed, 0 skipped, 0 disabled; the module tree 836 passed, 0 failed, 0
  skipped, 11 disabled.
- **`tests/programs/gifstat.s`,** then (`build\measure\speedhacks-69e.ps1`,
  both trees configured again for it): it reads GIF_STAT eight times and
  prints its OPH and APATH bits, `00000000` with the GIF idle. With the OPH
  flag fix on, stock PCSX2's recompiler prints `07030507` (the counter had
  moved on before: the BIOS reads the register too), and so does the program
  compiled by PS2Native. Its 25 tests pass, the comparison at the fix among
  them.
- **Every test of the development tree,** `gifstat` in: 871 passed, 0
  failed, 0 skipped, 0 disabled; the tools' unit tests 3 of 3.
- **Every test of the module tree,** configured again: 861 passed, 0 failed,
  0 skipped, 11 disabled; the tools' unit tests 3 of 3.
- **Inside WSL** (`build\measure\speedhacks-69f-wsl.ps1`): `~/ps2n` given this
  working tree, both trees configured again (`build.sh --reconfigure`) and
  built. Every test of `build/linux-clang`: 871 passed, 0 failed, 0 skipped, 0
  disabled; of `build/linux-clang-module`: 860 passed, 0 failed, 0 skipped, 11
  disabled; the tools' unit tests 3 of 3 each time.
- **The maintainer's answers:** "1. Yes" (to committing and pushing the second
  step), "2. Ok" (to the rounding and clamping modes and the game fixes of the
  processors as the next step). Committed and pushed.

### The third step: the rounding modes, the VUs' clamping modes, five game fixes (2026-11-29)

- **Read first,** where PCSX2 carries each out:
  - The rounding modes: `Pcsx2Config::CpuOptions` (`FPU.Roundmode`,
    `FPUDiv.Roundmode`, `VU0.Roundmode`, `VU1.Roundmode`); the core sets the
    host's rounding to the EE's when the machine starts
    (`FPControlRegister::SetCurrent`), PCSX2's FPU recompiler sets the
    division's around DIV.S, SQRT.S and RSQRT.S, and microVU sets the VU's
    on its way into a micro program where it differs from the EE's
    (`mVUdispatcherAB`). PS2Native's compiled EE code runs under the core's
    setting and its FPU functions set the division's; its micro code is
    entered where microVU's would be.
  - The clamping modes: `x86/iFPU.cpp` (`ClampValues`, `fpuFloat2`), and
    microVU's `mVUclamp1` to `mVUclamp4` (`x86/microVU_Clamp.inl`), called
    from the instructions and from `clampOp` (`x86/microVU_Misc.inl`).
    PS2Native's semantics read the mode as they run.
  - The game fixes: `FPU_MUL` (FPU multiply), `ADD_SS_TriAceHack` (VU
    add/sub), microVU's reading of I from micro memory (the I-bit),
    `mVUupdateFlags` (VU overflow), `COP2_Interlock` and `mVUSyncVU0` and
    the end of a VU0 program (VU sync); in PS2Native `ops_fpu.h`,
    `ops_vu0.h`, `vu_ops.h` and the planner, `ee_provider.cpp`'s
    `Cop2Prologue`.
- **The self-test** (`host/selftest.cpp`, `host/selftest_vu.cpp`), new
  checks: the FPU's and VU0's instructions in EE code at each rounding mode,
  the FPU's division at each of its own, the FPU's multiplications with the
  FPU multiply fix on the operands it gives a product of its own for; the
  micro programs in nine settings more (the clamping modes Normal, Extra and
  Extra + Preserve Sign with a third of the floats NaN; Normal rounding to
  the nearest, down and up; Normal with the VU add/sub, VU overflow and VU
  sync fixes), each with random programs of its own, so that the programs of
  the settings before are those they were. A tenth, the XGKick sync fix,
  differed in all 2,000 programs: PS2Native's VU provider makes no plan with
  it. Taken out.
- **What the micro programs found,** at first (`build\measure\settings-69h.log`):

| Setting | VU0 | VU1 |
|---|---|---|
| Normal, a third of the floats NaN | 0 of 2,000 | 0 |
| Extra, a third of the floats NaN | 201 | 246 |
| Extra + Preserve Sign, a third of the floats NaN | 198 | 191 |
| Normal, rounding to the nearest, down, up | 0, 0, 0 | 0, 0, 0 |
| Normal with the VU add/sub, VU overflow, VU sync fixes | 0, 0, 0 | 0, 0, 0 |

  The programs that differed, made as small as they still differed in, were
  of three kinds:
  - ACC after a MADD, and a register a DIV divided by (its x component):
    microVU had clamped them where it held them (`clampOp`'s `mVUclamp3` on
    `to` and `from`, which there are the registers its allocator caches ACC
    and the divisor in), and the instructions after read them so, and so they
    went back where they were written back. Put right: the planner follows
    which host registers hold them, and `ClampVf` clamps the machine's
    register for good where microVU will write the host register back,
    `HoldVf` with what it held kept beside otherwise, which `UnholdVf` puts
    back where microVU lets the host register go without writing it (given
    up for another, at the block's end, and around a T bit that may end the
    program). After it one of VU0's programs in Extra still differed, and 60
    of VU1's, of the two kinds below.
  - The EFU's reciprocals (ERCPR, ERSQRT, ERSADD, ERLENG) of VF00: microVU
    computes 1/x in the register it took for VF[fs], which it never clamps
    where it loaded it from VF00 (`checkVFClamp`), so 1/0 stays an infinity.
    Put right in `step::Efu`.
  - A DIV whose divisor is a denormal: it compares equal to zero (the
    control register has denormals as zeros), so microVU does not divide,
    and its clamp of the divisor, which would have made it a zero, is not
    made. Put right: the clamp is made only where the divisor does not
    compare equal to zero (`mode::kUnlessZero`).
  After those, every setting agrees with microVU in all 2,000 programs of
  each VU (`settings-69h5.log`).
- **Made changeable** (`kChangeableKeys`): the four rounding modes, VU0's and
  VU1's clamping modes (`vu0Overflow`, `vu0ExtraOverflow`, `vu0SignOverflow`,
  and VU1's), and the fixes `FpuMulHack`, `VuAddSubHack`, `IbitHack`,
  `VUOverflowHack` and `VUSyncHack`. The wizard greys out the EE's clamping
  mode alone of the clamping and rounding modes, and of the game fixes the
  XGKick sync, the full VU0 sync, the MPEG skip and the Goemon TLB fix.
- **The tests:** `PS2N_SETTING_COMPARISONS` eleven more (`round-nearest`,
  `round-down`, `round-up`, `clamp-none`, `clamp-extra`, `clamp-extrasign`,
  `fix-fpumul`, `fix-vuaddsub`, `fix-ibit`, `fix-vuoverflow`,
  `fix-vusync`), several settings to one where they go together; for the
  console-recorded VU programs each but `fix-vusync`, for `cpu/ee_fpu`'s
  `compare`, `convert`, `muldiv` and `sqrt` the three rounding modes and
  `fix-fpumul`. 233 tests more.
- **What the first run of them found** (`settings-69i.ps1`; the EE FPU's
  clamping mode then went with the VUs' in `clamp-none` and `clamp-extra`,
  and the VU programs had `fix-vusync` too): 245 of 251 passed on Windows,
  1,115 of 1,119 tests of the development tree inside WSL.
  - `cpu/ee_fpu/muldiv` with the EE FPU's clamping mode None: `MUL.S` and
    `MADD.S` of a NaN and a NaN of the other sign give the second operand's
    under stock PCSX2, the first's under PS2Native, on 8 of its 416 lines.
    PCSX2's `recCommutativeOp` computes in a register that held `ft` in some
    allocations and `fs` in others (`FPU_MUL_REV`), and x86 gives the
    destination's NaN.
  - The same with Extra + Preserve Sign: on 74 lines the operands it prints
    after the instruction are clamped under stock PCSX2 (`7f7fffff` where
    the program put `7fffffff`): `fpuFloat2` clamped them in the registers
    the allocator held them in, and the program read them back from there.
  - Both depend on which of the FPU's registers PCSX2's allocator holds in
    host registers at the instruction. PS2Native does not follow that, so
    the EE FPU's clamping mode stays fixed; listed in docs/execution-model.md,
    "What is not reproduced".
  - The VU sync fix on four console-recorded VU programs on Windows
    (`vu/games/triace`, `vu/lower/fdivdelay`, `vu/lower/integer`,
    `vu/upper/clip`) and two inside WSL (`vu/lower/branch`,
    `vu/lower/integer`): the runs part in time, each printing exactly what
    stock PCSX2 printed. Before a COP2 instruction microVU's macro mode
    reads 64 bits at `VU0.nextBlockCycles`, and PS2Native the field alone
    (ADR 0056). Stock PCSX2's VU memory began at `0x0000018311000000`,
    `0x000001E132430000` and `0x0000022452C40000` in three of those runs,
    the half that is read below 2^31 each time: stock PCSX2 never ran VU0
    on there. Where it lies above, it always does. The stock run is no
    steady reference there, so those programs are not compared at that fix.
  - Linking the module tree's micro code failed: `lld-link: error:
    undefined symbol: ... ps2n::ee::vu0::detail::TriAceAdd`, and inside WSL
    `ps2n-vu.so` did not load (`undefined symbol:
    _ZN4ps2n2ee3vu06detail9TriAceAddEDv4_fS3_j`). The self-test's programs
    with the VU add/sub fix are the first micro code compiled with it: its
    step calls a function the runtime defines out of line and does not
    export, which a module may not import. A game whose micro code runs with
    the fix (PCSX2's database gives it to 25 games, none of the maintainer's)
    would not have linked either. `TriAceAdd` is inline now, in
    `ops_vu0.h`, as the rest of the steps' arithmetic.
- **What each setting changes in stock runs** (`settings-69k.ps1`, the lines
  a program prints that differ from the defaults, and the lines printed at
  another EE cycle, `-times`):

| Program (lines) | Nearest | Down | Up | VU None | VU Extra | VU Extra + Sign | VU add/sub | VU sync |
|---|---|---|---|---|---|---|---|---|
| `cpu/ee_fpu/arithmetic` (349) | 4/4 | 26/252 | 4/4 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 |
| `cpu/ee_fpu/compare` (226) | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 |
| `cpu/ee_fpu/convert` (126) | 6/29 | 4/14 | 7/29 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 |
| `cpu/ee_fpu/muldiv` (416) | 1/1 | 122/321 | 4/4 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 |
| `cpu/ee_fpu/sqrt` (122) | 3/3 | 0/0 | 1/1 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 |
| `vu/lower/efu` (279) | 51/89 | 20/57 | 66/113 | 0/0 | 55/219 | 39/219 | 0/0 | 0/0 |
| `vu/lower/fdivdelay` (406) | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/283 |
| `vu/lower/random` (109) | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 |
| `vu/upper/clip` (88) | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 | 0/31 |
| `vu/games/triace` (62) | 2/3 | 2/4 | 2/3 | 0/0 | 0/0 | 0/0 | 1/3 | 0/4 |
| `sdk/vu` (89) | 0/28 | 1/1 | 0/28 | 0/0 | 0/0 | 0/0 | 0/0 | 0/0 |

  The rounding modes are the EE FPU's, its division's and both VUs'
  together. The FPU multiply, I-bit and VU overflow fixes changed nothing any
  of these programs prints: the FPU multiply fix acts on the operands of one
  game's multiplications, which the self-test gives it; the I-bit fix where
  micro code changes the I immediates it runs, and the VU overflow fix on the
  overflow flags, which the self-test compares after each of its micro
  programs, every instance of each flag.
  The VU sync fix moves lines in time and changes none.

- **A game's own settings file** setting all that is now changeable is
  played; one setting `FPU.Roundmode` and `vu1Overflow`, which may be
  changed, and `IbitHack`, with `FPU.DenormalsAreZero`, `fpuOverflow`,
  `fpuExtraOverflow`, `fpuFullMode`, `XgKickHack` and `FullVU0SyncHack`,
  which may not, is refused for those six alone ("sets what PS2Native
  fixes: EmuCore/CPU/FPU.DenormalsAreZero, EmuCore/CPU/Recompiler/fpuOverflow,
  EmuCore/CPU/Recompiler/fpuExtraOverflow, EmuCore/CPU/Recompiler/fpuFullMode,
  EmuCore/Gamefixes/XgKickHack, EmuCore/Gamefixes/FullVU0SyncHack").
- **The module trees** build with the self-test's programs of every new
  setting compiled into `ps2n-vu.dll` (`.so`), which the first run could not
  make.
- **On games** (the module tree, the measurement folders' modules): the first
  3,000 frames of each session, by stock PCSX2 and compiled, both at the
  setting, drawn with no renderer:

| Run | Compiled against stock | Against the session written down | The micro code |
|---|---|---|---|
| Agent Under Fire as its database has it (the VUs in Extra), every VU block interpreted | the same at every sync point, registers too | the session at 60 of 60 fingerprints | VU1's 6 blocks interpreted, 1,099,376 times |
| Gran Turismo 3, rounding to the nearest | the same | 60 of 60 | compiled |
| rounding down | the same | 60 of 60 | compiled |
| rounding up | the same | 60 of 60 | compiled |
| the VUs' clamping None | the same | 60 of 60 | interpreted: its plans were made for Normal |
| Extra | the same | 60 of 60 | interpreted, with the new steps (VU0's 2 blocks 56 steps where 48; VU1's 115 blocks 4,344 where 4,280) |
| Extra + Preserve Sign | the same | 60 of 60 | interpreted, likewise |
| the FPU multiply fix | the same | 60 of 60 | compiled |
| the VU add/sub fix | the same | 60 of 60 | compiled: nothing in it the fix acts on |
| the I-bit fix | the same | 60 of 60 | in part interpreted (VU1: 104 blocks) |
| the VU overflow fix | the same | 60 of 60 | interpreted |
| the VU sync fix | the same | parts from it at frame 1,100 | compiled |

  The rounding modes reached the core on both sides (PCSX2's log: "EE FPU
  Round Mode is not set to default", and VU0's and VU1's), and left the
  session's fingerprints as they were over those frames.
- **Whole sessions** (`settings-69m.ps1`, `settings-69o.ps1`):
  - Agent Under Fire's, 82,844 frames, every VU block interpreted: the same
    as stock at every sync point, the session at all 1,656 fingerprints, in
    26 minutes for both runs. VU1 ran 251 different blocks, interpreted
    3,239,841,730 times; 81 of them hold the new steps (161 `ClampVf`, 29
    `HoldVf`, 25 `UnholdVf` in the run's capture).
  - Gran Turismo 3's, 13,582 frames, the VUs in Extra: with no renderer the
    stock run stopped 139 s in at a box of PCSX2's, which `hidden.ps1`
    stopped. Each side run alone (`settings-69n.ps1`) stopped 24 s in at the
    same box, and `hidden.ps1`, which now writes what a box it stops says,
    gave it: "Assertion failed in function virtual
    GSState::IsCoverageAlphaSupported (... GS/GSState.cpp:6797): Not
    implemented". The null renderer does not override that function; the
    hardware and software renderers do (known: `time-games.ps1` and
    `release.ps1` play such a game with a hardware renderer, which this
    batch's first try did not). With Direct3D 12: the same as stock
    at every sync point, the session at all 271 fingerprints; VU1's 293
    blocks, 216 of them interpreted, 773,554,478 times.
- **The second step's two fixes of the picture,** with Direct3D 12, on
  Killzone's first 3,000 frames (its measurement folder's own session): with
  the films fix PCSX2's log has "FMV Switch" three times on both sides, the
  renderer switched for the game's films and back; both runs, and those with
  the internal frame rate fix and at the defaults, the same at every sync
  point, the session at 60 of 60 fingerprints. The second step's record said
  its runs of them were drawn with Direct3D 12; they had the null renderer
  (corrected above).
- **The new comparisons** (`settings-69k.ps1`): 233 of 233 passed on
  Windows, with the self-tests 236 of 236.
- **Every test** (`settings-69k.ps1`, and inside WSL `settings-69l-wsl.ps1`,
  `~/ps2n` given this working tree; every tree configured again, the module
  trees' compiled self-test programs captured again): the development tree
  1,104 passed, 0 failed, 0 skipped, 0 disabled, on Windows and inside WSL;
  the module tree 1,094 passed on Windows and 1,093 inside WSL, 0 failed, 0
  skipped, 11 disabled (`dma/vif/stcycl`'s, as before); the tools' unit tests
  3 of 3 each time.
- **The maintainer's answers:** "1. Yes" (to committing and pushing the third
  step), "2. No" (to giving their game folders these programs now), "3. Ok"
  (to the VU XGKick sync fix as the next step). Committed and pushed; their
  folders keep their programs.

### The fourth step: the VU XGKick sync fix (2026-11-29)

- **Read first:** with `XgKickHack` microVU skips the analysis's XGKICK delay
  (`mVUanalyzeXGkick`), and its code makes the transfer a stretch at a time:
  `mVU_XGKICK` flushes the transfer on its way (`mVU_XGKICK_SYNC` with 99
  cycles) and begins the new one in VU1's registers (`xgkickenable`,
  `xgkickaddr`, `xgkickcyclecount`, `xgkicksizeremaining`, `xgkickendpacket`,
  `xgkicklastcycle`); before each pair whose `kickcycles` the analysis set (a
  store, a block's last pair, an M bit's pair) it gives the transfer those
  cycles less one and calls `_vuXGKICKTransfermVU` where that makes two or
  more, then adds one; `mVUendProgram` and `mVUDTendProgram` flush it where
  the program ends, a flush adding the cycles of what it sends to VU1's.
  Each sync empties the host registers a call may change first
  (`flushCallerSavedRegisters`). PS2Native's model of the analysis already
  had `kickcycles`; its planner refused every VU1 block with the fix.
- **Built:** steps `XgkickSync` (cycles, flush) and `XgkickStart` (the host
  register of the address), emitted where microVU's code does it, the host
  registers emptied first in the planner's model; the runtime's
  `XgkickTransfer` (PCSX2's `_vuXGKICKTransfermVU`) and `XgkickBegin` (the
  cycle the transfer began at: VU1's cycle and the program's cycles so far,
  `totalCycles` less `cycles`, in 32 bits, as microVU computes it), exported
  to modules; `Runner::EndProgram` flushes where a program ends.
- **The self-test's new mode** (VU1's alone): programs with XGKICKs, data
  memory holding at every quadword a GIF tag of up to three quadwords of
  PACKED writes to NOP (register descriptor 15), its end of packet three
  times in four; no SQ, SQI or SQD, ISW and ISWR into x and y alone; the
  transfer's registers compared, and printed for a program that differs. At
  first 310 of its 2,000 programs differed (`xgkick-70a.log`), of two kinds,
  both at a T bit with FBRST not ending the program:
  - the cycle count, by 1 to 4: `mVUDoTBit` compiles the end of the program
    with `incPC(1)`, so the `mVUlow.kickcycles = 99` in `mVUDTendProgram`'s
    flush is the next pair's: where the program goes on, the transfer is
    given 99 cycles before it, which a flush at the end then no longer adds;
  - a VI register (and, the same, a VF register) keeping its old value under
    microVU: that flush's `flushCallerSavedRegisters` changes the allocator's
    state for the code after the branch too, though its write-backs run only
    in the branch: what the host registers a call may change held unwritten
    is lost where the program goes on.

  Followed: the pair after such a T bit gets 99, and in a block with such a
  T bit the planner keeps a register's value at its first write not yet
  written back (`SaveVf`, `SaveVi`) and puts it back after the T bit where
  microVU loses it (`RestoreVf`, `RestoreVi`), then empties its model of
  those registers as microVU does. Then 0 of 2,000 on Windows
  (`xgkick-70b.log`).
- **Inside WSL** two more differed, in TPC alone: microVU 0, PS2Native the
  branch's target, both where a branch in a branch's delay slot ends the
  program at an E bit. `normJumpCompile` stores `arg1regd` in TPC after
  `mVUendProgram`, and the fix's flush there calls `_vuXGKICKTransfermVU`
  with its argument in that register; on Linux (`edi`) the function leaves
  in it what the last function it calls leaves (its disassembly in PCSX2's
  Linux build: `edi` is set for each call it makes, never restored). On
  Windows that register (`ecx`, `gprT2`) carries the clip flag after the
  call, fix or not, as PS2Native already had it. Listed in the execution
  model's "What is not reproduced"; the mode leaves branches in delay slots
  out.
- **Checked on Windows** (`build\measure\settings-70c.ps1`):
  - The micro programs' self-test, every mode of both VUs: 2,000 programs
    each, none differing from microVU; the new mode 2,000 programs (20,583
    pairs).
  - The new comparisons and the self-tests: 24 passed, none failed or
    skipped.
  - The fix's effect on stock runs of the console-recorded VU programs
    (`vu/lower/branch`, `efu`, `fdivdelay`, `integer`, `random`,
    `vu/upper/clip`, `vu/games/triace`) and of ps2sdk's `vu`: no line
    printed otherwise, none at another cycle.
  - A game's settings file setting the fix: played; one setting the full
    VU0 sync: refused, as before.
- **Whole sessions,** the fix forced on both sides, though none of the four
  games has it in PCSX2's database; the measurement folders' modules,
  compiled without it, so that VU1's blocks the fix changes ran interpreted:

| Game, session | Against stock PCSX2 | The session | VU1's blocks interpreted |
|---|---|---|---|
| Killzone, 9,300 frames, Direct3D 12 | the same at every sync point | at 186 of 186 fingerprints | 508, 700,970,293 runs |
| Gran Turismo 3, 13,582 frames, Direct3D 12 | the same at every sync point | at 271 of 271 | 291, 821,893,465 runs |
| Jak and Daxter, 26,413 frames, Direct3D 12 | place and time the same at all 156,469,326 sync points; VU0's registers differ at 8,766,857 of them, the general registers at 2 (below) | at 528 of 528 | 1,700, 4,809,167,989 runs |
| Agent Under Fire, 82,844 frames, nothing drawn | the same at every sync point | at 1,656 of 1,656 | 256, 3,239,841,730 runs |

- **Jak and Daxter's difference is not the fix's** (`settings-70e.ps1`,
  `settings-70f.ps1`). Run whole without it, the session differs from stock
  PCSX2 in the same registers at the same sync points, as often: VU0's at
  8,766,857, the first at sync point 1,428,398; the general registers at 2,
  the first at 125,713,799. Its first difference written out: VU0's status
  register, 0x82 under stock PCSX2 and 0xC2 here, the zero sticky flag; at
  sync point 1,443,777 stock's register holds 0x02001018, which is 0x8C2 in
  microVU's own layout. With PCSX2's mVU flag hack off on both sides the
  first 470 frames are the same at every sync point, stock's register then
  what PS2Native's is with the hack.
- **Its causes,** found with a trial runtime, not kept, that wrote the
  registers at each COP2 instruction, each step and each block's words in a
  range of the EE's cycles (`settings-70h.ps1`, `settings-70k.ps1`,
  `settings-70l.ps1`), and with `settings-70j.ps1`, the whole session with
  the flag hack off on both sides (VU0's registers then differ at 181 sync
  points, the first at 36,863,384, and the general registers at the same 2):
  - **VU0's status register left in microVU's layout at a block's end.**
    With the flag hack PCSX2's EE recompiler keeps the register between a
    block's VU0 instructions in microVU's own layout, and brings it back to
    the console's at the block's last instruction that writes the flags
    (`COP2FlagHackPass`, `x86/iR5900Analysis.cpp`; `setupMacroOp`,
    `endMacroOp`, `x86/microVU_Macro.inl`). In the block at `00884200` that
    instruction, a VADDz, is in the delay slot of the BEQL that ends the
    block. The branch is not taken, the delay slot is not carried out, and
    the block ends with the register as the VDIV before left it, in
    microVU's layout (0x1018 for 0xC2). The next block's first such
    instruction, a VSUBy, converts it again as though it were in the
    console's (0x60000), its VRSQRT leaves 0x20000, and its VSUB 0x82:
    worked by hand from the two blocks' words, the stock run's value.
    PS2Native keeps the register in the console's layout throughout (the
    execution model, rule 16), as the console holds it.
  - **Two NaNs added in VU0's macro mode,** the first of the 181: a VMADDz
    at `008838F0` whose accumulator (0xFFFB00FB) and product (0xFFFFFF02)
    are both NaN, the game's data loaded by LQC2 and taken for floats.
    x86 gives the first source's NaN, and which is first depends on the EE
    recompiler's registers: VF05 gets the accumulator's under stock PCSX2,
    the product's here. Listed since Phase 3, never seen until now.
  - **MAX.S of +0 and -0,** the first of the general registers' two (the
    second was not traced): at `00849A48` `MAX.S f0, f0, f1` of +0 and -0
    gives +0 on the console and here, -0 under stock PCSX2 (ADR 0005);
    `MFC1 v1, f0` takes it into v1 (FFFFFFFF80000000 under stock PCSX2, 0
    here), and a store and a load into VF02. The host counted 442 such
    instructions in the session.

  The first is new in the execution model's "What is not reproduced", which
  listed the layout only where VU0 runs a micro program between two such
  instructions; the second and third were listed, and are now marked seen.
- **Every test** (`settings-70g.ps1`, and inside WSL `settings-70i-wsl.ps1`,
  `~/ps2n` given this working tree; the self-test's mode without branches in
  delay slots, both trees built again and their compiled self-test programs
  captured again, the trial runtime gone): the development tree 1,125
  passed, 0 failed, 0 skipped, 0 disabled, on Windows and inside WSL; the
  module tree 1,115 passed on Windows and 1,114 inside WSL, 0 failed, 0
  skipped, 11 disabled (`dma/vif/stcycl`'s, as before); the tools' unit
  tests 3 of 3 each time. The batch's own run of every test
  (`settings-70c.ps1`) was stopped as it began, on the self-test as it was
  then.
- **The maintainer's answers:** "1. Yes" (to committing and pushing the
  fourth step), "2. No" (to giving their game folders these programs now),
  "3. No" (to following PCSX2 where its flag hack leaves VU0's status
  register in a layout of its own at a block's end), "4. Ok" (to the microVU
  flag hack off as the next step). Committed and pushed; their folders keep
  their programs; the console's flags kept.

### The fifth step: the mVU flag hack off (2026-11-29)

- **Read first:** PCSX2's database has `mvuFlag: 0` for 77 games (Silent
  Hill 4's three releases among them, none of the maintainer's), applied
  over a game's own settings where game fixes are enabled
  (`VMManager::ApplyGameFixes`, `applyGameFixes`), which PS2Native fixes so.
  The hack acts in two places: the EE recompiler's `COP2FlagHackPass` runs
  only with it on, and without it `setupMacroOp`/`endMacroOp` bring the
  status and MAC registers up to date at every VU0 instruction that writes
  them; and microVU's `mVUsFlagHack`, which its flag analysis and its quick
  search of programs use. PS2Native's runtime read it already (`stepInfo`
  with `EmuConfig.Speedhacks.vuFlagHack`; the VU provider's
  `settings.flagHack`). Its compiled code did not: `ps2n-recomp` decided
  COP2 instructions with it on (`GenerateOptions::cop2FlagHack`, which no
  option set), so with it off the runtime ran every block where that
  mattered interpreted.
- **Built:**
  - `ps2n-recomp --cop2-flag-hack on|off` for `compile` (the executable and
    the code run outside it) and `bios`, recorded in each image's table
    (its `cop2_settings`, bit 0).
  - The wizard: `PlayedWithFlagHack(serial, settings)`, PCSX2's GameDB where
    it sets `mvuFlag`, otherwise the game's settings file the settings step
    writes, otherwise on; the compile and the folder get it
    (`PipelineInput`, `PackageInput::cop2_flag_hack`); `make.txt` gets
    `cop2-flag-hack=off` where it is off, `ps2n-remake` reads it, and the
    folder's fingerprint (`compiled-from.txt`) holds it, so that a compile
    with another setting compiles everything again. The update gives an
    older folder the line where the GameDB has it off.
  - `vuFlagHack` out of `kFixedKeys` and out of the wizard's greyed-out
    settings.
  - The self-test's mode "clamp mode Normal and the mVU flag hack off", for
    both VUs, with random numbers of its own; both sides are reset where
    the setting changes, since both look their programs up with it.
  - `same-as-stock-no-flaghack` (`PS2N_SETTING_COMPARISONS`) for every
    program of PS2Native's own and of ps2sdk (14), the console-recorded VU
    programs (7) and the VU0 macro programs (`cpu/vu0_macro/integer`,
    `transfer`): 23 tests more.
  - A unit test of the recompiler: the block of the test with the hack on,
    decided with it off (`cop2_instructions_are_decided_for_the_flag_hack_
    the_game_is_played_with`).
- **Checked** (`build\measure\settings-71a.ps1`, `settings-71b.ps1`, and
  inside WSL `settings-71c-wsl.ps1`):
  - The self-test, every mode: none of the 2,000 programs differs from
    microVU; with the hack off, VU0's 2,000 (21,108 pairs) and VU1's 2,000
    (21,133 pairs) agree as they are, nothing in the provider changed.
  - The new comparisons and the self-tests: 26 passed.
  - Every test: the development tree 1,148 passed on Windows and inside WSL,
    0 failed, 0 skipped, 0 disabled; the module tree 1,138 on Windows and
    1,137 inside WSL, 0 failed, 0 skipped, 11 disabled (as before); the
    tools' unit tests 3 of 3 each time. The recompiler's new unit test,
    added after those tools were built, then on both systems
    (`settings-71f.ps1`): Windows' `ps2n_recomp_tests` 55 of 55, inside WSL
    the tools' unit tests 3 of 3.
  - A game's settings file switching the hack off is played; one setting
    the full VU0 sync is refused, as before, naming that alone
    (`settings-71e.ps1`).
  - The wizard's update (`settings-71g.ps1`): a scratch copy of `kit15`'s
    Jak and Daxter folder, programs of before, its `make.txt` naming
    `SLES_524.45` (Silent Hill 4, `mvuFlag: 0` in the GameDB) in place of
    its executable, brought up to date by `kit71`'s wizard: "Brought up to
    date (PS2Native 0.5), its make.txt given cop2-flag-hack=off"; the copy
    thrown away after.
- **A game compiled for it** (`settings-71d.ps1`): a PS2Native folder made
  from the module tree into `build\measure\kit71` (`update-games.ps1 -Parts
  kit,update`), a copy of Jak and Daxter's measurement folder from `kit15`
  in its games, brought up to date by its wizard, its `make.txt` given
  `cop2-flag-hack=off`; its own `ps2n-remake --before-play` compiled it in
  56 s (128 files), every image's table saying its decisions were made with
  the hack off (`cop2_decided, 4, 0` for the executable, `11269, 0` for the
  code run outside it, `78, 0` for the BIOS's kernel). Its whole session
  (26,413 frames, Direct3D 12), the hack off on both sides, the folder's
  modules: place and time the same as the stock run's at every sync point,
  the session at all 528 fingerprints, and no block run interpreted over a
  COP2 instruction's decision, where 321,590,945 were with the folder
  compiled with the hack on (`settings-70j.ps1`). VU0's registers differ at
  181 sync points and the general registers at 2, as with the hack on
  modules: the NaN and MAX.S of the fourth step. VU1's blocks ran mostly
  interpreted (1,933 of 2,865 different ones), their plans made with the
  hack off, as at any setting that changes them, until a played session's
  capture is compiled; `selftest/vu-compiled` holds compiled micro code with
  the hack off to be found and run.
- **The maintainer's answers:** "1. Yes" (to committing and pushing the
  fifth step), "2. Yes" (to giving their game folders these programs now),
  "3. Ok" (to the full VU0 sync and the MPEG skip as the next step).
  Committed and pushed; their folders brought up to date from that commit
  after.

### The maintainer's game folders given 5130f72's programs (2026-11-29)

At their "2. Yes", as `docs/development.md` has it ("The maintainer's game
folders brought up to date"):

- **The trial first** (`build\measure\settings-72a.ps1`), the change being
  new (the update may now give `make.txt` the flag hack's line): copies of
  Killzone's and Gran Turismo 3's folders, `update-games.ps1 -Parts
  saves,update,remake,check,again` with `kit71`'s programs (made from the
  same code). Both brought up to date and compiled (115 and 23 s), the start
  of a session of each the session at 18 of 18 fingerprints, the wizard
  asked again changing nothing, the memory cards the bytes they were.
- **Their folders** (`update-games.ps1`, every part; log
  `build\measure\settings-72b-update.log`): `build\kit` made again from
  `5130f72`, nothing differing from it (its licences name the commit), and
  each of the eight folders of `build\kit\games` brought up to date by its
  wizard and compiled again whole: `007 - Agent Under Fire` 327 s, `Agent
  Under Fire` 97 s, Gran Turismo 3 23 s, Killzone 113 s, Primal 68 s,
  Resident Evil – Code: Veronica X 39 s, Secret Agent Clank 53 s, SSX Tricky
  59 s. The start of a session of each, run again with its new programs, the
  session at 18 of 18 fingerprints, but Resident Evil's and Secret Agent
  Clank's, which have none written down; the wizard asked again changed no
  file; the memory cards, where a folder has them, the bytes they were. None
  of the eight is played with the mVU flag hack off, so no `make.txt` got
  the line. Primal and SSX Tricky, which have counted how their games are
  played, count once more after their next session of three minutes (ADR
  0049). Inside WSL, `build/PS2Native/games` has none.

### The sixth step: the full VU0 sync and the MPEG skip (2026-11-29)

- **Read first:**
  - `FullVU0SyncHack` (3 games in PCSX2's database): `COP2MicroFinishPass`
    takes every block as interlocked (`block_interlocked`), and microVU,
    with it or the VU sync fix, writes `nextBlockCycles` where a program
    stops for want of cycles (`mVUtestCycles`) and 0 at an M bit and at the
    end. PS2Native's runtime followed both already (`microFinishPass` with
    the setting; `vu_interp.cpp`), and a game's compile decided with it from
    the GameDB (`cop2-full-sync`, ADR 0046).
  - `SkipMPEGHack` (5 games): `skipMPEG_By_Pattern`, asked by `recRecompile`
    before the timeout loop: where the block's scan ends 12 bytes after its
    start and its words are `lw reg, 0x40(a0)`, `jr ra`, `lw v0, 0(reg)`,
    the code compiled is `v0 = 1` (bits 0 to 63), the PC from `ra`, and
    `iBranchTest()`: the block's cycles (none, `scaleblockcycles` makes them
    one) and an event test where one is due. PS2Native had nothing of it.
- **Built:**
  - `blocks::kMpegSkip`: `Form()` marks such a block, with the fix on, as
    PCSX2 finds it; `RunRecBlock` does what PCSX2's code does
    (`EndRecBlock(0, true)`), `CompiledCodeCanRun` gives it to the
    interpreter as it gives it a timeout loop, and the host says how many
    times it answered so.
  - `tests/programs/mpegskip.s`: eight calls to a function made of those
    three instructions and eight to one that loads from 0x44, each result
    printed as a digit.
  - The wizard: `PlayedWithFullVu0Sync(serial, settings)`, PCSX2's GameDB or
    the game's own settings file, for the compile and `make.txt`.
  - `FullVU0SyncHack` and `SkipMPEGHack` in `kChangeableKeys`; the wizard's
    game fixes page greys out the Goemon TLB fix alone, and its Advanced
    page names the mVU flag hack among what is checked (it did not after the
    fifth step).
  - The self-test: `nextBlockCycles` among what it compares, in every mode;
    a mode with the full VU0 sync, for both VUs.
  - `same-as-stock-fix-fullvu0sync` and `-fix-skipmpeg` for every program of
    PS2Native's own and of ps2sdk.
- **Checked** (`build\measure\settings-73a.ps1`, `settings-73b.ps1`,
  `settings-73e.ps1`, and inside WSL `settings-73c-wsl.ps1`):
  - The self-test, every mode, `nextBlockCycles` compared: none of the 2,000
    programs differs from microVU; with the full VU0 sync VU0's (21,048
    pairs) and VU1's (21,035) agree as they are.
  - `mpegskip` prints `00000000` twice under stock PCSX2 and PS2Native; with
    the fix, `11111111` for the pattern and `00000000` for the other, and
    PS2Native's run is stock PCSX2's at every sync point. The new tests and
    the self-tests: 71 passed.
  - A game's settings file setting both fixes is played; one setting the
    Goemon TLB fix is refused, naming that alone.
  - Every test (`settings-73b.ps1`, and inside WSL `settings-73c-wsl.ps1`,
    `~/ps2n` given this working tree; every tree configured again, its
    compiled self-test programs captured again): the development tree 1,216
    passed on Windows and inside WSL, 0 failed, 0 skipped, 0 disabled; the
    module tree 1,206 on Windows and 1,205 inside WSL, 0 failed, 0 skipped,
    11 disabled (as before); the tools' unit tests 3 of 3 each time. 68 more
    than after the fifth step: the new program's tests, and the two
    comparisons for each of the 15 programs of PS2Native's own and ps2sdk's.
- **The maintainer's answers:** "1. Yes" (to committing and pushing the
  sixth step, with the record of their folders' update), "2. No" (to giving
  their game folders these programs now), "3. Wait" (to what comes next).
  Committed and pushed; their folders keep `5130f72`'s programs until the
  next release; no further step begun.

### The seventh step: the EE FPU's clamping mode Full (2026-11-30)

- **Read first:** `x86/iFPUd.cpp`, whole. In Full (`fpuFullMode`) the EE
  recompiler compiles the FPU's arithmetic, its comparisons and what works on
  the bits from it and not from `iFPU.cpp` (`FPURECOMPILE_CONSTCODE`).
  - `ALLOC_S`, `ALLOC_T` and `GET_ACC` copy an operand to a host register of
    the instruction's own, so nothing computed depends on which registers
    the allocator holds, as it does with None and Extra + Preserve Sign.
  - `ToDouble`: an operand of exponent 255 has its exponent lowered by one,
    is converted, and the double's is raised by one. `ToPS2FPU_Full`: at or
    above 2^129, `7FFFFFFF` with the sign, and the overflow flags; from 2^128
    to it, converted with the exponent lowered and raised again; under
    2^-126, zero with the sign, the underflow flags where it was not zero,
    and the mantissa's top 23 bits kept for an addition; otherwise the
    host's own conversion.
  - ADD.S, SUB.S, MUL.S, MADD.S, MSUB.S and their accumulator forms clear
    FCR31's O and U and set O, SO, U, SU; the accumulator forms keep whether
    they overflowed in `fpuRegs.ACCflag`, which MADD.S and MSUB.S look at.
    FPU_MUL's game fix returns before any of that and leaves the flags.
    DIV.S and the roots leave O and U. RSQRT.S rounds to the nearest (it
    keeps the standing mode in `iFPU.cpp`), and keeps the root a double.
    ABS.S, NEG.S, MAX.S and MIN.S clear O and U, and have the console's bits.
  - MOV.S, the conversions, C.F.S, the transfers, the loads and the stores
    are the other modes'.
- **Until now,** with it set, the runtime entered no compiled code
  (`Lookup()`) and gave every FPU instruction to PCSX2's interpreter
  function.
- **Built:**
  - `runtime/include/ps2n/ops_fpu_full.h`: the recompiler's code followed
    operation for operation (`sumExact`, `productExact`, `multiplyAddExact`,
    `quotientExact`, `rootExact`, `quotientByRootExact`, `compareExact`), and
    before each a way in single precision that is taken where the result's
    exponent is one of 2 to 253. The header says why the two give the same
    there. Between the two, out of line, the commonest of what is left: a
    result of zero (`sumElsewhere`, `productElsewhere`,
    `multiplyAddElsewhere`).
  - Two things of it changed on the way, after what had been built so far was
    checked whole once, and everything was checked again (below):
    - The multiply-adds and products had a closure for the call out of line,
      which put the three operands and their addresses on the stack before
      every multiply-add (seen in the disassembly). Written out, the fast way
      stays in registers.
    - How often games leave single precision was counted
      (`settings-74r-count.ps1`: a counting copy of the header, linked aside,
      the first 9,000 frames of each session interpreted in Full). Killzone:
      250,013,254 sums in it, 23,769,401 of zero, 154,622 others; 251,450,966
      products, 60,330,283 of a factor of zero, 64,127 others; 119,107,398
      multiply-adds, 28,485,107 with a product of zero, 1,152,330 others.
      Agent Under Fire: 151,746,423 sums, 8,919,758 of zero, 6 others;
      121,413,499 products, 80,126,746 of a factor of zero, 673 others. So
      zeros got a short answer of their own.
  - `ps2n-recomp --fpu-full on|off` (`compile`, `--outside`, `bios`);
    `fpuFullChanges` in `rec_rules.h` says which instructions;
    `ImageInfo::settings` (until now `cop2_settings`), bit 4.
  - The runtime: `CompiledCodeCanRun` gives a block that holds one of those
    to the interpreter where its image was made for the other mode, and the
    host says how many times; `ExecuteFpuFull` for the interpreter; nothing
    of `Lookup()` depends on a setting now.
  - The wizard: `PlayedWithFullFpu(serial, settings)`, `make.txt`'s
    `fpu-full=on`, `ps2n-remake`, the update of an older folder. The box of
    the EE FPU's clamping mode open, its entries None and Extra + Preserve
    Sign not to be chosen. The game's file put right before the pages read
    it (it was after). `ps2n::game::MaySet`: of the mode's three keys, what
    they say together decides.
  - `tests/programs/fpufull.s` (each instruction and a few chains of them over
    every pair of 32 numbers, a checksum of results and FCR31 for each), with
    what stock PCSX2 prints in Full recorded beside what it prints otherwise;
    images compiled for Full of it, of `bench` and of the console-recorded
    FPU programs; `same-as-stock-fpu-full`; `programs/fpu-full/*`: stock
    PCSX2, PS2Native interpreted, compiled for Full (nothing of it
    interpreted), compiled for the other modes, and the code compiled for
    Full in the default mode.
  - The self-test: Full, in the four rounding modes, the division's four,
    with the FPU multiply fix, on every difference of exponents and at the
    borders of the range, the accumulator's flag compared; each function in
    single precision against its Exact one; the lanes.
- **The self-test shown to fail** (`build\measure\settings-74t-mutants.ps1`,
  `-mutants2.ps1`): 24 faults planted one at a time in a copy of the header
  (a flag not set, the largest number the host's, no guard bit, the
  accumulator's flag not looked at, single precision taken at an exponent of
  1, RSQRT.S under the standing mode, every zero of a sum taken for the
  doubles', the sign of a product of zero, and the like), the copy compiled
  into two of the development tree's objects and linked aside. Every one was
  reported, and the copy with none passes.
- **Checked** (`build\measure\settings-74*.ps1`), with the header as it goes in
  but where it says otherwise:
  - The self-test, with Full: 30 instructions against PCSX2's recompiler in
    each rounding mode, at every difference of exponents, at the borders of
    the range, the division's three in each of its own rounding modes, and
    the multiplications with the FPU multiply fix: none differs, ABS.S, NEG.S,
    MAX.S and MIN.S among them. 12 million cases of the short ways against
    the Exact functions: none differs. Once more with 20 times the cases
    (`settings-74v`, 8,000 an instruction and mode, 240 million of the short
    ways): none differs. (A first such run ended at the host's own limit of
    60 seconds, which a test sets higher; nothing was wrong.) In the tests the
    self-test takes what it took in the step before.
  - `fpufull` prints the same under stock PCSX2 and PS2Native in both modes;
    24 of its 25 lines differ between the two (all but the conversions').
  - Every test (`settings-74s.ps1`, and inside WSL `settings-74i-wsl.ps1`,
    `~/ps2n` given this working tree): the development tree 1,285 passed on
    Windows and inside WSL, 0 failed, 0 skipped, 0 disabled; the module tree
    1,275 on Windows and 1,274 inside WSL, 0 failed, 0 skipped, 11 disabled
    (as before); the tools' unit tests 3 of 3 each time, one of them with a
    new case. 69 more: the new program's 41, 15 comparisons of PS2Native's
    own and ps2sdk's programs, 8 of the console-recorded FPU programs, and
    the five of `programs/fpu-full`.
  - The code for the other modes is as it was: the C++ of four games'
    executables with the code outside them, the ones Agent Under Fire and
    Killzone load, the BIOS and the 75 test programs, from this recompiler
    and from `5130f72`'s, is the same to the byte (`settings-74k`).
  - Four games compiled for Full (`settings-74e.ps1`: a PS2Native folder in
    `build\measure\kit74`, the measurement folders copied from `kit15`, brought
    up to date by its wizard, given `fpu-full=on`, compiled by their own
    `ps2n-remake` in 27 to 125 s, nothing else running; 9,748, 6,440, 28,537
    and 33,756 FPU instructions of the mode in Jak and Daxter's, Gran Turismo
    3's, Agent Under Fire's and Killzone's C++), each session against stock
    PCSX2, both in Full, drawn with Direct3D 12 (`settings-74m.ps1` for Jak
    and Daxter's first frames):
    - Gran Turismo 3, 13,582 frames: the same at every sync point, registers
      too, and the session at all 271 fingerprints.
    - Agent Under Fire, 82,844 frames: the same at every sync point,
      registers too, and the session at all 1,656.
    - Killzone, 9,300 frames: the same at every sync point, registers too. It
      parts from the session written down at frame 6,600: the mode acts on
      it, and PS2Native follows stock PCSX2 in that too.
    - Jak and Daxter: stock PCSX2 does not get through its session in Full:
      the game's own code runs off to `0F980000`, where nothing is, between
      frames 2,626 and 2,677 (`settings-74l.ps1`). PCSX2's database plays the
      game in Normal. The first 2,626 frames: place and time the same at
      every sync point, the FPU's registers among those that are; VU0's
      registers differ from sync point 1,428,398 on, at 1,012,690, as in
      Normal (the fourth step's first cause). PS2Native compiled for Full
      comes to the same `0F980000` (`settings-74n`, run on the visible desktop:
      the assertion PS2Native stops at there, "execution left RAM and ROM",
      may have stood in a box on the maintainer's screen from 02:57 to about
      03:08, when the run ended at its own time limit. Such a run belongs on
      the hidden desktop).
    - Of all four, 51 to 63 instructions of the EE's interpreted outside
      Jak and Daxter's (317,445, code of its own files nothing had been
      compiled from), and no block over the mode.
  - A game's folder played as its launcher plays it
    (`settings-74q.ps1`, the copy of Gran Turismo 3's compiled for Full, 900
    frames on the hidden desktop, muted): with Full's three keys in its own
    settings file 51 instructions were interpreted and no block over the
    mode; without them, 53,332 blocks over it.
  - A program's own settings file (`settings-74j.ps1`, `fpufull`'s, which
    says which mode it found): one that sets None or Extra + Preserve Sign is
    refused, naming the keys it sets, and so is one with Extra's key alone,
    with Extra's and without `fpuOverflow`, or with `fpuOverflow` off alone;
    Full's, Normal's, and Full's key alone or without `fpuOverflow` are
    played, and the program finds Full, Normal, Full and Full. Full beside
    the Goemon TLB fix is refused for that alone.
    - **Two things put right by it at the end.** The check had written a file
      of another name, which the host looks at for what it refuses and the
      program does not read: what it was to say of the mode played it could
      not. Given the program's own, it showed that Full's key alone is played
      in Full. `FpuClampMode`, which the host refuses by and the wizard
      compiles by, had gone by `RecompilerOptions::ApplySanityCheck`, which
      gives the defaults where the keys do not agree, and which PCSX2 calls
      nowhere. A game with Full's key alone would have been compiled for
      Normal and run interpreted, and a file with Extra's key and without
      `fpuOverflow` was let through. It goes by the highest key set now, as
      PCSX2's recompiler and its settings page do.
    - The host's line on blocks over the mode named the program's side only:
      where the BIOS's blocks were the ones compiled for the other modes it
      said the reverse. The two are counted apart.
  - The wizard's update (`settings-74p.ps1`): a scratch copy of an older
    folder whose `make.txt` named Final Fantasy X's European executable got
    `fpu-full=on`, one left as Jak and Daxter's got nothing, and asked again
    neither changed.
  - The wizard's pages (`settings-74o-wizard.ps1`), seen this time: its check
    mode (`--auto --until 3 --shots`) saves the settings step's pages as
    pictures, which the six steps before this one said a script does not
    reach (wrongly). The box is open; its list has None and Extra + Preserve
    Sign grey; choosing Full writes the three keys, Normal its own, the
    first entry none, and `PlayedWithFullFpu` says yes for Full alone (a
    trial of the wizard, compiled beside the tree and thrown away, opened
    the list and chose). The Game Fixes page greys out one box, "Preload TLB
    Hack", which is PCSX2's name for the Goemon TLB fix.
- **Timed** (`settings-74w.ps1`, nothing else running): stock PCSX2 v2.9.198
  built as its releases are, with its VU thread on, against the compiled
  game, both in the same mode, three runs each in turns. The compiled code of
  the default mode is the measurement folders' of `kit15` as it was; of Full,
  `kit74`'s (Agent Under Fire's both `kit74`'s, `settings-74x-aut.ps1`, below).
  Gran Turismo 3's and Killzone's runs of a mode all end on the same cycle
  with the same picture. Agent Under Fire's do not, stock's among themselves
  neither: with the VU thread on it is not repeatable, so its ratios say less.

| Session | Mode | Stock PCSX2 | Compiled | Ratio |
|---|---|---|---|---|
| Gran Turismo 3, 8,678 frames | default | 18.57, 18.51, 18.52 s | 18.75, 18.71, 18.56 s | 1.01 |
| | Full | 18.90, 19.00, 18.84 s | 18.91, 18.85, 18.75 s | 1.00 |
| Killzone, 9,300 frames | default | 32.78, 33.52, 33.43 s | 31.69, 31.48, 31.37 s | 0.95 |
| | Full | 35.63, 36.31, 36.11 s | 32.26, 32.55, 32.15 s | 0.90 |
| Agent Under Fire, 9,000 frames | default | 26.45, 26.57, 26.53 s | 25.63, 25.67, 25.34 s | 0.96 |
| | Full | 26.47, 26.68, 26.76 s | 26.14, 25.88, 26.11 s | 0.98 |

  The bench's FPU workload (`settings-74f-bench.ps1`, the development tree,
  the best of seven): stock 49.2 ms in the default mode and 80.4 in Full,
  PS2Native 48.7 and 39.8.
- **Agent Under Fire's timing of that batch is not used** (22.58 s against
  26.71 in the default mode, 22.97 against 26.97 in Full): in both modes 65
  of VU1's 234 blocks ran interpreted, 58 million times, and the run takes
  another course with the VU thread on. PCSX2's GameDB plays the game with
  the VUs in Extra, whose plans the third step changed; the folder's
  captures (2026-11-17) are older. The third step's record says that such a
  block is interpreted "until a folder's own compile makes it again": that
  is not enough, a session has to be played first, which writes the block
  down. What was checked on the game above does not depend on it. With what
  the day's runs had written down put where a played session's would be, the
  folder's own compile made those blocks in 15 s, and in every run after none
  ran interpreted: the rows above (`settings-74x-aut.ps1`). So:
  - the maintainer's two folders of the game, given `5130f72`'s programs,
    interpret those blocks in the first session played after, and compile
    them before the next;
  - `kit15`'s copy, which a release is timed on and the runtime's profile of
    play is trained on (`build\pgo\training.txt`), needs captures made anew
    before the next release. None other of the maintainer's games is played
    in the VUs' Extra modes by PCSX2's GameDB.
- **Found, not begun:** in the default mode every FPU result goes through
  MINSS and MAXSS. A trial (`settings-74u-default.ps1`, nothing of it kept)
  that clamps only where the exponent is 255 took the bench from 48.7 ms to
  39.9 (stock 49.6), with the same checksums. Not measured on a game.
- **Everything again after that.** The header's comment was reworded (no
  code): both systems' trees built, and every test run; the four objects that
  hold the header's code differ from before in 20 bytes each, the checksums
  of the header's text and of their debug sections (`settings-74y.ps1`). Then,
  with the two things put right (`settings-74z.ps1`, `settings-74i-wsl.ps1`):
  both trees of both systems built and every test run again, with the numbers
  above, and `settings-74j`, `74p` and `74q` with the programs made of them.
- **The maintainer's answers** (ADR 0069, 2026-11-30): "1. Commit" (to
  committing and pushing it), "2. No." (to giving their game folders these
  programs now), "3. Ok." (to the default mode's FPU clamping next, measured
  first). Committed; their folders keep `5130f72`'s programs until the next
  release; what is measured next is ADR 0070's.

### The default mode's FPU clamping measured (ADR 0070, 2026-11-30)

- **What was asked:** whether clamping an FPU result only where that changes
  it (an infinity or a NaN), as the bench's trial had (48.7 ms to 39.9), is
  worth keeping on games. At the maintainer's "3. Ok." it was measured on
  their sessions before anything of it was kept.
- **How** (`build\measure\fpu-70a.ps1`): for Jak and Daxter, Gran Turismo 3,
  Agent Under Fire and Killzone two copies each in `build\measure\kit75`, made
  from `kit74`'s (the toolchain of the tree as committed, `aa855e4`; Agent
  Under Fire's with the captures made anew), in the default mode: `-asis`, and
  `-fast`, whose toolchain's `ops_fpu.h` asks the result's exponent first.
  The counts that order and shape a game's compile are of one shape of code
  (a header's change makes them another function's), so each copy counted its
  session again, as a folder does after a session (`work\count-again.txt` and
  `ps2n-remake`, 2 to 6 minutes each), and was compiled with what it counted.
  Then stock PCSX2, as it is and fast in turns, four rounds each, all with
  PCSX2's VU thread on; and Jak and Daxter and Killzone ten rounds more, the
  two alone (`fpu-70b.ps1`).
- **Results.** As it is and fast against each other, four rounds: 0.992
  (Jak and Daxter), 0.999 (Gran Turismo 3), 0.997 (Agent Under Fire), 0.996
  (Killzone), each inside the rounds' spread. Ten rounds more: Jak and Daxter
  +0.06% with a standard error of 0.43%, Killzone -0.10% with 0.24%. There is
  no gain on games, and the game module grows by 0.5% and 0.9%. The numbers
  are in ADR 0070.
- **Beside it, for a release's timing:** counted anew, the compiled games
  stand at 0.961 (Jak and Daxter), 1.006 (Gran Turismo 3), 0.970 (Agent Under
  Fire) and 0.936 (Killzone) of stock PCSX2's time. Their measuring copies in
  `kit15` had counts of 2026-11-22, of code that has changed since; with them
  Killzone stood at 0.948 and Gran Turismo 3 at 1.008 the same day. A folder
  counts anew after its first session on new programs; a measuring copy has to
  be made to.
- **The maintainer's answers,** the same day: "1. No", "2. Yes", "3. Yes",
  "4. Yep let's handle next release" (ADR 0070). The change is not kept,
  `aa855e4` was pushed, this record is committed, and 0.6 is made next.

## 0.6 (ADR 0071)

### What it holds, and how it is made (2026-11-30)

The maintainer's words: "4. Yep let's handle next release".

Since 0.5, 0.6 holds:

- the second controller, for a second player (ADR 0064);
- PCSX2's settings the wizard held fixed, made changeable, in seven steps
  (ADR 0069), with micro code in the VUs' Extra clamping modes put right on
  the way;
- the pointer hidden over a game in full screen while it is still (ADR 0068);
- PS2Native's icon on the wizard's windows (ADR 0066).

PCSX2 is v2.9.198 and the module version 7, as in 0.5. It is made as 0.5 was,
by the scripts in the repository:

1. The version 0.6, committed and pushed.
2. The runtime's profile of play made again on each system, the training
   folders brought up to date first.
3. The trees the downloads come from built with it and tested.
4. Both downloads made and tried, a folder of 0.5's download brought up to
   date among the tries.
5. The release's runtime timed against stock PCSX2 v2.9.198.
6. A draft for the maintainer.

What differs from 0.5: the copies it is timed on (ADR 0070). On Windows the
four of `kit75` counted anew on 2026-11-30, Agent Under Fire's with its
captures made anew, take the place of `kit15`'s in both lists
(`build\pgo\training.txt`, `build\measure\timed.txt`). Inside WSL Jak and
Daxter's copy is counted anew, and Agent Under Fire's captures are made anew.

### Made and tried (2026-11-30)

The version committed and pushed as `70e1701` (18:49 UTC). The parts before
the downloads ran on the same files, begun a minute before the commit:
`release.ps1 -Parts first,training,profile,build,test` on the hidden desktop,
18:48 to 19:24 UTC; inside WSL `build\measure\release-06-linux-a.sh`, 18:50
to 19:46. The downloads were made from the commit and tried: Windows 19:25 to
19:29, Linux 19:47 to 19:51. The logs are in `build\release\0.6`
(`release-a.log`, `release-b.log`, `logs`), in `build\wsl`
(`release-0.6a.log`, `release-0.6b.log`) and, inside WSL, in
`build/release/0.6/logs`.

**The training folders.**
- **Windows:** seven, `kit75`'s four and `kit15`'s `primal`, `jakfirst` and
  `gt3first`, were brought up to date by the wizard of a first PS2Native
  folder made from the tree, and compiled by their own `ps2n-remake
  --before-play`, in 8 to 117 s each. `kit75`'s counts and captures are those
  of ADR 0070's measurement, made that morning by `aa855e4`'s toolchain.
- **Linux:** `build/kit-measure`'s seven, in 12 to 573 s each (Agent Under
  Fire's nine executables took the 573 s).
  - **Before them, Agent Under Fire's captures:** its session of 2026-11-17
    10:30, 10,800 frames, run on the tree's runtime, had 74 of VU1's 257
    blocks of micro code interpreted (ADR 0069's third step changed how they
    are planned). What that run wrote down was put where a played session's
    would be, and the folder's compile took it: run again, none was
    interpreted. The run had first ended at once, because that session was
    played with PCSX2's patches and not from a game's folder: it needs
    `-patch-archive`.
  - **After them, Jak and Daxter's counts:** its copy (`jak-vut`) had counts
    of 2026-11-22. Made to count anew (`work/count-again.txt`,
    `ps2n-remake`), it took 400 s, its counting run of 9,000 frames being the
    session at all 180 fingerprints compared.

**The runtime's profile of play.**
- **Windows:** 786 s, its counting tree built again from this source (221
  steps).
- **Linux:** 913 s.
- **Every training run of a session** was the session at every fingerprint
  compared: 216 over 10,800 frames, 186 over Killzone's whole session, and 60
  over 3,000 frames of the first sessions. Primal's boot, new in the list
  since ADR 0065, ran its 3,000 frames.
- **The release trees** compiled every object again with the new profiles
  (785 steps on Windows).

**The tests,** none skipped:
- Windows' release tree, 1,275 of 1,275;
- Linux's release tree, 1,274 of 1,274; its development tree, 1,285 of 1,285;
- the tools' unit tests, 3 of 3 on each;
- with the runtime built with link-time optimization, the eleven comparisons
  of `dma/vif/stcycl` are disabled and did not run.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.6-windows-x64.zip` | 115,389,941 | `4fac794406a802cb4c93d4ccc6e50eb329c770beed3183244aba2cea3d815e81` |
| `PS2Native-0.6-linux-x64.tar.xz` | 144,466,384 | `162e851f63c5fd1a90f1027044d57e6fff9def0a1db4aeaea048cc1ca99b9a33` |

- **Their licences** name PS2Native 0.6, commit `70e1701`, and PCSX2 v2.9.198
  with PS2Native's two changes, whose patches are in `licences\PCSX2-changes`.
- **The folders:** 491 files on Windows, 596 on Linux, each one more than
  0.5's: `ops_fpu_full.h`, the header of the EE FPU's mode Full. Neither holds
  a game or PCSX2's patches. The Linux folder's texts name no path of this
  computer.

**Each download, unpacked elsewhere:**
- **Its runtime** read Primal's `.chd` with nothing but the system on `PATH`.
- **Its wizard** made Jak and Daxter from the disc image (15 s on Windows, 13 s
  on Linux, the executable alone), and then found that folder up to date. The
  pictures it took of its pages show ADR 0069's settings no longer greyed out,
  but the Preload TLB Hack's box and the recompilers'.
- **The maintainer's session `20261119-110909`,** run again whole from that
  folder, was the session at every one of its 167 fingerprints on both systems:
  - 206 s on Windows, 215 s on Linux;
  - the same 41,554,654,904 EE cycles on both, 58.6% of them interpreted, as in
    a first session: the same as 0.5's downloads.
- **The pace record on Linux:** that run wrote down its pace, 27 stretches.
- **The update path:** a copy of the Jak and Daxter folder 0.5's own download
  made was brought up to date by 0.6's wizard ("Made with PS2Native 0.5.
  Brought up to date (PS2Native 0.6).") and compiled again (9 s on Windows, 7 s
  on Linux). The start of the session run again from it was the session at
  every fingerprint compared (18 over 900 frames, 12 over 600), and the wizard,
  asked again, found it up to date.

**The maintainer's own folders** were not touched: they hold `5130f72`'s
programs.

**The release's runtime, timed** alone on the computer, twice:
`time-games.ps1` on the hidden desktop (19:52 to 20:03 UTC), then inside WSL
`release.sh --parts stock,time` (20:03 to 20:09); and again with `-Parts time`
(20:10 to 20:17) and `--parts time` (20:18 to 20:20). That the ratios are the
means of the four rounds was decided before the second timing.

- **Stock PCSX2's trees** were built as PCSX2's releases are, at v2.9.198:
  link-time optimization, no profile, none of PS2Native's changes but the one
  that only lets PCSX2's source compile here.
- **On Windows:** copies of `kit75`'s four folders, with counts of that
  morning, ran on the release's runtime and on stock PCSX2's. **Inside WSL**
  both took `jak-vut`'s modules, counted anew the same evening.
- **How:** two rounds in turns each time, both sides with VU1 on PCSX2's VU
  thread, the maintainer's timed sessions. Nothing of any compiled run was
  interpreted: no block of the I/O processor's code, none of the vector units'.

| Game | Stock PCSX2 v2.9.198 | 0.6 | Ratio | 0.5's |
|---|---:|---:|---:|---:|
| Jak and Daxter | 33.98, 33.79; 34.12, 34.25 s | 32.82, 32.52; 33.23, 33.14 s | 0.97 | 0.98 |
| Gran Turismo 3 | 18.35, 18.74; 18.67, 18.81 s | 18.62, 19.29; 19.10, 19.00 s | 1.02 | 1.01 |
| Agent Under Fire | 26.53, 26.97; 26.80, 26.80 s | 25.79, 26.24; 26.02, 26.15 s | 0.97 | 0.98 |
| Killzone | 33.35, 33.49; 33.63, 33.69 s | 31.36, 31.57; 31.52, 31.53 s | 0.94 | 0.95 |
| Jak and Daxter, under WSL 2 | 37.09, 36.73; 36.47, 36.38 s | 36.40, 36.19; 35.64, 35.23 s | 0.98 | 0.98 |

- **Each timing alone** gave 0.96, 1.02, 0.97, 0.94 and 0.98, then 0.97, 1.02,
  0.97, 0.94 and 0.97.
- **0.5's figures** were timed with counts of play of 2026-11-22, of code that
  had changed since (ADR 0070).
- **Agent Under Fire's runs,** on both sides, part from the session at frame
  1,900, as before: its runs with the thread on do not repeat (ADR 0051).
  Every other run was the session at every fingerprint.

**The profile's weights, looked at after the timing.** Both sides had taken 1
to 2% longer than that morning (ADR 0070's measurement), the compiled Gran
Turismo 3 a little more. So the release's runtime was run in alternating
rounds against that morning's, built from the same code with 0.5's profile,
on the same modules (`build\measure\release-06-ab.ps1`, six rounds): it took
1.04% longer on Jak and Daxter (standard error 0.27%), 0.38% on Gran Turismo 3
(0.62%).

- **What differs between the two profiles** (`llvm-profdata overlap`): 29
  functions changed since 0.5 and hold 45% of the old profile's counts. They
  are PS2Native's interpreters of the vector units' and the EE's code and what
  compiled play shares with them (the EE provider's loop, the end of a VU
  program). That morning's runtime was compiled without counts there. Most of
  those counts come from the three training runs that are first sessions or a
  boot.
- **Tried, on trial runtimes** (`build\measure\release-06-profile.ps1`, a tree
  of its own; a control built there with the release's profile is the
  release's runtime to the byte count): the four plays' counts weighed ten
  times the three others', and the plays' counts alone. With them 0.5's own
  download's runtime, which loads these modules. The same modules, six rounds
  in turns, against the release's runtime:

| | 0.5's runtime | Plays weighed ten times | Plays alone |
|---|---:|---:|---:|
| Jak and Daxter | -0.41% (0.64) | -1.47% (0.69) | -1.10% (0.74) |
| Killzone | +0.04% (0.28) | +0.29% (0.25) | -0.03% (0.35) |
| Gran Turismo 3 | +0.70% (0.25) | -0.17% (0.10) | +0.49% (0.15) |
| Agent Under Fire | -0.19% (0.39) | -0.52% (0.51) | +0.42% (0.46) |
| A first session of Jak and Daxter, 2,000 frames, three rounds | +0.54% (0.17) | -0.85% (0.17) | +14.75% (0.16) |

  In brackets the standard error of the difference, in %. Agent Under Fire's
  runs are of the same work, not the same run (above).
- **Ten rounds more of the weighed one:** Jak and Daxter +0.41% (0.25),
  Killzone -0.19% (0.26). The -1.47% was chance, and so nothing is changed:
  the profile stays as the scripts make it. The plays alone are out, since
  they make a first session 15% slower.
- **0.6's runtime takes as long as 0.5's** on the same modules, within what
  these rounds can tell. That the compiled games' ratios stand below 0.5's is
  the counts made anew (ADR 0070).
- **That morning's runtime** being 1% faster on Jak and Daxter in six rounds,
  3.9 standard errors, is not explained. A difference of 1 to 1.5% on that
  game in six rounds is not to be believed until ten or more have repeated it.

**The notes and the draft.** The notes, `build\release\notes-0.6.md`, were
written from the record, every number of PCSX2's database in them counted in
its file. The draft, a pre-release on `70e1701`, was made by `release.ps1
-Parts draft` (21:56 UTC): GitHub gives both files their sizes and the
SHA-256 above. Nothing is public, and there is no tag.

### Published, and the maintainer's folders given its programs (2026-11-30)

The maintainer's answers: "1. Yes", "2. Yes", "3. Yes" (ADR 0071).

- **Published** at 22:25 UTC by the session (`gh release edit v0.6
  --draft=false`), a pre-release, the tag `v0.6` on `70e1701`. GitHub gives the
  files' sizes as 110 MB and 138 MB. Fetched without signing in, each comes
  whole (115,389,941 and 144,466,384 bytes).
- **The website and the README** moved to it: the downloads, the platforms'
  lines, Phase 5's paragraph with 0.6's figures and what is in it, the roadmap's
  lead, and the games tried, nine with Primal. The charts are dated measurements
  and stay as they were. The page was looked at in a headless browser.
- **Primal,** made and played by the maintainer on 2026-11-28, counted now among
  the games tried. Its session of that day, as its own pace file has it: 27,949
  frames, 592.0 s to frame 27,900, which is 47.1 frames a second, 94% of the
  console's 50; 26 of its 93 stretches of 300 frames below 49 a second. It is a
  first session, its code met for the first time.
- **Their PS2Native folders** made again from `70e1701` (`release.ps1 -Parts
  theirs`, `release.sh --parts theirs`), in 3 and 4 s. `build\kit` holds the
  Windows download's 491 files and `build/PS2Native` inside WSL the Linux
  download's 596, the same bytes, their games and PCSX2's patches aside. The
  licences in each name 0.6 and the commit. On Windows the six records written
  since the commit were set aside while `build\kit` was made (the part refuses
  a tree with changes), and put back the same bytes.
- **Their game folders** given its programs by that folder's wizard and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`), in 14 minutes:
  each compiled its game again; the start of the session the script's rule chose
  was run again with the new programs; the wizard was asked again; the memory
  cards were compared.

| Folder | Compiled in | Its start run again |
|---|---:|---|
| 007 - Agent Under Fire (nine executables) | 328 s | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | 97 s | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | 23 s | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Killzone | 116 s | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Primal | 68 s | 900 frames of 2026-11-28 12:06, 18 of 18 |
| Resident Evil – Code: Veronica X | 40 s | no session yet |
| Secret Agent Clank | 55 s | no session yet |
| SSX Tricky | 60 s | 900 frames of 2026-11-27 15:42, 18 of 18 |

- **What each run interpreted** is what the same sessions' runs interpreted at
  the update of 2026-11-29, to the cycle: 54,009,560 and 117 EE cycles in the
  two Agent Under Fire folders, 111 in the other four.
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were: two cards in each folder that
  has been played, none changed; the two never played have none.
- **Counting once more:** Primal's folder and SSX Tricky's count their profiles
  once more after their next session of 3 minutes, as both were waiting to
  before this update. The other folders have no counts.
- **Agent Under Fire's two folders** have captures of micro code older than
  ADR 0069's third step, so their next session runs some of VU1's blocks
  interpreted, which the folder compiles when the game is closed.

### The old files deleted (2026-11-30)

The maintainer's answer: "2. Yes" (ADR 0071). By `build\measure\clean-06.ps1`
and, inside WSL, `clean-06-linux.sh`.

- **Found first:** nothing in the lists or the repository's scripts still named
  them but `training-vut.txt` (an older copy of the list), moved to `kit75`'s
  folders. The 29 sessions and memory cards in them are the same bytes
  elsewhere (`kit75`, the maintainer's folders, `build\measure\sessions`).
  Nothing of PS2Native ran on either system.
- **Deleted on Windows:**
  - `build\measure\kit74`, 8.3 GB counted: ADR 0069's seventh step's copies;
  - `kit15`'s `aut`, `gt3`, `jak` and `killzone`, and the twins that step made
    of three of them;
  - 0.5's downloads, folders and `check`, from `build\release\0.5`. Its logs
    stay, since the record names them. Both files are on GitHub.
- **Deleted inside WSL:** the same of 0.5's, 3.0 GB, its logs kept. WSL's disk
  file was then given its space back (`fstrim`, `--compact`): 40.3 GB to 36.9.
- **Free space on C:** 406.1 GB before, 418.5 GB after the files, 447.7 GB
  after WSL was stopped and its disk file compacted. The last step gave more
  than the disk file shrank by; why was not looked into.
- **Looked at after:** inside WSL the clone at `70e1701` with nothing differing,
  `git fsck --connectivity-only` with no fault, the four build trees, the
  measurement folders, and clang 22.1.3.
- **Kept:** `kit15`'s `primal`, `jakfirst` and `gt3first` and `kit75`'s four
  (both in the lists), `kit-measure`, 0.1's own folder, and 0.6's files, where
  the Jak and Daxter folder its download made is the next release's `-Earlier`.

## Faster updates (ADR 0072)

The maintainer's words, on 2026-11-30: "Ok work on faster updates".

### What an update was, and what it has to be (2026-11-30)

- **Why every update compiled everything.** A game's folder told its toolchain
  by files' sizes and times (`work\objects\toolchain.txt`, and in
  `work\compiled-from.txt`). Every link of the runtime writes
  `ps2n-host.lib` again, so it was another each time.
- **Relinked, it is the same.** The import library of two links of one day, 18:49
  and 19:11, is the same 26,414 bytes, and every file of the two toolchains made
  then is the same.
- **The folders' last five updates, by the contents of what they were given:**

| From | To | What of the toolchain differed |
|---|---|---|
| `d50ef76` | `bbe4e56` (0.5) | nothing |
| `bbe4e56` | `1993dc8` (the second controller) | nothing |
| `1993dc8` | `0eb94a6` (the hidden pointer) | nothing |
| `0eb94a6` | `5130f72` (the settings) | `vu_steps.inc`, `ops_vu0.h`, `vu_ops.h`, `vu_recomp.h`, the recompiler |
| `5130f72` | `70e1701` (0.6) | `ops_fpu.h`, `ops_fpu_full.h`, `recomp.h`, the recompiler |

### What was built

- **`wizard/toolchain.{h,cpp}`:** a toolchain told by contents; what an object is
  made with (the compiler, the flags, the counts, the headers its source
  includes); what the objects of a folder were made with (`made-with.txt`); and
  a folder of 0.6 or earlier taken over.
- **`wizard/include_closure.h`:** what a file includes, itself or through others,
  from its `#include` lines alone, with a unit test of its own (`unit/wizard`,
  ten cases): the tools' unit tests are four now.
- **`wizard/recipe.{h,cpp}`:** how a folder's modules are made, moved out of
  `remake_main.cpp`, since the wizard's update reads it too.
- **`wizard/pipeline.cpp`:** translating only where what it takes is another
  (`work\translated-from.txt`), and what can be translated apart at once; an
  object kept only where it is made with what it would be made with now.
- **`wizard/package.cpp`, `wizard/update_window.cpp`:** the folder taken over
  before the new programs are copied, and what the update changes said.
- **`wizard/remake_main.cpp`:** the play counted again only where the game's own
  code is compiled again.

### How it was checked

**The method.** A copy of a game's folder, from a PS2Native folder made from the
tree (`build\measure\kit76`). Something of that folder's toolchain is changed;
its wizard brings the copy up to date; the copy compiles what is left, as its
launcher has it do. Then the copy is compiled whole, from nothing, with the
same programs, and every object of the two is compared, byte for byte, but for
the time COFF objects have in their header. By `faster-72a.ps1` (the changes),
`faster-72c.ps1` (the situations), `faster-72d.ps1` (the faults planted),
`faster-72g.ps1` (the rehearsal), `faster-72h.ps1` (the pictures), all in
`build\measure`; inside WSL `faster-72.sh`.

**What made the checks see something:**

- A change of a comment changes no object, so an object passed over cannot be
  told from one compiled again. Each header was given a function the compiler
  has to emit, with a number of its own each time.
- Four objects of the BIOS differed in a copy compiled whole, with nothing
  changed: LLVM names a static function of a profile by its source's path, and
  the copy's is another. Copies are compiled whole where they stand first.
- Every case begins from nothing compiled, and not from what the code under test
  left of the case before: two faults had passed because of that.
- A fault's source put back with its old time is not built again: `ninja`
  compares times, and the faults added up. Put back with a new one.
- One case had not been run at all, and said nothing: the wizard had refused
  ("is running: close it first"), Windows still holding the program that had
  ended a moment before. Once in about ninety updates. An update the wizard does
  not do counts as wrong since, after one more try.

**Found by reading the code again,** and closed:

- A file of C++ deleted from `work\generated` would not have been written again,
  translating being skipped: what is there is part of what says so now, and a
  0.6 folder is taken over only where every object has its source.
- A folder given back to 0.6's programs keeps `translated-from.txt` of the later
  ones, which says nothing of what 0.6 translated since. Where 0.6 compiled
  last, whatever else is said is older.
- A file copied over another may have its size and its time. An update removes
  the digests that were kept.
- An `#include` after a comment on its line, an `#embed` and an `#import`: no
  header of ours has one, and they are read so that none is passed over.
- The flags an earlier PS2Native compiled with were taken for the same from 0.1
  on. Version by version, 0.2 to 0.6 are the same in all that is written down of
  them (their flags, those for the counts, what they told a toolchain and their
  objects by); 0.1 gave no function a section of its own on Linux. It is the one
  that wrote no `programs.txt`, and a folder without one is not taken over.
- `make-game.ps1` compiles into the same folder and says nothing of it: it takes
  back what the folder's own compile had said.
- What the window said of an update was whether the toolchain's files were the
  same and every object made with them; it says now whether the modules are the
  ones a compile with the new programs would leave, which is what is asked.

### The changes, each held to a whole compile (2026-12-01)

Jak and Daxter's copy, alone on the computer; it has 128 objects and compiles
whole in 54 to 56 s. "Have it" are the objects that a whole compile makes
otherwise than before the change.

| What an update changes | Have it | Compiled | Seconds |
|---|---:|---:|---:|
| nothing: every file written anew | 0 | 0 | 1.4 |
| the import library, another byte | 0 | 0 | 2.1 |
| the linker, another byte | 0 | 0 | 2.1 |
| `module_entry.cpp` | 4 | 4 | 2.2 |
| `runtime/game_module.h` | 4 | 4 | 2.2 |
| `ps2n/vu_ops.h` | 21 | 21 | 3.8 |
| `ps2n/vu_step.h` | 21 | 21 | 3.8 |
| `ps2n/iop_ops.h` | 21 | 21 | 5.8 |
| `ps2n/ops_fpu_full.h` | 90 | 90 | 31.4 |
| the same, its contents other and its size the same | 90 | 90 | 31.5 |
| `ps2n/ee_state.h` | 90 | 90 | 31.6 |
| `ps2n/ops_cop0.h` | 90 | 90 | 31.7 |
| `ps2n/ops_vu0.h` | 107 | 107 | 33.1 |
| `ps2n/pcsx2_layout.h` | 124 | 124 | 34.4 |
| the recompiler, another byte (three runs) | 0 | 0 | 23.4 to 23.5 |
| the recompiler, its version another | 2 | 124 | 55.7 |
| the compiler, another byte | 0 | 128 | 34.3 |
| what is said of 10 objects says otherwise, and the entry a comment more | 0 | 13 | 3.2 |

- **Every object of an incremental compile is a whole compile's,** in each of
  them. None with the change was missed. None was compiled without it but where
  the recompiler's version, the compiler or what is said of an object is
  another, where it has to be.
- **On four more games' copies the same:** Gran Turismo 3's (129 objects) with
  all of those changes; Agent Under Fire's (221), Killzone's (138) and Primal's
  (77, a folder without captures) with eight of them.
- **Inside WSL the same,** on a copy of Jak and Daxter's folder with counts, with
  ten of them: 0, 4, 21, 21, 90, 107, 124, 124, 128 and 0 objects compiled for
  nothing, the entry, `vu_ops.h`, `iop_ops.h`, `ops_fpu_full.h`, `ops_vu0.h`,
  `pcsx2_layout.h`, the recompiler's version, the compiler and the linker, in
  3.4, 2.1, 12.0, 18.9, 81.0, 84.9, 85.1, 113.1, 82.5 and 2.1 s, on half the
  processors and with Windows' batch beside it, where a whole compile took 90 to
  116 s.

### The situations, held to a whole compile the same way

On Gran Turismo 3's copy on Windows and Jak and Daxter's inside WSL, all as they
should be:

- **A compile stopped** after 8 to 10 of its objects, and started again; two
  updates, the first one's compile stopped; an update taken back before it was
  compiled (no object written).
- **A translation stopped** with 2 to 43 of its 129 files written, and finished;
  or the update taken back and another made.
- **A translation that fails** (a capture that is none), on Windows: it says so,
  none of its programs is left running, and with the capture put right it
  compiles.
- **The folder moved:** nothing compiled.
- **A file of C++ deleted** by hand: written again.
- **Other counts** put in (Windows): every object compiled with them.
- **A session's new code** (one IOP block) after an update: 17 objects.
- **A folder 0.6's programs compiled last,** by what it says: everything
  compiled. And one really given back to 0.6's wizard and compiled by its
  programs, then brought up to date again (Windows), with and without what those
  wrote of it.
- **A folder of 0.6** as it left it: taken over, nothing compiled. Its
  toolchain's time changed since, its contents changed, or changed as the new
  programs have them; its captures changed (17 objects); a source gone; what it
  says of its toolchain another: compiled as it would have been.
- **A game made from nothing,** Gran Turismo 3 from its disc: by the wizard (16 s
  on Windows, 14 inside WSL), where the first start compiles nothing, and a
  header of the IOP's code 4 of its 77 objects; and by `make-game.ps1` on
  Windows, twice over, where the folder's own compile makes everything once
  more, as it always has.
- **A game 0.1's own wizard made,** on Windows: brought up to date, all of its 77
  objects compiled, none at the next start.
- **The counts:** not again after an update of the import library or of the
  entry; again after one of the EE's code; and the counting itself (95 s on
  Windows, 603 s inside WSL), after which an update that changes nothing
  compiles nothing.

### The faults planted

Each in the sources, built, and the cases named run on Gran Turismo 3's copy.
All twenty-five are caught.

| Fault | Caught by |
|---|---|
| an `#include` of an `#include` not followed | a header of both (`ops_vu0.h`) |
| headers no part of what an object is made with | a header of the EE's code |
| an object made with something else not removed | the same |
| the toolchain no part of what the modules are compiled from | the same |
| the C++ taken for translated wherever it was once | the recompiler; a session's new code |
| a 0.6 folder's toolchain not compared | its time, its contents changed |
| the digests kept told by size alone, and kept over an update | a header of the same size |
| what is in `work\generated` not looked at | a file deleted |
| what is said of objects believed where 0.6 compiled since | the folder 0.6 compiled |
| what is said of the C++ kept when a 0.6 folder is taken over | the folder given back, without what 0.6 wrote |
| the entry's own source no part of it | the entry |
| the counts no part of it | other counts |
| the play never counted again | the counts |
| the play counted again after every update | the counts |
| a 0.6 folder's captures not compared | its captures changed |
| the captures no part of what the C++ is translated from | a session's new code |
| a 0.6 folder never taken over | a 0.6 folder as it left it |
| a folder that does not say whose its programs are taken over | a 0.6 folder without its `programs.txt` |
| a source's time not looked at | the recompiler's version |
| 0.6's flags written down otherwise | a 0.6 folder's captures changed |
| what is said of the C++ kept while it is translated again | a translation stopped, its update taken back |
| the recompiler no part of what the C++ is translated from | the recompiler's version |
| a translation's failure passed over | a translation that fails |
| the next step begun before every translation has ended | a compile stopped |
| the flags no part of what an object is made with | a program with other flags (the control, with the flags in it, is right) |

### The eight folders, on copies

An update of the maintainer's eight game folders, rehearsed on copies of them
(`build\measure\kit77`; their own only read), in seconds of compiling. "At 0.6":
the update of 2026-11-30.

| Folder | Objects | At 0.6 | Nothing changes | A header of the micro code | A header of the EE's code | Compiled whole |
|---|---:|---:|---:|---:|---:|---:|
| 007 - Agent Under Fire | 470 | 328 | 1.2 | 2.8 | 279.1 | 285 |
| Agent Under Fire | 221 | 97 | 1.2 | 4.3 | 80.0 | 87 |
| Gran Turismo 3 | 128 | 23 | 1.3 | 2.5 | 16.8 | 22 |
| Killzone | 138 | 116 | 1.2 | 2.9 | 100.9 | 113 |
| Primal | 128 | 68 | 1.2 | 2.4 | 57.9 | 67 |
| Resident Evil – Code: Veronica X | 77 | 40 | 1.2 | 1.9 | 33.9 | 38 |
| Secret Agent Clank | 77 | 55 | 1.2 | 1.9 | 53.4 | 54 |
| SSX Tricky | 128 | 60 | 1.3 | 2.7 | 53.1 | 59 |
| **All** | | **787** | **9.8** | **21.5** | **675.0** | **723** |

- **The first column of "nothing"** is the first update of a folder 0.6 left:
  taken over, its whole toolchain read. A start after that takes 0.05 to 0.08 s.
- **Compiled whole** after it, each is what the update left, object for object.
  The two folders with counts (Primal's, SSX Tricky's) differ in the BIOS's four
  objects, being copies at another path.
- **The header of the EE's code** was changed back from the micro code's, whose
  17 objects it has compiled again as well.
- **The wizard's own time** for the eight: 52 s for the first update, which reads
  both toolchains whole (44 s once the last change was in), 22 s for the next.
- **`update-games.ps1` on fresh copies** (its parts `saves`, `update`, `remake`,
  `check` and `again`), with the final programs: 86 s in all, its checks
  included, where the same took 14 minutes at 0.6. The start of each session the
  script's rule chose, run again with the new programs, is the session at 18 of
  18 fingerprints; the wizard asked again changed nothing; the memory cards are
  as they were.

### What a session's own compile takes

On copies of Jak and Daxter's folder, with 0.6's programs and with these, three
times each, alone on the computer:

| A session that | 0.6 | Now |
|---|---:|---:|
| ran functions no session ran before, and met no new code | 22.2 to 23.3 s | 0.9 s |
| met a new block of IOP code | 25.6 to 25.8 s | 25.5 to 25.8 s |
| met a new block of micro code | 23.9 s | 23.4 to 25.2 s |

The first links the modules again in the new order and does nothing else now.
The others translate everything again, as before, of which the game's
executable takes 21 s. A game of several executables translates them at once:
007's whole compile went from 328 s to 285.

### Measured for a step that is not built

A change of the EE's headers still has nearly all of a game compiled again.
Whether it changes what a file comes to is known after the front half of its
compile (the C++ read and its code written as LLVM's own, before any
optimizing):

- **The front half** is 5%, 12% and 19% of the compile of three of Killzone's
  files (3.0 of 66.5 s, 1.3 of 10.6, 1.2 of 6.2), with other work beside it.
- **A compile in two halves gives the same object,** byte for byte, for three
  files of Primal's folder with its counts, two of the game's and one of the
  BIOS's, and takes about as long as in one.

### The tests

At below-normal priority on Windows and on half the processors inside WSL. The
trees' tests ran before the last change, 0.1's case, which is in the wizard
alone; the unit tests and the cases it touches ran after it on both systems.

| | The tools' unit tests | The module tree | The development tree |
|---|---|---|---|
| Windows | 4 passed | 1,275 passed, 11 disabled | 1,285 passed |
| Linux (WSL 2, Ubuntu 22.04) | 4 passed | 1,274 passed, 11 disabled | 1,285 passed |

None failed and none was skipped. `unit/wizard` is new among the tools' unit
tests. The eleven disabled are the ones a module tree has had disabled before.

### The maintainer's answers (2026-12-01)

"1. Yes 2. Now. 3. Yes. 4. ^Yes" (ADR 0072): committed and pushed as `8404727`;
their game folders given these programs; a step further next (ADR 0073); the
trial copies deleted.

- **Their eight game folders on Windows,** by `update-games.ps1` with every part,
  from 10:23:58 to 10:25:30: the PS2Native folder made from `8404727` with nothing
  differing; each folder taken over (the wizard 4.6 to 8.5 s), nothing compiled in
  any (about a second of looking), the start of a session of each of the six that
  have one run again and the session at 18 of 18 fingerprints, the wizard asked
  again and changing nothing, the memory cards and sessions as they were. Primal's
  and SSX Tricky's count their play once more after their next session of 3
  minutes, as both were waiting to before.
- **Inside WSL** the clone moved to `8404727` and the PS2Native folder made again.
  It has no game.
- **Deleted:** what ADR 0072 lists.

## A file compiled again only where its code changes (ADR 0073)

The maintainer's words, on 2026-12-01: "3. Yes."

### Whether two halves make the object one step makes (2026-12-01)

On copies of the maintainer's eight game folders (`build\measure\kit78`; their
generated C++, 0.6's toolchain, their counts), by `halves-1.ps1`: every file
compiled in one step, and in two (the front half without the counts).

- **1,343 objects, none other than the one step's,** the two folders with counts
  among them.
- **It takes longer.** The folders that ran with nothing beside them: Gran
  Turismo 3 1.10 times the one step, Primal 1.06, Resident Evil 1.05, SSX Tricky
  1.05, Secret Agent Clank 1.02. The front half alone is 6% to 22% of it.

### Where a piece of inline assembly stands

The first trial of an update: a comment at the end of `ops_fpu.h`, and 7 of Gran
Turismo 3's 91 files came to something else, their objects the same.

- **Why.** LLVM's code has, at each piece of inline assembly, a number that says
  where it stands (`!srcloc`): clang's own count of every character it had read
  by then, over all files. A comment moves every piece after it. The headers had
  sixteen pieces: what every division and square root of the FPU goes through
  (`ops_fpu.h`, two), VU0's host instructions (`ops_vu0.h`, thirteen), one of the
  EFU's (`vu_ops.h`). Half of most games' files use one.
- **LLVM's code as text** could be read over for those numbers. It is ten times as
  large as bitcode (45.8 MB for one of Killzone's files, against 4.6).
- **Moved into a header of their own** (`ps2n/asm.h`), which the front half is told
  to read before any other (by its name, since the length of its path counts as
  well), no other header's change moves them. By `halves-3.ps1` on the eight
  folders: with a comment of a length of its own at the top of every other header,
  and a function no file uses, none of 1,335 files comes to anything else. Their
  1,335 objects, made in two halves with the headers moved, are 0.6's one-step
  objects, byte for byte.

### What was built

- **`wizard/platform.h`:** `FrontArguments`, `BackArguments`.
- **`wizard/toolchain.{h,cpp}`:** the note beside each object (`ObjectNote`), what
  an object is by what its source came to (`CodeOf`); where an earlier PS2Native
  compiled last, the notes taken away (`CompiledByEarlier`, `ForgetEarlier`); the
  taking over of a folder of 0.2 to 0.6 taken out (`KeepEarlier` and what it was
  made of, some 150 lines).
- **`wizard/pipeline.{h,cpp}`:** the two halves, the note taken away before an
  object is written and written after; the pieces of the translating
  (`PiecesOf`), each with a line of its own in `work\translated-from.txt`; a
  program of a run that was stopped has nothing to say in the next.
- **`runtime/include/ps2n/asm.h`,** and `ops_fpu.h`, `ops_vu0.h` and `vu_ops.h`
  without what it has. The runtime takes it too; the module version stays 7, since
  nothing a module and the runtime share changes.
- **`tests/unit/wizard_tests.cpp`:** inline assembly in `asm.h` alone. Eleven cases.
- **`make-game.ps1`** takes the notes away as well; `.gitattributes` gives `asm.h`
  the same line endings in every checkout, since its length counts in every file.
- **Built and taken out again:** a step that only read what the files come to after
  an update that changes nothing, for folders that do not know. The headers' move
  has everything compiled once, which writes it down.

### The changes, each held to a whole compile (2026-12-01)

As ADR 0072's: something of the trial folder's toolchain is changed, its wizard
brings a copy up to date, the copy compiles what is left, and then it is compiled
whole with the same programs (`build\measure\halves-2a.ps1`, `kit79`). An object
written anew is told by the file's own number on the disk, since one that stands is
given a new time. "Otherwise" are the objects a whole compile makes otherwise than
before the change.

| What an update changes | Gran Turismo 3 (129 objects): otherwise | Written | Seconds | Jak and Daxter (128): otherwise | Written | Seconds |
|---|---:|---:|---:|---:|---:|---:|
| nothing: every file written anew | 0 | 0 | 1.2 | 0 | 0 | 1.4 |
| a comment at the end of `ops_fpu.h` | 0 | 0 | 5.2 | 0 | 0 | 7.8 |
| a comment at the top of `ops_int.h` | 0 | 0 | 5.2 | 0 | 0 | 7.9 |
| a function no file uses, in `ops_mmi.h` | 0 | 0 | 5.2 | 0 | 0 | 7.7 |
| an instruction (`PEXCW`) no file uses, made otherwise | 0 | 0 | 5.2 | 0 | 0 | 7.8 |
| an instruction few files use (`RSQRT.S`), made otherwise | 4 | 4 | 9.6 | 1 | 1 | 20.2 |
| what every FPU register is stored with, made otherwise | 30 | 30 | 20.9 | 26 | 26 | 33.3 |
| a function in every file of `ops_fpu_full.h` | 91 | 91 | 22.1 | 90 | 90 | 34.4 |
| a function in every file of `pcsx2_layout.h` | 125 | 125 | 24.0 | 124 | 124 | 37.6 |
| the same length, one digit other | 91 | 91 | 22.2 | 90 | 90 | 34.5 |
| a function in every file of `vu_ops.h` | 21 | 21 | 2.7 | 21 | 21 | 4.3 |
| a function in every file of `iop_ops.h` | 21 | 21 | 5.5 | 21 | 21 | 6.3 |
| a comment in `game_module.h` | 0 | 0 | 2.0 | 0 | 0 | 2.4 |
| `module_entry.cpp` | 4 | 4 | 2.0 | 4 | 4 | 2.4 |
| the import library | 0 | 0 | 1.9 | 0 | 0 | 2.3 |
| the linker, another byte | 0 | 0 | 1.9 | 0 | 0 | 2.4 |
| the recompiler, another byte | 0 | 0 | 7.1 | 0 | 0 | 23.7 |
| the recompiler, its version another | 2 | 2 | 10.8 | 2 | 2 | 29.8 |
| the compiler, another byte | 0 | 129 | 24.2 | 0 | 128 | 37.9 |
| what 9 objects say they are made with | 0 | 0 | 2.1 | 0 | 0 | 2.5 |
| and what they came to; or cut short | 0 | 9 | 2.8 | 0 | 9 | 3.5 |
| compiled whole | | 129 | 28 | | 128 | 58 |

- **Every object of an incremental compile is a whole compile's,** in each of
  them. None that comes out otherwise was missed; none was written needlessly but
  where the compiler or what is said of an object is another, where it has to be.
- **0.6's own programs' objects,** made in one step, are these programs' objects
  made in two halves, at the same place: 129 and 128, none other.
- **The seconds** are of runs with nothing else on the computer, before the taking
  over was taken out. The objects are of the final code as well, every change
  again on Gran Turismo 3's copy; and a function in every file of `asm.h`, which
  comes out otherwise in all 129 and is written in all.
- **On four more games' copies,** on the final code, with nothing missed and nothing
  written needlessly:

| | Jak and Daxter (128 objects) | Primal (77) | Agent Under Fire (221) | Killzone (138) |
|---|---:|---:|---:|---:|
| one step against two halves: other objects | 0 | 0 | 0 | 0 |
| a comment | 0: 7.9 s | 0: 9.4 s | 0: 14.2 s | 0: 12.7 s |
| `RSQRT.S` | 1: 20.2 s | 3: 16.7 s | 8: 24.4 s | 39: 62.8 s |
| what every FPU register is stored with | 26: 33.6 s | 66: 56.2 s | 97: 97.8 s | 75: 89.7 s |
| `asm.h` | all: 37.9 s | all: 55.2 s | all: 102.5 s | all: 93.0 s |
| the recompiler's version | 2: 29.4 s | 0: 17.7 s | 2: 21.3 s | 2: 23.5 s |
| compiled whole | 58 s | 63 s | 108 s | 101 s |

- **Inside WSL** on Gran Turismo 3's copy (128 objects, half the processors): the
  same, for sixteen of the changes, four of them on the final code (a comment,
  `RSQRT.S`, `asm.h`, the recompiler's version): 0 objects for a comment, 4 for `RSQRT.S`, 90
  and 124 where every file is another, 2 of 124 for the recompiler's version; and
  one step against two halves on that copy and on Jak and Daxter's with counts:
  128 and 128 objects, none other.

### The situations, held to a whole compile the same way

On Gran Turismo 3's copy on Windows and inside WSL (`halves-2c.ps1`, `halves.sh`),
all as they should be: every one of them with the taking over taken out, and after
the last thing that was closed (a folder given back to an earlier PS2Native) those
that it touches again. Those of ADR 0072, and:

- **A compile stopped in the middle of its back halves,** finished; or the update
  taken back and another made, where the objects written for it have to go: none
  is said to be what the folder said of it before. No note is ever left without
  its object.
- **Stopped while it only looks** (front halves): finished, no object written, none
  of what the front half wrote left.
- **An update that has every file looked at and none compiled:** the play is not
  counted again, and the next update looks at none of them again.
- **The recompiler's version another:** 2 objects written of 125 looked at; the
  next update looks at none of the others again, though their sources are newer.
- **A session's new code,** of each kind: only that kind is translated, and the
  objects whose code is another are written: on Gran Turismo 3's copy 11 of the
  IOP's 17 (4.0 s), 6 of the micro code's (2.0 s), 1 of the BIOS's (2.3 s), 1 of
  the game's (6.2 s; the disc is read for it).
- **Objects deleted, what is said of them left:** compiled.
- **A header that does not compile:** it says so, and put right it compiles.
- **Folders of 0.6,** each way they can stand, and one as `8404727` left it: every
  object written, once, and nothing after.
- **A folder given back to 0.6's programs, and one to `8404727`'s,** translated and
  compiled by them and brought up to date again: every object written, none of what
  was said before believed. (The second was found rereading the code: `8404727`
  takes no note away, and a note would have been of an object that is no more. Its
  own file beside the objects says now that it compiled last, as 0.6's does.)
- **A game made from nothing** by the wizard (16 s) and by `make-game.ps1`.

### The faults planted

31 in the sources, one at a time, each built and the cases named for it run; all
caught (`halves-2d.ps1`). New to this step:

| Fault | Caught by |
|---|---|
| an object's code told without what its source came to | one instruction made otherwise |
| without the flags and the counts | other counts |
| any object with a note taken for the same | one instruction made otherwise |
| what is said of an object left while it is written anew | a compile stopped: notes without their objects |
| what is said of an object that is gone believed | objects deleted |
| an object that stands not given a new time | the recompiler's version: 124 looked at again |
| a source's time not looked at | the recompiler's version |
| the inline assembly's header not read first | a comment in `ee_state.h`: 30 objects written |
| the back half without the counts | one step against two halves |
| the front half optimized | the same |
| linked before every file is compiled | a compile stopped |
| the play counted again wherever a file is looked at; or never | the counts |
| a piece translated without its capture counted: the micro code's, the IOP's, the BIOS's, the game's | a session's new code of each kind |
| what a piece wrote not looked at | a file deleted |
| what is said of a piece kept while it is translated | a translation stopped, its update taken back |
| the recompiler no part of a piece | the recompiler's version |
| a piece's failure passed over | a translation that fails |
| the notes left where an earlier PS2Native compiled last | its file beside the objects |
| 0.6 not told as one, `8404727` not told as one | the folder given back to each |
| `asm.h` no part of what every object is made with | a function in it |
| what a PS2Native up to 0.6 translated taken for what is said | the folder given back to 0.6 |

And five of ADR 0072's again, on this code (those of the taking over went with it),
the thirty-one all on the final code. Two were not caught at first: the header that
changed was read after the assembly's anyway, and the stopped compile was looked at
only once it had been finished. Both cases were made able to. One fault was planted
wrongly at first (the front half then did not compile at all), and again rightly.

### The eight folders, on copies

Updates of copies of the maintainer's eight game folders, one after another
(`halves-2g.ps1`, `build\measure\kit78`), on the final code, nothing else running,
in seconds of compiling. Their first is from `8404727`'s programs to these. The
wizard's own time is 22 s for each.

| Folder | Objects | The first | Nothing | A comment, EE | `RSQRT.S` | Micro code | Recompiler's version | Whole |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 007 - Agent Under Fire | 470 | 308 | 1.3 | 42.7 | 50.8 (8) | 3.2 | 50.0 (2) | 305 |
| Agent Under Fire | 221 | 97 | 1.3 | 14.5 | 21.9 (8) | 4.9 | 21.3 (2) | 93 |
| Gran Turismo 3 | 128 | 26 | 1.3 | 5.4 | 8.8 (4) | 2.9 | 11.0 (2) | 24 |
| Killzone | 138 | 119 | 1.2 | 13.0 | 82.8 (39) | 3.3 | 23.5 (2) | 123 |
| Primal | 128 | 72 | 1.2 | 10.3 | 19.0 (3) | 2.8 | 19.0 (2) | 72 |
| Resident Evil – Code: Veronica X | 77 | 42 | 1.2 | 7.0 | 7.0 (0) | 2.1 | 12.2 (0) | 40 |
| Secret Agent Clank | 77 | 56 | 1.2 | 4.9 | 4.9 (0) | 2.1 | 7.3 (0) | 55 |
| SSX Tricky | 128 | 62 | 1.2 | 8.1 | 8.0 (0) | 3.0 | 14.1 (2) | 60 |
| **All** | 1,367 | **782** | **10** | **106** | **203** (62) | **24** | **158** (12) | **772** |
| With ADR 0072 alone | | 723 | 10 | 675 | 675 | 22 | 723 | 723 |

- **In brackets** the objects written. The other columns: all 1,367, none, none,
  134 (the micro code's files, and in each module the entry and its list).
- **After the five updates** each was compiled whole: every object the same, the two
  folders with counts too; the memory cards as they were all along.
- **A whole compile takes 7% longer,** 772 s against 723, the translating in both.
  (Before the last of the code was settled the same rehearsal gave 765 and 770 s
  where this one gives 772 and 782, and 1,233 objects written by the first update,
  `asm.h` being no part of what the IOP's objects were made with then.)

### What a session's own compile takes

On copies of Jak and Daxter's folder, three times each, alone on the computer,
before the taking over was taken out (which none of these goes through):

| A session that | 0.6 | ADR 0072 | Now |
|---|---:|---:|---:|
| ran functions no session ran before, and met no new code | 21.8 to 21.9 s | 0.9 s | 1.1 s |
| met a new block of micro code | 23.8 to 23.9 s | 23.4 to 25.2 s | 3.2 to 3.3 s |
| met a new block of IOP code | 25.5 to 25.6 s | 25.5 to 25.8 s | 3.8 to 3.9 s |
| met new code of the game's outside its executable | 50.3 to 50.5 s | not timed | 52.4 to 53.0 s |

The last has the executable translated (21 s) and all 17 files of the code outside
it compiled: a block more there moves the others from file to file.

### The tests

On the final code, at below-normal priority on Windows and on half the processors
inside WSL.

| | The tools' unit tests | The module tree | The development tree |
|---|---|---|---|
| Windows | 4 passed | 1,275 passed, 11 disabled | 1,285 passed |
| Linux (WSL 2, Ubuntu 22.04) | 4 passed | 1,274 passed, 11 disabled | 1,285 passed |

None failed and none was skipped. The eleven disabled are the ones a module tree
has had disabled before.

The runtime takes `asm.h` too, and is what it was: of the 14,024,704 bytes of its
code 69,255 differ from those of `8404727`'s, as 69,175 do between two builds of one
source. It was not timed.

### The maintainer's answers (2026-12-02)

"1. Yes 2. Now 3. Yes" (ADR 0073): committed and pushed as `dd09308`; their game
folders given these programs; the trial copies deleted. The fourth question, what
comes next, was not answered.

Their eight game folders on Windows, by `update-games.ps1` with every part, from
08:15:08 to 08:29:10 (`build\measure\update-games-73.log`): the PS2Native folder
made from `dd09308` with nothing differing, its toolchain one file more
(`ps2n/asm.h`); each folder brought up to date (the wizard 2.6 to 4.5 s), and its
whole game compiled once, as the rehearsal on copies had it:

| | Files | Compiled | In the rehearsal |
|---|---:|---:|---:|
| 007 - Agent Under Fire | 470 | 313 s | 308 s |
| Agent Under Fire | 221 | 94 s | 97 s |
| Gran Turismo 3 | 128 | 25 s | 26 s |
| Killzone | 138 | 118 s | 119 s |
| Primal | 128 | 72 s | 72 s |
| Resident Evil – Code: Veronica X | 77 | 41 s | 42 s |
| Secret Agent Clank | 77 | 56 s | 56 s |
| SSX Tricky | 128 | 61 s | 62 s |
| **All** | **1,367** | **780 s** | **782 s** |

- **Checked:** the start of a session of each of the six that have one, run again,
  is the session at 18 of 18 fingerprints; the wizard asked again changed nothing;
  the memory cards and sessions are as they were. Primal's and SSX Tricky's, the
  two that have counts, count their play once more after their next session of 3
  minutes, as both were waiting to before.
- **The programs are the commit's:** the sources the planted faults were taken out
  of had been written back from copies set aside before, and those are the
  committed files, byte for byte; the build had nothing left to do.
- **Inside WSL** the clone moved to `dd09308` and the PS2Native folder made again.
  It has no game.
- **Deleted:** what ADR 0073 lists, 12.1 GB on Windows and 3.0 GB inside WSL.
  Every session, memory card and count in them was found elsewhere, byte for byte,
  but Jak and Daxter's counts inside WSL, which the trial had made by running a
  session that is kept. The WSL copy's four logs are in `build\wsl\measure-73-logs`.

## After a session, only what it met compiled (ADR 0074)

The maintainer's words, on 2026-12-02: "Ok fix the 50s compile after a session".

### Where a session's own compile went (2026-12-02)

On the copies of Jak and Daxter's, Gran Turismo 3's and Killzone's folders kept in
`build\measure\kit75` (their captures of 2026-11-21, 2026-11-30 and 2026-11-15),
with the recompiler of `dd09308`, alone on the computer (`build\measure\parts74-1.ps1`
to `parts74-3.ps1`):

| | The executable | The code outside it | Translated in |
|---|---:|---:|---:|
| Jak and Daxter | 46,694 instructions | 423,223, in 8,258 pieces of memory | 19.9 s |
| Gran Turismo 3 | 39,647 | 158,869, in 5,186 pieces | 4.6 s |
| Killzone | 1,003,452 | 24, in 2 pieces | 9.2 s |

- **The executable alone** took 0.7 s of Jak and Daxter's 19.9 and 0.5 of Gran
  Turismo 3's 4.6. Of the rest, following the code took 3.7 s and writing its C++
  14.8 (Jak and Daxter): three times as long an instruction as Killzone's
  executable, since every word read was looked for among the image's pieces one by
  one (`ElfFile::segmentFor`), and every address among its ranges.
- **A file of Jak and Daxter's outside code,** one of its sixteen (26,000
  instructions, 4.5 MB of C++), took 12.6 s to compile alone on the computer (the
  front half 2.0 s, the back half 10.6); one of Gran Turismo 3's sixteen (10,000
  instructions) 4.6 s; a file with no function in it 0.3 s. About 0.45 ms an
  instruction, and 0.3 s a file.
- **What one piece of code more changed:** the middle piece of the captures in main
  memory above 0x00200000 taken out, the code translated, the piece put back and
  the code translated again in the same folder, as a session's own compile does.
  Of Jak and Daxter's 18 files of outside code 10 came out otherwise, of Gran
  Turismo 3's 19 11, of Killzone's 18 4: the files from the piece's place on, since
  each block's place in what the runtime says of blocks was a number counted over
  the whole image, and from there the functions were shared out among the sixteen
  anew.

### What was built

- **An address looked up by halves** in an image made of pieces (`core/src/elf.cpp`,
  `ElfFile::segmentFor` and `isCode`; `Program::rangeOf`): Jak and Daxter's outside
  code followed in 0.16 s where 3.74, its C++ written in 3.7 s where 14.8. What the
  recompiler writes is the same, byte for byte, for all three games' copies (84, 85
  and 84 files).
- **The functions written on every core** (`codegen.cpp`, `forEachAtOnce`), each
  with what it would have been given one after another, put together in the same
  order.
- **Each file of a game's code holds what the runtime says of its own functions'
  blocks** (`FunctionInfo::blocks`; `runtime/include/ps2n/recomp.h`,
  `runtime/ee_provider.cpp`): `PS2N_BLOCK_START(blocks_part017[3], 0x00123456u)`,
  and the runtime asked by the leader's address. Each file declares the functions
  its code names; no header is shared. The module version is 8.
- **The code outside an executable in a file for each 64 KB of addresses** in which
  one of its functions begins (`ps2n-recomp compile --outside-apart`, which the
  wizard and `make-game.ps1` pass), in `work\generated\game_outside\`, beside the
  file of its tables; in one file below 10,000 instructions. The recompiler takes
  away what an earlier one wrote and it does not.

On the copies, with this step's recompiler, the same piece taken out and put back
again (`parts74-3.ps1`): Jak and Daxter's code translated in 1.6 s and 1.7 s, two
files of 139 written otherwise (the tables and the file of the piece's 64 KB, of 74
files of outside code); Gran Turismo 3's in 0.5 and 0.6 s, two of 94 (of 29);
Killzone's in 1.4 and 1.9 s, one of 66 (its outside code is one file now, where it
was 18).

### What a session's own compile takes (2026-12-02)

On copies of the same three folders (`parts74-5.ps1`), each twice: one brought up to
date by `dd09308`'s wizard (a copy of the PS2Native folder `build\kit`, its games
left out: `build\measure\kit74-old`), one by this step's (`build\measure\kit74`, made
from the module tree), each compiled whole first. (That copy took `build\kit`'s
`patches\patches.zip` along, PCSX2's archive of patches, which is never copied; it
was deleted at once.) For each kind of new code, three
times: a piece taken out of the folder's captures and the folder compiled without it,
then a session holding the piece and the compile after it timed, as
`ps2n-remake --before-play` runs it; every time the captures were whole again after
it. Alone on the computer, the copies with their counts.

| Copy | The session met | `dd09308` | This step |
|---|---|---:|---:|
| Jak and Daxter | code outside the executable | 51.6 to 52.0 s, 17 files | 9.2 s, 2 files |
| Jak and Daxter | an entry inside the executable, one its analysis finds itself | 22.4 to 22.6 s, none | 4.0 to 4.1 s, none |
| Gran Turismo 3 | code outside the executable | 22.9 s, 17 files | 7.5 to 7.6 s, 2 files |
| Killzone | code outside the executable | 11.1 s, 4 of 17 files | 3.1 to 3.3 s, 1 file |
| Killzone | an entry inside its executable | 88.6 to 89.2 s, 65 files | 11.5 to 11.7 s, 2 files |
| all three | a block of micro code | 1.3 to 3.3 s | the same |
| all three | a block of IOP code | 3.4 to 4.4 s | the same |
| all three | functions no session ran before | 0.7 to 1.1 s | the same |

- **The files** are those whose code came to something else (the back half); the
  front half looked at the same number. Killzone's new entry, the middle one of the
  466 inside its executable, had all 64 parts and the tables compiled again: every
  part read the header that gave the size of the image's one table.
- **Where the 9.2 s go** (Jak and Daxter): a second gathering the session, one
  taking the executable from the disc image, two translating, five compiling the
  file of the piece's 64 KB (1.5 MB of C++, 143 functions, with the folder's counts)
  beside the tables, and under a second linking. Killzone's new entry: two
  translating, nine compiling the part of its executable that holds it, a
  sixty-fourth of it.
- **A whole compile,** each copy brought up to date from 0.6's programs: Jak and
  Daxter 58.0 s with `dd09308`'s programs, 41.5 with these (its translating 21 s and
  3); Gran Turismo 3 29.2 and 27.6; Killzone 101.0 and 92.3. Jak and Daxter's copy
  has 185 files now where 128, Gran Turismo 3's 140 where 129, Killzone's 122 where
  138.

### Every object as a whole compile makes it

- **After the fifteen sessions,** each of the three copies of this step compiled
  whole again in the same folder: every object the same, byte for byte but the four
  bytes of its header that say when it was written (Jak and Daxter 185 of 185, Gran
  Turismo 3 140 of 140, Killzone 122 of 122). (The batch's own comparison counted
  those four bytes, and every object came out other; `parts74-5-objects.ps1` leaves
  them out, as ADR 0073's trials did.)
- **Given back to `dd09308`'s programs,** which compiled each of the three folders
  (66, 28 and 100 s; the folder of the outside code untouched), **and brought up to
  date again:** every object the one the whole compile made, the 16 objects the
  committed programs had made of their own outside files left beside them, which no
  link of this step's takes.

### Play

The copies above, each compiled whole by one PS2Native from the same captures and
counts, ran the session a release is timed on (`build\measure\timed.txt`), PCSX2's
VU thread on as `time-games.ps1` has it, ten rounds, each round both, the order
turned round every other round (`parts74-6.ps1`, as ADR 0070's `fpu-70b.ps1`). Every
run was the session at every fingerprint (Jak and Daxter 167 of 167, Gran Turismo 3
173 of 173, Killzone 186 of 186).

| Session | `dd09308` | This step | This step / `dd09308` | The difference |
|---|---:|---:|---:|---:|
| Jak and Daxter | 32.322 s | 32.307 s | 0.9995 | −0.016 s, standard error 0.125 |
| Gran Turismo 3 | 18.699 s | 18.790 s | 1.0049 | +0.092 s, standard error 0.058 |
| Killzone | 30.955 s | 30.977 s | 1.0007 | +0.023 s, standard error 0.056 |

Gran Turismo 3's 1.6 standard errors, on the game whose code is laid out most
otherwise, were timed again the next morning, twenty rounds more: 18.967 s and
18.936 s, the difference −0.031 s, standard error 0.102. The thirty rounds together:
18.878 s and 18.887 s, the difference +0.009 s, standard error 0.071 (0.05%). No
difference shows in any of the three.

The counts of play, made with 0.6's code, fit this step's as they fit `dd09308`'s:
one of Killzone's parts compiled with them, their warning of counts that do not fit
turned on, gave none on either side (283 functions), and the object came out as the
folder's own and 8 KB smaller than without them (`parts74-9.ps1`). Of the calls that
now look a leader up by its address, Gran Turismo 3's replay made 30,496, one for each
block formed; the 44 million other times a block began asked nothing new.

### The eight folders, on copies (2026-12-03)

Copies of the maintainer's eight game folders (`build\measure\kit74\games`, their own
only read), brought up to date from `dd09308`'s programs to these by
`update-games.ps1` with the parts `saves,update,remake,check,again` and the PS2Native
folder `build\measure\kit74` (`parts74-7.ps1`), from 05:19:03 to 05:32:33: each
compiled its whole game once, as the update that brings this step does.

| | Compiled | The maintainer's folders on 2026-12-02 (`dd09308`) |
|---|---:|---:|
| 007 - Agent Under Fire | 304 s | 313 s |
| Agent Under Fire | 92 s | 94 s |
| Gran Turismo 3 | 20 s | 25 s |
| Killzone | 113 s | 118 s |
| Primal | 66 s | 72 s |
| Resident Evil – Code: Veronica X | 38 s | 41 s |
| Secret Agent Clank | 55 s | 56 s |
| SSX Tricky | 57 s | 61 s |
| **All** | **745 s** | **780 s** |

- **Checked:** the start of a session of each of the six that have one, run again, is
  the session at 18 of 18 fingerprints; the wizard asked again changed nothing; the
  memory cards and sessions are as they were. Primal's and SSX Tricky's, the two that
  have counts, count their play once more after their next session of 3 minutes.
- **`make-game.ps1`** of that PS2Native folder made Gran Turismo 3 from the copy's
  captures in 17 s (`parts74-10.ps1`), the 27 files of its outside code compiled from
  their folder, and the first 900 frames of its timed session run with its programs
  are the session at 18 of 18 fingerprints.

### The tests (2026-12-02 and 2026-12-03)

On the final code, at below-normal priority on Windows and on half the processors
inside WSL (`parts74-4.ps1`, `parts74-8.ps1`; the development tree on Windows built
and tested again after a comment of `recomp.h` was wrapped):

| | The tools' unit tests | The module tree | The development tree |
|---|---|---|---|
| Windows | 4 passed | 1,275 passed, 11 disabled | 1,285 passed |
| Linux (WSL 2, Ubuntu 22.04) | 4 passed | 1,274 passed, 11 disabled | 1,285 passed |

None failed and none was skipped. The eleven disabled are the ones a module tree has
had disabled before. The trees' tests do not split the code outside an executable
(the development build has it in one file): Linux's recompiler, given Gran Turismo
3's copy with `--outside-apart`, wrote the same 94 files as Windows', byte for byte,
in 0.54 s. A session's own compile was not timed inside WSL.

### The maintainer's answers (2026-12-03)

"1. Commit and push 2. Yes 3. Yes" (ADR 0074): committed and pushed as `a64e89a`, with
the records of ADR 0073's answers; their game folders given these programs; the trial
copies deleted. The fourth question, what comes next, was not answered.

Their eight game folders on Windows, by `update-games.ps1` with every part, from
10:08:28 to 10:23:14 (`build\measure\update-games-74.log`): the PS2Native folder made
from `a64e89a` with nothing differing, the build having nothing to do; each folder
brought up to date (the wizard 3.0 to 4.2 s), and its game's code compiled once:

| | Files | Came to other code | Compiled | In the rehearsal |
|---|---:|---:|---:|---:|
| 007 - Agent Under Fire | 454 | 412 | 321 s | 304 s |
| Agent Under Fire | 205 | 163 | 91 s | 92 s |
| Gran Turismo 3 | 139 | 99 | 19 s | 20 s |
| Killzone | 122 | 88 | 117 s | 113 s |
| Primal | 112 | 78 | 66 s | 66 s |
| Resident Evil – Code: Veronica X | 77 | 75 | 41 s | 38 s |
| Secret Agent Clank | 77 | 63 | 55 s | 55 s |
| SSX Tricky | 112 | 78 | 58 s | 57 s |
| **All** | **1,298** | **1,056** | **768 s** | **745 s** |

- **The rehearsal compiled every file:** its copies, in another folder, had all 1,298
  come to other code. In their own folders 242 came to what they came to before and
  were left as they were. 007 - Agent Under Fire took 17 s more than its copy; WSL was
  started for a listing while it compiled.
- **Checked:** the start of a session of each of the six that have one, run again, is
  the session at 18 of 18 fingerprints; the wizard asked again changed nothing; the
  memory cards and sessions are as they were. Primal's and SSX Tricky's, the two that
  have counts, count their play once more after their next session of 3 minutes
  (SSX Tricky's was waiting to already).
- **Left in six folders:** the objects of the sixteen files the code outside the
  executable was in until now, with their notes (192 files, 15.7 MB, 15.5 of it Gran
  Turismo 3's). No link takes them: the recompiler takes away the C++ it no longer
  writes, and nothing takes away its objects.
- **Inside WSL** the clone moved to `a64e89a` and the PS2Native folder made again; the
  build had nothing to do. It has no game. The clone had this step's files as a tree
  sync had left them, four of them older than the commit's: a tree sync of the tree
  with nothing changed wrote those four, and the commit's sync then found the clone to
  be the commit's.
- **Deleted:** what ADR 0074 lists, 12.8 GB on Windows (426.2 GB free before, 439.1
  after) and 37 MB inside WSL. The 282 sessions, memory cards and counts in them were
  all found elsewhere, byte for byte, and no list named them
  (`build\measure\parts74-11.ps1`). The WSL output's log and lists are in
  `build\wsl\parts74-logs`.

## Speed again: no compiled game slower than stock PCSX2 (ADR 0075)

At the maintainer's words of 2026-12-03 ("I wanted to work on gameplay speed,
because a compiled game can never be slower than an interpreted game (PCSX2).
Let's optimize and improve."): measured first, then the costs the measurement
shows, largest first, each kept only if it gains
([ADR 0075](adr/0075-speed-again-no-compiled-game-slower-than-stock-pcsx2-measured-first.md)).

### What was read first (2026-12-03)

Before anything was proposed, read and not run: the logs' speed steps, the
generated code's contract and the runtime, and the reports the runs of 0.6's
timing left (`build\measure\logs\t-*-R06b-*.log`).

- **Where time had last been looked for.** The newest profile of each game: Gran
  Turismo 3 with the VU thread on, 2026-11-22 ("Where Gran Turismo 3's time goes
  with the thread"); Jak and Daxter as 0.2 had it, VU1 on the main thread; Agent
  Under Fire and Killzone on 2026-11-21, before the runtime had its profile. All
  four older than PCSX2 v2.9.198, ADR 0057, ADR 0069 and ADR 0074.
- **What the standing owes to how the runtime is built.** "The runtime itself"
  above timed stock PCSX2 and the compiled games on runtimes built the same
  way, link-time optimized and without a profile: 54.98 s and 58.17 s (Jak and
  Daxter), 20.78 and 22.09 (Gran Turismo 3), 26.61 and 28.92 (Agent Under
  Fire), 43.81 and 46.06 (Killzone), the compiled game 1.05 to 1.09 times the
  time of PCSX2's own recompilers. The profile of play then took 4.3 to 6.2%
  off the compiled games' time, and stock PCSX2 is timed without one. That was
  with VU1 on the main thread, where PS2Native's micro code was the faster of
  the two; with the VU thread on it has not been measured.
- **What a session does,** by the compiled runs' own reports:

  | | Frames | Event tests | The IOP's stretches | of them in its idle loop | The IOP's blocks | System calls | Dispatcher entries | Blocks compared with memory at their start | VU0's runs | VU1's runs |
  |---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
  | Gran Turismo 3 | 8,678 | 92.1 M | 70.9 M | 47.8 M | 293 M | 5.59 M | 28.6 M | 44.1 M | 0.5 M | 2.2 M |
  | Jak and Daxter | 8,357 | 81.2 M | 51.7 M | 26.5 M | 324 M | 0.62 M | 6.3 M | 39.6 M | 113.4 M | 27.2 M |
  | Agent Under Fire | 9,000 | 57.1 M | 50.1 M | 45.6 M | 203 M | 1.68 M | 7.1 M | 2.3 M | 0 | 10.5 M |
  | Killzone | 9,300 | 91.6 M | 70.5 M | 56.5 M | 507 M | 1.23 M | 5.3 M | 22.8 M | 28.8 M | 2.9 M |

  An event test every 500 to 900 EE cycles, nearly each giving the IOP a
  stretch, most of them to its idle loop: PCSX2's schedule, the same on both
  sides, to the event test.
- **A system call unwinds compiled code.** `syscallInstruction` raises the
  exception and gives the kernel's entry back; every compiled frame returns it,
  the dispatcher enters the kernel's compiled handler, and after `ERET` enters
  the game's function again at the instruction after the call. The frames
  above it are gone, so each function the game then returns into is entered
  through the dispatcher too: 28.6 million entries for Gran Turismo 3's 5.59
  million calls (semaphores, 3.7 million of them; `SifGetReg`, 1.1 million).
  The profile of 2026-11-22 had "system instructions carried out by the
  runtime, and the provider's loop" at 0.6 s of its 19.1 s, against stock
  PCSX2's 0.1.
- **A block of a page that is not write-protected** compares its words with
  memory every time it begins, as PCSX2's code for it does. PCSX2's code
  compares in line, a word an instruction. Compiled code calls `askAbout`, a
  function of its own that is kept out of line and marked cold
  (`ps2n/recomp.h`), which a folder's counts cannot make hot.
- **Which thread a run waits for** no report said. PCSX2 holds the game back
  at each vertical blank while its GS thread has two frames waiting
  (`MTGS::PostVsyncStart`); a session run again without a frame limiter is
  drawn at several hundred frames a second.
- **Tried before and taken out,** and so not tried again in the same form:
  the game log's "Tried and taken out again" (memory without the address
  table; memory through PCSX2's fast-memory area, each access carrying its
  long way whole, the executable a quarter larger; a label holding what any
  way into it holds; registers kept changed across the end of a block; the
  FPU's settings read once a function); above, 16-byte stores, the IOP's block
  exit, accesses to devices asking only where they may fault, a sampled
  profile, `-march=native` (3.3 times the time, not looked into), the default
  mode's FPU clamping.

### The changes thought of, read against the code before any was built (2026-12-03)

Each of the changes the reading suggested was read against the runtime's and
the generator's code a second time, with nothing built, to find what would
break it or make it not worth building. What that left:

- **System calls carried out from where they are made:** sound. After
  `PS2N_SYSCALL` a function holds no register and the instruction after the
  call begins a block, so a return of that address is right however it comes
  about. The kernel's entry ends in a jump through a register to the start of
  its handler for system calls, one compiled function whose ways out end in
  `ERET` (`fn_80000280` of the BIOS's kernel image), so one call of the entry
  comes back whole. It comes back elsewhere where the thread changes or where
  the event test `ERET` forces takes an interrupt, and then goes the old way.
  Frames that must be left are asked about again after the handler
  (`MustUnwind`): an executable put in use inside it keeps its tables. Not to
  be grown into a loop that runs until the address comes back, which would
  run other threads under frames that stay. Not for an interrupt taken at an
  event test: generated code keeps its registers' locals across an event test
  that comes back where it expected, and the kernel's entry overwrites `$k0`
  at once, so every block end would need a list of what to take again, for
  0.3 to 0.5 million interrupts a session. Expected of it: 0.2 to 0.3 s of
  Gran Turismo 3's 19 s, under 0.1 s of Agent Under Fire's and Killzone's.
- **The comparison of a block's words with memory:** as one call, no longer
  kept out of line nor marked cold, so that a folder's counts put it in line
  where it is hot. Two calls at a label (one to compare, one to ask) is a
  form built before: the host grew 15 MB with it, 2.5 MB with one
  (docs/game-log.md, "G18"). The pages the kernel keeps a thread's registers
  in (`00081000`, `80001000`) are never write-protected by PCSX2
  (`contains_thread_stack`), so the blocks of the EE's idle thread, at
  `00081FC0`, compare themselves every turn of its loop: Gran Turismo 3's 44
  million compared blocks, from 250 blocks formed in such pages, may be
  mostly that loop. Not confirmed.
- **Memory through PCSX2's fast-memory area, its long way one shared call:**
  not tried. PCSX2's fast memory is a setting the wizard lets a user switch
  off (ADR 0069), and then nothing is mapped there and every access would
  fault; and what keeps an access that faulted once from faulting again is a
  test at each access, which costs what the look at the address table costs.
  The most it gave in 2026-11 was 975 samples of 60,445.
- **The IOP's stretch:** what PS2Native's provider does around it PCSX2's
  recompiler does too (it saves the same registers on Windows). One thing
  left: where the IOP is at its idle loop, the stretch carried out without
  calling the loop's block (about 3 ns of each, 26 to 57 million a session).
- **VU0's programs called from the game's code:** PCSX2's layers between the
  instruction and the provider are already one function in a link-time
  optimized runtime. PS2Native's share has counters and stores that need not
  be made at every call (1 to 1.5 ns of each of Jak and Daxter's 113
  million).
- **The lines of a block's start and end:** nothing found to take out. Where a
  block ends is history, and the registers put back later gained nothing
  before.

### What measures, in the tree (2026-12-03)

- **The three threads' processor time in a run's report** (`host/main.cpp`):
  with `-mark`, beside the wall-clock time at the first frame, at each frame
  marked and at the last, the processor time the CPU thread, PCSX2's VU thread
  and the GS thread had used by then, from the handles and the counts PCSX2's
  core keeps of them for its own figures. A first look, Agent Under Fire's
  first 400 frames under stock PCSX2's recompilers: 0.934 s passed between
  frame 1 and frame 400, the CPU thread used 0.929 s of them, the GS thread
  0.032 s.
- **`scripts\windows\time-turns.ps1`:** any number of sides in turns on the
  timed sessions, each a configuration, a runtime and optionally another copy
  of the folder or PCSX2's own IOP or VU recompiler in a provider's place; for
  every two sides the difference round by round with its standard error; the
  parts of a session between marks; each run's processor time by thread. What
  `build\measure`'s scratch scripts of ADR 0070 and ADR 0071 did for two sides.
- **Line tables in a folder's own compile, for measurements only:** with
  `PS2N_LINE_TABLES` in the environment (`wizard/platform.h`), so that the
  profile names the functions and lines of modules compiled with the folder's
  own counts.

### The baseline: three sides in turns (2026-12-03)

`build\measure\speed-75a.ps1`, on the hidden desktop, alone on the computer,
from 20:42 on.

- **The tree:** `a64e89a` with what measures (above), nothing else changed.
- **The release tree** built from it by `release.ps1 -Rehearsal` (0.6's profile
  of play put aside first as `build\pgo\runtime-windows-0.6.profdata`): the
  tree built and its seven training folders brought up to date and compiled
  (429 s in all); the
  runtime's profile made again from the seven training runs (485 s); built
  with it and link-time optimization; every test in it, 1,275 passed and 11
  disabled as before, none failed or skipped. The development tree: 1,285
  passed, none failed or skipped. The tools' unit tests: 4.
- **The four measurement copies** (`build\measure\kit75\games\*-asis`) have
  that tree's programs, and counted how their game is played anew, each on its
  own session (138 s, 99 s, 261 s and 286 s).
- **Stock PCSX2's tree** built again as its releases are (186 s): it has the
  report's new line too.
- **The baseline's runtime** put aside in `build\measure\runtimes\base75`, with
  its profile of play.

Three sides, each game's timed session, ten rounds, the order turned by one
every round (`time-turns.ps1`, mark `S75a`), all with VU1 on PCSX2's VU
thread: stock PCSX2 v2.9.198 built as its releases are; PCSX2's own
recompilers on the release tree's runtime (`-Config stock-jit` there: the same
core as the compiled game's, built with link-time optimization and the profile
of play, with PS2Native's two changes to PCSX2's code); and the compiled game
on that runtime. Means, in seconds, from the first frame to the last:

| | Stock PCSX2 | PCSX2's recompilers on the release's runtime | The compiled game | Compiled, times stock PCSX2's time | PCSX2's recompilers on the release's runtime, times stock's | Compiled, times PCSX2's recompilers' on the same runtime |
|---|---:|---:|---:|---:|---:|---:|
| Jak and Daxter | 33.22 | 32.73 | 31.25 | 0.941 | 0.985 | 0.955 |
| Gran Turismo 3 | 17.85 | 16.83 | 17.98 | 1.007 | 0.943 | 1.068 |
| Agent Under Fire | 26.36 | 23.64 | 25.25 | 0.958 | 0.897 | 1.068 |
| Killzone | 32.18 | 31.18 | 29.87 | 0.928 | 0.969 | 0.958 |

(The differences round by round, with their standard errors: compiled against
stock −5.92% (0.37), +0.68% (0.18), −4.22% (0.12), −7.17% (0.22); PCSX2's
recompilers on the release's runtime against stock −1.47% (0.29), −5.72%
(0.23), −10.32% (0.12), −3.09% (0.23); compiled against those −4.52% (0.23),
+6.80% (0.31), +6.81% (0.23), −4.21% (0.08). Every run of Jak and Daxter, Gran
Turismo 3 and Killzone was its session at every fingerprint; none of Agent
Under Fire's was, on any side, as before with the thread on.)

The processor time each thread used from the first frame to the last, means
in seconds, the CPU thread, PCSX2's VU thread and the GS thread:

| | Stock PCSX2 | PCSX2's recompilers on the release's runtime | The compiled game |
|---|---|---|---|
| Jak and Daxter (nothing drawn) | 32.85, 28.83, 22.02 | 31.04, 30.07, 19.15 | 30.92, 25.73, 18.23 |
| Gran Turismo 3 | 16.49, 3.48, 6.30 | 15.52, 3.50, 5.94 | 16.68, 3.18, 5.95 |
| Agent Under Fire | 23.21, 6.00, 15.33 | 22.00, 5.77, 12.71 | 24.45, 5.43, 12.78 |
| Killzone | 31.34, 13.36, 14.96 | 30.28, 13.49, 13.79 | 29.10, 9.97, 13.34 |

- **Against stock PCSX2** three games take 4 to 7% less time and Gran Turismo 3
  0.7% more (3.8 standard errors). 0.6 had 0.97, 1.02, 0.97 and 0.94 with its
  own runtime and profile: the code has not changed what a run does since, and
  two builds of a runtime differ by this much (ADR 0075).
- **On one and the same runtime the compiled game takes 6.8% more than PCSX2's
  own recompilers in Gran Turismo 3 and in Agent Under Fire,** and 4.5% and
  4.2% less in Jak and Daxter and Killzone. What the standing of those two
  games owes to the compiled code is less than nothing: it is the profile of
  play the runtime is built with, which takes 5.7% and 10.3% off PCSX2's own
  recompilers' time there (1.5% and 3.1% in the other two).
- **The difference is the CPU thread's work.** The compiled game's CPU thread
  uses 1.16 s more than PCSX2's recompilers' in Gran Turismo 3 (16.68 against
  15.52) and 2.45 s more in Agent Under Fire (24.45 against 22.00); the runs
  take 1.15 s and 1.61 s more. In Jak and Daxter it uses the same (30.92,
  31.04), and in Killzone 1.18 s less (29.10, 30.28: Killzone's loops that
  wait are not run, 212 million times round a session).
- **Where the compiled game leads, it is the VU thread.** PS2Native's micro
  code takes 25.7 s of the VU thread where PCSX2's VU recompiler takes 30.1 s
  in Jak and Daxter, and 10.0 s where 13.5 s in Killzone. Under PCSX2's
  recompilers Jak and Daxter's run waits for that thread: it is busy 30.1 s of
  32.7 s, and the CPU thread 31.0 s.
- **No run waits for the GS thread:** it is busy a third to two thirds of each
  run's time (Jak and Daxter's 18 to 22 s are with nothing drawn: what the GS
  thread does with the game's packets before any renderer).
- **By the parts of a session** (the time between marks a thousand frames
  apart, means): Agent Under Fire's compiled game is behind stock PCSX2 itself
  through its first 4,000 frames (2.96, 2.95, 2.40 and 1.99 s against 2.64,
  2.72, 2.17 and 1.84: its start, films and menus) and ahead from there on;
  Gran Turismo 3's is level with PCSX2's recompilers on the same runtime for
  3,000 frames and 6 to 10% behind them from there to the end (3.75 s against
  3.39, 3.15 against 2.92, 2.31 against 2.17, 3.75 against 3.57); Killzone's
  gains all of its lead from frame 6,000 on (3.22 s against 3.80, 4.91 against
  5.46, 4.74 against 5.14).

### The compiled game with one of PCSX2's recompilers in a provider's place (2026-12-03)

Six rounds in turns (mark `S75am`), the VU thread on: the compiled game as it
is; with PCSX2's IOP recompiler in the place of PS2Native's IOP provider; and
with PCSX2's VU recompiler in the place of PS2Native's VU provider, for both
units. The EE's code is the compiled game's in all three. Means in seconds,
the CPU thread's processor time in brackets, and the difference to the
compiled game round by round with its standard error:

| | The compiled game | With PCSX2's IOP recompiler | With PCSX2's VU recompiler |
|---|---|---|---|
| Jak and Daxter | 31.21 (30.92) | 30.26 (29.99), −3.04% (0.63) | 34.29 (33.63), +9.87% (0.69) |
| Gran Turismo 3 | 17.96 (16.68) | 17.72 (16.42), −1.36% (0.31) | 18.21 (16.89), +1.39% (0.67) |
| Agent Under Fire | 25.30 (24.48) | 25.19 (24.37), −0.40% (0.47) | 25.23 (24.20), −0.26% (0.40) |
| Killzone | 30.04 (29.29) | 29.66 (28.90), −1.24% (0.66) | 31.22 (30.28), +3.94% (0.52) |

- **PS2Native's IOP provider costs the CPU thread more than PCSX2's IOP
  recompiler in every game:** 0.93 s in Jak and Daxter, 0.26 s in Gran Turismo
  3, 0.39 s in Killzone, 0.11 s in Agent Under Fire (there within the spread).
- **PS2Native's VU provider costs it less** where the game's code calls VU0's
  micro programs: 2.71 s in Jak and Daxter (113 million calls), 0.99 s in
  Killzone (29 million), 0.21 s in Gran Turismo 3. In Agent Under Fire, which
  calls none, it costs 0.28 s more (VU1's 10.5 million runs handed to the VU
  thread). On the VU thread PS2Native's micro code takes 25.7 s where the VU
  recompiler takes 30.5 s in Jak and Daxter, 10.0 s where 13.5 s in Killzone.
- **What is left is the EE's side:** the compiled code of the game with the
  runtime's event test, dispatcher and device accesses, against PCSX2's EE
  recompiler. The CPU thread's difference to PCSX2's recompilers on the same
  runtime (the table of three sides: −0.12 s, +1.16 s, +2.45 s, −1.18 s) less
  the IOP's and the VU's share above: **+1.66 s in Jak and Daxter, +1.11 s in
  Gran Turismo 3, +2.06 s in Agent Under Fire, −0.58 s in Killzone.** (A
  subtraction of means of two timings: good to a few tenths of a second.)

### Where the CPU thread's time goes, part by part (2026-12-03)

One profiled run of each game on each side, the VU thread on
(`build\measure\profiles-75a`): where the CPU thread was, about 650 times a
second. The sixty places with most of the samples, summed by part of a run
(the sums are of this session's own script, which sorts the places by name);
seconds, the compiled game first, PCSX2's own recompilers on the same runtime
second. One run a side: good to a few tenths of a second, and its seconds are
the profiled run's, a little more than a timed one's.

| Part of a run | Jak and Daxter | Gran Turismo 3 | Agent Under Fire | Killzone |
|---|---|---|---|---|
| The EE's code: the compiled game's and the BIOS's; the host code of PCSX2's EE recompiler | 8.63, 6.92 | 4.46, 4.04 | 12.25, 10.52 | 15.13, 15.06 |
| Recompiling at run time (PCSX2's recompilers only) | –, 0.22 | –, 0.08 | –, 0.07 | –, 0.22 |
| The event test | 2.89, 2.57 | 1.65, 1.51 | 1.31, 1.10 | 1.99, 1.65 |
| `BaseVUmicroCPU::ExecuteBlock`: VU0's turn at each event test and at each start of a micro program (a function of its own under PCSX2's recompilers only) | –, 1.66 | –, 0.32 | –, 0.24 | –, 0.43 |
| VU0's micro programs and the COP2 instructions that go to the runtime | 3.66, 5.45 | 0.03, 0.02 | –, – | 0.94, 1.83 |
| System instructions and the dispatcher | 0.41, – | 0.61, 0.04 | 0.18, 0.02 | 0.33, – |
| The IOP: its code, its memory and its events | 3.93, 3.09 | 2.91, 2.66 | 2.41, 2.04 | 4.64, 4.18 |
| The EE's accesses to devices | 0.58, 0.23 | 0.68, 0.34 | 1.54, 0.79 | 0.37, 0.13 |
| Sound | 2.34, 2.41 | 2.53, 2.55 | 3.29, 3.35 | 3.34, 3.28 |
| Films (the IPU) | –, – | 2.07, 2.17 | 0.72, 0.75 | 1.53, 1.69 |
| The VIF, the GIF, and what is handed to the VU and GS threads | 7.12, 7.16 | 1.32, 1.24 | 3.30, 2.87 | 1.12, 1.07 |
| Windows: waiting for the other threads and waking them | 0.11, 1.11 | 1.30, 1.31 | 0.61, 1.34 | 0.64, 0.65 |
| Windows and the C library, the rest | 2.28, 2.13 | 0.86, 0.91 | 1.04, 0.99 | 1.45, 1.80 |
| Other places, and those not among the sixty | 0.34, 0.45 | 0.18, 0.23 | 0.17, 0.21 | 0.23, 0.43 |
| All | 32.3, 33.4 | 18.6, 17.4 | 26.8, 24.3 | 31.7, 32.4 |

What the compiled game's CPU thread spends more (+) or less (−) than PCSX2's
recompilers on the same runtime, in seconds, by what is PS2Native's own:

| | Jak and Daxter | Gran Turismo 3 | Agent Under Fire | Killzone |
|---|---:|---:|---:|---:|
| The EE's code (against the recompiler's code and its recompiling) | +1.49 | +0.34 | +1.66 | −0.15 |
| The event test, VU0's turn and micro programs, system instructions and the dispatcher | −2.72 | +0.40 | +0.13 | −0.65 |
| The IOP | +0.84 | +0.25 | +0.37 | +0.46 |
| The EE's accesses to devices | +0.35 | +0.34 | +0.75 | +0.24 |

- **The game's compiled code is the largest part of what is behind** in Jak
  and Daxter and in Agent Under Fire (1.5 and 1.7 s), a third of a second in
  Gran Turismo 3, and level in Killzone. Which of its lines, the profile by
  line says (next).
- **The IOP is behind in every game,** by 0.25 to 0.84 s, as the timing with
  PCSX2's IOP recompiler in its place found (0.11 to 0.93 s).
- **A device access costs the compiled game twice what it costs PCSX2's
  recompiler,** in every game: 0.24 to 0.75 s more. Compiled code goes to the
  runtime, which asks its record of the block about the instruction
  (`memoryFault`) and then calls the core's own function for the access, which
  looks the address up once more before it calls the device's; the recompiler's
  code calls the device's function. Agent Under Fire waits in a loop that reads
  a register of the GS 64 bits wide (`slowRead<u64>`: 1.41 s, against 0.71 s in
  the function PCSX2's recompiler calls), Gran Turismo 3's films read the
  IPU's.
- **The event test and the dispatcher are 0.4 s behind in Gran Turismo 3,**
  0.13 s in Agent Under Fire. In Jak and Daxter and Killzone what VU0's micro
  programs gain covers it several times.
- **Sound, films, the VIF and the GIF take the same on both sides,** as they
  should: they are the core's. (Agent Under Fire's 0.43 s more in the VIF is
  the other side of 0.73 s less waiting.)
- **Under PCSX2's recompilers the CPU thread waits a second longer for the VU
  thread in Jak and Daxter** (1.11 s against 0.11 s), whose micro code is the
  slower there.

**The order of the changes, from this:** system calls in place first (written
before the measurement ended; Gran Turismo 3's 0.6 s of system instructions
and dispatcher); then the device accesses (every game); then the game's code
by line; the IOP; the event test.

### The game's compiled code by generated line (2026-12-03)

`build\measure\speed-75b.ps1`: a second copy of each measurement folder
(`*-lt`), compiled by its own `ps2n-remake` with line tables
(`PS2N_LINE_TABLES`) and with the folder's own counts, then one profiled
round of the timed session, the VU thread on, on the baseline's runtime
(`build\measure\profiles-75b`).

- **The copies are the code that was timed.** The objects of each game module,
  the copy's against the timed folder's, instruction for instruction
  (`llvm-objdump -d` of both): the same in all 161 of Agent Under Fire's and
  all 141 of Jak and Daxter's, in 95 of Gran Turismo 3's 96 and in 77 of
  Killzone's 78. Gran Turismo 3's one (`game_outside_2`, 200 instructions) has
  the same instructions in a section of another name (`.text` where the timed
  one has `.text$unlikely`), Killzone's (`game_outside`) other instructions:
  each has a function with no name outside its file, whose counts are filed
  under the path of the folder that counted, so that the copy compiled it
  without them. A module's code is therefore placed a little differently, byte
  for byte the same size.
- **The profiler did not find the modules' line tables at first.** The system's
  symbol handler looks for a module's `.pdb` where the module was linked, a
  work folder of the game's folder that is gone once the modules are in place,
  and beside the host's start folder. The runs were made again with
  `_NT_SYMBOL_PATH` on the folder; `host/profile.cpp` now puts the folder of
  each module of compiled code on the handler's path itself.
- **A line that calls a compiled function carries the callee's own time where
  the compiler put the callee into the caller:** the line tables say where a
  call is, not what was inlined at it. "Calls, jumps, returns, the entry
  switch" is 34% of Jak and Daxter's compiled code and 48% of Gran Turismo 3's
  by this profile, and most of that is the callees' bodies: in Gran Turismo 3
  the samples of one line (`PS2N_CALL(fn_00262F40, ...)`, the film decoder's
  macroblock loop) lie at a hundred different places of a function of 95 KB.
  The profile cannot part them yet.

What it shows of each game (samples of the profiled run; a second is about
660):

- **Agent Under Fire spends a fifth of its run in one loop that waits.**
  `fn_0012A004` of `ACTION.UK`, 3,484 of 17,409 samples (5.3 s of 26.3 s): at
  0012A030, `beqz $v1` out, `lw $v0, 0($a0)`, `bnezl $v0` back with `addiu
  $v1, $v1, -1` in its delay slot. It reads a word of the scratchpad
  (70003F00) until an interrupt handler clears it, counting down from five
  million meanwhile: two blocks a time round, six cycles. Nothing in it
  changes but the count. PCSX2's recompiler runs every time round too (its
  wait loops are the ones that write no register they read).
- **And a twelfth in two loops that read a register of the GS:**
  `fn_0010C858` and `fn_00109410` of `MOVIE.ELF` (486 samples) with the
  runtime's `slowRead<u64>` they call (900): 2.1 s. Each is a loop of one
  block that may reach a fixed point, which it never does: a read of anything
  but plain memory keeps a time round from being one that changed nothing.
- **Killzone spends an eighth of its run in one loop that waits** (`fn_0014FD68`,
  2,478 of 21,036 samples, 3.7 s of 31.7 s): until a flag is set, it reads the
  EE's Count register, adds the time passed to a total in memory and compares
  that with a limit. Every time round changes memory: not a loop whose times
  round can be let pass.
- **Gran Turismo 3's compiled code is the film decoder** (`fn_002623CC` with
  what is inlined into it, 803 of 12,220 samples, and `fn_00263018`, 185), and
  the kernel's interrupt entry (`fn_80003680`, 85). The blocks compared word for
  word with memory at every execution (`askAbout`) take 109 samples (0.17 s):
  the idle thread's loop at 00081FC0 (81) and the kernel's (28).
- **Jak and Daxter's is spread over the game's own functions** (the nine with
  most have 2,500 of 5,700 samples), all of them code the game loads outside
  its executable. `askAbout` for that code takes 200 samples (0.3 s): 39.6
  million blocks a session in pages that are not write-protected.
- **The IOP's compiled code:** the block with most samples in every game is the
  idle loop (`iopb_A8A6B14C...`, 133 samples in Gran Turismo 3, 94 in Jak and
  Daxter), then blocks of a few instructions each with 4 to 30 samples: its
  time is in many small blocks, not in a few.

### The first change, system calls carried out in place: no gain, taken out (2026-12-03 and 2026-12-04)

`syscallInstruction()` called the kernel's compiled entry itself; where the
kernel came back to the instruction after the call, compiled code went on with
its frames whole, instead of every frame returning the kernel's entry to the
dispatcher and each function the program then returned into being entered
through it again. A switch of the host's (`-syscalls-in-place on|off`) timed
both ways in one build, and twelve tests: four of the kernel's programs from
the console's recordings in lockstep with the compiled frames abandoned at every
third and at every seventh time the runtime asked (`-unwind-every`), which
lands inside the kernel's handler and on its way back, and with the switch off.

- **Tests:** the development tree 1,297 passed, none failed or skipped; the
  release tree 1,287 passed, 11 disabled as before; the tools' unit tests 4.
- **What it removed:** Gran Turismo 3's timed session makes 5,585,206 system
  calls. 5,577,000 were carried out in place, 5,173,702 of them came back to the
  instruction after the call, none had to leave their frames. The dispatcher
  was entered 9,367,283 times where it was entered 28,614,290 times.
- **What it gained: nothing that shows.** Gran Turismo 3, ten rounds in turns,
  the same release build both ways, the VU thread on (mark `S75c`): 18.03 s in
  place, 18.04 s without; without against in place +0.07%, standard error 0.17%
  (0.4 standard errors). The CPU thread's processor time 16.72 s and 16.74 s.
  The other three games make a fifth to a tenth as many calls and were not
  timed; the batch was stopped after Gran Turismo 3.
- **Why so little:** the 19 million entries it saved cost a few nanoseconds each
  where the dispatcher's lookup is in the cache; the profile's 0.24 s of
  `ProviderExecute` and `jump` were mostly other entries. The plan's estimate,
  about 2% of Gran Turismo 3, was wrong by an order of magnitude.

It was taken out whole, its tests and the host's switch with it: a change that
adds a way out of compiled code to reason about must pay for itself. (The same
runs counted the loads and stores of compiled code that went to memory that is
not plain: 177,920,788 in Gran Turismo 3's session.)

### The second round: loops that wait, the IOP's idle loop, the devices, the checked blocks (2026-12-04)

Five changes, built, tested and timed together, each with what it was meant to
remove counted or profiled on its own; the module version 9.

1. **Loops a program only waits in** (`FunctionEmitter::waitLoop` in
   `recompiler/src/codegen.cpp`; `PS2N_BLOCK_END_WAIT`,
   `PS2N_BLOCK_END_WAIT_BACK` in `ps2n/recomp.h`; `waitLoopRounds()`). Loops of
   one block that reach a fixed point have been let pass since G10 (the game
   log); a loop of several blocks, or one that counts while it waits, was run
   time round by time round, as PCSX2's recompiler runs it. Agent Under Fire's
   library waits for an interrupt handler to clear a word of the scratchpad,
   counting down from five million, and gives up at zero: a fifth of its run.
   The generator now marks a loop that runs from a leader through branches out
   of it to a branch back, holds only what a loop that reaches a fixed point
   may hold, has at most one register that counts (one `ADDIU` of 1 or -1, read
   by nothing but a branch that goes by whether it is zero) and reads no other
   register before writing it. Once a time round has gone by that loaded plain
   memory only, stored only what memory held, handled no event and began each
   of its blocks at its label, the times round after it are let pass, up to the
   one in which an event comes due at one of its block ends or the count runs
   out: their cycles, block by block as blocks are counted, and the count where
   they leave it (docs/execution-model.md).
2. **A read of the GS's own registers leaves a time round one that changed
   nothing** (`readChangesNothing()`): what it reads changes only at an event or
   by a store of the program's own. Agent Under Fire's film player waits for the
   vertical blank in loops of one block that read the GS's status register.
3. **The IOP's idle loop carried out by the provider itself**
   (`runtime/iop_provider.cpp`, `kIdles`): a jump to itself, or a branch always
   taken, with a nop, where most of the IOP's stretches of time begin and end.
4. **An access to a device goes straight to the core's function** where the
   runtime has done what the instruction's first such access does (`FaultSite`,
   `Settled()` in `runtime/ee_provider.cpp`), without looking at the step again.
5. **A block compared with memory at every execution compares four words at a
   time** (`askAbout()`), where it compared one.

Two programs of PS2Native's own hold the first two to PCSX2's recompiler:
`tests/programs/waitloop.s`, five loops that wait and count (a count tested
first; one that runs out; one tested after it is taken down; one that only goes
up; one that is the whole of the wait), and `tests/programs/gswait.s`, loops
that wait for the vertical blank on the GS's status register, of one block and
of two with a count. Their compiled runs let millions of times round pass
(waitloop 7.4 million; gswait 6.8 million in its loop of one block and 4.2
million in the one that counts) and were the stock run at every sync point, at
PCSX2's six EE cycle rates and at every setting compared, and the interpreted
run at every event test. PCSX2's interpreter prints other cycles for three of
waitloop's loops: with its WaitLoop setting on it brings the cycle count up to
date twice at a taken branch to the target of the taken branch before it, a
cycle more a time round (`tests/programs-known-differences.cmake`). The
generator's unit tests have the loops it marks and seven it must not: 58 in all.

- **Tests:** the development tree 1,367 passed, none failed or skipped (82 of
  them the two programs'); the release tree 1,357 passed, 11 disabled as before;
  the tools' unit tests 4.
- **The measurement copies** brought up to date by the rehearsal and counted
  anew, as for the baseline; the baseline's copies put aside first
  (`kit75\games\*-asis-base75`), to be timed with the baseline's runtime.
- **The first start of the timing lost its stock side:** stock PCSX2's tree
  had been built the day before, and a runtime loads a folder's modules even
  under PCSX2's recompilers; it refused the new ones ("cannot load the module
  of compiled code ... (error 127)"). The batch was stopped, the stock tree
  built again from the working tree (PS2Native's providers in it are not used
  by such a run), and the timing started again; a batch now stops where a
  side gives no time.

What the runs said of the loops (each game's first timed run, mark `S75d2`):

| | Times round of loops that reached a fixed point, not run | Times round of loops the program only waited in, not run | The EE cycles of those |
|---|---:|---:|---:|
| Jak and Daxter | none | none | none |
| Gran Turismo 3 | none | 1.43 million, at 5,541 times | 11 million |
| Agent Under Fire | 657 million (7.0 million in the baseline) | 4,123 million, at 10.2 million times | 24,758 million |
| Killzone | 212 million, as in the baseline | 1.35 million | 6.7 million |

Four sides in turns, ten rounds of each timed session, VU1 on PCSX2's VU thread on
every side (`time-turns.ps1`, mark `S75d2`): stock PCSX2; PCSX2's recompilers on
the new release runtime; the compiled game on it; and the baseline's compiled
game with the baseline's runtime and the baseline's folder copies (`old`). Means
in seconds, the CPU thread's processor time in brackets:

| | Stock PCSX2 | PCSX2's recompilers, new runtime | The compiled game, new | The baseline's compiled game |
|---|---|---|---|---|
| Jak and Daxter | 33.65 (33.09) | 32.92 (31.19) | 31.34 (30.94) | 31.40 (31.00) |
| Gran Turismo 3 | 17.92 (16.56) | 16.86 (15.53) | 17.91 (16.60) | 18.16 (16.80) |
| Agent Under Fire | 26.36 (23.27) | 23.80 (22.13) | 20.45 (17.32) | 25.52 (24.67) |
| Killzone | 32.46 (31.44) | 31.24 (30.26) | 30.23 (29.34) | 30.24 (29.36) |

Round by round, with the standard error of the difference:

- **Against the baseline:** Agent Under Fire 24.8% less time (standard error
  0.23%), Gran Turismo 3 1.4% less (0.22%, 6.2 standard errors); Jak and Daxter
  0.19% less (0.29%) and Killzone 0.05% less (0.20%), neither beyond the spread.
- **Against stock PCSX2:** Jak and Daxter 0.931 of its time, Gran Turismo 3
  1.000 (−0.05%, standard error 0.25%), Agent Under Fire 0.776, Killzone 0.931.
- **Against PCSX2's recompilers on the same runtime:** 0.952, 1.062, 0.859,
  0.968. Agent Under Fire is now well ahead of them; Gran Turismo 3 is still
  6.2% behind.

Agent Under Fire's CPU thread does 7.35 s less (17.32 against 24.67): its loop
that waits while it counts down, a fifth of its run, and its film player's loops
on the GS's status register are let pass. Gran Turismo 3's does 0.20 s less, of
the IOP's idle loop, the devices and the checked blocks together; the profiles
below part them.

### The third round, the IOP's stretch of time without a block's frame: no gain, taken out (2026-12-04)

A block of compiled IOP code keeps no register for its caller (`PS2N_IOP_CC`,
clang's `preserve_none`). The function that calls one, the IOP provider's
`ExecuteBlock()`, which PCSX2's event test calls for every stretch of the IOP's
time (51 to 71 million a session), therefore kept all eight general registers
and ten SSE registers the Windows convention has it keep for its own caller, at
its start, whether a stretch called a block or not: the disassembly showed
eighteen stores and as many loads, and the profiles had `ExecuteBlock` at 240
samples of Gran Turismo 3's run where PCSX2's `recExecuteBlock` had 37. The call
was moved into a function of its own (`Run`), and the forming of a block too, so
that a stretch the idle loop takes whole (two thirds of them) runs with a frame of
one register. The disassembly showed it so.

- **Tests:** the development tree 1,367 passed, none failed or skipped; the
  release tree, built with a profile of play made again, 1,357 passed, 11
  disabled.
- **Timed** in turns against round 2's runtime put aside
  (`build\measure\runtimes\round2`), ten rounds, the same folders, with stock
  PCSX2 and PCSX2's recompilers on the new runtime (mark `S75f`); means in
  seconds, and round 2's runtime against the change round by round with its
  standard error:

  | | Stock PCSX2 | PCSX2's recompilers, new runtime | Compiled, the change | Compiled, round 2's runtime | Round 2's against the change |
  |---|---:|---:|---:|---:|---:|
  | Jak and Daxter | 33.41 | 33.04 | 31.49 | 31.28 | −0.66% (0.29) |
  | Gran Turismo 3 | 17.96 | 16.91 | 17.96 | 17.97 | +0.07% (0.33) |
  | Agent Under Fire | 26.35 | 23.70 | 20.47 | 20.37 | −0.48% (0.27) |
  | Killzone | 32.64 | 31.43 | 30.61 | 30.59 | −0.05% (0.37) |

- **Nothing gained that shows:** round 2's runtime took as long or a little
  less (Jak and Daxter 0.66% less, 2.3 standard errors), within what two builds
  of one source differ by. The frame cost less than its eighteen stores and
  loads had led to expect; why was not looked into. It was taken out, and the
  release tree built again from round 2's source with round 2's profile of play.
- **The same timing is a second one of round 2's runtime against stock
  PCSX2:** 0.936, 1.000, 0.773 and 0.937 of its time (`S75d2`: 0.931, 1.000,
  0.776, 0.931); against PCSX2's recompilers, on round 3's runtime, 0.947,
  1.063, 0.859, 0.973.

### Where the time goes now (2026-12-04)

One profiled round of each game on round 3's runtime, the VU thread on (round 3
changes the IOP's frame only: `build\measure\profiles-75e`), and one of copies
compiled with line tables (`kit75\games\*-lt2`, `build\measure\profiles-75b\*-lt2`).
The profiler now names, beside the sixty places, the lines of the runtime and of
PCSX2's core with most of the samples, and a compiled function the compiler put
into another as itself (`host/profile.cpp`).

- **What round 2 removed is gone from the profiles.** Agent Under Fire's EE code
  takes 6.6 s of the CPU thread where 12.3 s, its accesses to devices 0.18 s where
  1.54 s. The devices' share fell in the other games too (Gran Turismo 3 0.68 s to
  0.60, Jak and Daxter 0.58 to 0.44, Killzone 0.37 to 0.30), and the blocks
  compared with memory (`askAbout`) took 46 samples of Gran Turismo 3's run where
  109, 193 of Jak and Daxter's where 237, 58 of Killzone's where 69.
- **Agent Under Fire's CPU thread now waits** 2.7 s of its run for the other
  threads (1.2 s under PCSX2's recompilers): what is left of its run is theirs
  as much as its own.
- **By kind of generated line,** with what the compiler put into a function
  filed under the function it came from, the calls and returns are 4 to 5% of a
  game's compiled code, not a third to a half; loads of general registers are the
  largest kind, 19 to 29%, then stores, the starts and ends of blocks, and in Jak
  and Daxter VU0's instructions.
- **Gran Turismo 3, against PCSX2's recompilers on the same runtime, part by
  part** (seconds of the CPU thread, one round each): the game's code +0.4, the
  devices +0.3, system instructions and the dispatcher +0.6, the IOP +0.1; the
  event test with VU0's turn −0.3. The lines of the runtime with most of the
  samples are the IOP's block lookup at the start of a stretch
  (`iop_provider.cpp`, 110 samples, 0.17 s), PCSX2's own event test inlined
  into `eventTest` (R5900.cpp's IOP sums, 190 samples), and the dispatcher's
  lookup of a compiled function (`ee_provider.cpp`, `Lookup`, 92 samples). No
  one of them is worth more than 1%: what is left between Gran Turismo 3 and
  PCSX2's recompilers is many small costs.

### Where the step leaves the games (2026-12-04)

The working tree keeps the second round (module version 9); the first and the
third are taken out. The release tree was built again from it with the second
round's profile of play (`build\measure\runtimes\round2`). Its runtime differs
from the second round's, which was timed, by the profiler's later changes alone
(`host/profile.cpp`, which a run uses only with `-TimeProfile`; 4,608 bytes
more): the numbers below are of the runtime timed.

- **Tests on Windows:** the development tree 1,367 passed, none failed or
  skipped; the release tree 1,357 passed, 11 disabled. Windows Update restarted
  the computer at 05:29 to install a driver, two thirds of the way through the
  development tree's tests, which ended then with "exit code 0xc000026b"
  (Windows' own, of a program started while it shuts down); they were run again
  from 09:17.
- **Inside WSL 2** (Ubuntu 22.04, on the development computer), the release's
  rehearsal (`release.sh --rehearsal`, `build\wsl\speed-75-*.log`): the training
  folders brought up to date with the working tree's programs and compiled
  again; Jak and Daxter's measurement folder (`build/kit-measure/games/jak-vut`)
  counted anew on its own session (189 files compiled to count, 9,000 frames
  counted, 185 compiled with the counts, in 4.3 minutes); the runtime's profile
  of play made again (0.6's kept as `build/pgo/runtime-linux-0.6.profdata`);
  both trees built and tested: the development tree 1,367 passed, the release
  tree 1,356, 11 disabled, none failed or skipped. The profile's seven training
  runs were each the session at every fingerprint compared. Its first try stopped
  at Agent Under Fire's training run, which ended at once with 4: its session
  was played with the game's patches, and inside WSL nothing gave the run
  PCSX2's archive of them, which `game.ps1` takes from the installed PCSX2 on
  Windows. Given it (`--patch-archive`, the installed PCSX2's), the profile
  was made again (docs/development.md, "A release", has it now).
- **Jak and Daxter under WSL 2,** `release.sh --rehearsal --parts stock,time
  --rounds 10`, stock PCSX2 built as its releases are (its tree built again at
  module version 9), both sides with the VU thread on: stock PCSX2 37.79 s, the
  compiled game 37.16 s; round by round −1.68%, standard error 0.20%: 0.983 of
  stock PCSX2's time (0.6's two rounds: 0.98). Every run was the session at all
  167 fingerprints. The compiled runs interpreted what those of 0.5 and 0.6 did
  (their captures the same to the byte): 15,473 blocks of the code the game
  loads outside its executable, where the folder compiled nothing, 2,281,429 of
  the session's 41,554,654,904 EE cycles (0.005%), as on Windows to the cycle;
  of the IOP's blocks and the vector units' none. The two timed copies of Jak
  and Daxter hold its loaded code as captures did before ADR 0057, one version
  at each address (`kit75\games\jak-asis`'s of 2026-11-21, `jak-vut`'s of
  2026-11-22, neither with a `[[block]]` in it), and the session timed meets
  other versions at 1,200 of those addresses. Too little to show in a time.
- **On Windows,** the step's two timings of the second round's runtime against
  stock PCSX2 with its VU thread on, ten rounds each (`S75d2`, `S75f`), against
  0.6's two rounds of 2026-11-30 and this step's baseline:

  | | 0.6 | The baseline | Now (`S75d2`) | Now (`S75f`) | Now (`S75d2`), against PCSX2's recompilers on the same runtime |
  |---|---:|---:|---:|---:|---:|
  | Jak and Daxter | 0.97 | 0.941 | 0.931 | 0.936 | 0.952 |
  | Gran Turismo 3 | 1.02 | 1.007 | 1.000 | 1.000 | 1.062 |
  | Agent Under Fire | 0.97 | 0.958 | 0.776 | 0.773 | 0.859 |
  | Killzone | 0.94 | 0.928 | 0.931 | 0.937 | 0.968 |

- **The criterion:** met by Jak and Daxter, Agent Under Fire and Killzone, on
  both counts. Gran Turismo 3 is level with stock PCSX2 (−0.05%, standard error
  0.25%), not under it beyond the spread, and 6.2% behind PCSX2's recompilers
  on one runtime. What is left of that is many small costs ("Where the time
  goes now"), and its largest part, system instructions and the dispatcher, 0.6
  s more than under PCSX2's recompilers (one profiled round of each), is not
  explained: the first change took two thirds of the dispatcher's entries away
  and the time did not move.
- **PCSX2's code** is not changed by the step, and no change to it is proposed.

### The maintainer's answers (2026-12-04)

"1. Yes, and push. 2. Yes. 3. Yes. 4. Yes 5. Good idea, I agree." (ADR 0075):
committed and pushed as `54d64c8`, with the records of ADR 0074's answers; their
folders given these programs; this step's trial copies deleted; a release, 0.7,
made next (ADR 0076); after it, where Gran Turismo 3's system instructions and
dispatcher take 0.6 s more than under PCSX2's recompilers, measured first.

**Rehearsed first, on copies** of their eight game folders
(`build\measure\kit75u\games`, their own only read), as ADR 0074's update was:
`update-games.ps1` with every part and a PS2Native folder of its own made from
`54d64c8` (`build\measure\folders75-1.ps1`), from 11:07:59 to 11:21:48. Each copy
compiled its whole game, 763 s in all, every file it compiled coming to other code
(the copies are in another folder), and each was checked as their own folders were
below.

**Their eight game folders on Windows,** by `update-games.ps1` with every part, from
11:22:11 to 11:35:43 (`build\measure\update-games-75.log`): the PS2Native folder made
from `54d64c8` with nothing differing, the build having nothing to do; each folder
brought up to date (the wizard 2.7 to 3.3 s), and its game's code compiled once, the
module version being 9:

| | Files | Written anew | Came to other code | Compiled | In the rehearsal |
|---|---:|---:|---:|---:|---:|
| 007 - Agent Under Fire | 454 | 420 | 398 | 312 s | 315 s |
| Agent Under Fire | 205 | 171 | 154 | 89 s | 91 s |
| Gran Turismo 3 | 139 | 105 | 93 | 19 s | 19 s |
| Killzone | 122 | 88 | 82 | 116 s | 118 s |
| Primal | 112 | 78 | 73 | 65 s | 67 s |
| Resident Evil – Code: Veronica X | 77 | 77 | 72 | 40 s | 39 s |
| Secret Agent Clank | 77 | 77 | 60 | 57 s | 57 s |
| SSX Tricky | 112 | 78 | 73 | 57 s | 57 s |
| **All** | **1,298** | **1,094** | **1,005** | **755 s** | **763 s** |

- **What was compiled:** the recompiler wrote 204 files as they were, which were not
  compiled; of the 1,094 it wrote anew, 1,005 came to other code and 89 to what they
  came to before, whose objects stood. In the rehearsal all 1,094 came to other code.
- **Checked:** the start of a session of each of the six that have one, run again, is
  the session at 18 of 18 fingerprints; the wizard asked again changed nothing; the
  memory cards and sessions are as they were. Primal's and SSX Tricky's, the two that
  have counts, were already to count their play once more after their next session
  of 3 minutes (since ADR 0074's update), and still are.
- **Inside WSL** the clone moved to `54d64c8` and the PS2Native folder made again
  (`build\wsl\update-games-75.log`); the build had nothing to do. It has no game. The
  clone had this step's files as the morning's tree sync had left them, seven
  documents older than the commit's: a tree sync of the tree with nothing changed
  wrote them first, and the commit's sync then found the clone to be the commit's.
- **Deleted:** what ADR 0075 lists, and the rehearsal's copies with the copies of
  their memory cards: 22.0 GB on Windows (389.2 GB free before, 411.3 after). Of the
  361 sessions, memory cards and counts in them, 352 were found elsewhere, byte for
  byte; no list named them, and nothing ran from them (`build\measure\folders75-2.ps1`).
  The other nine are the baseline's counts of the four measurement copies, each also
  in its copy with line tables, and the baseline runtime's profile of play, all of
  2026-12-03 and found nowhere else: those five are kept in `build\measure\kept75`
  (83 MB), since the profiles were to stay.

## 0.7 (ADR 0076)

### What it holds, and how it is made (2026-12-04)

The maintainer's words: "3. Yes." (ADR 0075's third question).

Since 0.6, 0.7 holds:

- an update of a game's folder that compiles again only what its newer programs
  change of its game (ADR 0072), and a file only where its code changes (ADR
  0073);
- after a session, only the files of the code it met compiled (ADR 0074);
- loops a program only waits in let pass, and other costs of the runtime taken
  out (ADR 0075).

PCSX2 is v2.9.198, as in 0.6. The module version is 9 (7 in 0.6): a folder
brought up to 0.7 compiles its game's code once in full. It is made as 0.6 was,
by the scripts in the repository:

1. The version 0.7, committed and pushed.
2. The runtime's profile of play made again on each system, the training
   folders brought up to date first.
3. The trees the downloads come from built with it and tested.
4. Both downloads made and tried, a folder of 0.6's download brought up to
   date among the tries.
5. The release's runtime timed against stock PCSX2 v2.9.198.
6. A draft for the maintainer.

The copies it is timed on are 0.6's, counted anew in ADR 0075's step with this
code (on Windows `kit75`'s four, inside WSL `jak-vut`): they are not counted
again.

### Made and tried (2026-12-04)

The version committed and pushed as `80cd63a`. The parts before the downloads
ran on the same files, begun before the commit (at `54d64c8` with the six files
the commit holds): `release.ps1 -Parts first,training,profile,build,test` on the
hidden desktop, 11:39 to 12:03 UTC; inside WSL `release.sh` with the same
parts, 11:39 to 12:10. The downloads were made from the commit and tried:
Windows 12:03 to 12:09, Linux 12:11 to 12:15. The logs are in
`build\release\0.7` (`release-a.log`, `release-b.log`, `logs`), in `build\wsl`
(`release-0.7a.log`, `release-0.7b.log`) and, inside WSL, in
`build/release/0.7/logs`.

**The training folders,** seven on each system (on Windows `kit75`'s four and
`kit15`'s `primal`, `jakfirst` and `gt3first`; inside WSL `build/kit-measure`'s
seven), were brought up to date by the wizard of a first PS2Native folder made
from the tree. Their own `ps2n-remake --before-play` had nothing to compile, in
1 to 2 s each: ADR 0075's measurement had compiled them that morning with this
code, and counted `kit75`'s four and `jak-vut` anew.

**The runtime's profile of play.**
- **Windows:** 332 s; its counting tree, built that morning from this code,
  had little to build.
- **Linux:** 644 s.
- **Every training run of a session** was the session at every fingerprint
  compared, on both systems: 216 over 10,800 frames, 186 over Killzone's whole
  session, and 60 over 3,000 frames of the first sessions. Primal's boot ran its
  3,000 frames.
- **The release trees** were built with the new profiles: 88 s on Windows, 83 s
  on Linux.

**The tests,** none skipped:
- Windows' release tree, 1,357 of 1,357;
- Linux's release tree, 1,356 of 1,356; its development tree, 1,367 of 1,367;
- the tools' unit tests, 4 of 4 on each;
- with the runtime built with link-time optimization, the eleven comparisons
  of `dma/vif/stcycl` are disabled and did not run.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.7-windows-x64.zip` | 115,498,767 | `7177cbe59ffd9256b00fd1a581de5f874467faa2c354906ca5c28d1146e29cd0` |
| `PS2Native-0.7-linux-x64.tar.xz` | 144,766,604 | `a2d63bb1c08d2ff205427541f11abc1a9a0943c8b9cbf628a96ed2eac522bd96` |

- **Their licences** name PS2Native 0.7, commit `80cd63a`, and PCSX2 v2.9.198
  with PS2Native's two changes, whose patches are in `licences\PCSX2-changes`.
- **The folders:** 492 files on Windows, 597 on Linux, each one more than
  0.6's: `toolchain\include\ps2n\asm.h`, the header inline assembly goes into
  (ADR 0073). Neither holds a game or PCSX2's patches. The Linux folder's texts
  name no path of this computer.

**Each download, unpacked elsewhere:**
- **Its runtime** read Primal's `.chd` with nothing but the system on `PATH`.
- **Its wizard** made Jak and Daxter from the disc image (23 s on Windows, 14 s
  on Linux, the executable alone; 0.6's: 15 and 13 s), and then found that
  folder up to date. On Windows it ran while the Linux development tree's tests
  did (12:03:44 to 12:10:53).
- **The maintainer's session `20261119-110909`,** run again whole from that
  folder, was the session at every one of its 167 fingerprints on both systems:
  - 302 s on Windows, beside the Linux tests; 210 s on Linux (0.6's: 206 and
    215 s);
  - the same 41,554,654,904 EE cycles on both, 24,338,482,237 of them (58.6%)
    interpreted, as in a first session: to the cycle what 0.6's downloads ran.
- **The pace record on Linux:** that run wrote down its pace, 27 stretches.
- **The update path:** a copy of the Jak and Daxter folder 0.6's own download
  made was brought up to date by 0.7's wizard ("Made with PS2Native 0.6.
  Brought up to date (PS2Native 0.7).") and its 77 files compiled again (16 s on
  Windows, beside the Linux tests, where all 77 came to other code; 10 s on
  Linux). The start of the session run again from it was the session at every
  fingerprint compared (18 over 900 frames, 12 over 600), and the wizard, asked
  again, found it up to date.

**The maintainer's own folders** were not touched: they hold `54d64c8`'s
programs.

**The release's runtime, timed** alone on the computer: `time-games.ps1 -Rounds
10` on the hidden desktop (12:30 to 13:11 UTC), then inside WSL `release.sh
--parts stock,time --rounds 10` (14:16 to 14:29).

- **Stock PCSX2's trees** were built as PCSX2's releases are, at v2.9.198:
  link-time optimization, no profile, none of PS2Native's changes but the one
  that only lets PCSX2's source compile here.
- **On Windows:** copies of `kit75`'s four folders, counted anew that morning
  with this code (ADR 0075), ran on the release's runtime and on stock
  PCSX2's. **Inside WSL** both took `jak-vut`'s modules, counted anew the same
  way.
- **How:** ten rounds in turns, both sides with VU1 on PCSX2's VU thread, the
  maintainer's timed sessions.

| Game | Stock PCSX2 v2.9.198 | 0.7 | Ratio | Round by round (standard error) | 0.6's |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter | 33.94 s | 32.30 s | 0.95 | −4.82% (0.34) | 0.97 |
| Gran Turismo 3 | 18.34 s | 18.59 s | 1.01 | +1.36% (0.14) | 1.02 |
| Agent Under Fire | 26.92 s | 21.00 s | 0.78 | −21.99% (0.16) | 0.97 |
| Killzone | 33.18 s | 31.25 s | 0.94 | −5.82% (0.27) | 0.94 |
| Jak and Daxter, under WSL 2 | 36.22 s | 35.58 s | 0.98 | −1.76% (0.19) | 0.98 |

- **The means of ten rounds;** each round's times are in
  `build\measure\results.txt` (`R07`) and `build\wsl\release-0.7-time.log`.
- **Agent Under Fire's runs,** on both sides, part from the session, as before:
  its runs with the thread on do not repeat (ADR 0051). Every other run was the
  session at every fingerprint. The compiled Jak and Daxter interpreted
  2,281,429 of its 41,554,654,904 EE cycles, as in ADR 0075's timing.
- **Against ADR 0075's last timing** (`S75f`, 03:50 to 05:08, the same copies,
  the runtime that step kept, `build\measure\runtimes\round2`, of the same code
  but for the profiler's, with a profile of play its rehearsal made from the
  same seven runs): both sides took longer in the afternoon, stock PCSX2 1.6 to
  2.2%, the compiled games 2.2 to 3.5%. Against stock PCSX2 the release's
  runtime stands 0.5 to 1.6 points behind that one: Jak and Daxter 0.952 where
  0.936, Gran Turismo 3 1.014 where 1.000, Agent Under Fire 0.780 where 0.773,
  Killzone 0.942 where 0.937. Two builds of one source have differed by as much
  before (0.6's, above); this one is not looked into.

### A first session 5% slower on Windows: where the code lies (2026-12-04)

The Windows download's check ran the maintainer's session whole, as a first
session, in 302 s, where 0.6's took 206 s, with the same work to the cycle. 0.7's
check had the Linux tests beside it and 0.6's the Linux profile, so both were
run again, alone on the computer and in turns, from the folders their own
downloads' wizards had made. 0.7 is still the slower, and its profile of play is
not why:

| Jak and Daxter's session `20261119-110909`, whole, as a first session | Seconds |
|---|---|
| 0.6's folder and runtime, as its download made them | 197.4, 198.0; 199.3, 200.0 |
| 0.7's, the same | 208.2, 206.3; 209.5, 209.6 |
| 0.7's folder, a runtime of 0.7's code built with 0.6's profile | 208.6, 208.0 |
| 0.7's folder, a runtime of 0.7's code built again with 0.7's profile | 206.1, 207.3 |

The two pairs of rounds are `build\measure\release-07-first.ps1` (12:16 to 12:29
UTC) and `release-07-first2.ps1` (14:42 to 15:10). The two trial runtimes were
built in trees of their own, `build\measure\tree-p06` and `tree-p07`; the second,
with the release's own profile, is the released runtime's size to the byte, with
149,860 of its bytes differing.

- **The runtime's report,** each version run once more with its whole output
  kept (`release-07-first3.ps1`): the same counts, line for line. Among them
  8,457,377 entries into the dispatcher, 323,980,577 blocks of the IOP's code
  begun, 17,151,756,017 of the EE's instructions interpreted, and 15.0 billion
  instruction pairs of VU1's micro code and 2.7 billion of VU0's interpreted
  (the folder has none of either compiled yet). The same work, done more slowly.
- **Where the time goes,** both profiled (`release-07-first4.ps1`, `game.ps1
  -TimeProfile`): 0.6's code from a runtime built with 0.6's profile in a tree
  of its own (`build\measure\tree-s06`), 0.7's from `tree-p07`. For that build
  the fifteen files that differ between the two were checked out from
  `70e1701`, and given back once it had linked, so that every source had the
  path the profile names its functions by; that runtime is 0.6's released one's
  size to the byte.

  | Samples of the CPU thread, about 650 a second | 0.6's code | 0.7's code |
  |---|---:|---:|
  | The vector units' interpreter (`InterpretBlock`) | 66,814 | 72,622 |
  | The EE's interpreter (`ProviderExecute`) | 40,354 | 40,386 |
  | The IOP's (`Interpret` and `ExecuteBlock`) | 6,875 | 6,908 |
  | All | 131,499 | 136,720 |

  The difference is the vector units' interpreter's alone: 8.7% more of it.
- **Its code is the same.** `InterpretBlock`, with the interpreter's loop over a
  block's steps put into it, is 22,373 bytes in 0.6's runtime and 22,371 in
  0.7's, and their disassemblies, their addresses taken out, do not differ in
  one instruction. Its source has not changed since 0.6; the headers whose
  assembly ADR 0073 moved give it the same instructions. What differs is where
  it lies: 16 bytes past a 64-byte boundary in 0.6's runtime, at one in 0.7's,
  25,200 bytes further on, as the runtime's code before it grew (ADR 0074, ADR
  0075). There the processor carries the same loop out 8.7% more slowly, and
  that loop is almost half of a first session's time.
- **On Linux** the release's own checks took 215 s with 0.6 and 210 s with 0.7;
  they were not run in turns, as on Windows.
- **What it means:** on Windows a game's first sessions take about 5% longer
  than with 0.6. Compiled play does not use this interpreter: there the micro
  code is compiled. Where a build of the runtime puts the loop decides it, so a
  later build can gain it back or lose more; to make it not depend on that is a
  change of its own, to measure first.
- **A first try with a worktree** (`git worktree`, 0.6's sources at another
  path) built a runtime 780 KB smaller than 0.6's: the profile names a function
  of an anonymous namespace by its source's path, and the interpreters, which
  are such functions, got no counts. It was not used, and the worktree was
  removed, its two links to `deps` and the tools taken away first.

### The notes and the draft (2026-12-04)

The notes, `build\release\notes-0.7.md`, were written from 0.6's and this
record; the first sessions' 5% is among their known limits. The draft, a
pre-release on `80cd63a`, was made by `release.ps1 -Parts draft` (15:42 UTC):
GitHub gives both files their sizes and the SHA-256 above. Nothing is public,
and there is no tag.

### The maintainer's answers, and 0.7 published (2026-12-04)

Put to them with the draft and the first sessions' 5%: publish 0.7 as drafted;
keep that sentence in the notes; once it is published, as with 0.6, make their
PS2Native folders on both systems again from the release, give their eight game
folders its programs, move the website and the README to it, and commit and push
the records; and make the vector units' interpreter's speed not depend on where
it lies, a step after the release, measured first, beside ADR 0075's fifth
answer. Their words: "1. Yes 2. Yes 3. Yes 4. Ok." (ADR 0076).

- **Published** at 16:13:31 UTC by the session (`gh release edit v0.7
  --draft=false`), a pre-release, the tag `v0.7` on `80cd63a`. GitHub gives the
  files' sizes as 110 MB and 138 MB. Fetched without signing in, each comes
  whole: 115,498,767 and 144,766,604 bytes, their SHA-256 those above.
- **Their PS2Native folders** made again from `80cd63a` (`release.ps1 -Parts
  theirs`, 3 s; `release.sh --parts theirs`, 4 s). On Windows the two records
  written since the commit were set aside while the part ran
  (`build\measure\release-07-theirs.ps1`) and put back the same bytes. Each was
  then compared with its download file for file, its games and PCSX2's patches
  aside: `build\kit` holds the zip's 492 files and `build/PS2Native` inside WSL
  the tarball's 597, the same bytes (and modes, on Linux). The licences in each
  name 0.7 and the commit. Inside WSL the folder has no games.
- **A recompiler built from the wrong sources, found by that comparison.**
  `build\kit`, made a first time at 16:14 UTC, matched the zip in 491 files:
  its `toolchain\bin\ps2n-recomp.exe` was another.
  - `build.ps1` builds the tools tree every tree shares, `build\tools-windows`,
    before the tree it is given. Building `tree-s06` (above) with 0.6's fifteen
    files checked out had recompiled ten of the recompiler's sources from them
    at 15:27 and relinked it and both unit-test programs. Giving the files back
    rebuilt nothing, and `kit.ps1` takes the recompiler from there.
  - No game was compiled with it: nothing compiled a game between 15:27 and
    16:14.
  - `build.ps1 -ToolsOnly` built the tools again from `80cd63a` (17 steps). The
    recompiler it linked differs from the released one in 2 bytes, the link's
    time stamp in the COFF header (00:48:01 against 16:17:10 UTC), and nowhere
    else. The released file was put back in its place in `build\tools-windows`,
    and `build\kit` made again: the zip's 492 files to the byte.
  - docs/development.md, "Build", now says to build the tools again after such
    a trial, and "A release" to compare the folders with the downloads.
- **Their game folders** given its programs by that folder's wizard and
  checked (`update-games.ps1 -Parts saves,update,remake,check,again`, 16:19 to
  16:20 UTC). Each had `54d64c8`'s programs (its `programs.txt` said 0.6, which
  `version.txt` said then), and its own `ps2n-remake --before-play` had nothing
  to compile: "nothing new: the modules have all the sessions met", 1 s each.
  Each folder's recompiler is the released file.

| Folder | Compiled | Its start run again |
|---|---|---|
| 007 - Agent Under Fire (nine executables) | nothing | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | nothing | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | nothing | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Killzone | nothing | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Primal | nothing | 900 frames of 2026-12-02 14:35, 18 of 18 |
| Resident Evil – Code: Veronica X | nothing | no session yet |
| Secret Agent Clank | nothing | no session yet |
| SSX Tricky | nothing | 900 frames of 2026-11-27 15:42, 18 of 18 |

- **What each run interpreted** is what the update of 2026-11-30 found: 54,009,560
  and 117 EE cycles in the two Agent Under Fire folders, 111 in the other four.
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were: two cards in each folder that
  has been played, none changed; the two never played have none.
- **Counting once more:** no game's code was compiled again, so this update
  makes no folder count anew. Primal's and SSX Tricky's still count once more
  after their next session of 3 minutes, as they were waiting to before it.
- **The website and the README** moved to 0.7: the downloads, the descriptions,
  the hero, the platforms' lines, Phase 5's paragraph with 0.7's figures and its
  first sessions' 5%, the roadmap's lead (seven releases), the tests' tile
  (1,367; 1,357 and 1,356) and the date at the foot. The charts are dated
  measurements and stay as they were. The page was looked at in headless Brave:
  the parts changed read as intended, and its three links to the release name
  `v0.7`.

### The notes corrected (2026-12-04)

The notes said that after a session the code it met is compiled "in seconds where
it took a minute or more", where one of their examples is 52 s (ADR 0074's
measurement: 11.1 to 89.2 s before, 3.1 to 11.7 s after). Put to the maintainer:
"1. Ok" (ADR 0076). Corrected at 16:47 UTC by `gh release edit v0.7 --notes-file`,
that phrase alone, marked as 0.2's corrections were: "in seconds where it took up
to a minute and a half (corrected on 2026-12-04, where it said "a minute or
more")". Read back from GitHub: still published, a pre-release, the tag on
`80cd63a`, both files with their sizes and SHA-256, the body the corrected text.
Both texts are in `build\release` (`notes-0.7.md`, `notes-0.7-corrected.md`).

## The vector units' interpreter where it lies, and Gran Turismo 3's system instructions (ADR 0077)

The maintainer's words of 2026-12-04: "5. Good idea, I agree." (ADR 0075's fifth
question) and "4. Ok." (ADR 0076's fourth). Measured first: whether where the
vector units' interpreter lies is what makes 0.7's first sessions 5% slower on
Windows, and a build in which its speed does not change with the code before it;
and where Gran Turismo 3's system instructions and dispatcher take 0.6 s more
than under PCSX2's recompilers, a change only where it gains more than 1%.

### Where the interpreter lies, and how fast it runs there (2026-12-04)

`build\measure\vuplace-a.ps1`, 20:49 to 21:40 UTC, on the hidden desktop, alone
on the computer. A measurement's switch in `runtime/vu_interp.cpp`,
`PS2N_VU_INTERP_PREFIX`: given, `InterpretBlock` lies at a 64-byte boundary with
that many bytes before its entry (`aligned(64)` and `patchable_function_entry`,
whose bytes before the entry are never run); not given, nothing changes. The
trial tree `build\measure\tree-p07` (0.7's code and its profile of play) was built
four times, the switch given through clang-cl's `CL` variable and the file
touched, so that it alone was compiled again (36 s a build; the first took 126 s,
CMake run again). Each runtime's PDB put the function where it was meant to be:
`.text`+12,002,240, +12,002,256, +12,002,272 and +12,002,288, 22,371 bytes each
time. Jak and Daxter's session `20261119-110909` whole, as a first session,
profiled, from twins of 0.7's check folder with each runtime, beside the twins of
0.6's and 0.7's runtimes of the first look; two rounds in turns, the second in the
other order:

| Runtime | `InterpretBlock` | Round 1 | Round 2 | Its samples |
|---|---|---:|---:|---:|
| 0.6's code and profile (`tree-s06`) | 16 past a 64-byte boundary | 202.6 s | 201.7 s | 64,797; 64,778 |
| 0.7's (`tree-p07`, as released) | on the boundary | 211.0 s | 209.9 s | 68,577; 67,929 |
| 0.7's, the switch 0 | on the boundary | 210.9 s | 210.7 s | 69,787; 70,133 |
| 0.7's, the switch 16 | 16 past | 201.9 s | 202.2 s | 62,968; 63,795 |
| 0.7's, the switch 32 | 32 past | 204.1 s | 203.2 s | 65,885; 64,551 |
| 0.7's, the switch 48 | 48 past | 200.5 s | 200.1 s | 62,879; 63,102 |

- **Where it lies is the whole of it.** 0.7's code 16 bytes past a boundary, as
  0.6's lies, takes 0.6's time (202.05 s against 202.15 s, the means), though it
  lies 25 KB from where 0.6's does. On the boundary it takes 4 to 5% more than at
  any of the other three places; 48 past is the fastest.
- **Every run was the session** at every one of its 167 fingerprints.
- **The switch not given changes nothing:** the tree built again without it at the
  end put the function at `.text`+12,002,240 again, the runtime the same size.
- **What went wrong on the way:** the batch's first start gave `build.ps1` the
  trial tree by its full path, which the script joins onto the repository's
  root; and its second caught `build.ps1`'s output with PowerShell's own
  redirection, under which a warning CMake writes to stderr stops the script.
  Both stopped before a runtime was built. The batch now runs `build.ps1` in a
  process of its own, its output caught by `cmd` (docs/development.md, "Batches
  on a computer someone is playing on").

### Where in the interpreter: the step dispatch across a boundary (2026-12-04)

The profile now lists the runtime's and the core's instructions one by one, as
function and offset (`host/profile.cpp`; and their lines, 200 where there were
80). `build\measure\vuplace-b.ps1` (21:41 to 21:54 UTC) built the trial tree with
the function on a 64-byte boundary and 48 bytes past one, and profiled the first
session once on each: 212.3 s and 200.9 s. The hottest instructions are the same
in both, each with 5 to 17% more samples on the boundary: the block at offset
0x3b0 to 0x3cf, the loop's head, where each step goes on to the next and is
dispatched:

    add  rsi, 0x18            ; the next step
    cmp  rsi, r15             ; the block's end?
    je   ...
    movzx eax, word [rsi]     ; its operation
    cmp  rax, 0x56
    ja   ...                  ; (none: on to the next)
    movsxd rax, [r12+rax*4]   ; the switch's table
    add  rax, r12
    jmp  rax                  ; the step

31 bytes, which the compiler starts on a 16-byte boundary. Where the function lies
decides where they fall: on the boundary (0.7, the slow place) they cross a
64-byte cache line, 16 or 48 past it (the fast places) they fit in one 32-byte
window, 32 past it (between the two) they cross a 32-byte window within one line.

- **A change of the code before the function moves it:** the profile's own
  change, in the host, took the trial tree's plain build from the boundary to 32
  past it.

### Gran Turismo 3's system instructions and dispatcher (2026-12-04)

The same batch profiled Gran Turismo 3's timed session on the trial tree built
plain, once with PCSX2's recompilers and once compiled, the VU thread on (as
`speed-75e.ps1` did for ADR 0075): 17.73 s and 19.31 s, 11,808 and 12,811
samples, both runs the session at every fingerprint. Profiles in
`build\measure\profiles-77a`.

- **ADR 0075's 0.6 s against 0.04 s compared unlike parts.**
  - The runtime carries out ERET and EI in `systemInstruction` through PCSX2's own
    functions, and the event test the two force, which the compiler puts inside
    it: two of its lines are in PCSX2's event test (`R5900.cpp`:438, :200). Under
    PCSX2's recompiler the same forced tests run in `recEventTest`, counted apart.
  - PCSX2's dispatcher is code it generates, among its blocks: the profile cannot
    tell it from the game's code there.
- **Like for like, the EE's side:**

  | Samples of the CPU thread | Compiled | PCSX2's recompilers |
  |---|---:|---:|
  | The EE's code (compiled: the game 2,648, the BIOS 377; PCSX2's: generated, its dispatcher inside) | 3,025 | 2,815 |
  | The event test (`eventTest`, `iopEventTest`; `recEventTest`, `iopEventTest`) | 1,224 | 1,107 |
  | System instructions and dispatch in C++ (`systemInstruction` 185, `ProviderExecute` 124, `jump` 62, `syscallInstruction` 59, `SYSCALL` 4; `recExecuteBlock` 55, `SYSCALL` 16, `ERET` 8, `EI` 5) | 434 | 84 |
  | All three | 4,683 (7.0 s) | 4,006 (6.0 s) |

  The compiled game's EE side is about 1.0 s behind in these two profiled runs,
  in three parts of a few tenths each; the run as a whole 1.5 s.
- **No one place is worth 1% of the game (0.19 s):**
  - `systemInstruction`'s 185 samples are spread over the code each call runs:
    no line of it has more than 18 (PCSX2's table walk, `R5900OpcodeImpl.cpp`:78),
    and 136 of them are in lines of fewer than 7.
  - The dispatcher's lookup, its last load (`ee_provider.cpp`:619), has 91: a
    lookup that kept the function itself, and not its image and index, would
    save part of that, a few hundredths of a second.
  - The event tests are level, line for line: the same lines of PCSX2's
    `_cpuEventTest_Shared` on both sides, and each side's own entry and exit
    (`eventTest`'s, 85 samples; `recEventTest`'s, 97).
  - So, as the maintainer's answer has it, no change is made for it.
- **Seen on the way, not followed:** the IOP provider's `ExecuteBlock` had 323
  samples in ADR 0075's last profile and 429 in this one, the same code (233 in
  its first, before its second round put the IOP's idle loop into it). Its hot
  lines are the block lookup and the load of the found block's flags. One
  profile a build cannot tell where a function lies from noise there.

### The loop's head aligned, and the function pinned (2026-12-04)

`[[clang::code_align(32)]]` on the interpreter's loop (`Exec`, `runtime/vu_interp.cpp`)
starts its head on a 32-byte boundary, so that the dispatch block fits in one
32-byte window however the function lies and however a profile lays it out.
`build\measure\vuplace-c.ps1` (21:55 to 22:34 UTC) built the trial tree with it
three times: the function pinned on a 64-byte boundary (the slow place), pinned
48 past one, and where it falls (32 past one, since the profile's change). In
the first the dispatch block then starts on the boundary, 16 bytes of padding
before it; in the second it already did. The first session, profiled, two rounds
in turns, beside the two pinned builds without the alignment:

| The function | The loop's head | Round 1 | Round 2 | Mean |
|---|---|---:|---:|---:|
| pinned on the boundary | as the compiler had it: across a cache line | 211.8 s | 211.5 s | 211.7 s |
| pinned on the boundary | aligned | 204.6 s | 203.7 s | 204.2 s |
| where it falls, 32 past | aligned | 201.7 s | 201.3 s | 201.5 s |
| pinned 48 past | aligned (no padding needed) | 201.0 s | 201.5 s | 201.3 s |
| pinned 48 past | as the compiler had it: in one window | 201.0 s | 200.5 s | 200.8 s |

Every run was the session at every fingerprint.

- **The alignment alone takes the worst place from 211.7 s to 204.2 s,** 3.5%.
  The rest, 1.4% at that place, is the function's other hot parts: its entry,
  which counts the block's run, and its end, `PS2N_VU_LEAVE`, which goes on to
  the next block through another indirect jump. They lie wherever the function
  lies.
- **What is kept, the session's choice:** both. The function lies 48 bytes past a
  64-byte boundary in every build (the switch, `PS2N_VU_INTERP_PREFIX`, now
  defaults to 48, and a build may still be given another, to measure), so that
  none of its parts moves with the code before it; and its loop's head is
  aligned, so that its hottest block stays in one window when a profile of play
  lays the function out anew. Its bytes before the entry are never run.
- **Built as it is kept** (`vuplace-d.ps1`): the function at `.text`+12,015,408,
  48 past a boundary, its `.text` byte for byte the runtime pinned 48 past with
  the alignment given through `CL` above, its `.data` too (`.rdata` differs, where
  the link writes the debug record). Its first session is that runtime's: 201.0
  and 201.5 s, where 0.7's takes 210 to 212.

### On Linux (2026-12-04)

`build\measure\vuplace-linux.ps1` carried the working tree into the WSL clone
and built `build/linux-clang-module` with it (only `vu_interp.cpp` and
`profile.cpp` compiled again); `vuplace-linux.sh` there (22:39 to 23:01 UTC, half
the processors) ran the first session whole from 0.7's Linux check folder as
released, from a twin of it with that runtime, and from 0.6's check folder, two
rounds in turns. Its first start ran no session: started by `wsl.exe` itself, the
script had no `PS2N_BIOS`, which `wsl.ps1 -Bios` sets; it now sets it.

| Runtime | Round 1 | Round 2 |
|---|---:|---:|
| 0.7's, as released | 205 s | 205 s |
| 0.7's with the change | 204 s | 204 s |
| 0.6's, as released | 212 s | 212 s |

- **Every run was the session** at every fingerprint, with the same 41,554,654,904
  EE cycles, 58.57% of them interpreted.
- **On Linux 0.7 was not the slower:** its first session took 3% less than
  0.6's. The change leaves it so, a second less.
- **The function lies where it is pinned** there too, 48 bytes past a 64-byte
  boundary. Its loop is laid out otherwise than on Windows: the block the
  alignment puts on a 32-byte boundary is the dispatch (`cmp $0x56` onwards),
  and the step to the next comes just before it, so that the hot 32 bytes lie
  in two windows of one cache line. A plain compile of the file there (no
  profile, no link-time optimization) has `.p2align 5` before the dispatch:
  the attribute holds; which block it falls on is the layout's.

### Compiled play, with the change and without (2026-12-04)

The change moves no code that compiled play runs, but it moves code after the
interpreter, as any change does, and with the profile's change it is a runtime
of other places. `time-turns.ps1 -Rounds 6 -Mark T77` (23:01 to 23:24 UTC,
alone on the computer): 0.7's released runtime (`rel07`, put aside from the
release tree, the download's to the byte) against the trial tree's final build
(`fin`), on the four measurement copies of `kit75`, the VU thread on, in turns:

| Game | 0.7's | With the change | The change against 0.7's (standard error) |
|---|---:|---:|---:|
| Jak and Daxter | 32.23 s | 32.31 s | +0.27% (0.79) |
| Gran Turismo 3 | 18.77 s | 18.81 s | +0.21% (0.35) |
| Agent Under Fire | 21.04 s | 21.08 s | +0.18% (0.14) |
| Killzone | 31.43 s | 31.32 s | −0.35% (0.26) |

- **No difference beyond the spread** in any game: compiled play takes as long
  with the change as without it.
- **Every run was the session** at every fingerprint, but Agent Under Fire's,
  which part from it with the VU thread on, as they always have (ADR 0051).

### The tests (2026-12-04 and 2026-12-05)

With the change and the profile's lists, built and tested (`build\measure\tests-77.ps1`,
`tests-77-linux.ps1`, 23:24 to 00:02 UTC), none skipped:

| | Tools | Release tree | Development tree |
|---|---|---|---|
| Windows | 4 passed | 1,357 passed, 11 disabled | 1,367 passed |
| Linux (WSL 2, Ubuntu 22.04) | 4 passed | 1,356 passed, 11 disabled | 1,367 passed |

The eleven disabled are the comparisons of `dma/vif/stcycl`, disabled with a
runtime built with link-time optimization, as before.

### The maintainer's answers (2026-12-05)

"1. Yes 2. Yes 3. No 4. For now, yes 5. Yes" (ADR 0077): the change committed and
pushed, the date asked first; their folders given its programs after the commit;
no release of its own; the speed work stopped here for now; the trial copies and
0.6's release files deleted.

**Deleted** (09:26 UTC), after a look at what each held:
- **On Windows,** 9.2 GB: the trial trees `build\measure\tree-p06`, `tree-p07` and
  `tree-s06`; `build\measure\first07` and `gt3sys`; in `build\measure\vuplace` the
  runtimes and twins, its logs and the runs' outputs kept; the nine twins of this
  step in `kit75` (`*-t-rel07`, `*-t-fin`, `gt3-asis-p-gt3sys`), the folders they
  were linked from found whole afterwards; the 43 run folders of the first look
  and of this step (`first07*`, `vuplace-*`, `p77a-*`), the 27 profiles that were
  only there kept first in `build\measure\profiles-77a`; and of
  `build\release\0.6` all but its logs, which held no session and no memory card.
- **Inside WSL,** 3.3 GB: this step's twin and its six run folders, and of
  `build/release/0.6` all but its logs and its pace record, as 0.5's were kept.
- **Kept:** the scripts, the logs, the profiles; 0.6's profiles of play; the
  timing twins of 0.7's release in `kit75` (`*-release`, `*-stock`).

### Committed, and the maintainer's folders given its programs (2026-12-05)

- **Committed and pushed** as `a8b2479`, 09:55 UTC.
- **Their PS2Native folders** made again from it: on Windows by
  `update-games.ps1` (its `build` and `kit` parts, 09:56 UTC), inside WSL by
  `update-games.sh` (09:58), their licences naming `a8b2479`. Inside WSL the
  clone first had copies the session's own syncs had written into it (`wsl.ps1
  -Sync tree`), all of them committed since: given back, so that `-Sync commit`
  could move it. `build/PS2Native` holds no games.
- **Their eight game folders** given its programs by that folder's wizard and
  checked (`saves,update,remake,check,again`, 09:56 to 09:58 UTC). Each folder's own
  compile translated its code again, found nothing to compile ("the 139 files
  are as they were", Gran Turismo 3's) and linked its four modules again, in 3 to
  13 s: the recompiler is 0.7's code, but the trial builds had linked it anew,
  and the folders take the programs' bytes as what tells them to look.
  - **The start of a session,** run again with the new programs, was the
    session at every fingerprint compared (18 of 18) in the six folders that
    have one, each interpreting what it interpreted at 0.7's update (54,009,560
    and 117 EE cycles in the two Agent Under Fire folders, 111 in the other four).
  - **Asked again,** the wizard found every folder up to date and changed
    nothing; the memory cards are the bytes they were.
  - **Counting once more:** no game's code was compiled again: Primal's and SSX
    Tricky's still count once more after their next session of 3 minutes, as
    before.

## PCSX2's own work on the CPU thread (ADR 0078)

The maintainer's words of 2026-12-05: "We need to improve gameplay speed, since
the games are compiled it's supposed to run faster than PCSX2. See how can we
improve. If needed, create patches to improve PCSX2 logic." The session put a
plan to them, which they approved; ADR 0078 has how the words are read.

### What the research for the plan found (2026-12-05)

- **The CPU thread sets the pace on both sides.** Its processor time in 0.7's
  timing, stock against compiled: Jak and Daxter 33.0 and 31.4 s, Gran Turismo 3
  16.8 and 17.0, Agent Under Fire 23.6 and 17.7, Killzone 31.9 and 30.2
  (`build\measure\logs\t-*-R07-*.log`).
- **Half of it is PCSX2's own code** (`profiles-75e`, seconds of the compiled
  runs, Jak and Daxter, Gran Turismo 3, Agent Under Fire, Killzone):

  | Part | Jak | GT3 | AUF | KZ |
  |---|---:|---:|---:|---:|
  | The game's compiled code (EE / IOP) | 9.2 / 3.3 | 4.9 / 2.1 | 6.7 / 1.3 | 15.7 / 3.4 |
  | PCSX2's event test, inlined into `ps2n::ee::eventTest` | 3.0 | 1.8 | 1.2 | 2.0 |
  | Sound, `isa_avx2::spu2Mix` | 2.3 | 2.6 | 3.3 | 3.4 |
  | VIF1 and the hand-off to the VU thread | 6.1 | 0.9 | 2.9 | 0.8 |
  | Films, `isa_avx2::IPUWorker` | – | 2.1 | 0.7 | 1.6 |
  | The C runtime's copies (`_NLG_Return2` is memcpy's region of vcruntime140) | 2.1 | 0.7 | 0.7 | 1.3 |
  | Waiting for the VU and GS threads | 0.1 | 1.2 | 2.6 | 0.5 |
  | All | 33.6 | 19.4 | 21.2 | 32.5 |

- **The hand-off to the VU thread is cross-thread traffic.** `MTVU.h` keeps the
  VU thread's read cursor, the EE thread's write cursor and the work semaphore
  on one cache line; the VU thread moves its cursor after every word it reads,
  the EE thread its own after every item it writes, and signals the semaphore
  after each (`common/Threading.h:200`, 1.9 s of Jak and Daxter's run on that
  line). In stock PCSX2's profile, where its parts are apart, the calls that talk
  to the VU thread are 56% of that work.
- **The mixer** is scalar but for the reverb's resampler: per voice per sample,
  IRQ tests (12% of it), voice gates (10-12%), interpolation (8-17%), the block
  header's read (5-8%); the reverb's 14 `%` a sample (7%).
- **The event test's hottest block** (`R5900.cpp` 437-452, 12-16% of it) turns
  the IOP's distance into EE cycles with a float multiplier that is exactly 8.0.
- **Agent Under Fire waits 12% of its run,** twice what it waits under PCSX2's
  recompilers.

### Tools (2026-12-05)

- **Trial changes to PCSX2's code from a folder of their own:**
  `PS2N_PCSX2_TRIAL_PATCHES` (`cmake/ps2n-inject.cmake`), applied by
  `cmake/ps2n-pcsx2-patches.cmake` after the kept ones and exactly as they would
  be, named `trial:<name>` among the changes; `build.ps1 -Pcsx2Trial`,
  `build.sh --pcsx2-trial`; refused with PCSX2's code as it is, for a name of a
  kept change, or for one that says the stock tree is built with it. `kit.ps1`
  and `kit.sh` refuse a tree that has one. `runtime-profile.ps1` and
  `runtime-profile.sh` always give their count tree the folder, "none" by
  default, since a tree remembers it: a release's profile is never counted with
  a trial's changes; they say which changes they counted with.
  `time-turns.ps1` writes down each side's changes (its runtime's `-help`, asked
  in its first twin, which has the folder's DLLs).
- **The profile names who waits and who copies, on Windows** (`host/profile.cpp`):
  for a sample outside the host's own image, the top 24 words of the CPU
  thread's stack are copied while it is held (`ReadProcessMemory`, which
  allocates nothing and fails instead of faulting); after the run the first one
  that is an address in the host's code just after a call names the caller
  (function, file and line). A new section of `profile.txt`, as Linux's has had.
- **`game.ps1 -Sync`, `-SyncAgainst`:** a run's sync points written, and another
  run held to them at every one (`ps2n-host -sync`, `-sync-against`).
- **The gate** (`build\measure\same-78.ps1`): a candidate runtime held to a
  baseline on the four timed sessions: the sessions whole, VU1 on the CPU thread,
  drawn, the sound and the pictures fingerprinted every 300 frames, every line
  the same; the first 600 frames sync point for sync point; the candidate with
  the VU thread on the session at every fingerprint (but Agent Under Fire).

### The profile of play and the patched files (2026-12-05)

The profile names a function of internal linkage by the path it was compiled
from. A patched file is compiled from a copy in its tree (`ps2n-pcsx2/src`), so
its static functions are named by the count tree's path, which no other tree
compiles them from: they get no counts, in a release too. In 0.7's profile
(`build\pgo\runtime-windows.profdata`, 5,239 functions, 1,285 named by path) one
function is named so: `FullscreenUI_Settings.cpp`'s static initializer. The
functions of `Vif.cpp` and `Vif_Codes.cpp`, which patch 0001 changes, have
external linkage, named without a path. So today nothing is lost. A patch to a
file with hot static functions (the event test's `_cpuTestInterrupts`,
`_cpuTestTIMR`; the counters' `psxRcntSync`) would lose them: the candidates are
screened first as stock PCSX2 is built, without a profile, and then timed with
profiles made anew; if those lose what the screen gained, a path for the copies
that is the same in every tree goes to the maintainer.

### The first candidates (2026-12-05)

Written as trial patches (`build\measure\pcsx2-trial`), each applied to the
original file in a repository with `* text eol=lf`, as the build applies them:

- **0003, the hand-off** (`MTVU.cpp`, `MTGS.cpp`): the VU thread's ring cursors as
  file-scope variables, each on a cache line of its own (`vu1Thread` is the only
  `VU_Thread`; the private members are left unused); the read position the EE
  thread loaded last kept, and used where it shows the room. The VU thread only
  moves its read position on and never past the writer, so an older one shows
  less room than there is: where it shows enough a fresh load would too. It is
  forgotten when the writer wraps. The same in `GenericStall` for the GS thread's
  ring, whose writer only moves on and whose reader a reset only moves up to the
  writer.
- **0004, the event test and the counters** (`R5900.cpp`, `R3000A.cpp`,
  `IopCounters.cpp`, `Counters.cpp`): the IOP's distance in integers where every
  value of the float expressions is an integer below 2^24 (the PS2's IOP clock, a
  distance of at most 2^20 IOP cycles, `EEsCycle` within 2^23), the floats
  elsewhere; a shift for a counter rate that is a power of two.
  `build\measure\eventtest-check.cpp` holds both paths to the floats.

### The first batch (2026-12-05)

`build\measure\m78-a.ps1`, on the hidden desktop, at below-normal priority; it
waited from 11:17 to 11:23 while Primal was played.

- **Patch 0004's check:** the integer paths and the float expressions gave the
  same value at all 11,534,346 points of the domain's edges and at 10^10 random
  points; the counters' shift and division at 7 x 10^8 points. None differed.
- **The screen's tree** (`build\measure\tree-s78`, built as stock PCSX2's is:
  link-time optimization, no profile of play, PCSX2's code with
  `patches\pcsx2`'s two changes): 224 s from nothing; with a trial set given or
  taken away, 23 to 25 s, ThinLTO's cache keeping what did not change. Trial
  runtimes are cheap; their timings are not.
- **The profiles** (`build\measure\profiles-78a`, the VU thread on, built so):
  the CPU thread's samples by kind, game's code / IOP's code / runtime / PCSX2's
  core / the system:

  | Game | Compiled EE | IOP | Runtime | Core | System |
  |---|---:|---:|---:|---:|---:|
  | Jak and Daxter (36.8 s) | 26.2% | 8.8% | 17.4% | 35.3% | 7.3% |
  | Gran Turismo 3 (20.3 s) | 23.0% | 10.1% | 18.3% | 36.7% | 11.8% |
  | Agent Under Fire (24.2 s) | 27.3% | 5.4% | 9.4% | 34.3% | 23.6% |
  | Killzone (34.0 s) | 46.8% | 9.9% | 13.3% | 23.1% | 6.0% |

  Agent Under Fire's CPU thread is in `NtWaitForSingleObject` 19.5% of its run
  (Gran Turismo 3's 6.3%): there it waits for another thread a fifth of the
  time, and that thread sets its pace. Built without a profile of play the mixer
  calls `V_VolumeSlide::Update`, `V_ADSR::Calculate` and `DoReverb` instead of
  having them inline: with them the mixer is 7% of Jak and Daxter's thread,
  14% of Gran Turismo 3's, 15% of Agent Under Fire's, 11% of Killzone's. The
  event test (`RunEventTest`, PCSX2's inline) is 6.8% and 8.9% of Jak and
  Daxter's and Gran Turismo 3's; films (`IPUWorker`) 9.5% of Gran Turismo 3's.
  In Jak and Daxter the hand-off to the VU thread is 12.7%: the locked add after
  each item (`common/Threading.h:200`) 4.7% after `VifUnpack` alone, waiting for
  room (`ReserveSpace`, its two loads of lines the VU thread writes) 3.3%.
- **The callers' section came out empty:** every place "an address in no
  module". The symbol handler was released before the section was written
  (`SymCleanup` in `host/profile.cpp`); it now goes after it. The profiles are
  made again in the next batch.
- **The gate, patches 0003 (the hand-off) and 0004 (the event test), each
  against the tree without it:** the four sessions whole the same in every
  fingerprint line, sound and pictures included; their first 600 frames the
  same at every sync point (1,779,893 to 4,923,422 a game); with the VU thread
  on, Jak and Daxter, Gran Turismo 3 and Killzone the session at every
  fingerprint. Both passed.
- **The screen** (S78a, 10 rounds in turns, the VU thread on, the three
  runtimes built as stock PCSX2's is; seconds from the first frame to the
  last, the change against the tree without it):

  | Game | Without | 0003, the hand-off | 0004, the event test |
  |---|---:|---:|---:|
  | Jak and Daxter | 35.08 | 33.07: −5.72%, 12.7 standard errors | 34.85: −0.67%, 2.5 |
  | Gran Turismo 3 | 19.77 | 19.46: −1.59%, 13.2 | 19.69: −0.42%, 5.2 |
  | Agent Under Fire | 23.99 | 23.39: −2.50%, 23.2 | 23.82: −0.70%, 2.4 |
  | Killzone | 32.86 | 32.97: +0.34%, 1.7 | 32.97: +0.35%, 1.5 |

  The hand-off: the CPU thread's processor time in Jak and Daxter 34.43 s to
  32.48, the VU thread's 25.87 to 23.50, the GS thread's 21.60 to 21.00: the VU
  thread is spared the line moves as well. Killzone, where VIF1 is 0.8% of the
  thread, is no faster: each change +0.3% against the tree without it, under
  two standard errors, and +0.01% against the other. The event test gains under
  the 1% that two builds of the same source can differ by (ADR 0077): a second
  pair of builds, or the lines it changes seen gone from the profile, before it
  is put to the maintainer.

### The profile of play and local functions (2026-12-05)

Checked on a small file with the toolchain's clang 22.1.3: the runtime is
counted with IR-level instrumentation (`-fprofile-generate`), and a function of
internal linkage is named in the profile by the full path its file was compiled
from (`...\MTGS.cpp;?GenericStall@MTGS@@YAXI@Z`); `-ffile-prefix-map` does not
change that. A function marked `__forceinline` is put inline before the
counting, so its counts are its caller's: the mixer's helpers (into
`isa_avx2::spu2Mix`) and the event test's `TESTINT` family (into
`_cpuEventTest_Shared`) keep them in a patched copy. What loses them in a tree
other than the one counted is a patched file's own local function not put
inline: `MTVU_Unpack` and MTGS's (patch 0003), `IopCounters.cpp`'s
`psxRcntSync` and its neighbours (patch 0004). LLVM has options that name such
functions without the path, or without part of it
(`-static-func-full-module-prefix`, `-static-func-strip-dirname-prefix`, given
with `-mllvm`); a path for the copies that is the same in every tree is the
other way. Either changes how a release is built: for the maintainer, if the
timed pairs show it matters.

### The VU thread's ring used to 1 MB or 256 KB (2026-12-05)

Trial 0008, on top of 0003: `ReserveSpace` wraps the EE thread to the ring's
start at 1 MB or 256 KB instead of PCSX2's 16 MB (`build\measure\m78-c.ps1`).

- **256 KB failed the gate:** with the VU thread on, Jak and Daxter's run and
  Killzone's ended in an access violation, after 8 and 17 seconds.
- **1 MB passed the gate, then one of its ten timed runs of Jak and Daxter
  ended the same way.** Timed against 0003 alone (S78c, built from the same
  sources): Jak and Daxter +8.14% (9.7 standard errors, nine runs), its CPU
  thread waiting for room; Gran Turismo 3 −0.76% (1.4), Agent Under Fire
  −2.89% (2.4), Killzone +0.35% (2.4). Not kept.
- **Why it fails: PCSX2's room test, not 0003's.** The VU thread publishes its
  read position when it has finished an item, so it reads as the start of the
  ring while it carries out the first item there. If the EE thread writes a
  whole lap meanwhile, it wraps to the start, finds the read position equal to
  its write position, which `WaitOnSize` takes for an empty ring, and writes
  over the items the VU thread has not read. 0003's kept read position takes no
  other decision than a fresh load would: here the fresh load is the same 0.
  The smaller the ring, the shorter the item the VU thread need be held up on:
  at 16 MB it would take the VU thread held up while 16 MB went in. PCSX2's
  comment over that test ("there is a bug somewhere in the queue pointer
  management. It creates a deadlock/corruption in SotC intro") may be this.
  For the maintainer: a defect of PCSX2's to report if they wish (ADR 0010);
  nothing PS2Native carries makes it likelier.
- **The profiles of 0003 with the profiler mended** (`build\measure\profiles-78c`):
  in Jak and Daxter the room test (`ReserveSpace`) fell from 3.3% of the CPU
  thread to 0.5%; the locked add after each item is still 4.7%, 3.7% after the
  unpacks alone. Trial 0010 kicks the VU thread once for the data items before
  an execute instead (`hand-kick`), and all the same after a wrap and every
  256 KB, so that it never leaves the VU thread asleep at the ring's start for a
  lap.

### Who waits and who copies (2026-12-05)

The profiles of 0003's runtime with the profiler's callers mended
(`build\measure\profiles-78c`, the VU thread on):

- **Agent Under Fire** waits 22.7% of its CPU thread in
  `NtWaitForSingleObject` at the vsync (the caller the stack names is
  `Patch::ApplyVsyncPatches`, which runs there), and its GS thread is busy 15
  of its 24 seconds: the GS thread and the GPU hold it back, not the CPU
  thread's work, which is why it gains least from what the CPU thread is spared.
- **Jak and Daxter** copies 4.0% of its CPU thread into the VU thread's ring,
  the unpacks' data (`MTVU.cpp`, `Write(data, size)`); 1.4% in the scratchpad's
  DMA (`_SPR1chain`), 0.9% into the GS thread's ring (`CopyGSPacketData`, in
  `Gif_Unit.h`, a header). Trial 0011 asks for the VU thread's ring 4 KB ahead
  of the writer (`hand-pref`), each line once: every line it writes was last
  written 16 MB of traffic before.

### The mixer's candidates (2026-12-05)

Written as trial patches 0005 to 0007, and 0099, which measures the mixer and
is never kept (`build\measure\pcsx2-trial\mix-*`):

- **0005** (`Reverb.cpp`): the reverb's 14 indexes a sample by Lemire, Kaser and
  Kurz's remainder, a multiplication instead of a 32-bit division, M worked out
  again only when a core's area changes size. Its check
  (`build\measure\revb-check.cpp`, inside WSL): the remainder at 2,101,000,909
  points (every divisor at the edges and powers of two, random ones), the
  indexes against PCSX2's `RevbGetIndexer` at 999,999,896 points of the whole
  domain; none differed.
- **0006** (`Mixer.cpp`): each core's IRQ enable and address read once a mix and
  passed down, instead of loaded again after every store to a voice. Nothing a
  mix does writes them: only the IOP's writes to the SPU2's registers do,
  between mixes.
- **0007** (`Mixer.cpp`, after 0006): the voice two on prefetched while one is
  mixed, every cache line of it; `V_VolumeSlide::Update` called only where the
  slide is on (built without a profile of play it is not put inline: 98 calls a
  sample).
- **0009** (`IPU/yuv2rgb.cpp`), the films' colour conversion two rows at a time
  in AVX2's halves: its check (`build\measure\yuv-check.cpp`) held it to the
  SSE2 version byte for byte on 2 x 10^7 macroblocks; none differed.
- **The gate, 0005 to 0007 with 0099** (`mix-all`, against the tree without
  them): passed in the four games, the sound's fingerprints included.
- **The mixer's time, measured** (`build\measure\mix-78b.txt`: patch 0099 adds
  up the time stamp counter's ticks each `spu2Mix` takes, and counts what the
  mixes had to do; each set on the four sessions, the VU thread on, three rounds
  in turns; ticks a mix, the change against 0099 alone):

  | Game | 0099 alone | 0005 | 0006 | 0005 and 0006 | 0005 to 0007 |
  |---|---:|---:|---:|---:|---:|
  | Jak and Daxter | 1361.9 | −1.4% | −0.2% | −1.2% | +5.4% |
  | Gran Turismo 3 | 1337.7 | −1.5% | −0.8% | −2.6% | +2.5% |
  | Agent Under Fire | 1448.9 | −1.3% | −1.2% | −2.9% | +2.5% |
  | Killzone | 1369.6 | −0.4% | +0.4% | −0.3% | +6.2% |

  The rounds agree within a percent. What the mixes had to do: of the 48 voices,
  4.8 were on in an average mix in Jak and Daxter, 9.5 in Gran Turismo 3, 25.4
  in Agent Under Fire, 11.1 in Killzone; every mix ran both cores' reverb, which
  wrote nothing in Jak and Daxter (its effects off); IRQs were enabled only in
  Gran Turismo 3, for core 1, in 56% of the mixes. So the mixer's time is the
  bookkeeping of the voices that are off, which PCSX2 carries out at every
  sample (their addresses move on, their blocks' headers are read, the IRQ
  address is tested), more than the arithmetic of those that sound: 0007's
  prefetches cost more than they save, in every game, and it is dropped. 0005
  and 0006 save 0.3 to 2.9% of the mixer, a tenth to four tenths of a percent of
  a run, and go to the screen as one set (`mix-k2`).

### The screen of the candidates left (2026-12-05)

`build\measure\m78-e.ps1`: eight runtimes built from the same sources at the
same time, as stock PCSX2's is (link-time optimization, no profile of play):
the base; 0004 again (a second pair of builds for the event test); 0009, the
films' colour conversion; 0005 and 0006, the mixer; 0003, the hand-off; 0003
with 0010, the kick deferred; 0003 with 0011, the ring asked for ahead; and the
IOP provider's last block remembered, a change of PS2Native's own
(`runtime/iop_provider.cpp`, `build\measure\iop-last-block.diff`: the block
the provider's loop went on at last is used again while no block has been
thrown away since, instead of Find's two tables), applied for its build and
taken back.

- **The gate, 0009 and the IOP's last block, each against the base:** the four
  sessions whole the same in every fingerprint line, sound and pictures
  included; the first 600 frames the same at every sync point; with the VU
  thread on, Jak and Daxter, Gran Turismo 3 and Killzone the session. Both
  passed.
- **The first try of the screen left the base out:** the sides went to
  `m78-e.ps1` through `hidden.ps1 -Arguments` in single quotes, which reached it
  as part of the value, so that the first side was named `'base` and found no
  runtime (and the screen's list had shared a name with the `-Sides` parameter,
  which PowerShell does not tell apart by case: mended). Its ten rounds of Jak
  and Daxter still held the hand-off's three to each other: 0003 with 0010, the
  kick deferred, +0.47% against 0003 alone (1.4 standard errors); 0003 with
  0011, the ring asked for ahead, +2.38% (4.9). Neither is kept. Why the
  deferral gains nothing was not measured; likely, a VU thread kicked less often
  finds its ring empty and goes to sleep more, and the kick that wakes it then
  calls the kernel. The prefetches cost more than they save. The
  screen was stopped there (its own processes alone) and run again with six
  sides, the base among them (`build\measure\m78-e-screen.ps1`).
- **The screen** (S78e, six runtimes, ten rounds in turns, the VU thread on;
  each change against the base built with it):

  | Game | 0004 again | 0009 | 0005 and 0006 | 0003 | the IOP's last block |
  |---|---:|---:|---:|---:|---:|
  | Jak and Daxter | +0.11%, 0.2 | +0.04%, 0.1 | −0.34%, 0.6 | −5.47%, 6.8 | −0.10%, 0.1 |
  | Gran Turismo 3 | −0.17%, 0.4 | −0.43%, 1.0 | −0.98%, 1.7 | −0.13%, 0.1 | +0.47%, 0.7 |
  | Agent Under Fire | −0.92%, 1.8 | −1.26%, 2.3 | −0.37%, 0.4 | −0.91%, 0.8 | +1.52%, 1.8 |
  | Killzone | −0.03%, 0.0 | −1.17%, 4.4 | −1.14%, 3.7 | −1.11%, 3.1 | −0.17%, 0.5 |

  (the second figure: standard errors). Its standard errors are two to four
  times the first screen's, and in Killzone three unrelated changes (0009, the
  mixer's, 0003) all came out at −1.1%, the same to within 0.06% of each
  other, against a base, 0004 and the IOP's change also the same as each other:
  where the linker put things in each build (ADR 0077) more than what each
  change does.
  - **0003, the hand-off:** −5.5% in Jak and Daxter for the second time (S78a:
    −5.7%); no game slower in either screen. Kept for the pair.
  - **0004, the event test:** the second pair of builds does not repeat the
    first's gains (−0.4 to −0.7% then, beyond two standard errors in three
    games; now none). Not kept.
  - **0009, the films' colour conversion:** beyond two standard errors in two
    games, no game slower; byte for byte the SSE2 version's. Kept for the
    pair; its gain is probably smaller than the screen shows.
  - **0005 and 0006, the mixer:** measured directly at 0.3 to 2.9% of the
    mixer, a tenth to four tenths of a percent of a run, under what a screen
    tells apart. Not kept: not worth carrying.
  - **The IOP's last block remembered:** no gain anywhere, slower than the
    others in Agent Under Fire. Not kept.
- **Next:** the pair built as a release's runtime is, each side with its own
  profile of play: the base against 0003 and 0009 (`kept1`), with stock PCSX2
  as a third side (`build\measure\m78-d-kept1.ps1`).

### The pair, built as a release's runtime is (2026-12-05)

`build\measure\m78-d.ps1 -Set kept1`: each side's profile of play made from its
own sources (`runtime-profile.ps1` with `-Pcsx2Trial`, in a count tree of the
measurement's own, `build\measure\count78`: 523 s and 309 s), each use tree
built with its profile (237 s and 68 s); the base, patches\pcsx2's two
changes alone, against `kept1`, 0003 and 0009; stock PCSX2 v2.9.198 as the
release's timing has it for a third side (its VU thread on). Ten rounds in
turns (S78dkept1; the first try stopped at `time-turns.ps1`'s mark, which takes
letters and digits only):

| Game | Base | kept1 | Stock | kept1 against the base | The base, times stock's time | kept1, times stock's time |
|---|---:|---:|---:|---:|---:|---:|
| Jak and Daxter | 32.86 | 31.15 | 34.25 | −5.17%, 9.3 standard errors | 0.959 | 0.909 |
| Gran Turismo 3 | 18.61 | 18.10 | 18.32 | −2.76%, 9.5 | 1.016 | 0.987 |
| Agent Under Fire | 20.85 | 20.35 | 26.77 | −2.37%, 9.6 | 0.779 | 0.760 |
| Killzone | 31.08 | 30.63 | 33.09 | −1.43%, 5.8 | 0.939 | 0.926 |

The base gives 0.7's figures again (0.95, 1.01, 0.78, 0.94). With the two
changes compiled play is faster than stock PCSX2 in all four games, Gran
Turismo 3 among them, which was 1% behind. The profile of play keeps what the
screens gave, and more in three games: the local functions of the patched files
that lose their counts (`MTVU_Unpack`, MTGS's) cost nothing that shows.
Processor time of the CPU thread, base and kept1: 32.12 and 30.53 s, 17.08 and
16.53, 17.55 and 16.32, 29.95 and 29.52; of the VU thread in Jak and Daxter
26.51 and 24.30.

### The tests with 0003 and 0004 (2026-12-05)

The two changes kept, as trial patches (`kept1`: 0003, and 0009, which would be
number 4 in `patches\pcsx2`), given to each tree, its tests run, and the tree
built again without them (`build\measure\tests-78.ps1`, `tests-78-linux.ps1`):

| Tree | Windows | Linux, under WSL 2 (Ubuntu 22.04) on the development computer |
|---|---|---|
| Development | 1,367 of 1,367 passed | 1,367 of 1,367 passed |
| The one a release is made from | 1,357 of 1,357 passed, the eleven comparisons disabled | 1,356 of 1,356 passed, the eleven disabled |

None skipped. The two patches as they would stand in `patches\pcsx2`, numbered
3 and 4, with their headers: `build\measure\pcsx2-trial\final`.

### PCSX2's thread pinning (2026-12-05)

`EmuCore/EnableThreadPinning`, PCSX2's own setting, which PS2Native never sets:
PCSX2 puts the EE, VU and GS threads on one processor each, the first of the
fastest cores in its list. Given to a side by `time-turns.ps1`
(`+arg:Pcsx2Setting:EmuCore/EnableThreadPinning=true`; its `arg:` values now
take `/` and `=`). Both sides' runs say so in their log: "EE thread is on
processor 0 (0x1)", the VU thread on 2, the GS thread on 4. Timed in
`build\measure\m78-p.ps1` (S78p): stock PCSX2 without and with it, and kept1's
runtime without and with it.

The four sides in turns, 19:39 to 21:00 UTC, ten rounds, the maintainer's four
timed sessions, every side with VU1 on PCSX2's VU thread: stock PCSX2 v2.9.198
built as its releases are, and the pair's `kept1` runtime on the `kit75`
copies. Seconds, the means of ten rounds:

| Game | Stock PCSX2 | Stock, pinned | Compiled | Compiled, pinned | Pinning, stock PCSX2 | Pinning, compiled |
|---|---:|---:|---:|---:|---:|---:|
| Jak and Daxter | 33.95 | 34.90 | 31.04 | 32.32 | +2.82%, 5.0 standard errors | +4.13%, 7.4 |
| Gran Turismo 3 | 18.34 | 19.33 | 18.12 | 19.50 | +5.45%, 7.1 | +7.64%, 13.1 |
| Agent Under Fire | 26.86 | 27.73 | 20.47 | 20.99 | +3.20%, 10.9 | +2.54%, 5.3 |
| Killzone | 33.16 | 34.95 | 30.61 | 32.02 | +5.41%, 14.7 | +4.59%, 9.9 |

- **Pinned, every game takes longer, on both sides.** The three threads'
  processor time does not rise with it (Jak and Daxter's CPU thread 33.21 and
  32.51 s on stock PCSX2, 30.35 and 29.93 s compiled): what is added is time
  the threads spend not running. Why is not looked into.
- **Not put to the maintainer as a setting:** PS2Native keeps PCSX2's default,
  off. Every run was the session at every fingerprint, but Agent Under Fire's,
  whose runs with the thread on do not repeat (ADR 0051).

### The maintainer's answers (2026-12-05)

"1. Yes 2. Yes 3. Yes 4. Yes, we need to update README and website" (ADR
0078, "The maintainer's answers"): 0003 and 0009 carried as `patches/pcsx2`'s
0003 and 0004, their headers as drafted in `build\measure\pcsx2-trial\final`
(the trials' diffs, byte for byte); committed and pushed with version 0.8;
0.8 made as 0.7 was (ADR 0079), and after it is published their folders given
its programs and the website and the README moved to it.

### The ring's defect on PCSX2's own code, and reported (2026-12-06)

The maintainer reported the defect of the VU thread's ring to PCSX2 themselves on
2026-12-06, in their own words (its issue 15292), with a way to see it: MTVU.h's
`buffer_size` at 256 KB, MTVU on. Asked, the session tried that on PCSX2's own
code (`build\measure\ring-stock.ps1`, 00:26 to 00:35 UTC): a copy of the
submodule's source, `build\measure\pcsx2-ring`, with that one line changed and
the submodule untouched, built as stock PCSX2's tree is (none of PS2Native's
changes but the one that only lets it compile; link-time optimization, no
profile) in `build\measure\tree-ring`; Jak and Daxter's and Killzone's timed
sessions run on PCSX2's own recompilers with its VU thread on, from twins of
`kit75`'s folders.

- **Every run crashed** with an access violation in the games' first seconds:
  Jak and Daxter's three after 10 to 11 s of the clock, Killzone's three after
  17 s.
- **The condition, seen:** a line added to the copy's `ReserveSpace`, where the
  EE thread wraps to the ring's start, says when the VU thread's published read
  position is 0 there. Built again and run twice more for each game, it said so
  15 and 6 times in Jak and Daxter's runs and 14 and 12 times in Killzone's,
  and each run then crashed the same way.
- **The ring as PCSX2 has it, 16 MB:** the same sessions on stock PCSX2 built
  the same way, its VU thread on, ten runs each the evening before (0.8's
  timing), were the session at every fingerprint.
- **The logs:** `build\measure\ring-stock-report.log` and `ring-stock.log`, and
  each run's in `build\measure\logs\ring-*`.

## 0.8 (ADR 0079)

0.8 is ADR 0077 and ADR 0078 for users. Made as docs/development.md has it ("A
release"); its notes go to the maintainer before it is published.

### Made and tried (2026-12-05)

The version was committed and pushed with ADR 0078's two changes and records as
`d410161` (20:27 UTC). Every part ran from that commit, the tree differing from
it in no file:

- **Windows:** `release.ps1 -Parts
  first,training,profile,build,test,kit,unpacked,earlier` on the hidden desktop,
  21:00 to 21:34 UTC, once the pinning timing above was done
  (`build\measure\release-08-a.ps1`).
- **Linux:** inside WSL `release.sh` with the same parts, 21:01 to 21:38
  (`release-08-linux.ps1`). Its clone had first to be given back to its commit
  (`build\measure\wsl-clone-clean.sh`): ADR 0078's tests had carried the
  Windows tree's files into it with `-Sync tree`, all of them in `d410161`
  since, and a stray `t.ll` with them, and the sync of a commit refuses a clone
  with changes of its own.
- **The logs** are in `build\release` (`release-0.8a.log`),
  `build\release\0.8\logs`, `build\wsl` (`release-0.8.log`) and, inside WSL,
  `build/release/0.8/logs`.

**The training folders,** seven on each system (on Windows `kit75`'s four and
`kit15`'s `primal`, `jakfirst` and `gt3first`; inside WSL `build/kit-measure`'s
seven), were brought up to date by the wizard of a first PS2Native folder made
from the tree, and their own `ps2n-remake --before-play` compiled nothing.
Inside WSL each found "nothing new" (1 to 6 s). On Windows each said "new code
met", translated its code again, found every file as it was ("Nothing to
compile: the 185 files are as they were", Jak and Daxter's) and linked its four
modules again, of the same sizes (3 to 9 s); the copy of 0.7's folder below did
the same. They looked again because 0.8's recompiler differs from 0.7's in its
link's time stamp alone, three bytes of its header: ADR 0077's trial builds
linked it anew in the shared tools tree on 2026-12-04 (20:44 UTC), and a
folder's own compile looks again whenever its tools' bytes change
(`wizard/pipeline.cpp`, `work\compiled-from.txt`), as the maintainer's folders
did at ADR 0077's update. Inside WSL 0.8's recompiler is 0.7's, byte for byte.
A game made with 0.7 on Windows does the same when brought up to 0.8: a few
seconds, nothing compiled.

**The runtime's profile of play,** PCSX2's code counted with its four changes,
from the same seven training runs as before:
- **Windows:** 501 s; 5,239 functions.
- **Linux:** 648 s; 4,898 functions.
- **Every training run of a session** was the session at every fingerprint
  compared, on both systems: 216 over 10,800 frames, 186 over Killzone's whole
  session, and 60 over 3,000 frames of the first sessions. Primal's boot ran its
  3,000 frames.
- **The release trees** were built with the new profiles: 89 s on Windows, 90 s
  on Linux. The profiles before are kept beside them
  (`build\pgo\runtime-windows-before-0.8.profdata`,
  `build/pgo/runtime-linux-before-0.8.profdata`).

**The tests,** none skipped:
- Windows' release tree, 1,357 of 1,357;
- Linux's release tree, 1,356 of 1,356; its development tree, 1,367 of 1,367;
- the tools' unit tests, 4 of 4 on each;
- in the release trees the eleven comparisons of `dma/vif/stcycl` are disabled
  and did not run, as before. Windows' development tree ran its 1,367 with the
  two changes as trials (ADR 0078, "The tests with 0003 and 0004").

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.8-windows-x64.zip` | 115,515,479 | `37fca8291e2818a5037a44ecbc82fb7d6451b8b8cc029f7465e24a221ed4346d` |
| `PS2Native-0.8-linux-x64.tar.xz` | 144,774,736 | `f1fdfe9f8ba565382d10eaca779e1df4714c1bcb25fa16692e27022bff7b35d8` |

- **Their licences** name PS2Native 0.8, commit `d410161`, and PCSX2 v2.9.198
  with PS2Native's four changes, whose patches are in `licences\PCSX2-changes`.
- **The folders:** 494 files on Windows, 599 on Linux, each two more than
  0.7's: the two new patches (on Windows, held to 0.7's list of files: nothing
  else came or went). Neither holds a game or PCSX2's patches. The Linux
  folder's texts name no path of this computer.

**Each download, unpacked elsewhere:**
- **Its runtime** read Primal's `.chd` with nothing but the system on `PATH`.
- **Its wizard** made Jak and Daxter from the disc image (26 s on Windows, 15 s
  on Linux, the executable alone; 0.7's: 23 and 14 s), and then found that
  folder up to date.
- **The maintainer's session `20261119-110909`,** run again whole from that
  folder, was the session at every one of its 167 fingerprints on both systems:
  - 280 s on Windows, beside the Linux development tree's tests, as 0.7's 302 s
    was; 209 s on Linux (0.7's: 210 s);
  - the same 41,554,654,904 EE cycles on both, 24,338,482,237 of them (58.6%)
    interpreted, as in a first session: to the cycle what 0.7's downloads ran.
- **The pace record on Linux:** that run wrote down its pace, 27 stretches.
- **The update path:** a copy of the Jak and Daxter folder 0.7's own download
  made was brought up to date by 0.8's wizard ("Made with PS2Native 0.7.
  Brought up to date (PS2Native 0.8), what its game is made with as it was.")
  and compiled nothing: 4 s on Windows, its modules linked again as above; 2 s
  on Linux, "nothing new". The start of the session run again from it was the
  session at every fingerprint compared (18 over 900 frames on Windows, 12 over
  600 on Linux), and the wizard, asked again, found it up to date.

**The release's runtime, timed** with nothing else of the session's running:
`time-games.ps1 -Rounds 10` on the hidden desktop (21:38 to 22:21 UTC), then
inside WSL `release.sh --parts stock,time --rounds 10` (22:21 to 22:33), from
`build\measure\release-08-time.ps1`.

- **Stock PCSX2's trees** were built as PCSX2's releases are, at v2.9.198:
  link-time optimization, no profile, none of PS2Native's changes but the one
  that only lets PCSX2's source compile here.
- **The copies:** on Windows `kit75`'s four folders, brought up to 0.8 above,
  ran on the release's runtime and on stock PCSX2's; inside WSL both took
  `jak-vut`'s modules. They are the compiled games 0.7 was timed on.
- **How:** ten rounds in turns, both sides with VU1 on PCSX2's VU thread, the
  maintainer's timed sessions.

| Game | Stock PCSX2 v2.9.198 | 0.8 | Ratio | Round by round (standard error) | 0.7's |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter | 33.87 s | 30.66 s | 0.91 | −9.48% (0.44) | 0.95 |
| Gran Turismo 3 | 18.34 s | 18.11 s | 0.99 | −1.27% (0.16) | 1.01 |
| Agent Under Fire | 26.80 s | 20.58 s | 0.77 | −23.19% (0.18) | 0.78 |
| Killzone | 33.08 s | 30.56 s | 0.92 | −7.61% (0.14) | 0.94 |
| Jak and Daxter, under WSL 2 | 35.97 s | 34.55 s | 0.96 | −3.93% (0.34) | 0.98 |

- **The means of ten rounds;** each round's times are in
  `build\measure\results.txt` (`R08`) and `build\wsl\release-0.8-time.log`.
- **Agent Under Fire's runs,** on both sides, part from the session, as before:
  its runs with the thread on do not repeat (ADR 0051). Every other run was the
  session at every fingerprint. The compiled Jak and Daxter interpreted
  2,281,429 of its 41,554,654,904 EE cycles, as in 0.7's timing.
- **Against ADR 0078's pair** (`S78dkept1`, the same sources built the same way,
  their profiles counted in the measurement's own tree): Jak and Daxter 0.905
  where 0.909, Gran Turismo 3 0.987 where 0.987, Agent Under Fire 0.768 where
  0.760, Killzone 0.924 where 0.926. The release's profile of play keeps what
  the pair gave.

### The notes and the draft (2026-12-05)

The notes, `build\release\notes-0.8.md`, were written from 0.7's and this
record. The draft, a pre-release on `d410161`, was made by `release.ps1 -Parts
draft` (22:34 UTC): GitHub gave both files their sizes and the SHA-256 above.
Nothing was public, and there was no tag.

### Published, and the maintainer's folders (2026-12-05)

The draft and its notes were put to the maintainer. Their word: "Publish it"
(ADR 0079).

- **Published** at 22:51:27 UTC by the session (`gh release edit v0.8
  --draft=false`), a pre-release, the tag `v0.8` on `d410161`. GitHub gives the
  files' sizes as 110 MB and 138 MB. Fetched without signing in, each comes
  whole: 115,515,479 and 144,774,736 bytes, their SHA-256 those above.
- **Their PS2Native folders** made again from `d410161` (`release.ps1 -Parts
  theirs`, 3 s; `release.sh --parts theirs`, 4 s), their game folders as they
  were. Each was then compared with its download file for file, its games and
  PCSX2's patches aside: `build\kit` holds the zip's 494 files and
  `build/PS2Native` inside WSL the tarball's 599
  (`build\measure\compare-08-linux.sh`), the same bytes (and modes, on Linux).
  The licences in each name 0.8 and the commit.
- **Their game folders** given its programs by that folder's wizard and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`, 22:52 to 22:54
  UTC). Each had `a8b2479`'s programs (its `programs.txt` said 0.7), and its
  own `ps2n-remake --before-play` had nothing to compile: "nothing new: the
  modules have all the sessions met", 1 s each.

| Folder | Compiled | Its start run again |
|---|---|---|
| 007 - Agent Under Fire (nine executables) | nothing | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | nothing | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | nothing | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Killzone | nothing | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Primal | nothing: the modules it had compiled for how it is played at 11:22 that day put in place | 900 frames of 2026-12-05 11:01, 18 of 18 |
| Resident Evil – Code: Veronica X | nothing | no session yet |
| Secret Agent Clank | nothing | no session yet |
| SSX Tricky | nothing | 900 frames of 2026-11-27 15:42, 18 of 18 |

- **What each run interpreted:** 54,009,560 and 117 EE cycles in the two Agent
  Under Fire folders, 111 in the other four.
- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were: two cards in each folder that
  has been played, none changed; the two never played have none.
- **Counting once more:** no game's code was compiled again, so this update
  makes no folder count anew. Primal counted after the maintainer's session of
  that morning (11:01 to 11:19), and its modules of 11:22 waited for its next
  start; SSX
  Tricky's still counts once more after its next session of 3 minutes, as it was
  waiting to before.
- **The website and the README** moved to 0.8: the downloads, the descriptions,
  the hero, the platforms' lines, Phase 5's paragraph with 0.8's figures, the
  roadmap's lead (eight releases), PS2Native's changes to PCSX2's code (four),
  the tests' tile and the date at the foot. The charts are dated measurements
  and stay as they were.

### 0.7's release files deleted (2026-12-05)

Asked whether to delete them, only the last release's being kept
(docs/development.md, "A release"), the maintainer said "Yes" (ADR 0079).
Deleted at 23:30 UTC, after a look at what they held: on Windows no link, memory
card or session; inside WSL no memory card or session, and eight links of the
toolchain's, removed as links.

- **On Windows,** 1.83 GB: of `build\release\0.7` the folder for others, both
  downloads, the folders `check`, `first-kit`, `from-earlier` and `shots`, and
  the records set aside on 2026-12-04 (`records-aside`, committed since). Its
  logs are kept.
- **Inside WSL,** 3.12 GB: of `build/release/0.7` the folder for others, the
  tarball, `check`, `first-kit` and `from-earlier`. Its logs and its pace record
  are kept, as 0.6's were.
- **The next release's `-Earlier`** is the game in 0.8's `check` folder, on
  each system.

## First sessions (ADR 0080)

The maintainer's words of 2026-12-06, "Let's work on these 2 items", were about
two routes to a faster first session:
- making the interpreters faster;
- the wizard running a game's opening and compiling what ran before the game is
  first played.

The session put a plan to them, which they approved; ADR 0080 has how the words
are read.

### What the research for the plan found (2026-12-06)

- **How first sessions have been timed.** Every first session in these logs ran
  without a window, and so with VU1 on the CPU thread (`host/main.cpp`). None
  was drawn except Gran Turismo 3's. The release's check times one too, beside
  other work: "a check, not a timing".
  - Jak and Daxter's timed session as a first session, 8,357 frames:
    - 0.6's code: 197.4 to 200.0 s;
    - 0.7's code: 205.8 to 209.6 s (`release-07-first*.log`);
    - ADR 0077's interpreter: 201.0 and 201.5 s, profiled (`vuplace-c.log`).
  - Its EE cycles are 41,554,654,904, about 141 s at the console's pace. The
    session shows 60 frames a second.
- **Where its time goes** (`profiles-77a\jak-first-c48-r1.txt`, 125,104 samples
  in 195.5 s): the vector units' interpreter 63,871 samples (51%), the EE's
  interpreter with its dispatcher 40,389 (32%), the IOP's 7,381 (6%).
  - **The VU interpreter** (`Exec`, `runtime/vu_interp.cpp`) is one `switch`
    over 86 kinds of step, about four steps to an instruction pair. A step's
    modes are tested every time it runs. Its dispatch alone is about a sixth of
    its samples; the steps' bodies are spread evenly.
  - **The EE's** (`RunRecSteps`, `runtime/ee_provider.cpp`) decodes a block
    once. For every instruction it adds three statistics, reads the FPU's
    clamping setting and makes fastmem's test, and every block goes back
    through the dispatcher's lookups. The COP2 instructions (VU0 in macro mode)
    take the slowest path: 12% of the EE interpreter's samples in Jak and
    Daxter.
  - **The IOP's** profile is flat: no line is above 0.5% of the run.
- **The wizard never boots a game.** Two pieces already exist:
  - `ps2n-remake`'s profile round (ADR 0045) runs a folder's runtime without a
    window, on copies of what a session began with (`ReplayArguments` and
    `PrepareRun` in `wizard/remake_main.cpp`).
  - A run without a window takes scripted presses (`-pad`) and names its
    captures one by one (`-capture`, `-vu-capture`, `-iop-capture`,
    `-bios-capture`, `-functions-ran`), written when it ends normally.

### The plan (2026-12-06)

1. **Measure first.**
   - **A:** the four timed games' sessions as first sessions, on folders 0.8's
     own wizard makes from the disc alone. They are run against stock PCSX2
     v2.9.198 built as its releases are, in turns, drawn with Vulkan, the time
     noted every 300 frames: VU1 on PCSX2's VU thread, then on the CPU thread.
   - **B:** what an opening would save, with nothing built:
     - each fresh folder's own runtime run from boot as the wizard would run
       it, under each way of pressing the controller;
     - what ran compiled by the folder's own compile;
     - the session then run on each copy against the copy without.

     The session's own captures, compiled, are the upper bound.
   - **C:** where the interpreters' time goes:
     - the profile of the VU thread too;
     - counts of the VU's steps by kind and mode, and of the EE's blocks;
     - the ceiling for steps made for their modes;
     - the noise floor.
   - The numbers, and whether to build the opening, are put to the maintainer.
2. **The interpreters,** in this order, each timed and kept only where it gains:
   1. the EE's bookkeeping out of its loop;
   2. the VU's steps carried out by functions of their own, each going on to the
      next; then such functions made for a step's modes; then the blocks' own
      costs;
   3. the EE's blocks going on to the next without the dispatcher, its steps by
      functions of their own, and its COP2 instructions;
   4. last, only if their counts call for it, the VU's steps two at a time and
      the IOP.
3. **The opening in the wizard,** at the maintainer's word after the
   measurement.
4. **Put to the maintainer:** first sessions before and after, against stock
   PCSX2 and the console's pace, with the VU thread on and off; compiled play
   unchanged; every test on both systems.

### First sessions as users play them (2026-12-06)

Measurement A (`build\measure\first80-a.ps1`, 22:28 to 23:25 UTC):
- 0.8's download (`build\release\0.8\check\PS2Native`) was copied without its
  games to `build\measure\first80\PS2Native`.
- Its own wizard made a folder of each of the four timed games from the disc
  alone, every default accepted: Jak and Daxter in 16 s, Gran Turismo 3 in
  13 s, Killzone in 116 s, and Agent Under Fire in 317 s (its executables
  become a game module of 349 MB).
- Each timed session was then run whole on its fresh folder against stock
  PCSX2 v2.9.198 built as its releases are (`build\windows-clang-stock`):
  three rounds in turns, drawn with Vulkan, the time noted every 300 frames
  (`first80-turns-F80T.log`, `-F80C.log`).

A replay writes nothing into the folder, so every round is a first session.
How much each session interpreted:
- **Jak and Daxter:** 58.56% of the EE's cycles (it loads its code from its
  data);
- **Gran Turismo 3:** 31.84%;
- **Agent Under Fire:** 0.56%, and **Killzone:** 0.24% (their executables
  hold their code);
- every game, all its micro code and all its IOP code.

| Seconds, frame 1 to the last | First session | Stock PCSX2 | Times stock's time | CPU, VU, GS threads' processor time, first session |
|---|---:|---:|---:|---|
| **VU1 on PCSX2's VU thread** | | | | |
| Jak and Daxter (8,357 frames) | 114.89 | 41.76 | 2.75 | 100.2, 106.4, 52.3 |
| Gran Turismo 3 (8,678) | 55.13 | 18.38 | 3.00 | 51.1, 15.0, 8.9 |
| Agent Under Fire (9,000) | 16.70 | 26.88 | – | 15.5, 6.9, 6.1 |
| Killzone (9,300) | 74.56 | 33.31 | 2.24 | 41.6, 53.8, 18.6 |
| **VU1 on the CPU thread** | | | | |
| Jak and Daxter | 202.24 | 57.56 | 3.51 | 197.4 |
| Gran Turismo 3 | 67.66 | 20.91 | 3.24 | 65.5 |
| Agent Under Fire | 37.25 | 27.42 | 1.36 | 36.1 |
| Killzone | 99.28 | 43.98 | 2.26 | 96.7 |

- **The runs:** every run is the session at every fingerprint, except Agent
  Under Fire's with the VU thread on. Those leave the session at frame 1,900,
  on both sides, differently each time (ADR 0051); its times there compare
  different work.
- **What holds a first session back, with the VU thread on:**
  - Jak and Daxter: both threads, the VU thread's interpreter (106 s) and the
    CPU thread's (100 s);
  - Gran Turismo 3: the CPU thread (51 s; its VU thread 15 s);
  - Killzone: the VU thread (54 s against stock's 13.8).
- **Against the console's pace.** The sessions show 60 frames a second (Jak and
  Daxter, Gran Turismo 3) or 50 (Killzone, Agent Under Fire), as their EE
  cycles a frame say. A stretch of 300 frames then takes the console 5 or 6 s.

  | Stretches of 300 frames slower than the console | VU thread on | VU1 on the CPU thread |
  |---|---|---|
  | Jak and Daxter (28) | 8; at worst 1.48 times the console's time (frames 3600 to 3900) | 22, 16 of them by half again; at worst 2.51 times |
  | Gran Turismo 3 (29) | none; at worst 0.93 times | 2; at worst 1.28 times |
  | Agent Under Fire (30) | none | none; at worst 0.33 times |
  | Killzone (31) | 4; at worst 1.17 times | 9; at worst 1.62 times |

  Stock PCSX2 is slower than the console in none of them, either way.
- **What this changes from what was known:** the first session that took about
  200 s was the release check's way of running it: VU1 on the CPU thread and
  nothing drawn. Played as users have it, Jak and Daxter's first session runs
  faster than the console on average on this computer (115 s for 139 s of
  play), but falls behind it for about 40 s of those 139, and on a computer
  slower than this one for longer.

### How often the VU interpreter carries out each kind of step (2026-12-06)

`ps2n-host -vu-step-counts <file>` (new, `ps2n::vu::WriteStepCounts`) writes, at a
run's end, every interpreted plan's steps counted as often as the plan ran: by
kind, two kinds one after the other, and the upper instructions' steps by
their modes. The four first sessions (`build\measure\first80\vu-steps-*.txt`,
VU1 on the CPU thread):

| VU1 | Steps | Steps a block | The commonest kinds |
|---|---:|---:|---|
| Jak and Daxter | 50.7 billion | 29.2 | ViLoad 12.6%, FMACa 11.4%, Ea 10.9%, LoadQ 8.0%, StoreQ 6.4%, ViAddK 5.8% |
| Gran Turismo 3 | 6.6 billion | 26.0 | ViLoad 14.5% |
| Agent Under Fire | 7.1 billion | 35.2 | ViLoad 12.0% |
| Killzone | 23.9 billion | 33.4 | ViLoad 14.5%, FMACa 13.6%, Ea 8.7%, LoadQ 5.7% |

- **Steps come in pairs.** Jak and Daxter's commonest twos, by share of the
  steps: ViLoad then ViLoad 8.1%, Ea then StoreQ 5.1%, EaH then ViAddK 4.6%, Ea
  then LoadQ 4.6%, ViAddK then LoadQ 3.4%, T0XorH then CondSet 2.8%, T0VfLane
  then ViSetT 2.6%. Killzone's are the same.
  - These are what microVU's code for an instruction is made of: VI registers
    loaded where a block begins, an address and the quadword loaded or stored
    there, a branch's comparison.
- **The upper instructions' steps** (FMACa to FMACd) are 17% of Jak and Daxter's
  VU1 steps, and in VU0's code (on the CPU thread) FMACa alone is 28%.
  - Most of them set no flags (PCSX2's flag hack).
  - Jak and Daxter's are in the VU clamp mode Normal, Killzone's in None (its
    settings from PCSX2's game database).

### The interpreters' first changes (2026-12-06)

Each of these is held to the interpreter as it was, which stays in the runtime
as the reference: `ps2n-host -interpreters reference` (or `reference-ee`,
`reference-vu`; `generic-vu` and `unpaired-vu` take the VU's later changes
away, to time them apart).

- **The VU's plans carried out by functions of their own**
  (`runtime/vu_interp.cpp`, IStep). A plan's form is made with the plan: for
  each step, the step's own function from `ps2n/vu_ops.h` with its operands,
  which goes on to the next step's function itself, a jump
  (`[[clang::musttail]]`, `preserve_none`). Exec's loop dispatched every step
  through one indirect jump.
  - The same functions run in the same order on the same data, so the results
    are the same by construction.
  - The plan's steps and its key are untouched; compiled micro code and the
    captures do not change.
- **The upper instructions' steps made for their modes.** In the clamp modes
  None and Normal there is a form for each kind of FMACa to FMACd, each second
  operand and whether the result goes to ACC: 128 forms. Each comes in four
  functions: setting flags or none, writing all four components or not. That
  makes 512 functions, the compiler's from the same step with those bits as
  constants. In those clamp modes the clamping around each operation falls
  away.
- **Two steps that always come one after the other by one function:** the
  eight pairs above.
- **The EE's blocks go on to the block that followed them.** Each block keeps
  the block it went on to the last time the dispatcher looked one up, and at
  which PC (`Block::next`). While `blocks::epoch` and what the provider has in
  use stay what they were, that is still the block there, and no compiled code
  can be entered there, so neither lookup is made.
  - A block thrown away as it runs is not kept as the one carried out last:
    the epoch moved while it ran.
- **The EE's steps carried out by functions of their own**
  (`runtime/ee_provider.cpp`, the form beside `Block::form`). A plain step
  gets a function made for its instruction from the same tables of semantics
  (`ps2n/r5900_sem_*.inc`). Its variants:
  - a load or store the recompiler made a direct access checks for fastmem's
    fault;
  - an FPU instruction checks the clamping mode Full.

  Every other step's function does what the loop did with it.
  - Nothing is added up as the steps run: each step's form holds the eighths
    of a cycle of the steps before it. The interpreter's count of what it
    interpreted is brought up to date where anything can look at it: before any
    step that is not plain, before an instruction PCSX2's interpreter carries
    out (which may abandon it), and at the block's end.
- **Tests:** a new kind, `<suite>/interpreters/<program>`, runs each program
  interpreted by the reference and then by the new ways, and holds the second
  to the first at every event test (73 tests).
  - With the VU's first two changes and the EE's links: 1,440 passed, none
    skipped.
  - With the EE's own form as well: 1,440 passed again.
- **The gate on the four first sessions** (`build\measure\first80-gate.ps1`;
  the reference and the new ways in one build, `build\measure\tree-f80`). It
  held the VU's first two changes, the EE's links and its count once a block,
  and for every game found the same both ways:
  - every fingerprint of the sound and the pictures every 300 frames;
  - the captures, byte for byte;
  - every count in the runtime's report;
  - every sync point of the first 600 frames (1,779,893 in Jak and Daxter,
    3,689,361 in Gran Turismo 3, 4,923,422 in Agent Under Fire, 3,831,931 in
    Killzone);
  - with the VU thread on, the session at every fingerprint.

  The script said FAIL only because it also compared a report line that names
  each run's own folder; the lines that name a file are left out since.
- **The gate again with every change** (the upper instructions' steps in the
  clamp mode None too, the pairs, the EE's own form; 00:25 to 00:45 UTC): PASS
  on all four games, the same in everything it compares.
  - Its runs are not a timing (one each, VU1 on the CPU thread, the pictures
    fingerprinted, a build without a profile of play), but they show the size:

    | Game | The reference | The new ways |
    |---|---:|---:|
    | Jak and Daxter | 275 s | 181 s |
    | Gran Turismo 3 | 90 s | 71 s |
    | Agent Under Fire | 52 s | 48 s |
    | Killzone | 126 s | 88 s |

### Each change timed apart (2026-12-07)

One build without a profile of play (`build\measure\tree-f80`), five sides in
turns, two rounds, VU1 on PCSX2's VU thread, drawn with Vulkan, the sessions
as first sessions (`first80-turns-F80E.log`, 00:45 to 01:17 UTC). The sides:
- **ref:** the reference;
- **ee:** the EE's links and the time counted once a block, the VU as it was;
- **vu1:** those, and the VU's plans by functions of their own;
- **vu2:** those, and the upper instructions' steps made for their modes;
- **all:** those, and the pairs.

The EE's own form of the steps was not in this build yet. The build has no
profile of play. Built so, the reference took Jak and Daxter's first session
34% longer than 0.8's release runtime did (153.9 s against 114.9 s in
measurement A), and the new ways 10% less (103.4 s).

| Seconds; CPU, VU threads' processor time | ref | ee | vu1 | vu2 | all |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter | 153.85; 130.4, 144.0 | 150.67; 115.2, 143.2 | 123.75; 110.3, 114.5 | 102.70; 101.0, 81.0 | 103.43; 101.2, 75.6 |
| Gran Turismo 3 | 66.98; 61.3, 19.7 | 59.67; 52.6, 19.7 | 57.09; 52.6, 16.3 | 55.38; 52.5, 11.1 | 55.42; 52.4, 10.6 |

- **Jak and Daxter:** 32.8% less time with all of them (standard error 0.4%).
  Its VU thread's time went down by almost half. Its CPU thread, which carries
  VU0's micro code too, went down by a fifth, and now sets the pace.
- **Gran Turismo 3:** 17.3% less (standard error 0.4%). Its CPU thread sets
  its pace, and the EE's changes gave most of it (10.9%).
- **The pairs** take 6.6% off Jak and Daxter's VU thread, but neither game's
  time moves with them: neither is held back by its VU thread any more. Timed
  again on the same build, three rounds, against the build without them
  (`first80-turns-F80K.log`):
  - **Killzone:** 6.1% less time, but at 2.0 standard errors (its rounds
    spread); its VU thread's time 10% less.
  - **Jak and Daxter:** 1.2% more (6.4 standard errors). Its VU thread's time
    was 7% less, its CPU thread's 0.5 s more.

  Not checked: a VU thread that empties its queue sooner has to be woken more
  often by the CPU thread, which PCSX2's VU thread does. Whether they are kept
  is left to the timing with a profile of play, which has a side without them.
- **The EE's VU0 instructions by functions of their own** (the fourth change
  to the EE): a COP2 step of VU0's arithmetic that asks for nothing first (no
  sync with VU0's micro program, no cycles taken into the count) gets a
  function made for its instruction, as a plain step does. The tests passed
  again (1,440, none skipped), and the gate held every change on all four
  games (01:46 to 02:06 UTC).
- **Where Jak and Daxter's first session's time goes now**
  (`build\measure\profiles-80\p80-f3-jak-*.txt`; the trial tree, VU1 on the
  CPU thread, nothing drawn, one run each way):
  - **The reference:** 258.6 s. The VU's step loop (`Exec`) had 47.8% of the
    samples and the EE's step loop 15.5%.
  - **The new ways:** 169.0 s. No function has more than 7.1% of the samples
    and no line more than 1.8%.
  - **What is left is spread over:**
    - the VU's block entry and exit (`InterpretBlock`, 7.1%);
    - the EE's steps that are not plain (`OtherStep` and `RunRecStep`, 10.7%
      together: every block's branch and its delay slot, and COP2 steps that
      sync with VU0 or move data, such as LQC2 and SQC2);
    - the IOP's interpreter (5.4%);
    - the event test (2.2%).

### What a game's opening, run by itself first, would save (2026-12-07)

Measurement B (`build\measure\first80-b.ps1`, 02:14 to 03:20 UTC). It ran with
nothing built for it: 0.8's programs and the fresh folders of measurement A,
copied.

- **The openings:** each copy's own runtime run from boot without a window, as
  the wizard would run it:
  - the folder's own options, but a window's;
  - copies of the BIOS images, new memory cards, and the timed session's own
    settings file and patch file;
  - drawn with Vulkan, VU1 on the CPU thread, 10,800 frames;
  - what it ran written down as a session writes it, into the copy's
    `sessions\opening-<way>`.
- **The ways of pressing the controller:**
  - none;
  - START at frame 600, then CROSS and START in turn every 300 frames;
  - the same from frame 3,600 ("late");
  - and none's and press's captures together ("both").
- **Then:** each copy's own compile (`ps2n-remake --before-play`). The
  session was then run whole on every copy and on the fresh folder, in turns,
  two rounds, VU1 on PCSX2's VU thread, drawn with Vulkan
  (`first80-turns-F80B.log`).
- **The upper bound ("full"):** the captures the session itself wrote as a
  first session (measurement A, VU1 on the CPU thread), compiled into a copy.

Where each opening got to (a picture every 1,800 frames,
`work\opening-run\frame-*.png` of each copy):
- **Jak and Daxter:** without presses, its title screen, "PRESS START" over a
  flight through the game's first village, drawn by the game's own engine; with
  presses, its main menu. Its micro code met: 1,776 blocks of VU1's and 60 of
  VU0's, the counts of the whole session. Its EE capture: 5,396,300 bytes,
  where the session's own is 5,396,801.
- **Gran Turismo 3:** without presses it stops at "SELECT LANGUAGE". With
  presses it is in a race (lap 1 of 2) by frame 9,000: 283 blocks of VU1's
  micro code, where the session met 296.
- **Agent Under Fire:** stops at "memory card (8MB) is unformatted. Do you want
  to start?" either way: the run's new memory card is unformatted.
- **Killzone:** with presses, it stops at "CREATE PROFILE", which wants a name
  typed in: 41 blocks of VU1's micro code, where the session met 577.

| Seconds, frame 1 to the last, two rounds | Fresh | None | Press | Late | Both | Full | Stock PCSX2 (A) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Jak and Daxter | 114.40 | 35.27 | 35.68 | 35.44 | 35.67 | 35.23 | 41.76 |
| Gran Turismo 3 | 54.82 | 42.11 | 18.55 | 18.93 | 18.61 | 18.55 | 18.38 |
| Agent Under Fire | 16.60 | 14.75 | 14.63 | 14.52 | 14.53 | 20.93 | 26.88 |
| Killzone | 73.81 | 68.23 | 68.76 | 68.81 | 68.27 | 33.51 | 33.31 |

- **The share of the removable time removed** (fresh less the way, over fresh
  less full):

  | Game | Without presses | With presses |
  |---|---:|---:|
  | Jak and Daxter | 99.9% | 99.4% |
  | Gran Turismo 3 | 35% | 100% |
  | Killzone | 14% | 12% |

  With presses, Jak and Daxter's first session takes less time than stock
  PCSX2 takes, and Gran Turismo 3's as long as stock PCSX2 takes.
- **Agent Under Fire's numbers compare different work.** With the VU thread on,
  every one of its runs left the session at frame 1,900, each differently
  (ADR 0051).
- **What the opening costs, on this computer, with 0.8's interpreters:**
  - **the run:** 254 to 274 s for Jak and Daxter, 114 to 170 s for Gran Turismo
    3 with presses. Agent Under Fire and Killzone took 14 to 47 s, because
    their runs wait at a prompt.
  - **the compile after it:** 26 s (Jak and Daxter), 16 s (Gran Turismo 3 and
    Agent Under Fire), 60 s (Killzone).
- **What would take it further:**
  - a formatted empty memory card for the run, past Agent Under Fire's prompt;
  - a stop where the run has met nothing new for a while, which would end Jak
    and Daxter's sooner.

  A name typed into a game's own keyboard, as Killzone's profile wants, is
  past what blind presses do.

### The interpreters against 0.8's release, each with a profile of play (2026-12-07)

`build\measure\first80-p.ps1` (03:19 to 05:42 UTC):
- **The profile of play** counted from the tree with every change, with the
  training runs 0.8's was counted with (`runtime-profile.ps1`, 10 min).
- **The runtime built with it:** `build\measure\tree-p80`, as a release's is.
- **Timed in turns:**
  - **r08:** 0.8's release runtime;
  - **new:** the new one;
  - **unp:** the new one without the pairs (`-interpreters unpaired-vu`);
  - **stock:** stock PCSX2 v2.9.198 as its releases are built.

The sessions ran as first sessions, three rounds, drawn with Vulkan
(`first80-turns-F80P.log`, `-F80Q.log`).

| Seconds | r08 | new | Change | unp | Stock PCSX2 |
|---|---:|---:|---:|---:|---:|
| **VU1 on PCSX2's VU thread** | | | | | |
| Jak and Daxter | 114.31 | 89.03 | −22.1% (1.3%) | 90.89 | 41.95 |
| Gran Turismo 3 | 55.06 | 50.79 | −7.8% (0.6%) | 51.15 | 18.33 |
| Agent Under Fire | 16.74 | 17.11 | – | 16.67 | 27.11 |
| Killzone | 74.34 | 55.43 | −25.4% (0.6%) | 58.83 | 33.04 |
| **VU1 on the CPU thread** | | | | | |
| Jak and Daxter | 202.07 | 154.65 | −23.5% (0.4%) | 162.72 | 57.54 |
| Gran Turismo 3 | 67.85 | 59.12 | −12.9% (0.4%) | 60.59 | 21.02 |
| Agent Under Fire | 37.51 | 33.93 | −9.6% (0.2%) | 35.12 | 27.40 |
| Killzone | 99.51 | 75.28 | −24.4% (0.4%) | 79.10 | 44.18 |

- **Agent Under Fire with the VU thread on compares different work:** every
  run left the session at frame 1,900 (ADR 0051).
- **The pairs:** with a profile of play they gain in every game, 0.7 to 6.2%.
  Without them the new runtime takes 2.1% (Jak and Daxter), 0.7% (Gran
  Turismo 3) and 6.2% (Killzone) longer with the VU thread on, and 2.5 to 5.2%
  longer on the CPU thread. They are kept.
- **Against the console's pace** (stretches of 300 frames slower than the
  console):

  | Game | VU thread on: 0.8, new | VU1 on the CPU thread: 0.8, new |
  |---|---|---|
  | Jak and Daxter (28) | 8 (worst 1.47 times), **0** (0.98) | 22 (2.50 times), 19 (1.87) |
  | Gran Turismo 3 (29) | 0, 0 | 2 (1.29 times), 1 (1.06) |
  | Agent Under Fire (30) | 0, 0 | 0, 0 |
  | Killzone (31) | 4 (1.16 times), **0** (0.74) | 9 (1.62 times), 2 (1.10) |

  As users play, every first session keeps the console's pace on this
  computer.
- **Compiled play is unchanged.** The four timed sessions on their counted
  folders, 0.8's release runtime against the new one, six rounds, VU thread on
  (`first80-turns-F80R.log`):
  - Jak and Daxter −1.06% (standard error 0.42%);
  - Gran Turismo 3 +0.58% (0.23%);
  - Agent Under Fire −0.04% (0.66%);
  - Killzone +0.27% (0.78%).

  These are the size of a build's placement of code, nothing a change
  aimed at.
- **On Linux, inside WSL 2** (`build\measure\first80-linux.ps1`, the working
  tree carried into the clone): the development tree built with Linux's clang,
  and 1,440 tests passed, none skipped or not run.

### The opening in the wizard (2026-12-07)

At the maintainer's answers (ADR 0080):
- **`ps2n-host -progress-met`:** the progress line every 60 frames says how
  much code the run has met so far too ("ps2n-host: frame <n> of <frames>; code
  met <m>"). It adds what the EE's provider recorded for the next compile, the
  VUs' plans and the IOP's blocks by their instructions.
- **`ps2n-host -stop-file <file>`:** the run ends where the file is there, as
  at its frame limit, with what it met written down.
- **`wizard/opening.h`, `opening.cpp`:** the run itself.
  - **What it runs:** the kit's runtime with the folder's modules (`-modules`),
    before the folder is packaged, on copies in `work\opening\run`:
    - the BIOS image and the images beside it;
    - the game's settings file and patch file as the settings page wrote them;
    - two memory cards, each a folder PCSX2 plays as a card, its
      `_pcsx2_superblock` the first block of a formatted 8 MB card.
  - **How it runs:** drawn with Vulkan, VU1 on the CPU thread, up to 10,800
    frames and 270 seconds. On Windows it is on a desktop of its own.
  - **What it writes:** what the run met, into `captures\opening-<time>`, as a
    session writes it.
- **`wizard/opening_plan.h`:** its plain rules, with unit tests:
  - the presses (START at 600, then CROSS and START in turn every 300 frames);
  - the stop when nothing new is met for 2,400 frames, past frame 4,800;
  - the memory card's first block.
- **The wizard's compile page:**
  - **Order:** the recompile, then the opening with a progress bar and Skip,
    then what it met compiled (an incremental compile, its modules linked
    aside and then put in place of the recompile's).
  - **Failure:** where the run or that compile fails, the captures and the
    last compile's record are put back as the recompile left them, and the
    wizard goes on with the folder as made from the disc alone.
  - **Which folders:** only a folder no session has been merged into runs the
    opening; `ps2n-wizard --no-opening` leaves it out, for checks.
- **`Pipeline::mergeCaptures`** takes `captures\opening-*` beside
  `sessions\*`, the opening first.

### The opening, end to end (2026-12-07)

`build\measure\first80-o.ps1` (07:55 to 08:15 UTC; `first80-o2.log`):
- **The programs:** the release tree built with the sources as they are, and a
  PS2Native folder made from it by `kit.ps1`
  (`build\measure\first80o\PS2Native`). The tree's runtime was built with
  0.8's profile of play, which has nothing of the new interpreters' functions
  (a release counts its profile anew).
- **The folders:** its wizard made each of the four timed games from its disc,
  every default accepted (`--auto`): the recompile, the opening, what it met
  compiled.
- **The check:** each timed session was then run whole on a copy of the folder
  made, as its first session: VU1 on PCSX2's VU thread, drawn with Vulkan, one
  run each. A check, not a timing.

| Game | The wizard, 0.8 (A) | The wizard now | The opening's run | Its compile |
|---|---:|---:|---:|---:|
| Jak and Daxter | 16 s | 304 s | 254 s | 24 s |
| Gran Turismo 3 | 13 s | 173 s | 144 s | 15 s |
| Agent Under Fire | 317 s | 356 s | 39 s | 14 s |
| Killzone | 116 s | 212 s | 40 s | 58 s |

The opening's run is timed from its record's name to its files, its compile
from those to the modules.

- **Every folder:**
  - the opening's record, `captures\opening-<time>`, with its five files;
  - the record named in `merged.txt`;
  - `work\opening` gone.

| Seconds, frame 1 to the last | With the opening (one run) | Without it (P, new) | 0.8 (P) | Stock PCSX2 (P) |
|---|---:|---:|---:|---:|
| Jak and Daxter | 35.10 | 89.03 | 114.31 | 41.95 |
| Gran Turismo 3 | 18.52 | 50.79 | 55.06 | 18.33 |
| Agent Under Fire | 20.63 | 17.11 | 16.74 | 27.11 |
| Killzone | 50.17 | 55.43 | 74.34 | 33.04 |

What each first session still met for the first time (the run's report):
- **Jak and Daxter:** 0.01% of the EE's cycles interpreted. 1,589 of its 1,776
  blocks of VU1's micro code were compiled, and 8,149 of its 8,388 IOP blocks.
  The run was the session at every one of its 167 fingerprints.
- **Gran Turismo 3:** 0.05% of the EE's cycles. 268 of its 296 blocks of VU1's
  micro code, and 8,469 of its 8,485 IOP blocks. The session at all 173
  fingerprints.
- **Agent Under Fire:** 208 of its 234 blocks of VU1's micro code, where the
  openings of measurement B stopped at the prompt of an unformatted card. The
  run left the session at frame 1,900, as every run with the VU thread on does
  (ADR 0051): its times compare different work.
- **Killzone:** 30 of its 577 blocks of VU1's micro code. Its opening stops at
  "CREATE PROFILE" as in measurement B, and its VU thread still interprets
  nearly all of the session's micro code. The session at all 186 fingerprints.

What it shows:
- Jak and Daxter's first session takes less time than stock PCSX2's, and Gran
  Turismo 3's about as long (1% more, one run against three), both at the
  upper bound measurement B found.
- The wizard takes up to five minutes longer: the opening's run is most of
  it.

### The tests with every change (2026-12-07)

`build\measure\first80-final.ps1` (08:16 to 08:34 UTC), with the sources as
they are:
- **Windows,** the development tree: 1,440 passed, none failed, skipped or
  disabled; the tools' unit tests 4.
- **Linux, inside WSL 2,** the development tree, the working tree carried
  into the clone: 1,440 passed, none failed, skipped or disabled.

`build\measure\first80-g.ps1`, the release tree on Windows (08:35 to 08:45
UTC): 1,429 passed, none failed or skipped, 12 disabled. They are 0.8's eleven
and the new `interpreters` test of the program whose comparisons are unsteady
in a runtime built with link-time optimization (`dma/vif/stcycl`, PCSX2's
masked unpack). The release tree inside WSL 2 (`first80-ol.ps1`, 08:59 to
09:07 UTC): 1,428 passed, none failed or skipped, the same 12 disabled.

### A defect of the opening's, found in reading it (2026-12-07)

Reading the compile page for what a user's Back or close does while the
opening runs found two faults in what had been written:
- **Closing the wizard while the opening runs** destroyed the page with the
  opening inside it. The opening's destructor stopped the run, and the run's
  end then called the page, whose widgets had already been deleted: a widget
  deletes its children before its connections go. The opening now stops
  unannounced when it is destroyed (`Opening::~Opening`, signals blocked).
  The build before the fix, closed so in a check, ended normally all the same
  (exit 0): what it did was undefined, and did not show there.
- **Back while the opening runs** put the captures back twice. The second
  time, what had been kept was gone with `work\opening`, and the captures were
  deleted. No folder could be played so: a folder is packaged only at
  the last step, and Next runs the recompile again. `PutBack` now acts once.

### The opening's checks (2026-12-07)

`build\measure\first80-g.ps1` and `first80-close.ps1` (08:45 to 08:58 UTC), the
plan's checks of the opening, with the release tree's wizard as fixed above,
in a PS2Native folder of its own (`build\measure\first80g`):
- **The four folders the wizard made end to end** (`first80o`): nothing under
  `sessions\`, and each folder's own `ps2n-remake --before-play` finds nothing
  to compile ("nothing new: the modules have all the sessions met").
- **Gran Turismo 3 made five times,** every default accepted:

  | The make | The wizard | The folder |
  |---|---|---|
  | `--no-opening` | exit 0 in 14 s | the one the others are held to |
  | The opening's runtime stopped after 40 s | exit 0 in 55 s | the same as `--no-opening` in all 8 files compared; no record |
  | Its runtime suspended after 40 s | exit 0 in 148 s, 95 s after it: the watchdog ends a run silent for 90 s | the same in all 8 files; no record |
  | Its stop file written after 60 s, as Skip does | exit 0 in 87 s, 12 s after it, the compile included | the record merged and compiled |
  | The wizard's window closed 30 s into the opening | exit 0 at once | its runtime gone, nothing of the run left; the folder not packaged, as any make left unfinished |

  The files compared are the captures (the opening's record aside), the last
  compile's record, `bios\` and `data\`, by SHA-256.
- **A session on top of the opening:** Gran Turismo 3's timed session put into
  the folder whose opening was ended by its stop file. Its `ps2n-remake
  --before-play` merged both (`merged.txt`: the session, then the opening's
  record), compiled 59 of 140 files in 13 s, and made the modules ready.
- **Not tried:** a time limit made small (the wizard has no option for it), a
  capture spoiled between the run and its compile, and the same opening run
  again to see that it interprets nothing it recorded.
- **A trap of the check itself:** .NET's `Process.CloseMainWindow` picked a
  window Windows' input indicator gives the process (`UAC_InputIndicatorOverlayWnd`),
  not the wizard's; the first close sent so never reached the wizard, which
  made its folder to the end. The message is now posted to the window named
  "PS2Native".

### The opening on Linux, inside WSL 2 (2026-12-07)

`build\measure\first80-ol.ps1` (08:59 to 09:10 UTC):
- **The folder:** the release tree built in the clone, the working tree
  carried in, and a PS2Native folder made from it by `kit.sh`
  (`build/measure/first80o-linux` in the clone).
- **The make:** its wizard, out of sight (Qt's offscreen platform), with
  nothing but the system on the path and on half the processors, made Gran
  Turismo 3 with every default accepted in 189 s. The opening ran 156 s
  (144 s on Windows), and its compile 18 s.
- **The folder made:** the opening's record named in `merged.txt`,
  `work/opening` gone, nothing under `sessions/`. The record's capture of
  micro code has the same size as the Windows opening's (293,218 bytes): it
  got as far.

### The maintainer's answers (2026-12-07)

Put to them with the numbers above: commit and push the step; make 0.9 with
it, as 0.8 was made; their folders. Their answers: "Commit and push
(Recommended)", "Yes, make 0.9 (Recommended)", "With 0.9, once published
(Recommended)" (ADR 0080, ADR 0081). The step is committed with the version,
0.9.

## 0.9 (ADR 0081)

0.9 is ADR 0080 for users. Made as docs/development.md has it ("A release");
its notes went to the maintainer before it was published.

### Made and tried (2026-12-07)

The version was committed and pushed with ADR 0080's changes and records as
`30a89a8` (09:34 UTC). Every part ran from that commit, the tree differing from
it in no file:

- **Windows:** `release.ps1 -Parts
  first,training,profile,build,test,kit,unpacked,earlier` on the hidden desktop,
  09:35 to 10:08 UTC (`build\measure\release-09-a.ps1`).
- **Linux:** inside WSL `release.sh` with the same parts, 09:35 to 10:16
  (`release-09-linux.ps1`). Its clone was first given back to its commit
  (`build\measure\wsl-clone-clean-09.sh`): ADR 0080's checks had carried the
  Windows tree's files into it with `-Sync tree`.
- **The logs** are in `build\release` (`release-0.9a.log`),
  `build\release\0.9\logs`, `build\wsl` (`release-0.9.log`) and, inside WSL,
  `build/release/0.9/logs`.

**The training folders,** seven on each system, were brought up to date by the
wizard of a first PS2Native folder made from the tree. Each one's own
`ps2n-remake --before-play` found "nothing new" (1 to 2 s): 0.9's recompiler and
headers are 0.8's.

**The runtime's profile of play,** counted anew from the same seven training
runs, every run of a session the session at every fingerprint compared:
- **Windows:** 396 s; 5,583 functions (0.8's: 5,239), the new interpreters'
  among them.
- **Linux:** 732 s.
- **The release trees** were built with them: 76 s on Windows, 81 s on Linux.
  The profiles before are kept beside them
  (`build\pgo\runtime-windows-before-0.9.profdata`,
  `build/pgo/runtime-linux-before-0.9.profdata`).

**The tests,** none skipped:
- Windows' release tree, 1,429 passed and 12 disabled;
- Linux's release tree, 1,428 passed and 12 disabled; its development tree,
  1,440 of 1,440;
- the tools' unit tests, 4 of 4 on each;
- the disabled ones are the comparisons of `dma/vif/stcycl` in a runtime built
  with link-time optimization, ADR 0080's new `interpreters` test of it among
  them.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.9-windows-x64.zip` | 115,535,825 | `6918419aaff450dc6f7fe5eda5731162076e68ddadb8b9bbd4897604753ef504` |
| `PS2Native-0.9-linux-x64.tar.xz` | 145,138,896 | `412a7b02deb6b2f9ccccbfa7d32da2f255c01678820e189bdbfff13a3b55af54` |

- **The folders:** 494 files on Windows, 599 on Linux, as many as 0.8's.

**Each download, unpacked elsewhere:**
- **Its runtime** read Primal's `.chd` with nothing but the system on `PATH`.
- **Its wizard** made Jak and Daxter from the disc image, every default
  accepted, the game's opening played and compiled: 331 s on Windows, 309 s
  inside WSL, while the other system worked beside it. Asked again, it found
  the folder up to date.
- **The maintainer's session** (`build\measure\sessions\jak\20261119-110909`)
  ran whole from the folder made as the session at every one of its 167
  fingerprints: 88 s on Windows and 62 s inside WSL (VU1 on the CPU thread,
  nothing drawn), with 0.01% and 0.02% of the EE's cycles interpreted. 0.8's
  check took about 200 s so.
- **A copy of the folder 0.8's download made** was brought up to date by 0.9's
  wizard; its own `ps2n-remake --before-play` found "nothing new", with no
  module made, on both systems: 0.9's recompiler is 0.8's byte for byte, on
  Windows too. The start of the session ran from it as the session: 18 of 18
  fingerprints on Windows, 12 of 12 inside WSL.

### Timed (2026-12-07)

Alone on the computer (`build\measure\release-09-time.ps1`, 10:16 to 11:09 UTC),
ten rounds in turns, against stock PCSX2 v2.9.198 built as its releases are,
with its VU thread on, the compiled game with VU1 on PCSX2's VU thread:

| Game | Stock PCSX2 | 0.9 | Times stock's time | 0.8 |
|---|---:|---:|---:|---:|
| Jak and Daxter | 33.75 s | 30.70 s | 0.91 | 0.91 |
| Gran Turismo 3 | 18.35 s | 18.09 s | 0.99 | 0.99 |
| Agent Under Fire | 26.80 s | 20.52 s | 0.77 | 0.77 |
| Killzone | 33.08 s | 30.85 s | 0.93 | 0.92 |
| Jak and Daxter, inside WSL 2 | 36.02 s | 34.69 s | 0.96 | 0.96 |

Every run was the session at every fingerprint but Agent Under Fire's, which
with the VU thread on is in none (ADR 0051). Compiled play is as 0.8 has it.

### First sessions against 0.8's (2026-12-07)

`build\measure\release-09-first.ps1` (11:09 to 11:39 UTC), alone on the
computer. 0.9's download as the release unpacked it was copied without its
games, and its wizard made Jak and Daxter and Gran Turismo 3 twice, every
default accepted: with `--no-opening` (14 s and 12 s) and with the opening
(260 s and 164 s). Each was put beside the folder 0.8's download had made of the
game (measurement A, `build\measure\first80`). The timed sessions then ran as
first sessions, three rounds in turns, VU1 on PCSX2's VU thread, drawn with
Vulkan (`first80-turns-F09.log`):

| Seconds | 0.8 | 0.9 without the opening | 0.9 | Stock PCSX2 |
|---|---:|---:|---:|---:|
| Jak and Daxter | 110.96 | 87.05 (−21.6%, 0.4%) | 35.48 | 41.75 |
| Gran Turismo 3 | 54.66 | 50.69 (−7.3%, 0.3%) | 18.74 | 18.25 |

- **Against stock PCSX2** (its VU thread on): Jak and Daxter's first session
  takes 0.85 of its time, Gran Turismo 3's 1.03.
- **Against the console's pace,** Jak and Daxter's 28 stretches of 300 frames:
  0.8's slower than the console in 6 (at worst 1.43 times its time); 0.9's in
  none, without the opening (at worst 0.95 times) or with it (0.44).

### The notes and the draft (2026-12-07)

The notes, `build\release\notes-0.9.md`, were written from 0.8's and these
records. The draft, a pre-release on `30a89a8`, was made by `release.ps1 -Parts
draft` (11:40 UTC): both files, GitHub giving them the sizes above. Nothing
was public, and there was no tag.

### Published, and the maintainer's folders (2026-12-07)

The draft and its notes were put to the maintainer. Their word: "Publish it
(Recommended)" (ADR 0081).

- **Published** at 11:41:21 UTC by the session (`gh release edit v0.9
  --draft=false`), a pre-release, the tag `v0.9` on `30a89a8`.
- **Their PS2Native folders** made again from `30a89a8` (`release.ps1 -Parts
  theirs`, 3 s; `release.sh --parts theirs`, 4 s), their game folders as they
  were (`build\measure\release-09-theirs.ps1`). Each was then compared with its
  download file for file, its games and PCSX2's patches aside: `build\kit`
  holds the zip's 494 files and `build/PS2Native` inside WSL the tarball's 599
  (`build\measure\compare-09-linux.sh`), the same bytes (and modes, on Linux),
  and no other file.
- **Their game folders** given its programs by that folder's wizard and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`, 11:43 to 11:44
  UTC). A first run was given the parts unquoted from inside PowerShell, which
  made them an array, and did nothing; the second, the list quoted, did all.
  Each folder's own `ps2n-remake --before-play` had nothing to compile, 1 s
  each.

| Folder | Compiled | Its start run again |
|---|---|---|
| 007 - Agent Under Fire (nine executables) | nothing | 900 frames of its session of 2026-11-17 22:44, 18 of 18 fingerprints |
| Agent Under Fire | nothing | 900 frames of 2026-11-17 18:57, 18 of 18 |
| Gran Turismo 3 | nothing | 900 frames of 2026-11-18 10:27, 18 of 18 |
| Killzone | nothing | 900 frames of 2026-11-17 22:18, 18 of 18 |
| Primal | nothing | 900 frames of 2026-12-05 11:01, 18 of 18 |
| Resident Evil – Code: Veronica X | nothing | no session yet |
| Secret Agent Clank | nothing | no session yet |
| SSX Tricky | nothing | 900 frames of 2026-11-27 15:42, 18 of 18 |

- **Asked again,** the wizard found every folder up to date and changed nothing.
- **Memory cards and sessions** are as they were.
- **The opening** runs for no folder brought up to date: only a game made new
  plays it.
- **Counting once more:** none of this update; SSX Tricky's still counts once
  more after its next session of 3 minutes, as it was waiting to since 0.7's
  update.
- **The website and the README** moved to 0.9: the downloads, the descriptions,
  the hero, the platforms' lines, Phase 5's paragraph with 0.9's figures, the
  roadmap's lead (nine releases), the wizard's steps with the opening, the
  tests' count (1,440), and the date at the foot. The chart of a game's first
  session, which had 0.2's first sessions of other lengths (2026-11-22), now
  has 0.9's against 0.8's and stock PCSX2's, from the table above.

### 0.8's release files and ADR 0080's copies deleted (2026-12-07)

Asked whether to delete them, the maintainer said "Yes, delete them
(Recommended)" to each (ADR 0081). Deleted at about 11:52 UTC, after a look at
what they held: on Windows no link, and no memory card or session but the
measurements' own copies; inside WSL no memory card or session, and the
toolchain's links, removed as links (`build\measure\release-09-delete-linux.sh`).

- **0.8's release files:** on Windows 1.8 GB of `build\release\0.8` (the folder
  for others, both downloads, `check`, `first-kit`, `from-earlier`, `shots`);
  inside WSL 3.12 GB of `build/release/0.8` (the folder for others, the
  tarball, `check`, `first-kit`, `from-earlier`). Their logs, and inside WSL the
  pace record, are kept.
- **ADR 0080's and 0.9's measurement copies:** on Windows about 34 GB, the
  PS2Native folders and games of `build\measure\first80`, `first80o`,
  `first80g` and `first09` and the trial trees `tree-f80`, `tree-p80` and
  `tree-count80`; inside WSL 1.29 GB, `build/measure/first80o-linux`'s
  PS2Native folder. Kept beside them: the logs, the scripts, the pictures, the
  VU step counts (`first80\vu-steps-*.txt`), the press scripts and the profile
  counted in the step (`first80\runtime-80.profdata`).
- **The next release's `-Earlier`** is the game in 0.9's `check` folder, on each
  system.

## Compiling at the menu (ADR 0082)

The maintainer asked on 2026-12-07 whether a game could compile, when the player
pauses in the menu over the game, what the session has met that is not compiled
yet, and then go on running it compiled, "pseudo on-demmand compilation". The
session answered that it could, as medium work, most of it checks, and put a
plan to them, which they approved; ADR 0082 has their words and how they are
read.

### What it builds on (2026-12-07)

Read before anything was changed:
- **The run does not change when compiled code takes over.** Time is counted by
  the blocks PCSX2's recompiler would have formed, whatever carries them out
  (ADR 0011), and the record of those blocks (`runtime/rec_blocks.h`) is the
  runtime's, not the modules'.
- **The EE's provider already puts images in use while a game runs:** the
  executable's at its entry point (`SelectImage`), and an executable the game
  loads itself when memory holds its code (`AdoptLoaded`). Each time it leaves
  the frames of the code no longer in use (`s_unwind_requested`, checked after
  every event test compiled code reaches), which is always safe, and a block
  whose image is no longer in use is identified again when compiled code next
  asks about it.
- **The vector units' and the IOP's providers** give the blocks they have met the
  compiled code there is, whenever they are given another list of it
  (`SetImages`). The IOP's blocks keep their function themselves, which had to be
  given to them too.
- **The modules are loaded once,** before the machine is made (`LoadGameModules`
  in `host/main.cpp`), from beside the runtime or `-modules`.
- **A folder's own compile** compiles only what is new: under a second to 12 s for
  what one session met (ADR 0074), and 14 to 58 s for what an opening of 40 s to 4
  minutes met (ADR 0080), into `work\next-<time>`, which the launcher puts in place
  at the next start.
- **The menu** holds the machine between two frames on the CPU thread
  (`HoldForMenu`), inside the frame's event test.

### The proof: modules put in place partway through a session (2026-12-07)

Before the menu was built: the runtime given `ee::ReplaceImagesInUse`, the IOP's
`SetImages` giving its blocks their functions, and a host option for checks,
`-swap-modules <frame> <folder>` (`game.ps1 -SwapModules`), which loads the
modules of a folder at a frame and puts them in the place of those in use.

`build\measure\pause82-proof.ps1` (13:24 to 13:42 UTC; `pause82-proof.log`), on
the hidden desktop:
- **The programs:** the module tree built with the change, and a PS2Native folder
  made from it (`build\measure\pause82\PS2Native`).
- **The folders:** its wizard made Jak and Daxter and Gran Turismo 3 from their
  discs without the opening (`--no-opening`), so that a first session interprets
  much (A). A full copy of each (A-compiled) ran the game's timed session once;
  what it interpreted was given to the copy as a session's and compiled by the
  copy's own compile (Jak and Daxter 25 s, Gran Turismo 3 17 s).
- **The runs:** the timed session run again whole on A, VU1 on PCSX2's VU thread
  and on the CPU thread: without a swap; with A-compiled's modules put in place at
  frame 1,800 and at frame 5,400; and on A-compiled itself.

Every run was the session at every fingerprint: Jak and Daxter's 167 of 167, Gran
Turismo 3's 173 of 173, 18 runs of 18 (the two first runs included). Windows loaded
the second set of modules, of the same names, from the other folder as modules of
their own. Seconds from frame 1 to the last, and the part of the EE's cycles
interpreted:

| | No swap | Swap at 1,800 | Swap at 5,400 | Compiled from the start |
|---|---:|---:|---:|---:|
| **VU1 on PCSX2's VU thread** | | | | |
| Jak and Daxter | 88.17 (58.56%) | 36.54 (3.72%) | 64.17 (33.70%) | 31.69 (0.00%) |
| Gran Turismo 3 | 48.28 (27.44%) | 19.93 (0.33%) | 33.19 (15.12%) | 18.93 (0.00%) |
| **VU1 on the CPU thread** | | | | |
| Jak and Daxter | 149.44 | 59.01 | 110.60 | 55.39 |
| Gran Turismo 3 | 56.72 | 22.26 | 35.06 | 21.18 |

- **After the swap nothing was interpreted:** in every stretch of 300 frames after
  it, the EE's, the IOP's and the vector units' parts interpreted were 0.000%
  (`pause82\pace\*.txt`). The parts in the table are what ran before the swap.
- **The first stretch after the swap had longer frames** (Jak and Daxter at 1,800:
  71 ms at most, where 8 ms before and after): every block met so far is compared
  with the new images once, as it is asked about again.
- **A fault of the report's, found there and put right:** in the stretch of the
  swap, the IOP's part interpreted read 214,784,810,783,654%. The IOP counted a
  block shape's runs as compiled once it had compiled code, the runs before
  included, so its count of runs interpreted came down at the swap. Each shape now
  keeps the runs it had interpreted (`ShapeRecord::interpreted_runs`), and the
  count only grows.
- **One run each,** beside nothing else but the maintainer's wizard, open and idle:
  a check, not a timing.

### Compiling at the menu, built (2026-12-07)

- **The menu** (`host/menu.cpp`): "Compile new code" under Resume, where the
  session has met code no module in use has (`compile_at_menu::Pending`: the EE's
  pieces recorded for the next compile, the plans of micro code and the IOP's
  blocks that ran interpreted, more of any than when modules were last put in
  place). Its page offers it ("Code met for the first time runs slower until it
  is compiled. Compile it now, while the game waits?"), shows the compile under
  way with a bar of the files compiled, and says how it ended: "Compiled: the
  game runs it at full speed from now on.", with Resume reached first; "It could
  not be compiled", with why; or "Compiling cancelled". Esc or Cancel asks it to
  stop; closing the menu, by Quit or the window's close button, stops a compile
  still running first (`compile_at_menu::Finish`).
- **The notice over the picture,** where the folder can compile: "It may be
  slower now. Press Esc to compile it, or PS2Native compiles it when you close
  the game."
- **`host/compile_at_menu.cpp`:** the record written in `work\paused-<time>` and
  moved among the captures whole; `ps2n-remake --paused` started and read; the
  modules put in place when it says `ready`. Where they cannot be loaded, their
  `ready` and `work\compiled-from.txt` go, so that the next start compiles again.
- **`host/child_process.cpp`:** a program started without a window and read a
  line at a time without waiting: on Windows in a job object that ends it, and
  everything it started, with the job, and ends without Windows' error box any
  of them that meets an exception it does not handle; on Linux in a process group
  of its own.
- **`ps2n-remake --paused`** (`wizard/remake_main.cpp`, `RunPaused`): the folder's
  compile without a window (`QCoreApplication`) and without the compile for how
  the game is played (ADR 0045), its lock taken, saying what it does on its
  output; `work\stop-paused` stops it.
- **`Pipeline::mergeCaptures`** takes `captures\paused-*` among the sessions, in
  the order of their times.
- **`host/main.cpp`:** the session's capture writers taken out of the end of the
  run's report (`WriteEeCapture`, `WriteBiosCapture`, `WriteFunctionsRan`), and
  used for the record too (`WritePausedRecord`), VU1's thread having done what it
  was given; `SwapGameModules` for both systems, refusing a module the system
  answers with from those already loaded, and on Windows asking the loader for no
  box of its own; the checks' options `-swap-modules`, `-swap-modules-event` and
  `-compile-at` (one frame or several).
- **The runtime:** `ee::ReplaceImagesInUse` and `ee::SetEventTestHook`; the IOP's
  blocks given their compiled functions with the shapes', and the runs of a shape
  interpreted before kept (`interpreted`, `interpreted_runs`); the VU's capture
  takes every plan that ran interpreted.
- **A test of a new kind,** in the trees that make modules: `modules-swapped`,
  for every program the `interpreters` kind runs. The program run compiled, then
  again with the tree's modules, copied once into `ps2n\bin\swap-modules` (under
  a lock: tests run side by side), put in place at its event test halfway; the
  second run held to the first at every event test.
- **The scripts:** `game.ps1 -SwapModules '<frame>=<folder>'` and `-CompileAt
  <frames>`, `window-check.ps1 -Runtime`.

### Compiling at the menu, checked without a window (2026-12-07)

`build\measure\pause82-checks.ps1` (13:54 to 14:45 UTC; `pause82-checks.log`), on
the hidden desktop:
- **The programs:** both Windows trees built with every change, and a PS2Native
  folder made from the module tree (`build\measure\pause82b\PS2Native`).
- **The folders:** its wizard made the four timed games from their discs without
  the opening; each run on a fresh copy of the folder made.
- **The runs:** each game's timed session run whole as a first session: without
  compiling; compiling at the menu at frame 1,800, at frame 5,400, and at both
  (`-CompileAt`: the record written, the folder's compile run without a window,
  its modules put in place, the machine held meanwhile); VU1 on PCSX2's VU thread
  and on the CPU thread, Agent Under Fire on the CPU thread alone (with the thread
  its runs do not repeat, ADR 0051). Then, on the copy compiled at frame 1,800
  (VU thread on), the session's own record as it wrote it at its end given to the
  folder as a session's, the folder's compile before its next start, its modules
  put in place as the launcher puts them, and the session run again on it.

Every run was the session at every fingerprint: 32 of 32 (Jak and Daxter's 167,
Gran Turismo 3's 173, Agent Under Fire's 180, Killzone's 186).

Seconds from frame 1 to the last, the compile at the menu included (the machine
held while it compiles), with VU1 on PCSX2's VU thread (Agent Under Fire on the
CPU thread); the compile's seconds; the part of the EE's cycles interpreted:

| | Without | At 1,800 | At 5,400 | At both | After the session |
|---|---:|---:|---:|---:|---:|
| Jak and Daxter | 87.6 (58.56%) | 61.6, 23.1 (4.35%) | 88.9, 23.7 (33.70%) | 72.3, 23.3 + 11.6 (4.09%) | 32.1 (0.00%) |
| Gran Turismo 3 | 51.2 (31.84%) | 49.6, 11.1 (21.65%) | 53.0, 11.2 (22.77%) | 56.2, 10.9 + 9.6 (17.81%) | 19.7 (0.00%) |
| Agent Under Fire | 34.2 (0.56%) | 49.2, 16.4 (0.20%) | 40.8, 14.9 (0.40%) | 52.5, 14.4 + 13.1 (0.20%) | 21.9 (0.00%) |
| Killzone | 54.5 (0.24%) | 110.9, 60.8 (0.19%) | 102.0, 60.5 (0.21%) | 104.1, 60.7 + 4.3 (0.19%) | 33.2 (0.00%) |

With VU1 on the CPU thread: Jak and Daxter 151.7, 85.0, 134.5, 95.9; Gran Turismo
3 59.1, 57.4, 61.8, 69.5; Killzone 74.6, 129.6, 118.1, 118.7; the compiles as long.

- **A first compile at the menu takes what the compile of a game's opening took**
  (ADR 0080): it compiles the files of everything the session has met so far, at
  either frame the same files: Jak and Daxter 301 of 369, Gran Turismo 3 68 of
  138, Agent Under Fire 42 to 44 of 454, Killzone 60 of 122. A second compile in
  the same session took only what was new: 4 to 13 s (Agent Under Fire's 13.1 s;
  corrected at 0.10's release from "4 to 12 s", which the table does not bear out).
- **What it gains depends on when the game meets its code.** Jak and Daxter meets
  most of this session's code in its first 1,800 frames: compiled there, the
  session ran in 38.5 s besides the compile's 23.1, where 87.6 s without it.
  Gran Turismo 3 meets much of
  it later, and Killzone's micro code too (7% of the vector units' blocks still
  interpreted after the compile at 1,800): there it gained little in this
  session. Agent Under Fire interprets almost nothing on this computer.
- **The compile after the session** compiled only what the session met after the
  compile at the menu: Jak and Daxter 70 of 370 files in 12 s, Gran Turismo 3 60
  of 139 in 18 s, Agent Under Fire 36 of 454 in 14 s, Killzone 37 of 122 in 28 s.
  The session then ran with nothing interpreted.
- **The folder after a compile at the menu:** its record in
  `captures\paused-<time>` (five files), named in `merged.txt`, and the modules
  in a ready `work\next-<time>`; after two, two of each, the launcher taking the
  newer.
- **The pace records** after the fix of the IOP's count: no part interpreted above
  100% anywhere; after the compile the parts are those of code met after it (the
  IOP's 0.01 to 0.07%).
- **One run each,** beside nothing else but the maintainer's wizard, open and idle:
  a check, not a timing.

### A fault of a measurement script's, and what it touched (2026-12-07)

The first run of the faults' batch (`pause82-faults.ps1`, 14:45 UTC) looked its
game's line up by piping `Read-List` into `Where-Object`, which passes the whole
list on as one object, so that `$row[1]`, meant to be Jak and Daxter's disc
image, was Gran Turismo 3's line:
- **Its first step,** which takes away the folder the wizard made of the game to
  make it again, matched the measurement folder of Gran Turismo 3 that the
  checks had made (`build\measure\pause82b\PS2Native\games\Gran Turismo 3 -
  A-Spec`), and deleted it. Its copies were kept, and nothing needed it any more.
- **The wizard it then started** was given the line as one `--image` path, which
  names nothing, and waited at its message on the hidden desktop. The line holds
  the path of the session of the maintainer's own Gran Turismo 3 folder the
  timings run (`timed.txt`), only as part of that string.
- **Found** a minute later by the wizard's idleness; the batch and its wizard
  stopped (both the session's own). The maintainer's Gran Turismo 3 folder was
  looked at: nothing in it written or made since 14:44 (its last change, 11:43,
  is the 0.9 update's).
- **Put right:** the batches look the line up with `foreach`, as the release's
  scripts do, stop where its disc image is not there, and match a folder by the
  exact `image=` line of its `make.txt`.

### When compiling at the menu goes wrong (2026-12-07)

`build\measure\pause82-faults.ps1` (14:48 to 14:56 UTC; `pause82-faults.log`): on
fresh copies of the Jak and Daxter folder the checks made, its timed session run
whole with VU1 on the CPU thread, something going wrong at frame 1,800:

| Fault | What the runtime said | The run |
|---|---|---|
| The copy's compiler taken away | not compiled, in 0.2 s: "The toolchain is not whole: ...\clang-cl.exe is missing." | 151.1 s, the session at all 167 fingerprints |
| `ps2n-remake` stopped 3 s into its compile | not compiled, in 3.1 s: "The game's compile ended with -1." | 156.7 s, the same |
| `-SwapModules` from a folder whose `ps2n-game.dll` is 4,096 bytes of 0x5A | cannot load it (error 193); the modules could not be put in place | 150.6 s, the same |

In each the game went on as it was, interpreting, and the copy kept no
modules marked ready. The record written for the first two stays among the
captures, for the next compile. No box of Windows' showed: the hidden desktop's
watch, which stops a runtime with a box open, stopped none.

### The menu in a window (2026-12-07)

`build\measure\pause82-window.ps1`: a first session of a fresh copy of the Jak
and Daxter folder, in a window of 1280 by 720 on the measurement's hidden
desktop, muted, drawn with Direct3D 12 so that it can be photographed, its own
runtime (`window-check.ps1 -Runtime`), keys sent at set seconds.

- **The first run (14:57 UTC)** showed the page offered, compiling (its stage
  said, a bar moving to and fro before the files are counted) and compiled
  (25.4 s), and the game went on with the modules. The session written down,
  run again without a window and without compiling, was the session at every
  one of its 38 fingerprints.
- **A fault of the menu's, found there:** when a compile ended, its page changed
  under the same window, and no item took the focus (on the other pages, the
  item a page reaches first has it as the page appears). The next key gave it the
  focus and did nothing else, so the keys meant for Back, then Reboot, ended on
  the first page, and Reboot was never chosen. A player on the keyboard or a
  controller would have met the same. Each stage of the page is now a window of
  its own: offered, Compile has the focus; under way, Cancel; ended, Resume (or
  Back where it failed or was cancelled).
- **A controller connected to this computer** was given to that run's player
  1, as a game gives one where the controls are the defaults (ADR 0060). The
  runs after it write the game's controls beforehand, keys only, so that no
  controller of this computer's is given anything (as `players-64.ps1` did).
- **The run again with the fix (21:17 UTC), the controls written beforehand:** no
  controller given to anyone. The menu opened at 43 s; Compile new code; its page
  offered, Compile reached first; compiled in 24.5 s; the page that says so with
  Resume reached first; Back to the first page, which no longer offered to
  compile; Reboot, its question with Back reached first, Reboot chosen: the game
  rebooted at frame 1,973 and came back to its title, running on the modules
  compiled at the menu. The session written down (4,653 frames, the compile at the
  menu and the reboot in it), run again without a window and without compiling,
  was the session at every one of its 93 fingerprints, the reboot at the same
  frame.
- **A second fault of the menu's, found by the cancel run (21:23 UTC):** after a
  compile was cancelled, its page kept saying so: Compile new code chosen again
  opened "Compiling cancelled", and the key meant for Compile chose its Back. A
  compile that has ended is now forgotten when its page is left
  (`compile_at_menu::Acknowledge`), and the page offers to compile again.
- **The cancel run with that fix (21:27 UTC):** no controller given. Compile new
  code; Compile; Esc 4 s into the compile: "Compiling cancelled", with Back
  reached first, the compile stopped after 4.2 s. Back; the first page offered it
  again, reached first; Compile; 7 s in, the bar at 159 of 257 files, the window's
  close button pressed twice, 4 s apart: the second press was taken as Quit chosen
  on its question (only a press while the question shows is), and the game
  ended, its compile stopped first (after 11.2 s). The photograph taken just
  before the second press still showed the compile's page: on the hidden desktop,
  under twenty compiles at once, its picture lags. The copy's compile before its
  next start then compiled what the two stopped compiles had left, 68 of 370
  files, in 12 s. The session written down, run again without compiling, was the
  session at every one of its 39 fingerprints.

### Every test on Windows (2026-12-07)

`build\measure\pause82-tests.ps1`, with every change (21:30 to 22:05 UTC):
- **The development tree:** 1,440 passed, none failed, skipped or disabled; the
  tools' unit tests 4.
- **The tree that makes modules:** 1,501 passed, none failed or skipped, 13
  disabled: 0.9's twelve, and the new kind's run of the program whose
  comparisons are unsteady with link-time optimization (`dma/vif/stcycl`). The
  1,501 are 0.9's 1,429 and 72 `modules-swapped`.
- **A fault of the new kind's own, found by its first run:** every
  `modules-swapped` test ended within 0.02 s, ctest saying SEGFAULT: CMake 3.31
  stops with an access violation at `file(LOCK ... GUARD FILE)` in a script run
  with `-P`, which has no file to guard. The lock taken around the copy of the
  modules is now `GUARD PROCESS`, released after the copy.

### Linux, inside WSL 2 (2026-12-07)

`build\measure\pause82-linux.ps1` (22:04 to 22:24 UTC; `pause82-linux.log`,
`pause82-linux-check2.log`), the working tree carried into the clone:
- **The development tree:** 1,440 passed, none failed, skipped or disabled; the
  tools' unit tests 4.
- **The tree that makes modules:** 1,500 passed, none failed or skipped, 13
  disabled (0.9's twelve, and the new kind's run of the same program); 0.9's
  1,428 and 72 `modules-swapped`.
- **A PS2Native folder** made from it by `kit.sh`
  (`build/measure/pause82-linux/PS2Native`); its wizard made Jak and Daxter from
  its disc without the opening, out of sight, on half the processors.
- **The timed session run whole on two copies,** VU1 on PCSX2's VU thread:
  without compiling, 141.7 s from frame 1 to the last, 58.57% of the EE's cycles
  interpreted; compiling at the menu at frame 1,800 (`-compile-at`), 64.1 s, 22.0
  of them compiling (301 of 369 files, ten at a time), 4.35% interpreted. Both
  were the session at every one of its 167 fingerprints. Linux loaded the second
  set of modules, of the same names, from the other folder as objects of their
  own (`dlopen`).
- **The first run of the check** ran nothing: its script had not put the BIOS in
  the environment (`PS2N_BIOS`), which the runs take it from.
- **The clone given back to its commit** after (`build\measure\pause82-wsl-clean.sh`).

### The maintainer's answers (2026-12-07)

Asked, with every check done, whether to commit and push, whether their game
folders get these programs now, whether to make a release, and whether to delete
the step's copies, the maintainer answered "Commit and push (Recommended)", "Now,
to try it (Recommended)", "After you've tried it (Recommended)" and "Yes, delete
them (Recommended)". ADR 0082 has how they are read.

### Their folders, and the copies deleted (2026-12-07)

- **The commit:** `cee3508`, at 22:30 UTC, pushed.
- **Their folders,** at their word (22:30 to 22:33 UTC; `update-games-82.log`,
  `build\wsl\update-games-82.log`): their PS2Native folder made again from the
  commit, then each of its ten game folders brought up to date by its wizard.
  Two of the ten the maintainer had made that day with 0.9's wizard: Jak 3, and
  Silent Hill 2 – Director's Cut. Each compiled nothing (its own compile found
  nothing new, in a second); Primal's modules, compiled after its session of that
  morning and waiting for its next start, were put in place. The start of a
  session of each of the six that have one (900 frames), run again with the new
  programs, was the session at 18 of 18 fingerprints. Asked again, the wizard
  changed nothing, and no memory card changed. Inside WSL, the PS2Native folder
  made again from the commit; it has no game.
- **The copies deleted** (22:31 UTC): on Windows 62 folders, 28.9 GB, after a look
  for links (none): the PS2Native folders and games of `build\measure\pause82`
  and `pause82b`, the copies the checks ran on, and the runs' folders under
  `build\windows-clang\ps2n\tests\game` and `build\game`. Inside WSL
  `build/measure/pause82-linux`'s PS2Native folder, copies and runs, 2.4 GB, its
  twelve links, which pointed outside it, removed as links
  (`build\measure\pause82-delete-linux.sh`). Kept: the logs, the scripts, the pace
  records and the window checks' pictures.

## 0.10 (ADR 0083)

The maintainer's words of 2026-12-07, after ADR 0082 was committed and given to
their folders: "We don't have much users, release 0.10 I'll test after. Also
update README and update all the numbers and outdated info on the website. Also
remove the roadmap section." 0.10 is made as 0.9 was and published once its
checks pass; ADR 0083 has how the words are read.

### Made and tried (2026-12-07)

The version was committed and pushed with ADR 0083's record as `888c9f7` (22:58
UTC). Every part ran from that commit, the tree differing from it in no file:

- **Windows:** `release.ps1 -Parts
  first,training,profile,build,test,kit,unpacked,earlier` on the hidden desktop,
  22:58 to 23:31 UTC (`build\measure\release-10-a.ps1`).
- **Linux:** inside WSL `release.sh` with the same parts, 22:58 to 23:39
  (`release-10-linux.ps1`); its clone at the commit, no file differing from it.
- **The logs** are in `build\release` (`release-0.10a.log`),
  `build\release\0.10\logs`, `build\wsl` (`release-0.10.log`) and, inside WSL,
  `build/release/0.10/logs`.

**The training folders,** seven on each system, were brought up to date by the
wizard of a first PS2Native folder made from the tree. Each one's own
`ps2n-remake --before-play` found "nothing new" (1 s): 0.10's recompiler and
headers are 0.9's.

**The runtime's profile of play,** counted anew from the same seven training
runs, every run of a session the session at every fingerprint compared:
- **Windows:** 392 s; 5,593 functions (0.9's: 5,583).
- **Linux:** 732 s; 5,258 functions.
- **The release trees** were built with them: 75 s on Windows, 80 s on Linux.
  The profiles before are kept beside them
  (`build\pgo\runtime-windows-before-0.10.profdata`,
  `build/pgo/runtime-linux-before-0.10.profdata`).

**The tests,** none skipped:
- Windows' release tree, 1,501 passed and 13 disabled;
- Linux's release tree, 1,500 passed and 13 disabled; its development tree,
  1,440 of 1,440;
- the tools' unit tests, 4 of 4 on each;
- the disabled ones are the comparisons of `dma/vif/stcycl` in a runtime built
  with link-time optimization, ADR 0082's new `modules-swapped` test of it among
  them.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.10-windows-x64.zip` | 115,572,640 | `4320cf4418405a7f6e65ccfdf1bf4214d0703e9fd91228854cb39793fa592368` |
| `PS2Native-0.10-linux-x64.tar.xz` | 145,253,068 | `5f0fc1d5eb8dcd5b5abddf02f1ffb88dfc5d1bbe6141e40d4eb7c1a1ea5e45af` |

- **The folders:** 494 files on Windows, 599 on Linux, as many as 0.9's.

**Each download, unpacked elsewhere:**
- **Its runtime** read Primal's `.chd` with nothing but the system on `PATH`.
- **Its wizard** made Jak and Daxter from the disc image, every default
  accepted, the game's opening played and compiled: 327 s on Windows, 308 s
  inside WSL, while the other system worked beside it. Asked again, it found
  the folder up to date.
- **The maintainer's session** (`build\measure\sessions\jak\20261119-110909`)
  ran whole from the folder made as the session at every one of its 167
  fingerprints: 91 s on Windows and 61 s inside WSL (VU1 on the CPU thread,
  nothing drawn), with 0.01% and 0.02% of the EE's cycles interpreted.
- **A copy of the folder 0.9's download made** was brought up to date by 0.10's
  wizard; its own `ps2n-remake --before-play` found "nothing new", with no
  module made, on both systems. The start of the session ran from it as the
  session: 18 of 18 fingerprints on Windows, 12 of 12 inside WSL.

### Timed (2026-12-08)

Alone on the computer (`build\measure\release-10-time.ps1`, 23:39 UTC on
2026-12-07 to 00:32 on 2026-12-08), ten rounds in turns, against stock PCSX2
v2.9.198 built as its releases are, with its VU thread on, the compiled games
with VU1 on PCSX2's VU thread (`time-games.ps1 -Rounds 10 -Mark R10`;
`build\release\release-0.10-time.log`). The measurement folders' modules are
those 0.9 was timed with, of 2026-12-05, each run by the release's runtime and
by stock PCSX2's:

| Game | Stock PCSX2 (s) | Compiled (s) | Ratio | 0.9's | The session at every fingerprint |
|---|---:|---:|---:|---:|---|
| Jak and Daxter | 33.57 | 30.73 | 0.92 | 0.91 | in 20 of 20 runs |
| Gran Turismo 3 | 18.36 | 18.18 | 0.99 | 0.99 | in 20 of 20 |
| Agent Under Fire | 26.67 | 20.39 | 0.76 | 0.77 | in 0 of 20, as with 0.9: its runs with the VU thread on part from the session |
| Killzone | 33.16 | 31.04 | 0.94 | 0.93 | in 20 of 20 |

- **Inside WSL** (`release.sh --parts stock,time --rounds 10`,
  `build\wsl\release-0.10-time.log`): Jak and Daxter 35.55 s where stock PCSX2
  took 36.79 s, 0.97 (0.9's: 0.96), every run the session at every one of its
  167 fingerprints.
- **Each ratio is within a hundredth of 0.9's.**

### The notes, the draft, and published (2026-12-08)

- **The notes,** `build\release\notes-0.10.md`, were written from 0.9's and these
  records. At the maintainer's word they were not put to them first (ADR 0083).
- **The draft,** a pre-release on `888c9f7`, was made by `release.ps1 -Parts
  draft` (00:34 UTC). The records written since that commit (this section's
  first part, and ADR 0083's) were set aside while it ran (`git stash`) and put
  back: the draft part refuses a tree with changes, and makes its tag on the
  commit checked out. GitHub gave the files 110 MB and 139 MB.
- **Published** at 00:34:37 UTC by the session (`gh release edit v0.10
  --draft=false`), a pre-release, the tag `v0.10` on `888c9f7`.

### The website and the README (2026-12-08)

At the maintainer's word: "update README and update all the numbers and
outdated info on the website. Also remove the roadmap section" (ADR 0083).

- **The roadmap section removed,** with its link in the navigation, its script
  (the line drawn as far as the work had come) and its styles. "Read more" takes
  its lighter band and points to docs/history.md for the phases; the closing
  section's top edge no longer dissolves from a dark band. What the roadmap's
  platforms' lines said of Linux is now in the download section's "What to
  know".
- **0.10 wherever a version is named:** the download (files, sizes, SHA-256),
  the descriptions, the hero, the closing words, the date at the foot.
- **Compiling at the menu** wherever the page said that code met for the first
  time is compiled when the game closes: the download's five steps, "Code that
  no one saw coming" and its loop, "What is static", the ADR 0040 card. "The
  same run" says that a session compiled so runs again as itself; the note of
  the chart of first sessions has the compiles' seconds.
- **The first chart** had 0.2's ratios of 2026-11-22 against stock PCSX2 with VU1
  on its main thread, and stock PCSX2's default as a third bar. It now has,
  against stock PCSX2 with its VU thread on, 0.2's ratios and 0.10's.
- **"Measured"** says in its lead which computer and which stock PCSX2; the
  tests' tile has 1,501 and 1,500 with thirteen not run, and the interpreters'
  tile what 0.9 gained.
- **"One loop, both sides"** shows the code `ps2n-recomp` 0.12.0 writes
  (`PS2N_BLOCK_START(blocks[10], …)`), generated again to check: it had shown
  an earlier version's `(10, …)`.
- **docs/site/README.md's table** of where each number comes from lost the
  roadmap's rows, 55 rows now 27. The README has 0.10's numbers, each release's
  own left to its notes and to this log.
- **Looked at** in headless Brave with reduced motion: the script ran without
  an error, the bands alternate, and the charts' bars stand where their
  numbers say.

### Their folders given 0.10, and 0.9's release files deleted (2026-12-08)

Asked once 0.10 was published, the maintainer answered "Yes, give them 0.10
(Recommended)" and "Yes, delete them (Recommended)" (ADR 0083). Done at 09:10
UTC (`build\measure\release-10-theirs.ps1`), the records written since
`888c9f7` set aside while it ran:

- **Their PS2Native folders** made again from `888c9f7` (`release.ps1 -Parts
  theirs`, 9 s; `release.sh --parts theirs`, 4 s), their game folders as they
  were. Each was then compared with its download file for file, its games and
  PCSX2's patches aside: `build\kit` holds the zip's 494 files and
  `build/PS2Native` inside WSL the tarball's 599
  (`build\measure\compare-10-linux.sh`), the same bytes (and modes, on Linux),
  and no other file.
- **Their ten game folders** given its programs by that folder's wizard and
  checked (`update-games.ps1 -Parts saves,update,remake,check,again`, 70 s;
  `build\measure\update-games-0.10.log`). They had `cee3508`'s programs since
  the night before. Each folder's own `ps2n-remake --before-play` had nothing
  to compile, 1 s each. The start of a session of each of the six that have
  one (007 – Agent Under Fire, Agent Under Fire, Gran Turismo 3, Killzone,
  Primal and SSX Tricky), run again with the new programs, was the session at
  18 of 18 fingerprints; Jak 3, Resident Evil – Code: Veronica X, Secret Agent
  Clank and Silent Hill 2 – Director's Cut have no session yet. Asked again,
  the wizard changed nothing; no memory card changed, and every session is
  there. SSX Tricky still counts once more after its next session of 3
  minutes, as it has waited to since 0.7's update.
- **0.9's release files deleted** (09:13 UTC), after a look at what they held:
  no memory card and no session on either system. Inside WSL eight links to the
  maintainer's BIOS dumps, removed as links first, the dumps looked at after and
  as they were (`build\measure\release-10-delete-09-linux.sh`); on Windows no
  link or other reparse point. Deleted: the PS2Native folder, the downloads, the
  `check`, `first-kit` and `from-earlier` folders, and on Windows the wizard's
  pictures (`shots`): 1.94 GB on Windows and 3.25 GB inside WSL. Kept: the logs,
  and inside WSL the pace record (`check-pace.txt`), as for 0.8.

## A session's end after a compile at the menu (ADR 0084)

The maintainer played Jak 3 and Silent Hill 2 – Director's Cut on 2026-12-09,
with 0.10's programs. Then they asked:
- why Silent Hill 2 showed the notice of code met for the first time soon after
  it started, though its folder had compiled its opening;
- and why Jak 3 compiled something when it was closed, when the menu had had
  nothing left to compile.

Their words, and the answers they gave, are in ADR 0084.

### What their folders' logs showed (2026-12-09)

Read where they are (`last-run.log`, `work\remake.log`, the records in
`captures` and `sessions`); nothing in the folders was changed.

- **Silent Hill 2's notice.** Its opening, which 0.9's wizard played on
  2026-12-07, pressed START at frame 600, then CROSS and START in turn every 300
  frames, on an empty memory card.
  - **Where the session went another way.** The session met nothing new before
    frame 600; the maintainer first touched the controller at frame 1,289.
    From frame 630 (12.6 s at 50 frames a second) it met code the opening had
    not. The logs do not say which processor's code came first.
  - **What it met, in all:**
    - 262 blocks of IOP code, where the opening had 7,895;
    - 17 blocks of micro code, where the opening had 129;
    - 35 blocks of code loaded outside the executable, at `01F26000`, where
      the opening had met other code. Four of the addresses are in both, with
      other words.
  - **How much it cost.** None of the executable's code ran interpreted. The
    interpreted code was at most 1.30% of the IOP's blocks and 1.28% of the
    vector units' blocks in any half second, and the game showed 49.95 frames
    a second where the console shows 50.
  - **The notice.** It shows for any new code (ADR 0055), so it was shown
    twice. A compile at the menu (6.9 s, 36 of 113 files) took all of it, and
    nothing new was met after.
  - **Not counted yet.** The session had 5,875 frames, under ADR 0045's 3
    minutes, so the compile for how the game is played waits for a longer one.
- **Jak 3's compile at closing.** The first session (10:43 to 10:59, three
  compiles at the menu) ended with ADR 0045's compile for how the game is
  played, which runs once for a game, after its first session of 3 minutes or
  more. It took 3 min 19 s:
  - 501 files compiled to count;
  - the session's first 10,800 frames run again (the session at every one of
    216 fingerprints);
  - 497 files compiled with the counts.

  It was not new code. The second session's end compiled nothing.
- **A defect of 0.10's (ADR 0082).** `Pipeline::mergeCaptures` named in
  `merged.txt` every folder under `sessions`, the one still being played among
  them, though that folder holds none of its record until the session ends.
  - **What it did.** A compile at the menu runs while the session is played, so
    it named the session. At the session's end the compile after it passed over
    the session's record ("nothing new"), and so would every compile after.
  - **Jak 3's second session** (11:48 to 14:32, five compiles at the menu, the
    last at 13:25) lost what it met after 13:26:
    - 20,616 blocks of loaded code;
    - 33 blocks of micro code;
    - 1 block of IOP code.

    Its report counts the same 33 and 1 as still interpreted at its end.
  - **What lost nothing.** Jak 3's first session and Silent Hill 2's: each
    session's record holds the same blocks as its last compile at the menu's,
    which came less than a minute before the game was closed.
  - **Why ADR 0082's checks missed it.** The check of a session's end
    (`build\measure\pause82-checks.ps1`, "after") made the session's folder
    only after the run, and put the run's record in it then.
  - **Known since 2026-12-02 as a trap of checks.** A compile takes an empty
    session folder for merged. Until ADR 0082 no compile ran while a session
    was played.
- **Jak 3's notice:** 138 times in the second session's 2 h 38 min of play.
  - Code met for the first time ran in 5,447 of 18,902 half seconds: 2.35% of
    the EE's cycles in all, at most 34% in one half second.
  - The game showed 59.93 frames a second, as the console does. 2 of its 1,890
    stretches of 300 frames fell under 99% of that: the first, and one an hour
    and 25 minutes in.

### Jak 3's lost code compiled (2026-12-09)

At the maintainer's "Yes, at its next start (Recommended)", the repair was
tried first on a copy (`build\measure\repair84-jak3.ps1`, on the hidden
desktop).
- **The copy.** In a copy of the folder in `build\measure\repair84`, the line
  `20261209-114807` was taken out of `captures\merged.txt`. The copy's own
  `ps2n-remake --before-play` then merged that session and found exactly what
  it had lost:
  - outside blocks 129,594 to 150,210;
  - VU blocks 2,181 to 2,214;
  - IOP blocks 12,550 to 12,551.

  It compiled 242 of 611 files in 56 s, ended with 0 after 68 s, and named
  the session again. A second start had nothing new.
- **Their folder.** The same line was taken out of their folder's
  `merged.txt` at 17:00 UTC, no game running, and nothing else changed. Its
  next start compiles the same, about a minute, in the launcher's window.

### Why Jak 3 keeps meeting new code (2026-12-09)

At the maintainer's "Yes, look into it (Recommended)". Jak 3's records were
read from the copy in `build\measure\repair84`; nothing was run.

- **What its sessions meet for the first time is code the game loads.** None
  of it is in the executable. In the second session it was 78,641 blocks
  (510,646 words), and none of them was in the folder's captures when the
  session began. They came steadily over the whole session, and the compiles
  at the menu did not stop them:

  | When | New blocks |
  |---|---:|
  | 11:48 to 11:55, before the first compile at the menu | 9,263 |
  | to 12:24 | 15,051 |
  | to 13:02 | 16,157 |
  | to 13:11 | 3,092 |
  | to 13:25 | 14,462 |
  | to the end at 14:32 | 20,616 |

- **Half of it is the same code at another address.** 42,334 of those blocks
  (54%) have the same words as a block met at another address, in an earlier
  record or in the same session. Counting only blocks of four words or more,
  it is 20,736 of 45,164 (46%).
  - 26,879 (34%) had been compiled before the session began, at other
    addresses.
  - 8,022 (10%) are at an address where other code had been compiled.
  - 6,508 (8.3%) had been compiled before at the same place in a 4 KB page,
    elsewhere. PCSX2's recompiler ends a block at each 4 KB page
    (`recRecompile`, "breaks blocks at 4k page boundaries"), and time is
    counted by its blocks (ADR 0011).
  - Two examples: a block of 27 words is at `013F295C` and `016E8DFC`, and
    one of 116 words at `01402438` and `016F88D8`. The distances between copies
    vary, as where a heap places what it loads.

  PS2Native compiles code run outside an executable for the address it was met
  at, every version of each address in images of its own (ADR 0057). The same
  code loaded at another address is new to it, and is compiled again for that
  address when a session has met it there.
- **What it costs, and the notice.** The interpreted part of the EE's cycles,
  over each quarter of an hour of the session (`pace.txt`, stretches of 300
  frames; there it counts all the EE's interpreted cycles):

  | Minutes | Mean | Most in a stretch |
  |---|---:|---:|
  | 0 to 15 | 0.78% | 2.61% |
  | 15 to 30 | 14.86% | 29.76% |
  | 30 to 45 | 6.97% | 33.08% |
  | 45 to 60 | 0.11% | 1.39% |
  | 60 to 75 | 1.02% | 2.48% |
  | 75 to 90 | 0.57% | 3.67% |
  | 90 to 105 | 0.19% | 0.93% |
  | 105 to 120 | 0.07% | 0.45% |
  | 120 to 135 | 0.00% | 0.01% |
  | 135 to 150 | 0.12% | 1.78% |
  | 150 to 158 | 0.07% | 0.64% |

  The notice, for any new code (ADR 0055), at most once a minute, was shown 138
  times in the 158 minutes of play. Some stretch of the session interpreted
  something in 145 of those minutes.
  - **With 1% of a processor's work, ADR 0035's rule:** 44 minutes, mostly the
    first 35 and minutes 59 to 76.
  - **With 5%:** 16 minutes.
  - **Only where the game fell behind the console while new code ran:** one
    stretch, at frame 307,500 (an hour and 25 minutes in), at 59.17 frames a
    second, 0.11% of the EE's cycles interpreted. The only other stretch under
    99% of the console's pace was the first, at 58.95, which ran no new code.
  - **Short hitches** (a frame of more than 25 ms on the CPU thread) came in 20
    stretches, 19 of them with new code: 1.2% of the 1,551 stretches that ran
    any, 0.3% of the 339 that ran none. They were no more frequent where more of
    it ran: 2 of the 408 stretches with 1% or more, 17 of the 1,143 with less.
    So they seem to come with what is met for the first time, rather than with
    how much of it is interpreted.

  These are estimates from 5-second stretches, where the notice reads half
  seconds. A half second can pass a share its stretch as a whole does not, so
  the rule would pass in at least these minutes.

### The fix, checked as a session is played (2026-12-09)

At the maintainer's "Fix and test it (Recommended)":
- **The rule.** A record is merged, and named in `merged.txt`, only once one of
  its five files is there (`wizard/merge_plan.h`, which `mergeCaptures` asks).
  A record named already is merged again only where it holds a kind of file
  the folder's captures lacked when the compile began. Before, the functions'
  order (`functions-ran.txt`) was looked for again after each record, and only
  the first such record was merged again for it; now each is, in time order, a
  case only a folder whose own order was lost meets.
- **The unit test** `unit/wizard` holds the rule: a session still being played,
  with none of its record, is neither merged nor named; once its record is
  there it is merged once.
- **Both Windows trees built** with it (`build\measure\merge84-build.ps1`),
  and a PS2Native folder made from the module tree by `kit.ps1`
  (`build\measure\merge84\PS2Native`).

**The check** (`build\measure\merge84-check.ps1`, on the hidden desktop,
17:05 to 17:13 UTC):
- **The folder.** The folder's wizard made Jak and Daxter from its disc
  (`--auto --no-opening`, 14 s). Two copies were made of it: one given 0.10's
  `ps2n-remake.exe` from `build\release\0.10`, the other as made.
- **The session's folder.** On each copy it was made before the run, as the
  runtime makes it at a session's start: its memory cards, and the game's
  settings and patch files.
- **The run.** The timed session (`build\measure\sessions\jak\20261119-110909`,
  8,357 frames) was run whole, compiling at the menu at frame 1,800
  (`-CompileAt`).
- **After the run.** The run's record was put into the session's folder, and the
  folder's compile after a session ran, as the launcher starts it. The session
  was then run again on what that compile put in place.

| | 0.10's program | With the fix |
|---|---|---|
| `merged.txt` after the compile at the menu | the session and the record of the pause | the record of the pause |
| The compile after the session | "nothing new", 0 s | the session's record merged; 70 of 370 files compiled, 21 s |
| The folder's code outside the executable, micro code, IOP code, in blocks | 26,788, 1,279, 8,311, as before the session | 27,892, 1,656, 8,388, the session's whole record |
| Run again: interpreted | 1,104 blocks outside the executable, 367 of VU1, 77 of the IOP; 0.62% of the EE's cycles | no block of these; 3,133 of the EE's 41.6 billion cycles (0.00%) |
| Run again: code met for the first time | in 218 of 277 half seconds, from frame 1,830 | in none |

Each of the four runs was the session at every one of its 167 fingerprints.
Nothing here was timed for a claim. The Linux tests ran in WSL during the
second copy's runs, and its compile at the menu took 34.5 s where the first
copy's took 24.8 s.

### Every test on both systems (2026-12-09)

- **Windows** (`build\measure\merge84-tests.ps1`, on the hidden desktop, from
  17:13 UTC), the trees built by `merge84-build.ps1`:
  - **The development tree:** 1,440 passed, none failed, skipped or disabled;
    the tools' unit tests 4, `unit/wizard` among them (16 min).
  - **The tree that makes modules:** 1,501 passed, none failed or skipped, 13
    disabled, as in 0.10's release tree (11 min).
- **Linux, inside WSL 2 (Ubuntu 22.04)** (`build\measure\merge84-linux.ps1`,
  17:05 to 17:27 UTC; logs `build\wsl\merge84-*.log`), the working tree
  carried into the clone (`-Sync tree`), both trees configured again and built:
  - **The development tree:** 1,440 passed, none failed, skipped or disabled;
    the tools' unit tests 4, `unit/wizard` among them.
  - **The tree that makes modules:** 1,500 passed, none failed or skipped, 13
    disabled, as in 0.10's release tree.
  - **The clone given back to its commit** after
    (`build\measure\merge84-wsl-clean.sh`).
- **A comment of `wizard/pipeline.cpp`** was made exact while the Windows tests
  ran. Its code is the code tested; the tree that makes modules was built again
  from it after (`ps2n-wizard` and `ps2n-remake`).

### The maintainer's answers (2026-12-09)

Asked once every test had passed, the maintainer answered "Commit and push
(Recommended)", "Now, after the commit (Recommended)" for their folders, "Only
when it slows the game (Recommended)" for the notice, and "Yes, delete them
(Recommended)" for the copies. ADR 0084 has the questions and how the answers
are read: the fix committed and pushed with these records, their folders given
its programs after, the copies deleted, and the notice a step of its own,
shown only where the game falls behind the console's pace for a few seconds
while it runs new code, put to them before it goes into their folders or a
release.

### Committed, and their folders given it (2026-12-09)

- **Committed and pushed** as `c8865ab`, dated as the maintainer asked.
- **Their PS2Native folders made again from it:** inside WSL
  (`scripts/linux/update-games.sh`, exit 0; `build/PS2Native` has no games)
  and on Windows (`scripts\windows\update-games.ps1`, 17:52 to 17:55 UTC, no
  game running; its log is `build\measure\update-games-84.log`). The Windows
  folder's licences name the commit.
- **Their ten game folders.** Each was brought up to date by the wizard
  ("Made with another build of PS2Native 0.10"), then its compile before play
  ran:
  - every folder but Jak 3 found nothing new (1 to 2 s);
  - Jak 3 merged the session `20261209-114807` and compiled what it had lost:
    242 of its 611 files were made again, and the 231 of them that came to
    other code were compiled, in 71 s.

  Each folder with a session ran 900 frames of its latest session again with
  its new programs, and was the session at all 18 fingerprints. Resident Evil
  – Code: Veronica X and Secret Agent Clank have no session. Jak 3's run
  interpreted 4,399 of its 4,423,188,542 EE cycles. The memory cards were as
  before, and the wizard, asked again, found every folder up to date.
- **Jak 3 counts once more.** The update brought the folder up to date, and
  its compile before play then compiled code for it. So the folder is marked
  to count again (`work\count-again.txt`, "0.10"; `ps2n-remake` writes it
  where a folder brought up to date compiles, its counts being of earlier
  code: ADR 0048, ADR 0072). After its next session of 3 minutes or more it
  counts and compiles again at closing, as after its first session (3 min 19
  s then). SSX Tricky's mark, "0.6", has been there since its update to 0.6.
- **The copies deleted:**
  - `build\measure\repair84` (0.82 GB);
  - in `build\measure\merge84`, the copies (0.80 GB) and the PS2Native folder
    (0.59 GB);
  - the development tree's run folders `m84-*` (0.10 GB).

  Their logs and scripts are kept.

### The notice only where the game falls behind (2026-12-09)

At the maintainer's "Only when it slows the game (Recommended)" (ADR 0084).

- **The rule,** `host/new_code_notice.h`, needs nothing of PCSX2.
  - It holds the last seven of `WatchNewCode`'s readings, one every 30 frames:
    the frame, the time played without the menu's time
    (`s_latest_frame_time`), and whether code met for the first time ran since
    the reading before.
  - Over the six intervals between them (180 frames), the game is behind where
    it went under 98% of the console's frames a second, with new code in at
    least one interval.
  - Behind so, and at least a minute after the last notice, the notice is due.
  - After a reboot (`s_reboots`) and after modules are put in place
    (`s_new_code_counts_anew`), the readings begin again.
- **Why 98% over three seconds.** PCSX2's limiter (`VMManager::Internal::
  Throttle`) makes up for a frame late by less than one frame's time: the next
  frame starts where it was due. A frame late by a whole frame's time or more
  moves the start on by whole frames, and that time is lost. So a frame or two
  late cost nothing, and 98% over three seconds means about four frames' time
  lost.
- **The run's log and report.** The log has a line each time the notice is
  due: the frame, the frames a second over the readings, the seconds they
  span, the console's frames a second, and whether it was shown. The report's
  line on new code ends "behind the console's pace with it at N of them; the
  notice due N times, shown N times". Nothing reads either line.
- **The test,** `unit/host` (`tests/unit/host_tests.cpp`), has nine cases. A
  game is played as readings of 30 frames at a chosen pace, with the time
  played and the wall clock going on together unless the menu is open.
- **Built** in both Windows trees. In the module tree the profile of play no
  longer matches `OnGuestFrame`, into which the watch is inlined. Its counts
  are dropped for that function alone (`-Wbackend-plugin`, "function control
  flow change detected"), which runs once a frame.

**Checked in the game's window** (`build\measure\notice84-check.ps1`, logs in
`build\measure\notice84\logs`), on the measurement's hidden desktop, muted:

- **The folder:** Jak and Daxter's, made from its disc by a PS2Native folder
  built from the module tree with the change (`--no-opening`, 15 s). Nearly
  all a session meets is new to it.
- **The runs:** each on a copy, its controls keys only and player 2 on none,
  started as the launcher starts it (`ps2n-host -settings settings.txt`) with
  `-frames 9000 -mute -window-size 1280x720`, nothing pressed. Each met new
  code in all 299 of its half seconds, with 62.98% of the EE's cycles
  interpreted (up to 88.55% in a half second). The four were the same run of
  the machine: the same EE cycle at their last frame, and the same share of
  each processor's work interpreted in each of their 30 stretches.

| Run | Frames a second (the console: 50.00) | Stretches under 99% / 98% | Slowest stretch | Readings behind with new code | Notice due / shown |
|---|---:|---:|---:|---:|---:|
| 0.10's `ps2n-host.exe` (for any new code) | 49.98 | 0 / 0 of 30 | 49.66 (to frame 300) | not counted | 3 shown |
| The change | 49.95 | 1 / 0 of 30 | 49.31 (to 5,100) | 6 | 1 / 1 |
| The change, again | 49.95 | 1 / 0 of 30 | 49.34 (to 3,900) | 3 | 1 / 1 |
| The change, `-interpreters reference` | 41.53 | 20 / 20 of 30 | 32.21 (to 5,700) | 181 | 3 / 3 |

- **0.10's notice** showed once a minute, as ADR 0055 has it, though the game
  kept the console's pace.
- **The change** showed it once in each run, at a stutter:
  - the first run at frame 5,100: 48.86 frames a second over the last 3.6 s;
    its stretches to frames 5,100 and 5,400 had frames of 53.4 and 43.3 ms on
    the CPU thread;
  - the second at frame 3,810: 48.91; its stretch to frame 3,900 had one of
    49.8 ms.

  0.10's run had no frame over 22.4 ms in those stretches, with the same
  share of the work interpreted. So something else on the computer held the
  game back there, not more code to interpret. The rule does not look for the
  cause.
- **With the reference interpreters,** slower than 0.9's, the game was behind
  in two thirds of its stretches. The notice showed at frames 1,650 (47.91
  frames a second over 3.7 s), 4,770 (47.29 over 3.8 s) and 6,990 (37.44 over
  4.8 s), a minute or more apart.

**Every test** (`build\measure\notice84-tests.ps1`, `notice84-linux.ps1
-Tests`, the WSL clone given back to its commit after), none skipped:

- on Windows, 1,440 passed in the development tree (18 min) and 1,501 in the
  tree that makes modules (14 min), 13 disabled there as before;
- inside WSL 2 (Ubuntu 22.04), 1,440 and 1,500, the same 13 disabled (ctest
  lists each twice: 26 lines);
- the tools' unit tests, 4 on each system, `unit/host` among them.

A comment in `host/new_code_notice.h` was corrected after the tests, and both
Windows trees were built again; the host's unit test passed again.

### The maintainer's answers on the notice (2026-12-09)

Asked once every test had passed, the maintainer answered "Commit and push
(Recommended)", "Now, after the commit (Recommended)" for their folders, "Yes,
prepare 0.11 (Recommended)" for a release with the fix and the notice, and
"Keep 98% (Recommended)" for the line the game must fall under. ADR 0084 has
the questions and how the answers are read.

### Committed, and their folders given the notice (2026-12-09)

- **Committed and pushed** as `514c4c6`, dated as the maintainer asked.
- **Their PS2Native folders made again from it:** inside WSL
  (`update-games.sh`, exit 0 at 19:57 UTC; no games there) and on Windows
  (`update-games.ps1`, 19:57 to 19:59 UTC, no game running; its log is
  `build\measure\update-games-84b.log`). The Windows folder's licences name
  the commit.
- **Their ten game folders,** each brought up to date by the wizard ("Made
  with another build of PS2Native 0.10"): every one's compile before play
  found nothing new (1 s). Each with a session ran 900 frames of its latest
  session again with its new programs, as the session at all 18 fingerprints;
  Jak 3's run interpreted 4,399 of its 4,423,188,542 EE cycles, as after the
  fix. The memory cards were as before, and the wizard, asked again, found
  every folder up to date. Jak 3's mark to count once more stays
  (`work\count-again.txt`, "0.10").

## 0.11 (ADR 0085)

The maintainer's answer of 2026-12-09, once ADR 0084's notice was built and
checked: "Yes, prepare 0.11 (Recommended)", the option saying "Prepare the
release and its draft notes, and ask you before publishing." 0.11 is ADR 0084
for users, the fix and the notice, made as 0.10 was as far as the draft; ADR
0085 has how the answer is read.

### Made and tried (2026-12-09)

The version was committed and pushed with ADR 0085's record as `10f22cd`
(dated 21:32 UTC). Every part ran from that commit, the tree differing from it
in no file:

- **Windows:** `release.ps1 -Parts
  first,training,profile,build,test,kit,unpacked,earlier` on the hidden
  desktop, 21:52 to 22:25 UTC (`build\measure\release-11-a.ps1`).
- **Linux:** inside WSL `release.sh` with the same parts, 21:52 to 22:33
  (`release-11-linux.ps1`); its clone at the commit, no file differing from
  it.
- **The logs** are in `build\release` (`release-0.11a.log`),
  `build\release\0.11\logs`, `build\wsl` (`release-0.11.log`) and, inside WSL,
  `build/release/0.11/logs`.

**The training folders,** seven on each system, were brought up to date by the
wizard of a first PS2Native folder made from the tree. Each one's own
`ps2n-remake --before-play` found nothing new (1 to 2 s): 0.11's recompiler
and headers are 0.10's.

**The runtime's profile of play,** counted anew from the same seven training
runs, every run of a session the session at every fingerprint compared:
- **Windows:** 392 s; 5,594 functions (0.10's: 5,593).
- **Linux:** 731 s; 5,259 functions (0.10's: 5,258).
- **The release trees** were built with them: 76 s on Windows, 81 s on Linux.
  The profiles before are kept beside them
  (`build\pgo\runtime-windows-before-0.11.profdata`,
  `build/pgo/runtime-linux-before-0.11.profdata`).

**The tests,** none skipped:
- Windows' release tree, 1,501 passed and 13 disabled;
- Linux's release tree, 1,500 passed and 13 disabled; its development tree,
  1,440 of 1,440;
- the tools' unit tests, 4 of 4 on each, `unit/host` with the notice's rule
  among them;
- the disabled ones are the comparisons of `dma/vif/stcycl` in a runtime built
  with link-time optimization, as for 0.10.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.11-windows-x64.zip` | 115,576,135 | `1061e2f8d9de9fd9082f34f52cc33cdc00d95eb314bfcc82e88cbccb6e83744a` |
| `PS2Native-0.11-linux-x64.tar.xz` | 145,236,204 | `c6b42a6a484c793d87a52085d6f65dda34b838d6b01826db4ce44b864098e40c` |

- **The folders:** 494 files on Windows, 599 on Linux, as many as 0.10's.

**Each download, unpacked elsewhere:**
- **Its runtime** read Primal's `.chd` with nothing but the system on `PATH`.
- **Its wizard** made Jak and Daxter from the disc image, every default
  accepted, the game's opening played and compiled: 331 s on Windows, 308 s
  inside WSL, while the other system worked beside it. Asked again, it found
  the folder up to date.
- **The maintainer's session** (`build\measure\sessions\jak\20261119-110909`)
  ran whole from the folder made as the session at every one of its 167
  fingerprints: 88 s on Windows and 61 s inside WSL (VU1 on the CPU thread,
  nothing drawn), with 0.01% and 0.02% of the EE's cycles interpreted.
- **A copy of the folder 0.10's download made** was brought up to date by
  0.11's wizard; its own `ps2n-remake --before-play` found "nothing new", with
  no module made, on both systems. The start of the session ran from it as the
  session: 18 of 18 fingerprints on Windows, 12 of 12 inside WSL.

### Timed (2026-12-09)

Alone on the computer (`build\measure\release-11-time.ps1`, 22:34 to 23:28
UTC), ten rounds in turns, against stock PCSX2 v2.9.198 built as its releases
are, with its VU thread on, the compiled games with VU1 on PCSX2's VU thread
(`time-games.ps1 -Rounds 10 -Mark R11`; `build\release\release-0.11-time.log`).
The measurement folders' modules are those 0.10 was timed with, of 2026-12-05,
each run by the release's runtime and by stock PCSX2's:

| Game | Stock PCSX2 (s) | Compiled (s) | Ratio | 0.10's | The session at every fingerprint |
|---|---:|---:|---:|---:|---|
| Jak and Daxter | 33.42 | 30.52 | 0.91 | 0.92 | in 20 of 20 runs |
| Gran Turismo 3 | 18.40 | 18.14 | 0.99 | 0.99 | in 20 of 20 |
| Agent Under Fire | 26.64 | 20.35 | 0.76 | 0.76 | in 0 of 20, as with 0.10: its runs with the VU thread on part from the session |
| Killzone | 33.25 | 30.87 | 0.93 | 0.94 | in 20 of 20 |

- **Next to nothing ran interpreted** in the forty compiled runs: no block of
  IOP or micro code, and of the EE's cycles at most 2,281,429 of
  41,554,654,904, Jak and Daxter's, as in 0.10's timing.
- **Inside WSL** (`release.sh --parts stock,time --rounds 10`,
  `build\wsl\release-0.11-time.log`): Jak and Daxter 36.28 s where stock PCSX2
  took 37.51 s, 0.97 (0.10's: 0.97), every run the session at every one of
  its 167 fingerprints.
- **Each ratio is within a hundredth of 0.10's.**

### The notes, the draft, and published (2026-12-09)

- **The notes,** `build\release\notes-0.11.md`, were written from 0.10's and
  these records: the two changes of ADR 0084, and eleven games tried. Jak 3
  (SCUS_973.30, the American release) and Silent Hill 2: Director's Cut
  (SLES_511.56, the European one), which the maintainer made with 0.9's
  wizard on 2026-12-07 and played with 0.10 on 2026-12-09, are among them.
- **The draft,** a pre-release on `10f22cd`, was made by `release.ps1 -Parts
  draft` (23:29 UTC), the tree differing from the commit in no file
  (`build\release\release-0.11-draft.log`). GitHub gave the files 110 MB and
  139 MB.
- **Put to the maintainer** with the draft: publishing it, their folders, and
  0.10's release files (ADR 0085 has the questions). Their answers: "Publish
  it (Recommended)", "Yes, give them 0.11 (Recommended)" and "Yes, delete them
  (Recommended)".
- **Published** at 23:32:05 UTC by the session (`gh release edit v0.11
  --draft=false`), a pre-release, the tag `v0.11` on `10f22cd`. Both files
  were fetched without signing in: 115,576,135 and 145,236,204 bytes.

### Their folders given 0.11, and 0.10's release files deleted (2026-12-09)

Done from 23:32 to 23:35 UTC (`build\measure\release-11-theirs.ps1`, its log
`build\release\0.11\theirs-all.log`), no game running, the tree differing from
`10f22cd` in no file:

- **Their PS2Native folders** made again from `10f22cd` (`release.ps1 -Parts
  theirs`, 3 s; `release.sh --parts theirs`, 4 s), their game folders as they
  were. Each was then compared with its download file for file, its games and
  PCSX2's patches aside: `build\kit` holds the zip's 494 files and
  `build/PS2Native` inside WSL the tarball's 599
  (`build\measure\compare-11-linux.sh`), the same bytes (and modes, on
  Linux), and no other file.
- **Their ten game folders** given its programs by that folder's wizard and
  checked (`update-games.ps1 -Parts saves,update,remake,check,again`, 130 s;
  `build\measure\update-games-0.11.log`). They had `514c4c6`'s programs since
  19:59. Each folder's own `ps2n-remake --before-play` had nothing to compile,
  2 s each. The start of a session of each of the eight that have one (007 –
  Agent Under Fire, Agent Under Fire, Gran Turismo 3, Jak 3, Killzone, Primal,
  Silent Hill 2 – Director's Cut and SSX Tricky), run again with the new
  programs, was the session at 18 of 18 fingerprints; Resident Evil – Code:
  Veronica X and Secret Agent Clank have no session. Asked again, the wizard
  changed nothing; no memory card changed, and every session is there. Jak 3
  still counts once more after its next session of 3 minutes (ADR 0084), and
  SSX Tricky as before.
- **0.10's release files deleted** the same night, after a look at what they
  held: no memory card and no session on either system. Inside WSL eight links
  to the maintainer's BIOS dumps, removed as links first, the dumps looked at
  after and as they were (`build\measure\release-11-delete-10-linux.sh`); on
  Windows no link or other reparse point. Deleted: the PS2Native folder, the
  downloads, the `check`, `first-kit` and `from-earlier` folders, and on
  Windows the wizard's pictures (`shots`): 2,041,935,458 bytes on Windows and
  3,365,796,180 inside WSL. Kept: the logs, and inside WSL the pace record
  (`check-pace.txt`), as for 0.9.

### The website and the README (2026-12-09)

- **The page** (`docs/index.html`) and **the README** moved to 0.11: the
  download section's title, date, lead, files, SHA-256 and notes; the eleven
  games tried, there, in the README's status and in a tile (11, Jak 3 and
  Silent Hill 2: Director's Cut with the nine, dated 2026-12-09); the notice
  shown only where new code slows the game; the chart of compiled games as
  0.11 has it (0.91, 0.99, 0.76, 0.93; under WSL 2 0.97, 36.28 s against
  37.51 s); the tests' tile dated 2026-12-09, its numbers as before; the
  hero, the descriptions, the closing words and the date at the foot.
- **`docs/site/README.md`** says where each of those comes from.

## PCSX2's issue 15185 after 30 days: its correction carried (ADR 0087)

CLAUDE.md had the session read, from 2026-12-11, whether PCSX2's issue 15185,
the maintainer's report of 2026-11-11 that PCSX2 starts a VU0 micro program
without the current status flags, had a reply (ADR 0010). It had none in its
30 days, and at the maintainer's word its correction is carried in
`patches/pcsx2`. ADR 0087 has their answer and how it is read.

### Read (2026-12-11)

Without signing in, at 21:34 UTC:

- **15185:** open. Labelled by a member of PCSX2's team the day it was opened
  (Bug, Vector Units, Recompiler), and nothing since: no comment, no pull
  request or commit that refers to it, no commit to `pcsx2/VU0micro.cpp` since
  2026-11-01. The one pull request about VU0 merged since then, 15213 (`LWR`
  and `FBRST`), is in v2.9.198. Its 30 days ended at 23:28 UTC.
- **15223** (ADR 0047): closed on 2026-11-29. A member of PCSX2's team
  confirmed it ("you're right it was offsetting in to the array when it
  shouldn't have been") and corrected it in a pull request of their own, 15263,
  "Vif-JIT: Correct mask reg base offset", whose merge is the tag v2.9.204.
  `dma/vif/stcycl` comes off the list of comparisons unsteady with a
  link-time-optimized runtime when PS2Native follows that version or a later
  one.
- **15292** (ADR 0078): open, labelled, no reply.
- **PCSX2's newest tag:** v2.9.226.
- **GitHub's list of contributors:** ADR 0086, "Afterwards".

### The change (2026-12-11)

- **`patches/pcsx2/0005-a-vu0-micro-program-starts-with-the-current-status-flags.patch`:**
  the two right shifts of `vu0DenormalizeMicroStatus` (`pcsx2/VU0micro.cpp`,
  by 11 and by 14) made left, as in `mVUallocSFLAGd`, which it was taken from;
  made from two copies of the file with LF endings, as `docs/development.md`,
  "Build", says. Its header has no line saying that stock PCSX2's tree is
  built with it: that tree stays without it.
- **Both Windows trees built with it,** CMake run again by the new patch:
  `VU0micro.cpp` compiled from its copy and the programs linked, under a minute
  each (`build\measure\rt87\build-quiet.ps1`).
- **The profile of play loses nothing:** the file's two static functions are
  inlined into `vu0ExecMicro`, which has external linkage and is named without
  a path (as on 2026-12-05, "The profile of play and the patched files").

### The console-recorded test (2026-12-11)

`vu/lower/integer` in every configuration (`test.ps1 -Filter lower/integer`,
23 tests, the development tree):

- **The console's output, with the change,** in `stock-jit` and in each of
  PS2Native's configurations (`ps2n-ee`, `ps2n-static`, `ps2n-static-microvu`,
  `ps2n-static-vu-thread`): those five failed as expected to differ, and pass
  since the program is off their lists
  (`tests/ps2autotests-known-differences.cmake`): 41 of the 55 programs match
  the console in `stock-jit` and in `ps2n-ee`, where 40 did. 23 of 23 passed.
- **`stock-interp` still differs,** on every line, by the zero flag's sticky
  copy (`st=+0040`). The cause written for it on 2026-11-27 (PCSX2 v2.9.198
  tried, "A console recording PCSX2's interpreter matched no longer matches
  it") was this defect, 15185; with it corrected the difference stays, so that
  was wrong. Found by reading PCSX2's code: its VU interpreter puts the flag
  reads `FCGET`, `FMOR` and `FSOR` in its FMAC pipeline as it puts arithmetic
  (`_vuRegsFCGET` and the others, `VUPIPE_FMAC`), and an entry leaving the
  pipeline sets the sticky copies of the flags the VU computed last
  (`_vuFMACflush` and `_vuFlushAll`, `VUops.cpp` lines 59-62 and 163-166), which
  at a micro program's start are the status register's (`vu0ExecMicro`,
  `VU0.statusflag = STATUS`). The program clears the sticky flags with `CTC2`
  while the zero flag stays set, as on the console since v2.9.198's `CTC2`,
  and its exit code reads the flags with `FCGET`, `FMOR` and `FSOR`: the
  first sets the zero flag's sticky copy before the last reads it. On the
  console a flag read sets nothing. ADR 0010 noted the same `st=+0040` on
  2026-11-11 with only the VUs interpreted, not looked into then. It is in
  PCSX2's interpreter only, which no configuration of PS2Native's runs (the
  `interpreters` tests hold PS2Native's own VU interpreter to its reference,
  and pass); not tried by experiment, and not reported to PCSX2. The entry now
  gives this cause. (Which instructions set the flag was wrong here: "The
  second defect tried", below.)

### The four timed sessions held to the runtime without it (2026-12-11)

ADR 0078's gate (`build\measure\same-78.ps1`), the module tree's runtime as
0.11 built it (kept in `build\measure\rt87\base` before the change) against
the same tree with the change (`rt87\cand`), on the hidden desktop, 21:55 to
22:06 UTC (`rt87\gate.log`):

- **Gran Turismo 3, Agent Under Fire and Killzone passed:** the sessions whole
  the same in every fingerprint line, sound and pictures included; their first
  600 frames the same at every sync point (3,689,361, 4,923,422 and 3,831,931);
  with the VU thread on, Gran Turismo 3's and Killzone's the session at every
  fingerprint.
- **Jak and Daxter's VU0 registers differ, nothing else:** the session whole
  the same in all 56 fingerprint lines, each run the session at every one of
  its 167 fingerprints of the registers, with the VU thread on too. In its first
  600 frames, place and time are the same as without the change at every one
  of 1,779,893 sync points, and so are the EE's and the IOP's registers; VU0's
  differ from sync point 1,401,523 (EE cycle 2,671,343,089, PC `0x008F6490`)
  on, at 375,516 sync points. That is the change: the game starts VU0 micro
  programs while flags are set, and they now start with them. Nothing of it
  reached the EE in the session.
- **So the timings against stock PCSX2,** which is built without PS2Native's
  changes, compare the same runs as before, place for place and cycle for
  cycle, in all four.

### Every test on both systems (2026-12-11)

- **Windows** (`build\measure\rt87\tests87.ps1`, on the hidden desktop, 21:57
  to 22:19 UTC, beside the gate), the two trees built with the change and the
  lists as they are now:
  - **The development tree:** 1,440 passed, none failed, skipped or disabled;
    the tools' unit tests 4 (11 min).
  - **The tree that makes modules:** 1,501 passed, none failed or skipped, 13
    disabled, as before (11 min).
- **Linux, inside WSL 2 (Ubuntu 22.04)** (`rt87\linux87.ps1 -Tests`, 22:19 to
  22:34 UTC; logs `build\wsl\linux87-*.log`), the working tree carried into the
  clone (`-Sync tree`), both trees configured again and built with the change:
  - **The development tree:** 1,440 passed, none failed, skipped or disabled;
    the tools' unit tests 4.
  - **The tree that makes modules:** 1,500 passed, none failed or skipped, 13
    disabled, as before.
  - **The clone given back to its commit** after (`rt87\wsl87-clean.sh`; ADR
    0086's record, which the sync had carried as well, removed by hand).
- **A comment of `tests/same-as-stock-known-differences.cmake`** (PCSX2
  corrected 15223 in v2.9.204) was written while the Linux tests ran. It
  changes no test.
- **Two comments of `tests/ps2autotests-known-differences.cmake`** (on why
  `stock-interp` still differs) were reworded after both runs. Both Windows
  trees were configured and built again, and the 40 tests of `vu/lower/integer`
  and `dma/vif/stcycl` in the development tree passed, none skipped
  (`rt87\test-after-comments.log`).
- **Left on disk by the checks:** the two runtimes compared (`rt87\base`,
  `rt87\cand`, with the logs about 200 MB), the gate's runs
  (`build\windows-clang\ps2n\tests\game\g78-p87-*`, 19 folders, 430 MB) and its
  twins of the timed folders (`build\measure\kit75\games\*-g-a`, `*-g-b`), which
  every run of the gate makes again.

### The maintainer's answers (2026-12-11)

Asked the same evening, four things with a recommendation each (ADR 0087,
"What the maintainer decided after"): "1. Yes 2. Wait 3. Yes 4. Ok". So the
work is committed and pushed; the change waits for the next release, and
their folders keep 0.11; the second defect is tried by experiment. The two
runtimes compared (`rt87\base`, `rt87\cand`) and the gate's 19 runs
(`g78-p87-*`) were deleted at about 22:41 UTC, after a look that no process ran
from them; the logs stay in `rt87`, and the other gates' runs (133 folders)
were not touched.

### The second defect tried (2026-12-11)

At the maintainer's "4. Ok" (ADR 0087), trial changes to PCSX2's
`pcsx2/VUops.cpp`, each in a folder of its own under
`build\measure\pcsx2-trial`, made from two copies of the file with LF endings.
Each was given to the development tree (`build.ps1 -Pcsx2Trial`), the
`stock-interp` configuration's 73 tests run, and the trial taken away
(`-Pcsx2Trial none`) and the tree built again and the same tests run, in one
script on the hidden desktop (`build\measure\rt87\trial87.ps1`,
`trial87b.ps1`; each build under 10 s, each test run 20 s). The development
tree rather than a tree of its own, as `docs/development.md` asks of a trial:
a trial that changes nothing measured needs only its tests, and a tree of its
own would have been built whole; the session's choice, for the maintainer to
decide otherwise.

- **`vu-flag-reads`, 22:52 UTC:** `FCGET`, `FMOR` and `FSOR` given no pipe
  (`VUPIPE_NONE` in `_vuRegsFCGET` and the others). `VUops.cpp` compiled from
  the patched copy. The program's output was the same, line for line, as
  without the trial: 144 of 167 lines unlike the console's. All 73 tests
  passed as before.
- **`vu-lower-entries`, 22:56 UTC:** `SQ` as well. The program printed the
  console's output, every line, so its test failed for matching where it is
  listed as differing; the other 72 passed as before.
- **After each,** without the trial: the 73 tests passed, the program's output
  again 144 lines unlike the console's; the tree's cache names no trial
  (`PS2N_PCSX2_TRIAL_PATCHES` empty) and `VUops.cpp` is compiled from PCSX2's
  source again.

So the reading of earlier the same day named the wrong instructions. PCSX2's
VU interpreters put in the FMAC pipeline, beside the arithmetic, the lower
instructions `LQ`, `SQ` and their `D` and `I` forms, `MFIR`, `MTIR`, `MR32`,
`MFP`, the R register's and the flag instructions (the `_vuRegs` functions),
and a pair of instructions makes an entry when either is in it
(`_vu0Exec`, `VU0microInterp.cpp`). Every entry leaving the pipeline writes
the status flag from the flags the VU computed last, setting the sticky copies
of the current ones. The exit code of ps2autotests' VU programs
(`tests/vu/test_runner.cpp`, `RunnerExit`) stores the 32 vector registers with
`SQ` before it reads the flags with `FCGET`, `FMOR` and `FSOR`, so the first
store's entry sets the zero flag's sticky copy; by reading, the flag reads'
entries would set it too, but the stores' leave first. The instructions the
program tests, and those that set its registers, are all integer ones (`IADD`
to `ISUBIU`, `ILW`), which PCSX2 puts in no such pipeline. The entry in
`tests/ps2autotests-known-differences.cmake` gives this cause; the trial
patches stay in `build\measure\pcsx2-trial`.

## PCSX2's correction of issue 15223 carried (ADR 0088)

Asked "What should we work on next?", the maintainer answered "Work on 1 and
3" (ADR 0088, "Decision"): PCSX2's own correction of their issue 15223 carried
as PS2Native's sixth change to PCSX2's code, checked as change 5 was, and the
third thing put to them, ADR 0089.

### The change (2026-12-11)

- **Read without signing in:** PCSX2's pull request 15263, which closed 15223,
  changes one line of `pcsx2/x86/Vif_UnpackSSE.cpp`. The file of v2.9.204, the
  first tag with it, and of v2.9.226, the newest, differs from v2.9.198's by
  that line alone.
- **`patches/pcsx2/0006-a-masked-vif-unpack-reads-its-own-mask-tables.patch`:**
  `VifUnpackSSE_Simple::doMaskWrite` takes the address of its three mask
  tables from `nVifMask`, where it counted from `nVifMask[2]`; made from two
  copies of the file with LF endings, as `docs/development.md`, "Build", says.
  Its header says it is PCSX2's own correction, from which version, and that
  it goes when PS2Native moves to v2.9.204 or a later one. It has no line
  saying that stock PCSX2's tree is built with it: that tree stays without it.
- **Both Windows trees built with it,** CMake run again by the new patch: the
  tree that makes modules in 40 s, the development tree in 9 s
  (`build\measure\rt88\build-quiet.ps1`, 23:23 to 23:24 UTC), and again after
  the lists below (38 s and 6 s). The runtime of the tree that makes modules
  without it was kept in `rt88\base` first, and with it in `rt88\cand`.

### The console-recorded test (2026-12-11)

`dma/vif/stcycl` in every configuration (`test.ps1 -Filter vif/stcycl`):

- **Before its lists were changed,** five of its tests failed in each Windows
  tree (`rt88\stcycl-first.log`): `stock-jit`, `stock-interp`, `ps2n-ee` and
  `ps2n-static`, each listed as differing from the console, printed the
  console's output, and `never-further`, which needs those of `stock-jit` and
  `ps2n-static` to have passed (a fixture), did not run. In the tree that
  makes modules its 13 comparisons of two runs were still disabled.
- **The lists,** `tests/ps2autotests-known-differences.cmake` (no longer
  differing in `stock-jit`, `stock-interp` and `ps2n-ee`, and so in none of
  PS2Native's configurations; 42 of the 55 programs match the console in
  `stock-jit` and in `ps2n-ee`, where 41 did, and 39 in `stock-interp`, where
  38 did) and `tests/same-as-stock-known-differences.cmake` (the list of
  programs unsteady with a link-time-optimized runtime empty, its comment
  saying what was on it and why it ended).
- **After:** 17 of 17 passed in the development tree and 18 of 18 in the tree
  that makes modules, none skipped, none disabled (`rt88\stcycl-lists.log`).

### The four timed sessions held to the runtime without it (2026-12-11)

ADR 0078's gate (`build\measure\same-78.ps1 -Label p88`), `rt88\base` against
`rt88\cand`, on the hidden desktop, 23:28 to 23:40 UTC (`rt88\gate.log`): all
four passed.

- **The sessions whole, with VU1 on the CPU thread,** the same in every
  fingerprint line: Jak and Daxter's 56, Gran Turismo 3's 58, Agent Under
  Fire's 60, Killzone's 62.
- **Their first 600 frames** the same at every sync point, place, time and
  registers, VU0's among them: 1,779,893, 3,689,361, 4,923,422 and 3,831,931.
- **With the VU thread on,** the replays of Jak and Daxter's, Gran Turismo 3's
  and Killzone's sessions the session at every one of their 167, 173 and 186
  fingerprints.
- **So the timings against stock PCSX2,** which is built without PS2Native's
  changes, compare the same runs as before.

### Every test on both systems (2026-12-11 to 12)

- **Windows** (`rt88\tests88.ps1`, on the hidden desktop, 23:28 to 23:51 UTC,
  beside the gate), the two trees built with the change and the lists as they
  are now:
  - **The development tree:** 1,440 passed, none failed, skipped or disabled;
    the tools' unit tests 4 (12 min).
  - **The tree that makes modules:** 1,514 passed, none failed, skipped or
    disabled, where 1,501 passed with 13 disabled before (11 min).
- **Linux, inside WSL 2 (Ubuntu 22.04)** (`rt88\linux88.ps1 -Tests`, 23:52 to
  00:07 UTC; logs `build\wsl\linux88-*.log`), the working tree carried into
  the clone (`-Sync tree`), both trees built with the change (9 s and 32 s):
  - **The development tree:** 1,440 passed, none failed, skipped or disabled;
    the tools' unit tests 4.
  - **The tree that makes modules:** 1,513 passed, none failed, skipped or
    disabled, where 1,500 passed with 13 disabled before.
  - **The clone given back to its commit** after (`rt88\wsl88-clean.sh`), and
    the copies of ADR 0086's and ADR 0087's records and of change 5 that
    earlier syncs had left in it, each the same as in the Windows repository's
    commit, removed (`rt88\wsl88-clean2.sh`): the clone is `10f22cd` with no
    change.
- **Left on disk by the checks:** the two runtimes compared (`rt88\base`,
  `rt88\cand`, about 200 MB), the gate's runs
  (`build\windows-clang\ps2n\tests\game\g78-p88-*`, 19 folders, 430 MB) and
  its twins of the timed folders.

## Code run outside an executable compiled once (ADR 0089)

The third thing the maintainer's "Work on 1 and 3" took up (ADR 0089,
"Decision"): Jak 3's code, which it loads wherever its heap has room,
compiled once for every address it is loaded at. Worked on against the
session's recommendation (not now), and measured on copies before anything
goes into a folder or a release.

### The compiled code and the runtime (2026-12-11 to 12)

As ADR 0089, "The design", and the execution model's "Wherever memory holds
it" say:

- **The recompiler** (`recompiler/src/codegen.cpp`) compiles the images of
  code run outside the executable, the other versions' too, to run at any
  address: each function takes, beside the PC, where it runs
  (`ps2n::ee::Moved`: the distance from its home, and the table of its blocks
  there; nothing at home), and every address of its own code is its home
  address plus the distance (`ps2n_delta`). What a `J` or a `JAL` names stays
  the address it names. A relative call or jump to another function goes, at
  home, to the function compiled there itself, at its label, as the
  executable's code does; elsewhere a call goes through the dispatcher, and a
  jump to that function as far from where it was compiled, which the runtime
  finds (`jumpMoved`) and remembers for the next (`callSites`). The
  executable's code, the BIOS's and that of executables a program loads
  itself are compiled as before.
- **The runtime** (`runtime/ee_provider.cpp`) lists every leader of those
  images by the fingerprint of its segment and finds a block there by the
  words memory holds (`FindMoved`), checks it as any block (`IdentifyBody`, at
  the distance), and runs it there only where compiled code can end it where
  PCSX2's recompiler ends it (`PlacementFits`). What it makes for each place
  (`MovedPlace`, one for each function and distance) it keeps for the run,
  256 MB at most. The run's report counts the blocks found, the places, those
  that did not fit and were interpreted, and the dispatcher's entries there.
- **The module version** goes to 10 (`kGameModuleVersion`).
- **A test program,** `tests/programs/relocate.s`, copies one routine to five
  places and runs it at each, one of them across a 4 KB page boundary.
  Compiled with what a run at one place reported (`relocate.one-place.toml`),
  `programs/moved/relocate` finds 24 blocks of it at the four other places, in
  4 places of its functions, and interprets the 2 of the place where a page
  begins inside it, where the function has no label; the comparisons with the
  interpreted run, with stock PCSX2 at its six EE cycle rates and with its
  modules swapped mid-run (`programs/moved-*`) hold it to them. Compiled with
  what a run at all five reported, `programs/rebuilt/relocate` runs it
  compiled at every place.

### Each version compiled once (2026-12-12)

`foldCopies` (`recompiler/src/analysis.cpp`), as ADR 0089 says: each run of
words captured at consecutive addresses, the largest first, goes where the
same words are held already, in the same 256 MB, where it agrees with every
word held there and shares 16 of them at least, with its blocks' starts and
ends; one that a `J` or a `JAL` names stays where it is. Tried on copies of
three folders (`build\measure\rt89\fold89.ps1`), 0.11's recompiler against the
tree's, the code run outside the executable alone:

| | Instructions, 0.11 | With the fold | C++, 0.11 | With the fold | Runs folded | The recompiler's time |
|---|---:|---:|---:|---:|---:|---|
| Jak 3 | 1,484,884 | 1,348,157 (−9.2%) | 267.2 MB | 268.2 MB | 5,508 | 5.7 s, 7.6 s |
| Jak and Daxter | 423,223 | 399,991 (−5.5%) | 72.6 MB | 75.3 MB | 995 | 1.6 s, 2.1 s |
| Gran Turismo 3 | 158,885 | 157,560 (−0.8%) | 28.8 MB | 32.0 MB | 157 (28 more named by a `JAL`, left) | 0.6 s, 0.7 s |

- **The C++ does not shrink:** code compiled to run anywhere takes 10 to 12%
  more of it for each instruction (Jak and Daxter 171.5 bytes, then 188; Gran
  Turismo 3 181, then 203), for every address it writes as its home plus the
  distance.
- **Wider limits** (more places tried, fingerprints held at more places
  followed) folded 141,148 of Jak 3's instructions where these fold 136,727,
  in more time: not kept.
- **What is left of Jak 3's copies:** blocks with the same words at other
  addresses are 31% of its captured words (498,449), where whole runs are 9.5%.
  The rest lie in runs that differ somewhere: a run folded only whole, so that
  a function is not split between places, which would add a way through the
  dispatcher at each split.
- **What can never be found elsewhere:** Jak 3's code is GOAL's, compiled by
  its own compiler, and much of it writes absolute addresses (`lui` and `ori`
  of an address, stored into tables of methods; the code a file runs once when
  it is loaded). Such code holds other words at each address it is loaded at,
  and is new each time. So Jak 3 will keep meeting some new code.

### Every test on Windows, and the rehearsal (2026-12-12)

- **The development tree** (`rt89\tests89.ps1 -Trees dev`, on the hidden
  desktop, 01:00 to 01:11 UTC): 1,493 passed, none failed, skipped or
  disabled, the 53 new ones the relocation program's; the tools' unit tests 4.
  The recompiler's unit tests (59) check the code compiled to run anywhere and
  the fold (`code_captured_at_several_addresses_is_compiled_once`).
- **The measurements' procedure, ADR 0075's,** for a change to the generated
  code and its headers. Put aside first (`rt89\aside89.ps1`): the runtime of
  the tree that makes modules as it stood, module version 9 with PCSX2's
  changes 5 and 6 and 0.11's profile of play, in
  `build\measure\runtimes\base89`; the four measurement copies, whole, as
  `kit75\games\<game>-asis-base89`, counted on 2026-12-04 with the code they
  still have (nothing of the generated code or its headers changed after ADR
  0075's commit of that night); 0.11's profile as
  `build\pgo\runtime-windows-0.11.profdata` (the rehearsal keeps the one it
  replaces only where no earlier one is kept under its name).
- **The rehearsal** (`release.ps1 -Rehearsal -Parts
  first,training,profile,build,test`, 01:12 to 01:46 UTC,
  `rt89\rehearsal89.log`): the tree built as it stands in 280 s; the seven
  training copies brought up to date by its wizard and compiled by their own
  `ps2n-remake --before-play` in 10 to 135 s each (Jak and Daxter's: 144 of
  its 151 files that changed came to other code and were compiled; the VU's and
  the IOP's modules came out as they were); the runtime's profile of play from
  the seven runs on their new modules, each the session at every fingerprint
  compared (577 s); the tree built with it in 70 s; and every test of the tree
  that makes modules: 1,569 passed, none failed, skipped or disabled, in
  722 s, the 55 new ones the relocation program's (`modules-swapped` and
  `moved-modules-swapped` among them); the tools' unit tests 4.
- **The four measurement copies counted anew** (`rt89\count89.ps1`, 01:46 to
  02:08 UTC): `work\count-again.txt` in each and its own `ps2n-remake` as after
  a session, counting on the session in its folder (not the one timed). Each
  counting run was the session at every fingerprint, in 170 to 475 s with the
  compiles. Their game modules, against the copies put aside:

  | | Put aside (version 9) | Counted anew (version 10) |
  |---|---:|---:|
  | Jak and Daxter | 35,002,368 bytes | 37,062,144 (+5.9%) |
  | Gran Turismo 3 | 16,032,768 | 17,004,544 (+6.1%) |
  | Agent Under Fire | 96,919,552 | 97,845,760 (+1.0%) |
  | Killzone | 93,834,752 | 94,888,960 (+1.1%) |

### The four timed sessions held to the runtime without it (2026-12-12)

ADR 0078's gate on the copies (`rt89\gate89.ps1`, on the hidden desktop, 02:08
to 02:20 UTC, `rt89\gate89.log`): the runtime and the copies put aside against
the tree's runtime and the copies counted anew. All four passed.

- **The sessions whole, with VU1 on the CPU thread,** the same EE cycles and
  the same in every fingerprint line: Jak and Daxter's 56, Gran Turismo 3's
  58, Agent Under Fire's 60, Killzone's 62.
- **Their first 600 frames** the same at every sync point: 1,779,893,
  3,689,361, 4,923,422 and 3,831,931.
- **With the VU thread on,** the replays of Jak and Daxter's, Gran Turismo 3's
  and Killzone's sessions the session at every one of their 167, 173 and 186
  fingerprints.
- **What the new runtime found at other addresses:**
  - Jak and Daxter: a block found 4,485 times, in 1,783 places of its
    functions (1,304 KB), the dispatcher entering such code 1,470,511 times;
    16 blocks that end where the code has no label there, interpreted. Its
    timed session meets code its copy's own session did not (the copy is
    counted on another): interpreted, 2,281,429 of the EE's cycles before,
    1,703,975 now (−25%); blocks run outside the executable where nothing was
    compiled, 15,473 before, 12,708 now.
  - Gran Turismo 3: 181 times, in 172 places (11 KB), entered 213,188 times,
    none interpreted: its code is compiled once now, where the fold put it.
  - Agent Under Fire and Killzone run no code outside their executables.

### Every test inside WSL (2026-12-12)

`rt89\linux89.ps1 -Tests` (01:46 to 02:18 UTC, beside the counting and the
gate; logs `build\wsl\linux89-*.log`), the working tree carried into the clone
(`-Sync tree`), both trees built (295 s and 375 s):

- **The development tree:** 1,493 passed, none failed, skipped or disabled;
  the tools' unit tests 4.
- **The tree that makes modules:** 1,568 passed, none failed, skipped or
  disabled; the tools' unit tests 4.
- **The clone given back to its commit** after (`rt89\wsl89-clean.sh`, then
  `rt88\wsl88-clean2.sh` for the three files of commits after `10f22cd` the
  sync carried again): `10f22cd` with no change.

### Jak 3 replayed: slower, and why (2026-12-12)

`rt89\jak3-89.ps1`: two copies of the maintainer's Jak 3 folder, its last
session (`20261211-153906`) taken out and what the others met gathered anew
without it; one keeps 0.11's programs, the other is brought up to date by the
wizard of a PS2Native folder made from the tree; each compiled whole by its
own programs (145 s each). The session taken out, which neither was compiled
for, replayed on each with the VU thread on, as it was played, a pace file
each (`-Pace`).

- **Both the session** at all 2,723 fingerprints, with the same EE cycles.
- **Interpreted:** 0.14% of the EE's cycles with 0.11's code, 0.04% with the
  tree's (-65%); blocks met for the first time 12,102 and 5,774; the worst
  stretch of 300 frames 2.34% and 1.01%; stretches over 0.1%, 215 and 66.
- **But slower:** 646 s with 0.11's code, 775 s with the tree's (+20%), every
  stretch 13 to 28% slower.
- **The dispatcher's entries:** 258,756,461 with 0.11's code, 5,398,369,758
  with the tree's (21 times), of which 162,613,892 into code found at another
  address: the rest into code at its home address. The gate's runs show it
  too: Jak and Daxter 6,344,599 and 142,366,809, Gran Turismo 3 28,614,290
  and 78,490,791; Agent Under Fire and Killzone, which run no code outside
  their executables, the same.
- **Why:** in code compiled to run anywhere, a relative branch out of a
  function went through the runtime's `jump()` wherever the code ran, at home
  too, where 0.11's code jumped to the function itself, at the label
  (`PS2N_JUMP(fn, target)`: 6,747 places of Jak and Daxter's code outside its
  executable, 4,260 of Gran Turismo 3's, 163 of Jak 3's). `jump()` enters
  nothing but a function's start: it serves a function's `default:`, where a
  return through another register than `$ra` may arrive. At any other label it
  gives the PC back, every compiled frame on the stack is left, and each comes
  back through the dispatcher when what it called returns.

### The jumps fixed (2026-12-12)

- **At home,** a relative call or jump to another function goes to the
  function compiled there itself, at its label, as 0.11's code does
  (`PS2N_CALL`, `PS2N_JUMP`; where nothing is compiled there, the PC goes back
  to the dispatcher, as in 0.11's).
- **Elsewhere,** a call goes through the dispatcher (`PS2N_CALL_DYNAMIC`), as
  one through a register does; a jump goes to the function of the same image
  compiled at its target, as far from where it was compiled, entered at the
  label (`PS2N_JUMP_MOVED`, `ps2n::ee::jumpMoved`): the code jumped to is taken
  to have moved with the code that jumps, and its label checks that memory
  holds it there. The place found is remembered where the dispatcher
  remembers the targets of calls (`callSites`), so the next such jump goes
  there from compiled code itself. The run's report counts the jumps the
  runtime found ("by its own jumps through the runtime").
- **The test program** has a relative jump of that kind now: its routine's
  last two instructions, which it returns through, are a second function, past
  a word that never runs, and the first branches into it past its start. Its
  captures made again from its first build's run; compiled with what a run at
  one place reported, `programs/moved/relocate` finds 24 blocks at the four
  other places, in 8 places of its functions (each of the two functions at
  each), and the runtime finds the jump 4 times, once at each place, the
  second round going there from compiled code; the comparisons with the
  interpreted run and with stock PCSX2 at its EE cycle rates hold the jumps to
  them. A unit test holds the generated code to it
  (`code_run_outside_the_executable_goes_to_its_other_functions_itself_where_it_was_compiled`).
- **Every test:** the development tree 1,493 passed, none failed, skipped or
  disabled, the tools' unit tests 4 (a first run was cut short by Windows
  Update's restart at 03:29, 1,425 passed and none failed by then); the
  rehearsal again (`rt89\rehearsal89b.log`, 18:18 to 18:48): its update
  compiled again 65 of Jak and Daxter's 147 files, 26 of Gran Turismo 3's
  102, 1 of Killzone's 84 and none of the others'; every training run the
  session at every fingerprint compared; the tree built with the profile, and
  1,569 tests passed, none failed, skipped or disabled.

### Code at its address and code from elsewhere in each other's way (2026-12-12)

After the jumps were fixed, the copies counted anew and the gate passed again
(`rt89\chain89.log`, 18:48 to 19:11), but Jak and Daxter's timed session
still entered the dispatcher 8,418,123 times where the baseline's did
6,344,599, and a label passed its block on to other code 5,006,621 times
where the baseline's never did; Gran Turismo 3's 29,146,174 and 28,614,290,
28,825 and 3. A count of where labels passed blocks on, built into the
runtime for the purpose and taken out again (`rt89\diag89.ps1`, the timed
sessions on twins of the copies), found three causes:

- **One loop in two versions.** Code compiled at its own address ran there,
  and so did the same code compiled elsewhere, which the runtime had found
  there (`FindMoved`) where another block of the function differed from what
  was compiled at home. Which code holds a block is decided by the first label
  that asks; Jak and Daxter's loop that waits at `00721190` ended with one
  block held by each, and every turn of it passed from one to the other and
  back: 4,258,645 of the 5,006,621.
- **Entries left on the code that passes on.** Where a label passed its block
  on, the dispatcher's entry for that address and the target remembered there
  for calls (`callSites`) still named the code that passes it on, and every
  call went through it again: 117,119 times at `008F99A8` alone.
- **Jumps into code compiled elsewhere.** Where the fold put a run of code at
  another address, a relative branch into it from code compiled at home found
  nothing compiled at its target there and gave the PC back to the
  dispatcher, leaving every compiled frame; the code that follows a function's
  end, the same in many functions, was the usual target. 3,784 such branches
  in Jak and Daxter's code outside its executable, 2,744 in Gran Turismo 3's,
  where 0.11's code jumped to the function itself.

The changes, in the runtime and the generated code:

- **Code at its own address first** (`blockStart`): a label of code run at
  another address than it was compiled at asks first whether code compiled
  where memory holds the block is that block, as the dispatcher already does
  (`Lookup`); where it is, that code holds the block and runs.
- **The entries follow** (`PointAt`): where a label passes its block on, the
  dispatcher's entry there and the target remembered there name the code it
  passes it on to.
- **Such jumps through the runtime** (`codegen.cpp`, `transfer`): a relative
  jump at home to where nothing was compiled goes where one elsewhere goes
  (`PS2N_JUMP_MOVED`), and the runtime enters what memory holds there
  compiled, as the dispatcher finds it, at the label, and remembers it
  (`jumpMoved`, `JumpTo`); where there is nothing, the dispatcher. A unit test
  holds the generated code to it.

With them (the diagnostic build, the copies compiled again by the tree's
wizard, `rt89\rehearsal89c.log`):

| | Baseline | First fix | Second fix |
|---|---:|---:|---:|
| Jak and Daxter: dispatcher entries | 6,344,599 | 8,418,123 | 6,222,114 (−1.9%) |
| passed on to other code | 0 | 5,006,621 | 139,076 |
| entries into code from elsewhere | | 1,380,884 | 283,929 |
| blocks met where nothing was compiled | 17,685 | 12,876 | 12,876 |
| Gran Turismo 3: dispatcher entries | 28,614,290 | 29,146,174 | 28,614,690 |
| passed on to other code | 3 | 28,825 | 2,119 |

Each run the session at every fingerprint.

### Every test, the counting and the gate, as it stands (2026-12-12)

The count taken out, one step after another on the hidden desktop
(`rt89\chain89b.ps1`, 19:40 to 20:56, `rt89\chain89b.log`):

- **The rehearsal** (`rt89\rehearsal89d.log`): the tree built as it stands;
  the training copies brought up to date by its wizard, nothing new to
  compile; the runtime's profile of play made again from the seven runs, each
  the session at every fingerprint compared (927 s, beside WSL's tests); the
  tree built with it; 1,569 tests passed, none failed, skipped or disabled;
  the tools' unit tests 4.
- **The development tree:** 1,493 passed, none failed, skipped or disabled;
  the tools' unit tests 4.
- **The four copies counted anew** on the sessions in their folders, each
  counting run the session at every fingerprint.
- **The gate** (`gate89.ps1 -Label g89g`): all four passed. The sessions whole
  the same in every fingerprint line (56, 58, 60 and 62), with the same EE
  cycles; their first 600 frames the same at every sync point (1,779,893,
  3,689,361, 4,923,422, 3,831,931); with the VU thread on, Jak and Daxter's,
  Gran Turismo 3's and Killzone's the session at every one of their 167, 173
  and 186 fingerprints.

  | | Dispatcher entries, baseline | Now | Passed on, baseline | Now | Entries into code from elsewhere |
  |---|---:|---:|---:|---:|---:|
  | Jak and Daxter | 6,344,599 | 6,222,114 | 0 | 139,076 | 283,929 |
  | Gran Turismo 3 | 28,614,290 | 28,614,690 | 3 | 2,119 | 2,843 |
  | Agent Under Fire | 7,126,703 | 7,126,703 | 0 | 0 | |
  | Killzone | 5,320,358 | 5,320,358 | 0 | 0 | |

  Jak and Daxter's blocks met where nothing was compiled, 17,685 with the
  baseline, 12,876 now; Gran Turismo 3's none on either.
- **Every test inside WSL** (`rt89\linux89.ps1 -Tests`, 19:41 to 20:14,
  beside the rehearsal; `build\wsl\linux89-*.log`): the development tree
  1,493 passed, the tree that makes modules 1,568, none failed, skipped or
  disabled; the tools' unit tests 4 in each. The clone given back to its
  commit after (`rt89\wsl89-clean.sh`, `rt88\wsl88-clean2.sh`), and two empty
  files the sync had carried there removed: `10f22cd` with no change.

### Jak 3 replayed again (2026-12-12)

`rt89\jak3-89.ps1`, the same two copies as before: the new one brought up to
date by the wizard of the rehearsal's PS2Native folder and compiled whole
(134 s; 0.11's copy 145 s); then each counted anew on the same session, the
last left in it (`20261211-135457`, its first 10,800 frames, as a folder
counts once more after its next session: 363 s and 384 s), so that their
modules compare; then the session taken out of them, which neither was
compiled for, replayed on each with the VU thread on, as it was played.

| | 0.11's code | Compiled once |
|---|---:|---:|
| The session at every fingerprint | all 2,723 | all 2,723 |
| Time | 662 s | 696 s (+5.1%) |
| Interpreted, of the EE's cycles | 0.14% | 0.04% |
| Instructions interpreted | 683,176,664 | 240,426,708 (−65%) |
| Blocks met where nothing was compiled | 12,102 | 5,773 (−52%) |
| Half seconds with code met for the first time | 1,991 of 4,538 | 1,870 |
| The worst of them | 2.34% | 1.01% |
| Dispatcher entries | 258,756,461 | 170,734,495 (−34%) |
| Blocks passed on to another version | 311,114,266 | 328,899,600 |
| `ps2n-game.dll`, counted on the same session | 111,016,448 bytes | 121,764,864 (+9.7%) |

Code found at other addresses than it was compiled at: 11,026 blocks, in
5,810 places of its functions (938 KB); 304 that end where the code has no
label there, and 19,715 runs of blocks whose COP2 instruction PCSX2's
recompiler decides otherwise at the new place, interpreted; the dispatcher
entering such code 41,382,901 times, its own jumps 1,841,691.

A third fewer entries into the dispatcher, two thirds less interpreted, and
still 5% slower. The four timed games, next, show it where code runs outside
the executable, and the profile why: most of it was the search of the list of
places and what the compiler made of the code, not the code that runs anywhere
itself.

### The four timed games: slower where code runs outside the executable (2026-12-12)

`time-turns.ps1 -Mark t89` (21:34 to 22:14, ten rounds, the VU thread on,
alone on the computer, `rt89\turns89.log`): the runtime and the copies put
aside against the tree's runtime and the copies counted anew.

| | 0.11's code | Compiled once | Against 0.11's |
|---|---:|---:|---:|
| Jak and Daxter | 33.06 s | 34.48 s | +4.30%, standard error 0.13% |
| Gran Turismo 3 | 18.85 s | 19.19 s | +1.79%, 0.12% |
| Agent Under Fire | 21.35 s | 21.36 s | +0.03%, 0.09% |
| Killzone | 32.51 s | 32.63 s | +0.35%, 0.14% |

The two games that run code outside their executables slower, the two that
run none as before; in each the CPU thread's processor time, not the VU's or
the GS's.

### Why: the lookup, and what the compiler made of the code (2026-12-12)

One run of each side profiled (`rt89\prof89.ps1`, `ps2n-host -profile`), then
copies of both sides compiled again by their own `ps2n-remake` with line tables
(`rt89\lt89.ps1`, `PS2N_LINE_TABLES`, their counts kept) and profiled again:

- **The lookup.** `FindMoved` took 2.2% of Jak and Daxter's run (512 of its
  23,483 samples), nearly all of it in the search of the index: one binary
  search over every leader of the images in use for each word of each block
  it looks at, which is every block formed outside the executable where no
  code compiled at its address holds it (Jak and Daxter forms 41,634 blocks in
  its timed session); and of a block that ends short of its branch, up to
  1,024 words past its end, to count it where it is such code. Gran Turismo
  3's run shows none of it.
- **The compiled code grew.** Jak and Daxter's `ps2n-game.dll` 35.0 MB with
  0.11's code, 39.1 MB counted anew (+11.7%); Gran Turismo 3's 16.0 and
  18.8 MB (+17.1%); their C++ 3% more. In one file of Jak and Daxter's code
  outside its executable (`game_outside_at00720000`), 236,416 instructions
  where 0.11's had 145,116 (+63%); in one function of it, `fn_00722628`,
  42,357 where 5,690: the compiler had put the whole of `fn_00721F48`, which
  it jumps to, into it, and more besides (the module's line tables, read with
  `llvm-symbolizer --inlines`). At home, compiled code calls and jumps to
  another function telling it that it runs at home (`PS2N_CALL`,
  `PS2N_JUMP`, `nullptr` for where it runs); told so, the compiler sees every
  `ps2n_moved ? … : …` and `+ ps2n_delta` of the callee fold away, takes the
  callee for much shorter than it is, and puts far more of it into its callers
  than it put of 0.11's code, by the same counts of play.

That file compiled alone three ways, with the folder's own options and counts
(`clang-cl` of its toolchain, `-fprofile-use` of its `captures`; no count of
play went unused in any):

| | Instructions |
|---|---:|
| 0.11's code | 145,116 |
| Compiled once, as built | 236,416 (+63%) |
| Told it runs at home by a value the compiler cannot see | 179,837 (+24%) |
| Calls and jumps never put into the caller (`[[clang::noinline]]`) | 136,316 (−6%) |

### The two changes (2026-12-12)

- **Calls and jumps out of code run outside the executable** never put the
  function they go to into the one they leave (`PS2N_JUMP_APART`,
  `PS2N_CALL_APART` in `recomp.h`, written by `codegen.cpp`'s `transfer()` and
  `call()`; the executable's code, the BIOS's and that of executables a
  program loads itself as before). The unit tests hold the generated code to
  it. 0.11's compiler put some functions into others there; none is now.
- **A filter in front of the index** (`ee_provider.cpp`, `MovedFilterBits`):
  each leader's key sets two bits of one 64-bit word, about 16 bits for each
  leader; a word of memory whose key finds either bit clear is no leader's,
  in one read, and is searched for only where both are set. The look also
  stops at the longest segment of any leader in the index, past which no key
  can match. What it finds is what it found.

The first tried alone on copies (`rt89\apart89.ps1`: the timed copies given
the tools' new generator and `recomp.h`, compiled by their own `ps2n-remake`
with their own counts): Jak and Daxter's `ps2n-game.dll` 37.6 MB, Gran Turismo
3's 16.4 MB; timed against both (`time-turns -Mark t89ap`, 22:41 to 23:10, ten
rounds, the runtime without the filter):

| | 0.11's code | As built | Calls kept apart |
|---|---:|---:|---:|
| Jak and Daxter | 33.21 s | 34.78 s (+4.73%, standard error 0.37%) | 34.40 s (+3.59%, 0.35%) |
| Gran Turismo 3 | 18.90 s | 19.34 s (+2.34%, 0.14%) | 19.06 s (+0.84%, 0.29%) |

### Every test, the counting and the gate, with both (2026-12-12 and 13)

One step after another on the hidden desktop (`rt89\chain89c.ps1`, 23:11 to
00:46, `rt89\chain89c.log`):

- **The rehearsal** (`rt89\rehearsal89e.log`): the tree built as it stands
  (481 s); the training copies brought up to date by its wizard, their own
  `ps2n-remake` compiling again only the files whose code changed, 64 of
  Jak and Daxter's 147 and 26 of Gran Turismo 3's 102, none of the other
  five's; the runtime's profile of play made again from the seven runs, each
  the session at every fingerprint compared (1,157 s, beside WSL's tests);
  the tree built with it (191 s); 1,569 tests passed, none failed, skipped or
  disabled (1,303 s); the tools' unit tests 4.
- **The development tree:** 1,493 passed, none failed, skipped or disabled;
  the tools' unit tests 4.
- **The four copies counted anew** on the sessions in their folders, each
  counting run the session at every fingerprint: Jak and Daxter's
  `ps2n-game.dll` 37,558,784 bytes (0.11's code 35,002,368, +7.3%), Gran
  Turismo 3's 16,400,384 (16,032,768, +2.3%), Agent Under Fire's and
  Killzone's as before.
- **The gate** (`gate89.ps1 -Label g89h`): all four passed, as before: the
  sessions whole the same in every fingerprint line, with the same EE cycles;
  their first 600 frames the same at every sync point; with the VU thread on,
  the session at every fingerprint. What the runtime found and did is what it
  found and did without the two changes, count for count (the table of
  "Every test, the counting and the gate, as it stands").
- **Every test inside WSL** (`rt89\linux89.ps1 -Tests`, 23:11 to 23:40,
  beside the rehearsal; `build\wsl\linux89-*.log`): the development tree
  1,493 passed, the tree that makes modules 1,568, none failed, skipped or
  disabled; the tools' unit tests 4 in each. The clone given back to its
  commit after (`rt89\wsl89-clean.sh`, `rt88\wsl88-clean2.sh`): `10f22cd` with
  no change.

### The four timed games with both (2026-12-13)

`time-turns.ps1 -Mark t89c` (00:47 to 01:27, ten rounds, the VU thread on,
alone on the computer, `rt89\turns89c.log`): the runtime and the copies put
aside against the tree's runtime, its profile of play made again, and the
copies counted anew.

| | 0.11's code | Compiled once | Against 0.11's | Before the two changes |
|---|---:|---:|---:|---:|
| Jak and Daxter | 33.34 s | 33.99 s | +1.95%, standard error 0.24% | +4.30% |
| Gran Turismo 3 | 18.94 s | 19.08 s | +0.70%, 0.17% | +1.79% |
| Agent Under Fire | 21.49 s | 21.34 s | −0.71%, 0.13% | +0.03% |
| Killzone | 32.66 s | 32.68 s | +0.06%, 0.17% | +0.35% |

- **Where code runs outside the executable,** half the cost left: Jak and
  Daxter 2%, its CPU thread 32.23 s of processor time and 32.84 s; Gran
  Turismo 3 0.7%, 17.27 s and 17.42 s.
- **Agent Under Fire,** which runs no such code and whose modules did not
  change, 0.7% faster: the runtime's profile of play made again, and its code
  laid out anew, not this work. So a profile made again moves a time by as
  much, either way.
- **Each run the session at every fingerprint,** but Agent Under Fire's, on
  neither side, as with 0.11's runtime (its session is not repeatable with the
  VU thread on).

### Jak 3 with both (2026-12-13)

`rt89\jak3-89-again.ps1` (01:28 to 01:59, `rt89\jak3-89f.log`): the new copy
brought up to date by the rehearsal's wizard, compiled whole (139 s, all 688
files to other code) and counted anew on the same session as before (369 s);
then the session taken out replayed on both copies, one after the other, as
before.

| | 0.11's code | Compiled once |
|---|---:|---:|
| The session at every fingerprint | all 2,723 | all 2,723 |
| Time | 652 s | 692 s (+6.1%) |
| Interpreted, of the EE's cycles | 0.14% | 0.04% |
| Blocks met where nothing was compiled | 12,102 | 5,773 |
| Dispatcher entries | 258,756,461 | 170,734,495 |
| Blocks passed on to another version | 311,114,266 | 328,899,600 |
| Times compiled code was told to run a block | 6,103,356,601 | 6,117,824,535 |
| `ps2n-game.dll`, counted on the same session | 111,016,448 bytes | 117,910,016 (+6.2%; 121,764,864 before the two changes) |

What the runtime found and did is what it found and did before the two
changes, count for count; only the time and the size moved. The two changes
that halved the cost of Jak and Daxter and Gran Turismo 3 took nothing off
Jak 3's: its 40 seconds go somewhere else. Neither side was ever behind the
console's pace on the development computer (the notice due 0 times on each).

### Jak 3's time, profiled (2026-12-13)

`rt89\prof89j3.ps1` (02:00 to 02:23, `rt89\prof89-jak3-*.txt`): the session
replayed once more on each copy's twin, profiled (`-TimeProfile`, 676
samples a second of the CPU thread):

| | 0.11's code | Compiled once | More |
|---|---:|---:|---:|
| The game's compiled code | 206,427 | 230,770 | +24,343 (+11.8%) |
| PS2Native's runtime | 65,036 | 74,499 | +9,463 (+14.6%) |
| The IOP's compiled code | 47,392 | 50,535 | +3,143 (+6.6%) |
| PCSX2's core | 67,815 | 69,525 | +1,710 (+2.5%) |
| The vector units' micro code | 9,071 | 9,055 | −16 |
| Windows, drivers and other libraries | 44,999 | 42,521 | −2,478 (−5.5%) |
| All | 440,740 (651.8 s) | 476,905 (705.2 s) | +36,165 (+8.2%) |

- **Two thirds of it in the game's own compiled code,** the code that runs
  anywhere, 11.8% longer.
- **A quarter in the runtime,** most of it in `blockStart`: 11,218 samples
  and 18,750. Where a label's block is held by another version of the code
  (ADR 0057's layers), the label hands it on (`Known::other`): 311 million
  times in the session with 0.11's code too. Each time now also points the
  dispatcher's entry and the remembered target of calls there at the other
  code (`PointAt`), two reads at random places of two large tables, which is
  needed only the first time: about 30 ns each time, some 10 s. `dispatch`
  4,108 and 5,807, with a third fewer entries.
- **Less interpreting:** `ProviderExecute` 4,825 and 2,942, `RunRecBlock`
  1,250 and 492.
- **The IOP's code 6.6% longer,** which this work does not touch: from one
  run to the next, or the game's longer code crowding the processor's caches;
  one run of each does not tell.

### Where in Jak 3's compiled code (2026-12-13)

`rt89\lt89j3.ps1` (02:27 to 03:08, `rt89\lt89-jak3-*.txt`): copies of both
copies compiled again by their own `ps2n-remake` with line tables (145 s and
147 s), their counts kept; the session replayed once on each, profiled. The
game's compiled code took 209,513 samples and 228,397 (+9.0%). By the kind of
generated line:

| | 0.11's code | Compiled once | More |
|---|---:|---:|---:|
| A function's entry and exit | 17,910 | 22,583 | +4,673 (+26%) |
| Calls, jumps, returns, and lines of `if` | 22,173 | 25,957 | +3,784 (+17%) |
| Other kinds of line | 6,296 | 10,211 | +3,915 |
| The start of a block | 21,846 | 24,687 | +2,841 (+13%) |
| The end of a block | 13,775 | 14,904 | +1,129 (+8%) |
| Loads, stores, registers put back | 54,983 | 56,915 | +1,932 (+3.5%) |
| The rest | 72,036 | 72,686 | +650 |
| All | 209,019 | 227,943 | +18,924 (+9.1%) |

- **Spread over the code, in no one place:** the 25 functions with the most
  samples hold 3,525 of the 18,924. `askAbout`, which compares the words of
  blocks in pages that are not write-protected 6 billion times a session,
  holds 916 (18,058 and 18,974).
- **What code that runs anywhere does more than 0.11's,** at every function,
  call and block:
  - at its entry, the distance and its table chosen;
  - at a call or a jump, the test of the distance (a call or a jump of such
    code is a line of `if`), and no function put into another;
  - at a block, its address plus the distance;
  - and more registers to keep.
- **What follows:** a change to the runtime cannot take this away. Compiling
  to run anywhere only the code met at several addresses could, for the
  rest; how much of Jak 3's time is in code met at several addresses, no run
  has said.

### The maintainer's answers (2026-12-13)

Asked whether it goes into a release (recommended: keep it out), whether ADR
0088's change is committed and pushed alone (recommended: yes), and whether
the measurement copies are deleted (recommended: yes), they answered "1. Keep
it out 2. Yes 3. Delete" (ADR 0089, "The maintainer's answer"):

- **Kept out:** ADR 0089's code, its tests, the test program and its part of
  the execution model are committed on the branch `adr-0089` on the
  development computer, after ADR 0088's change, and not pushed. `main` keeps
  the module version at 9.
- **ADR 0088's change** is committed and pushed alone, with the website's
  tile of tests, its date and the README.
- **Deleted** (`rt89\clean89.ps1`, 09:46, `rt89\clean89.log`):
  - the copies the checks left in `build\measure`;
  - the 111 runs in the development tree;
  - the four timed copies compiled and counted with ADR 0089's code, the
    copies put aside before it taking their place (0.11's programs), so that
    they are as they were.

  The logs, the profiles and the scripts are kept. The runtime's profile of
  play is 0.11's again, the same file byte for byte
  (`build\pgo\runtime-windows-0.11.profdata`), and the two Windows build
  trees were built again from `main` (`rt89\rebuild89.log`). At the
  maintainer's word they are not tested again before the next release, which
  tests them all (ADR 0089, "The maintainer's answer"). The three other
  training folders (`kit15\games`: primal, jakfirst, gt3first) keep ADR
  0089's programs, which the rehearsals gave them, and the code those
  compiled: 73, 70 and 67 of their 77 files came to other code than 0.11's
  in the first rehearsal. The next release's rehearsal brings them up to
  date, as it brings all seven, and compiles again what its programs change.

## Jak II and Ratchet & Clank 2 (ADR 0090)

### Sessions played on Windows (2026-12-14 to 17)

The maintainer made both games with PS2Native 0.11 and played them with
VU1 on its own thread. Both reached gameplay, bringing the number of games
tried to thirteen. Only these releases and these sessions are covered.

| Game | Disc and executable CRC | Session | Frames | Approximate time in play |
|---|---|---|---:|---:|
| Jak II – Renegade | Europe/Australia, SCES-51608, `2479F4A9` | `20261214-224855` | 84,995 | 28 min 20 s |
| Jak II – Renegade | Same disc | `20261216-133504` | 100,204 | 33 min 24 s |
| Ratchet & Clank 2 – Going Commando | USA v2.00, SCUS-97268, `B3A71D10` | `20261217-111918` | 239,821 | 66 min 53 s |

The end frame comes from each session's `input.txt`. The time in play
excludes time in the menu. The rates in `pace.txt` measure the progress
of the emulated console over 300 frames. A game can draw fewer distinct
pictures while the console runs at full speed.

- **Jak II** kept close to 50 Hz. The lowest recorded rates were 49.50 and
  49.17 Hz, both at startup. The second session averaged 49.99 Hz. The
  interpreter accounted for 0.40% of EE cycles in that session, none
  inside the executable. The new code notice never appeared in it.
- **Ratchet & Clank 2** averaged 59.75 Hz against 59.93 Hz. Of 799 complete
  stretches, 47 ran below 99% of that pace. In 35 of those, the interpreter
  accounted for more than half the EE cycles. The notice appeared 14 times.
  The slowest stretch ended at frame 192,000, at 51.24 Hz, with 85.13% of
  EE cycles interpreted. In that stretch all IOP and VU blocks ran compiled
  to the precision recorded. The player compiled at the menu six times.

### The code in the executable

The Ratchet session's `last-run.log` reports 172,556,897,609 interpreted
EE cycles out of 1,179,943,178,405 (14.62%). Of the interpreted cycles,
152,382,124,337 (88.31%) were at addresses in the executable. These
are guest cycles. Measuring host CPU time requires a separate profile.

The session's `capture.toml` holds 3,390 versions of code at **1,428**
distinct function addresses. Of those addresses, 1,084 had more than
one captured version, with up to four at one address. Of 41,679 distinct
block starts recorded inside the executable, 41,667 were at or above
`002A0000`, in the executable's `.text` section ending at `00352D08`.
Of 3,389 captured versions starting in that region, 3,388 differed in
more than half their words from the corresponding part of the executable
on disc.

All six paused captures and the final record are in the folder's merge
list. Every captured version and entry in the session is present in the
merged capture, checked by address and content. The number of distinct
versions seen in the session rose from 567 at the first pause to 1,665
at the second, 1,848, 2,294, 3,203 and 3,364 at the next four, then
3,390 at close. The original executable alone could not supply those
versions. The runtime checks the words in memory before running compiled
code, so a new version goes through the interpreter until it is compiled.
Jak 3 loaded the same words at other addresses
([ADR 0089](adr/0089-code-run-outside-an-executable-compiled-once-run-wherever-it-is-loaded.md)).

### The Ratchet recording after compilation (2026-12-17)

The comparison uses the game's 0.11 runtime and the four modules ready
for its next launch after the end-of-session compile and profiling. They
were taken from `work/next-20261217-125954-979` on a measurement copy.
The game's module is 143,464,960 bytes. The recording trained that module
on its first 10,800 frames. Use these results for this recording only.
The release benchmark series uses separate training sessions.

On the Windows development computer, `build/measure/rc2-90/fresh.ps1`
ran `scripts/windows/game.ps1` through `Invoke-Replay` on two isolated
folders, stock first. Both used the same disc, recorded clock and inputs,
empty cards, fresh console settings, the session's 16:9 patch, Vulkan
at 1×, fast cores and VU1 on its own thread, without a window or a speed
limit. Stock was PCSX2 v2.9.198 from `windows-clang-stock`, built with
link-time optimization, without profile data or PS2Native's patches.
The two runtimes used `stock-jit` and `ps2n-static` respectively.

**Both runs matched the recording at all 4,796 register fingerprints.**
Both finished at frame 239,821 and EE cycle 1,179,943,178,405, with
the same final picture (`E7B750591DC00E14`) and sound (`4FF8C5E4827D27A4`).
The table gives seconds between frame marks, one run each. Only the first
row covers the whole session. The shorter spans overlap it.

| Frames | Stock PCSX2 | PS2Native 0.11 | PS2Native time / stock time |
|---|---:|---:|---:|
| 1 to 239,821 | 736.434 | 2,103.090 | 2.86× |
| 25,800 to 29,100 | 12.524 | 29.078 | 2.32× |
| 59,700 to 86,100 | 94.782 | 333.303 | 3.52× |
| 191,100 to 192,000 | 4.793 | 13.135 | 2.74× |

Most of the extra time was on the CPU thread. It used 2,052.2 processor
seconds against stock's 708.0. The VU thread used 248.8 against 257.5
and the GS thread 467.9 against 473.1. Thread times overlap.

Of the 799 complete 300-frame stretches, three fell below 99% of console
speed in the compiled replay, ending at frames 63,900, 88,800 and 95,100.
The lowest rate was 57.91 Hz. Stock's lowest was 95.10 Hz. At the original
session's slowest stretch, ending at frame 192,000, the compiled replay
managed 65.29 Hz with 12.69% of EE cycles interpreted. Stock managed
192.23 Hz. The original session ran with the speed limit in a window
and included six module changes, so its 47 slow stretches are context
for the replays. Only the two uncapped runs are timed against one another.

The compiled replay interpreted zero IOP, VU0 or VU1 blocks. It still
interpreted 66,172,990,249 EE cycles (5.6%), including 65,850,840,813
inside the executable. Every one of its 2,356 missing entry addresses was
in the original capture **and** in the generated table of 110,990 block
starts. Of 2,089 captured function versions in the replay, 1,947 matched
a version already in the original capture byte for byte. The other 142
were new. A missing block can therefore occur even when the compiler
already knows its starting address and the function containing it.

**Reproducing the initial state matters.** The harness could not create
a BIOS link in the sandbox. Its normal fallback read the existing NVRAM
beside the BIOS. Both first attempts departed from the recording at frame
2,100 with the same register fingerprint. Those timings are excluded.
The measured runs used an existing read-only measurement directory with
the identical BIOS and companion ROMs and no NVRAM or MEC files, matching
the initial state of the first session. The core could not persist those
settings. Each replay started fresh. The game's own folder and the BIOS
files were unchanged. The accepted logs are `fresh-stock.log` and
`fresh-warm.log`, with their `-pace.txt` files in `build/measure/rc2-90`.
`inspect-fresh.ps1` compared the capture records and the generated labels.

### Why known code still ran in the interpreter

The shorter checks ran to frame 29,100, through the first sustained
slowdown. They used the same recording with a separate build of the host
from `243cdbd`. Its EE provider is the same as 0.11's. The core also has
the two fixes in patches 0005 and 0006. These checks are separate from
the timings above.

With VU1 on the CPU thread and pictures taken every 300 frames, the
modules made before the first session and those ready after it gave
the following counts. Both runs matched all 582 register fingerprints
through frame 29,100 and ended at EE cycle 143,170,571,885.

| Modules | Interpreted EE cycles | Share of EE cycles | Of those interpreted, cycles inside the executable |
|---|---:|---:|---:|
| After the wizard's opening | 9,711,976,541 | 6.78% | 7,971,274,690 |
| After the session | 875,910,263 | 0.61% | 874,541,524 |

Stock PCSX2 with VU1 on the CPU thread also matched all 582 fingerprints
and ended at the same cycle. Across all three runs, every one of the
97 saved pictures matched byte for byte by SHA-256, and all 97 sound
fingerprints agreed. These comparisons sample the output every 300
frames, including the last frame of the check.

With VU1 back on its own thread, a local copy of `runtime/ee_provider.cpp`
counted why compiled code was passed over. It left the choice of code
unchanged. The final modules gave the same cycle counts and matched
all 582 fingerprints again. The counters use eighths of a guest cycle
and cover all 6,996,332,196 eighths interpreted inside the executable
in this run. They assign a reason to a whole interpreted block when
it returns, so check the sum again before using them on another run.

| What the block contained | Executions | Eighths of an EE cycle |
|---|---:|---:|
| Parts of several functions, each part known | 22,743,591 | 6,942,195,499 |
| Parts of several functions, at least one unmatched | 210,599 | 53,802,091 |
| One function, unmatched | 7,181 | 334,606 |

**99.23% of the interpreted cycles inside the executable in these
29,100 frames** came from the first row. The check took each function's
part of the block and compared the hashes of all its segments with one
version of that function at a time, including the original. Each part
matched. This does not establish that the combination was compiled as
a unit or how often this happened later in the session.

In `IdentifyBody`, a PCSX2 block can extend across several functions.
Only the first may match a captured variant. All the later parts must
match the original executable. When this fails, `blockStart` records
the function at the start again and the interpreter runs the block.
Recompiling that function alone leaves the same problem on the next run.

### Time on the CPU thread

For frames 25,800 to 29,100 the host with debug symbols, without the
extra counters, took 19,285 samples of the CPU thread. The final game
module had no line information. The run matched all 582 fingerprints.
The profile attributed 47.80% of samples to PS2Native's runtime and
30.53% to compiled EE game code. **25.67% of all samples** were in
`ps2n::ee::blockStart`, including 7.48% on one line of the binary search
in `lower_bound`. The full 0.11 replay recorded 24,689,873,414 checks
from variant labels and 4,874,615,959 calls passed on to variants.
The guest's share of interpreted cycles alone cannot tell us how much
time a change would save on the computer.

Two experiments follow from this. First, keep the result of a lookup
that redirects to a variant in the same image, subject to the existing
checks for changes to code and pages. Measure the effect on repeated
calls through `blockStart`. Second, capture and compile the complete
blocks seen crossing function boundaries. Check the whole sequence in
memory before using it, invalidate it on changes, and preserve PCSX2's
block timing, including branches and their delay slots. Unseen code
still needs a fallback. Both ideas apply without identifying a game.
Neither has been implemented or timed here. Test them separately on this
recording, a different session and the existing benchmark games. Judge
them by time during play with the same results, even if compilation takes
longer.

The local measurement directory holds `test1-rawprobe.log`,
`test1-probe.log`, `test1-stock.log`, `explain-probe.log`, `build-probe.ps1`,
`diagnostic.txt` and `sample1-sample.log`. The CPU profile is in
`build/windows-clang/ps2n/tests/game/rc2-90/sample1-sample/ps2n-static/profile.txt`.

## Code a program loads, compiled as what was in memory together (ADR 0091)

The two targets the section above ends with, in its order, each measured
apart on the same recording, on 2026-12-17 and 18. The scripts and logs are in
`build\measure\rt91` (`common91.ps1` has what they share). Every run below was
the recorded session at every fingerprint compared, but Agent Under Fire's
(below), with VU1 on its own thread, Vulkan at 1×, without a window or a speed
limit, alone on the development computer. Stock PCSX2 is v2.9.198 as its
releases are built (`build\windows-clang-stock`).

### The answers kept with the block

`blockStart()` had a table of 1,024 places for its last answers, each good only
until any block was formed or thrown away. The answer is now kept in the block's
own record (docs/execution-model.md, "Where compiled code enters a block").

To frame 29,100, two rounds in turns, the same 0.11 modules on both runtimes:

| | `main` (`243cdbd`) | Answers kept with the block |
|---|---:|---:|
| Frames 25,800 to 29,100 | 27.67 s, 28.38 s | 24.81 s, 25.32 s (−10.6%) |

Jak II's first session to frame 20,000, two rounds: 88.9 s and 88.5 s, 88.5 s
and 88.2 s: no change to speak of.

### What the levels' code is

Four levels' code, loaded in turn over the executable's `.text` from `002A3288`
and past its end: 254,295, 252,826, 219,516 and 162,196 instructions, as
captured whole. Of the addresses two of them both have, they hold the same word
at 0.3 to 0.4%. So the "versions of the executable's functions" the section above
counts (3,390 pieces at 1,428 addresses) are four programs, cut where another
one's functions begin and end.

### Captured and compiled whole

The maintainer's session captured again as overlays, by runs of the recording on
0.11's modules, and compiled. Frames 25,800 to 29,100 took 14.3 to 14.7 s in five
runs (25.1 s with the first target alone; stock 12.3 s). The whole recording:

| | in all | 1–25,800 | 25,800–29,100 | 59,700–86,100 | 191,100–192,000 |
|---|---:|---:|---:|---:|---:|
| PS2Native 0.11 (the section above) | 2,103.1 s | | 29.08 | 333.30 | 13.14 |
| Both targets | 1,010.6 s | 72.43 | 14.40 | 156.36 | 6.10 |
| Stock PCSX2 v2.9.198 | 743.2 s | 69.23 | 12.33 | 96.42 | 4.86 |

("In all" counts the start as well, but for 0.11, whose figure is from the first
frame to the last.) The interpreter carried out 5,325,475 EE cycles, where it
had 66,172,990,249. The game's module is 95.0 MB, where it was 143.5 MB.

### Pieces at the same addresses

Whether two pieces of code at the same addresses are one, changed in places, or
other code loaded there is decided by how many of the words both hold differ:
one in 64 at most (`kChangedInPlaces`). Pieces two runs captured, as the
recompiler puts them together (pairs sharing 8 words or more):

| The two runs | Pairs | The same | Up to 1/256 differing | 1/256 to 1/16 | 1/16 to 1/4 | More |
|---|---:|---:|---:|---:|---:|---:|
| Jak II, sessions 20261214 and 20261216 | 153,828 | 2,724 | 2 | 0 | 126 | 150,976 |
| Jak 3, sessions 20261211 and 20261214 | 178,421 | 3,256 | 0 | 0 | 147 | 175,018 |
| Jak and Daxter, two of its sessions | 88,244 | 1,612 | 0 | 0 | 88 | 86,544 |

The two of Jak II differ in one word of 539. Those between a sixteenth and a
quarter are small: 3 words of 17 or 18, 4 of 32, the versions of a function that
name other symbols. Any number from one in 256 to one in 16 tells all of them
apart alike. Ratchet & Clank 2's levels hold the same word at 0.3 to 0.4% of the
addresses two of them both have (above).

### VU0's short runs

A profile of frames 59,700 to 86,100 then had the game's code at 31.4% of the CPU
thread's samples, PS2Native's runtime at 42.2%, the core at 9.6%, micro code at
8.5% and the IOP's code at 4.5%. In the runtime, after `blockStart()` (17.8%, next
section), `vu::Provider::Execute()` had 8.4% and `cop2Instruction()` 4.3%;
`eventTest()`'s 6.3% is PCSX2's own work for the DMA controller and VIF.

The game exchanges registers with a micro program on VU0 while both run: in the
whole recording 9,129,908,845 COP2 instructions went through the runtime with
VU0 running, and VU0 was brought up to the EE's time in 9,012,436,029 runs, of 6.9
blocks each. 8,689,257,192 of them stopped for their cycles, not at an end; in
5,951,480,933 the program only waited in a loop for a register to change.

Such a run now goes on from where the last one stopped without looking for the
program and block again, and a wait passes with one division. Frames 25,800 to
29,100, two rounds in turns: 14.34 and 14.47 s before, 13.20 and 13.24 s after
(−8.2%).

### Calls passed on between two levels' images

With both targets and VU0's part done, the whole recording still made
646,925,552 calls from one image's code to another's. In frames 59,700 to 86,100
`blockStart()` was still 17.8% of the CPU thread's samples. A block two levels
have in common was in one image, as a single block captured long before, and the
rest of its loop in another: each turn of the loop went through `blockStart()`
twice, and each time from inside the turn before, 4,400 bytes of stack further
down.

Two changes: what such a pass costs (its answer looked up without a frame of the
compiled code's registers), and the cause: a block compiled only from a capture
of single blocks is captured again with what it leads to, while it goes on
running compiled.

To frame 86,100, one run each:

| | 1–25,800 | 25,800–29,100 | 59,700–86,100 | calls passed on |
|---|---:|---:|---:|---:|
| Both targets and VU0's part | 72.24 s | 13.22 s | 148.37 s | |
| A pass that costs little, and what ran so captured again | 71.95 s | 13.19 s | 124.51 s | 646,925,552 in the whole recording |
| What that run captured compiled | 72.34 s | 12.93 s | 107.53 s | 597 |
| Stock PCSX2 | 69.23 s | 12.33 s | 96.42 s | |

The compile took 68 s, 105 of 234 files. Of the 50,814 blocks and 3,391 pieces of
code the folder's record held from before, 50,814 and 3,390 went with an
overlay that holds them; its `capture.toml` went from 29,900,605 to 13,134,781
bytes, merged in 0.8 s, and stays so when merged again. The game's module is
99.4 MB.

Two smaller changes, each one run to frame 86,100: the COP2 transfers told
apart once (59,700 to 86,100: 106.01 s where 107.53 s), and the code after a
delay slot that a branch goes to followed (105.71 s): no block of the
executable's code is interpreted any more, nor any of the levels' code.

### The whole recording

| | in all | 1–25,800 | 25,800–29,100 | 59,700–86,100 | 191,100–192,000 |
|---|---:|---:|---:|---:|---:|
| PS2Native 0.11 (the section above) | 2,103.1 s | | 29.08 | 333.30 | 13.14 |
| This work, with the parts above | 802.5 s | 73.76 | 12.72 | 105.52 | 5.20 |
| Stock PCSX2 v2.9.198 | 743.2 s | 69.23 | 12.33 | 96.42 | 4.86 |
| This work as it ends, the copy counted again (`c3`) | 803.8 s | 72.91 | 12.89 | 106.42 | 5.20 |
| Stock PCSX2, in turn with it | 748.9 s | 70.37 | 12.44 | 96.43 | 4.89 |

The last two rows are the runtime as it was built last (the order compiled code
is looked for in, below), on the copy as a folder brought up to date ends: the
levels' code compiled whole and counted again (`count91.ps1`, its game module
95.1 MB). The run is the session at all 4,796 fingerprints and ends with the
recording's picture and sound: 1.07 times stock PCSX2's time, where 0.11 took
2.86 times. The interpreter carried out 193 EE cycles, 61 of them in the
executable's code, where compiled code hands two blocks to it on purpose, 28
times in all; no block of the levels' code. 1,187 calls were passed on from one
image to another. 300 frames at a time, it took a median 1.08 times stock's
time, 90% of the stretches 0.95 to 1.13 times, none more than 1.21. No stretch was below the console's pace: the slowest went at
118 frames a second, stock's at 98, both at frame 26,700.

What is left is spread evenly. In the whole recording 9,129,908,845 COP2
instructions went through the runtime with VU0 running, and VU0 was brought up
to the EE's time 9,012,436,029 times.

**The time of one build varies with the computer.** Frames 300 to 10,800 took
28.8 s at 18:53 and 30.2 s at 22:16 on the same runtime and modules (`main`),
two runs each, where stock PCSX2 took 28.9 s at both times. Only runs made in
turns are compared here.

### Jak II's movie player

Jak II loads a movie player, an executable of its own (`MOVIE.ELF`), whose C
runtime starts with the same words as the game's at the same addresses
(from `0010012C`), so that the runtime puts the player's compiled code in use
from the start, as 0.11 did. This work's first runtime looked for a block among
the executables a program loaded before the executable's own code. In the first
runs of Jak II's sessions with it (the rows of the tables below marked "this
work's runtime" and "compiled with what those two runs captured"), a block of
the game's ran in the player's code and went on to a label of the player's, whose
code was not in memory: one block of the game's, 13 instructions, was
interpreted, and the player's function captured with the game's words. The
executable's own code is now looked in before an executable the program loaded,
but where that program's own code asks (docs/execution-model.md).
`tests/programs/samestart.s` has in one place the words of another program at
the same addresses, and never loads it: `programs/loaded/samestart` failed on that
runtime (one block of the executable's code interpreted, the other program's code
put in use once) and passes now. The runs in turns are on the runtime with the
correction.

### What a folder made before goes through

Jak II's and Jak 3's folders, copies of the maintainer's made with 0.11, through
the path an update would take them on: their sessions run with this work's
runtime on 0.11's modules, which captures again the code the game loads; the
copies compiled with what those runs captured; and counted again, as the update
has a folder do after the next session (`work\count-again.txt`, written when the
update's compile changes the game's code, which this work's header does for
every file). Each session to frame 60,000; the rows marked "in turns" were run
one after the other, all three sides of a session together.

| Jak II | 20261214 | 20261216 |
|---|---:|---:|
| 0.11's modules, `main`'s runtime | 144.7 s | 273.5 s |
| The same modules, this work's runtime (the session after the update) | 146.9 s | 277.7 s |
| Compiled with what those two runs captured | 151.9 s | 289.1 s |
| In turns: 0.11's modules | 160.0, 146.9, 147.0 s | 278.0, 274.7, 275.7 s |
| In turns: compiled, not counted again | 163.7, 153.4, 154.1 s | 289.5, 288.8, 291.7 s |
| In turns: and counted again | 146.7, 146.6, 146.5 s | 278.3, 278.1, 275.0 s |

| Jak 3 | 20261211 | 20261214 |
|---|---:|---:|
| 0.11's modules, `main`'s runtime | 323.0 s | 328.0 s |
| The same modules, this work's runtime | 314.3 s | 331.2 s |
| Compiled with what those two runs captured | 308.0 s | 336.8 s |
| In turns: 0.11's modules | 325.0, 327.1, 328.7 s | 329.4, 331.5, 332.8 s |
| In turns: compiled, not counted again | 307.1, 312.4, 313.2 s | 341.0, 340.4, 342.5 s |
| In turns: and counted again | 302.2, 294.6, 295.2 s | 324.5, 329.2, 327.8 s |

Every run was the session at the 1,200 fingerprints compared. The runs with
this work's runtime on 0.11's modules captured 397,909 and 530,965 instructions
of Jak II's (3,031 and 4,309 overlays), 690,325 and 597,547 of Jak 3's (5,242
and 4,275 overlays). The compile took 69 s for Jak II (532 of 648 files) and
203 s for Jak 3 (1,041 of 1,173); the count and the compile with it, 277 s and
560 s. Jak II's module went from 44.4 to 51.8 MB, its record from 17.4 to
10.2 MB; Jak 3's from 166.8 to 173.3 MB and from 75.3 to 62.3 MB.

Without counting again, the code compiled the new way is slower where the
game's own loaded code is hot: what the folder's counts were taken on is the
code 0.11 made, in other functions. Counted again, Jak II takes what 0.11 took
(146.6 s where 147.0 s, 277.1 s where 276.1 s, the mean of the rounds in turns
but the first one on session 20261214), and Jak 3 9.1% and 1.2% less (297.3 s
where 326.9 s, 327.2 s where 331.2 s). The first runs in turns on session
20261214 of Jak II, 160.0 and 163.7 s, were taken while another program used
0.8 of a processor (at 23:43): the two rounds after, the computer quiet, are
the measure.

**What the runs on the new code still noted.** In each of them 27 or 28 pieces
of Jak II's code were noted again and 26 or 27 of Jak 3's, code met for the first
time in 8 or 9 of the 1,999 half seconds (from frame 180 or 210 on), 0.00% of
the EE's cycles, the notice not due once (0.11 on its own modules: none of Jak
II's, 3 or 4 of Jak 3's). All but one or two of the pieces were in the buffer
from `017FB9D8` to `017FBFF8`, where both games put the code each file they load
runs once: of each, the first one to five words were missing from what the
earlier run had captured, the words that such code has in common
(docs/execution-model.md, "Code that begins as other code at its address did").

The copies counted again were compiled once more with what their runs had noted
(`conv.ps1`: 17 s for Jak II, 61 of 649 files; 44 s for Jak 3, 294 of 1,174) and
their sessions run again, each once:

| | 20261214 / 20261211 | 20261216 / 20261214 |
|---|---:|---:|
| Jak II: pieces noted, half seconds with code met for the first time | none, 0 | none, 0 |
| Jak II: time | 145.9 s | 273.5 s |
| Jak 3: pieces noted, half seconds with code met for the first time | 2 (63 instructions), 2 | 1 (44 instructions), 1 |
| Jak 3: time | 294.1 s | 325.7 s |

Jak 3's last ones are the rest, after a call, of code a file runs once (from
`017FBF44`), whose part before the call is another file's too, captured before;
and the end of a function at `016A1594`, loaded there in at least three versions
that differ in the symbols they name, all with the same first words. Compiled
once more with what those runs noted (32 s, 2 files), Jak 3's sessions noted
nothing and met no code for the first time: 293.6 s and 325.9 s.

### The folder's own count of play

A folder counts what its game's code does most once, after a session, and once
more after a later PS2Native brought it up to date and compiled its game again
(ADR 0045, ADR 0048): `work\count-again.txt`, written by the update's compile
when it compiles anything (`wizard/remake_main.cpp`). The counts are kept by the
compiled functions' names, and the functions of an overlay are new ones, so what
was counted of the code the game loads counts for nothing once that code is
compiled as overlays.

- **Ratchet & Clank 2:** counted again with the overlays, or with what did not run
  in the minutes counted compiled as code nobody knows about rather than as cold
  code, frames 59,700 to 86,100 took 105.1 and 105.4 s where 105.7 s. Its hot
  code is the executable's own.
- **Jak II and Jak 3,** whose engine is code they load: the code compiled as
  overlays took up to 4% longer than 0.11's before it was counted again, and
  as long or less after (the tables above).

No rule of the wizard's is needed for it. This work changes a header that every
file of a game's code includes (`ps2n/recomp.h`), so an update compiles every
file again and writes `count-again.txt`. The session after the update captures
the overlays, and the compile after that session compiles them and counts on
that session. So a folder brought up to date runs one session on its game
compiled as before, and the next one on its overlays, counted. A rule that
counted again where a compile first made overlays was written and taken out:
for an update it counts what the update already counts, and in a folder made with
this work it would count again only where the game first loaded code after the
session counted on, which no other code met late is counted again for.

### The four timed games through an update

The four games ADR 0047's timings use (`build\measure\timed.txt`), on copies of
their folders as 0.11 made them (`build\measure\kit75`), through what an update
to this work brings (`bench91.ps1`):

1. **The session after the update,** 0.11's modules with this work's runtime
   ('b'), against the same modules with `main`'s ('a'), two rounds in turns. It
   captures again what 0.11 compiled from single blocks.
2. **The compile after it,** by the folder's own `ps2n-remake`, given this work's
   recompiler and header and left as the wizard's update leaves a folder
   (`work\brought-up-to-date.txt`): what 'b' captured as the session's record,
   and the session the folder counted on before, so that it counts once more.
3. **The sessions after,** the copy's modules with this work's runtime ('c'),
   against 'a' and stock PCSX2 ('s'), six rounds in turns.

| | Jak and Daxter | Gran Turismo 3 | Agent Under Fire | Killzone |
|---|---:|---:|---:|---:|
| 1. 'a', 0.11 | 34.26, 33.03 s | 18.58, 18.75 s | 21.15, 21.29 s | 32.41, 32.26 s |
| 1. 'b', the session after the update | 34.57, 35.11 s | 18.57, 18.92 s | 21.10, 21.33 s | 32.44, 32.54 s |
| 1. What 'b' captured again | 1,788 overlays | none | none | none |
| 2. The compile and the count | 242 s | 137 s | 385 s | 413 s |
| 2. Files compiled again, of all | 462 of 500 | 101 of 139 | 167 of 205 | 85 of 123 |
| 2. The game's module | 35.0 → 41.0 MB | 16.0 → 20.2 MB | 96.9 MB, the same | 93.8 MB, the same |
| 3. 'a', 0.11, the mean of six | 33.35 s | 18.82 s | 21.34 s | 32.53 s |
| 3. 'c', after the compile | 33.09 s | 18.65 s | 21.19 s | 32.56 s |
| 3. 's', stock PCSX2 | 35.42 s | 18.95 s | 27.72 s | 34.42 s |
| 'c' / 'a' | 0.992 | 0.991 | 0.993 | 1.001 |
| 'c' / 's' ('a' / 's') | 0.934 (0.941) | 0.984 (0.993) | 0.764 (0.770) | 0.946 (0.945) |

The runs of one side differ among themselves by up to 1.2 s in Jak and Daxter
(32.42 to 33.57 s after the compile, 32.93 to 34.24 s on 0.11) and 0.45 s in
Gran Turismo 3: no change to speak of in any game. Jak and Daxter's session
after the update, which captures the code it loads again as it runs, took 3.5%
more than on 0.11 (34.84 s where 33.65 s, the means of two); after the compile
it interpreted 1,063 EE cycles where 0.11's had 2,281,429. The other three
captured nothing: their code is the executable's. Every run of Jak and Daxter,
Gran Turismo 3 and Killzone, 54 of them, was the session at every fingerprint.

The files not compiled again are the BIOS's, the IOP's and the vector units'
code, which does not include the header this work changes. Agent Under Fire's
numbers compare different work: with the VU thread on, every one of its runs left
the session at frame 1,900, each differently (ADR 0051).

### A new game's first session

Jak and Daxter and Gran Turismo 3, whose code a session meets is all code they
load (`fresh.ps1`), on copies of their folders compiled from their executables
alone (`fresh\<game>-seed`): their own first session run once with `main`'s
runtime and once with this work's, each run's capture compiled and counted on that
session by the folder's own compile, and both folders timed on the session ADR
0047's timings use, two rounds in turns: `main`'s runtime on the folder made the
old way ('old'), this work's runtime on it ('old2') and on the folder made the new
way ('new').

| | Jak and Daxter | Gran Turismo 3 |
|---|---:|---:|
| The first session, `main`'s runtime | 242.0 s | 111.6 s |
| The first session, this work's runtime | 249.8 s (+3.2%) | 114.7 s (+2.8%) |
| The CPU thread's time in it | 235.4 s, 242.7 s | 108.1 s, 111.2 s |
| What this work's run captured | 2,772 overlays, 299,381 instructions | 265 overlays, 216,896 instructions |
| The compile and the count, the old way and the new | 167 s, 196 s | 119 s, 133 s |
| The game's module | 22.7 MB, 26.8 MB | 16.0 MB, 20.3 MB |
| The timed session, 'old' | 32.95, 33.23 s | 18.51, 18.97 s |
| 'old2' | 33.21, 33.54 s | 18.54, 18.93 s |
| 'new' | 33.07, 33.40 s | 18.48, 19.04 s |
| EE cycles interpreted in it, 'old' and 'new' | 6,760,879, 991,075 | 508,533, 3,389 |

Both first sessions interpreted 43 to 44% of the EE's cycles. Compiled, the code
captured the new way runs as fast as that captured the old way, and much less of
it is interpreted; the first session itself takes 3% longer, the CPU thread's
work.

Jak and Daxter's first session profiled on both runtimes (`prof91.ps1`, with
`-TimeProfile`; `build\measure\rt91\prof`): 167,081 samples of the CPU thread
on `main`'s, 171,149 on this work's. None was in what captures the code
(`runtime/overlays.cpp`). The interpreter's own functions had the samples that
grew: `RunRecBlock` 16,421 on `main`'s, and 19,011 on this work's in it and in
the two parts the compiler made functions of their own of (`RunRecSteps`,
`blocks::EnterManual`); `ProviderExecute` 12,208 and 14,174; where VU0's
interpreter had 999 fewer and `dispatch` 815 fewer. The build of this work's
runtime says why: the compiler dropped the counts of the profile of play (ADR
0047, counted on 0.11's code) for 16 functions of `runtime/ee_provider.cpp`
whose code changed, `ProviderExecute` (up to 4,658,608,796 counts) and
`RunRecBlock` (2,207,020,726) the first of them, then `jump`, `Cop2Prologue`,
`cop2Instruction`, `blockStart` and `dispatch`. So every timing in this
section had this work's runtime without its profile there, compiled play too.
A release counts the profile again on the code it releases
(`runtime-profile.ps1`).

### The profile of play counted again

`runtime-profile.ps1` on this work's code, into a file of its own
(`build\measure\rt91\pgo\runtime-91.profdata`; the build trees'
`build\pgo\runtime-windows.profdata` stays 0.11's), and a trial tree built
with it (`tree-p91`, host `p91`), timed in turns against `main`'s runtime with
0.11's profile.

The first try stopped at Primal's boot: three of the seven training folders,
`build\measure\kit15\games\jakfirst`, `gt3first` and `primal`, hold modules made
on 2026-12-12 by ADR 0089's measurement, which call `blockAsk` and `jump` with
that experiment's extra argument; neither `main`'s runtime nor this work's has
it, and the module does not load (error 127). A release brings every training
folder up to date with its own wizard before it counts (`release.ps1`, its
`training` part), so a release is not stopped by it; `runtime-profile.ps1`
alone is. Here copies of the three (`rt91\train`) were brought up to date with
the wizard of a PS2Native folder made from this work's module tree
(`rt91\kit91`) and compiled, as a release does; kit15's own folders stay as
they are. The four of kit75 run with 0.11's modules, as an update finds them.
The profile came to 1,641,392 bytes (0.11's: 1,622,888), and the trial tree's
build dropped the counts of one function, in PCSX2's GS texture cache, where
this work's builds before had dropped 16 of the interpreter's and the
dispatcher's.

A new game's first session again (`first91.ps1`: the same copies compiled from
their executables alone, their own first session, which captures all it meets),
two rounds in turns, `main`'s runtime with 0.11's profile against `p91`:

| | `main` | `p91` | Of the CPU thread, `main` and `p91` |
|---|---:|---:|---:|
| Jak and Daxter | 226.19, 225.49 s | 226.47, 227.07 s (+0.4%) | 221.35 s, 222.82 s (+0.7%) |
| Gran Turismo 3 | 107.22, 107.06 s | 106.70, 108.01 s (+0.2%) | 103.83 s, 104.68 s (+0.8%) |

So the first session's 3% was the profile: with it counted on this work's code,
capturing all a first session meets costs under 1% of the CPU thread, and less
than the runs differ among themselves in time. `main`'s runtime itself took
16 s (Jak and Daxter) and 4 s (Gran Turismo 3) less than in the runs of the
section above, made hours before: only runs made in turns are compared.

The four timed games, the copies compiled after one session as above ('c'),
on `p91`, against 0.11's modules on `main`'s runtime ('a'), four rounds in turns
(`bench91.ps1 -NewHost p91 -Only a,c`):

| | 'a' | 'c' on `p91` | 'c' / 'a' |
|---|---:|---:|---:|
| Jak and Daxter | 30.88 s | 30.81 s | 0.998 |
| Gran Turismo 3 | 18.10 s | 18.12 s | 1.001 |
| Agent Under Fire | 20.41 s | 20.42 s | 1.001 |
| Killzone | 30.95 s | 31.02 s | 1.002 |

As with 0.11's profile (0.99 to 1.00), compiled play is what it was on 0.11,
the differences smaller than those among one side's runs. Every run of the three
games but Agent Under Fire was the session at every fingerprint (24 of 24).
These rounds, made in the morning, took 4 to 7% less than the night's, on both
sides.

The whole Ratchet & Clank 2 recording on `p91` with the copy counted again
(`c3`), and stock PCSX2 in turn with it (`whole.ps1 -Tag w10`):

| | in all | 1–25,800 | 25,800–29,100 | 59,700–86,100 | 191,100–192,000 |
|---|---:|---:|---:|---:|---:|
| This work, its profile counted on its code | 750.0 s | 68.96 | 12.22 | 98.22 | 4.79 |
| Stock PCSX2 v2.9.198 | 711.8 s | 66.66 | 11.96 | 91.07 | 4.69 |
| This work's time / stock's | 1.054 | 1.035 | 1.022 | 1.079 | 1.021 |

Both runs were the session at all 4,796 fingerprints and ended with the
recording's picture and sound; the interpreter carried out the same 193 EE
cycles. 300 frames at a time, a median 1.06 times stock's time, 90% of the
stretches 0.94 to 1.12 times; the five above 1.15 are where both go at 4 to 29
times the console's pace (stock at 1,753 frames a second at frame 155,100). The
slowest stretch went at 122 frames a second, stock's at 97, both at frame
26,700. With the profile counted on 0.11's code the same copy took 1.07 times
stock's time, in the night (above).

### Tests

Every test of both Windows trees, built from the working tree, with the
maintainer's BIOS (`tests-all.ps1`): 1,569 in the development tree, where 1,440
were, and 1,646 in the module tree, where 1,514 were, every one passed, none
skipped, none disabled, and the four runs of the unit tests. The new ones are the
programs `levels`, `vuwait` and `samestart` under every configuration, and
`earlier-capture/overlay` and `earlier-capture/selfmod`, the two programs built
from captures written the way before, which run with nothing interpreted and
write down again what ran as versions or single blocks, as the capture the new
way has it: 129 and 132.
`programs/loaded/samestart` failed on the runtime before the order compiled code
is looked for in was corrected (above). On Linux, under WSL 2 (Ubuntu 22.04) on
the development computer, the same working tree carried into the clone
(`linux91.ps1`, logs `build\wsl\linux91-*.log`): 1,569 and 1,645, every one
passed, none skipped, none disabled, one fewer in the module tree than on
Windows, as before.

`vuwait`, the first of our programs whose EE code and a running micro program
exchange data, is compared with stock PCSX2 under every setting but VUSyncHack
and FullVU0SyncHack, as the console-recorded VU programs are: there stock
PCSX2's own run of it came out one of two ways from one start to the next
(2026-12-17), parting at its sync point 23,730, through the 64-bit read of
`nextBlockCycles` that PS2Native does not follow (ADR 0056, decision 3), and
PS2Native's, made to read the 64 bits for a trial, did the same. Those two
comparisons are not made (`PROGRAMS_UNSTEADY_same-as-stock-fix-vusync` and
`-fix-fullvu0sync`, with their cause in
`tests/same-as-stock-known-differences.cmake`), and are not among the tests
counted above.

### The maintainer's answers (2026-12-18)

Asked whether ADR 0090's records and this work are committed as two commits and
pushed (recommended: yes), whether 0.12 is released with this work (yes),
whether their game folders are brought up to date after that release (yes),
whether the pieces of code that begin as other code at their address did are
left as they are (yes), whether kit15's three training folders are left for the
next release to bring up to date (yes), and whether the copies in
`build\measure\rt91` are kept until that release, then deleted (yes), they
answered "1. Yes 2. Yes 3. Yes 4. LEave them 5. Leave them 6. Keep them until
the release only, then delete them." (ADR 0091, "The maintainer's answers"):

- **Committed and pushed:** ADR 0090's records alone, then this work, with the
  website's tile of tests, its date and the README.
- **0.12** is made with this work as every release is: the runtime's profile of
  play counted again on its code, every test on both systems, the timings.
- **Their game folders** are brought up to date with 0.12 once it is out.
- **Left as they are:** the pieces of code noted again after a compile, and
  kit15's three training folders, which 0.12's training part brings up to date.
- **The copies in `build\measure\rt91`** (25 GB) are kept until 0.12 is
  released, then deleted; their logs and scripts are kept.

## 0.12 (ADR 0092)

The maintainer's answers of 2026-12-18 to ADR 0091's questions: "2. Yes" to
"Release 0.12 with this work. The release counts the profile again and times
everything.", and "3. Yes" to their game folders brought up to date after it.
0.12 is ADR 0091 for users, with ADR 0087's and ADR 0088's changes to PCSX2's
code, made as 0.11 was as far as the draft; ADR 0092 has how the answers are
read and the session's choices.

What differs from 0.11's making: a header every file of a game's EE code
includes changed, so the training part compiles each training folder's EE code
again, and the four timed copies on Windows and `jak-vut` inside WSL have their
captures and counts made anew with 0.12's programs before the runtime's profile
is made (ADR 0092). Ratchet & Clank 2's recording is timed whole on the
release's runtime as well.

### Made and tried (2026-12-18)

The version was committed and pushed with ADR 0092's record as `93dc9d6`
(dated 01:18 UTC). Every part ran from that commit, the tree differing from it
in no file, on the hidden desktop from 10:43 UTC, no game running:

- **Windows:** `release.ps1 -Parts first,training`, the timed copies' captures
  and counts, then `-Parts profile,build,test,kit,unpacked,earlier`, 10:43 to
  11:47 UTC (`build\measure\release-12-a.ps1`; its log
  `build\release\release-0.12a.log`).
- **Linux:** inside WSL the clone first set back to its last commit, 0.11's,
  52 files of ADR 0091's trials there restored and 20 not in git taken away,
  each one found in `93dc9d6` first (`build\measure\wsl-clone-clean-12.sh`);
  then `release.sh` with the same parts, `jak-vut`'s captures and counts
  between them, 10:44 to 11:58 (`release-12-linux.ps1`,
  `release-12-linux-count.sh`; the logs `build\wsl\release-0.12-a.log`,
  `release-0.12-count.log` and `release-0.12.log`).

**The training folders,** seven on each system, were brought up to date by the
wizard of a first PS2Native folder made from the tree, and each one's own
`ps2n-remake --before-play` compiled what 0.12 changes in its code: 12 to 94 s
each on Windows, 3 to 107 s inside WSL. On Windows, of the files 0.12 could
change, 66 of Jak and Daxter's 147 came to other code than 0.11's and were
compiled, 27 of Gran Turismo 3's 102, 1 of Killzone's 84 and none of Agent
Under Fire's 167; and 67 to 73 of the 77 of each of the three of `kit15`,
which held ADR 0089's modules (ADR 0091's fifth answer).

**The timed copies' captures and counts** (ADR 0092): each copy's timed
session was run once by its own new runtime, VU1 on PCSX2's VU thread; what
the run met was given to the folder as `captures\paused-<time>\capture.toml`,
and the folder's own `ps2n-remake` compiled it, counted on the session it had
counted on before and compiled with the counts:

| | The timed session run | What it met | Its own compile | Its counts | Its game module |
|---|---|---:|---|---:|---:|
| Jak and Daxter | the session at 167 of 167 fingerprints; 2,281,429 EE cycles interpreted | 3,059,054 bytes | 319 s; 372 of 500 files | 13.6 to 15.8 MB | 34.3 to 41.0 MB |
| Gran Turismo 3 | 173 of 173; 111 | 3,156,038 bytes | 196 s; 28 of 139 | 7.7 to 9.0 MB | 15.2 to 20.2 MB |
| Agent Under Fire | parting at frame 1,900, as its runs with the VU thread on do; 123 | 214 bytes | 296 s; nothing new | 31.1 MB, the same size | 96.9 MB, the same size |
| Killzone | 186 of 186; 111 | 1,357 bytes | 424 s; 4 of 123 | 29.2 MB, 88 bytes more | 93.8 MB, the same |
| `jak-vut`, inside WSL | 167 of 167 | 3,059,054 bytes | 546 s | 13.5 to 15.7 MB | |

Agent Under Fire's code had come out of the training part's compile the same
as 0.11's, so that its folder had nothing to count again; the script asked for
the count all the same (`work\count-again.txt`), and the counts and the module
came out the size they were. Each count ran its session as the session at
every fingerprint.

**The runtime's profile of play,** counted anew from the same seven training
runs:
- **Windows:** 390 s; 5,649 functions (0.11's: 5,594).
- **Linux:** 1,067 s, Windows' parts running beside it; 5,301 functions
  (0.11's: 5,259).
- **The release trees** were built with them: 74 s on Windows, 84 s on Linux.
  Each build dropped the counts of one function, PCSX2's
  `GSTextureCache::Move` (48 counts), as the trial tree of ADR 0091's had,
  and none of PS2Native's. The profiles before are kept beside them
  (`build\pgo\runtime-windows-before-0.12.profdata`,
  `build/pgo/runtime-linux-before-0.12.profdata`).

**The tests,** none skipped and none disabled:
- Windows' release tree, 1,646 passed;
- Linux's release tree, 1,645 passed; its development tree, 1,569 of 1,569;
- the tools' unit tests, 4 of 4 on each;
- the thirteen comparisons of `dma/vif/stcycl` that 0.11's release trees
  disabled run since ADR 0088's change.

**The downloads.**

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.12-windows-x64.zip` | 115,626,452 | `c3c0f7712626ba12ae6a4a269bc3de763d8bb71f207b7b9acc791b6dca1ae674` |
| `PS2Native-0.12-linux-x64.tar.xz` | 145,330,048 | `9c608db8d69cd31cd924e0d08c02f2cb091a262a02c6adc7588f4a07c2d64d41` |

- **The folders:** 496 files on Windows, 601 on Linux, two more than 0.11's:
  the patches of ADR 0087 and ADR 0088 in `licences\PCSX2-changes`.

**Each download, unpacked elsewhere:**
- **Its runtime** read Primal's `.chd` with nothing but the system on `PATH`.
- **Its wizard** made Jak and Daxter from the disc image, every default
  accepted, the game's opening played and compiled: 340 s on Windows, 318 s
  inside WSL. Asked again, it found the folder up to date.
- **The maintainer's session** (`build\measure\sessions\jak\20261119-110909`)
  ran whole from the folder made as the session at every one of its 167
  fingerprints: 90 s on Windows and 65 s inside WSL (VU1 on the CPU thread,
  nothing drawn), with 141,600 of the EE's 41,554,654,904 cycles interpreted
  on each.
- **A copy of the folder 0.11's download made** was brought up to date by
  0.12's wizard; its own `ps2n-remake --before-play` compiled the 332 of its
  370 files that 0.12 changes, every one coming to other code (48 s on
  Windows, 28 s inside WSL). The start of the session ran from it as the
  session: 18 of 18 fingerprints on Windows, 12 of 12 inside WSL.

### Timed (2026-12-18)

Alone on the computer (`build\measure\release-12-time.ps1`, 11:58 to 13:28
UTC), ten rounds in turns, against stock PCSX2 v2.9.198 built as its releases
are, with its VU thread on, the compiled games with VU1 on PCSX2's VU thread
(`time-games.ps1 -Rounds 10 -Mark R12`; `build\release\release-0.12-time.log`).
The measurement folders are the copies whose captures and counts were made
anew above, each run by the release's runtime and by stock PCSX2's:

| Game | Stock PCSX2 (s) | Compiled (s) | Ratio | 0.11's | The session at every fingerprint |
|---|---:|---:|---:|---:|---|
| Jak and Daxter | 35.27 | 32.15 | 0.91 | 0.91 | in 20 of 20 runs |
| Gran Turismo 3 | 19.72 | 19.60 | 0.99 | 0.99 | in 20 of 20 |
| Agent Under Fire | 28.44 | 22.00 | 0.77 | 0.76 | in 0 of 20, as with 0.11: its runs with the VU thread on part from the session |
| Killzone | 35.70 | 33.68 | 0.94 | 0.93 | in 20 of 20 |

- **Next to nothing ran interpreted** in the forty compiled runs: no block of
  IOP or micro code, and of the EE's cycles at most 1,063 of 41,554,654,904,
  Jak and Daxter's, where 0.11's timing had 2,281,429: what the timed session
  meets is compiled in the copy now, as in a folder after a session.
- **Both sides took 5 to 9% longer than in 0.11's timing** (stock PCSX2's
  Jak and Daxter 35.27 s where 33.42 s): only runs made in turns are compared.
- **Inside WSL** (`release.sh --parts stock,time --rounds 10`,
  `build\wsl\release-0.12-time.log`): Jak and Daxter 35.87 s where stock PCSX2
  took 36.94 s, 0.97 (0.11's: 0.97), every run the session at every one of
  its 167 fingerprints.
- **Each ratio is within a hundredth of 0.11's.**

**Ratchet & Clank 2's recording,** run whole on ADR 0091's copy of the folder
(`c3`: the levels' code compiled whole and counted again), by the release's
runtime and by stock PCSX2's in turns, both with the VU thread on
(`build\measure\rt91\whole12.ps1`, `whole12b.ps1`, `whole12c.ps1`; logs in
`rt91\logs`, `r121-*`, `r12b1-*` and `r12c1-*`), in the order of the table:

| | in all | 1–25,800 | 25,800–29,100 | 59,700–86,100 | 191,100–192,000 |
|---|---:|---:|---:|---:|---:|
| 0.12's runtime, a search beside it: not counted | 794.9 s | 69.20 | 12.36 | 108.70 | 5.15 |
| Stock PCSX2 v2.9.198 | 753.1 s | 72.58 | 12.15 | 97.52 | 5.00 |
| 0.12's runtime | 765.3 s | 71.38 | 12.72 | 103.22 | 4.84 |
| Stock PCSX2 v2.9.198 | 718.6 s | 67.50 | 12.03 | 93.03 | 4.72 |
| 0.12's runtime | 792.6 s | 69.71 | 12.65 | 105.93 | 5.10 |

- **Over the two rounds counted,** 0.12 takes 1.06 times stock PCSX2's time
  (778.9 s against 735.9 s, the means), where 0.11 took 2.86 times; from one
  run to the next in turn, 1.02, 1.06 and 1.10. ADR 0091 had 1.05 from one
  pair, on the profile counted on its code.
- **300 frames at a time** over both rounds: a median 1.06 times stock's
  time, 90% of the stretches 0.94 to 1.13 times, none more than 1.24. No
  stretch on either side was below the console's pace: the slowest went at
  118 frames a second, stock's at 96, both at frame 26,700.
- **Every run** was the session at all 4,796 fingerprints and ended with the
  recording's picture and sound. Each of 0.12's interpreted 193 EE cycles, as
  in ADR 0091's runs.
- **Runs of one program differed by up to 5%** from one to the next (stock
  PCSX2 753.1 s, then 718.6 s): one pair is not enough to tell 1.02 from 1.06,
  and a second round was added.
- **The first run of 0.12's runtime** had a search of the repository by the
  session beside it, from about 13:04:40 to 13:06:44 UTC, two of its 13
  minutes, and was run again; it is not counted. The search walked `build\`,
  which a search from the repository's root does in Git Bash; the Grep tool
  leaves out what git ignores.

### The notes, the draft, and published (2026-12-18)

- **The notes,** `build\release\notes-0.12.md`, were written from 0.11's and
  these records: games that load their code as they play run it compiled,
  with Ratchet & Clank 2's figures; Jak 3 faster; the two corrections in
  PCSX2's core; a game brought up to date compiling its code again, once;
  thirteen games tried; six changes to PCSX2's code in the licences.
- **The draft,** a pre-release on `93dc9d6`, was made by `release.ps1 -Parts
  draft` (14:07 UTC), the tree differing from the commit in no file
  (`build\release\release-0.12-draft.log`). Its notes on GitHub were the
  file's, but for a last empty line.
- **Put to the maintainer** with the draft: publishing it, and 0.11's release
  files (ADR 0092 has the questions). Their answer: "1. Yes 2. Yes".
- **Published** at 14:25:10 UTC by the session (`gh release edit v0.12
  --draft=false`), a pre-release, the tag `v0.12` on `93dc9d6`. Both files
  were fetched without signing in: 115,626,452 and 145,330,048 bytes; GitHub
  gives them as 110 MB and 139 MB.

### Their folders given 0.12, and what was deleted (2026-12-18)

Done from 14:25 to 14:37 UTC (`build\measure\release-12-theirs.ps1`, its log
`build\release\0.12\theirs-all.log`), no game running, the tree differing from
`93dc9d6` in no file:

- **Their PS2Native folders** made again from `93dc9d6` (`release.ps1 -Parts
  theirs`, 4 s; `release.sh --parts theirs`, 4 s), their game folders as they
  were. Each was then compared with its download file for file, its games and
  PCSX2's patches aside: `build\kit` holds the zip's 496 files and
  `build/PS2Native` inside WSL the tarball's 601
  (`build\measure\compare-12-linux.sh`), the same bytes (and modes, on
  Linux), and no other file.
- **Their eleven game folders** given its programs by that folder's wizard and
  checked (`update-games.ps1 -Parts saves,update,remake,check,again`, 653 s;
  `build\measure\update-games-0.12.log`). They had 0.11's programs. Each
  folder's own `ps2n-remake --before-play` compiled what 0.12 changes in its
  code:

| Folder | Its compile | Files that came to other code, of those 0.12 could change | Counts once more after its next session |
|---|---:|---:|---|
| 007 – Agent Under Fire | 59 s | 0 of 416 | it has no counts |
| Agent Under Fire | 20 s | 0 of 167 | it has no counts |
| Gran Turismo 3 – A-Spec | 25 s | 27 of 101 | yes |
| Jak 3 | 199 s | 701 of 861 | yes |
| Jak II – Renegade | 57 s | 276 of 473 | yes |
| Killzone | 17 s | 1 of 84 | it has no counts |
| Primal | 14 s | 1 of 74 | yes |
| Ratchet & Clank 2 – Going Commando | 43 s | 57 of 133 | yes |
| Resident Evil – Code: Veronica X | 10 s | 0 of 73 | it has no counts |
| Silent Hill 2 – Director's Cut | 103 s | 75 of 75 | it has no counts |
| SSX Tricky | 11 s | 1 of 74 | yes |

- **The checks:** the start of a session of each of the ten that have one,
  run again with the new programs, was the session at 18 of 18 fingerprints;
  Resident Evil – Code: Veronica X has no session. Asked again, the wizard
  changed nothing; no memory card changed, and every session is there. The
  1.01% of the EE's cycles that 007 – Agent Under Fire's check interpreted is
  what 0.11's update showed too: 54,009,560 cycles both times.
- **Eleven folders, not twelve:** Secret Agent Clank's folder, given 0.11 with
  the others on 2026-12-09, is no longer in `build\kit\games`, which last
  changed on 2026-12-17 at 10:34 UTC. The question with the draft had said
  twelve.
- **0.11's release files deleted** the same afternoon, after a look at what
  they held: no memory card and no session on either system. Inside WSL eight
  links to the maintainer's BIOS dumps, removed as links first, the dumps
  looked at after and as they were (`build\measure\release-12-delete-11-linux.sh`);
  on Windows no link or other reparse point. Deleted: the PS2Native folder,
  the downloads, the `check`, `first-kit` and `from-earlier` folders, and on
  Windows the wizard's pictures (`shots`): 2,041,956,014 bytes on Windows and
  3,365,883,710 inside WSL. Kept: the logs, and inside WSL the pace record
  (`check-pace.txt`), as for 0.10.
- **ADR 0091's copies deleted** (`build\measure\rt91`): the copies of the
  games' and the training folders, the trial trees, the runtimes put aside,
  the modules, the sides and the PS2Native folder made for it (`bench`,
  `folder`, `fresh`, `hosts`, `jaks`, `kit91`, `modules`, `sides`, `train`,
  `tree-p91`, `trial-gen`, `remake-trial`): 27.9 GB freed. Its one junction
  (`sides\stock`, to ADR 0090's `build\measure\rc2-90\stock`) was removed as a
  link first; the 139 files it pointed to are there after as before. Kept: the
  128 scripts and logs at its top, `logs`, and the small records (`captured`,
  `captured-ov6`, `jak2-record`, `pgo`, `prof`), about 76 MB.

### The website and the README (2026-12-18)

- **The page** (`docs/index.html`) and **the README** moved to 0.12: the
  download section's title, date, lead (Ratchet & Clank 2's 2.86 and 1.06),
  files, SHA-256 and notes; how a game made earlier is brought up to date; the
  speed chart's bars of 0.11 made 0.12's (0.91, 0.99, 0.77, 0.94; 0.97 under
  WSL 2) with their seconds and its note; PS2Native's changes to PCSX2's code,
  six; the closing words. `docs/site/README.md` says where each comes from.

### A sentence of the notes corrected (2026-12-18)

- **Found** while these records were written: the notes said that in the
  first session after an update, a game that loads its code as it plays meets
  that code as new once more and runs it interpreted, a little slower, until
  the compile when the game closes. The runtime runs what an earlier version
  compiled of such code (as single blocks, or as versions of the executable's
  functions) compiled, and writes it down again as no new code
  (`runtime/ee_provider.cpp`, `NoteOverlay`, which counts it as new only where
  nothing was compiled from it); the compile after the session merges it as it
  merges any record, and holds it as overlays. ADR 0091's runs of 0.11's
  modules on its runtime showed so: Jak II's two sessions took 146.9 and
  277.7 s where 144.7 and 273.5 s, Jak 3's 314.3 and 331.2 s where 323.0 and
  328.0 s.
- **Corrected** at the maintainer's word (ADR 0092 has the question and the
  answer) at 14:44:38 UTC: that sentence alone replaced in v0.12's notes on
  GitHub, read back after; the tag still on `93dc9d6`, the two files at their
  sizes. The notes as first published:
  `build\release\notes-0.12-as-published.md`.

## A first visit to a level, faster (ADR 0093)

Another session, at the maintainer's word, worked on what a game runs the
first time it meets it, on Ratchet & Clank 2's recording, and left its change
in the working tree with the account that follows, kept as it wrote it. This
session then reviewed the change, ran every test on both systems, ran Jak II
and Jak 3 against their sessions and timed it in rounds, at the maintainer's
answers (ADR 0093), before it was committed.

### Gameplay timing on a first visit in Ratchet & Clank 2 (2026-12-18)

The Windows trial caches the decision to interpret a block at a compiled
label and specializes transfers between the EE and VU0. Both changes are
in the runtime. Existing game modules work unchanged.

The comparison uses the same 64,500 frames of Going Commando (USA, v2.00,
`20261217-111918`) once with the 0.12 runtime logic and once with the
changes. Both hosts used the same frame timer, LTO and their own profiles
from the Windows training set. Both ran uncapped with Vulkan at 1x and
VU1 on its own thread. They started with modules compiled from the full
session and switched at frame 54,000 to modules with only the opening
and the first menu compile, before the next level. This gives a compiled
stretch and a first visit in a single run. The recording lacks exact menu
times.

| Guest frames 59,700 to 64,500, first visit | 0.12 | Trial |
|---|---:|---:|
| Elapsed time, seconds | 74.744 | 59.753 |
| CPU thread time, seconds | 73.146 | 58.494 |
| Guest frames per second, slowest 300 frames | 52.75 | 65.94 |
| 300-frame stretches below 99% of console speed | 6 of 16 | 0 of 16 |
| Median interval, ms | 15.38 | 12.29 |
| 95th percentile, ms | 19.74 | 15.94 |
| 99th percentile, ms | 21.09 | 17.27 |
| 99.9th percentile, ms | 23.65 | 19.41 |
| 1% low, guest frames per second (48 intervals) | 45.38 | 53.56 |
| 0.1% low, guest frames per second (5 intervals) | 41.13 | 41.79 |
| Longest interval, ms (ending frame) | 24.93 (62,611) | 34.48 (63,629) |

These are intervals on the CPU thread (`-pace-from 59700`). The display
can show fewer distinct pictures. The compiled stretch from frame 29,400
to 36,000 took 27.420 and 26.472 seconds respectively. One pair of runs
measures the combined changes and leaves the smaller differences uncertain.

Both matched all 1,290 recorded checkpoints through the cutoff, the last
picture and sound, and all 317,342,819,885 EE cycles, 26,795,767,815 of
them interpreted. The BIOS, EE, IOP and VU captures were byte-identical.
Logs under `build\measure\play93\logs\pair1-*`.

A second check started with the opening modules and switched at frame
29,100, an estimate from the original pace log. CPU sampling covered
only frames 59,700 to 64,500. An unrelated build overlapped the opening
of the 0.12 run, so only that later stretch is comparable. It took
77.142 seconds on 0.12 and 60.396 seconds on the trial. The trial again
kept all 16 stretches above console speed. Its longest interval was
20.28 ms at frame 63,423. Both runs matched all 1,290 checkpoints.
`BlockStartAsked` accounted for 13.74% of CPU samples on 0.12 and
dropped out of the list of busiest runtime functions. `OtherStep` went
from 22.20% to 17.55%, with transfers now counted separately. See
`p1-base-profile.txt` and `p2-tested-profile.txt` in the same folder.

The final Windows build passed all four unit suites and 221 tests covering
`levels`, `overlay`, `revisit`, `selfmod` and `vuwait`. With
`-FramePacing` enabled, Jak and Daxter (167 checkpoints), Gran Turismo 3
(173), Killzone (186) and Agent Under Fire (180) matched their entire
recordings. VU1 ran on the CPU thread for Agent Under Fire and on its own
thread for the other three. These compatibility runs overlapped the tests,
so their timings are excluded.

### The maintainer's answers (2026-12-18)

The maintainer sent that session's report to this one, a picture of it. Put
to them, three questions, each with a recommendation: whether the change goes
on toward a commit once its checks are done (every test on both systems, a
Linux build, Jak II and Jak 3 run to frame 60,000 against their sessions);
whether this session reviews its code itself; whether it is timed in rounds
before any figure is published (three rounds each way of the first visit, and
the four timed games against stock PCSX2). Their answer:

> 1. Yes 2. Yes that was my idea. 3. Yes

### Reviewed (2026-12-18)

This session read the change line by line against what each part stands in
for, at the maintainer's second answer, and found nothing to correct. What it
checked is in ADR 0093, "Reviewed": the kept answer gives what
`BlockStartAsked` would have given, for as long as it is kept;
`TransferStep` does what `OtherStep` and `RunRecStep` did, in the same order;
the compiled code's short path does what `CarryOutCop2` does for the moves it
takes. Every change of the images in use is followed by `FlushCache()`, which
changes the epoch the kept answer is keyed on, a compile at the menu
included; a block formed again starts empty (`blocks::Form`).

### Every test on both systems (2026-12-18)

With the change in the working tree, each system's two trees built again, the
development trees configured again for the new program, and every test run
with the maintainer's `SCPH-70004` (`build\measure\t93\checks-win.ps1` and
`checks-linux.ps1`, their logs in `build\measure\t93\logs`):

| Tree | Tests | Passed |
|---|---:|---:|
| `build\windows-clang` | 1,611 | 1,611 |
| `build\windows-clang-module` | 1,689 | 1,689 |
| `build/linux-clang`, inside WSL 2 | 1,611 | 1,611 |
| `build/linux-clang-module`, inside WSL 2 | 1,688 | 1,688 |

None skipped, none disabled. `tests/programs/revisit.s` brings 42 tests to a
development tree and 43 to a tree a release is made from, `modules-swapped`
among them. The Windows tree a release is made from had the other session's
profile of play (`build\measure\play93\play.profdata`), as it had left it
configured.

### Jak II and Jak 3 (2026-12-18)

The two games that load the most code where other code was before, on copies
of the maintainer's folders as 0.12 left them (their programs, modules and
sessions, not their toolchain, captures or counts): each of two sessions run
to frame 60,000 with the runtime of the Windows tree a release is made from,
built with the change, VU1 on PCSX2's VU thread, on Vulkan
(`build\measure\t93\jaks93.ps1`, its logs in `build\measure\t93\logs`). Not
timed.

| Session | The session at every fingerprint compared | Blocks the interpreter carried out at a label | `QMTC2` compiled code handed to the runtime, VU0 running |
|---|---|---:|---:|
| Jak II, `20261214-224855` | 1,200, of the 1,699 written down | 4,152 | 5,271,791 |
| Jak II, `20261216-133504` | 1,200, of 2,004 | 19,592 | 16,949,187 |
| Jak 3, `20261211-153906` | 1,200, of 2,723 | 382,156 | 8,344,412 |
| Jak 3, `20261214-214206` | 1,200, of 3,348 | 681,900 | 41,437,185 |

Each run was the session at every fingerprint compared. In each, the
interpreter carried blocks out at compiled labels, and compiled code handed
transfers to VU0 to the runtime while VU0 ran: the two places the change
shortens.

### Timed in rounds (2026-12-18)

Alone on the computer, after the checks above (`build\measure\t93\time93.ps1`,
its log `time93.log`).

**Ratchet & Clank 2's first visit,** as the other session timed it once
(above): frames 1 to 64,500 of the recording `20261217-111918`, beginning with
the modules of the whole session and taking those of the opening and the
first compile at the menu at frame 54,000, before the next level; Vulkan at
1x, VU1 on PCSX2's VU thread, without a window, so as fast as the computer
goes. Three rounds in turns, 0.12's logic first in the first and the third
(the runs' logs and pace files: `build\measure\t93\logs\visit*`). 0.12's
logic is the other session's `build\measure\play93\baseline`: 0.12's
`runtime/ee_provider.cpp` and the rest of the working tree, built with main's
profile of play, as 0.12 has it, in which four functions of `host/main.cpp`
that run once a frame lost their counts (the frame times changed them). The
change is its `play93\tested`, built with the profile counted on it. Every
run was the recording at each of the 1,290 fingerprints compared, with
317,342,819,885 EE cycles, 26,795,767,815 of them interpreted (8.44%).

| Frames 59,700 to 64,500, seconds | Round 1 | Round 2 | Round 3 | Mean |
|---|---:|---:|---:|---:|
| 0.12's logic | 71.582 | 71.947 | 71.254 | 71.594 |
| The change | 57.323 | 58.262 | 57.871 | 57.819 |

0.81 times the time: 19.2% less, 1.24 times the frames a second. No stretch
of 300 frames was under 99% of the console's pace with the change; with
0.12's logic 4, 3 and 3 of the 16 were. Over the same 4,800 intervals between
frames on the CPU thread (`-pace-from 59700`), from the lowest of the three
rounds to the highest:

| | 0.12's logic | The change |
|---|---|---|
| Median interval, ms | 14.70 to 14.81 | 11.84 to 12.00 |
| 95th percentile, ms | 18.93 to 19.09 | 15.18 to 15.45 |
| 99th percentile, ms | 20.30 to 20.42 | 16.20 to 16.52 |
| 99.9th percentile, ms | 22.39 to 23.32 | 17.97 to 18.39 |
| 1% low, frames a second (48 intervals) | 46.20 to 47.13 | 58.36 to 58.70 |
| 0.1% low, frames a second (5 intervals) | 40.97 to 43.16 | 52.19 to 53.97 |
| Longest interval, ms | 24.21 to 26.27 | 18.77 to 22.35 |

The other session's one pair had the change's longest interval at 34.48 ms,
and its 0.1% low close to 0.12's: none of the three rounds repeated that.

The rest of each run, from the same pace files:

| Frames | 0.12's logic, seconds | The change, seconds | Means |
|---|---|---|---:|
| 300 to 54,000, compiled | 173.12 to 174.21 | 171.46 to 171.99 | 0.99 times |
| of them 29,400 to 36,000 | 26.19 to 26.24 | 25.63 to 25.71 | 0.98 times |
| 54,000 to 59,700, the first visit's beginning | 49.88 to 50.41 | 41.13 to 41.52 | 0.82 times |

**The four timed games against stock PCSX2,** as a release times them
(`scripts\windows\time-games.ps1`, ten rounds in turns, the mark `T93` in
`build\measure\results.txt`): the four copies of `build\measure\kit75\games`
whose captures and counts 0.12's release made anew, with the runtime of the
Windows tree a release is made from, built with the change and the other
session's profile, against stock PCSX2 v2.9.198 built as its releases are,
with its VU thread on.

| Game | Stock PCSX2, s | Compiled, s | Ratio | 0.12's timing | The session at every fingerprint |
|---|---:|---:|---:|---:|---|
| Jak and Daxter | 33.72 | 30.60 | 0.91 | 0.91 | in 20 of 20 runs |
| Gran Turismo 3 | 18.25 | 17.73 | 0.97 | 0.99 | in 20 of 20 runs |
| Agent Under Fire | 26.53 | 20.17 | 0.76 | 0.77 | in none: every run, stock and compiled, parts from it at frame 1,900, as its runs with the VU thread on do |
| Killzone | 33.02 | 30.79 | 0.93 | 0.94 | in 20 of 20 runs |

Stock PCSX2's times were 4 to 8% shorter than in 0.12's timing (35.27, 19.72,
28.44 and 35.70 s), the compiled games' 5 to 10% (32.15, 19.60, 22.00 and
33.68 s): only the ratios of the two timings are compared.

Then the Windows tree a release is made from was built again with main's
profile (`build\pgo\runtime-windows.profdata`, 0.12's). It drops the counts of
the six functions of `runtime/ee_provider.cpp` and the four of
`host/main.cpp` that the change touched, until the next release counts the
profile again.

### After the commit (2026-12-18)

At the maintainer's answers (ADR 0093): `main` pushed with the commit, and the
website with it; no release for now ("Not yet"), so their game folders keep
0.12; the copies the checks ran on deleted: the two games' copies in
`build\measure\t93\jaks` (1.6 GB), the runtime copied for them (`t93\host`,
102 MB) and the runs' outputs in `build\windows-clang\ps2n\tests\game\t93`
(263 MB). The scripts and logs of `build\measure\t93` are kept, and the other
session's `build\measure\play93` until the next release.

## First visits smoother, compiled play lighter, in five games (ADR 0094)

The maintainer sent this session a request of their own (ADR 0094, quoted there
whole): fewer long frames on a first visit and less processor time in compiled
play, in Ratchet & Clank 2, Jak II, Jak 3, Gran Turismo 3 and Killzone, each held
to its own starting point; ten scenes, a baseline, profiles, one change at a time,
checks, and paired rounds. Everything below ran on copies in `build\measure\g94`
(its scripts: `setup94.ps1` makes the copies and the baseline's runtime,
`runs94.ps1` runs scenes in turns and writes `results94.txt`, `build94.ps1`
builds a runtime of the working tree as a release's, `analyze94.ps1` pairs the
rounds; its notes: `notes94.md`).

### The scenes and the starting point (2026-12-18)

The starting point is `9f6d6eb`, the working tree clean: its runtime built in
the tree a release is made from, with link-time optimization and the profile
of play counted on that code (`build\measure\play93\play.profdata`, the seven
training runs of `build\pgo\training.txt`; one function's counts out of date,
`GSTextureCache::Move`, as in every build since ADR 0091), kept as
`g94\runtimes\base`. Each scene is a recording run again from boot without a
window, Vulkan at 1x, uncapped, the VU thread on as the games are played, the
CPU thread's frame times kept from the scene's first frame (`-Pace`,
`-PaceFrom`), and each thread's processor time at the scene's two ends
(`-Marks`):

| Game | Recording, frames | First visit: the folder as it was before | Compiled |
|---|---|---|---|
| Ratchet & Clank 2 | `20261217-111918`, 59,700 to 64,500 | the whole session's modules, then at frame 54,000 the opening's and the first compile at the menu's (`play93\warm`, `play93\first`) | the whole session's modules throughout |
| Jak II | `20261214-224855`, 19,500 to 22,500 (50 Hz) | its opening alone, its folder before that session (`games\jak2-before`) | their folder's modules (`games\jak2`) |
| Jak 3 | `20261214-214206`, 90,000 to 102,000 | its opening, the eight sessions before and the compiles at the menu before that session's of 21:43 (`games\jak3-before`) | their folder's (`games\jak3`) |
| Gran Turismo 3 | `20261215-093955`, 9,600 to 14,400 | a new player's: a folder made by 0.12's wizard from the disc, its opening played and compiled (`PS2Native\games\Gran Turismo 3 - A-Spec`) | their folder's (`games\gt3`) |
| Killzone | `20261117-221825`, 6,700 to 9,300 | a new player's, made the same way | their folder's (`games\killzone`) |

Neither Gran Turismo 3 recording the request names has a first visit (the
first's scene interpreted 1.2% of the EE's cycles, the second's none, and the
folder predates the wizard's opening), nor do Killzone's sessions, runs of its
controller script: their first visits are a new player's. Gran Turismo 3's
scene is a timed lap from end to end (the pictures at 9,600, 10,800, 12,000 and
13,200: 150 to 200 km/h). Its other recording's frames 90,300 to 91,500 were run
too, and its frames 15,050 to 91,500, license tests, profiled as "a longer
racing segment".

**The baseline** (`logs\v1-*`, one run of each scene, 2026-12-18 evening; the
scene's seconds, each thread's processor time over it, the slowest 1% of the CPU
thread's intervals as frames a second and how many intervals that is, the
longest interval):

| Scene | Scene s | CPU s | VU s | GS s | 1% low (intervals) | Longest ms | Interpreted in the scene |
|---|---:|---:|---:|---:|---|---:|---|
| Ratchet & Clank 2, first visit | 61.79 | 59.97 | 8.79 | 14.28 | 55.3 (48) | 20.3 | EE 68.3%, VU 1.6% |
| Ratchet & Clank 2, compiled | 20.65 | 20.10 | 7.74 | 13.49 | 155.3 (48) | 7.2 | none |
| Jak II, first visit | 12.55 | 11.65 | 4.51 | 9.80 | 147.2 (30) | 7.8 | EE 1.3%, IOP 3.9% |
| Jak II, compiled | 11.94 | 10.82 | 4.44 | 9.79 | 144.4 (30) | 8.9 | none |
| Jak 3, first visit | 87.23 | 79.40 | 37.99 | 79.58 | 72.0 (120) | 20.5 | EE 20.7% |
| Jak 3, compiled | 82.14 | 62.34 | 37.42 | 79.71 | 72.1 (120) | 17.9 | none |
| Gran Turismo 3, first visit | 14.93 | 12.56 | 7.53 | 10.10 | 176.7 (48) | 6.6 | EE 0.08%, VU 0.8% |
| Gran Turismo 3, compiled | 13.94 | 11.50 | 7.24 | 9.96 | 182.3 (48) | 6.7 | none |
| Killzone, first visit | 30.50 | 16.66 | 29.86 | 11.34 | 37.8 (26) | 33.6 | VU 93.7%, IOP 0.3% |
| Killzone, compiled | 15.75 | 15.32 | 9.58 | 8.45 | 102.2 (26) | 15.0 | none |

Every run was the session at every fingerprint compared, and every run of a
scene had the same EE cycles; Jak 3's held to its recording through frame
102,000, past the 60,000 frames earlier checks stopped at. No stretch of 300
frames was under 99% of the console's pace in any scene: uncapped, this
computer runs every stretch faster than the console, so a first visit's long
frames show only in the slowest intervals. The thread that sets the pace is the
CPU thread but in Jak 3 (the GS thread's 79.6 s of 82 to 87 s, first visit and
compiled alike) and in Killzone's first visit (the VU thread's 29.9 s of 30.5 s,
VU1's micro code interpreted). Gran Turismo 3's new player meets almost nothing
new in the scene once the opening is compiled (0.08% of the EE's cycles): its
first visit is close to unavailable, and is reported as it is.

### Where the time went (2026-12-18 and 19)

The CPU thread sampled from each scene's first frame (`-TimeProfile
-ProfileFrom`; `logs\p1-*-profile.txt`, `p21` for Ratchet & Clank 2's first visit
with the runtime's own symbols), the copies of Jak II, Jak 3, Gran Turismo 3 and
Killzone compiled again with line tables (`games\*-lt`; Ratchet & Clank 2's copy
could not be, its folder having no toolchain). Shares of the CPU thread's
samples:

- **Ratchet & Clank 2, first visit:** `OtherStep`, the interpreter's step for
  what is not a plain instruction, 17.8%, nearly all of it a block's last
  branch with its delay slot (`RunRecBranch`); the dispatcher
  (`ProviderExecute`) 10.5%; `RunRecBlock` 9.1%; VU0's provider 4.5%;
  `blockAsk` 2.4%; `InterpretAtLabel` 1.6%. The level's code lies over the
  compiled executable's: block after block, the dispatcher entered a compiled
  function whose label only handed the block back to the interpreter.
- **Ratchet & Clank 2, compiled:** VU0's provider 11.9%: of its 2.0 G runs 1.3 G
  were a wait passed at once, whose share is mostly saving and restoring
  registers around the run (1.5%), the status flags (1.8%), the division of the
  turn (0.6%) and the test that the program stays (1.0%); the compiled micro
  code 10.9%; `cop2Instruction` 3.3%; the event test 8.9% (the VU thread's wake
  1.4%); the mixer 7.9%. The transfers compiled code handed to the runtime with
  VU0 running: 1.98 G over the run.
- **Jak II, compiled:** `askAbout` 2.2% (the four-word compares 1.24%, most of it
  at the compare that waits for the loads of the guest's memory; the last words
  one at a time 0.35%; the record 0.29%); the event test 8.1%; VU0 3.7% (no
  waits passed at once); the dispatcher 1.2%; the mixer 9.8%; waiting at the
  vsync 10.2%.
- **Jak 3:** first visit, `OtherStep` 6.5%, `ProviderExecute` 3.2%,
  `RunRecBlock` 2.2%; compiled, waiting for the GS thread 24.6%, the runtime
  8.3%, `askAbout`'s one-word tail 0.30%.
- **Gran Turismo 3,** the scene and frames 15,050 to 91,500 of the other
  recording (76,450 frames of license tests): the event test 10.9 to 12.7%, of
  it the VU thread's wake 2.2 to 2.7%; the mixer 10.8 to 11.6%; the IOP 10.6 to
  11.4% (its compiled code 8.7 to 9.5%, its provider 1.9 to 2.0%); waiting 24 to
  25%.
- **Killzone, compiled:** the game's code 57% (its block starts 6.7% and ends
  3.7% of the run, loads 14.2%, the FPU 8.3%); the event test 6.4%; the IOP
  12.4%; VU0 2.6%. With VU1 on the CPU thread (`pv1`): the scene 25.15 s
  against 15.75 s; the game's code 37.5%, VU1's compiled micro code 24.6% (2.87
  M runs, 715 M blocks), finding VU1's program at a start or a jump
  (`SearchProg`, `JumpTo`) 5.4%, the event test 4.3%, `mVU_XGKICK_` 4.1%.
- **Killzone, first visit,** VU1 on the CPU thread (`pv1`, 45.9 s): the runtime
  64%, the VU interpreter's blocks 12.5%. Counted step by step
  (`logs\pc1-kz-first-vu-steps.txt`): of the run's 22.8 G interpreted VU1
  steps, 34.3 a block, `ViAddK` then `LoadQ` 827 M times and `EaH` then
  `ViAddK` 909 M: the three together at most 3.6%.

The event test and the mixer are PCSX2's code (`_cpuEventTest_Shared`,
inlined into the runtime's `eventTest`; `spu2Mix`).

### What was tried (2026-12-18 and 19)

The candidates were made in one build (`runtimes\cand`), each switched off by
an environment variable (`PS2N_TRIAL_OFF`, read once), so that the first
screening compared a candidate with the same binary without it, profile and
all; the switches were taken out of the code before the checks.

- **C1, the dispatcher carries out a block a compiled label would only hand to
  the interpreter** (`runtime/ee_provider.cpp`: `s_cache_interprets`,
  `InterpretedAtEntry`, `ProviderExecute`). ADR 0093 keeps the answer to
  interpret with the block (`Block::told`), and the label then goes straight to
  `RunRecBlock`; but the dispatcher still entered the function to reach the
  label, and the function returned to the dispatcher after the block. Now
  `InterpretAtLabel` marks the dispatcher's table where it ran a block, and the
  dispatcher, at such a place, carries the block out itself when what the block
  was told still holds (the same image, the function body, the images in use),
  counted as the label counts it (the label's count of blocks carried out
  instead, `blocks_interpreted_at_labels`), the block it goes on to remembered as
  after the interpreter's own. Anything else enters the function as before.
- **C2, a branch that ends a block, carried out by a function made for its
  instruction** (`BranchStep<op>`, `BranchEnd`, `BranchFnOf`, `MakeForm`). The
  general step (`OtherStep`) went through `RunRecBranch`'s switch on the
  instruction, then the delay slot's general step (`RunRecStep`). Now the
  branch's own function counts the time through the branch, writes the link
  first, reads the condition, and goes on to the delay slot's own step's
  function, whatever it is (a plain one, a transfer's, `OtherStep`); a likely
  branch not taken passes over its delay slot, uncounted, as
  `RunRecBranch` does. `BranchEnd` follows the delay slot: the PC the branch
  decided, the idle loop where PCSX2's recompiler takes one (a branch to the
  block's own start with its target in the instruction, `kIdleLoop`,
  `WaitLoop` on), else the block's end with its event test. Only a branch that
  is the block's last step, or the last but its delay slot, is made so.
- **C2b, a step that only takes its time** (`CostOnlyStep`: the word 0, `NOP`,
  in a delay slot or not, and a `DI` outside one, whose effect a later step
  carries out) goes on to the next step without the general step's tests, its
  eighths counted where the next step counts them.
- **C3, VU1's address, register advance and vector load in one step** of the VU
  interpreter (`EaH`, `ViAddK`, `LoadQ`; its diff kept as
  `g94\c3-lqi-triple.diff`).
- **C5a, VU0's runs kept out of line** (`Runner::Run` not inlined into
  `Provider::Execute`, `runtime/vu_interp.cpp`).
- **C4, `askAbout`'s words compared as the first four and the last four,** for
  blocks of five to eight words: weighed on the profiles, not built.

The screening (`logs\s1-*`, `s2-*`, two rounds; `runtimes\cand` built with
play93's profile, in which `ProviderExecute` and `InterpretAtLabel` lost their
counts, both sides alike):

| Scene | All on | C1 off | C2 off | All off |
|---|---|---|---|---|
| Ratchet & Clank 2, first visit, s | 53.64, 53.55 | 58.61 | 58.19 | 63.69, 63.55 |
| Its 1% low, fps | 62.84, 63.05 | 58.06 | 58.49 | 53.33, 53.67 |
| Killzone, first visit, s | 30.82, 31.41 | | | 30.70, 30.83 |
| Its VU thread, s | 29.96, 30.38 | | | 29.84, 29.94 |
| Jak II, first visit, s | 12.53, 12.55 | | | 12.57, 12.59 |

C1 and C2 each took about 8% off Ratchet & Clank 2's first visit, together
15.8%. C3 gained nothing in Killzone's first visit, where only it could act (the
scene's EE code is compiled): the VU thread took as long or longer. At most
3.6% of the steps were its three, and it was dropped.

**C5a** was timed as its own runtime against the same code without it
(`runtimes\c12` and `c125`, both with play93's profile; `logs\r1-*`, `r2-*`):
Ratchet & Clank 2 compiled, the CPU thread 19.08 and 19.07 s without it, 19.81
and 19.64 s with it (3.4% more over two rounds); Jak II compiled 9.96 s and 10.37
s (4.2% more, one round). Keeping `Runner::Run` out of line changed
`Provider::Execute`'s shape, which lost its counts of the profile with it (clang
inlines before it counts); and the slowdown in Jak II is larger than VU0's whole
share there. Its best case was the 1.5% of saving and restoring registers in
Ratchet & Clank 2's compiled scene. Dropped, without a profile of its own: not
resolved.

**C4** was not built. Its count copies (`g94\games\jak2-count`, `jak3-count`)
could not compile their trial counter: a folder's own compile links its modules
without a C library (`/NODEFAULTLIB`). The profiles bound it anyway: the one-word
tail it would remove is 0.35% of Jak II's compiled scene and 0.30% of Jak 3's,
under what three paired rounds resolve, whatever share the blocks of five to
eight words have; the four-word compares cost more, but most of that is the wait
for the guest's memory, which a first-and-last compare reads too.

**Not tried:** chaining the blocks C1 carries out to one another (with C1 and
C2, Ratchet & Clank 2's run to the visit's end entered the dispatcher 864 million
times, the dispatcher 13.4% of the visit's samples; at most 2 to 3% to gain);
PCSX2's event test and mixer (PCSX2's code: a patch, at the maintainer's word,
ADR 0050; ADR 0078 measured the cheap changes there); finding VU1's program
(5.4% with VU1 on the CPU thread; it tells programs apart as PCSX2's microVU
does); Killzone's first visit, which is VU1's micro code interpreted until a
compile after the session; and Killzone's idle loop, left as it is.

### The checks (2026-12-19)

- **Two programs of their own** in `tests/programs`, with what PCSX2's
  recompiler and its interpreter make of them (there is no console
  recording): `branches`, the branches and jumps the console-recorded tests
  leave out, taken and not, their delay slots carried out or passed over, and
  a loop of them with an `EI` in each round, so that the event tests fall
  where the cycles counted for the slots passed over put them; `entries`, a
  function whose words change after it was compiled, called 20,000 times and
  entered from the dispatcher at each label (80,003 blocks carried out at
  labels in the compiled kind). 42 tests each in a development tree, 43 in a
  release's. In their first run `branches` failed in its four kinds alike: it
  printed no space where the expected file had one, every letter as
  expected; the program was corrected.
- **The focused tests** (`batch-t.ps1`): the two, `selfmod`, `revisit`,
  `overlay`, `samestart`, `levels`, `vuwait` and `countcarry` in every kind,
  the interpreters' kinds, the console-recorded branch tests (the EE's, its
  FPU's, VU's lower instructions') and the VU self-tests: 504, every one
  passed.
- **Every test,** the trees built again (`batch-s2.ps1`): Windows, 1,695 in the
  development tree (882 s) and 1,775 in the module tree (861 s); Linux inside
  WSL 2 (Ubuntu 22.04), the working tree synced, 1,695 and 1,774 (508 s and
  537 s); the tools tree's four unit tests beside each. Every one passed, none
  skipped, none not run.
- **The scenes in a deterministic configuration** (`batch-f.ps1`, its gate;
  `runs94.ps1 -Gate`): VU1 on the CPU thread, `game.ps1 -Trace NUL` (the run
  ends with a fingerprint of the registers at every event test), the picture
  and the sound every 300 frames or more, the EE's cycles. The starting
  point's runtime and the new one ran the same in all seven runs where the
  changes act or could, every picture and sound with them:

  | Scene | Event tests | Fingerprint of the run | Pictures and sounds |
  |---|---|---|---|
  | Killzone, first visit and compiled | 91,565,734 | `5F90D1A482F2F254` | 31 each |
  | Gran Turismo 3, first visit | 87,842,706 | `0FE568AD91C196A9` | 48 each |
  | Jak II, first visit and compiled | 187,118,807 | `6D9B45F42B24A21E` | 38 each |
  | Jak 3, first visit | 269,779,293 | `072B9E8DEA2C7FC9` | 57 each |
  | Ratchet & Clank 2, first visit | 811,065,607 | `3953061C3686FBB0` | 54 each |

  A scene's first visit and its compiled play are the same run, so the
  fingerprints are the same: the modules change where code runs, not what it
  does.
- **Against the reference interpreter** (`batch-ref.ps1`): the new runtime
  with `-interpreters reference-ee`, in which none of the three changes acts,
  against itself as built: Jak II's and Ratchet & Clank 2's first visits the
  same at every event test, picture and sound. With the trace, Ratchet's
  first visit took 170.0 s so, 141.3 s with the starting point's runtime and
  133.5 s with the new one.
- **With the VU thread on, as the games are played** (batch-f, its looks;
  `runs94.ps1 -Look`): all ten scenes, both runtimes, each run the session
  at every fingerprint, the same EE cycles, the same pictures and sounds (31
  to 57 of each). Taking the pictures holds frames up: these runs are not
  timed.
- **The upgrade path** (`batch-u.ps1`): a PS2Native folder made from the
  module tree, and a whole copy of their Jak II folder as 0.12 left it,
  brought up to date by `update-games.ps1`'s parts saves, update, remake,
  check and again. The wizard: "Made with another build of PS2Native 0.12.
  Brought up to date (PS2Native 0.12), what its game is made with as it
  was." The compile before play: "nothing new: the modules have all the
  sessions met", the four modules kept. 900 frames of `20261216-133504`: the
  session at 18 of 18 fingerprints. Asked again: "Up to date." The 24 files of
  its sessions and memory cards, hashed before and after: every one the same.
  `work\count-again.txt` (0.12's, as its update left it) there before and
  after: the profile of play is counted again after the next session of 3
  minutes, which needs a window, and was not played here.

### Timed (2026-12-19)

Alone on the computer, after the checks (`batch-f.ps1`'s rounds, which
`batch-tf.ps1` started after the focused tests, its log `batch-tf.log`; then
`batch-more.ps1`; Gran Turismo 3's own scene `batch-g3.ps1` and
`batch-g3w.ps1`). Each scene's session from boot, the same modules on both
sides, uncapped, Vulkan at 1x, the VU thread on; the starting point's
runtime (`runtimes\base`, 16,032,256 bytes, play93's profile) and the new one
(`runtimes\final`, 18,687,488 bytes, its own profile, `final.profdata`) in
turns: three rounds (tag `t`, the starting point's first in rounds 1 and 3),
and three more, the new one first in rounds 1 and 3 (tag `w`), for every
scene but Ratchet & Clank 2's first visit, which three settled. Paired
changes (new over starting point, less one), their mean and its standard
error as `time-turns.ps1` has them, and how far apart one runtime's own runs
were in each measure, its largest over its smallest, the larger of the two
(`table94.ps1 -Tag t,w`, `table.md`; `analyze94.ps1 -Tag t,w`,
`analysis.txt`). Inconclusive, as the request has it ("within two standard
errors of zero or comparable to baseline variation"): within two standard
errors of none, or no larger than that spread.

| Scene | Rounds | Scene, s | CPU thread, s | 1% low, frames a second | Every run |
|---|---|---|---|---|---|
| Ratchet & Clank 2, first visit | 3 | 57.62 → 50.29, −12.72% ± 0.35 (36.2 SE, runs 1.2% apart) | 56.84 → 49.51, −12.91% ± 0.21 (60.9 SE, runs 0.7% apart) | 58.1 → 65.7, +13.01% ± 0.22 (59.5 SE, runs 2.3% apart) | the session; EE cycles the same (6 runs) |
| Ratchet & Clank 2, compiled | 6 | 19.44 → 19.47, +0.19% ± 0.32 (within 2 SE: inconclusive) | 19.11 → 19.11, −0.00% ± 0.17 (within 2 SE: inconclusive) | 157.2 → 156.3, −0.57% ± 1.40 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Jak II, first visit | 6 | 11.71 → 11.62, −0.69% ± 0.22 (3.1 SE, runs 1.8% apart: inconclusive) | 10.70 → 10.64, −0.64% ± 0.15 (4.1 SE, runs 1.5% apart: inconclusive) | 143.4 → 143.5, +0.13% ± 1.27 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Jak II, compiled | 6 | 11.17 → 11.16, −0.09% ± 0.46 (within 2 SE: inconclusive) | 9.85 → 9.84, −0.01% ± 0.19 (within 2 SE: inconclusive) | 142.0 → 142.7, +0.46% ± 0.53 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Jak 3, first visit | 6 | 84.03 → 83.26, −0.92% ± 0.17 (5.2 SE, runs 1.2% apart: inconclusive) | 76.20 → 73.19, −3.95% ± 0.21 (19.2 SE, runs 1.1% apart) | 73.5 → 73.0, −0.69% ± 0.28 (2.5 SE, runs 1.2% apart: inconclusive) | the session; EE cycles the same (12 runs) |
| Jak 3, compiled | 6 | 80.42 → 80.54, +0.14% ± 0.20 (within 2 SE: inconclusive) | 59.55 → 59.66, +0.18% ± 0.07 (2.7 SE, runs 1.4% apart: inconclusive) | 72.8 → 72.7, −0.17% ± 0.46 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Gran Turismo 3, first visit | 6 | 14.94 → 14.91, −0.17% ± 0.26 (within 2 SE: inconclusive) | 11.73 → 11.72, −0.04% ± 0.21 (within 2 SE: inconclusive) | 160.7 → 161.1, +0.22% ± 1.05 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Gran Turismo 3, compiled | 6 | 13.87 → 13.84, −0.16% ± 0.20 (within 2 SE: inconclusive) | 10.71 → 10.70, −0.05% ± 0.22 (within 2 SE: inconclusive) | 169.3 → 169.3, +0.05% ± 1.38 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Gran Turismo 3, its own scene, compiled | 6 | 7.65 → 7.64, −0.05% ± 0.39 (within 2 SE: inconclusive) | 3.72 → 3.71, −0.10% ± 0.26 (within 2 SE: inconclusive) | 98.7 → 100.0, +1.64% ± 1.29 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Killzone, first visit | 6 | 30.11 → 30.17, +0.18% ± 0.38 (within 2 SE: inconclusive) | 15.74 → 15.68, −0.38% ± 0.27 (within 2 SE: inconclusive) | 38.2 → 37.9, −0.85% ± 0.61 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |
| Killzone, compiled | 6 | 14.81 → 14.72, −0.59% ± 0.51 (within 2 SE: inconclusive) | 14.46 → 14.38, −0.59% ± 0.41 (within 2 SE: inconclusive) | 103.9 → 103.3, −0.62% ± 1.13 (within 2 SE: inconclusive) | the session; EE cycles the same (12 runs) |

- Ratchet & Clank 2's first visit, the request's slow frames (the stretches
  ending at 63,600 and 63,900): with the starting point's runtime 69.7 to
  70.5 and 68.2 to 68.7 frames a second, with the new one 78.8 to 79.9 and
  77.2 to 78.3; the EE interpreted 82.0% and 84.7% of its cycles there with
  both. Its 99th percentile 11.3% shorter (26.2 standard errors).
- Jak 3's first visit: the 99th percentile 1.11% longer (3.2 standard
  errors; its runs up to 1.08% apart), the GS thread +0.59% (3.6; 1.01%).
  Its 1% low round by round: −0.25, −1.43, −1.61% (tag t), −0.02, −0.16,
  −0.67% (tag w). Its stretches under 135 frames a second (with the starting
  point's runtime): −0.45, −0.82, −1.01, −0.02, −0.31, −1.39%; those over
  148: +2.52, +2.43, +1.57, +2.14, +2.64, +1.73%. The GS thread's processor
  time in the gates, VU1 on the CPU thread: 82.993 and 82.996 s.
- Jak 3 compiled, the CPU thread round by round: +0.35, +0.34, −0.01, −0.01,
  +0.17, +0.28%. Its run enters the dispatcher 69,939,808 times; Ratchet &
  Clank 2's compiled run 283,421,629 times, Gran Turismo 3's 53,047,066,
  Jak II's 26,008,969, Killzone's 5,320,358.
- Past two standard errors in the measures the table leaves out, and within
  their runs' spread: Killzone's first visit's 99th percentile +1.59% (2.2;
  3.80%), Jak II's compiled GS thread +0.41% (2.2; 1.93%).
- Gran Turismo 3's own scene, 1,200 frames: 8.13 to 8.28 s in the morning's
  rounds, 7.06 to 7.15 s in the afternoon's, with either runtime; each
  thread busy for 42 to 54% of it.
- No stretch of 300 frames under 99% of the console's pace in any run.

### Jak 3's dip (2026-12-19)

The recording `20261214-101252` falls under the console's pace at frames
789,601 to 790,500 (45.3, 42.6 and 39.4 frames a second in its three
stretches of 300, the CPU thread's longest interval 34.5, 31.7 and 47.4 ms,
the GS thread's 45.1, 50.7 and 85.8 ms; the EE interpreted under 0.01% of
its cycles). `batch-dip.ps1` replayed the session to frame 790,500 with the
starting point's runtime, Vulkan at 3x as the window had it, the VU thread
on, uncapped, without a window: 3,228 s, the session at every one of the
15,810 fingerprints up to there.

- The three stretches: 176.7, 169.1 and 181.7 frames a second; the CPU
  thread's longest interval 6.9, 7.3 and 7.8 ms, the GS thread's 11.2, 10.5
  and 10.7. The stretches before them, from 787,200: 173 to 218.
- Processor time between the marks, per frame: from 786,000 to 787,800 the
  CPU thread 4.05 ms, the GS thread 3.99; from 787,800 to 789,600 4.47 and
  4.66; in the three stretches 5.54, 5.73 and 5.15, and 3.73, 3.34 and 3.59,
  of 5.66, 5.91 and 5.51 ms of wall-clock time: the CPU thread sets the
  uncapped pace there, at a third of the console's frame.
- The profile of those 900 frames (3,390 samples): the game's compiled code
  50.2%, the IOP's 11.1%, the runtime 19.1% (`blockAsk` 5.4%,
  `blocks::EnterManual` 3.6%, the event test 2.7%, the dispatcher 1.8%),
  PCSX2's core 11.6%, the system 6.9%, of it the wait at the vsync 0.9%.
- Elsewhere the replay's long frames fall where the recording's do: at
  258,600, 259,800 and 260,400 the CPU thread's longest interval is 33 ms
  where the recording's is 111 to 113.

Not repeated, the dip is not put down to the runtime. In the recording the
GS thread's longest intervals exceed the CPU thread's; what made them long
is not known, and drawing into a window, which the recording did and the
replay does not, was not tried.

### What is left (2026-12-19)

- **The request's two goals, met only in part.** Smoother first visits,
  settled in one game: Ratchet & Clank 2's, 12.7% shorter, its slowest 1%
  of frames 13% faster. Jak 3's first visit took 4.0% less of the CPU
  thread's time, settled, and was no smoother: 0.9% shorter, its slowest
  frames 0.7% slower, both inconclusive, as is Jak II's first visit, 0.7%
  shorter. Less processor time in compiled play: in none of the five.
- **The slow scenes that remain,** by their slowest 1% of the CPU thread's
  intervals, uncapped, without a window: Killzone's first visit 37.9 frames
  a second (VU1's micro code interpreted on the VU thread, busy for 29.9 s of
  the 30.5); Ratchet & Clank 2's first visit 65.7 (the EE's interpreter
  carrying out 82 to 85% of its cycles in the request's slow frames); Jak 3
  73.0 and 72.7 (the GS thread busy for 94 and 98% of the scene).
- **Where compiled play spends its time,** the leads for a next step:
  VU0's provider in Ratchet & Clank 2 (12% of the CPU thread); the
  bookkeeping of the blocks of the code Jak 3 loads (`blockAsk` and
  `blocks::EnterManual`, 9% in the dip's frames); PCSX2's event test and its
  mixer, PCSX2's code; the IOP's compiled code in Gran Turismo 3 and
  Killzone.
- **Not looked at:** the game in a window at the console's pace, which any
  claim of a stutter a player sees needs; at the maintainer's "4. Ok" it
  was to follow, and at their "b" it was made at the console's pace without
  a window (below).
- **The copies** in `build\measure\g94` (14.1 GB: the games' copies, the
  runtimes, the profiles, the logs; 112 MB more of the runs' outputs in
  `build\windows-clang\ps2n\tests\game\g94`) are kept until the maintainer
  says.

### The maintainer's answers (2026-12-19)

Six questions, each with a recommendation (ADR 0094 has them as asked):
commit, push, a release 0.13 with ADR 0093 and 0094, a check in a window,
Jak 3's slowest frames accepted or looked into, the copies. Their answer:
"1. Yes 2. Yes 3. Not yet 4. Ok 5. Accept them". Committed and pushed, the
website and the README with the new test counts; no release, so nothing in
their folders; the check in a window to follow; Jak 3's slowest frames taken
as they are; the copies, the sixth question unanswered, all kept. The tree a
release is made from was built again with main's profile before the commit
(`batch-restore.ps1`: 81 s, `ps2n-host.exe` 16,046,080 bytes; 16 functions
without their counts, those ADR 0093 and this change touched).

### The check at the console's pace (2026-12-19)

The check in a window could not be made as offered: the host refuses a
session run again with `-window`, and a window switches on the game's
patches for the frame rate and the wide screen and the real clock. Of three
ways put to the maintainer (a host mode that runs a session again in a
window, about half a day; the same run without a window, held to the
console's pace, about two hours; no check), they chose the second: "b".

The host has two new options for it: `-console-pace-from <n>`, a run
without a window held to the console's pace from frame n on by PCSX2's frame
limiter, and `-pace-intervals <file>`, every interval `-pace` measured with
the frame it ends at (`game.ps1 -ConsolePaceFrom`, `-PaceIntervals`;
`game.sh` too). An interval is measured where the frame has gone to the GS
thread, after the limiter's wait: at the console's pace each is one console
frame, 16.683 ms here, and one over it by more than half a millisecond is a
frame handed on late.

Ratchet & Clank 2's first visit, frames 59,701 to 64,500, drawn with Vulkan
at three times the console's resolution, the VU thread on, three rounds in
turns with both runtimes built again with the options, each on its own
profile (`build\measure\g94\batch-cp.ps1`, `table-cp.ps1`,
`results-cp.txt`):

| Measure | Starting point, rounds 1, 2, 3 | ADR 0094's | Change |
|---|---|---|---|
| Frames handed on late, of 4,799 | 27, 25, 33 | 12, 12, 19 | −50.0% ± 3.9 (12.7 SE, runs 58% apart: inconclusive) |
| Late by more than 1 ms | 18, 15, 23 | 7, 7, 9 | |
| Late by more than 4 ms | 3, 2, 4 | 2, 1, 5 | |
| Late by more than half a frame | 1, 0, 0 | 2, 1, 1 | |
| Late by more than a whole frame | 0, 0, 0 | 0, 0, 0 | |
| How late they were, ms in all | 53.5, 43.4, 65.7 | 32.9, 24.7, 48.8 | −35.8% ± 5.2 (6.9 SE, runs 98% apart: inconclusive) |
| The longest interval, ms | 27.4, 23.4, 22.9 | 27.5, 29.6, 30.5 | +20.0% ± 10.1 (within 2 SE: inconclusive) |
| 1% low, frames a second | 55.7, 56.4, 55.0 | 56.9, 57.5, 56.0 | +1.97% ± 0.17 (11.8 SE, runs 2.8% apart: inconclusive) |
| The CPU thread's processor time, s | 63.32, 63.00, 62.93 | 56.19, 56.30, 56.28 | −10.82% ± 0.22 (48.5 SE, runs 0.6% apart) |

Both runtimes kept the console's pace: every stretch of 300 frames at 59.94
frames a second, the scene's 4,799 intervals within 0.3 ms of the
console's 80.06 s; every run was the session at every fingerprint compared.
With ADR 0094's runtime fewer frames came a little late, about as many by
more than 4 ms, and one or two by more than half a frame in each run
against one in one run: one of them near frame 59,745 in every round (22.7
to 29.6 ms), never with the starting point's, though uncapped that
stretch's longest frame was the shorter with ADR 0094's. Its cause was not
found. By the request's rule the counts are inconclusive; the CPU thread's
10.8% less processor time over the scene, which counts the limiter's
spinning, is settled. The GS thread's longest frames as PCSX2 shows them,
33 to 52 ms, fall where the game itself drew fewer new pictures, alike with
both: PCSX2 counts only new pictures there. Each run compiled the scene's
shaders as it met them, with both alike; the maintainer's folder has them
already. The tree a release is made from was built again with main's
profile after the runs (`batch-restore.ps1`). A seventh run, after a last
change to the pace file's first line, with that tree's runtime (ADR 0094's
code on main's profile): 4 frames late, by 0.7 to 2.2 ms, its longest
interval 18.9 ms, none late near frame 59,745; one run, not one of the
comparison's, and what a runtime's profile does to its late frames was not
looked into. Every test passed on both systems with the options (1,695 in
each development tree, 1,775 and 1,774 in a release's), none skipped.

The maintainer's answer to the four questions that followed (ADR 0094 has
them): "1. Yes 2. Yes 3. Leave it 4. Yes". The options and these records
committed and pushed; the frame late near 59,745 left as it is, its cause
not looked into; C4's two count copies (`build\measure\g94\games\jak2-count`,
`jak3-count`) deleted, 2.3 GB given back, and the rest of
`build\measure\g94` (12.7 GB) kept until the next release.

## Less processor time for VU1's interpreter in Killzone's first fight (ADR 0095)

The maintainer sent this session a request of their own (ADR 0095, quoted
there whole). It asks for less processor time spent interpreting VU1 in
Killzone's opening fight on a first visit, even where the game keeps 50 frames
a second. It also asks that the delay at the level's first right turn, if it
comes at the console's pace too, be traced and addressed on its own, wherever
it starts. It sets out how: a baseline at both paces, a profile of the VU
thread, a first candidate, checks, and paired rounds, each runtime with a
profile of its own. Everything below ran on copies in `build\measure\k95`.
Its scripts:

- `setup95.ps1` makes the copies;
- `runs95.ps1` runs scenes in turns and writes `results95.txt` (uncapped)
  and `paced95.txt` (at the console's pace);
- `build95.ps1` builds a runtime of the working tree;
- `table95.ps1` pairs the rounds;
- `batch-*.ps1` are the batches.

Its notes are `notes95.md`.

### The scene and the starting point (2026-12-19)

The starting point is `d1ce2d0`, the working tree clean. The scene is
Killzone's session `20261117-221825` run again from boot to frame 9,300 and
timed over frames 6,700 to 9,300, with the session's own settings (the
widescreen and 50/60 FPS patches, the EE cycle rate 1) and VU1 on PCSX2's VU
thread, in two copies:

- `kz-first`: ADR 0094's new player's folder, made by 0.12's wizard from the
  disc with its opening, without its toolchain, captures and work;
- `kz-comp`: ADR 0094's copy of the maintainer's Killzone folder, the fight
  compiled.

`modules95.txt` holds their modules' SHA-256, checked after every batch.

Each run had a work folder of its own, made anew and deleted after it, so
every run started without PCSX2's shader cache; the graphics driver's cache,
outside it, was warm for all. Every run of either scene, on every side, had
the same EE cycles to frame 9,300, 54,847,762,075, and was the session at all
186 fingerprints.

The baseline (`batch-b.ps1`), uncapped, Vulkan at 1x:

| Run | Scene s | CPU s | VU s | GS s | 1% low | Longest ms (at) |
|---|---:|---:|---:|---:|---:|---|
| First visit, 1 | 29.36 | 15.88 | 28.99 | 10.89 | 39.2 | 32.09 (7,062) |
| First visit, 2 | 30.07 | 15.83 | 29.46 | 10.88 | 38.2 | 33.15 (7,062) |
| Compiled, 1 | 14.91 | 14.55 | 9.48 | 8.28 | 104.8 | 15.50 (7,076) |
| Compiled, 2 | 14.90 | 14.54 | 9.47 | 8.15 | 102.6 | 15.48 (7,076) |

At the console's pace (Vulkan at 3x, the limiter from frame 6,600, every
interval from 6,700 kept, an interval over 20.5 ms late), the first visit's
turn (frames 7,050 to 7,090) came late in each of three runs: every interval
was 20.0 ms until frame 7,080, frames 7,081 to 7,086 came 21.3 to 28.1 ms
each (six late intervals, 20.5 to 28.8 ms over 20), and 7,087 to 7,091 early
as the limiter caught up. Compiled, one interval of 0.8 ms in one run of
three. The first visit's other late intervals moved from run to run.

### Where the time went (2026-12-19)

The diagnostic runtimes (`batch-d.ps1`, none timed) were built from
`d1ce2d0` with main's profile:

- **`diag-prof`:** its profiler samples PCSX2's VU thread in the place of
  the CPU thread, and it writes every frame's interval with the three
  threads' processor time in it.
- **`diag-count`:** counts every step the VU interpreter carries out, from
  a frame on.
- **`batch-s.ps1`:** counts the program searches, the indirect jumps and
  the uploads into VU1's micro memory.

- **The VU thread over the scene** (20,127 samples): PS2Native's runtime
  84.7%, the system 9.7%, PCSX2's core 2.4%, compiled micro code 2.1%.
  - `InterpretBlock`, a block's entry and exit with the first steps put into
    it, 16.7%. Its hottest instruction is the profile's: `Setup`'s 16-byte
    load of the four status flag instances, which the steps store 4 bytes at
    a time just before (1.55%).
  - The memory steps: `Ea_StoreQ` 4.2%, `EaH_ViAddK` 4.1%, `Ea` 3.8%,
    `Ea_LoadQ` 2.8%. The upper instructions' functions about 17% among the
    25 most sampled.
  - `SearchProg` 2.6%, its comparison of micro memory 1.2%, and `JumpTo`
    1.7%.
  - The system's `ZwReleaseSemaphore` 7.1%. It returns to `MTVU.cpp`, the
    line after `semaXGkick.Post()`: the VU thread waking the GS thread,
    asleep in `MTGS.cpp`'s wait for VU1's packet (a user-space semaphore,
    which calls the system only where a thread sleeps on it).
- **The steps carried out from frame 6,700:** VU1 20.24 billion in 587.6
  million blocks. Upper instructions that write x, y and z and update no
  flag are the largest group, 8.31% (1.68 billion); those that write all
  four and update none 4.09%; x, y and z with flags 2.22%.
- **The turn:** at the console's pace, the VU thread used 19.4 to 20.0 ms of
  every 20 ms interval from frame 7,065 to 7,080, and 20.8 to 25.4 ms in
  7,081 to 7,086, the late ones; the CPU thread 6 to 9 ms and the GS thread
  5 to 13 ms of each. From 7,065 the VU thread never waits, and the frames
  come late once what it has still to do is more than the queues hold: some
  22 ms over 22 frames, so the VU thread about 5% faster there would absorb
  it. Compiled, the VU thread used 4.5 to 12.9 ms in the same intervals. In
  7,040 to 7,100, 30 of the VU thread's 693 samples (4.3%) were the wake.
- **The program search:** of 3,459,017 searches for VU1's program, 1,537,547
  were spared by the last program found; in the 1,921,470 others, the program
  found last was first in the list 1,921,350 times. Comparing only the
  chunks written since a program was found would spare about 6% of the bytes
  compared. Of 44,719,482 indirect jumps, 76% went to the block's own last
  target. Of the 288 MB written into VU1's micro memory, 2.3% were the bytes
  already there.

### What was tried (2026-12-19 and 20)

Each candidate was screened in one runtime with main's profile, switched off
by `PS2N_TRIAL_OFF`, which is read before the scene, on the first visit
uncapped in rounds in turns. The two trials of VU1's interpreter were first
held, VU1 on the CPU thread, to `d1ce2d0` with its reference VU interpreter
at every one of the run's 91,565,734 event tests (its fingerprint
`5F90D1A482F2F254`), and in their pictures and sounds every 300 frames, with
every candidate on and with none: the same. The spin acts only with the VU
thread on. Its screening runtime was not held so, but each of its runs was
the session at all 186 fingerprints with the same EE cycles; the runtimes
timed with it were gated (below).

**The first trial** (`batch-x.ps1`, `runtimes\trial`), the VU thread's
seconds over three rounds:

| Side | Rounds | Mean | Against all three |
|---|---|---:|---|
| All three | 30.052, 29.707, 29.954 | 29.904 | |
| Without the flags read 4 bytes at a time | 30.026, 29.876, 29.986 | 29.963 | +0.058 (1.0 SE) |
| Without the plan beside the link | 29.913, 30.038, 30.252 | 30.068 | +0.163 (1.1 SE) |
| Without x, y and z | 30.392, 30.627, 30.318 | 30.446 | +0.541 (2.9 SE) |
| None | 30.160, 30.376, 30.417 | 30.318 | +0.413 |

The CPU and GS threads were alike on every side. The steps for x, y and z
were kept (1.8%), and the other two dropped.

**The second trial** (`batch-y.ps1`, `batch-z.ps1`, `runtimes\trial2`) had
the steps for x, y and z and the last target of a block's indirect jump
remembered (`JumpTo` answered from the block before the jump cache, within
the time round the block was made in). The x, y and z steps saved 0.40 to
0.47 s in every round, whether the memo was on or off. The memo on top of
them:

- **First visit:** 0.116 s of 29.1 (0.4%), 1.8 standard errors over six
  rounds.
- **Compiled:** 0.080 s of 9.5 (0.8%), 3.0 standard errors, but within how
  far one runtime's own runs were apart (1.9%).

The memo was inconclusive in both, and dropped.

**The spin** (`batch-g.ps1`, `runtimes\trial-spin`) was step 4's targeted
change, in PCSX2's code (`build\measure\pcsx2-trial\gs-spin`, the switch in
it; `gs-spin-final` without). Before it sleeps on `semaXGkick`, the GS thread
tries it again every `ShortSpin` for up to `SPIN_TIME_NS`, the lock let go,
as `WorkSema::WaitForWorkWithSpin` does. It was screened in one runtime, the
kept change with it on the kept change's profile, six rounds at the
console's pace:

- **The turn:** 25.98 ms over 20 a run without the spin, 0.52 with it;
  paired −25.5 ± 2.4 ms; late intervals 6.3 → 0.3.
- **The rest of the fight:** 9.0 → 11.2 late intervals and 28.8 → 42.8 ms
  over 20, within two standard errors.
- **The threads:** the VU thread 29.29 → 25.83 s; the GS thread 11.3-11.7 →
  25.7-26.2 s.

Uncapped, three rounds:

| Scene | Scene s | CPU | VU | GS | 1% low |
|---|---|---|---|---|---|
| Killzone, first visit | 29.75 → 25.71, −13.6% | −1.3% | 29.19 → 25.43, −12.9% | 11.22 → 25.03, +123% | 38.2 → 44.0, +15.1% |
| Killzone, compiled | 15.02 → 14.84, −1.2% | −0.8% | −8.1% | 8.21 → 9.60, +16.9% | inconclusive |
| Jak II, compiled | inconclusive | inconclusive | inconclusive | inconclusive | inconclusive |
| Gran Turismo 3, compiled | 14.03 → 13.89, −1.0% | −0.6% | −1.4% | +0.9% | 162.4 → 169.9, +4.6% |

So the wake costs the VU thread more than its samples showed: 12.9% of its
time, where `ZwReleaseSemaphore` had 7.1% of its samples. That is the call
and what follows it on the thread.

The spin's length (`batch-l.ps1`, PCSX2's `WAIT_SPIN_MICROSECONDS`) was
screened over three rounds at the console's pace and two uncapped:

| Spin | The turn's late intervals in three rounds | VU s | GS s |
|---|---|---:|---:|
| 50 µs | none | 25.4 | 25.1 |
| 20 µs | one, in one round | 25.8 | 24.4 |
| 10 µs | one, in one round | 27.1 | 22.0 |
| none | 6 to 7 in each | 29.3 | 11.2 |

A shorter spin gives up more of the VU thread's gain than it saves of the GS
thread's time, so PCSX2's own 50 µs was kept.

### The checks (2026-12-20)

The change kept is the x, y and z steps alone, without a switch
(`final-src`, `final95.diff`). The checks, as ADR 0095 lists them:

- **The test program:** `tests/programs/vuxyz.s` and its 46 tests, and the
  four `xyz-steps` tests (27, 27, 10 and 0 steps).
- **The known difference:** `programs/stock-interp/vuxyz`, with its cause.
- **The request's VU tests and the self-test:** 899 steps by the function
  on VU1, none on VU0.
- **Every test on both systems** (`batch-f.ps1`): 1,741 in each
  development tree, 1,822 and 1,821 in a release's, none skipped.
- **The gate** (`batch-p.ps1`): the first visit the same as `d1ce2d0` with
  its reference VU interpreter at every event test; the compiled scene the
  same as the starting point's runtime's; with the VU thread on, both
  scenes' pictures and sounds the same.

The runtimes timed:

| Runtime | What it is | Profile | Bytes | SHA-256, first 16 |
|---|---|---|---:|---|
| `base95` | `d1ce2d0` | its own | 18,690,560 | C0C378EBBA38D6A2 |
| `cand95` | the kept change | its own | 18,714,624 | 948BC98FD06575BA |
| `spin95` | `d1ce2d0` with the spin | its own, counted with the trial | 18,639,360 | 584EE39B9E3AD260 |
| `both95` | both changes | its own, counted with the trial | 18,714,624 | AED62B1F8F76D66B |

Each was built as a release's, with link-time optimization, and with a
profile of its own counted over the seven training runs, every training
session held at every fingerprint compared. Each build had one function's
counts out of date, `GSTextureCache::Move`.

The spin's gate (`batch-sf.ps1`): `both95`, VU1 on the CPU thread, the same
as `d1ce2d0`'s reference interpreter at every event test. With the VU thread
on, both scenes' pictures and sounds with `spin95` and `both95` were the same
as `base95`'s.

The module tree was given back to the kept change with main's profile, no
trial ("trial changes: none"), and the count tree without the trial.

### Timed (2026-12-20)

The kept change alone (`batch-c.ps1`, `batch-r.ps1`; `table-pc.md`,
`table-cr.md`), as ADR 0095 has it:

- **At the console's pace,** six rounds: the VU thread −1.52% ± 0.18 (8.4
  standard errors, runs 1.3% apart), settled.
- **The turn:** 25.8 → 22.7 ms over 20, shorter in five rounds of six; six
  late intervals a run on each side.
- **Uncapped,** six rounds, three in turns and three reversed: the first
  visit's VU thread −1.55% ± 0.33, less in all six rounds, but the change's
  own runs were 2.0% apart: inconclusive. Over the first three rounds it was
  settled (−1.59%, 6.0 standard errors, runs 1.1% apart).
- **Elsewhere:** every difference was inconclusive. Gran Turismo 3's first
  visit's CPU thread was +0.63% ± 0.15, more in all six rounds, within its
  runs' 1.5%.

The spin alone and both changes together (`batch-sf.ps1`;
`table-ps-spin.md`, `table-ps-both.md`, `table-ssr-*.md`):

At the console's pace, six rounds (`ps1` to `ps6`), the starting point →
the spin alone / both:

- **The turn:** 30.30 ms over 20 a run (36.0, 29.0, 29.2, 32.0, 28.5, 27.1)
  → 0.62 (0, 0, 0, 0, 0.7, 3.0) / 0.33 (0, 0, 0, 1.1, 0, 0.9). Late
  intervals 7.0 → 0.5 / 0.3.
- **Frames 7,000 to 7,140:** 27.1 to 40.0 ms over 20 → 0 to 9.1 (one late
  interval of 27.5 ms at 7,039 in one run, 26.2 at 7,008 in another) / 0 to
  1.2.
- **The rest of the fight:** 32.0 → 47.7 / 37.7 ms over 20, within two
  standard errors. The longest of a run 26.4-34.6 → 25.7-35.3 / 25.1-33.7
  ms.
- **The threads:**

  | Thread | Starting point, s | Spin alone | Both |
  |---|---:|---|---|
  | VU | 29.85 | 26.19, −12.3% | 25.84, −13.4% |
  | CPU | 20.0 | −1.45% ± 0.17 | −1.27% ± 0.15 |
  | GS | 11.6 | 26.1, +126% | 25.7, +122% |
  | All three, over the 52 s fight | 61.4 | +10.58 ± 0.18 | +9.84 ± 0.08 |

Uncapped, six rounds (`s1` to `s3` in turns, `sr1` to `sr3` reversed), the
starting point → the spin alone / both:

| Scene | Scene s | VU s | GS s | 1% low |
|---|---|---|---|---|
| Killzone, first visit | 30.27 → 26.11 / 25.62 | 29.65 → 25.80 / 25.33 | 11.31 → 25.42 / 24.88 | 37.5 → 43.5 / 44.3 |
| Killzone, compiled | 14.71 → 14.62 / 14.61 | 9.43 → 8.63 / 8.67 | 8.19 → 9.43 / 9.50 | 104.2 → 106.9 / 106.5 |
| Ratchet & Clank 2, first visit | 50.95 → 50.61 / 50.17 | 8.74 → 8.74 / 8.71 | 14.54 → 14.61 / 14.51 | 65.0 → 64.7 / 66.1 |
| Ratchet & Clank 2, compiled | 19.58 → 19.53 / 19.49 | 7.33 → 7.38 / 7.35 | 13.29 → 13.38 / 13.32 | 157.9 → 155.4 / 158.4 |
| Jak II, first visit | 11.66 → 11.64 / 11.66 | 4.12 → 4.10 / 4.12 | 9.49 → 9.56 / 9.53 | 142.8 → 144.2 / 146.1 |
| Jak II, compiled | 11.17 → 11.10 / 11.12 | 4.06 → 4.03 / 4.10 | 9.47 → 9.48 / 9.51 | 143.2 → 143.8 / 148.4 |
| Jak 3, first visit | 82.78 → 82.44 / 82.49 | 36.86 → 36.49 / 36.53 | 78.62 → 78.50 / 78.54 | 73.2 → 73.8 / 74.0 |
| Jak 3, compiled | 80.17 → 80.45 / 79.87 | 36.45 → 36.29 / 36.23 | 78.67 → 79.32 / 78.68 | 72.9 → 73.1 / 72.8 |
| Gran Turismo 3, first visit | 14.84 → 14.84 / 14.80 | 7.04 → 6.94 / 6.94 | 9.59 → 9.61 / 9.61 | 164.2 → 165.9 / 165.4 |
| Gran Turismo 3, compiled | 13.80 → 13.72 / 13.72 | 6.79 → 6.68 / 6.72 | 9.32 → 9.40 / 9.44 | 174.4 → 173.8 / 172.9 |

**Settled, with the spin alone and with both:**

- Killzone's first visit: the scene, the VU thread, the GS thread (+125% and
  +120%), the 1% low (+16.0% and +18.2%) and the 99th percentile (−10.6% and
  −11.9%).
- Compiled Killzone: the VU thread (−8.5% and −8.1%) and the GS thread
  (+15.2% and +16.0%).
- With the spin alone, Gran Turismo 3's VU thread, −1.4% (first visit) and
  −1.7% (compiled).

**Inconclusive:** everything else, every scene of Ratchet & Clank 2, Jak II
and Jak 3 among them. Every run was the session, with the same EE cycles.
The kept change on top of the spin: Killzone's first visit's VU thread
−1.82% (6.3 standard errors, runs 2.6% apart), inconclusive.

Over the first three rounds alone, Ratchet & Clank 2's first visit with the
spin alone had its GS thread 0.74% busier, settled (18.3 standard errors,
runs 0.5% apart); over six it was +0.47%, inconclusive.

### What is left (2026-12-20)

As ADR 0095 lists it:

- **The spin's cost:** the GS thread's processor time, measured only on
  this 14-core computer.
- **The interpreter's own:** its block entry and exit, its memory steps and
  its program search.
- **Gran Turismo 3's first visit:** its CPU thread 0.6% busier with the kept
  change, not looked into.
- **A window:** no check in a window, and so no claim about stutter a player
  sees.

The copies are kept: `build\measure\k95`, its runtimes, logs and tables,
and the trial patches in `build\measure\pcsx2-trial\gs-spin` and
`gs-spin-final`.

### The maintainer's answers, and the spin carried (2026-12-20)

To six questions with these results, the maintainer answered "1. Yes
2. Yes 3. Yes 4. Yes 5. Yes, then delete it after the release 6. No"
(ADR 0095 has the questions and how the answers are read):

- **The x, y and z steps are kept.**
- **The spin is carried** as PS2Native's change number 7 to PCSX2's code,
  `patches/pcsx2/0007-the-gs-thread-spins-before-it-sleeps-for-vu1s-packet.patch`:
  the same lines as the trial patch the last runtimes were timed with,
  `gs-spin-final`, with a header of its own and its row in
  `patches/pcsx2/README.md`. It alters no result of a run. Stock PCSX2's
  tree, which the timings compare with, is built without it, as without
  the other six.
- **Every test on both systems with it** (2026-12-20): 1,741 in each
  development tree, 1,822 (Windows) and 1,821 (Linux, under WSL 2) in the
  trees a release is made from, every one passed, none skipped.
- **Committed and pushed,** and **0.13 made with it** (ADR 0096).
- **`build\measure\k95` kept until 0.13 is released,** then deleted.
- **Gran Turismo 3's 0.6% not looked into.**

## 0.13 (ADR 0096)

The maintainer's answer of 2026-12-20 to the fourth of ADR 0095's
questions: "4. Yes" to "A release? I recommend not yet." 0.13 is ADR
0093's, ADR 0094's and ADR 0095's work for users, with PS2Native's seventh
change to PCSX2's code, made as 0.12 was as far as the draft; ADR 0096 has
how the answer is read and the session's choices.

What differs from 0.12's making: nothing a game's compiled code is made from
or includes changed since 0.12, so the timed copies keep the captures and
counts 0.12's release made, as for 0.11, and Ratchet & Clank 2's recording
is not timed whole again: its copy was deleted after 0.12.

### Made and tried (2026-12-20)

From `f81a51c`, committed and pushed, both systems at once on the hidden
desktop (`build\measure\release-13-a.ps1`, `release-13-linux.ps1`), then the
timing alone (`release-13-time.ps1`), which waited for both.

**Windows** (`build\release\release-0.13a.log`, 22:35 to 23:13 UTC):

- **The training folders,** the seven of `build\pgo\training.txt`, brought
  up to date with this tree's wizard: each found nothing new to compile, the
  modules 0.12's release made.
- **The runtime's profile of play** made again in 382 s, 5,693 functions
  (0.12's: 5,649), the one before kept as
  `build\pgo\runtime-windows-before-0.13.profdata`; the tree built with it
  in 99 s, one function without its counts (`GSTextureCache::Move`, as in
  every build since ADR 0091).
- **Every test:** 1,822 passed, none failed, none skipped, none disabled
  (1,225 s); the tools' unit tests, 4.
- **The download:** `PS2Native-0.13-windows-x64.zip`, 117,148,567 bytes,
  SHA-256 `cec388c38665508b2f7d9f45fa954e909c87c455eda2b33b22555fe3c85d547c`.
- **Unpacked** with nothing but Windows on PATH, 497 files: its runtime read
  Primal's `.chd`; its wizard made Jak and Daxter's folder from its disc
  image with every default in 343 s, the opening played, and found it up to
  date when asked again; the session `20261119-110909` run again whole from
  that folder in 89 s, the session at all 167 fingerprints.
- **A folder 0.12's download made,** brought up to date by this download's
  wizard: nothing to compile (its `ps2n-remake --before-play`, 1 s, no new
  modules); 900 frames of the session run again, the session at all 18
  fingerprints compared; up to date when asked again.

**Linux, inside WSL 2** (`build\wsl\release-0.13.log`, 22:35 to 23:21 UTC):

- **The clone given back to its commit** first
  (`build\measure\wsl-clone-clean-13.sh`): 39 changes the test batches of
  ADR 0093 to ADR 0095 had carried over, 14 files not in git among them,
  each in `f81a51c`.
- **The training folders,** seven, brought up to date: nothing to compile.
- **The profile** made again in 712 s, 5,345 functions (0.12's: 5,301), the
  one before kept as `build/pgo/runtime-linux-before-0.13.profdata`; the
  tree built in 124 s, one function without its counts
  (`GSTextureCache::Move`), none of PS2Native's. Built as it stood before
  that, with 0.12's profile (`first-build.log`), the tree had lost the
  counts of 16 of PS2Native's functions, those ADR 0093 to ADR 0095
  changed.
- **Every test:** 1,821 passed in the tree the download is made from (826
  s), 1,741 in the development tree (554 s), none failed, none skipped, none
  disabled; the tools' unit tests, 4.
- **The download:** `PS2Native-0.13-linux-x64.tar.xz`, 146,718,872 bytes,
  SHA-256 `9c2be166dd4f22e3eb7a7962971e1eb0790e37321290ba5a8254fe891424cd7f`;
  the folder 602 files.
- **Unpacked,** 602 files: its runtime read the disc; its wizard made Jak
  and Daxter's folder in 315 s and found it up to date when asked again;
  the session run again whole in 61 s, the session at all 167 fingerprints.
- **A folder 0.12's download made,** brought up to date: nothing to compile;
  600 frames, the session at all 12 fingerprints compared.

### Timed (2026-12-20)

Alone on the computer (`build\measure\release-13-time.ps1`, 23:22 UTC to
00:14), ten rounds in turns, against stock PCSX2 v2.9.198 built as its
releases are, with its VU thread on, the compiled games with VU1 on PCSX2's
VU thread (`time-games.ps1 -Rounds 10 -Mark R13`;
`build\release\release-0.13-time.log`). The measurement folders are the
copies whose captures and counts 0.12's release made, each run by the
release's runtime and by stock PCSX2's:

| Game | Stock PCSX2 (s) | Compiled (s) | Ratio | 0.12's | The session at every fingerprint |
|---|---:|---:|---:|---:|---|
| Jak and Daxter | 34.03 | 31.30 | 0.92 | 0.91 | in 20 of 20 runs |
| Gran Turismo 3 | 18.56 | 18.06 | 0.97 | 0.99 | in 20 of 20 |
| Agent Under Fire | 26.93 | 20.54 | 0.76 | 0.77 | in 0 of 20, as with 0.12: its runs with the VU thread on part from the session |
| Killzone | 33.33 | 31.06 | 0.93 | 0.94 | in 20 of 20 |

- **Next to nothing ran interpreted** in the forty compiled runs: of the
  EE's cycles 1,063 of Jak and Daxter's 41,554,654,904, as in 0.12's
  timing, 111 of Gran Turismo 3's and of Killzone's, 123 of Agent Under
  Fire's.
- **Both sides took 3 to 8% less time than in 0.12's timing** (stock
  PCSX2's Jak and Daxter 34.03 s where 35.27 s): only runs made in turns
  are compared.
- **Inside WSL** (`release.sh --parts stock,time --rounds 10`,
  `build\wsl\release-0.13-time.log`, to 00:14 UTC): Jak and Daxter 34.05 s
  where stock PCSX2 took 36.26 s, 0.94 (0.12's: 0.97), every run the
  session at every one of its 167 fingerprints.
- **Jak and Daxter's on Windows is the one ratio that went up,** by a
  hundredth, where it had been 0.91 at every timing since 0.11. It was put
  to the maintainer with the draft, and checked after the publication
  (below).

### The notes, the draft, and published (2026-12-21)

- **The notes,** `build\release\notes-0.13.md`, were written from 0.12's and
  these records: a level's first visit faster, with Ratchet & Clank 2's
  figures held to 0.12's runtime and then to ADR 0093's; Killzone's first
  fight, where its vector code is not compiled yet, with the GS thread's
  new wait; compiled games about as with 0.12, with the four ratios; a game
  made with 0.12 taking 0.13's programs without compiling anything; seven
  changes to PCSX2's code in the licences.
- **The draft,** a pre-release on `f81a51c`, was made by `release.ps1 -Parts
  draft` (00:16 UTC), the tree differing from the commit in no file.
- **Put to the maintainer** with the draft: publishing it, their folders,
  the leftovers, and a check of Jak and Daxter's 0.92 (ADR 0096 has the
  questions). Their answer: "1. Yes 2. Yes 3. Yes 4. Yes".
- **Published** at 07:32:51 UTC by the session (`gh release edit v0.13
  --draft=false`), a pre-release, the tag `v0.13` on `f81a51c`. Both files
  were fetched without signing in: 117,148,567 and 146,718,872 bytes;
  GitHub gives them as 112 MB and 140 MB.

### Their folders given 0.13, and what was deleted (2026-12-21)

Done from 07:34 to 07:57 UTC, no game running, the tree differing from
`f81a51c` in no file but these records:

- **Their PS2Native folders** made again from `f81a51c`
  (`build\measure\release-13-theirs.ps1`, its log
  `build\release\0.13\theirs-all.log`; `release.ps1 -Parts theirs`, 4 s;
  `release.sh --parts theirs`, 4 s), their game folders as they were. Each
  was then compared with its download file for file, its games and PCSX2's
  patches aside: `build\kit` holds the zip's 497 files and `build/PS2Native`
  inside WSL the tarball's 602 (`build\measure\compare-13-linux.sh`), the
  same bytes (and modes, on Linux), and no other file.
- **Their eleven game folders** given its programs by that folder's wizard
  and checked (`update-games.ps1 -Parts saves,update,remake,check,again`,
  97 s; `build\measure\update-games-0.13.log`). They had 0.12's programs.
  None had anything to compile: each folder's own `ps2n-remake
  --before-play` took 1 to 2 s and said "no new modules: nothing was left to
  compile". The start of a session of each of the ten that have one, run
  again with the new programs, was the session at 18 of 18 fingerprints;
  Resident Evil – Code: Veronica X has no session. No memory card changed,
  and every session is there. Gran Turismo 3, Jak 3, Jak II, Primal, Ratchet
  & Clank 2 and SSX Tricky still count once more after their next session
  of 3 minutes (0.12's update). 007 – Agent Under Fire's check interpreted
  1.01% of the EE's cycles, 54,009,560, as at 0.12's update.
- **0.12's release files deleted** on both systems after Jak and Daxter's
  check, which ran 0.12's runtime from them, and after a look at what they
  held (`build\measure\jak96\delete-13.ps1`, `delete-13-linux.sh`): no
  memory card and no session on either system. Inside WSL eight links to
  the maintainer's BIOS dumps, removed as links first, the dumps looked at
  after and as they were; on Windows no link or other reparse point.
  Deleted: the PS2Native folder, the downloads, the `check`, `first-kit` and
  `from-earlier` folders, and on Windows the wizard's pictures (`shots`):
  2,054,321,986 bytes on Windows and 3,381,983,593 inside WSL. Kept: the
  logs, and inside WSL the pace record (`check-pace.txt`).
- **The copies of ADR 0093, ADR 0094 and ADR 0095 deleted:** in
  `build\measure\g94` the games' copies, the kit, the PS2Native folder, the
  runs, the runtimes put aside and the update's trial (`games`, `kit`,
  `PS2Native`, `runs`, `runtimes`, `upgrade`, `upgrade-work`), 13.2 GB; in
  `play93` the runtimes and copies of its rounds (`base`, `baseline`,
  `first`, `tested`, `warm`), 0.7 GB; in `k95` the games' copies, the runs
  and the runtimes (`games`, `runs`, `runtimes`), 4.0 GB. No link or other
  reparse point among them; the memory cards and sessions they held were
  copies of the maintainer's. Kept: their scripts, logs and notes at their
  tops and in `logs`, `g94\shots`, and `k95`'s trial patch and sources
  (`carry`, `final-src`): 69.5 MB with 0.12's logs. The maintainer's 74
  memory cards in `build\kit\games`, hashed before and after, were the same
  bytes. 20,048,465,920 bytes of C: were freed in all.
- **Left in place:** the three twins Jak and Daxter's check made beside the
  timed copy (`build\measure\kit75\games\jak-asis-t-r12`, `-t-r13`,
  `-t-nospin`: hard links of the copy, and each side's runtime), as the
  timings' twins before them.

### The website and the README (2026-12-21)

- **The page** (`docs/index.html`) and **the README** moved to 0.13: the
  download section's title, date, lead (Ratchet & Clank 2's first visit,
  0.81 times 0.12's time, then 12.7% less again; Killzone's first fight
  15.4% less), files, SHA-256 and notes; a game made with 0.12 taking
  0.13's programs without compiling; the speed chart's bars of 0.12 made
  0.13's (0.92, 0.97, 0.76, 0.93; 0.94 under WSL 2) with their seconds and
  its note; PS2Native's changes to PCSX2's code, seven, the seventh for
  speed; the closing words. `docs/site/README.md` says where each comes
  from.

### Jak and Daxter's 0.92, checked in turns (2026-12-21)

At the maintainer's fourth answer, after the publication
(`build\measure\jak96\check-jak.ps1`, 07:39 to 07:56 UTC, its log
`check-jak.log`, the runs in `results.txt` beside it, mark `J96`): Jak and
Daxter's timed session on the copy 0.13's timing used
(`build\measure\kit75\games\jak-asis`, the session `20261119-110909`),
nothing drawn (PCSX2's null renderer, as `build\measure\timed.txt` has it),
VU1 on PCSX2's VU thread, ten rounds in turns, the order turned by one every
round, three runtimes on the same modules:

- `r12`: 0.12's release runtime (`ps2n-host.exe` 16,022,528 bytes), from
  `build\release\0.12\PS2Native\runtime` before its deletion;
- `r13`: 0.13's (18,714,112 bytes), from `build\release\0.13\PS2Native\runtime`;
- `nospin`: 0.13's with `WAIT_SPIN_MICROSECONDS=0` in its environment.

The 22 DLLs of the two runtime folders are the same bytes; PCSX2's core is in
`ps2n-host.exe`. The threads' columns are processor time, the means of the
ten runs:

| Side | Mean (s) | Least | Most | CPU thread | VU thread | GS thread |
|---|---:|---:|---:|---:|---:|---:|
| `r12` | 30.27 | 30.01 | 30.52 | 29.65 | 23.77 | 17.54 |
| `r13` | 31.25 | 30.93 | 31.70 | 30.60 | 21.85 | 21.99 |
| `nospin` | 30.60 | 30.16 | 30.94 | 29.90 | 23.93 | 17.60 |

- **`r13` against `r12`:** +3.22%, standard error 0.26%, 12.6 standard
  errors; longer in all ten rounds (+0.56 to +1.49 s), more than either
  side's runs were apart (2.5% and 1.7%). Settled.
- **`nospin` against `r13`:** −2.05%, standard error 0.36%, 5.7 standard
  errors; shorter in all ten rounds (−0.24 to −1.32 s), but no more than
  `r13`'s own runs were apart (2.5%): inconclusive by ADR 0095's rule.
- **`nospin` against `r12`:** +1.10%, standard error 0.33%, 3.3 standard
  errors; longer in nine rounds, shorter in one; within the runs' spread:
  inconclusive.
- **The threads:** with the spin, the GS thread 4.39 s more processor time,
  the CPU thread 0.70 s more, the VU thread 2.08 s less, against `nospin`.
  `nospin`'s three are within a few tenths of `r12`'s.
- **Every run** was the session at every one of its 167 fingerprints, and
  interpreted 1,063 of the EE's cycles.
- **The setting:** PCSX2 reads `WAIT_SPIN_MICROSECONDS` once at its start
  (`common/HostSys.cpp`, `GetSpinTime`, into `SPIN_TIME_NS`; 50 µs without
  it). At 0, patch 0007's loop never runs and the GS thread sleeps at once,
  as without the patch. Of PCSX2's own code, only the software renderer's
  job queue (`GS/GSJobQueue.h`) reads it besides, which a run with nothing
  drawn does not use. `build\measure\jak96\time-turns-env.ps1` is
  `scripts\windows\time-turns.ps1` as of `f81a51c` with a side option that
  sets an environment variable for that side's runs (`+env:NAME=value`).
- **Not looked into:** why the spin costs the CPU thread time with nothing
  drawn. The GS thread, which has nothing else to do there, spins after
  each of VU1's packets where it slept. Two possible causes, neither
  measured: the spinning thread on the other half of the CPU thread's core,
  or the processor's power shared with it, so that the cores run slower.
  Nor why 0.13 without the spin may take 1.1% longer than 0.12.

### What PCSX2 itself does where it waits (2026-12-21)

- **Found** while these records were written: ADR 0095's records, patch
  0007's header and the question the maintainer answered when they decided
  to carry it said that the GS thread now spins before it sleeps for VU1's
  packet as PCSX2 does for its own queue, and 0.13's notes said so twice.
  In PCSX2 v2.9.198 the GS thread waits for its work with
  `WorkSema::WaitForWork` (`pcsx2/MTGS.cpp`, lines 168 and 338), as the VU
  thread does (`pcsx2/MTVU.cpp`, line 134): `m_sema.Wait()`, a kernel
  semaphore, at once. Only `WaitForWorkWithSpin` and `WaitForEmptyWithSpin`
  spin, used by `GS/GSJobQueue.h` alone (the software renderer's threads,
  and the PNG writer's). This log's own sentence of 2026-12-20 on the patch
  ("as `WorkSema::WaitForWorkWithSpin` does") and the patch's code comment
  were right.
- **Corrected** in ADR 0095, its entry in the index (each marked), in
  `docs/history.md`, the patch's header and its row in
  `patches/pcsx2/README.md`; `git apply --check` of the patch on the
  submodule passed after. The downloads keep the old header in
  `licences\PCSX2-changes`.
- **Nothing measured changes:** ADR 0095's timings and checks are as they
  were.

### The notes corrected (2026-12-21)

- **Put to the maintainer** with Jak and Daxter's check and the wrong
  statement: correcting the notes' two sentences, adding one on Jak and
  Daxter, timing Jak and Daxter again drawn with Vulkan, and committing
  these records (ADR 0096 has the questions). Their answer: "Yes to all".
- **Corrected** at 08:07:44 UTC (`gh release edit v0.13 --notes-file`),
  read back after; the tag still on `f81a51c`, the two files at their sizes.
  Three lines changed, each marked: "…before it goes to sleep (corrected on
  2026-12-21: this said "as PCSX2 already does where it waits for its own
  work", which PCSX2's GS thread does not do); …"; "…before it sleeps
  (corrected on 2026-12-21: this went on "as PCSX2 does where it waits for
  its own", which it does not)."; and after the four ratios, "(Added on
  2026-12-21: timed in turns against 0.12, Jak and Daxter's session, with
  nothing drawn, takes 3.2% longer with 0.13, and 1.1% longer with the GS
  thread's new wait switched off.)" The notes as first published:
  `build\release\notes-0.13-as-published.md`.

### Jak and Daxter drawn with Vulkan (2026-12-21)

At the maintainer's "Yes to all" (`build\measure\jak96\check-jak-vulkan.ps1`,
08:08 to 08:21 UTC, its log `check-jak-vulkan.log`, mark `J96V`, the runs in
`jak96\results.txt`): the same session on the same copy, drawn with Vulkan
at the console's resolution (`-Renderer vulkan -Upscale 1`), as the other
three timed games are (`jak96\timed-vulkan.txt` is
`build\measure\timed.txt`'s row for Jak and Daxter with `vulkan` for
`null`), VU1 on PCSX2's VU thread, ten rounds in turns, the sides `r13` and
`nospin` of the first check. 0.12's runtime had been deleted by then.

| Side | Mean (s) | Least | Most | CPU thread | VU thread | GS thread |
|---|---:|---:|---:|---:|---:|---:|
| `r13` | 34.48 | 34.26 | 34.82 | 30.67 | 21.27 | 31.81 |
| `nospin` | 34.73 | 34.47 | 34.98 | 30.83 | 21.28 | 31.73 |

- **`nospin` against `r13`:** +0.73%, standard error 0.24%, 3.0 standard
  errors; longer in eight rounds, shorter in two (−0.29 and −0.03 s); no
  more than either side's runs were apart (1.6% and 1.5%): inconclusive.
  With a picture drawn, the spin cost nothing that could be measured.
- **The threads:** within 0.16 s of each other, all three. The GS thread,
  drawing, was busy for 31.8 s of the run's 34.5, the same with and without
  the spin, where with nothing drawn the spin had added 4.4 s: it can
  seldom have come to VU1's packet before the packet was ready.
- **Every run** was the session at every one of its 167 fingerprints, and
  interpreted 1,063 of the EE's cycles.
- **The spin kept as it is,** at the maintainer's word, put to them with
  this result (ADR 0096 has the question and its options): "Keep it as it
  is (Recommended)". No step is made to narrow it.

## Less processor time for VU0 and the IOP during compiled play, in five games (ADR 0097)

The maintainer sent this session a request of their own (ADR 0097, quoted
there whole). It asks for less processor time spent running VU0 and the IOP
during compiled play in five games, Ratchet & Clank 2, Jak II, Jak 3, Gran
Turismo 3 and Killzone, each reported on its own, even where a game keeps
the console's pace; for each change to VU0 and to the IOP to be checked on
its own, and together where both help; and for Killzone's first right turn,
before its fight is compiled, to keep 0.13's gains. It sets out how: a
baseline, profiles grouped over every block, candidates one by one,
correctness first, then four builds timed in turns, uncapped and at each
game's pace, with a rule for what counts. Everything below ran on copies in
`build\measure\vi97`. Its scripts:

- `setup97.ps1` makes the copies, and `remap97.ps1` renames their counts of
  play for their place;
- `pgo97.ps1` counts and builds a runtime as a release's; `trial97.ps1`
  compiles a copy again with one header of its toolchain edited;
  `relink97.ps1` links a copy's IOP module again in another order;
- `runs97.ps1` runs scenes in turns and writes `results97.txt` (uncapped)
  and `paced97.txt` (at the console's pace);
- `batch97*.ps1`, `chain97.ps1`, `ext97.ps1` and `cut97.ps1` are the
  batches;
- `pairs97.pl`, `late97.pl` and `spread97.pl` pair the rounds and give each
  build's spread, and `final97.sh` writes them all into `final97.txt`;
- `group97.pl` groups a profile's samples over every block.

Its notes are `notes97.md`.

### The scenes and the starting point (2026-12-21)

The starting point is 0.13 (`f81a51c`): its release runtime, and the five
games' folders as 0.13 left them, copied (the maintainer's own folders were
read and copied, never run). Each scene is a recording run again from boot
with its own settings, patches, BIOS, cards and controller input, VU1 on
PCSX2's VU thread, and timed over its frames:

| Game | Recording | Timed frames | Fingerprints to its end | Rate |
|---|---|---|---:|---|
| Ratchet & Clank 2 | `20261217-111918` | 59,700 to 64,500 | 1,290 | 59.94 Hz |
| Jak II | `20261214-224855` | 19,500 to 22,500 | 450 | 50 Hz |
| Jak 3 | `20261214-214206` | 90,000 to 102,000 | 2,040 | 59.94 Hz |
| Gran Turismo 3 | `20261215-093955` | 9,600 to 14,400 | 288 | 60 Hz |
| Killzone | `20261117-221825` | 6,700 to 9,300 | 186 | 50 Hz |

A sixth, Killzone's first visit (`kz-first`): 0.13's wizard made Killzone
from the disc with every default, its opening played and compiled, and the
same session runs on it held to 50 Hz from frame 6,600, the turn at frames
7,050 to 7,090.

The controls of "rebuild unchanged code": 0.13's code built again and
counted here on the seven training runs (`a1`), against 0.13's own runtime;
and a copy's modules compiled again from the same captures with a comment
changed (`j2-pk`). A copy elsewhere compiles every function only its own
file sees without its counts, silently: clang names such a function in a
profile by its source file's whole path. The copies' counts were renamed
for their place first, after which the control's four modules were the
folder's to the byte but for the time stamp.

0.13's runtime with the copies, one run of each scene uncapped (seconds of
each thread over the scene):

| | Scene s | CPU | VU | GS | Interpreted |
|---|---:|---:|---:|---:|---:|
| Ratchet & Clank 2 | 48.961 | 47.779 | 8.394 | 14.786 | 3.73% |
| Jak II | 11.411 | 10.187 | 4.230 | 9.655 | 0.00% |
| Jak 3 | 79.397 | 59.601 | 36.460 | 78.772 | 0.04% |
| Gran Turismo 3 | 13.748 | 10.809 | 6.775 | 9.533 | 0.00% |
| Killzone | 14.497 | 14.323 | 8.670 | 9.329 | 0.00% |

- **Every run was the session** at every fingerprint, the request's 4,254,
  and every IOP and VU block that ran ran compiled.
- **Ratchet & Clank 2's copy interprets 3.73%** of the EE's cycles: the
  maintainer's folder has had 0.12's and 0.13's programs since its last
  session, and captures and counts again after its next. Left as it is, the
  same on every side.
- **How runs vary:** the same runtime against itself in turns, Jak II's CPU
  thread 0.54% (standard deviation) over six rounds, Killzone's 2.44%: runs
  fall into a fast and a slow kind, 5 to 8% apart, for stretches of seconds.

### Where the time went (2026-12-21)

Profiles of the CPU thread over each scene, on copies compiled with line
tables, grouped over every block by the kind of generated line
(`group97.pl`), and counts of what VU0's provider did; none of it timed.
Share of the CPU thread's samples:

| | RC2 | J2 | J3 | GT3 | KZ |
|---|---:|---:|---:|---:|---:|
| The IOP's compiled code | 3.45% | 11.41% | 8.92% | 8.51% | 9.82% |
| of it, at a block's first instruction | 54% | 44% | 49% | 39% | 44% |
| VU0's micro code, compiled | 5.49% | 4.67% | 1.24% | 0.09% | 2.21% |
| VU0's instructions in compiled EE code | 6.55% | 3.72% | 7.07% | 0.99% | 0.45% |
| Transfers between the EE and VU0 | 2.83% | 1.49% | 2.23% | 0.06% | 0.85% |
| VU0's provider (`Provider::Execute`) | 6.07% | 3.91% | 0.90% | 0.16% | 2.74% |

- **The IOP's time is in arriving at a block:** its first instruction, where
  a jump lands, has 39 to 54% of the IOP's samples. The ways out through a
  register are 0.2 to 0.9% of a run, the short return sequence the request
  names 0.07 to 0.27%.
- **VU0's provider in Ratchet & Clank 2** was entered 246.7 million times in
  the scene, most runs given fewer than 32 cycles.
- **Jak II's shared block** (`b0_2623641b`) was 3.57% of the run, 1.59% on
  the one instruction after a 16-byte read that spans two groups of VU0's
  context the stores just before had written in smaller pieces.
- **VU0's instructions in compiled EE code** test the clamp mode, read from
  PCSX2's settings, three times before each operand's clamp, and store each
  result to VU0's register in memory for the next to load again.

### What was tried (2026-12-21 and 22)

Each candidate was made on its own and timed against 0.13's code in turns,
every run the session at every fingerprint.

**Kept, B: VU0's clamp mode compiled into the game's code.** First as a
trial, the mode a constant: Jak 3's CPU thread 3.26% less over eight rounds
(21.9 standard errors), every round lower; Jak II 1.13% less, inconclusive.
As a folder has it:

- the wizard writes the mode the game is played in (PCSX2's GameDB, else
  the game's own settings file, else PCSX2's default) into make.txt
  (`vu0-clamp=`), and gives a folder brought up to date the line;
- `ps2n-recomp --vu0-clamp` defines `PS2N_VU0_CLAMP` in every file of the
  game's, the code outside it and the BIOS's, and writes the mode into the
  image's settings (`kVu0ClampFixed`, bits 5 and 6); `ops_vu0.h` puts each
  mode's code in an inline namespace of its own;
- the runtime gives a block with a VU0 macro instruction to the interpreter
  where the machine is in another mode than the image was made for, counts
  it and reports it: Killzone's 102 blocks of the boot, 942 EE cycles, run
  before PCSX2 applies its GameDB mode;
- the module version stays 9: a module made before has the bits clear and
  reads the mode as it runs.

At the update a folder compiles every file of its EE code again (Killzone
101 of 122 files in 193 s), and the functions holding VU0 instructions lose
their counts until the folder counts again (41 to 593 a game).

**Kept, C: the IOP's module linked in the order its sessions run it.** The
module's functions placed most run first (lld-link `/ORDER`). Each game's
order from another recording than the one timed, ten rounds in turns: the
CPU thread 2.03% less in Jak II, 2.21% in Killzone, 1.03% in Gran Turismo
3, every round lower, the VU and GS threads not up. As a folder has it: the
runtime writes the compiled IOP blocks a session ran, most first
(`iop-functions-ran.txt`, `-iop-functions-ran`, `game.ps1
-IopFunctionsRan`); the compile after a session merges it into the folder's
list (the first session's order, each later session's new blocks after it)
and links the IOP module in that order, a relink of a second.

**Tried and dropped:**

- **VU0's provider made shorter** (`b1`, `b3`): nothing measurable saved of
  the CPU thread in any game timed; its saving was VU1's, on the VU thread.
- **f, the flags' closed form:** Jak II 1.31% slower (2.6 standard errors),
  a reproducible slowdown.
- **v, VU0's flags and P and Q read and written whole:** no saving of the
  CPU thread; the VU thread 1.18% less in Killzone and 1.44% in Jak II.
- **g, the IOP's guess:** Jak II 1.05% slower (2.6 standard errors).

**Not tried,** by the request's own rules: a lookup of RAM for the IOP's
jumps through a register (they cost little: arriving at a block is what
costs), and `Runner::Run` out of line (about 0.2% to gain at most).

### The checks (2026-12-22)

The working tree with both changes, built in every tree:

- **Every test:** 1,802 of 1,802 in the development trees on Windows and
  inside WSL, 1,884 of 1,884 (Windows) and 1,883 of 1,883 (Linux) in the
  trees a release is made from, the tools' unit suites 4 of 4; none
  skipped. New: the test program `vu0clamp`, in every kind of the programs'
  tests, and in 18 more that run it in each clamp mode compiled for that
  mode and for another (`programs/vu0-clamp`); the IOP's list
  (`iop_rpc-iop-functions-ran`); three unit tests.
- **A difference listed with its cause:**
  `programs/stock-interp/vu0clamp`: stock PCSX2's VU interpreter sets
  overflow and underflow bits its recompiler never sets, and clamps
  otherwise; PS2Native follows the recompiler.
- **The compiled self-tests:** 150 programs in each of VU0's 17 settings
  and VU1's 17, every line "0 differ from PCSX2's VU recompiler"; the IOP's
  6,368 blocks all compiled ahead of time.
- **The game state, both changes against 0.13's,** in all six scenes, VU1
  on the CPU thread: the same fingerprint of every event test, the same
  pictures and sounds every 300 frames, the same EE cycles. With the VU
  thread on: the same pictures, sounds and EE cycles. Every IOP and VU block
  that ran ran compiled.
- **0.13's modules on the new runtime:** Killzone's and Gran Turismo 3's,
  the same files as with 0.13's runtime.
- **A folder brought up to date** (copies of Killzone's and Gran Turismo
  3's): make.txt given its mode, the compile before play, a session of 900
  frames at every fingerprint, the IOP list written and the module linked
  again in a second.

### Timed (2026-12-22 and 23)

The four builds, A 0.13's code, B VU0's change, C the IOP's, D both, on one
runtime (`a1`, 0.13's code counted here), so that they differ only in their
modules; the request's four orders, one to a round. Every run of every
timing was the session at every fingerprint (532 runs, the gates among
them). Each comparison is the mean of the per-round ratios with its standard
error; inconclusive is within two standard errors of zero, or within the
larger of the two builds' standard deviations in their rounds (each run as
a share of its round's mean), the session's reading, chosen once rounds run
by day were seen to drift 7 to 10% from those of the night. The plain
standard deviation is given beside it.

The CPU thread against A, uncapped (`batch97k.ps1`, `ext97.ps1`,
`cut97.ps1`):

| Uncapped | Rounds | A | B | C | D |
|---|---:|---:|---:|---:|---:|
| Ratchet & Clank 2 | 4 | 46.13 s | −1.85% ± 0.12 | −0.69% ± 0.11 | −2.81% ± 0.21 |
| Jak II | 10 | 10.30 s | −1.13% ± 0.29 | −2.09% ± 0.36 | −3.39% ± 0.38 |
| Jak 3 | 4 | 58.91 s | −2.89% ± 0.22 | −0.75% ± 0.21 | −4.04% ± 0.32 |
| Gran Turismo 3 | 10 | 11.25 s | −0.83% | −0.84% | −2.13%, inconclusive |
| Killzone | 10 | 15.01 s | −0.47% | −2.71% ± 0.35 | −2.75% ± 0.31 |

At each game's pace, ten rounds (Jak 3's round 4, disturbed by an
application started during it, replaced by an eleventh):

| At the pace | A | B | C | D | Late frames a run, A / D |
|---|---:|---:|---:|---:|---|
| Ratchet & Clank 2 | 53.65 s | −1.99% ± 0.42 | −0.67% | −1.99% ± 0.05 | 1.5 / 1.3 |
| Jak II | 16.32 s | −0.20% | −0.30% | −1.11% ± 0.16 | 5.5 / 3.1 |
| Jak 3 | 88.11 s | −2.19% ± 0.13 | −0.75% ± 0.13 | −2.72% ± 0.18 | 22.9 / 21.4 |
| Gran Turismo 3 | 17.94 s | −0.28% | −0.80% ± 0.21 | −0.97% ± 0.24 | 2.3 / 2.6 |
| Killzone | 19.30 s | −0.03% | −1.44% ± 0.20 | −1.60% ± 0.20 | 4.9 / 4.5 |

Killzone's first visit at 50 Hz, ten rounds: C −0.94% ± 0.08, D −1.07% ±
0.14, B inconclusive; the turn's late frames 0.1 to 0.3 a run on all four,
where there were seven before ADR 0095.

- **Fewer CPU seconds:** D in every game at its pace, and uncapped in all
  but Gran Turismo 3. The combination loses no gain: D saves more than B
  wherever C saves on its own, and more than C wherever B does.
- **Frames:** at the pace every build kept the console's rate in every game,
  and every build's late frames lie within two standard errors of A's.
  Uncapped, the scene came shorter with D in Ratchet & Clank 2 (2.75%), Jak
  II (1.12%) and Killzone (2.63%); Jak 3's scene is its GS thread's.
- **The other threads:** none took more time than A's beyond the rule but
  C's GS thread in Jak 3 uncapped, 0.65% over four rounds, which D does not
  show, nor C at the pace.
- **Gran Turismo 3 uncapped is inconclusive:** in rounds 5 to 10, run by
  day, the first Gran Turismo 3 run of a round, right after Killzone's,
  took 6 to 8% longer whatever its build. Without those runs C −1.19%, D
  −1.09%, as at the pace.
- **The working tree's runtime** (`f1`) against `a1`, with D's modules on
  both: Killzone's first visit −0.72% ± 0.11 (ten rounds); uncapped, four
  rounds, less in four games, Gran Turismo 3 the same, and Jak 3's GS thread
  0.59% more, not known why.
- **Counted anew** (A' and B', each game's counts of play made again with
  its code): B' against A' −2.46% in Ratchet & Clank 2, −1.22% in Jak II,
  −2.14% in Jak 3 (four rounds), Gran Turismo 3 inconclusive.

### The rounds cut, at the maintainer's word (2026-12-23)

At about 09:43, while the rounds were extended, the maintainer asked: "Can
we try to skip some unnecessary tests and do this faster?" Offered three
cuts, they chose "Trim to ~3 hours (Recommended)": ten rounds at each
game's pace in all five, and uncapped in Killzone, Gran Turismo 3 and Jak
II; four uncapped in Ratchet & Clank 2 and Jak 3, four of `f1` against `a1`
uncapped, and four of Jak 3 counted anew. ADR 0097 has their words and how
they were read.

### What is left (2026-12-23)

- **Jak 3's slowest frames uncapped with B,** 1.06% slower in each of four
  rounds; not with D, at the pace or counted anew.
- **Jak 3's GS thread uncapped** with C (+0.65%) and with `f1` (+0.59%),
  over four rounds.
- **Jak II's slower kind of run:** six runs with B's modules on 2026-12-22
  had a slower GS thread over the whole scene, none of the eighteen since;
  the cause is not known.
- **Gran Turismo 3's first run of a round,** slower by day, not known why.
- **Two dropped candidates** were not timed in Jak 3 or in Ratchet & Clank
  2's scene.
- **A window:** nobody played the builds, so no claim of visible smoothness.

### The maintainer's answers (2026-12-23)

To eight questions with these results, the maintainer answered "1. Yes
2. Yes 3. Not now 4. Yes 5. Yes 6. Yes 7. With the release 8. After the
release" (ADR 0097 has the questions and how the answers are read):

- **B and C are kept.**
- **The VU thread's savings of `b3` and v are not taken up now.**
- **Committed and pushed,** and **0.14 made with them** (ADR 0099).
- **Their game folders are given 0.14 once it is published.**
- **`build\measure\vi97`'s copies are deleted after the release,** its
  scripts, logs and notes kept.

## 0.14 (ADR 0099)

The maintainer's answers of 2026-12-23 to the sixth to the eighth of ADR
0097's questions: "6. Yes" to "Release it as 0.14?", "7. With the release"
to their game folders, "8. After the release" to the copies. 0.14 is ADR
0097's work for users, made as 0.13 was as far as the draft; ADR 0099 has
how the answers are read and the session's choices.

What differs from 0.13's making: what a game's compiled code is made from
changed (the recompiler, `recomp.h` and `ops_vu0.h`, the wizard), so the
timed copies' EE code is compiled again by the `training` part's update,
and between it and the `profile` part each is counted again and given the
IOP's order from a session of its own, as 0.12's release made their
captures and counts anew. Ratchet & Clank 2's recording is not timed whole
again, as for 0.13.

### Made and tried (2026-12-23)

From `ccda2ad`, committed and pushed, both systems at once on the hidden
desktop (`build\measure\release-14-a.ps1`, `release-14-linux.ps1`), then the
timing alone (`release-14-time.ps1`), which waited for both.

**Windows** (`build\release\release-0.14a.log`, 14:30 to 15:51 UTC):

- **The training folders,** the seven of `build\pgo\training.txt`, brought
  up to date with this tree's wizard: each was given its `vu0-clamp=` line
  (`normal`; Agent Under Fire's `extra`, Killzone's `none`) and compiled
  again the files of its EE code that came out different, as every folder
  does with 0.14: Jak and Daxter's copy 385 of its 500 files in 92 s, Agent
  Under Fire's 103 of 205 in 171 s, the others 9 to 166 s.
- **The timed copies counted again and given the IOP's order** (14:42 to
  15:12): each ran its own session, the one its counts are made from, with
  0.14's runtime, VU1 on PCSX2's VU thread, writing the IOP's compiled blocks
  it ran (`game.ps1 -IopFunctionsRan`); that list, given to the folder as the
  record of a session (`captures\paused-<time>`), was merged by the folder's
  own compile, which linked its IOP module in that order, counted once more
  and compiled with the counts:

  | Copy | Its session | Frames | The run | IOP blocks that ran | Its compile | Its counts (bytes) |
  |---|---|---:|---|---:|---:|---|
  | Jak and Daxter | `20261118-120316` | 26,413 | the session at all 528 fingerprints | 8,983 | 307 s | 15,792,720, now 15,556,768 |
  | Gran Turismo 3 | `20261118-102727` | 13,582 | at all 271 | 8,485 | 193 s | 9,028,312, now 8,997,776 |
  | Agent Under Fire | `20261117-103006` | 82,844 | parts from it at frame 2,300, as its runs with the VU thread on do | 7,179 | 355 s | 31,126,672, now 30,622,552 |
  | Killzone | `20261117-190101` | 9,300 | at all 186 | 8,322 | 395 s | 29,237,768, now 29,163,832 |

  Every IOP block that ran was compiled. Each compile's counting run (the
  session's first three minutes) was the session at every fingerprint it
  compared. In Agent Under Fire's and Killzone's, blocks compiled for another
  clamp mode than the machine was in ran interpreted 102 times, the number
  ADR 0097 found for Killzone's boot: neither game's mode is PCSX2's
  default. `count-again.txt` was gone from each
  after.
- **The runtime's profile of play** made again in 441 s, 5,697 functions
  (0.13's: 5,693), the one before kept as
  `build\pgo\runtime-windows-before-0.14.profdata`; the tree built with it
  in 104 s, one function without its counts (`GSTextureCache::Move`, as in
  every build since ADR 0091).
- **Every test:** 1,884 passed, none failed, none skipped, none disabled
  (1,273 s); the tools' unit tests, 4.
- **The download:** `PS2Native-0.14-windows-x64.zip`, 117,156,371 bytes,
  SHA-256 `a12a1a4a34b20690574a3a9d39432714b666bb3a2930bf6ef4ac10bf27e2a22f`;
  the folder 497 files.
- **Unpacked** with nothing but Windows on PATH, 497 files: its runtime read
  Primal's `.chd`; its wizard made Jak and Daxter's folder from its disc
  image with every default in 351 s, the opening played, its `make.txt`
  given `vu0-clamp=normal`, and found it up to date when asked again; the
  session `20261119-110909` run again whole from that folder in 101 s, the
  session at all 167 fingerprints.
- **A folder 0.13's download made,** brought up to date by this download's
  wizard: its `make.txt` given `vu0-clamp=normal`, and its `ps2n-remake
  --before-play` compiled its EE code again, 415 of its 436 files, every one
  to other code, in 59 s; 900 frames of the session run again, the session
  at all 18 fingerprints compared; up to date when asked again.

**Linux, inside WSL 2** (`build\wsl\release-0.14-a.log`,
`release-0.14-count.log` and `release-0.14.log`, 14:30 to 16:05 UTC):

- **The clone given back to its commit** first
  (`build\measure\wsl-clone-clean-14.sh`): 50 changes the test batches of
  ADR 0097 had carried over, 8 files not in git among them.
- **The training folders,** seven, brought up to date: each given its
  `vu0-clamp=` line, as on Windows, and its EE code compiled again, 9 s to
  682 s (Agent Under Fire's folder there, 433 of its 454 files, 10 at a
  time).
- **The timed copy counted again and given the IOP's order**
  (`build\measure\release-14-linux-count.sh`): `jak-vut` ran its own session
  `20261118-120316` with 0.14's runtime, the session at all 528
  fingerprints, its 8,983 IOP blocks that ran written down, as on Windows;
  its own compile (482 s) linked its IOP module in that order, counted once
  more and compiled with the counts: 15,726,936 bytes, now 15,490,984;
  `count-again.txt` gone.
- **The profile** made again in 1,001 s, 5,349 functions (0.13's: 5,345),
  the one before kept as `build/pgo/runtime-linux-before-0.14.profdata`;
  the tree built in 126 s, one function without its counts
  (`GSTextureCache::Move`), none of PS2Native's. Built as it stood before
  that, with 0.13's profile (`first-build.log`), the tree had lost the
  counts of six of PS2Native's functions, those ADR 0097 changed.
- **Every test:** 1,883 passed in the tree the download is made from (755
  s), 1,802 in the development tree (592 s), none failed, none skipped, none
  disabled; the tools' unit tests, 4.
- **The download:** `PS2Native-0.14-linux-x64.tar.xz`, 146,779,284 bytes,
  SHA-256 `159dd4903d3d955ff254a7d6d81a3f5d564577c9581b617711fde34998a4b9ee`;
  the folder 602 files.
- **Unpacked,** 602 files: its runtime read the disc; its wizard made Jak
  and Daxter's folder in 317 s and found it up to date when asked again;
  the session run again whole in 66 s, the session at all 167 fingerprints.
- **A folder 0.13's download made,** brought up to date: its `make.txt`
  given `vu0-clamp=normal`, its EE code compiled again (415 of its 436
  files) in 35 s; 600 frames, the session at all 12 fingerprints compared;
  up to date when asked again.

**Found while the logs were read:**

- **A new game's opening writes an empty IOP list.** The opening's run is
  given `-iop-functions-ran` (`wizard/opening.cpp`), but none of the game's
  IOP code is compiled when the opening runs it: it is interpreted and
  written down for the compile after (the check's opening, Jak and Daxter's:
  `iop-capture.toml` 898,034 bytes, `iop-functions-ran.txt` none). The
  folder's list is then empty, and a new game takes the IOP's order from its
  first session, as a folder brought up to date does. The notes' draft had
  said "the order the game's opening and your sessions ran it"; corrected
  before the draft was made. ADR 0097's records say "sessions" and stand.
- **The `training` part's removal of `count-again.txt`** (`release.ps1`,
  `release.sh`: "A training folder's counts stay what they are") does not
  hold where the update compiles code again: the folder's compile writes the
  file again when the folder was brought up to date and has counts of its
  own (`wizard/remake_main.cpp`, its `compiling` handler). The four timed
  copies and `jak-vut` came out of the part with it; the step above counted
  them again anyway, and no script plays a training folder through its
  launcher, where the file would act. Left as it is.

### Timed (2026-12-23)

Alone on the computer (`build\measure\release-14-time.ps1`, 16:05 UTC to
17:06), ten rounds in turns, against stock PCSX2 v2.9.198 built as its
releases are, with its VU thread on, the compiled games with VU1 on PCSX2's
VU thread (`time-games.ps1 -Rounds 10 -Mark R14`;
`build\release\release-0.14-time.log`). The measurement folders are the
copies counted again and given the IOP's order above, each run by the
release's runtime and by stock PCSX2's:

| Game | Stock PCSX2 (s) | Compiled (s) | Ratio | 0.13's | The session at every fingerprint |
|---|---:|---:|---:|---:|---|
| Jak and Daxter | 35.75 | 32.55 | 0.91 | 0.92 | in 20 of 20 runs |
| Gran Turismo 3 | 18.86 | 18.34 | 0.97 | 0.97 | in 20 of 20 |
| Agent Under Fire | 27.67 | 21.10 | 0.76 | 0.76 | in 0 of 20, as with 0.13: its runs with the VU thread on part from the session |
| Killzone | 34.68 | 31.98 | 0.92 | 0.93 | in 20 of 20 |

- **Next to nothing ran interpreted** in the forty compiled runs: of the
  EE's cycles 1,063 of Jak and Daxter's 41,554,654,904 and 111 of Gran
  Turismo 3's, as in 0.13's timing; 1,053 of Killzone's and 1,065 of Agent
  Under Fire's, each 942 more than in 0.13's (111 and 123). Both games boot
  in PCSX2's default VU0 clamp mode and get their own, None and Extra, only
  when their executable starts: the boot's blocks holding one of VU0's
  instructions, compiled for the game's mode, run interpreted until then,
  102 of them, 942 cycles, as ADR 0097 found for Killzone.
- **Both sides took 1.6 to 5.1% longer than in 0.13's timing** (stock
  PCSX2's Jak and Daxter 35.75 s where 34.03 s; the compiled game 32.55 s
  where 31.30 s): only runs made in turns are compared. The ratios moved by
  a hundredth or none (Jak and Daxter's and Killzone's down by one); ADR
  0097's comparison with 0.13, in turns, is the measure of the change.
- **Inside WSL** (`release.sh --parts stock,time --rounds 10`,
  `build\wsl\release-0.14-time.log`, 16:50 to 17:06 UTC): Jak and Daxter
  34.67 s where stock PCSX2 took 37.50 s, 0.92 (0.13's: 0.94), every run
  the session at every one of its 167 fingerprints. The tenth round was
  faster on both sides (33.52 s and 36.51 s).

### The notes, the draft, and published (2026-12-23)

- **The notes,** `build\release\notes-0.14.md`, were written from 0.13's and
  these records: compiled games using less of the processor, with ADR
  0097's figures, held to 0.13's runtime in turns; compiled games still
  taking less time than stock PCSX2, with the four ratios and WSL's, a
  ratio moving by a hundredth or two from one release's timing to the next
  not read as a change; a game made earlier compiling its EE code again
  once, learning again after its next session, and laying out its IOP code
  at the end of its first; a known limit for a VU0 clamp mode changed by
  hand; the GS thread's wait no longer said to be as PCSX2's own (ADR 0096).
- **The draft,** a pre-release on `ccda2ad`, was made by `release.ps1
  -Parts draft` (17:10 UTC, `build\release\release-0.14-draft.log`), the
  tree differing from the commit in no file. Read back from GitHub, its two
  files had the SHA-256 of the notes (GitHub's own digests) and its notes
  were the file's text.
- **Put to the maintainer** with the draft: publishing it, 0.13's release
  files, and the records' commit (ADR 0099 has the questions). Their
  answer: "1. Yes 2. Yes 3. Yes".
- **Published** at 17:29:48 UTC by the session (`gh release edit v0.14
  --draft=false`), a pre-release, the tag `v0.14` on `ccda2ad`. Both files
  were fetched without signing in: 117,156,371 and 146,779,284 bytes, with
  the SHA-256 of the notes; GitHub gives them as 112 MB and 140 MB.

### Their folders given 0.14, and what was deleted (2026-12-23)

Done from 17:30 to 17:55 UTC, no game running, the tree differing from
`ccda2ad` in no file:

- **Their PS2Native folders** made again from `ccda2ad`
  (`build\measure\release-14-theirs.ps1`, its log
  `build\release\0.14\theirs-all.log`; `release.ps1 -Parts theirs`, 4 s;
  `release.sh --parts theirs`, 4 s), their game folders as they were. Each
  was then compared with its download file for file, its games and PCSX2's
  patches aside: `build\kit` holds the zip's 497 files and `build/PS2Native`
  inside WSL the tarball's 602 (`build\measure\compare-14-linux.sh`), the
  same bytes (and modes, on Linux), and no other file.
- **Their eleven game folders** given its programs by that folder's wizard
  and checked (`update-games.ps1 -Parts saves,update,remake,check,again`,
  1,353 s; `build\measure\update-games-0.14.log`). They had 0.13's
  programs. Each was given its VU0 clamp mode in its `make.txt`, and its own
  `ps2n-remake --before-play` compiled, of the files of its code 0.14 could
  change, those that came to other code:

| Folder | Its VU0 clamp mode | Its compile | Files that came to other code, of those 0.14 could change | Counts once more after its next session |
|---|---|---:|---:|---|
| 007 – Agent Under Fire | extra | 332 s | 352 of 433 | it has no counts |
| Agent Under Fire | extra | 94 s | 103 of 184 | it has no counts |
| Gran Turismo 3 – A-Spec | normal | 25 s | 42 of 118 | yes |
| Jak 3 | normal | 179 s | 749 of 878 | yes |
| Jak II – Renegade | normal | 60 s | 402 of 490 | yes |
| Killzone | none | 123 s | 80 of 101 | it has no counts |
| Primal | normal | 70 s | 69 of 91 | yes |
| Ratchet & Clank 2 – Going Commando | normal | 177 s | 124 of 150 | yes |
| Resident Evil – Code: Veronica X | normal | 41 s | 68 of 73 | it has no counts |
| Silent Hill 2 – Director's Cut | normal | 98 s | 62 of 92 | it has no counts |
| SSX Tricky | normal | 59 s | 68 of 91 | yes |

- **The checks:** the start of a session of each of the ten that have one,
  run again with the new programs, was the session at 18 of 18
  fingerprints; Resident Evil – Code: Veronica X has no session. Asked
  again, the wizard changed nothing; no memory card changed, and every
  session is there. In the three folders whose mode is not PCSX2's
  default, the boot's 102 blocks holding one of VU0's instructions ran
  interpreted, as in the timing: 007 – Agent Under Fire's check
  interpreted 54,010,502 of the EE's cycles, 942 more than at 0.13's
  update. The six that count once more had it pending since 0.12's update,
  and none has had a session since (their newest are of 2026-11-27 to
  2026-12-17): Jak 3, Jak II and Ratchet & Clank 2 still
  capture again in it the code they load that 0.11 compiled from single
  blocks. Each folder links its IOP module in the order of its next
  session, at that session's end.
- **0.13's release files deleted** on both systems once the folders had
  0.14, after a look at what they held (`build\measure\delete-14.ps1`,
  `delete-14-linux.sh`, their logs beside them): no memory card and no
  session on either system. Inside WSL eight links to the maintainer's BIOS
  dumps, removed as links first, the dumps looked at after and as they
  were; on Windows no link or other reparse point. Deleted: the PS2Native
  folder, the downloads, the `check`, `first-kit` and `from-earlier`
  folders, and on Windows the wizard's pictures (`shots`): 2,079,900,330
  bytes on Windows and 3,426,441,998 inside WSL. Kept: the logs, and inside
  WSL the pace record (`check-pace.txt`).
- **The copies of ADR 0097 deleted:** in `build\measure\vi97` the games'
  copies, the training folders' copies, the PS2Native folder and the kit,
  the runs' runtimes, the runtimes put aside, the trial recompiler, the
  module sets the end-to-end checks put aside and their working folder
  (`games`, `training`, `PS2Native`, `kit97`, `runs`, `runtimes`, `recomp-guess`,
  `e2e\saved-clean`, `e2e\saved-relink`, `e2e\work`, `saved-clean-kz-pc`),
  59,587,669,095 bytes. No link or other reparse point among them; the 376
  memory cards and 56 session folders they held were copies of the
  maintainer's and of the training folders'. Kept: its scripts, logs and
  notes at its top and in `logs`, the compilers' output (`warn97`), the
  profiles, the pictures, `c-files`, `onefile` and the sources put aside
  (`saved-*`): 205.8 MB. The maintainer's 74 memory cards in
  `build\kit\games`, hashed before and after, were the same bytes.
  61,859,307,520 bytes of C: were freed in all.

### The website and the README (2026-12-23)

- **The page** (`docs/index.html`) and **the README** moved to 0.14: the
  download section's title, date, lead (less CPU time during compiled play
  in five games), files, SHA-256 and links; every game made earlier
  compiling once more before its next launch; the replay table's seconds,
  date and time saved (24%, 9%, 8%, 3%), the method's version and WSL 2's
  seconds; the speed chart's bars of 0.13 made 0.14's (0.91, 0.97, 0.76,
  0.92) with their seconds and its note; the version in the pipeline, the
  metadata and both calls to action; the date at the foot.
  `docs/site/README.md` says where each comes from.
