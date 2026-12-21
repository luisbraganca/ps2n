# ADR 0095: Less processor time for VU1's interpreter in Killzone's first fight

- Date: 2026-12-19
- Status: accepted (the maintainer's request and answers, below); done on
  copies, checked and timed (2026-12-20). VU1's steps that write x, y and z
  are kept. The GS thread's spin is carried as PS2Native's change number 7
  to PCSX2's code, at the maintainer's word.

## Context

Speed during play comes first (ADR 0090). In ADR 0094's timing, Killzone's
first visit to its opening level was the slowest scene uncapped: VU1's micro
code interpreted on PCSX2's VU thread, which was busy for 29.9 s of the
scene's 30.5 s, and the longest of the CPU thread's intervals between frames
at frame 7,062 in all twelve runs, 12 frames into the level's first right
turn. The maintainer then sent this session a request of their own: two
blocks of text and nothing else, quoted whole at the end of this record ("The
request"). It asks for less processor time spent interpreting VU1 in that
fight, even where the game already keeps 50 frames a second, and for the
delay at the first right turn, if it comes at the console's pace too, to be
traced and addressed on its own, wherever it starts. It proposes how: a
baseline at both paces, a profile of the VU thread, a first candidate (VU1's
steps that write x, y and z), checks, and paired rounds against the
unchanged build, each runtime with a profile of its own.

## How it is read

- **The starting point** is `d1ce2d0`, `main` with ADR 0094 and its check,
  the working tree clean when the copies were made.
- **The scene,** as ADR 0094 timed it: Killzone's session `20261117-221825`
  run again from boot to frame 9,300, timed over frames 6,700 to 9,300 (2,600
  intervals), on copies in `build\measure\k95` (`setup95.ps1`), each run with
  the session's own settings (the widescreen and 50/60 FPS patches, the EE
  cycle rate 1) and VU1 on PCSX2's VU thread:
  - **first visit** (`kz-first`): the folder 0.12's wizard made from the disc
    with its opening, the code a player has before the fight (ADR 0094's new
    player's folder, without its toolchain, captures and work);
  - **compiled** (`kz-comp`): the fight compiled (ADR 0094's copy of their
    Killzone folder).
- **Uncapped:** Vulkan at 1x, the threads' processor time between the marks
  at frames 6,700 and 9,300, the CPU thread's intervals between frames and
  their slowest 1%. **At the console's pace:** Vulkan at 3x, the frame
  limiter from frame 6,600 (`-ConsolePaceFrom 6600`), every interval from
  6,700 kept (`-PaceFrom 6700`, `-PaceIntervals`); an interval over 20.5 ms
  is late. **The turn** is frames 7,050 to 7,090.
- **"Optimize VU1 during gameplay":** the work of PS2Native's VU interpreter
  for VU1 in the first visit. As the request's step 3 asks, VU0 and every
  other case stay on their paths.
- **"Allow game modules to be rebuilt":** the change kept is the runtime's
  alone; what a module and the runtime share is as it was, so no module was
  rebuilt ("Rebuild game modules only when the change affects generated
  code"), and the module version stays 9.
- **"Compare release builds trained on the same scenes, each with its own
  profile":** both runtimes built as a release's (link-time optimization),
  each with a profile of play counted on its own code over the seven
  training runs a release counts (`build\pgo\training.txt`).
- **What is claimed:** the threads' processor time and the CPU thread's
  intervals in uncapped runs, and the intervals at the console's pace
  without a window. "A claim about visible stutter requires a separate check
  in normal windowed play": no such claim is made here.
- **"Even when the cause lies outside VU1":** a change to PCSX2's code is
  tried as a trial patch, applied to a copy of PCSX2's source in the build
  tree after PS2Native's six (`build.ps1 -Pcsx2Trial`, ADR 0078), the
  submodule untouched. Whether PS2Native carries it is the maintainer's to
  decide (ADR 0050).
- **As every step:** measured first; nothing committed, pushed, released or
  put into their game folders without their word; a change to how time is
  counted goes to them first. None was made.

## The starting point measured (2026-12-19)

`d1ce2d0`'s runtime, as the module tree had it (main's profile), two runs of
each scene uncapped and three at the console's pace (`batch-b.ps1`,
`runs95.ps1`). The CPU, VU and GS columns are each thread's processor time
over the scene, in seconds.

| Uncapped | Scene s | CPU | VU | GS | 1% low, frames a second | Longest interval, ms (at) |
|---|---|---|---|---|---|---|
| First visit, 1 | 29.36 | 15.88 | 28.99 | 10.89 | 39.2 | 32.09 (7,062) |
| First visit, 2 | 30.07 | 15.83 | 29.46 | 10.88 | 38.2 | 33.15 (7,062) |
| Compiled, 1 | 14.91 | 14.55 | 9.48 | 8.28 | 104.8 | 15.50 (7,076) |
| Compiled, 2 | 14.90 | 14.54 | 9.47 | 8.15 | 102.6 | 15.48 (7,076) |

| At the console's pace | Intervals over 20.5 ms | Longest, ms (at) | ms over 20 | The turn: late, longest, ms over 20 |
|---|---|---|---|---|
| First visit, 1 | 13 | 28.15 (7,086) | 46.9 | 6, 28.15, 28.8 |
| First visit, 2 | 8 | 25.66 (7,082) | 22.5 | 6, 25.66, 21.0 |
| First visit, 3 | 9 | 32.60 (7,696) | 37.5 | 6, 25.78, 20.5 |
| Compiled, 1 | 0 | | 0.0 | none |
| Compiled, 2 | 11 | 34.52 (8,560) | 29.7 | none |
| Compiled, 3 | 4 | 20.82 (7,590) | 2.7 | 1, 20.80, 0.8 |

- **Every run was the session** at all 186 fingerprints, and every run of
  either scene, with every runtime here, had the same EE cycles to frame
  9,300: 54,847,762,075.
- **The delay at the turn comes at the console's pace,** in every run of the
  first visit: every interval is 20.0 ms until frame 7,080; frames 7,081 to
  7,086 come late (21.3 to 28.1 ms each), and 7,087 to 7,091 early (15 to 18
  ms), the limiter catching up. Compiled, the turn has none, but for one
  interval of 0.8 ms in one run of three. The first visit's other late
  intervals move from run to run (frames 6,844 to 6,870, 7,660, 7,696).
- **Caches:** each run has a work folder of its own, made anew and deleted
  after it, so every run starts without PCSX2's shader cache, on every side
  alike; the graphics driver's own cache, outside it, is warm for all.

## Where the time went (2026-12-19)

Diagnostic runtimes of `d1ce2d0` (`batch-d.ps1`), none of them timed: one
whose profiler samples PCSX2's VU thread in the place of the CPU thread and
writes every frame's interval with the three threads' processor time in it,
and one that counts every step the VU interpreter carries out.

- **The VU thread over the scene** (20,127 samples): PS2Native's runtime
  84.7%, the system 9.7%, PCSX2's core 2.4%, compiled micro code 2.1%.
  - The VU interpreter's block entry and exit (`InterpretBlock`, with the
    steps put into it) 16.7%. Its hottest instruction, the profile's
    hottest, is a 16-byte load of the four status flag instances the steps
    store 4 bytes at a time just before (1.55%).
  - The upper instructions' step functions about 17% among the 25 most
    sampled; the memory steps 15% (`Ea_StoreQ` 4.2%, `EaH_ViAddK` 4.1%, `Ea`
    3.8%, `Ea_LoadQ` 2.8%).
  - Finding VU1's program (`SearchProg` 2.6%, its comparison of micro
    memory 1.2%) and the target of an indirect jump (`JumpTo` 1.7%).
  - The system's `ZwReleaseSemaphore` 7.1%: PCSX2's VU thread waking the GS
    thread, which slept waiting for VU1's packet, after each program
    (`MTVU.cpp`), not the interpreter's work.
- **The steps carried out from frame 6,700:** VU1 20.24 billion, in 587.6
  million blocks (34.4 a block). Of them, upper instructions that write x, y
  and z and update no flag are the largest group, 8.31% (1.68 billion);
  those that write all four and update none 4.09%, those that write x, y and
  z and update flags 2.22%. (The request's estimate, 1.88 billion, covered
  the whole recording and planned steps.)
- **The turn is the VU thread's.** At the console's pace, the VU thread used
  19.4 to 20.0 ms of every 20 ms interval from frame 7,065 to 7,080, then
  24.2 to 25.4 ms at 7,081 to 7,083 and 20.8 to 23.9 at 7,084 to 7,086, the
  intervals that came late (21.1 to 26.2 ms); the CPU thread used 6 to 9 ms
  of each and the GS thread 5 to 13. From 7,065 the VU thread never waits,
  and the frames come late once what it has still to do is more than the
  queues hold: about 22 ms over some 22 frames, so the VU thread about 5%
  faster there would absorb it. Compiled, the VU thread used 4.5 to 12.9 ms
  in the same intervals. In the turn (frames 7,040 to 7,100), 30 of the VU
  thread's 693 samples (4.3%) were the system's wake of the GS thread
  (above). The GS thread did not stall, so the shader caches were not
  compared (the request's diagnostic where it does).
- **The program search and the uploads,** counted from frame 6,700: of
  3,459,017 searches for VU1's program, 1,537,547 were spared by the last
  program found; in 1,921,470 the program found last was first in the list
  1,921,350 times. Of 44,719,482 indirect jumps, 76% went to the block's own
  last target. Of the 288 MB written into VU1's micro memory, 2.3% were the
  bytes already there.

## What was tried (step 3)

Each candidate was screened in one runtime with main's profile, switched off
by an environment variable read before the scene (`PS2N_TRIAL_OFF`), the
first visit uncapped, three rounds in turns (six where close), on the VU
thread's processor time. Each runtime was first held, VU1 on the CPU thread,
to `d1ce2d0` with its reference VU interpreter (`-interpreters
reference-vu`) at every one of the run's 91,565,734 event tests, and its
pictures and sounds every 300 frames: the same.

### Kept: VU1's steps that write x, y and z and update no flag

When the interpreter makes its own form of a VU1 plan (`MakeISteps`, which
now takes the VU's index), an upper instruction's step whose destination is
x, y and z (`0xE`) and that updates no flag, in the clamp modes None and
Normal, takes a function made for it: the upper instruction's own function,
as the existing functions made for modes call it, with the destination bits
of its code constant, `1110` (`Fmac<..., Dest>`, `kFmacXyzFns`, `ForXyz` in
`runtime/vu_interp.cpp`). The arithmetic is the existing step's; VU0's
steps, steps that update a flag, other destinations and the clamp modes
Extra and Extra + Preserve Sign keep their functions. Whether a step updates
a flag is the plan's, as microVU's flag elimination leaves it (PCSX2's flag
hack, on by default). The plan counts its steps so made, and the host's
report of the VU's blocks says how many of the interpreted ones' steps the
function carried out: the test counter the request asks for, counted when a
plan is made, not as it runs.

Screened: 0.54 s less of the VU thread's 30.4 (1.8%, 2.9 standard errors)
in the first trial; 0.40 to 0.47 s less in each round of the second, with
the other candidate on and off.

### Tried and dropped

- **The status flags read 4 bytes at a time** where a block begins, in the
  place of the profile's hottest instruction: 0.058 s less of the VU
  thread's 30 s, within two standard errors of none (1.0).
- **The block's plan beside its link,** the records aligned to cache lines:
  0.163 s less, within two standard errors of none (1.1).
- **The last target of a block's indirect jump remembered** (`JumpTo`
  answered from the block before the jump cache, until the next write into
  micro memory; exact, as the gate showed): on top of the
  kept change, 0.116 s less of the first visit's 29.1 (0.4%, 1.8 standard
  errors over six rounds) and 0.080 s of the compiled scene's 9.5 (0.8%,
  3.0 standard errors, within how far one runtime's own runs were apart,
  1.9%): inconclusive in both, so dropped ("Keep only changes with a
  repeatable benefit").

### Not tried

- **Comparing only the chunks of micro memory written since a program was
  found:** about 6% of the bytes `SearchProg` compares, of its 3.8% of the
  VU thread.

## What was tried for the turn (step 4)

The delay repeats at the console's pace (above), and the VU thread holds it
up. Its work is VU1's, and PCSX2's wake of the GS thread after each program,
outside VU1: the request's "Test a targeted change there, even when the
cause lies outside VU1".

- **The operation:** after each VU1 program, PCSX2's VU thread posts a
  semaphore (`semaXGkick`, `MTVU.cpp`) that the GS thread waits on when it
  comes to VU1's packet first (`MTGS.cpp`, the `MTVUGSPacket` command, the
  lines the request points to). Where the GS thread is asleep on it, the
  post is a call into the system that wakes it: 7.1% of the VU thread's
  samples over the fight.
- **The change, a trial patch to PCSX2's code**
  (`build\measure\pcsx2-trial\gs-spin-final`): where it comes to VU1's
  packet first, the GS thread tries the semaphore again every `ShortSpin`
  (about 500 ns) for up to PCSX2's `SPIN_TIME_NS` (50 µs, which PCSX2's
  `WAIT_SPIN_MICROSECONDS` sets) before it sleeps on it, as PCSX2's own
  `WorkSema::WaitForWorkWithSpin` does where the software renderer's
  threads wait for their jobs (`GSJobQueue`). (Corrected on 2026-12-21,
  where it said "for the GS thread's queue": the GS thread waits for its
  work with `WorkSema::WaitForWork`, which does not spin; ADR 0096.) The
  lock it lets go before it sleeps it lets go before it spins. A post that comes
  while the GS thread spins finds no thread asleep and makes no call. What
  the GS thread does with the packet, and in what order, is as it was, and
  the emulated machine with it.
- **Screened** in one runtime (the kept change with the trial, built with
  the kept change's profile), switched off by `PS2N_TRIAL_OFF=spin`, the
  first visit:
  - **At the console's pace,** six rounds: the turn's delay 25.98 ms over
    20 on average without the spin (18.2 to 36.4 a run), 0.52 with it (none
    in four rounds, one interval of 1.2 ms and one of 1.9 in two); paired
    −25.5 ± 2.4 ms. Its late intervals 6.3 → 0.3 a run. The rest of the
    fight: 9.0 → 11.2 late intervals and 28.8 → 42.8 ms over 20 a run, each
    within two standard errors of none, both higher with the spin in the
    last three rounds; the longest interval of a run 26.0 to 39.6 ms
    without, 26.5 to 33.9 with.
  - **The threads at the console's pace:** the VU thread 29.3 → 25.8 s of
    the 52 s fight (−11.8%); the GS thread 11.3-11.7 → 25.7-26.2 s, more
    than twice as much: it spins where it slept; the CPU thread 19.9 →
    19.7.
  - **Uncapped,** three rounds: the first visit's scene 13.6% shorter
    (29.75 → 25.71 s), the VU thread 12.9% less, its 1% low 15% higher
    (38.2 → 44.0 frames a second), the GS thread 123% more (11.22 → 25.03
    s); compiled Killzone 1.2% shorter, the VU thread 8.1% less, the GS
    thread 16.9% more; Gran Turismo 3 compiled 1.0% shorter, the GS thread
    0.9% more; Jak II compiled the same within two standard errors.
  - **The spin's length,** three rounds at the console's pace and two
    uncapped: at 20 µs the turn had one late interval in one round of
    three, at 10 µs one in one; uncapped, the VU thread 25.4, 25.8, 27.1
    and 29.3 s at 50, 20, 10 µs and none, the GS thread 25.1, 24.4, 22.0
    and 11.2 s. A shorter spin gives up more of the VU thread's gain than
    it saves of the GS thread's time: PCSX2's 50 µs kept.

## Checked (2026-12-20)

- **A test program of its own,** `tests/programs/vuxyz.s`: a micro program
  of 123 pairs that VU1 and then VU0 run. Its 27 such steps on VU1 are every
  kind of upper instruction that writes a VF register or ACC (MAX, MINI,
  ADD, SUB, MUL, MADD, MSUB, ADDA, SUBA, MULA, MADDA, MSUBA) with each kind
  of second operand (a register, one of its components, I, Q). Each writes
  a register that held something else first, so that w, and ACC's w, show
  what they keep. Among them are one whose result goes to a register it
  reads, one that reads a register three times, VF00 read and written, and
  the largest number, a pattern of all ones, a denormal, minus infinity's
  pattern and both zeros. Then come other masks, and a step that writes x, y
  and z but updates the flags, which FMAND and FSAND read four pairs later.
  It prints every word of every result, ACC twice, VF00 and both flags; what
  it prints is what stock PCSX2's recompilers print (`vuxyz.expected`, read
  through by hand). It runs in every configuration the other programs do,
  42 tests: held to stock PCSX2's recompilers, run with PS2Native's EE
  interpreted and compiled, in lockstep with stock PCSX2 at every event
  test, the interpreters held to the reference ones, and held to stock
  PCSX2 at five EE cycle rates and at each of the 30 settings compared (the
  clamp modes, the rounding modes and the flag hack among them).
- **The function shown to run where it should and nowhere else:** four
  tests (`programs/xyz-steps*`) run the program with every block of micro
  code interpreted and read the host's report. VU1's steps carried out by
  the function: 27 with the default settings and with the clamp mode None,
  10 with PCSX2's flag hack off (MAX's and MINI's, which update no flag),
  none in the clamp mode Extra. VU0's: none in each.
- **One difference, listed with its cause** (`tests/programs-known-differences.cmake`):
  stock PCSX2's VU interpreter prints another word on two lines on each VU
  (`programs/stock-interp/vuxyz`). Where VU overflow clamping is on, it
  makes an ADD's operand with an exponent of 255 the largest number of its
  sign before it adds (`_vuOpADD`, `vuDouble`); its recompiler, which
  PS2Native follows, leaves the operands as they are (`mVU_ADD`, clamp type
  0). So 0x7FFFFFFF plus itself, and plus 0.25, give 0x7F7FFFFF there and
  0x7FFFFFFF with the recompiler, and 0xFF800000 plus 100 gives 0xFF7FFFFE
  there and 0xFF800000 with the recompiler. PS2Native agrees with stock
  PCSX2's recompilers on every line.
- **The tests the request names pass,** in both trees on Windows:
  `sdk/interpreters/vu`, `programs/interpreters/vuwait`,
  `frames/software/ps2n-static-vu-thread/vu`, and the VU self-test against
  PCSX2's microVU with every block interpreted (`-selftest -selftest-vu 150
  -vu-static off`): in every mode none of the 150 programs differs from
  PCSX2's VU recompiler; VU1's interpreted plans carried out 899 steps by
  the function, VU0's none.
- **Every test on both systems:** 1,741 in each development tree, 1,822
  and 1,821 in the trees a release is made from (Windows, and Linux tested
  under WSL 2, Ubuntu 22.04, on the development computer), every one passed,
  none skipped (before: 1,695, 1,775 and 1,774; the program adds 46, and
  one more in a release's trees).
- **The fight, the same:** VU1 on the CPU thread, the first visit with the
  new runtime was the same as `d1ce2d0` with its reference VU interpreter
  at every one of the run's 91,565,734 event tests, and in its pictures and
  sounds every 300 frames; the compiled scene the same as the starting
  point's runtime's. With the VU thread on, both scenes' pictures and sounds
  were the same as the starting point's runtime's. Every run, these and the
  timed ones below, was the session at all 186 fingerprints, with the same
  EE cycles, 54,847,762,075, and VU1's every program on PCSX2's VU thread
  where the thread was on.
- **The spin's runtimes, the same:** with VU1 on the CPU thread, where the
  spin never acts, the first visit with both changes was the same as
  `d1ce2d0` with its reference VU interpreter at every event test. With
  the VU thread on, both scenes' pictures and sounds with the spin alone
  and with both changes were the same as the starting point's runtime's.
- **Every test on both systems with the spin carried** (2026-12-20): 1,741
  in each development tree, 1,822 and 1,821 in the trees a release is made
  from, every one passed, none skipped.

## Timed (2026-12-20)

As the request asks, each change was timed against the starting point, each
runtime built as a release's (link-time optimization) with a profile counted
on its own code over the seven training runs. One function's counts were out
of date in each build, `GSTextureCache::Move`, as in every build since ADR
0091. Killzone's first visit was timed at the console's pace, six rounds in
turns. The ten scenes of ADR 0094's timing were timed uncapped: three rounds
in turns, then three more with the order reversed. Every run was the session
at every fingerprint compared, with the same EE cycles as every other run of
its scene. A difference is inconclusive, by the request's rule, where it is
within two standard errors of none or no larger than how far one runtime's
own runs were apart. Inconclusive differences are given with their spread.

### The kept change alone

**At the console's pace,** Killzone's first visit, six rounds, starting point
→ the change:

- **The VU thread:** 29.79 → 29.34 s, −1.52% ± 0.18 (8.4 standard errors;
  one runtime's runs at most 1.3% apart): settled.
- **The turn:** six late intervals a run on each side (seven in one run of
  each). The ms over 20 were 25.8 → 22.7 a run, paired −3.1 ± 1.5 ms (2.2
  standard errors), shorter in five rounds of six: not consistently shorter
  or less frequent, as the request's rule for the turn asks.
- **The rest of the fight:** 13.2 → 13.0 late intervals a run and 33.4 →
  38.4 ms over 20, both within two standard errors of none. The longest
  interval of a run was 26.7 to 34.5 ms before and 25.8 to 33.5 after; the
  1% low 44.7 → 44.6 frames a second, inconclusive.
- **The CPU thread:** 19.93 → 20.03 s, +0.49% ± 0.12 (4.0 standard errors).
  It was more in all six rounds, but one runtime's runs were up to 0.7%
  apart: inconclusive. Uncapped, the CPU thread was the same, +0.04% (below).
  **The GS thread:** 11.53 → 11.43 s, −0.8% ± 0.8, inconclusive. The three
  threads together came to 0.45 s less of 61.2 s.

**Uncapped,** six rounds, starting point → the change:

| Scene | Scene, s | VU thread, s | CPU thread, s | GS thread, s | 1% low |
|---|---|---|---|---|---|
| Killzone, first visit | 30.21 → 29.70, −1.68%, inconclusive (runs 3.0% apart) | 29.64 → 29.17, −1.55% ± 0.33, inconclusive (4.7 SE, runs 2.0% apart) | +0.04% | −0.81%, inconclusive | 38.1 → 38.7, +1.60%, inconclusive (4.1 SE, runs 2.2% apart) |
| Killzone, compiled | −0.59% | +0.06% | −0.30% | −1.06% | +0.78% |
| Ratchet & Clank 2, first visit | −0.33% | +0.14% | −0.30% | −0.28% (2.7 SE, runs 1.4% apart) | +0.01% |
| Ratchet & Clank 2, compiled | −0.01% | −0.39% | −0.27% (2.5 SE, runs 1.0% apart) | −0.42% | +0.72% |
| Jak II, first visit | +0.62% | +0.18% | +0.39% | +0.14% | −1.34% |
| Jak II, compiled | +0.58% | −0.38% | +0.38% | +0.25% | +0.99% |
| Jak 3, first visit | −0.19% | +0.49% | +0.18% | −0.26% | +0.15% |
| Jak 3, compiled | −0.29% | +0.31% | +0.02% | −0.25% | +0.20% |
| Gran Turismo 3, first visit | +0.64% | −0.20% | +0.63% ± 0.15 (4.3 SE, runs 1.5% apart) | +0.35% | −0.94% |
| Gran Turismo 3, compiled | +0.20% | −0.67% (2.3 SE, runs 2.2% apart) | +0.28% | +0.30% | +0.50% |

Every figure but Killzone's first visit's VU thread is inconclusive, most
within two standard errors of none. In the first visit the VU thread used
less with the change in all six rounds (−0.8 to −2.9%), but one of the
change's runs was 2.0% from another, more than the gain: inconclusive
uncapped, by the rule's second test. Over the first three rounds alone it was
settled (−1.59%, 6.0 standard errors, runs 1.1% apart), and so was the 1%
low (+1.97%). Gran Turismo 3's first visit used more of the CPU thread with
the change in all six rounds, +0.24 to +1.19%: inconclusive, inside how far
one runtime's own runs were apart. The change's work is VU1's, which runs on
the VU thread there. On the CPU thread the code differs only by a test of the
VU's index when VU0's plans are made, and by the two builds' own layout and
profile. Which of these it is was not looked into.

### The spin alone, and both changes together

The spin alone is `d1ce2d0`'s runtime with the trial patch. Both changes
together are the kept change's runtime with it. Each was built with a
profile of its own, counted with the trial (`spin95`, `both95`), and timed
in the same rounds as the starting point (`base95`).

**At the console's pace,** Killzone's first visit, six rounds, starting
point → the spin alone / both together:

- **The turn:** 30.3 ms over 20 a run (27.1 to 36.0), seven late
  intervals a run, → 0.6 ms (none in four rounds, 0.7 and 3.0 ms in two) /
  0.3 ms (none in four, 1.1 and 0.9 ms in two); paired −29.7 ± 1.6 and
  −30.0 ± 1.4 ms; late intervals 7.0 → 0.5 / 0.3 a run. Consistently
  shorter and less frequent.
- **Near it** (frames 7,000 to 7,140): 27.1 to 40.0 ms over 20 a run →
  0 to 9.1 / 0 to 1.2. With the spin alone, two runs had one late interval
  before the turn, 26.2 ms at frame 7,008 and 27.5 ms at 7,039; with both
  together none was over 21.2 ms.
- **The rest of the fight:** 32.0 ms over 20 a run → 47.7 / 37.7 (+15.7 ±
  12.0 and +5.6 ± 12.4), late intervals 11.8 → 11.7 / 10.7, all within two
  standard errors of none. The longest interval of a run: 26.4 to 34.6 ms
  → 25.7 to 35.3 / 25.1 to 33.7. No larger spikes.
- **The threads:** the VU thread 29.85 → 26.19 / 25.84 s (−12.3% and
  −13.4%, settled). The CPU thread 20.0 → 19.7 / 19.7 s (−1.5% and −1.3%,
  settled). The GS thread 11.6 → 26.1 / 25.7 s, more than twice as much
  (+126% and +122%): it spins where it slept. The three threads together
  came to 61.4 s of the 52 s fight → +10.6 / +9.8 s.
- **The 1% low:** 44.5 → 45.5 / 46.3 frames a second, inconclusive.

**Uncapped,** six rounds, three in turns and three with the order reversed,
the starting point → the spin alone / both together. Every figure here is
inconclusive but those marked settled.

| Scene | Scene, s | VU thread | GS thread | 1% low |
|---|---|---|---|---|
| Killzone, first visit | 30.27 → 26.11 / 25.62, −13.8% / −15.4%, settled | 29.65 → 25.80 / 25.33, −13.0% / −14.6%, settled | 11.31 → 25.42 / 24.88, +125% / +120%, settled | 37.5 → 43.5 / 44.3, +16.0% / +18.2%, settled |
| Killzone, compiled | −0.6% / −0.7% | 9.43 → 8.63 / 8.67, −8.5% / −8.1%, settled | 8.19 → 9.43 / 9.50, +15.2% / +16.0%, settled | +2.7% / +2.3% |
| Ratchet & Clank 2, first visit | −0.7% / −1.5% | −0.1% / −0.4% | +0.5% / −0.2% | −0.5% / +1.6% |
| Ratchet & Clank 2, compiled | −0.2% / −0.4% | +0.7% / +0.3% | +0.7% / +0.2% | −1.5% / +0.4% |
| Jak II, first visit | −0.1% / 0.0% | −0.6% / −0.1% | +0.7% / +0.4% | +1.0% / +2.4% |
| Jak II, compiled | −0.7% / −0.4% | −0.6% / +1.1% | +0.1% / +0.5% | +0.5% / +3.7% |
| Jak 3, first visit | −0.4% / −0.4% | −1.0% / −0.9% | −0.2% / −0.1% | +0.8% / +1.1% |
| Jak 3, compiled | +0.4% / −0.4% | −0.4% / −0.6% | +0.8% / 0.0% | +0.3% / −0.2% |
| Gran Turismo 3, first visit | 0.0% / −0.3% | −1.4%, settled / −1.4% | +0.3% / +0.3% | +1.1% / +0.7% |
| Gran Turismo 3, compiled | −0.6% / −0.6% | −1.7%, settled / −1.0% | +0.9% / +1.4% | −0.3% / −0.8% |

- **Killzone's first visit** took 13.8% less time with the spin alone and
  15.4% with both. Its slowest 1% of frames was 16% and 18% faster, and its
  99th percentile 10.6% and 11.9% shorter, all settled. The CPU thread was
  −1.7% and −1.9%, inconclusive. The kept change on top of the spin gave
  the VU thread 1.8% less, inconclusive.
- **No scene took longer,** and no scene's slowest frames were worse,
  beyond the request's rule. Every run was the session at every
  fingerprint compared, with the same EE cycles.
- **The GS thread** spends more where it waits for VU1's packets: more than
  twice as much in Killzone's first visit, 15 to 16% more compiled, and
  a little more, inconclusive, in most of the other scenes.

## What the request asked, and what is left

- **Less processor time for VU1, even at 50 frames a second:** with the kept
  change alone, the VU thread used 1.5% less at the console's pace, settled.
  Uncapped it used less in all six rounds, but by no more than the change's
  own runs differ, so inconclusive there. It is kept: a repeatable benefit
  at 50 Hz, nothing slower, no cost moved to another thread beyond the
  request's rule. With the spin, the VU thread used 13% less, or 14.6% with
  both changes, settled at both paces, but the GS thread spent more than
  that in its place.
- **The delay at the turn:** it came at the console's pace in every run of
  the starting point. The VU thread holds it up: VU1's work, and PCSX2's
  wake of the GS thread after each program. The kept change alone shortened
  it in five rounds of six, not consistently, and the frames still came
  late. The spin made it consistently shorter and less frequent: from 30 ms
  over 20 a run to under 1, without moving it to nearby frames, without
  larger spikes elsewhere, and without changing the emulated machine's time.
  Whether a player sees the difference was not checked in a window, and no
  such claim is made.
- **Regressions:** none, for either change, in compiled Killzone or in the
  first visits and compiled play of Ratchet & Clank 2, Jak II, Jak 3 and
  Gran Turismo 3. The scenes ran the same with every runtime here.
- **Left:**
  - **The spin's cost:** the GS thread's processor time where it waits for
    VU1. That is +10.6 s over the 52 s fight at the console's pace, 17% more
    for the three threads together. It was measured only on this 14-core
    computer: not on one with fewer cores, and not on battery. A spin that
    adapts, for instance only where the last waits were short, was not
    tried.
  - **The interpreter:** its block entry and exit (16.7% of the VU thread),
    the memory steps (15%) and the program search (3.8%) are left as they
    are, but for the trials dropped above.
  - **Gran Turismo 3's first visit:** with the kept change, its CPU thread
    was 0.6% busier, in all six rounds but within its runs' spread. The
    change does not run on that thread. A pair of builds of the same code
    would tell whether two builds differ that much; not looked into, at the
    maintainer's word.
  - **Linux:** every test passed under WSL 2 with the kept change; the
    timings are Windows'. The spin is PCSX2's own spin on both systems.

## The session's choices, for the maintainer to decide otherwise

- **Every form of the upper instructions** that has functions made for its
  modes takes the function for x, y and z, not only the forms counted most
  often in the fight. One template makes each, and the test program runs
  every kind of them.
- **The test counter** counts a plan's steps that take the function when the
  plan is made, not each time a step runs: counting every step as it runs
  would cost time on every step. It stays in the host's report of the VU's
  blocks, which the `xyz-steps` tests read. The request asks for such a
  counter. The screening switch (`PS2N_TRIAL_OFF`) was in the screening
  runtimes only.
- **The test program's expected output** is what stock PCSX2's recompilers
  print, read through by hand; no console recording of it exists. Stock
  PCSX2's interpreter differs on two lines, listed with the cause.
- **The last target of an indirect jump remembered** was dropped as
  inconclusive, by the request's rule.
- **The shader caches were not compared:** the GS thread did not stall in
  the turn.
- **At the console's pace, only Killzone's first visit** was timed, where
  the turn is. Compiled Killzone had no delay there at the starting point,
  and the other games were timed uncapped, as ADR 0094 timed them.
- **The spin's length** is PCSX2's own, 50 µs, after the screen of 10, 20
  and 50. The spin is in PCSX2's code, so it acts in every game with VU1 on
  PCSX2's VU thread, not only in Killzone.
- **The trial patches** in `build\measure\pcsx2-trial\gs-spin` and
  `gs-spin-final` are kept beside the earlier trials there.
- **The module tree** has both changes, built with main's profile, as a
  development tree has it.

## The maintainer's answers (2026-12-20)

Put to them with these results, six questions:

1. "Keep the x, y and z change? I recommend yes."
2. "Carry the GS thread's spin as PS2Native's change number 7 to PCSX2's
   code? I recommend yes. It clears the turn and makes the fight about 14%
   faster, with no game slower. The price is the GS thread's processor
   time: a desktop with spare cores won't notice, but a laptop on battery
   uses more power." With two sub-points: "If yes, I add the patch and its
   row in `patches/pcsx2/README.md`, then rerun every test on both systems
   (about an hour)." "If no, the turn stays late at 50 Hz and the patch
   stays in `build\measure`."
3. "Commit all of it to `main` and push it once the tests pass? I
   recommend yes. […]"
4. "A release? I recommend not yet."
5. "Keep `build\measure\k95` (3.9 GB) until the next release, as `g94` is?
   I recommend yes."
6. "Look into Gran Turismo 3's 0.6% with two builds of the same code (about
   30 minutes of the computer)? I recommend no."

Their answer:

> 1. Yes
> 2. Yes
> 3. Yes
> 4. Yes
> 5. Yes, then delete it after the release
> 6. No

How it is read:

1. **The x, y and z steps are kept.**
2. **The spin is carried:**
   `patches/pcsx2/0007-the-gs-thread-spins-before-it-sleeps-for-vu1s-packet.patch`
   is the trial patch the last runtimes were timed with
   (`gs-spin-final`, the screening one without its switch), the same
   lines, with a header of its own and its row in `patches/pcsx2/README.md`. Every tree is built with it and every test run
   again on both systems before the commit. It alters no result of a run,
   so it needs no further word (ADR 0050). Stock PCSX2's tree, which the
   timings compare with, is built without it, as without the other six.
3. **Committed and pushed** once every test passes.
4. **0.13 is made,** as 0.12 was, as far as a draft whose notes they read
   first. It is published at their word (ADR 0096).
5. **`build\measure\k95` is kept until 0.13 is released, then deleted.**
6. **Gran Turismo 3's 0.6% is not looked into.**

## The request

The maintainer's message, 2026-12-19, as they sent it: two blocks of
pasted text and nothing else, taken as their words. The first links to a
page, "Killzone replay and VU1 test procedure"; the second is that
procedure.

> Reduce the processor time Killzone spends interpreting VU1 instructions in its opening fight, even when the game already holds 50 Hz. If the delay during the first right turn also occurs at normal speed, address it independently, wherever it starts.
>
> # In scope
>
> - **Optimize VU1 during gameplay.** Focus on the first visit to Killzone’s opening level, when the PS2’s second vector unit relies heavily on the interpreter. A repeatable drop in processing time matters even at a steady 50 Hz.
>
> - **Reduce the delay at the first right turn.** If the delay repeats at 50 Hz, trace its cause and optimize it even if it comes from outside VU1. Judge each improvement on its own.
>
> - **Allow game modules to be rebuilt.** Changes to generated code are in scope when they improve gameplay.
>
> # Out of scope
>
> - Reducing compile time.
>
> # Why this scene
>
> In the ADR 0094 study, all 12 uncapped first visits had their longest CPU frame interval at frame 7,062. That was 12 frames into a right turn. The same 12 compiled replays all stayed below 20 ms per interval. Both sets include six runs before the last change and six after it.
>
> | Replay of frames 6,700–9,300 | Longest CPU interval per run | Target at 50 Hz |
> | - | - | - |
> | First visit | 32.6–33.8 ms | 20 ms |
> | Compiled | 13.0–19.8 ms | 20 ms |
>
> On the first visit, the interpreter handled about 94% of vector block executions in the fight. Across the six runs with the updated runtime, the VU worker used 29.32–29.81 seconds of processor time, averaging 29.62 seconds. These logs cannot tell us what delayed frame 7,062 or whether a player saw a hitch.
>
> Sources include `build/measure/g94/results94.txt` at lines 104–206, `tests/games/killzone/level1.pad` at lines 47–56 and ADR 0094 under “What was tried.”
>
> [Killzone replay and VU1 test procedure](page\:page_06b68ea3f8d08191a10c6aeb4ae16282)
>
> # Proposed implementation
>
> ## 1. Measure the current build
>
> Replay Killzone session `20261117-221825` on separate copies, first with only the opening compiled and then with the whole fight compiled. Keep the usual VU1 worker active. Record processor time and the slowest 1% of frames in uncapped runs over frames 6,700–9,300.
>
> Repeat at 50 Hz. Flag intervals over 20.5 ms and compare the number and severity of delays during the right turn at 7,050–7,090 and across the full fight. Confirm that the starting build matches all 186 recorded checkpoints before comparing changes.
>
> ## 2. Find where the time goes
>
> Profile the VU1 worker during combat. Rank the interpreter operations by time and check how often the expensive ones actually execute. The built-in CPU profiler misses the separate VU1 worker.
>
> If the turn runs late at 50 Hz, check the CPU, VU1 and graphics threads around frame 7,062. The graphics queue can hold two frames, so the cause may appear earlier. Look for a busy thread, a wait for VU1 data or a full queue. Collect these diagnostics separately from the benchmark.
>
> ## 3. Test the most promising VU1 change
>
> The interpreter has a shortcut for arithmetic that writes all four vector components. The first candidate writes X, Y and Z while preserving W. For example, writing (5, 6, 7) to a vector whose W is 4 must leave (5, 6, 7, 4).
>
> The most frequent variants in the saved replay account for an estimated 2.38 billion XYZ steps. About 1.88 billion require no flag updates. The counts cover the full recording and include planned steps that can be skipped. Use the combat profile to decide whether to try this shortcut first.
>
> If justified, select a handler when `PlanBlock` builds the VU1 execution plan. Pass the unit index through `MakeISteps` and restrict the shortcut to measured forms with destination mask `0xE` and no flag updates. Set all four destination bits explicitly to `1110` in the selected handler. Reuse the existing arithmetic and keep VU0 and other cases on their current paths.
>
> Drop shortcuts that fail to save time. Follow the next measured cost, such as selecting a microprogram in `SearchProg` or `JumpTo`, only if the profile points there. Preserve the checks for changed microcode. ADR 0094 already found no measurable benefit from combining three other operations.
>
> See `build/measure/g94/logs/pc1-kz-first-vu-steps.txt` lines 279–338 and `runtime/vu_interp.cpp` lines 3061–3070, 3266–3331, 3406–3435 and 4303–4305.
>
> ## 4. Address a confirmed delay separately
>
> If the delay repeats, isolate the operation that holds up the frame. Test a targeted change there, even when the cause lies outside VU1. Check that the delay shrinks without moving to nearby frames or changing emulated timing.
>
> If VU1 work alone clears the delay, verify both gains and skip the extra change. If the delay never repeats at 50 Hz, report the uncapped finding and continue with VU1. A claim about visible stutter requires a separate check in normal windowed play.
>
> ## 5. Verify each change before timing it
>
> For the XYZ trial, prove the new handler runs in a focused test. Compare register bits, W, the accumulator, flags and timing against the reference interpreter. Then check the recorded session at each synchronization point in a deterministic run. Restore normal threading and verify all 186 checkpoints, cycle count, picture and sound.
>
> ## 6. Compare the changes and decide what to keep
>
> Test each change alone against the unchanged build. When both help, test them together. Alternate which build runs first across three paired rounds. Extend close results to six. Compare release builds trained on the same scenes, each with its own profile.
>
> - **VU1 succeeds** if the worker spends less processor time on the same fight beyond normal run variation, without shifting the cost to other threads or worsening frame pacing.
>
> - **The turn improves** if delays at 50 Hz become consistently shorter or less frequent without causing larger spikes elsewhere.
>
> - **Check for regressions** in compiled Killzone and in first visits and compiled play for Ratchet & Clank 2, Jak II, Jak 3 and Gran Turismo 3. Report each game separately and reject changes that cause reproducible slowdowns or incorrect output.
>
> Record the starting measurements, changes tested, results and remaining uncertainty. Keep only changes with a repeatable benefit.

> Use this procedure to tell whether VU1 does less work and whether Killzone hands frames to the graphics thread on time. The same change can improve one or both results.
>
> # Replay settings
>
> Use a separate measurement folder. Base the runs on `build/measure/g94/runs94.ps1` and `batch-cp.ps1`. Record the starting revision (currently `d1ce2d0`), build options, modules and cache state. Keep the saved comparisons intact.
>
> Replay session `20261117-221825` from boot to frame 9,300. Restore the opening modules for each `kz-first` run and the fully compiled modules for each `kz-comp` run. Keep the recorded widescreen and 50/60 FPS patches and EE cycle rate 1. Confirm the VU1 worker is active in the log.
>
> ## Uncapped fight
>
> Use Vulkan at 1× and `-VuThread`. With `-Marks '6700,9300'`, subtract each thread’s processor seconds at 6,700 from its seconds at 9,300. Save elapsed time, the VU1, CPU and graphics thread times, and the 1% low across the 2,600 intervals. Compare first visits against first visits.
>
> ## Normal speed
>
> Use Vulkan at 3× to match the previous normal play check. With `scripts/windows/game.ps1`, pass `-VuThread`, `-ConsolePaceFrom 6600`, `-PaceFrom 6700` and separate output paths for `-Pace` and `-PaceIntervals`. Confirm 2,600 intervals and no skips. Starting the limiter early keeps its long first wait outside the fight.
>
> At 50 Hz, each frame has 20 ms. Flag intervals over 20.5 ms, following ADR 0094’s 0.5 ms allowance. Report the worst interval, count of flagged intervals and sum of their delays beyond 20 ms. Check frames 7,050–7,090, their neighbors and the whole fight. Keep each run’s frame numbers so a shifted delay remains visible.
>
> # Locating the cost
>
> **VU1.** Collect samples from the normal VU1 worker during the fight with matching symbols. The host’s `-TimeProfile` samples the main CPU thread only. If needed, use a temporary diagnostic build to sample the worker and count executed operations by unit, operation, mask, mode and flag use. A count of planned steps can include instructions after an early exit.
>
> **The turn.** The graphics queue can hold two frames by default. A stall at frame 7,062 can start earlier. In separate runs, compare CPU activity, waits for VU1 packets and time blocked as frames enter the queue. If the graphics thread stalls, compare identical first visits with fresh and reused shader caches as a diagnostic. Restore matched cache conditions for timing.
>
> **Avoid misleading comparisons.** `-VuReport`, `-Trace` and `-Sync` require VU1 on the main CPU thread. Use them to inspect activity or compare state. Recheck every speed claim with profiling and tracing off and the VU1 worker on.
>
> See `host/main.cpp` lines 531–537, 1690–1703 and 4597–4628, `host/profile.cpp` lines 38–44 and PCSX2’s `MTGS.cpp` lines 274–280 and 460–467.
>
> # VU1 tests
>
> **Exercise the handler.** Use a test counter to prove that an eligible instruction runs the shortcut. Add a deterministic case for the exact operation selected. `MAX.xyz` or `MINI.xyz` gives a predictable case without flag updates if selected. Keep a distinct value in W, including when writing the accumulator.
>
> **Check the result.** Compare all register bits, the accumulator, status and MAC flags, and emulated cycles. Cover overlapping sources and destinations, VF00, signed zero, extreme values and the supported clamping modes. Verify that VU0, instructions that write flags, other masks and unsupported modes never enter the shortcut.
>
> **Use the existing tests.** Run `sdk/interpreters/vu`, `programs/interpreters/vuwait` and `frames/software/ps2n-static-vu-thread/vu`. Run a VU self-test against PCSX2’s microVU with `-selftest-vu 150 -vu-static off`. The compiled self-test alone can bypass the code under test.
>
> **Replay twice for correctness.** In a deterministic run, compare the proposed interpreter with `-Interpreters reference-vu` at each event test. With normal threading restored, match all 186 checkpoints, the baseline EE cycle count, picture and audio. Investigate any discrepancy before accepting timings.
>
> See `tests/sdk/vu/vu1.vsm` lines 39–41, `tests/guest_test.cmake` and `host/selftest_vu.cpp` lines 439–483. The existing arithmetic lives in `runtime/include/ps2n/vu_ops.h`.
>
> # Deciding what to keep
>
> Screen each change in the same executable with a switch read before the scene. Remove experimental switches and counters before final tests. Build baseline and candidate with the same release settings, each with a profile collected on its own code using the same training runs. Rebuild game modules only when the change affects generated code.
>
> Run three pairs in alternating order. If results are close, run three more pairs with the order reversed. Compare each candidate with its paired baseline. For processor time, follow ADR 0094 and call a gain inconclusive if it falls within two standard errors of zero or within the larger variation between runs of either build.
>
> For the turn, compare the delay in milliseconds across runs, including runs with no late frames. Look for fewer or shorter delays without a new spike nearby. If the baseline delay fails to recur, report that result and make no claim of a fix.
>
> Report the results per change and per game. Keep only changes with repeatable benefits and no correctness failures or reproducible gameplay regressions. Record rejected approaches, measurements and remaining uncertainty in the project’s performance notes.
