# Console parity and household recovery design

Date: 2026-11-29 (America/Chicago)
Baseline: `3407e5e9d46a087ea5666402b901c7d5a03e38bc`.

## Intent and authorization

Continue the original BOREagotchi game, its ports, and the Hoof sequel prototype without losing recovered work. The owner has explicitly authorized continued improvements and normal direct pushes to `main`. This pass uses the existing C99 implementations and tests. The coordinator will implement the bounded tasks inline and obtain an independent final review; routine choices below are implementation decisions, not new owner requirements.

## PS1 distant actor work

The PS1 billboard path retains its stable `fx_dist` insertion sort. Add signed axis comparisons after subtracting the camera position and before projection. Reject only values outside `[-R,R]`, where `R = INT2FIX(30 * CELLU)`. Because `fx_dist` floors the exact integer square root, an integer raw axis greater than R guarantees a result greater than R. Keep the existing exact radial rejection for survivors, including `(R,1)`, equal-distance slot order, null image handling, the billboard cap and the third-person player entry.

Approaches considered: replacing the PS1 sorter with the non-PS1 sorter would add more code and broaden the memory/ordering change. A conservative prefilter removes provably discarded work with no persistent state. Use that prefilter. Cathedral and Graveyard are among the original seven listed PS1 maps and contain distant actors; raw map counts are not gameplay timing measurements.

Acceptance uses the actual PS1-preprocessed combat source, real distance math, a linker call counter and deterministic image collaborators. Compare baseline and changed billboard transcripts across boundary and seeded layouts. Require fewer distance calls in a forward distant-actor case. Actual PS1 memory checks remain mandatory; operation counts are not an FPS claim.

## PS2 palette-correct shadows

The PS2 image renderer currently fills shadow texels with PAL_GRAY_D. This can brighten black and discards the background's color. Reuse its existing clipped `plat_shade_rect(..., 5)` so shadowed pixels receive the same palette operation as the native reference. Keep source transparency, scale clamping, horizontal flip, silhouette foreground, shadow offset and drawing order.

Approaches considered: a different flat shadow color would still be incorrect on colored backgrounds; GS blend changes are broader than this indexed-renderer defect. Reuse the existing palette shading operation, with no buffers or asset changes. Extend the actual PS2 presenter host fixture with hand-checked shadow cases and an independent output-pixel oracle across scales, flags and clipping. Retain its viewport/upload checks and run sanitizers. PS2 remains experimental.

## Sequel hungry-household recovery

An empty pantry can deadlock when every capable adult has hunger below 45. Preserve the current preference for a capable adult with hunger at least 45. Only when none exists, let the first capable hungry adult in existing deterministic need order buy food. Capability still requires present, ready, adult, health at least 35, and energy at least 30 after the daily drain.

Approaches considered: removing the hunger predicate outright would change successful mixed-household schedules. A preferred-then-fallback selection fixes the blocked household while preserving that behavior. Shopping still costs 12 funds, buys two servings and consumes one featured action. Keep need ordering and dependent tie breaks. The shopper may eat on the next day. No free rewards, new stock, save fields, public API or console implementation is added.

Tests cover solo recovery, well-fed-adult preference, dependents, eligibility/resource boundaries and HFH1 save/reload. The full prototype gate checks effects on coherent world commands. It remains a native mechanics prototype.

## Preservation and verification

Keep authored content, assets, first-game/sequel histories, save layouts and capacities unchanged. No new runtime allocation or permanent buffers. Keep PS1 at least 73,728 bytes below its stack top and pass existing GBA RAM/stack gates. Use isolated host fixtures for instrumentation; do not add production testing hooks. Run the current native/generation gate, focused PS1/PS2 fixtures, all sequel suites and the relevant exact-commit CI builds. Publish one reviewed feature batch to main with a normal non-forced update, preserving any concurrent commits. Package only verified game artifacts from the resulting revision.
