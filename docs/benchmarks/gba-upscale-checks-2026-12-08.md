# GBA upscale guard and rejected experiment — December 8, 2026

This change adds a host-driven mGBA oracle for the shipping ARM `r3d_up2`
implementation. It changes no production renderer code. The renderer base is
`4fd2cd453667ad98777db16fd1b97066ee343201`; a clean local rebuild produces
SHA-256 `6f8bb8d390283ba7c939c3c5f81d24238c77887d975f08fbbc573d17a3ff79cb`,
identical to the frozen December 8 cartridge. Arm GNU 13.2.Rel1 and
libmgba 0.10.5 were used.

## Retained regression

```sh
make -C gba test-r3d-upscale
```

The 710 cases per ROM cover source widths 0–60 halfwords, both framebuffer
pages, empty and partial dimensions, full 120×80 sources, unequal source
samples, uniform rows and alternating uniform/textured groups. Every expected
pixel comes from an immutable source copy with scalar nearest-neighbour
coordinates. The oracle does not reproduce the implementation's packed
expansion, backward traversal or group shortcuts. It checks all 96 KiB of
VRAM, the stack guards, restored SP and registers r4–r11.

All 710 cases pass. As a negative control, replacing the first tail-row
destination store with its pointer update in **both** loaded implementations
fails case 10 at VRAM byte 3718. That proves comparing a mutant with itself
cannot pass merely because the two implementations agree.

An optional separate cartridge measures isolated helper cycles:

```sh
make -C gba test-r3d-upscale \
  R3D_UPSCALE_BASE=/path/to/reference.gba \
  R3D_UPSCALE_BASE_NM=/path/to/reference.nm
```

Those cycles are not ordinary play FPS. The guard adds no ROM, EWRAM or
IWRAM bytes: the base cartridge retains 6,184 bytes of main stack, 2,756
bytes of free EWRAM and its 11,088-byte largest IWRAM overlay. The 6,144-byte
stack gate and 120×80 minimum remain unchanged.

## Rejected uniform-group hypothesis

The shipping scaler stops testing for uniform groups after the first
textured group in a row. Among the groups remaining after that point, a
diagnostic sample found 21.6% uniform in Sewers, 11.2% in Graveyard and
25.3% in Cathedral. The bounded experiment changed only the general loop's return
branch to continue those tests throughout each row.

The experiment passed all 710 pixel/ABI cases. Its mixed-group full-size
fixture improved from 994,640 to 914,640 cycles across 20 calls, but equal-
and split-lane textured fixtures each regressed from 1,013,040 to 1,080,240
cycles across 20 calls. Complete ordinary routes rejected the tradeoff:

| Profile-free ordinary windows | Baseline pooled FPS | Experiment pooled FPS | Baseline work ms | Experiment work ms |
|---|---:|---:|---:|---:|
| All 24 movement windows | 25.282355 | 25.152000 | 33.545307 | 33.708564 |
| Six Sewers / Graveyard / Cathedral windows | 21.751918 | 21.598465 | 39.365152 | 39.343126 |

Pooled FPS uses total drawn/video frames; mean work uses total measured
cycles/work samples. The six-window sample counts differ (567 versus 565),
so the small work-mean reduction does not establish faster complete frames.
Drawn frames fell from 567 to 563 across the same 1,564 video intervals.
The experiment is fully reverted. No 3D speedup or steady-30-FPS claim
follows from this pass.

The ordinary script retains every line of `gba/harness/scripts/3d_census.txt`
except lines beginning with `profile `. Its SHA-256 is
`3f3c9c6901344595153dcc7d7528a8a1fcc02cd838a6344fd13479ec13f36a8e`.
Diagnostic profiles are used only to identify hot work and are kept separate
from these ordinary timing measurements and deterministic draw-all replays.

Raw local evidence is under
`/workspace/scratch/cddd6904d0b2/followup-evidence/floor-20261209/`:
`upscale-target.log`, `upscale-negative.log`, `probe-call-cost.log`,
`base-ordinary.log`, `up2-repeat-ordinary.log` and
`up2-repeat-results.json`. The separate rectangle candidate's 3D validation
is in `rect-final-ordinary-difficult.log` and `rect-final-results.json`; it
does not belong to the rejected upscale experiment.
