/* saturn/src/plat_saturn.c - the Saturn platform's 2D drawing, frame hooks and misc (docs/SATURN.md section 4).
 *
 * The 2D calls draw exactly as the native platform does (core/native/plat_native.c, the reference every port is
 * compared with), into the same kind of frame (nat_fb, 8bpp, 320x240) that sat_fb_present() shows on the VDP2.
 * The optional speed hooks (held frame, strips, bands, panels, kept backdrops) answer "cannot" for now, so the core
 * redraws every frame in full: correct, and the place to win speed later (S9).
 * Saves (S8) and sound (S7) are placeholders that fail cleanly or stay silent. */
#include <string.h>
#include <jo/jo.h>
#include "sat.h"
#include "native.h"
#include "doomo/plat_ext.h"
#include "doomo/save.h"

uint8_t nat_fb[NAT_MAX_W * NAT_MAX_H] __attribute__((aligned(4)));
int nat_w = SAT_W, nat_h = SAT_H;
uint32_t nat_calls[NC_N];
int nat_clip_on, nat_clipbox[4], nat_clip_viol;

#ifdef SAT_SHOW_FPS
unsigned sat_rc_n[5], sat_rc_px[5];           /* (test build) calls and pixels a second: rect, shade, checker, line, clear */
#define RC_COUNT(k, px) (sat_rc_n[k]++, sat_rc_px[k] += (unsigned)(px))
#else
#define RC_COUNT(k, px) ((void)0)
#endif

static uint32_t ticks;

/* ---- display ------------------------------------------------------------ */
int plat_screen_w(void) { return SAT_W; }
int plat_screen_h(void) { return SAT_H; }

#ifdef SAT_SHOW_FPS
static unsigned pf_out_vb, pf_end_vb;              /* VBLANKs from plat_end_frame to plat_begin_frame */
#endif

void plat_begin_frame(void) {
    sat_fb_present_wait();
    sat_ground_begin_frame();
    SAT_PROF_END;                                   /* the present: from plat_end_frame to here */
#ifdef SAT_SHOW_FPS
    pf_out_vb += jo_core_get_vblank_count() - pf_end_vb;
#endif
    sat_postfx_begin();
}
#ifdef SAT_SHOW_FPS
/* a test build only (make SAT_FPS=1): the frames drawn per second (counted against the VBLANKs, so the emulator's own
 * speed does not count) in the top left corner, and under it the milliseconds a frame spent in each kind of drawing
 * (the SH-2's free running timer, 32 clocks a tick; a stretch is charged to the innermost kind running) */
static uint32_t pf_acc[PF_N], pf_ms10[PF_N], pf_out10;

#ifndef SAT_NO_PROF
static uint8_t pf_stack[8], pf_sp;
static unsigned pf_mark;

static void pf_charge(void)
{
    unsigned t = (unsigned)jo_time_get_frc();
    pf_acc[pf_stack[pf_sp]] += (uint16_t)(t - pf_mark);
    pf_mark = t;
}
void sat_prof_push(int kind) { pf_charge(); if (pf_sp < 7) pf_stack[++pf_sp] = (uint8_t)kind; }
void sat_prof_pop(void) { pf_charge(); if (pf_sp) pf_sp--; }
#endif

static void fps_meter(void)
{
    static unsigned last_vb, frames, shown;
    static const char *const nm[PF_N] = { "gm", "im", "rc", "tx", "pr", "3d", "ow", "og", "os", "ob", "ot", "jo" };
    unsigned vb = jo_core_get_vblank_count();
    char buf[96];
    int k, n;
    frames++;
    if (vb - last_vb >= 60) {
        shown = frames * 60u * 10u / (vb - last_vb);
        pf_out10 = pf_out_vb * 10000u / 60u / frames;  /* 0.1 ms */
        pf_out_vb = 0;
        for (k = 0; k < PF_N; k++) {               /* 1 tick = 32 / 26.85 MHz = 1.19 us */
            pf_ms10[k] = pf_acc[k] * 119u / 10000u / frames;
            pf_acc[k] = 0;
        }
        frames = 0;
        last_vb = vb;
    }
#ifdef SAT_SCRIPT_FILE
    {
        extern int sat_script_line;
        jo_sprintf(buf, "%u.%u fps  out %u.%u  ln %d", shown / 10u, shown % 10u, (unsigned)pf_out10 / 10u,
                   (unsigned)pf_out10 % 10u, sat_script_line);
    }
#else
    jo_sprintf(buf, "%u.%u fps  out %u.%u", shown / 10u, shown % 10u, (unsigned)pf_out10 / 10u, (unsigned)pf_out10 % 10u);
#endif
    {
        extern unsigned sat_audio_channels_on(void);
        static uint32_t d0, dr0, dps, drps;
        uint32_t d, dr;
        sat_art_stats(&d, &dr);
        if (frames == 0) { dps = d - d0; drps = dr - dr0; d0 = d; dr0 = dr; }   /* (a second's art decodes, drops) */
        {
            extern void sat_ow_split_stats(unsigned *, unsigned *, unsigned *, unsigned *);
            unsigned sl, pc, ck, bad;
            sat_ow_split_stats(&sl, &pc, &ck, &bad);
            extern unsigned sat_music_mt(void);
            static unsigned mt0, mtps;
            if (frames == 0) { mtps = sat_music_mt() - mt0; mt0 = sat_music_mt(); }
            jo_sprintf(buf + strlen(buf), "  snd %x  art %u/%u  mt %u", sat_audio_channels_on(), (unsigned)dps,
                       (unsigned)drps, mtps);
            plat_text_outline(2, 26, buf, PAL_WHITE, PAL_BLACK);
            jo_sprintf(buf, "slave %u.%u  master %u.%u (%u%%)  check %u/%u", sl / 10u, sl % 10u, (ck >> 16) / 10u,
                       (ck >> 16) % 10u, pc, bad, ck & 0xFFFFu);
#ifdef SAT_SPLIT_CHECK
            {
                extern unsigned sat_room_checks, sat_room_bad;
                jo_sprintf(buf + strlen(buf), "  room %u/%u", sat_room_bad, sat_room_checks);
            }
#endif
            plat_text_outline(2, 56, buf, PAL_WHITE, PAL_BLACK);
            {
                static unsigned n[4], px[4];
                int q;
                if (frames == 0) for (q = 0; q < 4; q++) { n[q] = sat_rc_n[q]; px[q] = sat_rc_px[q]; sat_rc_n[q] = sat_rc_px[q] = 0; }
                jo_sprintf(buf, "rect %u/%uk shade %u/%uk chk %u/%uk line %u/%u (a s)", n[0], px[0] / 1000u, n[1],
                           px[1] / 1000u, n[2], px[2] / 1000u, n[3], px[3]);
                plat_text_outline(2, 66, buf, PAL_WHITE, PAL_BLACK);
            }
            buf[0] = 0;
        }
    }
    for (n = 0, k = 0; k < PF_N; k++) {
        n += jo_sprintf(buf + n, "%s%u.%u ", nm[k], (unsigned)pf_ms10[k] / 10u, (unsigned)pf_ms10[k] % 10u);
        if (k == 5 || k == PF_N - 1) {
            plat_text_outline(2, k == 5 ? 36 : 46, buf, PAL_WHITE, PAL_BLACK);
            n = 0;
        }
    }
}
#else
static void fps_meter(void) {}
#endif

void plat_end_frame(void)
{
    fps_meter();
#ifdef SAT_SHOW_FPS
    pf_end_vb = jo_core_get_vblank_count();
#endif
    SAT_PROF(PF_PRES);
    sat_fb_present();
    sat_ground_present();
    sat_postfx_apply();
    ticks++;
}

void plat_clip(int x0, int y0, int x1, int y1)
{
    nat_clip_on = 1;
    nat_clipbox[0] = x0; nat_clipbox[1] = y0; nat_clipbox[2] = x1; nat_clipbox[3] = y1;
}
void plat_clip_end(void) { nat_clip_on = 0; }

static void plat_clear_body(uint8_t color)
{
    memset(nat_fb, color, (size_t)(nat_w * nat_h));
}
void plat_clear(uint8_t color)
{
    SAT_PROF(PF_RECT);
    plat_clear_body(color);
    SAT_PROF_END;
}

static int clip(int *x, int *y, int *w, int *h)
{
    int x0 = 0, y0 = 0, x1 = nat_w, y1 = nat_h;
    if (nat_clip_on) {
        x0 = DOOMO_MAX(x0, nat_clipbox[0]); y0 = DOOMO_MAX(y0, nat_clipbox[1]);
        x1 = DOOMO_MIN(x1, nat_clipbox[2]); y1 = DOOMO_MIN(y1, nat_clipbox[3]);
    }
    if (*x < x0) { *w -= x0 - *x; *x = x0; }
    if (*y < y0) { *h -= y0 - *y; *y = y0; }
    if (*x + *w > x1) *w = x1 - *x;
    if (*y + *h > y1) *h = y1 - *y;
    return *w > 0 && *h > 0;
}

static void cpx(int x, int y, uint8_t c)
{
    if (nat_clip_on && (x < nat_clipbox[0] || x >= nat_clipbox[2] || y < nat_clipbox[1] || y >= nat_clipbox[3])) return;
    nat_px(x, y, c);
}

/* Rows filled in place: the screens draw many narrow rects (a concert's curtain: about 1,150 a frame), where a memset
 * call a row cost more than its pixels. Words between the row's ends. */
typedef uint32_t __attribute__((may_alias)) rect_u32;
static void plat_rect_body(int x, int y, int w, int h, uint8_t color)
{
    int j;
    uint8_t *row;
    RC_COUNT(0, w > 0 && h > 0 ? w * h : 0);
    if (!clip(&x, &y, &w, &h)) return;
    row = &nat_fb[y * nat_w + x];
    if (w <= 8) {                                    /* narrow: plain stores */
        for (j = 0; j < h; j++, row += nat_w) {
            int i;
            for (i = 0; i < w; i++) row[i] = color;
        }
        return;
    }
    {
        uint32_t c4 = color * 0x01010101u;
        for (j = 0; j < h; j++, row += nat_w) {
            uint8_t *p = row, *e = row + w;
            while ((uintptr_t)p & 3) *p++ = color;
            for (; p + 16 <= e; p += 16) {
                rect_u32 *q = (rect_u32 *)(void *)p;
                q[0] = c4; q[1] = c4; q[2] = c4; q[3] = c4;
            }
            for (; p + 4 <= e; p += 4) *(rect_u32 *)(void *)p = c4;
            while (p < e) *p++ = color;
        }
    }
}
void plat_rect(int x, int y, int w, int h, uint8_t color)
{
    /* the rooms draw about 5,000 rects a frame, most of them a pixel or a 2-pixel column: those go straight in */
    if (w <= 2 && !nat_clip_on && (unsigned)x <= (unsigned)(nat_w - 2) && (unsigned)y < (unsigned)nat_h &&
        h > 0 && y + h <= nat_h && w > 0) {
        uint8_t *p = &nat_fb[y * nat_w + x];
        RC_COUNT(0, w * h);
        if (w == 1) for (; h; h--, p += nat_w) *p = color;
        else for (; h; h--, p += nat_w) { p[0] = color; p[1] = color; }
        return;
    }
    SAT_PROF(PF_RECT);
    plat_rect_body(x, y, w, h, color);
    SAT_PROF_END;
}

/* p[0..n-1] = map[p[...]], four pixels a word where the row allows (the byte order does not matter) */
typedef uint32_t __attribute__((may_alias)) sat_u32;
static void map_row(uint8_t *p, int n, const uint8_t *map)
{
    uint8_t *e = p + n;
    while (p < e && ((uintptr_t)p & 3)) { *p = map[*p]; p++; }
    for (; p + 4 <= e; p += 4) {
        uint32_t w = *(sat_u32 *)(void *)p;
        *(sat_u32 *)(void *)p = (uint32_t)map[w & 255] | (uint32_t)map[(w >> 8) & 255] << 8 |
                                (uint32_t)map[(w >> 16) & 255] << 16 | (uint32_t)map[w >> 24] << 24;
    }
    while (p < e) { *p = map[*p]; p++; }
}

static void plat_shade_rect_body(int x, int y, int w, int h, int level)
{
    int i, j;
    const uint8_t *map;
    level = DOOMO_CLAMP(level, 0, DOOMO_LIGHT_LEVELS - 1);
    map = doomo_colormap[level];
    RC_COUNT(1, w > 0 && h > 0 ? w * h : 0);
    if (!clip(&x, &y, &w, &h)) return;
    if (!sat_ground_used()) {                       /* (no ground under the frame: a 0 stays map[0], as below) */
        for (j = 0; j < h; j++) map_row(&nat_fb[(y + j) * nat_w + x], w, map);
        return;
    }
    for (j = 0; j < h; j++) {
        uint8_t *p = &nat_fb[(y + j) * nat_w + x];
        for (i = 0; i < w; i++) {
            uint8_t c = p[i];
            if (!c) c = sat_ground_under(&p[i]);      /* over the town's see-through ground (ground.c) */
            p[i] = map[c];
        }
    }
}
void plat_shade_rect(int x, int y, int w, int h, int level)
{
    SAT_PROF(PF_RECT);
    plat_shade_rect_body(x, y, w, h, level);
    SAT_PROF_END;
}

static void plat_checker_body(int x, int y, int w, int h, uint8_t color)
{
    int i, j, x0 = x, y0 = y;
    RC_COUNT(2, w > 0 && h > 0 ? w * h : 0);
    if (!clip(&x, &y, &w, &h)) return;
    for (j = 0; j < h; j++) {
        uint8_t *p = &nat_fb[(y + j) * nat_w];
        for (i = x + (((x - x0) + (y + j - y0)) & 1); i < x + w; i += 2) p[i] = color;
    }
}

void plat_checker(int x, int y, int w, int h, uint8_t color)
{
    SAT_PROF(PF_RECT);
    plat_checker_body(x, y, w, h, color);
    SAT_PROF_END;
}

static void plat_line_body(int x0, int y0, int x1, int y1, uint8_t color)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, n = 0;
    RC_COUNT(3, dx - dy);
    for (;;) {
        cpx(x0, y0, color);
        if ((x0 == x1 && y0 == y1) || ++n > 4096) break;
        {
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
}
void plat_line(int x0, int y0, int x1, int y1, uint8_t color)
{
    SAT_PROF(PF_RECT);
    plat_line_body(x0, y0, x1, y1, color);
    SAT_PROF_END;
}

/* the clip window as x0 <= x < x1, y0 <= y < y1 */
static void clip_box(int *x0, int *y0, int *x1, int *y1)
{
    *x0 = 0; *y0 = 0; *x1 = nat_w; *y1 = nat_h;
    if (nat_clip_on) {
        *x0 = DOOMO_MAX(*x0, nat_clipbox[0]); *y0 = DOOMO_MAX(*y0, nat_clipbox[1]);
        *x1 = DOOMO_MIN(*x1, nat_clipbox[2]); *y1 = DOOMO_MIN(*y1, nat_clipbox[3]);
    }
}

/* one glyph mask: `cols` columns of up to 16 rows (bit r = row r), drawn at (x, y): straight into the frame when it
 * is all inside the clip window (the usual case), else pixel by pixel */
static void glyph(int x, int y, const uint16_t *bits, int cols, int rows, uint8_t color,
                  int bx0, int by0, int bx1, int by1)
{
    int col, row;
    if (x >= bx1 || y >= by1 || x + cols <= bx0 || y + rows <= by0) return;
    if (x >= bx0 && y >= by0 && x + cols <= bx1 && y + rows <= by1) {
        uint8_t *p = &nat_fb[y * nat_w + x];
        for (col = 0; col < cols; col++, p++) {
            unsigned b = bits[col];
            uint8_t *q = p;
            for (; b; b >>= 1, q += nat_w)
                if (b & 1) *q = color;
        }
        return;
    }
    for (col = 0; col < cols; col++)
        for (row = 0; row < rows; row++)
            if ((bits[col] >> row) & 1) {
                int px = x + col, py = y + row;
                if (px >= bx0 && px < bx1 && py >= by0 && py < by1) nat_fb[py * nat_w + px] = color;
            }
}

static void plat_text_body(int x, int y, const char *s, uint8_t color)
{
    int cx = x, bx0, by0, bx1, by1, col;
    uint16_t bits[5];
    if (!s) return;                       /* bytes as given: the core translated them */
    clip_box(&bx0, &by0, &bx1, &by1);
    for (; *s; s++) {
        unsigned ch = (unsigned char)*s;
        if (ch == '\n') { cx = x; y += FONT_LINE; continue; }
        if (ch < FONT_FIRST || ch > FONT_LAST) ch = '?';
        for (col = 0; col < 5; col++) bits[col] = doomo_font[ch - FONT_FIRST][col];
        glyph(cx, y, bits, 5, 8, color, bx0, by0, bx1, by1);
        cx += FONT_ADVANCE;
    }
}

/* The core's plat_text_outline (ui.c) draws the string 10 times: the 8 neighbours and (1, 2) in the outline colour,
 * then the text. The Saturn draws the same pixels in 2 passes: each glyph's outline mask (the union of those 9
 * offsets, made once per glyph) for the whole string, then the text. */
static uint16_t outline_mask[FONT_LAST - FONT_FIRST + 1][7];
static uint8_t outline_ready;

void plat_text_outline(int x, int y, const char *s, uint8_t color, uint8_t outline)
{
    int cx = x, cy = y, bx0, by0, bx1, by1;
    const char *t;
    if (!s) return;
    SAT_PROF(PF_TEXT);
    if (!outline_ready) {
        int g, col;
        static const int8_t off[9][2] = { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 },
                                          { -1, 1 }, { 0, 1 }, { 1, 1 }, { 1, 2 } };
        for (g = 0; g <= FONT_LAST - FONT_FIRST; g++)
            for (col = 0; col < 5; col++) {
                int k;
                for (k = 0; k < 9; k++)       /* mask column 0 is the glyph's column -1, row 0 its row -1 */
                    outline_mask[g][col + 1 + off[k][0]] |= (uint16_t)(doomo_font[g][col] << (1 + off[k][1]));
            }
        outline_ready = 1;
    }
    clip_box(&bx0, &by0, &bx1, &by1);
    for (t = s; *t; t++) {
        unsigned ch = (unsigned char)*t;
        if (ch == '\n') { cx = x; cy += FONT_LINE; continue; }
        if (ch < FONT_FIRST || ch > FONT_LAST) ch = '?';
        glyph(cx - 1, cy - 1, outline_mask[ch - FONT_FIRST], 7, 11, outline, bx0, by0, bx1, by1);
        cx += FONT_ADVANCE;
    }
    SAT_PROF_END;
    plat_text(x, y, s, color);
}

void plat_text(int x, int y, const char *s, uint8_t color)
{
    SAT_PROF(PF_TEXT);
    plat_text_body(x, y, s, color);
    SAT_PROF_END;
}

/* An image drawn at (x, y), each texel a scale x scale block, clipped once: for each visible frame row its texel row,
 * for each visible column its texel (counted, not divided). mode 0 = the texels, 1 = silhouette in `color`,
 * 2 = the drop shadow (the frame pixel darkened through colormap level 5). */
static void blit(int x, int y, int w, int h, const uint8_t *pix, int scale, int flip, int mode, uint8_t color)
{
    int bx0, by0, bx1, by1, xa, xb, ya, yb, py, ix0, sub0;
    const uint8_t *shade = doomo_colormap[5];
    clip_box(&bx0, &by0, &bx1, &by1);
    xa = DOOMO_MAX(x, bx0); xb = DOOMO_MIN(x + w * scale, bx1);
    ya = DOOMO_MAX(y, by0); yb = DOOMO_MIN(y + h * scale, by1);
    if (xa >= xb || ya >= yb) return;
    ix0 = (xa - x) / scale;
    sub0 = (xa - x) - ix0 * scale;
    for (py = ya; py < yb; py++) {
        const uint8_t *row = pix + ((py - y) / scale) * w;
        uint8_t *d = &nat_fb[py * nat_w + xa], *e = &nat_fb[py * nat_w + xb];
        int ix = ix0, sub = sub0;
        if (scale == 1 && !flip) {
            const uint8_t *src = row + ix;
            if (mode == 0)      { for (; d < e; d++, src++) if (*src) *d = *src; }
            else if (mode == 1) { for (; d < e; d++, src++) if (*src) *d = color; }
            else                { for (; d < e; d++, src++) if (*src) *d = shade[*d ? *d : sat_ground_under(d)]; }
            continue;
        }
        for (; d < e; d++) {
            uint8_t c = row[flip ? w - 1 - ix : ix];
            if (c) *d = mode == 0 ? c : mode == 1 ? color : shade[*d ? *d : sat_ground_under(d)];
            if (++sub == scale) { sub = 0; ix++; }
        }
    }
}

static void plat_image_body(int x, int y, const DoomoImage *img, int scale, int flags, uint8_t color)
{
    const uint8_t *pix;
    int flip;
    if (!img || !img->pix || !img->w || !img->h) return;
    if (!(pix = sat_art_pix(img->pix))) return;     /* packed art: decoded on demand (artcache.c) */
    scale = DOOMO_CLAMP(scale, 1, 4);
    flip = (flags & IMG_FLIPX) ? 1 : 0;
    if (flags & IMG_SHADOW)                         /* soft drop shadow, a texel down-right of every opaque texel */
        blit(x + scale, y + scale, img->w, img->h, pix, scale, flip, 2, 0);
    blit(x, y, img->w, img->h, pix, scale, flip, (flags & IMG_SILHOUETTE) ? 1 : 0, color);
}

void plat_image(int x, int y, const DoomoImage *img, int scale, int flags, uint8_t color)
{
    SAT_PROF(PF_IMG);
    plat_image_body(x, y, img, scale, flags, color);
    SAT_PROF_END;
}

/* The core's weak plat_image_xform (core/src/plat_weak_fx.c) reads img->pix, which is virtual for packed art here, so
 * the Saturn has its own: the same nearest-neighbour runs, with the pixels resolved first (as the PS1 overrides it). */
static void xform_runs(int x0, int y0, int dw, int dh, const DoomoImage *img, int flip, int sil, uint8_t color)
{
    int dy, w = img->w, h = img->h, bx0, by0, bx1, by1, xa, xb;
    int32_t stepx = ((int32_t)w << 16) / dw, stepy = ((int32_t)h << 16) / dh, fx0;
    clip_box(&bx0, &by0, &bx1, &by1);
    xa = DOOMO_MAX(x0, bx0);
    xb = DOOMO_MIN(x0 + dw, bx1);
    if (xa >= xb) return;
    fx0 = (stepx >> 1) + (xa - x0) * stepx;
    for (dy = 0; dy < dh; dy++) {
        int y = y0 + dy;
        const uint8_t *row;
        uint8_t *d, *e;
        int32_t fx = fx0;
        if (y < by0 || y >= by1) continue;
        row = img->pix + (size_t)((dy * stepy) >> 16) * w;
        d = &nat_fb[y * nat_w + xa];
        e = &nat_fb[y * nat_w + xb];
        for (; d < e; d++, fx += stepx) {
            int sx = (int)(fx >> 16);
            uint8_t c = row[flip ? w - 1 - sx : sx];
            if (c) *d = sil ? color : c;
        }
    }
}

static void plat_image_xform_body(int ax, int ay, const DoomoImage *img, int sx_q8, int sy_q8, int flags, uint8_t color)
{
    int asx, asy, s, dw, dh, flip;
    DoomoImage r;
    if (!img || !img->pix || !img->w || !img->h || sx_q8 == 0 || sy_q8 <= 0) return;
    if (plat_draw_skipped()) return;
    r = *img;
    if (!(r.pix = sat_art_pix(img->pix))) return;
    flip = (flags & IMG_FLIPX) ? 1 : 0;
    if (sx_q8 < 0) flip ^= 1;
    asx = sx_q8 < 0 ? -sx_q8 : sx_q8;
    asy = sy_q8;
    s = (asx + asy + 256) / 512;
    if (s >= 1 && s <= 4 && asx == s * 256 && asy == s * 256) {
        plat_image(ax - (int)r.w * s / 2, ay - (int)r.h * s, &r, s, (flags & ~IMG_FLIPX) | (flip ? IMG_FLIPX : 0),
                   color);
        return;
    }
    dw = ((int)r.w * asx + 128) >> 8;
    dh = ((int)r.h * asy + 128) >> 8;
    if (dw <= 0 || dh <= 0) return;
    if (flags & IMG_SHADOW) xform_runs(ax - dw / 2 + 1, ay - dh + 1, dw, dh, &r, flip, 1, PAL_BLACK);
    xform_runs(ax - dw / 2, ay - dh, dw, dh, &r, flip, (flags & IMG_SILHOUETTE) ? 1 : 0, color);
}

void plat_image_xform(int ax, int ay, const DoomoImage *img, int sx_q8, int sy_q8, int flags, uint8_t color)
{
    SAT_PROF(PF_IMG);
    plat_image_xform_body(ax, ay, img, sx_q8, sy_q8, flags, color);
    SAT_PROF_END;
}

/* ---- sound: S7 (docs/SATURN.md section 8) ---------------------------------- */
/* plat_tone, plat_sample: audio_sat.c (S7a) */

/* ---- saves: save.c (S8) ---- */

/* ---- misc ------------------------------------------------------------------ */
uint32_t plat_entropy(void) { return 0x5A7u ^ (ticks * 2654435761u); }
uint32_t plat_ticks(void) { return ticks; }
const char *plat_name(void) { return "SATURN"; }

/* the last log lines, for the harness's mailbox (S2) and a debugger */
#define LOG_LINES 16
char sat_log_ring[LOG_LINES][64];
uint32_t sat_log_count, sat_stub_count;
void plat_log(const char *msg)
{
    char *d;
    int i;
    if (!msg) return;
    if (strncmp(msg, "STUB:", 5) == 0) sat_stub_count++;
    d = sat_log_ring[sat_log_count++ % LOG_LINES];
    for (i = 0; i < 63 && msg[i]; i++) d[i] = msg[i];
    d[i] = 0;
}
