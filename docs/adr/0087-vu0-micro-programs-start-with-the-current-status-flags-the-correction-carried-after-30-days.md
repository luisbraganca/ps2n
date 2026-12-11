# ADR 0087: VU0 micro programs start with the current status flags: the correction carried after 30 days

| | |
|---|---|
| Status | Accepted; built and checked (2026-12-11); waits for the next release |
| Date | 2026-12-11 |
| Decided by | Maintainer |

## Context

On 2026-11-11 the maintainer reported two defects of PCSX2's to PCSX2, each
as an issue of their own, and decided the next day: "Yes, 30 days, my bad. If
the issues are ignored, we'll implement the fixes locally, but they seem to be
taking care of the issues."
([ADR 0010](0010-pcsx2-fix-goes-upstream-through-the-maintainer.md)). The
count register's carry, PCSX2's issue 15186, was answered within the hour and
corrected in v2.9.173
([ADR 0013](0013-pcsx2s-count-register-carry-mirrored-until-fixed.md)), which
PS2Native has had since it moved to v2.9.189. The other, PCSX2's issue 15185:
PCSX2 starts a VU0 micro program without the current status flags.
`vu0DenormalizeMicroStatus` in `pcsx2/VU0micro.cpp`, with which
`vu0ExecMicro` gives the program its four copies of the status flags in the
layout PCSX2's VU recompiler keeps them in, shifts right by 11 and by 14 where
`mVUallocSFLAGd`, which it was taken from, shifts left: the six current flags
and four of the six sticky ones are lost. It costs one line of the
console-recorded `vu/lower/integer`, under PCSX2 and under PS2Native alike
(`tests/ps2autotests-known-differences.cmake`; docs/poc-log.md, "Increment 5").

CLAUDE.md had the session look, from 2026-12-11, whether 15185 had a reply.
Read that day at 21:34 UTC, without signing in:

- **15185:** open. A member of PCSX2's team labelled it the day it was opened
  (Bug, Vector Units, Recompiler); nothing since: no comment, no pull request
  or commit that refers to it. No commit has changed `pcsx2/VU0micro.cpp`
  since 2026-11-01, and the one pull request about VU0 merged since the issue
  was opened, 15213 (`LWR` and `FBRST`), is in v2.9.198 already. Its 30 days
  ended at 23:28 UTC that day.
- **15223**, the masked VIF unpack
  ([ADR 0047](0047-the-runtime-built-as-pcsx2s-releases-are-and-with-a-profile-of-play.md)):
  closed on 2026-11-29. A member of PCSX2's team confirmed the defect and
  corrected it in a pull request of their own, 15263 ("Vif-JIT: Correct mask
  reg base offset"), first in v2.9.204.
- **15292**, the VU thread's ring
  ([ADR 0078](0078-speed-pcsx2s-own-work-on-the-cpu-thread-with-patches-to-pcsx2-measured-first.md)):
  open, labelled, no reply. Its 30 days end on 2027-01-05.
- **PCSX2's newest version** is v2.9.226. PS2Native is on v2.9.198; a newer
  one was not looked into on 2026-11-30, at the maintainer's word
  ([ADR 0071](0071-0-6-is-released.md)).

## Decision

With ADR 0086's finding, the session put three things to the maintainer, each
with a recommendation:

1. Commit and push ADR 0086. Recommended: yes.
2. Fix 15185 in PS2Native, as the decision of 2026-11-12 says: a fifth
   patch to PCSX2's code. It changes what a run does: VU0's flags at a micro
   program's start would be the console's, as `vu/lower/integer` shows, and
   PS2Native would differ there from PCSX2 itself, listed with its cause. The
   four timed games would probably show no change, which checking them tells.
   About half a day to a day, most of it tests on both systems and checks on
   copies; nothing in their folders or a release without their word.
   Recommended: yes.
3. Move to a newer PCSX2. It would bring 15223's correction and let patch
   0002 go, PCSX2's own code having the include since v2.9.201. Recommended:
   not yet. PCSX2's member called 15223's case "a very niche condition", and in
   PS2Native it only made one test unsteady; a move when PCSX2 corrects
   something that matters to a game the maintainer plays, or 15185 or 15292.

Their answer, the same day:

> 1. Yes
> 2. Yes

How it is read:

- **The correction is carried** as PS2Native's change number 5 to PCSX2's
  code
  (`patches/pcsx2/0005-a-vu0-micro-program-starts-with-the-current-status-flags.patch`):
  `vu0DenormalizeMicroStatus` shifts left, as `mVUallocSFLAGd` does, and as
  the EE recompiler's `CTC2` to the status register
  (`x86/microVU_Macro.inl`) and PS2Native's own (`runtime/ops_cop2.cpp`) do.
  It alters a result of a run, which their word covers
  ([ADR 0050](0050-pcsx2s-vu-thread-not-woken-where-it-is-not-in-use-ps2natives-first-change-to-pcsx2s-code.md)).
  The tests' "stock" configurations run PCSX2 with PS2Native's changes, this
  one too; the tree stock PCSX2 is timed on is built without it.
- **It is measured and checked first,** and put to the maintainer before it
  goes into their folders or a release.
- **The first answer** is ADR 0086's.
- **The third question had no answer:** PS2Native stays on v2.9.198, as
  recommended, and as decided on 2026-11-30.

The session's choices, for the maintainer to decide otherwise: the patch in
`patches/pcsx2` from the start rather than tried from a folder of trial
changes first, the maintainer having decided it; the check of ADR 0078
(`build\measure\same-78.ps1`), with 0.11's runtime as the baseline.

## Done (2026-12-11)

docs/app-log.md, "PCSX2's issue 15185 after 30 days: its correction carried
(ADR 0087)", has the detail.

- **The change** is
  `patches/pcsx2/0005-a-vu0-micro-program-starts-with-the-current-status-flags.patch`,
  and both Windows trees are built with it. The tree stock PCSX2 is timed on
  is not.
- **`vu/lower/integer`** prints the console's output with it in `stock-jit`
  and in every configuration of PS2Native's, and is off their lists of known
  differences.
- **In `stock-interp`, PCSX2's interpreters, the program still differs,** by
  another defect of PCSX2's: its VU interpreter puts in its FMAC pipeline
  lower instructions that compute no flags, `SQ` and the flag reads `FCGET`,
  `FMOR` and `FSOR` among them, and an entry leaving the pipeline sets the
  sticky copies of the flags the VU computed last, at a micro program's start
  the status register's. (Written first, from reading, with the three flag
  reads alone; corrected by the experiment, "The second defect tried",
  below.) The cause written for this difference on 2026-11-27, when PCSX2
  v2.9.198 was tried (ADR 0061), was 15185, and was wrong. No configuration
  of PS2Native's runs that interpreter. Not reported to PCSX2.
- **The four timed sessions, held to 0.11's runtime:** Gran Turismo 3's,
  Agent Under Fire's and Killzone's the same at every sync point and every
  fingerprint. Jak and Daxter's VU0 registers differ, from sync point
  1,401,523 of its first 600 frames on, as the change means them to: the game
  starts micro programs while flags are set. Its place, its time, the EE's and
  the IOP's registers, its pictures and its sound do not. So the timings
  against stock PCSX2 compare the same runs as before.
- **Every test passed on both systems, none skipped:** 1,440 in each
  development tree; 1,501 (Windows) and 1,500 (Linux, inside WSL 2) in the
  trees that make modules, 13 disabled there as before.

## What the maintainer decided after (2026-12-11)

Told the results the same evening, the maintainer was asked four things, each
with a recommendation:

1. Commit and push the change and its records. Recommended: yes.
2. A release with it now, 0.12, or wait for the next one. Recommended: wait.
   Nothing seen changes in the four games, and a release costs hours of
   checks; their folders keep 0.11 until then.
3. Delete what the checks left: the two runtimes compared and the gate's
   runs, the logs kept. Recommended: yes.
4. Test the second defect, in PCSX2's VU interpreter, by experiment: a trial
   copy of PCSX2 in which the three flag reads leave the flags alone, and the
   program run under its interpreters. Recommended: yes, since the cause
   written last for that difference was never tested, and was wrong.

Their answer:

> 1. Yes
> 2. Wait
> 3. Yes
> 4. Ok

How it is read:

- **1:** the change, this record and the records with it are committed and
  pushed.
- **2:** the change waits for the next release; the maintainer's folders keep
  0.11's programs until then.
- **3:** `build\measure\rt87\base` and `cand`, and the gate's 19 runs
  (`build\windows-clang\ps2n\tests\game\g78-p87-*`), were deleted the same
  evening; the logs are kept.
- **4:** the second defect is tried on a trial change, never kept
  (`build\measure\pcsx2-trial`; docs/development.md, "Build"), and what it
  shows is written here and beside the program's entry in
  `tests/ps2autotests-known-differences.cmake`.

## The second defect tried (2026-12-11)

At the maintainer's "4. Ok", two trial changes to PCSX2's code, never kept
(`build\measure\pcsx2-trial`), each given to the development tree, its
`stock-interp` tests run, and taken away in the same run; after each, the
tree was built again without it and the same 73 tests passed as before:

- **The three flag reads out of the FMAC pipeline** (`FCGET`, `FMOR` and
  `FSOR` given no pipe): nothing changed. The program printed the same, line
  for line, as without the trial.
- **`SQ` out of it as well:** the program printed the console's output, every
  line, under PCSX2's interpreters, and no other program of that
  configuration changed its result.

So the cause, read again in PCSX2's code: its VU interpreters put in the FMAC
pipeline, beside the arithmetic, the lower instructions `LQ`, `SQ` and their
`D` and `I` forms, `MFIR`, `MTIR`, `MR32`, `MFP`, the R register's and the flag
instructions (`VUops.cpp`, the `_vuRegs` functions), and every entry leaving
the pipeline writes the status flag from the flags the VU computed last,
setting the sticky copies of the current ones (`_vuFMACflush`,
`_vuFlushAll`). The program's exit code stores the 32 vector registers with
`SQ` before it reads the flags, so the first store's entry sets the zero
flag's sticky copy. On the console a store or a flag read sets no flag. The
reading written first, and told to the maintainer, named the three flag
reads alone: by reading, their entries would set it too, but the stores'
leave the pipeline first. `tests/ps2autotests-known-differences.cmake` gives
the cause as now found.

It is in PCSX2's VU interpreters only, which no configuration of PS2Native's
runs. Whether PCSX2 is told is the maintainer's to decide (ADR 0010).
