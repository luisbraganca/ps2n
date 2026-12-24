# ADR 0100: PS2Native brings itself up to date, at its user's word

- Date: 2026-12-23
- Status: accepted in its outline (the maintainer's "1. Yes 2. Each time it
  opens. 3. Yes.", below); how it is done is the session's choice, listed
  below for the maintainer to decide otherwise. Built and checked on both
  systems. Released with 0.15 ([ADR 0101](0101-0-15-is-released.md)).

## Context

A newer PS2Native was its user's to find: fetched from its page, unpacked
beside the one they had, and their games then brought up to date with it one
folder after another
([ADR 0048](0048-a-games-folder-of-an-earlier-version-is-brought-up-to-date-by-the-wizard.md)).
Each game then compiled again what the newer programs changed of it, before
its next start: 25 to 332 s for the maintainer's eleven folders with 0.14
([ADR 0099](0099-0-14-is-released.md)).

With 0.14 published, the maintainer asked:

> Should we add on-the-fly upgrades for both the runtime and the wizard?

The session answered that it should, with one mechanism in the wizard that
also updates the games, and nothing of it in a game's own programs. It read
"on-the-fly" as PS2Native fetching and installing a newer release itself, and
proposed:

- **A notice:** "the wizard looks for a newer release and says so on its first
  screen."
- **Install at a click:** "it downloads the release, checks it against the
  SHA-256 GitHub publishes for each file, and installs it in place. On Windows
  a running program cannot overwrite its own files, so the new ones are
  swapped in at the next start, as a game's modules already are."
- **The games:** "it then offers the games it knows and compiles each one
  there and then, so the next launch does not wait."

And why not in the game itself:

- "A game that goes online at every start is a surprise, and makes starting
  depend on the network."
- "A running game cannot take a new runtime without closing, and nothing may
  compile during play"
  ([ADR 0037](0037-p4-8-done-a-game-does-not-play-while-it-compiles.md)).

## Decision

Three questions, each with a recommendation:

1. "**Build it as described?** I recommend yes. A smaller first step is the
   notice alone, with a button that opens the download page; I estimate under
   a day."
2. "**Should the wizard look each time it opens, or only at a button?** I
   recommend each time it opens, with a setting to switch it off and a line on
   the website saying so. The request carries nothing about the user or their
   games."
3. "**Keep a game's own programs offline?** I recommend yes."

The maintainer's answer, the same day:

> 1. Yes 2. Each time it opens. 3. Yes.

How it is read:

- **The first:** built as described, in the working tree, nothing committed,
  and reported back with its checks.
- **The second:** the wizard looks each time it opens, with the setting that
  switches it off. The line on the website, and the README's, come with the
  release that has it: until then nobody can use it.
- **The third:** a game's runtime, its launcher and its recompile ask nothing
  of anyone. Only PS2Native's wizard does.

What that comes to for a user:

1. **The wizard says when a newer PS2Native is out,** in its first step, with
   a button that installs it and one that opens its page. Nothing is fetched
   until they press the first.
2. **Install** fetches this system's download, holds it to the size and the
   SHA-256 GitHub gives for it, and unpacks it beside the PS2Native there. It
   can be cancelled, and leaves nothing behind then.
3. **Restart now, or the next start,** puts it in the place of the one there:
   all of it, or, where anything of it cannot be moved, none, and PS2Native
   says why. Where the newer one's wizard does not come up, the one before is
   put back. PS2Native is never started from parts of both: where what was
   moved cannot be put back yet, a box says why, and what to do.
4. **Their games** are then offered, those in PS2Native's folder and in the
   folders they added: brought up to date, and compiled again there and then,
   one after the other.
5. **What is theirs stays as it is:** the games, their saves and settings,
   PCSX2's patches, and any file of their own in PS2Native's folder.

**What is asked of GitHub** is the list of PS2Native's releases and, at the
user's word, the file. The request holds the address asked for, the program's
name, "PS2Native", and nothing of the user, their computer or their games (it
was read as it is sent, on both systems); GitHub sees the internet address it
comes from, as for any page there. **It is as trustworthy as the
download made by hand,** no more: the same file from the same account. Signing
releases with a key kept elsewhere would be a step of its own.

## The session's choices, for the maintainer to decide otherwise

**Finding it**

- **GitHub's list of the releases,** not its "latest release": that leaves
  pre-releases out, which every version so far is. A pre-release counts as any
  other.
- **The addresses are made from the version,** none is taken from the list. A
  release whose file has no SHA-256 there, or another name, is named with its
  page and not installed.
- **A look that fails as the wizard opens says nothing.** Asked for by hand
  (the setting switched on) it says why.

**Putting it in place**

- **`version.txt`,** new at the root of PS2Native's folder, says which it is.
  0.14 and earlier have none and look for nothing: the first version with this
  is still fetched by hand.
- **By names changed,** whole folders at a time, by the launcher, before the
  wizard starts. The moves are written down, and on the disk, before the first
  is made (`update/moves.txt`), and that file goes when the newer one's window
  is there. While it is there the next start takes them back before anything
  else, whether the last was cut short among them, or the newer one never came
  up, or putting the earlier one back was itself cut short. The newer one is
  then offered again, and fetched again: what was unpacked of it may have been
  written over. (A start that cannot move all of it takes back what it moved
  itself, and the newer one waits for the next.)
- **Nothing is moved while a program of the folder runs:** another window of
  PS2Native open keeps the newer one waiting, and the wizard says so. One
  start at a time works in the folder; a second waits for it, two minutes at
  most.
- **The new wizard has a minute to show its window.** Where it ends before, the
  earlier one is put back at once. One that still runs then is left to come up;
  where it never does, the next start after it has ended puts the earlier one
  back. It looks first for each program a game is made with, so that one a
  virus scanner took something from does not stay.
- **A PS2Native its user unpacks over the folder by hand** in the meantime, of
  any version and whatever an update left there, is theirs, and stays whole.
  `version.txt` is moved last for that: it says the newer version only once all
  the rest of it is in.
- **A wizard that no launcher started,** as one kept in Windows' taskbar, which
  keeps the program whose window it is, leaves to the launcher what waits for
  it: it starts that and ends.
- **The `update` folder is PS2Native's own by a file in it that says so.** One of
  that name its user made is neither read, changed nor deleted, and Install says
  that it is in the way.
- **Six times the download's size** has to be free on the drive (0.7 GB on
  Windows, 0.9 GB on Linux): the download and what is unpacked of it are there
  at once.

**The games**

- **The games' window opens by itself, once, after such an update,** where a
  game was made earlier. ADR 0048's session had chosen that no window opens by
  itself when the wizard starts; its decision stands, that nothing is brought
  up to date unasked: they tick the games and press the button.
- **Compiled at once wherever a game is brought up to date** in that window,
  after such an update or not, by the game's own recompile without its window
  (`ps2n-remake --now`). Stop keeps what was compiled, and the game compiles
  the rest before it next starts, as before. How a game is played is counted
  again after its next session, as before (ADR 0048).
- **A folder added there is remembered,** so that a later PS2Native finds its
  games. There is no way to have one forgotten; one that is gone is not
  listed. As the wizard opens, folders on another computer are left out of
  the count (on Windows, which says which they are without asking the other).

**For the project**

- **What a release keeps from now on,** because an earlier PS2Native reads it:
  its tag, its files' names, what is at their root, `version.txt`, and the
  files of the `update` folder (docs/development.md, "PS2Native bringing itself
  up to date"). One that an earlier version could not install names its files
  otherwise.
- **Every release has it checked,** by a part of its scripts of its own
  (`update`): the release before's PS2Native, or where that cannot, the
  download said to be 0.1, brings itself up to date with the new one, a game
  with it, and that game's session is run again.
- **Corrections made along the way,** the first three of what is in released
  versions:
  - **A game's `toolchain` its user had made a link** to one that several games
    share: making the game again (since 0.1) or bringing it up to date (since
    0.2) emptied the shared one on Windows, and wrote over it on Linux. The
    game gets one of its own now, and the shared one stays as it is.
  - **On Linux, a launcher started by a program that ignores how those it
    starts end** passed that on, and took every end of the game's runtime and of
    its recompile for a good one: a game that could not be played ended without
    a word (since 0.1; tried with 0.14 as published).
  - The READMEs in the downloads said that the notice of new code shows for
    any, which it has not since 0.11 (it shows where the game falls behind the
    console's pace, ADR 0084).
  - A check of the wizard's that names no file for its settings now has one of
    its own, where it would otherwise have brought the folders its user added
    up to date (`--updates --auto`).

## Checked (2026-12-23)

The log has each case and what it found (docs/app-log.md, "PS2Native brings
itself up to date (ADR 0100)").

- **44 cases on Windows and 42 inside WSL,** on copies of a PS2Native folder,
  through the launcher and the window's own buttons: the whole way, spoiled
  downloads and failed connections, cancelled, another window or a file open,
  two starts at once, cut short after a move, a PS2Native unpacked over it by
  hand, a newer one that does not come up. After each, every file of the folder
  was the one version's or the other's by its SHA-256, and the user's as they
  were.
- **By hand on Windows,** with none of a check's options: the checkbox, Install,
  Later, and the newer one there at the next start; and, with nothing given at
  all, 0.14 found in GitHub's own list by a folder said to be 0.13.
- **With a real game,** copies of Jak and Daxter's folder: brought up to date
  and compiled in the window, its memory cards, settings and records as they
  were, and its session run again as itself.
- **From GitHub itself,** 0.14's own file: fetched in 3 to 4 s, its SHA-256 the
  one GitHub gives, and refused, having no `version.txt`.
- **The release scripts' new part,** rehearsed on both systems: this tree's
  download, said to be 0.1, brought itself up to date with itself and was the
  download to the byte, a game with it, whose session ran again as itself. Given
  a download whose wizard ends at once, it says so and fails.
- **Every test** passed on both systems: 1,802 in each development tree, 1,884
  (Windows) and 1,883 (Linux) in the trees a release is made from, none skipped.
  `unit/wizard` has 32 new ones, 5 of which release is newer and 27 of how it is
  put in place; the rules broken on purpose in 29 ways, one at a time, they
  notice each.
- **The code read three times** for what could go wrong in someone else's
  folder, by the session and then twice by another agent, given nothing of what
  had been concluded of it. Each reading found faults that every case had passed
  over; each got a test or a case that shows it, and was corrected, or is among
  the known limits below. Running every case again after the last of them found
  one more, which the correction itself had made.
- **Not checked:** a computer that really loses its power (the folder was left
  as the launcher leaves it after so many of its moves, and the unit tests stop
  at every step); another computer; Linux outside WSL 2.

## Known limits

- **One gap in the taking back:** the launcher is moved in two steps, where it
  changed at all. A computer switched off between the two leaves no
  `PS2Native.exe` (on Linux `PS2Native`) at the folder's root. The one in
  `update\old` does as well: started there, it takes everything back. On Linux
  the same is needed where a release this system cannot load was put in place
  and the computer was switched off before that was seen.
- **On a drive that keeps no journal,** as most USB sticks (exFAT), one pulled
  out in the moments of the exchange may have lost what was being moved. A
  download unpacked over the folder puts that right.
- **The same version unpacked by hand** over a newer one that is all in place
  and has not come up is taken for the one that was there, and the earlier one
  is put back. Unpacked once more, it stays. And the earlier one unpacked again
  while the newer one waits is brought up to date all the same.
- **Two windows open at once** may both offer the newer one: Install in the
  second fetches it again.
- **A newer one that hangs says nothing by itself:** its launcher ends after the
  minute, and the next start says that it still runs, or puts the earlier one
  back.
- **Switched off in the newer one's first seconds,** before its window, it is
  taken for one that did not come up: the earlier one is back at the next
  start, and the newer one has to be fetched again.
- **What was moved and is gone** (a part of the earlier one deleted by hand, or
  the folder it is in on a drive that is not there) keeps PS2Native from
  starting: the box says to delete `update` and unpack a download over the
  folder.
- **The newer one looks for its programs, not for every file.** One that lost
  another file after it was unpacked stays.
- **A published release is offered at once** to everyone whose PS2Native
  opens. One that has to be held back is made a draft again: by GitHub's
  documentation its list shows drafts only to those who may write to the
  repository, so no PS2Native finds it any more. (Not tried here on a release.)
- **On Linux, a folder the user added on a network drive that does not
  answer** can hold up the wizard's opening.
- **Every trial was between two folders of this tree,** one of them said to be
  the earlier version. Two releases that differ can first be tried when the
  release after the first with this is made, which the scripts' `update` part
  does. (Once 0.15 was published, one said to be 0.14 fetched it from GitHub
  itself and installed it, on both systems, ADR 0101: 0.15's own programs still.)

## With the release that has it

- **The website** (`docs/index.html`): the answer to "How do I update an
  existing game?", which has a new version unpacked beside the old one, and the
  line of the second question: the wizard looks for a newer version each time
  it opens, what is sent, and how to switch it off.
- **`README.md`:** the sentence on a game made with an earlier version, which
  "compiles itself again once before it next starts".
- **The release's notes:** fetched by hand once more, by everyone who has 0.14
  or earlier; the versions after it come by themselves.

## The maintainer's answer to the checks (2026-12-23)

Reported to them with what was built, the checks, what went wrong on the way
and the limits, three questions, each with a recommendation:

> 1. **Commit and push this?** I recommend yes. The website's page doesn't
>    change yet. […]
> 2. **Make 0.15 with it?** I recommend yes, and soon. Nothing that runs a game
>    changed, so I would skip the PCSX2 timings. It takes about an hour and a
>    half, and the website and README text come with it. Publishing and updating
>    your own folders wait for your word.
> 3. **Delete the trial folders after 0.15 is out?** I recommend yes: about 30 GB
>    on Windows and 32 GB in WSL. They hold copies of the Jak and Daxter folder,
>    including its BIOS. I would keep the scripts and logs.

With them, that the session's choices are listed here, and one they might want
otherwise: that the window for updating games opens by itself once after an
update. Their answer:

> 1. Yes
> 2. Yes
> 3. Yes

How it is read:

- **The first:** this work committed and pushed to `main`.
- **The second:** 0.15 made with it as far as a draft on GitHub, without timings
  against stock PCSX2; published, and given to their folders, at their word
  ([ADR 0101](0101-0-15-is-released.md)).
- **The third:** the trial's copies, `build\measure\su100` and its counterpart
  inside WSL, deleted once 0.15 is published, their scripts and logs kept.
- **The choices stay as they are listed:** none was asked to be otherwise.
