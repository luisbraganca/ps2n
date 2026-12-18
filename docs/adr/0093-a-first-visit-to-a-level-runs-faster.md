# ADR 0093: A first visit to a level runs faster

- Date: 2026-12-18
- Status: accepted (the maintainer's answers, below); reviewed, checked and
  timed on copies, committed and pushed. Not released ("Not yet"), not in
  their game folders.

## Context

Speed during play comes first (ADR 0090). With 0.12 (ADR 0092), Ratchet &
Clank 2's recording, everything it met compiled, takes 1.06 times stock
PCSX2's time. What a game meets for the first time, above all a level not
played before, runs interpreted until it is compiled, at the menu over the
game or when the game closes (ADR 0082, ADR 0084).

Another session, at the maintainer's word, worked on that first visit in
Ratchet & Clank 2's recording. The maintainer's words to it are not in this
session's records. It left its change in the working tree, not committed,
with its account at the end of docs/app-log.md. The maintainer sent its
report to this session, a picture of it without a word of their own. It
begins:

> Implemented the gameplay optimizations. Ratchet & Clank 2's first-visit
> gameplay ran 25% faster in the measured section.

and ends:

> The changes are in your working tree. Your installed games and saves are
> untouched, and nothing has been published.

## The change, as that session made it

- **The interpreter's answer kept at a compiled label.** A compiled
  function's label asks the runtime about its block (`blockStart()`,
  `blockAsk()`) at every execution where no image's code holds the block's
  words, and a level can put new code at an old label millions of times over.
  0.12 kept the answer only where compiled code runs the block (ADR 0091).
  `Block::told` now keeps it for a block that no image holds too, with the
  interpreter's count at that label (`InterpretAtLabel`), for as long as the
  block, the label's image and function body, and the images in use stay the
  same. `RunRecBlock` still checks a block on a page that is not
  write-protected at every execution, and throws it away when its words
  changed. Not in the reference interpreter (`-interpreters reference`).
- **Transfers between the EE and VU0 without the general path.** In the
  interpreter, the step of a `QMFC2`, `CFC2`, `QMTC2`, `CTC2`, `LQC2` or
  `SQC2` counts the time, adds the cycles and brings VU0 up as `RunRecStep`
  does, then runs the move's own function (`TransferStep`). A step with more
  to it, one that forces an event test or ends the block among others, takes
  the general path as before, and so does a branch's delay slot. For compiled
  code's synchronized `QMFC2`, `QMTC2`, and `CTC2` to VI1 to VI15 that have no
  interlock of their own, the runtime keeps the two registers' addresses
  beside what it keeps of the step's place (`Cop2Move`, beside `cop2Sites`),
  and makes the move without decoding the instruction again.
- **Frame times** (`host/frame_pacing.h`): given `-pace`, the host keeps the
  time of every frame on the CPU thread and reports percentiles and lows at
  the run's end (`-pace-from`; `-FramePacing` in `time-games.ps1` and
  `time-turns.ps1`). Without `-pace`, nothing is kept.
- **A test program,** `tests/programs/revisit.s`: a compiled function whose
  code is rewritten and restored while it runs, called again after each
  change. The answer kept to interpret it is found out of date each time, a
  change in a delay slot is noticed at the very next call, and in
  `modules-swapped` the modules are put in place again while an answer is
  kept.
- The module version stays 9: compiled code and the runtime share nothing
  new, and the folders' modules run unchanged.

## The maintainer's answers (2026-12-18)

This session read the change and the other session's account, and put three
questions to the maintainer, each with a recommendation:

> 1. **Should it go on toward a commit?** I recommend yes, but only once its
>    checks are done: the full tests on both systems, a Linux build, and Jak
>    II and Jak 3 run to frame 60,000 against their sessions. That's about an
>    hour of the computer, best done by the session that wrote it. Otherwise
>    it stays a trial in the working tree. When committed, it also needs its
>    own ADR and a log section of its own; for now it sits inside 0.12's.
> 2. **Should I review its code independently?** I recommend yes, before it's
>    committed. I'd look at how the cache is cleared when code is rewritten or
>    loaded at the same address, or when modules are swapped at the menu. I'd
>    also check that the new transfer path does exactly what the general one
>    does. That's about 20 minutes of reading, with no load on the computer.
> 3. **Should it be timed in rounds before any figure is published?** I
>    recommend yes, after 1 and 2. That means three rounds each way of the
>    first-visit stretch, plus the four timed games against stock PCSX2. It's
>    about 2 hours, with nothing else running.

Their answer:

> 1. Yes      2. Yes that was my idea.     3. Yes

How it was read: this session reviewed the change, ran its checks and timed
it in rounds, then committed it with this record and a section of the log of
its own. The checks were said to be best done by the session that wrote the
change; the maintainer brought the change and their answers to this one,
which did them. "That was my idea": the review is what they had wanted of
this session. The first answer says "a commit": it is not pushed until they
say so.

## Reviewed

Read by this session, line by line, against what each part stands in for.
Nothing was found to correct.

- **The kept answer** gives what `BlockStartAsked` would have given. Only
  `BlockStartAsked` sets a block's body or its kept answer, and it keeps the
  interpreter's only for a block it found no image holding (`kBodyNone`), at
  the block's own start, outside the reference interpreter, and not for a
  timeout loop or for `sceMpegIsEnd` under the MPEG skip game fix. Such a block
  is never looked into again while it is there: only an image no longer in
  use makes `BlockStartAsked` look again, and every change of the images in
  use, a compile at the menu included, is followed by `FlushCache()`, which
  changes the epoch the kept answer is keyed on. A block formed again starts
  empty (`blocks::Form`), so no answer outlives its block. `RunRecBlock`
  checks a block of a page that is not write-protected at every execution, as
  before, and the count at the label goes on as before. `blockAsk()` and
  `blockStart()` hand back what `BlockAskAsked` and `BlockStartAsked` did.
- **`TransferStep`** does what `OtherStep` and `RunRecStep` did, in the same
  order: the time counted up to the step, the cycles added where the step
  says so, VU0 brought up (`Cop2Prologue`, with the same two arguments as the
  general path works out), then the move, whose own function does the
  fastmem check where the step allows it. Its operands are the general
  path's (`FS` the instruction's `rd`, `FT` its `rt`). Every flag tested fits
  the step's 16 bits. A delay slot never runs its own step function: the
  branch's `OtherStep` carries it out (`RunRecBranch`).
- **The compiled code's short path** adds the same cycles, brings VU0 up the
  same way and moves the same bytes as `CarryOutCop2` for the moves it takes
  (`QMFC2` to a register other than zero, `QMTC2` to a register other than
  VF0, and `CTC2` to VI1 to VI15, 16 bits, as `ops_cop2.cpp` writes them).
  The registers' addresses are kept, not their values: VU0 may change a value
  up to the move. They are written together with the place they belong to
  (`cop2Sites`), and only there (`FindCop2Step`).
- **Frame times** are kept only with `-pace`, one time a frame.

## Checked (2026-12-18)

- **Every test on both systems,** each system's two trees built again with
  the change: 1,611 in each development tree, 1,689 in the Windows tree a
  release is made from and 1,688 in Linux's, inside WSL 2. Every one passed,
  none skipped, none disabled. The new program brings 42 tests to a
  development tree and 43 to a release's.
- **Jak II and Jak 3,** two sessions of each run to frame 60,000 on copies of
  the maintainer's folders as 0.12 left them, with the runtime of the tree a
  release is made from: each the session at every one of the 1,200
  fingerprints compared. In Jak 3's two, the interpreter carried out a block
  at a compiled label 382,156 and 681,900 times, and compiled code handed
  8,344,412 and 41,437,185 `QMTC2` to the runtime while VU0 ran.
- **Ratchet & Clank 2,** in each of the six runs timed below: the recording at
  every one of the 1,290 fingerprints compared, to frame 64,500.
- **The other session's own checks** are in its account (docs/app-log.md): the
  tests of five kinds of program, and the four timed games' sessions whole
  with frame times kept.

## Timed (2026-12-18)

Alone on the computer, after the checks.

- **Ratchet & Clank 2's first visit,** frames 59,700 to 64,500 of its
  recording, where the level's code is not compiled yet: 57.819 s with the
  change and 71.594 s with 0.12's logic, the means of three rounds each way in
  turns (57.3 to 58.3 s, and 71.3 to 71.9 s). That is 0.81 times the time, 1.24
  times the frames a second. With the change no stretch of 300 frames was
  under 99% of the console's pace, where 0.12's logic had 3 or 4 of the 16; the
  slowest 1% of the intervals between frames ran at 58.4 to 58.7 frames a
  second, where 46.2 to 47.1. In the same runs, the beginning of the visit
  (frames 54,000 to 59,700) took 0.82 times the time, and the compiled play
  before it (frames 300 to 54,000) 0.99 times.
- **The four timed games against stock PCSX2 v2.9.198,** built as its
  releases are, with its VU thread on, ten rounds in turns, as a release times
  them: Jak and Daxter 0.91 times its time, Gran Turismo 3 0.97, Agent Under
  Fire 0.76 and Killzone 0.93, where 0.12's own timing had 0.91, 0.99, 0.77 and
  0.94. No game is slower against stock PCSX2. Their sessions are compiled
  whole: the interpreter carries out at most 1,063 of their EE cycles. Stock
  PCSX2's own times were 4 to 8% shorter than in 0.12's timing, so the seconds
  of the two timings are not compared, only their ratios.

## The session's choices, for the maintainer to decide otherwise

- **Each side timed with a profile of its own code.** A runtime built with a
  profile of other code loses the counts of every function that changed. The
  change is timed with the profile the other session counted on it, over the
  seven training runs a release counts (`build\measure\play93\play.profdata`).
  0.12's logic is timed with main's profile, as 0.12 has it
  (`play93\baseline`).
- **The tree a release is made from is set back to main's profile**
  (`build\pgo\runtime-windows.profdata`) once the timing is done, and built
  again. The counts of the functions the change touched are dropped there
  until the next release counts the profile again on its own code, as every
  release does.
- **Ratchet & Clank 2's first visit is timed as the other session timed it:**
  the frames from 59,700 to 64,500 of the recording, beginning with the whole
  session's modules and taking the opening's at frame 54,000, from the CPU
  thread's pace every 300 frames. Three rounds each way, in turns.
- **Jak II and Jak 3 are run to frame 60,000,** not whole: they load the most
  code at addresses other code was at, which is what the kept answer is about.
- **The other session's account is kept as it wrote it,** under this record's
  heading in the log, with this session's after it.
- **The website's test counts move with the tests** (`docs/index.html`,
  `README.md`, `docs/site/README.md`). Its figures of speed stay 0.12's, which
  is what users have.
- **Committed and not pushed:** their first answer says "a commit". Not
  released and not given to their game folders: a step that changes what
  users get is put to them before either. The copies it was checked on
  (`build\measure\t93`) are kept until they say.

## After the commit (2026-12-18)

Put to the maintainer with these results, three questions, each with a
recommendation:

> 1. **Push `main`?** This also publishes the website's new test counts. I
>    recommend yes.
> 2. **Release this as 0.13?** That's how it reaches your game folders. A
>    release counts the profile again and times everything, about 3 hours of
>    the computer. I recommend yes, when the computer is free for that long.
> 3. **Delete the check copies?** That's the Jak II and Jak 3 copies (1.6 GB)
>    and the runs' outputs (0.4 GB), keeping the scripts and logs. I recommend
>    yes. I'd keep the other session's measurement folder (690 MB) until the
>    next release, since it's the setup for timing the first visit again.

Their answer:

> 1. Yes
> 2. Not yet
> 3. Yes

How it was read:

1. `main` was pushed with the commit, and the website with it.
2. No release for now: their game folders keep 0.12, and a release is put to
   them again later.
3. The copies the checks ran on were deleted: the two games' copies
   (`build\measure\t93\jaks`), the runtime copied for them (`t93\host`) and the
   runs' outputs in the development tree
   (`build\windows-clang\ps2n\tests\game\t93`). The scripts and logs of
   `build\measure\t93` are kept, and the other session's
   `build\measure\play93` until the next release.
