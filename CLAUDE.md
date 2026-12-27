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

As of 2026-12-27. This section is replaced when it changes, never added to.

- **Phase 5, Maintenance,** since 2026-11-22 (ADR 0053). Phases 1 to 4 are
  done.
- **Speed during play takes priority over compilation time** (ADR 0090).
  Ratchet & Clank 2's recording took 2.86 times as long on 0.11 as on stock
  PCSX2, and 1.06 times on 0.12 (ADR 0091, ADR 0092). See the [app log](docs/app-log.md#jak-ii-and-ratchet--clank-2-adr-0090)
  for ADR 0090's profile of `blockStart` and the blocks crossing functions.
- **0.16 in the making** (ADR 0107), at the maintainer's "3. a)" of 2026-12-27:
  the five steps below for users, as far as a draft whose notes they read
  first, published at their word. Its runtime on Windows is built with ADR
  0106's profile of play, so that it is the program timed and checked there.
  Their PS2Native folders and eleven game folders are given it once it is
  published ("2. Yes, with the release").
- **Kept, at the maintainer's word, and in no release yet.** Each has its
  record, its section in the [app log](docs/app-log.md) and, where it changed
  how a program runs, in docs/execution-model.md:
  - **A game compiles what it meets for the first time while it is played**
    (ADR 0102, 2026-12-24): the folder's own `ps2n-remake --more`, at idle
    priority on processors the game does without, and the modules' images put
    in use beside those there are, between two frames
    (`host/compile_beside.cpp`, its rules in `host/beside_plan.h`). Nothing in
    use is replaced, no compiler is in the game's process. The notice of new
    code and the menu's "Compile new code" stay. Ratchet & Clank 2's session of
    66 minutes: 944 late frames where 8,057. Processors with two fast cores and
    slower ones are left without it until one is measured.
  - **The code a game spends its time in is compiled first** (ADR 0103,
    2026-12-25), in a second or two; all of the code met beside it.
  - **What a level goes on to meet is compiled too** (ADR 0104, 2026-12-26), by
    a lesser measure, while no compile of all the code runs or is owed.
  - **What games never tried showed, corrected** (ADR 0105, 2026-12-26): 33 of
    their library, made and run by a script and held to stock PCSX2 at every
    sync point, the six that differ each traced to its cause. `ps2n-recomp`
    cuts a function that is too long in code it follows too; PS2Native's eighth
    change to PCSX2's code; and, at their answers, a new game's folder gets
    formatted memory cards, and the notice of new code shows only where at
    least 0.1% of a processor's work is such code. **Nobody has played them:**
    they are not among the games tried.
- **What those steps left for the next:**
  - `ctest` runs no compile beside a game: those checks are scripts,
    `build\measure\play102` (`notes102.md` there), and are run on every
    candidate build that changes it, the check in a window among them.
  - **Two builds of one source can differ by 0.9%.** A difference under 1%
    between two builds is settled by one program with a switch, or by several
    builds of each side; a build for their folders or a release is timed in
    turns against the one it replaces (docs/development.md, "The runtime
    itself"). A link of the same objects gives one of two programs: a SHA-256
    names a link, not its code. Nothing of one sitting's late frames is
    compared with another's, and two builds run at the same time are no pair.
  - A session's record lacks the block starts of blocks that first ran from
    code compiled beside the game; the folder compiles the same code from it.
  - Seen and not done: the app log's "What is left" of ADR 0104 (the vector
    units' run in Ratchet & Clank 2 first; "Hold it for now") and of ADR 0105
    (the 15 games that stopped at a menu, a film or a question, taken into
    play).
- **The fifth of them, a program's waits pass at once wherever an event test
  finds them** (ADR 0106, 2026-12-27). The step for the maintainer's "7. c",
  the EE's FPU in its mode Full made faster for Max Payne 2, measured first:
  the session's reason for it was a guess, and wrong. In that game's play the
  FPU's arithmetic is 2.8% of the CPU thread and one loop that only waits 26.6%,
  so the step went after such loops, in every game.
  - **How:** at the end of an event test the runtime carries one time round out
    ahead from where the program is, and keeps nothing of it; where every
    register comes back as it was, only what memory held was stored and only
    what an event alone changes was read, all the times round short of the next
    event pass at once (`PassWait()` in `runtime/ee_provider.cpp`;
    docs/execution-model.md, "Waits an event test lets pass"). The same run at
    every event test, in code any version compiled and in code not compiled
    yet; nothing is compiled again, the module version stays 9. A wait is
    looked at once and then known again at its place by what it goes by
    (`KnownWait`): a version that looked each time had passed every check when
    the timing of twenty sessions showed nine of them slower for it, by up to
    14%. In a program PCSX2's VU thread has lately told of its packets, waits
    are left alone for as long as that thread has work, those compiled code
    lets pass by itself among them, which had never asked (a wait that reads
    the GS's status passed at once since 0.7, ADR 0075; no game tried is known
    to have lost a picture by it). With a network adapter or a hard disk
    switched on, all of them are. `ps2n-host -look-ahead on|off|places` for
    checks and timings.
  - **Measured,** one program with it on and off, twenty sessions as fast as
    they go: ten take 12 to 55% less time (Max Payne 2's play 21%), six 2 to
    6%, four the same; against stock PCSX2, its VU thread on, a median of 0.91
    times its time where 0.98. The maintainer's games, which wait little that
    way, take the time they took.
  - **Checked:** 35 sessions of the 33 games and four of the maintainer's, on
    copies, with it at every event test and without: the same run. The 33 again
    with the compile beside them: the stock run. Every test of the four trees.
    In every comparison of two runs `ctest` makes, the run that is checked
    looks ahead at every event test, and looks at each wait known again all the
    same (`-look-ahead places`; one that is none fails the run). **No
    comparison shows what the VU thread tells a program in the computer's
    time:** the step passed them all while both Tony Hawk games lost pictures
    as they are played, and the rule for it passed them all while it missed
    what comes as the EE's thread sleeps at the end of a frame
    (docs/development.md says how that is looked at).
  - **Their answers** (2026-12-27): kept, committed and pushed; their folders
    given it with the release ("2. Yes, with the release"); what comes next is
    0.16 ("3. a)"), before the I/O processor's code and the 15 games not taken
    into play.
  - **The profile of play:** the tree a release is made from is built with this
    step's own, `build\measure\full106\play106-6.profdata`; ADR 0104's is
    `build\measure\left104\hot111.profdata`, ADR 0103's
    `build\measure\hot103\hot103.profdata`, ADR 0102's
    `build\measure\play102\play102.profdata`.
    `build\pgo\runtime-windows.profdata` is still 0.15's. The programs timed
    and checked are kept in `build\measure\full106\programs\P6`.
- **Released:** 0.15, a pre-release, on 2026-12-24: the tag `v0.15` on
  `ed65680` (ADR 0101), with PCSX2 v2.9.198 and PS2Native's seven changes to
  its code, as 0.13 and 0.14. Published from its draft at the maintainer's
  word. It brought ADR 0100, from their question about "on-the-fly upgrades":
  PS2Native brings itself up to date.
  - **The wizard asks GitHub for the list of releases each time it opens** (a
    checkbox in its first step switches that off). At a click it fetches the
    newer one, holds it to GitHub's SHA-256 and unpacks it into `update\`; the
    launcher puts it in place at the next start, all of it or none, and the
    earlier one back where the new wizard does not come up. The games are then
    offered, and compiled there and then (`ps2n-remake --now`). A game's own
    programs never go online.
  - **From now on a published release is offered at once** to every PS2Native,
    from 0.15 on, that opens, and what an earlier one reads of it stays as it
    is (docs/development.md, "PS2Native bringing itself up to date"). 0.14 and
    earlier look for nothing: 0.15 is fetched by hand.
  - **Nothing that runs a game changed since 0.14.** Its runtime is 0.14's,
    instruction for instruction, made with 0.14's profile of play and not timed
    again, and a game made by 0.14 has nothing to compile.
- **0.14** (2026-12-23, the tag `v0.14` on `ccda2ad`, ADR 0099) brought ADR
  0097, the maintainer's request: less processor time running VU0 and the IOP
  during compiled play in Ratchet & Clank 2, Jak II, Jak 3, Gran Turismo 3 and
  Killzone, even at the console's pace.
  - **VU0's clamp mode compiled into a folder's code** (make.txt's
    `vu0-clamp=`, `ps2n-recomp --vu0-clamp`, `kVu0ClampFixed` in the image's
    settings): a block made for another mode than the machine's runs
    interpreted. Agent Under Fire (`extra`) and Killzone (`none`) boot in
    PCSX2's default mode, and the boot's 102 blocks holding a VU0
    instruction run so, 942 EE cycles, until their executable starts.
  - **The IOP's module linked in the order a folder's sessions ran its
    blocks,** most first (`iop-functions-ran.txt`, written at a session's
    end and merged by the compile after it). A new game's opening writes
    none, its IOP code being interpreted then: a folder takes the order from
    its first session.
  - **Timed on copies in turns against 0.13:** 1.0 to 2.7% less of the CPU
    thread in every game at its pace, no more late frames, Killzone's
    turn's gain kept; uncapped, 2.75 to 4.0% less in four games, Gran
    Turismo 3 inconclusive.

  The module version stayed 9, but what a game's compiled code is made from
  changed: a folder an earlier version made compiles its EE code again when it
  is brought up to date, and the functions holding VU0 instructions lose their
  counts until it counts again after its next session. A runtime's profile of
  play drops the counts of every function a change touches: count it again
  before timing a change to the runtime.
- **0.13** (2026-12-21, the tag `v0.13` on `f81a51c`, ADR 0096) brought ADR
  0093 (where no image holds a block a compiled label asks about, the
  interpreter's answer kept with the block; the transfers between the EE
  and VU0 by a short path; `-pace`), ADR 0094 (the dispatcher carries out
  the blocks a compiled label would only hand on; a branch ending a block,
  and a step that only takes its time, with functions of their own;
  `-console-pace-from`, `-pace-intervals`) and ADR 0095 (VU1's steps that
  write x, y and z and update no flag by a function of their own,
  `ForXyz`; PCSX2 change 0007, the GS thread spinning up to 50 µs before it
  sleeps for VU1's packet, where PCSX2's own GS thread sleeps at once).
  Ratchet & Clank 2's first visit to a level 0.81 times 0.12's time, then
  12.7% less again; Killzone's first fight 15.4% shorter uncapped. Two
  sentences of its notes were corrected and one added the same day, at the
  maintainer's word.
- **The spin's cost** (ADR 0096): Jak and Daxter's timed session, nothing
  drawn, took 3.2% longer with 0.13 than with 0.12 in turns, settled; with
  the spin switched off by PCSX2's own setting (`WAIT_SPIN_MICROSECONDS=0`),
  2.05% less than with it in all ten rounds, and 1.1% longer than 0.12,
  both inconclusive by ADR 0095's rule. Drawn with Vulkan, the spin cost
  nothing that could be measured (0.7% less time with it, inconclusive),
  the GS thread as busy either way. Kept as it is, at the maintainer's word
  (2026-12-21). A copy of `time-turns.ps1` that sets an environment
  variable for one side is in `build\measure\jak96`.
- **0.12** (2026-12-18, the tag `v0.12` on `93dc9d6`, ADR 0092) brought ADR
  0091, both of ADR 0090's targets: code a program loads is captured as what
  was in memory together (`[[overlay]]`, `runtime/overlays.cpp`,
  `core/include/ps2n/follow.h`) and compiled as code of its own;
  `blockStart()`'s answers are kept with the block; VU0 goes on where it
  stopped and its waits pass at once; what a folder compiled from single
  blocks runs compiled and is captured again, and the compile after that
  session makes it an overlay. Ratchet & Clank 2's recording 1.06 times
  stock PCSX2's time (0.11: 2.86). `recomp.h` changed: a folder brought up
  to 0.12 compiled what it changes of its code, and one that has counts of
  play and whose code came out different counts once more after its next
  session. ADR 0087's and ADR 0088's changes to PCSX2's code were the first
  in a release. The pieces of code that begin as other code at their
  address did are left as they are, at the maintainer's word (2026-12-18).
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
- **Release files:** only 0.15's are kept (`build\release\0.15`, and inside
  WSL); the next release's `-Earlier` is the game in its `check` folder.
  0.14's were deleted on 2026-12-24 at the maintainer's word, their logs kept
  (ADR 0101), as 0.13's were on 2026-12-23 (ADR 0099). The copies ADR 0100
  was tried on (`build\measure\su100`, on both systems) were deleted the same
  day, their scripts and logs kept.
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
  their eleven game folders have the programs of ADR 0104's commit,
  `c7cf551`, since 2026-12-26 (ADR 0103's, `6226757`, the day before; ADR
  0102's, `f6778a3`, the day before that), at the maintainer's word, ahead
  of a release: the version they show is still 0.15, and the PS2Native
  folders are made from the tree (`kit.ps1`, `kit.sh`), no longer a
  release's downloaded files. Each game compiles what it meets beside itself
  from its next start in a window, what it spends its time in first, and
  what a level goes on to meet after that. Their runtime is the build ADR
  0104 timed and checked, byte for byte (`ps2n-host` A403F1FF3B98); the one
  that came out 0.7 to 0.9% slower in Ratchet & Clank 2 is in no folder any
  more. No game folder had anything to compile at any of the three updates,
  nor at 0.15's on 2026-12-24; at 0.14's, the day before, each had compiled
  its EE
  code again and been given its VU0 clamp mode in its `make.txt` (`extra` for
  both of Agent Under Fire's, `none` for Killzone's). Each links its IOP module
  in the order of its next session, at that session's
  end. Gran Turismo 3, Jak 3, Jak II, Primal, Ratchet & Clank 2 and SSX
  Tricky count once more after their next session of 3 minutes (pending
  since 0.12); Jak 3, Jak II and Ratchet & Clank 2 capture again in it the
  code they load that 0.11 compiled from single blocks, running it
  compiled, and compile it as overlays at its end.
- **PCSX2 followed:** v2.9.198 (ADR 0062; v2.9.189 until then), with eight
  changes of PS2Native's own (`patches/pcsx2`): ADR 0050's; a missing include,
  which stock PCSX2's trees are built with too and which PCSX2 itself has since
  v2.9.201; ADR 0078's two; and since 0.12 (carried from 2026-12-11) ADR
  0087's, the correction of the maintainer's issue 15185, which had no reply in
  30 days, so that a VU0 micro program starts with the current status flags,
  and ADR 0088's, PCSX2's own correction of their issue 15223 from v2.9.204,
  so that a masked unpack reads its own mask tables: two changes that
  alter a result of a run; since 0.13 (carried from 2026-12-20) ADR 0095's,
  the GS thread's spin before it sleeps for VU1's packet; and since
  2026-12-26, in no release yet, ADR 0105's, the third that alters a result:
  PCSX2's own unpack routines clear the register they take a zero from. A newer
  PCSX2 is not looked into, at the maintainer's word (2026-11-30); on
  2026-12-11 the newest was v2.9.226. The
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
- **Tests:** 1,975 in the development trees on both systems; 2,059 (Windows)
  and 2,058 (Linux) in the trees a release is made from; none skipped, none
  disabled (2026-12-27, with ADR 0106's programs `lookahead` and
  `vufinish`, 92 and 94 tests;
  1,883, 1,965 and 1,964 since ADR 0102's 81 `images-added`, 2026-12-24;
  1,802, 1,884 and 1,883 before them, as 0.15 was made and as many
  since ADR 0097's `vu0clamp`, 2026-12-22; 1,741, 1,822 and 1,821 in those of
  0.13; 1,569, 1,646 and 1,645 in those of 0.12). `unit/wizard` holds ADR
  0100's rules. Since ADR 0082 the trees a release is made from have the
  `modules-swapped` kind, a test for each program; since ADR 0084 `unit/host`
  holds the notice's rule, and since ADR 0102 when and where a game compiles
  beside itself; since ADR 0103 `unit/core` holds which blocks are compiled
  first, and with ADR 0104 `unit/host` the lesser measure.
- **Speed, as 0.14 has it** (0.15 runs the same code and was not timed again),
  on the maintainer's sessions, against stock PCSX2
  v2.9.198 built as its releases are, with its VU thread on, the games
  compiled with counts of play: Jak and Daxter 0.91 times its time, Gran
  Turismo 3 0.97, Agent Under Fire 0.76, Killzone 0.92, every game less than
  stock PCSX2's time; under WSL 2, Jak and Daxter 0.92 (0.13: 0.92, 0.97,
  0.76, 0.93; 0.94). Jak and Daxter's timing draws nothing (the null
  renderer), the other three draw with Vulkan. Ratchet & Clank 2's
  recording 1.06 with 0.12, over two rounds in turns (0.11: 2.86); runs of
  it differ by up to 5% from one to the next, so one pair is not enough. A
  ratio that moves by a hundredth from one release's timing to the next can
  hide a settled 3%: two runtimes are compared in turns
  (`time-turns.ps1`). A new game's first session, as 0.9 has it: Jak and Daxter 35.5 s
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
  (`b542370`), used for 0.5 to 0.15; this file cut.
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
| Touching `runtime/` or `recompiler/` | `docs/execution-model.md`; ADR 0005, ADR 0011; for when a program's time passes, ADR 0106 and what no comparison of two runs shows (`docs/development.md`, "What the host reports after a run") |
| Building, or changing a build tree's settings | `docs/development.md`: "Build", "The runtime itself" |
| Running the tests, or saying what they showed | `docs/development.md`: "Test", "The tests", "When a test fails", "Known differences"; `docs/execution-model.md`, "Comparing two runs" |
| Timing a run, or making a speed claim | `docs/development.md`: "Timing and profiling a run", "Compiled games timed against stock PCSX2", "The runtime itself" (two builds of one source); ADR 0047, ADR 0051, ADR 0075, ADR 0104 |
| Changing what a module and the runtime share, or the generated code's headers | `docs/development.md`, "The compiled code in modules of its own". The module version changes with it (`kGameModuleVersion`) |
| PCSX2's code: a change, a newer version, a defect found | `docs/development.md`, "A newer PCSX2 tried, and the move to it"; `patches/pcsx2/README.md`; ADR 0010, ADR 0050, ADR 0053, ADR 0054 |
| Making a release, or changing what is at the root of PS2Native's folder | `docs/development.md`, "A release", "PS2Native bringing itself up to date"; ADR 0042, ADR 0047, ADR 0049, ADR 0100 |
| Giving the maintainer's game folders new programs | `docs/development.md`, "The maintainer's game folders brought up to date" |
| Running anything long, or opening a window | `docs/development.md`, "Batches on a computer someone is playing on" |
| Working on Linux | `docs/development.md`: "Linux", "Linux inside WSL, from Windows"; ADR 0038, ADR 0041 |
| The wizard, a game's folder, its own compile, the launcher | `docs/development.md`, "The PS2Native folder, a game's folder and the wizard"; `docs/phase4-proposal.md`; ADR 0028, ADR 0032, ADR 0040, ADR 0045, ADR 0048, ADR 0072, ADR 0073, ADR 0074, ADR 0080, ADR 0082, ADR 0100, ADR 0102, ADR 0103, ADR 0104 |
| The menu, the notice, anything drawn over a game | ADR 0012, ADR 0035, ADR 0055, ADR 0060, ADR 0082 |
| A new game, a game's captures, playing one | `docs/development.md`: "A game compiled into the host", "Playing a game, and running a session again"; ADR 0024, ADR 0026, ADR 0057, ADR 0105 |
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
