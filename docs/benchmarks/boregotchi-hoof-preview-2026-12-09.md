# Household presence, Hoof previews and independent host CI

Base: main `95be7063e15a9abf88d6281dce1aa97f746d2b41`.
Scope: the original BOREagotchi and Universe's Hoof in this repository,
across their existing GBA, PlayStation, PlayStation 2 and Dreamcast ports.

## Original household simulation

The renderer already treats `RF_TRAVELER` residents as away. Automatic
shared-home encounters and the hourly shared-home social benefit did not.
The regression first reproduced both discrepancies on unchanged code:
an absent resident could form a home, and the hourly social value rose
from 20 to 23 while one person was away.

The two simulation sites now require both residents to be present. The
tests cover either partner travelling, reversed encounter arguments,
membership retained while away, normal behavior on return and optional
advice during travel. No resident or relationship layout changes, extra
simulation scans, or persistent memory were added.

## Hoof's selected-plan preview

SELECT, or Y on Dreamcast, previews the current choice in Home Together,
Pantry or Work. The controller runs the same command on value copies of
the live slice and open menu. It retains only the predicted household for
rendering, so repeated frames do not re-run the simulation.

The page shows both participants' predicted activities and needs, plus
food, funds and day. It includes actual need-driven choices and the existing
deterministic kitchen return. Cancellation and unavailable plans do not
promise a completed day. Large day counters use a bounded `99999+` label.

A, B or the preview control returns to the same choice. A separate confirm
commits the day and rechecks the original serial. START saves the live
household, including when a preview is visible. It cannot save the projected
day. The HFX1-HFX5 layouts and the 512-byte checkpoint are unchanged.

The new cached state is 180 bytes. A 32-bit slice copy is 400 bytes, plus
the eight-byte scene copy, before compiler stack overhead. Host sizes do
not establish console stack usage; the GBA preview/save route retains the
runtime stack and memory gates.

## Native verification

- Original regression: 22 passed and two failed before the fix; 25 passed
  after the fix and the deliberate-advice positive control.
- Complete core: 2,008 tests, zero failures, 258 scene-script runs and 24
  journeys across the existing 240x160 and 320x240 surfaces.
- Generated assets: `make -C core check-gen` passes without generated changes.
- Hoof's full native slice suite passes. Its real controller tests check
  all five plans for both actors, visible needs/actions/resources, reading,
  held controls, each return button, cancellation, refusal, stale commands,
  save failures and a cold journal load after saving from the preview.
- Hoof's complete slice suite also passes with PlayStation and Dreamcast
  button labels under ASan/UBSan. Local LeakSanitizer is disabled because
  this executor runs under ptrace; address and undefined-behavior checks
  remain enabled. CI keeps its existing sanitizer configuration.

## CI timeout correction

Main's prior [Core run](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/48282866462/job/148229747598)
was cancelled after its 30-minute budget, during the final Dreamcast host
graphics comparison. The preceding native, sanitizer, cross-compile and
generated-file steps had succeeded. The identical tree had passed its PR
Core run in 29 minutes 11 seconds, leaving little scheduling margin.

The exact `make dc-host-test` target moves to its own independent job.
Neither job's 30-minute limit, existing test samples, workflow triggers nor
other jobs change. Core screenshots and Dreamcast host screenshots now
have separate artifacts, both retained for 14 days.

A complete clean tracked-tree export, with no previous core/DC build
outputs, passes the full target in 309.388 seconds with `JOBS=2`. This
establishes its build independence, not a hosted-run timing guarantee.

## Console verification and limits

The associated integration review must record the exact proposed source
and all four console workflows, including the new independent host job.
The extended journeys preserve physical saved-state and cold-boot checks;
GBA also adds a named 60-frame preview window using the existing 29 FPS
minimum check. A preview log is compared with the committed practice day.

These changes make no claim of improved combat FPS, full campaign coverage,
or physical-console verification. Steady 30 drawn FPS, complete scenes and
the 120x80 minimum GBA image remain active objectives. Existing renderer,
save-recovery, translation and campaign limitations remain on the
[objective ledger](../PORT_OBJECTIVES.md).
