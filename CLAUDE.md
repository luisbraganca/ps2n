# CLAUDE.md

PS2Native (`ps2n`) converts PlayStation 2 games into native applications by
ahead-of-time static recompilation. This repository is a reboot of
`../ps2-uncompiler`, which stays untouched as an archive.

## Read first

- [docs/brief.md](docs/brief.md): the maintainer's brief, verbatim. It is
  authoritative. Its section 11 (AI development rules) applies to every
  session. If an implementation idea conflicts with it, say so; do not bend
  the goals.
- [docs/phase1-feasibility.md](docs/phase1-feasibility.md): the Phase 1
  assessment, with source references into PCSX2, the old project and the
  reference projects.
- [docs/execution-model.md](docs/execution-model.md): how compiled code, the
  fallback interpreter and the PCSX2 core run a program together. Read it
  before touching `runtime/` or `recompiler/`: how time is counted (exactly
  as PCSX2's EE recompiler counts it, by the blocks it would have formed) is
  a contract between the two. Its last two sections are the same for the
  vector units' micro programs and for the I/O processor's code.
- [docs/phase3-report.md](docs/phase3-report.md): what Phase 3 did, how it
  compares with stock PCSX2, what it leaves, and what Phase 4 has to decide
  first.
- [docs/phase4-proposal.md](docs/phase4-proposal.md): Phase 4's design as
  the maintainer decided it (ADR 0028), and its steps, P4.1 to P4.7, with
  their pass criteria; a step P4.8, the folder for others, was added by
  ADR 0033 ([docs/app-log.md](docs/app-log.md) has all eight).
- [docs/development.md](docs/development.md): how things are done, one
  section to a task. Read the section for what you are about to do.
- [docs/adr/README.md](docs/adr/README.md): every decision the maintainer
  has made, each with its digest. Read the record itself before changing
  what it decides.
- [docs/history.md](docs/history.md): how the project got here, phase by
  phase.

The table under "Before you do this, read that" says which of them a task
needs.

## Where things stand

As of 2027-01-02. This section is replaced when it changes, never added to.

- **Phase 5, Maintenance,** since 2026-11-22 (ADR 0053). Phases 1 to 4 are done.
- **Speed during play takes priority over compilation time** (ADR 0090).
- **Released:** 0.16, a pre-release, on 2026-12-27: the tag `v0.16` on `bf350a0`
  (ADR 0107), with PCSX2 v2.9.198 and PS2Native's eight changes to its code.
  Published from its draft at the maintainer's word. It brought the five steps
  made since 0.15. Each has its record, its section in the
  [app log](docs/app-log.md) and, where it changed how a program runs, in
  docs/execution-model.md:
  - **A game compiles what it meets for the first time while it is played** (ADR
    0102): the folder's own `ps2n-remake --more`, at idle priority on processors
    the game does without, and the modules' images put in use beside those there
    are, between two frames (`host/compile_beside.cpp`, its rules in
    `host/beside_plan.h`). Nothing in use is replaced, no compiler is in the
    game's process. The notice of new code and the menu's "Compile new code"
    stay. Processors with two fast cores and slower ones are left without it
    until one is measured.
  - **What it spends its time in is compiled first** (ADR 0103), in a second or
    two, then all of the code met, then **what a level goes on to meet** (ADR
    0104), by a lesser measure.
  - **What games never tried showed, corrected** (ADR 0105): 33 of the
    maintainer's library, made and run by a script and held to stock PCSX2 at
    every sync point, the six that differ each traced to its cause.
    `ps2n-recomp` cuts a function that is too long in code it follows too;
    PS2Native's eighth change to PCSX2's code; a new game's folder has formatted
    memory cards; the notice of new code shows only where at least 0.1% of a
    processor's work is such code. **Nobody has played them:** they are not
    among the games tried (ADR 0108 took them into play by lists of presses,
    below).
  - **A program's waits pass at once wherever an event test finds them** (ADR
    0106): at the end of an event test the runtime carries one time round out
    ahead and keeps nothing of it; where nothing would have changed, all the
    times round short of the next event pass at once (`PassWait()` in
    `runtime/ee_provider.cpp`). The same run in every comparison; nothing is
    compiled again. Waits are left alone while PCSX2's VU thread has work in a
    program it has lately told of its packets, and with a network adapter or a
    hard disk switched on. `ps2n-host -look-ahead on|off|places` for checks and
    timings. Of twenty sessions that wait so, ten take 12 to 55% less time; the
    maintainer's games take the time they took.
- **Since 0.16, not released** (ADR 0108, ADR 0109; the last two sections of
  the [app log](docs/app-log.md)). No release for either step by itself at the
  maintainer's word, their folders as they are until the next one:
  - **All 33 of ADR 0105's games are taken into play by lists of presses**
    (`tests/games/<key>/play.pad`: the way in, then five or six minutes of play
    written by a fixed sequence), made by 0.16's own download. Each session,
    played in a window as a player has it, kept the console's pace in play; is
    the same run with and without the compile beside it; and is the stock run
    in place, time, pictures and sound, in its registers too in 26 and in seven
    by causes traced and listed. Nobody has played them by hand.
  - **The runs as games are played are a script,**
    `scripts\windows\play-games.ps1` (docs/development.md, "Games as they are
    played"), which the part `played` of `release.ps1` runs on a download.
    **Its check with PCSX2's VU thread wants the computer to itself:** beside
    five other runs the program with the fault it is there for passed in three
    of four sessions, and it refuses a busy computer now. A control with a
    known fault is run under the load of the run it vouches for.
  - **What is timed is a folder as its player has it: with its counts of
    play** (ADR 0109). `ps2n-remake --before-play` never makes them; the
    compile when a session has ended does, and the script's part `after` runs
    that one now. ADR 0108 had timed 31 folders without, and told of eleven
    that took more than 1.02 times stock PCSX2's time in play; with them two do.
  - **A folder counts up to the first ten minutes of its session, from the
    boot** (ADR 0109; three until then, ADR 0045, and in 9 of the 31 sessions
    play begins later). Code that never ran in what was counted takes 1.4
    times stock PCSX2's time; two cheaper remedies gave nothing. Kept at the
    maintainer's word.
  - **A system call's handler is run where compiled code made the call** (ADR
    0109; `ps2n-host -syscalls-in-place on|off`): the same run, 1 to 3% less
    time in the five games with most system calls. Kept at the maintainer's
    word.
  - **One test compiles beside a running program**
    (`programs/beside/compiled-while-it-runs`, in the trees with the wizard).
  - **The I/O processor:** what it waits in is 1.6% of the CPU thread's work at
    the most, next to nothing for a look ahead to take. Its code costs 1.6 to
    3.3% of a session against PCSX2's own IOP recompiler in five games of six;
    the samples point to the jumps from one block to the next. A trial with a
    fifth fewer instructions gave 0.8% and is not kept (ADR 0109).
  - **PCSX2's recompiler leaves VU0's accumulator clamped** after a `VMADDw` in
    a block that wrote it (SmackDown vs. Raw 2007). PS2Native does not, as
    the console does not; the execution model lists it. Left so at the
    maintainer's word ("Leave it").
  - **Five small faults of 0.16 are corrected.** Among them: the scripts that
    make a PS2Native folder write the toolchain's sources with Unix line ends,
    so every game on Windows looks at each of its files once, and compiles
    none, at its update to the first release made so.
  - **A run that writes sync points down fills a disk:** 108 bytes each, 9 to 44
    GB a session of six minutes, 134 GB for one. Look at the disk's room first
    (docs/development.md, "Batches on a computer someone is playing on").
- **What those steps left for the next:**
  - **A game compiling beside itself is checked by `play-games.ps1`** (`first`
    and `gate`), on every candidate build that changes it; `ctest` has one test
    program for it.
  - **No comparison of two runs shows what PCSX2's VU thread tells a program in
    the computer's time.** ADR 0106's step passed them all while two games lost
    pictures as they are played: `play-games.ps1`'s part `thread` counts it.
  - **Two builds of one source can differ by 0.9%.** A difference under 1%
    between two builds is settled by one program with a switch, or by several
    builds of each side; a build for their folders or a release is timed in
    turns against the one it replaces (docs/development.md, "The runtime
    itself"). A link of the same objects gives one of two programs: a SHA-256
    names a link, not its code. Nothing of one sitting's late frames is compared
    with another's, and two builds run at the same time are no pair.
  - A session's record lacks the block starts of blocks that first ran from code
    compiled beside the game; the folder compiles the same code from it.
  - **Causes are measured before they are named** (ADR 0109): three named from
    reading code or a compiler's habits were wrong. What samples by the
    instruction and by the function is in `build\measure\play109`.
  - **Next, at the maintainer's word** ("Sure", ADR 0109): the look ahead lets
    Primal's wait pass, its own scheduler with nothing to run, a ninth of its
    CPU thread's work; the runtime alone (ADR 0110). Then a release with
    everything made since 0.16.
  - **Not done, for the maintainer to choose** (ADR 0109 has what each would
    give): two of the 33 games' waits for a clock (13 and 6% of stock PCSX2's
    CPU thread), the runtime alone; the I/O processor's blocks compiled
    together (1.9 to 2.5% of six games' play, 3.6% at the most in one); slower
    computers (a processor with two fast cores has no compile during play, and
    nothing is timed on one); the vector units' run in Ratchet & Clank 2 ("Hold
    it for now", ADR 0104).
  - **Tried, and not recommended as it stands** (ADR 0109): main memory reached
    without the table of addresses (0.6 to 3.6% less in three games' play, 1.0%
    more in Jak and Daxter's session, as in Phase 3; a new version of the
    modules). Code for AVX2 gives 0.6%: not worth it.
  - **ADR 0105's folders are deleted** (`build\measure\sweep105`, but its two
    Tony Hawk folders and its scripts and notes), and with them the sessions
    ADR 0106's timings were made on. The 33 games' folders are
    `build\measure\play108\run\play`; the two zipped discs are unpacked in
    `build\measure\play108\unzipped`.
  - **The profile of play** on Windows, `build\pgo\runtime-windows.profdata`, is
    ADR 0106's (`build\measure\full106\play106-6.profdata`); 0.15's is kept
    beside it (`runtime-windows-before-0.16.profdata`). Inside WSL it was
    counted again for 0.16. The system calls' change has one counted on its
    own code, `build\measure\play109\pgo\base.profdata`: what a change to the
    runtime is built with to be timed (`build.ps1 -RuntimePgoData`), until the
    next release counts its own.
- **0.15** (2026-12-24, the tag `v0.15` on `ed65680`, ADR 0101) brought ADR
  0100: PS2Native brings itself up to date.
  - **The wizard asks GitHub for the list of releases each time it opens** (a
    checkbox in its first step switches that off). At a click it fetches the
    newer one, holds it to GitHub's SHA-256 and unpacks it into `update\`; the
    launcher puts it in place at the next start, all of it or none, and the
    earlier one back where the new wizard does not come up. The games are then
    offered, and compiled there and then (`ps2n-remake --now`). A game's own
    programs never go online.
  - **A published release is offered at once** to every PS2Native, from 0.15 on,
    that opens, and what an earlier one reads of it stays as it is
    (docs/development.md, "PS2Native bringing itself up to date"). 0.14 and
    earlier look for nothing.
- **The releases before it,** each with its record: 0.14 (`ccda2ad`, ADR 0099:
  VU0's clamp mode compiled into a folder's code, make.txt's `vu0-clamp=`; the
  IOP's module linked in the order a folder's sessions ran its blocks), 0.13
  (`f81a51c`, ADR 0096: first visits to levels faster; VU1's interpreter; the GS
  thread's spin before it sleeps), 0.12 (`93dc9d6`, ADR 0092: code a program
  loads captured and compiled as overlays), 0.11 (`10f22cd`, ADR 0085), 0.10
  (ADR 0083: compiling at the menu), 0.9 (ADR 0081: the opening played by the
  wizard, faster interpreters), 0.8 (ADR 0079), 0.7 (ADR 0076: updates that
  compile only what changes).
  - **The module version is 9** since 0.7 (ADR 0074, ADR 0075). A change to what
    a game's code is made from makes every folder compile again at its next
    update, and one that has counts of play may count again after its next
    session (0.12, 0.14).
  - **A runtime's profile of play drops the counts of every function a change
    touches:** count it again before timing a change to the runtime.
- **Measured and not kept:** ADR 0089, code a game runs outside its executable
  compiled once and run wherever it is loaded (Jak 3's session 6.1% longer; its
  code is on the branch `adr-0089` on the development computer, never pushed);
  what ADR 0078 tried of PCSX2's own work on the CPU thread, PCSX2's thread
  pinning among it (every game slower); the default mode's FPU results clamped
  only where that changes them (ADR 0070). The GS thread's spin costs Jak and
  Daxter's session about 2% where nothing is drawn and nothing measurable where
  it is: kept, at the maintainer's word (ADR 0096).
- **Still fixed of PCSX2's settings** that act on the PS2's processors: the EE
  FPU's modes None and Extra + Preserve Sign, and the Goemon TLB fix. Jak and
  Daxter's session, held to stock PCSX2 whole, differs in VU0's registers and
  twice in the general registers, at every setting; where each kind begins was
  traced to a cause listed in the execution model's "What is not reproduced". In
  Full stock PCSX2 does not get through it, nor does PS2Native, at the same
  address.
- **Release files:** only 0.16's are kept (`build\release\0.16`, and inside
  WSL); the next release's `-Earlier` is the game in its `check` folder: play
  and try copies of it, never itself. 0.15's were deleted on 2026-12-27 at the
  maintainer's word, their logs kept (ADR 0107).
- **The maintainer's folders:** their PS2Native folders, on both systems, and
  their eleven game folders have 0.16 since 2026-12-27, the PS2Native folders
  their downloads' files. Nothing was compiled in any game's. Each links its IOP
  module in the order of its next session, at that session's end. Gran Turismo
  3, Jak 3, Jak II, Primal, Ratchet & Clank 2 and SSX Tricky count once more
  after their next session of 3 minutes (pending since 0.12); Jak 3, Jak II and
  Ratchet & Clank 2 capture again in it the code they load that 0.11 compiled
  from single blocks, running it compiled, and compile it as overlays at its
  end. **Nobody had played by hand with anything new since 0.15 when 0.16 was
  published:** the newest session in those folders is of 2026-12-17. A Jak and
  Daxter the download made, for playing by hand, is in `build\measure\try-0.16`.
- **PCSX2 followed:** v2.9.198 (ADR 0062), with eight changes of PS2Native's own
  (`patches/pcsx2/README.md`): ADR 0050's; a missing include, which stock
  PCSX2's trees are built with too; ADR 0078's two and ADR 0095's, for speed;
  and three that alter a result of a run, ADR 0087's and ADR 0088's (since 0.12)
  and ADR 0105's (since 0.16). A newer PCSX2 is not looked into, at the
  maintainer's word (2026-11-30); on 2026-12-11 the newest was v2.9.226. Changes
  to PCSX2's code are tried from a folder of their own (`build.ps1 -Pcsx2Trial`,
  `build.sh --pcsx2-trial`; docs/development.md, "Build") and held to the tree
  without them by `build\measure\same-78.ps1`.
- **Thirteen games tried on Windows.** The European releases are Killzone, Agent
  Under Fire, Gran Turismo 3, Jak and Daxter, Silent Hill 3, Primal, Silent Hill
  2 – Director's Cut and Jak II – Renegade. The US releases are Resident Evil –
  Code: Veronica X, Secret Agent Clank, SSX Tricky, Jak 3 and Ratchet & Clank 2
  – Going Commando. The first two US games reached their menus. Jak II and
  Ratchet & Clank 2 reached gameplay on 0.11 (ADR 0090). Each folder's
  `make.txt` gives the path to its disc. At the maintainer's word on 2026-11-28
  (ADR 0065), Silent Hill 3 was deleted whole, its disc image too, and Jak and
  Daxter's folders on both systems. Jak's disc stays, and its two sessions still
  in use are kept in `build\measure\sessions\jak`. Their game folders are in
  `build\kit\games`: eleven folders of ten games (Agent Under Fire has two;
  Secret Agent Clank's was no longer there on 2026-12-18). Inside WSL,
  `build/PS2Native/games` has none.
- **Systems:** Windows x64, on two computers of the maintainer's. Linux x64 is
  tested under WSL 2 (Ubuntu 22.04) on the development computer only, and
  described so.
- **Tests:** 2,026 in the development trees on both systems; 2,112 (Windows) and
  2,111 (Linux) in the trees a release is made from; none skipped, none disabled
  (2027-01-02, ADR 0109).
- **Speed, as 0.16 has it,** on the maintainer's sessions, against stock PCSX2
  v2.9.198 built as its releases are, with its VU thread on, the games compiled
  with counts of play: Jak and Daxter 0.90 times its time, Gran Turismo 3 0.97,
  Agent Under Fire 0.75, Killzone 0.92; under WSL 2, Jak and Daxter 0.93 (0.14:
  0.91, 0.97, 0.76, 0.92; 0.92). In the same rounds 0.15's runtime took the same
  time, within 0.7%. At the console's pace, in the first minute of four of the
  sessions ADR 0106 gained most in, the game's main thread works 8 to 18% less
  with the look ahead. Jak and Daxter's timing draws nothing (the null
  renderer), the other three draw with Vulkan. Ratchet & Clank 2's recording
  took 1.06 times stock's time with 0.12 (0.11: 2.86); runs of it differ by up
  to 5%. Of ADR 0105's 33 games, compiled for their first session, the median
  took 1.01 times stock's time before ADR 0106's step (0.70 to 1.31). Taken
  into play for five or six minutes, with their counts of play, 31 of them take
  a median of 0.91 times stock's time in play with 0.16, one round each (0.60 to
  1.05; ADR 0109): 24 less than 0.95, two more than 1.02, Silent Hill –
  Shattered Memories and, by a hair, SmackDown vs. Raw 2007, whose counts hold
  none of their play. A ratio that moves by
  a hundredth from one release's timing to the next can hide a settled 3%: two
  runtimes are compared in turns (`time-turns.ps1`). A new
  game's first session and a compile at the menu: ADR 0081 and the app log's
  section of ADR 0082. What measures: the three threads' processor time in a
  run's report, `scripts\windows\time-turns.ps1`, line tables in a folder's own
  compile (`PS2N_LINE_TABLES`), the profile's lines of the runtime and the core,
  and what called the system's functions. Why Jak and Daxter's compiled run on
  Windows took about 3% more with 0.5 than with 0.4 is not known, and at the
  maintainer's word it is not looked into for now (ADR 0063).
- **Maintenance tools** (ADR 0061): the release's scripts in the repository,
  used for 0.5 to 0.16.
- **Dates:** from 2027-01-05, read whether PCSX2's issue 15292, opened on
  2026-12-06, has a reply, and tell the maintainer (ADR 0010).

## Rules for every session

They hold whatever the task. The decision each comes from is in
[docs/adr/README.md](docs/adr/README.md).

### The maintainer decides

- Phases are gated: stop at the end of each and ask for approval.
- Do not commit unless asked. Do not push to GitHub or delete repositories
  without explicit authorization. Ask before installing software.
  A new dependency is software too.
- Record every decision the maintainer makes as an architecture decision
  record under `docs/adr/`, with their exact words and how they were read,
  and give it its entry in the index. What a session decides within a step
  is listed in the record as its choice, "for the maintainer to decide
  otherwise".
- A change to how time is counted, or to what is compared with stock PCSX2,
  goes to the maintainer first (ADR 0015, ADR 0019).
- A step that changes what users get is measured first, and put to the
  maintainer before it goes into a game's folder or a release.
- Whether PS2Native moves to a newer PCSX2 is the maintainer's to decide,
  after the results (ADR 0053). So is each change PS2Native carries to
  PCSX2's code; one that would alter a result of a run needs their word on
  that too (ADR 0050).
- The maintainer's own game folders are never measured on or tried on:
  copies are, in `build\measure`. They keep their programs unless the
  maintainer says otherwise, and their memory cards, sessions and settings
  stay as they are.
- Artifacts of PCSX2's renderer that stock PCSX2 shows too are left to
  PCSX2. A setting of PCSX2's own that removes them is put to the maintainer
  (ADR 0026).

### Commits and GitHub

- Commit messages never reference Claude: leave out the `Co-Authored-By`
  and `Claude-Session` lines a session adds by default
  ([ADR 0020](docs/adr/0020-no-claude-references-in-commit-messages.md)).
  Naming the file `CLAUDE.md` is fine.
- Pushing `main` publishes the website, which is `docs/` (ADR 0014). When a
  number or a state the page repeats changes, `docs/index.html`, the date at
  its foot and `README.md` change with it (`docs/site/README.md`).

### PCSX2

- PCSX2's `AGENTS.md` forbids AI-generated contributions and any automated
  posting to its GitHub. Never open issues or pull requests there, never
  comment there, and never write what is posted there (code, commit
  messages, descriptions, issue texts, replies). The maintainer may
  contribute a fix themselves; a session may explain and point, no more
  ([ADR 0010](docs/adr/0010-pcsx2-fix-goes-upstream-through-the-maintainer.md)).
  A commit message here never names one of PCSX2's issues or pull requests
  by its address or as `PCSX2/pcsx2#` and a number: GitHub would post a
  reference there.
  Asked by the maintainer for a draft of an issue, or for one "as a guide",
  a session writes none, and says where the defect is and how it is seen.
- Never edit the submodule `third_party/pcsx2`. A change PS2Native carries is
  a patch in `patches/pcsx2`; a session's own trial is made on a copy in the
  build tree, or in a worktree (ADR 0050, ADR 0061).
- PCSX2 (GPL-3.0+) may be reused with attribution. AnyPS5 is GPL-2.0-only:
  read it for ideas, never copy its code.
- What PS2Native builds carries PS2Native's branding and never PCSX2's logo,
  and PS2Native's logo is not put on PCSX2's interface. PCSX2's name stays
  wherever it is attribution. A finished game shows nothing of what the core
  can draw over the picture: that is switched off by settings, never restyled
  by patching PCSX2. The notice and the menu over a game are PS2Native's own
  (ADR 0012).
- Never run stock `pcsx2-gsrunner` here: it writes into the maintainer's own
  `Documents\PCSX2`.

### Games, the BIOS and the repository

- No BIOS images, game data, or code generated from a game or from a BIOS in
  the repository.
  Everything made from them (C++, captures, pictures, profiles) stays in the
  build tree, which git ignores.
- The maintainer's games, their BIOS dumps and PCSX2's archive of patches are
  used where they are: read them, never copy them.
- Nothing from a game or a BIOS goes on the website, into `tests/games` or
  into a release. PCSX2's patches are never shipped (ADR 0014, ADR 0028,
  ADR 0042).
- `build\` is never deleted or cleaned whole. Beside the build trees it holds
  the maintainer's game folders, with their memory cards and sessions, the
  profiles of play and the measurement folders. (New with ADR 0061, kept at
  the maintainer's word.)

### The computer is the maintainer's

- A game the maintainer may be playing keeps its pace. Before anything heavy,
  look whether one runs from `build\kit\games`, and read the answer before
  starting. Windows work runs at below-normal priority, Linux work on half
  the processors, long scripts on a desktop of their own.
- Never stop a process you did not start. On 2026-11-21 a check stopped
  every `ps2n-host` it found, and closed the maintainer's game.
- A window is checked with the sound off, or on the hidden desktop: the
  sound comes out of the maintainer's speakers.

### What a session may claim

- Never invent test or benchmark results, and never skip a failing test
  silently. A performance or compatibility claim needs a reproducible
  measurement. A speed claim against stock PCSX2 says which stock PCSX2:
  with VU1 on the main processor thread, as every comparison of two runs has
  it, or with its VU thread on, PCSX2's default where there are three cores
  or more, which is much faster on some games (ADR 0051).
- A skipped test is not a passed one. Without a BIOS the tests that boot
  programs are skipped, and ctest counts a skipped test among those that did
  not fail: look for "Skipped" before saying that every test passed.
- Linux is described everywhere as tested under WSL 2 (Ubuntu 22.04) on the
  development computer, until a Linux machine of its own runs PS2Native. It
  is never reported as working beyond that (ADR 0004, ADR 0041).
- A test goes into a list of known differences only after its cause is
  known, and every difference left is listed with its cause.
- No bug, and no other problem, is ever blamed on AI: AI cannot take
  responsibility for a human's decisions ([AGENTS.md](AGENTS.md), ADR 0067).
  A session still says plainly what it did and what went wrong.

### What counts as correct

- Never substitute emulation, interpretation or a run-time JIT for static
  recompilation without a documented, approved fallback.
  No recompiler for PS2 code ships in a generated game; the rule covers PS2
  program code only (ADR 0003, ADR 0006).
- On no line of a console-recorded test may stock PCSX2 be right and
  PS2Native wrong. Instruction semantics follow PCSX2's recompiler, and the
  console where a recording shows the recompiler wrong (ADR 0005).
- Time is counted exactly as PCSX2's EE recompiler counts it. A run on
  PS2Native is the stock run, sync point for sync point. A difference is a
  defect to find, unless it comes from an instruction that deliberately
  follows the console and is listed with its cause (ADR 0011).
- Investigate root causes before changing code. After repeated failed
  attempts, stop and reassess instead of trying variations.
- Windows x64 and Linux x64 are required; macOS, Android and iOS are
  optional. Build and test nothing for an optional platform unless asked
  (ADR 0001).

### When two sessions work at once

- They agree before timing anything, say "go" and "done" around every
  timing, and name the files they touch. Whichever commits second rebases
  onto the first (ADR 0018, ADR 0021).

## Before you do this, read that

| Before | Read |
|---|---|
| Touching `runtime/` or `recompiler/` | `docs/execution-model.md`; ADR 0005, ADR 0011; for when a program's time passes, ADR 0106 and what no comparison of two runs shows (`docs/development.md`, "What the host reports after a run") |
| Building, or changing a build tree's settings | `docs/development.md`: "Build", "The runtime itself" |
| Running the tests, or saying what they showed | `docs/development.md`: "Test", "The tests", "When a test fails", "Known differences"; `docs/execution-model.md`, "Comparing two runs" |
| Timing a run, or making a speed claim | `docs/development.md`: "Timing and profiling a run", "Compiled games timed against stock PCSX2", "The runtime itself" (two builds of one source); ADR 0047, ADR 0051, ADR 0075, ADR 0104, ADR 0109 (a folder is timed with its counts of play) |
| Changing what a module and the runtime share, or the generated code's headers | `docs/development.md`, "The compiled code in modules of its own". The module version changes with it (`kGameModuleVersion`) |
| PCSX2's code: a change, a newer version, a defect found | `docs/development.md`, "A newer PCSX2 tried, and the move to it"; `patches/pcsx2/README.md`; ADR 0010, ADR 0050, ADR 0053, ADR 0054 |
| Making a release, or changing what is at the root of PS2Native's folder | `docs/development.md`, "A release", "PS2Native bringing itself up to date"; ADR 0042, ADR 0047, ADR 0049, ADR 0100, ADR 0108 |
| Giving the maintainer's game folders new programs | `docs/development.md`, "The maintainer's game folders brought up to date" |
| Running anything long, or opening a window | `docs/development.md`, "Batches on a computer someone is playing on" |
| Working on Linux | `docs/development.md`: "Linux", "Linux inside WSL, from Windows"; ADR 0038, ADR 0041 |
| The wizard, a game's folder, its own compile, the launcher | `docs/development.md`, "The PS2Native folder, a game's folder and the wizard"; `docs/phase4-proposal.md`; ADR 0028, ADR 0032, ADR 0040, ADR 0045, ADR 0048, ADR 0072, ADR 0073, ADR 0074, ADR 0080, ADR 0082, ADR 0100, ADR 0102, ADR 0103, ADR 0104 |
| The menu, the notice, anything drawn over a game | ADR 0012, ADR 0035, ADR 0055, ADR 0060, ADR 0082 |
| A new game, a game's captures, playing one | `docs/development.md`: "A game compiled into the host", "Playing a game, and running a session again"; ADR 0024, ADR 0026, ADR 0057, ADR 0105 |
| Trying games as they are played, holding a session to stock PCSX2, checking a change with PCSX2's VU thread | `docs/development.md`, "Games as they are played"; ADR 0105, ADR 0106, ADR 0108, ADR 0109 |
| Micro code, IOP code, the BIOS's code | `docs/execution-model.md`, its last two sections; `docs/development.md`, their sections; ADR 0017, ADR 0022, ADR 0023 |
| The website or the README | `docs/site/README.md`; ADR 0014 |
| Wondering why something is as it is | `docs/adr/README.md`, by subject; `docs/history.md`; the logs: `docs/poc-log.md` (Phase 2), `docs/game-log.md` (Phase 3), `docs/app-log.md` (Phases 4 and 5) |

## Layout

```
third_party/pcsx2         PCSX2, a pinned submodule. Never edit it
patches/pcsx2             PS2Native's changes to PCSX2's code, one patch to a change
third_party/ps2autotests  test programs recorded on a console, a pinned submodule
cmake/                    how PS2Native's targets join PCSX2's own CMake project
core/, recompiler/        the build-time tools, with no PCSX2 dependency: decoder, assembler, readers, ps2n-recomp
runtime/                  what PS2Native adds to the core at run time: the EE, VU and IOP providers, instruction
                          semantics, what a module of compiled code and the runtime share
host/                     ps2n-host: the runtime's program, the test bench, the window a game is played in, the menu
wizard/                   ps2n-wizard, the application a game is made with; ps2n-remake, a game folder's own compile
tests/                    unit tests, test programs, recorded baselines, lists of known differences
scripts/windows, linux    build, test, kit, game, and the long ones: release, update-games, time-games, time-turns, try-pcsx2
assets/                   branding
docs/                     the brief, the logs, the decisions (adr/), how things are done (development.md); and the
                          website, which GitHub Pages serves from this folder
version.txt               PS2Native's version
build/, deps/             git-ignored. build/ holds the build trees and much that cannot be made again: see the rules
```

`docs/development.md`, "Layout", says what is in each.

## Build and test

- **Build:** `scripts\windows\build.ps1`; add `-Reconfigure` after changing
  any CMake file. It enters the Visual Studio developer shell by itself.
- **The trees:** `build\windows-clang`, for development, the compiled code in
  the host; `build\windows-clang-module`, the compiled code in modules, with
  the wizard: what a release and the PS2Native folder are made from
  (`-BuildDir`); `build\windows-clang-stock`, stock PCSX2 as its releases are
  built, for timings.
- **Test:** `scripts\windows\test.ps1 -Bios <BIOS image>`, with `-Filter
  <regex>` and `-BuildDir`. The BIOS is the maintainer's `SCPH-70004` dump in
  `Documents\PCSX2\bios`. A failing test's files are in
  `<tree>\ps2n\tests\<test name>`.
- **Linux:** in WSL 2 with Ubuntu 22.04, in the clone `~/ps2n`, never on
  `/mnt/c`: `scripts/linux/build.sh`, `PS2N_BIOS=<BIOS image>
  scripts/linux/test.sh`. From Windows: `scripts\windows\wsl.ps1`.

## Development machine

Windows 11 x64 (i5-14600KF, 64 GB). Visual Studio Build Tools 2026 provides
clang-cl, CMake and Ninja, but only inside a developer shell; the command that
enters one is in `../ps2-uncompiler/CLAUDE.md` under "Build and test". The
Vulkan SDK is in `C:\VulkanSDK`. Stock PCSX2 is installed in
`C:\Program Files\PCSX2`, with its data (including the maintainer's BIOS
dumps) in `Documents\PCSX2`. Game workspaces from the old project are under
`C:\ps2\`. Use the BIOS dumps only after the maintainer says which.

## Keeping this file short

Every session reads all of this file, so it holds only what every session
needs: the rules, where things stand, and where to read. It had grown to
24,000 words before ADR 0061 cut it.

- **"Where things stand"** is replaced when it changes.
- **A decision** gets its record in `docs/adr/` and its entry in
  `docs/adr/README.md`. It comes here only where it makes a rule for every
  session.
- **What was done and measured** goes into the log (`docs/app-log.md`), and
  a short paragraph of it into `docs/history.md`.
- **How something is done** goes into `docs/development.md`.
