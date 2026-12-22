# SPRITES: the sprite audit on every port (both games)

* **Last update:** 2026-12-18 (Claude, `session_01RLcGbHBa2kju7ynbaJLHT6`).
* **Owner's ask (2026-12-18):** start from the current build, improve it and the sequel, go through every
  port, and debug any sprite problems.
* **Scope:** the original game and the sequel ("Hoof", `sequel/slice`) on GBA, PS1, Dreamcast and PS2.
  A sprite problem is anything drawn wrong: wrong depth order, a sprite cut off where it should show, rows
  or columns shifted or missing, a wrong frame or facing, a palette slip, a pop between frames, a billboard
  that jumps in size, text that overlaps text.

## Files this stream may change

Each port's own renderer and sprite code, after measuring the bug on that port:

| Port | Paths |
|---|---|
| GBA | `gba/src/**` (sprite rows, billboards, OBJ), `gba/harness/scripts/**` |
| PS1 | `ps1/src/**`, `sequel/ports/ps1/**`, `ps1/harness/**` |
| Dreamcast | `dc/src/**`, `dc/harness/**` |
| PS2 | `ps2/src/**`, `ps2/tests/**` |
| Shared | `core/src/` sprite and billboard code only when the bug is in the core; `sequel/slice/**` for Hoof |

Codex: if you are working in one of these files, a line under "Notes" below helps. Every fix keeps the
port's frame time, memory budget and pixel-parity tests, or says exactly which frames changed and why.

## Notes

* Dreamcast (2026-12-19): the Hoof captures market-front, lab-work-front and shelter-after are not a
  depth or clip bug. Every sprite pixel of the walker is on screen in the native frame of the same
  tick, and the Dreamcast frame equals the native one scaled by 341/256 (nearest). The "chopped" look
  is the core's 16x24 chibi (big head, short body; the side views show no fox ears) plus the 4/3
  scale, which makes source pixels 2 or 3 screen pixels wide. `HOOF_EVERY=1` on `hoof_dc_test`
  compares every frame of the route with native: 3,482 frames, 0 differ.
* Dreamcast host runner fix (`dc/tests/gfx2d/tee.c`): the disc has no dialogue band, but the host
  runner used the native one, so a dialogue box's drop shadow over the 3D view darkened twice on the
  host. Flycast against host on story_ch1 mayor_choice went from 4,153 to 75 pixels apart.
* Original game on Flycast against the native runner (all families scripts, tick-exact): 2D scenes
  match except known design differences (DC label, concert rows one pixel left by design, the
  DARK shadow copy under the concert singer). Open, not sprite bugs: mg_dodge play_late/results and
  studio_play count-in diverge in gameplay (input or state), home_visit and home_mart start from a
  different house. Open, unresolved without a console: along wall edges Flycast and the host model
  disagree on a 1-4 pixel band where a billboard meets a building edge (story_ch2 ch2_after_gate cat,
  side_sample_a s117 pet's last row under its blob shadow).
* Dreamcast on Flycast (2026-12-19, after 7add6019): `make -C dc`, `make -C dc hoof`, `hoof-flycast` (96
  captures) and `ow-test` pass; no tick over 33.3 ms except fp_island's known loading tick. With the
  host runner fix, story_ch1's worst Flycast-vs-host shot is 99.975 % (was 98.675 %). The two edge
  bands above stay inside the documented PVR-vs-rasteriser edge tolerance; which side a console
  matches is owed on hardware.
* Dreamcast Hoof now uses a whole 2x picture (480x320 at 80,80) in a matte instead of the 341/256
  scale (owner, 2026-12-19): no more 2-or-3-pixel-wide source pixels. Host: 3,482 frames, every
  pixel an exact 2x2 block; Flycast: 101 captures, all exact 2x2 with a uniform matte.
* PS1 (2026-12-19): 3D billboards (`r3d.c`) and house sprites (`room.c`) used inclusive
  POLY_FT4 UVs and lost their right outline column and bottom row. Fixed with exclusive UVs
  (the image cache already pads a transparent column and row). Body continuity and `home.txt` pass.
* PS1 Hoof: no drawing glitch found. Its 240x160 frame sits 1:1 in a 320x240 screen. Proposal:
  a 640x480 interlaced mode with one GPU POLY_FT4 at exact 2x (480x320, 80 px border). That is
  aspect-correct with no field flicker and costs no CPU, but it needs a single interlaced buffer
  drawn just after vblank, plus new harness reference frames.
* 2026-12-19 (Claude, PS2 GS field): `sequel/slice/park_view.c` gained read-only accessors at the end of
  the file (`park_scene.h`: pond sections and avenue lamps). No drawing code changed. On PS2 builds made
  with `PS2_FIELD=gs` park_view.c is linked with its entry points renamed `*_soft`; the GS
  renderer in `ps2/src/hoof3d/` draws the field and reads the same scene.
* 2026-12-19 (Claude, Hoof checks): the PS2 GS field is opt-in again (`PS2_FIELD=gs`, files end `_gs`),
  like the Dreamcast PVR and PS1 GPU fields. On Play! it ran the game at about half speed: the disc
  walk reached x=300 instead of 380 and the market walk fell short, so the district test failed. The
  shipped `hoof_ps2.iso` uses the indexed field. CI builds both discs and prints the GS disc's walk speed.
* 2026-12-20 (Claude, Hoof checks): the GS field builds one packet per game tick (the odd field resends
  it), skips plane tests for objects wholly inside the view and has no divides per corner. The disc walk
  went from 51% to 64% of full speed on Play!. Skipping a late odd field reached 100%, but the picture
  after the disc test's walk came out nearly flat, so that was taken out. It stays opt-in.
  Next: build the packet once per game tick (the odd field rebuilds it while moving) and measure again.
* 2026-12-19 (field 3D overhaul, Claude): Hoof's chase camera now eases after the walker
  (`hoof_park_view` in `sequel/slice/park_view.c`). It lands exactly on the target, so still
  views redraw identically, and jumps over 96 units snap. Sight-line culling (lamps, trees,
  hedges, buildings, `park_ps2.inc` waterwheel) now uses the walker position `walker_x/walker_y`
  instead of camera minus the arm. `ps2/tests/hoof_field_test.c` lets the camera settle for
  eight frames per step in its lamp sight-line check. No scene data changed.
* 2026-12-20 (Claude, PS2 GS town): the original game's Story town on PS2 is drawn by the GS
  (`ps2/src/town3d/`). It reuses `ps2/src/hoof3d/h3_gif.h` (packet builder) and the host
  `ps2/tests/h3_soft_gs.c` unchanged; neither file was edited. `game2d.c` and `game_main.c` gained
  `PS2_TOWN_GS` blocks (Z buffer on, keyed HUD CLUT, the town packet chained before the HUD);
  `PS2_TOWN=soft` keeps the EE town. Billboards keep their flags; the story's tree, lamp, bench and
  fountain props are recognised by their sprite images and drawn as models. Contact shadows use
  `ow_contact_radius` as before. When the shared field3d layer lands, the town should move to it.
* 2026-12-20 (Claude, PS2 town default): `PS2_TOWN=gs` is now the default PS2 game disc. A CI-only
  disc (`PS2_TOWN_BENCH=1`) opens a story town and walks a square; in Play! both towns hold 30 ticks a
  second (GS town: update+draw 12 to 16 ms, about one late refresh per 4 s; indexed town 8 to 10 ms).
  `PS2_TOWN=soft` builds the indexed town as `doomogachi_ps2_game_softtown.iso`.
* 2026-12-20 (Claude, PS1 3D field): `sequel/ports/ps1/field3d/` draws Hoof's park as a GTE/GPU 3D scene
  (opt-in `-DHOOF_PS1_FIELD=gte3d`; `soft` stays the default and `gpu` is the other session's native list).
  It links park_view.c with its entry points renamed `*_soft` (as the PS2 GS field does) and reads the same
  scene accessors. No shared file changed. When the backend-neutral field layer lands, the world builder
  (`p3_world.c`) is the part to move onto it. Measured 27.1 fps walking the avenue (24-30 across the views); not yet 30 while walking.
* 2026-12-19 (Claude, shared 3D field): the PS2 GS field's world is now a backend-neutral layer,
  `sequel/slice/field3d/` (`f3.h` is the API). `f3_field.c` (was `ps2/src/hoof3d/h3_field.c`) builds
  the world and each frame sends culled, clipped, projected triangles to a backend through
  `f3b_state`/`f3b_vert`; `f3_tex.c` (was `h3_tex.c`) makes the textures and hands them to
  `f3b_upload`; `f3_hook.c` (was `h3_hook.c`) is the park_view hook. The GIF packing is
  `ps2/src/hoof3d/h3_gif.c`. A frame can also be sent in passes (`f3_field_prepare`, then
  `f3_field_emit(F3_PASS_OPAQUE | ...)`) for the PVR's separate lists. PS2 output unchanged: the 12
  `make -C ps2 test-hoof` previews hash identically before and after. PS2 renderer edits now go in
  `sequel/slice/field3d/f3_field.c`; GS-only register work goes in `h3_gif.c`.
* 2026-12-20 (Claude, Dreamcast PVR field): one PVR field, on field3d. `dc/hoof/f3_pvr.c` replaces
  `dc/hoof/pvr_field.c` (both were opt-in; its in-place mesh sort stays as `F3_SORT_IN_PLACE`). New field3d
  build options a backend may set (all off for the PS2, whose previews still hash identically):
  `F3_GUARD`, `F3_LITE_VERTS`, `F3_OUTER_TILE`, `F3_LOD` (+`F3_LOD_GROUND/KERB/TREE_FAR`), `F3_CULL_BACK`,
  `F3_SORT_IN_PLACE`. New backend call `f3b_tri` (whole triangles); `f3_field_objects()`. Shared
  speedups that keep the PS2 output: objects whose box is inside every clip plane skip the plane tests,
  a quick accept for clearly-inside triangles, hidden objects skipped by run. KOS gotcha:
  `pvr_poly_cxt_t.depth.write` is stored as the header's depth-write DISABLE bit (`PVR_DEPTHWRITE_ENABLE`
  is 0), so `dc/src/pvr3d.c`'s `cx.depth.write = mode == DC3D_OPAQUE` is inverted (its polygons are in
  a presorted translucent list, so it may not show; left as is). `dc/src/gfx2d.c` gained
  `dc2d_field_layout` and `dc2d_under` (DcFrame.under); `dc/src/main.c` draws Hoof's in-between field only
  when a frame fits in one field. dcrun pins Flycast's fog option on.
* 2026-12-20 (Claude, second merge): the other session's newer field work (pond bounds, decals that
  follow the ground, cloud table `f3_sky.h` (PS2 name `h3_sky.h`), off-screen face reject, tighter culls,
  textures) is in field3d; PS2 GS previews hash identically to that branch. Its Dreamcast ideas are field3d
  options under `F3_LOD` (flat cells as one quad, faceted far trees, near trees to 430); its mesh-run PVR
  renderer is gone (one PVR field: `dc/hoof/f3_pvr.c`). Flycast, PVR disc: twelve-view tour 7.5-18.1 ms
  mean, worst 20.6 ms of SH4 work a frame; walking holds 301 ticks in 600 frames, worst tick 19.7 ms.
  `DC_HOOF_FIELD=pvr` stays opt-in until seen on a console (it passes the 30 Hz gate with room).
  Later on Dec 20 it became the default Hoof disc: it also plays the full household route on Flycast.
  `DC_HOOF_FIELD=soft` builds the indexed field.
* 2026-12-20 (Claude, Hoof 3D pass): the PS2 GS field is the default `hoof_ps2.iso` (`PS2_FIELD=soft`
  builds `hoof_ps2_soft.iso`). It skips back faces of closed solids and terrain (`-DF3_CULL_BACK=1`, as on
  the Dreamcast: about a fifth fewer triangles, under 100 pixels differ per view at silhouette ties), and
  `game_main.c` gives up the odd field when a tick's frame ran past it. On Play! the disc walk reaches
  x=380 (100%) and the full disc test passes on the GS disc; CI runs it on both discs. Emulator only.
* 2026-12-21 (Claude, Hoof open town): shared renderer files touched: `sequel/slice/park_view.c` (a
  sliding town window: TILE/HEIGHT/NEXT macros with a local origin, `follow_window`, `town_view.inc`),
  `park_shadow.inc` (128 cast patches, town tiles), `field3d/f3_field.c` (town-size tile array, outer
  ground and woodland around the town grid, `f3_town.inc`, `stand()` for decks, a camera-inside cull for
  O_MARKET, STATIC_TRIS 36,000 PS2 / 24,880 DC, OBJECTS 2,400 / 1,680), `field3d/f3_tex.c` (sign atlas
  128x128: park words keep their texels), `sequel/ports/ps1/field3d/p3_hook.c` (soft field outside the
  park). See docs/sequel/OPEN_WORLD.md.
* 2026-12-21 (Claude, Hoof terrain 7.1): shared files touched: `sequel/slice/park_view.c` (a `hill[][]`
  window table, `hill_blocks`/`hill_face` in the terrain pass, hedge runs split by height, town hedgerow
  trees every other cell, the window refills on a terrain generation change), `town_view.inc` (props
  lifted onto the ground by lowering `camera_z` around them), `field3d/f3_town.inc` (`hilly`, the
  Dreamcast `town_block`, props/trees at `ground()`, hedges split, slots reset on a new landform, a debug
  print under `F3_SLOT_DEBUG`), `field3d/f3_field.c` (PS2 slot caps 10,000 triangles / 320 objects;
  Dreamcast 240 objects). The 7.2 stream may change looks freely; heights must stay `hoof_slice_ground`.
* 2026-12-22 (Claude, Hoof terrain 7.1): `gba/src/main.c` `video_flip` calls `hoof_game_idle(lines_to_flip)`
  in the Hoof build only (where the first game calls `gba_pslice_idle`): it builds a new landform's rows
  while more than 48 scanlines remain before the flip. `park_view.c`: a new landform refills the window
  in stages (none for the park window). Survey Wood (2,1) is built in `town.inc` (a gate in the East
  Fields south hedge and at the east end of Ferry Lane's street; the SURVEY HUT kit).
