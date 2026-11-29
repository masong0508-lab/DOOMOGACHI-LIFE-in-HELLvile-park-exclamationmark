# Sequel household continuity

Continue the existing household, resident and world-checkpoint milestones in
`docs/sequel/PREPRODUCTION.md`. A completed world command must leave a coherent
checkpoint without asking the caller to edit household slots by hand.

## Existing behavior and problem

The campaign owns its actor's learned skills. The household owns the needs of
every listed living member, including away members. HFW1 synchronizes copies
when encoding; it deliberately does not mutate the live resident registry.
The low-level control and annual APIs know nothing about the household. They
can use stale resident health, and death leaves a household entry that the
world checkpoint correctly refuses to save. Existing tests repair those joins
manually.

## Approach

Add world command wrappers that validate the complete input, stage only the
affected residents and household/campaign, then commit after all checks pass.
Use the existing campaign and resident transitions and the current wire formats.
Expose the encoder's in-memory validation for commands; an unsaved generation
of zero is valid in memory, while HFW1 still requires a positive generation.

Alternatives considered: repairing only during save would leave live selection
and aging wrong; copying the entire registry for every command would add up to
1,000 resident records of scratch memory. Bounded staging addresses the live
ownership problem without either cost. This is an implementation choice within
the existing authorized milestone, not a new game design or balance decision.

## Required behavior

- Selection uses current home health and energy, preserves both people's own
  needs, age, lineage and vice state, and never changes presence or residence.
  Ordinary switching transfers no skills or lives. Succession keeps existing
  eligibility, relationship and learned-skill policy inputs.
- Annual progression uses the current household health. Zero health alone is
  recoverable incapacity; only depleted lifespan reserve is permanent death.
- Permanent death removes the living household entry in stable order, clears
  any survivor's social peer and changes that stale social action to idle,
  retaining benefits already earned. It retains deceased identity, household
  history and lineage. NPC death never spends a playable life.
- A move updates the resident household reference and the represented home
  together. Departing members retain their current needs. Joining members use
  their own needs and explicitly authorized presence/adult/job/wage settings.
  References to other households do not simulate their resources. Employment
  outside this one household is not stored in HFP1; callers must supply fresh
  join settings on return. No estate transfer or biological-parent change.
- Rejections leave all outputs untouched, including stale/duplicate events,
  invalid worlds, inadequate capacity, full homes and pending succession.
  Pending succession permits only valid successor selection; exhausted timelines
  have no successor. Empty represented homes and 32-bit IDs, including zero,
  remain supported.
- No heap allocation, roster-sized scratch, per-frame scans, wire-format growth,
  first-game runtime changes, new balance values or console-playability claims.

## Evidence and remaining scope

Exercise real command sequences through HFW1 and the two-bank journal, including
interrupted death saves and rehearsal attendance. Run every existing prototype
suite with strict C99 and UBSan, and the required shared-core checks. Console
storage, complete estates, multiple household schedules, persistent music scores
and audible performances, and the rendered survey route remain separate gates.
