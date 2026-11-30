# GBA 120x80 wall, flat and scaler optimization implementation plan

> **For agentic workers:** Use superpowers:executing-plans or superpowers:subagent-driven-development task-by-task. Verify each change before integrating on main; do not create a divergent release branch.

**Goal:** Reach approximately 30 genuinely drawn FPS in the GBA 3D levels at 120x80 or higher, including both Bone maps and both cameras.

**Architecture:** Profile and optimize the existing height raycaster and Mode 4 in-place presentation. Retain independent paired wall samples, the same material/light arithmetic and the full map; make the wall, flat and scaler changes independently measurable. Start from the current main, not an older working tree.

**Tech stack:** ARM7TDMI ARM assembly, C, Mode 4 VRAM, existing engine test ROM and headless mGBA CI.

**Spec:** docs/benchmarks/gba-half-resolution-milestone-2026-11-30.md and docs/benchmarks/gba-120x80-arithmetic-2026-11-30.md; owner instruction: wall rendering, floor rendering and framebuffer upscaling are the next targets, 120x80 non-negotiable.

## Global constraints

- Full-screen rendering >=120x80 at all times; no 96x64, 80x54 or 60x40 runtime fallback. Higher tiers remain available.
- Keep all independent paired wall samples, existing texture sampling/lighting, camera projection, horizon, map geometry, actors, gameplay logic, sound, HUD and non-GBA behavior. Cathedral/Capital horizons remain 14/20 (Max 26).
- Do not change existing FPS gates, count logic ticks as rendered frames, or hide failures. Existing 21 FPS gate is interim only.
- Preserve >=6144 bytes main stack reserve, existing overlay/RAM limits and all prior commits. No extra full framebuffer. Commit only isolated verified changes to main; no force push.
- Match deterministic reference pixels at equal tier and scene/tick; timing changes can alter frame selection, so compare fixed state rather than unrelated screen captures.

## Verified starting evidence (not an optimization result)

Main 7425b3e2eacc861df9a1fe6889af6a17a6184a9f; GBA job 142140357747, workflow run 46501481585. ROM compiled; ET upscale ok; all 24 census windows observed 120x80, no sticky floor violation. Combat FPS quality gate failed. 4/24 windows >=22 FPS and 1/24 >=29.5 FPS. Cathedral first/third 17.1/17.5; Capital first/third 17.6/19.1. Cathedral mean work 48.9/46.9ms; Capital 49.4/44.7ms. GBA has approximately 33.5ms per 30 Hz frame; the existing profiling report uses a more conservative 30ms work target. Normal ROM overlay: 3D 10132 bytes, slot 10304 (172 free), stack 6244 (100 above required). Do not assume room for large unrolled loops.

Cathedral first-person sampled cycle shares: r3d_column_asm 10.4%, r3d_flat_loop 5.9%, r3d_up2_rows 5.1%, ba_face 4.2%, ba_flat 2.7%, vid_blit 3.5%. Cathedral third: 10.7%, 6.5%, 4.9%, 4.6%, 2.9% respectively for column/flat/up2/face/flat setup. Cloud Nine first: ba_face 12.6%, r3d_up2_rows 10.0%, vid_blit 6.8%. These are sampled shares, not promised speedups. Source: https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/46501481585.

## Review focus

Test odd and short wall runs, split wall lanes crossing a texture edge, extreme pitch/near horizon and changing light groups, doors/lifts and roof transitions, clipped/offset viewports and full-page mixed-pair scaling with guards. Ensure exact-tier screenshots and overlay/stack budgets remain intact.

### Task 1 — Wall rasterization and DDA

Files: gba/src/r3d_loops.s (r3d_column_asm, ba_face, .Lba_split_u, PAIRPX, FACEBODY), gba/src/r3d.iwram.c (C boundary/reference paths), gba/enginetest/et_blittest.c (renderer tests).

- [ ] Record per-map same-tier baseline and distinguish ray traversal, face setup and pixel loops; use the existing profiling run as initial evidence.
- [ ] Extend engine coverage with paired wall output vs independently calculated two texels, including lengths 1, 2, 3, 7, 8, 9 and 80, grazing/clamped U, different colormaps and clipping/door/lift cases. Demonstrate the test detects intentionally changed lane sampling.
- [ ] Optimize one verified hot path at a time: hoist invariant loads/coordinates across face work where proven unchanged, remove redundant per-span work, and consider small unrolling only with measured overlay headroom. Keep the existing two independently sampled lanes and exact signed rounding.
- [ ] Rebuild ROM and engine ROM; run the exact CI wall/engine/census and visual checks. Retain only changes with cycle reductions in target windows and matching reference outputs.

### Task 2 — Floor/ceiling runs

Files: gba/src/r3d_loops.s (FLATLOOP, FLATPX, ba_flat, r3d_flat_loop); gba/src/r3d.iwram.c (flat, C reference path); gba/enginetest/et_blittest.c.

- [ ] Characterize runs in both directions, four-row interpolation, 16-row distance-light refresh, far average-color selection, K-table guard reads, one-row/odd runs and extreme pitch. Use fixed-point reference outputs, including negative slopes and unsigned wrapping.
- [ ] Measure frequency of short runs, textured blocks and far-color groups. Remove redundant setup/refresh loads where invariant, then investigate a bounded store-loop optimization for far groups. Do not move light refresh boundaries, change the 768/1400 cutoff, or change arithmetic/texel selection. Avoid whole-screen caches or approximations.
- [ ] Execute parity/guard tests and repeat both-camera census. Measure separately before combining with walls.

### Task 3 — Exact 120x80-to-240x160 framebuffer scaler

Files: gba/src/video_loops.s (r3d_up2, r3d_up2_rows, DUP_PAIR), gba/enginetest/et_blittest.c (et_upscale_test), gba/src/r3d.c (plat_view3d call site), gba/src/video.c (Mode 4 page ownership).

- [ ] Add a dedicated full-screen scaler fixture: 60 source halfwords x 80 rows (120 independent palette pixels per row); fill with unequal and equal paired indices; independently assert all 240x160 output pixels, page-end guard, and retain existing offset/narrow/odd-width tests. Validate guard sensitivity and wrong-lane mutation before optimizing.
- [ ] Investigate incremental bottom-up source/destination row-end pointers to eliminate the two per-row MLA calculations, while retaining the right-to-left overlap-safe traversal and 4-halfword groups. Reuse the current overlay footprint where possible. Measure actual cycles; this is a small candidate, not a promised major win.
- [ ] Profile larger gains separately: reduce packed-pixel expansion overhead and redundant VRAM transfers without an intermediate buffer. The existing r3d_up2 already writes both output rows with STM, and vid_blit is a separate image/HUD routine, not assumed to be a framebuffer copy. Do not switch BG2 affine scaling globally: native-resolution UI and viewport semantics must remain intact.
- [ ] Run full-page parity tests (all 38,400 output pixels), partial view tests, real VRAM engine tests, memory checks and census; compare same-tier scene captures.

### Task 4 — Integration and release validation

- [ ] Run make -C gba test, make -C gba test-3d, make -C gba test-3d-census and make -C gba profile-all in the supported toolchain; also run the complete existing CI workflow (including engine ROM, quality mode FPS, visual clarity and memory checks).
- [ ] Compare exact-revision FPS, work average/P99 and profiler shares for both Bone cameras and all 24 census windows; verify sticky floor status and fixed-state visual parity.
- [ ] Preserve existing 21 FPS gate; intermediate 22/24 FPS and final 30 drawn FPS are tracked explicitly. If the gate fails, report it and continue profiling; no resolution downgrade.
- [ ] Verify main ancestry, exact CI artifacts and ROM hashes. Only describe a build as optimized/verified once measurements establish it.

**Status:** Investigation and plan only; no renderer changes in this documentation commit. Local checkout, devkitARM and mGBA were unavailable in the planning session; no new local ROM, pixel-parity or speed result is claimed.
