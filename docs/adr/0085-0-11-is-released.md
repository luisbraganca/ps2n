# ADR 0085: 0.11 is released

- Date: 2026-12-09
- Status: accepted (the maintainer's answers, below); published on 2026-12-09.

## Context

0.10 was published on 2026-12-08 ([ADR 0083](0083-0-10-is-released.md)).
Since then PS2Native has
([ADR 0084](0084-what-a-session-meets-after-a-compile-at-the-menu-is-compiled-at-its-end.md)):

- **A defect of 0.10's fixed:** a compile at the menu took the session still
  being played for merged, so what a session met after its last compile at
  the menu was never compiled. A session's record is now merged only once it
  is there (`wizard/merge_plan.h`).
- **The notice of new code only where the game falls behind** the console's
  pace for a few seconds while it runs such code, no longer for any (ADR
  0055): under 98% of the console's frames a second over the last six
  readings of 30 frames, with code met for the first time run in them
  (`host/new_code_notice.h`). It still shows for five seconds, at most once a
  minute.

PCSX2 is v2.9.198, as in 0.10. The module version is 9, as in 0.10, and no
header a game's code includes has changed: a game's folder brought up to 0.11
compiles nothing for it, as the maintainer's folders compiled nothing when
they were given these programs.

## Decision

Put to the maintainer on 2026-12-09, the third of four questions once the
notice was built and checked (ADR 0084): "3. Make release 0.11, carrying
today's merge fix and the new notice? It follows the usual release steps on
both systems (release builds, every test, a check of a game folder). The
README and website change to say the notice shows only when the game slows.
Publishing still waits for your word." The option they chose said "Prepare
the release and its draft notes, and ask you before publishing." Their
answer:

> Yes, prepare 0.11 (Recommended)

How it is read: 0.11 is made as 0.10 was, by the scripts of ADR 0061, in the
order docs/development.md gives ("A release"), as far as the draft:

- **The version** is 0.11 (`version.txt`), committed and pushed with this
  record.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, none skipped; each is unpacked and
  tried, and a folder made by 0.10 is brought up to date by it.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, with its VU thread on, before the notes quote a number.
- **A draft pre-release on GitHub,** its notes read by the maintainer first.
  It is published only at their word.
- **After it is published,** the website and the README move to 0.11 and say
  that the notice shows only where the game slows, in a commit of their own
  with the records.

The session's choices, for the maintainer to decide otherwise:

- **The runtime's profile of play** is made again on each system from the
  tree released, as for every release since 0.4: the host's code run at every
  frame changed (`WatchNewCode`), and 0.10's profile no longer fits it.
- **0.11 is a pre-release,** as every version before it.
- **The games are timed on the copies ADR 0075 counted anew**
  (`build\measure\kit75\games\<game>-asis`; inside WSL `jak-vut`), as for 0.7
  to 0.10.
- **First sessions are not compared again with 0.10's:** neither the
  interpreters nor the opening changed. Each download's check runs a session
  whole from the folder its wizard made, as before: a check, not a timing.
- **Their folders are asked about once it is published:** they already have
  0.11's code (`514c4c6`), but not its profile of play.

## Made and tried (2026-12-09)

Both downloads were made from `10f22cd`, the tree differing from it in no
file, by the parts of docs/development.md ("A release"), each on its own
system:

- **The runtime's profile of play** made again on each system (392 s on
  Windows, 731 s inside WSL 2), the one before kept beside it
  (`runtime-windows-before-0.11.profdata`,
  `runtime-linux-before-0.11.profdata`).
- **The tests,** none skipped: 1,501 passed on Windows and 1,500 on Linux in
  the trees the downloads are made from, the thirteen comparisons of
  `dma/vif/stcycl` disabled as before; 1,440 of 1,440 in Linux's development
  tree; the tools' unit tests, 4 on each system.
- **Each download, unpacked,** made Jak and Daxter from its disc image with its
  wizard, the opening played and compiled (331 s on Windows, 308 s inside WSL
  2), and the maintainer's session ran whole from that folder as the session
  at every one of its 167 fingerprints.
- **A folder 0.10's download made,** brought up to date by 0.11's wizard,
  compiled nothing and ran as the session.

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.11-windows-x64.zip` | 115,576,135 | `1061e2f8d9de9fd9082f34f52cc33cdc00d95eb314bfcc82e88cbccb6e83744a` |
| `PS2Native-0.11-linux-x64.tar.xz` | 145,236,204 | `c6b42a6a484c793d87a52085d6f65dda34b838d6b01826db4ce44b864098e40c` |

docs/app-log.md, "0.11 (ADR 0085)", has the rest.

## Timed and published (2026-12-09)

- **Timed** alone on the computer, ten rounds in turns, against stock PCSX2
  v2.9.198 built as its releases are, with its VU thread on: Jak and Daxter
  0.91, Gran Turismo 3 0.99, Agent Under Fire 0.76, Killzone 0.93 (0.10: 0.92,
  0.99, 0.76, 0.94); under WSL 2, Jak and Daxter 0.97 (0.10: 0.97). No block
  of IOP or micro code ran interpreted in the compiled runs.
- **The notes,** `build\release\notes-0.11.md`, written from 0.10's and these
  records, were on the draft for the maintainer to read. They count eleven
  games tried: Jak 3 (its American release) and Silent Hill 2: Director's Cut
  (its European release), which the maintainer made with 0.9's wizard and
  played with 0.10, are among them.
- **Put to the maintainer** with the draft, three questions, each with a
  recommendation. The first: "1. 0.11's draft is on GitHub (visible only to
  you until published): github.com/luisbraganca/ps2n/releases. Every test
  passed on both systems, both downloads were tried, and compiled games run as
  fast as with 0.10 (Jak and Daxter 0.91, GT3 0.99, Agent Under Fire 0.76,
  Killzone 0.93 of stock PCSX2's time). The notes now list eleven games,
  adding Jak 3 and Silent Hill 2 that you played. Publish it?" The second,
  whether their folders get 0.11's own released programs once it is
  published; the third, whether 0.10's release files are deleted, their logs
  kept. Their answers:

  > Publish it (Recommended)

  > Yes, give them 0.11 (Recommended)

  > Yes, delete them (Recommended)

- **Published** at 23:32:05 UTC by the session (`gh release edit v0.11
  --draft=false`), a pre-release, the tag `v0.11` on `10f22cd`, its notes as
  the maintainer had them on the draft. Both files were fetched without
  signing in, at their sizes.

## Their folders, and 0.10's files (2026-12-09)

Read as asked, and done the same night:

- **Their PS2Native folders** made again from `10f22cd` on both systems, each
  holding its download's files and no other, games and PCSX2's patches aside;
  their ten game folders given its programs, nothing compiled, the start of
  the latest session of each that has one run again as the session at every
  fingerprint compared, every memory card as it was. Jak 3 still counts once
  more after its next session of 3 minutes (ADR 0084).
- **0.10's release files** deleted on both systems but for their logs, as
  0.9's were.
- **The website and the README** moved to 0.11: the downloads, the speed, the
  tests' date, the eleven games, and the notice that shows only where new
  code slows the game.
