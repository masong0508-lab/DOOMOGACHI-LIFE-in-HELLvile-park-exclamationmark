# Universe's Hoof: BIP 16 console renderer candidate

This branch builds on the existing field work (shared lighting and chase
camera, textured GS/PVR detail, and the GS submit cadence). There are no
save-format, control-map, or unlocked content changes.

- The indexed renderer used on GBA and the PS1 field path no longer
  projects the walker's feet from the lagging camera's terrain sample.
  The actual destination height plus the current jump lift determines
  where the walker meets the floor. The camera still eases independently.
- The indexed field walks its ordered draw list once instead of scanning
  every character, prop and challenge target for every terrain row.
  Equal-depth order and the ordering of avenue fixtures are preserved.
- GS/PVR clouds complete their wrap outside the field, including the
  broad clouds, and continue drifting at long session tick counts.
  The clouds that lie entirely outside the view enqueue no sprite pair.
- The GS/PVR animated water wheel reuses the exact trig inputs for the
  rim, spokes, paddles and reflected wheel. Hills reuse the previous
  segment's right height as the next segment's left height. This reduces
  work without flattening the track, dropping polygons, or lowering the
  field resolution.
- The PVR test discovers its required texture count. The tuft texture
  made the old count simulate a failure even during a normal boot. The
  explicit allocation-failure cases still verify cleanup and fallback.

## Checks

- `make -C sequel/slice test`: moving hill sprite, scene transitions,
  field drawing, household, districts and saves.
- `make -C ps2 test-hoof`: complete animated frame parity against the
  indexed reference, memory card, projection, native field packets and
  bounded sky motion.
- `make -C dc/tests/hoof_pvr test`: 12 field views, allocation-failure
  fallback, texture/order limits and the static mesh RAM ceiling.
- Native emulation is a separate gate: exact GBA ROM, both PS1 render
  modes, PS2 indexed/GS interlaced/GS progressive, and both Dreamcast
  field modes. Each console's candidate should be matched to the exact
  workflow revision and gameplay evidence before labelling it tested.
