# ADR 0102: What a game meets for the first time is compiled while it is played

- Date: 2026-12-24
- Status: accepted. Worked on at the maintainer's word and as they then
  asked for it (below); built, checked and measured on copies; kept and
  committed at their word, their folders given it from the commit, no
  release yet, and the step after it begun ("What was put to the maintainer,
  and their answers"), all on 2026-12-24. How it is done is the session's
  choice, listed near the end for the maintainer to decide otherwise.

## Context

Code a game runs that nothing was compiled from is interpreted until the
game's folder compiles it: after the session, in a window of its own, and
before the next start whatever is left
([ADR 0040](0040-a-game-compiles-in-a-window-of-its-own-and-never-starts-with-anything-left-to-compile.md));
since 0.10 also at the menu over the game, at the player's word, while the
game waits
([ADR 0082](0082-a-game-compiles-at-the-menu-at-the-players-word-and-plays-it-compiled.md)).
Never while the game plays: "I think running the game while compilation is
running in the background shouldn't be allowed"
([ADR 0037](0037-p4-8-done-a-game-does-not-play-while-it-compiles.md),
2026-11-18), and, asking for the compile at the menu, "I don't want
compilation while playing because that could affect performance"
(2026-12-07).

With 0.15 published the maintainer asked, on 2026-12-24:

> What should we improve next? For context, don't improve compile time
> (compile frequency during gameplay sure). Gameplay performance should be a
> priority over compile speed. Anyway, what should we work on next?

and, while the session was looking: "Don't keep it as light reading."

The session looked at what their own game folders had recorded of play,
reading and running nothing of theirs (30 hours in seven games, 2026-11-23
to 2026-12-17, played with the programs of their day, none newer than 0.11;
`build\measure\play-records`):

- **Where a game fell behind the console's pace, it was running code not
  compiled yet.** Of 21,021 stretches of 300 frames, 113 were under 98% of
  the console's rate; in 97 of them an interpreter carried out 1% or more of
  the EE's cycles or of the vector units' blocks (Ratchet & Clank 2 33 of
  33, Primal 43 of 43, SSX Tricky 21 of 22).
- **They stopped to compile 43 times,** and waited 37 minutes for it in all:
  Jak 3 32 times in 14 hours (26 minutes), Ratchet & Clank 2 six times in
  one session of 66 minutes (9.3 minutes), Gran Turismo 3 four times, Silent
  Hill 2 once.
- **Jak 3 kept the console's pace** in all but 12 of its 10,142 stretches,
  and had no more long frames in the stretches with new code than in those
  without: what its 32 compiles gained, the records do not show.
- **Jak 3 never stops meeting new code:** 12,000 to 37,000 blocks new to its
  folder in each of nine sessions, 47% of them the words of a block it
  already held at another address (ADR 0089's matter).

It proposed, as the next step, "new code met during play, compiled while
the game goes on and switched in by itself, so you never stop to compile",
with a measurement that decides before anything is built ("If no
confinement leaves the game's late frames and thread times within their
normal spread, the step stops there"), and two questions: "1. **Work on
this next?** I recommend yes, with step 2 as a hard stop." and "2. **Change
the menu's offer either way?** I recommend yes: offer "Compile new code"
only where the game has fallen behind with new code, as the notice already
does."

## Decision

The maintainer's answers, both on 2026-12-24. To the proposal:

> Ok let's work on it.

And an hour later, while the measurement folders were being made:

> What if we keep the same behavior (alert when new code is found, if FPS
> decrease or slowdown is noticed, have the "compile now" menu option if
> there are pending compilations) but, during gameplay, compile the code
> making sure it doesn't affect gameplay (compile slower if needed)? Maybe
> we would also need to improve the interpreter performance?

How they are read:

- **The step is worked on,** measured first, on copies: nothing committed,
  pushed, released or put into their game folders without their word.
- **The notice and the menu stay as they are.** The notice shows where the
  game falls behind the console's pace while it runs code met for the first
  time (ADR 0084); the menu offers "Compile new code" where the session has
  met code no module in use has (ADR 0082). The session's second question is
  answered so: the menu's offer is not changed.
- **A game compiles while it is played,** which ADR 0037, ADR 0040 and ADR
  0082 kept it from, on one condition: that it does not affect the play.
  Slower is no objection ("compile slower if needed"): where a way of
  compiling costs the game anything, a slower one is taken. ADR 0037's
  second decision and ADR 0082's "never while it plays" are changed for a
  compile that keeps to that, and for no other: the compile in a window of
  its own after a session and before a start (ADR 0040) and the one at the
  menu (ADR 0082) are as they were.
- **The interpreters:** a question, answered below with what was measured
  ("The interpreters").
- **No compiler of the PS2's code in the game's process** (ADR 0003, ADR
  0006), as at the menu: the compile is the folder's own, `ps2n-remake` with
  the folder's toolchain, in a process of its own.

What it comes to for a player:

1. **New code is compiled as they play.** Where an interpreter carries out a
   part of the game's work that is worth it, what the game has met since is
   compiled on processors the game does without, at the lowest priority, and
   put in use as soon as it is there, between two frames. Nothing is asked
   and nothing is shown, but for the notice where the game is behind
   meanwhile, which then says that the code is being compiled.
2. **The menu and the compile after the session are as before.** "Compile
   new code" is offered where anything the session met is not in use
   compiled; chosen, it compiles all of it at once, on every processor,
   while the game waits. The compile after the session takes all the session
   met into the game's modules: what was compiled beside the game served
   until the game ended.
3. **On a computer with fewer than four cores,** or with two fast cores and
   slower ones, nothing is compiled beside the game: it plays as 0.15 does.

## The design

As the session chose it; "The session's choices", further down, lists what of
it the maintainer may want otherwise.

**Only what is new is compiled, into modules of its own, put in use beside
those there are.** A compile at the menu makes the game's four modules again
and puts them in the place of those in use: every file a new piece of code
touches (Jak 3: 365 of 580 for its first stretch of new code, 33 s on twenty
processors with the game waiting), the whole of them loaded on the game's
thread, every frame of the code replaced left. Beside a game that plays,
none of that is affordable. So:

- **The runtime gives what it met since it was last asked**
  (`ee::overlays::TakeNew`, `vu::TakeNew`, `iop::TakeNew`): the code the
  program loaded that nothing was compiled from, as it is kept for the
  compile after the session (ADR 0091), but only the words met since, every
  block that began there since whole; the executable's own blocks that begin
  where its compiled code cannot be entered; the plans of micro code that
  ran interpreted and the shapes of the IOP's blocks formed since. Taken
  between two frames, by the page and by what is new alone, so that a
  session of hours asks as little as its first minute; written down on a
  thread of its own.
- **The folder's own compile makes modules of that alone** (`ps2n-remake
  --more`, `ps2n-recomp compile --outside-only`): first the micro code and
  the IOP's code, little of it and soon there (`ps2n-more-first`), then the
  EE's (`ps2n-more-ee`), in a folder of its own in the game's `work`. At
  idle priority, on the processors named, as many files at a time. Neither
  the game's captures nor its modules know of it. One that fails or is
  stopped gives what it was made from back to the runtime, which gives it
  again to the next; one that has not ended after an hour is stopped as one
  that failed. It ends with the game, however the game ends.
- **Each module is loaded on that thread and put in use between two frames**
  (`ee::AddImages`, `vu::AddImages`, `iop::AddImages`), beside those in use:
  nothing in use is replaced and no frame is left. Time is counted by the
  blocks PCSX2 would have formed, whatever carries them out (ADR 0011): the
  run is the run it would have been.
- **PCSX2's VU thread is waited for only where it is never done.** VU1's
  plans and blocks are that thread's while it has work. Taking code, and
  giving the vector units a module with micro code of VU1's, are put off a
  frame at a time while it has, and after 30 frames done all the same,
  waiting for it (`QuietTurn`). On a computer that keeps the game's pace the
  thread is done at every frame's end, and nothing waits; on one that is
  behind it never is, and a taking then costs a frame ("Measured"). The EE's
  and the IOP's code and VU0's micro code are the CPU thread's, and wait for
  nothing.
- **The module version stays 9:** what a module and the runtime share is as
  it was. A module compiled beside the game is one more module of the same
  making; a game's folder has nothing to compile when it is given these
  programs.

**When** (`host/beside_plan.h`, with unit tests): where over half a second
(30 frames) an interpreter carried out 1% or more of the EE's cycles or of
the vector units' blocks, or 5% of the IOP's blocks, and still does a second
and a half later; never two at once, the next no sooner than five seconds
after the last; after three that failed in a row, no more in that session,
and none once the modules loaded so in a session come to 1 GB. Less than
that is left to the compile after the session: Jak 3 met some new code in 76
to 99% of every five seconds of the maintainer's sessions and kept the
console's pace. Where the runtime then has nothing new to give (what is
interpreted is code a compile does not help), it is asked again twice as
long after each time in a row, up to 80 s.

**Where:** on the slower cores, where the processor has four or more of them
and three faster ones (the development computer: its eight efficiency
cores); where the cores are alike, on the last third of them, at least one,
where that leaves the game three; otherwise not at all. Two fast cores and
slower ones: not at all, for now: such processors are in laptops, where a
compile's heat may slow the fast cores, and there was none to measure on.
The compile and all it starts run at idle priority, kept to those
processors.

**What a session leaves** compiles to what it did before: its record holds
the same words, plans and blocks (Killzone's and Ratchet & Clank 2's: the
same files byte for byte; Gran Turismo 3's: 18 block starts fewer, of blocks
that first ran when their code was already in use compiled, which the
recompiler finds from the others), and the compile after it generates the
same C++ in every file. The modules compiled beside the game are in
`work\more-<time>-<n>`, what they were made from deleted once each is
linked; they are in use until the game ends, and deleted at the next start.

(Corrected on 2026-12-25, with ADR 0103's checks: Ratchet & Clank 2's
record is not the same file. The run that showed it so was not held to the
console's pace, and its compile of the level was not over when it ended, so
nothing compiled beside the game had run in it. Held to the console's pace,
with this step's programs as committed, the record of its session lacks
3,715 of its 22,043 block starts, as Gran Turismo 3's lacks 18, and the C++
generated after it is the same in every file but for the comment over five
functions that says where each was found: the same code.)

**The menu's compile** stops one that runs beside the game first, and
compiles all the session met. After it, the modules compiled beside the game
are out of use (`ee::ReplaceImagesInUse`), and all the session had met
counts as given. **Its offer,** "Compile new code", is there where anything
the session met is not in use compiled: what was met since the code last
compiled beside the game was taken, and what such a compile is never given
(a block start in an executable the program loads itself, code in the place
of a function), until the menu or the compile after the session compiles it.

**The notice,** where it shows while such a compile runs, says so: "It may
be slower for a moment: PS2Native is compiling it while you play. Press Esc
to compile it now."

**For checks:** `ps2n-host -compile-beside on|off` (`game.ps1
-CompileBeside`): without a window it is off unless asked for, so that a
session run again is timed as before. `ps2n-host -add-images-event <n>`
withholds compiled code and puts it in use while a program runs, which a new
kind of test, `images-added`, holds to the run with all of it from the start
at every event test, for the 81 programs the `interpreters` kind runs.
docs/development.md ("The PS2Native folder, a game's folder and the wizard")
and docs/execution-model.md ("Images added while the machine runs") have how
each part works.

## Measured

On the development computer (an i5-14600KF: six performance cores of two
threads and eight efficiency cores, on which the compile runs), on copies
(`build\measure\play102`; `notes102.md` there has every run). A scene is a
part of one of the maintainer's sessions run again from a new player's
folder, as 0.15's wizard makes it (only the opening compiled), drawn with
Vulkan at three times the PS2's resolution, VU1 on PCSX2's VU thread, held
to the console's pace as a window holds it. A late frame: one that takes
more than half a millisecond over the console's frame. "Without" is the
same runtime with nothing compiled beside the game, which is how 0.15
plays. Runs in turns; ± is the standard error of the per-round differences.

**The build.** The tree a release is made from, with this step's code and
its profile of play counted again on it (`ps2n-host` SHA-256 47EDC0B052F7):
the step changes the dispatcher's search for the function to enter, and
with 0.15's profile the four functions that run most were compiled without
their counts. The whole sessions and the computer without efficiency cores,
further down, are of the night's first build, before a reader's points and
that profile; said there.

**This computer.** Each scene without a compile, compiled beside the game,
compiled beforehand (the folder as a session's compile left it: what the
scene is like with nothing new in it), and that folder with 0.15's own
runtime; in turns, the session at every fingerprint in all 40 runs.

| | CPU thread | VU thread | GS thread | Late frames | EE cycles interpreted |
|---|---|---|---|---|---|
| **Killzone's first fight** (54 s, six rounds), without | 20.406 s | 26.820 s | 26.844 s | 3.50 of 2,699 | 0.00% |
| compiled beside | 19.336 s | 10.023 s | 10.778 s | 6.67 | 0.00% |
| compiled beforehand | 19.441 s | 9.634 s | 10.453 s | 7.50 | 0.00% |
| compiled beforehand, 0.15's runtime | 19.298 s | 9.522 s | 10.307 s | 7.33 | 0.00% |
| **Ratchet & Clank 2's first level** (115 s, four rounds), without | 79.572 s | 24.968 s | 26.502 s | 479.5 of 6,899 | 13.40% |
| compiled beside | 44.169 s | 12.120 s | 18.441 s | 13.75 | 3.42% |
| compiled beforehand | 36.546 s | 9.275 s | 17.391 s | 18.75 | 0.00% |
| compiled beforehand, 0.15's runtime | 36.660 s | 9.349 s | 17.428 s | 17.5 | 0.00% |

- **Beside against without.** Ratchet & Clank 2: late frames −465.75 ± 5.75,
  the CPU thread −44.49% ± 0.10. Killzone, whose new code is micro code and
  which keeps its pace either way: the CPU thread −5.24% ± 0.22, the VU
  thread −62.63% ± 0.11, the GS thread −59.85% ± 0.27; late frames +3.17 ±
  2.17.
- **Beside against beforehand:** no more late frames than a folder that had
  it all compiled (Killzone −0.83 ± 2.52, Ratchet & Clank 2 −5.00 ± 2.08).
  Killzone's scene has more late frames with its micro code compiled than
  interpreted (7.50 where 3.50, with 0.15's runtime 7.33): that, and not the
  compile, is what "+3.17" above is.
- **How long code stays interpreted:** Killzone's, all of each compile in
  use 1.4 s after it was taken; Ratchet & Clank 2's micro code and IOP code
  2.2 s, the level's own EE code 29.4 s, which is why its CPU thread took
  20.86% more than with the level compiled beforehand.
- **This runtime against 0.15's where nothing is new:** the CPU thread
  +0.74% ± 0.72 in Killzone (five rounds within 0.4% and one, a run with 15
  late frames, 4.3% over) and −0.29% ± 0.73 in Ratchet & Clank 2; late
  frames 7.50 where 7.33, and 18.75 where 17.5. Nothing that ten rounds in
  two games can show.

**Whole sessions,** once each way (the night's build, before the reader's
points and the profile counted again):

| | Late frames | CPU thread | VU thread | GS thread | EE cycles interpreted | Stretches of 300 frames with 1% or more interpreted |
|---|---|---|---|---|---|---|
| Ratchet & Clank 2's recorded session (66.4 minutes, four levels), without | 8,057 | 2,272 s | 677 s | 750 s | 42.58% | 716 of 795 |
| with | 944 | 1,211 s | 246 s | 486 s | 1.41% | 50 of 795 |
| Jak 3's first session (13.9 minutes), without | 173 | 331.8 s | 137.0 s | 224.7 s | 3.91% | 117 of 166 |
| with | 187 | 311.2 s | 134.2 s | 224.8 s | 0.14% | 8 of 166 |

Ratchet & Clank 2's session compiled 19 times (34 modules); the first module
of each was in use 2.1 s after its code was taken on average, all of it 10.6
s. Each of the four levels' own code ran interpreted for 27 to 30 s (77 to
80% of the EE's cycles three times), until its module was there: in those
four stretches together, 11 late frames of 6,796 (51 without). Of its 944
late frames, 271 are in the first 24,000 frames, the start and the menus,
as without (270). Jak 3's compiled 8 times (16 modules), 1.3 s to the first
module and 6.0 s to all of it; its 187 against 173 are one run each (two
runs of a third of that session differ by 11 without anything compiled).
Jak 3's first session from frame 9,600 to 27,300, two rounds: 64.0 late
frames with, 62.5 without (+1.5 ± 11.5); the CPU thread 3.1% less.

**What taking code and putting it in use cost the game.** Both are done on
the game's own thread, between two frames. In the ten runs of the table
above, 78 of them: a taking 0.05 to 0.87 ms, a module put in use 0.04 to
0.58 ms; no late frame at or right after any; none put off, PCSX2's VU
thread being done at the frame's end every time. In an hour of Jak 3
(below), 30 more: 5.7 ms of takings and 3.0 ms of puttings in use in the
whole hour, and no late frame at any. The largest taking met, Jak and
Daxter's 1,558 pieces of the EE's code, 1,452 plans and 2,309 IOP shapes at
once: 3.2 ms, with the computer busy.

**The compile's load alone,** which is what "making sure it doesn't affect
gameplay" asks about: 0.15's runtime, the game's modules never replaced so
that nothing gets faster, and compiles of what the session's records add
one after the other for the whole scene, where a game compiles for 1 to 30
s. Three rounds in turns.

| | Late frames | CPU thread | VU thread | GS thread |
|---|---|---|---|---|
| Killzone's first fight, no compile | 5.0 | 20.45 s | 27.12 s | 27.16 s |
| a compile all along, on the eight efficiency cores | 0.3 | +2.65% ± 0.31 | +0.97% ± 0.35 | +3.04% ± 0.57 |
| on four of them | 0.0 | +1.26% ± 0.47 | +0.64% ± 0.65 | +2.63% ± 0.26 |
| Ratchet & Clank 2's first level, all of it interpreted, no compile | 269.3 | 77.20 s | 25.00 s | 26.55 s |
| on the eight efficiency cores | 410.7 | +4.66% ± 0.23 | +3.61% ± 0.25 | +6.23% ± 0.27 |
| on four of them | 319.3 | +2.91% ± 0.06 | +3.22% ± 0.74 | +5.30% ± 0.68 |
| on every processor, at idle priority (Killzone, the night) | 45.8 where 1.0 | +25.0% | +30.5% | +30.5% |

- **A compile beside the game costs the game's threads 1 to 6% of processor
  time while it runs,** for the same work. Idle priority alone does not keep
  it out of the game's way; the processors it is kept to do.
- **Where the game keeps its pace that is no late frame.** Where it is at
  its limit, a level interpreted whole for two minutes, it is: 411 where
  269, their time over the frame the same (509 ms where 521), on half the
  cores 319.
- **As the step works, that level's compile is over 29 s after it began and
  the scene has 13.75 late frames in all.** On half the cores the load is
  smaller (the CPU thread's +2.91% where +4.66%, 50 late frames added where
  141) and the level stays interpreted for longer, up to twice as long (not
  timed), which costs more frames than the load does. So every efficiency
  core, for the maintainer to decide otherwise.

**Other computers,** by keeping everything of a run to some of this one's
processors.

| | Scene took | Late frames | CPU thread | VU thread |
|---|---|---|---|---|
| **The efficiency cores alone** (eight slower cores, the compile on two; two rounds). Killzone's first fight (54 s), without | 93.3 s | 2,061 of 2,699 | 32.0 s | 55.8 s |
| compiled beside | 55.5 s | 763.5 | 35.0 s | 20.2 s |
| compiled beforehand | 56.5 s | 1,019.5 | 35.5 s | 19.1 s |
| Ratchet & Clank 2's first level (115 s), without | 183.0 s | 5,856 of 6,899 | 139.9 s | 54.5 s |
| compiled beside | 136.3 s | 4,164 | 118.6 s | 25.6 s |
| compiled beforehand | 117.1 s | 1,838 | 61.9 s | 21.0 s |

- **Killzone there:** compiled beside the game it does what those cores do
  with all of it compiled beforehand, 6 s after the code is met.
- **Ratchet & Clank 2 there:** a quarter less time than without, and far
  from compiled beforehand: the level's own EE code was not compiled when
  the run ended, more than two minutes after it was taken, on two slow cores
  beside a game that is behind and wants them too.
- **And one taking cost a frame there:** 48 and 59 ms, all but one of them
  waiting for PCSX2's VU thread, which on a computer that is behind is never
  done at a frame's end (the turn of 30 frames passed first). One frame, in a
  run with 4,164 late ones. What would take it away is that thread giving
  its plans and taking its code itself, between two of its own jobs: a
  change to the vector units' provider where it runs most, not made here.
- **The performance cores alone** (six cores of two threads, the compile on
  four of the twelve processors; two rounds, the night's build): Killzone as
  on the whole computer; Ratchet & Clank 2's first level 9.5 late frames
  where 376.5, the level's own code in use 38 s after it was taken.

**A session of hours.** The first hour (217,200 frames) of the session of
158 minutes the maintainer played of Jak 3 on 2026-12-09, from a new
player's folder, where theirs had the first session's code compiled. Ten
compiles, twenty modules (30.5 MB; 3,510 pieces of the EE's code, 615 plans,
2,134 IOP blocks), three of them in the first minute, the micro code of
each in use 1 to 3 s after it was taken and the EE's code 5 to 14 s. 700
late frames of 215,999, no more in the last ten minutes than in the first
(by ten minutes 126, 83, 125, 156, 100 and 110), and no stretch of 300
frames under 98% of the console's pace. 0.18% of the EE's cycles
interpreted, and 18 of 720 stretches with 1% or more of anything
interpreted; in their own play of those frames, with 0.11: 5.69%, and 266
of 720.

**Linux, inside WSL 2 (Ubuntu 22.04).** Jak and Daxter's session of 8,357
frames as a first session, from a folder the Linux wizard made from the
disc alone, as fast as the machine goes on half the processors, the compile
on two of them: 81.1 s where 83.3 s without. The IOP's code and a little
micro code were in use 12.6 s after 1,253 pieces of the EE's code, 32 plans
and 7,818 IOP blocks were taken, the EE's code 65.5 s after. No speed is
claimed there: Linux's own profile of play was not counted again on this
code.

## The interpreters

"Maybe we would also need to improve the interpreter performance?" What was
measured for it:

- **How long code stays interpreted.** The micro code and the IOP's code a
  second or two; the EE's as long as its compile takes, which is as long as
  the code is (about 5,100 PS2 instructions a second on this computer's
  eight efficiency cores, the compiler's own front half, the same at every
  optimization level tried): Killzone and Jak 3 seconds, a level of Ratchet
  & Clank 2 half a minute.
- **What play is like meanwhile, here.** This computer keeps the console's
  pace while it interprets a level: in Ratchet & Clank 2's recorded session
  the four levels' own code ran interpreted for 27 to 30 s each, with 11
  late frames in those 6,796 frames. Its CPU thread is then at 51 to 74% of
  a core, where 27 to 37% once the level is compiled; over the first
  level's 115 s it works 79.6 s where 36.5 s compiled, 2.2 times as long.
- **And on a slower computer** (the efficiency cores alone): behind for as
  long as the code is interpreted, and its compile takes longer there too.
  Ratchet & Clank 2's first level took 183 s interpreted where 117 s
  compiled, and its code was not compiled in two minutes.
- **Where the time goes** (the host's profile of the CPU thread over
  Ratchet & Clank 2's first level, interpreted): 86% in PS2Native's
  interpreters, about two thirds of that the EE's and a quarter VU0's. No
  one place has it: the dispatch 9%, a block's run 8%, VU0's two 6% and 5%,
  then the steps one by one, none over 3.5%. The interpreters were made
  over for 0.9 (ADR 0080), each step a function of its own; what is left is
  spread thin, and the step beyond it is a compiler in the game's process,
  which ADR 0003 rules out.
- **What would help instead: the hottest code first.** Of the level's own
  EE time, compiled, half is in 14 of its 2,171 functions (5.3% of its
  instructions), four fifths in 146 (19.9%), nine tenths in 300 (31.7%)
  (the host's sampled profile of the level compiled with line tables). A
  compile's time is its instructions': the fifth of the code that is four
  fifths of the time would be in use after about 6 s where the whole takes
  30, and on the slower computer above after half a minute where the whole
  took more than two. It needs the interpreter to count what it carries out
  by block and the recompiler to make a module of some functions of a piece
  of code. Not built: put to the maintainer as the step after this one, and
  begun at their word ("What was put to the maintainer, and their answers").

## Checked

Every check ran on the build of 10:46 (`ps2n-host` SHA-256 315D8285EF68),
the last change to what a game runs. The build that was timed (11:42,
47EDC0B052F7) differs from it by one number, the turn of 30 frames where
120; on it, again, once the timings were over: every test of the four
trees, the menu's compile, the compile that fails, Killzone's and Jak 3's
gates, the window, and on Linux the folder made anew, its gate and the game
ended from outside.

**The same run, compiled beside or not.** Each session below was run twice
with VU1 on the CPU thread and a fingerprint of the machine at every event
test, compiling beside the game and not (the "gate"): one run, each pair.

| Session | Event tests | Fingerprint of the run | Compiled beside it |
|---|---|---|---|
| Killzone's first fight (to frame 9,300) | 91,565,734 | `5F90D1A482F2F254` | 5 times, 6 modules |
| Ratchet & Clank 2's first level (to 33,000) | 572,124,233 | `D3E991AB022AC474` | 5 times, 9 modules |
| Jak 3's first session (to 27,300) | 75,664,926 | `2EFBEDCB517A9404` | 3 times, 7 modules |
| Gran Turismo 3's first session, its folder from the disc alone (8,678) | 92,133,317 | `1F9CFD343CC7C5DA` | 7 times, 14 modules |
| Agent Under Fire's, likewise (9,000) | 57,081,564 | `3D75AF0B421084FD` | 6 times, 6 modules |
| Jak and Daxter's, likewise (8,357), on Windows | 81,219,031 | `BCE16FF4F78F232A` | 3 times, 6 modules |
| The same on Linux, inside WSL 2 | 81,219,031 | `BCE16FF4F78F232A` | 3 times, 6 modules |

The pictures along the way, the sound's fingerprint along the way and the
last picture are the same in each pair. Every one of these numbers is what
the night's first build gave, before any of what follows was found.

**With the menu's compile.** Killzone's again with "Compile new code" at
frames 5,350, 6,650 and 7,300 (`-compile-at`), twice while a compile beside
the game was under way, which was stopped and given back: 91,565,734 event
tests, `5F90D1A482F2F254`, the same run.

**A compile that fails.** Killzone's again with the folder's compiler taken
away as the run starts and given back once the first compile has failed
(`fail102.ps1`): "not compiled beside the game: ... clang-cl.exe could not
be started", its code given back, and a minute later taken again with what
was met since and compiled: 482 plans, 241 IOP blocks and 2 pieces of the
EE's code in all, as many as where nothing fails. The same run.

**What a session leaves.** On copies of a folder, the session run compiling
beside the game and not, its record put into its folder, the folder's
compile after a session, the session again (`life102.ps1`). Killzone, on
this build: the record the same byte for byte, the C++ generated after it
the same in all 121 files, the session again taking nothing, what the first
left in `work` gone after that start. Ratchet & Clank 2's first level and
Gran Turismo 3's first session at the console's pace, on the night's build:
the same but for Gran Turismo 3's 18 block starts (above), 141 and 137
files. (Corrected on 2026-12-25: Ratchet & Clank 2's run was not held to
the console's pace, and nothing compiled beside the game had run in it;
"The design" has what its record lacks where it is, and ADR 0103's
"Checked" the check.)

**As a player gets it.** Gran Turismo 3's folder made from the disc alone,
started as its launcher starts it, in a window on the measurement's hidden
desktop, nothing pressed, 4,500 frames (`folder102.ps1`; the build timed,
nothing else running). The first session: code taken at frames 151 and 841
(0.09 and 0.58 ms) without being asked, its four modules in use 3 to 18 s
later; the notice shown once, at frame 300, in the boot; 59.24 frames a
second over the session where the console shows 60.00. Its compile after
the session, 16 s. The second session: no code interpreted, nothing taken,
no notice, 59.23 frames a second. What the first left in `work` (two
folders, four modules, 10.9 MB) was gone after that start.

**The menu's offer, photographed** (the same folder through `game.ps1
-Play`, Direct3D 12 so that the window photographs): in a first session
while a compile beside the game is under way, "Compile new code" is among
the menu's items; in a session where nothing is new it is not; late in a
first session, with all that was compiled beside the game in use, it is
there again, for three IOP blocks met since that are under what such a
compile begins for: what it leaves is the menu's, as with 0.15.

**Read by another.** The change was given to a reviewer with what it is for
and not what the session thought of it. It found no crash, no data race, no
pointer left hanging and no module lost or used twice on the main paths,
and ten things, each corrected or answered (docs/app-log.md has them): of
them, code taken for a compile that fails was never given again; the menu's
offer went away while code only it compiles was still interpreted; and the
`images-added` test could not tell an addition that works from one that does
nothing.

**The tests.** A new kind, `images-added`, for the 81 programs the
`interpreters` kind runs: the program run compiled, then again with the
compiled code it runs outside its executable, its micro code's and its IOP
code's withheld and put in use while it runs, held to the first run at
every event test, and required by the host's report to have run the IOP's
blocks interpreted before and compiled after (on Windows, all 81; the Linux
trees have next to none of this BIOS's IOP code compiled, say so, and hold
the two runs to each other). Every test passes, none skipped, none
disabled:

| Tree | Tests |
|---|---|
| Windows, development | 1,883 (1,802 and the 81 new) |
| Windows, a release's | 1,965 (1,884 and the 81 new) |
| Linux inside WSL 2, development | 1,883 (1,802 and the 81 new) |
| Linux inside WSL 2, a release's | 1,964 (1,883 and the 81 new) |

and the 36 unit tests of the host among the tools' four suites.

**Linux, inside WSL 2 (Ubuntu 22.04).** A PS2Native folder made from the
tree, whose wizard made Jak and Daxter from the disc alone; its session as
a first session, on half the processors, where the compile is given two:
the same run with and without (above). And the game ended from outside
while a compile ran beside it, as when it crashes: three seconds later no
process of that compile was left (on Windows the game's job object ends
them).

## The session's choices, for the maintainer to decide otherwise

- **When a compile begins:** 1% of the EE's cycles or of the vector units'
  blocks, or 5% of the IOP's, interpreted over half a second, and still a
  second and a half later; one at a time, five seconds apart; three failures
  in a row, 1 GB of modules, or an hour for one compile, and no more.
- **On which processors:** the slower cores where there are four or more and
  three faster ones; else the last third of cores that are alike, where that
  leaves the game three; else none. Two fast cores and slower ones, as many
  laptops have: none, until one can be measured.
- **Every efficiency core, and not fewer,** though while a compile runs the
  game's threads take 1 to 6% more processor time for the same work, less
  on half the cores ("Measured"): it is a late frame only where the
  game is at its limit, and code stays interpreted for as long as its
  compile takes, which costs the game more.
- **On by default in a window; no switch in the menu.** Two lines in a
  folder's `settings.txt`, `-compile-beside` and `off`, switch it off.
- **Two modules a compile:** the micro code and the IOP's first, the EE's
  after. Not the hottest functions first ("The interpreters").
- **A turn of 30 frames for PCSX2's VU thread,** and then waited for: on a
  computer that is behind, a frame of 60 to 75 ms once for each taking,
  where that thread giving its plans itself would cost none.
- **The notice's words while a compile runs,** and that it still shows only
  where the game is behind (ADR 0084).
- **What it does not compile** is left to the menu and to the compile after
  the session: less than those thresholds; a block start in an executable
  the program loads itself; code in the place of a function.
- **The profile of play counted again for the trial** into a file of its
  own, the tree a release is made from built with it: a release counts its
  own. Linux's was not counted again.
- **Not tried:** the compile's disk reads and writes at a lower priority
  too (Windows' background mode for a process, Linux's idle class for I/O):
  the game's disc image was in the system's memory in every run here, so
  nothing measured says whether a compile's disk work can delay a game that
  streams from a slow disk; and a compile of what is compiled beside the
  game with the folder's counts of play (it is compiled again after the
  session, with them).
- **No work on the interpreters** ("The interpreters"): said in the report,
  with its reasons, and not among its numbered questions.

## What was put to the maintainer, and their answers

The report of 2026-12-24 ended with "Decisions for you":

> 1. Is this "not affecting gameplay" as you meant it? I recommend yes.
> 2. Keep it, commit it to `main` and push it to GitHub, which also updates
>    the website's test counts? I recommend yes. Otherwise I would park it on
>    a local branch, as with ADR 0089, and rebuild the trees from `main`.
> 3. […]
> 4. Release it as 0.16 after the usual steps (profiles recounted on both
>    systems, timings against stock PCSX2 and against 0.15), with a
>    background-compile session added to the release check? I recommend yes.
> 5. Give your own game folders that release, as usual? I recommend yes.
> 6. As the step after the release, compile the hottest code first and
>    remove the long frame on slower computers? I recommend yes.
> 7. Leave laptop-style processors without it until one can be measured? I
>    recommend yes; if your second computer is one, I would measure there
>    first.

The maintainer's answer, the same day:

> 1. Yes
> 2. Yes
> […]
> 4. Not yet
> 5. Yes
> 6. Yes
> 7. Yes

With a release not yet, the fifth and the sixth could each be read two ways,
and the session asked ([…]):

> You answered "Not yet" to releasing 0.16 and "Yes" to your own game
> folders getting it. Should your folders get the background-compile
> programs now, straight from the commit, or only when 0.16 is released?

offering "Now, from the commit (Recommended)" ("After the commit the usual
folder update runs: your PS2Native folders on both systems are made from
that commit, and each of your eleven game folders in build\kit\games gets
its programs and is checked (a session's start replayed, memory cards byte
for byte the same). Nothing needs compiling. You could then try it in real
play before deciding on a release. The version shown stays 0.15.") and "Only
with the release"; and

> You said "Yes" to the next step (compile the hottest code first, and
> remove the long frame on slower computers), which I had proposed for after
> the release, and "Not yet" to the release. When should I start on that
> step?

offering "Start now (Recommended)" ("I begin right after the commit, in the
working tree only: built and measured on copies, and put to you before
anything is committed. A later 0.16 could then carry both steps. Long
measurements wait whenever one of your games is running.") and "After the
release". The maintainer chose "Now, from the commit (Recommended)" and
"Start now (Recommended)".

How they are read:

- **It is what they meant** (1). A compile that costs the game's threads 1
  to 6% of processor time while it runs, makes no frame late where the game
  keeps its pace and has code compiled 1 to 30 s after it is met does not
  affect gameplay as they meant it: the Decision's condition is met as the
  step stands.
- **Kept** (2): committed to `main` and pushed, which publishes the website
  with its test counts.
- **No release yet** (4): none of a release's steps is begun, and 0.16 waits
  for their word.
- **Their folders get it now** (5, and the first question after): their
  PS2Native folders on both systems and their eleven game folders are given
  this commit's programs by the usual update (docs/development.md, "The
  maintainer's game folders brought up to date"), the version still 0.15.
- **The step after it begins now** (6, and the second question after),
  before any release: the hottest code first, and PCSX2's VU thread giving
  its plans and taking its code itself, for the frame a taking costs a
  computer that is behind. In the working tree only, measured on copies, and
  put to them before anything is committed.
- **Processors with two fast cores and slower ones** (7) stay without it
  until one is measured. Whether their second computer is one was not said.
- **The interpreters:** the report said "I recommend no work there." with
  its reasons, outside the numbered questions. Nothing was answered to it:
  it stays the session's choice.

## Their folders given it (2026-12-24)

After the commit (`f6778a3`), by the usual update (`update-games`;
`build\measure\update-games-102.log`).

- **A trial first,** on copies of three of their folders (Killzone, Jak 3,
  Ratchet & Clank 2) with a PS2Native folder made from the commit: each
  "Made with another build of PS2Native 0.15. Brought up to date (PS2Native
  0.15)."; nothing to compile (Jak 3: "the 899 files are as they were"), the
  four modules linked again in 5 to 21 s; 900 frames of a session of each
  the session at 18 of 18 fingerprints; the memory cards the bytes they
  were.
- **Their eleven game folders** (`build\kit\games`), the PS2Native folder
  made again from the commit, its runtime the build that was timed (SHA-256
  47EDC0B052F7): the same in each. Nothing to compile in any (77 to 899
  files as they were), the modules linked again in 4 to 19 s; 900 frames of
  a session of each of the ten that have one, 18 of 18 fingerprints
  (Resident Evil – Code: Veronica X has none); asked again, each up to date
  and nothing changed; every memory card the bytes it was. The six that
  count once more after their next session of three minutes still do.
- **Inside WSL:** the clone at the commit and `build/PS2Native` made again
  from it; no games there. Its runtime is built with Linux's profile of
  play as 0.15 has it, which lacks the counts of what this step changes.
- **A folder whose loaded code is compiled from single blocks,** which no
  folder the step was tried on had been: Jak 3's, Jak II's and Ratchet &
  Clank 2's are so until their next session (docs/execution-model.md, "What
  was captured as single blocks is captured again"). Checked the same
  evening on the copies of Jak 3's and Ratchet & Clank 2's
  (`legacy102.ps1`): every block of loaded code that begins on an odd page
  of 4 KB taken out of the folder's capture (Jak 3: 201,497 of 367,419
  blocks; Ratchet & Clank 2: 25,611 of 50,814) and the folder compiled so,
  as if it had never met that code, so that a session meets new code in the
  middle of code held as single blocks; then the gate, compiling beside the
  game and not. Jak 3's first session to frame 27,300: the same run in
  all 94 lines, 46 pictures among them (75,664,926 event tests,
  `2EFBEDCB517A9404`), with five compiles beside the game, five modules,
  1,978 pieces of the EE's code, none failed. Ratchet & Clank 2's first
  level, to frame 33,000: the same run in all 112 lines, 55 pictures among
  them (572,124,233 event tests, `D3E991AB022AC474`), with one compile, one
  module of 14 pieces, none failed.
- **What they get:** the version shown is still 0.15. From its next start
  in a window, each game compiles what it meets beside itself; the
  PS2Native folders are made from the tree and no longer hold a release's
  downloaded files.
