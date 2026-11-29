# Hoof First Playable Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Deliver the documented home/footprint/lab journey as a saved, playable GBA slice, with a measured original-game Talk optimization.

**Architecture:** A portable mission model owns world, roster and specimen state. An isolated GBA frontend uses the existing terrain renderer and input loop. A two-bank save adapter persists one versioned envelope; original-game builds retain their identities and content.

**Tech Stack:** C99, existing GBA engine, ARM GCC 13.2/newlib 4.4, mGBA 0.10.5, Python harness, native ASan/UBSan.

**Spec:** `docs/superpowers/specs/2026-11-29-hoof-first-playable-design.md`

## Global Constraints

- Direct-main development/publication is already authorized. Preserve all prior history and content.
- No original asset, population-capacity, ID, save-layout, or boot-name changes.
- Keep HFW1 and all prior prototype wire formats unchanged. New envelope HFS1=512 bytes.
- Fixture roster=2; existing HOOF_WORLD_MAX=1000 and finite playable lives=100 remain unchanged.
- Hide the life counter above 10. No forced death, early coordinates or Parkship.
- Separate GBA object variant, filename, game code and HFSV trailer; original DMSV remains.
- No original-game harness commands in Hoof. Never overwrite foreign or corrupt-only storage.
- No weakening memory, timing, correctness or required CI gates.

## Review Focus

- Restart after pickup or delivery must keep sample identity/owner and prevent duplicate credit (Tasks 1,2,3).
- Switching at home cannot teleport a carried sample or change the 100-life budget (Tasks 1,3).
- Torn/foreign/absent flash must preserve prior readable state and never auto-reset source data (Tasks 2,3).
- Rejected work at the wrong site, out of order, or without resources must mutate nothing (Task 1).
- Input held across dialogs and save returns must not trigger duplicate actions or unusable navigation (Task 3).

## Execution and ownership

Root owns integration, save adapter, workflow, docs and publication. Independent
workers may own the mission model, frontend, and narrow dialogue optimization in
disjoint files; root alone stages/commits to avoid shared-index races. All workers
read their task brief and the spec; final independent review covers integration.

### Task 1: Portable footprint journey

**Files:** create `sequel/slice/slice.h`, `slice.c`, `test_slice.c`.
**Consumes:** current world_actions, household, campaign and research APIs.
**Produces:** the exact HoofSlice types/signatures/constants in the spec.

- [x] Write native journey tests before implementation. Assert initial 20 materials,
  one transfer14, stock14, three distinct survey actions=60/stock8, one delivery
  archive20/stock6, three analysis actions=80/stock0. Replay delivery changes nothing.
- [x] Prove missing/no-op implementation fails; implement transactions and the
  authored map/POIs, preserving invariants through movement and home presence.
- [x] Test founder completion, second-person completion, switch while carrying,
  wrong locations/order/serial, full/empty resources, serial exhaustion, walls,
  out-of-map movement, rejected input and whole-state immutability.
- [x] Test every envelope truncation and single-bit corruption, valid restart at
  collection/delivery/completion, impossible specimen/flag/research joins, unchanged
  destination on decode failure. Implement explicit HFS1 encoding around HFW1.
- [x] Run strict C99/UBSan, ASan where supported, and existing 15 prototype suites.
- [x] Root reviews and commits this independently tested model.

### Task 2: Two-bank slice storage and GBA flash isolation

**Files:** create `sequel/slice/slice_save.h`, `slice_save.c`, `test_slice_save.c`,
`sequel/slice/gba_save.c`; modify `gba/src/save_flash.c` with sequel-only hooks.
**Consumes:** Task1 encode/decode and 512-byte record. Existing flash read/write.
**Produces:** portable bank callbacks and `hoof_gba_load(HoofSlice*)`,
`hoof_gba_save(HoofSlice*)`; load statuses EMPTY=0, LOADED=1, CORRUPT=-1,
IO=-2, FOREIGN=-3. Save returns1 only after verified readback.

- [x] Write real-code recovery tests with fake byte storage only at I/O boundary:
  empty, two valid generations, every torn prefix, bad CRC, read errors, failed
  write/readback, equal generation, wrap and wrong-size/foreign records.
- [x] Watch missing/no-op storage fail. Implement bounded staging and atomic live
  replacement. Latest invalid bank must not damage an older valid generation.
- [x] Add DOOMO_HOOF_SLICE-only flash trailer selection and bank classification.
  Scan before writes; foreign original data blocks mutation. Preserve original
  compiled behavior and stream API when the define is absent.
- [x] Native fixture tests cover storage policy; real emulator tests in Task3
  prove the concrete flash layout. Record sector/stack use.
- [x] Root commits verified storage with its tests.

### Task 3: Playable GBA cartridge and normal-input journey

**Files:** create `sequel/slice/game.h`, `game.c`, route scripts under
`gba/harness/scripts/hoof/`, and `sequel/slice/test_gba.py`; modify
`gba/Makefile`, `gba/src/main.c`, `.github/workflows/hoof-prototype.yml`;
create `sequel/slice/Makefile` and `README.md`.
**Consumes:** Task1 model and Task2 load/save APIs. `hoof_game_init(void)` and
`hoof_game_frame(uint32_t)` are the separate main-loop entrypoints.
**Produces:** `make -C gba hoof` → `gba/build/hoof.gba`; `make -C gba test-hoof`
→ deterministic normal-input restart/corruption/foreign-save evidence.

- [x] Add harness expectations for a missing Hoof ROM/boot; observe failure.
- [x] Add isolated DOOMO_HOOF_SLICE build variant, game code BHFE, title HOOF,
  and separate object/output names. Keep normal and deterministic original ROMs.
- [x] Build readable title, contiguous district, collision, visible footprint,
  resident avatar, contextual A activity, notebook, home switch/rest and explicit
  save. Use edges for actions and show rejected/save-error reasons clearly.
- [x] Use the existing map buffer, terrain textures and body sprites. Display
  specimen provenance and institutional progress identically at home and lab.
- [x] The root implements multi-process harness scenarios using only pad inputs;
  restart at collection, delivery, completion and after latest-bank corruption.
  Assert original save bytes unchanged when supplied to Hoof.
- [x] Inspect screenshots at 240x160 and measure actual 30Hz timing, flash use,
  linked memory and high-water. Fix usability failures before publication.
- [x] Add required host model/storage tests and Hoof GBA artifact workflow. Original
  workflows must continue to build their ordinary game images.
- [x] Root commits the verified executable/integration.

### Task 4: Original-game Talk startup optimization

**Files:** `core/src/talk_safe.c`, existing Talk safety tests only initially.
**Consumes:** published baseline ROM and exact startup profile in
`/tmp/doomo-talk-startup.mKfsT0` (tick448=90.8ms).
**Produces:** behavior-identical lint scanning with no extra buffers or RNG change.

- [x] Add focused boundary fixtures before patch: normalized slash, allow phrase
  plus later forbidden match, partial-word rejection, separated/joined hyphens,
  variable-space child-room phrase, leading/trailing wildcards and empty handling.
- [x] Record baseline fixture results and exact normal-ROM startup timing. This
  is a performance change: behavioral fixtures pass both versions; the measured
  cost establishes the regression, rather than a contrived failing value test.
- [x] For nonempty/non-leading-wildcard count_word rules, reject a different first
  character before wordch_at. Likewise short-circuit exact allow phrase scans.
- [x] Run focused/full core tests, normal Talk timing and complete 523-frame
  deterministic parity. Record all windows, including any regression, honestly.
- [x] Root reviews and commits if behavior is identical and measured cost improves.

### Task 5: Review, publish and deliver

- [ ] Run the task-specific gates, all existing Hoof suites, core/sanitizers,
  generated-file checks, original GBA gates and whole-change independent review.
- [x] Address review findings, preserve all baseline content and record scope/limits
  in PREPRODUCTION, ROADMAP, GBA docs and new slice README.
- [ ] Publish normal commits directly to main using expected-head validation.
- [ ] Verify exact-head hosted original GBA/PS1/DC/PS2 and Hoof builds. Download
  actual game artifacts and compare checksums against tested local ROMs.
- [ ] Package Hoof GBA plus original four-port games with launch/save instructions,
  per-image provenance, SHA256SUMS and evidence; save a durable download.

## Local verification checkpoint

The first four tasks are implemented and independently reviewed. Both native
sanitizer configurations pass 9,768 model and 2,612 journal checks. The fifteen
existing Hoof suites pass 41,458 checks. The final ROM passes fifteen separate
normal-input emulator processes after the compass-radius review correction.
The original core passes 1,881 unit tests, 248 script runs and 24 journeys at both
resolutions. Generated files are current, and the original GBA save, old-save,
cut-save and disappearing-card checks pass. Talk timing and complete 523-frame
pixel parity are recorded in the committed benchmark files. Hosted verification
and artifact delivery follow publication; their receipts live with the release
package and the session progress ledger.
