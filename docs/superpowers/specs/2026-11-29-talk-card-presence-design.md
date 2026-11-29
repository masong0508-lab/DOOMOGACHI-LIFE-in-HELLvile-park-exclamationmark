# Talk rendering, card recovery and household presence

## Intent

Continue from `9ebd18aba7bf783db8fe11dac1700c387d48d6d2` with measured GBA
rendering work, reliable PS2 saves and coherent Hoof household activities.
The owner has authorized continued implementation and direct pushes to `main`.
The original game and all recovered content remain intact.

## Constraints

- Preserve game content, assets, population limits, save formats and public IDs.
- Preserve every rendered pixel and panel invalidation rule in the GBA change.
- Add no GBA runtime buffers or panel fields; memory headroom is already tight.
- A failed PS2 card operation must fail without starting a write. Only a
  completed media poll can invalidate previously confirmed card status.
- Hoof presence is separate from residence, employment and player control.
  Use the existing HOOF_HOME_PRESENT flag and HFW1 representation.
- Builds, operation counts and host tests do not establish real hardware FPS
  or console save reliability. Report each result at its actual scope.

## Approaches and decisions

### GBA retained panels

The current `pn_route` and `box_shown` loops scan all bit positions up to the
highest shown panel. Talk uses high panel IDs, so sparse masks repeatedly scan
absent panels. Iterate set bits in ascending order using a bounded 16-bit
first-set-bit calculation, then clear the visited bit. Preserve all existing
capture, restore, spoil, hole, clipping and box calculations. This is an
implementation choice based on the measured `pn_route` cost.

Changing panel membership or discarding spoiled bits earlier would alter more
state. Adding spatial indexes would consume memory. Neither is needed here.
Compare actual GBA deterministic ROM frames and normal ROM timings; reject
the optimization if the measured target regresses or any frame changes.

### PS2 card transport recovery

`MC_RPC_ERROR` means the local sync did not produce a completed result. Return
failure immediately while retaining the last confirmed format state. Completed
polls indicating removal, unformatted media or the wrong type continue clearing
it. The old MCMAN `r=0, fmt=0` unchanged-card response must remain usable after
a transient error. Reinitializing or requiring reinsertion would add user work
and is unnecessary. The two-bank journal and storage sizes do not change.

### Hoof departure and return

Add `hoof_world_presence(world, roster, capacity, id, event, present, authorized)`.
Accept only a valid authorized fresh event, an existing live home member,
non-pending succession, a boolean presence value and an actual state change.
Toggle presence and advance the campaign serial; preserve generation, roster,
needs, employment, membership, resources and historical daily action/peer.
The next committed household day replaces that history through the existing
scheduler. Returning a resident makes existing Studio/Concert casting available
again. Moving out and back would incorrectly change membership; adding another
save field would duplicate existing state.

## Acceptance

GBA panel behavior must match direct drawing and the baseline under sparse and
dense masks, edge overlaps, holes, capture/restore, and changing panel order.
Run the existing Talk game checks and compare exact deterministic frames through
greeting, menu, reply startup and dialogue; profile normal ROMs separately.
PS2 host tests must demonstrate failure followed by successful reads and writes
with the same card still inserted, while retaining removal and rollback tests.
Hoof must preserve presence across a checkpoint, resume daily participation on
return, reject invalid commands without mutation, and exercise the real rehearsal
adapter. All relevant existing suites and four-port CI remain required.
