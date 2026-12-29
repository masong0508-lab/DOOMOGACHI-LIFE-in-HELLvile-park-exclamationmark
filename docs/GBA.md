# BOREagotchi TIME! in HELLVILE PARK... on the Game Boy Advance

The `gba/` module is a real GBA ROM running the shared C99 core
(`core/`). It implements every function of `core/include/doomo/platform.h`
on bare metal: no devkitPro, no libgba, no BIOS calls besides
`IntrWait`/`Halt`. This document covers building, running, the hardware
mapping, the memory map, the renderers, saves, audio, the test harness and
the performance work.

## Current GBA performance status

Drawn FPS counts presented frames. Logic TPS counts simulation ticks. Two
VBlanks per draw on GBA give about 29.9 FPS. The numbers below come from the
game ROM in headless mGBA.

### December 3 Breaches with a stationary camera

In Balanced, the six views below held the camera still for 200 simulation ticks with enemies active. Both Graveyard views reached 30 drawn FPS. All six passed 20 drawn FPS and 29 logic TPS in the shipping ROM. The comparison used revision `8e09e74c` and headless mGBA. [Controller script](../gba/harness/scripts/breach_stationary.txt)

| Level | Camera | Drawn FPS before → after | Mean work per presented frame before → after |
| --- | --- | ---: | ---: |
| Sugar Rush Sewers | First | 19.4 → 25.2 | 45.9 → 35.6 ms |
| Sugar Rush Sewers | Third | 19.2 → 22.5 | 46.2 → 39.7 ms |
| Graveyard Shift | First | 21.7 → 30.0 | 39.2 → 23.4 ms |
| Graveyard Shift | Third | 20.1 → 30.0 | 42.3 → 24.7 ms |
| Hellvile Underbelly | First | 20.6 → 25.0 | 41.4 → 34.5 ms |
| Hellvile Underbelly | Third | 19.8 → 24.9 | 42.3 → 34.7 ms |

Large sightlines can now fit the renderer’s 4 KiB map snapshot by grouping adjacent identical cells within each row. Before reusing the world image, the renderer checks the live cells, door and lift heights, camera, sky, materials and palette. A dense map that exceeds the buffer gets a fresh world draw. Sprites, shadows and the HUD render each frame. In a separate fixed-input check, the control and updated renderer produced identical hashes on all 803 force-drawn frames. The check included movement, camera turns, firing and changes to a live wall, floor material and sector light.

Continuous movement had smaller gains. The 24 Balanced walking routes averaged 25.4 drawn FPS, up from 25.1. Third-person Graveyard went from 20.6 to 20.8 and Sewers from 20.8 to 20.9. All 24 Smooth firing and turning routes also passed 20 drawn FPS. Four walking routes and five firing routes measured lower. The largest drops were 0.8 FPS in third-person Plush Factory while walking and 1.1 in first-person Cloud Nine while fighting. Both tours kept a 120×80 minimum world raster.

Run `make -C gba test-breach-stationary test-3d-census test-3d-fighting` to repeat the three tours.

### December 2 Breach and arena playtest

Balanced averaged **25.1 drawn FPS** across 24 moving routes in mGBA, up from 24.4 at revision `66b0c904`. The test drives the player through all 11 playable Breaches and the arena, in both cameras, for 130 logic ticks per measured route. All 24 passed the new 20 FPS gate and 19 reached 22 FPS. The lowest result was Graveyard in third person at 20.6. The minimum full-screen world raster stayed 120×80 with a native-resolution HUD. [Paired moving routes](benchmarks/gba-3d-fps-20-dec2.csv)

| Scene | Previous drawn FPS | Updated drawn FPS |
| --- | ---: | ---: |
| Graveyard, third person | 18.5 | 20.6 |
| Sugar Rush Sewers, third person | 18.9 | 20.8 |
| Sugar Rush Sewers, first person | 19.4 | 21.8 |
| Pipe Works, looking across the lava canal | 18.5 | 24.5 |
| Boneyard Buffet, facing Gary’s bandstand | 19.2 | 24.5 |

A second tour approaches each level, holds fire through two turns, then advances while firing. **Smooth** cleared 20 drawn FPS in all 24 encounters (20.5–29.8). **Balanced** cleared 20 in 20 of 24 (18.9–29.8). Each result averages a 130-tick encounter. The highest first-person frame cost in the Balanced firing tour fell from 308.4 to 85.8 ms. The GBA ROM contains the stock weapon poses. A custom-painted pistol still took 211 ms on its first raise and 52 ms on its first shot in a separate check. In the automated Vape Cellar demo, the bot skips unreachable goals while their boundary stays closed. The late section rose from 10.3 to 15.1 FPS. The seed-7 demo cleared all 17 enemies, and the seed-1 route matched its original position and waypoint checks for 1,853 ticks. [Paired fighting and turning routes](benchmarks/gba-3d-fighting-dec2.csv)

Balanced uses a 23-cell horizon in Graveyard and 28 cells in Sewers. Smooth uses 17 and 21 respectively, plus 24 in Cloud Nine. Both cameras use the selected horizon through tier changes. Max retains longer sightlines. At the 80-row tier, the ROM supplies the exact vertically projected sky samples in column order. All 152,064 sampled texels across nine sky frames match the direct projection. A stationary view can reuse the world image after checking the camera pose, visible cells, effective door and lift heights, palette and animated materials. Enemies, pickups, shadows and the HUD are drawn each frame. The cartridge has 2,404 bytes of EWRAM free and a 6,264-byte main stack.

The renderer comparison used identical per-tick controller input for walking, firing and turning. The full actor pool, player state, four AI arrays and RNG matched the rendering control on all 1,776 ticks. Core regressions exercise fatal burn during a melee or boss transition and flyer collision with a solid wall.

The six endgame frames are native 240×160 captures from the release ROM. Matching camera checks measured G01 at 28.8, G02 at 25.2, G03 at 24.5, G04 at 24.5, G05 at 29.8, G06 at 28.3 drawn FPS. Run `make -C gba test-3d-census test-3d-fighting capture-endgame` to repeat the walking, shooting and gallery checks. [Endgame review sheet](media/endgame/studio-and-field/overview.png)

### December 2 moving combat and Studio follow-up

Across the same 24 moving views in mGBA, Balanced improved from **22.1 to 24.4 drawn FPS**. Eighteen views reached 22 FPS, up from ten. Three reached 29.5 FPS. Twenty-two views improved, third-person Undercroft held at 30.0, and first-person Cloud Nine went from 24.1 to 24.0. Logic ran at 29.7–30.1 ticks/s. Every view kept at least 120×80 world detail under the 240×160 HUD. Third-person Graveyard still has the largest gap to 30. [All 24 paired measurements](benchmarks/gba-3d-fps-followup-dec2.csv)

| Route | Previous drawn FPS | Current drawn FPS |
| --- | ---: | ---: |
| Graveyard, third person | 15.9 | 18.5 |
| Sewers, third person | 17.4 | 18.9 |
| Bone Capital, first person | 21.3 | 24.7 |
| Pipe Works crossing, G03 | 18.2 | 18.5 |
| Gary’s bandstand, G04 | 18.0 | 19.2 |

The first three rows use the 130-tick movement test. The final two use the 60-tick capture windows in `make -C gba capture-endgame`. The separate forward-input route measured 24.3 FPS in Cloud Nine, 26.3 in Plush Factory, 19.8 in Graveyard and 23.3 in Hellvile Underbelly. [Six endgame screenshots](media/endgame/fps-followup/overview.png)

The chase camera skips a collision trace when every cell between the player and camera is open at the required height. The renderer reuses sprite clipping results, skips hidden wall work, and copies opaque HUD and weapon pixels in runs. For the image comparison, both builds used the deterministic portrait scheduler and drew every simulation tick, including the approach to each camera. Across four maps in both camera modes, all 632 moving and turning frames matched pixel for pixel in Balanced. Repeating in Smooth gave the same result. The FPS figures above use normal release scheduling.

In Advanced Studio, the 506-pass arrangement stress test improved from **1.2 to 30.0 drawn FPS**. The 45-tick Lyrics window took 90 video frames, down from 2,160. Mean work fell from 802.6 to 29.3 ms. The fixture repeats an eight-pass introduction 63 times before two sung passes. Starting playback from the selected line reached passes 505 and 506. [Studio controls](STUDIO.md#lyrics)

### December 2 combat FPS and endgame captures

The preceding ROM averaged 22.15 drawn FPS across 24 Balanced movement windows in mGBA, up from 20.16 on the preceding ROM. Twenty-three windows improved and one tied. Ten reached 22 FPS, up from four. The simulation ran at 29.9–30.2 ticks/s and every window kept a world image of at least 120×80 under the native 240×160 HUD. Third-person Graveyard remained the slowest route at 15.9 FPS. [Measurements for all 24 routes](benchmarks/gba-3d-fps-dec2.csv)

| Test | Previous drawn FPS | New drawn FPS |
| --- | ---: | ---: |
| Cloud Nine, moving forward | 21.3 | 23.0 |
| Plush Factory, moving forward | 21.1 | 24.8 |
| Graveyard, moving forward | 14.7 | 17.8 |
| Hellvile Underbelly, moving forward | 19.1 | 20.7 |
| Vape Cellar, Balanced first-person fight | 19.8 | 22.2 |
| G03, Pipe Works crossing | 15.3 | 17.6 |
| G04, Gary’s bandstand | 17.4 | 18.7 |

The first four figures use the shipping player test with its profiling steps on both ROMs. The last two repeat the original gallery capture method at the same camera coordinates for 60 simulation ticks. Average work dropped from 53.8 to 46.3 ms at the crossing and from 49.6 to 47.8 ms at the bandstand. GBA hardware and Pizza Boy A were not measured in this pass.

The HUD reuses the paw image and precomputed glyph rows. The raycaster reuses directions while the player keeps the same heading and skips work for outdoor boundaries already clipped from view. Nearby shootable actors retain slot order for projectile hits. The engine suite also exercises the overlay loader's linked destination and compares the outlined glyphs against the original drawing method.

Run `make -C gba test-breach-player`, `make -C gba test-3d`, and `make -C gba test-3d-census` for the controller routes and quality gates. Run `make -C gba capture-endgame` for the six critique frames. That script uses a synchronized in-ROM positioning command and writes the native images to `gba/build/shots/endgame/`. Its 60-tick timing windows measured 18.2 FPS at G03 and 18.0 at G04. [Screenshot sheet for this build](media/endgame/fps-pass/overview.png)

### December 2 late-level review

At matching camera positions, Pipe Works measured 15.3 drawn FPS after its redesign, down from 17.5 on the previous map. The bandstand measured 17.4, up from 15.8. Both used the 120×80 world image in Balanced mode. The controller-run first-person Graveyard approach measured 14.7 against its 17.5 FPS gate, and the Balanced first-person Vape Cellar test measured 19.8 against 21. Both gates also failed at those speeds on the preceding gameplay build. [Camera comparisons, native screenshots and timing conditions](media/endgame/README.md).

### November 30 map entry and 3D movement

On a new Classic island and on Story Continue, the outgoing loading card could
leave the hardware fade at full black after the island was ready. The first
completed island frame now appears at normal brightness when the card closes.
The cartridge regression samples the first physical refresh after the window
closes and checks the map for lit, varied pixels. A second emulator, VBA-M,
reproduced eight fully blank refreshes when entering Classic from the title on
the earlier ROM. Identical input on the updated ROM produced a visible map on
the first refresh after the loading card. A separate engine test draws
the bottom of the bitmap back page after using each tiled video mode.

Matched runs of the shipping ROM in mGBA compare `3632d8c1` with `7b1662be`.
Each setting has 24 movement windows covering 12 maps in both cameras.
The table gives equal weight to each window.

| GBA 3D setting | Mean drawn FPS before → after | Windows at 22 FPS before → after | Windows at 29.5 FPS before → after |
| --- | ---: | ---: | ---: |
| Balanced (adaptive detail) | 20.8 → 25.5 | 7 → 18 | 0 → 4 |
| Smooth (fixed 120×80 world) | 15.2 → 20.2 | 0 → 4 | 0 → 2 |

Both settings keep the HUD at 240×160. The narrowest Balanced view samples two
wall texels per ray and presents a finished frame as soon as its display page
is available. All 24 windows improved in each setting. Bone Cathedral and Bone
Capital still take the longest in Balanced, at 19.6–20.3 drawn FPS. The
first-person Cathedral P99 dropped from 59.8 to 51.7 ms. The third-person
Capital P99 rose from 50.9 to 55.5 ms despite its improved average.
The Vape Cellar now has an ammo overlook and Cloud Nine Spire has a lower
crossing and stepped causeway. Run `make -C gba test-3d-census` for Balanced.
[Paired FPS, logic rates and frame work for every window](benchmarks/gba-3d-2026-11-30.csv)

### November 29 Talk filter startup

The next pass after `5d63db1c` rejects an impossible first character before
decoding a preceding word boundary in the ordinary-word and exact-allow scans.
Leading wildcards and empty rules retain the original path. This changes no
rule, text, RNG call, buffer, save field or content capacity. The paired ROMs
use ARM GCC 13.2.1, newlib 4.4 and mGBA 0.10.5.

| Normal game window | Drawn FPS before / after | Mean work before / after | Peak work before / after |
| --- | ---: | ---: | ---: |
| In-house menu, 90 ticks | 30.0 / 30.0 | 20.3 / 20.3 ms | 21.1 / 21.1 ms |
| Reply startup, 19 ticks | 23.7 / 23.1 | 37.2 / 36.1 ms | 90.8 / 77.6 ms |
| Dialogue, 90 ticks | 28.0 / 27.8 | 30.5 / 31.6 ms | 45.3 / 45.6 ms |

The startup peak falls by 13.2 ms (14.5%) and the longest gap falls from six to
five VBlanks. Its drawn rate falls by 0.6 FPS in the fixed window; sustained
dialogue uses 1.1 ms more mean work. This is a reduction in the startup spike,
with sustained 30 FPS still open. A separate 700,000-instruction probe reproduces
the tick-448 peak. All 523 decoded RGBA frames and 30 hash windows in the complete
deterministic Talk visit replay match the baseline. Normal ROMs supply the timing.

Static RAM sections and the 6,332-byte main-stack reserve are unchanged. The
compiler adds 24 bytes to the filter's frame; measured Talk stack high-water
rises from 4,272 to 4,296 bytes, leaving 2,036 observed bytes. The existing
6,144-byte minimum reserve gate remains in force. [All windows, hashes and
replay evidence](benchmarks/gba-talk-filter-2026-11-29.json)

### Hoof opening field study

`make -C gba hoof` builds the separate `hoof.gba` cartridge, title HOOF and code
BHFE. `make -C gba test-hoof` drives its home/footprint/lab journey using normal
pad inputs and fresh emulator processes. It tests both residents completing the
report, exact pickup/delivery/completion restarts, older-bank recovery, recovery
followed by another save, and protected corrupt/foreign flash. Its HFS1 payload
and HFSV trailer are separate from the original game's DMSV format.

The local 15-process run measured 30.0 logic and drawn Hz on both walking windows.
The 512-byte payload occupies the start of one of two existing flash regions;
its 12-byte commit trailer occupies the end. A save erases/programs the first
and last 4 KiB sector of its target region. Two valid generations use four
sectors of the emulated 128 KiB chip. The linked slice uses 127,452 bytes EWRAM
and 23,536 bytes IWRAM, with an 8,464-byte main-stack reserve. Its largest
observed stack paint mark after a verified save is 2,856 bytes. The 1,124,180-byte
linked image is padded to the existing 32 MiB cartridge size.

This is a two-person opening fixture. It preserves the prototype's 100-life
ledger and 1,000-resident capacity; it does not measure a full-population console
campaign. Flash and frame results here come from mGBA, with physical hardware
validation still open. [Field guide](../sequel/slice/README.md) ·
[Reproducible journey evidence](benchmarks/hoof-slice-2026-11-29.json)

### November 29 Talk panel traversal

The retained-panel router now visits only IDs present in its shown mask, in
the same ascending order. Talk's people strip alone previously scanned 13 bit
positions; it now visits one panel. The dialogue, text and people mask visits
three panels instead of scanning 13 positions. A bounded 16-bit search avoids
an ARM7 helper call and adds no runtime buffers or table fields.

Measured against `9ebd18ab` with Ubuntu Noble ARM GCC 13.2.1, newlib 4.4 and
mGBA 0.10.5. The locally rebuilt baseline ROM exactly matches the previously
delivered GBA SHA-256. `make -C gba test-talk` uses the normal game ROM and the
same seed, input sequence and windows on both revisions.

| Normal game window | Drawn FPS before / after | Mean work before / after | Peak work before / after |
| --- | ---: | ---: | ---: |
| In-house menu, 90 ticks | 30.0 / 30.0 | 20.3 / 20.3 ms | 21.1 / 21.1 ms |
| Reply startup, 19 ticks | 23.1 / 23.7 | 36.6 / 37.2 ms | 90.8 / 90.8 ms |
| Dialogue, 90 ticks | 27.8 / 28.0 | 31.9 / 30.5 ms | 46.0 / 45.3 ms |

The dialogue window does less work, but sustained 30 FPS remains open. The
startup work peak is unchanged, and its mean is slightly higher. The separate
8-million-instruction profiles report 18/37 to 13/40 slow reply frames and
11/48 to 3/50 slow dialogue frames; these cover different frame counts and
must not be treated as identical-duration samples.

For image parity, build each revision with `PSLICE_DET=1` and run
`gba/harness/scripts/talk_visit_parity.txt` against a fresh save. The script
draws and hashes every tick from title setup through greeting, menu, the held
and released reply press, and dialogue. All 523 frames in 30 windows match;
decoded screenshot comparison verifies 20,083,200 identical pixels. An initial
partial comparison differed on one portrait frame. The complete protocol both
fixes the starting synchronization at tick 61 and draws every input tick; these
runs do not isolate which protocol change removed the earlier discrepancy.
Use the normal ROM for performance; deterministic slice scheduling and forced
drawing are verification settings only.

The new host fixture compiles actual `gba/src/panel.c` against two simulated
VRAM pages. It checks all 65,535 nonzero masks, clipping, holes, spoil/restore,
page flips, serial rollover, nesting and the special draw modes, including
422,400 pixel comparisons under ASan/UBSan. The fixture is a required CI gate.
IWRAM remains 25,668 bytes, EWRAM 236,612 bytes, main-stack reserve 6,332 bytes
and observed Talk high-water 4,272 bytes. The 3D overlay still has 116 bytes
free. Linked ROM size grows by 184 bytes; the distributed ROM remains 32 MiB.
[Measurements and ROM hashes](benchmarks/gba-talk-panels-2026-11-29.json)

### November 29 four-port integration

The integrated Studio and Concert game ROM at `a7c2d43a` was built with ARM GCC 13.2.1 and
tested with mGBA 0.10.5. The 16 speed-tour scripts cover 277 named windows.
245 averaged at least 29.5 drawn fps. Using the project's stricter verdict,
219 kept both logic and drawing at or above 29.5 per second with every frame
within two VBlanks, 21 kept those averages but had a longer frame, and 37
missed at least one average. The normal save and load windows include time
spent updating a progress card while simulation pauses.
[All 277 windows](benchmarks/gba-speed-tour-2026-11-29.csv)

| Player-visible window | Drawn fps | What to measure next |
| --- | ---: | --- |
| Mayhem combat | 12.3 | Trace the busiest fight in the action tour. It kept 29.8 simulation ticks per second. |
| Home defense, wave three | 14.0 | Profile the third-wave enemies and room drawing in the separate game regression suite. |
| Creating a new island and entering the hub | 16.1 | Separate island generation from the first interactive hub frame. |
| Care reaction | 17.4 | Trace the reaction and its transition separately from the steady care screen. |
| Exorcism result | 19.8 | Measure the result card independently of the prayer and verdict. |
| Fishdex | 20.0 (30.0 since 2026-12-26) | Compare the book's idle page and page changes. |

Each of the 24 first- and third-person movement windows passed its existing
regression floor. Seven reached 22 drawn fps and none reached 29.5. The
Cathedral measured 16.1 first person and 16.7 third person. Reproduce the
two surveys with `make -C gba test-speed2` and `make -C gba test-3d-census`.
The home-defense and exorcism readings come from `make -C gba test`.
[All 24 movement windows](benchmarks/gba-3d-2026-11-29.csv)

### Earlier measurements

The all-screen tour at `49ca800f` reached **246/277** scripted windows near
30 drawn FPS. Its GBA CI subset reached **79/94** at 29.5 FPS or higher.
The more demanding 3D census is a separate set of 24 player-controlled
windows across 11 mapped Breach levels and the arena, in both cameras.
All 24 windows passed their existing regression floors. The Bone FPS
below use presented frames divided by elapsed video refreshes at the
GBA's 59.7275 Hz refresh rate.

| Bone map and camera | Baseline `fbdbc1c4` FPS | Current FPS | Current logic TPS | Current mean / P99 frame work |
|---|---:|---:|---:|---:|
| Cathedral, first person | 17.39 | 17.00 | 29.86 | 50.0 / 60.6 ms |
| Cathedral, third person | 17.92 | 16.93 | 29.75 | 49.5 / 63.3 ms |
| Capital, first person | 19.45 | 17.69 | 29.86 | 47.8 / 63.3 ms |
| Capital, third person | 19.68 | 19.14 | 29.98 | 44.2 / 59.4 ms |

The interim target is **24 drawn FPS** in all four Bone camera windows.
The longer-term target is **30 drawn FPS**. The four windows spent their
draws at 96×64 or 120×80. Mean frame work remains above 41.7 ms in every
Bone window.

### Current Bone rendering budget

- Balanced can step from full or half detail to 96×64 (48 rays) and then
  to 80×54 (40 rays). Five consecutive 96×64 frames that take more than four
  VBlanks trigger the emergency tier. Smooth uses a 120×80 world viewport.
  The 240×160 HUD is drawn after scaling.
- The two Bone maps reuse the first sector across the view's rays. The
  raycaster stops at opaque geometry and uses its current wall depth to
  skip billboards hidden behind it. A ray through a window or open arch
  keeps the exterior and its sprites eligible for drawing.
- The actual camera eye selects the room budget. An enclosed room starts
  at 120×80 and adapts independently of the exterior. A one-cell arch
  borrows the street budget and requires extra headroom before promoting
  to 120×80. Door and lift heights are read live for both cameras.
- All five standard viewport widths copy exact projection tables from
  ROM. All three FOV settings use the same coordinates as the runtime
  calculation. In a matched Vape Cellar run, full-resolution setup took
  0.6 ms with the tables and 17.9 ms with runtime calculation. Quarter
  detail setup took 0.24 ms and 6.1 ms respectively. Earlier room
  measurements showed 0.3 ms for 96×64 and 0.5 ms for 120×80 with
  tables. All presets reuse the existing working arrays. A completed
  120×80 room frame can present after two refreshes when it fits.
- Each Bone wall ray shades a left and right texture sample. In the
  96×64 tier those samples occupy two and three screen pixels. Both
  samples share the same ray intersection and vertical rows. The
  original skull and masonry textures use this sampling at every
  distance. The engine test checks mixed pairs at 2×, 2.5× and 3×,
  with guards around the view.
- Opaque living enemies and pickups in Bone can use two horizontal
  samples from a distance through 2× magnification, including when
  Smooth disables their shadows. Larger sprites use the cached texel-run
  loop. The engine test checks transparent lanes and the viewport guard
  for both 1× and magnified sprites. The first column uses a signed
  64-bit product so a negative offset can advance across the sprite.
- A close visual impact burst can cover up to half the viewport in each
  dimension. Its centre and depth still come from the world position, so
  silhouettes stay visible as combat effects pass near the camera.
- Bone floors and ceilings use dedicated horizontal materials. Recessed
  slate panels and pale ribs separate the vault from the skull masonry.
  Broad bone slabs and red flagstones make steps and walkways easier to
  read. A map-local lookup selects the material per span, and the
  existing pixel loops sample it.
  Walls, step faces and stained-glass windows still use their face art.
- Cathedral caps sightlines at 14 cells in Balanced and Smooth (12 in
  the emergency tier). Capital uses 20 and 16. Max caps both maps at
  26 cells. The GBA-specific roof cap applies to decorative height.
  Collision, encounters, keys and exits use the authored maps.
- The 96×64 scaler expands rows in place from IWRAM and writes the
  third copy of each odd-numbered input row. The engine test checks all
  38,400 output pixels and the guard immediately beyond the viewport.
- Bone health uses pre-rendered digits from the shared font. The face
  and health panels can be retained independently. A previous fighter
  pose or HUD face may remain visible briefly while the next one renders.
  The sprite pixels in a completed pose match the immediate draw path.
- The GBA collision index intersects X and Y ranges before checking
  candidate actors in slot order. It refreshes when a boss teleports or
  changes size. Damage tints prepare before the display flip and update
  both hardware palette banks in the same VBlank.
- The Cathedral's brighter red approach and closer stained-glass windows
  frame the stepped arch. Capital's taller piers and raised Ossuary Gate
  mark its approach. The GBA uses dedicated skull reliefs, colored glass,
  wide mortar lines, crimson pavers, and a quieter eclipse skyline in
  both maps. These ROM assets reuse the texture cache and sampler. For
  visual checkpoints and caveats, see
  [Bone level legibility](BONE_READABILITY.md#current-gba-validation).

The measured game ROM uses 236,548 B of EWRAM and leaves 25,596 B free.
The IWRAM main stack reserve is 6,144 B. The 3D overlay uses 10,188 B
of its 10,304 B slot. The dedicated floor and ceiling materials add
12 KiB of pixels in ROM.
The fixed-point divider skips leading zero digits where it can prove
that the quotient stays zero. The engine test compares quotients and
remainders with its reference for both small and wide inputs.

These matched Balanced-mode room checkpoints run for 130 live logic
ticks. The east chapel in first person presents 21 draws at 120×80,
up from 18 on `1cb3ea37`. All four views stay within four display
refreshes between draws.

| Cathedral checkpoint | `1cb3ea37` FPS, first / third | Current FPS, first / third |
|---|---:|---:|
| Nave, enclosed east wall | 18.38 / 18.77 | 18.38 / 19.07 |
| East chapel | 19.91 / 19.68 | 19.99 / 19.76 |

These headless mGBA checkpoints compare the room-culling build and the
floor and ceiling art build. Each camera stayed in place for 130 live
logic ticks while enemies remained active. Each cell is first / third
person. Both ROMs start from the same camera poses.

| Camera checkpoint | `795374e5` FPS | `0a569a9a` FPS |
|---|---:|---:|
| Cathedral courtyard | 18.76 / 20.14 | 18.76 / 19.53 |
| Cathedral nave, looking north | 16.02 / 16.31 | 16.02 / 16.83 |
| Cathedral nave, looking at the enclosed east wall | 18.61 / 19.14 | 18.61 / 18.91 |
| Cathedral east chapel | 19.99 / 19.37 | 19.99 / 19.83 |
| Cathedral arch from inside | 18.38 / 19.45 | 18.45 / 19.45 |
| Capital street | 17.76 / 18.22 | 17.99 / 17.99 |
| Capital beneath the gateway | 20.60 / 25.96 | 20.67 / 25.50 |
| Capital gateway from the market | 18.76 / 20.45 | 19.07 / 20.21 |

At a fixed 120×80, a native-size east chapel ceiling crop contained
116 abrupt horizontal brightness transitions, down from 240 on the
previous ROM. The test torch remained visible beyond all four tested
portal views. See the [Bone legibility notes](BONE_READABILITY.md#current-gba-validation).

At fixed 120×80, `1cb3ea37` matched the `bd8ac71e` distant Capital
courtyard masonry and first-person Cathedral approach pixel for pixel.
The current vault art is visible inside Cathedral's open arch. A
separate fixed-camera Cathedral test placed a red key at several
distances. The key stayed visible as it grew between those positions,
including ones where the older renderer missed it.

```sh
make -C gba test-speed2 SPEED2="action creator library story" SPEED2_GATES=1
make -C gba test-3d-census
python3 gba/tools/visual_clarity.py gba/build/shots/3d_census
make -C gba test-et
make -C gba test-talk
```

### Startup logo

The HaHaland mascot is visible on the first rendered logo frame. The shared
splash hands off to the title or first-boot setup after 84 logic ticks
(about 2.8 seconds, down from 4.1). In mGBA, average frame work over the
first 59 measured logo ticks dropped from 17.3 ms to 11.5 ms, with roughly
30 drawn FPS in both runs. These timings cover the game splash after core
initialization. The GBA smoke test captures the opening and checks the
automatic title handoff.

---------------------------------------------------------------------------

Quick start:

```sh
make -C gba                 # gba/build/doomogachi.gba      the game
make -C gba engine-test     # gba/build/doomogachi_et.gba   3D showcase tour
make -C gba test            # both ROMs + headless mGBA smoke tests
mgba-qt gba/build/doomogachi.gba
```

---------------------------------------------------------------------------

## 1. Building

Requirements (Debian/Ubuntu package names):

| what | package | tested |
|------|---------|--------|
| cross compiler + newlib | `gcc-arm-none-eabi`, `libnewlib-arm-none-eabi` | GCC 13.2.1 |
| ROM tools | `python3` (stdlib only) | 3.11+ |
| test harness (optional) | host `gcc`, `libmgba-dev` | mGBA 0.10.2 |
| playing | `mgba-qt` or `mgba-sdl` | 0.10.2 |

Make targets (run from anywhere with `make -C gba ...`):

| target | output | notes |
|--------|--------|-------|
| `all` (default), `rom` | `build/doomogachi.gba` | the game |
| `engine-test` | `build/doomogachi_et.gba` | same as `make ENGINE_TEST=1` |
| `engine-test-nocore` | `build/doomogachi_et_nocore.gba` | renderer only, procedural stand-in art (`NOCORE=1`) |
| `harness` | `build/harness` | host program linked against libmgba |
| `test` | - | `test-et`, `test-save`, `test-game`, ..., `test-ow` (section 9) |
| `rom TILES=0` | `build/doomogachi.gba` | the overworld in Mode 4 only (no tile mode, G5): the reference ROM for a tile-mode frame parity check |
| `sizes` | - | `arm-none-eabi-size -A` of the game ELF |
| `clean` | - | removes `gba/build/` |

How it is put together:

* `core/sources.mk` lists the core (`CORE_SRCS`); every core object is
  linked directly (never through an archive), after the GBA objects, so
  the platform's strong definitions override the core's weak stubs.
* `*.c` compile as THUMB `-O2` and run from ROM; `*.iwram.c` compile as
  ARM and are copied to IWRAM by `crt0.s`; `*.s` hand-written ARM lives in
  the `.iwram` section. Exception: the raycaster's ARM code
  (`r3d.iwram.c`, `r3d_loops.s` in section `.iwram_3d`) is a group of the
  IWRAM code overlay (section 3), loaded by `plat_view3d()`, not at boot. GBA sources build with `-Werror`; core sources do
  not (their warnings are the core's business).
* `-mcpu=arm7tdmi -ffunction-sections -fdata-sections -Wl,--gc-sections`.
* `tools/mktables.py` generates `build/gen/gba_tables.c` (1/x table for
  the raycaster, sine table, ...).
* The ELF is converted with `objcopy -O binary`, then `tools/gbafix.py`
  fills the header (Nintendo logo, title `BOREAGOTCHI`, game code `BDME`,
  maker `DM`, complement check). The game ROM is a full **256 Mbit (32 MB)
  cartridge**, the most the GBA can address (0x08000000-0x09FFFFFF):
  `gbafix.py --pad-to 33554432` pads it to exactly 32 MB and
  fails the build if the code and data outgrow that (`CART_BYTES` in the
  Makefile). The engine-test ROM is padded to the next power of two.
  `tools/memreport.py` prints the RAM budget after every link.

---------------------------------------------------------------------------

## 2. Running

### mGBA (recommended)

```sh
mgba-qt gba/build/doomogachi.gba        # or: mgba gba/build/doomogachi.gba
```

* **Save type**: the ROM carries the `FLASH1M_V103` tag and talks to a
  128 KB flash chip. mGBA detects it automatically (the ROM switches flash
  banks during boot, which makes mGBA's auto-detection pick *Flash 1Mb*).
  If a stale `.sav` of another size exists, delete it or set
  *Tools > Game overrides > Save type: Flash 1Mb*. The save file is
  `doomogachi.sav` next to the ROM.
* **Debug log**: `plat_log()` writes to mGBA's debug-print registers
  (`0x04FFF600`, enabled via `0x04FFF780`). In mGBA-Qt open
  *Tools > View logs* and tick *Debug*/*Info* for the *GBA Debug* category.
  The engine-test ROM logs its frame rate there every 2 seconds.
* Any BIOS works; the ROM never relies on BIOS data (only `IntrWait`).

### Real hardware / flash carts

The header is valid (logo + complement), the ROM uses WAITCNT `0x4317`
(ROM 3/1 wait states, prefetch on), which every cartridge supports. The
save routines run from IWRAM and follow the Macronix / Sanyo / Panasonic /
SST / Atmel command sets; flash carts must be set to "FLASH 128K" (most
detect it from the `FLASH1M_V103` tag).

### Controls

| GBA | core button | |
|-----|-------------|---|
| D-pad | `BTN_UP/DOWN/LEFT/RIGHT` | |
| A / B | `BTN_A` / `BTN_B` | |
| L / R | `BTN_L` / `BTN_R` | |
| START / SELECT | `BTN_START` / `BTN_SELECT` | |
| SELECT + A | `BTN_X` | synthesised by the core (`DOOMO_INPUT_SYNTH_XY`) |
| SELECT + B | `BTN_Y` | synthesised by the core |
| - | `BTN_L2` / `BTN_R2` | not available on GBA |

`KEYINPUT` is read once per logic tick (`gba_read_pad()`).

Engine-test ROM: the tour runs by itself. Any key takes manual control:
D-pad walk/turn, L/R strafe, hold A + UP/DOWN to look up/down, B jump,
SELECT toggles first/third person, START resumes the tour. Holding SELECT
while the ROM boots runs the flash save self-test first.

Debug cutscene viewer (game ROM): hold SELECT while powering on and a list
of every story cutscene (including "What an Ass") replaces the normal boot.
UP/DOWN pick, L/R jump 5, A plays, START inside a cutscene skips back to
the list. Code: `gba/src/cutview.c`; `make CUTVIEW=0` compiles it out. The
PS1 build has the same viewer (`ps1/src/cutview.c`, hold SELECT at boot).

---------------------------------------------------------------------------

## 3. Hardware usage and memory map

| region | address | size | use |
|--------|---------|------|-----|
| ROM | `0x08000000` | 4,203,444 B game after LS0 (padded to the 32 MB cartridge; the furniture's iso sprites are 878 KB of it) / about 1.1 MB ET | THUMB code, art, tables; WS0 3/1 + prefetch |
| EWRAM | `0x02000000` | 256 KB | 80 B harness mailbox, `.data`, `.bss` (core state, the arena `gba_arena`) |
| IWRAM | `0x03000000` | 32 KB | ARM hot code + data (`.iwram`), the code overlay slot (G4: 3D or 2D group), `.iwram_bss`, stacks |
| IRQ stack | `0x03007FA0` down | 672 B | the master IRQ handler (`crt0.s`) |
| main stack | `0x03007D00` down | >= 6 KB reserved (linker `ASSERT`) | system mode |
| VRAM page 0/1 | `0x06000000` / `0x0600A000` | 2 x 37.5 KB | Mode 4 double buffer |
| VRAM gaps | `0x06009600` / `0x06013600` | 2 x 2.5 KB | the 3D view's 16 colormap rows + tint map (behind the two Mode 4 pages; byte reads as fast as IWRAM); per frame, the overworld's tile slots and the house's roof tables; on the island hub the clean copy of the toast's 18-row band (SP3, `hold.c` `plat_strip`, docs/ISLAND_SPEED.md I11) |
| VRAM OBJ area | `0x06014000` | 16 KB | 3D texture cache: 4 textures; squash and title-figure OBJs (`obj.c`); in a tile frame, the overworld billboards as OBJs (G6, `ow_obj.c`, section 6c) |
| VRAM in a tile frame (G5) | `0x06000000` | 37.5 KB | canvas map (SB 0), world map (SB 1), 36 cell composites at `0x1000`, the 392-tile canvas pool at `0x3400`; the dense build canvas is page 1's bytes (`0x0600A000`, 600 tiles, the last 216 in OBJ VRAM below `0x06013600`). The 3D gaps are never touched (section 6b) |
| palette | `0x05000000` | 512 B | BG + OBJ palettes = `doomo_palette` |
| flash | `0x0E000000` | 128 KB in 2 banks | saves |

Display: Mode 4 (240x160, 8 bpp) with two pages flipped in vblank; an
overworld frame may instead show Mode 0 (a world BG and a canvas BG,
section 6b).
Interrupts: VBlank only (frame counter + audio mixer). Timer 0 drives the
DirectSound FIFO, DMA 1 feeds it, timers 2+3 cascade into a free-running
32-bit cycle counter (`gba_cycles()`, used for profiling). DMA 3 does block
copies/fills.

The `.mailbox` section (the first 80 bytes of EWRAM, `GbaMailbox` in
`gba_plat.h`) holds `{ "DMGB", logic ticks, drawn frames, fps*10 }`, the
harness command words (cmd, arg, result, cycles), the work counters of
`fps`, the 20-byte name argument, (G1) `hold_at` and `draw_all` for
the harness's `sync on` and `vhash-seq` (section 9), and (CL4) `test_flags`
at +72, which `plat_test_flags()` returns (0 on a real cartridge: the boot
code clears it; the harness writes `PLAT_TEST_NO_TIPS` once the ROM is up,
so the first-time tip cards never eat a script's presses, or 0 after a
script's `tips on`). 76 of the 80 bytes are used. The test harness reads
it to count logic ticks and frame rates and posts its commands there.

### RAM usage (measured, `tools/memreport.py`)

Every build prints this report; the linker script `ASSERT`s the limits.
Game ROM (`build/doomogachi.gba`) with every core module linked, after
H10 (the autopilot's BFS in the arena, below; measured 2026-11-01 on
`091aa2b` + H10, after G1). The shared ledger at the end of this section
has the figure every later package must start from.

```
ROM   3,669,044 bytes
IWRAM    24,832 / 32,768  (code+data 20,964, bss 3,868)  7,168 bytes left for the main stack
  since G4: resident code+data 10,580 + overlay slot 10,384 (3D group 10,384, 2D group 0)
  flash routines: 1,092 bytes, copied onto the stack while saving
EWRAM   248,528 / 262,144 (.data 544, .bss 247,904)     13,616 bytes free
  109,524  doomo_town      core (town.o)
   32,780  doomo_map       core (map.o, the live map)
   26,992  gba_arena       platform + core: the arena (bigbuf.c, below)
   18,432  pool            core (portrait.o)
    7,084  sim_s           core (sim.o)
    6,144  doomo_actors    core (actor.o)
    5,352  doomo_song_book core (song_book.o, saved)
    4,480  pcv             core (portrait_gfx.o)
    2,560  sc_pool         core (ui_raster.o: the UI shape cache)
    2,048  ul_by_id        core (unlocks.o)
    1,984  dq              core (ui_dialog.o)
    1,856  studio          core (studio.o)
```

| | before G0 (`9d4d915`) | after G0 |
|---|---:|---:|
| EWRAM free | 4,872 B | **9,952 B** (+5,080) |
| main stack (IWRAM) | 6,320 B | **7,412 B** (+1,092) |
| main stack high-water (harness) | 1,944 B | 1,944 B; 2,520 B during a save |
| fps (every scene of the G0 tour, below) | | unchanged |

**The arena** (`src/bigbuf.c`, `gba_plat.h`). Until G0 the core's scene
scratch (12 KB, `scene.h`), the platform's `gba_big` (17 KB: the overworld
tile cache, the raycaster's buffers, the house, the save window) and the
core's per-frame billboard list (2.4 KB) were three blocks, 32,096 B. They
are never all full at once, so on the GBA they are ONE block of 26,992 B
(`scene_scratch.c` hands out its bottom; the size is set by a save beside
the largest claim: 12,288 + the codec's 14,592 + a 112 B window):

| arena bytes | user |
|---|---|
| `[0, claim)` | the scene scratch: `scene_scratch(owner, size)`, size <= 12,288 |
| `[24,592 - region, 24,592)` | the platform owner that claimed it last (`gba_big_claim()`): the raycaster's 11,840 B (clip checkpoints 6,720, roof table 4,096, sprite order 1,024; it fits beside the largest claim, combat's 12 KB of weapon views; in an update the bottom 4,096 B of the clip checkpoints are the autopilot's BFS, H10 below), the overworld's tile cache 17,152 B (beside the story overworld's 6,472 B claim; beside a claim over 7,440 B it uses only its upper 16 sets), the house's 17,200 B (H8: +328 B for the lamp pools' table; beside its own 2,828 B, a claim up to 7,392 B) |
| `[24,592, 26,992)` | `doomo_frame_bb`: filled and read inside a draw |
| `[claim, 26,992)` | `plat_save_scratch()` (saves run in an update, never during a draw): 14,704 B beside the largest claim, 1 KB more than the codec needs beside the island's 11,312 B |

A platform owner's region is a cache: it is rebuilt when another owner or
a save took the memory, and (overworld, house) after a new scratch claim
(`scene_scratch_gen()`): the raycaster's region never overlaps a claim, so
a claim costs it nothing. The regions have symbols of their own
(`gba_r3d`, `gba_ow`, `gba_room`): with `gba_arena + offset` GCC kept the
arena base in a register and could not fold the offsets into THUMB loads
(the house's sort was a third slower), and the overworld's per-call state
is one struct (`OwLit`), so the half-cache flag costs no extra load.
Measured with the G0 fps tour (libmgba harness, 13 scenes + the house
script): every scene's work per frame is identical to `9d4d915` within
0.1 ms (combat walk 71.5 -> 71.6, house plain 9.9 -> 10.0 ms), screenshots
identical.

IWRAM: the flash chip routines (`flash_ram.c`, section 8) moved from IWRAM
to a copy on the stack while saving: +1,092 B for the main stack.

### IWRAM code overlay (G4, `src/iwram_ovl.c`)

IWRAM is code + data + `.iwram_bss` + a main stack of at least 6 KB
(`gba.ld` `ASSERT`), which left about 1 KB for new ARM loops. The
raycaster's ARM code is 10.4 KB but runs only inside `plat_view3d()`; the
tile-mode 2D loops (G5's overlay canvas) will run only in tile mode. So
they share ONE slot:

```
0x03000000  resident .iwram   10,580 B  crt0's IRQ handler, div.s, mem.s,
                                        video loops, ow loops, portrait,
                                        irq.iwram.c (mixer), video.iwram.c
0x03002954  overlay slot      10,384 B  ONE of:
              .ovl_3d  10,384 B  r3d.iwram.c code + const data, r3d_loops.s
              .ovl_2d   8,592 B  section .iwram_2d (G5's canvas loops, G6's
                                 shadow rows); its tail (1,792 B) holds
                                 ow_obj.c's tables while it is in
              .ovl_room 3,648 B  (H8) section .iwram_room: the dream
                                 house's lamp-pool rows and LUT copies,
                                 loaded by plat_room() (H9: 3,248 B)
              .ovl_ui     388 B  (SP4) section .iwram_ui: the bitmap
                                 scenes' loops (the pet LCD's dot expand
                                 and egg rows, src/dots.c), loaded by
                                 plat_dots() / plat_hshapes()
0x030051e4  .iwram_bss         3,868 B  (r3d's .bss stays resident)
0x03006100  main stack         7,168 B  (>= 6,144 B with the largest group in)
```

Since then (ledger below): resident code+data 10,928 B after G5 (+228 B
routing) and G2 (+120 B `ow_spr_rows`), `.iwram_bss` 4,080 B, the 2D group
8,224 B: 6,608 B for the main stack with the 3D group in.

* `gba.ld`: an `OVERLAY ... NOCROSSREFS` of `.ovl_3d` and `.ovl_2d` right
  after `.iwram`: both linked at the same IWRAM address, stored one after
  the other in ROM (the 3D group at `__iwram_ovl_3d_lma`), the slot as big
  as the larger group. `crt0.s` copies only `.iwram`, so neither group
  is in IWRAM after boot. `NOCROSSREFS` makes any reference from one group
  into the other a link error. `.data` / `.bss` never go in a group
  (a swap would lose them): `r3f`, `r3d_texc`, the fade table and the other
  raycaster state stay resident in `.iwram_bss`.
* `iwram_ovl_use(OVL_3D | OVL_2D)` (`iwram_ovl.h`): a compare when the
  group is already in, else one DMA 3 copy from ROM: the 3D group takes
  13,121 cycles (0.78 ms), once per mode change. `plat_view3d()` calls it
  at its top (after the no-draw early return); G5's tile-mode entry calls
  it with `OVL_2D`. Rules: call it from each mode's entry point every time
  (so a 3D frame inside a tile-mode scene reloads 3D, and the next tile
  frame reloads 2D), never from an IRQ handler (it halts with a log line
  if it finds itself on the IRQ stack) and never from code inside the
  slot; IRQ handlers never call slot code (`irq.iwram.c` is resident).
  Its state is one byte of `.bss` (it fits the old `.bss` padding: EWRAM
  unchanged).
* `IWRAM_2D_CODE` (`iwram_ovl.h`) puts a single ARM function in the 2D
  group (like `IWRAM_CODE` for resident code); hand-written loops use
  `.section .iwram_2d, "ax", %progbits`.
* `tools/memreport.py` prints the slot, both groups and their free bytes,
  and fails the build if the main stack is under 6,144 B with the largest
  group in (`gba.ld` asserts the same).
* The harness profiler (`profile N` with `--nm`) maps a PC to the nearest
  symbol below it: once the 2D group has code, both groups' symbols share
  the slot's addresses, so read slot samples knowing which mode ran.
* Room for the 2D group: the whole slot (10,384 B) plus the 1,024 B the
  stack has over 6 KB = 11,408 B before the 6 KB rule breaks. A 2D group
  bigger than the 3D group grows the slot and takes the difference from
  the stack.
* Test: the engine-test ROM stands its overworld view in for a tile-mode
  scene. Each of its frames calls `iwram_ovl_use(OVL_2D)` and runs a 12 B
  probe from the 2D group (`ET ovl: 2D group ok`), and the next map
  (`core_vape_cellar`) loads the 3D group back (`ET ovl: 3D group back
  after 2D`; `test-et` expects both lines and shoots
  `et17_core_after_2d_group`). In that ROM a load fills the rest of the
  slot with undefined instructions, so a call into a group that is not
  loaded traps instead of running stale code.

Measured (libmgba, `7dcb273` against `7dcb273` + G4): ROM +196 B, EWRAM
13,616 B free (unchanged), main stack 7,168 B (unchanged). `make test-speed
SPEED_BASE=` with the base's log: all 15 scenes frame-exact (30 frames
each), every fps and work figure the same (combat first person 84.7 ->
84.7 ms, third person 84.3 -> 84.4 ms). Engine test: the 16 tour
screenshots byte-identical to the base, and `vhash-seq 400` from tick 992
(overworld with the 2D group in, then the core map with the 3D group
reloaded at tick 1023) gives the same 400 frames as the base (sequence
`02521a25`). Per-phase `r3d` times move by 1-2 us (the ROM code after
`iwram_ovl.c` shifted; the 3D group's IWRAM timing is unchanged).

How EWRAM got here:

| state | EWRAM free | what changed |
|-------|-----------:|--------------|
| foundation + platforms | 19.4 KB | `gba_big` was the 88 KB save scratch (`DOOMO_SAVE_SCRATCH_MIN`) |
| streaming saves (perf pass) | ~90 KB | `gba_big` 88 KB -> 17 KB: saves stream through it (section 8) |
| life + action modules landed | 0.3 KB | live map 32.8 KB, weld view 14.8, sim 7.1, actors 6.8, pet 5.3, combat 4.9, portrait growth, ... |
| save codec without static buffers | 7.0 KB | `save.o` 7,022 -> 196 bytes: its LZ window / match heads now live in the scratch (ARCHITECTURE.md) |
| UI rasteriser tables `const` | 8.1 KB | corner / circle / band tables of `ui_raster.c` moved to ROM (1.1 KB) |
| colormap / tint map in ROM | 13.6 KB | `doomo_colormap` / `doomo_tintmap` are pointers to the generated `const` tables (palette.h); only the no-art fallback builds RAM copies (5.6 KB) |
| smaller UI shape cache | 15.2 KB | `sc_pool` 1,024 -> 640 rects, 48 -> 40 entries (1.7 KB); the UI gallery / dialog fps are unchanged |
| story, house, side missions, music (S1-S5, H1-H4, MU1) | 4.8 KB | `9d4d915` |
| G0: the arena | 9.7 KB | scene scratch + `gba_big` + billboards in one 26,992 B block (-5,104 B) |
| measured at `959acc8` (2026-11-01) | 9,536 B | modules landed since G0 (-416 B) |
| G1: speed tour | 9,520 B | harness mailbox 64 -> 80 B (`hold_at`, `draw_all`; section 9) |
| H10: the autopilot's BFS in the arena | **13,616 B** | `combat_bot.c`'s 4,096 B work area is the raycaster's clip checkpoints during the update (below) |

The engine-test ROM (no game scenes; measured with the game ROM above):
ROM 1,152,172 bytes, IWRAM 19,636 (12.1 KB for the stack), EWRAM 178,840
(81.4 KB free).

**H10: the autopilot's BFS borrows the clip checkpoints.** The debug
autopilot (`core/src/combat_bot.c`: demo mode, "Watch demo" on the level
select, and the core tests) kept a 4,096 B BFS work area in `.bss`: a
direction nibble and a target bit per map cell (64 x 64) and a 768-cell
queue. It holds data only inside one `plan()` call, which runs in an
update (`combat_tick`). The raycaster's clip checkpoints (6,720 B at the
bottom of its arena region) hold data only inside `plat_view3d()`, a
draw. So on the GBA the BFS works in `gba_bot_work`, the clip
checkpoints' first 4,096 B (`GBA_BIG_BOT`, `gba_plat.h`; a symbol of its
own like `gba_r3d`, so the BFS addresses it exactly as it did its
statics), and `plan()` first calls `gba_bot_claim()` (`bigbuf.c`), which
claims the region as the raycaster: a no-op in combat, where the
raycaster already owns it; any other owner rebuilds its cache, as after
any claim. `bigbuf.c` asserts that the work area stays below the roof
table, which is a cache that must survive; `combat_bot.c` asserts that
its three arrays add up to exactly 4,096 B and `bigbuf.c` pins
`GBA_BIG_BOT` to the same size. The raycaster's region clears the
largest scene scratch claim (asserted), so the BFS never touches the
weapon views. Native and PS1 keep the three statics: the PS1's
`ovl_plan.py` BORROW lends their sections to the house group by name,
and both compile to the same code as before (identical disassembly; the
PS1 image ends at the same address).
Measured (libmgba, `959acc8` against `959acc8` + H10, `plat_entropy`
pinned with `seed 7`): EWRAM 9,536 -> 13,632 B free, ROM +80 B, IWRAM
unchanged. The scout fps tour (title, 8 overworld scenes, combat first /
third person, concert, house, options, pet): every scene's fps and work
per drawn tick identical to 0.1 ms and every screenshot byte-identical;
600 ticks of the demo: the same fps (6.4), work per drawn tick 122.5 ->
121.9 ms (which ticks get drawn shifts), screenshot byte-identical. A
whole demo of the Vape Cellar (6,420 ticks: 17/17 demons, the exit, the
results screen): the results screen (time 3:22, score 55, rank B)
byte-identical in all 14 frames shot, kills, HP and ammo the same at
every checkpoint, work per drawn tick within 2 ms per segment (which
ticks get drawn shifts; 3 of 10 mid-run shots differ in the weapon bob
or the haze phase only), main-stack high-water 2,056 B both. `smoke.txt`
(`make test-game`) now plays that demo to the end: all 17 demons down,
back at the level select. Rebased onto G1 (`091aa2b`, whose mailbox is
16 B bigger): EWRAM 9,520 -> 13,616 B free, ROM +80 B, IWRAM unchanged,
and `make test-speed SPEED_BASE=` (G1's tour, `091aa2b` as the base):
all 15 scenes frame-exact (30 frames each) with the same fps and work.

Levers left for the >= 24 KB goal (task #77), none of them fps-free or
G0's: the customisation package's P0 shrinks the resident record 96 -> 76
B (-20,020 B, docs/design/customization/SPEC.md section 2.1, CF-1); the
portrait cache 48 -> 36 blocks (-5,040 B) costs fps (G0 tour: dialogue
10.6 -> 8.4 fps; 42 blocks: breach third person 100.7 -> 103.0 ms), so it
stays at 48. If the HOME state needs more room later: keep the two saved
blueprint rooms (500 B) and the photo recipes (128 B) out of `HomeState`
on the GBA and stream them from flash when their menus open, or shrink
`sc_pool` (fps cost, section 4).

### EWRAM ledger (shared; every package that changes GBA RAM adds a row)

Packages that land on the shared branch in parallel each assumed the
headroom the others use. This ledger is the one place that adds them up:
when a package changes EWRAM (or IWRAM) it appends a row in merge order
with the `memreport` lines of the merged tree, and gates are checked
against the LAST row, not against a figure from an older base.

| # | package (merge order) | base | EWRAM free before | after | change | IWRAM stack | notes |
|---|---|---|---:|---:|---:|---:|---|
| 0 | baseline | `959acc8` | | 9,536 B | | 7,168 B | `docs/GBA.md` still said 9,952 (G0) |
| 1 | G1: speed tour | `959acc8` | 9,536 B | 9,520 B | -16 B | 7,168 B | harness mailbox 64 -> 80 B |
| 2 | H10: autopilot BFS in the arena | `091aa2b` | 9,520 B | 13,616 B | +4,096 B | 7,168 B | ROM +80 B; speed tour frame-exact, fps unchanged (above) |
| 3 | H6: furniture animation frames, prop art | `ffbc039` | 13,616 B | 13,616 B | 0 | 7,168 B | ROM 3,669,044 -> 3,675,732 B (iso sprites 447,309 -> 453,094 B); room parity and house fps unchanged |
| 4 | G4: IWRAM code overlay | `7dcb273` | 13,616 B | 13,616 B | 0 | 7,168 B | ROM +196 B; IWRAM resident 10,580 B + overlay slot 10,384 B (3D group; 2D group 0 B, up to 11,408 B fits the 6 KB rule); speed tour frame-exact |
| 5 | H1: room-shell parity frames | `738261b` | 13,616 B | 13,616 B | 0 | 7,168 B | no RAM (the frames build on the stack and in the arena's harness tail, as before); ROM +996 B (`room.o` text 17,786 -> 18,782 B: the shared frame table `core/tests/room_shells.h` and its harness hook); house fps unchanged |
| 6 | L1: N-language lookup (state + 64-entry cache, below) | `883cf3b` | 13,616 B | 13,088 B | -528 B | 7,168 B | ROM 3,681,980 -> 3,689,948 B (+7,968: one LNG2 table per language, Spanish 111,516 B, was four tables of 104,476 B); Options in Spanish 28.2 -> 25.8 ms per drawn tick |
| 7 | G5: tile-mode overworld (Mode 0 world + canvas) | `f010771` | 13,088 B | **13,088 B** | 0 | 6,728 B | ROM 3,689,948 -> 3,710,784 B (+20,836); IWRAM resident +228 B (routing in the 2D entry points), `.iwram_bss` +212 B (`cv`, the canvas state); 2D group 8,224 B in the slot (3D group still the larger); the tile metadata lives in the lower half of the overworld's arena region; speed tour frame-exact (16 scenes) |
| 8 | HART: roofs, redrawn furniture | `3706744` | 13,088 B | 13,088 B | 0 | 6,728 B | no EWRAM / IWRAM: the roof's tables (up to 5 KB) live in the two 2.5 KB VRAM gaps of the mode 4 pages, which the raycaster refills (`r3d_invalidate()`); the house region stays 16,872 B. ROM 3,710,784 -> 3,721,784 B (+11,000: iso sprites 453,094 -> 455,050 B, roof code in `room_ref.c` / `room.c`); fps: modal 20.0 -> 18.8 (gate 18), rotate 25.4 -> 23.2 (20), steady 29.5, cellar 26.2, defend 12.2 (floor 11) |
| 9 | C1: show canon (turkey Mayor, animatronic Bonejangles, "Needs salt") | `27de086` | 13,088 B | **13,048 B** | -40 B | 6,728 B | `portrait_turkey.c`'s layer-group state (32 B `.bss`); ROM ROMFIG (the turkey renderer, the animatronic parts, 6 creator presets); IWRAM unchanged |
| 10 | H4: themed door / window fittings, the designed Towers 7B and Pits flat | `H4` | 13,048 B | **13,048 B** | 0 | 6,728 B | ROM -> 3,774,396 B (about +40.8 KB: 19 pieces in the iso sprites); the Walls panel's skin state is 4 B of `HomeScn` (scene scratch); room parity (the Living Room) and house fps unchanged |
| 11 | G2: overworld quick wins (Mode 4), the tile window retuned | `d5181cb` | 13,048 B | 13,008 B | -40 B | 6,608 B | `owf` pixel classes + 2 tile-cache counters; IWRAM resident +120 B (`ow_spr_rows` in, the per-pixel C blit out), so the overlay slot's largest group may now grow by 464 B (to 10,848 B) within the 6 KB stack rule; ROM 3,774,396 -> 3,779,208 B (+4,812, ~3 KB of it the `test-ow` self-test); main stack high-water over the tour 3,376 B (2 KB table cache on `plat_overworld`'s stack; G5's canvas budget must leave room for it); `CV_TILES_WIN` 250 -> 64 (section 6b); speed tour frame-exact (16 scenes) |
| 12 | G6: overworld billboards as OBJs | `65209c0` | 13,008 B | **12,952 B** | -56 B | 6,608 B | ROM 3,779,208 -> 3,787,548 B (+8,340); the block table and the frame's billboards (1,700 B) live in the IWRAM overlay slot's tail past the 2D group (asserted >= 1,712 B in `gba.ld`), the OAM entries in a 896 B buffer on `video_flip`'s stack (main-stack high-water 3,704 B with tile frames forced); 2D group 8,224 -> 8,592 B (still below the 3D group); speed tour frame-exact (16 scenes) |
| 13 | H5: Garden / Park Plot lips, door backdrop, front-edge fences | `54f2983` | 12,952 B | **12,952 B** | 0 | 6,608 B | no EWRAM / IWRAM: `RG` (the frame geometry, on the stack) +26 B for the backdrop and lip colours; ROM 3,779,208 -> 3,782,252 B on G2 (+3,044: lip / backdrop rows, front-edge items, the shared helpers, the frame table), 3,787,548 -> 3,790,592 B after G6 (measured); room parity 46..50 required, house fps unchanged (home_plain 30.0, steady 29.5 drawn) |
| 14 | G7: retained panels, "3D: Faster / Better" | `17d385b` | 12,952 B | **12,408 B** | -544 B | 6,308 B | the panel table and the 80-rect pool (`panel.c`, 480 B), `ui_dialog.c`'s page-length cache, the panel / pacing state; IWRAM resident +300 B (`pn_span`, `r3d_up2`, the `plat_rect` panel test); ROM 3,790,592 -> 3,798,164 B (+7,572); speed tour and the 132-scene story sweep frame-exact (section 4b) |
| 15 | H8: lamp pools, glow pixels, night windows | `1e8a97b` | 12,408 B | **12,408 B** | 0 | 6,308 B | no EWRAM / IWRAM resident: the house's arena region 16,872 -> 17,200 B (the lamp-pool table `RoomLight`, 316 B, and the walls' 16-colour palette in `RBig`, which may now be 15,808 B), so a claim beside the house may be 7,392 B (the house scene's is 2,828 B); a third IWRAM overlay group, the room group (3,648 B of ARM, the slot stays the 3D group's 10,384 B); ROM 3,790,592 -> 3,811,936 B on H5 (+21,344: iso sprites 489,859 -> 503,183 B with the glow / pane class lists, `room.o` text +6,494 B, `room_ref.o` +2,208 B), 3,798,164 -> 3,819,508 B after G7 (measured, the same +21,344); room parity 4, 34, 36, 40 and 53..57 required on every path; house fps: plain 30.0, steady 29.2, modal 18.3-18.8 (gate 18), rotate 24.1, cellar 26.2 with 4 lamp pools (gate 24), defend 12.1 (floor 11) |
| 16 | H9: back facings for every piece | `226179f` | 12,408 B | **12,408 B** | 0 | 6,308 B | no EWRAM / IWRAM resident; the room overlay group 3,648 -> 3,248 B (the mirrored run copies are gone: nothing is drawn flipped). ROM 3,819,508 -> 4,201,300 B (+381,792: iso sprites 503,183 -> 878,496 B, 1,744 facing records instead of 872; 209 facings share an earlier one's bytes), so the padded ROM file is 8 MB instead of 4 MB (the cartridge map is 32 MB; the user approved about +450 KB, DECISIONS). Room parity: golden lines 1-3, 6-8, 10-12, 22, 24, 25, 27, 28, 30-35, 39-41, 45-53, 55-57 regenerated (turned views, fenced front edges), every required line passes on every path; house fps: plain 30.0, steady 29.5 (29.2), modal 19.0 (18.8), rotate 24.7 (24.1), cellar 26.3 (26.2), defend 12.6 (12.1); speed tour frame-exact against `226179f` (16 scenes) |
| 17 | LS0: saved life stage + both-direction romance gate | `d642736` | 12,408 B | **12,408 B** | 0 | 6,308 B | no EWRAM / IWRAM: the stage lives in bits 4..6 of the resident record's `romance` byte (`DoomoResident` stays 96 B, `doomo_town` unchanged); ROM 4,201,244 -> 4,203,444 B (+2,200, measured on `d642736` after H9 and the 32 MB cartridge: the gate, the sweep, the version-1 save migration, the creator's Age row); `test-coresave` passes with the version-2 stream (worst-case free-play island 59,204 -> 60,244 B native, slot 1 cap 90,112 B) |
| 18 | K0: shared registry (save chunks 7 -> 12 slots, 6 placeholder scenes, `plat_ext.h`, `life_contract.h`) | `ae9d159` | 12,408 B | **12,384 B** | -24 B | 6,308 B | `save_budget.c`'s per-slot snapshot keeps one 16-bit size per registry slot: `snap` 48 -> 72 B (the plan's "0 B" missed it); the five new chunks (LIFE, PLAY, ENDS, OPT2, PROF) are weak NULL until LS1 / PA1 / E1 / U0 / MP0 (nothing written, save files byte-identical); the 6 placeholder scenes are `const` (ROM); the `plat_ext.h` defaults are gc'd until called. ROM 4,203,444 -> 4,203,604 B (+160, measured against LS0's tree `a29e375` built the same way; +160 on `d642736` too); IWRAM and the overlay slot unchanged |
| 19 | H2: room.c shell patterns, ceiling ramps, tints, skies | `16b6929` | 12,384 B | **12,384 B** | 0 | 6,308 B | no EWRAM / IWRAM: `RBig` unchanged, the room overlay group unchanged (3,248 B); `RG` (on the stack) +16 B, `floor_row_pat` a 248 B row buffer on the stack (as `floor_row_lit`); `.bss` 34 B. ROM 4,203,604 -> 4,206,996 B (+3,392: `room.o` text 24,632 -> 27,986 B). Room parity: golden lines 5..57 all required (the 32 `xfail` checks flipped), plus 15 new dirty-rect / UI-restore checks; house fps: plain 30.0 (30.0), steady 29.5 (29.5), modal 18.5 (19.0, gate 18), rotate 24.8 (24.7), cellar 26.2 (26.3; its herringbone floor now drawn), defend 12.6 (12.6) |
| 20 | LS1: news as 8 B records, the `LIFE` chunk | after `16b6929` (measured on the wave-1 tree; H2 changes no EWRAM) | 12,384 B | **13,920 B** | +1,536 B | 6,308 B | measured on the wave-1 tree (12,384 B: K0's weak tables cost 24 B against row 17). `sim_s` 7,084 -> 5,032 B (the 32 x 64 B feed is gone); the feed is now `news_s` in `sim_events.c` (388 B: 32 x 8 B records + 2 x 64 B free-text lines) plus `sim_news()`'s two rotating 64 B buffers (128 B). The plan's +1,792 B assumed story lines stored as text ids; they stay in the 2-line pool (a text id cannot be decoded at draw time on the PS1 without a CD read that evicts the side pack), so -256 B against the plan: about 488 B of the plan's 744 B slack after H11 remains. ROM 4,203,604 -> 4,205,688 B (+2,084: the template table, the formatter, the LIFE codec); news screen (life tour) 20.0 fps, work 38.9 / 41.1 ms (was 20.1, 38.3 / 40.5: formatting on draw); `test` and `test-coresave` pass |
| 21 | E0: endings / content pack / VM contracts (`ending.h`, `pack.h`, `JMAT`, `SHOW`, `TXF_RAW` user packs) | `2526e58` | 13,920 B | **13,856 B** | -64 B | 6,308 B | `txt.c`'s user pack table (16 pointers for text packs 112..127, `txt_user_set`): the plan's -64 B exactly; the ending / pack / `opt_mature` / `mature_adult_ok` weak defaults have no `.bss` and are gc'd until called; ROM 4,204,164 -> 4,204,352 B (+188: the JMAT rule, the raw-string branch in `txt_get`, `txt_user_set`; measured against `d81b95e` built the same way); IWRAM and the overlay slot unchanged; `make -C gba test` green (only the pre-existing room-parity xfails) |
| 22 | PA0: play-as contract (`playas.h`, weak defaults), the save header's byte 47 | `16b6929` | 12,384 B | **12,368 B** | -16 B | 6,308 B | `DoomoSaveInfo` gains `flags` (header byte 47, `PLAYAS_HF_*`): 32 -> 36 B, and the title (`T`) and the save / load screen (`L`) each keep two of them in `.bss` (the plan's "0 B" missed these copies); the weak `playas_*` getters are gc'd until called, only `playas_profile_flags()` is linked (save.c). ROM 4,203,604 -> 4,203,628 B (+24); IWRAM and the overlay slot unchanged; save files byte-identical (byte 47 stays 0 with the weak default) |
| 23 | CRA: creator part catalog, many-part drawing (slot hooks, macro ops), age gate (CR0/CR1/CR2/CR12) | `b080562` | 3,540 B | **3,540 B** | 0 | 6,356 B | measured on `b080562` (the rename) + CRA, and on `4851147` + CRA (3,556 B before and after) (rows 23+ continue from the tree's real figure: the rows after 22 were not ledgered, see CREATOR_PLAN CR0). No EWRAM / IWRAM: the catalog, the age table, the script registry (`doomo_part_minv` 128 B) and the 15 family parts are `const` in ROM; the tools-only shape mode has no variable on the GBA (`p_shape` is a 0 there); the PS1 part arena is not built for the GBA (it reads scripts raw from ROM). ROM 4,301,668 -> 4,314,712 B (+13,044; on `4851147` 4,299,852 -> 4,312,888) |
| 24 | CL1: toast kinds, lanes, scene-change drop, unlock news (clarity C1 + C5) | `4114eb7` | 3,532 B | **3,468 B** | -64 B | 6,356 B | "before" is the tree's real figure on `4114eb7` (CL2 landed after row 23 without a row: 3,540 -> 3,532 B, -8 B); the same figures after rebasing on `fef1ccc` (Talk T3 / T4 change no GBA RAM or ROM). `ui.c`'s toast state: each queued line's kind and post tick, this frame's lane, the last drawn rect, the per-kind counters, and the unlock news (count, timers and two pointers to the first unlock's name and kind word in the ROM tables; the line is written when it is told, so no 40 B copy), plus the story HUD band's rect and lane tick (`overworld_fx.c`, 16 B). ROM 4,317,416 -> 4,320,012 B (+2,596); IWRAM resident and the overlay slot unchanged; `make -C gba test` green |
| 25 | CL4: first-time tip cards (`tips.c`), the Field Guide (`lib_help.c`), Tips option | `5bb55e7` | 3,468 B | **3,444 B** | -24 B | 6,356 B | measured on `5bb55e7` (CL1's last commit; 3,468 B = row 24) and that tree + CL4, built the same way. `tips.c` state 15 B (14 B `.bss` + 1 B `.data`: the card, its scene, the seen word, flags), `options_store.c` +1 B (the Tips value), alignment; the Field Guide's open page (1,404 B) is a new member of the library's scene-scratch union (`lib_int.h` `LibWingData.help`, smaller than the Almanac's), the island's `hub_tip` 2 B is in its scene scratch, the harness's `test_flags` word fits the 80 B mailbox (76 B used). The seen flags ride in the save's `OPT2` chunk (+4 B, version 2): the GBA keeps no config record. IWRAM unchanged (resident 11,176 B, slot 10,384 B, stack 6,356 B); ROM 4,320,012 -> 4,335,572 B (+15,560: the tip and Field Guide text, the card and book code). `make -C gba test-tips`: island hub with the island card up 20.7 drawn fps (work 29.7 ms), after it 27.2; a Field Guide page 20.0 (work 44.3 ms: the page's wrapped text is drawn every frame); both under the 30 fps target, open |
| 26 | CRB: creator picture grid, part icons, creator speed (CR6/CR7/CR9) | `696ffa6` | 3,444 B | **3,444 B** | 0 | 6,356 B | No EWRAM / IWRAM: the grid's state, the lock memo, the icon unpack buffer, the 3,840 B locked-part compose buffer, the shown / pending preview views and the compose cache live in `CrState` in the 12,288 B scene scratch (5,992 -> 11,296 B on the GBA and the PS1); the glint switch shares the toast's byte in `ui.c` (`ui_held`), `CR_CALM` is a constant on the GBA, the solid-panel flag is a spare bit of `Pn.flags`; the 351 raw icons (140,400 B) and the grid / slicing code are ROM; the creator's retained panels reuse the overworld HUD's and island HUD's panel slots (`PANEL_COUNT` stays 8). ROM 4,335,572 -> 4,505,568 B (+169,996: icons 140 KB, grid / help / panels / slicing ~29 KB; measured on `696ffa6` and on CRB rebased onto it). Creator (profile-creator): idle 12.7 -> 30.0 fps, rows 12.9 -> 26.2, grid 7.6 -> 21.1, a value held 8.6 -> 20.5; `make -C gba test`, `test-speed` and `test-creator` pass, and all 16 speed-tour scenes' vhash-seq equal those of `696ffa6` |
| 27 | CL3: one prompt bar (C3), the pet screen's bar (C14), workshop / studio / house legends (C15) | `4114eb7` | 3,532 B | **3,188 B** | -344 B | 6,356 B | measured on `4114eb7` (the clarity CL2 tree) built the same way, before and after CL3 (on `b080562`: 3,540 -> 3,196 B). `pmemo` 168 B (`ui.c`: the last bar's key, cut flag and text, so the GBA builds nothing while a screen shows the same bar; `ui_hint`'s 160 B line is on the stack), the `unlock_find` memo `ul_fc` 96 B, `PANEL_PROMPT` in the panel table (`pn` 160 -> 180 B; the shown mask 8 -> 16 bits), and the rest small caches (the hub's NEWS badge text and its pad / language, the news ticker's line width, the pet's per-tick geometry, the bar's frame). The house's dots caption is a raw unlock bit (`HUL_RAW_DOTS`, in the save's unlock bits) and a `const` timing, so 0 B. IWRAM resident and the overlay slot unchanged (main stack 6,356 B). ROM 4,317,416 -> 4,325,324 B (+7,908: the bar builder and its tests' strings, the pad name table, the converted screens) |
| 28 | CL1 1.6f: the purse flashes on a money change | `9c6b8c3` | 3,092 B | **3,084 B** | -8 B | 6,356 B | "after" measured on `9c6b8c3` + this change (ROM 4,511,992 B); the change itself measured on `38a362d`: 3,444 -> 3,436 B, ROM +272 B, so `9c6b8c3` alone is 3,092 B (row 27's 3,188 B was measured on `4114eb7`). `fp_common.c` keeps the last money seen, two 16-bit ticks and the flash state (9 B, 8 B packed); the hub keeps no frame while the purse blinks (32 ticks after a change). `make -C gba test` passes (on `38a362d` + this) |
| 29 | SP6: concert loops in the IWRAM UI group (scale-2 images, word checkers, beams) | `7729ada` | 3,540 B | **3,540 B** | 0 | 6,356 B | no EWRAM, no resident IWRAM: `vid_blit2_arm`, its rows, `vid_checker_ui` and `vid_beam_ui` are 1,868 B of the overlay slot's UI group (SP4's group; the slot stays the 3D group's 10,384 B); ROM .text +3,056 B, .rodata +36 B; speed tour frame-exact (16 scenes) |
| 30 | SP5: held dialogue backdrop, loading fades, governor resume | `87271d8` | 3,540 B | **3,468 B** | -72 B | 6,296 B | measured on `87271d8` (CRA, row 23, changed no EWRAM); the band's state 14 B (`hold.c`), `gba_big_epoch` 4 B, the dialogue hold's state in `overworld.c` 19 B, `ui_dialog.c` 5 B, `scene.c` 4 B, the loading fade 9 B (`loadfade.c`, `gba_vbl_hook`), the red map's governor budget 12 B; the band itself borrows the arena (the overworld's lit-tile cache) and needs no RAM of its own. IWRAM resident +60 B (the VBlank IRQ's hook call): main stack 6,356 -> 6,296 B (>= 6,144). ROM +~3 KB |
| 31 | SP7: the exorcism's kept backdrop and retained stage (`docs/EXORCISM_SPEED.md`) | `7729ada` | 3,540 B | **3,348 B** | -192 B | 6,356 B | `stage.c` (34 B: the pages' serials and overlay boxes), the altar's outline rects (100 B), `backdrop.c` / the scene's pass state (~58 B); the stage's records and the true-name cache (~1.5 KB) live in the exorcism's scene scratch. IWRAM resident unchanged (11,176 B); the overlay's room group 3,248 -> 3,588 B (`stage_rows`, the partial-row restore; the slot is sized by the 3D group). ROM 4,280,388 -> 6,593,468 B (+2,266,084: the 59 baked church backdrops, `build/gen/backdrops.bin`; the rest code). Exorcism frames identical to `7729ada` (`vhash-seq` of every phase) |
| 32 | SP8: Combat detail (governor, held pace, catch-up ticks), HUD badges as panels, faster `r3d_up2`, ARM 64-bit helpers | `950c9bd` | 2,404 B | **2,332 B** | -72 B | 6,308 B | rebased onto the shared branch after rows 26-31: "after" measured on `950c9bd` + SP8 (2,332 B free, main stack 6,308 B, ROM 6,823,116 B), "before" is after + SP8's own -72 B / +12 B stack (the figures below were measured on `696ffa6` before the rebase). `.bss`: the resolution governor 12 B, the panel table +3 entries (+60 B: `PANEL_COMBAT_FACE/HEALTH/AMMO`; `panel.c`'s shown mask 16 bits). IWRAM: `__aeabi_lmul` and the 64-by-32 `__aeabi_ldivmod` path +124 B resident; `r3d_up2` (rewritten, +~80 B) moved from the resident section into the 3D overlay group, and `r3d_tint_pass` from the 3D group to `r3d.c` (ROM), so the slot is 10,384 -> 10,352 B and the main stack 6,356 -> **6,368 B**. The 3D group must stay at least 10,304 B (the 2D group's `ow_obj.c` tail, `BB_TAIL_BYTES` 1,712 B; the linker asserts it). resident 11,176 -> 11,196 B. Measured on `696ffa6` (row 25's tree) and that tree + SP8, built the same way. ROM 4,335,572 -> 4,336,900 B (+1,328) |
| 33 | S2-1: the modal hold (`ui_modal_hold`, docs: "Speed wave 2: S2-1" below) | `6c1d937` | 2,332 B | **2,292 B** | -40 B | 6,308 B | measured on `6c1d937` + S2-1 (ROM 6,826,460 B): the hold's state in `ui.c` (key, state, window rect, the toast band's rows: ~24 B), the library's detail signature (8 B), the studio's held flag and the fair title's tier (1 B each); no IWRAM, no buffer (the two Mode 4 pages are the copy; a toast's band goes to `plat_strip`'s page gaps). PS1: compiled out (`ui.h`), resident and overlay slot byte-identical (66 KB below the stack top with the boot FMV, the same as without S2-1) |
| 34 | S2-2: the 3D view held under a card (`viewhold.c`, docs: "Speed wave 2: S2-2" below) | `af4eef9` | 2,292 B | **2,268 B** | -24 B | 6,308 B | measured on `af4eef9` + S2-2: the held view's state in `viewhold.c` (key, rect, rows per area, options, shade level: 20 B) and the level select's held flag (1 B, padded); the copy itself lives in VRAM that a frame without a 3D view does not use (OBJ VRAM + the two Mode 4 page gaps), no EWRAM buffer; IWRAM resident and the main stack unchanged, the pack / unpack loops in the overlay's UI group (2,720 B, which the 3D group's 10,352 B slot holds). PS1: the hold is not built there (`combat_int.h`, `levels_select.c`), resident RAM 96 B smaller than `af4eef9` with the boot FMV (66 KB below the stack top): the column-window text cache (+192 B) paid for by `text_emit` at `-Os` (it runs on cache misses only) |
| 35 | S2-3: the Prize Wheel (tables in ROM, the held frame; docs: "Speed wave 2: S2-3" below) | `8c950fa` | 2,276 B | **2,276 B** | 0 B | 6,308 B | the held tick's state (the last full frame's tick, line, face, the POWER bar's flags: 14 B) is in the minigame arena (`MG_ARENA_BYTES`, claimed by the scene); the tables (`core/gen/mg_wheel_tab.c`: the atan octant 5.5 KB, the rims 3.6 KB, the pie rows 0.1 KB) are ROM; no IWRAM. PS1: the tables join the minigame overlay group (`ovl_plan.py`; 87 -> 96 KB, the slot is the house's), resident RAM byte-identical (66 KB below the stack top with the boot FMV) |
| 36 | S2-6: the Unlocks gallery's grid as a retained panel, the counted owned unlocks (docs: "Speed wave 2: S2-6" below) | `9c9fb45` | 2,276 B | **2,276 B** | 0 B | 6,308 B | measured on `9c9fb45` + S2-6: no new state in RAM (the panel borrows `PANEL_OW_OBJECTIVE`'s table entry, the last frame's key lives after the gallery's id list in the scene scratch, a tile's colours are memoised on the stack); IWRAM unchanged. PS1: the grid panel is not built (`UI_PANELS` 0) and the owned-count fast path is not either (`unlocks.c` is resident there): resident RAM 12 B smaller (`unlock_at` walks the lengths only), 66 KB below the stack top with the boot FMV |
| 37 | S2-8: the Field Guide's and the Almanac page's text as retained panels (docs: "Speed wave 2: S2-8" below) | `fc32672` | 2,276 B | **2,276 B** | 0 B | 6,308 B | measured on `fc32672` + S2-8: no new state in RAM (the panel borrows `PANEL_OW_OBJECTIVE`'s table entry; the Field Guide's preview scroll max is one byte in the wing's scene scratch, in the `help` struct's padding: `LibWingData` the same size); IWRAM unchanged; ROM 6,846,988 B (code only). PS1: nothing built (`UI_PANELS` 0), 66 KB below the stack top with the boot FMV |
| 38 | S2-7: the credits parade (one pose, sliced bodies, the body memo; docs: "Speed wave 2: S2-7" below) | `8816f24` | 2,276 B | **1,796 B** | -480 B | 6,308 B | the body look-hash memo (`portrait.c` `blh`) grows from 40 to 48 slots of 60 B on the GBA (its new `seen` byte sits in the old padding); no IWRAM. PS1: no data (memo stays 40), resident code +836 B (`portrait.c`: the body job path, until now GBA-only, and the memo's skip), 65 KB below the stack top with the boot FMV (was 66 KB) |
| 39 | S2-5: scaled images in the UI group, the Derby's racer pictures, the welding runs (docs: "Speed wave 2: S2-5" below) | `c0dc4ba` | 1,796 B | **1,796 B** | 0 B | 6,308 B | no resident EWRAM or IWRAM: `vid_blitn_arm` is in the overlay's UI group (2,720 -> 3,916 B, the slot stays the 3D group's 10,352 B); the Derby's six racer pictures (6 KB) and the weld seam's y table (640 B) live in their scenes' scratch claims; ROM 6,847,476 -> 6,850,520 B. PS1: the Derby path and `plat_ui_loops` are GBA-only, the weld runs are in the workshop overlay group; resident RAM unchanged, 65 KB below the stack top with the boot FMV |

| 40 | S2-4: the Fun Fair's kept playfield (docs: "Speed wave 2: S2-4" below) | `183f2e8` | 1,796 B | **1,788 B** | -8 B | 6,308 B | measured on `183f2e8` + S2-4: the kept-playfield mode and the key being baked in `mg.c` (5 B, padded to 8); IWRAM unchanged (no new ARM code: the restores use SP7's `stage_rows` in the room group); ROM 6.85 -> 8.00 MB (Whack's 30 baked pictures, 38,400 B each, in `backdrops.bin`). PS1: compiled out (`mg.h` macros, `ui_round_rect_inset` not built), 65 KB below the stack top with the boot FMV (`_end` unchanged by S2-4) |
| 41 | CR5a: the island hub's recorded lists in the arena (docs: "CR5a" below) | `4c0f369` | 1,788 B | **15,444 B** | +13,656 B | 6,308 B | `.bss` 259,460 -> 245,804 B: the 13 recorded rect lists of `fp_island_gfx.c` (land 640, patches 320, roads 160, glints 40, walkers 60, weather 48, deco variants 400 rects, `dv_tmp` 40; 1,715 rects, 13,720 B) now live at the top of the arena (`plat_scene_scratch` in `bigbuf.c`, owner `GBA_BIG_BY_ISL`), over the other owners' regions and the billboards that the 2D hub does not use; IWRAM and the main stack unchanged; ROM +~0.2 KB. Frames identical (below) |
| 42 | CR3: the gene lists live, the gene's new look fields (docs/CREATOR.md "CR3") | measured on `ee686c7` and that tree + CR3 | 15,444 B | **15,444 B** | 0 | 6,308 B | `.bss` 245,804 B before and after, `.iwram` 11,256 B, `.iwram_bss` 4,084 B, `.data` 816 B all unchanged (`make -C gba sizes`). The new fields ride in a resolved set (`DoomoDeep`, 21 B) that the render job already held: `Phase`, `Job.status` / `Job.expr` and the frame struct were narrowed to bytes and the job's `D` moved next to them so the job did not grow. ROM: `.text` +2,224 B, `.rodata` +20,212 B (the catalog rows and part icons of the live lists, the creator rows). |
| 43 | S3-3: the creator's held frame, regions drawn before their panels (docs: "Speed wave 3: S3-3" below) | after CR3 (`0df7284`) | 15,444 B | **15,444 B** | 0 B | 6,308 B | measured on `4c0f369` + S3-3: no EWRAM or IWRAM (the new state is 26 B in `CrState`, inside the 12 KB scene scratch the creator already claims: `pk_key`, `pk_dn`, `dn`, and the PS1-only icon tags); IWRAM resident 11,256 B and the overlay groups unchanged. ROM 8,004,784 -> 8,006,400 B (+1,616). PS1: no resident byte (the disc ends at 0x801efe60 before and after: 64 KB below the stack top with the boot FMV; the icon cache lives in the overlay slot's unused tail) |
| 44 | LV0: the level registry (`levels2.c`), the `BRCH` records chunk (7 of the 24 new levels on the GBA: 76 B working copy), the packed size classes | `0df72845` | 15,444 B | **15,460 B** | +16 B | 6,308 B | measured on `0df72845` (after CR3) + LV0 (`make -C gba sizes`, both trees built clean): `.bss` 245,804 -> 245,788, IWRAM and the overlay slot unchanged (0 B). The 76 B of `BRCH` (`levels_rec.c`: arc 48 B + 7 records x 4 B) are paid by `LvRun.size_cls` going from one byte an actor (128 B) to two bits (32 B, 96 B saved). The GBA lists the seven old levels and HB8, HB9, HB13, HB15, N1, N7, N14 (`LVG_GBA` in `lv_reg`); the 17 others are registered (their rows are in ROM) but not listed, so the select, the records and the unlock rules skip them. `make -C gba test`: 0 failures. ROM +3.6 KB (the 24 registered levels' text and tables) |
| 45 | CR4 A2: 32 hair styles and 8 beards (docs/CREATOR.md "CR4 batch A2") | after S3-3 (`b63abec`) | 15,444 B | **15,444 B** | 0 B | 6,308 B | measured on `b63abec` and `b63abec` + A2 (`make -C gba sizes`): `.bss` 245,804 B, `.iwram` 11,256 B, `.iwram_bss` 4,084 B before and after, `.text` 1,401,336 B before and after; the part scripts, the catalog rows and the 40 part icons are `const` ROM: `.rodata` 6,587,868 -> 6,608,008 B (+20,140). PS1: no resident byte (`_end` 0x801ef4e0 before and after, 68,368 B below the stack top with the boot FMV; the overlay slot ends 0x801ef3b4 both times) |
| 46 | CR4 A3: 60 spooky parts (docs/CREATOR.md "CR4 batch A3") | after A2 (`224b192`) | 15,444 B | **15,444 B** | 0 B | 6,308 B | measured on `0c1fc51` and `0c1fc51` + A3 (clean `make -C gba` builds, `make -C gba sizes`): `.bss` 245,788 B, `.iwram` 11,256 B, `.iwram_bss` 4,084 B, `.data` 816 B, `.text` 1,403,440 B all identical before and after; the part scripts (5.8 KB), the catalog rows and the 60 part icons are `const` ROM: `.rodata` 6,591,380 -> 6,623,356 B (+31,976, measured on the pre-rebase tree; on the rebased tree the whole `.rodata` is 6,643,580 B and `.bss` 245,788 B, `.iwram` 11,256 B, `.iwram_bss` 4,084 B, `.data` 816 B, unchanged). `make -C gba test` and `test-creator` pass on the rebased tree (creator rows 29.9 fps, value step 30.0) |
| 47 | S2-11: the house's view turn built over several ticks, the room group's row loops, checksum pass and cursor, HomeMart's UI loops (docs: "Speed wave 2: S2-11" below) | after CR4 A3 and PS1-FLAT (`ee4e053`) | 15,460 B | **15,460 B** | 0 B | 6,308 B | measured on `ee4e053` and that tree + S2-11, both built clean (`make -C gba sizes`; ROM 8,087,036 -> 8,091,916 B): `.bss` 245,788 B, `.iwram` 11,256 B, `.iwram_bss` 4,084 B and `.data` 816 B all unchanged, no resident EWRAM or IWRAM. `RBig` (the house's region, in the scene scratch arena) loses `match` (56 B, now on the stack in `incremental()`) and gains 32 B of turn-build state (`tkey[5]`, `bkey`, `bsub`, `bstep`, `brow`, `bld`, `bturns`, `k_last`); the overlay's room group grows 3,588 -> 9,512 B inside the 3D group's 10,352 B slot (840 B free in the slot); `hold.c` one flag bit. PS1: the EXE and the overlays are byte for byte the tip's (the hooks are not built there), `_end` 0x801ee3e0 before and after, 72,736 B below the stack top with the boot FMV (the margin delta is 0 B) |
| 48 | S2-9: the workshop (weapon picture in slices, kept panels, docs: "Speed wave 2: S2-9" below) | `d530565` | 12,500 B | **12,324 B** | -176 B | 6,288 B | measured on `d530565` and that tree + S2-9, both built clean (`make -C gba sizes`): `.bss` 248,748 -> 248,924 B. The tip itself is 2,960 B under row 47 (`.bss` 245,788 -> 248,748 B, and `.iwram` 11,256 -> 11,272 B, `.iwram_bss` 4,084 -> 4,088 B, so the main stack 6,308 -> 6,288 B: the commits since row 47, the Talk screen on the GBA ROM and the music IRQ among them, have no row of their own). This package: the slicer's state (`weld_slice.c` `Ws`: the job, the weapon it composes, the far slots' keys and picture pointers: 100 B), the workshop's panel keys and plans (list, stats, header: 76 B), less three of its ints made bytes; +168 B on `9877a45` and `4c0f369` where it was built, +176 B here (padding). The room it takes is part of what CR5a (row 41) freed; moving `Ws` and the plans into the arena (`plat_scene_scratch`, as on the PS1) is left (docs: "Speed wave 2: S2-9", Left). No IWRAM resident: the slicer's row loops are ARM in the **UI group** of the IWRAM overlay (4,772 -> 9,740 B of the slot's 10,352 B, 612 B left), the two far weapon pictures (2 x 6,144 B) are blocks of the portrait cache's pool (no new buffer); ROM 25,376 B of `.text` and 1,012 B of `.rodata` more. PS1: `_end` 0x801ee580 -> 0x801ee570 (-16 B: 72,320 -> 72,336 B below the stack top with the boot FMV, the tip being 1,408 B under the 72 KB gate); `weld_slice.c` is in the workshop overlay group (16 -> 50 KB), its state in the overlay slot's scene scratch (256 B reserved, `WS_SCRATCH` asserts that it fits) |
| 49 | CR-BODY: 16 body types, the slider table, the slider test (docs/CREATOR.md "CR-BODY") | after CR4 A4 and DC6C (`9f52eb14`) | 12,164 B | **12,164 B** | 0 B | 6,288 B | measured 2026-11-15 on `9f52eb14` (clean tip) and the same + CR-BODY (`make -C gba`, `make -C gba sizes`): `.bss` 249,084 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, `.mailbox` 80 B and the four overlay slots (ovl_ui 9,740 B) identical (free EWRAM 262,144 - 80 - 816 - 249,084 = 12,164 B); ROM `.text` 1,486,224 -> 1,486,560 B (+336), `.rodata` 7,620,692 -> 7,623,304 B (+2,612: six rows of the catalog, six icons, the slider table). `make -C gba test` (all targets, test-talk included) and `test-creator` (idle 30.0, rows 29.9, value step 27.6 drawn, grid scroll 28.0 drawn) and the new `test-creator-sliders` (11 sliders, 16 bodies) pass |
| 50 | S3-1: the sim's resident pass spread over 15 game minutes, the halfword edge move (docs: "Speed wave 3: S3-1" below) | after CR-BODY (`bef8bf12`) | 12,164 B | **12,164 B** | 0 B | 6,288 B | measured on `cb7d48d9` (origin, 12,324 B free) and that tree + S3-1 (`make -C gba sizes`, both built clean): `.bss` 248,924 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B before and after (the resident pass's credit is a `uint16_t` in the padding of `SimState` before `edge_credit`; the halfword move `edges_open_gap` is ROM code, no IWRAM); ROM code +136 B (`.text` 1,481,736 -> 1,481,872 B). Again on `9f52eb14` + S3-1: `.bss` 249,084 B, the same as `9f52eb14` alone (12,164 B free, row 49). PS1: code -12 B, the EXE ends 16 B lower (`_end` 0x801ee570 -> 0x801ee560 on `cb7d48d9`, 0x801ee560 -> 0x801ee550 on `ad060127`: 72,368 B below the stack top with the FMV). Dreamcast: see docs/DREAMCAST.md. |
| 51 | CR5: the look pool (6,144 B) and its save (docs/CREATOR.md "CR5") | origin tip `5879aa3f` | 12,164 B | **6,404 B** | -5,760 B | 6,288 B | measured on the tip and the tip + CR5 (`make -C gba sizes`): `.bss` 249,084 -> 254,844 B (the pool 6,146 B, less 386 B elsewhere), `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B unchanged; ROM `.text` +2,400 B, `.rodata` +5,008 B. The pool takes the EWRAM room CR5a freed (the music IRQ commit had already taken 2,960 B of the 15,460 B). `town_fill` in the GBA test harness fills a worst-case pool and `town_crc` covers it (`test-coresave`). `make -C gba test` (all), `test-coresave` and `test-creator` pass (`talk.txt` now pins `seed 18`: its opening-line page counts follow the town seed, which the boot timing picked, so any new ROM could turn it red). |
| 52 | TM2d-DEPTH: topic depth, hooks, the unknown word (docs/TALK.md 6n) | after CR5 (`b9e74a51`) | 6,404 B | **6,412 B** | +8 B | 6,288 B | measured 2026-11-15 on `5879aa3f` and the same + TM2d (`make -C gba`, `make -C gba sizes`, `make -C gba test` all clean): `.bss` 249,084 -> 249,076 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B unchanged. The Talk screen's `static struct TalkScn T` holds a `TalkState`, which grew 940 -> 996 B in the design's first form; two offsets bring it to 932 B on the GBA: `TalkHist.tmpl` (16 x 2 B, written 0 and never read) is gone, and `TALK_NO_UNK` (set by `DOOMO_PLATFORM_GBA`) leaves the unknown-word state (33 B) out of `TalkConv` because the GBA has no typed line. ROM: `talk_gen.o` text 18,962 -> 23,661 B (thumb), the TALK bin 902,268 -> 907,644 B; stack: `gen_line` 1,544 -> 2,088 B (7 parts), `talk_gen_more` 560 B, a separate call |
| 53 | CR5-FIX: the save chunk budget counts the nickname and the gene trailer; a damaged pool section keeps the nicknames (docs/CREATOR.md "CR5-FIX") | after TM2d-DEPTH (row 52) | 6,404 B | **6,404 B** | 0 B | 6,288 B | measured on the rebased tree (`make -C gba sizes`): `.bss` 254,844 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, the same as row 51. The change is code in `deep_commit()` and `nickext_read()` only; no new statics. `make -C gba test` and `test-coresave` pass. |
| 54 | CR4 A1b: 51 face parts (12 noses, 12 mouths, 16 ears, 11 blush styles; docs/CREATOR.md "CR4 A1b") | after CR5-FIX (row 53) | 6,404 B | **6,404 B** | 0 B | 6,288 B | measured with `make -C gba sizes` (clean `make -C gba`) on the tip before A1b (`5aa25cd1`, rebased tree) and on A1b rebased onto it: `.bss` 254,836 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B identical (an earlier same-base measurement gave `.bss` 249,084 B on both sides); the part scripts, catalog rows and icons are `const` ROM: `.rodata` +23.5 KB; the `mat blush` branch of `pm_of` costs about +112 B `.text`. `make -C gba test` and `test-creator` pass. |
| 55 | TM2E-ACTIONS: sim actions a reply can carry (docs/TALK.md 6p) | after CR4 A1b (row 54) | 6,412 B | **6,412 B** | 0 B | 6,288 B | measured 2026-11-15 on the origin tip (clean worktree; its own build reads `.bss` 254,836 B) and the same + TM2E-ACTIONS (`make -C gba`, `make -C gba sizes`, `make -C gba test` all clean): `.bss` 254,836 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, all the overlays identical. `TalkState` stays 932 B on the GBA: `TalkLine.action` is 4 bits packed with `stance` (`TalkLine` 104 B), `TalkPart.pad[2]` became `actp` / `actw`, `TalkState.call_to` and the ledger's `invn` / `giftn` sit in padding, and the ledger flags are bits of `LedP.flags`. ROM: `.text` 1,498,704 -> 1,503,560 B (+4,856: `talk_act.o`, `sim_nudge.o`, `DK_ACT`, `talk_gen_action`, the caps), `.rodata` +912 B (the TALK bin 908,412 B). Stack: `TalkOutcome` 22 -> 27 B and `TalkSummary` 76 -> 78 B (locals of `finish`); the DM's `pick_call` scans 1,000 residents once, on the stack 40 B |
| 56 | S2-4b: the Fun Fair's bands, undo lists and stamps, the results card held (docs: "Speed wave 2: S2-4b" below) | after CR4 A1b (`41df852`) | 6,412 B | **6,420 B** | +8 B | 6,288 B | measured 2026-11-15 on `41df852` (origin, built) and that tree + S2-4b (built clean, `make -C gba sizes`): `.bss` 254,836 -> 254,828 B (`mg_bake_key` is gone on the GBA), `.data` 816 B, `.iwram` 11,272 B and `.iwram_bss` 4,088 B unchanged (no resident IWRAM); the overlay's room group 9,512 -> 9,796 B (+284: `stage_find`, the binary search of the baked table, and `stage_list`) and its UI group 9,740 -> 10,124 B (+384: the `ldm` / `stm` checker), both inside the slot the 3D group sizes (10,352 B; 228 B left beside the UI group). The games' new state lives in the scene scratch and the MG arena (2,048 B, the undo state in its last 24 B): the Whack arena 1,524 B, the Derby's hop table 40 B, Memory's card centres 80 B; the results hold is code only. ROM `.text` 1,500,088 -> 1,507,888 B (+7,800), `.rodata` 7,693,800 -> 7,935,356 B (+241,556; `backdrops.bin` 3,418,324 -> 3,659,772 B: Whack's 30 whole pictures, 1.15 MB, are now 469 KB of bands; Dodge 161 KB, Gallery 386 KB, Derby 99 KB, Memory 113 KB, the shared stamps 119 KB). PS1: compiled out, `_end` 0x801df9f0 = the tip's on `41df852`, `366ee6c`, `5aa25cd` and `cb9df1c` (with PS1-RAM: 132,608 B below the stack top with the boot FMV; 0x801ee550 = the tip's on `b9e74a5`), +0 B resident. The same deltas on `2bc6130`, `0cce022` (`.bss` 249,084 -> 249,076 B there, before CR5's look pool) `b9e74a5` (254,844 -> 254,836 B), `5aa25cd` and `366ee6c`; first measured on `ee686c7` (15,444 -> 15,452 B). Frames equal to the base but for the shake, 10 fade frames and the held results card (below) |
| 57 | S3-2: no whole portrait or chibi inside a frame (docs: "Speed wave 3: S3-2" above) | after row 56 | 6,420 B | **6,420 B** | 0 B | 6,288 B | measured on the rebased tree: `.bss` 254,828 B (the tip with S2-4b), `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B ( no new static data, the hold / lazy mode is one more value of two existing bytes); ROM code only. PS1: +304 B resident (`_end` 0x801ee550 -> 0x801ee680 on the old tree; on the PS1-RAM tree 132,320 B below the stack top). |
| 58 | CR-SLIDERX: cheat "Slider range x1..x4" (docs/CREATOR.md "CR-SLIDERX") | after S3-2 (row 57) | unchanged | **unchanged** | 0 B | 6,288 B | re-measured on origin `77185ff1` + CR-SLIDERX: `.bss` 254,836, `.iwram` 11,272, `.iwram_bss` 4,088, `.data` 816, ROM `.text` 1,500,368, `.rodata` 7,694,372 (with A1b) (the package moves none of the RAM sections); first measured 2026-11-15 on `bef8bf12` (clean tip) and the same + CR-SLIDERX (`make -C gba`, `make -C gba sizes`): `.bss` 249,084 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, `.mailbox` 80 B and the overlay slots (ovl_ui 9,740 B) identical; ROM `.text` 1,486,552 -> 1,486,744 B (+192), `.rodata` 7,623,560 -> 7,624,132 B (+572: the 11-row slider table, the option, the Spanish rows). The option's value is one byte of the OPT2 array (`s_opt2` 4 -> 6 B, one hole where the stick bit lives); the linker's padding absorbed it, so `.bss` did not move. No new resident EWRAM or IWRAM. `make -C gba test-creator-sliders` runs the slider walk-through at x1, x2, x3 and x4 in the ROM. |
| 59 | S2-4c: the kitchen as layers over kept pictures, Granny's baked poses (docs: "Speed wave 2: S2-4c" below) | after CR-SLIDERX and DC10B (`fe410024`) | 6,420 B | **6,420 B** | 0 B | 6,288 B | measured on `fe410024` and that tree + S2-4c (`make -C gba sizes`, memreport): `.bss` 254,828 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B and the main stack (6,288 B) unchanged, no resident EWRAM or IWRAM (the stage's records, ~1.2 KB, and the pass state live in the kitchen's scene scratch); the overlay's room group 9,796 -> 9,800 B (`stage_rows`' new span threshold; 552 B free in the slot). ROM 9,502,056 -> 9,822,216 B (+320,160: `.text` +10,272, `.rodata` +309,884: three kept pictures of 38,400 B and Granny's 164 poses, 194,536 B). PS1: compiled out (see the S2-4c section) |
| 60 | S2-10: the live screen over a save, a load and a build (docs: "Speed wave 2: S2-10" above) | after S2-4c (`91479d4`) | 6,420 B | **6,412 B** | -8 B | 6,288 B | measured on the tip `91479d4c` (and `6e8363ab`) and the tip + S2-10 (both built, `make -C gba sizes`; `.data` 816 B on both: the card's page is a zero-initialized byte), as on `167c08ba` and `262bf2b7`: `.bss` 254,828 -> 254,836 B (the same +8 B on `81542c47` and `61728c76`: 254,836 -> 254,844 B) (`loadfade.c`'s card state: the fuse, the kind, the lit dot, the card's page, the last counted picture and level; 12 -> 20 B); IWRAM unchanged (the hook and the card are THUMB code in ROM; `.iwram` 11,272 B, `.iwram_bss` 4,088 B, the four overlay groups the same sizes); ROM `.text` 1,524,016 -> 1,525,448 B (+1,432), `.rodata` +60 B. (Built on `ee686c7` it was +16 B of `.bss`, on `d3e63e9` +8 B.) |
| 61 | LV11: content notes (the card's note page, the select's badge, two bit options; docs/LEVELS.md "LV11") | after S2-10 (row 60) | 6,420 B | **6,420 B** | 0 B | 6,288 B | measured 2026-11-15 on the tip (`9dc5e39a`) and the tip + LV11 (`make -C gba`, `make -C gba sizes`, `make -C gba test` clean): `.bss` 254,836 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, the four overlay groups identical; ROM `.text` +1,384 B, `.rodata` +1,828 B. The two options are bits in the byte the Stick option already uses. |
| 62 | LV7a: 7 shared textures, 3 skies, the texture bank format (docs/LEVELS.md "LV7a") | origin tip `fe410024` | 6,420 B | **6,436 B** | -16 B | 6,288 B | measured on `fe410024` and the same + LV7a (clean `make -C gba`, `make -C gba sizes`): `.bss` 254,828 -> 254,812 B (the overworld's `frame_tex_ok[TEX_COUNT]` flag array is gone, a NULL pointer means "not looked up yet"; it paid for the 7 new `frame_tex` pointers), `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B and the four overlay slots identical; `.text` 1,524,016 -> 1,524,080 B (+64), `.rodata` 8,246,748 -> 8,349,684 B (**+102,936 B ROM**: 7 x 4,096 + 3 x 24,576 of pixels and tables). The texture bank reader (`texbank.c`) and the sample bank are compiled out on the GBA (`DOOMO_TEXBANK_ACTIVE` 0): no byte. `make -C gba test` passes. |
| 63 | CR10: the PS1 draws scripted parts (docs/CREATOR.md "CR10"; shared code: the part store hooks `DOOMO_PARTS_SPU(_TEST)`, the packed icon set made complete) | after LV7a (row 62) | 6,436 B | **6,436 B** | 0 B | 6,288 B | measured on the rebased tree (`make -C gba`, `make -C gba sizes`): `.bss` 254,820 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, the same as row 55. The new code is `#if`ed on PS1-only macros (no GBA object changes); the packed part icons (`part_icons_rle.c`, now every icon: 121,577 B instead of the painted parts' only) are `const` ROM the GBA does not read: ROM only. PS1 side (not GBA RAM): 21,024 B resident, none in an overlay group: portraits are drawn in almost every scene and from resident code, and the one-group slot would swap the renderer in and out on every scene change (docs/PS1.md "CR10"). |
| 64 | ST-PLAY: the Music Studio's PLAY tab (docs/STUDIO.md "PLAY"): jam pads, live recording, range loop | origin tip `d979c93` | 6,428 B | **6,428 B** | 0 B | 6,288 B | measured 2026-11-15 on the clean tip and the same + ST-PLAY (`make -C gba`, `make -C gba sizes`): `.bss` 254,820 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, overlays identical. The player gained a range loop (2 B) and a held-note per channel (3 B) in its `P` struct, which was repacked (its padding and the unused `paused_music` byte): `P` 120 B before and after. The PLAY tab's state is 64 B of the scene scratch, taken from the studio's bake block (`BAKE_POOL` -64 B, `BakeSt` unchanged in size). ROM +8,260 B (`.text` +7,248, `.rodata` +1,012: `studio_play.o`, the player's jam / range code) |
| S2-4d | S2-4d: the dreams (sky, shapes, floor and outlined text on faster paths, the mirror's flipped face in ARM, the caption's cloud trimmed, the held wake-up choice, the concert's beam calling the checker; docs: "Speed wave 2: S2-4d" below) | after S2-10 (`8fe2134f`) | 6,412 B | **6,412 B** | 0 B | 6,288 B | measured 2026-11-15 on `8fe2134f` and that tree + S2-4d, both built clean (`make -C gba sizes`, memreport): `.bss` 254,836 B, `.data` 816 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, all identical; 6,412 B of EWRAM free on both. The dream's state `D` stays 184 B (the held choice's top row is a padding byte). No resident IWRAM: the overlay's **UI group** 10,124 -> 10,100 B of the 3D group's 10,352 B slot (252 B left): the dreams add 584 B (`hshapes_fill`'s inline span fill +172 B, the outline pass `vid_text_dil_ui` 344 B compiled `Os`, `vid_blitn`'s scale-1 line +72 B) and `vid_beam_ui` calling `vid_checker_ui` instead of inlining S2-4b's checker a second time gives back 608 B (without it the link stops at the 6 KB main stack); `plat_tile_rows` is ROM code (a 240 B row on the stack, DMA copies). ROM 9,823,708 -> 9,830,056 B (+6,348: `.text` +6,328, `.rodata` +44, the overlay's copy -24; 48 B of it the cross-stream fix to S2-10's hold below). PS1: `_end` 0x801e0610 -> 0x801e05f0 (32 B less code; 129,504 -> 129,536 B below `elf2exe`'s stack top with the boot FMV) |
| G2-EX | G2-EX: clipped redraw in the retained stage, the exorcism's aura list (docs: "Speed wave 2: G2-EX" below, `docs/EXORCISM_SPEED.md`) | after LV7a (`cf5e9f27`) | 6,428 B | **6,420 B** | -8 B | 6,272 B | measured on the tip `cf5e9f27` and the tip + G2-EX, both built clean (`make -C gba sizes`, `gba/tools/memreport.py`): `.bss` 254,820 -> 254,828 B (the aura's pointer, 4 B, and the clip box's fifth halfword: `stage_box[5]`, the old `trk[4]` plus the saved `gba_nodraw`; padding), `.data` 816 B unchanged. **IWRAM resident +16 B** (`plat_rect`'s mode-7 dispatch in `video_loops.s`, `.iwram` 11,272 -> 11,288 B: the main stack's room 6,288 -> 6,272 B, gate 6,144 B; 5,124 B beside the flash routines while saving); the overlay's room group 9,800 -> 9,952 B (+152 B, `stage_clip_rect`; 400 B of the 10,352 B slot left). Not net zero (+8 B EWRAM, +16 B IWRAM): left for the lead to accept (the EWRAM bytes could go if the aura's pointer were derived from the scene's own pointer behind a call; the two bytes made into one elsewhere landed in padding). The exorcism's scene-scratch claim grows 1,672 -> 6,000 B of the 12 KB block (the aura's five lists 3,924 B, the stage's memory 1,240 -> 1,644 B: the pieces and the clip mask), so while the exorcism owns the scratch the arena has 4.3 KB less for the save window; the kitchen's claim grows by the same 404 B of stage memory (its static assert allows 2,048 B). ROM 9,929,752 -> 8,399,980 B (**-1.53 MB**: the wall drips' hold, 19 church pictures baked instead of 59; `.text` +6,696 B). First measured on `0cb159e` (built 2026-11-13: 15,460 -> 15,452 B free). PS1: no resident byte (`_end` 0x801e0610 on the tip and with G2-EX: 129,504 B below the stack top with the boot FMV); the aura's list is not built there, `exorcism_gfx.c` and `backdrop.c` stay in the exorcism overlay group (46 -> 51 KB) |
| GBA-500 | GBA-500: the GBA keeps 500 residents (an id -> slot table; docs: "500 residents (GBA-500)" below) | after G2-EX | 6,420 B | **50,740 B** | +44,320 B | 6,288 B | measured 2026-11-15 on the tree without and with GBA-500, both built clean (`make -C gba sizes`, `nm`; the same EWRAM delta on every tree it was rebased onto): `doomo_town` 89,504 -> 47,360 B (the records 76,000 -> 38,000 B, the edges 12,288 -> 6,144 B, + the id / slot tables 2,000 B), `sim_s` 5,032 -> 2,784 B (its per-resident arrays by slot), the apartments' "seen" bits 125 -> 63 B, the old-save rule's state +134 B (`save.c` `sv_keep` and four counters; the scan's scores, households and the save's graph live in the record array). The 44,320 B are not spent here: the coordinator says what they are for (OWNER_DECISIONS GBA 500 RESIDENTS: first candidates the Talk trait fields and the creator). IWRAM unchanged (resident 11,288 B, `.iwram_bss` 4,088 B, main stack 6,288 B, the overlay slots); the empty record `doomo_res_none` (76 B) is in ROM. ROM +11,832 B, measured before G2-EX (`TOWN_RES` looks the slot up where code read the array, and the old-save scan). PS1: `doomogachi.exe`, `OVL.BIN`, `TEXT.BIN`, `SFX.BIN` byte for byte the tree's without GBA-500 (sha256, boot FMV linked), `_end` 0x801e4fe0, 110,608 B below the stack top, delta 0 B |
| G2-CO | G2-CO: the concert at 30 (baked stage, setup hold, flame / 15 Hz trades, the choir's size, the held curtain; docs: "G2-CO: the concert at 30" below) | after GBA-500 (row GBA-500) | 50,740 B | **50,740 B** | 0 B | 6,272 B | measured at the landing on the tree without and with G2-CO, both built clean (`make -C gba sizes`): `.bss` 254,828 B before GBA-500 landed (210,508 B with it, 50,740 B free), `.data` 816 B, `.iwram` 11,288 B and `.iwram_bss` 4,088 B before and after (no resident EWRAM or IWRAM; `keep.c`'s 2 B of state sit in padding). The IWRAM overlay's UI group 10,100 -> 10,220 B (+120 B: `plat_beam_rows`, the beam loop's cut bands; 132 B left in the 10,352 B slot), the other groups unchanged. The choir's smaller singers (16 x 392 B), the half-rate state, the setup's signature and the intro's prefetch slot live in the concert's scene scratch (`ConcertState` 1,016 -> 7,324 B of its 12 KB); the 15 Hz rows are kept in the OBJ VRAM (16,320 B, owner `OBJV_KEEP`). ROM `.text` +5,960 B, `.rodata` +845,296 B (the 31 baked concert stages in `backdrops.bin`). (First built on `1297e931` as row 51, which CR5 holds on origin.) PS1: no resident byte (the new paths are compiled out; 110,608 B below the stack top with the boot FMV, the same as without G2-CO; docs/PS1.md "The concert (SP6, P-K1)") |
| 64 | LV4: mechanic kit B (`levels_mech_env.c`, `DoomoView3D.view_dist`, `r3f.maxd` from the per-level view distance) | after G2-EX (`da2d3e9a`) | unchanged | **unchanged** | 0 B | 6,308 B | measured 2026-11-15 on `33d760af` and the same + LV4 (both clean `make -C gba`, `make -C gba sizes`): .iwram 11,272, .iwram_bss 4,088, .bss 254,820 and every overlay slot identical; on the landing tree (after G2-EX) the full sizes are .iwram 11,288, .iwram_bss 4,088, .bss 254,828, which is 33d760af plus G2-EX's +16 B / +8 B and nothing from LV4; ROM .text +40 B (r3d.c: the range check, the hoisted sprite-cull limit); `lv_env_*` is not linked (nothing calls it). The new `view_dist` byte sits in the padding of `DoomoView3D` (stack, and the one static copy in combat_hud.c). Speed tour: every `vhash-seq` identical |
| ST-EASY | STUDIO round 1: Easy mode (the Start card, one-line help and control card, redo, START plays, cursor line; docs/STUDIO.md "Easy mode", "Function ledger") | after row 63 (`d979c93`) | 6,436 B | **6,436 B** | 0 B | 6,288 B | measured on `d979c93` and on the package (`make -C gba sizes`): `.bss` 254,820 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B, `.data` 816 B, all unchanged. The new state (`StEasy`, 448 B: redo journal 384 B, Start card picks, the NOTES cursor-line and slot-list caches, the tab strip's bpm text) is the tail of `BakeSt` in the 12,288 B scene scratch (11,716 -> 12,164 B, asserted `<= DOOMO_SCENE_SCRATCH`); the two flags added to `Studio` (`card`, `help`) fit its padding; the Studio level is bit 15 of `studio_stats.lines` (a saved stat). ROM `.text` +6,776 B, `.rodata` +2,208 B. `make -C gba profile-studio`: SONG, NOTES, ORDER, LYRICS, CHOIR and PERFORM windows equal or 0.0-0.4 ms faster (average and worst), docs/STUDIO.md "GBA speed, ST-EASY" |
| S4-C | S4-C: the concert's silhouette loops (docs: "S4-C: the band and the Dreamland stage") | after G2-CO | 50,740 B | **50,740 B** | 0 B | 6,168 B | no EWRAM. IWRAM resident +104 B (`.iwram` 11,288 -> 11,392 B, `video_loops.s` `SIL_TAIL`; the stack margin 6,272 -> 6,168 B, 24 B over the 6 KB rule). ROM only the loop. PS1 and Dreamcast: not built there |

Known claimants still to land (their own packages measure and add rows):

| package | EWRAM | gate it must meet (against the last row) |
|---|---:|---|
| H11: `HOME` `.bss` on the GBA (`HOME_PERSIST`) | +3,432 B | free >= 12,352 B before it (SPEC C9) and >= 8,192 B after it; after G1, H10, L1, C1, G2, G6, G7, LS0, K0, LS1 and E0: 13,856 -> 10,424 B **Done (2026-11-01):** measured on the tree after the household tiers, 13,552 -> 10,120 B free (+3,432 B), ROM 4,213,788 -> 4,219,424 B |
| L4: Latin glyph pages | 0 (`const` rows in ROM) | |
| G3: the island's run layer | 0 `.bss` (from the arena) | free >= 9,000 B |

**L1: the language lookup** (`core/src/lang.c`, `doomo/lang.h`). Every
UI text call goes through `lang_tr()`. Its state and a 64-entry cache (16
sets of 4, 512 B) are one 528 B block in EWRAM: a string in the cartridge
ROM (`plat_text_is_const()`, `src/lang_gba.c`) is looked up once per
language and then found by its address, and a translation passed in again
(a `ui_*` call handed text another one translated) is recognised by its
address inside the table; text built in RAM is hashed and searched every time (one
bucket of one table). Measured with the scout's island (seed 7, libmgba
harness, work per drawn tick, `6714f43` -> L1):

| screen | English | Spanish | `lang_tr` + search (profile) |
|---|---:|---:|---:|
| Options, Game page | 25.7 -> 25.4 ms | 28.2 -> **25.8 ms** | Spanish 6.7% -> 0.8% |
| Unlocks | 63.2 -> 63.1 ms | 66.8 -> 65.4 ms | |
| island | 94.0 -> 93.9 ms | 96.4 -> 95.6 ms | |

The Options screen also passes its value names to `ui_value_row()` as the
constant strings they are (they were copied into a buffer first, so each
was hashed and searched twice per frame). A direct-mapped cache of the
same size missed 742 of 3,536 lookups on that screen (string literals sit
4-byte aligned, and pairs of them shared a slot every frame); the 4-way
sets miss only the 20 first sightings. What is left in Spanish is mostly
the longer text itself (`vid_text`) and, on the Unlocks screen and the
island, text formatted at run time (L2a / L2b translate it once).

**L2a: one text path.** The GBA's `plat_text` never translated, while the
native and PS1 ones did, so text drawn straight with `plat_text` (the
workshop's stat labels and "Materials:", the weld game's HEAT, the combat
HUD's AMMO, the free-play help marquee, whose `text_clip` drew one glyph
per call) stayed English on the GBA only. Now no platform translates:
the core does it once at each text entry point (`doomo/lang.h` "LOOKUP"),
`fp_marquee` measures and clips the translation, and `text_clip` draws
each run of glyphs between blanks in one `plat_text` call. `make test-lang`
(`harness/scripts/lang_es.txt`, part of `make test`) switches the Options
screen to Spanish and expects the Spanish help marquee and the Unlocks
header ("Logros") from `plat_text`. Same harness, seed 1, work per drawn
tick, base `d642736` -> L2a:

| screen | base | L2a |
|---|---:|---:|
| Options, English | 25.1 ms | 25.2 ms |
| Options, Spanish | 26.2 ms | **25.9 ms** (`lang_tr` 0.9% -> 0.8% of cycles) |
| Unlocks, Spanish | 65.2 ms | 65.5 ms (the header and the card marquee now translated) |

`make test-speed SPEED_BASE=` (`d642736`'s tour): all 16 scenes
frame-exact; work per drawn tick unchanged except the island hub (96.8 ->
98.2 ms in the tour, 97.0 -> 97.2 ms measured alone: which ticks get
drawn shifts; no text in its profile). EWRAM and IWRAM unchanged (12,408 B
free, 6,308 B stack), ROM +488 B.

Measured main-stack high-water marks (the boot code paints the free IWRAM
and `gba_stack_used()` scans it): 660 bytes in the game's boot / title /
UI gallery (1,568 with the span rasteriser's row buffers), 936 - 1,944
bytes in the 3D tour, overworld and house, 2,520 bytes while saving (the
flash routines' copy). The game ROM logs `GBA: main stack high-water N
bytes` whenever the mark grows by 256 bytes.

---------------------------------------------------------------------------

### 500 residents (GBA-500, 2026-11-15)

Owner, 2026-11-15: "make it five hundred residences for the gba". The GBA keeps 500 residents
(250 in Hillvile, 250 in Hellvile); the PS1, the Dreamcast and the native build keep all 1,000.
Defaults: `docs/design/held/OWNER_DECISIONS.md`, entry GBA 500 RESIDENTS.

**Ids stay, records move into slots.** Resident ids are 0..999 everywhere (story ids, save
records, news, edges and the other ports do not change). `types.h` `DOOMO_LIVE_RESIDENTS` is 500
on the GBA and 1,000 elsewhere (`make -C core LIVE=500 BUILD=build-500` builds the native core and
tests at 500). `doomo_town.res[]` holds that many records by slot; `res_slot[1000]` (the slot + 1
inside the id's district half, 0 for an id not in town) and `res_id[500]` (the id + 1 of a slot)
map them (2,000 B). Code reads a resident with `TOWN_RES(id)` (`town.h`); an id with no slot
reads as an empty record (`doomo_res_none`, 76 B in ROM, so a stray write is lost and never seen as
somebody else). `town_alloc` and `town_bind` give an id a slot, `town_free` gives it back. Where all
1,000 live, `TOWN_RES(id)` is `&doomo_town.res[id]` and every change compiles to the code of before.

**Which 500.** `tools/gba_live.py` (a `make -C core gen` generator, `core/gen/live_set.c`) picks
them by a fixed rule:

1. the MUST set (215: 127 in Hillvile, 88 in Hellvile), never left out: the roster's story cast
   (`story=` / `STORY_NPC`), the kid cast (KID or TEEN traits and `core/data/story/kid_cast.txt`),
   every resident a story script names (textpack's own compiler resolves them: speakers, `npc`,
   `cast`, verbs, `befriend`, possessions), every side mission's giver, every `@possessor` host
   and true name, every `@armed` host, every cast constant the C code uses (`ROSTER_ID_*`, the
   `ID_*` of `story_int.h` / `story_ch34.h`) and every `roster_find("Name")` (the shop keepers),
   and every citizen whose full name is written in a story or Talk line;
2. their households: a FAMILY, MARRIED or DATING roster edge from a MUST citizen brings the other
   in (95);
3. the lowest ids, until each district has 250 (190).

A Random Island takes the same 500 ids. `python3 tools/gba_live.py --list` prints them with the
reason; `core/tests/test_res_live.c` checks the rule against the compiled tables (the story npcs,
the kid and teen traits, the story citizens' flags, the side mission givers, the possessors, the
shop keepers) and writes the list to `TMP/gba500_live.txt` (`build/testtmp`).

**What sizes to 500.** The records (38,000 B), the relationship graph (`DOOMO_LIVE_EDGES` 1,024,
was 2,048: the sim fills whatever room the graph has, 2,000 edges in 10 game days at either size,
so 1,024 keeps the edges per resident of the 1,000-resident town), the sim's per-resident arrays
(`sim_int.h` `SIM_IX`, by slot: stamps, feelings, jobs, the taken / crush bits), the Almanac's list
(`lib_int.h`), the apartments' "seen" bits. The sim's pass (S3-1's, `sim_int.h` `SIM_PASS_NUM`) walks
the 500 slots at 500 per 15 game minutes (about 0.45 a tick at the default clock), so a resident is
updated once per interval, as with 1,000. A district is full at 250:
Town Hall's locked row says "Full: 250 of 250 homes. Someone must move out.", an empty apartment
says "This side is full: 250 neighbours." when no slot is left, the apartments' header counts n/250 and
the No Vacancy achievements need 250. The new-island cards, the Almanac's line, the first-citizen
hint, the credits card ("250 from Hillvile / 250 from Hellvile") and the trophies "Door to Door" (250
homes), "Every Single Door" (500) and "Know-It-All" (250 citizens) say the GBA's numbers, and the
thresholds follow (seven Spanish rows added). The house's visited bits stay 1,000 bits by id
(125 B in the `HOME` chunk: its layout is shared with the PS1 and the Dreamcast). Home Row
(`street.h`, not built yet) keeps its 500 lots a side; `street_is_full` is true once the slots are.
Rent (`fp_island.c`) is 50 H$ + 4 H$ a citizen on the GBA (2 H$ elsewhere), so a full Classic island
still brings 2,050 H$ a day and the shops' prices mean the same (Claude's default, owner may
override; `freeplay_island_rent_of_a_full_town_is_the_same_at_every_size`).

**Saves.** The format is unchanged (version 2; residents by id, an id not in town is an empty run),
and so is the flash layout (slot 0 at `0x00000`, 40 KB; slot 1 at `0x0A000`, 88 KB), so old saves
are found where they were. `make -C gba test-coresave` (libmgba, emulated time), the tree without and with
GBA-500: the worst case (random custom citizens and random edges: 500 and 1,024 against 1,000 and 2,048,
a full CR5 look pool) is 66,253 -> **35,576 B** and now fits the story slot too; it saves in 15,561 ->
8,146 ms and loads in 8,021 -> 4,253 ms, its `town-fill` takes 4,662 -> 2,675 ms. A lived-in story island
is 13,130 -> **6,049 B**; it saves in 13,835 -> 6,903 ms and loads in 6,930 -> 3,558 ms.

**An old save with 1,000.** A save with more people in a district than its slots (a GBA save made
before GBA-500) loads like this (`save.c`, "more residents in a save than the slots"): the dry run
counts the residents; a scan pass decodes every record, keeps the save's graph as it was read and
reads the `LIFE`, `HOME`, `PLAY` and `PROF` chunks; then every resident is scored, in tiers:
7 the MUST set (never dropped); 6 "the players" (the hero, the villager the hero plays as from
`PLAY`, the villagers the guests play from `PROF`), the household (`LIFE`), family memorials, and
anyone with a FAMILY, DATING or MARRIED edge to one of the players; 5 a made-over (RF_CUSTOM) or
favourite citizen; 4 a MUST citizen's household (a FAMILY, MARRIED or DATING edge: `gba_live.py`'s
step 2). Inside a tier the points decide: the players' edges (value, best friend, friend, crush,
rival), a guest's own ties, the friendship level, a visited house (`HOME`), the living, and the
default set as the last tie-break, so an untouched old Classic island keeps exactly the default 500.
A child's family moves as one: the residents joined by FAMILY edges with a minor end (the record's
stage, or the roster's: a kid, their parents, siblings, a grandparent) are one household when they
are 2..16 (a union-find in the scan's scratch); each member gets the household's best score (a MUST
kid's household tier 6, so the parents stay), the cut's tie takes a household whole or not at all, a
household the two districts' cuts split moves away (but a MUST citizen), and the room left goes to
the next best residents in no household. A bigger knot of FAMILY edges (the old worst case of random
citizens has one through most of the town) is no household: its people are scored one by one. The
apply pass keeps the 250 chosen in each district. The others move away: their records, their edges and their graves go, and when the sim
starts the news says "N neighbours moved away. The park feels cosier." ("A neighbour moved away."
for one); `town_new` forgets that news, so a new island started after a load never shows it. Edges
beyond 1,024 keep the strongest (`town.c`'s eviction rule: married and family, dating, best friends
and nemeses, the avatar's ties first). The scan's state (scores, the households, the minor bits, the
graph, the players: 20,550 B) lives in the record array (38,000 B; the apply pass that follows overwrites it),
the kept set in 125 B. The fixtures are made by `core/tests/fixtures/gba500_old_save.c` with the
1,000-resident build (`core/tests/test_res_live.c` loads each at 500 and at 1,000):

- `gba500_old_1000.dmoo` (9,893 B; made before GBA-500; the 1,000 build wrote it byte for byte until
  CR5's creator chunk added 3 B): 1,000 residents, 1,551 edges, two graves, a housemate, a partner, friends, a
  rival, friendship levels, a made-over citizen, a favourite and two visited houses, all outside the
  default 500. `save_old_1000_island_keeps_the_500_closest`: all of those stay, every MUST citizen
  stays, every premade kid who stays keeps their roster family, the stranger's grave goes, 500 move
  away (at 1,000 everybody stays);
- `gba500_old_players.dmoo` (10,912 B, made with CR5 in): the hero plays as villager 330 (married to
  331, best friends with 332), two guests play 320 and 720 (Ann's own tie: 321), two sim-born babies
  with their parents (334 + 335 -> 336, 334 the hero's best friend; 337 + 338 -> 339), and a deep look
  run in CR5's pool for every 7th id. The avatar, the spouse, the friend, both guests, their
  villagers and Ann's tie stay, the best friend's family stays, the other family stays or goes as
  one, and the look runs of those who left are gone (a newcomer who gets the id later would wear
  them);
- `gba500_old_251.dmoo` (15,793 B): an Empty island with 251 made citizens in Hillvile: one moves
  away, the news says it once and in the singular, and a new island after a load has no such news.

Without the landing's fixes (the branch's `save.c` before them) six of these checks fail: a kid
without a parent (Tadpole without Coral Reef: 11 broken kid bonds), the avatar's spouse and friend
gone, both guests deleted, the best friend's baby gone, no singular line, the news on a new island;
the look-run check fails without the leavers' cleanup. **With CR5:** the GBA's `town_free` drops the
freed citizen's look runs as the 1,000-resident one does (the rebase's textual merge had put CR5's
`look_pool_drop` into the 1,000-resident body only: `cr5_town_free_forgets_a_citizens_run` failed at
500), and `town_alloc_peek` answers "which home would it be?" without giving the id a slot (CR5's
pool check before a commit, the creator's home label, the island menu's "free home?"; at 1,000 it is
`town_alloc` itself), so a refused commit leaves the town as it was. **With S2-10:** the live card's
`plat_busy_step` calls run in the GBA's code paths too (every resident a load's run brings in, in all three
passes of an old save's load; `town_new` steps every id, a slot or not), and with the shorter
save an autosave's tick on the hub could settle the hold after the card was up, so the card went into both
pages (`make -C gba test-cardgone` failed at K=0). S2-4d's landing fixed the same case on its own (the hold
waits a frame while a card is on the page shown: `ld_card_on`); GBA-500 uses that fix, and every K passes.
`make -C gba test-oldsave` (part of `make -C gba test`) loads a flash file the ROM before GBA-500 wrote
(`harness/fixtures/gba500_old.flash`, made by `scripts/oldsave_make.txt` on `b232be8`: a lived-in story
island in slot 0, the old worst case of 1,000 random custom citizens in slot 1): both slots load with
500 residents and 500 moved away (such a load decodes the save three times: 10,123 / 10,230 ms of
emulated time, once), save again (6,049 B in 6,903 ms; the worst case in 7,513 ms) and load in 3,559 /
3,973 ms with nobody else leaving. `test_res_live`'s `save_old_gba_flash_slots_keep_250_a_side` loads
the same file natively.

**Memory** (`make -C gba sizes` and `nm`, the tree without and with GBA-500, both built clean; the
EWRAM delta was the same on every tree it was rebased onto; ledger row GBA-500): EWRAM `.bss` free 6,420 -> **50,740 B**
(+44,320 B: `doomo_town` 89,504 -> 47,360 B (the records 76,000 -> 38,000 B, the edges 12,288 -> 6,144 B, +
the id / slot tables 2,000 B), `sim_s` 5,032 -> 2,784 B, the apartments' bits 125 -> 63 B, the old-save
rule's state +134 B: `sv_keep` 125 B and four counters; everything else it needs lives in the record array
during the scan). The freed room is not spent here: what it is used for is the coordinator's call
(OWNER_DECISIONS: first candidates the Talk trait fields and the creator). IWRAM unchanged (resident 11,288
B, `.iwram_bss` 4,088 B, main stack 6,288 B, the overlay slots the same). ROM +11,832 B, measured before G2-EX (`TOWN_RES` looks
the slot up where code read the array, and the old-save scan; `doomo_res_none`, 76 B, is in ROM). **PS1:**
`doomogachi.exe`, `OVL.BIN`, `TEXT.BIN` and `SFX.BIN` byte for byte the tree's without GBA-500 (sha256, both
built with the boot FMV, on every tree it was rebased onto): `_end` `0x801e4fe0`, 110,608 B below the stack top, delta 0 B. **Dreamcast:** the same code
(all 1,000 live); its Spanish table carries the seven GBA-only rows, never looked up there.

**Speed** (libmgba, emulated time; `make -C gba test-speed2 SPEED2="life library story sim" SPEED2_GATES=1`
on the tree without and with GBA-500, S2-10's live card in; the life tour from `make -C gba test-life`, measured
earlier in the landing; drawn fps, work avg / max ms per drawn tick; all four groups pass their gates):

| window | before | after |
|---|---|---|
| life tour: island hub (the sim runs) | 30.1, 14.1 / 33.3 | 30.1, **13.7 / 28.9** |
| life tour: news | 29.2, 32.3 / 36.8 | **30.0**, 27.8 / 32.7 |
| life tour: island menu | 30.0, 28.9 / 38.1 | 30.0, 28.7 / 34.6 |
| life tour: roster | 29.9, 31.5 / 40.5 | 29.9, 31.1 / 40.4 |
| life tour: resident | 29.5, 31.4 / 42.3 | 29.8, 30.9 / 38.9 |
| life tour: apartments | 30.0, 31.3 / 33.6 | 30.0, 30.9 / 32.5 |
| sim: island hub, one interval | 30.0, 14.9 / 33.7 | 30.0, 14.3 / 31.6 |
| sim: shop gifts tab, one interval | 30.0, 29.3 / 36.9 (0 frames over 33 ms) | 30.0, 29.0 / 36.5 (0) |
| sim: citizen picker, one interval | 29.8, 31.2 / 42.3 (18 over 33 ms) | **29.9**, 30.9 / 40.0 (8) |
| sim: pet main, one interval | 29.8, 29.4 / 51.7 (16) | **29.9**, 28.8 / 50.5 (9) |
| life: new island -> hub (the load, under the live card) | 2,249 ms | **1,352 ms** |
| story: title -> new story (the load) | 2,325 ms | **1,431 ms** |
| life: saving (the save freeze, under the live card) | 14,299 ms | **7,178 ms** |
| life: news third tab | 28.2, 33.5 / 36.7 | **30.0**, 28.6 / 30.1 |
| life: black market | 28.5, 33.1 / 42.8 | **29.5**, 32.3 / 39.8 |
| life: cafe counter | 29.7, 30.7 / 39.2 | 29.8, 30.2 / 38.4 |
| life: citizen picker | 29.2, 32.6 / 47.7 | **29.7**, 32.1 / 44.3 |
| life: shop gifts tab | 30.0, 29.8 / 36.4 (2:60) | 30.0, 29.7 / 36.7 (2:60) |
| library: almanac list / move / profile / face | 30.0 / 26.6 / 30.0 / 30.0 | the same (31.6 / 33.9 / 25.3 / 28.4 ms) |
| story: credits | 28.5, 33.0 / 49.0 | 28.6, 31.3 / 48.9 |
| story: credits parade | 24.0, 37.7 / 52.8 | **24.5**, 36.2 / 50.9 |

Of the 100 windows of the four groups 11 draw more frames and 4 fewer: the two loads draw fewer card
pictures because they end sooner, and the care reaction 18.3 -> 17.6 fps (46.0 -> 46.5 ms). In the landing's
last measurement (`life` group, both builds) the shop gifts tab is 30.0 on both (2:60, work 29.8 -> 29.7 ms);
on an earlier tree it drew one three-vblank frame in 60 at the same work (a phase effect). On the trees it was rebased onto before S2-10 no steady-30 window was lost; on one of them the Almanac
list drew one three-vblank frame in 90 at the same 32.8 ms instead (the same kind of phase effect). The life
tour's "hub -> town hall menu" latency moves with the press (pressed 2 or 3 ticks later: 1 / 3 video frames
without GBA-500, 5 / 7 with it, 4 on both 2 ticks earlier): the menu's first 12 ticks take 64-103 ms on both
builds (79.4 ms on average with GBA-500, 86.4 without), and which of them the press lands before is phase.
The sim itself (`sim_per_tick_budget`, natively, with S3-1's pass): at most 58 -> 31 resident / edge visits a
tick, 3.70 -> 1.70 us a tick (a busy host: the visits are the steady number). The credits parade marches the
250 ranks of the GBA's two districts (half as long), its ticker counts to 500.

**Tests.** `make -C core test` (1,000), `make -C core test LIVE=500 BUILD=build-500` and
`make -C core unit SAN=1 LIVE=500 BUILD=build-san500` (the slot and old-save code compiles only at
500, so the sanitizers must run there too) are all green. In the 500 build a test that writes into
the record of an id with no slot fails (`test_main.c` checks `doomo_res_none` after every test); the
tests that fill all 1,000 ids or count 1,000 use the live count, and the goldens of the 1,000-resident
town (concert frames, homes, the news stream, X4's town hash) are compared in the 1,000 build only.

**Left.** The story's own lines still say "a thousand citizens" in a few places (Ep 4.7's "one
thousand and one", the side scripts k_vex / x_solo2, the cutscene's "1000 CITIZENS.") and the S143
title "Population 1000": the story stream's text, the same on every platform. The `HOME` chunk's
visited bits could be by slot on the GBA (62 B) only with a GBA layout of the chunk. The apartment
building keeps 500 rooms a side (`fp_apartments.c` FLOORS x ROOMS, and the creator's home panel draws
all 500) although 250 can be lived in on the GBA (an empty room in a full district says "This side is
full: 250 neighbours."): a smaller building there is the coordinator's or the owner's call. Fewer
residents may also mean fewer sim news items and problems a day: not measured.

## 4. The 2D layer

Mode 4 VRAM ignores byte writes (a byte store writes the byte into both
halves of the halfword), so every primitive writes halfwords or words and
does a read-modify-write for odd pixels through `volatile` pointers (GCC
would otherwise turn the read-modify-write into a byte store).

* `plat_clear`, full-width `plat_rect`: DMA 3 fills.
* `plat_rect`: ARM (`video_loops.s`): odd ends read-modify-write, then
  halfword alignment, 16-byte `stm` bursts and words. The core's UI draws
  thousands of small spans per frame, so the per-row cost is kept low.
* `plat_text`: the 5x8 core font is transposed at boot into IWRAM; each
  glyph row is written with at most two aligned 32-bit read-modify-writes.
* `plat_image`: 8bpp, index 0 transparent, integer scale 1..4, flip,
  silhouette and drop-shadow; opaque pixel pairs are written without
  reading.
* `plat_shade_rect`: through `doomo_colormap[level]` (copied to the IWRAM
  stack for areas of 256 pixels or more).
* `plat_checker`: 50% checkerboard rows (the UI's soft band seams) as
  word masks, one call instead of one `plat_rect` per pixel.
* `plat_line`: Bresenham, horizontal / vertical runs use the rect path.
* Colour index 0 is "transparent" in images; as a fill colour it is
  replaced by `PAL_BLACK`.

All primitives clip against the screen and do nothing during the skipped
catch-up ticks (`gba_nodraw`, see pacing).

### Speed pass 2: measured (libmgba, `harness fps` / `profile`)

The game ROM's title screen, which the user reported as very slow,
measured with `gba/build/harness --script` (`fps` prints logic ticks/s,
drawn frames/s and the CPU work per drawn tick):

| scene | drawn fps | work / tick | hot spots (profile) |
|-------|-----------|-------------|---------------------|
| title, logo drop | 19-21 | 39 ms | |
| title, idle | 13-14 | 55-57 ms | `vid_blit` 11%, chibi re-render (`capsule_plain`, `pc_finish_lines`, `sh_span`) 22%, `vid_rect_narrow` 9%, `vid_text` 8% (outline text = 5 passes), `gba_udivmod` 4% |
| title, menu open | 11-12 | 62-66 ms | + `roster_find` 6% (now cached per parade turn) |

The GBA title is not the shape-cache overflow the PS1 had (its scale-3
letters fit the 640-rect pool, which is kept at that size for EWRAM's
sake); it is bound by the two animated chibis (one sliced render step
per tick, ~10 ms), the figure blits and ~1,000 small rects per frame.
Candidates, by payoff: a run-list blit for cached figures (skip
transparent runs instead of testing pixels), a `plat_text` outline pass
drawn once from a dilated glyph mask, caching the static sky / hills
layer and DMA-ing it, and replacing the `%` / `/` in the per-frame title
maths with shifts and tables. The harness now also parses the core's
`scene: set / push NAME` log lines, so `expect-scene` works in game-ROM
scripts.

### Speed pass 3 (libmgba, `harness fps`, game ROM, every scene of the tour)

Drawn frames per second and CPU work per drawn tick (the pacing shows
a frame every second vblank at best, so a tick over 33 ms halves the
rate): the HEAD before the pass against after it. Pixel for pixel the
same (the UI gallery pages, options, news, library and creator shots are
byte-identical; the native raster tests check the new arithmetic).

| scene | before | after | notes |
|-------|-------:|------:|-------|
| title, logo drop | 20.1 / 38.8 ms | 21.8 / 34.4 ms | |
| title, idle | 13.5 / 58.0 ms | 14.5 / 44-51 ms | hills cached, outline text in one pass, blit fast path (the pair / theme vary between runs) |
| title, menu open | 12.3 / 59.7 ms | 13.9 / 52.6 ms | |
| apartments | 24.0 / 35.6 ms | **30** / 33.4 ms | |
| new island | 21.0 / 37.9 ms | 23.4 / 35.8 ms | |
| studio / play | 24.7 / 35.0 ms | 27.8 / 34.1 ms | |
| library | 16.0 / 56.1 ms | 17.3 / 53.8 ms | |
| creator | 13.5 / 58.2 ms | 13.4 / 54.5 ms | `unlock_find` per field (creator module) |
| shop, roster, resident | 21-27 | 21-27 | 35-41 ms |
| mg whack / gallery | 13.9 / 12.0 | 14.2 / 12.0 | 65 / 75 ms: thousands of 1-pixel rects (minigame module) |
| island hub / town hall menu | 7.5 / 5.5 | 7.5 / 5.6 | 96 / 139 ms: ~2,100 rects + building blits |
| pet, exorcism, concert, dialogue | 6.3-8.9 | 6.6-8.9 | 90-120 ms: the modules' own drawing + chibi re-renders |
| 3D (combat, breaches, arena, overworld) | 8.8-12.7 | 8.7-12.9 | 70-96 ms, raycaster bound |

What changed on the GBA (all exact; IWRAM keeps its 6 KB main stack with
176 bytes to spare, EWRAM is within 200 bytes of before, 8.3 KB free):

* `plat_text_outline` (platform.h; `ui_text_outline` calls it): the
  outline is one pass of 7x11 dilated glyph masks (dilated per glyph
  drawn from the transposed font, ROM code since IWRAM is full) plus the
  text, instead of ten `plat_text` passes.
* `vid_blit`: a scale-1 unflipped path reads source pairs straight from
  the row (no column table), the common case of every cached chibi,
  building sprite and crowd silhouette; `plat_rect`: a one-pixel fast
  path (dots, sparkles, stars) with no stack frame.
* The DMA fills' source word (`plat_clear`, full-width rects) lives in
  IWRAM: DMA re-reads a fixed source for every word, and an EWRAM read
  costs 6 cycles against 1 (a 38 KB clear was 2.5 ms slower).
* Core: ellipses and flat hearts without a square root or division per
  row, `fx_dist` with the 32-bit root, the title's hill heights computed
  once (120 software divisions a frame), a memo in front of the portrait
  cache scan.
* Harness: `expect-scene` mirrors the core's scene stack, so it is right
  after a `pop` (it reported the popped scene before); `make -C gba test`
  rebuilds `build/harness`, a plain `make` does not.

The GBA's slow screens are the scene modules' own drawing: the island
hub issues ~2,100 small rects a frame (land spans, roads, decorations,
walkers) and the minigames thousands of 1-pixel rects, the dialogue /
exorcism / concert / pet redraw their whole stage each tick and
re-render a chibi phase in slices (one group per tick, ~12 ms), and the
3D scenes are raycaster bound. The next steps there are structural:
a static land layer for the island drawn once (needs ~31 KB that EWRAM
and VRAM do not have at once), dirty-rect redraws of the static parts
of the dialogue / pet / concert stages, and a stand-in image while a
chibi's new expression renders in slices.

### Speed pass 4: baseline (G1, `make -C gba test-speed`)

One command measures every target scene: `make -C gba test-speed` plays
`harness/scripts/speed_tour.txt` on the game ROM (about 21 s of wall
time), fails if a scene drops below its `expect-fps` floor (about 85% of
the numbers below), writes `build/speed_tour.log` and
`build/shots/speed/*.png`, and prints the table with
`tools/speedtable.py` (standard-library Python). It is not part of
`make -C gba test`. Every scene settles for 200 logic ticks, is measured
over 130, is shot, and then the frames of the next 30 ticks are hashed
(`vhash-seq`, below). The tour runs `sync on 61` (tick-exact from
absolute tick 61 on) with `seed 1` before every scene, so a ROM gives
byte-identical numbers and hashes on every run.

The numbers belong to this exact script: every scene's ticks are
absolute, and a scene's cost depends on the tick it starts on and on the
scenes before it (the town, the concert's generated show: `wait 7` before
the concert moves it from 12.0 to 12.9 fps, and playing the concert first
drops the hahaland visit from 16.9 to 13.6). Adding or removing scenes or
waits therefore moves every later scene's numbers and frames; changing an
`expect-fps` floor moves nothing.

Baseline, `959acc8` + G1 (game ROM 3,668,820 bytes):

| scene | how the tour gets there | logic ticks/s | drawn fps | work avg / max ms |
|-------|-------------------------|--------------:|----------:|------------------:|
| title | `scene TITLE` | 29.9 | 27.6 | 27.7 / 62.4 |
| hahaland visit | `scene STORY 10` | 29.8 | 16.9 | 52.1 / 52.6 |
| overworld pause | the visit, START | 18.4 | 10.5 | 91.5 / 145.6 |
| hellvile visit | `scene STORY 11` | 30.1 | 22.7 | 37.7 / 39.5 |
| park visit | `scene STORY 12` | 29.9 | 22.1 | 37.5 / 39.8 |
| invaded | `scene STORY 219` | 14.9 | 8.6 | 113.6 / 132.3 |
| story map + dialogue | `scene STORY 110` | 30.0 | 15.0 | 53.6 / 55.4 |
| concert | `scene CONCERT -2` + the setup keys of `concert_solo.txt` | 21.3 | 12.0 | 59.8 / 76.7 |
| combat first person | `scene TITLE`, `push COMBAT 3` | 16.4 | 9.8 | 84.7 / 162.7 |
| combat third person | the same, SELECT | 16.2 | 9.6 | 84.3 / 186.1 |
| house plain | `scene HOME -1` | 30.0 | 30.0 | 10.0 / 12.0 |
| options | `scene TITLE`, `push OPTIONS 0` | 30.0 | 30.0 | 25.1 / 27.2 |
| island hub | the New Island keys of `fp_island.txt` | 12.5 | 7.5 | 96.8 / 97.3 |
| island town hall menu | the hub, A | 11.1 | 6.7 | 108.7 / 131.0 |
| pet | `push PET` over the island, A, START | 17.4 | 10.3 | 67.4 / 94.9 |

G5 added a scene after the park visit, the map walk (the park visit with
RIGHT + DOWN held, so the camera scrolls on both axes while the frames are
measured and hashed): every later scene starts on other ticks than in the
table above, so a parity base must be recorded with the current script
(below). Section 6b has the G5 numbers.

Where the time goes (the profiling pass of 2026-11-01 on `959acc8`:
`harness fps` and `profile`, plus temporary `gba_cycles()` marks around
the draw regions; the marks are a local patch and are not in the tree):

| scene | fps / work ms | breakdown |
|-------|--------------:|-----------|
| title | 28.4 / 27.2 | |
| hahaland visit | 16.6 / 52.7 | ground 13.7, billboards 23.7 (24 sprites, 28,466 px, only 7 distinct images), blocks ~6, HUD 4.1 (objective pill 2.5, clock 1.5), logic 3.1 |
| hellvile visit | 22.2 / 38.1 | ground 13.0, sprites 11.0 (16, all on the tinted slow path), HUD 4.1 |
| park visit | 21.9 / 38.0 | ground 15.0, sprites 9.8 (31k px), `owfx_world` 1.5, HUD 4.1 |
| invaded | 8.3 / 114.7, logic 14.4 ticks/s | `ow_sprite` 77.2 for 47 tinted sprites (45,293 px, 23 distinct images, 20.8 KB as padded 8bpp, max 46x49), ground 15.2, HUD 4.3, toast 2.7, logic 6.9 (`ownpc` 2.5, `find_interactables` 1.8) |
| story map + dialogue | 15.0 / 54.0 | blocks / raised cells ~30, sprites 9.9, HUD 4.4, `dlg_draw` 5.5 |
| island hub | 7.5 / 94, logic 12.5 ticks/s | `fp_island_draw_map` ~100 per drawn frame, `town_count(-1)` 3.0 every frame, `fp_ticker` 2.3, `fp_hud` 3.3; profile: `vid_rect_narrow` 9.7%, `fp_island_draw_map` 9.6%, `put` 8.2%, `town_count` 6.2%, `vid_blit` 5.7%, `vm_span`/`vm_flush` 9% |
| island town hall menu | 6.7 / 107 | map 82 + menu window 41.5 |
| combat first person | 9.5 / 86, logic 15.8 ticks/s | r3d 46-50, HUD 22.7-28 (weapon view 10.3, health + ammo panels 12.3, top left/right 5.5), other drawing ~20, logic 9 (`fx_dist` 10.9%, `__muldi3`, `__udivmoddi4`) |
| combat third person | 9.5 | HUD 9.8 |
| concert | 15.0 / 51.5 | `vid_blit` 32%, `plat_checker` 12% |
| pet | 10.6 / 65.6 | `lcd_rect` 19%, `fx_isqrt` 14.5% (per pixel), `lcd_sprite` 8%, `egg_fill` 6.7% |
| house plain | 30 / 10.0 | |
| options | 30 / 24.9 | |

On the maps the HUD costs 4-5.5 ms and the dialogue box 5.5 ms; the maps
themselves cost 28-98 ms (the per-pixel billboard blit, ~0.8 us/px and
~1.7 us/px on the tint / night path; ~190 cached 16x16 ground tiles copied
per frame at ~74 us each with no cache misses; the block fronts and tops).
In combat the HUD is a third of the frame. The pacing never skips two
ticks in a row, so a frame over 66 ms slows the game itself: the island,
the invaded map, the pause panel and combat run below 30 logic ticks/s.

The tour agrees with the profiling pass within 5% on every scene except
the concert (12.0 fps / 59.8 ms against 15.0 / 51.5): its show (lyrics,
crowd) is generated, and the tour's pinned seed and entry tick give a
dearer show than the profiling run's. The same ROM measured 15.0 / 51.3
with a different show while the tour was being written. The overworld
pause is new (no earlier figure).

#### G2: the overworld in Mode 4, exact (`make -C gba test-speed`)

G2 sped up `plat_overworld` without changing the display mode or a pixel
(section 6 has the how). `make -C gba test-speed SPEED_BASE=` against its
merge base (`6714f43`, H6), both ROMs on the same tour:

| scene | logic ticks/s | drawn fps | work avg / max ms | base fps | base avg / max ms |
|-------|--------------:|----------:|------------------:|---------:|------------------:|
| hahaland visit | 30.1 | **26.9** | 34.3 / 35.5 | 16.9 | 52.1 / 52.6 |
| overworld pause | 22.8 | 12.5 | 75.2 / 127.8 | 10.5 | 91.5 / 145.6 |
| hellvile visit | 30.0 | **30.0** | 23.8 / 24.9 | 22.7 | 37.7 / 39.4 |
| park visit | 30.0 | **30.0** | 26.6 / 28.4 | 22.1 | 37.5 / 39.8 |
| invaded | **30.0** | **15.2** | 53.4 / 68.7 | 8.6 (14.9 ticks/s) | 113.6 / 132.3 |
| story map + dialogue | 30.0 | 24.0 | 36.1 / 37.3 | 15.0 | 53.6 / 55.4 |
| every other scene | | unchanged | | | |

All 15 scenes' 450 hashed frames are identical to the merge base's.

After the rebase onto G5, HART, C1 and H4 (`d5181cb`, the 16-scene tour with
the map walk), against that tip's ROM, with `CV_TILES_WIN` retuned
(section 6b; at G5's 250 the tile frames held hellvile at 23.3 fps and
park at 25.2):

| scene | logic ticks/s | drawn fps | work avg / max ms | base fps | base avg ms |
|-------|--------------:|----------:|------------------:|---------:|------------:|
| hahaland visit | 30.0 | **26.1** | 34.7 / 38.1 | 17.1 | 52.4 |
| overworld pause | 22.5 | 12.3 | 74.8 / 128.3 | 10.4 | 92.4 |
| hellvile visit | 30.0 | **30.0** | 24.1 / 26.6 | 23.3 | 34.6 |
| park visit | 30.0 | **30.0** | 27.0 / 31.7 | 22.1 | 37.7 |
| map walk | 30.0 | 29.0 | 28.4 / 47.7 | 23.3 | 37.6 |
| invaded | 29.5 | **15.2** | 54.3 / 69.2 | 8.5 (14.7 ticks/s) | 114.3 |
| story map + dialogue | 30.1 | 22.7 | 37.8 / 42.6 | 15.0 | 55.5 |
| every other scene | | unchanged | | | |

All 16 scenes' 480 hashed frames are identical to the tip's. The invaded
map's logic rate reads 29.5 ticks/s here (30.0 on G2's own base): the
tip's content costs the core a little more there, and the worst frame
(69.2 ms, `build_billboards()`) still decides it (G11). The
gates (hahaland >= 24 fps, hellvile and park >= 29, invaded >= 15 with 30
logic ticks/s) hold; the tour's floors are now 24 / 29 / 29 / 15 (and 11
for the pause, 20.5 for the story map). The invaded map's worst frames
(68.7 ms) are its core's: every ~18 drawn frames `build_billboards()`
(`core/src/overworld.c`) takes ~20 ms instead of 4 (a sprite-frame
rebuild), on top of `plat_overworld`'s 36-38 ms; it is the one thing
between that map and a steady 15 fps margin (G11). The `shot`s of the
hahaland, invaded and pause scenes differ from the base's: a `shot` in
sync mode shows whichever frame the speed put on screen (section 4,
above), the hashed frames do not.

Where the overworld's time went (temporary `gba_cycles()` marks, per
drawn frame, base -> G2): hahaland ground 13.7 -> 8.1 ms, sprites 23.7 ->
13.7 ms (24 sprites, 28,466 px); hellvile sprites 11.0 -> 5.2 ms; park
sprites 9.8 -> 6.1 ms (31,084 px); invaded sprites 77.2 -> 24.6 ms (47
sprites, 45,284 px; 4 table builds a frame); the story map's blocks ~30 ->
~16 ms.

Exactness beyond the tour: a sweep of every story beat (`scene STORY
100+b` by day and `200+b` at night, b = 0..65, every tick drawn and
hashed from the scene's entry: `vhash-seq 70`) gives 132 x 70 = 9,240
frames identical to the merge base's; and `make -C gba test-ow` (part of
`make -C gba test`) checks 2,400 random sprites, including the mirrored,
translucent, scaled and clipped cases the maps rarely show. A sweep that
waits before hashing (`wait 60`, then `vhash-seq 10`) differs in 8 of
the 132 scenes, in both directions, while every-tick hashing of the same
scenes matches: the core keeps some state per *drawn* frame (sparkles,
the invaded portal's animation), so a ROM that skips different catch-up
ticks before the window draws a different state. That is a core
property, not a renderer one; parity checks must hash from the scene's
first tick, as the tour's windows do after its settle.

#### Frame parity between ROMs (`vhash-seq`, `SPEED_BASE`)

A speed package must not change a pixel. The harness hashes the frame
mGBA puts out (`vhash`: FNV-1a of the 240x160 output as BGR555), which is
the same whatever the display mode, unlike a CRC of a Mode 4 VRAM page.
`vhash-seq 30 LABEL` hashes the frames of the next 30 logic ticks: the ROM
draws every tick meanwhile (mailbox `draw_all`, no catch-up ticks), and
every frame is tagged with the tick that drew it; the harness fails the
run unless each of the 30 ticks presented exactly one frame. With `sync
on` the harness holds the ROM at the end of every wait (mailbox
`hold_at`, see section 9), so keys and commands land on the same tick in
every ROM however fast it draws; with `seed 1` equal ticks are equal game
states, and two ROMs' frames compare tick for tick. A single `vhash` is
not for parity: it hashes the last frame presented, which depends on the
ROM's speed (catch-up ticks), and in sync mode it shows the frame before
the held tick's flip (`shot` too).

The parity check (`tools/speedtable.py --parity` / `--compare`) is exact:
for every hashed scene of either log, both logs must hold all 30 frames
(no gap, no vhash-seq error), the same ticks, and identical hashes. A ROM
that enters a scene a tick late, drops a presented frame or freezes the
display fails; so does a base log from an older harness (no frame count)
or from a different tour script (other ticks: the report names a tick
shift under which the frames would match, as a hint).

To prove a package exact, run the package's own tour script on its merge
base, keep the log, and run the package against it:

```sh
cp gba/harness/scripts/speed_tour.txt /tmp/tour.txt   # the package's tour
git checkout --detach $(git merge-base HEAD <target branch>)
make -C gba test-speed SPEED_SCRIPT=/tmp/tour.txt SPEED_GATES=0 SPEED_LOG=/tmp/base.log
git checkout -                       # back to the package
make -C gba test-speed SPEED_BASE=/tmp/base.log
```

`SPEED_SCRIPT` plays the package's script on the base ROM, so both logs
hash the same ticks even when the package added scenes or waits;
`SPEED_GATES=0` (harness `--no-fps-gates`) reports a floor the base ROM
misses (a package that sped a scene up raises its floor) instead of
stopping the tour. The table then shows the base's fps and the change per
scene, and every hashed frame must be identical (`parity ... ok: 30
frames identical`); `tools/speedtable.py --compare A.log B.log` prints
only the parity. Use the merge base, not a fixed baseline ROM: script and
text changes alter dialogue frames. The base needs G1's harness (and its
fixes: `SPEED_SCRIPT`, `SPEED_GATES`, the exact check); a ROM from before
G1 has no `hold_at` / `draw_all`, and `sync on` and `vhash-seq` refuse it.

Checked when G1 landed, on the committed tour: two runs of one ROM give
byte-identical logs (15 scenes, 450 frames); a ROM with a busy loop at
boot and 8.9 ms of extra work per drawn tick (a temporary patch) drew
7-12% fewer frames, yet all 450 hashed frames matched the base ROM's at
the same ticks; a ROM that flips two pixels on one tick in 64 failed in
the 9 scenes whose 30-tick window holds such a tick and passed the other
6; a ROM that skips presenting one tick in 64 even under `draw_all` failed
the harness at the first such window ("29 frames from ticks ..."); and
logs edited to shift a scene's frames by one tick, or to keep 10 of its 30
frames, fail the parity check.

### Speed package SP1: combat billboards, unlock lookups, news icons, profile names (2026-11-08)

Four exact steps from the 2026-11-08 speed audit (X5, X3, X2, T1), measured on the game ROM against its merge base
`b080562` (re-measured after the rebase; identical to the first base `4851147`) with the same harness and scripts (speed tour `make -C gba test-speed`, life tour `make -C gba test-life`,
the creator scene of `ps1/harness/scripts/perf_creator.txt` played on the ROM, `harness/scripts/entry_parity.txt`):

* **X5, combat:** `combat_build_view`'s billboard pass called `fx_dist` (a 64-bit root in THUMB) for every actor
  every frame. `combat_bb_sort()` (`core/src/combat.c`) culls with the exact squared test, sorts by a 32-bit key of
  the squared distance and takes a root only when two actors' distances agree to within ~2^-12 of a unit (the old
  sort kept equal `fx_dist` values in index order; the root decides those ties exactly). The squares are 16-bit-half
  multiplies on the GBA (no `__aeabi_lmul`). Test `x5_billboard_sort_matches_the_fx_dist_sort` (4,000 layouts, ties,
  near-ties, the cull and flash rings).
* **X3, unlocks:** `unlock_find()` scanned ~640 entries of 16 tables for each locked option a menu drew, every frame.
  It now binary-searches `core/gen/unlock_index.c` (const, ROM; written by `core/tools/ulgen.c` in `make -C core gen`,
  checked against the registry at first use: a stale index makes `unlock_find` scan as before). Not on the PS1 (its
  EXE is RAM). Test `x3_unlock_index_matches_the_scan`.
* **X2, news:** the Herald classified each visible headline with up to 33 `fp_strcasestr` scans per row per frame;
  `fp_news_icon()` (`core/src/fp_news.c`) does the same test in one pass (keywords indexed by first letter). Test
  `x2_news_icon_matches_the_strcasestr_chain`.
* **T1, profile names:** the IWRAM overlay groups share one slot, so the harness used to name a 3D-group PC after
  whichever 2D-group function sat at that address (`put_row`, `lay_of`, `canvas_row` in combat). `gba/Makefile`
  (`NM_SYMS`) now writes `build/doomogachi.ovl` next to `doomogachi.nm`, and `profile` names a slot PC by the group
  that is loaded (`ovl_cur`): the combat profile reads `r3d_flat_loop` 19.0%, `r3d_column_asm` 6.9%.

| scene | logic ticks/s | drawn fps | work avg / max ms | base fps | base avg / max ms |
|-------|--------------:|----------:|------------------:|---------:|------------------:|
| combat first person | 19.2 | **11.1** | 76.4 / 107.7 | 9.8 (16.0 ticks/s) | 83.7 / 161.1 |
| combat third person | 18.5 | **10.8** | 73.6 / 118.7 | 9.8 (16.2 ticks/s) | 81.3 / 100.7 |
| options | 30.0 | 30.0 | 24.9 / 25.9 | 30.0 | 26.3 / 27.1 |
| creator (new citizen) | 28.2 | **14.4** | 50.6 / 69.3 | 12.9 (23.8 ticks/s) | 57.6 / 108.1 |
| life: news | 30.0 | **30.0** | 30.9 / 34.3 | 20.0 | 39.7 / 43.1 |
| every other scene of both tours | | unchanged (+-0.2 ms) | | | |

Profiles (`profile`, game ROM): combat `fx_dist` 13.8% -> 0 (`combat_bb_sort` 3.1%); creator `unlock_find` 13.0% ->
under 1%; news `fp_strcasestr` 29.7% -> `fp_news_icon` 3.7%. RAM: EWRAM and IWRAM unchanged (`.bss` 257,764 B,
`.iwram` 11,176 B); ROM +4.5 KB (the index 3.9 KB).

Parity: 15 of the speed tour's 16 hashed windows are identical to the base's. The island hub's window differs
because it starts 200 ticks after the hub's entry and the hub keeps per-*drawn*-frame state (the I10 slices and
hold, see the G2 note above): the base skipped other catch-up ticks there. Hashed from each scene's first tick
(`vhash-seq` with every tick drawn: `harness/scripts/entry_parity.txt`, compared with `speedtable.py --compare`), combat first and third person (210 ticks),
options (90), the creator through eight list and tab moves (190), the New Island screen, the hub (120) and the
news with its cursor and page (130) are all identical to the base's; so are all 1,810 screenshots of the native
runner scripts at both resolutions.

What is left is outside SP1: combat is the r3d floor and column loops (~30% of the frame; G-C1 / G-C2), the creator
is rects and chibi renders (X1), and the news screen now holds 30 with ~2 ms to spare.

### Speed package SP4: pet LCD, life menus, LYRICS (2026-11-08)

Speed audit G-P1 + G-L1 + G-S1, all exact (the same pixels): native per-frame framebuffer hashes (`runner
--frame-hash FILE`, new) of every runner script and journey at 240x160 and 320x240 match the tree before (226 runs,
200,435 frames after the rebase onto the clarity work), and the SP4 tour's 13 `vhash-seq` windows matched on the ROM
before the rebase.

* **G-P1, pet (`core/src/pet_scene.c`):** the 64 x 44 LCD is drawn into a dot buffer (one value a dot, 2,816 B in
  `pet_gfx.c`'s scene scratch) and goes out once a frame through `plat_dots` (`plat_ext.h`): the GBA expands it in
  one ARM loop (`src/dots.c`, s = 2: a pair of dots is one word, stored on both pixel rows); native and PS1 draw runs
  of rects with the dot-gap rule (`pet_dots_rects`, test `pet_lcd_rects_match_per_dot`). The sprite and its shadow
  are composed once into a dot overlay; the shell's three eggs (480 rows) go to `plat_hshapes` (one ARM loop into
  the same `vid_rect` fills in the same order); the backdrop leaves out the biggest rect inside the rim egg; the
  bezels skip the rect the LCD covers; the last four rendered pet images are kept (a render was a 5 ms hitch); under
  the full-size Boredex the LCD (and the bezels where they fit under it) are not drawn.
* **G-L1, life menus:** apartments draw the sky only beside the tower; roster and resident leave the backdrop out
  under their big window (`ui_backdrop_hole`, inset 4 px from its r = 4 corners).
* **G-S1, LYRICS (`core/src/studio_words.c`):** each line's three colour strings are built a syllable at a time
  (checked against the old function on 400,000 random lines).

The ARM loops are the IWRAM overlay's new UI group (`.ovl_ui`, 388 B, section `.iwram_ui`, `IWRAM_UI_CODE`):
the pet uses none of the other groups. EWRAM unchanged (the buffers are scene scratch).

| scene (SP4 tour, `harness/scripts/sp4_tour.txt`) | drawn fps | work avg / max ms | before SP4 (fps, avg ms) |
|-------|----------:|------------------:|---------:|
| pet main | **30.0** | 28.3 / 32.0 | 12.8, 54.6 |
| pet cursor moving | 29.5 | 28.7 / 48.6 | 12.7, 56.2 |
| pet health | 29.7 | 30.1 / 41.9 | 12.0, 56.8 |
| pet Boredex | **30.0** | 22.2 / 24.5 | 9.1, 82.9 |
| pet-care boss | 28.6 | 28.7 / 48.3 | 13.3, 53.0 |
| life roster | 29.8 | 30.8 / 44.4 | 24.2, 36.2 |
| roster cursor moving | 19.8 | 41.4 / 92.2 | 17.4, 45.4 |
| life resident | 29.3 | 31.1 / 39.8 | 24.1, 36.5 |
| life apartments | **30.0** | 30.6 / 33.7 | 24.3, 35.2 |
| studio LYRICS | **30.0** | 32.4 / 33.8 | 25.2, 34.6 |

"After" is the rebased tree (with the clarity and SP1 / SP2 work under it); "before" is the SP4 base `7729ada`, so
the roster and resident gains are partly SP2's. Speed tour (`make -C gba test-speed`): pet 28.5 drawn fps (its
window includes the scene's entry). Left: the roster's cursor moves (19.8: the list rows and chibis redraw; G-L1's
retained window body is not done), the resident just under 30 (29.3), the pet's cursor and boss frames with a
48 ms worst frame (a new pet image render).

### Life tour (M0, `make -C gba test-life`)

The free-play screens the life sim lives on, in the game ROM
(`gba/harness/scripts/life_speed.txt`, a Hellvile Park Classic island
with seed 1): each screen settles for 200 ticks and is measured over 130
(`fps`), and the press that opens it is timed with `latency` (section 9):
video frames from the press until the output first differs from the same
ROM's unpressed frames. The `expect-fps` floors are about 85% of these
numbers. Not part of `make -C gba test`, like the speed tour. The press
budgets of the same journeys are native (docs/GAME_DESIGN.md 4.1).

| Screen | logic ticks/s | drawn fps | work avg / max ms | opening press | latency |
|---|---|---|---|---|---|
| island hub | 12.5 | 7.5 | 97.0 / 103.8 | (cursor DOWN / UP) | 13 / 9 frames (218 / 151 ms) |
| news (L) | 30.0 | 20.1 | 38.3 / 40.5 | L on the hub | 7 frames (117 ms) |
| island menu (Town Hall) | 10.8 | 6.4 | 110.5 / 131.5 | A on the hub | 13 frames (218 ms); its cursor 11 (184 ms) |
| Citizens (roster) | 30.1 | 25.0 | 35.6 / 52.0 | R on the hub | 13 frames (218 ms); its cursor 3 (50 ms) |
| a citizen (resident) | 30.1 | 22.2 | 38.0 / 54.7 | A in the roster | 3 frames (50 ms); its cursor 3 (50 ms) |
| Hillvile Towers (apartments) | 28.5 | 20.8 | 38.6 / 60.6 | A on Browse homes | 8 frames (134 ms); its cursor 6 (101 ms) |

The island hub and its location menu are the slow ones: they draw the
whole bitmap map every tick (about 100 ms of work, 6.5-7.5 fps, and the
logic falls to 11-12.5 ticks/s), so a press there shows up 150-220 ms
later; every screen pushed over the island runs at 30 logic ticks/s and
answers within 50-135 ms. (Measured on G7's tree; a cursor's latency
moves by a frame or three with where its press lands in the 30 Hz tick.) G8 (the island on the tile backend) and LS-IN
(the press latch) are the packages that move these numbers.

### Speed tour 2 (SA2, `make -C gba test-speed2`)

The scenes the speed tour and the life tour do not visit, one script per group in
`gba/harness/scripts/speed2_GROUP.txt`: `fair` (the seven Fun Fair minigames: title card, the bot on Sweet and
Hellfire), `fishcook` (fishing, the kitchen), `library` (every wing, the Field Guide), `action` (the Hell Breach
level select, intro cards, pause menus, the arena and arena-mode cards and results, the workshop and welding),
`dream`, `house` (Build, the catalog, a turn, Photo, Live, the Score panel, Hold the Door, a visit, HomeMart),
`studio` (the choir picker, STAGE, FILE, the song book, templates), `creator` (all nine tabs and each tab change,
the grids, swatches, the START menu), `life` (the new-island load, family dashboard and add-member wizard, play-as,
every Options page, Save / Load and a save, care popups, the shops, news tabs, graveyard, Unlocks, the picker) and
`story` (first-boot questions, title -> New story, the quest log's six tabs, the cutscenes, the credits) and `sim` (S3-1: the
hub, the shop's gifts tab, the citizen picker and the pet, 1,200 ticks each so a whole sim interval is inside every window). Each window
is `fps start` / `wait N` / `fps GROUP: NAME` after `seed 1` and a scene command, with `sync on`, so the numbers
repeat exactly. `make -C gba test-speed2 [SPEED2="fair house"]` runs them with `--worklog` and prints one table per
group (`tools/speed2.py table`); `make -C gba profile-speed2` adds a PC profile after every window
(`gba/tools/profile_report.py`). Reports by default; the results and the fix packages are in the speed audit 2
(SPEED_AUDIT2.md of the speed wave 2). A window a landed package raised closes with `expect-fps MIN LABEL` instead of
`fps LABEL` (S2-1 onwards); `make -C gba test-speed2 SPEED2_GATES=1` fails a run under any of those floors
(`tools/speed2.py` reads both closings, so the PS1 and Dreamcast conversions are unchanged). (S2-11) A window may follow
its closing with `expect-gap MS` (no presented frame of the window over MS ms: 34 is two vblanks); `speed2.py` leaves
it out of the PS1 and Dreamcast scripts. Like `expect-fps` it only reports under `--no-fps-gates` (the default of `test-speed2`); `make -C gba
test-optvol` (`options_volume.txt`, no `--no-fps-gates`) keeps its `expect-gap` a hard gate. The `sim` group (S3-1) uses it with 51.

Every `fps` line is now followed by `harness: gaps LABEL: vblanks-per-frame histogram 2:N 3:N ... max M (ms) at
tick T`: the presented frames by the vblanks each one stayed on screen (2 = 30 fps, 3 = a 50 ms frame, 4+ = 67 ms
and more), counted from the mailbox's `drawn` word. Read it rather than the work per tick: a tick of 34-38 ms of work
can still flip on its second vblank when it ends inside the vblank lines (`video_flip`), so "work over 33.4 ms" over-
counts dropped frames, and a run of them is what the histogram shows as 3s. The same scripts play on the PS1
(`ps1/harness/speed2.sh`, docs/PS1.md) and the Dreamcast (`dc/harness/speed2.sh`).

### Speed wave 2: S2-1, the modal hold (2026-11-08)

The speed audit 2's cause C1: a modal (a card, a popup, a menu) over a scene whose picture does not change while it
is up, but the scene beneath was re-composed and re-dimmed 30 times a second (house catalog 57.7 ms a tick, creator
START menu 70, library cards 43-66, studio popups 45-62, shop quantity 60, care popup 58, fair title cards 56-61).

**How.** One core helper, `ui_modal_hold(KEY, ok, x, y, w, h)` / `ui_modal_hold_end()` / `ui_modal_full(KEY, ok)`
(`core/include/doomo/ui.h`, `core/src/ui.c`). A scene's draw asks first; `ok` is its own "the modal is up, fully
popped, nothing under it moves". After one full frame with `ok` was presented, the next drawn tick calls
`plat_hold_frame(2)` (the pause panel's P2/P3 path, `gba/src/hold.c`: the shown Mode 4 page is DMA-copied into the
other one, so both carry the settled, dimmed frame) and from then on the scene draws only its modal: every UI shade
is cut to the window rect (`ui_shade_clip`) and `ui_window_shadow` skips the shadow of a window with exactly that
rect, so the window repaints over itself with the same pixels and nothing is dimmed or shaded twice. A dialogue box,
a tip card, an overlay scene drawn above (`scene_drawn_above`, SP5), a scene change (`scene.c` resets the state), a
tile frame, or `ok` going 0 (a cursor move that changes something outside the window, the modal closing) go back to
the full frame; the next settled frame is held again. Toasts may come and go over a held modal: the marked frame's
toast band is copied with `plat_strip` (SP3) before the toast draws, and each held tick puts it back before the
modal and the toast draw again (not in the house: its roof tables share those VRAM gaps, `ui_modal_no_band`; its
hold waits for the toast to go). Callers ask on every drawn tick (`ok` 0 when the modal is closed); a draw that
bails out (`plat_clear` on a lost scratch) releases first.

**Where.** The house Score panel and the list modals (catalog, themes, blueprints, rooms; the room renderer is not
called, so the room sees a frame gap and recomposes when the menu closes; the HUD bands repaint, they are opaque),
every library detail page (bestiary, almanac, weapons, items, trophies, gallery, Field Guide; page turns hold too,
`lib_detail_hold`, the weapons wing's Cute / Brutal label is its signature), the studio's popups and citizen picker,
the shop's quantity popup, the care tab's Feed / Give popup, the creator's START menu (only while no portrait job is
under way), and the Fun Fair title cards (held whole until the tier changes; a new tier is one full frame).

**Pixel-changing, by the owner's speed defaults (held frames), GBA only.** While a modal is held the dimmed scene
under it stands still: the backdrop's drifting dots and hearts, the house's animated pieces in the margins, the
studio choir's bounce, the shopkeeper's bob. The fair title card's idle motion (bulbs, bunting, the host's bob, the
selected tier's bob, Hellfire's embers) stops between tier changes. The window's inside is the same picture as a full
frame on every tick: `core/tests/test_modal_hold.c` plays the shop popup, a library page turn, the house catalog and
a fair title card with holds on and off and compares the window's inside tick for tick, checks that a held tick is
the previous one everywhere outside the window, and that a toast over a held popup leaves no trace. The hold is on by
default on the GBA only (`ui_modal_hold_enable`): the PS1 compiles it out (`ui.h` macros; resident RAM and the
overlay slot byte-identical, 66 KB below the stack top with the boot FMV, the same as without S2-1), the Dreamcast and the native runner keep
drawing every frame (they hold 30 there; their pictures and goldens are unchanged).

**Measured** (libmgba, `make -C gba test-speed2`, on `6c1d937` + S2-1; drawn fps, work avg ms):

| window | before | after |
|---|---|---|
| house: catalog modal / cursor move | 15.0 / 57.7 | **30.0** / 17.9 |
| house: Score panel | 20.0 / 45.0 | **30.0** / 13.1 |
| library: bestiary jar, weapons plan, items card, trophy page, gallery tiled | 15.0-20.0 / 47-66 | **30.0** / 13-26 |
| library: almanac profile / face | 15.7 / 57.0 | **30.0** / 29 (one 34 ms tick) |
| library: Field Guide page, page turn, scroll | 20.0 / 42-43 | **29.8-30.8** / 16 |
| studio: choir quick fill, member card, song book | 15.0-20.0 / 44-58 | **30.0** / 4-9 |
| studio: citizen picker / picker move | 14.4 / 61.5, 12.6 / 63.7 | 29.7 / 17.6, 28.5 / 22.3 |
| life: shop quantity popup | 13.3 / 59.7 | **30.0** / 5.5 |
| life: care popup (with the unlock toast over it) / after the toast | 14.5 / 58.3 | **30.0** / 12.0, **30.0** / 9.3 |
| creator: START menu | 12.2 / 69.9 | **30.0** / 10.0 |
| fair: the six title cards | 15.0 / 56-61 | **30.0** / 1.0 |

Logic is 30 ticks/s in all of them. Floors: those windows close with `expect-fps 28` (the picker and its move 27 /
26). PS1 (Redux, `ps1/harness/speed2.sh`): every one of these windows 30.0-30.8 before and after (the
hold is not built there). Still short of 30: the studio picker's moves (a new chibi each step: S2-7); the
add-member wizard (a `ui_choice` box over the family screen: the dialogue overlay is not held, 25 fps); the
Fishdex and the kitchen's book / result card (full animated scenes, not modals: S2-4); the house's own menus that
repaint the room live (walls); combat cards (S2-2). The care reaction and the Unlocks gallery are not modals (S2-6,
S2-7).

### Speed wave 2: S2-2, the 3D view held under a card (2026-11-08)

The speed audit 2's cause C2: the Hell Breach and arena intro cards, pause menus, results and death screens rendered
the 3D view on every frame (~80 ms of the raycaster) for a picture that stands still behind the card (the world does
not tick there), so they ran at 8.5-11 drawn fps with the logic at 15-19 ticks/s, and the level select rendered its
orbiting preview every frame (15-19 fps).

**How.** A platform hook, `plat_view_hold(op, key)` (`plat_ext.h`; weak default 0): `PLAT_VIEW_KEEP` right after
`plat_view3d` keeps a copy of the picture under a key, `PLAT_VIEW_PUT` puts it back instead of rendering,
`PLAT_VIEW_PUT_SHADED(level)` puts it back already darkened as a full-screen `plat_shade_rect` would (a card's dim).
The core's `combat_view_draw(v, still, salt, shade)` (`core/src/combat_int.h`) hashes the view (camera, viewport,
tint, texture clock, every billboard's position, image and flags) with the world's tick count and asks for a put
whenever the scene says the world stands still; the HUD and the card are drawn over it on every frame as before.
`gba/src/viewhold.c`: the raycaster paints in pixel pairs (its planes and sprites too), so every halfword of the view holds one pixel twice: KEEP checks that (or keeps nothing) and
packs one byte per halfword, 120 x 160 B, into VRAM a frame without a 3D view does not use: OBJ VRAM (the
raycaster's texture cache, claimed as `OBJV_HOLD` so the raycaster refills it and `obj.c` keeps its OBJs off) and the
two Mode 4 page gaps (the colormap rows, rebuilt). Any `plat_view3d`, `plat_overworld`, `plat_room` or
`PLAT_STRIP_SAVE` drops the copy first; a skipped tick (SP8's catch-up ticks build no billboards) leaves it alone.
PUT unpacks in an ARM loop of the IWRAM overlay's UI group (eight ALU steps a packed word: ~4 ms for the full
screen); the first shaded put darkens the copy itself once, so a dimmed card costs the same.

On top of the held view, S2-1's modal hold (`ui_modal_hold`) holds the whole frame where the card or menu has a
window: `combat_modal_hold` / `combat_pause_hold` (`combat_int.h`) for the pause menus (`pause_menu_draw`'s window,
`pause_menu_rect` in `ui.h`; the key changes with the camera, the HUD's weapon and the hint line), the Demon Arena's
pause and results windows, and the Hell Breach intro card once everything on it is in (t >= 26: only the banner's
band repaints, its title wave and sparkles stay inside it; `lvd_banner_band`). The kept page has no toast band
(`ui_modal_no_band`: the page gaps hold part of the held view). Exact steps beside the holds: the card dims are
`ui_dim_under_window_pop` (not under the window they pop: the same pixels, ~60% fewer shaded), the banner shades
only its rim rows (the band paints the rest), and the control card flows its lines once a frame
(`ccard_draw_above`), and big text wider than 255 px is cached in column windows (`ur_text_big`, below).

The level select renders its preview once per level change (and on each step of the slide) and holds it; where the
platform keeps the picture (the GBA) the preview's slow orbit stops (`pv_held`).

**Pixel-changing, by the owner's speed defaults (held frames), GBA only.** The level select preview no longer
orbits. While a view is held, translucent billboards (vape clouds, ghosts) keep the checkerboard phase of the frame
that was kept instead of alternating every frame (`r3d.iwram.c`). While a pause menu, the arena results or the
settled Hell Breach card is held, the HUD under the dim stands still (the face's blink, a blinking Time Trial or
challenge badge) and so does the sliding glint along window borders outside the repainted window. Measured against
`af4eef9` with `vhash-seq` (`opt 63 1` and `2` for a fixed Combat detail): the arena results match frame for frame;
the other windows differ only in those held motions, in the resolution SP8's governor picks for the baseline's slow
frames (half resolution there, the held view keeps the frame it kept) and in one loading-fade frame.

**Measured** (libmgba, `make -C gba test-speed2 SPEED2=action`, on `af4eef9` + S2-2; drawn fps, logic ticks/s, work
avg ms):

| window | before (`7e55f1f`) | after |
|---|---|---|
| level select | 18.8 fps / 30.2 / 49.9 | **29.7** / 30.1 / 33.3 |
| level select move (the slide: a render per step) | 15.0 / 30.0 / 55.9 | 16.9 / 30.8 / 46.2 |
| level select after a level | 18.0 / 30.0 / 50.7 | **29.7** / 30.0 / 33.3 |
| Hell Breach intro card | 10.2 / 18.3 / 94.5 | **30.0** / 30.0 / 7.2 |
| Hell Breach pause menu | 8.8 / 15.9 / 103.6 | **30.0** / 30.2 / 14.5 |
| Demon Arena intro card | 9.4 / 17.0 / 94.8 | **30.0** / 30.0 / 26.7 |
| Demon Arena pause menu | 8.5 / 15.5 / 100.5 | **30.0** / 30.0 / 5.5 |
| Demon Arena results | 8.6 / 15.0 / 106.5 | **30.0** / 30.0 / 11.1 |
| Boss Rush intro card / results | 11.1 / 9.8 fps | **30.0** / **30.0** (28.1 / 29.0 ms) |
| Horde intro card / results | 11.1 / 10.3 fps | **30.0** / **30.0** (28.8 / 29.7 ms) |
| Monster Mayhem intro card | 10.3 / 17.1 / 86.4 | **30.0** / 30.0 / 30.4 |

Floors: those windows close with `expect-fps 28` (the slide 15) in `speed2_action.txt`
(`SPEED2_GATES=1` gates them). Still short: the level select's slide (a new level's map and a render per step, 0.3 s)
and the level select itself at 33.3 ms average (2-3 frames of 50 ms in 4 s: its animated backdrop and UI, not the
preview). The combat windows are SP8's (14-15 drawn fps, logic 30).

### Speed wave 2: S2-3, the Prize Wheel (2026-11-08)

The speed audit 2's worst fair number: the Wheel of Fate at 6.5-8 drawn fps (work 120 ms a tick). The pie asked
`fx_atan2` for the angle of each of its ~1,500 colour spans a frame (`atan_oct`'s 64-bit products: 44%), the rim was
three filled discs ~95% hidden under the pie (~10 ms), and the whole tent, host frame and speech bubble were drawn again
under a wheel that turns every tick.

**Exact steps.** `tools/gen_wheel.py` writes `core/gen/mg_wheel_tab.c` (ROM; `make -C core gen`, `check-gen`):
`atan_oct(n, d)` for one octant of the disc (`mg_wheel_atan2()` folds a point into it exactly as `fx_atan2` does;
`test_minigames` checks every point of the disc and the fallback around it), the pie's row half-widths, and the rim
for both radii (50 at 240x160, 72 bigger) as ring rects: each circle only where the next ones leave it visible, rows
with the same piece merged (369 / 529 rects, the circles' rows are `ui_circle_dx`'s). The pie sorts each half's rays
once a frame instead of an insertion sort a row. Frames identical (`vhash-seq` of the intro, the spin and the done
state; native 240x160 and 320x240 shots byte-identical): 120 -> 54.7 ms, 8 -> 15 fps.

**The held frame (pixel-changing).** Outside the result card the only thing that moves is the wheel, and everything
it draws (bulbs, pegs, icons, the eyeball, the flapper) lies inside its rim's disc, which the rim and pie repaint
opaquely. So the wheel uses S2-1's `ui_modal_hold`: after one full frame the GBA keeps it in both pages and a tick draws
the disc only (the stand and the rim's shadow are already there): 26.9 ms. What changes with the state is painted on
two held ticks (one per page): the new speech line, then Wagerine's face (at the held frame's tick, so her frame does
not move), and the POWER bar while winding up; its rows' clean copy (`plat_strip`, saved in the full frame before the
bar) takes it away when the spin starts (the toast band copy is not kept: `ui_modal_no_band`). The result card (window,
confetti, flash, shake), a stand-in portrait job and a scene change go back to full frames. While held, the tent's
sway, the sparkles' twinkle and the host frame's bob stand still. Wagerine's talking face is prefetched before the
spin (`portrait_prefetch`).

**And a logic spike.** `progress_set` (the day's spin is marked used when it starts) walked the unlock registry with
an `unlock_at()` per entry, a 16-table walk each: ~23 ms of the spin's first tick. `check_rules` now walks the tables
directly in the same order (GBA, native, DC; the PS1 keeps the shorter walk so its resident code does not grow).

| window (libmgba, `speed2_fair`) | before | exact steps | + held frame |
|---|---|---|---|
| wheel intro | 7.9 fps, 119.9 ms | 15.4 fps, 54.7 ms | **30.0 fps, 26.9 ms** (no frame over 33 ms) |
| wheel spin | 8.0 fps, 119.2 ms | 17.1 fps, 53.9 ms | **29.9 fps, 27.2 ms** (one 67 ms frame: the result card's first) |
| result card (60 ticks) | ~8 fps | | 15.0 fps, 59.4 ms (full frames: confetti over the whole screen) |
| done (60 ticks) | ~8 fps | | 26.7 fps (full frames while the confetti lasts, then held) |

RAM: 0 B EWRAM / IWRAM (the held tick's state is in the minigame arena; 2,276 B EWRAM free, main stack 6,308 B);
ROM +~11 KB (the tables). Dreamcast (Flycast, no hold there): intro, spin, result card and done all 30.0, worst tick
14.7 ms. Floors:
`expect-fps 28` on both wheel windows of `speed2_fair.txt`. Still short of 30: the result card (S2-4's kept backdrop
with restored rects under the confetti would cover it) and the done state's first second.

### Speed wave 2: G2-EX, the exorcism toward 30 (built 2026-11-13, landed 2026-11-15, partial)

Full story, numbers and what is still short: `docs/EXORCISM_SPEED.md` "G2-EX". Drawn fps on the landing tree, tip -> G2-EX:
intro 23.7 -> **29.8**, tools 27.0 -> **29.7**, prayer 19.5 -> 27.5, holy water 23.6 -> **30.0**, true name 20.0 -> 24.0, verdict
19.3 -> **30.0**, result 19.6 -> **29.7**, a cast out's result 19.7 -> 19.8 (logic 30 everywhere; no frame in a window over 50 ms).
Still short: the prayer, the true name, a cast out's result and the 85-155 ms frames where a phase changes. The GBA parts:

- **`plat_clip` (stage.c, canvas.c, video.c, video_loops.s).** `GBA_NODRAW_CLIP` (mode 7) is set between `plat_clip` and
  `plat_clip_end`; the box is in `stage_box[]` (the array that tracks the 2D calls after `plat_stage_end`; nothing is
  tracked before it), its fifth halfword holds the mode the clip replaced. Every 2D call takes its slow path in this mode
  (`vid_route` says "draw" for the calls that do not cut themselves): `plat_rect`'s resident ARM code jumps to
  `stage_clip_rect` (ARM in the room group, loaded by `plat_clip`, which clips to the box and calls `plat_rect_m4`);
  `plat_shade_rect`, `plat_image` (scale 1, no flip: `clip_blit` crops whole rows as one `vid_blit`, else one call per
  row) and `plat_text` / `plat_text_outline` (`clip_text`: the glyph rows' pixels inside the box through `vid_pixel`)
  cut themselves. A line, a checker, a clear or a scaled image inside a clip draws whole; the clippable layers use none
  (native counts them: `nat_clip_viol`, checked by `test_stage_clip.c`). The cost of a rect call inside a clip is the
  resident dispatch plus ~50 cycles (the first version, in ROM C, was 250 and made the clipped host frame slower than
  the whole one).
- **The kept aura** (`exorcism_gfx.c`): `plat_rect_run` (island I3's ARM run) draws the list on the plain Mode 4 path.
- **Where the time was** (per drawn frame, `exo_mark` build, SP7 tree): the stage's own work 10.8 ms in the intro, 12.7 in
  the prayer; the host frame 4.6-9.5; the portraits' re-renders 2.6-9; the verdict's dim 15.8.
- **The two pixel-changing steps** (the drips' hold, the held poses) are GBA / Dreamcast / native only
  (`EXO_HOLD_STILL`, `core/src/exorcism_int.h`); a ritual's first host and Fuzz pictures are fetched unheld (a held
  pose with nothing to stand in was drawn at once and sliced in the same frame: the first exorcism frame 138 -> 181 ms;
  `exorcism_first_pictures_are_not_held`).
- **Gates.** `make -C gba test-exorcism` (part of `make -C gba test`): `harness/scripts/exorcism_fps.txt`, the seven
  phases of the practice ritual and a cast out's result with `expect-fps` floors (27 / 28 / 25 / 27 / 22 / 27 / 27, cast
  out 17); it fails on the tip before G2-EX. The speed tour's exorcism floor is 28 (was 15).
- **Measuring.** `make -C gba profile-exorcism` as before; `exorcism_fps.txt` with `--worklog` for the tables. The exact
  check: `make -C gba rom PSLICE_DET=1` (`build/doomogachi_det.gba`, its own object directory; `pslice.c`: every
  portrait slice at once and none in idle time, so the frames depend on the ticks only) on both trees, then
  `harness/scripts/exorcism_parity.txt` (every tick hashed) and `tools/speedtable.py --compare` (the script's header).
  The per-layer costs came from a local copy of the harness that charges each sampled cycle to a layer mark the ROM
  keeps in a byte (not in the tree).

### Speed wave 2: S2-6, the Unlocks gallery (2026-11-08)

The speed audit 2's cause C6: the Unlocks gallery (`fp_unlocks.c`) took 66 ms a tick (11 fps; the Paints tab 40 ms,
15 fps): `unlock_owned_count` walked all ~600 registry entries through `unlock_at`, which walked the 16 registry
slots through their volatile ROM pointers (`unlock_at` 27-37% of the frame), and the 44 tiles of the grid (two round
rects, a checker, a glyph and a padlock each, ~0.6 ms a tile) were drawn on every frame.

**Exact steps.** `unlock_at` walks the table lengths in RAM only; `unlock_owned_count` counts the owned bits whose id
names an entry (`ul_by_id`; only when `ul_init` saw no duplicate id, else the old walk; not on the PS1). A tile's
colours are looked up once a frame per category and state instead of ~11 `ui_darker` / `ui_lighter` calls a tile;
the backdrop leaves out what the grid and card windows cover (`ui_backdrop_holes`, as the studio and the creator).
**The grid is a retained panel** (`PANEL_OW_OBJECTIVE`'s entry, `plat_panel_solid`): the window is drawn whole on
every frame as before, the tiles of every row but the cursor's are put back from the shown page, and the cursor's row
is the panel's hole, drawn on every frame (the cursor tile bobs, blinks and sparkles; moving it along its row keeps
the panel). The hole reaches 4 rows above that row (the bob, the blink frame, the sparkle), so the last 2 rows of the
tiles above are drawn again in it, row-clipped (`tile_rows`, `ui_round_rect_rows` and single-row checkers in phase);
on the top row the hole covers the window's gloss rows, so its glint slides on. The key: the page (tab, scroll, the
cursor's row, layout) and the owned count. A frame whose key is new draws the whole grid before the panel (a solid
panel keeps its rect as it is at `plat_panel_end`, and the GBA draws before a panel on its fast path: drawn inside a
panel, every 2D call is checked and the capture frame took 90 ms). The cursor's sparkle on the last column is cut at
the panel's edge (`sparkle_cut`: the same pixels, so the arrows beside the grid never touch the panel).

**Same pixels.** `test_panel` plays the gallery (owned and locked tiles, paints, the cursor along and down the rows
and past the last one, a grant on the screen, tab changes) with the panel cache on and off at both resolutions: every
frame identical, 823 of 840 panels kept; and 133 runner shots a resolution of the same moves before and after S2-6
are byte-identical.

| window (`speed2_life.txt`, libmgba) | before | after (drawn fps, work avg / max) |
|---|---:|---:|
| Unlocks gallery | 11.2 fps (66 ms) | **30.0** (30.9 / 37.2 ms in the whole tour; 28.7 / 30.7 alone) |
| cursor move (along a row) | 11.3 fps | **30.0** (30.1 / 34.7 ms) |
| row moves (new) | ~11 fps | 28.9 (32.2 ms; one 50 ms frame per row change) |
| Paints tab | 15.0 fps (40 ms) | **30.0** (25.3 / 27.0 ms) |

Floors: `expect-fps 28` on the three 30 fps windows, 27 on the row moves. Still short: a row change, a scroll or a tab
change draws the grid whole once (~50 ms: one dropped frame), and the steady frame in the lower rows is ~31-32 ms (the
cursor's row and the 2 rows above it are drawn every frame), close to the budget.

### Speed wave 2: S2-8, the Field Guide and the Almanac page as text panels (2026-11-08)

The speed audit 2's S2-8: text pages re-wrapped and re-drawn on every frame (`wrap_core` + `vid_text` 15-25% of the
frame). S2-1's modal hold had already taken the Field Guide page to 30 (43 -> 16.6 ms); left were the contents
screen at 30.7 ms (2 vblanks with no margin), the Almanac's open page at 27.6 ms with one 50 ms frame (and its SEL face
at 29.3 ms, one 50 ms frame).

**The text is a solid retained panel** (`lib_keep_begin` / `lib_keep_end` in `core/src/lib_int.h`:
`PANEL_OW_OBJECTIVE`'s entry, `plat_panel_solid`). The panel's rect lies on a `ui_window`'s still body below its
gloss rows; the window is drawn whole every frame as before, and the panel draws the same window rows again first
(`ui_window_rows`) as its body, so the text lies on body (the panel rules). Not begun while the page pops in or turns
(`lib_keep_ok`).

* **Field Guide** (`lib_help.c` `page_text`): the contents' preview text and the open page's text. Key: the page,
  the language, the scroll and the rects. The scroll arrows bob, so the panel ends left of their column and they are
  drawn every frame from the scroll as last drawn (the preview's scroll max is kept in the wing's scratch).
* **Almanac page** (`lib_almanac.c` `detail`): Profile, Likes and the locked "???" page under the tabs (the tabs bob
  above it, the figure and its sparkle stay left of it). Key: the citizen's whole record (every line there reads only
  it and the id), the page, the scroll; the bio's up arrow bobs inside the panel by the last stat line, so its phase
  is in the key while it shows; the down arrow is the panel's hole, redrawn every frame over the window rows. Bonds
  (the town's ties) and the big screen's Profile / Likes (the persona bars shine, `ui_bar`) draw as before.

**Same pixels.** `test_panel` plays the Almanac page (open, scroll, face, Likes, Bonds, three citizens on) and the
Field Guide (contents moves, a page, scrolls, page turns, close) with the panel cache on and off at 240x160 and
320x240: every frame identical (564 of 584 and 783 of 804 panels kept at 240x160). `vhash-seq` of the same moves on
the GBA against `fc32672`: the Field Guide identical frame for frame; the Almanac identical outside the figure (750
frames, 0 pixels differ right of x 64): the figure's animation phases are drawn in the idle time after frames (SP2),
so with cheaper frames a new phase lands a few ticks earlier.

| window (`speed2_library.txt`, libmgba) | before (drawn fps, work avg / max) | after |
|---|---:|---:|
| Field Guide contents | 30.0 (30.7 / 32.1 ms) | 30.0 (**25.4** / 26.7 ms) |
| Field Guide page | 30.0 (16.6 / 17.9 ms) | 30.0 (**8.7** / 10.0 ms) |
| Field Guide page turn | 30.8 (16.5 / 20.5 ms) | 30.8 (**10.8** / 20.5 ms) |
| Field Guide scroll | 30.0 (15.6 ms) | 30.0 (**8.6** ms) |
| Almanac profile | 30.0, one 50 ms frame (28.6 / 33.9 ms) | **30.0, none** (25.1 / 36.4 ms) |
| Almanac face | 30.0 (29.0 / 32.3 ms) | 30.0 (27.3 / 32.5 ms) |

The Almanac's remaining work is the figure (`finish_marked`, `sh_span`, `scan_transitions`: its breath / blink / fx
phases re-rendered in slices, 14 ms frames with the figure cached, up to ~32 ms with a slice); the face window's
talking figure re-renders every 4 ticks. Floors: `expect-fps 28` added on the contents window (the others had one).
Still short in the library (not text): the lobby and jukebox (~20 fps, S2-4), the weapons wing's frames (24.9,
S2-5), the Almanac list move (25.4: the list and the preview's portrait drawn whole on a move).
### Speed wave 2: S2-7, the credits parade (2026-11-08)

The speed audit 2's worst PS1 number (the parade at 1.5-2 fps) and the GBA's second worst (5-7 fps, 470-686 ms
frames). Every marcher asked for its body in one of four walk frames: the ~34 marchers in the cull range (it reached
64 units past each screen edge, and on the PS1 / Dreamcast past what their 3D view shows) needed ~140 bodies, three
times the portrait cache's 48 blocks, so the cache drew 8-10 bodies a tick (`finish_marked`, `capsule_plain`,
`sh_span`...: ~90% of the frame), and on the Dreamcast each re-draw was a new texture (5,124 uploads, 3,538 evictions
in the measured window).

**What changed.** Each marcher (you too) shows one pose, the side view's frame 0, and marches by the hop it already had
(`credits.c` `CR_POSE`). The cull range follows the view (`view_range`: the GBA's flat screen plus half a billboard;
the PS1's and Dreamcast's 3D view, ~485 units either side of the camera plus its lead): ~32 marchers + 12 fans + you,
under the 48 blocks. A body the cache lacks is drawn by the portrait job slot over ticks and is not shown until it is
whole (`bodyspr_lazy(3)`: V11's sliced body job, until now GBA-only, on every platform; the job is due within
`PC_STANDIN` ticks like a stand-in's, so its slices run whatever `pslice` guesses of the room), and `build()` asks for
the next rank before it comes on. The body look-hash memo skips slots used this tick when it replaces one (with more
bodies a tick than slots, round-robin evicted each slot just before its next use: every body missed and redid
`res_get_look` + the hash), and has 48 slots on the GBA (+480 B EWRAM: parade 24.5 -> 26.2 fps).

| window | before | after |
|---|---|---|
| GBA credits (libmgba, `speed2_story`) | 7.2 fps, 136 ms avg, 460 ms max | **29.3 fps**, 30.2 ms avg, 45 ms max |
| GBA credits parade | 5.3 fps, 192 ms avg, 673 ms max | **26.2 fps**, 34.2 ms avg, 51 ms max (no frame over 50 ms) |
| PS1 credits (PCSX-Redux) | 10.88 fps, 33 frames of 217-283 ms | **30.00** (one 3-vsync frame) |
| PS1 credits parade | 2.01 fps, 129 frames over 50 ms, worst 550 ms | **30.00** (one 3-vsync frame) |
| Dreamcast credits / parade (Flycast) | 30.2 / 29.5, 73 ticks of 50-63 ms, 546 of 600 ticks drawn | **30.0 / 30.0**, no tick over 33 ms, 601 of 602 drawn, 131 texture uploads, 0 evictions |

Pixel-changing (SPEED DEFAULTS: stand-ins for a few ticks): the marchers no longer swing their legs (one pose,
hopping); a body appears once its job is done, so at the start of the credits the fans and the first ranks pop in
over the first second or two (GBA, PS1; at once on the Dreamcast and native), and when A fast-forwards the parade
the marchers come on a little after they would have. Native and the Dreamcast draw a body's job in the tick it starts.
`core/tests/test_portrait_s27.c`: a lazy body is never drawn at once, at most one new body a tick, each one equal to
a body drawn at once; the memo gives the right picture with 60 bodies a tick and still sees a look edit. Floors:
`expect-fps 28` (credits) and `24` (parade) in `speed2_story.txt`.

Still short on the GBA: the parade's frame is ~30 ms before any body work (the 2D overworld's tiles and sprites,
`plat_overworld` + `ow_tile16` ~20%, the credit card's and ticker's text ~10%, the body lookups ~7%), so the job's
~20 ms per body (2 bodies every 11 ticks) pushes about a third of the frames to 3 vblanks. And the GBA overworld's
sprite governor (V14, `GBA_GOV_MS_N` 29 ms) drops the far marchers while the frame is over budget, as it did before:
the GBA parade shows only the few marchers nearest the middle (pre-existing; the PS1, Dreamcast and native show all
of them). Both want the parade's frame under ~26 ms: a held overworld under the parade's text (S2-4 style) or text as
kept panels.

**December 22: the parade at 30.** Three changes, the same pictures. (1) The body memo's hint index steps 64 entries
for each 256 ids (`portrait.c` `blh_hint_of`): with the bare low byte a Hillvile citizen and the Hellvile citizen 500
higher (ranks twelve apart) shared a hint and each turn scanned all 48 slots. (2) `bodyspr_still(1)` while the credits
run (`credits.c` enter / leave): a body that the full lookup found this spell, still in the same cache entry for the
same resident and facing, is returned without the look work (about 0.08 ms of each lookup on the GBA); an edit with
`portrait_invalidate` ends that resident's match (`test_portrait_s27.c` `dec22_still_town_lookups_match_the_full_lookup`
compares every answer with the full lookup). (3) The name ticker is a retained panel (`PANEL_OW_PROMPT`, the overworld
HUD is not up). GBA, `speed2_story`: credits 28.6 -> **29.7**, parade 24.4 -> **29.9** fps (work 36.0 -> 32.7 ms);
floors `expect-fps 29` for both. The card title stays drawn every frame: as a panel its sparkles' phase changed the key
too often and the capture cost more than it saved.

**December 22: the almanac list at 30.** The almanac's list screen drew every row, the preview's name, job and
chips, the windows and the moving backdrop on every frame (30.4 ms of 33.3), so the portrait job that runs a few
ticks after a move went over its frame (3 slow frames, 28.1 fps). Two retained panels now hold what does not move:
`lib_list` keeps the visible rows when the wing sets `lib_list_rowkey` (the almanac does: a row's key is its id,
status, known flag, cast and district marks, sort and name), from just right of the cursor's bob to the window's
inner rim; the selection bar is drawn whole before the panel and only its part inside the panel when the panel is
drawn (`list_sel_cut`), so the panel holds exactly the bar's pixels. The preview's text under the portrait is the
second panel (small screen only, and only when the status chip fits inside the window). The ids are the overworld
HUD's (`PANEL_LIB_LIST`, `PANEL_LIB_PREVIEW` in `lib_int.h`). Work 30.4 to 27.7 ms; list move 28.1 to 30.0 fps
(`expect-fps 29`); `test_panel.c` checks the list frame for frame against full drawing at 240x160 and 320x240.

**December 22: the catch card's dim.** The fish catch card and the tackle box dimmed the whole screen and then
covered most of it with their window. Once the window has popped in, `shade_around` (`fish_scene.c`) dims only the
screen outside the window's rect plus its four r = 4 corner squares; the window's body covers the rest, so the
picture is the same (checked frame by frame). Catch card 25.6 to 27.3 fps. Not done: the Fishdex (20 fps) draws
18 animated fish by hand each frame (26 ms); only a cache of their frames would bring it to 30.

### Speed wave 3: S3-3, the creator (2026-11-13)

The speed audit 3's S3-3 (the old G2-CR; docs/CREATOR.md "S3-3" has the table and the detail). On the GBA the creator
is four retained panels on a still stage (CR9). Two things were still slow: every frame that captured a panel drew
inside it (every 2D call routed and checked: `pn_route`, `plat_rect_slow`, `vid_route`, 10-30 ms a capture), and
every tick redrew all four regions even when nothing moved.

* **The held frame** (the saved G2-CR work, `CR_HOLD`): after one full still frame (with a clean copy of the button
  bar's rows, `plat_strip`) the platform keeps the picture in both pages and a tick draws only the regions whose key
  changed, on two ticks (one per page). `hd_strip` is no longer reset by a skipped tick: under catch-up ticks the
  hold never began, which is why this alone gave 76-84 ms frames at first.
* **Panels drawn first** (`cr_region_pre`, S2-6's recipe): a region whose key the platform cannot keep is drawn before
  its `plat_panel_begin` on the fast path and taken as one solid panel. The state is `pk_key` / `pk_dn` (the key a
  region was begun with on the last drawn tick): the held frame's `hd_n` is zeroed by every full frame, so it cannot
  say whether the platform still has the panel (a first version drew every region first on every full frame and the
  persona / home tabs fell to 20 fps). Not the button bar: `ui_hint`'s pill is a panel of its own, and as a top-level
  one it is not put back from the page the creator's panel keeps (the bar vanished; `test_panel`'s creator test
  caught it).
* `plat_ui_loops()` before the pane's frame: the figure's 2x / 3x images take `vid_blitn` (S2-5).

Measured on this tree (libmgba, `make -C gba test-creator`, `test-speed2 SPEED2=creator`, `profile-creator`): idle
30.0 -> 30.0, grid scrolled 17.2 -> 26.8, rows 29.4 -> 30.0, a value held 22.2 -> 29.4, the Outfit picker 22.7 -> 29.1
(`creator_profile`), the hat grid at rest 27.2 -> 29.8, the try-on move 15.2 -> 26.9, the filter chip 21.7 -> 30.5, a
tab change two frames of 50 ms on four tabs, one on two, none on two (before: one of 50 and one of 67 on five of the
eight tabs). Not reached: 30 on the held grid and
the try-on (each step is a whole new bust: S3-2), one 50 ms frame a tab change (two). Settled screens are exact
(18 of 20 shots byte-identical, the other two differ by the pane's sparkle phase); in-between frames differ only inside
the preview pane (the new picture's landing and its sparkle come a tick or two later), and the first three frames of
the entry fade, which is timed by the clock.

### Speed wave 3: S3-2, no whole portrait or chibi inside a frame (2026-11-15)

Speed audit 3's S3-2 (CREATOR area; the callers are SPEED's: the commits say so). A face or a chibi the cache did not
have was drawn whole inside the frame that asked for it (a portrait 45-100 ms, a chibi ~20 ms: the picker, the shop's
keeper, the cafe's customers, the Friends tab's twelve chibis, the lobby's Quillby). What changed:

* **UI previews are patient jobs** (`portrait_image_ui`, `figure_image_ui`, `figure_image_res_ui`, `bodyspr_image_ui` in
  `portrait.h`; one function, `portrait_ui_image`, behind four macros). With nothing cached to stand in, the job is
  started and NULL comes back: the caller shows nothing, or its placeholder (`fp_portrait`, `fp_figure`, `fp_chibi`
  draw their ball), for a few ticks. The mode is `portrait_hold(4)` / `bodyspr_lazy` 4: the dialogue's hold 3 / lazy 3
  **without the 4-tick deadline**. A first try with the deadline (7 slices in each of 4 ticks) made four frames of
  50-60 ms instead of one (almanac list move 41 -> 61 ms worst, quest log cursor, the picker's first frames): the
  job now runs in the idle time after frames and in the room the frame leaves, like a stand-in of a face seen before.
  Native and the Dreamcast have stand-ins off: ready at once, pixels unchanged. A caller that holds already (the title,
  the creator) keeps its mode. Used by `ui_portrait`, `fp_common.c` (the card portrait, figures, chibis), the studio's
  picker and its choir row and list (`st_chibi_ui`; **not** the STAGE tab, which got slower with it: S3-8's), the quest
  log's friends, the library's Quillby and the Almanac figure, the cafe counter, the creator's move-in scene.
* **List cursors prefetch their neighbours**: the roster card (once the cursor rests) and the studio picker ask for
  the next and the previous face (`portrait_prefetch`, idle time), so a step lands on a cached picture.
* **A forced slice only when it fits** (`core/include/doomo/pslice_policy.h`, used by `gba/src/pslice.c` and
  `ps1/src/pslice.c`): after its patience a job's one forced slice a frame runs only when it costs at most one
  more vblank than the frame already needs; a job that has waited 60 ticks runs anyway. A class never timed (no cost known)
  waits its big patience, where the old rule used a guessed cost and could run it at once on a light frame.

Measured on libmgba (`make -C gba test-speed2 SPEED2="studio story library fair creator"` and the `life`, `sim`,
`fishcook`, `house` groups; tip `5879aa3f` before, S3-2 after; drawn fps, worst frame in ms, "load" = the scene's
command time plus the first drawn tick):

| window | before | after |
|---|---|---|
| studio: citizen picker move | 28.5 fps, 2 frames of 50 ms, work max 45.5 | **30.0**, 0 over 33 ms, work max 32.4 |
| life: citizen picker move (add member) | 25.4 fps, worst frame 100 | 29.5-30.5, worst 50 |
| life: shop cursor move; gifts tab | 28.0; 29.5 | **30.0; 30.0** (no frame over 33 ms) |
| cook: counter; serving | 18.3 (worst 84); 20.0 | 26.5 (worst 50); 24.8 |
| library: lobby; shelf move; almanac list move | 19.6 (worst 67); 20.0; 24.8 | 24.0 (worst 50); 23.0; 26.6 |
| quest log friends tab, load | 238 ms | 41 ms |
| shop (food), cafe counter, Black Market, care popup, picker: load | 118, 123, 136, 123, 75 ms | 52, 57, 70, 64, 59 ms |

Not reached (open): every window above 30 is still short of the owner's steady 30 (the counter's and the lobby's
frames are 37-47 ms of other work: S3-5 and S3-8), the entries are 41-70 ms (not under 34), the creator's windows
(entry, swatch move, hat try-on) did not change (the creator preview holds with `portrait_hold(1 / 2)` and the
whole-render frame there is the CR9 path: needs its own package), the title (`fp_title.c`, S2-10's file) and "dear
slices cut finer" (a core change to the piece table, held back). Hitches grew a little in a few 90-tick windows (a
forced slice makes one 50 ms frame): citizen picker 3 -> 5 frames over 33 ms, Black Market 7 -> 9 (29.0 -> 28.3 fps), cafe counter 2 -> 3 (29.7 -> 29.5 fps),
eruption vignette 26 -> 32 (worst 67 ms both; found in review); the sim's picker
interval 9 -> 18 of 1,200. Memory: no new static data; `.bss` 254,844 B (CR5's value), `.iwram` 11,272 B, `.iwram_bss` 4,088 B,
`.data` 816 B on the tree rebased onto CR5 (net zero against it); ROM code only. Re-measured after the rebase
(libmgba): the numbers above hold (Friends tab load 41 ms, shop 52, Black Market 70 ms, studio picker move 30.0,
lobby 24.0, almanac list move 26.6); the Dreamcast speed run was not done (`dcrun` needs `dc/build/doomogachi.nm`).
No before/after screenshots of the placeholder frames were saved (open).

> 2026-11-17 update: the title's current numbers, the code-level causes and the plan to reach a steady
> 30 fps are in [`TITLE_FPS.md`](TITLE_FPS.md).

### Where the title's time goes (`make -C gba profile-title`)

`harness/scripts/title_profile.txt` plays the game ROM to the title, lets it settle, and for two windows
(idle, then the main menu open after START) prints `fps` (drawn frames/s, average and **worst** CPU work of a
drawn tick in ms) and the harness profiler's hottest 25 functions over about 12M instructions (the emulated
cycles, wait states and halt time included). It reports and never gates; the log is `build/title_profile.log`.

Read the worst-tick figure as much as the average: a tick over 33 ms drops a frame (the pacing shows a frame
every second vblank at best), so one slow tick in a smooth screen reads as stutter even when the average is
fine (the G1 baseline was 27.7 ms average and 62.4 ms worst for the title). CI runs this and the speed tour
after `make -C gba test` in a step that never fails the job (`continue-on-error`) and prints both in the
run's Summary tab; the logs and the tour's shots are the `gba-speed-report` artifact. That is how GBA numbers
reach a session that has no emulator: ask for the Summary text of the latest run.

### The concert (SP6, `make -C gba profile-concert`)

`harness/scripts/concert_profile.txt` plays the four concert screens a player sees on the game ROM, each settled
on fixed ticks (`sync on`), measured over 120-130 ticks, shot and hashed (`vhash-seq 30`): Nana's solo (the speed
tour's concert), Rivet's band (the PS1 perf scene `perf_concert.txt`), a 12-voice choir on risers and the setup
screen. `make -C gba profile-concert` plays it twice, as it is and then with `profile N` after each window (a
profile shifts the later windows' ticks, so the hashes come from the first run only). Reports, never gates.

**Measured** (libmgba; drawn fps / logic ticks/s / work avg / max ms; `7729ada` = the tree SP6 started from; the
last column is SP6 up to `45d2e81` merged with SP2's portrait slices on a scratch tree, for an idea of the two
together):

| window | `7729ada` | SP6 | SP6 (`45d2e81`) + SP2 |
|---|---|---|---|
| solo (Nana, Lullabies: star wall) | 13.7 / 25.4 / 53.7 / 72.9 | 14.9 / 29.9 / 44.6 / 61.9 | 20.5 / 29.9 / 39.0 / 45.2 |
| band (Rivet, Doom Metal: flame wall) | 9.5 / 15.2 / 84.6 / 101.9 | 11.9 / 20.7 / 60.9 / 70.2 | 12.4 / 22.6 / 57.9 / 67.3 |
| choir (12 voices, Doom Metal) | 12.2 / 22.4 / 61.5 / 65.7 | 15.0 / 30.0 / 46.7 / 50.3 | 14.6 / 29.1 / 49.2 / 52.8 |
| setup screen | 11.8 / 20.8 / 68.8 / 84.7 | 12.7 / 23.3 / 65.9 / 81.4 | 13.4 / 25.6 / 63.4 / 72.2 |
| speed tour concert (`make test-speed`) | 13.8 / 25.3 / 53.9 / 74.4 | **15.0 / 30.0 / 43.6 / 51.9** | |

The solo with each of the 16 genres (so every LED wall show; 96-tick windows), work avg `7729ada` -> SP6 (ms):
stars 53.6 -> 44.0, spots 57.6 -> 46.5, glass 56.5 -> 47.0 (Hymns, also glass: 54.9 -> 48.1), **fields 65.2 -> 50.3**, disco 57.9 -> 49.0,
**waves 61.3 -> 45.2**, synthwave grid 56.9 -> 45.7, bats 55.6 -> 46.4, skulls 56.9 -> 49.4, **flames 70.9 ->
56.2**, gears 59.3 -> 48.7, hearts 56.6 -> 45.6, notes 48.3 -> 37.3, skyline 58.2 -> 48.6, pixels 53.5 -> 44.1.

**Where the solo's time went at `7729ada`** (per drawn tick, from temporary `gba_cycles()` marks; not in the
tree): the lead's figure 14 ms (9 of them its portrait job: one layer group of a new talk / breath / blink phase
a tick, every tick, because the 48-block cache cannot hold the figure's phases next to the crowd's 15 chibis),
the crowd 16.6 (the front row's six scale-2 chibis 9.8), static scenery 16 (backdrop 2.9, wall + frame 3.8,
sheen 1.2, speakers 2.3, floor and seats 3.6, truss 2.1), beams 5.0, karaoke and HUD 2-5. The band adds four
scale-2 chibis (10.3 ms) and its flame wall (17.7 ms), the choir the same flame wall.

**What changed (all exact: the same pixels):**
* *Scale-2 images in the IWRAM UI group* (`src/blit2.c`): `vid_blit_c`, the general scaled path, built a line and
  merged it pair by pair (2.6 ms for one 32x48 chibi). While the concert has the overlay's UI group in
  (`plat_ui_loops()`, `plat_ext.h`, called at the start of its draw), `plat_image` at scale 2 without a flip
  takes `vid_blit2`: on an even x a source pixel is one halfword stored on both of its rows, on an odd x a
  halfword holds two neighbouring source pixels and is merged only when one is transparent; the row walk is ARM
  too. The front row 9.8 -> ~3 ms, the band's four 10.3 -> ~2.2 ms. The UI group is SP4's (`gba.ld`,
  `iwram_ovl.[ch]` hunk for hunk the same, so the two packages merge cleanly there); SP6's part of it is 1,868 B.
* *Checkers a word at a time* (`vid_checker_ui`, same group): `plat_checker` merges two halfwords per
  read-modify-write while the group is in (the wall's sheen, the seats, smoke, the sky seams).
* *A light beam in one call* (`plat_beam`, `plat_ext.h`; GBA `vid_beam_ui`): every 3-row band of a beam in one ARM
  call instead of a `plat_checker` call (and its THUMB glue) per band; the core's `beam()` steps its
  `f = (y - ay) * 256 / dy` instead of dividing per band and draws the bands itself when the hook says 0.
* *The LED wall's busy shows* (`core/src/concert_gfx.c`): THUMB has no divide instruction and even `x / 10` is a
  call (~150 cycles); `ui_wave()` makes two. A wave stepper (`ws_*`, `concert_wave_step_equals_ui_wave`) gives
  ui_wave's value along a loop without dividing; waves and fields draw each layer only where no later layer
  covers it and merge neighbouring columns with the same piece; the flames step their half width, colour step
  and sway and merge row pairs whose bars repeat.
* *No division per fan, lamp, beam or confetti piece* (`DivStep`, `mod3` / `mod6`): the crowd's positions, row
  offsets and waves, the lamps' x / flash phase / colour, the two beam sweeps, and `concert_confetti`'s sway,
  fall and colour (8 divisions a piece before; the stage, the dreams and the results share it). Past 2^29 ticks
  of one show the stage divides as before.

**Exactness.** `core/tests/test_concert_gfx.c`: 576 stage frames (every genre and show, every stage theme, solo /
band / choir and the four choir layouts, lights, curtain, flashes, pyro, confetti, both resolutions) against
`core/tests/golden/concert_frames.txt`, recorded on `7729ada` before any of this; the wave stepper against
ui_wave, `mod3` / `mod6` against `%`, the quotient stepper against `/`, and `concert_confetti` against a verbatim
copy of its old body. The engine-test ROM's `et_blit2_test` (`ET blit2test ok (5600 cases)`) checks `vid_blit2`
(2,000 random images: odd and even x, clipped on every side, silhouettes), `vid_checker_ui` (3,000 rects) and
`plat_beam` (600 beams) against the old loops, and fails on a deliberate break of each. On the ROM: the four
`concert_profile.txt` hash windows and all 16 speed tour scenes (`make -C gba test-speed SPEED_BASE=`, `7729ada`'s
log) are frame-identical; the native runner's concert, dream and studio scripts give byte-identical shots at both
resolutions. In the profiles the UI group's loops show up under other groups' names at the same slot addresses
(`cv_fill`, `cv_text`, `boundary.constprop.0`, `wall_lit`: the overlay ambiguity of section 3).

**Tried and dropped:** a one-pass shadowed blit for the lead's figure (C in the UI group: slower than the two ARM
passes); composing the busy LED shows in RAM (9,180 B of the concert's scene scratch) and copying them with one
DMA a row (EWRAM byte stores from THUMB cost more than the IWRAM rect loops).

**What is left to 30 fps (33.3 ms a drawn tick):**
* the lead's figure: its portrait job (6-11 ms a tick) is SP2's to move into idle time (X1; see the last column
  above), and its two-pass shadowed blit is ~5 ms;
* the flame wall (Doom Metal: the band and that choir) is still ~13.5 ms: ~200 row pairs of THUMB math (ROM code at
  about 2.5 cycles an instruction) and ~360 bars;
* static scenery (~10 ms: sky, speakers, floor, seats, truss lattice) is redrawn every tick under the moving
  beams and crowd; a retained copy needs RAM (or the Mode 4 pages' gaps) and the beams cross it every frame;
* the setup screen's full-screen dim (`vid_shade_words` ~23% of its 66 ms).
Steps that would reach 30 but change pixels, for the owner to decide (SPEED DEFAULTS lists none of them): the
LED wall and the beams at 15 Hz (every other tick), the crowd's back rows as hardware sprites with the glow sticks
and hearts moved in front of them, a simpler flame wall (fewer, wider bars). (The owner approved them on 2026-11-13; G2-CO below
built the wall and beams at 15 Hz and the simpler flame wall, and the static scenery as a baked backdrop.)

### Kept backdrops and the retained stage (SP7, `src/stage.c`)

A scene whose picture is a backdrop from a small key with layers over it (the exorcism's church,
`docs/EXORCISM_SPEED.md`) can ask `plat_stage_begin` (`plat_ext.h`) for it. The build bakes every
key of every family (`core/include/doomo/backdrop.h`) with the native runner (`build/native`,
`runner --bake-backdrops`) into `build/gen/backdrops.bin`, linked by `src/backdrop_blob.s`;
`plat_stage_restore` copies boxes of it from the ROM (whole rows by 32-bit DMA, partial rows by
`stage_rows`, ARM in the overlay's room group). Each page keeps the serial of the stage frame it
holds and the box drawn over it after `plat_stage_end` (`GBA_NODRAW_TRACK`: every 2D call routes
through `vid_route`, a kept panel adds its rect); a non-stage frame, a tile frame or a held / built
frame clears the page's serial. The core's stage (`core/src/backdrop.c`) then redraws only the
layers that changed. `make -C gba profile-exorcism` measures it.

### Frame pacing

The core logic runs at 30 Hz (`plat_begin_frame` / `plat_end_frame`, one
`doomo_frame()` per tick); a drawn frame is presented every second vblank
at best. When a frame takes longer, the next tick runs its logic without
drawing (`gba_nodraw` = 1) to catch up, but never two in a row, so the
display never drops below 15 fps and the game speed stays exact. After
loading or saving (`gba_pacing_reset()`) the debt is forgotten.
`plat_ticks()` counts logic ticks, `plat_entropy()` mixes the cycle
counter, vblank count, scanline and keys.

---------------------------------------------------------------------------

### Speed wave 2: S2-5, scaled images, the Derby's racers, the welding bench (2026-11-08)

The speed audit 2's S2-5 (cause C4: scaled art redrawn the slow way every frame): the Vapula vignette's scale-3 demon
(`vid_blit_c` 38% of a 73 ms frame), the weapons wing's scale-3 weapon plan (17%), the welding minigame's scale-2
icon, the home vignette's scale-3 egg, and the Derby's racers (`mg_blit2` 28% of a 61 ms frame: one `plat_rect` per run
of a colour). S2-4 (static backdrops) had not landed, so this was measured and built on `c0dc4ba` alone.

**Not ROM copies.** The audit proposed pre-scaled copies in ROM drawn with the scale-1 blit. The weapon plans and the
welding icon are composed at run time (`weld_icon_image`), and the scale-1 `vid_blit` itself costs ~10 cycles a pixel
reading ROM bytes (the home vignette's full-screen wallpaper: 22 ms), so a ROM copy would not have been faster than a
good scaled loop. Instead:

* **`vid_blitn`** (`src/blit2.c`, ARM in the IWRAM overlay's **UI group**): any scale 2..4, flipped or not,
  silhouette or not, exactly `vid_blit_c`'s pixels. A source row is expanded once into a pair-aligned line (a
  per-scale store loop, no per-pixel run clamp), its words are sorted once into runs of four opaque pixels and single
  mixed words, and each of the `scale` rows it covers is then plain word copies (no read of the page) plus the mixed
  words merged halfword by halfword as before. `plat_image` (`video.c`) takes it whenever the UI group is in and the
  scale is not SP6's scale-2-no-flip case. The scenes ask for the group right before the image (`plat_ui_loops()`,
  `plat_ext.h`): `cutscene.c` (the Vapula demon, the home egg), `lib_weapons.c` (the plan), `weld_game.c` (the icon).
  `plat_ui_loops()` now refuses under a tile frame (the canvas' `cv_*` calls are 2D-group code). The Vapula demon:
  28 ms -> ~10 ms. Engine test: `blit2test` adds 700 random cases (scales 2-4, flips, silhouettes, widths to 80,
  every clip) against the verbatim old blit.
* **The Derby's racers** (`mg_derby.c`, GBA only): `dy_start` turns each racer's packed 2-bit sprite into an 8bpp
  picture in its jersey colours (6 KB in the scene scratch after the arena and the effects pool, claimed by the
  scene), and `racer_draw` draws it with `plat_image` at scale 1, one call per band of consecutive source rows (one
  for the whole sprite at full height, ~4 when squashed), the squash's source rows walked without divisions. Same
  rows as `mg_blit2` (`dy * h / dh`), colour 0 as `PAL_BLACK` like `plat_rect`. PS1 / native keep `mg_blit2`.
* **The welding bench** (`weld_game.c`, every platform): the seam's y per column is made once per weld (640 B more in
  the minigame's scratch) and the seam and the bead are drawn as runs of columns at the same y (and colour): every
  rect stays in its column, so a run is the same pixels as the columns one by one; 3 x 190 one-pixel rects -> ~3 x 40.

**Same pixels.** `vhash-seq` of every tick (draw_all from each push) against `c0dc4ba`: the Derby (500 ticks Sweet,
200 Hellfire), the home vignette, the weapons wing, the weld intro and welding identical; the Vapula vignette
identical when played on its own, and in a longer run identical but for two things this package does not draw: the
player figure's expression phases (the portrait cache works in idle time, SP2, so cheaper frames move a phase a few
ticks) and row 53's odd pixels, which `sky_bands` never writes (they keep an older frame's pixels: a pre-existing hole).

| window (`speed2_*.txt`, libmgba) | before (drawn fps, work avg / max) | after |
|---|---:|---:|
| fair: derby race sweet / mid / hellfire | 15.0 / 15.2 / 15.0 (60.6 / 55.9 / 59.7 ms) | **22.1 / 22.1 / 22.6** (38.0 / 37.5 / 37.7 ms) |
| story: cutscene vapula vignette | 12.0 (76.2 / 81.3 ms) | **16.1** (56.9 / 63.1 ms) |
| story: cutscene after a press | 17.9 (51.2 ms) | **20.0** (45.0 ms) |
| library: weapons frames | 24.9 (35.6 / 37.1 ms) | **30.0** (31.6 / 33.1 ms) |
| library: weapons plan | 30.0 (25.5 ms) | 30.0 (**21.5** ms) |
| action: weld intro card | 22.2 (37.8 / 39.2 ms) | **30.0** (28.7 / 30.0 ms) |
| action: welding | 21.5 (38.4 / 44.7 ms) | **29.9** (28.8 / 35.1 ms, every frame 2 vblanks) |

Floors (`expect-fps`): weapons frames, weld intro and welding 28, the Derby races 20, the Vapula vignette 14. The
harness names the UI group's functions in profiles now (`.ovl_ui`, they were "outside known symbols").
Still short, and why: **the Derby** (38 ms) is its backdrop (sky, grandstand, bunting, lanes: `vid_rect_narrow`,
~14% of the frame in divisions in `grandstand` / `mg_bunting` / `ui_wave`): S2-4's held backdrop. **The Vapula
vignette** (57 ms) is its sky bands and vapour puffs (`vid_rect_narrow` 25%) plus the remaining ~10 ms demon blit:
S2-4. **The home vignette** (41 -> 43 ms work, 20 fps either way) is its full-screen wallpaper (`vid_blit` 54%, scale 1)
and the figure's idle-time slices: S2-4.

### Speed wave 2: S2-4, the Fun Fair's kept playfield (2026-11-08)

The speed audit 2's cause C3 in the fair: Whack-an-Imp drew its whole booth on every frame (the striped tent, the
sign board with its bulbs and outlined text, the grass bands, nine dirt-ring holes with `fx_isqrt` rows: 57-61 ms, 15
fps) although only the critters, the mallet, the two peeking imps and a few flowers move.

**How (exact).** A fair game may split its playfield into *still* parts (what never changes for a key) and *live*
parts (`mg.h` "the kept playfield", `MgGame.kept_key` / `kept_keys`). The still parts are a backdrop family
(`DOOMO_BACKDROP_MG`, SP7's `backdrop.h`): the GBA build bakes every key with the game's own drawing code
(`runner --bake-backdrops`, `mg_backdrop_draw` in `MGK_BAKE` mode) into `backdrops.bin` in the ROM. A playing frame
asks `plat_stage_begin` for its key, copies the whole picture from the ROM (`plat_stage_restore`, ~3.5 ms of DMA) and
draws only the live parts over it, in their usual order (`MGK_LIVE`). Where the usual order draws a still part over a
live one, that part is put back from the ROM in the very spans it was drawn with: each hole's front ring and the ground
in front of it over the critter rising from it (`hole_front_kept`, down to the lowest row a critter reaches), the sign
board and its marquee bulbs over the imps peeking from behind it (`sign_kept`, `ui_round_rect_inset`). A flower that
lies on a hole makes that hole paint its ring and front again (as a full frame does). No layer bookkeeping, no dirty
rects: the frame is the kept picture plus the live parts, so it is the full frame by construction. Not kept: a shake
(`mg.ox` / `oy`), the results card, the PS1 (compiled out), the Dreamcast and native (no kept backdrop: they draw as
before). The first try, SP7's retained stage with every moving thing a layer, redrew ~21 of 27 layers a frame (the
holes' boxes overlap down each column and the dirty boxes merge), so it saved nothing; the kept playfield replaced it.

Whack's keys: the tent's five sways x the sign's three bulb phases, per tier: 30 pictures, 1.15 MB of ROM.

**Same pixels.** `test_stage` (`stage_kept_minigames_are_pixel_identical`) plays Whack with its bot (Sweet and
Hellfire at 240x160, Spicy at 320x240; READY / GO, the round, a pause, the END banner, the results) with the kept
picture on and off: every frame identical (1,314 / 1,252 / 825 frames drawn over the kept picture), and every key the
game asks for over 3,000 ticks is baked (`stage_kept_minigame_keys_are_baked`).

| window (`speed2_fair.txt`, libmgba) | before (drawn fps, work avg / max) | after |
|---|---:|---:|
| whack play Sweet | 15.1 (57.5 / 63.4 ms) | **20.9** (40.3 / 61.7 ms) |
| whack play Hellfire | 15.0 (61.5 / 69.7 ms) | **20.0** (44.9 / 69.8 ms) |

Floors: `expect-fps 19` / `18` on the two windows. **Still short of 30**: what is left is the live part itself (two
imps with flapping wings, up to four critters, the mallet, the outlined HUD text) plus the 3.5 ms copy and ~2.5 ms of
span restores. Next steps there: the imps and critters as OBJ sprites (G-K1), and copying back only what the live parts
covered two frames ago instead of the whole picture. The other fair games (Gallery 11 fps, Derby 22 after S2-5, Dodge 21-27,
Memory Hellfire 21.5) can take the same `kept_key` split (done in "Speed wave 2: S2-4b", below); Derby scrolls (its backdrop is the rest of its frame after S2-5). The
kitchen, dreams, cutscenes, library lobby / jukebox and the studio STAGE are not done by this landing (S2-4 remains open
for them).

### Speed wave 2: S2-11, the house's view turn and the busy Live layout (2026-11-13)

The speed audit 2's S2-11 (causes C7 / C5), measured again by speed audit 3 (rank 26 and 29): turning the house's
view recomposed the whole room in one tick (106 ms of work, one 117 ms frame), the busy Live layout (test-home's
`room-test 1`: four walkers, three animated pieces) cost 32.4 ms a tick with 27 frames of 50 ms, and Hold the
Door's wave 3 had 4. Four changes, in `gba/src/room.c`, `gba/src/hold.c` and two core files.

**1. The restore's row loops run from the IWRAM room group.** The busy layout already restores one rect per walker
(3-5 rects, about 700 px each a tick), not a row band; what cost the time (`draw_region` 18%) was the per-row control
code of those rects running as THUMB from ROM (about 3 cycles an instruction). `shell_rows` (the shell's row loop),
`wall_rows`, `floor_row`, `row_copy`, the pieces' runs (`runs_plain`, `runs_lut`) and the block checksums (change 4)
are now ARM in the room group (`ROOM_ARM`; the rare row kinds, the roof's, the backdrop's, the lip's and the classified runs, stay THUMB
in ROM, called by `long_call`). The same code and the same pixels.

**2. A view turn is built over 2-3 ticks in the hidden page while the shown page keeps the old view.** A quarter turn
changes the shell key; `render()` used to rebuild the shell tables and the whole page on that tick. Now:

* `build_shell(g, stop)` builds the tables one step at a time (wall strips, the roof's phase rows, chimney rows,
  special ranges, the floor's pattern rows), each with its own key (`table_key`: only that table's inputs, so a turn
  of a square room rebuilds none of the walls' strips, the roof's phase rows or the floor rows), and stops between
  two rows when the tick's work passes `stop` (`ROOM_SLICE_STOP`, 22 ms; 48 rows at least per call, so a build is
  never starved). A table being rewritten has key 0: a build that is dropped half way leaves nothing that looks
  whole. The roof's two pixel functions (`room_roof_pattern`, `room_roof_slope`) are ARM in the room group (about
  three times as fast as from ROM); the special ranges' rows skip the calls outside `d = 1..dmax` (no slope pixel
  is there).
* The page is then drawn a band of block rows at a time (`build_bands`: the shell and the sprite pieces of the draw
  list as it stood when the tables were done, each band checksummed as drawn). The closing pass is the ordinary
  incremental frame: the page's records say what the bands drew, so it adds the actors, the cursor and whatever
  changed since, puts back anything drawn over the page meanwhile, and the frame flips. It runs on the tick of the
  last band when it fits there (`ROOM_SLICE_LAST`, 26 ms: the last ordinary frame's cost is the estimate), else on
  the next one.
* A slice tick says "no flip": `hold_room_slice()` (`hold.c`, bit 1 of the build flag, one tick) and the core draws
  nothing over the room on it: the new `PLAT_BUILD_BUSY` op of `plat_build_frame` (`plat_ext.h`), asked once after
  `plat_room()` in `home_draw`; on the GBA it is 1 on a slice tick, on the host and the Dreamcast the weak default
  0, and the PS1 is not asked (the call is not in its home group). The logic runs on at 30 ticks a second.
* **Repeated turns** (the right stick's flick repeats while held, Photo mode turns on every press): a turn asked for
  during a build drops it and starts the new view's (`B->bkey`, the page's `valid` cleared); after two such restarts
  in a row (`B->bturns`) the frame is drawn in one go, so turns held down cannot keep the screen from changing (the
  exception: a human mashing L / R every 4-5 ticks on the busy layout, whose build takes 3-4 ticks, runs into that
  one-go frame: 2:64 3:1 4:1 5:1, up to 84 ms, at a turn every 4 ticks; every other period from 2 to 8 ticks, and
  the cottage at every period, stays in two vblanks; the GBA has no stick, the final picture is right either way,
  the PS1 and the Dreamcast do not slice). Turned
  back to the view on screen, the page is copied forward as before. Any other change of the shell key during a
  build (the light, the room), a frame gap or a lost claim ends it (`reset_state`).
* No resident byte: the room group grows 3,588 -> 9,512 B (with change 4) inside the 3D group's 10,352 B slot; `RBig` (the house's
  region) loses `match` (56 B, now a stack array in `incremental()`) and gains 32 B of build state.

**Pixel-changing.** A turn's first picture of the new view appears later than before: 2 ticks in the cottage, 3-4
on the busy layout (the old view stays that long), instead of one 117 ms frame that never fitted a tick. Before / after: ticks 131-135 of a Build-mode turn on the base ROM and on this one
(`turn_before_after.png` in the package's evidence: the old view is held on ticks 132-133, the new one is
whole on 134, byte for byte the base ROM's frame of tick 133). Proof that nothing else changed: `vhash-seq` of
every tick of the speed2 house script, 2,296 frames: 2,286 equal the base ROM's, 4 are the held ticks of its two
turns, and 6 are the first 1-3 frames after each of the three scene loads, where the load fade's level differs
because the load is shorter (the fade is a register driven by real vblanks; every one of those frames is the
same picture, less faded). A second script turns the view in every mode (Build, Photo, Live, the busy layout), single,
mashed every 2-3 ticks and back and forth, with a held piece and a daylight step in between: of its 704 frames 672
equal the base ROM's, 30 repeat the previous frame (a turn's held ticks: 1-2 in the cottage, 3-4 in the busy layout,
up to 6 when turns restart the build) and 2 are load-fade frames; none is another picture. A third script opens
the START menu on the tick the view changes and 1-3 ticks later (a build still running under the menu): 486 frames, 478
equal the base ROM's, 6 held (2 a turn), 2 load-fade frames.

**3. HomeMart and the Black Market ask for the UI group's loops** (`plat_ui_loops()` at the top of `mart_draw`): their
preview picture (scale 2) went through `vid_blit_c` from ROM because the slot still held the room group (6 ms of the
Black Market's 33.2 ms, which sat a hair under the 33.3 limit). Same pixels (frame hashes of every tick of the
`house` script); not asked on the PS1.

**4. The checksum pass and the cursor diamond (found by the review on the rebased tip).** The busy layout's
walker / animation bursts (every 8 ticks: the three animated pieces, the cursor's blink and the walkers' steps, two
ticks in a row because each of the two pages needs the change) cost 34-36 ms of work; on the tip that was 2 frames
of 50 ms in 130 ticks, because only 0.1-0.3 ms kept the bursts inside two vblanks (a tick of 35.7 ms or more
misses). The profile of the window showed two more pieces of THUMB-from-ROM control code, not pixels:
* `incremental()` step 1 (whatever was drawn over the room since this page's last frame: every block's checksum
  against the page's) called `block_sum` for each of the 255 blocks and compared at ROM waits: 59,600 cycles
  (3.5 ms) every tick. `scan_row()` (ARM, room group) now does one block row and returns the mask of the blocks
  whose sum changed (rows with no change skip the run bookkeeping), `store_row()` does the stores (`sums_store`,
  the turn's bands): about 1.6 ms off every tick. `BLOCK_ROW` binds its four words to r0-r3, because `ldmia`
  fills its list in register order whatever order it is written in: with free registers two inlined copies could
  mix the words in different orders, and a stored sum would never equal the scan's (the first build of this change
  recomposed the room every tick for that reason, 54 ms a tick).
* The cursor diamond (it blinks every 8 ticks, so it is in the burst) was six Bresenham walks of `put_px` calls,
  run again for every dirty rect it touched (about 1 ms of a burst tick). The 96 pixels that walk puts down
  (a pixel two segments reach keeps the later colour) are a ROM table now (`cur_pt`), drawn by an ARM loop with the
  clip (`cursor_px`): about 0.9 ms off a burst tick. Same pixels (the `room-parity` lines with a cursor).
Result on the busy layout: work avg 26.1 -> 24.4 ms, max 36.0 -> **33.8 ms**, 2:130 (before the change on the same
tree: 2:127 3:2), about 1.9 ms under the miss line.

**Tests.** `make -C gba test-home`: `room-parity` path 3 (`home.txt`, block 1f: every golden line 0..57 drawn as a
turn built slice by slice, hashed against the one-go golden, and failing unless the turn took 2 slice ticks at least;
a mutant that never slices fails the first line), `room-parity` path 4 (block 1g: every shell line 5..57 drawn right
after the line before's, on a cleared page, with every cache kept, the tables included), path 5 (block 1h: one input
of a room changed at a time, 10 inputs on 6 roofed / lit rooms, the changed room drawn after the original must equal
it drawn alone: a table whose key missed an input shows the old picture). Checked with mutants that drop one input
from a table key: the roof's screen-space inputs fail path 3, the floor planks path 4, the wall paint, the light
level, the tint, the ceiling and the wallpaper path 5 (the golden lines alone, which differ in several inputs at
once, caught none of the last five) and `home_turn.txt` (a turn each way in Build mode, single turns
in Photo mode, the busy layout with single turns and three in a row, which draws the third in one go, one 67 ms
frame: `expect-fps` and `expect-gap`; `home.txt`'s `home_steady` and `home_rotate` floors are 29.5 now, `home_rotate`
with `expect-gap 34`). `core/tests/test_home_score_opaque.c`:
the scene draws nothing over the room on a build tick, and HomeMart asks for the UI loops each frame. The speed2
house script closes the turn, the busy Live layout and Hold the Door with `expect-fps 29.5` and `expect-gap 34` (no
frame over two vblanks; `tools/speed2.py` keeps `expect-gap` out of the PS1 and Dreamcast scripts). `expect-gap`
reports and goes on under `--no-fps-gates` like `expect-fps` (before, the report-only `test-speed2` and
`profile-speed2` stopped at the first slow window).

**Measured** (libmgba, `make -C gba test-speed2 SPEED2=house`, base `4c0f369e`; drawn fps, work avg / max ms):

| window | before | after |
|---|---:|---:|
| rotate view | 27.5 (14.7 / 106.2), one 117 ms frame | **30.0** (10.4 / 22.9), none over 34 ms |
| live, 4 chibis (room-test 1) | 26.8 (32.4 / 47.7), 27 frames of 50 ms | **30.0** (24.4 / 33.8), none |
| defend siege wave 3 | 29.5 (31.4 / 37.2), 4 frames of 50 ms | **30.0** (25.6 / 30.0), none |
| defend tutorial | 30.0 (28.8 / 35.6) | 30.0 (**22.8** / 27.2) |
| defend siege freeze + double clock | 30.0 (30.4 / 35.4) | 30.0 (**25.2** / 28.7) |
| black market | 30.0 (33.2 / 34.7) | 30.0 (**28.7** / 30.2) |
| homemart cursor move | 30.0 (31.6 / 32.0) | 30.0 (**29.1** / 29.4) |
| homemart season tab | 30.0 (26.9 / 28.4) | 30.0 (**24.5** / 26.0) |
| every other house window | 30.0 | 30.0 (1-2 ms less) |

`make -C gba test-home` (same ROM; base = the tip before S2-11): `home_steady` 29.2 -> **30.0** (work 29.8 -> 23.1 ms,
max 29.9, the 5 frames of 50 ms gone), `home_rotate` 24.5 -> **30.0** (max work 134.9 -> 34.7 ms; two turns, every frame
two vblanks), `home_modal_busy` 22.7 -> 25.0 drawn (the Score panel over the walkers: 160 ms worst -> 119.5), the first
house frame under the load 187 -> 152 ms. `home_turn.txt`: every window 30.0 with its worst frame 33.5 ms but the
three-turns-in-a-row one (29.6 fps, one 67 ms frame, by design). 279 parity lines (108 old, 58 + 53 + 60 new) pass; the
108 old fingerprints are the base ROM's. The life group (`hold.c` was touched) has the same frames by vblank as the tip in
47 of its 48 windows (`life: shop gifts tab` moved one frame from 2 to 3 vblanks, work 35.4 -> 35.5 ms, a window that
misses at 21 fps either way).

**Memory** (the tip `ee4e053` and that tree + S2-11, both built clean). ROM 8,087,036 -> 8,091,916 B (+4,880); EWRAM
`.bss` 245,788 B and 15,460 B free, both unchanged (ledger row 47); IWRAM resident 11,256 B, `.iwram_bss` 4,084 B and
the main stack's 6,308 B unchanged; the room group 3,588 -> 9,512 B of the slot's 10,352 (840 B free; `scan_row` 504 B,
`store_row` 396 B, `cursor_px` 208 B of it). PS1: the EXE, `OVL.BIN`, `TEXT.BIN` and `SFX.BIN` are byte for byte the
tip's (sha256 of both builds; the two core hooks are not built there), `_end` 0x801ee3e0, 72,736 B below the stack top
with the boot FMV, delta 0 B (the tip itself is 992 B under the 72 KB gate). Dreamcast runs the same core with the weak
`plat_build_frame` and `plat_ui_loops` (0).

**Still short.** The entry into a house (the first frame 152 ms, then another 129 ms recompose the tick after, under
the load fade and the iris: S3-10) and the stress layouts `home_cellar_full` (26.0: 8x8, 40 pieces all animating
together), `home_modal_busy` (25.0, one 120 ms frame when the Score panel opens over the walkers) and `home_defend_w3`
(14.7: 10 walkers + the player through 24 lit pieces) are not changed here (they were not in the package; the
audit 3 lists them with H2 / S3-10). A turn asked for every 4-5 ticks on the busy layout (see Repeated turns) draws one
frame of up to 84 ms. The creator's hat try-on, which the roadmap row names, was not touched. The PS1's busy layout,
28.8 fps on the base (the 3D player model's polygons), is 30.00 on the PS1-FLAT tip.
### Speed wave 2: S2-9, the workshop (2026-11-13)

Speed audit 2's cause C7 and C4: Rivet's workshop ran at 17.9-26.7 fps (the Weld tab, a part change, the Armory) and
froze for 260 ms three times a visit: `weld_gfx` composes a 96x64 weapon picture in one tick (`outline` + `seg` 36%
of it), and the workshop asks for a new picture with every part tried and for three a test-fire cycle. S2-5 had
already sped up the welding minigame (30.0 fps); this package is the workshop. Built on `4c0f369`; the numbers below
are measured again on the tip it landed on (`d530565`: with the owner's Talk screen on the GBA ROM and the 240 Hz music
IRQ), that tip being the "before".

**The picture in slices (`core/src/weld_slice.c`, `weld_view_image_sliced` / `weld_view_prefetch`, `weld.h`).**
`weld_slice.c` includes `weld_gfx.c` a second time (`WELD_SLICED`) and builds its recipes on primitives that can stop
and go on: a composition is a fixed sequence of *units* (a lone pixel, one filled primitive row by row, an outline
scan row by row), a pass spends a budget and notes the unit and row it stopped at, and the next one skips the units
before it without their geometry. The filled rows are written for speed and are ARM code in the UI group of the IWRAM
overlay: numerators stepped instead of multiplied, divisions by a reciprocal, tones compared by multiplication, a row
cut to the run its pixels can lie in. Every shortcut is exact: `test_weld_slice` compares the two builds pixel by pixel
over thousands of random weapons, every frame type and all four animation frames, composed at once and in slices of
every size down to one unit. A picture is never visible half drawn (its cache key is 0 until the last slice) and the
picture shown before stays up while the next one is made (`*ready` says which one came back; none at the very first).
The workshop asks for the picture of the part under the cursor and, once that is ready, composes ahead the test fire's
two frames and the design one step further along the row under the cursor (`ws_dir`), in the Armory the next weapon down or up
the list. Where it runs: **GBA** in the frame's idle time, one pass until 1.5 ms before the vblank
(`gba/src/pslice.c`, `weld_idle_next` / `weld_idle_run`; a pass costs ~0.9 ms before its first unit, so it is one long
pass; a slice of 350 units inside the frame only when four ticks went by without one); **PS1** inside the frame, one
slice (350 units, 1.5-5 ms) a tick: the platform's gate counts the frame's drawing, not the logic tick before it
(11 ms there), and with room for "one more" three slices ran in one frame and it took 3 vsyncs; **others** compose in the
call as before. The cache is `weld_view_image()`'s two pictures, and on the GBA two more in the portrait cache's block
pool (`portrait_pool_big`: 16 of its 48 blocks each, least recently used first out; the workshop shows no portrait
there). Cross-stream: `portrait.c` / `portrait.h` got that one entry point (not built on the PS1).

**The workshop as kept panels (GBA, `workshop.c`).** The profile of a steady Weld-tab frame (29.9 ms) was spread over
everything the scene draws: the backdrop 4.3-5.1 ms, the header (tabs, outlined title) 4.9, the list 8.7, the pane's
window 4.5 and picture 5.3, the stat bars 1.1-3.1, the prompt bar 1.0. So the scene now keeps what does not change:

* the **part list's rows but the cursor's** are a solid panel (`PANEL_OW_OBJECTIVE`'s entry, `plat_panel_solid`) on the
  window's plain fill (`ui_window_open`, `ui.h`: the window without that rect); the cursor's row, a pill 12 rows tall
  from 2 above its row, is the panel's hole, so stepping through a part's options keeps the panel (a value changes
  only the hole's row). With the cursor on row 1 or on the second to last row the pill would stick out of the rect
  (rows are 11 apart, pills 12 tall) and the list is drawn whole; the rect starts below row 0's pill and ends above
  the last row's. The key: the rows it shows (values, lock marks), the scroll, the cursor's row, the layout, the
  language and options (`ui_panel_key`). `ui_style_use` sets the style `ui_value_row` reads when the platform lost the panel
  and the rows are drawn again after the pane's window;
* the **stat bars** of both panes (`PANEL_OW_CLOCK`'s entry): the key is the weapon's bytes, the place and the blink of
  a bar under a quarter; not under the message box that slides over them at 240x160;
* the **header strip** (`PANEL_OW_PROMPT`'s entry): the tabs, the title, the bench hint, 17 rows; the key is the
  selected tab and its bounce, so it is drawn again twice a second;
* **the panels are shown last** in the frame (`workshop_draw`): a panel shown earlier makes every later 2D call whose box
  touches the shown panels' bounding box take the GBA's slow, checked path (`pn_route`): the stat bars drawn after the
  list's and header's panels cost 9.7 ms instead of ~4. A frame whose key is new draws its content first, in the usual order, and the panel's `begin` / `end` only
  capture it (drawing inside a panel took 90 ms in S2-6);
* the backdrop leaves out the windows' interior and the header strip (`ui_backdrop_holes`, as the studio and the
  creator).

**Same pixels, and what changes.** `test_panel` plays the workshop (a story town with four weapons: the cursor down the
whole list, the scroll and the wrap, the options of a few parts, up again, the Armory and its list, back) with the
panel cache on and off at both resolutions: every frame identical, 1,270 of 1,390 panel begins kept at 240x160 and
none spoiled. Three pixel-changing steps, GBA only (the PS1 and the Dreamcast draw the screen as before; the slice
ticks of 3. are the PS1's too); before / after screenshots of the three windows are in the evidence of this package
(`before-after-act_workshop*.png`):

1. **the stat bars have no shine** (`ui_bar_still`): a 2 x 2 px white spot sweeping across each bar every two seconds,
   which changed the panel's pixels on every frame it was on a bar (+5 ms on half of the frames);
2. **the backdrop is its bands and seams** (`ui_backdrop_flat`): no drifting dots, hearts, stars and twinkles. They were
   2/3 of the backdrop's 4.5 ms and show only in the slivers the two windows leave (a few pixels between and around
   them); the header strip is flat. The welding sparks (six sparkles over the backdrop) are drawn as before, hidden
   in the strip;
3. **the old picture stays up while the new one is composed** (the slice ticks): after a part change the weapon shows
   the previous design for about 7 ticks on the GBA (measured: a picture takes 6-8 ticks of idle time at the Weld
   tab's 22 ms frames; longer while the cursor moves faster than pictures are made, and on the PS1, one slice a tick,
   ~14 ticks); the very first picture of a visit appears ~7 ticks after the scene's first drawn frame, the pane
   empty until then; the muzzle star waits for the real fire frame. Stepping onto a locked design (drawn as a
   silhouette) shows the old weapon's silhouette for those ticks (the review's shots: the Pistol's outline for a tick
   or two before the locked frame's). (The windows' sliding glint and the selected tab's bounce are unchanged: the
   creator stills them, this screen does not need to.)

| window (`speed2_action.txt`, libmgba) | before (the tip `d530565`; drawn fps, work avg / max, frames by vblanks) | after (`d530565` + S2-9) |
|---|---|---|
| workshop | 17.5 (43.5 / 264.1 ms; 2:1 3:86 15:2 16+:1) | **30.0** (22.3 / 27.9 ms; 2:130) |
| workshop part change | 20.7 (38.3 / 39.5 ms; 2:4 3:17) | **30.0** (22.2 / 27.3 ms; 2:30) |
| workshop armory | 26.0 (34.5 / 35.4 ms; 2:52 3:26) | **30.0** (21.2 / 25.5 ms; 2:90) |
| weld intro card / welding (S2-5's, untouched) | 30.0 (28.9 ms) / 29.9 (29.1 / 35.2 ms) | 30.0 (28.8) / 29.9 (29.1 / 35.4), every frame 2 vblanks |

(On `4c0f369`, where the package was built: 18.7 -> 30.0, 23.4 -> 30.0 and 26.7 -> 30.0, the same picture.)

Floors: `expect-fps 28` on the three workshop windows of `speed2_action.txt` (`SPEED2_GATES=1`; on `d530565` the gated run
stops earlier, at the level select's own floor: 24.2 fps with and without this package, a LEVELS / S3-8 matter; with the
level select's floors read as plain `fps` every other floor of the group holds). Steady frames on `4c0f369` (700
ticks after the entry, 150 ticks): Weld tab 17.3 fps (47.5 ms avg, a 260 ms frame: the test fire recomposed pictures
the cache had thrown out) -> **30.0** (22.2 / 26.9 ms, every frame 2 vblanks), Armory 26.7 (34.1 ms) -> **30.0**
(21.1 / 25.8 ms). **PS1** (Redux, `ps1/harness/speed2.sh`, `d530565` and `d530565` + S2-9): workshop 28.78 fps with three 100 ms
frames -> **30.12**, every frame 33 ms; part change 30.51 -> 30.00 with one 50 ms frame at the window's start (2 ticks after the press): its update and draw took
18.6 ms, and exactly 33,433 us (two vblanks, the same figure as the 4-vsync frames at a scene push) pass between the
previous vsync and `gfx_begin`: that is `hcmd_poll`'s lockstep stop (`ps1/src/hcmd.c`: `DrawSync`, the harness serves its
commands, then one more vblank so the pad is read again), not the game's code; the stop falls on the window's first frame
(the baseline's 100 ms composition frame at the press probably moves where its stops fall; the 50 ms frame follows the
press when the script moves it, and a window opened 12 ticks after the press has all 30 frames at 33 ms; on `d530565` most
windows of the group, the level select's and the arena's included, have one such frame, with and without this package),
armory 30.17, weld intro 30.17, welding 30.12 as before. **Dreamcast** (Flycast, `dc/harness/speed2.sh action`): every
window 30.0 and no tick over 33.3 ms (on `d530565` + S2-9 the group's worst tick is 27.5 ms, in the arena modes; the
workshop's entry 22.7 ms on `4c0f369`, 23.9 ms before); the Dreamcast composes in the call as before and keeps no panels
(`WS_KEPT` 0), so its screen is unchanged.

**Left** (measured on `d530565` + S2-9 with a probe script outside the speed2 windows; the review found the same):

* **the scene change:** the overlay load (180 ms) and the first drawn frame (76 ms: the caches of the window and pill
  shapes are cold) at the workshop's entry, in the settle before the windows (S2-10's loads and fades). The first weapon
  picture of a visit waits for the first draw's idle time;
* **a tab switch (L / R): one frame of 38-45 ms of work** (3 vblanks, 50 ms) every time: both tabs' panels get new keys,
  so the frame draws everything and captures the panels (28 of 28 switches in the review's random soak: 37.8-46.1 ms).
  The **first Armory open of a visit is one 100 ms frame** (93 ms of work, 6 vblanks; 335 ms on `4c0f369` before
  this package). Next step: capture
  one panel a frame after a switch, the others drawn plain;
* **a message box over the stat bars** (the starter kit, 120 ticks of a first visit; 150 after a weld; 90 after Equip,
  Copy and Scrap): the stat bars are not kept while it is up (the box slides over them at 240x160), the frame is
  28-31 ms instead of 22, and with the cursor moving one frame in 60 takes 50 ms (DOWN held: 2:60 3:1, work max
  39.2 ms; "Copy to the table", a tab switch with the message, one 46 ms frame). Next step: the box's rect as a hole
  of the stat panel, in its key;
* the title text outline (`vid_glyph_dilate` + `glyph_dil`, 16% of the welding frames) is the next thing in the welding
  windows (29.1 ms of work on `d530565`, 4 ms under the miss line);
* the 176 B of new statics (`Ws` 100 B, the panel keys and plans) could move into the arena (`plat_scene_scratch`, as on
  the PS1); they take room CR5a freed (ledger row 51).

### Speed wave 3: S3-1, the sim's 15-minute pass (built 2026-11-13, landed 2026-11-15)

Speed audit 3's miss 5 / row 24: every 1,125 ticks (37.5 s at the default clock) about 17 drawn frames of 50-67 ms in a row
on every free-play screen (shop gifts tab 21.5 fps, citizen picker 22.9, apartments 25.7, Options Accessibility 23.7 / 28.2,
the pet's five frames of 67-84 ms, the pet-care boss 28.6). `sim_init`, a load and a fast-forward set every resident's
stamp to the same game minute and `sim_tick` took 32 slots a tick round robin, so all 1,000 residents came due in the same
32 ticks, forever (`update_resident_ex` 10.7-14.7 ms a tick, `memmove` 2.6-4.7, `gene_get` + `res_get_persona` +
`sim_check_problems` 3-4).

**The pass moves with the clock** (`sim_tick`, `sim_int.h` "S3-1"). The cursor earns slots at a steady
`DOOMO_MAX_RESIDENTS` per `SIM_INTERVAL` (15) game minutes, whatever OPT_DAY_LENGTH and OPT_SIM_SPEED say: a tick adds
`SIM_PASS_NUM * speed` (200 x 4 at the default) to a credit and a slot costs `SIM_PASS_DEN * ticks_per_minute` (3 x 300),
so the default clock visits 0.89 resident a tick (one update most ticks, none in the rest) and the fastest clock 14.2.
`SIM_BATCH` (32 -> 16) is the hard cap of a tick; credit over it is dropped (the pass then takes a little longer than the
interval and an update lives the minutes it really waited). The credit is a `uint16_t` in the padding of `SimState`: no new
RAM. A visit that would live fewer than `SIM_PASS_MIN` (8) game minutes (the first pass after `sim_init`, a load or a
fast-forward: every stamp is "now") leaves the stamp alone, so the next visit, one interval later, lives all the minutes:
none lost, none counted twice. In steady state a resident is visited exactly every interval and lives 15 minutes each
time. **Old saves:** the stamps and the cursor are not saved (`save.c` stores no `SimState`); every load calls `sim_init`
(`fp_saveload.c`), which sets them again, so an old save needs no migration and its first two passes are the "wait one
more interval" case above (nobody waits longer than 1.5 intervals, `test_sim_pass`). Fast-forward (`sim_advance_minutes`,
sleeping, travel) is unchanged: hour chunks, a resident is updated when 15 minutes are due (`SIM_MIN_ELAPSED`).

**The second find: a new bond cost 3-7 ms** (`town.c`). With the pass spread, the heaviest resident updates were the
ones that create a relationship: `rel_get_or_add` moved on average ~4.6 KB of the sorted edge table (1,500 of 2,048
6-byte records, 2-byte aligned) with libc `memmove`, which copies such a block byte by byte (about 11 cycles a byte): 2.4%
of the ticks of a default-clock Classic island, a 50 ms frame on any screen above ~29 ms. `edges_open_gap` moves
halfwords, four a round, from the top down; `rel_remove_at` (one function now: `sim_social.c` had a copy of `town.c`'s
`remove_edge`) closes a gap the same way from the bottom up (GBA and the host tests only; the PS1 and the Dreamcast keep
`memmove`). The
hub's worst resident tick went 6.8 -> 3.2 ms and the shop window's 15 frames over 33 ms (first try of the script) -> 0.

**Not the same sim, on purpose.** The updates come in another order (one resident after another over the interval instead
of all of them in id order inside 32 ticks), so the seeded random path of the sim is another one, with the same rates.
Re-recorded goldens: `test_sim_x4` (`sim_x4_same_town_as_before`: the freeplay, story-possession and fast-forward hashes:
X4's equivalence was proved at its landing) and `test_sim` (`sim_news_records_print_the_old_headlines`: the 3-run news
stream 16,575 -> 16,629 bytes, same templates). No scene's pixels change by themselves. The Classic island's run in
`life_stage_property_no_minor_romance` wrote a crush headline for "Wisp Willow" (an adult); the test's name matcher read
the kid "Wisp" inside it: the matcher now reads the longest name (oracle test: the kid alone is still the kid).
**Behaviour to know:** after a clock jump outside the sim (the story sets 09:00 or 21:30 after `sim_init`, night fishing 23:00)
the residents' activities are brought up to date over the next interval, not within one second (it was a burst of 50-94 ms
frames: the story-map entry second). Readers of `activity` that lag by up to one interval after such a jump: the overworld's
sleeping ambient figures (`overworld_npc.c`), the island's park and wandering figures and its "who is here" counts
(`fp_island.c`), the apartments' rows (`fp_apartments.c`), the citizen's and the roster's activity lines and the roster's
awake / here / sleeping filters, `dream.c` (was the resident awake) and the cafe's dinner guests (`cook_data.c`); none of
them is a rule, all of them read a picture of the town.

Tests: `core/tests/test_sim_pass.c` (once per interval and at most one update a tick at the default clock, the passes after a
load and after a fast-forward, every day length and speed, determinism: 5 of the 6 fail on the old sim, the determinism test passes on both by design) and `test_town.c`
(`relationships_insert_and_remove_match_a_reference_table`: fails if one halfword of the move is wrong; a static assert
pins the edge to 6 bytes, three halfwords). New speed2 group `sim`
(`speed2_sim.txt`: the hub, the shop's gifts tab, the citizen picker and the pet, 1,200 ticks each, so one pass is inside
every window; `expect-gap 51` (no frame of 4 vblanks or more: the check that sees the pass burst) and `expect-fps` floors of
29.8 (hub) and 29.5 (shop, picker, pet), which fail on the tree before S3-1).

| window (libmgba, seed 1, before = origin `cb7d48d9`) | before: drawn fps, frames over 33 / 50 ms, worst | after |
|---|---:|---:|
| `speed2_life`: shop gifts tab | 21.2, 16 / 15, 100 ms | 29.5, 2 / 0, 50 ms |
| `speed2_life`: citizen picker | 23.1, 20 / 15, 100 ms | 29.5, 3 / 0, 50 ms |
| `speed2_life`: options page turn to Accessibility / Accessibility | 23.7 (5 / 2, 67 ms) / 28.2 (9 / 0) | **30.0** / **30.0**, 0, 34 ms |
| `life_speed`: apartments | 25.2, 22 / 15, 84 ms | **30.0**, 0 / 0, 34 ms |
| `sp4_tour`: pet boss | 28.6, 7 / 5, 67 ms | **30.0**, 0 / 0, 34 ms |
| `speed_tour`: pet | 28.5, 5 / 5, 84 ms | 29.8, 2 / 0, 50 ms |
| `sp4_tour`: roster cursor | 19.0, 22 / 15, 117 ms | 22.8, 17 / 9, 100 ms (the move's own portrait render) |
| frames over 33 ms in the four tours (`speed2_life`, `life_speed`, `sp4_tour`, `speed_tour`) | 181 + 36 + 41 + 304 = 562 | 155 + 11 + 29 + 314 = 509 |
| frames over 50 ms in the four tours | 278 | 213 |
| `sim` group: hub / shop gifts / picker / pet, one interval each | 12 / 17 / 27 / 42 frames over 33 ms (worst 84 / 100 / 84 / 100 ms; 4 / 14 / 14 / 24 over 50 ms) | **0** / **0** / 7 / 16 (worst 34 / 34 / 50 / 50 ms; none over 50 ms) |
| `sim`, the same tree with the resident updates switched off (the floor) | | 0 / 0 / 4 / 6 frames over 33 ms; mean work 14.2 / 29.1 / 30.0 / 28.2 ms (after: 14.9 / 29.5 / 30.6 / 29.5) |
| `sim`, graph full (the harness's turbo play for 4,500 ticks, then default clock), hub (measured on `698f4eee`) | 21 frames over 33 ms (worst 67 ms) | 1 frame (50 ms) |

(First measured on `f91bd3e4` on 2026-11-13; the table is the tree it landed on, both ROMs built clean on 2026-11-15.)
Windows that lost frames (single 50 ms frames, all within ~3 ms of the budget; frames over 33 ms before -> after, drawn fps):
the news third tab 0 -> 10 (30.0 -> 28.3; it also shows other headlines now, the sim's random path changed: 8 lines of
text instead of 7; work 32.9 -> 33.5 ms), the island town hall menu 9 -> 19 (27.1 -> 25.7: nine new 3-vblank frames;
the 4-7 vblank frames are the map parts it builds under the menu, S3-14), Black Market 4 -> 9 (29.3 -> 28.5), the shop's
cursor move 2 -> 4 (29.0 -> 28.0), "invaded" 3 -> 5, add-member role 12 -> 13, the cafe counter 1 -> 2. Their own work is
31-33 ms; the sim's work used to arrive in 32 ticks every 1,125 and now arrives in every tick.

**Still short of "no frame over 33 ms from the sim":** the pass no longer produces a run of long frames anywhere (no
4-vblank frame in the group, the worst is a single 50 ms frame), but its work now arrives as a steady 0.4-1.3 ms in every
tick instead of 11-15 ms in 32 of them (the same work over a 1,125-tick interval: the hub window's mean is 15.0 ms
before, 14.9 after, 14.2 with the pass off). Against the floor the average work of a tick is +0.7 ms in the hub window,
+0.4 shop, +0.6 picker, +1.3 pet, and +0.3 ms median (+0.7 mean: some pages show other headlines) over the 54 windows of
`speed2_life` and `life_speed`. A window within ~3 ms of the budget still loses a frame now and then. Frames over 33 ms,
floor -> after: picker 4 -> 7, pet 6 -> 16 (the pass's own share: 3 and 10 frames), Black Market 3 -> 9, the news third
tab 0 -> 10, the shop's cursor move 0 -> 4: S3-13's "menu headroom" list. Two ways to close the rest were not taken. A
cheaper `update_resident_ex` (a venue meeting or a problem check is 2-3 ms) is a package of its own. Skipping the pass on
a tick that ran long would tie the sim's results to frame timing: a seed would no longer give the same town on every
platform, and the tests and harness scripts depend on that.

### Speed wave 2: S2-4b, the Fun Fair's games, title cards and results cards toward 30 (built 2026-11-13, landed 2026-11-15)

Speed audit 2/3 for the fair on the GBA (windows of `speed2_fair.txt`, work per drawn tick): Whack 40-45 ms (20-21 fps),
Gallery 85 ms (11 fps, logic 19), Derby 37 (22 fps), Dodge 36-42 (20-27), Memory Hellfire 38 (21.5), Memory Sweet 31.6 with
three 50 ms frames, Catch Hellfire 30.8 with hitches. Every one of them drew its whole booth again on every tick, and the cost
was never the pixels: it was the number of calls (a circle is a rect call per row, an imp is 60 calls, a card back 50).

**What changed (the mechanisms, all of them in `mg.h` "bands, undo, stamps, the shake").**

* **Stamps.** An actor that is a pure function of a small key (an imp at one wing beat, a bullet, the cloud couch at one tick of
  its sway, a cardboard card, a cherub, a weapon, a heart of the HUD, a sparkle of one size and colour) is *baked*: the native
  runner draws `stamp(key)` with the game's own drawing code on a cleared screen and `build/gen/backdrops.bin` (SP7's file, now
  "BKD2") keeps the box of what was painted. `mg_stamp(key, x, y)` draws it as one image (`plat_stage_stamp`: a binary search of
  the table by an ARM function of the IWRAM room group, then `vid_blit`); it returns 0 where no stamps are kept (PS1, Dreamcast,
  native without the stage, the 320x240 sizes) and the caller draws the actor with the very code the baker ran. Equal pictures
  (the couch at the 50 ticks of its period, a wraith at 240) are stored once. **`BACKDROP_STRIP`** is a stamp that may touch the
  side edges: the Gallery's water (240 x 17) and the Derby's bunting.
* **Bands.** A kept picture may hold only some rows of the screen (`kept_part`): the Gallery's tent at each of its 5 sways and
  its counter, Whack's tent (15 keys) and field. Memory keeps the whole table with every card face down, one picture a tier
  (3, 38 KB each): the 12-20 card backs of 1.2 ms each are one DMA of ~4 ms.
* **Undo.** A still part the usual order draws *over* a live one (Whack's hole fronts over the rising critter, the sign over the
  peeking imps) or a live one drawn over a kept one that must stay under it (Memory: a sparkle floats under a face-down card, the
  tail of a matched wraith falls under the card below it) is put back from the picture with `mg_undo(box)` and the part's own
  drawing call: every `mg_rect` and UI shape then restores its span instead of painting, clipped to the box. A list of the
  restores of something that never moves is recorded once a round (`mg_undo_rec`) and replayed (`mg_kept_puts`, one ARM call,
  `plat_stage_restore_list`).
* **Work taken out of the frame** where it was not drawing: the crowd's `x % 6` by folding (`mg_mod6`, tested for every value),
  its hops from a 40-entry table, boost pads and hurdles culled before they are hashed or divided for (Derby); the cards' centres
  made once (Memory: `card_x`/`card_y` were 5% of the frame); the hit flash's full-screen checker through the UI group's
  word-at-a-time `vid_checker_ui` (12.7 -> 7.9 ms, `plat_ui_loops()` before it), which then takes eight words at a time
  with `ldm` / `stm` (7.9 -> ~5.1 ms; `et_blittest.c` checks it against `plat_checker_m4` on 3,000 clipped cases); the
  Dodge's hit hearts (3 colours, 2 sizes: shapes of ui_raster.c's cache, each computed once, ~0.7 ms) drawn once while READY
  goes by (the backdrop paints over them), so the first hit of a round finds them cached. Together these took the first
  hit's frame from 39.3 to 30.6 ms: it was the one frame of the late Dodge window over 33 ms.
* **A shake** on the GBA is the kept frame drawn unshaken and moved as a whole by the display (`plat_post_offset`).

**What the numbers taught** (cycles, libmgba): a plain rect call ~270 (a 5x5 head ~900 with its eyes), `vid_blit` ~7.8 per drawn
pixel plus ~500 per call (the search, the glue, a row loop of ~35), a DMA restore of long rows ~2 per pixel but ~275 per short
span. So a stamp pays for what costs many calls per pixel (imps, circles, round rects, a bunting of 150 rects) and loses to what is
a few wide rect rows (the far tents, the crowd's heads: both stay live). The kept picture beats both for a big still shape.

**Same pixels.** `test_stage` plays each game with its bot (Sweet, Hellfire at 240x160, Spicy at 320x240; Candy Catch up to its
first Sugar Rush: the rainbow's stripes stop short of the right edge in some phases and the gap shows the buffer's old frame, which
the stage emulation's two buffers hold differently from one) with the stage on and off: every frame identical, and every picture
and stamp asked for is in the baked lists (`stage_kept_minigame_keys_are_baked`; the file's sorted keys, bands, strips and a
sample of the stamps against their drawing: `stage_bake_file_has_bands_and_stamps`). On the GBA ROM itself `vhash-seq` over four windows of 300 ticks from the first tick of each game (Catch, Whack, Dodge, Gallery,
Derby, Memory; Sweet and Hellfire: 14,400 frames) is equal to the base ROM (`698f4eee`, the tip this package started from) with
shakes switched off in both builds, except 10 frames of the scene's load fade: ticks 64-65 of the Gallery and 64-66 of the Derby
in each tier (the fade runs on video frames, not on ticks, and this ROM draws every tick in time). A comparison has to start at
the scene's first tick: the READY and END draws spawn effects with the RNG, so a ROM that skipped a draw before the window drifts
(`gba/build/harness` with `sync on 61`, `seed 1`, `push MG_<GAME> <arg>`, `wait`, `vhash-seq 300`, the same script on both ROMs).

**Pixel-changing (GBA only, listed as the speed defaults allow).** A *shaken* frame of Whack, the Gallery and Memory is the kept
frame moved as a whole: the HUD moves with it (it stood still before) and the strip the move uncovers shows the border colour.
To see it: `shot` a shaken Whack frame (a bonk, tick ~142 of a Sweet round at `seed 1`) or a shaken Gallery frame (tick ~248) in this
ROM and in the base, side by side.

**Costs.** ROM (`backdrops.bin`, the baked pictures, 3.42 -> 3.66 MB): Whack 469 KB of bands (was 1.15 MB of 30 whole screens),
Dodge 161 KB, Gallery 386 KB (water 261 KB, tent / counter 77 KB, stamps 54 KB), Derby 99 KB, Memory 113 KB, the stamps the games
share (imps, Tix, the HUD, sparkles, clouds, gondolas) 119 KB; `backdrops.bin` 3,418,324 -> 3,659,772 B (+241,448: 1,001 entries of 16 B, 608 distinct pictures of 3,643,744 B).
EWRAM -8 B (`mg_bake_key` is gone on the GBA), IWRAM resident 0 B, the room group of the overlay 3,588 -> 3,872 B and the UI group 4,772 -> 5,152 B (the slot is
sized by the 3D group: 10,352 B). The games' per-scene data stays in the scene scratch: the Whack arena 1,524 of 2,024 B (its
recorded restore lists), the Derby's hop table 40 B, Memory's card centres 80 B; no new statics.

**Results** (`make -C gba test-speed2 SPEED2=fair`, the window's drawn fps; work avg / max ms; frames over 33 ms):

| window (`speed2_fair.txt`) | before: fps (work avg / max ms, frames over 33 ms) | after |
|---|---:|---:|
| catch play Sweet | 30.0 (27.8 / 29.4) | 30.0 (23.3 / 24.9) |
| catch results | 30.0 (27.7 / 30.6) | 30.0 (26.4 / 29.3) |
| catch play Hellfire | 29.5 (31.0 / 36.8, 3) | **30.0** (26.7 / 32.0, 0) |
| whack play Sweet | 20.9 (40.2 / 61.7, 73) | **29.9** (17.0 / 22.9, 0) |
| whack play Hellfire | 20.0 (44.9 / 69.8, 79) | **29.9** (21.0 / 28.5, 0) |
| dodge play Sweet | 22.5 (38.6 / 45.8, 64) | **30.0** (21.9 / 24.9, 0) |
| dodge play late | 27.2 (33.6 / 59.4, 24) | **30.0** (19.5 / 30.6, 0) |
| dodge play Hellfire | 20.7 (42.1 / 48.2, 82) | **30.0** (22.9 / 28.4, 0) |
| gallery play Sweet | 11.0 (85.2 / 88.9, 74) | **30.0** (29.2 / 33.1, 0) |
| gallery play Hellfire | 10.5 (87.3 / 94.3, 74) | **30.0** (29.9 / 36.9, 0) |
| derby race Sweet | 22.1 (38.0 / 43.5, 69) | **30.0** (28.6 / 33.8, 0) |
| derby race mid | 22.1 (37.5 / 42.1, 67) | **30.0** (27.7 / 31.6, 0) |
| derby race Hellfire | 22.6 (37.6 / 42.8, 66) | **30.0** (28.7 / 33.4, 0) |
| memory play Sweet | 29.5 (32.0 / 42.9, 4) | **29.9** (21.3 / 26.9, 0) |
| memory play Hellfire | 21.5 (38.4 / 42.7, 74) | **29.9** (17.8 / 24.1, 0) |
| the seven title cards | 30.0 | 30.0 |

Logic ticks per second are 29.9-30.0 in every window (the Gallery's were 19.4 / 18.5). A work maximum over 33.3 ms with every frame
at 2 vblanks (the Gallery, the Derby, the Dodge's first hit) is a tick that borrowed the slack of the one before it. A window that reads 29.9 has every
frame at 2 vblanks (the vblank histogram has no 3 in it); the 0.1 is the window's tick count. (The table's "catch results" window stood
in the last 100 ticks of the round, not on the card: see the landing below.)

**Landing (2026-11-15): the results card held, and the numbers on the tree it landed on.** The package lands on `e587f9c`, measured on `41df852` (PS1-RAM,
DC9C, TM2d-DEPTH, TD1, CR5-FIX, CR4 A1b and TM2F-Q8 on top of `b9e74a5`; TD2 and TM2E-ACTIONS landed after it, Talk and sim code
the fair does not call, so only the core tests and check-gen ran again; the fair group on `5aa25cd`, `366ee6c` and `41df852` + S2-4b reads the same as the table below, measured on `b9e74a5`, but for
0.1 ms in two work figures). It was rebased onto `b9e74a5`
(S2-9, S3-1, CR-BODY, CR4 A5, CR5, TM2c-PLAN, TUI-TALK, DC9B, DC6D, the owner's Talk screen on the ROM and the music driver on a 240 Hz
timer IRQ among the commits since; on `2bc6130` and `0cce022` every window read within 0.2 fps of the table below, the Derby's Sweet
window with no 50 ms frame). Two changes came with the landing:

1. **The results card is held** (`mg.c`: `results_rows`, `results_still`, `draw_results(held)`; S2-1's `ui_modal_hold` with the key
   `&mg.shown`). The card was a full redraw of the booth every tick (`mg_kept_draw()` is off on `MGP_RESULTS`: the dim lies over
   everything): Whack 10.9 fps (87 ms of work), Dodge 14, the Gallery 9.8, the Derby 15, Memory 12, Candy Catch 15 on the tip. Once
   the card has popped (12 ticks) and no particle, shake or flash is left, the frame stays in both pages and a held tick repaints only
   the card's rows from the score down (`ui_window_rows`, then the score, the medal, the reward and the buttons; every shade is cut to
   those rows): 11-14 ms of work, 30 fps. **Pixel-changing** (GBA only: the PS1 compiles none of it, the Dreamcast and the native
   build keep holds off): while the card is held, the booth's idle motion under the dim, the title pill's two sparkles and the window's
   sliding glint stand still. Everything else is exact: `vhash-seq` of Whack's first 1,800 ticks (shake off) equals the ROM without the
   hold up to the first held tick (1,634 frames), and the core test `modal_hold_fair_results_card` plays Whack to its card with holds on
   and off: the repainted rows equal the full frame on every tick and nothing outside them changes on a held tick. Before / after
   shots of all twelve cards (held left, full right) are in the landing's evidence (`results_shots/`). The pop and, after a medal or a
   new best, the confetti (40-80 ticks) are still full frames: see Still short.
2. **`speed2_fair.txt` has a results window for every game** (after the Sweet round, ~250 ticks after the card pops, plain `fps`), and
   Candy Catch's window moved onto its card (it measured the end of the round before).

Measured on libmgba, `make -C gba test-speed2 SPEED2=fair` (the same script on both ROMs, both built clean; drawn fps, work avg / max
ms, frames over 33 ms):

| window (`speed2_fair.txt`) | the tip `b9e74a5` | after |
|---|---:|---:|
| catch title | 30.0 (0.7 / 2.4, 0) | 30.0 (0.7 / 2.4, 0) |
| catch play sweet | 30.0 (28.0 / 29.7, 0) | 30.0 (23.6 / 25.3, 0) |
| catch results | 15.0 (59.5 / 59.9, 45) | 30.0 (11.4 / 12.7, 0) |
| catch play hellfire | 29.5 (30.7 / 37.5, 5) | 30.0 (26.4 / 32.4, 0) |
| whack title | 30.0 (3.0 / 6.9, 0) | 30.0 (3.0 / 6.7, 0) |
| whack play sweet | 21.1 (39.8 / 61.1, 76) | 30.0 (15.9 / 20.4, 0) |
| whack results | 10.7 (86.8 / 88.0, 48) | 30.0 (12.6 / 14.1, 0) |
| whack play hellfire | 20.3 (43.0 / 70.4, 78) | 29.9 (18.2 / 28.4, 0) |
| dodge title | 30.0 (0.7 / 1.2, 0) | 30.0 (0.7 / 1.2, 0) |
| dodge play sweet | 24.1 (35.7 / 40.3, 50) | 30.0 (20.2 / 24.6, 0) |
| dodge play late | 23.5 (37.2 / 45.7, 57) | 30.0 (21.3 / 25.4, 0) |
| dodge results | 14.1 (67.9 / 68.9, 46) | 30.0 (12.0 / 13.2, 0) |
| dodge play hellfire | 20.5 (43.0 / 48.5, 83) | 30.0 (23.5 / 29.1, 0) |
| gallery title | 30.0 (0.7 / 2.4, 0) | 30.0 (0.7 / 2.1, 0) |
| gallery play sweet | 10.3 (88.3 / 97.1, 73) | 29.5 (30.6 / 40.9, 3) |
| gallery results | 10.0 (100.3 / 101.9, 50) | 30.0 (12.4 / 13.8, 0) |
| gallery play hellfire | 10.4 (88.0 / 98.9, 74) | 30.0 (30.5 / 37.8, 0) |
| derby title | 30.0 (0.7 / 2.1, 0) | 30.0 (0.7 / 2.1, 0) |
| derby race sweet | 21.8 (38.4 / 44.0, 71) | 29.9 (28.8 / 34.3, 1) |
| derby race mid | 21.4 (38.3 / 42.7, 73) | 30.0 (28.7 / 32.2, 0) |
| derby results | 15.0 (65.7 / 65.9, 45) | 30.0 (12.5 / 14.2, 0) |
| derby race hellfire | 22.1 (38.1 / 43.4, 69) | 30.0 (29.1 / 34.2, 0) |
| memory title | 30.0 (0.7 / 2.1, 0) | 30.0 (0.7 / 2.1, 0) |
| memory play sweet | 29.5 (30.5 / 43.1, 4) | 30.0 (18.3 / 28.4, 0) |
| memory play sweet late | 20.0 (44.2 / 47.7, 67) | 20.5 (42.0 / 47.8, 65) |
| memory results | 12.0 (75.4 / 76.4, 50) | 30.0 (12.2 / 13.6, 0) |
| memory play hellfire | 22.0 (38.3 / 41.0, 71) | 29.9 (18.0 / 23.2, 0) |
| memory play hellfire late | 21.5 (39.1 / 43.3, 55) | 30.0 (23.3 / 29.9, 0) |
| wheel intro | 30.0 (27.2 / 28.9, 0) | 30.0 (27.1 / 28.8, 0) |
| wheel spin | 29.9 (27.2 / 60.0, 1) | 29.9 (27.2 / 60.0, 1) |

The Gallery and the Derby are the windows that vary between runs and trees: in a run of the same package on `2bc6130` with the Dodge
results window 250 ticks earlier (every later game starts at another moment of the island's clock and the music) the Gallery's Sweet
window was 30.0 (29.7 / 36.4, 0) and its Hellfire window 29.7 (30.4 / 40.2, 3 frames of 50 ms); the Derby's Sweet window has one 50 ms
frame on `b9e74a5` and none on `2bc6130`. The builder measured 29.2 / 29.9 ms of work in the Gallery on the tree before the music IRQ.
`SPEED2_GATES=1` passes (every `expect-fps 28` holds); the table's own verdict is "hitch" for the Gallery's and the Derby's Sweet
windows and the Wheel's spin, "MISS" for `memory play sweet late`.

**Still short.**

* **Memory after the opening of the round** (review finding, measured with the autoplay bot in 100-tick windows from tick 60, seeds
  1, 2, 3, 5, 8): once cards flip, match and lift, Sweet runs 17-27 fps (the base 16-22; frames of 3-8 vblanks) and Hellfire seed 3
  22-23. Only the opening window (ticks 60-190, every card face down) is at 30. The cost is `back_again()` per face-down card for
  every non-home card and every sparkle. Two windows now follow it in `speed2_fair.txt` (`memory play sweet late`, `... hellfire
  late`, not gated; measured on the landing tree `b9e74a5` + S2-4b: Sweet 20.5 fps, work 42.0 / 47.8 ms, 65 frames over 33 ms (14.3 fps,
  66 / 107 ms in another run); Hellfire 30.0, none over). Memory is NOT at 30 in a whole round.
* **The first second or three of a results card** (the card itself is held at 30 since the landing, above): its pop (12 ticks)
  and, after a medal or a new best, the confetti (40-80 ticks, falling over the whole screen) are still full redraws of the booth:
  1-3 s at Whack 11 fps, the Gallery 12-15, Memory 10-13, the Derby and Candy Catch 13-17, the Dodge 15-28 (45-tick windows of a probe
  from the end of each round, both tiers; the landing's evidence `results_pre.log` / `results_hold.log`). Next: hold the booth under
  the popping window as well, and let the confetti fall inside the card or over the held frame's own rows.
* **Gallery hitches in normal play**: 3-15 frames of 3 vblanks (~50 ms) per 800 ticks in the autoplay bot (0.3-1.7% of the
  frames), and Candy Catch Hellfire 1-16 (base 83-173). "No frame over 33 ms" does not hold for the Gallery even in its 130-tick
  windows on the landing tree: 0-3 frames of 50 ms per window depending on the run (table above); the Derby's Sweet window 0-1. Whack, Derby and Dodge Sweet held
  30.0 in every probed window.
* **Text is never baked** (review finding, fixed): the HUD pill's "SCORE" is drawn live over its stamp (it followed neither
  Language nor Font style when it was in the stamp; `stage_stamps_do_not_depend_on_language_or_font`). Still baked, with no
  visible effect today because the strings have no Spanish entry: the Gallery's weapon names and "L/R swap" in the counter
  band; a Spanish entry for them needs those drawn live first.
* **The shake moves the banners too**: `plat_post_offset` moves the whole displayed frame, so READY / END / pause / the flash
  drawn after the kept frame shake with it as well as the HUD (shake is on by default). Before / after screenshots of the
  shaken Whack and Gallery frames: `tools/` `shot` at ticks 142 / 248 (the offset is a few pixels); with shake off the frames are identical.
* **The Prize Wheel's spin window has one frame of 67 ms** (work 60.6 ms, the same as before this package; 60.0 ms on the landing tree): the first frame of
  the result card, and the wheel's result phase after it is ~60 ms a tick (17 fps: the wheel's disc is drawn live, 40% of it
  `vid_rect_narrow` and the wheel's own loop; no window of `speed2_fair.txt` stands in it). The Wheel is not one of the games
  of this package (S2-3 held its spin at 30): its disc as a kept picture is the next package. `expect-fps 28` holds: 129 of 130
  frames of the window are 2 vblanks.
* **Margin.** The Gallery (29.2 / 29.9 ms work on average, 33.1 / 36.9 at the worst tick; 29.7-30.5 and 36.4-40.9 on the landing
  tree) and the Derby (28.6 / 28.7, worst 33.8 / 33.4; 28.8-30.2, worst 32.2-34.3 on the landing tree) run with ~3-4 ms of headroom
  on average and none at their worst tick: the Derby still shows every frame at 2 vblanks, the Gallery not always (above). Both are at the limit of what stamps and bands can take out: what is left in each is many small calls (the Derby's
  63 crowd heads, the Gallery's cards and bulbs). The next step there is OBJ sprites (G-K1), not more stamps.
### Speed wave 2: S2-4c, the kitchen as layers over kept pictures (2026-11-15)

The speed audit 2's cause C3 in the kitchen (audit 3 rank 12): every kitchen screen (the recipe book, the cooking
steps, the result card, the counter) drew the striped wallpaper, the tiles, the window, the jars and the counter on
every frame (~13 + 5 ms), and Granny Hopscotch, ~45 ellipses, ~10 ms more. All nine windows ran at 15-22 fps.

**How (exact).** The SP7 retained stage (`backdrop.h`), as the exorcism uses it, over a new backdrop family,
`DOOMO_BACKDROP_KITCHEN` (id 4, family 3; S2-4b's stamps are id 3), baked into the ROM by `runner --bake-backdrops`: `KV_COUNTER` (the
wall, the jars and the counter) and, for the book, `KV_BOOK` / `KV_BOOK_NIGHT` (also the window, the counter one row
lower, the book's cover, pages, spine, ruled lines and bookmark heart, and the doily). A screen's draw runs twice
(`cook_scene.c`, "the kept kitchen"): pass 1 declares every layer's box (every pixel it paints, at any tick) and key
(what its picture depends on), pass 2 draws the layers the stage asks for over the picture put back under them. What
the full draw paints after a layer but the picture already holds is put back over the layer: the counter over
Granny's and the customers' lower rows, the book's cover over the window, title, logo and money pill (in the cover's
own row spans); the money pill draws the bookmark's heart again over its last row. Without a kept picture (PS1,
Dreamcast, native, a skipped tick) the draw runs once and paints everything, as before. To keep one change from
redrawing half the screen (a layer on a changed box is redrawn, its whole box put back first):
- **Granny's poses are baked** (`runner --bake-poses`, `build/gen/poses.bin`, `src/cookpose_blob.s`,
  `src/cookpose.c`): `granny_key` is her canonical pose (mood, breath, half the ear sway, blink, mouth, the spoon's
  wave, the tear, size), periodic over 2,520 ticks; `cook_poses()` lists every place, size and mood the kept screens
  draw her in; each pose is `granny_draw` on a screen cleared to index 0, cropped and cut off where the counter
  starts. `plat_cook_pose` (`fishcook_int.h`; weak default: none) draws one as a scale-1 image (~1.3 ms instead of
  ~10) and gives its exact box; a pose that is not baked (or paints index 0) is drawn in full. 164 poses. The file's
  lookup is `cook_pose_find` (`cook_scene.c`), the one the GBA calls; `test_cook_kept` bakes the file the way the GBA
  build does and checks every listed pose read back through it against `granny_draw`.
- **The faces at the counter** are blitted only above the counter (a view of the portrait with fewer rows).
- **Speech bubbles** are two layers, the body and the tail's rows 1-5 (the tail's first row lies under the body's
  edge row: `fc_bubble_boxes` / `fc_bubble_part`).
- **Measured boxes**: the apparatus of each step (over the bots' cooking at both screen sizes), Granny, a dish per art,
  every ingredient icon (items within rw of the centre, the coffee's steam 18 px above, fish with fins and bubbles);
  keys that change only when the picture does (a cupcake, rolls, balls, a salad and a bagel stand still).
- **Translated text**: a key or box taken from a text follows the text shown, `lang_tr(s)`: the bubbles' typewriter
  key counts the translation's characters (Spanish lines are longer than the English), and the step banner's box
  reaches `W * 5 / 8 + 8` right of its centre (the name is centred by its popped width but drawn at full scale from a
  pop scale of 200, so a long name such as "¡REVUELVE!" at 320x240 reaches `W * 312 / 512 + 2`).
- `stage_rows` copies spans from 4 halfwords on by DMA (was 24; the CPU loop takes ~10 cycles a ROM halfword). The
  fair's kept bands and undo lists (S2-4b) use it too: every `speed2_fair` window hashes the same tick for tick (30
  windows, 3,520 frames), Whack-an-Imp's work 15.9 -> 15.3 ms (Sweet) and 18.2 -> 17.5 ms (Hellfire), the other
  windows within 0.3 ms; the Derby's Sweet race has one more three-vblank frame (2 of 130, 34.3 ms at most as before).

**Same pixels.** `core/tests/test_cook_kept.c`: every part inside its box and keyed (Granny for every mood and size,
every dish at eight sizes burnt or not, every ingredient, the window, pans and logo at both screen sizes); the whole
kitchen (the book through every page, the buy popup, a dish cooked by hand, the bot's bake, fry, simmer, scorch and a
second simmer, the counter with the dish list, a serve and the reaction) with the stage on and off, day and night,
240x160 and 320x240, and again in Spanish at both sizes: 5,140 frames each, identical, 5,084 over a kept picture
(240x160); every pose drawn is one the baker lists. Native frame hashes of a 5,896-frame kitchen tour with the stage
off are the tip's at both sizes. On the GBA, `vhash-seq` of every tick against the ROM of the tip it lands on
(`5aa25cd1`, again on `366ee6c1`, `9dc5e39a`, `167c08ba` and `262bf2b7`): the book (idle, a page turn and back, to the counter), the buy popup, the intro, chop, stir, fry, the
result card (early and late), bake and simmer: 13 windows, 630 frames, all identical; in Spanish a dish cooked by hand
(late on every step: a burnt bake, its result card; 900 frames) and the bot's fry and simmer (1,080 frames) are
identical, and of the bot's bake one frame of 500 differs: on the tip's ROM that frame (tick 727, the first step's
banner) is the same picture moved down one pixel, a display offset of the tip on that slow frame (the package's frame
is the one the tip `d5305653` showed). The counter's windows differ only inside the customers' faces (150 frames:
the differing pixels lie in the four faces' band, rows 54-101, above the counter): the portrait cache renders
animation phases in idle time (SP2), and since S3-2 a face that is not ready is drawn by a job over the next ticks;
cheaper frames give both that time on other ticks (as S2-5 found for the Vapula figure).

| window (`speed2_fishcook.txt`, libmgba; before: the tip `fe410024`, with S2-4b, S3-2 and CR-SLIDERX) | before (drawn fps, work avg / max ms) | after |
|---|---:|---:|
| cook: recipe book | 20.0 (49.1 / 50.4) | **30.0** (25.3 / 33.0, every frame 2 vblanks) |
| cook: chop | 21.9 (38.8 / 53.2) | **30.0** (19.3 / 35.7, every frame 2 vblanks) |
| cook: stir | 20.0 (43.1 / 54.3) | 30.0 (24.2 / 42.7, one 50 ms frame: not steady) |
| cook: fry | 19.8 (39.1 / 40.3) | **30.0** (17.3 / 23.1, every frame 2 vblanks) |
| cook: bake | 20.8 (41.3 / 65.8) | 29.9 (20.4 / 39.2, one 50 ms frame: not steady) |
| cook: simmer | 21.8 (39.4 / 78.6) | 29.7 (18.4 / 61.0, one 50 and one 67 ms frame: not steady) |
| cook: result card | 15.0 (54.7 / 55.0) | 20.8 (41.1 / 42.7, 57 frames of 50 ms) |
| cook: counter | 26.3 (34.7 / 38.5) | 29.2 (27.4 / 52.2, 6 frames of three vblanks) |
| cook: serving | 24.3 (35.7 / 43.1) | 29.3 (30.1 / 45.2, 3 frames of three vblanks) |

Logic is 30 ticks/s in all of them. Floors: `expect-fps 28` on the book and the cooking steps (`expect-gap 34` on the
book, chop and fry), 24 / 25 / 19 on the counter, serving and the result card. The goal (a steady 30, no frame over
33 ms) is met on the book, chop and fry only (on `5aa25cd1`, before S2-4b's stage changes, the result card was 21.1;
before S3-2's portrait jobs the counter and serving were 18.3 -> 26.3 and 20.0 -> 27.7). **Still short of 30 (open for a follow-up package):** the **result card** (20.8): the rays turn and the dish steams every tick under the grade stamp, whose ring touches the bubble and
whose star touches the title, Granny cheers every tick; with whole-box redraws nearly every layer is redrawn every
frame. It needs the stage to redraw an unchanged layer only inside the changed box: G2-EX's clipped redraw (landed
2026-11-15, `stage_layer_clip`) can do it once the kitchen's layers are declared clippable; G2-EX alone brought the card
to 22.0 fps (fewer, taller restores) and the counter / serving to 29.5 / 29.8.
The **counter / serving** (29.2 / 29.3, with S3-2's portrait jobs): every face animates (blink, breathing, mouths) and
the order bubbles bob and touch each other, the window and the title, so 3-6 frames in a window still take three
vblanks. **Stir, bake and simmer** keep one or two
50-67 ms frames at a step change (the banner, bubble, apparatus and Granny's mood change at once).

**The approved 15 Hz trades (owner, 2026-11-13) were measured and not taken.** The stage compares each frame with the
record of the Mode 4 page it draws over, the picture of two ticks before, so a layer redrawn every second tick still
differs at every frame and is drawn at every frame: the trade saves nothing over a kept picture. Measured on the
result card (`speed2_fishcook.txt`, libmgba, on `a7565746` + S2-4c): the rays at 15 Hz 21.1 fps (unchanged); even the whole plate (rays,
spotlight and the dish, which is not an approved trade) at 15 Hz 21.1 fps (unchanged, 41.0 ms of work). A 15 Hz
layer would need a stage that copies a redrawn box to the other page (or holds it for four ticks); no pixel-changing
step is in this package.

GBA memory (ledger row 59): no EWRAM, no resident IWRAM (`.bss` 254,828 B, `.iwram` 11,272 B, `.iwram_bss` 4,088 B,
`.data` 816 B before and after on `fe410024`, EWRAM free 6,420 B both; the stage's records and the pass state live
after the kitchen's state in its 12 KB scene scratch). ROM 9,502,056 -> 9,822,216 B (+320,160): three kept pictures
(115,200 B in `backdrops.bin`), Granny's poses (194,536 B), code (+10 KB `.text`); the overlay's room group +4 B
(`stage_rows`; 9,796 -> 9,800 B), main stack 6,288 B unchanged.
PS1: compiled out (`COOK_KEPT` 0); on `5aa25cd1` (PS1-RAM in), `366ee6c1` and `9dc5e39a` `_end` 0x801df9f0 before and after (and on `e587f9c1` and `167c08ba` + S2-4c; on `262bf2b7`, S3-2 in, `_end` 0x801dfb10 before and after, 132,320 B, delta 0 B; on `fe410024` + S2-4c 130,000 B, the tip's) (132,608 B below the
stack top with the boot FMV, delta 0 B), `OVL.BIN` changes (the fishcook group's code), the kitchen's speed tour 2
table is the tip's, row for row. Dreamcast: no kept backdrop, the full draw as before (Flycast, `speed2.sh fishcook`:
all 16 windows 30.0, 0 of 3,334 ticks over 33.3 ms, worst 16.5 ms in the kitchen).

### Speed wave 2: S2-10, saves, loads and town builds with a live screen (built 2026-11-13, landed 2026-11-15, partial)

The speed audit 2's cause C7 for the biggest freezes: a free-play save was one 11.4 s tick, a New story 2.07 s, a new
island 1.99 s. Measured with the harness's profiler (`post 1 1`, `profile`): **95% of a save is not the flash**. The
codec encodes the island twice (the GBA streams: pass 1 counts, pass 2 writes) and for every citizen it rebuilds the
premade or random base record to compare against (`gene_get` 21%, `gene_set` 20%, `write_town` 14%, `res_get_look`
9%, `resident_sanitize` 6%), 5-6 ms a citizen. A load decodes once, a New story builds every record once and then
runs `sim_init`. mGBA's flash is near instant; on a cartridge the 4 KB sector erase and program add tens of
milliseconds a sector. On the tree it landed on (`81542c47`) the same work is longer: a Classic save 13.6 s, the
worst-case save 15.7 s, a load 7.2 s, a build 2.2-2.3 s.

**What changed (pixel-changing).** The work still runs in one tick: the sim must not move while the island is
encoded, and the codec is a straight-line encoder, so resuming it across ticks would mean rewriting it. The screen no
longer sits still. `plat_busy(kind)` and `plat_busy_step(done, total)` (`plat_ext.h`) are called by `save_game`,
`load_game` and `town_new`, then once per citizen in both save passes and the applying decode, every 32 relationships,
once per pass of `rel_normalize`'s sort, once per citizen in `sim_init` and once per flash sector (the sort and
relationship steps pass `PLAT_BUSY_KEEP`: a picture when one is due, no progress of their own). `loadfade.c` (SP5's
fade) does the rest:

* 50 ms into the job (a quick one shows nothing) the VBlank hook starts the hardware fade, as `plat_loading` does:
  **a save dims to half, a load or a build fades to black** (BLDY 8 and 16, two steps a vblank).
* The first `plat_busy_step` after that paints a card into the Mode 4 page on screen: a pink 144 x 30 box with
  **"Saving..." and, under it in red, "Do not switch off!"** (the GBA keeps one copy per slot: see "Power cut"), or
  **"Loading..."**, and a ring of eight dots (`vid_rect`, `vid_text`, the resident IWRAM primitives; WIN0 keeps the
  card out of the fade and the OBJs off it).
* From then on the **VBlank hook turns the ring one dot every second vblank** with eight halfword stores (no call, no
  DMA, no overlay code: it runs inside whatever the main thread is doing, a flash sector or a scene's enter) and counts
  each step as a presented frame in the harness mailbox (`drawn`): 30 pictures a second to the end of the wait.
* The flip that ends the wait lifts the fade as before (two flips for a save, four for a load). The page that had the
  card is drawn into next: `ld_flipped` copies the card's 30 rows back from the page now shown (a DMA a row), so a
  frame held in both pages (U4 / I7: the island hub, the menus, `hold.c`) holds again, and the panel and stage
  trackers start over (as after a tile frame). A frame built over several ticks (`hold_building`, I10) or a tile
  frame on screen gets the fade only. Nothing happens in a run that hashes every frame (`draw_all`).

Why the main thread paints the card and the IRQ only moves it: an IRQ must not run the drawing primitives (the
interrupted thread may be inside them, and the overlay slot must not be loaded from an IRQ: `iwram_ovl.h`), but a
dozen raw halfword stores to the page on screen are safe in mGBA. **Unverified on a console:** `flash_ram.c` keeps
the flash command sequences off the game pak bus, and the hook is THUMB code in ROM that the VBlank IRQ now runs while
`save_flash.c` erases and programs (the IRQ's mixer and, since `bf182683`, the music driver read ROM there too); mGBA
does not model the bus. A cartridge or flash-cart run is still to do.

Why the card's rows are copied back and the hold is not dropped: the first cut told all three trackers that neither
page keeps a picture. For the hold that is a full redraw: on the landed tree the first frame after a load took
72.6 ms instead of 14.6 ms and the load windows' worst gap was 84 / 100.5 ms. Keeping the hold without the copy is
wrong the other way: an autosave on the held hub left the card on every other picture (`test-cardgone` below).

| window (`speed2_busy.txt`, libmgba, on `81542c47` before and after; the same on `d3e63e9d` and, after, on `61728c76`, `167c08ba`, `262bf2b7`, `6e8363ab` and `91479d4c`) | before | after |
|---|---|---|
| title -> New story (the build) | 11.2 drawn fps, one 2,310 ms frame | **29.5 fps**, worst picture gap **67 ms** (one, also on the base) |
| new island -> hub (the build) | 7.5 fps, one 2,210 ms frame | 18.7 fps, worst gap 117 ms (see below) |
| save, a Classic island (10 KB) | 2.9 fps, one 13,629 ms frame | **30.0 fps**, worst gap **50 ms** |
| load, a Classic island | 6.8 fps, one 7,166 ms frame | **30.1 fps**, worst gap **50 ms** |
| save, the worst case (1,000 custom citizens, 58 KB) | 2.5 fps, one 15,688 ms frame | **29.9 fps**, worst gap **50 ms** |
| load, the worst case | 5.8 fps, one 8,539 ms frame | **29.9 fps**, worst gap **67 ms** |

`make -C gba test-speed2 SPEED2=busy SPEED2_GATES=1` passes (`expect-gap 100` on every window but the new island).
"Drawn fps" counts the spinner's steps as pictures: **the sim itself is stopped for the whole job** (logic ticks a
second 2.6-12.5, verdict MISS in `tools/speed2.py`), and a button press or a pause during a save is not seen. The new
island's remaining 117 ms is not the build: after the card the hub's own first 39 frames take 67-117 ms (map parts,
`fp_island_gfx.c`): S3-14 in the speed audit 3, the same frames as before. `speed2_life` and `speed2_story` (gated)
pass too: the save freeze 67 ms worst gap, title -> New story 67 ms, new island 134 ms (the hub's frames again).

**Same bytes.** `core/tests/test_save_golden.c` fixes the length and CRC-32 of the decoded town section of three
hand-built islands (no roster, no generator, cut where the first extension chunk starts, so content and chunk
changes do not move it), taken on `ee686c74` before S2-10; it still matches on the landed tree. The 128 KB flash
image `coresave1.txt` leaves was sha256-identical (`b843ff94...`) between the old ROM and the new one on `ee686c74`;
`make -C gba test-coresave` still compares the town CRC across a save and a load in two runs.

**Same pixels everywhere else.** The `vhash-seq` windows run with busy arming off (`draw_all`), so they say nothing
about the card itself. On the landed tree, old ROM against new: `entry_parity.txt` 31 of 32 windows identical (the
first frame after a new island's build differs: its fade), `speed_tour.txt` 16 of 17 (the exorcism's tools window:
12 pixels of a moving shine sit at another phase, the same in every S2-10 build; the window's other pixels and fps
match). The shots `speed2_busy` takes 40-60 ticks after a save or a load and after the New story build are
pixel-identical to the old ROM's; the hub 30 ticks after a new island's build differs in 994 pixels (its animation and
held frame restart at another phase after the card).

**Power cut.** `make -C gba test-cutsave` (in `make -C gba test`) stops a save of the worst-case island K video
frames in (`gba/harness/cutsave.sh`; the harness keeps the flash file in sync as the ROM programs it, so it is what a
power cut leaves) after a good save of another island, then boots on the file. K = 100 and 300 (the first pass
writes nothing): the old save is intact and loads. K = 400 to 850 (the trailer sector is erased, the sectors are going
in): the slot reads as empty, never torn. K = 1,100: the new save verifies and loads with the right town. The script
fails when the first cut no longer finds the old save or the last one the new save (a longer save moved them once
already: the old last cut, 800, fell inside the 15.7 s save). This is what the streamed save always did (the trailer
is written last): **the GBA keeps one copy per slot, so the old save survives only the first ~40% of a save**; the card
says "Do not switch off!" for that reason. Two copies a slot would fix it (a flash layout change: not done).
`core/tests/test_busy.c` cuts the host platform's streamed save at the first, second, third, a quarter, half,
last-but-one and last write: the previous slot is byte for byte what it was. The PS1 and Dreamcast cards are not cut
by a test (docs/PS1.md, docs/DREAMCAST.md).

**The card is gone after the job.** `make -C gba test-cardgone` (in `make -C gba test`; `gba/harness/cardgone.sh`,
`cardgone.py`): the island hub with the fastest clock and an hourly autosave; run 1 finds the autosave's tick, run 2
takes a shot 60 video frames into the save (the card must be there) and one at every tick after it (it must not:
the card's one-colour border is looked for). It tries eight start offsets until the save lands on a held tick (a tick
that builds the next frame shows the fade only). Without the row copy and without the old reset it fails (the card
on every other picture); with either it passes.

Screenshots (scratchpad evidence `S2-10/land/shots_base` and `shots_fix`, the same script on the old and new ROM):
`c_save_30f.png` (the Save & Load screen frozen / dimmed with the card), `c_save_34f.png` (the ring one dot on),
`c_newstory_build_30f.png` (the title frozen / black with "Loading..."), `c_load_40f.png`, `c_saved_after.png`
(identical after the job).

**RAM** (on `91479d4c`, `6e8363ab`, `167c08ba` and `262bf2b7`, `make -C gba sizes`, ledger row 60): `.bss` 254,828 -> 254,836 B (EWRAM +8 B: the card
state in `loadfade.c`, 12 -> 20 B), `.iwram` 11,272 B and `.iwram_bss` 4,088 B unchanged (the hook and the card are
THUMB code in ROM), main stack 6,288 B; ROM `.text` +1,432 B, `.rodata` +60 B.

**Left.** The work is still one tick: a pause or a button press during a save is not seen. The 95% is the base-record
rebuild per citizen: caching one record per citizen between the two passes (or comparing the stored record to the
premade one without rebuilding it) would halve a save, and a premade citizen's flags could skip the build entirely.
That is a separate package. The new island's 117 ms is S3-14's.
### G2-CO: the concert at 30 (2026-11-15, landed 2026-11-15)

SP6 left the Concert Hall at 13-15 drawn fps (above). Speed audit 3 package S3-9 plus the owner's trades of
2026-11-13 (`OWNER_DECISIONS.md`: the LED wall and the beams at 15 Hz, fewer and wider flame bars, the crowd's back
rows as sprites) and the owner's choir experiment. Built, reviewed, then finished and measured at the landing
(the before is the same tree without the package; the same windows). Tools:
`make -C gba profile-concert` (`concert_profile.txt` with `--worklog`; frames by vblanks: 2 = 33 ms, 3 = 50 ms, 4+ =
67 ms and more), the speed tour, and scratch scripts (a 16-voice choir, every genre, the stages one by one: the
evidence folder `evidence/G2-CO/`).

| window | before: fps / logic / work avg, max ms / frames over 33 ms | after (with G2-CO) |
|---|---|---|
| solo (Nana, Lullabies, star wall) | 21.9 / 30.0 / 37.7, 44.0 / 70 of 95 | **30.1 / 30.1 / 30.2, 33.1 / 0 of 130** |
| choir, 12 voices (Doom Metal, risers) | 14.5 / 28.2 / 48.4, 52.0 / 67 of 67 | **29.9 / 29.9 / 31.0, 36.0 / 0 of 130** |
| choir, 16 voices | 14.1 / 25.7 / 50.8, 55.3 / 71 of 71 | **29.9 / 29.9 / 31.2, 35.5 / 0 of 130** (singers at 85 %) |
| setup screen, idle | 14.3 / 28.6 / 59.9, 62.6 / 45 of 45 | **30.0 / 30.0 / 7.5, 8.7 / 0 of 90** |
| the closed curtain of the intro (solo) | 15.0 / 30.0 / ~52 a frame / every frame 4 vblanks | **30.0: 4-24 ms a tick, every frame 2 vblanks** |
| pressing Start (one frame) | 437 ms (solo), 473 (band), 361 (choir) | 105 ms (solo), 59 (band), 46 (choir) |
| band (Rivet, Doom Metal) | 12.6 / 22.5 / 56.6, 63.1 / 67 of 67 | 20.5 / **30.0** / 39.1, 43.1 / 78 of 82: **not 30** |

(The 16-voice choir's before is the builder's, on an older tree.) In the speed tour (`make -C gba test-speed`) the
concert's show window is 29.9 fps, one frame of three vblanks in 130 (floor raised 12.5 -> 29.5), and a new window gates
the closed curtain (`expect-fps 29`, `expect-gap 34`: 29.5 fps, every frame two vblanks; the base ROM fails it at 13.2
fps).

The PS1 (P-K1: three shows at 30 on PCSX-Redux) and the Dreamcast draw the same stage as before: every trade below is
GBA only, so **the GBA concert looks a little simpler than the PS1's** (chunkier flames, a wall, beams and props that
move at 15 Hz, a still stage behind the setup menu, a still playbill while the curtain is closed, a smaller big
choir). The one change on every port is exact: Start no longer composes the song again (below).

**Exact steps (the same pixels):**
* *The stage's still parts baked* (`concert_gfx.c` `stage_parts`, a new backdrop family `DOOMO_BACKDROP_CONCERT` = 5):
  the stage is drawn as still parts (sky, theme props at their phase, the wall frame and the wall's ground, speakers at
  rest, floor, seats, lip, truss) and live parts (the show, sheen, speaker cones on a kick, disco tiles, lava,
  footlights, lamps, disco ball, beams, the Dreamland's clouds). The build bakes the still parts of 31 keys (Sugar Bowl
  16 phases, Hellfire 12, Graveyard, Disco Inferno, Dreamland without its clouds; +845 KB of ROM) and a frame puts
  them back with one DMA (3.6 ms) instead of drawing them (11.7 ms). Nothing still is drawn after anything live that
  covers it: where the synthwave grid's and the bats' lines leave the wall the speakers are drawn again, and a
  Dreamland cloud whose box reaches the wall frame or a speaker box (38 % of the ticks) makes the live pass draw the
  frame, the wall's ground and the speakers again over it. `test_concert_gfx.c`
  `concert_kept_stage_equals_the_full_stage` (2,304 frames, both resolutions), `concert_dreamland_clouds_over_the_kept_stage`
  (every cloud position, both resolutions) and `concert_stage_keys_cover_every_view`.
* *The backdrop lookup keeps the UI group in* (landing fix, `gba/src/stage.c`): S2-4b moved the baked table's search
  into the room group of the IWRAM overlay; the concert keeps the UI group in for its checkers, scale-2 images and
  beams, so every `plat_stage_begin` sent the rest of the frame down the slow paths (on S2-4b's tree the solo fell to
  20.1 fps, 39.6 ms). A backdrop asked while the UI group is in is now searched from the cartridge (~11 steps);
  stamps still load the room group.
* *A catch-up tick skips the stage* (it shows nothing): the band's logic 22.5 -> 30.1 ticks/s.
* *`look_run_hash` skips the resolve for an id with no deep run* (`look_pool.c`, cross-stream; its value is the
  same, `look_run_hash_is_the_hash_of_the_resolved_run`): a chibi lookup 2,450 -> ~1,250 cycles. Not built on the PS1.
* *Start keeps the song the setup made* (every port): `start_show()` composed the song again although the setup had
  made it for this lead, genre and take (180-230 ms of the Start frame). A song made for someone else (the Hit
  Parade's titles) is made again.
* *Behind a closed curtain nothing else is drawn* (GBA): the curtain covers every pixel.
* *The playbill's spotlight* worked out the square roots of two rings it never drew (~3 ms a frame while it shows).

**Pixel-changing steps (SPEED DEFAULTS and the owner's trades; before / after shots in `evidence/G2-CO/` and, for the
landing's, `evidence/G2-CO/land/`):**
* *The setup screen held* (S2-1's modal hold): while the setup's values stand still and the star's portrait has a real
  picture, only the menu window repaints; the dimmed stage, the star's blink and the line-up's bob stand still. A
  changed value draws one full frame and is held again. The menu's rows start one pixel further in on the GBA (and the
  native host, its test double; not on the PS1 or the Dreamcast): the bobbing cursor reached one pixel past the
  window's edge. `modal_hold_concert_setup`. Shots: `step4/concert_setup.png`.
* *Fewer and wider flame bars* (`CLITE_FLAMES`): 6 flames of 4-row bars instead of 9 of 2-row bars (13 -> ~5.6 ms).
  `concert_lite_flames_draw_fewer_bars`. Shots: `step3/before_after_flames_concert_choir.png`, `..._band.png`.
* *The LED wall, the truss lamps, the beams, the theme props and the Dreamland's clouds at 15 Hz* (`CLITE_HALF`,
  `plat_keep_rows` in `plat_ext.h`, GBA `src/keep.c`): the stage's rows down to the wall frame's foot (68 at 240x160)
  are kept in the OBJ VRAM (16,320 B; a bitmap scene uses no sprites) and drawn anew every other tick, half of the
  next picture a tick; each picture is put into two frames in a row by 16-row DMAs (~1 ms). Below those rows the stage
  is drawn every tick, at the kept picture's time for the props' phase (so the Sugar Bowl's stripes and the Hellfire
  braziers step at 15 Hz on the whole stage), the clouds and the beams (`StageView.beam_dt`, `plat_beam_rows`). The
  grid's and the bats' lines are kept too (landing: they were drawn whole every tick, a 12-voice Synthwave choir
  25.7 fps): the speakers below are drawn whole over them and the beams from the speakers' top row. Only the notes
  show is drawn whole on every tick (a note at the wall's foot reaches the first row below the buffer). The buffer's
  owner is `OBJV_KEEP` (`postfx.c`): another owner means the buffer is lost and the next frame is drawn whole.
  `concert_half_rate_wall_and_beams` (every genre on five stages; the native platform emulates the buffer and counts
  any pixel drawn below it); the engine-test ROM's `blit2test` checks the cut beams. Shots:
  `consec_final/choir_10_frames.png`, `land/before_after_choir_synth.png`, `land/before_after_choir16_goth.png`.
* *A big choir's singers at 85 %* (`StageView.choir_pct`, the choir experiment below): up to 12 voices at the full
  size, bigger choirs at 85 % (14x20), a nearest-neighbour copy per choir slot in the scene scratch.
  `concert_choir_singers_drawn_smaller`. Shots: `choir_exp3/concert_choir16_scales_100_85_75_66_50.png`.
* *The closed curtain held* (landing; S2-1's modal hold with its own key): from the Start frame until the curtain
  opens the curtain and the playbill stay on both pages and only the hint row under the bill repaints (it blinks;
  `concert_draw_curtain_rows`). The bill does not bob and its four corner sparkles stand still meanwhile. The time the
  held frames leave draws the show's pictures ahead (`intro_prefetch`, from the third tick): the lead's figure as a
  patient sliced job (`portrait_hold(2)`, pumped to ~18 ms of the frame), then one chibi a tick (the band, the choir,
  the crowd), asking again every tick for the ones drawn before so the cache keeps them. The curtain's opening drew
  them all in one 290-350 ms frame before. Shots: `land/before_after_curtain_t20.png` .. `_t35.png` (39-47 px differ:
  the sparkles and the bob).
* Not needed: the crowd's back rows as sprites (the choir and the solo hold 30 without them; for the band they are one
  of the missing pieces, below). **The solo needs no trade on Sugar Bowl:** with the exact steps alone (flames off,
  15 Hz off: the review's build) Nana's solo is 30.0 fps, 30.5 ms, every frame two vblanks. The 15 Hz trade stays on
  for every show because the same solo on the Dreamland, on the notes show or with the band's or choir's crowd needs
  it (below).

**The choir experiment** (the owner, 2026-11-13: "scale the singers in the choir smaller and see if that does
something"). The singers' size is a parameter (100 % = 16x24 at 240x160). The choir window of `concert_profile.txt`
(12 voices) and a 16-voice one, Doom Metal on risers, at each size, with no trade (the exact steps only), with the
flame trade, and with the flame and the 15 Hz trades (drawn fps / work avg ms / frames over 33 ms in 130 ticks; the
16-voice exact column measured at the landing, the rest by the builder before it):

| singers | 12 voices, exact | 12, flames | 12, flames + 15 Hz | 16 voices, exact | 16, flames | 16, flames + 15 Hz | looks |
|---|---|---|---|---|---|---|---|
| 100 % (16x24) | 20.3 / 40.9 / 86 | 27.6 / 33.5 / 21 | **30.0 / 30.5 / 0** | 20.0 / 42.4 / 87 | 24.8 / 35.2 / 45 | 29.7 / 32.2 / 3 | as before |
| 85 % (14x20) | 20.4 / 40.1 / 83 | 28.7 / 32.8 / 11 | 30.0 / 29.7 / 0 | 20.1 / 41.3 / 86 | 26.5 / 34.1 / 30 | **29.9 / 31.2 / 0** | faces, hair and colours all clear |
| 75 % (12x18) | 20.7 / 39.5 / 81 | 29.8 / 32.3 / 2 | 30.0 / 29.2 / 0 | 20.3 / 40.7 / 86 | 28.0 / 33.5 / 17 | 29.9 / 30.5 / 0 | clear, small |
| 66 % (11x16) | 20.7 / 38.9 / 81 | 29.9 / 31.7 / 0 | 30.0 / 28.7 / 0 | 20.3 / 40.0 / 84 | 28.5 / 32.8 / 12 | 30.0 / 29.8 / 0 | eyes and hair still read, details go |
| 50 % (8x12) | 21.7 / 38.4 / 74 | 29.9 / 31.2 / 0 | 30.0 / 28.1 / 0 | 20.5 / 39.3 / 82 | 29.8 / 32.1 / 3 | 30.0 / 29.0 / 0 | tiny: colours and hair only |

**What the scaling did on its own:** a little. With no other trade the 12-voice choir went from 40.9 ms at the full
size to 38.4 ms at half size (-2.5 ms, 20.3 -> 21.7 fps) and the 16-voice one from 42.4 to 39.3 ms (-3.1 ms, 20.0 ->
20.5 fps): the singers' blits are a small part of the frame (the flame wall was 13 ms, the crowd 9.5, the beams 3.3,
the bake's copy 3.6). With both trades the 12-voice choir holds 30 at the full size and the 16-voice one from 85 %
down. Kept: the full size up to 12 voices, 85 % above (`CONCERT_CHOIR_FULL_N`, `CONCERT_CHOIR_PCT`).

**Other genres and stages** (an experiment ROM with every stage unlocked, at the landing; drawn fps / work avg ms /
frames over 33 ms in 130 ticks; the review's numbers on the package before the landing in brackets):

| window | after |
|---|---|
| 12-voice choir, Synthwave (grid) | 30.1 / 32.0 / 0 (25.7, 37 frames over) |
| 12-voice choir, Goth Rock (bats) | 30.0 / 31.9 / 1 (29.7, 4 over) |
| 16-voice choir, Goth Rock | 30.0 / 32.6 / 0 (27.2, 24 over) |
| 12-voice choir, Hymns (glass) | 30.0 / 28.9 / 0 |
| solo, Sugar Bowl / Graveyard (Lullabies, picked in the Stage row) | 30.0 / 29.4 / 0, 30.0 / 29.3 / 0 |
| solo, Dreamland (Lullabies) | **24.9-27.5** / 33.0-34.4 / 22-42 (20.2, every frame 3 vblanks) |
| 12-voice / 16-voice choir, Dreamland | **26.4 / 33.1 / 30**, **26.1 / 34.1 / 33** (20.0 / 20.1) |
| solo, Lo-fi (notes) on the Dreamland | **25.4 / 34.3 / 40** |

**Still short (measured):**
* *The band*: 20.5 drawn fps, logic 30.0, 39.1 ms of work a drawn tick. Where it goes (temporary `gba_cycles()` marks):
  the stage 11.2 ms, the four band members 6.4 (their instruments ~4), the lead 9.0 (her figure's talk phases re-rendered
  by portrait jobs 3.4-4.8: the 48-block cache holds 19 chibis and two of her 10-block phases; her shadowed blit 5.3),
  the crowd 9.5, karaoke and HUD 4.5. What 30 would take: the lead as hardware sprites (`plat_figure_obj`, a planner
  for the mic stand, pyro, confetti and the HUD title over her: -5 ms) or her phases kept outside the shared cache; the
  crowd's front and back rows as sprites with the karaoke pill kept in front by WIN0 (-6 to -9 ms; the approved trade,
  not built); the instruments as kept pictures (-3 ms).
* *The Dreamland*: ~5 ms more than the other stages with the same show (34.4 against 29.3 ms), so its solo and choirs
  are 25-27.5 fps (were 20). Its clouds and the redraws under them cost about 1-2 ms of that; the rest was not found
  in this package (next: the profile of that window; the clouds as baked stamps).
* *The notes show* draws its wall every tick (a solo on Sugar Bowl holds 30; on the Dreamland 25.4).
* *The opening*: pressing Start is one frame of 105 ms (solo), 59 (band), 46 (choir): the playbill's big name drawn
  for the first time (~61 ms on the solo's), the cast and the crowd picked (16 ms) and the full curtain (18 ms). The
  curtain's opening (32 ticks, ~1 s) runs at 20-25 fps: the stage, the performers and the crowd as in the show plus
  the curtain's narrow stripes (~13 ms closed) and the bill (frames of 33-61 ms; the solo's first one 80 ms).
* A changed setup value shows one frame of 5 vblanks (83 ms), and a new genre or take composes the song in that tick
  (183-233 ms, as before): `concert_song_make` spread over ticks is next.

**Memory (ledger row G2-CO):** EWRAM and IWRAM unchanged (`keep.c`'s 2 B sit in padding), the overlay's UI group +120 B
(`plat_beam_rows`: the beam loop draws a band cut by the kept rows' edge; 132 B left in the slot). The choir's smaller singers (16 x 392 B), the half-rate state (12 B), the setup's signature (4 B)
and the intro's prefetch slot (1 B) live in the concert's 12 KB scene scratch (`ConcertState` 1,016 -> 7,324 B on the
GBA). The kept rows use the OBJ VRAM (no RAM). ROM `.text` +5,960 B, `.rodata` +845,296 B (the 31 baked stages). PS1: docs/PS1.md "The concert
(SP6, P-K1)". Dreamcast (Flycast, the windows of `concert_profile.txt` through `tools/speed2.py dc`): 1,174 ticks, none
over 33.3 ms of work (worst 30.0 ms, mean 9.8 ms), 0 failures.

### S4-C: the band and the Dreamland stage, partial (2026-11-15)

SPEED-3 round 3, owner decision EVERYTHING AT 30. **Not at 30 yet: one exact step is in, the band is 20.8 fps.**
Measured on the G2-CO tip (`e101a85`) and the tip + S4-C, both built clean, mGBA; every stage is unlocked for the
measuring only (a temporary patch of `concert_stage_unlocked`, not committed); scripts: one per mode and stage
(setup keys: Stage row LEFT/RIGHT), the same ticks in both runs. drawn fps / work avg ms / max ms:

| window | before | after S4-C |
|---|---|---|
| solo, Sugar Bowl | 30.1 / 29.7 / 37.9 | 30.0 / 28.6 / 36.2 |
| solo, Dreamland | 22.9 / 35.9 / 46.3 | 26.8 / 33.4 / 43.4 |
| solo, Disco Inferno | 27.6 / 33.6 / 44.0 | 29.1 / 31.9 / 45.7 |
| choir 12, Dreamland | 26.3 / 34.2 / 38.3 | 27.6 / 33.5 / 37.6 |
| choir 12, Disco Inferno | 26.3 / 34.2 / 38.9 | 27.7 / 33.5 / 38.9 |
| band, Sugar Bowl (the profile's band) | 20.2 / 39.3 / 43.4 | **20.8 / 38.2 / 41.9** |
| band, Dreamland / Disco / Graveyard / Hellfire | 19.9 / 20.0 / 19.2 / 19.8 | 19.3 / 20.0 / 18.9 / 19.5 |

(Graveyard, Hellfire and Sugar Bowl solos and choirs were already 30 and stay 30. Run to run the portrait cache's
timing moves a window by 1-2 ms, so the Dreamland / Disco / band rows beyond the first are read as "no change".)

**Exact step built:** `vid_blit`'s silhouette loops (`video_loops.s`, `SIL_TAIL`) read a halfword a pair and test
the pair's pixels in place (22 -> about 13 cycles a pair). Every shadow (`IMG_SHADOW`, the lead's figure: 4.8 ms of
her blits was ~3.2 ms of shadow) and every silhouette (the crowd's back rows) takes it: -1.1 to -1.4 ms on the solo
and the band. Proof: the engine test's blit cases (`et_blittest.c`, 6,000 random cases against the old C loop) now
spend a third of them on silhouettes at scale 1; ET passes. (The DET ROM's `vhash-seq` cannot prove it here: the
two ROMs of different speed show different ticks at the same script step, so only same-speed builds compare.)
IWRAM resident +104 B (`.iwram` 11,288 -> 11,392 B; stack margin 6,272 -> 6,168 B, 24 B over the 6 KB rule).

**Where the band's 38 ms goes** (Sugar Bowl; marks with `gba_work_now()`, drawn tick): stage 10-12.5, band members
6.4 (drums 2.2, keys 1.2, guitar 1.5, bass 1.5), the lead 5-6 (her portrait lookup 1.3, the shadowed blit 3.4,
ellipse 0.25), crowd 9 (back silhouettes 3.6, front chibis 3.4, glow sticks 0.4, the rest 1.8), karaoke + HUD 2.
`bodyspr_image` lookups 19 a frame: 1.4 ms. Blits are 13 ms of the frame.

**CONCERT-30 step 1 (2026-11-15, exact): the lead's figure and her shadow as one image** (`CLITE_LEAD`,
`lead_baked` in `concert_gfx.c`). The figure's black shadow (a silhouette one pixel down-right) and the figure are
baked into one 49 x 81 picture, made again only when her image uid changes, kept in the choir's mini buffers
(`LeadBake`, a solo and a band never use them). One blit instead of two; the same pixels (test
`concert_lead_baked_with_shadow_equals_the_two_blits`; the GBA's shadow is a black silhouette, so under `CLITE_LEAD`
the fallback spells that out). GBA only (the PS1 compiles none of it, the Dreamcast holds 30 without it). No new
resident RAM (the scratch's mini buffers; EWRAM unchanged, IWRAM and ROM `.text` +0 / small). mGBA, drawn fps / work avg / max:
solo 30.0 / 29.1 / 32.3 -> 30.0 / **27.0 / 30.2**, band 20.8 / 38.1 / 41.8 -> **23.2 / 36.0 / 39.5**, choir and
setup unchanged. An experiment, not kept: holding her figure to one still pose saves only 1.3 ms, so her phase
re-render is a small part of the band. **The band is still not at 30**: ~3-6 ms to go (max 39.5 ms); see
`docs/design/held/patches/wip/STUDIO/CONCERT-30-findings.md`.

**Found, not fixed (next):**
* *The lead's figure is re-rendered every tick.* The cache (48 blocks) holds 22 chibis, two stale setup portraits
  (14 blocks) and one 10-block figure; her talk (4 ticks), wag (8) and breath (32) phases make 8 pictures, so every
  tick one new figure job starts (`cache_alloc` 10 blocks each tick, seen with a temporary log). That is the 1.3 ms
  in `figure_image_res`, the `face` / `cache_alloc` / `bodyspr_image` rows (~12 %) of the band's profile and the
  1-2 ms spread between runs. Drop the setup's portraits at Start, or keep her two talk pictures outside the pool.
* The lead's shadow could be baked into a (w+1)x(h+1) copy per phase (3.9 KB; the concert scratch has 4.9 KB left):
  about -2 ms more, exact.
* The band needs about 7 ms more: the lead as OBJ is blocked because the 15 Hz buffer takes 16,320 of the 16,384 B
  of OBJ VRAM; instruments as kept pictures (-3 ms); the Dreamland and Disco stages cost ~3-5 ms more than Sugar
  Bowl (clouds and the tile floor), not profiled yet.
* No approved trade was used (none fits without OBJ VRAM).

### Speed wave 2: S2-4d, the dreams (2026-11-15)

The speed audits' dreams (audit 2 rank 4, cause C3 plus the dim; audit 3 S3-6): every vignette, the nightmare and
the wake-up choice ran at 10.6-13 fps with logic at 17.6-25 ticks a second. A dream frame drew everything every tick:
a sky of 150 eight-pixel band rects with a `ui_wave` each (two divisions), a checkerboard floor of ~114 rects, the
vignette, a rim of 80 circles (two passes), the caption's cloud of 32 circles, the journal badge, and over the
nightmare's choice and every wipe a full-screen shade (14 ms). A frame of an early vignette: sky 22 ms, rim 18,
caption 10.5, vignette 9-34, badge 3.

**Exact steps** (the pixels are the same on every platform; `core/tests/test_dream_speed.c`):

* `dream_draw` draws nothing on a catch-up tick (its maths cost ~5 ms a skipped tick) and asks for the UI group
  (`plat_ui_loops`).
* The sky: its borders' 150 waves are 20 a frame (the phases are `t + 8m`); the rows a vignette covers are not
  drawn (`dream_sky_rows`: under the checkerboard floor, all of it under the endless doors' wall).
* Circles and ellipses go through `plat_hshapes` (`dream_circles`, `dream_ellipses`, `dream_circles_rows`): one ARM
  loop of row fills instead of a THUMB call per band (`hshapes_fill` fills a row's span inline now, no `vid_rect`
  call: `dots.c`). The rim's bumps are made once for both passes, and its top and bottom bumps skip the rows their
  band's rect has just filled with the same colour; the caption's cloud, the sky's puffs, the bubble and every circle
  and ellipse of the vignettes take the same path. A small ellipse's half-widths come from `ui_ellipse_dx`
  (`ui_raster.c`, the table `ellipse_draw` itself uses now).
* The floor: `plat_tile_rows` (new, `plat_ext.h`) makes a row of tiles once on the stack and DMAs it to each of its
  rows (ROM code: the UI group has no room left, see below).
* Outlined text: the outline pass runs as ARM code of the UI group for a line that is on the screen whole
  (`vid_text_dil_ui`, 344 B, `plat_text_outline`): the badge, the vignette name and the Zzz, and the welding title.
* The thought bubble: once its disc covers the screen, the bedroom, the little bubbles and the ring are not drawn.
* (Landing, after the review) The mirror's reflection, a flipped scale-1 portrait, took 8 ms a frame in
  `vid_blit_c`'s `Os` loop: The Mirror ran at 24 fps. `plat_image` now sends a flip at scale 1 to the UI group's
  `vid_blitn` (it gains a scale-1 line, +72 B), as it does every other scale: 31-32 ms frames, 30 fps.
* (Landing) The caption's cloud box (`dream_caption_cloud`): each rounded rect comes right after its bumps in the same
  colour, so a bump at least 7 pixels clear of the rect's corners draws only its rows above the rect (two thirds of
  the box's bump rows; ~1 ms of every frame).
* (Landing, room in the UI group) With S2-4b's `ldm` / `stm` checker (+384 B, inlined twice) the dreams' UI-group code
  no longer fit the slot (the link stopped at the 6 KB main stack). The concert's `vid_beam_ui` now calls
  `vid_checker_ui` once per 3-row band instead of holding a second inlined copy of the checker: 812 -> 204 B. Same
  pixels (`blit2test`'s beam check; the concert's four `vhash-seq` windows identical to the tip's), its work per frame
  within 0.2 ms.
* (Landing, cross-stream, S2-10) `test-cardgone` failed on this tree: after the hub's autosave the busy card stayed
  12 ticks. It fails on the tip too, at a hold phase the test did not reach (K = 10, 13 ticks); the dreams' code moved
  the hub's ticks by one. Cause: `hold_settle` (`plat_hold_frame(2)`, `hold.c`) copied the shown page, card and all,
  into the other page. It now waits a frame while a card painted since the last flip is on the shown page
  (`loadfade.c` `ld_card_on`); every K from 0 to 11 passes (+48 B of ROM).

**Pixel-changing, GBA only** (owner's speed defaults and the trades of 2026-11-13; before / after screenshots in the
package's evidence, `pixel_changes/`):

* **A simpler sky** (the owner's second trade for the dreams): straight bands at their resting rows, one full-width
  rect a band and one checker a seam. With S2-9's weld slices the UI group had 612 B left, so the wave's per-column
  ARM pass (424 B) no longer fit, and from ROM it was 3 ms slower than in ARM: the nightmare's frames missed again.
  The PS1, the Dreamcast and the native build keep the wave.
* **The wake-up choice is held** (S2-1's `ui_modal_hold`): after one full frame the platform keeps the dimmed rows
  under the buttons (`plat_hold_band`, the rows from the buttons down, 16 KB of the arena) and a held tick puts them
  back and draws the buttons (their bob and cursor) and the line under them, so a cursor move is a held tick too. The
  dream under the dim and the title's shake stand still.
* **The wipe between vignettes** darkens with the hardware fade (BLDY, `plat_post_blend`) instead of a 14 ms shade;
  each shade level maps to the fade step that gives the same mean brightness (the colormap darkens faster than a
  straight line; measured on the wipe's frames, within 0.03). The fade keeps more detail than the colormap, and the
  wipe's sparkles darken with the picture. So do the vignette's name, the journal badge and any sprite on screen
  (a toast): the old shade came before them, the fade darkens the whole picture (the review measured the name strip
  falling to 0.017 mean brightness at the wipe's darkest tick, where the old frames kept it at 0.13-0.26).
* **The vignettes' faces and chibis**: the dreamer's portrait holds one still pose (`portrait_hold(1)`: no blink,
  breathing or sparkle phases, which were drawn in slices inside the frames and forced 40-60 ms frames), a new
  expression comes in slices while the old one stays, and a chibi the cache lacks is drawn in slices
  (`bodyspr_lazy(1)`). The next faces and chibis are asked for ahead (`portrait_prefetch`, `dream_warm`, during the
  vignette before, the wipe and the bubble), so they are normally ready when shown.

**Not taken: the sky and floor at 15 Hz, kept between their steps** (the owner's first trade). With two Mode 4 pages
each page is drawn every other tick, so at 15 Hz every page sees a new sky step each time it is drawn and must be
painted whole anyway; keeping a step would need a third 38,400 B picture, and there is no such RAM. It would save
only the wave maths (~0.2 ms a frame).

**Same pixels.** `test_dream_speed.c`: the sky against the old sky (kept verbatim) at both resolutions, every creep and
tier, the platform's paths on and off (the native platform draws `plat_hshapes` / `plat_tile_rows` as `plat_ext.h`
says while `nat_fast2d` is set); the sky's skipped rows against every vignette; the rim against the old rim (verbatim);
`dream_circles` / `dream_ellipses` against `ui_fill_circle` / `ui_fill_ellipse` (1,500 random sets, off every side,
radii to 300; and on a 320-wide screen, circles wider than 256, which the one-call path leaves to `ui_fill_circle`);
every vignette with the paths on and off; the bubble against the old one (and the bedroom left out only while the disc
covers it); the caption's cloud box against the old box (verbatim, every width, on and off the screen); the held choice
(holds happen, nothing outside its band changes, the buttons are the full frame's, a cursor moved away and back leaves
the band as it was). Engine test `blit2test`: `plat_hshapes`' span fill, `plat_tile_rows` and the outline pass against
their reference fills, and `vid_blitn` at scales 1 to 4 (flips, silhouettes, every clip). GBA frames: with portrait slices made eager in
both builds (a proof build) and the GBA-only pixel changes off, 1,498 of the 1,500 frames of both dreams (every tick,
`vhash-seq`) were identical to the base; two differ in the portrait's sparkle phase only. That proof ran on
`d530565` + S2-4d, before the rebase onto S2-9; the ROM floor rows and the compact outline pass came after it, and `blit2test`
and the host tests above check them.

`speed2_dream.txt` has a window over every vignette of three dreams since the landing (the review found the old
windows one vignette off: they never saw The Mirror): Nana Puddin's dream (-2: the bedroom, the bubble, Endless Doors cute
then its twist, Wobbly Teeth, The Mirror), Vex's forced nightmare (-3666: Falling Up, Endless Doors, Snack Rain, the
choice's first frame, the choice) and Stitchwick's dream (-3: Endless Doors, The Giant Plush, Cloud Concert). A window that holds 30 closes with
`expect-fps 29.5` and `expect-gap 34`; the two open ones have floors at their measured level (`expect-fps 20`,
`expect-gap 120`), so they cannot get worse unseen.

| window (`speed2_dream.txt`, libmgba) | before: logic / drawn fps, work avg / max, frames over 33 ms | after |
|---|---|---|
| dream: bedroom | 30.0 / 30.0, 24.7 / 31.2 ms, 0 | 30.0 / **30.0**, 18.7 / 25.1 ms, 0 |
| dream: thought bubble | 29.6 / 27.4, 23.1 / 48.0 ms, 3 | 30.0 / **30.0**, 16.8 / 30.5 ms, 0 |
| dream: vignette 1 cute (Endless Doors) | 22.9 / 12.5, 61.5 / 63.0 ms, 46 | 30.0 / **30.0**, 22.2 / 23.8 ms, 0 |
| dream: vignette 1 twist | 22.8 / 12.5, 63.4 / 65.3 ms, 47 | 30.2 / **30.2**, 23.3 / 24.8 ms, 0 |
| dream: vignette 2 (Wobbly Teeth) | 23.3 / 12.6, 63.6 / 67.4 ms, 91 | 30.0 / **30.0**, 27.2 / 30.3 ms, 0 |
| dream: vignette 3 (the mirror) | 20.0 / 11.4, 74.0 / 95.5 ms, 80 | 30.0 / **30.0**, 30.9 / 32.0 ms, 0 |
| dream: nightmare vignette 1 | 22.1 / 12.2, 66.7 / 88.0 ms, 95 | 30.1 / **30.1**, 25.7 / 34.1 ms, 0 |
| dream: nightmare vignette 2 | 23.2 / 12.6, 62.3 / 65.0 ms, 93 | 30.0 / **30.0**, 22.7 / 24.4 ms, 0 |
| dream: nightmare vignette 3 (cute, then red) | 20.3 / 11.4, 69.6 / 80.8 ms, 97 | 30.0 / **30.0**, 27.9 / 30.7 ms, 0 |
| dream: wake-up choice entry (open) | 14.5 / 10.9, 102.0 / 146.8 ms, 6 (worst frame 151 ms) | 36.9 / 23.1, 32.8 / 110.5 ms, 1 (**one 117 ms frame**) |
| dream: wake-up choice | 17.6 / 10.6, 82.1 / 87.0 ms, 36 | 30.0 / **30.0**, 6.2 / 6.6 ms, 0 |
| dream: plush dream vignette 1 (Endless Doors) | 22.8 / 12.3, 62.9 / 65.6 ms, 93 | 30.0 / **30.0**, 23.4 / 29.9 ms, 0 |
| dream: the giant plush (open) | 15.6 / 8.7, 102.6 / 122.7 ms, 106 (worst 201 ms) | 29.9 / **23.6**, 36.2 / 113.6 ms, 74 (worst 117 ms) |
| dream: plush dream vignette 3 (Cloud Concert) | 23.2 / 12.6, 63.9 / 67.7 ms, 93 | 30.0 / **30.0**, 25.8 / 30.0 ms, 0 |

Before: the tip `e597703e`; after: that tree + S2-4d (within 0.3 ms on `5aa25cd1`, `366ee6c1`, `249ae551`, `167c08ba` and,
after, on the landing tip `8fe2134f`). Every frame of
the twelve windows that hold 30 is two vblanks. Thirty more vignettes of twelve other dreams (scratch scripts, 30-tick
windows, not in the tree; demo residents -8 to -19) hold 30 too, but for the two below. The margins are thin in The
Mirror (31-32 ms) and Wobbly Teeth (31-32 ms).

**Left (open; measured on the landed tree).**

* **The Giant Plush** (vignette 1) runs at 19-25 drawn fps (logic 30): 35-39 ms frames, and its first frame is 115-139
  ms (the figure drawn whole; nothing stands in for it). The giant figure is drawn twice at scale 2 (its drop shadow
  and itself, ~11 ms) over a frame whose sky, rim, caption and badge cost 26 ms. Tried and dropped: drawing only the
  shadow pixels the figure leaves showing, from ROM (its run scan cost more than the blit it saved: ROM code runs
  with the cartridge's default wait states; the UI group, where it would be fast, had 20 B left at the time and has
  252 B now). What would close it: a shadow-and-figure pass in the UI group (the 252 B may be enough), the caption box
  kept as a retained panel (section 4b; ~2 ms), or the figure's rows under the caption box left out (~2 ms).
* **Tea Under the Sea** (vignette 11): 28.5-29 drawn fps, 33.6-33.8 ms frames: its sea is a 50 % checker over the
  whole screen (~4.6 ms) on top of the full sky.
* **An unlock toast** sliding in over a vignette adds ~5 ms (its drop shadow and the panel paths): The Mirror's last
  ticks under the "2 new unlocks" toast are 37 ms frames; the nightmare under three unlocks, 34-36 ms. The Mirror's
  window ends before the toast on this run.
* **The choice's first frame** is one frame of 117 ms on screen (7 vblanks; 109-111 ms of work; before: 147-167 ms):
  the vignette under it, the full-screen dim (15 ms), the band copy, and the first draw of the big title and the
  buttons into the text cache (~35 ms of text). The wake-up bedroom after the choice has one 47.5 ms frame.
* `dream_warm`'s table of the chibis each vignette shows repeats the facings of `dream_draw_vignette`'s `chibi_at`
  calls by hand (checked by hand; no test yet): if they drift apart, a chibi comes a few ticks late on the GBA.
* A chibi that was not asked for in time shows a few ticks late.
* A note for the speed stream, not done here: the GBA never sets `WAITCNT`, so all ROM code runs with the cartridge's
  power-on wait states (4/2, no prefetch). Most carts take 3/1 with prefetch, which speeds up every THUMB function in
  ROM; it would need its own check on hardware.

**Memory.** EWRAM and resident IWRAM unchanged (the dream's state gains the held choice's row in a padding byte:
`D` 184 B before and after; 6,412 B of EWRAM free on the landing tip; the main stack 6,288 B). The IWRAM overlay's UI group 10,124 ->
10,100 B of the 3D group's 10,352 B slot (252 B left): the dreams add 584 B (`hshapes_fill` +172 B, the outline pass
344 B, `vid_blitn`'s scale-1 line +72 B) and the beam's call to the checker gives back 608 B. ROM +6,348 B. PS1: the hooks are not built there (weak), the exact steps are; the EXE 32 B
smaller (ledger row S2-4d).


## 4b. Retained panels (G7, `src/panel.c`)

The core draws its HUD pills, dialogue box, toasts and island HUD as
*panels* (`platform.h` `plat_panel_begin` / `plat_panel_end`): a panel id,
the rect it draws in and a key of everything its pixels depend on (text,
style, animation phases, the language and its glyph page: `ui.h`
`ui_panel_key`). When the GBA still has a panel from the last frame drawn
with the same id, rect and key, `plat_panel_begin` returns 0: the core
draws only the panel's drop shadows, and `plat_panel_end` puts the panel
back.

**Where a kept panel comes from.** Mode 4 draws into the back page while
the front page shows the last frame, so a panel drawn (or put back) last
frame is still in the front page, pixel for pixel. Putting it back is a
copy of its body from the front page to the back page: `pn_span`
(`video_loops.s`, ARM in IWRAM) per row, odd edge pixels as halfword
read-modify-writes and the rest as one 16-bit DMA. The body is what the
first frame drew with `plat_rect` / straight `plat_line` inside the panel,
kept as a list of rects (a rect inside one already listed is skipped; an
80-rect pool shared by all panels). Text, images and checkers lie on that
body (the `platform.h` rule), and shading is not body: the core shades the
new picture again before the copy. A panel's *hole* (`plat_panel_hole`) is
left out of the copy: the news ticker's scrolling line, and the dialogue
box's text area, which `PANEL_DIALOG_TEXT` repaints (the box's rows under
the text through `ui_window_rows`, the text, the heart), so the
typewriter redraws only that.

**When it is valid.** Only on the frame right after the one that showed
it, from the page that frame was shown from (`pn_flipped` in
`video_flip`), and only if nothing drawn after it on that frame touched
its rect outside its hole. While a panel is drawn, put back or shown,
`gba_nodraw` is `GBA_NODRAW_PANEL` (5): `plat_rect`'s ARM entry tests the
call's rect against `pn_box` (the shown panels' bounding box) and the C
entries test their rows, so calls that cannot touch a panel keep the
Mode 4 fast path; the others go through `vid_route` and `pn_route`, which
marks a panel they touch spoiled. Once nothing is left to watch,
`gba_nodraw` goes back to 0. Not kept: tile frames (section 6b: the canvas
draws as before), skipped ticks (nothing is drawn), the harness's armed
`expect-text`, and a panel that used `plat_clear`, a squash or figure OBJ,
drew outside its rect or overflowed the pool. A panel missed twice in a
row (it changes or is drawn over on every frame: the typewriter, a toast
over the clock, the pause panel) is drawn uncaptured for 2, 4, then 8
frames between tries, so it costs nothing.

**Panels that stay (2026-12-29).** The fight display's face, health and ammo panels are not copied back at all. The 3D view leaves out the
rows they hide (`DoomoView3D.cover`), so a page still holds the panel it got two frames ago. Once a panel is in both pages, only the
rects that the view may have drawn on are put back: the rows of its rounded corners. Anything drawn over it brings it back whole. The gun
and the paws are cut where the panels hide them.

**Named bodies (`plat_panel_body`).** Inside a panel, the core names the rounded rect it stands on. It promises that all it draws after that
lies on it. The GBA then takes the fast path for each of those calls instead of looking at every one.

`--check-panels` (in `test-hud-cover`) has the ROM compare every panel left in the page with the shown one.

**The adopted panels** (`core/src`): the overworld objective, clock and
action prompt (`overworld_fx.c`), the dialogue box with its portrait, name
pill and choices plus its text area (`ui_dialog.c`), the toast (`ui.c`),
the island HUD pills and the news ticker (`fp_common.c`). Their keys are
checked on the native platform: `core/native/panel.c` keeps panels the
same way (with memory instead of a front page), and
`core/tests/test_panel.c` plays the overworld HUD, a narration, portrait
lines with a shout, the pill and a choice, toasts, the island and a
language switch at 240x160 and 320x240 with the cache on and off: every
frame is identical, no panel breaks a rule, and most frames keep their
panels.

**The prompt bar (C3, `PANEL_PROMPT`).** `ui_hint` and the shared prompt bar
`ui_prompts` / `ui_prompts_at` (`ui.h`) draw their pill as a panel, once a
frame (a second bar on the same frame is drawn plainly). Its key is the bar's
text as drawn (pad names and translation included), the style and the pieces
flag. Nine panels now: `shown` is a 16-bit mask (`PANEL_COUNT <= 16`) and
`pn_route` / `box_shown` walk only the shown panels' bits. The bar's text is
built once and kept (`pmemo` in `ui.c`, keyed on the items' buttons, verbs,
the pad, the language and the width), so a screen that shows the same bar
frame after frame builds nothing. The pet screen pays for its new bar at
240x160 with its geometry worked out once a tick instead of per LCD dot
(`plat_screen_h` was 3% of the scene), the island hub with a memo of
`unlock_find` for the categories without alternate routes (the sim asks the
united-park mode every tick) and a news ticker that no longer measures its
line every tick; the house draws its bar inside its opaque bottom band
(`plat_room_ui_opaque`), so the room renderer never draws under it.
Measured on libmgba (`make test-speed`, CL3 rebased on `4114eb7` vs
`4114eb7`, both built the same way): pet 12.2 -> 13.4 drawn fps (56.8 ->
52.6 ms), island hub 24.3 -> 24.3 (22.5 -> 22.3 ms), house plain 30.0 ->
30.0 (10.6 -> 11.0 ms), options 26.1 -> 23.7 ms, every other scene within
0.3 ms or faster (first measured against `b080562` with the same result).
New `vhash-seq` (the bar is on these frames): house plain, island hub, pet;
the 12 other scenes are frame-identical. The hahaland visit's frames also
differ: its V14 governor drops far sprites by measured frame time, and a
0.1 ms layout shift moves which ticks it governs (with `GBA_GOV_MS_N=999`
both ROMs hash the hahaland visit identically, `a5dced3f`, measured on
`b080562`). EWRAM free 3,532 -> 3,188 B (ledger row 24). House gates:
modal 20.0 (gate 18), rotate 24.8, cellar 26.2, defend 12.6.

**Exactness.** `make test-speed SPEED_BASE=` against the merge base's log
(`54f2983`, the same tour script, and again on `17d385b` after H5): all 16
scenes' 480 hashed frames are identical; and the story sweep (`scene STORY 100..165` and `200..265`, seed
7, `vhash-seq 70` from each scene's first tick: 9,240 frames with portrait
lines, pills, choices and toasts) is identical to the base ROM's.

Measured (libmgba, work per drawn tick, `54f2983` -> G7; the same on `17d385b`):

| scene | drawn fps | work avg ms | base fps | base avg ms |
|-------|----------:|------------:|---------:|------------:|
| hahaland visit | **29.4** | 33.3 | 26.1 | 34.4 |
| hellvile visit | 30.0 | 22.7 | 30.0 | 24.1 |
| park visit | 30.0 | 25.6 | 30.0 | 27.0 |
| map walk | 29.0 | 27.0 | 29.0 | 28.5 |
| story map + dialogue | **25.3** | 35.8 | 22.7 | 37.8 |
| invaded | 15.1 | 55.9 | 15.2 | 54.2 |
| overworld pause | 12.3 | 75.9 | 12.3 | 74.7 |
| island hub | 7.5 | 96.8 | 7.5 | 96.8 |
| island town hall menu | 6.5 | 109.9 | 6.5 | 107.7 |
| every other scene | | within 0.1 ms | | |

**Solid panels (CR9, `plat_panel_solid`).** A panel drawn over a backdrop that does not change while
its key is the same (the GBA creator's still stage) may say so right after `plat_panel_begin`: its
rects are then not recorded while it is drawn (no `add_rect` per call), and at `plat_panel_end` it
keeps one rect, its whole rect clipped to the screen, so a kept frame copies it back one span a row
(less its hole) instead of one span per row per body rect. The rounded corners and the drop shadow
come back from the front page, which holds the same pixels. The creator's tab strip, preview pane,
list window, part grid and button bar are solid; `core/tests/test_panel.c` plays the creator that
way (the native panel cache puts the whole rect back too) and every frame is identical with the
cache off. The creator's idle frame went from 22.2 to 15.6 ms of work with it.

#### P: the held pause backdrop (`docs/PAUSE_SPEED.md`, P2 + P3 + P4)

The overworld pause no longer rebuilds and dims the world every frame: the
settled frame is copied into both Mode 4 pages once, then only the window and
the title pill repaint. `make -C gba test-speed` on the same tour:

| scene | logic ticks/s | drawn fps | work avg / max ms | before fps | before avg ms |
|-------|--------------:|----------:|------------------:|-----------:|--------------:|
| overworld pause | **29.9** | **28.3** | 23.0 / 80.2 | 12.3 | 74.8 |

Every other scene's row is unchanged (hahaland 28.6, hellvile 30.0, park
30.0, invaded 14.9, concert 11.7, island hub 7.5). EWRAM 26,336 B free after
the change, IWRAM stack 6,260 B. The 80.2 ms max is the pop-in. The pause
floor in `speed_tour.txt` is 24.

The visits' work per drawn tick drops by 1.1-1.5 ms (the HUD, drawn every
frame, cost ~4 ms there), the story map with its narration box by 2.0 ms
(the profile's 2D share of that frame went from ~18% to ~9%, about a third
of it the copies); the story map's world (~30 ms of blocks, ground and
sprites) is what keeps it below 30 fps. The invaded map, the pause panel and the town hall menu draw over
their panels on every frame (a toast over the HUD, the full-screen shade,
the menu window over the island HUD): they gain nothing and pay the key
and the rare capture, 1-2 ms. The plan's tile-mode figures (HUD ~0.3 ms,
STORY 110 at 30 fps with work <= 12 ms) assume tile frames, which the
tour does not show (section 6b, `CV_TILES_WIN`): a tile frame draws its
panels into the canvas as before, and keeping them there (canvas tiles a
panel owns across frames) is still open.

Memory: EWRAM -544 B (the panel table 8 x 20 B, the 80-rect pool 320 B,
the page-length cache of `ui_dialog.c` and the box / state words), IWRAM
resident code +300 B (`pn_span`, `r3d_up2`, the `plat_rect` panel test):
main stack 6,308 B (>= 6,144).

#### D: the held dialogue backdrop (SP5, G-D1; `core/src/overworld.c` `dh_*`, `gba/src/hold.c`)

Under a dialogue box the story overworld's update does not run (`SCENE_DIALOG` is on top), so the world stands
still; only its clock-driven idle animations (prop frames, the pet's bob, sparkles, the invaded tint pulse) and
the HUD would move. Once the box has slid in and nothing else moves, `story_draw` draws the world one last time
and asks the platform to keep the band the box draws in (`plat_hold_band(PLAT_BAND_SAVE)`, plat_ext.h): rows
`[y, 160)` from 50 rows above the box (12 more when they fit: a 3-option choice window) without the box's opaque
body, which the box repaints on every frame (`ui_dialog_band()`). The next frame calls `plat_hold_frame(2)` (both
Mode 4 pages carry the shown picture, as the pause's P2) and every held frame puts the band back
(`PLAT_BAND_RESTORE`, ~16 KB of DMA, ~2.5 ms) and draws only the dialogue on it: its drop shadows land on clean
pixels, its retained panels (G7) are kept as before.

* **Pixel change** (SPEED DEFAULTS 2026-11-08): the idle animations pause while a box is up. Everything else is
  the full frame's: the native test `core/tests/test_dialog_hold.c` replays two runs (band on / off) at 240x160 and
  320x240 and requires every frame that is not held to be identical, every held frame to differ only where the
  full run itself changed since the kept frame, and the box body to be identical.
* **Falls back to the full redraw** (and holds again once it settles) for a flash, fade, shake or banner, a toast,
  any camera effect, the pet's "beep." or a gag, the pause, a scene over the dialogue, the box sliding in, a choice
  window taller than the band, a tile frame, a skipped tick, a frame built over ticks, or `expect-text`.
* **Memory:** the band lives in the arena between the scene scratch's claim and the per-frame billboards: the
  story overworld's lit-tile cache (`GBA_BIG_OW`) and the free bytes below it (about 18 KB beside the story's
  6.5 KB claim). A held frame draws no world, so the cache is borrowed; the next `plat_overworld` invalidates it
  (`hold_band_release`, it rebuilds in one frame). `gba_big_epoch` (bigbuf.c) bumps on any other claim (a save's
  stream, another region's owner): the copy is then lost and the core redraws in full. EWRAM: 14 B of state.
* **Dialogue stings:** the box now runs the camfx clock for its own `{!}` / `{cut}` effects (3 ticks). Before,
  the host's update (which ticks camfx) did not run under the box, so a sting's shake offset and white flash
  froze on their first frame until the box closed (and kept the hold off).

Measured (libmgba, seed 1):

| scene | base drawn fps | SP5 | base median / p90 / max ms | SP5 |
|---|---:|---:|---|---|
| story ch1, Mayor Giggs's portrait lines (PS1 perf scene as a GBA script) | 17.7 | **28.7** | 44.8 / 61.5 / 114.6 | **20.9** / 35.6 / 114.7 |
| speed tour "story map + dialogue" (beat 110 narration) | 29.8 | **30.0** | 29.9 / 34.4 / 36.6 | **7.2** / 10.9 / 13.1 |

The speed tour's other 15 scenes are frame-exact against the base ROM (`speedtable.py --compare`); "story map +
dialogue" differs on all 30 frames by the paused idle animations (the balloon and two sparkles). The Mayor's
remaining frames over 33 ms are portrait re-renders (SP2's slicing). Its floor in `speed_tour.txt` is 25.5 (85%).
On a scratch merge of SP2 (`fut-sp2` 920d280) with this package, the Mayor's lines run at 29.5 drawn fps, median
27.1 ms, worst 46.3 ms (9 frames over 33.4, none over 50).

#### LD: loading fades (SP5, G-LD; `gba/src/loadfade.c`)

`scene.c` calls `plat_loading()` (plat_ext.h) on every `scene_set` / `scene_push` / `scene_pop`, and the story
overworld before a map load. From then until the next flip the VBlank IRQ calls `gba_vbl_hook` (a THUMB function
in ROM, set only while armed: the IRQ itself gained one load and test): once 9 vblanks (150 ms, past the slowest
normal frame, combat's 100-160 ms) pass without a flip, it darkens the screen with the hardware fade (BLDCNT
brightness decrease on every layer, BLDY +2 a vblank, black after ~130 ms more). The flip that ends the wait shows
the new picture at the darkness reached and lifts it by 4 a flip; a frame's own darker blend wins. Registers only:
no page pixel, logic or timing changes, and nothing happens while the harness hashes frames (`draw_all`).

Real transitions measured on libmgba (the first frame's work): story -> combat 521 ms (fades: before/after sheet
in the SP5 evidence), story -> house 150 + 128 ms, title 158-176 ms, concert 140 ms, pet 90 ms (no fade under
150 ms). Not shortened here: the combat entry (weapon views built on the first frame) and the save / load
freezes, which are much longer on the GBA (`save 0` 11.7 s, `load 0` 6.7 s in the emulator for a story save; the
title's Continue runs the load in one tick) and want their own package (a busy indicator and a profile of the
codec on the GBA). The harness's `scene STORY <debug beat>` setups (1.9 s) build a whole town: they are test-only.

#### V15: the invaded governor resumes (SP5, G-V15; `gba/src/overworld.c` `gov_pick`)

A gap in the governed frames (a scene over the map, the pause, a held dialogue box, a map entry) restarted the V10
governor free, so the next ~28 governed frames drew every far sprite again and came down by 1/8 a frame. On the
red map the budget always settles at `GOV_MIN` (logged: by the 20th governed frame after an entry, and it stays
there), so a gap there resumes from the budget it left with and a first entry starts at `GOV_MIN`; the other maps
(V14) still start free. Invaded, the 45 ticks after closing the pause: 28.0 -> 30.0 drawn fps, frames over 33.4
ms 9 -> 0. The first seconds after an entry are unchanged: the budget is already at its floor during the sim's
entry burst.

What is left after a story-map entry (re-measured on `480e690`, libmgba, seed 1, `scene STORY 219`, `--worklog`;
the first window includes the harness's town setup):

| ticks after the entry | 0-30 | 30-60 | 60-100 | 100-130 | 130-200 | 200-300 |
|---|---:|---:|---:|---:|---:|---:|
| drawn fps | 11.1 | 22.6 | 24.8 | 30.0 | 30.0 | 30.0 |
| frames over 33.4 / 50.2 ms | 21 / 18 | 17 / 1 | 21 / 0 | 3 / 0 | 5 / 0 | 5 / 0 |

* **The sim's catch-up** (ticks ~40-75): 32 residents a tick brought fully up to date, a routine chosen for each
  (`update_resident_ex`, `decide_activity`); SP2's X4 makes those updates cheaper. The same pass comes back at
  **every in-game hour** (~1,150 ticks, 38 s, at the default day length): on invaded, which has no slack left (29 ms
  frames), each hour of a two-minute run gave 16 frames over 34 ms and 3 over 50 ms, and nothing in between; the
  visits (`STORY 10`, `12`: 22-28 ms frames) absorb it. What is left wants the routine choice cheaper again or
  spread (`sim.c`, X4's file), not a draw-side change. (S3-1, 2026-11-13: spread. The pass is one resident a tick over
  the whole 15 game minutes; "Speed wave 3: S3-1" below.)
* **The map / region name banner** (`ow_banner`, 100 ticks after every map entry and every region change) costs
  2.1 ms a frame (35,000 cycles, timer marks: the drop shadow 12,000, the pill 7,000, the text's two passes 13,500,
  the sparkles 1,500), mostly the 2D layer's per-call cost, not its place: drawn 40 rows lower, clear of every
  panel, it costs the same; with it off, ticks 60-100 run at 29.2 fps instead of 24.8. A retained middle (the
  pill's straight rows and the text as a G7 panel, the ends, shadow and sparkles drawn each frame; pixel-exact on
  the native panel tests) saved only 0.5 ms (25.8 fps) and was not kept. The banner wants a cheaper call path for
  narrow rects and shading, or a plate of OBJs (a G-area pass).

### Park speed: the first game's town on foot (2026-12-25)

The story town drew 22 to 28 frames a second at its busy places. It now
holds 29.5 to 30 in mGBA, with the same pictures. Drawn frames a second,
standing / walking (`make -C gba test-park-speed` gates all six at 28.5):

| place | before | after |
|---|---|---|
| park, night, by the spawn point | 25.1 / 22.0 | 29.8 / 28.8 |
| park, night, by the Unity Stage | 26.5 / 21.2 | 30.0 / 30.0 |
| invaded map, south | 25.7 / 24.0 | 29.7 / 29.6 |

What was slow, largest first:

* **Roofs.** A roof wider than 12 cells (the Unity Stage) was measured
  again many times a frame, up to 5.9 ms. `roof_find` (`ow_tiles.c`) now
  keeps the whole row in its cache, and `ow_roof_row` answers a row of
  cells in one call.
* **Two tiles that evicted each other.** Each was rebuilt on every frame
  (2.5 ms) while most of the tile cache was empty. When all four places a
  tile may take are in use this frame, `lit_cached` now takes the oldest
  place anywhere.
* **Tile copies in VRAM** stay from frame to frame. Whoever else writes to
  the two page gaps calls `view_hold_drop()`, which ends them
  (`ow_vram_mine`).
* **Tile lookups.** `ow_draw_m4` keeps the frame's tiles in a 32-entry
  table on its stack.
* **Props.** What is drawn, what A would read and what blocks a step used
  to scan all 256 props. Each now scans a short list near the player
  (`ow_near_props`, shared by every port).
* **HUD and pop-ups.** The goal's layout and the clock's text are kept
  until they change. A pop-up's shadow shape is remembered (not on the
  PS1, whose program has no room).
* **Late frames** no longer start a portrait slice in time they do not
  have (`IDLE_MIN_CYC`, `pslice.c`).

Checked with `vhash-seq` against the old ROM: 2,088 park frames, day,
night and invaded, are the same. Across scene changes five frames differ,
for one reason each: the fight HUD's face is drawn in time slices, and the
goal arrow's flash counts drawn frames.

The flicker test then flagged a balloon in the invaded town. It bobs one
pixel for one frame, in both ROMs (240 ticks identical); at the balloon's
edge the detector took that for a blink. `tools/flicker_check.py` now looks
at a wider window for such edge squares, with test cases for the bob and for
a sprite that vanishes beside one (still a failure).

### The page handed to the VBlank interrupt (2026-12-26)

A finished frame used to hold the whole game until its VBlank. In a fight that needs 35 ms a frame, about 5 ms of
that was waiting. Now a finished Mode 4 page goes to the VBlank interrupt (`main.c` `hand_over`, `flip_irq`), which
shows it, and the next tick's logic runs meanwhile.

* **Which frames.** Mode 4, no OBJs, no tile maps, no loading fade, no page being built over several ticks. All others
  flip as before. A frame that is late, but still inside a blank with room, also flips at once as before.
* **`gba_flip_settle()`** waits until the page is off the screen. Anything that writes to a page, or takes
  `gba_vbl_hook`, must call it first. `plat_draw_begin` (game.c, before `scene_draw`) does it for normal drawing. The
  first-draw paths in canvas, stage, room, hold, viewhold and r3d do it too, and so do loading cards and the nap.
* **`gba_flip_race(rows)`.** The next 3D view goes into the page that is still on screen. On its last refresh the beam does not
  come back to a row it has passed, so those rows are free up to 2.9 ms before the VBlank. Since December 29 the rays that end
  above a panel of the fight display go first (`race_rays`, `r3d.c`). The other rays and the HUD wait for the flip. (Before, only
  views drawn small could start early, and no view is drawn small any more.) `--check-tears` watches it.
* **Less work in a fight.** The live view culls its billboards in slot order (`combat_bb_collect`). The raycaster
  sorts what is left by depth, so the nearest-first sort was done for nothing. More than 118 still take the old path.
* **Sharper choice of detail.** The governor guessed that full detail costs twice high when it had not seen it. In
  front of a wall full takes 15 ms and high 21, because enlarging alone takes 11. It now measures the enlarging.

Results (libmgba, Balanced): the moving player views average 27.0 drawn fps, from 24.9. Over 382 speed windows, 46 are
faster by half a frame or more; five are lower by 0.5 to 1.0 fps, one or two frames in short windows. The autopilot fights are still 12 to 29 fps: the bot
itself is part of their cost.

Pictures: 17,892 exact frames against the build before. 30 differ: 23 in the jukebox's level meter, which follows the
music's real time, and 7 fight frames where the governor changed detail a frame earlier or later. A check for a shown page that changes between two refreshes found no more cases than before (262, before 266;
they are the loading cards and fades).

### Fishing and Memory Match at 30 (2026-12-26)

The Fishdex, the catch card, the tackle box over the lake, and a whole round of Memory Match now hold 30 fps.

| Screen (libmgba, drawn fps; work per frame) | Before | After |
|---|---:|---:|
| Fishdex | 20.0 (47.5 ms) | 30.0 (21 ms) |
| Tackle box over the lake, day / night | 20.0 (39 ms) | 30.0 (24 ms) |
| Catch card, a middling fish | 20.0 (47 ms) | 30.0 (27 ms) |
| Catch card, the heaviest fish (all 30 tried, day and night) | not measured | 30.0 (32 ms) |
| Memory, late in a round, nobody on the island | 20.7 (up to 44 ms) | 30.0 (up to 30 ms) |
| Memory, a populated island, last window | 20.7 (up to 158 ms) | 28.4 (one 92 ms frame as the round ends) |

On a populated island a round still loses about one frame in a hundred, when a new portrait is drawn as two cards turn.
The tick a catch card opens, and the half second in which the results card opens, are still slower.

What changed:

* **Fishdex fish are baked** (`DOOMO_BACKDROP_FISH`, 593 small pictures): the still part of a pose comes from the ROM,
  the moving extras (flames, bubble, halo, wings, whiskers) are drawn over it. The same pixels.
* **The lake under a window.** What the catch card or the tackle box hides is not drawn (`lake_cover`), and the rim
  that shows is drawn in the dimmed colours at once (`lake_dim`) instead of dimming it afterwards: that pass alone cost
  5 and 13 ms. The same pixels, but for the top three rows of the HUD's pills, which peeked out above the card.
* **Memory's found pairs** are on a second baked table (`MB_FOUND`), their little faces are baked too.
* **Memory draws ahead.** One picture at a time, in this order: the portrait of the card being turned, the two steps of
  a pair's little body while its cards are still up, the portrait under a cursor that rests. A picture that is not
  ready shows a few ticks late.
* **Finding a look** (`look_pool.c`): the last eight answers are remembered (64 bytes); a full pool took 1.4 ms to
  walk. **Finding a body** (`portrait.c`): each resident remembers two pictures, not one, so a figure shown in two steps
  at once no longer misses. Both help every screen with a crowd.

A bug fixed on the way: on an empty island Memory's heart card bit the player and the hell bagel did not. They had
swapped numbers.

Tests: `fish_stamps_equal_the_plain_drawing`, `fish_lake_under_a_window_is_the_dimmed_lake`,
`look_pool_finds_follow_every_write`. `make -C gba test-fish-memory-speed` (part of `make -C gba test`) has a floor in every
window. EWRAM: 824 bytes free; the main stack is unchanged.

### The concerts at 30 (2026-12-26)

Every concert now holds 30 fps from the curtain to the results card: solo, band and choir (12 and 16 voices), all 16
styles, all stages. Before, a band ran at 19 to 24.

| Show (libmgba, drawn fps) | Before | After |
|---|---:|---:|
| Band, Sugar Bowl | 22.2 | 30.0 |
| Band, Dreamland | 21.2 | 30.0 |
| Band, Disco Inferno | 19.0 | 30.0 |
| Choir of 12, the heaviest cheer | not measured | 29.4 |
| Solo | 29.5 | 30.0 |
| Results card | 17 | 30 |
| Dream: the giant plush (shares the double-size loop) | 25.6 | 29.4 |

A change of state (the curtain, "ENCORE!", the bow, the card) can still cost one or two late frames.

What was slow, and what it is now:

* **The lead was drawn again all the time.** Her talk, breath, wag, blink and aura made up to 64 pictures, more than
  the portrait cache holds beside the band and the crowd. `CLITE_SING` keeps five (`figure_image_sing`), made behind
  the closed curtain, packed as words with the shadow in them (`lead_pack`, `plat_word_rows`).
* **The choir** is packed the same way, each singer with the songbook (`choir_packed`): 12 singers 3.8 -> 0.9 ms.
* **The LED wall.** Clouds, discs and the valance are bit masks or word tables, waves and hills come from tables, and
  the two halves of the kept wall are cut where the work is equal (`SPLIT_SHOW`).
* **A late tick waits.** When the frame on the screen is already old (`plat_frame_age`), the next wall step starts one
  tick later. The wall steps every third tick in the pyro, a cheer, the prompt and the bow (every fourth in a choir's
  cheer).
* **The back rows and the confetti** come from masks and numbers made once a show (`ConcertParts`).
* **Inner loops** (`gba/src/blit2_rows.s`): four pixels a load for the double-size blit, also for silhouettes (every
  `IMG_SHADOW`), word rows, mask rows and the beam's checker.

Pixels that changed (GBA only, "SPEED DEFAULTS"): a lead with a tail or wings no longer breathes as well as wags, the aura
steps slower, "ENCORE!" and "Thank you!" pop in letter by letter, the bow has one smile, the results title does not
sparkle and its confetti stays inside the card, the bill leaves a little sooner, big pyro discs stop at radius 7. The
rest is the same picture: `test_concert_gfx.c` compares every table and packed picture with the plain drawing, and
the engine test compares the loops on the machine. 204 windows of other scenes are the same frame by frame.

`make -C gba test-concert-speed` (part of `make -C gba test`) plays a band with its encore, a choir and a solo
through with a floor of 29 fps in every window. Memory: main stack 6,192 bytes (limit 6,144), EWRAM 864 bytes free, the UI group is
full. Hoof has no concerts: its build leaves the beam, word and mask loops out (`DOOMO_HOOF_SLICE`), main stack 6,336.

### The page under a speech box (2026-12-26)

A citizen's answer after care, and the menus for adding a family member, redrew the whole page under the box on every
frame. The box itself is cheap. Now the page is drawn once for each line, and then only the box is drawn (`scene.c`
`under_*`). It is the story map's held dialogue (section D) for the citizen page and the family page.

| Screen (libmgba) | Before | After |
|---|---|---|
| Care reaction | 18.5 fps | 30.3 |
| Add a member: who | 25.3 fps | 30.0 |
| Add a member: what are they to you | 27.0 fps | 29.3 |

* **What stands still.** The page's cursor, the tab's bob, its big portrait, the drifting dots and any hearts in the
  air pause while a box is up. The face in the box still moves. Same rule as the story map.
* **When it is drawn again.** A new line, a toast, a tip, a changed purse, a face that has just finished drawing.
* **Memory.** The rows under the box need a clean copy. Over the hub only 13 KB of the arena is free, so
  `plat_hold_band` now spills into the two VRAM page gaps. It does so only when the arena alone is too small, so the
  story map and the dreams work exactly as before. `PlatBand` can also leave out a tall answer list's solid body and
  the empty area left of it (`ui_dialog_band_more`).
* **Other consoles.** Off. Not compiled on the PS1.

Checks: `dialog_hold_menu_pages` plays both pages with and without the hold, at 240x160 and 320x240. The faces are left
out, because they breathe on a clock of their own. 18,392 exact frames of other scenes match the build before.

**A wrong measurement, corrected.** The care and shop pop-ups were listed at 15 to 17 fps. They run at 30. Adding a
member is locked until Chapter 1 ends, so the speed tour (`speed2_life.txt`) opened a "not yet" box there. That box
stayed open under every later scene and stopped the pop-ups from holding their page. The tour now finishes Chapter 1
first. Three new floors of 28 fps guard the screens above.

### Park hitches: fights, talks and the curtain (2026-12-25)

The three slow moments left after the park pass. Same pictures (checked
with the timing-free build, `PSLICE_DET=1`: 1,134 frames of concerts,
talks and a fight's start, none different).

| moment | before | after |
|---|---|---|
| a street fight starts (the session's first, with its control card) | 401 ms | about 268 ms |
| a talk opens (its longest frame) | 83 ms | about 65 ms |
| the concert's curtain opens (about 1.3 s) | 21.3 fps | 25.7 fps |

* **Fights set the map up twice**: once for the scene and once for the
  encounter. `combat_scene_encounter` is now called before `scene_push`
  and the scene opens as that encounter. Also, a map with more props than
  the 128 actor slots walked the full table up to three times a prop
  (`actor_bulk`), and dropping the far props measured every distance
  again for each one.
* **Talks** refresh the map's cast. That asked for the island's mean
  happiness twice, over 1,000 ids (`life_ending_facts` now walks the
  slots), and worked out the story position for each of 118 side missions
  before the cheap questions.
* **The curtain**: its folds are drawn for two rows and copied down
  (`plat_rows_down`, `keep.c`). Singers and fans who stand whole behind it
  are not drawn. The playbill's spotlight lay under the bill at 240 x 160.

Still short: the curtain's opening is not 30. The first frame of the
opening is 88 ms and pressing Start is 97 ms.

### Faster fights (2026-12-27)

Measured in libmgba on the default Balanced option, before (`16361dd3`) and after. Not measured on a real GBA.

| Windows | Before | After | Under 29 fps |
|---|---|---|---|
| Walking views, 24 (`test-3d-census`) | 27.2 fps | **28.3 fps** | 17 -> 12 |
| Fighting views, 24 (`test-3d-fighting`) | 27.6 fps | **29.2 fps** | 15 -> 8 |
| The autopilot's real fights, 21 (`breach_*.txt`) | 18.5 fps | **20.9 fps** | |

The autopilot plays, shoots and is hit, so its windows are the heaviest. Its own path search is in the numbers: about 4 to 6 ms a tick, which a player does not pay.

| Level | Start room | Middle | Late |
|---|---|---|---|
| Cathedral | 15.2 -> **18.3** | 15.6 -> **18.2** | 29.0 -> **29.2** |
| Cloud Nine | 11.8 -> **14.7** | 25.8 -> **27.1** | 17.5 -> **22.2** |
| Factory | 16.8 -> **18.4** | 13.1 -> **15.1** | 17.2 -> **19.8** |
| Graveyard | 16.3 -> **18.7** | 18.4 -> **20.0** | 18.5 -> **21.9** |
| Sewers | 13.2 -> **16.4** | 16.2 -> **17.8** | 21.9 -> **23.3** |
| Underbelly | 17.1 -> **19.9** | 18.0 -> **21.2** | 20.7 -> **22.5** |
| Vape Cellar | 21.8 -> **24.7** | 26.2 -> **28.1** | 17.6 -> **21.0** |

What changed:

* **Look numbers (`r3d_look`).** At level load every map cell gets one byte. Two cells with the same byte look the same to the
  column pass, so the ray walk compares one byte instead of two words. The numbers are sorted by height. Behind a wall
  the walk skips everything too low to show with one compare a cell. Building the table takes 23 to 53 ms, once a level.
* **`MAP_CELLS_CHANGED` (`map.h`).** Any code that changes how a live map cell looks must call it, or the GBA draws the old
  cell. Doors and lifts need nothing: the renderer reads their heights live.
* **The still view keeps no copy of the map.** It drops its picture when `MAP_CELLS_CHANGED` says so and compares only the
  doors and lifts in view. Before, a big area did not fit the copy and each retry cost 16 ms. This freed 3.6 KB of EWRAM.
* **The HUD's big numbers.** Health and ammo use baked digits in all four colour sets. Drawn from the font, the ammo number took
  about 10 ms on every shot. Test: `combat_baked_digits_are_the_font`.
* **The HUD face.** In a fight it holds one still picture per passing expression (`PORTRAIT_HOLD_FIGHT`). It still blinks. It no
  longer breathes or twitches.
* **Hidden enemies.** `combat_bb_collect` asks the renderer first (`gba_view3d_hidden`) and does not choose a picture for an enemy
  behind a wall or past the screen's edge. Test: `combat_actor_half_width_holds_every_picture`.
* **The governor.** The 160x108 tier steps down after three missed frames with a good one between them. Before, a view that
  missed every other frame stayed at 25 fps.

The picture: 11,106 of 11,106 frames are identical to the old renderer in Smooth. In Balanced, with the governor frozen at
120x80 and then at 160x108, 4,738 frames each differ only in the face's blink and the loading bar's glint. Both follow the load
time.

Memory: 4,368 bytes of EWRAM free (it was 768). Main stack 6,188 bytes. The IWRAM overlay's 3D group is full (11,240 bytes).

Tried and dropped: a table of each sprite column's solid rows. It gained nothing.

Next: the fights are still 15 to 25 fps in most rooms. What is left there is the column pass (about 12 ms a frame), the fight
logic (8 to 11 ms a tick with the autopilot, 4 to 5 without its path search) and the HUD (5 ms).

### Faster fights, second round (2026-12-27)

Measured the same way, against the first round (`06d283f8`). Not measured on a real GBA.

| Windows | Before | After | Under 29 fps |
|---|---|---|---|
| Walking views, 24 (`test-3d-census`) | 28.3 fps | **28.7 fps** | 12 -> 11 |
| Fighting views, 24 (`test-3d-fighting`) | 29.2 fps | **29.4 fps** | 8 -> 6 |
| A player's routes through the levels (`test-breach-player`) | 27.9 fps | **28.6 fps** | 4 -> 3 |
| The autopilot's real fights, 21 | 20.9 fps | **22.0 fps** | |

The slowest player views now: Sewers third person 26.1, Graveyard third person 26.9, Sewers first person 27.1, Cloud Nine
third person 27.3.

What changed:

* **More fight code in fast memory.** The overworld's sprite code (`ow_sprite`, `ow_pix.s`, `row_out`, `ow_blit`) moved from the
  resident part of IWRAM into the overworld's overlay group. The slot grew from 11,240 to 13,284 bytes. The 3D group now also
  holds `combat_bb_collect`, `gba_view3d_hidden`, `update_directions` and the weapon's row loop. Mark such code
  `IWRAM_3D_CODE`; it may only run after `iwram_ovl_use(OVL_3D)`.
* **The dream house has its own copy.** The house draws with the same sprite code. `ow_out_room` and `ow_sprite_room` are the same
  objects with the section and names changed by objcopy (`ROOM_PIX` in the Makefile), so there is one source.
* **Monsters at rest.** A monster that has not noticed anyone, on a floor that does not move, thinks the same thing every tick.
  `demon_rests` (`actor.c`) remembers that and skips the repeat. It wakes when the monster is hurt or moved, when a floor
  changes (`actor_floors_changed`, called by `MAP_CELLS_CHANGED`) or when bodies change size. It is only on the GBA.
  A `DOOMO_HITCHECK` build runs the full thinking beside each skip and compares. Tests:
  `levels_monsters_at_rest_think_the_same`, `combat_monster_at_rest_follows_its_floor`.

The picture: 15,844 frames were compared with the build before. On three routes all 11,106 are identical. On the fourth, 115 of
4,738 differ in Balanced, where the resolution also switches at other moments. With the resolution frozen at 160x108 none differ. Frozen at 120x80, 300 differ, only in the face's
blink and a text box's glint: both follow the clock, and the levels load a frame or two sooner.

Memory: 3,600 bytes of EWRAM free (768 went to the resting monsters). Main stack 6,408 bytes. The 3D group has 100 bytes left and
the overworld group none.

Test repairs: `test-ow-tile-lighting` and `test-r3d-faces` had been failing since the changes of December 25 and 27. They set up
the tile cache and the ray walk by hand, in the old layout. Neither was run then. Both now use the new layout and pass, and
`test-ow-sprite-pixels` loads the overworld group first. Bakes no longer share one temporary file, so GBA test targets can run side by
side. `make -C gba test` does not include the first two; run them after touching `lit_cached` or `r3d_column_asm`.

Next: the slow player views miss by 1 to 5 ms a frame, nearly all of it in drawing walls and floors.

### Sharp fights (2026-12-28)

The owner asked for faster walls and floors, and then: "I need the screen Fidelity so it doesn't look like pixelation". So the time
the new wall and floor loops save went into the picture. **The 3D view is painted at 240x160 at every level. Nothing is enlarged.**
Before, Balanced and Smooth mostly drew 120x80 or 160x108 and blew it up.

There are two levels (`r3d_quality.h`):

| level | rays | what one ray paints |
|---|---|---|
| sharp (Smooth, and Balanced under load) | 60 | four pixels: two wall samples a row, a floor sample for each 2x2 pixels, two sprite samples |
| full | 120 | two pixels, a sample on every row |

| mean drawn fps, emulator | before | now |
|---|---|---|
| 24 walking views (`test-3d-census`) | 28.7 | 27.3 |
| 24 fighting views (`test-3d-fighting`) | 29.4 | 27.8 |
| a player's four routes (`test-breach-player`) | 28.6 | 27.8 |

**It is 1 to 1.5 fps slower on average**, for a picture with up to four times the pixels. The game itself keeps its 30 ticks a second.
The slowest are the Sewers in third person (21.2 walking, 21.9 fighting) and in first person (22.7 walking). Not measured on real hardware.
(The next day's work brought them to 26 to 29: "Faster Sewers" below.)

* **Pixel loops (`r3d_px.s`).** Both levels have the same set of loops at the same place in the IWRAM 3D group. The sharp set is linked
  there. The full set sits in the ROM and is copied over it when the level changes (`use_kernel`, `r3d.c`). The linker checks the size.
* **Floors.** Each floor height has a small record for every eight rows: the distance and the light. It is worked out once a frame and
  shared by all rays (`R3D_PLANE_TABLE`). A sharp floor sample lies 0.65 pixels from the exact perspective on average, 1.42 at worst.
  The texture step comes from those distances. Taken from two texture positions it turned around when a step passed half a texture.
* **Slivers.** A strip of floor or ceiling under three rows that goes on at the same height in the next cell is not drawn on its own.
* **Behind the fight display.** The view leaves out what the face, health and ammo panels hide (`DoomoView3D.cover`,
  `combat_hud_cover`). For that the three panels stand on the bottom edge of the GBA screen, 2 to 4 pixels lower than before.
  (Since December 29 they stand on the very last row and on the view's four-pixel columns: "Faster Sewers" below.)
  **If you move or reshape a fight panel, run `make -C gba test-hud-cover`**: it paints the hidden pixels in a colour nothing uses
  and fails when one shows.
* **Gone:** the enlargers (`r3d_up2` and the others), the 160x108 level, the still-picture path that redrew single columns, and
  `test-r3d-upscale`.

What stays blocky: right up against a wall or a big sprite, one pixel of the artwork covers many on the screen. That is the size of the
textures, not of the view.

Checks: `test-r3d-flat` and `test-r3d-faces` run the shipped loops of both levels against plain C models, pixel by pixel, and
`test-r3d-flat` measures the distance from the exact perspective. The harness fails any 3D view that is not 240x160.

Memory: 6,544 bytes of EWRAM free. Main stack 6,228 bytes (the limit is 6,144). The 3D group has 724 bytes left.

### Faster Sewers (2026-12-29)

The owner asked for faster Sewers. **The picture is the one of December 28: 240x160, nothing enlarged, no detail taken out.**
Everything here is measured in libmgba. Not measured on a real GBA.

| mean drawn fps | before | now | views under 29 fps |
|---|---|---|---|
| 24 walking views (`test-3d-census`) | 27.3 | **29.2** | 16 -> 7 |
| 24 fighting views (`test-3d-fighting`) | 27.8 | **29.5** | 14 -> 4 |
| a player's four routes (`test-breach-player`) | 27.7 | **29.3** | 4 -> 0 |
| the autopilot's real fights, 21 (`breach_*.txt`) | 19.7 | **22.3** | |

| Sugar Rush Sewers | before | now |
|---|---|---|
| walking, third person | 21.1 fps, 43.3 ms | **26.3 fps, 36.8 ms** |
| walking, first person | 22.9 fps, 41.2 ms | **29.1 fps, 33.5 ms** |
| fighting, third person | 21.9 fps, 41.7 ms | **28.2 fps, 34.3 ms** |
| fighting, first person | 25.6 fps, 35.1 ms | **28.8 fps, 30.8 ms** |
| autopilot, start room | 15.6 fps, 54.4 ms | **17.9 fps, 47.9 ms** |
| autopilot, middle | 16.8 fps, 52.3 ms | **19.5 fps, 46.9 ms** |
| autopilot, late | 23.4 fps, 38.3 ms | **25.3 fps, 34.6 ms** |

The autopilot stands in the thick of it. Its own path search is in its numbers (about 6 ms a picture), and a player does not pay it.

What changed in the 3D view:

* **Characters go a whole ray at a time (`r3d_sprite_rays`, `r3d_px.s`).** A sharp ray holds two image columns. They used to be drawn
  one after the other, each with its own depth check. A baked table (`sprite_spans.py`) says where each image column starts and
  ends, so the empty rows above and below a character cost nothing. See-through sprites (the candy wand's bubbles) go the same way:
  the left column fills the even rows, the right one the odd rows.
* **Doors, lifts and tunnels** are in the fast ray walk now (`r3d_loops.s`). The C `boundary()` is gone. The loop over the rays is ARM too.
* **A ray ends at the fight panel in its way.** Nothing is worked out behind the panels.
* **Holes (first person only).** The two nearest demons of the last picture say which rows they are going to cover. Walls and floors
  leave those rows out, and the demon is painted over them as before (`R3DClip`, `r3d_int.h`).
* **Rays above the panels start before the page changes** (`gba_flip_race`: see "The page handed to the VBlank interrupt").

What changed around it:

* **The panels stay in the page** (section 4b, "Panels that stay"). A hit costs 9 ms on the display instead of 13.
* **The sound-effect mixer is ARM (`mix.s`)** and mixes two samples in one word. It takes half the time: 1.0 ms a picture less in a crowded
  fight.
* **The start card draws the hero's faces and poses ahead.** A level's first steps were its slowest: one frame took over 80 ms. Now
  the worst is 54 ms. Gate: `test-hero-ahead`.
* **Pickups and props share one clock** (`actor.c`). The tick visits only the ones whose picture changes. The pickup scan rests until
  the player has come as far as the nearest one.
* **A page change can no longer slip into the first scanline.** The music's interrupt could land between the check and the write. Then
  one refresh showed the picture a pixel low.

The picture was checked on 10,148 recorded frames of every level and both views. Three changes show. With holes, 114 frames differ in one
or two dots, where a floor that a demon splits starts its texture again. Where rays end at a panel, 50 frames differ in up to 72 dots
in the one or two rows at the panel's edge, where a seam in the floor is now in the right place. The three panels moved by 1 to 3
pixels: they stand on the screen's last row and on the view's four-pixel columns. Everything else is the same picture, dot for
dot, also in 5,614 frames of the autopilot's fights.

**If you change one of these, run its check:**

| what | check |
|---|---|
| the 3D loops (`r3d*.s`, `r3d*.c`) | `test-r3d-flat`, `test-r3d-faces`, `test-hud-cover`, `test-3d-census`, `test-3d-fighting` |
| a fight panel or `panel.c` | `test-hud-cover` (it also compares every panel left in the page with the shown one) |
| the page flip | `test-3d-census`, `test-3d-fighting` (`--check-tears`) |
| the mixer | `test-breach2` (`--check-mix`) |
| the hero's poses or faces | `test-hero-ahead` |

Memory: 4,020 bytes of EWRAM free. **Main stack 6,184 bytes: only 40 above the limit**, so new resident IWRAM code has to make room first.
The 3D group has 44 bytes left.

Tried and dropped, so nobody has to try again: rays worked out from their neighbours, floors in 16-row blocks, one wall sample for four
pixels, the panels or the hero as hardware sprites, sprites copied row by row, swapping code in by DMA every frame, holes in third person,
floor tables kept between pictures. They cost picture, did not fit, or gained nothing.

What is left in a crowded room (61 ms a picture with the autopilot): about 15 ms of pixels, 11 ms of ray walk, 6 ms of the autopilot's path
search, 5 ms of the game tick and 5 ms of choosing and placing sprites.

### Combat detail (SP8; G7's "3D: Faster / Better")

> **Historical implementation notes:** the G-C1 governor description and
> measurements below record the original SP8 design, not the latest
> Balanced mode. Since 2026-12-28 nothing is drawn at half resolution or
> enlarged: see "Sharp fights" above.


`OPT_3D_FAST` (`town.h`, option 63) is the Options row **"Combat
detail"** on the Performance page, shown on every platform (DECISIONS
2026-11-08): `OPT3D_BALANCED` (0, the default), `OPT3D_SMOOTH` (1) and
`OPT3D_MAX` (2). G7's saved values keep a close meaning: 0 (Better) reads
as Balanced, 1 (Faster) as Smooth. Nothing in the game logic depends on
it: only what is drawn and how often.

| mode | the GBA's 3D view | pace (`video_flip`) | effects |
|---|---|---|---|
| Smooth | half resolution always (G7's "Faster": the view at half width and height into the top left quarter of its rect, doubled by `r3d_up2`) | at most 30 fps | drop shadows only under the player (`combat_view_detail`, `combat_scene.c`) |
| Balanced | the resolution governor (G-C1, `r3d.c`): full resolution while a full-resolution frame shows at 20 fps or better, half resolution under load | full: at most 20 fps; half: at most 30 | all |
| Max detail | the same governor with a 15 fps limit: full resolution unless it falls below that | as Balanced | all |

* **The governor (G-C1, `r3d_gov_flip`).** Draw-side only, like the
  invaded map's sprite governor (V10): `video_flip` hands it every 3D frame
  with the vblanks it took. A full-resolution frame over the limit (3
  vblanks Balanced, 4 Max) switches the next frames to half resolution;
  from there it tries full resolution again only when the last frame plus
  what full resolution costs over half (r3d cycles measured at both, `3x`
  half before any full view) fits the limit, at most once every
  16 frames (doubled after every try that did not fit, up to 240). 12 B of
  `.bss`.
* **Held pace (from G9).** A 3D frame that needs more vblanks than the
  pace (counting the wait for the next vblank) moves it there (at most 4),
  and it steps back only after 8 frames in a row that fit the faster pace,
  so a view at a vblank boundary shows at an even 20 (or 15) instead of a
  ragged mix. `gba_view3d_frame` + `gba_view3d_pace` are two bytes where
  G7's `int` was.
* **The game keeps 30 ticks a second (G-C1).** After a frame with a 3D
  view, `plat_begin_frame` may run **two** catch-up ticks in a row instead
  of one (`skip_max`), so a 50-80 ms combat frame no longer slows the game
  down (the display floor of such a stretch is 10 fps instead of 15; the
  governor keeps it well above). And a catch-up tick in combat costs less:
  `combat_build_view` skips the billboards' cull, sort and `actor_image`
  when `plat_draw_skipped()` (the camera, the shake's RNG draws and the
  tints still run every tick), and `combat_draw_hud` runs only its tick
  counters (the story caption's countdown, the FPS counter). Every drawn
  frame is unchanged by that.
* **The HUD badges are retained panels** (G7's `plat_panel_*`; section 4b):
  the face badge (`PANEL_COMBAT_FACE`, keyed by the face image's `uid`, the
  sparkle's size and the hell style; not while the face bounces from a hit),
  the health box (`PANEL_COMBAT_HEALTH`: hp, armour, the low-health
  heartbeat and flash) and the ammo pill (`PANEL_COMBAT_AMMO`; not when its
  small line runs past the pill). A kept frame copies their body back from
  the front page instead of drawing their round rects, glyphs and the
  face (~2.3 ms of a frame on average; drawing no badges at all would save
  ~10 ms, most of it the face's portrait renders, see below). The face crop is 34 rows instead of 36, so it ends on the badge's
  inner window instead of running 2 rows over the outline's rounded bottom
  corners (a 2-row change of the picture on every platform; the panel rule
  "images lie on the body" needs it). `PANEL_COUNT` is 11: `panel.c`'s
  shown mask is 16 bits (+60 B of panel table). `core/tests/test_panel.c`
  plays a fight (walk, shoot, hits, low health, armour, a weapon swap,
  third person) with the native panel cache on and off: every frame is
  identical, 625 of 774 badges kept.
* **`r3d_up2`** reads two halfwords a word and writes four words to each of
  the two rows with STMDB: every halfword of the view is one 2-pixel column
  (both bytes equal), so `a a` becomes `a a a a`. Same pixels, 5.2 -> 2.6
  ms for the 120 x 80 view. It moved from the resident IWRAM to the 3D
  overlay group (only `plat_view3d` calls it), and `r3d_tint_pass` (the
  tint's once-a-frame set-up) from the 3D group to `r3d.c` (ROM), so the
  slot did not grow.
* **64-bit helpers (from G9, `div.s`).** `__aeabi_lmul` (every `FIXMUL`
  in THUMB code) is 4 ARM instructions in IWRAM instead of libgcc's THUMB
  from the cartridge, and `__aeabi_ldivmod` divides by a divisor that fits
  32 bits (the raycasts' `(CELLU << 32) / dx`) with the 32-bit core plus 32
  shift-subtract steps instead of `__udivmoddi4`. The engine-test boot
  self-test (`et_divtest.c`) checks both.
* `draw_sprites` (from G9) walks the nearest-first billboard list
  backwards into its far-to-near insertion sort (same order, equal depths
  in list order).

**Hardware scaling: evaluated, not taken.** G-C2 asked for BG2's affine 2x
of the half-resolution quarter with the HUD as OBJs. In Mode 4 the HUD
would have to fit the 16 KB of OBJ VRAM above the second page (256 8bpp
tiles, today the raycaster's texture cache), while the combat HUD covers
130-300 tiles a frame (badges, weapon with paws, texts, crosshair, boss
bar, pause / done / scope screens over it) and double buffering halves
that; the affine trick would save `r3d_up2` (2.6 ms after the rewrite
above) and cost a per-frame HUD-to-OBJ conversion and the texture cache's
move: at best ~2 ms of a ~45 ms frame, for a new display path. The badges
as panels (measured on the X5 tree: 48.1 -> 45.8 ms first person) and the
faster `r3d_up2` (5.2 -> 2.6 ms) took about that much each with no new
display mode.
A tile mode (Mode 1: BG2 affine tiles for the view, BG0 for G5's canvas)
would lift the VRAM limit, at the price of the raycaster writing a
column-major tile layout and the HUD through the canvas: a package of its
own if a future pass needs the last 3 ms.

Measured (Vape Cellar, `scene TITLE; push COMBAT 3`, 200 ticks of settling,
130 measured; libmgba 0.10.2):

| tree | mode | first person: logic / drawn fps / work avg ms | third person |
|---|---|---|---|
| base `4114eb7` | Better (old default) | 16.6 / 9.9 / 82.2 | 16.3 / 9.8 / 82.3 |
| base `4114eb7` | Faster | 21.6 / 12.0 / 58.6 | 21.0 / 12.1 / 58.0 |
| SP8 | Balanced (default) | **30.0 / 14.8** / 52.9 (max 85.6) | **30.1 / 14.8** / 49.3 (max 109.7) |
| SP8 | Smooth | 29.9 / 14.7 / 52.4 | 30.0 / 14.8 / 48.3 |
| SP8 | Max detail | 30.0 / 14.8 / 52.9 | 30.1 / 14.8 / 49.3 |
| SP8 + SP1's X5 (not landed when measured) | Balanced | 29.9 / 17.2 / 46.6 | 30.0 / 16.6 / 44.0 |
| SP8 + SP1's X5 | Smooth | 30.1 / 17.4 / 45.8 | 29.9 / 16.6 / 43.5 |
| SP8 rebased on `696ffa6` | Balanced | 30.0 / 14.8 / 52.9 | 30.1 / 15.3 / 48.6 (max 80.6) |
| SP8 rebased on `696ffa6` | Smooth | 29.9 / 14.7 / 52.4 | 30.0 / 14.8 / 48.2 |

The game now runs at full speed in combat (30 logic ticks a second,
from 16); the picture is 14-15 fps on this tree and about 17 with X5 (the
billboards' cull and sort without `fx_dist`, SP1), against 9.8. In this
fight full-resolution frames never fit 20 fps, so all three modes settle
on the half-resolution view (Max detail draws its first frames at full
resolution). Drawn frames take 40-45 ms median with X5 (0 of 75 under
33 ms), so **30 fps in GBA combat is not reached**: the half-resolution
raycaster (~14 ms column pass at 60 x 80, sprites ~3 ms, `r3d_up2` 2.6 ms),
the weapon blit (`vid_blit` ~6% of the cycles), the logic of the drawn tick
(~5 ms) and the HUD that is not a panel (crosshair, kill counter, damage
numbers) leave the frame at ~40 ms. The worst frames were the HUD face's
expression changes (a 45-150 ms portrait render in one frame): a new
expression is now drawn in slices while the face shown last stays up
(`portrait_hold`, the title's mechanism, for 8 drawn frames after a change;
DECISIONS 2026-11-08 "a stand-in for 2-4 ticks"), which took the worst
frame from 133.6 to 85.6 ms (first person). `make -C gba test-3d`
(`scripts/view3d.txt`, part of `make test`): the row, the game speed
(`expect-logic 29`) and an fps floor of 12 in every mode, and Smooth's view
made of one-colour 2x2 blocks (`expect-2x2`); the harness commands `opt ID
VALUE`, `expect-logic MIN` and `expect-2x2` are new (section 9).

## 5. `plat_view3d`: the height raycaster

Files: `src/r3d.c` (THUMB setup), `src/r3d.iwram.c` (ARM column pass,
sprites), `src/r3d_loops.s` (hand-scheduled ARM: column walk + boundary
handling, flat/face/sky/sprite loops), `src/r3d_int.h`. The ARM code of
`r3d.iwram.c` and `r3d_loops.s` is the IWRAM overlay's 3D group (section
3, G4): `plat_view3d()` loads it first, and nothing else may call it.

Semantics follow the native reference renderer (`core/native/raycast.c`,
`core/native/README.md`): field of view from `OPT_FOV` (tan 0.55 / 0.66 /
0.79), look up/down by y-shearing (`pitch * focal * 0.84 / 256` rows), eye
height and view bob, per-cell floor/ceiling heights with step faces one
light level darker, textured floors and ceilings, blocks with an explicit
top under the sky that the ray walks across (walls without a top are 256
units tall under the sky), roofed cells that close the column, lintels
over doorways (roof = tallest neighbouring block), sky panning with the
view angle, per-cell light (0 = ambient) minus one level per 128 units of
distance (minimum 1), y-side walls one level darker, animated textures
(`texture_pixels(id, time)`), doors and lifts via `map_floor_z` /
`map_ceil_z`, up to 48 cells (`R3D_MAXDIST` 40 on GBA, the maps are small)
then sky or dark fog.

How it works:

* **120 two-pixel columns.** One ray per pair of screen pixels; every
  pixel is one VRAM halfword with both bytes equal, so no read-modify-write
  is ever needed. The viewport is respected (x / width rounded to even).
* **Front to back with a clip window** `[ytop, ybot)` per column, Doom
  style. `r3d_column_asm` walks the DDA through identical cells in a tight
  loop (raw 8-byte cell compare) and handles each boundary: closes the
  floor and/or ceiling run when height/texture/light change, draws risers
  and lowered-ceiling faces, block sides, wall faces, sky. Door/lift cells
  and "roofed cell seen from under the sky" fall back to the C reference
  `boundary()` in `r3d.iwram.c`.
* **Floors and ceilings are cast down the column**: per row
  `u = u0 + K*A`, `v = v0 + K*B` with `K = proj/(m + 0.5)` from a table,
  26 fractional bits so the top 6 bits are the texel. u/v are exact every
  4th row and linear in between; the distance light is refreshed every 16
  rows; rows beyond 1400 units use the texture's average colour (no
  shimmer, and cheap).
* **Faces**: one texture column, v stepped in 16.16, anchored in world z
  so steps and blocks line up.
* **Sky**: `sky_pixels(sky, time)` panned with the angle, 88 texture rows
  over 3/4 of the view height above the horizon (sheared with pitch).
* **Sprites** (billboards) are z-sorted far to near and clipped per
  column against checkpoints the column pass recorded (window + distance),
  so they disappear correctly behind walls, steps and lintels. Feet
  anchored, `scale`, `z` lift, `BB_FLIPX`, `BB_FULLBRIGHT`,
  `BB_TRANSLUCENT` (checkerboard alternating per frame), `BB_SHADOW`
  (darkened ellipse on the floor), per-sprite light (cell light, distance
  fade, `b->light`), view tint. Billboards closer than 4 units are skipped;
  the third-person player sprite (`player_sprite`) becomes translucent
  under 40 units, so it never blocks the camera.
* **Colour**: 16 light levels of `doomo_colormap` (copied into the VRAM
  gaps behind the Mode 4 pages, as fast as IWRAM for byte reads). The
  view tint (`tint` / `tint_level`) is a pass after the sprites: level/16
  of the pixels go through `doomo_tintmap[tint]` in a 4x4 ordered dither
  (on the 2-pixel columns), like the reference. It costs about 1 ms per
  tint level at full screen (6 ms at level 6), so it suits flashes and
  light haze.

### Performance

Everything per pixel is ARM code in IWRAM. Notable tricks:

* hand-written loops with loads scheduled so no `ldrb` result is used by
  the next instruction; walk + boundary in one assembly routine;
* **VRAM texture cache**: texels from the cartridge cost 6 cycles, from
  VRAM 3. The four textures that covered the most pixels in the previous
  frame are kept in the unused OBJ VRAM (16 KB); animated ones are
  re-copied when their frame changes;
* floor/ceiling u,v interpolated over 4 rows, light every 16 rows;
* integer division (`__aeabi_idiv`, `__aeabi_uidiv`, `__aeabi_ldivmod`
  fast path) and `memcpy`/`memset` replaced by IWRAM ARM versions
  (`src/div.s`, `src/mem.s`), checked at engine-test boot
  (`ET divtest ok`);
* 64-bit multiplies in the THUMB setup code go through an ARM `smull`
  helper instead of libgcc's `__muldi3`;
* (perf pass) the wall and floor / ceiling pixel loops are unrolled 8
  times with a computed entry (no per-pixel count test), the colormap's
  16 light rows and the tint map sit in the two VRAM gaps behind the Mode
  4 pages (byte reads as fast as IWRAM; it was a 4 KB IWRAM copy), and a
  sprite clip checkpoint is read as one word. The output is bit-identical
  (frame CRCs of the whole tour compared): about 10% less time per frame.

Measured in mGBA 0.10.2 with `make -C gba test-et` (full screen
240x160, `r3d` = time inside `plat_view3d`, `fps` = drawn frames per
second including the HUD and the tour logic):

| phase | fps | r3d avg | before the perf pass | notes |
|-------|-----|---------|----------------------|-------|
| courtyard (outdoor, sky, hedges, house, tower) | 19.4 | 43.9 ms | 17.9 fps, 49.1 ms | |
| path | 19.9 - 20.2 | 38.9 - 42.9 ms | 18.5 - 19.7, 43.2 - 48.2 ms | sprites 4 - 7 ms |
| hall door / hall (stairs, pillars) | 22.6 - 27.8 | 29.3 - 34.8 ms | 20.2 - 26.1, 32.7 - 38.2 ms | |
| skylight (look up 220) | 25.1 | 34.5 ms | 22.2, 37.6 ms | |
| stairs (step faces) | 19.9 | 41.9 ms | 18.4, 47.2 ms | |
| mezzanine (look down) | 24.4 | 33.4 ms | 22.0, 36.9 ms | |
| third person | 19.2 - 20.3 | 39.0 - 44.6 ms | 17.6 - 18.7, 43.0 - 49.4 ms | player + prop sprites 9 - 10 ms |
| low corridor | 19.9 | 39.8 ms | 19.0, 43.8 ms | |
| hell room (dark, demons, red tint level 4) | 21.7 | 36.3 ms | 20.7, 40.1 ms | tint pass about 4 ms |
| hell third person | 20.2 - 29.3 | 25.4 - 42.2 ms | 17.2 - 29.1, 27.9 - 46.9 ms | |
| overworld (`plat_overworld`) | 21.7 | 36.2 ms | 21.5, 37.1 ms | |

Frames are presented at a vblank: a whole frame (render + HUD + logic)
under 33 ms shows at 30 fps, under 50 ms at 20 fps, longer at 15 fps
(the pacing never drops below that, the logic stays at 30 Hz). The
heaviest showcase scenes (courtyard, the third-person views, stairs,
corridor) now sit right at the 50 ms line: most frames show at 20 fps,
the occasional slow one at 15 (19.2 - 19.9 average); the rest run at 20 -
29 fps.
Use the harness profiler (`profile N` with `--nm`) to see where the
cycles go.

2D UI: the core's UI kit used to rasterise its shapes per pixel in THUMB
code (the boot heart's coverage mask, `ui_star`, `ui_backdrop`, rounded
windows), with divisions per pixel and thousands of tiny `plat_rect`
calls; the boot animation drew at about 3 fps and the 30 Hz logic slowed
to 6 - 10 ticks per second. The perf pass rewrote it as span rasterising
(`core/src/ui_raster.c`: integer scanline maths, runs merged across rows,
a cache of the rect lists of shapes redrawn every frame, `plat_checker`
for dithered seams) with pixel-identical output (every frame of the
native runner's boot / UI gallery / saves / playthrough scripts compared
at 240x160 and 320x240: 0 differing pixels; `plat_rect` calls per frame
2,180 -> 524 on average). Harness `fps` command on the game ROM
(`logic` = ticks per second, `drawn` = presented frames per second):

| screen | before: logic / drawn | after: logic / drawn |
|--------|----------------------:|---------------------:|
| boot heart drop | 6.3 / 3.2 | 29.3 / 29.3 |
| boot name | 5.6 / 2.8 | 29.8 / 29.4 |
| boot wipe | 4.7 / 2.8 | 28.6 / 25.9 |
| title (stub) | 10.1 / 5.5 | 30.0 / 30.0 |
| UI gallery 1 windows | 10.3 / 5.9 | 30.0 / 30.0 |
| UI gallery 2 meters | 11.5 / 6.8 | 30.0 / 30.0 |
| UI gallery 3 list | 12.6 / 8.3 | 30.0 / 30.0 |
| UI gallery 4 paint | 12.5 / 7.6 | 30.0 / 29.5 |
| UI gallery 5 options | 12.8 / 7.6 | 30.0 / 30.0 |
| UI gallery 6 font | 12.5 / 7.6 | 30.0 / 30.0 |
| UI gallery 7 modals | 14.1 / 9.0 | 30.2 / 30.2 |
| confirm modal | 10.6 / 6.4 | 29.5 / 26.8 |
| keyboard (text entry) | 7.9 / 5.1 | 29.8 / 22.3 |
| dialogue (typing) | 10.1 / 5.7 | 30.2 / 24.0 |
| dialogue choice | 11.5 / 7.3 | 30.2 / 28.6 |
| UI gallery 8 backdrops | 10.9 / 6.0 | 30.5 / 25.7 |
| UI gallery 8 hell backdrop | 11.4 / 7.0 | 30.0 / 29.2 |

---------------------------------------------------------------------------

## 6. `plat_overworld`

Files: `src/overworld.c` (THUMB), `src/ow.iwram.c` + `src/ow_loops.s`
(ARM pixel loops). Semantics follow `core/native/overworld.c`: one cell =
16x16 pixels (4 world units per pixel), camera focus at the viewport
centre, floors point-sampled from the 64x64 textures, pits darker, raised
floors lifted, solid cells as blocks with a darker front face (6..14 px
from `ceil_h - floor_h`, else 10) and a lit top lifted by that height with
a dark contact line, billboards feet-anchored and y-sorted between the
block rows with drop shadows, daylight 0..15 -> colormap level 5..15
(lamps glow at night), a dithered night tint, then the view tint.

Speed: ground tiles are cached *lit* (per texture frame, light level,
front height and tint state) in a 2-way, 32-set cache in the arena, so a
frame of ground is mostly 16-pixel block copies; horizontal scrolling
moves in 2-pixel steps so every copy is halfword aligned. Cells covered by
a block top + front face skip their ground tile. A frame may instead show
the world as a tile BG (section 6b).

G2 (Mode 4, exact; numbers in section 4, "G2"):

* Sprites (`ow.iwram.c`, `ow_loops.s`). A sprite pixel is the colormap,
  then the night dither, then the view-tint dither: one of four classes
  per 4x4 screen position. `ow_frame_luts()` works out the frame's
  classes, and `owf_sprite_luts()` composes a colormap with them into
  256-byte tables once per colormap and frame (an 8-table cache, 2 KB of
  `plat_overworld`'s stack: 8 colormaps by day, 4 at night or under a
  tint). Every pixel is then one table lookup. `ow_spr_rows` (ARM, IWRAM)
  draws all of a sprite's rows: four texels per aligned word read (ROM is
  a 16-bit bus), transparent quads skipped, opaque pairs stored without a
  read, two quads per loop, the clipped odd edge columns masked off the
  first and last quad. Mirrored, scaled and translucent sprites go
  through it row by row from a texel buffer. The house (`room.c`) calls
  `ow_sprite` outside `plat_overworld`: no tables, the colormap as is.
* Ground. One scan of each cell row's visible columns draws the ground
  tiles (row pointers into the map, a run of equal cells reusing one
  lookup) and notes the raised cells in a bit mask; the raised pass then
  visits only those.
* VRAM tile copies. A lit tile drawn a second time in a frame is first
  DMA'd into one of 20 slots in the two never-displayed 2,560-byte gaps
  after the Mode 4 pages (`0x06009600`, `0x06013600`) and copied from
  there: VRAM reads cost about half of EWRAM's. The raycaster keeps its
  colormap rows in the same gaps (`r3d_int.h`), so a frame that takes a
  slot clears `r3d_cmrow[0]` and the next 3D frame rebuilds them (once,
  ~0.5 ms). The house's roof tables (HART, section 6a) live there too:
  `plat_room` and `plat_overworld` are never drawn in the same frame (no
  core scene calls both), and the house rebuilds its tables after any
  frame it did not draw. Tile frames (section 6b) never touch the gaps;
  the copies are made only by Mode 4 frames.
* Blocks. A front face whose column the next row's top covers (the cell
  below is raised at least as high) is not drawn: everything drawn there
  in between, that row's sprites included, was always overwritten by that
  opaque top. A row's contact lines are shaded as runs, after its blocks
  and before its sprites (no top or other front reaches that screen row).
  Fronts and tops reuse the previous lookup when the cell repeats.

IWRAM after G2: 120 bytes more resident code (`ow_sprite` shrank,
`ow_spr_rows` is new): 6,608 bytes for the main stack on top of G5
(was 6,728); main stack high-water over the speed tour 3,376 bytes (was
2,280: the table cache).

---------------------------------------------------------------------------

## 6a. `plat_room`: the dream house (H2, `gba/src/room.c`)

<!-- H2 (SPEC sec.7 H2): text for I9 to merge into this doc -->

`SCENE_HOME` draws its room through `plat_room()` (platform.h; HF sec.6,
SPEC C7). The GBA renderer draws exactly what the reference
`core/src/room_ref.c` draws. `make -C gba test-home` checks the parity
layout of `core/tests/test_home_render.c` against
`core/tests/golden/room_ref.txt` hash for hash: views 0-3 and night, a
full recompose, the dirty-rect path and the UI-restore path.

Since H1 the golden also holds the shell frames of
`core/tests/room_shells.h` (lines 5-37; the table is shared by the native
test and `room_hc_parity`, so the two cannot drift): every wallpaper,
floor and ceiling ramp, the five tints, the Garden and Park Plot kinds by
day, dusk and night, and the 8x6 room turned. Since H2 the GBA draws all
of it (every wallpaper, floor and ceiling ramp, the five tints, the dusk
and night skies with their stars), so every golden line is required in
`scripts/home.txt`: each on a full recompose, and a sample of each kind
(patterned walls and floors, tints, the open kinds, the themed roofs) on
the dirty-rect and UI-restore paths too. No line is `xfail` any more.

**A static bitmap with dirty rects.** Each mode-4 page remembers what it
shows: the shell key (room, view, light, paints, viewport, HUD bands),
the draw list (screen box + signature per item) and a checksum of every
16x8 block of the managed area. Each frame then runs four steps:

1. Re-read the page's block checksums. A block that changed was drawn
   over after `plat_room` (menus, captions, the iris), so it is redrawn.
   The core never has to report its 2D drawing.
2. Diff the draw list. New, gone or changed items dirty their old and new
   boxes as exact rects, merged only when that wastes little.
3. Redraw each rect: background, walls, floor, then the items that touch
   it, in room_ref's order.
4. Re-checksum the blocks the rects touched.

A full recompose happens on a changed view, light, room or HUD band, a
lost `gba_big` claim, or more than 70% dirty area. The other page then
starts from a VRAM-to-VRAM copy of the shown page (about 2 ms) instead of
a second recompose. (S2-11) A *view turn* is the exception: the shown
page holds a whole older view, so the new one is built over 2-3 ticks in
the hidden page (the shell's tables one step at a time with a key each,
then the page a band of block rows at a time, then the ordinary
incremental pass) while the old picture stays on screen: the ticks in
between say "no flip" (`hold_room_slice`) and the core draws nothing over
the room on them (`PLAT_BUILD_BUSY`). Section "Speed wave 2: S2-11". The opaque HUD bars (`plat_room_ui_opaque`, called
after `plat_room`) are never drawn or checked. Rects a scene registers
*before* `plat_room` in the same frame skip the check for that frame: a
modal window that stays put then costs nothing.

**Pixel paths.** There is no new IWRAM code; everything per pixel runs in
the existing ARM loops or DMA.

| Part | How it is drawn |
|---|---|
| Walls | Wallpapers 0-3 repeat every 16 units, so a wall is one sheared 16 px strip. It is cached as 8 phase rows, so a wall's screen row is one DMA. (H2) Hearts and harlequin repeat every 32 units and stone and stars hash per tile, so wallpapers 4-7 are drawn column by column (`wall_cols`: room_ref's `wall_column`, its rects clipped to the region), after the roof's rows and before the floor's. |
| Floor | Floors 0-1 repeat every 32x16 px (upper-half tiles win the 2 px overlaps). A floor row is one or two DMAs from 16 cached pattern rows, plus at most 2 px patches on the two front edges. (H2) Floors 2-7 (tiles, herringbone, grass, flagstone, lava crack, cloud) are cut into cells and hash per tile: each row is laid out tile by tile in room_ref's order into a stack buffer, each tile in its own light, and copied once (`floor_row_pat`). |
| Ceiling, tint, sky | (H2) The cornice takes `ceil_ramp[ceiling]`. A view tint (`tint_level` >= 4) composes `doomo_tintmap` after the light into every shell colour, the roof, the lip and backdrop, the pieces' LUTs (key bit 20-23; a tinted plain piece goes through a LUT too) and the actors' colormap. The open kinds' sky follows daylight (noon, peach dusk, navy night with room_ref's 12 stars). Tint, daylight and ceiling are in the shell key. |
| Plain pieces | No paint, full light: each opaque run goes straight from ROM. (H9) Nothing is mirrored: a piece turned away from the camera draws its own back facing (furn.h), so the turned views take the same paths as view 0. |
| Other pieces | Each run goes through a 256-byte LUT (paint recolour composed with `doomo_colormap[light]`) into a stack buffer laid out at the destination's pixel parity, so the copy is always a halfword DMA. |
| Actors | `ow_sprite`. |
| Squash | `plat_image_xform` (S1's affine OBJs) when nothing covers the piece; otherwise drawn unsquashed in order. |

Per object, the item and its sort entry are cached until the object or
the view changes. The sort is room_ref's topological pick, done on
bitsets and re-run only for entries that moved.

**Memory.**

| Resource | Use |
|---|---|
| arena | Claim `GBA_BIG_BY_ROOM` (`gba_plat.h`); the house's region `gba_room` (17,200 B, section 3). State is at most 15,808 B (C7's 15,488 B plus 320 B for H8's lamp-pool table; measured 15,692 B); the harness layouts sit behind it. |
| IWRAM | No resident bytes. (H8) The IWRAM overlay's room group (3,648 B of ARM, section 3; 3,248 B after H9; (S2-11) 9,512 B: the shell's row loops, the pieces' runs, the block checksum scan and store, the cursor's pixels, the roof's pixel functions): the lamp pools' floor and wall rows, the glow spans' run copy and the LUT copy loops, loaded by `plat_room()` |
| `.bss` / `.data` | About 34 B for room.c and 27 B for hcmd.c (budget 64 B) |
| OBJ VRAM | None of its own. obj.c's four squash slots fill it, and obj.c only copies OAM while a squash shows, so the cursor and the held ghost are bitmap items. |
| THUMB ROM | About 18.3 KB, of which about 3.7 KB is harness hooks (H1: the shell frame table) |

**Speed** (libmgba, game ROM, `harness fps`, drawn frames per second;
`room-test` swaps in fixed layouts because this ROM keeps no HOME state
before G0):

| Scene (`home.txt`) | C-G gate | Measured |
|---|---|---|
| `home_plain`: template room, player, cursor | - (H8: >= 28) | 30.0 (room 80k cycles) |
| `home_steady`: parity room, Live, 4 chibis, 3 animated pieces | >= 29.5 (S2-11; was 28) | **30.0** (S2-11: work 29.8 -> 23.1 ms; H8: 29.2-29.5) |
| `home_modal`: Score panel over the plain room | >= 18 | 20.0 (HART: 18.8; H5 18.7; H8: 18.3-18.8) |
| `home_modal_busy`: Score panel, 3 walkers still moving under it | - | 25.0 (S2-11; H8: 12.0) |
| `home_rotate`: two view turns (brake + the turn built over 2-3 ticks) | >= 29.5 and `expect-gap 34` (S2-11; was 20) | **30.0**, no frame over 34 ms (S2-11; before it 24.5 with a 134 ms frame per turn; H8: 24.1) |
| `home_cellar_full`: 8x8, 40 pieces, dim | avg >= 24 | 26.0 (H8, its lamps now lit: 4 lamp pools, 26.2) |
| `home_defend_w3`: 10 citizens + player walking, 24 lit pieces | >= 20 | **14.7 (not met; S2-11: 12.6 -> 14.7; H8: 12.1-12.3)** |

**The light (H8).** `room_ref.c` defines it (HOUSING.md section 9,
`home_int.h` `RoomLight`) and `room.c` draws the same pixels (golden
lines 4, 34, 36, 40 and the light frames 53..57 required on the full,
dirty-rect and UI-restore paths):
* *Lamp pools.* `room_light_lamps()` finds the up to 4 light sources every
  frame (cheap); their tables (each floor tile's, each back-wall tile
  column's and the corner post's level) are refilled into `RBig.light` only
  when the lamps, the level or the turned size change (`light_key`), and the
  shell key follows them (a full recompose when a lamp is switched). A
  floor row with lamps is laid out tile segment by tile segment in a stack
  buffer at the screen's parity and copied once (`floor_row_lit`: room_ref
  draws j-major, i-minor, so the upper half of a tile always wins the 2 px
  it shares with the lower half before it); a lit wall tile is rewritten
  column by column on top of the ambient strip copy, from the two walls'
  strips at full light kept in `stage` as indices into their few colours
  (`wall_strips15`, `RBig.wpal`; rebuilt after a squash used the stage),
  one halfword per 2 px column. Pieces take the level at their view box's
  centre (their LUT key).
* *Glow and panes.* A facing's class spans (furn.h: between the row
  offsets and the rows) are read only when they change something: a glow
  span below full light, a pane at dusk or night (`RItem.lt`: `RIL_CLS`, a
  window's `RPANE_*`). Then the run goes through the piece's LUT into the
  buffer as usual and the spans are patched there through their own LUT (a
  full-light one; a pane LUT that maps every index to the sky's shade by its
  luma), before the one copy; the night panes' stars come from
  `room_pane_star()` per pixel. LUT slots a run still uses are pinned
  (`lut_pin`). By day and at full light nothing of this runs: the class
  lists cost 13,324 B of ROM and no time.
* *Speed.* The per-row loops are ARM in the IWRAM overlay's room group
  (`IWRAM_ROOM_CODE`, `iwram_ovl.h`; `render()` loads it, a compare when it
  is in): `floor_row_lit`, `wall_lit`, `runs_glow` (the class spans without
  the night panes' stars, which stay in THUMB `runs_cls`) and `lut_copy`
  (H9 dropped `lut_copy_rev`: no piece is drawn mirrored). As THUMB in ROM the lit rows cost 2-3x the ambient pattern
  copy (a lit cellar frame 1.05 M cycles, 20.7 fps); in ARM the cellar with
  its four lamps lit runs at 26.2, as before H8 with its lamps off. The
  cellar layout's lamps are on now (`test_view`, as `home_obj_view()` has
  them), so the gate measures the lamp pools' dim case.


**Roofs (HART).** `room_ref.c` defines the roof (HOUSING.md section 9) in
screen space, row d above each wall-top column, and `room.c` draws the
same pixels (golden lines 38..43 required on the full, dirty-rect and
UI-restore paths; 44..45, the themed cornice and the tint, since H2). A
full recompose redraws the roof's ~40 visible rows, so the per-pixel code
was too slow (+36 ms on the modal's full recomposes); it is drawn from
tables built with the shell (`build_shell`) in the two 2,560 B VRAM gaps
after the mode 4 pages (byte reads as cheap as IWRAM's, halfword writes):
gap B holds the slope's repeating 16-column pattern as 8 phase rows of 6
sheared 16-byte strips (like the walls: the pattern part of a screen row
is one copy) and the chimney's rows; gap A holds every column of the
special ranges (valley, hip, dormer, skylight) stored as the screen rows
it covers. A roof row is then a few halfword DMAs (the above-the-band
dormer and spike pixels and the chimney go through `roof_runs`): about
2.5 ms per full recompose. The raycaster keeps its colormaps in the same
gaps; `r3d_invalidate()` (called when it claims the arena after the
house) now clears its signature so it copies them again, and the house
rebuilds its tables after any frame gap. The parity frames run inside the
house scene (`home.txt` enters `HOME -1` first). The roof's helpers are
`noipa`: GCC 13's IPA register allocation across this file's mixed
-Os / -O2 functions once kept the side in r1 across a call that clobbered
it.

Since H6 the cellar layout (`room.c` `test_view`) holds the bunny beanbag
on frame 0, as it was before H6 (one frame): the beanbag now sinks only
while someone sits on it and sighs for `HT_SIGH` after (`home_draw.c`
`anim_frame()`). As a 2-frame loop on the layout's beat it took the cellar
from 26.3 to 20.9 fps, under the gate; the layout's other looping pieces
still flip every 8 ticks. H6 measured: steady 29.8, modal 20.0, rotate
25.4, cellar 26.3, defend 12.4. The pieces H6 animated in real rooms (the
neon, bubble chair, kettle, record player, Mr. Flops) are in no stress
layout yet.

A full recompose of the parity room costs about 0.95 M cycles (about
57 ms): 250k for the shell, 420k for the pieces, 63k for the checksums.
Running THUMB code from ROM costs about 400 cycles of loop and DMA setup
per sprite run, which dominates the busy cases. The defend crowd redraws
about 7k px of rects every frame through the LUT path.

The remaining levers, in order:

1. LZ or aligned runs in `furn_iso.c` (H4), so every run is a DMA.
2. Drawing a covered actor only once per page.
3. Having the house scene register its modal windows with
   `plat_room_ui_opaque` before `plat_room`, which removes the per-frame
   restore under a static modal.

## 6b. The tile mode: Mode 0 world + overlay canvas (G5)

Files: `src/canvas_int.h` (layout, state, contract between the files),
`src/canvas.c` (THUMB: frame policy, flip, conversion, the 2D calls' slow
path), `src/canvas_2d.c` (ARM in the IWRAM overlay's 2D group: the canvas
pixel loops), `src/ow_tiles.c` (THUMB: the world composites, the world
map), `src/ow_obj.c` (G6: the billboards in order, as OBJs, section
6c). `overworld.c` decides per frame; `main.c` (`video_flip`), `video*.c`,
`video_loops.s`, `postfx.c`, `obj.c`, `r3d.c` and `room.c` route through
it.

**What is shown.** A frame whose first drawing call is a full-screen
`plat_overworld()` may be shown in Mode 0:

* BG2 (priority 1) is the world. Every visible cell is a 16x16
  *composite*: what the Mode 4 renderer leaves in that cell's square
  before any billboard (its ground, or its block's top rows and front face
  with the contact line, then the lifted top of a raised cell below it).
  A composite depends only on the cell, the cell below, the daylight
  level, the night / tint state and the frame of animated textures, and it
  is made from the same `lit_cached()` tiles as Mode 4, so it is the same
  bytes. 36 composites (4 tiles each) are cached in VRAM, keyed by the two
  cells' raw 8 bytes, the light / tint state and an animated-texture
  epoch; a slot the screen shows is never rewritten. The world map pass is
  skipped when the visible cells, the scroll origin and the key state hash
  to last frame's 64-bit signature. Scrolling is BG2HOFS/VOFS (the 2-pixel
  horizontal step of Mode 4 is kept).
* BG0 (priority 0) is the canvas: every 2D call after the world
  (billboards with their shadows, `owfx` particles, the HUD, dialogue,
  toasts) in 8bpp tiles, colour 0 transparent. The palette has no
  colourmap or tint entry that maps a colour to 0, and colour 0 equals
  `PAL_BLACK`, so transparency is exact. Billboards are drawn in Mode 4
  order; the raised cells that Mode 4 paints over a billboard later (the
  rows below its feet) are clipped out of it, using a lift grid of the
  visible cells. Shadows and `plat_shade_rect` read the world pixel under
  a transparent canvas pixel.
* OBJs (squash actors, title figures) stay above everything, as in Mode 4.
  Since G6 the billboards are OBJs too, between the two BGs (section 6c).
  A shake moves BG0 and BG2 by their offsets. Window 0 cuts out what an
  affine Mode 4 page would leave as backdrop. `plat_post_blend` applies
  brightness changes to the backdrop in both display modes and includes
  BG0 in tile mode. The engine test covers the flash, fade and reset.

**VRAM.** Both BGs use charblock 0. `0x0000` SB 0 (canvas map), `0x0800`
SB 1 (world map), `0x1000` the composites, `0x3400` the canvas pool (392
tiles; pool tile 0 is all zero), up to `0x9600`. The raycaster's colormap
rows in the two 2.5 KB gaps (`0x9600`, `0x13600`) are never touched (it
caches them). The frame being built draws its canvas *dense* into page 1's
bytes: screen tile `t` at `0x0600A000 + 64 t`, zeroed on first touch.

**Frame kinds** (`cv.mode`):

| screen shows | this frame | how it ends |
|---|---|---|
| a tile frame | dense canvas in page 1's bytes, world composites in free slots | the used tiles are planned into the pool (identical tiles shared when they would not fit) and copied in the vblank with the two maps; if they still do not fit, or the frame zooms (`plat_post_scale`), page 1 is converted in place into a Mode 4 page (each 1,920-byte band of 30 tiles holds exactly the bytes of its 8 screen rows), and the rest of the frame is Mode 4 |
| Mode 4 page 1 | sparse canvas straight into the pool (page 0 is not shown) | shown as tiles; a pool overflow drops the frame (not presented, like a catch-up tick) |
| Mode 4 page 0, or not eligible | Mode 4, as before G5 | |

Anything that needs a bitmap page during a tile frame (`plat_view3d`,
`plat_room`, a second `plat_overworld`, a call covering half the screen
or more: the pause panel, a fade, a flash) first leaves the canvas the
same way (a dense frame converts, a sparse frame is dropped). Every path
draws the same pixels: the speed tour's frame parity (below) holds on
every scene with tiles on and off.

**Routing.** `gba_nodraw` keeps its meaning (1 = a skipped tick, the only
value `plat_draw_skipped()` reports) and gains three values: 4 = nothing
drawn yet this frame (set by `plat_begin_frame`), 2 = a tile frame, 3 = a
Mode 4 frame that measures the canvas estimate. Every 2D entry point's
fast path tests `gba_nodraw == 0` as before; the others take `vid_route()`
(`canvas.c`). `plat_rect` in a tile frame goes straight from the asm entry
to an ARM fill in the 2D group.

**The flip.** The canvas copy has to happen inside one vblank (lines
160..227); a frame that arrives late in a vblank, or after it (the VBlank
IRQ's mixer can take most of one), waits for the next vblank
(`cv_vblank_lines()`), or the top rows of the next picture would show the
previous canvas.

**When it is used.** A canvas tile costs more than the same pixels drawn
into a Mode 4 page (tile addressing, read-modify-writes, the plan and the
vblank copy), while the world saves a fixed ~11 ms. Measured on the tour:
hahaland (321 canvas tiles) 48.0 ms tiled against 43.8 ms in Mode 4,
hellvile (~200 tiles) 35.0 against 38.6. So a tile frame with more than
250 canvas tiles hands the next frames to Mode 4 (`CV_TILES_WIN`), and an
entry from Mode 4 needs the last Mode 4 frame's estimate (the tiles its 2D
calls and billboards covered, measured every 16 frames, not on every
frame: measuring takes every 2D call through the slow path) to fit the
pool and to undercut the estimate that sent it to Mode 4 by 10%, with a
backoff that doubles on each failed attempt. Measured on the G5 tour:
hellvile 204 tile frames of 208, park 141, the map walk 108; hahaland,
invaded, the story map with dialogue and the pause stay in Mode 4 (1 tile
frame, 1 conversion and no drop in the whole tour).

**After G2** (Mode 4 sprites, ground and blocks much cheaper; the canvas
still draws billboards per pixel) a tile frame loses on every map of the
tour: hellvile 35.0 ms tiled against 24.1 ms in Mode 4, park 31.4 (mixed)
against 27.0, the map walk 29.2 against 28.4. So `CV_TILES_WIN` is now 64
canvas tiles (about a HUD's worth), the entry also requires the Mode 4
estimate to be at or under it, and an estimate above it is measured again
only every 64 frames (`CV_REMEASURE_FAR`; measuring every 16 cost the
story map 0.5 fps). The tour now shows no tile frame (counted with a
temporary log line); every tour scene runs within 0.1 ms of a `TILES=0`
ROM. G6 (billboards as OBJs) measured again and kept the window (section
6c); the tile path's exactness is checked with the window forced open.

**Text.** Every text path reads glyphs through `vid_glyph_rows()`
(`video_int.h`), today the core font transposed at boot. That is the hook
for L4's per-language glyph pages: mapping a character to its language's
page there changes both display modes at once.

**Memory.** EWRAM unchanged: the tile metadata (`CvMeta`: the two map
shadows, the composite keys and hash, the copy runs, the dedupe table, the
lift grid, the animated-texture table; asserted <= 8,576 B) lives in the
lower half of the overworld's arena region, and the lit-tile cache keeps
the upper half while tiles are on (`cache_fit`). IWRAM: `cv` (212 B of
`.iwram_bss`), 228 B more resident code (routing), the 2D group 8,224 B.

Measured (libmgba, `make test-speed SPEED_BASE=` with `f010771`'s log of
the G5 tour script; the tour gained the map walk, RIGHT + DOWN held on
the park visit): all 16 scenes frame-exact (30 frames each); hellvile
37.7 -> 34.6 ms (22.7 -> 23.3 fps), every other scene within 1 ms of the
base. The plan's gates (hahaland >= 25 fps,
STORY 110 >= 25, hellvile and park >= 30) are not met: with billboards
still drawn by the CPU, the canvas costs about what the world saves. They
need G6 (billboards as hardware sprites: 24 ms of hahaland's frame) and
G7 (retained HUD panels).

## 6c. Overworld billboards as hardware sprites (G6)

File: `src/ow_obj.c` (THUMB, with its per-pixel loops in the 2D group);
`obj.c` hands it OAM entries 16..127 and the free parts of OBJ VRAM;
`canvas.c` / `video.c` call it where a tile frame leaves the canvas or
shades it. Mode 4 frames are unchanged.

**What is shown.** In a tile frame every billboard becomes one or more
8bpp OBJs of priority 1: above the world (BG2, priority 1), below the
canvas (BG0, priority 0). Pieces are 8..64 px (a 46x49 sprite is a 32 + 16
by 32 + 32 grid), so images up to 255 px work. Among themselves they keep
the Mode 4 order: the billboard drawn last gets the lowest OAM entry. A
piece's tiles hold the final screen pixels: the texels through
`doomo_colormap[level]`, translucency as the Mode 4 checker, the night /
view tint dither at the screen pixel (the dither phase `(x & 3, y & 3)` is
part of the key, so the pixels are Mode 4's exactly; sprite-anchored
dither is allowed by DECISIONS but not used yet, see below), and the raised
cells that Mode 4 paints over the sprite later (the rows below its feet)
cleared from the tiles. The shadow blobs stay in the canvas (they darken
the canvas, an earlier billboard's OBJ pixel or the world, and stay
transparent where a later billboard's OBJ is opaque), so does every
billboard that gets no OBJ (OAM entries, VRAM or the per-line OBJ cycle
budget ran out, or over 255 px), together with every later billboard
whose box meets one of those. A shake hides OBJs outside window 0 when a
billboard piece crosses the screen edge (the billboards move with the
picture).

**VRAM.** OBJ VRAM `0x06014000..0x06018000`: 256 tiles (the dense canvas
holds the rest of the Mode 0 OBJ area). Squash slot k owns its 4 KB region
while in use, the title figures regions 2 and 3; billboards allocate blocks
from the top of what is left. A block is one image under one key (image,
scale, flip, light level, dither phase and tint state, checker parity,
occlusion mask), uploaded when the key is new and kept LRU; the tiles the
screen shows are never rewritten (a bitmap of them is kept from the flip
on), and a squash slot that needs its region while a billboard there is
still on screen draws unsquashed for that frame.

**Leaving the canvas.** `cv_to_m4` (a pause panel, a fade, 3D, a zoom)
first draws every OBJ billboard into the canvas under its pixels, back to
front, so the conversion to Mode 4 keeps every pixel; `plat_shade_rect`
does the same for the billboards under the rect (and the later ones
meeting them) before it shades. `cv_read_px` (squash checksums) sees them.

**Memory.** The block table (32 blocks), the frame's billboards (64) and
the unit bitmap (1,700 B) live in the IWRAM overlay slot's bytes past the
2D group: scratch that exists while the 2D group is in (every tile frame
loads it); a load of the 3D group wipes it, which `iwram_ovl_loads()`
detects (the table is rebuilt; OBJ VRAM was the 3D view's anyway).
`gba.ld` asserts that the slot keeps 1,712 B past the 2D group: a 2D group
that grows into them must shrink the tables first. The OAM entries are
built at the flip into a 896 B buffer on `video_flip`'s stack and DMA'd in
its vblank (OAM keeps them until the next flip). EWRAM: 56 B less free
(the shown-tile bitmap and the state; 12,952 B free, the H11 gate of
12,352 B holds).

**Place keys.** Each block also keeps its last *place key* (a hash of
the image, the billboard's world position, map row, light, scale, flags,
dither phase, tint state and the frame's lift grid): a billboard that has
not moved finds its block by one word and skips the occlusion mask and
the content key.

**Policy and measurements.** Measured first on G5's tree (`3706744`, Mode
4 billboards still per pixel), with `CV_TILES_WIN` raised to 360: all 16
tour scenes frame-exact against that merge base; work per drawn tick
hahaland 52.4 -> 37.0 ms (17.1 -> 20.2 fps), hellvile 34.6 -> 25.3 (23.3 ->
29.4), park 37.7 -> 30.7 (22.1 -> 25.7), the map walk 37.6 -> 30.9, the
story map with dialogue 55.5 -> 50.4 (15.0 -> 17.5); invaded stayed in Mode
4. Then G2 landed (Mode 4 billboards, ground and blocks much cheaper) and
on its tree (`65209c0`) the tile frames with OBJ billboards still lose,
measured with the window forced to 360 (frame-exact there too): hahaland
35.6 ms tiled against 34.7 in Mode 4 (21.2 against 26.1 drawn fps: a tile
frame also waits for a vblank its copy fits in), hellvile 25.9 / 24.1, park
31.9 / 27.0, the map walk 32.2 / 28.4, the story map with dialogue 51.7 /
37.8. So the window stays at G2's 64 tiles and the tour shows Mode 4 frames
only, at the base's numbers (all 16 scenes frame-exact against `65209c0`,
every scene within 0.1 ms); so do the synced story scenes (STORY 155, 154
and the P0 opening: identical frames and fps). The Mode 4 estimate now
counts only the billboards' shadows (their OBJs take no canvas tiles).

What a tile frame of hahaland still pays (profile, forced tiles): the world
pass `ow_tiles_world` ~10% (every visible cell is re-keyed when an
animated texture changes frame), the canvas HUD and text ~17% (G7's
retained panels), the shadow rows ~10% with their reads, the billboard
bookkeeping and OAM ~15%, and the copy's vblank alignment. Those, not the
billboards, decide the window now; G7 should measure again and raise it.
(G7 kept it: its panels are kept in Mode 4 frames only, section 4b; a
tile frame still draws its HUD into the canvas every frame.)
Invaded cannot be tiled exactly: its 47 tinted billboards each need a
block under screen-anchored dither and overflow the 16 KB (15 spill, the
frame converts); the sprite-anchored dither DECISIONS allows (one block
per image, the native reference changed the same way) is the way there.

---------------------------------------------------------------------------

## 7. Audio

* `plat_tone(ch, hz, vol, wave)` uses the PSG: channels 0/1 are the
  square channels (duty 12.5 / 25 / 50 % from `WAVE_PULSE*`; `WAVE_SAW`
  sweeps the width 12.5 > 25 > 50 > 25 % at 120 Hz from the music IRQ,
  low byte of the width register only, `GBA_SAW_PWM 0` = a flat 25 %),
  channel 2 the wave channel (32-step triangle / saw / square tables,
  double-buffered wave RAM banks; volume 1..15 = the smallest hardware
  level of 100/75/50/25 % that is loud enough times a copy of the table
  scaled around the middle of the 4-bit range, so 15 steps and no DC
  jump), channel 3 noise (`WAVE_NOISE` = 15-bit LFSR, other waves the
  7-bit periodic mode). Pitch registers use the nearest step. Round 2
  (240 Hz music IRQ, switches `GBA_VIBRATO` / `GBA_PLUCK`): the lead
  (square 1) gets a 6 Hz, ~23 cent vibrato once a note has been held
  100 ms (divisor scaled in Q8, no divide, frequency written without the
  trigger bit); the wave channel's triangle starts as the saw and moves
  to the triangle over 133 ms (the idle bank is rewritten and swapped at
  60 Hz) for a plucked bass attack. Every wave table (each waveform at
  each volume, and the 8 pluck steps) is precomputed by
  `gba/tools/wave_tables.py` into `audio.c` (3.2 KB of ROM), so loading
  one is four word writes; `--check` fails when the block is stale. A channel
  is only restarted when its volume or waveform changes, so sliding
  pitches and sweeping drums do not click or tick.
* `plat_sample(sfx, vol)`: the PCM from `audio_sfx_pcm()` is mixed by
  software into DirectSound A at 10512 Hz (timer 0 reload 65536 - 1596,
  176 samples per frame). 4 voices with 20.12 fixed-point resampling from the
  sample's own rate; the oldest voice is stolen when all are busy. DMA 1
  streams a 2 x 176-byte ring into FIFO A and is restarted at its start
  every other vblank; each VBlank IRQ mixes the half that just finished
  (`irq.iwram.c`). The loop is ARM (`mix.s`, December 29): it adds two
  samples in one word, four at a time, and tests for clipping once per
  four. `--check-mix` compares every byte with a plain mixer.
* `SOUNDCNT`: PSG and DirectSound at full volume on both sides, bias
  0x200.

The engine-test ROM plays DirectSound samples on ticks 1-8 and all four
PSG channels on ticks 10-18; `enginetest.txt` checks both windows with
`expect-audio`.

---------------------------------------------------------------------------

## 8. Saves (128 KB flash)

`src/save_flash.c` (logic, THUMB) and `src/flash_ram.c` (chip access,
ARM, interrupts off while the chip is in command mode). The chip routines
must not run from ROM (the cartridge bus is busy with the flash commands),
but since G0 they no longer sit in IWRAM for good: they are one position
independent ARM block in ROM (`.text.flashram`, `__flash_ram_start` ..
`__flash_ram_end`, 1,092 B; `gba.ld` asserts <= 1,152 B), and every
`plat_save_*` entry point copies it onto its own stack (`FL_RUN`, a
0.07 ms DMA) and calls the copy (`FL()`, `flash_int.h`). That gave the
main stack its 1,092 B back (6,320 -> 7,412 B); a save's stack high-water
is 2,520 B (1,568 B without a save). Saves are byte-identical and as fast
as before (`test-coresave`: the 58.6 KB save 7,696 ms in the emulator,
both builds).

* Detection: switch bank 1 then bank 0 (makes emulators upgrade to the
  128 KB chip), enter ID mode (`AA/55/90`), read manufacturer/device:
  `09C2` Macronix MX29L010 (128 KB), `1362` Sanyo LE26FV10N1TS (128 KB),
  `1CC2` Macronix MX29L512, `1B32` Panasonic MN63F805MNP, `D4BF` SST
  39VF512, `3D1F` Atmel AT29LV512 (64 KB chips; Atmel uses 128-byte page
  programming).
* Layout: slot 0 (story, <= 40 KB) at `0x00000`, slot 1 (free play,
  <= 88 KB) at `0x0A000` (crosses the bank boundary at 64 KB; banks are
  switched with command `B0`). Each slot ends with a 12-byte trailer
  `"DMSV"`, size, ~size, written last.
* Write: erase the trailer's sector first (an interrupted write reads as
  "no save"), erase only the 4 KB sectors that are not already blank,
  program byte by byte (skipping `0xFF`), verify every sector, then write
  the trailer. Sector erase and byte program poll for completion with a
  timeout; Macronix chips get the extra reset command after a timeout.
* `plat_save_read` copies `min(size, cap)` bytes and reports the copied
  size; `plat_save_erase` erases the trailer sector (the slot reads as
  empty).
* **Streaming** (platform.h): `plat_save_scratch()` hands the core the
  arena above the scene scratch's claim (section 3: 14.7 KB beside the
  largest 12 KB claim, 26.4 KB with none; it claims the arena from the
  renderer caches), less than a slot, so no RAM copy of a save ever
  exists. `save_game()` sizes and
  checksums the save in a first encode pass, then streams the same bytes:
  `plat_save_stream_begin(slot, size)` erases the trailer sector,
  `plat_save_stream_write()` erases each 4 KB sector when the stream
  enters it and programs (and verifies) the bytes as they arrive, and
  `plat_save_stream_end(1)` writes the trailer - the same steps and the
  same bytes on the chip as `plat_save_write`. Loads read through
  `plat_save_read_at()` (random access, so a window refill costs only the
  flash read). `make -C gba test-coresave` saves and reloads the codec's
  worst case (1000 random custom citizens, 58.6 KB, slot 1 across the
  bank boundary) and a story island, across two harness runs. Since GBA-500
  the worst case is 500 random custom citizens and 1,024 edges, 31,076 B, and
  it fits the story slot too; `make -C gba test-oldsave` loads a flash file
  the ROM wrote with 1,000 residents (section 3, "500 residents (GBA-500)").

### Options volume (Refresh, `make -C gba test-optvol`)

The GBA keeps no machine config record (no `PLATF_CONFIG`: language,
volumes and the other machine-wide options ride in the save's `OPT2`
chunk), so the owner's freeze (the PS1 read and rewrote its memory card
file on every volume step) never reached the flash here. The core now
writes the record once, when the scene where it changed is left
(`opt_config_flush`); on the GBA that is a no-op. `harness/scripts/
options_volume.txt` changes the music volume 10 times on the Options'
Quick page and gates the worst presented frame (`expect-gap 51`: 3
vblanks are 50.2 ms): 2 vblanks (33.5 ms) for all 130 frames, before and
after; no flash write. Leaving the Options, the title's own re-entry
takes one 218 ms frame (unchanged).

---------------------------------------------------------------------------

## 9. Test harness (`gba/harness`)

`build/harness` is a headless mGBA (libmgba 0.10) runner:

```sh
gba/build/harness ROM.gba [--script FILE] [--shots DIR] [--save FILE]
                  [--frames N] [--scale S] [--fail-on-stub] [--quiet]
                  [--nm NMFILE]
```

* Prints the ROM's debug log (`plat_log`) to stdout.
* With `HARNESS_VHASH_SHOTS=1` in the environment, `vhash-seq` also writes
  every hashed frame as `SHOTS/vh_TICK.png` (G5): two ROMs' frames of a
  failing parity window can then be compared pixel by pixel.
* Script format = the core native runner's: `wait N` (logic ticks, read
  from the mailbox, so scripts behave the same however fast the ROM
  renders), `press BTN..`, `hold BTN.. N`, `shot NAME`, `log TEXT`,
  `expect-log TEXT`, `expect-scene NAME`, `type` (warning only), plus GBA
  extensions `down`/`release`, `frames N` (raw video frames), `fps
  [LABEL]`, `audio-reset` / `audio` / `expect-audio MIN`, `profile N
  [FUNC]`, `vhash`, `vhash-seq`, `sync` (below), `latency BTN [MAX]
  [LABEL]` (M0: press BTN and count the video frames until the output
  first differs from a replay of the same frames without the press, taken
  from a save state; fails if nothing changes within MAX frames). The LABEL of `fps` /
  `expect-fps`, `vhash` and `vhash-seq`, and the TEXT of `log`, are the
  whole rest of the line (before G1 only the first word was printed).
* Profile names (SP1, T1): `--nm build/doomogachi.nm` also reads `build/doomogachi.ovl` when it is there (written
  with the `.nm` by every profile target: each IWRAM overlay symbol's address, `.ovl_*` section and name). A PC in
  the overlay slot is then charged to the loaded group's function (the ROM's `ovl_cur`), not to whichever group's
  symbol nm sorted last at that address; the profile prints "names N overlay symbols by the loaded group".
* Frame hashes (G1): `vhash [LABEL]` prints the FNV-1a of the frame mGBA
  put out (240x160 as BGR555, after BG / OBJ composition, blending and
  the affine scale), so it means the same in any display mode;
  `vhash-seq N [LABEL]` hashes the frames of the next N logic ticks (the
  ROM draws every tick meanwhile: mailbox `draw_all`, no catch-up ticks)
  and prints a sequence digest plus `TICK:HASH` per frame, TICK being the
  tick that drew it. `tools/speedtable.py --compare` matches two logs
  tick by tick (section 4, "Speed pass 4"). Only `vhash-seq` compares
  across ROMs: `vhash` hashes the last frame presented, which depends on
  the ROM's speed (catch-up ticks).
* `sync on [TICK]|off` (G1, game ROM): tick-exact scripts. The game loop
  waits at its top while the mailbox's `hold_at` equals its tick count
  (`gba_harness_hold()`, `hcmd.c`, running posted commands meanwhile);
  every wait moves `hold_at` on and runs the CPU an event slice (under a
  scanline) at a time until the ROM holds again. Keys and commands then
  land on the same tick in every ROM however fast it draws; without
  `sync` a wait ends on a video frame and may overrun by a tick. The
  first hold is at absolute tick TICK (default: the next tick; an error
  if the ROM is already there), so a script whose unsynced boot wait
  overruns differently in two ROMs still reaches the same ticks (the
  speed tour: `wait 40`, `sync on 61`). In sync mode `shot` and `vhash`
  first finish the video frame (the ROM stays held), and `profile`
  releases the hold while it samples. A ROM from before G1 has no hold:
  `sync on` and `vhash-seq` refuse it.
* `tips on|off` (CL4): every run keeps the first-time tip cards off (the
  mailbox's `test_flags`, above); `tips on` lets them show, as the native
  runner's command does (docs/GAME_DESIGN.md 4.2).
* `vhash-seq N` fails the run unless each of the N ticks of its window
  presented exactly one frame; its summary line is `vhash-seq LABEL: N of
  N frames, ticks T0-T1, seq HASH`.
* `--no-fps-gates` (G1): `expect-fps` prints a missed floor ("under the
  floor MIN (gates off)") and goes on instead of failing; for running a
  newer tour script on an older ROM (`make -C gba test-speed
  SPEED_GATES=0`).
* `--save FILE` backs the 128 KB flash with FILE (created if missing),
  like a frontend's `.sav`, so persistence can be tested across runs.
* `profile N [FUNC]` steps N instructions and charges each one's emulated
  cycles (wait states, halts) to its function (needs `--nm` with
  `arm-none-eabi-nm -n` output); with FUNC it also lists that function's
  hottest addresses.
* Checks for a whole run. Each one fails the run when it finds something wrong:
  * `--check-tears`: a picture that changes while it is on screen.
  * `--require-vblank-flips`: a hashed frame whose page change was outside the VBlank.
  * `--check-cover` (needs `--nm`): a pixel that the 3D view left out and nothing covered.
  * `--check-panels` (needs `--nm`): a panel left in the page that is not the shown one.
  * `--check-mix` (needs `--nm`): a byte of mixed sound that a plain mixer would not give. It also fails when fewer than 100
    refreshes had sound.
* Fails (exit 1) on mGBA fatal/illegal-instruction errors, a hang (no
  logic tick for 20 s of emulated time; 60 s at boot), failed
  expectations, and with `--fail-on-stub` on `STUB:` log lines.
* Screenshots are PNG (own encoder, `png.c`), optionally scaled.
* House commands (H2, game ROM): `room-parity ARG [INDEX [xfail]]` hashes
  a parity frame (bits 12-19 of ARG: the golden line of a shell frame of
  `core/tests/room_shells.h`, 5 and up; otherwise the classic layout in
  view `ARG & 3`, night `ARG & 0x10`; path `(ARG >> 8) & 15`: 0 full, 1
  dirty rects, 2 UI restore) and compares it with line INDEX of
  `--golden FILE` (`core/tests/golden/room_ref.txt`). `xfail` marks a
  frame the GBA does not draw yet: a mismatch is printed, a match fails
  (so the mark is dropped once it passes); `room-test MODE`
  swaps the house test layouts into `SCENE_HOME` (0 off, 1 steady, 2
  cellar, 3 defend crowd); `expect-fps MIN [LABEL]` is `fps` that fails
  below MIN drawn frames a second.
* `opt ID VALUE` (SP8, game ROM): `opt_set(ID, VALUE)` through the mailbox
  (`GBA_HC_OPT` = 17); fails unless `opt_get` then reads VALUE (the native
  runner and the PS1 harness have the same command).
* `expect-logic MIN [LABEL]` (SP8): fails unless the window the last `fps`
  / `expect-fps` line measured ran at least MIN logic ticks a second (the
  game itself slowing down, which drawn fps alone does not show).
* `expect-2x2 X Y W H MIN MAX [LABEL]` (SP8): counts the 2x2 pixel blocks
  (even X, Y) of a rect of the output frame that are not one colour and
  fails unless the count is in MIN..MAX (a doubled half-resolution 3D view
  has none).

`make -C gba test`:

| target | what |
|--------|------|
| `test-et` | engine-test ROM, `scripts/enginetest.txt`: boot, division self-test, DirectSound + PSG audio, 16 screenshots (courtyard, blocks, path/tower, hall door, stairs, skylight look-up, step faces, mezzanine look-down, third person x2, low corridor, hell room sprites, hell third person x2, overworld x2), frame-rate log lines |
| `test-save` | engine-test ROM twice with the same `--save` file and SELECT held at boot: first run "no previous data / write ok", second run "persisted ok" (both 30 KB slots verified byte for byte, slot 1 erased and rewritten) |
| `test-game` | game ROM, `scripts/smoke.txt`: boot, title, START, menu presses, screenshots in `build/shots/game` |
| `test-coresave` | game ROM, `scripts/coresave1.txt` then `coresave2.txt` with the same `--save` file: the core's streamed saves (worst-case island in slot 1, a too-big save refused in slot 0, a story island in slot 0), loads checked by town CRC, then persistence across a reboot |
| `test-home` | game ROM, `scripts/home.txt` (H2): `plat_room` parity with the room_ref golden on every path (15 classic frames, 15 shell-frame checks, 12 roof checks and 8 open-kind checks (H5: lip, backdrop, front-edge fences); since H2 every line required, none `xfail`), then `SCENE_HOME` fps gates (section 6a), a profile, and (S2-11) every golden line again as a view turn built over several ticks (`room-parity` path 3) as a shell change with the tables kept (path 4) and as a one-input change with every cache kept (path 5), screenshots in `build/shots/home`; a second run, `scripts/home_turn.txt`, times the turns (`expect-fps` / `expect-gap`) |
| `test-ow` | game ROM, `scripts/owsprite.txt` (G2): 2,400 random sprites drawn by `ow_sprite` and by the G1 baseline's per-pixel blit (`src/owtest.c`, mailbox command `GBA_HC_OW_SPRITE_TEST` = 16, posted 150 cases at a time) must leave identical back buffers (section 6) |

`make -C gba test-speed` (G1, not part of `test`): game ROM,
`scripts/speed_tour.txt`: every target scene's fps with an `expect-fps`
floor, a shot and a 30-tick `vhash-seq`, in `sync on`; the log goes to
`build/speed_tour.log` (`SPEED_LOG=`), the shots to `build/shots/speed`,
and `tools/speedtable.py` prints the table. With `SPEED_BASE=LOG` (another
ROM's tour log, made with the same script) it also prints that ROM's fps
and fails unless every scene hashed the same ticks with identical frames;
`SPEED_SCRIPT=FILE` plays another tour script and `SPEED_GATES=0` only
reports the floors (the merge-base recipe, section 4, "Speed pass 4").

---------------------------------------------------------------------------

## 10. Engine-test ROM

`make -C gba engine-test` builds `ENGINE_TEST=1`: the ROM boots straight
into `enginetest_main()` (`gba/enginetest/`): a scripted first- and
third-person tour of a 32x24 showcase map (`et_map.c`: courtyard under
the sky with hedges, a house with a roof and door, a tower, crates, a
pond, a path; a hall with stairs to a mezzanine, a 4x4 skylight, candy
pillars, a lava pit, a lift, a door; a low tech corridor down into a dark
hell room with flesh pillars and a raised pentagram dais), props and
demons as billboards, then the overworld view of the same map, then the
core's Hell Breach maps if `map_load()` provides them. It logs
`ET phase: <name>` at each phase and `ET fps=.. r3d avg=..` every 2
seconds. The overworld view also swaps the IWRAM code overlay's 2D group
in and the next 3D map swaps the 3D group back (`ET ovl:` lines; section
3, G4).

`NOCORE=1` links only the core's palette/font/fixmath plus procedural
stand-ins (`enginetest/standalone/`), for renderer work while the core is
in flux.

---------------------------------------------------------------------------

## 11. Conventions for the core

* Doors: an open cell with `CELL_DOOR` and the door texture as its
  `ceil_tex`. Its ceiling comes from `map_ceil_z()` (the core animates it:
  down to the floor = closed); seen from a neighbouring cell, the face
  between the door cell's ceiling and the neighbour's ceiling (or, under
  the sky, the doorway's roof = the tallest neighbouring block) is drawn
  with that texture, so a closed door fills the doorway and an open one
  leaves a lintel.
* Lifts: `CELL_LIFT`, height from `map_floor_z`; `tag` = top height (used
  for the "tallest thing on the map" early-out under the sky).
* Blocks: `wall != 0` with `ceil_h > floor_h` are blocks of that height
  under the sky (walls otherwise).
* Keep big core tables `const` (ROM); every byte of `.bss` is EWRAM and
  EWRAM is nearly full (see the RAM table). Transient buffers belong on
  the stack or in a shared buffer; saves need none (the codec works in
  `plat_save_scratch()`, extension chunks are staged there too).
* Draw UI shapes with the `ui_*` primitives (spans, cached rect lists),
  never pixel by pixel: every `plat_rect` is a THUMB -> ARM call.

## 12. The mature ROM variant (E8)

`make -C gba MATURE_PACK=/path/pack.dmpk` builds `build/doomogachi_mature.gba` (objects in `obj-mature`, so it never
touches the stock ROM). `gba/src/packrom.c` `.incbin`s the pack into `.rodata` (4-aligned) and defines
`plat_pack_blob()`; `core/src/pack.c` then opens it in place.

- Build the pack with `tools/mpack/mpack.py build MANIFEST --out pack.dmpk` using `port gba`. The Makefile runs
  `mpack.py validate --port gba --gba-default-cap` first (4 MB; pack.c itself takes up to 8 MB).
- Stills are 240x160 and stored RAW: the GBA has no scratch to decode into, so they are shown straight from the cartridge.
  mpack refuses an LZ or wrong-size still for port gba. `mpack.py example --out x.dmpk --port gba` makes the SFW example.
- Cost: 0 B EWRAM / IWRAM; the ROM grows by the pack's size (the cartridge image is 32 MB either way).
- Not yet run in mgba with a real pack (no ARM toolchain in the session that wrote it).

### CR5a: GBA EWRAM room for the creator's LOOK pool

The creator plan (CREATOR_PLAN 4.2, CR5a) needs about 8.5 KB of EWRAM for the deep parts' `LOOK` pool and the prefs.
The island hub's recorded rect lists were the biggest block that is live in one scene only, so they moved into the
arena (bigbuf.c) and EWRAM free went from 1,788 to **15,444 B** (`make -C gba sizes`: `.bss` 259,460 -> 245,804).
The 4 KB GBA-only look pool is not needed first; the CR5 package can place the `LOOK` pool in `.bss` (or in the
arena) and still keep more than 6 KB free.

* Where: the top 13,720 B of the arena (`gba_arena + 26,992 - 13,720`). That is above the scene scratch even when
  a scene claims all 12,288 B (asserted in `bigbuf.c`: `DOOMO_SCENE_SCRATCH + FP_ISLAND_SCRATCH_GBA <=
  GBA_ARENA_SIZE`), and it overlaps the billboard list and the raycaster / overworld / house regions, which the 2D
  island hub does not use. The hub's own scratch (`IslScratch`, about 12 KB) sits below it.
* How: the core already had a hook for a platform that lends scene scratch (`plat_scene_scratch`, SP3: the PS1's
  overlay slot tail). The GBA now implements it: it claims the arena as the new owner `GBA_BIG_BY_ISL` and returns
  the generation `gba_big_epoch`. Whoever else takes the arena (the raycaster, the overworld, the house, a save's
  stream, a new scratch claim) changes the epoch, and `lr_bind()` starts the lists over (they are recorded again in
  one frame; same rects). The caps are the old `.bss` caps (`LRS_*` equal `LR_*` on the GBA), so what is recorded,
  overflowed and replayed is the same as before. `dv_tmp` joined the block on the GBA (a pointer and a cap now).
* Rule for new arena writers: the island lists are only noticed as stale through `gba_big_epoch`. Any new code that writes the arena (or a billboard user without its own scene scratch claim) must call `gba_big_claim` (or claim a scene scratch) first. Today the overworld and combat billboard writers are safe because their scenes own a scratch claim, and the island re-claims its own on return.
* Cost: one re-record after a save, and after any visit of the raycaster / overworld / house. An island autosave
  (day change) re-records the lists in the next hub frame.
* Proof (libmgba, `4c0f369` against the branch, evidence in the CR5a run's scratch directory): speed tour fps
  identical on all scenes but the Town Hall menu (see next point), `profile-all` shows no fps loss (island hub 30.0 /
  14.6 ms avg, Town Hall menu 29.0 / 38.0 ms in both; the combat rows moved by timing noise only, they do not touch
  these lists); island hub `vhash-seq` 94cd2df9 before and after; the island hub shot byte-identical. The Town Hall
  menu's `vhash-seq` moved 9fe9806d -> 9b8d7163 (drawn fps 26.2 -> 25.5, avg work +0.3 ms): the screenshot differs
  only inside the menu's portrait box (x 17..55, y 79..133: the citizen's eye / blink phase); the map around it is
  byte-identical. The baseline with autosave off (`opt 10 0` after `expect-scene ISLAND`) gives the same 9b8d7163 /
  94cd2df9 as the branch (with autosave on or off), so the frames of the lists are the same and the 9fe9806d window
  is the baseline's autosave hitch moving the portrait's animation phase by a tick. Not isolated further (the
  branch's menu window does not show that shift); the Town Hall menu is bound by the portrait (X1), not by the lists.
* Test: the engine test's boot check `ET arena ok` (`gba/enginetest/et_arena.c`, run by `make -C gba test-et`): the
  region's address and alignment beside a 12 KB claim, a stable generation, a new one after the autopilot's /
  raycaster claim and after a save's stream, refusal of a block bigger than the arena. It fails on the old code (the
  weak default returns no scratch).

### Library, cooking result and exorcism at 30 (2026-12-26)

| Screen (libmgba, drawn fps; work per frame) | Before | After |
|---|---:|---:|
| Library, moving along the shelf | 23.9 (38.8 ms) | 29.6 (29.5 ms) |
| Library, the lobby at rest | 28.0 (33.8 ms) | 29.7 (27.6 ms) |
| Cooking, the result card | 25.1 (35.6 ms) | 30.0 (30.9 ms, never over 32.1) |
| Exorcism, the true name (two seeds) | 26.2 / 26.5 (34.8 ms) | 29.7 / 30.0 (25 ms) |
| Exorcism, a cast out's result | 20.0 (39.3 ms) | 29.0 (22.5 ms) |

The other exorcism phases read the same or a little better; prayer stays the slowest (29.0 to 29.5 fps, 30.8 ms).
A cast out still drops a few frames in its first second, while the church changes colour (up to 43 ms), and the tick a
phase starts is still slow (up to 58 ms in the verdict's window).

What changed:

* **Library.** The eight books and the two little shelves are stamps from the ROM (`DOOMO_BACKDROP_LIBRARY`, 98 small
  pictures). They were about 250 small rectangles a frame. The same pixels.
* **Cooking result.** The turning rays reach three rows under the PERFECT ring, so the ring was drawn again on every
  frame, and the speech bubble that touched it too. The ring is a stamp now (`KV_GRADE`, the English word; a translated
  word is drawn as before), its two sparkles are layers of their own, and the ring's box ends where the bubble starts.
* **The kept stage** (`backdrop.h`) learned three things, for every scene that uses it:
  * `stage_solid`: a layer says which box it paints opaque. What a layer below it changes under that box is not
    redrawn. A mote behind a window costs nothing.
  * `stage_clip_open` / `plat_clip_list`: a layer that is cut to several pieces is drawn once through all of them, not
    once a piece. A piece used to cost 1 to 2 ms whatever its size, because the drawing code ran again for each.
  * `StageLitter`: small things strewn over the finished frame (confetti). The pixels under them are kept and put back,
    so no layer is redrawn for them.
* **Exorcism.** The aura is a layer apart from the host's frame. The clue window, its glint, each name, the cursor and
  the speech bubble are clippable layers. The confetti falls over the text now, not behind it (on every console).

`plat_checker` and text honour `plat_clip` faster and exactly; `make -C gba test` runs `test-library-cook-speed`, and the
floors in `exorcism_fps.txt` went up (true name 22 -> 28, cast out 17 -> 27, prayer 25 -> 27).
EWRAM: 808 bytes free (16 fewer). Main stack: 6,192 bytes, as before.
