# GBA exact magnified wall sample reuse — 2026-12-02

Base: `67a3b0cb90f6d229e39ac22f8d9a29fc623d9994`. [Main CI run 46808535128](https://github.com/masong0508-lab/DOOMOGACHI-LIFE-in-HELLvile-park-exclamationmark/actions/runs/46808535128) completed the GBA census but failed the existing Balanced first-person 21 FPS gate (19.8 FPS). No gate or quality setting changed. The previous movement optimization did not improve rounded census FPS.

## Change

- Preserve the 120x80 minimum and all map content. Reuse one lit texel when both wall lanes match, on long spans below 1/8 texel per row.
- Reuse two rows when a four-row group is unsafe or too long. Neither burst crosses a fractional carry. All other spans retain their original general loops.
- Extend the engine ROM wall-face fixtures to 192 cases, testing shared/split samples, wrap at row 63, short and odd tails, independent scalar pixels and destination guards.

## Evidence

Source-algorithm arithmetic model: 16,982,830 matching row samples across 886,432 spans; 1,166,158 two-row groups and 2,997,948 four-row groups. This is not actual assembly execution. The estimated IWRAM code growth is 64 bytes; the prior measured 3D overlay had 8 free bytes and the stack had 100 bytes above its minimum. Target linker report, engine tests, visual clarity, and same-revision emulator FPS remain mandatory. No measured speed improvement claimed. Revert or revise if memory, performance or pixel parity regresses rather than relaxing gates.

## Build recovery

The first hosted run (46882151946) and the Hoof GBA build (46882151849) rejected two `ldrbne` mnemonics in the new magnification path. The source uses GNU ARM divided syntax, so match the already-established `ldrneb` spelling in the same file. This correction changes no operation, sample or branch condition. The primary CI ARM7TDMI preflight now assembles `r3d_loops.s` as well as `video_loops.s` before the asset bake. No new target performance result is available until the corrected revision builds and runs.
