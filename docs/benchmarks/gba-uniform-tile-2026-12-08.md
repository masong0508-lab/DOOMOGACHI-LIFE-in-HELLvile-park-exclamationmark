# GBA uniform tile lighting — 2026-12-08

The retained change saves **8.25–11.03% of eligible tile-rebuild fixture
cycles** with identical pixels. **It does not demonstrate a whole-scene
frame-rate improvement.** The ordinary movement route passes all 18 unchanged
gates, but pooled work is effectively flat and two windows gain one vblank.

## Change and isolated comparison

`gba/src/ow_loops.s` detects when both night and tint coverage are either
zero or 16. Gameplay now uses those values with strength-specific palette
maps, so its tiles need no per-texel Bayer extraction or rotation. The
original partial-coverage path remains available. Sampling, map order,
byte stores, transparency semantics, camera, geometry, resolution, actor
counts and frame pacing remain unchanged.

The experiment starts from `b481127c1553e574197c1048ca2736d024d8d083`.
Only the tile-kernel object changes in a relink of the frozen baseline
objects. Tests use Arm GNU 13.2.Rel1 and mGBA 0.10.5.

- Baseline ROM SHA-256: `b34737785e490f3d8f8f0f920bb9fc24de8cdd96fa554c96ea9e62f6bbe86ff3`.
- Isolated candidate ROM SHA-256: `488c04f421a4902c2800f91eead6b744553d640cf7d1477f1806ccd37f80e62e`.
- Baseline assembly SHA-256: `e34f38cf849f9b0a7b0fe18625514742940e6946fc24b8eb1816ab4ad43615f8`.
- Retained assembly SHA-256: `6293672225b51c127c8c5902c2bf1b5b65f748c80f5682c24e8cf6be0bbe1d6c`.

The fixture executes actual ARM/Thumb rebuild calls with synthetic VRAM
source pixels and EWRAM maps. Each row below contains 32 calls: all 16
light levels with identity and arbitrary permutation maps. These are
kernel measurements, not gameplay FPS.

| Night/tint coverage | Baseline cycles | Candidate cycles | Saved |
|---|---:|---:|---:|
| 0/0 | 194,304 | 172,864 | 11.034% |
| 0/16 | 227,072 | 205,632 | 9.442% |
| 16/0 | 227,072 | 205,632 | 9.442% |
| 16/16 | 259,840 | 238,400 | 8.251% |

Every eligible call saves 670 cycles. The complete 289-threshold fixture
also improves from 65,623,808 to 65,565,408 cycles, **0.089%**. Partial
coverage pays three dispatch cycles per call; front-face fallback remains
4,355,120 cycles in both builds. The added code is 72 bytes, with no new
data or kernel stack allocation.

The original `--require-faster` aggregate condition remains unchanged.
The new `--require-uniform-faster` checks each eligible pair separately.
The baseline compared with itself passes all pixel checks and correctly
fails all four speed conditions; the candidate passes each condition.

## Ordinary movement: no end-to-end speedup claim

Both frozen ROMs run the unchanged `sprite_movement.txt` with normal game
timing. There is no input synchronization, forced drawing or relaxed gate.
All 18 windows pass 28.5 drawn FPS, 29 Hz logic and the 50.3 ms gap limit.
The JSON companion retains every complete window and exact cycle count.

One repeat per ROM used an evidence-only harness copy that prints the
existing mailbox integer cycle sums, counts, maxima and per-frame deltas.
It changes no ROM execution, input, script or gate. Every FPS and gap line
from the original runs reproduces exactly.

| Pooled metric, 18 scored windows | Baseline | Candidate |
|---|---:|---:|
| CPU cycles | 802,320,166 | 802,327,489 |
| Work frames | 1,647 | 1,647 |
| Mean CPU work per frame | 29.035827863 ms | 29.036092881 ms |
| Minimum frame work | 23.494422436 ms | 23.494422436 ms |
| Maximum frame work | 39.206981659 ms | 39.210259914 ms |
| Drawn frames | 1,646 | 1,646 |
| Vblanks | 3,302 | 3,304 |

Total work increases by just 7,323 cycles (**0.000913%**, or
0.000265018 ms per work frame). Invaded-night cold turns read 29.1 → 28.9
FPS, and night-park running reads 29.3 → 29.1 FPS. Night-park running
actually uses slightly less CPU work: its same 101 drawn frames now span
208 vblanks instead of 207. This supports retaining the small kernel
saving with an explicit limit: the route has no measured overall gain.

The cathedral remains below the 30 FPS goal: the combined local build
measures **21.6 FPS first person and 22.3 FPS third person**, with 29.9 Hz
logic. Runtime observation confirms **120×80 in both windows**. That check
preceded the final household-only fixes; this tile change does not alter
the 3D renderer.

## Exactness and final checks

The focused tile test passes 20,506 comparisons, 4,624 direct helper and
guard cases, and 1,734 uniform gameplay-map cases. It retains all palette
indices, thresholds, arbitrary map ordering, byte alignment, destination
and stack guards, callee registers, absent textures and other overlays.
All **1,008 complete scene hashes across 30 replay windows match** under
the separate synchronized correctness run.

The earlier combined verification passes 240 full terrain cases and their
928 copy, 96 tile, 1,344 strip and 5,820 shade checks; 59,120 sprite
cases across 125,300 guarded ARM calls; 16,096 body-pose images and
200,769 checks; and 3,520 complete-page/ABI flat spans. The
[terrain fixture record](uniform-terrain-goldens-2026-12-08.json) keeps
all 80 previous daytime goldens and refreshes the 160 intentionally
changed night/tint values from the **unoptimized** baseline. A same-ROM
missing-raised-tops mutation still fails 174 cases.

The full original `make -C gba test` suite passes, including its save
and interruption routes. The full-suite and sprite totals above are
reported for the earlier combined snapshots; they are not reassigned to
the final ROM without a recorded entry hash. After household source
freeze, the final
ROMs were rebuilt and fresh boot, creator review, core and legacy flash
saves, home/turn, terrain and tile checks passed. The final Hoof ROM
passes **54 real-pad processes**, including home-day cancellation,
supper, routine, restart and emulated flash-save recovery.

## Final local build budgets

These are the combined post-freeze artifacts, distinct from the isolated
performance pair above. Source checksums and full hashes identify them;
no later publishing commit is presumed.

| Resource | Original BOREagotchi | Universe's Hoof |
|---|---:|---:|
| Active ROM bytes | 23,889,936 | 5,853,220 |
| Cartridge bytes | 33,554,432 | 33,554,432 |
| IWRAM used | 25,824 | 25,084 |
| Overlay slot | 11,096 | 10,700 |
| Overworld overlay | 10,716 | 10,700 |
| Reserved main stack | 6,176 | 6,916 |
| Free EWRAM | 2,756 | 112,028 |
| 2D OBJ scratch | 2,504 | 2,108 |

Original BOREagotchi keeps the same total slot and stack reserve; its
OW group has 380 bytes spare. Hoof's OW group is its largest overlay,
so the extra 72 code bytes consume 72 bytes of previous stack reserve.
Both retain the unchanged 6,144-byte stack and 1,712-byte OBJ-scratch
gates. The tile optimization adds no persistent or EWRAM storage.

- Final original ROM SHA-256: `57fb1d984129758f1664d9cb02e3a10029d84ba1df2527567d9018582213721a`.
- Final Hoof ROM SHA-256: `28a7abf138580e3203fee415bdd4c516f10adeccb3d415443b00b3e5cfd9a60a`.

The [JSON companion](gba-uniform-tile-2026-12-08.json) contains all 18
movement windows, source/output checksums, negative-control results,
final budgets and evidence-log hashes.
