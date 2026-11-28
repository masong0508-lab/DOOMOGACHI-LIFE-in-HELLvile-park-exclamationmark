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

## Dreamcast Talk mismatch — actual screenshot investigation

At b4103ac0, GBA, PS1, core and PS2 CI passed. Dreamcast run 46195941360 failed only the home_talk_visit frame tv_3_talk_after.png: 97.785% exact and close. Downloaded screenshot artifact 15283573869 and compared the 640x480 capture reduced to 320x240 against the native frame in RGB565: 1,701 different logical pixels. The room and topic agree; the four suggested replies differ (Dreamcast begins "I don't know much about melon bread.", native "Tell me about melon bread."). Both runs completed with Bond +4 and no script failures. This is a semantic suggestion divergence, not simply an imperfect raster. Keep both 98% gates unchanged. Add an explicit read-only trace after each scripted talk-read on both native and Dreamcast: generator seed, turn, exchange, menu refresh, thread, recent history, listener state and actual quick-reply rows. On failure print the two traces in CI. Also complete and bound the debug row-kind lookup for the PS2 lifetime row. Root cause of the suggestion divergence remains unverified; no claim of a rendering fix. Local full checkout unavailable (DNS); native and console CI must validate the diagnostic change.
