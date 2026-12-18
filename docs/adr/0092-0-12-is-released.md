# ADR 0092: 0.12 is released

- Date: 2026-12-18
- Status: accepted (the maintainer's answers, below); made as far as a draft.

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
