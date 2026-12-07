# ADR 0081: 0.9 is released

- Date: 2026-12-07
- Status: accepted (the maintainer's words, below); in the making.

## Context

0.8 was published on 2026-12-05 ([ADR 0079](0079-0-8-is-released.md)). Since
then PS2Native has
([ADR 0080](0080-first-sessions-faster-interpreters-and-a-games-opening-compiled-first.md)):

- **Faster interpreters,** no result of a run changed: the vector units' steps
  carried out by functions of their own, made for their clamping modes, the
  commonest pairs by one; the EE's blocks linked to the block that followed
  them, their steps carried out by functions of their own. With the VU thread
  on, first sessions take 22% less time in Jak and Daxter, 8% in Gran Turismo
  3 and 25% in Killzone, and on the development computer every one keeps the
  console's pace. Compiled play is unchanged.
- **The wizard plays a new game's opening by itself** and compiles what it met
  before the game is first played: Jak and Daxter's first session in about
  35 s, Gran Turismo 3's in 18.5 s, as long as stock PCSX2's or less, for up to
  five minutes more in the wizard.

PCSX2 is v2.9.198, as in 0.8. The module version is 9, as in 0.8, and no
header a game's code includes has changed: a game's folder brought up to 0.9
compiles nothing for it.

## Decision

Put to the maintainer on 2026-12-07, the second of the step's questions (ADR
0080): "Make release 0.9 with it? It would be made as 0.8 was: both systems,
every test, timed against stock PCSX2, and the notes shown to you before
anything is published. The website and the README would move with it." Their
answer:

> Yes, make 0.9 (Recommended)

0.9 is made as 0.8 was, by the scripts of ADR 0061, in the order
docs/development.md gives ("A release"):

- **The version** is 0.9 (`version.txt`), committed and pushed with ADR 0080's
  changes and records.
- **The runtime's profile of play** is made again on each system from the tree
  released: the new interpreters' functions have no counts in 0.8's.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, each unpacked and tried as 0.8's
  were: its wizard now plays the game's opening too.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, before the notes quote a number; each speed claim says
  which stock PCSX2.
- **A draft pre-release on GitHub,** its notes read by the maintainer first;
  published at their word. Then their PS2Native folders made again from its
  commit and their game folders brought up to date (ADR 0080's third answer),
  and the website and the README moved to 0.9, in a commit of its own with the
  records.

The session's choices, for the maintainer to decide otherwise:

- **"Yes" is read as far as the draft,** as for 0.4 to 0.8: publishing is put
  to them with the notes. Their folders, the website and the README come after
  it without another question, those answers having been given.
- **0.9 is a pre-release,** as 0.1 to 0.8 are.
- **The games are timed on the copies ADR 0075 counted anew**
  (`build\measure\kit75\games\<game>-asis`; inside WSL `jak-vut`), as for 0.7
  and 0.8.
- **First sessions are compared with 0.8's** on folders made from the disc
  alone, with nothing else running: 0.9's made with `ps2n-wizard --no-opening`
  as well as with its opening, since 0.8 had none.
