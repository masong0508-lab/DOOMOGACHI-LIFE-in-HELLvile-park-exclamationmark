/* plat_native.c - the headless native platform: an 8bpp software
 * framebuffer of any size up to 640x480, 2D drawing, file-backed saves,
 * counted audio and logging (owner: foundation). The 3D views live in
 * raycast.c and overworld.c. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "native.h"
#include "doomo/plat_ext.h"    /* T2: plat_talk_load / read; CL4: plat_test_flags */
#include "plat_music_native.h"     /* --- music: musrender --- */

uint8_t nat_fb[NAT_MAX_W * NAT_MAX_H];
int nat_w = 240, nat_h = 160;
uint32_t nat_tone_calls, nat_sample_calls;
uint8_t nat_tone_pan[4] = { 1, 1, 1, 1 };
uint8_t nat_tone_pan_calls;
uint8_t nat_tone_vol[4];                   /* the volume of the last plat_tone on each of channels 0..3 (tests) */
int nat_last_sample;

static uint32_t ticks;
static char save_dir[512] = ".";
static uint32_t entropy = 0x5EED1234u;
static int quiet, verbose;

#define MAX_STUBS 128
static char stub_names[MAX_STUBS][64];
static int stub_n;

void nat_init(const NatOptions *o)
{
    nat_w = DOOMO_CLAMP(o->w, 64, NAT_MAX_W);
    nat_h = DOOMO_CLAMP(o->h, 64, NAT_MAX_H);
    if (o->save_dir) {
        strncpy(save_dir, o->save_dir, sizeof(save_dir) - 1);
        save_dir[sizeof(save_dir) - 1] = 0;
    }
    entropy = o->seed;
    quiet = o->quiet;
    verbose = o->verbose;
    ticks = 0;
    memset(nat_fb, 0, sizeof(nat_fb));
}

int nat_stub_count(void) { return stub_n; }
const char *nat_stub_name(int i) { return (i >= 0 && i < stub_n) ? stub_names[i] : ""; }

/* ---- display ------------------------------------------------------------ */
int plat_screen_w(void) { return nat_w; }
int plat_screen_h(void) { return nat_h; }
/* U4: the held frame. plat_hold_frame(1) copies the picture just shown; every
 * plat_begin_frame then restores it, so the core repaints only its own rects. */
static uint8_t held_fb[NAT_MAX_W * NAT_MAX_H];
static int held, held_n;
int plat_hold_frame(int on)
{
    if (on == 4) return held;           /* 4 = "still held?" (the GBA's settled hold; never re-holds) */
    held = 0;
    if (!on) return 0;
    held_n = nat_w * nat_h;
    memcpy(held_fb, nat_fb, (size_t)held_n);
    held = 1;
    return 1;
}

/* CL4: the native platform is the test runner and the unit tests: no first-time tip cards unless a
 * script asks ("tips on", tips_test_force), so the journeys keep their press budgets. */
uint32_t plat_test_flags(void) { return PLAT_TEST_NO_TIPS; }

/* SP3 (plat_ext.h plat_scene_scratch): none by default (the core keeps its tables in BSS here); a test can lend one,
 * the PS1 overlay slot's tail in miniature, and wipe it as an overlay load would (native.h nat_scene_scratch) */
static uint32_t nat_scratch[24576 / 4];
static int nat_scratch_on;
static uint32_t nat_scratch_gen;
void nat_scene_scratch(int on, int wipe)
{
    nat_scratch_on = on;
    if (wipe) {
        memset(nat_scratch, 0xA5, sizeof(nat_scratch));
        nat_scratch_gen++;
    }
}
void *plat_scene_scratch(uint32_t bytes, uint32_t *gen)
{
    if (gen) *gen = nat_scratch_gen;
    if (!nat_scratch_on || bytes > sizeof(nat_scratch)) return NULL;
    return nat_scratch;
}

/* SP3 (plat_ext.h plat_strip): a clean copy of a band of rows, like the GBA's (in its Mode 4 page gaps) */
static uint8_t strip_fb[NAT_MAX_W * PLAT_STRIP_MAX_H];
static int strip_y = -1, strip_h, strip_w;
int plat_strip(int op, int y, int h)
{
    if (y < 0 || h <= 0 || h > PLAT_STRIP_MAX_H || y + h > nat_h) return 0;
    if (op == PLAT_STRIP_SAVE) {
        memcpy(strip_fb, &nat_fb[y * nat_w], (size_t)(h * nat_w));
        strip_y = y; strip_h = h; strip_w = nat_w;
        return 1;
    }
    if (op != PLAT_STRIP_RESTORE || y != strip_y || h != strip_h || nat_w != strip_w) return 0;
    memcpy(&nat_fb[y * nat_w], strip_fb, (size_t)(h * nat_w));
    /* the held picture's band is clean from now on, as the GBA's two pages are once each was put back */
    if (held && held_n == nat_w * nat_h) memcpy(&held_fb[y * nat_w], strip_fb, (size_t)(h * nat_w));
    return 1;
}
int nat_strip_band(int *y, int *h)
{
    *y = strip_y; *h = strip_h;
    return strip_y >= 0;
}

/* SP5 (plat_ext.h): the band under a held dialogue box, rows [y, h) without the core rect, kept whole (the
 * native platform has the RAM; it saves from y_want). nat_band_off: tests draw every frame in full. */
static uint8_t band_fb[NAT_MAX_W * NAT_MAX_H];
static int band_ok, band_y, band_w, band_h;
int nat_band_off;
uint32_t nat_band_saves, nat_band_restores;
/* only what the overlay did not promise away (plat_ext.h): a broken promise leaves stale pixels, and the tests see it */
static PlatBand band_b;
static void band_put(void)
{
    int x, y;
    for (y = band_y; y < nat_h; y++)
        for (x = 0; x < nat_w; x++) {
            if (y < band_b.ly && x < band_b.lx) continue;
            if (x >= band_b.cx0 && x < band_b.cx1 && y >= band_b.cy0 && y < band_b.cy1) continue;
            if (x >= band_b.ex0 && x < band_b.ex1 && y >= band_b.ey0 && y < band_b.ey1) continue;
            nat_fb[y * nat_w + x] = band_fb[(y - band_y) * nat_w + x];
        }
}

int plat_hold_band(int op, const PlatBand *b)
{
    if (op == PLAT_BAND_SAVE) {
        band_ok = 0;
        if (!b || nat_band_off) return -1;
        band_y = DOOMO_CLAMP(b->y_want, 0, nat_h - 1);
        band_b = *b;
        band_w = nat_w;
        band_h = nat_h;
        memcpy(band_fb, nat_fb + band_y * nat_w, (size_t)((nat_h - band_y) * nat_w));
        band_ok = 1;
        nat_band_saves++;
        return band_y;
    }
    if (op == PLAT_BAND_RESTORE) {
        if (!band_ok || nat_band_off || band_w != nat_w || band_h != nat_h || !held) return 0;
        band_put();
        nat_band_restores++;
        return 1;
    }
    band_ok = 0;
    return 0;
}

void plat_begin_frame(void)
{
    if (held) memcpy(nat_fb, held_fb, (size_t)held_n);
    else nat_stage_frame_begin();         /* (SP7) off unless a test turns it on */
}
void plat_end_frame(void)
{
    nat_stage_frame_end();
    ticks++;
    nat_wav_frame();                      /* --- music: musrender (MU1, CF-46) --- */
}

uint32_t nat_calls[NC_N];

void plat_clear(uint8_t color)
{
    nat_calls[NC_CLEAR]++;
    nat_clip_viol += nat_clip_on;
    nat_panel_op(NP_CLEAR, 0, 0, nat_w, nat_h);
    memset(nat_fb, color, (size_t)(nat_w * nat_h));
    nat_panel_op_end();
}

static int clip(int *x, int *y, int *w, int *h)
{
    int x0 = 0, y0 = 0, x1 = nat_w, y1 = nat_h;
    if (nat_clip_on) {                              /* (G2-EX) plat_clip */
        x0 = DOOMO_MAX(x0, nat_clipbox[0]); y0 = DOOMO_MAX(y0, nat_clipbox[1]);
        x1 = DOOMO_MIN(x1, nat_clipbox[2]); y1 = DOOMO_MIN(y1, nat_clipbox[3]);
    }
    if (*x < x0) { *w -= x0 - *x; *x = x0; }
    if (*y < y0) { *h -= y0 - *y; *y = y0; }
    if (*x + *w > x1) *w = x1 - *x;
    if (*y + *h > y1) *h = y1 - *y;
    return *w > 0 && *h > 0;
}

/* nat_px inside the plat_clip box (the lines, text, checkers and images below) */
static void nat_cpx(int x, int y, uint8_t c)
{
    if (nat_clip_on && (x < nat_clipbox[0] || x >= nat_clipbox[2] || y < nat_clipbox[1] || y >= nat_clipbox[3])) return;
    nat_px(x, y, c);
}

void plat_rect(int x, int y, int w, int h, uint8_t color)
{
    nat_calls[NC_RECT]++;
    int j, op = w > 0 && h > 0;
    if (op) nat_panel_op(NP_RECT, x, y, x + w, y + h);
    if (clip(&x, &y, &w, &h))
        for (j = 0; j < h; j++) memset(&nat_fb[(y + j) * nat_w + x], color, (size_t)w);
    if (op) nat_panel_op_end();
}

static void nat_shade_px(int x, int y, int w, int h, int level)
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

void plat_shade_rect(int x, int y, int w, int h, int level)
{
    nat_calls[NC_SHADE]++;
    nat_panel_op(NP_SHADE, x, y, x + w, y + h);
    nat_shade_px(x, y, w, h, level);
    nat_panel_op_end();
}

/* (S2-4d) the GBA's one-call 2D paths (plat_ext.h plat_tile_rows, plat_hshapes) as the header documents them, for
 * the tests that compare them with the core's own rects: off unless a test sets nat_fast2d (the core then draws its
 * rects, as on the PS1 and the Dreamcast) */
int nat_fast2d;

int plat_tile_rows(int y, int h, int x0, int tw, uint8_t ca, uint8_t cb)
{
    int x, k;
    if (!nat_fast2d || x0 > 0 || tw < 1) return 0;
    for (x = x0, k = 0; x < nat_w; x += tw, k++) plat_rect(x, y, tw, h, (k & 1) ? cb : ca);
    return 1;
}

int plat_word_rows(int x, int y, const uint8_t *head, const uint32_t *px, int rows)
{
    const uint8_t *p = (const uint8_t *)px;
    int r, i;
    if (!nat_fast2d) return 0;
    for (r = 0; r < rows; r++)
        for (i = 0; i < head[2 * r + 1] * 4; i++, p++)
            if (*p) plat_rect(x + head[2 * r] * 4 + i, y + r, 1, 1, *p);
    return 1;
}

int plat_mask_rows(int x, int y, const uint16_t *mask, int rows, uint8_t color)
{
    int r, i;
    if (!nat_fast2d || x < 0 || x + 16 > nat_w || y < 0 || y + rows > nat_h) return 0;
    for (r = 0; r < rows; r++)
        for (i = 0; i < 16; i++)
            if (mask[r] >> i & 1) plat_rect(x + i, y + r, 1, 1, color);
    return 1;
}

int plat_row_copies(int y, int h, const uint32_t *line)
{
    int x, i;
    if (!nat_fast2d) return 0;
    for (i = y; i < y + h; i++)
        for (x = 0; x < nat_w; x++) plat_rect(x, i, 1, 1, ((const uint8_t *)line)[x]);
    return 1;
}

int plat_hshapes(const DoomoHShape *s, int n)
{
    if (!nat_fast2d) return 0;
    for (; n > 0; n--, s++) {
        int y;
        for (y = s->cy - s->top; y <= s->cy + s->bot; y++) {
            int hw = y < s->cy ? s->ht[s->cy - y] : s->hb[y - s->cy];
            plat_rect(s->cx - hw, y, 2 * hw + 1, 1, s->c);
        }
    }
    return 1;
}

void plat_checker(int x, int y, int w, int h, uint8_t color)
{
    nat_calls[NC_CHECKER]++;
    int i, j;
    nat_clip_viol += nat_clip_on;
    nat_panel_op(NP_OTHER, x, y, x + w, y + h);
    for (j = 0; j < h; j++)
        for (i = j & 1; i < w; i += 2) nat_cpx(x + i, y + j, color);
    nat_panel_op_end();
}

void plat_line(int x0, int y0, int x1, int y1, uint8_t color)
{
    nat_calls[NC_LINE]++;
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, n = 0;
    nat_clip_viol += nat_clip_on;
    nat_panel_op((x0 == x1 || y0 == y1) ? NP_RECT : NP_OTHER, DOOMO_MIN(x0, x1), DOOMO_MIN(y0, y1),
                 DOOMO_MAX(x0, x1) + 1, DOOMO_MAX(y0, y1) + 1);
    for (;;) {
        nat_cpx(x0, y0, color);
        if ((x0 == x1 && y0 == y1) || ++n > 4096) break;
        {
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
    nat_panel_op_end();
}

void plat_text(int x, int y, const char *s, uint8_t color)
{
    nat_calls[NC_TEXT]++;
    int cx = x;
    if (!s) return;                       /* bytes as given: ui.c translated them (L2a) */
    {
        /* the box the glyphs can touch (G7 panels) */
        int cols = 0, w = 0, lines = 1;
        const char *q;
        for (q = s; *q; q++) {
            if (*q == '\n') { lines++; cols = 0; continue; }
            if (++cols > w) w = cols;
        }
        nat_panel_op(NP_OTHER, x, y, x + w * FONT_ADVANCE - 1, y + (lines - 1) * FONT_LINE + 8);
    }
    for (; *s; s++) {
        unsigned ch = (unsigned char)*s;
        int col, row;
        if (ch == '\n') { cx = x; y += FONT_LINE; continue; }
        if (ch < FONT_FIRST || ch > FONT_LAST) ch = '?';
        if (cx > -FONT_ADVANCE && cx < nat_w && y > -8 && y < nat_h) {
            for (col = 0; col < 5; col++) {
                uint8_t bits = doomo_font[ch - FONT_FIRST][col];
                for (row = 0; row < 8; row++)
                    if (bits & (1 << row)) nat_cpx(cx + col, y + row, color);
            }
        }
        cx += FONT_ADVANCE;
    }
    nat_panel_op_end();
}

void plat_image(int x, int y, const DoomoImage *img, int scale, int flags,
                uint8_t color)
{
    nat_calls[NC_IMAGE]++;
    int ix, iy, w, h;
    if (!img || !img->pix || !img->w || !img->h) return;
    scale = DOOMO_CLAMP(scale, 1, 4);
    nat_clip_viol += nat_clip_on && (scale != 1 || (flags & IMG_FLIPX));
    w = img->w; h = img->h;
    if (ur_shape_image(img) && !(flags & (IMG_SHADOW | IMG_SILHOUETTE))) {
        nat_panel_op(NP_SHAPE, x, y, x + w * scale, y + h * scale);
        nat_panel_body_image(x, y, img, scale, flags);
    } else {
        int sh = (flags & IMG_SHADOW) ? scale : 0;
        nat_panel_op(NP_OTHER, x, y, x + w * scale + sh, y + h * scale + sh);
    }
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
            if (scale == 1) nat_cpx(x + ix, y + iy, c);
            else plat_rect(x + ix * scale, y + iy * scale, scale, scale, c);
        }
    }
    nat_panel_op_end();
}

/* ---- audio: counted, optionally logged ----------------------------------- */
void plat_tone(int channel, uint16_t freq_hz, uint8_t vol, uint8_t wave)
{
    nat_tone_calls++;
    if ((unsigned)channel < 4) nat_tone_vol[channel] = vol;
    nat_wav_tone(channel, freq_hz, vol, wave);   /* --- music: musrender --- */
    if (verbose) fprintf(stderr, "[tone] ch%d %uHz vol%u wave%u\n", channel, freq_hz, vol, wave);
}

void plat_tone_pan(int channel, int pan)
{
    nat_tone_pan_calls++;
    if ((unsigned)channel < 4) nat_tone_pan[channel] = (uint8_t)(pan < 0 ? 0 : pan > 2 ? 2 : pan);
}

void plat_sample(int sfx_id, uint8_t vol)
{
    nat_sample_calls++;
    nat_wav_sample(sfx_id, vol);                 /* --- music: musrender --- */
    nat_last_sample = sfx_id;
    if (verbose) fprintf(stderr, "[sfx] %d vol%u\n", sfx_id, vol);
}

/* ---- saves: one file per slot ---------------------------------------------- */
int nat_save_read_failures;
int nat_save_erase_mode;

static void slot_path(int slot, char *buf, size_t cap)
{
    snprintf(buf, cap, "%s/slot%d.sav", save_dir, slot);
}

int plat_save_write(int slot, const void *data, uint32_t size)
{
    char path[600], tmp[620];
    FILE *f;
    if (slot < 0 || slot > 1) return 0;
    slot_path(slot, path, sizeof(path));
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    f = fopen(tmp, "wb");
    if (!f) return 0;
    if (fwrite(data, 1, size, f) != size) { fclose(f); remove(tmp); return 0; }
    if (fclose(f) != 0) { remove(tmp); return 0; }
    if (rename(tmp, path) != 0) { remove(tmp); return 0; }
    return 1;
}

int plat_save_read(int slot, void *data, uint32_t cap, uint32_t *size)
{
    char path[600];
    FILE *f;
    size_t n;
    if (size) *size = 0;
    if (slot < 0 || slot > 1) return 0;
    if (nat_save_read_failures > 0) { nat_save_read_failures--; return 0; }
    slot_path(slot, path, sizeof(path));
    f = fopen(path, "rb");
    if (!f) return 0;
    n = fread(data, 1, cap, f);
    fclose(f);
    if (size) *size = (uint32_t)n;
    return n > 0;
}

/* Scratch buffer (platform.h). nat_save_stream > 0 shrinks it to a
 * stream window of that many bytes (plus the codec's work area, save.h),
 * so save_game()/load_game() take the streaming path below, like the GBA
 * (tests, runner --save-stream N). */
int nat_save_stream;

void *plat_save_scratch(uint32_t *cap)
{
    static uint8_t buf[DOOMO_SAVE_SCRATCH_MIN] __attribute__((aligned(8)));
    if (cap) *cap = nat_save_stream > 0
                        ? (uint32_t)DOOMO_MIN(nat_save_stream + (int)DOOMO_SAVE_WORK_SIZE,
                                              (int)sizeof(buf))
                        : (uint32_t)sizeof(buf);
    return buf;
}

/* streaming saves: written to slotN.sav.tmp, renamed over the slot on commit */
static FILE *ws_f;
static char ws_path[600], ws_tmp[620];
static uint32_t ws_size, ws_n;
uint32_t nat_stream_writes, nat_stream_reads;

int plat_save_stream_begin(int slot, uint32_t size)
{
    if (slot < 0 || slot > 1 || ws_f || size == 0) return 0;
    slot_path(slot, ws_path, sizeof(ws_path));
    snprintf(ws_tmp, sizeof(ws_tmp), "%s.tmp", ws_path);
    ws_f = fopen(ws_tmp, "wb");
    ws_size = size;
    ws_n = 0;
    return ws_f != NULL;
}

int nat_stream_fail_at;                 /* tests: the Nth write fails (1-based) */

int plat_save_stream_write(const void *data, uint32_t n)
{
    if (!ws_f || ws_n + n > ws_size) return 0;
    if (nat_stream_fail_at > 0 && --nat_stream_fail_at == 0) return 0;
    if (fwrite(data, 1, n, ws_f) != n) return 0;
    ws_n += n;
    nat_stream_writes++;
    return 1;
}

int plat_save_stream_end(int commit)
{
    int ok;
    if (!ws_f) return 0;
    ok = fclose(ws_f) == 0;
    ws_f = NULL;
    if (commit && ok && ws_n == ws_size && rename(ws_tmp, ws_path) == 0) return 1;
    remove(ws_tmp);
    return 0;
}

int plat_save_read_at(int slot, uint32_t offset, void *data, uint32_t n, uint32_t *size)
{
    char path[600];
    FILE *f;
    long sz;
    int ok;
    if (size) *size = 0;
    if (slot < 0 || slot > 1) return 0;
    slot_path(slot, path, sizeof(path));
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0 || (sz = ftell(f)) <= 0) { fclose(f); return 0; }
    if (size) *size = (uint32_t)sz;
    ok = (uint64_t)offset + n <= (uint64_t)sz && fseek(f, (long)offset, SEEK_SET) == 0 &&
         fread(data, 1, n, f) == n;
    fclose(f);
    nat_stream_reads++;
    return ok;
}

int plat_save_erase(int slot)
{
    char path[600];
    if (slot < 0 || slot > 1) return 0;
    if (nat_save_erase_mode != NAT_ERASE_NORMAL)
        return nat_save_erase_mode == NAT_ERASE_FALSE_SUCCESS;
    slot_path(slot, path, sizeof(path));
    return remove(path) == 0 || errno == ENOENT;
}

/* ---- misc ----------------------------------------------------------------- */
uint32_t plat_entropy(void) { return entropy; }
/* --- S2: the runner's `seed N` (SPEC C18) overrides plat_entropy() --- */
void nat_set_entropy(uint32_t v) { entropy = v; }
/* --- end S2 --- */
uint32_t plat_ticks(void) { return ticks; }
const char *plat_name(void) { return "NATIVE"; }

void plat_log(const char *msg)
{
    if (!msg) return;
    if (strncmp(msg, "STUB:", 5) == 0) {
        int i;
        for (i = 0; i < stub_n; i++)
            if (strcmp(stub_names[i], msg + 6) == 0) break;
        if (i == stub_n && stub_n < MAX_STUBS) {
            strncpy(stub_names[stub_n], msg + (msg[5] == ' ' ? 6 : 5), 63);
            stub_names[stub_n][63] = 0;
            stub_n++;
        }
    }
    if (!quiet) fprintf(stderr, "[%5u] %s\n", ticks, msg);
}

/* ---- Talk (T2, docs/TALK.md 6.6): TALK_<code>.BIN from a directory --------
 * $DOOMO_TALK_DIR, else NAT_TALK_DIR (the Makefile passes $(BUILD)/talk,
 * where `make -C core talk` writes it). The whole file is read once into
 * the heap (native may); plat_talk_read copies out of it. */
#ifndef NAT_TALK_DIR
#define NAT_TALK_DIR "core/build/talk"
#endif
static uint8_t *talk_buf;
static uint32_t talk_size;

int plat_native_talk_loading;     /* DC10B test hook: 1 = answer PLAT_TALK_LOADING (the console's sliced read) */

uint32_t plat_talk_load(const char *code)
{
    char path[700];
    if (plat_native_talk_loading) return PLAT_TALK_LOADING;
    const char *dir = getenv("DOOMO_TALK_DIR");
    FILE *f;
    long n;
    free(talk_buf);
    talk_buf = NULL;
    talk_size = 0;
    if (!code || !code[0] || strlen(code) > 8 || strchr(code, '/') || strchr(code, '.')) return 0;
    snprintf(path, sizeof(path), "%s/TALK_%s.BIN", dir && dir[0] ? dir : NAT_TALK_DIR, code);
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) <= 0 || n > (16L << 20) || fseek(f, 0, SEEK_SET) != 0 ||
        !(talk_buf = (uint8_t *)malloc((size_t)n)) || fread(talk_buf, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(talk_buf);
        talk_buf = NULL;
        return 0;
    }
    fclose(f);
    talk_size = (uint32_t)n;
    return talk_size;
}

uint32_t plat_talk_read(uint32_t off, void *dst, uint32_t len)
{
    if (!talk_buf || !dst || off > talk_size || len > talk_size - off) return 0;
    memcpy(dst, talk_buf + off, len);
    return len;
}
