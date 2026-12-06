# ADR 0078: Speed: PCSX2's own work on the CPU thread, with patches to PCSX2, measured first

- Date: 2026-12-05
- Status: accepted (the maintainer's words, and their approval of the step's
  plan, below). Put to them on 2026-12-05: two changes to PCSX2's code carried
  (`patches/pcsx2` 0003 and 0004), committed and pushed, and released as 0.8,
  at their word (their answers, at the end).

## Context

- **Where things stood.** 0.7 and `a8b2479`, against stock PCSX2 v2.9.198
  built as its releases are, its VU thread on, ten rounds in turns: Jak and
  Daxter 0.95 of its time, Gran Turismo 3 1.01, Agent Under Fire 0.78,
  Killzone 0.94; Jak and Daxter 0.98 under WSL 2. The speed work had stopped
  "for now" (ADR 0077).
- **The CPU thread sets the pace on both sides.** Its processor time in 0.7's
  timing, stock against compiled: 33.0 and 31.4 s, 16.8 and 17.0, 23.6 and
  17.7, 31.9 and 30.2. Each run lasts about as long as it is busy.
- **About half of it is PCSX2's own code, the same on both sides** (ADR 0075's
  profiles): the event test (1.2 to 3.0 s a session), the sound mixer (2.3 to
  3.4 s), VIF1 and the hand-off to the VU thread (0.8 to 6.1 s), films (up to
  2.1 s), copies (0.7 to 2.1 s), waits for the other threads (up to 2.6 s).
  The game's compiled code is a quarter to a third of it: what compiling the
  games replaced is less than half the thread, which is why it has bought only
  a few percent.

## Decision

The maintainer's words, on 2026-12-05:

> We need to improve gameplay speed, since the games are compiled it's
> supposed to run faster than PCSX2. See how can we improve. If needed, create
> patches to improve PCSX2 logic.

The session researched where the time goes and put a plan to them, which they
approved: "the plan" below is that one
(`docs/app-log.md`, "PCSX2's own work on the CPU thread (ADR 0078)").

How the words are read:

- **The measure is ADR 0075's:** compiled play as users get it, against stock
  PCSX2 v2.9.198 built as its releases are, its VU thread on, ten rounds in
  turns on the maintainer's four timed sessions. Stock PCSX2 stays as released
  in every comparison (`-Pcsx2Patches off`).
- **"Create patches to improve PCSX2 logic"** is leave to change PCSX2's code
  for speed in ADR 0050's way: one patch to a change, applied to copies at build
  time, the submodule never edited. Each patch:
  - changes no result of a run: every test, every session's fingerprints at
    every sync point, the sound's and the pictures' fingerprints, the same as
    without it;
  - is timed in turns against the build without it and kept only where it
    gains, beyond twice its standard error in a game, no game slower;
  - is put to the maintainer with its numbers before it goes into
    `patches/pcsx2`, a folder or a release ("Each is decided by the maintainer
    before it is here", `patches/pcsx2/README.md`).

  None that would alter a result of a run is planned: that would need their
  word on it too (ADR 0050).
- **It reopens ADR 0077's "for now".**

The plan, in its order: tools first (a trial-patch folder, the profile naming
who waits and who copies, a gate that holds two builds to each other at every
sync point); measurement before any change (the noise floor, the waits named,
line profiles, the profile-of-play gap of patched files); then the candidates,
the hand-off to the VU and GS threads and the event test first, the sound mixer
where its line profile supports it, the IPU last; thread pinning and
PS2Native's own small costs as tracks of their own.

The session's choices, for the maintainer to decide otherwise:

- **Trial changes are applied from a folder of their own**
  (`PS2N_PCSX2_TRIAL_PATCHES`, `build.ps1 -Pcsx2Trial`, `build.sh
  --pcsx2-trial`), after the kept ones and exactly as they would be, named
  `trial:<name>` among the changes. Never in the tree stock PCSX2 is timed on;
  `kit.ps1` and `kit.sh` refuse a tree that has them; the profile scripts give
  their count tree the folder explicitly, "none" by default, so that a
  release's profile is never counted with a trial's changes.
- **The profile names what called the system's functions** on Windows, as it
  already did on Linux: for a sample outside the host's own image, the top of
  the stack is copied while the thread is held, and the first address in the
  host's code after a call names the caller.
- **Each candidate is screened alone, built as stock PCSX2 is (link-time
  optimization, no profile of play), against a base built from the same
  sources at the same time; then those kept are timed together in one pair
  built as a release's runtime is, each side with a profile of play made from
  its own sources.** The plan had a pair with profiles for each candidate:
  about two hours of the computer each, where the screen gives each change its
  number in a fraction of that. Whether the profile of play takes back what a
  change gave shows in the combined pair; a candidate is put to the maintainer
  with both numbers.
- **What changes only the VU thread's ring is held to its sessions by the
  screen's runs.** VU1 on the CPU thread never uses the ring, so the gate's
  runs that way cannot see such a change: the runs with the VU thread on can,
  and the screen checks each of its ten runs a game against the session's
  fingerprints. Changes that act on every run go through the whole gate.
- **The mixer's candidates were measured by the mixer's own time** (a patch
  that adds up the time stamp counter around `spu2Mix`, never kept) before any
  went to a screen: a change of a percent of the mixer is a tenth of a percent
  of a run, under what a screen tells apart.

## What was found (2026-12-05)

The details, with every number, are in `docs/app-log.md`, "PCSX2's own work on
the CPU thread (ADR 0078)".

- **Kept: two changes.** The hand-off to the VU and GS threads without cache
  lines both threads write (`MTVU.cpp`, `MTGS.cpp`), and the films' colour
  conversion two rows at a time in AVX2 (`IPU/yuv2rgb.cpp`). Neither changes a
  result of a run: the gate held them to the tree without them in every
  fingerprint, sound and pictures included, and at every sync point; every test
  passed with them on both systems. Timed as a release's runtime is built,
  each side with its own profile of play, ten rounds in turns, both together
  against the base: Jak and Daxter −5.2%, Gran Turismo 3 −2.8%, Agent Under
  Fire −2.4%, Killzone −1.4%. Against stock PCSX2 v2.9.198 built as its
  releases are, its VU thread on: 0.91, 0.99, 0.76 and 0.93 of its time, where
  the base gave 0.7's 0.96, 1.02, 0.78 and 0.94.
- **Measured and not kept:** the event test's arithmetic in integers (exact;
  under 1%, and its second pair of builds did not repeat it); the mixer's
  reverb indexes without a division and its IRQ tests read once a mix (exact;
  0.3 to 2.9% of the mixer, a tenth to four tenths of a percent of a run), and
  its voices prefetched (slower); the VU thread's ring used to 1 MB or 256 KB
  (runs crashed); the VU thread kicked once for the data before an execute (no
  gain), its ring asked for ahead of the writer (slower); and, of PS2Native's
  own, the IOP provider's last block remembered (no gain).
- **PCSX2's own thread pinning** (`EmuCore/EnableThreadPinning`), timed on
  both sides after the answers below: every game takes longer pinned, stock
  PCSX2 2.8 to 5.5%, the compiled games 2.5 to 7.6%. PS2Native keeps PCSX2's
  default, off; it is not put to the maintainer as a setting.
- **A defect of PCSX2's:** the VU thread's ring cannot tell a full ring from an
  empty one when the VU thread's published read position is the start of the
  ring the EE thread has just wrapped to, which a smaller ring showed as runs
  crashing. At PCSX2's 16 MB it would need the VU thread held up while 16 MB
  went in. For the maintainer to report if they wish (ADR 0010); nothing
  PS2Native carries makes it likelier. They reported it themselves on
  2026-12-06 (PCSX2's issue 15292). On PCSX2's own code with the ring at
  256 KB, every run of Jak and Daxter and Killzone with the VU thread on
  crashed within seconds, after the EE thread had wrapped while the VU
  thread's read position was 0 (`docs/app-log.md`, "The ring's defect on
  PCSX2's own code, and reported (2026-12-06)").
- **The profile of play:** a patched file is compiled from a copy whose path is
  the tree's own, so its local functions not put inline lose their counts in
  any tree but the one counted; the pair built as a release is shows that this
  costs nothing that shows for these two changes, and nothing in how a release
  is built had to change.

## The maintainer's answers

Put to them on 2026-12-05:

1. Carry changes 3 and 4 in `patches/pcsx2` (the hand-off; the films' colour
   conversion)? Recommended: yes; otherwise they stay trials in the build tree.
2. Commit and push this step: the two patches, the trial-patch folder and its
   scripts, the profile's callers, ADR 0078 and the logs? Recommended: yes; the
   website describes 0.7 and stays as it is.
3. Give their PS2Native folders on both systems and their eight game folders
   the new programs, after the commit? Recommended: yes.
4. Make a release, 0.8, with them? Recommended: yes: all four timed games now
   take less time than under stock PCSX2, Gran Turismo 3 for the first time.

Their answers:

> 1. Yes
> 2. Yes
> 3. Yes
> 4. Yes, we need to update README and website

How they were read:

- **"1. Yes":** the two patches in `patches/pcsx2` as numbers 3 and 4, their
  headers saying what they change, why, and what they do not change, with the
  table of `patches/pcsx2/README.md`.
- **"2. Yes":** committed and pushed with the records, the date asked first;
  version 0.8 in the same commit, since a release is made from a tree committed
  and pushed with its version (docs/development.md, "A release", step 1).
- **"3. Yes":** their folders get these programs from the release: after it is
  published, their PS2Native folders are made again from its commit and their
  game folders brought up to date (step 9), once, rather than now and again
  from 0.8.
- **"4. Yes, we need to update README and website":** 0.8 made as
  docs/development.md has it, its notes read by the maintainer first and
  published at their word; then the website and the README moved to 0.8, in a
  commit of their own with the records.
