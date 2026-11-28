# First-game cross-port integration — 2026-11-28

This draft combines the previously verified title/GBA 3D/PS2 cache branch
(8a9a43ce) and household/life-event/memory-card branch (4b96f6b5).
The common ancestor is 795e6360. The only overlapping changed file
was the PS2 memory-card mock test; retain both the large-save tests and the
transport-failure tests, with the larger test buffer. Retain the newer
memory-card transport (RPC errors are not missing banks).

Release gate: run native sanitizer tests, GBA ROM/mGBA, PS1 disc, Dreamcast
CDI/KOS/Flycast, PS2 EE/pad/memory card/compact image/boot capture at the exact
integration head. Earlier branch successes do not certify this combined revision.
Dreamcast Talk visit parity failed on the earlier integration head; keep the
98% exact/close thresholds, print individual failing frame names and preserve
screenshots for diagnosis. No threshold reduction or visual quality claim.

The sequel remains on its own development branch; the first-game build does not
include its prototype sources. Keep original save layouts and boot filenames.
Do not merge or publish a new release until the integrated gates are verified.
