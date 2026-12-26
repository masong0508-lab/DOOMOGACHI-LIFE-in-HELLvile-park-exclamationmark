/* blit2.c - plat_ui_loops (plat_ext.h, SP6 / G-K1) and the scale-2 image loop of the IWRAM UI group
 * (owner: gba; docs/GBA.md "SP6: the concert").
 *
 * The concert draws its front row of fans and the band at scale 2 (32x48 for a 16x24 chibi): six to ten
 * images a frame. vid_blit_c (video.iwram.c), the general scaled / flipped path, builds a line of the
 * scaled row and then merges it into the page pair by pair: about 2.6 ms for one such chibi, 10-20 ms of
 * the concert's frame. Here a scale-2 image without a flip is drawn straight from its source rows: a source
 * pixel is two pixels on two rows, so on an even x it is ONE halfword stored on both rows (never a read of
 * the page); on an odd x every halfword holds two neighbouring source pixels (the odd-source trick of the
 * scale-1 ARM blit), stored whole when both are opaque and merged with the page only when one of them is
 * transparent. Same pixels as vid_blit_c, every case: index 0 is transparent, IMG_SILHOUETTE paints every
 * opaque pixel `color`, clipped to the screen on all four sides.
 *
 * The loop is ARM code of the IWRAM overlay's UI group (IWRAM_UI_CODE, iwram_ovl.h; the same group as SP4's
 * dots.c). plat_ui_loops() loads the group for a scene that asks for it (the concert, at the start of its
 * draw); plat_image (video.c) takes vid_blit2 only while the group is in, so a scene that never asks, a 3D
 * view or a tile frame that loads its own group later in the frame, all keep the old path.
 */
#include "gba_plat.h"
#include "iwram_ovl.h"
#include "doomo/plat_ext.h"
#include "video_int.h"
#include "canvas_int.h"
#include "doomo/palette.h"

#define BLIT2_ARM IWRAM_UI_CODE __attribute__((optimize("O2", "no-tree-loop-distribute-patterns")))
/* (S2-4d) the outline pass, compiled for size: the group shares the 3D group's slot (10,352 B) with S2-9's weld
 * slices, and every byte over the slot is a byte off the main stack */
#define BLIT2_ARM_S IWRAM_UI_CODE __attribute__((optimize("Os", "no-tree-loop-distribute-patterns")))

#define LINE (SCREEN_W / 2)

/* One source row at scale 2 onto the halfwords q0 .. q1 - 1 of dest row r0 and, when two, of r1 = r0 + LINE.
 * even: x is even and source pixel j lands in halfword xh + j (both of its bytes); odd: halfword q holds source
 * pixels j = q - xh - 1 (low byte) and j + 1 (high byte), with xh = (x - 1) / 2 rounded down and the pixels -1 and
 * w empty. A halfword whose two bytes are opaque is stored without reading the page; one transparent byte makes it
 * a read-modify-write; two make it a skip. The common case (no silhouette, both rows) has its own loops. */
static inline __attribute__((always_inline)) void put2(volatile uint16_t *a, volatile uint16_t *b, int two,
                                                       uint32_t lo, uint32_t hi)
{
    if (lo && hi) {
        uint32_t v = lo | hi << 8;
        *a = (uint16_t)v;
        if (two) *b = (uint16_t)v;
    } else if (lo) {
        *a = (uint16_t)((*a & 0xFF00u) | lo);
        if (two) *b = (uint16_t)((*b & 0xFF00u) | lo);
    } else if (hi) {
        *a = (uint16_t)((*a & 0x00FFu) | hi << 8);
        if (two) *b = (uint16_t)((*b & 0x00FFu) | hi << 8);
    }
}

/* (the concerts at 30) whole words of a row with both dest rows on the screen: blit2_rows.s */
void vid_blit2_even(volatile uint16_t *a, const uint32_t *s, int words) __attribute__((target("arm")));
uint32_t vid_blit2_odd(volatile uint16_t *a, const uint32_t *s, int words, uint32_t carry) __attribute__((target("arm")));

/* (compiled for size: whole words go to the loops above, the rest are a row's edges. A silhouette (every IMG_SHADOW)
 * is recoloured four pixels at a time into a few words on the stack first) */
BLIT2_ARM_S void vid_blit2_row(volatile uint16_t *r0, int two, const uint8_t *s, int w, int xh, int q0, int q1,
                               int odd, uint32_t sil)
{
    volatile uint16_t *a = r0 + q0;
    int n = q1 - q0, j = q0 - xh - odd;              /* source pixel in the low byte of the first halfword */
    uint32_t lo = odd && j >= 0 && j < w ? s[j] : 0u, sil4 = sil * 0x01010101u;
    if (sil && lo) lo = sil;
    while (n > 0) {
        const uint8_t *src = s + j + odd;            /* the next pixel to read */
        uint32_t hi;
        int k = (w - j - odd) >> 2;                  /* whole words left in the source row and in the halfwords */
        if (k > n >> 2) k = n >> 2;
        if (k > 0 && two && !((uint32_t)src & 3u)) {
            const uint32_t *p = (const uint32_t *)(const void *)src;
            uint32_t buf[8];
            if (sil) {
                int i;
                if (k > 8) k = 8;
                for (i = k; i-- > 0; ) {
                    uint32_t v = p[i], m = (((v & 0x7F7F7F7Fu) + 0x7F7F7F7Fu) | v) & 0x80808080u;
                    buf[i] = (m | (m - (m >> 7))) & sil4;    /* 0xFF where the pixel is not 0 */
                }
                p = buf;
            }
            if (odd) lo = vid_blit2_odd(a, p, k, lo);
            else vid_blit2_even(a, p, k);
            k <<= 2;
            a += k; n -= k; j += k;
            continue;
        }
        hi = j + odd < w ? *src : 0u;
        if (sil && hi) hi = sil;
        if (!odd) lo = hi;
        put2(a, a + LINE, two, lo, hi);
        if (odd) lo = hi;
        a++; j++; n--;
    }
}

/* Draw img at scale 2, no flip, at (x, y) into the back page; sil != 0: every opaque pixel is that colour.
 * All in the group (ARM): the clipping, the row walk and the rows. */
BLIT2_ARM_S void vid_blit2_arm(int x, int y, const DoomoImage *img, uint32_t sil)
{
    const int w = img->w, h = img->h;
    int x0 = x, x1 = x + 2 * w, sy, odd = x & 1, xh, q0, q1;
    if (x0 < 0) x0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (x0 >= x1 || y >= SCREEN_H || y + 2 * h <= 0) return;
    xh = odd ? (x - 1) >> 1 : x >> 1;               /* arithmetic shift: rounded down */
    q0 = x0 >> 1;
    q1 = (x1 + 1) >> 1;
    for (sy = 0; sy < h; sy++) {
        int ry = y + 2 * sy, two = 1;
        if (ry + 1 < 0) continue;
        if (ry >= SCREEN_H) break;
        if (ry < 0) { ry = 0; two = 0; }            /* only the second row is on screen */
        else if (ry + 1 >= SCREEN_H) two = 0;      /* only the first */
        vid_blit2_row((volatile uint16_t *)gba_back + ry * LINE, two, img->pix + sy * w, w, xh, q0, q1, odd, sil);
    }
}

void vid_blit2(int x, int y, const DoomoImage *img, uint32_t sil)
{
    vid_blit2_arm(x, y, img, sil);
}

/* (S2-5) Any other scale (2..4, flipped or not) in the group: vid_blit_c's method and pixels (video.iwram.c), in
 * ARM -O2. A source row is expanded ONCE into a pair-aligned line (scale columns a pixel, flipped, silhouette colour
 * applied, 0 outside the clip), and that line is stored on each of the `scale` rows it covers. When the line is built
 * its words (two VRAM halfwords each) are sorted once into runs of four opaque pixels, which the rows store as plain
 * word copies with no read of the page, and the other non-empty words, which are merged halfword by halfword exactly
 * as vid_blit_c does (an opaque pair stored, a half-transparent one read-modify-written); empty words are skipped.
 * The cutscenes' scale-3 demons and eggs, the weapons wing's scale-3 weapon plans. */
static inline __attribute__((always_inline)) void put_pair(volatile uint16_t *p, uint32_t v)
{
    if (!v) return;
    if ((v & 0xFFu) && (v >> 8)) *p = (uint16_t)v;
    else if (v & 0xFFu) *p = (uint16_t)((*p & 0xFF00u) | v);
    else *p = (uint16_t)((*p & 0x00FFu) | (v & 0xFF00u));
}

/* (a row's first and last halfword: one copy of put_pair for both, for the group's room) */
BLIT2_ARM_S __attribute__((noinline)) void vid_edge_pair(volatile uint16_t *p, uint32_t v) { put_pair(p, v); }

#define FULL4(v) (!(((v) - 0x01010101u) & ~(v) & 0x80808080u))     /* no zero byte: four opaque pixels */

BLIT2_ARM void vid_blitn_arm(int x, int y, const DoomoImage *img, int scale, int flags, uint32_t color)
{
    const int iw = img->w, w = iw * scale, h = img->h * scale;
    const int flip = flags & IMG_FLIPX, sil = flags & IMG_SILHOUETTE;
    /* v / scale, as vid_blit_c's 65536 / scale + 1 (no division: the group calls nothing outside itself) */
    const uint32_t inv = scale == 1 ? 65537u : scale == 2 ? 32769u : scale == 3 ? 21846u : 16385u;
    int x0 = x, x1 = x + w, y0 = y, y1 = y + h, yy, xa, xb, n, last = -1, lead, mw, nops = 0;
    uint32_t line32[(SCREEN_W + 8) / 4 + 1];
    uint8_t op_s[(SCREEN_W + 8) / 4], op_n[(SCREEN_W + 8) / 4];   /* a run of op_n full words at op_s, or 0: one mixed */
    uint8_t *line;
    const uint16_t *l;
    const uint32_t *lw;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (y1 > SCREEN_H) y1 = SCREEN_H;
    if (x0 >= x1 || y0 >= y1) return;
    xa = x0 & ~1;
    xb = (x1 + 1) & ~1;
    n = (xb - xa) >> 1;
    lead = (xa >> 1) & 1;                       /* a first halfword on its own, so the words land on word addresses */
    line = (uint8_t *)line32 + (lead ? 2 : 0);  /* ... in the line too: halfword `lead` of the line is word aligned */
    l = (const uint16_t *)(void *)line;
    lw = (const uint32_t *)(const void *)(l + lead);
    mw = (n - lead) >> 1;                       /* whole words after the lead halfword; then maybe one tail halfword */
    line[0] = 0;                                /* the clipped half of an edge pair stays transparent */
    line[xb - xa - 1] = 0;
    for (yy = y0; yy < y1; yy++) {
        volatile uint16_t *p = (volatile uint16_t *)gba_back + yy * LINE + (xa >> 1);
        volatile uint32_t *pw = (volatile uint32_t *)(void *)(p + lead);
        int sy = (int)(((uint32_t)(yy - y) * inv) >> 16), i;
        if (sy != last) {
            const uint8_t *src = img->pix + sy * iw;
            int d = x0 - x, j = (int)(((uint32_t)d * inv) >> 16);
            int ph = d - j * scale, cnt = x1 - x0, step = 1, run;
            uint8_t *o = line + (x0 - xa);
            uint32_t v;
            if (flip) { j = iw - 1 - j; step = -1; }
            last = sy;
            /* the first source pixel (maybe cut by the clip), the whole ones, the last (maybe cut) */
            run = scale - ph;
            if (run > cnt) run = cnt;
            v = src[j];
            if (sil && v) v = color;
            j += step;
            cnt -= run;
            do *o++ = (uint8_t)v; while (--run);
            if (scale == 3) {
                for (; cnt >= 3; cnt -= 3, j += step, o += 3) {
                    v = src[j];
                    if (sil && v) v = color;
                    o[0] = (uint8_t)v; o[1] = (uint8_t)v; o[2] = (uint8_t)v;
                }
            } else if (scale == 2) {
                for (; cnt >= 2; cnt -= 2, j += step, o += 2) {
                    v = src[j];
                    if (sil && v) v = color;
                    o[0] = (uint8_t)v; o[1] = (uint8_t)v;
                }
            } else if (scale == 1) {                    /* (S2-4d) a flipped scale-1 image: the dream's mirror */
                for (; cnt > 0; cnt--, j += step) {
                    v = src[j];
                    if (sil && v) v = color;
                    *o++ = (uint8_t)v;
                }
            } else {
                for (; cnt >= 4; cnt -= 4, j += step, o += 4) {
                    v = src[j];
                    if (sil && v) v = color;
                    o[0] = (uint8_t)v; o[1] = (uint8_t)v; o[2] = (uint8_t)v; o[3] = (uint8_t)v;
                }
            }
            if (cnt > 0) {
                v = src[j];
                if (sil && v) v = color;
                do *o++ = (uint8_t)v; while (--cnt);
            }
            /* the line's words as runs of full words and single mixed ones */
            nops = 0;
            for (i = 0; i < mw;) {
                uint32_t u = lw[i];
                if (!u) { i++; continue; }
                op_s[nops] = (uint8_t)i;
                if (FULL4(u)) {
                    int s0 = i;
                    while (++i < mw && FULL4(lw[i])) {}
                    op_n[nops++] = (uint8_t)(i - s0);
                } else {
                    op_n[nops++] = 0;
                    i++;
                }
            }
        }
        if (lead) vid_edge_pair(p, l[0]);
        for (i = 0; i < nops; i++) {
            int s0 = op_s[i], c = op_n[i];
            if (c) {
                const uint32_t *a = lw + s0;
                volatile uint32_t *b = pw + s0;
                for (; c >= 4; c -= 4, a += 4, b += 4) { b[0] = a[0]; b[1] = a[1]; b[2] = a[2]; b[3] = a[3]; }
                for (; c > 0; c--) *b++ = *a++;
            } else {
                uint32_t u = lw[s0];
                put_pair((volatile uint16_t *)(pw + s0), u & 0xFFFFu);
                put_pair((volatile uint16_t *)(pw + s0) + 1, u >> 16);
            }
        }
        if (lead + 2 * mw < n) vid_edge_pair(p + n - 1, l[n - 1]);
    }
}

void vid_blitn(int x, int y, const DoomoImage *img, int scale, int flags, uint32_t color)
{
    vid_blitn_arm(x, y, img, scale, flags, color);
}

/* (SP6) plat_checker in the UI group: the same clipping and parity as plat_checker_m4 (video.iwram.c), but a row's
 * pixels (every other one, all in the same byte of their halfwords) are merged a word at a time, two halfwords per
 * read-modify-write: the concert's light beams, the LED wall's sheen and the seats are hundreds of such rows. */
static inline __attribute__((always_inline)) void checker_body(int x, int y, int w, int h, uint32_t color)
{
    int x1 = x + w, y1 = y + h, yy, par;
    if (w <= 0 || h <= 0) return;
    if (!color) color = 1u;                          /* PAL_BLACK, as plat_checker_m4 */
    par = (x + y) & 1;                               /* drawn: ((px + py) & 1) == par */
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (y1 > SCREEN_H) y1 = SCREEN_H;
    if (x >= x1 || y >= y1) return;
    for (yy = y; yy < y1; yy++) {
        int px = x + (((x + yy) & 1) != par), n;
        volatile uint16_t *p;
        uint32_t keep, put;
        if (px >= x1) continue;
        n = (x1 - px + 1) >> 1;                      /* halfwords holding a drawn pixel */
        p = (volatile uint16_t *)gba_back + yy * LINE + (px >> 1);
        if (px & 1) { keep = 0x00FF00FFu; put = color << 8 | color << 24; }
        else        { keep = 0xFF00FF00u; put = color | color << 16; }
        if (((uintptr_t)p & 2) && n) { *p = (uint16_t)((*p & keep) | put); p++; n--; }
        /* (S2-4b) 8 words (16 pixels) a time with ldm / stm: the one-word loop costs ~13.8 cycles a word on the
         * 16-bit VRAM bus (a read, two ALU ops, a write and the loop), this ~6.8: the full-screen flash 7.9 -> ~4 ms.
         * ldm and stm give the same register the same word of the eight, so the order the compiler picks is free. */
        if (n >= 16) {
            volatile uint32_t *q = (volatile uint32_t *)p;
            for (; n >= 16; n -= 16, p += 16) {
                register uint32_t a0 __asm__("r3"), a1 __asm__("r4"), a2 __asm__("r5"), a3 __asm__("r6"),
                                  a4 __asm__("r7"), a5 __asm__("r8"), a6 __asm__("r9"), a7 __asm__("r10");
                __asm__ volatile(
                    "ldmia %[q], {r3-r10}\n\t"
                    "and r3, r3, %[k]\n\torr r3, r3, %[p]\n\t"
                    "and r4, r4, %[k]\n\torr r4, r4, %[p]\n\t"
                    "and r5, r5, %[k]\n\torr r5, r5, %[p]\n\t"
                    "and r6, r6, %[k]\n\torr r6, r6, %[p]\n\t"
                    "and r7, r7, %[k]\n\torr r7, r7, %[p]\n\t"
                    "and r8, r8, %[k]\n\torr r8, r8, %[p]\n\t"
                    "and r9, r9, %[k]\n\torr r9, r9, %[p]\n\t"
                    "and r10, r10, %[k]\n\torr r10, r10, %[p]\n\t"
                    "stmia %[q], {r3-r10}"
                    : "=&r"(a0), "=&r"(a1), "=&r"(a2), "=&r"(a3), "=&r"(a4), "=&r"(a5), "=&r"(a6), "=&r"(a7)
                    : [q] "r"(q), [k] "r"(keep), [p] "r"(put)
                    : "memory");
                q += 8;
            }
        }
        for (; n >= 2; n -= 2, p += 2) {
            volatile uint32_t *q = (volatile uint32_t *)p;
            *q = (*q & keep) | put;
        }
        if (n) *p = (uint16_t)((*p & keep) | put);
    }
}

BLIT2_ARM void vid_checker_ui(int x, int y, int w, int h, uint32_t color)
{
    checker_body(x, y, w, h, color);
}

#ifndef DOOMO_HOOF_SLICE          /* (no concerts there: the beams, the words and the masks leave the group's room to it) */
/* (SP6) plat_beam (plat_ext.h): the concert's light beam, every 3-row band in one ARM call instead of one
 * plat_checker call (and its THUMB set-up) per band: f steps by q (+1 when the remainder r carries over dy), the
 * centre and half width are the core's ax + dx * f / 256 and hw0 + dhw * f / 256, a band starts one pixel later
 * when (x0 + y) is odd, exactly concert_gfx.c's beam() + cspan(). (S2-4d landing: each band is an ARM-to-ARM call of
 * vid_checker_ui instead of a second inlined copy of the checker loop: ~560 B of the group for one call a band, so
 * the fair's ldm / stm checker and the dreams' loops both fit the slot.) */
void vid_checker_rows(uint8_t *row, int x0, int x1, int rows, uint32_t color) __attribute__((target("arm")));

BLIT2_ARM_S void vid_beam_ui(int ax, int ay, int ty, int dx, int hw0, int dhw, int dy, int q, int r, uint32_t color,
                            int ylo, int yhi)
{
    int y, f = 0, rem = 0;
    for (y = ay; y < ty; y += 3) {
        if (y + 3 > ylo && y < yhi) {
            int cx = ax + dx * f / 256, hw = hw0 + dhw * f / 256, x0 = cx - hw, x1 = cx + hw + 1;
            if ((x0 + y) & 1) x0++;
            /* (G2-CO) only the band's rows in [ylo, yhi). The checker's parity is the band's first row's (concert_gfx.c
             * beam()): a cut that starts on the band's odd row draws that row alone one pixel in; the rows after it
             * start on an even row again, so one call keeps the parity. */
            int lo = y < ylo ? ylo : y, hi = y + 3 > yhi ? yhi : y + 3;
            if (lo < hi && ((lo - y) & 1)) { vid_checker_ui(x0 + 1, lo, x1 - x0 - 1, 1, color); lo++; }
            if (lo >= hi) { }
            else if (x0 >= 0 && x1 <= SCREEN_W && x1 - x0 <= 33)        /* (the beams stay on the screen's rows) */
                vid_checker_rows((uint8_t *)gba_back + lo * SCREEN_W, x0, x1, hi - lo, color);
            else vid_checker_ui(x0, lo, x1 - x0, hi - lo, color);
        }
        f += q;
        rem += r;
        if (rem >= dy) { rem -= dy; f++; }
    }
}

/* (G2-CO) plat_beam_rows (plat_ext.h): the same bands, only their rows in [y0, y1) */
int plat_beam_rows(int ax, int ay, int tx, int ty, int hw0, int hw1, uint8_t color, int y0, int y1)
{
    int dy = ty - ay, q;
    if (gba_nodraw || iwram_ovl_current() != OVL_UI) return 0;   /* the core draws the bands (plat_checker) */
    if (dy <= 0) return 1;
    q = 768 / dy;
    vid_beam_ui(ax, ay, ty, tx - ax, hw0, hw1 - hw0, dy, q, 768 - q * dy, color ? color : 1u, y0 < 0 ? 0 : y0,
                y1 > SCREEN_H ? SCREEN_H : y1);
    return 1;
}

int plat_beam(int ax, int ay, int tx, int ty, int hw0, int hw1, uint8_t color)
{
    return plat_beam_rows(ax, ay, tx, ty, hw0, hw1, color, 0, SCREEN_H);
}

/* plat_word_rows, plat_mask_rows (plat_ext.h): blit2_rows.s */
void vid_wordrows(uint32_t *page, const uint8_t *head, const uint32_t *px, int rows) __attribute__((target("arm")));
void vid_maskrows(uint32_t *page, const uint16_t *mask, int rows, int shift, uint32_t color4) __attribute__((target("arm")));

int plat_word_rows(int x, int y, const uint8_t *head, const uint32_t *px, int rows)
{
    if (gba_nodraw == 1) return 1;
    if (gba_nodraw || iwram_ovl_current() != OVL_UI || (x & 3) || x < 0 || y < 0 || rows <= 0 || y + rows > SCREEN_H)
        return 0;
    vid_wordrows((uint32_t *)(void *)((uint8_t *)gba_back + y * SCREEN_W + x), head, px, rows);
    return 1;
}

int plat_mask_rows(int x, int y, const uint16_t *mask, int rows, uint8_t color)
{
    if (gba_nodraw == 1) return 1;
    if (gba_nodraw || iwram_ovl_current() != OVL_UI || x < 0 || x + 16 > SCREEN_W || y < 0 || rows <= 0 ||
        y + rows > SCREEN_H)
        return 0;
    vid_maskrows((uint32_t *)(void *)((uint8_t *)gba_back + y * SCREEN_W + (x & ~3)), mask, rows, x & 3,
                 color * 0x01010101u);
    return 1;
}
#endif

/* plat_row_copies (plat_ext.h): one DMA a row on a plain page. */
int plat_row_copies(int y, int h, const uint32_t *line)
{
    int i, y1 = y + h;
    if (gba_nodraw == 1) return 1;
    if (gba_nodraw || y < 0 || y1 > SCREEN_H) return 0;
    for (i = y; i < y1; i++) dma3_copy32((uint8_t *)gba_back + i * SCREEN_W, line, SCREEN_W / 4);
    return 1;
}

/* (S2-4d) plat_tile_rows (plat_ext.h): the dream floor's rows. The row's 240 pixels are made once on the stack
 * (IWRAM: it takes byte stores) and copied to each of its rows with one DMA; the core drew one rect per tile and
 * row band (~114 calls and ~500 masked rows a frame). ROM code: the UI group has no room left (its slot is the
 * 3D group's, shared with S2-9's weld slices), and the copies are DMA anyway. */
int plat_tile_rows(int y, int h, int x0, int tw, uint8_t ca, uint8_t cb)
{
    uint32_t line[SCREEN_W / 4];
    uint8_t *b = (uint8_t *)line;
    int x, k, i, y1 = y + h;
    if (x0 > 0 || tw < 1) return 0;                 /* (the pixels left of x0 would be drawn: the core's rects) */
    if (gba_nodraw == 1 || h <= 0 || y >= SCREEN_H || y1 <= 0) return 1;
    if (gba_nodraw == GBA_NODRAW_CANVAS) return 0;  /* a tile frame: the rects go to the canvas */
    if (y < 0) y = 0;
    if (y1 > SCREEN_H) y1 = SCREEN_H;
    if (gba_nodraw) {                               /* the slow paths, as one rect over the rows */
        int r;
        pn_op = PN_OP_RECT;
        r = vid_route(0, y, SCREEN_W, y1);
        pn_op = PN_OP_OTHER;
        if (r != 1) return r == 0;
    }
    if (!ca) ca = PAL_BLACK;
    if (!cb) cb = PAL_BLACK;
    for (x = x0, k = 0; x < SCREEN_W; x += tw, k++) {
        int e = x + tw > SCREEN_W ? SCREEN_W : x + tw;
        uint8_t c = (k & 1) ? cb : ca;
        for (i = x < 0 ? 0 : x; i < e; i++) b[i] = c;
    }
    for (; y < y1; y++) dma3_copy32((uint8_t *)gba_back + y * SCREEN_W, line, SCREEN_W / 4);
    return 1;
}

/* (S2-4d) plat_text_outline's outline pass (video.c vid_text_dil, its glyph_dilate and glyph_dil) for a line that is
 * on the screen whole (no newline; the caller checks), as ARM code of the UI group: the dream's vignette name and
 * journal badge, its Zzz. The same masks and stores, from IWRAM instead of THUMB from ROM (an outlined glyph was
 * ~0.15 ms of a frame). */
BLIT2_ARM_S void vid_text_dil_ui(int x, int y, const char *s, uint32_t color)
{
    const uint32_t c4 = color * 0x01010101u;
    for (; *s; s++, x += FONT_ADVANCE) {
        unsigned ch = (unsigned char)*s;
        const uint16_t *g;
        volatile uint32_t *w;
        int r, sh = (x - 1) & 3;
        if (ch < FONT_FIRST || ch > FONT_LAST || ch == ' ') continue;
        g = gba_glyph_dilated[ch - FONT_FIRST];
        w = (volatile uint32_t *)(void *)((uint8_t *)gba_back + (y - 1) * SCREEN_W + ((x - 1) & ~3));
        for (r = 0; r < 11; r++, w += SCREEN_W / 4) {
            uint32_t m = (uint32_t)g[r] << sh, k;
            if (!m) continue;
            k = gba_nibmask[m & 15];
            if (k) w[0] = (w[0] & ~k) | (c4 & k);
            k = gba_nibmask[(m >> 4) & 15];
            if (k) w[1] = (w[1] & ~k) | (c4 & k);
            k = gba_nibmask[m >> 8];
            if (k) w[2] = (w[2] & ~k) | (c4 & k);
        }
    }
}

int plat_ui_loops(void)
{
    if (gba_nodraw == 1) return 0;                      /* a skipped tick: nothing is drawn */
    /* (S2-5) scenes may ask mid-frame (before a scaled image): never under a tile frame, whose canvas calls
     * (cv_blit, cv_text...) are code of the 2D group and run until the frame ends */
    if (gba_nodraw == GBA_NODRAW_CANVAS) return 0;
    iwram_ovl_use(OVL_UI);
    return 1;
}
