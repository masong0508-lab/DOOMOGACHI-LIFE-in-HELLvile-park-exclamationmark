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
* PS2: the GS renderer is its own stream; it reads the same scene description in `park_view.c`.
