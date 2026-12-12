# A turn of the wheel

**BOREagotchi TIME! in HELLVILE PARK** and **Universe’s Hoof**

[Both games on all four consoles](BOREagotchi-and-Universes-Hoof-d183721f.zip) · [PS2 only](PS2-BOREagotchi-and-Universes-Hoof-d183721f.zip) · [Watch the 66-second comparison](A-Turn-of-the-Wheel.mp4) · [Download the renderer checks](Renderer-checks-d183721f.zip)

## Find the mill

On PS2, start Universe’s Hoof with Cross. Take the field kit from home and walk to the south bank of the western pond. The wheel has brass pins on the rim. A splash and two little waves follow each paddle. Walk sideways to see the reflection bend around the reeds, then return during the evening cart run to see the loft window light up.

Use the D-pad or left stick to walk. Select opens the map. Circle opens the notebook. Start saves your walk. In Hellvile Park, press Cross to enter Story. Walk past the café and down to the pier to see how the camera and shadows follow your resident. Where the game shows A or B, use Cross or Circle respectively.

## Choose a build

| Platform | Open |
|---|---|
| PS2 | The ISO in the PS2 folder for 480i or the ISO inside its 480p folder for progressive scan. Both display modes share the same save format for each game. |
| GBA | The .gba cartridge |
| PlayStation | The .cue file with its matching .bin beside it |
| Dreamcast | The .cdi disc |

Each game archive contains a build manifest and checksums. Verification used emulators and host tests. Physical hardware remains untested.

## What changed

Both PS2 games keep the indexed image on the graphics chip and transfer the rows between the first and last visible changes. Hoof sent 25.3% fewer image bytes going from home to the market, 51.6% fewer near the mill and 61.7% fewer with the camera still at the pond. Hellvile’s town walk changed the full height of the picture, so its byte count stayed the same. The sprite renderer clips shadow and foreground separately before scaling.

On GBA, a shorter path for distant floor and ceiling spans saved 1.1% of cycles in that test. Bone Cathedral still draws 22.4 FPS in first person and 23.2 FPS in third. All 24 camera benchmarks retained their displayed frame rates to one decimal place. The renderer kit includes both CSVs, the PS2 recordings and a C99 replay checker.

[Source changes](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/compare/dae434b1...d183721f) · [Checksums](SHA256SUMS.txt)
