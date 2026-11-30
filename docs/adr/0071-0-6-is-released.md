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

## Done the same day

docs/app-log.md, "0.6 (ADR 0071)", has the detail.

- **The commit:** `70e1701`, committed and pushed at 18:49 UTC. ADR 0070's
  record went in with it.
- **The training folders** were brought up to date with that tree's programs and
  compiled, seven on each system. Inside WSL, Agent Under Fire's captures and
  Jak and Daxter's counts were made anew.
- **The runtime's profile of play** was made again from them on Windows (786 s)
  and on Linux (913 s). Every training run of a session was the session at every
  fingerprint compared.
- **Every test passes in the trees the downloads are made from,** none skipped:
  - Windows: 1,275;
  - Linux: 1,274, and 1,285 in its development tree;
  - the eleven comparisons of `dma/vif/stcycl`, disabled with this runtime, did
    not run.
- **The downloads:**
  - `PS2Native-0.6-windows-x64.zip`, 115,389,941 bytes;
  - `PS2Native-0.6-linux-x64.tar.xz`, 144,466,384 bytes;
  - their licences name 0.6, the commit, and PCSX2 v2.9.198 with PS2Native's
    two changes.
- **Each download, unpacked and tried:**
  - its runtime read a `.chd`;
  - its wizard made Jak and Daxter from its disc image, and then found that
    folder up to date;
  - a session of the maintainer's, run again whole from that folder, was the
    session at every one of its 167 fingerprints, the same machine on both
    systems (41,554,654,904 EE cycles, as with 0.5's downloads).
- **The update path:** a folder made by 0.5's own download was brought up to date
  by 0.6's wizard and compiled again. On both systems the start of a session run
  again from it was the session at every fingerprint compared, and the wizard,
  asked again, found it up to date.
- **The release's runtime, timed** on the maintainer's sessions against stock
  PCSX2 v2.9.198 with its VU thread on, built as its releases are; the compiled
  game with VU1 on PCSX2's VU thread. Two timings of two rounds in turns, the
  ratios of their means, which was decided before the second was run:

  | Game | Stock PCSX2 | 0.6 | Ratio | 0.5's |
  |---|---:|---:|---:|---:|
  | Jak and Daxter | 34.04 s | 32.93 s | 0.97 | 0.98 |
  | Gran Turismo 3 | 18.64 s | 19.00 s | 1.02 | 1.01 |
  | Agent Under Fire | 26.78 s | 26.05 s | 0.97 | 0.98 |
  | Killzone | 33.54 s | 31.50 s | 0.94 | 0.95 |
  | Jak and Daxter, under WSL 2 | 36.67 s | 35.87 s | 0.98 | 0.98 |

  - **0.5's figures** were timed with counts of play older than its code, 0.6's
    with counts made anew (ADR 0070).
  - **Agent Under Fire's runs,** stock and compiled, part from the session at
    frame 1,900, as that game's runs do with the thread on. Every other run was
    the session at every fingerprint. Nothing of a compiled run was interpreted.
- **0.6's runtime against 0.5's own,** on the same modules, six rounds in turns:
  Jak and Daxter +0.4%, Killzone 0.0%, Gran Turismo 3 -0.7%, Agent Under Fire
  +0.2% (the sign: 0.6's against 0.5's; each but Gran Turismo 3's inside the
  standard error). The profile's training runs weighed differently were tried
  on the way, and gave nothing that ten rounds more could show: the profile
  stays as the scripts make it.
- **The draft:** a pre-release on GitHub on `70e1701`, both files and the notes,
  for the maintainer to read and publish. Its files' SHA-256, as GitHub gives
  them, are the downloads'.

## The maintainer's answers

Put to them with the draft: publish 0.6, by them or by the session; once it is
published, move the website and the README to it, committed and pushed with
the release's records; give their game folders 0.6's programs. Their words, on
2026-11-30: "1. Yes", "2. Yes", "3. Yes".

How they were read:

- **"1. Yes":** the session publishes it, as it had offered to.
- **"2. Yes":** the website and the README name 0.6, its files and its figures,
  in a commit with the records of the release, as 0.5's did.
- **"3. Yes":** their PS2Native folders are made again from `70e1701`, and their
  game folders brought up to date by that folder's wizard: the eight of
  `build\kit\games` on Windows. Inside WSL, `build/PS2Native/games` has none.

Done the same evening, docs/app-log.md, "Published, and the maintainer's
folders given its programs (2026-11-30)", has the detail:

- **Published** at 22:25 UTC, a pre-release, the tag `v0.6` on `70e1701`. Both
  files download for someone not signed in, at their sizes.
- **Their PS2Native folders,** `build\kit` and inside WSL `build/PS2Native`, are
  the downloads' folders file for file (491 and 596 files), their games and
  PCSX2's patches aside. The licences in each name 0.6 and `70e1701`.
- **Their game folders,** the eight on Windows, were brought up to date by that
  folder's wizard, each compiling its game again. Where a session could be run
  again, its start was the session at every fingerprint compared; asked again,
  the wizard changed nothing; their memory cards are unchanged.
- **The website and the README** moved to 0.6.

## The old files deleted afterwards

Put to them once 0.6 was out: delete the files nothing uses any more, about 16
GB: 0.5's release files on both systems, and the measurement copies no list
names (`kit74`, and `kit15`'s copies of the four timed games, whose place
`kit75`'s took). Recommended: yes. Their answer, on 2026-11-30:

> 2. Yes

How it was read: those files, and nothing else. Before anything was deleted,
every session and memory card in them was found to be the same bytes
elsewhere (29 of them), and every disc, folder and session the lists name to
be there. docs/app-log.md, "The old files deleted (2026-11-30)", has the
detail.

The other question put with it was whether to check PCSX2's newest version,
v2.9.206. Put again when the deletion was reported, with whether to commit its
record, their words were, the same day:

> 1. Yes
> 2. Nah don't bother.

How they were read: this record is committed and pushed, and the newest version
is not looked into.
