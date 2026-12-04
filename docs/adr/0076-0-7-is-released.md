# ADR 0076: 0.7 is released

- Date: 2026-12-04
- Status: accepted (the maintainer's words, below).

## Context

0.6 was published on 2026-11-30 ([ADR 0071](0071-0-6-is-released.md)). Since
then PS2Native has:

- **Updates that compile again only what they change** of a game
  ([ADR 0072](0072-an-update-compiles-again-only-what-it-changes.md)), and of
  a file only where its code changes
  ([ADR 0073](0073-a-file-is-compiled-again-only-where-its-code-changes.md)).
- **After a session, only the code it met compiled,** in seconds where it took
  a minute or more
  ([ADR 0074](0074-after-a-session-only-what-it-met-is-compiled.md)).
- **Loops a program only waits in let pass,** and other costs of the runtime
  taken out
  ([ADR 0075](0075-speed-again-no-compiled-game-slower-than-stock-pcsx2-measured-first.md)):
  Agent Under Fire takes a quarter less time.

PCSX2 is v2.9.198, as in 0.6. The module version is 9 (7 in 0.6): a game's
folder brought up to 0.7 compiles its game's code once in full. The
maintainer's game folders have `54d64c8`'s programs since 2026-12-04, at their
word (ADR 0075).

## Decision

Put to the maintainer on 2026-12-04, the third of five questions
([ADR 0075](0075-speed-again-no-compiled-game-slower-than-stock-pcsx2-measured-first.md)):
"A release, 0.7, after that: ADR 0072 to ADR 0075 for users. About half a day
of the computer, both systems. Recommended: yes." Their answer:

> 3. Yes.

0.7 is made as 0.6 was, by the scripts of ADR 0061, in the order
docs/development.md gives ("A release"):

- **The version** is 0.7 (`version.txt`), committed and pushed.
- **The runtime's profile of play** is made again on each system from the tree
  released, the folders it is trained on brought up to date first.
- **Both downloads** are made from the committed and pushed tree, its runtime
  built with link-time optimization and that profile, every test passing in
  the trees they are made from. Each is unpacked and tried:
  - its runtime reads a disc;
  - its wizard makes a game, and a session is run again from that folder;
  - a folder made by 0.6's own download is brought up to date and compiles
    again.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, before the notes quote a number. Each speed claim says
  which stock PCSX2 it compares with.
- **A draft pre-release on GitHub.**

The session's choices, for the maintainer to decide otherwise:

- **"Yes" is read as far as the draft,** as for 0.4 to 0.6. Publishing it, the
  website and their game folders are put to them then: each is outward-facing
  or theirs.
- **0.7 is a pre-release,** as 0.1 to 0.6 are.
- **The profile of play is made again** from the tree released, as ADR 0047
  has it, though ADR 0075's measurement made one from the same code that
  morning: the runtime released differs from that one by the profiler's own
  code and by its version.
- **The games are timed on the copies ADR 0075 counted anew** with this code
  (`build\measure\kit75\games\<game>-asis`; inside WSL `jak-vut`): their counts
  are of the code released.
- **What comes before the downloads** (the training folders, the profile, the
  build, the tests) is begun before the commit, on the files as they are then
  committed. The downloads are made from the commit.
