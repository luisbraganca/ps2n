# ADR 0079: 0.8 is released

- Date: 2026-12-05
- Status: accepted (the maintainer's words, below); published on 2026-12-05,
  at their word.

## Context

0.7 was published on 2026-12-04 ([ADR 0076](0076-0-7-is-released.md)). Since
then PS2Native has:

- **The vector units' interpreter at one place in every build,** its loop's
  head aligned, so that its speed no longer depends on the code before it
  ([ADR 0077](0077-the-vu-interpreters-speed-and-gran-turismo-3s-system-instructions-measured-first.md)):
  Jak and Daxter's first session on Windows back to 0.6's time.
- **Two changes to PCSX2's code, carried as patches** (`patches/pcsx2` 0003 and
  0004,
  [ADR 0078](0078-speed-pcsx2s-own-work-on-the-cpu-thread-with-patches-to-pcsx2-measured-first.md)):
  the hand-off to the VU and GS threads without cache lines both threads write,
  and the films' colour conversion two rows at a time. Neither changes a result
  of a run. Built as a release is, with the VU thread on: Jak and Daxter 5.2%
  faster, Gran Turismo 3 2.8%, Agent Under Fire 2.4%, Killzone 1.4%, each
  less time than under stock PCSX2.

PCSX2 is v2.9.198, as in 0.7. The module version is 9, as in 0.7: a game's
folder brought up to 0.8 compiles nothing for it.

## Decision

Put to the maintainer on 2026-12-05, the fourth of four questions (ADR 0078):
"Make a release, 0.8, with them? Recommended: yes: all four timed games now
take less time than under stock PCSX2, Gran Turismo 3 for the first time."
Their answer:

> 4. Yes, we need to update README and website

0.8 is made as 0.7 was, by the scripts of ADR 0061, in the order
docs/development.md gives ("A release"):

- **The version** is 0.8 (`version.txt`), committed and pushed with ADR 0078's
  changes and records.
- **The runtime's profile of play** is made again on each system from the tree
  released, PCSX2's code with its four changes counted with it.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, each unpacked and tried as 0.7's
  were.
- **The release's runtime is timed** against stock PCSX2 v2.9.198 built as
  its releases are, before the notes quote a number; each speed claim says
  which stock PCSX2.
- **A draft pre-release on GitHub,** its notes read by the maintainer first;
  published at their word. Then their PS2Native folders made again from its
  commit and their game folders brought up to date (ADR 0078's third answer),
  and the website and the README moved to 0.8, in a commit of its own with the
  records.

The session's choices, for the maintainer to decide otherwise:

- **"Yes" is read as far as the draft,** as for 0.4 to 0.7: publishing is put to
  them with the notes. Their folders, the website and the README come after it
  without another question, those answers having been given (ADR 0078).
- **0.8 is a pre-release,** as 0.1 to 0.7 are.
- **The games are timed on the copies ADR 0075 counted anew**
  (`build\measure\kit75\games\<game>-asis`; inside WSL `jak-vut`), as for 0.7.

## Made, timed and published

`docs/app-log.md`, "0.8 (ADR 0079)", has every number. Made from `d410161`,
every test passing in the trees the downloads come from, none skipped. Against
stock PCSX2 v2.9.198 built as its releases are, its VU thread on, ten rounds in
turns: Jak and Daxter 0.91 of its time, Gran Turismo 3 0.99, Agent Under Fire
0.77, Killzone 0.92, every timed game less; under WSL 2, Jak and Daxter 0.96.

The draft on GitHub and its notes were put to the maintainer on 2026-12-05.
Their answer:

> Publish it

How it was read:

- **The session publishes the draft as it stands** (`gh release edit v0.8
  --draft=false`): done at 22:51:27 UTC, a pre-release, the tag `v0.8` on
  `d410161`.
- **Then, without another question** (ADR 0078's third and fourth answers):
  their PS2Native folders on both systems made again from that commit, their
  eight game folders given its programs (nothing was compiled), and the website
  and the README moved to 0.8, in a commit of their own with the records.

## 0.7's release files

Asked on 2026-12-05, after 0.8 was published, whether to delete 0.7's release
files, the practice being to keep only the last release's. Their answer:

> Yes

Read as for 0.6's (ADR 0077): on both systems, all but their logs, and inside
WSL its pace record. Done at 23:30 UTC: 1.83 GB on Windows, 3.12 GB inside WSL
(`docs/app-log.md`, "0.7's release files deleted (2026-12-05)").
