#ifndef HOOF_DC_PVR_MATH_H
#define HOOF_DC_PVR_MATH_H
#include "../../ps2/src/hoof3d/h3_gif.h"
#include "hoof_dc.h"

typedef struct { float x, y, z, u, v; uint32_t argb, offset; } DcHoofPV;

/* GS alpha 128 is fully opaque; the PVR uses 255. */
static inline unsigned dc_hoof_double(unsigned c) { return c >= 128 ? 255 : 2*c; }
static inline uint16_t dc_hoof_argb4444(uint32_t c)
{
    return (uint16_t)((dc_hoof_double(c >> 24) >> 4) << 12 |
                      (c & 0xf0) << 4 | (c >> 8 & 0xf0) | (c >> 20 & 15));
}
static inline DcHoofPV dc_hoof_vertex(const H3Vert *v, int textured, int fogged,
                                      uint32_t fog_rgb, unsigned sky_layer)
{
    float q = v->q;
    unsigned fog = fogged ? v->fog : 255, inv = 255-fog;
    uint32_t rgb = 0, off = 0;
    for (unsigned s = 0; s <= 16; s += 8) {
        unsigned c = s == 16 ? v->r : s == 8 ? v->g : v->b;
        if (textured) c = dc_hoof_double(c);
        rgb |= ((c * fog + 127) / 255) << s;
        off |= ((((fog_rgb >> s) & 255) * inv + 127) / 255) << s;
    }
    return (DcHoofPV){
        2*HOOF_DC_X + v->x * (480.0f/H3_W),
        2*(HOOF_DC_Y+15) + (v->y-H3_VIEW_TOP) * (218.0f/(H3_VIEW_BOTTOM-H3_VIEW_TOP)),
        /* Match dc3d depth normalization. The KOS background sits at
         * 0.0001; never put sky behind it or world below the HUD. Scale
         * only emitted depth, not the reciprocal used to undo GS S/T. */
        fogged ? 64.0f * q : 0.0002f + sky_layer * 0.00004f,
        textured ? v->s / q : 0, textured ? v->t / q : 0,
        dc_hoof_double(v->a) << 24 | rgb, off
    };
}
#endif
