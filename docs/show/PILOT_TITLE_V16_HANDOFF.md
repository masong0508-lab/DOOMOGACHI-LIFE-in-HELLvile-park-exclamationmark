# Pilot V16 — bake-tent standoff, haunted-house sequence, second exorcism

Base: `9d4392a3dc1e3aac43b3d351f4df717b99d21dd6` (V15 on main). Preserve the existing intro, game engine and prior pilot work.

## Revised animation

- SC41 (15 seconds): dimensional bake tent and fixed fairground scenery, a staged pile of demons merging into one rigid puff, three timed bubble arcs, independent eye and head direction for Sunny, supported pet, connected prop poses and a visible dropped wand. The changeover and final CHK cue remain on the original soundtrack. The bubble origins are authored offsets rather than sampled historical rig positions.
- SC42 (40 seconds): retain the existing stylized first-person haunted-house map and scripted action. Replace constant camera direction with eased cinematic turns at the existing gags and knock, distance-driven bob, depth-sorted targets, gradual cardboard collapse and hinged door-panel animation. The HUD pet looks with the composition instead of cycling periodically. Original game-inspired effects and scratch soundtrack remain; this is an authored TV scene, not an actual game ROM or new gameplay system. The shared first-person renderer and weapon overlay are unchanged, and depth ordering is local to the target pass, not a full per-pixel sprite depth system.
- SC43 (40 seconds): use the established title rigs for Father Fuzz, Bloom and the waiting crowd; deliberate stepping, restrained warning and confession gestures, sustained bounded rib-contact hug and release. Preserve Bonejangles' rigid, nonreciprocal response, Pip's protective toy gesture, minor chord, kazoo and FAIL x2. The first candle remains extinguished and the second extinguishes at its original cue. Use the Act Two candle tray and captions away from faces. There are still approximated hand and foot contacts (especially stage ascent and the held embrace); this is a production pass, not a claim of fully natural animation.

## Verification

The reconstructed V15 source was checked against the GitHub blob hashes for SC41/42/43 and the scene-seek test. The full title RGB stream matches the recorded V15 SHA-256 `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c` (2,940 frames, 98.00 seconds). Five local native build targets (title, pilot, SC41–43) build; existing unused-helper warnings persist. 194 standalone-vs-continuous sampled frames match exactly. All three original scratch WAVs compare byte-for-byte with revised WAVs. MP4 exports contain 2,850 frames at 30 FPS (95 seconds) from native 240x160 rendering enlarged to 960x640 with nearest-neighbour scaling. These checks do not certify artistic quality or final audio; AAC encoding may add padding. Final voices, full episode assembly, script v3 lock and the remaining Act Three work are outstanding.

Reproduce:
```sh
cd pilot_proof
make BUILD=/tmp/bore-v16 /tmp/bore-v16/title /tmp/bore-v16/pilot /tmp/bore-v16/sc41 /tmp/bore-v16/sc42 /tmp/bore-v16/sc43
python3 tools/test_fair_seek.py /tmp/bore-v16 sc41 sc42 sc43
```

Next: SC44 onward, with consistent props and authored character acting, more readable movement and camera blocking. Keep all existing story and music cues unless deliberately revised.
