# BOREagotchi and Hoof optimization pass — December 6, 2026

Game source: `f14170a8dca6863f86a325dd668f6231b8b73d48`, based on
`e2c1b24042a4f30d0ede36b9abe440888a08740c`. The later review changes affect
comparison tools and documentation. They do not change the game binaries.
This pass covers BOREagotchi TIME! in HELLVILE PARK and Universe's Hoof and
their GBA, PS1, PS2 and Dreamcast ports.

## What changed

The original GBA overworld groups adjacent equal ground cells. It clips the
ends of each run once and reuses each loaded tile row across aligned copies.
Mixed ground, raised cells and halfword-aligned destinations retain their
existing paths. The new ARM loop occupies 52 bytes of resident IWRAM.

The shared body renderer reconstructs a resident's appearance only when a
new render job or an immediate render consumes it. Repeated requests for a
pending job or an existing stand-in avoid that work. Cache keys, touch order,
invalidation and the sequence of slices at the same allowance are unchanged.
No new persistent cache or allocation was added.

Hoof rejects horizontal surfaces that cover no raster rows before computing
their horizontal projection. Visible surfaces keep the same fixed-point
projection, winding and rasterizer. The isolated GBA change costs 16 ROM
bytes and no EWRAM or IWRAM.

## Original GBA: matched build comparison

Both sides use ARM GNU Toolchain 13.2.Rel1, the default original-game build
including Talk, and mGBA 0.10.5. The baseline recompiles the exact parent
source with the final build configuration. An earlier recovered baseline
used different inherited Talk objects; its 24.0 FPS result is historical and
is not used to attribute this optimization's gain.

| Chapter 4 park build | Drawn FPS | Mean work | Maximum work |
| --- | ---: | ---: | ---: |
| Exact parent, same configuration | 23.7 | 36.3 ms | 47.5 ms |
| Ground optimization alone | 24.0 | 35.7 ms | 41.7 ms |
| Ground plus deferred body preparation | 27.5 | 33.8 ms | 37.7 ms |

The combined build draws about **16% more frames**, with **6.9% less mean
work** and **20.6% less worst-frame work** in this window. Logic remains
approximately 30 ticks/s. The steady 30 drawn FPS target remains open. The
Chapter 4 regression now requires 26 drawn FPS: the matched parent fails
and the final build passes with 1.5 FPS of measured margin.

The full `make -C gba test` target passes. The real ARM renderer also matches
144 synthetic terrain/viewport/light cases, and the new copy loop passes
480 pixel, guard-byte and register/stack preservation cases. A normalized
movement replay matches all 360 frame hashes for the ground-only change.

### What pixel equivalence establishes

The shared body change separately produces 4,716 identical request records
and 3,329 identical slice events, including image bytes, image identities,
job state and completion. Appearance reconstruction falls from 1,434 calls
to 273. Native Chapter 4 and chapter-overview runs match 3,210 frame hashes
and 74 screenshots at both native resolutions.

The combined GBA replay is not byte-identical at every tick. In the normal
adaptive mode, 42 of 360 samples differ within the complete player sprite;
the faster build presents the new facing sooner. With the existing fixed
slice allowance, six samples differ within one NPC or the player. Movement
segments between sampled windows still use normal catch-up drawing, so their
body-request histories can differ. Review found no missing character, partial
sprite, or changed terrain, camera or UI pixels in these intervals. These
results establish unchanged painters and complete poses, rather than a claim
that different frame budgets produce identical pose readiness at every tick.
The precise earlier cache request responsible for the six fixed-allowance
differences was not traced.

## Hoof: a smaller improvement at an existing 30 FPS

The isolated renderer comparison covers 20 Riley/Jules walking windows and
1,600 logic ticks. All windows remain at 30.0 drawn FPS. Pooled work falls
from **20.434941 to 20.310823 ms**, a **0.607% reduction** or about 2,082
emulated ARM cycles per work sample. Peak work falls from 28.566122 to
28.482080 ms.

Nineteen of the twenty window averages improve. One return-to-stage window
increases by 0.108455 ms and contains different work-sample counts across
its boundaries. The pooled result uses actual completed-work samples
(1,598 before and 1,599 after), rather than assuming one per logic tick.
This is additional CPU margin, not a higher frame-rate tier.

All 72,160 native camera/shelter comparisons, 790 moving mGBA frame hashes
and 17 screenshots match. Ten focused clipping/work fixtures pass after
six recorded baseline failures. The complete slice suite passes UBSan and
ASan/UBSan; LeakSanitizer was disabled because this environment rejects its
ptrace-dependent run. The final combined cartridge passes seven existing
relief/reload processes, with all seven measured walks at 30.0 FPS.

## Memory and console checks

| Build | Result |
| --- | --- |
| Original GBA | 259,748/262,144 bytes EWRAM on both matched builds. IWRAM use rises from 25,736 to 25,792 bytes, including alignment. Main-stack headroom is 6,208 bytes, above the unchanged 6,144-byte gate. |
| Hoof GBA | 1,155,700 bytes active ROM, 150,500 bytes EWRAM, 24,656 bytes IWRAM and 7,344 bytes main-stack headroom. |
| Original PS1 | Required intro, all 25 overlays, MIPS-I/disc/resource checks and 78,624 bytes below stack top. Actual disc boot, controller, memory-card save and reload pass. |
| Hoof PS1 | Fresh disc passes the twelve-boot field/rehearsal/card-corruption/peg-watch/song journey. Measured walking windows remain 30 FPS. |
| Original PS2 | The shipping ISO passes Play! boot and Qt virtual-controller scene progression against its idle control; the recorded ISO hash matches the download. Progressive viewport and separate diagnostic checks also pass. |
| Hoof PS2 | Fresh shipping disc passes controller navigation, saving and cold-boot recovery in Play!. |
| Original Dreamcast | Fresh CDI with required intro passes the bakery/inventory route across two boots. The persisted VMU has valid records, 170 free blocks and no leaks. |
| Hoof Dreamcast | Fresh CDI passes six boots covering both witnesses, relief handovers, one-time payment, read-only epilogue restart and guest play. |

The full original native target passes **1,934 unit tests**, scripts and
journeys. `check-gen` confirms the generated files, language tables and
slider scripts are current. PS2 workflow
[47726704380](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/47726704380)
passes all six jobs on the game source above. Hoof prototype CI
[47726704382](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/47726704382)
also passes. Artifact provenance and the finite scope of these checks are
recorded in the accompanying machine-readable validation report.

## Repeating the focused GBA comparison

Save the baseline ROM and its `arm-none-eabi-nm -n` symbols, then run:

```sh
make -C gba test-ow-ground OW_GROUND_BASE=/path/before.gba
```

This target explicitly builds the default original-game variant. The test
resolves each ROM's symbols and uses checked free EWRAM above its linked
data for scratch storage. It rejects missing or insufficient scratch space.
Symbol files must belong to their ROMs; the tool does not checksum-match
them automatically.

For tick-based movement comparisons, `--sync-keys --nm MATCHING.nm` is an
explicit harness option. It clears historical VBlank key latches when
releasing a synchronized tick, including sampled `vhash-seq` ticks. Ordinary
harness runs and the game's controller code keep their existing behavior.

## Remaining limits

These are measured emulator routes and host regressions, not physical-console
or complete-campaign certification. Original GBA park rendering is still
below 30 drawn FPS. Original PS2 remains experimental. Hoof remains the
United Park field study. Save layouts and existing content are unchanged.

The existing remote PS1 journey bootstrap can still fail before emulator
launch because the upstream pinned PCSX-Redux archive was removed from its
active catalogue. Local checks use the previously retained archive with its
unchanged SHA-256 pin. Retrying an unavailable upstream file is not evidence
that the remote journey passed.
