# ADR 0086: The default branch renamed away and back, for GitHub's list of contributors

| | |
|---|---|
| Status | Accepted; done (2026-12-09) |
| Date | 2026-12-09 |
| Decided by | Maintainer |

## Context

ADR 0020 took the `Co-Authored-By: Claude …` and `Claude-Session: …` lines
out of every commit message on 2026-11-12, and `main` was force-pushed. On
2026-12-09 the repository's page on GitHub still showed two contributors, the
maintainer and Claude. The maintainer asked: "Look more than 1 month has
passed and Claude still shows on the contributors list, how do I remove it?"

What the session found, reading only:

- **The history names no one else.** None of the 115 commits on `main` has an
  author, a committer or a line naming Claude or Anthropic. Every ref on
  GitHub, `main` and the tags `v0.1` to `v0.11`, reaches only those commits,
  and there is no pull request.
- **GitHub's API agrees:** its list of contributors
  (`/repos/luisbraganca/ps2n/contributors`) names the maintainer alone, with
  115 commits. Only the list the page's sidebar loads (`contributors_list`)
  still names Claude. A force-push does not build that list again.
- **An owner cannot take a name off it.** Others have met the same stale
  entry. One reported it gone at once after renaming the default branch away
  and back, which makes GitHub build the list again
  (https://deepakness.com/raw/github-contributors-fix/); GitHub's support was
  reported to have declined such a request for a free plan.

The session put the renames to the maintainer, with what they touch here: the
repository has no workflows; the website, which GitHub Pages builds from
`main`'s `docs` folder, follows the branch; tags, releases and clones stay as
they are, the name being the same at the end.

## Decision

The maintainer's words: "Do the renames please".

How they were read:

- **On GitHub, the default branch was renamed** from `main` to `main-tmp`,
  and back to `main` once the first rename had finished, through GitHub's API
  (`POST /repos/luisbraganca/ps2n/branches/<branch>/rename`). Nothing else
  was changed.
- **Before and after,** the session read the default branch and its commit,
  the website's source and state, the refs, the releases, and the sidebar's
  list.

The session's choices, for the maintainer to decide otherwise: the name
`main-tmp`; the renames made through the API rather than the repository's
settings page.

## Done (2026-12-09)

- **The repository is as before:** `main` the default branch at `6297bb2`, not
  protected; the website built from `main`'s `docs` and showing 0.11 (GitHub
  moved its source to `main-tmp` and back with the branch); the same eleven
  tags, and the same eleven releases, each a pre-release with its two files.
  The old name `main-tmp` now leads to `main`.
- **The sidebar's list still named Claude** 20 minutes after the renames,
  read every 30 seconds from 23:57 to 00:17 UTC. Nothing else GitHub reports
  does: its API finds no commit of Claude's on `main`, its list of
  contributors names the maintainer alone, and its commit search for
  "co-authored-by" finds only `9be5956`, ADR 0020's own commit, by the words
  of its title. Building the sidebar's list again is left to GitHub.

## Afterwards (2026-12-11)

At 21:34 UTC on 2026-12-11 the sidebar's list named the maintainer alone, and
nothing else on it named Claude. When GitHub built it again, between 00:17 UTC
on 2026-12-10 and then, is not known, nor whether the renames made it do so.

Told so the same day, with news of PCSX2's issues, the maintainer was asked
whether to commit and push this record, with yes recommended. Their answer:

> 1. Yes

How it is read: this record and its entry in the index are committed and
pushed.
