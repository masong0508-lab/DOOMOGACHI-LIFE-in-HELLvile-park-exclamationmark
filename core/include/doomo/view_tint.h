/* Pixel-exact ordered tint for indexed reference renderer scanlines. */
#ifndef DOOMO_VIEW_TINT_H
#define DOOMO_VIEW_TINT_H
#include <stdint.h>

/* left/right are already clamped to the frame. Every selected pixel is
 * remapped once; preserving absolute phase also keeps off-center views
 * and masked edge pixels identical to the per-pixel Bayer walker. */
static inline void doomo_tint_scanline(uint8_t *row, int left, int right, int y,
                                       unsigned level, const uint8_t map[256])
{
    static const uint8_t bayer[4][4] = {{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    if (level >= 16u) {
        for (int x = left; x < right; ++x) row[x] = map[row[x]];
        return;
    }
    const uint8_t *phases = bayer[(unsigned)y & 3u];
    for (unsigned lane = 0; lane < 4; ++lane) {
        if (phases[lane] >= level) continue;
        /* Only visit written pixels, with no per-pixel threshold load or
         * branch. No new framebuffer, palette copy, or alignment demand. */
        int x = left + (int)((lane - (unsigned)left) & 3u);
        for (; x < right; x += 4) row[x] = map[row[x]];
    }
}
#endif
