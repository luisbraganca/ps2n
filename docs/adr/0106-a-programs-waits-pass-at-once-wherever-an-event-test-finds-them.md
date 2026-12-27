# ADR 0106: A program's waits pass at once wherever an event test finds them

- Date: 2026-12-26
- Status: accepted. Worked on at the maintainer's word (their seventh answer to
  ADR 0105); built, measured and checked on copies; kept and committed at their
  word on 2026-12-27, their folders to be given it with the next release, 0.16,
  which is what they had come next ("What was put to the maintainer, and their
  answers"). How it is done is the session's choice, listed near the end for the
  maintainer to decide otherwise.

## Context

ADR 0105 ran 31 games PS2Native had never met, and ended with the question what
comes next. One of the three steps it offered was:

> (c) Speed up the floating-point mode Max Payne 2 uses.

The reason given was one number: compiled for how they are played, seven of the
eight slowest games took stock PCSX2's time or less, and Max Payne 2 1.13 times
it; PCSX2's database puts that game in the most exact mode of the EE's FPU,
Full; so the mode was named as the cause. Nothing had been profiled, and the
report did not say so.

## Decision

The maintainer's answer, on 2026-12-26:

> 7. c

How it is read: make what keeps Max Payne 2 slower than stock PCSX2 faster, as
a step of its own, measured first. That the mode Full is the cause was the
session's claim and not theirs; when the measurement showed another, the step
went after that one, and they are told so.

## What was found

### The mode Full is not what makes Max Payne 2 slow

Profiles of play with the lines of the compiled code, of two games in that
mode, each from where a session played by a script comes to its play:

| | the FPU's arithmetic | what took most |
|---|---|---|
| Max Payne 2 | 2.8% of the CPU thread | **one loop that only waits, 26.6%** (55.5% in the menu) |
| Need for Speed – Carbon, a race | 4.8% of the CPU thread's work | waiting for the GS thread |

Had the FPU's arithmetic cost nothing at all, Max Payne 2 would still have been
slower than stock PCSX2.

### Loops a program only waits in

A program with nothing to do until the next interrupt goes round in a loop,
looking at a word the interrupt's handler writes. PCSX2 lets time pass at once
there only where the loop is one block of a certain form (its "idle loops",
rule 5 in docs/execution-model.md). PS2Native does the same, and since ADR 0075
lets it pass, exactly, in straight loops its generator recognises too. Max
Payne 2's is neither: each time round it calls a function through a pointer. So
it ran, billions of times.

The same was then looked for in all the games of ADR 0105. The EE's cycles that
go by in such loops, of all the cycles of a first session's 9,000 frames:

| Session, 9,000 frames | Passed at once before | Now |
|---|---|---|
| Pro Evolution Soccer 2014 | 0% | 82% |
| Max Payne 2, its menu | 0% | 81% |
| FIFA Street 2 | 0% | 78% |
| Black | 1% | 74% |
| Extermination | 0% | 71% |
| Silent Hill – Shattered Memories | 0% | 65% |
| Tony Hawk's Underground 2 | 0% | 63% |
| FIFA 14 | 0% | 60% |
| Need for Speed – Underground | 2% | 58% |
| Need for Speed – Most Wanted | 0% | 56% |
| Need for Speed – Underground 2 | 0% | 52% |
| Tony Hawk's Pro Skater 4 | 0% | 52% |
| Max Payne 2, its play | 0% | 51% |
| Manhunt 2 | 1% | 40% |
| Need for Speed – Carbon, its menu | 0% | 32% |
| Need for Speed – Carbon, a race | 0% | 19% |
| Manhunt | 69% | 75% |
| Destruction Derby Arenas | 0% | 6% |
| Forbidden Siren | 49% | 52% |
| Silent Hill – Origins | 0% | 3% |

Before is what compiled code let pass by itself (ADR 0075); PCSX2's idle loops
are in neither column. In the other 15 of the 35 sessions, each of a game of
its own, it is less than 1% more. The 33 games are ADR 0105's 31 and the two
that came zipped; two of them have a second session, made of play. These are
the runs of the check at every event test, which never rest and have VU1 on the
EE's thread. As the games are played it is up to five points less; and in both
Tony Hawk games, whose waits for PCSX2's VU thread are left alone, it is 32%
and 25%.

The maintainer's own games wait little that way, as they are played: SSX Tricky
for 7.7% of its EE cycles, Agent Under Fire 2.7%, Jak II 1.2%, Jak and Daxter
0.6%, Jak 3 0.4%, Primal 0.2%, and Killzone, Ratchet & Clank 2, Gran Turismo 3
and Silent Hill 2 next to nothing, over the first 9,000 frames of a session of
each, or all of a shorter one.

## What was changed

**At the end of an event test the runtime looks one time round ahead**
(`PassWait()` in `runtime/ee_provider.cpp`; docs/execution-model.md, "Waits an
event test lets pass"). It carries one time round out from where the program is
about to go on, with the interpreter's own functions, and keeps nothing of it.
Where that comes back to where it began with every register as it was, having
stored only what memory held and read only what nothing but an event changes,
every time round after it does the same, since nothing but the EE runs between
two event tests (VU1 does, where it has a thread of its own: below). All those
that end short of the next event pass at once: the cycle count goes on, and
nothing else changes.

The run is the same run: every event test at the same block, the same cycle, on
the same registers and memory. How time is counted is not changed (ADR 0015):
each time round counts what it counted.

- **It needs nothing of a game's compiled code.** It works in code any earlier
  version compiled, in code not compiled yet and in the BIOS's. No folder has
  anything to compile for it, and the module version stays 9.
- **More registers of the machine may be read in a wait**
  (`readChangesNothing()`): beside the GS's own, the DMA controller's, the
  GIF's and the VIFs' (but for the VIFs' rows and columns, and the GIF's status
  under the game fix that has a read of it change it) and the words the EE and
  the IOP leave each other. ADR 0075's loops may read them too.
- **A wait for what PCSX2's VU thread has to tell is left alone.** As games are
  played VU1 has a thread of its own, and a SIGNAL, FINISH or LABEL in a packet
  for the GS reaches the program when that thread gets there, in the computer's
  time. Let pass at once, a wait for one costs the console a frame after
  another and the computer nothing. The version that had passed every test and
  every comparison did so, and both Tony Hawk games of ADR 0105 lost pictures
  by it: with six games running at a time Pro Skater 4 started 4.2 million of
  VU1's programs in 9,000 frames where 6.2 million without the look ahead,
  Underground 2 2.2 where 3.2; with one at a time little of it shows on this
  computer. Now, in a program that thread has told anything in the last five
  seconds of the console's time, a wait is run as it always was for as long as
  the thread has work (`HeldBack()`). The rule as first written looked at
  PCSX2's own mark of such news before each event test, and passed every test
  there was; a second reader found that the EE's thread sleeps within an event
  test, at the end of a frame, and that the rule missed all it is told there.
  Held to the console's pace, forty waits for a FINISH took 52 frames by it,
  where 17 without the look ahead. Now PS2Native's VU1 notes what it tells
  after each of its packets (`ps2n::vu::TakeTold()`), and the mark is looked at
  as well.
- **The waits compiled code lets pass by itself ask the same, which they never
  did.** The same reader's finding. A program that waits for a FINISH in a
  plain loop has had that wait let pass at once, whatever the VU thread was at:
  where the loop reads the GS's status, in every release from 0.7 on (ADR
  0075); where it is one block and waits for a word in memory, which the
  interrupt's handler writes, since VU1 has a thread of its own (0.3, ADR
  0051), by the code, which was read and not run for this. In the test program
  sixteen waits on the status took 15 frames at the console's pace where 5 are
  right. No game tried is known to have lost a picture by it: of 43 one has
  such loops and packets that tell it something, Agent Under Fire, and it
  starts as many of VU1's programs with this step as with 0.7, and with 0.6,
  which had no such rule. The runtime's side of those loops was corrected, so a
  game's compiled code stays as it is.
- **No wait is let pass where a network adapter or a hard disk is switched
  on.** They have threads of their own too, and end their work in the
  computer's time. Both are off in a folder as it is made; the settings have a
  page for them.
- **A wait is looked at once, and then known again** (`KnownWait`). To carry a
  time round out takes several times what compiled code takes for it, and the
  next event is some 2,500 of the EE's cycles away: a wait of many instructions
  a time round took longer to look at than to run. The version that looked each
  time had passed every check there was when twenty sessions were timed with
  it: eleven took 1 to 53% less time, and nine took more, FIFA Street 2 14%.
  Now what a look found is kept with its place: the registers, the words of
  memory and the registers of the machine the time round goes by, and the
  number of the record of the blocks. Where all of it is as it was, it is the
  same wait, and the times round short of the next event pass without a look.
  That takes 20 to 50 nanoseconds, where a look takes 340 to 2,500 and the wait
  itself 20 to 1,400.
- **It is made to cost less than it saves, in every game.** The first version
  cost Finding Nemo, which has no such waits and 9,600 event tests a frame,
  3.75% ± 0.39 of its time. Now each wait let pass pays for the 32 event tests
  after it to be looked up; where nothing is left that rests, twice as long
  each time it wakes and finds nothing, up to some frames. A place is looked at
  only where the program comes back to it with the same registers, less and
  less often where that found nothing, and not where the next event is too near
  for it to be worth anything.
- `ps2n-host -look-ahead on|off|places` switches it, for checks and timings.

## What was tried and not kept

- **More forms of loop recognised when a game is compiled.** A prototype of
  `ps2n-recomp` took Max Payne 2's loop. Set aside before it was timed: every
  form is a rule of its own, a callback through a register cannot be followed
  at all, and every game would have to be compiled again.
- **Every wait left alone while the VU thread has work,** in every game. The
  simpler rule, tried in all 35 sessions beside the one kept. It would have
  taken nearly all of the step from the Need for Speed games (of Most Wanted's
  EE cycles 6% let pass where 54%, of Underground 2's 11% where 48%, of
  Carbon's 3% where 24%), for nothing: in 33 of the 35 the packets tell the
  program nothing.
- **The mode Full made cheaper,** the step as it was named. The one thing
  tried: compiled code keeps the flags only that mode has (FCR31's overflow and
  underflow, the accumulator's) in local variables and puts them into the core
  once, where a block ends. Four rounds in turns: Max Payne 2's play 0.88% ±
  0.93 less time, Carbon's race 0.56% ± 0.62 less. That cannot be told from
  nothing, and every game in that mode would have had to be compiled again for
  it.

## Checked

- **The tests.** `tests/programs/lookahead.s`: thirty-four waits, each held to
  be let pass at its place, and fifteen loops that look like one and are none,
  held not to be, compiled and interpreted (`programs/look-ahead`). Twenty-one
  of the waits are for one known again: a count, a wait and a count again by
  one of the things it goes by, and the like. In every comparison of two runs
  the run that is checked now looks ahead at every event test, and looks at
  each wait it knows again all the same, so that every test program and every
  program of ps2autotests holds it to stock PCSX2 and to the interpreter. With
  the look ahead switched off both tests of the places fail, for the places it
  did not name. `tests/programs/vufinish.s`: waits for a packet's FINISH, by a
  function, in a loop of one block and in one with a count, each held to be
  left alone while the VU thread works, and next to all of its packets to be
  noted, as fast as it goes and at the console's pace. And with a hard disk
  switched on two programs of waits held to have none let pass. Every test of
  the four trees passes and none is skipped: 1,975 in the development trees on
  both systems, 2,059 on Windows and 2,058 inside WSL in the trees a release is
  made from.
- **Do they catch a wrong look ahead?** The rule was made wrong in forty-nine
  places, one at a time, twenty-eight of them in how a wait is known again. The
  first tries showed ten of them going by, and one more try with the final
  program four that had been caught before; loops were added, or the test
  programs made otherwise, until the tests told them. With them forty-seven of
  the forty-nine fail tests. Two cannot be told by any run (a store to a page
  protected for its code, and a load whose block is about to be formed again):
  what they would let by only changes the runtime's record of blocks, and
  changes it a time round later. The rules against them stay.
- **The games.** Every first session of the 33 games and two sessions made of
  play, 9,000 frames each, run by the runtime as committed before this step and
  by the new one looking ahead at every event test, VU1 on the CPU thread so
  that runs repeat: the registers folded at every event test, the last picture,
  the sound at the end and the EE's cycles are the same in all 35. So are four
  of the maintainer's games no timing uses (Jak II, Primal, Silent Hill 2, SSX
  Tricky): a session of theirs each, or its first 20,000 frames, read where it
  is and run on copies of their folders.
- **A wait known again is one.** In the 35 sessions, as games are played, each
  wait known again was looked at as well: 176 million of them, and each look
  found the wait it was taken for, in the same time.
- **The compile beside the game** (ADR 0102 to 0104). Every one of the 33 games
  again, on a copy of a folder made without the opening, so that all the game
  loads is new to it, held to the console's pace: 142 modules put in use while
  they ran, and in all 33 the pictures at 15 frames, the sound's state at 15,
  the EE's cycles and what the session's 180 fingerprints of the registers say
  are the stock run's. (The first try had one picture of one game otherwise,
  The Matrix – Path of Neo's at frame 7,800. Stock PCSX2 does not give that
  game's pictures the same twice there itself: three runs of it differ from
  each other in 64 and 66 of 839 pictures, by its software renderer's several
  threads, as Shattered Memories' do. With one thread for the renderer two runs
  of stock PCSX2, two with the look ahead and two without give the same 839,
  and the game was compared so.)
- **With PCSX2's VU thread on,** as games are played, where a run need not
  repeat and no comparison of two runs is made. It is what found the fault
  above, which nothing else could show: every comparison has VU1 on the EE's
  thread. Every session of the 33 games, the two made of play and one each of
  ten of the maintainer's was run so both ways, up to 9,000 frames of it: in 41
  of the 45 the same EE cycles, event tests, runs of VU0 and VU1, IOP blocks,
  system calls, last picture and sound, and the same of the session's own
  fingerprints. The other four repeat under no program with that thread on:
  Hitman – Contracts, both Tony Hawk games and Agent Under Fire. The thread
  told the program something in three, those but Hitman: a run's report says so
  now.
- **Read by another** before the long runs. One defect: PCSX2's function for 16
  bytes at 1000F200 to 1000F23F returns what its stack held, which had been
  taken for a read that changes nothing. No load of 16 bytes of the machine's
  registers is let by any more. The rule for the VU thread was read by another
  three times more, on its own: the sleep at the end of a frame, compiled
  code's loops, the network adapter and the hard disk, a packet that goes on
  for long after its SIGNAL; and, of the correction, a line of memory the two
  threads would have shared at every time round of a loop held back. The wait
  known again was read once before its program was timed: none is let pass
  wrongly by it, and one could be lost for good, where a loop is left by a
  likely branch whose delay slot no wait may hold. The two tests of waits for
  the VU thread had asked only that each kind of loop was left alone once; a
  wait let pass while that thread is at work now ends a checked run as failed.

## Measured

One program with the look ahead on and off, and stock PCSX2 v2.9.198 built as
its releases are, each with PCSX2's VU thread on; the 20 sessions of 9,000
frames in which it lets more than 1% more pass, drawn with Vulkan, nothing
holding them back, two rounds in turns, alone on the computer. The games ADR
0105 compiled for how they are played are in that state (Black, FIFA 14, FIFA
Street 2, Max Payne 2's menu, Pro Evolution Soccer 2014), the others as a
folder is before its first session of three minutes.

| Session | Stock PCSX2 | Without | With | Less time | Less of the CPU thread | Against stock: before, now |
|---|---|---|---|---|---|---|
| Max Payne 2, its menu | 18.8 s | 21.1 s | 9.5 s | 55% | 56% | 1.12, 0.50 |
| Pro Evolution Soccer 2014 | 21.8 s | 22.0 s | 12.6 s | 43% | 44% | 1.01, 0.58 |
| Black | 25.6 s | 25.4 s | 16.1 s | 37% | 37% | 0.99, 0.63 |
| Silent Hill – Shattered Memories | 14.4 s | 15.2 s | 9.6 s | 37% | 35% | 1.06, 0.67 |
| Extermination | 17.9 s | 16.1 s | 12.5 s | 23% | 32% | 0.90, 0.70 |
| Max Payne 2, its play | 30.2 s | 32.7 s | 25.7 s | 21% | 24% | 1.08, 0.85 |
| Tony Hawk's Pro Skater 4 | 31.2 s | 32.7 s | 26.3 s | 19% | 20% | 1.05, 0.84 |
| Manhunt | 13.8 s | 10.3 s | 8.7 s | 16% | 10% | 0.75, 0.63 |
| Tony Hawk's Underground 2 | 29.8 s | 30.9 s | 27.1 s | 13% | 16% | 1.04, 0.91 |
| Destruction Derby Arenas | 12.4 s | 13.5 s | 11.9 s | 12% | 5% | 1.09, 0.96 |
| FIFA 14 | 14.5 s | 14.1 s | 13.3 s | 6% | 6% | 0.97, 0.92 |
| FIFA Street 2 | 26.1 s | 25.3 s | 24.0 s | 5% | 6% | 0.97, 0.92 |
| Need for Speed – Most Wanted | 33.9 s | 32.9 s | 31.8 s | 3% | 6% | 0.97, 0.94 |
| Silent Hill – Origins | 22.3 s | 29.3 s | 28.5 s | 3% | 0% | 1.31, 1.28 |
| Need for Speed – Underground 2 | 52.0 s | 48.6 s | 47.4 s | 2% | 4% | 0.93, 0.91 |
| Manhunt 2 | 43.2 s | 42.5 s | 41.6 s | 2% | 12% | 0.98, 0.96 |
| Forbidden Siren | 19.1 s | 18.3 s | 18.2 s | 1% | 1% | 0.96, 0.96 |
| Need for Speed – Underground | 39.7 s | 36.6 s | 36.5 s | 0% | 3% | 0.92, 0.92 |
| Need for Speed – Carbon, a race | 48.2 s | 44.1 s | 44.7 s | -1% | 1% | 0.92, 0.93 |
| Need for Speed – Carbon, its menu | 56.8 s | 50.7 s | 51.5 s | -1% | 2% | 0.89, 0.91 |

Ten of the twenty take 12 to 55% less time with the look ahead than without,
and six 2 to 6% less. In the other four (Forbidden Siren, Need for Speed –
Underground and both sessions of Carbon) the difference, 1% at the most either
way, is within what two runs of one program differ by. The CPU thread works
less in every one but Silent Hill – Origins, where it works as much. Against
stock PCSX2 the median of the twenty is 0.91 times its time, where it was 0.98,
and one takes longer than stock PCSX2, where eight did: Silent Hill – Origins,
1.28 times its time (1.31 without), as a folder is before its first session of
three minutes. Compiled for how it is played, as after one, it takes 1.12 times
stock PCSX2's time (1.13 without; two rounds in turns).

- **The maintainer's games are as they were.** Six of them, on copies of their
  folders, three programs in turns over three rounds: this one, the same with
  the look ahead off, and the one their folders have (ADR 0104's). Without the
  look ahead they take from 0.28% ± 0.21 less time (the whole session of
  Ratchet & Clank 2, 26 minutes a run) to 3.7% ± 2.9 more (Agent Under Fire),
  each within two standard errors of nothing; with the program their folders
  have from 0.17% ± 0.57 less (Agent Under Fire) to 1.9% ± 1.9 more (Jak and
  Daxter), and 0.34% ± 0.15 more in Ratchet & Clank 2.
- **Where there is nothing to find it costs nothing that shows.** Dog's Life,
  79,000 event tests a frame and next to no waits, takes 0.4% ± 0.5 more time
  without the look ahead; Hitman – Contracts, 50,000 a frame, 4.0% ± 1.5 more,
  which is its GS thread's (its CPU thread works 47.7 s with it and 47.9
  without); Finding Nemo, 9,600 a frame, 0.3% ± 0.4 less, over five rounds.

## The session's choices, for the maintainer to decide otherwise

- **The step went after the cause that was measured,** not after the mode it
  was named for.
- **At every event test, and not when a game is compiled:** a few nanoseconds
  each time it is awake, for waits of any form, in every game there is, with
  nothing compiled again.
- **512 instructions a time round at most,** the general registers' integer
  instructions, loads, stores and branches only. A wait that makes a system
  call, uses the FPU or VU0, or counts in memory is run as before.
- **When it looks** (32 event tests for each wait let pass, 1,024 to 65,536 of
  rest; up to 1,023 of a place's visits passed by where a look found nothing)
  was settled on Finding Nemo, which has many event tests and no waits, on
  Black, whose waits come in bursts, and on the two Tony Hawk and the Need for
  Speed games, which work and wait at the same places.
- **How much is kept of a wait** to know it again: 48 times eight bytes of
  memory, 6 registers of the machine, 128 loads and stores. Of the sessions
  here none has a wait that goes by more often enough to tell.
- **Which waits are left alone for the VU thread's work:** those of a program
  it has told anything in the last five seconds of the console's time, asked
  about again after three event tests; and those compiled code lets pass, ten
  million times in Agent Under Fire's session, asked about at every event test.
- **PCSX2's own idle loops are left as they are in PCSX2,** which lets their
  time pass whatever its VU thread is at.
- **None let pass with a network adapter or a hard disk switched on,** whatever
  the wait is for, those compiled code lets pass included: no game that uses
  one was there to look at.
- **On in every game, with no setting of its own** in the wizard or a folder:
  the run is the same with it and without, and `-look-ahead off` is there for
  checks.
- **What a wait may read was widened for compiled code's own loops too** (ADR
  0075), which ask the same function.
- **The comparison tests look ahead without a rest,** so they say more of it
  than a game's run would, and take longer for it.

## What was put to the maintainer, and their answers

What the record put to them, with the session's recommendation to each:

1. **Keep it?** Waits let pass at an event test, in every game, and the
   correction that waits for PCSX2's VU thread are left alone, which the
   releases lack. Recommended: yes.
2. **Commit it to `main` and push?** Two commits: first what they had answered
   to ADR 0105's questions already (the notice's least share, the memory cards,
   the two zipped games), then this step. Recommended: yes.
3. **Their folders** given that commit's programs now, or with the next
   release? The games in them take the time they took. Recommended: with the
   next release.
4. **What comes after?** Each measured first:
   - (a) A release, 0.16, with the steps that wait since 0.15 (ADR 0102 to
     0106).
   - (b) The I/O processor's code: Silent Hill – Origins, the one of the twenty
     sessions timed that still takes longer than stock PCSX2, compiled for how
     it is played too, never lets that processor rest, and its code is about a
     fifth of the CPU thread's work there. How much of it is waiting, and so
     how much there is to gain, is not known.
   - (c) The 15 games of ADR 0105 that stopped at a menu, a film or a question
     taken into play.

   Recommended: (a).

The report of 2026-12-27 asked it so:

> 1. Keep this step? I recommend yes.
> 2. Should your game folders get it now, or with the next release? I
>    recommend the next release, since your games run at the same speed.
> 3. What comes next? I recommend (a).
>    - (a) Release 0.16, with the five steps made since 0.15.
>    - (b) Look into the PS2's I/O processor, which takes about a fifth of the
>      main thread's work in Origins. I don't know yet how much could be
>      gained.
>    - (c) Take the 15 games that stopped at a menu, film or question further,
>      into play.
> 4. […]
> 5. Shall I commit this to `main` in two commits (your earlier answers first,
>    then this step) and push them to GitHub, which also updates the website? I
>    recommend yes.

The maintainer's answer, the same day:

> 1. Yes
> 2. Yes, with the release
> 3. a)
> 4. […]
> 5. Yes

How they are read:

- **Kept** (1): waits pass at an event test in every game, and those compiled
  code lets pass by itself ask PCSX2's VU thread first.
- **Their folders get it with the release** (2): nothing of theirs is touched
  before 0.16 is out. Then their PS2Native folders on both systems and their
  eleven game folders are given it by the usual update
  (docs/development.md, "The maintainer's game folders brought up to date").
- **0.16 is what comes next** (3), with ADR 0102 to 0106: made as every release,
  as far as a draft whose notes they read first, and published at their word.
  It has a record of its own (ADR 0107). Neither (b) nor (c) is begun; the I/O
  processor's part is in the app log's "What is left", the 15 games in ADR
  0105's.
- **Committed to `main` and pushed** (5), in two commits: what they had
  answered to ADR 0105's questions already, then this step.
