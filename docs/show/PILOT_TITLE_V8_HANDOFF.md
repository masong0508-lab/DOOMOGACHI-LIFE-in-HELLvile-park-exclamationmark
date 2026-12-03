# Pilot / title V8 — motivated facing and quieter acting

Base: `cefd41a6e1dbfc8b6e6efacfd709137af067fad0`. Preserve V7 hand contacts, closed-Wall geography, title score, 98-second runtime, all game source and prior handoff work. The title remains energetic; the episode should gain personality through motivated acting rather than more random motion or uniformly slower cutting.

## Implemented

- Shared rig: opt-in `act_focus` and absolute head yaw separate from body turn. Continuous three-quarter projection moves the muzzle and ear roots and foreshortens the turned-away eye; eyes and head may anticipate the torso. Auto drawing timing recognizes quick eye/head turns. The old look remains available at zero projection weight, and Mascotty's face is excluded. Hand contact coordinates and planted feet do not depend on the new head direction.
- Title pre-chorus: Sunny hears the knock, shifts eyes, turns the head, then finishes the torso turn before the next musical cut. The Huggle partners look at one another before contact, soften their gaze at the held squeeze and separate their focus at release. Pip follows the clipboard, Mayor and toy in sequence; Nana's restrained recoil and cradle scenes now have clearer eyelines. No edits to the score, lip-sync source or cut schedule.
- SC16, gate/fountain: use the title's Sunny skin and jointed rig; real planted walk, connected suitcase, a deliberate listening reaction and reach for the page. Page follows the hand anchor after retrieval. Shorten the internal page insert so a quiet reaction plays before the next fountain laugh. Add a grounded gate entrance, clear foot framing and a real step back. Sunny remains silent. Scene stays 13 seconds.
- SC17, Hook-a-Duck: use Steamy's actual title model instead of the older critter with separately overpainted frog eyes and hands. Connect the pole to a grip and animate the point, skeptical inspection and sink. Sunny turns to the unusual duck and reacts to the squeak. The suitcase carries forward. Add a return to the keeper's reaction after the duck insert, a caption band and stall details. Scene stays 14.5 seconds; story, cues and dialogue retained.
- SC23, fireworks: stagger Pip's and Sunny's eyes, head and body facing as the Mayor arrives/departs. Pip looks toward Mr. Flops and holds the disappointed reaction rather than snapping all features at once. No dialogue retiming. Scene stays 28 seconds.

## Verification

Built `title`, `sc16`, `sc17`, `sc23`, `sc43`, `pilot` with the native C engine. Existing unused-code warnings remain. `title` renders 2940 frames, `sc16` 390, `sc17` 435, `sc23` 840, each at 30 fps. Source frames 240x160, nearest-neighbour export 960x640. 21 sampled frames outside the selected title shots match V7 pixel-for-pixel. New test: 1,350 facing/anchor cases, 32 deterministic seek-back comparisons. Existing contact/layer tests: 105,840 and 300 passed. These are geometry/render checks, not an automatic measurement of acting quality. The pilot is not yet finished; SC16/17/23 and the title edits are the completed pass. The supplied singing models are absent; keep V7's provisional vocal edit and pilot scratch audio.

```
cd pilot_proof
make BUILD=/tmp/bore-v8 /tmp/bore-v8/title /tmp/bore-v8/sc16 /tmp/bore-v8/sc17 /tmp/bore-v8/sc23 /tmp/bore-v8/sc43 /tmp/bore-v8/pilot
cc -O2 -std=c11 -I. -I../trailer -I../core/include -I/tmp/bore-v8 tools/test_focus.c rig.c ../trailer/tk.c ../trailer/tk_chibi.c wd.c -lm -o /tmp/bore-v8/test_focus
/tmp/bore-v8/test_focus
```

Next: reanimate other legacy fair encounters SC18 onward, verify screen direction and prop continuity between adjacent shots, use wider establishing frames and motivated close-ups, keep visible listening pauses. Review the full pilot in order against the locked story/outline work, and distinguish provisional audio from final voice delivery.
