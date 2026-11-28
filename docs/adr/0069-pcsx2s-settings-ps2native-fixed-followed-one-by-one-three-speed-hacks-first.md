# ADR 0069: PCSX2's settings that PS2Native fixed, made changeable one by one; three speed hacks first

- Date: 2026-11-28
- Status: accepted (the maintainer's words, below). The first step built,
  checked, committed and pushed at their word (`ccedf6e`); the second, the
  settings probably followed already, likewise, at their word too; neither in
  a release. The third, the rounding and clamping modes and the game fixes of
  the processors, at their word.

## Context

- **The wizard shows every setting of PCSX2's that applies to a game** (ADR
  0032). Those that change how the PS2's processors are emulated, and a few
  the runtime decides itself, are shown greyed out, "Fixed by PS2Native", and
  the runtime refuses a game's settings file that sets one
  (`host/game_settings.h`). ADR 0032, decision 2: "One becomes changeable when
  PS2Native follows it and it has been checked against PCSX2, as the EE
  overclock was (G17)." Two were changeable so: the EE overclock, checked
  before the wizard was (G17), and VU1 on PCSX2's VU thread since (ADR 0051).
- **About forty settings were still fixed.** Some PS2Native has carried out
  as PCSX2's recompilers do, at every value, from the start, and they were
  never checked at any but their default. Others it follows only in part, or
  not at all. PCSX2's own game database sets several of them for a game
  (below).

## Decision

The maintainer's words, on 2026-11-28:

> From what I remember, some of the hacks/settings (from PCSX2) aren't yet all
> supported by ps2n. Let's work on them, maybe start with the most simple
> one(s)?

How they were read:

- **"The hacks/settings ... aren't yet all supported":** the settings the
  wizard holds fixed and the runtime refuses (ADR 0032, decision 2).
- **"Let's work on them":** each made changeable, one step at a time, once
  PS2Native follows it and it has been checked against PCSX2 at its other
  values, as ADR 0032 has it.
- **"Start with the most simple one(s)":** first those PS2Native already
  carries out as PCSX2's recompilers carry them out, where only the check was
  missing. Three speed hacks are such:
  - **INTC spin detection** (`EmuCore/Speedhacks/IntcStat`, on by default): a
    read of the interrupt controller's status register lets time pass to the
    next event. It lives in PCSX2's core, in the handler of that register,
    which PS2Native's compiled and interpreted code read it through.
  - **Wait loop detection** (`WaitLoop`, on by default): an idle loop, and a
    timeout loop, let time pass instead of running. PS2Native's EE, compiled
    code and interpreter alike, and its IOP read the setting while they run
    (`ps2n/waitloop.h`).
  - **EE cycle skipping** (`EECycleSkip`, 0 by default, 1 to 3): at the end of
    every micro program, the EE's clock moves on by one to three times the
    program's cycles, at most 3,000 of them. PS2Native's VU provider does at
    the end of a program what PCSX2's VU recompiler does there
    (`mVUcleanUp`).

## What the session chose within it, for the maintainer to decide otherwise

- **Those three first, together.** Each was checked on its own (below).
- **A test can run both sides at any setting of PCSX2's:** `ps2n-host
  -pcsx2-setting <section>/<key>=<value>`, as PCSX2's settings file names it
  (`game.ps1 -Pcsx2Setting`, `PCSX2_SETTINGS` in the test driver). One option
  for every setting rather than one of its own each, as `-ee-cycle-rate` is,
  so that the steps after this one need none. It cannot change what the host
  sets itself, which its own options say (the providers, the EE cycle rate,
  VU1's thread, the clock, the sound, the log): a run that tries is refused. A
  session played with such a setting keeps it, and is run again with it.
- **Checked as the EE overclock was (G17):** every program of PS2Native's own
  and every ps2sdk program, compared with stock PCSX2 at every sync point, both
  runs at the setting: wait loop detection off, INTC spin detection off, and EE
  cycle skipping at 1, 2 and 3 (`same-as-stock-no-waitloop`,
  `-no-intcspin`, `-eeskip1` to `-eeskip3`); and the seven console-recorded
  programs of the VUs at EE cycle skipping 3, since micro programs are what
  that setting acts on.
- **A new test program,** `tests/programs/intcspin.s`: none of the others
  spins on the interrupt controller's status register, so none showed whether
  INTC spin detection was followed. It waits for four vertical blanks reading
  the register, counting the reads, and four more in an idle loop that does
  nothing else. Under PCSX2's own interpreter its count differs, and it is
  listed so, with why (below).
- **No run changes at the defaults.** The three settings were followed at
  their defaults before, and are by the same code.

## Built and checked the same day

docs/app-log.md, "Three of PCSX2's speed hacks made changeable (ADR 0069)",
has the detail.

- **Every comparison at the three settings passes:** each test program is
  the stock run at every sync point with wait loop detection off, with INTC
  spin detection off, and with EE cycle skipping at 1, 2 and 3, both runs at
  the setting.
- **Each setting changes the runs it is checked on.** PCSX2 warns of it in the
  log of both runs. With it, stock PCSX2 prints most of a program's lines at
  other cycles than at the defaults: wait loop detection off, nearly all of
  them; INTC spin detection off, all from the GS's start on; EE cycle skipping,
  those after a micro program, and none of a program that runs none. Over
  four blanks `intcspin` reads the register 29,963 times under PCSX2's
  recompiler and 3,900,441 times with INTC spin detection off; PS2Native, the
  same both times.
- **Under PCSX2's own interpreter,** `intcspin` reads it 3,057,389 times: that
  interpreter makes an event test at every branch, so INTC spin detection
  never acts in a loop of a few instructions. The program is listed as
  differing there, with why, as `timeout` is, whose timeout loop only PCSX2's
  recompiler skips. PS2Native follows the recompiler (ADR 0011).
- **On a game,** as the overclock was checked: the first 3,000 frames of a
  session of Killzone, by stock PCSX2 and by the compiled game, both at the
  setting, are the same at every sync point, registers too, with each of the
  three, and leave the sound hardware alike. At another setting than the
  session's own the game parts from the session written down, at frame 50 or
  400: time passes otherwise.
- **The runtime** plays a game whose own settings file sets the three, and
  still refuses one that sets a setting that stays fixed.
- **Every test passes,** none skipped: 639 in the development trees on
  Windows and inside WSL, 637 (Windows) and 636 (Linux) in the module trees,
  where three comparisons are disabled as before.
- **Not seen on a screen:** the wizard's pages. Its settings window is opened
  from one of its steps, which a script does not reach; the change is the
  three names taken out of the list of what it greys out.

## The settings still fixed, by what each would take

What the session found while choosing, for the order of the steps after
this one. PCSX2's game database (`GameIndex.yaml`, as pinned) sets some of
them for a game; the number of its games each is set for is given where it
is.

1. **Probably followed already, to be checked as these three were** (done in
   the second step, below): Instant VU1 off (76 games): PCSX2's core then runs
   VU1 a stretch at a time, through the same calls into PS2Native's VU
   provider. The game fixes that live in PCSX2's core, not in what PS2Native
   carries out: the EE timing hack (289 games), the software renderer for
   films (195), the internal frame-rate detection (142), instant DMA (137), the
   GIF and VIF FIFOs (25, 24), the VIF1 stall (24), the OPH flag (15), DMA busy
   (5). Fast memory access, which changes speed, not results.
2. **Followed in PS2Native's own semantics, checked in part by its
   self-test:** the game fixes of the VUs and the FPU that PS2Native already
   applies where the database gives them: VU XGKick sync (115), the I-bit
   (34), VU add/sub (25), VU sync (25), VU overflow (7), FPU multiply (7), full
   VU0 sync (3). The rounding and clamping modes, which the runtime reads as
   it runs: the self-test has the VUs at the clamping modes None and Normal
   only, where the database gives others to many games (VU clamping
   "Extra+Preserve Sign" to 241 games, "Extra" to 114; the EE's rounding
   "Nearest" to 131).
3. **Followed in part:** the microVU flag hack off (77 games): the EE's
   compiled code was decided with it on, so with it off those blocks run
   interpreted, and a game folder's own compile does not compile them for it
   yet.
4. **Not followed:** the EE FPU's clamping mode "Full" (158 games): PCSX2
   carries it out with an FPU recompiler of its own (`x86/iFPUd.cpp`), which
   PS2Native's FPU semantics do not reproduce, so with it none of the game's
   compiled EE code runs: the EE's code is all interpreted, its FPU
   instructions by PCSX2's interpreter functions. The MPEG skip (5 games) and
   the Goemon TLB hack (1), which live in PCSX2's EE recompiler.
5. **To stay fixed:** PCSX2's recompilers switched off, which would put its
   interpreters in PS2Native's place; the pause on a TLB miss, for debugging;
   the save states, which PS2Native does not have; PINE, through which other
   programs read and write a game's memory; the game fixes and the patches
   switched off as a whole. The console's clock set by hand is the runtime's
   own matter, not the processors': it could be followed by the window alone.

## Consequences

- **The wizard lets the three be changed** for a game, on PCSX2's own pages
  (Advanced: wait loop detection, INTC spin detection; Emulation: EE cycle
  skipping), and the runtime plays a game whose settings file sets them.
- **Folders made before** keep refusing a settings file that sets them until
  they are given programs made from a commit that has this.
- **83 tests more:** 639 in the development trees, 637 and 636 in the module
  trees, where 556, 554 and 553.
- **Nothing was timed.** At the defaults nothing a game runs changes; at
  another value a game spends its time as stock PCSX2 does at it.

## The maintainer's answers

The session put three things to them, each with its recommendation:

1. Commit and push. Recommended: yes.
2. Give their game folders these programs now. Recommended: not yet. PCSX2's
   database turns none of the three on for any game, so their games gain
   nothing from it now; with a later step or the next release. Otherwise now,
   about fifteen minutes.
3. What next. Recommended: the first group of "The settings still fixed",
   those probably followed already, checked as these three were: the next
   simplest. Otherwise the EE FPU's "Full" clamping mode, which matters most
   for other games but is much more work.

Their answers, the same day:

> 1. Yes
> 2. Nah
> 3  ok agreed

How they were read:

- **Committed and pushed** (`ccedf6e`).
- **Their game folders keep their programs** until a later step or the next
  release brings these.
- **The next step is the first group:** Instant VU1 off, the game fixes that
  live in PCSX2's core, and fast memory access, each followed where it is not
  and checked against stock PCSX2 at its other values, then made changeable.

## The second step: Instant VU1, fast memory access, and the game fixes of PCSX2's core (2026-11-28)

At their "3  ok agreed". Each was found followed already, by reading where
PCSX2 carries it out and what PS2Native does there:

- **Instant VU1 off** (`EmuCore/Speedhacks/vu1Instant`, on by default; off in
  PCSX2's database for 76 games): PCSX2's core then runs VU1 a stretch at a
  time as the EE's time passes (`vu1ExecMicro`, `BaseVUmicroCPU::ExecuteBlock`),
  through the same call into PS2Native's VU provider that VU0's programs
  always get (`Execute` with a number of cycles).
- **Fast memory access off** (`EmuCore/CPU/Recompiler/EnableFastmem`):
  PCSX2's recompiler then reads and writes memory through its tables, never
  directly, so no access faults and no block is thrown away for one.
  PS2Native's EE follows those faults where the setting is on, and reads it
  each time (`FastmemFault`).
- **The game fixes PCSX2's core carries out itself:** the EE timing hack (it
  moves the DMA's events, `CPU_INT`), instant DMA, DMA busy, the GIF FIFO, the
  VIF FIFO, the VIF1 stall and the OPH flag (in the core's DMA, GIF and VIF,
  and in the handlers of their registers); the software renderer for films
  and the internal frame rate (the picture alone). PS2Native's providers
  schedule no event and move no data of their own: they call the core's
  functions for it, and read and write its registers through its handlers.

What the session chose within it, for the maintainer to decide otherwise:

- **The settings in sections otherwise fixed** are listed apart
  (`ps2n::game::kChangeableKeys`): fast memory access, and the nine game
  fixes. The wizard leaves their boxes and their values in a game's file alone;
  the runtime does not refuse them. The game fixes of the processors
  PS2Native carries out stay fixed.
- **One comparison for each setting,** for every program of PS2Native's own and
  of ps2sdk (`same-as-stock-no-vu1instant`, `-no-fastmem`, `-fix-eetiming` and
  the like), and for the console-recorded programs it acts on: the VU and VIF
  programs with Instant VU1 off, the DMA programs with each fix of the DMA,
  GIF, VIF and timing. The two fixes of the picture alone have none: with no
  picture drawn, nothing they do shows; they were checked on a game drawn
  with a hardware renderer.
- **A new program,** `tests/programs/gifstat.s`, reads the GIF's status
  register: no other program does, so none showed whether the OPH flag fix was
  followed.

Checked the same day (docs/app-log.md, "The second step"):

- **Every new comparison passes:** each program is the stock run at every
  sync point with each of the nine settings, both runs alike.
- **Each setting changes the runs it is checked on,** but the two of the
  picture: the EE timing hack, instant DMA, DMA busy, the VIF FIFO, the VIF1
  stall and fast memory access move lines the programs print; Instant VU1 off
  and the GIF FIFO change VU1's registers at thousands of sync points of the
  ps2sdk VU program without moving a line; the OPH flag fix changes what
  `gifstat` reads (`07030507` where `00000000`), under PCSX2's recompiler and
  PS2Native alike.
- **On a game:** the first 3,000 frames of the session of Killzone, drawn with
  a hardware renderer, by stock PCSX2 and compiled at each of the eleven, are
  the same at every sync point, registers too. With five of them the game
  parts from the session written down (Instant VU1 off, fast memory access
  off, the EE timing hack, instant DMA, the OPH flag): they act on it.
- **The runtime** plays a game whose settings file sets the eleven, and
  refuses one that sets what stays fixed in the same sections (`EnableEE`,
  `VuAddSubHack`), naming those alone.
- **Every test passes,** none skipped: 871 in the development trees on
  Windows and inside WSL, 861 (Windows) and 860 (Linux) in the module trees,
  where 11 comparisons are disabled (`dma/vif/stcycl`'s, eight of them new).
- **The wizard lets the eleven be changed** for a game; their folders get it
  with the programs of a later commit, as with the first step.

The session put two things to them, each with its recommendation:

1. Commit and push the second step. Recommended: yes.
2. What next. Recommended: the rounding and clamping modes, and the game
   fixes of the processors PS2Native carries out (the second group of "The
   settings still fixed"), which the runtime reads as it runs but the
   self-test checks in part only; some may need putting right, so a bigger
   step. Otherwise the EE FPU's "Full" clamping mode, which matters most for
   other games but is work of its own.

Their answers, the same day:

> 1. Yes
> 2. Ok

How they were read:

- **The second step committed and pushed.**
- **The third step is the second group:** the rounding and clamping modes of
  the EE's FPU and of the VUs, and the game fixes of the VUs and the FPU,
  each checked against PCSX2 at its other values, put right where PS2Native
  is not PCSX2's run, and then made changeable.
