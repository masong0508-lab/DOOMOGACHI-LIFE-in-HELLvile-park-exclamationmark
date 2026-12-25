/* Precoloured prop pixels trade unused cartridge space for repeated
 * per-pixel colour work. They do not change art, uniform gameplay lighting,
 * draw order, transparency or the generic fallback. */
#include "sprite_shades.h"
#include "ow_int.h"
#include "doomo/sprites.h"
#include "doomo/palette.h"

#if defined(GBA_SPRITE_SHADES) && GBA_SPRITE_SHADES && !defined(ENGINE_TEST)
#include "sprite_shades_format.h"
extern const uint32_t gba_sprite_shades[];
extern const uint8_t gba_sprite_shades_end[];

/* The frame table of one colour state (map, night and tint), or NULL when
 * the bank does not hold it. */
static const uint32_t *shade_state(const uint8_t *cm)
{
    const uint32_t *blob = gba_sprite_shades;
    const uint8_t *bytes = (const uint8_t *)blob;
    uintptr_t colour, tint_offset;
    uint32_t key, state, total;
    unsigned level, night = 0, tint = 0, strength = 0;
    colour = (uintptr_t)cm - (uintptr_t)doomo_art_colormap;
    if (colour >= sizeof doomo_art_colormap || (colour & 255u)) return NULL;
    level = (unsigned)(colour >> 8);
    /* Without the frame's composed tables the generic sprite path uses
     * only cm; the dormant night/tint fields then have no effect. */
    if (owf.luts) {
        if ((owf.night && owf.night != 16) ||
            (owf.tint_level && owf.tint_level != 16)) return NULL;
        if (owf.night) {
            tint_offset = (uintptr_t)owf.night_map - (uintptr_t)doomo_art_tintblend[TINT_NIGHT];
            if (tint_offset >= sizeof doomo_art_tintblend[TINT_NIGHT] || (tint_offset & 255u)) return NULL;
            night = (unsigned)(tint_offset >> 8);
            if (night & 1u) return NULL;
        }
        if (owf.tint_level) {
            tint_offset = (uintptr_t)owf.tint_map - (uintptr_t)doomo_art_tintblend;
            if (tint_offset >= sizeof doomo_art_tintblend || (tint_offset & 255u)) return NULL;
            tint_offset >>= 8;
            tint = (unsigned)(tint_offset / DOOMO_TINT_BLEND_LEVELS);
            strength = (unsigned)(tint_offset % DOOMO_TINT_BLEND_LEVELS);
            if (strength > 8u) return NULL;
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
    return (const uint32_t *)(const void *)(bytes + state);
}

/* The last two states asked for: a frame's props use one or two (the
 * day's light level and the fullbright one), and working a state out
 * costs more than drawing a small prop. */
typedef struct ShadeMemo {
    const uint8_t *cm, *night_map, *tint_map;
    const uint32_t *frames;
    uint8_t night, tint_level, luts, ok;
} ShadeMemo;
static ShadeMemo shade_memo[2];
static uint8_t shade_last;

static const uint32_t *shade_frames(const uint8_t *cm)
{
    const uint8_t luts = owf.luts != NULL;
    ShadeMemo *m = &shade_memo[shade_last];
    int i;
    for (i = 0; i < 2; i++) {
        if (m->ok && m->cm == cm && m->luts == luts &&
            (!luts || (m->night == (uint8_t)owf.night && m->tint_level == (uint8_t)owf.tint_level &&
                       m->night_map == owf.night_map && m->tint_map == owf.tint_map))) return m->frames;
        shade_last ^= 1u;
        m = &shade_memo[shade_last];
    }
    /* neither: the older one goes */
    shade_last ^= 1u;
    m = &shade_memo[shade_last];
    m->cm = cm;
    m->luts = luts;
    m->night = (uint8_t)owf.night;
    m->tint_level = (uint8_t)owf.tint_level;
    m->night_map = owf.night_map;
    m->tint_map = owf.tint_map;
    m->frames = shade_state(cm);
    m->ok = 1;
    return m->frames;
}

const uint8_t *gba_sprite_shades_pixels(const DoomoImage *img,
                                      const uint8_t *cm, int x, int y)
{
    const uint8_t *bytes = (const uint8_t *)gba_sprite_shades;
    const uint32_t *frames;
    uint32_t frame, phases, pixels, phase, total, pad, stride;
    if (!img || !cm) return NULL;
    frame = img->uid - DOOMO_ART_SPR_UID;
    if (frame >= doomo_art_frame_total || img != &doomo_art_frames[frame]) return NULL;
    frames = shade_frames(cm);
    if (!frames) return NULL;
    total = gba_sprite_shades[1];
    phases = frames[frame];
    if (!phases || (phases & 3u) || phases > total || 64u > total - phases) return NULL;
    phase = (((uint32_t)y & 3u) << 2) | ((uint32_t)x & 3u);
    pad = (uint32_t)x & 3u;
    stride = ((uint32_t)img->w + pad + 3u) & ~3u;
    pixels = ((const uint32_t *)(bytes + phases))[phase];
    if (!pixels || (pixels & 3u) || pixels > total ||
        stride * img->h > total - pixels) return NULL;
    return bytes + pixels + pad;
}

const uint8_t *gba_sprite_mirror_pixels(const DoomoImage *img, const uint8_t **bounds)
{
    const uint32_t *blob = gba_sprite_shades, *footer, *entry;
    const uint8_t *bytes = (const uint8_t *)blob;
    uint32_t frame, total, table, pixels, rows, first;
    if (!bounds) return NULL;
    *bounds = NULL;
    if (!img) return NULL;
    frame = img->uid - DOOMO_ART_SPR_UID;
    if (frame >= doomo_art_frame_total || img != &doomo_art_frames[frame] ||
        !img->w || !img->h || img->w > DOOMO_ART_ROW_END_MASK) return NULL;
    total = (uint32_t)((uintptr_t)gba_sprite_shades_end - (uintptr_t)bytes);
    if (total < GBA_SPRITE_MIRROR_FOOTER_WORDS * 4u || (total & 3u) ||
        blob[0] != GBA_SPRITE_SHADES_MAGIC || blob[1] != total ||
        blob[2] != doomo_art_frame_total || blob[3] != GBA_SPRITE_SHADES_KEY_COUNT) return NULL;
    footer = (const uint32_t *)(const void *)(bytes + total - GBA_SPRITE_MIRROR_FOOTER_WORDS * 4u);
    if (footer[0] != GBA_SPRITE_MIRROR_MAGIC || footer[1] != doomo_art_frame_total || footer[3]) return NULL;
    table = footer[2];
    total -= GBA_SPRITE_MIRROR_FOOTER_WORDS * 4u;
    first = (GBA_SPRITE_SHADES_HEADER_WORDS + GBA_SPRITE_SHADES_KEY_COUNT) * 4u;
    if (table < first || (table & 3u) || table > total ||
        (uint32_t)doomo_art_frame_total * 8u > total - table) return NULL;
    entry = (const uint32_t *)(const void *)(bytes + table) + frame * 2u;
    pixels = entry[0]; rows = entry[1];
    if (pixels < first || (pixels & 3u) || pixels > table ||
        (uint32_t)img->w * img->h > table - pixels ||
        rows < first || (rows & 3u) || rows > table ||
        (uint32_t)img->h * 2u > table - rows) return NULL;
    *bounds = bytes + rows;
    return bytes + pixels;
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

const uint8_t *gba_sprite_mirror_pixels(const DoomoImage *img, const uint8_t **bounds)
{
    (void)img;
    if (bounds) *bounds = NULL;
    return NULL;
}
#endif
