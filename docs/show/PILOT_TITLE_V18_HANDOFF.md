# Pilot V18 — the final intermission and the name

Base: `c4b45bc57b29e145e018259607cc78cec208603d` (V17). Continue the animation pass in the original 240x160 C engine. No game changes.

* SC47/48 (5 s each): replace the older bundled EC3 prototype with dedicated render targets. Same three candles, rail and 22:59 clock; two spent wicks, one golden flame that leans toward the Wall on return. A motionless distant Mascotty appears only on the return. Use a seamless five-second movement cycle and the existing scratch hook/RIFF motif. No added flash: photosensitivity review of the final episode master remains outstanding.
* SC49 (20 s): align the bandstand marks and the held adult poses with the revised SC46 (not an assertion of exact cross-scene pixel parity). Frozen set clock; deliberate exceptions only for the scripted Nana/Mayor reaction, Bonejangles, Sunny, Pip and the pet. Sunny takes the paper and holds it under their eyes; no spoken dialogue for Sunny. Keep the scratch bell, paper and silence timing; no retime to screenplay v2's slightly different cue grid.
* SC50 (30 s): stage the toy transfer from left to right hand before the climb, then a left-hand gesture toward the page. Opt-in `rig_flops_transfer()` uses the actual palm anchors and is called only in the new scene. Keep Pip separated from Bonejangles, no fog on Pip; the released puff appears only in the Bonejangles close-up. Held adult clocks and mute interval, top-to-bottom rib overlay drain, connected flame and staggered adult/crowd thaw; close on Pip's relief. Preserve the spoken lines, scratch audio and renderer timeline. Page exchange, stairs and toy handoff are authored/clamped approximations, not fully simulated multi-character constraints.

## Verification

V17 main and local blobs for the affected existing scenes, shared rig and seek test agree. Six native targets (title, pilot, SC47, SC48, SC49, SC50) build with the existing shared-helper warnings. 167 standalone-versus-continuous RGB frame comparisons passed. SC49/50 WAVs match the prior scratch WAVs byte for byte. The title's 2,940 native RGB frames match the prior SHA-256 `7107bcb0d663ad21c3c2277fa18abd106a2590487e77eb0b0eb00f53503f4a4c`. The combined MP4 has 1,800 video frames at 30 fps (60.00 s), upscaled to 960x640 by nearest neighbor. New break-card music, babble voices and the title vocal remain provisional. AAC may introduce audio padding.

Reproduce:

```sh
cd pilot_proof
make BUILD=/tmp/bore-v18 /tmp/bore-v18/title /tmp/bore-v18/pilot /tmp/bore-v18/sc47 /tmp/bore-v18/sc48 /tmp/bore-v18/sc49 /tmp/bore-v18/sc50
python3 tools/test_fair_seek.py /tmp/bore-v18 sc47 sc48 sc49 sc50
```

## Remaining assembly work

SC51–56 still use the older Act Four staging; reanimate them and match the name-reveal cut. `end.c` already contains the tag (SC57–58), credits (SC59), and post-credits button (SC60), so these are review/polish work, not missing scripts. All scene numbers 14–56 now have dedicated scene render targets; use the revised numbered eyecatches rather than the legacy `ec.c` blocks. The cold-open `pilot` binary, title, all numbered scenes and `end` must be assembled and checked against the timing ledger. Script v3, the final voice mix, timing discrepancies (including SC40) and the uninterrupted episode review are not completed by V18.
