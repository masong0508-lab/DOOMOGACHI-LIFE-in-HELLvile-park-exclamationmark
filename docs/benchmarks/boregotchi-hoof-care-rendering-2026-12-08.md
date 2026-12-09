# Creator controls, household recovery and GBA drawing — December 8, 2026

This continuation starts at main `4fd2cd453667ad98777db16fd1b97066ee343201`
and covers the original BOREagotchi TIME! in HELLVILE PARK and Universe's
Hoof. The measurement file identifies the combined production source by
file hashes and local implementation commit. The associated pull request
supplies the exact integration head, source tree, console workflow results
and downloadable builds. Local measurements below use
Arm GNU 13.2.Rel1 / GCC 13.2.1 and libmGBA 0.10.5.

## Playable changes

The original creator consumes handled GBA SELECT+A / SELECT+B undo and redo
chords. Releasing either button first, or both together, keeps the current
editor row and draft. A later independent SELECT still opens the turntable;
fresh A/B, section jumps, review, naming cancellation and discard still
work. The section tip uses the existing translated controller formatter,
including Dreamcast's START+Y mapping.

The Dreamcast family runner selects a native X/Y counterpart for the
handheld-specific chord script. Its SELECT alias still sends physical
START+Y. Native comparison preserves all 12 scene assertions, 480 frame
hashes and seven captures, with 404 prompt bars and no clipping or unavailable
button labels. The actual physical Dreamcast route remains part of the
Flycast integration gate. A dispatcher regression checks that overrides and
Dreamcast-only routes are selected once and each receives two fresh runs;
the shared native/GBA script retains the physical handheld release cases.

All three release-order regressions failed before the change. The ordinary
GBA cartridge also failed the new controller route before the fix and passes
after it. Native creator/review checks retain story gating, editing existing
residents, shared-home identities and full/cached redraw equality.

Hoof's Home Together menu gains **Rest and eat (2 food)** after the relief
receipt. Down twice selects it. It spends one day and both present adults'
featured activities; each receives 40 fullness, 35 energy and four health
after the existing daily costs. Social needs fall normally and neither
participant also works or researches. Rejections and cancellation are
atomic. Supper stays first, routine second and Up from the default still
selects Maybe tomorrow. The result displays actual Full / Health / Rest
values and retains manual-save feedback.

The recovery uses existing REST history, needs, food, day and event serial.
HFS1 stays 512 bytes, HFX1–HFX5 and their reserved tail are unchanged. An
actual previous-cartridge read/resave and new-cartridge reload preserved
the care effects, actor, location, fieldwork, witnesses, music and relief
credits. See the [care screenshots and isolated checks](../media/hoof-home-care/README.md)
and [household rules](../HOUSEHOLD_PLAY.md), including severe-hunger ordering.

## Why the rectangle change was retained

An ordinary Library diagnostic charges 21.3% of sampled CPU cycles to the
existing narrow-rectangle routine. The sampled calls include 510 three-pixel
wide, 121-pixel high stripes. Rectangles whose two endpoints occupy adjacent
words can load/store those words together while retaining their byte masks.
Reusing dead caller-saved endpoint registers reduces each call's register
spill from 36 to 24 bytes. The larger-interior path can also omit its now
unreachable zero-word check.

The independent oracle executes the shipping ARM routine against a scalar
pixel contract over all 96 KiB of VRAM. It covers widths 1–240, byte
alignments, heights 1–160, both framebuffer pages, untouched neighbouring
pixels, the inactive page, stack guards, SP and registers r4–r11. A baseline
self-comparison correctly fails the optional improvement requirement.

| Isolated cases per cartridge | Baseline cycles | Candidate cycles | Change |
| --- | ---: | ---: | ---: |
| All narrow cases, 1,176 | 2,294,897 | 2,195,656 | −4.324% |
| Adjacent-word subset, 160 | 200,880 | 146,480 | −27.081% |
| Other cases, 8,424 | 51,466,101 | 51,466,101 | Unchanged |

All 9,600 cases pass for both the original and Hoof cartridges. These helper
figures describe the sampled cases; ordinary play measurements determine
the scene-level result.

## Ordinary Library result

The same shipping-cartridge controller script measures two 600-tick windows,
without profiling or deterministic draw-all mode. Both retain 30.0 logic
ticks per second. The complete scene, books, characters, animation and text
remain present.

| Window | Baseline drawn FPS | Candidate drawn FPS | Mean work ms, before → after | Peak work ms, before → after |
| --- | ---: | ---: | ---: | ---: |
| Library lobby | 24.1 | 25.7 | 36.9 → 35.7 | 50.2 → 49.2 |
| Library shelf | 22.0 | 22.7 | 39.4 → 38.4 | 50.4 → 52.6 |

The shelf's observed peak rises despite its lower mean work. Both windows
remain below steady 30 drawn FPS; this does not claim every frame got faster.
The reference is the previously merged build, including its unchanged-text
Library cache and corrected VBlank publication.

## Complete images and 3D limits

The deterministic Library route matches all 648 frames in 37 windows.
Publication completes at scanlines 161–224. The combat route matches all
5,890 frames in 255 windows, including each held/released input frame, with
publication at scanlines 161–225 and the unchanged 120×80 minimum. Both
per-frame hashes and aggregate sequences match the frozen reference.

The difficult ordinary 3D windows preserve the census's preceding route
transitions and remove only profiling commands. Sewers, Graveyard and
Cathedral first/third-person pooled drawn FPS changes from 21.751918 to
21.741357. Mean measured work changes from 39.365152 to 39.213663 ms, with
different sample counts. This is effectively flat whole-scene performance.
All existing 20 FPS, 29 logic-TPS and 120×80 gates pass in that sample.

A separate uniform-group upscale experiment was rejected after ordinary
play became slower. Production floor/upscale code remains unchanged. Its
new independent 710-case full-VRAM/ABI guard, and deliberate missing-store
negative control, are described in the [upscale evidence](gba-upscale-checks-2026-12-08.md).

## Combined verification and memory

The proper full native command, `make -C core -j4 test`, passes 2,005 tests,
258 scripted runs and 24 journeys at 240×160 and 320×240. The shared Hoof
suites also pass independent strict-C99/UBSan review, including 949 care
outcomes/guards and 2,184 controller/text/save checks. The isolated care
change additionally passed ASan/UBSan with leak detection disabled because
the local ptrace environment prevents LeakSanitizer from running.

The combined Hoof cartridge passes 58 controller processes. Its 38 named
timing windows, including 34 walking windows, measure 30.0–30.2 drawn and
logic frames/ticks per second. All 242 captured PNGs are byte-identical to
the isolated care build. Those finite routes do not establish every future
Hoof scene's timing.

| GBA memory | Previously merged | Combined continuation |
| --- | ---: | ---: |
| Original main-stack capacity | 6,184 B | 6,152 B |
| Original EWRAM free | 2,756 B | 2,756 B |
| Largest original IWRAM overlay | 11,088 B | 11,088 B |
| Hoof ROM content | 5,853,252 B | 5,854,112 B |
| Hoof IWRAM used | 25,084 B | 25,116 B |
| Hoof EWRAM used | 150,116 B | 150,116 B |
| Hoof main-stack capacity | 6,916 B | 6,884 B |

The original's unchanged 6,144-byte main-stack gate still passes, with only
eight bytes above that reserve requirement. Future IWRAM additions need
space reclaimed first. No memory or performance acceptance limit was
relaxed. Hoof's largest observed stack use in the journey is 2,768 bytes.

## Console integration gates

The current PS1 Hoof disc builds locally, passes its R3000 ISA check, and
contains its verified boot entry and 692,224-byte executable. The local
workspace has no PCSX-Redux/OpenBIOS/Xvfb installation, so actual controller
and card validation runs in the source-specific console workflow.

The existing console journeys now exercise care after supper and routine:

- PS1 selects the third choice, checks physical card needs/resources, keeps
  the rollback block, cold-boots, resaves live RAM and compares notebook images.
- PS2 checks saved care effects independently of serial logs, verifies that
  reading plans does not write the card, and resaves restored live RAM. Its
  seven home processes retain the separate routine-versus-R1 equivalence check.
- Dreamcast checks VMU generations 9/10 and 10/11, retained prior records,
  one care event, restored live payload and unchanged notebook images.

GBA CI includes the physical creator chords, rectangle/upscale oracles and
Library/combat VBlank publication routes. The pull request's CI, Dreamcast,
PS2 and Hoof workflow runs are the final exact-source integration evidence.
These emulator checks do not replace physical-console playthroughs.

## Reproducibility and remaining objectives

[Machine-readable measurements, source hashes and log hashes](boregotchi-hoof-care-rendering-2026-12-08.json)
identify each frozen cartridge. The original shipping cartridge is
`4caac24a9952307455cfb4d17b1b82fc9b4d54b10401e72ebfc3d06110ae1b15`;
the combined Hoof cartridge is
`76a8f5f75943a23a291c690a0a07177bf6c54b1726a4e52c62c0b0b9b17ecd7b`.
CI toolchains may emit different binary hashes; use their source tree and
their own artifact checksums when identifying downloaded builds.

The [objective ledger](../PORT_OBJECTIVES.md) keeps steady 30 FPS throughout,
long saves/loading, broader household editing, story/music/translation,
Hoof's larger terrestrial campaign, and physical hardware verification
active. This continuation preserves the existing camera, facing, geometry,
actors, draw distance, save recovery and foreign-save protection.
