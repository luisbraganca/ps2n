# ADR 0089: Code run outside an executable compiled once, run wherever it is loaded

| | |
|---|---|
| Status | Accepted; built and measured on copies; kept out at the maintainer's word (2026-12-13), its code on a branch of its own |
| Date | 2026-12-11 |
| Decided by | Maintainer |

## Context

Code a game runs outside its executable (code it loads from its data, as Jak
and Daxter, Jak 3 and Gran Turismo 3 do) is compiled from what runs captured
of it, for the address a run met it at
([ADR 0057](0057-code-run-outside-an-executable-every-version-compiled-picked-by-what-memory-holds.md)):
images of their own, each version of the code at an address in an image of
its own (`ImageInfo::layers`), found by address and checked against what
memory holds before a block of it runs (docs/execution-model.md, "Code an
executable runs outside its own").

Jak 3 loads its code as it goes, into a heap, wherever the heap has room. On
2026-12-09 (docs/app-log.md, "Why Jak 3 keeps meeting new code") 54% of the
blocks its second session met for the first time had the same words as a
block met at another address, 34% of them compiled before the session at
other addresses, 8.3% at the same place in a 4 KB page. The distances between
copies vary. The same code at another address is new code to PS2Native: it is
interpreted, captured, and compiled again for that address.

On 2026-12-11 the maintainer played Jak 3 for about four and a half hours in
three sessions and compiled at the menu nine times, 18 times since
2026-12-09; each took 15 to 72 s by the log of the folder's own compile
(`work\remake.log`), 7 to 63 s of it compiling the C++. The last session, 38
minutes without a compile, still met new code in 1,991 of its 4,538 half
seconds, at most 2.34% of the EE's cycles in one and 0.14% over the session,
and kept the console's pace (59.93 frames a second; the notice was never
due). The folder's compile went from 618 files to 721 that day; its
`ps2n-game.dll` is 109 MB, and 115 MB in the compile that waits for its next
start.

## Decision

Asked "What should we work on next?", the session put three things to the
maintainer ([ADR
0088](0088-a-masked-vif-unpack-reads-its-own-mask-tables-pcsx2s-correction-carried.md),
"Decision"). The third was to compile Jak 3's moved code once, for all the
addresses it is loaded at: Jak 3 would then run out of new code, its compiles
at the menu would get shorter, and its module would shrink. Recommended: not
now. Nothing would change that they could see on the development computer; it
is days of work in the compiler's most delicate part, where time must stay
counted exactly as PCSX2 counts it; and a timing on their laptop would show
whether it is worth doing.

Their answer, the same evening:

> Work on 1 and 3

How it is read: it is worked on, against the recommendation. What it changes
for users is measured first and put to the maintainer before it goes into
their folders or a release, as every such step is.

## The design, as the session chose it, for the maintainer to decide otherwise

- **Code run outside an executable is compiled to run at any address.** Its
  functions are compiled at the address a capture met them at, their home, and
  every address of their own code (a block's start, a branch's target, the
  return address a call leaves, the place an instruction's record is asked for
  at) is counted from where they run: the home plus a distance the runtime
  gives when it enters them. What a jump's or a call's instruction names
  outright (`J`, `JAL`) stays the address it names, as on the console.
- **A relative call or jump to another function** goes, at home, to the
  function compiled there itself, entered at its label, as the executable's
  code does. Elsewhere a call goes through the dispatcher, as a call through a
  register does; a jump goes to that function as far from where it was
  compiled, entered at the label, which the runtime finds once and remembers
  for the next. A jump at home to where nothing was compiled (code compiled
  once, at another address) goes to what memory holds there compiled, which
  the runtime finds as the dispatcher does, entered at the label and
  remembered; the dispatcher where there is none. (Through the runtime
  everywhere, as first built, code at home went back to the dispatcher at
  every such jump to a label that does not begin a function; and at home a
  jump into code compiled elsewhere did: see "Built and checked".)
- **A call or a jump out of such code never puts the function it goes to
  into the one it leaves,** where the compiler would otherwise choose to.
  Told that the function runs at home, the compiler takes its code that runs
  anywhere for much shorter than it is, and puts far more of it into its
  callers than it put of 0.11's code (see "Built and checked").
- **Where code compiled at an address and code compiled elsewhere both hold
  a block,** the code compiled at the address runs it, whichever label asks
  first, as the dispatcher enters it first; and where a label passes its
  block on to other code, the dispatcher's entry there and the target
  remembered for calls and jumps there name that code.
- **The runtime finds such code by what memory holds,** not by its address:
  each place a block can begin at is listed by the fingerprint of its words up
  to the next such place and by their number; where a block is formed outside
  the executable and no compiled code holds it at its address, the words in
  memory there are fingerprinted and looked up, and the code found is checked
  as any other (`IdentifyBody`) before it runs. A filter in front of the list
  turns away, in one read of memory, nearly every fingerprint that no place
  has.
- **What compiled code knows of its blocks** (`FunctionInfo::blocks`) is kept
  for each place a function runs at.
- **Time is counted as before,** by the blocks PCSX2's recompiler would have
  formed (ADR 0011): a block runs compiled only where compiled code can end it
  where that recompiler ends it (`CompiledCodeCanRun`). A block cut short at a
  4 KB page boundary that falls, at the new place, where the function has no
  label is interpreted; how often that happens is measured.
- **Each version of the code is compiled once,** whatever addresses it was met
  at, so that the module and the compiles at the menu get smaller. The
  recompiler (`codeOutside`, `foldCopies` in `recompiler/src/analysis.cpp`)
  takes each run of words captured at consecutive addresses, the largest
  first, to where the same words are held already at another address of the
  same 256 MB: where it agrees with every word held there, and shares 16 words
  with them at least, or all of its own if it has fewer. Its blocks' starts
  and ends go with it, so that the code compiled there has a label wherever a
  block of it began or ended at its own address, and runs there compiled. A
  run stays where it is where a `J` or a `JAL` names an address in it, in the
  executable's code or in what was captured (compiled code calls it there as
  a function of its own), and where it holds fewer than four words. A run
  that differs in one word is another version, and is compiled where it is: a
  function is not split between places.
- **The module version goes from 9 to 10:** what a module and the runtime
  share changes.

## Steps

1. The compiled code and the runtime, with a test program that runs one
   routine at several places, one of them across a page boundary; every test
   on both systems.
2. Each version compiled once.
3. Checked on copies: Jak 3's sessions run again (the same run, less
   interpreted), the four timed games held to the runtime without it and
   timed, the module's size and the compile's time.
4. Put to the maintainer.

## Built and checked (2026-12-12 and 13)

docs/app-log.md, "Code run outside an executable compiled once (ADR 0089)",
has every run. In short:

- **Every test passes** on both systems, none skipped or disabled: 1,493 in
  the development trees, 1,569 on Windows and 1,568 inside WSL 2 in the trees
  that make modules, the relocation program's among them. The four timed
  sessions are the same runs as with 0.11's runtime, fingerprint for
  fingerprint, and their first 600 frames sync point for sync point (ADR
  0078's gate).
- **What it was for, on Jak 3:** its last session replayed on two copies of
  the maintainer's folder, neither compiled for it, one as 0.11 compiles and
  one compiled once: the same run, with half the blocks met as new (5,773
  where 12,102) and two thirds less interpreted (0.04% of the EE's cycles
  where 0.14%; the worst half second 1.01% where 2.34%). On the development
  computer neither copy was ever behind the console's pace, and the notice
  was due on neither.
- **What it costs:**
  - Jak 3's session 6.1% longer (692 s where 652 s), and its
    `ps2n-game.dll`, counted on the same session, 6.2% bigger (117.9 MB where
    111.0 MB): code compiled to run anywhere is longer, and the fold takes out
    9% of Jak 3's instructions. So its module does not shrink, and Jak 3 runs
    slower, not faster, where the Decision expected the reverse.
  - The four timed games against 0.11's code: Jak and Daxter 1.95% longer,
    Gran Turismo 3 0.70%; Agent Under Fire and Killzone, which run no such
    code, as before. Their modules 7.3% and 2.3% bigger.
- **Faults found and corrected on the way:**
  - As first built, Jak 3's session took 20% longer. A relative branch out of
    a function went through the runtime's `jump()`, which enters nothing but
    a function's start, so every compiled frame was left at every other
    label. And code compiled at an address and the same code compiled
    elsewhere each held some blocks of one loop, which passed from one to the
    other at every turn.
  - Then the two timed games that run such code took 4.3% and 1.8% longer.
    One cause was the search of the list of places, a binary search for every
    word of every block formed outside the executable: 2.2% of Jak and
    Daxter's session. The other was the compiler: told at a call that the
    function runs at home, it took the function's code for much shorter than
    it is and put whole functions into others (one file of Jak and Daxter's
    code came to 63% more instructions). A filter in front of the list, and
    calls and jumps kept apart, halved that cost. They took nothing off Jak
    3's.
- **Where Jak 3's time goes** (one profiled run of each copy):
  - Two thirds of the difference is in the game's compiled code itself, the
    code that runs anywhere, 11.8% longer. Compiled with line tables, it is
    spread over the code, in no one place: what such code does more than
    0.11's at every function, call and block (entries and exits 26% longer,
    calls and jumps 17%, block starts 13%). No change to the runtime can take
    it away; compiling to run anywhere only the code met at several
    addresses could, for the rest.
  - A quarter is in the runtime, most of it where a label hands its block on
    to another version of the code. That happens 311 million times in the
    session with 0.11's code too, and now each time also points the
    dispatcher's entry there at the other code, where the first time would
    do: about 10 s of the 53.
- **What it cannot do:**
  - Code GOAL's compiler wrote with absolute addresses (a `lui` and an `ori`
    of an address) holds other words at each address it is loaded at, and
    stays new.
  - A block whose COP2 instruction PCSX2's recompiler decides otherwise at
    the new place is interpreted: 19,715 times in Jak 3's session.

It is in no folder and no release, and was put to the maintainer
(2026-12-13).

## The maintainer's answer (2026-12-13)

Put to them with the results (docs/app-log.md, "Code run outside an
executable compiled once (ADR 0089)"), each with a recommendation:

1. Whether ADR 0089 goes into a release: it makes the game it was built for
   6% slower, and what it gains does not show on the development computer.
   Recommended: keep it out. Its code would be committed to a branch of its
   own on this computer, not pushed, so that it can be taken up again, and
   `main` given the record of what was found. Otherwise, one more round:
   code compiled to run anywhere only where it was met at several addresses,
   and the runtime's extra step taken off, for about a day of work and a
   night of measuring, which no measurement says how much would gain.
   Releasing it as it is would make every game that loads code slower.
2. ADR 0088's change committed and pushed alone, with the website's tile of
   tests, its date and the README. Recommended: yes.
3. The measurement copies deleted, their logs and profiles kept.
   Recommended: yes, once 1 is decided.

Their answer:

> 1. Keep it out
> 2. Yes
> 3. Delete

How it is read:

- **1:** ADR 0089 goes into no release and no folder. Its code, its tests,
  the test program and its part of the execution model are committed on the
  branch `adr-0089` of the repository on the development computer, after
  ADR 0088's change, and are not pushed. `main` has this record, the log and
  the history, and keeps the module version at 9. The design above is what
  that branch holds.
- **2:** ADR 0088's change, its record and the records with it are committed
  and pushed alone, with the website's tile of tests, its date and the
  README (ADR 0088).
- **3:** deleted the same morning (`build\measure\rt89\clean89.ps1`):
  - the copies ADR 0088's and ADR 0089's checks left in `build\measure`:
    Jak 3's copies and their twins, those of the trial of the fold, the
    timed folders' copies of the gates, of the line tables and of the trial
    of calls kept apart, and the runtimes compared (`rt88\base` and `cand`,
    `runtimes\base89`);
  - their 111 runs in the development tree;
  - the four timed copies (`kit75\games\<game>-asis`), compiled and counted
    anew with ADR 0089's code. The copies put aside before it
    (`<game>-asis-base89`, 0.11's programs) took their place, so that they
    are as they were.

  The logs, the profiles and the scripts are kept (`build\measure\rt89`,
  `build\measure\logs`). The runtime's profile of play that the rehearsals
  made with ADR 0089's code gave way to 0.11's again
  (`build\pgo\runtime-windows-0.11.profdata`).

Asked afterwards, the same morning, whether a sentence of the log found
wrong after the push is corrected and pushed (recommended: yes), and whether
every test runs again on the two Windows build trees built from `main` once
ADR 0089's code was taken out, about 35 minutes (recommended: no, the next
release runs them all), they answered:

> 1. Yes
> 2. No

How it is read: the sentence, which said that the rehearsals changed none of
the generated code of the three other training folders, is corrected and
pushed: ADR 0089's first rehearsal compiled most of their files to other
code. The trees built from `main` are not tested again before the next
release.
