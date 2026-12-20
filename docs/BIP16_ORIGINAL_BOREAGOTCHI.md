# BIP 16: Original BOREagotchi combat visibility

This pass is for BOREagotchi TIME! in HELLVILE PARK, not Universe’s Hoof or the separate BORE / BORE 2 game line. The patch does not alter save formats, camera controls, asset formats, levels, or the renderer on any console.

- The third-person camera no longer forces a minimum arm beyond an immediate collision. Its usual setback remains unchanged once there's enough clearance.
- In a very narrow floor-to-ceiling gap, position the camera midway instead of applying incompatible margins.
- Live combat hits keep the red damage cue without covering as much geometry, with a lower peak when Reduced Flash is enabled.
- Pickup light no longer replaces stronger portal lighting with a weaker tint at the end of the flash.
- Reuse the camera’s sine/cosine pair and use ordinary signed multiplication for integral arm offsets. There is no precision loss or size increase in the save or frame data. Host parity covers all 4,096 angle entries with both shoulder offsets and both standard non-zoom arm lengths represented.

The shared-core regression tests cover the actual view builder. All four targeted behavior regressions fail on the baseline and pass with these changes. This is not a claim of measured FPS or native console verification; console results must use the exact source revision and game's corresponding image.
