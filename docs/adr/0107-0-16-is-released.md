# ADR 0107: 0.16 is released

- Date: 2026-12-27
- Status: accepted (the maintainer's answers, below); published on 2026-12-27.

## Context

0.15 was published on 2026-12-24 ([ADR 0101](0101-0-15-is-released.md)).
Since then `main` has five steps, each kept at the maintainer's word:

- **A game compiles what it meets for the first time while it is played**
  ([ADR 0102](0102-what-a-game-meets-for-the-first-time-is-compiled-while-it-is-played.md)),
  what it spends its time in first
  ([ADR 0103](0103-the-code-a-game-spends-its-time-in-is-compiled-first.md)), and
  what a level goes on to meet after that
  ([ADR 0104](0104-what-a-level-goes-on-to-meet-is-compiled-too-and-what-else-adr-0103-left.md)):
  by the programs of the game's own folder, on processors the game does without,
  put in use between two frames.
- **What 33 games never tried showed, corrected**
  ([ADR 0105](0105-the-games-never-tried-made-and-run-and-what-they-showed-corrected.md)):
  a function too long for a compiler is cut in code that is followed too; PCSX2's
  own unpack routines clear the register they take a zero from, PS2Native's
  eighth change to PCSX2's code and the third that alters a result of a run; the
  notice of new code shows only where such code is at least 0.1% of a processor's
  work; and a new game's folder has formatted memory cards.
- **A program's waits pass at once wherever an event test finds them**
  ([ADR 0106](0106-a-programs-waits-pass-at-once-wherever-an-event-test-finds-them.md)),
  and those compiled code lets pass by itself ask PCSX2's VU thread first, which
  the releases from 0.7 on do not.

PCSX2 is v2.9.198, as in 0.15. The module version is 9, and the headers a game's
code is compiled with are 0.15's to the byte. Of what `ps2n-recomp` writes for a
game only the cut of a function longer than 16,384 instructions can differ. So a
game made by 0.15 has nothing to compile when it is brought up to date, unless it
has such a function in code that is followed.

0.15 is the first version that looks for a newer one: this is the first that a
PS2Native finds by itself.

## Decision

Put to the maintainer on 2026-12-27 with ADR 0106's results, five questions. The
second and the third:

> 2. Should your game folders get it now, or with the next release? I
>    recommend the next release, since your games run at the same speed.
> 3. What comes next? I recommend (a).
>    - (a) Release 0.16, with the five steps made since 0.15.
>    - (b) Look into the PS2's I/O processor, which takes about a fifth of the
>      main thread's work in Origins. I don't know yet how much could be
>      gained.
>    - (c) Take the 15 games that stopped at a menu, film or question further,
>      into play.

Their answers:

> 2. Yes, with the release
> 3. a)

A release had been put to them after each of the first three steps, and answered
"Not yet" each time.

How they are read: 0.16 is made by the release's scripts, in the order
docs/development.md gives ("A release"), once ADR 0106's work is committed and
pushed (the fifth answer):

- **The version** is 0.16 (`version.txt`), committed and pushed with this
  record.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, none skipped. Each is unpacked and
  tried; 0.15's own PS2Native brings itself up to date with it, and a game 0.15
  made is brought up to date by it.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as its
  releases are, with its VU thread on, before the notes quote a number.
- **A draft pre-release on GitHub,** its notes read by the maintainer first, as
  for every release ("A release", steps 6 to 8). It is published at their word.
- **After it is published:** their PS2Native folders on both systems are made
  again from its commit and their eleven game folders brought up to date from
  them (the second answer), and the website and the README move to 0.16.

The session's choices, for the maintainer to decide otherwise:

- **On Windows the runtime is built with ADR 0106's profile of play,** not with
  one counted anew. It was counted on 2026-12-27 from the sources released, on
  the same seven runs, and the program built with it is the one ADR 0106 timed
  and checked: its checks and its timings are of that program. A profile counted
  again gives another program, a few blocks otherwise, which can be 0.9% slower
  (ADR 0104) and would have to be timed and checked again. The release's runtime
  is held to that program, piece by piece. Inside WSL the profile is made again:
  the one there is 0.14's, without the counts of what the five steps changed.
- **The timed copies keep the captures and the counts 0.14's release made:**
  nothing a game's code is compiled from has changed for them.
- **0.15's runtime is timed in turns with it,** on the same four games: a ratio
  to stock PCSX2 that moves by a hundredth between two releases can hide a
  settled 3% (ADR 0096).
- **The download's game is played in a window too,** on a desktop nobody sees,
  meeting code it has not compiled: no part of the release's scripts, and no
  test, has a game compile beside itself.
- **0.16 is a pre-release,** as every version before it.


## Made and tried (2026-12-27)

Both downloads were made from `bf350a0`, the tree differing from it in no file,
by the parts of docs/development.md ("A release"), both systems at once on the
hidden desktop (`build\measure\release-16-a.ps1`, `release-16-linux.ps1`):

- **The WSL clone** was given back to its commit first: 36 changes, 7 of them
  files not in git, that ADR 0106's test batches had carried there
  (`build\measure\wsl-clone-clean-16.sh`).
- **On Windows the runtime is the program ADR 0106 timed and checked.** Held to
  that step's P6 as machine code (`build\measure\full106\samecode.sh`): 30,082
  pieces of code in both, the same instructions, none in only one of the two.
- **The tests,** none skipped, none disabled: 2,059 passed on Windows and 2,058
  on Linux in the trees the downloads are made from; 1,975 in Linux's
  development tree; the tools' unit tests, 4 on each system. (Windows'
  development tree had passed its 1,975 with the same sources the same day, ADR
  0106.)
- **Each download, unpacked,** read a disc with its runtime and made Jak and
  Daxter from its disc image with its wizard, the opening played and compiled
  and two formatted memory cards in it (340 s on Windows, 315 s inside WSL 2),
  and the maintainer's session ran whole from that folder as the session at
  every one of its 167 fingerprints.
- **0.15's own PS2Native brought itself up to date with each,** the first time
  that an earlier version's does: it was the new download to the byte after 31 s
  on Windows and 19 s inside WSL 2, what is its user's as it was. The game
  0.15's check had made was brought up to date in the same window with nothing
  compiled, and ran as the session: 900 frames at 18 of 18 fingerprints on
  Windows, 600 at 12 of 12 inside WSL 2.
- **A folder 0.15's download made,** brought up to date by 0.16's wizard without
  a window: nothing compiled either, and the session at 18 of 18 and 12 of 12.
- **The Windows download played in a window** (`build\measure\window-16.ps1`),
  which no part of the scripts does: Gran Turismo 3 made from its disc, its
  opening not played, two formatted memory cards in its folder. In a first
  session of 4,500 frames with nothing pressed, code was taken five times and
  five modules were put in use while it ran, the notice was shown once, in the
  boot, and 1.47% of the EE's cycles ran interpreted. After the folder's own
  compile the second session had nothing to interpret and took nothing, and
  ended at the same EE cycle.

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.16-windows-x64.zip` | 117,083,988 | `04bf7aa3120bf57bec888ab90ba9c18af00e3d389767182a79c626bfeebed6d3` |
| `PS2Native-0.16-linux-x64.tar.xz` | 147,002,660 | `960e4eee281ccf43c962daf9df16ca7192f600540a23e9a56151d5a41551d7db` |

## Found while it was made

- **A header's line ends would have had every game on Windows looked through
  file by file at the update.** The first training folders brought up to date
  said "Compiling what changes of 462 of 500 files" and then that none of them
  had come to other code; inside WSL the same said "Nothing to compile". The
  wizard knows a compiled file by the bytes of the headers too, and
  `ops_fpu_full.h`, its text 0.15's, had come to have Windows' line ends in the
  tree: git had written it again on 2026-12-26, while ADR 0106's change was made
  and taken back. It was given 0.15's bytes, which are git's own, before the
  tree of the download was built; nothing in the repository changed. An update
  of 0.15's Jak and Daxter then said "Nothing to compile: the 436 files are as
  they were". docs/development.md has it among what has gone wrong before.
- **The notes, read by another before the draft,** said more than their sources
  in seventeen places, and were corrected: the 944 late frames are of ADR 0102's
  first build, and the share of code interpreted, which is of the code released,
  now stands before them; a list in which every game is ticked was said to be
  one to tick; "what they showed is corrected" of 33 games of which six differed
  and two by a fault; that nobody has played a game by hand with any of it,
  which the records said and the notes did not, among them.
- **Seen and left for a later version:** an update's list says "Brought up to
  date, and compiled again" of a game that was only linked again; Linux's
  README.txt names the archive as it was called before 0.1, and does not say
  that Linux was tried under WSL 2 only; neither README says that many laptops
  have two fast cores, which is too few for compiling while a game is played.

## Timed (2026-12-27)

Ten rounds in turns, alone on the computer, on the maintainer's four sessions
(docs/app-log.md, "0.16", "Timed"): 0.16 takes 0.90 (Jak and Daxter), 0.97 (Gran
Turismo 3), 0.75 (Agent Under Fire) and 0.92 (Killzone) times the time of stock
PCSX2 v2.9.198 with its VU thread on, and 0.93 times for Jak and Daxter inside
WSL 2. Against 0.15's own runtime, in the same rounds, the four took 0.04% less,
0.24% more, 0.69% less and 0.09% more: under what two builds of one source can
differ by (ADR 0104), so the same time. At the console's pace, in the first
minute of four of the ten sessions that gained most in ADR 0106, the game's main
thread works 8 to 18% less with the look ahead than without (four rounds in
turns). The session had first told the maintainer 16 to 29%, from runs the Linux
tests ran beside, and took it back.

## Published, and fetched by 0.15 itself (2026-12-27)

- **The notes,** `build\release\notes-0.16.md`, were on the draft for the
  maintainer to read (`release.ps1 -Parts draft`, 17:42 UTC, the tree differing
  from `bf350a0` in no file). Read back from GitHub, its files had the SHA-256
  above and its text was the file's. The list every PS2Native reads did not have
  it while it was a draft.
- **A game through its own launcher,** tried once the draft was there: the Jak
  and Daxter the download had made, started as by a double-click, a new game
  saved on its formatted card, closed, and the save loaded in a fresh start
  (docs/app-log.md, "0.16").
- **Put to the maintainer** with the draft, that all of this was sessions played
  back and a script's presses and that nobody had played by hand with anything
  new since 0.15, and four questions, each with a recommendation:

  > 1. **Publish 0.16?** I recommend playing it for about ten minutes first:
  >    save, close, and start it again. The first close compiles for a few
  >    minutes. Start the `.exe` in this folder: […]
  >    Once it's public, I'll test the update from GitHub, and turn 0.16 back
  >    into a draft if that fails. If it works, your two PS2Native folders and
  >    eleven game folders get 0.16, as you already decided.
  > 2. **Delete 0.15's release files once 0.16 is out?** They take 1.8 GB on
  >    Windows and 2.8 GB in WSL. I recommend yes; the logs stay.
  > 3. **Commit and push the records?** This also moves the website and README
  >    to 0.16. I recommend yes.
  > 4. […]

  Their answer:

  > 1. Yes
  > 2. Yes
  > 3. Yes

  The first is read as to publish it then: nobody had started the copy made for
  playing it first (`build\measure\try-0.16`), so 0.16 went out before a person
  had played with anything new in it, as its notes say of the 33 games.
- **Published** at 18:31:13 UTC by the session (`gh release edit v0.16
  --draft=false`), a pre-release, the tag `v0.16` on `bf350a0`, its notes as the
  maintainer had them on the draft.
- **Found, fetched and put in place by 0.15's own PS2Native,** the first update
  between two versions from a release that is out
  (`build\measure\published-16.ps1`, `published-16.sh`). Both files, fetched
  without signing in, were the ones made here. Then, on each system, 0.15 as its
  own download has it, in a folder of its own and with no address given, said
  that 0.16 is out, fetched it, and at its next start was 0.16's download to the
  byte, what is its user's as it was: 12 s on Windows, 20 s inside WSL 2. Asked
  again, it said that it is the newest.

## Their folders, and 0.15's files (2026-12-27)

Done as their answers asked (18:32 to 18:36 UTC), no game running, the tree
differing from `bf350a0` in no file until the folders had it:

- **Their PS2Native folders** made again from `bf350a0` on both systems
  (`build\measure\release-16-theirs.ps1`), each holding its download's files and
  no other, games and PCSX2's patches aside: 499 on Windows and 604 inside WSL,
  the same bytes (and modes, on Linux).
- **Their eleven game folders** given its programs and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`, 166 s): nothing to
  compile in any of them. Each folder's code was written out again, by the
  changed `ps2n-recomp` (ADR 0105), came out as it was, and was linked again, in
  4 to 23 s. The start of a session of each of the ten that have one, run again
  with the new programs, was the session at 18 of 18 fingerprints; Resident Evil
  – Code: Veronica X has no session. Every memory card is as it was, and every
  session is there. What waited for their next session still does: Gran Turismo
  3, Jak 3, Jak II, Primal, Ratchet & Clank 2 and SSX Tricky count once more
  after it, and each folder links its IOP module in its order.
- **0.15's release files** deleted on both systems but for their logs, after a
  look at what they held: no memory card and no session; inside WSL eight links
  to the maintainer's BIOS dumps, removed as links first, the dumps as they were
  after. 1,771,511,230 bytes on Windows and 2,823,506,146 inside WSL. The
  maintainer's 74 memory cards in `build\kit\games` were the same bytes after as
  before.

## The session's choices after the publication, for the maintainer to decide otherwise

- **The website's and the README's speed figures are 0.16's,** from the timing
  above; what is new in 0.16 stands where new code and updates are described.
- **The website's picture of the wizard's first page** stays: the published
  0.16's, photographed the same way, is the same file to the byte.
- **CLAUDE.md's section "Where things stand"** is written anew, less than half
  as long: what each earlier release brought is in its record, and is named
  there with one line.
