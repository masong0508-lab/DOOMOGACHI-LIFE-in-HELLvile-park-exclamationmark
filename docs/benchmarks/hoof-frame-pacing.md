# Workshop and park frame pacing

## What changes while playing

The GBA workshop keeps taking input as portraits are drawn. The previous completed pose stays on screen while the painter works. On first entry the resident's walking sprite fills that space. The gallery starts with the selected tile, finishes one at a time and abandons the old page when the player changes pages or views. A full grid can take about a second to fill. You can pick a part before its thumbnail finishes.

PS2 and NTSC Dreamcast can draw a second view between simulation ticks. This now covers the three park events and jumping in place in addition to walking around the district. The renderer uses accepted positions and interpolates jump height after evaluating the jump curve. A caught star vanishes immediately. Pausing or finishing a round discards the intermediate view. The game still advances controls, collisions, scores and the countdown once per 30 Hz tick. The extra draw depends on the available refresh budget.

Changing only a name or voice preserves the cached walk cycle. When the outfit changes the renderer builds twelve frames and mirrors the four side poses after outlining. All sixteen poses keep their original dimensions. Neither game's save format changes.

## GBA comparison

These are mGBA measurements against `6effc00d` using the same saved player, held buttons and route in each ROM. The harness reports frames actually drawn separately from logic ticks. The clock uses a nominal 60 Hz video rate, so short runs can round slightly above 30 fps. Work time measures the cartridge's time within a frame.

| Controller replay | Drawn fps before | Drawn fps after | Mean work before → after | Peak work before → after |
| --- | ---: | ---: | ---: | ---: |
| Hold right on Species | 19.8 | 29.9 | 36.7 → 23.2 ms | 80.2 → 30.9 ms |
| Change gallery pages and views | 19.3 | 30.1 | 38.6 → 18.9 ms | 96.8 → 31.9 ms |
| Hold left with a face preview | 21.7 | 30.0 | 34.7 → 23.8 ms | 75.9 → 31.5 ms |
| Firefly Rush | 29.7 | 30.0 | 13.6 → 13.4 ms | 129.2 → 22.9 ms |
| Gate Dash | 30.0 | 30.0 | 20.5 → 20.5 ms | 29.6 → 29.9 ms |
| Star Catch | 30.0 | 30.0 | 22.0 → 22.0 ms | 26.4 → 26.7 ms |

The largest single improvement in the games comes from preparing both visible sky strips at load time. Changing to evening no longer builds the mountains during the opening tick. Frames already at the 30 Hz cap have little room to move, and the two other games showed a small peak variation.

## Regression coverage

- The cartridge journey in `sequel/slice/test_gba.py` holds Right for 160 ticks, alternates page and view seven times and holds Left for 144 ticks in the face view. It checks at least 28 drawn fps and 29 logic ticks per second using the standard household fixture. A separate check examines every cell of four completed grids.
- `make -C core unit` compares the interrupted preview painter against full renders of each species in the portrait, figure and four walking directions.
- `make -C sequel/slice test` checks extra draws, landing, pause, scoring, unchanged outfits and saves. The PS2 presentation tests exercise glyph clipping and the two controller icons at the game framebuffer sizes.
- These results cover emulator timing and software checks. Physical console timings remain unmeasured.
