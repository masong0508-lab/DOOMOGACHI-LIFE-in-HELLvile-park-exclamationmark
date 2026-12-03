# Pilot V12 — first fog, lantern eyecatches and Act Two

Base: `20d06bcbade90e0160d426a1fdc8b8a53e3fcbc8` (V11). This is an animation and staging pass using the existing engine and palette. It does not lock outline v3 or finish the full episode. The title remains 98 seconds, with its Life chorus, all 2,940 RGB frames and audio sources untouched. No game engine changes.

## Scene changes

- SC27 (1-14, 30 seconds, 900 frames): night staging, explicit lantern shells, extinction at the original seven pff cues, named adult partygoers with staggered eye/head movement, a continuous world-space dithered fog bank, and individually appearing eye pairs. The fog is bounded outside the craft tent's guy rope, and the tent remains closed. Fuzz is shown before and after the exact four-frame sepia insert. His fear is conveyed by held posture, brows and joint-driven wrist/elbow tremor; no separately drawn floating hands. Bonejangles plays the existing hook with the rib-strike action, expands his actual rib spacing during the inhale, and then the mallets stop. The tapered stream runs from the right to the ribs above Sunny; the egg basket is supported by both of Sunny's solved hands. The last two lanterns go out; the rib highlights follow the same geometry as the rig. The slow skull turn and Clack land on the old cues. No visible children share a fog frame. No establishing view of Hellvile, no opening of the Wall.
- SC28 and SC29 (5 seconds each, 150 frames each): these two previously missing standalone scene renderers now exist. A shared lantern design with the show logo and fixed 21:00 clock bridges the ad break. The return card uses a four-frame reduced-luminance palette change, a purple inner light and a small motionless Mascotty. Scratch music uses the original title score's HOOK/RIFF notes at 180 BPM and two bars with ring-out; no new singing. Final eyecatch sting, mix and timeline assembly still require the audio/episode pass.
- SC30 (2-01, 22 seconds, 660 frames): legible clipboard and double underline, a restrained camera cut plan, matching dark bandstand, frozen adult crowd with real hand-attached props, a silent Sunny holding the egg. Bonejangles' ribs move independently of his held mouth and mallets. Red eye cues and purple rib highlights track the rig rather than floating at fixed coordinates. The rib light pulses with the existing approximate syllable grid; no additional dialogue or audio retiming. The final tiny skull tilt is deliberate.
- New shared `fog_acting.h`, `eyecatch_lantern.h`; added an include guard to `fair_common.h` to safely compose the existing helpers. These changes are local to the pilot proofs. Extend the standalone-vs-continuous scene regression checker to all four scenes.

## Verification

Six native build targets succeeded: `title`, `pilot`, `sc27`, `sc28`, `sc29`, `sc30`. SC27 and SC30's scratch WAVs compare byte-for-byte against V11. The title RGB stream SHA-256 is unchanged: `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c`. All 49 sampled standalone-vs-continuous RGB comparisons pass. Native 240x160 art, 30 FPS, rendered to 960x640 via nearest-neighbour. Four MP4s contain 900 + 150 + 150 + 660 = 1,860 video frames, 62 seconds. Inspected contact sheets guided two rounds of fog, prop, caption, framing and memory-insert refinements. Existing unused-helper compiler warnings remain. The checks verify repeatability, timing and inspected framing rather than declaring final performance quality.

```sh
cd pilot_proof
make BUILD=/tmp/bore-v12 /tmp/bore-v12/title /tmp/bore-v12/pilot /tmp/bore-v12/sc27 /tmp/bore-v12/sc28 /tmp/bore-v12/sc29 /tmp/bore-v12/sc30
python3 tools/test_fair_seek.py /tmp/bore-v12 sc27 sc28 sc29 sc30
```

Next: SC31 onward, the possessed band's ratings and the crowd's panic; keep the frozen-to-moving transition coherent and continue the stronger poses and acting from this sequence. The final recorded voices, full episode assembly, v3 outline/script lock and cold-open mix remain outstanding.
