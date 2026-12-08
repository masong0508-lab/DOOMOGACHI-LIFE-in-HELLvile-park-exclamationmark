/* Exact build-time colour variants for frequently drawn static props. */
#ifndef GBA_SPRITE_SHADES_H
#define GBA_SPRITE_SHADES_H

#include "doomo/types.h"

/* Returns the first original texel of a complete image with this screen
 * position's ordinary colormap/night/tint result, or NULL when not baked.
 * Rows have stride (img->w + (x & 3) + 3) & ~3. Leading/trailing zeros
 * align source texels with their destination without changing img->w.
 * Only canonical static art is eligible; dynamic bodies and custom maps
 * keep the ordinary renderer. Source transparency is unchanged. */
const uint8_t *gba_sprite_shades_pixels(const DoomoImage *img,
                                      const uint8_t *cm, int x, int y);

#endif
