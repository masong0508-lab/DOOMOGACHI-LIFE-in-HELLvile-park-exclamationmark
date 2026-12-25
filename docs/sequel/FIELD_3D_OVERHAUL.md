# Hoof field: 3D overhaul plan (phase 1)

Owner's ask: make the 3D in Hoof look better and more advanced. Keep the cosy United Park
look and palette. Phase 1 is the shared software renderer (`sequel/slice/park_view.c`)
that every port draws. A PS2 hardware (GS) renderer is a separate stream in `ps2/**`.

## Survey (GBA, December 19, 2026)

Contact sheet: `/tmp/claude-0/s/714817622532/scratchpad/field3d/sheet-before.png`
(home, avenue, bandstand, market, lab, basin, west rim, east soil, woodland, three ponds,
the lobby, Gate Dash, Firefly Rush and Star Catch).

What looks weak:
* Open grass is one flat colour from the feet to the horizon (basin, pond, meadow shots).
  It gives no sense of depth or material.
* The near and far colour banks switch at one depth. The switch reads as a hard line.
* The sky is two flat bands. Nothing moves in it.
* Trees and props float: no shadow under trees.
* The Firefly Rush meadow is one flat teal.

## Frame cost now (GBA, 20 district-walk legs, Riley and Jules)

Frame work is 21–27.7 ms a leg (avenue near home is heaviest). Some avenue frames already
reach 33.5 ms. The budget is 33.3 ms for 30 fps. Profile at home: `fill_band` 17%,
`hoof_park_view` 7%, `terrain` 6%, `plat_clear` 5%, HUD text 5%.
So every shared upgrade must cost well under 1 ms on the avenue.

## Ranked upgrades

| Rank | Upgrade | Look gain | GBA cost | Where |
|---|---|---|---|---|
| 1 | Ground rows graded by depth: mown stripes fixed to the world, dithered haze to the horizon | Large: every open view gains depth and material | One word fill per field row (~0.3 ms) | Shared |
| 2 | Sky: dithered gradient in the baked ridge, drifting cloud puffs | Medium: lively sky | Bake once; a few rects a frame | Shared |
| 3 | Tree contact shadows (soft dark patch) | Medium: trees sit on the ground | One hexagon per near tree | Shared |
| 4 | Dithered blend between the near and far colour banks | Medium: removes the hard line | Free on GBA (word pattern); extra checker on other ports | Shared |
| 5 | Dusk meadow graded the same way as day | Medium for Firefly Rush | Same as 1 | Shared |
| 6 | Base shading on walls (contact darkening) | Small | One checker per facade | Shared |
| 7 | Camera easing and walk bob | Medium feel | Small, but changes test hashes | Shared, later |
| 8 | PS1 GPU path: gouraud ground and sky, textured grass | Large on PS1 | GPU only | Phase 2 |
| 9 | Dreamcast PVR path: 640x480, filtered textures, fog table | Large on Dreamcast | GPU only | Phase 2 |
| 10 | PS2 GS renderer | Large on PS2 | GPU only | Started by its own stream |

Order: 1, 2, 3, then 4–6 if the avenue still has headroom.

## Built in phase 1 (GBA measurements, 20 district-walk legs)

| Step | Look | Mean frame work | Memory |
|---|---|---|---|
| Before | flat lawn, two-band sky | 25.04 ms | — |
| Lawn by depth | Mown stripes fixed to the world, dithered haze into the far bank, also at dusk | 25.36 ms (+0.32) | 4 bytes IWRAM |
| Sky and shadows | Dithered sky gradient (baked), three parallax cloud puffs, hedge shadows on the lawn, pond-tree contact shadows | 25.80 ms (+0.44) | none |

Every leg still draws 30.0 fps. The heaviest leg (home to bandstand) averages 29.6 ms.
Single spike frames reach 34.4 ms (33.5 ms before); they do not drop the drawn rate.

Lessons:
* On GBA a two-colour dithered row costs the same as a plain row, because the fill writes
  whole words. Dithering is the cheapest way to add tone on this renderer.
* A DMA fill must read its source word from IWRAM. From EWRAM the same lawn cost 1.9 ms.
* Do not overwrite a full-page clear: the lawn replaces the clear of the field rows.
* Field frames must stay deterministic for a still view (the overview test compares two).
  Clouds therefore move with the camera, not with a clock.

On PS1, Dreamcast and PS2 the lawn draws one rect and one `plat_checker` row per field row.
The PS2 host field test (`make -C ps2 test-hoof`) still matches all 1,330 frames.

Before and after sheets: `/tmp/claude-0/s/714817622532/scratchpad/field3d/sheet-before-after.png`.

## Next (phase 2 and the rest of the ranked list)

* Shared, if the avenue keeps headroom: dithered blend between the near and far colour banks;
  base darkening on walls; camera easing (needs test hash updates).
* PS1 GPU path: gouraud-shaded ground rows and sky, semi-transparent shadows, a small grass texture.
* Dreamcast PVR path: draw the scene at 640x480 with vertex colour, PVR fog table, filtered textures.
  Done 2026-12-20 as `DC_HOOF_FIELD=pvr` (`dc/hoof/f3_pvr.c` on the shared `sequel/slice/field3d/`): opaque,
  punch-through and translucent lists, mipmaps, per-pixel fog, drifting ripples; 30 ticks a second while
  walking on Flycast. Opt-in until seen on a console.
* PS2: the GS renderer is its own stream; it reads the same scene description in `park_view.c`.

## Round 2 (December 19, 2026)

| Step | Look | Mean frame work (20 walks) |
|---|---|---|
| Start of round 2 | phase 1 | 25.72 ms |
| Near/far band blend | Surfaces between 448 and 576 units dither both colour banks; the far land fades in | 26.33 ms (+0.6) |
| Wall feet and camera easing | Dithered darker band at the foot of the home, lab and market walls; the camera trails the walker and lands exactly on it | 26.43 ms (+0.1) |

Every walking leg still draws 30.0 fps; the heaviest leg (return to the bandstand) averages
29.4 ms. Park games: Gate Dash 28.5 ms, Firefly Rush 20.6 ms, Star Catch 26.1 ms, all 30.2 fps.
The full GBA journey passes (99 processes); every field window drew 30.0 fps.

How the band blend stays cheap on GBA: the solid fill keeps its own loop, and a separate
dithered fill runs only for surfaces in the blend band. A shared loop with a per-row swap
cost 1.1 ms. On the other ports the pair paint covers pixels where x+y is even, drawn one
`plat_checker` row at a time so ports with rect-relative and screen-relative checker phase agree.

The avenue now has about 4 ms of mean headroom on its heaviest leg and spike frames reach
35 ms (33.5 ms at the start), so further shared work should be near free.
Sheet: `/tmp/claude-0/s/714817622532/scratchpad/field3d/sheet-round2.png` (phase 1 | round 2).

## Camera controls (December 20, 2026)

Owner's ask: a controllable camera on the PlayStation ports of the sequel, and only two
views (raised and lower) on the handhelds. Controls: `sequel/slice/README.md`.

* Software field (`park_view.c`): the lower view is a 146-unit arm 54 up (PS2 lens: 162 and
  58) with the horizon 24 rows lower; the skyline strip moves down with the far edge of
  the land and the extra rows are open sky. The walker pose scales by the arm ratio. The
  horizon is now a variable: +0.1 ms on the GBA raised view.
* field3d (`f3_field.c`, PS2 and Dreamcast): `F3View` carries yaw, tilt and zoom. 0, 0, 0
  takes the old north-up code paths exactly. A turned lens uses camera rows (yaw, then
  pitch = elevation minus the chase elevation, so the walker keeps its place on screen),
  box supports for the frustum and box-inside tests, the horizontal distance ahead for the
  level-of-detail swaps, and a lens-to-walker segment test (feet and head) instead of the
  north-up occlusion rules. Billboards and tufts face the lens. The hills now have whole
  waves per turn (n / FOCAL a pixel) so an orbit wraps without a seam. Side woodland cards
  gained a crossing card and a south ring closes the view south.
* PS1 GTE field (`p3_*.c`): the same camera in integer maths, one GTE rotation a frame.
  The low tilt stops at 14 degrees (faces crossing the near plane are dropped). The side
  woodland cards stand at 45 degrees and a single object holds the south ring, because the
  world tables had no room for more objects.

Captures: `/tmp/claude-0/s/714817622532/scratchpad/camera/` (gba-raised-lower.png,
ps2-gs-orbit.png, ps2-gs-edges.png, dc-pvr-orbit.png, ps1-gte3d-orbit.png).

## Light, textures and hours (Dec 25)

The PS1 town's new look (December 24) came to the shared field, so the PS2 and the Dreamcast
both have it. No triangles were added to the static world.

- **Textures** (`f3_tex.c`). Grass, paving, road setts, boards, tiles, stone and leaves are
  128x128; the rest 64x64. A building texture's 0x80 now shows its paint at half brightness
  (`grey()`), so sunlit walls reach their real colour. An untextured solid gets the same gain in
  `light()`.
- **Light** (`light()`). A warm sun, a cool sky fill and a bounce from the lawn.
- **Hours** (`daylight()`). One table gives each hour's share of the baked day and dusk colours and
  the sky's three colours. The town clock blends between the keys. The result is one look-up table
  a channel, rebuilt only when the minute or the weather changes. At noon and at full dusk the
  colours are used as they are. Figures get a gentler version, so faces stay readable at night.
- **Weather.** Rain and mist grey the sky and dim the land.
- **Windows** (`f3_tex_evening()`). One glass texture with two pictures: sky by day, a lit room from
  evening on. It is sent again only when the evening starts or ends. The Dreamcast keeps two copies
  and works out its light table again. Shop fronts show whole bays.
- **Lamps.** A lamp that is hidden because it stands near the lens no longer leaves its glow behind.
- **PS2 mip levels** (`h3_gif.c`). Square textures have half sizes down to 8x8, blended by distance.
  The host GS (`ps2/tests/h3_soft_gs.c`) follows the same registers. Textures take 904 KiB of the
  1 MiB set aside for them.

Checks: `make -C ps2 test-hoof-gs` has 12 new views of hours and weather, runs its four towns side
by side, and now fails when a seeded town fails (a pipe hid that before). `make -C dc hoof-tour` has
six more views. In Flycast the frame's SH4 work rose 2 to 8 percent, and 14 percent while the sun
sets and both colour sets blend. The slowest view (slalom) peaks at 25.0 ms of 33.3 ms.
