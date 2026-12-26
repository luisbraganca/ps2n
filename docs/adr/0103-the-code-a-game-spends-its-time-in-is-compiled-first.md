# ADR 0103: The code a game spends its time in is compiled first

- Date: 2026-12-24
- Status: accepted. Worked on at the maintainer's word (their answers to ADR
  0102); built, checked and measured on copies; kept and committed at their
  word on 2026-12-25, their folders given it from the commit, no
  release yet, and a step of its own begun for what it left ("What was put
  to the maintainer, and their answers"). How it is done is the session's
  choice, listed near the end for the maintainer to decide otherwise.

## Context

Since ADR 0102 (committed the same day, and in the maintainer's folders at
their word) a game compiles what it meets for the first time while it is
played. What that step left, as its record has it:

- **A level's own code stays interpreted for as long as its compile takes.**
  All of the code met is taken at once and compiled as one module: Ratchet &
  Clank 2's first level, 209,120 instructions, 29 s on the development
  computer's eight efficiency cores, the game interpreting it meanwhile.
- **On a slower computer that is minutes.** With everything kept to the
  efficiency cores, the compile on two of them, the level "was not compiled
  when the run ended, more than two minutes after it was taken": 4,164 late
  frames in the scene where a folder that had it compiled beforehand has
  1,838.
- **And a taking cost such a computer a frame of 60 to 75 ms,** the CPU
  thread waiting for PCSX2's VU thread, which is never done at a frame's end
  where the game is behind.

ADR 0102 put the remedy to the maintainer as its sixth question: "As the
step after the release, compile the hottest code first and remove the long
frame on slower computers? I recommend yes."

## Decision

The maintainer's answers, on 2026-12-24 (ADR 0102, "What was put to the
maintainer, and their answers", has all of them):

> 6. Yes

and, to a release they had answered "Not yet", asked "When should I start on
that step?" with "Start now (Recommended)" and "After the release" to choose
from: "Start now (Recommended)".

How they are read: the step is worked on now, before any release, in the
working tree only; built and measured on copies; and put to them before
anything is committed, released or given to their folders.

## What was measured before anything was built

What the EE's interpreter carries out of new code, block by block, at every
reading of 30 frames (a log for the trial, since taken out), in scenes of the
maintainer's sessions run from a new player's folder with nothing compiled
beside the game:

| | Blocks that ran | Their instructions | 50% of what is interpreted | 80% | 90% | 99% |
|---|---|---|---|---|---|---|
| Ratchet & Clank 2's first level (6,900 frames) | 17,962 | 114,790 (followed: 209,120) | 20 blocks, 594 instructions | 181, 4,197 | 485, 8,211 | 3,355, 36,718 |
| Jak 3's first session (17,700 frames) | 6,379 | 53,566 | 15, 527 | 83, 1,672 | 178, 2,956 | 808, 11,461 |

- **Nine tenths of what the interpreter carries out of a level's code is 4%
  of that code,** and it is known within a second or two of the code
  beginning to run.
- **Simulated on the log:** the hot blocks taken again each time the module
  before is in use, each in use 3 s after it was taken, leave 22% of what
  Ratchet & Clank 2 interprets until a compile of all the level's code is
  there after 30 s, and 5% of it where that compile takes two minutes. Jak
  3: 10%.
- **Where a compile's time goes:** a file costs 0.7 s or more whatever it
  holds (the headers), and about 80 KB of generated C++ a second and core
  after that, 92 bytes to an instruction. 8,000 instructions are about two
  seconds on eight efficiency cores. And in ADR 0102's `ps2n-remake --more`
  the EE's files waited for the micro code's and the IOP's, 2.5 to 6.3 s.

## The design

As the session chose it; "The session's choices", further down, lists what of
it the maintainer may want otherwise. docs/development.md ("The PS2Native
folder, a game's folder and the wizard") and docs/execution-model.md
("Images added while the machine runs") have how each part works.

**Two compiles, where ADR 0102 has one.**

- **First, what the interpreters spend their time in.** Where an
  interpreter carries out a part of the game's work that is worth it (ADR
  0102's rule: 1% of the EE's cycles or of the vector units' blocks, 5% of
  the IOP's blocks, for a second and a half), of the EE's code that no
  compiled code was made from, the blocks its interpreter carried out some
  two hundred times over since the first of those readings, those with the
  highest counts as far as they hold nine tenths of what it interpreted and
  as far as 1,000 instructions to each processor of the compile go; with the
  plans of micro code and the IOP's blocks met since, as before. A module of
  that alone, in use a second or two later. And again, two readings after
  the one before is in use, for as long as what is left is worth it.
- **Beside it, all of the EE's code met,** as ADR 0102 compiles it, begun
  where the EE's interpreter is what is worth a compile or blocks were
  compiled by themselves since. When its module comes its images are looked
  at first, and take over the blocks that were compiled by themselves.

**Why both.** The hot blocks alone leave 0.5 to 2% of the EE's cycles
interpreted for the rest of a level, in thousands of blocks that each run
too seldom to be given, and an interpreted cycle costs ten compiled ones;
and what was compiled as blocks leaves for the dispatcher wherever it goes
on into code that was not. Tried so on the development computer, one round
each: in the last half minute of Ratchet & Clank 2's first level, long
after the last taking, the CPU thread worked 11.52 s where 10.63 s with the
level compiled beforehand, 8% more (and 12.83 s, 21% more, with a block
listed only once it had run two thousand times); with both compiles, 10.74
s. The compile of all the code alone is ADR 0102, which this step is for.
So the first brings the game back to its pace in seconds, and the second
brings it to where a folder compiled beforehand is.

**How the runtime knows what is hot** (`runtime/ee_provider.cpp`,
`runtime/rec_blocks.h`). Each block has the instructions of it the
interpreter carried out since the counts last began anew; the counts begin
anew by a number the blocks are held to, so that no block is looked at for
it. A block that comes to its own instructions two hundred times over is
listed, if no compiled code was made from it and it was not given before:
two tests more where the interpreter carries a block out. A taking looks at
the hundreds of blocks listed, not at the tens of thousands a level's code
is, and chooses by the power of two each one's count is under
(`ps2n/hot_blocks.h`, with unit tests), without putting them in order. What
it gives is an overlay of those blocks alone, their words as memory holds
them at that moment, which the recompiler compiles as it compiles any
overlay of which only some words are known. No change to the recompiler, to
what a module and the runtime share (the module version stays 9), or to how
a session's record is written and compiled after it ("Checked" has what
such a record lacks, with ADR 0102 as with this step).

**A block is given with the block it runs into.** One that was cut short
where another begins, or that ends with a load, runs compiled only where
its image has a place to go on at: given alone, compiled code would ask
about it at every run and it would be interpreted all the same, and never
given again. A reader of the change found this ("Checked").

**The first compile comes before the second without a priority of its
own.** Both run at the lowest priority on the processors ADR 0102 keeps a
compile to. While the first runs, the game has a file in its `work` folder,
and the second starts no compiler of its own meanwhile (`ps2n-remake --more
--yield-to`); those it has running go on, a few seconds. (One step above the
lowest priority was tried first: it is the class every measurement here
runs the game at, so the first compile was not under the game in any
timing.)

**`ps2n-remake --more` compiles the files of both its modules together,** a
file of each in turn, and links each module as soon as its own files are
done: the EE's blocks no longer wait for the micro code's and the IOP's.

**Nothing waits for PCSX2's VU thread any more**
(`runtime/vu_interp.cpp`). The thread that carries VU1 out lists the plans
it makes as it makes them, under a lock taken once to a plan, and the CPU
thread asks that list; the compiled functions a module brings for VU1's
plans are left for that thread, which takes them where a run of VU1 next
begins. The host's waiting for it, a frame at a time and then all the same
(ADR 0102's `QuietTurn`), is gone.

**A child process is given its own three handles and no other of the
game's** (`host/child_process.cpp`, Windows). With two compiles, each begun
on a thread of its own, one thread could be writing its record while the
other started its `ps2n-remake`, which inherited the open file with every
other handle that may be inherited and kept it from everyone for as long as
it ran: a compile failed so once in the trial ("cannot open
...\record\capture.toml").

**The notice** is worked out as before. Its readings began anew at every
module put in use, which with a module every second or two left it without
the seven in a row it needs. A reading after such a module is now kept: it
counts as one with new code interpreted, since the counts cannot give the
parts then, and neither compile's plan is given it.

## Measured

On the development computer (an i5-14600KF: six performance cores of two
threads and eight efficiency cores, on which the compiles run), on copies
(`build\measure\hot103`, and ADR 0102's scenes and folders in
`build\measure\play102`; `notes103.md` has every run). A scene is a part of
one of the maintainer's sessions run again from a new player's folder, as
0.15's wizard makes it, drawn with Vulkan at three times the PS2's
resolution, VU1 on PCSX2's VU thread, held to the console's pace. Three
sides in turns: ADR 0102's programs as they were committed (`f6778a3`),
this step's, and the scene compiled beforehand with this step's runtime. ±
is the standard error of the per-round differences.

**The build:** the tree a release is made from with this step's code and
its profile of play counted again on it (`ps2n-host` SHA-256 9A50003A4194).

**This computer.** Ratchet & Clank 2's first level (115 s), three rounds:

| | CPU thread | VU thread | GS thread | EE cycles interpreted | Late frames |
|---|---|---|---|---|---|
| ADR 0102 as committed | 44.365 s | 12.443 s | 18.768 s | 3.46% | 51.3 (48, 39, 67) |
| this step | 40.501 s | 11.679 s | 18.370 s | 1.23% | 44.7 (38, 53, 43) |
| compiled beforehand | 36.823 s | 9.579 s | 17.633 s | 0.00% | 62.3 (69, 53, 65) |

- **Against ADR 0102: the CPU thread −8.70% ± 0.78,** the VU thread −6.14%
  ± 0.41, the GS thread −2.12% ± 0.47. What a new level costs the CPU thread
  over "compiled beforehand" is halved: 10.0% of the scene's work where
  20.5%.
- **By parts of the scene** (these three rounds and the three after
  midnight): in its first 35 s the CPU thread works 13.85 s where ADR 0102's
  works 17.67 (−21.6% ± 0.8) and compiled beforehand 10.58. **In the 80 s
  after it works 0.87% ± 0.17 more than ADR 0102's** (26.80 s where 26.57).
  A draft of this record had the two "the same to a hundredth" there; "What
  it costs after a level is compiled", below, has what was looked into.
- **Late frames: no difference that these rounds show** (−6.7 ± 11.1), nor
  the three after midnight (below): −9.0 ± 8.2 over the six. Both times the
  scene compiled beforehand had more than either step (62 and 76), where it
  had had 19 in the morning, when ADR 0102 was timed, and 0.15's own runtime
  61 where 17.5. Nothing else was at work on the computer after midnight, so
  it is not other work: why the morning had fewer was not found. At this
  scale, a millisecond or two in under one frame of a hundred, a late frame
  is how the computer wakes a thread that sleeps, not what the game has to
  do. Nothing of one sitting's late frames is compared with another's.
- **What it did:** 7 or 8 compiles of what the interpreter spent its time in
  (2,830 to 3,460 blocks, 25,455 to 35,160 instructions in all, with 963
  plans and 2,021 IOP blocks), the first module of each in use 2.0 s after
  it was taken on average, 3.3 s at the longest; 4 compiles of all the code
  met, the level's own in use 36 to 39 s after it was taken (alone, as ADR
  0102 has it: 29 s).
- **Of the CPU thread's time:** a taking of hot blocks 0.44 ms at most, one
  of all the code 0.67 ms, a module put in use 0.48 ms; no late frame at or
  right after any of the 87 in the three rounds.

Killzone's first fight (54 s), whose new code is micro code, three rounds:
the CPU thread 19.416 s where 19.443 s (−0.14% ± 0.25); the micro code in
use 1.3 s after it was taken, as before. Its late frames were 11 to 63 from
one run to the next on every side that evening, and say nothing.

**Timed again after midnight,** nothing else at work on the computer
(2026-12-25, 00:34 to 01:21; the tree linked again, "Checked"). Ratchet &
Clank 2's first level, three rounds: the CPU thread 40.810 s where 44.122 s
(−7.51% ± 0.18), the VU thread −5.33% ± 0.62, the GS thread −1.48% ± 0.31;
1.24% of the EE's cycles interpreted where 3.39%; late frames 35.7 (40, 8,
59) where 47.0 (44, 47, 50), −11.3 ± 14.3; the scene compiled beforehand,
one round: 37.309 s and 76 late frames.

Jak 3's first session (295 s), two rounds then: the CPU thread 104.36 s
where 104.26 s (+0.09% ± 0.07), late frames 128.5 where 136.5 (−8.0 ± 5.0),
0.13% of the EE's cycles interpreted where 0.20%, and of its 59 stretches of
five seconds 3 with 1% or more interpreted where 8. The same, as is to be
expected of a game whose hot blocks are 3,000 instructions and whose
compiles of all its code take seconds either way.

**A slower computer,** by keeping everything of a run to the eight
efficiency cores, the compiles on two of them. Ratchet & Clank 2's first
level, two rounds:

| | The scene took | CPU thread | VU thread | EE cycles interpreted | Late frames | Their time over the frame |
|---|---|---|---|---|---|---|
| ADR 0102 as committed | 135.3 s | 117.6 s | 26.0 s | 13.40% | 4,082.5 | 22.96 s |
| this step | 118.2 s | 89.4 s | 21.5 s | 4.14% | 1,274.5 | 4.62 s |
| compiled beforehand | 117.6 s | 63.4 s | 21.4 s | 0.00% | 1,998.5 | 8.96 s |

- **The scene takes 118.2 s where 135.3 s** (−12.60% ± 0.09), half a
  percent more than with the level compiled beforehand (+0.50% ± 0.16); **a
  third of the late frames** (−2,808 ± 21), a fifth of their time over the
  frame.
- **What it did there:** 12 and 13 compiles of hot blocks, 2,000
  instructions at most each (22,233 and 24,439 in all), the first module in
  use 7.6 to 8.0 s after it was taken on average. The compile of all the
  level's code was not over when the run ended, as with ADR 0102: 4% of the
  EE's cycles were still interpreted, and the CPU thread worked 41% more
  than with the level compiled beforehand.
- **Its late frames there are fewer than "compiled beforehand" has, and
  that is the pacing, not the work.** In the middle of the scene the side
  compiled beforehand has 110 to 200 late frames in every ten seconds where
  this step has 20 to 45, with a CPU thread that works a quarter less: its
  frames come in pairs, one of 20 to 25 ms and one under 15, which is a
  thread that sleeps for half of each frame being woken late on those cores.
  So on this stand-in the two compiling sides are compared by their late
  frames, and each with "compiled beforehand" by the scene's time.
- **No taking waits for PCSX2's VU thread:** ADR 0102 had one frame of 63 to
  74 ms at a taking there.

Killzone's first fight there, two rounds: the scene 56.6 s where 56.7 s
(−0.16% ± 0.06), 892 late frames where 874 (+18 ± 31), its micro code in
use 5.0 s after it was taken where 5.5 s: the same, as on the whole
computer.

**Long sessions,** for what a session adds up to now that it has more
compiles and more images in use (the second reader's point, "Checked").
Neither was run in turns with ADR 0102's programs: each is held to ADR
0102's own run of it, of the day before, in what a sitting does not change.

An hour of Jak 3's second session (215,999 frames; ADR 0102's "part L"): 12
compiles of hot code in 22 modules and 12 of all the code in 12, where ADR
0102 had 10 compiles and 20 modules. Their 24 takings cost the CPU thread
6.3 ms in all, 0.80 ms at most, their 34 puttings in use 4.1 ms, 0.33 ms at
most; one of the 58 has a late frame near it, as chance gives of that
night's late frames. 0.14% of the EE's cycles interpreted where 0.18%. By
ten minutes the CPU thread worked 241.9, 229.2, 263.5, 249.6, 256.2 and
249.9 s where ADR 0102's run had 239.7, 227.7, 260.5, 247.4, 254.1 and
247.8: 0.7 to 1.2% more in every stretch, the first as the last. That is
the sitting and not the session's length: the GS thread, which this step
does not touch, has 3.4% more in each. Late frames 2,066 where 700, 2.6 to
3.7 times in every stretch, as every run of that night had against the
day's.

Ratchet & Clank 2's whole recorded session (238,620 frames, 67 minutes), the
game whose levels load at the same addresses: 34 compiles of hot code in 55
modules and 23 of all the code in 23, where ADR 0102 had 19 compiles and 34
modules. 57 takings cost the CPU thread 12.1 ms in all, 0.75 ms at most, 78
puttings in use 9.2 ms, 0.52 ms at most; no late frame at or right after any
of the 135. 0.47% of the EE's cycles interpreted where 1.41%. The CPU thread
worked 1,200.6 s where ADR 0102's run had 1,211: a sixth to a fifth less in
the stretches of 50 s where a level is new (−17%, −21%), 1 to 2% less in
menus, and in play with nothing new 0.3 to 2% more in the first levels and
0.3 rising to 3.1% more in the last, while no image was added. Whether that
last is the sitting, the level or the 78 modules in use by then was not
found: the takings and the puttings in use are as short at the session's end
as at its start. Late frames 3,010 where 944, the night's three times.

**What it costs after a level is compiled.** In Ratchet & Clank 2 this
step's CPU thread works 0.9% more than ADR 0102's once a level's code is
compiled (above); Jak 3's first session shows nothing (+0.09% ± 0.07).

*Corrected by [ADR 0104](0104-what-a-level-goes-on-to-meet-is-compiled-too-and-what-else-adr-0103-left.md)
the same day: the 0.9% is the build that was timed, not the step. That
build, which the maintainer's folders were given, is 0.7 to 0.9% slower in
this game than five other builds of the same or nearly the same source, its
own source built again with the profile of play counted a second time among
them; what differs between the two in the code a game runs is a few
instructions the compiler placed otherwise, in the dispatcher among others.
And what a
level compiled beside the game costs over one compiled beforehand, 2.2 to
2.4% below, is the code the level goes on to meet, under the 1% that was
worth a compile. What follows is as it was written.*

Looked into on 2026-12-25, in that scene's last 80 s:

- **Four sides in turns,** three rounds, the folder compiled beforehand with
  either step's runtime among them: code compiled beside the game costs 2.2
  to 2.4% over the same code compiled beforehand with either step's programs
  (what is still interpreted, 0.27% of the EE's cycles where ADR 0102's
  0.44%, and the dispatcher's work between the images); and this step's
  runtime with nothing new at all works 0.5% ± 0.4 more than ADR 0102's,
  which three rounds do not tell from nothing.
- **Not the calls one image passes on to another:** 3.7 of the scene's 4
  million are between the images of blocks compiled by themselves in its
  first 40 s, inside the fifth gained there.
- **Not the blocks an image of blocks keeps** (the second reader's,
  "Checked"): with such a block handed on only where the image of all the
  code can carry it out, and kept listed while it is nobody's, the
  difference was +0.77% ± 0.20, and what is interpreted the same to the last
  digit.
- **Not, by what three rounds show, the function that asks at every run of
  a vector unit whether compiled code was brought for VU1,** which a
  profile of the CPU thread has 0.19% of its samples in (this game runs VU0
  2.2 million times a second): with the test in its caller instead and the
  profile of play counted again, +0.72% ± 0.20.

Neither trial was kept, by the rule for a gain that does not show; both are
kept beside the measurements for the step after, which needs more rounds
than three to find half a percent.

**Not timed:** Linux, where no speed is claimed.

## Checked

Every check ran on the build that was timed (9A50003A4194) or on a tree
built from its sources: the tests of the Windows tree a release is made from
on that build itself, the development tree's and both Linux trees' on those
sources; the first three gates, the menu's compile, the compile that fails
and the sessions' records on copies of that build; the two checks in a
window, the last three gates, the timings after midnight and the trial of a
folder's update on the same tree linked again afterwards, which gave the
same file but for its time stamp ("What the checks found besides"). The
whole session of Ratchet & Clank 2 ("Measured") ran on the tree with four
comments changed after the second reading, as the tree now is: its
`ps2n-host.exe` differs from the timed build in its time stamp, the
signature of its debug information, and the line that three of its error
messages name.

**The same run, compiled beside or not.** Each session below was run twice
with VU1 on the CPU thread and a fingerprint of the machine at every event
test, compiling beside the game and not: one run, each pair, and the run ADR
0102's gates gave.

| Session | Event tests | Fingerprint of the run | Compiled first | All of the EE's code met |
|---|---|---|---|---|
| Killzone's first fight (to frame 9,300) | 91,565,734 | `5F90D1A482F2F254` | 5 times: 482 plans, 241 IOP blocks | nothing to compile |
| Jak 3's first session (to 27,300) | 75,664,926 | `2EFBEDCB517A9404` | 7 times, 12 modules: 436 blocks (5,559 instructions), 609 plans, 1,700 IOP blocks | 7 times, 802 pieces |
| Ratchet & Clank 2's first level (to 33,000) | 572,124,233 | `D3E991AB022AC474` | 10 times, 17 modules: 2,946 blocks (28,992 instructions), 963 plans, 2,021 IOP blocks | 4 times, 54 pieces |
| Gran Turismo 3's first session, its folder from the disc alone (8,678) | 92,133,317 | `1F9CFD343CC7C5DA` | 10 times, 17 modules: 4,305 blocks (32,128 instructions), 283 plans, 8,473 IOP blocks | 5 times, 262 pieces |
| Agent Under Fire's, likewise (9,000) | 57,081,564 | `3D75AF0B421084FD` | 5 times: 214 plans, 6,650 IOP blocks | nothing to compile |
| Jak and Daxter's, likewise (8,357), on Windows | 81,219,031 | `BCE16FF4F78F232A` | 7 times, 13 modules: 2,424 blocks (30,537 instructions), 1,581 plans, 8,381 IOP blocks | 2 times, 1,924 pieces |
| Jak and Daxter's on Linux, inside WSL 2 | 81,219,031 | `BCE16FF4F78F232A` | 14 times, 27 modules: 2,344 blocks (26,513 instructions), 1,593 plans, 8,385 IOP blocks | 2 times, 1,928 pieces |

Where a session is drawn, the pictures along the way and the last picture
are the same in each pair. The first three had given the same on the build
the reader was given (85F40EF8A8DF), before its corrections. A gate says
that compiling beside a game changes nothing of its run; that the code
compiled was then used is in each run's own report (Gran Turismo 3's gate:
1.76% of the EE's cycles interpreted where 27.44% without; "Measured" has
the timed runs').

**With the menu's compile.** Killzone's again with "Compile new code" at
frames 5,350, 6,650 and 7,300 (`-compile-at`; compiled in 15.5, 32.0 and 8.3
s) in a run that compiles beside the game: 91,565,734 event tests,
`5F90D1A482F2F254`, the same run.

**A compile that fails.** Killzone's again with the folder's compiler taken
away as the run starts and given back once a compile has failed
(`fail102.ps1`): "not compiled beside the game: more_vu_part003.cpp: ...
clang-cl.exe could not be started", its code given back, and taken again
and compiled once the compiler was back: 482 plans and 241 IOP blocks in
all, as many as where nothing fails. The same run.

**What a session leaves** (`life102.ps1`: on copies of a folder, the session
run compiling beside the game and not, its record put into its folder, the
folder's compile after a session, the session again).

- **Killzone:** the session's record the same byte for byte, the folder's
  captures after it too, the C++ generated after it the same in all 121
  files, the session again taking nothing, what the first left in `work`
  gone after that start.
- **Ratchet & Clank 2, its recorded session whole (550 s) at the console's
  pace:** compiling beside the game, 10 compiles of hot blocks and 4 of all
  the code, 0.98% of the EE's cycles interpreted where 13.40% without. The
  record's micro code, IOP code and BIOS code are the same byte for byte.
  Its `capture.toml` has **3,241 block starts fewer** than the session
  without (18,802 where 22,043), and nothing else differs: a block that
  first runs when its code is in use compiled is not met as new, so where it
  begins is not written down, as ADR 0102 found for Gran Turismo 3 (18).
  After the compile after the session the C++ is the same in 137 of the 141
  files, and in the other four but for the comment over five functions,
  which says "from unclaimed code" where "from captured entry"; the modules
  are the same sizes; the session again interprets the same 152 EE cycles of
  162.4 G and takes nothing, both times.
- **That is ADR 0102's own, and its record had it wrong for this game.** The
  same check with ADR 0102's programs as committed: 3,715 block starts
  fewer, the same four files, the same comments. ADR 0102's record says
  Ratchet & Clank 2's record is "the same files byte for byte": that run was
  not held to the console's pace, and the level's compile was not over when
  it ended, so nothing compiled beside the game had run in it. Corrected
  there and in docs/execution-model.md. What the folder compiles from the
  record is the same code either way: the recompiler finds those places from
  the block starts the record has, as the compile beside the game did, or
  the blocks could not have run compiled.

**As a player gets it.** Gran Turismo 3's folder made from the disc alone,
started as its launcher starts it, in a window on the measurement's hidden
desktop, nothing pressed, 4,500 frames (`folder102.ps1`; nothing else
running). The first session: hot code taken at frames 151 (the IOP's 5,339
blocks), 631 and 871 (480 blocks of the EE's, 3,901 instructions, and 17
plans), all of the EE's code at frame 961 (101 pieces, 0.50 ms); the first
compile's five modules in use 0.7 to 7.1 s after their code was taken, the
module of all the code 15.7 s after; the notice shown once, at frame 300, in
the boot; 59.24 frames a second over the session where the console shows
60.00. Its compile after the session, 16 s. The second session: no code
interpreted, nothing taken, no notice, 59.23 frames a second. What the first
left in `work` (four folders, six modules, 11.2 MB) was gone after that
start.

**The menu's offer, photographed** (the same folder through `game.ps1
-Play`, Direct3D 12 so that the window photographs): in a first session
while the compile of all the code is under way, "Compile new code" is among
the menu's items; later in it, with every module in use, it is there again,
for what was met since and is under what a compile beside the game begins
for, as with ADR 0102; in a session where nothing is new it is not.

**The update of a folder, tried on copies.** A PS2Native folder made from
the tree, and the copies of three of the maintainer's folders that were
given ADR 0102's programs when theirs were (Jak 3, Killzone, Ratchet & Clank
2): each "Made with another build of PS2Native 0.15. Brought up to date",
what its game is made with as it was, nothing to compile and nothing to
link; 900 frames of a session of each the same at 18 of 18 fingerprints; the
memory cards as they were; asked again, up to date. And the gates again from
the copies whose loaded code is compiled from single blocks, as it is in
three of their folders until their next session (ADR 0102, "Their folders
given it"): Jak 3's the same run with it and without, 75,664,926 event
tests, `2EFBEDCB517A9404` (9 compiles of hot blocks, 3,480 of them; 8 of all
the code, 1,981 pieces; 1.32% of the EE's cycles interpreted where 42.67%
without), and Ratchet & Clank 2's, 572,124,233, `D3E991AB022AC474` (3 and 2
compiles; 0.10% where 2.17%).

**Read by another.** The change was given to a reader with what it has to
keep (the same run whatever is compiled and whenever it is put in use;
compiled code run only on the words it was made from; nothing long on the
CPU thread between two frames, and nothing that grows over a session of
hours; no data race; a compile that fails or is stopped leaving what it was
given) and not what the session thought of it. It read, and built and ran
nothing. It found nothing that breaks the same run, the words a block runs
on or the threads, and these, each corrected before the timings and the
checks above:

- **A hot block cut short where another begins could not run from a module
  of itself alone,** nor one that ends with a load: compiled code asked
  about it at every run, it was interpreted all the same, and it was never
  given again. Such a block is now given with the block it runs into.
- **The wait after a taking of nothing grew to 80 s,** as ADR 0102's does,
  and held back hot blocks, micro code and the IOP's code alike. Two seconds
  now, every time, for the first compile.
- **The notice could no longer be worked out:** its readings began anew at
  every module put in use.
- **A block was marked as new code where no executable's image is in use,**
  and would have been compiled for nothing.
- **A plan given back after its module was in use was compiled again.**
- **Blocks compiled by themselves were handed to an image of all the code
  only once,** though several such images may come: the list is kept until
  an image that has a block takes it over.
- **Smaller:** blocks counted as given that the overlay then left out; two
  lists that could grow without end where nothing takes from them; a block
  formed again at its address losing its mark; code a program writes anew
  and runs hot given at every writing (at most eight times now); the two
  takings in the same frame (a frame apart now); the counts after the
  machine is reset; the first compile at the priority the measurements run
  the game at (no priority now, "The design").

And those that are older than this step, left as they are ("The session's
choices").

**Read again by another,** as it was after those corrections and before it
was put to the maintainer: the same five things to keep, and the places
changed since the first reading named to it, to be read from scratch. It
found nothing that breaks the same run, the words a block runs on, the
threads (but for a race in an option that only checks use) or what a compile
that fails or is stopped leaves. What it found is about speed, and is left
for a step of its own, none of it corrected in the code:

- **An image of all the code takes a hot block from the image of blocks
  that ran it even where it cannot carry it out,** since an image is chosen
  by the words it holds: a block cut short where code given at an earlier
  taking begins is interpreted from then on. This record had said the
  opposite ("The session's choices", corrected). And a block such an image
  holds already is never given as hot.
- **What a module put in use costs afterwards grows with the images of
  blocks compiled by themselves:** each is on the lists of many pages and
  never leaves them, every module put in use empties the cache of what may
  be entered, and an address no image has a function at walks its page's
  list. The execution model had said that nothing grows with them
  (corrected). Two long sessions were run for it ("Measured"): in an hour
  of Jak 3 nothing grows; in Ratchet & Clank 2's 67 minutes the takings and
  the puttings in use do not, and what the CPU thread does in its last
  level is not settled.
- **Smaller:** a block an image asked about and none held leaves the list of
  those given by themselves; the choice spends its instructions on blocks
  that are then not given; a compile stopped from outside begins anew only
  the plan of the compile that was running; `ps2n-remake --more`, while it
  yields, can wait out the gap between two first compiles on a single
  compiler; a taking and a module put in use may still fall in one frame;
  the count of how often a place was given is never begun anew.
- **Documents and comments that said more than the code does,**
  `wizard/more.h` among them, which still had ADR 0102's order: corrected.

**The tests.** Three new unit tests of the choice of hot blocks
(`ps2n::hot::Choose`; the core's are 24 where 21), and the plans of the two
compiles among the host's (39 where 36, ADR 0102's test of the waiting for
the VU thread gone with it); the 81 `images-added` programs of ADR 0102 run
with this step's runtime. Every test passes, none skipped, none disabled:

| Tree | Tests |
|---|---|
| Windows, development | 1,883 |
| Windows, a release's | 1,965 |
| Linux inside WSL 2, development | 1,883 |
| Linux inside WSL 2, a release's | 1,964 |

**Linux, inside WSL 2 (Ubuntu 22.04).** The PS2Native folder made anew from
the tree; Jak and Daxter's session as a first session, on half the
processors, the compiles on two: the same run with and without (above). In
the run before the gate's, with VU1 on PCSX2's VU thread, the compile of all
the code it met was not over when the run ended, two minutes on; the 15
compiles of hot code were, the first module of each in use 6.2 s after it
was taken on average. And the game ended from outside while a compile ran
beside it: three seconds later none of that compile's five processes was
left.

**What the checks found besides.**

- **A link of the same objects gives one of two programs on this computer.**
  A change to the session's record was begun after the checks and taken out
  again unrun (below); the tree was then linked eight times from the same
  object files. Four times `ps2n-host.exe` came out as the timed build but
  for its time stamp (4 bytes), four times 124,019 bytes apart from it: a
  stretch of 190 KB of code near the end of the program, functions of
  PCSX2's and of the standard library that run seldom, laid out in another
  order. The tree was left with the first kind. A program's SHA-256 so names
  one link of it, not its code, in this record as in the earlier ones. Why
  the linker does it was not looked into.
- **Not changed: the block starts a session's record lacks.** Writing a
  block's start down where it first runs from code compiled beside the game
  would make the record the same file. It was begun, and taken out again
  before it ran: it changes nothing that is compiled, ADR 0102 has the same
  in the maintainer's folders, and the build that was timed and checked
  would have been another. Listed under "The session's choices".

## The session's choices, for the maintainer to decide otherwise

- **What is hot:** a block carried out two hundred times over since the
  counts began; nine tenths of what was interpreted; at most 1,000
  instructions to each processor of the compile (8,000 on the development
  computer: two seconds of compiling, and half a millisecond of the CPU
  thread to take); nothing where the blocks listed come to less than 0.5% of
  the EE's cycles.
- **When again:** two readings (a second) after the module before is in use,
  with no moment to settle; two seconds after a taking of nothing, every
  time, where ADR 0102 waited five seconds and longer each time (asking
  costs next to nothing now, and what there is to take changes from one
  second to the next).
- **Both compiles,** and not the hot blocks alone ("Why both").
- **No priority between the two,** but the second starting no compiler
  while the first runs.
- **What a taking of micro code or of the IOP's code is worth:** given back
  where nothing of the EE's is hot and that processor's interpreter is not
  what was worth a compile (a plan or two met in passing is not compiled by
  itself).
- **A block is given at most eight times** where another begins at its
  address again and again (a program that writes its code anew).
- **The profile of play counted again for the trial**
  (`build\measure\hot103\hot103.profdata`), the tree a release is made from
  built with it: the step adds two tests to the interpreter's block run. A
  release counts its own.
- **A session's record as ADR 0102 leaves it,** without the block starts
  first run from code compiled beside the game (Ratchet & Clank 2's recorded
  session: 3,241 of 22,043; with ADR 0102's programs 3,715). What a folder
  compiles from it is the same code ("Checked"). Writing them down at that
  first run would make the record the same file as without a compile beside
  the game: a test more where a block is first asked about, and the checks
  and timings again.
- **Left as they are,** each older than this step and said by the reader:
  `ps2n-remake --more` compiles for the game's first executable alone, so
  nothing is compiled beside a game while an executable it loads itself
  runs; the wizard's opening run reads VU1's plans every 60 frames without
  waiting for PCSX2's VU thread (`-progress-met`); what the EE's provider
  asks of the images in use passes over those added one by one, a
  hundredth of a microsecond each, and a session now adds more of them;
  and, by both readers' reading and not tried, a block cut short where code
  given at an earlier taking begins has no place to go on at in the image of
  all the code it comes in (ADR 0102's takings give what is new since the
  last), and is interpreted until the compile after the session. Being hot
  saves it only for a while: it is compiled by itself with the block it runs
  into and runs so, until that image of all the code comes, takes it for
  its words and cannot carry it out.
- **The second reader's points, left for a step of their own** ("Checked"
  lists them): each is about speed, or about what is left over in a rare
  case; none changes a run. Corrected now: four comments and the documents
  that said more than the code does.
- **Two corrections tried after the checks and not kept** ("What it costs
  after a level is compiled"): neither showed in three rounds, and each
  would have made the build another than the one checked. Their code and
  the profile of play counted for the second are kept with the measurements
  (`build\measure\hot103`).

## What was put to the maintainer, and their answers

What the record put to them, with the session's recommendation to each:

1. **Keep it, commit it to `main` and push?** On the development computer a
   new level costs the CPU thread half of what it cost over a level compiled
   beforehand, a fifth less work in its first 35 s; on the stand-in for a
   slower computer the level takes the time it takes compiled beforehand,
   where it took 15% more, with a third of the late frames. Against it:
   once a level is compiled the CPU thread works 0.9% more than with ADR
   0102 in Ratchet & Clank 2 (nothing in Jak 3), which was looked into and
   not found; over that game's whole session it worked 0.9% less. Nothing a
   module and the runtime share changes. The record of their folders' update
   to ADR 0102's commit, which has been in the working tree since, would be
   a commit of its own before it. Recommended: yes.
2. **Their folders** given that commit's programs, as they were given ADR
   0102's? Tried on copies of three of them: nothing to compile, nothing to
   link, each session checked the same ("Checked"). Recommended: yes.
3. **A release, 0.16, with both steps?** They answered "Not yet" to it
   before this step was begun. Every figure of both steps is from their
   recorded sessions run again on copies: no game has been played with
   either yet (the newest session in their folders is of 2026-12-17).
   Recommended: not yet; after they have played from their folders.
4. **A step of its own for what was found on the way and left?** The 0.9%
   after a level is compiled, first of all, with enough rounds to find it;
   what the second reader found, the image of all the code that takes a
   block it cannot carry out among it; `ps2n-remake --more` compiling for
   the executable that is running and not the game's first alone; the
   wizard's opening run waiting for PCSX2's VU thread before it reads VU1's
   plans; and why a link of the same objects gives one of two programs here.
   Each measured as this step was. Recommended: yes.

The report of 2026-12-25 asked it so, under "Questions":

> 1. **Keep it, commit to `main` and push?** Two commits: first the record
>    of yesterday's folder update, then this step. I recommend yes: the gain
>    where code is new is large, most of all on slower computers, and the
>    0.9% afterwards is small and stated in the record.
> 2. **Give your folders this commit's programs**, as yesterday? I recommend
>    yes.
> 3. **Release 0.16 with both steps?** I recommend not yet: play a session
>    or two from your folders first.
> 4. **A follow-up step** for what is left: the 0.9% (with more rounds), the
>    second reader's speed points, the two older defects the first reader
>    found, and the linker's two outcomes? I recommend yes.
> 5. […]

and ended: "Do you want me to commit this step to `main` in two commits and
push, then bring your eleven game folders and your PS2Native folders up to
that commit's programs, hold off on releasing 0.16, and start the follow-up
step?"

The maintainer's answer, the same day:

> 1. Yes
> 2. Yes
> 3. Not yet
> 4. Yes
> […]

How they are read:

- **Kept** (1): committed to `main` and pushed, in two commits. The first is
  the record of their folders' update to ADR 0102's commit, as it was
  written on 2026-12-24; the second this step, with its record and ADR
  0102's corrected sentence. It is kept with what it costs after a level is
  compiled, as "Measured" has it.
- **Their folders get it** (2): their PS2Native folders on both systems and
  their eleven game folders are given this commit's programs by the usual
  update (docs/development.md, "The maintainer's game folders brought up to
  date"), the version still 0.15.
- **No release yet** (3), as on 2026-12-24: none of a release's steps is
  begun, and 0.16 waits for their word.
- **A step of its own for what this one left** (4), begun the same day: the
  0.9% after a level is compiled first, with enough rounds to find it; the
  second reader's points ("Checked"); the two the first reader found that
  are older than this step, `ps2n-remake --more` compiling for the game's
  first executable alone and the wizard's opening run not waiting for
  PCSX2's VU thread; and the link that gives one of two programs. In the
  working tree only, measured on copies as this step was, and put to them
  before anything of it is committed.

## Their folders given it (2026-12-25)

After the commit (`6226757`), by the usual update (`update-games`;
`build\measure\update-games-103.log`). The trial on copies of three of their
folders had been made before they were asked ("Checked").

- **Their eleven game folders** (`build\kit\games`), the PS2Native folder
  made again from the commit, its runtime the tree's as it was put to them
  (SHA-256 E2CCDD3E54D2: the build that was timed but for the lines four
  comments moved): each "Made with another build of PS2Native 0.15. Brought
  up to date (PS2Native 0.15), what its game is made with as it was.";
  nothing to compile and nothing to link in any ("nothing new: the modules
  have all the sessions met"); 900 frames of a session of each of the ten
  that have one the session at 18 of 18 fingerprints (Resident Evil – Code:
  Veronica X has none); asked again, each up to date and no file of its
  root changed; every memory card the bytes it was. The six that count once
  more after their next session of three minutes still do.
- **Inside WSL:** the clone at the commit, its tree a release is made from
  built again, and `build/PS2Native` made again from it; no games there. Its
  runtime is built with Linux's profile of play as 0.15 has it, which lacks
  the counts of what the two steps change.
- **What they get:** the version shown is still 0.15. A game that meets new
  code has what it spends its time in compiled a second or two later, and
  the rest beside it as since ADR 0102's commit.
