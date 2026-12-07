# ADR 0083: 0.10 is released

- Date: 2026-12-07
- Status: accepted (the maintainer's words, below). Being made.

## Context

0.9 was published on 2026-12-07 ([ADR 0081](0081-0-9-is-released.md)). Since
then PS2Native has
([ADR 0082](0082-a-game-compiles-at-the-menu-at-the-players-word-and-plays-it-compiled.md)):

- **Compiling at the menu:** where a session has met code that is not compiled
  yet, the menu over the game offers to compile it while the game waits, and the
  game goes on running it compiled. A session in which the player compiled so
  runs again as itself. A first compile takes 11 to 61 s on the development
  computer, a second in the same session a few seconds.

PCSX2 is v2.9.198, as in 0.9. The module version is 9, as in 0.9, and no
header a game's code includes has changed: a game's folder brought up to 0.10
compiles nothing for it.

Asked at the end of ADR 0082 whether to make a release with it, the maintainer
had chosen "After you've tried it (Recommended)".

## Decision

The maintainer's words, the same evening:

> We don't have much users, release 0.10 I'll test after.
> Also update README and update all the numbers and outdated info on the
> website. Also remove the roadmap section.

How they are read:

- **0.10 is made now and published,** before the maintainer has tried compiling
  at the menu: these words change their answer of the same day to ADR 0082.
  "Release" is read as made and published; they test it after.
- **Made as 0.9 was** (ADR 0081), by the scripts of ADR 0061, in the order
  docs/development.md gives ("A release"): the version 0.10 committed and
  pushed; both downloads made from that commit, every test passing in the trees
  they are made from, none skipped, each unpacked and tried; the release's
  runtime timed against stock PCSX2 v2.9.198 built as its releases are, with its
  VU thread on, before the notes quote a number.
- **Published once those checks pass,** without the notes put to them first:
  they asked for it released, and test after. A correction to the notes is
  marked as one, and nothing else of the release is touched.
- **The website and the README** brought up to date after it is published: the
  downloads, every number (the tests, the speed, the sizes, the dates), what
  PS2Native does now (compiling at the menu), and the website's roadmap section
  removed.

The session's choices, for the maintainer to decide otherwise:

- **The runtime's profile of play** is made again on each system from the tree
  released, as for every release since 0.4: the runtime's code changed.
- **First sessions are not compared again with 0.9's:** neither the
  interpreters nor the opening changed. The check of each download runs a
  session whole from the folder its wizard made, as before: a check, not a
  timing.
- **A pre-release,** as every version before it.
