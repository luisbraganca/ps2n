# ADR 0080: First sessions: faster interpreters, and a game's opening compiled before it is first played, measured first

- Date: 2026-12-06
- Status: accepted (the maintainer's words, and their approval of the step's
  plan, below).

## Context

- **A game's first session is the slowest thing left.** Jak and Daxter's timed
  session, 8,357 frames, run whole from a folder made from the disc alone,
  takes about 200 s: 205.8 to 209.6 s with 0.7's code, 201.0 and 201.5 s
  (profiled) with ADR 0077's interpreter, which 0.8 has. The console shows those
  frames in about 141 s. Compiled, the game runs them in 30.66 s, and stock
  PCSX2 v2.9.198 in 33.87 s. The first-session runs had VU1 on the CPU thread
  and nothing drawn, as the release's check runs them; the compiled and stock
  numbers have the VU thread on (0.8's timing). A first session as users play
  it, with the VU thread on and the picture drawn, has never been timed.
- **Why it is slow:** nothing the game loads at run time is compiled yet. Jak
  and Daxter loads its code from its data. In that run:
  - 58.56% of the EE's cycles are interpreted (17,151,756,017 instructions);
  - all micro code of both vector units is interpreted (15.0 billion
    instruction pairs of VU1's, 2.7 billion of VU0's);
  - all of the IOP's code is interpreted (324 million blocks).

  In its profile, the vector units' interpreter takes 51% of the CPU thread's
  samples, the EE's 32% and the IOP's 6%
  (`build\measure\profiles-77a\jak-first-c48-r1.txt`).
- **Another game:** Gran Turismo 3's first session took 55.6 s with the VU
  thread and 68.4 s without. Stock PCSX2, with VU1 on its CPU thread, took
  20.8 s (0.3, 2026-11-22).
- **The rules that stand:**
  - no recompiler for PS2 code ships in a game (ADR 0003, ADR 0006);
  - nothing is compiled while a game plays (ADR 0037, ADR 0040);
  - first sessions get faster within those rules (ADR 0043, "Faster
    interpreters").

  ADR 0043 made PS2Native's interpreters 2.2 times as fast as PCSX2's own.
  Since then none has been changed for speed, except where the vector units'
  interpreter lies in memory (ADR 0077).
- **Phase 4's proposal** (`docs/phase4-proposal.md`) judged the wizard playing a
  game unattended by how much of its code it would find: "Finds little; can
  come later as an extra." How much of a first session's time it would remove
  was never measured.

## Decision

Asked what to work on next besides adding games, the session recommended a new
game's first session, by two routes:

> 1. **Faster interpreters.** This is the route you chose in ADR 0043. I'd
>    start with the vector units' interpreter, since it takes half the time.
> 2. **Find the code before the first session.** When the wizard makes a
>    folder, it would run the game's opening by itself: boot, intros, the
>    title screen, and the demo many games play when left alone. It would then
>    compile what ran before you first start the game. Games tend to draw with
>    the same micro code throughout, so this could remove most of the vector
>    units' share. The cost is a longer first compile, which you've accepted
>    before in exchange for faster play.

The maintainer's words, on 2026-12-06:

> Let's work on these 2 items

The session researched both routes and put a plan to them, which they approved
the same day ("Approve with opus"). That is read as the plan as written; "with
opus" named the model the session should run on, and changes nothing in the
plan. The plan is in `docs/app-log.md`, "First sessions (ADR 0080)".

How the words are read:

- **One step, both routes, measured first,** within the rules that stand.
- **The interpreters:** each change alters no result of a run. Every test, every
  session at every fingerprint, the runtime's report and the captures a run
  writes stay the same. Each change is timed on first sessions in turns against
  the build without it, and kept only where it gains.
  - A list of the addresses of functions the runtime was built with, chosen by
    a block's steps, is data an interpreter walks, as `Link::fn` and
    `Block::fn` are today. No host code is made at run time (ADR 0003,
    ADR 0006).
  - No header a module shares changes, so no game's folder compiles again and
    the module version stays 9.
- **The opening** changes what the wizard does and what users see. It is
  measured with nothing built, and its numbers and design are put to the
  maintainer before it is built, and again before it goes into a folder or a
  release.

The session's choices, for the maintainer to decide otherwise:

- **The yardstick** is a first session as users play it: VU1 on PCSX2's VU
  thread, the picture drawn with Vulkan, against stock PCSX2 v2.9.198 built as
  its releases are, with its VU thread on.
  - It is also measured with VU1 on the CPU thread, as the release's check and
    every earlier number have it.
  - Beside the totals: the stretches of 300 frames that fall behind the
    console's pace.
- **The folders measured on** are made by 0.8's own wizard from the disc alone,
  every default accepted, in a copy of 0.8's download in
  `build\measure\first80`. The maintainer's own folders are not touched.
- **The interpreters' new forms are private to the runtime,** built from a
  block's steps or a plan when it first runs. The interpreters there are now
  stay, as the reference the new ones are held to, selectable by a host option.
- **The opening's measurement** tries several ways of pressing the controller,
  each on copies, with the session's own captures compiled as the upper bound:
  - no presses;
  - START and CROSS now and then from the start;
  - the same from later on, so that a demo can start first.

## The opening, put to the maintainer (2026-12-07)

Measured with nothing built (`docs/app-log.md`, "What a game's opening, run
by itself first, would save"). On their sessions, as users play them:
- **Jak and Daxter:** 35.7 s where its first session took 114.4 s, faster
  than stock PCSX2 (41.8 s).
- **Gran Turismo 3:** 18.6 s where 54.8 s, as long as stock PCSX2 takes.
- **Killzone and Agent Under Fire:** their openings stopped at a profile's name
  and at an unformatted memory card, and gained little.

The wizard would take 0.5 to 5 minutes longer per game on the development
computer. Three questions were put to them, each with a recommendation. Their
answers, on 2026-12-07, were the options they chose:

1. Should the wizard run a new game's opening by itself and compile what ran,
   before the game is first played?

   > Yes, with presses (Recommended)

2. How much longer may making a game's folder take?

   > Up to about 5 minutes (Recommended)

3. Should it do so by default?

   > On, with a Skip button (Recommended)

How they are read:

- **The wizard runs the opening.** It runs it for a game's folder it makes,
  after the first compile, and compiles what ran before the game is first
  played. It presses START and CROSS now and then, as measured, on a memory
  card that is thrown away; the user's own saves are never touched.
- **About 5 minutes at most.** That is up to 10,800 frames of the game (3
  minutes at 60 frames a second). The run stops sooner where it has met
  nothing new for a while, and a slower computer gets less far in the time.
- **On by default, with Skip.** Accepting every default gives the faster first
  session. Skip stops the run, and what it met so far is compiled.
- **Only folders the wizard makes run it.** Folders made before are not
  brought up to date unasked (ADR 0048).

The session's choices, for the maintainer to decide otherwise:

- **The memory card the opening plays on is formatted**, empty, made for the
  run and thrown away after it, so that a game that asks about an unformatted
  card (Agent Under Fire) goes on.
- **What the opening ran is kept as the record of an opening**
  (`captures\opening-<time>`), not as a session: no session list or count
  takes it for one.
- **A run that fails, or a compile after it that fails,** leaves the folder as
  made from the disc alone, and the wizard goes on.
- **The release's check makes its game with the opening,** as users get it.
  A first session compared with a release before it, which had no opening, is
  run on a folder made with `ps2n-wizard --no-opening`.

## The step's end, put to the maintainer (2026-12-07)

What was put to them (`docs/app-log.md`, "First sessions (ADR 0080)"): first
sessions with the VU thread on, against stock PCSX2 v2.9.198 with its VU thread
on: Jak and Daxter 114.3 s with 0.8, 89.0 with the faster interpreters, 35.1
with the opening too (stock 42.0); Gran Turismo 3 55.1, 50.8 and 18.5 (stock
18.3); Killzone 74.3, 55.4 and 50.2 (stock 33.0). Every first session at the
console's pace on the development computer, compiled play unchanged, every test
passing on both systems, the opening's failures leaving the folder as made from
the disc alone. Their answers, on 2026-12-07, were the options they chose:

1. ADR 0080's work: commit it and push it to GitHub?

   > Commit and push (Recommended)

2. Make release 0.9 with it, as 0.8 was made, the notes shown to them before
   anything is published, the website and the README moving with it?

   > Yes, make 0.9 (Recommended)

3. Their own PS2Native folders and game folders: the new programs?

   > With 0.9, once published (Recommended)

How they are read:

- **Committed and pushed** with the version, 0.9, as 0.8's changes were.
- **0.9 is made** as ADR 0081 says.
- **Their folders get 0.9's programs after it is published,** as with 0.8:
  their PS2Native folders made again from the release's commit, their game
  folders brought up to date, nothing compiled. The opening does not run for
  their folders: it runs for games made new.
