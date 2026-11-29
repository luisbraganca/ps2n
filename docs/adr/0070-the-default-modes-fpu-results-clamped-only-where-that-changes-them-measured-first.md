# ADR 0070: The default mode's FPU results clamped only where that changes them, measured first

- Date: 2026-11-30
- Status: accepted (the maintainer's words, below): to be measured on games.
  Whether any of it is kept is theirs to decide, with the numbers.

## Context

- **In the EE FPU's default clamping mode, Normal,** PCSX2's recompiler puts
  what an addition, a multiplication, a division or a multiply-add gives
  through MINSS and MAXSS with the host's largest float (`fpuFloat` in
  `x86/iFPU.cpp`): an infinity or a NaN becomes the largest number, and
  everything else stays what it was. PS2Native's functions do the same
  (`clampResult` in
  [ops_fpu.h](../../runtime/include/ps2n/ops_fpu.h)), for every result.
- **Each of the two is in the way of the next instruction** that uses the
  result, and a game's FPU instructions mostly use each other's.
- **Found while ADR 0069's seventh step was measured.** The functions of the
  mode Full look at the result's exponent and leave it alone where nothing is
  out of the ordinary. On the bench's FPU workload they took 39.8 ms where
  the default mode's took 48.7. A trial of the default mode's functions that
  clamp only where the exponent is 255 took 39.9 ms, and stock PCSX2 49.6,
  with the same checksums (`build\measure\settings-74u-default.ps1`; nothing
  of it was kept). Nothing of it was measured on a game.

## Decision

Put to the maintainer on 2026-11-30, the third of three questions (ADR 0069):
what next, with the default mode's FPU clamping recommended, "measured on
their sessions first and the numbers put to them before it is kept", and a
release or a pause otherwise. Their answer:

> 3. Ok.

How it was read:

- **It is measured on games:** copies of the measurement folders, compiled
  with the functions as they are and as they would be, their sessions run in
  turns, beside stock PCSX2 as its releases are built.
- **Nothing of it is kept before they have seen the numbers.** What is tried
  is tried on copies in `build\measure`; the tree stays as it is.
- **What it may change is nothing but time.** A result that is not an infinity
  or a NaN leaves MINSS and MAXSS as it came, and one that is goes through
  them as before. The self-test, which holds every function to PCSX2's
  recompiler, and the tests decide that, if it is kept.
