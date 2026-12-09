# ADR 0085: 0.11 is released

- Date: 2026-12-09
- Status: accepted (the maintainer's answer, below); being made, to be
  published at their word.

## Context

0.10 was published on 2026-12-08 ([ADR 0083](0083-0-10-is-released.md)).
Since then PS2Native has
([ADR 0084](0084-what-a-session-meets-after-a-compile-at-the-menu-is-compiled-at-its-end.md)):

- **A defect of 0.10's fixed:** a compile at the menu took the session still
  being played for merged, so what a session met after its last compile at
  the menu was never compiled. A session's record is now merged only once it
  is there (`wizard/merge_plan.h`).
- **The notice of new code only where the game falls behind** the console's
  pace for a few seconds while it runs such code, no longer for any (ADR
  0055): under 98% of the console's frames a second over the last six
  readings of 30 frames, with code met for the first time run in them
  (`host/new_code_notice.h`). It still shows for five seconds, at most once a
  minute.

PCSX2 is v2.9.198, as in 0.10. The module version is 9, as in 0.10, and no
header a game's code includes has changed: a game's folder brought up to 0.11
compiles nothing for it, as the maintainer's folders compiled nothing when
they were given these programs.

## Decision

Put to the maintainer on 2026-12-09, the third of four questions once the
notice was built and checked (ADR 0084): "3. Make release 0.11, carrying
today's merge fix and the new notice? It follows the usual release steps on
both systems (release builds, every test, a check of a game folder). The
README and website change to say the notice shows only when the game slows.
Publishing still waits for your word." The option they chose said "Prepare
the release and its draft notes, and ask you before publishing." Their
answer:

> Yes, prepare 0.11 (Recommended)

How it is read: 0.11 is made as 0.10 was, by the scripts of ADR 0061, in the
order docs/development.md gives ("A release"), as far as the draft:

- **The version** is 0.11 (`version.txt`), committed and pushed with this
  record.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, none skipped; each is unpacked and
  tried, and a folder made by 0.10 is brought up to date by it.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, with its VU thread on, before the notes quote a number.
- **A draft pre-release on GitHub,** its notes read by the maintainer first.
  It is published only at their word.
- **After it is published,** the website and the README move to 0.11 and say
  that the notice shows only where the game slows, in a commit of their own
  with the records.

The session's choices, for the maintainer to decide otherwise:

- **The runtime's profile of play** is made again on each system from the
  tree released, as for every release since 0.4: the host's code run at every
  frame changed (`WatchNewCode`), and 0.10's profile no longer fits it.
- **0.11 is a pre-release,** as every version before it.
- **The games are timed on the copies ADR 0075 counted anew**
  (`build\measure\kit75\games\<game>-asis`; inside WSL `jak-vut`), as for 0.7
  to 0.10.
- **First sessions are not compared again with 0.10's:** neither the
  interpreters nor the opening changed. Each download's check runs a session
  whole from the folder its wizard made, as before: a check, not a timing.
- **Their folders are asked about once it is published:** they already have
  0.11's code (`514c4c6`), but not its profile of play.
