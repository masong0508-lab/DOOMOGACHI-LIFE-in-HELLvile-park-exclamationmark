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

## Flicker and overflow guards (2026-12-22, Claude)

Owner: "no sprite flicker, lag or glitching can happen again", both games, every port.

### Where flicker and drops can come from (inventory)

| Source | Port | Before | Now |
|---|---|---|---|
| Overworld billboard list (`OW_BB_MAX` 120) full | all | a full list dropped scenery by arrival order: a resident crossing the far prefetch box could push out a prop next to the player | never fills in any replayed town (peak 46); if it does, the scenery farthest from the camera goes first, actors never; counted in `ow_bb_overflows` |
| Depth sort ties | all | native, GBA, DC: stable sorts with submission order as the tie-break; PS1 ordering table: same-bucket order is submission order | unchanged (deterministic); guarded by the replay tests |
| GBA OBJ budget (OAM, OBJ VRAM, per-line cycles) | GBA | a billboard without an OBJ is drawn into the canvas (no drop) | unchanged; the GBA flicker replay checks the picture |
| UI prompt at the edge of reach | all | running past a sign flashed "A Read" for 1-2 frames | shows after 3 steady ticks (8 while moving) |
| Goal arrow at the picture's edge | all | appeared for 1-2 frames when the goal touched the edge | a 10 px band (on the hidden side, so it is drawn no more often than before) and each state holds 8 ticks |
| Region banner on a border | all | re-rose on every crossing (jumped down and back) | words change in place |
| PS1 display list (`PRIM_BYTES` 53 KB, shared with VRAM uploads) | PS1 | **silently full on a town's first frame** (sky, image cache and textures uploaded at once): primitives dropped | uploads leave `GFX_DRAW_RESERVE` 20 KB for drawing; a full list prints `gfx: display list full` and `run.py` fails on it |
| PS2 GS packets | PS2 | town: an overflow drew no town that frame (black); Hoof field: a cut packet could be chained | the last whole frame is shown again; counted and printed |
| DC 2D primitives / 3D polygons | DC | counted in the mailbox, only printed | `DCRUN_NO_DROPS=1` fails the run (`make -C dc ow-test` sets it) |
| Fixed tables already guarded by earlier work | PS1 3D object table, DC district objects, field3d `STATIC_TRIS`/`OBJECTS` | see notes above (2026-12-21) | unchanged |
| Bob animations (`ui_wave`, floor rounding) | all | a marker with amplitude 6 touches its top for exactly one frame (`5 5 5 6 5 5 5`) | left as is (changing it moves every bob in every golden); the detector reports it as a "small jitter", not a blink |

### Guards and where they run

* `tools/flicker_check.py`: reads a frame sequence (raw RGB24 or a folder of PNG/PPM), drops repeated
  refreshes, follows the camera's scroll, and reports a **blink** (a block steady for 4 frames, different for
  1 or 2, then exactly the old picture again), a **toggle** (a block alternating every frame for 6 frames)
  and a **small jitter** (the odd frame is the steady picture moved 1-2 px). Blinks and toggles fail.
  `--dump DIR` writes before/during/after pictures. Seeded cases: `tools/tests/test_flicker_check.py`.
* `tools/flicker_suite.py native|gba|gba-hoof`: replays plaza day and night, the invaded map, the chapter 4
  park and the credits parade (Hoof: the avenue), once standing in the crowd (gated) and once walking and
  running (reported: a screen-fixed panel sliding over a scrolling world can read as a blink).
  `make -C core flicker` (part of `make -C core test`, CI core job) and `make -C gba test-flicker` (part of
  `make -C gba test`, CI GBA job; the native runner and the GBA harness gained `--record-rgb` /
  `record off|on`).
* `core/tests/test_draw_guards.c`: the same towns replayed through `doomo_frame`; every drawn frame keeps
  16 billboards free, no resident or prop well inside the picture leaves the list for 1-2 frames, a prop in
  a still view is drawn on every frame; the full-list policy and the blink finder have their own cases.
* PS1: `ps1/harness/scripts/crowd_guard.txt` (the same towns, fps and gap windows); `run.py` fails any run
  whose TTY says `gfx: display list full`.
* DC: `DCRUN_NO_DROPS=1` (ow-test). PS2: overflow messages on the console; host GS previews already fail on
  a bad packet.

### Hoof street crowd: caps to rely on

`sequel/slice/crowd_pick.h` (header only, tested by `sequel/slice/test_crowd_pick.c` in `make test`): hand it
the street residents near the camera each frame; it returns at most `HOOF_CROWD_CAP` (GBA 6, PS1 10, DC 16,
PS2 and native 16) nearest first, keeps last frame's choice unless another is `HOOF_CROWD_STAY` (24) units
nearer, breaks ties by id, and returns them back to front by y then id. Up to `HOOF_CROWD_MAX` (64)
candidates a call; the rest and the ones left out count in `dropped`. The population can simulate more
residents than the cap; only drawing is capped. The park view's own figure list (`park_view.c`, porch, cart,
targets, walker) is already a stable insertion sort.

### Measured (2026-12-22)

* Flicker replays, standing: native 0 blinks / 0 toggles in all 5 scenes; GBA 0 / 0 in all 5 (before the
  fixes: GBA credits 1, walking: plaza 10-31 blinks from the prompt, banner and arrow; now 0-3, all banner
  slides). PS1 crowd_guard: before, 4 dropped primitives on the plaza's first frame; after, none.
* Billboard list peak: plaza 38, invaded 46, park 35 of 120.
* Frame rate, GBA (mGBA, `sprite_movement.txt`, 18 windows, the same ROM built before (71f6155b) and after):
  idle windows equal (plaza 29.8/29.8, invaded 28.5/28.3, park 29.8/29.8); moving windows within +-0.4 fps
  (plaza night running 27.8 -> 28.4, park night running 22.1 -> 21.8); average work the same to 0.2 ms. A
  first version that kept the goal arrow up longer cost up to 2.7 fps while running (the arrow is drawn pixel
  by pixel); the band was moved to the hidden side. PS1 (PCSX-Redux, crowd_guard): 29.75-30.0 fps in every
  window, worst gap 66.7 ms. Dreamcast (Flycast, ow-test with `DCRUN_NO_DROPS=1`): 0 dropped primitives
  or polygons in every run, no tick over 33.3 ms except fp_island's known loading tick (124 ms).
* Memory: GBA EWRAM +24 B (.bss 262,760 -> 262,784: focus, overflow count, prompt and arrow state), ROM +464 B; PS1 +8 B (76,976 B below the stack top,
  plan gate 73,728); PS2/DC: none.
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
* 2026-12-22 (Claude, Hoof livelier town, docs/sequel/OPEN_WORLD.md section 8): shared files touched:
  `sequel/slice/town.h` (life clock, weather, walkers, `hoof_crowd` list; `HOOF_CROWD_DRAWN`, not
  crowd_pick.h's `HOOF_CROWD_MAX`), new `town_life.inc` (in slice.c) and `crowd.inc` (in game.c; uses
  `crowd_pick.h`), `park_view.c` / `town_view.inc` (crowd figures, sky, weather, cards, verges, smoke, boats),
  `field3d/f3_field.c` / `f3_town.inc` / `f3_tex.c` / `f3.h` (F3T_CROWD atlas, town life, kit in six build
  steps), `dc/hoof/f3_pvr.c` (the atlas double-buffered), `gba/Makefile` (Hoof links `body_poses_blob`),
  `sequel/ports/ps1/CMakeLists.txt` (roster and gene tables), `ps2/tests/hoof.mk` and the preview tools,
  `tools/flicker_suite.py` (two Hoof crowd scenes), `ps2/src/town3d/t3_ps2.c` (a sequence-point fix). GBA:
  the crowd claims the core's scene scratch (tag HCRW, 3.6 KB) while the field runs.
* 2026-12-22 (Claude, Hoof terrain phase 4): shared files touched: `park_view.c` (GBA: hill faces by
  distance `HILL_LIT/MID/FAR`, town windows draw to 660 units via `town_draw_z()` with skyline cards past
  it, window shifts staged two rows a frame and only after a light frame, corner heights from
  `hoof_slice_corner_ground`, hedgerow trees every fourth cell), `town_view.inc` (`town_row` walks a cursor
  over the sorted items), `field3d/f3_town.inc` and `f3_field.c` (`hilly` means sloped; plateau runs;
  `hedge_at` for hedge runs within one step), `town.inc` (the river row, `hoof_town_prepare`,
  `hoof_town_corner_relief`), `game.c` (where each port builds a new landform).
* 2026-12-23 (Claude, Hoof 7.2 leftovers, OPEN_WORLD.md section 9): `town.inc` (Survey Wood's path bends:
  local rows 3-8, columns 10-11), `town.h` / `town_life.inc` (`hoof_town_corners`, 68 walkers, three-word
  masks), `town_view.inc` (corner fillets, off on the GBA), `field3d/f3_field.c` (`town_far3d`,
  `town_corners3d`, a corner and verge table built once, `f3_fog_range`), `field3d/f3_town.inc`
  (`town_district_shown`), `dc/hoof/f3_pvr.c` (fog table rebuilt on a weather change).
* 2026-12-24 (Claude, Hoof PS1 3D default): shared files touched: `sequel/slice/game.c` (`new_terrain`: the PS1
  3D build makes the landform whole at the start), `sequel/ports/ps1/CMakeLists.txt` (`HOOF_PS1_FIELD` defaults
  to `gte3d`; `soft` is the fallback), `.github/workflows/ci.yml` (the `build-gte3d` disc is now `build-soft`; the
  GPU disc's pictures are compared with the software journey). The PS2 and Dreamcast textures are unchanged.
* 2026-12-25 (Claude, Hoof PS2 and Dreamcast light and textures): shared files touched: `sequel/slice/field3d/`
  (`f3_tex.c` every texture and the evening windows, `f3_field.c` `light()`, `daylight()`, the sky and the lamp
  glow, `f3_town.inc` whole-sash windows), `ps2/src/hoof3d/h3_gif.c` (mip levels), `ps2/src/hoof3d/h3_ps2.c`
  (1 MiB of texture memory), `dc/hoof/f3_pvr.c` (128x128 mipmaps, two window copies), `dc/hoof/tour.*` (six more
  views), `ps2/tests/` (hours, weather, mip levels in the host GS).
* 2026-12-25 (Claude, Hoof desks in every district, OPEN_WORLD.md section 10): shared files touched: `sequel/slice/`
  `town.h` / `town.inc` (`HOOF_DESK_CHAPEL` to `HOOF_DESK_BOATS`), `slice.c` / `slice.h` (`hoof_desk_action`,
  `hoof_slice_help`), `home_day.h` (`HOOF_HOME_TOWN`), `game.c` (`desk_texts`, A opens desks in the 3D view),
  `sequel/ports/ps1/CMakeLists.txt` (studio, save and household code built `-Os`). No save change.
* 2026-12-25 (Claude, Hoof GBA walking speed, OPEN_WORLD.md section 11): shared files touched: `sequel/slice/park_view.c`
  (`fill_band` in ARM assembly, `terrain` in the IWRAM UI overlay with its rare parts in ROM, `ground_piece`, ground
  cells by the lens's width; GBA only except the split of `terrain`), `sequel/slice/park_shadow.inc` (shadow patches
  grouped by roof, every port). GBA IWRAM overlay slot 12,216 bytes: the main stack is 176 bytes over its limit.
* 2026-12-25 (Claude, first game's GBA park speed, GBA.md "Park speed"): shared files touched: `core/src/overworld.c`
  (`ow_near_props`, `player_near`), `overworld_npc.c` / `overworld_int.h` (`ow_prop_gen`: bump it if props ever move or
  reload), `overworld_fx.c` (goal pill and clock text kept), `ui_raster.c` (`ShadowMemo`, off on the PS1); GBA:
  `overworld.c`, `ow_tiles.c`, `pslice.c`, `sprite_shades.c`, `viewhold.c`. New code that writes to the Mode 4 page gaps
  (0x06009600, 0x06013600) must call `view_hold_drop()` first. GBA EWRAM: 972 bytes free. PS1: about 1.2 KB over the gate.
* 2026-12-25 (Claude, GBA.md "Park hitches"): shared files: `combat_scene.c`, `story.c` (call `combat_scene_encounter`
  BEFORE `scene_push(&SCENE_COMBAT)`: it now arms the next entry), `actor.c` (`actor_bulk` round a level's setup only),
  `combat.c`, `map.c`, `family.c` (`life_kids_count`), `story_side.c`, `concert_gfx.c`, `concert_scene.c`,
  `plat_ext.h` (`plat_rows_down`, weak default 0), GBA `keep.c`.
* 2026-12-26 (Claude, GBA.md "The page handed to the VBlank interrupt"): shared files: `game.c` and `plat_ext.h`
  (`plat_draw_begin`, GBA only), `combat.c` (`combat_bb_collect`, GBA only), `actor.c` (`actors_tick` walks a pointer);
  GBA: `main.c`, `postfx.c`, `loadfade.c`, `hold.c`, `r3d.c`, `r3d_bounds.h`, `pslice.c`. New GBA code that writes to a
  page outside `scene_draw`, or takes `gba_vbl_hook`, must call `gba_flip_settle()` first. GBA EWRAM: 936 bytes free.
* 2026-12-26 (Claude, GBA.md "The page under a speech box"): shared files: `scene.c` (`under_*`: a page opts in by name),
  `ui_dialog.c` (`ui_dialog_band_more`: change it with `dlg_draw`), `plat_ext.h` (`PlatBand` has six more fields, clear
  them), `fp_common.c`, `overworld.c`, `dream.c`; GBA `hold.c`. GBA EWRAM: 864 bytes free. PS1: 75,680 bytes left.
* 2026-12-26 (Claude, GBA.md "The concerts at 30"): shared files: `concert_gfx.c`, `concert_scene.c`, `concert_int.h`,
  `portrait.c` / `portrait.h` (`figure_image_sing`), `ui.c` / `ui.h` (`ui_title_still`), `plat_ext.h` (`plat_word_rows`,
  `plat_mask_rows`, `plat_row_copies`, `plat_frame_age`; weak defaults return 0); GBA `blit2.c`, new `blit2_rows.s`,
  `main.c`. The UI overlay group is full (11,236 bytes; growing it takes from the main stack, 48 bytes over its limit).
  A new loop only the first game needs goes inside `#ifndef DOOMO_HOOF_SLICE`. Always build Hoof too.
* 2026-12-26 (Claude, GBA.md "Fishing and Memory Match at 30"): shared files: `portrait.c` (`BodyLH.ei2`; its `id` is
  16 bits now, the struct stays 60 bytes; the still fast path also runs while a portrait is being drawn),
  `look_pool.c` (`found[]`: any new code that writes the pool must call `found_forget`), `backdrop.h` / `backdrop.c`
  (`DOOMO_BACKDROP_FISH`), `mg.c`, `mg_draw.c`, `fishcook.c` / `fishcook_int.h` (`fc_pill_in`, `fc_money_pill_in`).
* 2026-12-26 (Claude, GBA.md "Library, cooking result and exorcism at 30"): shared files: `backdrop.h` / `backdrop.c`
  (`stage_solid`, `stage_clip_open`, `StageLitter`, `DOOMO_BACKDROP_LIBRARY`; the stage's memory grew by about 150 bytes),
  `plat_ext.h` (`plat_clip_list`, `plat_page_box`; weak defaults return 0, so other ports draw as before), native
  `plat_native.c` / `stage_native.c`, GBA `stage.c`, `video.c`, `canvas.c` (`stage_clips[]`: loop over it, not over
  `stage_box`), `lib_common.c`, `cook_scene.c`, `fishcook.c` (`fc_grade_ring`, `fc_grade_sparkle`), `exorcism_*.c`.
  GBA EWRAM: 808 bytes free. PS1: 75,360 bytes left.
* 2026-12-27 (Claude, GBA.md "Faster fights"): shared files: `map.h` (`MAP_CELLS_CHANGED`: call it after changing how a live
  map cell looks; it does nothing off the GBA), `map.c`, `levels_buffet.c`, `levels_mapx.c`, `levels_mech_env.c`, `combat.c`,
  `combat_int.h` (`ACTOR_HALF_WIDTH`: raise it with a wider enemy picture, the test says so), `combat_hud.c` (`num_big`),
  `portrait.h` / `portrait.c` (`PORTRAIT_HOLD_FIGHT`). GBA EWRAM: 4,368 bytes free. PS1: 75,360 bytes left.
* 2026-12-27 (Claude, GBA.md "Faster fights, second round"): shared files: `actor.c` (`demon_rests`: code that changes what an idle
  monster would do must wake it, see `actor_floors_changed`), `map.h`, `combat.c` (`combat_bb_collect` sits in the GBA's 3D code
  group), GBA `gba.ld`, `iwram_ovl.h` (`IWRAM_3D_CODE`), `ow_sprite.iwram.c` and `ow_pix.s` (new, out of `ow.iwram.c` and
  `ow_loops.s`; call them only with the overworld group loaded, the dream house uses `ow_sprite_room` / `ow_out_room`), `Makefile`.
  GBA EWRAM: 3,600 bytes free. PS1: 75,360 bytes left.
* 2026-12-28 (Claude, GBA.md "Sharp fights"): shared files: `platform.h` (`DoomoView3D.cover`, optional: other ports may ignore it),
  `town.h` (comment), `combat_hud.c` (`combat_hud_cover`; the three fight panels stand on the GBA screen's bottom edge), `combat_scene.c`,
  `arena.c`, `arena_modes.c`, `levels.c`, `levels_play.c`, GBA `r3d*`, `r3d_px.s` (new), `video_loops.s` (enlargers gone), `gba.ld`,
  `iwram_ovl.c`, `Makefile`, both CI workflows. GBA EWRAM: 6,544 bytes free. PS1: 75,360 bytes left.
* 2026-12-29 (Claude, GBA.md "Faster Sewers"): shared files: `platform.h` (`plat_panel_body`, weak: other ports may ignore it),
  `combat_hud.c` (the three fight panels name their bodies and stand on the view's four-pixel columns on the GBA), `portrait.c` / `portrait.h`
  (whether a look has effects is kept; the start cards ask for the hero's pictures ahead), `ui_raster.c` (a shape goes to the platform as
  one list of rects), `actor.c` (one clock for pickups and props), `combat.c` (the pickup scan rests), `levels*.c`, `arena*.c` (the start
  cards' request), GBA `main.c` (the page change waits with interrupts off), `panel.c`, `video.c`, `obj.c`, `pslice.c`, `bigbuf.c`,
  `irq.iwram.c`, `audio_int.h`, `mix.s` (new: the sound mixer), `r3d*`, `harness.c` (`--check-panels`, `--check-tears`, `--check-mix`),
  `Makefile`, both CI workflows. GBA EWRAM: 4,020 bytes free. Main stack: 6,184 bytes
  (40 above the limit). PS1: about 74,820 bytes left.
* 2026-12-29 (Claude, STORY_SPINE_PLAN.md steps SP1 and SP2, done): shared files: `core/data/story/ch1` to `ch4`, `epi` and
  `side_b/q_tock.dsc` (words only: no op, branch, flag or save record changes), `core/gen/text_data.c` and its headers
  (regenerate, never hand-merge), one comment in `cutstage.c`. No code and no memory change on any port.
  New with SP2: `core/data/story/ledger.txt` and `core/tools/story_ledger.py`. If you reword or move a story line and
  `story-check` names the ledger, change the quote there too. A new person with ten or more lines needs an entry.
* 2026-12-29 (Claude, STORY_SPINE_PLAN.md step SP4, done): shared files: `story_side.c`, `overworld_npc.c`, `overworld.c`,
  `overworld_fx.c`, `overworld_int.h` (a fourth marker picture, `NSF_LENT`, `OWC_GUEST`), `story_verbs.c`, `story.c`,
  `story_ch34.c`, `story_questlog.c`, `cutscene.c`, `ui_dialog.c` (its debug view), `story_vm.h` (`kind` 2, a verb's town),
  `core/tools/textpack.py` (`thread=1`, `map=` on every verb, `cast` in a side pack = a guest), scripts in
  `core/data/story/side_a` and `side_b` (thread marks, moved places), `core/gen/side_table.c`, `text_*` and `lang_*_es.c`
  (regenerate), `gba/harness/test_ow_body_bounds.c` (two offsets).
  **Rules that came with it:** whoever the player can see is never moved, taken away or put there, except by a scene's
  `cast`. A new static of the story goes into `story_session_reset()`. **A place in a script has to be reachable on foot:**
  `test_walk.c` walks every mission and errand and says which one cannot be finished.
  **Build files on the PS1:** `ps1/CMakeLists.txt` (`-mno-check-zero-division` for every C file) and `ps1/tools/ovl_plan.py`
  (`credits` loads with `cutx`). The story group is the biggest one now: about 1.4 KB of code more there is free, then each
  2 KB cost 2 KB of memory (docs/PS1.md, last section). Memory: PS1 76,992 bytes left, GBA EWRAM 3,932 bytes free.
* 2026-12-29 (Claude, STORY_SPINE_PLAN.md step SP3, done): shared files: `overworld.c`, `overworld_fx.c`, `overworld_int.h`,
  `story_ch12.c`, `story_ch34.c`, `story_questlog.c`, `story_int.h`, `story.h` (`STORY_ARG_LOADED`), `story.c`, `fp_title.c` and
  `fp_saveload.c` (one line each), new `story_recap.c`, `core/data/story/ch1` to `ch4` and `epi` (new `string WHY_*` lines only),
  `flow.lock` (their names), `core/gen/text_*` and `lang_tab_es.c` (regenerate). A loaded story opens with a box now: a script
  that loads a save and goes on needs one more A. **A new main goal needs a `WHY_*` line and a row in `story_recap.c`**
  (`test_story_recap.c` says which). The episode card uses the kept panel of Free Play's ticker (`PANEL_FP_TICKER`).
  Memory: PS1 as before (74,816 bytes left), GBA EWRAM 4,012 bytes free.
