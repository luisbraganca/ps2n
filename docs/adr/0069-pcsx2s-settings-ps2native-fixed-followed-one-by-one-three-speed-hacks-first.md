# ADR 0069: PCSX2's settings that PS2Native fixed, made changeable one by one; three speed hacks first

- Date: 2026-11-28
- Status: accepted (the maintainer's words, below). The first step built,
  checked, committed and pushed at their word (`ccedf6e`); the second, the
  settings probably followed already, likewise, at their word too. The third,
  the rounding and clamping modes and the game fixes of
  the processors, at their word: built and checked on 2026-11-29, the EE
  FPU's clamping mode and three game fixes left fixed, committed and pushed
  at their word. The fourth, the VU XGKick sync fix, at their word: built and
  checked on 2026-11-29, committed and pushed at their word. The fifth, the
  microVU flag hack off, at their word: built and checked the same day,
  committed and pushed at their word, their game folders given its programs
  at their word the same day. The sixth, the full VU0 sync and the MPEG
  skip, at their word: built and checked the same day, committed and pushed
  at their word. The seventh, the EE FPU's clamping mode Full, at their word:
  built and checked on 2026-11-30, committed at their word. All seven are in
  0.6 (ADR 0071).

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
   applies where the database gives them: the I-bit (34), VU add/sub (25), VU
   sync (25), VU overflow (7), FPU multiply (7), full VU0 sync (3). The
   rounding and clamping modes, which the runtime reads as it runs: the
   self-test has the VUs at the clamping modes None and Normal only, where the
   database gives others to many games (VU clamping "Extra+Preserve Sign" to
   241 games, "Extra" to 114; the EE's rounding "Nearest" to 131). (This list
   first had the VU XGKick sync (115) too. It belongs under 4: PS2Native's VU
   provider makes no plan for VU1's blocks with it, and a program that
   reaches one stops the run with an error that names it; the third step
   found it so.)
3. **Followed in part:** the microVU flag hack off (77 games): the EE's
   compiled code was decided with it on, so with it off those blocks run
   interpreted, and a game folder's own compile does not compile them for it
   yet.
4. **Not followed:** the EE FPU's clamping mode "Full" (158 games): PCSX2
   carries it out with an FPU recompiler of its own (`x86/iFPUd.cpp`), which
   PS2Native's FPU semantics do not reproduce, so with it none of the game's
   compiled EE code runs: the EE's code is all interpreted, its FPU
   instructions by PCSX2's interpreter functions. The MPEG skip (5 games) and
   the Goemon TLB hack (1), which live in PCSX2's EE recompiler. The VU
   XGKick sync (115 games): PS2Native's VU provider carries out none of VU1's
   blocks with it (`docs/execution-model.md`, "What is not carried out").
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
  with a hardware renderer. (Corrected on 2026-11-29: the runs on Killzone
  below had PCSX2's null renderer, which draws nothing, though it opens a
  Direct3D 12 device; with it neither fix acts. They were run with Direct3D 12
  in the third step: the films fix switched the renderer three times on both
  sides, and both runs were the same at every sync point.)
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
- **On a game:** the first 3,000 frames of the session of Killzone, with
  PCSX2's null renderer (this said "drawn with a hardware renderer" until
  2026-11-29: the runs open a Direct3D 12 device, but draw nothing), by stock
  PCSX2 and compiled at each of the eleven, are the same at every sync point,
  registers too. With five of them the game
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

## The third step: the rounding modes, the VUs' clamping modes, five game fixes (2026-11-29)

At their "2. Ok". Where PCSX2 carries each out, and what PS2Native does there:

- **The rounding modes** (`EmuCore/CPU`: `FPU.Roundmode`, the EE FPU's,
  towards zero by default; `FPUDiv.Roundmode`, its division's, to the
  nearest; `VU0.Roundmode` and `VU1.Roundmode`, towards zero). PCSX2's
  database gives the EE's to the nearest to 131 games, Primal and SSX Tricky
  among them. The core sets the host's rounding to the EE's when the machine
  starts, the recompiler sets the division's where it divides, and microVU
  the VU's on its way into a micro program. PS2Native's compiled code and its
  steps compute under the same.
- **The clamping modes** (`EmuCore/CPU/Recompiler`): the EE FPU's (None,
  Normal, Extra + Preserve Sign, Full) and each VU's (None, Normal, Extra,
  Extra + Preserve Sign). PS2Native's semantics read them as they run.
- **The game fixes of the VUs and the FPU:** FPU multiply, VU add/sub, the
  I-bit, VU overflow, VU sync, VU XGKick sync, full VU0 sync.

Held to PCSX2 at their other values, what did not agree was put right where
it could be:

- **The micro code in the VUs' Extra clamping modes.** The self-test now runs
  its random micro programs in those modes, with a third of the floats NaN,
  and in the other settings of this step (below). In those two modes 191 to
  246 of each VU's 2,000 programs differed from microVU at first; in every
  other new setting none did. microVU clamps the operands of its arithmetic
  in the host registers that hold them, and two of those are the registers it
  caches a register in: ACC's, for MADD's addition, and the divisor's, where
  a DIV divides by its x component. What it holds there stays clamped for the
  instructions after, and goes back to the register where it is written back.
  PS2Native's planner now follows which host register holds them, and steps
  of its own clamp the machine's register so, putting back what it held where
  microVU lets the host register go without writing it (`ClampVf`, `HoldVf`,
  `UnholdVf`, numbered after the others, so that every plan made before keeps
  its key; docs/execution-model.md). Where a DIV's divisor compares equal to
  zero, as a denormal does, microVU does not divide and does not clamp it; nor
  does it clamp a register it loaded from VF00, which the EFU's reciprocals
  compute in: followed too. Every setting now agrees with microVU in all
  2,000 programs of each VU. Agent Under Fire is played in Extra (PCSX2's
  database), so this reaches its runs where a register so held holds what a
  clamp changes.
- **The VU add/sub fix in a module.** Micro code compiled with it calls a
  function of the runtime's that a module cannot import (`TriAceAdd`): the
  module tree's `ps2n-vu.dll` did not link, and on Linux `ps2n-vu.so` did not
  load, once the self-test's programs with the fix were compiled. It was so
  before this step for a game whose micro code runs with the fix, which
  PCSX2's database gives 25 games, none of the maintainer's: its folder's
  micro code would not have linked. The function is inline now, in the header
  the micro code is compiled with.

What stays fixed, and why (the session's choices, for the maintainer to
decide otherwise):

- **The EE FPU's clamping mode.** In its modes None and Extra + Preserve
  Sign, what PCSX2's recompiler computes depends on which of the FPU's
  registers its allocator holds in host registers at an instruction: with
  None, which of two NaNs a multiplication or addition gives; with Extra +
  Preserve Sign, a source register it clamps where it holds it stays clamped
  for the instructions after. PS2Native computes each instruction on its own.
  The console-recorded `cpu/ee_fpu/muldiv` showed both, on Windows and inside
  WSL: its run is not the stock run with either. Following them would take a
  model of PCSX2's register allocation for the EE, which PS2Native does not
  have. PCSX2's database gives None to 8 games and Extra + Preserve Sign to
  100, none of the maintainer's: those already ran with the difference, now
  listed in the execution model's "What is not reproduced". Full stays not
  followed.
- **The VU XGKick sync fix** (115 games of the database): PS2Native's VU
  provider carries out none of VU1's blocks with it, and a program that
  reaches one stops the run with an error that names it. The list above had
  it among the fixes PS2Native applies; corrected.
- **The full VU0 sync fix** (3 games): the game's compiled code is made for
  it as PCSX2's database gives it (ADR 0046), as for the microVU flag hack
  (the list's third group).

Made changeable (`kChangeableKeys`): the four rounding modes, VU0's and VU1's
clamping modes (three keys each), and the fixes FPU multiply, VU add/sub,
I-bit, VU overflow and VU sync. Of the seven boxes for the rounding and
clamping modes the wizard greys out the EE's clamping mode alone, and four of
the eighteen game fixes. Modules compiled before keep working with this
runtime: where a block's plan changed (in the Extra modes), the block is
interpreted until a folder's own compile makes it again. (That takes a
session played first, which writes the block down, as the seventh step
found.)

Also the session's choices:

- **The VU sync fix made changeable,** though PS2Native keeps
  `nextBlockCycles` alone (ADR 0056): with the fix a run may differ from
  stock PCSX2 before a COP2 instruction, where stock PCSX2's own run depends
  on where the system put its memory. On Gran Turismo 3 it did not.
- **VU0's clamping modes Extra made changeable too,** though in EE code
  microVU keeps VF registers in host registers from one COP2 instruction to
  the next, and an operand it clamps in place there stays clamped for the
  instructions after, which PS2Native does not follow (the execution model's
  "What is not reproduced", since Phase 3). It is the same kind of difference
  as the EE FPU's, but no comparison showed it, nor did Agent Under Fire,
  played in Extra. Otherwise VU0's clamping mode stays fixed too.
- **The comparisons.** Three of the rounding modes, each with the EE FPU's,
  its division's and both VUs' together (`same-as-stock-round-nearest`,
  `-round-down`, `-round-up`), the VUs' three other clamping modes
  (`-clamp-none`, `-clamp-extra`, `-clamp-extrasign`) and the five fixes
  (`-fix-fpumul`, `-fix-vuaddsub`, `-fix-ibit`, `-fix-vuoverflow`,
  `-fix-vusync`), for every program of PS2Native's own and of ps2sdk; for
  the console-recorded VU programs each but the VU sync fix, and for the
  FPU's that compute the rounding modes and the FPU multiply fix. Not the VU
  sync fix on the console-recorded VU programs: where it acts on them, the
  stock run they would be held to depends on where the system put PCSX2's
  memory (on Windows four of them parted from it, inside WSL two, each
  printing what stock PCSX2 printed). Not `cpu/ee_fpu/arithmetic`, whose run
  parts from the stock run in any mode (ABS.S, NEG.S, MAX.S and MIN.S follow
  the console): the self-test holds each of its instructions to the
  recompiler in each mode instead.
- **The self-test's new settings:** for the micro programs, the clamping
  modes Normal, Extra and Extra + Preserve Sign with a third of the floats
  NaN, Normal rounding to the nearest, down and up, and Normal with the VU
  add/sub, VU overflow and VU sync fixes, each with random programs of its
  own; for the FPU's and VU0's instructions in EE code, the other rounding
  modes, the division's, and the FPU multiply fix on the operands it gives a
  product of its own for.

Checked the same night (docs/app-log.md, "The third step"):

- **The self-test:** every setting agrees with microVU in all 2,000 micro
  programs of each VU; the FPU's and VU0's instructions agree with PCSX2's
  recompiler in each rounding mode.
- **Every new comparison passes:** 233 on Windows and inside WSL.
- **Each setting changes the runs it is checked on,** but three fixes, whose
  operands the programs do not reach: the rounding modes change what the FPU's
  and VU's programs print; the VUs' Extra modes what `vu/lower/efu` prints;
  the VU add/sub fix a line of `vu/games/triace`; the VU sync fix when lines
  are printed.
- **On games,** the module tree with the measurement folders' modules, by
  stock PCSX2 and compiled, both at the setting: the first 3,000 frames of
  Agent Under Fire's session with every VU block interpreted, and of Gran
  Turismo 3's at each of the eleven settings, are the same at every sync
  point, registers too. So are whole sessions: Agent Under Fire's 82,844
  frames with every VU block interpreted (81 of its 251 VU1 blocks with a
  register clamped or held by the new steps), and Gran Turismo 3's 13,582
  frames with the VUs in Extra, drawn with Direct3D 12. With PCSX2's null
  renderer that session does not get through on either side: both stop at an
  assertion of PCSX2's in `GSState::IsCoverageAlphaSupported` ("Not
  implemented"), which only its hardware and software renderers override.
- **The second step's two fixes of the picture,** run with Direct3D 12 on
  Killzone's first 3,000 frames: the films fix switched the renderer three
  times on both sides, and both runs, as the internal frame rate fix's, are
  the same at every sync point (the correction above).
- **The runtime** plays a game whose own settings file sets everything this
  step made changeable, and refuses one that sets what stays fixed, naming
  those alone.
- **Every test passes,** none skipped: 1,104 in the development trees on
  Windows and inside WSL, 1,094 (Windows) and 1,093 (Linux) in the module
  trees, where the same 11 comparisons are disabled as before.
- **Not seen on a screen:** the wizard's pages, as before.

The session put three things to them, each with its recommendation:

1. Commit and push the third step. Recommended: yes.
2. Give their game folders these programs now. Recommended: not yet. Their
   games' settings do not change; Agent Under Fire's runs change only where a
   held register holds what a clamp changes, and its whole session with the
   new code was the stock run and the session. With the next release.
3. What next. Recommended: the VU XGKick sync fix, which PCSX2's database
   gives 115 games that do not run with PS2Native at all now. Otherwise the
   EE FPU's clamping modes, which would take a model of PCSX2's register
   allocation for the EE, a step of its own and a big one; or the third group
   (the microVU flag hack off, the full VU0 sync), which a game's own compile
   would have to make its code for.

Their answers, the same night:

> 1. Yes
> 2. No
> 3. Ok

How they were read:

- **The third step committed and pushed.**
- **Their game folders keep their programs,** as recommended, until the next
  release brings these.
- **The fourth step is the VU XGKick sync fix:** carried out in PS2Native's
  VU provider as microVU carries it out (VU1's GIF transfer made a stretch at
  a time as the program runs), checked against PCSX2, then made changeable.

## The fourth step: the VU XGKick sync fix (2026-11-29)

At their "3. Ok". PCSX2's database gives the fix to 115 games, which did not
run with PS2Native at all: its VU provider made no plan for VU1's blocks with
it.

What microVU does with it (`x86/microVU_Lower.inl`, `microVU_Compile.inl`,
`microVU_Branch.inl`), and PS2Native now does the same:

- **Without the fix** an XGKICK's GIF transfer is made whole at once, where
  the analysis says. **With it** the transfer is made a stretch at a time as
  the program's cycles pass: the XGKICK begins it in VU1's registers
  (`xgkickaddr`, `xgkickcyclecount` and the rest), before each pair that ends
  a stretch of cycles (the analysis's `kickcycles`: a store, a block's last
  pair) the cycles since are given to it and as much is sent as they allow
  (`mVU_XGKICK_SYNC`, `_vuXGKICKTransfermVU`), and the next XGKICK and the
  end of the program send what is left, adding to VU1's cycles. New steps,
  `XgkickSync` and `XgkickStart`, do it at the same places, the host
  registers a call may change emptied first as microVU empties them; the
  runtime does it where a program ends. The transfer is PCSX2's own
  function, which PS2Native's runtime gives a module (`XgkickTransfer`,
  `XgkickBegin`).
- **Two things microVU does at a T bit with the fix,** found by a new mode
  of the self-test, where 310 of 2,000 programs differed at first. microVU
  compiles a T bit's end in a branch taken only where the program ends
  there, and with the pair after the T bit as its current one:
  - it sets that pair's `kickcycles` to 99, so where the program goes on,
    the transfer is given 99 cycles before it;
  - its flush of the transfer empties the host registers a call may change,
    writing back what they held only where the program ends. Where it goes
    on, what they held and had not written back is lost: the register keeps
    the value it had before.

  PS2Native follows both. A step writes a result into the machine's
  register at once, so in a block with such a T bit the value a register
  had is kept at its first write not yet written back (`SaveVf`, `SaveVi`)
  and put back after the T bit where microVU loses it (`RestoreVf`,
  `RestoreVi`). Which host registers a call may change differs between
  Windows and Linux, as in microVU.
- **The self-test's new mode:** VU1's programs with XGKICKs, data memory
  holding a GIF packet at every quadword (a tag and up to three quadwords of
  PACKED writes to NOP, its end of packet three times in four), no VF
  register stored into it and integers only into the first two components
  of a quadword, so that whatever an XGKICK finds sends the GS nothing that
  draws; the transfer's registers compared with the rest. All 2,000 programs
  agree with microVU.
- **Not reproduced, inside WSL:** two of those programs differed in TPC
  alone, where a branch in a branch's delay slot ends the program at an E
  bit while a transfer is on its way. microVU stores a host register in TPC
  there after the transfer's flush has called PCSX2's function with its
  argument in that register (`normJumpCompile`), and on Linux the function
  leaves in it what the last function it calls leaves, as PCSX2's build
  compiles them. On Windows that register carries the clip flag after the
  call, fix or not, as PS2Native already had it. Listed in the execution
  model's "What is not reproduced"; the self-test's mode leaves branches in
  delay slots out.

Made changeable: `XgKickHack`. The wizard greys out three of the eighteen
game fixes now: the full VU0 sync, the MPEG skip and the Goemon TLB fix.

The session's choices, for the maintainer to decide otherwise:

- **The module version stays 7.** A module compiled with the fix imports two
  functions of the runtime's more (`XgkickTransfer`, `XgkickBegin`), which an
  older runtime lacks, and the fix's plans have steps an older one does not
  know; a game's folder carries its runtime with its modules, and the
  version, which guards the layout of what both share, is not what tells
  those apart. Modules compiled before load and run as before.
- **The comparisons:** `same-as-stock-fix-xgkick` for every program of
  PS2Native's own and of ps2sdk, and for the console-recorded VU programs.
- **Games:** four whole sessions with the fix forced on both sides, though
  none of the four has it in PCSX2's database: the only way to hold real
  games' transfers to stock PCSX2 here.

Checked the same day (docs/app-log.md, "The fourth step"):

- **The self-test:** every setting of both VUs agrees with microVU in all
  2,000 micro programs, the new mode among them.
- **Every new comparison passes,** and the fix changes no line the
  console-recorded VU programs and ps2sdk's print, nor when they print it.
- **Four whole sessions,** by stock PCSX2 and compiled, both with the fix,
  the measurement folders' modules (compiled without it, so VU1's blocks the
  fix changes ran interpreted): Killzone's, Gran Turismo 3's and Agent Under
  Fire's are the same as the stock run at every sync point, registers too,
  and the session at every fingerprint. Jak and Daxter's is at the stock
  run's place and time at every one of its 156,469,326 sync points and the
  session at all 528 fingerprints; VU0's registers differ at 8,766,857 of
  them and the general registers at 2. Run whole without the fix, the
  session differs from stock PCSX2 the same way at the same sync points: not
  the fix's (below).
- **The runtime** plays a game whose own settings file sets the fix.
- **Every test passes,** none skipped: 1,125 in the development trees on
  Windows and inside WSL, 1,115 (Windows) and 1,114 (Linux) in the module
  trees, where the same 11 comparisons are disabled as before.
- **Not seen on a screen:** the wizard's pages, as before.

### Found on the way: Jak and Daxter's registers, at every setting

Jak and Daxter's whole session had not been held to stock PCSX2 sync point
by sync point before. A trial runtime, not kept, wrote the registers at each
instruction between the last sync point that was the same and the first
that was not, where each kind of difference begins, and found three causes,
each listed in the execution model's "What is not reproduced":

- **VU0's status register in microVU's own layout at a block's end,** the
  first difference, at sync point 1,428,398; all but 181 of VU0's sync
  points go with the flag hack (below). The sticky flags 0xC2
  here, as the console keeps them, 0x82 under stock PCSX2. With its mVU flag
  hack, PCSX2's EE recompiler keeps the register between a block's VU0
  instructions in a layout of its own and brings it back to the console's at
  the block's last instruction that writes the flags (`COP2FlagHackPass`,
  `x86/iR5900Analysis.cpp`). In one block of the game's code that
  instruction is in the delay slot of the branch-likely that ends the block;
  where the branch is not taken the delay slot is not carried out, the block
  ends with the register in microVU's layout, and the next block converts it
  again as though it were in the console's, which leaves the sticky flags
  wrong. Worked by hand from the two blocks' words, that gives the stock
  run's value. PS2Native keeps the console's layout throughout (since step
  G7). New: the execution model listed the layout as not reproduced only
  where VU0 runs a micro program between two such instructions. With the
  flag hack off on both sides, the session differs in VU0's registers at 181
  sync points.
- **Two NaNs added in VU0's macro mode,** the first of those 181: a VMADDz
  whose accumulator and product are both NaN, the game's data taken for
  floats, leaves VF05 the accumulator's NaN under stock PCSX2 and the
  product's here. Which of two NaNs x86 gives depends on which host
  registers hold them, the EE recompiler's, which compiled code does not
  have: listed since Phase 3, never seen until now.
- **MAX.S of +0 and -0,** at the first of the general registers' two sync
  points, with the flag hack or without (the second was not traced): +0 on
  the console and here, -0 under stock PCSX2 (ADR 0005). `MFC1` takes it
  into a general register, and a store and a load into VF02. The host
  counted 442 such instructions in the session.

Place and time are the same at every sync point, and the session at every
fingerprint. Whether PS2Native follows PCSX2 in the first is put to the
maintainer; the other two follow from decisions already made.

The session put four things to them, each with its recommendation:

1. Commit and push the fourth step. Recommended: yes.
2. Give their game folders these programs now. Recommended: not yet. None
   of their games has the fix in PCSX2's database, so their runs do not
   change; with the next release.
3. Whether PS2Native follows PCSX2 where its flag hack leaves VU0's status
   register in a layout of its own at a block's end. Recommended: no, keep
   the console's flags as now, listed with the cause. The game runs as
   under stock PCSX2, in place, in time and in what it shows; following
   would mean carrying microVU's layout of the register through every VU0
   instruction, in compiled code too, which changes what every game
   folder's modules compute. Otherwise yes: a step of its own, and every
   folder compiled again.
4. What next. Recommended: the microVU flag hack off, which PCSX2's database
   gives 77 games: a game's own compile making its EE code for that setting,
   so that those games run compiled where their blocks with VU0 instructions
   are interpreted now. Otherwise the EE FPU's clamping mode Full (158
   games), which needs PS2Native's own counterpart of the second FPU
   recompiler PCSX2 has for it, a much bigger step.

Their answers, the same day:

> 1. Yes
> 2. No
> 3. No
> 4. Ok

How they were read:

- **The fourth step committed and pushed.**
- **Their game folders keep their programs,** as recommended, until the next
  release brings these.
- **PS2Native keeps VU0's sticky flags as the console holds them** where
  PCSX2's flag hack leaves the status register in a layout of its own at a
  block's end: listed with its cause in the execution model, as now.
- **The fifth step is the microVU flag hack off:** a game's own compile
  making its EE code for that setting where the game's settings turn the
  hack off, checked against stock PCSX2, then the setting made changeable.

## The fifth step: the mVU flag hack off (2026-11-29)

At their "4. Ok". PCSX2's database switches the hack off for 77 games
(`mvuFlag: 0`), Silent Hill 4 among them, none of the maintainer's; PCSX2
applies its speed hacks over a game's own settings, where game fixes are
enabled, which PS2Native fixes so.

Where PCSX2 acts on it, and what PS2Native did and does:

- **VU0's instructions in EE code** (`COP2FlagHackPass`,
  `x86/iR5900Analysis.cpp`; `setupMacroOp`, `endMacroOp`,
  `x86/microVU_Macro.inl`): with the hack off, every VU0 instruction that
  writes the status or the MAC flags brings both registers up to date.
  PS2Native's runtime did so already (`stepInfo`, its record of blocks, read
  at run time). Its compiled code did not: what the recompiler decided of a
  COP2 instruction was decided with the hack on, the runtime found it was
  not what its record says, and ran such a block interpreted (321,590,945
  times in Jak and Daxter's session with the hack off). Now the recompiler
  decides it for the setting the game is played with (`ps2n-recomp
  --cop2-flag-hack on|off`, for the executable, the code run outside it and
  the BIOS), as it did for the full VU0 sync (ADR 0046).
- **The micro programs** (`mVUsFlagHack`, `x86/microVU_Compile.inl`,
  `microVU_Flags.inl`, the quick search of `microVU.h`): PS2Native's VU
  provider read the setting already, plans and search alike. A new mode of
  the self-test, with the hack off, found it agreeing with microVU in all
  2,000 programs of each VU.
- **A game's folder:** the wizard takes the game's own setting from the
  settings file it writes, with PCSX2's GameDB over it, as the runtime will
  play the game (`PlayedWithFlagHack`); compiles the game with it, and
  writes `cop2-flag-hack=off` into `make.txt` where it is off, which
  `ps2n-remake` reads for every compile after. The folder's fingerprint
  holds the setting, so a compile with another one compiles everything
  again. The wizard's update gives an older folder the line where PCSX2's
  GameDB has the hack off (a game's own settings could not switch it off
  before).

Made changeable: `vuFlagHack`. The wizard greys out none of PCSX2's speed
hacks now.

The session's choices, for the maintainer to decide otherwise:

- **`make.txt` holds the setting,** as it holds the full VU0 sync: a
  game's settings are fixed in its folder when it is made, so it cannot
  change after.
- **The comparisons:** `same-as-stock-no-flaghack` for every program of
  PS2Native's own and of ps2sdk, for the console-recorded VU programs and
  for the VU0 macro programs (`cpu/vu0_macro/integer`, `transfer`).
- **The game:** a copy of Jak and Daxter's measurement folder, given this
  PS2Native's programs by the wizard and `cop2-flag-hack=off` in its
  `make.txt`, compiled by its own `ps2n-remake`, its whole session run with
  the hack off on both sides.

Checked the same day (docs/app-log.md, "The fifth step"):

- **The self-test:** with the hack off, all 2,000 micro programs of each VU
  agree with microVU, nothing in the VU provider changed; every other
  setting as before.
- **Every new comparison passes** (23), and every test, none skipped: 1,148
  in the development trees on Windows and inside WSL, 1,138 (Windows) and
  1,137 (Linux) in the module trees, where the same 11 comparisons are
  disabled as before. The recompiler's new unit test, the decisions of a
  block with the hack off, passes on both systems.
- **A game compiled for it:** a copy of Jak and Daxter's measurement
  folder, its `make.txt` given `cop2-flag-hack=off`, compiled by its own
  `ps2n-remake`, every image's table saying its COP2 instructions were
  decided with the hack off (11,269 of them in the code run outside the
  executable). Its whole session, the hack off on both sides, is at the
  stock run's place and time at every sync point and the session at all 528
  fingerprints, and no block ran interpreted over what was decided of a COP2
  instruction, where with the folder compiled with the hack on 321,590,945
  did. Its registers differ as they did with the hack off before: VU0's at
  181 sync points, the general registers at 2, the causes those of the
  fourth step. VU1's micro code ran mostly interpreted, as at any setting
  that changes its plans, until a played session's capture is compiled.
- **The runtime** plays a game whose own settings file switches the hack
  off, and still refuses one that sets what stays fixed, naming that alone.
- **The wizard's update** gives an older folder the line where PCSX2's
  GameDB plays its game with the hack off: none of the maintainer's is one,
  so a scratch copy of an older folder had its `make.txt` name Silent Hill
  4's European executable, and got `cop2-flag-hack=off`.
- **Not seen on a screen:** the wizard's pages, as before.

The session put three things to them, each with its recommendation:

1. Commit and push the fifth step. Recommended: yes.
2. Give their game folders these programs now. Recommended: not yet. None
   of their games is played with the hack off; with the next release.
3. What next. Recommended: the two small fixes still fixed, together: the
   full VU0 sync (3 games), which a game's compile can now follow from its
   own settings as it follows the flag hack, and the MPEG skip (5 games), a
   pattern PCSX2's EE recompiler finds in a block and answers itself.
   Otherwise the EE FPU's clamping mode Full (158 games), the largest of what
   is left, a step of its own.

Their answers, the same day:

> 1. Yes
> 2. Yes
> 3. Ok

How they were read:

- **The fifth step committed and pushed.**
- **Their game folders given these programs now,** against the
  recommendation: brought up to date from that commit by the wizard, as
  `update-games.ps1` does, each checked.
- **The sixth step is the two small fixes still fixed:** the full VU0 sync,
  which a game's compile follows from the game's own settings as it follows
  the flag hack, and the MPEG skip, each checked against stock PCSX2, then
  made changeable.

## The sixth step: the full VU0 sync and the MPEG skip (2026-11-29)

At their "3. Ok". PCSX2's database gives the full VU0 sync to 3 games and the
MPEG skip to 5. What PCSX2 does with each, and what PS2Native does:

- **The full VU0 sync** (`FullVU0SyncHack`): every COP2 instruction of a
  block has VU0 brought up to date first (`COP2MicroFinishPass`, its
  `block_interlocked`), and microVU leaves the cycles of a block VU0 had no
  time for in `nextBlockCycles` (`mVUtestCycles`, and 0 at an M bit and an
  E bit), which the EE's COP2 instructions wait by, as with the VU sync fix.
  PS2Native's runtime and VU provider followed all of it already, and a
  game's compile decided its COP2 instructions with it where PCSX2's GameDB
  gives it (ADR 0046). Now the compile also takes it from the game's own
  settings (`PlayedWithFullVu0Sync`; PCSX2's GameDB switches game fixes on,
  never off). The self-test compares `nextBlockCycles` now, in every mode,
  and has a mode with the fix.
- **The MPEG skip** (`SkipMPEGHack`): where a block of PCSX2's EE
  recompiler is ps2sdk's `sceMpegIsEnd` (`lw reg, 0x40(a0)`; `jr ra`;
  `lw v0, 0(reg)`), it compiles in its place code that sets `v0` to 1 and
  goes on at `ra`, the block counting one cycle (its none, made one) with an
  event test (`skipMPEG_By_Pattern`, `recRecompile`): a game that waits for
  a film to end goes on. PS2Native did not have it. Now its record of blocks
  finds the same three instructions where a block begins and marks the block
  (`blocks::kMpegSkip`): the interpreter does what PCSX2's code does, and
  compiled code hands the block to it, as it hands it a timeout loop. A new
  test program, `tests/programs/mpegskip.s`, calls such a function and one
  that differs from it in an offset.

Made changeable: `FullVU0SyncHack`, `SkipMPEGHack`. The wizard greys out one
game fix now, the Goemon TLB fix, which PS2Native does not carry out.

The session's choices, for the maintainer to decide otherwise:

- **The comparisons:** `same-as-stock-fix-fullvu0sync` and `-fix-skipmpeg`
  for every program of PS2Native's own and of ps2sdk; not the full VU0
  sync for the console-recorded VU programs, for the reason the VU sync fix
  is not compared there (ADR 0056: where it acts on them, stock PCSX2's run
  depends on where the system put its memory).
- **No game:** none of the maintainer's has either fix in PCSX2's database,
  and the MPEG skip acts on nothing but that one function.

Checked the same day (docs/app-log.md, "The sixth step"):

- **The self-test,** `nextBlockCycles` now among what it compares in every
  mode: none of the 2,000 programs of either VU differs from microVU in any,
  the new mode with the full VU0 sync among them.
- **The MPEG skip:** `mpegskip` prints `00000000` for both functions under
  stock PCSX2 and PS2Native; with the fix, `11111111` for the pattern and
  `00000000` for the other, PS2Native's run stock PCSX2's at every sync
  point.
- **Every test passes,** none skipped: 1,216 in the development trees on
  Windows and inside WSL, 1,206 (Windows) and 1,205 (Linux) in the module
  trees, where the same 11 comparisons are disabled as before: 68 more, the
  new program's and the two comparisons.
- **The runtime** plays a game whose own settings file sets both fixes, and
  refuses one that sets the Goemon TLB fix, naming that alone.
- **Not seen on a screen:** the wizard's pages, as before.

The session put three things to them, each with its recommendation:

1. Commit and push the sixth step, with the record of their folders'
   update. Recommended: yes.
2. Give their game folders these programs now. Recommended: not yet. None of
   their games has either fix in PCSX2's database, so their runs do not
   change; with the next release.
3. What next. What is left fixed: the EE FPU's clamping mode (Full for 158
   games, None for 8, Extra + Preserve Sign for 100), and the Goemon TLB fix
   (one game). Recommended: the EE FPU's clamping mode Full, which PCSX2
   carries out with an FPU recompiler of its own (`x86/iFPUd.cpp`):
   PS2Native's FPU instructions computed as that one computes them, a step
   of its own and the largest of these. Otherwise a pause from the settings
   for something else.

Their answers, the same day:

> 1. Yes
> 2. No
> 3. Wait

How they were read:

- **The sixth step committed and pushed,** with the record of their folders'
  update.
- **Their game folders keep `5130f72`'s programs,** as recommended: none of
  their games has either fix in PCSX2's database. The next release gives them
  this step's.
- **What comes next waits for their word.** No further step is begun: the EE
  FPU's clamping mode and the Goemon TLB fix stay fixed until they say
  otherwise.

## The seventh step: the EE FPU's clamping mode Full (2026-11-30)

Their word, on 2026-11-30, after that answer:

> Ok proceed to work on point 3.

How it was read:

- **"Point 3" is the third thing the sixth step put to them,** what next, and
  its recommendation: the EE FPU's clamping mode Full, PS2Native's FPU
  instructions computed as PCSX2's second FPU recompiler (`x86/iFPUd.cpp`)
  computes them. Not None nor Extra + Preserve Sign, which would take a model
  of PCSX2's register allocation and stay as they are.

PCSX2's database gives Full to 158 of its entries, none of the maintainer's
games: Final Fantasy X and X-2, Dark Cloud 2, Max Payne, Castlevania, Bully
and Need for Speed: Carbon among them. What PCSX2 does with it, and what
PS2Native did and does:

- **In PCSX2** (`x86/iFPUd.cpp`, reached by `FPURECOMPILE_CONSTCODE` where
  `fpuFullMode` is set): each of the FPU's instructions that compute, compare
  or work on the bits copies its operands to host registers of its own and
  converts them to doubles, for which an exponent of 255 is a number like the
  others (`ToDouble`); computes with doubles, an addition with its operands'
  guard bits masked first as in the other modes; and converts what comes out
  back (`ToPS2FPU_Full`): the EE's largest number (`7FFFFFFF`) where it is
  too large, with FCR31's overflow flags, zero where it is too small, with
  the underflow flags, an addition keeping the bits of its mantissa there. A
  multiply-add looks at whether the product overflowed, and whether what was
  last put into the accumulator did (`fpuRegs.ACCflag`). RSQRT.S rounds to
  the nearest, where in the other modes it keeps the standing mode; ABS.S,
  NEG.S, MAX.S and MIN.S clear the overflow and underflow flags and have the
  console's result. Because the operands are copies, nothing depends on the
  register allocation, as it does with None and Extra + Preserve Sign.
- **PS2Native until now** ran none of such a game's compiled EE code: the
  EE's code was all interpreted, its FPU instructions by PCSX2's interpreter
  functions, which compute otherwise than its recompiler. Such a game's run
  was not the stock run.
- **Now** `runtime/include/ps2n/ops_fpu_full.h` follows that recompiler, and
  a game's compile makes its code of it where the game is played in the
  mode: `ps2n-recomp --fpu-full on`, for the executable, the code run outside
  it and the BIOS; `fpu-full=on` in the folder's `make.txt`, which the wizard
  writes from the game's own settings file with PCSX2's GameDB over it
  (`PlayedWithFullFpu`), `ps2n-remake` reads for every compile after, and
  the wizard's update gives an older folder where PCSX2's GameDB has the mode.
  The interpreter takes the functions of the mode the machine is in.
- **A block at a time.** An image says which it was made for
  (`ImageInfo::settings`, `kFpuFull`). Where the machine is in the other, a
  block that holds an instruction the mode changes (`fpuFullChanges`) runs
  interpreted, and every other block compiled. Nothing is asked while a block
  runs. The host reports how often.

Made changeable: Full and Normal, in the wizard's box for the EE FPU's
clamping mode (Advanced page). None and Extra + Preserve Sign are in the box
and cannot be chosen; a settings file that sets one of them is refused,
naming its keys. The wizard greys out none of the seven boxes for the
rounding and clamping modes now.

The session's choices, for the maintainer to decide otherwise:

- **Decided when the game is compiled,** as the mVU flag hack is, not read as
  the code runs, as the other three modes are. The C++ the recompiler makes
  for those is what it made before, to the byte: of four games' executables
  with the code they run outside them, of the BIOS, and of the tests' 75
  programs that were there before. A setting read at run time would have cost
  every game a test at each comparison and each ABS.S, NEG.S, MAX.S and MIN.S.
- **Single precision first.** Each instruction computes as the other modes do
  and takes that where it is what the doubles would give: where the result's
  exponent is one of 2 to 253. The sum and the product of two floats are
  exact in a double, so both round the exact value once; a quotient and a
  square root are rounded twice, to 53 bits and then to 24, which for
  operands of 24 comes to the same as once. Anywhere else, and where the
  accumulator's flag or the FPU multiply fix has a say, it computes as PCSX2's
  code does, out of line; RSQRT.S always does. Counted in 9,000 frames of
  Killzone's session and of Agent Under Fire's, nearly all that is handed
  over so is zero, from a factor of zero (a fifth of Killzone's products, two
  fifths of Agent Under Fire's) or from equal numbers, which is answered
  before anything is converted.
- **The module version stays 7:** the bit is one of a field modules have had
  since version 3 (`cop2_settings`, now `settings`), and a module made before
  has it clear, as code for the other modes should.
- **The comparisons:** `same-as-stock-fpu-full` for every program of
  PS2Native's own and of ps2sdk, and for the console-recorded FPU programs but
  `branchdelay`, which stock PCSX2 does not get through. Those that compute
  with the FPU are compiled a second time, for Full, and run so (`bench`,
  `fpufull`, and the console-recorded FPU programs), the others with the code
  compiled for the other modes. `cpu/ee_fpu/arithmetic`, whose run parts from
  the stock run in the other modes, is compared here too: PCSX2's Full has
  the console's ABS.S, NEG.S, MAX.S and MIN.S.
- **A new test program,** `tests/programs/fpufull.s`: each instruction and a
  few chains of them over every pair of 32 numbers, ordinary and at the ends
  of the range, a checksum of the results and of FCR31 for each. What stock
  PCSX2 prints in Full is recorded, and held to in code compiled for Full,
  compiled for the other modes and interpreted. Under PCSX2's own interpreter
  it prints something else, and it is listed so, with why.
- **Four games' whole sessions in Full,** on both sides, though PCSX2's
  database has none of the four in it: the only way to hold real games' use
  of the FPU to stock PCSX2 here, every register and FCR31 at every sync
  point.

Checked the same day (docs/app-log.md, "The seventh step"):

- **The self-test:** in Full, all 30 of the FPU's instructions agree with
  PCSX2's recompiler in each of the four rounding modes, at every difference
  of exponents, at the borders of the EE's range, and with the FPU multiply
  fix; 12 million cases of single precision agree with PCSX2's way. Twenty-four
  faults planted one at a time were each reported.
- **Every test passes,** none skipped: 1,285 in the development trees on
  Windows and inside WSL, 1,275 (Windows) and 1,274 (Linux) in the module
  trees, where the same 11 comparisons are disabled as before: 69 more.
  `fpufull` prints what stock PCSX2 prints in every way of running it.
- **Games,** each compiled for Full in a copy of its measurement folder by
  its own `ps2n-remake`, its session by stock PCSX2 and compiled, both in
  Full:
  - Gran Turismo 3's and Agent Under Fire's whole sessions (13,582 and 82,844
    frames) and Killzone's (9,300) are the stock run at every sync point,
    registers too. Killzone's parts from the session written down at frame
    6,600: the mode acts there, and PS2Native follows it. The other two are
    the session at every fingerprint.
  - Jak and Daxter does not run in Full under stock PCSX2: its code runs off
    into memory where nothing is, between frames 2,626 and 2,677. Up to
    there place and time are the same at every sync point, and so are the
    registers but VU0's, which differ as they do in Normal (the fourth step,
    from the same sync point). PS2Native then comes to the same address.
- **Timed,** against stock PCSX2 v2.9.198 built as its releases are, with its
  VU thread on, both in Full: Gran Turismo 3 1.00 times its time (1.01 in the
  default mode), Killzone 0.90 (0.95), Agent Under Fire 0.98 (0.96; its runs
  are not repeatable with the VU thread on). A first timing of Agent Under
  Fire was not usable: part of VU1's micro code, whose plans the third step
  changed for the VUs' Extra modes, ran interpreted, its folder's captures
  being older; with captures made anew none did. The third step says such a
  block is interpreted until a folder's own compile makes it again: a session
  has to be played first, which writes it down.
- **A game's folder** played with Full in its own settings file ran no block
  interpreted over it, and 53,332 with the code compiled for Full and the
  settings without it.
- **A settings file** that sets None or Extra + Preserve Sign is refused,
  naming the keys; Full's and Normal's are not. The mode is the highest of
  the three keys that is set, as PCSX2 reads them: it has a check that would
  give the defaults where they do not agree, and calls it nowhere. (The host
  and the wizard had gone by that check, and a first version of this one did
  not show it, its file having another name than the program's own. Put
  right, and everything built and tested again.)
- **The wizard's update** gives an older folder `fpu-full=on` where PCSX2's
  GameDB plays its game in Full (tried on one given Final Fantasy X's
  executable's name), and nothing where it does not.
- **The wizard's pages, seen:** the list of the EE FPU's clamping mode has
  None and Extra + Preserve Sign grey, choosing Full writes its keys, and the
  Game Fixes page greys out one box. The six steps above say that a script
  does not reach these pages. That was wrong: the wizard's own check mode
  saves each as a picture (`ps2n-wizard --auto --until 3 --shots`), and did
  then.

Put to them the same day, with these results:

1. Commit and push the seventh step. Recommended: yes.
2. Give their game folders these programs now. Recommended: not yet. None of
   their games is played in Full by PCSX2's database, so their runs do not
   change; with the next release.
3. What next. Found on the way, and not begun: in the default mode every
   result of the FPU goes through two clamping instructions, though only an
   infinity or a NaN is changed by them. A trial that asks first took the
   bench's FPU workload from 48.7 ms to 39.9 (stock PCSX2 49.6). It is every
   game's FPU code, and nothing of it was measured on a game. Recommended:
   that, measured on their sessions first and the numbers put to them before
   it is kept. Otherwise a release, 0.6, of what `main` has since 0.5, for
   which the measuring copy of Agent Under Fire needs its captures made anew
   first; or a pause. What stays fixed: the EE FPU's modes None (8 entries of
   PCSX2's database) and Extra + Preserve Sign (100), which would take a
   model of PCSX2's register allocation, and the Goemon TLB fix (one game).

Their answers, the same day:

> 1. Commit
> 2. No.
> 3. Ok.

How they were read:

- **The seventh step committed.** Pushing it waits for their word: they said
  "Commit" of a commit and a push.
- **Their game folders keep `5130f72`'s programs,** as recommended, until the
  next release.
- **Next, what was recommended:** the default mode's FPU clamping, measured on
  their sessions first, and the numbers put to them before any of it is kept.
  It is not one of the settings, so it has a record of its own (ADR 0070).
