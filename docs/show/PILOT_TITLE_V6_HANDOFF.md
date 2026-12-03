# Pilot title v6 — huggle acting and arm/hand continuity

Base: main `9c6886a88a90b4896a4a02b846cd0e713497f053` (title v5, chorus says BOREagotchi Life). This is an additive show-only pass. No game source, canonical score, lip-sync timeline, scene runtime or cast design has been replaced.

## Motion and staging

- `pilot_proof/rig.c/.h`: reusable opt-in world-space palm targets, bounded two-link arm reach, fixed elbow branch per target, angular blend from FK to IK and exact target at full weight. Both link lengths are retained. Sleeves have shared contours instead of independently outlined segments; shorter connected fingers, relaxed palm mode, and a joined prop grip. Contacts disable arm smear copies while held. Fast target motion participates in drawing cadence; slow holds retain the existing on-twos rule.
- `pilot_proof/mayor.c`: connected wing-hand with shorter feathers and a common grip, preserving published grip anchors.
- `pilot_proof/scenes/title_5_huggle.h`: anticipation, contact, squeeze and release; varied arm heights, planted approach steps, better full-body framing, visible lantern progression. The second refrain uses a common projected Wall and paving geometry with converging brick courses. HaHaland is left, Hellvile right, with only silhouettes and lights. Two palms contact opposite faces of the same closed brick. The first pass still uses the established carousel and the rising camera. Sunny does not sing. Mascotty remains stationary. Pip hugs his toy.
- At 74.0 s the Mayor presents his clipboard in a tighter two-shot. Nana's visual reaction is a restrained recoil: leaning away, one open palm up, slightly uneven eyebrows and a closed mouth. This is a provisional interpretation of the owner's request; the supplied title/script did not contain the exact spoken definition, so no invented dialogue or new recorded vocal is asserted. The title's established audio stays unchanged.
- `pilot_proof/cast.c/.h`: legacy puppet sleeves and paws are joined; Nana's hand anchors retained. Pip's left paw holds Mr. Flops with a specific cover-eyes control, not a disconnected additional hand.
- `pilot_proof/scenes/sc43.c`: Pip eases the same holding paw over the toy's eyes; the priest's failed huggle gets asymmetric reaching arms and an eased approach/release. The scene's protected hold, failure, dialogue, sound cues and 40 s duration are unchanged. The entire pilot is not shot-polished yet.

## Verification and renders

The real engine was built locally for `title`, `pilot` (cold-open proof), `rigsheet2`, `castsheet`, and `sc43`; existing unused-symbol warnings remain. `title --list`: exactly 98.00 s, 2,940 frames. `sc43 --list`: exactly 40.00 s, 1,200 frames. Final title rendered at native 240x160 and nearest-neighbour expanded to 960x640 at 30 fps; previous v5 provisional audio retained. The huggle/turnaround extract covers frames 1920–2479 (64–82.6667 s). SC43 excerpt covers 9–20 s with the existing scratch-synth audio. Contact sheet checked visually. Source test:

```
cd pilot_proof
make BUILD=/tmp/bore-v6 /tmp/bore-v6/title /tmp/bore-v6/pilot /tmp/bore-v6/rigsheet2 /tmp/bore-v6/castsheet /tmp/bore-v6/sc43
cc -O2 -std=c11 -I. -I../trailer -I../core/include -I/tmp/bore-v6 \
    tools/test_contact.c ../trailer/tk.c ../trailer/tk_chibi.c wd.c -lm -o /tmp/bore-v6/contact-test
/tmp/bore-v6/contact-test
```

105,840 transition cases passed, including both elbow branches, zero/reachable/unreachable distances, preserved lengths and exact fully-weighted reach. This tests the actual C solver, not a substitute arithmetic model. No claim of all 43 scene builds or all-pilot visual verification.

Next: shot-by-shot cleanup of opening sections 1–4 (remove arbitrary hand swings, use purposeful grip/palm/point, plant the feet); continue the contact-based acting in pilot scenes rather than replacing every legacy shot blindly. Keep the existing song and original palette. Final model-backed Life vocal take remains pending, as in v5. Continue outline/script v3 from the preserved handoff.
