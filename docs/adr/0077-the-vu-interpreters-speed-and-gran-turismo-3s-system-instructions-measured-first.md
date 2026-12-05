# ADR 0077: The vector units' interpreter's speed, and Gran Turismo 3's system instructions and dispatcher, measured first

- Date: 2026-12-04
- Status: accepted (the maintainer's words, below). Put to them on 2026-12-05 and,
  at their word, committed and pushed; in no release yet (their answers, at the
  end).

## Context

- **0.7's first sessions on Windows take about 5% longer than 0.6's**
  ([ADR 0076](0076-0-7-is-released.md)): Jak and Daxter's session whole, as a
  first session, 208.4 s against 198.7 s. All of the difference is in the
  vector units' interpreter (`InterpretBlock`, almost half of a first
  session), whose machine code is 0.6's instruction for instruction. It lies
  elsewhere in the runtime: 16 bytes past a 64-byte boundary in 0.6's, on one
  in 0.7's, as the code before it grew. Each step of a block is one turn of a
  loop round a `switch`, one indirect jump.
- **Gran Turismo 3's system instructions and dispatcher**
  ([ADR 0075](0075-speed-again-no-compiled-game-slower-than-stock-pcsx2-measured-first.md)):
  0.6 s of its CPU thread's 18.6 s in one profiled round, where PCSX2's
  recompilers on the same runtime spend 0.04 s in the functions so named; not
  explained, since halving the dispatcher's entries did not move the time.
  The game makes 5.6 million system calls a session (WaitSema 1.9 million,
  SignalSema 1.8 million, SifGetReg 1.1 million), each an ERET back.

## Decision

Put to the maintainer with ADR 0075's results: "Speed next: where Gran
Turismo 3's system instructions and dispatcher take 0.6 s more than under
PCSX2's recompilers, measured first, and a change only where one is worth
more than 1%; or the speed step ends here. Recommended: the measurement, after
the release." Their answer, on 2026-12-04:

> 5. Good idea, I agree.

Put to them with 0.7's draft (ADR 0076): "Make the VU interpreter's speed
independent of where it lands, as a step after the release, measured first,
alongside the Gran Turismo 3 measurement you agreed to? Recommended: yes."
Their answer, the same day:

> 4. Ok.

How they are read:

- **Both are measured first,** and nothing goes into a game's folder or a
  release before it is put to the maintainer with its numbers.
- **The interpreter:** first, whether where it lies is what makes it slower,
  by building the same runtime with `InterpretBlock` at each of four places
  within 64 bytes; then a build in which its speed does not change with the
  code before it, and is at least 0.6's on a first session.
- **Gran Turismo 3:** where the 0.6 s goes, line by line and by kind of
  system instruction; a change only where it gains more than 1% of the game's
  time, timed in turns against the build without it.

The session's choices, for the maintainer to decide otherwise:

- **The places are set by a measurement's switch,** `PS2N_VU_INTERP_PREFIX` in
  `runtime/vu_interp.cpp`: the function lies at a 64-byte boundary with that
  many bytes before its entry, never run. While it was measured, a build not
  given it was as before; as kept, it is 48 unless a build is given another.
- **The trial builds are 0.7's runtime,** its code and its profile of play, in
  `build\measure\tree-p07`; the first sessions are run from twins of 0.7's own
  check folder, beside 0.6's runtime and 0.7's as references.

## What was found (2026-12-04)

docs/app-log.md, "The vector units' interpreter where it lies, and Gran Turismo
3's system instructions (ADR 0077)", has the detail.

- **Where the interpreter lies is the whole of 0.7's 5%.** 0.7's runtime built
  with `InterpretBlock` at each of four places within 64 bytes, the first session
  whole, profiled, two rounds in turns: on a 64-byte boundary, where 0.7 has it,
  210.8 s; 16, 32 and 48 bytes past one, 202.1, 203.7 and 200.3 s. 0.7's code at
  0.6's place takes 0.6's time (202.1 s against 202.2 s).
- **What is hot there:** the block at the head of the interpreter's loop, where
  each step goes on to the next and is dispatched through the `switch`'s jump
  table, 31 bytes. Fast where they fit in one 32-byte window, slower across a
  32-byte window, slowest across a cache line. The function's entry and its end,
  which goes on to the next block through another indirect jump, matter too,
  by a little more than 1%.
- **The change:**
  - the interpreter's loop has its head aligned to 32 bytes
    (`[[clang::code_align(32)]]`). On the slow place it took the first session
    from 211.7 s to 204.2 s;
  - `InterpretBlock` lies 48 bytes past a 64-byte boundary in every build, with
    48 bytes before its entry that are never run (`aligned(64)` and
    `patchable_function_entry`), so that none of its parts moves with the code
    before it: 201.3 s. `PS2N_VU_INTERP_PREFIX` still sets another place, to
    measure.
- **What it does:**
  - on Windows a first session takes 201 s where 0.7's takes 210 to 212 s, 0.6's
    202 s; the runtime as kept is that measured one's code byte for byte;
  - on Linux, where 0.7's first session was not the slower, 204 s where 0.7's
    takes 205 s and 0.6's 212 s;
  - compiled play takes as long as with 0.7's runtime: six rounds in turns, the
    four games within the spread (+0.27%, +0.21%, +0.18%, −0.35%).
- **Gran Turismo 3's 0.6 s is no one place.** ADR 0075's 0.6 s against 0.04 s
  set parts PCSX2 does elsewhere against none: the event test ERET and EI force,
  which the runtime carries out inside `systemInstruction` and PCSX2 in its
  event test, and PCSX2's dispatcher, which is code it generates among the game's.
  Like for like, the EE's code, the event test, the system instructions and the
  dispatch together are about 1.0 s of the CPU thread behind in one profiled
  round each, in three parts of a few tenths. No line or function of them is
  worth 1% of the game (0.19 s): the largest, the dispatcher's lookup, has
  0.14 s. So, by the maintainer's answer, no change is made for it.
- **The profile** now lists the runtime's and PCSX2's core's 200 lines with most
  of the samples (80 before) and their 60 instructions with most, as function and
  offset: what found the hot block.

## The maintainer's answers

Put to them on 2026-12-05:

1. Commit and push the change with the records (the two source files, this
   record, the log, the guide, the history, and the record of 0.7's notes
   corrected)? Recommended: yes; the date asked separately.
2. Give their folders this runtime: their PS2Native folders on both systems
   and their eight game folders, nothing compiled, code met for the first time
   about 4% faster on Windows? Recommended: yes.
3. A release just for this? Recommended: no, it goes in the next one.
4. End the speed work here: Gran Turismo 3 has nothing worth 1%, and the IOP
   provider's `ExecuteBlock` can wait? Recommended: yes.
5. Delete the trial copies, about 13 GB: this step's trial trees, twins,
   runtimes and run folders (7.5 GB on Windows, 0.2 GB inside WSL), and 0.6's
   release files (1.8 GB and 3.1 GB), the latest release's alone being kept since
   ADR 0065; the scripts, logs and profiles staying? Recommended: yes.

Their answers:

> 1. Yes
> 2. Yes
> 3. No
> 4. For now, yes
> 5. Yes

How they were read:

- **"1. Yes":** committed and pushed, the date asked first.
- **"2. Yes":** after the commit, their PS2Native folders made again from it and
  their game folders given its programs by that folder's wizard, as
  docs/development.md has it.
- **"3. No":** no release of its own; the change goes into the next.
- **"4. For now, yes":** the speed work stops here; it may be taken up again,
  the IOP provider's `ExecuteBlock` with it.
- **"5. Yes":** those files and nothing else; the profiles still only in run
  folders kept first in `build\measure\profiles-77a`, and 0.6's logs and its pace
  record kept, as 0.5's were.

Done the same morning (docs/app-log.md, "The maintainer's answers (2026-12-05)"):
the trial copies and 0.6's release files deleted, 9.2 GB freed on Windows and
3.3 GB inside WSL.

Committed and pushed as `a8b2479`. Their PS2Native folders were then made again
from it on both systems, and their eight game folders given its programs:
nothing compiled, each start of a session run again the session at every
fingerprint, their memory cards unchanged.
