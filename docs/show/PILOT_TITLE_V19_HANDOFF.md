# Pilot V19 — connected Mayor gestures and the closing act

Base: `3e09e990d02635fd90e930cf977e300332040733` (V18). Preserve the original 240x160 native engine, 30 FPS output, and all authored scene durations and audio cues. No gameplay changes.

## Intro acting pass

- Add opt-in articulated Mayor sleeves: shoulder, elbow and wrist use a joined tapered silhouette rather than separately outlined parts. Preserve the arm solver's actual grip endpoints. Connect the neck to the moving head and use grounded legs for the new poses. This is an authored curved sleeve, not a full physical inverse-kinematics or collision solution.
- Enable it for the title; restage the opening ladder brace and paint strokes, conductor, banner, denial and umbrella poses, the declaration to Pip, the definition to Nana, the quiet Wall exchange and final celebration. Stagger the two wings, give movements torso support, and keep the existing beat grid, sung Life chorus and 98-second runtime. Pip's recoil and voluntary toy hug remain on the same cut.
- Native frame comparison: 752 title frames changed; 2,188 are pixel-identical to V18. Original generated title SFX WAV matches V18 byte for byte. The delivered title MP4 copies the existing V9 provisional Life-chorus audio stream.

## Closing act

- SC51–56: improve stage and closed-gate staging, recovered Bonejangles, Fuzz's candle-safe embrace, Mayor's farewell, Pip's toy and crate reactions, walking to Launch Hill, and reactions to the final fireworks. Preserve the scene durations of 45, 20, 25, 35, 12 and 48 seconds.
- `end.c`: morning tag uses the newer Sunny/Nana rig and distance-driven walking, supported pet and continuous hop to the sill; the dish follows Nana's hand. Credits retain attribution placeholders (not invented) and scroll to include the final line; the post-credit sealed-gate timing remains intact. 75 seconds total for tag, credits and button.
- Apply the opt-in Mayor sleeve to selected revised ending scenes. Prior pilot scenes keep the original rig behavior until deliberately restaged. Some prop transfers, gestures and grip contacts remain authored approximations and the scenery and composition still merit review.

## Verification

Eight targets built (title, SC51–56, end) with existing warnings. 245 standalone-versus-continuous RGB comparisons pass. Final scratch WAVs for all eight targets match their V18 counterparts byte for byte. All target listings match the V18 durations. Exported title: 2,940 frames, 98 s. Closing compilation: 7,800 frames, 260 s, 30 FPS, nearest-neighbor 720x480. AAC container padding can add a fraction of a second. No final voice production or full episode master is claimed.

```sh
cd pilot_proof
make -j4 BUILD=/tmp/bore-v19 /tmp/bore-v19/title /tmp/bore-v19/sc51 /tmp/bore-v19/sc52 /tmp/bore-v19/sc53 /tmp/bore-v19/sc54 /tmp/bore-v19/sc55 /tmp/bore-v19/sc56 /tmp/bore-v19/end
python3 tools/test_fair_seek.py /tmp/bore-v19 sc51 sc52 sc53 sc54 sc55 sc56 end title
```

Next: uninterrupted assembly (cold open, title, scenes 14–56, end), evaluate shot-to-shot continuity and pacing, resolve outline/script-v3 and timing-ledger discrepancies, replace provisional voices and music, and finalize real credit attributions. Keep all earlier scene revisions.
