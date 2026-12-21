# ADR 0098 · Tested games and setup on the website

| | |
|---|---|
| Status | Accepted |
| Date | 2026-12-21 |
| Decided by | Maintainer |
| Builds on | [ADR 0014](0014-the-website-is-served-from-docs.md) |

## Request

The maintainer asked “What about the website, does it look good? Would you
change anything?” and added “Not just design but content as well”. After
the review they said “Do the changes.”

## Decision

Keep the brand, the code demonstration and the evidence behind the
measurements. Give a first-time visitor a direct path to the list of games,
the downloads and the setup instructions. Show what PS2Native compiles
and what the PCSX2 core still does. Keep historical tests and engineering
details available on the same page.

## Implementation choices

The session chose the following details, for the maintainer to decide
otherwise.

- Show how far each recorded test went. Of the 13 Windows games, 11 reached
  gameplay and two were tested only to the menus. The table works without
  JavaScript. The script adds search and a filter by testing stage.
- Use two Windows wizard screenshots. Illustrate the folder and pause menu
  with example names to keep game imagery, BIOS data and personal paths
  off the page.
- Show seconds and percentage of replay time saved against stock PCSX2.
  Keep the renderer and divergent runs visible. The older comparisons
  keep their own versions, dates and methodology.
- Keep existing links to the technical material, reduced motion and the
  dependency-free GitHub Pages layout. Document the screenshots and sources
  in [the site notes](../site/README.md).

## Checks

The local Pages preview was checked in Chromium at seven widths from 320
to 1440 pixels. Checks covered the walkthrough, keyboard controls, game
search and reset, download links, deep links, technical sections, motion
preference and access without JavaScript. Both 0.13 archive names and
SHA-256 values matched the local release files.
