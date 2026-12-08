# PS1 island residency: 2026-12-08

The full original game's PS1 disc now has **75,232 bytes below the stack
top**, 1,504 bytes above the unchanged 73,728-byte plan gate in a local
before/after link. This recovers 3,136 bytes of resident RAM by loading
the island's land drawing callback with its existing scene overlay.

## Failure and cause

[PR 21's initial PS1 build](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48116210493/job/147654194798)
at `b481127c1553e574197c1048ca2736d024d8d083` linked the complete game but
failed the stack gate: 72,096 bytes remained, a deficit of 1,632 bytes.
The previous `main` build had 76,768 bytes. The new household features grew
resident code/data; the overlay reservation stayed at 135,168 bytes.

The local baseline at `55dd19c10c77f145cea1521472b87a4c358081fa`, which
also includes the shared-home fixes, reproduced the 72,096-byte margin.
Its file tree is `713fd691f01ae9a7c809b0e7c638122c1ca872b7`, also published
as commit `17a010eb49ea3a5b2e1c7266b4ae6b2194b08846`.
The new `doomo_art_tintblend` table is absent from both local linked maps;
it does not consume PS1 resident RAM.

## Change

`ps1/tools/ovl_plan.py` already classifies `draw_land_body` as a reviewed
`LOCAL_CALLBACKS` entry. Its only address-taking caller passes it to
same-file `lr_run`, which calls it synchronously and stores only recorded
rectangles, never the callback pointer. None of the moved helpers loads
another scene or performs CD access.

Removing only that callback from `HELD_CALLBACKS` allows the planner to
place it and its private dependencies in the island group. The existing
`HOLD = ("island",)` remains, as do the other held callbacks, table
strings, shared helpers and 20,480 bytes of island scratch. The compiled
renderer object was reused without recompilation; drawing logic, detail,
buffers and update cadence are unchanged.

| Measurement | Before | After | Difference |
|---|---:|---:|---:|
| Resident code | 822,084 | 818,956 | -3,128 |
| Resident constant data | 465,816 | 465,816 | 0 |
| Ordinary BSS | 482,044 | 482,044 | 0 |
| Borrowed BSS | 49,680 | 49,680 | 0 |
| Reserved overlay slot | 135,168 | 135,168 | 0 |
| Island code/data | 62,624 | 65,752 | +3,128 |
| Bytes below stack top | 72,096 | 75,232 | +3,136 |

The extra eight bytes of headroom come from alignment. The moved code is
`draw_land_body` (1,264 bytes), `draw_river_run` (1,152), `vm_flush` (220),
`vm_span` (256) and the checker helper `CK` (236). The enlarged island
group plus scratch still fits well inside the existing overlay slot.
It adds bytes to the island's CD payload; load time has not yet been
measured for this change.

## Validation and limits

The local compiler is Debian MIPS GCC 12.2.0 with binutils 2.40, CMake
3.31.6 and pinned PSn00bSDK
`5d9aa2d3dfc7d6e51c2eb942ab4cdbae5571a40a`. CI uses Ubuntu MIPS GCC
12.4.0, so its fresh linked result remains the publication gate even
though the local baseline matches the initial CI headroom exactly.

The complete disc build passes the existing stack check, R3000 ISA
check and full-disc packaging check with integrated Talk and the required
boot intro. Locally the original intro was recovered unchanged from the
published `main` disc's mixed-sector payload. CI continues to encode the
intro through its existing pinned encoder.

All 37 PS1 build-tool tests pass, including a new case that releases one
reviewed callback while retaining the same group's other held callbacks,
unreviewed callback, strings and shared helper. YAML/shell checks confirm
that the CI edit only adds the existing `core/tests/scripts/fp_island.txt`
journey and an artifact upload; existing gates and timeouts are unchanged.
That script compiles through the PS1 harness without warnings to 167
commands, 523 logic ticks and 12 screenshots.

**This report covers local links and planner checks.** Source-specific
console runtime results are recorded separately in [PR 21's checks](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/pull/21/checks).
The island journey must confirm terrain, menus, movement and return paths
before the revision is called runtime-verified. Its output is uploaded as
`ps1-island-journey`. No FPS or loading-time improvement is claimed from
this memory-placement change.

The corresponding numeric record is
[`ps1-island-residency-2026-12-08.json`](ps1-island-residency-2026-12-08.json).
