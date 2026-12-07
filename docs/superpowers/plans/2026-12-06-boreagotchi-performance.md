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
  The inherited build measured 24 FPS. A clean exact-parent rebuild with
  the same Talk configuration as the final build measures 23.7 FPS,
  30.0 logic ticks/s, and 36.3 ms mean / 47.5 ms maximum work.
- [x] Profile repeated ground tile lookup, clipping, and copy work.
- [x] Implement only a measured optimization and compare its pixels with
  the previous renderer, including clipped tiles and lighting changes.
- [x] Rebuild and run Chapter 4 with ARM GCC 13.2 and mGBA 0.10.5; record
  frame rates, work times, artifact hashes, and `make -C gba sizes`.

## Task 2: Shared character preparation

Files: `core/src/portrait.c` and focused body-sprite tests.

- [x] Confirm that repeated sliced-body requests decode a resident look
  even when an existing pending job or stand-in consumes no new look.
- [x] Move look reconstruction to the branches that actually start a job
  or render synchronously, preserving keys, scheduling, and cache order.
- [x] Verify reduced decoding plus identical images/job progression for
  hits, misses, pending jobs, changed looks, stages, and stand-ins.
- [x] Measure the combined GBA build after Task 1; distinguish each change
  from the baseline and retain the other port build/memory checks.

## Task 3: Hoof rendering or gameplay improvement

Files: `sequel/slice/` and its focused tests.

- [x] Inspect Studio controls and field rendering for a concrete defect or
  avoidable cost; the inspected controls are already intentional/tested.
- [x] Reproduce a specific field raster bottleneck before changing it.
- [x] Implement the smallest exact-output improvement with output parity
  checks and the existing slice/save/relief regression suite.
- [x] Measure the GBA slice where practical, then build affected ports.

## Integration and review

- [x] Review each scoped diff, then obtain an independent combined review.
- [x] Run `make -C core -j8 test` and `make -C core check-gen` once against
  the completed changes; run the affected platform gates and journeys.
- [x] Record commands, measurements, source IDs, and limitations in a
  benchmark report; update `ROADMAP.md` with completed work.
- [x] Fetch main and prepare the reviewed descendant without discarding
  concurrent work. Publish with an expected-head, non-forced update.
- [x] Rebuild and check all eight playable builds. The release package's
  `BUILD_SOURCE.json` records the final published head and download hashes.

## Review focus

Ground run boundaries, negative/clipped coordinates, framebuffer alignment,
light changes, body-cache invalidation and in-flight edits, stage-dependent
looks, renderer parity, integer limits, and console resident memory margins.
Do not infer save or gameplay coverage from framebuffer comparisons alone.

## Baseline and known external limitation

The base's native suite passes 1,933 tests; the final suite passes 1,934.
The matched default original GBA comparison is 23.7 → 27.5 drawn FPS. The
26 FPS regression floor passes, while the 30 FPS goal remains open. Hoof's
PS1 controller CI can fail before boot because upstream
removed the pinned emulator archive from the download catalogue. A local
checksum-verified copy remains usable. That external download failure is
separate from game regressions; retries alone do not repair it.

The actual terrain renderer preserves all compared pixels. Shared body
preparation preserves request images and job/slice state at the same
allowance. Combined GBA movement captures show different complete sprite
facings in 42/360 normal samples and 6/360 fixed-allowance samples. Review
found no missing or partial character, or changed terrain/camera/UI pixels.
The precise earlier cache request behind the six diagnostic differences
was not traced; complete combined frame identity is not claimed.

PS2 workflow 47726704380 passes all six jobs on runtime source `f14170a8`,
including controller progression on the shipping original ISO and Hoof's
cold-boot save. Detailed measurements, hashes and limits are in
`docs/benchmarks/boreagotchi-optimization-2026-12-06.md` and its JSON record.
