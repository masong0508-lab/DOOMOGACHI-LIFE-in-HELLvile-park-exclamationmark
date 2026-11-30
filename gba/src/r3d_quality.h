#ifndef GBA_R3D_QUALITY_H
#define GBA_R3D_QUALITY_H
/* Stable telemetry IDs: tier 2 is retired (formerly quarter-size).
 * Partial viewports keep full or 2x detail; the adaptive fractional
 * scalers only support the whole 240x160 screen. */
static inline int r3d_quality_tier(int requested, int balanced, int smooth, int full, int half)
{
    if (smooth) return half ? 1 : 0;
    if (full && requested == 5) return 5;
    if (full && balanced && requested >= 2 && requested <= 4)
        return requested == 2 ? 4 : requested;
    return half && requested ? 1 : 0;
}
#endif
