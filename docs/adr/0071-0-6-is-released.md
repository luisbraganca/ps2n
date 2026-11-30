# ADR 0071: 0.6 is released

- Date: 2026-11-30
- Status: accepted (the maintainer's words, below).

## Context

0.5 was published on 2026-11-28 ([ADR 0063](0063-0-5-is-released.md)). The
maintainer's game folders hold `5130f72`'s programs. Since 0.5, PS2Native has:

- **A second controller,** for a second player, put into port 2 while a game
  runs
  ([ADR 0064](0064-a-second-controller-for-a-second-player.md)).
- **PCSX2's settings the wizard held fixed, made changeable,** each found
  followed and checked against stock PCSX2, in seven steps
  ([ADR 0069](0069-pcsx2s-settings-ps2native-fixed-followed-one-by-one-three-speed-hacks-first.md)).
  On the way micro code in the VUs' Extra clamping modes was put right.
- **The pointer hidden** over a game in full screen while it is still
  ([ADR 0068](0068-the-pointer-hides-over-a-game-in-full-screen-while-it-is-still.md)).
- **PS2Native's icon** on the wizard's windows
  ([ADR 0066](0066-the-wizards-windows-carry-ps2natives-icon.md)).

PCSX2 is v2.9.198 and the module version 7, as in 0.5.

## Decision

Put to the maintainer on 2026-11-30, the last of four questions
([ADR 0070](0070-the-default-modes-fpu-results-clamped-only-where-that-changes-them-measured-first.md)):
what next, with a release, 0.6, recommended, publishing it still to wait for
their word, and a pause otherwise. Their answer:

> 4. Yep let's handle next release

0.6 is made as 0.5 was, by the scripts of ADR 0061, in the order
docs/development.md gives ("A release"):

- **The version** is 0.6 (`version.txt`), committed and pushed.
- **The runtime's profile of play** is made again on each system from the tree
  released, the folders it is trained on brought up to date first.
- **Both downloads** are made from the committed and pushed tree, its runtime
  built with link-time optimization and that profile, every test passing in
  the trees they are made from. Each is unpacked and tried:
  - its runtime reads a disc;
  - its wizard makes a game, and a session is run again from that folder;
  - a folder made by 0.5's own download is brought up to date and compiles
    again.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, before the notes quote a number. Each speed claim says
  which stock PCSX2 it compares with.
- **A draft pre-release on GitHub.**

The session's choices, for the maintainer to decide otherwise:

- **"Handle" is read as far as the draft,** as for 0.4 and 0.5. Publishing it,
  the website and their game folders are put to them then: each is
  outward-facing or theirs.
- **0.6 is a pre-release,** as 0.1 to 0.5 are.
- **Their game folders keep `5130f72`'s programs** unless they say otherwise.
- **The website's downloads and the README** move to 0.6 only after it is
  published.
- **The games are timed compiled for how they are played as 0.6 has them.** The
  copies 0.5 was timed on had counts of 2026-11-22, of code that has changed
  since, which a copy, unlike a folder someone plays from, does not count anew
  by itself (ADR 0070). On Windows the four copies of ADR 0070's measurement
  (`build\measure\kit75\games\<game>-asis`), counted anew and, for Agent Under
  Fire, with its captures made anew, take the place of `kit15`'s, for the
  timing and for the profile's training runs. Inside WSL the copy timed is
  counted anew, and Agent Under Fire's has its captures made anew. The notes
  say so beside 0.5's figures.
- **What comes before the downloads** (the training folders, the profile, the
  build, the tests) is begun before the commit, on the files as they are then
  committed. The downloads are made from the commit.
