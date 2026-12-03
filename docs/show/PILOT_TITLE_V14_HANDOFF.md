# Pilot V14 — inspection, the first candle and the chalk clue

Base: `23069455e92c3a055ecf64203115b3315a38c157` (recovered V13, pushed directly to main). This is the continuing native C-engine production proof, not a final episode master. Preserve the intro's 98-second score, Life chorus and title reveal, and the current scene times. No game-engine change.

## Reanimated sequence

- **SC34 (2-05, 28 seconds / 840 frames):** Fuzz and Bloom enter on distance-driven planted walks, with individual adult witnesses stepping aside. The examination uses the real Bonejangles hand anchor and a bounded paw-contact target; Bloom's wrist-check pose and fob-watch insert are composed with connected arms. The skeleton lowers himself for the inspection and resumes his upright position afterward. The three candle placements are timed to the existing tinks and supported by a small altar with visible top and legs. Fuzz's count, reassurance and the skeleton's yawn are distinct held acting beats.
- **SC35 (2-06, 40 seconds / 1,200 frames):** Fuzz steps aside from the candle table, opens his arms for the proclamation, follows the original hymn beat with measured weight shifts, and settles into a clasp after the failure. Bloom's reactions have separate timing and a quieter demeanor. Bonejangles' original riff and first verdict retain their timing. The first candle extinguishes, leaving two lit. The tablecloth insert shows a connected reaching forearm and fingers following the pulled fold. The failure graphic remains readable without obscuring the performers.
- **SC36 (2-07, 40 seconds / 1,200 frames):** Chalk writing follows the revealed glyphs with a connected skeletal arm and chalk grip. Preserve the three verdict, distant clink, and recipe-tin dialogue. Replace the older Nana, Pip and Fuzz figures with the existing title rigs, adding directional eyes, restrained reactions, planted steps and supported Mr. Flops. The Mayor's under-table glance and the bake-tent reveal retain their story beats. Pip's conversation is a clean-air cut; the later fog view contains no children and stays on the HaHaland side. Candle count carries through from SC35. Sunny remains silent, the Wall remains shut, and the title is untouched.
- New shared `pilot_proof/scenes/clergy_acting.h` builds on V12/V13's fog and panic drawing helpers. It includes the supported candle tray, candle/flame/smoke drawing, rig-aligned possession, and fob-watch insert. The existing sound functions are byte-identical.

## Verification

Local native builds: `title`, `pilot`, `sc34`, `sc35`, `sc36`. Original scene source blobs and the existing frame-test source were checked against GitHub before editing. All 158 sampled standalone-vs-continuous RGB frames match, including internal cuts and the physical interaction/audio cues. Original and revised SC34/35/36 scratch WAVs compare byte for byte; all three audio function bodies are unchanged. The title's 2,940-frame native RGB digest remains exactly `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c` (98.00 seconds). The combined MP4 contains 3,240 video frames, 108.00 seconds at 30 FPS, rendered natively at 240x160 and nearest-neighbour scaled to 960x640. AAC padding in the combined preview is approximately 31 ms, not a change to the source soundtrack. The scene-render sheets were used to improve the doctor/performer overlap, candle framing and cloth insert lighting. Existing unused-helper warnings are not new build errors. Exact frame seeking demonstrates reproducibility rather than finished artistic quality; additional finger acting, final model-backed voices, scene assembly, the v3 outline/script lock and cold-open mix are still outstanding.

```sh
cd pilot_proof
make BUILD=/tmp/bore-v14 /tmp/bore-v14/title /tmp/bore-v14/pilot /tmp/bore-v14/sc34 /tmp/bore-v14/sc35 /tmp/bore-v14/sc36
python3 tools/test_fair_seek.py /tmp/bore-v14 sc34 sc35 sc36
```

Next: SC37, Sunny's approach to the whack-an-imp booth and Rivet's prize case, then Act Three. Keep the same character and prop models, restrained human reaction beats, original story/audio cues and native engine. V14 is not the completed three-candle exorcism or a finished episode.
