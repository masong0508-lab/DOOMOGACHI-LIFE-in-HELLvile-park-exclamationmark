# Original game and ports: save and control recovery plan

Spec: `docs/superpowers/specs/2026-11-28-original-save-protection-design.md`.
Publication target: main, explicitly directed by the owner.
Original base: PR #18 `91bd4d6d`; preserved sequel parent: PR #16 `bec3930`.

## Tasks

1. Audit open PRs and carry forward newer first-game and sequel content.
2. Protect quick save with remembered ownership, default-No confirmation,
   and explicit erase handling. Regress real scene and saved-data behavior.
3. Fix GBA physical-button carryover and stock Dreamcast rescue, including
   trigger rebound and release ordering.
4. Run combined native and host suites, inspect both confirmation layouts,
   review the changes independently, and resolve review findings.
5. Fast-forward main with both histories and verified source; inspect console
   builds and reconcile the old PR status against the actual integrated work.

## Evidence and recovery record

- All 14 open PRs were audited. Older #5/#6 implementations must not overwrite
  their evolved replacements. The original PR #18 base passed main CI,
  Dreamcast CDI/Flycast and PS2 EE/Play! workflows.
- The first review caught a failed-read bypass of the overwrite confirmation,
  Dreamcast trigger rebound, and a screenshot taken before its popup settled.
  All three were corrected. A follow-up caught false-success erase handling:
  PS1 must acknowledge deletion, and the shared menu must honor a positive
  post-erase preview. Both fixes passed a final independent scoped review.
- The execution environment restarted during combined verification. The
  repository was restored from the verified remote heads. Rebuild and rerun
  combined evidence; earlier interrupted commands are not passing results.
- The first-game and sequel histories merge without a conflict. Sequel source
  and its workflow must remain byte-for-byte equal to `bec3930` unless an
  actual integration failure requires a separately reviewed fix.
- The PS1 host regression failed against the old adapter and passed with the
  acknowledgement check, including the alternate filename and a still-visible
  file after an acknowledged erase. The independent reviewer reran this test.
- Free Play regressions reproduced the 4,321-to-123-coin overwrite for both a
  failed-read bypass and a falsely acknowledged erase before their fixes.
  All 41 Free Play tests passed afterward. The settled overwrite prompt was
  inspected at both screen sizes with No selected.
- All 15 Hoof strict C99/UBSan suites passed against the combined source:
  41,283 checks, zero failures. All 19 PS2 host workflow steps passed, including
  memory-card rollback and removal checks. The Talk bank is built by the core
  suite separately.
- The full native core suite passed: 1,865 tests, zero failures. All 248
  scripted playthrough runs and 24 input-budget journeys passed at 240x160 and
  320x240. Generated-file, language-pack and slider-script freshness checks
  passed. Dreamcast graphics, rendering comparisons, VMU/control and audio host
  suites all passed, including the VMU filesystem parser with zero leaked
  blocks or problems. Console builds will run on the published main commit;
  previous branch CI is baseline evidence only.

## Publication

The verified source is published with first-game parent `91bd4d6d` and sequel
parent `bec3930`. Main's pre-update head is
`082fd4e121b89c698123eba8f9c1161b3b8d6345`, an ancestor of the first parent.
Use a normal fast-forward with an expected-head check. The exact staged sequel
source, workflow and preproduction notes match the sequel parent. Independent
review found no remaining issues after the four corrections above.

The remote main commit's Actions runs are the authority for the GBA ROM, PS1
disc and memory gate, Dreamcast CDI/Flycast and PS2 EE/Play! results. Full
console builds and frame-time claims cannot be inferred from host tests.
