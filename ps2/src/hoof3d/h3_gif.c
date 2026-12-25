/* The GS backend of the shared 3D field (sequel/slice/field3d/f3.h): the
 * neutral stream of states and projected vertices becomes GIF packets
 * (A+D register writes and REGLIST triangles, h3_gif.h). Textures sit in
 * GS memory from the block address given to h3_field_init, one whole
 * 8 KiB page or more each. */
#include <math.h>
#include "h3_field.h"

static H3Packet *out;
static uint64_t zbuf_value;
static unsigned tex_tbp[F3T_COUNT], next_tbp;
static uint16_t tex_w[F3T_COUNT], tex_h[F3T_COUNT];
/* Mip levels (Dec 24): the ground, walls and leaves keep their half sizes
 * down to 8x8, so far tiles blend instead of shimmering. The GS picks a
 * level from log2(1/Q) + K; Q is 1/distance, so K is the texture's texels
 * a unit against the lens (FOCAL 312), and half a level sharper than the
 * exact match because the ground is seen at a slant. */
static uint64_t tex_mip[F3T_COUNT][2], tex_lod[F3T_COUNT];
static uint32_t mip_buf[64 * 64];
static unsigned take(unsigned w, unsigned h)
{
    unsigned at = next_tbp;
    next_tbp += (w*h*4 + 255) / 256;
    return at;
}
/* Half a level: colour weighted by alpha, so clear texels do not darken
 * the leaves' edges. Works in place (it reads ahead of what it writes). */
static void halve(const uint32_t *src, uint32_t *dst, unsigned w)
{
    for (unsigned y = 0; y < w / 2; ++y) for (unsigned x = 0; x < w / 2; ++x) {
        unsigned sum[3] = {0, 0, 0}, all = 0;
        for (unsigned k = 0; k < 4; ++k) {
            uint32_t c = src[(2*y + (k >> 1)) * w + 2*x + (k & 1)];
            unsigned a = (c >> 24) + 1;
            for (int i = 0; i < 3; ++i) sum[i] += (c >> (8*i) & 255) * a;
            all += a;
        }
        dst[y * (w/2) + x] = sum[0] / all | sum[1] / all << 8 | sum[2] / all << 16 | (all - 4) / 4 << 24;
    }
}
/* Texture units a repeat, as the field's materials use them; 0 = no levels. */
static float mip_scale(int tex)
{
    switch (tex) {
    case F3T_GRASS: return 56;
    case F3T_PAVE: case F3T_GRAVEL: case F3T_SAND: case F3T_SOIL: return 64;
    case F3T_WATER: return 128;   /* a level sharper: the crests are thin */
    case F3T_PLASTER: case F3T_WOOD: return 32;
    case F3T_ROOF: case F3T_STONE: return 27;
    case F3T_LEAF: return 48;
    case F3T_BARK: case F3T_GLASS: return 24;
    default: return 0;
    }
}

void f3b_upload(int tex, unsigned w, unsigned h, const uint32_t *rgba)
{
    if (tex < 0 || tex >= F3T_COUNT) return;
    if (!tex_w[tex]) {
        tex_w[tex] = (uint16_t)w; tex_h[tex] = (uint16_t)h; tex_tbp[tex] = next_tbp;
        take(w, h);
        tex_lod[tex] = (1u << 5) | (1u << 6);          /* bilinear */
        float scale = mip_scale(tex);
        if (scale > 0 && w == h) {
            unsigned levels = 0;
            for (unsigned l = w / 2; l >= 8 && levels < 6; l /= 2) {
                uint64_t at = take(l, l) | (uint64_t)(l >= 64 ? l / 64 : 1) << 14;
                tex_mip[tex][levels / 3] |= at << (20 * (levels % 3));
                ++levels;
            }
            int k = (int)lrintf((log2f((float)w / scale / 312.0f) + 0.5f) * 16.0f);
            /* Trilinear down, bilinear up. */
            tex_lod[tex] = (uint64_t)levels << 2 | 1u << 5 | 5u << 6 | (uint64_t)((unsigned)k & 0xfffu) << 32;
        }
        next_tbp = (next_tbp + 31) & ~31u;
    }
    h3_upload(tex_tbp[tex], w, h, rgba);
    if (tex_mip[tex][0]) {
        const uint32_t *src = rgba;
        unsigned n = 0;
        for (unsigned l = w; l >= 16 && n < 6; l /= 2, ++n) {
            halve(src, mip_buf, l);
            src = mip_buf;
            h3_upload((unsigned)(tex_mip[tex][n / 3] >> (20 * (n % 3))) & 0x3fffu, l / 2, l / 2, mip_buf);
        }
    }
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
        h3_ad(out, H3_TEX1, (s->flags & F3F_NEAREST) ? 0 : tex_lod[s->tex]);
        if (tex_mip[s->tex][0]) {
            h3_ad(out, H3_MIPTBP1, tex_mip[s->tex][0]);
            h3_ad(out, H3_MIPTBP2, tex_mip[s->tex][1]);
        }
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
