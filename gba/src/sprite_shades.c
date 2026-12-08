/* Precoloured prop pixels trade unused cartridge space for repeated
 * per-pixel colour work. They do not change art, screen-space dithering,
 * lighting, draw order, transparency or the generic fallback. */
#include "sprite_shades.h"
#include "ow_int.h"
#include "doomo/sprites.h"
#include "doomo/palette.h"

#if defined(GBA_SPRITE_SHADES) && GBA_SPRITE_SHADES && !defined(ENGINE_TEST)
#include "sprite_shades_format.h"
extern const uint32_t gba_sprite_shades[];
extern const uint8_t gba_sprite_shades_end[];

const uint8_t *gba_sprite_shades_pixels(const DoomoImage *img,
                                      const uint8_t *cm, int x, int y)
{
    const uint32_t *blob = gba_sprite_shades;
    const uint8_t *bytes = (const uint8_t *)blob;
    uintptr_t colour, tint_offset;
    uint32_t frame, key, state, phases, pixels, phase, total, pad, stride;
    unsigned level, night = 0, tint = 0, strength = 0;
    if (!img || !cm) return NULL;
    frame = img->uid - DOOMO_ART_SPR_UID;
    if (frame >= doomo_art_frame_total || img != &doomo_art_frames[frame]) return NULL;
    colour = (uintptr_t)cm - (uintptr_t)doomo_art_colormap;
    if (colour >= sizeof doomo_art_colormap || (colour & 255u)) return NULL;
    level = (unsigned)(colour >> 8);
    /* Without the frame's composed tables the generic sprite path uses
     * only cm; the dormant night/tint fields then have no effect. */
    if (owf.luts) {
        if (owf.night < 0 || owf.night > 16 || (owf.night & 1) ||
            owf.tint_level < 0 || owf.tint_level > 8) return NULL;
        night = (unsigned)owf.night;
        strength = (unsigned)owf.tint_level;
        if (night && owf.night_map != doomo_art_tintmap[TINT_NIGHT]) return NULL;
        if (strength) {
            tint_offset = (uintptr_t)owf.tint_map - (uintptr_t)doomo_art_tintmap;
            if (tint_offset >= sizeof doomo_art_tintmap || (tint_offset & 255u)) return NULL;
            tint = (unsigned)(tint_offset >> 8);
        }
    }
    key = (((level * 9u + night / 2u) * TINT_COUNT + tint) * 9u + strength);
    total = blob[1];
    if (blob[0] != GBA_SPRITE_SHADES_MAGIC ||
        total != (uintptr_t)gba_sprite_shades_end - (uintptr_t)bytes ||
        blob[2] != doomo_art_frame_total ||
        blob[3] != GBA_SPRITE_SHADES_KEY_COUNT || key >= blob[3]) return NULL;
    state = blob[4u + key];
    if (!state || (state & 3u) || state > total ||
        (uint32_t)doomo_art_frame_total * 4u > total - state) return NULL;
    phases = ((const uint32_t *)(bytes + state))[frame];
    if (!phases || (phases & 3u) || phases > total || 64u > total - phases) return NULL;
    phase = (((uint32_t)y & 3u) << 2) | ((uint32_t)x & 3u);
    pad = (uint32_t)x & 3u;
    stride = ((uint32_t)img->w + pad + 3u) & ~3u;
    pixels = ((const uint32_t *)(bytes + phases))[phase];
    if (!pixels || (pixels & 3u) || pixels > total ||
        stride * img->h > total - pixels) return NULL;
    return bytes + pixels + pad;
}
#else
/* Engine-only cartridges keep their diagnostic ROM sizes and baseline
 * hashes; their renderer still exercises the exact generic span path. */
const uint8_t *gba_sprite_shades_pixels(const DoomoImage *img,
                                      const uint8_t *cm, int x, int y)
{
    (void)img; (void)cm; (void)x; (void)y;
    return NULL;
}
#endif
