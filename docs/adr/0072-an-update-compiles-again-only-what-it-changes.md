# ADR 0072: An update compiles again only what it changes of a game

- Date: 2026-12-01
- Status: accepted (the maintainer's words, below). Built, checked, committed and
  pushed (`8404727`), and given to the maintainer's game folders, at their word;
  in no release.

## Context

A game's folder has its own copy of PS2Native's programs. The wizard brings it
up to date
([ADR 0048](0048-a-games-folder-of-an-earlier-version-is-brought-up-to-date-by-the-wizard.md)),
and the folder's own recompile then compiles the game again before its next
start, since what it is made with is another. Which toolchain a folder has it
told by each file's size and time. PS2Native's build writes the runtime's
import library again every time it links the runtime, so every update of every
version made the whole game be compiled again, minutes with every processor at
work, and a folder that counts how its game is played count once more
([ADR 0049](0049-0-2-is-released-a-folder-brought-up-to-date-counts-once-more-linuxs-speed-after-it.md)).
At 0.6 their eight folders compiled for 13 minutes (787 s).

Found first, on the folders' past updates, by contents (2026-11-30):

- **Relinked, the import library is the same bytes** (26,414 of them, written
  at 18:49 and at 19:11 of the same day), and so was every file of the two
  toolchains built then.
- **Three of the last five updates of their folders changed nothing a game is
  compiled from:** 0.5's own, the second controller's and the hidden pointer's.
  The settings' (ADR 0069) changed headers of the vector units' code and the
  recompiler; 0.6's changed headers of the EE's code and the recompiler.

## Decision

Put to the maintainer with what comes next, after 0.6, as one of four: more
games (recommended), faster updates ("The wizard could compare the compiler's
contents instead of file dates. Small and safe."), Gran Turismo 3's speed, a
pause. Their answer, on 2026-11-30:

> Ok work on faster updates

How it was read: an update of a game's folder compiles again, before the game
next starts, only what its newer programs change of the game, and nothing where
they change nothing.

## What the session chose within it, for the maintainer to decide otherwise

- **By contents.** A file of the toolchain is what it holds (SHA-256), not when
  it was written. The digests are kept in the folder
  (`work/toolchain-digests.txt`, with each file's size and time), so that a start
  of the game reads none of the 190 MB again. An update removes them, so that
  all of it is read once more.
- **Each step of a compile is done again only where what it takes is
  another** (`wizard/toolchain.h`, `wizard/pipeline.cpp`):
  - **translating** (`ps2n-recomp`), where the recompiler, the captures, the
    executables, the settings, the disc image or the BIOS image is, or where
    what it wrote is not all there (`work/translated-from.txt`);
  - **compiling a file**, where the compiler, its flags, the counts, or one of
    the headers that file includes is, itself or through others
    (`made-with.txt` beside the objects says of each what it was made with). So
    a header of the micro code has the micro code compiled again and the EE's
    code left alone;
  - **linking**, whenever either is, or the order of the functions, or the
    import library: it takes a second.
- **What a file includes is read from its `#include` lines,** every branch of an
  `#if` counted as taken (`wizard/include_closure.h`, with a unit test of its
  own, `unit/wizard`). It errs on the side of compiling too much: an `#include`
  that cannot be followed counts as every header.
- **What can be translated apart is translated at once,** as many as the
  computer has processors: a game's executables, the BIOS's code, the micro code
  and the IOP's. One after another, the nine of 007 - Agent Under Fire took 45 s.
- **The game's play is counted again** (ADR 0049) only where the update has the
  game's own code compiled again, not where it only links it or compiles the
  module's entry.
- **A folder of 0.2 to 0.6 is taken over.** It wrote its toolchain down by sizes
  and times. Where that is the toolchain it still has when it is brought up to
  date, and each of its objects has its source, what it holds is what its
  objects were made with, and is written down by contents, with what they were
  translated from. Where it is not, the game is compiled again whole, once, as
  it would have been; and so is one of 0.1, whose compiler was given other flags
  on Linux, and one `make-game.ps1` made, which do not say whose their programs
  are. (Taken out again by
  [ADR 0073](0073-a-file-is-compiled-again-only-where-its-code-changes.md), with
  whose headers nothing of such a folder would stand.)
- **The wizard says which:** that the newer programs change nothing of a game's
  code, or that what they change of it is compiled again before it next starts.
- **Nothing a game runs changes.** Both the code it is made from and the code it
  is made into are those of a whole compile, object for object; that is what was
  checked.

## Checked (2026-12-01)

docs/app-log.md, "Faster updates (ADR 0072)", has the detail.

- **An object that is kept is the one a whole compile would make.** On copies of
  five games' folders on Windows and of one inside WSL, something of the
  toolchain was changed, the copy was brought up to date by its wizard and
  compiled what was left; then the same copy was compiled whole, from nothing,
  with the same programs. Every object of the two is the same, byte for byte,
  for every change. A changed header had a function put into it that the
  compiler has to emit, so that an object passed over would be seen: exactly the
  objects with the function were compiled again.
- **In every situation thought of,** held to a whole compile the same way: a
  compile stopped in the middle and started again; two updates with the first
  one's compile stopped; an update taken back before it was compiled; a
  translation stopped in the middle, and then finished, or taken back; a
  translation that fails; a folder moved; a file of C++ deleted by hand; other
  counts put in; a session's new code after an update; a folder given back to
  0.6's programs, compiled by them, and brought up to date again; folders of
  0.6 with their toolchain, their captures, their objects or their sources
  changed since they compiled; a game made from nothing, by the wizard and by
  `make-game.ps1`; and one 0.1's own wizard made.
- **The checks can fail.** Twenty-five faults were planted one at a time
  (headers ignored, an object not removed, the digests told by size alone, a
  translation taken for done, a 0.6 folder's toolchain not looked at, and so
  on), each built and run: every one of them is caught. Two were not at first,
  and the cases were made able to.
- **An update rehearsed on copies of their eight folders,** their own only read.
  Each copy, as 0.6 left it, was taken over by the wizard; nothing of it was
  compiled; and compiled whole after that, each is what it was, but for the
  BIOS's four objects of the two folders with counts, which LLVM compiles
  otherwise at another path.
- **The script that gives the maintainer's folders new programs**
  (`update-games.ps1`), run on fresh copies of the eight with the final
  programs: 86 s in all, its checks included, where the same took 14 minutes at
  0.6. The start of each session it chose, run again, is the session at 18 of 18
  fingerprints; the wizard asked again changed nothing; the memory cards are as
  they were.
- **The window of the games made earlier** was pictured in both cases.
- **Every test passes,** none skipped: 1,275 and 1,285 on Windows, 1,274 and
  1,285 inside WSL (the module tree, where eleven are disabled as before, and
  the development tree), and the tools' four unit tests. The trees' tests ran
  before the last change, 0.1's case, which is in the wizard alone; the unit
  tests and the cases it touches ran after it on both systems.

## What it gives

On copies, the processors at work on nothing else, in seconds. The eight
folders: their compiling alone, and the wizard's own time beside it.

| The eight folders' update | Compiling | The wizard |
|---|---:|---:|
| as it was (0.6's programs, 2026-11-30) | 787 | not timed |
| the first that changes nothing a game is made from | 10 | 44 |
| a header of the micro code changed | 22 | 22 |
| a header of the EE's code changed | 675 | 22 |
| everything compiled again | 723 | as above |

Jak and Daxter's copy (128 objects), compiled whole in 54 to 56 s:

| What an update changes | Objects compiled | Seconds |
|---|---:|---:|
| nothing (every file written anew) | 0 | 1.4 |
| the import library, or the linker | 0 | 2.1 |
| the module's entry, or `game_module.h` | 4 | 2.2 |
| a header of the micro code | 21 | 3.8 |
| a header of the IOP's code | 21 | 5.8 |
| the recompiler, what it writes the same | 0 | 23.5 |
| a header of the EE's code | 90 | 31.5 |
| `pcsx2_layout.h`, which all of it includes | 124 | 34.4 |
| the compiler | 128 | 34.3 |
| the recompiler, a new version of it | 124 | 55.7 |

A start of a game with nothing to compile takes 0.1 s. A session that ran
functions no session ran before, and met no new code, has the modules linked
again in their new order and nothing else: 0.9 s on Jak and Daxter's copy, where
0.6 takes 22. One that met new code takes what it took, since everything is
translated again.

## What it does not do

- **A change of the EE's headers still has nearly all of a game compiled
  again,** since every file of the game's own code includes them: 675 s for the
  eight folders, against 723. Whether a change of a header changes what a file
  comes to is known only to the compiler, after the front half of its work. On
  three of Killzone's files that took 5%, 12% and 19% of the whole.
- **A new version of the recompiler** has everything compiled again: its version
  is in every file it writes.
- **The website and the README** say of an update that the game compiles itself
  again. They describe what is released, and are changed with the release that
  has this; the READMEs in the PS2Native folder are changed.

## Put to the maintainer

1. Commit and push. Recommended: yes.
2. Their game folders: these programs now, after the commit, or with the next
   release. Nothing they play changes, nothing is compiled and nothing counted
   again, and it takes a minute and a half. Recommended: now, since a folder's
   own compile after a session is faster with them.
3. A step further, so that a change of the EE's headers, and a new version of
   the recompiler, have only the files compiled again whose code it changes: a
   file compiled in two halves, and the second half left out where the first
   comes to what it came to before. Measured beforehand: the first half is 5% to
   19% of a compile, and the two halves together give the same object, byte for
   byte. 0.6's own update is one of that kind: it changed headers of the EE's
   code, and for every mode but the new one the code is what it was (ADR 0069).
   With it, translating only the kinds of code whose captures changed: a
   session's new micro code would then be compiled in some seconds, where Jak and
   Daxter's takes 24. Recommended: yes, as the next step.
4. This step's trial copies deleted, after the commit: 13 GB in `build\measure`,
   and some inside WSL. Recommended: yes.

Their answers, on 2026-12-01:

> 1. Yes 2. Now. 3. Yes. 4. ^Yes

How they were read:

- **Committed and pushed** (`8404727`).
- **Their game folders** were given these programs the same day from that commit,
  as docs/development.md says ("The maintainer's game folders brought up to
  date"): the eight on Windows in 92 s, the PS2Native folder made again and the
  checks included. Nothing was compiled in any of them; the start of a session of
  each of the six that have one, run again, is the session at 18 of 18
  fingerprints; the wizard, asked again, changed nothing; the memory cards are as
  they were. Inside WSL the PS2Native folder alone, which has no game.
- **The step further is next,** with a record of its own (ADR 0073).
- **The trial copies were deleted** after the commit: `kit76`, `kit76-toolchain`,
  `kit77`, `kit01-72` and `update-games-72` of `build\measure` (13.5 GB; 431 GB
  free before, 444 after), and inside WSL `build/measure-72` (2.3 GB). Everything
  in them was a copy, and no list named one. The scripts and the logs stay.
