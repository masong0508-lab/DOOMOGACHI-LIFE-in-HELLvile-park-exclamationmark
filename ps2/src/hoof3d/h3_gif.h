/* Hoof GS field: the thin interface between the renderer and the GS.
 * The renderer writes real GIF packets (A+D state, REGLIST triangles with
 * ST, RGBAQ and XYZF2). The PS2 sends them by DMA; the host software GS
 * (ps2/tests/h3_soft_gs.c) reads the same bytes and rasterizes them. */
#ifndef H3_GIF_H
#define H3_GIF_H
#include <stdint.h>
#include <string.h>

enum {
    H3_PRIM=0x00, H3_RGBAQ=0x01, H3_ST=0x02, H3_XYZF2=0x04, H3_TEX0=0x06,
    H3_CLAMP=0x08, H3_TEX1=0x14, H3_FOGCOL=0x3d, H3_TEXFLUSH=0x3f,
    H3_SCISSOR=0x40, H3_ALPHA=0x42, H3_DTHE=0x45, H3_TEST=0x47, H3_ZBUF=0x4e,
    H3_NOP=0x0f
};
/* PRIM bits. */
enum { H3_TRI=3, H3_SPRITE=6, H3_IIP=1<<3, H3_TME=1<<4, H3_FGE=1<<5, H3_ABE=1<<6 };
/* Screen layout (640x480 frame in both video modes). */
enum { H3_W=640, H3_H=480, H3_VIEW_TOP=46, H3_VIEW_BOTTOM=392 };
#define H3_OFFSET 2048

/* A projected vertex. s,t are already divided by w (q=1/w). */
typedef struct { float x, y, s, t, q; uint32_t z; uint8_t r, g, b, a, fog; } H3Vert;

#ifdef HOOF_PVR_FIELD
/* A second frontend consumes the scene's projected primitives and material
 * state directly. No GIF packets are created or replayed on Dreamcast. */
typedef struct { unsigned used, overflow; } H3Packet;
void h3_ad(H3Packet *, unsigned reg, uint64_t value);
void h3_begin(H3Packet *, unsigned prim);
void h3_vert(H3Packet *, const H3Vert *);
#else
typedef struct { uint64_t lo, hi; } H3Qword;
typedef struct {
    H3Qword *q;
    unsigned used, cap, overflow;
    H3Qword *tag;            /* open REGLIST tag, or 0 */
    unsigned tag_loops, tag_prim;
} H3Packet;

static inline uint64_t h3_gif_tag(unsigned nloop, unsigned eop, unsigned pre,
                                  unsigned prim, unsigned flg, unsigned nreg)
{
    return (uint64_t)nloop | ((uint64_t)eop << 15) | ((uint64_t)pre << 46) |
           ((uint64_t)prim << 47) | ((uint64_t)flg << 58) | ((uint64_t)nreg << 60);
}
static inline void h3_packet_reset(H3Packet *p, H3Qword *buf, unsigned cap)
{
    p->q = buf; p->cap = cap; p->used = 0; p->overflow = 0; p->tag = 0;
}
static inline void h3_close(H3Packet *p)
{
    if (p->tag) {
        if (p->tag_loops) p->tag->lo |= p->tag_loops;
        else --p->used; /* empty open tag is the final qword */
        p->tag = 0;
    }
}
static inline void h3_ad(H3Packet *p, unsigned reg, uint64_t value)
{
    h3_close(p);
    if (p->used + 2 > p->cap) { p->overflow = 1; return; }
    p->q[p->used].lo = h3_gif_tag(1, 0, 0, 0, 0, 1);
    p->q[p->used].hi = 0x0e;
    p->q[p->used+1].lo = value;
    p->q[p->used+1].hi = reg;
    p->used += 2;
}
/* Begin a run of independent primitives with one PRIM value. */
static inline void h3_begin(H3Packet *p, unsigned prim)
{
    h3_close(p);
    if (p->used + 3 > p->cap) { p->overflow = 1; return; }
    /* GIF PRE supplies PRIM in PACKED mode, not in REGLIST. Program
     * primitive state explicitly before its compact vertex registers. */
    h3_ad(p, H3_PRIM, prim);
    p->tag = &p->q[p->used++];
    p->tag->lo = h3_gif_tag(0, 0, 0, 0, 1, 4);
    p->tag_prim = prim;
    p->tag->hi = (uint64_t)H3_ST | ((uint64_t)H3_RGBAQ << 4) |
                 ((uint64_t)H3_XYZF2 << 8) | ((uint64_t)H3_NOP << 12);
    p->tag_loops = 0;
}
static inline uint64_t h3_f2u(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static inline void h3_vert(H3Packet *p, const H3Vert *v)
{
    if (!p->tag) return;
    /* 31998 is divisible by both two and three: re-issuing PRIM on a
     * split must never interrupt a sprite or triangle. */
    if (p->tag_loops >= 31998) { h3_begin(p, p->tag_prim); if (!p->tag) return; }
    if (p->used + 2 > p->cap) { p->overflow = 1; return; }
    H3Qword *q = &p->q[p->used];
    int x = (int)((v->x + H3_OFFSET) * 16.0f), y = (int)((v->y + H3_OFFSET) * 16.0f);
    q[0].lo = h3_f2u(v->s) | (h3_f2u(v->t) << 32);
    q[0].hi = (uint64_t)v->r | ((uint64_t)v->g << 8) | ((uint64_t)v->b << 16) |
              ((uint64_t)v->a << 24) | (h3_f2u(v->q) << 32);
    q[1].lo = (uint64_t)(x & 0xffff) | ((uint64_t)(y & 0xffff) << 16) |
              ((uint64_t)(v->z & 0xffffff) << 32) | ((uint64_t)v->fog << 56);
    q[1].hi = 0;
    p->used += 2;
    p->tag_loops++;
}
/* End of the frame's 3D work: mark the last tag EOP. */
static inline void h3_finish(H3Packet *p)
{
    h3_ad(p, H3_TEXFLUSH, 0);
    h3_close(p);
    if (p->used >= 2 && !p->overflow) p->q[p->used-2].lo |= (uint64_t)1 << 15;
}

#endif /* HOOF_PVR_FIELD */

/* Register values. */
static inline uint64_t h3_tex0(unsigned tbp, unsigned tbw, unsigned tw, unsigned th, unsigned tcc)
{
    return (uint64_t)tbp | ((uint64_t)tbw << 14) | ((uint64_t)0 << 20) |
           ((uint64_t)tw << 26) | ((uint64_t)th << 30) | ((uint64_t)tcc << 34);
}
static inline uint64_t h3_alpha(unsigned a, unsigned b, unsigned c, unsigned d, unsigned fix)
{
    return a | (b << 2) | (c << 4) | (d << 6) | ((uint64_t)fix << 32);
}
static inline uint64_t h3_test(unsigned ate, unsigned atst, unsigned aref, unsigned ztst)
{
    return ate | (atst << 1) | (aref << 4) | (1u << 16) | ((uint64_t)ztst << 17);
}
#endif
