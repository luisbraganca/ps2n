# ADR 0096: 0.13 is released

- Date: 2026-12-20
- Status: accepted (the maintainer's answers, below); published on
  2026-12-21, two sentences of its notes corrected and one added the same
  day, at their word. Patch 0007's spin kept as it is, at their word.

## Context

0.12 was published on 2026-12-18 ([ADR 0092](0092-0-12-is-released.md)).
Since then `main` has:

- **ADR 0093's work:** a first visit to a level runs faster. Where no image
  holds a block a compiled label asks about, the answer that the interpreter
  carries it out is kept with the block too, and the transfers between the
  EE and VU0 take a short path
  ([ADR 0093](0093-a-first-visit-to-a-level-runs-faster.md)). On copies,
  Ratchet & Clank 2's first visit took 0.81 times the time it took with
  0.12's logic.
- **ADR 0094's work:** where a compiled label would only hand its block to
  the interpreter, the dispatcher carries the block out itself; a branch
  that ends a block, and a step that only takes its time, have functions of
  their own
  ([ADR 0094](0094-first-visits-smoother-and-compiled-play-lighter-in-five-games.md)).
  On copies, against ADR 0093's runtime: Ratchet & Clank 2's first visit
  12.7% less time, its slowest 1% of frames 13% faster, and Jak 3's first
  visit's CPU thread 4.0% less processor time.
- **ADR 0095's work:** VU1's steps that write x, y and z and update no flag
  take a function made for them, and PS2Native's seventh change to PCSX2's
  code (`patches/pcsx2/0007`): the GS thread spins up to 50 µs before it
  sleeps for VU1's packet
  ([ADR 0095](0095-less-processor-time-for-vu1s-interpreter-in-killzones-first-fight.md)).
  On copies, against the runtime before it: Killzone's first visit 15.4%
  shorter uncapped, its slowest 1% of frames 18% faster, and its first
  right turn's late frames from seven a run to under one at the console's
  pace. The GS thread uses more than twice the processor time there,
  spinning where it slept.
- **For checks:** the host's frame times (`-pace`), its options
  `-console-pace-from` and `-pace-intervals`, and `game.ps1 -Trace`.

PCSX2 is v2.9.198, as in 0.12. The module version is 9, as in 0.12, and
nothing a game's compiled code is made from or includes has changed since:
the recompiler, `runtime/include/ps2n` and the wizard are as 0.12 has them.

## Decision

Put to the maintainer on 2026-12-20 with ADR 0095's results, six
questions. The fourth: "**A release?** I recommend not yet." Their answers:

> 1. Yes
> 2. Yes
> 3. Yes
> 4. Yes
> 5. Yes, then delete it after the release
> 6. No

How the fourth is read: 0.13 is made as 0.12 was, by the scripts of ADR
0061, in the order docs/development.md gives ("A release"), once ADR 0095's
work is committed and pushed:

- **The version** is 0.13 (`version.txt`), committed and pushed with this
  record.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, none skipped; each is unpacked and
  tried, and a folder made by 0.12 is brought up to date by it.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, with its VU thread on, before the notes quote a number.
- **A draft pre-release on GitHub,** its notes read by the maintainer first,
  as for every release ("A release", steps 6 to 8). It is published at their
  word.
- **After it is published:** their PS2Native folders and their game folders
  are brought up to date at their word, asked with the publication; the
  website and the README move to 0.13; `build\measure\k95` is deleted, at
  their fifth answer.

The session's choices, for the maintainer to decide otherwise:

- **The runtime's profile of play** is made again on each system from the
  tree released, as for every release since 0.4: ADR 0093 to ADR 0095
  changed the interpreters' and the dispatcher's own functions, whose counts
  0.12's profile no longer has.
- **The timed copies' captures and counts are kept** as 0.12's release made
  them (`build\measure\kit75\games\<game>-asis`, inside WSL `jak-vut`):
  nothing a game's compiled code is made from changed since, so their
  compiled code and the counts of it are what 0.13 makes too. The training
  part brings them up to date first, as every training folder.
- **Ratchet & Clank 2's recording is not timed whole again:** the copy it
  was timed on was ADR 0091's, deleted after 0.12. The first visits ADR
  0093 to ADR 0095 changed were each timed against its own starting point,
  with a profile of play counted on each runtime as a release counts it, and
  the notes give those figures with what each was held to.
- **First sessions are not timed again against 0.12's,** for the same
  reason. Each download's check runs a session whole from the folder its
  wizard made, as before: a check, not a timing.
- **0.13 is a pre-release,** as every version before it.

## Made and tried (2026-12-20)

Both downloads were made from `f81a51c`, the tree differing from it in no
file, by the parts of docs/development.md ("A release"), both systems at
once on the hidden desktop (`build\measure\release-13-a.ps1`,
`release-13-linux.ps1`), and the timing after both, alone
(`release-13-time.ps1`):

- **The WSL clone** was given back to its commit first: 39 changes, 14 of
  them files not in git, that the test batches of ADR 0093 to ADR 0095 had
  carried there, each in `f81a51c` (`build\measure\wsl-clone-clean-13.sh`).
- **The training folders,** seven on each system, brought up to date by the
  tree's wizard, found nothing new to compile: their modules are those
  0.12's release made.
- **The runtime's profile of play,** counted anew from the same seven
  training runs: 382 s on Windows, 5,693 functions (0.12's: 5,649); 712 s
  inside WSL 2, 5,345 functions (0.12's: 5,301). The profiles before are
  kept beside them (`build\pgo\runtime-windows-before-0.13.profdata`,
  `build/pgo/runtime-linux-before-0.13.profdata`). Each release tree built
  with them lost the counts of one function, PCSX2's
  `GSTextureCache::Move`, as every build since ADR 0091, and none of
  PS2Native's.
- **The tests,** none skipped, none disabled: 1,822 passed on Windows and
  1,821 on Linux in the trees the downloads are made from; 1,741 of 1,741
  in Linux's development tree; the tools' unit tests, 4 on each system.
- **Each download, unpacked,** read a disc with its runtime and made Jak and
  Daxter from its disc image with its wizard, the opening played and
  compiled (343 s on Windows, 315 s inside WSL 2), and the maintainer's
  session ran whole from that folder as the session at every one of its
  167 fingerprints.
- **A folder 0.12's download made,** brought up to date by 0.13's wizard,
  had nothing to compile (its `ps2n-remake --before-play` made no new
  module) and ran as the session: 900 frames on Windows, at 18 of 18
  fingerprints; 600 inside WSL 2, at 12 of 12.

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.13-windows-x64.zip` | 117,148,567 | `cec388c38665508b2f7d9f45fa954e909c87c455eda2b33b22555fe3c85d547c` |
| `PS2Native-0.13-linux-x64.tar.xz` | 146,718,872 | `9c2be166dd4f22e3eb7a7962971e1eb0790e37321290ba5a8254fe891424cd7f` |

## Timed and published (2026-12-21)

- **Timed** alone on the computer (from 23:22 UTC on 2026-12-20 to 00:14),
  ten rounds in turns, against stock PCSX2 v2.9.198 built as its releases
  are, with its VU thread on, the timed copies keeping 0.12's captures and
  counts: Jak and Daxter 0.92, Gran Turismo 3 0.97, Agent Under Fire 0.76,
  Killzone 0.93 (0.12: 0.91, 0.99, 0.77, 0.94); under WSL 2, Jak and Daxter
  0.94 (0.12: 0.97). Of the EE's cycles, at most 1,063 ran interpreted in
  the compiled runs, Jak and Daxter's, as in 0.12's timing.
- **The notes,** `build\release\notes-0.13.md`, written from 0.12's and
  these records, were on the draft for the maintainer to read
  (`release.ps1 -Parts draft`, 00:16 UTC, the tree differing from `f81a51c`
  in no file).
- **Put to the maintainer** with the draft, four questions, each with a
  recommendation:

  > 1. **Publish 0.13 as the draft has it?** I recommend yes.
  > 2. **After publishing, bring your PS2Native folders (Windows and WSL)
  >    and your eleven game folders up to 0.13?** They have nothing to
  >    compile. Each gets the new runtime in seconds, and is checked by
  >    playing back the start of a session. I recommend yes.
  > 3. **After publishing, delete the measurement leftovers, keeping only
  >    their scripts, logs and notes (about 70 MB)?** That is 0.12's
  >    release files (2.1 GB on Windows, 3.4 GB in WSL),
  >    `build\measure\g94` (13.2 GB), `play93` (0.7 GB), and `k95`
  >    (4.1 GB), as you already decided. I recommend yes.
  > 4. **Check Jak and Daxter's 0.92 after publishing?** It would be a
  >    paired timing of 0.12's runtime, 0.13's, and 0.13's with the spin
  >    switched off by PCSX2's own setting, ten rounds in turns, about 25
  >    minutes of the computer. I recommend yes: it says whether the spin
  >    costs that game anything. 0.13's gains on first visits are much
  >    larger, so this needn't hold up the release.

  With them: Jak and Daxter on Windows was the only ratio that went up, by
  a hundredth, where it had been 0.91 at every timing since 0.11; ADR 0094
  and ADR 0095 had timed five games against their own starting points,
  none slower, but not Jak and Daxter's compiled play; and one possible
  cause was the spin, Jak and Daxter being timed with nothing drawn. Their
  answers:

  > 1. Yes
  > 2. Yes
  > 3. Yes
  > 4. Yes

  How they are read: 0.13 published as the draft had it, then their
  folders brought up to date and the leftovers deleted; the check made
  after the publication, of what users have, the release not waiting for
  it.
- **Published** at 07:32:51 UTC by the session (`gh release edit v0.13
  --draft=false`), a pre-release, the tag `v0.13` on `f81a51c`, its notes as
  the maintainer had them on the draft. Both files were fetched without
  signing in, at their sizes; GitHub gives them as 112 MB and 140 MB.

## Their folders, 0.12's files and the copies (2026-12-21)

Done as their answers asked, the same morning, no game running:

- **Their PS2Native folders** made again from `f81a51c` on both systems
  (`build\measure\release-13-theirs.ps1`, 07:34 UTC), each holding its
  download's files and no other, games and PCSX2's patches aside: 497 on
  Windows and 602 inside WSL, the same bytes (and modes, on Linux).
- **Their eleven game folders** given its programs and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`, 97 s). None
  had anything to compile: each one's own `ps2n-remake --before-play`, 1 to
  2 s, made no new module. The start of a session of each of the ten that
  have one, run again with the new programs, was the session at 18 of 18
  fingerprints; every memory card is as it was, and every session is
  there. Gran Turismo 3, Jak 3, Jak II, Primal, Ratchet & Clank 2 and SSX
  Tricky still count once more after their next session of 3 minutes (ADR
  0092).
- **0.12's release files** deleted on both systems but for their logs, after
  a look at what they held: no memory card and no session; on Windows no
  link or other reparse point; inside WSL eight links to the maintainer's
  BIOS dumps, removed as links first, the dumps as they were after.
  2,054,321,986 bytes on Windows and 3,381,983,593 inside WSL.
- **The copies of ADR 0093, ADR 0094 and ADR 0095** deleted
  (`build\measure\play93`, `g94` and `k95`): the copies of the games'
  folders, with their copies of the maintainer's cards and sessions, the
  PS2Native folders and kits, the runtimes put aside and the runs' records,
  17,968,166,948 bytes, no link or other reparse point among them. Kept:
  their scripts, logs and notes, and `k95`'s trial patch and sources
  (`carry`, `final-src`), 69.5 MB with 0.12's logs. The maintainer's 74
  memory cards in `build\kit\games` were the same bytes after as before
  (`build\measure\jak96\delete-13.ps1`, `delete-13-linux.sh`).

## Jak and Daxter's 0.92 (2026-12-21)

Checked at the fourth answer, after the publication
(`build\measure\jak96\check-jak.ps1`, 07:39 to 07:56 UTC): Jak and
Daxter's timed session on the copy 0.13's timing used, nothing drawn
(PCSX2's null renderer), VU1 on PCSX2's VU thread, ten rounds in turns, the
order turned by one every round, three runtimes. The threads' columns are
their processor time, the means of the ten runs:

| Runtime | Mean (s) | Least | Most | CPU thread | VU thread | GS thread |
|---|---:|---:|---:|---:|---:|---:|
| 0.12's | 30.27 | 30.01 | 30.52 | 29.65 | 23.77 | 17.54 |
| 0.13's | 31.25 | 30.93 | 31.70 | 30.60 | 21.85 | 21.99 |
| 0.13's, the spin off | 30.60 | 30.16 | 30.94 | 29.90 | 23.93 | 17.60 |

- **0.13 takes 3.2% longer than 0.12** here (paired, standard error
  0.26%): longer in every round, by more than either runtime's own runs
  were apart (2.5% and 1.7%). Settled.
- **The spin is most of it.** With it off, 0.13 took 2.05% less (standard
  error 0.36%), less in all ten rounds; by ADR 0095's rule inconclusive all
  the same, no more than 0.13's own runs were apart (2.5%). With the spin
  the GS thread used 4.4 s more processor time, the CPU thread 0.7 s more,
  the VU thread 2.1 s less.
- **Without the spin, 0.13 against 0.12:** 1.1% longer (standard error
  0.33%), within the runs' spread: inconclusive.
- **Every run** was the session at every one of its 167 fingerprints, and
  interpreted 1,063 of the EE's cycles.
- **How the spin was switched off:** by PCSX2's own setting of the time its
  threads spin, the environment's `WAIT_SPIN_MICROSECONDS`, read once at the
  start (`common/HostSys.cpp`, `GetSpinTime`), at 0: patch 0007's loop then
  never runs. The only other code of PCSX2's that reads it is the software
  renderer's job queue (`GS/GSJobQueue.h`), which a run with nothing drawn
  does not use. A copy of `time-turns.ps1` in `jak96` takes an option that
  sets it for one side (`+env:NAME=value`).
- **Why the spin costs time here** was not looked into. With nothing drawn,
  the GS thread has nothing else to do, and spins after each of VU1's
  packets where it slept; the CPU thread then takes longer for the same
  work. Two possible causes, neither measured: the spinning thread on the
  other half of the CPU thread's core, or the processor's power shared with
  it, so that the cores run slower.
- **ADR 0095 had timed** Killzone, Ratchet & Clank 2, Jak II, Jak 3 and
  Gran Turismo 3, first visits and compiled play, drawn with Vulkan: no
  scene longer. Jak and Daxter is the one game whose timing draws nothing.

## What PCSX2 itself does where it waits (2026-12-21)

- **A wrong statement,** made by this session: ADR 0095's records, the
  header of patch 0007 and the question the maintainer answered when they
  decided to carry it said that the GS thread now spins before it sleeps
  for VU1's packet as PCSX2 already does for its own queue. 0.13's notes
  said so twice: "as PCSX2 already does where it waits for its own work",
  and "as PCSX2 does where it waits for its own".
- **What PCSX2 v2.9.198 does:** its GS thread waits for its work with
  `WorkSema::WaitForWork` (`pcsx2/MTGS.cpp`), and its VU thread for its own
  with the same (`pcsx2/MTVU.cpp`): each sleeps on a semaphore at once,
  without spinning. Only `WaitForWorkWithSpin` and `WaitForEmptyWithSpin`
  spin, and only the software renderer's job queue uses them
  (`GS/GSJobQueue.h`). The statement had not been checked against PCSX2's
  code; this session found it out while reading that code for these
  records.
- **What it changes:** nothing measured. ADR 0095's timings and checks
  stand as they were; the comparison with PCSX2's own code was wrong.
- **Corrected in the repository:** ADR 0095 and its entry in the index,
  each correction marked with its date and what it said; in
  `docs/history.md`, in the patch's header and in its row in
  `patches/pcsx2/README.md`, the wrong words taken out or replaced. The
  patch's code is the same. The downloads of 0.13 carry the patch with
  its old header in `licences\PCSX2-changes`; a download is not made again
  for a header.

## The notes corrected, and a question for the check (2026-12-21)

- **Put to the maintainer** with the check's results and the wrong
  statement, four questions, each with a recommendation:

  > 1. **Correct the two sentences in the published notes?** I recommend
  >    yes. Each would be marked as a correction:
  >    - "…before it goes to sleep (corrected on 2026-12-21: this said "as
  >      PCSX2 already does where it waits for its own work", which PCSX2's
  >      GS thread does not do); …"
  >    - "…before it sleeps (corrected on 2026-12-21: this went on "as
  >      PCSX2 does where it waits for its own", which it does not)."
  > 2. **Add one marked sentence to the notes about Jak and Daxter?** I
  >    recommend yes: "(Added on 2026-12-21: timed in turns against 0.12,
  >    Jak and Daxter's session, with nothing drawn, takes 3.2% longer with
  >    0.13, and 1.1% longer with the GS thread's new wait switched off.)"
  > 3. **Time Jak and Daxter again with a picture drawn (Vulkan), 0.13 with
  >    and without the spin, ten rounds in turns?** It takes about 20
  >    minutes. I recommend yes: it shows whether players pay the cost.
  >    Then I'd bring you the options: keep the spin, limit it to where it
  >    helps, or remove it.
  > 4. **Commit the records and push them?** That is ADR 0096 completed,
  >    the corrections, the check's results, and the website and README
  >    moved to 0.13. I recommend yes, after the check […].

  Their answer:

  > Yes to all

  How it is read: the notes corrected and the sentence added as proposed;
  the timing made; these records committed and pushed after it. What
  becomes of the spin is put to them with the timing's result.
- **The notes corrected** at 08:07:44 UTC (`gh release edit v0.13
  --notes-file`), those three lines alone, read back after; the tag still
  on `f81a51c`, the two files at their sizes. The notes as first published:
  `build\release\notes-0.13-as-published.md`.

## Jak and Daxter drawn with Vulkan (2026-12-21)

At the maintainer's "Yes to all", its third question
(`build\measure\jak96\check-jak-vulkan.ps1`, 08:08 to 08:21 UTC): the same
session on the same copy, drawn with Vulkan at the console's resolution as
the other three timed games are, VU1 on PCSX2's VU thread, 0.13's runtime
with the spin and without it, ten rounds in turns. 0.12's runtime had been
deleted by then, at their earlier "3. Yes".

| Runtime | Mean (s) | Least | Most | CPU thread | VU thread | GS thread |
|---|---:|---:|---:|---:|---:|---:|
| 0.13's | 34.48 | 34.26 | 34.82 | 30.67 | 21.27 | 31.81 |
| 0.13's, the spin off | 34.73 | 34.47 | 34.98 | 30.83 | 21.28 | 31.73 |

- **With the spin, 0.7% less time** (paired, standard error 0.24%), less in
  eight rounds of ten, but no more than either side's runs were apart (1.6%
  and 1.5%): inconclusive. Drawn with Vulkan, the spin cost nothing that
  could be measured.
- **The GS thread's processor time was the same** with and without it
  (31.81 and 31.73 s), where with nothing drawn the spin had added 4.4 s:
  drawing kept it busy for nearly the whole run, so it can seldom have come
  to VU1's packet before the packet was ready.
- **Every run** was the session at every one of its 167 fingerprints, and
  interpreted 1,063 of the EE's cycles.
- **What the two checks say:** the spin's cost to Jak and Daxter's compiled
  play comes with nothing drawn, which is how its timing runs and how no
  one plays. Whether the spin was to be kept was put to the maintainer
  with this (below).

## The spin kept (2026-12-21)

Put to the maintainer with the second check's result, the question and its
options as they read them:

> What should happen to patch 0007's spin, where PCSX2's GS thread waits up
> to 50 µs for VU1's work before sleeping? Timed in turns on Jak and Daxter:
> drawn with Vulkan, as players play, it cost nothing measurable (0.7%
> faster with it, inconclusive). With nothing drawn, as Jak and Daxter's
> timing runs, it cost about 2%. It makes Killzone's first fight 15.4%
> faster.
>
> - Keep it as it is (Recommended): Players always have a picture drawn,
>   and with one it cost nothing measurable. Nothing more to do; the
>   records say so.
> - Look into a narrower spin: A new step later: spin only where it helps,
>   or for less time. It would be timed on Killzone's first fight and on
>   Jak and Daxter, with and without a picture. Perhaps a day of work and a
>   few hours of the computer.
> - Take it out: The next release drops patch 0007. Jak and Daxter's timing
>   with nothing drawn gets its 2% back; Killzone's first fight loses its
>   15.4%, and its first right turn comes late again.

Their answer, the option they chose:

> Keep it as it is (Recommended)

How it is read: patch 0007 stays as it is, on `main` and in the releases
after 0.13, and no step is made to narrow it. Jak and Daxter's timing keeps
drawing nothing, as before, its ratio with the spin's cost in it; the notes
of 0.13 say so in the sentence added.

## The session's choices after the publication, for the maintainer to decide otherwise

- **The checks' rule** is ADR 0095's: a difference is inconclusive within
  two standard errors of none, or where it is no larger than how far one
  runtime's own runs were apart.
- **The spin switched off by PCSX2's own setting,** not by a runtime built
  without patch 0007: the same program on both sides, so that nothing but
  the spin differs.
- **0.12's release files deleted after the first check,** which ran 0.12's
  runtime from them, and before the second, which had no need of it.
- **The three twins** the checks made beside the timed copy (hard links,
  and each side's runtime) are left in place, as the timings' twins before
  them.
