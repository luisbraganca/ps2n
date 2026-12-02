# ADR 0073: A file is compiled again only where its code changes

- Date: 2026-12-01
- Status: accepted (the maintainer's words, below). Built, checked, committed and
  pushed (`dd09308`), and given to the maintainer's game folders, at their word;
  in no release.

## Context

Since
[ADR 0072](0072-an-update-compiles-again-only-what-it-changes.md) an update of a
game's folder compiles again only the files that hold what changed. Two kinds of
change still compile nearly everything:

- **A header of the EE's code,** since every file of a game's own code includes
  them: 675 s for copies of the maintainer's eight folders, of 723 for all of
  it. Two of their folders' last five updates were of this kind. 0.6's own changed
  three such headers, and for every mode but the EE FPU's new one the code is what
  it was, to the byte (ADR 0069).
- **A new version of the recompiler,** which writes its version into every file.

And a folder's own compile after a session that met new code translates all of
its game again, of whichever kind the new code is: 21 of Jak and Daxter's 24 s
for a new block of micro code.

## Decision

Put to the maintainer with ADR 0072, as its third: "Go one step further, so
changes to the main processor's code are fast too? The compiler would do the
first part of each file and skip the rest when the result is unchanged. That
first part took 5% to 19% of the time on the files I tried, and compiling in two
parts gave identical files. New vector unit code after a session would also
compile in seconds instead of 24. I recommend this as the next step." Their
answer, on 2026-12-01:

> 3. Yes.

How it was read: a file is compiled again only where what its compiler makes of
it in the first half is another than before; and a session's new code has only
its own kind of code translated again.

## What the session chose within it, for the maintainer to decide otherwise

- **A file is compiled in two halves** (`wizard/platform.h`, `FrontArguments` and
  `BackArguments`). The front half makes LLVM's own code of it (bitcode), before
  any of it is optimized; the back half makes that an object. Where the front
  half comes to what it came to when the object was made, by the same compiler
  with the same flags and counts, the object stands and the back half is left
  out. Comments, line numbers, and what a file includes and does not use are not
  in LLVM's code.
- **What an object says of itself is beside it** (`game_part037.made`): what it
  was made with (ADR 0072), and what its source came to. It is taken away before
  the object is written anew and written again after, so that one that is there
  is of the object that is there, wherever a compile was stopped.
- **Inline assembly is in a header of its own,** `ps2n/asm.h`, which the front
  half reads before any other. LLVM's code has in it where each piece of inline
  assembly stands, counted over everything the compiler read before; a comment
  in one header moved the sixteen pieces there were in three, and half of a
  game's files use one of them (every division and square root). The functions
  are what they were, word for word. `unit/wizard` fails where another header
  has a piece.
- **Translated by pieces:** each executable, the BIOS's code, the micro code, the
  IOP's code, and each module's list of them, again only where what that piece is
  translated from is another. The disc image is read only where an executable is
  translated.
- **The play is counted again** (ADR 0049) only where an object of the game's own
  code is written anew.
- **A folder of an earlier PS2Native is compiled whole, once.** Its objects say
  nothing of what their source came to, and every file now reads a header that
  did not exist. What ADR 0072 took over of a folder of 0.2 to 0.6 would save
  nothing any more, and is taken out again, a hundred and fifty lines of it. And
  where an earlier PS2Native compiled a folder since (it went back to one), its
  file beside the objects says so, and nothing said before is believed.
- **Nothing a game runs changes.** Every object is the one a compile in one step
  makes, byte for byte; that is what was checked.

## What it costs

- **A whole compile takes longer:** 2% to 10% of its compiling, on five folders
  with nothing else running (a second program started for each file, and the
  bitcode written and read again). Copies of the eight folders take 772 s of
  compiling, the translating counted, against 723: 7% more.
- **The update that brings it compiles every game once in full,** since it moves
  functions from three headers into one, as every update until ADR 0072 did. On
  those copies 782 s of compiling (13 minutes), once. Nothing after it needs that
  again but a new compiler or new flags.

## Checked (2026-12-01)

docs/app-log.md, "A file compiled again only where its code changes (ADR 0073)",
has the detail.

- **Two halves make the object one step makes.** Every file of copies of the
  eight folders, 1,335 of them, with the assembly moved and without: not one
  object other than 0.6's one step makes, byte for byte, the folders with counts
  among them; and on Linux Gran Turismo 3's and Jak and Daxter's. With every
  other header's lines moved none of the 1,335 files comes to anything else.
- **An object that is kept is the one a whole compile would make,** checked as
  ADR 0072's, on copies of five games' folders on Windows and two inside WSL: for
  each change every object is the one a whole compile makes, exactly the objects
  that come out otherwise are written, and none needlessly but where the compiler
  or what is said of an object is another.
- **In every situation thought of,** ADR 0072's again and more: stopped in the
  middle of either half, finished after or the update taken back and another made;
  a session's new code of each of the four kinds; objects deleted; a header that
  does not compile; folders as 0.6 and as `8404727` left them, and one given back
  to either's programs and brought up to date again.
- **The checks can fail.** Thirty-one faults were planted one at a time, each
  built and run: every one of them is caught. Two were not at first, and the cases
  were made able to.
- **All of it on the final code,** but the times of the changes on Gran Turismo 3's
  and Jak and Daxter's copies and of a session's own compile, measured alone on the
  computer before the taking over was taken out, which none of them goes through.
- **Updates rehearsed on copies of their eight folders,** their own only read: five
  in a row, and then each compiled whole: every object the same, the memory cards
  as they were.
- **Every test passes,** none skipped: 1,275 on Windows and 1,274 inside WSL in the
  trees a release is made from, where eleven are disabled, and 1,285 in the
  development tree of each; the tools' four on both.

## What it gives

Copies of the eight folders (1,367 objects), nothing else running, in seconds of
compiling. The wizard's own time is 22 s for each.

| An update that changes | Up to 0.6 | ADR 0072 | Now | Objects written |
|---|---:|---:|---:|---:|
| nothing a game is made from | 787 | 10 | 10 | 0 |
| a comment in a header of the EE's code | 787 | 675 | 106 | 0 |
| one of the EE's instructions (`RSQRT.S`) | 787 | 675 | 203 | 62 |
| a header of the micro code | 787 | 22 | 24 | 134 |
| the recompiler's version | 787 | 723 | 158 | 12 |
| everything | 787 | 723 | 772 | 1,367 |
| this one, once | | | 782 | 1,367 |

A session's own compile, on Jak and Daxter's copy:

| A session that | 0.6 | Now |
|---|---:|---:|
| ran functions no session ran before, and met no new code | 22 s | 1.1 s |
| met a new block of micro code | 24 s | 3.2 s |
| met a new block of IOP code | 26 s | 3.8 s |
| met new code of the game's outside its executable | 50 s | 53 s |

The last takes what it took and the two halves more: the executable is translated
(21 s), and a new block moves the others from file to file among the sixteen that
code is in, so that all of them come out otherwise.

## Put to the maintainer

1. Commit and push. Recommended: yes.
2. Their game folders: these programs now, after the commit, or with the next
   release. Every game is compiled once in full, 13 minutes for the eight, now or
   then. Recommended: now, since from then on updates and what a session leaves to
   compile are the fast ones.
3. This step's trial copies deleted, after the commit (about 15 GB: 12 on Windows,
   3 inside WSL). Recommended: yes.
4. What comes next. Recommended: more games (a command that tries a disc, and a
   table of what works), with a release when there is more in it than updates.

Their answers, on 2026-12-02:

> 1. Yes
> 2. Now
> 3. Yes

How they were read:

- **Committed and pushed** (`dd09308`).
- **Their game folders** were given these programs the same morning from that
  commit, as docs/development.md says ("The maintainer's game folders brought up
  to date"): the eight on Windows in 14 minutes, the PS2Native folder made again
  and the checks included. Each compiled its whole game once, 1,367 files in 780 s
  of compiling, where the rehearsal on copies took 782; the start of a session of
  each of the six that have one, run again, is the session at 18 of 18
  fingerprints; the wizard, asked again, changed nothing; the memory cards are as
  they were. Inside WSL the PS2Native folder alone, which has no game.
- **The trial copies were deleted** after the commit: `kit78`, `kit79`,
  `kit79-toolchain`, `kit80`, the four `halves-toolchain-*`, `halves`,
  `halves-src`, `shots73c` and `kit79-counts.profdata` of `build\measure` (12.1 GB;
  431.3 GB free before, 443.5 after), and inside WSL `build/measure-73` (3.0 GB),
  whose four logs are kept in `build\wsl\measure-73-logs`. Everything in them was
  a copy, or made by the trial from sessions kept elsewhere, and no list named one.
  The scripts and the logs stay.
- **The fourth they did not answer:** what comes next is still theirs to say.
