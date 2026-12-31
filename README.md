<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/branding/logos/ps2native-horizontal-dark.png">
    <img src="assets/branding/logos/ps2native-horizontal-light.png" alt="PS2Native" width="420">
  </picture>
</h1>

<p align="center">
  <strong>PlayStation 2 games as native applications, by static recompilation.</strong>
</p>

<p align="center">
  <a href="https://luisbraganca.github.io/ps2n/">luisbraganca.github.io/ps2n</a>
  &middot;
  <a href="https://github.com/luisbraganca/ps2n/releases">Releases</a>
</p>

PS2Native (`ps2n`) converts a PlayStation 2 game into a native application.
The game's code is translated to C++ ahead of time and compiled on your own
computer, by the compiler PS2Native brings, into a folder that plays the
game. The console around that code (graphics, sound, storage, timing) is the
core of [PCSX2](https://pcsx2.net): the translated code takes the place of
PCSX2's recompilers for the console's two processors and its two vector
units.

You provide your own game and your own BIOS dump. Neither is included here,
and nothing generated from them is.

## Download

**PS2Native 0.16**, a pre-release, published on 2026-12-27:
[the release, with its notes](https://github.com/luisbraganca/ps2n/releases/tag/v0.16).

| | File | Runs on |
|---|---|---|
| Windows | `PS2Native-0.16-windows-x64.zip` | Windows 10 (version 1803 or later) or Windows 11, 64-bit |
| Linux | `PS2Native-0.16-linux-x64.tar.xz` | 64-bit Linux with glibc 2.35 or later (Ubuntu 22.04, Linux Mint 21 and later) |

Nothing to install: unpack it and start **PS2Native**. Its wizard takes five
steps: the game's disc image, in any format PCSX2 plays; the BIOS; the settings,
which are PCSX2's own pages for the game; the recompile, a few minutes, then the
game's opening played by itself, out of sight, and compiled too, so that the
first session finds it compiled (Skip ends it); and the game's folder, which
plays the game from then on. Code a session still meets for the first time runs
interpreted until it is compiled, and a notice over the picture says so where
that slows the game. Since 0.16 the game compiles it by itself while you play,
on processor cores it does not need: that takes four fast cores, or three and
four slower ones, which many laptops, with two fast cores, do not have. It can
also be compiled from the menu over the game (Esc, then **Compile new code**),
while the game waits; and what a session met is compiled into the game's own
files when you close it. A new game has two memory cards, formatted and empty.

Since 0.15 PS2Native brings itself up to date, at your word. The wizard looks
for a newer version each time it opens, fetches and checks it when you press
Install, and puts it in place at its next start. Where you have games made with
an earlier version, it then lists them, each one ticked ("Games made earlier..."
in its first step): those you leave ticked get the new programs, and what these
change of a game is compiled there and then. To look, it asks GitHub for the
list of releases, which says nothing of you, your computer or your games; a
checkbox in the first step switches that off, and a game's own programs never go
online. 0.14 and earlier do not look: fetch 0.16 by hand, unpack it beside your
earlier folder, and add that folder to the list.

It needs a processor with SSE4.1, a graphics driver with Vulkan (or another
renderer chosen in the game's settings), and about 1 GB of disk for each game
on Windows, 1.5 GB on Linux: each game's folder has its own copy of the
compiler.

## Status

PS2Native is a preview. **Thirteen games** have been tried on Windows.

- European releases include Killzone, 007: Agent Under Fire, Gran Turismo 3:
  A-Spec, Jak and Daxter: The Precursor Legacy, Silent Hill 3, Primal,
  Silent Hill 2: Director's Cut and Jak II – Renegade.
- US releases include Jak 3, SSX Tricky, Ratchet & Clank 2 – Going Commando,
  Resident Evil – Code: Veronica X and Secret Agent Clank. The last two
  have only been tried as far as their menus.

In two sessions on 0.11, Jak II kept close to the console's 50 Hz pace.
Ratchet & Clank 2 averaged 59.75 against 59.93 Hz in 67 minutes of play,
with some slowdowns. These rates measure how fast the console runs.
The game itself can draw fewer new pictures per second. See the
[session records](docs/app-log.md#jak-ii-and-ratchet--clank-2-adr-0090).
Another 33 games were made and run by scripts, without a player, and are not
counted here: their first two and a half minutes
([what they showed](docs/app-log.md#the-games-never-tried-made-and-run-and-what-they-showed-corrected-adr-0105)),
and for 31 of them five or six minutes of play on a fixed list of button
presses
([what that showed](docs/app-log.md#after-016-the-games-in-play-the-checks-made-permanent-the-io-processor-measured-five-small-faults-adr-0108)).
Other games are untried and may not work.

- **Windows x64.** Everything measured was measured there, on Windows 11, on
  the development computer. PCSX2 gives the console's second vector unit
  (VU1) a thread of its own by default, on a computer with three cores or
  more, and PS2Native does too, wherever PCSX2 would. On the maintainer's own
  sessions played back, a compiled game as 0.16 has it takes 0.75 to 0.97
  times the time of stock PCSX2 2.9.198 with its VU thread on, built as
  PCSX2's releases are: Jak and Daxter 0.90, Gran Turismo 3 0.97, Agent
  Under Fire 0.75, Killzone 0.92. Ratchet & Clank 2, which loads its code as
  it plays, took 2.86 times stock PCSX2's time in its session of 67 minutes
  with 0.11, and 1.06 times with 0.12. With 0.13 a level's first visit,
  where the game meets code not compiled yet, runs faster: Ratchet & Clank
  2's took 0.81 times the time it took with 0.12, then 12.7% less again,
  and Killzone's first fight 15.4% less. With 0.14 compiled play uses less
  of the processor: the thread that runs the game's code needed 1.0 to 2.7%
  less time at the console's pace in Ratchet & Clank 2, Jak II, Jak 3, Gran
  Turismo 3 and Killzone. With 0.16 a game compiles what it meets while it is
  played: in that session of Ratchet & Clank 2, started as a new game, under half
  a percent of the PS2's main processor's time runs interpreted, where it was 43%
  without. And loops in which a program only waits pass at once: in 20 of 35
  sessions of the 33 games above that skips more than 1% of the time beyond what
  0.15 skipped; run as fast as they go, ten of those 20 take 12 to 55% less time
  than without it, and their median against stock PCSX2 is 0.91 where it was 0.98.
  The wizard plays a new game's
  opening by itself and compiles what it met before the game is first played:
  measured with 0.9, Jak and Daxter's first session then took 35.5 s where
  stock PCSX2's took 41.8 s, Gran Turismo 3's 18.7 s where 18.3 s. What a session
  still meets for the first time can be compiled from the menu over the
  game: a first compile there took 11 s (Gran Turismo 3) to 61 s (Killzone)
  on the four timed games, a second in the same session 4 to 13 s. Each
  release's own numbers are in its notes and in
  [docs/app-log.md](docs/app-log.md).
- **Linux x64.** Built and tested only inside WSL 2 (Ubuntu 22.04) on the
  development computer so far, every test passing there, and games made and
  played there. One game was timed, Jak and Daxter: as 0.16 has it, 0.93
  times the time of stock PCSX2 with its VU thread on. The menu over a game,
  compiling from it or during play, the notice, the second controller and the
  hiding pointer have not yet been tried in a game's window there. Nothing is known to work on a
  Linux machine of its own yet.
- **What a compiled game is held to.** A run on PS2Native is compared with
  the same run on stock PCSX2 at every point where the two can be compared,
  and with recordings made on a console: 1,980 tests in the development
  build, 2,065 on Windows and 2,064 on Linux in the builds a release is made
  from. A session in which the game compiled at its menu, or while it was
  played, runs again as itself.
- **No recompiler for PS2 code is in a game's folder.** Code a session meets
  for the first time (some games load theirs from their data) runs
  interpreted, slower, with a notice over the picture where that slows the
  game, and is compiled by the folder's own compiler, a program beside the
  game and not in it: while the game plays, from the menu while it waits, or
  when you close the game. A new
  game's opening, played by the wizard, is compiled before its first
  session.

What was done and measured, step by step: the proof of concept
([docs/poc-log.md](docs/poc-log.md)), the first games
([docs/game-log.md](docs/game-log.md), [docs/phase3-report.md](docs/phase3-report.md))
and the application ([docs/app-log.md](docs/app-log.md)).

## Building it

PS2Native builds inside PCSX2's own CMake project, with PCSX2 `v2.9.198` as a
submodule that is never edited (`git submodule update --init --depth 1`).
What PS2Native changes of PCSX2's code is in [patches/pcsx2](patches/pcsx2/),
applied to copies of the files concerned when it is built.

- **Windows:** Visual Studio or its Build Tools with clang-cl, CMake and
  Ninja, and PCSX2's Windows dependency package in `deps\windows-x64`
  ([docs/poc-log.md](docs/poc-log.md) says where it comes from).
  `scripts\windows\build.ps1` builds, and `scripts\windows\test.ps1 -Bios
  <BIOS image>` runs the tests.
- **Linux:** CMake 3.25 or later, Ninja, and clang and lld (LLVM 22.1.3 in
  `deps/llvm-22.1.3-linux` is taken when it is there). `scripts/linux/build.sh`
  builds, PCSX2's dependencies with PCSX2's own script the first time, and
  `PS2N_BIOS=<BIOS image> scripts/linux/test.sh` runs the tests.

The tests that boot the console need a BIOS image of your own, and are
skipped without one. Each script's header says what its options do.
`scripts\windows\kit.ps1` and `scripts/linux/kit.sh` put together the folder
a release is made from.

## Documentation

| Document | What it holds |
|---|---|
| [docs/brief.md](docs/brief.md) | The project's goals and rules |
| [docs/phase1-feasibility.md](docs/phase1-feasibility.md) | The feasibility assessment and the architecture |
| [docs/execution-model.md](docs/execution-model.md) | How compiled code, the interpreter and the PCSX2 core run a program together |
| [docs/poc-log.md](docs/poc-log.md) | The proof of concept: what was done and measured |
| [docs/game-log.md](docs/game-log.md), [docs/phase3-report.md](docs/phase3-report.md) | The first games, and the report on them |
| [docs/phase4-proposal.md](docs/phase4-proposal.md), [docs/app-log.md](docs/app-log.md) | The application: its design, and what was done and measured |
| [docs/adr/README.md](docs/adr/README.md) | The decisions, one file each, and their index |
| [docs/development.md](docs/development.md) | How things are done: building, testing, timing, a release, a newer PCSX2 tried |
| [docs/history.md](docs/history.md) | How the project got here, phase by phase |
| [assets/branding/README.md](assets/branding/README.md) | The logo files, the colours and how to use them |
| [docs/site/README.md](docs/site/README.md) | The website: which files in `docs/` are its own, and where its numbers come from |

## License

PS2Native is free software under the GNU General Public License, version 3
or later ([LICENSE](LICENSE)). It builds on PCSX2 (GPL-3.0 or later,
Copyright PCSX2 Dev Team), which is included as PCSX2 released it, as a
submodule under `third_party/pcsx2`. PS2Native's own changes to PCSX2's code
are the patches in [patches/pcsx2](patches/pcsx2/), each saying what it
changes and why; 0.16 has all eight, 0.13 to 0.15 the first seven, 0.12 the first six, 0.8 to 0.11 the first four, 0.5 to 0.7 the first two, 0.3 and 0.4 the first, 0.2 and 0.1 none. Each
download's `licences` folder has the licence of everything in it, and where
the source of each is.

PS2Native is an independent project. It is not affiliated with the PCSX2
project or with Sony Interactive Entertainment.
