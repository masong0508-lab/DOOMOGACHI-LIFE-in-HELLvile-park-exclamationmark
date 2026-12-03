# Pilot / title V9 — character-driven fair encounters

Base: `f0ee32031d0b59bb83b987074ecdb56cf8bd6f60`. Retain the V8 facing/contact rig, all prior content, score, Life chorus, final title, Wall geography and 98-second title. Continue converting the old pilot shots to the title's acting style, with dialogue and reaction beats rather than constant motion.

## Implemented

- Shared rig: opt-in `PW_THUMB` paw silhouette, built from the same jointed hand; no changes to other paw modes. Title FREE HUGS shot: Pip notices Fuzz, salutes and lowers the paw; the toy remains supported. Fuzz returns the gesture. Egg-table shot: widen character spacing and separate curiosity, startle and recovery, so the egg no longer hides all of the faces. Musical cuts and timing remain intact.
- SC18: replace legacy puppets with title Kevin and Sunny rigs. Kevin retains his three eyes; animate the third-eye gag, grounded poses, a real hand-connected palette and brush, and Sunny's silent reactions. Keep original dialogue and all audio cues; 330 frames.
- SC19: stage Hattie's comedy in front of a seated audience seen from behind. Stagger reactions, keep the microphone attached, then lower it for the listening beat and play the delayed laugh toward the closed Wall. Preserve dialogue and cues; 405 frames.
- SC20: give Lulla a sheepkin-like face, honey curls, yellow sweater and connected blue teddy, based on the cast survey; costume remains a procedural approximation. Improve craft-tent blocking, visible artwork and Sunny's eyelines, then reveal the Cloud Nine sign in the exit shot. Preserve the six background children, original dialogue and audio cues; 390 frames. Mascotty remains motionless. Shared fair helpers provide timed gestures, wrapped lower captions and connected luggage.

## Verified locally

Native C builds: `title`, `sc18`, `sc19`, `sc20`, `sc43`, `pilot` succeeded (existing unused-code warnings remain). Full title raw RGB comparison against V8: 2940 frames, 2820 byte-identical, 120 changed, exactly frames 520–559 and 880–959. All 35 sampled scene frames (including first and last of each shot) match continuous renders byte-for-byte when sought individually in reverse order. Existing rig tests: 105840 arm-contact transitions, 300 hug-compositing cases, 1350 facing/anchor cases and 32 seek-back draws pass. Reviewed contact sheets and rendered MP4s; these numerical checks verify geometry and deterministic rendering, not artistic quality by themselves.

The title is 98.00 s at 30 fps; all three scene runtimes and original scratch audio are retained. Full title preview carries the V8 provisional vocal mix; the final singer models are not available in this handoff. The pilot remains unfinished and this is a targeted pass, not a final voice or animation lock.

```sh
cd pilot_proof
make BUILD=/tmp/bore-v9 /tmp/bore-v9/title /tmp/bore-v9/sc18 /tmp/bore-v9/sc19 /tmp/bore-v9/sc20 /tmp/bore-v9/sc43 /tmp/bore-v9/pilot
python3 tools/test_fair_seek.py /tmp/bore-v9
```

Next: continue the remaining fair encounters from SC21, carry the character-model and prop-attachment improvements through the later pilot story, verify continuity between shots, add more distinct listening/anticipation/recovery poses, and polish the dialogue pacing against the locked pilot outline. Preserve the original intro's energy. No game source modified in this pass.
