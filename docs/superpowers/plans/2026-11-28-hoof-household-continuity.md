# Sequel Household Continuity Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make switching, mortality, annual progression and membership moves
produce coherent, immediately saveable world state.

**Architecture:** Reuse the existing C99 campaign/resident transitions, factor
read-only world validation, and stage at most two resident records plus the
small household/campaign before committing. Keep HFW1 and HFP1 unchanged.

**Tech Stack:** C99, strict GCC warnings, UBSan, existing native CI.

**Spec:** `docs/superpowers/specs/2026-11-28-hoof-household-continuity-design.md`

## Global Constraints

- Home owns member needs; campaign owns actor skills.
- An unsaved generation of zero is valid in memory; encoded generations start at one.
- Permanent death uses reserve, not health. Retain deceased household history.
- No heap allocation, roster-sized scratch, wire-format growth or first-game changes.
- Keep existing policy inputs and all previously committed work.

## Review Focus

- Live home health disagrees with registry health during selection or aging.
- Death/move removes a middle entry with a reciprocal social partner.
- Away members, actor outside this home, zero and large person IDs.
- Failure after validation must not partially change resident, home or campaign.
- Pending/exhausted timelines and torn writes must not resurrect, duplicate or spend lives twice.

### Task 1: World commands and integration

**Files:** `sequel/prototype/world.[ch]`, new `world_actions.[ch]` and
`test_world_actions.c`; existing rehearsal/world-journal tests and prototype CI;
prototype README, preproduction handoff and ROADMAP.

**Interfaces:**
- `int hoof_world_valid(const HoofWorld *, const HoofResident *, size_t capacity)`
- `int hoof_world_select(HoofWorld *, HoofResident *, size_t capacity, uint32_t id,
  uint32_t event, unsigned relation, unsigned transfer, unsigned travel, int authorized)`
- `int hoof_world_death(HoofWorld *, HoofResident *, size_t capacity, uint32_t id,
  uint32_t event, int authorized)`
- `HoofAgeResult hoof_world_year(HoofWorld *, HoofResident *, size_t capacity,
  uint32_t id, uint32_t year, uint32_t event, unsigned danger, unsigned medicine,
  unsigned rare, int authorized)`
- `int hoof_world_move(HoofWorld *, HoofResident *, size_t capacity, uint32_t id,
  uint32_t household, uint32_t event, unsigned flags, unsigned wage_skill, int authorized)`
  Arrival settings apply only to this home; for other destinations both are zero.

- [x] Add behavioral tests and observe failures against non-mutating stubs:
  selection rejects home health 0 despite resident health 100, and accepts the
  inverse; mortality removes the middle member, clears a social peer to idle,
  retains ancestry, leaves NPC life budget at 100 and actor death at 99/pending;
  annual burden uses home health; moves preserve current needs and full homes
  reject without mutations; repeat events, pending and invalid inputs reject.
- [x] Implement validation and bounded commands. Test unsaved generation 0,
  empty home, away residents, IDs above 65535 and actor outside the home.
- [x] Exercise journal save/load around death, selected interrupted writes and
  succession; verify replay rejection and research continuity. Update rehearsal
  integration to use world commands without manual slot edits.
- [x] Add the new suite to Hoof CI, run the exact workflow shell with strict C99
  and UBSan. Expected: every suite reports zero failures.
- [x] Run `make -C core -j8 test` and `make -C core check-gen`.
  Expected: zero failures and byte-identical generated outputs. Report absent
  console toolchains; use GitHub build evidence for separate console status.
- [x] Review the full change independently, resolve substantive findings, update
  handoff docs with measured evidence, commit and fast-forward the existing PR16
  branch with a fresh-head check. No force push or premature main merge.

## Verification record

All 15 strict C99/UBSan suites passed 41,283 checks. The unchanged shared core
passed 1,840 tests and check-gen. Independent review found no implementation
defects. Its living-candidate exhaustion coverage gap was resolved in the
existing world test; removing the exhaustion guard in a temporary mutant
produced the expected failure, and the real implementation passed.

Console toolchains were unavailable locally. Upstream commit 6a9097a passed
GitHub Core/Dreamcast-host, GBA and PS1 CI. The new commit requires its own CI.
