# Frame by frame

[Both games for four consoles](BOREagotchi-and-Universes-Hoof-3346d816.zip) · [PS2 only](PS2-BOREagotchi-and-Universes-Hoof-3346d816.zip) · [Watch the comparison](Frame-by-frame.mp4) · [Checksums](SHA256SUMS.txt)

**BOREagotchi TIME! in HELLVILE PARK** and **Universe’s Hoof**  
13 December 2026 · [Source at 3346d816](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/commit/3346d8169a320a52a10cebbb517b989bb0dbd0fe) · [Compare changes](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/compare/6effc00d...3346d816)

## Try the changes

**Universe’s Hoof**  
Open the Creator with R1 from the title or choose Circle, Up, Start from the field. Pick Species and hold Right. Press Start twice to compare eight parts on your own character. The GBA paints the selected tile first. You can pick, move or turn the page while the remaining pictures load. A full grid takes about a second in the tested run.

Press L1 at the title to play a park game. Steer with the D-pad, jump with Cross and dash with R1. In the lobby, Select starts a two-player match on one controller. Save a new record with Start. For GBA use L, R, A and B. Dreamcast uses Y for Select.

On PS2 and NTSC Dreamcast, watch the gold bars pass in Gate Dash or follow a falling star in Star Catch. The games can draw an extra view between the 30 updates each second. Jumps in place get the same treatment. Input, bounds, catches, points and clocks still resolve once a tick.

**Hellvile Park**  
Walk east through town and follow the close camera down to the pier. This build speeds up the shared portrait outlines and reuses the ink pattern of each PS2 letter. Both games benefit from that text cache. These changes preserve the art and controller symbols.

## Watch the replay

The video runs for 100 seconds at 60 fps. The bright marks show when the rendered image changed during the last 60 source refreshes. A still picture can stay unchanged through many draws. The fps labels are independent measurements from the GBA harness. Slow-motion sections carry a speed label.

| Time | Watch for |
| --- | --- |
| 0:06 | Hold Right through the species list |
| 0:16 | Change gallery pages and views |
| 0:27 | Inspect the face and outline |
| 0:36 | Start Firefly Rush and switch to evening |
| 0:44 | Jump without moving the camera |
| 0:53 | Run through Gate Dash |
| 1:04 | Chase fireflies at half speed |
| 1:14 | Follow the falling stars at quarter speed |
| 1:24 | Catch the final stars and check the score |

The GBA sections use actual mGBA screen refreshes. The park comparison uses the PS2 renderer in a host replay. All 4,060 end-of-tick images, audio streams and final household records matched across the jump and three event tests. The new renderer produced 1,364 intermediate images that differed from their endpoints. The two Star Catch runs ended with 30 catches and 5,835 points. These are software tests. Physical console frame rates remain unmeasured.

## Timing notes

| GBA replay | Previous drawn fps | New drawn fps | Previous peak work | New peak work |
| --- | ---: | ---: | ---: | ---: |
| Species | 19.8 | 29.9 | 80.2 ms | 30.9 ms |
| Gallery | 19.3 | 30.1 | 96.8 ms | 31.9 ms |
| Face preview | 21.7 | 30.0 | 75.9 ms | 31.5 ms |
| Firefly Rush | 29.7 | 30.0 | 129.2 ms | 22.9 ms |

[Method and additional results](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/blob/3346d8169a320a52a10cebbb517b989bb0dbd0fe/docs/benchmarks/hoof-frame-pacing.md)

In the original game's GBA portrait test, the finishing pass used 2,581,194 ARM cycles across 125 overworld cases, down from 2,764,573. That saves 6.6% for this part of drawing a sprite. Across all five code overlays, the 625 pixel and layer comparisons matched.

A four-line HUD benchmark took about 0.6 microseconds per draw with the PS2 text cache, down from 4.1 microseconds in the host test on both framebuffer sizes. This measures text drawing alone. It does not predict a console frame rate.

The original game's 480p diagnostic in Play! recorded 1,203 logic ticks over 40.17 seconds on each build, about 29.95 ticks per second. Both runs recorded four skipped refreshes out of 2,410. The faster text path left the measured overall cadence unchanged.

## Choose a build

Extract the ZIP and keep your save backed up. This update preserves the last release’s save formats.

| Console | File to open |
| --- | --- |
| PlayStation 2 | Use the ISO under PS2 for 480i or PS2/480p for progressive scan. Both modes share each game's memory card format. |
| PlayStation | Open the .cue file. Keep the matching .bin beside it. |
| GBA | Open the .gba cartridge. Keep a separate save for each game. |
| Dreamcast | Open the .cdi disc. |

[Previous film and sample saves](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/tree/f39b3f9142e8cba47d69c9696b897f91dc3e2d7c)
