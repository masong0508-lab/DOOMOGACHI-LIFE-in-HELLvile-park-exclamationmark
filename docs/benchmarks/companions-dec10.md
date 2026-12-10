# December 10, 2026 · GBA renderer measurements

Both experiments build two ordinary cartridges with a common compiler and
emulator, then compare deterministic replays separately. The camera routes,
minimum 120x80 view, images, logic and work thresholds are unchanged.
Each mean below weights each of the 24 ordinary window summaries equally.
The six heavy windows are first and third person in Graveyard, Sugar Rush
Sewers and Cathedral. Small changes in which frames get drawn can change
the sample mix.

| Experiment | Mean drawn FPS | Mean work (ms) | Heavy FPS | Heavy work (ms) | Stack capacity (bytes) |
| --- | ---: | ---: | ---: | ---: | ---: |
| December 9 main | 25.321 | 34.117 | 21.633 | 39.417 | 6,224 |
| Frame-local state | 25.288 | 34.054 | 21.633 | 39.400 | 6,444 |
| First integrated PR build | 25.288 | 34.054 | 21.633 | 39.400 | 6,444 |
| Faster boundary paths | 25.338 | 34.004 | 21.667 | 39.367 | 6,452 |

## Frame-local column record

[Comparison 48602976945](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48602976945)
compares `c0e25435` with `32cc04be`. The old column record was already in
IWRAM. Giving it the lifetime of the column pass removes 188 bytes of
permanent storage and shrinks the largest overlay by 32 bytes. The record
still needs stack space while rendering. The 220-byte difference describes
linker capacity, not additional unused stack during a raycast. The 6,144-byte
minimum is unchanged.

## ARM boundary paths

[Comparison 48605486727](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48605486727)
compares `973ef99b` with `c972f4de`. The walker reuses dead step registers
to restore the distance limit and state pointer together. Changed cells
fall through to boundary processing. A terminal indoor wall skips the
old clip-window snapshot because it always writes a closing checkpoint.
The ceiling path enters the adjacent span code directly.

| ARM fixture | Cases | Before cycles | After cycles |
| --- | ---: | ---: | ---: |
| Outdoor columns | 1,024 | 1,166,437 | 1,158,017 |
| Terminal interior wall | 288 | 781,536 | 773,904 |
| Terminal roofed edge | 288 | 776,352 | 769,584 |
| Terminal sky edge | 288 | 527,904 | 527,616 |

The second comparison also releases eight bytes of linked IWRAM. Arena
third person moves from 22.9 to 23.4 FPS and Cathedral third person from
22.5 to 22.7. Factory third person and Cloud Nine first person each lose
0.1 FPS. Across the 24 windows, samples over 45 ms rise from 147 to 156,
the same count as the December 9 baseline. Only two windows reach 29.5 FPS.
The changes earn their place through memory savings and lower measured
boundary costs. The broad 30 FPS goal remains open.

Each comparison passes 8,704 face cases, 3,520 flat cases and 1,420
full-VRAM scaling cases in addition to the column fixtures. Each matches
5,890 combat and 648 Library frames, including the same input sequences.
Those are the same two replays in each experiment. Use the final integrated
CI census for the release figures, since later household and save changes
are outside these isolated measurements.
