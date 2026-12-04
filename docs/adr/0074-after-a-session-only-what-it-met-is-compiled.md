# ADR 0074: After a session, only what it met is compiled

- Date: 2026-12-02
- Status: accepted (the maintainer's words, below). Built, checked, committed and
  pushed (`a64e89a`), and given to the maintainer's game folders, at their word;
  in no release.

## Context

A game's own compile after a session that met new code took, on copies of Jak
and Daxter's folder, 3 to 4 s where that code was micro code or the IOP's
([ADR 0073](0073-a-file-is-compiled-again-only-where-its-code-changes.md)), but
52 to 53 s where it was code the game ran outside its executable. Looked at on
copies of three games' folders (2026-12-02; docs/app-log.md, "After a session,
only what it met compiled (ADR 0074)"):

- **The game's code was translated again whole,** the executable's and the code
  outside it: 20 s for Jak and Daxter, 19 of them the code outside, which is
  nearly all of its game's code (its executable is a loader). That code is an
  image made of pieces of memory, 8,258 of them, and the recompiler looked each
  word it read for among them one by one.
- **Every file of that code was compiled again,** 17 of them, 29 s with twenty at
  once. Its functions were shared out over sixteen files by their number of
  instructions, so a function more moved others from file to file; and each
  block's place in what the runtime tells compiled code of blocks was written
  into the code as a number counted over the whole image, so that a function
  more changed the code of every function after it.
- **The same held for a new place to enter an executable at,** which a session
  captures too: every file of the executable's code read one header that gave
  the size of that table, and each block's place in it. On Killzone's copy a new
  entry had all 65 files of its executable compiled again: 89 s.

## Decision

Asked "What comes next?" after ADR 0073, with more games recommended and as the
other choice "the last slow case: new game code outside the executable still
takes about 50 s to compile after a session. Fixing it needs a different way of
spreading that code over files, and timing on games", the maintainer answered,
on 2026-12-02:

> Ok fix the 50s compile after a session

How it was read: a game's own compile after a session compiles the files of the
code the session met, and the tables, and no other, whatever kind of code it
met, and translates in seconds; play no slower. Their folders and a release at
their word, after the results. (The report's first question, whether ADR 0073's
records of their answers are committed now or with the next step, they left
unanswered: those records wait, uncommitted, to go in with this step's at their
word, as was recommended.)

## What the session chose within it, for the maintainer to decide otherwise

- **An address is looked up by halves** in an image made of pieces
  (`ElfFile::segmentFor` and `isCode` of an image `fromPieces` made;
  `Program::rangeOf`), where it was looked for among them one by one. What the
  recompiler writes is the same, byte for byte.
- **The functions are written on every core,** each with what it would have been
  given one after another, and put together in the same order: the same text.
- **Each file of a game's code holds what the runtime says of its own functions'
  blocks** (`FunctionInfo::blocks`, an array in the file), where the image had
  one table of them all. The code names a block's place in its file's array, and
  names the block to the runtime by its address
  (`PS2N_BLOCK_START(blocks_part017[3], 0x00123456u)`; `blockStart()`,
  `blockAsk()`, `badEntry()`). The runtime looks the leader's number among the
  image's up by its address where it needs it, after the answer it keeps
  (`Known`), which it keeps by address now. The module version is 8.
- **Each file declares the functions its code names,** where every file included
  one header that declared every function of the image; the file of the tables
  declares them all.
- **The code outside an executable is in a file for each 64 KB of addresses in
  which one of its functions begins,** where it was in sixteen files of the same
  size, and in one file where it holds fewer than 10,000 instructions (in seven
  of their eight folders it holds 293 at most, or none). Those files are in a
  folder of their own,
  `work\generated\game_outside\`: an earlier PS2Native, given the game's folder
  back, compiles every file of the game's code it finds beside the tables and
  none in that folder. Jak and Daxter's 64 KB held up to 14,773 instructions,
  5,800 on average, where each of the sixteen held 26,000. The recompiler takes
  away what an earlier one wrote that this one does not: the sixteen files and
  the headers of a folder brought up to date.
- **An executable's code stays in its 64 parts of the same size:** its functions
  are the executable's whatever a session meets, and none moves.
- **Nothing is kept from one translating to the next:** the recompiler still
  translates a piece whole when its captures change, and writes again only the
  files that come out otherwise. A note of what the executable was translated
  from, to leave it out where only the code outside it changed, would save about
  a second.

## What it costs

- **The update that brings it compiles every game once:** the code of nearly
  every file changes, and so does what a module and the runtime share (version 8).
  On copies of their eight folders that update took 745 s of compiling, where
  `dd09308`'s took their own folders 780; a whole compile takes less than before
  (Jak and Daxter's copy 41.5 s where 58.0, its translating 3 s where 21).
- **More files where the code outside an executable is large:** Jak and Daxter's
  copy has 185 where 128, Gran Turismo 3's 140 where 129; Killzone's 122 where 138.
  The C++ is 2 to 3% longer (each file's own declarations, longer names of places),
  the modules 0.2 to 0.3% larger.
- **Play takes what it took.** The sessions a release is timed on, with PCSX2's VU
  thread on, the two programs in turns, each compiled from the same captures and
  counts: Jak and Daxter 0.9995 of `dd09308`'s time over ten rounds, Killzone
  1.0007, Gran Turismo 3 1.0005 over thirty (its first ten had said 1.0049, at 1.6
  standard errors); none of the differences reaches half a standard error. Every
  run was the session at every fingerprint.

## Checked (2026-12-02 and 2026-12-03)

docs/app-log.md, "After a session, only what it met compiled (ADR 0074)", has the
detail.

- **What the recompiler writes is the same, byte for byte,** with addresses looked
  up by halves, for copies of three games' folders (84, 85 and 84 files). Written
  on every core, its code is the same at each translating of the same captures:
  a whole compile after fifteen sessions made the objects they had left.
- **An object that a session's compile keeps or makes is the one a whole compile
  makes,** byte for byte but the four bytes that say when it was written: on
  copies of three games' folders, after fifteen sessions of five kinds each.
- **A folder given back to the committed programs** compiles with them, which take
  nothing from the folder of the outside code, and brought up to date again has the
  objects of a whole compile.
- **Updates rehearsed on copies of their eight folders,** their own only read: each
  compiled whole, the start of a session of each of the six that have one the
  session at 18 of 18 fingerprints, the wizard asked again changing nothing, the
  memory cards as they were. `make-game.ps1` made Gran Turismo 3 with the new files,
  and the start of its timed session run with its programs was the session at
  every fingerprint.
- **Every test passes,** none skipped: 1,275 on Windows and 1,274 inside WSL in the
  trees a release is made from, where eleven are disabled, and 1,285 in the
  development tree of each; the tools' four on both. Linux's recompiler writes what
  Windows' does of Gran Turismo 3's copy, apart, byte for byte (94 files); a
  session's own compile was not timed inside WSL.

## What it gives

A game's own compile after a session, on copies of three games' folders, with
their counts, alone on the computer, as `ps2n-remake --before-play` runs it:

| A session that met | `dd09308` | Now |
|---|---:|---:|
| code outside the executable, Jak and Daxter | 52 s, 17 files | 9.2 s, 2 files |
| code outside the executable, Gran Turismo 3 | 23 s, 17 files | 7.5 s, 2 files |
| code outside the executable, Killzone | 11 s, 4 files | 3.2 s, 1 file |
| a new entry inside the executable, Killzone | 89 s, 65 files | 11.6 s, 2 files |
| a block of micro code, of IOP code; functions no session ran before | 0.7 to 4.4 s | the same |

Of what is left, the file that holds the new code takes most: one 64 KB of
addresses (5 s for Jak and Daxter's), one part of 64 of an executable (9 s for
Killzone's). Smaller files would take less, more files would be compiled whole, and
fewer of the calls between a game's functions would be made inside one file.

## Put to the maintainer

1. Commit and push, with ADR 0073's records of their answers. Recommended: yes.
2. Their game folders: these programs now, after the commit, or with the next
   release. Every game is compiled once in full, 12.5 minutes of compiling for the
   eight (13.5 with the checks); Primal and SSX Tricky count their play once more
   after their next session of three minutes. Recommended: now, since every
   session after it that meets new code is compiled in seconds.
3. This step's trial copies deleted, after the commit (13 GB, on Windows alone).
   Recommended: yes.
4. What comes next. Recommended: more games (a command that tries a disc, and a
   table of what works), with a release when there is more in it than speed of
   compiling; or a release now, which would give users ADR 0072 to 0074.

Their answers, on 2026-12-03:

> 1. Commit and push 2. Yes 3. Yes

How they were read:

- **Committed and pushed** (`a64e89a`), with the records of their answers to ADR
  0073.
- **Their game folders** were given these programs on 2026-12-03 from that commit,
  as docs/development.md says ("The maintainer's game folders brought up to
  date"): the eight on Windows in 15 minutes, the PS2Native folder made again and
  the checks included. Each compiled its game's code once: 1,056 of their 1,298
  files came to other code and were compiled, in 768 s, where the rehearsal on
  copies, in another folder, compiled all 1,298 in 745; the start of a session of
  each of the six that have one, run again, is the session at 18 of 18
  fingerprints; the wizard, asked again, changed nothing; the memory cards are as
  they were. Inside WSL the PS2Native folder alone, which has no game.
- **The trial copies were deleted** after the commit: `kit74` and `kit74-old` of
  `build\measure`, and of `build\measure\parts74` the folders `games`, `stable-*`,
  `translate-*`, `times`, `times2`, `jak-translate`, `subdir-gt3`, `objects`,
  `counts-check` and `update-games` (12.8 GB; 426.2 GB free before, 439.1 after),
  and inside WSL `build/parts74-gt3` (37 MB), whose log and lists are kept in
  `build\wsl\parts74-logs`. Every session, memory card and count in them was found
  elsewhere, byte for byte, and no list named one. The scripts and the logs stay.
- **The fourth they did not answer:** what comes next is still theirs to say.
