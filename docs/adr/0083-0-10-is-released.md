# ADR 0083: 0.10 is released

- Date: 2026-12-07
- Status: accepted (the maintainer's words, below); published on 2026-12-08.

## Context

0.9 was published on 2026-12-07 ([ADR 0081](0081-0-9-is-released.md)). Since
then PS2Native has
([ADR 0082](0082-a-game-compiles-at-the-menu-at-the-players-word-and-plays-it-compiled.md)):

- **Compiling at the menu:** where a session has met code that is not compiled
  yet, the menu over the game offers to compile it while the game waits, and the
  game goes on running it compiled. A session in which the player compiled so
  runs again as itself. A first compile takes 11 to 61 s on the development
  computer, a second in the same session 4 to 13 s.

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

## Made and tried (2026-12-07)

Both downloads were made from `888c9f7`, the tree differing from it in no file,
by the parts of docs/development.md ("A release"), each on its own system:

- **The tests,** none skipped: 1,501 passed on Windows and 1,500 on Linux in the
  trees the downloads are made from, thirteen comparisons disabled (those of
  `dma/vif/stcycl` in a runtime built with link-time optimization); 1,440 of
  1,440 in Linux's development tree.
- **Each download, unpacked,** made Jak and Daxter from its disc image with its
  wizard, the opening played and compiled, and the maintainer's session ran
  whole from that folder as the session at every one of its 167 fingerprints.
- **A folder 0.9's download made,** brought up to date by 0.10's wizard,
  compiled nothing and ran as the session.

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.10-windows-x64.zip` | 115,572,640 | `4320cf4418405a7f6e65ccfdf1bf4214d0703e9fd91228854cb39793fa592368` |
| `PS2Native-0.10-linux-x64.tar.xz` | 145,253,068 | `5f0fc1d5eb8dcd5b5abddf02f1ffb88dfc5d1bbe6141e40d4eb7c1a1ea5e45af` |

docs/app-log.md, "0.10 (ADR 0083)", has the rest.

## Timed and published (2026-12-08)

- **Timed** alone on the computer, ten rounds in turns, against stock PCSX2
  v2.9.198 built as its releases are, with its VU thread on: Jak and Daxter
  0.92, Gran Turismo 3 0.99, Agent Under Fire 0.76, Killzone 0.94 (0.9: 0.91,
  0.99, 0.77, 0.93); under WSL 2, Jak and Daxter 0.97 (0.9: 0.96).
- **Published** at 00:34:37 UTC by the session, a pre-release, the tag `v0.10`
  on `888c9f7`, its notes as written (not put to the maintainer first, at their
  word).
- **The website and the README** brought up to date the same night, the
  roadmap section removed.

## Their folders, and 0.9's files (2026-12-08)

Asked once 0.10 was published, two questions, each with its recommendation:
"Give them 0.10's own released programs now?" and "Delete 0.9's (logs kept)?".
The maintainer's answers:

> Yes, give them 0.10 (Recommended)

> Yes, delete them (Recommended)

Read as asked: their PS2Native folders on both systems made again from
`888c9f7` and their ten game folders given its programs, nothing compiled,
every game with a session checked; and 0.9's release files deleted on both
systems but for their logs, as 0.8's were. Both done the same morning;
docs/app-log.md, "Their folders given 0.10, and 0.9's release files deleted
(2026-12-08)", has what each found.
