# Pilot V17 — the recipe tin, the reunion and the third exorcism

Base: `bd6ffa44098eaca859235fa47c596c58e899add3` (V16). This is an animation pass on the existing timing and script, not the final episode master.

* SC44 (30 s): smooth authored first-person camera anticipation, recoil, recovery and turn. Fixed Big Puff silhouette, eased flinch, and connected sleeve/palm poses supporting the recovered tin. The tent sign is centered. Existing stylized action and all sound cues remain; the game-inspired HUD is not gameplay footage.
* SC45 (35 s): use the established character rigs on the bandstand. Individual returning crowd movements, the Mayor emerging behind the table, Sunny's decelerating approach, supported pet and the two-character tin handoff. Fuzz rises with the sheet; hand poses and facing respond to the discovery. Improve the keepsake paper and list inserts. Some hand contact remains approximate and the tin transfer uses a timed owner change, not a physical constraint across rigs.
* SC46 (45 s): rebuild the final ritual with the shared title rigs, bounded clap gestures, supported flask, sheet and pet, and the existing three-candle tray. Preserve the adult freeze and the permitted movement of Sunny, Pip, the pet and Bonejangles. Move the Mayor's dialogue into a composed close-up; add a close-up on the final flame shrinking to the blue bead. The water arc and prop transfer are authored approximations. The sheet insert keeps the unrevealed name hidden.

## Verification

Reconstructed the V16 local source from the handoff and successive source archives; SC44–46 and the seek test matched main's blob hashes before editing. The title, pilot, SC44, SC45 and SC46 build successfully (existing unused-helper warnings remain). The title has 2,940 frames and its RGB SHA-256 is unchanged: `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c`. All three original scratch WAVs match their revised WAVs byte for byte. 218 standalone-versus-continuous frame checks pass, including the new shot and interaction cues. The video exports contain 3,300 frames over 110 seconds at 30 FPS, 960x640 nearest-neighbor from the 240x160 renderer. AAC/MP4 encoding may introduce audio padding. No claim of completed voice production or natural contact in every pose. Final voice mix, script-v3 lock, remaining scenes and complete episode assembly are pending.

Reproduce from the repository root:

```sh
cd pilot_proof
make BUILD=/tmp/bore-v17 /tmp/bore-v17/title /tmp/bore-v17/pilot /tmp/bore-v17/sc44 /tmp/bore-v17/sc45 /tmp/bore-v17/sc46
python3 tools/test_fair_seek.py /tmp/bore-v17 sc44 sc45 sc46
```

Next: SC47 onward and the ending, then an uninterrupted assembled pilot review to check pacing and continuity. Preserve the title and prior game work.
