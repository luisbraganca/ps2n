# ADR 0107: 0.16 is released

- Date: 2026-12-27
- Status: accepted (the maintainer's answer, below); being made.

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
  and checked: every session, test and picture there is of it. A profile counted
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
