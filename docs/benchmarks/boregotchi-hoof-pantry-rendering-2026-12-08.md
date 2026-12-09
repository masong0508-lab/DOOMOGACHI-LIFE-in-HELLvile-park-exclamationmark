# Pantry play and renderer continuation — December 8, 2026

This pass covers **original BOREagotchi TIME! in HELLVILE PARK** and
**Universe's Hoof**, with GBA, PlayStation, PlayStation 2 and Dreamcast as
the existing console targets. The starting main commit is
`7dda6e0e007c0423ae3ab12a6039639147d37a9b`.

The [machine-readable measurements](boregotchi-hoof-pantry-rendering-2026-12-08.json)
retain local component source IDs, ROM hashes, ordinary timing windows,
PS1 provenance and decoded Hoof shopping/compatibility state. Final combined
CI runs, source trees and artifact hashes belong to the associated integration
pull request. A local component pass does not substitute for that gate.

## Hoof: a paid pantry trip

After filing the relief receipt, open Home Together at the house and use
Left/Right to reach **Home Pantry**. The existing four home choices remain
on their own page. **Buy 2 food (12 funds)** uses the active adult's existing
Shop activity for one real household day. Opening funds must cover the
purchase; later wages or kitchen gifts cannot finance it retroactively.
The pantry must have space for both portions and the active adult must be
present and capable after ordinary daily costs.

The shopper spends the existing five activity energy after the ordinary
ten-energy daily cost. They cannot also earn wages, research, socialize or
take a separate meal activity that day. Other residents follow their actual
needs. The result displays their activities and the final funds/food, which
can include the other resident's wages, meals or the existing seeded kitchen
return. Cancellation and refused purchases leave game state untouched.

The actual GBA route goes from day 3 to day 4, food 4 to 6 and funds 98 to
95: Riley buys two portions for twelve funds and Jules earns nine. Riley
records Shop activity 3 and energy 53; Jules records Work activity 6 and
energy 40. The new result clears the previous save notice until START saves
it. [Native-resolution pantry and result captures](../media/hoof-pantry/README.md)

Local feature verification:

- All 15 existing prototype suites and the strict slice UBSan and
  ASan/UBSan suites pass. The new transaction suite has 578 checks; the real
  controller/save-feedback/bounds suite has 3,231, including PlayStation
  button labels. An independent reviewer repeated the sanitizer suite.
- The GBA cartridge completes 62 controller processes and 256 captures.
  All 40 named timing windows measure 30.0–30.3 drawn FPS. These are finite
  windows; their rounded rates do not establish every possible scene.
- Eight plausible wrong shopping saves with repaired nested checksums fail
  the independent wire-state checker. The controller routes cover held and
  simultaneous page/confirm input, both cancellation paths, explicit saving,
  reopening and live-state resaving after a cold boot.
- The earlier `7dda6e0` cartridge loads and resaves the actual shopping
  checkpoint, advancing generation 24 to 25. The feature cartridge then
  loads and resaves that output to generation 26. Household and field/music/
  story bytes are unchanged, and the notebook captures match.

The checkpoint remains 512 bytes with existing HFS1/HFX1–HFX5 layouts and
Shop activity 3. The menu uses a previously unused padding byte and remains
eight bytes. With matched GCC 13.2.1 builds, the isolated feature adds
1,628 ROM-content bytes and no IWRAM or EWRAM. Its ROM hash and the older
cartridge's hash are recorded in the measurement JSON.

The final combined local cartridge has SHA-256
`322e12b557e22cf5b1408ccd2c3ea95d579e852a3003a6782e92ad019477cbdb`.
Because its bytes differ after the renderer changes, the entire 62-process
journey and both compatibility boots were rerun. All 64 processes pass;
all 262 common PNGs and 32 flash images match the isolated feature exactly,
with no missing or extra captures. The same forty timing windows pass at
30.0–30.3 drawn FPS. The combined ROM payload is 5,855,684 bytes, with
25,116 bytes of IWRAM, 150,116 bytes of EWRAM, 112,028 free EWRAM bytes and
6,884 bytes of main-stack capacity. The measured stack high-water mark is
2,768 bytes. The smaller 3D overlay does not change Hoof's static RAM usage.

Hoof's current authored text is English only. This supplies/work choice
does not complete the larger M1 shops, pets and interiors milestone.

## Original PS1: preserve resident tiles at the viewport edge

The old billboard viewport test used only the two upper corners for its
horizontal bounds. Camera pitch can move a lower corner into the viewport
while both upper corners remain outside. The corrected production path
gathers bounds from all four projected corners during its existing safety
scan. Geometry, projection calls, facing, UVs, colour, transparency, depth
order, camera and Normal/Near distances are preserved.

The host fixture enters the production billboard path with explicit
projected vertices. It verifies emitted packets and texture requests as
well as the viewport decision. With the old renderer, it detects 436
falsely rejected tiles; with the correction, all 20,468 cases and 179,904
checks pass. Independent review repeated both the passing and negative
runs. This is post-projection coverage, not an emulation of GTE arithmetic
or a console FPS benchmark. Existing near/far and saturation guards are
preserved by source review; the new sweep does not replace their tests.

The local full original disc includes Talk and the required intro. All 37
PS1 build-tool tests, 768 existing draw-distance host checks and the R3000
instruction-set check pass. The real PCSX-Redux body route covers 96
consecutive walking/running frames in four directions: 45 immutable body
UIDs, 761 body observations and 548 inside the viewport, with no missing
on-screen VRAM or primitive checks. The first-person route covers 128
Normal/Near observations. Its paired distance, far plane, angle, cell,
face, polygon and sprite counts match the local baseline.

| Local finite first-person window | Baseline FPS / worst gap | Corrected FPS / worst gap |
| --- | ---: | ---: |
| Normal idle | 29.92 / 50.0 ms | 29.92 / 50.0 ms |
| Normal turning | 30.00 / 50.0 ms | 29.92 / 66.7 ms |
| Near idle | 30.00 / 50.0 ms | 30.00 / 50.0 ms |
| Near turning | 29.92 / 66.7 ms | 29.92 / 66.7 ms |

Observed CPU work averages 21.781 ms before and 21.787 ms after, with the
same 39.089 ms peak. This is a visibility correction with essentially
unchanged performance, not a whole-scene speed improvement. Normal turning
has one additional 66.7 ms gap in the corrected finite window.

The local compiler is Debian MIPS GCC 14.2; the matched baseline has
80,192 bytes of stack headroom and the correction has 80,272, against the
unchanged 73,728-byte gate. These numbers are not comparable with the
earlier CI compiler's 74,992-byte result. The pinned SDK, official Redux
build 516, archive/executable/OpenBIOS hashes and complete local source
identity are recorded in JSON. SDL offscreen/EGL is used because this host
cannot create Xvfb sockets. An initial parallel launch failed in OpenBIOS
before loading the game EXE; that log is retained. Both matched discs
subsequently complete the first-person route sequentially.

## Original GBA: remove duplicate texture-miss work

The ARM face renderer already masks the texture ID and tests its cache
entry. Its old miss helper repeated those operations and saved scratch
registers that the caller immediately overwrites. The renderer now calls
the same THUMB texture resolver directly, preserving all live callee-saved
state. This saves forty ROM/IWRAM bytes and raises main-stack reserve from
6,152 to 6,192 bytes, against the unchanged 6,144-byte gate. EWRAM usage
does not change.

The independent ARM face oracle now includes real cartridge texture-cache
misses. All 8,704 cases pass: the 8,192 warm-cache cases are cycle-identical,
and each of 512 misses saves exactly 27 emulated cycles. Deliberately skipping
the miss resolver passes all old cases and fails at the first new miss case.
An independent reviewer rebuilt and reran the oracle on the frozen ROMs.

All 5,890 complete combat replay frames match the baseline across 255
windows and 510 image/sequence-hash lines. Publication completes on VBlank
scanlines 161–225, and the 120×80 minimum 3D image remains unchanged.

| Ordinary shipping-ROM pool | Baseline drawn FPS | Miss-helper removal | Mean work before / after |
| --- | ---: | ---: | ---: |
| All 24 moving views | 25.273 | 25.273 | 33.561 / 33.567 ms |
| Six difficult views | 21.741 | 21.727 | 39.214 / 39.324 ms |

Whole-scene speed remains effectively flat for this small memory recovery.
Cathedral third-person peak work increases from 51.3 to 52.7 ms in this
paired route. Faster cache misses do not establish a scene-FPS gain.

### Outdoor columns and the final combined GBA result

The outdoor riser path also keeps its projected edge in an already
callee-saved register across the flat draw instead of calculating it again.
The incoming cell still supplies the signed floor height. Two terminal
column stores are removed because no reader uses them before the completion
path overwrites them. This saves another sixteen ROM/IWRAM bytes. The full
pass recovers **56 bytes**, bringing main-stack reserve to **6,208 bytes**;
the 6,144-byte gate and 2,756 free EWRAM bytes are unchanged.

The existing face test now also executes 1,024 independent three-cell
outdoor rays. Equal floors, drops, risers, different eye heights, clipped
windows, both DDA axes and both pages lead into a door fallback. Constant
texels isolate scalar geometry, while the checker verifies every pixel on
both pages, all 47 context words, resumed DDA state, fourteen sprite clip
slots, counters, input/guard bytes and the ARM ABI. All cases pass, including
an independent rebuild/run. Deliberately losing the saved projected edge
passes the face cases but fails the new column cases. The terminal-store
removal is supported by dataflow review and full-scene replay; the narrow
column fixture ends at a door rather than a terminal wall or sky edge.

The isolated column cases take 1,171,519 to 1,166,437 cycles in total. The
existing 3,520 flat and 710 upscale cases remain cycle-identical. The final
5,890-frame combat replay retains every image and sequence hash, the same
VBlank bounds and the 120×80 floor.

| Final ordinary shipping-ROM pool | Baseline drawn FPS | Final drawn FPS | Mean work before / after |
| --- | ---: | ---: | ---: |
| All 24 moving views | 25.273 | 25.263 | 33.561 / 33.545 ms |
| Six difficult views | 21.741 | 21.727 | 39.214 / 39.278 ms |

The pooled maximum remains 76.8 ms. These ordinary scenes are effectively
flat, with slightly lower drawn rates. Memory recovery and reduced work in
the tested helpers are the demonstrated gains; steady 30 drawn FPS remains
unmet. Per-window and rejected-experiment measurements are retained in JSON.

Two further experiments were rejected: rebalancing the paired-span unroll
spent 32 of the recovered IWRAM bytes without improving the difficult pool,
and weighting wall demand in the four existing VRAM texture slots slightly
regressed both ordinary pools. Neither experiment is in production.

## Integration and continuing objectives

The restored baseline passes 2,005 native tests, 258 scripted runs and 24
journeys at the two supported native geometries. The new PS1 host fixture
is added to the existing native CI job using the pinned SDK headers. All
four console workflows must verify the final proposed source before merge.
PS1, PS2 and Dreamcast Hoof routes include actual controller purchases and
cold-boot live resaves, with their serialized card state decoded separately
from the on-screen result. Their execution results belong to the final CI
record, not the local GBA counts above.

Dreamcast's evidence upload now retains the relief, supper, routine, care,
care-restored, pantry and final raw VMU images, household logs and decoded
state alongside its screenshots. The matching checkout's
`dc/hoof/check_flycast.py` can rerun against the downloaded `build/hoof`
directory. Independent review checked every required input path.

Local sanitizer runs disable LeakSanitizer because this host runs under
tracing; address and undefined-behavior checks stay enabled. The CI hook
does not disable LeakSanitizer. No timing gate, memory limit or timeout is
weakened. None of these finite emulator routes proves full campaigns,
physical-console performance or universal steady 30 drawn FPS. Library,
Talk, Studio/Concert, household depth, loading/storage latency and the
existing story/music/translation backlog remain in the
[objective ledger](../PORT_OBJECTIVES.md).
