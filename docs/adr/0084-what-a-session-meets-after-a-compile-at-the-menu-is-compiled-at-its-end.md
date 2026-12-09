# ADR 0084: What a session meets after a compile at the menu is compiled at its end

- Date: 2026-12-09
- Status: accepted (the maintainer's answers, below); the fix and the notice
  committed and in their folders; 0.11 is ADR 0085.

## Context

The maintainer played two games on 2026-12-09 with 0.10's programs
([ADR 0083](0083-0-10-is-released.md)): Jak 3, and Silent Hill 2 – Director's
Cut, both made with 0.9's wizard on 2026-12-07. Then they wrote:

> I played Jak 3 a lot and opened Silent Hill 2. Here is some feedback:
> - I compiled Silent Hill 2 using the initial compilation feature, doesn't
>   that mean that I shouldn't see the interpreted code alert as soon as I
>   opened the game?
> - When playing Jak 3 I spammed the menu compilation item feature, however,
>   there was a time that even if there was nothing to compile on the menu
>   item, when closing the game, it still compiled something. Is it normal?

Their folders' logs were read where they are, and nothing in the folders was
changed. They show the following.

- **Silent Hill 2's notice.** The game's opening, which the wizard played
  ([ADR 0080](0080-first-sessions-faster-interpreters-and-a-games-opening-compiled-first.md)),
  compiles what the opening met:
  - the opening pressed START at frame 600, then CROSS and START in turn every
    300 frames, on an empty memory card;
  - the session met nothing new before frame 600;
  - the maintainer first touched the controller at frame 1,289;
  - from frame 630 (12.6 s at 50 frames a second) the session met code the
    opening had not, most likely because the two went separate ways at frame
    600. The logs do not say which processor's code came first.

  In all, the session met:
  - 262 blocks of IOP code, where the opening had 7,895;
  - 17 blocks of micro code, where the opening had 129;
  - 35 blocks of code the game loads outside its executable, where the opening
    had met other code at the same address.

  None of the executable's code ran interpreted. The interpreted code was at
  most 1.30% of the IOP's blocks and 1.28% of the vector units' blocks in any
  half second, and the game kept 49.95 frames a second where the console shows
  50. The notice shows for any new code, however little
  ([ADR 0055](0055-a-session-writes-down-the-pace-it-kept-and-the-notice-shows-for-any-new-code.md)),
  at most once a minute. It was shown twice. A compile at the menu (6.9 s, 36
  files) took all of it, and the session met nothing new after it.
- **Jak 3's compile at closing.** This was
  [ADR 0045](0045-a-games-folder-counts-its-profile-on-a-run-again-of-a-session-after-play.md)'s
  compile for how the game is played. It runs once for a game, after its first
  session of at least 3 minutes. The session's first 3 minutes are run again to
  count what runs, and the game is compiled again with the counts. It took 3 min
  19 s after the first session (10:43 to 10:59), and the second session's end
  compiled nothing. Silent Hill 2's session was under 2 minutes of play, so its
  turn comes after a longer one.
- **A defect of 0.10's**
  ([ADR 0082](0082-a-game-compiles-at-the-menu-at-the-players-word-and-plays-it-compiled.md)).
  - **What goes wrong.** The merge (`Pipeline::mergeCaptures`,
    `wizard/pipeline.cpp`) names in `captures\merged.txt` every folder under
    `sessions`, the session still being played among them. That folder holds
    nothing of the session's record yet: the runtime writes the record when the
    session ends. A compile at the menu runs while the session is played, so it
    names the session as merged. At the session's end the compile after it
    passes over the session's record ("nothing new"), and so does every compile
    after. What the session met after its last compile at the menu is never
    compiled.
  - **What it cost.** Jak 3's first session and Silent Hill 2's lost nothing:
    their last compile at the menu came less than a minute before the game was
    closed, and nothing new was met in between. Jak 3's second session (11:48 to
    14:32, five compiles at the menu, the last at 13:25) lost what it met from
    13:26 on: 20,616 blocks of the code the game loads, 33 blocks of micro code
    and 1 block of IOP code. They are the ones its report counts as still
    interpreted at the end.
  - **Why ADR 0082's checks missed it.** Their check of a session's end
    (`build\measure\pause82-checks.ps1`) made the session's folder only after
    the run had ended, and put the run's record in it. In real play the folder
    is there from the session's start.
  - **Known before, as a trap of checks.** That a compile takes an empty
    session folder for merged was known since 2026-12-02 (ADR 0074's checks).
    Until ADR 0082, no compile ran while a session was played.
- **Jak 3's notice.** In the second session it was shown 138 times in 2 h 38 min
  of play. Code met for the first time ran in 5,447 of 18,902 half seconds:
  2.35% of the EE's cycles in all, at most 34% in one half second. The game kept
  59.93 frames a second, as the console shows; 2 of 1,890 stretches of
  300 frames fell under 99% of that: the first, and one an hour and 25 minutes
  in.

## Decision

Three questions were put to the maintainer, each with a recommendation. Their
answers, on 2026-12-09, were the options they chose:

1. A defect in 0.10's compile at the menu: what a session meets after your last
   compile at the menu is never compiled, not at closing and not at the next
   start. Fix it now?

   > Fix and test it (Recommended)

2. Your Jak 3 folder: your second session (11:48 to 14:32) met code after your
   last compile at the menu that was never compiled: 20,616 pieces of the game's
   loaded code, 33 of vector-unit code, 1 of I/O processor code. Should its next
   start compile them?

   > Yes, at its next start (Recommended)

3. In Jak 3 the 'code met for the first time' notice came back 138 times in your
   second session. Some new code was met in 29% of its half-seconds, although
   the game kept full speed. Look into why Jak 3 keeps meeting new code, and
   whether the notice should show that often?

   > Yes, look into it (Recommended)

How they are read:

- **The fix.** A session's folder is merged, and named in `merged.txt`, only
  once the session's record is in it. A session still being played is left for
  a later compile.
  - **A check that plays it as it is played.** The session's folder is there
    while the compile at the menu runs, and the session's end is followed by the
    compile after it. With 0.10's programs it shows the loss, and with the fix
    the session's end compiles what came after.
  - **Every test passing on both systems,** none skipped.
  - **Nothing committed** until they say.
- **Their Jak 3 folder.** The line naming the session `20261209-114807` is
  removed from `captures\merged.txt`, and nothing else is changed. It is tried
  first on a copy in `build\measure`, and the folder's next start then compiles
  what that session met. The folder's programs stay 0.10's until the
  maintainer says otherwise, so a session there that compiles at the menu can
  lose its last part again until then.
- **Jak 3's notice.** Its records are read, and anything run is run on copies in
  `build\measure`. The aim is to learn what kind of code keeps being new and
  what would make it rarer. Any change is put to them first.

The session's choices, for the maintainer to decide otherwise:

- **A file of the record is enough.** A session's folder is merged, and named,
  once any of the five files of its record is there (`wizard/merge_plan.h`).
  The runtime writes them when the session ends, and the compile after a
  session starts only once the game has ended. A session whose game stopped
  before its record was written whole is merged with what it holds, as before.
  A folder with none, of a game that never wrote its record, is no longer named
  either; nothing else reads the names but the merge and the wizard's question
  whether a folder has had a session merged (the opening's).
- **No repair by newer programs.** Folders that 0.10's programs left so are not
  looked for when they are given newer ones. What a session lost is met again
  when the game goes there again, and compiled then. Of the maintainer's
  folders only Jak 3's had lost any (one of its two sessions with compiles at
  the menu; Silent Hill 2's one lost nothing), and it was put right by hand.
- **The check of a session's end** now makes the session's folder before the
  run, as the runtime does (docs/development.md).
- **On Linux,** where the merge is the same code, the unit test and every test
  inside WSL 2 check the fix; no session was run in a folder there.
- **A record named already** is merged again where it holds a file the
  folder's captures lacked when the compile began. Before, the functions'
  order (`functions-ran.txt`) was looked for again after each record, so only
  the first such record was merged again for it. Only a folder whose own order
  was lost meets this.
- **The notice is left as it is** until the maintainer decides, from what was
  found (below).
- **Compiling the same loaded code once for every address it is met at** is not
  begun. It would be a large change to how loaded code is compiled and found,
  with its checks against stock PCSX2, and Jak 3 kept the console's pace on the
  development computer without it. It is offered to the maintainer to look
  into.

## Built and checked (2026-12-09)

docs/app-log.md, "A session's end after a compile at the menu (ADR 0084)", has
the detail.

- **The rule** in `wizard/merge_plan.h`, which `Pipeline::mergeCaptures` asks,
  and the unit test `unit/wizard`, which holds it.
- **Checked as a session is played:** Jak and Daxter's folder, made from its
  disc by a PS2Native folder built with the fix, on two copies, one with 0.10's
  `ps2n-remake`. Its session was run whole, compiling at the menu at frame 1,800,
  with the session's folder there all the while, and then the folder's compile
  after a session ran, and the session again.
  - **With 0.10's program,** the compile at the menu named the running session,
    the compile after it found "nothing new", and the session run again
    interpreted 1,104 blocks of loaded code, 367 of VU1's micro code and 77 of
    the IOP's, met first after frame 1,800.
  - **With the fix,** the compile at the menu named only its own record, the
    compile after the session merged the session's record (70 of 370 files, 21
    s), and the session run again interpreted none of these.
  - Every run was the session at every one of its 167 fingerprints.
- **Every test passes,** none skipped: on Windows 1,440 in the development tree
  and 1,501 in the tree that makes modules, 13 disabled there as in 0.10's;
  inside WSL 2 (Ubuntu 22.04), 1,440 and 1,500, the same 13 disabled.

## Their Jak 3 folder (2026-12-09)

Tried first on a copy in `build\measure\repair84`: the line naming the session
`20261209-114807` taken out of `captures\merged.txt`, the copy's own
`ps2n-remake --before-play` merged that session and compiled what it had lost
(20,616 blocks of loaded code, 33 of micro code, 1 of IOP code; 242 of 611
files, 68 s), and a second start found nothing new. The same line was then
taken out of their folder's `merged.txt` at 17:00 UTC, no game running, and
nothing else was changed. Their next start of Jak 3 compiles it, in the
launcher's window, before the game starts.

## Why Jak 3 keeps meeting new code (2026-12-09)

docs/app-log.md, "Why Jak 3 keeps meeting new code", has the detail.

- **All of it is code the game loads,** outside its executable, all through a
  session: 78,641 blocks in the second session, from 3,092 to 20,616 in each of
  the six parts its five compiles at the menu cut it into.
- **Half of it is the same code at another address.** 54% of those blocks have
  the same words as a block met at another address, and 34% had been compiled
  before the session began, at another address. PS2Native compiles loaded code
  for the address it was met at ([ADR 0057](0057-code-run-outside-an-executable-every-version-compiled-picked-by-what-memory-holds.md)):
  its branches and calls are compiled with the addresses they name, and the
  blocks by which time is counted (ADR 0011) are formed as PCSX2's recompiler
  forms them, by address, ending one at each 4 KB page. So the same code at
  another address is new to it. Of the 34%, a quarter (8.3% of all) was at the
  same place in a 4 KB page.
- **It cost little on the development computer:** 2.35% of the EE's cycles in
  all. The game kept the console's pace in all but 2 of the 1,890 stretches of
  300 frames in its record: the first, which ran no new code, and one an hour
  and 25 minutes in, at 98.7% of it, where 0.11% of the EE's cycles were
  interpreted. Short hitches, a frame of more than 25 ms, came in 20 of them,
  19 with new code, but no more often where more of it was interpreted.
- **The notice,** for any new code at most once a minute, was shown 138 times in
  158 minutes of play. Estimated from the record's 5-second stretches:
  - with 1% of a processor's work, the rule before ADR 0055: in at least 44 of
    the 158 minutes;
  - with 5%: in at least 16;
  - only where the game fell behind the console while new code ran: in one
    stretch of 5 seconds.

## Put to the maintainer (2026-12-09)

Four questions, each with a recommendation, once every test had passed. Their
answers, the same day, were the options they chose:

1. The fix for 0.10's compile at the menu is done and checked. Every test
   passed on Windows and Linux, none skipped. Commit it to main with its records
   (ADR 0084 and the docs) and push?

   > Commit and push (Recommended)

2. Give your PS2Native folders (Windows and WSL) and your ten game folders the
   fixed programs now, so a compile at the menu stops losing the end of a
   session? Nothing of a game is compiled again, and memory cards, sessions and
   settings stay as they are.

   > Now, after the commit (Recommended)

3. Jak 3 meets new code almost all the time: it loads its code as it plays,
   and about half of it is code already met at another address, which PS2Native
   compiles separately for each address. The notice shows for any new code, at
   most once a minute: 138 times in your 158 minutes, though the game kept full
   speed. When should the notice show?

   > Only when it slows the game (Recommended)

   The option said: "When the game falls behind the console's speed for a few
   seconds while running new code. Estimated about once in your Jak 3 session.
   On a slower PC it shows when it matters. The menu still offers 'Compile new
   code' whenever there is some." The others were "When new code is 1% of the
   work", "At most every 10 minutes" and "Keep it as it is".

4. Delete the copies this work made: a copy of your Jak 3 folder (0.8 GB,
   `build\measure\repair84`) and the check's PS2Native and Jak and Daxter
   folders (1.4 GB, `build\measure\merge84`)? Their logs and scripts stay.

   > Yes, delete them (Recommended)

How they are read:

- **Committed and pushed,** with these records; the commit's date asked on its
  own.
- **Their folders:** their PS2Native folders made again from the commit
  (`build\kit`, and inside WSL `build/PS2Native`), their games kept, and their
  ten game folders given its programs by their PS2Native folder's wizard, as
  docs/development.md says ("The maintainer's game folders brought up to
  date"). Nothing of a game is compiled again: the compiled code and the module
  version are as they were. What Jak 3's second session lost is compiled by the
  update itself, which runs each folder's compile before play as the game's
  next start would.
- **The notice** shows only where the game falls behind the console's pace for
  a few seconds while it runs code met for the first time. That replaces ADR
  0055's notice for any new code; its record of the pace a session kept stays.
  The menu's "Compile new code" is as it was, offered whenever the session has
  met code not compiled yet. It is a step of its own: built, measured and
  checked, and put to the maintainer before it goes into their folders or a
  release.
- **The copies deleted** after the commit: `build\measure\repair84`,
  `build\measure\merge84` and the runs' folders the check made in the
  development tree (`m84-*`); their logs and scripts kept.
- **A release** with the fix is asked once the notice is built, so that one
  release carries both.

## Done the same day (2026-12-09)

- **Committed and pushed:** `c8865ab`.
- **Their PS2Native folders** made again from it: on Windows `build\kit`, its
  licences naming the commit, and inside WSL `build/PS2Native`, which has no
  games.
- **Their ten game folders** given its programs by their PS2Native folder's
  wizard, from 17:52 to 17:55 UTC with no game running
  (`scripts\windows\update-games.ps1`; its log is
  `build\measure\update-games-84.log`).
  - Each folder's compile before play found nothing new, except Jak 3's. That
    one merged the session `20261209-114807` and compiled what it had lost:
    231 of 242 files came to other code, in 71 s.
  - Each folder with a session ran 900 frames of its latest session again with
    its new programs, and was the session at all 18 fingerprints. Resident Evil
    – Code: Veronica X and Secret Agent Clank have no session. Jak 3's run
    interpreted 4,399 of its 4.4 billion EE cycles.
  - Their memory cards and sessions are as they were, and the wizard, asked
    again, found each folder up to date.
  - **Jak 3 counts once more.** The update brought the folder up to date, and
    its compile before play then compiled code, so the folder is marked to
    count again (`work\count-again.txt`; ADR 0045, ADR 0072). After its next
    session of 3 minutes or more, it compiles for about 3 minutes at closing,
    as after its first session. SSX Tricky has had the same mark since 0.6,
    and has not been played for 3 minutes since.
- **The copies deleted:** `build\measure\repair84` (0.82 GB), the copies and
  the PS2Native folder in `build\measure\merge84` (1.39 GB), and the four
  runs' folders `m84-*` in the development tree (0.10 GB). Their logs and
  scripts are kept.

## The notice only where the game falls behind (2026-12-09)

Built at the maintainer's "Only when it slows the game (Recommended)", above.

- **The rule** is in `host/new_code_notice.h`. `WatchNewCode` (`host/main.cpp`)
  asks it every 30 frames.
  - **Each reading** has the frame, the time played (without the time the menu
    over the game was open), and whether code met for the first time ran since
    the reading before. That last part is as before: code the EE recorded for
    the next compile, or a block of the IOP's or the vector units' code run
    interpreted.
  - **Behind** means that over the last six readings (180 frames: 3 s at 60
    frames a second, 3.6 s at 50) the game showed fewer than 98% of the
    console's frames a second (`GetVerticalFrequency`), and code met for the
    first time ran in at least one of them.
  - **The notice** then shows as before: for five seconds, at most once a
    minute.
- **The run's log** says each time the notice was due, with the pace that
  made it so. A game folder's `last-run.log` has it too, for example: "frame
  5100: behind the console's pace while running code met for the first time,
  48.86 frames a second over the last 3.6 s where the console shows 50.00: the
  notice shown". The report's line on new code adds at how many readings the
  game was behind with new code, and how often the notice was due and shown.

The session's choices, for the maintainer to decide otherwise:

- **98% over three seconds.** PCSX2's frame limiter makes up for a frame late
  by less than a frame's time, and gives up whole frames beyond that
  (`VMManager::Internal::Throttle`). So the game counts as behind only where it
  lost about four frames' time in three seconds: a stutter the player sees, or
  a game going slower. On Jak 3's record of 5-second stretches, that comes to
  about once: one stretch with new code fell under 99% of the console's pace
  (98.7%, an hour and 25 minutes in).
- **No decision until there are seven readings,** the first about 4 s into a
  session. After a reboot, and after a compile at the menu puts its modules in
  place, the readings begin again. The minute since the last notice still
  counts.
- **The cause is not looked for.** A game behind the console's pace while it
  runs new code shows the notice even where something else holds it back:
  the graphics card, or another program. Compiling at the menu helps only
  where the new code is the cause; what it compiles would be compiled at
  closing anyway.
- **The notice's words are as they were:** "Running code met for the first
  time, interpreted", and "It may be slower now. Press Esc to compile it, or
  PS2Native compiles it when you close the game."
- **Without a window,** a session run again goes as fast as it can. There the
  readings show only where this computer fell behind even so, and nothing is
  shown.
- **ADR 0055's record of the pace** a session kept (`pace.txt`) stays as it
  was.

### Checked (2026-12-09)

docs/app-log.md, "The notice only where the game falls behind", has the
detail.

- **The rule's unit test** (`unit/host`) has nine cases:
  - a game at the console's pace with new code at every reading: no notice in
    2,000 readings;
  - a game behind it with new code: the notice, once a minute;
  - behind without new code, and new code met only before the readings: no
    notice;
  - one hitch in three seconds: no notice; two: the notice;
  - the menu's time left out, a console of 50 frames a second, the readings
    begun again, and no pace known.
- **In the game's window,** on the measurement's hidden desktop, muted
  (`build\measure\notice84-check.ps1`):
  - Jak and Daxter's folder was made from its disc by a PS2Native folder built
    with the change, with `--no-opening`, so that nearly everything a session
    meets is new;
  - each run was on a copy, started as its launcher starts it, for 9,000
    frames with nothing pressed;
  - every run met new code in all 299 of its half seconds, 63% of the EE's
    cycles interpreted.

  | Run | Frames a second (the console: 50) | Stretches of 300 frames under 98% | Readings behind with new code | Notice shown |
  |---|---:|---:|---:|---:|
  | 0.10's runtime (for any new code) | 49.98 | 0 of 30 | not counted | 3 |
  | The change | 49.95 | 0 of 30 | 6 | 1 |
  | The change, again | 49.95 | 0 of 30 | 3 | 1 |
  | The change, with the reference interpreters | 41.53 | 20 of 30 | 181 | 3 |

  - **The change's notices** came at a stutter. The first run's was at frame
    5,100 (48.86 frames a second over 3.6 s) and the second's at frame 3,810
    (48.91). Each time there were frames of 43 to 53 ms on the CPU thread,
    where 0.10's run had none over 23 ms in the same stretches. The runs
    interpreted the same share of the work there, so something else on the
    computer held the game back.
  - **With the reference interpreters** (`-interpreters reference`, slower
    than 0.9's), the game was behind in 20 of the 30 stretches. The notice
    showed at frames 1,650, 4,770 and 6,990, a minute or more apart.
- **Every test passes,** none skipped: on Windows 1,440 in the development tree
  and 1,501 in the tree that makes modules, 13 disabled there as before; inside
  WSL 2 (Ubuntu 22.04), 1,440 and 1,500, the same 13 disabled; and the unit
  tests on both, `unit/host` among them.

## Put to the maintainer, the notice (2026-12-09)

Four questions, each with a recommendation, once every test had passed. Their
answers, the same day, were the options they chose:

1. The new notice (shown only when the game falls behind the console's speed
   while running new code) is built and checked, and every test passed on
   Windows and Linux. Commit it to main with its records and push?

   > Commit and push (Recommended)

2. Give your PS2Native folders (Windows and WSL) and your ten game folders the
   new notice now? Nothing of a game is compiled again, and memory cards,
   sessions and settings stay as they are.

   > Now, after the commit (Recommended)

3. Make release 0.11, carrying today's merge fix and the new notice? It
   follows the usual release steps on both systems (release builds, every
   test, a check of a game folder). The README and website change to say the
   notice shows only when the game slows. Publishing still waits for your
   word.

   > Yes, prepare 0.11 (Recommended)

4. In the check, the new notice still showed once in each 3-minute run, at a
   brief stutter of a few frames that the new code didn't cause. Its line is
   98% of the console's speed over 3 seconds. Keep 98%, or make it 95% so only
   clear slowdowns show it?

   > Keep 98% (Recommended)

How they are read:

- **Committed and pushed** with these records; the commit's date asked on its
  own.
- **Their folders** made again from that commit, as after the fix: their
  PS2Native folders on both systems, and their ten game folders through their
  PS2Native folder's wizard. Jak 3's mark to count once more stays.
- **0.11 prepared** as docs/development.md's "A release" has it, with the
  README and the website saying when the notice shows. It is published only at
  the maintainer's word.
- **98% stays,** as the session chose it.

### Done the same day (2026-12-09)

- **Committed and pushed** as `514c4c6`.
- **Their folders:** their PS2Native folders made again from it on both
  systems, and their ten game folders brought up to date by its wizard (19:57
  to 19:59 UTC). None compiled anything; each with a session ran 900 frames of
  its latest session again, as the session at all 18 fingerprints; their
  memory cards were as before. Jak 3's mark to count once more stays.
- **0.11** is [ADR 0085](0085-0-11-is-released.md).
