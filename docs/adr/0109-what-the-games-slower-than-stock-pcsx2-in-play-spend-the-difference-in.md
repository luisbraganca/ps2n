# ADR 0109: What the games slower than stock PCSX2 in play spend the difference in

- Date: 2026-12-31
- Status: accepted (the maintainer's ninth answer to ADR 0108). What it
  shows was put to them on 2027-01-02, and both changes are kept at their
  answers the same day (the last section): committed to `main` and pushed,
  no release for them by themselves, their folders as they are until the
  next one. How it was done is the session's choice, listed near the end for
  the maintainer to decide otherwise.

## Context

ADR 0108 took 31 games into play and timed each session once against stock
PCSX2 v2.9.198, built as its releases are, with its VU thread on. The median
session takes 0.97 times stock's time. In play twelve take less than 0.95
and eleven more than 1.02:

| Game | Its play: stock PCSX2, s | PS2Native, s | Times its time |
|---|---:|---:|---:|
| Silent Hill – Shattered Memories | 47.20 | 51.50 | 1.091 |
| God of War | 50.55 | 54.90 | 1.086 |
| Dog's Life | 156.50 | 169.73 | 1.085 |
| FIFA Street 2 | 49.24 | 52.62 | 1.069 |
| The Matrix – Path of Neo | 45.59 | 48.54 | 1.065 |
| Forbidden Siren 2 | 28.95 | 30.27 | 1.046 |
| WWE SmackDown! vs. RAW 2007 | 66.64 | 69.65 | 1.045 |
| FIFA 14 | 56.75 | 59.31 | 1.045 |
| The Suffering – Ties That Bind | 62.54 | 65.02 | 1.040 |
| Need for Speed – Most Wanted | 97.71 | 100.93 | 1.033 |
| Enter the Matrix | 33.69 | 34.77 | 1.032 |

Nobody knows what they spend it in. One thing was measured: with PCSX2's own
IOP recompiler in the place of PS2Native's IOP provider, four sessions took
0.96 to 0.98 of their time, one round each. ADR 0108 had measured that what
the I/O processor only waits in is next to nothing (1.6% of the CPU thread's
work at the most), so that processor's time is its code and how PS2Native
runs it.

With ADR 0108's results the maintainer was asked what comes next:

> 9. What next? Recommended: find where the eleven slower games lose time
>    against stock PCSX2, starting with the I/O processor's compiled code.

## Decision

The maintainer's answer, on 2026-12-31:

> 9. Agreed

How it is read:

- **Find where the eleven lose time,** in play, against stock PCSX2 as it was
  timed: which thread, and in that thread which code. The I/O processor's
  compiled code and what runs it is looked at first.
- **Measured before anything is changed.** What is found is said with its
  numbers, and each remedy with what it would give and what it would cost.
- **A remedy that is built is built on a trial tree and tried on copies.** It
  is held to the rules every step is: the run stays the stock run, sync point
  for sync point; a change to how time is counted, or to what is compared
  with stock PCSX2, goes to the maintainer before it is made (ADR 0015, ADR
  0019); a change to PCSX2's code is theirs to decide (ADR 0050).
- **Nothing is committed, pushed, released or given to their folders** until
  they have seen the results.

## What was found

### It is the CPU thread, in all eleven

ADR 0108's own timing has each run's processor time by thread. In the play of
every one of the eleven, the session's extra time and the CPU thread's extra
processor time go together (Shattered Memories 1.091 times stock's time and
1.108 times its CPU thread's; God of War 1.086 and 1.105; Dog's Life 1.085
and 1.183; Path of Neo 1.065 and 1.068; the others within a hundredth or
two). That thread carries the EE, the IOP and VU0.

PCSX2's VU thread, which has VU1, has less to do with PS2Native in 30 of the
31 games (0.52 to 0.92 of stock's processor time): VU1's compiled micro code
is not where time is lost. The GS thread's processor time is within five
hundredths of stock's in eight of the eleven (The Suffering's is 1.57 times
stock's, Enter the Matrix's 1.12, Most Wanted's 0.93), and the session's time
goes with the CPU thread's in each of them.

### In that thread, it is the EE's compiled code (folders without their counts)

Each session's play was profiled on both sides, a run at a time: stock
PCSX2's recompilers, and the compiled game on 0.16's runtime
(`ps2n-host -profile`, PCSX2's VU thread on, as the sessions were timed). The
two sides' functions are put into the same groups, in seconds of the CPU
thread's work. With link-time optimization a function holds what was put
into it, so the groups are no finer than their names: the event test holds
the interrupts' work on both sides, and is given here with the VIF's, the
GIF's and the DMA's.

| Play of | The EE's code: stock PCSX2, s | PS2Native, s | more | Entering and leaving it, and its memory: PS2Native, s more | Event tests, VIF, GIF, DMA: stock, s | PS2Native, s | The IOP, all of it: stock, s | PS2Native, s | Sound: stock, s | PS2Native, s | All its work: stock, s | PS2Native, s |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Silent Hill – Shattered Memories | 28.70 | 35.41 | 23% | 0.46 | 8.76 | 7.35 | 2.79 | 3.07 | 5.84 | 5.15 | 47.38 | 52.05 |
| God of War | 22.56 | 27.87 | 24% | 1.75 | 13.55 | 10.47 | 5.18 | 6.34 | 8.59 | 7.21 | 51.24 | 54.41 |
| Dog's Life | 58.23 | 68.68 | 18% | 9.55 | 29.01 | 31.23 | 16.09 | 15.38 | 8.62 | 7.26 | 116.11 | 134.23 |
| FIFA Street 2 | 19.14 | 21.58 | 13% | 1.40 | 18.52 | 17.53 | 5.54 | 6.24 | 5.65 | 4.89 | 50.72 | 53.10 |
| The Matrix – Path of Neo | 13.58 | 16.97 | 25% | 0.77 | 11.75 | 11.51 | 11.27 | 12.63 | 7.15 | 5.91 | 46.06 | 48.82 |
| Forbidden Siren 2 | 9.37 | 11.71 | 25% | 0.65 | 7.55 | 7.12 | 3.20 | 3.49 | 8.28 | 7.11 | 29.28 | 30.47 |
| WWE SmackDown! vs. RAW 2007 | 19.88 | 25.19 | 27% | 1.88 | 31.77 | 29.35 | 6.55 | 7.85 | 5.29 | 4.88 | 66.13 | 70.86 |
| FIFA 14 | 26.84 | 31.37 | 17% | 0.87 | 14.71 | 13.26 | 6.00 | 6.65 | 8.12 | 6.98 | 57.29 | 60.38 |
| The Suffering – Ties That Bind | 29.18 | 35.12 | 20% | 0.78 | 17.60 | 14.53 | 3.70 | 4.13 | 7.41 | 6.35 | 62.65 | 63.59 |
| Need for Speed – Most Wanted | 40.40 | 51.15 | 27% | 1.32 | 44.87 | 36.20 | 5.52 | 6.74 | 7.37 | 6.08 | 100.00 | 102.80 |
| Enter the Matrix | 11.39 | 13.87 | 22% | 0.64 | 10.02 | 9.30 | 4.84 | 5.50 | 6.24 | 5.36 | 33.78 | 35.19 |

- **Most of the core's own work takes PS2Native's runtime less time than
  stock's:** sound in all eleven; the event tests, the VIF, the GIF and the
  DMA together in ten (Dog's Life's take 2.2 s more). That is the runtime's
  profile of play and its link-time optimization.
- **The IOP, its compiled code with what runs it, takes 0.3 to 1.4 s more
  than PCSX2's IOP recompiler** (Dog's Life's 0.7 s less), 9 to 22% of that
  processor's time. It is real and it is not the most of it.
- **The EE's compiled code takes 13 to 27% more time than the code PCSX2's EE
  recompiler makes of the same instructions:** 338.9 s against 279.3 s over
  the eleven. In ten of them that is the whole of the difference, and more;
  in Dog's Life it is 10.5 s of 18.1, and entering and leaving compiled code
  9.6.

### The folders ADR 0108 timed had no counts of play

Why the compiled code was the slower was found in how the folders had been
made, not in the code.

- **A player's folder compiles the game for how it is played** when its
  first session of three minutes or more has ended (ADR 0045): its launcher
  starts `ps2n-remake`, which makes the modules to count, runs the session's
  first three minutes again with them, and compiles the game with those
  counts. From its second start on a player's folder runs that code, unless
  they put the compile off ("Later").
- **ADR 0108's folders never did.** Its part `after` ran `ps2n-remake
  --before-play`, which is what a launcher runs before a start, for what was
  put off, and which never counts (`profile_wanted` in
  `wizard/remake_main.cpp`). None of the 31 folders had counts. Its records
  call what was timed "a player's second start"; it was a step short of one.
- **ADR 0105 had done it.** Its slow games were counted so before they were
  timed (`build\measure\sweep105\counted105.ps1`: 2 to 8% less time), and
  ADR 0106 says "compiled for how they are played". The session that wrote
  ADR 0108's script left the step out and did not notice: the records of
  that step said nothing of counts either way.

The eleven counted as a player's folder is, by the folder's own
`ps2n-remake` started as the launcher starts it, and timed again in turns,
alone on the computer, one round (`build\measure\play109\counts109.ps1`,
`time109.ps1`; stock PCSX2 v2.9.198 built as its releases are, its VU thread
on, as before). Times stock's time, in play:

| Game | Stock PCSX2, s | As ADR 0108 timed it | With its counts of play | Its play begins at frame | of the frames counted |
|---|---:|---:|---:|---:|---:|
| Silent Hill – Shattered Memories | 47.23 | 1.094 | 1.045 | 26,400 | 10,800 |
| Dog's Life | 157.10 | 1.086 | 1.024 | 5,340 | 9,000 |
| God of War | 50.98 | 1.070 | 0.975 | 4,590 | 9,000 |
| The Matrix – Path of Neo | 45.84 | 1.053 | 1.016 | 16,920 | 10,800 |
| Forbidden Siren 2 | 28.78 | 1.050 | 0.977 | 8,100 | 9,000 |
| FIFA 14 | 57.47 | 1.043 | 0.930 | 5,960 | 9,000 |
| The Suffering – Ties That Bind | 62.88 | 1.039 | 0.954 | 17,400 | 10,800 |
| FIFA Street 2 | 50.43 | 1.034 | 0.942 | 4,300 | 10,800 |
| Need for Speed – Most Wanted | 98.86 | 1.030 | 0.925 | 4,800 | 10,800 |
| WWE SmackDown! vs. RAW 2007 | 67.90 | 1.028 | 0.992 | 13,250 | 10,800 |
| Enter the Matrix | 34.08 | 1.024 | 0.917 | 5,490 | 9,000 |
| The eleven, summed | 701.55 | 1.054 | 0.977 | | |

- **With their counts eight of the eleven take less time than stock PCSX2**
  (0.92 to 0.99 of it), and the eleven together 0.977 of it. The counts give
  3.5 to 10.9% of a session's play.
- **Three stay above:** Shattered Memories 1.045, Dog's Life 1.024, Path of
  Neo 1.016. Each has a cause of its own, below.
- One round: a hundredth or two either way says little of one game. The
  same sessions' uncounted side moved by 3.5 hundredths in FIFA Street 2
  from ADR 0108's round to this one (1.069 then, 1.034 now), and by 1.7 or
  less in the other ten. In all 49 runs of the round the replay was the
  session at every fingerprint.

### What is counted is a session's first three minutes, and play may begin later

The counts are of the first 9,000 frames of the session (10,800 where the
console shows 60 frames a second), from its boot. In nine of ADR 0108's 31
sessions play begins after that: the counts hold the game's films and menus
and none of its play (Black, Manhunt, Pro Evolution Soccer 2014, Shattered
Memories, The Suffering, Path of Neo, Tony Hawk's Pro Skater 4, SmackDown
vs. Raw 2007, Here Comes the Pain). In six more they hold under 2,500
frames of it. These sessions skip every film they can, so a player's first
session of a game is not likely to reach its play sooner; a later one that
loads a save may.

Counts without the play still help, the game's own code being at work in
its menus too, and counts with it help more. Five of the eleven were counted
over the whole session, as a trial (`counts109.ps1 -Whole`: the release
tree's `ps2n-remake` reads `PS2N_COUNT_SECONDS`, for measurements only), and
timed in the same turns. Times stock's time, in play:

| Game | Frames of its play among those counted | Counted as now | Counted over the whole session |
|---|---:|---:|---:|
| Silent Hill – Shattered Memories | none | 1.045 | 0.990 |
| The Matrix – Path of Neo | none | 1.016 | 0.982 |
| WWE SmackDown! vs. RAW 2007 | none | 0.992 | 0.951 |
| The Suffering – Ties That Bind | none | 0.954 | 0.944 |
| Forbidden Siren 2 | 900 | 0.977 | 0.973 |

Eight more of those fifteen sessions, counted so after their folders had
their counts, and timed against them (one round; Tony Hawk's Underground 2
and Manhunt 2, with 1,800 and 2,250 frames of play counted, were not tried):

| Game | Frames of its play among those counted | Counted as now | Counted over the whole session |
|---|---:|---:|---:|
| WWE SmackDown! Here Comes the Pain | none | 0.889 | 0.879 |
| Need for Speed – Carbon | 2,400 | 0.879 | 0.875 |
| Black | none | 0.849 | 0.825 |
| Tony Hawk's Pro Skater 4 | none | 0.810 | 0.798 |
| Max Payne 2 | 1,500 | 0.747 | 0.740 |
| God of War II | 1,010 | 0.744 | 0.745 |
| Pro Evolution Soccer 2014 | none | 0.736 | 0.683 |
| Manhunt | none | 0.736 | 0.720 |

- **Shattered Memories and Path of Neo come under stock PCSX2's time with
  it,** and SmackDown vs. Raw 2007 gains four hundredths more.
- **Of the thirteen tried, five gain 2.4 to 5.5 hundredths** (Shattered
  Memories, Pro Evolution Soccer 2014, SmackDown vs. Raw 2007, Path of Neo,
  Black),
  four 1.0 to 1.6, three under one, and God of War II nothing. None loses.
- **What it costs is the player's wait when the first session ends.** The
  run that counts went at one to eight times the console's pace here (three
  minutes of a session in 24 to 152 s), and the two compiles either side of
  it are most of the wait as it is (one to eight minutes each). Counting
  ten minutes in the place of three would add one to six minutes to a wait
  that was three to sixteen minutes here, other work going on beside it.
- **Those timings are of the sessions that were counted:** the timed play is
  among what the whole-session counts hold. A player's later sessions are
  other play in the same game. So eight of the nine whose counts hold none
  of their play were given a second session, the same way in and other play
  (the presses of play written again from another seed; Black, the ninth,
  has none that can be timed), and the same two folders were timed on it,
  two rounds in turns, alone:

  | Game | Its play, counted over the whole first session against counted as now | The whole second session | Standard error |
  |---|---:|---:|---:|
  | Pro Evolution Soccer 2014 | −7.7% | −6.49% | 0.62% |
  | Silent Hill – Shattered Memories | −5.0% | −3.25% | 0.50% |
  | WWE SmackDown! vs. RAW 2007 | −3.8% | −2.73% | 0.32% |
  | The Matrix – Path of Neo | −3.7% | −1.67% | 0.66% |
  | Manhunt | −3.0% | −1.92% | 0.37% |
  | Tony Hawk's Pro Skater 4 | −2.6% | −1.85% | 0.98% |
  | WWE SmackDown! Here Comes the Pain | −1.8% | −0.96% | 0.75% |
  | The Suffering – Ties That Bind | −1.3% | −0.80% | 0.24% |

  **What it gives on play the counts never saw is as much as on the play they
  were made of,** 3.5% less time in the play of the eight together. None
  loses.
- **A folder does it by itself** (the release tree's `ps2n-remake`, nothing set
  from outside, on copies without their counts): a session of 21,300 frames
  and one of 24,900 counted to their last frame, and of Gran Turismo 3's, 251,209
  frames long, exactly the first ten minutes; each run was the session at every
  fingerprint.
- **On three of the maintainer's own games,** whose sessions come to their
  play sooner (copies of their folders, each counted over three and over ten
  minutes of one of their sessions, and timed on the first 30,000 frames of a
  later one, two rounds, alone):

  | Game | Counted over ten minutes, against three | Standard error | Times stock PCSX2's time: three | Ten | Counting and compiling: three | Ten |
  |---|---:|---:|---:|---:|---:|---:|
  | SSX Tricky | −1.71% | 0.36% | 0.912 | 0.896 | 201 s | 339 s |
  | Primal | −0.05% | 0.09% | 1.020 | 1.019 | 226 s | 315 s |
  | Gran Turismo 3 | +0.35% | 0.53% | 0.976 | 0.979 | 83 s | 204 s |

  One gains, two stay as they are, and the wait grows by one and a half to
  two and a half minutes, once for a game.
- **Primal takes 1.02 times stock PCSX2's time either way.** It is none of
  the sessions a release is timed on, so nothing had said so.

### Dog's Life makes a system call every 310 cycles

Its session makes 444,766,187 system calls in 23,400 frames, 19,000 a frame:
`EnableIntc` and `DisableIntc`, 205.8 million times each. The profile has
9.55 s of its play in entering and leaving compiled code, where the other
ten have 0.5 to 1.9 s.

A system call made every compiled frame return. After the kernel's `ERET`
the dispatcher entered the program again at the instruction after the call,
and again at each place one of those frames would have gone on at, every
entry taking its registers from the core anew: 94,226 dispatcher entries a
frame. PCSX2's recompiler has no such frames to leave: its blocks jump to
each other.

**Changed, as a trial** (`RunKernelHere` in `runtime/ee_provider.cpp`): the
kernel's handler of a system call is run where compiled code made the call.
The exception raised, the kernel's code is entered from there as the
dispatcher would enter it, for as long as the PC it comes back with is in
the kernel's segment. Where that PC is the instruction after the call,
compiled code goes on in place, its callers' frames still there (the
generated code went on in place already wherever the runtime gave it that
PC back: no module changes). Any other PC travels up as before. The core's
functions for `SYSCALL`, `ERET` and `EI` are called directly, as PCSX2's
recompiler calls them, not found through the core's tables each time.
`ps2n-host -syscalls-in-place off` leaves compiled code at every system
call as before.

- **Nothing of a run changes by it:** the same blocks at the same times,
  the same event tests. Held to that: Dog's Life's first 9,000 frames and
  FIFA Street 2's, each run by 0.16's runtime, by the trial with the switch
  off and with it on, are the same run all three (549,135,663 and
  122,367,831 event tests, the same EE cycles, the same fingerprint at every
  event test; `build\measure\play109\r1check109.ps1`). Dog's Life's
  dispatcher entries go from 842,007,019 to 10,326,419; of 171,926,835
  system calls, compiled code went on in place after 171,112,827.
  Eleven whole sessions of other games, held the same way, are the same runs
  too: 2,605 million event tests in 272,400 frames, with 808 million
  dispatcher entries before and 154 million with it.
- **A test program,** `tests/programs/syscalls.s`: 20,000 system calls
  three calls deep, an interrupt line switched on and off 20,000 times, and
  two threads of one priority that hand over to each other through one
  function 2,000 times each way, so that the kernel comes back from
  `WaitSema` in the other thread at the same instruction. It prints the
  same in all four configurations, and is the stock run at every sync
  point: with the switch on, in each of PCSX2's settings the tests have,
  and with it off (`programs/syscalls-in-place/*`).
- **Every test passes with it,** none skipped, in the four trees: 2,026 in
  the development tree on Windows and 2,026 under WSL 2 (Ubuntu 22.04), 2,112
  and 2,111 in the trees a release is made from, the new program's 46 and
  47 among them. Run again in the evening of 2027-01-01 with the change as
  it stands, beside the checks of the games, one self-test ran out of its
  300 s in both Windows trees (`selftest/tables-and-semantics`), and passed
  by itself in 111 and 109 s. Run a last time on 2027-01-02, both systems'
  trees built again from everything as it is put to the maintainer: all of
  them passed in each of the four, none skipped.
- **Two games made, played and checked by a PS2Native folder with it,** Dog's
  Life and FIFA Street 2: every part of `play-games.ps1` that was run passed,
  each held to stock PCSX2 over its whole session, and the check with
  PCSX2's VU thread.
- **Timed, the one program with the switch on and off,** two rounds in
  turns, alone on the computer, on the folders as ADR 0108 had them:

  | Game | System calls a frame | Its session with it, against without | Standard error |
  |---|---:|---:|---:|
  | Dog's Life | 19,007 | −2.88% | 0.60% |
  | Manhunt 2 | 1,438 | −2.54% | 1.23% |
  | FIFA Street 2 | 1,719 | −1.48% | 0.56% |
  | FIFA 14 | 937 | −1.16% | 1.02% |
  | God of War | 45 | −1.05% | 0.43% |
  | Manhunt | 1,733 | −1.02% | 0.25% |
  | Black | 82 | +0.07% | 0.03% |

  Dog's Life's CPU thread has 3.0% less to do in its play, and the session
  is 2.9% shorter. God of War makes 45 system calls a frame, too few for a
  hundredth: what two rounds show there is what two rounds can show by
  chance. In all 28 runs the replay was the session at every fingerprint.
- **With its counts and this,** Dog's Life's play takes 1.005 times stock
  PCSX2's time (1.024 with its counts alone, one round each).
- **Two of its functions had no counts in the runtime's own profile of play**
  in all of those timings, as every function a change touches. With that
  profile counted again, as a release's is, Dog's Life's session takes
  another 1.2% less (two rounds, standard error 0.22%).

### The 31 as a player's folder has them

The part `after` of `play-games.ps1` was changed to compile as the launcher
has a folder compile when a session has ended, and fails a folder without
its counts. Run on the 31 folders in place it passed in all 31. The 31 were
then timed again, one round, alone on the computer, against the same stock
PCSX2 (docs/app-log.md has the table):

| | As ADR 0108 timed them | As a player's folder has them |
|---|---:|---:|
| The median session, times stock PCSX2's time | 0.97 | 0.92 |
| The median of their play | 0.97 | 0.91 |
| Their play, least and most | 0.62 to 1.09 | 0.60 to 1.05 |
| The 31 sessions' play together | 0.926 | 0.868 |
| In play, less than 0.95 of stock's time | 12 | 24 |
| From 0.95 to 1.02 | 8 | 5 |
| More than 1.02 | 11 | 2 |

The two are Silent Hill – Shattered Memories (1.054) and, by a hair,
SmackDown vs. Raw 2007 (1.0202); the counts of both hold none of their play.
Two more are above 1.00: Dog's Life (1.019) and Path of Neo (1.004). With the
system calls' handlers run in place too, only Shattered Memories is (1.046).

**These numbers flatter, by a hundredth or two as far as five games say.**
Each folder was timed on the session its counts were made of, where a player
goes on to other play. Five of them, whose counts do hold some of their play,
were timed on a second session that was never counted, two rounds: together
0.942 times stock PCSX2's time in play, where the first session gave 0.927.
Three were no slower on it; SoulCalibur II stands 1.8 hundredths higher and
Liberty City Stories 4.3.

### The 31 held to stock PCSX2 again, with the code a player runs

ADR 0108 had held the same uncounted code to stock PCSX2. All 31 sessions
were held to it again with the code compiled with their counts
(`play-games.ps1 -Parts stock`, 0.16's runtime): 31 of 31 pass, at every
sync point. 25 are the same in their registers too, and the six that differ
do so in the same kinds and at as many sync points as before (Hitman 14,
Liberty City Stories 1, Dog's Life 17, Need for Speed – Underground 2 29 and
12,312, Most Wanted 1, 3 and 3, SmackDown vs. Raw 2007 604). Nothing of the
EE's or the I/O processor's code was interpreted in any.

### The I/O processor's code, with its counts

The maintainer's step named this first. It was timed once more on the
folders as a player has them: the compiled game, and the same with PCSX2's
own IOP recompiler in the place of PS2Native's IOP provider, two rounds in
turns, alone.

| Game | The session with PCSX2's IOP recompiler, against PS2Native's | Standard error |
|---|---:|---:|
| The Matrix – Path of Neo | −3.33% | 0.37% |
| God of War | −2.97% | 0.35% |
| WWE SmackDown! vs. RAW 2007 | −2.16% | 0.08% |
| DOA 2 – Hardcore | −1.76% | 0.40% |
| Manhunt 2 | −1.56% | 0.89% |
| Enter the Matrix | +0.41% | 0.65% |

So PS2Native's way of running that processor costs 1.6 to 3.3% of a session
in five of these six. It was the largest thing left of those measured by then.

### What in the I/O processor's code is the slower

**A first answer, read from the machine code, and wrong.** Every stretch of
time the I/O processor is given saved and restored eighteen registers, an idle
one too; every way from one block to the next asked whether any block had been
thrown away since; the RAM's address and size were read again for each load and
store. A trial took all of it away: a fifth fewer instructions in the I/O
processor's compiled code, the same run in each of fifteen comparisons, 133 of
133 tests passed. By the clock it gave next to nothing: with the code compiled
before, play took 0.998 times as long in six games and between 1.001 and 1.005
in the three that idle most; with that code compiled anew, 0.992 in the six
(two rounds; PCSX2's own recompiler there gives 0.975). **It is not kept,** at
the session's choice: for 0.8% every game's folder would compile that code
again and count once more.

**Then looked at by the instruction,** in four games' play. Of the time in the
I/O processor's compiled code, 29 to 42% falls on the first instruction of a
block: the processor has just jumped there, and waits for the block's code or
for where the jump goes. In the game's own compiled code it is 3 to 7%.

| Play of | The I/O processor's compiled code | On a block's first instruction | The game's compiled code | On a function's first instruction |
|---|---:|---:|---:|---:|
| The Matrix – Path of Neo | 10.6 s | 29% | 14.5 s | 5% |
| WWE SmackDown! vs. RAW 2007 | 5.6 s | 36% | 21.3 s | 7% |
| God of War | 4.4 s | 42% | 23.6 s | 4% |
| Silent Hill – Shattered Memories | 1.7 s | 41% | 33.3 s | 3% |

PCSX2's recompiler writes the jump to the next block into the end of each, once
it knows which that is. In PS2Native every block is a function of its own,
reached through an address the record holds, because the I/O processor's kernel
loads the same code at different places. So what there is to win is in how one
block goes on to the next: several that follow each other compiled as one
function, for one. That is not tried. It would be a new version of the modules,
with every folder's I/O code compiled again, for 1.9 to 2.5% of the play of
these six games together (two timings) and 3.6% at the most of one's (God of
War), if all of the difference went.

### What is left in the game's own code

With their counts the eleven's compiled code was compared with what PCSX2's
recompiler makes of the same code once more, this time function by function:
four of them and a copy of the maintainer's Primal, in play, one run each
side (docs/app-log.md has how, and each game's figures). Together it takes
150.7 s where stock PCSX2's takes 139.7, 1.08 times. By how often a function's
busiest block had run in what its folder counted:

| In what was counted it ran | Stock PCSX2, s | Compiled, s | Times its time |
|---|---:|---:|---:|
| never | 14.95 | 20.67 | 1.38 |
| under 10,000 times | 12.14 | 14.54 | 1.20 |
| 10,000 to 1,000,000 times | 49.36 | 48.16 | 0.98 |
| more often | 63.22 | 67.35 | 1.07 |

- **Three quarters of the difference is in functions the counts say little or
  nothing of,** 8.1 s of 11.0. In the three games whose counts hold none of
  their play it is 6.4 s of 6.6. That is what a longer count is for.
- **Nothing cheaper helps them.** The compiler takes such a function for one
  that hardly matters: it has as many instructions as without any counts, but
  its ways out are put into one, a fifth more jumps, and nothing in it is
  aligned. Two ways of undoing that were timed, both of them other counts for
  the same compile: without the functions that never ran, 0.999 times the
  time in play (four games); only the functions that ran often, 1.008 (two).
  Such code is the slower for what nobody knows of it.
- **What is left is in code that runs often:** reading memory (a sixth to a
  quarter of the samples), and what each block asks when it begins and when
  it ends (a sixth to a fifth).

### What could come next, by what it was measured to give

Two were tried on copies, as far as it takes to say what they are worth; the
other three were not. None is in the working tree.

| | What it gives | What it takes |
|---|---|---|
| **Primal's wait let pass at once,** as ADR 0106 lets others | Not tried. With nothing to run, Primal goes round its own scheduler some 28,000 times a frame, and the code of that is a ninth of the CPU thread's work. Each round adds one to a counter and uses the same place on the stack twice, so memory changes on the way and the look ahead leaves it | The runtime alone: no folder compiles anything for it. The look ahead would have to keep a round's stores to itself, compare memory at its end, know a counter for one, and add to it what the rounds it passes would have |
| **Waits for a clock let pass,** too | Not tried. Hitman – Contracts reads the processor's clock until a time has passed, 13% of its CPU thread's samples on stock PCSX2; SoulCalibur II asks a timer, 6% | The runtime alone, and harder: where such a wait ends has to be worked out, not found |
| **The I/O processor's blocks that follow each other compiled as one** | Not tried. 1.9 to 2.5% of the six timed games' play together, 3.6% at the most of one's, if all of the difference to PCSX2's recompiler went | A new version of that module |
| **Main memory reached without the table of addresses** (each load reads the table first; PCSX2's recompiler needs one instruction) | 3.6% less time in Shattered Memories' play, 1.7% in God of War's, 0.6% in Primal's (1.4% of the session's 15,000 frames). **1.0% more in Jak and Daxter's session** (four rounds, standard error 0.31%), which was slower with it in Phase 3 too | A new version of the modules: every folder compiled again, and counted once more; the compiled code 13 to 18% larger. A rule for a program that moves main memory elsewhere. Not recommended as it stands |
| **The game's code compiled for the player's own processor** (AVX2, BMI2) | 0.6% of play over four games, one of them slower | Every folder compiled again, and once more on another computer. Not worth it |

(`docs/app-log.md` has each timing. The last one took ten times as long at
first, for the headers' own inline assembly in the old encoding beside new
instructions: a trap for whoever compiles for AVX again.)

## What went wrong on the way

- **ADR 0108's timing was of folders without their counts of play,** and so
  was what it held to stock PCSX2. Its script's part `after` was written
  with the compile a launcher runs before a start, and nobody asked whether
  that is the one that counts; ADR 0105 had counted its games before timing
  them. The maintainer was told "eleven take more than 1.02 times stock's
  time in play" and agreed to a step to find out why. With their counts two
  do. Found only because the profiles showed compiled code slower than
  PCSX2's recompiler's in every one of the eleven, where the maintainer's
  own games, timed with their counts, take 0.75 to 0.97 of stock's time.
- **The question that asked for a deletion did not say what would be lost.**
  "Delete `build\measure\sweep105`, keeping its two Tony Hawk folders" was
  asked and granted for the disk's room. The folders held the sessions ADR
  0105's and ADR 0106's timings were made on, which can no longer be run
  again as they were. The session had not looked at what reads the folder
  before asking.
- **A deletion ran while the session's own count of the folder's size was
  still walking it:** three folders were left half deleted, and two files
  stayed held by Windows until the morning of 2027-01-02.
- **The first run of the profiles made no run:** a variable of the script
  that differed from a parameter only by its case was that parameter. Seen
  at once, and a minute lost.
- **What the trial change would give was put too high before it was
  timed:** the profile has 9.55 s of Dog's Life's play in entering and
  leaving compiled code, and the change takes 3.8 s off its CPU thread.
  Running the handler in place has a cost of its own.
- **The evening's runs cost Windows its restore points.** Dog's Life's
  record of its sync points is 141 GB. At 21:34 of 2027-01-01 Windows threw
  away every shadow copy of drive C, those of the restore points made at
  03:17 and 03:18 that day among them, as it had on five days since
  2026-11-28. Found only because 35 GB of room came back by themselves. The
  maintainer was told the same hour; docs/development.md says to look.
- **A script said "done" while the tests under WSL were still running** (a
  variable of it that was a parameter but for its case, once more), and the
  next began to build the I/O processor's trial in the release tree. WSL
  had its copy of the sources before the trial's files came into the tree,
  so what was tested is what is said to have been. The program the Windows
  release tree had been tested with was kept, for the self-test repeated.
- **The I/O processor's trial would have been timed without its counts** of
  play against code that has them: a header that changes drops the counts of
  every function made with it. Seen before anything was timed; its folders
  were counted once more.
- **The maintainer was told "one game over 1.02"** before the exact ratios
  were looked at: it is two, SmackDown vs. Raw 2007 by a hair (1.0202).
- **The I/O processor's trial was first timed on a runtime without its own
  profile of play.** The runtime's profile drops the counts of every function
  a change touches, which CLAUDE.md says, and the guide says to count it again
  before timing a change to the runtime. An hour and a half of timing said
  nothing of the runtime's part, and was made again with both sides counted.
- **What made that code the slower was named from reading its machine code,
  before anything had measured it,** and a trial was built on it: a fifth
  fewer instructions, and by the clock next to nothing. The measurement by
  the instruction, made afterwards, points elsewhere. It should have come
  first.
- **What makes never-counted code the slower was named before it was looked
  at, too:** "the compiler makes such a function small". It makes it no
  smaller, and undoing what it does do gave nothing by the clock. That is
  three causes named from reading or from what one knows of a compiler, and
  three that were wrong.
- **A change that had been tried before was taken for a new one.** Phase 3
  had reached main memory without the address table, on Jak and Daxter: 1 to
  3.5% slower, and taken out (`docs/game-log.md`); ADR 0075 lists it among what
  is not tried again in the same form. The session tried it, told the
  maintainer that it was the one trial worth building next, and had it in
  these records as a finding, without a word of the first. A second reader
  found it. Jak and Daxter was timed then, too: 1.0% slower, still (above).
- **The remedy for Primal's wait was written down before all of its code had
  been read:** to know a counter for one, which alone would have let nothing
  pass. Two functions of the loop also use the same place on the stack in
  turn, which the session saw when it read them; and what the rounds passed
  would have added to the counter has to be added, which a second reader said.
- **A size in PCSX2's memory map was assumed and not read.** The trial that
  reaches main memory without the address table had it 8 MB from where PCSX2's
  source has 128. The run that counts ended at once, and `ps2n-remake`'s
  window waited on the hidden desktop for somebody to answer it. Seven
  minutes.
- **A version was timed before it had been run as it is played,** the code
  compiled for AVX: it crawled for ten minutes before anyone looked, and the
  timing had to begin again. The next one was looked at for a few seconds
  first.

## The session's choices, for the maintainer to decide otherwise

- **The profile's groups are by the functions' names,** which link-time
  optimization makes coarse: they say which kind of code the time is in, not
  which lines.
- **The part `after` of `play-games.ps1` now compiles as the launcher does
  when a session has ended,** counts and all, and fails a folder without
  its counts: what the parts after it hold to stock PCSX2, and what is
  timed, is then what a player runs. A release's part `played` takes two
  to twelve minutes longer a game for it.
- **The 31 folders were counted in place.** Their state without counts is
  gone; ADR 0108's numbers of it stay in its records, marked.
- **The change to the system calls has a switch,** on by default, as the look
  ahead has one: one program is then timed both ways. It is in no folder of
  theirs before the next release.
- **Interrupts are left as they were.** An interrupt taken at an event test
  still makes every compiled frame return. The same handling would serve
  them. It was not tried: with the system calls' handlers in place, all the
  dispatcher's entries that are left, the interrupts' among them, are 1,147
  a frame in Dog's Life's first 9,000 frames, where it had 93,556 without,
  and 485 in FIFA Street 2's.
- **The longer count is as the session recommended it**
  (`wizard/remake_main.cpp`): a session of three minutes or more is the one
  counted, as before, and of it up to the first ten minutes, all of a shorter
  one. Ten, and not the whole session: a player's may last hours, and the
  counting run goes at one to eight times the console's pace. A variable of
  the environment sets another most (`PS2N_COUNT_SECONDS`), for measurements
  only, as `PS2N_LINE_TABLES` is.
- **A folder that has its counts does not count again for this.** Only a
  folder that has yet to count, or is marked to count once more, gets the ten
  minutes. Six of the maintainer's are so marked (Gran Turismo 3, Jak 3, Jak
  II, Primal, Ratchet & Clank 2, SSX Tricky), and five have no counts yet: one
  played for three minutes or more while it still has 0.16 is counted by 0.16,
  three minutes of it, and keeps that.
- **One round for the tables of the eleven and of the 31,** two for the
  trial change against itself. A hundredth or two either way says little of
  one game in one round.
- **The I/O processor's trial is not kept,** and its smaller version was not
  tried (above). Its files are in `build\measure\play109\iop`.
- **Two trials of the profiler are not in the repository:** one writes down
  every address sampled, one the guest's block of each sample. They answered
  what this step asked; `build\measure\play109\addr` and `pcs` have them.
- **One self-test has 600 s in the place of 300**
  (`selftest/tables-and-semantics`): it takes 110 s by itself, and ran out of
  its time twice beside the other tests.
- **Six versions of the game's compiled code were tried on copies, and none is
  in the working tree** ("What is left in the game's own code", "What could
  come next"): two remedies that give nothing, the question at each block's
  start asked twice, main memory without the table, and two ways of compiling
  for AVX. Their files are in `build\measure\play109\try` and `vuavx`.

## What was put to the maintainer, and their answers

The report of 2027-01-02 said first what went wrong on the way, then what the
step shows, and asked:

> 1. Keep the faster system calls? Recommended: yes.
> 2. Count up to the first ten minutes of a game's first long session,
>    instead of three? Recommended: yes.
> 3. Commit this step to main? Recommended: yes.
> 4. […]
> 5. Push it to GitHub? That also publishes the website with the new test
>    counts. Recommended: yes.
> 6. No release yet, and your folders stay as they are? Recommended: yes. Any
>    game that does its learning before the next release uses three minutes
>    and keeps that result.
> 7. What next? Recommended: skip Primal's idle waiting, then release
>    everything together.
>    - That waiting is about a ninth of its main thread's work, and Primal now
>      takes 1.02 times stock's time.
>    - No recompiling is needed. I expect it to save work in light moments,
>      not the heaviest ones.
>    - The alternative is slower computers, which I have never measured. On
>      this one, every game I timed already keeps full speed.

The maintainer's answer, the same day:

> 1. Yes
> 2. Yes
> 3. Yes
> 4. […]
> 5. Yes
> 6. Yes
> 7. Sure

How they are read:

- **A system call's handler is run where compiled code made the call** (1),
  switched on, with `ps2n-host -syscalls-in-place off` for checks and timings.
- **Up to the first ten minutes of a session are counted** (2) where three
  were, the number ADR 0045 and ADR 0047 had. A folder that has its counts
  keeps them.
- **Committed to `main` and pushed** (3, 5), in one commit with this record.
- **No release for this step by itself** (6): the next one brings it, and the
  maintainer's PS2Native folders and game folders stay as they are until then.
- **Next, Primal's wait** (7): ADR 0106's look ahead is taught to let a wait
  pass that counts its rounds, in the runtime alone. It is measured first and
  held to what ADR 0106's step was held to: the run stays the stock run, sync
  point for sync point, and the pictures stay as they are with PCSX2's VU
  thread on. What it shows is put to the maintainer before it goes into a
  release.
- **Then a release with everything made since 0.16** (7), prepared as the ones
  before it and published at the maintainer's word, as each has been. The wait
  has a record of its own (ADR 0110), and so will the release.

Why that wait was recommended, and not the direct way to main memory the
session had named first: it is a ninth of the CPU thread's work in one of the
maintainer's own games, the one of the three timed here that takes longer than
stock PCSX2, and no folder compiles anything for it. (Hitman – Contracts' wait
for a clock is larger, and harder.) The direct way gives to three games, takes
from a fourth, and would have every folder compile and count again. What the
wait's passing would save is the work of frames that are done early; a moment
in which the game needs its whole frame has no such wait in it. That is
reasoned, not measured.

Why no release for this step by itself: what comes next is in the runtime
alone as well, so one release can carry both. What it costs: a game of theirs
played for three minutes or more before then is counted over three.
