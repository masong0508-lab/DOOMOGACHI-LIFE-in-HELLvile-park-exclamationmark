# BOREagotchi TIME! in HELLVILE PARK... (repo guide for Claude)

A C99 game core (`core/`) with three console ports: GBA (`gba/`), PS1 (`ps1/`, PSn00bSDK),
Dreamcast (`dc/`, KallistiOS). The pet is "Boreagotchi". Code identifiers keep the old
`doomo`/`DOOMO` names; do not rename them.

## What to work on
Start with `docs/design/HELD_OFF_ROADMAP.md` (the order, status, rules) and
`docs/design/held/STEP_CARDS.md` (small self-contained tasks, one per session).
Owner decisions: `docs/design/held/OWNER_DECISIONS.md` (latest entry wins).
Since 2026-11-12 several sessions build different streams at the same time on this one branch:
read `docs/design/held/PARALLEL_WAVES.md` (streams, who owns which files, shared memory budgets,
how to land and how to resolve rebase conflicts); progress is in `docs/design/held/status/`.

## Pilot reanimation and game performance handoff (December 2, 2026)

Claude, please continue reanimating the pilot. Codex's current game pass covers
GBA combat rendering and enemy simulation, Breach collectibles, Hoof’s signed
field ledger, the playable Household Studio and choir, and Dreamcast/PS2 field
camera pacing. The pilot shots, animation,
show audio, and generated episode assets are yours for this pass. If either
task needs the same game renderer, audio backend, or build file, leave the path
and the intended change in the shared stream notes before editing it. Fetch
`origin/main` before publishing and preserve the other session’s commits.
The pilot stream's notes (the game files it reads, what is in flight): `docs/design/held/status/PILOT.md`.

For the story pass, Nana's pie-sticker tin now turns up at the bakery and
again in the game quest “Number Nine.” In Hoof, either resident can file
the Parks order to preserve the survey site. The owner's TV direction
puts the gradual demon return in Season 4, gives the Hoof a consequential
role by that finale, and opens the fifth and final season during the new
invasion. The [United Park treatment](docs/sequel/TV_CONTINUITY.md)
records the proposed scenes. Check the current pilot story pass and the
series overview when carrying a character or prop between them.

## Hard rules (never relax)
- PG-21 adult comedy register. No sexual content or genital nudity. Anything suggestive
  is adults-only; minors are never in suggestive content.
- Gore only on adults and demons; cute filter around kids; never show harm to a child.
- No real-world hate. Self-harm only with care, never a mechanic or a joke.
- Never weaken `mature_adult_ok` or the kid-cast list. Talk: adults-only romance both
  ways, refusal/deflection with minors, no teen-teen romance; a hug toward a child stays a
  plain hug the child may decline.
- Every screen targets a steady 30 fps on GBA, PS1, Dreamcast. Combat has its own stream (COMBAT,
  `docs/design/held/status/COMBAT.md`): it is held to the same target after speed audit 4.
- PS1: the EXE built with the boot FMV must end >= 72 KB below the stack top
  (`docs/PS1.md`, "RAM fix 2026-11-08"). GBA EWRAM/IWRAM are nearly full: check
  `make -C gba sizes` after any GBA-side change.
- Never force-push. Commit small, test before each commit.

## Commands (run from the repo root)
- Core tests (fast, always): `make -C core -j8 test` — must end "N passed, 0 failed".
- Generated files unchanged: `make -C core check-gen`.
- Talk data: `make -C core talk talk-check`; conversation census: `make -C core talk-census`.
- GBA: `make -C gba -j8` then `make -C gba test` (creator: `make -C gba test-creator`).
- Dreamcast: `make -C dc -j8` (needs `/opt/toolchains/dc`), 2D tests `make -C dc/tests/gfx2d test`.
- PS1: see `docs/PS1.md` (CMake build, harness `ps1/harness/run.py`).
Fresh machine (a new cloud container): `sh tools/dev_setup.sh` installs every toolchain and emulator
(GBA, PS1 SDK + PCSX-Redux, Dreamcast KallistiOS + Flycast; about an hour, stages can be run one by one).
If a toolchain is missing on your machine, run only the core tests and say so in the commit.

## Style
Plain C99, no allocations in hot paths, fixed-size tables. Match the surrounding code.
Docs are plain English, short sentences. Every change updates `ROADMAP.md` when it
finishes a step.
