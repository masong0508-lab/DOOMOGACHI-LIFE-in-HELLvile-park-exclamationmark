# Hoof's PS1 GPU field

The PS1 disc of Hoof draws the park and the whole town with the GTE and the
GPU (`-DHOOF_PS1_FIELD=gte3d`, the default since December 24, 2026).
`-DHOOF_PS1_FIELD=soft` builds the software field instead
(`sequel/slice/park_view.c`, a 240x160 CPU frame). In the gte3d build
park_view.c is compiled with its entry points renamed `*_soft` (its shared
tables and helpers are still used), `p3_hook.c` records each field view for
`p3_build`, and the software field's drawing code is no longer linked.
Menus, the notebook and the overview still use the CPU frame.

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

## The town (Dec 23)

`p3_town.inc`. Built at boot after the park: the town's far ground (every
district as 4x3-cell blocks, one quad each, moved and relit in place on a new
landform) and the distant town (each kit building as a plain block in its
walls' and roof's paint). Two district slots follow the park's tables; each
holds one district's near ground on the save's hills (4x3-cell blocks with a
one-quad LOD past 300), rounded corners, water, decks, hedges (runs within one
four-unit step), trees, the kit (gables along `hoof_kit_ridge_x`, towers
capped, windows, doors and shopfronts in an object shown nearer than 330) and
props. The nearest districts to the walker take the slots; a slot is rebuilt a
step a frame (a block row of ground, a third of the greenery, two buildings)
and stays hidden until done, its district showing the far ground and the
blocks. Every district is built once at boot so its skins and CLUTs exist. The
crowd game.c picks is drawn as billboards: eight beside the household (two
poses to a texture slot inside the 64x64 window), ten residents in all.

Tables, after the park: `PARK_V/P/O` (park, outer lawn, far ground, distant
blocks), `P3_TOWN_SLOTS` x `P3_SLOT_V/P/O`, then a frame's pieces. A vertex is
x, y, z and an index into `p3_col` (baked day and dusk colour pairs; the
park's 14,651 vertices share 676). A slot that fills sets `p3_town_full`, the
colour table `p3_col_full`; `make -C sequel/ports/ps1/field3d test` builds
every district on four landforms and a view in each, and fails on either,
on a park table that fills, on an object over the transform buffer, or on a
view over the per-frame budget.

The cull gathers this frame's objects (`p3_vis`) from the place groups in
view (256-unit squares over the whole town, member lists built at boot), the
loose static objects, the slots' filled entries and the frame's pieces;
`p3_build` walks that list.

RAM of the gte3d EXE (left below the stack top 0x801ffff0; floor 65,520 B,
plan gate 73,728 B):

| Build | Left | Note |
| --- | --- | --- |
| ddbc4929 (park only) | 180,124 B | the town drawn by the software field |
| c63f53a8 | 60,452 B | did not link (the crowd, the town data) |
| before this work (9dc47af8) | 55,432 B | did not link |
| 8-byte vertices | 85,240 B | park only |
| whole town, 3 slots | 48,908 B | did not fit; two slots |
| whole town, 2 slots, no software field | 105,256 B | |
| + crowd billboards, LOD objects, cull lists, corners, distant blocks; prims 56 KB, transform buffer 512 | 91,772 B | Dec 23 |
| + light, hours, weather, the new polygon loop | 76,556 B | now (Dec 24) |

Frame rates (PCSX-Redux, new game seed, drawn fps per leg; old = ddbc4929's
gte3d disc, whose town legs were the software field):

| Leg | old | now |
| --- | --- | --- |
| park: home / avenue / to the footbridge | 20.8 / 19.6 / 25.2 | 20.4 / 17.4 / 18.5 |
| Market Row (the avenue to the high street) | 20.3 | 18.0 |
| high street / farm lane / fields | 30.0 / 30.0 / 30.0 | 21.3 / 23.1 / 26.3 |
| wood approach / wood path / wood street | 29.5 / 30.0 / 30.0 | 26.7 / 26.9 / 26.5 |
| Ferry Lane / the Mere / Mere bridge | 30.0 / 30.0 / 30.0 | 26.9 / 23.7 / 24.5 |
| Mere gate / riverside / riverside east / mill road | (river row not built) | 23.3 / 25.5 / 25.6 / 26.5 |
| mill bridge / bank path / south bank / far bank | | 26.0 / 28.6 / 30.0 / 30.0 |
| lane north / mid / south / Ferry Lane crossing | | 22.4 / 23.3 / 29.2 / 29.5 |

The town in 3D is slower than the software field it replaces (18-30 fps
against 30); the profile on the high street standing still: draw_object
20%, BIOS interrupt and wait code about 20%, the cull 7%, transform 5%, the
sky 5%, the HUD text 4%.

## Speed round (Dec 24)

The "about 20% in BIOS code" was not the GPU and not the vsync wait: the
debug SDK printed `transfer data length / 2 (1800) is not a multiple of 16`
through the BIOS TTY every frame, for the HUD's 240x15 top bar. The bar now
goes up as 16 rows. After that, each change measured on the same legs in
PCSX-Redux (drawn fps; the first column is the Dec 23 table above):

| Leg | Dec 23 | TTY fix | now |
| --- | --- | --- | --- |
| park: home / avenue / to the footbridge | 20.4 / 17.4 / 18.5 | 29.4 / 23.7 / 25.5 | 30.0 / 29.5 / 29.9 |
| Market Row / high street / farm lane / fields | 18.0 / 21.3 / 23.1 / 26.3 | 24.8 / 28.4 / 28.3 / 30.0 | 29.7 / 29.9 / 29.9 / 29.8 |
| wood approach / path / street | 26.7 / 26.9 / 26.5 | 30.0 / 29.3 / 29.3 | 30.0 / 29.9 / 30.0 |
| Ferry Lane / the Mere / Mere bridge | 26.9 / 23.7 / 24.5 | 29.6 / 28.6 / 30.0 | 30.0 / 29.9 / 30.0 |
| Mere gate / riverside / east / mill road | 23.3 / 25.5 / 25.6 / 26.5 | 29.6 / 30.0 / 28.8 / 30.0 | 29.9 / 30.0 / 30.0 / 30.0 |
| mill bridge / bank path / south bank / far bank | 26.0 / 28.6 / 30.0 / 30.0 | 29.3 / 28.9 / 30.0 / 30.0 | 30.0 / 30.0 / 30.0 / 30.0 |
| lane: to it / north / mid / south / crossing | 18.3 / 22.4 / 23.3 / 29.2 / 29.5 | 25.3 / 30.0 / 27.7 / 30.0 / 30.0 | 29.7 / 29.9 / 30.0 / 30.0 / 30.0 |

What helped, in order: the TTY fix; park cells' one-quad LOD from 200
units and no pond search away from the ponds; slots built in small steps
(one block, row, building or eight props a frame), waiting after a slow
frame, and whole on the field's first frame; sky fans and hill ranges
without divisions, setts to 260 units; a frame that barely moved re-tests
only what was shown; the gte3d build's HUD recorded and skipped when
unchanged (`main.c`, under `HOOF_PS1_GPU_FIELD`); slots wanted from 1,600
units. What did not: colours fetched per vertex in transform, NCLIP for the
facing and one-test rejects in draw_object (slower in PCSX-Redux), the
park's far blocks as single quads (no uniform blocks in view), trees'
near model to 260.

Left: the park's avenue (29.5) and the walk into Market Row (29.7) still
lose a frame in thirty now and then. Their CPU, standing in the avenue:
draw_object 41%, transform 14%, the cull 8%, the vsync wait 14% (a
frame of the GPU's own time is not modelled by PCSX-Redux). The frames
that miss are the ones where a slot builds a step or the crowd uploads a
new pose; a hand-written draw_object (GTE batches, the scratchpad) is the
next lever.

Look changes: far things fog to the near hills' colour (155,174,168 by
day; was the sky's 196,214,230), the town's signs, park cells 200-300 units
away and lane setts 260-360 away are one quad less detailed.

## Light, hours and weather (Dec 24)

- **Baked light.** Vertices take a warm sun, a cool sky and light bounced off
  the ground. Buildings darken the ground at their feet (`town_ground_ao`) and
  each casts one long shadow away from the sun (`town_shadow`). None of it
  costs a frame anything.
- **Hours.** `p3_daylight` blends each colour pair between its day and dusk
  colour by the town clock (48 pairs a frame), with a key table for the sky,
  the fog and the sun or moon's place. At night the lamps throw pools of light
  and the windows and shopfronts are lit: glass has its own dusk palette.
- **Weather.** Rain draws streaks and dulls the sky; mist pulls the fog in.
- **Textures.** All repainted at 64x64: grass blades, flagstones, setts,
  bricks, lapped boards, roof tiles, sashes, layered leaves. Far things lose
  contrast as well as colour, so they no longer shimmer.
- **Ground under a low lens** is cut at the near plane on the CPU
  (`clip_poly`); the low view had a bare strip along its bottom.
- **Fixed on the way:** the park's window glass and signs were wound backwards
  and never drew; the opening view built both districts twice (a hitch).

The polygon loop was rewritten to pay for it (`draw_textured`: facing first,
registers for the packet pointer, a second copy without the near and size
tests for objects wholly beyond 200 units). A crowd pose keeps its VRAM slot
until it is the least used. Drawn fps now, the legs of the table above:

| Leg | now |
| --- | --- |
| park: home / avenue / to the footbridge | 30.0 / 29.9 / 30.0 |
| Market Row / high street / farm lane / fields | 29.9 / 29.9 / 29.7 / 29.8 |
| wood approach / path / street | 30.0 / 29.9 / 30.0 |
| Ferry Lane / the Mere / Mere bridge | 30.0 / 29.9 / 30.0 |
| Mere gate / riverside / east / mill road | 29.8 / 30.0 / 30.0 / 30.0 |
| mill bridge / bank path / south bank / far bank | 30.0 / 30.0 / 30.0 / 30.0 |
| lane: to it / north / mid / south / crossing | 29.9 / 30.0 / 29.9 / 30.0 / 30.0 |

Standing in the avenue the CPU now idles 40% of the frame (9% before the new
loop). PCSX-Redux does not time the GPU, so a real console is still to be
tried. `-DHOOF_PS1_FIELD=soft` is the fallback.

## VRAM

| Area | Use |
| --- | --- |
| (0,0) and (0,240), 320x240 | display and draw pages |
| (0,480), 256x1 | game palette CLUT (residents) |
| (320+64k, 0 or 256) | one 64x64 texture per texture page (16 textures, 2 resident slots, 4 crowd slots of two poses, 2 sign textures) |
| (320,64), 240x51 | HUD bars staged for the sprites |
| (320..831, 320..), one row per skin | 32 fogged CLUTs per skin |

## Capture tour

`-DHOOF_PS1_TOUR=ON` builds a test disc that holds each named view (home,
avenue, bandstand, market, lab, basin, pond, dusk, slalom, fireflies,
starfall) for 150 frames, with the HUD of `ps2/tests/hoof3d_preview.c`. Drive
it with `ps1/harness/run.py` and a script of `wait 30`, `dshot NAME`,
`fps NAME`, `wait 90`, `fpsend NAME`, `wait 30` per view. Build it with both
field settings to compare the old and new fields.
