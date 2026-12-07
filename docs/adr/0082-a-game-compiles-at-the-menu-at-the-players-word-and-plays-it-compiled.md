# ADR 0082: A game compiles what a session met at the menu, at the player's word, and plays it compiled

- Date: 2026-12-07
- Status: accepted (the maintainer's words, and their approval of the step's
  plan, below). It changes decision 3 of
  [ADR 0043](0043-a-speed-step-compiled-code-against-pcsx2-and-faster-interpreters.md).
  Built and checked; committed and pushed, and given to the maintainer's
  folders, at their word; in no release.

## Context

- **When code a session meets is compiled.** After the session, in a window of
  the game's own, and before the next start whatever is left (ADR 0040). A game
  does not play while it compiles (ADR 0037). ADR 0043's third decision kept it
  so: "Code a session meets is still compiled after the session or before the
  next start (ADR 0040), never while the game plays." Asked on 2026-11-20 between
  faster interpreters and "compiling what a session meets while it plays and
  loading it into the running game", the maintainer chose the interpreters.
- **A first session now** (ADR 0080, 0.9): on the development computer, with
  PCSX2's VU thread on, every first session of the four timed games keeps the
  console's pace, even in a folder made from the disc alone, without the
  opening: none of their stretches of 300 frames falls behind it. With VU1 on
  the CPU thread, 19 of Jak and Daxter's 28 stretches do, 2 of Killzone's 31 and
  1 of Gran Turismo 3's 29. No first session has been timed on a slower
  computer.
- **Compiled code taking over mid-run changes nothing of the run.** Time is
  counted by the blocks PCSX2's recompiler would have formed, whatever carries
  them out (ADR 0011). The EE's provider already puts compiled code in use
  while a game runs: an executable's at its entry point, and an executable the
  game loads itself when memory holds its code (`AdoptLoaded`). It leaves the
  frames of the code no longer in use, which is always safe. The vector units'
  and the IOP's providers give the blocks they have met the compiled code there
  is, whenever they are given another list of it (`SetImages`).

## Decision

The maintainer's words, on 2026-12-07:

> How hard would it be to allow compilation during gameplay? Is it feasible? I
> don't want compilation while playing because that could affect performance.
> But if when the player pauses (our pause menu), if there's a pending
> compilation, allow the user to compile the game and then return to the game,
> running on compiled code. So it's pseudo on-demmand compilation. Would this be
> possible?

The session answered that it is possible, as medium work, most of it checks:
the runtime already puts compiled code in use mid-run, and a game's folder
already compiles only what is new, in seconds. What is new is writing down what
the session met when the player asks, the folder's compile run without its own
window with its progress in the menu, and the new modules loaded beside those
in use. On the development computer it would show little, since first sessions
already keep the console's pace there; it gains on slower computers, and where
new places in a game bring much new code. It put a plan to them, which they
approved the same day, without words of their own.

How the words are read:

- **The game compiles at the menu, at the player's word, and never while it
  plays.** The menu over the game (ADR 0060) offers to compile what the session
  met that is not compiled yet; the game waits in the menu while it compiles, as
  it waits there now (ADR 0037 holds).
- **What it compiled is loaded into the running game,** and the session goes on
  with it. That changes ADR 0043's third decision, which kept the compile to
  after a session and before a start. Those two stay as they are (ADR 0040).
- **No compiler of PS2 code is in the game's process** (ADR 0003, ADR 0006):
  the compile is the folder's own, `ps2n-remake` with the folder's toolchain
  (ADR 0034), as between sessions. What is new is that its modules are loaded
  into the running game.
- **A session in which the player compiled at the menu runs again as itself:**
  the record of the blocks PCSX2 would have formed is kept as it is, and the
  run is checked at every fingerprint.
- **Proof first:** the runs stay the same where the modules are loaded again
  partway through a session, before the menu is built. If they do not, and the
  cause is not found, the session stops and says so.

The session's choices, for the maintainer to decide otherwise:

- **In the menu:** "Compile new code" under Resume, only when the session has
  met code that is not compiled yet. Its line: "Code met for the first time
  runs slower until it is compiled. Compile it now, while the game waits?"
- **While it compiles:** a bar and what it compiles; Cancel, or Esc, stops it,
  what it compiled kept for the next compile, as Later does. Quit, or the
  window's close button and its question, stops the compile first.
- **When it is done:** "Compiled: the game runs it at full speed from now on.",
  with Resume reached first. **When it fails:** the menu says so, and that the
  game compiles it when it is closed; the game goes on as it was.
- **The notice over the picture** (ADR 0035, ADR 0055) gets a second line that
  says so: "It may be slower now. Press Esc to compile it, or PS2Native compiles
  it when you close the game."
- **Where:** in a game's window, where the runtime is in a game's folder that can
  compile (its `ps2n-remake` and `make.txt` beside it), on both systems. The
  compile runs at the priority the game runs at, on every processor, as the
  compile after a session does.
- **What it compiles from:** a record of its own, `captures\paused-<time>`,
  the five files a session writes, which the folder's merge takes as it takes
  the opening's. Not the session's own folder: a session merged once is not
  merged again, and its whole record, written when it ends, would be left out.
- **The session's own record stays whole:** what it wrote down at its end
  includes what was compiled at the menu.
- **The modules loaded at the menu** come from `work\next-<time>`, which the
  launcher puts in place at the next start as before. Those in use before stay
  loaded until the game ends.

## The proof (2026-12-07)

Before the menu was built, modules were put in the place of those in use
partway through a session, at a frame (`ps2n-host -swap-modules`), on copies of
Jak and Daxter's and Gran Turismo 3's folders made from the disc alone: the
modules of a copy that had compiled the session's code, put in place at frame
1,800 and at frame 5,400, VU1 on PCSX2's VU thread and on the CPU thread.
docs/app-log.md, "Compiling at the menu (ADR 0082)", has the detail.

- **Every run was the session at every fingerprint,** 18 of 18: Jak and
  Daxter's 167, Gran Turismo 3's 173.
- **After the swap nothing was interpreted,** stretch by stretch. With the VU
  thread on, Jak and Daxter's session took 36.5 s with the swap at frame 1,800,
  where 88.2 s without and 31.7 s compiled from the start; Gran Turismo 3's 19.9
  s, where 48.3 and 18.9.
- **Windows loads a second set of modules of the same names** from another folder
  as modules of their own.

## Built and checked (2026-12-07)

docs/app-log.md, "Compiling at the menu (ADR 0082)", has the detail.

- **Built:** the menu's item and page (`host/menu.cpp`), what runs the compile
  and puts its modules in place (`host/compile_at_menu.cpp`,
  `host/child_process.cpp`, `SwapGameModules` in `host/main.cpp`), the folder's
  compile without a window (`ps2n-remake --paused`), the merge taking
  `captures\paused-*`, the runtime's `ee::ReplaceImagesInUse`, and a test of a
  new kind in the trees that make modules (`modules-swapped`).
- **Compiling at the menu, on the four timed games** (without a window, at a
  frame, `-compile-at`): every session at every fingerprint, 32 runs of 32,
  compiling at frame 1,800, at 5,400 and at both, with PCSX2's VU thread and
  without. A first compile took 11 s (Gran Turismo 3) to 61 s (Killzone),
  what the compile of a game's opening takes; a second in the same session 4 to
  12 s. Jak and Daxter's session took 61.6 s with a compile at frame 1,800 (23.1
  s of it compiling), where 87.6 s without; the other three meet more of their
  code later, and gained less in this session. The compile after the session took
  only what came after, and the session then ran with nothing interpreted.
- **When it goes wrong:** the compiler taken away, the compile stopped, a module
  that cannot be loaded: each time the game went on as it was, the session at
  every fingerprint, no box of Windows' shown, no modules left marked ready.
- **In a window** (the hidden desktop, keys sent): offered, compiling, compiled,
  then Reboot: the game started again on the modules compiled at the menu, and
  the session written down, run again without compiling, was the session at
  every fingerprint; cancelled with Esc, offered again, and the window closed
  while it compiled: the compile stopped first, what it had compiled kept for
  the next start. Two faults of the menu's were found there and put right: the
  page of a compile that had ended took no focus, and a cancelled compile's page
  stayed when the player came back to compile again.
- **Every test passes,** none skipped: on Windows 1,440 in the development tree
  and 1,501 in the tree that makes modules, where 13 are disabled (0.9's twelve,
  and the new kind's run of the program whose comparisons are unsteady with
  link-time optimization); inside WSL 2, 1,440 and 1,500, the same 13 disabled.
  The 72 `modules-swapped` tests on each system hold a program's run with its
  modules put in place halfway to the run without, at every event test.
- **On Linux, inside WSL 2 (Ubuntu 22.04):** a folder made by the Linux folder's
  wizard compiled Jak and Daxter's session at the menu at frame 1,800 in 22.0 s,
  and the run was the session at every fingerprint: 64.1 s, where 141.7 s
  without.

## Put to the maintainer (2026-12-07)

Four questions, each with a recommendation. Their answers, the same day, were
the options they chose:

1. Commit and push it?

   > Commit and push (Recommended)

2. Give their own game folders these programs now, so that they can try the
   menu's "Compile new code" themselves?

   > Now, to try it (Recommended)

3. Make a release with it (0.10)?

   > After you've tried it (Recommended)

4. Delete the step's measurement copies, about 29 GB on Windows and 2.4 GB
   inside WSL?

   > Yes, delete them (Recommended)

How they are read:

- **Committed and pushed,** with these records.
- **Their folders:** their PS2Native folders made again from the commit
  (`build\kit`, and inside WSL `build/PS2Native`), their games kept, and their
  eight game folders given its programs by their PS2Native folder's wizard, as
  docs/development.md says ("The maintainer's game folders brought up to
  date"). Nothing of a game is compiled again: the compiled code and the module
  version are as they were.
- **No release now:** one when they say, after they have tried it.
- **The copies deleted** after the commit: the game folders and run folders the
  checks made (`build\measure\pause82`, `pause82b`, the runs' folders in the
  build trees, inside WSL `build/measure/pause82-linux`); their logs, scripts
  and pictures kept.

## Done the same day

- **The commit:** `cee3508`, pushed.
- **Their folders** (`scripts\windows\update-games.ps1`, `update-games.sh`
  inside WSL): their PS2Native folders made again from the commit, their
  licences naming it; their ten game folders given its programs, two of them
  made by the maintainer that day with 0.9's wizard (Jak 3 and Silent Hill 2 –
  Director's Cut). Nothing was compiled; Primal's compile after its session of
  that morning, waiting, was put in place as its next start would have. The
  start of a session of each of the six that have one, run again with the new
  programs, was the session at 18 of 18 fingerprints; the wizard asked again
  changed nothing; no memory card changed. Inside WSL the PS2Native folder
  alone, which has no game.
- **The copies deleted:** on Windows 62 folders, 28.9 GB (the PS2Native folders,
  games and copies of `build\measure\pause82` and `pause82b`, and the runs'
  folders); inside WSL `build/measure/pause82-linux`'s, 2.4 GB, its links
  removed as links. No link was among them on Windows. The logs, scripts, pace
  records and pictures are kept.
