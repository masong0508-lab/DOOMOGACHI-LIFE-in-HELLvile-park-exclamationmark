# GBA full-scene follow-up, December 8

The owner asked to continue improving BOREagotchi TIME! and Universe's Hoof after
the sprite-visibility repair in PR #19. This pass starts from main `f1cb940d`.
The scope is the remaining GBA performance gaps, preserving complete rendering.
It does not include the separate BORE2 project or show/pilot work.

Ownership during this pass:

- `park_profile`: investigates `gba/src/overworld.c`, `gba/src/ow*` and related
  GBA 2D helpers. No shared-core change without coordination.
- `cathedral_profile`: investigates `gba/src/r3d*` and focused 3D regression
  coverage. No change to level content or draw distance.
- `gba_runtime_recovery`: restores toolchains and preserves the baseline.
- Root: integration, Makefile/workflow changes if needed, shared-core review,
  final validation, documentation and publication to main.

The [working plan](../../../superpowers/plans/2026-12-08-gba-full-scene-performance.md)
records the validation requirements. No source edits are justified by an older
profile alone; use fresh measurements from this baseline.

## Reviewed implementation

Colour-class reuse, fused raised-top runs, the generic canonical-art mirror
bank, the exact top-tile lighting helper and the small floor/ceiling multiply
repair are integrated. The tile-helper experiment was isolated under
`invaded_tile_lighting`; `final_render_review` independently reviewed the
combined source. Two concrete test gaps were fixed: same-ROM terrain checks
now use committed baseline pages, and mirrored sprite byte guards watch the
actual mirrored payload with a narrowly scoped metadata exception.

Both frozen cartridges pass their memory gates. The complete GBA suite,
1,956 native tests, ASan/UBSan, generated-source checks and focused ARM
oracles pass. The final original ROM matches 1,008 2D and 610 3D replay
frames. Hoof passes fifty controller/save processes and forty ordinary
movement windows, all with a two-refresh cadence and matching screenshots.

Only GBA production files changed. [Full measurements and remaining gaps](../../../benchmarks/gba-full-scene-2026-12-08.md)
include night-park running at 29.0 FPS, invaded-night cold turns at 29.3 FPS,
and cathedral at 21.6/22.3 FPS. The main publication and CI receipts are
recorded by the PR/release manifest; this note does not certify every screen
at 30 FPS or physical-console play.
