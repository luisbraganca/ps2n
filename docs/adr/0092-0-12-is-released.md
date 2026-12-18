# ADR 0092: 0.12 is released

- Date: 2026-12-18
- Status: accepted (the maintainer's answers, below); published on 2026-12-18.

## Context

0.11 was published on 2026-12-09 ([ADR 0085](0085-0-11-is-released.md)).
Since then `main` has:

- **ADR 0091's work:** code a program loads captured as what was in memory
  together and compiled as code of its own, `blockStart()`'s answers kept with
  the block, VU0 gone on with where it stopped and its waits let pass, what was
  compiled from single blocks captured again
  ([ADR 0091](0091-code-a-program-loads-is-compiled-as-what-was-in-memory-together.md)).
  On copies, Ratchet & Clank 2's session of 67 minutes took 1.05 times stock
  PCSX2's time, where 0.11 took 2.86 times.
- **Two changes to PCSX2's code that alter a result of a run,** in no release
  yet: a VU0 micro program starts with the current status flags
  ([ADR 0087](0087-vu0-micro-programs-start-with-the-current-status-flags-the-correction-carried-after-30-days.md),
  `patches/pcsx2/0005`), and a masked VIF unpack reads its own mask tables
  ([ADR 0088](0088-a-masked-vif-unpack-reads-its-own-mask-tables-pcsx2s-correction-carried.md),
  `patches/pcsx2/0006`).
- **Jak II – Renegade and Ratchet & Clank 2** tried, thirteen games in all
  ([ADR 0090](0090-jak-ii-and-ratchet-and-clank-2.md)).

ADR 0089's work was kept out and is not in it. PCSX2 is v2.9.198, as in 0.11.
The module version is 9, as in 0.11, but a header every file of a game's EE
code includes changed (`runtime/include/ps2n/recomp.h`): a game's folder
brought up to 0.12 compiles its EE code again, once, and counts its play once
more after its next session (ADR 0072, ADR 0091).

## Decision

Put to the maintainer on 2026-12-18 with ADR 0091's results, six questions.
The second: "**Release 0.12 with this work.** The release counts the profile
again and times everything. *Recommended: yes.*" The third: "**Bring your game
folders up to date after that release.** Ratchet, Jak II and Jak 3 gain the
most. *Recommended: yes.*" The sixth: "**The 25 GB of copies.** *Recommended: keep
them until the release, then delete them.*" Their answers:

> 2. Yes    3. Yes

> 6. Keep them until the release only, then delete them.

How they are read: 0.12 is made as 0.11 was, by the scripts of ADR 0061, in
the order docs/development.md gives ("A release"):

- **The version** is 0.12 (`version.txt`), committed and pushed with this
  record.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, none skipped; each is unpacked and
  tried, and a folder made by 0.11 is brought up to date by it.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, with its VU thread on, before the notes quote a number.
- **A draft pre-release on GitHub,** its notes read by the maintainer first,
  as for every release ("A release", steps 6 to 8). It is published at their
  word.
- **After it is published:** their PS2Native folders are made again from the
  release's commit on both systems and their game folders brought up to date
  with it; the website and the README move to 0.12; ADR 0091's copies in
  `build\measure\rt91` are deleted, their logs and scripts kept.

The session's choices, for the maintainer to decide otherwise:

- **The runtime's profile of play** is made again on each system from the tree
  released, as for every release since 0.4: ADR 0091 changed the interpreter's
  own functions, whose counts a profile of 0.11's code no longer has.
- **The timed copies' captures and counts are made anew** with 0.12's
  programs before that profile is made, as a folder brought up to date has
  them after its next session (docs/development.md, "Compiled games timed
  against stock PCSX2"): on Windows the four of
  `build\measure\kit75\games\<game>-asis`, inside WSL `jak-vut`. Each one's
  timed session is run once with 0.12's runtime, what the run met is given to
  the folder as the record of a session, and the folder's own compile compiles
  it, counts once more and compiles with the counts. Timed without, they would
  have code their sessions meet interpreted, and counts of 0.11's code.
- **Ratchet & Clank 2's recording is timed whole** on 0.12's runtime, in turn
  with stock PCSX2, on ADR 0091's copy of the folder, since the notes give its
  number.
- **0.12 is a pre-release,** as every version before it.
- **First sessions are not timed again against 0.11's:** ADR 0091 timed them on
  this code with a profile counted on it, as a release counts it (0.4% and
  0.2% longer). Each download's check runs a session whole from the folder its
  wizard made, as before: a check, not a timing.
- **The three training folders of `build\measure\kit15\games`** that hold ADR
  0089's modules are brought up to date by the release's `training` part, as
  ADR 0091's fifth answer has it.

## Made and tried (2026-12-18)

Both downloads were made from `93dc9d6`, the tree differing from it in no
file, by the parts of docs/development.md ("A release"), each on its own
system, with the timed copies' captures and counts made anew between the
`training` and `profile` parts (`build\measure\release-12-a.ps1`,
`release-12-linux.ps1`, `release-12-linux-count.sh`):

- **The training folders,** seven on each system, were brought up to date by
  the wizard of a first PS2Native folder made from the tree, and their own
  `ps2n-remake --before-play` compiled what 0.12 changes in their code, 12 to
  94 s each on Windows: of the files 0.12 could change, 66 of Jak and
  Daxter's 147 came to other code than 0.11's, 27 of Gran Turismo 3's 102, 1
  of Killzone's 84, none of Agent Under Fire's 167, and 67 to 73 of the 77 of
  the three of `kit15`, which held ADR 0089's modules.
- **The timed copies,** four on Windows and `jak-vut` inside WSL, each ran its
  timed session with 0.12's runtime, the session at every fingerprint compared
  (Agent Under Fire's parting at frame 1,900 with the VU thread on, as always,
  ADR 0051), and compiled what the run met, counted once more on the session
  it had counted on before, and compiled with the counts: 196 to 424 s each on
  Windows, 546 s inside WSL 2 on half the processors.
  Jak and Daxter's module went from 34.3 to 41.0 MB, Gran Turismo 3's from
  15.2 to 20.2 MB. Agent Under Fire's code had come out the same, so that it
  had nothing to count again; counted all the same, its counts and its module
  came out the same size.
- **The runtime's profile of play,** counted anew from the same seven training
  runs: 390 s on Windows, 5,649 functions (0.11's: 5,594); 1,067 s inside WSL
  2, 5,301 functions (0.11's: 5,259). The profiles before are kept beside them
  (`build\pgo\runtime-windows-before-0.12.profdata`,
  `build/pgo/runtime-linux-before-0.12.profdata`). Each release tree built
  with them lost the counts of one function, PCSX2's `GSTextureCache::Move`
  (48 counts), and none of PS2Native's.
- **The tests,** none skipped, none disabled: 1,646 passed on Windows and 1,645
  on Linux in the trees the downloads are made from; 1,569 of 1,569 in Linux's
  development tree; the tools' unit tests, 4 on each system.
- **Each download, unpacked,** read a disc with its runtime and made Jak and
  Daxter from its disc image with its wizard, the opening played and compiled
  (340 s on Windows, 318 s inside WSL 2), and the maintainer's session ran
  whole from that folder as the session at every one of its 167 fingerprints.
- **A folder 0.11's download made,** brought up to date by 0.12's wizard,
  compiled its code again (332 of 370 files; 48 s on Windows, 28 s inside WSL
  2) and ran as the session.

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.12-windows-x64.zip` | 115,626,452 | `c3c0f7712626ba12ae6a4a269bc3de763d8bb71f207b7b9acc791b6dca1ae674` |
| `PS2Native-0.12-linux-x64.tar.xz` | 145,330,048 | `9c608db8d69cd31cd924e0d08c02f2cb091a262a02c6adc7588f4a07c2d64d41` |

## Timed and published (2026-12-18)

- **Timed** alone on the computer, ten rounds in turns, against stock PCSX2
  v2.9.198 built as its releases are, with its VU thread on, the timed copies'
  captures and counts made anew: Jak and Daxter 0.91, Gran Turismo 3 0.99,
  Agent Under Fire 0.77, Killzone 0.94 (0.11: 0.91, 0.99, 0.76, 0.93); under
  WSL 2, Jak and Daxter 0.97 (0.11: 0.97). No block of IOP or micro code ran
  interpreted in the compiled runs, and at most 1,063 of the EE's
  41,554,654,904 cycles, Jak and Daxter's, where 0.11's timing had 2,281,429.
- **Ratchet & Clank 2's recording,** run whole on ADR 0091's copy of the
  folder by the release's runtime and by stock PCSX2 in turns, both with the
  VU thread on: 1.06 times stock PCSX2's time over two rounds (765.3 and
  792.6 s against 753.1 and 718.6 s; from one run to the next in turn 1.02 to
  1.10), every run the session at all 4,796 fingerprints with the recording's
  final picture and sound. ADR 0091 had 1.05 from one pair; runs of the same
  program differed by up to 5% here, so the second round was added. A first
  run of the release's runtime (794.9 s) had a search of the repository by
  the session beside it for two of its 13 minutes, and is not counted.
- **The notes,** `build\release\notes-0.12.md`, written from 0.11's and these
  records, were on the draft for the maintainer to read (`release.ps1 -Parts
  draft`, 14:07 UTC, the tree differing from `93dc9d6` in no file).
- **Put to the maintainer** with the draft, two questions, each with a
  recommendation. The first: "**Publish 0.12 as the draft has it?**
  *Recommended: yes.* After that I carry out your answers of this morning"
  (their PS2Native folders made again from the release on both systems, their
  game folders brought up to date, the website and the README moved to 0.12,
  the records committed, the 25 GB of copies deleted, their logs and scripts
  kept). The second: "**0.11's release files** take 2.0 GB on Windows and
  3.2 GB inside WSL. Delete them, keeping their logs? *Recommended: yes,* as
  with 0.10's." Their answers:

  > 1. Yes 2. Yes

- **Published** at 14:25:10 UTC by the session (`gh release edit v0.12
  --draft=false`), a pre-release, the tag `v0.12` on `93dc9d6`, its notes as
  the maintainer had them on the draft. Both files were fetched without
  signing in, at their sizes; GitHub gives them as 110 MB and 139 MB.

## Their folders, 0.11's files and ADR 0091's copies (2026-12-18)

Done as their answers asked, the same afternoon, no game running:

- **Their PS2Native folders** made again from `93dc9d6` on both systems, each
  holding its download's files and no other, games and PCSX2's patches aside
  (`build\measure\release-12-theirs.ps1`, 14:25 UTC).
- **Their game folders,** eleven, given its programs and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`, 14:26 to 14:37
  UTC). Each one's own compile compiled what 0.12 changes in its code, 10 to
  199 s. The start of a session of each of the ten that have one, run again
  with the new programs, was the session at 18 of 18 fingerprints; every
  memory card is as it was, and every session is there. Gran Turismo 3, Jak 3,
  Jak II, Primal, Ratchet & Clank 2 and SSX Tricky count once more after their
  next session of 3 minutes. The question had said twelve folders: Secret
  Agent Clank's, given 0.11 with the others on 2026-12-09, was no longer in
  `build\kit\games`.
- **0.11's release files** deleted on both systems but for their logs, after a
  look at what they held: no memory card and no session; inside WSL eight
  links to the maintainer's BIOS dumps, removed as links first, the dumps as
  they were after. 2,041,956,014 bytes on Windows and 3,365,883,710 inside WSL.
- **ADR 0091's copies** in `build\measure\rt91` deleted, 27.9 GB: the copies
  of the games' folders, the trial trees, runtimes, modules and kits. Its one
  junction, to ADR 0090's copy (`rc2-90\stock`), was removed as a link first,
  and what it pointed to is as it was. Kept: its scripts and logs and its
  small records (captures, profiles, Jak II's recording), 76 MB.
- **The website and the README** moved to 0.12: the downloads, the speed,
  Ratchet & Clank 2's figures in the download section's lead, and PS2Native's
  six changes to PCSX2's code.

## A sentence of the notes corrected (2026-12-18)

- **One sentence of the published notes was wrong,** under "Games made with
  an earlier version": "In that session, a game that loads its code as it
  plays meets that code as new once more: it runs interpreted, a little
  slower, until the game compiles it when you close it, and from then on it
  runs compiled." In the first session after an update, what an earlier
  version compiled of such code, from single blocks or as versions of the
  executable's functions, runs compiled. It is written down again with what it
  leads to, as no new code, so that neither the notice nor the menu over the
  game speaks of it, and the compile after the session holds it as overlays
  (ADR 0091; docs/execution-model.md, "What was captured as single blocks is
  captured again").
- **Put to the maintainer,** with the sentence to take its place, and the
  recommendation to replace it. Their answer, the option they chose:

  > Yes, correct it (Recommended)

- **Corrected** at 14:44:38 UTC (`gh release edit v0.12 --notes-file`): "In
  that session, a game that loads its code as it plays runs that code
  compiled, as before, and writes it down once more; when you close the game,
  it compiles it the new way." The tag, the files and every other line are as
  they were. The notes as first published are kept beside the corrected ones
  (`build\release\notes-0.12-as-published.md`).
