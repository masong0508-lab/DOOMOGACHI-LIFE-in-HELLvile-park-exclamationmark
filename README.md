# Light and landmarks

[![The fountain in Hellvile Park and Riley outside the field station](Light-and-Landmarks.jpg)](https://raw.githubusercontent.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/downloads-dae434b1/Light-and-Landmarks.mp4)

[PS2 discs for both games](https://raw.githubusercontent.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/downloads-dae434b1/PS2-BOREagotchi-and-Universes-Hoof-dae434b1.zip) · [All four consoles](https://raw.githubusercontent.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/downloads-dae434b1/BOREagotchi-and-Universes-Hoof-dae434b1.zip) · [Comparison film](https://raw.githubusercontent.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/downloads-dae434b1/Light-and-Landmarks.mp4) · [Illustrated guide](https://raw.githubusercontent.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/downloads-dae434b1/Inside-the-Park.pdf)

## Where to start

**BOREagotchi TIME! in HELLVILE PARK**  
Choose Story and head for the café. Walk behind the corner of the building, then follow the street to the pier. On PS2 the town now has textured 3D terrain, raised roofs and depth-tested sprites. The camera follows you down to the water.

**Universe’s Hoof**  
In this playable field study, pack a kit at home. Stop at the bandstand on the way to the lab or walk along the south bank of the west pond to see the turning wheel on PS2. At home, open the notebook and press Up. Turn the resident with the shoulder buttons to compare an outfit in daylight and at dusk.

## Playing on PS2

Open the ISO in the PS2 folder for 480i or the one inside the 480p folder for progressive scan. In Hellvile Park, A means Cross and B means Circle. Press Start twice in Story to save. In Hoof, Cross handles nearby activities, Select opens the map, Circle opens the notebook and Start saves. Both modes of each game share a save format.

These experimental builds were tested with Play! 0.70. Real PS2 hardware is unverified. The larger ZIP also contains both GBA cartridges, PlayStation BIN/CUE sets and Dreamcast CDI images.

## Film guide

The 5 minute 54 second film has 36 chapters, selectable English descriptions and game music.

| Time | Chapter | Footage |
| --- | --- | --- |
| 0:00 | Light and landmarks | Editorial |
| 0:07 | Around the fountain square | Native gameplay  /  controller replay |
| 0:22 | Five fixtures, one square | Production sprite art  /  enlarged |
| 0:32 | A park on the horizon | Daylight sky texture  /  synchronised pan |
| 0:42 | From tiles to a 3D town on PS2 | Play!  /  matched game-disc replay |
| 0:50 | Closer to the player in town | Flycast  /  matched game-disc replay |
| 1:05 | Following the player out to the pier | Flycast  /  matched game-disc replay |
| 1:12 | What the closer camera buys | Dreamcast renderer  /  host instrumented walk |
| 1:25 | Turning the cathedral corner | Native gameplay  /  controller replay |
| 1:36 | The eclipse over Bone Capital | Native gameplay  /  controller replay |
| 1:48 | Reading the arena during a fight | Native gameplay  /  controller replay |
| 2:01 | What the lighting pass draws | Dreamcast software PVR  /  fixed-art test |
| 2:11 | From the front door to the market | Native gameplay  /  controller replay |
| 2:21 | Two stops on the same avenue | Native gameplay  /  controller replay |
| 2:33 | Across the survey basin | Native gameplay  /  controller replay |
| 2:44 | At the edge of the water | Native gameplay  /  controller replay |
| 2:54 | An evening detour by the pond | mGBA  /  matched cartridge scanout |
| 3:03 | The Night Call arrives | Native gameplay  /  controller replay |
| 3:11 | Game Boy Advance | mGBA  /  one displayed frame per logic tick |
| 3:21 | PlayStation | PCSX-Redux  /  emulator frame |
| 3:29 | Walking and running across the plaza | PCSX-Redux  /  four checkpoints enlarged 6× |
| 3:41 | Dreamcast | Flycast  /  emulator frame |
| 3:49 | The PS2 scene buffer | Production PS2 renderer  /  host capture |
| 3:56 | Fitting a resident for the Night Call | Play!  /  matched game-disc replay |
| 4:06 | At the café corner | Play!  /  matched game-disc replay |
| 4:14 | The town meets the water | Play!  /  matched game-disc replay |
| 4:22 | From tiles to the optimized PS2 town | Play!  /  guest timer and display counters |
| 4:33 | Reusing work across each row | PS2 production code  /  host CPU study |
| 4:43 | Into the Vape Cellar on PS2 | Play!  /  matched game-disc replay |
| 4:51 | The field station on PS2 | Play!  /  emulator frame |
| 4:59 | The bandstand gets its pipes | Play!  /  same bandstand save |
| 5:07 | A working wheel on the west pond | Play!  /  matched game-disc replay |
| 5:15 | Both games in progressive scan | Play!  /  progressive game discs |
| 5:22 | Back at the flower bed | Play!  /  memory card recovery |
| 5:32 | Landmarks on four consoles | Emulator frames  /  matched in each column |
| 5:43 | Capture notes | Editorial |

## Verification

On the same 480p café walk in Play!, peak update and draw time fell from 14.10 ms on the first polygon build to 9.47 ms. All three versions held about 30 updates per second. In Flycast, the new plaza view took 2.23 ms on average over 456 game ticks, down from 4.73 ms. In mGBA, the Cathedral traversal reached 22.4 FPS in first person and 23.2 FPS in third person. The target for that route is 24 FPS.

[Source commit](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/commit/dae434b1ed54c4572eea9d2ab357d4b7381e36db) · [Renderer notes](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/blob/dae434b1ed54c4572eea9d2ab357d4b7381e36db/docs/PARK_LIGHT_AND_LANDMARKS.md) · [Test results and film sources](Renderer-checks.json) · [Checksums](SHA256SUMS.txt)
