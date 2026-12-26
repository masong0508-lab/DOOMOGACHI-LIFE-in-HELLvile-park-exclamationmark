/* concert_gfx.c - the Concert Hall stage (owner: concert).
 *
 * Painter's order: backdrop + theme props, LED wall light show (one of 16
 * shows, one per genre), speaker stacks, truss + lamps, the stage floor,
 * sweeping light beams (50% checker = translucent), then the performers
 * (lead singer figure with a mic stand, band mates with procedurally drawn
 * instruments, or up to 25 choir members on risers / in a semicircle / by
 * section / in a pyramid), stage fx (pyro, confetti, smoke), the crowd
 * seen from behind (front row chibis, back rows as silhouettes, glow
 * sticks), the curtain and the karaoke pill.
 *
 * Everything is integer, made of plat_rect / plat_checker spans and the
 * ui primitives, and animates from the beat (kick / snare / onset flashes)
 * and the scene clock. Chibis come from the portrait cache (one image per
 * citizen, fixed frame, so at most ~45 cached images are in use).
 */
#include "concert_int.h"
#include "doomo/plat_ext.h"
#include "doomo/backdrop.h"
#include "ui_internal.h"

const char *const concert_stage_names[STAGE_COUNT] = {
    "Sugar Bowl", "Disco Inferno", "Graveyard Bash", "Hellfire Pit", "Dreamland"
};

/* (G2-CO) Which parts of the stage a pass draws: all of it (as before), only its still parts (the picture a
 * platform keeps: concert_stage_still, the GBA's baked backdrop), or only what moves over them. The still parts of
 * a pass depend on the stage theme and a short animation phase only (concert_stage_key), and nothing still is
 * drawn after anything that moves and covers it, so still + live paints the same pixels as all of it
 * (test_concert_gfx.c concert_kept_stage_equals_the_full_stage). */
enum { SP_STILL = 1, SP_LIVE = 2, SP_ALL = 3, SP_NOTILES = 6 };   /* 6: live, but disco_floor() drew the tiles */
#define STILL(m) ((m) & SP_STILL)
#define LIVE(m)  ((m) & SP_LIVE)

/* ====================================================================== */
/* helpers                                                                  */
static uint32_t hash2(uint32_t a, uint32_t b) { return doomo_hash32(a * 2654435761u ^ (b + 0x9E37u)); }

/* a checker span with a consistent global parity (reads as 50% light) */
static void cspan(int x0, int x1, int y, int h, uint8_t c)
{
    if ((x0 + y) & 1) x0++;
    if (x1 > x0) plat_checker(x0, y, x1 - x0, h, c);
}

static void rect_clip(int x, int y, int w, int h, uint8_t c, int cx0, int cy0, int cx1, int cy1)
{
    if (x < cx0) { w -= cx0 - x; x = cx0; }
    if (y < cy0) { h -= cy0 - y; y = cy0; }
    if (x + w > cx1) w = cx1 - x;
    if (y + h > cy1) h = cy1 - y;
    if (w > 0 && h > 0) plat_rect(x, y, w, h, c);
}

/* ---- SP6: no divisions in the per-frame loops ------------------------------
 * The GBA core is THUMB code, which has no divide instruction, and even a
 * division by a constant is a call into the divider (~150 cycles); ui_wave()
 * makes two. The LED wall's waving shows called it once per column or row
 * (180-360 times a frame), so they step instead. */

/* ui_wave(arg, period, amp) along a loop whose argument grows by `step` (arg
 * >= 0): a = arg mod period and q, r = a * DOOMO_ANG_FULL divided by period
 * are kept; each step adds the step's own quotient and remainder (carrying
 * once when r reaches the period) and takes DOOMO_ANG_FULL off q when a wraps.
 * q is always ui_wave's angle (arg % period) * DOOMO_ANG_FULL / period, and
 * ws_val() is ui_wave's arithmetic on fx_sin(q): the same value
 * (concert_wave_step_equals_ui_wave). */
typedef struct WaveStep { int a, q, r, period, step, sq, sr; } WaveStep;

static void ws_init(WaveStep *w, int arg, int period, int step)
{
    int n;
    w->period = period;
    w->a = arg % period;
    n = w->a * DOOMO_ANG_FULL;
    w->q = n / period;
    w->r = n - w->q * period;
    w->step = step % period;
    n = w->step * DOOMO_ANG_FULL;
    w->sq = n / period;
    w->sr = n - w->sq * period;
}

static int ws_val(const WaveStep *w, int amp)
{
    int32_t s = fx_sin(w->q), a = (s >> 8) * amp, b = (s & 255) * amp;
    return (int)((a + (b >> 8)) >> 8);
}

static void ws_next(WaveStep *w)
{
    w->a += w->step;
    w->q += w->sq;
    w->r += w->sr;
    if (w->r >= w->period) { w->r -= w->period; w->q++; }
    if (w->a >= w->period) { w->a -= w->period; w->q -= DOOMO_ANG_FULL; }
}

#ifdef DOOMO_HITCHECK
/* the stepper against ui_wave, for the host test */
int concert_wave_step_check(int arg, int period, int step, int n, int amp)
{
    WaveStep w;
    int i;
    ws_init(&w, arg, period, step);
    for (i = 0; i < n; i++, arg += step, ws_next(&w))
        if (ws_val(&w, amp) != ui_wave(arg, period, amp)) return i;
    return -1;
}
#endif

/* (2i + 1) * w / d and the like along a loop: num grows by `step` (num, step
 * >= 0, den > 0), the quotient and remainder are stepped (one carry at most,
 * as r < den). Same q as num / den at every step. */
typedef struct DivStep { int q, r, d, sq, sr; } DivStep;

static void ds_init(DivStep *s, int num, int den, int step)
{
    s->d = den;
    s->q = num / den;
    s->r = num - s->q * den;
    s->sq = step / den;
    s->sr = step - s->sq * den;
}

static void ds_next(DivStep *s)
{
    s->q += s->sq;
    s->r += s->sr;
    if (s->r >= s->d) { s->r -= s->d; s->q++; }
}

/* x % 3 and x % 6 without a division: 2^16, 2^8, 2^4 and 2^2 are 1 mod 3,
 * so folding the high bits onto the low ones keeps x mod 3; x mod 6 is the
 * one of x mod 3 and x mod 3 + 3 with the parity of x (concert_mod3_mod6
 * checks both against % on every 32-bit pattern class) */
static uint32_t mod3(uint32_t x)
{
    x = (x >> 16) + (x & 0xFFFFu);
    x = (x >> 8) + (x & 0xFFu);
    x = (x >> 4) + (x & 0xFu);
    x = (x >> 2) + (x & 3u);
    x = (x >> 2) + (x & 3u);
    while (x >= 3u) x -= 3u;
    return x;
}

static uint32_t mod6(uint32_t x)
{
    uint32_t m = mod3(x);
    return m + 3u * ((m ^ x) & 1u);
}

#ifdef DOOMO_HITCHECK
uint32_t concert_mod3(uint32_t x) { return mod3(x); }
uint32_t concert_mod6(uint32_t x) { return mod6(x); }
int concert_div_step_check(int num, int den, int step, int n)
{
    DivStep d;
    int i;
    ds_init(&d, num, den, step);
    for (i = 0; i < n; i++, num += step, ds_next(&d))
        if (d.q != num / den) return i;
    return -1;
}
#endif

/* the steppers want a non-negative argument that does not overflow: the
 * scene clock below 2^29 ticks (207 days) keeps every t * k + offset of the
 * stage in range; past that the stage calls ui_wave / divides as before */
#define STEP_T_OK(t) ((uint32_t)(t) < 0x20000000u)

/* Rects of one column / row band that may grow: a run is flushed (drawn
 * through wall_rect) when the next rect does not continue it. Used where the
 * pieces it merges are drawn in an order in which no two of them overlap. */
typedef struct Run { int x, y, w, h; uint8_t c, on; } Run;

void concert_note_glyph(int x, int y, uint8_t c)
{
    /* an eighth note: head, stem, flag */
    plat_rect(x, y + 4, 3, 2, c);
    plat_rect(x + 1, y + 3, 2, 1, c);
    plat_rect(x + 2, y, 1, 4, c);
    plat_rect(x + 3, y, 1, 1, c);
    plat_rect(x + 4, y + 1, 1, 2, c);
}

void concert_confetti(int x0, int y0, int w, int h, uint32_t t, int n, int fall)
{
    static const uint8_t cols[6] = { PAINT_BUBBLEGUM, PAINT_LEMON, PAINT_SKY, PAINT_MINT,
                                     PAINT_LAVENDER, PAINT_TANGERINE };
    int i, fast;
    uint32_t t3, tk[4] = { 0, 0, 0, 0 };
    WaveStep ws;
    if (w <= 0 || h <= 0) return;
    memset(&ws, 0, sizeof(ws));
    /* SP6: 8 divisions a piece were 40-60 pieces x ~150 cycles on the GBA.
     * t / 3 once; the sway stepped; (a + t * k) % h for a < h is (a + (t * k
     * % h)) % h, one subtraction (while a + t * k cannot wrap 32 bits); k
     * and the colour by mod3 / mod6. r % w and (r >> 8) % h stay. */
    fast = STEP_T_OK(t) && (int)t + n * 7 >= 0;
    t3 = t / 3u;
    if (fall && fast) {
        tk[1] = t % (uint32_t)h;
        tk[2] = (t * 2u) % (uint32_t)h;
        tk[3] = (t * 3u) % (uint32_t)h;
    }
    if (fast) ws_init(&ws, (int)t, 40, 7);
    for (i = 0; i < n; i++) {
        uint32_t r = hash2((uint32_t)i, 77u), a = (r >> 8) % (uint32_t)h, yo;
        int x = x0 + (int)(r % (uint32_t)w) + (fast ? ws_val(&ws, 3) : ui_wave((int)(t + (uint32_t)i * 7u), 40, 3));
        int y, ph = (int)((t3 + r) & 3);
        uint8_t c = PAL_PAINT(cols[mod6(r >> 4)], 2 - (ph & 1));
        if (!fall) yo = a;
        else if (fast) {
            yo = a + tk[1 + mod3(r >> 20)];
            if (yo >= (uint32_t)h) yo -= (uint32_t)h;
        } else {
            yo = (a + t * (1 + (r >> 20) % 3)) % (uint32_t)h;
        }
        y = y0 + (int)yo;
        if (fast) ws_next(&ws);
        if (ph == 0) plat_rect(x, y, 2, 2, c);
        else if (ph == 1) plat_rect(x, y, 3, 1, c);
        else if (ph == 2) plat_rect(x, y, 1, 2, c);
        else plat_rect(x, y, 2, 1, c);
    }
}

#if !defined(DOOMO_PLATFORM_PS1)
/* concert_confetti(0, 0, w, h, t, CONFETTI_MAX, 1) from the numbers that do not change with t (the same pixels: no
 * hash and no division a piece). 0: not for these arguments. */
static int confetti_kept(ConcertParts *K, int w, int h, uint32_t t)
{
    static const uint8_t cols[6] = { PAINT_BUBBLEGUM, PAINT_LEMON, PAINT_SKY, PAINT_MINT,
                                     PAINT_LAVENDER, PAINT_TANGERINE };
    static const uint8_t pw[4] = { 2, 3, 1, 2 }, ph[4] = { 2, 1, 2, 1 };
    int i, sw;
    uint32_t t3, tk[3];
    if (!K || w <= 0 || h <= 0 || w > 255 || h > 255 || !STEP_T_OK(t)) return 0;
    if (!K->conf_ok || K->conf_w != w || K->conf_h != h) {
        for (i = 0; i < CONFETTI_MAX; i++) {
            uint32_t r = hash2((uint32_t)i, 77u);
            K->conf[i].x = (uint8_t)(r % (uint32_t)w);
            K->conf[i].y = (uint8_t)((r >> 8) % (uint32_t)h);
            K->conf[i].color = cols[(r >> 4) % 6u];
            K->conf[i].fall_ph = (uint8_t)((r >> 20) % 3u | (r & 3u) << 4);
        }
        for (i = 0; i < 40; i++) K->sway[i] = (int8_t)ui_wave(i, 40, 3);
        K->conf_w = (uint8_t)w;
        K->conf_h = (uint8_t)h;
        K->conf_ok = 1;
    }
    t3 = t / 3u;
    for (i = 0; i < 3; i++) tk[i] = t * (uint32_t)(i + 1) % (uint32_t)h;
    sw = (int)(t % 40u);
    for (i = 0; i < CONFETTI_MAX; i++) {
        uint32_t f = K->conf[i].fall_ph, y = K->conf[i].y + tk[f & 15u], p = (t3 + (f >> 4)) & 3u;
        if (y >= (uint32_t)h) y -= (uint32_t)h;
        plat_rect(K->conf[i].x + K->sway[sw], (int)y, pw[p], ph[p], PAL_PAINT(K->conf[i].color, 2 - (int)(p & 1u)));
        sw += 7;
        if (sw >= 40) sw -= 40;
    }
    return 1;
}
#endif

/* ====================================================================== */
/* layout                                                                   */
void concert_layout(StageLayout *L)
{
    int w = plat_screen_w(), h = plat_screen_h();
    L->w = w;
    L->h = h;
    L->big = h >= 200;
    L->truss_h = L->big ? 12 : 9;
    L->floor_y = h * 62 / 100;
    L->stage_front = L->floor_y + (L->big ? 20 : 14);
    L->wall_w = w * 3 / 4;
    L->wall_x = (w - L->wall_w) / 2;
    L->wall_y = L->truss_h + (L->big ? 8 : 5);
    L->wall_h = L->floor_y - L->wall_y - (L->big ? 44 : 34);
    L->lyric_y = h - (L->big ? 24 : 19);
}

/* ====================================================================== */
/* palette per stage theme                                                  */
typedef struct StagePal { uint8_t sky[4], floor0, floor1, floor_line, lip, prop0, prop1; } StagePal;

static void stage_pal(int stage, StagePal *p)
{
    switch (stage) {
    case STAGE_DISCO_INFERNO:
        p->sky[0] = PAL_RAMP(RAMP_VAPE, 0); p->sky[1] = PAL_RAMP(RAMP_VAPE, 1);
        p->sky[2] = PAL_RAMP(RAMP_VAPE, 2); p->sky[3] = PAL_PAINT(PAINT_MAGENTA, 0);
        p->floor0 = PAL_RAMP(RAMP_VAPE, 1); p->floor1 = PAL_RAMP(RAMP_VAPE, 2);
        p->floor_line = PAL_RAMP(RAMP_VAPE, 0); p->lip = PAL_RAMP(RAMP_VAPE, 0);
        p->prop0 = PAL_PAINT(PAINT_SILVER, 1); p->prop1 = PAL_PAINT(PAINT_WHITE, 2);
        break;
    case STAGE_GRAVEYARD:
        p->sky[0] = PAL_RAMP(RAMP_SKY, 0); p->sky[1] = PAL_RAMP(RAMP_SKY, 1);
        p->sky[2] = PAL_RAMP(RAMP_MINT, 1); p->sky[3] = PAL_RAMP(RAMP_MINT, 2);
        p->floor0 = PAL_RAMP(RAMP_WOOD, 1); p->floor1 = PAL_RAMP(RAMP_WOOD, 2);
        p->floor_line = PAL_RAMP(RAMP_WOOD, 0); p->lip = PAL_RAMP(RAMP_STONE, 0);
        p->prop0 = PAL_RAMP(RAMP_STONE, 3); p->prop1 = PAL_RAMP(RAMP_STONE, 5);
        break;
    case STAGE_HELLFIRE:
        p->sky[0] = PAL_RAMP(RAMP_BLOOD, 0); p->sky[1] = PAL_RAMP(RAMP_BLOOD, 1);
        p->sky[2] = PAL_RAMP(RAMP_LAVA, 1); p->sky[3] = PAL_RAMP(RAMP_LAVA, 2);
        p->floor0 = PAL_RAMP(RAMP_STEEL, 1); p->floor1 = PAL_RAMP(RAMP_STEEL, 2);
        p->floor_line = PAL_RAMP(RAMP_STEEL, 0); p->lip = PAL_RAMP(RAMP_BLOOD, 0);
        p->prop0 = PAL_RAMP(RAMP_STEEL, 2); p->prop1 = PAL_RAMP(RAMP_LAVA, 5);
        break;
    case STAGE_DREAMLAND:
        p->sky[0] = PAL_RAMP(RAMP_SKY, 1); p->sky[1] = PAL_RAMP(RAMP_SKY, 2);
        p->sky[2] = PAL_RAMP(RAMP_VAPE, 3); p->sky[3] = PAL_RAMP(RAMP_VAPE, 4);
        p->floor0 = PAL_RAMP(RAMP_VAPE, 6); p->floor1 = PAL_RAMP(RAMP_VAPE, 7);
        p->floor_line = PAL_RAMP(RAMP_VAPE, 5); p->lip = PAL_RAMP(RAMP_VAPE, 3);
        p->prop0 = PAL_PAINT(PAINT_WHITE, 1); p->prop1 = PAL_PAINT(PAINT_WHITE, 2);
        break;
    default:   /* Sugar Bowl */
        p->sky[0] = PAL_RAMP(RAMP_VAPE, 1); p->sky[1] = PAL_RAMP(RAMP_VAPE, 2);
        p->sky[2] = PAL_RAMP(RAMP_PASTEL_PINK, 2); p->sky[3] = PAL_RAMP(RAMP_PASTEL_PINK, 3);
        p->floor0 = PAL_RAMP(RAMP_PASTEL_PINK, 4); p->floor1 = PAL_RAMP(RAMP_PASTEL_PINK, 5);
        p->floor_line = PAL_RAMP(RAMP_PASTEL_PINK, 3); p->lip = PAL_RAMP(RAMP_PASTEL_PINK, 1);
        p->prop0 = PAL_PAINT(PAINT_BUBBLEGUM, 1); p->prop1 = PAL_PAINT(PAINT_WHITE, 2);
        break;
    }
}

/* ====================================================================== */
/* the LED wall light shows                                                 */
typedef struct Wall { int x, y, w, h; } Wall;

static void wall_rect(const Wall *W, int x, int y, int w, int h, uint8_t c)
{
    rect_clip(x, y, w, h, c, W->x, W->y, W->x + W->w, W->y + W->h);
}

static void run_flush(const Wall *W, Run *r)
{
    if (r->on) wall_rect(W, r->x, r->y, r->w, r->h, r->c);
    r->on = 0;
}

/* a column piece (x, y0 .. y1) of width w: joins the run when it is the run's
 * right-hand neighbour with the same rows and colour */
static void run_col(const Wall *W, Run *r, int x, int w, int y0, int y1, uint8_t c)
{
    if (y1 <= y0) return;
    if (r->on && r->c == c && r->y == y0 && r->h == y1 - y0 && r->x + r->w == x) { r->w += w; return; }
    run_flush(W, r);
    r->x = x; r->w = w; r->y = y0; r->h = y1 - y0; r->c = c; r->on = 1;
}

static void wall_circle(const Wall *W, int cx, int cy, int r, uint8_t c)
{
    int y;
    for (y = -r; y <= r; y++) {
        int dx = 0;
        while ((dx + 1) * (dx + 1) + y * y <= r * r + r) dx++;
        wall_rect(W, cx - dx, cy + y, 2 * dx + 1, 1, c);
    }
}

static void wall_heart(const Wall *W, int cx, int cy, int s, uint8_t c)
{
    /* two bumps and a point, from rows (clipped to the wall) */
    int y;
    for (y = 0; y < s * 2; y++) {
        int hw;
        if (y < s / 2 + 1) {
            int bump = s / 2 + 1, dy = bump - y, dx = 0;
            while ((dx + 1) * (dx + 1) + dy * dy <= bump * bump) dx++;
            wall_rect(W, cx - s / 2 - dx, cy - s + y, 2 * dx + 1, 1, c);
            wall_rect(W, cx + s / 2 - dx, cy - s + y, 2 * dx + 1, 1, c);
            continue;
        }
        hw = s + 1 - (y - s / 2) * (s + 1) / (s * 2 - s / 2);
        if (hw > 0) wall_rect(W, cx - hw, cy - s + y, 2 * hw + 1, 1, c);
    }
}

static void wall_skull(const Wall *W, int cx, int cy, int s, uint8_t c, uint8_t dark)
{
    wall_circle(W, cx, cy, s, c);
    wall_rect(W, cx - s / 2 - 1, cy + s - 1, s + 3, s / 2 + 1, c);
    wall_rect(W, cx - s / 2 - 1, cy - 1, s / 2 + 1, s / 2 + 1, dark);
    wall_rect(W, cx + 1, cy - 1, s / 2 + 1, s / 2 + 1, dark);
    wall_rect(W, cx, cy + s / 2, 1, 2, dark);
}

const int8_t concert_hill[100] = {
    0, 0, 1, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 2, 1, 1, 0, -1, -1, -2, -3, -3, -4, -4, -4,
    -4, -4, -4, -4, -3, -3, -2, -1, -1, 0, 1, 1, 2, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 1, 0,
    0, -1, -2, -3, -3, -4, -4, -4, -4, -4, -4, -4, -4, -3, -2, -2, -1, 0, 0, 1, 2, 2, 3, 3, 3,
    4, 3, 3, 3, 2, 2, 1, 0, 0, -1, -2, -2, -3, -4, -4, -4, -4, -4, -4, -4, -4, -3, -3, -2, -1
};

/* part: 0 the whole show; (G2-CO, CLITE_HALF: the kept picture is built over two ticks) 1 its first half, 2 the
 * rest: the flames split by flame, the waves and the hills by column (the same pixels), any other show is drawn whole
 * in part 1; the dim comes last. Part 2 has the beams and the truss to draw too: about a third of the flames and the
 * waves, so both ticks cost the same */
#define SPLIT_SHOW(s) ((s) == SHOW_FLAMES || (s) == SHOW_WAVES || (s) == SHOW_FIELDS)
static void draw_show_part(const StageView *v, const Wall *W, int m, int part)
{
    const ConcertGenre *g = &concert_genres[v->genre];
    uint8_t c0 = PAL_PAINT(g->c0, 1), c1 = PAL_PAINT(g->c1, 2), c2 = PAL_PAINT(g->c2, 2);
    uint8_t c0d = PAL_PAINT(g->c0, 0), bg = PAL_RAMP(RAMP_STONE, 0);
    int t = (int)v->t, i, k, pulse = v->kick > 0 ? v->kick : 0;
    int lit = v->lights;
    int cx = W->x + W->w / 2, cy = W->y + W->h / 2;
    if (STILL(m)) plat_rect(W->x, W->y, W->w, W->h, bg);
    if (lit <= 0 || !LIVE(m)) return;
    if (part == 2 && !SPLIT_SHOW(g->show)) return;
    switch (g->show) {
    case SHOW_HEARTS: {
        int s = W->h / 6 + (pulse > 2 ? 2 : 0);
        for (i = 0; i < 7; i++) {
            int hx = W->x + W->w * (2 * i + 1) / 14, hy = cy + ui_wave(t + i * 9, 45, W->h / 6);
            uint8_t c = (i + t / 8) % 3 == 0 ? c0 : (i + t / 8) % 3 == 1 ? c1 : c2;
            wall_heart(W, hx, hy, s - (i & 1) * 2, c);
        }
        break; }
    case SHOW_EQ: case SHOW_PIXELS: {
        int bars = g->show == SHOW_EQ ? 16 : 12, bw = W->w / bars;
        for (i = 0; i < bars; i++) {
            int lvl = (int)(hash2((uint32_t)(t / 4), (uint32_t)i) % (uint32_t)(W->h - 4));
            int cells, ch = g->show == SHOW_PIXELS ? bw : 4;
            lvl = lvl / 2 + W->h / 4 + (pulse * W->h) / 12;
            cells = lvl / ch;
            for (k = 0; k < cells; k++) {
                uint8_t c = k * ch > W->h * 2 / 3 ? c1 : k * ch > W->h / 3 ? c2 : c0;
                if (g->show == SHOW_PIXELS && ((hash2((uint32_t)(t / 8 + k), (uint32_t)i) & 3) == 0))
                    c = PAL_PAINT(PAINT_WHITE, 2);
                wall_rect(W, W->x + i * bw + 1, W->y + W->h - (k + 1) * ch, bw - 2, ch - 1, c);
            }
        }
        break; }
    case SHOW_SKYLINE: {
        wall_circle(W, W->x + W->w * 3 / 4, W->y + W->h / 3, W->h / 6, c1);
        for (i = 0; i < 10; i++) {
            int bx = W->x + i * W->w / 10, bh = W->h / 3 + (int)(hash2((uint32_t)i, 3u) % (uint32_t)(W->h / 2));
            wall_rect(W, bx, W->y + W->h - bh, W->w / 10 - 1, bh, c0d);
            for (k = 0; k < bh / 5; k++) {
                if ((hash2((uint32_t)(i * 31 + k), (uint32_t)(t / 20)) & 3) == 0) continue;
                wall_rect(W, bx + 2, W->y + W->h - bh + 3 + k * 5, 2, 2, c1);
                wall_rect(W, bx + W->w / 10 - 6, W->y + W->h - bh + 3 + k * 5, 2, 2, c2);
            }
        }
        break; }
    case SHOW_STARS: case SHOW_NOTES: {
        int t3 = t / 3, fast = STEP_T_OK(t);
        WaveStep nw;
        memset(&nw, 0, sizeof(nw));
        if (fast) ws_init(&nw, t, 30, 5);
        for (i = 0; i < 18; i++) {
            uint32_t r = hash2((uint32_t)i, 9u);
            int sx = W->x + 3 + (int)(r % (uint32_t)(W->w - 6));
            int sy = W->y + 3 + (int)((r >> 10) % (uint32_t)(W->h - 6));
            if (g->show == SHOW_NOTES) {
                int wv = fast ? ws_val(&nw, 3) : ui_wave(t + i * 5, 30, 3);
                sy = W->y + W->h - 2 - (int)(((r >> 10) + (uint32_t)t / 2) % (uint32_t)(W->h + 6));
                concert_note_glyph(sx + wv, sy, (i & 1) ? c1 : c2);
            } else {
                ui_sparkle(sx, sy, (t3 + (int)r) & 15, (i & 1) ? c1 : PAL_PAINT(PAINT_WHITE, 2));
            }
            if (fast) ws_next(&nw);
        }
        if (g->show == SHOW_STARS) {
            int mx = W->x + W->w / 5, my = W->y + W->h / 3, mr = W->h / 5;
            wall_circle(W, mx, my, mr, PAL_PAINT(PAINT_LEMON, 2));
            wall_circle(W, mx + mr / 2, my - mr / 3, mr, bg);
        }
        break; }
    case SHOW_SPOTS: {
        for (i = 0; i < 6; i++) {
            int sx = cx + ui_wave(t + i * 40, 160 + i * 20, W->w / 2 - 8);
            int sy = cy + ui_wave(t + i * 25, 120, W->h / 3);
            wall_circle(W, sx, sy, W->h / 5 + (i & 1) * 2, i % 3 == 0 ? c0 : i % 3 == 1 ? c1 : c2);
        }
        break; }
    case SHOW_DISCO: {
        int cs = W->h / 4, nx = W->w / cs + 1, ny = 4;
        for (k = 0; k < ny; k++)
            for (i = 0; i < nx; i++) {
                uint32_t r = hash2((uint32_t)(i + k * 17), (uint32_t)(t / (opt_get(OPT_REDUCE_FLASH) ? 48 : 8)));
                uint8_t c = (r & 3) == 0 ? c0 : (r & 3) == 1 ? c1 : (r & 3) == 2 ? c2 : bg;
                wall_rect(W, W->x + i * cs + 1, W->y + k * cs + 1, cs - 2, cs - 2, c);
            }
        break; }
    case SHOW_WAVES: {
        /* four layers, each a column of 4 px from its wave down to the bottom,
         * the later layers over the earlier ones. Drawn column by column, each
         * layer only where no later layer covers it (from its top down to the
         * highest later top), and neighbouring columns with the same piece
         * merged: the same pixels in far fewer and shorter rects, and the
         * waves stepped (no ui_wave call) */
        WaveStep ws[4];
        Run run[4];
        int8_t top10[4][10];                         /* the columns repeat every 120 / 12 = 10 */
        int base[4], bot = W->y + W->h, j, i10 = 0;
        const uint8_t cl[4] = { c2, c1, c0, c0d };
        memset(run, 0, sizeof(run));
        for (k = 0; k < 4; k++) {
            base[k] = W->y + W->h * (k + 1) / 5;
            ws_init(&ws[k], t * 2 + k * 50, 120, 12);
            for (j = 0; j < 10; j++) { top10[k][j] = (int8_t)ws_val(&ws[k], 3); ws_next(&ws[k]); }
        }
        j = W->w / 6 * 4;                            /* the first column of part 2 (a multiple of 4) */
        i10 = part == 2 ? j / 4 % 10 : 0;
        for (i = part == 2 ? j : 0; i < (part == 1 ? j : W->w); i += 4) {
            int top[4], m = bot;
            for (k = 0; k < 4; k++) top[k] = base[k] + top10[k][i10];
            if (++i10 == 10) i10 = 0;
            for (k = 3; k >= 0; k--) {
                run_col(W, &run[k], W->x + i, 4, top[k], m, cl[k]);
                if (top[k] < m) m = top[k];
            }
        }
        for (k = 0; k < 4; k++) run_flush(W, &run[k]);
        break; }
    case SHOW_GLASS: {
        int pw = W->w / 8, ph = W->h / 2;
        for (k = 0; k < 2; k++)
            for (i = 0; i < 8; i++) {
                int glow = ((i * 3 + k * 5 + t / 12) % 16) == 0;
                uint8_t c = (i + k) % 3 == 0 ? c0 : (i + k) % 3 == 1 ? c1 : c2;
                if (glow) c = PAL_PAINT(PAINT_WHITE, 2);
                ui_round_rect(W->x + i * pw + 2, W->y + k * ph + 2, pw - 4, ph - 4, k ? 1 : 4, c);
            }
        break; }
    case SHOW_GRID: {
        int hz = W->y + W->h / 2, sr = W->h / 3;
        for (k = 0; k <= sr; k++) {
            int dx = 0;
            while ((dx + 1) * (dx + 1) + k * k <= sr * sr) dx++;
            if ((k % 4) == 3) continue;                    /* sun stripes */
            wall_rect(W, cx - dx, hz - k, 2 * dx + 1, 1, k > sr / 2 ? c1 : c0);
        }
        wall_rect(W, W->x, hz, W->w, W->h - W->h / 2, PAL_RAMP(RAMP_VAPE, 0));
        for (k = 0; k < 5; k++) {
            int yy = hz + 1 + ((k * k * 3 + t / 2) % (W->h / 2));
            wall_rect(W, W->x, yy, W->w, 1, c2);
        }
        for (i = -6; i <= 6; i++) plat_line(cx + i * 6, hz, cx + i * W->w / 6, W->y + W->h - 1, c2);
        break; }
    case SHOW_BATS: {
        int mr = W->h / 3;
        wall_circle(W, cx, cy, mr, PAL_PAINT(PAINT_LAVENDER, 2));
        for (i = 0; i < 7; i++) {
            int bx = W->x + (int)((uint32_t)(t * (2 + i % 3) / 2 + i * 41) % (uint32_t)W->w);
            int by = W->y + 6 + (i * 13) % (W->h - 12) + ui_wave(t + i * 11, 24, 3);
            int flap = ((t / 3 + i) & 1) ? 2 : -1;
            wall_rect(W, bx - 1, by, 3, 2, PAL_RAMP(RAMP_VAPE, 0));
            plat_line(bx - 1, by, bx - 5, by - flap, PAL_RAMP(RAMP_VAPE, 0));
            plat_line(bx + 1, by, bx + 5, by - flap, PAL_RAMP(RAMP_VAPE, 0));
        }
        break; }
    case SHOW_FLAMES: {
        /* tongues of fire: each row narrower towards the tip, flickering.
         * Per row pair the half width hw = K * (fh - yy) / fh, the colour step
         * f = yy * 8 / fh, the sway amplitude 1 + yy / 10 and the sway itself
         * are stepped (quotient + remainder) instead of divided, and row pairs
         * whose outer and inner bars are both the same as the pair below are
         * one taller bar (each flushed pair: outer bar first, inner bar over
         * it, as row by row; a flame is finished before the next one) */
        static const uint8_t f47[8] = { 0, 0, 1, 1, 2, 2, 3, 4 };   /* f * 4 / 7 */
        /* (G2-CO, CLITE_FLAMES) fewer and wider flames of taller bars: 6 flames, a bar every 4 rows */
        int lite = (v->lite & CLITE_FLAMES) != 0, nf = lite ? 6 : 9, st = lite ? 4 : 2;
        int fw = W->w / nf, kw = fw / 2 + 1, t3 = t / 3, h3 = W->h / 3, h23 = W->h * 2 / 3;
        for (i = part == 2 ? nf * 2 / 3 : 0; i < (part == 1 ? nf * 2 / 3 : nf); i++) {
            int fx = W->x + fw * i + fw / 2;
            int fh = h23 + (int)(hash2((uint32_t)t3, (uint32_t)i) % (uint32_t)h3) + pulse;
            int yy, hq, hr, dq, dr, f = 0, fr = 0, fq, frr, amp = 1, d10 = 0;
            Run ro, ri;
            WaveStep sw;
            if (fh <= 0) continue;
            hq = kw; hr = 0;                         /* K * fh / fh */
            dq = st * kw / fh; dr = st * kw - dq * fh;   /* per step the numerator loses st * K */
            fq = 8 * st / fh; frr = 8 * st - fq * fh;    /* ... and f's gains 8 * st */
            ws_init(&sw, t * 2 + i * 23, 40, 3 * st);
            memset(&ro, 0, sizeof(ro));
            memset(&ri, 0, sizeof(ri));
            for (yy = 0; yy < fh; yy += st) {
                int hw = hq, sway = ws_val(&sw, amp), y = W->y + W->h - yy - st;
                if (hw > 0) {
                    uint8_t co = PAL_RAMP(RAMP_LAVA, DOOMO_CLAMP(5 - f47[f], 1, 7));
                    uint8_t cn = PAL_RAMP(RAMP_LAVA, DOOMO_CLAMP(7 - f47[f], 2, 7));
                    int ox = fx - hw + sway, nx = fx - hw / 2 + sway, inner = hw > 2;
                    if (ro.on && ro.y == y + st && ro.x == ox && ro.w == 2 * hw && ro.c == co &&
                        (inner ? ri.on && ri.x == nx && ri.w == hw && ri.c == cn : !ri.on)) {
                        ro.y = y; ro.h += st;
                        if (inner) { ri.y = y; ri.h += st; }
                    } else {
                        run_flush(W, &ro);
                        run_flush(W, &ri);
                        ro.x = ox; ro.y = y; ro.w = 2 * hw; ro.h = st; ro.c = co; ro.on = 1;
                        if (inner) { ri.x = nx; ri.y = y; ri.w = hw; ri.h = st; ri.c = cn; ri.on = 1; }
                    }
                } else {
                    run_flush(W, &ro);
                    run_flush(W, &ri);
                }
                hq -= dq; hr -= dr;
                if (hr < 0) { hr += fh; hq--; }
                f += fq; fr += frr;
                if (fr >= fh) { fr -= fh; f++; }
                d10 += st;
                if (d10 >= 10) { d10 -= 10; amp++; }
                ws_next(&sw);
            }
            run_flush(W, &ro);
            run_flush(W, &ri);
        }
        break; }
    case SHOW_SKULLS: {
        for (i = 0; i < 5; i++) {
            int sx = W->x + W->w * (2 * i + 1) / 10;
            int sy = cy + ((((t / 4) + i) & 1) ? -2 : 2) - (pulse > 2 && (i & 1) ? 3 : 0);
            wall_skull(W, sx, sy - 2, W->h / 6, (i & 1) ? c1 : PAL_RAMP(RAMP_BONE, 6), bg);
        }
        break; }
    case SHOW_GEARS: {
        for (i = 0; i < 3; i++) {
            int gx = W->x + W->w * (i + 1) / 4, gy = cy + (i == 1 ? 3 : -3), r = W->h / 4 + (i == 1 ? 3 : 0);
            int a = (i & 1 ? -t : t) * 16;
            wall_circle(W, gx, gy, r, i == 1 ? c0 : PAL_RAMP(RAMP_STEEL, 4));
            wall_circle(W, gx, gy, r / 3, bg);
            for (k = 0; k < 8; k++) {
                int ang = (a + k * 512) & 4095;
                int tx = gx + (int)((fx_cos(ang) * (r + 2)) >> 16), ty = gy + (int)((fx_sin(ang) * (r + 2)) >> 16);
                wall_rect(W, tx - 2, ty - 2, 4, 4, i == 1 ? c0 : PAL_RAMP(RAMP_STEEL, 4));
            }
        }
        if (pulse > 3) wall_rect(W, W->x, W->y, W->w, 2, c1);
        break; }
    case SHOW_FIELDS: {
        /* three rolling hills of 3 px columns, the later ones over the earlier
         * ones: drawn like the waves (only what stays visible, neighbouring
         * columns merged, the hills stepped) */
        /* ui_wave(12 * i, 400, 4), the hills' outline every 3 px: 100 columns a turn, hill k 25 * k further on
         * (concert_hills_equal_ui_wave) */
        Run run[3];
        int base[3], bot = W->y + W->h, t10 = t / 10, at[3], j = part == 2 ? W->w / 6 * 3 : 0;   /* the first column */
        const uint8_t cl[3] = { PAL_RAMP(RAMP_GRASS, 5), PAL_RAMP(RAMP_GRASS, 4), PAL_RAMP(RAMP_GRASS, 3) };
        memset(run, 0, sizeof(run));
        if (part != 2) wall_circle(W, W->x + W->w / 5, W->y + W->h / 3, W->h / 6, PAL_PAINT(PAINT_LEMON, 2));
        for (k = 0; k < 3; k++) {
            base[k] = W->y + W->h * (k + 2) / 6;
            at[k] = (k * 25 + j / 3) % 100;
        }
        for (i = j; i < (part == 1 ? W->w / 6 * 3 : W->w); i += 3) {
            int top[3], m = bot;
            for (k = 0; k < 3; k++) { top[k] = base[k] + concert_hill[at[k]]; if (++at[k] == 100) at[k] = 0; }
            for (k = 2; k >= 0; k--) {
                run_col(W, &run[k], W->x + i, 3, top[k], m, cl[k]);
                if (top[k] < m) m = top[k];
            }
        }
        for (k = 0; k < 3; k++) run_flush(W, &run[k]);
        for (i = 0; i < 9 && part != 1; i++) {
            int fx = W->x + 6 + i * (W->w - 12) / 8, fy = W->y + W->h - 5 - (i & 1) * 4;
            wall_rect(W, fx, fy - 1 + ((t10 + i) & 1), 3, 3, i & 1 ? c0 : c1);
        }
        break; }
    default: break;
    }
    /* dim the wall while the lights come up */
    if (lit < 16 && !(part == 1 && SPLIT_SHOW(g->show))) plat_shade_rect(W->x, W->y, W->w, W->h, 15 - (16 - lit) * 3 / 4);
    (void)c0d;
}

static void draw_show(const StageView *v, const Wall *W, int m)
{
    draw_show_part(v, W, m, 0);
}

/* ====================================================================== */
/* stage                                                                    */
/* (G2-CO) the Dreamland's clouds drift (one pixel every 3 ticks, 840 ticks round): they are live parts, the rows
 * [y0, y1) of them (the stage's kept rows on one side, the rows below on the other). Returns 1 when a cloud's box
 * reaches the wall frame or a speaker box: those are drawn over the clouds, so the live pass draws them again. */
#if !defined(DOOMO_PLATFORM_PS1)
extern void (*ur_tap)(int, int, int, int, uint8_t);   /* ui_raster.c: every rect of a shape */
/* the two clips a cloud needs: the kept rows [0, R) or the rows below them (R: keep_rows(), the wall frame's foot,
 * worked out from the screen as concert_layout() does: no state of their own, so no byte of RAM) */
static int tap_rows(void)
{
    int h = plat_screen_h(), big = h >= 200;
    return h * 62 / 100 - (big ? 44 : 34) + 3;
}
static void tap_above(int x, int y, int w, int h, uint8_t c)
{
    int r = tap_rows();
    if (y + h > r) h = r - y;
    if (w > 0 && h > 0) plat_rect(x, y, w, h, c);
}
static void tap_below(int x, int y, int w, int h, uint8_t c)
{
    int r = tap_rows();
    if (y < r) { h -= r - y; y = r; }
    if (w > 0 && h > 0) plat_rect(x, y, w, h, c);
}
#endif

static int box_meets(int ax0, int ay0, int ax1, int ay1, int bx0, int by0, int bx1, int by1)
{
    return ax0 < bx1 && bx0 < ax1 && ay0 < by1 && by0 < ay1;
}

#if !defined(DOOMO_PLATFORM_PS1)
/* A cloud's two ellipses as masks (plat_ext.h plat_mask_rows), its box at (x, y), only the screen rows [y0, y1):
 * [colour][column of 16 pixels][row]. The test concert_cloud_masks_equal_the_ellipses prints and checks them. */
const uint16_t concert_cloud_mask[2][2][12] = {
    { { 0xF800, 0xFFC0, 0xFFF0, 0xFFF8, 0xFFFC, 0xFFFC, 0xFFFC, 0xFFF8, 0xFFF0, 0xFFC0, 0xF800, 0x0000 },
      { 0x0003, 0x007F, 0x01FF, 0x03FF, 0x07FF, 0x07FF, 0x07FF, 0x03FF, 0x01FF, 0x007F, 0x0003, 0x0000 } },
    { { 0x0000, 0x0000, 0x0000, 0x07C0, 0x7FFC, 0xFFFE, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0x7FFC, 0x07C0 },
      { 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0001, 0x0001, 0x0001, 0x0000, 0x0000, 0x0000 } }
};
static int cloud_masks(int x, int y, int y0, int y1, const StagePal *p)
{
    int c, k, top = y0 > y ? y0 - y : 0, n = DOOMO_MIN(12, y1 - y) - top;
    if (x < 0 || x + 32 > plat_screen_w() || n <= 0) return 0;
    for (c = 0; c < 2; c++)
        for (k = 0; k < 2; k++)
            if (!plat_mask_rows(x + k * 16, y + top, concert_cloud_mask[c][k] + top, n, c ? p->prop0 : p->prop1))
                return 0;                            /* (never after a first 1: it depends on the frame only) */
    return 1;
}
#endif

static int draw_clouds(const StageView *v, const StageLayout *L, const StagePal *p, int y0, int y1)
{
    int i, hit = 0, sw = L->big ? 26 : 18, sh = L->big ? 26 : 18;
    int fx0 = L->wall_x - 3, fy0 = L->wall_y - 3, fx1 = L->wall_x + L->wall_w + 3, fy1 = L->wall_y + L->wall_h + 3;
    int sl = DOOMO_MAX(0, L->wall_x - sw - 2), sr = DOOMO_MIN(L->wall_x + L->wall_w + 2, L->w - sw);
    int sy0 = L->floor_y - 2 * sh, sy1 = L->floor_y;
#if !defined(DOOMO_PLATFORM_PS1)
    void (*prev)(int, int, int, int, uint8_t) = ur_tap;
    if (y1 < L->h) ur_tap = tap_above;                  /* [0, R): keep_half */
    else if (y0 > 0) ur_tap = tap_below;                /* [R, h): keep_stage */
#endif
    for (i = 0; i < 5; i++) {
        int cxx = (i * 67 + (int)v->t / 3) % (L->w + 40) - 20;
        int cyy = L->wall_y + 4 + (i * 23) % (L->floor_y - L->wall_y - 10);
        int bx0 = cxx - 14, by0 = cyy - 5, bx1 = cxx + 13, by1 = cyy + 7;     /* both ellipses' box */
        if (cxx > L->wall_x - 8 && cxx < L->wall_x + L->wall_w + 8) continue;
        if (by0 < y1 && by1 > y0) {
#if !defined(DOOMO_PLATFORM_PS1)
            if (cloud_masks(bx0, by0, y0, y1, p)) { }
            else
#endif
            {
                ui_fill_ellipse(cxx, cyy, 12, 5, p->prop1);
                ui_fill_ellipse(cxx - 6, cyy + 2, 8, 4, p->prop0);
            }
        }
        if (box_meets(bx0, by0, bx1, by1, fx0, fy0, fx1, fy1) || box_meets(bx0, by0, bx1, by1, sl, sy0, sl + sw, sy1) ||
            box_meets(bx0, by0, bx1, by1, sr, sy0, sr + sw, sy1))
            hit = 1;
    }
#if !defined(DOOMO_PLATFORM_PS1)
    ur_tap = prev;
#endif
    return hit;
}

static int draw_backdrop(const StageView *v, const StageLayout *L, const StagePal *p, int m)
{
    int i, y0 = 0, band = L->floor_y / 4;
    if (!STILL(m))                              /* the props' phase is part of the still key */
        return v->stage == STAGE_DREAMLAND ? draw_clouds(v, L, p, 0, L->h) : 0;
    for (i = 0; i < 4; i++) {
        int y1 = i == 3 ? L->floor_y : y0 + band;
        plat_rect(0, y0, L->w, y1 - y0, p->sky[i]);
        if (i < 3) cspan(0, L->w, y1 - 1, 2, p->sky[i + 1]);
        y0 = y1;
    }
    /* theme props behind the wall */
    switch (v->stage) {
    case STAGE_SUGAR_BOWL:
        for (i = 0; i < 2; i++) {
            int px = i ? L->w - L->wall_x / 2 - 4 : L->wall_x / 2 - 4, k;
            plat_rect(px, L->wall_y, 9, L->floor_y - L->wall_y, PAL_PAINT(PAINT_WHITE, 2));
            for (k = L->wall_y + ((int)(v->t / 4) % 8) - 8; k < L->floor_y; k += 8)
                rect_clip(px, k, 9, 3, PAL_PAINT(PAINT_BUBBLEGUM, 1), 0, L->wall_y, L->w, L->floor_y);
            ui_fill_circle(px + 4, L->wall_y - 2, 6, PAL_PAINT(PAINT_BUBBLEGUM, 2));
            ui_sparkle(px + 4, L->wall_y - 10, (int)(v->t / 2 + i * 7) & 15, PAL_PAINT(PAINT_LEMON, 2));
        }
        break;
    case STAGE_DISCO_INFERNO: break;            /* the ball hangs from the truss */
    case STAGE_GRAVEYARD:
        for (i = 0; i < 4; i++) {
            int gx = i < 2 ? 6 + i * 14 : L->w - 20 - (i - 2) * 14, gy = L->floor_y - 4;
            ui_round_rect(gx, gy - 16 - (i & 1) * 4, 11, 18 + (i & 1) * 4, 4, p->prop0);
            plat_rect(gx + 5, gy - 12 - (i & 1) * 4, 1, 6, p->prop1);
            plat_rect(gx + 3, gy - 10 - (i & 1) * 4, 5, 1, p->prop1);
        }
        cspan(0, L->w, L->floor_y - 6, 6, PAL_RAMP(RAMP_MINT, 5));
        break;
    case STAGE_HELLFIRE:
        for (i = 0; i < 2; i++) {
            int bx = i ? L->w - 14 : 14, by = L->floor_y - 4, k;
            plat_rect(bx - 4, by - 10, 9, 10, PAL_RAMP(RAMP_STEEL, 1));
            plat_rect(bx - 6, by - 12, 13, 3, PAL_RAMP(RAMP_STEEL, 3));
            for (k = 0; k < 4; k++)
                ui_fill_circle(bx + ui_wave((int)v->t + k * 9 + i * 20, 12, 1), by - 15 - k * 4,
                               4 - k, PAL_RAMP(RAMP_LAVA, 3 + k));
        }
        break;
    case STAGE_DREAMLAND:
        if (LIVE(m)) return draw_clouds(v, L, p, 0, L->h);
        break;
    }
    return 0;
}

/* the synthwave grid's and the bats' lines leave the wall and can reach the speakers (drawn after the show): over a
 * kept picture those shows draw the speakers again, whole (G2-CO; so does a Dreamland cloud on a speaker box) */
static int lines_out(const StageView *v)
{
    int show = concert_genres[v->genre].show;
    return show == SHOW_GRID || show == SHOW_BATS;
}

#if !defined(DOOMO_PLATFORM_PS1)
/* ui_fill_circle(cx, cy, r, c) for r <= 7 as masks (plat_ext.h plat_mask_rows), 16 columns from cx - 7; row r is the
 * middle (concert_discs_equal_the_circles) */
const uint16_t concert_disc[8][15] = {
    { 0x0000 },
    { 0x0080, 0x01C0, 0x0080 },
    { 0x01C0, 0x03E0, 0x03E0, 0x03E0, 0x01C0 },
    { 0x01C0, 0x03E0, 0x07F0, 0x07F0, 0x07F0, 0x03E0, 0x01C0 },
    { 0x01C0, 0x07F0, 0x07F0, 0x0FF8, 0x0FF8, 0x0FF8, 0x07F0, 0x07F0, 0x01C0 },
    { 0x01C0, 0x07F0, 0x0FF8, 0x0FF8, 0x1FFC, 0x1FFC, 0x1FFC, 0x0FF8, 0x0FF8, 0x07F0, 0x01C0 },
    { 0x01C0, 0x07F0, 0x0FF8, 0x1FFC, 0x1FFC, 0x3FFE, 0x3FFE, 0x3FFE, 0x1FFC, 0x1FFC, 0x0FF8, 0x07F0, 0x01C0 },
    { 0x01C0, 0x0FF8, 0x1FFC, 0x3FFE, 0x3FFE, 0x3FFE, 0x7FFF, 0x7FFF, 0x7FFF, 0x3FFE, 0x3FFE, 0x3FFE, 0x1FFC, 0x0FF8, 0x01C0 }
};
static int circle_masked(int cx, int cy, int r, uint8_t c)
{
    return r >= 1 && r <= 7 && plat_mask_rows(cx - 7, cy - r, concert_disc[r], 2 * r + 1, c);
}
#endif
static void fill_circle(int cx, int cy, int r, uint8_t c)
{
#if !defined(DOOMO_PLATFORM_PS1)
    if (circle_masked(cx, cy, r, c)) return;
#endif
    ui_fill_circle(cx, cy, r, c);
}

static void draw_speakers(const StageView *v, const StageLayout *L, int m)
{
    int i, k, sw = L->big ? 26 : 18, sh = L->big ? 26 : 18;
    if (m == SP_LIVE && lines_out(v)) m = SP_ALL;
    for (i = 0; i < 2; i++) {
        int x = i ? L->wall_x + L->wall_w + 2 : L->wall_x - sw - 2;
        if (x < 0) x = 0;
        if (x + sw > L->w) x = L->w - sw;
        for (k = 0; k < 2; k++) {
            int y = L->floor_y - (k + 1) * sh, r = sh / 3 + (v->kick > 2 ? 1 : 0);
            if (STILL(m)) {
                ui_round_rect(x, y, sw, sh - 1, 2, PAL_RAMP(RAMP_STONE, 1));
                ui_frame(x, y, sw, sh - 1, PAL_RAMP(RAMP_STONE, 0));
            }
            /* the cones: still at rest (the still pass's view has no kick), drawn again bigger on a kick */
            if (!STILL(m) && v->kick <= 2) continue;
            fill_circle(x + sw / 2, y + sh / 2, r, PAL_RAMP(RAMP_STONE, 0));
            fill_circle(x + sw / 2, y + sh / 2, r / 2, PAL_RAMP(RAMP_STONE, 3));
            plat_rect(x + sw / 2 - 1, y + sh / 2 - 1, 1, 1, PAL_RAMP(RAMP_STONE, 5));
        }
    }
}

static void draw_truss(const StageView *v, const StageLayout *L, int m)
{
    const ConcertGenre *g = &concert_genres[v->genre];
    int i, th = L->truss_h, x;
    uint8_t s0 = PAL_RAMP(RAMP_STEEL, 2), s1 = PAL_RAMP(RAMP_STEEL, 4), s2 = PAL_RAMP(RAMP_STEEL, 6);
    if (STILL(m)) {
        plat_rect(0, 0, L->w, th - 3, PAL_RAMP(RAMP_STONE, 0));
        plat_rect(0, 1, L->w, 1, s1);
        plat_rect(0, th - 5, L->w, 1, s1);
        for (x = -4; x < L->w; x += 8) {
            plat_line(x, 1, x + 4, th - 5, s0);
            plat_line(x + 4, th - 5, x + 8, 1, s0);
        }
        plat_rect(0, 0, L->w, 1, s2);
    }
    if (!LIVE(m)) return;
    /* lamps: flash on the beat, colour of the genre. Lamp i hangs at x =
     * w * (2i + 1) / 12 (the beams start there too); SP6: that x, the phase
     * (t / 8 + i) % 3 and i % 3 are stepped, no division per lamp */
    {
        uint32_t ph = mod3(v->t / 8u);
        int i3 = 0;
        DivStep lxs;
        ds_init(&lxs, L->w, 12, 2 * L->w);
        for (i = 0; i < 6; i++, ds_next(&lxs)) {
            int lx = lxs.q, ly = L->truss_h - 1, on = v->lights > 0 && (ph != 0 || v->kick > 0);
            uint8_t c = i3 == 0 ? PAL_PAINT(g->c0, 2) : i3 == 1 ? PAL_PAINT(g->c1, 2) : PAL_PAINT(g->c2, 2);
            plat_rect(lx - 3, ly - 5, 7, 5, PAL_RAMP(RAMP_STONE, 0));
            plat_rect(lx - 2, ly - 1, 5, 2, on ? c : PAL_RAMP(RAMP_STONE, 2));
            if (on) plat_rect(lx - 1, ly - 1, 2, 1, PAL_WHITE);
            if (++ph == 3u) ph = 0;
            if (++i3 == 3) i3 = 0;
        }
    }
    /* disco ball for the disco stage */
    if (v->stage == STAGE_DISCO_INFERNO) {
        int bx = L->w / 2, by = th + 10, r = L->big ? 9 : 7, k;
        plat_rect(bx, th - 3, 1, 4, s1);
        ui_fill_circle(bx, by, r, PAL_PAINT(PAINT_SILVER, 1));
        for (k = -r; k <= r; k += 3)
            for (x = -r; x <= r; x += 3)
                if (x * x + k * k < r * r && (((x + k) / 3 + (int)(v->t / 4)) & 1))
                    plat_rect(bx + x, by + k, 2, 2, PAL_PAINT(PAINT_WHITE, 2));
        for (k = 0; k < 4; k++)
            ui_sparkle(bx + ui_wave((int)v->t * 3 + k * 50, 200, L->w / 2 - 10),
                       by + 10 + k * 9 + ui_wave((int)v->t + k * 30, 90, 6), ((int)v->t / 2 + k * 4) & 15,
                       PAL_PAINT(PAINT_WHITE, 2));
    }
}

static uint8_t disco_tile(const StagePal *p, int x, int y, uint32_t step)
{
    uint32_t r = hash2((uint32_t)(x + y * 40), step);
    return (r & 3) == 0 ? PAL_PAINT(PAINT_MAGENTA, 2) : (r & 3) == 1 ? PAL_PAINT(PAINT_CYAN, 2) :
           (r & 3) == 2 ? PAL_PAINT(PAINT_LEMON, 2) : p->floor1;
}

#if !defined(DOOMO_PLATFORM_PS1)
/* The disco floor's two rows of tiles, each one line copied down (plat_row_copies): the same pixels as the rects
 * (between the tiles the floor's own colour shows). The rows it covers: disco_rows(). 0: draw the rects. */
static int disco_floor(const StageView *v, const StageLayout *L, const StagePal *p)
{
    uint32_t line[240 / 4], step;
    uint8_t own[2][DISCO_TILES], (*col)[DISCO_TILES] = v->parts ? v->parts->tile : own;
    int x, y, n, cs = (L->stage_front - L->floor_y) / 2;
    if (v->stage != STAGE_DISCO_INFERNO || L->w != 240 || cs < 2) return 0;
    n = (L->w + cs - 1) / cs + 1;
    if (n > DISCO_TILES) return 0;
    step = v->t / (opt_get(OPT_REDUCE_FLASH) ? 48u : 8u);
    if (!v->parts || v->parts->tile_step != step + 1u) {        /* the colours change every 8 ticks */
        for (y = 0; y < 2; y++)
            for (x = 0; x < n; x++) col[y][x] = disco_tile(p, x, y, step);
        if (v->parts) v->parts->tile_step = step + 1u;
    }
    for (y = 0; y < 2; y++) {
        uint8_t *q = (uint8_t *)line, *end = q + L->w;
        const uint8_t *c = col[y];
        int k = y ? 0 : -(cs / 2);                /* the first tile's left edge */
        if (k < 0) { for (k += cs - 1; k > 0; k--) *q++ = *c; c++; if (q < end) *q++ = p->floor0; }
        while (q < end) {
            uint8_t cc = *c++;
            for (k = DOOMO_MIN(cs - 1, (int)(end - q)); k > 0; k--) *q++ = cc;
            if (q < end) *q++ = p->floor0;
        }
        if (!plat_row_copies(L->floor_y + y * cs + 1, cs - 1, line)) return 0;
    }
    return 1;
}
#endif

static void draw_floor(const StageView *v, const StageLayout *L, const StagePal *p, int m)
{
    int y, x, depth = L->stage_front - L->floor_y, i;
    if (STILL(m)) plat_rect(0, L->floor_y, L->w, depth, p->floor0);
    switch (v->stage) {
    case STAGE_DISCO_INFERNO: {
        int cs = depth / 2;
        uint32_t step = v->t / (opt_get(OPT_REDUCE_FLASH) ? 48u : 8u);
        if (m == SP_NOTILES) break;                  /* disco_floor() drew them */
#if !defined(DOOMO_PLATFORM_PS1)
        if (LIVE(m) && disco_floor(v, L, p)) break;
#endif
        for (y = 0; y < 2 && LIVE(m); y++)
            for (x = 0; x * cs < L->w + cs; x++) {
                uint8_t c = disco_tile(p, x, y, step);
                plat_rect(x * cs + (y ? cs / 2 : 0) - cs / 2, L->floor_y + y * cs + 1, cs - 1, cs - 1, c);
            }
        break; }
    case STAGE_HELLFIRE:
        if (STILL(m)) {
            for (x = 0; x < L->w; x += 6) plat_rect(x, L->floor_y, 1, depth, p->floor_line);
            for (y = L->floor_y + 3; y < L->stage_front; y += 4) plat_rect(0, y, L->w, 1, p->floor_line);
        }
        if (LIVE(m)) cspan(0, L->w, L->stage_front - 3, 3, PAL_RAMP(RAMP_LAVA, 4 + (v->kick > 0)));
        break;
    case STAGE_DREAMLAND:
        for (i = 0; i < 10 && STILL(m); i++)
            ui_fill_ellipse(i * L->w / 9, L->floor_y + depth / 2 + (i & 1) * 2, L->w / 14, depth / 2, p->floor1);
        break;
    default:
        if (!STILL(m)) break;
        plat_rect(0, L->floor_y, L->w, 2, p->floor1);
        for (y = L->floor_y + 4; y < L->stage_front; y += 4) plat_rect(0, y, L->w, 1, p->floor_line);
        for (y = 0; y < depth / 4; y++)
            for (x = (y * 37) % 29; x < L->w; x += 29 + y * 3)
                plat_rect(x, L->floor_y + y * 4 + 1, 1, 3, p->floor_line);
        break;
    }
    /* the house: dark seats below the stage, lit a little by the show */
    if (STILL(m)) {
        int top = L->stage_front + (L->big ? 7 : 5), hh = L->h - top;
        int hell = v->stage == STAGE_HELLFIRE;
        plat_rect(0, top, L->w, hh, hell ? PAL_RAMP(RAMP_BLOOD, 1) : PAL_RAMP(RAMP_VAPE, 1));
        cspan(0, L->w, top, hh / 3, hell ? PAL_RAMP(RAMP_BLOOD, 2) : PAL_RAMP(RAMP_VAPE, 2));
        cspan(0, L->w, top + hh / 3, hh / 3, hell ? PAL_RAMP(RAMP_BLOOD, 0) : PAL_RAMP(RAMP_VAPE, 0));
    }
    /* the front lip with footlights */
    if (STILL(m)) {
        plat_rect(0, L->stage_front, L->w, L->big ? 7 : 5, p->lip);
        plat_rect(0, L->stage_front, L->w, 1, ui_lighter(p->lip));
    }
    if (!LIVE(m)) return;
    for (x = 8, i = (int)(v->t / 6u); x < L->w; x += L->w / 8) {
        int on = v->lights > 4 && (((uint32_t)x / 8 + (uint32_t)i) & 1);
        plat_rect(x, L->stage_front + 1, 4, 2, on ? PAL_PAINT(PAINT_LEMON, 2) : PAL_RAMP(RAMP_STONE, 2));
    }
}

/* beams from the truss lamps to targets on the stage. f = (y - ay) * 256 / dy
 * is stepped instead of divided (SP6: a division per span was a third of the
 * beams' cost on the GBA): each step adds 3 * 256 to the numerator, i.e. q
 * to the quotient and r to the remainder, carrying once when the remainder
 * reaches dy (r < dy). Same f on every span, so the same spans. */
static void beam(int ax, int ay, int tx, int ty, int hw0, int hw1, uint8_t c, int y0, int y1)
{
    int y, step = 3, dy = ty - ay, f = 0, rem = 0, q, r, whole = y0 <= ay && y1 >= ty;
    if (dy <= 0) return;
    if (whole && plat_beam(ax, ay, tx, ty, hw0, hw1, c)) return;   /* the platform drew these same bands */
#if !defined(DOOMO_PLATFORM_PS1)
    if (!whole && plat_beam_rows(ax, ay, tx, ty, hw0, hw1, c, y0, y1)) return;
#endif
    q = step * 256 / dy;
    r = step * 256 - q * dy;
    for (y = ay; y < ty; y += step) {
        int cx = ax + (tx - ax) * f / 256, hw = hw0 + (hw1 - hw0) * f / 256;
        if (whole || (y >= y0 && y + step <= y1)) {
            cspan(cx - hw, cx + hw + 1, y, step, c);
        } else if (y + step > y0 && y < y1) {
            /* (G2-CO) a band cut by [y0, y1): its rows one by one, each with the parity of the band's first row */
            int x0 = cx - hw, x1 = cx + hw + 1, j;
            if ((x0 + y) & 1) x0++;
            for (j = 0; j < step; j++)
                if (y + j >= y0 && y + j < y1 && x1 > x0 + (j & 1))
                    plat_checker(x0 + (j & 1), y + j, x1 - x0 - (j & 1), 1, c);
        }
        f += q;
        rem += r;
        if (rem >= dy) { rem -= dy; f++; }
    }
}

static void draw_beams(const StageView *v, const StageLayout *L, int y0, int y1);

/* the wall frame */
static void wall_frame(const Wall *W)
{
    ui_round_rect(W->x - 3, W->y - 3, W->w + 6, W->h + 6, 3, PAL_RAMP(RAMP_STEEL, 1));
    plat_rect(W->x - 2, W->y - 3, W->w + 4, 1, PAL_RAMP(RAMP_STEEL, 4));
}

static void stage_parts(const StageView *v, const StageLayout *L, int m)
{
    StagePal p;
    Wall W;
    int i, cloud;
    stage_pal(v->stage, &p);
    cloud = draw_backdrop(v, L, &p, m);         /* (G2-CO) a live Dreamland cloud on the frame or a speaker */
    W.x = L->wall_x; W.y = L->wall_y; W.w = L->wall_w; W.h = L->wall_h;
    if (STILL(m) || cloud) wall_frame(&W);
    draw_show(v, &W, cloud ? m | SP_STILL : m);
    /* scanline sheen (over the show: it moves with it) */
    for (i = W.y + 1; i < W.y + W.h && LIVE(m); i += 3) cspan(W.x, W.x + W.w, i, 1, PAL_RAMP(RAMP_STONE, 1));
    draw_speakers(v, L, cloud ? SP_ALL : m);
    draw_floor(v, L, &p, m);
    draw_truss(v, L, m);
    if (LIVE(m)) draw_beams(v, L, 0, L->h);
}

/* beams sweep with the music: the rows [y0, y1) of them */
static void draw_beams(const StageView *v, const StageLayout *L, int y0, int y1)
{
    const ConcertGenre *g = &concert_genres[v->genre];
    uint32_t bt = v->t - (uint32_t)v->beam_dt;           /* (G2-CO) the beams' own time */
    int i;
    if (v->lights > 6) {
        /* SP6: lamp x, the two sweeps (2t + 70i on even lamps, 3t + 70i on
         * odd ones) and i % 3 stepped; the same targets and colours */
        int n = v->sec == SEC_CHORUS1 || v->sec == SEC_CHORUS2 || v->encore ? 6 : 4;
        int fast = STEP_T_OK(bt), i3 = 0;
        DivStep lxs;
        WaveStep sw[2];
        memset(sw, 0, sizeof(sw));
        ds_init(&lxs, L->w, 12, 2 * L->w);
        if (fast) { ws_init(&sw[0], (int)bt * 2, 260, 140); ws_init(&sw[1], (int)bt * 3 + 70, 260, 140); }
        for (i = 0; i < 6; i++, ds_next(&lxs), i3 = i3 == 2 ? 0 : i3 + 1) {
            int lx = lxs.q, ly = L->truss_h - 1, tx, c, wv = 0;
            if (fast) { wv = ws_val(&sw[i & 1], L->w / 2 - 10); ws_next(&sw[i & 1]); }
            if (n == 4 && (i == 1 || i == 4)) continue;
            tx = L->w / 2 + (fast ? wv : ui_wave((int)bt * (i & 1 ? 3 : 2) + i * 70, 260, L->w / 2 - 10));
            c = i3 == 0 ? PAL_PAINT(g->c0, 2) : i3 == 1 ? PAL_PAINT(g->c1, 2) : PAL_PAINT(g->c2, 2);
            beam(lx, ly + 1, tx, L->stage_front, 1, L->big ? 14 : 10, (uint8_t)c, y0, y1);
        }
    }
}

#if !defined(DOOMO_PLATFORM_PS1)    /* (the PS1 never bakes, and its retained stage lives in another overlay group) */
/* (G2-CO) The still key of a view: the stage theme and the phase of its backdrop props (the Sugar Bowl's
 * stripes and sparkles repeat every 32 ticks, the Hellfire braziers every 12; the Graveyard, the Disco
 * Inferno and the Dreamland have none: the Dreamland's clouds drift over 840 ticks, so they are live parts and
 * its still picture has none). */
int concert_stage_key(const StageView *v, uint32_t *key)
{
    switch (v->stage) {
    case STAGE_SUGAR_BOWL:   *key = (uint32_t)STAGE_SUGAR_BOWL << 8 | ((v->t / 2u) & 15u); return 1;
    case STAGE_HELLFIRE:     *key = (uint32_t)STAGE_HELLFIRE << 8 | (v->t % 12u); return 1;
    case STAGE_GRAVEYARD:
    case STAGE_DISCO_INFERNO:
    case STAGE_DREAMLAND:    *key = (uint32_t)v->stage << 8; return 1;
    default: return 0;
    }
}

/* the still parts of a key over the whole screen (the backdrop family below: the GBA build bakes every key) */
static void concert_stage_still(uint32_t key)
{
    StageView v;
    StageLayout L;
    uint32_t ph = key & 255u;
    memset(&v, 0, sizeof(v));
    v.stage = (int)(key >> 8);
    v.t = v.stage == STAGE_SUGAR_BOWL ? ph * 2u : ph;     /* a tick of that phase */
    concert_layout(&L);
    stage_parts(&v, &L, SP_STILL);
}

static int concert_stage_keys(uint32_t *out, int cap)
{
    static const uint8_t st[5] = { STAGE_SUGAR_BOWL, STAGE_HELLFIRE, STAGE_GRAVEYARD, STAGE_DISCO_INFERNO,
                                   STAGE_DREAMLAND };
    static const uint8_t ph[5] = { 16, 12, 1, 1, 1 };
    int i, k, n = 0;
    for (i = 0; i < 5; i++)
        for (k = 0; k < ph[i]; k++, n++)
            if (n < cap) out[n] = (uint32_t)st[i] << 8 | (uint32_t)k;
    return n;
}
const DoomoBackdrop concert_backdrop_family = { DOOMO_BACKDROP_CONCERT, concert_stage_still, concert_stage_keys, NULL };
#endif

#if !defined(DOOMO_PLATFORM_PS1)
/* ---- (G2-CO, CLITE_HALF) the LED wall, the truss's lamps and the beams above the wall's foot at 15 Hz ----------
 * The rows [0, R) (R: the wall frame's foot) of the stage are kept in the platform's buffer (plat_keep_rows) and
 * drawn anew every other tick, half of the next picture on each tick (the bake's rows and the show's first half; the
 * show's rest, the sheen, the lamps and the beams' top), so every tick costs about the same. Each picture is put
 * into two frames (the GBA's two pages); the rows below are drawn on every tick, at the kept picture's time (the
 * props' phase, the Dreamland's clouds and the beams, so they go on where the kept ones end). The synthwave grid's
 * and the bats' lines leave the wall but stay in the kept rows; they can cross the speakers' top rows, so with those
 * shows (and with a Dreamland cloud on the frame or a speaker) the speakers are drawn again whole below and the beams
 * from the speakers' top. The notes show is drawn whole on every tick: a note at the wall's foot reaches row R.
 * Pixel-changing (SPEED DEFAULTS, the owner's 2026-11-13 trade): the wall, the lamps, the beams, the props and the
 * clouds move at 15 Hz. */
static int keep_rows(const StageLayout *L) { return L->wall_y + L->wall_h + 3; }   /* (tap_rows() too) */

static int keep_ok(const StageView *v, const StageLayout *L)
{
    return (v->lite & CLITE_HALF) && v->keep && keep_rows(L) * L->w <= 16384 &&
           concert_genres[v->genre].show != SHOW_NOTES;
}

/* plat_frame_age() at the end of the stage from which the next picture's first half waits a tick (0.1 ms) */
#ifndef KEEP_LATE
#define KEEP_LATE 92
#endif

/* half 1 or 2 of the kept picture of tick tb (v's other fields: this tick's) into the platform's buffer */
static int keep_half(const StageView *v, const StageLayout *L, int half, uint32_t tb)
{
    StageView b = *v;
    PlatStageInfo info;
    uint32_t key;
    Wall W;
    int R = keep_rows(L), i;
    b.t = tb;
    if (!concert_stage_key(&b, &key) || !plat_stage_begin(DOOMO_BACKDROP_CONCERT, key, concert_stage_still, &info) ||
        !plat_keep_rows(PLAT_KEEP_DRAW, R))
        return 0;
    W.x = L->wall_x; W.y = L->wall_y; W.w = L->wall_w; W.h = L->wall_h;
    if (half == 1) {
        int cloud = 0;
        plat_stage_restore(0, 0, L->w, R);
        if (b.stage == STAGE_DREAMLAND) {
            StagePal p;
            stage_pal(b.stage, &p);
            cloud = draw_clouds(&b, L, &p, 0, R);
            if (cloud) wall_frame(&W);                   /* (the speakers: below, whole) */
        }
        draw_show_part(&b, &W, cloud ? SP_ALL : SP_LIVE, 1);
    } else {
        draw_show_part(&b, &W, SP_LIVE, 2);
        for (i = W.y + 1; i < W.y + W.h; i += 3) cspan(W.x, W.x + W.w, i, 1, PAL_RAMP(RAMP_STONE, 1));
        draw_truss(&b, L, SP_LIVE);
        draw_beams(&b, L, 0, R);
    }
    plat_keep_rows(PLAT_KEEP_END, R);
    return 1;
}

/* the stage of a kept frame: the kept rows put back, the rows below drawn; 0 when nothing is kept (yet) */
static int keep_stage(const StageView *v, const StageLayout *L)
{
    ConcertKeep *K = v->keep;
    StageView c;
    StagePal p;
    PlatStageInfo info;
    uint32_t key;
    int R = keep_rows(L), floor_m = SP_LIVE;
    if (K->half) {                                       /* the rest of the next picture: then it is shown */
        K->half = 0;
        K->have = (uint8_t)(plat_keep_rows(PLAT_KEEP_HELD, R) && keep_half(v, L, 2, K->tb));
        K->puts = 0;
        K->tc = K->tb;
    }
    if (!K->have || !plat_keep_rows(PLAT_KEEP_PUT, R)) {
        K->have = 0;
        return 0;
    }
    K->puts++;
    c = *v;
    c.t = K->tc;                                         /* the kept picture's time: the still rows below too */
    if (!concert_stage_key(&c, &key) || !plat_stage_begin(DOOMO_BACKDROP_CONCERT, key, concert_stage_still, &info)) {
        K->have = 0;
        return 0;
    }
    stage_pal(v->stage, &p);
    if (disco_floor(v, L, &p)) {                         /* the rows it covered need no still picture under them */
        int cs = (L->stage_front - L->floor_y) / 2, y = L->floor_y + cs;
        floor_m = SP_NOTILES;
        plat_stage_restore(0, R, L->w, L->floor_y + 1 - R);
        plat_stage_restore(0, y, L->w, 1);
        plat_stage_restore(0, y + cs, L->w, L->h - y - cs);
    } else {
        plat_stage_restore(0, R, L->w, L->h - R);
    }
    {
        /* the Dreamland's clouds below the kept rows, at the kept picture's time; a cloud on the frame or a speaker
         * box, and the grid's and the bats' lines, ask for the speakers whole (draw_speakers) */
        int whole = (c.stage == STAGE_DREAMLAND && draw_clouds(&c, L, &p, R, L->h)) || lines_out(v);
        /* a kicked speaker's cone, or the speakers drawn whole, reach up into the kept rows: the beams over them from
         * that row on (the kept rows there already hold these same beams, which draw the same pixels again) */
        int sh = L->big ? 26 : 18, top = whole ? L->floor_y - 2 * sh : L->floor_y - 2 * sh + sh / 2 - (sh / 3 + 1);
        draw_speakers(v, L, whole ? SP_ALL : SP_LIVE);
        draw_floor(v, L, &p, floor_m);
        c = *v;
        c.beam_dt = (int)(v->t - K->tc);                 /* the beams go on below the kept ones */
        draw_beams(&c, L, top < R ? top : R, L->h);
    }
    return 1;
}
#endif

void concert_draw_stage(const StageView *v, const StageLayout *L)
{
    PlatStageInfo info;
    uint32_t key;
    if (plat_draw_skipped()) return;                     /* (G2-CO) a catch-up tick shows nothing */
#if !defined(DOOMO_PLATFORM_PS1)
    /* (G2-CO) a platform that keeps the still parts puts them back in one copy; only what moves is drawn. The
     * whole picture is put back on every frame, so nothing drawn over it needs a record (no plat_stage_end) */
    if (concert_stage_key(v, &key) && plat_stage_begin(DOOMO_BACKDROP_CONCERT, key, concert_stage_still, &info)) {
        int keep = keep_ok(v, L);
        if (keep && keep_stage(v, L)) {
            ConcertKeep *K = v->keep;
            /* both frames have the kept picture: begin the next one (tick t + 1's) */
            /* (a tick whose drawing is late puts it off: the wall and the beams step a tick later, no frame is lost) */
            /* (the pyro, a cheer, the "ENCORE!" and the bow draw more than the song: the wall steps every third tick then) */
            /* (a choir draws more again: every fourth tick in its cheers) */
            int choir = v->cast->mode == CMODE_CHOIR;
            int hold = v->pyro > 0 || v->cheer > 0 || v->asks || v->sec == SEC_END ? 3 + choir : 2;
            if (K->puts >= hold && (plat_frame_age() < KEEP_LATE || K->puts >= 5) && keep_half(v, L, 1, v->t + 1u)) { K->tb = v->t + 1u; K->half = 1; K->have = 0; }
            return;
        }
        if (!plat_stage_begin(DOOMO_BACKDROP_CONCERT, key, concert_stage_still, &info)) {
            stage_parts(v, L, SP_ALL);
            return;
        }
        plat_stage_restore(0, 0, L->w, L->h);
        stage_parts(v, L, SP_LIVE);
        /* nothing kept yet (the show's first frame, or the buffer was taken): drawn whole; the next picture begins */
        if (keep && keep_half(v, L, 1, v->t + 1u)) { v->keep->tb = v->t + 1u; v->keep->half = 1; v->keep->have = 0; }
        return;
    }
#else
    (void)info; (void)key;
#endif
    stage_parts(v, L, SP_ALL);
}

/* ====================================================================== */
/* performers                                                               */
static const DoomoResident *res_of(int id) { return town_res(id); }

/* The columns the curtain leaves open. It is drawn last and covers its two sides from top to bottom, so somebody
 * who stands whole behind it is not drawn; the picture is still asked for (the cache keeps it for when it shows). */
static int16_t open_l, open_r;
static int curtain_w(const StageView *v, const StageLayout *L) { return L->w / 2 * v->curtain / 256; }
static void curtain_open(const StageView *v, const StageLayout *L)
{
    open_l = (int16_t)curtain_w(v, L);
    open_r = (int16_t)(L->w - open_l);
}

static void chibi(int id, int x, int feet, int scale, int dir, int flags, uint8_t c)
{
    const DoomoImage *img;
    if (id < 0 || !res_of(id)) return;
    img = bodyspr_image(id, dir, 0);
    if (!img) return;
    x -= img->w * scale / 2;
    if (x + img->w * scale <= open_l || x >= open_r) return;
    plat_image(x, feet - img->h * scale, img, scale, flags, c);
}

static void mic_stand(int x, int feet, int top, uint8_t c)
{
    plat_line(x, feet, x, top + 4, c);
    plat_rect(x - 4, feet, 9, 1, c);
    plat_rect(x - 1, top, 3, 4, PAL_RAMP(RAMP_STEEL, 5));
    plat_rect(x - 1, top, 3, 1, PAL_WHITE);
}

#if CONCERT_INSTRUMENT_PICTURES
#define instrument_rect ur_rect  /* also writes to ui_raster_target while making a pose */
#else
#define instrument_rect plat_rect
#endif

static void guitar_body(int x, int y, uint8_t body, int len, int strum)
{
    uint8_t d = ui_darker(body);
    instrument_rect(x + 2 + len, y - 8 - strum, 4, 3, PAL_RAMP(RAMP_WOOD, 1));
    ui_fill_ellipse(x - 3, y + 1, 6, 5, d);
    ui_fill_ellipse(x - 3, y, 5, 4, body);
    ui_fill_circle(x + 2, y - 1, 3, body);
    instrument_rect(x - 4, y - 1, 3, 3, d);
    instrument_rect(x - 6, y - 2, 2, 1, ui_lighter(body));
}

static void guitar(const StageView *v, int x, int y, uint8_t body, int strum, int bass)
{
    int len = bass ? 18 : 14;
    uint8_t neck = PAL_RAMP(RAMP_WOOD, 3);
#if CONCERT_INSTRUMENT_PICTURES
    if (v->pictures) {
        int w = len + 15;                   /* from x - 9 through x + len + 5 */
        uint8_t *pix = v->pictures->band.guitar[bass][strum];
        DoomoImage img = { (uint16_t)w, GUITAR_H, pix, 0 };
        if (v->pictures->band.guitar_color[bass][strum] != body) {
            int col, row = 8, error = len / 2;   /* top of the neck at (x + 3, y - 1) */
            if (plat_draw_skipped()) return;
            memset(pix, 0, (size_t)(w * GUITAR_H));
            /* The two parallel Bresenham lines have the same run lengths. */
            for (col = 0; col <= len; col++) {
                pix[row * w + 12 + col] = neck;
                pix[(row + 1) * w + 12 + col] = neck;
                error += 5 + strum;
                if (error >= len) { error -= len; row--; }
            }
            ui_raster_target(pix, x - 9, y - 9, w, GUITAR_H);
            guitar_body(x, y, body, len, strum);
            ui_raster_target_off();
            v->pictures->band.guitar_color[bass][strum] = body;     /* PAL_PAINT(..., 1) is always nonzero */
        }
        plat_image(x - 9, y - 9, &img, 1, 0, 0);
        return;
    }
#else
    (void)v;
#endif
    plat_line(x + 3, y - 1, x + 3 + len, y - 6 - strum, neck);
    plat_line(x + 3, y, x + 3 + len, y - 5 - strum, neck);
    guitar_body(x, y, body, len, strum);
}

static void drum_paint(int x, int feet, int kick, int snare, uint8_t c)
{
    uint8_t d = ui_darker(c);
    /* Cymbals and their vertical stands, then the toms, bass drum and heart. */
    instrument_rect(x - 12, feet - 20 - kick, 9, 2, PAL_PAINT(PAINT_HONEY, 2));
#if CONCERT_INSTRUMENT_PICTURES
    instrument_rect(x - 8, feet - 20, 1, 21, PAL_RAMP(RAMP_STEEL, 4));
#else
    plat_line(x - 8, feet - 20, x - 8, feet, PAL_RAMP(RAMP_STEEL, 4));
#endif
    instrument_rect(x + 4, feet - 17 + snare, 8, 2, PAL_PAINT(PAINT_HONEY, 2));
#if CONCERT_INSTRUMENT_PICTURES
    instrument_rect(x + 8, feet - 17, 1, 18, PAL_RAMP(RAMP_STEEL, 4));
#else
    plat_line(x + 8, feet - 17, x + 8, feet, PAL_RAMP(RAMP_STEEL, 4));
#endif
    ui_fill_ellipse(x - 6, feet - 13, 4, 2, d);
    ui_fill_ellipse(x + 6, feet - 13, 4, 2, d);
    ui_fill_circle(x, feet - 7, 7, d);
    ui_fill_circle(x, feet - 7, 5, PAL_PAINT(PAINT_WHITE, 2));
    ui_heart_flat(x, feet - 6, 3 + kick, c);
}

static void drum_kit(int x, int feet, const StageView *v, uint8_t c)
{
    int kick = v->kick > 2, snare = v->snare > 2;
#if CONCERT_INSTRUMENT_PICTURES
    if (v->pictures) {
        int pose = kick * 2 + snare;
        uint8_t *pix = v->pictures->band.kit[pose];
        DoomoImage img = { KIT_W, KIT_H, pix, 0 };
        if (v->pictures->band.kit_color[pose] != c) {
            if (plat_draw_skipped()) return;
            memset(pix, 0, KIT_W * KIT_H);
            ui_raster_target(pix, x - 12, feet - 21, KIT_W, KIT_H);
            drum_paint(x, feet, kick, snare, c);
            ui_raster_target_off();
            v->pictures->band.kit_color[pose] = c;
        }
        plat_image(x - 12, feet - 21, &img, 1, 0, 0);
        return;
    }
#endif
    drum_paint(x, feet, kick, snare, c);
}

static void keys_paint(int x, int y, uint8_t c)
{
    int k;
    instrument_rect(x - 14, y - 1, 28, 7, ui_darker(c));
    instrument_rect(x - 13, y + 1, 26, 4, PAL_PAINT(PAINT_WHITE, 2));
    for (k = 0; k < 26; k += 3) {
        instrument_rect(x - 13 + k, y + 1, 1, 4, PAL_RAMP(RAMP_STONE, 3));
        if ((k / 3) % 7 != 2 && (k / 3) % 7 != 6)
            instrument_rect(x - 13 + k + 2, y + 1, 1, 2, PAL_BLACK);
    }
}

static void keyboard(int x, int y, const StageView *v, uint8_t c)
{
#if CONCERT_INSTRUMENT_PICTURES
    if (v->pictures) {
        uint8_t *pix = v->pictures->band.keys;
        DoomoImage img = { KEYS_W, KEYS_H, pix, 0 };
        if (v->pictures->band.keys_color != c) {
            if (plat_draw_skipped()) return;
            ui_raster_target(pix, x - 14, y - 1, KEYS_W, KEYS_H);
            keys_paint(x, y, c);             /* the casing fills the entire image */
            ui_raster_target_off();
            v->pictures->band.keys_color = c;
        }
        plat_image(x - 14, y - 1, &img, 1, 0, 0);
    } else
#endif
        keys_paint(x, y, c);
    plat_rect(x - 13 + (int)((v->t / 4) % 26u), y + 1, 2, 2, PAL_PAINT(PAINT_LEMON, 2));
    plat_line(x - 11, y + 5, x - 15, y + 14, PAL_RAMP(RAMP_STEEL, 3));
    plat_line(x + 11, y + 5, x + 15, y + 14, PAL_RAMP(RAMP_STEEL, 3));
}

static int bob_of(const StageView *v, int i, int amp)
{
    int b = v->beat < 3 ? amp - v->beat : 0;
    return b > 0 ? -b * ((i & 1) ? 1 : 1) : 0;
}

/* (G2-CO) the choir's sizes: a singer's box, the column and row pitch, the songbook, the note and the glow, all at
 * the singers' size (StageView.choir_pct, 240x160 only; 100 = the full size, the same numbers as before) */
typedef struct ChoirDims {
    int sc, pct, sw, sh, cw, rh, bx, by, bw, bh, nx, ny, gr;
    uint8_t section_size[SECTION_COUNT], section_position[SONG_SINGERS], singing_sections;
#if !defined(DOOMO_PLATFORM_PS1)
    uint16_t glow[5];                 /* the light under a singer, ui_fill_ellipse(.., gr, 2, ..) as concert_disc's rows */
#endif
} ChoirDims;

static int cpct(int n, const ChoirDims *d) { return d->pct == 100 ? n * d->sc : (n * d->sc * d->pct + 50) / 100; }

static void choir_dims(const StageView *v, const StageLayout *L, ChoirDims *d)
{
    d->sc = L->big ? 2 : 1;
    d->pct = !L->big && v->pictures && v->choir_pct > 0 && v->choir_pct < 100 ? v->choir_pct : 100;
    d->sw = cpct(16, d);
    d->sh = cpct(24, d);
    d->cw = d->sw + 2;
    d->rh = cpct(12, d);
    d->bx = cpct(3, d);  d->by = cpct(9, d);  d->bw = cpct(6, d);  d->bh = cpct(4, d);
    d->nx = cpct(4, d);  d->ny = cpct(26, d); d->gr = cpct(7, d);
#if !defined(DOOMO_PLATFORM_PS1)
    {
        int dxs[3], i, ok = d->gr <= 7 && ui_ellipse_dx(d->gr, 2, dxs) && dxs[0] <= 7;
        for (i = 0; i < 5; i++) {
            int dx = ok ? dxs[i < 2 ? 2 - i : i - 2] : 0;
            d->glow[i] = ok ? (uint16_t)(((1u << (2 * dx + 1)) - 1u) << (7 - dx)) : 0;
        }
    }
#endif
    if (v->cast->layout == CHOIR_SECTIONS) {
        int i;
        memset(d->section_size, 0, sizeof(d->section_size));
        d->singing_sections = 0;
        for (i = 0; i < v->cast->n; i++) {
            int section = v->cast->section[i];
            d->section_position[i] = d->section_size[section]++;
            if (v->singing & (1u << i)) d->singing_sections |= (uint8_t)(1u << section);
        }
    }
}

/* the smaller copy of choir slot i's chibi (nearest neighbour; divisions only when it is made) */
static const DoomoImage *choir_mini(const StageView *v, int i, const DoomoImage *img, const ChoirDims *d,
                                    DoomoImage *out)
{
    ChoirMini *m;
    uint32_t key;
    int x, y;
    if (i < 0 || i >= CHOIR_MINI_N || img->w != BODYSPR_W || img->h != BODYSPR_H) return img;
    m = &v->pictures->choir[i];
    key = img->uid ? img->uid : (uint32_t)(uintptr_t)img->pix;
    if (m->key != key || m->w != d->sw || m->h != d->sh) {
        for (y = 0; y < d->sh; y++) {
            const uint8_t *src = img->pix + ((2 * y + 1) * BODYSPR_H / (2 * d->sh)) * BODYSPR_W;
            for (x = 0; x < d->sw; x++) m->pix[y * d->sw + x] = src[(2 * x + 1) * BODYSPR_W / (2 * d->sw)];
        }
        m->key = key;
        m->w = (uint8_t)d->sw;
        m->h = (uint8_t)d->sh;
    }
    out->w = m->w;
    out->h = m->h;
    out->pix = m->pix;
    out->uid = 0;
    return out;
}

#if !defined(DOOMO_PLATFORM_PS1)
/* (the concerts at 30, CLITE_SING) the singer of slot i at its size with its songbook, packed as words at its x & 3
 * (plat_ext.h plat_word_rows) and drawn with its left edge at x and its feet at `feet`. 0: not drawn (the platform
 * has no such loop, or the picture does not fit): draw the two parts plainly. The buffer is shared out evenly:
 * a full-size singer needs up to 5 words a row, more than a ChoirMini holds, but there are 12 of them at most. */
static int choir_packed(const StageView *v, int i, const DoomoImage *img, const ChoirDims *d, int x, int feet)
{
    const int room = choir_packed_bytes(v->cast->n) - (int)offsetof(ChoirMini, pix), cap = (room - 2 * BODYSPR_H) / 4;
    ChoirMini *m;
    uint32_t key = img->uid ? img->uid : (uint32_t)(uintptr_t)img->pix;
    uint8_t *head;
    uint8_t place = (uint8_t)(1 + (x & 3));
    if (!(v->lite & CLITE_SING) || !v->pictures || i < 0 || i >= v->cast->n || cap <= 0 || d->sc != 1 || x < 0 ||
        x + d->sw > 240 || img->w != BODYSPR_W || img->h != BODYSPR_H) return 0;
    m = (ChoirMini *)(void *)((uint8_t *)v->pictures + i * choir_packed_bytes(v->cast->n));
    head = (uint8_t *)m + offsetof(ChoirMini, pix) + room - 2 * BODYSPR_H;
    if (m->key == key && m->pad[0] == place && m->pad[1] == CHOIR_PACKED) return 0;      /* it does not fit */
    if (m->key != key || m->w != CHOIR_PACKED || m->h != d->sh || m->pad[0] != place || m->pad[1] != d->sw) {
        uint32_t *out = (uint32_t *)(void *)((uint8_t *)m + offsetof(ChoirMini, pix));
        int n = 0, px, y;
        m->w = 0;
        m->key = key;
        m->pad[0] = place;
        m->pad[1] = CHOIR_PACKED;
        for (y = 0; y < d->sh; y++) {
            const uint8_t *src = img->pix + ((2 * y + 1) * BODYSPR_H / (2 * d->sh)) * BODYSPR_W;
            uint32_t row[(BODYSPR_W + 4) / 4 + 1] = { 0 };
            uint8_t *r = (uint8_t *)row + (x & 3);
            int a = 0, b = (d->sw + (x & 3) + 3) >> 2, k = y - (d->sh - d->by);
            for (px = 0; px < d->sw; px++) r[px] = src[(2 * px + 1) * BODYSPR_W / (2 * d->sw)];
            if (k >= 0 && k < d->bh)                         /* the songbook, as concert_draw_performers' rects */
                for (px = 0; px < d->bw; px++)
                    r[d->sw / 2 - d->bx + px] = k == 0 ? PAL_PAINT(PAINT_WHITE, 2) :
                                                (i & 1) ? PAL_PAINT(PAINT_CHERRY, 1) : PAL_PAINT(PAINT_NAVY, 1);
            while (a < b && !row[a]) a++;
            while (b > a && !row[b - 1]) b--;
            if (n + b - a > cap) return 0;
            head[2 * y] = (uint8_t)a;
            head[2 * y + 1] = (uint8_t)(b - a);
            while (a < b) out[n++] = row[a++];
        }
        m->w = CHOIR_PACKED;
        m->h = (uint8_t)d->sh;
        m->pad[1] = (uint8_t)d->sw;
    }
    return plat_word_rows(x & ~3, feet - d->sh, head, (const uint32_t *)(const void *)m->pix, d->sh);
}
#endif

/* choir formation: position of member i (feet y, centre x, scale) */
static void choir_pos(const StageView *v, const StageLayout *L, const ChoirDims *d, int i, int *x, int *feet,
                      int *scale)
{
    const ConcertCast *c = v->cast;
    int n = c->n, sc = d->sc, cw = d->cw, rh = d->rh;
    int row = 0, col = 0, rown = n, k, center = L->w / 2;
    switch (c->layout) {
    case CHOIR_PYRAMID: {
        /* rows of 1, 3, 5, 7, 9 from the top */
        int r, used = 0, sizes[6] = { 1, 3, 5, 7, 9, 0 };
        int idx = n - 1 - i;                     /* the lead at the front */
        for (r = 0; r < 5; r++) {
            int s = DOOMO_MIN(sizes[r], n - used);
            if (idx < used + s || r == 4) { row = r; col = idx - used; rown = s; break; }
            used += s;
        }
        *scale = sc;
        *x = center + (col - (rown - 1) / 2) * cw - ((rown - 1) & 1) * cw / 2;
        if (row == 0) *x = center;
        *feet = L->floor_y + 4 - (4 - row) * rh * 2 / 3 - (n <= 9 ? -rh : 0);
        return; }
    case CHOIR_SECTIONS: {
        /* four columns: S A T B, side by side */
        int s = c->section[i], before = d->section_position[i];
        k = (d->section_size[s] + 2) / 3;        /* this singer's section has at least one */
        row = before / k;
        col = before % k;
        *scale = sc;
        *x = L->w * (2 * s + 1) / 8 + (col - (k - 1) / 2) * cw * 3 / 4 - ((k - 1) & 1) * cw * 3 / 8;
        *feet = L->floor_y + 4 - row * rh;
        return; }
    default: break;
    }
    /* risers / semicircle: front row 9, then 8, then 8 (the lead front centre) */
    {
        int fr = n > 16 ? 9 : n > 8 ? (n + 1) / 2 : n, idx = i;
        int rows_left = n;
        if (idx < fr) { row = 0; col = idx; rown = fr; }
        else {
            rows_left = n - fr;
            idx -= fr;
            {
                int r2 = rows_left > 8 ? 8 : rows_left;
                if (idx < r2) { row = 1; col = idx; rown = r2; }
                else { row = 2; col = idx - r2; rown = rows_left - r2; }
            }
        }
        /* the lead (i = 0) in the middle of the front row */
        {
            int mid = rown / 2, order = col == 0 ? mid : (col <= mid ? col - 1 : col);
            col = order;
        }
        *scale = sc;
        *x = center + (col * 2 - (rown - 1)) * cw / 2;
        *feet = L->floor_y + 6 - row * rh;
        if (c->layout == CHOIR_SEMICIRCLE) {
            int d = *x - center;
            *feet -= (d * d) / (L->big ? 1400 : 700) - 4;
        }
    }
}

static void draw_risers(const StageView *v, const StageLayout *L, const ChoirDims *d)
{
    int k, rh = d->rh, cw = d->cw;
    uint8_t c = PAL_RAMP(RAMP_WOOD, 2), cl = PAL_RAMP(RAMP_WOOD, 4);
    if (v->cast->layout == CHOIR_SECTIONS || v->cast->layout == CHOIR_PYRAMID) {
        int rows = v->cast->layout == CHOIR_PYRAMID ? 5 : 3;
        for (k = rows - 1; k >= 1; k--) {
            int w = v->cast->layout == CHOIR_PYRAMID ? (11 - 2 * k) * cw : L->w * 7 / 8;
            int y = v->cast->layout == CHOIR_PYRAMID ? L->floor_y + 4 - k * rh * 2 / 3 : L->floor_y + 4 - k * rh;
            plat_rect(L->w / 2 - w / 2, y, w, L->floor_y + 6 - y, c);
            plat_rect(L->w / 2 - w / 2, y, w, 1, cl);
        }
        return;
    }
    for (k = 2; k >= 1; k--) {
        int w = 8 * cw + 8, y = L->floor_y + 6 - k * rh;
        plat_rect(L->w / 2 - w / 2, y, w, rh, c);           /* (the lower one's rows follow: each row once) */
        plat_rect(L->w / 2 - w / 2, y, w, 1, cl);
    }
}

/* (CONCERT-30, CLITE_LEAD) the figure with its shadow in one image: the shadow's pixels (the figure's opaque pixels
 * moved one right and one down, PAL_BLACK) under the figure, the same pixels the two blits leave. NULL: draw the
 * two blits (no buffer, or a figure of another size). */
#if !defined(DOOMO_PLATFORM_PS1)          /* (the PS1 holds 30 as it is: no code resident there) */
static const DoomoImage *lead_out(const LeadBake *m, DoomoImage *out)
{
    out->w = m->w;
    out->h = m->h;
    out->pix = m->pix;
    out->uid = 0;
    return out;
}

static const DoomoImage *lead_bake(LeadBake *m, const DoomoImage *img, DoomoImage *out)
{
    uint32_t key;
    int x, y, w, h;
    if (!m || img->w > FIGURE_W || img->h > FIGURE_H || !img->pix) return NULL;
    w = img->w;
    h = img->h;
    key = img->uid ? img->uid : (uint32_t)(uintptr_t)img->pix;
    if (m->key != key || m->w != w + 1 || m->h != h + 1) {
        uint8_t *d = m->pix;
        memset(d, 0, (size_t)((w + 1) * (h + 1)));
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++)
                if (img->pix[y * w + x]) d[(y + 1) * (w + 1) + x + 1] = PAL_BLACK;
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++)
                if (img->pix[y * w + x]) d[y * (w + 1) + x] = img->pix[y * w + x];
        m->key = key;
        m->w = (uint8_t)(w + 1);
        m->h = (uint8_t)(h + 1);
    }
    return lead_out(m, out);
}

static const DoomoImage *lead_baked(const StageView *v, const DoomoImage *img, DoomoImage *out)
{
    return (v->lite & CLITE_LEAD) && v->pictures ? lead_bake(&v->pictures->band.lead, img, out) : NULL;
}

/* The figure with its shadow (lead_bake's pixels), packed for plat_word_rows: only the words from a row's first opaque
 * pixel to its last, four pixels at a time (it was 28 ms of one GBA tick a pixel at a time). 0: not this size, or too
 * wide to fit. */
static int lead_pack(LeadBake *m, const DoomoImage *img)
{
    enum { WORDS = FIGURE_W / 4, CAP = (sizeof(m->pix) - 2 * LEAD_BAKE_H) / 4 };
    uint8_t *head = m->pix + sizeof(m->pix) - 2 * LEAD_BAKE_H;
    uint32_t *out = (uint32_t *)(void *)m->pix;
    const uint32_t *s;
    uint32_t above[WORDS + 1], black = PAL_BLACK * 0x01010101u;      /* above: the row above, 0xFF where opaque */
    int n = 0, x, y;
    if (img->w != FIGURE_W || img->h != FIGURE_H || !img->pix || (FIGURE_W & 3) ||
        (((uintptr_t)img->pix | (uintptr_t)out) & 3u)) return 0;
    s = (const uint32_t *)(const void *)img->pix;
    memset(above, 0, sizeof(above));
    for (y = 0; y < LEAD_BAKE_H; y++) {
        uint32_t last = 0;
        int first = -1, end = 0, at = n;
        for (x = 0; x <= WORDS; x++) {
            uint32_t p = 0, op = 0, sh = above[x] << 8 | last >> 24;
            last = above[x];
            if (x < WORDS && y < FIGURE_H && (p = *s++) != 0) {
                op = ((((p & 0x7F7F7F7Fu) + 0x7F7F7F7Fu) | p) >> 7) & 0x01010101u;
                op = (op << 8) - op;
            }
            above[x] = op;
            p |= sh & ~op & black;
            if (first < 0) {
                if (!p) continue;
                first = x;
            }
            if (n >= CAP) return 0;
            out[n++] = p;
            if (p) end = n;
        }
        n = first < 0 ? at : end;                    /* (no empty words behind the last pixel) */
        head[2 * y] = (uint8_t)(first < 0 ? 0 : first);
        head[2 * y + 1] = (uint8_t)(n - at);
    }
    m->w = LEAD_PACKED;
    m->h = LEAD_BAKE_H;
    return 1;
}

/* a kept picture at (x, y): packed or plain */
static void lead_put(const LeadBake *m, int x, int y)
{
    DoomoImage out;
    if (m->w == LEAD_PACKED) {
        const uint8_t *head = m->pix + sizeof(m->pix) - 2 * LEAD_BAKE_H, *p = m->pix;
        int r, i;
        if (plat_word_rows(x, y, head, (const uint32_t *)(const void *)p, m->h)) return;
        for (r = 0; r < m->h; r++)
            for (i = 0; i < head[2 * r + 1] * 4; i++, p++)
                if (*p) plat_rect(x + head[2 * r] * 4 + i, y + r, 1, 1, *p);
        return;
    }
    plat_image(x, y, lead_out(m, &out), 1, 0, 0);
}

/* (CLITE_SING) the lead's picture of tick t with its shadow, from the kept ones. A missing one is asked for until it
 * is done, one at a time, and the picture shown last stays up meanwhile. NULL: nothing kept yet (draw her as before) */
static LeadBake *sing_slot(const StageView *v, int i) { return i ? &v->sing->more[i - 1] : &v->pictures->band.lead; }

static const LeadBake *lead_sing(const StageView *v, const DoomoResident *r, int expr, int ph)
{
    ConcertSing *S = v->sing;
    const DoomoImage *img;
    DoomoImage out;
    int i, n = S->more ? 1 + SING_MORE : 1, key, exact = 0;
    key = 1 + ph + expr * 8;
    for (i = 0; i < n; i++)
        if (S->key[i] == key) { S->last = (uint8_t)i; return sing_slot(v, i); }
    if (!S->ask || (S->ask - 1) / 8 != expr) S->ask = (uint8_t)key;
    for (i = 0; i < n; i++)
        if (S->key[i] == S->ask) S->ask = (uint8_t)key;          /* that one is there: now this tick's */
    key = S->ask;
    if (expr != EXPR_TALK) {
        /* her smile for the bow, one picture: made in the time the frames leave, her shut mouth stands in */
        for (i = 0; i < n; i++) if (S->key[i] == 1 + EXPR_TALK * 8) S->last = (uint8_t)i;
        portrait_hold_patient(1);
        portrait_hold(2);
        img = figure_image_sing(r, r->status, expr, (key - 1) & 7, &exact);
        portrait_hold(0);
        portrait_hold_patient(0);
        if (portrait_job_on()) exact = 0;
    } else {
        img = figure_image_sing(r, r->status, expr, (key - 1) & 7, &exact);
    }
    if (img && exact) {
        for (i = 0; i < n && S->key[i]; i++) { }
        if (i == n) { i = S->next < n ? S->next : 0; S->next = (uint8_t)(i + 1); }
        sing_slot(v, i)->key = 0;
        S->ask = 0;
        if (lead_pack(sing_slot(v, i), img) || lead_bake(sing_slot(v, i), img, &out)) {
            S->key[i] = (uint8_t)key;
            S->last = (uint8_t)i;
            return sing_slot(v, i);
        }
        S->key[i] = 0;
    }
    if (S->last < n && S->key[S->last]) return sing_slot(v, S->last);
    return NULL;
}

static int sing_ok(const StageView *v) { return (v->lite & CLITE_SING) && v->sing && v->pictures; }

static int sing_phase(const StageView *v, const DoomoResident *r, int expr)
{
    ConcertSing *S = v->sing;
    if (!S->wags) S->wags = (uint8_t)(1 + figure_wags(r));
    if (expr != EXPR_TALK) return 0;                                        /* (one smile, kept) */
    if (v->t % 110u >= 106u) return FIGURE_SING_BLINK;                      /* (phase_of()'s clock, portrait.c) */
    return (!v->asks && ((v->t >> 2) & 1u) ? FIGURE_SING_TALK : 0) |
           (((v->t >> (S->wags == 2 ? 3 : 5)) & 1u) ? FIGURE_SING_SLOW : 0);
}

int concert_sing_prepare(const StageView *v)
{
    const DoomoResident *r = v->cast->ids[0] == CONCERT_NOBODY ? NULL : res_of(v->cast->ids[0]);
    int ph, i;
    if (!r || !sing_ok(v) || !v->sing->more) return 1;
    for (ph = 0; ph < FIGURE_SING_N; ph++) {
        for (i = 0; i <= SING_MORE && v->sing->key[i] != 1 + ph + EXPR_TALK * 8; i++) { }
        if (i > SING_MORE) { lead_sing(v, r, EXPR_TALK, ph); return 0; }
    }
    return 1;
}
#endif

void concert_draw_performers(const StageView *v, const StageLayout *L)
{
    const ConcertCast *c = v->cast;
    const ConcertGenre *g = &concert_genres[v->genre];
    int i, lead = c->ids[0], cx = L->w / 2, feet = L->floor_y + (L->big ? 12 : 9);
    uint8_t steel = PAL_RAMP(RAMP_STEEL, 3);
    curtain_open(v, L);
    if (c->mode == CMODE_CHOIR) {
        ChoirDims d;
        choir_dims(v, L, &d);
        draw_risers(v, L, &d);
        /* back rows first: draw from the last member to the first */
        for (i = c->n - 1; i >= 0; i--) {
            int x, f, sc, sing = (v->singing >> i) & 1, booked = 0;
            const DoomoImage *img = NULL;
            choir_pos(v, L, &d, i, &x, &f, &sc);
            if (sing && v->lights > 4) {
#if !defined(DOOMO_PLATFORM_PS1)
                if (!d.glow[2] || !plat_mask_rows(x - 7, f - 2, d.glow, 5, PAL_PAINT(g->c1, 2)))
#endif
                    ui_fill_ellipse(x, f, d.gr, 2, PAL_PAINT(g->c1, 2));
            }
            f += sing ? bob_of(v, i, 3) : ui_wave((int)v->t + i * 13, 90, 1);
#if !defined(DOOMO_PLATFORM_PS1)
            if ((v->lite & CLITE_SING) && res_of(c->ids[i])) {
                img = bodyspr_image(c->ids[i], 0, 0);
                booked = img && choir_packed(v, i, img, &d, x - d.sw / 2, f);
            }
#endif
            if (booked) {
            } else if (d.pct == 100) {
                chibi(c->ids[i], x, f, sc, 0, 0, 0);
            } else if (res_of(c->ids[i])) {
                /* (G2-CO) the smaller singer: its chibi's kept copy at that size */
                DoomoImage mi;
                if (!img) img = bodyspr_image(c->ids[i], 0, 0);
                if (img) img = choir_mini(v, i, img, &d, &mi);
                if (img) plat_image(x - img->w / 2, f - img->h, img, 1, 0, 0);
            }
            if (!booked) {                               /* a little songbook */
                plat_rect(x - d.bx, f - d.by, d.bw, d.bh, (i & 1) ? PAL_PAINT(PAINT_CHERRY, 1) : PAL_PAINT(PAINT_NAVY, 1));
                plat_rect(x - d.bx, f - d.by, d.bw, 1, PAL_PAINT(PAINT_WHITE, 2));
            }
            if (sing && ((v->t / 6 + (uint32_t)i) % 5) == 0)
                concert_note_glyph(x + d.nx, f - d.ny - (int)(v->t % 6), PAL_PAINT(g->c1, 2));
        }
        if (c->layout == CHOIR_SECTIONS) {
            /* little signs on the stage lip: who sings which part */
            static const char *const sec_names[SECTION_COUNT] = { "Soprano", "Alto", "Tenor", "Bass" };
            for (i = 0; i < SECTION_COUNT; i++) {
                int sx = L->w * (2 * i + 1) / 8, tw = ui_text_width(sec_names[i]);
                int on = d.singing_sections & (1u << i);
                ui_round_rect(sx - tw / 2 - 3, L->floor_y + (L->big ? 9 : 6), tw + 6, 10, 4,
                              on ? PAL_PAINT(g->c1, 1) : PAL_RAMP(RAMP_STONE, 1));
                ui_text(sx - tw / 2, L->floor_y + (L->big ? 10 : 7), sec_names[i],
                        on ? PAL_WHITE : PAL_RAMP(RAMP_STONE, 5));
            }
        }
        if (v->singing & 1) mic_stand(cx + 10, feet, feet - (L->big ? 30 : 20), steel);
        return;
    }
    if (c->mode == CMODE_BAND) {
        int sc = 2, strum = v->onset > 3 ? 1 : 0;
        /* drums and keys on risers at the back */
        int dx = L->w * 30 / 100, kx = L->w * 70 / 100, rf = L->floor_y + 1;
        plat_rect(dx - 22, rf, 44, 5, PAL_RAMP(RAMP_STONE, 1));
        plat_rect(kx - 22, rf, 44, 5, PAL_RAMP(RAMP_STONE, 1));
        if (c->band[BAND_DRUMS] != CONCERT_NOBODY) {
            int hit = v->kick > 2 || v->snare > 2;
            chibi(c->band[BAND_DRUMS], dx, rf + bob_of(v, 1, 2), sc, 0, 0, 0);
            plat_line(dx - 6, rf - 20, dx - 12, rf - 26 + (hit ? 6 : 0), PAL_RAMP(RAMP_WOOD, 5));
            plat_line(dx + 6, rf - 20, dx + 12, rf - 26 + (v->snare > 2 ? 6 : 0), PAL_RAMP(RAMP_WOOD, 5));
            drum_kit(dx, rf + 4, v, PAL_PAINT(g->c0, 1));
        }
        if (c->band[BAND_KEYS] != CONCERT_NOBODY) {
            chibi(c->band[BAND_KEYS], kx, rf + bob_of(v, 2, 1), sc, 0, 0, 0);
            keyboard(kx, rf - 20, v, PAL_PAINT(g->c2, 1));
        }
        if (c->band[BAND_GUITAR] != CONCERT_NOBODY) {
            int gx = L->w * 15 / 100, f = feet + bob_of(v, 3, 2);
            chibi(c->band[BAND_GUITAR], gx, f, sc, 0, 0, 0);
            guitar(v, gx - 2, f - 18, PAL_PAINT(g->c1, 1), strum, 0);
        }
        if (c->band[BAND_BASS] != CONCERT_NOBODY) {
            int bx = L->w * 85 / 100, f = feet + bob_of(v, 4, 2);
            chibi(c->band[BAND_BASS], bx, f, sc, 2, 0, 0);
            guitar(v, bx - 2, f - 18, PAL_PAINT(g->c0, 1), v->kick > 2, 1);
        }
    }
    /* the lead singer: the big figure behind a mic stand */
    {
        const DoomoResident *r = res_of(lead);
        if (r) {
            const DoomoImage *img;
            int b = bob_of(v, 0, 2), sx = cx, expr = v->sec == SEC_END ? EXPR_HAPPY : EXPR_TALK;
#if !defined(DOOMO_PLATFORM_PS1)
            const LeadBake *sg;
            if (v->asks && sing_ok(v)) expr = EXPR_TALK;     /* (another face would push out the pictures of the encore) */
            sg = sing_ok(v) ? lead_sing(v, r, expr, sing_phase(v, r, expr)) : NULL;
            img = sg ? NULL : figure_image_res(r, r->status, expr);
#else
            img = figure_image_res(r, r->status, expr);
#endif
            if (v->lights > 4)
                ui_fill_ellipse(sx, feet, L->big ? 26 : 20, L->big ? 4 : 3, PAL_PAINT(g->c1, 2));
#if !defined(DOOMO_PLATFORM_PS1)
            if (sg) {
                lead_put(sg, sx - FIGURE_W / 2, feet - FIGURE_H + b);
                mic_stand(sx + 15, feet + 1, feet - FIGURE_H * 50 / 100 + b, steel);
            }
#endif
            if (img) {
#if !defined(DOOMO_PLATFORM_PS1)
                DoomoImage lb;
                const DoomoImage *bk = lead_baked(v, img, &lb);
                if (bk) plat_image(sx - img->w / 2, feet - img->h + b, bk, 1, 0, 0);
                else if (v->lite & CLITE_LEAD) {      /* the GBA's shadow, spelled out: a black silhouette one down-right */
                    plat_image(sx - img->w / 2 + 1, feet - img->h + b + 1, img, 1, IMG_SILHOUETTE, PAL_BLACK);
                    plat_image(sx - img->w / 2, feet - img->h + b, img, 1, 0, 0);
                } else
#endif
                plat_image(sx - img->w / 2, feet - img->h + b, img, 1, IMG_SHADOW, 0);
                mic_stand(sx + 15, feet + 1, feet - img->h * 50 / 100 + b, steel);
            }
        }
    }
}

#if !defined(DOOMO_PLATFORM_PS1)
/* (CLITE_SING) crowd member i of the back rows: chibi(id, x, feet, 1, 3, IMG_SILHOUETTE, c) from a mask made once;
 * 0: drawn the plain way (nothing kept, cut by the screen, or a platform without plat_mask_rows) */
static int sil_made(ConcertParts *K, int i, int id)
{
    int r, b;
    if (K->sil_id[i] != id + 1) {                    /* (nobody's look changes during a show: made once) */
        const DoomoImage *img = res_of(id) ? bodyspr_image(id, 3, 0) : NULL;
        if (!img || img->w != 16 || img->h != BODYSPR_H) return 0;
        for (r = 0; r < BODYSPR_H; r++) {
            uint32_t m = 0;
            for (b = 0; b < 16; b++) if (img->pix[r * 16 + b]) m |= 1u << b;
            K->sil[i][r] = (uint16_t)m;
        }
        K->sil_id[i] = (int16_t)(id + 1);
    }
    return 1;
}

int concert_sil_prepare(const StageView *v)
{
    int i, front = 6;
    if (v->parts)
        for (i = 0; i < v->ncrowd - front && i < SIL_MAX; i++) {
            int id = v->crowd[front + i];
            if (id < 0 || v->parts->sil_id[i] == id + 1) continue;
            return !sil_made(v->parts, i, id);
        }
    return 1;
}

static int sil_kept(const StageView *v, int i, int id, int x, int feet, uint8_t c)
{
    ConcertParts *K = v->parts;
    if (!K || i >= SIL_MAX || !sil_made(K, i, id)) return 0;
    x -= 8;
    if (x + 16 <= open_l || x >= open_r) return 1;
    return plat_mask_rows(x, feet - BODYSPR_H, K->sil[i], BODYSPR_H, c);
}
#endif

/* ====================================================================== */
/* crowd                                                                    */
void concert_draw_crowd(const StageView *v, const StageLayout *L)
{
    const ConcertGenre *g = &concert_genres[v->genre];
    int i, n = v->ncrowd, front = L->big ? 7 : 6, back = n - front, hype = v->hype;
    int amp = g->crowd == CROWD_JUMP || g->crowd == CROWD_MOSH ? 4 : g->crowd == CROWD_HEADBANG ? 3 : 2;
    uint8_t sil = v->stage == STAGE_HELLFIRE ? PAL_RAMP(RAMP_BLOOD, 0) : PAL_RAMP(RAMP_VAPE, 0);
    if (back < 0) back = 0;
    if (amp > 1 && hype < 30) amp--;
    curtain_open(v, L);
    /* big screens: a middle row of silhouettes further back in the house */
    if (L->big && back > 2) {
        for (i = 0; i < back; i++) {
            int id = v->crowd[front + (i + 3) % back];
            int x = (i * 2 + 2) * L->w / (back * 2) - 6, f = L->stage_front + 52 + (i & 1) * 3;
            int b = g->crowd == CROWD_SWAY || g->crowd == CROWD_WAVE ? 0 : (((v->beat + i * 3) & 7) < 2 ? amp - 1 : 0);
            if (g->crowd == CROWD_SWAY || g->crowd == CROWD_WAVE) x += ui_wave((int)v->t + i * 11, 64, 3);
            if (id >= 0) chibi(id, x, f - b, 1, 3, IMG_SILHOUETTE, PAL_BLACK);
        }
    }
    /* back rows: silhouettes against the stage light. SP6: the positions,
     * row offsets and waves are stepped from one i to the next (no division
     * per fan; same values) */
    {
        int fast = STEP_T_OK(v->t), m3 = 0;
        DivStep dx;
        WaveStep sway, stick;
        memset(&dx, 0, sizeof(dx));
        memset(&sway, 0, sizeof(sway));
        memset(&stick, 0, sizeof(stick));
        if (back > 0) ds_init(&dx, L->w, back * 2, 2 * L->w);
        if (fast) { ws_init(&sway, (int)v->t, 60, 9); ws_init(&stick, (int)v->t * 2, 30, 15); }
        for (i = 0; i < back; i++) {
            int id = v->crowd[front + i];
            int x = dx.q + (i & 1) * 3;
            int f = L->stage_front + (L->big ? 26 : 19) + m3 * 2;
            int b = 0;
            switch (g->crowd) {
            case CROWD_SWAY: case CROWD_WAVE: x += fast ? ws_val(&sway, 3) : ui_wave((int)v->t + i * 9, 60, 3); break;
            default: b = ((v->beat + i) & 7) < 2 ? amp - 1 : 0; break;
            }
#if !defined(DOOMO_PLATFORM_PS1)
            if (id >= 0 && sil_kept(v, i, id, x, f - b, sil)) { }
            else
#endif
            if (id >= 0) chibi(id, x, f - b, 1, 3, IMG_SILHOUETTE, sil);
            else {
                ui_fill_circle(x, f - 18 - b, 6, sil);
                plat_rect(x - 6, f - 12 - b, 13, 12, sil);
            }
            /* glow sticks */
            if (hype > 20 && (i % 2) == 0) {
                int sw = fast ? ws_val(&stick, 4) : ui_wave((int)v->t * 2 + i * 15, 30, 4);
                uint8_t gc = PAL_PAINT((i & 2) ? g->c1 : g->c2, 2);
                plat_line(x + 4, f - 14 - b, x + 6 + sw, f - 24 - b, ui_darker(gc));
                plat_rect(x + 5 + sw, f - 26 - b, 2, 3, gc);
            }
            ds_next(&dx);
            if (++m3 == 3) m3 = 0;
            if (fast) { ws_next(&sway); ws_next(&stick); }
        }
    }
    /* front row: real chibis from behind, big, heads and shoulders */
    {
    int fast = STEP_T_OK(v->t), m5 = 0;
    uint32_t t15 = v->t / 15u, t3 = v->t / 3u, t5 = v->t / 5u, t20 = v->t / 20u;
    int rise = (int)(v->t % 20u) / 4;
    DivStep dx;
    WaveStep sway;
    memset(&sway, 0, sizeof(sway));
    ds_init(&dx, L->w, front * 2, 2 * L->w);
    if (fast) ws_init(&sway, (int)v->t, 70, 20);
    for (i = 0; i < front && i < n; i++, ds_next(&dx), m5 = m5 >= 3 ? m5 - 3 : m5 + 2) {
        int id = v->crowd[i];
        int x = dx.q + m5 - 2;
        int f = L->h + (L->big ? 22 : 18), b = 0;
        int arms = v->cheer > 0 || (hype > 70 && ((t15 + (uint32_t)i) % 4 == 0));
        int wv = 0;
        if (fast) { wv = ws_val(&sway, 4); ws_next(&sway); }
        switch (g->crowd) {
        case CROWD_JUMP: b = (((int)v->t / 2 + i * 3) % 8) < 3 ? amp + 1 : 0; break;
        case CROWD_HEADBANG: b = v->beat < 3 ? amp : 0; break;
        case CROWD_MOSH: b = (int)(hash2(t3, (uint32_t)i) % (uint32_t)(amp + 2)); x += (int)(hash2(t5, (uint32_t)i) % 5) - 2; break;
        case CROWD_SWAY: case CROWD_WAVE: x += fast ? wv : ui_wave((int)v->t + i * 20, 70, 4); b = 1; break;
        default: b = v->beat < 2 ? amp : 0; break;
        }
        if (arms) {
            /* paws in the air! */
            uint8_t pc = PAL_RAMP(RAMP_PEACH, 5);
            plat_line(x - 9, f - 30 - b, x - 13, f - 46 - b, pc);
            plat_line(x + 9, f - 30 - b, x + 13, f - 46 - b, pc);
            fill_circle(x - 13, f - 47 - b, 2, pc);
            fill_circle(x + 13, f - 47 - b, 2, pc);
        }
        if (id >= 0) chibi(id, x, f - b, 2, 3, 0, 0);
        else {
            ui_fill_circle(x, f - 34 - b, 12, PAL_RAMP(RAMP_STONE, 1));
            plat_rect(x - 14, f - 24 - b, 29, 24, PAL_RAMP(RAMP_STONE, 1));
        }
        /* fans of this genre hold up hearts */
        if (id >= 0 && res_of(id) && RES_LIKE_MUSIC(res_of(id)) == v->genre && hype > 40 &&
            ((t20 + (uint32_t)i) & 3) == 0)
            ui_heart(x + 10, f - 58 - b - rise, 4, PAL_PAINT(PAINT_BUBBLEGUM, 1));
    }
    }
}

/* ====================================================================== */
/* fx                                                                       */
void concert_draw_fx(const StageView *v, const StageLayout *L)
{
    int i;
    /* pyro columns at the stage front */
    if (v->pyro > 0) {
        int h = (L->big ? 70 : 50) * DOOMO_MIN(v->pyro, 12) / 12;
        for (i = 0; i < 4; i++) {
            int x = L->w * (2 * i + 1) / 8, k;
            for (k = 0; k < 6; k++) {
                int r = 6 - k + (int)(hash2(v->t, (uint32_t)(i * 8 + k)) % 3u);
                if (r > 7 && v->lite) r = 7;                     /* (the widest kept disc) */
                fill_circle(x + ui_wave((int)v->t * 3 + k * 20 + i * 9, 20, 2),
                            L->stage_front - k * h / 6, r, PAL_RAMP(RAMP_LAVA, 2 + k));
            }
            ui_sparkle(x, L->stage_front - h - 4, (int)(v->t + (uint32_t)i * 4) & 15, PAL_PAINT(PAINT_LEMON, 2));
        }
    }
    /* smoke on the floor */
    if (v->lights > 0) {
        for (i = 0; i < 6; i++) {
            int x = (i * L->w / 5 + (int)v->t / 2) % (L->w + 40) - 20;
            cspan(x - 18, x + 18, L->stage_front - 5 + (i & 1) * 2, 3, PAL_RAMP(RAMP_STONE, 6));
        }
    }
#if !defined(DOOMO_PLATFORM_PS1)
    if (v->confetti > 0 && !L->big && confetti_kept(v->parts, L->w, L->stage_front, v->t)) return;
#endif
    if (v->confetti > 0)
        concert_confetti(0, 0, L->w, L->stage_front, v->t, L->big ? 60 : 40, 1);
}

#if !defined(DOOMO_PLATFORM_PS1)
/* 60 pixels of the curtain's valance and its fringe, 13 rows: they repeat (concert_valance_equals_the_shapes) */
const uint32_t concert_valance[13 * 15] = {
    0x1D1D1D00, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D00, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D00, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D00, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D00, 0x1D1D1D1D, 0x1D1D1D1D,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D00, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D0000,
    0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x001D1D1D, 0x1D1D0000, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D,
    0x001D1D1D, 0x1D1D0000, 0x1D1D1D1D, 0x1D1D1D1D, 0x1D1D1D1D, 0x001D1D1D, 0x00003333, 0x33331D1D,
    0x1D1D1D1D, 0x1D1D3333, 0x3333001D, 0x00000000, 0x1D1D3333, 0x33331D1D, 0x1D1D1D1D, 0x00003333,
    0x33330000, 0x1D1D1D1D, 0x1D1D3333, 0x33331D1D, 0x0000001D, 0x33003333, 0x33330033, 0x1D33331D,
    0x33003333, 0x33330033, 0x00333300, 0x33003333, 0x33331D33, 0x0033331D, 0x33003333, 0x33330033,
    0x00333300, 0x331D3333, 0x33330033, 0x00333300, 0x33000000, 0x00000033, 0x00333300, 0x33000000,
    0x00000033, 0x00333300, 0x33000000, 0x00000033, 0x00333300, 0x33000000, 0x00000033, 0x00333300,
    0x33000000, 0x00000033, 0x00333300
};
#endif

/* (G2-CO land) the rows [y0, y1) of the curtain: y0 = 0 draws it all (the valance and its fringe, rows 0..12, come
 * with y0 = 0 only; the held intro repaints a strip further down) */
void concert_draw_curtain_rows(const StageView *v, const StageLayout *L, int y0, int y1)
{
    int cw = curtain_w(v, L), i, x, h = y1 - y0, down;
    uint8_t c0 = PAL_PAINT(PAINT_CHERRY, 0), c1 = PAL_PAINT(PAINT_CHERRY, 1), c2 = PAL_PAINT(PAINT_CHERRY, 2);
    if (cw <= 0 || h <= 0) return;
    /* every row of the folds is the same: where the platform copies rows
     * down, two are drawn and the rest are copies of them */
    down = h > 8 && plat_rows_down(0, y0, 0, 0);
    if (down) h = 2;
    for (i = 0; i < 2; i++) {
        int x0 = i ? L->w - cw : 0;
        plat_rect(x0, y0, cw, h, c1);
        for (x = 0; x < cw; x += 10) {
            int fx = i ? L->w - cw + x : cw - x - 10;
            plat_rect(fx + 2, y0, 3, h, c0);
            plat_rect(fx + 6, y0, 1, h, c2);
        }
        plat_rect(i ? L->w - cw : cw - 2, y0, 2, h, c0);
        if (down) (void)plat_rows_down(x0, y0, cw, y1 - y0);
    }
    if (y0 > 0) return;
    /* valance + gold fringe */
#if !defined(DOOMO_PLATFORM_PS1)
    if (L->w == 240) {                                /* (its 92 shapes as words, the same pixels) */
        static const uint8_t head[2 * 13] = { 0, 15, 0, 15, 0, 15, 0, 15, 0, 15, 0, 15, 0, 15, 0, 15, 0, 15, 0, 15,
                                              0, 15, 0, 15, 0, 15 };
        for (x = 0; x < 240 && plat_word_rows(x, 0, head, concert_valance, 13); x += 60) { }
        if (x >= 240) return;
    }
#endif
    for (x = 0; x < L->w; x += 20) ui_fill_ellipse(x + 10, 4, 11, 7, c1);
    for (x = 0; x < L->w; x += 3) plat_rect(x, 10 + ((x / 3) & 1), 2, 2, PAL_PAINT(PAINT_HONEY, 2));
}

void concert_draw_curtain(const StageView *v, const StageLayout *L)
{
    concert_draw_curtain_rows(v, L, 0, L->h);
}

/* ====================================================================== */
/* karaoke                                                                  */
void concert_draw_lyric(const StageLayout *L, const char *line, int lit, int ball, int edgy, uint32_t t)
{
    int len = (int)strlen(line), w = len * FONT_ADVANCE, pw = w + 16, x, y = L->lyric_y;
    uint8_t bg = edgy ? PAL_RAMP(RAMP_BLOOD, 0) : PAL_RAMP(RAMP_VAPE, 0);
    uint8_t ol = edgy ? PAL_RAMP(RAMP_BLOOD, 4) : PAL_PAINT(PAINT_BUBBLEGUM, 1);
    char buf[CONCERT_LINE_LEN];
    if (len <= 0) return;
    if (pw > L->w - 4) pw = L->w - 4;
    x = (L->w - pw) / 2;
    ui_round_rect(x - 1, y - 1, pw + 2, 17, 7, ol);
    ui_round_rect(x, y, pw, 15, 6, bg);
    plat_rect(x + 6, y + 1, pw - 12, 1, ui_lighter(bg));
    x += 8;
    /* the unsung part in soft white, the sung part in lemon */
    if (lit > len) lit = len;
    if (lit < 0) lit = 0;
    if (lit < len) plat_text(x + lit * FONT_ADVANCE, y + 4, line + lit, PAL_GRAY_L);
    if (lit > 0) {
        memcpy(buf, line, (size_t)lit);
        buf[lit] = 0;
        plat_text(x, y + 4, buf, PAL_PAINT(PAINT_LEMON, 2));
    }
    if (ball >= 0 && ball < len) {
        int bx = x + ball * FONT_ADVANCE + 2, by = y - 3 - (int)((t % 8) < 4 ? (t % 4) : 3 - (t % 4));
        ui_heart_flat(bx, by, 3, PAL_PAINT(PAINT_BUBBLEGUM, 2));
    }
}
