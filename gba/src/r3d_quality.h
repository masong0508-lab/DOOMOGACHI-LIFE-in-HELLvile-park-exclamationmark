#ifndef GBA_R3D_QUALITY_H
#define GBA_R3D_QUALITY_H
/* Stable IDs: 2, 3 and 4 are retired (60x40, 96x64, 80x54).
 * Full-screen views use 120x80 or better. Partial views keep full or
 * half resolution; the fractional scaler needs the whole 240x160 screen. */
static inline int r3d_quality_tier(int requested, int balanced, int smooth, int full, int half)
{
    (void)balanced;
    if (smooth) return half ? 1 : 0;
    if (full && requested == 5) return 5;
    return half && requested ? 1 : 0;
}

/* Sticky bits 0/1 are never cleared during a run. Bits 2/3/4 describe
 * observed full-screen render tiers and can be reset by the harness. */
static inline unsigned r3d_quality_observation(int w, int h)
{
    if (w == 120 && h == 80) return 1u | 4u;
    if (w == 160 && h == 108) return 1u | 8u;
    if (w == 240 && h == 160) return 1u | 16u;
    return 1u | 2u;
}
#endif
