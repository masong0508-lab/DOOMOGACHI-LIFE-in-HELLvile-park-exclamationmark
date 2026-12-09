# Rejected per-word prefix upscale experiment — 2026-12-09

**Status: rejected; no production renderer change retained.** The isolated
solid-word fixture improved, but the ordinary shipping-ROM census was effectively
flat, difficult-scene work rose slightly, and Factory first-person peak work rose.

## Source and method

- Baseline: `36b703a82063505f066f627a065c88b3083c0da2`.
- Toolchain: Arm GNU 13.2.Rel1 (GCC 13.2.1), libmGBA 0.10.5.
- Baseline and restored ROM SHA-256: `52985b3a9a44338b322a456cf89514caee70de453135bc808faea1176872113a`.
- Rejected candidate ROM SHA-256: `77d58d29781ea6a116089e3a760095a185997d865d09458431b8b7fd86f48544`.
- Ordinary census: `gba/harness/scripts/3d_census.txt` with only `profile`
  commands removed. All 24 first/third-person windows, original movement,
  130-tick duration, and 20-drawn-FPS / 29-logic-TPS gates remained intact.
- Each ROM used a fresh save and the same source-built harness with `--worklog`.
  FPS is pooled from drawn/video counts; unique integer drawn counts were
  recovered from the printed FPS and video-frame count. Work means below
  pool the 0.1 ms worklog samples between each FPS start/result; scheduler
  changes can alter which frames are drawn and which work samples are observed.

## Bounded hypothesis

The existing right-to-left fast path accepts a prefix of groups whose four
32-bit source words all contain the same repeated byte. The experiment accepted
each word independently when its own four bytes matched, then copied that word
to its adjacent output register. The first nonuniform word still switched to
the general loop for the rest of the row. It did not retry tests in every
textured group. The four compares and four moves retained their instruction
count; only seven instruction words (13 ROM bytes) changed.

No resolution, geometry, draw distance, texture, camera, actor, memory limit,
or timeout changed. Linked ROM content remained 23,890,056 bytes; IWRAM use
remained 25,792 bytes including the 11,032-byte overlay; main stack remained
6,208 bytes against the 6,144-byte gate; EWRAM retained 2,756 free bytes.

## Ordinary whole-scene results

| Pool | Drawn FPS before → candidate | Change | Mean work before → candidate | Change |
| --- | ---: | ---: | ---: | ---: |
| All 24 windows | 25.263158 → 25.305600 | +0.168% | 33.545264 → 33.544158 ms | -0.0033% |
| Graveyard / Sewers / Cathedral, 6 windows | 21.727447 → 21.751918 | +0.113% | 39.277758 → 39.328799 ms | +0.1299% |

| Scene / camera | Drawn FPS before → candidate | Work mean before → candidate (ms) | Peak before → candidate (ms) |
| --- | ---: | ---: | ---: |
| vape_cellar first | 29.4253 → 29.4253 | 26.6586 → 26.6570 | 41.8 → 41.8 |
| vape_cellar third | 28.3846 → 28.3846 | 28.0992 → 28.0976 | 53.3 → 53.3 |
| cloud_nine first | 24.4186 → 24.4186 | 35.5676 → 35.5476 | 57.4 → 57.4 |
| cloud_nine third | 22.6154 → 22.6154 | 37.4051 → 37.4020 | 58.3 → 58.3 |
| sewers first | 21.6092 → 21.7557 | 39.0957 → 39.3287 | 73.9 → 73.9 |
| sewers third | 21.0000 → 21.0000 | 41.6722 → 41.9099 | 76.8 → 76.4 |
| factory first | 27.1483 → 27.7099 | 31.3849 → 31.0000 | 54.7 → 61.4 |
| factory third | 24.9618 → 24.9618 | 34.2318 → 34.1275 | 71.9 → 71.9 |
| graveyard first | 21.9231 → 21.9231 | 39.4138 → 39.2126 | 48.7 → 48.7 |
| graveyard third | 20.7692 → 20.7692 | 40.6500 → 40.7944 | 48.9 → 48.9 |
| cathedral first | 21.8391 → 21.8391 | 38.4223 → 38.2137 | 47.2 → 47.2 |
| cathedral third | 23.2184 → 23.2184 | 36.7350 → 36.8554 | 52.7 → 52.7 |
| underbelly first | 24.0000 → 24.0000 | 35.5740 → 35.5210 | 50.0 → 50.0 |
| underbelly third | 22.5287 → 22.5287 | 37.7021 → 37.6979 | 54.6 → 54.6 |
| steam_room_panic first | 27.2308 → 27.2308 | 32.8602 → 32.9479 | 60.3 → 60.3 |
| steam_room_panic third | 26.8966 → 26.8966 | 33.2879 → 33.2853 | 64.1 → 64.1 |
| the_undercroft first | 29.8842 → 29.8842 | 25.0038 → 25.0008 | 35.3 → 35.3 |
| the_undercroft third | 29.8851 → 29.8851 | 22.5457 → 22.5395 | 38.8 → 38.8 |
| boneyard_buffet first | 28.3846 → 28.3846 | 31.2306 → 31.2363 | 61.7 → 61.7 |
| boneyard_buffet third | 29.3077 → 29.3077 | 30.7781 → 30.7758 | 58.1 → 58.1 |
| bone_capital first | 26.7692 → 26.7692 | 33.6817 → 33.6583 | 57.3 → 57.2 |
| bone_capital third | 26.4368 → 26.5385 | 33.5696 → 33.5878 | 48.7 → 48.6 |
| arena first | 25.1538 → 25.1538 | 35.2101 → 35.2037 | 51.7 → 52.0 |
| arena third | 22.5287 → 22.7586 | 37.4622 → 37.4480 | 63.6 → 63.1 |

## Independent oracle and restoration

The retained oracle adds independently coloured solid words and four patterns
with one broken byte in each possible source-word slot. Solid groups on both
sides of the broken group cover the fast-prefix transition. An immutable source
image and scalar nearest-neighbour rule check all 96 KiB of VRAM, including
both framebuffer pages, gaps and OBJ memory, plus stack guards and callee ABI.
Both shape cohorts preserve widths 0–60 halfwords and empty/partial/full heights.

- Baseline, candidate, and rebuilt restored production each passed all 1,420
  cases with zero failures.
- A deliberate negative control broadened the compares while retaining the
  wrong single-colour register copies. It failed at case 790, pattern 5,
  size 8×68, pixel offset 1556: got 22, expected 59; exit status 1.
- In isolated full-size helper calls, solid words improved from 911,736 to
  674,136 cycles across 18 cases (−26.06%). Each broken-word class improved
  from 1,013,040 to 976,240 cycles across 20 cases (−3.63%). All five original
  pattern classes were cycle-identical. These are helper timings, not scene FPS.
- After rejection, `make -C gba test-r3d-upscale` rebuilt restored production;
  a byte-for-byte comparison with the frozen baseline passed and every helper
  timing returned to its baseline value. The RAM/stack gate passed unchanged.
- Full deterministic scene replay was not performed for the rejected candidate.
  Production is the byte-identical baseline, so no candidate scene-parity or
  shipping performance improvement is claimed.

Run the retained correctness gate with `make -C gba test-r3d-upscale`.
For paired helper timing, supply `R3D_UPSCALE_BASE=/path/to/base.gba` and
`R3D_UPSCALE_BASE_NM=/path/to/base.nm` to that same target.
