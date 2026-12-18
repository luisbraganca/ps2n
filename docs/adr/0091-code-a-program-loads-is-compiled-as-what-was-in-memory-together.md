# ADR 0091: Code a program loads is compiled as what was in memory together

| | |
|---|---|
| Status | Accepted; built and measured on copies; committed at the maintainer's word (2026-12-18), for 0.12 |
| Date | 2026-12-17 |
| Decided by | Maintainer |

## Context

[ADR 0090](0090-jak-ii-and-ratchet-and-clank-2.md) ran the maintainer's first
session of Ratchet & Clank 2 again, with everything it met compiled: 2.86
times stock PCSX2's time. The session that measured it named two targets
(docs/app-log.md, "Jak II and Ratchet & Clank 2 (ADR 0090)"):

1. a quarter of the CPU thread's time in the game's first slow stretch was in
   `blockStart()`, which a label of a *variant* of a function calls at every
   execution;
2. almost all of what was still interpreted inside the executable was blocks
   that lie across two functions, each part of them known.

Both come from one thing. Ratchet & Clank 2 loads each level's code over the
end of its executable's own (from `002A3288` to `00352D08`) and past it.
PS2Native took what it found there for other versions of the executable's
functions, cut where those begin and end. The level's functions begin and end
elsewhere, so their code came to pieces that start in the middle of a function.

## Decision

The maintainer sent that session's report to this one, two pictures of it
without a word of their own. The report ends:

> I'd tackle the lookup caching first, then implement cross-function
> compilation. Both are general improvements that could benefit other games,
> even if compilation takes longer.

How it is read: both are worked on, in that order, each measured apart and held
to the recording. What it is for is in their words of the same day (ADR 0090):

> I don't mind compilation time, if we ever reduce time, it should be gameplay
> time.

What it changes for users is measured first and put to the maintainer before
it goes into a game's folder or a release, as every such step is.

## The design, as the session chose it, for the maintainer to decide otherwise

**The answer kept with the block (target 1).**

- What `blockStart()` tells a label that asks at every execution is kept in
  the runtime's record of the block (`Block::told`), and so is which other
  compiled code runs the block in the label's place (`Block::passed`). Both go
  when the block is thrown away or the images in use change. Until now one
  table of 1,024 places held the last answers, and forming or throwing away
  any block made all of them void.
- It is for what still has such labels: variants of the BIOS's functions and
  of those of executables a program loads itself, games compiled before this
  one, and blocks whose label is in other code than runs them.

**Code compiled as what was in memory together (target 2).**

- **Captured whole.** From a block that ran and that no compiled code was made
  from, the runtime follows the code through branches, jumps and calls, as
  memory holds it then, and writes down all of it as one piece
  (`[[overlay]]`), up to code that an image of something else holds and memory
  still has. Before, it wrote down the words over each of the executable's
  functions (`[[code]]`) and, outside the executable, each block (`[[block]]`).
- **Compiled as code of its own.** Each such piece is an image with functions
  that begin and end where its own code says. A block that lay across two of
  the executable's functions lies in one of its own. Nothing about time
  changes: blocks begin and end where PCSX2's recompiler would have them.
- **Picked by what memory holds,** as before (ADR 0057): a block runs compiled
  only where its words are those it was compiled from. Where several images
  hold it, the one found to be in memory last runs it, so that what runs stays
  in one image.
- **Put together over sessions.** Pieces that agree wherever they hold the same
  addresses become one. Two that differ in at most one of 64 of those words
  are the same code changed in places: the larger keeps its words, and of the
  smaller only the blocks that are different are kept. Any others are other
  code at the same addresses. One in 64 is this session's number. Of the
  pieces two runs of Jak II, of Jak 3 and of Jak and Daxter captured at the same
  addresses, 420,493 pairs, 7,592 were the same, 2 differed in one word of 539,
  and all the others in more than one in 16, most in more than a quarter: any
  number from one in 256 to one in 16 tells them apart alike.
- **The module version stays 9.** What a module and the runtime share is
  unchanged but for a bit an older runtime does not look at. A capture with an
  `[[overlay]]` cannot be read by 0.11's recompiler: a game's folder that has
  one cannot go back to 0.11 without it.

**Code compiled from single blocks is captured again (found by measuring
target 2).**

- A folder made before holds such code block by block, and 0.11 wrote down only
  code that nothing was compiled from: what it had, it would have kept as it
  is. A block two levels have in common is in one image, the blocks around it
  in another, and a loop of both passes from image to image at every turn, each
  time from inside the turn before. In Ratchet & Clank 2's second level that
  was 236,417,547 times in 86,100 frames.
- **Passing a block on costs little now.** Each turn of such a loop went
  through `blockStart()` twice, from inside the turn before, 4,400 bytes of
  stack further down each time: the frame that saves the compiled code's
  registers. The answer is now looked up without that frame, and only the call
  into the other image saves them (`PassOn`).
- **Such a block is written down all the same,** with what it leads to, while
  it goes on running compiled. It is no new code: neither the notice nor the
  menu over the game speaks of it, and a compile there leaves it out. The
  compile after the session has it as an overlay. So a game made before is
  compiled the new way after its next session, not by an update alone.
- **What was captured before goes with the overlay that has it,** once nothing
  known to have run in it would be without compiled code. A level played again
  only in part is handed over only in part.
- **A folder brought up to date counts once more,** as after every update that
  compiles its game again (ADR 0048): counts are kept by the compiled
  functions' names, and an overlay's functions are new ones. Every file of a
  game's EE code includes the header this work changes (`ps2n/recomp.h`), so the
  update compiles all of them, and the compile after its next session, the one
  that captures the overlays, counts on that session. No rule of the wizard's
  changes. Between the two, the code compiled as overlays is not counted (below).

**Code that begins as other code at its address did** is captured from where
it differs. Jak II and Jak 3 run, in one place, code that each file they load
runs once, much of it with the same first words, and load several versions of
some functions at one address. A session after the compile may note such code
again from further up, and the compile after that holds it: 26 to 28 pieces in
each of their sessions after the first compile, none of Jak II's and one or two
of Jak 3's after the second, none after the third, 0.00% of the EE's cycles
each time (on 0.11's own modules, Jak 3's sessions met code for the first time
in 3 or 4 half seconds too). It is left so, for the maintainer to decide
otherwise.

**VU0 gone on with where it stopped, and its waits let pass (found by
profiling target 2).**

- With both targets done, what was left of the slow stretches was VU0. The
  game's code feeds a micro program on VU0 register by register while both
  run. PCSX2 brings VU0 up to the EE's time before every such transfer, in
  runs of 16 cycles at least: 9,012,436,029 runs in the whole recording,
  8,689,257,192 of them stopped for their cycles, of 6.9 blocks each.
- **A program stopped for its cycles goes on at the block it stopped
  before** (`Vu::paused`). Before, the program and the block were found again
  for every run.
- **A wait passes at once** (`WaitLoop`). Most of those blocks are a loop of
  one or two that only tests whether the EE has written a register. What such
  a loop does to the machine is the count of cycles, so the provider works out
  with one division how far the run's cycles take it.
- **The transfers themselves** (`cop2Instruction()`) are told apart once.
- Neither changes a result or a count: the same programs stop at the same
  blocks after the same cycles.

**Code followed on from a delay slot (found on the way).** An instruction in a
delay slot may be where another branch goes. What comes after it was not
followed from there, in the code of the BIOS's files, in code captured outside
an executable, nor at first in overlays, and a block that began there was
interpreted at every execution, met as new again after every compile. It is
followed now (`core/include/ps2n/follow.h`).

**The order compiled code is looked for in (found on Jak II).** A label of the
executable's own code now asks other images too, overlays and executables the
program loaded itself, and the first that holds the block runs it. Jak II loads a
movie player, an executable of its own whose C runtime begins with the same words
as the game's at the same addresses, which the runtime puts in use from the start
for that reason, as 0.11 did. Looked for in the player before the game's own
code, a block of the game's ran in the player's and went on to a label of the
player's, whose code was not in memory: the game's next block was interpreted,
and the player's function captured with the game's words. The order is now: the
asker's own code where it is the BIOS's or a loaded executable's, the overlays,
the executable's own code, a loaded executable (`Identify()`,
`tests/programs/samestart.s`).

## Measured

On copies, against stock PCSX2 v2.9.198 built as its releases are, its VU thread
on, Vulkan at 1×, without a speed limit (docs/app-log.md, "Code a program loads,
compiled as what was in memory together").

- **Ratchet & Clank 2's session of 67 minutes,** on the copy as a folder brought
  up to date ends (what it met compiled the new way, counted again): 803.8 s,
  where stock PCSX2 took 748.9 s in turn with it, 1.07 times stock's time; 0.11
  took 2.86 times (ADR 0090). With the runtime's profile of play counted on this
  work's code, as a release does (below), 750.0 s where stock took 711.8 s in
  turn with it, 1.05 times. 300 frames at a time, a median 1.06 times stock's
  time; none below the console's pace. The interpreter carried out 193 EE
  cycles in the whole session, where it had 66,172,990,249. The game's module
  is 95.1 MB, where it was 143.5 MB.
- **Each part, apart,** on the same recording:
  - the answers kept with the block: frames 25,800 to 29,100, 10.6% less time;
  - the levels' code compiled whole: the whole session 1,010.6 s, where 0.11
    took 2,103.1 s;
  - VU0 gone on with, its waits let pass: frames 25,800 to 29,100, 8.2% less;
  - the cheap pass: frames 59,700 to 86,100, 124.5 s where 148.4 s;
  - what was compiled from single blocks captured again and compiled: frames
    59,700 to 86,100, 107.5 s where 124.5 s.
- **The folder's own count of play** gains nothing on the levels' code
  counted again, or with the code that did not run in the minutes counted
  compiled as code nobody knows about rather than as cold code (105.1 and
  105.4 s where 105.7 s): it stays as it is.
- **Jak II and Jak 3,** whose engine is code they load, on copies of the
  maintainer's folders taken through what an update to this work brings, two
  sessions each to frame 60,000, three rounds in turns: counted again, Jak II
  took what it took on 0.11 (146.6 s where 147.0 s, 277.1 s where 276.1 s), and
  Jak 3 9.1% and 1.2% less (297.3 s where 326.9 s, 327.2 s where 331.2 s). In
  the one session between the update and the count, Jak II took 5% more, Jak 3
  5% less and 3% more.
- **The four timed games** (ADR 0047's), on copies of their folders as 0.11
  made them, compiled after one session with this work's programs and counted
  once more, as an update leaves them: 0.99 to 1.00 times 0.11's time on the
  same session, six rounds in turns, no change to speak of (Jak and Daxter 33.09
  s where 33.35 s, Gran Turismo 3 18.65 s where 18.82 s, Agent Under Fire 21.19 s
  where 21.34 s, Killzone 32.56 s where 32.53 s; Agent Under Fire's runs leave its
  session at frame 1,900, ADR 0051). In the one session between the update and
  that compile, Jak and Daxter, which runs code it loads, took 3.5% more, and the
  other three, whose code is their executables', as long as on 0.11.
- **A new game's first session,** Jak and Daxter's and Gran Turismo 3's, took
  3.2% and 2.8% longer, while it captured all it met the new way. The session
  timed after its compile took as long as after the old way's, with much less
  of it interpreted (991,075 EE cycles where 6,760,879, and 3,389 where 508,533).
  The capture itself took no time the profile could see: what grew was the
  interpreter's own functions (below).
- **The runtime's profile of play** (ADR 0047) was counted on 0.11's code, and
  the compiler drops a function's counts where its code changed: this work's
  builds had none for the interpreter's `ProviderExecute` and `RunRecBlock`,
  for `jump`, `dispatch`, `blockStart` and `cop2Instruction`, among 16 functions
  of `runtime/ee_provider.cpp`. The timings above were made so, all but Ratchet
  & Clank 2's second. A release counts the profile again on the code it
  releases. Counted again on this work's code, as a
  release would (`build\measure\rt91\pgo`), and timed in turns against `main`'s
  runtime with 0.11's: a new game's first session took 0.4% (Jak and Daxter)
  and 0.2% (Gran Turismo 3) longer, under 1% of the CPU thread, where it had
  taken 3%; the four timed games 0.998 to 1.002 times 0.11's time; Ratchet &
  Clank 2's session 1.05 times stock PCSX2's (above). Three of the seven
  training folders (`build\measure\kit15\games\jakfirst`, `gt3first`, `primal`)
  keep ADR 0089's programs and modules until the next release brings them up to
  date, as ADR 0089's log says, and no runtime of `main` loads those modules;
  copies brought up to date as a release brings them stood in for them.

## Built and checked

Every test of both Windows trees passed, with the maintainer's BIOS, none
skipped and none disabled: 1,569 in the development tree, where there were
1,440, and 1,646 in the module tree, where there were 1,514. The new ones are
the programs `levels`, `vuwait` and `samestart` under every configuration, and
`overlay` and `selfmod` built from captures written the way before
(`earlier-capture`): nothing of them interpreted, and what ran as versions or
single blocks written down again, as the capture the new way has it. On Linux,
under WSL 2 (Ubuntu 22.04) on the development computer, built from the same
working tree: 1,569 in the development tree and 1,645 in the module tree, every
one passed, none skipped and none disabled, one fewer in the module tree than
on Windows as before (2026-12-18).

`vuwait` is the first of our programs whose EE code and a running micro program
exchange data. It is compared with stock PCSX2 under every setting but
VUSyncHack and FullVU0SyncHack, as the console-recorded VU programs are
(docs/development.md, "The tests: suites and configurations"): there stock PCSX2's own run of it came out
one of two ways from one start to the next, parting at its sync point 23,730,
through the 64-bit read of `nextBlockCycles` that PS2Native does not follow
([ADR 0056](0056-jak-and-daxter-at-a-130-ee-cycle-rate-its-interpreted-code-looked-for-next-nextblockcycles-kept-alone.md),
decision 3); PS2Native's, made to read the 64 bits for a trial, did the same.
Those two comparisons are not made
(`PROGRAMS_UNSTEADY_same-as-stock-fix-vusync` and `-fix-fullvu0sync`,
`tests/same-as-stock-known-differences.cmake`), and are not counted among the
tests.

## The maintainer's answers (2026-12-18)

Put to them as six questions: committing and pushing ADR 0090's records and
this work as two commits; a release, 0.12, with this work; their game folders
brought up to date after it; the pieces of code that begin as other code at
their address did; the three training folders; the measurement copies. Their
words:

> 1. Yes   2. Yes    3. Yes    4. LEave them    5. Leave them    6. Keep them
> until the release only, then delete them.

How they were read:

1. ADR 0090's records were committed alone, then this work, and both pushed.
2. 0.12 is made with this work, as every release is (docs/development.md,
   "A release"): its profile of play counted again on its code, every test,
   the timings.
3. Once 0.12 is out, the maintainer's game folders are brought up to date with
   it (docs/development.md, "The maintainer's game folders brought up to
   date"), while no game of theirs runs.
4. Code that begins as other code at its address did is captured and compiled
   as above; the runtime is not changed for it.
5. kit15's three training folders stay as they are: 0.12's training part
   brings them up to date.
6. The copies in `build\measure\rt91` are kept until 0.12 is released, then
   deleted, their logs and scripts kept, as ADR 0089's were.
