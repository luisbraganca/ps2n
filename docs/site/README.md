# The website

PS2Native's website is one page, at <https://luisbraganca.github.io/ps2n/>.
GitHub Pages serves it from this repository's `docs` folder
([ADR 0014](../adr/0014-the-website-is-served-from-docs.md)), which is also
where the project's documentation is. This file says which is which, where
the page's numbers come from, and how to look at the page before it is
pushed.

## What belongs to the site

| In `docs/` | What it is |
|---|---|
| `index.html` | The page |
| `404.html` | What Pages shows for an address that holds no file. It stands alone: its style is inside it |
| `.nojekyll` | An empty file. It tells Pages to serve the folder as it is, without running Jekyll over it |
| `site/site.css`, `site/site.js` | The page's style and its script |
| `site/screens/` | Windows wizard screenshots for the setup walkthrough |
| `site/brand/` | Copies of six files of the brand kit (below) |
| `site/README.md` | This file |

The other files in `docs/` cover the brief, the assessment, the
logs, the execution model and `adr/`. It is read on GitHub, and the page
links to it there. Pages publishes those files too, as the text they are;
nothing links to them on the site.

Do not move or rename the documentation for the site's sake. Do not delete
`.nojekyll`: without it Pages builds the folder with Jekyll, which turns
every Markdown file into a page of the site and reads `{{` and `{%` in them
as its own template language.

There is no build step and no dependency. The page loads nothing from
another host: no fonts, no libraries, no analytics.

## Looking at it

```powershell
scripts\windows\site.ps1 -Open
```

serves `docs` at `http://localhost:8377/ps2n/` as Pages does, the page for a
missing address included. Elsewhere any static file server over `docs` does.
Opening `docs/index.html` as a file works too, except that the logo does not
put itself together and `404.html` finds nothing.

The site goes live when `main` is pushed: Pages publishes the folder a minute
or so later. Until then nothing of it is public.

## Updating the page

- Keep the tested games in the HTML. The search reads each row's title,
  region and `data-stage`. The two stages are `gameplay` and `menus`.
  Update both counts in Compatibility, the total in the hero link, the
  session dates and the test notes with the table. Reaching a menu says only
  how far the session went.
- The walkthrough groups game and BIOS selection together. `game.png`
  shows the first page of the Windows 0.16 wizard before a file is selected.
  `graphics.png` is the release check's `step-3-05-Graphics.png`. Check
  future screenshots for local user paths, disc information and BIOS data
  before adding them. The launcher and pause menu are HTML examples.
  Their labels come from `wizard/package.cpp`, `host/menu.cpp` and
  `host/main.cpp`.
- Check a new release's file names, links, sizes and SHA-256 values against
  the two archives. Update the version in the page metadata, both calls to
  action, download instructions, FAQ and the current replay table. The
  historical measurements keep their original versions and dates.
- The main chart shows uncapped replay time. Calculate the percentage from
  each published time ratio as `100 × (1 − ratio)`. Update both the text
  and `--saved` in the same row. The desktop axis spans 0 to 25 percent.
  Keep renderer settings and any divergent replays visible with the chart.
- At phone width, check the two download buttons, all four steps, game
  search, the empty result and reset. Test with reduced motion and with
  JavaScript off. Native disclosures keep the older charts, technical notes
  and FAQ accessible in both cases. Links such as `#same-run` open the
  matching disclosure when the script runs.

## Where the page's numbers come from

Every number on the page was measured, and the page gives the date. They are
copies: **when a log changes, change the page**, and the date at the foot of
the page with it. A number that has no line in a log does not go on the
page.

| On the page | From |
|---|---|
| The 0.16 pre-release (27 December 2026), archives and checksums, prerequisites, setup, platform limits, that 0.15 finds it by itself, and that it compiles new code while a game is played | The release's own page on GitHub (tag `v0.16`) and its notes; [ADR 0042](../adr/0042-releases-on-github-beginning-with-0-1.md), [ADR 0107](../adr/0107-0-16-is-released.md); app-log.md, "0.16 (ADR 0107)"; for what is new, [ADR 0102](../adr/0102-what-a-game-meets-for-the-first-time-is-compiled-while-it-is-played.md) to [ADR 0106](../adr/0106-a-programs-waits-pass-at-once-wherever-an-event-test-finds-them.md); until 0.16, 0.15's finding newer versions by itself, [ADR 0101](../adr/0101-0-15-is-released.md), [ADR 0100](../adr/0100-ps2native-brings-itself-up-to-date.md); until 0.15, 0.14's less CPU time during compiled play in five games, [ADR 0099](../adr/0099-0-14-is-released.md), [ADR 0097](../adr/0097-less-processor-time-for-vu0-and-the-iop-during-compiled-play-in-five-games.md); until 0.14, 0.13's faster first visits for Ratchet & Clank 2 and Killzone, [ADR 0096](../adr/0096-0-13-is-released.md), [ADR 0093](../adr/0093-a-first-visit-to-a-level-runs-faster.md), [ADR 0094](../adr/0094-first-visits-smoother-and-compiled-play-lighter-in-five-games.md) and [ADR 0095](../adr/0095-less-processor-time-for-vu1s-interpreter-in-killzones-first-fight.md); for Jak II and Ratchet & Clank 2, [ADR 0090](../adr/0090-jak-ii-and-ratchet-and-clank-2.md). The buttons point at the release's files themselves: **a new release changes them**, and the section's title, date and text with them. Until 0.10 what Linux had been tried with was in the platforms' lines under the roadmap, which was removed at the maintainer's word (ADR 0083) |
| How PS2Native and its games are updated, what looking for a newer version sends, and how to switch it off (the FAQ, `#updates`) | [ADR 0100](../adr/0100-ps2native-brings-itself-up-to-date.md); [development.md](../development.md), "PS2Native bringing itself up to date"; the texts of `wizard/self_update_window.cpp` and `wizard/update_window.cpp` |
| New code is compiled in the background while a game is played (the walkthrough, the figure under "Compile new code as you play", the FAQ); the busiest of it ready about two seconds after the game began compiling it, the rest of what Ratchet & Clank 2 had met in its first level within 40 seconds; the processor that takes | [ADR 0102](../adr/0102-what-a-game-meets-for-the-first-time-is-compiled-while-it-is-played.md); [ADR 0103](../adr/0103-the-code-a-game-spends-its-time-in-is-compiled-first.md), "Measured" (2026-12-24 and 25: 2.0 s on average from the taking to its use, a level's all of the code after 36 to 39 s); `host/beside_plan.h`, `ProcessorsBeside` |
| The walkthrough and FAQ cover compiling new code from the pause menu or on exit, and when the slowdown notice appears | [ADR 0082](../adr/0082-a-game-compiles-at-the-menu-at-the-players-word-and-plays-it-compiled.md); app-log.md, "Compiling at the menu (ADR 0082)"; [ADR 0084](../adr/0084-what-a-session-meets-after-a-compile-at-the-menu-is-compiled-at-its-end.md); app-log.md, "A session's end after a compile at the menu (ADR 0084)", its "The notice only where the game falls behind (2026-12-09)" |
| A game compiles what a session met for the first time when it closes, in a window of its own that can leave it for later, and never starts with anything left to compile, compiling it first, in the same window | [app-log.md](../app-log.md), "Compiled in a window of its own (2026-11-19)"; [ADR 0040](../adr/0040-a-game-compiles-in-a-window-of-its-own-and-never-starts-with-anything-left-to-compile.md) |
| 1,003,452 instructions, 22,668 functions | game-log.md, "What is on the disc" |
| 22,668 functions written in 1.8 s | game-log.md, "G2" |
| "LLVM's compiler": Silent Hill 3 made from its disc image, a `.chd`, in 155 s (154.7 s, the recompile 149 s, on the development computer) | [app-log.md](../app-log.md), "P4.8", "Checked on this computer (2026-11-18)"; [ADR 0036](../adr/0036-the-folder-for-others-how-p4-8-is-done.md) |
| 463 places, 5,079 instructions, then none | game-log.md, "G3", "One rebuild is enough" |
| Verifying accuracy · 38,478,822 checkpoints, 4,199 frame fingerprints and 47,705,744 event checks | game-log.md, "G3", "4,200 frames, with the button press" |
| Performance benchmarks · 0.16 vs stock PCSX2 2.9.198, both with the VU thread enabled. Mean ratios over ten rounds for Jak and Daxter, Gran Turismo 3, Agent Under Fire and Killzone were 0.90, 0.97, 0.75 and 0.92 (10%, 3%, 25% and 8% less elapsed time). The same log gives the seconds, the rendering modes, the diverging Agent Under Fire replays and the WSL 2 result. The earlier 0.2 chart uses PCSX2 2.9.170 | app-log.md, "0.16 (ADR 0107)", "Timed (2026-12-27)" (`build\release\release-0.16-time.log`; inside WSL, `build\wsl\release-0.16-time.log`); until 0.16, 0.14's 0.91, 0.97, 0.76 and 0.92, which 0.15 kept (it changed nothing that runs a game), app-log.md, "0.14 (ADR 0099)", "Timed (2026-12-23)"; until 0.14, 0.13's 0.92, 0.97, 0.76 and 0.93, app-log.md, "0.13 (ADR 0096)", "Timed (2026-12-20)"; for 0.2's, app-log.md, "PS2Native's first change to PCSX2's code (ADR 0050)", "Stock PCSX2 with its VU thread on (2026-11-22)"; [ADR 0047](../adr/0047-the-runtime-built-as-pcsx2s-releases-are-and-with-a-profile-of-play.md), [ADR 0051](../adr/0051-the-comparison-with-stock-pcsx2-said-as-it-is-vu1-on-a-thread-of-its-own-next.md) |
| First sessions · 0.8, 0.9 and PCSX2 2.9.198 with VU1 on its own thread, three rounds on 7 December 2026. The FAQ uses the menu compile ranges of 11–61 seconds and 4–13 seconds | app-log.md, "0.9 (ADR 0081)", "First sessions against 0.8's (2026-12-07)" (`build\measure\first80-turns-F09.log`); [ADR 0080](../adr/0080-first-sessions-faster-interpreters-and-a-games-opening-compiled-first.md), [ADR 0081](../adr/0081-0-9-is-released.md). The note's figures of compiling at the menu: app-log.md, "Compiling at the menu, checked without a window (2026-12-07)", its table. Until 0.9 the chart had 0.2's first sessions (2026-11-22) |
| Six CPU loops · elapsed times and ratios for the best of three runs on 20 November 2026 | app-log.md, "Compiled code against PCSX2's recompilers (2026-11-20)", the table of the six loops |
| Additional compatibility notes | [Application log](../app-log.md), “A border on the right in SSX Tricky” on 25 November (13 minutes), “A session's end after a compile at the menu” on 9 December (Silent Hill 2 at 49.95 Hz), the short Silent Hill 3 session checks in November, and the 0.16 timings below the release heading |
| Tested games and test results · the 33 games made and run by scripts and not counted, all taken into play by lists of presses (app-log.md, "The games never tried, made and run, and what they showed corrected (ADR 0105)" and "After 0.16: the games in play, the checks made permanent, the I/O processor measured, five small faults (ADR 0108)"); 13 Windows trials, 11 reaching gameplay and two tested to menus only (2026-12-17, [ADR 0090](../adr/0090-jak-ii-and-ratchet-and-clank-2.md) and [the recordings](../app-log.md#jak-ii-and-ratchet--clank-2-adr-0090) for Jak II and Ratchet & Clank 2, plus the eleven of 2026-12-09. On 2026-12-09: the nine of 2026-11-28, and Jak 3 and Silent Hill 2: Director's Cut, made by the maintainer with 0.9's wizard on 2026-12-07 and played on 2026-12-09 at the console's pace, Jak 3 in a session of 2 h 38 min, app-log.md, "A session's end after a compile at the menu (ADR 0084)", "What their folders' logs showed (2026-12-09)"; the nine: the eight of 2026-11-25, and Primal, made and played by the maintainer on 2026-11-28, its first session at 94% of the console's pace, app-log.md, "0.6 (ADR 0071)"; the eight: the five of 2026-11-19; SSX Tricky, made on 2026-11-23 and played by the maintainer, its session of 2026-11-25 at the console's pace; Resident Evil – Code: Veronica X and Secret Agent Clank, made the same day and played as far as their menus, app-log.md, "The maintainer's three new games made ready (2026-11-23)", and [ADR 0054](../adr/0054-ps2native-moves-to-pcsx2-2-9-189-and-the-maintainers-three-new-games-are-made-ready.md)); 2,026 tests in the development build on Windows and on Linux (2027-01-02, ADR 0109's change, app-log.md, "What the games slower than stock PCSX2 in play spend the difference in (ADR 0109)", "The tests (2027-01-01 and 02)", with the program `tests/programs/syscalls.s`; 1,980 on 2026-12-31, ADR 0108's change, app-log.md, "After 0.16: the games in play, the checks made permanent, the I/O processor measured, five small faults (ADR 0108)", "The tests (2026-12-31)", with the program `tests/programs/beside.s`; 1,975 on 2026-12-27, ADR 0106's change, app-log.md, "A program's waits pass at once wherever an event test finds them (ADR 0106)", "Checked (2026-12-26 and 27)", with the programs `tests/programs/lookahead.s` and `vufinish.s`; 1,883 on 2026-12-24, ADR 0102's change, app-log.md, "What a game meets for the first time, compiled while it is played (ADR 0102)", "Checked (2026-12-24)", with the 81 tests of compiled code put in use while a program runs; 1,802 on 2026-12-23, ADR 0100's change, as many as the day before, app-log.md, "PS2Native brings itself up to date (ADR 0100)", "Every test (2026-12-23)"; 2026-12-22, ADR 0097's change, app-log.md, "Less processor time for VU0 and the IOP during compiled play, in five games (ADR 0097)", "The checks (2026-12-22)", with the program `tests/programs/vu0clamp.s`; 1,741 on 2026-12-20, ADR 0095's change, app-log.md, "Less processor time for VU1's interpreter in Killzone's first fight (ADR 0095)", "The checks (2026-12-20)", with the program `tests/programs/vuxyz.s`; 1,695 on 2026-12-19, ADR 0094's change, app-log.md, "First visits smoother, compiled play lighter, in five games (ADR 0094)", "The checks (2026-12-19)", with the programs `tests/programs/branches.s` and `entries.s`; 1,611 on 2026-12-18, ADR 0093's change, app-log.md, "A first visit to a level, faster (ADR 0093)", "Every test on both systems (2026-12-18)", with the program `tests/programs/revisit.s`; 1,569 the same day before it, ADR 0091's change, app-log.md, "Code a program loads, compiled as what was in memory together (ADR 0091)", "Tests"; 1,440 on 2026-12-09: on Windows ADR 0084's tree, app-log.md, "A session's end after a compile at the menu (ADR 0084)", "The notice only where the game falls behind (2026-12-09)"; on Linux the tree 0.11 was made from; 2026-12-07, ADR 0082's trees, app-log.md, "Compiling at the menu (ADR 0082)": "Every test on Windows (2026-12-07)" and "Linux, inside WSL 2 (2026-12-07)"), and in the builds that make modules, their runtime built as a release's, 2,112 on Windows and 2,111 on Linux, every one run (2027-01-02, ADR 0109's change, its section; 2,065 and 2,064 on 2026-12-31, ADR 0108's change, its section; 2,059 and 2,058 on 2026-12-27, ADR 0106's change, its section; 1,965 and 1,964 on 2026-12-24, ADR 0102's change, its section; 1,884 and 1,883 on 2026-12-23, ADR 0100's change, its section; 2026-12-22, ADR 0097's change, its section; 1,822 and 1,821 on 2026-12-20, ADR 0095's change, its section; 1,775 and 1,774 on 2026-12-19, ADR 0094's change, its section; 1,689 and 1,688 on 2026-12-18, ADR 0093's change, its section; 1,646 and 1,645 the same day before it, ADR 0091's change, its section; 1,514 and 1,513 on 2026-12-11 and 12, ADR 0088's change, app-log.md, "PCSX2's correction of issue 15223 carried (ADR 0088)", "Every test on both systems (2026-12-11 to 12)"; 1,501 and 1,500 with thirteen comparisons of one program not run on 2026-12-09, the trees 0.11 was made from, app-log.md, "0.11 (ADR 0085)", "Made and tried (2026-12-09)"; the same on 2026-12-07, the trees 0.10 was made from, ADR 0082's 72 tests of a program's modules put in place while it runs among them, app-log.md, "0.10 (ADR 0083)", "Made and tried (2026-12-07)"; 1,429 and 1,428 with twelve not run on 2026-12-07, the trees 0.9 was made from, ADR 0080's 73 tests of the interpreters among them, app-log.md, "0.9 (ADR 0081)", "Made and tried (2026-12-07)"; 1,367, 1,357 and 1,356 with eleven not run on 2026-12-05, the trees 0.8 was made from, app-log.md, "0.8 (ADR 0079)", "Made and tried (2026-12-05)"; the same on 2026-12-04 in the trees 0.7 was made from, app-log.md, "0.7 (ADR 0076)", "Made and tried (2026-12-04)", with the programs `tests/programs/waitloop.s` and `gswait.s` of ADR 0075's second round; 1,285, 1,275 and 1,274 on 2026-11-30, with the program `tests/programs/fpufull.s` and the comparisons in the EE FPU's clamping mode Full, ADR 0069's seventh step; 1,216, 1,206 and 1,205 on 2026-11-29, with the program `tests/programs/mpegskip.s` and the comparisons at the full VU0 sync and the MPEG skip, its sixth; 1,148, 1,138 and 1,137 the same day before it, with those at the mVU flag hack off, its fifth; 1,125, 1,115 and 1,114 before that, with those at the VU XGKick sync fix, its fourth; 1,104, 1,094 and 1,093 before that, with the comparisons at the rounding modes, the VUs' clamping modes and five game fixes of the processors, its third; 871, 861 and 860 on 2026-11-28, with the comparisons at the settings of PCSX2's made changeable before and the programs `tests/programs/intcspin.s` and `gifstat.s`; 639, 637 and 636 after its first step, three comparisons not run; 556, 554 and 553 from 2026-11-23, with the thirteen of `tests/programs/overlay.s`, ADR 0057; 543, 541 and 540 from 2026-11-22), and that two of Linux's tests were skipped there until that day; the interpreters 2.2 times as fast as PCSX2's, 7.56 s and 16.66 s, and since 0.9 a first session without the opening 22% (Jak and Daxter) and 7% (Gran Turismo 3) less time than with 0.8's | ADR 0042 and the release's notes; app-log.md, "VU1 on a thread of its own (ADR 0051)": "Held to PCSX2's VU recompiler, and the tests (2026-11-22)" and "The tests on Linux, and the self-tests' compiled blocks there (2026-11-22)" (the tests of the four trees, the two skipped), and "The runtime itself: link-time optimization, and a profile of play (2026-11-21)" (the defect of PCSX2's); app-log.md, "Code met for the first time (2026-11-20)"; app-log.md, "0.9 (ADR 0081)", "First sessions against 0.8's (2026-12-07)" (the interpreters since 0.9); app-log.md, "Three of PCSX2's speed hacks made changeable (ADR 0069)" (the tests of the four trees, 2026-11-28, its "The third step" to "The sixth step", 2026-11-29, and "The seventh step", 2026-11-30) |
| "Performance benchmarks" · the development computer, an Intel i5-14600KF with Windows 11, every number on the page measured on it, the number for Linux inside WSL 2 on it | `CLAUDE.md`, "Development machine"; each release's notes, "Known limits" ("The speed figures are from one computer (an Intel i5-14600KF, 14 cores).", in 0.16's; "The speed figures are from one computer (an Intel i5-14600KF, 14 cores) and from four games' sessions", in 0.15's; ", from four games' sessions and from scenes of five games' sessions", in 0.14's; "from four games' sessions and from first visits in five games' sessions", in 0.13's; "(an Intel i5-14600KF), four games and Ratchet & Clank 2's session", in 0.12's; until then "and four games") |
| That PCSX2 is used as released but for PS2Native's changes to its code, eight so far: the first since 0.3, the second, a missing include, since 0.5, the third and fourth, for speed, since 0.8, the fifth and sixth, corrections that can change what a game does, since 0.12, the seventh, for speed, since 0.13 (on `main` from 2026-12-20), the eighth, a correction that can change what a game does, since 0.16 (on `main` from 2026-12-26); 0.16 has all eight, 0.13 to 0.15 the first seven, 0.12 the first six, 0.8 to 0.11 the first four, 0.2 none (the pipeline and footer) | `patches/pcsx2/README.md`, [ADR 0050](../adr/0050-pcsx2s-vu-thread-not-woken-where-it-is-not-in-use-ps2natives-first-change-to-pcsx2s-code.md), [ADR 0062](../adr/0062-ps2native-moves-to-pcsx2-2-9-198-carrying-a-missing-include.md), [ADR 0078](../adr/0078-speed-pcsx2s-own-work-on-the-cpu-thread-with-patches-to-pcsx2-measured-first.md), [ADR 0087](../adr/0087-vu0-micro-programs-start-with-the-current-status-flags-the-correction-carried-after-30-days.md), [ADR 0088](../adr/0088-a-masked-vif-unpack-reads-its-own-mask-tables-pcsx2s-correction-carried.md), [ADR 0095](../adr/0095-less-processor-time-for-vu1s-interpreter-in-killzones-first-fight.md), [ADR 0105](../adr/0105-the-games-never-tried-made-and-run-and-what-they-showed-corrected.md) |
| "From PS2 instructions to C++": the generated code of `ps2n-recomp` 0.12.0, its block's entry `PS2N_BLOCK_START(blocks[10], …)` (until 2026-12-08 the page showed an earlier recompiler's `(10, …)`), its registers in locals (`g2`, `g8`, `g9`, `g10`, `g11`) | `build\windows-clang\ps2n\generated\bench.cpp`, below |
| 59 of 63 test programs | game-log.md, "The timing difference", "What was measured" |
| The longer run: three and a half minutes of the first level, 93,221,937 moments, 1,750 pictures compared | game-log.md, "G4", "The compiled game against stock PCSX2" |
| 51 instructions interpreted in the first 4,200 frames, at boot; the BIOS kernel "Static" | game-log.md, "G8": "The game's code in kernel memory, compiled with the game", "What is still interpreted, and why" |
| "Understanding static recompilation": the vector units' micro programs static, not one block of them interpreted in the run into Killzone's first level and none on PCSX2's recompiler | game-log.md, "G11", "Where G11 stands"; [ADR 0003](../adr/0003-no-jit-in-generated-games.md) |
| "Understanding static recompilation": the IOP's modules static, not one block of them interpreted in the run into Killzone's first level and none on PCSX2's recompiler, no stand-in in use; the machine's socket for both processors | game-log.md, "G12", "Where G12 stands", and "Open", "No stand-in is left"; ADR 0003 |
| The longer run: "the second processor's place and registers compared too since 2026-11-14" | game-log.md, "G12", "The IOP's place and registers held to the stock run" and "Where G12 stands" |
| 40 of 55, 39, 38, and "on no line" | [ADR 0005](../adr/0005-never-further-from-the-console-than-pcsx2.md) |
| 204 instructions, 4,077,475 and 36,976,118 cases | [poc-log.md](../poc-log.md), "Increment 5" |
| "A few percent from one build to the next" (the six loops) | game-log.md, "G10", "Where it stands (main tree, 2026-11-13)" and "The website's two charts, measured again" |
| The six loops in the proof of concept: 1.47 and 1.15 | poc-log.md, "P4 Measurement" |
| PCSX2 `v2.9.198` | [ADR 0004](../adr/0004-proof-of-concept-environment.md) (`v2.9.170`), [ADR 0054](../adr/0054-ps2native-moves-to-pcsx2-2-9-189-and-the-maintainers-three-new-games-are-made-ready.md) (`v2.9.189`), [ADR 0062](../adr/0062-ps2native-moves-to-pcsx2-2-9-198-carrying-a-missing-include.md) (`v2.9.198`) |

The code under "From PS2 instructions to C++" is real. The left side is what
`ps2n-recomp disasm <bench.elf> --at 0x001000CC --count 7` prints for
`tests/programs/bench.s`; the right side is the same block in
`build\windows-clang\ps2n\generated\bench.cpp` (`fn_001000C0`), without the
comment at the end of each line. If the recompiler comes to write that block
differently, the page should show what it writes then. It is from the
project's own test program: nothing on the site comes from a game or from a
BIOS, and nothing may.

The two moving pictures that stand for something (the squares that cross
from the instructions to the C++, and the two lanes under "Verifying accuracy")
are illustrations, and the lanes say so.

## The brand

The logo and the icons in `site/brand/` are copies, byte for byte, of files
in `assets/branding` (Pages cannot reach outside `docs`):
`logos/ps2native-horizontal-dark.png`, `icons/favicon.ico`,
`icons/ps2native-icon-blue-64.png`, `-128.png` and `-180.png`, and
`social/ps2native-social-1280x640.png`. If the kit changes, copy them again.
The page follows the kit's README: the dark logo on navy, never narrower
than 280 px, the emblem alone where there is less room, and the kit's
colours. PCSX2's logo is nowhere on it
([ADR 0012](../adr/0012-ps2native-branding-not-pcsx2s.md)).

The squares that fly together into the logo are sampled from the logo's own
picture when the page loads, so they make the logo and not a drawing of it.

## Motion

Everything that moves is behind `html[data-motion="on"]`. The first script
in `index.html` sets it to `off` for a reader whose system asks for reduced
motion, and the switch in the page's footer sets it either way and remembers
the choice. With motion off, the diagrams stay still. With JavaScript off, all
four setup steps and the unfiltered table are visible, and the reader
can still open the technical sections and FAQ.

## If the site moves

Its address is written in three places: `<link rel="canonical">` and the
`og:` tags in `index.html`, `<base>` in `404.html`, and this file. A custom
domain, or another name for the repository, changes all three, and the
default of `-Path` in `scripts\windows\site.ps1`.
