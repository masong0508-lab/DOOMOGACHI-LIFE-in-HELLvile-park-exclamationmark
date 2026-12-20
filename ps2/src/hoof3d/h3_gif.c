/* The GS backend of the shared 3D field (sequel/slice/field3d/f3.h): the
 * neutral stream of states and projected vertices becomes GIF packets
 * (A+D register writes and REGLIST triangles, h3_gif.h). Textures sit in
 * GS memory from the block address given to h3_field_init, one whole
 * 8 KiB page or more each. */
#include "h3_field.h"

static H3Packet *out;
static uint64_t zbuf_value;
static unsigned tex_tbp[F3T_COUNT], next_tbp;
static uint16_t tex_w[F3T_COUNT], tex_h[F3T_COUNT];

void f3b_upload(int tex, unsigned w, unsigned h, const uint32_t *rgba)
{
    if (tex < 0 || tex >= F3T_COUNT) return;
    if (!tex_w[tex]) {
        tex_w[tex] = (uint16_t)w; tex_h[tex] = (uint16_t)h; tex_tbp[tex] = next_tbp;
        unsigned blocks = (w*h*4 + 255) / 256;
        next_tbp += (blocks + 31) & ~31u;
    }
    h3_upload(tex_tbp[tex], w, h, rgba);
}

void f3b_frame_begin(int top, int bottom)
{
    h3_ad(out, H3_SCISSOR, (uint64_t)(H3_W-1) << 16 | (uint64_t)top << 32 | (uint64_t)(bottom-1) << 48);
}

void f3b_state(const F3State *s)
{
    unsigned prim = s->prim == F3_SPRITES ? H3_SPRITE : H3_TRI;
    if (s->flags & F3F_GOURAUD) prim |= H3_IIP;
    if (s->flags & F3F_FOG) prim |= H3_FGE;
    if (s->tex != F3T_NONE) {
        unsigned tw = 0, th = 0, w = tex_w[s->tex], h = tex_h[s->tex];
        while ((1u << tw) < w) ++tw;
        while ((1u << th) < h) ++th;
        h3_ad(out, H3_TEX0, h3_tex0(tex_tbp[s->tex], w >= 64 ? w / 64 : 1, tw, th, 1));
        h3_ad(out, H3_TEX1, (s->flags & F3F_NEAREST) ? 0 : (1u << 5) | (1u << 6));
        h3_ad(out, H3_CLAMP, (s->flags & F3F_CLAMP) ? 5 : 0);
        prim |= H3_TME;
    }
    uint64_t zb = zbuf_value;
    unsigned ate = 0, aref = 0, ztst = 2;
    switch (s->mode) {
    case F3M_CUTOUT: ate = 1; aref = 0x40; break;
    case F3M_DECAL: case F3M_WATER: case F3M_SKY_BLEND:
        prim |= H3_ABE; zb |= (uint64_t)1 << 32;
        h3_ad(out, H3_ALPHA, h3_alpha(0, 1, 0, 1, 0)); break;
    case F3M_ADD: case F3M_SKY_ADD:
        prim |= H3_ABE; zb |= (uint64_t)1 << 32;
        h3_ad(out, H3_ALPHA, h3_alpha(0, 2, 0, 1, 0)); break;
    }
    if (s->mode >= F3M_SKY) ztst = 1;   /* z always: the sky clears depth */
    h3_ad(out, H3_ZBUF, zb);
    h3_ad(out, H3_TEST, h3_test(ate, ate ? 6 : (ztst == 1 ? 1 : 6), aref, ztst));
    h3_begin(out, prim);
}

static inline void send(const F3Vert *v)
{
    H3Vert h = {v->x, v->y, v->s, v->t, v->q, v->z, v->r, v->g, v->b, v->a, v->fog};
    h3_vert(out, &h);
}
void f3b_vert(const F3Vert *v) { send(v); }
void f3b_tri(const F3Vert v[3]) { send(&v[0]); send(&v[1]); send(&v[2]); }

void f3b_fog(const uint8_t rgb[3])
{
    h3_ad(out, H3_FOGCOL, rgb[0] | (uint64_t)rgb[1] << 8 | (uint64_t)rgb[2] << 16);
    h3_ad(out, H3_DTHE, 1);
}

void f3b_frame_end(void)
{
    h3_ad(out, H3_SCISSOR, (uint64_t)(H3_W-1) << 16 | (uint64_t)(H3_H-1) << 48);
    h3_ad(out, H3_DTHE, 0);
}

unsigned h3_field_init(unsigned tbp_base, uint64_t zbuf_reg)
{
    zbuf_value = zbuf_reg;
    next_tbp = tbp_base;
    f3_field_init();
    return next_tbp;
}

unsigned h3_field_static_triangles(void) { return f3_field_static_triangles(); }

void h3_field_frame(H3Packet *p, const H3View *view, H3Stats *stats)
{
    static H3Stats scratch;
    if (!stats) stats = &scratch;
    out = p;
    f3_field_frame(view, stats);
    stats->qwords = p->used;
}
