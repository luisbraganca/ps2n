# ADR 0075: Speed again: no compiled game slower than stock PCSX2, measured first

- Date: 2026-12-03
- Status: accepted (the maintainer's words, and their approval of the step's
  plan, below). Put to the maintainer on 2026-12-04 and, at their word,
  committed and pushed; in no release yet (their answers, at the end).

## Context

- **Where things stood.** 0.6, timed on 2026-11-30 against stock PCSX2
  v2.9.198 built as its releases are, both sides with PCSX2's VU thread on:
  Jak and Daxter 0.97 times its time, Gran Turismo 3 1.02, Agent Under Fire
  0.97, Killzone 0.94; under WSL 2, Jak and Daxter 0.98
  ([ADR 0071](0071-0-6-is-released.md)).
- **The goal was set before.** Every game's sessions at or below stock PCSX2's
  time, as users get them
  ([ADR 0046](0046-compiled-games-at-least-as-fast-as-stock-pcsx2-as-users-get-them.md)),
  against stock PCSX2 with its VU thread on
  ([ADR 0051](0051-the-comparison-with-stock-pcsx2-said-as-it-is-vu1-on-a-thread-of-its-own-next.md)).
  Gran Turismo 3 has stood at it or just over it since that step: 1.01, 1.00,
  1.01 and 1.02 in the four releases since.
- **Speed had last been worked on on 2026-11-22** (VU1 on PCSX2's VU thread),
  but for one measurement that was not kept
  ([ADR 0070](0070-the-default-modes-fpu-results-clamped-only-where-that-changes-them-measured-first.md)).

## Decision

The maintainer's words of 2026-12-03, which opened the session:

> What should we work on next? I wanted to work on gameplay speed, because a
> compiled game can never be slower than an interpreted game (PCSX2). Let's
> optimize and improve.

How they were read:

- **Gameplay speed is the next step:** the speed of compiled play as users
  get it, a game's folder with its own counts, against stock PCSX2 as its
  users mostly have it (built as its releases are, its VU thread on).
- **"Can never be slower" is ADR 0046's goal, said again,** and the step is to
  go on past it: "optimize and improve".
- **"An interpreted game (PCSX2)" is the game as PCSX2 runs it.** PCSX2
  translates a game's code as it runs; the comparison is with stock PCSX2
  whichever way it is named.
- **Not a game's first sessions,** where code met for the first time is
  interpreted and takes about three times stock PCSX2's time until the next
  start. That was their question of 2026-11-20, answered then
  ([ADR 0043](0043-a-speed-step-compiled-code-against-pcsx2-and-faster-interpreters.md)).

The session read the logs, the code and the reports 0.6's timing had left,
changing nothing, and put a plan to them, which they approved as it stood the
same day, through the session's plan review and without further words:

1. **Measured first,** changing nothing users get: where a run's time goes
   today, on both sides, and which thread a run waits for.
2. **Then the costs the measurement shows,** largest first, one change at a
   time, each kept only if it gains.
3. **Time is counted as before**
   ([ADR 0011](0011-time-is-counted-as-pcsx2s-recompiler-counts-it.md)): every
   change keeps a run the stock run at every sync point, and every session the
   session at every fingerprint.
4. **Put to them at its end,** each change with its numbers: whether it is
   committed and pushed, whether their game folders get it, whether a release
   is made, and each change to PCSX2's code, which is theirs to decide
   ([ADR 0050](0050-pcsx2s-vu-thread-not-woken-where-it-is-not-in-use-ps2natives-first-change-to-pcsx2s-code.md)).

The session's choices within it, for the maintainer to decide otherwise:

- **The step's criterion, two numbers.** Every timed game at or under stock
  PCSX2's time, shown beyond the rounds' spread. And, on one and the same
  runtime, the compiled game taking no more than PCSX2's own recompilers: what
  the first number owes to the way the runtime is built is then left out
  ("What was found first", point 2).
- **Three sides timed in turns:** stock PCSX2; PCSX2's own recompilers on the
  release's runtime; the compiled game on it.
- **The four timed sessions stay the yardstick.** Primal and SSX Tricky have
  sessions of the maintainer's too; they are not added in this step.
- **What measures stays in the repository:** a script that times any number
  of sides in turns with each difference's standard error
  (`scripts\windows\time-turns.ps1`); the processor time of the main thread,
  the VU thread and the GS thread in a run's report; line tables in a
  folder's own compile, for measurements only.
- **How a change is judged:** what it was meant to remove is gone from the
  run's report and from the profile; timed in turns against the tree without
  it, both built the same way, ten rounds or more; under 1%, a second pair of
  builds, or it is kept on the first point alone and the log says so.

## What was found first (2026-12-03)

Read, nothing run ([docs/app-log.md](../app-log.md), "Speed again").

1. **No profile of a compiled game was current.** The newest were of
   2026-11-21 and 11-22, all older than PCSX2 v2.9.198, ADR 0057, ADR 0069 and
   ADR 0074's layout of a game's code, three of the four older than the VU
   thread.
2. **On a runtime built the same way, the compiled game had been the slower
   of the two.** On 2026-11-21, with the runtime link-time optimized and
   without a profile of play on both sides, each folder with its own counts,
   VU1 on the main thread, the compiled games took 1.05 to 1.09 times the
   time of PCSX2's own recompilers (docs/app-log.md, "The runtime itself"). The
   profile of play the release's runtime is built with, which stock PCSX2 does
   not have, took 4.3 to 6.2% off and made up for it. It had not been measured
   since, and never with the VU thread on.
3. **The game's own code is a quarter to a third of the main thread's time**
   with the VU thread on (Gran Turismo 3 on 2026-11-22: 4.4 s of 19.1 s). The
   rest is the event test, the IOP, sound, films, devices, which stock PCSX2
   pays for too.
4. **What a session does, by 0.6's own runs:**

   | | Event tests | The IOP's stretches (in its idle loop) | System calls | Dispatcher entries | Blocks compared with memory word for word | VU0's programs run |
   |---|---:|---:|---:|---:|---:|---:|
   | Gran Turismo 3 | 92.1 M | 70.9 M (47.8 M) | 5.59 M | 28.6 M | 44.1 M | 0.5 M |
   | Jak and Daxter | 81.2 M | 51.7 M (26.5 M) | 0.62 M | 6.3 M | 39.6 M | 113.4 M |
   | Agent Under Fire | 57.1 M | 50.1 M (45.6 M) | 1.68 M | 7.1 M | 2.3 M | 0 |
   | Killzone | 91.6 M | 70.5 M (56.5 M) | 1.23 M | 5.3 M | 22.8 M | 28.8 M |

5. **A system call sends compiled code back through the dispatcher,** every
   frame of it, and each function the game then returns into is entered again
   through the dispatcher: about five entries a call in Gran Turismo 3.
6. **A block of a page that is not write-protected** is compared with memory
   through a call out of line into code marked cold (`askAbout`), where
   PCSX2's code for the block compares in line.
7. **Which thread a run waits for had never been measured.** The profile
   looks at the main thread alone.
8. **No single large gain was in sight,** and what had been tried and taken
   out is not tried again in the same form: memory without the address table,
   and through PCSX2's fast-memory area; registers kept changed across the end
   of a block; a label holding what any way into it holds; the FPU's settings
   read once; 16-byte stores; the IOP's block exit; accesses to devices asking
   only where they may fault; a sampled profile; link-time optimization of the
   game's code; the default mode's FPU clamping.
9. **Two builds of the same source differ by up to 1%** (0.6's release runtime
   against that morning's: 1.04% on Jak and Daxter), so a gain under 1% is not
   shown by timing one pair of builds.

## Measured (2026-12-03)

Ten rounds in turns of each timed session, VU1 on PCSX2's VU thread on every
side ([docs/app-log.md](../app-log.md), "The baseline: three sides in turns"
and the sections after it):

| | Stock PCSX2 v2.9.198 as its releases are built | PCSX2's recompilers on the release's runtime | The compiled game |
|---|---:|---:|---:|
| Jak and Daxter | 33.22 s | 32.73 s | 31.25 s (0.941 of stock) |
| Gran Turismo 3 | 17.85 s | 16.83 s | 17.98 s (1.007) |
| Agent Under Fire | 26.36 s | 23.64 s | 25.25 s (0.958) |
| Killzone | 32.18 s | 31.18 s | 29.87 s (0.928) |

- **On one and the same runtime the compiled game was 6.8% behind PCSX2's own
  recompilers in Gran Turismo 3 and in Agent Under Fire,** and 4.5% and 4.2%
  ahead in Jak and Daxter and Killzone, where PS2Native's micro code takes the
  VU thread's load (25.7 s against 30.1 s; 10.0 s against 13.5 s).
- **The difference is the CPU thread's work;** no run waits for the GS thread.
- **Where it is,** by profiles of both sides and timings with PCSX2's IOP or VU
  recompiler in a provider's place: the game's compiled code (Agent Under
  Fire 1.7 s, a fifth of its run in one loop that waits for an interrupt
  while it counts down; Jak and Daxter 1.5 s); the accesses to devices, twice
  what PCSX2's recompiler pays, in every game (0.24 to 0.75 s; Agent Under
  Fire's loops that read the GS's status register); the IOP (0.25 to 0.84 s);
  the event test and the dispatcher in Gran Turismo 3 (0.4 s).

## The changes (2026-12-03 and after)

1. **System calls carried out in place: taken out.** The dispatcher's entries
   in Gran Turismo 3 fell from 28.6 to 9.4 million, and its time did not move:
   +0.07% without it, standard error 0.17%, ten rounds in one build.
2. **Loops a program only waits in, let pass** (the generator marks them; the
   runtime lets the times round after one that changed nothing pass at once,
   with the count they leave and the cycles they take, up to the time round in
   which an event comes due or the count runs out): kept. Agent Under Fire's
   library waits so for an interrupt while it counts down from five million,
   4,123 million times round a session.
3. **A read of the GS's own registers leaves such a time round one that changed
   nothing:** kept. Agent Under Fire's film player waits on the GS's status
   register; its loops of one block let pass went from 7 to 657 million times
   round.
4. **The IOP's idle loop carried out by the provider itself, an access to a
   device going straight to the core's function once its first is done, and a
   block of a page that is not write-protected compared four words at a time:**
   kept, with the two above (module version 9). Together, ten rounds against
   the baseline: Agent Under Fire 24.8% less time, Gran Turismo 3 1.4% less,
   Jak and Daxter and Killzone the same within the spread. Two programs of
   PS2Native's own hold the loops to PCSX2's recompiler at every sync point
   (`tests/programs/waitloop.s`, `gswait.s`).
5. **The IOP provider's stretch of time without the frame a block's call needs**
   (a stretch the idle loop takes whole no longer keeps every register): the
   disassembly showed the frame gone, the time did not move (round 2's runtime
   against it, ten rounds: −0.66%, +0.07%, −0.48%, −0.05%). Taken out.

## Where it leaves the games (2026-12-04)

The working tree has the second round's changes (items 2 to 4 above), module
version 9; the first and the fifth were taken out. Its release tree was built
again from it with the second round's profile of play; that runtime differs
from the one timed by the profiler's later changes alone (`host/profile.cpp`,
used only with `-TimeProfile`).

- **On Windows,** ten rounds in turns, twice (`S75d2`, `S75f`), against stock
  PCSX2 v2.9.198 built as its releases are, both sides with PCSX2's VU thread
  on:

  | | 0.6 (two rounds, 2026-11-30) | This step's baseline | Now, first timing | Now, second |
  |---|---:|---:|---:|---:|
  | Jak and Daxter | 0.97 | 0.941 | 0.931 | 0.936 |
  | Gran Turismo 3 | 1.02 | 1.007 | 1.000 | 1.000 |
  | Agent Under Fire | 0.97 | 0.958 | 0.776 | 0.773 |
  | Killzone | 0.94 | 0.928 | 0.931 | 0.937 |

  On the same runtime, against PCSX2's own recompilers: 0.952, 1.062, 0.859,
  0.968 (0.947, 1.063, 0.859, 0.973 the second time).
- **Under WSL 2** (Ubuntu 22.04, on the development computer), Jak and Daxter,
  ten rounds in turns against stock PCSX2 built as its releases are, both with
  the VU thread on: 0.983 of its time (−1.68%, standard error 0.20%; 0.6's two
  rounds: 0.98).
- **The criterion** is met by Jak and Daxter, Agent Under Fire and Killzone, on
  both counts. Gran Turismo 3 is level with stock PCSX2 (−0.05%, standard error
  0.25%), not under it beyond the spread, and 6.2% behind PCSX2's recompilers
  on the same runtime: many small costs, none worth more than about 1% that a
  change was found for, and the largest part left (system instructions and the
  dispatcher, 0.6 s more than under PCSX2's recompilers) not explained, since
  taking two thirds of the dispatcher's entries away changed nothing.
- **Tests:** on Windows the development tree 1,367 passed and the release tree
  1,357, 11 disabled as before; inside WSL 1,367 and 1,356, 11 disabled; none
  failed or skipped.
- **No change to PCSX2's code** was made or is proposed.

## Put to the maintainer

1. Commit and push the step: what it keeps, the tools that measure, the
   records. Recommended: yes.
2. Their PS2Native folders, on both systems, and their eight game folders given
   these programs after the commit. Every game compiles its code once in full
   (the module version is 9), about thirteen minutes for the eight; their
   memory cards, sessions and settings stay as they are. Recommended: yes:
   Agent Under Fire's sessions take a quarter less time where nothing holds
   them to the console's pace.
3. A release, 0.7, after that: ADR 0072 to ADR 0075 for users. About half a
   day of the computer, both systems. Recommended: yes.
4. This step's trial copies deleted after the commit: in `build\measure\kit75\games`
   the baseline's copies (`*-asis-base75`), the copies with line tables
   (`*-lt*`) and the timings' twins of this step (`*-t-*`, `*-p-*`), and the
   runtimes put aside (`build\measure\runtimes`): 66 folders, which free 15.7
   GB of the disk (the twins' files are hard links, counted once). The four
   measurement folders, the sessions, the scripts, the logs and the profiles
   stay. Recommended: yes; any of them can be made again.
5. Speed next: where Gran Turismo 3's system instructions and dispatcher take
   0.6 s more than under PCSX2's recompilers, measured first, and a change only
   where one is worth more than 1%; or the speed step ends here. Recommended:
   the measurement, after the release.

Their answers, on 2026-12-04:

> 1. Yes, and push. 2. Yes. 3. Yes. 4. Yes 5. Good idea, I agree.

How they were read:

- **Committed and pushed,** with the records of their answers to ADR 0074.
- **Their folders,** their PS2Native folders on both systems and their eight
  game folders, given these programs from that commit, as docs/development.md
  says ("The maintainer's game folders brought up to date").
- **A release, 0.7,** after that, as docs/development.md says ("A release"):
  made up to its draft, and published at their word.
- **This step's trial copies deleted** after the commit: the 66 folders of the
  fourth point.
- **Speed next, after the release:** where Gran Turismo 3's system
  instructions and dispatcher take 0.6 s more than under PCSX2's recompilers,
  measured first, and a change only where one is worth more than 1%.
