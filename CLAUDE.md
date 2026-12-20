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

As of 2026-12-20. This section is replaced when it changes, never added to.

- **Phase 5, Maintenance,** since 2026-11-22 (ADR 0053). Phases 1 to 4 are
  done.
- **Speed during play takes priority over compilation time** (ADR 0090).
  Ratchet & Clank 2's recording took 2.86 times as long on 0.11 as on stock
  PCSX2, and 1.06 times on 0.12 (ADR 0091, ADR 0092). See the [app log](docs/app-log.md#jak-ii-and-ratchet--clank-2-adr-0090)
  for ADR 0090's profile of `blockStart` and the blocks crossing functions.
- **Released:** 0.12, a pre-release, on 2026-12-18: the tag `v0.12` on
  `93dc9d6` (ADR 0092), with PCSX2 v2.9.198 and PS2Native's six changes to its
  code, ADR 0087's and ADR 0088's the first in a release. Published from its
  draft at the maintainer's word. It brought ADR 0091, both of ADR 0090's
  targets: code a program loads is captured as what was in memory together
  (`[[overlay]]`, `runtime/overlays.cpp`, `core/include/ps2n/follow.h`) and
  compiled as code of its own; `blockStart()`'s answers are kept with the
  block; VU0 goes on where it stopped and its waits pass at once; what a
  folder compiled from single blocks runs compiled and is captured again, and
  the compile after that session makes it an overlay. Ratchet & Clank 2's
  recording 1.06 times stock PCSX2's time (0.11: 2.86); on copies, Jak 3 1.2
  to 9.1% faster once counted again, a new game's first session under 1%
  longer. The module version stays 9, but `recomp.h` changed: a folder brought
  up to 0.12 compiles what it changes of its code, and one that has counts of
  play and whose code came out different counts once more after its next
  session. A runtime's profile of play drops the counts of every function a
  change touches: count it again before timing a change to the runtime. The
  pieces of code that begin as other code at their address did are left as
  they are, at the maintainer's word (2026-12-18).
- **On `main`, not released: ADR 0093** (2026-12-18), made by another session
  at the maintainer's word, and reviewed, checked and timed by this one at
  their answers: a first visit to a level runs faster. Where no image holds a
  block a compiled label asks about, the answer that the interpreter carries
  it out is kept with the block too; the transfers between the EE and VU0
  take a short path, in the interpreter (`TransferStep`) and in compiled code
  (`Cop2Move`); `-pace` reports frame times (`host/frame_pacing.h`). Ratchet &
  Clank 2's first visit 0.81 times 0.12's time over three rounds each way, the
  compiled play before it 0.99; against stock PCSX2 with its VU thread on,
  Jak and Daxter 0.91, Gran Turismo 3 0.97, Agent Under Fire 0.76, Killzone
  0.93. The module version stays 9. Pushed; a release "Not yet", at the
  maintainer's word, so not in their folders. The tree a release is made from
  has main's profile again, without the counts of the functions the change
  touched. The copies it was checked on are deleted; the other session's
  `build\measure\play93` is kept until the next release, the setup for timing
  the first visit again.
- **On `main`, not released: ADR 0094** (2026-12-19), the
  maintainer's request: first visits smoother and compiled play lighter in
  Ratchet & Clank 2, Jak II, Jak 3, Gran Turismo 3 and Killzone, each held
  to its own starting point, `9f6d6eb`. Three changes to the EE's
  interpreter and dispatcher (`runtime/ee_provider.cpp`): where a compiled
  label would only hand its block to the interpreter, the dispatcher carries
  the block out itself; a branch that ends a block, and a step that only
  takes its time, have functions of their own. Two test programs
  (`branches`, `entries`) and `game.ps1 -Trace`. Every test on both systems
  passing (1,695 in each development tree, 1,775 and 1,774 in a release's),
  none skipped; the scenes the same at every event test as with the
  starting point's runtime. Over six rounds in turns, settled: Ratchet &
  Clank 2's first visit 12.7% less time, its slowest 1% of frames 13%
  faster, and Jak 3's first visit's CPU thread 4.0% less; the rest
  inconclusive, compiled play as it was in all five. The module version
  stays 9. Committed and pushed at the maintainer's word, a release "Not
  yet"; Jak 3's slowest frames, 0.7% lower in the 1% low, taken as they are
  ("Accept them"). The check in a window they said "Ok" to, which the host
  does not allow with a session run again, was made at the console's pace
  without a window at their "b", with two new options of the host's
  (`-console-pace-from`, `-pace-intervals`): Ratchet & Clank 2's first visit
  kept the console's pace with both runtimes; with the new one fewer of its
  frames came a little late (12 to 19 against 25 to 33 over half a
  millisecond), about as many later, inconclusive by the request's rule.
  The options and the check's records committed and pushed at their word;
  the one frame the new runtime handed on late in every round left as it
  is ("Leave it"). Of the copies it was measured on, the two of no use
  were deleted at their word, the rest (`build\measure\g94`, 12.7 GB) kept
  until the next release; the tree a release is made from has main's
  profile again.
- **On `main`, not released: ADR 0095** (2026-12-20), the maintainer's
  request: less processor time interpreting VU1 in Killzone's first fight
  on a first visit, even at 50 frames a second, and the delay at its first
  right turn, which came at the console's pace in every run, traced and
  addressed wherever it starts. Kept, at their word: VU1's steps that write
  x, y and z and update no flag take a function made for them
  (`runtime/vu_interp.cpp`, `ForXyz`), with a test program (`vuxyz`) and
  four tests that count those steps (`xyz-steps`); and PS2Native's change
  number 7 to PCSX2's code (`patches/pcsx2/0007`): the GS thread spins up
  to 50 µs before it sleeps for VU1's packet, as PCSX2 does for its own
  queue, so that the VU thread's post after each program makes no call into
  the system. Every test on both systems passing (1,741 in each development
  tree, 1,822 and 1,821 in a release's), none skipped. Timed on copies,
  six rounds each way, each runtime with a profile of its own: the x, y and
  z steps alone, the VU thread 1.5% less at the console's pace, settled,
  inconclusive uncapped; with the spin, Killzone's first visit 15.4%
  shorter uncapped, its slowest 1% of frames 18% faster, the turn's late
  frames from seven a run to under one at the console's pace; no game
  slower; the GS thread more than twice as busy in that fight, spinning
  where it slept. The module version stays 9. Committed and pushed at
  their word; 0.13 to be made with it ("4. Yes"). The copies
  (`build\measure\k95`, 3.9 GB) kept until 0.13 is released, then deleted.
- **0.13 in the making** (ADR 0096), at the maintainer's "4. Yes" of
  2026-12-20: ADR 0093, ADR 0094 and ADR 0095 for users, with PCSX2 change
  0007, made as 0.12 was as far as a draft whose notes they read first,
  published at their word. The timed copies keep the captures and counts
  0.12's release made: nothing a game's compiled code is made from changed
  since. Their folders are asked about with the publication.
- **Kept out:** ADR 0089, worked on at the maintainer's "Work on 1 and 3"
  (2026-12-11) and kept out at their word (2026-12-13): code a game runs
  outside its executable compiled once and run wherever it is loaded. It
  halved the code Jak 3 meets as new, but made Jak 3's session 6.1% longer
  (Jak and Daxter 2.0%, Gran Turismo 3 0.7%), two thirds of it in the code
  that runs anywhere itself. Its code is on the branch `adr-0089` on the
  development computer, never pushed; `main` keeps the module version at 9.
  The three training folders that held its modules
  (`build\measure\kit15\games\jakfirst`, `gt3first`, `primal`) hold 0.12's.
- **0.11** (2026-12-09, the tag `v0.11` on `10f22cd`, ADR 0085) brought ADR
  0084's fix and notice, and 0.10 compiling at the menu (ADR 0082):
  - **Compiling at the menu:** where a session has met code not compiled yet,
    the menu over the game offers to compile it while the game waits, and the
    game goes on running it compiled. What the session met is written down as
    a record of its own (`captures\paused-<time>`), the folder's own compile
    runs without a window (`ps2n-remake --paused`), and its modules are loaded
    beside those in use and put in their place (`host/compile_at_menu.cpp`,
    `SwapGameModules`, `ee::ReplaceImagesInUse`): the record of the blocks
    PCSX2 would have formed is kept, so a session in which the player compiled
    so runs again as itself. `-swap-modules`, `-swap-modules-event` and
    `-compile-at` do it for checks; the `modules-swapped` tests hold it to the
    run without.
  - **What a session meets after a compile at the menu** is compiled at its
    end (ADR 0084): 0.10 took the session still being played for merged, and
    that part was never compiled. A session's folder is merged only once its
    record is there (`wizard/merge_plan.h`). Folders 0.10 left so are not
    repaired: what they lost is compiled when the game meets it again.
  - **The notice of new code** shows only where the game falls behind the
    console's pace for a few seconds while it runs such code, in the place of
    ADR 0055's for any (ADR 0084): `host/new_code_notice.h`, under 98% of the
    console's frames a second over the last six readings of 30 frames. Jak 3
    loads its code as it goes, half of it the same code at other addresses,
    which PS2Native compiles for each address (ADR 0057): with 0.10 its notice
    came back 138 times in a session of 158 minutes at the console's pace.

  0.10 (2026-12-08, ADR 0083) brought compiling at the menu. 0.9 (2026-12-07,
  ADR 0081) brought ADR 0080's step: faster interpreters (the
  VU's and the EE's steps by functions of their own; the old ones stay as the
  reference, `-interpreters reference`, and the `interpreters` tests hold the
  new ones to them), and the wizard playing a new game's opening by itself and
  compiling what it met (with presses, up to about 5 minutes, on by default
  with Skip; `--no-opening` for checks). 0.8 (2026-12-05, ADR 0079) brought the
  vector units' interpreter at one place in every build (ADR 0077;
  `PS2N_VU_INTERP_PREFIX` to measure another) and two changes to PCSX2's code
  for speed (ADR 0078, `patches/pcsx2` 0003 and 0004). 0.7 (2026-12-04, ADR
  0076) brought updates that compile again only what the newer programs change
  (ADR 0072, ADR 0073: inline assembly in `ps2n/asm.h` alone), after a session
  only the files of the code it met (ADR 0074), and a speed step (ADR 0075).
- **ADR 0078's speed step is done.** Measured and not kept, each under 1% or
  slower: the event test in integers, the mixer's reverb and IRQ tests, its
  voices prefetched, the VU thread kicked less often or its ring asked for
  ahead, the IOP provider's last block remembered. A smaller VU thread ring
  made runs crash, through a defect of PCSX2's (the ring's room test takes a
  full ring for an empty one when the VU thread sits at its start), which the
  maintainer reported to PCSX2 themselves on 2026-12-06 (its issue 15292):
  PCSX2's own code with the ring at 256 KB crashes the same way. Agent Under Fire's CPU thread waits a
  fifth of its run at the vsync: its GS thread and the GPU set its pace. The
  mixer's time is the bookkeeping of the voices that are off. PCSX2's own
  thread pinning makes every game slower, stock and compiled (2.5 to 7.6%),
  and stays off. Changes to PCSX2's code are tried from a folder of their own
  (`build.ps1 -Pcsx2Trial`, `build.sh --pcsx2-trial`; docs/development.md,
  "Build") and held to the tree without them by `build\measure\same-78.ps1`.
- **Release files:** only 0.12's are kept (`build\release\0.12`, and inside
  WSL); the next release's `-Earlier` is the game in its `check` folder.
  0.11's were deleted on 2026-12-18 at the maintainer's word, their logs kept
  (ADR 0092), as 0.10's were on 2026-12-09 (ADR 0085). ADR 0091's copies
  (`build\measure\rt91`) were deleted the same day, its scripts, logs and
  small records kept.
- **Still fixed of PCSX2's settings** that act on the PS2's processors: the EE
  FPU's modes None and Extra + Preserve Sign, and the Goemon TLB fix. Jak and
  Daxter's session, held to stock PCSX2 whole, differs in VU0's registers and
  twice in the general registers, at every setting; where each kind begins
  was traced to a cause listed in the execution model's "What is not
  reproduced". In Full stock PCSX2 does not get through it, nor does
  PS2Native, at the same address. The default mode's FPU results clamped only
  where that changes them gained nothing on games and were not kept (ADR
  0070).
- **The maintainer's folders:** their PS2Native folders, on both systems, and
  their eleven game folders have 0.12's programs since 2026-12-18, at the
  maintainer's word; the PS2Native folders are made from its commit,
  `93dc9d6`, and hold the downloads' files. Each game folder compiled what
  0.12 changes of its code. Gran Turismo 3, Jak 3, Jak II, Primal, Ratchet &
  Clank 2 and SSX Tricky count once more after their next session of 3
  minutes; Jak 3, Jak II and Ratchet & Clank 2 capture again in it the code
  they load that 0.11 compiled from single blocks, running it compiled, and
  compile it as overlays at its end.
- **PCSX2 followed:** v2.9.198 (ADR 0062; v2.9.189 until then), with seven
  changes of PS2Native's own (`patches/pcsx2`): ADR 0050's; a missing include,
  which stock PCSX2's trees are built with too and which PCSX2 itself has since
  v2.9.201; ADR 0078's two; and since 0.12 (carried from 2026-12-11) ADR
  0087's, the correction of the maintainer's issue 15185, which had no reply in
  30 days, so that a VU0 micro program starts with the current status flags,
  and ADR 0088's, PCSX2's own correction of their issue 15223 from v2.9.204,
  so that a masked unpack reads its own mask tables: the two changes that
  alter a result of a run; and on `main` since 2026-12-20 ADR 0095's, the
  GS thread's spin before it sleeps for VU1's packet. A newer PCSX2 is not
  looked into, at the
  maintainer's word (2026-11-30); on 2026-12-11 the newest was v2.9.226. The
  module version is 9 since 0.7 (ADR 0074, ADR 0075).
- **Thirteen games tried on Windows.** The European releases are Killzone,
  Agent Under Fire, Gran Turismo 3, Jak and Daxter, Silent Hill 3, Primal,
  Silent Hill 2 – Director's Cut and Jak II – Renegade. The US releases are
  Resident Evil – Code: Veronica X, Secret Agent Clank, SSX Tricky, Jak 3
  and Ratchet & Clank 2 – Going Commando. The first two US games reached
  their menus. Jak II and Ratchet & Clank 2 reached gameplay on 0.11
  (ADR 0090). Each folder's `make.txt` gives the path to its disc. At the
  maintainer's word on 2026-11-28 (ADR 0065), Silent Hill 3 was deleted whole, its
  disc image too, and Jak and Daxter's folders on both systems. Jak's disc
  stays, and its two sessions still in use are kept in
  `build\measure\sessions\jak`. Their game folders are in `build\kit\games`:
  eleven folders of ten games (Agent Under Fire has two). The two newest were
  made with 0.11 on 2026-12-14 and 2026-12-17. Secret Agent Clank's folder,
  given 0.11 with the others on 2026-12-09, was no longer there on 2026-12-18. Inside WSL,
  `build/PS2Native/games` has none.
- **Systems:** Windows x64, on two computers of the maintainer's. Linux x64 is
  tested under WSL 2 (Ubuntu 22.04) on the development computer only, and
  described so.
- **Tests:** 1,741 in the development trees on both systems; 1,822 (Windows)
  and 1,821 (Linux) in the trees a release is made from; none skipped, none
  disabled (2026-12-20, with ADR 0095's `vuxyz`; 1,695, 1,775 and 1,774 with
  ADR 0094's `branches` and `entries`; 1,611, 1,689 and 1,688 with ADR
  0093's `revisit`; 1,569, 1,646 and 1,645 in the trees 0.12 was made
  from). Since ADR 0082 the trees a release is made
  from have the `modules-swapped` kind, a test for each program; since ADR
  0084 `unit/host` holds the notice's rule.
- **Speed, as 0.12 has it,** on the maintainer's sessions, against stock PCSX2
  v2.9.198 built as its releases are, with its VU thread on, the games
  compiled with counts of play: Jak and Daxter 0.91 times its time, Gran
  Turismo 3 0.99, Agent Under Fire 0.77, Killzone 0.94, every game less than
  stock PCSX2's time; under WSL 2, Jak and Daxter 0.97 (0.11: 0.91, 0.99,
  0.76, 0.93; 0.97). Ratchet & Clank 2's recording 1.06, over two rounds in
  turns (0.11: 2.86); runs of it differ by up to 5% from one to the next, so
  one pair is not enough. A new game's first session, as 0.9 has it: Jak and Daxter 35.5 s
  where 0.8's took 111.0 s and stock PCSX2 41.8 s, Gran Turismo 3 18.7 s where
  54.7 s and 18.3 s; without the opening 22% and 7% less than 0.8's, and every
  first session at the console's pace on the development computer. A first
  compile at the menu takes 11 to 61 s on the four timed games, a second in the
  same session 4 to 13 s. What measures:
  the three threads' processor time in a run's report,
  `scripts\windows\time-turns.ps1`,
  line tables in a folder's own compile (`PS2N_LINE_TABLES`), the profile's
  lines of the runtime and the core, and what called the system's functions.
  Why Jak and Daxter's compiled run on Windows took about 3% more with 0.5 than
  with 0.4 is not known, and at the maintainer's word it is not looked into
  for now (ADR 0063).
- **Maintenance tools** (ADR 0061): the release's scripts in the repository
  (`b542370`), used for 0.5 to 0.12; this file cut.
- **Dates:** from 2027-01-05, read whether PCSX2's issue 15292, opened on
  2026-12-06, has a reply, and tell the maintainer (ADR 0010). Issue 15185 had
  none in its 30 days, and its correction is carried (ADR 0087); PCSX2
  corrected issue 15223 itself, in v2.9.204, and that correction is carried
  too (ADR 0088).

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
| Touching `runtime/` or `recompiler/` | `docs/execution-model.md`; ADR 0005, ADR 0011 |
| Building, or changing a build tree's settings | `docs/development.md`: "Build", "The runtime itself" |
| Running the tests, or saying what they showed | `docs/development.md`: "Test", "The tests", "When a test fails", "Known differences"; `docs/execution-model.md`, "Comparing two runs" |
| Timing a run, or making a speed claim | `docs/development.md`: "Timing and profiling a run", "Compiled games timed against stock PCSX2"; ADR 0047, ADR 0051, ADR 0075 |
| Changing what a module and the runtime share, or the generated code's headers | `docs/development.md`, "The compiled code in modules of its own". The module version changes with it (`kGameModuleVersion`) |
| PCSX2's code: a change, a newer version, a defect found | `docs/development.md`, "A newer PCSX2 tried, and the move to it"; `patches/pcsx2/README.md`; ADR 0010, ADR 0050, ADR 0053, ADR 0054 |
| Making a release | `docs/development.md`, "A release"; ADR 0042, ADR 0047, ADR 0049 |
| Giving the maintainer's game folders new programs | `docs/development.md`, "The maintainer's game folders brought up to date" |
| Running anything long, or opening a window | `docs/development.md`, "Batches on a computer someone is playing on" |
| Working on Linux | `docs/development.md`: "Linux", "Linux inside WSL, from Windows"; ADR 0038, ADR 0041 |
| The wizard, a game's folder, its own compile, the launcher | `docs/development.md`, "The PS2Native folder, a game's folder and the wizard"; `docs/phase4-proposal.md`; ADR 0028, ADR 0032, ADR 0040, ADR 0045, ADR 0048, ADR 0072, ADR 0073, ADR 0074, ADR 0080, ADR 0082 |
| The menu, the notice, anything drawn over a game | ADR 0012, ADR 0035, ADR 0055, ADR 0060, ADR 0082 |
| A new game, a game's captures, playing one | `docs/development.md`: "A game compiled into the host", "Playing a game, and running a session again"; ADR 0024, ADR 0026, ADR 0057 |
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
