# BIP 17: Original BOREagotchi corner clearance and reference tint

The original BOREagotchi TIME! in HELLVILE PARK follows BIP 16. This is not a disc build for Universe's Hoof or BORE 2.

- During a tight chase-camera turn, the new arm can clear a wall while its halfway point lands just inside it. Combat's line-of-sight trace intentionally tolerates contact in its last two units. The camera now rejects a solid eased endpoint before drawing the frame rather than using that tolerance to position the eye. An unobstructed half-step still eases normally.
- The PlayStation 2/reference renderer visits only pixels selected by the same original ordered tint pattern. This removes a screen-wide per-pixel threshold read and branch for damage, portal and pickup tint, without altering colors, the viewport boundary, sprites, or memory-card data. GBA continues using its palette blend; PS1 and Dreamcast keep their hardware paths.
- The corner repro fails against BIP 16 and passes after the fix. Native view projection, raycaster regression and eight real combat/level script runs pass. The stand-alone tint verifier compared 390,336 guarded spans. A Linux CPU benchmark checked exact indexed output across five matched 500-frame 320×240 runs: this measures the tint pass alone, not game FPS or EE cycles.

PS1 72 KiB stack reserve, original 480i/480p Play! and GBA/Dreamcast checks must be read from this commit's own jobs. No physical hardware or new Android port is implied.
