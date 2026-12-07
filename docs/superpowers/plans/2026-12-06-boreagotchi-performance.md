# BOREagotchi and Hoof performance pass

## Goal and scope

Continue the owner's request to improve and optimize BOREagotchi TIME! in
HELLVILE PARK, Universe's Hoof, and their GBA, PS1, PS2, and Dreamcast ports.
The separate `bore2` project is outside this work. The owner's latest scope
correction and continuation request are the specification for this pass.

Base: `e2c1b24042a4f30d0ede36b9abe440888a08740c` on `origin/main`.

## Architecture and tools

Keep the existing C99 game cores, fixed-size caches, and platform adapters.
Use measured bottlenecks to choose small exact-output optimizations. Shared
changes must build on the affected consoles; target speed claims require
emulator measurements. Host timings are supporting evidence only.

## Global constraints

- Preserve content, save formats, controls, character counts, resolution,
  rendering detail, simulation cadence, and deterministic output.
- Do not allocate in rendering hot paths or grow resident memory without
  measuring the GBA and PS1 budgets.
- Preserve concurrent work. Publish verified changes to main without force.
- Confine this pass to the BOREagotchi repository and its games and ports.
- Record regressions and unresolved limitations honestly; a build is not a
  gameplay validation and an emulator result is not a hardware measurement.

## Task 1: Original GBA park rendering

Files: `gba/src/overworld.c`, directly related GBA renderer helpers, and
focused regression/profiling fixtures if needed.

- [x] Reproduce Chapter 4 park slowdown on the existing ROM and toolchain.
  Expected: 30 logic ticks/s, 24 drawn FPS, 36.3 ms average work.
- [ ] Profile repeated ground tile lookup, clipping, and copy work.
- [ ] Implement only a measured optimization and compare its pixels with
  the previous renderer, including clipped tiles and lighting changes.
- [ ] Rebuild and run Chapter 4 with ARM GCC 13.2 and mGBA 0.10.5; record
  frame rates, work times, artifact hashes, and `make -C gba sizes`.

## Task 2: Shared character preparation

Files: `core/src/portrait.c` and focused body-sprite tests.

- [x] Confirm that repeated sliced-body requests decode a resident look
  even when an existing pending job or stand-in consumes no new look.
- [ ] Move look reconstruction to the branches that actually start a job
  or render synchronously, preserving keys, scheduling, and cache order.
- [ ] Verify reduced decoding plus identical images/job progression for
  hits, misses, pending jobs, changed looks, stages, and stand-ins.
- [ ] Measure the combined GBA build after Task 1; distinguish each change
  from the baseline and retain the other port build/memory checks.

## Task 3: Hoof rendering or gameplay improvement

Files: `sequel/slice/` and its focused tests.

- [x] Inspect Studio controls and field rendering for a concrete defect or
  avoidable cost; the inspected controls are already intentional/tested.
- [ ] Reproduce a specific field raster bottleneck before changing it.
- [ ] Implement the smallest exact-output improvement with output parity
  checks and the existing slice/save/relief regression suite.
- [ ] Measure the GBA slice where practical, then build affected ports.

## Integration and review

- [ ] Review each scoped diff, then obtain an independent combined review.
- [ ] Run `make -C core -j8 test` and `make -C core check-gen` once against
  the completed changes; run the affected platform gates and journeys.
- [ ] Record commands, measurements, source IDs, and limitations in a
  benchmark report; update `ROADMAP.md` with completed work.
- [ ] Fetch main, preserve concurrent commits, and publish verified work.
- [ ] Refresh playable downloads for builds actually rebuilt and checked.

## Review focus

Ground run boundaries, negative/clipped coordinates, framebuffer alignment,
light changes, body-cache invalidation and in-flight edits, stage-dependent
looks, renderer parity, integer limits, and console resident memory margins.
Do not infer save or gameplay coverage from framebuffer comparisons alone.

## Baseline and known external limitation

The base's native suite passes 1,933 tests. Its original GBA Chapter 4 park
draws 24 FPS. Hoof's PS1 controller CI can fail before boot because upstream
removed the pinned emulator archive from the download catalogue. A local
checksum-verified copy remains usable. That external download failure is
separate from game regressions; retries alone do not repair it.
