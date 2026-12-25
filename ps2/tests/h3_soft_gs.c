/* A small software GS for the host. It reads the GIF packets that the
 * Hoof field renderer sends to the real GS and rasterizes them with the
 * GS rules the renderer uses: 12.4 window coordinates with the 2048
 * offset, 16-bit Z with GEQUAL/GREATER/ALWAYS tests and ZMSK, Gouraud
 * RGBA, STQ textures (perspective correct, divided per pixel like the GS),
 * bilinear or nearest sampling with REPEAT/CLAMP, MODULATE, per-vertex fog
 * against FOGCOL, alpha test, the (A-B)*C>>7+D blender, scissor and the
 * 4x4 dither of a CT16 frame. Textures are looked up by their TBP0. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "h3_soft_gs.h"

enum { MAXTEX = 256 };
static struct { unsigned tbp, w, h; uint32_t *pix; } tex[MAXTEX];
static unsigned ntex;
uint32_t h3soft_frame[H3_H*H3_W];
static uint16_t zbuf[H3_H*H3_W];
static struct {
    uint64_t prim, tex0, tex1, mip[2], clamp, fogcol, alpha, test, zbuf, dthe, scissor;
    uint8_t r, g, b, a; float q, s, t;
    H3Vert v[3]; unsigned nv;
} gs;
unsigned long h3soft_pixels, h3soft_tris, h3soft_pick;
int h3soft_pick_x = -1, h3soft_pick_y = -1;
static unsigned long fog_tris;

void h3soft_reset(void)
{
    memset(h3soft_frame, 0, sizeof h3soft_frame);
    memset(zbuf, 0, sizeof zbuf);
    gs.scissor = (uint64_t)(H3_W-1) << 16 | (uint64_t)(H3_H-1) << 48;
    h3soft_pixels = h3soft_tris = fog_tris = 0;
}

void h3soft_upload(unsigned tbp, unsigned w, unsigned h, const uint32_t *rgba)
{
    unsigned i;
    for (i = 0; i < ntex && tex[i].tbp != tbp; ++i) {}
    if (i == ntex) { if (ntex == MAXTEX) return; ++ntex; tex[i].pix = 0; }
    tex[i].tbp = tbp; tex[i].w = w; tex[i].h = h;
    tex[i].pix = realloc(tex[i].pix, w*h*4);
    memcpy(tex[i].pix, rgba, w*h*4);
}

static const uint32_t *find_tex(unsigned tbp, unsigned *w, unsigned *h)
{
    for (unsigned i = 0; i < ntex; ++i)
        if (tex[i].tbp == tbp) { *w = tex[i].w; *h = tex[i].h; return tex[i].pix; }
    return 0;
}

static int wrap(int c, unsigned n, unsigned mode)
{
    if (mode == 1) return c < 0 ? 0 : c >= (int)n ? (int)n-1 : c;
    return c & (int)(n-1);
}

static void sample(const uint32_t *t, unsigned tw, unsigned th, float u, float v,
                   int bilinear, int cs, int ct, int out[4])
{
    if (!bilinear) {
        uint32_t p = t[wrap((int)floorf(v), th, ct)*tw + wrap((int)floorf(u), tw, cs)];
        for (int k = 0; k < 4; ++k) out[k] = (p >> (8*k)) & 255;
        return;
    }
    u -= 0.5f; v -= 0.5f;
    int x0 = (int)floorf(u), y0 = (int)floorf(v);
    int fu = (int)((u - x0) * 16), fv = (int)((v - y0) * 16);
    uint32_t p[4] = {
        t[wrap(y0,th,ct)*tw+wrap(x0,tw,cs)], t[wrap(y0,th,ct)*tw+wrap(x0+1,tw,cs)],
        t[wrap(y0+1,th,ct)*tw+wrap(x0,tw,cs)], t[wrap(y0+1,th,ct)*tw+wrap(x0+1,tw,cs)] };
    for (int k = 0; k < 4; ++k) {
        int a = (p[0]>>(8*k))&255, b = (p[1]>>(8*k))&255, c = (p[2]>>(8*k))&255, d = (p[3]>>(8*k))&255;
        int top = a*(16-fu)+b*fu, bot = c*(16-fu)+d*fu;
        out[k] = (top*(16-fv)+bot*fv) >> 8;
    }
}

static const int dither[4][4] = {{-4,0,-3,1},{2,-2,3,-1},{-3,1,-4,0},{3,-1,2,-2}};

static int clamp8(int c) { return c < 0 ? 0 : c > 255 ? 255 : c; }

static void pixel(int x, int y, int c[4], uint32_t z)
{
    uint64_t test = gs.test;
    int zte = (test >> 16) & 1, ztst = (test >> 17) & 3;
    unsigned idx = (unsigned)y*H3_W + (unsigned)x;
    if (z > 0xffff) z = 0xffff;
    if (test & 1) {
        int atst = (test >> 1) & 7, aref = (test >> 4) & 255, pass;
        switch (atst) {
        case 0: pass = 0; break; case 1: pass = 1; break;
        case 2: pass = c[3] < aref; break; case 3: pass = c[3] <= aref; break;
        case 4: pass = c[3] == aref; break; case 5: pass = c[3] >= aref; break;
        case 6: pass = c[3] > aref; break; default: pass = c[3] != aref; break;
        }
        if (!pass) return;
    }
    if (zte) {
        uint16_t old = zbuf[idx];
        if (ztst == 0) return;
        if (ztst == 2 && z < old) return;
        if (ztst == 3 && z <= old) return;
    }
    uint32_t d = h3soft_frame[idx];
    int dst[3] = { (int)(d & 255), (int)((d >> 8) & 255), (int)((d >> 16) & 255) };
    int out[3];
    if (gs.prim & H3_ABE) {
        uint64_t al = gs.alpha;
        int A = al & 3, B = (al >> 2) & 3, C = (al >> 4) & 3, D = (al >> 6) & 3;
        int fix = (int)((al >> 32) & 255);
        int as = C == 0 ? c[3] : C == 1 ? 0x80 : fix;
        for (int k = 0; k < 3; ++k) {
            int va = A == 0 ? c[k] : A == 1 ? dst[k] : 0;
            int vb = B == 0 ? c[k] : B == 1 ? dst[k] : 0;
            int vd = D == 0 ? c[k] : D == 1 ? dst[k] : 0;
            out[k] = (((va - vb) * as) >> 7) + vd;
        }
    } else for (int k = 0; k < 3; ++k) out[k] = c[k];
    int dz = (gs.dthe & 1) ? dither[y & 3][x & 3] : 0;
    uint32_t px = 0;
    for (int k = 0; k < 3; ++k) {
        int v = clamp8(out[k] + dz) & 0xf8;   /* CT16 keeps five bits */
        v |= v >> 5;
        px |= (uint32_t)v << (8*k);
    }
    h3soft_frame[idx] = px;
    if (x == h3soft_pick_x && y == h3soft_pick_y) h3soft_pick = fog_tris;
    if (zte && !((gs.zbuf >> 32) & 1)) zbuf[idx] = (uint16_t)z;
    ++h3soft_pixels;
}

static float edge(const H3Vert *a, const H3Vert *b, float x, float y)
{
    return (b->x - a->x) * (y - a->y) - (b->y - a->y) * (x - a->x);
}

static void triangle(const H3Vert *v0, const H3Vert *v1, const H3Vert *v2)
{
    float area = edge(v0, v1, v2->x, v2->y);
    ++h3soft_tris;
    if (gs.prim & H3_FGE) ++fog_tris;
    if (fabsf(area) < 1e-6f) return;
    int sx0 = (int)(gs.scissor & 0x7ff), sx1 = (int)((gs.scissor >> 16) & 0x7ff);
    int sy0 = (int)((gs.scissor >> 32) & 0x7ff), sy1 = (int)((gs.scissor >> 48) & 0x7ff);
    float minx = fminf(v0->x, fminf(v1->x, v2->x)), maxx = fmaxf(v0->x, fmaxf(v1->x, v2->x));
    float miny = fminf(v0->y, fminf(v1->y, v2->y)), maxy = fmaxf(v0->y, fmaxf(v1->y, v2->y));
    int x0 = (int)ceilf(minx - 0.5f), x1 = (int)ceilf(maxx - 0.5f) - 1;
    int y0 = (int)ceilf(miny - 0.5f), y1 = (int)ceilf(maxy - 0.5f) - 1;
    if (x0 < sx0) x0 = sx0;
    if (x1 > sx1) x1 = sx1;
    if (y0 < sy0) y0 = sy0;
    if (y1 > sy1) y1 = sy1;
    int tme = (gs.prim & H3_TME) != 0, iip = (gs.prim & H3_IIP) != 0, fge = (gs.prim & H3_FGE) != 0;
    unsigned tw = 1, th = 1;
    const uint32_t *t = 0;
    if (tme) {
        t = find_tex((unsigned)(gs.tex0 & 0x3fff), &tw, &th);
        if (!t) tme = 0;
    }
    int tcc = (gs.tex0 >> 34) & 1, bil = (gs.tex1 >> 5) & 1;
    int cs = gs.clamp & 3, ct = (gs.clamp >> 2) & 3;
    int fogc[3] = { (int)(gs.fogcol & 255), (int)((gs.fogcol >> 8) & 255), (int)((gs.fogcol >> 16) & 255) };
    for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
        float px = x + 0.5f, py = y + 0.5f;
        float w0 = edge(v1, v2, px, py) / area, w1 = edge(v2, v0, px, py) / area, w2 = edge(v0, v1, px, py) / area;
        if (w0 < 0 || w1 < 0 || w2 < 0) continue;
        const H3Vert *f = iip ? 0 : v2;
        int c[4];
        c[0] = f ? f->r : (int)(w0*v0->r + w1*v1->r + w2*v2->r);
        c[1] = f ? f->g : (int)(w0*v0->g + w1*v1->g + w2*v2->g);
        c[2] = f ? f->b : (int)(w0*v0->b + w1*v1->b + w2*v2->b);
        c[3] = f ? f->a : (int)(w0*v0->a + w1*v1->a + w2*v2->a);
        uint32_t z = (uint32_t)(w0*v0->z + w1*v1->z + w2*v2->z);
        if (tme) {
            float q = w0*v0->q + w1*v1->q + w2*v2->q;
            float s = (w0*v0->s + w1*v1->s + w2*v2->s) / q;
            float tt = (w0*v0->t + w1*v1->t + w2*v2->t) / q;
            int tc[4];
            int mxl = (int)(gs.tex1 >> 2) & 7;
            float lod = 0;
            if (mxl && q > 0) {
                int k = (int)(gs.tex1 >> 32) & 0xfff;
                lod = log2f(1 / q) + (k >= 2048 ? k - 4096 : k) / 16.0f;
                if (lod > mxl) lod = (float)mxl;
            }
            if (lod <= 0) sample(t, tw, th, s * tw, tt * th, bil, cs, ct, tc);
            else {
                /* Trilinear between two levels (TEX1 MMIN 5). */
                int l0 = (int)lod, hi[4], f16 = (int)((lod - l0) * 16);
                for (int part = 0; part < 2; ++part) {
                    int lv = l0 + part > mxl ? mxl : l0 + part;
                    unsigned lw = tw, lh = th;
                    const uint32_t *lt = t;
                    if (lv) lt = find_tex((unsigned)(gs.mip[(lv-1) / 3] >> (20 * ((lv-1) % 3))) & 0x3fff, &lw, &lh);
                    if (!lt || lw != tw >> lv) { fprintf(stderr, "mip level %d missing\n", lv); exit(1); }
                    sample(lt, lw, lh, s * lw, tt * lh, 1, cs, ct, part ? hi : tc);
                }
                for (int i = 0; i < 4; ++i) tc[i] = (tc[i] * (16 - f16) + hi[i] * f16) >> 4;
            }
            for (int k = 0; k < 3; ++k) c[k] = clamp8((c[k] * tc[k]) >> 7);
            if (tcc) c[3] = clamp8((c[3] * tc[3]) >> 7);
        }
        if (fge) {
            int fo = (int)(w0*v0->fog + w1*v1->fog + w2*v2->fog);
            for (int k = 0; k < 3; ++k) c[k] = (fo * c[k] + (255 - fo) * fogc[k]) >> 8;
        }
        pixel(x, y, c, z);
    }
}

static void sprite(const H3Vert *a, const H3Vert *b)
{
    H3Vert c = *a, d = *b;
    c.x = b->x; c.s = b->s; d.x = a->x; d.s = a->s;
    c.r = d.r = b->r; c.g = d.g = b->g; c.b = d.b = b->b; c.a = d.a = b->a;
    uint64_t prim = gs.prim; gs.prim |= H3_IIP;
    H3Vert a2 = *a; a2.r = b->r; a2.g = b->g; a2.b = b->b; a2.a = b->a;
    triangle(&a2, &c, b); triangle(&a2, b, &d);
    gs.prim = prim;
}

static void write_reg(unsigned reg, uint64_t v)
{
    switch (reg) {
    case H3_PRIM: gs.prim = v; gs.nv = 0; break;
    case H3_RGBAQ: gs.r = v & 255; gs.g = (v >> 8) & 255; gs.b = (v >> 16) & 255; gs.a = (v >> 24) & 255;
        { uint32_t u = (uint32_t)(v >> 32); memcpy(&gs.q, &u, 4); } break;
    case H3_ST: { uint32_t u = (uint32_t)v; memcpy(&gs.s, &u, 4); u = (uint32_t)(v >> 32); memcpy(&gs.t, &u, 4); } break;
    case H3_XYZF2: {
        H3Vert *n = &gs.v[gs.nv];
        n->x = (float)(v & 0xffff) / 16.0f - H3_OFFSET;
        n->y = (float)((v >> 16) & 0xffff) / 16.0f - H3_OFFSET;
        n->z = (uint32_t)((v >> 32) & 0xffffff); n->fog = (uint8_t)(v >> 56);
        n->r = gs.r; n->g = gs.g; n->b = gs.b; n->a = gs.a;
        n->s = gs.s; n->t = gs.t; n->q = gs.q;
        unsigned type = gs.prim & 7;
        if (type == H3_TRI && ++gs.nv == 3) { triangle(&gs.v[0], &gs.v[1], &gs.v[2]); gs.nv = 0; }
        else if (type == H3_SPRITE && ++gs.nv == 2) { sprite(&gs.v[0], &gs.v[1]); gs.nv = 0; }
        else if (type != H3_TRI && type != H3_SPRITE) gs.nv = 0;
        break; }
    case H3_TEX0: gs.tex0 = v; break;
    case H3_TEX1: gs.tex1 = v; break;
    case H3_MIPTBP1: gs.mip[0] = v; break;
    case H3_MIPTBP2: gs.mip[1] = v; break;
    case H3_CLAMP: gs.clamp = v; break;
    case H3_FOGCOL: gs.fogcol = v; break;
    case H3_ALPHA: gs.alpha = v; break;
    case H3_TEST: gs.test = v; break;
    case H3_ZBUF: gs.zbuf = v; break;
    case H3_DTHE: gs.dthe = v; break;
    case H3_SCISSOR: gs.scissor = v; break;
    default: break;
    }
}

int h3soft_run(const H3Qword *q, unsigned n)
{
    unsigned i = 0;
    while (i < n) {
        uint64_t tag = q[i].lo, regs = q[i].hi;
        unsigned nloop = tag & 0x7fff, eop = (tag >> 15) & 1, pre = (tag >> 46) & 1;
        unsigned flg = (tag >> 58) & 3, nreg = (unsigned)(tag >> 60);
        if (!nreg) nreg = 16;
        ++i;
        /* GIF PRE does not load PRIM in REGLIST mode. The host used to
         * apply it anyway, masking the stale HUD primitive on real GS. */
        if (pre && flg == 0) write_reg(H3_PRIM, (tag >> 47) & 0x7ff);
        if (flg == 0) {
            for (unsigned l = 0; l < nloop; ++l) for (unsigned r = 0; r < nreg; ++r, ++i) {
                if (i >= n) return 0;
                unsigned reg = (regs >> (4*r)) & 15;
                if (reg != 0x0e) return 0; /* only A+D is used in PACKED mode */
                write_reg((unsigned)(q[i].hi & 0xff), q[i].lo);
            }
        } else if (flg == 1) {
            unsigned words = nloop * nreg, w = 0;
            for (unsigned l = 0; l < nloop; ++l) for (unsigned r = 0; r < nreg; ++r, ++w) {
                unsigned at = i + w/2;
                if (at >= n) return 0;
                uint64_t v = (w & 1) ? q[at].hi : q[at].lo;
                unsigned reg = (regs >> (4*r)) & 15;
                if (reg != H3_NOP) write_reg(reg, v);
            }
            i += (words + 1) / 2;
        } else return 0;
        if (eop) return i == n;
    }
    return 1;
}
