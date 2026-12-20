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
/* Round c*f/255 to the nearest byte. The unused byte between red and
 * blue keeps those two products independent on the SH-4. */
static inline uint32_t dc_hoof_modulate(uint32_t rgb, unsigned f)
{
    unsigned rb = ((rgb & 0xff00ff) * f + 0x800080);
    unsigned g = (rgb & 0xff00) * f + 0x8000;
    return (((rb + ((rb>>8) & 0xff00ff)) >> 8) & 0xff00ff) |
           (((g + (g>>8)) >> 8) & 0xff00);
}
/* Common scale for directly submitted strips and clipped triangles.
 * Scale depth only. S and T still use the original reciprocal. */
static inline float dc_hoof_z(float q) { return 64.0f*q; }
static inline DcHoofPV dc_hoof_vertex(const H3Vert *v, int textured, int fogged,
                                      uint32_t fog_rgb, unsigned sky_layer)
{
    float q = v->q;
    unsigned fog = fogged ? v->fog : 255, inv = 255-fog;
    unsigned r=v->r, g=v->g, b=v->b;
    if (textured) { r=dc_hoof_double(r); g=dc_hoof_double(g); b=dc_hoof_double(b); }
    uint32_t rgb=(r<<16)|(g<<8)|b, off=0;
    if (inv) {
        rgb=dc_hoof_modulate(rgb,fog);
        off=dc_hoof_modulate(fog_rgb,inv);
    }
    return (DcHoofPV){
        2*HOOF_DC_X + v->x * (480.0f/H3_W),
        2*(HOOF_DC_Y+15) + (v->y-H3_VIEW_TOP) * (218.0f/(H3_VIEW_BOTTOM-H3_VIEW_TOP)),
        /* Keep the sky clear of the backdrop and behind the far plane. */
        fogged ? dc_hoof_z(q) : 0.0002f + sky_layer * 0.00004f,
        textured ? v->s / q : 0, textured ? v->t / q : 0,
        dc_hoof_double(v->a) << 24 | rgb, off
    };
}
#endif
