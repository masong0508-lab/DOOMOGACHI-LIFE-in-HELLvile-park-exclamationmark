# Family care and combat detours implementation plan

> **For agentic workers:** Use `superpowers:subagent-driven-development` to implement the two tasks and review each, then review the complete change. The owner has already authorized continued implementation and direct publication to `main`.

**Goal:** Make household care honest and warning days actionable, while removing unused combat work on every port.

**Architecture:** Reuse the Family menu's existing presence check. Separate helping departure eligibility from eligibility to finish a trip, and avoid random warnings for the current helper. Guard only the unused chase angle calculation; retain all surrounding simulation side effects.

**Tech Stack:** Shared C99 core, native gcc runner/tests, GBA/PS1/Dreamcast/PS2 CI.

**Spec:** `docs/superpowers/specs/2026-11-28-family-care-combat-design.md`.

## Global Constraints

- Preserve save formats, resident capacities, content, assets, menu indices and mature/minor safety gates.
- Use C99 and fixed-size existing state; no hot allocations or new permanent buffers.
- Keep the PS1 full EXE at least 73,728 bytes below the stack top. Check actual GBA RAM and stack gates in CI.
- Retain the 30 fps / 33 ms performance target; operation counts alone do not establish an FPS improvement.
- Publish by a normal, non-forced update of `main`, preserving concurrent commits and the sequel tree.

## Review Focus

- An away, sleeping or beach resident and the active avatar receive no in-person care effects (Task 1 scene tests).
- At-home residents, ghosts and pool members retain their successful care feedback (Task 1 positive controls).
- Warning targets remain home through every helper entry point; other eligible helpers and immediate help still work (Task 1 API tests).
- The LIFE chunk can restore a trip already underway and clears any pending warning. If a story hook then warns the helper before they return, the ordinary return reward and rescue must remain available (Task 1 transition tests).
- Melee holds and detours must preserve strafe/RNG order across AI types (Task 2 differential state/frame evidence and pursuit regression).

## Task 1: Household care and warning-day continuity

**Files:** Modify `core/src/fp_family.c`, `core/src/family.c`, `core/tests/test_fp_family.c`, `core/tests/test_family.c`.

**Interfaces:** Consume existing `care_present`, `family_disaster_target`, `away_can_`, helper and scene APIs. Add no public API or save field. Preserve physical eligibility for `family_away_return`; apply the warning rule to departure/selection only.

- [x] Add scene regressions for beach, sleep, away and active-avatar refusal, with bond, social need, neglect and care flag unchanged; retain at-home resident/ghost/pool success.
- [x] Add API regressions for random warning selection, warned-member departure/selection, immediate help, rescue and return rewards when an existing trip has a warning.
- [x] Run the new tests against unchanged production code and record expected failures.
- [x] Gate `MA_CARE` with `care_present`; use concise feedback. Exclude away helpers from random warning candidates and apply a shared departure predicate to helper dispatch/selection without changing return eligibility.
- [x] Run `make -C core -j1 test check-gen`, inspect feedback at 240x160 and 320x240, and record results. Commit the task after fresh verification and review.

## Task 2: Skip discarded chase angles

**Files:** Modify `core/src/actor.c`; use existing `core/tests/test_combat.c` and native scripts for behavior verification. A small standalone verification utility is allowed only if it keeps test instrumentation out of production code.

**Interfaces:** Read existing private `ai_move[idx]`; preserve `demon_walk(int idx, int want)` and all callers. No added state or runtime telemetry.

- [x] Record baseline angle call counts, full frame hashes, and actor, private AI, and RNG digests for all 24 census movement inputs and Mayhem using isolated native instrumentation. Check the expected map and camera and 130 live combat ticks in each census replay. Dismiss the Undercroft content note in both independent native sessions.
- [x] Guard the `fx_atan2(dy, dx)` calculation when `ai_move[idx]` is nonzero, retaining all switch side effects.
- [x] Verify identical behavior digests and fewer angle calls; run the existing wall-pursuit regression and full core suite. Record exact observed counts, without extrapolating FPS.
- [x] Review and commit the task, then run shared generated-content checks and review the combined change.

## Publication and record

- [x] Update `ROADMAP.md` with the two completed changes and precise verification limits.
- [ ] Preserve a local review ledger, verify the final diff and publish the tested tree directly to the current `main`.
- [ ] Inspect actual GBA, PS1, Dreamcast and PS2 CI gates and memory evidence; provide current ROM/disc links and report any remaining performance gap.

## Verified before publication

The final `make -C core -j1 test check-gen` completed with exit 0: **1,879 unit tests, 0 failures; 248 scripted runs; 24 journeys at both 240x160 and 320x240; generated files, language packs and slider variants current**. The first baseline parallel run passed its unit/scripts/journeys but its dialogue check was killed by the local environment; its isolated retry and the final serialized gate passed.

Fourteen new regression tests cover the care and warning changes. Ten exposed the expected failures before the fix, while the at-home and existing-trip controls passed. The final focused files passed 17 scene tests and 51 Family API tests. Both refusal messages were visually inspected at both screen sizes. Independent task and complete-change reviews finished without outstanding findings.

The isolated combat work fixture failed on the original source and passed when rebuilt from the edited source. All 24 native census movement windows verified the expected live map and camera for 130 combat ticks in each build. The corrected comparison counted **7,263 -> 6,731 chase angle calls**, saving 532 (7.32%), with **5,640 matching frame hashes** and matching actor/private-AI/RNG digests. Mayhem counted **2,264 -> 2,163**, saving 101 (4.46%), with 454 matching frame hashes. Both ordinary pursuit regressions passed. One cold-start Undercroft replay required an additional briefing confirmation; its live-combat entry was corrected and the totals above include that correction.

No console SDK is available in this local environment. Exact-commit console builds, emulator checks and memory gates are required in CI after the authorized main update. The CI run records are the authority for published ROMs and console timings; these native operation counts do not establish 30 fps. The source change preserves the sequel, authored content, assets and save layouts.
