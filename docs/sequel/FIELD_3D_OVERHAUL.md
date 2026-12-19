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
