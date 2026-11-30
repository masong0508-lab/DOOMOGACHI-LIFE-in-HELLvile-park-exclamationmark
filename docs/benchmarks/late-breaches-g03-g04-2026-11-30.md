# Late Hell Breaches: G03/G04 continuation (2026-11-30)

Base: `7122083d53be4061ede2cacbce0730165e6fe640`. The prior temporary screenshots and uncommitted experimental edits were not available in this session. These are reconstructed source changes, not the original uncommitted patch.

The user's reference sheet accepts G01/G02 Bone Cathedral and G05/G06 Bone Capital; it rejects G03 Hellvile Underbelly (Pipe Works over lava canal) and G04 Boneyard Buffet (Gravy Train Gary on stage). The two Bone maps and their renderer-specific rules are deliberately unchanged.

- G03: both two-cell-wide dry crossings retain their positions and become stepped ramps with a metal crown; the secret island, beam, lava cells, events, enemies and exit remain unchanged.
- G04: the same performers are on a raised wooden deck surrounded by a carpet apron, with a higher wood ceiling and more legible light separation. The spotlights, boss/exit event, thing order, doors and all other rooms are unchanged. The named boss HUD now reads Gravy Train Gary.
- GBA Balanced only: in Pipe Works and the bandstand approach, full-screen rendering may not fall below 80x54. Do not apply the Bone-specific lighting/distance/roof code here. The 30 Hz target remains, but actual FPS must be measured; the readability floor may cost cadence compared with 60x40.
- Added two native regression tests for standing seams, island/exit preservation, and stage headroom.

Validation at publication: independently compared source and generated cell arrays, all affected cell dimensions, dry traversable seams, stage ceiling clearance, and unchanged generated entity/script tails. Full map compiler regeneration, native tests, real ROM rendering/FPS and same-angle visual acceptance must be checked in CI or an mGBA workspace. The old camera coordinates were not recovered; do not present a recreated camera as an exact match. Preserve the four approved views and compare against the marked reference. No sequel files or unrelated ports' renderer files were altered.
