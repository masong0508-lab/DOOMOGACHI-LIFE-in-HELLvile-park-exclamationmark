# Hoof's PS1 GPU field

The PS1 build of Hoof draws the park with the GTE and the GPU. The old
software field (`sequel/slice/park_view.c`, a 240x160 CPU frame) stays as the
fallback: build with `-DHOOF_PS1_FIELD=soft` to get it back. With the GPU
field (`-DHOOF_PS1_FIELD=gpu`, the default) park_view.c is compiled with its
entry points renamed `*_soft`, and `p3_hook.c` records each field view for
`p3_build`. Menus, the notebook and the overview still use the CPU frame.

The scene follows the PS2 GS field (`ps2/src/hoof3d/h3_field.c`): the same
chase camera, places, buildings, trees, ponds, lamps and park games, at PS1
polygon counts.

## Files

- `p3_world.c` builds the world once at boot, in integer maths (the R3000 has
  no FPU). Vertices carry baked day and dusk light. It also builds the
  per-frame pieces (residents, the pennant, park-game targets) and hides
  objects outside the view or between the lens and the walker.
- `p3_gpu.c` owns VRAM, the GTE camera and the ordering table.
- `p3_hook.c` swaps the GPU field in for `hoof_park_view`.

## How it draws

- Screen: 320x240. The HUD bars of the 240x160 frame are copied to VRAM and
  drawn 1:1 as sprites over full-width ink; the field fills the band between
  them (y 23 to 196).
- Camera: the PS2 lens (arm 196, height 102, 64 right of the walker,
  focal 156). It never rotates, so one GTE matrix serves every object;
  instances only change the translation, and the mill wheel adds a turn.
- No z-buffer. The OT has one band per layer, drawn in this order: sky,
  under-water (pond floor and mirrored trees), water (50% blend), ground,
  flat details (kerbs, basin), shadows (subtractive), lamp pools (additive),
  objects, glows (additive). Ground is its own layer under everything that
  stands on it, since the park only dips. Inside a layer, polygons sort by
  their mean screen z. Faces are cut to at most 96 units, so the sort and the
  affine texture warp stay small. Decals on a face (glass, signs) sort a
  little nearer.
- Textures: 64x64 4-bit textures made from the game palette, one at the
  origin of each texture page, so a single 64x64 texture window wraps them
  all. A skin is a texture with a palette paint baked into its CLUTs. Each
  skin has 32 CLUTs: 16 fog steps towards the day fog colour and 16 towards
  the dusk one. Fog is one CLUT choice per polygon. Plain paints use a solid
  texture. Residents are 8-bit Scale2x copies of the 16x24 pose with the game
  palette as their CLUT.
- Level of detail: cells use a 2x2 grid near, one quad from 300, and 4x4-cell
  blocks from 480. Trees are instances of 12 models: near, far, a cut-out
  card beyond 620, and pond reflections. Buildings have far models from 330.
  Lamps have a far model from 300, and kerbs stop at 360.

## Hiding objects on a turned lens (Dec 22)

The orbit lens tests each object's box against four view rows (behind,
beyond the fog, right, left), then its level of detail and what stands
between the lens and the walker. `p3_world.c` groups the static world in
128-unit squares with a box round each group; a group off the view hides
all its members without their own tests (a smaller box can only be
hidden more, so the result is the same). Each object then runs the rules
cheapest first and stops at the first that hides, and the lens-to-walker
check skips its divisions when the segment's own box misses. On a host
bench over 5,040 views the hidden flags are identical; products fell 53%.
The opt-in disc's low view went from 19-21 to 22.5-25 fps in PCSX-Redux.

## VRAM

| Area | Use |
| --- | --- |
| (0,0) and (0,240), 320x240 | display and draw pages |
| (0,480), 256x1 | game palette CLUT (residents) |
| (320+64k, 0 or 256) | one 64x64 texture per texture page (16 textures, 2 resident slots) |
| (320,64), 240x51 | HUD bars staged for the sprites |
| (320..831, 320..), one row per skin | 32 fogged CLUTs per skin |

## Capture tour

`-DHOOF_PS1_TOUR=ON` builds a test disc that holds each named view (home,
avenue, bandstand, market, lab, basin, pond, dusk, slalom, fireflies,
starfall) for 150 frames, with the HUD of `ps2/tests/hoof3d_preview.c`. Drive
it with `ps1/harness/run.py` and a script of `wait 30`, `dshot NAME`,
`fps NAME`, `wait 90`, `fpsend NAME`, `wait 30` per view. Build it with both
field settings to compare the old and new fields.
