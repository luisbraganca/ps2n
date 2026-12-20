# ADR 0096: 0.13 is released

- Date: 2026-12-20
- Status: accepted (the maintainer's answer, below); made as far as a draft.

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
