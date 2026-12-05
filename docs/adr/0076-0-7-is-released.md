# ADR 0076: 0.7 is released

- Date: 2026-12-04
- Status: accepted (the maintainer's words, below).

## Context

0.6 was published on 2026-11-30 ([ADR 0071](0071-0-6-is-released.md)). Since
then PS2Native has:

- **Updates that compile again only what they change** of a game
  ([ADR 0072](0072-an-update-compiles-again-only-what-it-changes.md)), and of
  a file only where its code changes
  ([ADR 0073](0073-a-file-is-compiled-again-only-where-its-code-changes.md)).
- **After a session, only the code it met compiled,** in 3 to 12 seconds where
  it took 11 to 89
  ([ADR 0074](0074-after-a-session-only-what-it-met-is-compiled.md)).
- **Loops a program only waits in let pass,** and other costs of the runtime
  taken out
  ([ADR 0075](0075-speed-again-no-compiled-game-slower-than-stock-pcsx2-measured-first.md)):
  Agent Under Fire takes a quarter less time.

PCSX2 is v2.9.198, as in 0.6. The module version is 9 (7 in 0.6): a game's
folder brought up to 0.7 compiles its game's code once in full. The
maintainer's game folders have `54d64c8`'s programs since 2026-12-04, at their
word (ADR 0075).

## Decision

Put to the maintainer on 2026-12-04, the third of five questions
([ADR 0075](0075-speed-again-no-compiled-game-slower-than-stock-pcsx2-measured-first.md)):
"A release, 0.7, after that: ADR 0072 to ADR 0075 for users. About half a day
of the computer, both systems. Recommended: yes." Their answer:

> 3. Yes.

0.7 is made as 0.6 was, by the scripts of ADR 0061, in the order
docs/development.md gives ("A release"):

- **The version** is 0.7 (`version.txt`), committed and pushed.
- **The runtime's profile of play** is made again on each system from the tree
  released, the folders it is trained on brought up to date first.
- **Both downloads** are made from the committed and pushed tree, its runtime
  built with link-time optimization and that profile, every test passing in
  the trees they are made from. Each is unpacked and tried:
  - its runtime reads a disc;
  - its wizard makes a game, and a session is run again from that folder;
  - a folder made by 0.6's own download is brought up to date and compiles
    again.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, before the notes quote a number. Each speed claim says
  which stock PCSX2 it compares with.
- **A draft pre-release on GitHub.**

The session's choices, for the maintainer to decide otherwise:

- **"Yes" is read as far as the draft,** as for 0.4 to 0.6. Publishing it, the
  website and their game folders are put to them then: each is outward-facing
  or theirs.
- **0.7 is a pre-release,** as 0.1 to 0.6 are.
- **The profile of play is made again** from the tree released, as ADR 0047
  has it, though ADR 0075's measurement made one from the same code that
  morning: the runtime released differs from that one by the profiler's own
  code and by its version.
- **The games are timed on the copies ADR 0075 counted anew** with this code
  (`build\measure\kit75\games\<game>-asis`; inside WSL `jak-vut`): their counts
  are of the code released.
- **What comes before the downloads** (the training folders, the profile, the
  build, the tests) is begun before the commit, on the files as they are then
  committed. The downloads are made from the commit.

## Done the same day

docs/app-log.md, "0.7 (ADR 0076)", has the detail.

- **The commit:** `80cd63a`, pushed. The parts before the downloads (the
  training folders, the profile, the build, the tests) ran on the same files,
  begun before it.
- **The training folders,** seven on each system, had nothing to compile: ADR
  0075's measurement had compiled them that morning with this code.
- **The runtime's profile of play** was made again from them on Windows (332 s)
  and on Linux (644 s). Every training run of a session was the session at
  every fingerprint compared.
- **Every test passes in the trees the downloads are made from,** none skipped:
  - Windows: 1,357;
  - Linux: 1,356, and 1,367 in its development tree;
  - the eleven comparisons of `dma/vif/stcycl`, disabled with this runtime, did
    not run.
- **The downloads:**
  - `PS2Native-0.7-windows-x64.zip`, 115,498,767 bytes;
  - `PS2Native-0.7-linux-x64.tar.xz`, 144,766,604 bytes;
  - their licences name 0.7, the commit, and PCSX2 v2.9.198 with PS2Native's
    two changes.
- **Each download, unpacked and tried:**
  - its runtime read a `.chd`;
  - its wizard made Jak and Daxter from its disc image, and then found that
    folder up to date;
  - a session of the maintainer's, run again whole from that folder, was the
    session at every one of its 167 fingerprints, the same machine on both
    systems (41,554,654,904 EE cycles, as with 0.6's downloads).
- **The update path:** a folder made by 0.6's own download was brought up to
  date by 0.7's wizard and compiled again. On both systems the start of a
  session run again from it was the session at every fingerprint compared, and
  the wizard, asked again, found it up to date.
- **The release's runtime, timed** on the maintainer's sessions against stock
  PCSX2 v2.9.198 with its VU thread on, built as its releases are; the compiled
  game with VU1 on PCSX2's VU thread. Ten rounds in turns, the means:

  | Game | Stock PCSX2 | 0.7 | Ratio | 0.6's |
  |---|---:|---:|---:|---:|
  | Jak and Daxter | 33.94 s | 32.30 s | 0.95 | 0.97 |
  | Gran Turismo 3 | 18.34 s | 18.59 s | 1.01 | 1.02 |
  | Agent Under Fire | 26.92 s | 21.00 s | 0.78 | 0.97 |
  | Killzone | 33.18 s | 31.25 s | 0.94 | 0.94 |
  | Jak and Daxter, under WSL 2 | 36.22 s | 35.58 s | 0.98 | 0.98 |

  Agent Under Fire's runs, stock and compiled, part from the session, as that
  game's runs do with the thread on. Every other run was the session at every
  fingerprint.
- **A game's first sessions take about 5% longer on Windows than with 0.6:**
  Jak and Daxter's session whole, as a first session, 208.4 s against 198.7 s,
  the means of four runs each, alone on the computer and in turns. The work is
  the same, count for count, and so is the code where the time went, the
  vector units' interpreter, instruction for instruction: only its address in
  the runtime differs, as the code before it grew. The profile of play is not
  the cause: 0.7's code built with 0.6's profile takes as long. Compiled play
  does not use that interpreter. Inside WSL the release's checks took 210 s
  where 0.6's took 215.
- **The draft:** a pre-release on GitHub on `80cd63a`, both files and the
  notes, which say the first sessions' 5% among the known limits.

## The maintainer's answers

Put to them with the draft: publish 0.7 as drafted; keep the first sessions'
sentence in the notes; once it is published, as with 0.6, make their PS2Native
folders on both systems again from the release, give their eight game folders
its programs, move the website and the README to it, and commit and push the
records; and, as a step after the release, measured first, beside ADR 0075's
fifth answer, make the vector units' interpreter's speed not depend on where it
lies. Their words, on 2026-12-04:

> 1. Yes 2. Yes 3. Yes 4. Ok.

How they were read:

- **"1. Yes":** the session publishes it, as it did 0.6.
- **"2. Yes":** the notes stay as drafted.
- **"3. Yes":** their PS2Native folders, `build\kit` and inside WSL
  `build/PS2Native`, are made again from `80cd63a`, and their game folders
  brought up to date by that folder's wizard: the eight of `build\kit\games`
  (inside WSL there are none). The website and the README name 0.7, its files
  and its figures, in a commit with the records of the release.
- **"4. Ok.":** after the release, the measurement of ADR 0075's fifth answer
  (where Gran Turismo 3's system instructions and dispatcher take 0.6 s more
  than under PCSX2's recompilers) and a step that keeps the interpreter's speed
  from depending on its address, both measured first, each change put to them
  before it goes into a folder or a release. The session's choice, for the
  maintainer to decide otherwise: the trial trees and folders that found the
  5% (`build\measure\tree-p06`, `tree-p07`, `tree-s06`, `build\measure\first07`)
  are kept for that step.

Done the same afternoon, docs/app-log.md, "The maintainer's answers, and 0.7
published (2026-12-04)", has the detail:

- **Published** at 16:13 UTC, a pre-release, the tag `v0.7` on `80cd63a`. Both
  files download whole for someone not signed in.
- **Their PS2Native folders** are the downloads' folders file for file (492 and
  597 files), their games and PCSX2's patches aside. The licences in each name
  0.7 and `80cd63a`.
- **A recompiler built from 0.6's sources** had first gone into `build\kit`: the
  trial build of 0.6's runtime had rebuilt the tools tree every tree shares. It
  was found by that comparison before any game compiled with it, the tools were
  built again, and the folder made again.
- **Their game folders,** the eight on Windows, were brought up to date by that
  folder's wizard; none had anything to compile. Where a session could be run
  again, its start was the session at every fingerprint compared; asked again,
  the wizard changed nothing; their memory cards are unchanged.
- **The website and the README** moved to 0.7.

## The notes corrected

Put to them once 0.7 was out: its notes say that after a session the code it met
is compiled "in seconds where it took a minute or more", where one of their two
examples is 52 s; correct it to "up to a minute and a half", marked as a
correction. Their answer, on 2026-12-04:

> 1. Ok

How it was read: that phrase alone, on GitHub, marked as 0.2's corrections were;
the release's tag, its files and the rest of its notes as published. Done at
16:47 UTC (`gh release edit v0.7 --notes-file`): "in seconds where it took up to
a minute and a half (corrected on 2026-12-04, where it said "a minute or
more")". Both texts are kept: `build\release\notes-0.7.md` as published,
`notes-0.7-corrected.md` as it is now.
