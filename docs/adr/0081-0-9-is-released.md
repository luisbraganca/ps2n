# ADR 0081: 0.9 is released

- Date: 2026-12-07
- Status: accepted (the maintainer's words, below); published on 2026-12-07.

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

## Made, timed and published (2026-12-07)

Made from `30a89a8` by the release's scripts (`docs/app-log.md`, "0.9 (ADR
0081)"):

- **Every test passing** in the trees the downloads are made from, none
  skipped: 1,429 on Windows and 1,428 on Linux, twelve comparisons disabled.
- **Each download unpacked and tried:** its wizard made Jak and Daxter from the
  disc image, the opening included (331 s on Windows, 309 s inside WSL 2), and
  the maintainer's session ran whole from that folder as the session at every
  fingerprint. A folder made by 0.8 took 0.9's programs and compiled nothing.
- **Timed** against stock PCSX2 v2.9.198 built as its releases are, with its VU
  thread on, ten rounds in turns: Jak and Daxter 0.91, Gran Turismo 3 0.99,
  Agent Under Fire 0.77, Killzone 0.93; under WSL 2, Jak and Daxter 0.96.
- **First sessions against 0.8's,** alone on the computer, three rounds: Jak
  and Daxter 35.5 s where 0.8's took 111.0 s (stock PCSX2 41.8 s), Gran
  Turismo 3 18.7 s where 54.7 s (18.3 s); without the opening, 22% and 7% less
  than 0.8's.

The draft's notes were put to the maintainer, who answered:

> Publish it (Recommended)

The session published the draft as it was, a pre-release, at 11:41:21 UTC: the
tag `v0.9` on `30a89a8`. Then, as ADR 0080's third answer has it, their
PS2Native folders were made again from the release's commit on both systems,
each the same as its download file for file, and their eight game folders were
given 0.9's programs, compiling nothing; the website and the README moved to
0.9.

## 0.8's release files and the step's copies deleted (2026-12-07)

After publishing, two more questions were put to the maintainer, each with a
recommendation: whether to delete 0.8's release files, only the last release's
being kept (docs/development.md, "A release"), and the copies ADR 0080's and
0.9's measurements had made. Their answers:

> Yes, delete them (Recommended)

to both. How they were read:

- **0.8's release files,** after a look at what they held (no link on Windows,
  no memory card or session on either system; inside WSL the toolchain's links,
  removed as links): on Windows its folder for others, both downloads and the
  folders `check`, `first-kit`, `from-earlier` and `shots`; inside WSL its
  folder for others, the tarball, `check`, `first-kit` and `from-earlier`. Their
  logs, and inside WSL its pace record, are kept, as 0.7's were.
- **The measurement copies:** in `build\measure` the folders the step made
  games and PS2Native folders in (`first80`, `first80o`, `first80g`,
  `first09`) and its three trial build trees (`tree-f80`, `tree-p80`,
  `tree-count80`), and inside WSL `build/measure/first80o-linux`; their memory
  cards and sessions were the measurements' own copies. Their logs, scripts,
  pictures and results are kept.
- **The next release's `-Earlier`** is the game in 0.9's `check` folder, on each
  system.
