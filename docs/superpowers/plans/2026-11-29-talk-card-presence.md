# Talk, card recovery and household presence implementation plan

> **For agentic workers:** Use superpowers:executing-plans to implement these
> tasks in order, with a fresh whole-change review before publication.

**Goal:** Reduce redundant GBA panel work, recover PS2 card access after a
transient sync failure, and connect Hoof departure/return to household activity.

**Architecture:** Keep each existing subsystem and its wire/storage contracts.
Change only panel traversal, interpretation of an incomplete card poll, and a
new event-boundary command over the existing household presence flag.

**Tech Stack:** C99, native GCC with sanitizers, ARM GBA/mGBA, PS2SDK and the
existing GitHub Actions build/acceptance workflows.

**Spec:** `docs/superpowers/specs/2026-11-29-talk-card-presence-design.md`

## Global constraints

- Preserve content, assets, population capacities, IDs and save formats.
- GBA pixels and panel invalidation behavior must remain identical.
- No new GBA runtime buffers or panel fields.
- Failed PS2 operations must not start writes or claim success.
- Hoof presence does not change membership, employment, control or daily history.
- Publish normal commits directly to main after review; never force-push.

## Review focus

- Sparse high panel IDs and dense masks retain ascending processing order.
- A hole excludes only a fully contained operation; boundary touches stay exclusive.
- A failed card RPC cannot authorize an operation, and real removal still clears readiness.
- Departing a member preserves reciprocal historical social actions until the next day.
- Stale, pending, no-op and malformed presence commands leave all state unchanged.

## Task 1: Recover PS2 memory-card access

Files: `ps2/src/memcard.c`, `ps2/tests/memcard_mock_test.c`, `ps2/README.md`.

- [x] Add same-card load and save recovery assertions after `fail_sync_once`.
- [x] Run the existing PS2 libmc host command; observe the recovery failures.
- [x] Return failure on `MC_RPC_ERROR` before changing `mc_formatted`.
- [x] Run the libmc and journal gates, including 512 KiB payload checks.
- [x] Record evidence and commit this independently reviewable fix.

## Task 2: Add Hoof household presence command

Files: `sequel/prototype/world_actions.{h,c}`, `test_world_actions.c`,
`test_rehearsal.c`, `README.md`.

Interface: `int hoof_world_presence(HoofWorld *, HoofResident *, size_t,
uint32_t id, uint32_t event, int present, int authorized)`.

- [x] Add departure/return, unchanged-state rejection, checkpoint and daily activity tests.
- [x] Replace rehearsal's direct presence edit with public commands; require band
  masks `0x1b`/`0x1f` and duet masks `0x20`/`0x24`.
- [x] Observe missing-command failure, then implement the validation and flag change.
- [x] Run all 15 strict C99/UBSan workflow suites and record counts.
- [x] Update documentation and commit.

## Task 3: Traverse only shown GBA panels

Files: `gba/src/panel.c`, `gba/tests/panel_route_test.c`, `.github/workflows/ci.yml`,
GBA performance documentation.

- [x] Preserve a baseline normal ROM, deterministic ROM and Talk profile.
- [x] Add a host fixture around actual `panel.c`; test pixels, frame lifecycle,
  holes, sparse/dense masks, clipping, nesting and spoiled captures.
- [x] Record baseline traversal work and deterministic Talk frames.
- [x] Replace both linear bit-position scans with ascending set-bit iteration.
- [x] Run the fixture, native panels, real GBA Talk checks, exact deterministic
  frame comparison and matching normal-ROM profiles; retain only a measured gain.
- [x] Add the focused host fixture to CI, document measured limits and commit.

## Task 4: Review, publish and deliver

- [x] Run the relevant native suites and generated-file check.
- [x] Request independent review of the complete diff and evidence.
- [ ] Resolve material findings, check fresh remote main, publish without force.
- [ ] Verify core/GBA/PS1, Dreamcast, PS2 and Hoof workflow outcomes.
- [ ] Package verified game artifacts with exact source revisions and checksums.
