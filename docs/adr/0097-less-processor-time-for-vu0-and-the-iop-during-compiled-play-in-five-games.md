# ADR 0097: Less processor time for VU0 and the IOP during compiled play, in five games

- Date: 2026-12-21
- Status: accepted (the maintainer's request and answers, below); done on
  copies, checked and timed (2026-12-23). B, VU0's clamp mode compiled into
  the game's code, and C, the IOP's module linked in the order its sessions
  run it, are kept, at the maintainer's word; 0.14 is made with them
  (ADR 0099).

## Context

Speed during play comes first (ADR 0090), and 0.13 (ADR 0096) brought three
steps that made compiled play lighter. The maintainer then sent this session
a request of their own: two blocks of text and nothing else, quoted whole at
the end of this record ("The request"). It asks for less processor time
spent running the PS2's first vector unit (VU0) and its I/O processor (IOP)
during compiled play in five games, Ratchet & Clank 2, Jak II, Jak 3, Gran
Turismo 3 and Killzone, each reported on its own, even where the game
already keeps the console's pace; for each change to VU0 and to the IOP to be
checked on its own, and together where both help; for Killzone's first right
turn, before its fight is compiled, to keep 0.13's gains; and it sets out
how: a baseline, profiles grouped over every block, candidates tested one by
one, correctness first, then four builds timed in turns, uncapped and at the
console's pace, with a rule for what counts.

## How it is read

- **The starting point** is 0.13 (`f81a51c`): its release runtime (`a0`,
  `build\release\0.13`), and the five games' folders as 0.13 left them,
  copied into `build\measure\vi97\games` (`setup97.ps1`). The maintainer's
  own folders were read and copied, never run.
- **The scenes** are the request's: each recording run again from boot, timed
  over its frames (Ratchet & Clank 2 59,700 to 64,500; Jak II 19,500 to
  22,500; Jak 3 90,000 to 102,000; Gran Turismo 3 9,600 to 14,400; Killzone
  6,700 to 9,300), with the recording's own settings, patches, BIOS, cards
  (none, for the two that have no snapshots) and controller input, VU1 on
  PCSX2's VU thread.
- **"Rebuild unchanged code at the same staging path":** two controls. The
  runtime: 0.13's code built again, counted here on the seven training runs
  (`a1`), against 0.13's own (`a0`). The modules: a copy's modules compiled
  again from the same captures with an edit that changes a comment only
  (`j2-pk`). A copy elsewhere compiles every function only its own file sees
  without its counts, silently (clang names such a function in a profile by
  its source file's whole path, and the folder's compile passes
  `-Wno-profile-instr-out-of-date`): the copies' counts were renamed for
  their place first (`remap97.ps1`), after which the control's four modules
  were the folder's to the byte but for the time stamp.
- **"Train each distinct runtime on the same seven inputs":** every runtime
  timed here was counted on its own code over `build\pgo\training.txt`'s
  seven runs, each run checked to be the session at every fingerprint, and
  built as a release's is (link-time optimization, that profile).
- **"Keep each game's captures and profile state fixed":** the four games
  with counts of play keep them, renamed for each copy's place; Killzone's
  modules have none on every side.
- **The rates:** each recording's own (its `pace.txt`): Jak II and Killzone
  50 Hz, Gran Turismo 3 60 (the European release, as its session runs it),
  the two US games 59.94. **Uncapped:** Vulkan at 1x, the VU thread on,
  `-Marks` at the scene's first and last frames: each thread's processor time
  between them, the scene's seconds, the CPU thread's intervals (their 99th
  percentile and slowest 1%). **At the console's pace:** Vulkan at 3x, the
  limiter from 100 frames before the scene (`-ConsolePaceFrom`), every
  interval of the scene kept; one over the frame by more than 0.5 ms is late:
  their count, the worst, the time over.
- **Killzone's first visit** (`kz-first`, ADR 0095's scene made anew): 0.13's
  PS2Native folder copied, and its wizard making Killzone from the disc with
  every default (the opening played and compiled), its captures then left as
  they were; the session `20261117-221825` held to 50 Hz from frame 6,600,
  timed over 6,700 to 9,300, the turn 7,050 to 7,090 and 7,000 to 7,140
  apart.
- **VU0 and the IOP "independently":** B is VU0's change, C the IOP's, D both
  (the request's letters); A is 0.13's code. Every side runs one runtime,
  `a1` (0.13's code, counted here), so that the four differ only in their
  modules: both changes kept are in the generated code and its link. What
  they add to the runtime (a test where a block is formed, a list written at
  a session's end) is timed apart: `f1`, the working tree's runtime, counted
  and built the same way, against `a1` on the same modules.
- **"Also compare fresh profiles made with the same input for each build":**
  the four games with counts of play counted anew, with 0.13's code (A') and
  with B's (B'), each on the same session, another recording than the one
  timed where the game has one (Ratchet & Clank 2's only one counts to frame
  10,800, before its scene), as a folder counts after a session; timed apart
  from the four builds.
- **"Gains under 2% or close calls: at least ten paired runs":** every
  comparison here has a reference run in the same round; the mean of the
  per-round ratios and its standard error are what is reported
  (`pairs97.pl`), and a difference within two standard errors is
  inconclusive.
- **What is claimed:** the threads' processor time and the CPU thread's
  intervals in uncapped runs, and the intervals at the console's pace,
  without a window. "Only claim visible smoothness after checking normal
  play": no claim of it is made unless said.
- **As every step:** measured first; nothing committed, pushed, released or
  put into the maintainer's game folders without their word.

## The starting point measured (2026-12-21)

0.13's runtime with the copies, one run of each scene uncapped (`runs97.ps1`,
tag b). The CPU, VU and GS columns are each thread's processor time over the
scene, in seconds; "interpreted" is the part of the EE's cycles the
interpreter carried out, from boot to the scene's end.

| | Scene s | CPU | VU | GS | Interpreted | The whole run |
|---|---:|---:|---:|---:|---:|---:|
| Ratchet & Clank 2 | 48.961 | 47.779 | 8.394 | 14.786 | 3.73% | 366 s |
| Jak II | 11.411 | 10.187 | 4.230 | 9.655 | 0.00% | 104 s |
| Jak 3 | 79.397 | 59.601 | 36.460 | 78.772 | 0.04% | 552 s |
| Gran Turismo 3 | 13.748 | 10.809 | 6.775 | 9.533 | 0.00% | 40 s |
| Killzone | 14.497 | 14.323 | 8.670 | 9.329 | 0.00% | 38 s |

- **Every run was the session** at every fingerprint to the scene's end:
  1,290, 450, 2,040, 288 and 186, the request's 4,254.
- **Every IOP and VU block that ran, ran compiled,** in all five, from boot
  to the scene's end (the run's report): 9,412, 11,103, 12,122, 8,919 and
  8,329 IOP blocks; 55, 44, 43, 4 and 48 of VU0's.
- **Ratchet & Clank 2's copy interprets 3.73%** of the EE's cycles, where
  ADR 0094's copy interpreted none: their folder has had 0.12's and 0.13's
  programs since, and no session, so it captures again and counts again after
  its next. Left as it is: the request's clean copies, the same on every side.
- **How much runs vary:** the same runtime against itself in turns (tag pv),
  Jak II's CPU thread 0.54% (standard deviation) over six rounds, Killzone's
  2.44%: runs fall into a fast and a slow kind, 5 to 8% apart, for stretches
  of seconds, which no pinning to the performance cores took away.

## Where the time went (2026-12-21)

Profiles of the CPU thread over each scene, on copies compiled with line
tables (`PS2N_LINE_TABLES`), with a diagnostic runtime that keeps every
address sampled, grouped over every block by the kind of generated line
(`group97.pl`); and counts of what VU0's provider did (none of it timed).
Share of the CPU thread's samples:

| | RC2 | J2 | J3 | GT3 | KZ |
|---|---:|---:|---:|---:|---:|
| The IOP's compiled code | 3.45% | 11.41% | 8.92% | 8.51% | 9.82% |
| of it, at a block's first instruction | 54% | 44% | 49% | 39% | 44% |
| VU0's micro code, compiled | 5.49% | 4.67% | 1.24% | 0.09% | 2.21% |
| VU0's instructions in compiled EE code | 6.55% | 3.72% | 7.07% | 0.99% | 0.45% |
| Transfers between the EE and VU0 | 2.83% | 1.49% | 2.23% | 0.06% | 0.85% |
| VU0's provider (`Provider::Execute`) | 6.07% | 3.91% | 0.90% | 0.16% | 2.74% |

- **The IOP's time is in arriving at a block.** A block's first instruction,
  where a jump into it lands, has 39 to 54% of the IOP's samples: what the
  jump costs, mispredicted or fetched from far, is counted there. The ways out
  through a register (`LEAVE_ANYWHERE`, every block) are 0.2 to 0.9% of a run,
  and the short return sequence the request names, `jr $ra; nop`
  (`iopb_7B6F72A7`, one function for every such sequence), 0.07 to 0.27%: the
  lookup is not where the time goes, so by the request's rule no lookup of RAM
  was tried in `Find`'s place. The ways out to a target the code says, with
  their event tests, are 0.28 to 1.55% of a run; the block's entry (its count
  of runs and the base of the registers) 0.30 to 1.11%; loads and stores 0.37
  to 1.43%; the registers taken from and put back into PCSX2's 0.17 to 0.81%.
- **VU0's provider in Ratchet & Clank 2** was entered 246.7 million times in
  the scene: 88.3 million waits taken up again, 147.2 million runs from where
  the program had stopped for its cycles, 8.0 million starts found in a
  memo, 3.2 million searched; 73.3 million waits first met in `WaitBlock`.
  Most runs were given fewer than 32 cycles. The status flag's conversion
  (`Normalize`) has no branch already; its 0.67% of the run is the chain of
  dependent reads before it.
- **Jak II's shared block** (`b0_2623641b`, the request's key) was 3.57% of
  Jak II's run, and 1.59% on one instruction: the one after a 16-byte read,
  at the block's entry, of the clip flag's last instance and P and Q with
  Q's other instance, which spans two groups of the context written just
  before by smaller stores (the accessor's `finish()`, 4 bytes an instance,
  and the provider's start, P and Q one by one). A read that no single store
  holds whole waits until the stores reach the cache. The same block in Jak 3
  0.20%; three blocks in Killzone 0.20%; Ratchet & Clank 2 0.12% (an 8-byte
  read of Q and its other instance); Gran Turismo 3 none.
- **VU0's instructions in compiled EE code** are each a check of whether VU0
  runs (where the block asks), the cycles, and an inline function of
  `ops_vu0.h`. Jak 3's hottest loop compiles to three tests of the clamp mode
  (`Settings()`, read from PCSX2's settings at every instruction) before each
  operand's clamp, the result stored to VU0's register in memory and loaded
  again by the next instruction (the tests' paths join only there), and, for
  the one that writes the flags, about 35 instructions through microVU's
  layout of the status flag and back.

## What was tried (2026-12-21)

Each candidate was made on its own: a runtime counted on the seven training
runs and built as a release's (`build\measure\vi97\pgo97.ps1`), or a copy of
a game's folder compiled again by its own compile with one header of its
toolchain edited (`trial97.ps1`), or its IOP module linked again in another
order (`relink97.ps1`). Each was timed against 0.13's code in turns, every
run checked to be the session at every fingerprint.

### Kept: VU0's clamp mode compiled into the game's code (B, "c")

The game's VU0 instructions compiled for the clamp mode the game is played
in, as ADR 0069 has the EE FPU's mode Full: the three tests before each clamp
fold away, and each instruction's result stays in a register for the next.
Made first as a trial (`vu0c.ed`, `Settings()` a constant: Normal for the four
games PCSX2's GameDB gives nothing, None for Killzone, `vu0c0.ed`). Jak 3,
eight rounds in turns: the CPU thread 3.26% less (SE 0.15, 21.9 SE), every
round lower (2.76 to 3.90%), the other threads within their spread; Jak II,
eight rounds with its counts: 1.13% less (SE 0.82), inconclusive. The
deployable form's code is the trial's instruction for instruction (Killzone's
file with the most VU0 instructions, compiled both ways in each mode).

As a folder has it (the working tree's edits):

- **The mode is the folder's:** the wizard takes the mode the game is played
  in from PCSX2's GameDB, or from the game's own settings file where the
  GameDB gives none, or PCSX2's default, Normal, and writes it into make.txt
  (`vu0-clamp=none|normal|extra|extra-sign`); a folder brought up to date is
  given the line, from the same.
- **The generator** (`ps2n-recomp --vu0-clamp`, for the game, the code run
  outside it and the BIOS) writes `#define PS2N_VU0_CLAMP <n>` before
  `ps2n/recomp.h` in every file of the image, and the mode into the image's
  settings (`ImageInfo::settings`: `kVu0ClampFixed`, 16, and the mode in bits
  5 and 6). `ops_vu0.h` puts each mode's code in an inline namespace of its
  own (`clamp0` to `clamp3`): code made for one mode, for another and the
  runtime's own never share a function.
- **The runtime** gives a block that holds one of VU0's macro instructions to
  the interpreter where the machine is in another mode than the image was
  made for (`CompiledCodeCanRun`, as for the FPU's Full), counts it, and says
  so in the report ("blocks compiled code could not run because their VU0
  instructions were compiled for another clamp mode than the machine was in
  (they were interpreted)"). Killzone boots in PCSX2's default mode and gets
  None from the GameDB only when its executable starts, when PCSX2 clears
  every block: the 102 blocks formed during the boot with such an
  instruction run interpreted, in Normal, as stock PCSX2's recompiler runs
  them then, 942 EE cycles; none afterwards. The four other games boot in
  their own mode.
- **The module version stays 9,** as ADR 0069's bit kept 7: the bits are new
  in a field modules have had, and a module made before has them clear, its
  VU0 instructions reading the mode as they run. The working tree's runtime
  runs 0.13's modules as 0.13 does (checked below), and 0.13's runtime runs
  the new ones without the test.
- **What a folder compiles again at its update:** every file of its EE code
  (the define changes each): the game's and the BIOS's modules, Killzone's
  101 files of 122 in 193 s; the VU and IOP modules as they were. In the four
  folders with counts of play, the functions holding VU0 instructions lose
  their counts (41 in Gran Turismo 3, 258 in Jak II, 514 in Ratchet & Clank
  2, 593 in Jak 3, beside the 2,306 to 7,764 the pending recount already
  lacks), until the folder counts again after its next session.

### Kept: the IOP's module linked in the order its sessions run it (C, "io2")

The IOP module's functions placed by how often a session ran them, most
first (lld-link `/ORDER`), so that the hot ones share pages and cache lines:
no function's code changes. First with Killzone's order from the timed
session itself (`-io`, eight rounds): the CPU thread 2.13% less without its
disturbed round (7 SE); Jak II's module placed by its counts of play, 0.84%
less (within 2 SE), the counts already grouping it into hot and cold. Then
each game's order from another recording than the one timed (`io2`): Jak II
`20261216-133504` to frame 60,000, Jak 3 `20261214-151238` and Gran Turismo
3 `20261214-234422` likewise, Killzone `20261117-190101` (9,300 frames),
Ratchet & Clank 2 its only recording to frame 10,800. Ten rounds in turns:
the CPU thread 2.03% less in Jak II (10.6 SE), 2.21% in Killzone (7.4 SE),
1.03% in Gran Turismo 3 (5.2 SE), every round lower in all three, the VU and
GS threads not up.

As a folder has it, the way ADR 0044 places the game's functions:

- **The runtime** counts every compiled IOP block's runs already (`b->runs++`
  at its entry). At a session's end it writes those that ran, most runs
  first, ties by the block's key (`iop-functions-ran.txt`, beside the
  session's other records and in a compile at the menu's;
  `-iop-functions-ran <file>` for checks, `game.ps1 -IopFunctionsRan`).
- **The compile after a session** merges it into the folder's list
  (`captures\iop-functions-ran.txt`: the first session's order, each later
  session's new blocks after it), which is part of the fingerprint only where
  the folder has one, and links the IOP module in that order: a relink of a
  second, nothing compiled. A folder made with 0.13 stays as it is until a
  session played with the new runtime writes one.

### Tried and dropped

- **VU0's provider made shorter** (`b1`, `b3`, runtimes counted and built as a
  release's): the EE bringing VU0 up to its time by a call of the provider in
  the place of PCSX2's `ExecuteBlockJIT` (the same cycles), sixteen memos of
  where programs start, the provider's entry made for each unit
  (`ExecuteAt<k>`), a wait's rounds by a multiplication in the place of a
  division (exact below 65,536 cycles; the division kept above). Its
  shortcuts ran, counted with a diagnostic build (rc-wait: 150.4 million
  catch-ups by the provider, 103.3 million rounds by the multiplication, all
  264.8 million giving the division's quotient and rest; the start memos
  searched 55,239 times in Ratchet & Clank 2's scene where 0.13's one memo
  searched 3.2 million), and saved nothing measurable of the CPU thread:
  rc-wait +0.12% (SE 0.13, six rounds), Killzone, Jak II and Gran Turismo 3
  within 2 SE (eight rounds). Its saving was VU1's, on the VU thread, in
  Killzone (1.17% less, 2.5 SE).
- **f, the flags' closed form** (`vu0f.ed`, VU0's instructions in compiled
  EE code): the status flag computed from the MAC flag's bits in one
  expression, in the place of microVU's layout and back. Jak II 1.31% slower
  (SE 0.50, 2.6 SE), its 99th percentile 1.19% faster (3.8 SE): a
  reproducible slowdown of the CPU thread, dropped by the request's rule.
  Without the counts of play it was slower too (2.35%, 2.4 SE).
- **v, VU0's flags and P and Q read and written whole** (`vu-groups.ed` on
  the toolchain's `ps2n/vu_recomp.h`, each game's VU module compiled again;
  `vu-pq.ed` in the runtime, P and Q stored as one): aimed at Jak II's shared
  block, whose read at its entry spans two groups that the stores before it
  wrote in pieces. With it no access of that block spans groups
  (`spans97.pl`: 9 reads and 6 writes, each within a group, where 0.13's
  modules have one read across two). CPU thread against 0.13's code, ten
  rounds in turns: Jak II +0.02%, Killzone +0.34%, Gran Turismo 3 +0.25%
  (2.9 SE, within 0.13's own spread of 0.34%), none a saving; Ratchet &
  Clank 2's wait, six rounds, +0.25% against `b3` (1.9 SE). The runtime's
  half alone saved nothing either. Dropped by the request's rule. What it
  saves is the VU thread's time: VU1's compiled micro code reads the same
  groups, and with v the VU thread took 1.18% less in Killzone (11.9 SE),
  1.44% less in Jak II (3.4 SE), 0.54% less in Gran Turismo 3 (within 2 SE).
  That is VU1, outside the request. Put to the maintainer, it is not taken
  up now (their answers, below).
- **g, the IOP's guess** (a trial generator, `iop-guess-gen.ed`): a way out
  to a target the code says calls the block met there first directly when
  the record's next block is that one. Killzone 0.67% faster without its
  disturbed round (2.5 SE), Jak II 1.05% slower (2.6 SE): a reproducible
  slowdown in a title, dropped.

### Not tried

- **A lookup of RAM in the place of `Find` for the IOP's jumps through a
  register** (the request's first IOP candidate, "if indirect jumps are
  expensive"): the ways out through a register are 0.2 to 0.9% of a run, 6
  to 8% of the IOP's samples, and the short return sequence the request
  names 0.07 to 0.27%. What costs is arriving at a block; by the request's
  own rule ("If memory access or event checks cost more, investigate those
  first") the lookup was left as it is.
- **`Runner::Run` out of line again** (ADR 0094's C5a, which the request
  says to reconsider "only with new evidence"): in 0.13's profile of
  Ratchet & Clank 2's scene the lines where `Execute` saves and restores its
  registers have 0.38% and 0.24% of the run, for 246.7 million calls; at
  most about 0.2% to gain, under what ten paired runs tell apart.
- **The IOP's count of a block's runs** (`b->runs++` in `PS2N_IOP_ENTER`):
  its line has 9 to 13% of the IOP's samples, but most of them are the cost
  of arriving at the block, which lands on the instructions after the first;
  the increment itself is about 0.1% of a run, and a folder ordering its IOP
  module by its sessions would need the count.
- **VU0's direct instructions in Gran Turismo 3:** about 1% of the CPU
  thread in both of its recordings, spread over one function's vector
  transform, no line over 0.05%.
- **VU1's interpreter** reads the four instances of the status flag as 16
  bytes that the steps store 4 bytes at a time, as v's read did (ADR 0095:
  1.55% of the VU thread in Killzone's first visit): VU1 is outside the
  request. Noted for a later step.

## Checked (2026-12-22)

The working tree with both changes, built in every tree; no timing ran
meanwhile.

- **The suites:** the development trees 1,802 of 1,802 on Windows and inside
  WSL, the trees a release is made from 1,884 of 1,884 (Windows) and 1,883 of
  1,883 (Linux), the tools' unit suites 4 of 4 each; none skipped, not run or
  disabled. New: 61 in the development trees, 62 in the others (with their
  `modules-swapped` kind): the test program `vu0clamp` (VU0's instructions
  over every pair of 32 numbers, four to a vector, a checksum a line, with
  the flags, Q or the clip flags; stock PCSX2's recompilers print something
  else in each of the four modes) in every kind of the programs' tests; for
  each mode, the program compiled for it and for another, stock's run in the
  mode, PS2Native's with the program's ordinary image reading the mode as it
  runs, and the run sync point for sync point against stock's (18 tests,
  `programs/vu0-clamp/<mode>/...`); the IOP's list (`sdk/ps2n-static/
  iop_rpc-iop-functions-ran`); two unit tests of the generator and one of the
  wizard's merge (a folder made before the change merges no session again).
- **A difference listed with its cause:** `programs/stock-interp/vu0clamp`,
  stock PCSX2's interpreters, prints another checksum on 13 of the 17 lines.
  PCSX2's VU interpreter sets the MAC and status flags' overflow and
  underflow bits, which its recompiler never sets (`VU_MAC_UPDATE`,
  VUflags.cpp, against `mVUupdateFlags`, microVU_Upper.inl), makes a result
  with an exponent of 0 zero and, where VU0's overflow clamping is on, every
  operand and result with an exponent of 255 the largest number of its sign
  (`vuDouble`, VUops.cpp). Run by hand in None against stock's recompiler in
  None, the same 13 lines differ. PS2Native follows the recompiler (ADR
  0005); listed in `tests/programs-known-differences.cmake` with `fpufull`
  and `vuxyz`.
- **The compiled self-tests** ("with their captures present"; a host without
  them skips them): `selftest/vu-compiled` 150 programs for each of VU0's 17
  settings and VU1's 17, every line "0 differ from PCSX2's VU recompiler",
  VU0's 3,114 blocks and VU1's 3,508 compiled ahead of time, 0 interpreted;
  `selftest/iop-compiled` 1,500 programs, 50,108 instructions, 6,368 blocks
  all compiled ahead of time, 0 interpreted. Either fails where a block of
  them is interpreted.
- **The request's five programs:** every test of `vuwait`, `vu`, `iop_rpc`,
  `mc` and `pad` passed in the four suites: 40, 213, 43, 42 and 42 in the
  development trees, 41, 221, 44, 43 and 43 in the trees a release is made
  from (with their `modules-swapped` kind); the lockstep, interpreters and
  same-as-stock kinds (each clamp mode, each EE cycle rate) among them.
- **Every new way and its fallback ran** (the tests' own counters): the
  program in None with its code compiled for Extra + Preserve Sign had
  34,816 blocks interpreted for another mode, its code compiled for None
  none; Killzone's 102 blocks of the boot (above); the IOP list of
  `iop_rpc` names 2,065 blocks, every compiled block the run formed, and on
  Linux the names written are among the host's symbols (`nm`).
- **The game state, D against A,** in all six scenes: with VU1 on the CPU
  thread, the same files: the run's fingerprint over every event test
  (Killzone's 91.6 million, Gran Turismo 3's 87.8 million, Jak II's 187.1
  million, Ratchet & Clank 2's 811.1 million, Jak 3's 269.8 million; the
  first visit is Killzone's session), the picture's and the sound's every 300
  frames and the EE cycles, every checkpoint of the session met. With the VU
  thread on, where a run has no fingerprint of its event tests: the same
  pictures, sounds and EE cycles.
- **D's VU and IOP blocks run compiled** (the request's "Confirm the selected
  VU and IOP blocks run compiled"): in the five scenes, from boot to the
  scene's end, every IOP block, VU0 block and VU1 block that ran, ran
  compiled, none interpreted, the baseline's counts (IOP 9,412, 11,103,
  12,122, 8,919 and 8,329 blocks; VU0 55, 44, 43, 4 and 48; VU1 1,125, 1,864,
  2,169, 279 and 503), with VU1 on the CPU thread and on the VU thread alike.
  Killzone's first visit interprets as 0.13's does: 243 of its 8,329 IOP
  blocks, 45 of VU0's 48 and 470 of VU1's blocks.
- **0.13's modules with the working tree's runtime** (`f1`): Killzone and Gran
  Turismo 3, the same fingerprint files as 0.13's runtime with them (the
  request's "Test that unchanged 0.13 modules still load").
- **A folder brought up to date** (the module tree's PS2Native folder, on
  copies of Killzone's and Gran Turismo 3's folders, `update-games.ps1`): each
  make.txt given its mode; the compile before play; 900 frames of a session,
  18 of 18 fingerprints; asked again, "Up to date". The modules are the trial
  copies' but for the images' settings word (0x11 and 0x31 where the trial's
  have 0x01: the mode said) and the time stamp. The IOP list a session wrote
  (Killzone's `20261117-190101`, 186 of 186 fingerprints) holds io2's 8,322
  blocks, its ties in the key's order (io2's timed copies were linked again in
  that order before the timings); the compile after it linked the IOP module
  again alone, in a second. Compiled again from nothing at the same place,
  all four modules were the incremental compile's but for the time stamp.
  With the working tree's runtime, Gran Turismo 3's folder gave the same
  fingerprint files as 0.13's runtime with 0.13's modules, and Killzone's the
  same but for the EE cycles' share interpreted (1,053 of the same
  54,847,762,075 where 0.13's had 111: the boot's 102 blocks).
- **The counts:** compiled with its counts and the warnings the folder's
  compile switches off, each game's EE code drops the counts of these
  functions (`hash mismatch`):

  | | Functions counted | 0.13's code | B's | B's only |
  |---|---:|---:|---:|---:|
  | Gran Turismo 3 | 18,379 | 2,306 | 2,347 | 41 |
  | Ratchet & Clank 2 | 25,448 | 4,400 | 4,914 | 514 |
  | Jak II | 24,337 | 3,787 | 4,045 | 258 |
  | Jak 3 | 38,151 | 7,764 | 8,357 | 593 |

  The first column's drops are the pending recount (counts of 0.11's or
  0.12's code); B's own are the functions holding VU0 instructions. Counted
  anew on their sessions (A' and B'), every counting run the session at every
  fingerprint it reached, Gran Turismo 3's and Jak II's drop none.
- **Killzone's first visit relies on the VU interpreter:** from boot to frame
  9,300, VU1's micro code ran 715.5 million blocks, 663.7 million of them
  interpreted (92.8%); VU0's 49.3 million, 45.2 million interpreted.

## Timed (2026-12-22 and 2026-12-23)

After the checks, with nothing else of the session's running, at below-normal
priority on a desktop of its own (`batch97k.ps1`, `chain97.ps1`,
`ext97.ps1`). Every run of every timing was the session at every
fingerprint to the scene's end; every run at the console's pace was held to
it from 100 frames before its scene.

- **The rounds:** the request's four orders, A B D C, B C A D, C D B A and
  D A C B, one to a round in turn. Uncapped, four rounds (2026-12-22, 03:47
  to 08:29); Killzone's first visit held to 50 Hz, eight (08:29 to 09:11);
  each game at its pace, four (09:11 to 15:33). Then the extension, on
  2026-12-23: two more of the first visit (rounds 9 and 10, 00:35 to 00:46),
  six more of each game at its pace (rounds 5 to 10, 01:02 to 10:39), one
  more of Jak 3 at its pace (round 11, 10:39 to 11:26, below), and six more
  uncapped of Killzone, Gran Turismo 3 and Jak II (rounds 5 to 10, 11:26 to
  12:39). Six more uncapped of Ratchet & Clank 2 and Jak 3 were left out at
  the maintainer's word (their answers, below). Rounds 5 to 8 take the four
  orders again, 9 and 10 A B D C and C D B A, one the other backwards, so
  that over the ten each build of every pair runs first in five; Jak 3's
  round 11 takes D A C B, the order of the round it stands in for.
- **Each comparison** is the mean of the per-round ratios of the two builds'
  runs in the same round (each thread's processor time, the 99th percentile
  of the CPU thread's intervals, the slowest 1%; `pairs97.pl`), and for late
  frames the mean of the per-round differences of their counts
  (`late97.pl`: ratios of a few frames say nothing), with its standard error
  (SE); beside it, each build's own spread, the standard deviation (SD) of its
  runs, and the same in its rounds: each run as a share of the mean of every
  build's run of its scene in the same round (`spread97.pl`, "in its round").
  **Inconclusive** is a change within two standard errors of zero, or smaller
  than the larger of the two builds' SD in their rounds; where the plain SD
  would make it inconclusive too, the tables say so.
- **Late frames** are counted against the recording's own rate: one over the
  frame (20 ms at 50 Hz, 16.683 ms at 59.94 Hz, 16.667 ms at 60 Hz) by more
  than 0.5 ms.
- **Other work on the computer shows in the runs held to the pace.** Rounds 1
  and 2 at the pace, to about 11:06 (Jak 3 only in round 1), had more late
  frames on every side than the later runs (Killzone 7 to 34 a run against 0
  to 3; Jak 3 162 to 198 against 1 to 7), and the CPU thread's time of all
  four builds rose together by 2 to 5% from about 11:20, the slow kind of
  run. The four builds of a round share it. **Jak 3's round 4 at the pace:**
  C's run fell behind the pace from frame 92,737 to the scene's end, 2.5
  minutes (2,028 late frames, 19.5 s over the frame, the worst 51.63 ms), its
  CPU thread 76.3 s where every other Jak 3 run had 84.4 to 88.0 s: it waited
  rather than worked. An application was started on the computer at
  15:19:45, and the run's frame 92,737 came at about 15:19:50. B's run after
  it had 94 late frames, spread over its scene. That round is reported, and
  beside it Jak 3's ten rounds without it (1 to 3 and 5 to 11).

### Uncapped, the four builds (k)

Rounds 1 to 4 of all five games in the night of 2026-12-22 (03:47 to
08:29); rounds 5 to 10 of Killzone, Gran Turismo 3 and Jak II by day on
2026-12-23 (11:26 to 12:39), with other work on the computer: every thread
of every build 7 to 10% above the night's. Every run was the session at
every fingerprint. The CPU thread's time against A, with the standard error
where the change lies beyond two of them and beyond both builds' spread in
their rounds; A's own time in seconds, the mean of its runs:

| Uncapped, CPU thread | Rounds | A | B | C | D | D against B | D against C |
|---|---:|---:|---:|---:|---:|---:|---:|
| Ratchet & Clank 2 | 4 | 46.13 s | −1.85% ± 0.12 | −0.69% ± 0.11 | −2.81% ± 0.21 | −0.98% ± 0.31 | −2.14% ± 0.14 |
| Jak II | 10 | 10.30 s | −1.13% ± 0.29 | −2.09% ± 0.36 | −3.39% ± 0.38 | −2.29% ± 0.23 | −1.33% ± 0.30 |
| Jak 3 | 4 | 58.91 s | −2.89% ± 0.22 | −0.75% ± 0.21 | −4.04% ± 0.32 | −1.18% ± 0.26 | −3.31% ± 0.27 |
| Gran Turismo 3 | 10 | 11.25 s | −0.83% | −0.84% | −2.13% (a) | −1.28% (a) | −1.21% |
| Killzone | 10 | 15.01 s | −0.47% | −2.71% ± 0.35 | −2.75% ± 0.31 | −2.28% ± 0.38 | −0.03% |

(a) Beyond two standard errors (± 0.76 and ± 0.57), within the two builds'
spread in their rounds (2.28% and 1.64%): inconclusive (below).

The frames, against A: the scene's seconds and the 99th percentile of the
CPU thread's frame intervals (shorter is faster), and the slowest 1% as a
rate (higher is faster); marked as above, the spread in the round of the
last two computed as `spread97.pl` computes the others':

| Uncapped, frames | | B | C | D |
|---|---|---:|---:|---:|
| Ratchet & Clank 2 | Scene | −1.75% ± 0.11 | −0.60% ± 0.28 | −2.75% ± 0.31 |
| | 99th percentile | −0.50% | −0.05% | −1.67% ± 0.72 |
| | Slowest 1% | +0.53% | +0.10% | +1.09% |
| Jak II | Scene | +0.24% | −1.08% ± 0.30 | −1.12% ± 0.54 |
| | 99th percentile | +1.41% | −0.24% | +1.00% |
| | Slowest 1% | −1.79% | +0.12% | −1.07% |
| Jak 3 | Scene | +0.68% | +0.53% | −0.04% |
| | 99th percentile | +0.68% | +0.40% | +0.27% |
| | Slowest 1% | −1.06% ± 0.20 | −1.27% | −0.64% |
| Gran Turismo 3 | Scene | −0.69% | −0.92% | −1.91% |
| | 99th percentile | +0.81% | −1.41% ± 0.60 | −1.49% ± 0.60 |
| | Slowest 1% | −0.89% | +2.14% ± 0.93 | +2.69% ± 1.08 |
| Killzone | Scene | −0.42% | −2.42% ± 0.38 | −2.63% ± 0.29 |
| | 99th percentile | −0.52% | −2.06% ± 0.84 | −2.31% ± 0.91 |
| | Slowest 1% | +0.47% | +0.66% | +1.24% |

- **Fewer CPU seconds uncapped:** B in Ratchet & Clank 2, Jak II and Jak 3;
  C and D in all but Gran Turismo 3, whose ten rounds are inconclusive
  (below). Killzone's B is inconclusive, as at its pace and in its first
  visit.
- **Faster frames uncapped,** a shorter scene: Ratchet & Clank 2 with all
  three, Jak II and Killzone with C and D. The 99th percentile came faster
  with D in Ratchet & Clank 2, Gran Turismo 3 and Killzone, and with C in the
  last two; Gran Turismo 3's slowest 1% faster with C and D. Jak 3's scene is
  its GS thread's (79.2 of A's 80.2 s): fewer CPU seconds there, no faster
  frames.
- **Jak 3's slowest frames with B:** the slowest 1% 1.06% ± 0.20 slower, in
  each of the four rounds, beyond both builds' spread (0.76% and 0.36%). C's
  (−1.27%) and D's (−0.64%) lie the same way, inconclusive; counted anew, B'
  against A' −0.23%, inconclusive (below); at the pace, B's late frames 20.2
  a run against A's 22.9, within two standard errors. Whether it is B's, four
  rounds do not settle.
- **The other threads:** none took more time than A's beyond the rule but
  C's GS thread in Jak 3, 0.65% ± 0.31 over four rounds (their spread 0.47%),
  its scene 0.53% longer (inconclusive): 0.51 s, where C's CPU thread saves
  0.44 s. B's GS thread there took 0.66% more (inconclusive) and D's 0.05%:
  they do not add up as the two changes do, and at the pace C's GS thread
  took 0.42% less (inconclusive). Less time: the VU thread with D in Ratchet &
  Clank 2 (−0.59% ± 0.16) and Jak II (−1.71% ± 0.52), with B in Jak 3
  (−0.73% ± 0.15), with C (−0.69% ± 0.31) and D (−0.64% ± 0.27) in Killzone,
  where C's GS thread also took 1.10% ± 0.36 less.
- **The combination:** D saves more than B wherever C saves on its own, and
  more than C wherever B does; in Killzone D is C, B's own saving
  inconclusive. It loses no gain.
- **Gran Turismo 3's ten rounds are inconclusive,** for an order the
  rotation did not balance: in rounds 5 to 10 the first Gran Turismo 3 run of
  a round, right after Killzone's four, took 6 to 8% longer on the CPU thread
  than the round's other three, and 4 to 8% on the other two, whatever its
  build, in five rounds of six (A's in rounds 5 and 9, B's in 6, C's in 7 and
  10; D's in 8 did not). None did in rounds 1 to 4, and no other game's runs
  differ by their place in a round. Counted anew, the first Gran Turismo 3
  run of rounds 8 and 9 did the same (below). Without the first run of rounds
  5 to 10: C −1.19% ± 0.23 (six rounds), D −1.09% ± 0.20 (seven), D against
  B −0.75% ± 0.16 (eight), beyond the spread of rounds 1 to 4 (0.27 to
  0.41%); B −0.20% and D against C +0.10%, inconclusive. That is what the
  pace shows (C −0.80%, D −0.97%, B and D against C inconclusive).
- **Jak II's slower kind of run:** six runs with B's modules on `a1`, B's and
  D's in rounds 1 and 2 and D's in f's rounds 1 and 2 (below), all on
  2026-12-22 before about 17:00, took 0.6 s more of the GS thread over the
  whole scene (10.00 to 10.16 s, where the other runs of their rounds had
  9.45 to 9.56) and a longer scene (11.22 to 11.52 s against 10.85 to 11.08),
  their CPU thread's time as in B's other runs and their pictures the same.
  None of the eighteen runs with B's modules since (rounds 3 to 10, f's 3 and
  4), none of B's code counted anew (ten), none of A's or C's here. Over the
  ten rounds B's GS thread +0.92% and its scene +0.24%, D's +0.69% and
  −1.12% ± 0.54: no slower scene that the rounds reproduce. The cause is not
  known. The base addresses of each process's modules were to be recorded
  beside rounds 5 to 10 (`bases97.ps1`), to see whether the kind follows
  them; no run of the kind came, and the script recorded only the first nine
  processes, for a reason not known.
- **The plain SD** of the CPU thread: Ratchet & Clank 2 and Jak 3, whose four
  rounds ran in one night, 0.15 to 0.48%, and every change the table settles
  stands by it too; Jak II, Killzone and Gran Turismo 3 3.8 to 5.8%, the
  day's rounds 7 to 10% above the night's on all four builds, and by it none
  of theirs would.

### Each game at its pace, the four builds (kp)

Ten rounds of each game, held to its recording's rate from 100 frames
before its scene, Vulkan at 3x: rounds 1 to 4 on 2026-12-22 (09:11 to
15:33), 5 to 10 on 2026-12-23 (01:02 to 10:39), and Jak 3's round 11
(10:39 to 11:26) in the place of its round 4 (above). Every run was the
session at every fingerprint and held to the pace; every scene took its
time at the pace on every side, and what changes is each thread's work and
the late frames. The CPU thread's time against A, with the standard error
where the change lies beyond two of them and beyond both builds' spread in
their rounds; A's own time in seconds, the mean of its ten runs:

| At the pace, CPU thread | A | B | C | D | D against B | D against C |
|---|---:|---:|---:|---:|---:|---:|
| Ratchet & Clank 2 | 53.65 s | −1.99% ± 0.42 | −0.67% | −1.99% ± 0.05 | +0.02% | −1.31% ± 0.47 |
| Jak II | 16.32 s | −0.20% | −0.30% (a) | −1.11% ± 0.16 | −0.90% ± 0.25 | −0.81% ± 0.23 |
| Jak 3 | 88.11 s | −2.19% ± 0.13 | −0.75% ± 0.13 | −2.72% ± 0.18 | −0.55% ± 0.12 | −1.99% ± 0.14 |
| Gran Turismo 3 | 17.94 s | −0.28% | −0.80% ± 0.21 | −0.97% ± 0.24 | −0.69% ± 0.23 | −0.17% |
| Killzone | 19.30 s | −0.03% | −1.44% ± 0.20 | −1.60% ± 0.20 | −1.56% ± 0.23 | −0.15% |

(a) Beyond two standard errors (± 0.13), within the two builds' spread in
their rounds (0.43%): inconclusive.

| At the pace, late frames a run | A | B | C | D |
|---|---:|---:|---:|---:|
| Ratchet & Clank 2 | 1.5 | 1.6 | 2.5 | 1.3 |
| Jak II | 5.5 | 6.2 | 5.0 | 3.1 |
| Jak 3 | 22.9 | 20.2 | 19.6 | 21.4 |
| Gran Turismo 3 | 2.3 | 3.7 | 3.1 | 2.6 |
| Killzone | 4.9 | 3.6 | 4.3 | 4.5 |

- **Fewer CPU seconds at the pace:** B in Ratchet & Clank 2 and Jak 3; C in
  Jak 3, Gran Turismo 3 and Killzone; D in all five. The frames come at the
  console's rate on every side.
- **No worse frame pacing:** every build's late frames lie within two
  standard errors of A's in every game; C's worst late frame in Jak 3 was
  0.50 ms smaller (3.0 SE). Killzone's turn had no late frame on A, B or C,
  and one in ten runs on D.
- **Nothing moved to the other threads:** no VU or GS thread took more time
  than A's beyond two standard errors in any game; B's GS thread took less
  in Gran Turismo 3 (−0.40%) and Jak 3 (−0.37%). D's GS thread in Jak 3,
  0.35% over C's (3.5 SE), lies within their spread in the round (0.39%).
- **The combination:** D saves more than B wherever C saves on its own, and
  more than C wherever B does; it loses no gain. In Ratchet & Clank 2 D is
  B, C's own saving there inconclusive; in Gran Turismo 3 and Killzone D is
  C, B's own inconclusive.
- **Jak 3's round 4 kept** (eleven rounds): B −2.25%, D −2.64%, as without
  it; C −1.89% ± 1.15, inconclusive, its late frames 181 a run more than
  A's (± 184): the run of round 4 alone.
- **The plain SD** of the CPU thread is 1.4 to 2.7% (Jak 3 0.6 to 0.7%):
  rounds 1 and 2, on the morning of 2026-12-22, ran 3 to 6% below the rest
  on all four builds. In their rounds 0.11 to 0.78%. By the plain SD,
  Ratchet & Clank 2's B and D and Jak 3's B, C and D would stand, the rest
  be inconclusive.

### Killzone's first visit at 50 Hz, before its fight is compiled (kf)

Ten rounds in the request's orders: eight on 2026-12-22 (08:29 to 09:11)
and two on 2026-12-23 (00:35 to 00:46). Every run was the session at every
fingerprint and held to 50 Hz; the scene took its 52 seconds on every side,
and what changes is each thread's work and the late frames. Against A, with
the standard error where the change lies beyond two of them; the late
frames as the mean of the per-round differences of their counts a run:

| Against A | CPU | VU | GS | 99th percentile | Late frames | At the turn | Near it |
|---|---:|---:|---:|---:|---:|---:|---:|
| B | −0.19% | −0.14% | +0.29% | +0.09% | −2.8 | −0.2 | −0.2 |
| C | −0.94% ± 0.08 | −0.21% | −0.22% | +0.02% | −1.8 | −0.2 | −0.1 |
| D | −1.07% ± 0.14 | −0.16% | +0.02% | −0.06% | −2.4 | 0.0 | −0.1 |

- **The first visit's saving is the IOP's:** C's and D's CPU thread take
  about 1% less, beyond their spread in the round (SD 0.20 to 0.32%); D
  against C −0.13%, against B −0.88% ± 0.15. B's is inconclusive. The plain
  SD would make every one of them inconclusive (1.73 to 1.94%: the two
  rounds of 2026-12-23 took 4.5% longer on all four builds than the eight of
  the day before).
- **The turn keeps 0.13's gain on all four:** 0.1 to 0.3 late frames a run
  there (A 0.3, B 0.1, C 0.1, D 0.3), where there were seven before ADR
  0095; over the whole scene A 7.8 a run, B 5.0, C 6.0, D 5.4. Every
  difference lies within two standard errors.

### The working tree's runtime against 0.13's code (f1 against a1)

What the two changes add to the runtime, a test where a block is formed and
a list written at a session's end, with D's modules on both sides; f1
counted and built as a1 was.

- **Killzone's first visit at 50 Hz** (ff, ten rounds: four on 2026-12-22,
  18:00 to 18:10, six on 2026-12-23, 00:47 to 01:02): f1's CPU thread
  −0.72% ± 0.11, beyond both runtimes' spread (SD 0.27% and 0.31%, in their
  rounds 0.17%); VU −0.11%, GS +0.04%, the 99th percentile −0.01%, all
  inconclusive. Late frames: a1 3 in ten runs, f1 none; at the turn and near
  it none on either.
- **Uncapped** (f, four rounds, 2026-12-22 15:33 to 17:59, in turns AB,
  BA, BA, AB; the six more were left out at the maintainer's word): f1's CPU
  thread −1.86% ± 0.37 in Ratchet & Clank 2, −1.51% ± 0.38 in Jak II,
  −0.75% ± 0.23 in Jak 3 and −0.57% ± 0.16 in Killzone; +0.01% in Gran
  Turismo 3, inconclusive. Ratchet & Clank 2's frames came faster: the
  scene 2.36% ± 0.62 shorter, the slowest 1% 3.36% ± 0.38 faster.
- **Jak 3's GS thread** took 0.59% ± 0.11 more with f1 and its scene was
  0.38% ± 0.15 longer, the 99th percentile 0.52% ± 0.16. The two changes add
  no work to the GS thread; f1 and a1 differ there only as two runtimes
  built from profiles counted apart do, and a release counts its profile
  again. Why, over four rounds, is not known.
- **The computer was busier** in rounds 3 and 4 (6 to 10% more of every
  thread on both sides), so each runtime's plain SD is 3.6 to 4.9% (Jak 3
  1.6 to 1.8%); with two builds the two standard errors decide.

### B against A, their counts of play counted anew (A' and B')

The request's "fresh profiles made with the same input for each build":
the four games with counts of play, A' and B' each counted anew on the same
session (Checked, above), then timed uncapped in turns (`batch97r.ps1`,
2026-12-22 18:10 to 2026-12-23 00:34). First a gate, one run of each scene
on each with VU1 on the CPU thread: A's fingerprints, EE cycles and
interpreted share on both. Then ten rounds of Gran Turismo 3, Jak II and
Ratchet & Clank 2, and four of Jak 3, A' first in
the odd rounds; every run the session at every fingerprint compared. B'
against A', with the standard error where the change lies beyond two of
them; the rest are inconclusive. The 99th percentile is of the CPU thread's
frame intervals (shorter is faster), the slowest 1% their rate (higher is
faster):

| B' against A' | Rounds | Scene | CPU | VU | GS | 99th percentile | Slowest 1% |
|---|---:|---:|---:|---:|---:|---:|---:|
| Ratchet & Clank 2 | 10 | −2.45% ± 0.09 | −2.46% ± 0.07 | +0.02% | +0.06% | −2.27% ± 0.12 | +2.26% ± 0.18 |
| Jak II | 10 | −0.75% ± 0.15 | −1.22% ± 0.25 | −0.18% | +0.05% | −0.07% | −0.12% |
| Jak 3 | 4 | +0.21% | −2.14% ± 0.17 | −0.29% | +0.28% | +0.11% | −0.23% |
| Gran Turismo 3 | 10 | −0.13% | −0.36% | +0.07% | −0.20% | +0.30% | −0.98% |

- **B's saving holds counted anew** in Ratchet & Clank 2, Jak II and Jak 3,
  each larger than both builds' spread of the CPU thread, plain (SD 0.18 to
  0.20%, 0.65 to 0.78%, 0.16 to 0.29%) and in their rounds (0.11%, 0.41%,
  0.18%). The VU and GS threads took the same time in all four: nothing
  moved to them.
- **Gran Turismo 3's is inconclusive:** in round 8 B''s run, and in round 9
  A''s, took 7% longer on all three threads, each the first Gran Turismo 3
  run of its round, as in the four builds' rounds 5 to 10 (above); the other
  eight rounds lay between −0.84% and +0.04%.
  Every round counts.
- **Frames:** Ratchet & Clank 2's came faster uncapped, the scene 2.45%
  shorter and its slowest 1% 2.26% faster; Jak II's scene was 0.75% shorter.
  Jak 3's scene is its GS thread's (80.6 of 82.7 s): fewer CPU seconds, no
  faster frames.
- **Jak II's slower kind of run** (the four builds uncapped, above) came in
  none of the twenty: their GS thread 9.70 to 9.81 s.
- **Killzone** has no counts of play, on any side: its immediate update is
  its only comparison.
- **Against the immediate update** (the four builds uncapped, above), kept
  apart: B against A −1.85% in Ratchet & Clank 2 (four rounds), −1.13% in
  Jak II (ten), −2.89% in Jak 3 (four), Gran Turismo 3 inconclusive; counted
  anew −2.46%, −1.22%, −2.14% and inconclusive. The absolute times of the
  two are not compared: these rounds
  ran in the evening, with the computer busier than in the night of the four
  builds' first rounds, and A' differs from A in its counts.

## What the request asked, and what is left

Done as the request has it, each in its section above: the baseline on
clean copies with its 4,254 checkpoints and the control of an unchanged
rebuild, runtime and modules (How it is read; The starting point measured);
both processors profiled in all five games, grouped over every block, with
the two extra checks kept out of the five comparisons (Where the time went;
What was tried); each candidate for VU0 and for the IOP made and timed on its
own; the checks before the timings, with the game state, the pictures, the
sound and the cycles of D against A in all six scenes (Checked); the four
builds in the request's rotation, uncapped and at each game's pace, extended
to ten paired rounds at the pace in all five and uncapped in Killzone, Gran
Turismo 3 and Jak II, and Killzone's first visit at 50 Hz in ten (Timed);
fresh profiles of play for A and B (Timed).

Left, or done otherwise than the request has it:

- **Fewer than ten paired rounds,** at the maintainer's word (their answers,
  below): uncapped, Ratchet & Clank 2's and Jak 3's four builds four, f1
  against a1 four (ten at Killzone's first visit), and Jak 3 counted anew
  four, where the request asks for ten for gains under 2% and close calls.
  Every change they settle lies at least three standard errors from zero and
  beyond both builds' spread; what four rounds leave open is in the next
  point.
- **Open:** Jak 3's slowest frames uncapped with B (1.06% slower over four
  rounds; not seen counted anew, with D or at the pace); Jak 3's GS thread
  uncapped with C (+0.65%) and with f1 (+0.59%), over four rounds, neither
  at the pace; Jak II's slower kind of run with B's modules on `a1`, six runs
  on 2026-12-22 and none since, its cause not known; why Gran Turismo 3's
  first run of a round took longer by day.
- **Two candidates were not timed in all five titles** ("Measure each
  candidate in all five titles"): VU0's provider made shorter (`b3`) in
  Killzone, Jak II and Gran Turismo 3 (eight rounds) and Ratchet & Clank 2's
  waits (six), and v, VU0's flags and P and Q whole, in the same (ten and
  six); neither saved the CPU thread time anywhere it was timed, and neither
  was timed in Jak 3 or in Ratchet & Clank 2's scene, where VU0's provider
  has 0.90% and 6.07% of the CPU thread. Dropped on what was measured; a
  retest in those two would settle them. f and g were dropped on a
  reproducible slowdown in one title, which the request rejects whatever the
  others show.
- **Not tried:** the lookup of RAM for the IOP's jumps through a register,
  whose condition ("If indirect jumps are expensive") the profiles did not
  meet, and `Runner::Run` out of line, for want of the new evidence the
  request asks for (What was tried, "Not tried").
- **Gran Turismo 3's rate:** 60 Hz, its recording's own, where the request
  names 50 Hz or 59.94 Hz.
- **"Keep builds, cache conditions and background load matched":** the four
  builds of a round shared the computer's state; one run held to the pace,
  Jak 3's C in round 4, had an application started during it, and is
  reported apart (Timed).
- **"Only claim visible smoothness after checking normal play":** nobody
  played the builds. What is claimed is processor time, and the frames'
  times measured without a window.
- **The maintainer's folders** keep 0.13's programs until 0.14 is released,
  at their word (their answers, below). What an update does to each (B:
  every file of a folder's EE code compiled again, and the functions holding
  VU0 instructions without their counts until the folder counts again; C:
  nothing until a session played with the new runtime writes its list, then
  a relink of the IOP module) is in What was tried.
- **Compile time** was out of scope and not timed but for what B's update
  compiles (Killzone's 101 files of 122 in 193 s) and C's relink (about a
  second).

## The session's choices, for the maintainer to decide otherwise

- **One runtime on every side of the four builds,** 0.13's code counted
  here (`a1`): B, C and D differ from A only in their modules, the generated
  code and its link, which is where both kept changes are. What they add to
  the runtime, a test where a block is formed and a list written at a
  session's end, is timed apart: `f1` against `a1`, on D's modules.
- **One clamp mode for all of a folder's EE code,** the mode the game is
  played in: PCSX2's GameDB, else the game's own settings file, else PCSX2's
  default. A block made for another mode than the machine is in runs
  interpreted; it is not compiled once for each mode. The mode changes only
  where PCSX2 applies a game's settings, when its executable starts: in
  Killzone, 102 blocks of the boot, 942 EE cycles.
- **The module version stays 9:** the mode is in bits of a field modules
  already have, clear in those made before.
- **The IOP's order:** most runs first in the session that writes the
  folder's first list, ties by the block's key, each later session's new
  blocks after it, as ADR 0044 orders the game's functions. A list once made
  is not sorted again by later sessions' counts, and a folder made with 0.13
  keeps its link until a session played with the new runtime writes one.
- **C's orders came from another recording than the one timed,** so that the
  gain timed is not that of an order made from the very run (Killzone's
  first order, `-io`, was). Ratchet & Clank 2 has one recording; its order
  was counted to frame 10,800, before its scene.
- **Ratchet & Clank 2's copy interprets 3.73%** of the EE's cycles, as 0.13
  left its folder: the request's clean copies, the same on every side.
- **Gran Turismo 3 at 60 Hz,** its recording's own rate (`pace.txt`): the
  European release as its session runs it. The request names 50 Hz or 59.94
  Hz.
- **Not tried, by the request's own rules:** a lookup of RAM for the IOP's
  jumps through a register, and `Runner::Run` out of line ("Not tried",
  above).
- **Earlier rounds are cited, not pooled:** the trials' rounds (C's ten,
  B's eight in Jak 3) are reported beside the four builds' and never averaged
  with them.
- **Pictures and sound** were compared by their fingerprints every 300
  frames, not looked at.
- **v's and the dispatcher's saving of VU1's time** was put to the
  maintainer, not kept: the request's rule is the main CPU thread's. Not
  taken up now, at their word.
- **"Within that variation"** is read as within the larger of the two builds'
  standard deviations in their rounds: each run as a share of the mean of
  every build's run of its scene in the same round. The request asks that the
  background load be matched. Within a round it is, the builds running in
  turn; from one round to the next it was not. On 2026-12-22 the runs at the
  console's pace rose 2 to 5% together from about 11:20, and from 16:45, with
  other programs started on the computer, every uncapped run of both sides
  took 6 to 10% more of the CPU thread than in the night. Over the rounds as
  they are, the SD holds that drift (3.6 to 4.9% of the CPU thread in four
  games in f), larger than any change, and nothing could be concluded from
  rounds run while the computer was in use. The plain SD is shown beside it,
  and a change it would make inconclusive is marked. This reading was chosen
  after the drift was seen, for that reason; in the night's four uncapped
  rounds the two are alike (0.1 to 0.8% of the CPU thread). With two builds a
  round's mean is their own, and the spread in its round is half that of
  their difference: there the two standard errors decide.
- **Late frames compared as counts,** the mean of the per-round differences,
  not as ratios.
- **Jak 3's round 4 at the pace,** disturbed by an application started on the
  computer, is reported, and ten rounds without it are compared, one more
  round having been run for them.
- **The comparison counted anew** had ten rounds of Gran Turismo 3, Jak II
  and Ratchet & Clank 2, and four of Jak 3, whose immediate gain was over 2%.
  Its gain counted anew came to 2.14%, each round 1.85 to 2.53%, at the
  request's line of 2%. Six more rounds were queued, and left out at the
  maintainer's word (their answers, below).
- **Gran Turismo 3's uncapped rounds read without the first run of rounds 5
  to 10** as well as all ten as they ran (Timed, the four builds uncapped):
  an effect of a run's place in its round, found after the rounds and not
  foreseen. By the request's rule over the ten as they ran, Gran Turismo 3's
  uncapped changes are inconclusive, and the record says so.

## The maintainer's answers

- **2026-12-23, about 09:43,** while the extension ran: "Can we try to skip
  some unnecessary tests and do this faster?" Asked how much ("Yes, we can
  cut a lot. The paced rounds of all five games are 95% done (about an hour
  left, until ~10:40). After them, about 14 hours of tests remain, ending
  ~01:10 tomorrow. How much should I skip?"), they chose "Trim to ~3 hours
  (Recommended)": "Finish the paced rounds and Jak 3's tenth paced round,
  then six extra uncapped rounds of only Killzone, Gran Turismo 3 and Jak II
  (~70 min), noting where Jak II's modules load. Skip the extra uncapped
  rounds of Ratchet & Clank 2 and Jak 3 (5.9 h), the runtime-only check's
  extension (3.7 h), the separate Jak II test (1.1 h) and the extra
  retrained Jak 3 rounds (1.9 h). Done ~12:35. Ratchet & Clank 2 and Jak 3
  keep ten rounds at normal speed but only four uncapped, fewer than your
  request's ten for small gains." Read as: the request's ten paired runs
  hold at each game's pace in all five, and uncapped in Killzone, Gran
  Turismo 3 and Jak II; uncapped, Ratchet & Clank 2's and Jak 3's four
  builds have four rounds, f1 against a1 four (ten at Killzone's first
  visit), and Jak 3 counted anew four.

Put to them on 2026-12-23 with these results, eight questions:

1. "Keep the VU0 change? I recommend yes: about 2–3% less CPU time in
   Ratchet & Clank 2 and Jak 3, and in Jak II uncapped, still there with
   retrained counts. If not, it is removed from the code."
2. "Keep the IOP change? I recommend yes: 0.75–2.7% less in Jak II, Jak 3,
   Gran Turismo 3 and Killzone, and in Killzone's first visit."
3. "The VU1 savings found along the way: two trials, the dropped VU0
   provider change and the one that writes VU0's flags whole, saved
   1.2–1.4% of the VU thread's time in Killzone and Jak II. That is outside
   this request. Take them up later as a VU1 step of their own? I recommend
   not now."
4. "Commit everything with ADR 0097 to main? I recommend yes. […]"
5. "Push main to GitHub right after the commit? This also updates the
   website. I recommend yes."
6. "Release it as 0.14? I recommend yes. It costs a few hours of the
   computer for the release checks, and each folder recompiles its game
   code at the update."
7. "Give your eleven game folders the new programs? I recommend doing it
   with the release, not before."
8. "Delete the measurement copies in `build\measure\vi97` (game copies,
   runtimes and kit), keeping the scripts, logs and notes? I recommend
   after the release, as with 0.13's."

Their answer:

> 1. Yes
> 2. Yes
> 3. Not now
> 4. Yes
> 5. Yes
> 6. Yes
> 7. With the release
> 8. After the release

How it is read:

1. **B is kept:** VU0's clamp mode compiled into the game's code (What was
   tried).
2. **C is kept:** the IOP's module linked in the order its sessions run it
   (What was tried).
3. **The VU thread's savings found along the way are not taken up now:**
   `b3`'s in Killzone and v's in Killzone and Jak II (Tried and dropped).
   They stay in these records for a later step on VU1.
4. **Committed** with this record, its entry, the app-log, the history,
   `CLAUDE.md`, and the test counts the website and the README give.
5. **Pushed** right after.
6. **0.14 is made with them,** as 0.13 was, as far as a draft whose notes
   they read first, and published at their word
   ([ADR 0099](0099-0-14-is-released.md)).
7. **Their game folders are given 0.14 once it is published,** from their
   PS2Native folders made again from its commit, as "A release" in
   `docs/development.md` has it (step 9). At the update each compiles its
   EE code again (B); after its first session with 0.14 it links its IOP
   module in the order that session ran it (C).
8. **`build\measure\vi97`'s copies are deleted after the release:** the
   game copies, the runtimes and the kit (56 GB in all, 45 GB of them the
   games); its scripts, logs and notes are kept.

## The request

The maintainer's message, 2026-12-21, as they sent it: two blocks of
pasted text and nothing else, taken as their words. The first links to a
page, "Five-game benchmark and correctness checks"; the second is that
procedure.

> Reduce the processor time PS2Native spends running the PS2’s first vector unit (VU0) and I/O processor (IOP) during compiled gameplay. Pursue savings even when the game already keeps the console’s pace.
>
> # In scope
>
> - **Give all five games equal priority.** Investigate both processors in Ratchet & Clank 2, Jak II, Jak 3, Gran Turismo 3 and Killzone. Report each game separately.
>
> - **Optimize VU0 and the IOP independently.** Check each change on its own and compare the combination when both help.
>
> - **Focus on compiled gameplay.** Rebuild game modules if changing generated code improves gameplay.
>
> - **Preserve 0.13’s gains.** Check Killzone’s first right turn separately at 50 Hz, before the fight has been compiled.
>
> # Out of scope
>
> - Reducing compile time.
>
> # Proposed implementation
>
> ## 1. Establish a baseline for all five games
>
> Use isolated copies of the 0.13 game folders. Confirm the original replays match all 4,254 checkpoints through the five endpoints. Keep the existing modules, then rebuild unchanged code as a control so a change in compiler settings or training data cannot pass for a speedup.
>
> Test both processors in every game. The last column shows the share of main CPU thread samples in compiled IOP code in earlier profiles. Treat those percentages as a starting point for investigation.
>
> | Game | Replay frames | First VU0 check | Compiled IOP code |
> | - | -: | - | -: |
> | Ratchet & Clank 2 | 59,700–64,500 | Pausing and resuming waits | 5.62% |
> | Jak II | 19,500–22,500 | Vector arithmetic, flags and exits | 10.11% |
> | Jak 3 | 90,000–102,000 | Vector instructions and runtime calls | 7.56% |
> | Gran Turismo 3 | 9,600–14,400 | Direct vector instructions while driving | 8.74% |
> | Killzone | 6,700–9,300 | VU0 starts, pauses and transfers | 11.12% |
>
> **Baseline check.** Save the main CPU time, other thread times, elapsed time, frame intervals, cycle counts, picture and audio for each scene. Compare every later build with the same game and input.
>
> ## 2. Locate the expensive operations
>
> Collect fresh profiles with symbols for all five games. Measure VU0 program starts, pauses, register transfers, flag updates and vector arithmetic. Separate IOP block entry, memory access, event checks and jumps. The old profiler lists only the hottest instructions, so group samples across all blocks before choosing a change.
>
> **Decision point.** Rank the costs in each game. Prefer work shared by several games where the evidence supports it. Test expensive operations separately when the bottlenecks differ. Record small or uncertain costs without forcing a change.
>
> ## 3. Test VU0 changes independently
>
> **Waits and transfers.** Ratchet & Clank 2’s full replay recorded 1.31 billion waits that the runtime already skips ahead through. Check the cost of resuming, updating flags and accounting for cycles during the timed scene. If short cycle budgets dominate, test a shortcut that reaches the same instruction with the same flags and cycle count.
>
> **Compiled vector instructions.** A shared block accounted for 3.65% of earlier CPU samples in Jak II and 0.51% in Jak 3. Compare arithmetic, status updates and exits across similar blocks. Test a general improvement to the operation that takes the most time.
>
> **Other VU0 paths.** Check direct instructions in both Gran Turismo 3 recordings and the cost of starting and resuming VU0 in Killzone. Neither game showed Ratchet’s particular wait loop. Measure each candidate in all five titles.
>
> An earlier attempt to move the main VU0 routine into a separate function ran slower in Ratchet & Clank 2 and Jak II. Reconsider that change only with new evidence and matched training profiles.
>
> ## 4. Test IOP changes independently
>
> In the five saved runs, the IOP executed every block from compiled code. The same short return sequence appeared in all five games but took only 0.10–0.27% of CPU samples in the four profiles that identified it. Measure the combined cost of similar exits before changing how they work.
>
> **First candidate.** If indirect jumps are expensive, test a faster lookup when the next block lies in RAM. Keep the normal lookup for other destinations. If memory access or event checks cost more, investigate those first. Previous work found no gain from caching the dispatcher’s last block.
>
> For example, a two-instruction return charges two IOP cycles. If an event changes the destination, the IOP must follow the new destination. A shortcut that keeps using the old return address fails the test.
>
> ## 5. Check correctness before accepting timings
>
> Test each shortcut and its fallback against the existing reference code. Confirm the compiled self-tests run, compare state at event boundaries and test module swaps. Check all five games with normal threading restored. Investigate any difference in game state, picture, audio or cycle count before continuing.
>
> **Killzone regression check.** Recreate the opening-only game folder on a copy. Measure the right turn at frames 7,050–7,090, nearby frames and the entire fight. The fully compiled replay alone cannot test the original hitch.
>
> ## 6. Compare the four builds
>
> Time 0.13, VU0 only, IOP only and both together. Rotate their order over four rounds, first uncapped and then at each game’s normal speed. Extend close comparisons and gains under 2% to at least ten paired runs. Keep profiling and diagnostic counters out of final timings.
>
> Compare each change with 0.13 and the combined build with each change alone. If the combination loses a gain, isolate the interaction before deciding what to keep. Based on six prior passes of 930–934 seconds each, four builds over four rounds would take about 4.1 hours for uncapped replays alone.
>
> # What counts as a win
>
> - **Less CPU work.** Keep a change if it saves main CPU time in at least one game without shifting the cost to other threads. The saving must exceed both normal variation and two standard errors. It counts even at a steady frame rate.
>
> - **Consistent gameplay.** Reject reproducible slowdowns or worse frame pacing in any title. Check late frames against the recording’s actual rate, 50 Hz or 59.94 Hz.
>
> - **Correct results.** Require the same game state, cycles, picture and sound. Treat a skipped test as unverified.
>
> Report the results per game and per change, with a reason to keep, drop or retest each candidate. Include the modules that need rebuilding and any remaining uncertainty.
>
> # Technical details
>
> The benchmark procedure includes recording IDs, training inputs, test cases, comparison order and the rules for close results. Historical evidence comes from ADRs 0094–0096 and the saved profiles and logs in `build/measure/g94` and `build/measure/k95`.
>
> [Five-game benchmark and correctness checks](page\:page_05f80fcb72b88191b0e5dea92339c714)

> Measure the CPU cost of compiled gameplay separately for each title. Check that the emulator still produces the same game state and keeps the right pace before treating a faster run as an improvement.
>
> # Replay inputs
>
> Run from boot. Only time the listed frames. The checkpoint counts cover everything through the end of the scene, including boot. Together, the five primary sessions contain 4,254 checkpoints through those endpoints.
>
> | Game | Recording | Timed frames | Checks |
> | - | - | -: | -: |
> | Ratchet & Clank 2 | `20261217-111918` | 59,700–64,500 | 1,290 |
> | Jak II | `20261214-224855` | 19,500–22,500 | 450 |
> | Jak 3 | `20261214-214206` | 90,000–102,000 | 2,040 |
> | Gran Turismo 3 | `20261215-093955` | 9,600–14,400 | 288 |
> | Killzone | `20261117-221825` | 6,700–9,300 | 186 |
>
> Start with clean copies of the 0.13 folders in `build/kit/games`. Preserve each recording’s controller input, clock, patches, BIOS, memory cards and settings. The Ratchet & Clank 2 and Jak II recordings have no card snapshots. Match that condition. Keep all personal saves and original sessions untouched.
>
> Use `build/measure/k95/runs95.ps1` as a reference. Its old test folders were removed. Point the new runs at the copies and put logs in a fresh directory. Confirm the selected VU and IOP blocks run compiled during the measured interval.
>
> **Extra checks.** Use frames 25,800–29,100 of the same Ratchet recording to confirm wait handling. For Gran Turismo 3, use `20261214-234422` from 15,050 to 91,500 to profile more driving and license tests. Keep these out of the primary five comparisons.
>
> # Build comparable variants
>
> **Establish the baseline.** Keep shipped 0.13 (`f81a51c`) as the reference. Record the working revision, compiler, flags, patches, modules, captures and profiles. First rebuild unchanged code at the same staging path used for trials. Check for changes in behavior or time caused by the rebuild itself, especially where profile data depends on file paths.
>
> **Separate the profiles.** Train each distinct runtime on the same seven inputs from `build/pgo/training.txt` using disposable copies. Verify the replay checkpoints explicitly. Keep the VU1 worker, PCSX2 patch 0007 and other settings fixed across variants.
>
> **Match the game modules.** Keep each game’s captures and profile state fixed for the initial comparison. Four games have `captures/profile.profdata` and a pending recount. Killzone has neither. Keep Killzone’s game modules unprofiled on all sides. Record any profile warnings.
>
> If generated code changes, also compare fresh profiles made with the same input for each build. Use a separate recording where available. For Ratchet, the only recording’s first 10,800 frames end well before the benchmark. Keep the immediate update and retrained results separate.
>
> **Control what changed.** Reuse identical modules when only the runtime changes. For header or generator changes, rebuild affected modules from matching captures. Verify that an incremental update and a clean build agree at the same path. Test that unchanged 0.13 modules still load when their interfaces stay compatible.
>
> Sources include `docs/development.md` lines 637–653, 698–708, 1258–1274 and 1323–1341, `wizard/remake_main.cpp` lines 127–168 and ADR 0096.
>
> # Find and test candidates
>
> **Profile on copies.** Collect source and function information using `PS2N_LINE_TABLES` on a profiling copy. Confirm the profiles resolve the game, VU and IOP modules. Keep profiling, extra counters and traces out of the final timings.
>
> **VU0.** Split waits first encountered in `WaitBlock` from resumed waits in `Runner::Wait`. Count the available cycles and loop lengths within the scene. Check `GoRound`, flag conversion and register transfers before specializing a common case. Preserve the precise resume point, visible flags, interrupts and cycle totals.
>
> **Generated vector code.** Compare direct vector instructions with calls back to the runtime. Inspect the shared Jak block beginning with key `2623641b` and group similar operations across games. Test general arithmetic, flag or transfer improvements only where they account for meaningful time. Preserve floating-point results, clamping, flags and synchronization.
>
> **IOP.** Group samples across the full set of blocks. The current report lists only the hottest instructions. Measure direct exits, indirect jumps, event checks, register access and memory operations. If indirect lookup dominates, compare a RAM lookup against `Find` for all three RAM mappings, mirrors and edge addresses. Keep the normal path for ROM, missing blocks and invalid targets.
>
> **Check control flow.** A jump through a register must honor its delay slot. If an event changes the destination or a store overwrites the next block, execution must use the updated state. Compare cycle counts even when the time available is zero.
>
> Relevant sources are `runtime/vu_interp.cpp`, `runtime/include/ps2n/ops_vu0.h`, `runtime/include/ps2n/recomp.h`, `recompiler/src/codegen.cpp`, `recompiler/src/iop_codegen.cpp`, `runtime/include/ps2n/iop_recomp.h`, `runtime/include/ps2n/iop_ops.h` and `runtime/iop_provider.cpp`.
>
> # Correctness before timing
>
> - Run `selftest/vu-compiled` and `selftest/iop-compiled` with their captures present. Check that 150 VU programs per unit and setting and 1,500 IOP programs run compiled. Record failures and skips separately.
>
> - Check `vuwait`, `vu`, `iop_rpc`, `mc` and `pad` in the relevant lockstep, stock comparison and module swap tests. Add focused cases for the paths changed. Prove with diagnostic counters that every new shortcut and its fallback execute.
>
> - In deterministic comparisons, check state at event boundaries and investigate the first difference. For normal gameplay, restore the VU1 worker, compare every recorded checkpoint through the endpoint, match EE cycles and compare picture and sound. Run the full applicable test suites on the final code.
>
> # Measure and interpret the results
>
> **Uncapped.** Run Vulkan at 1× with the VU1 worker active. Use `-Marks` at both scene boundaries. Subtract the starting processor time from the ending value for each thread. Report main CPU seconds, VU1 and graphics seconds, elapsed time, the 99th percentile frame interval and the 1% low.
>
> **Console pace.** Run Vulkan at 3×. Start `-ConsolePaceFrom` 100 frames before the scene, then collect intervals with `-Pace`, `-PaceFrom` and `-PaceIntervals`. Confirm the expected interval count with no skips. Use each replay’s frame budget plus 0.5 ms to identify late frames. Report their count, worst interval and total time over budget.
>
> **Killzone’s first visit.** Recreate an opening-only folder with the 0.13 wizard on a copy. Freeze those captures before replay and verify that the fight still relies heavily on the VU interpreter. Use the same `20261117-221825` input, start the limiter at 6,600 and measure 6,700–9,300. Compare the turn at 7,050–7,090, its surroundings at 7,000–7,140 and all 2,600 intervals. Confirm all 186 checkpoints.
>
> **Order.** Let A be the unchanged build, B VU0 alone, C IOP alone and D both changes. For each scene, rotate through `A B D C`, `B C A D`, `C D B A` and `D A C B`. Keep builds, cache conditions and background load matched. Compare B and C to A, then D to A, B and C.
>
> **Decision rule.** Use paired changes within each game. For small gains below 2% or close calls, extend the relevant comparisons to at least ten paired runs with balanced order. Report the mean change, its standard error and the variation between repeats of the same build. Treat changes within two standard errors of zero or within that variation as inconclusive.
>
> **What to report.** For each title, show processor time and frame pacing before and after each change, whether the combined build helped, correctness results and the evidence for keeping or dropping each candidate. Distinguish fewer CPU seconds from faster frame delivery. Only claim visible smoothness after checking normal play.
