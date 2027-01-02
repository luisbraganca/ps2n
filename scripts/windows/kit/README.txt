PS2Native: a PS2 game compiled and played on this computer
==========================================================

This folder needs nothing installed: no Visual Studio, no compiler, no emulator.
It holds PS2Native.exe, the application a game is made with; the runtime that
plays a game (runtime); the tools that compile one (toolchain: LLVM's clang-cl
and lld-link, PS2Native's recompiler and headers); and make-game.ps1, which does
what PS2Native.exe does from a command line. You bring the game's disc image
and a BIOS image of your own console; both are read where they are.

What the computer needs: Windows 10 version 1803 or later, or Windows 11,
64-bit (winver says which); a processor with SSE4.1 (Intel from 2008, AMD from
2011); a graphics driver with Vulkan, or else choose another renderer in the
game's settings; about 1 GB of free disk for each game; and, while it compiles,
up to about 0.6 GB of memory for each processor.

Make a game: start PS2Native.exe, and follow its five steps.

  1. The game: the disc image of your own disc, in any format PCSX2 plays
     (.iso, .chd, .cso or .zso, .bin, .img or .mdf, .gz; for a .bin, its .cue
     sheet does too). PS2Native recognizes it with PCSX2's database, and finds
     the executables on it; each is compiled, but those you leave out (a
     game's other languages): one left out runs interpreted, slower, until the
     game has compiled what a session met of it.
  2. The BIOS: an image dumped from your own console.
  3. The settings: PCSX2's own settings for the game, each at PCSX2's default
     but for PS2Native's (Vulkan, three times the console's resolution, a 16:9
     picture, the widescreen and frame-rate patches). What PS2Native carries out in PCSX2's
     place, the processors and the time they count, is shown but fixed.
  4. The recompile: a few minutes, every processor at work. Then the game's
     opening plays by itself, out of sight, for up to about five minutes, and
     what it met is compiled too (Skip ends it early).
  5. The game's folder: games\<name>, which plays it.

A game's widescreen and frame-rate patches come from PCSX2's own archive of
them, patches.zip, which PS2Native does not ship: an installed PCSX2's is taken
by itself. Where PCSX2 is not installed, the settings step offers to fetch it,
at your word, from PCSX2's patches project on GitHub (the file PCSX2 itself
comes with), or to take a patches.zip you have; it is kept in this folder
(patches\) for the games made after. The game's own patch file is copied into
its folder. Without it the game plays as its disc has it, 4:3.

The game's folder plays it: start <name>.exe there (double-click it, or make a
shortcut to it). Beside it are its modules, a copy of the runtime, a copy of
the toolchain (toolchain, about 200 MB, which the game compiles new code with),
settings.txt (what the runtime is started with: the disc image and the BIOS
image, read where they were when the folder was made, one option to a line),
make.txt (how its modules are made), and the game's own settings and patch file
in data\PCSX2 (what PS2Native fixes, set there by hand, makes the game refuse to
start and say which it is). In the folder too are its memory cards (two, formatted
and empty when the game is made) and the console's settings (data), every session
played, written down to be run again with what it had to interpret (sessions), and
last-run.log, what the runtime said the last time; when it could not play the
game, <name>.exe says why. The folder can be moved or copied whole; work\, the
generated code, can be deleted (the next compile then compiles everything again).
It holds code translated from your game and your BIOS: it is yours alone, not to
be given to anyone.

A game's first session can be slower than the console wherever it meets code no
compile has seen: the vector units' and the I/O processor's code, and the code
a game loads from its own data rather than from an executable on the disc (Gran
Turismo 3 does). The game compiles such code while you play it, with the
toolchain in its folder, on processor cores it does without itself: first what
it spends its time in, then the rest, each in use as soon as it is ready. That
takes four fast cores, or three and four slower ones. Many laptops have two fast
cores beside their slower ones, which is too few: there, as with any fewer, the
code waits for the compiles below. Where the game falls behind the console's
pace while it runs such code, a notice in the top left corner of its picture
says so. Esc, then "Compile new code", compiles all of it there and then, while
the game waits.

The session writes that code down all the same, and when you close the game's
window the game compiles it into its own modules, in a small window that says how
far it has got: a few minutes, every processor at work. From its next start the
game has it. "Later", or closing that window, stops the compile, what it
compiled kept; the game never starts with anything left to compile, so its next
start compiles the rest first, in the same window, and the game starts when
that is done (Later there leaves it unstarted). A session that met nothing new
compiles nothing and shows nothing. Making the game again with PS2Native.exe
from the same disc image compiles it too, and keeps the folder's settings, its
memory cards and its sessions.

Once for a game, after a session of at least 3 minutes, the game also compiles
itself for how you play it, in the same window: that session is run again out
of sight, up to its first 10 minutes, counting what the game's code does most,
and the game is compiled again with what was counted (several minutes, every
processor at work). Later there puts it off to the end of another session; it
never keeps the game from starting.

PS2Native brings itself up to date, at your word. Each time PS2Native.exe opens
it asks GitHub for the list of PS2Native's releases, and says in its first step
when a newer one is out. The request says nothing of you, your computer or your
games (GitHub sees the internet address it comes from, as for any page there),
and "Look for a newer PS2Native each time this opens", in that step, switches it
off. Install fetches that release's download, holds it to the size and the
SHA-256 GitHub gives for it, and unpacks it into update\ in this folder (about
0.7 GB of free disk while it does). Restart now, or the next start, puts it in
the place of this one: runtime\, toolchain\ and licences\ whole, and the files
beside them, make-game.ps1 and this one too. Keep nothing of your own in those.
Your games, patches\ and anything else of yours in this folder stay as they are,
and where the newer one does not come up, this one is put back. A game never
looks for anything newer itself. version.txt says which PS2Native this is.

A game made with an earlier PS2Native keeps the programs it was made with: its
folder has its own copy of them. "Games made earlier..." in the first step, which
opens by itself once after PS2Native was brought up to date, lists the games in
this folder's games\ and those of any folder you add (an earlier PS2Native's
folder, or a game's folder wherever it is), and gives those you tick this
version's programs: the runtime, the launcher and the toolchain. What they
change of a game is compiled again there and then, one game after the other,
which can take a few minutes for each, and can be nothing; what you stop, the
game compiles before it next starts. Its saves, its settings and its sessions
stay as they are. programs.txt in a game's folder says which PS2Native's its
programs are.

In the window: the keyboard and the first controller play; F11 or Alt+Enter
covers the screen, where the pointer hides once it is still or clicked, until
it moves; closing the window ends the session.

From a command line, from a PowerShell window in this folder:

    powershell -ExecutionPolicy Bypass -File .\make-game.ps1 -Image <disc image> -Bios <BIOS image> -Title Killzone -Play

For a game made of several executables that it loads itself (Agent Under Fire),
name them, and give what earlier sessions had to interpret, if you have it:

    powershell -ExecutionPolicy Bypass -File .\make-game.ps1 -Image <disc image> -Bios <BIOS image> `
        -Title 'Agent Under Fire' -More MOVIE.ELF,ACTION.UK,DRIVING.ELF -Captures <folder> -Play

Licences: licences\ has the licence of everything in this folder, and
licences\README.txt says which is which and where the source of each is
(PS2Native and PCSX2: GPL-3.0; Qt: LGPL-3.0; LLVM: Apache-2.0 with LLVM
exceptions; the other libraries in runtime\, PCSX2's dependencies, under their
own). Microsoft's C++ runtime libraries in runtime\ and toolchain\bin come from
Visual Studio's redistributable files, under Microsoft's terms.
