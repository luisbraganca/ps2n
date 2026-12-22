# ADR 0099: 0.14 is released

- Date: 2026-12-23
- Status: accepted (the maintainer's answers, below); published on 2026-12-23.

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

## Made and tried (2026-12-23)

Both downloads were made from `ccda2ad`, the tree differing from it in no
file, by the parts of docs/development.md ("A release"), both systems at
once on the hidden desktop (`build\measure\release-14-a.ps1`,
`release-14-linux.ps1`), and the timing after both, alone
(`release-14-time.ps1`):

- **The WSL clone** was given back to its commit first: 50 changes, 8 of
  them files not in git, that ADR 0097's test batches had carried there
  (`build\measure\wsl-clone-clean-14.sh`).
- **The training folders,** seven on each system, brought up to date by the
  tree's wizard: each was given its `vu0-clamp=` line (`normal`; Agent Under
  Fire's `extra`, Killzone's `none`) and compiled its EE code again, 9 to
  171 s on Windows, 9 to 682 s inside WSL 2 (Agent Under Fire's folder
  there, 433 files, 10 at a time).
- **The timed copies counted again and given the IOP's order,** as the
  session's choice above has it: each ran its own session with 0.14's
  runtime, writing the IOP's compiled blocks it ran (Jak and Daxter's 8,983,
  Gran Turismo 3's 8,485, Agent Under Fire's 7,179, Killzone's 8,322;
  `jak-vut` inside WSL 2, 8,983), and its own compile linked its IOP module
  in that order, counted once more and compiled with the counts: 193 to
  395 s on Windows, 482 s inside WSL 2. Every run was the session at every
  fingerprint but Agent Under Fire's, which parts from it with the VU
  thread on, and every IOP block that ran was compiled.
- **The runtime's profile of play,** counted anew from the same seven
  training runs: 441 s on Windows, 5,697 functions (0.13's: 5,693); 1,001 s
  inside WSL 2, 5,349 functions (0.13's: 5,345). The profiles before are
  kept beside them (`build\pgo\runtime-windows-before-0.14.profdata`,
  `build/pgo/runtime-linux-before-0.14.profdata`). Each release tree built
  with them lost the counts of one function, PCSX2's
  `GSTextureCache::Move`, as every build since ADR 0091, and none of
  PS2Native's.
- **The tests,** none skipped, none disabled: 1,884 passed on Windows and
  1,883 on Linux in the trees the downloads are made from; 1,802 of 1,802
  in Linux's development tree; the tools' unit tests, 4 on each system.
- **Each download, unpacked,** read a disc with its runtime and made Jak and
  Daxter from its disc image with its wizard, the opening played and
  compiled and `vu0-clamp=normal` written (351 s on Windows, 317 s inside
  WSL 2), and the maintainer's session ran whole from that folder as the
  session at every one of its 167 fingerprints.
- **A folder 0.13's download made,** brought up to date by 0.14's wizard,
  was given `vu0-clamp=normal` and compiled its EE code again, 415 of its
  436 files, every one to other code (59 s on Windows, 35 s inside WSL 2),
  and ran as the session: 900 frames on Windows, at 18 of 18 fingerprints;
  600 inside WSL 2, at 12 of 12. Asked again, it was up to date.

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.14-windows-x64.zip` | 117,156,371 | `a12a1a4a34b20690574a3a9d39432714b666bb3a2930bf6ef4ac10bf27e2a22f` |
| `PS2Native-0.14-linux-x64.tar.xz` | 146,779,284 | `159dd4903d3d955ff254a7d6d81a3f5d564577c9581b617711fde34998a4b9ee` |

## Found while it was made (2026-12-23)

- **A new game's opening writes no list of the IOP's blocks.** The
  opening's run is given `-iop-functions-ran` (`wizard/opening.cpp`), but a
  new game's IOP code is not compiled yet when its opening runs: it runs
  interpreted, and is written down for the compile after. A new game
  therefore takes the IOP's order from its first session, as a folder
  brought up to date does; ADR 0097's records say "sessions" and stand. The
  notes' draft had said "the order the game's opening and your sessions ran
  it", corrected before the draft was made.
- **The `training` part's removal of `count-again.txt`** (`release.ps1`,
  `release.sh`: "A training folder's counts stay what they are") does not
  hold where the update compiles code again: a folder's own compile writes
  the file again when the folder was brought up to date and has counts of
  its own (`wizard/remake_main.cpp`). The timed copies came out of the part
  with it; the step above counted them again anyway, and no script plays a
  training folder through its launcher, where the file would act. Left as
  it is.
- **Agent Under Fire boots in PCSX2's default VU0 mode too.** Its compiled
  runs interpreted 1,065 of the EE's cycles where 0.13's interpreted 123,
  942 more, as Killzone's (1,053 where 111): the boot's 102 blocks holding
  one of VU0's instructions, compiled for the game's mode, run interpreted
  until its executable starts and PCSX2 gives it its own mode, Extra, as
  ADR 0097 found for Killzone's None.

## Timed and published (2026-12-23)

- **Timed** alone on the computer (16:05 to 17:06 UTC), ten rounds in
  turns, against stock PCSX2 v2.9.198 built as its releases are, with its
  VU thread on, the timed copies as counted above: Jak and Daxter 0.91,
  Gran Turismo 3 0.97, Agent Under Fire 0.76, Killzone 0.92 (0.13: 0.92,
  0.97, 0.76, 0.93); under WSL 2, Jak and Daxter 0.92 (0.13: 0.94). Both
  sides took 1.6 to 5.1% longer than in 0.13's timing; only runs made in
  turns are compared, and ADR 0097's comparison with 0.13, in turns, is the
  measure of the change.
- **The notes,** `build\release\notes-0.14.md`, written from 0.13's and
  these records, were on the draft for the maintainer to read
  (`release.ps1 -Parts draft`, 17:10 UTC, the tree differing from
  `ccda2ad` in no file).
- **Put to the maintainer** with the draft, three questions, each with a
  recommendation:

  > 1. **Publish 0.14 as the draft has it?** I recommend yes.
  > 2. **Delete 0.13's release files once your folders have 0.14, keeping
  >    their logs?** That is 2.08 GB on Windows and 3.43 GB inside WSL. I
  >    recommend yes, as with 0.12's. The next release checks updating from
  >    the folder 0.14's own check made.
  > 3. **Then commit and push the records with the website and README moved
  >    to 0.14?** The records are ADR 0099, the app log, CLAUDE.md and the
  >    history. I recommend yes; I'll ask the commit's date first.

  With them: the parts of the notes new since 0.13's, the timing, what was
  found while the logs were read (above), and what "7. With the release"
  and "8. After the release" had already decided. Their answer:

  > 1. Yes 2. Yes 3. Yes

  How it is read: 0.14 published as the draft had it; then their folders
  given it, and `build\measure\vi97`'s copies deleted; 0.13's release files
  deleted on both systems once the folders had 0.14, their logs kept; then
  these records, the website and the README committed and pushed, the
  commit's date asked first.
- **Published** at 17:29:48 UTC by the session (`gh release edit v0.14
  --draft=false`), a pre-release, the tag `v0.14` on `ccda2ad`, its notes as
  the maintainer had them on the draft. Both files were fetched without
  signing in, at their sizes and with their SHA-256.

## Their folders, 0.13's files and the copies (2026-12-23)

Done as their answers asked, the same evening (17:30 to 17:55 UTC), no
game running, the tree differing from `ccda2ad` in no file:

- **Their PS2Native folders** made again from `ccda2ad` on both systems
  (`build\measure\release-14-theirs.ps1`), each holding its download's files
  and no other, games and PCSX2's patches aside: 497 on Windows and 602
  inside WSL, the same bytes (and modes, on Linux).
- **Their eleven game folders** given its programs and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`, 1,353 s). Each
  was given its VU0 clamp mode in its `make.txt` (`extra` for both of Agent
  Under Fire's, `none` for Killzone's, `normal` for the other eight), and
  its own `ps2n-remake --before-play` compiled the files of its EE code that
  came to other code, 42 to 749 a folder, in 25 to 332 s. The start of a
  session of each of the ten that have one, run again with the new
  programs, was the session at 18 of 18 fingerprints; Resident Evil – Code:
  Veronica X has no session. Every memory card is as it was, and every
  session is there. Gran Turismo 3, Jak 3, Jak II, Primal, Ratchet & Clank
  2 and SSX Tricky count once more after their next session of 3 minutes;
  each folder links its IOP module in the order of its next session, at
  that session's end.
- **0.13's release files** deleted on both systems but for their logs,
  after a look at what they held: no memory card and no session; on Windows
  no link or other reparse point; inside WSL eight links to the
  maintainer's BIOS dumps, removed as links first, the dumps as they were
  after. 2,079,900,330 bytes on Windows and 3,426,441,998 inside WSL.
- **The copies of ADR 0097** deleted (`build\measure\vi97`): the copies of
  the games' folders and of the training folders, with the memory cards and
  sessions copied into them, the PS2Native folder and the kit, the runs'
  and the trials' programs, the module sets put aside and the end-to-end
  check's working folder, 59,587,669,095 bytes, no link or other reparse
  point among them. Kept: its scripts, logs and notes, 205.8 MB. The
  maintainer's 74 memory cards in `build\kit\games` were the same bytes
  after as before (`build\measure\delete-14.ps1`, `delete-14-linux.sh`).

## The session's choices after the publication, for the maintainer to decide otherwise

- **What of `build\measure\vi97` counted as copies:** the folders of games
  and of training folders, the PS2Native folder and the kit, the runtimes
  and the runs' runtimes, the trial recompiler, the module sets put aside
  and the end-to-end check's working folder. Kept as its logs, notes and
  small records: the files at its top (scripts, logs, notes, the IOP's
  tables), `logs`, `warn97` (the compilers' output), `profiles`, `shots`,
  `c-files`, `onefile` (the single-file trials' objects and times) and the
  sources put aside (`saved-*`).
- **0.13's release files deleted once their folders had 0.14,** as the
  second answer said: nothing of them was needed after the publication.
