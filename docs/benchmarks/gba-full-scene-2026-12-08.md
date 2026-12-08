# GBA complete-scene performance — December 8, 2026

This pass continues the sprite repair in PR #19 for **BOREagotchi TIME! in
HELLVILE PARK** and **Universe's Hoof**. It starts from main
`f1cb940d0516d6e5c9e1b8edec337e8b6f3772ff`. Production changes are confined
to the GBA port. The full scenery, current character facings, animation,
resolution, simulation cadence and save formats remain intact.

The ordinary six-scene movement script now passes all eighteen unchanged
28.5-FPS regression floors. Invaded-night cold turns improve from **26.2 to
29.3 FPS**, invaded-night running from **28.7 to 30.0**, and night-park
running from **26.8 to 29.0**. These are useful gains; **the steady 30-FPS
goal remains open**.

## What changed

- Sprite lighting tables are reused whenever their active colour classes
  and map pointers still match. A density change moves the Bayer pixels
  between those classes without rebuilding identical tables. The class
  signature uses existing structure padding.
- Adjacent raised terrain tops with the same texture, light and height
  share a copy run. Run detection reuses the existing front-face traversal.
  Sources are acquired immediately before copying, after any cache changes.
  Contact lines, fronts and feet-sorted sprites keep their original order.
- A 243,880-byte optional MIR1 tail contains exact unlit mirrored copies of
  all 194 canonical art frames and their row bounds. This removes repeated
  runtime row reversal and setup. The original maps and screen-space Bayer
  phases still light the pixels. Mutable images, unsupported modes and an
  absent or invalid bank retain the ordinary mirrored renderer.
- A small ARM helper builds lit top tiles from the same 64×64 texture
  samples. It keeps map pointers and thresholds in registers. Front faces,
  absent textures and other overlay modes retain the scalar builder.
- The floor/ceiling loop keeps the shorter multiplier in the timing-sensitive
  ARM operand. The products, instructions, visibility and quality are unchanged.
  This saves some kernel cycles but does not improve cathedral drawn FPS.

No workload-based sprite omission, stale-view replay, reduced detail,
seed-specific artwork, runtime allocation or lowered performance gate was added.

## Original game: matched ordinary movement

Before and after use the same default original-game configuration, compiler,
libmGBA build, seed and controller script. The baseline cartridge exactly
reproduces the previously delivered ROM. Both include Talk. Baseline speed
floors were observed so every scene could be measured; the final invocation
passes with the original gates enabled.

| Scene/window | Before FPS | After FPS | Mean work before → after | Maximum work before → after |
|---|---:|---:|---:|---:|
| plaza day idle | 30.0 | 30.0 | 25.3 → 25.0 ms | 35.0 → 34.7 ms |
| plaza day cold turns | 30.0 | 30.0 | 27.3 → 26.9 ms | 35.7 → 35.4 ms |
| plaza day running reversals | 30.0 | 30.0 | 27.7 → 27.4 ms | 32.7 → 32.4 ms |
| plaza night idle | 30.0 | 30.0 | 27.3 → 26.9 ms | 37.2 → 36.8 ms |
| plaza night cold turns | 30.0 | 30.0 | 29.3 → 28.9 ms | 36.5 → 36.1 ms |
| plaza night running reversals | 30.0 | 30.0 | 29.7 → 29.3 ms | 35.9 → 35.6 ms |
| invaded day idle | 28.2 | 29.8 | 32.1 → 31.1 ms | 39.4 → 36.1 ms |
| invaded day cold turns | 29.5 | 29.8 | 31.0 → 29.4 ms | 39.6 → 35.1 ms |
| invaded day running reversals | 29.2 | 30.0 | 31.5 → 29.8 ms | 36.6 → 35.2 ms |
| invaded night idle | 28.8 | 30.2 | 31.1 → 29.7 ms | 40.6 → 37.6 ms |
| invaded night cold turns | 26.2 | 29.3 | 33.0 → 31.1 ms | 45.4 → 38.0 ms |
| invaded night running reversals | 28.7 | 30.0 | 32.2 → 30.1 ms | 39.0 → 36.1 ms |
| park day idle | 29.8 | 29.8 | 26.6 → 26.0 ms | 30.7 → 30.5 ms |
| park day cold turns | 30.0 | 30.0 | 29.5 → 28.7 ms | 34.7 → 37.2 ms |
| park day running reversals | 30.0 | 29.9 | 31.5 → 30.6 ms | 37.7 → 36.7 ms |
| park night idle | 30.0 | 30.0 | 29.2 → 28.0 ms | 34.5 → 32.5 ms |
| park night cold turns | 29.4 | 30.0 | 32.0 → 30.8 ms | 37.6 → 35.8 ms |
| park night running reversals | 26.8 | 29.0 | 34.0 → 32.7 ms | 39.5 → 40.1 ms |

The full route covers 2,358 logic ticks and 5,243 hardware refreshes. It uses
ordinary cartridge scheduling, without synchronized input or forced redraw.
Short window boundaries can report 29.8 or 30.2 around a two-refresh cadence;
30.2 does not mean a sustained frame rate above the game's 30-Hz target.
Day-park running changes from 30.0 to 29.9 despite less mean work, and the
night-park maximum work increases from 39.5 to 40.1 ms. Both are retained in
the table rather than omitted from the comparison.

Night-park three-refresh frames fall from 20 to 8 in the running window.
The final invaded-night cold-turn window still has occasional three-refresh
frames. Loading and settling are measured separately: the six 2D scene-entry
windows still include gaps up to twelve refreshes, about 200.9 ms. The JSON
report includes all six settling windows and every presentation-gap histogram.

Harness FPS uses the existing nominal 60-Hz convention. GBA scanout is
16777216/280896 Hz, so an exact two-refresh cadence is about 29.864 pictures
per second and 33.5 ms per picture. All stated ordinary FPS values follow the
same harness convention on both builds.

## Cathedral remains below target

The same seeded 130-tick moving route measures **21.6 FPS in first person**
and **22.3 FPS in third person**, unchanged after the small multiply repair.
First-person mean work improves from 39.7 to 39.5 ms and maximum work from
49.2 to 48.8 ms. Third-person mean work remains 38.0 ms, with maximum work
50.7 to 50.6 ms. The existing 120×80 full-screen quality floor is retained.

The isolated flat-call fixture saves 4,390 cycles, 0.372%, in its selected
small-coefficient calls. This is a kernel result, not a gameplay FPS gain.
All 610 first/third-person moving, turning, firing and still frame hashes
match the baseline. The remaining cost is geometry traversal and many short
floor spans across real pew/aisle height, material and light boundaries.
Merging those boundaries would change the scene and was rejected.

## Hoof: steady movement with more overhead-view margin

All **50 controller/save/recovery processes pass** on the final Hoof ROM.
The separate ordinary runs cover Riley and Jules in perspective and overhead
views: **40 named windows, 3,200 drawn frames and exactly two refreshes per
presented picture**. Every named window remains 30.0 logic/drawn FPS.

All 48 ordinary screenshots and the logged game states match the baseline.
The eight ordinary-route flash files remain erased; the functional journey
separately verifies intentional saves, restarts, damaged-record recovery and
foreign-save protection. The final worst measured ordinary work is 28.5 ms.

Weighted overhead-view mean work falls approximately **5.4%**: Riley
11.663 → 11.035 ms and Jules 11.680 → 11.052 ms. These calculations use the
rounded per-window work logs weighted by the measured tick counts.
Perspective work averages 20.329 ms on both builds. The benefit is additional
CPU margin while preserving the existing frame cadence.

Both sides use the supported `make -C gba hoof` configuration. The earlier
archive's Hoof hash differs because of linker veneer/branch placement; all
718 differing bytes were checked as veneers or calls to the same final
functions, with no unexplained code/data difference. The freshly rebuilt
supported target is the baseline for this comparison.

## Pixel, memory and regression evidence

- The corrected sprite suite passes **47,818 cases, 51,347 layers and
  102,696 guarded ARM calls**. It includes all 194 mirrored frames, clipped
  and odd-aligned edges, transparent/opaque-zero mapping, lighting phases,
  fallback inputs, and 625 portrait-finishing comparisons.
- The lighting builder passes **20,506 tile comparisons and 4,624 direct
  helper/guard cases**, including every palette index, all 289 night/tint
  threshold pairs, arbitrary maps, front heights and overlay/null fallbacks.
- Terrain passes **240 full-page comparisons**, 928 run-copy guards,
  96 single-tile comparisons, 1,344 strip guards and 5,820 shade comparisons.
- Floor/ceiling spans pass **3,520 exact full-page and ABI cases**.
- Complete-game replay matches **1,008 2D frames in 30 windows**, plus the
  610 cathedral frames above. These synchronized, draw-all replays establish
  content equality and are not used as performance evidence.
- The complete `make -C gba test` target passes on the same shipping ROM.
  Native tests pass **1,956 tests with zero failures**, and generated files
  are current. ASan/UBSan passes the same native suite; LeakSanitizer was
  disabled locally because this environment rejects its ptrace-dependent run.

Independent review found two test gaps and both are repaired. Terrain CI now
compares its candidate to 240 committed full-page baseline hashes, even when
both comparator arguments are the same ROM. Replacing the raised-top routine
with an immediate return in a scratch ROM causes 174 golden failures.
The mirror fixture now guards the actual mirrored source, with a narrow
exception for row metadata loads. A real source load into the same address
as legal metadata is rejected; restoring the old watch makes the test fail.
No critical or important production finding remains open.

| Resource | Original before → after | Hoof before → after |
|---|---:|---:|
| Active ROM | 31,762,748 → 32,007,156 B | 13,731,456 → 13,976,168 B |
| EWRAM used | 259,380 → 259,380 B | 150,108 → 150,108 B |
| IWRAM used, including largest overlay | 25,824 → 25,824 B | 25,124 → 25,012 B |
| OW overlay | 11,060 → 10,644 B | 10,740 → 10,628 B |
| Main-stack reserve | 6,176 → 6,176 B | 6,876 → 6,988 B |

Both padded cartridges remain exactly 33,554,432 bytes. The original has
1,547,276 bytes of cartridge capacity left; its 6,144-byte stack floor remains
unchanged. Hoof's largest observed stack use is 2,728 bytes, below its
6,988-byte reserved area. No persistent RAM was added.

## Source and reproduction

The companion [JSON report](gba-full-scene-2026-12-08.json) records the exact
ROM hashes, raw window values, memory figures and log hashes. The release
manifest records the published commit, successful CI runs and packaged files.
These locally tested ROMs use Arm GNU 13.2.Rel1, binutils 2.41, newlib 4.3.0
and libmGBA 0.10.5. A different CI toolchain may produce different ROM bytes.

```sh
make -C core -j8 test
make -C core check-gen
make -C gba -j4 rom ENGINE_TEST=0 HOOF_SLICE=0 MATURE_PACK= PSLICE_DET=0
make -C gba test-ow-ground test-ow-sprite-pixels test-ow-tile-lighting test-r3d-flat
make -C gba test
make -C gba hoof
python3 sequel/slice/test_gba.py --rom gba/build/hoof.gba --harness gba/build/harness
```

For a before/after comparison, retain each ROM with its matching ELF-derived
`.nm` and overlay symbols. The ordinary script is
`gba/harness/scripts/sprite_movement.txt`. The whole-scene equality script
is `gba/harness/scripts/ow_colour_parity.txt`, run with `--sync-keys`; it is
not a speed benchmark. Each new direct ARM test also supports separate
baseline/candidate ROMs. Speed assertions are optional and only meaningful
for different builds.

## Scope and remaining work

This pass changes GBA production code and assets only. It preserves the
shared sprite-visibility and facing repair already published for GBA, PS1,
PS2 and Dreamcast. Fresh PS2/Dreamcast binaries are not part of this pass;
normal repository CI checks apply to the affected tree.

The original game still has performance gaps: night-park running, invaded
cold turns, cathedral geometry, and some existing heavy effect/UI windows.
Passing their established regression floors does not mean every screen
sustains 30 FPS. These are finite emulator routes and host tests, without
new physical-console or full-campaign certification.
