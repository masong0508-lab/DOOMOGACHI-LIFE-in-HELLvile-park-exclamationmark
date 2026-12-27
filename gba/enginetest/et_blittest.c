/* et_blittest.c - checks the IWRAM vid_blit (src/video_loops.s: scale 1 without flip in ARM, the rest in
 * video.iwram.c vid_blit_c) against a verbatim copy of the old all-C vid_blit, at engine-test boot (owner: gba).
 * Random images (odd and even widths and source alignments), positions that clip on every side, scales 1..3,
 * flip, silhouette, over a random background so the edge pairs' read-modify-write is checked too; the two
 * results (VRAM pages 0 and 1) must be equal after every call. Logs "ET blittest ok (N cases)" or
 * "ET blittest FAIL ...". */
#include "video_int.h"
#include "doomo/platform.h"
#include "enginetest.h"
#include "iwram_ovl.h"
#include "r3d_int.h"
#include "doomo/plat_ext.h"

void plat_checker_m4(int x, int y, int w, int h, uint8_t color) __attribute__((long_call));

#define LINE 120
typedef volatile uint16_t vu16_t;
#define PAGE_A ((uint16_t *)0x06000000)
#define PAGE_B ((uint16_t *)0x0600A000)

static inline void put_lo(uint16_t *p, uint32_t c)
{
    vu16_t *q = (vu16_t *)p;
    *q = (uint16_t)((*q & 0xFF00) | c);
}

static inline void put_hi(uint16_t *p, uint32_t c)
{
    vu16_t *q = (vu16_t *)p;
    *q = (uint16_t)((*q & 0x00FF) | (c << 8));
}

/* ---- the old vid_blit, verbatim (only the name differs) ---- */
static void ref_blit(int x, int y, const DoomoImage *img, int scale, int flags, uint32_t color)
{
    const int w = img->w * scale, h = img->h * scale;
    const int flip = flags & IMG_FLIPX, sil = flags & IMG_SILHOUETTE;
    const uint32_t inv = 65536u / (uint32_t)scale + 1u;    /* v / scale */
    int x0 = x, x1 = x + w, y0 = y, y1 = y + h, yy, xa, xb;
    uint16_t lut[SCREEN_W + 2];
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (y1 > SCREEN_H) y1 = SCREEN_H;
    if (x0 >= x1 || y0 >= y1) return;
    xa = x0 & ~1;
    xb = (x1 + 1) & ~1;
    if (scale == 1 && !flip) {
        /* the common case (cached chibis, building sprites, shape images):
         * source pairs straight from the row, no column table; only the
         * first / last VRAM pair may reach one pixel outside the image */
        int n = (xb - xa) >> 1, lead = xa < x0, trail = xb > x1;
        for (yy = y0; yy < y1; yy++) {
            const uint8_t *src = img->pix + (yy - y) * img->w + (xa - x);
            uint16_t *p = gba_back + yy * LINE + (xa >> 1);
            int k = 0;
            if (lead) {                         /* only its right pixel is in */
                uint32_t b = src[1];
                if (b) put_hi(p, sil ? color : b);
                p++; src += 2; k = 1;
            }
            if (!sil && !((uintptr_t)src & 1)) {
                /* aligned source: one halfword read per pair (the chibi
                 * cache is in EWRAM, a 16-bit bus) */
                const uint16_t *s2 = (const uint16_t *)src;
                for (; k < n - trail; k++, p++, s2++) {
                    uint32_t v = *s2;
                    if (!v) continue;
                    if ((v & 0xFF) && (v & 0xFF00)) *p = (uint16_t)v;
                    else if (v & 0xFF) put_lo(p, v);
                    else put_hi(p, v >> 8);
                }
                src = (const uint8_t *)s2;
            } else if (!sil) {
                /* odd source: aligned halfwords, each pair is the high
                 * byte of one and the low byte of the next (the bytes
                 * read beside the row are never used) */
                const uint16_t *s2 = (const uint16_t *)(src - 1);
                uint32_t prev = *s2++;
                for (; k < n - trail; k++, p++) {
                    uint32_t next = *s2++;
                    uint32_t v = (prev >> 8) | ((next & 0xFF) << 8);
                    prev = next;
                    if (!v) continue;
                    if ((v & 0xFF) && (v & 0xFF00)) *p = (uint16_t)v;
                    else if (v & 0xFF) put_lo(p, v);
                    else put_hi(p, v >> 8);
                }
                src = (const uint8_t *)s2 - 1;
            }
            for (; k < n - trail; k++, p++, src += 2) {
                uint32_t a = src[0], b = src[1];
                if (!(a | b)) continue;
                if (sil) { if (a) a = color; if (b) b = color; }
                if (a && b) *p = (uint16_t)(a | (b << 8));
                else if (a) put_lo(p, a);
                else put_hi(p, b);
            }
            if (trail && k < n) {               /* only its left pixel is in */
                uint32_t a = src[0];
                if (a) put_lo(p, sil ? color : a);
            }
        }
        return;
    }
    {
        int px;
        for (px = xa; px < xb; px++) {
            int tx;
            if (px < x0 || px >= x1) { lut[px - xa] = 0xFFFF; continue; }
            tx = (int)(((uint32_t)(px - x) * inv) >> 16);
            if (tx >= img->w) tx = img->w - 1;
            if (flip) tx = img->w - 1 - tx;
            lut[px - xa] = (uint16_t)tx;
        }
    }
    for (yy = y0; yy < y1; yy++) {
        const uint8_t *src = img->pix + (((uint32_t)(yy - y) * inv) >> 16) * img->w;
        uint16_t *p = gba_back + yy * LINE + (xa >> 1);
        const uint16_t *l = lut;
        int k, n = (xb - xa) >> 1;
        for (k = 0; k < n; k++, l += 2, p++) {
            uint32_t a = l[0] != 0xFFFF ? src[l[0]] : 0;
            uint32_t b = l[1] != 0xFFFF ? src[l[1]] : 0;
            if (!(a | b)) continue;
            if (sil) { if (a) a = color; if (b) b = color; }
            if (a && b) *p = (uint16_t)(a | (b << 8));
            else if (a) put_lo(p, a);
            else put_hi(p, b);
        }
    }
}

static uint32_t rng = 0x2468ACE1u;
static uint32_t next(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng;
}

static uint8_t srcbuf[4 + 64 * 20 + 4];

void et_blit_test(void)
{
    uint16_t *keep = gba_back;
    int i, n = 0, bad = 0;
    uint32_t k;
    for (k = 0; k < (uint32_t)(LINE * 160); k++) {
        uint16_t v = (uint16_t)next();
        PAGE_A[k] = v; PAGE_B[k] = v;
    }
    for (i = 0; i < 6000 && !bad; i++) {
        DoomoImage im;
        int w = 1 + (int)(next() % (i & 1 ? 40 : 17)), h = 1 + (int)(next() % 14), off = (int)(next() & 3);
        int dens = (int)(next() % 4), scale = (next() % 5) ? 1 : 1 + (int)(next() % 3);
        int flags = (next() % 3) ? 0 : (int)(next() % 8) & ~2;
        int x = (int)(next() % 300) - 40, y = (int)(next() % 200) - 25;
        uint32_t color = 1 + next() % 255;
        int j, y0, y1, r;
        if (i % 3 == 2) { flags = IMG_SILHOUETTE; scale = 1; }   /* (S4-C) a third of the cases: the ARM silhouette loops */
        if (i % 7 == 0) { x = (int)(next() % 8) - 4; } else if (i % 7 == 1) { x = 240 - (int)(next() % 12); }
        for (j = 0; j < w * h; j++) {
            uint32_t v = next();
            srcbuf[4 + off + j] = (uint8_t)((v >> 8) % 4 < (uint32_t)dens ? 0 : 1 + (v >> 16) % 255);
        }
        im.w = (uint16_t)w; im.h = (uint16_t)h; im.pix = srcbuf + 4 + off; im.uid = 1;
        gba_back = PAGE_A; vid_blit(x, y, &im, scale, flags, color);
        gba_back = PAGE_B; ref_blit(x, y, &im, scale, flags, color);
        y0 = y < 0 ? 0 : y; y1 = y + h * scale > 160 ? 160 : y + h * scale;
        for (r = y0; r < y1 && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blittest FAIL case %d x %d y %d w %d h %d sc %d fl %d row %d hw %d: %x vs %x",
                             i, x, y, w, h, scale, flags, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    for (k = 0; k < (uint32_t)(LINE * 160) && !bad; k++)
        if (PAGE_A[k] != PAGE_B[k]) {
            gba_logf("ET blittest FAIL page differs at %u", (unsigned)k);
            bad = 1;
        }
    gba_back = keep;
    if (!bad) gba_logf("ET blittest ok (%d cases)", n);
}

/* (SP6) vid_blit2 (src/blit2.c, the IWRAM UI group's scale-2 loop that plat_image takes while the group is in)
 * against the same verbatim reference at scale 2 without a flip: odd and even x (the odd case merges two source
 * pixels per halfword), clipping on all four sides, silhouette on and off, over a random background; then the
 * group's word-at-a-time checker (vid_checker_ui) against plat_checker_m4, and its whole-beam loop (plat_beam)
 * against the concert's old per-band beam; (S2-4d) plat_hshapes' span fill and the floor's tile rows against their
 * documented pixels, the group's outline pass against video.c's. Logs
 * "ET blit2test ok (N cases)" or "ET blit2test FAIL ...". */
void et_blit2_test(void)
{
    uint16_t *keep = gba_back;
    int i, n = 0, bad = 0;
    uint32_t k;
    iwram_ovl_use(OVL_UI);
    for (k = 0; k < (uint32_t)(LINE * 160); k++) {
        uint16_t v = (uint16_t)next();
        PAGE_A[k] = v; PAGE_B[k] = v;
    }
    for (i = 0; i < 2000 && !bad; i++) {
        DoomoImage im;
        int w = 1 + (int)(next() % (i & 1 ? 33 : 17)), h = 1 + (int)(next() % 16), off = (int)(next() & 3);
        int dens = (int)(next() % 4), sil = (next() % 3) == 0;
        int x = (int)(next() % 320) - 70, y = (int)(next() % 240) - 60;
        uint32_t color = 1 + next() % 255;
        int j, y0, y1, r;
        if (i % 7 == 0) { x = (int)(next() % 8) - 4; } else if (i % 7 == 1) { x = 240 - (int)(next() % 12); }
        else if (i % 7 == 2) { y = (int)(next() % 6) - 3; } else if (i % 7 == 3) { y = 160 - (int)(next() % 8) - 2 * h + 3; }
        for (j = 0; j < w * h; j++) {
            uint32_t v = next();
            srcbuf[4 + off + j] = (uint8_t)((v >> 8) % 4 < (uint32_t)dens ? 0 : 1 + (v >> 16) % 255);
        }
        im.w = (uint16_t)w; im.h = (uint16_t)h; im.pix = srcbuf + 4 + off; im.uid = 1;
        gba_back = PAGE_A; vid_blit2(x, y, &im, sil ? color : 0u);
        gba_back = PAGE_B; ref_blit(x, y, &im, 2, sil ? IMG_SILHOUETTE : 0, color);
        y0 = y < 0 ? 0 : y; y1 = y + h * 2 > 160 ? 160 : y + h * 2;
        for (r = y0; r < y1 && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL case %d x %d y %d w %d h %d sil %d row %d hw %d: %x vs %x",
                             i, x, y, w, h, sil, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* (S2-5) the group's any-scale loop (vid_blitn) against the same reference: scales 2..4 (S2-4d: and 1, which
     * plat_image sends here flipped: the dream mirror's reflection), flips, silhouettes,
     * widths up to 80 (lines wider than the screen), odd and even x, every clip (700 cases: the save test boots
     * this ROM too, inside the harness's 60 s boot watchdog) */
    for (i = 0; i < 700 && !bad; i++) {
        DoomoImage im;
        int w = 1 + (int)(next() % (i & 1 ? 80 : 17)), h = 1 + (int)(next() % 14), off = (int)(next() & 3);
        int dens = (int)(next() % 4), scale = 1 + (int)(next() % 4), flags = (int)(next() % 8) & ~2;
        int x = (int)(next() % 320) - 70, y = (int)(next() % 240) - 60;
        uint32_t color = 1 + next() % 255;
        int j, y0, y1, r;
        if (i % 7 == 0) { x = (int)(next() % 8) - 4; } else if (i % 7 == 1) { x = 240 - (int)(next() % 12); }
        else if (i % 7 == 2) { y = (int)(next() % 6) - 3; } else if (i % 7 == 3) { y = 160 - (int)(next() % 8) - scale * h + 3; }
        if (w * h > 64 * 20) h = 64 * 20 / w;
        for (j = 0; j < w * h; j++) {
            uint32_t v = next();
            srcbuf[4 + off + j] = (uint8_t)((v >> 8) % 4 < (uint32_t)dens ? 0 : 1 + (v >> 16) % 255);
        }
        if (i % 5 == 4) for (j = 0; j < w * h; j++) if (!srcbuf[4 + off + j]) srcbuf[4 + off + j] = 7;   /* all opaque */
        im.w = (uint16_t)w; im.h = (uint16_t)h; im.pix = srcbuf + 4 + off; im.uid = 1;
        gba_back = PAGE_A; vid_blitn(x, y, &im, scale, flags, color);
        gba_back = PAGE_B; ref_blit(x, y, &im, scale, flags, color);
        y0 = y < 0 ? 0 : y; y1 = y + h * scale > 160 ? 160 : y + h * scale;
        for (r = y0; r < y1 && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL blitn case %d x %d y %d w %d h %d sc %d fl %d row %d hw %d: %x vs %x",
                             i, x, y, w, h, scale, flags, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* (the concerts at 30) a figure as words, a one-colour mask, and copied rows against their documented pixels */
    for (i = 0; i < 361 && !bad; i++) {
        static uint32_t words[16 * 15];
        uint8_t head[32];
        uint16_t mask[16];
        uint32_t line[60];
        int kind = i % 3, rows = 1 + (int)(next() % 16), y = (int)(next() % (uint32_t)(161 - rows)), r, j, o = 0, x, ok;
        uint32_t color = 1 + next() % 255;
        x = kind == 0 ? (int)(next() % 45) * 4 : (int)(next() % 225);
        for (r = 0; r < rows; r++) {
            int n = (int)(next() % 9);
            head[2 * r] = (uint8_t)(next() % (uint32_t)(16 - n));
            if (x + (head[2 * r] + n) * 4 > 240) head[2 * r] = 0;
            if (x + n * 4 > 240) n = 0;
            head[2 * r + 1] = (uint8_t)n;
            for (j = 0; j < n; j++) {
                uint32_t v = next(), k4 = next();
                if (k4 & 1) v &= 0xFFFF00FFu;
                if (k4 & 2) v &= 0x00FFFFFFu;
                if (k4 & 4) v &= 0xFFFFFF00u;
                if ((k4 & 0x70) == 0) v = 0;
                words[o++] = v;
            }
            mask[r] = (uint16_t)(next() >> 8);
            if (r % 5 == 4) mask[r] = r & 1 ? 0xFFFFu : 0;
        }
        for (j = 0; j < 60; j++) line[j] = next() | 0x01010101u;
        gba_back = PAGE_A;
        ok = kind == 0 ? plat_word_rows(x, y, head, words, rows) : kind == 1 ? plat_mask_rows(x, y, mask, rows, (uint8_t)color)
                       : plat_row_copies(y, rows, line);
        gba_back = PAGE_B;
        for (r = 0, o = 0; r < rows; r++) {
            int n = kind == 0 ? head[2 * r + 1] * 4 : kind == 1 ? 16 : 240, x0 = kind == 0 ? x + head[2 * r] * 4 : kind == 1 ? x : 0;
            for (j = 0; j < n; j++) {
                uint8_t p = kind == 0 ? ((const uint8_t *)words)[o++] : kind == 1 ? (uint8_t)((mask[r] >> j & 1) ? color : 0)
                                   : ((const uint8_t *)line)[j];
                volatile uint16_t *q = &PAGE_B[(y + r) * LINE + (x0 + j) / 2];
                if (p) *q = (x0 + j) & 1 ? (uint16_t)((*q & 0x00FF) | p << 8) : (uint16_t)((*q & 0xFF00) | p);
            }
        }
        /* the rows drawn; every 60th case the whole page (nothing written outside them) */
        for (r = i % 60 ? y : 0; r < (i % 60 ? y + rows : 160) && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (!ok || PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL rows case %d kind %d ok %d x %d y %d rows %d row %d hw %d: %x vs %x",
                             i, kind, ok, x, y, rows, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* the group's word-at-a-time checker against plat_checker_m4 (video.iwram.c) */
    for (i = 0; i < 3000 && !bad; i++) {
        int x = (int)(next() % 280) - 20, y = (int)(next() % 190) - 15, w = (int)(next() % 250) - 4;
        int h = (int)(next() % (i & 3 ? 4 : 40)) - 1, j, r, y0, y1;
        uint32_t color = next() % 256;               /* 0 too: both draw PAL_BLACK */
        gba_back = PAGE_A; vid_checker_ui(x, y, w, h, color);
        gba_back = PAGE_B; plat_checker_m4(x, y, w, h, (uint8_t)color);
        y0 = y < 0 ? 0 : y; y1 = y + h > 160 ? 160 : y + h;
        for (r = y0; r < y1 && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL checker case %d x %d y %d w %d h %d row %d hw %d: %x vs %x",
                             i, x, y, w, h, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* the group's whole-beam loop (plat_beam) against the core's beam() + cspan() of 7729ada over plat_checker_m4 */
    for (i = 0; i < 600 && !bad; i++) {
        int ax = (int)(next() % 280) - 20, ay = (int)(next() % 40) - 8, tx = (int)(next() % 400) - 80;
        int ty = ay + (int)(next() % 170) - 10, hw0 = (int)(next() % 4), hw1 = hw0 + (int)(next() % 20);
        uint32_t color = next() % 256;
        int j, r, y, dy = ty - ay;
        gba_back = PAGE_A;
        if (!plat_beam(ax, ay, tx, ty, hw0, hw1, (uint8_t)color)) { gba_logf("ET blit2test FAIL beam not drawn"); bad = 1; break; }
        gba_back = PAGE_B;
        if (dy > 0)
            for (y = ay; y < ty; y += 3) {
                int f = (y - ay) * 256 / dy;
                int cx = ax + (tx - ax) * f / 256, hw = hw0 + (hw1 - hw0) * f / 256, x0 = cx - hw, x1 = cx + hw + 1;
                if ((x0 + y) & 1) x0++;
                if (x1 > x0) plat_checker_m4(x0, y, x1 - x0, 3, (uint8_t)color);
            }
        for (r = ay < 0 ? 0 : ay; r < ty + 3 && r < 160 && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL beam case %d a %d,%d t %d,%d hw %d..%d row %d hw %d: %x vs %x", i, ax, ay,
                             tx, ty, hw0, hw1, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* (S2-4d) plat_hshapes' inline span fill (dots.c hshapes_fill) against one plat_rect a row, its documented pixels:
     * random half-width tables, centres off every side, colour 0 too */
    for (i = 0; i < 150 && !bad; i++) {
        DoomoHShape hs[3];
        uint8_t ht[3][40], hb[3][40];
        int m = 1 + (int)(next() % 3), j, r, y;
        for (j = 0; j < m; j++) {
            hs[j].cx = (int16_t)((int)(next() % 300) - 30);
            hs[j].cy = (int16_t)((int)(next() % 220) - 30);
            hs[j].top = (int16_t)(next() % 40);
            hs[j].bot = (int16_t)(next() % 40);
            for (r = 0; r < 40; r++) { ht[j][r] = (uint8_t)(next() % (i & 1 ? 40 : 200)); hb[j][r] = (uint8_t)(next() % 60); }
            hs[j].ht = ht[j]; hs[j].hb = hb[j];
            hs[j].c = (uint8_t)(next() % 7 == 0 ? 0 : next() % 256);
        }
        gba_back = PAGE_A;
        if (!plat_hshapes(hs, m)) { gba_logf("ET blit2test FAIL hshapes not drawn"); bad = 1; break; }
        gba_back = PAGE_B;
        for (j = 0; j < m; j++)
            for (y = hs[j].cy - hs[j].top; y <= hs[j].cy + hs[j].bot; y++) {
                int hw = y < hs[j].cy ? hs[j].ht[hs[j].cy - y] : hs[j].hb[y - hs[j].cy];
                plat_rect(hs[j].cx - hw, y, 2 * hw + 1, 1, hs[j].c);
            }
        for (r = 0; r < 160 && !bad; r++)
            for (y = 0; y < LINE; y++)
                if (PAGE_A[r * LINE + y] != PAGE_B[r * LINE + y]) {
                    gba_logf("ET blit2test FAIL hshapes case %d row %d hw %d: %x vs %x", i, r, y, PAGE_A[r * LINE + y],
                             PAGE_B[r * LINE + y]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* (S2-4d) plat_tile_rows against its plat_rect per tile: rows off the top and bottom, widths 1..70, colour 0 */
    for (i = 0; i < 80 && !bad; i++) {
        int y = (int)(next() % 200) - 20, h = 1 + (int)(next() % 14), tw = 1 + (int)(next() % 70);
        int x0 = -(int)(next() % 90), j, r, xx;
        uint8_t ca = (uint8_t)(next() % 5 == 0 ? 0 : next() % 256), cb = (uint8_t)(next() % 256);
        gba_back = PAGE_A;
        if (!plat_tile_rows(y, h, x0, tw, ca, cb)) { gba_logf("ET blit2test FAIL tile rows not drawn"); bad = 1; break; }
        gba_back = PAGE_B;
        for (xx = x0, j = 0; xx < SCREEN_W; xx += tw, j++) plat_rect(xx, y, tw, h, (j & 1) ? cb : ca);
        for (r = 0; r < 160 && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL tile rows case %d y %d h %d tw %d x0 %d row %d hw %d: %x vs %x", i, y, h,
                             tw, x0, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* (S2-4d) the UI group's outline pass (vid_text_dil_ui) against video.c's vid_text_dil: random one-line strings
     * (spaces, characters outside the font) whose glyph boxes are on the screen */
    for (i = 0; i < 60 && !bad; i++) {           /* (a whole page each: few, for the 60 s boot watchdog) */
        char str[12];
        int len = 1 + (int)(next() % 11), j, r, x, y = 1 + (int)(next() % 150);
        uint32_t color = next() % 256;
        x = 1 + (int)(next() % (uint32_t)(240 - 7 - (len - 1) * FONT_ADVANCE));
        for (j = 0; j < len; j++) {
            uint32_t v = next() % 30;
            str[j] = (char)(v == 0 ? ' ' : v == 1 ? 1 : 33 + (int)(next() % 94));
        }
        str[len] = 0;
        gba_back = PAGE_A; vid_text_dil_ui(x, y, str, color);
        gba_back = PAGE_B; vid_text_dil(x, y, str, color);
        for (r = 0; r < 160 && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL outline case %d x %d y %d row %d hw %d: %x vs %x", i, x, y, r, j,
                             PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    /* Compare the ROM glyphs against the original two passes. Every font
     * byte appears at both halfword alignments beside a second glyph, including
     * the shared outline column. Rotate through all four screen edges. */
    for (i = 0; i < 2 * (FONT_LAST - FONT_FIRST + 1) && !bad; ++i) {
        char str[4] = { (char)(FONT_FIRST + i / 2), (char)(FONT_LAST - i / 2), '!', 0 };
        int x = ((i & 2) ? 221 : 1) + (i & 1), y = (i & 4) ? 150 : 1, row, j;
        uint8_t ink = (uint8_t)(1 + i % 254), outline = (uint8_t)(255 - ink);
        gba_back = PAGE_A;
        vid_text_combat(x, y, str, ink, outline);
        gba_back = PAGE_B;
        vid_text_dil(x, y, str, outline);
        vid_text(x, y, str, ink);
        for (row = y - 1; row <= y + 9 && !bad; ++row) {
            for (j = 0; j < LINE; ++j) {
                if (PAGE_A[row * LINE + j] == PAGE_B[row * LINE + j]) continue;
                gba_logf("ET blit2test FAIL combat font byte %d x %d row %d pair %d",
                         FONT_FIRST + i / 2, x, row, j);
                bad = 1;
                break;
            }
        }
        ++n;
    }
    /* (G2-CO) the same beams cut to rows [y0, y1) (plat_beam_rows) against the core's row-by-row cut of each band
     * (concert_gfx.c beam(): a cut band's rows one at a time, each with the parity of the band's first row) */
    for (i = 0; i < 200 && !bad; i++) {
        int ax = (int)(next() % 280) - 20, ay = (int)(next() % 40) - 8, tx = (int)(next() % 400) - 80;
        int ty = ay + (int)(next() % 170) - 10, hw0 = (int)(next() % 4), hw1 = hw0 + (int)(next() % 20);
        int y0 = (int)(next() % 180) - 10, y1 = y0 + (int)(next() % 120);
        uint32_t color = next() % 256;
        int j, r, y, dy = ty - ay;
        gba_back = PAGE_A;
        if (!plat_beam_rows(ax, ay, tx, ty, hw0, hw1, (uint8_t)color, y0, y1)) {
            gba_logf("ET blit2test FAIL beam rows not drawn");
            bad = 1;
            break;
        }
        gba_back = PAGE_B;
        if (dy > 0)
            for (y = ay; y < ty; y += 3) {
                int f = (y - ay) * 256 / dy;
                int cx = ax + (tx - ax) * f / 256, hw = hw0 + (hw1 - hw0) * f / 256, x0 = cx - hw, x1 = cx + hw + 1;
                if ((x0 + y) & 1) x0++;
                for (j = 0; j < 3; j++)
                    if (y + j >= y0 && y + j < y1 && x1 > x0 + (j & 1))
                        plat_checker_m4(x0 + (j & 1), y + j, x1 - x0 - (j & 1), 1, (uint8_t)color);
            }
        /* the rows a band may touch (the page compare at the end catches anything else) */
        for (r = DOOMO_MAX(DOOMO_MAX(ay, y0), 0); r < DOOMO_MIN(DOOMO_MIN(ty + 3, y1), 160) && !bad; r++)
            for (j = 0; j < LINE; j++)
                if (PAGE_A[r * LINE + j] != PAGE_B[r * LINE + j]) {
                    gba_logf("ET blit2test FAIL beam rows case %d a %d,%d t %d,%d rows %d..%d row %d hw %d: %x vs %x", i,
                             ax, ay, tx, ty, y0, y1, r, j, PAGE_A[r * LINE + j], PAGE_B[r * LINE + j]);
                    bad = 1;
                    break;
                }
        n++;
    }
    for (k = 0; k < (uint32_t)(LINE * 160) && !bad; k++)
        if (PAGE_A[k] != PAGE_B[k]) {
            gba_logf("ET blit2test FAIL page differs at %u", (unsigned)k);
            bad = 1;
        }
    gba_back = keep;
    if (!bad) gba_logf("ET blit2test ok (%d cases)", n);
}

static unsigned scaler_pixel(int x, int y, int second)
{
    return second ? (x * 31 + y * 97 + 37) & 255 : (x * 13 + y * 71) & 255;
}

/* Exercise uniform right edges, a transition to split lanes, and repeated
 * four-byte words whose individual palette indices still differ. */
static uint8_t half_fixture_pixel(int x, int y, int lane)
{
    if ((y & 7) == 0 || ((y & 7) == 1 && x >= 24)) return (uint8_t)(y + 32);
    if ((y & 7) == 2) return (uint8_t)(32 + 2 * (x & 1) + lane);
    return scaler_pixel(x, y, (x + y) % 3 ? lane : 0);
}

static uint16_t scaler_pair(int x, int y)
{
    return (uint16_t)(scaler_pixel(x, y, 0) | (scaler_pixel(x, y, 1) << 8));
}

static void et_sprite_pairs_test(void)
{
    static const uint8_t pixels[] = { 2, 0, 3, 4, 0, 5, 6, 0 };
    static const uint8_t lit[256] = { [2] = 0x22, [3] = 0x33, [4] = 0x44,
                                      [5] = 0x55, [6] = 0x66 };
    static const uint16_t expected[2][3] = {
        { 0x22A2, 0x33A2, 0xB144 }, { 0xB1A2, 0x6655, 0xB1A2 }
    };
    static const uint16_t magnified[3][4] = {
        { 0x22A2, 0xB122, 0x3333, 0xB144 },
        { 0x22A2, 0xB122, 0x3333, 0xB144 },
        { 0xB1A2, 0x55A2, 0x6666, 0xB1A2 }
    };
    const DoomoImage image = { 4, 2, pixels, 0 };
    R3DSprite sprite = { .img = &image, .depth16 = 32 << 16,
        .x0_12 = 1 << 12, .step16 = 1 << 16, .w12 = 4 << 12, .h12 = 2 << 12, .pairs = 1 };
    R3DFrame saved = r3f;
    const uint8_t *saved_lit = r3d_cmrow[0];
    uint8_t saved_nclips[4];
    vu16_t *dst = PAGE_B;
    int y, x;
    /* Signed pre-edge offsets and 32-bit overflow on a cropped sprite. */
    int matched = r3d_sprite_u16(-0x800, 0xA000u) == 0xFFFFB000u &&
                  r3d_sprite_u16(0x20000, 0x20000u) == 0x400000u;
    memcpy(saved_nclips, r3d_nclips, sizeof(saved_nclips));
    memset(r3d_nclips, 0, sizeof(saved_nclips));
    r3d_cmrow[0] = lit;
    r3f.ncol = 3;
    r3f.vh = 2;
    r3f.dst = PAGE_B;
    for (y = 0; y < 3; y++)
        for (x = 0; x < 4; x++) dst[y * LINE + x] = 0xB1A2;
    r3d_draw_sprite(&sprite);
    for (y = 0; y < 3; y++)
        for (x = 0; x < 4; x++) {
            uint16_t want = y < 2 && x < 3 ? expected[y][x] : 0xB1A2;
            if (dst[y * LINE + x] != want) matched = 0;
        }
    /* At 1.6x the first texture row repeats. Check the shared lanes,
     * distinct lanes and both one-sided silhouette edges. */
    sprite.step16 = 0xA000;
    sprite.w12 = 0x6666;
    sprite.h12 = 0x3333;
    r3f.ncol = 4;
    r3f.vh = 3;
    for (y = 0; y < 4; y++)
        for (x = 0; x < 5; x++) dst[y * LINE + x] = 0xB1A2;
    r3d_draw_sprite(&sprite);
    for (y = 0; y < 4; y++)
        for (x = 0; x < 5; x++) {
            uint16_t want = y < 3 && x < 4 ? magnified[y][x] : 0xB1A2;
            if (dst[y * LINE + x] != want) matched = 0;
        }
    memcpy(r3d_nclips, saved_nclips, sizeof(saved_nclips));
    r3d_cmrow[0] = saved_lit;
    r3f = saved;
    gba_log(matched ? "ET sprite pairs ok" : "ET sprite pairs FAIL");
}

/* Exercise the production walker without invoking the drawing boundary:
 * dynamic sentinel cells force the slow-path return, and the distance
 * cutoff tests the same-region and map-edge exits. The oracle steps one
 * cell at a time, independently of the ARM branch layout. */
static int et_dda_walk_test(void)
{
    int r3d_column_asm(ColState *) __attribute__((long_call));
    uint32_t cells[8 * 8 * 2];
    uint8_t look[8 * 8];
    unsigned k;
    for (k = 0; k < 96; ++k) {
        ColState s;
        R3DWalk want;
        unsigned x, y, mode = k % 5, i;
        int sx = (k & 1) ? 1 : -1, sy = (k & 2) ? 1 : -1;
        int result, got;
        memset(&s, 0, sizeof(s));
        for (i = 0; i < 64; ++i) {
            unsigned ix = i & 7, iy = i >> 3;
            int sentinel = mode != 0 &&
                (ix == 0 || iy == 0 || ix == 7 || iy == 7 ||
                 (mode == 4 && ix == 4 && iy == 4));
            cells[i * 2] = 0x00010200u;
            cells[i * 2 + 1] = 0x00000c00u | (i << 18) |
                               (sentinel ? 0x10000u : 0u);
            look[i] = (uint8_t)(sentinel ? 200 : 7);
        }
        x = 1 + (k / 4) % 6; y = 1 + (k / 8) % 6;
        s.wk.ddx = 0x10000u + ((k / 4) % 4) * 0x8000u;
        s.wk.ddy = 0x10000u + ((k / 16) % 4) * 0x8000u;
        s.wk.sdx = s.wk.ddx / 2;
        s.wk.sdy = (k % 3 == 0) ? s.wk.sdx : s.wk.ddy / 2;
        s.wk.cx = sx > 0 ? 7 - (int)x : (int)x;
        s.wk.cy = sy > 0 ? 7 - (int)y : (int)y;
        s.wk.idx = (int)(y * 8 + x);
        s.wk.ix = sx; s.wk.iy = sy * 8;
        s.wk.cells = (const DoomoCell *)(const void *)cells;
        s.wk.look = look; s.wk.cls = 7;
        s.wk.maxd = mode == 0 ? 0u : (mode == 1 ? 0x18000u : 0x280000u);
        want = s.wk;
        for (;;) {
            uint32_t d, a, b;
            int side = want.sdx >= want.sdy, outside = 0;
            if (side) {
                d = want.sdy;
                if (want.cy == 0) outside = 1;
                else { --want.cy; want.idx += want.iy; want.sdy += want.ddy; }
            } else {
                d = want.sdx;
                if (want.cx == 0) outside = 1;
                else { --want.cx; want.idx += want.ix; want.sdx += want.ddx; }
            }
            if (outside) {
                /* The all-identical map uses maxd=0; all other rays meet
                 * a sentinel before the edge. Never enter the rasterizer. */
                if (d < want.maxd) { gba_log("ET dda walk FAIL fixture"); return 0; }
                result = 2;
                break;
            }
            a = cells[want.idx * 2]; b = cells[want.idx * 2 + 1];
            if (look[want.idx] == want.cls) continue;
            if (d >= want.maxd) { result = 2; break; }
            want.cls = look[want.idx]; want.d = d; want.w0 = a; want.w1 = b; want.side = side;
            result = 3;
            break;
        }
        got = r3d_column_asm(&s);
        if (got != result || s.wk.sdx != want.sdx || s.wk.sdy != want.sdy ||
            s.wk.cx != want.cx || s.wk.cy != want.cy || s.wk.idx != want.idx ||
            s.wk.cls != want.cls || s.wk.d != want.d || s.wk.w0 != want.w0 || s.wk.w1 != want.w1 ||
            s.wk.side != want.side) {
            gba_logf("ET dda walk FAIL case %u result %d want %d", k, got, result);
            return 0;
        }
    }
    gba_log("ET dda walk ok");
    return 1;
}

/* Linear K values make each interpolated four-row block exact at every
 * row, independently of the ARM implementation. Exercise both walking
 * directions, short and multi-group runs, signed UV slopes, wraparound,
 * shade clamps, and textured/average-colour transitions. */
static unsigned et_flat_texel(unsigned i)
{
    return (i * 37u + (i >> 6) * 13u) & 255u;
}

/* Reuse the flat fixture's independent texture and shade ramps.
 * Test the real wall entry, including both sides and the split U clamp. */
static int et_wall_face_test(const uint8_t *rows[16], const uint8_t fade[128])
{
    void r3d_boundary_face(int, int, int, int, ColState *) __attribute__((long_call));
    const uint8_t *saved_tex = r3d_texc[1];
    uint16_t saved_count = r3d_texpix[1];
    uint8_t saved_fade[128];
    volatile uint16_t *page = PAGE_B;
    unsigned t, magnified_pairs = 0, magnified_shared = 0;
    int ok = 1;
    memcpy(saved_fade, r3d_fade, sizeof(saved_fade));
    memcpy(r3d_fade, fade, sizeof(saved_fade));
    r3d_texc[1] = (const uint8_t *)PAGE_A;
    for (t = 0; t < 192 && ok; ++t) {
        ColState s;
        unsigned n = 1 + (t * 17u) % 80u, y0 = 1 + (t % 7u), j;
        unsigned u, lo, hi, dv, v, bucket;
        int level, light = (int)(t % 18u), key = (int)(t % 3u);
        unsigned split = t % 5u != 0;
        int32_t ray, eye;
        uint64_t spread;
        memset(&s, 0, sizeof(s));
        s.wk.side = (int)(t & 1u);
        s.rdx = (t & 2u) ? -100003 : 98317;
        s.rdy = (t & 4u) ? -65521 : 45103;
        s.stx = (t & 8u) ? -1 : 1;
        s.sty = (t & 16u) ? -1 : 1;
        s.wk.ddx = t % 3u == 0 ? 0x40000000u : 0x00018000u;
        s.wk.ddy = t % 3u == 1 ? 0x40000000u : 0x00014000u;
        s.ex = (int32_t)(0x003f0000u + t * 0x19321u);
        s.ey = -(int32_t)(0x00010000u + t * 0x18741u);
        s.ez = 0x00123456;
        s.hor = (t & 4u) ? 88 : -13;
        s.invproj = 0xffffffffu / (16u + t * 3u);
        s.d16 = (t % 6u == 0) ? 1u : 0x00081000u + t * 0x00300000u;
        if (t >= 48) {
            static const uint16_t steps[] = { 0, 2, 17, 127, 1024, 2048,
                                              4095, 8191, 8192, 16383, 16384, 65535 };
            static const uint16_t phases[] = { 0, 1, 0x3fff, 0x7fff,
                                                0xbfff, 0xffff };
            unsigned test = t - 48, step = steps[test % 12u];
            unsigned phase = phases[test / 24u];
            /* Alternate split and shared lanes at each stride. Exercise
             * carry at the 63 -> 0 wrap, with short and odd tails. */
            s.d16 = (uint32_t)step * 4u;
            s.invproj = 0x40000000u;
            s.wk.ddx = s.wk.ddy = 0x40000000u;
            s.ez = (int32_t)((uint32_t)(((int)y0 - s.hor) * 2 + 1) *
                            (step >> 1) - (0x003f0000u | phase));
            split = (test / 12u & 1u) == 0;
        }
        s.face_style = ((unsigned)key << 8) | split;
        s.col = PAGE_B + 5;
        s.cm = rows;
        for (j = y0 - 1; j <= y0 + n; ++j) {
            page[j * LINE + 4] = 0xA5A5;
            page[j * LINE + 5] = 0xA5A5;
            page[j * LINE + 6] = 0xA5A5;
        }
        r3d_texpix[1] = 0;
        r3d_boundary_face((int)y0, (int)(y0+n), 1, light, &s);
        ray = s.wk.side ? s.rdx : s.rdy;
        eye = s.wk.side ? s.ex : s.ey;
        u = (uint32_t)(((int64_t)ray * s.d16) >> 16) + (uint32_t)eye;
        if (s.wk.side ? s.sty > 0 : s.stx < 0) u = ~u;
        u &= 0x003fffffu;
        dv = (uint32_t)(((uint64_t)s.d16 * s.invproj) >> 32);
        lo = hi = u;
        if (split) {
            spread = ((uint64_t)(dv >> 1) *
                      (s.wk.side ? s.wk.ddy : s.wk.ddx)) >> 16;
            if (spread > 0x80000u) spread = 0x80000u;
            lo = u < spread ? 0u : u - (unsigned)spread;
            hi = u + (unsigned)spread;
            if (hi >= 0x400000u) hi = 0x3f0000u;
        }
        if (dv < 16384u && n >= 8 && (lo >> 16) != (hi >> 16))
            magnified_pairs++;
        if (dv < 8192u && n >= 8 && (lo >> 16) == (hi >> 16))
            magnified_shared++;
        bucket = s.d16 >> 21;
        if (bucket > 127) bucket = 127;
        level = light + key * (s.wk.side ? s.sty : s.stx) - s.wk.side - fade[bucket];
        if (level < 1) level = 1;
        if (level > 15) level = 15;
        v = (uint32_t)(((int)y0 - s.hor) * 2 + 1) * (dv >> 1) - (uint32_t)s.ez;
        for (j = y0; j < y0 + n; ++j, v += dv) {
            unsigned row = ((v >> 16) & 63u) * 64u;
            unsigned p = (et_flat_texel(row + (lo >> 16)) * 13u + (unsigned)level * 19u) & 255u;
            unsigned q = (et_flat_texel(row + (hi >> 16)) * 13u + (unsigned)level * 19u) & 255u;
            if (page[j * LINE + 5] != (uint16_t)(p | (q << 8)) ||
                page[j * LINE + 4] != 0xA5A5 || page[j * LINE + 6] != 0xA5A5) {
                gba_logf("ET wall face FAIL case %u row %u", t, j);
                ok = 0;
                break;
            }
        }
        if (r3d_texpix[1] != n || page[(y0 - 1) * LINE + 5] != 0xA5A5 ||
            page[(y0 + n) * LINE + 5] != 0xA5A5) {
            gba_logf("ET wall face FAIL guard/count %u", t);
            ok = 0;
        }
    }
    r3d_texc[1] = saved_tex;
    r3d_texpix[1] = saved_count;
    memcpy(r3d_fade, saved_fade, sizeof(saved_fade));
    if (ok && (!magnified_pairs || !magnified_shared)) {
        gba_log("ET wall face FAIL missing magnified lane cases");
        ok = 0;
    }
    if (ok) gba_logf("ET wall face ok (%u magnified split spans, %u shared)",
                      magnified_pairs, magnified_shared);
    return ok;
}

static int et_flat_group_test(void)
{
    void r3d_flat_loop(R3DFlat *) __attribute__((long_call));
    void r3d_fill_loop(uint16_t *, int, uint32_t, int) __attribute__((long_call));
    R3DFlat saved = FL;
    int32_t k[96];
    uint8_t fade[128];
    const uint8_t *rows[16];
    volatile uint16_t *page = PAGE_B;
    unsigned i, j, t;
    int ok = 1;
    for (i = 0; i < 96; ++i) k[i] = (int32_t)((i + 1) * 0x8000u);
    for (i = 0; i < 128; ++i) fade[i] = (uint8_t)(i / 8);
    for (i = 0; i < 4096; i += 2)
        ((vu16_t *)PAGE_A)[i / 2] = (uint16_t)(et_flat_texel(i) |
                                                  (et_flat_texel(i + 1) << 8));
    for (i = 0; i < 16; ++i) {
        rows[i] = (const uint8_t *)PAGE_A + 4096 + i * 256;
        for (j = 0; j < 256; j += 2) {
            unsigned a = (j * 13u + i * 19u) & 255u;
            unsigned b = ((j + 1) * 13u + i * 19u) & 255u;
            ((vu16_t *)PAGE_A)[2048 + i * 128 + j / 2] = (uint16_t)(a | (b << 8));
        }
    }
    for (t = 0; t < 96 && ok; ++t) {
        int n = 1 + (int)((t * 17u) % 80u), step = (t & 1) ? -1 : 1;
        int first = step < 0 ? 84 : 4, left = n, at = first, y = 0;
        int level = 1 + (int)(t % 15u);
        for (i = 0; i <= (unsigned)n; ++i)
            for (j = 4; j <= 6; ++j) page[i * LINE + j] = 0xA5A5;
        FL.p = PAGE_B + 5;
        FL.n = n; FL.kp = &k[first]; FL.kdir = step * 4;
        FL.u0 = 0xf1230000u; FL.v0 = 0x12340000u;
        FL.A = (t & 2) ? -123 : 123;
        FL.B = (t & 4) ? 75 : -75;
        FL.tex = (const uint8_t *)PAGE_A;
        FL.cm = rows; FL.L = level; FL.hd = 32 + (int)t * 7;
        FL.fade = fade;
        FL.far = t % 3 == 0 ? 0u : t % 3 == 1 ? 0xffffffffu : 0x100000u;
        FL.avg = 17;
        r3d_flat_loop(&FL);
        while (left > 0 && ok) {
            int count = (left - 1) % 16 + 1;
            uint32_t d = ((uint32_t)k[at] >> 8) * (uint32_t)FL.hd;
            unsigned bucket = d >> 13;
            int lit;
            if (bucket > 127) bucket = 127;
            lit = level - (int)(bucket / 8);
            if (lit < 1) lit = 1;
            for (i = 0; i < (unsigned)count; ++i, ++y, at += step) {
                uint32_t u = FL.u0 + (uint32_t)k[at] * (uint32_t)FL.A;
                uint32_t v = FL.v0 + (uint32_t)k[at] * (uint32_t)FL.B;
                unsigned raw = d > FL.far ? 17u : et_flat_texel((v >> 26) * 64u + (u >> 26));
                uint16_t want = (uint16_t)(((raw * 13u + (unsigned)lit * 19u) & 255u) * 257u);
                if (page[y * LINE + 5] != want ||
                    page[y * LINE + 4] != 0xA5A5 || page[y * LINE + 6] != 0xA5A5) {
                    gba_logf("ET flat group FAIL case %u row %d", t, y);
                    ok = 0;
                    break;
                }
            }
            left -= count;
        }
        if (page[n * LINE + 5] != 0xA5A5) {
            gba_logf("ET flat group FAIL guard %u", t);
            ok = 0;
        }
    }
    /* The solid-fill entry also supports non-column halfword strides. */
    for (t = 1; t <= 80 && ok; ++t) {
        for (i = 0; i < 2 * t + 2; ++i) page[i] = 0xA5A5;
        r3d_fill_loop(PAGE_B, (int)t, 0x3C71u, 4);
        for (i = 0; i < 2 * t + 2; ++i)
            if (page[i] != (uint16_t)(i < 2 * t && !(i & 1) ? 0x3C71 : 0xA5A5)) {
                gba_logf("ET flat group FAIL fill %u %u", t, i);
                ok = 0;
                break;
            }
    }
    FL = saved;
    if (ok) gba_log("ET flat group ok");
    if (ok) ok = et_wall_face_test(rows, fade);
    return ok;
}

/* Check whole pages, including pixels outside the viewport. Mixed
 * source pairs exercise independent wall texture samples. */
void et_upscale_test(void)
{
    void r3d_up2(uint16_t *, int, int) __attribute__((long_call));
    void r3d_up3(uint16_t *);
    void r3d_up5x2(uint16_t *);
    void r3d_up3x2(uint16_t *);
    void r3d_up4(uint16_t *, int, int);
    static const uint8_t rect[][4] = { { 0, 0, 30, 40 }, { 4, 7, 25, 35 }, { 20, 13, 3, 3 } };
    unsigned i;
    iwram_ovl_use(OVL_3D);
    if (!et_dda_walk_test() || !et_flat_group_test()) return;
    for (i = 0; i < sizeof(rect) / sizeof(rect[0]); i++) {
        int sx = rect[i][0], sy = rect[i][1], w = rect[i][2], h = rect[i][3];
        int x, y, p;
        uint16_t *ref = PAGE_A + sy * LINE + sx;
        uint16_t *got = PAGE_B + sy * LINE + sx;
        for (p = 0; p < LINE * 160; p++)
            ((vu16_t *)PAGE_A)[p] = ((vu16_t *)PAGE_B)[p] = 0xA5A5;
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) {
                uint16_t pair = (uint16_t)(((x * 13 + y * 71) & 255) * 257);
                ((vu16_t *)ref)[y * LINE + x] = ((vu16_t *)got)[y * LINE + x] = pair;
            }
        r3d_up2(ref, w, h);
        r3d_up2(ref, w * 2, h * 2);
        r3d_up4(got, w, h);
        for (p = 0; p < LINE * 160; p++)
            if (((vu16_t *)PAGE_A)[p] != ((vu16_t *)PAGE_B)[p]) {
                gba_logf("ET upscale FAIL case %u pixel %d", i, p);
                return;
            }
        for (p = 0; p < LINE * 160; p++) ((vu16_t *)PAGE_B)[p] = 0xA5A5;
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) ((vu16_t *)got)[y * LINE + x] = scaler_pair(x, y);
        r3d_up2(got, w, h);
        for (y = 0; y < 160; y++)
            for (x = 0; x < LINE; x++) {
                uint16_t want = 0xA5A5;
                if (x >= sx && x < sx + 2 * w && y >= sy && y < sy + 2 * h)
                    want = (uint16_t)(scaler_pixel((x - sx) / 2, (y - sy) / 2, (x - sx) & 1) * 257u);
                if (((vu16_t *)PAGE_B)[y * LINE + x] != want) {
                    gba_logf("ET upscale FAIL double at %d,%d", x, y);
                    return;
                }
            }
        /* Quarter detail must preserve both samples independently.
         * Check the full page, including untouched pixels, for each rect. */
        for (p = 0; p < LINE * 160; p++) ((vu16_t *)PAGE_B)[p] = 0xA5A5;
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) ((vu16_t *)got)[y * LINE + x] = scaler_pair(x, y);
        r3d_up4(got, w, h);
        for (y = 0; y < 160; y++)
            for (x = 0; x < LINE; x++) {
                uint16_t want = 0xA5A5;
                if (x >= sx && x < sx + 4 * w && y >= sy && y < sy + 4 * h)
                    want = (uint16_t)(scaler_pixel((x - sx) / 4, (y - sy) / 4,
                                                   ((x - sx) >> 1) & 1) * 257u);
                if (((vu16_t *)PAGE_B)[y * LINE + x] != want) {
                    gba_logf("ET upscale FAIL quarter lanes at %d,%d", x, y);
                    return;
                }
            }
    }
    /* Exact row-entry boundaries, including empty dimensions and a
     * partial width smaller than one packed group. Keep this fixture
     * small so engine-ROM boot and flash tests retain their budget. */
    {
        int w, h, x, y;
        volatile uint16_t *page = PAGE_B;
        for (w = 0; w <= 9; w++) {
            h = w == 9 ? 0 : 2;
            for (y = 0; y < 5; y++)
                for (x = 0; x < 20; x++) page[y * LINE + x] = 0xA5A5;
            for (y = 0; y < h; y++)
                for (x = 0; x < w; x++) page[y * LINE + x] = scaler_pair(x, y);
            r3d_up2(PAGE_B, w, h);
            for (y = 0; y < 5; y++)
                for (x = 0; x < 20; x++) {
                    uint16_t want = 0xA5A5;
                    if (y < 2*h && x < 2*w)
                        want = (uint16_t)(scaler_pixel(x/2, y/2, x&1) * 257u);
                    if (page[y * LINE + x] != want) {
                        gba_logf("ET upscale FAIL row entry width %d at %d,%d", w, x, y);
                        return;
                    }
                }
        }
    }
    /* The production half-detail path: the legacy quarter-scaler
     * rectangles above cannot exercise a full 120x80 source. Test
     * both unequal and equal lanes, every output halfword and guards. */
    {
        int x, y;
        volatile uint16_t *page = PAGE_B;
        page[LINE * 160] = 0xA5A5;
        page[LINE * 160 + 1] = 0x5A5A;
        for (y = 0; y < 80; y++)
            for (x = 0; x < 60; x++) {
                unsigned lo = half_fixture_pixel(x, y, 0);
                unsigned hi = half_fixture_pixel(x, y, 1);
                page[y * LINE + x] = (uint16_t)(lo | (hi << 8));
            }
        r3d_up2(PAGE_B, 60, 80);
        for (y = 0; y < 160; y++)
            for (x = 0; x < LINE; x++) {
                int sx = x >> 1, sy = y >> 1;
                unsigned want = half_fixture_pixel(sx, sy, x & 1) * 257u;
                if (page[y * LINE + x] != want) {
                    gba_logf("ET upscale FAIL full half at %d,%d", x, y);
                    return;
                }
            }
        if (page[LINE * 160] != 0xA5A5 || page[LINE * 160 + 1] != 0x5A5A) {
            gba_log("ET upscale FAIL full half exceeded the view");
            return;
        }
    }
    {
        int x, y;
        volatile uint16_t *page = PAGE_B;
        page[LINE * 160] = 0xA5A5;
        for (y = 0; y < 54; y++)
            for (x = 0; x < 40; x++)
                page[y * LINE + x] = scaler_pair(x, y);
        r3d_up3(PAGE_B);
        for (y = 0; y < 160; y++)
            for (x = 0; x < LINE; x++) {
                int c0 = (2 * x) / 3, c1 = (2 * x + 1) / 3, row = (y + 1) / 3;
                unsigned want = scaler_pixel(c0 / 2, row, c0 & 1) |
                                (scaler_pixel(c1 / 2, row, c1 & 1) << 8);
                if (page[y * LINE + x] != want) {
                    gba_logf("ET upscale FAIL third at %d,%d", x, y);
                    return;
                }
            }
        if (page[LINE * 160] != 0xA5A5) {
            gba_log("ET upscale FAIL third exceeded the view");
            return;
        }
    }
    {
        int x, y;
        volatile uint16_t *page = PAGE_B;
        page[LINE * 160] = 0xA5A5;
        for (y = 0; y < 64; y++)
            for (x = 0; x < 48; x++)
                page[y * LINE + x] = scaler_pair(x, y);
        r3d_up5x2(PAGE_B);
        for (y = 0; y < 160; y++) {
            int row = y / 5 * 2 + (y % 5 >= 2);
            for (x = 0; x < LINE; x++) {
                int c0 = 2 * x, c1 = c0 + 1;
                unsigned lo = scaler_pixel(c0 / 5, row, c0 % 5 >= 2);
                unsigned hi = scaler_pixel(c1 / 5, row, c1 % 5 >= 2);
                if (page[y * LINE + x] != (lo | (hi << 8))) {
                    gba_logf("ET upscale FAIL five-halves at %d,%d", x, y);
                    return;
                }
            }
        }
        if (page[LINE * 160] != 0xA5A5) {
            gba_log("ET upscale FAIL five-halves exceeded the view");
            return;
        }
    }
    {
        int x, y;
        volatile uint16_t *page = PAGE_B;
        page[LINE * 160] = 0xA5A5;
        page[LINE * 160 + 1] = 0x5A5A;
        for (y = 0; y < 108; y++)
            for (x = 0; x < 80; x++)
                page[y * LINE + x] = scaler_pair(x, y);
        r3d_up3x2(PAGE_B);
        for (y = 0; y < 160; y++)
            for (x = 0; x < LINE; x++) {
                int row = (2 * y + 3) / 3;
                int c0 = (4 * x + 1) / 3, c1 = (4 * x + 3) / 3;
                unsigned want = scaler_pixel(c0 / 2, row, c0 & 1) |
                                (scaler_pixel(c1 / 2, row, c1 & 1) << 8);
                if (page[y * LINE + x] != want) {
                    gba_logf("ET upscale FAIL three-halves at %d,%d", x, y);
                    return;
                }
            }
        if (page[LINE * 160] != 0xA5A5 || page[LINE * 160 + 1] != 0x5A5A) {
            gba_log("ET upscale FAIL three-halves exceeded the view");
            return;
        }
    }
    gba_log("ET upscale ok");
    et_sprite_pairs_test();
}
