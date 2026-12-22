# ADR 0099: 0.14 is released

- Date: 2026-12-23
- Status: accepted (the maintainer's answer, below); made as far as a draft.

## Context

0.13 was published on 2026-12-21 ([ADR 0096](0096-0-13-is-released.md)).
Since then `main` has:

- **ADR 0097's work:** less processor time for VU0 and the IOP during
  compiled play. VU0's clamp mode is compiled into a folder's code, the mode
  its game is played in, and the IOP's module is linked in the order a
  folder's sessions ran its blocks, most first
  ([ADR 0097](0097-less-processor-time-for-vu0-and-the-iop-during-compiled-play-in-five-games.md)).
  On copies, against 0.13's code, at each game's pace: both together 1.0 to
  2.7% less of the CPU thread in Ratchet & Clank 2, Jak II, Jak 3, Gran
  Turismo 3 and Killzone, with no more late frames; uncapped, 2.75 to 4.0%
  less in four of them, Gran Turismo 3 inconclusive.
- **ADR 0098's website:** setup, a searchable list of tested games and the
  downloads first
  ([ADR 0098](0098-the-website-shows-tested-games-and-setup.md)). Nothing
  in the downloads changes with it.

PCSX2 is v2.9.198, with PS2Native's seven changes to its code, as in 0.13.
The module version is 9, as in 0.13, but what a game's compiled code is made
from has changed: the recompiler, `runtime/include/ps2n` (`recomp.h`,
`ops_vu0.h`) and the wizard. A folder brought up to date compiles all its
EE code again, and the functions holding VU0 instructions lose their counts
of play until it counts again after its next session; after its first
session with 0.14 it links its IOP module in the order that session ran it.

## Decision

Put to the maintainer on 2026-12-23 with ADR 0097's results, eight
questions. The sixth to the eighth:

6. "Release it as 0.14? I recommend yes. It costs a few hours of the
   computer for the release checks, and each folder recompiles its game
   code at the update."
7. "Give your eleven game folders the new programs? I recommend doing it
   with the release, not before."
8. "Delete the measurement copies in `build\measure\vi97` (game copies,
   runtimes and kit), keeping the scripts, logs and notes? I recommend
   after the release, as with 0.13's."

Their answers:

> 1. Yes
> 2. Yes
> 3. Not now
> 4. Yes
> 5. Yes
> 6. Yes
> 7. With the release
> 8. After the release

How the sixth to the eighth are read: 0.14 is made as 0.13 was, by the
scripts of ADR 0061, in the order docs/development.md gives ("A release"),
once ADR 0097's work is committed and pushed:

- **The version** is 0.14 (`version.txt`), committed and pushed with this
  record.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, none skipped; each is unpacked and
  tried, and a folder made by 0.13 is brought up to date by it.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, with its VU thread on, before the notes quote a number.
- **A draft pre-release on GitHub,** its notes read by the maintainer first,
  as for every release ("A release", steps 6 to 8). It is published at their
  word.
- **After it is published:** their PS2Native folders on both systems are
  made again from its commit, and their eleven game folders brought up to
  date from them (the seventh answer); the website and the README move to
  0.14; `build\measure\vi97`'s copies are deleted, its scripts, logs and
  notes kept (the eighth).

The session's choices, for the maintainer to decide otherwise:

- **The runtime's profile of play** is made again on each system from the
  tree released, as for every release since 0.4: ADR 0097 changed functions
  of the EE's and the IOP's providers, whose counts 0.13's profile does not
  match.
- **The timed copies are counted again, and given the IOP's order,** between
  the `training` and the `profile` parts (`build\measure\kit75\games\<game>-asis`,
  inside WSL `jak-vut`), as 0.12's release made their captures and counts
  anew: the update compiles their EE code again, and the counts of their
  functions holding VU0 instructions drop. Each runs its own session, the
  one its counts are made from and not the one timed, with 0.14's runtime,
  writing the IOP's blocks it ran; that list is given to it as the record
  of a session, and its own compile links its IOP module in that order,
  counts once more and compiles with the counts: what a user's folder has
  after a session with 0.14. Their captures are kept: what the games run
  has not changed, and 0.12's release captured what the timed sessions meet.
- **Ratchet & Clank 2's recording is not timed whole again,** as for 0.13:
  ADR 0097's scenes were each timed against 0.13's code on copies, and the
  notes give those figures with what they were held to.
- **First sessions are not timed again against 0.13's,** as for 0.13: each
  download's check runs a session whole from the folder its wizard made, a
  check, not a timing.
- **0.14 is a pre-release,** as every version before it.
