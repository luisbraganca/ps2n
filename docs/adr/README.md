# The decisions

Every decision the maintainer has made, one record each, in the order they
were made. Each entry below is its record's digest, as sessions wrote it into
`CLAUDE.md` until 2026-11-27
([ADR 0061](0061-maintenance-tools-a-newer-pcsx2-tried-by-one-command-the-releases-scripts-in-the-repository-claude-md-cut.md)),
when the digests were moved here word for word.

- **Read the record itself before changing what it decides.** It has the
  maintainer's words, how they were read, and what the session chose within
  them, "for the maintainer to decide otherwise".
- **A later record may replace part of an earlier one.** The digests say so;
  the earlier record often does not.
- **A new decision** gets a record of its own, the next number, and one entry
  at the end of this list.

## By subject

The numbers are the records' own; each is in the list below.

| Subject | Records |
|---|---|
| What PS2Native is, and on what | 0001 (the platforms), 0002 (the game's code compiled, PCSX2's core the machine), 0003 and 0006 (no recompiler for PS2 code in a game), 0007 (the BIOS's code compiled too), 0028 (Phase 4's design) |
| What counts as correct | 0005 (never further from the console than PCSX2), 0011 (time counted as PCSX2's recompiler counts it), 0013 (a defect of PCSX2's reproduced until it was corrected), 0087 (a defect of PCSX2's corrected in PS2Native after 30 days without a reply), 0108 (what differs from stock PCSX2 in a game's registers listed by kind, once its instruction has been seen; VU0's accumulator after a `VMADDw`) |
| PCSX2: following it, changing it, telling it | 0004 (the pinned version), 0010 (a fix goes upstream through the maintainer), 0050 (PS2Native's first change to PCSX2's code), 0053 and 0054 (the move to v2.9.189), 0056 (`nextBlockCycles` kept alone), 0061 (a newer version tried by one command), 0062 (the move to v2.9.198, and a change to its code that only lets it compile), 0087 (the maintainer's report unanswered for 30 days: its correction carried, the first change to PCSX2's code that alters a result of a run), 0088 (PCSX2's own correction of their report, from a version not followed, carried), 0095 (the GS thread spins before it sleeps for VU1's packet, PS2Native's seventh change to PCSX2's code), 0105 (the unpack routines PCSX2 makes as it starts clear the register they take a zero from, PS2Native's eighth change to PCSX2's code) |
| Branding and the website | 0012, 0014, 0066 (the wizard's windows carry PS2Native's icon), 0098 (tested games and setup) |
| Commits, and sessions at work at once | 0018, 0020, 0021, 0086 |
| AI agents: what they may do, and who answers for their work | 0010 (nothing a session writes is posted to PCSX2), 0020 (no reference to Claude in commit messages), 0086 (the default branch renamed away and back, for GitHub's list of contributors), 0067 (PS2Native's own `AGENTS.md`; no bug is ever blamed on AI) |
| The phases and their steps | Phase 3: 0009, 0015, 0016, 0017, 0018, 0019, 0022, 0023, 0024, 0026, 0027. Phase 4: 0028, 0033, 0036, 0037, 0038, 0041. Phase 5: 0053, 0061, 0062 |
| How a game is shown and played | 0025 (the window's defaults, the patches), 0032 (the wizard goes through PCSX2's settings), 0069 (the settings it fixed made changeable one by one, three speed hacks first), 0035 and 0055 (the notice over the picture, the pace a session kept), 0039 (full screen), 0060 (the menu over the game), 0064 (a second controller), 0068 (the pointer hidden in full screen while it is still), 0082 (what a session met compiled at the menu, at the player's word), 0084 (the notice only where new code slows the game), 0105 (and only where at least 0.1% of a processor's work is new code) |
| The toolchain, a game's folder and its own compile | 0029, 0030, 0031, 0034, 0040, 0044, 0045, 0048, 0057, 0072 (an update compiles again only what it changes), 0073 (a file only where its code changes), 0074 (after a session, only what it met), 0080 (the wizard plays a new game's opening and compiles what it met), 0082 (what a session met compiled at the menu, and loaded into the running game), 0084 (a session still played is not taken as merged: what it meets after a compile at the menu is compiled at its end), 0089 (code run outside an executable compiled once, run wherever it is loaded: built, measured and kept out), 0091 (code a program loads compiled as what was in memory together, a level's functions as its own; what was compiled from single blocks captured again), 0097 (VU0's clamp mode in make.txt and compiled into a folder's code; the IOP's module linked in the order a folder's sessions ran it), 0100 (compiled there and then where the wizard brings it up to date), 0102 (what a game meets for the first time compiled while it is played, into modules put in use beside those in use), 0103 (the blocks its interpreter spends its time in compiled first, all of the code beside them), 0104 (and what a level goes on to meet, by a lesser measure; what is owed stays owed), 0105 (a new game's folder gets formatted memory cards; functions that are too long cut in code that is followed) |
| Speed | 0015, 0019, 0043, 0046, 0047, 0050, 0051, 0052, 0070 (the default mode's FPU clamping, measured and not kept), 0075 (loops a program only waits in let pass, measured first), 0077 (the vector units' interpreter where it lies, Gran Turismo 3's system instructions), 0078 (PCSX2's own work on the CPU thread, with patches to PCSX2 measured first), 0080 (first sessions: faster interpreters, and a new game's opening compiled before it is first played), 0090 (Ratchet & Clank 2 after compilation, blocks crossing functions), 0091 (blockStart's answers kept with the block, a level's code compiled whole, VU0 gone on with where it stopped and its waits let pass), 0093 (a first visit: the interpreter's answer kept at a label too, the transfers to and from VU0 shortened), 0094 (first visits and compiled play in five games, each held to its own starting point: a block a label would hand to the interpreter carried out by the dispatcher itself, a branch ending a block and a step that only takes its time carried out by functions of their own), 0095 (VU1 interpreted in Killzone's first fight: its steps that write x, y and z made a function of their own; the GS thread's spin before it sleeps for VU1's packet, carried as a change to PCSX2's code), 0097 (VU0 and the IOP in compiled play, in five games: VU0's clamp mode compiled into the game's code, the IOP's module linked in the order its sessions ran it), 0102 (new code no longer interpreted until the session ends or its player stops to compile it), 0103 (and compiled in a second or two where it took half a minute, or minutes on a slow computer), 0104 (what a level goes on to meet compiled too; two builds of one source are not one program: the 0.9% was the dispatcher as one build had it), 0106 (loops of any form a program only waits in let pass at an event test, found there by carrying one time round out ahead; the FPU's mode Full, measured first, was not what was slow), 0108 (the I/O processor's waits measured: next to nothing for a look ahead to take), 0109 (games timed as a player's folder has them, with its counts of play; what is counted of a session; a system call's handler run where the call was made) |
| Linux | 0004, 0008, 0038, 0041 |
| Releases | 0042, 0047, 0049, 0052, 0058, 0059, 0063, 0071, 0076, 0079, 0081, 0083, 0085, 0092, 0096, 0099, 0100 (PS2Native finds a newer release and installs it at its user's word; what a release keeps for the earlier ones), 0101, 0107 |
| The games | 0009 (Killzone), 0026 (Agent Under Fire), 0054 (three more made ready), 0056 (Jak and Daxter at a 130% EE cycle rate), 0065 (Jak and Daxter's folders deleted, its two sessions in use kept; Silent Hill 3 deleted, Primal's disc in its place), 0090 (Jak II and Ratchet & Clank 2, gameplay and interpretation), 0105 (33 games of the library never tried: made, run and held to stock PCSX2), 0108 (31 of them taken into play by lists of presses; the two zipped ones after, 33 in all) |
| How the project keeps itself | 0061 (the release's scripts in the repository, `CLAUDE.md` cut to what a session needs), 0065 (the build tree cleaned up), 0108 (the runs as games are played made a script of the repository, and a test that compiles beside a running program) |

## In the order they were made

- [ADR 0001](0001-platform-priorities.md): Windows x64 and Linux x64
  are required; macOS, Android and iOS are optional. Build and test nothing
  for an optional platform unless asked.
- [ADR 0002](0002-static-cpus-on-pcsx2-core.md): the game's code is
  translated ahead of time and runs on PCSX2's core as the machine. A BIOS is
  required.
- [ADR 0003](0003-no-jit-in-generated-games.md): no recompiler for
  PS2 code ships in a generated game. PCSX2's VU and IOP recompilers are
  temporary, labeled stand-ins; its EE recompiler is never one. Unseen code
  is interpreted once, reported, captured and rebuilt.
- [ADR 0004](0004-proof-of-concept-environment.md): PCSX2 `v2.9.170`
  as a submodule (`v2.9.189` since ADR 0054); the `SCPH-70004` BIOS read in place; Linux is built and
  tested by the maintainer on their own machine, so never report Linux as
  working without their run.
- [ADR 0005](0005-never-further-from-the-console-than-pcsx2.md):
  what counts as correct. On no line of a console-recorded test may stock
  PCSX2 be right and PS2Native wrong, and every remaining difference is
  listed with its cause. Instruction semantics follow PCSX2's recompiler,
  and the console where a recording shows the recompiler wrong.
- [ADR 0006](0006-no-jit-rule-covers-ps2-code-only.md): the no-JIT
  rule covers PS2 program code only. PCSX2's VIF unpack recompiler and its
  software renderer's code generator stay.
- [ADR 0007](0007-bios-code-translated-ahead-of-time.md): the
  BIOS's EE code is to be translated ahead of time, on the user's machine
  from their own dump, as a file of its own beside the game. A BIOS image is
  still required at run time. Begun on 2026-11-12 as step G8 (ADR 0017).
- [ADR 0008](0008-linux-run-deferred.md): the first Linux run is
  deferred until the maintainer chooses. Linux is still required.
- [ADR 0009](0009-phase-3-first-game-killzone.md): Phase 3 is
  approved; the first game is Killzone (`SCES-52004`).
- [ADR 0010](0010-pcsx2-fix-goes-upstream-through-the-maintainer.md):
  the fix for PCSX2's VU0 status-flag bug is offered to PCSX2 by the
  maintainer, as an issue with the correction they suggest; PS2Native
  carries it in its patch queue only if that stalls (30 days after the
  issue is opened with no reply from a PCSX2 maintainer). The issue's text
  and the correction are the maintainer's to write, not a session's. The
  two issues, PCSX2's numbers 15185 and 15186, were opened on 2026-11-11.
  15186 was answered within the hour: the defect and its correction were
  confirmed there, and PCSX2 corrected it that night (in `v2.9.173`).
  15185 had no reply on 2026-11-14: from 2026-12-11, look by reading only
  whether it has one, and tell the maintainer. PCSX2's team asked there
  that no LLM-generated issues be sent.
- [ADR 0011](0011-time-is-counted-as-pcsx2s-recompiler-counts-it.md):
  time is counted exactly as PCSX2's EE recompiler counts it. A run on
  PS2Native is the stock run, sync point for sync point; a difference is a
  defect to find, unless it comes from an instruction that deliberately
  follows the console (ADR 0005) and is listed with its cause.
- [ADR 0012](0012-ps2native-branding-not-pcsx2s.md): what PS2Native
  builds carries PS2Native's branding (`assets/branding`) and never PCSX2's
  logo; PS2Native's logo is not put on PCSX2's interface either. PCSX2's
  name stays wherever it is attribution: logs, license texts, copyright
  headers, documentation. A finished game shows nothing of what the core can
  draw over the picture (messages, performance figures, indicators): that is
  switched off by settings, never restyled by patching PCSX2. The host's
  window does all of this (`ps2n-host -window`).
- [ADR 0013](0013-pcsx2s-count-register-carry-mirrored-until-fixed.md):
  a defect of PCSX2's recompiler (reading the count register carries into
  `EntryHi`) is offered upstream the same way, as an issue of its own, and
  reproduced by PS2Native until the pinned PCSX2 has the correction, as
  long as it costs nothing in speed and changes nothing on screen. (Had the
  issue been ignored for 30 days, the correction would have been carried
  locally; it was confirmed instead.) `tests/programs/countcarry.s` shows
  it. PCSX2 corrected it on 2026-11-12, first in `v2.9.173`; PS2Native
  pinned `v2.9.170` until it moved to `v2.9.189` on 2026-11-23 (ADR 0054),
  and reproduces it no more: the program holds both to the 32-bit addition.
- [ADR 0014](0014-the-website-is-served-from-docs.md): the project
  has a website, one page that GitHub Pages serves from `docs/` as it is
  (`docs/.nojekyll`). The documentation stays where it is; the site is
  `docs/index.html`, `docs/404.html` and `docs/site/`. The page says only
  what the logs say, with dates, and shows nothing from a game or a BIOS.
- [ADR 0015](0015-a-speed-step-before-phase-3-ends.md): a speed
  step inside Phase 3 (G6) before the phase ends. The generated code is
  made faster one change at a time, each measured on the level run and
  with the profile; the compiled game stays the stock run. What comes
  after the two changes named is decided by the profile and reported; a
  change of another kind (to how time is counted, to what is compared with
  stock PCSX2) is put to the maintainer first.
- [ADR 0016](0016-vu0-instructions-with-semantics-of-ps2natives-own.md):
  the speed step ended where it stood on 2026-11-12. The next step, G7:
  the VU0 instructions in EE code carried out by semantics of PS2Native's
  own, following PCSX2's recompiler (microVU in macro mode) as ADR 0005
  has it, in place of PCSX2's interpreter functions. What the recompiler
  itself hands to a function of the core (`VCALLMS`, `VCALLMSR`) stays
  that function; when VU0 is brought up to date, and which flags reach the
  registers, stay as the recompiler decides them for the block. Done on
  2026-11-12 (`runtime/include/ps2n/ops_vu0.h`).
- [ADR 0017](0017-bios-ee-code-compiled-as-step-g8.md): the next
  step, G8, inside Phase 3: the BIOS's EE code compiled ahead of time, as
  ADR 0007 has it, beginning with the four pieces that run under fast boot
  (the reset code, the kernel, `EELOAD`, `EENULL`). During development the
  translation is linked into `ps2n-host` from the build tree, made from the
  dump the build is given and never in the repository; a file of its own
  beside a packaged game is Phase 4's. Done on 2026-11-12: four images,
  and the code the game copies into kernel memory compiled with the game
  (`game_outside`).
- [ADR 0018](0018-vu0-instructions-carried-out-by-compiled-code.md):
  step G9: compiled code carries out a VU0 instruction itself, inline, where
  the runtime's record of its block says nothing is done about VU0 first
  (`PS2N_VU0`); elsewhere the runtime as before. Made in a worktree of its
  own (`..\ps2n-vu0`, branch `vu0-direct`) while another session worked on
  G8 in the main tree; the two sessions agree before timing anything, and
  whichever step is committed second is rebased onto the first. Done on
  2026-11-12.
- [ADR 0019](0019-performance-as-the-research-lays-it-out.md):
  step G10, inside Phase 3: performance as the maintainer's research lays
  it out. Gameplay measured first (startup apart from play, nothing drawn
  and the hardware renderer, profiled; `ps2n-host -mark`, `-profile-from`),
  then the expensive paths one change at a time, each measured against
  stock PCSX2 timed in turn, profile-guided and link-time optimization
  evaluated. What would change how time is counted, or what is compared
  with stock PCSX2, goes to the maintainer first. Under way: profile-guided
  optimization (`build.ps1 -Pgo`), loops that have reached a fixed point
  (`PS2N_BLOCK_END_FIXED`), the COP2 transfers made by compiled code
  (`PS2N_COP2_MOVE`, no gain that shows), the COP2 instructions that come
  first in their block (`PS2N_COP2_ASKS`, `PS2N_COP2_CYCLES`), the rest of
  them (`PS2N_VCALLMS`, `CFC2` and `CTC2` as moves; no gain that shows).
  Link-time
  optimization of PS2Native's own code (`build.ps1 -Lto thin`) was
  evaluated: no gain, not used. On 2026-11-13 a third session, given the
  website's two charts ("We need to improve these numbers"), measured them
  again and took on their slowest parts: `lq` and `sq` on the locals
  (`PS2N_LQ`, `PS2N_SQ`) and a block start asking the runtime in one
  argument (`askAbout`, the game's code 6% smaller), both kept and both
  within the noise over the level run; registers kept changed across the
  end of a block, tried and taken out. Then, at the maintainer's word, the
  FPU's registers in SSE registers (`val::Fpr`) and the masks of its
  additions' guard bit from a table (`kGuardMasks`), the self-test holding
  all 511 exponent differences to PCSX2's recompiler: play as long as
  stock PCSX2's, with profile-guided optimization. Ended there by the
  maintainer on 2026-11-13 (ADR 0022).
- [ADR 0020](0020-no-claude-references-in-commit-messages.md):
  no commit message references Claude: no `Co-Authored-By` line naming
  Claude, no `Claude-Session` line. The history was rewritten on
  2026-11-12 to remove them (messages only; files, authors and dates
  unchanged) and force-pushed. Mentions of the file `CLAUDE.md` are fine.
- [ADR 0021](0021-two-sessions-on-step-g10.md): two sessions on
  G10 at once, the maintainer's choice: the second in the main tree, the
  first in its worktree, each with its own changes, saying "go" and "done"
  around every timing. The second's: calls through a register made by
  compiled code (`callSites`, `PS2N_CALL_DYNAMIC`), `ps2n-host -code-size`,
  the way a load or store seldom takes made short (one runtime call, no
  registers put back): play 1.18 to 1.14 times stock PCSX2's time without
  profile-guided optimization; the FPU's settings read once per function
  tried and taken out.
- [ADR 0022](0022-vu-micro-programs-compiled-as-step-g11.md):
  step G11, inside Phase 3: the micro programs the game runs on VU0 and VU1
  compiled ahead of time by PS2Native's own translator, in the place of
  PCSX2's VU recompiler (microVU), the stand-in of ADR 0003, following it
  as ADR 0005 has it; next in ADR 0003's order of work. Begun with a
  measurement, the host watching the core's two VU providers
  (`ps2n-host -vu-report`). With it the maintainer chose: G10 ended; VU1's
  registers held to the stock run at every sync point, as the EE's and
  VU0's are; PS2Native's own VU interpreter before the translator, as the
  reference and what runs code a build has not compiled. Both done on
  2026-11-13: VU1's registers in the sync trace, and the interpreter
  (`runtime/vu_interp.h`, `ps2n-host -vu-ps2n`), which follows microVU's
  analysis (`core/include/ps2n/vu_mvu.h`), its record of programs and
  blocks, its instructions, and its allocation of host registers, where
  that shows in results (the high half of VI registers; which of two NaNs
  an AVX addition or multiplication gives). It refuses what it does not
  follow (`QuirkOf`, and the T and M bits on a branch), none of it in
  Killzone's code. The translator, at the maintainer's word on 2026-11-14
  ("maybe the translator?"), done that day: a block's plan
  (`ps2n/vu_plan.h`, the steps' semantics in `ps2n/vu_ops.h`), compiled
  micro code found by its plan's key (`ps2n-recomp vu`,
  `ps2n/vu_recomp.h`), blocks no build has compiled interpreted and
  captured (`ps2n-host -vu-capture`, `build.ps1 -VuCapture`), PS2Native's
  configurations on PS2Native's VU provider. What the session decided
  within the step is listed there, for the maintainer to decide otherwise.
- [ADR 0023](0023-the-iops-code-compiled-as-step-g12.md):
  step G12, inside Phase 3, at the maintainer's word on 2026-11-14 ("Let's
  work on the I/O processor"): the IOP's code, the BIOS's modules and the
  game's, compiled ahead of time by PS2Native's own translator, in the
  place of PCSX2's IOP recompiler, the last stand-in of ADR 0003,
  following it as ADR 0005 has it. Begun with a measurement
  (`ps2n-host -iop-report`). What the session decided within the step is
  listed there, for the maintainer to decide otherwise: the IOP's place and
  registers held to the stock run at every sync point (on the strength of
  the answer for VU1's in ADR 0022); PS2Native's own IOP provider
  (`runtime/iop_provider.h`), which keeps the record of blocks PCSX2's IOP
  recompiler keeps and interprets them; IOP code compiled block by block,
  each as that recompiler formed it, found by a fingerprint of its
  instructions wherever it is loaded (`ps2n-recomp iop`,
  `ps2n/iop_recomp.h`); blocks no build has compiled interpreted and
  captured (`ps2n-host -iop-capture`, `build.ps1 -IopCapture`); what it
  does not carry out refused by name; PS2Native's configurations on
  PS2Native's IOP provider; and every run that is not played in a window
  started with the console's clock at one fixed time (`ps2n-host -clock`),
  since the first comparison with the IOP in it showed two runs reading
  different times of day. The self-test found a defect of PCSX2's IOP
  recompiler on the way (a jump through a register that goes to address
  0): the provider stops at that form. On 2026-11-14 the maintainer chose
  to tell PCSX2 themselves, in an issue of their own, and asked for a
  draft to go by; the session wrote none, as ADR 0010 has it, and gave
  where the defect is and how it is seen (the ADR's section on it). The
  maintainer opened it the same day: PCSX2's issue 15192.
- [ADR 0024](0024-further-into-the-game-before-phase-3-ends.md):
  the next step, G13, inside Phase 3, at the maintainer's word on
  2026-11-14 ("Ok", to the session's recommendation): further into the
  game before the phase ends. The maintainer plays on in the window,
  beyond what the scripts reach; each session writes down what it had to
  interpret (the game's EE code, the micro code, the IOP's code); a
  session puts that into the captures, makes the build again, checks it
  again and reports what new code each part of the game brought, and what
  went wrong. The step's criterion is the session's proposal, and how far
  is far enough is the maintainer's to say. Begun on 2026-11-14 with a
  first session of the maintainer's (`game.ps1 -Play` with `-Capture`,
  `-VuCapture` and `-IopCapture`; the game log's "How to run it", and
  "G13" for what it brought). The maintainer's answer after it ("1.
  Yes"): a session records what it takes to run it again (its
  controller's input frame by frame, its memory card and its clock at the
  start), and a session is run again without a window and compared. On
  2026-11-15 ("Yes, as a small next step"): it records the patches it was
  played with too, which a run of it again applies.
- [ADR 0025](0025-how-a-game-is-shown-and-its-patches.md): how
  a game is shown by default, at the maintainer's word on 2026-11-14
  ("I want the defaults to be: 1920x1080, Vulkan, Automatically apply
  Widescreen/FPS patches if available"; "let's split into several
  steps"): G14, the window's defaults (PCSX2's Vulkan renderer, a picture
  of 1920 by 1080, the game drawn at three times the console's
  resolution, each changeable); G15, PCSX2's patches available to the
  host and a game's widescreen patch applied by default, where the
  patches come from put to the maintainer first (a new dependency); G16,
  a game's frame-rate patch likewise, its speed measured. The comparisons
  keep the software renderer. Phase 4's wizard starts from these
  defaults. The patches come from the installed PCSX2's archive, read
  where it is (`C:\Program Files\PCSX2\resources\patches.zip`, 2.8.2; the
  maintainer's answer on 2026-11-15, "The installed PCSX2"): the
  repository it is made from declares no license, and where a packaged
  game gets its patches is Phase 4's. A frame-rate patch is the group of
  the game's patch file whose name says FPS (none where several do). At
  the maintainer's word on 2026-11-15 ("Sure apply recommended PCSX2
  patches"), step G17: where a patch applied asks in its note for PCSX2's
  EE overclock (`EECycleRate`), the host applies it (the percentage the
  note names, 130% where it names none; `-ee-cycle-rate` given keeps its
  own), and PS2Native counts time as PCSX2's recompiler counts it with that
  setting; a comparison gives stock PCSX2 the same setting.
- [ADR 0026](0026-a-second-game-and-games-of-several-executables.md):
  step G18, at the maintainer's word on 2026-11-15 ("let me test using
  agent under fire ... Prepare it and do some initial testing"; then
  "Build multi-program support"): a second game, *007 - Agent Under Fire*
  (`SLES-50539`), the maintainer's copy in `C:\ps2\agent-under-fire`, used
  as Killzone's is (read where it is, never copied, everything generated
  in the build tree), prepared for the maintainer to play; and games made
  of several executables. Its boot executable loads three others itself
  (`SifLoadElf`, not the BIOS's loader), over the same addresses, which
  PCSX2 never sees: each is compiled as an image of its own (`ps2n-recomp
  compile --loaded-by`, `build.ps1 -GameMore`), which the runtime puts in
  use when memory holds its code, and what a run interprets in it is
  captured under its CRC. `ACTION.UK` is the English missions'; another
  language's is interpreted. After the maintainer's first session
  (2026-11-16, "Ok let's leave them"): artifacts of PCSX2's renderer that
  stock PCSX2 shows too are left to PCSX2; a setting of PCSX2's own that
  removes them is put to the maintainer when one is found.
- [ADR 0027](0027-phase-3-ends-phase-4-begins-with-a-design-proposal.md):
  Phase 3 ends on 2026-11-16 with its report
  ([docs/phase3-report.md](../phase3-report.md)), and G13 with it.
  Phase 4, the user application, is approved, and begins with a design
  proposal the maintainer decides on before any code is written, first of
  all how a user's computer compiles a game.
- [ADR 0028](0028-phase-4s-design-a-shipped-compiler-and-game-modules.md):
  Phase 4's design, at the maintainer's word on 2026-11-16, every
  recommendation of [docs/phase4-proposal.md](../phase4-proposal.md)
  accepted. A game is compiled on the user's own computer by a `clang` and
  `lld` the wizard brings; its generated code is freestanding (no PCSX2
  header, no standard library, the machine state in PS2Native's own
  structures checked against PCSX2's) and compiled into a module that a
  prebuilt runtime (PS2Native's runtime and PCSX2's core) loads, the BIOS's
  code a module of its own. A packaged game is a folder, the disc and BIOS
  images read in place. New code a player meets is compiled by the game in
  the background, outside its process, for its next start, the wizard's
  recompile first. The wizard is Qt 6. Patches come from an installed
  PCSX2's archive or its release fetched at the user's word, never shipped.
  No profile is trained for the first version (1.1 to 1.2 times stock
  PCSX2's time), speed later. Windows first, the design portable. The
  steps P4.1 to P4.7 in the proposal's order, beginning with what the
  module costs.
- [ADR 0029](0029-a-games-module-reaches-the-runtime-through-its-import-table.md):
  a game's module reaches the runtime through its import table, as an
  ordinary DLL does; no loader of PS2Native's own. The maintainer's rule
  on 2026-11-16 ("If the custom loader makes the game faster, I'd go with
  the custom loader. If not, your recommendation"; "If it doesn't affect
  game speed, only compile speed, I'd also go with your recommendation"),
  applied to a measurement of 2026-11-17: the same generated code reaching
  the core directly, as such a loader would have it, took longer than
  through the import table (Agent Under Fire's second session 1 against
  0.977, its fourth mission 1 against 0.954), why not known yet.
  `build.ps1 -Module imports` measures it.
- [ADR 0030](0030-the-wizards-compiler-is-llvms-own-release.md):
  the `clang` and `lld-link` the wizard ships are LLVM's own release, 22.1.3
  (the version the development builds use), from its Windows x64 archive
  downloaded once into `deps`, of which only what a module needs is kept;
  not Visual Studio's copy. P4.3's criterion is checked on another computer
  of the maintainer's, without Visual Studio, with a folder and one command
  the session prepares. The maintainer's choices on 2026-11-17, both the
  session's recommendations.
- [ADR 0031](0031-microsofts-c-runtime-travels-in-the-folder.md):
  Microsoft's C++ runtime (`msvcp140.dll`, `vcruntime140.dll`,
  `vcruntime140_1.dll`), which the runtime and PCSX2's libraries need,
  travels in the wizard's folder and in every game folder, from Visual
  Studio's redistributable files; nothing is installed for it, and newer
  copies come with PS2Native's updates. The maintainer's choice on
  2026-11-17, the session's recommendation.
- [ADR 0032](0032-the-wizard-goes-through-pcsx2s-settings.md):
  the wizard goes through every setting of PCSX2's that applies to a game,
  at PCSX2's defaults but the window's (ADR 0025: the patches with their
  overclock, Vulkan, 1920 by 1080 at three times the console's
  resolution); those that change how the processors are emulated shown
  but fixed at what PS2Native follows, each changeable once checked
  against PCSX2; the core's on-screen display not offered (ADR 0012);
  PCSX2's own per-game settings pages inside the wizard if they build into
  it unchanged, PS2Native's own otherwise; PCSX2's program settings,
  hotkeys and RetroAchievements left out. The maintainer's words on
  2026-11-17 ("the wizard should go through all the PCSX2 settings"), and
  four recommendations accepted. On 2026-11-18, at the maintainer's word
  ("this setting on the wizard should always be as widescreen (16:9)"), the
  aspect ratio's default is 16:9 for every game, not PCSX2's "Auto
  4:3/3:2" (`ps2n::game::SetDefaults`). Made changeable since, each once
  checked against PCSX2: VU1 on PCSX2's VU thread (ADR 0051); INTC spin
  detection, wait loop detection and EE cycle skipping, then Instant VU1, fast
  memory access and the game fixes PCSX2's core carries out itself, then the
  rounding modes, the VUs' clamping modes and five game fixes of the VUs and
  the FPU, then the other game fixes but the Goemon TLB fix, the mVU flag
  hack and the EE FPU's clamping mode Full (ADR 0069).
- [ADR 0033](0033-the-wizards-step-ends-what-the-folder-needs-for-others-is-a-step-of-its-own.md):
  P4.5 is done: the maintainer's run of 2026-11-18 (Gran Turismo 3, made
  without a command line, three settings changed) counts for its
  criterion. What was left of it is a step of its own, P4.8, the folder for
  others, done before the folder `kit.ps1` makes goes to anyone but the
  maintainer: the licences of everything in it, disc images other than
  `.iso`, PCSX2's patches where PCSX2 is not installed, a fixed setting
  edited by hand refused, a choice of the executables compiled. P4.6 is
  next, beginning with the game's code a session finds outside its
  executables compiled in parts. The maintainer's word: "Agree", to the
  session's recommendation.
- [ADR 0034](0034-a-game-compiles-new-code-with-its-own-toolchain-and-says-so.md):
  how a game compiles new code itself (P4.6), the maintainer's two choices
  on 2026-11-18: every game's folder carries its own copy of the toolchain
  (about 200 MB more per game), so it compiles wherever it is, against the
  session's recommendation (PS2Native's folder's); and it says so with an
  icon in Windows' notification area while it compiles and a notification
  when the next start will have it, nothing when a session met nothing new.
  The rest as the session laid it out: the compile starts when the window
  closes, at low priority, only what changed, the new modules taken at the
  next start.
- [ADR 0035](0035-a-game-says-when-it-runs-new-code-and-when-it-compiles-it.md):
  at the maintainer's word on 2026-11-18, having tried it ("The compilation
  notification was really delayed... It should show right after closing
  the game showing that is compiling, than a different one saying it's
  compiled. Also when the game is running on interpreted code that can be
  compiled, there should show an overlayed notification saying so"): a
  game's own recompile shows one notification as soon as it finds the
  session met new code (it merges only the sessions it has not merged,
  `captures\merged.txt`) and a different one when it is done; and while a
  game in its folder runs interpreted code a compile would compile, a
  notice of PS2Native's own shows over its picture, in a window of
  PS2Native's laid over the game's (`host/window.cpp`, `ShowNotice`), never
  PCSX2's on-screen display, which ADR 0012 keeps off. The session's
  choices, for the maintainer to decide otherwise: when over the last half
  second at least 1% of the EE's, the IOP's or the VUs' work was
  interpreted (any of it since ADR 0055, the BIOS's at boot aside; of the
  EE's, since ADR 0057, what a run records for the next compile; since ADR
  0084, only where the game falls behind the console's pace for a few seconds
  while it runs such code); five seconds; at most once a minute; top left; the
  brand's colours.
- [ADR 0036](0036-the-folder-for-others-how-p4-8-is-done.md):
  P4.8, the folder for others, is next, before P4.7 (the maintainer's
  "Yep", 2026-11-18), its `.chd` the maintainer's Silent Hill 3 ("I do,
  there's a chd file for silent hill 3"). The session's choices, for the
  maintainer to decide otherwise: a disc read through PCSX2's own readers
  by the runtime (`ps2n-host -disc-executables`, `-disc-extract`), what is
  looked for on it PS2Native's (`ps2n/iso9660.h`, free of exceptions), a
  `.cue` standing for the image it names; PCSX2's archive of patches
  fetched at a button from the latest release of PCSX2's patches project
  (the file PCSX2's own builds take), or a file given, kept in the folder's
  `patches\`; a fixed setting in a game's settings file refused by the
  runtime, naming it; every executable ticked, the boot one always; the
  licences written by `kit.ps1`, Qt's from Qt's SBOMs and source, with
  where each source is; and, found making Silent Hill 3 (one segment, data
  with code, its last function a megabyte), a function cut into pieces of
  about 16,384 instructions, which changes no other game's analysis.
- [ADR 0037](0037-p4-8-done-a-game-does-not-play-while-it-compiles.md):
  P4.8 is done: the maintainer's run of 2026-11-18 on their Windows 10
  computer, which has no PCSX2, counts for its criterion ("Everything went
  flawlessly"). And, in their words, "running the game while compilation
  is running in the background shouldn't be allowed". Started while the
  folder's recompile compiles, the launcher waits for it in a window that
  says so (Cancel leaves the game unstarted, the compile going on), then
  plays with what it compiled: the session's choice, which the maintainer
  made theirs on 2026-11-19 ("2. Yes"; with it "4. Ok", P4.7 next). The
  session's choices, for the maintainer to decide otherwise: compiling is
  while `ps2n-remake` holds
  `work\remake.lock`, which it now lets go of as soon as its modules are
  ready, or for 20 s after one is started, before it takes it; the window
  shows after a second and a half.
- [ADR 0038](0038-p4-7-built-and-tested-on-a-linux-inside-the-development-computer-first.md):
  P4.7 is built and tested first on a Linux inside the development
  computer, WSL 2 with Ubuntu 22.04 (PCSX2 makes its own Linux releases on
  it), the packages PCSX2's Linux build needs installed in it by the
  session: the maintainer's "1. Sure." on 2026-11-19. ADR 0004 stands:
  Linux is reported as working only after the maintainer's run on their own
  machine. That machine is a laptop with Linux Mint and, as the maintainer
  thinks, NVIDIA's GTX 1660; P4.7's criterion, the session's proposal, is
  accepted ("3. Yes"): there, a game made with the wizard from its disc
  image plays from its folder at the console's pace, and what a session
  meets for the first time is compiled in the background for its next
  start.
- [ADR 0039](0039-the-notice-over-a-full-screen-game-exclusive-full-screen-disallowed.md):
  the notice over the picture (ADR 0035) reached the screen over a game
  covering it only at a session's start: PCSX2's default lets the graphics
  driver take such a game over (Vulkan's full-screen exclusive), which
  NVIDIA's does once it has run a moment, and from then on nothing Windows
  lays over it shows. At the maintainer's "Fix it" (having watched both),
  exclusive full screen is disallowed by default on Windows
  (`ExclusiveFullscreenControl = 0`, `ps2n::game::SetDefaults` and every
  window run), a game's settings file may allow it again; the game folders
  on this computer got the line in their settings files; and the runtime's
  report says how near the notice's line a run came and how often it was
  shown.
- [ADR 0040](0040-a-game-compiles-in-a-window-of-its-own-and-never-starts-with-anything-left-to-compile.md):
  at the maintainer's word on 2026-11-19 ("Compiling shouldn't be done on
  the background, but yes on a foreground modal/window ... the user is able
  to click 'Later' or close the modal/window (which is the same thing) ...
  next time the game runs, it will first compile pending compilations before
  actually running"; "It shouldn't be possible to run the game without
  compiling pending compilations first"), what a session met is compiled at
  once, at normal priority, in a window of its own, in front (how far it has
  got, Later); Later stops it, what was compiled kept; the game never starts
  with anything left to compile: before it starts, `ps2n-remake
  --before-play` compiles what is left in the same window, and Later there,
  or a compile that fails, leaves the game unstarted. It replaces ADR 0034's
  background compile, ADR 0035's icon and notifications (its notice over the
  picture stays) and ADR 0037's wait. The session's choices are listed there,
  for the maintainer to decide otherwise.
- [ADR 0041](0041-p4-7s-run-inside-wsl-on-the-development-computer.md):
  P4.7's criterion is met by the maintainer's own run inside the Ubuntu
  22.04 of WSL 2 on the development computer, the Linux laptop not being
  theirs to use (their "Yes", 2026-11-19): a game made with the Linux
  wizard from its disc image plays from its folder at the console's pace,
  and what a session meets is compiled for its next start. There the
  renderer is OpenGL (Mesa's D3D12 driver on the RTX 4070 SUPER; Vulkan
  inside WSL is the CPU's), the keyboard plays, and a desktop shortcut
  starts the Linux `PS2Native` through `wslg.exe`. Until a Linux machine of
  its own runs PS2Native, Linux is described everywhere as tested under WSL
  2 (Ubuntu 22.04) on the development computer. The maintainer's run, Jak
  and Daxter made with the Linux wizard and played for five sessions, about
  90% of the console's pace inside WSL, counted ("I guess it's good").
- [ADR 0042](0042-releases-on-github-beginning-with-0-1.md):
  PS2Native is released on GitHub, beginning with 0.1 (tag `v0.1`), at the
  maintainer's word ("Let's create releases on Github"): both folders as
  downloads (`PS2Native-<version>-windows-x64.zip` from `kit.ps1 -Out`,
  `PS2Native-<version>-linux-x64.tar.xz` from `kit.sh --archive`), made from
  the tagged, committed and pushed tree, with their licences and nothing of
  a game, a BIOS or PCSX2's patches; 0.1 a pre-release (five games, two
  Windows computers, Linux under WSL only); the version the file
  `version.txt`, shown by the wizard's title, the runtime's `-help` and the
  licences. GitHub
  CLI (`gh`, installed with winget at the maintainer's choice) creates a
  release as a draft, published at the maintainer's word. The maintainer
  published 0.1 on 2026-11-19.
- [ADR 0043](0043-a-speed-step-compiled-code-against-pcsx2-and-faster-interpreters.md):
  a speed step, at the maintainer's word on 2026-11-20 ("How come our
  compiled games are running slower than PCSX2's ...? We need to check why
  and fix it"; and why first sessions are so much slower than on PCSX2):
  first measured in the configuration users get (a game's folder, its
  modules without a profile) against stock PCSX2 on the maintainer's own
  sessions run again, then the costs the profiles show made smaller one
  change at a time, each kept only if it gains, time counted as before.
  First sessions get faster within today's rules ("Faster interpreters
  (Recommended)"): PS2Native's interpreters, and the BIOS's kernel compiled
  for a new game's first session; a profile of the user's own play given to
  the compiler is put to the maintainer first, with its cost. What was
  measured and changed: [docs/app-log.md](../app-log.md), "The speed
  step".
- [ADR 0044](0044-a-games-folder-learns-from-its-users-own-play.md):
  a game's folder learns from its user's own play, at the maintainer's word
  on 2026-11-20 ("1. Yes.", to the session's recommendation): first the
  order of the game's functions, as its sessions ran them, given to the
  linker when the folder compiles after a session; then a profile sampled
  while the game plays, given to the compiler (the counted profile gave
  7.5%), built and measured before it goes into a folder. Each measured on
  the maintainer's sessions first; what a folder learns stays in it. The
  order was built on 2026-11-21, on Windows and Linux (docs/app-log.md, "The
  order of a folder's functions, built"): about 0.4% on Jak and Daxter,
  where a first link by hand had seemed to give 2.0%. The sampled profile,
  tried the same day, gave 0.2% and goes into no folder (ADR 0045).
- [ADR 0045](0045-a-games-folder-counts-its-profile-on-a-run-again-of-a-session-after-play.md):
  a game's folder takes its profile by counting, not by sampling, at the
  maintainer's word on 2026-11-21 ("1. Yes", to the session's
  recommendation): the sampled profile gave 0.2%, the counted one 7.5% on
  Jak and Daxter. After a session of at least 3 minutes, once per game, the
  folder's compile compiles the modules to count, runs the session's first
  3 minutes again with them without a window, and compiles them again with
  the counts; Later puts it off to the next session's end and never keeps
  the game from starting (unlike new code, ADR 0040). Built and measured on
  a second game (Gran Turismo 3, the session's choice) before it goes into
  a folder. It replaces ADR 0044's second part. Built on 2026-11-21 at
  clang's IR level (the session's choice, listed in the ADR with the others):
  Jak and Daxter 8.0% less time after its folder's own round, Gran Turismo 3
  3.6%.
- [ADR 0046](0046-compiled-games-at-least-as-fast-as-stock-pcsx2-as-users-get-them.md):
  at the maintainer's word on 2026-11-21 ("Speed: match PCSX2", asked what
  to work on next), compiled games are to take no more than stock PCSX2's
  time in the configuration users get, a folder with the profile it counts
  itself: first measured so, each game counted on one session of the
  maintainer's and timed on another; then the costs the profiles show, one
  change at a time, each kept only if it gains, time counted as before. The
  session's expected order: the IOP's block entry and exit, the COP2
  information decided when the code is generated (checked against the
  runtime's record before a block runs it), the VU provider's entry and exit
  of a micro program, accesses to devices, the 128-bit instructions, block
  starts and ends, the IOP's jump to the next block. The same day, from 1.06
  to 1.11 times stock PCSX2's time to 1.04 to 1.08, the goal not reached,
  the maintainer's answers ("1. Yes", "2. Yes", "3. Ok"):
  committed and pushed; the new programs into their game folders; next the
  runtime itself built with a profile of play, measured first, against stock
  PCSX2 built without one. What becomes of a folder's counts after an update
  was put to them on 2026-11-22 (ADR 0048) and answered (ADR 0049).
- [ADR 0047](0047-the-runtime-built-as-pcsx2s-releases-are-and-with-a-profile-of-play.md):
  the maintainer's answers of 2026-11-22 to what that measurement found
  ("1. Yes", "2. Yes", "3. Yes", "4. Yes, write the text, I'll change it",
  "5. Yes", "6. Yes", "7. Ok do it"). Stock PCSX2 is timed built as its own
  releases are, with link-time optimization, which the build here had left
  out, and without a profile (built so it takes 1.5 to 4% less time; against
  it compiled games took 1.07 to 1.11 times its time, not 1.04 to 1.08), and
  the website's chart is corrected. A release's runtime is built with
  link-time optimization and a profile of play (0.99 to 1.00 times that stock
  PCSX2's time), on each system from training runs made there, the profile
  kept in the build tree; the maintainer's game folders get it. The maintainer
  tells PCSX2 of the defect found with it themselves; asked for the text, the
  session wrote none (ADR 0010) and gave where it is and how it is seen; the
  maintainer opened it the same day, PCSX2's issue 15223. A
  folder counts its profile after 3 minutes of the game's own time (9,000
  frames at 50 frames a second, 10,800 at 60: it changes ADR 0045's number).
  0.2 is next, with a way to bring the game folders of an earlier version up
  to date. The session's choices, for the maintainer to decide otherwise: the
  tree the folder is made from is built so, the development tree as before;
  stock PCSX2 is timed on a runtime of a tree of its own.
- [ADR 0048](0048-a-games-folder-of-an-earlier-version-is-brought-up-to-date-by-the-wizard.md):
  how a game's folder made with an earlier PS2Native is brought up to date
  (the maintainer's "7. Ok do it", ADR 0047; the rest the session's choices,
  for the maintainer to decide otherwise). The wizard does it, at the user's
  word: "Games made earlier..." in its first step lists the games of its own
  `games` folder and of any folder the user adds, with how each one's programs
  stand to this PS2Native's, and gives those ticked this version's runtime,
  launcher and toolchain, nothing else of the folder touched. The game then
  compiles itself again before it next starts, by its own recompile, whose
  window says why. `programs.txt` in a folder says which PS2Native's its
  programs are (0.1's folders do not say, and are earlier ones; a later
  version's folder is left as it is); nothing is changed while the game runs
  or compiles. The version is 0.2 from this work on. Put to the maintainer
  with a measurement (ADR 0046's point 6), and answered "3. Yes" (ADR 0049):
  a folder brought up to date with another toolchain counts its profile once
  more after a session.
- [ADR 0049](0049-0-2-is-released-a-folder-brought-up-to-date-counts-once-more-linuxs-speed-after-it.md):
  the maintainer's answers of 2026-11-22 to what was built for 0.2 ("1. Yes",
  "2. Yes, prepare the release", "3. Yes", "4. Do all seven", "5. After").
  Committed and pushed. 0.2 is released from that commit as ADR 0042 has a
  release made: both downloads from the committed and pushed tree, the runtime
  built with link-time optimization and the profile of play, the release a
  draft on GitHub with its notes, which the maintainer reads and publishes
  (asked again once it was made, "1. Yes, publish", "2. Yes do it": the
  session published it the same day, and the website's downloads moved to
  0.2). A
  folder brought up to date with another toolchain counts its profile once
  more after a session. The session brings the maintainer's own game folders
  up to date, the six on Windows and the one inside WSL. Why a compiled game
  takes more than stock PCSX2's time on Linux (Jak and Daxter 1.05 under WSL
  2) is looked for after 0.2 is out. The session's choices, for the maintainer
  to decide otherwise: 0.2 is a pre-release, as 0.1 is; the profile of play is
  the one made on 2026-11-22, the runtime's source unchanged since; the
  maintainer's folders get the release's own programs, the session has each
  compile its game and runs the start of a session again, and what each counts
  waits for a session of the maintainer's; the website's downloads stay 0.1's
  until 0.2 is published.
- [ADR 0050](0050-pcsx2s-vu-thread-not-woken-where-it-is-not-in-use-ps2natives-first-change-to-pcsx2s-code.md):
  the maintainer's answers of 2026-11-22 to what looking for Linux's speed
  found ("1. Yes", "2. Yes, write an issue as a guide I'll write it myself.",
  "3. Yes", "Stop."). PS2Native's builds leave out PCSX2's wakes of its VU
  thread where that thread is not in use (at every STROW and STCOL command of
  VIF1; PS2Native has the thread fixed off): the first change PS2Native
  carries to PCSX2's code, a patch in this repository applied to a copy of
  PCSX2's source when the runtime is built, the submodule never edited, stock
  PCSX2 timed as released, without it; carried at once, since it changes no
  result of a run. The maintainer tells PCSX2 themselves; asked for an issue
  written as a guide, the session wrote none (ADR 0010) and gave where it is,
  how it is seen and what limits it. Committed and pushed. The last 3% of the
  compiled game's distance to stock PCSX2 on Linux is left for now. How the
  change is carried is the session's choice, listed there (it changes ADR
  0002's "the machine is unmodified PCSX2", as ADR 0010 said a first patch
  would): `patches/pcsx2`, applied by git to copies of the files a patch
  changes when a tree is configured, PCSX2's targets compiling the copies;
  compiled sources only, not headers; every tree but the one stock PCSX2 is
  timed on, so the tests' "stock" configurations run PCSX2 with it; a
  runtime's `-help` and a release's `licences` say so; dropped by deleting the
  patch. Built and measured the same day: Jak and Daxter 9.2% less time on
  Windows and 27.5% less under WSL 2, every test passing. Found writing it
  down, measured, and put to the maintainer: PCSX2 switches its VU thread on
  by default on a computer with three cores or more, and every run of
  `ps2n-host` has had it off, stock PCSX2's among them; with it on
  (`ps2n-host -pcsx2-vu-thread`) stock PCSX2 takes 40% less time on Jak and
  Daxter's session, 24%, 12% and 2% less on the other three games', and the
  compiled games are at 1.02 to 1.50 times its time, where 0.90 to 1.00
  against stock PCSX2 with VU1 on the CPU thread.
- [ADR 0051](0051-the-comparison-with-stock-pcsx2-said-as-it-is-vu1-on-a-thread-of-its-own-next.md):
  the maintainer's answers of 2026-11-22 to what ADR 0050 measured ("1. Yes",
  "2. Yes", "3. Yes", "4. Yes", "5. Wait for that step", "6. Leave it as it
  is"). ADR 0050's change is committed and pushed. The public comparison is
  corrected: the website, the README and 0.2's notes on GitHub (edited by the
  session at that word, two passages marked as corrections, nothing else of
  the release touched) say that both sides ran with VU1 on the main processor
  thread, and give what stock PCSX2 takes with its VU thread on; from now on
  a speed claim against stock PCSX2 says which of the two it is against. The
  next speed step is VU1 carried out on a thread of its own, as PCSX2 does by
  default, measured against stock PCSX2 with its VU thread on. The
  maintainer's seven game folders get the runtime with ADR 0050's change. No
  release with that change alone: the next comes with the VU thread step.
  ADR 0050's record of its first answer stays as it is. The step as the
  session proposes to take it, for the maintainer to decide otherwise:
  PS2Native's VU provider on PCSX2's own VU thread, with PCSX2's machinery
  for it, following PCSX2's VU recompiler as it behaves with the thread on;
  on by default as in PCSX2 (three cores or more, off where PCSX2's game
  database says so), the user's to switch on PCSX2's own settings page; every
  comparison that holds VU1's registers to a stock run keeps VU1 on the main
  thread; a run with the thread on is held to the maintainer's sessions being
  their sessions at every fingerprint wherever stock PCSX2's with its VU
  thread on are; its criterion, no more than stock PCSX2's time with its VU
  thread on, every test passing as before; measured on one game first and
  put to the maintainer before it goes into a folder or a release. Built and
  measured the same day (the ADR's "The step, built"; docs/app-log.md, "VU1
  on a thread of its own"), and put to the maintainer, in no folder of theirs
  and no release: the provider on PCSX2's VU thread where that thread is on,
  held to PCSX2's VU recompiler by a sixth mode of the self-test and nine
  tests more. The session's choices within it, for the maintainer to decide
  otherwise: a game played has the thread as PCSX2 would give it, the user's
  to switch on PCSX2's own page in the wizard; every run without a window
  has VU1 on the main thread, whatever a game's settings file says; a session
  written down says when it was played with the thread; the runtime's
  profile of play is trained with the thread on; and the thread's setting is
  decided once for a run, when the game's disc is read, PCSX2's game database
  heard then (ADR 0050's change holds only if the thread is never switched
  on while a game runs; the note at its top says what is true now). Found
  with it: Agent Under Fire's run with the thread on does not repeat (on
  stock PCSX2 as compiled), so a session of such a game played with the
  thread cannot be run again as itself; and two of Linux's tests had never
  run there, skipped for want of a capture and counted as passing, which
  `scripts/linux/vu-selftest.sh` and `iop-selftest.sh` put right.
- [ADR 0052](0052-vu1-on-its-own-thread-committed-the-maintainers-folders-get-it-and-0-3-is-prepared-with-it.md):
  the maintainer's answers of 2026-11-22 to what ADR 0051's step measured
  ("1. Yes", "2. Yes", "3. Yes", "Do whatever needs doing from your side
  (from your "Not done" category)"). The step is committed and pushed. The
  maintainer's seven game folders get the release's programs, made from
  0.3's tree, each compiling its game again. 0.3 is prepared with it as ADR
  0042 and ADR 0049 have a release made (the profile of play made again on
  each system from the tree released, both downloads tried, a draft on
  GitHub the maintainer publishes); the session had recommended doing it
  after the maintainer had played with the step, and their "Yes" with "Do
  whatever needs doing" is read as now, the draft leaving them free to play
  first. What the session had not done is done: the Linux runtime's profile
  of play made again with the thread, and a game in a window on Linux with
  the thread, inside WSL, its window on the maintainer's screen meanwhile.
  The session's choices, for the maintainer to decide otherwise: the Windows
  profile made again too (the runtime's source changed after the one
  measured with); the release's runtime timed again before the notes quote
  a number; 0.3 a pre-release, its notes saying which stock PCSX2 each speed
  claim is against. The version is 0.3 from this commit. All of it done the
  same day (the ADR's "Done the same day"), and 0.3 published at the
  maintainer's word ("1. Publish"), the website's downloads and the README
  moved to it ("2. Yes").
- [ADR 0053](0053-ps2native-tried-on-pcsx2s-newest-version-2-9-189.md):
  Phase 5, Maintenance, begins at the maintainer's "Do 2" (2026-11-22), with
  PS2Native tried on PCSX2's newest version, v2.9.189: built and tested on it,
  and the maintainer's sessions run again on it; whether the submodule moves
  is the maintainer's to decide after the results. The session's choices, for
  the maintainer to decide otherwise: the work in a git worktree beside the
  repository and on a branch of its own (`..\ps2n-pcsx2-189`,
  `pcsx2-2.9.189`), where the submodule is moved, nothing committed or pushed;
  PCSX2's newer Windows dependency package (DirectX-Headers 1.620.2) in that
  worktree only; what PCSX2 changed of what PS2Native follows followed there
  (the count register's 32-bit addition, v2.9.173; `nextBlockCycles` 32 bits
  again, v2.9.174; the IOP recompiler's JR and JALR keeping their target,
  v2.9.183); no timing. Results the same night: every test passes as on
  v2.9.170 on both systems, and every session run again is the session at
  every fingerprint, the compiled games' EE cycles the same to the cycle.
  PS2Native moved to it (ADR 0054).
- [ADR 0054](0054-ps2native-moves-to-pcsx2-2-9-189-and-the-maintainers-three-new-games-are-made-ready.md):
  the maintainer's answers of 2026-11-23 to what ADR 0053 found ("1. Yes",
  "2. Yes", "3. I will, after. Make sure they're all ready"). PS2Native moves
  to PCSX2 v2.9.189: the submodule, ADR 0053's ten changes, PCSX2's Windows
  dependency package of 2026-11-21 in `deps` (the earlier one kept beside it),
  the places that name the version PS2Native follows; on Windows and inside
  WSL; committed and pushed. The maintainer's three games PS2Native has never
  run (Resident Evil – Code: Veronica X, Secret Agent Clank, SSX Tricky) are
  made ready for them to try: each with the wizard, every default, into their
  own PS2Native folder made again from the committed tree, and checked on a
  copy, their folders left as the wizard made them. The session's choices,
  for the maintainer to decide otherwise: no release for the move alone (the
  next makes the profile of play again and is timed); their seven existing
  game folders keep their programs (not asked); ADR 0053's worktree and
  branch removed once the main tree has everything of them.
- [ADR 0055](0055-a-session-writes-down-the-pace-it-kept-and-the-notice-shows-for-any-new-code.md):
  the maintainer's answers of 2026-11-23 ("Yes record. Yes the notice should
  show for any new code."), after a session of Jak and Daxter that lagged
  ("laggy as hell, specially during boss fight") with no notice shown: its run
  again showed the emulation never behind (its slowest 30 seconds 0.29 of the
  console's time), its code met for the first time at most 0.37% of the EE's
  cycles in a half second, under ADR 0035's 1%. A session in the window writes
  down the pace it kept in `pace.txt` beside its `input.txt`, every 300 frames:
  the frames a second, the longest frame on the CPU thread and the longest
  PCSX2 showed, what the game itself drew a second (at the console's pace, so
  a run without a window says it too: `ps2n-host -pace <file>`, `game.ps1
  -Pace`), and how much of each processor's work was interpreted; the report
  says the worst. The notice shows for any code met for the first time, the
  BIOS's instructions at boot aside, still at most once a minute (of the
  EE's, since ADR 0057, what a run records for the next compile; since ADR
  0084, only where the game falls behind the console's pace while it runs such
  code). The
  maintainer then wrote that the boss fight lagged on compiled code too ("So
  maybe that was the reason"), read as the game itself drawing fewer pictures
  there, which a session run again with `-pace` can show.
- [ADR 0056](0056-jak-and-daxter-at-a-130-ee-cycle-rate-its-interpreted-code-looked-for-next-nextblockcycles-kept-alone.md):
  the maintainer's answers of 2026-11-23 to what ADR 0055's work found ("1. Ok
  2. Yes 3. Agree 4. Commit and push."):
  - **Jak and Daxter at a 130% EE cycle rate.** Their folder (on Windows) plays
    the game so (`EECycleRate = 1` in its game's settings file), brought up to
    date so that its next session writes its pace down. The boss fight, where
    the game drew about 30 pictures a second, is to be played again.
  - **Why part of the code Jak and Daxter loads from its data stays
    interpreted after its folder compiles it is the next step.** The notice
    for any new code stays meanwhile, about once a minute in that game.
  - **PS2Native keeps `nextBlockCycles` alone.** PCSX2 v2.9.189's 64-bit read
    there (under VUSyncHack or FullVU0SyncHack) depends on where the system put
    its memory. It is listed in the execution model's "What is not reproduced",
    and telling PCSX2 is the maintainer's.
  - **Committed and pushed.**
  - **Not answered:** their other earlier folders keep their programs until
    the next step is done.
- [ADR 0057](0057-code-run-outside-an-executable-every-version-compiled-picked-by-what-memory-holds.md):
  the maintainer's "Yes implement the recommendation" (2026-11-23), after the
  next step of ADR 0056 found why part of Jak and Daxter's loaded code stays
  interpreted. A folder's compile kept one version of the code a game ran
  outside its executable at each address, the first captured, and Jak and
  Daxter loads other code into memory it ran code from before (83,085 such
  addresses in the maintainer's folder).
  - **Captured.** A block run outside the executable, the BIOS's files and the
    executables a program loads itself, where no compiled code ran it, is
    captured as the interpreter carried it out (`[[block]]`), every version
    of it.
  - **Compiled.** The first image of code run outside the executable is what
    it was (`<id>_outside`, every `[[code]]` piece of earlier captures, and
    the blocks that agree with it). Blocks that disagree go into further
    images (`<id>_outside_2` and on), each into the first it agrees with,
    which the first lists (`ImageInfo::layers`; module version 6).
  - **Run.** The runtime puts them all in use and runs a block with whichever
    holds what memory holds (`blockStart`, `Block::owner`).
  - **Tests.** `tests/programs/overlay.s` and its capture test it, and every
    rebuilt test program must interpret nothing outside its executable either.
  - **Measured on Jak and Daxter first,** with Gran Turismo 3 checked to come
    out unchanged, before a folder or a release.
    - Jak and Daxter's session, run again with what it met compiled,
      recorded nothing new.
    - Gran Turismo 3's C++ differs only by the empty table of further images.
  - **Found with it:**
    - a block is captured over the span the runtime compares (past a block
      PCSX2 cut short), its end a boundary in its image;
    - where a BIOS image's code is not memory's, the game's images are tried
      (Gran Turismo 3's patched program loader);
    - the notice counts what a run records for the next compile
      (`ee::Stats::new_code`), not every instruction interpreted.
- [ADR 0058](0058-every-version-compiled-committed-the-maintainers-folders-brought-up-to-date-0-4-after-their-play.md):
  the maintainer's answers of 2026-11-23 to what ADR 0057's work measured
  ("1. Yes", "2. Yes", "3. Yes"):
  - **Committed and pushed.**
  - **Their game folders brought up to date:** every folder in their
    PS2Native folder's `games`, and the one inside WSL, compiling its game
    again. Their PS2Native folders are made again from the committed tree
    first, each game's own settings kept.
  - **0.4 prepared after their play:** once they have played a session or two
    with the updated folders, as 0.3 was made.
- [ADR 0059](0059-0-4-is-released.md): the maintainer's words of
  2026-11-25, "I did some play tests, everything looks smooth. Let's release
  0.4."
  - **Made as 0.3 was:** the version 0.4, committed and pushed. The runtime's
    profile of play is made again on each system from that tree, the training
    folders brought up to date first (module version 6).
  - **The downloads:** both made from that tree and tried, a folder of 0.3's
    download brought up to date among the tries.
  - **The draft:** the release's runtime timed again before the notes quote a
    number, then a draft pre-release on GitHub for the maintainer to publish.
  - **The session's choices:** their game folders keep `2cc8125`'s programs
    unless they say otherwise; the website and the README move to 0.4 once it
    is published.
  - **The maintainer's answers to the draft** ("1. Yes, publish yourself", "2.
    Yes do that", "3. Yes please"): published by the session (the tag `v0.4`
    on `a243df4`); the website and the README moved to 0.4; their game folders
    (`build\kit\games` on Windows, `build/PS2Native/games` inside WSL) given
    0.4's programs.
- [ADR 0060](0060-a-menu-over-the-game-opened-with-esc-quit-controls-and-the-graphics-card.md):
  the maintainer's words of 2026-11-25, "I want to add an overlay that opens
  when pressing Esc, allowing the user to Quit (loose progress warning), Edit
  keybinds and controllers and which GPU is in use (if needed and it if makes
  it easier, ask for a game restart, I don't mind). I think those are the only
  acceptable changeable settings post-compilation.", "Use a fancy sound when
  it opens, when it closes and when clicking/hovering the menu items." and "Use
  PS2 style sounds".
  - **The menu** (`host/menu.cpp`): Esc opens it over a game played in its
    window, the game held between two frames meanwhile (a session with the
    menu in it runs again as itself); Resume, Controls, Graphics card, Quit
    (asking first). Drawn in the picture with the ImGui of PCSX2's renderer by
    PS2Native's own code, never PCSX2's own menus.
  - **Controls:** the controller in port 1, each input's key and controller
    input set by pressing it, a connected controller chosen to play, the
    defaults back; kept in the game's data (`inputprofiles\controls.ini`).
  - **Graphics card:** the cards PCSX2 lists for the game's renderer, a choice
    taken at once (PCSX2 makes its renderer again on it) and kept in the
    game's settings file; no restart.
  - **Sounds** (`host/menu_sound.cpp`): in the manner of the PlayStation 2's
    own menus, made by PS2Native's own code (nothing of Sony's), played
    through SDL beside the game's sound at its volume, none where it is muted.
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answers** ("1. Yes", "2. Yes", "3. No"): committed and
    pushed; their game folders given these programs; only Esc opens the menu,
    never a controller.
  - **2026-11-26, "To finish this feature":** Reboot on the menu, asking first
    (PCSX2's reset, marked in the session written down so that it runs again
    as itself), and the window's close button and Alt+F4 asking Quit's
    question first (pressed again there, Quit chosen; with the game held up,
    closed at once); neither Quit nor Reboot while PCSX2 counts the memory
    card busy (300 frames after a write). At their answers ("1. Yes", "2.
    Yes"): committed and pushed; their game folders given these programs.
- [ADR 0061](0061-maintenance-tools-a-newer-pcsx2-tried-by-one-command-the-releases-scripts-in-the-repository-claude-md-cut.md):
  asked "What should we work on next?" on 2026-11-27 and given four options,
  the maintainer chose "Maintenance tools"; asked how far the trial of PCSX2
  v2.9.198 should go, "Follow them in a branch".
  - **A newer PCSX2 is tried by one command** (`scripts\windows\try-pcsx2.ps1`,
    `scripts/linux/try-pcsx2.sh`), in a worktree and branch of its own, with a
    report. It moves nothing: the move stays the maintainer's to decide.
    `scripts/pcsx2-watch.txt` lists PCSX2's files PS2Native follows or
    compiles.
  - **A release, an update of the maintainer's game folders and a timing
    against stock PCSX2** are scripts in the repository (`release.ps1`,
    `update-games.ps1`, `time-games.ps1`, with `common.ps1`, `hidden.ps1` and
    `wsl.ps1`; `release.sh`, `update-games.sh`, `common.sh`, `sync.sh`),
    described in `docs/development.md`. What is this computer's or a game's
    comes from parameters and from lists in the build tree.
  - **`CLAUDE.md` is cut to what a session needs,** by moving, not deleting:
    its history to `docs/history.md`, these digests to this index, its build
    and test instructions to `docs/development.md`. The rules that bind every
    session stay in it, 40 of them, with one new one that is the maintainer's
    to strike: `build\` is never deleted or cleaned whole.
  - **v2.9.198 is tried** in its worktree, PS2Native following PCSX2's changes
    there, nothing changed in `main`; the results go to the maintainer.
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answers** ("1. Yes", "2. Yes", "3. Yes", "4. Yes"):
    committed and pushed; the rule on `build\` kept; PS2Native moves to
    v2.9.198, carrying the patch for the missing include; the worktree of
    Phase 3 removed.
- [ADR 0062](0062-ps2native-moves-to-pcsx2-2-9-198-carrying-a-missing-include.md):
  the maintainer's "3. Yes" (2026-11-27) to moving to PCSX2 v2.9.198, which
  ADR 0061's trial had found every test passing on and the sessions running
  again as themselves.
  - **The submodule at v2.9.198,** on Windows and inside WSL, and the
    worktree's changes in `main`: PS2Native's description of the FPU's one
    control register, the module version 7, `RSQRT`'s flags, the self-test
    held to both of PCSX2's implementations where they now agree, the lists
    of known differences.
  - **PS2Native's second change to PCSX2's code,** a missing include, without
    which PCSX2's source does not compile on Linux here. Changing nothing a
    run does, and saying so, it is applied to stock PCSX2's trees too.
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answers** ("1. Yes", "2. Yes"): committed and pushed;
    their game folders given these programs.
- [ADR 0063](0063-0-5-is-released.md): the maintainer's words of 2026-11-27,
  "Handle release 0.5".
  - **Made as 0.4 was,** by the scripts of ADR 0061 for the first time: the
    version 0.5, committed and pushed; the runtime's profile of play made
    again on each system from that tree (the last was made at v2.9.189), the
    training folders brought up to date first (module version 7).
  - **The downloads:** both made from that tree and tried, a folder of 0.4's
    download brought up to date among the tries.
  - **The draft:** the release's runtime timed against stock PCSX2 v2.9.198
    before the notes quote a number, then a draft pre-release on GitHub.
  - **The session's choices:** "Handle" read as far as the draft, publishing,
    the website and their game folders put to them then; their game folders
    keep `d50ef76`'s programs unless they say otherwise; the website and the
    README move to 0.5 once it is published.
  - **The maintainer's answers to the draft** ("1. Yes", "2. Yes", "3. Yes",
    "4. No"): published by the session (the tag `v0.5` on `bbe4e56`); the
    website and the README moved to 0.5; their game folders (`build\kit\games`
    on Windows, `build/PS2Native/games` inside WSL) given 0.5's programs; Jak
    and Daxter's compiled run on Windows, about 3% more than 0.4's, not looked
    into further.
- [ADR 0064](0064-a-second-controller-for-a-second-player.md): the
  maintainer's words of 2026-11-28, "Can you add 2 controllers support? I
  think currently we only support 1 controller but I could be wrong".
  - **A second player, in port 2:** a controller put into port 2 while the
    game runs, as PCSX2 puts one in, once a second player has something to
    play with (a second controller, or keys of their own); there until the
    game ends. A game played by one player is as before, port 2 empty.
  - **Controllers given out in the order they connect:** the first to player
    1, beside the keys, as before; the second to player 2.
  - **The menu's Controls page has both players,** each with its keys and
    controller; an input, and a controller, play for one player at a time;
    both kept with the controls in the game's folder.
  - **A session keeps the second controller too** (`connect 2`, `pad2`
    lines): a session played by two runs again as itself; one written down
    before had port 2 empty and runs again so.
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answers** ("1. Yes", "2. Yes"): committed and pushed
    (`1993dc8`); their game folders given these programs.
- [ADR 0065](0065-the-projects-files-cleaned-up-jak-and-daxters-folders-and-silent-hill-3-deleted.md):
  the maintainer's words of 2026-11-28, "Can you do some clean-up? Games, old
  tests that aren't used anymore...", "I finished Jak and Daxter 100% so,
  unless you still use my recordings for tests, you can delete it", and of
  Silent Hill 3, "if it's not useful for tests, feel free to delete it".
  - **Deleted:** what nothing reads any more, folder by folder, on Windows and
    inside WSL: trials' build trees, old game runs' files, measurement folders
    no list names, releases 0.2 to 0.4 and a rehearsal. Free space on C: went
    from 258.2 GB to 470.1 GB, WSL's disk file compacted among it.
  - **Jak and Daxter:** two of its sessions are still used, for its timing and
    the profile's training. They were copied to `build\measure\sessions\jak`
    and the lists changed; then its folders were deleted on both systems. The
    disc image stays.
  - **Silent Hill 3:** used only as the one `.chd` among their discs, for a
    release's check that its runtime reads one and for one training run.
    Deleted whole, its disc image among it. Primal's `.chd` takes over the
    check, and the profile is trained on six runs until Primal's boot may be
    added.
  - **Kept:** the trees, captures, profiles and measurement folders in use;
    their other game folders; the copies of their memory cards; 0.5's files and
    0.1's folder; their discs and the old project, outside the build tree.
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answer** ("1. Yes"): this record committed and pushed.
  - **Primal's boot** took Silent Hill 3's place among the training runs at
    their later "Yes do it", once Primal played: seven runs on each system
    again. Its folders were made from the disc by the wizard of a folder made
    from `0eb94a6`; the measurement folders' own wizards are 0.2's.
- [ADR 0066](0066-the-wizards-windows-carry-ps2natives-icon.md): the
  maintainer's words of 2026-11-28, "why isnt our ps2n icon being used buy the
  wizard?", and "2. Yes" to fixing it.
  - **Why:** Qt gives a window an executable's icon by itself only when the
    icon is named `IDI_ICON1`; PS2Native's is resource 1. The game's window and
    ps2n-remake's took it themselves, the wizard's never had. On Linux the
    wizard had no icon at all.
  - **The wizard makes PS2Native's icon the application's** at its start, taken
    as ps2n-remake takes it: on Windows resource 1, elsewhere the Qt resource,
    now compiled into the wizard too. Every window of it carries the icon.
  - **Checked:** built on both systems; on the hidden desktop the new wizard's
    window has PS2Native's emblem at 32 and 16 pixels, and 0.5's has
    Windows' default.
  - **The maintainer's answers** ("1. Yes", "2. Agree"): committed and pushed;
    their folders get it with the next release.
- [ADR 0067](0067-an-agents-md-of-ps2natives-own-no-bug-is-ever-blamed-on-ai.md):
  the maintainer's words of 2026-11-28: an `AGENTS.md` "sarcastical and a bit
  of an indirect attack/joke against the PCSX2's", and "The only strict rule
  is that, bugs or any issues that come up can never be blamed by AI since AI
  can never take responsibility for human's decisions", which they corrected
  to "can never be blamed to AI".
  - **The file** follows PCSX2's `AGENTS.md` heading by heading and answers
    each, without naming it. It asks, as asked, how developers can still
    refuse AI's help in 2026, and whether that is why so many are losing their
    jobs.
  - **The one strict rule:** no bug or other problem is ever blamed on AI;
    whoever asked for a change, accepted it and shipped it owns it. An agent
    still says plainly what it did wrong. The rule is in `CLAUDE.md` too.
  - **Nothing changes on PCSX2's side.** The file sends agents to `CLAUDE.md`,
    and keeps ADR 0010's boundary on PCSX2's GitHub in so many words.
  - **The maintainer's answers** ("1. Yes", "2. Yes"): the session's two
    additions kept; committed and pushed.
- [ADR 0068](0068-the-pointer-hides-over-a-game-in-full-screen-while-it-is-still.md):
  the maintainer's words of 2026-11-28, "Can you hide the mouse when on
  full-screen? I'm not sure what's the best policy to avoid messing with
  Mouse1 or mouse swipes if it's used as keybinds. Maybe hide it when clicking
  the game view? And show it if the mouse moves?"
  - **The mouse is no game's control in PS2Native:** the window passes it to
    the menu over the game alone. Hiding the pointer takes nothing from a game.
  - **The rule, in full screen:** the pointer hides once it has been still for
    two seconds, and at once at a click on the picture; any move shows it. In a
    window it never hides, nor while the menu is open.
  - **Both systems follow one rule** (`host/pointer_hiding.h`), with a unit
    test of its own; a check can ask the window whether the pointer is hidden.
  - **Checked:** the unit test on both systems; on the hidden desktop, 22
    answers of the window, every one as expected; the session written down runs
    again as itself; every test of the development tree, 556, passes.
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answers** ("1. Ok, we might need to change the rule in
    the future...", "2. Yes", "3. Sure"): the rule kept, to be looked at again
    if the mouse ever becomes a game's control (PCSX2 binds its buttons and
    wheel, and its moves where "Enable Mouse Mapping" is ticked); committed and
    pushed (`0eb94a6`); their game folders given these programs, each checked.
- [ADR 0069](0069-pcsx2s-settings-ps2native-fixed-followed-one-by-one-three-speed-hacks-first.md):
  the maintainer's words of 2026-11-28, "From what I remember, some of the
  hacks/settings (from PCSX2) aren't yet all supported by ps2n. Let's work on
  them, maybe start with the most simple one(s)?"
  - **Read as** the settings the wizard holds fixed (ADR 0032, decision 2),
    each made changeable once followed and checked against PCSX2; first those
    PS2Native already carried out as PCSX2's recompilers do, where only the
    check was missing.
  - **Three speed hacks:** INTC spin detection, wait loop detection and EE
    cycle skipping. The wizard lets them be changed, and the runtime plays a
    game whose settings set them.
  - **Checked:** every test program compared with stock PCSX2 at every sync
    point at each of their other values, both runs alike (`same-as-stock-no-waitloop`,
    `-no-intcspin`, `-eeskip1` to `-eeskip3`), and 3,000 frames of a session of
    Killzone; each setting changes the runs it is checked on. A new program,
    `intcspin`, spins on INTC_STAT, listed as differing under PCSX2's own
    interpreter, whose event test at every branch keeps the setting from
    acting.
  - **A test runs both sides at any setting of PCSX2's:** `ps2n-host
    -pcsx2-setting <section>/<key>=<value>` (`game.ps1 -Pcsx2Setting`).
  - **The settings still fixed,** by what each would take, are listed in the
    ADR: PCSX2's database sets several for many games (the EE FPU's "Full"
    clamping, with which nothing compiled runs, for 158).
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answers** ("1. Yes", "2. Nah", "3  ok agreed"):
    committed and pushed (`ccedf6e`); their game folders keep their programs
    until a later step or the next release; next, the settings probably
    followed already (Instant VU1 off, the game fixes in PCSX2's core, fast
    memory access).
  - **The second step,** at their "3  ok agreed": Instant VU1, fast memory
    access, and the nine game fixes PCSX2's core carries out itself (its
    timing, DMA, GIF, VIF and picture), found followed already and made
    changeable. A comparison with stock PCSX2 at every sync point for each,
    on every test program and on the console-recorded VU and DMA programs where
    it acts, and on 3,000 frames of Killzone, all the same as stock; a new
    program, `gifstat`, for the OPH flag fix. The game fixes of the processors
    PS2Native carries out stay fixed.
  - **The maintainer's answers** ("1. Yes", "2. Ok"): the second step
    committed and pushed; next, the rounding and clamping modes and the game
    fixes of the processors, each put right where PS2Native is not PCSX2's
    run.
  - **The third step,** at their "2. Ok": the four rounding modes, the VUs'
    clamping modes, and the FPU multiply, VU add/sub, I-bit, VU overflow and
    VU sync fixes made changeable. Put right on the way: micro code in the
    VUs' Extra clamping modes, whose operands microVU clamps where it holds
    them (ACC for MADD, a DIV's divisor; steps `ClampVf`, `HoldVf`,
    `UnholdVf`), with the EFU's reciprocals of VF00 and a denormal divisor;
    and the VU add/sub fix's step, which a module could not link. Left fixed:
    the EE FPU's clamping mode, whose other modes give results in PCSX2 that
    depend on its register allocation (listed in the execution model); the
    XGKick sync fix, which PS2Native's VU provider does not carry out (the
    list of settings still fixed had it wrong); the full VU0 sync. With the
    VU sync fix stock PCSX2's run depends on where its memory lies (ADR
    0056), so the console-recorded VU programs are not compared at it. The
    second step's record had said its Killzone runs were drawn with Direct3D
    12; they had the null renderer (corrected, the two picture fixes run
    again with Direct3D 12).
  - **The maintainer's answers** ("1. Yes", "2. No", "3. Ok"): the third step
    committed and pushed; their game folders keep their programs until the
    next release; next, the VU XGKick sync fix.
  - **The fourth step,** at their "3. Ok": the VU XGKick sync fix carried out
    by PS2Native's VU provider as microVU carries it out (steps
    `XgkickSync`, `XgkickStart`; what microVU does with it at a T bit where
    the program goes on, followed with `SaveVf`, `RestoreVf`, `SaveVi`,
    `RestoreVi`), held to microVU by a new mode of the self-test and to stock
    PCSX2 on four games' whole sessions with the fix on both sides, and made
    changeable. Not reproduced, on Linux: the TPC microVU stores where a
    branch in a delay slot ends a program at an E bit while a transfer is on
    its way. The module version stays 7 (the session's choice). Found on the
    way: Jak and Daxter's session, held to stock PCSX2 whole for the first
    time, differs in registers at every setting, from three causes listed in
    the execution model; one of them new, PCSX2's flag hack leaving VU0's
    status register in a layout of its own at a block's end where a
    branch-likely's delay slot is not carried out.
  - **The maintainer's answers** ("1. Yes", "2. No", "3. No", "4. Ok"): the
    fourth step committed and pushed; their game folders keep their programs
    until the next release; VU0's sticky flags kept as the console holds
    them, not as PCSX2's flag hack leaves them; next, the microVU flag hack
    off.
  - **The fifth step,** at their "4. Ok": the mVU flag hack off, which
    PCSX2's GameDB gives 77 games. PS2Native's runtime and VU provider
    followed it already; its compiled code had been decided with it on, so
    that such a game's blocks with VU0 instructions ran interpreted. Now a
    game's compile decides them for the setting it is played with
    (`ps2n-recomp --cop2-flag-hack`; the wizard takes the game's own setting
    with PCSX2's GameDB over it, `make.txt` keeps it for `ps2n-remake`), and
    the setting is changeable. A mode of the self-test with it off, 23
    comparisons with stock PCSX2 at it, and a copy of Jak and Daxter's folder
    compiled for it, whose whole session ran no block interpreted over it.
  - **The maintainer's answers** ("1. Yes", "2. Yes", "3. Ok"): the fifth
    step committed and pushed; their game folders given these programs from
    that commit; next, the full VU0 sync and the MPEG skip.
  - **The sixth step,** at their "3. Ok": the full VU0 sync, which
    PS2Native followed already, now also taken from a game's own settings by
    its compile; and the MPEG skip, PCSX2's EE recompiler answering
    sceMpegIsEnd itself, now in PS2Native's record of blocks
    (`blocks::kMpegSkip`), with a test program of its own (`mpegskip`). Both
    changeable; the Goemon TLB fix is the one game fix still fixed. The
    self-test compares `nextBlockCycles` now, and has a mode with the full
    VU0 sync.
  - **The maintainer's answers** ("1. Yes", "2. No", "3. Wait"): the sixth
    step committed and pushed, with the record of their folders' update;
    their game folders keep their programs until the next release; what
    comes next waits for their word.
  - **The seventh step,** at their "Ok proceed to work on point 3." of
    2026-11-30: the EE FPU's clamping mode Full, which PCSX2's GameDB gives
    158 entries and which PS2Native had run with nothing compiled. PCSX2 has a
    second FPU recompiler for it (`x86/iFPUd.cpp`), which copies its operands,
    so that nothing depends on its register allocation as with None and Extra
    + Preserve Sign. `ps2n/ops_fpu_full.h` follows it, in single precision
    where that is the same and operation for operation elsewhere; a game's
    compile makes its code of it (`ps2n-recomp --fpu-full`, `make.txt`'s
    `fpu-full=on`), and a block that holds such an instruction runs compiled
    only in the mode its image was made for (`ImageInfo::settings`). The code
    for the other modes is as it was, to the byte. Held to PCSX2's recompiler
    by the self-test in every rounding mode, shown to fail on 24 planted
    faults, and to stock PCSX2 on a new program (`fpufull`) and on games'
    whole sessions in Full. Full and Normal can be chosen in the wizard, None
    and Extra + Preserve Sign not. Timed in Full against stock PCSX2 with its
    VU thread on: Gran Turismo 3 1.00, Killzone 0.90, Agent Under Fire 0.98.
    The wizard's pages, which the steps before said a script does not reach,
    are saved by its own check mode. Found on the way: where the third step
    changed how a block is planned (the VUs' Extra modes, Agent Under Fire), a
    folder interprets it until a session has been played and the folder has
    compiled itself again.
  - **The maintainer's answers** ("1. Commit", "2. No.", "3. Ok."): the
    seventh step committed; their game folders keep their programs until the
    next release; next, the default mode's FPU clamping, measured on their
    sessions before any of it is kept (ADR 0070).
- [ADR 0070](0070-the-default-modes-fpu-results-clamped-only-where-that-changes-them-measured-first.md):
  the maintainer's "3. Ok." of 2026-11-30 to what ADR 0069's seventh step
  had found: in the EE FPU's default mode every result goes through two
  clamping instructions, though only an infinity or a NaN is changed by them.
  Functions that look first took the bench's FPU workload from 48.7 ms to
  39.9 (stock PCSX2 49.6). To be measured on their sessions, on copies, before
  any of it is kept.
  - **Measured the same day:** on four games' sessions, each copy with its
    counts made anew, no gain (0.99 to 1.00 of the time as it is, inside the
    rounds' spread; ten rounds more on Jak and Daxter and on Killzone: +0.06%
    and -0.10%), and the game module 0.5% to 0.9% larger. Put to them with the
    recommendation not to keep it. Beside it: with counts made anew the
    compiled games stand at 0.96, 1.01, 0.97 and 0.94 of stock PCSX2's time,
    and the measuring copies had counts eight days old.
  - **The maintainer's answers** ("1. No", "2. Yes", "3. Yes", "4. Yep let's
    handle next release"): not kept; `aa855e4` pushed; this record committed;
    0.6 made next (ADR 0071).
- [ADR 0071](0071-0-6-is-released.md): the maintainer's words of 2026-11-30,
  "4. Yep let's handle next release".
  - **Made as 0.5 was,** by the scripts of ADR 0061: the version 0.6,
    committed and pushed; the runtime's profile of play made again on each
    system from that tree; both downloads made from it and tried, a folder of
    0.5's download brought up to date among the tries; the release's runtime
    timed against stock PCSX2 v2.9.198 before the notes quote a number; then a
    draft pre-release on GitHub.
  - **What it holds since 0.5:** the second controller (ADR 0064), PCSX2's
    settings made changeable (ADR 0069), the pointer hidden in full screen
    (ADR 0068), the icon on the wizard's windows (ADR 0066).
  - **The session's choices:** "Handle" read as far as the draft, publishing,
    the website and their game folders put to them then; the games timed on
    copies whose counts (and, for Agent Under Fire, captures) were made anew.
  - **Made and tried the same day** (`70e1701`): every test, both downloads,
    the update from 0.5's folder. Timed: 0.97 (Jak and Daxter), 1.02 (Gran
    Turismo 3), 0.97 (Agent Under Fire), 0.94 (Killzone) times stock PCSX2's
    time, under WSL 2 0.98. 0.6's runtime takes as long as 0.5's on the same
    modules; the profile's runs weighed differently gave nothing. A draft on
    GitHub, for their word.
  - **The maintainer's answers to the draft** ("1. Yes", "2. Yes", "3. Yes"):
    published by the session (the tag `v0.6` on `70e1701`); the website and the
    README moved to 0.6; their game folders (the eight of `build\kit\games` on
    Windows) given 0.6's programs.
  - **Afterwards** ("2. Yes"): 0.5's release files on both systems and the
    measurement copies no list names deleted, every session and card in them
    found elsewhere first.
- [ADR 0072](0072-an-update-compiles-again-only-what-it-changes.md): the
  maintainer's words of 2026-11-30, "Ok work on faster updates": an update of a
  game's folder compiles again only what its newer programs change of the game.
  - **Found first:** every update had every game compile again whole, because a
    folder told its toolchain by files' sizes and times, and every link of the
    runtime writes its import library again, the same bytes. Three of the last
    five updates of their folders had changed nothing a game is compiled from.
  - **By contents now,** each step of a compile on its own: translating again
    only where the recompiler, the captures or the settings are another; a file
    of C++ only where the compiler, its flags, the counts or a header it
    includes is; what can be translated apart, at once. A folder of 0.2 to 0.6
    is taken over. The play is counted again only where the game's own code is
    compiled again.
  - **Checked:** every object an update keeps is the one a whole compile makes,
    byte for byte, on copies of five games' folders and inside WSL, for each
    kind of change and in every situation thought of; twenty-five faults planted
    in the code were each caught.
  - **What it gives,** on copies of their eight folders: an update that changes
    nothing a game is made from compiles for 10 s, where 0.6's compiled for 13
    minutes; one that changes a header of the micro code for 22 s. One that
    changes a header of the EE's code still compiles nearly everything (675 s of
    723).
  - **The maintainer's answers** ("1. Yes 2. Now. 3. Yes. 4. ^Yes"): committed
    and pushed; their game folders given these programs after it; a step further
    next, which has only the files compiled again whose code a change reaches
    (ADR 0073); the step's trial copies deleted.
- [ADR 0073](0073-a-file-is-compiled-again-only-where-its-code-changes.md): the
  maintainer's "3. Yes." of 2026-12-01, to a step further than ADR 0072: a change
  of the EE's headers, or a new version of the recompiler, has only the files
  compiled again whose code it changes; and a session's new code only its own
  kind translated.
  - **Two halves:** the front half of a file's compile makes LLVM's own code of
    it, before any optimizing; where that is what it was when the object was made,
    the object stands and the back half is left out. The two together make the
    object one step makes, byte for byte.
  - **Found on the way:** LLVM's code has in it where each piece of inline assembly
    stands, so a comment in one header had half of a game's files come to something
    else. All of it is in `ps2n/asm.h` now, which the front half reads first.
  - **What it costs:** a whole compile takes 7% longer, and the update that brings
    it compiles every game once in full.
  - **Checked** as ADR 0072 was, on both systems, 31 faults planted and each caught.
    What ADR 0072 took over of older folders is taken out again: with the headers
    moved nothing of it would stand.
  - **What it gives,** on copies of their eight folders: a comment in a header of
    the EE's code 106 s of looking where 675 were compiled; one instruction 203; the
    recompiler's version 158, where 723. A session's new micro code on Jak and
    Daxter's copy 3.2 s where 0.6 takes 24.
  - **The maintainer's answers** ("1. Yes 2. Now 3. Yes"): committed and pushed;
    their game folders given these programs after it, every game compiled once in
    full; the step's trial copies deleted. What comes next they left open.
- [ADR 0074](0074-after-a-session-only-what-it-met-is-compiled.md): the
  maintainer's "Ok fix the 50s compile after a session" of 2026-12-02: a game's own
  compile after a session compiles the files of the code the session met, and
  translates in seconds.
  - **Found first:** the recompiler looked every word of the code a game ran
    outside its executable up among the thousands of pieces of memory it is made of,
    one by one (19 of Jak and Daxter's 20 s); and every block's place was a number
    counted over the whole image, written into the code, so that one function more
    changed every file after it. A new entry inside Killzone's executable had all 65
    of its files compiled again, 89 s.
  - **Now** an address is looked up by halves and the C++ written on every core, the
    same text; each file of a game's code holds what the runtime says of its own
    functions' blocks and declares what it names; the code outside an executable is
    in a file for each 64 KB of addresses, in a folder an earlier PS2Native given the
    game's folder back leaves alone. The module version is 8.
  - **What it gives,** on copies: new code outside the executable 9.2 s where 52 (Jak
    and Daxter), 7.5 where 23 (Gran Turismo 3); a new entry in Killzone's executable
    11.6 s where 89. A whole compile is quicker too. Play takes what it took.
  - **Checked:** every object a session's compile left is the one a whole compile
    makes; a folder given back to the committed programs and brought up to date again
    too; every test passes, on Windows and inside WSL.
  - **The maintainer's answers** ("1. Commit and push 2. Yes 3. Yes"): committed and
    pushed; their game folders given these programs after it, every game compiled
    once; the step's trial copies deleted. What comes next they left open.
- [ADR 0075](0075-speed-again-no-compiled-game-slower-than-stock-pcsx2-measured-first.md):
  the maintainer's words of 2026-12-03, "I wanted to work on gameplay speed,
  because a compiled game can never be slower than an interpreted game (PCSX2).
  Let's optimize and improve."
  - **Read as** ADR 0046's goal said again, and to be gone past: the speed of
    compiled play as users get it, against stock PCSX2 with its VU thread on.
    Not a game's first sessions, where new code is interpreted (ADR 0043).
  - **The plan they approved:** measured first, changing nothing users get;
    then the costs the measurement shows, largest first, each kept only if it
    gains; time counted as before; put to them at its end with the numbers.
  - **Its criterion, the session's proposal:** every timed game at or under
    stock PCSX2's time; and, on one and the same runtime, the compiled game
    taking no more than PCSX2's own recompilers. On 2026-11-21 it took 1.05 to
    1.09 times their time there, and the profile of play the release's runtime
    is built with made up for it.
  - **Found first,** reading only: no current profile of a compiled game; which
    thread a run waits for never measured; a system call sending compiled code
    back through the dispatcher (5.6 million a session in Gran Turismo 3); blocks
    compared with memory through a call into cold code (22 to 44 million a
    session in three games).
  - **Measured (2026-12-03):** ten rounds in turns, the VU thread on, the
    compiled games took 0.94, 1.01, 0.96 and 0.93 of stock PCSX2's time; on one
    and the same runtime Gran Turismo 3 and Agent Under Fire took 6.8% more than
    PCSX2's own recompilers. The difference was the CPU thread's: the game's
    code (a fifth of Agent Under Fire's run in one loop that waits and counts),
    the accesses to devices, the IOP.
  - **Kept:** loops a program only waits in let pass, of several blocks or with
    a count, and a read of the GS's own registers counted as one that changes
    nothing (two test programs hold them to PCSX2's recompiler at every sync
    point); the IOP's idle loop carried out by the provider; a device's access
    straight to the core's function once its first is done; blocks compared
    with memory four words at a time. The module version is 9.
  - **Taken out, nothing gained:** system calls carried out in place (the
    dispatcher's entries fell by two thirds, the time did not move); the IOP's
    stretch of time without the frame a block's call needs.
  - **Where it leaves the games:** 0.93, 1.00, 0.78 and 0.93 of stock PCSX2's
    time (Jak and Daxter, Gran Turismo 3, Agent Under Fire, Killzone; twice ten
    rounds); under WSL 2 Jak and Daxter 0.98, as with 0.6. Gran Turismo 3 is
    level with stock PCSX2 and 6% behind PCSX2's recompilers on the same
    runtime.
  - The session's choices are listed in the ADR, for the maintainer to decide
    otherwise.
  - **The maintainer's answers** ("1. Yes, and push. 2. Yes. 3. Yes. 4. Yes 5.
    Good idea, I agree."): committed and pushed; their folders given these
    programs; a release, 0.7, after that; the step's trial copies deleted; and,
    after the release, where Gran Turismo 3's system instructions and
    dispatcher take 0.6 s more than under PCSX2's recompilers, measured first.
- [ADR 0076](0076-0-7-is-released.md): the maintainer's words of 2026-12-04,
  "3. Yes." (ADR 0075's third question).
  - **Made as 0.6 was,** by the scripts of ADR 0061: the version 0.7,
    committed and pushed; the runtime's profile of play made again on each
    system from that tree; both downloads made from it and tried, a folder of
    0.6's download brought up to date among the tries; the release's runtime
    timed against stock PCSX2 v2.9.198 before the notes quote a number; then a
    draft pre-release on GitHub.
  - **What it holds since 0.6:** updates that compile again only what they
    change (ADR 0072, ADR 0073), only the code a session met compiled after it
    (ADR 0074), loops a program only waits in let pass (ADR 0075). The module
    version is 9.
  - **The session's choices:** "Yes" read as far as the draft, publishing, the
    website and their game folders put to them then; the profile made again
    from the tree released; the games timed on the copies ADR 0075 counted
    anew with this code.
  - **Made and timed:** every test passing in both release trees, none
    skipped; against stock PCSX2 v2.9.198 with its VU thread on, Jak and
    Daxter 0.95, Gran Turismo 3 1.01, Agent Under Fire 0.78, Killzone 0.94,
    under WSL 2 Jak and Daxter 0.98. On Windows a first session takes about 5%
    longer than with 0.6: the vector units' interpreter, the same code, lies at
    another address.
  - **The maintainer's answers** ("1. Yes 2. Yes 3. Yes 4. Ok."): published by
    the session, the notes as drafted; their PS2Native folders made again from
    the release and their game folders given its programs, the website and the
    README moved to it; after the release, ADR 0075's fifth answer and a step
    that keeps the interpreter's speed from depending on its address, both
    measured first.
  - **The notes corrected** ("1. Ok"): a session's compile "in seconds where
    it took up to a minute and a half", where they said "a minute or more",
    marked as a correction.
- [ADR 0077](0077-the-vu-interpreters-speed-and-gran-turismo-3s-system-instructions-measured-first.md):
  the maintainer's words of 2026-12-04, "5. Good idea, I agree." (ADR 0075's
  fifth question) and "4. Ok." (ADR 0076's fourth).
  - **Measured first:** whether where the vector units' interpreter lies is
    what makes 0.7's first sessions 5% slower on Windows, by the same runtime
    built with the function at four places within 64 bytes; then a build whose
    interpreter does not change speed with the code before it. And where
    Gran Turismo 3's system instructions and dispatcher take 0.6 s more than
    under PCSX2's recompilers, a change only where it gains more than 1%.
  - **The session's choices:** a measurement's switch,
    `PS2N_VU_INTERP_PREFIX`, given to trial builds only; the trials are 0.7's
    runtime, its code and its profile of play.
  - **The maintainer's answers** ("1. Yes 2. Yes 3. No 4. For now, yes 5.
    Yes"): committed and pushed; their folders given its programs; no release
    of its own; the speed work stopped for now; the trial copies and 0.6's
    release files deleted, 12.5 GB.
- [ADR 0078](0078-speed-pcsx2s-own-work-on-the-cpu-thread-with-patches-to-pcsx2-measured-first.md):
  the maintainer's words of 2026-12-05, "We need to improve gameplay speed,
  since the games are compiled it's supposed to run faster than PCSX2. See how
  can we improve. If needed, create patches to improve PCSX2 logic.", and the
  step's plan, which they approved.
  - **Read as:** ADR 0075's measure, against stock PCSX2 as released; changes
    to PCSX2's code for speed in ADR 0050's way, each changing no result of a
    run, timed and kept only where it gains, and put to the maintainer with its
    numbers before it goes into `patches/pcsx2`, a folder or a release. It
    reopens ADR 0077's "for now".
  - **The session's choices:** trial changes from a folder of their own
    (`build.ps1 -Pcsx2Trial`, `build.sh --pcsx2-trial`), refused by the kit
    scripts and never counted into a release's profile; the profile names what
    called the system's functions on Windows too.
  - **Found:** two changes to PCSX2's code kept, neither changing a result of a
    run: the hand-off to the VU and GS threads without cache lines both threads
    write, and the films' colour conversion two rows at a time in AVX2; built
    as a release is, Jak and Daxter 5.2% faster, Gran Turismo 3 2.8%, Agent
    Under Fire 2.4%, Killzone 1.4%, and against stock PCSX2 with its VU thread
    on 0.91, 0.99, 0.76 and 0.93 of its time. Seven other candidates measured
    and not kept; a defect of PCSX2's in the VU thread's ring, which the
    maintainer reported (PCSX2's issue 15292) and which crashes PCSX2's own
    code with the ring made smaller.
  - **The maintainer's answers** ("1. Yes 2. Yes 3. Yes 4. Yes, we need to
    update README and website"): the two changes carried as `patches/pcsx2`'s
    0003 and 0004; committed and pushed with version 0.8; their folders given
    0.8's programs after it is published; 0.8 released, its notes read by them
    first, then the website and the README moved to it.
- [ADR 0079](0079-0-8-is-released.md): the maintainer's words of 2026-12-05,
  "4. Yes, we need to update README and website" (ADR 0078's fourth question).
  - **0.8** is ADR 0077 and ADR 0078 for users: PCSX2's code with its four
    changes, the VU interpreter at one place; made as 0.7 was, by the
    release's scripts, its notes read by the maintainer first and published at
    their word; then their folders, the website and the README.
  - **Made and timed:** every test passing in both release trees, none
    skipped; against stock PCSX2 v2.9.198 with its VU thread on, Jak and
    Daxter 0.91, Gran Turismo 3 0.99, Agent Under Fire 0.77, Killzone 0.92,
    every timed game less; under WSL 2 Jak and Daxter 0.96.
  - **The maintainer's answer** ("Publish it"): published by the session, the
    notes as drafted; their PS2Native folders made again from the release and
    their game folders given its programs, nothing compiled; the website and
    the README moved to it.
  - **0.7's release files** ("Yes"): deleted on both systems as 0.6's were,
    their logs kept, 5 GB.
- [ADR 0080](0080-first-sessions-faster-interpreters-and-a-games-opening-compiled-first.md):
  the maintainer's words of 2026-12-06, "Let's work on these 2 items", of two
  routes to a faster first session, and the step's plan, which they approved.
  - **Why:** a game's first session is the slowest thing left. Jak and Daxter's
    timed session takes about 200 s as a first session (VU1 on the CPU thread,
    nothing drawn), where the console takes 141 s, the compiled game 30.7 s and
    stock PCSX2 33.9 s (both with the VU thread on).
  - **Read as:** both routes in one step, measured first, within the rules that
    stand (ADR 0003, 0006, 0037, 0040, 0043):
    - the interpreters made faster without changing any result of a run, each
      change kept only where it gains;
    - the wizard running a game's opening and compiling what ran before the
      game is first played, measured with nothing built and put to the
      maintainer before it is built.
  - **The opening, measured:** with presses, Jak and Daxter's first session in
    35.7 s where 114.4 (stock PCSX2 41.8), Gran Turismo 3's in 18.6 where 54.8
    (stock 18.4); Killzone and Agent Under Fire stopped at prompts and gained
    little.
  - **The maintainer's answers** ("Yes, with presses (Recommended)", "Up to
    about 5 minutes (Recommended)", "On, with a Skip button (Recommended)"):
    - the wizard runs a new game's opening, pressing START and CROSS now and
      then on a memory card that is thrown away, for about 5 minutes at most;
    - on by default, with Skip;
    - then compiles what ran, before the game is first played.
  - **Built and measured:** with the VU thread on, first sessions 22% less
    time in Jak and Daxter, 8% in Gran Turismo 3, 25% in Killzone with the
    faster interpreters alone, every one at the console's pace on the
    development computer; with the opening too, Jak and Daxter 35.1 s and Gran
    Turismo 3 18.5 s (stock PCSX2 42.0 and 18.3); compiled play unchanged;
    every test passing on both systems.
  - **The maintainer's answers at the step's end** ("Commit and push
    (Recommended)", "Yes, make 0.9 (Recommended)", "With 0.9, once published
    (Recommended)"): committed and pushed with version 0.9; 0.9 made (ADR
    0081); their folders given 0.9's programs after it is published.
- [ADR 0081](0081-0-9-is-released.md): the maintainer's words of 2026-12-07,
  "Yes, make 0.9 (Recommended)" (ADR 0080's second question at the step's
  end).
  - **0.9** is ADR 0080 for users: the faster interpreters, and the wizard
    playing a new game's opening and compiling what it met; made as 0.8 was,
    by the release's scripts, its notes read by the maintainer first and
    published at their word; then their folders, the website and the README.
  - **The session's choices:** a pre-release; the games timed on ADR 0075's
    copies; first sessions compared with 0.8's on folders made from the disc
    alone, 0.9's with and without the opening.
  - **Made and timed:** every test passing in both release trees, none
    skipped; each download's wizard made Jak and Daxter with the opening and
    the session ran whole from it as the session; against stock PCSX2 v2.9.198
    with its VU thread on, Jak and Daxter 0.91, Gran Turismo 3 0.99, Agent
    Under Fire 0.77, Killzone 0.93, under WSL 2 Jak and Daxter 0.96; first
    sessions 35.5 s where 0.8's took 111.0 s (Jak and Daxter) and 18.7 s where
    54.7 s (Gran Turismo 3).
  - **The maintainer's answer** ("Publish it (Recommended)"): published by the
    session, the notes as drafted; their PS2Native folders made again from the
    release and their game folders given its programs, nothing compiled; the
    website and the README moved to it.
  - **0.8's release files and the step's copies** ("Yes, delete them
    (Recommended)", to each): deleted on both systems, their logs and results
    kept; the next release's `-Earlier` is the game in 0.9's `check` folder.
- [ADR 0082](0082-a-game-compiles-at-the-menu-at-the-players-word-and-plays-it-compiled.md):
  the maintainer's words of 2026-12-07, asking whether a game could compile
  what a session met when the player pauses, in the menu over the game, and
  then go on running it compiled; and the step's plan, which they approved.
  - **Read as:** the menu offers to compile what the session met that is not
    compiled yet, at the player's word; the game waits in the menu while it
    compiles (ADR 0037 holds), and what it compiled is loaded into the running
    game. That changes ADR 0043's third decision; the compile after a session
    and before a start stay (ADR 0040).
  - **No compiler of PS2 code in the game's process** (ADR 0003): the folder's
    own compile, `ps2n-remake` with its toolchain (ADR 0034), as between
    sessions; what is new is its modules loaded into the running game.
  - **A session in which the player compiled at the menu runs again as
    itself,** checked at every fingerprint; the proof first, before the menu
    is built.
  - **Built and checked:** on the four timed games every session compiled at
    the menu, at one frame or two, with PCSX2's VU thread and without, the
    session at every fingerprint; a first compile 11 to 61 s, a second a few
    seconds; a compile that fails, is stopped or cannot be loaded leaving the
    game as it was; in a window, compiled then rebooted, and cancelled then
    closed; every test passing on both systems, 72 tests of a new kind
    (`modules-swapped`) among them; Jak and Daxter compiled at the menu inside
    WSL 2 as on Windows.
  - **The maintainer's answers** ("Commit and push (Recommended)", "Now, to try
    it (Recommended)", "After you've tried it (Recommended)", "Yes, delete them
    (Recommended)"): committed and pushed; their folders given these programs
    to try it; a release after they have; the step's copies deleted.
- [ADR 0083](0083-0-10-is-released.md): the maintainer's words of 2026-12-07, "We
  don't have much users, release 0.10 I'll test after. Also update README and
  update all the numbers and outdated info on the website. Also remove the
  roadmap section."
  - **0.10** is ADR 0082 for users: compiling at the menu. Made as 0.9 was, and
    published once its checks pass, before the maintainer has tried it (their
    answer to ADR 0082 of the same day changed); the notes not put to them
    first.
  - **The website and the README** brought up to date after it is published,
    every number and the downloads, and the website's roadmap section removed.
  - **Made, timed and published:** every test passing in both release trees,
    none skipped (1,501 and 1,500, thirteen disabled); each download's wizard
    made Jak and Daxter and the session ran whole from it as the session;
    against stock PCSX2 v2.9.198 with its VU thread on, Jak and Daxter 0.92,
    Gran Turismo 3 0.99, Agent Under Fire 0.76, Killzone 0.94, under WSL 2 Jak
    and Daxter 0.97. Published on 2026-12-08, the tag `v0.10` on `888c9f7`;
    the website and the README moved to it, the roadmap removed.
  - **Then, asked:** "Yes, give them 0.10 (Recommended)" (their PS2Native
    folders made again from `888c9f7`, the same files as the downloads, and
    their ten game folders given its programs, nothing compiled, every session
    checked) and "Yes, delete them (Recommended)" (0.9's release files on both
    systems, their logs kept).
- [ADR 0084](0084-what-a-session-meets-after-a-compile-at-the-menu-is-compiled-at-its-end.md):
  the maintainer's feedback of 2026-12-09 on Jak 3 and Silent Hill 2, played
  with 0.10's programs, and their answers "Fix and test it (Recommended)", "Yes,
  at its next start (Recommended)" and "Yes, look into it (Recommended)".
  - **What they saw:** Silent Hill 2's notice soon after its start is code its
    opening had not met (the session went another way at frame 600, where the
    opening pressed START); Jak 3's compile at closing, with nothing left at the
    menu, is ADR 0045's compile for how the game is played, once for a game.
  - **A defect of 0.10's:** a compile at the menu named the session still being
    played in `merged.txt`, before its record was written, so its end passed
    over what it met after the last compile at the menu (Jak 3's second
    session: 20,616 blocks of loaded code, 33 of micro code, 1 of IOP code).
    ADR 0082's check had made the session's folder only after the run.
  - **The fix:** a record is merged, and named, only once one of its files is
    there (`wizard/merge_plan.h`); checked as a session is played, the session's
    folder there while it compiles at the menu.
  - **Their Jak 3 folder:** the line naming that session removed from
    `captures\merged.txt`, tried first on a copy; the update of their folders
    compiled what the session lost, and Jak 3 counts once more after its next
    session of 3 minutes (ADR 0045).
  - **Jak 3's notice:** the game loads its code as it goes, much of it the same
    code at other addresses, which PS2Native compiles by the address it was met
    at (ADR 0057). At the maintainer's "Only when it slows the game
    (Recommended)", the notice shows only where the game falls behind the
    console's pace for a few seconds while it runs new code, in the place of ADR
    0055's notice for any new code: a step of its own, put to them before it
    goes into their folders or a release. Built the same day
    (`host/new_code_notice.h`): behind is under 98% of the console's frames a
    second over the last six readings of 30 frames, with code met for the
    first time run in them. In the game's window, a new Jak and Daxter folder
    keeping the console's pace showed it once in each of two runs of 3
    minutes, at a stutter, where 0.10 showed it three times; with the slower
    reference interpreters, three times.
  - **Then:** "Commit and push (Recommended)"; their folders given the fix "Now,
    after the commit (Recommended)"; the copies deleted, "Yes, delete them
    (Recommended)". Done the same day: `c8865ab` pushed, their folders given
    it, the copies deleted. On the notice, once built: "Commit and push
    (Recommended)", their folders given it "Now, after the commit
    (Recommended)", "Yes, prepare 0.11 (Recommended)", and "Keep 98%
    (Recommended)". Done the same day: `514c4c6` pushed, their folders given
    it; 0.11 is ADR 0085.
- [ADR 0085](0085-0-11-is-released.md): the maintainer's answer of 2026-12-09,
  "Yes, prepare 0.11 (Recommended)", to "Make release 0.11, carrying today's
  merge fix and the new notice? [...] Publishing still waits for your word."
  - **0.11** is ADR 0084 for users: what a session meets after a compile at
    the menu compiled at its end, and the notice only where the game falls
    behind the console's pace while it runs new code.
  - **Made as 0.10 was,** as far as a draft whose notes the maintainer reads
    first; published only at their word. The website and the README move to
    it after, saying when the notice shows.
  - **Made, timed and published:** every test passing in both release trees,
    none skipped (1,501 and 1,500, thirteen disabled); each download's wizard
    made Jak and Daxter and the session ran whole from it as the session;
    against stock PCSX2 v2.9.198 with its VU thread on, Jak and Daxter 0.91,
    Gran Turismo 3 0.99, Agent Under Fire 0.76, Killzone 0.93, under WSL 2 Jak
    and Daxter 0.97. Published on 2026-12-09 at the maintainer's "Publish it
    (Recommended)", the tag `v0.11` on `10f22cd`, the notes counting eleven
    games tried; their folders given it and 0.10's release files deleted at
    their "Yes, give them 0.11 (Recommended)" and "Yes, delete them
    (Recommended)"; the website and the README moved to it.
- [ADR 0086](0086-the-default-branch-renamed-away-and-back-for-githubs-list-of-contributors.md):
  the maintainer's "Do the renames please" (2026-12-09), asked why Claude
  still showed among the repository's contributors on GitHub after ADR 0020's
  rewrite. No commit names Claude, and GitHub's API names the maintainer
  alone; only the list the page's sidebar loads still named Claude. The
  default branch was renamed from `main` to `main-tmp` and back, which was
  reported to make GitHub build that list again; the repository is as
  before. Twenty minutes after, the list still named Claude; on 2026-12-11 it
  named the maintainer alone. When GitHub built it again, and whether the
  renames made it do so, is not known.
- [ADR 0087](0087-vu0-micro-programs-start-with-the-current-status-flags-the-correction-carried-after-30-days.md):
  the maintainer's "2. Yes" (2026-12-11), told that PCSX2's issue 15185, their
  report that PCSX2 starts a VU0 micro program without the current status
  flags, had had no reply in 30 days (ADR 0010). Its correction is carried as
  PS2Native's fifth change to PCSX2's code, the first that alters a result of
  a run: `vu/lower/integer` prints the console's output with it in every
  configuration but PCSX2's interpreters', where a second defect of PCSX2's,
  in its VU interpreter, still shows: lower instructions that compute no
  flags, `SQ` among them, set the sticky flags there. Found then, and
  confirmed at their "4. Ok" by a trial change. Of the four timed sessions
  only Jak and Daxter's VU0 registers differ with it. At their "2. Wait" it
  waits for the next release, and their folders keep 0.11 until then. Their
  third question, a newer PCSX2, had no answer: PS2Native stays on v2.9.198.
- [ADR 0088](0088-a-masked-vif-unpack-reads-its-own-mask-tables-pcsx2s-correction-carried.md):
  the maintainer's "Work on 1 and 3" (2026-12-11), asked what to work on
  next. PCSX2's own correction of their issue 15223, one line of v2.9.204, is
  carried as PS2Native's sixth change to PCSX2's code: a masked unpack PCSX2's
  own routines carry out reads its three mask tables from their place, where
  it took two of them from the 128 bytes before, which hold pointers into the
  heap in a runtime built with link-time optimization. `dma/vif/stcycl` prints
  the console's output with it in every configuration, and the thirteen
  comparisons the trees that make modules disabled run again; the four timed
  sessions are the same runs with it. It waits for the next release, with
  change 5, and their folders keep 0.11. The second of the three things put
  to them, a first session timed on their laptop, is not taken up for now;
  the third is ADR 0089.
- [ADR 0089](0089-code-run-outside-an-executable-compiled-once-run-wherever-it-is-loaded.md):
  the same "Work on 1 and 3", against the session's "not now": code a game
  runs outside its executable is compiled once and run wherever it is loaded,
  so that Jak 3, which loads the same code at other addresses as it goes,
  stops meeting it as new. Such code is compiled to run at any distance from
  where it was met, the runtime finds it by what memory holds, and time is
  counted as before, a block that the code cannot end where PCSX2's
  recompiler ends it there being interpreted, as now. The module version goes
  to 10. Built and measured on copies (2026-12-13): it halves the code Jak 3
  meets as new and interprets two thirds less, the same runs, but Jak 3's
  session takes 6.1% longer, Jak and Daxter's 2.0%, Gran Turismo 3's 0.7%,
  and Jak 3's module is 6.2% bigger. Kept out at the maintainer's "1. Keep it
  out" (2026-12-13): its code is on the branch `adr-0089` on the development
  computer, not pushed, and the module version stays 9.
- [ADR 0090](0090-jak-ii-and-ratchet-and-clank-2.md) covers the maintainer's two new
  games, played on Windows with 0.11. The priority is speed during play.
  The Ratchet & Clank 2 recording took 2.86 times as long after compilation
  as in stock PCSX2. Early in the replay, blocks crossing functions explained
  most of the interpretation inside the executable. With Jak II, that brings
  the number of games tried to thirteen.
- [ADR 0091](0091-code-a-program-loads-is-compiled-as-what-was-in-memory-together.md):
  the report of ADR 0090's session, sent by the maintainer to this one: "I'd
  tackle the lookup caching first, then implement cross-function compilation."
  What `blockStart()` tells a label that asks at every execution is kept with
  the block. Code a program loads over its executable or beside it is captured
  as what was in memory together, followed through its branches, jumps and
  calls, and compiled as an image of its own with functions of its own, so a
  block no longer lies across two of the executable's functions. Found on the
  way: VU0 gone on with where it stopped and its waits let pass, a call passed
  on between two images that costs little, what was compiled from single blocks
  captured again, code followed on from a delay slot that a branch goes to, and
  the executable's own code looked in before a program it loads. On copies,
  Ratchet & Clank 2's session of 67 minutes takes 1.07 times stock PCSX2's
  time, where 0.11's took 2.86, and 1.05 times with the runtime's profile of
  play counted on this code, as a release counts it; once counted again, which
  a folder brought up to date does after its next session, Jak II takes as long
  as on 0.11, Jak 3 1.2 to 9.1% less, and the four timed games 0.99 to 1.00
  times 0.11's time; a new game's first session under 1% longer with the
  profile counted again. The module version stays 9. At the maintainer's word,
  committed and released with 0.12, their game folders brought up to date
  after it, the copies it was measured on deleted then.
- [ADR 0092](0092-0-12-is-released.md): the maintainer's answers of 2026-12-18
  to ADR 0091's questions: "2. Yes" to "Release 0.12 with this work. The
  release counts the profile again and times everything.", "3. Yes" to their
  game folders brought up to date after it.
  - **0.12** is ADR 0091 for users, with ADR 0087's and ADR 0088's changes to
    PCSX2's code and the two games of ADR 0090. A game's folder brought up to
    it compiles its EE code again, once.
  - **Made as 0.11 was,** as far as a draft whose notes the maintainer reads
    first; published only at their word. The timed copies' captures and
    counts are made anew with 0.12's programs first, and Ratchet & Clank 2's
    recording is timed whole.
  - **Made, timed and published:** every test passing in both release trees,
    none skipped or disabled (1,646 and 1,645); each download's wizard made
    Jak and Daxter and the session ran whole from it as the session; against
    stock PCSX2 v2.9.198 with its VU thread on, Jak and Daxter 0.91, Gran
    Turismo 3 0.99, Agent Under Fire 0.77, Killzone 0.94, under WSL 2 Jak and
    Daxter 0.97, and Ratchet & Clank 2's recording 1.06 (0.11: 2.86).
    Published on 2026-12-18 at the maintainer's "1. Yes", the tag `v0.12` on
    `93dc9d6`; their folders given it, and 0.11's release files and ADR
    0091's copies deleted ("2. Yes", and ADR 0091's sixth answer); the
    website and the README moved to it.
    A sentence of its notes on the first session after an update, wrong,
    corrected on GitHub at their word.
- [ADR 0093](0093-a-first-visit-to-a-level-runs-faster.md): the report of
  another session, sent by the maintainer to this one: "Ratchet & Clank 2's
  first-visit gameplay ran 25% faster in the measured section." At a compiled
  label, the answer that the interpreter carries the block out is kept with
  the block too; the transfers between the EE and VU0 take a short path, in
  the interpreter and in compiled code; `-pace` reports frame times. At the
  maintainer's "1. Yes 2. Yes that was my idea. 3. Yes": reviewed by this
  session, nothing found to correct; every test on both systems passing
  (1,611 in each development tree, 1,689 and 1,688 in a release's), none
  skipped; Jak II and Jak 3 the sessions to frame 60,000. Ratchet & Clank 2's
  first visit 0.81 times 0.12's time over three rounds each way, the
  compiled play before it 0.99; against stock PCSX2 v2.9.198 with its VU
  thread on, Jak and Daxter 0.91, Gran Turismo 3 0.97, Agent Under Fire 0.76,
  Killzone 0.93. The module version stays 9. Committed, then pushed at their
  "1. Yes"; a release "Not yet"; the copies it was checked on deleted at
  their "3. Yes".
- [ADR 0094](0094-first-visits-smoother-and-compiled-play-lighter-in-five-games.md):
  the maintainer's request, two blocks of text sent as they were: "Make
  first visits smoother and reduce the CPU time needed for compiled
  gameplay", in Ratchet & Clank 2, Jak II, Jak 3, Gran Turismo 3 and
  Killzone, each held to its own starting point, `9f6d6eb`. Ten scenes
  measured on copies and profiled; five changes tried, each switched off in
  the same build, and a sixth weighed from the profiles; three kept, all in
  the EE's interpreter and dispatcher: where a compiled label would only
  hand its block to the interpreter, the dispatcher carries the block out
  itself; a branch that ends a block, and a step that only takes its time,
  carried out by functions of their own. Dropped: VU1's three steps as one
  (its cost too small), VU0's runs out of line (slower as measured, without
  a profile of its own), and, not built, the check of rewritten code by its
  first and last words (its cost negligible). Every test on both systems
  passing (1,695 in each development tree, 1,775 and 1,774 in a release's),
  none skipped; the scenes the same at every event test as with the
  starting point's runtime (seven runs) and the reference interpreter (two),
  the pictures and sounds of all ten the same; a 0.12 folder brought up to
  date compiling nothing, its saves and recordings intact. Jak 3's dip in
  another recording did not repeat. Timed in six rounds in turns (three
  where settled): Ratchet & Clank 2's first visit 12.7% less time, its
  slowest 1% of frames 13% faster, and Jak 3's first visit's CPU thread 4.0%
  less; the rest inconclusive (within two standard errors of no change, or
  no larger than one run differs from the next): Jak 3's and Jak II's first
  visits a little shorter, Jak 3's slowest frames a little slower, compiled
  play as it was in all five. Only part of the request met: smoother first
  visits in one game, less processor time in compiled play in none. The
  module version stays 9. At the maintainer's "1. Yes 2. Yes 3. Not yet 4.
  Ok 5. Accept them": committed and pushed; not released; a check in a
  window to follow; Jak 3's slowest frames taken as they are. The host does
  not run a session again in a window: at their "b" the check was made
  without one, held to the console's pace, with two new options of the
  host's, `-console-pace-from` and `-pace-intervals`. Ratchet & Clank 2's
  first visit kept the console's pace with both runtimes; with the new one
  fewer of its frames came a little late (12 to 19 against 25 to 33), about
  as many later, inconclusive by the request's rule; its CPU thread 10.8%
  less busy at the console's pace. At their "1. Yes 2. Yes 3. Leave it 4.
  Yes": the options and the check's records committed and pushed, the one
  frame late in every round with the new runtime left as it is, the two
  copies of no use deleted and the rest kept until the next release.
- [ADR 0095](0095-less-processor-time-for-vu1s-interpreter-in-killzones-first-fight.md):
  the maintainer's request, two blocks of text sent as they were: "Reduce
  the processor time Killzone spends interpreting VU1 instructions in its
  opening fight, even when the game already holds 50 Hz", and the delay at
  the first right turn, if it comes at normal speed too, addressed on its
  own, "wherever it starts". The fight measured on copies at both paces and
  PCSX2's VU thread profiled. Three changes to the VU interpreter tried,
  each switched off in the same build; one kept: VU1's steps that write x,
  y and z and update no flag, the commonest kind there, take a function
  made for them (`ForXyz`, `kFmacXyzFns`), with a test program of its own
  (`vuxyz`, 46 tests, and four that count the steps the function takes).
  Dropped: the status flags read 4 bytes at a time, the plan beside the
  block's link, and an indirect jump's last target remembered. Every test
  on both systems passing (1,741 in each development tree, 1,822 and 1,821
  in a release's), none skipped; the fight the same at every event test as
  with the reference VU interpreter. At the console's pace the VU thread
  1.5% less, settled; uncapped less in all six rounds, inconclusive by the
  request's rule; no game slower. The turn's delay comes at the console's
  pace in every run: the VU thread busy for all of every frame, 7% of its
  time spent waking the GS thread after VU1's programs (PCSX2's code). A
  trial patch to PCSX2's code, the GS thread spinning up to 50 µs before it
  sleeps for VU1's packet (PCSX2 spins so only where its software
  renderer's threads wait, not for the GS thread's own queue, as this said
  until 2026-12-21), clears it in every round (30 ms over 20 a run to
  under 1) and makes the first visit
  13.8% shorter uncapped, no game slower; the GS thread's processor time
  more than doubles in that fight. The maintainer's answers of 2026-12-20,
  "1. Yes 2. Yes 3. Yes 4. Yes 5. Yes, then delete it after the release
  6. No": the x, y and z steps kept; the spin carried as PS2Native's
  change number 7 to PCSX2's code (`patches/pcsx2/0007`), every test run
  again on both systems with it; committed and pushed; 0.13 made with it
  (ADR 0096); the copies kept until 0.13 is released, then deleted; Gran
  Turismo 3's 0.6% not looked into.
- [ADR 0096](0096-0-13-is-released.md): the maintainer's "4. Yes" of
  2026-12-20 to "A release?", among ADR 0095's questions.
  - **0.13** is ADR 0093, ADR 0094 and ADR 0095 for users, with
    PS2Native's seventh change to PCSX2's code. Nothing a game's compiled
    code is made from changed since 0.12.
  - **Made as 0.12 was,** as far as a draft whose notes the maintainer
    reads first; published only at their word. The timed copies keep the
    captures and counts 0.12's release made.
  - **Made, timed and published:** every test passing in both release
    trees, none skipped or disabled (1,822 and 1,821); each download's
    wizard made Jak and Daxter and the session ran whole from it as the
    session; against stock PCSX2 v2.9.198 with its VU thread on, Jak and
    Daxter 0.92, Gran Turismo 3 0.97, Agent Under Fire 0.76, Killzone 0.93,
    under WSL 2 Jak and Daxter 0.94. Published on 2026-12-21 at the
    maintainer's "1. Yes", the tag `v0.13` on `f81a51c`; their folders
    given it, with nothing to compile, and 0.12's release files and the
    copies of ADR 0093 to ADR 0095 deleted ("2. Yes", "3. Yes"); the
    website and the README moved to it.
  - **Jak and Daxter's 0.92, checked in turns** at their "4. Yes": with
    nothing drawn, 0.13 took 3.2% longer than 0.12, settled; with patch
    0007's spin off (PCSX2's `WAIT_SPIN_MICROSECONDS=0`), 2.05% less than
    with it in all ten rounds, and 1.1% longer than 0.12, both
    inconclusive by ADR 0095's rule. Drawn with Vulkan, the spin cost
    nothing that could be measured (0.7% less time with it,
    inconclusive); kept as it is, at their "Keep it as it is
    (Recommended)".
  - **A wrong statement corrected:** the records and the notes said the
    GS thread spins as PCSX2's does for its own queue; PCSX2's GS thread
    sleeps at once, and only its software renderer's job queue spins.
    Corrected in the records, and in the published notes with a sentence
    on Jak and Daxter added, at their "Yes to all".
- [ADR 0097](0097-less-processor-time-for-vu0-and-the-iop-during-compiled-play-in-five-games.md):
  the maintainer's request, two blocks of text sent as they were: "Reduce
  the processor time PS2Native spends running the PS2's first vector unit
  (VU0) and I/O processor (IOP) during compiled gameplay. Pursue savings
  even when the game already keeps the console's pace", in Ratchet & Clank
  2, Jak II, Jak 3, Gran Turismo 3 and Killzone, each reported on its own,
  each change checked on its own and together, Killzone's first right turn
  before its fight is compiled to keep 0.13's gains. Profiles grouped over
  every block; six candidates made, two kept: VU0's clamp mode compiled
  into a folder's code (`vu0-clamp=` in make.txt, `ps2n-recomp
  --vu0-clamp`, each mode's code in an inline namespace of its own in
  `ops_vu0.h`; a block made for another mode than the machine's runs
  interpreted; the module version stays 9), and the IOP's module linked in
  the order a folder's sessions ran its blocks, most first
  (`iop-functions-ran.txt`). Dropped: VU0's provider made shorter, the
  flags' closed form, VU0's flags and P and Q read and written whole, and
  the IOP's guess. Every test on both systems passing (1,802 in each
  development tree, 1,884 and 1,883 in a release's), none skipped; with
  both, all six scenes the same at every event test. Timed in turns, the
  four builds on one runtime: at each game's pace, ten rounds, both 1.0 to
  2.7% less of the CPU thread in every game, no more late frames, the
  turn's gain kept; uncapped, 2.75 to 4.0% less in four games, Gran Turismo
  3 inconclusive. At the maintainer's "Trim to ~3 hours (Recommended)" of
  2026-12-23, Ratchet & Clank 2's and Jak 3's uncapped rounds left at four.
  Their answers the same day, "1. Yes 2. Yes 3. Not now 4. Yes 5. Yes
  6. Yes 7. With the release 8. After the release": both changes kept; the
  VU thread's savings found along the way not taken up now; committed and
  pushed; 0.14 made with them (ADR 0099); their game folders given it with
  the release; the copies deleted after it.
- [ADR 0098](0098-the-website-shows-tested-games-and-setup.md) · On 2026-12-21
  the maintainer asked for the website changes from the review. The page
  now leads with setup, a searchable list of tested games and the downloads.
  Current replay times and their limits are visible together. The older
  charts and technical explanations remain available on the same page.
- [ADR 0099](0099-0-14-is-released.md): the maintainer's "6. Yes" of
  2026-12-23 to "Release it as 0.14?", among ADR 0097's questions, with
  "7. With the release" for their game folders and "8. After the release"
  for the copies.
  - **0.14** is ADR 0097 for users: VU0's clamp mode compiled into a
    folder's code, and the IOP's module linked in the order its sessions
    ran it. What a game's compiled code is made from changed: a folder
    brought up to date compiles all its EE code again.
  - **Made as 0.13 was,** as far as a draft whose notes the maintainer
    reads first; published only at their word. The timed copies counted
    again and given the IOP's order from a session of their own.
  - **Made, timed and published:** every test passing in both release
    trees, none skipped or disabled (1,884 and 1,883); each download's
    wizard made Jak and Daxter, and the maintainer's session ran whole from
    that folder as itself; against stock PCSX2 v2.9.198 with its VU thread
    on, Jak and Daxter 0.91, Gran Turismo 3 0.97, Agent Under Fire 0.76,
    Killzone 0.92, under WSL 2 Jak and Daxter 0.92. Published on 2026-12-23
    at the maintainer's "1. Yes", the tag `v0.14` on `ccda2ad`; their
    PS2Native folders made again from it and their eleven game folders given
    it, each compiling its EE code again; 0.13's release files and ADR
    0097's copies deleted, their logs kept ("2. Yes"); the records, the
    website and the README committed and pushed ("3. Yes").
  - **Found while it was made:** a new game's opening gives the IOP no
    order, its IOP code being interpreted then (the notes corrected before
    the draft); Agent Under Fire, like Killzone, boots in PCSX2's default
    VU0 mode, its boot's 102 blocks holding a VU0 instruction run
    interpreted until its executable starts.
- [ADR 0100](0100-ps2native-brings-itself-up-to-date.md): the maintainer's
  question of 2026-12-23, "Should we add on-the-fly upgrades for both the
  runtime and the wizard?", and their "1. Yes 2. Each time it opens. 3. Yes."
  to the session's proposal: the wizard does it, games too, and a game's own
  programs never go online.
  - **For its user:** each time the wizard opens it asks GitHub for the list
    of releases (a setting switches that off) and says when a newer one is
    out. Install fetches it, holds it to GitHub's SHA-256 and unpacks it;
    PS2Native's next start puts it in place, all of it or none, and puts the
    earlier one back where the new wizard does not come up. Then the games
    they know are offered, and compiled there and then. Games, saves,
    settings and patches are not touched.
  - **The session's choices:** `version.txt` and the `update` folder,
    PS2Native's own by a file in it; the launcher that changes names, the
    moves written down first, and taken back by the next start for as long as
    the newer one's window has not come up; nothing moved while a program of
    the folder runs, one start at a time, and nothing started from parts of
    both; a PS2Native unpacked over the folder by hand meanwhile stays whole;
    the games' window opened once after an update (ADR 0048's session
    had none open by itself), its added folders remembered; the release
    scripts' part `update`.
  - **Corrected along the way, in every release so far:** a game's
    `toolchain` that its user had linked to a shared one was emptied through
    the link on Windows, and written over on Linux, where the game was made
    again or brought up to date; and on Linux a game that could not be played
    ended without a word, where what had started it ignores how its programs
    end.
  - **What a release keeps from now on,** for the earlier PS2Natives that
    install it: its tag, its files' names, what is at their root,
    `version.txt`, the `update` folder's files. 0.14 and earlier look for
    nothing: 0.15, the first with this, is fetched by hand.
  - **Their answers to the checks,** "1. Yes 2. Yes 3. Yes": committed and
    pushed; 0.15 made with it as far as a draft, without timings against stock
    PCSX2 (ADR 0101); the trial's copies deleted once 0.15 was published, their
    scripts and logs kept.
- [ADR 0101](0101-0-15-is-released.md): the maintainer's "2. Yes" of
  2026-12-23 to "Make 0.15 with it?", among the questions put with ADR 0100's
  checks, with "3. Yes" to deleting the trial's copies once it is published.
  - **0.15** is ADR 0100 for users. Nothing that runs a game changed since
    0.14: a game made by 0.14 has nothing to compile when it is brought up to
    date. 0.14 and earlier look for nothing, so it is fetched by hand once more.
  - **Made without timings against stock PCSX2,** as the question said, and
    with 0.14's profile of play, the runtime being 0.14's function for function;
    as far as a draft whose notes the maintainer reads first.
  - **Made and published:** every test passing in both release trees, none
    skipped or disabled (1,884 and 1,883); each download's wizard made Jak and
    Daxter, the maintainer's session ran whole from that folder as itself, and
    each, said to be an earlier version, brought itself up to date with itself.
    Published on 2026-12-24 at the maintainer's "1. Yes", the tag `v0.15` on
    `ed65680`; right after, a PS2Native found it in GitHub's own list, fetched it
    and put it in place, on both systems.
  - **After it:** their PS2Native folders made again from it and their eleven
    game folders given it, nothing to compile in any ("2. Yes"); 0.14's release
    files ("3. Yes, keep the logs") and ADR 0100's copies deleted, their logs
    kept; the records, the website and the README committed and pushed ("4. Yes").
- [ADR 0102](0102-what-a-game-meets-for-the-first-time-is-compiled-while-it-is-played.md):
  the maintainer's "What should we improve next? ... Gameplay performance
  should be a priority over compile speed." of 2026-12-24, their "Ok let's
  work on it." to the session's proposal, and their own turn of it: "keep the
  same behavior (alert ..., "compile now" menu option ...) but, during
  gameplay, compile the code making sure it doesn't affect gameplay (compile
  slower if needed)? Maybe we would also need to improve the interpreter
  performance?"
  - **For a player:** code a game meets for the first time is compiled while
    they play, on processors the game does without, and put in use by itself
    a second to half a minute later, between two frames. The notice and the
    menu's "Compile new code" are as they were, and so is the compile after
    the session. ADR 0037's and ADR 0082's "never while it plays" are changed
    for a compile that costs the play nothing, and for no other.
  - **How:** the runtime gives what it met since it was last asked, the
    folder's own `ps2n-remake --more` compiles that alone at idle priority
    into modules of its own, and their images are put in use beside those
    there are: nothing replaced, the run the run it would have been. No
    compiler in the game's process; the module version stays 9.
  - **Measured** on the development computer, sessions run again from a new
    player's folder at the console's pace: Ratchet & Clank 2's first level
    13.75 late frames where 479.5, and no more than a folder that had it all
    compiled (18.75); its recorded session of 66 minutes 944 where 8,057, half
    the CPU thread's time. Killzone and Jak 3 keep their pace either way, with
    5% and 3% less of the CPU thread. No late frame at any of 78 takings and
    puttings in use (under a millisecond each); with nothing new, the same as
    0.15's runtime. A compile's load costs the game's threads 1 to 6% of
    processor time while it runs, a late frame only where the game is at its
    limit. On the efficiency cores alone, a slower computer's stand-in, a
    level's code is not compiled in two minutes.
  - **The interpreters:** no work on them. While a level is interpreted 86%
    of the game thread's time is theirs, spread over every step; what counts
    is how long code stays interpreted, and a fifth of a level's code is four
    fifths of its time: the hottest code first, which is the step after.
  - **Checked:** the same run with it and without at every event test in six
    games, one of them on Linux too; with the menu's compile in between; with
    a compile that fails; what a session leaves compiles to the same code; a
    new kind of test, `images-added`. Read by a second reviewer, whose ten
    points were corrected, and three searches that grew with a session's
    compiles with them, after which the profile of play was counted again.
    Every test passing on both systems, none skipped or disabled (1,883 in
    the development trees, 1,965 and 1,964 in a release's).
  - **The session's choices:** the thresholds and the processors (every
    efficiency core; none on processors with two fast cores and slower ones,
    for now); on by default in a window, no switch in the menu.
  - **The maintainer's answers** (2026-12-24): "1. Yes" to whether it is
    "not affecting gameplay" as they meant it; kept, committed and pushed;
    a release with it "Not yet"; their folders given the commit's programs
    now ("Now, from the commit"); the step after it, the hottest code first
    and PCSX2's VU thread giving its plans itself, begun before any release
    ("Start now"); processors with two fast cores and slower ones left
    without it until one is measured.
- [ADR 0103](0103-the-code-a-game-spends-its-time-in-is-compiled-first.md):
  the step after ADR 0102, at the maintainer's "6. Yes" and "Start now
  (Recommended)" of 2026-12-24. ADR 0102 compiles all a game has met as one
  module, and the game interprets it for as long as that takes: half a
  minute for a level on the development computer, more than two minutes on
  the stand-in for a slower one.
  - **Measured first:** nine tenths of what the EE's interpreter carries out
    of a level's code is 4% of that code (Ratchet & Clank 2's first level:
    485 blocks, 8,211 instructions, of 209,120), known within a second or
    two.
  - **Two compiles where there was one.** First the blocks the interpreter
    spends its time in, with the micro code and the IOP's code met, in use a
    second or two later, again and again while it is worth it; beside it all
    of the EE's code met, as before, whose images take over the blocks
    compiled by themselves when they come. The hot blocks alone were tried
    and are not enough: the CPU thread stayed 8% over "compiled beforehand".
  - **Nothing waits for PCSX2's VU thread any more:** the thread that
    carries VU1 out lists the plans it makes and takes the compiled
    functions brought for it itself. A child process inherits its own
    handles alone. No change to the recompiler or to what a module and the
    runtime share (the module version stays 9).
  - **Measured** against ADR 0102 as committed, in turns: Ratchet & Clank
    2's first level on the development computer, the CPU thread −8.70% ±
    0.78 in the evening and −7.51% ± 0.18 after midnight (what a new level
    costs it over "compiled beforehand" halved, 10.0% where 20.5%); with
    everything on the efficiency cores, the scene 118.2 s where 135.3 s
    (117.6 s compiled beforehand) and 1,275 late frames where 4,083.
    Killzone, whose new code is micro code, the same on both, and Jak 3 on
    the whole computer.
  - **After a level is compiled it seemed to cost 0.9% of the CPU thread**
    against ADR 0102 in Ratchet & Clank 2 (+0.87% ± 0.17 over six rounds;
    nothing in Jak 3), where the level's first 35 s cost a fifth less.
    Looked into (a profile of the CPU thread, the calls one image passes on
    to another, two corrections tried in turns and not kept) and not found.
    **ADR 0104 found it: the build that was timed, not the step.** Over that
    game's whole session of 67 minutes the CPU thread worked 1,200.6 s where
    1,211, with 78 modules put in use and no late frame at any; over an hour
    of Jak 3 nothing grows.
  - **Late frames on the whole computer do not tell the two steps apart**
    (−9.0 ± 8.2 over six rounds, of some 45 in the scene's 6,899 frames).
    The scene compiled beforehand had more than either both times (62 and
    76), where it had 19 on the morning ADR 0102 was timed, and nothing else
    was at work after midnight: why that morning had fewer was not found.
  - **Checked:** the same run with it and without at every event test in
    six games' sessions, one of them on Linux too, with the menu's compile
    in between and with a compile that fails; every test of the four trees,
    none skipped; what a session leaves compiles to the same code; the
    update of a folder tried on copies of three of the maintainer's, and the
    gates from copies whose loaded code is compiled from single blocks. A
    reader given the change found that a hot block cut short where another
    begins could not run from a module of itself alone, that the first
    compile could be held back for 80 s and that the notice could no longer
    be worked out: corrected, with the rest. A second reader, given it as
    it was after that, found nothing against a run and several things about
    speed, an image of all the code that takes a block it cannot carry out
    first among them: left for a step of their own, the documents that said
    otherwise corrected.
  - **Two things the checks found besides.** A session's record lacks the
    block starts of blocks that first ran from code compiled beside the game
    (Ratchet & Clank 2's session: 3,241 of 22,043; with ADR 0102's own
    programs 3,715): ADR 0102's record said that game's was "the same files
    byte for byte", from a run in which nothing compiled beside the game had
    run, and is corrected. And a link of the same objects gives one of two
    `ps2n-host.exe` on the development computer, 124,019 bytes apart: 190 KB
    of functions that run seldom, in another order. A program's SHA-256
    names a link, not its code.
  - **The maintainer's answers** (2026-12-25): "1. Yes" to keeping it,
    committed and pushed, the record of their folders' update to ADR 0102's
    commit as a commit of its own before it; "2. Yes" to their folders being
    given this commit's programs; a release with both steps "Not yet"; "4.
    Yes" to a step of its own for what this one left, the 0.9% first, begun
    the same day.
- [ADR 0104](0104-what-a-level-goes-on-to-meet-is-compiled-too-and-what-else-adr-0103-left.md):
  the step for what ADR 0103 left, at the maintainer's "4. Yes" of
  2026-12-25: the 0.9% that step cost once a level was compiled, its second
  reader's points, two things older than it, and the link that gives one of
  two programs.
  - **The 0.9% is the build, not the step.** The build that was timed for
    ADR 0103, which the maintainer's folders have, is 0.7 to 0.9% slower in
    Ratchet & Clank 2 than six other builds of the same or nearly the same
    source, its own source built again from a second count of the profile
    among them. Two counts of one profile, the same to 99.993%, give other
    instructions in half a dozen stretches of the hot part; the dispatcher's
    (`ps2n::ee::dispatch`), two blocks of three instructions in the other
    order, is the one that build has alone. Moving the whole hot part, the
    same code linked with filler before it, changes nothing that shows.
  - **What a level costs once it is compiled is what it goes on to meet:**
    a few dozen blocks at a time, 0.16 to 0.51% of the EE's cycles, under
    the 1% that was worth a compile, and 1.1 to 1.8% of the CPU thread's
    work wherever it runs. So a lesser measure, a tenth of the first, in
    force only while no compile of all the code runs or is owed, with
    nothing owed after it; and a taking held to the first measure by what
    it holds, which this step's own check in a window found it needed
    (Gran Turismo 3's first minute: a burst of new code that was over
    before the moment to settle had passed).
  - **What is owed stays owed:** a compile of all the code that fails, and
    one that the menu's compile stopped and did not replace, are owed
    again.
  - **The second reader's points:** A3 to A10 corrected, A1 left with its
    size (0.07% of what is interpreted in a settled level), A2 measured (69
    images in use at the end of Ratchet & Clank 2's session of 67 minutes,
    9.3 on a page that has any, and nothing growing).
  - **The link** is the linker's: with a profile it sorts the code by who
    calls whom and writes each piece's place down under its symbol's name
    while walking a table in the order of its own memory, and PCSX2's two
    recompilers each have a `static void recReserve()`. The two programs
    are the same speed. Nothing changed for it.
  - **Measured:** the rule against itself in one binary, Ratchet & Clank
    2's first level: the CPU thread −0.54% ± 0.22 over the scene and −0.70%
    ± 0.27 in its last 45 s (Jak 3 −0.05% ± 0.04; with a compile of all the
    code owed after it −0.14% ± 0.22, so none is). This step's build against
    the commit's, which their folders have: −0.75% ± 0.20 over a new level
    and −0.82% ± 0.25 compiled beforehand; with everything on the
    efficiency cores the level 118.3 s where 118.8; Killzone +0.22% ± 0.32.
    That game's whole session of 67 minutes, alone: 1,196.1 s of the CPU
    thread where 1,200.6, the last five minutes as the first, 19 takings by
    the lesser measure; an hour of Jak 3 −0.11%, nothing growing.
  - **Checked:** the same run with it and without at every event test in
    six games' sessions, one of them on Linux too; with the menu's compile
    in between, in Killzone and now in Jak 3; with a compile that fails,
    Killzone's first and now a compile of all the code in Jak 3; from
    copies whose loaded code is compiled from single blocks; every test of
    the four trees, none skipped (1,965 and 1,883 on Windows, 1,964 and
    1,883 inside WSL); what a session leaves compiles to the same code; the
    update of a folder on copies of three of the maintainer's; in a window.
    Read by another twice, each reader's points corrected; the check in a
    window found the burst after both.
  - **The maintainer's answers** (2026-12-26): "1. Yes" to keeping it,
    committed and pushed, the record of their folders' update to ADR 0103's
    commit as a commit of its own before it; "2. Yes" to their folders being
    given this commit's programs; a release with the three steps "Not yet";
    and to what comes after (the session recommended measuring the vector
    units' run in Ratchet & Clank 2, and holding the dispatcher where it is
    fast) "Hold it for now": nothing is begun.
- [ADR 0105](0105-the-games-never-tried-made-and-run-and-what-they-showed-corrected.md):
  the maintainer's "Start on the 33 untried games" (2026-12-26), to the
  session's recommendation when they asked what to do next.
  - **31 of the library's games PS2Native had never run** (the other two are
    zipped) made by its own wizard, every default accepted, and run for
    their first 9,000 frames as a new player's first session, on scripted
    presses; that session then run again against stock PCSX2. All 31 were
    made and ran to the last frame; 22 kept the console's pace throughout,
    9 had one or two slow moments at a load. 16 reached play, 8 a menu, 4
    the memory card's question, 3 a film: whether any can be played to its
    end is not known.
  - **Held to stock PCSX2** at every sync point, 26 are the same in
    everything, and the other five were traced: one is PCSX2's software
    renderer on several threads, two are instructions where PS2Native
    follows the console (Dog's Life's `abs.s`, Need for Speed –
    Underground 2's `div` of two constants), and two are the next point.
  - **PCSX2's unpack routines** for data that runs past the end of a vector
    unit's memory take a zero from `xmm15` without clearing it. PCSX2's
    recompiler seldom comes to that register; compiled code leaves the
    game's numbers there. It changes the last word of vectors in both Tony
    Hawk games. The correction is PS2Native's eighth change to PCSX2's code
    and the third that alters a result, with a check in the host's
    self-test: with it both games' sessions are the same at every sync
    point.
  - **`ps2n-recomp` cuts a function that is too long in code it follows
    too:** Pro Evolution Soccer 2014's opening runs through 11 MB of nops,
    which made one function of 2.75 million instructions and a compile of
    nine minutes. Made in 139 s where 643.
  - **With the compile beside the game** all 31 are the stock run too, none of
    its 152 compiles failed. **Against stock PCSX2's time,** nothing held
    back: median 1.01, 0.70 to 1.15, as a folder is before its first session
    of three minutes; the eight slowest compiled for how they are played, as
    a folder is after it, 1.00 where 1.06 (Max Payne 2, in the FPU's mode
    Full, 1.13).
  - **The maintainer's answers** (2026-12-26): "1. Yes" to keeping it,
    committed and pushed, the record of their folders' update to ADR 0104's
    commit as a commit of its own before it; "2. Yes" to the change to
    PCSX2's code; "3. Yes" to the notice of new code only where at least
    0.1% of the work is new code, which came up in 7 of the first sessions
    with next to none; "4. Yes" to formatted memory cards in a new game's
    folder; "5. Yes" to one sentence on the website and in the README; "6.
    Sure" to unpacking the two zipped games, trying them and deleting the
    copies; and to what comes after "c", the FPU's mode Full, where the
    session had recommended taking the other 15 games into play.
  - **Done after the commits, at those answers:** the notice's least share
    (two games that had shown it for next to nothing no longer do, two with
    much new micro code still do); formatted cards written by the wizard,
    held to one a game formatted; and the two zipped games, Need for Speed –
    Underground and Silent Hill – Origins, made and run as the 31 were.
    Silent Hill – Origins is the stock run in everything, the other but for
    HI at 6 sync points, its cause known.
- [ADR 0106](0106-a-programs-waits-pass-at-once-wherever-an-event-test-finds-them.md):
  the maintainer's "7. c" (2026-12-26) to what comes after ADR 0105, the FPU's
  mode Full made faster for Max Payne 2. Measured first, the session's reason
  for it was wrong, and the step went after what is slow there.
  - **The FPU's arithmetic is 2.8% of that game's play; one loop that only
    waits is 26.6%.** Each time round it calls a function through a pointer, so
    that neither PCSX2's rule for such loops nor ADR 0075's takes it.
  - **At the end of an event test the runtime carries one time round out
    ahead** and keeps nothing of it. Where every register comes back as it was,
    only what memory held was stored, and only what an event alone changes was
    read, all the times round that end short of the next event pass at once:
    the same run, at every event test. In compiled code of any version, in code
    not compiled yet, in the BIOS's; nothing is compiled again, and the module
    version stays 9.
  - **A wait is looked at once, and then known again** at its place by what it
    goes by: registers, memory, registers of the machine, the blocks. The
    version that looked each time had passed every check when the timing of
    twenty sessions showed nine of them slower, by up to 14%: a look can take
    longer than the wait.
  - **In 18 of the 33 games of ADR 0105 at least 1% of the EE's cycles go by in
    such loops, and in 12 more than half,** up to 82% (Pro Evolution Soccer
    2014). In the maintainer's own games, as they are played, it is 8% in SSX
    Tricky, 3% in Agent Under Fire and about 1% or less in the others.
  - **Measured,** one program with the look ahead on and off, twenty sessions
    as fast as they go: ten take 12 to 55% less time (Max Payne 2's menu 55%,
    its play 21%, Pro Evolution Soccer 2014 43%, Black 37%), six 2 to 6%, four
    the same; against stock PCSX2 a median of 0.91 times its time where 0.98,
    one of the twenty slower than it where eight were. The maintainer's games
    take the time they took.
  - **Waits for PCSX2's VU thread are left alone:** in a program that thread
    has lately told of a packet's SIGNAL, FINISH or LABEL, for as long as it
    has work. Found with games run as they are played: every comparison has VU1
    on the EE's thread, and passed while both Tony Hawk games lost pictures. A
    second reader then found that the rule missed what comes while the EE's
    thread sleeps at the end of a frame, and that the loops compiled code lets
    pass by itself had never asked, in any release (a loop that reads the GS's
    status since 0.7, ADR 0075); both corrected, the second with nothing
    compiled again. No game tried is known to have lost a picture by it. With a
    network adapter or a hard disk switched on no wait is let pass.
  - **Where there is nothing to find it rests:** each wait let pass pays for
    the places of the 32 event tests after it to be looked up, and with nothing
    left it looks at 64 of up to 65,536. The first version cost Finding Nemo
    3.75%.
  - **Checked:** 35 sessions of the 33 games and four of the maintainer's, with
    it at every event test and without, the registers folded at every event
    test: the same run; the 33 again at the console's pace with the compile
    beside them: the stock run; all of them as games are played; every test of
    the four trees, with two new programs, one of thirty-four waits and fifteen
    loops that are none; the 176 million waits known again in the 35 sessions,
    each looked at as well; and the rule made wrong in forty-nine places,
    forty-seven of them caught by the tests and two that no run can tell.
  - **Not kept:** more forms of loop recognised when a game is compiled, each a
    rule of its own, every game to be compiled again, and callbacks out of
    reach. Nor the flags of the mode Full kept in local variables: under 1%,
    not to be told from nothing.
  - **The maintainer's answers** (2026-12-27): "1. Yes" to keeping it; "2. Yes,
    with the release" to their game folders; "3. a)" to what comes next:
    release 0.16, with the five steps made since 0.15 (ADR 0107), before the I/O
    processor's code and the 15 games not taken into play; "5. Yes" to
    committing it to `main` in two commits, what they had answered to ADR 0105's
    questions first, and pushing them.
- [ADR 0107](0107-0-16-is-released.md): the maintainer's "3. a)" of 2026-12-27
  to what comes next after ADR 0106, a release with the five steps made since
  0.15, with "2. Yes, with the release" for their game folders.
  - **0.16** is ADR 0102 to 0106 for users: a game compiles what it meets for
    the first time while it is played, a program's waits pass at once, what 33
    games never tried showed is corrected, and a new game has formatted memory
    cards. A game made by 0.15 has nothing to compile when it is brought up to
    date. It is the first version a PS2Native finds by itself.
  - **Made as 0.14 was,** as far as a draft whose notes the maintainer reads
    first; published only at their word. On Windows the runtime is built with
    ADR 0106's own profile of play, so that it is the program timed and checked
    there; inside WSL the profile is counted again. Timed in turns with 0.15's
    runtime as well as with stock PCSX2.
  - **Made and published:** the runtime on Windows is ADR 0106's program,
    instruction for instruction; every test passed in the trees the downloads
    are made from, none skipped (2,059 and 2,058); 0.15's own PS2Native brought
    itself and its game up to date with each download; the four games take
    0.15's time, and 0.90, 0.97, 0.75 and 0.92 times stock PCSX2's with its VU
    thread on (0.93 under WSL 2). Published on 2026-12-27 from its draft, at the
    maintainer's "1. Yes", before a person had played with anything new in it.
  - **After it:** 0.15's PS2Native found it on GitHub, fetched it and put it in
    place, on both systems; their PS2Native folders and eleven game folders have
    it, nothing compiled in any; 0.15's release files deleted, their logs kept
    ("2. Yes"); the records committed and pushed, the website and the README
    moved to it ("3. Yes").
- [ADR 0108](0108-after-0-16-the-new-games-taken-into-play-the-checks-made-permanent-the-io-processor-measured.md):
  the maintainer's "a), b) and c) also the five small faults" of 2026-12-30, of
  four things put to them after 0.16.
  - **a) The games in play:** the 31 of ADR 0105 whose discs are not zipped,
    made anew by 0.16's download, each taken into play by a list of presses
    (`tests/games/<key>/play.pad`) and played in a window as a player has it.
    None fell under the console's pace in play; each is the same run with and
    without the compile beside it, and the stock run in place, time, pictures
    and sound, the registers too in 25 and in six by causes traced and listed.
    One was new: PCSX2's recompiler leaves VU0's accumulator clamped after a
    `VMADDw` in a block that wrote it. Listed, not followed.
  - **b) The checks made permanent:** `scripts\windows\play-games.ps1`, with
    verdicts, which a release's part `played` runs on its download, and a test
    that compiles beside a running program. The check with PCSX2's VU thread
    fails the program that had ADR 0106's fault, and is not run where the
    computer is busy with other work: beside five other runs that program
    passed in three of four sessions.
  - **c) The I/O processor:** measured first. What it only waits in is 1.6% of
    the CPU thread's work at the most: next to nothing to take, nothing
    proposed.
  - **The five small faults** corrected; the toolchain's sources written with
    one kind of line ends, so that every game on Windows looks at each of its
    files once at its next update, and compiles none.
  - **What went wrong on the way,** said in the record: the computer's disk
    full for a minute or two, twice; copies of game folders holding the BIOS
    images as files of their own; the VU thread's check first tried beside
    other work; a game listed for one difference in its registers passing
    with another.
  - **The maintainer's answers** (2026-12-31): "1. Yes" and "3. Yes" to
    committing it to `main` and pushing it; "4. Leave it" to VU0's
    accumulator, which stays as PS2Native has it, and listed; "5. Yes" to no
    release for it, their folders as they are until the next one; "6. Sure"
    to the two zipped games unpacked into the build tree again, which are
    then taken into play as the 31 were; "7. Yes" to the BIOS images that
    earlier steps' folders held as files of their own made links again
    (828 of them; none is left); "8. Yes" to the disk (ADR 0105's folders
    deleted but for two, 97 GB given back; the sessions ADR 0106's timings
    were made on went with them); "9. Agreed" to what comes next: what the
    eleven games that take longer than stock PCSX2 in play spend the
    difference in, the I/O processor's compiled code first (ADR 0109).
- [ADR 0109](0109-what-the-games-slower-than-stock-pcsx2-in-play-spend-the-difference-in.md):
  the maintainer's "9. Agreed" of 2026-12-31 to what comes after ADR 0108:
  find where the eleven games that took more than 1.02 times stock PCSX2's
  time in play lose it, the I/O processor's compiled code first.
  - **It is the CPU thread, and in it the EE's compiled code,** which took 13
    to 27% more time than the code PCSX2's EE recompiler makes of the same
    instructions (each session's play profiled on both sides). The I/O
    processor's, with what runs it, takes 9 to 22% more than PCSX2's IOP
    recompiler in ten of them: real, and not the most of it.
  - **Why: ADR 0108 had timed folders without their counts of play.** Its
    part `after` ran the compile a launcher runs before a start, which never
    counts; a player's folder has its counts from the second start on (ADR
    0045). With them eight of the eleven take less time than stock PCSX2,
    and the 31 a median of 0.91 times its time in play where ADR 0108 gave
    0.97; two take more than 1.02 where it gave eleven. The part `after`
    compiles as a player's folder does now, and ADR 0108 is marked.
  - **What is counted is a session's first three minutes, and in 9 of the 31
    sessions play begins later.** Counted over the whole session, as a
    trial, Shattered Memories (1.05 with its counts) comes to 0.99, and five
    of thirteen such sessions tried gain 2.4 to 5.5 hundredths. Up to the
    first ten minutes are counted now: 3.5% less time in the play of eight
    such games on sessions the counts never saw, 1.7% in one of three of the
    maintainer's own, one to six minutes more to wait, once for a game. Kept
    at the maintainer's word: the number is theirs (ADR 0045, ADR 0047).
  - **Dog's Life makes 19,000 system calls a frame,** and each made every
    compiled frame return. The kernel's handler of a system call is run now
    where compiled code made the call, which then goes on in place
    (`ps2n-host -syscalls-in-place`): the same run, 1 to 3% less time in the
    five games with most system calls, every test of the four trees passed
    with it. Kept at the maintainer's word.
  - **The I/O processor's code** costs 1.6 to 3.3% of a session in five of
    six games. A trial that took a fifth of its instructions away gave 0.8%
    and is not kept: the samples point to the jumps from one block to the
    next.
  - **What is left in the game's own code,** function against function: three
    quarters of it in functions that ran seldom or never in what was counted.
    Two cheaper remedies than counting longer give nothing; code compiled for
    AVX2 gives 0.6%. Main memory reached without the table of addresses gives
    0.6 to 3.6% of play in three games and costs Jak and Daxter's session
    1.0%, where Phase 3 had found it slower too; it would be a new version of
    the modules, and is not recommended as it stands.
    Primal spends a ninth of its CPU thread's work going round its own
    scheduler with nothing to run, and two of the 33 games wait for a clock;
    ADR 0106's look ahead leaves all three. None of it was done in this step.
  - **The two zipped games** of ADR 0108 are taken into play at the
    maintainer's "6. Sure": every part passes in both; Silent Hill – Origins'
    play takes 0.58 times stock's time, Need for Speed – Underground's 0.90.
  - **What went wrong,** said in the record: ADR 0108's timing; a deletion
    asked for without saying what would be lost with it; three causes named
    before they were measured, all three wrong; the computer's restore points
    lost to the disk room a record of sync points takes.
  - **The maintainer's answers** (2027-01-02): "1. Yes" and "2. Yes" to both
    changes; "3. Yes" and "5. Yes" to committing the step to `main` and
    pushing it; "6. Yes" to no release for it by itself, their folders as
    they are until the next one; "7. Sure" to what comes next: Primal's wait
    let pass at once by the look ahead, the runtime alone (ADR 0110), then a
    release with everything made since 0.16.
