# GBA 120x80 exact wall/flat/scaler kernels — 2026-11-30

Base `c89f7a7d2b425d4984ff6345197bdd922ea33cee` (renderer unchanged from 7425b3e). Three isolated arithmetic/store-loop candidates, combined in one atomic main commit to avoid an intermediate engine-test mismatch. No changes to resolution selection, map geometry, paired sample coordinates, textures, colormap/lighting, view distance, actor work, UI, other ports or FPS gates.

- Framebuffer: compute bottom-up row-end pointers once in the ROM entry; update them from the consumed row starts. The 2x expansion still consumes each source halfword once, preserves equal/unequal palette lanes and writes both destination rows right-to-left. Existing offset and odd-width cases remain, and the engine test now explicitly checks a 60-halfword x 80-row source (120x80), all 19,200 destination halfwords (38,400 pixels) and two page-end guards.
- Flats: two equal-color stores per branch in the existing far-average run. Signed conditional store suppresses a nonexistent odd final row; group size, distance-light refresh, interpolation and K-table movement remain unchanged. The production assembler uses the repository's divided-syntax conditional-halfword spelling.
- Paired walls: unroll the existing eight-instruction PAIRPX body four ways instead of two. Enter a partial group through a computed ARM jump; the sample and colormap math is identical. One- and two-row runs have extra dispatch instructions, so this is a candidate pending a real aggregate wall profile. Single-lane FACEBODY is untouched.

Focused local verification: Clang ARM7TDMI assembled old and revised isolated kernels (conditional halfword mnemonic normalized to unified syntax for Clang). A limited decoded-A32 interpreter, with independent pixel oracles, compared both versions: 11 viewport cases including 120x80, partial/offset/odd-width/zero-size cases, far spans 1..16 and paired wall spans 1..160 with random signed/wrapping v and dv, randomized independent textures and colormaps. The whole-page/guard, span pixels and wall final v checks passed (224,238 counted checks per version). Mutating the scaler's second-row write stride failed the offset fixture. Baseline failed all three focused instruction-slot limits; revised version passed:

| Isolated kernel | Baseline slots | Revised slots |
| --- | ---: | ---: |
| 120x80 full scaler | 28566 | 28333 |
| 16-row far flat fill | 49 | 33 |
| 80-row paired wall | 724 | 685 |

Slots are decoded ARM instruction slots (including conditional slots and local return), not cycle-accurate GBA timings. The scaler ROM-to-overlay jump is represented by direct fall-through in both focused kernels. Tests are not the complete ROM, actual VRAM timing or full screenshot verification. No speedup in FPS is claimed. Expected resident 3D overlay delta: -12 scaler, +8 flats, +72 walls = +68 bytes before link layout/alignment; baseline 172 bytes overlay free and stack 6244 with >=6144 required. Hosted memory report must confirm.

Next gate: exact-revision GBA ROM and engine tests, memory reserve, 21 FPS combat quality gate, all 24 census windows and real same-state pixel captures. If the observed wall profile worsens (short spans), reduce unrolling rather than change sample quality. Keep 120x80 or higher at every full-screen draw, and retain the 30 drawn FPS target. Local full checkout/devkitARM/mGBA unavailable, so full CI and timing remain required.
