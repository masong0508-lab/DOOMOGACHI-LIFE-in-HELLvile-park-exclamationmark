# Pilot V13 — possessed ratings, panic and the egg hatching

Base: `cc3bdfb14317b59e3694e3a408645733123e3900` (V12). Continue scene-by-scene animation in the original C renderer. No game-engine changes, no title or score changes, no dialogue retiming. This is a production proof, not the finished episode.

## Scenes

- **SC31 (2-02; 33 seconds, 990 frames).** Resume the dark bandstand and rig-aligned rib glow from SC30, with held mallets, a restrained skull turn and a building rib swell. Adult witnesses register the gaze in sequence rather than being covered by a moving purple rectangle. Sunny's towel/basket is supported by both hands. Nana and the Mayor use their newer models, grounded posture and distinct responses to each rating. Pie, cupcake, clipboard and speech follow the character hands. The rating text has a clear lower composition; the Mayor's paper sits below his eyes. There is still room to polish the exact prop transfer at the table.
- **SC32 (2-03; 30 seconds, 900 frames).** The burst disperses the adults into deterministic depth lanes. The stride phase is a function of signed distance instead of an independent animation clock, with an eased pause and restart on the group response. The Mayor anticipates his dive and is occluded by the table; the cloth and visible tail preserve the joke. Demons emerge near the actual ribcage. Teacups are depth sorted, have handles and saucers, and the correct cup stays red after the existing four-frame demon-only truth insert. A dark fair set with closed stalls and paving replaces the bare gradient. The crate and lost-property lantern have separate framing beats. Pip appears only in a separate clean-air shot with a supported toy and an independent pointing hand; the two adults bow in sequence rather than mirroring one another. Sunny remains silent.
- **SC33 (2-04; 35 seconds, 1,050 frames).** A two-palm cradle supports the egg, towel, pet and shell halves. Sunny's attention leads the head movement, with a startled blink and a gentler relief expression. The existing hatch, beep, silence and musical timings remain. The pet's two hops end at the shoulder and the actual head/crown anchor; it stays attached when Sunny turns. The distant adult running lanes bend behind the quiet central space. Fuzz and Bloom walk toward the next scene on planted steps. Keep the pet's only utterance "beep." and Sunny's silence. No child shares the fog sequence. The Wall remains shut; no new Hellvile establishing shot.
- New `panic_acting.h`: deterministic adult crowd, signed-distance stride phase, eased pause, rig-aligned possession and closed-fair background. Reuses `fog_acting.h` and existing engine drawing functions. Extend `test_fair_seek.py` to SC31–33.

## Verification

Five native targets built (`title`, `pilot`, `sc31`, `sc32`, `sc33`). The original scene files were checked against the exact V12 Git blob IDs before editing. All 95 standalone-vs-continuous sampled RGB frames matched. SC31–33 WAVs compare byte-for-byte with the corresponding V12 build. The reconstructed title initially missed the V5 archive because its entries were prefixed `src/`; after applying those entries and explicitly rebuilding the title rather than trusting old timestamps, the title's complete native RGB stream matches the recorded V12 SHA-256 `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c`. The title lists 98.00 seconds (2,940 frames). The three updated scene clips total another 98.00 seconds (990 + 900 + 1,050 frames) at 30 fps, native 240x160, nearest-neighbour export to 960x640. Inspected rendered sheets guided the foreground hand, text placement, depth ordering, crown anchor and ground-plane refinements. Existing compiler warnings for unused helpers remain. The comparison checks repeatability and timing; they do not establish final animation quality or final episode assembly.

```sh
cd pilot_proof
make BUILD=/tmp/bore-v13 /tmp/bore-v13/title /tmp/bore-v13/pilot /tmp/bore-v13/sc31 /tmp/bore-v13/sc32 /tmp/bore-v13/sc33
python3 tools/test_fair_seek.py /tmp/bore-v13 sc31 sc32 sc33
```

Next: SC34 onward, Fuzz and Bloom's inspection and the three-candle exorcism, keeping the same improved head/hand acting and deliberate suspense. The final voices, full episode assembly, v3 outline/script lock and cold-open mix remain outstanding.
