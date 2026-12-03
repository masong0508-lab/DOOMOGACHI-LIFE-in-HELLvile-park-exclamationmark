# Pilot V10 — the welcome and bakery performances

Base: `a3bd64556bea68350cebedbfc1cf8e21a94db369`. This is a focused continuation of the existing C-engine animation pass. The title's established 98-second pacing, Life chorus, palette, character designs, game content and story rules are not revised.

## Implemented

- SC21 (48.20 s): individualized crowd attention and reaction, a restrained response to the spotlight from Sunny, and authored changes in the Mayor's wings, gaze, expressions, and physical stance. The clipboard and page are separately held during the exchange. The Mayor uses planted hurry movement and a consistent close-up when he evades the question about the other side. Bonejangles' fanfare uses the existing rib-playing rig. The Wall and boarded stage remain closed.
- SC22 (52.33 s): use the established title rigs for Nana and Sunny. Improve their eyelines, hand poses, the Mayor's approach and prop attachment, the muffin and button reactions, the page retrieval and exchange, and the basket/egg handoff and hesitation. The basket is framed below the characters' faces, attached to the giving or receiving hand, and lowered after the exchange. Preserve the baked goods, key, egg, jokes and dialogue. Add a warm receding floor and table supports to the bake tent.
- Extract the existing lower caption layout into a shared header, avoiding duplicate wrapping logic. Extend the seek regression script to cover SC21 and SC22, retaining SC18–20 by default and accepting an optional list of scene names.

## Verified locally

Built `title`, `pilot`, `sc18`, `sc19`, `sc20`, `sc21`, `sc22`. 129 sampled standalone frames match the corresponding continuous native frames byte-for-byte. Full native title RGB stream matches the V9 render (SHA-256 `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c`). Both revised scenes' rendered scratch WAV tracks match builds of their previous source byte-for-byte. SC21 is 1446 frames and SC22 is 1570, 3016 total. Both are 240x160 at 30 fps and exported with nearest-neighbor enlargement to 960x640. Visual review of sampled frames guided framing and pose refinements. These tests verify reproducibility and timing, not a guarantee of natural acting in every frame.

```sh
cd pilot_proof
make BUILD=/tmp/bore-v10 /tmp/bore-v10/title /tmp/bore-v10/pilot /tmp/bore-v10/sc18 /tmp/bore-v10/sc19 /tmp/bore-v10/sc20 /tmp/bore-v10/sc21 /tmp/bore-v10/sc22
python3 tools/test_fair_seek.py /tmp/bore-v10
```

Next: improve SC24–25's stage and page-three sequence, reconcile the legacy Mascotty movement with the locked canon (Mascotty never moves) against the selected script, and continue later shots. Keep the temporary voices, untouched music cues and existing handoff history. This is not the completed pilot, final script lock or final vocal recording. No game engine source changed.
