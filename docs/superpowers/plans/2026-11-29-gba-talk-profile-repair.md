# GBA Talk profile recipe repair

The `d282db36` console build exposed an existing optional profiling failure in
`gba/Makefile`. GNU make consumes the unescaped dollar in the awk end anchor
and the shell's `phase` and `rc` variables. The recipe exits before collecting
its menu, reply and dialogue profiles. Required game and Talk regressions pass.

## Scope and design

Escape those dollars for GNU make, preserving the intended awk expression and
shell variables. Keep the three existing scripts, instruction budget, fresh
per-phase saves, all-phase execution and aggregate failure status. No runtime
source, ROM build rules, save layout, assets or game behavior changes.

## Verification and publication

- Reproduce the failure by executing the actual recipe with substituted ROM
  builder, symbol tool and emulator boundaries. The real awk/copy/printf/loop
  operations must run. Expect an awk error before any phase dispatch.
- Verify all three generated script contents and ordered invocations, distinct
  fresh save paths, successful completion, and propagation of a failed middle
  phase while still running the final phase.
- Independently review the bounded Makefile change, then publish normally to
  main under the existing authorization.
- Let GBA CI execute the real emulator profiles. Record profile completion
  separately from game correctness and frame-rate claims.

The four-port game package remains the verified `d282db36` build cohort. This
follow-up changes profiling orchestration only; each delivered binary retains
its actual build commit and checksum instead of being relabeled.

## Local evidence

The unchanged recipe failed in awk before dispatching any phase. The repaired
recipe generated the exact three intended scripts, dispatched them in order,
removed each phase's stale save, and returned success. An injected reply-phase
failure still allowed dialogue to run and propagated failure at the end. An
independent reviewer reran both cases and found no blockers.

Hosted verification must find a real `harness: profile of 8000000 instructions`
record for every phase, not merely a green optional step; missing symbols can
otherwise leave a command green without a usable profile.
