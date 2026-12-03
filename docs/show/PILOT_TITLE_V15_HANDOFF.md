# Pilot V15 — prize case, second intermission and the bubble-wand march

Base: `8517a13d4a215cd8e0a65c73842fd18c5e5707a0`, the recovered V14 production pass on main. Retain the V9–V14 work and the original 98-second intro. This pass changes only the TV proof renderer, a frame regression test and this production note. No gameplay engine changes.

## Reanimated sequence

- **SC37 (27 s / 810 frames)** — Sunny uses the title rig rather than the legacy sprite; their eyes, head and torso respond to the signs and sounds, with a planted walk and a deliberate stop. The pet stays on the head. The booth and prize case have more dimensional silhouettes, visible prizes, contained lamp light and staggered closing imps. Preserve the three original prize labels, Rivet's note, the paw contact and the beep. The paw's close-up uses a connected sleeve and continuous squash and release, and the final shot returns to Sunny with the pet physically supported, rather than a floating insert.
- **SC38/39 (5 s / 150 frames each)** — add the previously absent second intermission pair using the original engine and the scripted eggshell composition, 21:40 clock, crack sound, hook/RIFF motifs and lower demon beep. Keep Mascotty stationary in the return card, far in the background. The two shells remain in the same layout with looped sway. Music and effects are provisional. The low-intensity color transformation is not a certified flash-safety test.
- **SC40 (40 s / 1,200 frames)** — replace Sunny and Steamy with the existing title rigs; improve facing and planted stride, tether the wand and duck pole to rendered grips, support the pet on Sunny's head, and place the marching bubbles at fixed birth positions in world coordinates. The bubble origins are authored approximations, not exact historical hand samples. The bake tent and approaching demons no longer move with the camera. Steamy's whole body descends behind the water plane, while the rubber duck remains afloat. Preserve the original cute-mode side-view composition, timing, dialogue, truth insert boundaries and the empty prize case. The clipboard now includes the scripted weather correction. The carried prop silhouettes, fixed birth offsets and simple marching cycles still merit a further shot-specific pass.

## Verification and limitations

All six local native targets build: title, pilot, SC37–40. The original SC37 and SC40 scratch WAVs match the revised WAVs byte-for-byte; the new break cards have their own temporary audio. The title's complete 2,940-frame native RGB stream SHA-256 remains `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c`, 98.00 seconds. The extended scene test passes 197 standalone-versus-continuous frame comparisons. The final exports have 2,310 native frames, 77.00 seconds at 30 fps, scaled from 240x160 to 960x640 with nearest-neighbour sampling. The combined preview uses separately encoded AAC segments; a few milliseconds of encoder padding are possible. Original unused-helper compiler warnings persist; reproducibility does not establish final artistic quality. The v2 screenplay allots 50 seconds for SC40, but its existing executable and soundtrack run 40 seconds; this pass deliberately retains those 40 seconds rather than silently retiming the pilot. Full episode assembly, final voices and dialogue, a complete script v3 lock, the cold-open mix, and the remaining Act Three shots still need work.

```sh
cd pilot_proof
make BUILD=/tmp/bore-v15 /tmp/bore-v15/title /tmp/bore-v15/pilot /tmp/bore-v15/sc37 /tmp/bore-v15/sc38 /tmp/bore-v15/sc39 /tmp/bore-v15/sc40
python3 tools/test_fair_seek.py /tmp/bore-v15 sc37 sc38 sc39 sc40
```

Next: SC41 onward, following the original action and dialogue beats; improve pose silhouettes, stage geography, cut transitions and the pacing of the first-person sequence. Preserve the intro and all previous content. No claims of a finished pilot or a completed voice mix.
