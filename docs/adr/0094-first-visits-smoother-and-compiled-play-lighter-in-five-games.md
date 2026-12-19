# ADR 0094: First visits smoother and compiled play lighter, in five games

- Date: 2026-12-18
- Status: accepted (the maintainer's request, below); done on copies,
  checked and timed, committed and pushed at their word (2026-12-19). Not
  released ("Not yet"), not in their game folders. The check in a window
  they said "Ok" to, which the host does not allow with a session run
  again, made at the console's pace without a window at their "b": Ratchet
  & Clank 2's first visit kept the console's pace with both runtimes; with
  this one's fewer of its frames came a little late, and about as many came
  later (inconclusive by the request's rule); the host's two new options
  and the check's records committed and pushed at their word, and the one
  frame late in every round with this one's runtime left as it is
  ("Leave it"). Jak 3's slowest frames taken as they are ("Accept them").
  Of the copies, the two of no use deleted at their word, the rest kept
  until the next release.

## Context

Speed during play comes first (ADR 0090). ADR 0093, on `main` since
2026-12-18 and not released, made Ratchet & Clank 2's first visit to a level
take 0.81 times 0.12's time. The maintainer then sent this session a request
of their own: two blocks of text and nothing else, quoted whole at the end
of this record ("The request"). It asks for first visits with fewer long
frames and compiled play that takes less processor time, in five games each
held to its own starting point, and proposes how: ten scenes, a baseline,
profiles, one change at a time, checks, and paired rounds.

## How it is read

- **The starting point** is `9f6d6eb`, `main` with ADR 0093, the working tree
  clean. Its runtime is built as a release's (link-time optimization) with
  the profile of play counted on that same code by the session that made ADR
  0093 (`build\measure\play93\play.profdata`, the seven training runs of
  `build\pgo\training.txt`): built with it, no function's counts are out of
  date. A runtime with a change is counted again on the same seven runs.
- **The ten scenes,** each game's session run again from boot, uncapped,
  drawn with Vulkan at 1x, PCSX2's VU thread on as the games are played, on
  copies in `build\measure\g94` (`setup94.ps1`, `runs94.ps1`). "First" has
  the code a player had before the scene; "compiled" has the scene compiled.
  - **Ratchet & Clank 2:** `20261217-111918`, frames 59,700 to 64,500, as ADR
    0093 timed it: the modules of the whole session until frame 54,000, then
    those of the opening and the first compile at the menu
    (`build\measure\play93\first`), or the whole session's throughout.
  - **Jak II:** `20261214-224855`, frames 19,500 to 22,500, where the
    recording interpreted 1.2 to 1.4% of the EE's cycles and 3 to 6% of the
    IOP's blocks. First: the folder's opening alone, what it had before that
    session, its first. Compiled: their folder's modules.
  - **Jak 3:** `20261214-214206`, frames 90,000 to 102,000, where the recording
    interpreted 15 to 25% of the EE's cycles. First: what the folder had
    before: its opening, the eight sessions before and the compiles at the
    menu until that session's of 21:43.
  - **Gran Turismo 3:** neither recording named has a first visit: the
    scene of `20261214-234422` interpreted 1.2% of the EE's cycles, that of
    `20261215-093955` none, and the folder predates the wizard's opening. So
    its first visit is a new player's: a folder made now by 0.12's wizard
    from the disc, every default, the opening played and compiled. The scene
    is `20261215-093955`'s frames 9,600 to 14,400, if it is driving and the
    run is the session there.
  - **Killzone:** `20261117-221825`, frames 6,700 to 9,300, the controller
    script's level. Its folder's three sessions are runs of that script, so
    that, too, has no first visit but a new player's, made as Gran Turismo 3's.
- **The additional scenes:** Jak 3's dip in `20261214-101252` is at frame
  789,601, an hour and more of running again for each run: tried once, after
  the rest, if the time allows. Gran Turismo 3's other recording is the scene
  above.
- **What is claimed:** the CPU thread's frame intervals and the threads'
  processor time in uncapped runs, which say so. "Confirm the effect in normal
  windowed play" would put a window, with its sound, on the maintainer's
  screen: not done without asking them (CLAUDE.md, "The computer is the
  maintainer's").
- **As every step:** measured first; nothing committed, pushed, released or
  put into their game folders without their word; a change that would alter
  how time is counted goes to them first.

## The starting point measured (2026-12-18)

One run of each scene with the starting point's runtime, uncapped, Vulkan at
1x, the VU thread on (`build\measure\g94\logs\v1-*`); the CPU, VU and GS
columns are each thread's processor time over the scene, the 1% low is the
slowest 1% of the CPU thread's intervals between frames, as frames a second.

| Scene | Frames | Scene s | CPU s | VU s | GS s | 1% low | Interpreted in the scene |
|---|---|---|---|---|---|---|---|
| Ratchet & Clank 2, first visit | 4,800 | 61.79 | 59.97 | 8.79 | 14.28 | 55.3 | EE 68.3%, VU 1.6% |
| Ratchet & Clank 2, compiled | 4,800 | 20.65 | 20.10 | 7.74 | 13.49 | 155.3 | none |
| Jak II, first visit | 3,000 | 12.55 | 11.65 | 4.51 | 9.80 | 147.2 | EE 1.3%, IOP 3.9% |
| Jak II, compiled | 3,000 | 11.94 | 10.82 | 4.44 | 9.79 | 144.4 | none |
| Jak 3, first visit | 12,000 | 87.23 | 79.40 | 37.99 | 79.58 | 72.0 | EE 20.7% |
| Jak 3, compiled | 12,000 | 82.14 | 62.34 | 37.42 | 79.71 | 72.1 | none |
| Gran Turismo 3, first visit | 4,800 | 14.93 | 12.56 | 7.53 | 10.10 | 176.7 | EE 0.08%, VU 0.8% |
| Gran Turismo 3, compiled | 4,800 | 13.94 | 11.50 | 7.24 | 9.96 | 182.3 | none |
| Killzone, first visit | 2,600 | 30.50 | 16.66 | 29.86 | 11.34 | 37.8 | VU 93.7%, IOP 0.3% |
| Killzone, compiled | 2,600 | 15.75 | 15.32 | 9.58 | 8.45 | 102.2 | none |

- **Every run was the session** at every fingerprint compared, and every run
  of a scene had the same EE cycles. Jak 3's replays held to the recording
  through frame 102,000, past the 60,000 frames earlier checks stopped at.
- **No stretch of 300 frames was under 99% of the console's pace** in any
  scene: uncapped, this computer runs every stretch faster than the console.
  A first visit's long frames show here only as the slow 1% of the intervals.
- **The thread that sets the pace:** the CPU thread in Ratchet & Clank 2,
  Jak II, Gran Turismo 3 and Killzone compiled; the GS thread in Jak 3, first
  visit and compiled alike (79.6 s of 82 to 87 s); the VU thread in
  Killzone's first visit (29.9 s of 30.5 s), where VU1's micro code is
  interpreted.
- **Gran Turismo 3's scene is driving** throughout: a timed lap at 150 to 200
  km/h in the pictures at frames 9,600, 10,800, 12,000 and 13,200.
- **How much one run differs from the next:** the same runtime ran Ratchet &
  Clank 2's first visit in 53.64 and 53.55 s, and Killzone's in 30.82 and
  31.41 s; between an evening and a morning the same run differs by more (ADR
  0091 saw 4 to 7%). Only runs made in turns are compared, as the request
  asks: the standard errors are those of the paired rounds below.

### Where the time went

The CPU thread sampled from each scene's first frame (`-TimeProfile
-ProfileFrom`, `logs\p1-*-profile.txt`, `p21`, `pv1`), the copies' own compiles
with line tables (docs/development.md, "Line tables in a folder's own
compile"). Shares of the CPU thread's samples:

- **Ratchet & Clank 2's first visit:** the EE interpreter's general step for
  what is not a plain instruction (`OtherStep`) 17.8%, almost all of it
  branches and their delay slots; the dispatcher (`ProviderExecute`) 10.5%,
  the interpreter's block (`RunRecBlock`) 9.1%; VU0's provider 4.5%; asking at
  compiled labels (`blockAsk`) 2.4%, and the interpreter at labels
  (`InterpretAtLabel`) 1.6%. The level's code is code over a compiled
  executable's: block after block, the dispatcher entered a compiled
  function, whose label only handed the block to the interpreter.
- **Ratchet & Clank 2 compiled:** VU0's provider 11.9%, 1.3 G of its 2.0 G runs
  waits passed at once (saving and restoring registers around them 1.5%, the
  status flags 1.8%); compiled micro code 10.9%; `cop2Instruction` 3.3%;
  PCSX2's event test 8.9%; the mixer 7.9%.
- **Jak II compiled:** `askAbout`, compiled code's check of a block on a page
  that is not write-protected, 2.2%: its words compared four at a time 1.24%,
  mostly waiting for the loads of the guest's memory, the last one to three
  one at a time 0.35%; PCSX2's event test 8.1%; VU0 3.7%; the mixer 9.8%.
- **Jak 3:** first visit, `OtherStep` 6.5%, `ProviderExecute` 3.2%; compiled,
  the CPU thread waits for the GS thread 24.6% of its samples; `askAbout`'s
  one-word tail 0.30%.
- **Gran Turismo 3,** the scene and a longer stretch of license tests (frames
  15,050 to 91,500 of `20261214-234422`, under Vulkan): PCSX2's event test 10.9
  to 12.7%, of it the VU thread's wake 2.2 to 2.7%; the mixer about 11%; the
  IOP's code and provider about 11%.
- **Killzone compiled:** the game's code 57% (its block starts 6.7%, its ends
  3.7%); PCSX2's event test 6.4%; the IOP 12.4%. Against Gran Turismo 3's
  driving: the event test a larger share there, the IOP's work a larger one
  here. With VU1 on the CPU thread ("compiled combat separately on the main
  thread", `pv1`): the scene 25.15 s; the game's code 37.5%, VU1's compiled
  micro code 24.6%, finding VU1's program at a start or a jump (`SearchProg`,
  `JumpTo`) 5.4%, the event test 4.3%, PCSX2's `mVU_XGKICK_` 4.1%.
- **Killzone's first visit,** VU1 on the CPU thread: the runtime 64%, the VU
  interpreter's blocks 12.5%. The three steps the request names (the address,
  the register advanced, the vector loaded: `EaH`, `ViAddK`, `LoadQ`) followed
  one another at most 827 million times in the whole run's 22.8 G
  interpreted VU1 steps (3.6%).

## What was tried (step 3)

One build held every candidate, each switched off by an environment variable
(`PS2N_TRIAL_OFF`), so that a candidate was timed against the same binary
without it; the switches were taken out before the checks.

### Kept: three changes to the EE's interpreter and dispatcher

All three are in `runtime/ee_provider.cpp`, and none in the reference
interpreter (`-interpreters reference-ee`).

- **C1, a block the label would only hand to the interpreter is carried out
  by the dispatcher.** Where a compiled function's label at the PC was told
  (ADR 0093's `Block::told`) that the interpreter carries out its block, the
  dispatcher carries it out itself, counted as the label counts it, without
  entering the function and leaving it again. A hint beside the dispatcher's
  table (`s_cache_interprets`) says where a label last did so; what the block
  was told decides, as the label's own check does: the same image, the
  function body, the images in use unchanged. Anything else enters the
  function as before.
- **C2, a branch that ends a block carried out by a function made for its
  instruction.** `BranchStep<op>` decides the branch before the delay slot,
  as `RunRecBranch` does: the link written first, the condition read, a
  likely branch not taken passing over its delay slot uncounted. The delay
  slot is carried out by its own step's function, and `BranchEnd` ends the
  block after it: the PC the branch decided, the idle loop where PCSX2's
  recompiler takes one (`kIdleLoop`, the setting `WaitLoop`), else the
  block's end as before. A branch that is not the block's last step, or not
  followed only by its delay slot, takes the general step as before.
- **C2b, a step that only takes its time** (`blocks::kCostOnly`: the word 0,
  `NOP`, in a delay slot or not, and a `DI` outside one, whose effect a later
  step carries out) is a step of its own that only goes on to the next, its
  eighths counted where the next step counts them.

In the screening, against the same binary with them off: Ratchet & Clank 2's
first visit 53.64 and 53.55 s with C1 and C2, 63.69 and 63.55 s without (C1
alone about 8%, C2 alone about 8.5%); the slowest 1% at 62.8 and 63.1 frames a
second, against 53.3 and 53.7. Jak II's first visit 12.53 and 12.55 s, against
12.57 and 12.59 s.

### Tried and dropped

- **C3, VU1's address, register advance and vector load as one step**
  (`EaH`, `ViAddK`, `LoadQ`), in the VU interpreter. Killzone's first visit,
  where only it could act (the scene's EE code is compiled), took 30.82 and
  31.41 s with the candidates on, 30.70 and 30.83 s with none; the VU thread
  29.96 and 30.38 s, against 29.84 and 29.94 s. At most 3.6% of the steps:
  dropped as the request says, the cost too small.
- **C5a, VU0's runs kept out of line** (`Runner::Run` not inlined into
  `Provider::Execute`), so that a wait passed at once would not save and
  restore the registers its callers keep. The CPU thread took 3.4% more time
  in Ratchet & Clank 2's compiled scene over two rounds, and 4.2% more in Jak
  II's in one: more than all of VU0's provider's share in Jak II. Keeping the
  function out of line changed
  `Provider::Execute`'s shape, which lost its counts of the profile of play
  with it; at best it would save 1.5% of Ratchet's compiled scene. Dropped
  without a profile of its own; not resolved.
- **C4, `askAbout`'s words compared as the first four and the last four,**
  for blocks of five to eight words. Not built: the one-word tail it would
  remove is 0.35% of Jak II's compiled scene and 0.30% of Jak 3's, under
  what three paired rounds can tell, whatever share such blocks have. The
  four-word compares cost more, but they wait for the guest's memory, which a
  first-and-last compare reads too.

### Not tried

- **The blocks C1 carries out chained to one another** (the interpreter's
  own chaining): with C1 and C2, the run of Ratchet & Clank 2 to the first
  visit's end entered the dispatcher 864 million times, and the dispatcher
  was still 13.4% of the visit's samples; at most 2 to 3% to gain, so left
  for later.
- **PCSX2's event test and its mixer,** the largest shares in Gran Turismo 3
  and among the largest elsewhere: they are PCSX2's code, which PS2Native
  changes only by a patch, at the maintainer's word (ADR 0050); ADR 0078
  measured the cheap changes there and kept none.
- **Killzone's first visit** is VU1's micro code interpreted: what shortens
  it is that code compiled, which a folder's compile after the session does.
- **Finding VU1's program** (5.4% with VU1 on the CPU thread): it tells
  programs apart as PCSX2's microVU does. A cheaper test is a step of its own.
- **A shortcut for VU0's runs of 16 cycles:** the distribution of the
  budgets VU0 is run with was not measured, so no shortcut was considered,
  as the request has it. Ratchet & Clank 2's compiled profile put VU0's
  provider's cost in the registers its callers keep and in its flags, which
  C5a went after.
- **Killzone's idle loop** is left as it is, as the request says.

## Checked (2026-12-19)

- **Two test programs of their own** (`tests/programs`), with what PCSX2's
  recompiler and its interpreter make of them, as there is no console
  recording of them. `branches` carries out the branches and jumps the
  console-recorded tests leave out (on the coprocessors' conditions, likely
  or not; `JR` and `JALR` with the link in other registers or none; branches
  that link and compare the link register), taken and not, their delay slots
  carried out or passed over; then a loop of such branches with an `EI` in
  each round, so that its event tests fall where the cycles counted for the
  slots passed over put them. `entries` changes a compiled function's words
  and calls it 20,000 times, entered from the dispatcher at each label
  (80,003 blocks carried out at labels in a compiled run). Each brings 42
  tests to a development tree and 43 to a release's.
- **The tests the request names, and those of what changed:** the two,
  `selfmod`, `revisit`, `overlay`, `samestart`, `levels`, `vuwait` and
  `countcarry` in every kind, the interpreters' own kinds, the
  console-recorded branch tests (the EE's, its FPU's and VU's lower
  instructions') and the VU self-tests: 504, every one passed. In the first
  run `branches` failed in its four kinds alike: it printed no space where
  its expected file had one, every letter as expected; the program was
  corrected.
- **Every test on both systems,** each system's two trees built again with
  the changes: 1,695 in each development tree, 1,775 in the Windows tree a
  release is made from and 1,774 in Linux's, inside WSL 2 (Ubuntu 22.04),
  with the tools tree's four unit tests beside each. Every one passed, none
  skipped, none not run.
- **The scenes in a deterministic configuration** (VU1 on the CPU thread;
  `game.ps1 -Trace NUL`, the fingerprint of the registers at every event
  test; the picture and the sound at 31 to 57 points of each run; the EE's
  cycles), with the starting point's runtime and the new one
  (`runs94.ps1 -Gate`, `logs\g1-*`): the same at every event test, every
  picture and every sound, in the seven runs where the changes act or could:
  the first visits of all five games, and Jak II's and Killzone's compiled
  play. Up to 811,065,607 event tests a run (Ratchet & Clank 2's), 269,779,293
  in Jak 3's, 187,118,807 in Jak II's.
- **Against the reference interpreter:** the new runtime with
  `-interpreters reference-ee` (the loop over the steps and `RunRecBranch`;
  no answer kept at a label, so none of C1, C2 and C2b acts) against itself
  as built (`batch-ref.ps1`, `logs\gr1-*`): the same at every one of the
  187,118,807 event tests of Jak II's first visit and the 811,065,607 of
  Ratchet & Clank 2's, and at every picture and sound. In that mode
  Ratchet's first visit took 170.0 s with the trace, where the starting
  point's runtime took 141.3 s and the new one 133.5 s.
- **With the VU thread on, as the games are played** (`runs94.ps1 -Look`):
  all ten scenes, the starting point's runtime and the new one, each run
  the session at every fingerprint, with the same EE cycles and the same
  pictures and sounds at 31 to 57 points (`logs\l1-*`). Taking the
  pictures holds the frames up, so these runs are not timed.
- **The upgrade path,** on a copy of their Jak II folder as 0.12 left it,
  with a PS2Native folder made from the tree a release is made from: the
  wizard's update gave it the new runtime ("Made with another build of
  PS2Native 0.12. Brought up to date"); the folder's compile before play
  found "nothing new: the modules have all the sessions met" and kept its
  four modules, as the generated code and the module version (9) are as they
  were. 900 frames of one of its sessions ran as the session at 18 of 18
  fingerprints, and the 24 files of its sessions and memory cards were the
  same before and after. Its profile of play is to be counted again after
  its next session of 3 minutes, as 0.12's update left it: this update
  neither asked for that nor removed it, and a session is played in a
  window, so that count was not made here.

## Timed (2026-12-19)

Alone on the computer, after the checks. Each scene's session ran again from
boot with the same modules on both sides, uncapped, drawn with Vulkan at 1x,
the VU thread on, as in the starting point's measure: the starting point's
runtime and the new one in turns, three rounds (`runs94.ps1 -Tag t`, the
starting point's first in the first and the third), and three more, the new
one first in their first and third (`-Tag w`), for every scene where a
measure was within two standard errors of no change after three: all but
Ratchet & Clank 2's first visit. Each runtime went first in three of the
six. A round's change is the new runtime's measure over the starting
point's, less one; the table gives the mean of the rounds' changes and its
standard error, as `scripts\windows\time-turns.ps1` has them, how many
standard errors the mean is from no change, and how far apart one
runtime's own runs were in that measure (its largest over its smallest, the
larger of the two runtimes'): how much a run differs from the next
(`build\measure\g94\table94.ps1`, `analyze94.ps1 -Tag t,w`). A change is
called inconclusive, as the request has it ("within two standard errors of
zero or comparable to baseline variation"), where it is within two standard
errors of none, or no larger than how far apart one runtime's own runs
were; the others are settled. The 1% low is the slowest 1% of the CPU
thread's intervals between frames, as frames a second: higher is better.
Every run was the session at every fingerprint compared, with the same EE
cycles as every other run of its scene. The logs:
`build\measure\g94\logs\t<round>-<scene>-<base|final>.log` and
`w<round>-…`, each with its pace every 300 frames beside it
(`…-pace.txt`), and one line to a run in `build\measure\g94\results94.txt`.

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

- **Settled: Ratchet & Clank 2's first visit,** after three rounds: 12.7%
  less time, the CPU thread 12.9% less, the slowest 1% of its frames at 65.7
  frames a second where 58.1, each far more than its runs differ. In the
  stretches the request names, frames 63,301 to 63,900, 77 to 80 frames a
  second where 68 to 71; the EE's interpreter carries out 82 to 85% of its
  cycles there with either runtime.
- **Settled: Jak 3's first visit's CPU thread,** 4.0% less processor time
  (19.2 standard errors; its runs up to 1.1% apart).
- **Inconclusive, the rest of Jak 3's first visit:** 0.9% less time, but
  its slowest frames a little slower: the 1% low 0.7% lower (2.5 standard
  errors), lower in each of the six rounds; the 99th percentile of the
  intervals 1.1% longer (3.2); the GS thread's processor time 0.6% more
  (3.6); each about as much as one runtime's own runs differ, or less (1.0
  to 1.2%). The GS thread is busy for 94% of the scene: the scene's slower
  stretches of 300 frames (under 135 frames a second with the starting
  point's runtime) ran 0.0 to 1.4% slower round by round, its faster ones
  (over 148) 1.6 to 2.6% faster. The difference was larger in the first
  three rounds (1.1% in the 1% low) than in the last three (0.3%). Its cause
  is not known. The CPU thread does not spin while it waits for the GS
  thread: it sleeps, in the event test's wait at the vsync
  (`NtWaitForSingleObject`, 24.6% of its samples in the compiled scene's
  profile). And where the GS thread never sets the pace, in the gates (VU1
  on the CPU thread), its processor time was the same with either runtime,
  82.993 and 82.996 s.
- **Inconclusive: Jak II's first visit,** 0.7% less time and the CPU thread
  0.6% less (3.1 and 4.1 standard errors), where one runtime's own runs
  were up to 1.8 and 1.5% apart; its interpreter carries out 1.3% of the
  EE's cycles there.
- **Inconclusive: compiled play in all five games, and the first visits of
  Gran Turismo 3 and Killzone,** which interpret almost none of the EE's
  cycles: within two standard errors of no change in the scene's time, the
  CPU thread's and the 1% low, but for Jak 3's compiled CPU thread, 0.18%
  more (2.7 standard errors; four rounds of six more, two the same), its
  runs up to 1.4% apart. The dispatcher, to which C1 adds a test, is entered
  70 million times in that whole run; in Ratchet & Clank 2's compiled run 283
  million times, and its CPU thread took the same time (−0.00% ± 0.17%). Of
  the measures the table leaves out, two more are past two standard errors
  and within their runs' spread: Killzone's first visit's 99th percentile,
  1.6% longer (2.2; its runs up to 3.8% apart), and Jak II's compiled GS
  thread, 0.4% more (2.2; 1.9%).
- **Gran Turismo 3's own scene,** the request's (`20261214-234422`, frames
  90,301 to 91,500, a license test driven at night): the CPU thread 3.72 and
  3.71 s, under Vulkan. The scene took 8.1 to 8.3 s in the three rounds of
  the morning and 7.1 to 7.2 s in the three of the afternoon, with either
  runtime; no thread was busy for more than 54% of it: what sets its pace is
  outside the three threads.
- **No stretch of 300 frames was under 99% of the console's pace** in any
  run with either runtime: uncapped, this computer runs every stretch of
  every scene faster than the console. The long frames counted here are the
  CPU thread's in uncapped runs; whether a player sees fewer of them in the
  window at the console's pace ("For any claim about visible stutter,
  confirm the effect in normal windowed play") was not looked at.

## What the request asked, and what is left

- **Both goals across several games, or only part:** only part. Smoother
  first visits, settled in one game of five: Ratchet & Clank 2's takes 12.7%
  less time and has fewer long frames, its slowest 1% running 13% faster.
  Jak 3's first visit takes 4.0% less of the CPU thread's time, settled, but
  is no smoother: its time 0.9% less and its slowest frames 0.7% slower,
  both inconclusive, as is Jak II's first visit, 0.7% shorter. Gran Turismo
  3's and Killzone's first visits interpret almost none of the EE's cycles
  (Killzone's is VU1's micro code interpreted, which the folder's compile
  after the session ends) and are as they were. Less processor time in
  compiled play: in none of the five. Neither change weighed for it held up
  (C5a slower as measured, C4 not worth building), and the three kept act
  where the EE's code is interpreted.
- **What compiled play spends its time on,** from the profiles: VU0's
  provider in Ratchet & Clank 2 (12% of the CPU thread), C5a's target, which
  a fair trial would time with a profile counted on its own code; PCSX2's
  event test (6 to 13%) and its mixer (8 to 11%) wherever they were
  profiled, PCSX2's code, changed only by a patch at the maintainer's word
  (ADR 0050); the IOP in Gran Turismo 3 and Killzone (11 to 12%); finding
  VU1's program in Killzone with VU1 on the CPU thread (5.4%); in Jak 3, the
  bookkeeping of the blocks of the code it loads (`blockAsk` and
  `blocks::EnterManual`, 9% in the dip's frames below).
- **The slow scenes that remain,** by their slowest 1% of frames, uncapped:
  Killzone's first visit, 38 frames a second, VU1's micro code interpreted
  on the VU thread, busy for 29.9 s of its 30.5; Ratchet & Clank 2's first
  visit, 66, the EE's interpreter carrying out 82 to 85% of its cycles in
  the request's slow frames; Jak 3, 73 in either scene, where the GS thread
  is busy for 94 and 98% of the time.
- **Jak 3's first visit:** its slowest frames a little slower in all six
  rounds (0.7% in the 1% low), with the GS thread taking 0.6% more time:
  inconclusive, and its cause not known.
- **Jak 3's dip** in `20261214-101252`, frames 789,601 to 790,500: it does
  not repeat, so it is not put down to the runtime. Replayed with the
  starting point's runtime, Vulkan at 3x as recorded and the VU thread on,
  uncapped and without a window, those 900 frames ran at 169 to 182 frames
  a second, about as fast as the stretches before them (173 to 218), where
  the recording has 39 to 45. The CPU thread was busy for 5.2 to 5.7 ms a
  frame and the GS thread for 3.3 to 3.7; their longest intervals were 7.8
  and 11.2 ms. The run was the session at every fingerprint. In the
  recording, the GS thread's longest interval (45 to 86 ms) was longer than
  the CPU thread's (31 to 47 ms). What made them long was not found: the
  replay does not show its pictures in a window, as the recording did.
- **The window:** no claim here is of what a player sees; that needs the
  game in a window at the console's pace, which was not opened before the
  maintainer's answers. At their "4. Ok" it was to follow this commit. The
  host does not allow it with a session run again, and at their "b" it was
  made without a window, at the console's pace: "The check at the console's
  pace" below.

## The session's choices, for the maintainer to decide otherwise

- **The scenes and their frames above,** and the new players' folders for
  Gran Turismo 3 and Killzone. Frames 90,000 to 102,000 of Jak 3 as named,
  though its recording begins to interpret new code at about frame 87,000.
  Gran Turismo 3's first visit and compiled play on `20261215-093955`'s
  frames 9,600 to 14,400, where a new player's folder has a first visit; the
  request's own scene of `20261214-234422` (frames 90,301 to 91,500) timed
  too, compiled, as no folder has a first visit there.
- **The candidates screened in one build,** each switched off by an
  environment variable read once (`PS2N_TRIAL_OFF`), so that a candidate was
  held to the same binary, profile and all; the switches were taken out of
  the code before the checks, and the code checked and timed is the code
  left.
- **C5a dropped without a profile of its own,** C4 not built, C3 dropped on
  its screening: each as the request's "Drop a candidate if the suspected
  cost is negligible" reads, or, for C5a, slower as measured.
- **Each runtime timed with a profile counted on its own code,** over the
  seven training runs a release counts (`build\pgo\training.txt`): the
  starting point's is ADR 0093's (`build\measure\play93\play.profdata`), the
  new one's counted here (`build\measure\g94\final.profdata`), as the request
  asks ("Train each runtime on its own code with the same training runs").
  With its counts, clang promotes the step functions' hottest calls through
  a pointer to calls it can inline: 44 of the EE interpreter's step
  functions grew so, and the runtime with them, from 16.0 MB to 18.7 MB
  (`ps2n-host.exe`); the rest of its code is as large as it was. Timed as
  built; a build without that promotion was not tried.
- **Every scene is timed uncapped, with the VU thread on,** as the request's
  replays are; the claims are of the CPU thread's intervals between frames
  and of the threads' processor time in those runs. "Confirm the effect in
  normal windowed play" puts a window, with its sound, on the maintainer's
  screen: put to them, not done.
- **The module version stays 9:** the change is the runtime's, and what a
  module and the runtime share is as it was; a folder brought up to date
  compiles nothing for it.
- **`game.ps1 -Trace` kept** (and `TRACE_FILE` in `tests/guest_test.cmake`):
  the way two runtimes were held to each other here at every event test of a
  session, for sessions too long to keep the record of their sync points.
- **The tree a release is made from is set back to main's profile**
  (`build\pgo\runtime-windows.profdata`) once the timing is done, as ADR 0093
  left it: a release counts its profile again on its own code.
- **The copies** (`build\measure\g94`: copies of their Jak II, Jak 3, Gran
  Turismo 3 and Killzone folders, new players' folders, the runtimes, the
  logs) are kept until the maintainer says.

## The maintainer's answers (2026-12-19)

This session put six questions to the maintainer, each with a
recommendation, and ended with the approval asked for:

> 1. **Commit** the changes, tests and records to main, together with the
>    website's and README's new test counts? I recommend yes […].
> 2. **Push** main to GitHub? This publishes the website. I recommend yes.
> 3. **Release 0.13** with ADR 0093 and 0094, then update your game
>    folders? I recommend yes; it takes a few hours of the computer.
> 4. **Window check:** play Ratchet & Clank 2's first visit in a window,
>    muted, on a copy, with both runtimes, to see whether fewer frames come
>    late. It's the one scene where the slowest frames cross the console's
>    pace: 58.1 frames a second before, 65.7 now. It needs about 15 minutes
>    of a window on your screen. I recommend yes, at a time you choose.
> 5. **Jak 3's slightly slower slowest frames** (0.7%): accept them as they
>    are, or find which change causes it? Finding out costs about 7 hours of
>    the computer. I recommend accepting them.
> 6. **The copies**, 14.1 GB in `build\measure\g94`: I recommend deleting
>    the two unused Jak copies now (2.3 GB) and keeping the rest until the
>    next release.
>
> Shall I commit these changes to main […], push main to GitHub, and
> delete the two unused Jak copies in `build\measure\g94`?

Their answer:

> 1. Yes
> 2. Yes
> 3. Not yet
> 4. Ok
> 5. Accept them

How it was read:

- **1 and 2:** committed and pushed, which publishes the website with the
  new test counts.
- **3:** no release, so nothing in their game folders; ADR 0093 and this
  one wait on `main` together.
- **4:** the check in a window is to be done, muted, on a copy, with both
  runtimes, and its outcome brought to them; the window shows on their
  screen while it runs. It is not part of this commit. It could not be made
  as it was offered (below).
- **5:** Jak 3's slowest frames are taken as they are; which change, if
  any, makes them slower is not looked into.
- **6** had no answer: nothing is deleted. The copies, the two of no use
  too, stay until the maintainer says. It was put to them again after the
  check (below).

## The check at the console's pace (2026-12-19)

The check in a window could not be made as it was offered: the host does
not run a session again in a window (`ps2n-host: -input and -memcards are
for a run without a window`), and a window switches on what a session run
again must not have: the game's patches for the frame rate and the wide
screen, and the real clock. This session said so, and put three ways to
them:

> - **a) Teach the host to replay a session in a window.** It would use the
>   session's own settings, input and memory cards, muted, running uncapped
>   up to the scene and then at the console's pace. Then I'd build both
>   runtimes with it and run the scene once with each. About half a day of
>   work and computer time, then about 10 minutes of a window on your
>   screen. The new host code would come to you before any commit.
> - **b) The same replay without a window,** held to the console's pace
>   from the scene's start, counting the frames that come late with each
>   runtime. It needs only a small host option and the two runtimes rebuilt
>   with it: about 2 hours, with no window. It shows whether the game keeps
>   the console's pace. A window would only add the drawing on screen, which
>   is the same for both runtimes.
> - **c) Drop the check.** The records only claim CPU-thread timings from
>   uncapped runs, which don't need a window.
>
> I recommend b.
>
> Which do you want: (a) a host mode that replays the session in a window,
> (b) the replay held to the console's pace without a window, or (c) no
> check?

Their answer:

> b

How it was read: the check is made without a window, on the copies, with
both runtimes, as (b) has it, and no window opens on their screen. The
host's new options come to them before any commit, as (a) said of its code.

### What was added for it

- **`ps2n-host -console-pace-from <n>`** holds a run without a window to
  the console's pace from frame n on, by PCSX2's frame limiter as a window
  has it (`VMManager::SetLimiterMode`, from the host's hook at that frame);
  before it the run goes as fast as it can. It is refused with `-window`.
  The pace file's first line says up to which frame the run went as fast as
  it could.
- **`ps2n-host -pace-intervals <file>`**, with `-pace`, writes every
  interval measured when the run ends, one line to a frame: the frame it
  ends at and its milliseconds. `host/frame_pacing.h` keeps each interval's
  frame and sorts a copy for its summary; `unit/host` tests it.
- **`game.ps1 -ConsolePaceFrom`, `-PaceIntervals`**, and **`game.sh
  --console-pace-from`, `--pace-intervals`**, through
  `tests/guest_test.cmake` (`CONSOLE_PACE_FROM`, `PACE_INTERVALS`).

Every test passes on both systems with them (1,695 in each development
tree, 1,775 and 1,774 in a release's), none skipped
(`build\measure\g94\batch-s3.ps1`, `batch-s4.ps1`).

Where an interval is measured: the host's hook runs at each vsync after
PCSX2's limiter has waited and the frame has gone to the GS thread
(`VSyncStart`: `Throttle`, `gsPostVsyncStart`, then
`PollInputOnCPUThread`). At the console's pace an interval is then one
console frame, 16.683 ms here; one longer than that by more than half a
millisecond is a frame handed on late, by the CPU thread, or because the GS
thread was two frames behind (`VsyncQueueSize`). A frame less than a whole
frame late does not move the frames after it: the limiter keeps its count
of time, and the next frames make up for it. The limiter's first wait is a
whole frame, so the interval that ends at the frame after the one named is
longer than the rest and is left out (`-pace-from` one later).

### How it was run

Ratchet & Clank 2's first visit, the scene timed above: the session
`20261217-111918` run again from boot on the copy
`build\measure\play93\warm`, with `play93\first`'s modules put in the place
of its own at frame 54,000; as fast as it could to frame 59,700, then at the
console's pace to frame 64,500 (`-console-pace-from 59700`), the 4,799
intervals from frame 59,701 on kept. Vulkan at three times the console's
resolution, as the window draws, and the VU thread on. Both runtimes built
again with the new options, each on its own profile as for the timing: the
starting point's (`9f6d6eb`'s `runtime/ee_provider.cpp`, play93's profile)
and this record's (`final.profdata`). Three rounds in turns, the starting
point's first in the first and the third; on the hidden desktop, below
normal priority, alone on the computer. Each run's PCSX2 folder was new, so
each compiled the shaders of the scene as it met them, with both runtimes
alike (`build\measure\g94\batch-cp.ps1`, `table-cp.ps1`, `results-cp.txt`;
the logs `logs\cp<round>-rc-first-<base|final>-cp*`, each with its
intervals and its pace).

| Measure | Starting point, rounds 1, 2, 3 | This record's | Change |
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

- **Both runtimes kept the console's pace:** every stretch of 300 frames at
  59.94 frames a second, and the 4,799 intervals added up to the console's
  80.06 s to within 0.3 ms in every run: every frame that came late was
  made up by the next. Every run was the session at every fingerprint
  compared (1,290 of 4,796).
- **Fewer frames late with this record's runtime** in each round, and late
  for less time in all; by the request's rule both are inconclusive, since
  its own three runs were further apart than the change. The difference is
  in the frames late by little: by more than 1 ms, 7 to 9 against 15 to 23;
  by more than 4 ms about as many with either (1 to 5 against 2 to 4). None
  was late by a whole frame with either.
- **Its longest late frames were not shorter:** by more than half a frame,
  one or two in each run against one in one run. One of them, near frame
  59,745, came in every round (22.7 to 29.6 ms) and never with the starting
  point's runtime; run uncapped, the stretch's longest frame was the shorter
  with this record's runtime (12.4 to 13.1 ms against 13.6 to 15.2). What
  makes it late at the console's pace was not found.
- **The CPU thread worked 10.8% less** over the scene at the console's pace
  (its processor time counts the limiter's wait where the wait spins), as
  it did uncapped (12.9%).
- **The GS thread's longest frames,** as PCSX2 shows them, were 33 to 52
  ms in the stretches where the game itself drew fewer new pictures (58.3
  and 58.9 a second, 59.9 elsewhere), alike with both runtimes: PCSX2
  counts only new pictures there (`SkipDuplicateFrames`).
- **What it does not show:** the picture on a screen, the monitor's refresh
  and the sound, which a window adds alike for both runtimes; and the runs
  compiled the scene's shaders as they went, where the maintainer's folder
  has them already.
- **A seventh run, not one of the comparison's,** checked the options after
  a last change to the pace file's first line, with the runtime the tree a
  release is made from now has: this record's code on main's profile, not
  on the timing's. It kept the console's pace with 4 frames late (by 0.7 to
  2.2 ms), its longest interval 18.9 ms, its CPU thread 55.35 s, and none
  late near frame 59,745. One run says nothing of how far a runtime's
  profile moves its late frames; that was not looked into
  (`logs\ck1-rc-first-main-cp*`).

### The session's choices, for the maintainer to decide otherwise

- **Late is more than half a millisecond over the console's frame:** 91 to
  95% of each run's intervals were within 0.02 ms of it (their median,
  16.6832 ms), and those up to half a millisecond over came with about as
  many as far under (113 to 189 each way in a run), the next frame making
  them up. The counts over 1 ms, 4 ms and half a frame are in the table
  too.
- **The scene's frames are the timing's, the renderer the dip's** (Vulkan
  at 3x, as the window draws, where the timing drew at 1x); three rounds in
  turns.
- **The host's hook measures what the CPU thread hands on,** not what is
  shown: a window's picture is drawn by the GS thread after it.
- **Below normal priority on the hidden desktop,** as every batch here; the
  window a player sees runs at normal priority in front.

### The maintainer's answer (2026-12-19)

This session brought them the check and four questions, each with a
recommendation, and ended with the approval asked for:

> 1. **Commit** the two options and the check's records to main […]? I
>    recommend yes: the records rely on the options, and anyone can repeat
>    the check with them.
> 2. **Push** main to GitHub? I recommend yes. The website's page itself
>    doesn't change.
> 3. **The late frame near 59,745:** investigate it, at about 2 hours of
>    the computer, or leave it? I recommend leaving it. It's one frame in
>    80 seconds, made up right after, and the starting point has a hitch of
>    the same size elsewhere.
> 4. **The copies** in `build\measure\g94`, now 14.9 GB: delete the two
>    unused Jak copies (2.3 GB) now and keep the rest until the next
>    release? Last time this question had no answer. I recommend yes.
>
> Shall I commit these changes to main […], push main to GitHub, and
> delete the two unused Jak copies in `build\measure\g94`?

Their answer:

> 1. Yes
> 2. Yes
> 3. Leave it
> 4. Yes

How it was read:

- **1 and 2:** the host's two options, their test and these records
  committed and pushed. The website's page repeats nothing they change.
- **3:** the frame this record's runtime hands on late near frame 59,745
  at the console's pace is left as it is; why it comes late is not looked
  into.
- **4:** C4's two count copies, of no use since C4 was not built
  (`build\measure\g94\games\jak2-count` and `jak3-count`, 2.3 GB), are
  deleted; the rest of `build\measure\g94`, 12.7 GB, is kept until the
  next release.

## The request

The maintainer's message, as they sent it:

> Make first visits smoother and reduce the CPU time needed for compiled gameplay. Compare each of five games against its own starting point so a long recording or a large gain in one game cannot hide a slowdown in another.
>
> # In scope
>
> - **Five equal priorities.** Profile *Ratchet & Clank 2*, *Jak II*, *Jak 3*, *Gran Turismo 3* and *Killzone*. Look for measurable gains across multiple games and report each title separately.
>
> - **First visits.** Reduce long frames when a player enters a new area.
>
> - **Compiled play.** Run the same gameplay with less CPU time, leaving more room for demanding scenes.
>
> - **Separate fixes when needed.** Look for a shared bottleneck first. If the two profiles point to different costs, optimize each path separately and measure the effect on both.
>
> - **Runtime and generated code.** Include optimizations that require recompiling game modules when they produce repeatable gameplay gains. Affected games may need a rebuild after an update.
>
> # Out of scope
>
> - Reducing compile time.
>
> # Proposed implementation plan
>
> ## 1. Prepare ten repeatable gameplay tests
>
> Record the starting revision and any local changes. Build a baseline from that source. The saved 0.12 benchmark predates the latest first-visit improvements, so using it would count earlier work as a new gain.
>
> Use isolated copies for each game. Start one copy with the code the player would have before this scene, including the wizard’s usual opening. Start the other with the scene already compiled. Keep the original game folders, recordings and saves untouched.
>
> Use `scripts/windows/game.ps1` to replay the same input, clock, saves, patches and settings in each comparison. Keep the renderer, resolution, speed limit and VU thread settings fixed. Exclude startup, menus and loading from the timed scene.
>
> **Ready when** each replay matches the recorded checkpoints through the end of the scene and the logs show how much code ran in the interpreter. If the opening already covers the scene, look for a verified alternative. Mark a first visit unavailable if no scene exercises new code.
>
> | Game | Recording and candidate frames | What to investigate |
> | - | - | - |
> | Ratchet & Clank 2 | `20261217-111918` · 59,701–64,500 | Slow frames around 63,301–63,900 and time spent synchronizing the main processor with the vector unit, VU0. |
> | Jak II | `20261214-224855` · 19,501–22,500 | Work on the main processor and the I/O processor during active gameplay at 50 Hz. |
> | Jak 3 | `20261214-214206` · 90,001–102,000 | The interpreter handled about 21% of main processor cycles in the original recording. Check replay accuracy past the previous 60,000-frame cutoff. |
> | Gran Turismo 3 | `20261214-234422` · 90,301–91,500 | Confirm the driving segment and compare CPU time under Vulkan. The original recording held 60 Hz with little interpreter work. |
> | Killzone | `20261117-221825` · 6,700–9,300 | Measure movement, aiming and firing after the level loads. The sequence is in `tests/games/killzone/level1.pad`. |
>
> These windows come from the original `input.txt` and `pace.txt` files in `build/kit/games` and the Killzone script. Confirm active gameplay before relying on them. In `build/measure/play93/replay.ps1`, start both Ratchet & Clank 2 runs with the full module set. Switch to the opening set at frame 54,000 only for the first visit.
>
> **Additional scenes.** Check the dip from about 60 to 39.4 Hz in *Jak 3* recording `20261214-101252`, frames 789,601–790,500. Attribute it to the runtime only if it repeats and the profile supports that conclusion. In *Gran Turismo 3*, extend the short sample with recording `20261215-093955`, frames 9,601–14,400, if the replay matches.
>
> ## 2. Establish the baseline and locate the bottlenecks
>
> Time the unchanged build repeatedly on Windows. Use frame boundaries to isolate gameplay. For example, `-PaceFrom 59700 -Frames 64500` measures 4,800 intervals in *Ratchet & Clank 2*. Collect thread times with `-Marks` and frame statistics with `-Pace`.
>
> - **First visits.** Compare the average duration of the slowest 1% of CPU frames. Count complete 300-frame stretches below 99% of each game’s normal speed. Report the sample count, especially for short scenes.
>
> - **Compiled play.** Measure elapsed time and processor time between the same two frame boundaries. Compare the main, vector and graphics threads to find which one limits performance.
>
> Run the CPU profiler separately with `-TimeProfile` and `-ProfileFrom`. It samples the main thread. If the vector or graphics thread sets the pace, inspect that thread’s work before changing CPU code.
>
> **Ready when** all five games have a baseline, a measure of normal run-to-run variation and a ranked list of likely costs or a clear reason a measurement is unavailable.
>
> ## 3. Test one optimization at a time
>
> Start with the largest measured cost shared by several games or both scenarios. If the profiles differ, test separate fixes. Keep each change small enough to measure and remove independently. The following leads come from prior runs and need confirmation.
>
> - **Jak II and Jak 3.** Profile the compiled checks for rewritten code in `runtime/include/ps2n/recomp.h`. If blocks of five to eight words dominate, test whether comparing the first and last four words within the block saves time. Preserve every check, including the final instruction, page boundaries and module swaps.
>
> - **Ratchet & Clank 2.** Profile common branches and the instructions that follow them before changing the interpreter. On compiled runs, check VU0 synchronization separately. The runtime already skips repeated wait loops and caches the register addresses for frequent transfers.
>
> - **Gran Turismo 3.** Use the wizard’s normal opening and profile a longer racing segment under Vulkan. The earlier short profile included movie decoding. Compare event handling and I/O processor work during racing with those costs in compiled Killzone combat.
>
> - **Killzone.** Measure how often VU1 calculates a load address, increments the register and loads the vector during combat. `MakeISteps` handles the first two together. Test whether combining all three saves time only if they run frequently enough. Measure compiled combat separately on the main thread.
>
> **Ready when** a candidate reduces the measured cost in the target scene and reproduces the baseline game state. Drop a candidate if the suspected cost is negligible or the result changes.
>
> ## 4. Check correctness before full timing
>
> Run the unit tests and the specific cases the change affects. Use `selfmod`, `revisit`, `overlay`, `samestart` and `levels` for code changes and module swaps. Use `vuwait` and the vector self-tests for timing, flags and transfers. If branch handling changes, cover skipped and executed delay slots and event timing.
>
> Add focused tests for any gaps. Compare changed interpreters with `reference-ee` or `reference-vu` at each synchronization point in a deterministic configuration. With normal threading, match the recorded checkpoints and compare cycles, final picture and sound to the baseline. Investigate the first mismatch before further timing.
>
> **Test the upgrade path.** On a copy of a 0.12 game folder, verify that affected modules rebuild, play profiles refresh after the next eligible session and saves and recordings remain intact. Keep the existing module version if the shared interface is unchanged. If it changes, update the version and verify that the host rejects incompatible modules cleanly.
>
> **Ready when** the focused tests, affected replays and upgrade checks pass. Run the full development and module test suites on Windows and Linux for the combined changes. Report skipped tests separately.
>
> ## 5. Confirm the gains across all five games
>
> Use matching release settings with link-time optimization. Train each runtime on its own code with the same training runs. Keep profiling and other heavy work out of timed runs.
>
> - **Runtime changes.** Compare both builds with identical game modules.
>
> - **Generated code changes.** Rebuild both test copies from the same captures and settings. Refresh each game’s profile using the same training input. Use a separate replay for timing where available. Report the first session after an update separately from performance after the profile refresh. Stale profiles cost up to 4% in earlier Jak tests.
>
> Alternate the baseline and candidate order for at least three paired rounds per scenario. Use the paired percentage differences and standard error from `scripts/windows/time-turns.ps1` as the model for each timing measure. If the mean change is within two standard errors of zero or comparable to baseline variation, run more pairs. Report unresolved differences as inconclusive.
>
> For any claim about visible stutter, confirm the effect in normal windowed play. The recorded replay runs uncapped and measures console speed. The game can draw fewer distinct pictures.
>
> **Ready when** the ten results show what improved, stayed within normal variation, regressed or could not be verified. Keep repeatable gains that preserve game behavior. If a change consistently slows another game, isolate or remove it and rerun the affected tests.
>
> # Deliverables
>
> - Reviewable code changes and focused regression tests for improvements that hold up.
>
> - A ten-row comparison with each game’s first visit and compiled results. Include baseline and new values, variation across runs, checkpoint status, replay settings and log locations.
>
> - A short account of changes ruled out, unresolved measurements and any remaining slow scenes. State whether both goals improved across multiple games or only part of the goal was met.
>
> # Project references
>
> [Page](page\:page_e26a599eef108191aa2a7adf5141431c)
>
> `docs/development.md` explains timing and profiling. `host/frame_pacing.h` defines the frame statistics. `docs/app-log.md` under ADR 0080 and ADR 0091–0093 records earlier tests. The original measurements are in `build/measure/t93/logs` and `build/measure/play93/logs`.

> **Start by measuring two interpreter costs and one compiled-code cost.** The most concrete leads are repeated vector loads in Killzone, branch handling in Ratchet & Clank 2 and checks for rewritten code in both Jak games. Gran Turismo 3 needs a profile from active racing before choosing a target.
>
> This review covers PS2Native revision `9f6d6eb`, the previous project decisions and existing local records. No code was changed, built or benchmarked for this review. The figures below describe earlier runs on different builds. They help choose tests and do not predict a speedup.
>
> # What the recorded timings show
>
> For each interval, subtract the processor time at the starting frame from the ending value and divide by elapsed time. A thread near 100% was busy for most of the interval. Threads overlap, so adding their shares would be misleading. A busy graphics thread alone does not establish a GPU limit.
>
> | Saved replay and frame boundaries | Main thread | VU1 thread | Graphics thread | Next check |
> | - | -: | -: | -: | - |
> | Ratchet & Clank 2, first visit, 59,700–64,500 | 98.5–98.9% | 15.2–15.5% | 25.2–25.5% | Profile main processor instruction handling. |
> | Ratchet & Clank 2, compiled, 59,700–86,100 | 97.7–97.9% | 36.5–36.8% | 65.0–67.0% | Profile the shorter matching scene with compiled code. |
> | Jak II, Dec 14, 15,000–30,000 | 93% | 49% | 74% | Narrow the sample to the active 19,501–22,500 segment. |
> | Jak 3, Dec 14 evening, 1–15,000 | 48% | 28% | 94% | Separate startup from later action. |
> | Jak 3, same run, 30,000–60,000 | 97% | 45% | 81% | Check main thread work after startup. |
> | Gran Turismo 3, opening learned, 7,200–8,678 | 85% | 44% | 61% | Profile a longer driving segment. |
> | Killzone, opening learned, 6,900–9,300 | 35% | 98% | 26% | Check interpreted vector operations. |
> | Killzone, compiled, 6,900–9,300 | 98% | 64% | 56% | Profile the main thread in the same combat scene. |
>
> The Ratchet ranges cover three first visits and two compiled runs. Each Jak row is one diagnostic replay, and the Gran Turismo and Killzone rows average two earlier opening trials. The table uses complete 300-frame groups for Killzone, starting after combat begins. Recheck all leads against the current build.
>
> # Which changes merit a trial
>
> ## 1. Killzone and the vector interpreter
>
> The VU1 interpreter often calculates an address, advances the address register and loads a vector. `MakeISteps` combines the first two operations and then moves on, leaving the load to a second handler. The three operations need eight operands in total, which fits the current interpreter record.
>
> Count this sequence during combat. If it is frequent, a single handler could remove one dispatch while preserving the original order, destination mask and address wrap. Keep the existing path when a write is suppressed or the address register is zero. Compare against `reference-vu` and check elapsed time as well as VU1 time.
>
> The sequence `EaH → ViAddK → LoadQ` appears in all five saved VU1 captures. The counts below describe code locations. Repetition during play varies widely.
>
> | Game | Sequences | VU1 blocks containing one |
> | - | -: | -: |
> | Ratchet & Clank 2 | 1,276 | 316 of 1,133 |
> | Jak II | 2,100 | 660 of 2,098 |
> | Jak 3 | 2,329 | 719 of 2,289 |
> | Gran Turismo 3 | 398 | 147 of 308 |
> | Killzone | 475 | 192 of 743 |
>
> After the wizard’s opening in the earlier short tests, Killzone still interpreted about 92.8% of its VU1 block executions. Gran Turismo 3 interpreted about 0.5%. The same interpreter change could have quite different effects.
>
> In a separate Killzone run before the opening was learned, the last two operations occurred together 871 million times. They represented 3.64% of recorded steps. Those counts cover the full session. Check how often all three run together during combat before estimating any gain.
>
> Evidence in `runtime/vu_interp.cpp` at lines 101–107, 2760–2777 and 3384–3425, the five `build/kit/games/*/captures/vu-capture.toml` files, `build/measure/first80/vu-steps-killzone.txt` at 217–221 and `build/measure/logs/o80-{killzone,gt3}.log`.
>
> ## 2. Ratchet & Clank 2 and the main processor
>
> In the first-visit profile, the general instruction handler `OtherStep` accounted for 17.55% of CPU samples, `ProviderExecute` for 10.16% and `RunRecBlock` for 8.87%. The vector provider’s `Execute` and `WaitBlock` together accounted for 5.16%. Neither group gives the potential speedup directly.
>
> Count common branches and the instruction immediately after each branch, known as the delay slot. If a simple pair dominates, test it without repeating the general instruction lookup. Decide the branch before executing the slot. Preserve skipped slots, link registers, idle loops, cycle counts and event timing.
>
> For compiled play, verify the cost of resuming VU0 waits separately. The runtime already skips repeated wait loops and caches transfer addresses. Measure the distribution of cycle budgets before considering a shortcut for the 16-cycle case. Never remove synchronization to save time.
>
> Evidence in `build/measure/play93/logs/p2-tested-profile.txt` at lines 366–389, `runtime/ee_provider.cpp` at 1538–1624 and 1882–1896, and `runtime/vu_interp.cpp` at 3533–3544 and 3720–3776.
>
> ## 3. Compiled code checks in Jak II and Jak 3
>
> Across the first 60,000 frames of the December 14 recordings, Jak II made about 1.13 billion checks on writable pages and Jak 3 made 3.09 billion. The compiled game checks the instruction words through `askAbout`. It already compares four words at once. Most calls never reach the slower runtime lookup.
>
> An earlier Jak 3 profile attributed 4.05% of main thread samples to this check. Count the lengths that dominate current gameplay. If five to eight words are common, compare the first and last four words within the exact range. Test changes to every word, the final delay slot, page boundaries, counter rollover and module swaps. Keep comparisons on every execution.
>
> **Rebuilding game modules is in scope.** The check lives in a header compiled into the game module. Players would get the new behavior when the affected code is rebuilt after an update. A change to this shared header may affect many files.
>
> **Compare equivalent builds.** An earlier Jak II and Jak 3 trial ran up to 4% slower before the games refreshed their profiles. Keep separate results for the first session after an update and for play after the profile refresh. Use the same input for training each version and a separate recording for timing where available. See `docs/app-log.md` at 14187–14212 and `wizard/remake_main.cpp` at 756–771 and 851–861.
>
> Avoid using fewer interpreter calls as the success criterion. An earlier Jak 3 experiment reduced uncompiled blocks from 12,102 to 5,773 while replay time rose from 652 to 692 seconds. The 39.4 Hz dip in another recording happened with at most 0.006% of main processor cycles interpreted during those three intervals. Its cause is still open.
>
> Evidence in `runtime/include/ps2n/recomp.h` at 313–349 and 578–590, `runtime/rec_blocks.cpp` at 627–658, `docs/app-log.md` at 13618–13633 and 13686–13689, and `docs/development.md` under “What an update compiles again.”
>
> ## 4. Gran Turismo 3 and compiled gameplay
>
> The historical short replay includes movie decoding. Its whole-run CPU profile attributed 10.09% of samples to `IPUWorker`. Optimizing that number could leave racing unchanged. An earlier dispatcher study also found no individual opportunity worth 1% in that replay.
>
> Use the longer December driving recordings. Check game state first and compare thread times during the same race. In both compiled racing and combat, separate the cost of the main processor’s event checks from work done by the I/O processor. `RunEventTest` accounted for 9.47% of Gran Turismo 3 samples and 5.54% of Killzone samples in earlier whole runs. Those totals include work done outside the timed scenes.
>
> Do not skip Killzone’s apparent idle loop. It updates memory every time it runs. The earlier attempts to cache the last I/O processor block and rewrite the event arithmetic also failed to produce repeatable gains.
>
> Evidence in `build/measure/profiles-78c/{gt3,killzone}.txt` at 365–375, `runtime/ee_provider.cpp` at 1018–1039, `runtime/iop_provider.cpp` at 855–890, `docs/app-log.md` at 9328–9337 and ADR 0077–0078.
>
> # How to reproduce the analysis
>
> Under `build/measure`, the timing table uses the frame marks in `t93/logs/visit{1,2,3}-tested.log`, `rt91/logs/r12{b,c}1-r12-c3.log`, `t93/logs/jak{2,3}-1214.log` and `logs/u-{gt3,killzone}-F80B-{both,full}-{1,2}.log`. In the earlier experiment, “both” combined two automatic opening captures and “full” included the complete replay.
>
> For the sequence counts, split each saved vector capture into blocks, keep `vu = 1`, then count consecutive `EaH`, `ViAddK` and `LoadQ` steps within each block. For the interpreted share, divide interpreted block executions by all block executions in the matching `o80` log.
