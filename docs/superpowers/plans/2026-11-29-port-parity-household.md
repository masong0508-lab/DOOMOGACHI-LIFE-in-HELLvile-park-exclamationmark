# Console parity and household recovery implementation plan

> **For agentic workers:** Use `superpowers:executing-plans` for inline implementation and one fresh final whole-change review. Continued implementation and normal direct publication to `main` are already authorized.

**Goal:** Remove discarded PS1 combat work, render correct PS2 shadows and let hungry sequel households recover from an empty pantry.

**Architecture:** Keep the existing PS1 sort and add a conservative early filter; reuse PS2's existing palette shading; add a fallback to the sequel's existing shopper selection. Each task is independent and adds no runtime buffers or save fields.

**Tech Stack:** Existing C99 core, native host tests, PS1 and PS2 backend fixtures, strict C99/UBSan sequel suites, four-port GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-11-29-port-parity-household-design.md`.

## Global Constraints

- Preserve authored content, assets, save layouts, capacities and all recovered main/sequel history.
- Use C99 and existing state; no runtime allocation, permanent buffers or production test hooks.
- Keep PS1 at least 73,728 bytes below stack top. Pass current GBA RAM/stack gates.
- Preserve PS1 billboard membership, stable rounded-distance order, image callback order, cap, flash/thermal flags and third-person player index.
- Preserve PS2 image transparency, scale clamping, flip, silhouette, shadow offset, foreground draw order and viewport presentation.
- Keep shopping at 12 funds/two servings/one action, existing well-fed preference, physical eligibility, feeding priorities and HFH1 layout.
- Report work-count and host evidence accurately; no inferred FPS, console sequel playability or PS2 release-readiness claim.
- Publish a normal, non-forced update directly to current main after verification and independent review.

## Review Focus

- PS1 coordinates exactly at the radius and `(R,1)` survive; axes at R+1 are excluded without changing ties or cap behavior (Task 1).
- PS1 null images and third-person body preserve callback and player indices after early rejection (Task 1).
- PS2 transparent texels and clipped shadows preserve untouched background; silhouette affects foreground only (Task 2).
- Hungry-adult fallback does not displace an eligible well-fed shopper or let a child/away/weak/exhausted member shop (Task 3).
- Sequel resource conservation, one-action scheduling and save/reload recovery match uninterrupted play (Task 3).

## Task 1: PS1 conservative billboard prefilter

**Files:** `core/src/combat.c`, new `ps1/tests/combat_cull_test.c`, `.github/workflows/ci.yml`, related verification notes.

**Interfaces:** Exercise actual static `combat_view_sprites(DoomoView3D *)` by including combat.c in a PS1-selected host fixture. Link real fixmath; wrap `fx_dist` only in the fixture. Add no production API.

- [x] Add a host fixture that asserts the far-forward actor is omitted without a distance call, radius/near-tie survivors have correct order, null images and cap/body behavior hold. Preserve a separate baseline/candidate transcript mode for broader deterministic layouts.
- [x] Build against unchanged source and confirm the discarded-work assertion fails while visibility controls pass.
- [x] Add strict signed axis comparisons against `INT2FIX(30 * CELLU)` before projection in the PS1 path only; keep the existing radial check and sort.
- [x] Run the fixture with sanitizers; compare old/new billboard and callback transcripts across boundary, seeded and map-derived layouts; record call-count savings separately. Expected: exact transcript match and fewer calls in distant layouts.
- [x] Add the focused host gate to existing PS1 CI; review the full native/generation results and commit the task locally.

## Task 2: PS2 image shadow parity

**Files:** `ps2/src/game2d.c`, `ps2/tests/game2d_present_test.c`, `.github/workflows/ps2.yml`, `ps2/README.md`.

**Interfaces:** Existing `plat_image`, `plat_shade_rect`, `ps2_indexed_fb` and GS recording fixture. Test-owned palette mapping only; no production state.

- [x] Add explicit black/color/transparent/foreground assertions and independent output-pixel cases covering scale 1–4 (plus clamping), flip, silhouette, interior/edge/fully-offscreen positions.
- [x] Run the existing presenter host command from `.github/workflows/ps2.yml` and confirm expected shadow failures on unchanged code.
- [x] Replace the opaque gray shadow rectangle with the existing level-5 palette shade operation.
- [x] Run the presenter fixture under ASan/UBSan, retaining existing 480i/480p and upload checks. Run the other existing PS2 host checks needed for this backend. Expected: all tests pass without sanitizer reports.
- [x] Record results and commit the task locally.

## Task 3: Sequel empty-pantry recovery

**Files:** `sequel/prototype/household.c`, `sequel/prototype/test_household.c`, `sequel/prototype/README.md`.

**Interfaces:** Existing `hoof_home_day`, `capable`, need order and HFH1 encode/decode. No public-interface change.

- [x] Add a solo adult fixture (hunger40/energy80/health80/funds12/food0): day1 shops leaving two servings/funds0; day2 eats, hunger56/food1. Add mixed adults, hungry dependent, eligibility/funds boundaries and save/reload cases.
- [x] Compile/run the household command from `.github/workflows/hoof-prototype.yml`; confirm solo/dependent recovery assertions fail on unchanged source while compatibility controls hold.
- [x] Prefer an eligible well-fed adult, otherwise choose the first capable hungry adult in existing order. Retain all shopping effects and later scheduling.
- [x] Run all 15 strict C99/UBSan prototype suites using the workflow commands. Expected: zero failures, including world/journal/command suites.
- [x] Document the behavior and verification, then commit locally.

## Integration and publication

- [x] Update ROADMAP and the appropriate port notes with completed changes and exact limits; retain the measured GBA performance priorities for the next pass.
- [x] Run `make -C core -j1 test check-gen` after the final source changes. Expected: all native tests, scripts, journeys and generation checks pass.
- [x] Obtain an independent complete-change review using the spec, plan, evidence ledger and full diff against3407e5e; resolve material findings.
- [ ] Confirm remote main, preserve concurrent commits, push normally to main, and check exact-commit Core/GBA/PS1, Dreamcast, PS2 and Hoof CI plus game artifacts.
- [ ] Deliver the new verified builds and a durable game-only package, with clear prototype/experimental status and measured performance limits.

## Local evidence, November 29

- Restored baseline `3407e5e9`: `make -C core -j1 test check-gen` completed with 1,879 unit tests, 248 scripted runs, 24 journeys at both resolutions, and generated files current.
- PS1: unchanged source failed 12 discarded-distance assertions. Updated collector passes 510 checks over 308 frames with ASan/UBSan. The 2,901-line renderer-input/callback transcript matches the baseline byte for byte. Total fixture distance calls fall from 15,126 to 3,586; these are synthetic/placement work counts, not FPS.
- PS2: prior renderer failed 132 of 540 assertions. Updated renderer passes all 540, including 432 image cases/33,177,600 pixels. Adjacent 1,000-case blit, 210,916-check upload suppression and renderer-source parity checks pass.
- Hoof: prior scheduler failed 26 of 645 household assertions. Updated scheduler and all 15 strict C99/UBSan suites pass 41,376 checks.
- The local executor runs under ptrace, so LeakSanitizer cannot finish its process scan. Local ASan runs disable only leak scanning (`ASAN_OPTIONS=detect_leaks=0`); address/undefined-behavior checks remain active. CI retains default sanitizer settings. Neither changed renderer allocates memory.
- Independent whole-change review of the complete implementation against `3407e5e9` found no critical or important issues. The reviewer independently rebuilt the three focused suites, checked the game palette entries and compared the PS1 transcripts. Two documentation wording issues were corrected. Pinning the seeded transcript digest in future CI is a nonblocking follow-up; explicit boundary/order/cap regressions already run in CI.
- The review's unverified items are explicit publication/build gates: final native/generation results, exact-commit console builds and RAM limits. Host evidence does not establish console FPS, physical PS2 behavior or console sequel playability.
- The fresh final-source `make -C core -j1 test check-gen` run completed successfully: 1,879 unit tests, 248 scripted runs, 24 journeys at both resolutions, generated files and language packs current. Exact-commit console builds and artifact provenance remain delivery gates after the authorized main update.
