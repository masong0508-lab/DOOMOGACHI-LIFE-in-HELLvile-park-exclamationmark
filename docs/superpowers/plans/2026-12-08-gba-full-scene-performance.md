# Complete-scene GBA performance follow-up

> For agentic workers: use Superpowers systematic debugging and verification before completion. Record a measured cause before changing the renderer.

**Goal:** Continue toward 30 drawn frames per second in BOREagotchi TIME! and Universe's Hoof while keeping every visible character, turning pose and scene element.

**Architecture:** Retain the current C99 cores, fixed memory budgets, complete-view renderer and saved-game formats. Profile the published cartridge, optimize the measured hot paths, then compare actual ARM output and normal-timing gameplay against that same baseline.

**Tech stack:** ARM GNU 13.2.Rel1, libmGBA 0.10.5, native C tests, existing PS1/PS2/Dreamcast CI.

**Specification:** The owner's continuing sprite-rendering and GBA-performance request in this conversation. Only the original BOREagotchi game and Universe's Hoof are in scope. Published baseline is `f1cb940d0516d6e5c9e1b8edec337e8b6f3772ff` (tree `3a074b58935bd85ec23b7ed0a2abddb6a0c0212f`).

## Constraints and review focus

- Preserve scene content, visible sprites/shadows, animation/facing scheduling, resolution, controls, simulation cadence and save formats.
- No workload-based sprite omission, stale-view replay or reduced visibility as a speed fix.
- Respect the existing GBA ROM, EWRAM, IWRAM, stack and scratch limits. Record `make -C gba sizes` for both games.
- Keep output comparisons and speed measurements separate. Use ordinary cartridge timing for gameplay FPS; do not claim synchronized screenshot probes are performance evidence.
- Check clipped/odd-aligned spans, transparent edges, all light levels and draw modes, changing camera and scene transitions for any affected path.
- Fetch main before publication, preserve concurrent changes, and publish without force. The user has already authorized publication to main.

## 1. Recover and measure the baseline

- [x] Restore the documented compiler/emulator versions and build both baseline ROMs.
- [x] Preserve ROM, ELF, map, symbols and source IDs outside the working build directory.
- [x] Run native baseline checks: 1,956 passed, zero failures; generated files current.
- [x] Reproduce night-park/invaded movement and cathedral first/third-person slowdown, including work-time profiles.

The original clean ROM exactly reproduces the prior delivered SHA-256. The
standard Hoof target has a different hash; its 718 differing bytes are linker
veneers or branches relocated to the same final functions. Its source, remaining
code/data and memory budgets match. Keep the supported `make -C gba hoof`
configuration as the before/after baseline for this pass.

## 2. Complete-scene 2D work

Primary ownership: `gba/src/overworld.c`, `gba/src/ow*`, directly related pixel helpers and focused harness tests.

- [x] Identify the specific costly operations in normal movement windows.
- [x] Establish an exact-output regression probe for the proposed change before implementation.
- [x] Change one measured hot path at a time; retain only demonstrated gains.
- [x] Verify framebuffer identity, character continuity and improved ordinary movement timing.

## 3. Cathedral 3D work

Primary ownership: `gba/src/r3d*`, focused 3D oracle/profile scripts.

- [x] Profile the same first/third-person route on the baseline.
- [x] Identify and test a specific bottleneck without changing scene detail or draw distance.
- [x] Implement the smallest useful change and verify exact frame/state output.
- [x] Rerun affected 3D views, including movement, camera turns and clipped geometry.

## 4. Integration and delivery

- [x] Review the combined diff independently, resolve concrete issues and rerun affected gates.
- [x] Check both ROM memory budgets; run native tests, sanitizers and generated-source checks as applicable.
- [x] Record before/after numbers, hashes and remaining gaps in a benchmark report and `ROADMAP.md`.

The reviewed implementation and local validation are complete. Production
scope is GBA only; shared-core and other-port source hashes are unchanged.
Landing requires the normal repository CI on the proposed descendant, a
fresh main fetch, and publication without force. The PR and release manifest
record the actual landing commit, CI runs and downloadable builds.

## Measured outcome and next constraint

The final ordinary route passes all eighteen original movement floors.
Invaded-night turns are 29.3 FPS and night-park running is 29.0 FPS; cathedral
remains 21.6/22.3 FPS. Hoof keeps a two-refresh cadence in all forty measured
windows, with about 5.4% lower overhead-view work. Full-scene rendering is
preserved. The [benchmark](../../benchmarks/gba-full-scene-2026-12-08.md)
records all windows, tests, memory limits and rejected experiments. Steady
30 FPS throughout is still an open performance goal.
