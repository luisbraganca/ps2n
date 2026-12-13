# ADR 0088: A masked VIF unpack reads its own mask tables: PCSX2's correction carried

| | |
|---|---|
| Status | Accepted; built and checked (2026-12-11 to 12), committed (2026-12-13); waits for the next release |
| Date | 2026-12-11 |
| Decided by | Maintainer |

## Context

On 2026-11-21 a comparison of two runs of the console-recorded
`dma/vif/stcycl` was found to fail now and then in a runtime built with
link-time optimization, as a release's is, under stock PCSX2 as under
PS2Native. The cause was a defect of PCSX2's: the masked write of the unpack
routines PCSX2 makes at its start (`VifUnpackSSE_Simple::doMaskWrite`,
`pcsx2/x86/Vif_UnpackSSE.cpp`), which carry out an `UNPACK` with masks that
would run past the end of a VU's memory, counted the places of its three mask
tables from `nVifMask[2]` instead of `nVifMask`. It took the data mask and the
write-protect mask from the 128 bytes before the tables, and the row and column
values from the data mask's table. With link-time optimization those bytes are
pointers into the heap, which change from run to run. The program's runs were
listed as not repeating there, and the trees releases are made from disabled
its thirteen comparisons of two runs; its output was listed as differing from
the console's in every configuration
(`tests/same-as-stock-known-differences.cmake`,
`tests/ps2autotests-known-differences.cmake`; docs/app-log.md, "The runtime
itself").

The maintainer reported it to PCSX2 on 2026-11-22 (PCSX2's issue 15223). A
member of PCSX2's team confirmed it and corrected it in a pull request of their
own, first in v2.9.204, which counts from `nVifMask`, as PCSX2's arm64 routine
does ([ADR 0087](0087-vu0-micro-programs-start-with-the-current-status-flags-the-correction-carried-after-30-days.md),
"Context"). PS2Native is on v2.9.198, and a newer PCSX2 is not looked into for
now. On 2026-12-11, asked "What should we work on next?", the session read the
pull request without signing in: one line. PCSX2's file in v2.9.204 and in
v2.9.226, the newest, differs from v2.9.198's by that line alone.

## Decision

The session put three things to the maintainer, each with a recommendation:

1. Carry PCSX2's own fix for 15223 as PS2Native's sixth change to PCSX2's
   code: the 13 comparisons the release builds switch off would run again, the
   program might match the console, and a run's result changes only where that
   unpack happens, which checking the four timed games shows. The same checks
   as change 5; it waits for the next release with change 5, and nothing goes
   into their folders. Recommended: yes.
2. Time a new game's first session on their laptop (an i7-7700HQ with four
   cores), where the notice and compiling at the menu matter, all timings so
   far being from the development computer. Recommended: yes, when they have
   the laptop at hand.
3. Compile Jak 3's moved code once, for all the addresses it is loaded at.
   Recommended: not now (nothing visible would change on this computer, and it
   is days of work in the compiler's most delicate part).

Their answer, the same evening:

> Work on 1 and 3

How it is read:

- **The correction is carried** as PS2Native's change number 6 to PCSX2's
  code
  (`patches/pcsx2/0006-a-masked-vif-unpack-reads-its-own-mask-tables.patch`),
  checked as change 5 was: every test on both systems, and the four timed
  sessions held to the runtime without it.
- **It waits for the next release, with change 5,** and their folders keep
  0.11 until then: the session's reading of their "2. Wait" on change 5 (ADR
  0087), for a change of the same kind decided the same day.
- **The laptop's timing is not taken up** for now.
- **The third is worked on,** against the recommendation: [ADR
  0089](0089-code-run-outside-an-executable-compiled-once-run-wherever-it-is-loaded.md)
  records it.

### The session's choices, for the maintainer to decide otherwise

- **Not applied to the tree stock PCSX2 is timed on**, as change 5 is not: it
  alters a result of a run, and the timings compare PS2Native with PCSX2 as
  released. Held to the runtime without it, the four timed sessions are the
  same runs (below), so those timings compare the same runs as before.
- **The program comes off the lists:** of the programs whose output differs
  from the console's, in every configuration, and of those whose runs do not
  repeat with link-time optimization, which is empty now. The comment there
  says what it was and why it ended.
- **The patch is made as change 5's was**, from two copies of the file with LF
  endings; its header says it is PCSX2's own correction, from which version,
  and that it goes when PS2Native moves to v2.9.204 or a later one.

## Done (2026-12-11 to 12)

docs/app-log.md, "PCSX2's correction of issue 15223 carried (ADR 0088)", has
the detail.

- **The change** is
  `patches/pcsx2/0006-a-masked-vif-unpack-reads-its-own-mask-tables.patch`,
  and the trees on both systems are built with it. The tree stock PCSX2 is
  timed on is not.
- **`dma/vif/stcycl`** prints the console's output with it in every
  configuration, stock PCSX2's recompilers and interpreters among them, and is
  off every list of known differences. Run with the change before the lists
  were changed, its five tests that expect it to differ failed in each Windows
  tree, as they should: it no longer differs.
- **The thirteen comparisons of two runs** the trees that make modules
  disabled run again, and pass.
- **The four timed sessions, held to the runtime without it** (that of the
  tree that makes modules at `4b81849`, with change 5): the same at every
  fingerprint of the whole session; in their first 600 frames the same at
  every sync point (Jak and Daxter's 1,779,893, Gran Turismo 3's 3,689,361,
  Agent Under Fire's 4,923,422, Killzone's 3,831,931), registers included,
  VU0's too; and with the VU thread on, the replays of Jak and Daxter's, Gran
  Turismo 3's and Killzone's sessions the session at each of their 167, 173
  and 186 fingerprints (Agent Under Fire's runs do not repeat with that thread
  on, and it has no replay there). So the timings against stock PCSX2
  compare the same runs as before.
- **Every test passed on both systems, none skipped, none disabled:** 1,440
  in each development tree; 1,514 (Windows) and 1,513 (Linux, inside WSL 2)
  in the trees that make modules, where 1,501 and 1,500 passed with 13
  disabled before.

## The maintainer's answer (2026-12-13)

Put to them with ADR 0089's results, as the second of three questions
([ADR 0089](0089-code-run-outside-an-executable-compiled-once-run-wherever-it-is-loaded.md),
"The maintainer's answer"): this change committed and pushed alone, with the
website's tile of tests, its date and the README, which said that 1,501 and
1,500 tests pass with thirteen comparisons not run. Recommended: yes.

Their answer:

> 2. Yes

How it is read: the change, this record and the records with it are
committed and pushed alone, without ADR 0089's code, with the website's tile
of tests, its date and the README. It waits for the next release with change
5, and the maintainer's folders keep 0.11's programs until then.
