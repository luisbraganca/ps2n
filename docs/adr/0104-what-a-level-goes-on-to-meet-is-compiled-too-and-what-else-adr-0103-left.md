# ADR 0104: What a level goes on to meet is compiled too, and what else ADR 0103 left

- Date: 2026-12-25
- Status: accepted. Worked on at the maintainer's word (their fourth answer
  to ADR 0103); built, checked and measured on copies; kept and committed at
  their word on 2026-12-26, their folders given it from the commit, no
  release yet, and nothing begun after it ("What was put to the maintainer,
  and their answers"). How it is done is the session's choice, listed near
  the end for the maintainer to decide otherwise.

## Context

ADR 0103, kept and committed on 2026-12-25 and in the maintainer's folders
since, left four things, as its record and its fourth question have them:

- **0.9% of the CPU thread** that the step cost against ADR 0102 once a
  level's code was compiled, in Ratchet & Clank 2 (+0.87% ± 0.17 over six
  rounds in turns), "looked into and not found".
- **The second reader's points,** ten of them, each about speed or about
  what is left over in a rare case: an image of all the code that takes a
  block it cannot carry out first among them.
- **Two things older than the step that its first reader said:** that
  `ps2n-remake --more` compiles for the game's first executable alone, and
  that the wizard's opening run reads VU1's plans without waiting for
  PCSX2's VU thread.
- **A link of the same objects that gives one of two programs** on the
  development computer.

## Decision

The report of 2026-12-25 asked, as its fourth question: "**A follow-up
step** for what is left: the 0.9% (with more rounds), the second reader's
speed points, the two older defects the first reader found, and the
linker's two outcomes? I recommend yes." The maintainer's answer, the same
day (ADR 0103, "What was put to the maintainer, and their answers", has all
of them):

> 4. Yes

How it is read: the four are looked into now, in the working tree only;
what is changed is built and measured on copies, as ADR 0103 was; and it is
put to them before anything of it is committed, released or given to their
folders.

## What was found

### The 0.9% is the build, not the step: how the dispatcher came out in it

ADR 0103's record has it that once a level's code is compiled the CPU
thread works 0.9% more than with ADR 0102, in Ratchet & Clank 2, "looked
into and not found". It was looked for where it could not be: in what the
step leaves in the machine. Compared part by part over the twelve rounds
there were, the difference is the same in every stretch of the settled
level, 0.4 to 1.1%, whatever the game does there; and against the level
compiled beforehand the same runtime works more only where its interpreter
is at work (below), and the same to a tenth of a percent where it is not.
So it is the runtime itself, with nothing new in the run.

Timed so: the folder compiled beforehand, nothing compiled during the run,
in turns, the CPU thread over the scene's 115 s. Six rounds of the first
four builds, then four rounds of the next five, then three of the last
four:

| Build | Source | Its profile of play | CPU thread | |
|---|---|---|---|---|
| ADR 0102's as committed (47EDC0B052F7) | `f6778a3` | `play102` | 36.434 s | |
| the commit's, in their folders (E2CCDD3E54D2) | `6226757` | `hot103` | 36.922 s | +1.34% ± 0.32 against ADR 0102's |
| the commit's source, its profile counted again (6848B909FE5C) | `6226757` | `hot105` | 36.589 s | +0.43% ± 0.10 against ADR 0102's; **0.91% ± 0.36 under the commit's** |
| the night's trial, the test in `Provider::Execute` (CAF4F915D107) | that, one line | `hot104` | 36.640 s | +0.57% ± 0.15 against ADR 0102's |
| the commit's again | | | 36.839 s | |
| the other link of the commit's objects (6ECECB65DBFE) | | | 36.843 s | +0.01% ± 0.17 against the commit's |
| this step's source as it was first timed (FBE4792B6BCA) | | `hot106` | 36.597 s | −0.66% ± 0.14 against the commit's |
| the same, its profile counted again (2B337613EEA2) | | `hot107` | 36.534 s | −0.83% ± 0.15 |
| the same, counted a third time (A4D7C8CA4855) | | `hot108` | 36.578 s | −0.71% ± 0.16 |
| this step's source later, linked by hand (78F778381592) | | `hot110` | 36.397 s | |
| the same objects, 320 bytes of filler before the hot part (8FA64958382D) | | | 36.423 s | +0.07% ± 0.22 against the one above |
| the same, 2,048 bytes (D610E626F71C) | | | 36.261 s | −0.37% ± 0.28 |
| the same, 3,776 bytes (6F6784AF83E3) | | | 36.425 s | +0.08% ± 0.34 |

- **The build in their folders is 0.7 to 0.9% slower in this game than
  every other build of the same or nearly the same source,** which are
  within 0.2% of each other in one sitting. Its own source built again,
  with the profile of play counted a second time, is one of them.
- **Nothing the compiler was told differs to speak of.** The two profiles
  are the same counts to 99.993% (`llvm-profdata overlap`: 229,671,559,596
  and 229,658,086,186 in all, the same 5,737 functions), and no function's
  counts were left unused in either build.
- **It is not where the code lies.** In the commit's two builds every
  function of the hot part with a public name has the same size and the
  same place among the others, 320 bytes apart (nine places in the
  seldom-run code before it differ in size, by 16 to 192 bytes). So this
  step's build was linked again with so many bytes of filler before its hot
  part, the last four rows: the same code 320, 2,048 or 3,776 bytes further
  on is as fast, as far as three rounds show.
- **It is other code, a few instructions of it.** The hot part of each
  build disassembled, every number taken out, and compared stretch by
  stretch (from each public symbol to the next; `hotfn.sh`): the commit's
  two builds differ in 126 and 149 lines of 825,000, in 6 of 166 stretches,
  the padding of each function to 16 bytes hiding it from their sizes. Two
  counts of one profile always do: the three builds of this step's source
  differ from one another in 6 and 7 stretches, and are equally fast.
- **One stretch is the commit's build's alone: the dispatcher's.** The
  29,353 instructions from `ps2n::ee::dispatch` to the next public symbol
  are the same, line for line, in the commit's source built again, in the
  three builds of this step's source and in its two later ones; in the
  commit's build two small blocks of that function, three instructions each
  and each ending in a jump back, lie in the other order. (The stretch that
  begins at `eventTest` has five forms in the seven builds and
  `iopEventTest`'s three, which do not go with their speed.) That those
  three instructions are the 0.9% is not proved, the compiler's choice not
  being one that can be forced to try it; it is the one difference in the
  code a game runs that the slow build has and none of the six others.
- **In Killzone the build in their folders is no slower** (its first fight
  compiled beforehand, three rounds: 19.295 s, and the three builds of this
  step's source +0.23% ± 0.53, −0.16% ± 0.24 and +0.06% ± 0.75).
- **The link's two outcomes are the same speed** (+0.01% ± 0.17).
- **What is left against ADR 0102's build, 0.4 to 0.6%,** is not told
  apart from the same thing: its side is one build, of a source whose
  dispatcher is other code.

So ADR 0103's sentence "After a level is compiled it costs 0.9% of the CPU
thread against ADR 0102" was a comparison of two builds, one of which came
out badly for this game. It is corrected there and in CLAUDE.md with this
step's record. What follows from it for how builds are made and compared is
in "The session's choices".

### What a level costs after it is compiled is what it goes on to meet

The level compiled beside the game costs the CPU thread 2.2 to 2.4% over the
same level compiled beforehand, with either step's programs (ADR 0103,
"Measured"). A trial's count says what that is: what the interpreter
carries out between two frames, block by block, and what holds each block
at the end (`build\measure\left104\trial`; never in the repository).
Ratchet & Clank 2's first level, the 45 s after its last module is in use
(frames 30,300 to 32,990; 13.2 thousand million cycles of the EE), with the
commit's rules:

| | Blocks | Instructions interpreted |
|---|---|---|
| New code that no compile was given: entered by the dispatcher where no image has a function | 567 | 24,131,686 |
| The same, asked about by a label: nobody's | 42 | 2,592,795 |
| Held by an image of all the code that cannot carry it out (cut short, no place after) | 26 | 20,048 |
| All | 635 | 26,744,529 |

- **99.9% of it is code the level met after its last taking,** a few dozen
  blocks at a time, each run 40 to 200 times a frame: 0.16 to 0.51% of the
  EE's cycles at every reading from frame 30,900 on, under the 1% that is
  worth a compile (`BesidePlan::kWorthEe`) and under the 0.5% a taking has to
  come to (`kHotWorth`). It was left for the compile after the session, and
  costs the CPU thread 1.1 to 1.8% in every stretch it runs in.
- **Where nothing is interpreted the level compiled beside the game costs
  what the one compiled beforehand costs** (frames 30,000 to 30,600 and 30,900
  to 31,200: −0.03%, +0.01% and +0.06%, each ± 0.3 to 0.6 over seven rounds).
  Nothing else of the state costs: 2,794 compiled functions entered in an
  image of blocks in those 45 s (one place) where 2.7 million in the images
  of all the code; 328,086 calls passed on from one image to another; 3
  images on a page on average, 8 at most, with 18 in use.
- **The second reader's first point costs next to nothing here:** 26 blocks,
  0.07% of what is interpreted.

Two things the looking taught on the way:

- **A window for the settled state begins after the last module is in
  use.** The first count's window began at frame 28,200, two seconds before
  the level's first image of all its code came: 10.8 million compiled
  functions entered in images of blocks, at places whose block an image of
  all the code holds, looked like a route never corrected. They were all of
  those two seconds; looked at closely at the window's end, each block's
  holder, each image's table and the cache were as they should be.
- **Code run from images of blocks is slow while it lasts.** A rule tried
  first, the threshold lowered at all times, had the level's first image of
  all its code in use 43.0 s after its taking where 36.4 s (that compile
  starts no compiler while one that comes first runs), and the CPU thread
  worked 6% more in the stretch before it came: an image of blocks is
  entered through the dispatcher at every block.

## What was changed

No change to the recompiler, to what a module and the runtime share (the
module version stays 9), or to how a block is told to compiled code
(`BlockStartAsked`, `Identify` and `CompiledCodeCanRun` are as they were).

**What a level goes on to meet is compiled first too** (`host/beside_plan.h`,
`host/compile_beside.cpp`). The compile that comes first (ADR 0103) begins
where an interpreter carries out 1% of the EE's cycles; what a level meets
after its code is compiled stays under that at every reading. So there is a
lesser measure, `kWorthEeLater`, a tenth of the first (0.1% of the EE's
cycles), with these rules:

- **Only while no compile of all the code met runs or is owed**
  (`BesidePlan::Read`'s `other_idle`, `Later()`). While one runs, the first
  measure holds: that compile brings such code itself, and every compile
  that comes first holds it back.
- **What is given by it has to come to a tenth of what it has to otherwise**
  (`kHotWorthLater`, 0.05% of the EE's cycles since the counts began;
  `HotWorth()`): the same part of what is worth a compile.
- **No compile of all the code is owed after such a compile**
  (`Lane::later`). After blocks compiled first by the first measure, all of
  the code they are of follows, and its image takes them over (ADR 0103).
  Here it would compile everything met since, most of which runs seldom,
  for a few dozen blocks. Tried in turns ("Measured"), it gained less than
  the rule without it in Ratchet & Clank 2 and nothing in Jak 3. The blocks
  stay in their image of blocks, entered through the dispatcher.
- **Which measure a taking is of goes by what it holds, not by the reading
  it fell due at** (`BesidePlan::LesserTaking`): blocks that hold as much
  of the EE's cycles since the counts began as the first measure asks of a
  taking (0.5%, `kHotWorth`) are that measure's, and all of their code
  follows. Found by this step's own check in a window ("Checked"): in Gran
  Turismo 3's first minute a burst of new code, 16% of the EE's cycles for
  half a second, was over before the moment to settle had passed; the
  reading the compile fell due at was under 1%, the lesser measure's, and
  the 1,081 blocks of the three takings after it, the menu's hot code, were
  left in images of blocks with nothing to follow. ADR 0103's rule lets
  such a burst pass and compiles none of it.
- One that is owed and will not come, that kind of compile having given up
  after three failures, holds nothing back (`BesidePlan::Idle`).
- `Owe()` no longer waits out a taking of nothing: the wait after such a
  taking, up to 80 s, was for something to take, and there is something.

**What is owed stays owed** (`host/compile_beside.cpp`). Blocks compiled by
themselves by the first measure run from an image of blocks until the image
of all their code comes, 6% dearer for the CPU thread while that lasts
("What was found"); two ways were left by which it never came unless 1% was
interpreted again. A compile of all the code that fails is now owed again,
after the time a failure leaves. And where the game stops both compiles to
compile at the menu (`Stop()`), one of all the code that was under way or
owed, or blocks that were being compiled by the first measure, are owed
again when the game goes on, unless the menu's compile put its modules in
place (`Replaced()`): it may be given up, fail, or find nothing. The first
is as old as ADR 0103; the second it had for a compile under way, and this
step's own correction of A5, below, had widened it to one that was owed.

**The test for code brought for VU1 is in the vector units' run itself**
(`runtime/vu_interp.cpp`, `Provider::Execute`): one flag asked of VU1's runs
alone, where ADR 0103 called a function at every run of either unit so that
`Execute`'s profile counts stayed. Last night's trial of it showed no gain
in three rounds against ADR 0102's build, and none shows against a build
without it now either (+0.14% ± 0.21): two builds are further apart than
what it can save. It is kept by reasoning, being never more work than the
call, in a function that is a seventh of what the CPU thread does for
Ratchet & Clank 2 (1,738 of 11,905 samples, the game running VU0 2.2
million times a second). The profile of play is counted again for it.

**The second reader's points and the two older things:** as their sections
below have them. In `runtime/ee_provider.cpp` (`AddImages`, `TakeHot`,
`AgeHotTimes`, `FollowersFormed`, `PlacesAfter`; `blocks::kNotAlone` in
`runtime/rec_blocks.h`), `runtime/overlays.cpp` (`OfBlocks`),
`runtime/vu_interp.cpp` (`PlansMade`), `host/compile_beside.cpp` (`FrameOf`,
`Frame`, `StopLane`), `host/main.cpp` (`s_swapped_mutex`; `-progress-met`)
and `wizard/more.cpp` (`RunAll`).

**The run's report says how many of the images added are in use** when the
run ends (`ee::GetAddedImages`; none after a compile at the menu, which puts
its own in their place): how many of them are of blocks compiled by
themselves, and how many share a page of 4 KB, on average and at most; and
how many of the takings that came first were of blocks taken by the lesser
measure. What the second reader's A2 asks about is read off any run from
now on.

## The second reader's points

Each as ADR 0103's "Checked" lists it, with what was done. A reader given
this step's changes before anything was built ("Checked") corrected several
of them again.

| | The point | What was done |
|---|---|---|
| A1 | An image of all the code takes a hot block from the image of blocks that ran it even where it cannot run it | Left as it is, with its size: 26 blocks and 20,048 instructions in 45 s of the settled level, 0.07% of what is interpreted there. A correction was tried (a block released only to an image that can carry it out) and taken out: it hashed the words of some 3,000 blocks at one frame's end when a level's image comes, and the rule that hands a block to the image found in memory later undid it |
| A2 | What a module put in use costs afterwards grows with the images of blocks | Measured, and left: at the end of Ratchet & Clank 2's whole session of 67 minutes, the game whose every level loads at the same addresses, 69 images are in use beside the folder's, 48 of them of blocks, 9.3 on a page of 4 KB that has any and 27 at most, and the CPU thread's work against the commit's is the same in the session's last five minutes as in its first ("Measured"); a module put in use takes 0.33 ms at the longest. An hour of Jak 3: 106 images, 33 of blocks, 2.3 on a page, 42 at most, nothing growing. The run's report says these from now on |
| A3 | `s_hot_given` drops a block that an image asked about and none held | Corrected: such a block stays listed, for the image of all its code that comes after (`ee::AddImages`) |
| A4 | `Choose` spends its instructions on blocks that are then not given, and a giving is counted before the overlay keeps the block | Corrected: a block that would not be given is not listed for the choice and counts for nothing, where its place was given eight times or it was cut short and what follows it is not formed (`TakeHot`, `FollowersFormed`); a giving is counted where the block was given; one the overlay leaves out, and one that needs a place after it in such a block, is left out, marked and not listed again (`blocks::kNotAlone`, `PlacesAfter`), the overlay made of the others. What follows a load that ends a block is still looked for only once the block is chosen: asked of every listed block it doubled a taking's time (0.72 ms where 0.41) |
| A5 | `Stop()` begins a lane's plan anew only where that lane was compiling | Corrected: both plans begin as a session does (`StopLane`), but for what was loaded and what failed, and but for a compile of all the code that was owed ("What is owed stays owed") |
| A6 | `ps2n-remake --more` waits without limit for a single compiler while it yields | Corrected, and more than was said: a single compiler was waited for without end whenever it was the only one left running, though others were to be started, so that two at a time ran in pairs. Now 20 ms at a time while another is to be started (`RunAll`) |
| A7 | The frame between the two takings does not keep a taking and a putting in use apart | Corrected: one taking or one module put in use at a frame's end, over both compiles (`compile_beside::Frame`); and the two lanes are asked in a fixed order, where the code left it to the compiler. (What a compile that failed took is given back at the frame its end is noted, whatever else is done there.) |
| A8 | `LoadMoreModule` reads `s_swapped_modules` on a lane's thread while `-swap-modules` writes it | Corrected: under a lock (`s_swapped_mutex`) |
| A9 | `s_hot_times` is a run's, never begun anew | Corrected: halved for every 2^37 cycles of the EE that passed (eight minutes of play), and begun anew where the machine is (`AgeHotTimes`). A session whose levels load at the same addresses would otherwise stop being given its hot code first after the eighth. The price: code a program writes anew at one address and runs hot each time, which ADR 0103 gave eight times in a run, is now given eight times and then four more in every eight minutes, each a compile of a few blocks and a module that stays. No game tried does that |
| A10 | `OfBlocks` pushes a word it did not read | Corrected |

## The two older things

- **`ps2n-remake --more` and the game's first executable: nothing to
  change.** A folder has one executable's image chosen by PCSX2's CRC, the
  disc's boot executable's; the others are images of executables the game
  loads itself, tied to the boot executable's CRC and put in use when memory
  holds their code, PCSX2's CRC staying the boot's
  ([ADR 0026](0026-a-second-game-and-games-of-several-executables.md): Agent
  Under Fire loads them through the IOP). Code met outside them while one of
  them runs is taken and compiled beside the game as any: the images added
  are held to the CRC of the image in use, which is the boot executable's.
  So the first reader's sentence, "where an executable with another CRC
  runs, nothing compiled beside the game is put in use", names a case a
  folder the wizard made does not have. What is not compiled beside the game
  is a block that begins inside a loaded executable's own code where its
  compiled code cannot be entered: 1 block start in Agent Under Fire's first
  session, none in Killzone's. And a program the BIOS's `LoadExecPS2` starts,
  which does change PCSX2's CRC, has no compiled code of any kind in a
  folder, and nothing of it is captured: older than both steps, and no game
  tried shows it.
- **The opening run and PCSX2's VU thread: no race as the wizard runs it,
  and the count made safe for any run.** `-progress-met` asked
  `vu::Plans(1)`, which walks VU1's table of plans, on the CPU thread. The
  wizard's opening run has VU1 on the CPU thread (docs/development.md), so
  nothing else adds to that table there. In a run with PCSX2's VU thread on
  it would have been read while that thread adds to it. It now asks a count
  kept beside the plans (`vu::PlansMade`, counted where every new plan
  passes, `NoteMade`).

## The link that gives one of two programs

Found: it is the linker's, and it changes nothing that runs in a game.

- **Seen** (`build\measure\left104\link104.ps1`: the tree's objects linked
  again by hand, with the tree's own response file and options; LLD 22.1.3,
  as Visual Studio brings it): 19 links gave one of two programs, 124,108
  bytes apart, the same two whether the linker ran on one thread
  (`/threads:1`: four of one, one of the other) or folded no identical
  functions (`/opt:noicf`: three and two). **With the call-graph sort
  switched off (`/call-graph-profile-sort:no`), 17 links of 17 gave one
  program,** which is another layout altogether.
- **What moves** (a map of each kind, `/map`): four functions that lie
  before a stretch of 122 KB of `.text$unlikely` in one program and after it
  in the other, the 402 functions of the stretch 2,048 bytes higher or lower
  with them. The four are PCSX2's: its IOP recompiler and its EE recompiler
  each have a `static void recReserve()` and a `static void recReserveRAM()`
  (`pcsx2/x86/iR3000A.cpp`, `pcsx2/x86/ix86-32/iR5900.cpp`), four pieces of
  code under two names.
- **Why** (the linker's source at the commit its version names,
  `lld/COFF/CallGraphSort.cpp` and `Writer.cpp`): with a profile, the linker
  sorts the code by who calls whom. `computeCallGraphProfileOrder` gives
  every piece of code its place, in a table keyed by the piece's address in
  the linker's own memory; `Writer::sortSections` walks that table and
  writes each place down under the piece's symbol's *name*
  (`ctx.config.order[sym->getName()] = it.second;`), and the pieces are then
  sorted by the place found under their name. Two pieces under one name
  both get the place of whichever the walk came to last, and the walk's
  order follows where the linker's memory lies, which changes from one run
  to the next. Everything else on the way is in the order of the input.
- **So a program without a profile is always the same link** (stock PCSX2's
  releases, built without one, have no such sort), and PS2Native's has two,
  through code a compiled game never runs: PCSX2's recompilers reserving
  their memory, counted in the profile because the core reserves both when
  it starts, whatever then runs the processors (`VMManager.cpp`).
- **The two are the same speed** ("What was found": +0.01% ± 0.17), as they
  would be: what differs is where seldom-run code lies.
- **Nothing is changed for it.** Switching the sort off would put all the
  code elsewhere, for nothing gained in play; renaming the four functions
  would be a change to PCSX2's code carried for the sake of a hash. As ADR
  0103 has it, a program's SHA-256 names a link and not its code, and a tree
  built again is held to a kept copy by its differing bytes. The defect is
  the linker's, LLVM's to correct; whether to tell them is the maintainer's
  (the walk is in `Writer::sortSections`, and any two static functions of
  one name that both have counts show it).


## Measured

On the development computer, on copies, as ADR 0103 was (`build\measure\left104`,
with ADR 0102's scenes and folders in `build\measure\play102`;
`notes104.md` has every run). A scene is a part of one of the maintainer's
sessions run again from a new player's folder, drawn with Vulkan at three
times the PS2's resolution, VU1 on PCSX2's VU thread, held to the console's
pace. Sides are run in turns; ± is the standard error of the per-round
differences. The builds of one source, and the same code with its hot part
moved, are in "What was found".

**The rule, timed against itself.** One binary, the rule set for a run by a
variable (a trial's switch, since taken out): the lesser measure off, which
is ADR 0103's rule; on; and on with a compile of all the code owed after
each such compile. Ratchet & Clank 2's first level, four rounds, the CPU
thread:

| | The scene (115 s) | Its first 35 s | The next 35 s | Its last 45 s |
|---|---|---|---|---|
| off | 40.463 s | 13.780 s | 11.478 s | 15.206 s |
| on | 40.243 s | 13.742 s | 11.401 s | 15.099 s |
| on, against off | −0.54% ± 0.22 | −0.27% ± 0.21 | −0.66% ± 0.43 | −0.70% ± 0.27 |
| on and owing, against off | −0.14% ± 0.22 | −0.19% ± 0.26 | −0.00% ± 0.37 | −0.19% ± 0.27 |

- **In the last 45 s, by stretches of 300 frames** (on against off): −0.69,
  +1.45, −0.71, +0.06, −2.04, −0.97, −1.16, −1.32, −0.43 (± 0.2 to 1.2).
  The rule's two compiles there are of 28 and of 40 to 79 blocks (frames
  30,691 and 31,351). The stretch a compile runs in costs the CPU thread
  1.5% more; the stretches after the second one 1.2% less on average.
- **What is interpreted there:** 0.04% of the EE's cycles in every stretch
  after the second of them, where 0.13 to 0.51% (one round's readings).
- **Compiles in the scene:** 9 that come first where 8 (18 modules where 15,
  3,076 blocks where 3,450: fewer blocks, the first measure's compiles being
  left sooner), and 2 of all the code where 4.
- **Jak 3's first session,** three rounds, the scene's 295 s: the CPU
  thread 104.090 s off and 104.038 s on (−0.05% ± 0.04; +0.04% ± 0.09 on and
  owing, with the VU thread +1.20% ± 0.63 and the GS thread +0.66% ± 0.25);
  12 compiles that come first where 7 (22 modules where 12, 716 blocks
  where 465, 1.9 MB where 1.7), the same 7 of all the code; 0.09% of the
  EE's cycles interpreted where 0.13%. In a game that meets new code all
  along, the rule costs nothing that shows and gains nothing that shows.

That was the rule before a taking was held to the first measure by what it
holds ("What was changed"); in these two scenes that makes no taking
another kind's (the build below has the same compiles in the first: 9 or 10
that come first, 2 to 4 of them by the lesser measure, of 28 to 98 blocks,
and 2 or 3 of all the code).

**The build that is put to the maintainer against the commit's,** which
their folders have: two builds, so that what a build is worth is in it
too. Ratchet & Clank 2's first level, three rounds, the CPU thread:

| | The scene | Its first 35 s | The next 35 s | Its last 45 s |
|---|---|---|---|---|
| the commit's, compiling beside the game | 40.735 s | 13.862 s | 11.557 s | 15.317 s |
| this build, compiling beside the game | 40.430 s | 13.827 s | 11.442 s | 15.161 s |
| this build against the commit's | **−0.75% ± 0.20** | −0.25% ± 0.57 | −0.99% ± 0.34 | −1.02% ± 0.38 |
| the commit's, compiled beforehand | 36.685 s | 10.483 s | 11.157 s | 15.045 s |
| this build, compiled beforehand | 36.384 s | 10.372 s | 11.069 s | 14.943 s |
| this build against the commit's | **−0.82% ± 0.25** | −1.06% ± 0.15 | −0.79% ± 0.34 | −0.67% ± 0.29 |
| a new level over one compiled beforehand, the commit's | +11.04% ± 0.47 | +32.2% | +3.58% ± 0.23 | +1.81% ± 0.48 |
| the same, this build | +11.12% ± 0.29 | +33.3% | +3.37% ± 0.29 | +1.46% ± 0.43 |

- **What their folders would get in this game is 0.75% less work for the
  CPU thread over a new level, and 0.8% less once it is compiled,** most of
  it the build: the commit's is the one that came out badly ("What was
  found"). In the level's first 35 s, where the interpreter and the
  compiles are at work, the two are the same.
- **The lesser measure by itself shows here as 0.2 to 0.35 points less** of
  what the settled level costs over one compiled beforehand, inside what
  three rounds of four sides can tell; the table above, one binary, is the
  measure of it.
- **The VU and GS threads** are as they were (−0.62% ± 0.73, −0.15% ±
  0.24); late frames 42, 41, 41 with the commit's programs and 52, 45, 33
  with this build (68, 100, 72 and 71, 75, 58 compiled beforehand): no
  difference that shows, as ADR 0103 found of them.
- **The takings and the puttings in use take what they took:** 1.6 to 2.0
  ms of the CPU thread in the scene with the commit's programs, 0.46 ms at
  the longest; 1.9 to 2.3 ms with this build, which takes once or twice
  more, 0.48 ms at the longest; a module put in use 0.64 ms at the longest
  (0.52). The notice was due in no run of either. At the scene's end this
  build has 11 or 12 images in use beside the folder's, 9 or 10 of them of
  blocks, 2.6 to 3.1 on a page of 4 KB that has any, 7 to 9 at most.
- **With everything on the efficiency cores,** the stand-in for a slower
  computer, two rounds: the scene 118.25 and 118.32 s where 119.10 and
  118.50 s (117.6 s compiled beforehand, ADR 0103), the CPU thread −1.1% ±
  0.9, late frames 1,298 and 1,181 where 1,343 and 1,387. The compilers
  started one as soon as another ends (A6) change nothing for the worse
  there.
- **Killzone's first fight,** whose new code is micro code: compiling
  beside the game, six rounds, the CPU thread +0.22% ± 0.32 with this build
  (19.42 s where 19.40); from the folder compiled beforehand, four rounds,
  +0.53% ± 0.38. No difference that those rounds show: the commit's build,
  slow in Ratchet & Clank 2, is no slower here.

**Whole sessions.** What the scenes cannot show: whether anything grows
with a session's compiles, the images of blocks the lesser measure leaves
among them (the second reader's A2).

- **Ratchet & Clank 2's recorded session of 67 minutes, alone, with this
  build,** held to the night's run of the commit's code alone (another
  sitting, as ADR 0103 has it): the CPU thread 1,196.1 s where 1,200.6
  (−0.37%), the VU thread +0.52%, the GS thread +0.01%. By five minutes of
  play: +0.22, −0.07, −0.46, −0.70, −0.62, −0.79, −0.49, −0.39, +0.30,
  −0.36, −0.92, −0.34, −0.26, +0.25%. **Nothing grows, and nothing rises at
  the session's end.** 50 compiles that came first where 34, 19 of them
  takings by the lesser measure, and 18 of all the code where 23; 0.45% of
  the EE's cycles interpreted where 0.47%: as much at each level's start
  (1.80% where 1.85% in those five minutes, 1.77 where 1.78, 1.64 where
  1.72) and half as much between them (0.014% where 0.026, 0.030 where
  0.055, 0.051 where 0.127, 0.028 where 0.050). At the end 69 images in use
  beside the folder's, 48 of them of blocks, 9.3 on a page of 4 KB that has
  any, 27 at most. The notice due at no time. Late frames 3,170 where
  3,011, none of them more often at a taking or a putting in use than
  anywhere.
- **An hour of Jak 3's second session, the commit's programs and this
  build's at the same time** (four games at once on the computer, each in a
  folder of its own): the CPU thread 1,546.5 s where 1,548.2 (−0.11%), VU
  −0.26%, GS −0.60%; by five minutes between −1.03% and +0.57%, nothing
  growing. 33 compiles that came first where 13, 25 of them by the lesser
  measure, and 7 of all the code where 12: 27.0 MB of modules where 33.4,
  code interpreted in 1,334 half seconds where 2,105, 0.11% of the EE's
  cycles where 0.14%. 106 images in use at the end, 33 of them of blocks,
  2.3 on a page, 42 at most. The notice due in neither. (Late frames 398
  where 108, spread evenly over the hour and none at a taking or a putting
  in use: with four games at once that is the cores a run was given. Alone,
  the rule on and off in one binary, Jak 3's first session had 167, 178
  and 185 where 168, 173 and 180.)
- **Ratchet & Clank 2's session was run so too, both builds at once, and
  that pair is no measure of the builds:** the CPU thread 1,252.1 s with
  this build where 1,223.7 (+2.32%), 0.76% of the EE's cycles interpreted
  where 0.54%. The two runs reach each level 20 s apart and compile on the
  same eight cores, the commit's first every time: this build's modules
  were in use 5.7 to 10.2 s after their takings at the first level where
  the commit's 3.1 to 7.3 s (1.4 to 3.4 s for either alone), and at frame
  27,300 it still interpreted 25.6% where the commit's 3.0% (alone: 1.45%
  and 1.44%). The difference is there before the lesser measure first acts,
  at frame 69,271. It is what running second among four games costs, and
  why the session was then run alone.



## Checked

As ADR 0102 and ADR 0103 were, with their scripts (`build\measure\play102`;
`ctest` runs no compile beside a game) and this step's
(`build\measure\left104`: `final104.ps1` runs them by parts, `notes104.md`
has each). The step was built four times, each build after a correction;
every check below is of the last (`ps2n-host` A403F1FF3B98, the profile of
play counted on its source), and the earlier builds' checks, which passed
too, are in the notes.

- **Read by another twice.** A reader given the first form of the change,
  before anything was built: the wait in `RunAll` worked out in the wrong
  place; a correction of A1 that the rule for a block found in memory later
  undid, and that hashed thousands of blocks at one frame's end (taken out,
  A1 left with its size); the lesser measure decided by the EE's part alone
  where another processor's part had made the compile due; a compile owed
  for ever by a kind that had given up; blocks the overlay leaves out
  listed without end; the counts of givings begun anew only sometimes. A
  second reader, given it as it was after those corrections and the first
  timings: nothing against a run, a thread or a compile that fails; that a
  compile which was owed is forgotten where the menu's compile brings
  nothing ("What is owed stays owed"); that A9 makes ADR 0103's bound of
  eight givings eight and four more every eight minutes (kept, and said);
  that a block is still given by itself where the overlay leaves out the one
  it needs after it (corrected); that the rules in `compile_beside.cpp` are
  held by no test (`BesidePlan::Idle` and `LesserTaking` are, now; 46 tests
  in the host's suite where 39); and ten wordings, each corrected.
- **What the check in a window found,** after both readers, the gates and
  the first timings: the lesser measure's flaw ("What was changed": a burst
  of new code taken as a level's tail, 1,081 blocks of Gran Turismo 3's
  menu with no compile of all the code to follow). And the run's report,
  read for Killzone: its new count called compiles of micro code "by the
  lesser measure". Both corrected, the build made again, and everything
  below run on that.
- **The same run with it and without, at every event test** (VU1 on the
  CPU thread, the run's fingerprint at every event test and the pictures'
  along the way): Killzone to frame 9,300 (64 lines, 91,565,734 event
  tests, `5F90D1A482F2F254`), Ratchet & Clank 2 to 33,000 (112 lines,
  572,124,233, `D3E991AB022AC474`), Jak 3 to 27,300 (94 lines, 75,664,926,
  `2EFBEDCB517A9404`); Gran Turismo 3 (`1F9CFD343CC7C5DA`), Agent Under Fire
  (`3D75AF0B421084FD`) and Jak and Daxter (`BCE16FF4F78F232A`) from the
  disc alone; Jak and Daxter inside WSL too. The fingerprints are ADR
  0102's and ADR 0103's.
- **With the menu's compile in between:** Killzone, three times, as
  before; and, new with this step, Jak 3, twice, both kinds of compile at
  work each time and stopped for it. The same runs.
- **With a compile that fails:** Killzone's first, of micro code, as
  before; and, new, **a compile of all the code, in Jak 3**
  (`failwhole104.ps1`): the folder's compiler taken away while that compile
  is under way and given back when it has ended. What it had taken is given
  back, it is owed again, taken again a minute later and in use 48 s after
  that; the run is the run without.
- **From the copies whose loaded code is compiled from single blocks,** the
  state three of the maintainer's folders are in until their next session:
  Jak 3 and Ratchet & Clank 2, the same runs.
- **Every test of the four trees:** 1,965 in the Windows tree a release is
  made from and 1,883 in the development tree, 1,964 and 1,883 inside WSL;
  none failed, none skipped, none disabled, the 81 `images-added` among
  them in each, the tools' unit suites 4 of 4 in each. (The Linux tree a
  release is made from refused to build at first: Ubuntu's own update had
  replaced system headers under its precompiled headers that afternoon.
  Those deleted, it built; docs/development.md has it.)
- **What a session leaves compiles to the same code.** Killzone: the
  session's record the same byte for byte with and without, the generated
  C++ the same in all 121 files. Ratchet & Clank 2 held to the console's
  pace, alone on the computer: its record 3,068 block starts shorter with
  (blocks that first ran compiled, as ADR 0103 has it), the generated C++
  the same in 137 of the 141 files and one or two comments apart in the
  other four, the modules the same sizes; the session again takes nothing,
  and what the first compiled beside itself is gone at that start.
- **The update of a folder,** on copies of three of the maintainer's, from
  a PS2Native folder made from the tree: each brought up to date with
  nothing to compile, 900 frames of a session of each at 18 of 18
  fingerprints, asked again "Up to date.", every memory card the bytes it
  was. Tried from ADR 0103's programs, which their folders have, with this
  step's second build, and again with the last.
- **In a window** (Gran Turismo 3 from the disc alone, as its launcher
  starts it): a first session and the one after, in which nothing is new
  and nothing is taken; the menu photographed, "Compile new code" there in
  the first session and not in the second.
- **Inside WSL:** the Linux folder made from the tree, a game made by its
  wizard, the gate above, and a game killed while it compiles leaving no
  process of the compile.
- **Not checked:** a compile at the menu given up while a compile of all
  the code is owed (the owing is the same call as after the compile that
  fails, which is checked; no script stops the menu's compile halfway);
  Linux beyond its tests and the one gate; a processor with two fast cores
  and slower ones, which gets no compile beside the game (ADR 0102).



## The session's choices, for the maintainer to decide otherwise

- **The lesser measure:** a tenth of the first, 0.1% of the EE's cycles for
  a compile to be due and 0.05% for what it is given; the moment to settle
  and the times apart as the first measure has them.
- **Only while no compile of all the code runs or is owed, nothing owed
  after it, and a taking held to the first measure by what it holds** (0.5%
  of the EE's cycles since the counts began): the first two from what was
  timed, the third from the check that found it wanting.
- **What is owed stays owed** after a compile of all the code that fails
  and after a compile at the menu that brings nothing: by reasoning, and
  held by the two checks added for it ("Checked").
- **The test in `Provider::Execute` kept by reasoning,** though no timing
  shows it; the profile of play counted again for it.
- **A1 left as it is,** on its size (0.07% of what is interpreted in a
  settled level). A correction that asks of every image what it can carry
  out, where a block is decided, would change `Identify` and
  `BlockStartAsked`, which every block of every game goes through once.
- **A2 answered by measuring,** and a line of the run's report to measure it
  by from now on.
- **The counts of givings halved for every eight minutes of play** (A9),
  which lets code written anew without end be given four times in every
  eight minutes where ADR 0103 gave it eight times in a run: begun anew at
  every level instead, such a program would be given without end; left as
  it was, a session of many levels stops being given its hot code first.
- **One taking or one module a frame** (A7), the compiles that come first
  before the others.
- **How builds are compared and chosen** (docs/development.md, "The runtime
  itself"): a difference under 1% between two builds is settled by one
  program with a switch, or by several builds of each side; a build that is
  to go to the maintainer's folders or into a release is timed in turns
  against the one it replaces, from a folder compiled beforehand, and built
  again from another count of the profile where it is slower with nothing
  in its source to say why. This step's build was so timed ("Measured"),
  and its dispatcher is the common form. Nothing is done to hold the
  dispatcher's blocks where they are fast: what would (the branch that
  leads to them told to the compiler, the function held to an alignment as
  ADR 0077 held the vector units' interpreter) is a step of its own, with a
  timing of its own.
- **The link's two outcomes left as they are:** the same speed, the
  linker's to correct, and a program is held to a kept copy by its
  differing bytes as before.
- **The trial's count and its switches are in no source file:** they are
  kept with the measurements (`build\measure\left104\trial`), and so are
  the scripts that compare two builds (`hotfn.sh`, `pad104.ps1`,
  `link104.ps1`).


## What was put to the maintainer, and their answers

What the record put to them, with the session's recommendation to each:

1. **Keep it, commit it to `main` and push?** What a level goes on to meet
   compiled too, what is owed kept owed, the second reader's points, the
   count for the opening run, and the records of what the 0.9% and the
   link's two programs are. The record of their folders' update to ADR
   0103's commit, in the working tree since, would be a commit of its own
   before it. Recommended: yes.
2. **Their folders** given that commit's programs? In Ratchet & Clank 2
   the CPU thread works 0.75% ± 0.20 less over a new level and 0.82% ± 0.25
   less in one compiled beforehand than with what they have, most of it
   because the build they have is the one that came out badly; Killzone and
   Jak 3 are the same. Tried on copies of three of their folders, and from
   copies whose loaded code is compiled from single blocks ("Checked").
   Recommended: yes.
3. **A release, 0.16,** with the three steps? They answered "Not yet" to it
   twice. No game has been played with any of the three yet. Recommended:
   not yet; after they have played from their folders.
4. **What comes after?** Three things this step saw and did not do, each a
   step of its own, measured first:
   - **The vector units' run in Ratchet & Clank 2.** The function that
     carries out a run of a vector unit, with what is inlined into it, is a
     seventh of what the CPU thread does for that game, which runs VU0 2.2
     million times a second: how much of that is the fixed cost of a run is
     not known.
   - **The dispatcher held where it is fast,** so that a build no longer
     comes out 0.9% slower in that game by a compiler's choice between two
     blocks: small, and it makes every later timing cleaner.
   - **The images of blocks dropped from their pages** once an image of all
     their code holds every block of theirs (A2): it costs nothing that a
     session shows today.

   Recommended: the first, with the second beside it; or nothing until they
   have played.

The report of 2026-12-26 asked it so, under "Questions":

> 1. **Keep it, commit to `main` and push?** Two commits: first the record
>    of your folders' update to ADR 0103's commit, then ADR 0104. Pushing
>    `main` publishes the website. I recommend yes.
> 2. **Give your folders that commit's programs?** They now hold the one
>    build that came out badly for Ratchet & Clank 2. I recommend yes.
> 3. **Release 0.16 with the three steps?** I recommend not yet, until you
>    have played from your folders.
> 4. **What comes after?** Each would be measured first.
>    - (a) The vector units' run in Ratchet & Clank 2, which is a seventh of
>      the CPU thread's work there.
>    - (b) Holding the dispatcher where it is fast, so a build no longer
>      comes out 0.9% slower by chance.
>    - (c) Nothing until you have played.
>
>    I recommend (a) with (b) beside it.
> 5. […]

and ended: "Do you want me to commit ADR 0104 to `main` in two commits and
push them to GitHub, and then bring your PS2Native folders on Windows and in
WSL and your eleven game folders up to that commit's programs?"

The maintainer's answer, the same day:

> 1. Yes
> 2. Yes
> 3. Not yet
> 4. Hold it for now
> […]

How they are read:

- **Kept** (1): committed to `main` and pushed, in two commits. The first is
  the record of their folders' update to ADR 0103's commit, as it was
  written on 2026-12-25; the second this step, with its record, ADR 0103's
  corrected sentence and what the documents say of how builds are compared.
- **Their folders get it** (2): their PS2Native folders on both systems and
  their eleven game folders are given this commit's programs by the usual
  update (docs/development.md, "The maintainer's game folders brought up to
  date"), the version still 0.15.
- **No release yet** (3), as on 2026-12-24 and 2026-12-25: none of a
  release's steps is begun, and 0.16 waits for their word.
- **Nothing after it for now** (4): "Hold it for now". None of the three is
  begun, neither what the session recommended nor the rest: the vector
  units' run in Ratchet & Clank 2 is not measured, nothing is done to the
  dispatcher, the images of blocks stay on their pages. They are listed in
  the app log's "What is left", for when the maintainer says.

## Their folders given it (2026-12-26)

After the commit (`c7cf551`), by the usual update (`update-games`;
`build\measure\update-games-104.log`). The trial on copies of three of their
folders, and the gates from copies whose loaded code is compiled from single
blocks, had been made before they were asked ("Checked").

- **Their eleven game folders** (`build\kit\games`), the PS2Native folder
  made again from the commit, its runtime the tree's as it was timed and
  checked, byte for byte (SHA-256 A403F1FF3B98; `ps2n-remake` 87A9AD1BC9D6):
  each "Made with another build of PS2Native 0.15. Brought up to date
  (PS2Native 0.15), what its game is made with as it was."; nothing to
  compile and nothing to link in any ("nothing new: the modules have all the
  sessions met"); 900 frames of a session of each of the ten that have one
  the session at 18 of 18 fingerprints (Resident Evil – Code: Veronica X has
  none); asked again, each up to date and no file of its root changed; every
  memory card the bytes it was. The six that count once more after their
  next session of three minutes still do.
- **Inside WSL:** the clone at the commit, its tree a release is made from
  as it was built and tested that night (its precompiled headers made anew
  after Ubuntu's update), and `build/PS2Native` made again from it; no games
  there. Its runtime is built with Linux's profile of play as 0.15 has it,
  which lacks the counts of what the three steps change.
- **What they get:** the version shown is still 0.15. The build they had,
  the one that came out 0.7 to 0.9% slower in Ratchet & Clank 2, is no
  longer in any folder. A game goes on having what it meets compiled once a
  level's code is in use: the few dozen blocks it meets later are compiled
  a second or two after they show, while no compile of all the code is
  under way.
