# ADR 0105: The games never tried, made and run, and what they showed corrected

- Date: 2026-12-26
- Status: accepted. Worked on at the maintainer's word ("Start on the 33
  untried games"); 31 of them made, run and held to stock PCSX2 on folders
  of the step's own; two corrections, one of them a change to PCSX2's code,
  kept and committed at their word on 2026-12-26 ("What was put to the
  maintainer, and their answers"). How it is done is the session's choice,
  listed near the end for the maintainer to decide otherwise.

## Context

After ADR 0104, with nothing begun after it ("Hold it for now"), the
maintainer asked on 2026-12-26:

> What should we optimize/implement next?

The session answered from the records alone, with nothing run. PS2Native
had been tried on thirteen games; the maintainer's library holds 33 more
PlayStation 2 games it had never run. The brief puts compatibility first
and performance fifth, and the last large speed problem, Ratchet & Clank
2's at 2.86 times stock PCSX2's time (ADR 0090), had come from a new game.
It recommended trying those 33 "and fixing what they show" over three steps
for speed, said what would be done for each game (made by the wizard with
every default; its first minutes on scripted presses, compared with the
same run on stock PCSX2, with the compile beside the game on and off; a
table), and that it would take some ten hours of the computer and 35 GB.

## Decision

The maintainer's answer, the same day:

> Start on the 33 untried games

How it is read: the step as it was put to them. New folders in the build
tree, their discs read where they are and their own game folders not
touched; what is general among what the games show is corrected in the
working tree; and nothing is committed, released or given to their folders
before they have seen the results.

## What was done

**31 of the 33.** The other two are zipped, and unpacking one makes a copy
of a game, which is the maintainer's to do or to allow. (A thirty-fourth
image is a PlayStation game's.)

Each game, with the programs of `c7cf551`, the ones the maintainer's folders
have:

1. **Made** by PS2Native's own wizard, every default accepted, its opening
   played by itself, with nothing but Windows on the search path.
2. **Its first session**, as a new player's: the made folder started as its
   launcher starts it, in a window on a desktop nobody sees, muted, 9,000
   frames at the console's pace with a list of presses (START, then CROSS,
   CROSS and START in turn). Written down as any session is.
3. **That session run again** without a window: by stock PCSX2's
   recompilers and then compiled, held to each other at every sync point
   (`same-as-stock`: the registers too, 15 pictures, 15 states of the sound
   hardware); compiled with the compile beside the game and without it; and
   timed against stock PCSX2.

A blind presser does not reach play in every game: of the 31, 16 were in
play at the end, 8 at a menu, 4 at the memory card's question, and 3 in a
film no press skips. So what is said here is of a game's first two and a
half minutes. **Whether a game is playable to its end is not known of any of
them.**

## What was found

### All 31 were made and ran

- **Every game was made** (the wizard's exit code 0), in 53 to 390 seconds,
  but for one that took 643 (below).
- **Every first session ran to its last frame**, and every picture looked at
  is drawn right.
- **22 kept the console's pace throughout**; the other 9 had one or two
  stretches of 300 frames under 98% of it, each around one or two long
  frames at a load.
- **No instruction and no setting was refused** in any of them.

### Held to stock PCSX2: 26 the same in everything, and why the other five were not

| Game | What differed | Cause |
|---|---|---|
| Silent Hill – Shattered Memories | The pictures from frame 3,000 on | PCSX2's software renderer on several threads: two runs of stock PCSX2 differ from each other in the noise the game draws over its picture. With the renderer on one thread the whole session is the same |
| Dog's Life | The FPU's registers at 1 of 671,847,948 sync points | `abs.s` at `002D7508` of a word that is no number on a PC: PS2Native keeps its bits, as the console does; PCSX2's recompiler clamps them (ADR 0005) |
| Need for Speed – Underground 2 | The general registers at 29 sync points in a row | `div` at `0013ADF8` of two constants, -5,898,240 by 360: PCSX2's recompiler writes the sign of the quotient over the remainder (`recDIVconst`), and leaves -1 in HI where the remainder is 0 (known since Phase 2; the first game it was seen in) |
| Tony Hawk's Pro Skater 4 | VU1's registers at 200,737 sync points | A defect of PCSX2's, below |
| Tony Hawk's Underground 2 | VU1's registers at 1,545,965 sync points | The same |

Place and time were the same at every sync point in all 31.

### A compile of nine minutes: a function of 2.75 million instructions

Pro Evolution Soccer 2014 runs through 11 MB of nops in memory on its way
to its code. PCSX2 forms a block to a page of them, 2,693 blocks, and
`ps2n-recomp` made one function of them all: 2,752,978 instructions in a
file of 50 MB, which the compiler took nine minutes over.

`ps2n-recomp` cuts a function longer than 16,384 instructions into pieces,
since Silent Hill 3's executable, but only where it takes functions from an
executable's symbols and calls. Where it follows code from where it ran (the
code a game loads, the BIOS's) it did not.

### PCSX2's unpack routines write what a register happened to hold

**What differs.** The last word of vectors VU1 loads from its memory: under
stock PCSX2 mostly 0, compiled a number of the game's.

**Where it comes from.** An `UNPACK` that would run past the end of a VU's
memory is carried out by routines PCSX2 makes as it starts
(`VifUnpackSSE_Simple`, `pcsx2/x86/Vif_UnpackSSE.cpp`). The V2-32 and the
three V3 formats write a vector's last word as zero ("zero last word -
tested on ps2") by taking it from `xmm15`, and nothing in those routines
clears `xmm15`. The routines PCSX2 makes for one `UNPACK` each do clear
theirs.

**Why it shows here and not there.** PCSX2's EE recompiler takes the lowest
free register and seldom comes to `xmm15`. A compiler uses all sixteen: in
Tony Hawk's Pro Skater 4 one function of 162 instructions, which builds a
matrix, leaves four of its floats there. Both games are of one engine, which
unpacks past the end of VU1's memory all the time: millions of vectors in
the first 9,000 frames.

**Stock PCSX2's own word is not always zero.** With the register cleared for
the compiled game alone, VU1's registers still differed at 6,769 and 60,560
sync points: there stock PCSX2 had written a number of its own recompiler's
(BF73173C in one place). So the two can be the same only where both write
the zero that, as PCSX2's own comment has it, the console writes.

PCSX2's source of 2026-12-26 has the same lines, and a search of its issues
that day, without signing in, found no report of it.

### Seen, and left for the maintainer

- **The notice of new code came up once in 10 of the 31 first sessions, and
  in 7 of the 10 with nothing to speak of interpreted** (at most 0.01% of
  any processor's work): the game was a little behind for a few seconds at a
  load. ADR 0084's rule has no least share: any code interpreted while the
  game is behind counts.
- **A new folder's memory card is not formatted**, as PCSX2's own new cards
  are not, while the wizard's opening is played with formatted ones. So a
  player's first session goes through each game's "not formatted" screens,
  which the opening never met, and its code is new to the folder.

## What was changed

1. **`ps2n-recomp` cuts code it follows too** (`followCode()`,
   `recompiler/src/analysis.cpp`, calls `splitLongFunctions()`). With a unit
   test, `code_that_is_followed_is_cut_into_pieces_too`.
2. **PCSX2's unpack routines clear the register they take the zero from**
   (`patches/pcsx2/0008-pcsx2s-own-unpack-routines-take-the-zero-from-a-register-they-clear`,
   on trial until the maintainer's answer): the four routines take it from
   `xmm2`, which each clears first. `xmm15` they cannot clear, as Windows has
   it kept for the caller; PCSX2 itself moved the masked write of these
   routines from `xmm7` to `xmm3` for that reason in February 2025. It alters
   a result of a run, stock PCSX2's recompilers' too, so it needed the
   maintainer's word (ADR 0050).
3. **With it, a check in the host's self-test** (`CheckUnpackRoutines`,
   `host/selftest.cpp`): numbers in all sixteen registers, then each of the
   64 routines of those formats called and the whole vector compared.
4. **`New-FolderTwin`** (`scripts/windows/common.ps1`), which makes the folders a
   timing runs from, takes a game whose title has square brackets, as
   PCSX2's database gives four of these: it left the launcher out of them.

## Checked

- **Pro Evolution Soccer 2014 made again: 139 s where 643 s.** Its first
  session with the modules made before and after the correction is the same
  run: 48,003,632 event tests, one fingerprint. None of six earlier games'
  copies has a function that long, so nothing of theirs changes.
- **A piece that was cut runs as the function did,** in followed code too: with
  a throwaway recompiler that cuts every function at 8 instructions (166,266
  functions in the test programs where 19,386), the 256 tests that hold
  their compiled code to stock PCSX2 at every sync point, to the interpreter
  and to the expected output all pass, those of programs that load or change
  their code among them, which require that nothing is interpreted.
- **Both Tony Hawk games with the change to PCSX2's code:** the whole first
  session under PCSX2's recompilers and compiled, the same at every sync
  point, registers too, the same 15 pictures and 15 states of the sound
  hardware.
- **The self-test's check** passes with the change, 64 of 64, and fails
  without it, 64 of 64, the last word being the very number put in `xmm15`.
- **Every test of the four trees, with both corrections:** none failed, none
  skipped, 1,883 and 1,965 on Windows, 1,883 and 1,964 inside WSL 2 (Ubuntu
  22.04) on the development computer.
- **The four timed sessions with the change to PCSX2's code, held to the
  runtime without it** (`build\measure\same-78.ps1`, what every change to
  PCSX2's code goes through): the same at every fingerprint of the whole
  session; in their first 600 frames the same at every sync point, registers
  too (Jak and Daxter's 1,779,893, Gran Turismo 3's 3,689,361, Agent Under
  Fire's 4,923,422, Killzone's 3,831,931); and with PCSX2's VU thread on the
  session at each of 167, 173 and 186 fingerprints (Agent Under Fire's runs
  do not repeat with that thread on).
- **The compile beside the game, in all 31:** each first session run again
  from a folder made without the opening, so that what the game loads, its
  micro code and its IOP's code were all new to it, and compiled beside it
  and put in use while it ran: the same run as stock PCSX2's in every one.
  106 compiles of what is run most and 46 of all the EE's code met, 157
  modules put in use, none failed.

## Measured

Each first session run again by stock PCSX2 v2.9.198, built as its releases
are and with its VU thread on, and by the compiled game, in turns, two
rounds, drawn with Vulkan and nothing held back, alone on the development
computer: 124 runs. The compiled game's time against stock PCSX2's: **median
1.01, geometric mean 0.98, from 0.70 (Manhunt) to 1.15 (Max Payne 2); 15 of
the 31 under 1.00.** The table is in docs/app-log.md. At the console's pace
none is slow: 9,000 frames, 150 or 180 seconds of its time, took at most 97.

These folders are as a game's is before its first session of three minutes,
after which it is compiled again for how it is played (ADR 0045), as the
four games timed for each release are.
So the eight slowest (those at 1.05 or more, and Dog's Life, whose CPU
thread worked 1.19 times as much) were compiled so too, on copies, by the
folder's own `ps2n-remake`, and timed again in turns: **1.06 times stock
PCSX2's time as they were, 1.00 compiled for play** (geometric means), seven
of the eight at 0.96 to 1.00. Max Payne 2 stays at 1.13: PCSX2's database
puts it in the most exact mode of the EE's FPU, Full, with 157 more of its
12,911 releases.

## The session's choices, for the maintainer to decide otherwise

- **9,000 frames of blind presses** and no more: enough to say that a game
  is made, boots and is the stock run. Presses written for each game from
  its pictures, as `tests/games` has for two, would go further.
- **The first session in a window nobody sees**, where the step was put to
  the maintainer as "without a window": only a window's session is written
  down to be run again, and it is what a player gets. What compares and
  times it has no window.
- **The library's images were fetched whole.** All but two were a cloud
  drive's placeholders, which fetch the file when it is read: 31 images, 110
  GB, one at a time. They are left where the drive put them; nothing was
  changed or copied. The maintainer was told when it was found.
- **The compile beside the game is held to stock PCSX2's run** of the same
  session: 15 pictures, 15 states of the sound hardware, the EE's cycles at
  the end, and what its replay says of the session's own 180 fingerprints of
  the registers. (Five sessions, played with VU1 on PCSX2's VU thread, do
  not repeat, under stock PCSX2 either: there each run must part from the
  session at the same frame with the same fingerprint.) Not at every event
  test, which takes six minutes a run. One game, Black,
  was held at every event test too, against the run without it.
- **Two causes were first written down wrongly.** Need for Speed –
  Underground 2's difference was put down to `max.s` and `min.s`, untraced:
  it is a `div`. And the self-test's check passed without the change until
  the call in it was made a real call. Each was found by looking at the
  instruction, and by running the check against the code without the change.

## What was put to the maintainer, and their answers

Each with the session's recommendation:

1. **Keep it, commit it to `main` and push?** Two commits: first the record
   of their folders' update to ADR 0104's commit, in the working tree since;
   then this step: the recompiler's correction with its test, and the
   records. Recommended: yes.
2. **Carry the change to PCSX2's code**, as PS2Native's eighth, with the
   self-test's check? It alters a result of a run, under PCSX2's own
   recompilers here too: a word that was whatever a register held becomes
   the zero PCSX2's own comment names. Without it both Tony Hawk games keep
   a listed difference in VU1's registers. Whether PCSX2 is told is the
   maintainer's alone (ADR 0010); the routine and the line are above.
   Recommended: yes.
3. **A least share for the notice of new code?** ADR 0055 has it for any new
   code ("Yes the notice should show for any new code."), ADR 0084 only
   where the game falls behind ("Only when it slows the game"). Of the ten
   times it came up here, seven had at most 0.01% of a processor's work
   interpreted, and three 5.9% or more; the session of theirs that ADR 0055
   answered had 0.37%. Recommended: 0.1%, which keeps theirs and those three
   and drops the seven.
4. **Formatted memory cards in a new game's folder?** The wizard's opening
   is already played with them. A player's first session would then go the
   way the opening compiled, and would not begin with each game's "not
   formatted" screens. Folders there already keep the cards they have.
   Recommended: yes.
5. **How the 31 are shown** on the website and in the README, which say
   thirteen games were tried? Recommended: one sentence, that 31 more were
   made and run for their first two and a half minutes by a script, not
   counted among the games tested, since nobody has played them.
6. **The two zipped games:** each unpacked into the build tree, tried the
   same way, and the copy deleted? Recommended: yes.
7. **What comes after?** Each measured first:
   - (a) The 15 games that stopped at a menu, a film or the memory card's
     question taken into play, with presses written for each from its
     pictures, and all 31 held to stock PCSX2 for longer than two and a half
     minutes.
   - (b) A new game counted in the wizard's own opening, so that its first
     session already runs compiled for play: 6% less time in the eight
     slowest here, for two and a half to five and a half minutes more in the
     wizard.
   - (c) The FPU's mode Full, the one thing here that stays slower than
     stock PCSX2 compiled for play.

   Recommended: (a). Compatibility comes first, and new games are where
   the defects have come from.

The report of 2026-12-26 asked them so:

> 1. **Commit and push?** Two commits: the record of your folders' last
>    update, then this work (ADR 0105). Pushing also publishes the website.
>    I recommend yes.
> 2. **Keep the PCSX2 correction?** It changes what PCSX2's own code
>    computes here too. I found no report of the bug on PCSX2's GitHub;
>    telling them is up to you. I recommend yes.
> 3. **Show the "new code" notice only when at least 0.1% of the work is new
>    code?** It came up in 7 of the 31 first sessions with almost none. I
>    recommend yes.
> 4. **Give new games formatted memory cards?** They would skip the "not
>    formatted" screens. I recommend yes.
> 5. **Mention the 31 on the website and in the README?** I recommend one
>    sentence, without counting them as tested.
> 6. **Unpack the two zipped games, try them, then delete the copies?** I
>    recommend yes.
> 7. **What next?**
>    - (a) Get the other 15 games into play and compare all 31 for longer.
>    - (b) Do the longer-session compile when a game is made, so the first
>      session is already faster. Making a game would take 2.5 to 5.5
>      minutes longer.
>    - (c) Speed up the floating-point mode Max Payne 2 uses.
>
>    I recommend (a).
> 8. […]

and ended: "Do you want me to commit the folder-update record and ADR 0105,
including the PCSX2 correction, to `main` as two commits and push them to
GitHub?"

The maintainer's answer, the same day:

> 1. Yes
> 2. Yes
> 3. Yes
> 4. Yes
> 5. Yes
> 6. Sure
> 7. c
> […]

How they are read:

- **Kept** (1): committed to `main` and pushed, in two commits. The first is
  the record of their folders' update to ADR 0104's commit, as it was
  written that morning; the second this step.
- **The change to PCSX2's code is carried** (2), as
  `patches/pcsx2/0008-pcsx2s-own-unpack-routines-take-the-zero-from-a-register-they-clear`,
  the third of PS2Native's that alter a result of a run. Nothing is written
  to PCSX2 by a session (ADR 0010).
- **The sentence on the website and in the README** (5) is in the second
  commit, which publishes it.
- **The notice's least share, 0.1%** (3), **formatted memory cards for games
  made from now on** (4) **and the two zipped games** (6) are done after
  these commits, in the working tree, and shown to them before anything of
  it is committed: the question they answered with the commits named this
  step and the change to PCSX2's code, no more.
- **What comes next is (c)** (7), not what the session recommended: the
  EE's FPU in the mode Full, a step of its own with a record of its own,
  measured first. Neither (a) nor (b) is begun.
- **Their folders and a release:** the report said that nothing here changes
  a game they have, and that their folders can wait for the next release;
  they said nothing to it. So neither is done.

## Done after the two commits, at those answers

- **The notice's least share** (3; `host/new_code_notice.h`): over the
  readings in which the game is behind, at least 0.1% of one processor's work
  has to be code not compiled yet: the EE's by its cycles, the vector units'
  and the IOP's by their blocks. Tried in first sessions on copies of the
  folders, at the console's pace: Hitman – Contracts and Tony Hawk's Pro
  Skater 4 fell behind again, with at most 0.01% interpreted, and show no
  notice, where each had shown one; WWE SmackDown! Here Comes the Pain and
  FIFA Street 2, with 48% and 43% of the vector units' blocks interpreted,
  show it once, as before.
- **Formatted memory cards** (4; `wizard/memory_card.h`): the wizard writes
  both into a folder that has none, as a game's own format leaves them. Held
  to a card DOA 2 formatted in its own first session: the error correction
  codes of all 271 pages it wrote come out the same, and so do the
  superblock's fields and where its tables lie. The four games that had
  stopped at "not formatted" go on with them: Manhunt into play, FIFA 14 to
  its team's screen, Dog's Life and SoulCalibur II to their own question
  whether to create a save. A folder made earlier keeps the cards it has.
- **The two zipped games** (6): Need for Speed – Underground and Silent Hill –
  Origins, unpacked into the build tree, made in 283 and 120 seconds and
  played for 9,000 frames as the 31 were. Silent Hill – Origins
  is the stock run in everything, at every sync point; Need for Speed –
  Underground in all but HI at 6 sync points, after the division its sequel
  differs in (`recDIVconst`, above). With the compile beside the game both
  give stock PCSX2's pictures, sound and cycles. The first ends in play, a
  race, the second at its title's menu. The copies were deleted after the last
  run with them.
