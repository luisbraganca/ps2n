# ADR 0101: 0.15 is released

- Date: 2026-12-23
- Status: accepted (the maintainer's answer, below); being made.

## Context

0.14 was published on 2026-12-23 ([ADR 0099](0099-0-14-is-released.md)).
Since then `main` has one thing for its users:

- **ADR 0100's work:** PS2Native brings itself up to date at its user's word.
  The wizard looks for a newer release each time it opens, fetches and checks
  it at a click, the launcher puts it in place at the next start, and the games
  are then offered, compiled there and then
  ([ADR 0100](0100-ps2native-brings-itself-up-to-date.md)). With it two
  corrections of what every release so far has: a game's `toolchain` linked to
  a shared one was emptied, or written over, through the link; and on Linux a
  game that could not be played ended without a word in one case.

Nothing that runs a game changed. PCSX2 is v2.9.198 with PS2Native's seven
changes to its code, and the module version is 9, as in 0.14; the recompiler,
`runtime/` and what a game's compiled code is made from are 0.14's to the byte,
and of the host's sources only a comment differs (`host/compile_at_menu.cpp`)
beside the launcher's. So a game made by 0.14 has nothing to compile when it is
brought up to date.

0.14 and earlier look for nothing: 0.15 is still fetched by hand, by everyone.
The release after it is the first that a PS2Native finds by itself.

## Decision

Put to the maintainer on 2026-12-23 with ADR 0100's checks, three questions. The
second and the third:

> 2. **Make 0.15 with it?** I recommend yes, and soon. Nothing that runs a game
>    changed, so I would skip the PCSX2 timings. It takes about an hour and a
>    half, and the website and README text come with it. Publishing and updating
>    your own folders wait for your word.
> 3. **Delete the trial folders after 0.15 is out?** I recommend yes: about 30 GB
>    on Windows and 32 GB in WSL. They hold copies of the Jak and Daxter folder,
>    including its BIOS. I would keep the scripts and logs.

Their answer:

> 1. Yes
> 2. Yes
> 3. Yes

How it is read: 0.15 is made by the release's scripts, in the order
docs/development.md gives ("A release"), once ADR 0100's work is committed and
pushed (the first answer):

- **The version** is 0.15 (`version.txt`), committed and pushed with this
  record.
- **Both downloads** are made from the committed and pushed tree, every test
  passing in the trees they are made from, none skipped; each is unpacked and
  tried, brings a PS2Native up to date with itself, and a folder made by 0.14 is
  brought up to date by it.
- **No timing against stock PCSX2.** The notes give 0.14's figures, and say that
  they are 0.14's.
- **A draft pre-release on GitHub,** its notes read by the maintainer first. It is
  published at their word.
- **After it is published,** each at their word: their PS2Native folders and
  game folders given it, and 0.14's release files deleted. The website and the
  README move to 0.15 with what
  [ADR 0100](0100-ps2native-brings-itself-up-to-date.md) lists for them ("With
  the release that has it"). The trial's copies, `build\measure\su100` and its
  counterpart inside WSL, are deleted, their scripts and logs kept (the third
  answer).

The session's choices, for the maintainer to decide otherwise:

- **The runtime's profile of play is 0.14's,** not made again as for every
  release since 0.4: no function of the runtime changed, so every count is of
  the code it is used for, and the runtime comes out as the one that was timed.
  Looked at in the tree a release is made from, on Windows, before this record:
  the runtime built from ADR 0100's code with 0.14's profile has 0.14's 15,317
  functions and 3,634,972 instructions, the same with the addresses in them
  taken out, 362 of the functions in another order. The downloads' runtimes are
  held to 0.14's the same way on both systems. So the scripts' parts `first`,
  `training` and `profile` are left out, and the training folders keep 0.14's
  programs.
- **0.15 is a pre-release,** as every version before it. They count for the
  wizard's look for a newer one: every release so far is one (ADR 0100).
