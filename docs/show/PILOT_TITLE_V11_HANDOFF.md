# Pilot V11 — page three, the speech and nine o'clock

Base: `4d70644468344ce33a5cb562d8311c7c192da37c` (V10). Three existing Act One scenes are reanimated with the native C drawing engine, extending the same expressive rigs used in the title. The title's Life chorus, 98-second running time, soundtrack, palette and story continuity remain unchanged. No game source is modified.

## Animation and continuity

- **SC24 (1-11, 18 seconds):** Sunny walks in using the planted-foot action, keeps the egg in a supported cradle and sets the suitcase down before retrieving page three. A stationary Mascotty uses the title character model and no animation clock. The crowd moves independently behind the two figures, and the long hold deliberately gives the encounter room to breathe. Sunny notices the page, reaches for it, turns it to expose the number, acknowledges the music-box note, and waves the paper. Hand anchors carry the page and egg rather than making those props move independently. The cooler pavement and fair booths create a stable scene geography.
- **SC25 (1-12, 20 seconds):** The Mayor accepts the remaining two pages, squares the paper stack, checks the schedule, taps the mic and visibly turns the three leaves at the existing rustle cues. His acting shifts from grand introduction through a flat reading to cheerful self-satisfaction. The crowd's laughter starts in staggered groups; Bonejangles plays the rimshot and the following set. The grey sheet receives a distinct close framing and is exposed for the authored one-second interval. Sunny stays silent and retains the egg and suitcase.
- **SC26 (1-13, 24 seconds):** Individual eyes lead the heads looking up at the clock; the crowd's dancing stops instead of looping indefinitely. Bonejangles holds the last mallet pose. The Mayor visibly falters without adding dialogue. The empty sky, cricket and distant pop remain. The four-frame pipe insert has a shaded mechanical silhouette and a purple breath, without revealing the other side or its inhabitants. The lantern flames lean, the Wall remains on screen right, and Sunny changes eyeline from the Wall to Mascotty as the reply is heard.

**Canon decision:** the current `docs/show/HANDOFF_START.md` says Mascotty never moves, but the older v2 script describes her opening her paw, waving and thumping a foot. In this pass the explicit newer handoff takes precedence: the paper rests against her static paw, Sunny retrieves and waves it, and the answering thumps remain unexplained audio. The music-box note, rhythm, dialogue and original scene durations are retained. This is a visual reconciliation for the three existing scene proofs, not a completed v3 script lock. The selected outline and script still need a consistent canon pass before the episode is finalized.

## Verification

Local native builds: `title`, `pilot`, `sc24`, `sc25`, `sc26`. All five build successfully (existing unused-helper/compiler warnings remain). Scene runs retain 540, 600 and 720 frames respectively at 30 FPS (1,860 reanimated frames in total). Each scene's scratch WAV is byte-identical to the V10 source build. All 2,940 title frames are preserved: the rendered native RGB stream SHA-256 remains `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c`. A frame-seek mismatch caused by inherited rig detail/shadow state was corrected by explicitly setting those values for the foreground and crowd. The final 59 standalone-vs-continuous sampled frame comparisons pass. Contact sheets were inspected and used to refine the page exchange, crowd layout, props and grey-sheet shot. These checks establish timing, reproducibility and the inspected visual improvements; they do not establish that all poses throughout the episode are final-quality.

```sh
cd pilot_proof
make BUILD=/tmp/bore-v11 /tmp/bore-v11/title /tmp/bore-v11/pilot /tmp/bore-v11/sc24 /tmp/bore-v11/sc25 /tmp/bore-v11/sc26
python3 tools/test_fair_seek.py /tmp/bore-v11 sc24 sc25 sc26
```

The clips are 960x640 nearest-neighbor enlargements of native 240x160 renders, with the same temporary audio, not final recorded performances. Next: SC27's first fog encounter and Act One's ending, then the following scenes; retain the child-safety and closed-Wall canon. The rest of the pilot and final voice production remain unfinished.
