# ADR 0108: After 0.16: the new games taken into play, the checks that found the last two faults made permanent, the I/O processor measured, five small faults

- Date: 2026-12-30
- Status: accepted, and done at the maintainer's word ("a), b) and c) also
  the five small faults"); its results were put to them on 2026-12-31 and
  kept at their answers the same day (the last section): committed to `main`
  and pushed, no release for it, their folders as they are. How it was done
  is the session's choice, listed near the end for the maintainer to decide
  otherwise.
- Corrected by ADR 0109 (2027-01-01): the 31 sessions were held to stock
  PCSX2 and timed from folders compiled by `ps2n-remake --before-play`, which
  never makes a game's counts of play. A player's folder has them from its
  second start on, and takes less time with them. The timing below is of
  folders without; ADR 0109 has both again with them.

## Context

0.16 was published on 2026-12-27 (ADR 0107). Three days later, with nothing
begun after it, the maintainer asked:

> What should we implement/optimize/fix now

The session read their game folders' records first (read, not run): the
newest session in any of them is of 2026-12-17, played with 0.11, so nobody
had played by hand with any of the five releases since, and there was
nothing new to go on. It answered
from the records, with nothing run, and put four things to them, with one
recommendation:

- **a) The 33 new games taken into real play** (recommended). ADR 0105 had
  seen each for its first three minutes, on a blind list of presses, and 15
  of them never got past a menu, a film or the memory card's question; those
  three minutes had still shown four things to correct. Longer sessions in
  play would also be the widest trial of what 0.16 added, each game compiling
  what it meets while it runs. The session would work each game's presses
  out from pictures and hold every session to stock PCSX2 as before. It said
  what it cannot judge (how a game feels or sounds) and that this is the
  slowest of the four.
- **b) The checks that found the last two faults made permanent.** ADR
  0104's fault and ADR 0106's were both found by runs as games are played,
  after every test had passed, and those runs exist only as scripts in the
  build folder of one computer. In the tests and the release's scripts they
  change nothing for users and protect every later change.
- **c) The I/O processor.** Recommended three days before, now put lower: 3
  to 11% of the main thread's work in five of the maintainer's games; the one
  game still slower than stock PCSX2, Silent Hill – Origins, waits in a way
  ADR 0106's look ahead cannot take; nobody has measured what there is to
  gain.
- **d) Slower computers:** processors with two fast cores are left without
  the compile during play, and nothing is timed on a slower computer. It
  needs a run on the maintainer's second computer.

With whichever they chose, it offered to correct the five small faults noted
when 0.16 was made (docs/app-log.md, "Seen and left for a later version"),
and said that 0.16 had not been played by hand.

## Decision

The maintainer's answer, the same day:

> a), b) and c) also the five small faults

How it is read:

- **a), b) and c), all three, and the five small faults; not d).** No order
  is given: the order is the session's.
- **a)** as it was put: the games of ADR 0105, made anew by 0.16 as it was
  published (the download's own programs), on folders in the build tree,
  their discs read where they are; a list of presses for each that takes it
  into play; each session held to stock PCSX2. What is general among what
  they show is corrected in the working tree.
- **b)** the runs "as games are played" of ADR 0102 to ADR 0104
  (`build\measure\play102`) and of ADR 0106 (`vu106.ps1`) brought into the
  repository: into the tests where a test program can stand for a game, into
  the release's scripts where a game is needed.
- **c)** measured first, as it was described ("nobody has measured how much
  there is to gain"): what the I/O processor's time is made of, and what
  could be saved. A change to when that processor's time passes is a change
  to how time is counted, and goes to the maintainer before it is made
  (ADR 0015, ADR 0019).
- **The five small faults** are those of the app log's list: the update's
  list saying "compiled again" of a game only linked; the memory cards shown
  as "[Missing]" while a game is made; the Linux README's archive name and
  its silence on WSL 2; both READMEs' on processors with two fast cores; a
  header's line ends making every game look at each of its files.
- **Nothing is committed, pushed, released or given to their folders** until
  they have seen the results, as ADR 0105 was read.

**The two zipped games** (Need for Speed – Underground and Silent Hill –
Origins) can only be run from a copy unpacked into the build tree. The
"Sure" of 2026-12-26 allowed that once (ADR 0105); the session asked again
on 2026-12-30 and left the two out until the maintainer answered, which
they did with the step's results ("6. Sure", the last section).

## What was done

The measurements are in [the app log](../app-log.md), "After 0.16: the games
in play, the checks made permanent, the I/O processor measured, five small
faults (ADR 0108)".

- **a) The games in play.** The 31 games of ADR 0105 whose discs are not
  zipped were made anew by 0.16's Windows download, and each got a list of
  presses that takes it into play (`tests/games/<key>/play.pad`): the way in
  found by a helper from pictures, then 18,000 frames of play written by a
  fixed sequence. Each session was played in a window as a player has it,
  the game compiling what it meets beside itself: none fell under the
  console's pace in play, and what a game met stayed interpreted for a
  stretch of 300 frames at the longest. Each session was then run again:
  - with and without the compile beside it, held to itself at every event
    test: the same run in all 31;
  - compiled by the folder's own compile of what the session met: done in
    all 31;
  - held to stock PCSX2 at every sync point: place, time, pictures and sound
    the same in all 31; the registers too in 25, and in six by causes
    traced to their instructions, five of them of kinds listed before (an
    instruction that follows the console, and ADR 0105's HI) and one a
    consequence, new here, of something listed (below);
  - counted with PCSX2's VU thread, the look ahead on and off: no game
    starts fewer of VU1's programs with it (28 start the same count in every
    run; in six runs each way Hitman – Contracts has 95.4% of the count
    without, Tony Hawk's Pro Skater 4 110.8% and Underground 2 89.8%, and
    113.3% in eighteen);
  - timed against stock PCSX2 v2.9.198 built as its releases are, its VU
    thread on, one round each: the median session takes 0.97 times its time,
    whole and in play (in play 0.62 to 1.09); twelve take less than 0.95 of
    it in play, and eleven more than 1.02 (Silent Hill – Shattered Memories
    and God of War 1.09, Dog's Life 1.08). (Without their counts of play,
    which these folders lacked: ADR 0109.)
- **One thing about PCSX2's recompiler that the list did not have.** In
  SmackDown vs. Raw 2007 VU0's accumulator differs for a sync point or two at
  a time: a `VMADDw` clamps the accumulator in the host register that holds
  it, and where an instruction before it in the block has written the
  accumulator, PCSX2's recompiler leaves it clamped. PS2Native's VU0
  instructions are the recompiler's for a block of each alone, and leave it
  as it was written, as the console's `MADD` does. docs/execution-model.md,
  "What is not reproduced", has it now, under the allocator's doing it
  already listed. **Nothing in the code was changed for it;** whether
  PS2Native should follow the recompiler there is the maintainer's to say
  (ADR 0011, ADR 0015).
- **b) The checks made permanent.** A test compiles beside a running program
  (`programs/beside/compiled-while-it-runs`, in the trees with the wizard, on
  both systems). The runs as games are played are a script of the
  repository with verdicts (`scripts\windows\play-games.ps1`: `make`,
  `first`, `gate`, `after`, `stock`, `thread`), and the release's script has
  a part `played` that runs it on the download (tried once, whole, on 0.16's
  download with one game: every part passed, in half an hour).
  ADR 0106's fault is the `thread` part's negative case: with the program
  that had the fault the part fails in both Tony Hawk games (81.4% and 60.3%
  of the count without the look ahead in six runs each way, where 85%
  passes), and with 0.16's it passes in all 31. Pro Skater 4's margin is
  thin, and its runs differ by a factor of nearly three: the part takes six
  runs each way of a game whose runs differ, and more where asked.
- **c) The I/O processor.** Counted, in the maintainer's six sessions and in
  the 31: a time round a loop that changes nothing is 0.2 to 14% of what
  that processor carries out, and its code 5 to 26% of the CPU thread's work
  in play, so that waiting is 1.6% of that work at the most and 0.1% in the
  two games whose IOP is busiest. A look ahead for it has next to nothing to
  take, and no change to when its time passes is proposed. What its time is,
  is its code: with PCSX2's own IOP recompiler in the place of PS2Native's
  provider four sessions take 0.96 to 0.98 of their time (one round each).
  Silent Hill – Origins is not among them: its disc is zipped.
- **The five small faults** are corrected, each tried: the update's list,
  the memory cards shown while a game is made, both README files, and the
  toolchain's sources written with one kind of line ends.
- **The tests:** 1,980 in the development trees on both systems, 2,065
  (Windows) and 2,064 (Linux, under WSL 2) in the trees a release is made
  from; none failed, none skipped (2026-12-31).

### What went wrong on the way

- **The system's disk ran full, twice for a minute or two** (2026-12-31,
  about 10:24 to 10:29). The part `stock` writes every sync point down, 108
  bytes each; four such records at once, of a batch six games wide, one of
  them on its way to 134 GB, and a trace of the session's own beside them
  left the disk none. Nobody had
  looked at its room. Anything on the computer that was writing then could
  not. The batch was stopped by its process id, its unfinished records and
  the step's exploration copies deleted, and the maintainer told at once. The
  part takes turns now, does not begin without room, and is stopped where the
  disk runs short.
- **A copy of a game's folder held the BIOS images as files of its own.** The
  wizard links them into a folder; `robocopy` makes files of links. A second
  reader found it: 292 such files of this step's own, and the same in
  measurement folders of earlier steps and in what the release's scripts
  copy (414 folders under `build\` in all; none outside the build tree, none
  in the repository or in a release). The repository's scripts that copy a
  game's folder link them now (`Copy-GameFolder`), and this step's copies
  were made links again. The earlier steps', 1,372 files in some 343
  folders, are as they were until the maintainer says.
- **The check with PCSX2's VU thread was first tried beside other batches,
  and the program with the fault passed it in one of the two games.** With
  five other runs on the processors that thread is late with the look ahead
  and without it, and the difference goes; the same program passed so in the
  very sessions the fault had been found in. The part looks at how busy the
  computer is now and does not judge where other work has more than a
  quarter of the processors' time.
- **A game listed as differing in its registers passed whatever registers
  differed.** Need for Speed – Underground 2, listed for its HI, had the
  FPU's registers differ besides, which only reading its report showed. A
  game's line names the kinds now, and a kind it does not name fails.
- **Four times a second reader found what was wrong.** Two, each over
  scripts that had already run, found twenty gaps, all true: the first gate
  compared no picture of a long session; a part whose process died counted
  as passed; folders made by other programs were used again; and the BIOS
  copies above. Two more at the end, over the script's last changes and over
  the drafts of the records and then the records themselves, found 36 points,
  all but two borne out: the part with the VU thread ran on where it could
  not read how busy the computer was; and the records said more than had
  been seen in several places, an "each time" and an "all 604" among them.

## The session's choices, for the maintainer to decide otherwise

- **The games are made anew by 0.16's download,** not brought up to date from
  ADR 0105's folders: it is what somebody who downloads 0.16 gets, and tries
  the released wizard on 31 games once more.
- **Each game's presses are worked out on stock PCSX2's recompilers** running
  on 0.16's own runtime, without a window and as fast as the computer goes,
  VU1 on the CPU thread so that a run repeats: by PS2Native's own contract
  (ADR 0011) the compiled game makes the same run of the same presses, and a
  game that does not is a finding. The session in the window, as a player
  has it, is then the compiled game's, with those presses.
- **One moment for every session's console clock** (2026-12-30, noon), so
  that the session in the window is the run its presses were worked out on.
- **A session is its way into play and 18,000 frames of play after it,** five
  minutes at 60 frames a second and six at 50.
- **The play is written by a fixed sequence, not played by hand.** Sixteen
  helpers that wrote each game's play from pictures used up the session's
  allowance in an hour with no list finished. What the sequence gives is a
  game's engine at work in its first level, not progress through the game:
  some sessions end at "Game Over" or in a menu.
- **The helpers that found each way in ran on a cheaper model,** with a short
  brief and one overview of pictures.
- **The lists of presses are in the repository** (`tests/games/<key>/play.pad`,
  as `tests/games/killzone/start.pad` is): they hold nothing of a game, and
  the check of these games is then there for later releases. The list of the
  games with their discs stays in the build tree.
- **A first session's pace is reported and not judged** by the script: it is
  the computer's as much as the game's. What is judged is whether what a game
  meets stays interpreted (more than six stretches of 300 frames in a row
  fails; the 31 had one at the most, a session on a computer whose
  processors were all taken had 35).
- **The gate takes the fingerprint of the run at every event test** and runs
  PCSX2's software renderer on one thread, which makes it some five times as
  long.
- **The VU thread's check** runs a game's six runs at the same time, as many
  again where they differ, passes at 85% of the count without the look
  ahead, and is not run where other work has more than a quarter of the
  processors' time (the program with the fault fails it with one and with
  two other runs beside the six, and passed in three of four sessions with
  five).
- **A difference in registers is listed by kind,** in the game's list of
  presses, once its instruction has been seen; six games have such a line.
- **The accumulator of SmackDown vs. Raw 2007 is listed, not followed:**
  PS2Native keeps its VU0 instructions as the recompiler has each alone.
- **The toolchain's sources are written with one kind of line ends** by the
  scripts that make a PS2Native folder, in the place of holding each to the
  bytes it had in the release before: every game on Windows looks at each of
  its files once at the update to the first release made so, and compiles
  none (measured: 12 to 14 s for a game of 113 files).
- **Linux's release has no part `played`:** the script is Windows', as the
  hidden desktop is.
- **The compile beside a game keeps the lowest priority.** A first session on
  a computer whose processors were all taken by other work fell behind, the
  compile getting no time. Below-normal priority would come before this
  computer's own batches and before nothing a player runs, whose programs
  have normal priority.
- **The two zipped games were left out of the step's runs,** the question of
  2026-12-30 not being answered before its results were put to the
  maintainer.

## What was put to the maintainer, and their answers

The report of 2026-12-31 said first what had gone wrong on the way, then
what the step shows, and asked:

> 1. Commit this step to main? Recommended: yes.
> 2. […]
> 3. Push it to GitHub? That also publishes the website with the new test
>    counts and one changed sentence. Recommended: yes.
> 4. VU0's accumulator: leave PS2Native as it is, listed, or make it follow
>    PCSX2's recompiler? Recommended: leave it.
> 5. No release now; your folders stay as they are until the next one?
>    Recommended: yes, since nothing that runs a game changed.
> 6. Unpack the two zipped games into the build folder again (Need for Speed
>    – Underground, Silent Hill – Origins)? Recommended: yes.
> 7. Turn the 1,372 older BIOS copies under `build\` back into links to your
>    files? Recommended: yes.
> 8. Free disk space (91% full): delete `build\measure\sweep105` (about 104
>    GB, keeping its two Tony Hawk folders) and the four WSL crash dumps left
>    from 0.16's test runs (6 GB)? Recommended: yes.
> 9. What next? Recommended: find where the eleven slower games lose time
>    against stock PCSX2, starting with the I/O processor's compiled code.

The maintainer's answer, the same day:

> 1. Yes
> 2. […]
> 3. Yes
> 4. Leave it
> 5. Yes
> 6. Sure
> 7. Yes
> 8. Yes
> 9. Agreed

How they are read:

- **Kept, committed to `main` and pushed** (1, 3), in one commit with this
  record.
- **VU0's accumulator stays as PS2Native has it** (4): left as the
  instruction writes it, which is what the console does, and listed among
  what is not reproduced of PCSX2's recompiler (docs/execution-model.md).
  SmackDown vs. Raw 2007 keeps the line in its list of presses that names
  it.
- **No release for this step** (5): the next release brings it, and the
  maintainer's PS2Native folders and game folders stay as they are until
  then.
- **The two zipped games may be unpacked into the build tree again** (6), as
  the "Sure" of 2026-12-26 allowed it once: one copy of each disc in the
  build tree, which git ignores, used from there and nowhere else. They are
  then taken into play as the 31 were, which is a) of this record; what they
  show is put to the maintainer before it is committed.
  - **Done:** unpacked and made on 2026-12-31, checked and timed on
    2027-01-01. Both zips were on the disk already; unpacked into
    `build\measure\play108\unzipped` (5.5 GB), made by 0.16's own wizard (204
    and 91 s), each given a list of presses (`tests/games/nfsu/play.pad`,
    `tests/games/sho/play.pad`: Underground's first race, 24,900 frames, in
    play from 6,900; Origins' first road on foot, 23,700 frames, in play from
    5,700), and taken through every part of `play-games.ps1` as it is since
    ADR 0109, the folder compiled with its counts of play before it is held
    to stock PCSX2.
  - **Every part passed in both.** Their first sessions in a window kept the
    console's pace in play (Underground one stretch of 83 under 98% of it,
    before its play; Origins none); each is the same run with and without
    the compile beside it; Origins is the stock run at every sync point,
    its registers too; Underground in place, time, pictures and sound, its
    general registers differing at six sync points of its boot, which ADR
    0105 traced to their instruction (HI after a `div` of two values PCSX2's
    recompiler knows) and its list of presses names; with PCSX2's VU thread
    each starts the same count of VU1's programs in all six runs.
  - **Timed, one round:** Underground's play takes 0.90 times stock PCSX2's
    time, Silent Hill – Origins' 0.58.
- **The BIOS images that earlier steps' folders held as files of their own
  are links to the maintainer's files again** (7). 544 of the 1,372 went
  with the folders deleted under 8. Each of the other 828 was held to the
  dump's bytes by its SHA-256 before it was replaced by a link, and none
  differed. Counted again afterwards, `build\` has 1,976 such links and no
  such file of its own. The maintainer's own files are as they were (six
  files, 8,389,636 bytes).
- **The disk** (8). Deleted of `build\measure\sweep105`: its four PS2Native
  folders and 136 of the 138 game folders under `play`, all but
  `play\thps4` and `play\thug2`; and the four crash dumps of 2026-12-27 in
  the user's `Temp\wsl-crashes`. 97 GB were given back: the disk had 156 GB
  free before and 253 GB after, and is 85% full.
  - **Kept beyond the two folders named, the session's reading, for the
    maintainer to decide otherwise:** that step's scripts, notes, results,
    logs, pictures and the programs it kept (1.3 GB), which the records
    point to and this step's scripts use (`syncdiff105.pl`).
  - **What went with the folders:** the sessions ADR 0105's and ADR 0106's
    timings were made on (`build\measure\full106\timed.txt` names 35, and
    33 of their folders are no more). Those timings cannot be run again as
    they were, and the report had not said so. This step's folders
    (`build\measure\play108\run\play`), made by 0.16 and with sessions of
    play, are what a later step times on.
  - **Two of the deleted folders still show one file each,** a DLL and a
    BIOS file's link, which Windows lists as being deleted and removes when
    it lets go of them, at a restart at the latest. No program of
    PS2Native's holds them.
- **What comes next** (9): what the eleven games that take longer than stock
  PCSX2 in play spend the difference in, the I/O processor's compiled code
  first. It is measured before anything is changed, and a change that would
  alter what users get is put to the maintainer before it goes into a
  folder or a release. It has a record of its own (ADR 0109).
