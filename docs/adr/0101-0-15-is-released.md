# ADR 0101: 0.15 is released

- Date: 2026-12-23
- Status: accepted (the maintainer's answers, below); published on 2026-12-24.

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

## Made and tried (2026-12-23 to 24)

Both downloads were made from `ed65680`, the tree differing from it in no
file, by the parts `build` to `earlier` of docs/development.md ("A release"),
both systems at once on the hidden desktop
(`build\measure\release-15-a.ps1`, `release-15-linux.ps1`), in 36 minutes:

- **The WSL clone** was given back to its commit first: 39 changes, 9 of them
  files not in git, that ADR 0100's test batches had carried there
  (`build\measure\wsl-clone-clean-15.sh`).
- **The runtime is 0.14's.** Each download's `ps2n-host` was held to 0.14's:
  every function's instructions, the addresses in them taken out, sorted and
  compared (`build\measure\su100\same-functions.sh`,
  `same-functions-linux.sh`). On Windows 15,317 functions with 3,634,972
  instructions, on Linux 29,432 pieces of code with 3,793,540, and none that is
  in only one of the two. So 0.14's timings are of the code 0.15 has.
- **The tests,** none skipped, none disabled: 1,884 passed on Windows and 1,883
  on Linux in the trees the downloads are made from; 1,802 of 1,802 in Linux's
  development tree; the tools' unit tests, 4 on each system. (Windows'
  development tree had passed its 1,802 the same evening, with the same sources
  but for the version, ADR 0100.)
- **Each download, unpacked,** read a disc with its runtime and made Jak and
  Daxter from its disc image with its wizard, the opening played and compiled
  (327 s on Windows, 315 s inside WSL 2), and the maintainer's session ran
  whole from that folder as the session at every one of its 167 fingerprints.
- **Each brought a PS2Native up to date with itself,** the scripts' new part:
  the download said to be 0.1, since 0.14 cannot update itself, was the
  download to the byte after 26 s on Windows and 18 s inside WSL 2, what is
  its user's as it was. The game 0.14's check made was given 0.15's programs in
  it with nothing to compile, and ran as the session: 900 frames at 18 of 18
  fingerprints on Windows, 600 at 12 of 12 inside WSL 2.
- **A folder 0.14's download made,** brought up to date by 0.15's wizard
  without a window: nothing to compile either, and the session at 18 of 18 and
  12 of 12.

| File | Bytes | SHA-256 |
|---|---:|---|
| `PS2Native-0.15-windows-x64.zip` | 117,265,052 | `11d234239aee53964be0d1a6f20cd35fa2d02808497e8e8926fc2c18ff456e80` |
| `PS2Native-0.15-linux-x64.tar.xz` | 147,082,852 | `59adc04416881497d51ee2cea04491707fe7f9cb30cda7aa24fca7f732c6498c` |

## Found while it was made

- **Three sentences of the notes said more than the code does,** and were
  corrected before the draft was made: the list of games opens by itself after
  an update only where there are games made with an earlier version; of a
  `toolchain` that is a link, the link alone is taken away and the game gets a
  copy of its own; and the look itself fetches something, the list of releases.
- **Both runs were said to have failed** by what had started them, though every
  part had passed and both scripts ended with 0: the session had sent the output
  of `hidden.ps1` into the file `hidden.ps1` keeps its own log in, so its last
  line could not be written.

## Published, and fetched by a PS2Native itself (2026-12-24)

- **The notes,** `build\release\notes-0.15.md`, were on the draft for the
  maintainer to read (`release.ps1 -Parts draft`, 00:31 UTC, the tree differing
  from `ed65680` in no file). Read back from GitHub, its files had the SHA-256
  above and its text was the file's. The list every PS2Native reads did not have
  it while it was a draft.
- **Put to the maintainer** with the draft, four questions, each with a
  recommendation:

  > 1. **Publish 0.15 as the draft has it?** I recommend yes. Right after, I
  >    would test what only a published release allows: PS2Native fetching 0.15
  >    from GitHub itself. If that failed, I'd turn the release back into a draft
  >    and tell you.
  > 2. **Give your folders 0.15?** That is your two PS2Native folders and your
  >    eleven game folders. I recommend yes; I expect no game to need compiling.
  > 3. **Delete 0.14's release files once your folders have 0.15?** That frees
  >    2.08 GB on Windows and 3.43 GB in WSL. I recommend yes, keeping the logs.
  > 4. **Commit and push the records, with the website and README moved to
  >    0.15?** I recommend yes. The website's picture of the wizard's first page
  >    would also become 0.15's. […]

  Their answer:

  > 1. Yes
  > 2. Yes
  > 3. Yes, keep the logs
  > 4. Yes

- **Published** at 00:35:47 UTC by the session (`gh release edit v0.15
  --draft=false`), a pre-release, the tag `v0.15` on `ed65680`, its notes as the
  maintainer had them on the draft.
- **Fetched from GitHub by a PS2Native itself,** which no check could do before
  (`build\measure\published-15.ps1`, `published-15.sh`). Both files, fetched
  without signing in, were the ones made here. Then, on each system, the
  download in a folder of its own, said to be 0.14, found 0.15 in GitHub's own
  list with no address given, fetched it from there, put it in place at its next
  start and was the download to the byte, what is its user's as it was: 11 s on
  Windows, 15 s inside WSL 2. Asked again, it said that it is the newest.

## Their folders, 0.14's files and the trial's copies (2026-12-24)

Done as their answers asked, right after (00:38 to 00:42 UTC), no game running,
the tree differing from `ed65680` in no file until the folders had it:

- **Their PS2Native folders** made again from `ed65680` on both systems
  (`build\measure\release-15-theirs.ps1`), each holding its download's files and
  no other, games and PCSX2's patches aside: 498 on Windows and 603 inside WSL,
  the same bytes (and modes, on Linux).
- **Their eleven game folders** given its programs and checked
  (`update-games.ps1 -Parts saves,update,remake,check,again`, 94 s): nothing to
  compile in any of them. The start of a session of each of the ten that have
  one, run again with the new programs, was the session at 18 of 18
  fingerprints; Resident Evil – Code: Veronica X has no session. Every memory
  card is as it was, and every session is there. What waited for their next
  session at 0.14's update still does: Gran Turismo 3, Jak 3, Jak II, Primal,
  Ratchet & Clank 2 and SSX Tricky count once more after it, and each folder
  links its IOP module in its order.
- **0.14's release files** deleted on both systems but for their logs, after a
  look at what they held: no memory card and no session; inside WSL eight links
  to the maintainer's BIOS dumps, removed as links first, the dumps as they were
  after. 2,081,398,160 bytes on Windows and 3,432,004,137 inside WSL.
- **The copies ADR 0100 was tried on** deleted, as the third answer of
  2026-12-23 said: in `build\measure\su100` and its counterpart inside WSL the
  PS2Native folders and the copies of Jak and Daxter's folder with their BIOS,
  and in `build\release\rehearsal` the folders and downloads the rehearsals of
  the scripts' `update` part had made. 33,038,767,369 bytes on Windows and
  34,977,260,063 inside WSL. Its scripts, lists and logs are kept. The
  maintainer's 74 memory cards in `build\kit\games` were the same bytes after as
  before (`build\measure\delete-15.ps1`, `delete-15-files.ps1`,
  `delete-15-linux.sh`, `delete-15-files-linux.sh`).

## The session's choices after the publication, for the maintainer to decide otherwise

- **The website's and the README's speed figures stay 0.14's,** and say so:
  0.15 changed nothing that runs a game, and was not timed again.
- **The website's picture of the wizard's first page** is the published 0.15's,
  as wide as 0.13's was and a line taller for its checkbox.
