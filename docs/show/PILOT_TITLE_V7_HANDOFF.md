# Pilot title V7 — shared huggles and conversation acting

Base: main `fbc841b963a3d6eb9877a23cf8d4939f580bdd9a`. Keep all game code, cast designs, musical arrangement, lyric changes and existing story timing. The opening retains its quick musical editing; the episode should feel more observational and human, not simply a slowed-down version of the opening. Build the actual scene code, rather than reinterpreting the characters in a separate animation generator.

## Implemented

- `rig.h`, `rig.c`: opt-in body/foreground-arm compositing, with the same joints and palm targets in both passes. The second pass does not repaint the torso, tail, shadow, feet or face. A foreground arm is explicitly selected per embracing character rather than inferred from the body's yaw. The toy-cupping option allows Pip's second connected arm to render over Mr. Flops while the first keeps holding him. Default rig and other shots are unchanged.
- `scenes/title_5_huggle.h`: reciprocal paired poses with a common partner space, deliberate contact heights and elbow sides, an approach, a held embrace and a release; smaller groups with distinct silhouettes rather than overlapping torsos. Nana/Sunny and Hattie/Kevin use both body passes before the visible contact arms. Rework the smaller prop embraces as cradle actions (Steamy's ducks; Sunny's pet), not separate unattached objects. Fuzz's and Bloom's one-sided contact poses now use a foreground arm. Pip's first Mayor declaration shot (frames 2010–2039) has a readable miniature clipboard, a look up, questioning paw, then a two-paw embrace of his toy. The Mayor's later definition/Nana reaction remains restrained. The second huggle refrain preserves the closed Wall, the light progression, and silhouettes on the other side. Pip hugs his own toy; Sunny remains silent; Mascotty remains static.
- `scenes/sc23.c`: a representative pilot acting pass on the fireworks conversation. Use the title's actual Pip and Sunny rigs, a continuous held toy, gestures motivated by dialogue, listening eyelines and a quieter afterthought. Preserve the existing dialogue, five-shot schedule, punchline and audio cue IDs. The Mayor slows into the interaction and then leaves, rather than racing past during the line. A fixed lantern, closed fair booths, warm ground-light and coherent paving support the location. Replace game-like speech boxes with a narrow caption band so the audience can see the acting. This is one completed scene pass, not a claim that the entire pilot is finished.

## Verification

Built `title`, `sc23`, `sc43`, `rigsheet2`, and `pilot` using the existing Makefile. Existing unused-code warnings remain. Title: 98.00 seconds / 2,940 frames. SC23: 28.00 seconds / 840 frames. SC43 retains 40.00 seconds. All 18 sampled title frames outside the huggle/turnaround section exactly matched the previous V6 renderer. Existing C contact solver: 105,840 cases passed. New body/foreground-layer test: 300 actual renderer poses passed (including silhouettes; hand anchors match in all three passes, and foreground leaves head/foot anchors unchanged).

```
cd pilot_proof
make BUILD=/tmp/bore-v7 /tmp/bore-v7/title /tmp/bore-v7/sc23 /tmp/bore-v7/sc43 /tmp/bore-v7/rigsheet2 /tmp/bore-v7/pilot
cc -O2 -std=c11 -I. -I../trailer -I../core/include -I/tmp/bore-v7 tools/test_hug_layers.c rig.c ../trailer/tk.c ../trailer/tk_chibi.c wd.c -lm -o /tmp/bore-v7/test_hug_layers
/tmp/bore-v7/test_hug_layers
```

The full title and 18.67 s huggle excerpt are rendered at native 240x160 / 30 fps, then nearest-neighbour upscaled to 960x640. The V6 provisional soundtrack is retained. SC23 uses its existing scratch instrumental/babble mix (not final recorded dialogue). The supplied materials do not include the final singing models or exact spoken Mayor declaration, so no new vocal take is claimed. The declaration in the title is a visual clipboard gag, not fabricated new canon dialogue.

Next: use SC23 as the example for the shot-by-shot pilot acting and background pass: believable eyelines, hands motivated by a prop or a partner, a short anticipation, a purposeful hold, reaction, and settle. Prioritize existing hugs, exchanges and multi-character scenes. Preserve pauses and the episode's dramatic contrast; do not indiscriminately slow the title or retime the established music. Continue the outline/script V3 process and final voice recording separately.
