/* saturn/src/plat_saturn.c - the Saturn platform's 2D drawing, frame hooks and misc (docs/SATURN.md section 4).
 *
 * The 2D calls draw exactly as the native platform does (core/native/plat_native.c, the reference every port is
 * compared with), into the same kind of frame (nat_fb, 8bpp, 320x240) that sat_fb_present() shows on the VDP2.
 * The optional speed hooks (held frame, strips, bands, panels, kept backdrops) answer "cannot" for now, so the core
 * redraws every frame in full: correct, and the place to win speed later (S9).
 * Saves (S8) and sound (S7) are placeholders that fail cleanly or stay silent. */
#include <string.h>
#include "sat.h"
#include "native.h"
#include "doomo/plat_ext.h"
#include "doomo/save.h"

uint8_t nat_fb[NAT_MAX_W * NAT_MAX_H] __attribute__((aligned(4)));
int nat_w = SAT_W, nat_h = SAT_H;
uint32_t nat_calls[NC_N];
int nat_clip_on, nat_clipbox[4], nat_clip_viol;

static uint32_t ticks;

/* ---- display ------------------------------------------------------------ */
int plat_screen_w(void) { return SAT_W; }
int plat_screen_h(void) { return SAT_H; }

void plat_begin_frame(void) { sat_postfx_begin(); }
void plat_end_frame(void)
{
    sat_fb_present();
    sat_postfx_apply();
    ticks++;
}

void plat_clip(int x0, int y0, int x1, int y1)
{
    nat_clip_on = 1;
    nat_clipbox[0] = x0; nat_clipbox[1] = y0; nat_clipbox[2] = x1; nat_clipbox[3] = y1;
}
void plat_clip_end(void) { nat_clip_on = 0; }

void plat_clear(uint8_t color)
{
    memset(nat_fb, color, (size_t)(nat_w * nat_h));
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

void plat_rect(int x, int y, int w, int h, uint8_t color)
{
    int j;
    if (clip(&x, &y, &w, &h))
        for (j = 0; j < h; j++) memset(&nat_fb[(y + j) * nat_w + x], color, (size_t)w);
}

void plat_shade_rect(int x, int y, int w, int h, int level)
{
    int i, j;
    const uint8_t *map;
    level = DOOMO_CLAMP(level, 0, DOOMO_LIGHT_LEVELS - 1);
    map = doomo_colormap[level];
    if (!clip(&x, &y, &w, &h)) return;
    for (j = 0; j < h; j++) {
        uint8_t *p = &nat_fb[(y + j) * nat_w + x];
        for (i = 0; i < w; i++) p[i] = map[p[i]];
    }
}

void plat_checker(int x, int y, int w, int h, uint8_t color)
{
    int i, j;
    for (j = 0; j < h; j++)
        for (i = j & 1; i < w; i += 2) cpx(x + i, y + j, color);
}

void plat_line(int x0, int y0, int x1, int y1, uint8_t color)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, n = 0;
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

void plat_text(int x, int y, const char *s, uint8_t color)
{
    int cx = x;
    if (!s) return;                       /* bytes as given: the core translated them */
    for (; *s; s++) {
        unsigned ch = (unsigned char)*s;
        int col, row;
        if (ch == '\n') { cx = x; y += FONT_LINE; continue; }
        if (ch < FONT_FIRST || ch > FONT_LAST) ch = '?';
        if (cx > -FONT_ADVANCE && cx < nat_w && y > -8 && y < nat_h) {
            for (col = 0; col < 5; col++) {
                uint8_t bits = doomo_font[ch - FONT_FIRST][col];
                for (row = 0; row < 8; row++)
                    if (bits & (1 << row)) cpx(cx + col, y + row, color);
            }
        }
        cx += FONT_ADVANCE;
    }
}

void plat_image(int x, int y, const DoomoImage *img, int scale, int flags, uint8_t color)
{
    int ix, iy, w, h;
    if (!img || !img->pix || !img->w || !img->h) return;
    scale = DOOMO_CLAMP(scale, 1, 4);
    w = img->w; h = img->h;
    if (flags & IMG_SHADOW) {
        /* soft 1 px drop shadow down-right of every opaque pixel */
        for (iy = 0; iy < h; iy++)
            for (ix = 0; ix < w; ix++) {
                int sx = (flags & IMG_FLIPX) ? w - 1 - ix : ix;
                if (!img->pix[iy * w + sx]) continue;
                {
                    int px = x + ix * scale + scale, py = y + iy * scale + scale, a, b;
                    for (b = 0; b < scale; b++)
                        for (a = 0; a < scale; a++) {
                            int qx = px + a, qy = py + b;
                            if ((unsigned)qx < (unsigned)nat_w && (unsigned)qy < (unsigned)nat_h &&
                                (!nat_clip_on || (qx >= nat_clipbox[0] && qx < nat_clipbox[2] &&
                                                  qy >= nat_clipbox[1] && qy < nat_clipbox[3])))
                                nat_fb[qy * nat_w + qx] = doomo_colormap[5][nat_fb[qy * nat_w + qx]];
                        }
                }
            }
    }
    for (iy = 0; iy < h; iy++) {
        for (ix = 0; ix < w; ix++) {
            int sx = (flags & IMG_FLIPX) ? w - 1 - ix : ix;
            uint8_t c = img->pix[iy * w + sx];
            if (!c) continue;
            if (flags & IMG_SILHOUETTE) c = color;
            if (scale == 1) cpx(x + ix, y + iy, c);
            else plat_rect(x + ix * scale, y + iy * scale, scale, scale, c);
        }
    }
}

/* ---- sound: S7 (docs/SATURN.md section 8) ---------------------------------- */
void plat_tone(int channel, uint16_t freq_hz, uint8_t vol, uint8_t wave)
{
    (void)channel; (void)freq_hz; (void)vol; (void)wave;
}
void plat_sample(int sfx_id, uint8_t vol) { (void)sfx_id; (void)vol; }

/* ---- saves: S8 (docs/SATURN.md section 9). Until then a save fails cleanly (the core says so on screen) and
 * nothing is found to load. The scratch is only the stream window, so no 100 KB buffer sits in RAM. ---- */
void *plat_save_scratch(uint32_t *cap)
{
    static uint8_t buf[DOOMO_SAVE_STREAM_MIN] __attribute__((aligned(8)));
    if (cap) *cap = (uint32_t)sizeof(buf);
    return buf;
}
int plat_save_stream_begin(int slot, uint32_t size) { (void)slot; (void)size; return 0; }
int plat_save_stream_write(const void *data, uint32_t n) { (void)data; (void)n; return 0; }
int plat_save_stream_end(int commit) { (void)commit; return 0; }
int plat_save_read_at(int slot, uint32_t offset, void *data, uint32_t n, uint32_t *size)
{
    (void)slot; (void)offset; (void)data; (void)n;
    if (size) *size = 0;
    return 0;
}
int plat_save_write(int slot, const void *data, uint32_t size) { (void)slot; (void)data; (void)size; return 0; }
int plat_save_read(int slot, void *data, uint32_t cap, uint32_t *size)
{
    (void)slot; (void)data; (void)cap;
    if (size) *size = 0;
    return 0;
}
int plat_save_erase(int slot) { (void)slot; return 1; }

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
