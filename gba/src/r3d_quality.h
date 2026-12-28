#ifndef GBA_R3D_QUALITY_H
#define GBA_R3D_QUALITY_H
/* The 3D view's two levels, both painted at 240x160 with nothing enlarged:
 *   0 full    120 rays, two pixels wide
 *   1 sharp   60 rays, four pixels wide, two samples to a ray (r3d_px.s)
 * `half`: the view's edges fall on whole rays of the sharp level. */
static inline int r3d_quality_tier(int requested, int smooth, int half)
{
    return half && (smooth || requested) ? 1 : 0;
}

/* Sticky bits 0/1 are never cleared during a run. Bits 2/4 describe the
 * observed full-screen levels and can be reset by the harness. */
static inline unsigned r3d_quality_observation(int rays, int rows)
{
    if (rays == 60 && rows == 160) return 1u | 4u;
    if (rays == 120 && rows == 160) return 1u | 16u;
    return 1u | 2u;
}
#endif
