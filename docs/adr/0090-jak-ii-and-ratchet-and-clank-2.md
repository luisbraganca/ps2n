# ADR 0090 – Jak II and Ratchet & Clank 2

| | |
|---|---|
| Date | 2026-12-17 |
| Status | Accepted |
| Decided by | Maintainer |

## Context

After the experiment in [ADR 0089](0089-code-run-outside-an-executable-compiled-once-run-wherever-it-is-loaded.md),
the maintainer clarified which waiting time matters.

> I don't mind compilation time, if we ever reduce time, it should be gameplay time.
> For 3, I already played some Jak 2 and Ratchet and Clank sessions.

The folders and their recordings identify the two games. On Windows,
0.11 kept close to 50 Hz in Jak II. Ratchet & Clank 2 fell behind in
parts of a session in which the interpreter carried out 14.62% of the
Emotion Engine's cycles. Most of those cycles were at addresses inside
the executable. ADR 0089 concerned code outside it.

## Decision

Three steps were proposed. Replay the Ratchet & Clank 2 recording on a copy
using the modules compiled after play, compare it with stock PCSX2 under
the same settings, and find out why so much code ran interpreted and what
could help other games. The maintainer replied

> Let's do all 3 and add both games to the compatibility records.

The project counts both games as tried through gameplay on Windows. The
comparison uses the 0.11 runtime the maintainer played with. Neither the
installed games nor the released binaries change. Further work on speed
should reduce the time needed to run the game. Compilation time can
increase if that helps.

## Measurement choices

- Replay the same recorded inputs, clock, initial state and game settings
  under both runtimes. Check register fingerprints before drawing conclusions
  from elapsed time. The two sides use Vulkan at native resolution and the
  VU thread, with no speed limit.
- Measure time from the first frame to the last. Compare the same stretches
  of play as well as the whole run. The player's original session ran with
  a speed limit and gives the reference for where the game fell behind.
- Treat the result as a check of this one game folder. Its compiler profiled
  the opening three minutes of this very recording. It is separate from the
  release benchmarks, which use independent training sessions.

## Results

The compiled replay took 35 min 3 s against stock's 12 min 16 s. Both
matched the original recording at all 4,796 checkpoints. The interpreter
ran 5.6% of the EE cycles, down from 14.62% in the original session.
In the first 29,100 frames, almost all the remaining interpretation
inside the executable was in blocks spanning multiple functions whose
parts were already known. The runtime can select a captured version only
for the first function in a block. Repeated lookups to choose a version
also deserve a separate timing experiment.

The [application log](../app-log.md#jak-ii-and-ratchet--clank-2-adr-0090)
records the evidence, the limits of the comparison and two possible
experiments. There is no change to how games run.
