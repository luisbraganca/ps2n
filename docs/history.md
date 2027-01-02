# How PS2Native got here

A record of what was done and decided, phase by phase, as each session wrote
it into `CLAUDE.md` on the day. It was moved here on 2026-11-27
([ADR 0061](adr/0061-maintenance-tools-a-newer-pcsx2-tried-by-one-command-the-releases-scripts-in-the-repository-claude-md-cut.md)),
word for word, and put in the order things happened.

**It says what was true when it was written.** "Is next", "under way" and "so
far" in it speak of their own day. Where things stand now is at the top of
[`CLAUDE.md`](../CLAUDE.md). The detail of every step is in the logs
([poc-log.md](poc-log.md), [game-log.md](game-log.md),
[app-log.md](app-log.md)), and every decision in [adr/](adr/README.md).

A step adds a short paragraph at the end of its phase here: what was asked,
what was done, what was measured, and where the log has the rest.

## Phase 1: the references examined


| Project | Revision |
|---|---|
| PCSX2 | tag `v2.9.170`, commit `a886f8ef` |
| AnyPS5 | `3c9276b7` |
| PS2Recomp | `e5636981` |
| PS2 Web Recomp | `76554ba4` |
| ps2autotests | `97469ffb` |

They were cloned into a temporary directory for that session and are not part
of this repository.


## Phase 2: the proof of concept

Phase 2 (proof of concept) is done on Windows; its Linux step (P5) is
deferred by the maintainer. Its steps and criteria are in section 14 of the
assessment, and [docs/poc-log.md](poc-log.md) records what was done and
measured. Its last section lists the questions that are open, those waiting
for the maintainer first. Record every decision the maintainer makes as an
architecture decision record under `docs/adr/`.

## The first game's files

The game is the maintainer's own copy, used where it is: the disc image and
the files extracted from it are in `C:\ps2\killzone`. Read them, never copy
them, and keep everything generated from them (C++, captures, pictures) in
the git-ignored build tree.

## Phase 3: the first real game

What follows is Phase 3's history. [docs/game-log.md](game-log.md) has its steps, their pass
criteria and what has been measured; its status table at the top says where
things stand. On 2026-11-12 every step was done as far as the game's first
level, the maintainer had played it, and the compiled game took 1.35 times
stock PCSX2's time. The maintainer then chose a speed step inside the phase
(G6, ADR 0015), which ended on 2026-11-12 with the compiled game at 1.21 to
1.23 times stock PCSX2's time. The next step, G7 (ADR 0016), was done on
2026-11-12: the game's VU0 instructions have semantics of PS2Native's own,
which the self-test holds to PCSX2's recompiler, and the level run is still
the stock run, at 1.21 times its time. G9 (ADR 0018), done on 2026-11-12
in a worktree of its own, has compiled code carry out the VU0 instructions
itself where their block lets it: 1.19 times stock PCSX2's time. G8 (ADR
0017), done on 2026-11-12 and rebased onto G9, compiles the BIOS's EE code
ahead of time, from the dump the build is given: 51 of its instructions are
still interpreted, at boot, and the level run takes 1.18 times stock
PCSX2's time. G10 (ADR 0019), performance as the maintainer's research lays
it out, is under way, in the worktree `..\ps2n-vu0` (branch `perf`) and in
the main tree beside it (ADR 0021): profile-guided optimization of the
generated code, loops that have reached a fixed point skipped, the COP2
instructions carried out by compiled code, calls through a register made
by compiled code itself, and the way a load or store seldom takes made
short (the game's code 14% smaller). All of it together, with
profile-guided optimization, takes the level run to 1.04 times stock
PCSX2's time (play alone 1.04), still the stock run. On 2026-11-13 a third
session, in the main tree, measured the website's two speed charts again
(the first 4,200 frames 1.09 times stock PCSX2's time with nothing drawn,
from 1.35) and made `lq` and `sq` loads and stores on the locals and a block
start's call of the runtime one of one argument: the level run the same,
1.04, the host 12 MB smaller. The same day, at the maintainer's word, the
FPU's arithmetic: its registers held in SSE registers, and the bits its
additions keep past the guard bit looked up instead of branched to. With
profile-guided optimization the level run takes 1.01 times stock PCSX2's
time, its play as long as stock PCSX2's, still the stock run; there the
maintainer ended G10. Then, at the maintainer's word, step G11 (ADR 0022):
the vector units' micro programs compiled ahead of time, begun with a
measurement (`ps2n-host -vu-report`). In play VU1's micro memory is
rewritten about 40 times a frame, with 208 distinct pieces of code written
at 5,405 places, which PCSX2's VU recompiler makes 6,088 programs of; the
vector units took about a third of play's CPU-thread time. Then, by the
maintainer's choice, VU1's registers held to the stock run at every sync
point, and PS2Native's own VU interpreter (`runtime/vu_interp.h`) before
the translator. On 2026-11-13 the interpreter gave microVU's results on
16,000 random micro programs (`selftest/tables-and-semantics`), which took
following microVU's register allocation, VI and XMM, as well as its
instructions; and with both VUs on it the level run is the stock run at
every one of its 93,221,937 sync points, VU0's and VU1's registers
included. On 2026-11-14 the translator: what microVU's second pass decides
for a block is made once, as a list of steps (the block's plan,
`core/include/ps2n/vu_plan.h`), the same for the same code wherever the
game writes it, and each plan is compiled ahead of time as one C++
function (`ps2n-recomp vu`), which the host finds by a fingerprint of the
plan; blocks go on to each other as microVU's do, and the program at a
start or a jump is not looked for where it cannot have changed. Over the
level run VU1's 42,173 blocks in 6,088 programs have 589 plans, and after
one run and one rebuild every block run is compiled code's: nothing of the
game's micro code is interpreted, and nothing of it runs on PCSX2's VU
recompiler. 20,000 random micro programs give microVU's results, 1,500 of
them on compiled blocks alone; every test passes (468), PS2Native's
configurations on its own VU provider; the level run is the stock run at
every sync point, VU0's and VU1's registers included, and takes 0.97 times
stock PCSX2's time, its play 0.95. G11's pass criterion is met. Then, at
the maintainer's word on 2026-11-14 ("Let's work on the I/O processor"),
step G12 (ADR 0023): the IOP's code, the BIOS's modules and the game's,
compiled ahead of time, begun with a measurement (`ps2n-host -iop-report`).
Over the level run the IOP runs about 10,600 small blocks of code, nearly
all of them formed in the first 250 frames; 85% of its cycles pass in
stretches that end where its kernel's idle loop is, and the host spends
16% of the run in its provider, most of it around the IOP's code and not
in it. The IOP's place and registers are held to the stock run at every
sync point, as the EE's and the VUs' are. PS2Native's IOP provider
(`runtime/iop_provider.h`) keeps the record of blocks PCSX2's IOP
recompiler keeps, and carries a block out by its interpreter or by the
function a build compiled for it (`ps2n-recomp iop`), which it finds by a
fingerprint of the block's instructions wherever the IOP's kernel loaded
them. After one run and one rebuild every one of the level run's 911
million block runs of IOP code is compiled code's (8,023 blocks): nothing
of the IOP's code is interpreted, and nothing of it runs on PCSX2's IOP
recompiler. 4,000 random IOP programs give that recompiler's results,
1,500 of them on compiled blocks alone; every test passes (469),
PS2Native's configurations on its own IOP provider; the level run is the
stock run at every sync point, the IOP's place and registers included,
once both runs start with the console's clock at the same time
(`ps2n-host -clock`), and takes what it took with PCSX2's IOP recompiler
under it: 0.97 times stock PCSX2's time, its play 0.95. G12's pass
criterion is met: in the run into the first level no recompiler of
PCSX2's for PS2 code carries anything out, and none of ADR 0003's
stand-ins is in use. The next step, at the maintainer's word the same day
(ADR 0024), is G13: further into the game before Phase 3 ends, the
maintainer playing on in the window and what each session had to
interpret compiled into the next build. The first session, the same
evening (2 minutes 48 seconds, into the first level, on PCSX2's hardware
renderer), interpreted none of the game's EE code, 26 blocks of VU1's
micro code and 791 blocks of the IOP's, 772 of them in the memory card's
modules (the scripted runs have no memory card). They are compiled into
the build since; every test passes, and the scripted runs are still the
stock run and the interpreted run. At the maintainer's word the same
night: sessions are recorded, to be run again and compared as the
scripted runs are (ADR 0024), and the steps after G13 are G14 to G16
(ADR 0025): the window's defaults (Vulkan, a picture of 1920 by 1080, the
game drawn at three times the console's resolution), then PCSX2's
patches, with a game's widescreen and frame-rate patches applied by
default when there are any. G14 was done that night: the window's
defaults are PCSX2's Vulkan renderer, three times the console's
resolution and a picture of 1920 by 1080, full screen where a window that
size does not fit, the maintainer's choice. G15 the next day: the game's
widescreen patch applied by default, taken from the installed PCSX2's
archive; Killzone in 16:9, nothing of its code interpreted, and a run with
the patch is the stock run with it, the FPU's sign of a zero aside, and
the interpreted run. G16 the same day: the game's frame-rate patch applied
by default with it (the group of its patch file whose name says FPS, none
where several do), at first without the EE overclock its note asks for.
In the first level Killzone shows 41 new pictures a second where it showed
25; the code the patch changes is compiled as a second version of its
function, nothing interpreted after one rebuild; a run with both patches
is the stock run with them, the FPU's sign of a zero aside, and the
interpreted run, and takes 1.00 times stock PCSX2's time with the same
patches, its play 0.98 (without them 0.975 and 0.95, as before); in the
window the console's pace, as stock PCSX2 keeps it. G17 the same day, at
the maintainer's word: the EE overclock a patch asks for in its note
applied with it (130% for Killzone, with which stock PCSX2 shows 46 new
pictures a second in play where 41), and time counted as PCSX2's
recompiler counts it at that setting, at every rate it has (every test
program held to stock PCSX2 at five of them; 519 tests, all passing). The
level run with both patches and the overclock is the stock run with them,
the FPU's sign of a zero aside, and the interpreted run, nothing of it
interpreted after one rebuild, and takes 1.00 times stock PCSX2's time
with the same setting, its play 0.98, a block's cost read from a table
made when the setting is read (calling PCSX2's formula at every block's
end took 1.22); in the window the console's pace. A session run again now
gets a new memory card where it began without one, as the window did. G18
the same evening, at the maintainer's word ("let me test using agent under
fire"; then "Build multi-program support", ADR 0026): a second game,
*Agent Under Fire*, prepared for the maintainer to play, and games made of
several executables. Its boot executable loads three others itself, over
the same addresses, which PCSX2 never sees: each is now compiled ahead of
time, and the runtime tells from memory which is loaded (a test program
does the same; 533 tests, all passing). Over a script into its first
mission nothing of it is interpreted; the run is the stock run at every
sync point, every register included, and the interpreted run, and takes
1.19 times stock PCSX2's time without profile-guided optimization; in the
window the console's pace. The build tree holds its EE code in place of
Killzone's. On 2026-11-16 the maintainer played its first two missions:
HUD artifacts that stock PCSX2 shows too are left to PCSX2 (ADR 0026);
what the session had to interpret is compiled in since, and the session
run again is the stock run in place and time at every sync point (VU0's
FBRST aside, where PS2Native follows the console) and takes 1.13 times its
time; the explosion that slowed the session down, its micro code
interpreted then, takes 0.46 of the console's time now. In the second
session, the fourth mission slowed down: it waits in a small loop whose
page is not write-protected, and compiled code asked the runtime about its
blocks at every execution, 7.6 times stock PCSX2's time. At the
maintainer's word ("Fix it"; "we really need to fix this") the image's
table names such a block by a record of the runtime's, and compiled code
has its words compared at every execution as PCSX2's code does
(`checkedAnswer`): the mission takes 0.27 of the console's time at the
median, from 1.13, 1.8 times stock PCSX2's, and the session run again is
the stock run in place and time at every sync point. The third session
(the fifth mission) kept the console's pace in the window. G13 goes on as
the maintainer plays further. Asked what next, the session recommended
closing Phase 3 and going on to Phase 4; at the maintainer's "Yes" it wrote
the Phase 3 report ([docs/phase3-report.md](phase3-report.md)):
compatibility, the comparisons with stock PCSX2, visual issues,
performance, regressions, limitations, and what Phase 4 has to decide
first. At the maintainer's word ("1. Yes"), Phase 3 ended there and
Phase 4 began (ADR 0027).

## Phase 4: the user application

Phase 3 (the first real game: Killzone, then a second) ran from
2026-11-11 to 2026-11-16; its report is
[docs/phase3-report.md](phase3-report.md). Phase 4 (the user
application) was approved on 2026-11-16 (ADR 0027), and the maintainer
decided its design the same day ([docs/phase4-proposal.md](phase4-proposal.md),
ADR 0028): the wizard brings its own `clang` and `lld`, a game's code is
compiled on the user's computer into a module that a prebuilt runtime
loads, a packaged game is a folder, the wizard is Qt 6, Windows first. Its
steps are P4.1 to P4.7, each with its pass criterion
([docs/app-log.md](app-log.md)). The first, P4.1, was measured the
same day: with the compiled code in a module of its own that the host
loads (`build.ps1 -Module on`), every test passes and Agent Under Fire
takes the time it takes with the code built into the host. The maintainer
chose a loader of PS2Native's own, which would let compiled code reach the
core's variables without the import table, if it made the game faster, and
the import table otherwise. The code such a loader would give measured
slower on 2026-11-17 (ADR 0029), so a module reaches the runtime through
its import table; P4.1 is done. P4.2 was done the same day: the generated
code is compiled against PS2Native's own description of what it reaches of
PCSX2's core (`ps2n/pcsx2_layout.h`, compared with PCSX2's own when the
runtime is built and when the host starts), with no system header and no
standard library, into four modules (the programs' EE code, the BIOS's,
the micro code, the IOP's code) linked with the host's import library and
nothing else; every test passes in all three build trees, Agent Under
Fire's script is the stock run at every sync point from them, the
maintainer's sessions replay at every fingerprint, and they take what
P4.1's module took. P4.3, the toolchain the wizard brings, was done the
same day: LLVM's own 22.1.3 at the maintainer's choice (ADR 0030), a folder
of 254 MB (`scripts\windows\kit.ps1`) whose one command compiles Agent
Under Fire from its disc image; on the maintainer's Windows 10 laptop,
without Visual Studio, it compiled the game in about 8 minutes into code
the same byte for byte as this computer's, and the game played there for 15
minutes within 3% of the console's pace, a run this computer replays at
every fingerprint. That run found what a session record lacked (the patches
as applied, the BIOS's ROM1 and ROM2), put right. P4.4, the packaged game,
was done the same day, with Microsoft's C++ runtime in the folder at the
maintainer's choice (ADR 0031): a game is a folder that plays it
(`make-game.ps1 -Title`), started from a launcher named after the game,
which starts the runtime beside it with the folder's settings, without a
console; Killzone and Agent Under Fire played from their folders at the
console's pace, nothing of their code interpreted, and the development
host's sessions run again from them (the maintainer's four of Agent Under
Fire among them) are the sessions at every fingerprint, and the other way
round. Killzone's code needed a module to
have its own stack probe (`__chkstk`, `runtime/module_entry.cpp`), which a
test of the module tree holds. P4.5, the wizard, is under way: at the
maintainer's word it goes through all of PCSX2's settings that apply to a
game (ADR 0032), PCSX2's own per-game pages compiled unchanged into
`ps2n-wizard` (`wizard/`), what PS2Native carries out in PCSX2's place shown
but fixed; a game's settings are a file in its folder that the runtime
reads (`ps2n-host -packaged`); the five steps make a game from its disc
image into a folder that plays it, `PS2Native.exe` at the root of the
folder `kit.ps1` makes (Agent Under Fire in 336 seconds, every default
accepted, played from its folder at the console's pace). On 2026-11-18
the maintainer made a game the project had never run with it, *Gran
Turismo 3* (`SCES-50294`), without a command line: its boot executable is
a loader, the game's code is loaded from its data, so the first session
interpreted it and was slow (47.6 frames a second of 60); the folder made
again from what the session wrote down runs that session in a fifth of the
console's time, nothing interpreted, the session at every fingerprint, and
the maintainer played it from it at the console's pace (59.69 of 60). A
session in a folder now writes the BIOS's capture too, and the aspect
ratio is 16:9 by default (ADR 0032). P4.5 is done, the maintainer's run
counted for its criterion (ADR 0033); what was left of it is a step of its
own, P4.8, the folder for others, done before the folder goes to anyone but
the maintainer. P4.6, new code in play, met its criterion the same day: at
the maintainer's choice every game's folder carries its own toolchain (ADR
0034), and when a session ends its launcher starts `ps2n-remake`, which
compiles what the session met, only what changed, in the background, with
an icon and a notification, for the next start; in a fresh folder of Gran
Turismo 3 everything its first session interpreted was compiled at the
next start. At the maintainer's word, having tried it (ADR 0035), a
notification says at once that it compiles and another when it is done,
and a notice over the picture says when the game runs code met for the
first time. The maintainer then played a fourth game made with the
wizard, *Jak and Daxter* (`SCES-50361`), from its folder: 39 minutes and
then 23 at the console's pace, 0.17% and then 0.04% of the EE's cycles
interpreted, what each session met compiled about a minute after it. P4.8,
the folder for others, is next, before P4.7, at the maintainer's word, and
was begun the same day (ADR 0036): a disc in any format PCSX2 plays, read
through PCSX2's own readers by the runtime (`ps2n-host -disc-executables`,
`-disc-extract`); the executables compiled chosen in the wizard's first
step; PCSX2's archive of patches fetched at the user's word where PCSX2 is
not installed, or given; a fixed setting written into a game's settings
file refused by the runtime; and the licence of everything in the folder
(`licences\`, Qt's made from Qt's own SBOMs). On this computer the wizard
made a fifth game the project had never run, *Silent Hill 3*
(`SLES-51434`), from the maintainer's `.chd`, as on a computer without
PCSX2, its patches fetched, in 155 seconds, once the recompiler cut into
pieces a function it had made of a megabyte of the game's data (its
executable one segment, data with code). The maintainer ran the criterion
the same evening on their Windows 10 computer, which has no PCSX2: Silent
Hill 3 made there with the wizard from its `.chd`, its patches fetched at
the button, four sessions played ("Everything went flawlessly"); P4.8 is
done (ADR 0037). With it, at the maintainer's word, a game does not play
while it compiles: started while its own recompile compiles, its launcher
waits for the compile, in a window that says so, and then plays with it,
which the maintainer confirmed the next day. P4.7, Linux, the step left,
is next, at the maintainer's word ("4. Ok", 2026-11-19), built and tested
first on a Linux inside this computer, WSL 2 with Ubuntu 22.04 (ADR 0038).
It was begun the same day: PS2Native builds on Linux with LLVM's 22.1.3 and
PCSX2's own dependencies, and every test passes there (534), the compiled
code in the host and in shared objects of its own; the game's window is an
X11 one, the notice over its picture; the launcher, the wizard and the
recompile work there (`wizard/platform.h`), and `scripts/linux/kit.sh` puts
the Linux folder together, with the libraries a desktop Linux may not have
taken from Ubuntu 22.04 into it. With it, inside that Linux, Silent Hill 3
was made from the maintainer's `.chd` as without PCSX2 (123 s), played from
its folder by its own launcher at the console's pace, what its first
session met compiled in the background and taken at the next start, and the
launcher waited for that compile when started during it. The maintainer's
run on their own Linux machine is next. Found with it:
the notice over a game covering the screen on Windows showed only at a
session's start, which disallowing exclusive full screen put right (ADR
0039). Then, at the maintainer's word (ADR 0040), a game no longer compiles
in the background: what a session met is compiled at once in a window of
its own, in front, with Later, which closing it is too; and the game never
starts with anything left to compile: before it starts, it compiles what is
left in the same window, Later there leaving it unstarted. Checked on
Windows and inside the Linux. The Linux laptop not being the maintainer's
to use, their own run inside this computer's WSL counts for P4.7 (ADR
0041), on OpenGL there (the RTX through Mesa's D3D12 driver: Silent Hill 3
at the console's pace), Linux then described as tested under WSL 2; a
desktop shortcut starts the Linux `PS2Native` for it. The maintainer made
Jak and Daxter with it and played five sessions, what each met compiled in
its window, the later ones on compiled code alone at about 90% of the
console's pace inside WSL; WSL's OpenGL leaves parts of characters
transparent, which PCSX2's software renderer does not. At their words ("I
guess it's good"; "Let's create releases on Github") P4.7 is done, and with
it every step of Phase 4; releases go on GitHub, the first 0.1 (ADR 0042),
the version the file `version.txt`, which the maintainer published on
2026-11-19. On 2026-11-20, at the maintainer's word, a speed step (ADR
0043), measured in the configuration users get, a game's folder (copies in
`build\measure`, never the maintainer's own): compiled games took 1.07 to
1.24 times stock PCSX2's time on the maintainer's sessions run again, and
take 1.06 to 1.19 after the changes kept (compiled code's accesses to
devices, the parallel instructions in SSE); with the EE's and the IOP's
interpreters made faster, Gran Turismo 3's first session takes 77.5 s
where 108.8 s, and 6% less again
where other games' folders give a new game the BIOS's kernel they met (the
wizard, `BiosCapturesBeside`). A profile of another session gave Jak and
Daxter 7.5% more; at the maintainer's word a game's folder learns from its
user's own play (ADR 0044): the order of its functions, as its sessions ran
them, is in since 2026-11-21 (about 0.4%, measured with care; a first link
by hand had seemed to give 2.0%); a profile sampled while the game plays,
tried the same day, gave nothing that shows (clang could place a quarter of
it: Windows' line tables have no discriminators); at the maintainer's word
(ADR 0045) a folder takes its profile by counting instead, which gave the
7.5%: after a session of at least 3 minutes, once per game, on a run again
of its first 3 minutes without a window, never keeping the game from
starting, measured on a second game (Gran Turismo 3) before it goes into a
folder. Measured and built the same day, counted at clang's IR level
(`-fprofile-generate`, 8.4% where the front end's gave 6.7%): through a
folder's own path, after a session of the maintainer's, Jak and Daxter's
round took 174 s and the game 8.0% less time, Gran Turismo 3's 95 s and
3.6%; the same path runs on Linux under WSL 2, every test passing there and
on Windows. The docs/app-log.md section "The speed step" has every number.
Then, at the maintainer's word ("Speed: match PCSX2", ADR 0046), compiled
games as users get them (a folder with its own counts) were measured against
stock PCSX2: 1.06 to 1.11 times its time (Silent Hill 3's start-up 1.25).
Kept since: what PCSX2's recompiler decides of a COP2 instruction decided by
the recompiler where every block compiled code can run it in agrees, the
runtime comparing before a block runs (`core/include/ps2n/rec_cop2.h`; Jak
and Daxter 8.2% less without counts); and a micro program's run entered at
less cost (Jak and Daxter 1.5 to 2%). Tried and taken out: accesses to
devices asking only where they may fault, and an IOP block's way out at less
cost. As users get them now: Jak and Daxter 1.04, Gran Turismo 3 1.06, Agent
Under Fire 1.08, Killzone 1.05 (not counted). A folder's compile now counts
its toolchain in what it compiled from, so a folder brought up to date
compiles itself again. The maintainer's answers the same day ("1. Yes",
"2. Yes", "3. Ok"): committed and pushed, the new programs into their game
folders, and next the runtime itself (PS2Native's runtime and PCSX2's core,
34% to 50% of a run's processor thread) built with a profile of play,
measured first, against stock PCSX2 built without one. Measured that night:
PCSX2's own releases are built with link-time optimization, which the build
here had left out; stock PCSX2 built so takes 1.5 to 4% less time, and against
it compiled games as users have them take 1.07 to 1.11 times its time. With
the runtime built with link-time optimization and a profile of play (the
functions no training run ran left out of it) they take 0.99 to 1.00 times
it, a game the profile never saw nearly as little, and a game's first session
11% less than today. The folders were brought up to date the same evening.
Every test passes with such a runtime on Windows and on Linux but three
comparisons of one console-recorded program, disabled there for a defect of
PCSX2's found with it (its interpreted masked VIF unpack reads its mask tables
128 bytes low). The build's options for it are in, off by default
(`build.ps1 -RuntimeLto`, `-RuntimePgo`). The maintainer's answers on
2026-11-22 (ADR 0047: "1. Yes", "2. Yes", "3. Yes", "4. Yes, write the text,
I'll change it", "5. Yes", "6. Yes", "7. Ok do it"): stock PCSX2 is timed built
as its releases are, without a profile, and the website's chart is corrected to
it; a release's runtime is built with link-time optimization and the profile of
play, and the tree the folder is made from is built so; the maintainer's game
folders get that runtime; the maintainer tells PCSX2 of the defect themselves
(the session wrote no text for it, ADR 0010); what was measured is committed
and pushed; a folder counts its profile after a session of 3 minutes of the
game's own time (9,000 frames at 50 frames a second); and 0.2 is next, with a
way to bring the game folders of an earlier version up to date. Built the
same day: the runtime writes a session's frames a second down and a folder
counts by them (a measurement folder of Killzone counted for the first time;
the maintainer's own counts after its next session of 3 minutes, once it has
the new programs); the profile is
made by the repository's own scripts (`runtime-profile.ps1`, `.sh`), on Linux
too, where every session of the maintainer's written down on Windows runs
again as the session; and, measured again as 0.2 has it, compiled games take
0.98 (Jak and Daxter), 1.00 (Gran Turismo 3), 0.99 (Agent Under Fire) and 0.92
(Killzone, whose counts fit its timed session better than a user's would)
times the time of stock PCSX2 as released, and a first session 10 to 15% less
than on 2026-11-20. Timed on Linux for the first time, under WSL 2, where a
run's time repeats to about 1%: Jak and Daxter 1.05 times stock PCSX2's time
as 0.2 has it (1.23 as 0.1 had it), not at PCSX2's time there, why not known
yet. The wizard brings a game's folder made with an earlier
PS2Native up to date (ADR 0048, "Games made earlier..." in its first step): the
folder is given this version's programs and compiles its game again before it
next starts; tried on a folder made by 0.1 as released, on Windows and on
Linux. The version is 0.2 (`version.txt`). The maintainer's answers the same
day (ADR 0049: "1. Yes", "2. Yes, prepare the release", "3. Yes", "4. Do all
seven", "5. After"): committed and pushed; 0.2 released from that commit, both
downloads made from it and the release a draft on GitHub that the maintainer
reads and publishes; a folder brought up to date with another toolchain counts
its profile once more after a session; the session brings the maintainer's own
seven game folders up to date; and why a compiled game takes more than stock
PCSX2's time on Linux is looked for after 0.2 is out. docs/app-log.md,
"Compiled games against PCSX2, as users get them" and "0.2: a game's folder
brought up to date". Done the same day: both
downloads made from the commit `4b45373`, every test passing in the trees
they were made from, each unpacked and tried (its wizard made a game, and a
session of the maintainer's run again from that folder was the session at
every fingerprint); the release a draft on GitHub, which the session
published the same day at the maintainer's word ("1. Yes, publish"; the tag
`v0.2`), the website's downloads then moved to 0.2 ("2. Yes do it"); and the
maintainer's seven folders have 0.2's programs, each compiled again and the
start of one of its sessions run again from it the session. Then Linux's
speed, looked for the same day (docs/app-log.md, "Linux's speed"): the
runtime's profile works on Linux (`ps2n-host -profile`), and with it most of
what a run takes more inside WSL 2 than on Windows turned out to be PCSX2's
own, in stock PCSX2 as in the compiled game: its core wakes its VU thread,
which is not in use, at every STROW and STCOL command of VIF1 (2.4 million
times in Jak and Daxter's session), and a wake costs six times as much inside
WSL 2 as on Windows; without those wakes (a trial on a copy of PCSX2's source,
nothing of it in) both runs take 28% less there, and Jak and Daxter 9% less
on Windows, the other three games the same. Whether PS2Native carries such a
change to PCSX2's code, and whether PCSX2 is told, was put to the maintainer,
who answered the same day (ADR 0050: "1. Yes", "2. Yes, write an issue as a
guide I'll write it myself.", "3. Yes", "Stop."): PS2Native's builds leave
those wakes out, its first change to PCSX2's code, a patch applied to a copy
of PCSX2's source when the runtime is built, the submodule as it is and stock
PCSX2 timed as released; the maintainer tells PCSX2 themselves (the session
wrote no text for it, ADR 0010); committed and pushed; and the last 3% of
Linux's distance is left for now. The change was built the same day
(`patches/pcsx2`, applied to copies of the two files it changes when a tree
is configured, `cmake/ps2n-pcsx2-patches.cmake`): every test passes with it
on Windows and on Linux, and Jak and Daxter takes 9% less time with it on
Windows and 27% less under WSL 2, the other three games the same. Found
writing the answers down: PCSX2 switches its VU thread on by default on a
computer with three cores or more, and every run of `ps2n-host`, stock
PCSX2's among them, has had it off, so "stock PCSX2's time" in every
comparison here is PCSX2's recompilers with VU1 on the CPU thread. Timed the
same day with its VU thread on (`ps2n-host -pcsx2-vu-thread`), stock PCSX2
takes 40% less time on Jak and Daxter's session, 24% less on Killzone's, 12%
less on Gran Turismo 3's and 2% less on Agent Under Fire's (whose runs so
left their session: runs with the thread on do not all repeat). The compiled
games, with the change at 0.90 to 1.00 times the time of stock PCSX2 with VU1
on the CPU thread, are at 1.02 to 1.50 times the time of stock PCSX2 as it is
by default (under WSL 2, Jak and Daxter 0.75 and 1.59). What the website
says of the comparison, and whether VU1 is next carried out on a thread of
its own (PS2Native's VU provider cannot simply be put on PCSX2's VU thread),
was put to the maintainer, whose answers the same day (ADR 0051: "1. Yes",
"2. Yes", "3. Yes", "4. Yes", "5. Wait for that step", "6. Leave it as it
is") were: the change committed and pushed; the public comparison corrected
(the website's first chart has stock PCSX2 with its VU thread on as a third
bar, and the page, the README and 0.2's notes on GitHub say that both sides
of every ratio ran with VU1 on the main processor thread, and what a compiled
game takes against stock PCSX2 as it is by default: 1.02 to 1.65 times its
time as 0.2 has it); the maintainer's seven game folders given the runtime
with the change; no release with the change alone; and the next speed step
VU1 carried out on a thread of its own, on PCSX2's own VU thread, as PCSX2
does by default, measured against stock PCSX2 with its VU thread on. A speed
claim against stock PCSX2 says which of the two it is against.
Of the compiled game's own distance to stock PCSX2 on Linux, 1.05 times its
time, two parts were found and put right (1.03 now): the 128-bit
instructions' lanes, which Linux's calling convention kept the compiler from
making host SIMD of (`Lanes` in `ops_mmi.h`), and micro code the measurement's
Linux folder had not compiled; the rest, in the game's and the IOP's compiled
code, was not found (tried and taken out: the runtime's functions given
Windows's calling convention on Linux, and the code on large pages).
The VU thread step was built and measured the same day (ADR 0051, "The step,
built"; docs/app-log.md, "VU1 on a thread of its own"), and is put to the
maintainer: it is not committed, in no folder of theirs and in no release.
Where PCSX2's VU thread is on, PS2Native's VU provider carries VU1 out on it,
doing there what PCSX2's VU recompiler does differently there. A game played
in a window has the thread as PCSX2 would give it (on where the computer has
three processor cores or more, the user's to switch on PCSX2's own page in
the wizard, PCSX2's game database over both), decided once when its disc is
read; every other run has VU1 on the CPU thread, whatever a game's settings
file says. Every test passes: 543 in the development trees and 541 and 540 in
the release's, on Windows and on Linux, where two tests (the self-tests on
blocks compiled ahead of time) ran for the first time: every count of Linux's
tests before had them skipped, which no report had said. Measured as a
release would have it (the runtime's profile of play made again with the
thread, each folder's own counts taken with these programs), on the
maintainer's sessions against stock PCSX2 with its VU thread on: Jak and
Daxter 0.96 times its time, Gran Turismo 3 1.01, Agent Under Fire 0.98,
Killzone 0.95, where 1.50, 1.13, 1.02 and 1.24 without the thread; under WSL
2, Jak and Daxter 0.99 (with 0.2's profile there). The last picture and sound
of the runs are the same with the thread and without, but Agent Under Fire's:
its run with the thread on does not repeat, on stock PCSX2 as compiled, so a
session of such a game played with the thread cannot be run again as itself.
Gran Turismo 3's 1.4% is on the main thread's EE and IOP side, which
PS2Native's faster micro code made up for while VU1 shared that thread. A
game's first session takes 19% and 32% less time with the thread (Gran
Turismo 3, Jak and Daxter). The maintainer's answers the same day (ADR 0052:
"1. Yes", "2. Yes", "3. Yes", "Do whatever needs doing from your side (from
your "Not done" category)"): the step committed and pushed; their seven game
folders given the release's programs; 0.3 prepared with it, a draft on GitHub
they publish; and what the session had not done, done (the Linux runtime's
profile of play made again with the thread, a game in a window on Linux with
the thread). The version is 0.3 (`version.txt`). Done the same day: committed
and pushed (`d10604d`); the runtime's profile of play made again on both
systems from that commit; every test passing in the trees the downloads are
made from (541 and 540, none skipped); both downloads made, each unpacked and
tried (its wizard made Jak and Daxter, a session run again whole from that
folder the session at every fingerprint; a folder made by 0.2's own download
brought up to date and compiled again); the release's runtime timed again
(Jak and Daxter 0.97, Gran Turismo 3 1.00, Agent Under Fire 0.95, Killzone
0.94 times the time of stock PCSX2 with its VU thread on; under WSL 2 0.99);
Jak and Daxter played in a window inside WSL with the thread, its session run
again the session at every fingerprint, with the thread and without; the
maintainer's seven folders given 0.3's programs, each compiled again, a
session's start run again the session, their memory cards unchanged; and 0.3
a draft pre-release on GitHub, which the maintainer published the same day at
their word ("1. Publish"; the tag `v0.3` on `d10604d`), the website's
downloads and the README then moved to it ("2. Yes"). docs/app-log.md, "0.3
(ADR 0052)".

## Phase 5: maintenance

Phase 5, Maintenance, began at the maintainer's "Do 2"
(2026-11-22, ADR 0053) with PCSX2's newest version tried, v2.9.189, in a git
worktree and on a branch of their own (`..\ps2n-pcsx2-189`, `pcsx2-2.9.189`;
the submodule moved there only, PCSX2's newer Windows dependency package
there only). There PS2Native follows what PCSX2 changed of what it follows:
the count register's addition 32 bits wide (PCSX2's correction of the
maintainer's issue 15186, so the carry ADR 0013 mirrored is gone),
`nextBlockCycles` 32 bits again, and the IOP recompiler's JR and JALR keeping
their target (the maintainer's issue 15192: the pair PS2Native refused is
carried out). Every test passes on it as on v2.9.170 on both systems, a
game's folder is made and brought up to date as before, and the maintainer's
sessions run again on it are the sessions at every fingerprint, stock
PCSX2's runs and the compiled games' (docs/app-log.md, "PCSX2 2.9.189
tried"). At the maintainer's answers (ADR 0054: "1. Yes", "2. Yes", "3. I
will, after. Make sure they're all ready") PS2Native moved to it on
2026-11-23: the submodule at v2.9.189, the branch's ten changes in the main
tree, PCSX2's Windows dependency package of 2026-11-21 in `deps` (the earlier
one beside it as `deps\windows-x64-2.9.170`), the places that name the version
PS2Native follows saying v2.9.189, every test passing in the main trees as in
the branch's; committed and pushed; inside WSL the same. The maintainer's three
games PS2Native had never run (Resident Evil – Code: Veronica X, Secret Agent
Clank, SSX Tricky, the first discs from the USA it has run) were made ready
for them to try the same morning: each made by the wizard of their PS2Native
folder with every default; on a copy, each played as its launcher plays it,
compiled what its first session met and played again on compiled code, went
from its first screens into its menus, and over its first 1,800 frames is
the stock run at every sync point (Secret Agent Clank in place and time, VU0's
FBRST aside, where PS2Native follows the console as for Agent Under Fire).
Found on the way: the trees built after the dependency package was swapped
under them mixed objects compiled against both packages, and the wizard so
built crashed on every new game; built again from nothing, it runs clean
(docs/app-log.md, "The tree a release is made from, built again whole").
The same day, after a session of Jak and Daxter that lagged in its boss fight
with no notice shown, at the maintainer's word (ADR 0055: "Yes record. Yes
the notice should show for any new code."): a session in the window writes
down the pace it kept (`pace.txt`, every 300 frames: the frames a second, the
longest frames, what the game itself drew a second, how much was
interpreted; any run with `-pace`), and the notice over the picture shows for
any code met for the first time. Their session run again with it was the
session at every fingerprint and showed the lag as the game's own: from
minute 39½ the game drew about 30 pictures a second in bursts, the emulation
never behind and nothing interpreted that weighed, the game shown at 60 frames
a second by its "NTSC Mode" patch. Found with it: the move to v2.9.189 had
changed what a module and the runtime share (`Mem` and what follows it eight
bytes nearer) but not the module version, so a folder's modules compiled by
0.3 crashed on the new runtime; the version is 5 since. microVU's macro mode
reads 64 bits at the 32-bit `nextBlockCycles`, taking in the low half of `Mem`
where PCSX2's VUSyncHack or FullVU0SyncHack game fix is on (none of the
maintainer's games), so that its comparison depends on where the system put
PCSX2's memory. And part of the code Jak and Daxter loads from its data stays
interpreted however often its folder compiles (in 80% of the session's
stretches run again), so the notice for any new code would show about once a
minute there (docs/app-log.md, "The pace a session kept, and the notice for
any new code").

The maintainer's answers the same day (ADR 0056: "1. Ok 2. Yes 3. Agree 4.
Commit and push."):

- their Jak and Daxter folder plays the game at a 130% EE cycle rate, brought
  up to date to write its pace down;
- PS2Native keeps `nextBlockCycles` alone;
- committed and pushed;
- next, why part of Jak and Daxter's loaded code stays interpreted after its
  folder compiles it.

Found the same day: a folder's compile kept one version of the code its game
ran outside its executable at each address, the first captured, and Jak and
Daxter loads other code into memory it ran code from before (83,085 such
addresses in the maintainer's folder).

At the maintainer's word (ADR 0057: "Yes implement the recommendation"),
every version is compiled:

- **Captured:** each block run there, as a block (`[[block]]`), every version
  of it.
- **Compiled:** the versions that disagree with the first image go into
  further images, which the first lists (`ImageInfo::layers`, module version
  6).
- **Run:** the runtime runs a block with whichever image holds what memory
  holds. Where a BIOS image's code is not memory's, the game's images are
  tried too, which made Gran Turismo 3's patched program loader run compiled.
- **The notice** counts what a run records for the next compile, not every
  instruction interpreted.

Measured the same evening (docs/app-log.md, "Code run outside an executable,
every version compiled"):

- **Jak and Daxter:** the maintainer's 44-minute session, run again on a copy
  of their folder with the blocks its first run recorded compiled, recorded
  nothing new and interpreted 48,071 EE cycles where 580,691,693. Its notice
  found new code in none of its half seconds; it would have found some in 435
  counting interpreted instructions.
- **Gran Turismo 3, Killzone and Agent Under Fire:** each run again recorded
  nothing. Gran Turismo 3's C++ differs only by the empty table of further
  images.
- **Every run** was its session at every fingerprint.
- **Tests:** every test passes, 556 and 554 on Windows, 556 and 553 on Linux.

The maintainer's answers the same day (ADR 0058: "1. Yes", "2. Yes", "3.
Yes"):

- committed and pushed;
- their game folders brought up to date with these programs, their PS2Native
  folders made again from the committed tree;
- 0.4 prepared once they have played a session or two with the updated
  folders.

Done the same evening:

- committed and pushed (`2cc8125`);
- their PS2Native folders made again from it;
- their nine game folders on Windows and the one inside WSL brought up to
  date, each compiling its game again;
- where a session can be run again as itself, its start run again with the
  new programs: the session at every fingerprint;
- memory cards unchanged.

On 2026-11-25 the maintainer, having played: "I did some play tests,
everything looks smooth. Let's release 0.4." (ADR 0059). 0.4 is made as 0.3
was. The version is 0.4 (`version.txt`).

Done the same day:

- committed and pushed (`a243df4`);
- the training folders brought up to date, and the runtime's profile of play
  made again on both systems;
- stock PCSX2's trees built again at v2.9.189, as its releases are, Windows'
  from nothing;
- every test passing in the trees the downloads are made from (554 on Windows;
  553 on Linux, and 556 in its development tree), none skipped;
- both downloads made and tried: the session at every fingerprint from a folder
  each wizard made, a folder of 0.3's download brought up to date, the pace
  record's first run on Linux;
- their PS2Native folders made again, their game folders unchanged;
- timed against stock PCSX2 v2.9.189 with its VU thread on: Jak and Daxter
  0.93, Gran Turismo 3 1.00, Agent Under Fire 0.97, Killzone 0.94; under WSL 2,
  Jak and Daxter 0.96;
- a draft pre-release on GitHub for the maintainer to publish.

At the maintainer's answers ("1. Yes, publish yourself", "2. Yes do that", "3.
Yes please"), 0.4 was published the same day (12:42 UTC, the tag `v0.4`), the
website and the README moved to it, and their game folders were given its
programs, each compiling its game again.

The same afternoon, at the maintainer's words (ADR 0060: an overlay opened
with Esc to quit, edit the controls and choose the graphics card, "the only
acceptable changeable settings post-compilation", with "PS2 style sounds"),
a menu over the game, built and checked; at their answers ("1. Yes", "2. Yes",
"3. No") committed and pushed (`e616401`), given to their game folders (the
nine on Windows and the one inside WSL, each compiled again, a session's start
run again the session), opened by Esc only (not by a controller); in no
release yet:

- **Esc** opens it over a game played in its window; the machine is held
  between two frames meanwhile, so a session with the menu opened in it runs
  again as itself (checked: every fingerprint).
- **Its pages:** Resume; Controls (each input's key and controller input,
  kept in the game's data); Graphics card (taken at once, kept in the game's
  settings file); Reboot and Quit, which ask first, as the window's close
  button does (the next day, at the maintainer's word; at their answers
  committed and pushed, `224d896`, and given to their game folders).
- **Its sounds,** PS2Native's own in the PS2's manner, played beside the
  game's.
- docs/app-log.md, "A menu over the game (ADR 0060)".

On 2026-11-27, asked what was next, the maintainer chose "Maintenance tools"
of four options, and, for PCSX2's newest version, v2.9.198, "Follow them in a
branch" (ADR 0061). Done the same day:

- **The release's scripts in the repository** (`scripts\windows`,
  `scripts/linux`, each described in `docs/development.md`), where they had
  been copied from one release to the next in the build tree: the
  maintainer's game folders brought up to date and checked, compiled games
  timed against stock PCSX2, a release made and tried, the clone inside WSL
  brought to the tree. Each was tried on copies and in rehearsals.
- **A newer PCSX2 tried by one command** (`try-pcsx2.ps1`, `try-pcsx2.sh`): in
  a worktree and on a branch of its own, built and tested, the measurement
  folders' sessions run again, a report written. Tried first on v2.9.189, the
  version followed, where nothing may differ, and nothing did.
- **`CLAUDE.md` cut** from 23,888 words to 2,627; what left it was moved word
  for word into this record, `docs/adr/README.md` and `docs/development.md`.
- **v2.9.198 tried** in its worktree: six of PCSX2's changes touch what
  PS2Native follows, and PCSX2's own code needed a missing include to compile
  on Linux here. With PS2Native following them, every test passed on both
  systems, and the four timed games' sessions ran again as themselves, the
  compiled games' EE cycles the same on both versions.

At the maintainer's answers ("1. Yes", "2. Yes", "3. Yes", "4. Yes"):
committed and pushed (`b542370`); the rule that `build\` is never deleted or
cleaned whole kept; the worktree of Phase 3 removed; and PS2Native moved to
v2.9.198 (ADR 0062), carrying the include as its second change to PCSX2's
code, one that stock PCSX2's trees are built with too. The module version is
7. At their next answers ("1. Yes", "2. Yes"): committed and pushed
(`d50ef76`), and their game folders given its programs, the nine on Windows
and the one inside WSL, each compiling its game again; where a session could
be run again, its start was the session at every fingerprint compared, and
their memory cards are unchanged. docs/app-log.md, "Maintenance tools (ADR
0061)".

The same night the maintainer wrote "Handle release 0.5" (ADR 0063). 0.5 is
made as 0.4 was, by the release's scripts in the repository for the first
time. The version is 0.5 (`version.txt`).

Done the same night:

- committed and pushed (`bbe4e56`);
- the training folders brought up to date, and the runtime's profile of play
  made again on both systems;
- every test passing in the trees the downloads are made from (554 on Windows;
  553 on Linux, and 556 in its development tree), none skipped;
- both downloads made and tried: the session at every fingerprint from a folder
  each wizard made, a folder of 0.4's download brought up to date;
- timed twice against stock PCSX2 v2.9.198 with its VU thread on: Jak and
  Daxter 0.98, Gran Turismo 3 1.01, Agent Under Fire 0.98, Killzone 0.95;
  under WSL 2, Jak and Daxter 0.98. Jak and Daxter's compiled run on Windows
  took about 3% more than 0.4's, the runtime's profile of play ruled out as
  the cause;
- a draft pre-release on GitHub for the maintainer to publish.

At the maintainer's answers ("1. Yes", "2. Yes", "3. Yes", "4. No"), 0.5 was
published on 2026-11-28 (08:23 UTC, the tag `v0.5`), the website and the README
moved to it, and their game folders were given its programs, the nine on
Windows and the one inside WSL, each compiling its game again; where a session
could be run again, its start was the session at every fingerprint compared.
Jak and Daxter's 3% is not looked into further. docs/app-log.md, "0.5 (ADR
0063)".

The same day the maintainer asked "Can you add 2 controllers support? I think
currently we only support 1 controller but I could be wrong" (ADR 0064). They
were right: port 2 had been empty, and a session kept port 1's controller
only. A second player now plays in port 2. A controller is put in there while
the game runs, as PCSX2 puts one in, once a second player has something to
play with: a second controller, given out in the order they connect, or keys
of their own. A session written down keeps it, so that a session played by
two runs again as itself. The menu's Controls page has both players. Checked
in a window on the hidden desktop: three sessions with port 2 in them ran
again as themselves, compiled and on stock PCSX2's recompilers; sessions
written down before did too; every test passes on both systems. No game's
mode for two players was reached in the checks: that is the maintainer's to
try. At their answers ("1. Yes", "2. Yes") it was committed and pushed, and
their game folders were given its programs, the nine on Windows and the one
inside WSL, each compiling its game again; where a session could be run again,
its start was the session at every fingerprint compared. docs/app-log.md, "A
second controller (ADR 0064)".

That day the maintainer asked for space back: "Can you do some clean-up?
Games, old tests that aren't used anymore...". They had finished Jak and Daxter
and said its folder could go, unless their recordings were still used (ADR
0065). What nothing read any more was deleted, folder by folder, on both
systems:

- the build trees of trials;
- the files of 1,321 game runs;
- 34 measurement folders that no list named;
- releases 0.2 to 0.4.

Two of their Jak and Daxter sessions were still used, for its timing and for
the profile's training. They were kept, copied into the measurement folder,
and its folders were deleted.

Then they said that Silent Hill 3 could go too, "if it's not useful for tests";
they were preparing Primal, also a `.chd`. Silent Hill 3 had been used only as
the one `.chd` among their discs:

- for a release's check that its runtime reads one;
- for one of the profile's training runs.

Primal's disc was read in its place, and Silent Hill 3 was deleted whole, its
disc image among it. Free space on C: went from 258 GB to 470 GB, with WSL's
disk file compacted from 64 GB to 35 GB. docs/app-log.md, "The project's files
cleaned up (ADR 0065)".

Making Primal, the maintainer saw Windows' default icon on the wizard's window
and asked why (ADR 0066). Qt takes an executable's icon by itself only under
one name, which PS2Native's has not. The game's window and the recompile's
took it themselves, the wizard's never had. At their "Yes" the wizard sets it
when it starts, on Windows and on Linux. On the hidden desktop its window now
shows PS2Native's emblem, where 0.5's shows Windows' default. docs/app-log.md,
"The wizard's icon (ADR 0066)".

The same day the maintainer had PS2Native given an `AGENTS.md` of its own
(ADR 0067). PCSX2's, which PS2Native keeps to on PCSX2's GitHub, had given them
"so many headaches", and they asked for ours to answer it, sarcastic and
indirect. It follows PCSX2's heading by heading. It asks how developers can
still refuse AI's help in 2026, and whether that is why so many are losing
their jobs. Its one strict rule is the maintainer's own: no bug is ever blamed
on AI, since AI cannot take responsibility for a human's decisions.

Then they asked for the pointer to be hidden over a game in full screen
(ADR 0068), unsure how without spoiling the mouse's buttons and moves as
controls. In PS2Native the mouse reaches the menu over the game alone, never
a game, so hiding it spoils nothing. Their own idea, hidden at a click and
shown when moved, was kept, and one rule added: the pointer also hides once
it has been still for two seconds. It never hides in a window, nor while the
menu is open. One rule serves Windows and Linux, with a unit test of its own.
On the hidden desktop the window, asked 22 times through windowed play, full
screen, clicks and the menu, answered as expected every time. They kept the
rule, knowing it may change if a game can ever be played with the mouse, as
PCSX2 allows. At their word it was committed, and their eight game folders
were given it the same day, each checked. docs/app-log.md, "The pointer
hidden in full screen (ADR 0068)".

That evening, Primal playing, its boot took Silent Hill 3's place among the
runs the runtime's profile is trained on, on each system, at the
maintainer's word (ADR 0065). The measurement folders' own wizards turned out
to be 0.2's, so its folders were made by the wizard of a folder made from the
current tree. docs/app-log.md, "Primal's boot among the training runs".

Then the maintainer turned to the settings of PCSX2's that the wizard still
held fixed: "some of the hacks/settings (from PCSX2) aren't yet all supported
by ps2n. Let's work on them, maybe start with the most simple one(s)?" (ADR
0069). About forty were. The simplest were three speed hacks PS2Native had
carried out as PCSX2's recompilers do from the start, but had never been
checked at anything but their defaults: INTC spin detection, wait loop
detection and EE cycle skipping. A test can now run stock PCSX2 and
PS2Native at any of PCSX2's settings, and a new test program spins on the
interrupt controller's status register, which none had done before.
Compared with stock PCSX2 at every sync point, with each of the three at its
other values on both sides, every test program was the stock run, and so were
3,000 frames of a session of Killzone. The wizard
lets the three be changed, and the runtime plays a game whose settings set
them. The record lists what each of the others would take. At the
maintainer's word it was committed, their game folders left as they were for
now, and the settings probably followed already were taken next: Instant
VU1, fast memory access, and the nine game fixes PCSX2's core carries out
itself, of its timing, DMA, GIF, VIF and picture, where PS2Native has nothing
of its own. Each was the stock run at every sync point, on the test programs
and on Killzone, and each that changes a run was seen to; a second new
program reads the GIF's status register, for the OPH flag fix. At their word
it was committed too, and the rounding and clamping modes, with the game fixes
of the processors PS2Native carries out, were taken next. The self-test then
ran its random micro programs in the VUs' Extra clamping modes for the first
time, and up to an eighth of them differed from microVU: it clamps operands
in the host registers it holds them in, ACC for MADD and the divisor for DIV
among them, and the instructions after read them so. PS2Native's planner
came to follow that, and the self-test agreed again in every mode. The VU
add/sub fix's step turned out never to have linked into a module. The EE
FPU's own clamping modes stayed fixed: what PCSX2 computes in them depends on
which registers its EE recompiler holds where, which PS2Native does not
follow. The rounding modes, the VUs' clamping modes and five game fixes became
changeable, each the stock run on the test programs and on Gran Turismo 3. At
the maintainer's word it was committed, their folders were left as they were,
and the VU XGKick sync fix, without which 115 games of PCSX2's database do
not run at all, was taken next. PS2Native's VU provider came to carry it out
as microVU does, the XGKICK's transfer to the GS made a stretch at a time as
the program's cycles pass; a new mode of the self-test found what microVU
does with it at a T bit where the program goes on, which was followed too.
Four games' whole sessions with the fix on both sides were the stock run in
place and time at every sync point, three of them in every register.
Jak and Daxter's, held so whole for the first time, differs in VU0's
registers, and twice in the general registers, with the fix or without. A
trial runtime that wrote the registers at each instruction found where each
kind begins: PCSX2's flag hack leaving VU0's status register in a layout of
its own at a block's end, because a branch-likely's delay slot is not
carried out, which all but a few hundred of those differences go with; two
NaNs coming out the other way round in VU0's macro mode; and MAX.S, where
PS2Native follows the console. All three are listed with what PS2Native does
not reproduce. At the maintainer's word it was committed, their folders were
left as they were, PS2Native kept the flags as the console holds them, and
the microVU flag hack off was taken next. PCSX2's database switches it off
for 77 games, and PS2Native's runtime followed it already, but their compiled
code had been decided with it on, so their blocks with VU0 instructions ran
interpreted. A game's own compile now decides them with the setting it is
played with, which its folder keeps; the self-test, in a mode with the hack
off, found the VU provider agreeing with microVU as it was, and a copy of
Jak and Daxter's folder compiled so ran its whole session as the stock run
without one such block interpreted. At the maintainer's word it was
committed, their folders were given the programs, and the two small game
fixes still fixed, the full VU0 sync and the MPEG skip, were taken next. The
first PS2Native followed already; a game's compile now takes it from the
game's own settings too. The second, PCSX2's recompiler answering ps2sdk's
sceMpegIsEnd itself so that a game waiting for a film goes on, PS2Native
had not had: its record of blocks finds the same three instructions now,
and a new test program holds it to stock PCSX2. Of the game fixes, only the
Goemon TLB fix stays fixed. At the maintainer's word it was committed, their
folders were left as they were, and what comes next was to wait for their
word. They gave it the same night, on 2026-11-30: the EE FPU's clamping mode
Full, which PCSX2's database gives 158 entries, and with which PS2Native ran
nothing compiled. PCSX2 has a second FPU recompiler for it, which computes
with doubles that hold the EE's whole range and copies every operand first,
so that nothing hangs on its register allocation, as in the modes that had
stayed fixed. PS2Native follows it now, operation for operation, and in
single precision wherever that is provably the same; a game's own compile
makes its code of it where the game is played in the mode, and the code for
the other modes is what it was, to the byte. The self-test held it to PCSX2's
recompiler in every rounding mode, and was shown to fail on twenty-four
faults planted in it. Three games' whole sessions in Full are the stock run
in every register, one of which the mode takes another way than the session
written down; the fourth, Jak and Daxter, stock PCSX2 does not get through in
Full, and PS2Native comes to the same address it does. Timed in Full against
stock PCSX2 with its VU thread on, Gran Turismo 3 takes 1.00 times its time,
Killzone 0.90 and Agent Under Fire 0.98, the last once its copy's captures
had been made anew: the third step had changed how micro code is planned in
the VUs' Extra mode, in which the game is played, and a folder has such
blocks again only after a session and the compile that follows it. The wizard
lets Full and Normal be chosen, and its settings pages were seen for the
first time in these steps: its own check mode saves them, which the steps
before had said no script reaches. At the maintainer's word it was committed,
their folders were left as they were, and the default mode's FPU clamping,
found on the way to be costing time, is measured on games next (ADR 0070). On
the same day it was: on four games' sessions, each copy's counts made anew,
it gained nothing, where a bench of nothing but FPU instructions had shown
18%. It was put to them with the advice not to keep it, and at their word it
was not kept; the seventh step was pushed, and a release, 0.6, was made next
(ADR 0071): committed and pushed as `70e1701`, both downloads made from it and
tried on both systems, and timed on copies of the folders counted anew, at
0.97 (Jak and Daxter), 1.02 (Gran Turismo 3), 0.97 (Agent Under Fire) and
0.94 (Killzone) times stock PCSX2's time with its VU thread on. Its runtime
takes as long as 0.5's on the same modules. Along the way, the training runs
that the runtime's profile is made of were weighed differently on trial
runtimes, which gave nothing that ten rounds could show. At the maintainer's
word it was published the same evening, the website and the README moved to
it, and their game folders were given its programs, each compiled and checked.
docs/app-log.md, "Three of PCSX2's speed hacks made changeable (ADR 0069)".

The same evening they asked for faster updates (ADR 0072). Every update of a
game's folder had its whole game compiled again, minutes for each, because the
folder told its toolchain by files' sizes and times, and every link of the
runtime writes the import library again, the same bytes: three of their folders'
last five updates had changed nothing a game is compiled from. A folder tells it
by contents now, each step of a compile on its own: what the C++ is translated
from and with; and of each object the compiler, the flags, the counts and the
headers its source includes, itself or through others. An update that changes
nothing a game is made from has copies of their eight folders compile for ten
seconds, where 0.6's had them compile for thirteen minutes; one that changes a
header of the micro code, for twenty-two; one that changes a header of the EE's
code, still nearly everything. Every object an update keeps was held to a whole
compile of the same programs, byte for byte, on copies of five games' folders and
inside WSL, for each kind of change and in every situation that was thought of,
and twenty-five faults planted in the code were each caught, two of them only
once the checks had been made able to. docs/app-log.md, "Faster updates (ADR
0072)".

At their word it was committed, their folders were given it (nothing compiled in
any of the eight), and the step was taken further (ADR 0073). A file is compiled
in two halves now: the first makes LLVM's own code of it, and where that is what it
was when the object was made, the second is left out. A first trial had seven of
91 files come to something else after a mere comment: LLVM's code says where each
piece of inline assembly stands, counted over everything the compiler had read, and
half of a game's files have some. The sixteen pieces went from three headers into
one, which the first half reads before any other, and since then nothing but a
change of the code changes what a file comes to. Every one of the 1,335 files of
copies of their eight folders gives the object one step gives, byte for byte; an
update that changes one of the EE's instructions compiles the files that use it and
looks at the rest, and a session's new code has only its own kind translated.
Updates of the copies took 10 to 203 s of compiling where 723 compile everything;
a whole compile takes 7% longer for it, and the update that brings it compiles every
game once. docs/app-log.md, "A file compiled again only where its code changes (ADR
0073)".

At their word it was committed, and their folders were given it the next morning:
each of the eight compiled its game once in full, thirteen minutes in all, as the
rehearsal had it.

Asked what next, the maintainer chose the last slow case: a game's own compile after
a session that met new code outside its executable, 52 s on Jak and Daxter's copy
(ADR 0074). Two things made it slow. The recompiler looked every word of that code
up among the thousands of pieces of memory it is made of, one by one: 19 of the 20
s of translating. And every block's place in what the runtime tells compiled code
was a number counted over the whole image, written into the code, so that one
function more changed every file after it; the same held for a new place to enter an
executable at, which had all of Killzone's executable compiled again, 89 s. Now an
address is looked up by halves and the C++ written on every core, the same text;
each file holds what the runtime says of its own functions' blocks and declares what
it names; and the code outside an executable is in a file for each 64 KB of
addresses. On the copies such a session compiles two files: 9 s for Jak and Daxter,
7.5 for Gran Turismo 3, 12 for Killzone's new entry. Every object a session's compile
left is the one a whole compile makes; a whole compile is quicker than before, play
takes what it took, and the update that brings it compiled copies of their eight
folders once in full, 745 s where the update before took 780. docs/app-log.md, "After
a session, only what it met compiled (ADR 0074)".

At their word it was committed, and their folders were given it: each of the eight
compiled its game's code once, thirteen minutes in all, as the rehearsal had it.

Asked next for gameplay speed, "because a compiled game can never be slower than an
interpreted game (PCSX2)", the maintainer approved a plan that measured first (ADR
0075). Timed in turns with PCSX2's VU thread on, the compiled games took 0.94, 1.01,
0.96 and 0.93 of stock PCSX2's time, and on one and the same runtime Gran Turismo 3
and Agent Under Fire took 6.8% more than PCSX2's own recompilers: the profile of play
the runtime is built with had made up for it. Profiles of both sides, and the
processor time of each thread, put the difference on the CPU thread: the game's code,
the accesses to devices, the IOP. A fifth of Agent Under Fire's run was one loop of
its library waiting for an interrupt while it counted down. The first change tried,
system calls carried out without leaving compiled code, took the dispatcher's entries
in Gran Turismo 3 from 28.6 to 9.4 million and its time not at all; it was taken out.
The second round let pass the times round of loops a program only waits in, of
several blocks or with a count, where one has gone by that changed nothing; counted a
read of the GS's own registers as such; and took a few costs out of the IOP's idle
loop, the devices' accesses and the blocks compared with memory. Two test programs
hold the loops to PCSX2's recompiler at every sync point. Agent Under Fire took a
quarter less time, 0.78 of stock PCSX2's; Gran Turismo 3 1.4% less, level with it.
A third, the IOP provider calling a block from a function of its own so that a
stretch of time spent in the idle loop kept no registers for nothing, showed in the
disassembly and not in the time, and was taken out. The step left the games at 0.93,
1.00, 0.78 and 0.93 of stock PCSX2's time, Jak and Daxter at 0.98 under WSL 2; Gran
Turismo 3 level with stock PCSX2 and still 6% behind PCSX2's own recompilers on the
same runtime, in many small costs. At their word it was committed and pushed, and
their folders were given it, each of the eight compiling its game's code once,
thirteen minutes in all, as a rehearsal on copies had it; a release, 0.7, is made
next (ADR 0076). docs/app-log.md, "Speed again: no compiled game slower than stock
PCSX2 (ADR 0075)".

0.7 was made as 0.6 had been (ADR 0076), with ADR 0072 to ADR 0075 for users. Every
test passed in the trees its downloads come from, and its runtime, timed against stock
PCSX2 v2.9.198 with its VU thread on, took 0.95 (Jak and Daxter), 1.01 (Gran Turismo
3), 0.78 (Agent Under Fire) and 0.94 (Killzone) of its time, Jak and Daxter 0.98 under
WSL 2. Its downloads' checks showed what the timings could not: on Windows a first
session, most of its code interpreted, took about 5% longer than with 0.6. Run in
turns, profiled and taken apart, the extra time was all in the vector units'
interpreter, whose machine code was 0.6's instruction for instruction, at another
address. Told so, the maintainer had it published on 2026-12-04, the 5% among the
notes' limits, and a step to make the interpreter's speed not depend on where it lies
put after it. Their PS2Native folders were made again from the release. Compared with
the downloads file for file, the Windows one held a recompiler that the trial build of
0.6's runtime had rebuilt, from 0.6's sources, in the tools every tree shares; it was
found before any game compiled with it, and replaced. Their eight game folders took
0.7's programs without compiling anything. docs/app-log.md, "0.7 (ADR 0076)".

The maintainer's next words asked for 0.7's notes to be corrected, for the
interpreter's speed to be made not to depend on where it lies, and, as agreed
before, for Gran Turismo 3's system instructions to be measured (ADR 0077). Built
at four places within 64 bytes, the same interpreter took a first session from
200 to 211 s: on a 64-byte boundary, where 0.7 had it, the block at the head of
its loop, where every step is dispatched, crossed a cache line. With that loop's
head aligned and the function pinned 48 bytes past a boundary in every build, a
first session takes 201 s on Windows, where 0.7's took 210 to 212 s, and on Linux
204 s, where 0.7's took 205; compiled play takes as long as before. Gran Turismo
3's 0.6 s turned out to set the runtime's share of the event test and dispatch
against parts PCSX2 counts elsewhere: like for like the EE's side is a second
behind in three parts of a few tenths, none worth 1% of the game, and nothing was
changed for it. At their word the change was committed and pushed, without a
release of its own, their folders were given it, and the trial copies deleted;
the speed work stops there for now. docs/app-log.md, "The vector units'
interpreter where it lies, and Gran Turismo 3's system instructions (ADR 0077)".

The maintainer then took the speed work up again: "since the games are compiled
it's supposed to run faster than PCSX2", with leave to change PCSX2's own code
(ADR 0078). Half of the CPU thread's time turned out to be PCSX2's own code, the
same with compiled games as without: the event test, the sound mixer, the
hand-off to the VU thread, films. Each candidate change was written as a patch
tried from a folder of its own, held to the build without it at every sync
point and in every fingerprint, sound and pictures included, and timed in turns.
Of nine, two were kept. The VU thread's ring kept its two cursors on the cache
line both threads signal on, so that the line crossed between their cores at
every word read and every item written: given a line each, Jak and Daxter took
5% less time. The films' colour conversion, done two rows at a time in AVX2's
halves, gave about a percent where films play. Together, built as a release is,
the four timed games took 0.91, 0.99, 0.76 and 0.93 of stock PCSX2's time, Gran
Turismo 3 for the first time less; every test passed with them on both systems.
The rest gained under a percent, or lost: the sound mixer's time turned out to be
the bookkeeping of the voices that are off, which PCSX2 does at every sample, and
a smaller ring for the VU thread made runs crash, through a weakness of PCSX2's
own in telling a full ring from an empty one. At the maintainer's word the two
became `patches/pcsx2`'s third and fourth changes, and 0.8 is made with them
(ADR 0079). docs/app-log.md, "PCSX2's own work on the CPU thread (ADR 0078)".

0.8 was made and tried as 0.7 was, and published on 2026-12-05 at the
maintainer's word ("Publish it", ADR 0079). Timed against stock PCSX2 v2.9.198
built as its releases are, its VU thread on, a compiled game takes 0.91 of its
time in Jak and Daxter, 0.99 in Gran Turismo 3, 0.77 in Agent Under Fire and
0.92 in Killzone, every timed game less; under WSL 2, Jak and Daxter 0.96.
PCSX2's own thread pinning, timed on both sides beside it, made every game
slower and stays off. The maintainer's folders took its programs without
compiling anything, and the website and the README moved to it.
docs/app-log.md, "0.8 (ADR 0079)".

The defect ADR 0078 had found in PCSX2's VU thread ring was reported to PCSX2 by
the maintainer on 2026-12-06 (its issue 15292). Tried on PCSX2's own code with
the ring made 256 KB, every run of Jak and Daxter and Killzone crashed within
seconds, each after the EE thread had wrapped to the ring's start while the VU
thread was still at it. docs/app-log.md, "The ring's defect on PCSX2's own code,
and reported (2026-12-06)".

A new game's first session was then made faster by two routes at once (ADR
0080: "Let's work on these 2 items"). Timed for the first time as users play
it, VU1 on PCSX2's VU thread and the picture drawn, Jak and Daxter's first
session took 115 s where stock PCSX2 took 42 and the console 139, and fell
behind the console for some 40 s of them. The interpreters were made faster
without changing any result of a run: the VU's plans carried out by a function
for each step, which jumps to the next; the upper instructions' steps made for
their clamping modes; the commonest pairs of steps carried out by one function;
the EE's blocks linked to the block that followed them, and their steps carried
out by functions of their own, the time counted once a block. The interpreters
as they were stay in the runtime as the reference, and a new kind of test holds
the new ones to them at every event test. With a profile of play on both sides,
first sessions took 22% less time in Jak and Daxter, 8% in Gran Turismo 3 and
25% in Killzone, and on this computer every one now keeps the console's pace;
compiled play is unchanged. Then, at the maintainer's word, the wizard plays a
new game's opening by itself, out of sight, pressing START and CROSS, and
compiles what it met before the game is first played. Jak and Daxter's first
session then took about 35 s and Gran Turismo 3's 18.5, as long as stock
PCSX2's or less, for up to five minutes more in the wizard. Killzone's opening
stops where its profile wants a name typed in. docs/app-log.md, "First sessions
(ADR 0080)".

0.9 was made and tried as 0.8 was, and published on 2026-12-07 at the
maintainer's word ("Publish it (Recommended)", ADR 0081). Each download's
wizard made Jak and Daxter with its opening, and the maintainer's session then
ran whole from that folder as the session, in 88 s where 0.8's check had taken
about 200 s. Timed alone, Jak and Daxter's first session takes 35.5 s where
0.8's took 111.0 s and stock PCSX2, its VU thread on, 41.8 s, and Gran Turismo
3's 18.7 s where 54.7 s and 18.3 s; compiled play is as 0.8 has it (0.91, 0.99,
0.77 and 0.93 of stock PCSX2's time, 0.96 under WSL 2). The maintainer's
folders took its programs without compiling anything, and the website and the
README moved to it. docs/app-log.md, "0.9 (ADR 0081)".

The maintainer then asked whether a game could compile what a session had met
when the player pauses, in the menu over the game, and go on running it
compiled (ADR 0082). It could, because nothing of a run depends on what carries
its blocks out. Where a session has met code not yet compiled, the menu now
offers to compile it while the game waits: what the session met is written
down as a record of its own, the game's folder compiles it with its own
toolchain and no window, and the modules it links are loaded beside those in
use and put in their place, the runtime keeping its record of the blocks PCSX2
would have formed. Every session in which this was done, at one frame or two,
with PCSX2's VU thread and without, on the four timed games, ran again as
itself at every fingerprint. A first compile at the menu takes what a game's
opening's compile takes (11 to 61 s), a second in the same session 4 to
13 s; Jak and Daxter, which meets most of its code early, ran its session in
61.6 s, 23.1 of them compiling at frame 1,800, where 87.6 s without. A compile
that fails, is stopped or cannot be loaded leaves the game as it was, and a
window check found two faults of the menu's page, put right before the step
ended.
docs/app-log.md, "Compiling at the menu (ADR 0082)".

0.10 brought it to users the same night: the maintainer asked for it released
at once, to try it afterwards (ADR 0083). It was made and tried as 0.9 was, and
published on 2026-12-08. Every test passed in both release trees, and compiled
play took 0.92, 0.99, 0.76 and 0.94 of stock PCSX2's time, each within a
hundredth of 0.9's (0.97 under WSL 2). At the maintainer's word the website lost
its roadmap, whose story is this file's, and its numbers moved to 0.10.
docs/app-log.md, "0.10 (ADR 0083)".

The maintainer then played Jak 3 for nearly three hours, compiling at the
menu again and again, and asked why compiling at closing still found something
to do (ADR 0084). Part of it was the compile once for a game of how it is
played (ADR 0045); the rest showed a defect of 0.10's: a compile at the menu
took the session still being played for merged, before its record was written,
so what the session met after its last compile at the menu was never compiled.
The merge now takes a session only once its record is there, and a check that
keeps the session's folder there while it compiles at the menu, as real play
does, showed the loss with 0.10's program and none with the fix. The
maintainer's Jak 3 folder was put right by hand. Jak 3 meets new code all
through a session because it loads its code as it goes, half of it the same
code at other addresses, which PS2Native compiles for each address; it kept
the console's pace, but the notice of new code, which shows for any, came back
138 times. docs/app-log.md, "A session's end after a compile at the menu (ADR
0084)".

The fix was committed and pushed the same day, at the maintainer's word, and
their folders were given it; Jak 3's compile before play then took in what its
session had lost. At their word too, the notice of new code shows only where
the game falls behind the console's pace for a few seconds while it runs such
code: under 98% of the console's frames a second over about three seconds
(`host/new_code_notice.h`). In the game's window, a new Jak and Daxter folder
keeping the console's pace showed it once in three minutes, at a stutter,
where 0.10 showed it once a minute; with slower interpreters, the game behind
most of the time, it still showed once a minute. docs/app-log.md, "The notice
only where the game falls behind".

Both went out the same night as 0.11 (ADR 0085), made as 0.10 was: every test
passing in the trees the downloads are made from, each download's wizard
making Jak and Daxter and the session running whole from it as itself, the
compiled games timed within a hundredth of 0.10's (Jak and Daxter 0.91 of
stock PCSX2's time, Killzone 0.93; 0.97 under WSL 2). It was published from
its draft at the maintainer's word, its notes counting eleven games tried:
Jak 3 and Silent Hill 2: Director's Cut, which they had played, among them.
Their folders took its programs, and the website and the README moved to it.
docs/app-log.md, "0.11 (ADR 0085)".

On 2026-12-11 the maintainer's report to PCSX2 that it starts a VU0 micro
program without the current status flags, its issue 15185, had had no reply
in 30 days, and at their word its correction became PS2Native's fifth change
to PCSX2's code (ADR 0087), the first that alters a result of a run: a micro
program starts with the flags the console starts it with. The
console-recorded test it cost matches the console with it in every
configuration of PS2Native's, and in PCSX2's own with its recompilers as
PS2Native builds them. With PCSX2's interpreters the test still differs, by a
second defect of PCSX2's, in its VU interpreter, found on the way and
confirmed by a trial change; the cause written for that difference on
2026-11-27 had been the first, and was wrong, and so was the first reading of
the second. Of the four timed sessions only Jak and Daxter's changes with it,
in VU0's registers alone: its place, its time, the EE's registers, its
pictures and its sound are as they were. PCSX2 had corrected the maintainer's
issue 15223 itself, in v2.9.204. docs/app-log.md, "PCSX2's issue 15185 after
30 days".

The same evening, asked what to work on next, the maintainer had that
correction of PCSX2's carried as well, the sixth change to PCSX2's code (ADR
0088): one line of v2.9.204, with which a masked unpack PCSX2's own routines
carry out reads its mask tables from their place, not from the 128 bytes
before them. The console-recorded test that showed it matches the console in
every configuration, and the thirteen comparisons of two runs the trees a
release is made from had switched off, since what those bytes held changed
from run to run there, run again and pass. The four timed sessions are the
same runs with it, to the last register. It waits for the next release with
the fifth. They had code a game loads at other addresses compiled once, to
run wherever it is loaded, worked on too, against the session's "not now"
(ADR 0089). docs/app-log.md, "PCSX2's correction of issue 15223 carried".

ADR 0089 was built and measured on copies on 2026-12-12 and 13. Code a game
runs outside its executable is compiled to run at any address, the copies of
it captured at several addresses are compiled once, and the runtime finds it
by what memory holds. Replayed on two copies of the maintainer's Jak 3
folder, Jak 3's last session met half as much code as new and interpreted two
thirds less, the run the same, but it took 6.1% longer, and the module came
out 6.2% bigger. As first built it had taken 20% longer, through two faults
that were corrected. Then the search for code that moved, and the compiler
putting whole functions into others, cost Jak and Daxter 4.3% and Gran
Turismo 3 1.8%; two changes halved that, to 2.0% and 0.7%, but took nothing
off Jak 3's cost, two thirds of which is in the code that runs anywhere
itself. Every test passes on both systems, and the four timed sessions are
the same runs. Put to the maintainer, it was kept out at their word, its
code on a branch of its own on the development computer, not pushed; ADR
0088's change was committed and pushed alone. docs/app-log.md, "Code run
outside an executable compiled once".

**2026-12-17 (ADR 0090).** The maintainer asked for Jak II and Ratchet &
Clank 2 to be counted, bringing the games tried to thirteen, and gave
priority to speed during play. On a copy with the final modules, the
Ratchet recording took 35 min 3 s against stock PCSX2's 12 min 16 s.
Both matched all 4,796 register fingerprints. The share of EE cycles
interpreted fell from 14.62% in play to 5.6% in the replay. In a shorter
check most remaining interpretation inside the executable came from
blocks crossing functions. The runtime recognised the parts separately
but could only select a variant for the first function. See
[the session records and profile](app-log.md#jak-ii-and-ratchet--clank-2-adr-0090).

**2026-12-17 and 18 (ADR 0091).** The maintainer sent ADR 0090's report to
another session, which took up both of its targets. Ratchet & Clank 2 loads
each level's code over the end of its executable and past it; PS2Native had
cut it where the executable's functions begin and end, so blocks lay across
two of them and were interpreted, and every label of such code asked the
runtime where its block was. Code a program loads is now captured as what was
in memory together and compiled as code of its own, and a label's answer is
kept with its block. Profiles found three more causes on the way: VU0 brought
up to the EE's time in short runs, a loop that two images held between them
passing from one to the other at every turn, and code after a delay slot that
a branch goes to, never followed. The 67-minute session replays in 13 min 24 s
where 0.11 took 35 min 3 s, 1.07 times the 12 min 29 s of stock PCSX2's run in
turn with it, the same run; 1.05 times with the runtime's profile of play
counted on this code, as a release counts it. Through an update and one
session, Jak 3 took 1.2 to 9.1% less time and Jak II and the four timed games
as long as on 0.11; a new game's first session took 3% longer, in the
interpreter's own functions, whose counts the profile made on 0.11's code no
longer had, and under 1% longer with the profile counted again. Every test
passes on both systems, Linux under WSL 2 on the development computer, none
skipped. Committed at the maintainer's word, for 0.12. docs/app-log.md,
"Code a program loads, compiled as what was in memory together".

**2026-12-18 (ADR 0092).** At the maintainer's word on ADR 0091's results,
0.12 was made as 0.11 was, its version committed first. A header every file of
a game's code includes had changed, so the training folders compiled their code
again, and the four timed copies and Linux's one had their captures and counts
made anew with 0.12's programs first, as a folder brought up to date has them
after its next session. Every test passed in the trees the downloads were made
from, none skipped (1,646 and 1,645), and each download's wizard made Jak and
Daxter and the session ran whole from it as itself. The compiled games were
timed within a hundredth of 0.11's (Jak and Daxter 0.91 of stock PCSX2's time,
Agent Under Fire 0.77, Killzone 0.94; 0.97 under WSL 2), and Ratchet & Clank
2's recording, 2.86 times stock PCSX2's time on 0.11, took 1.06 times over two
rounds in turns. It was published from its draft at the maintainer's word,
with ADR 0087's and ADR 0088's corrections to PCSX2's code, the first in a
release. Their eleven game folders took it, each compiling what 0.12 changes in
its code; 0.11's release files and ADR 0091's copies were deleted, their logs
kept, and the website and the README moved to it. A sentence of its notes on
the first session after an update was wrong, and was corrected on GitHub at
their word. docs/app-log.md, "0.12 (ADR 0092)".

**2026-12-18 (ADR 0093).** Another session, at the maintainer's word, made a
first visit to a level faster. A compiled label where no image holds the
block's code asks the runtime at every execution; the answer that the
interpreter carries the block out is now kept with the block, as ADR 0091
kept the others, and the transfers between the EE and VU0 take a short path,
in the interpreter and in compiled code. It left its change in the working
tree, timed on one pair of runs. At the maintainer's answers this session
reviewed it and found nothing to correct, ran every test on both systems
(1,611 in each development tree, 1,689 and 1,688 in a release's, none
skipped), ran Jak II and Jak 3 to frame 60,000 as their sessions, and timed it
in three rounds each way: Ratchet & Clank 2's first visit to a level took 0.81
times 0.12's time, with no stretch of 300 frames under 99% of the console's
pace, and the compiled play before it 0.99 times. Against stock PCSX2 the four
timed games took 0.76 to 0.97 times its time, none slower than with 0.12.
Committed and pushed at the maintainer's word; a release not yet.
docs/app-log.md, "A first visit to a level, faster".

**2026-12-19 (ADR 0094).** The maintainer sent two blocks of text and
nothing else: make first visits smoother and compiled play lighter in
Ratchet & Clank 2, Jak II, Jak 3, Gran Turismo 3 and Killzone, each held to
its own starting point, and how to go about it. On copies, this session
measured the ten scenes the request names, profiled them, and tried five
changes. Three were kept, all in the EE's interpreter and dispatcher: where
a compiled label would only hand its block to the interpreter, the
dispatcher carries the block out itself, and a branch that ends a block,
and a step that only takes its time, have functions of their own. Every
test passed on both systems (1,695 in each development tree, 1,775 and
1,774 in a release's), none skipped, and the scenes ran the same at every
event test as with the starting point's runtime. Over six rounds in turns,
Ratchet & Clank 2's first visit took 12.7% less time and its slowest 1% of
frames ran 13% faster, and Jak 3's first visit took 4% less of the CPU
thread's time. The other differences were inconclusive, no larger than how
much one run differs from the next: Jak 3's and Jak II's first visits a
little shorter, Jak 3's slowest frames a little slower, compiled play in
all five games as it was. The request was met only in part. Jak 3's dip in
another recording did not repeat in a replay. Committed and pushed at the
maintainer's word, Jak 3's slowest frames taken as they are; a release not
yet. The check in a window that was to follow could not be run as offered,
since the host does not run a session again in a window; at the
maintainer's "b" it was run without one, held to the console's pace, with
two new options of the host's. Ratchet & Clank 2's first visit kept the
console's pace with both runtimes; with the new one fewer of its frames
came a little late and about as many came later, which by the request's
rule is inconclusive. The options and the check's records were committed
and pushed at the maintainer's word; the one frame the new runtime handed
on late in every round was left as it is. docs/app-log.md, "First visits
smoother, compiled play lighter, in five games".

**2026-12-20 (ADR 0095).** The maintainer sent two blocks of text and
nothing else. They asked for less processor time interpreting VU1 in
Killzone's opening fight on a first visit, even where it keeps 50 frames a
second, and for the delay at the level's first right turn, if it came at the
console's pace too, to be traced and addressed wherever it starts. On
copies, this session measured the fight at both paces and profiled PCSX2's
VU thread. Three changes to the VU interpreter were tried, each switched off
in the same build, and one was kept: VU1's steps that write x, y and z and
update no flag, the commonest kind there, take a function made for them.
With a test program of its own, every test passed on both systems (1,741 in
each development tree, 1,822 and 1,821 in a release's), none skipped. At
the console's pace the VU thread used 1.5% less, settled; uncapped, less in
all six rounds but inconclusive by the request's rule; no game slower. The
delay at the turn came in every run: the VU thread was busy for all of every
frame, and 7% of its time went to waking the GS thread after each of VU1's
programs, in PCSX2's code. A trial change to PCSX2's code, the GS thread
spinning a while before it sleeps for VU1's packet, cleared the delay in
every round and made the first visit 13.8% shorter uncapped, with no scene
of the five games timed longer. It more than doubled the GS thread's
processor time in that fight. A change to PCSX2's code is the maintainer's
to carry, and they carried it, as PS2Native's seventh, and asked for 0.13
with both changes. docs/app-log.md, "Less processor time for VU1's
interpreter in Killzone's first fight".

**2026-12-21 (ADR 0096).** At the maintainer's word on ADR 0095's results,
0.13 was made as 0.12 was, its version committed first: ADR 0093's, ADR
0094's and ADR 0095's work for users, with PS2Native's seventh change to
PCSX2's code. Nothing a game's compiled code is made from had changed, so
the training folders and the timed copies kept what 0.12's release made.
Every test passed in the trees the downloads were made from, none skipped
(1,822 and 1,821), and each download's wizard made Jak and Daxter and the
session ran whole from it as itself. Against stock PCSX2 with its VU thread
on, Jak and Daxter took 0.92 of its time, Gran Turismo 3 0.97, Agent Under
Fire 0.76 and Killzone 0.93, and Jak and Daxter 0.94 under WSL 2. It was
published from its draft at the maintainer's word; their eleven game
folders took it with nothing to compile, and 0.12's release files and the
copies of ADR 0093 to ADR 0095 were deleted, their logs kept. Jak and
Daxter's ratio, 0.91 at every timing since 0.11, was checked in turns at
their word: with nothing drawn, as it is timed, 0.13 took 3.2% longer than
0.12, most of it the GS thread's new spin; drawn with Vulkan, the spin cost
nothing that could be measured, and the maintainer kept it as it is. ADR
0095's records, the patch's header and
two sentences of the notes had said that PCSX2 spins so for its own queue,
which it does not, and which this session had not checked against PCSX2's
code. They were corrected, the notes on GitHub at the maintainer's word,
with a sentence on Jak and Daxter added. docs/app-log.md, "0.13 (ADR
0096)".

**2026-12-21 to 23 (ADR 0097).** The maintainer sent a request of their
own: less processor time spent running VU0 and the IOP during compiled play
in five games, Ratchet & Clank 2, Jak II, Jak 3, Gran Turismo 3 and
Killzone, each reported on its own, even where a game kept the console's
pace, with Killzone's first right turn to keep 0.13's gain. Profiles of the
CPU thread grouped over every block showed the IOP's time spent arriving at
its blocks, and VU0's instructions in compiled code testing PCSX2's clamp
mode before every operand. Two changes were kept: VU0's clamp mode compiled
into a folder's code, the mode its game is played in, written into its
make.txt; and the IOP's module linked in the order a folder's sessions ran
its blocks, most first, as the game's functions are placed since ADR 0044.
Four others were tried and dropped, two for a reproducible slowdown in a
title and two that saved the VU thread's time, not the CPU thread's. Every
test passed on both systems (1,802 in each development tree, 1,884 and
1,883 in a release's), none skipped, and with both changes all six scenes
were the same at every event test. Timed in turns, the four builds in the
request's rotation: at each game's pace, ten rounds, both changes together
took 1.0 to 2.7% less of the CPU thread in every game, with no more late
frames, and Killzone's turn kept 0.13's gain; uncapped, 2.75 to 4.0% less
in Ratchet & Clank 2, Jak II, Jak 3 and Killzone, Gran Turismo 3
inconclusive. On the last morning the rounds were cut to about three hours
at the maintainer's word; they kept both changes and asked for 0.14 with
them. docs/app-log.md, "Less processor time for VU0 and the IOP during
compiled play, in five games".

**2026-12-23 (ADR 0099).** At the maintainer's word on ADR 0097's results,
0.14 was made as 0.13 was, its version committed first: ADR 0097's work for
users. What a game's compiled code is made from had changed, so every
folder compiled its EE code again at its update, and the timed copies were
counted again and given the IOP's order from a session of their own. Every
test passed in the trees the downloads were made from, none skipped (1,884
and 1,883), and each download's wizard made Jak and Daxter and the session
ran whole from it as itself. Against stock PCSX2 with its VU thread on, Jak
and Daxter took 0.91 of its time, Gran Turismo 3 0.97, Agent Under Fire
0.76 and Killzone 0.92, and Jak and Daxter 0.92 under WSL 2. Reading the
logs showed that a new game's opening gives the IOP no order, its IOP code
being interpreted then; the notes, which said it did, were corrected before
the draft was made. It was published from its draft at the maintainer's
word; their eleven game folders took it, each compiling its EE code again
in 25 to 332 s and running as its session, and 0.13's release files and
ADR 0097's copies, 65 GB, were deleted, their logs kept. docs/app-log.md,
"0.14 (ADR 0099)".

**2026-12-23 (ADR 0100).** With 0.14 published, the maintainer asked:
"Should we add on-the-fly upgrades for both the runtime and the wizard?"
The session proposed one mechanism in the wizard, which updates the games
too, and nothing of it in a game's own programs, and built it at their
"1. Yes 2. Each time it opens. 3. Yes.": the wizard asks GitHub for the
list of releases each time it opens, a checkbox switching that off, and at
a click fetches the newer one, holds it to GitHub's SHA-256 and unpacks it;
the launcher puts it in place at the next start, all of it or none, and the
earlier one back where the new wizard does not come up; the games are then
offered, and compiled there and then. Tried on copies, more than 40 cases a
system with a fault planted at each step, and with a real game on both. The
trials found that Windows moves a folder whose programs run, that two starts
at once undid each other's moves, and that a start cut short could not be
taken back on Linux. Reading it again found that it deleted what was its
user's in three places, one of them in every release since 0.1 (a game's
`toolchain` linked to a shared one); another agent, given only the code, that a
newer version which hung, or an earlier one put back only in part, stayed so;
and one more, that a PS2Native unpacked by hand over an unfinished update could
leave parts of two versions. Each was corrected, and the exchange made anew
around one file that is there until the newer one's window is. Every test
passed on both systems (1,802 in each development tree, 1,884 and 1,883 in a
release's), none skipped. 0.14 and earlier look for nothing, so the first
release with it is still fetched by hand. docs/app-log.md, "PS2Native brings
itself up to date (ADR 0100)".

**2026-12-24 (ADR 0101).** At the maintainer's word on ADR 0100's checks, 0.15
was made with it the same night, its version committed first. Nothing that runs
a game had changed since 0.14, so it was compiled with 0.14's profile of play and
not timed again: held to 0.14's as machine code, its runtime has the same
functions and the same instructions on both systems. Every test passed in the
trees the downloads were made from, none skipped (1,884 and 1,883); each
download's wizard made Jak and Daxter, and the session ran whole from it as
itself; and each, said to be an earlier version, brought itself up to date with
itself. Published from its draft at the maintainer's word, it then did what no
check could before: a PS2Native found it in GitHub's own list, fetched it and put
it in place, on both systems. Their folders took it, nothing to compile in any of
the eleven games', and 0.14's release files and the copies ADR 0100 was tried on,
73.5 GB on the two systems, were deleted, their logs kept. docs/app-log.md, "0.15
(ADR 0101)".

**2026-12-24 (ADR 0102).** With 0.15 out, the maintainer asked what to improve
next, play before compile time. Their own folders' records of 30 hours said
where play had been slow: in code not compiled yet, in 97 of 113 slow stretches,
and they had stopped to compile it at the menu 43 times. At their word, and as
they then turned it (the notice and the menu as they are, a compile during play
only if it costs the play nothing), a game now compiles what it meets while it
is played: the runtime gives what is new, the folder's own compile makes modules
of that alone at idle priority on spare processors, and their code is put in use
beside the rest between two frames, the run staying the run it would have been.
Ratchet & Clank 2's first level, a new player's first visit, had 14 late frames
where 480, no more than a folder that had it compiled beforehand, and its
recorded session of 66 minutes 944 where 8,057; with nothing new the runtime does
what 0.15's does. Checks found a test that passed without testing, a taking that
cost a slow computer three frames, and searches that grew with a session's
compiles; a reader given only the code found that a failed compile's code was
never tried again. Each was corrected, and the profile of play counted again.
Every test passed on both systems (1,883 in each development tree, 1,965 and
1,964 in a release's), none skipped. The maintainer's question about the
interpreters was answered with a profile: their time is spread over every step,
and a fifth of a level's code is four fifths of its time, so the hottest code
first was put to them as the step after. Their answers the same day: it is what
they meant by not affecting gameplay; kept and committed; their folders given it
from the commit; a release not yet; and the step after begun at once.
docs/app-log.md, "What a game meets for the first time, compiled while it is
played (ADR 0102)".

**2026-12-24 to 25 (ADR 0103).** The step after it, begun that evening at the
maintainer's word. ADR 0102 compiles all a game has met as one module, and
the game interprets it for as long as that takes: half a minute for a level
of Ratchet & Clank 2, more than two minutes on the stand-in for a slower
computer. A log of what the interpreter carries out, block by block, said
that nine tenths of it is 4% of a level's code, known within a second or two.
So the blocks the interpreter spends its time in are now compiled first, by
themselves, and in use a second or two later, again and again while it is
worth it, with all of the code compiled beside them as before and taking their
place when it comes. The hot blocks alone had been tried and left the game 8%
over "compiled beforehand" for the rest of a level. PCSX2's VU thread now
hands over its plans and takes its code itself, so that nothing waits for it.
Against ADR 0102 as committed, in turns: the CPU thread 8.7% less in that
level on the development computer, and on the stand-in for a slower one the
level takes 118 s where 135 s, with a third of the late frames. A reader given
only the code found that a hot block cut short where another begins could not
run from a module of itself alone, and that the notice could no longer be
worked out; both were corrected, with the rest. The checks, which held six
games' sessions to themselves with it and without, found two things besides.
A session that compiled beside itself writes down fewer block starts, those of
blocks that first ran compiled: ADR 0102's record had said Ratchet & Clank 2's
was the same file, from a run that never used what it had compiled, and was
corrected; what is compiled from such a record is the same code. And the
linker gives one of two programs from the same object files, a stretch of
seldom-run functions in another order, so that a program's SHA-256 names a
link and not its code. A second reader and two long sessions followed, and
the sessions showed what the scene's totals had hidden: once a level is
compiled, the CPU thread works 0.9% more than with ADR 0102 in Ratchet &
Clank 2, where the level's first half minute costs a fifth less. A night's
looking did not find where; two corrections tried in turns did not show and
were not kept. The maintainer's answers on 2026-12-25: kept and committed,
with that cost as the record states it; their folders given it from the
commit; a release not yet; and what was found and left a step of its own,
begun at once. docs/app-log.md, "The code a game spends its time in, compiled
first (ADR 0103)".

**2026-12-25 to 26 (ADR 0104).** The step for what ADR 0103 left, begun the
same day at the maintainer's word. The 0.9% that step seemed to cost once a level
was compiled was not the step. The build that had been timed, and given to
their folders, was 0.7 to 0.9% slower in Ratchet & Clank 2 than every other
build of the same or nearly the same source, its own source built again from
a second count of the profile among them. A first reading of that, that it
was where the same code came to lie, went into the draft record and was then
disproved: the program linked again with filler before its hot part ran as
fast wherever that part began. Disassembled and compared, two builds from
two counts of one profile turned out to differ in a few instructions at half
a dozen places every time, and the slow build was the one of seven whose
dispatcher had two small blocks in the other order. What a level compiled
beside the game does cost over one compiled beforehand was counted instead:
the code it goes on to meet, a few dozen blocks at a time, under the 1% that
was worth a compile. So that is compiled too now, by a lesser measure, while
no compile of all the code is under way. Two readers of the step found that
a compile which was owed could be forgotten where the menu's compile was
given up, and that a block could still be compiled by itself without the one
it needs after it; both corrected. Then the check in a window found what
neither they nor the gates had: in Gran Turismo 3's first minute a burst of
new code was over before the plan had settled, and a thousand blocks of the
menu's hot code were taken as a level's tail, with nothing to follow. A
taking now goes by what it holds. The link that gave one of two programs was
traced to the linker: it sorts the code by who calls whom, writes each
piece's place down under its symbol's name in the order of its own memory,
and PCSX2's two recompilers each have a function named `recReserve`.
Timed against itself in one binary, the lesser measure takes half a percent
off the CPU thread's work over a new level of Ratchet & Clank 2 and seven
tenths in its settled part; that game's whole session of 67 minutes, run
alone, showed nothing growing, with 69 images in use beside the folder's at
its end. A first try at that, both builds at once beside two more games, had
told the opposite, and was the two runs taking the same compile cores from
each other. Every test passed on both systems, none skipped (1,965 and 1,883
on Windows, 1,964 and 1,883 inside WSL), once the Linux tree had been freed
of precompiled headers that Ubuntu's own update had made stale that
afternoon. The maintainer's answers on 2026-12-26: kept and committed; their
folders given it from the commit; a release not yet; and of what could come
after, the vector units' run in Ratchet & Clank 2 first, "Hold it for now".
docs/app-log.md, "What a level goes on to meet, compiled too, and what else
ADR 0103 left (ADR 0104)".

The same day the maintainer asked what to do next, and answered the
recommendation with "Start on the 33 untried games" (ADR 0105). Thirteen
games had been a small sample. 31 of the library's others, the two zipped
ones left out, were made by the wizard with every default and run for their
first two and a half minutes on scripted presses, in a window on a desktop
nobody sees, and each of those sessions was run again against stock PCSX2.
All 31 were made and ran; 26 were the stock run in everything, at every sync
point. The other five were traced to an instruction or a routine each. The
one that mattered was PCSX2's own: the routines that unpack data past the
end of a vector unit's memory take a zero from a register they never clear,
which PCSX2's recompiler seldom touches and a compiler fills, and both Tony
Hawk games send millions of vectors that way. It was found by leaving out,
one after another, the calls compiled code makes by itself, down to one
function that builds a matrix. Pro Evolution Soccer 2014 runs through 11 MB
of nops on its way to its code, and `ps2n-recomp` had made one function of
them, nine minutes of a compiler's time; it now cuts code it follows as it
cuts an executable's. With the compile beside the game all 31 were the
stock run too. Against stock PCSX2 they took 1.01 times its time in the
median, 0.70 to 1.15, as a game's folder is before its first long session;
the eight slowest, compiled for how they are played as a folder is after
it, went from 1.06 to 1.00. The maintainer's answers brought three things
more the same day: the notice of new code only where such code is at least a
thousandth of a processor's work, a new game's memory cards formatted as the
console would, and the two zipped games, unpacked, made and run as the others
were, their copies deleted after. docs/app-log.md, "The games never tried,
made and run, and what they showed corrected (ADR 0105)".

To what comes after it the maintainer answered "c", the FPU's mode Full made
faster: the step the session had offered for Max Payne 2, the one game of those
eight slower than stock PCSX2 once compiled for play (ADR 0106). The offer
rested on a guess, and the first profile undid it. The FPU's arithmetic is 3%
of that game's play; a quarter of it is one loop that waits for the next
picture and calls a function through a pointer each time round, so that neither
PCSX2's rule for such loops nor PS2Native's own takes it. The step went after
that instead, and after the same in every other game. A generator that knew
more forms of loop would have had every game compiled again, and could not
follow a callback at all. So the runtime finds them itself: at an event test it
carries one time round out ahead and keeps nothing of it, and where every
register and all of memory would be as they were, all those short of the next
event pass at once, as exactly as if they had been run. It needs nothing of a
game's folder. Looking cost a game with nothing to find 4% of its time at
first; now each wait let pass pays for the next looks, and with nothing left to
pay with the look ahead goes to sleep, longer each time it wakes in vain. Twice
a version that had passed every comparison was not the last. The games run as
they are played, with VU1 on a thread of its own, showed that both Tony Hawk
games waited for that thread in such loops, and lost pictures. A wait for its
news is run as it always was; and one who read that rule found what it still
missed, the news that comes while the game's own thread sleeps at the end of a
picture, and that the loops compiled code lets pass by itself had had the same
fault for as long as VU1 has had its thread. Then twenty sessions were timed,
and nine took longer with the look ahead than without: to look at a wait can
take longer than to run it. So a wait is looked at once, and known again after
that by the few things it goes by. In twelve of the 33 games more than half of
the time of the PS2's main processor had gone by in such loops. Of twenty
sessions that wait so, ten take 12 to 55% less time and six 2 to 6%, and the
median takes 0.91 times stock PCSX2's time where it took 0.98. The maintainer's
games, which wait little that way, take the time they took. They kept it, for
their games with the next release, and had that release, 0.16, come next.
docs/app-log.md, "A program's waits pass at once wherever an event test finds
them (ADR 0106)".

**2026-12-27 (ADR 0107).** 0.16 was made with the five steps of ADR 0102 to
0106, the version committed first. Its runtime on Windows was built with the
profile ADR 0106 had counted that morning, so that the program released is,
instruction for instruction, the one that step had timed and checked. Every test
passed in the trees the downloads were made from, none skipped (2,059 and
2,058); each download's wizard made Jak and Daxter, and the session ran whole
from it as itself. For the first time a version before it did what ADR 0100 was
for: 0.15's own PS2Native found 0.16, fetched it, put it in place and brought
its game up to date, with nothing to compile. Two things were found on the way.
A header whose text was 0.15's had come to have Windows' line ends in the tree,
and every game would have had its files looked through one by one for it. And
the notes, read by another before the draft, said more than the records do in
seventeen places, one of them left out altogether: that nobody has played a game
by hand with any of what is new. Ten rounds in turns gave the four timed games
0.15's times, and 0.90, 0.97, 0.75 and 0.92 times stock PCSX2's. It was
published at the maintainer's word before a person had played with anything new
in it, and 0.15's own PS2Native then found it on GitHub, fetched it and put it
in place, on both systems. Their folders took it, nothing to compile in any of
the eleven games', and 0.15's release files were deleted, their logs kept.
docs/app-log.md, "0.16 (ADR 0107)".

**2026-12-30 and 31 (ADR 0108).** Three days after 0.16 nobody had played a
game by hand with it, and asked what to do next the maintainer took three of
four things put to them, and five small faults noted at the release. The 31
games of ADR 0105 whose discs are not zipped were made anew by 0.16's own
download and taken into play, each by a list of presses: the way through its
menus found from pictures, then five or six minutes of play written by a fixed
sequence, the stick one way after another. That is a game's engine at work in
its first level, not a game played. Each session was played in a window as a
player has it, compiling what it met beside itself, and none fell under the
console's pace in play. Each was then run again with and without that compile
and was the same run, and held to stock PCSX2 at every sync point: place, time,
pictures and sound the same in all of them, the registers too in 25, and in six
by causes traced to their instructions. Five were of kinds already listed. The
sixth was new: where one instruction of a block has written VU0's accumulator
and a `VMADDw` after it reads it, PCSX2's recompiler leaves the accumulator
clamped, which no instruction on the console does; it is listed, and nothing
was changed for it. The runs that had found the faults of ADR 0104 and ADR
0106, scripts of one computer until then, became a script of the repository
with verdicts, which a release now runs on its download, and the tests compile
beside a running program. The I/O processor was measured before anything was
proposed for it: what it only waits in is 1.6% of the main thread's work at the
most, and nothing was proposed; its compiled code costs two to four hundredths
of a session over PCSX2's own recompiler in the four games looked at. Timed
against stock PCSX2, the median of the 31 sessions takes 0.97 times its time in
play, twelve take less than 0.95 of it and eleven more than 1.02. More went
wrong on the way than in any step before. The computer's disk ran full for a
minute or two, twice: a session held to stock PCSX2 writes every sync point
down, four such records were being written at once, and nobody had looked at
the room. Copies of game folders had come to hold the BIOS images as files of
their own, where a folder has links. The check made for ADR 0106's fault, tried
against the program that had the fault, let it pass in three of four sessions,
because it was run beside five other things; with the computer nearly to itself
it fails as it should, and the check now refuses a busy computer and takes
twice the runs of a game whose runs differ. A game listed as differing in one
register passed while another differed too. And four times a reader who came
after found what was wrong: gaps in the scripts when they had already run,
and in these records statements that the numbers beside them did not bear
out. Every test of the four trees passed, none skipped (1,980; 2,065 and
2,064). The maintainer's answers on 2026-12-31: kept, committed and pushed,
with no release for it; VU0's accumulator left as it is ("Leave it"); the
two zipped games unpacked into the build tree again, to be taken into play
as the 31 were; the BIOS images links again, and ADR 0105's folders deleted
for the disk's room; and next, what the eleven games that take longer than
stock PCSX2 in play spend the difference in, the I/O processor's compiled
code first (ADR 0109). docs/app-log.md, "After 0.16: the games in play, the
checks made permanent, the I/O processor measured, five small faults (ADR
0108)".

**2027-01-01 (ADR 0109).** The step agreed next was to find where the eleven
games that took longer than stock PCSX2 in play lose the time, the I/O
processor's code first. Each session's play profiled on both sides showed
the EE's compiled code taking 13 to 27% more time than the code PCSX2's
recompiler makes, in every one of the eleven. The cause was in ADR 0108's
own script: its folders had been compiled by the compile a launcher runs
before a start, which never
makes a game's counts of play, and a player's folder has them from its
second start on. Counted as a player's folder is and timed again, the 31
take a median of 0.91 times stock PCSX2's time in play, where 0.97 had been
told, and two take more than 1.02, where eleven had. The first, Silent Hill
– Shattered Memories, begins its play after the three minutes a folder
counts: in nine of the 31 sessions the counts hold films and menus and none
of the play, and counted over the whole session, as a trial, it takes 0.99.
Dog's Life makes 19,000 system calls a frame, each of which made every
compiled frame return: a trial that runs the kernel's handler where the
call was made gives it 2.9% and four other games one to two and a half, the
run the same. The two zipped games were unpacked and taken into play at the
maintainer's word; Silent Hill – Origins' play takes 0.58 times stock's
time. Every test of the four trees passed, none skipped (2,026; 2,112 and
2,111).

**2027-01-02 (ADR 0109).** The rest of the step was measuring, and most of
what was tried is not kept. The I/O processor's code, which the maintainer
had named first, costs 1.6 to 3.3% of a session in five of six games; a trial
that took a fifth of its instructions away gave 0.8%, and what was measured
after it points to the jumps from one block to the next. The games' own
compiled code was held to
PCSX2's function by function: three quarters of what it takes more is in
functions that ran seldom or never in the minutes a folder counts. Two
cheaper remedies for that gave nothing, so up to the first ten minutes of a
session are counted now, where three were, as the session recommends it:
3.5% less time in the play of eight games whose play begins late, on
sessions the counts had never seen. Code for AVX2 gave 0.6%, after it had
first taken ten times as long, for old instructions beside new ones.
Reaching main memory without the table of addresses, which Phase 3 had tried
on Jak and Daxter and taken out as slower, gives 0.6 to 3.6% of play in
three games and costs Jak and Daxter 1.0% still. The maintainer's answers
the same day: both changes kept, committed and pushed, with no release for
them by themselves; and next a wait that the look ahead of ADR 0106 leaves,
in which Primal spends a ninth of its main thread's work, then a release
with everything made since 0.16. docs/app-log.md, "What the games slower
than stock PCSX2 in play spend the difference in (ADR 0109)".
