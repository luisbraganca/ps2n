# ADR 0070: The default mode's FPU results clamped only where that changes them, measured first

- Date: 2026-11-30
- Status: accepted (the maintainer's words, below): measured on games, where
  it gains nothing, and not kept, at their word.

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

## Measured (2026-11-30)

`build\measure\fpu-70a.ps1` and `fpu-70b.ps1`: two copies of each measurement
folder in `build\measure\kit75`, compiled for the default mode by `aa855e4`'s
toolchain, one with the functions as they are, one with the result clamped
only where its exponent is 255; each counted how its game is played anew, on
the same session, and was compiled with those counts. Stock PCSX2 v2.9.198
built as its releases are, all with PCSX2's VU thread on, nothing else
running. Four rounds in turns:

| Session | Stock PCSX2 | As it is | Clamped where needed | The two compared |
|---|---|---|---|---|
| Jak and Daxter, 8,357 frames | 33.28 s | 31.97 s | 31.71 s | 0.992 |
| Gran Turismo 3, 8,678 frames | 18.40 s | 18.50 s | 18.48 s | 0.999 |
| Agent Under Fire, 9,000 frames | 26.36 s | 25.58 s | 25.50 s | 0.997 |
| Killzone, 9,300 frames | 33.19 s | 31.07 s | 30.93 s | 0.996 |

Each difference is smaller than the rounds' spread, so the two repeatable
games with the largest were run ten rounds more, the two variants alone:

| Session | As it is | Clamped where needed | The difference, with its standard error |
|---|---|---|---|
| Jak and Daxter | 32.155 s | 32.173 s | +0.06%, 0.43% |
| Killzone | 31.058 s | 31.026 s | -0.10%, 0.24% |

- **On games it gains nothing that can be measured.** The four rounds' 0.8% on
  Jak and Daxter was chance. The bench's 18% is of a chain of dependent FPU
  instructions and nothing else; in Killzone's session there are about 82,000
  of them a frame, and they are not what the frame waits for.
- **It costs code:** the game module is 0.5% larger for Jak and Daxter, 0.9%
  for Killzone.
- **Every run was the session,** but Agent Under Fire's, whose run is not
  repeatable with the VU thread on, stock's neither.
- **Beside it:** with their counts made anew the compiled games take 0.961
  (Jak and Daxter), 1.006 (Gran Turismo 3), 0.970 (Agent Under Fire) and 0.936
  (Killzone) of stock PCSX2's time. 0.5's timing had 0.98, 1.01, 0.98 and 0.95
  with counts of 2026-11-22, and earlier the same day, with those counts,
  Killzone had 0.948 and Gran Turismo 3 1.008. A folder counts anew after its
  first session on new programs (ADR 0049); the measuring copies had not.

Put to them, with these numbers:

1. Keep the change. Recommended: no. It gains nothing on games and makes the
   code larger.
2. Push `aa855e4`, ADR 0069's seventh step, which had been committed at their
   word and not pushed. Recommended: yes.
3. Commit this measurement's record. Recommended: yes.
4. What next. Recommended: a release, 0.6, of what `main` has since 0.5: the
   settings, the second controller, the pointer hidden in full screen, the
   icon; its timing on the copies counted anew, with Agent Under Fire's
   captures made anew (the copies of this measurement have both). Publishing
   it would still wait for their word. Otherwise a pause.

## The maintainer's answers

Their answers, the same day:

> 1. No
> 2. Yes
> 3. Yes
> 4. Yep let's handle next release

How they were read:

- **The change is not kept.** Nothing of it was ever in the tree: the default
  mode's functions stay as they are.
- **`aa855e4` was pushed.**
- **This record is committed,** with the version of the release.
- **The release is 0.6** ([ADR 0071](0071-0-6-is-released.md)).
