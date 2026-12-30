/* overworld_fx.c - the overworld's look and HUD (owner: story).
 *
 *  - quest markers and emote bubbles: little glossy bubbles generated once
 *    at runtime (soft 3-tone shading, coloured outline, highlight) with a
 *    font glyph stamped in; drawn as billboards above heads so they sit in
 *    the right place on every platform (top-down GBA, 3D PS1)
 *  - weather / mood particles in screen space that drift with the camera:
 *    petals by day, fireflies at night, purple wisps near the Wall, embers
 *    and ash in the invaded town, bats over Hellvile, confetti and
 *    fireworks at the festival
 *  - the HUD: objective pill, clock and money, region banner, action
 *    prompt, a compass arrow toward the current goal, the mini-map
 *  - the pause panel
 */
#include "doomo/playas.h"
#include "overworld_int.h"
#ifdef DOOMO_PLATFORM_GBA
#include "../gen/ow_firework_offsets.h"
#endif
#include "overworld_wave.h"

/* ---- generated bubble images ------------------------------------------------------- */
#define MK_W OWFX_MK_W
#define MK_H OWFX_MK_H
#define EM_W OWFX_EM_W
#define EM_H OWFX_EM_H
enum { MK_MAIN, MK_SIDE, MK_READY, MK_THREAD, MK_COUNT };
DOOMO_STATIC_ASSERT(MK_COUNT == OWFX_MK_COUNT, owfx_marker_count);
#define MM_W OWFX_MM_W
#define MM_H OWFX_MM_H
/* (integration, memory budget) the pixels live in the overworld's part of
 * the scene scratch (overworld_int.h) and are made again when it was lost */
#define mk_pix (ow_scr->fx.mk)
#define em_pix (ow_scr->fx.em)
#define mm_pix (ow_scr->fx.mm)
static DoomoImage mk_img[MK_COUNT];
static DoomoImage em_img[8];
static uint8_t fx_ready;
static int8_t mm_map = -1;

typedef struct { uint8_t outline, shade, fill, light, glyph; } BubbleCols;

static void glyph_stamp(uint8_t *pix, int w, int x0, int y0, int ch, uint8_t col, int rows)
{
    int cx, cy;
    if (ch < FONT_FIRST || ch > FONT_LAST) return;
    for (cx = 0; cx < 5; cx++) {
        uint8_t bits = doomo_font[ch - FONT_FIRST][cx];
        for (cy = 0; cy < rows; cy++)
            if (bits & (1 << cy)) pix[(y0 + cy) * w + x0 + cx] = col;
    }
}

/* Round bubble of radius r centred at (c, c) with a tail, shaded. */
static void bubble(uint8_t *pix, int w, int h, int r, const BubbleCols *c, int tail)
{
    int x, y, cc = r;
    memset(pix, 0, (size_t)(w * h));
    for (y = 0; y <= 2 * r; y++)
        for (x = 0; x <= 2 * r; x++) {
            int dx = x - cc, dy = y - cc, d = dx * dx + dy * dy;
            uint8_t col;
            if (d > r * r + r / 2) continue;
            if (d > (r - 1) * (r - 1) + r / 2) col = c->outline;
            else if (dx + dy > r - 1) col = c->shade;
            else if (dx + dy < -r + 1 && d > (r - 3) * (r - 3)) col = c->light;
            else col = c->fill;
            pix[y * w + x] = col;
        }
    if (tail) {
        int tx = cc;
        if (2 * r + 1 < h) { pix[(2 * r) * w + tx] = c->fill; pix[(2 * r + 1) * w + tx] = c->outline; }
        if (2 * r < h) { pix[(2 * r) * w + tx - 1] = c->outline; pix[(2 * r) * w + tx + 1] = c->outline; }
        if (2 * r + 2 < h) pix[(2 * r + 2) * w + tx] = c->outline;
    }
    /* glossy two-dot highlight */
    pix[(cc - r + 2) * w + cc - r + 3] = PAL_WHITE;
    pix[(cc - r + 3) * w + cc - r + 2] = PAL_WHITE;
}

static void make_images(void)
{
    static const BubbleCols mcol[MK_COUNT] = {
        { PAL_RAMP(RAMP_WOOD, 2), PAL_RAMP(RAMP_CANDY, 4), PAL_RAMP(RAMP_CANDY, 6), PAL_RAMP(RAMP_CANDY, 7), PAL_RAMP(RAMP_WOOD, 1) },
        { PAL_RAMP(RAMP_PASTEL_PINK, 1), PAL_RAMP(RAMP_PASTEL_PINK, 4), PAL_RAMP(RAMP_PASTEL_PINK, 5), PAL_RAMP(RAMP_PASTEL_PINK, 7), PAL_WHITE },
        { PAL_RAMP(RAMP_MINT, 1), PAL_RAMP(RAMP_MINT, 4), PAL_RAMP(RAMP_MINT, 5), PAL_RAMP(RAMP_MINT, 7), PAL_WHITE },
        { PAL_RAMP(RAMP_VAPE, 1), PAL_RAMP(RAMP_VAPE, 3), PAL_RAMP(RAMP_VAPE, 4), PAL_RAMP(RAMP_VAPE, 6), PAL_WHITE }
    };
    static const int mglyph[MK_COUNT] = { '!', '?', ICON_CHECK, '?' };
    /* --- S1 M5: slot 7 is the double-take "!" (EMO_BANG) --- */
    static const int eglyph[8] = { 0, '.', ICON_HEART, ICON_NOTE, ICON_ZZZ, ICON_DROP, ICON_SKULL, '!' };
    static const uint8_t ecol[8] = {
        0, PAL_GRAY_D, PAL_PAINT(PAINT_CHERRY, 1), PAL_PAINT(PAINT_COBALT, 1), PAL_PAINT(PAINT_SKY, 0),
        PAL_PAINT(PAINT_CYAN, 0), PAL_PAINT(PAINT_VAPE_PURPLE, 0), PAL_UI_RED
    };
    BubbleCols eb = { PAL_RAMP(RAMP_STONE, 3), PAL_RAMP(RAMP_STONE, 6), PAL_WHITE, PAL_WHITE, 0 };
    int i;
    for (i = 0; i < MK_COUNT; i++) {
        bubble(mk_pix[i], MK_W, MK_H, 6, &mcol[i], 1);
        glyph_stamp(mk_pix[i], MK_W, 4, 3, mglyph[i], mcol[i].glyph, 7);
        if (mglyph[i] == '!') glyph_stamp(mk_pix[i], MK_W, 5, 3, '!', mcol[i].glyph, 7);   /* bold */
        mk_img[i].w = MK_W;
        mk_img[i].h = MK_H;
        mk_img[i].pix = mk_pix[i];
        mk_img[i].uid = doomo_image_new_uid();
    }
    for (i = 1; i < 8; i++) {                                    /* S1: + EMO_BANG */
        bubble(em_pix[i], EM_W, EM_H, 5, &eb, 1);
        if (i == EMO_TALK) {
            int k;
            for (k = 0; k < 3; k++) em_pix[i][5 * EM_W + 3 + k * 2] = ecol[i];
        } else {
            glyph_stamp(em_pix[i], EM_W, 3, 2, eglyph[i], ecol[i], 7);
        }
        em_img[i].w = EM_W;
        em_img[i].h = EM_H;
        em_img[i].pix = em_pix[i];
        em_img[i].uid = doomo_image_new_uid();
    }
}

void owfx_scratch_lost(void)
{
    fx_ready = 0;
    mm_map = -1;
}

const DoomoImage *owfx_marker(int flags, int t)
{
    (void)t;
    if (!fx_ready) { make_images(); fx_ready = 1; }
    if (flags & NPCF_MAIN) return &mk_img[MK_MAIN];
    if (flags & NPCF_READY) return &mk_img[MK_READY];
    if (flags & NPCF_THREAD) return &mk_img[MK_THREAD];
    return &mk_img[MK_SIDE];
}

const DoomoImage *owfx_emote(int e)
{
    if (!fx_ready) { make_images(); fx_ready = 1; }
    if (e <= EMO_NONE || e > EMO_BANG) return NULL;      /* S1: + EMO_BANG */
    return &em_img[e];
}

/* ---- particles ------------------------------------------------------------------------ */
enum { PT_PETAL = 1, PT_FIREFLY, PT_WISP, PT_EMBER, PT_ASH, PT_BAT, PT_CONFETTI };
typedef struct { int16_t x, y; int8_t vx, vy; uint8_t kind, life, col, ph; } Part;
#define NPART 40
static Part parts[NPART];
static DoomoRng frng;
static int32_t last_camx, last_camy;
typedef struct { int16_t x, y; int16_t t; uint8_t col; } Firework;
static Firework fw[4];

static uint32_t arrow_obj_key;     /* the goal arrow's pulse (draw_compass, clarity C7) */
static uint8_t arrow_pulse;
static uint8_t arrow_shown;        /* the goal arrow was drawn last frame (its on-screen test has hysteresis) */
static uint32_t arrow_since;       /* ow.t when it last appeared or went */
#define OWFX_ARROW_HOLD 8

void owfx_init(void)
{
    if (!fx_ready) { make_images(); fx_ready = 1; }
    arrow_obj_key = 0;                 /* the arrow pulses on every arrival, then on every new objective */
    arrow_shown = 0;
    arrow_pulse = 0;
    memset(parts, 0, sizeof(parts));
    memset(fw, 0, sizeof(fw));
    rng_seed(&frng, 0xF00Du);
    last_camx = ow.camx;
    last_camy = ow.camy;
}

int owfx_daylight(void)
{
    int h = doomo_town.minute / 60, d;
    static const uint8_t by_hour[24] = { 4, 4, 4, 4, 4, 6, 9, 12, 15, 15, 15, 15, 15, 15, 15, 15, 15, 14, 12, 10, 8, 6, 5, 4 };
    d = by_hour[h % 24];
    if (ow.map == MAPID_HAHALAND_INVADED) d = 11;
    if (ow.map == MAPID_HELLVILE && d > 13) d = 13;
    if (ow.map == MAPID_HELLVILE && d < 7) d = 7;
    return d;
}

static void spawn(int kind)
{
    int i, sw = plat_screen_w(), sh = plat_screen_h();
    for (i = 0; i < NPART; i++) if (!parts[i].kind) break;
    if (i == NPART) return;
    parts[i].kind = (uint8_t)kind;
    parts[i].ph = (uint8_t)rng_range(&frng, 256);
    parts[i].life = (uint8_t)rng_between(&frng, 120, 250);
    switch (kind) {
    case PT_PETAL:
        parts[i].x = (int16_t)(rng_range(&frng, sw + 40) * 8 - 40 * 8);
        parts[i].y = -8 * 4;
        parts[i].vx = (int8_t)rng_between(&frng, 3, 6);
        parts[i].vy = (int8_t)rng_between(&frng, 3, 5);
        parts[i].col = (uint8_t)(rng_chance(&frng, 60) ? PAL_RAMP(RAMP_PASTEL_PINK, 6) : PAL_WHITE);
        break;
    case PT_FIREFLY:
        parts[i].x = (int16_t)(rng_range(&frng, sw) * 8);
        parts[i].y = (int16_t)(rng_range(&frng, sh) * 8);
        parts[i].vx = (int8_t)rng_between(&frng, -2, 2);
        parts[i].vy = (int8_t)rng_between(&frng, -2, 1);
        parts[i].col = PAL_RAMP(RAMP_CANDY, 7);
        break;
    case PT_WISP:
        parts[i].x = (int16_t)(rng_range(&frng, sw) * 8);
        parts[i].y = (int16_t)(sh * 8 + 8);
        parts[i].vx = (int8_t)rng_between(&frng, -2, 2);
        parts[i].vy = (int8_t)rng_between(&frng, -6, -3);
        parts[i].col = PAL_RAMP(RAMP_VAPE, (int)rng_between(&frng, 4, 7));
        break;
    case PT_EMBER:
        parts[i].x = (int16_t)(rng_range(&frng, sw) * 8);
        parts[i].y = (int16_t)(sh * 8 + 8);
        parts[i].vx = (int8_t)rng_between(&frng, -3, 3);
        parts[i].vy = (int8_t)rng_between(&frng, -10, -5);
        parts[i].col = PAL_RAMP(RAMP_LAVA, (int)rng_between(&frng, 4, 7));
        break;
    case PT_ASH:
        parts[i].x = (int16_t)(rng_range(&frng, sw) * 8);
        parts[i].y = -8;
        parts[i].vx = (int8_t)rng_between(&frng, -2, 2);
        parts[i].vy = (int8_t)rng_between(&frng, 2, 5);
        parts[i].col = PAL_RAMP(RAMP_STONE, (int)rng_between(&frng, 2, 5));
        break;
    case PT_BAT:
        parts[i].x = -8 * 8;
        parts[i].y = (int16_t)(rng_range(&frng, sh / 2) * 8 + 8 * 8);
        parts[i].vx = (int8_t)rng_between(&frng, 8, 14);
        parts[i].vy = (int8_t)rng_between(&frng, -2, 2);
        parts[i].col = PAL_RAMP(RAMP_VAPE, 0);
        break;
    case PT_CONFETTI:
        parts[i].x = (int16_t)(rng_range(&frng, sw) * 8);
        parts[i].y = -8;
        parts[i].vx = (int8_t)rng_between(&frng, -4, 4);
        parts[i].vy = (int8_t)rng_between(&frng, 4, 8);
        parts[i].col = PAL_PAINT(rng_range(&frng, 32), 2);
        break;
    default: break;
    }
}

static void fireworks_update(void)
{
    int i, sw = plat_screen_w(), sh = plat_screen_h();
    for (i = 0; i < 4; i++) {
        if (fw[i].t) {
            fw[i].t++;
            if (fw[i].t == 14) audio_sfx(SFX_CONFETTI);
            if (fw[i].t > 56) fw[i].t = 0;
        } else if (rng_chance(&frng, 2)) {
            fw[i].x = (int16_t)rng_between(&frng, 24, sw - 24);
            fw[i].y = (int16_t)rng_between(&frng, 18, sh / 3);
            fw[i].col = (uint8_t)rng_range(&frng, 32);
            fw[i].t = 1;
        }
    }
}

void owfx_update(void)
{
    int i, b = story_beat(), cx = ow.px / OW_CELL;
    int night = owfx_daylight() < 9, sw = plat_screen_w(), sh = plat_screen_h();
    int32_t dcx = (ow.camx - last_camx) * 2 / OWQ, dcy = (ow.camy - last_camy) * 2 / OWQ;   /* 1/8 px */
    last_camx = ow.camx;
    last_camy = ow.camy;
    if (dcx > 400 || dcx < -400 || dcy > 400 || dcy < -400) dcx = dcy = 0;
    /* spawn by mood */
    if (ow.map == MAPID_HAHALAND) {
        if (night) { if ((ow.t & 7) == 0) spawn(PT_FIREFLY); }
        else if ((ow.t & 7) == 0) spawn(PT_PETAL);
        if (!ow.visit && b < BEAT_C3_ERUPTION && cx >= 44 && (ow.t & 3) == 0) spawn(PT_WISP);
        if (!ow.visit && b >= BEAT_C2_VAPOR && b < BEAT_C3_ERUPTION && (ow.t & 31) == 0) spawn(PT_WISP);
    } else if (ow.map == MAPID_HAHALAND_INVADED) {
        if ((ow.t & 1) == 0) spawn(PT_EMBER);
        if ((ow.t & 3) == 0) spawn(PT_ASH);
    } else if (ow.map == MAPID_HELLVILE) {
        if ((ow.t % 47) == 0) spawn(PT_BAT);
        if ((ow.t & 7) == 0) spawn(PT_WISP);
        if (night && (ow.t & 15) == 0) spawn(PT_FIREFLY);
    } else if (ow.map == MAPID_PARK_UNITED) {
        if ((ow.t & 3) == 0) spawn(PT_CONFETTI);
        if (night || b == BEAT_C4_STAGE || (ow.t & 1)) fireworks_update();
    }
    for (i = 0; i < NPART; i++) {
        Part *p = &parts[i];
        if (!p->kind) continue;
        p->x = (int16_t)(p->x + p->vx - dcx);
        p->y = (int16_t)(p->y + p->vy - dcy);
        if (p->kind == PT_PETAL || p->kind == PT_CONFETTI) p->x = (int16_t)(p->x + owfx_wave40_3((int)ow.t + p->ph));
        if (p->kind == PT_FIREFLY) { p->vx = (int8_t)ui_wave((int)ow.t + p->ph * 4, 80, 3); p->vy = (int8_t)ui_wave((int)ow.t + p->ph * 7, 110, 2); }
        if (--p->life == 0 || p->x < -64 * 8 || p->x > (sw + 64) * 8 || p->y < -32 * 8 || p->y > (sh + 32) * 8)
            p->kind = 0;
    }
}

void owfx_draw_world(void)
{
    int i, k;
    uint32_t t = doomo_frame_count();
    for (i = 0; i < NPART; i++) {
        const Part *p = &parts[i];
        int x = p->x / 8, y = p->y / 8;
        if (!p->kind) continue;
        switch (p->kind) {
        case PT_PETAL:
            plat_rect(x, y, 2, 1, p->col);
            plat_rect(x + (((t + p->ph) >> 3) & 1), y + 1, 1, 1, ui_darker(p->col));
            break;
        case PT_FIREFLY:
            if (((t + p->ph) & 31) < 20) {
                plat_rect(x - 1, y, 3, 1, p->col);
                plat_rect(x, y, 1, 1, PAL_WHITE);
                plat_rect(x, y - 1, 1, 1, p->col);
                plat_rect(x, y + 1, 1, 1, p->col);
            }
            break;
        case PT_WISP:
            plat_checker(x, y, 3, 3, p->col);
            break;
        case PT_EMBER:
            plat_rect(x, y, 1, ((t + p->ph) & 4) ? 2 : 1, p->col);
            break;
        case PT_ASH:
            plat_rect(x, y, 1, 1, p->col);
            break;
        case PT_BAT: {
            int f = ((t + p->ph) >> 2) & 1;
            plat_rect(x - 2, y - f, 2, 1, p->col);
            plat_rect(x + 1, y - f, 2, 1, p->col);
            plat_rect(x, y, 1, 1, p->col);
            break; }
        case PT_CONFETTI:
            plat_rect(x, y, ((t + p->ph) & 8) ? 2 : 1, 2, p->col);
            break;
        default: break;
        }
    }
    for (i = 0; i < 4; i++) {
        const Firework *f = &fw[i];
        if (!f->t) continue;
        if (f->t < 14) {
            int y = plat_screen_h() - (plat_screen_h() - f->y) * f->t / 14;
            plat_rect(f->x, y, 1, 3, PAL_RAMP(RAMP_CANDY, 7));
        } else {
            uint8_t c = PAL_PAINT(f->col, f->t > 44 ? 0 : f->t > 30 ? 1 : 2);
#ifdef DOOMO_PLATFORM_GBA
            /* Firework ages and all fourteen trajectories are fixed. The
             * ROM table contains the exact original integer coordinates,
             * including falling/trail offsets and negative rounding. */
            if (f->t <= 56) {
                const OwFireworkOffset *p = ow_firework_offsets[f->t - 14];
                for (k = 0; k < 14; k++, p++) {
                    int sx = f->x + p->x, sy = f->y + p->y;
                    plat_rect(sx, sy, 2, 2, c);
                    if (f->t < 30) plat_rect(sx - p->trail_x, sy - p->trail_y, 1, 1, PAL_WHITE);
                }
            } else
#endif
            {
                int r = (f->t - 14) * 3 / 2, n = 14;
                for (k = 0; k < n; k++) {
                    int a = k * DOOMO_ANG_FULL / n + f->t * 8;
                    int sx = f->x + FIX2INT(fx_cos(a) * r), sy = f->y + FIX2INT(fx_sin(a) * r) + (f->t - 14) / 6;
                    plat_rect(sx, sy, 2, 2, c);
                    if (f->t < 30) plat_rect(sx - (FIX2INT(fx_cos(a) * 3)), sy - FIX2INT(fx_sin(a) * 3), 1, 1, PAL_WHITE);
                }
            }
        }
    }
}

/* ---- HUD -------------------------------------------------------------------------------- */
static int hud_style(void)
{
    if (ow.map == MAPID_HAHALAND_INVADED) return WIN_HELL;
    if (ow.map == MAPID_HELLVILE) return WIN_DARK;
    return WIN_CUTE;
}

void owfx_world_to_screen(int32_t x, int32_t y, int *sx, int *sy)
{
    *sx = (int)((x - ow.camx) / (4 * OWQ)) + plat_screen_w() / 2;
    *sy = (int)((y - ow.camy) / (4 * OWQ)) + plat_screen_h() / 2;
}

static void fit(char *dst, const char *src, int cap, int maxw)
{
    int n;
    doomo_snprintf(dst, cap, "%s", src);
    n = (int)strlen(dst);
    while (n > 3 && ui_text_width(dst) > maxw) {
        n--;
        dst[n] = 0;
        dst[n - 1] = '.';
        dst[n - 2] = '.';
    }
}

static void pill(int x, int y, int w, int h, int style)
{
    const UiStyle *st = ui_style(style);
    ui_round_rect(x, y + 1, w, h, 4, st->outline);
    ui_round_rect(x, y, w, h, 4, st->outline);
    ui_round_rect(x + 1, y + 1, w - 2, h - 2, 3, st->fill);
    plat_rect(x + 3, y + 2, w - 6, 1, st->gloss);
}

/* The objective pill's star strip, in pill coordinates: the star (r 4, a 9 x 9
 * mask) at (8, 6 + bob), bob -1..1, covers x 4..12 and y 1..11; every pixel
 * of it lies inside the pill's flat fill (the corners' insets are < 4) except
 * the gloss row at y 2, which pill() draws from x 3 to w - 4. */
#define STAR_HX 4
#define STAR_HY 1
#define STAR_HW 9
#define STAR_HH 11

/* Redraw the strip the way pill() and ui_star() leave it: the fill, the
 * gloss row, the star on top (the same calls' pixels, in the same order). */
static void objective_star(int x, int y, int w, int bob, const UiStyle *st)
{
    (void)w;
    plat_rect(x + STAR_HX, y + STAR_HY, STAR_HW, STAR_HH, st->fill);
    plat_rect(x + STAR_HX, y + 2, STAR_HW, 1, st->gloss);
    ui_star(x + 8, y + 6 + bob, 4, ow.visit ? PAL_UI_MINT : PAL_UI_GOLD);
}

/* CL1 (clarity C1): the objective pill's text and size, worked out once a frame: the HUD band under it is where
 * the toast's lane and the region banner go, so neither ever covers the goal. */
typedef struct ObjPill { const char *o; const char *text; char buf[96]; uint32_t key; int maxw, w, lines, ph; } ObjPill;

/* The size of the text shown last: measuring and wrapping it again on every frame was 0.4 ms on the GBA. The key
 * covers the text, the room for it and every option its size depends on. */
static uint32_t pill_key;
static int16_t pill_w, pill_lines;

static int objective_pill(ObjPill *g)
{
    int text_width;
    g->o = ow.visit ? "Free stroll - enjoy the town!" : story_objective();
    g->maxw = plat_screen_w() - 92;
    if (!g->o || !g->o[0]) return 0;
    g->text = g->o;
    if (strlen(g->o) >= sizeof(g->buf)) {
        doomo_snprintf(g->buf, sizeof(g->buf), "%s", g->o);
        g->text = g->buf;
    }
    g->key = ui_key_str(ui_key_int(ui_panel_key(), g->maxw), g->text);
    if (g->key != pill_key || !pill_lines) {
        text_width = ui_text_width(g->text);
        if (text_width <= g->maxw) {
            pill_lines = 1;
            pill_w = (int16_t)(text_width + 20);
        } else {
            pill_lines = (int16_t)ui_text_wrap(0, 0, g->maxw, g->text, 0, 0);
            pill_w = (int16_t)(g->maxw + 20);
        }
        pill_key = g->key;
    }
    g->lines = pill_lines;
    g->w = pill_w;
    if (g->lines > 2) {
        fit(g->buf, g->o, sizeof(g->buf), g->maxw * 2 - 12);
        g->text = g->buf;
        g->lines = 2;
    }
    g->ph = g->lines * FONT_LINE + 5;
    return 1;
}

static void draw_objective(int style, const ObjPill *g)
{
    const char *buf = g->text;
    int maxw = g->maxw, w = g->w, x = 3, y = 3, lines = g->lines, bob, ph = g->ph;
    const UiStyle *st = ui_style(style);
    uint32_t t = doomo_frame_count(), key;
    if (plat_draw_skipped()) return;
    bob = ui_wave((int)t, 40, 1);
    if (UI_PANELS && !ui_toast_over(x, y, w, ph)) {
        /* G7: a retained panel. The star's bob is its only motion, so the
         * star is not in the panel: its strip (the pill's flat fill, the
         * gloss row across it, the star) is the panel's hole, redrawn on
         * every frame, and the bob stays out of the key. While a toast
         * covers the pill the panel would be spoiled on every frame (and
         * recaptured on a retry cycle), so then it is drawn plainly. */
        key = ui_key_int(g->key, style | lines << 4 | (ow.visit != 0) << 8);
        if (!plat_panel_begin(PANEL_OW_OBJECTIVE, x, y, w, ph, key)) {
            plat_panel_end();
            objective_star(x, y, w, bob, st);
            return;
        }
        pill(x, y, w, lines * FONT_LINE + 4, style);
        if (lines == 1) ui_text(x + 15, y + 3, buf, st->text);
        else ui_text_wrap(x + 15, y + 3, maxw, buf, st->text, 1);
        plat_panel_hole(x + STAR_HX, y + STAR_HY, STAR_HW, STAR_HH);
        plat_panel_end();
        objective_star(x, y, w, bob, st);
        return;
    }
    pill(x, y, w, lines * FONT_LINE + 4, style);
    ui_star(x + 8, y + 6 + bob, 4, ow.visit ? PAL_UI_MINT : PAL_UI_GOLD);
    if (lines == 1) ui_text(x + 15, y + 3, buf, st->text);
    else ui_text_wrap(x + 15, y + 3, maxw, buf, st->text, 1);
}

static void draw_clock(int style)
{
    static char tbuf[16], mbuf[16];          /* written again only when the time, the money or an option changes */
    static uint32_t text_key;
    static int16_t text_w;
    int sw = plat_screen_w(), w, x, y = 3;
    const UiStyle *st = ui_style(style);
    int night = town_is_night(), use;
    uint32_t key;
    if (plat_draw_skipped()) return;
    key = ui_key_int(ui_panel_key(), (int)doomo_town.minute << 1 | (opt_get(OPT_CLOCK_24H) != 0));
    key = ui_key_int(key, (int)doomo_town.money);
    if (key != text_key || !text_w) {
        town_time_str(tbuf, sizeof(tbuf));
        doomo_snprintf(mbuf, sizeof(mbuf), "H$%u", (unsigned)doomo_town.money);   /* C16: one currency name, H$ */
        text_w = (int16_t)(DOOMO_MAX(ui_text_width(tbuf), ui_text_width(mbuf) + 8) + 16);
        text_key = key;
    }
    w = text_w;
    x = sw - w - 3;
    /* G7: a retained panel, unless a toast covers it (then it is spoiled on
     * every frame: draw it plainly, see draw_objective) */
    use = UI_PANELS && !ui_toast_over(x, y, w, 23);
    if (use) {
        key = ui_key_int(key, style | (night != 0) << 4);
        if (!plat_panel_begin(PANEL_OW_CLOCK, x, y, w, 23, key)) { plat_panel_end(); return; }
    }
    pill(x, y, w, 22, style);
    if (night) {
        ui_fill_circle(x + 7, y + 6, 3, PAL_RAMP(RAMP_CANDY, 6));
        ui_fill_circle(x + 8, y + 5, 2, st->fill);
    } else {
        ui_fill_circle(x + 7, y + 6, 3, PAL_RAMP(RAMP_CANDY, 6));
        plat_rect(x + 6, y + 4, 1, 1, PAL_WHITE);
    }
    ui_text(x + 13, y + 3, tbuf, st->text);
    plat_text(x + 4, y + 12, STR_ICON_COIN, PAL_UI_GOLD);
    ui_text(x + 13, y + 12, mbuf, st->text);
    if (use) plat_panel_end();
}

/* The prompt shows only once its text has stayed the same for OWFX_PROMPT_SETTLE overworld ticks
 * (OWFX_PROMPT_SETTLE_MOVING while the player walks or runs): passing a sign or the edge of a
 * resident's reach used to flash "A Read" for one or two frames (tools/flicker_suite.py found it on
 * every port). Pressing A still acts at once. */
#define OWFX_PROMPT_SETTLE 3
#define OWFX_PROMPT_SETTLE_MOVING 8
static uint32_t prompt_key, prompt_since;

static void draw_prompt(int style)
{
    char buf[48];
    const char *what = NULL;
    int sw = plat_screen_w(), sh = plat_screen_h(), w, x, y;
    const UiStyle *st = ui_style(style);
    if (story_talking() || ow.pause) return;
    buf[0] = 0;
    if (ow.near_npc >= 0) {
        const DoomoResident *r = town_res(ow_npcs[ow.near_npc].id);
        if (r) { doomo_snprintf(buf, sizeof(buf), STR_ICON_A " Talk to %s", r->name); what = buf; }
    } else if (ow.near_spot >= 0) {
        what = STR_ICON_A " Look closer";
    } else if (ow.near_door) {
        doomo_snprintf(buf, sizeof(buf), STR_ICON_A " Enter %s", story_place_name(ow.near_door));
        what = buf;
    } else if (ow.near_prop >= 0) {
        switch (ow_props[ow.near_prop].type) {
        case THING_PROP_SIGN: what = STR_ICON_A " Read"; break;
        case THING_PROP_FLOWERS: what = STR_ICON_A " Pick flowers"; break;
        case THING_PROP_MAILBOX: what = STR_ICON_A " Peek inside"; break;
        case THING_PROP_FOUNTAIN: what = STR_ICON_A " Make a wish"; break;
        default: break;
        }
    }
    /* CL1 (clarity C1): the first controls hint is shown here, in the prompt slot, once the region banner has
     * gone (it used to be a toast over the objective) */
    if (!what && ow.visit && !ow.banner_t)
        what = "START Menu  SEL+B City Map";
    else if (!what && ow.hint_t && !ow.banner_t) what = OW_CONTROLS_HINT;
    if (!what) { prompt_key = 0; return; }
    {
        uint32_t k = ui_key_str(1, what);
        if (k != prompt_key) { prompt_key = k; prompt_since = ow.t; }
        if (ow.t - prompt_since < (ow.moving ? OWFX_PROMPT_SETTLE_MOVING : OWFX_PROMPT_SETTLE)) return;
    }
    if (plat_draw_skipped()) return;
    w = ui_text_width(what) + 14;
    x = (sw - w) / 2;
    y = sh - 17 + ui_wave((int)doomo_frame_count(), 50, 1);
    /* G7: the bob moves the panel's rect, so it is not in the key */
    if (UI_PANELS && !plat_panel_begin(PANEL_OW_PROMPT, x, y, w, 14,
                                       ui_key_int(ui_key_str(ui_panel_key(), what), style))) {
        plat_panel_end();
        return;
    }
    pill(x, y, w, 13, style);
    ui_text(x + 7, y + 3, what, st->text);
    if (UI_PANELS) plat_panel_end();
}

/* SP3: the episode card: "Chapter 1 - Episode 2" between two stars, the episode's name under it. It stands still for
 * most of its time, so a platform may keep it: a retained panel, under the id of Free Play's ticker, which no story
 * ever shows. */
#define CARD_H 24
static void draw_card(int cx, int y, int w, const char *head, int style)
{
    const UiStyle *st = ui_style(style);
    int x = cx - w / 2;
    if (UI_PANELS) {
        uint32_t key = ui_key_str(ui_key_str(ui_key_int(ui_panel_key(), style), head), ow.banner);
        if (!plat_panel_begin(PANEL_FP_TICKER, x, y, w, CARD_H + 1, key)) { plat_panel_end(); return; }
    }
    ui_round_rect(x, y + 1, w, CARD_H, 5, st->outline);
    ui_round_rect(x, y, w, CARD_H, 5, st->outline);
    ui_round_rect(x + 1, y + 1, w - 2, CARD_H - 2, 4, st->title_bg);
    plat_rect(x + 5, y + 2, w - 10, 1, ui_lighter(st->title_bg));
    plat_text(x + 7, y + 4, STR_ICON_STAR, PAL_UI_GOLD);
    plat_text(x + w - 13, y + 4, STR_ICON_STAR, PAL_UI_GOLD);
    ui_text_center(cx, y + 4, head, st->title);
    ui_text_shadow(cx - ui_text_width(ow.banner) / 2, y + 13, ow.banner, st->title, st->outline);
    if (UI_PANELS) plat_panel_end();
}

/* CL1 (clarity C1): the region banner sits under the HUD band (it used to cover the objective's second line); a
 * toast sliding along the same rows pushes it one row further down. The episode card uses the same slot. Returns the
 * row the goal arrow stays below: the band's, or the card's, which is wide and is to be read. */
static int draw_banner(int style, int band)
{
    int sw = plat_screen_w(), y, y0 = band + 2, age, w, h = 15;
    char head[40];
    if (!ow.banner || !ow.banner_t) return band;
    w = ui_text_width(ow.banner) + 18;
    if (ow.card) {
        story_card_heading(head, (int)sizeof(head));
        w = DOOMO_MAX(w, ui_text_width(head) + 34);
        h = CARD_H + 1;
    }
    if (ui_toast_over(sw / 2 - w / 2, y0, w, h)) y0 += UI_TOAST_H + 2;
    /* it rises into place from below and sinks away again, so it never passes over the band */
    age = 100 - ow.banner_t;
    y = y0;
    if (age < 10) y = y0 + (10 - age) * 2;
    if (ow.banner_t < OW_CARD_SINK) y = y0 + (OW_CARD_SINK - ow.banner_t) * 2;
    if (!ow.card) { ui_title(sw / 2, y, ow.banner, style); return band; }
    draw_card(sw / 2, y, w, head, style);
    return y0 + CARD_H;
}

/* ---- the goal arrow (clarity C7) -------------------------------------------------------------
 * A filled triangle at the edge of the screen, pointing at the current goal while it is off screen,
 * kept below the HUD band (the objective pill and the clock end at y 26; the arrow's top stays at
 * y >= OWFX_ARROW_TOP) so it never reads as part of the pill. The first 60 ticks after the objective
 * changes it pulses (it bobs along its own direction and its outline flashes white) so a new goal is
 * noticed. Spans only: one plat_rect per row, about 2 x 15 rows a frame. */
/* Fill the triangle (x0,y0) (x1,y1) (x2,y2) with one span per row (vertices in pixels). The edges are
 * stepped in 16.16 (three divides a triangle, none a row: the GBA divides in software). */
static void tri_fill(int x0, int y0, int x1, int y1, int x2, int y2, uint8_t col)
{
    int y, t;
    int32_t xl, xs, dl, ds;
#define SWAPI(a, b) do { t = a; a = b; b = t; } while (0)
    if (y1 < y0) { SWAPI(y0, y1); SWAPI(x0, x1); }
    if (y2 < y0) { SWAPI(y0, y2); SWAPI(x0, x2); }
    if (y2 < y1) { SWAPI(y1, y2); SWAPI(x1, x2); }
#undef SWAPI
    if (y2 == y0) return;
    /* the long edge 0-2, and the short edges 0-1 (above y1) and 1-2 (from y1 on) */
    /* 16.16 by * 65536, not << 16: an edge can run left (a negative step) and an arrow near the left
     * edge can start at a negative x, and shifting a negative value left is undefined (UBSan) */
    dl = (int32_t)(((int32_t)(x2 - x0) * 65536) / (y2 - y0));
    ds = y1 > y0 ? (int32_t)(((int32_t)(x1 - x0) * 65536) / (y1 - y0)) : 0;
    xl = (int32_t)x0 * 65536;
    xs = (int32_t)x0 * 65536;
    for (y = y0; y <= y2; y++) {
        int a, b;
        if (y == y1) {
            xs = (int32_t)x1 * 65536;
            ds = y2 > y1 ? (int32_t)(((int32_t)(x2 - x1) * 65536) / (y2 - y1)) : 0;
        }
        a = (int)(xl >> 16);
        b = (int)(xs >> 16);
        if (a > b) { t = a; a = b; b = t; }
        plat_rect(a, y, b - a + 1, 1, col);
        xl += dl;
        xs += ds;
    }
}

/* One arrow shape (a head and a stem, so it reads as pointing even at 240x160) centred on (cx, cy),
 * pointing along (c, s) (16.16 cos / sin); grow > 0 draws it that many pixels fatter (the outline). */
static void arrow_shape(int cx, int cy, fix16 c, fix16 s, int grow, uint8_t col)
{
#define AX(f, g) (cx + FIX2INT(c * (f)) - FIX2INT(s * (g)))
#define AY(f, g) (cy + FIX2INT(s * (f)) + FIX2INT(c * (g)))
    int hw = 6 + grow, sw = 2 + grow, tip = 9 + grow, back = 7 + grow;
    /* the head: tip ahead, base across at +1 */
    tri_fill(AX(tip, 0), AY(tip, 0), AX(1 - grow, hw), AY(1 - grow, hw), AX(1 - grow, -hw), AY(1 - grow, -hw), col);
    /* the stem: a quad from the head back to the tail, two triangles */
    tri_fill(AX(2, sw), AY(2, sw), AX(2, -sw), AY(2, -sw), AX(-back, sw), AY(-back, sw), col);
    tri_fill(AX(2, -sw), AY(2, -sw), AX(-back, -sw), AY(-back, -sw), AX(-back, sw), AY(-back, sw), col);
#undef AX
#undef AY
}

static void goal_arrow(int cx, int cy, fix16 c, fix16 s, uint8_t out, uint8_t fill)
{
    arrow_shape(cx, cy, c, s, 2, out);
    arrow_shape(cx, cy, c, s, 0, fill);
}

static void draw_compass(int band)
{
    int map, tx, ty, sx, sy, sw = plat_screen_w(), sh = plat_screen_h();
    int32_t wx, wy, dx, dy;
    int id;
    uint32_t t = doomo_frame_count(), ok;
    if (ow.visit || story_talking()) { arrow_shown = 0; arrow_since = ow.t; return; }
    ok = ui_key_str(0, story_objective());
    if (ok != arrow_obj_key) { arrow_obj_key = ok; arrow_pulse = 60; }
    else if (arrow_pulse) arrow_pulse--;
    id = story_target(&map, &tx, &ty);
    if (map < 0) { arrow_shown = 0; arrow_since = ow.t; return; }
    if (map != ow.map && !(map == MAPID_HAHALAND && ow.map == MAPID_HAHALAND_INVADED) &&
        !(map == MAPID_HAHALAND_INVADED && ow.map == MAPID_HAHALAND)) { arrow_shown = 0; arrow_since = ow.t; return; }
    if (id >= 0) {
        int k = ownpc_find(id);
        if (k >= 0) { wx = ow_npcs[k].x; wy = ow_npcs[k].y; }
        else { wx = (int32_t)tx * OW_CELL + OW_CELL / 2; wy = (int32_t)ty * OW_CELL + OW_CELL / 2; }
    } else {
        wx = (int32_t)tx * OW_CELL + OW_CELL / 2;
        wy = (int32_t)ty * OW_CELL + OW_CELL / 2;
    }
    owfx_world_to_screen(wx, wy, &sx, &sy);
    /* on screen: no arrow. A hidden arrow comes back only once the goal is 10 px further out than
     * where a shown one goes away, so a goal at the edge of the picture (or a walk along it) cannot
     * make the arrow blink on and off. (The band is on the hidden side: the arrow is drawn pixel by
     * pixel, and keeping it up longer cost the GBA up to 2.7 fps while running.) */
    {
        int in = arrow_shown ? 12 : 2, inside = sx > in && sx < sw - in && sy > 30 + in - 12 &&
                                                sy < sh - 22 - (in - 12);
        /* and either state holds for OWFX_ARROW_HOLD ticks (a run can cross the band in two frames) */
        if (inside != !arrow_shown && ow.t - arrow_since >= OWFX_ARROW_HOLD) {
            arrow_shown = (uint8_t)!inside;
            arrow_since = ow.t;
        }
        if (!arrow_shown) return;
    }
    dx = sx - sw / 2;
    dy = sy - sh / 2;
    {
        int a = fx_atan2(dy, dx), r, ex, ey, bob, top;
        int hw = sw / 2 - 12, hh = sh / 2 - 22;
        fix16 c = fx_cos(a), s = fx_sin(a);
        /* walk out along the ray until we hit the inset border */
        for (r = 8; r < 400; r += 2) {
            ex = FIX2INT(c * r);
            ey = FIX2INT(s * r);
            if (ex > hw || ex < -hw || ey > hh || ey < -hh) break;
        }
        ex += sw / 2;
        ey += sh / 2 + 4;
        /* (C7, CL1) never in the HUD band: the arrow's top stays under the pill and the clock (the band grows
         * with a two-line objective) */
        top = DOOMO_MAX(OWFX_ARROW_TOP, band + 4) + 8;
        if (ey < top) ey = top;
        bob = arrow_pulse ? ui_wave((int)t, 12, 3) : ui_wave((int)t, 30, 1);
        ex -= FIX2INT(c * (2 - bob));
        ey -= FIX2INT(s * (2 - bob));
        if (ey < top) ey = top;
        goal_arrow(ex, ey, c, s,
                   arrow_pulse && (t & 4) ? PAL_WHITE : PAL_RAMP(RAMP_WOOD, 2),
                   ow.map == MAPID_HAHALAND_INVADED || ow.map == MAPID_HELLVILE ? PAL_RAMP(RAMP_LAVA, 6) : PAL_UI_GOLD);
    }
}

/* CL1: the HUD band's bottom row, as this frame's HUD drew it (0: no HUD lane this frame; tests, hud-watch) */
static int16_t hud_band, hud_obj[4];
static uint32_t hud_lane_at;             /* the frame whose HUD set the toast lane (not under the pause panel) */
int owfx_hud_band(int *obj_x, int *obj_y, int *obj_w, int *obj_h)
{
    if (obj_x) *obj_x = hud_obj[0];
    if (obj_y) *obj_y = hud_obj[1];
    if (obj_w) *obj_w = hud_obj[2];
    if (obj_h) *obj_h = hud_obj[3];
    return hud_lane_at == doomo_frame_count() ? hud_band : 0;
}

void owfx_draw_hud(void)
{
    int style = hud_style(), band = 3 + 23, has;     /* the clock pill: y 3, 23 rows */
    ObjPill g;
    has = objective_pill(&g);
    if (has) band = DOOMO_MAX(band, 3 + g.ph);
    hud_band = (int16_t)band;
    hud_obj[0] = 3; hud_obj[1] = 3; hud_obj[2] = (int16_t)(has ? g.w : 0); hud_obj[3] = (int16_t)(has ? g.ph : 0);
    /* CL1 (clarity C1): toasts slide in under the HUD band, never over the goal or the clock. Under the pause
     * panel the HUD is behind it, and the toast keeps the screen's top row (over the panel's title). */
    if (!ow.pause) { ui_toast_lane(band + 3); hud_lane_at = doomo_frame_count(); }
    if (has) draw_objective(style, &g);
    draw_clock(style);
    draw_compass(draw_banner(style, band));
    draw_prompt(style);
    if (ow.minimap) {
        int s = plat_screen_h() >= 200 ? 2 : 1;
        int mw = doomo_map.w * s, mh = doomo_map.h * s;
        owfx_minimap(plat_screen_w() - mw - 6, plat_screen_h() - mh - 22, s, ow.map);
    }
}

/* ---- the mini-map ------------------------------------------------------------------------ */
static DoomoImage mm_img;

static int mm_rank(const DoomoCell *c)
{
    if (c->tag >= STORY_TAG_DOOR && c->tag < STORY_TAG_DOOR + PLACE_COUNT) return 4;
    if (c->flags & (CELL_WATER | CELL_LAVA)) return 3;
    if (c->wall) return 2;
    if (c->floor_tex == TEX_PATH || c->floor_tex == TEX_TILE_FLOOR || c->floor_tex == TEX_HELL_ROCK) return 1;
    return 0;
}

static void mm_build(void)
{
    int x, y, w = (doomo_map.w + 1) / 2, h = (doomo_map.h + 1) / 2;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            const DoomoCell *best = map_cell_safe(&doomo_map, x * 2, y * 2);
            int k, br = mm_rank(best);
            uint8_t col;
            for (k = 1; k < 4; k++) {
                const DoomoCell *c = map_cell_safe(&doomo_map, x * 2 + (k & 1), y * 2 + (k >> 1));
                int r = mm_rank(c);
                if (r > br) { br = r; best = c; }
            }
            if (br == 4) col = PAL_UI_GOLD;
            else if (best->wall) col = palette_darker(texture_avg(best->floor_tex ? best->floor_tex : best->wall));
            else {
                col = texture_avg(best->floor_tex);
                if (best->floor_h > 0) col = palette_lighter(col);
            }
            mm_pix[y * w + x] = col ? col : PAL_GRAY_D;
        }
    mm_img.w = (uint16_t)w;
    mm_img.h = (uint16_t)h;
    mm_img.pix = mm_pix;
    mm_img.uid = doomo_image_new_uid();
    mm_map = (int8_t)map_current_id();
}

/* SP4: somebody with a mission of the thread, on the mini-map and in its legend */
void owfx_thread_dot(int x, int y, int s)
{
    plat_rect(x - 1, y - 1, s + 2, s + 2, OWFX_THREAD_COL);
    plat_rect(x, y, s, s, PAL_WHITE);
}

int owfx_minimap(int x, int y, int s, int map_id)
{
    int pcx, pcy, tx, ty, tmap, k, threads = 0;
    uint32_t t = doomo_frame_count();
    const UiStyle *st = ui_style(hud_style());
    (void)map_id;
    /* the quest log draws this too; it keeps nothing in the scratch, so it
     * may take it (the overworld rebuilds what it holds when it resumes) */
    ow_scratch_claim();
    if (mm_map != map_current_id() || mm_img.w != (doomo_map.w + 1) / 2) mm_build();
    ui_round_rect(x - 3, y - 3, doomo_map.w * s + 6, doomo_map.h * s + 6, 3, st->outline);
    plat_image(x, y, &mm_img, s * 2, 0, 0);
    /* citizens */
    for (k = 0; k < ow_npc_count; k++) {
        int nx = ow_npcs[k].x / OW_CELL, ny = ow_npcs[k].y / OW_CELL;
        uint8_t c = ow_npcs[k].kind == NK_DEMON ? PAL_UI_RED :
                    (ow_npcs[k].flags & NPCF_MAIN) ? PAL_UI_GOLD :
                    (ow_npcs[k].flags & (NPCF_SIDE | NPCF_READY)) ? PAL_UI_PINK : PAL_WHITE;
        plat_rect(x + nx * s, y + ny * s, s, s, c);
        threads += (ow_npcs[k].flags & NPCF_THREAD) != 0;
    }
    if (threads)                                       /* over the others: a dot in the crowd is easy to miss */
        for (k = 0; k < ow_npc_count; k++)
            if (ow_npcs[k].flags & NPCF_THREAD)
                owfx_thread_dot(x + ow_npcs[k].x / OW_CELL * s, y + ow_npcs[k].y / OW_CELL * s, s);
    if (!ow.visit && story_target(&tmap, &tx, &ty) >= -1 && tmap == map_current_id() && (t & 16))
        ui_star(x + tx * s + s / 2, y + ty * s + s / 2, 3 + s, PAL_UI_GOLD);
    pcx = ow.px / OW_CELL;
    pcy = ow.py / OW_CELL;
    owfx_you_marker(x + pcx * s + s / 2, y + pcy * s + s / 2, s, t);
    return threads;
}

/* (clarity C7) "you" on the maps: always drawn (it used to blink off half the time), a black-ringed dot
 * whose ring flashes white and pink so it is the first thing found on a busy map. */
void owfx_you_marker(int cx, int cy, int s, uint32_t t)
{
    int r = s + 1;
    plat_rect(cx - r - 1, cy - r - 1, 2 * r + 3, 2 * r + 3, PAL_BLACK);
    plat_rect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, (t & 8) ? PAL_WHITE : PAL_UI_PINK);
    plat_rect(cx - r + 1, cy - r + 1, 2 * r - 1, 2 * r - 1, PAL_UI_MINT);
}

/* ---- pause panel ------------------------------------------------------------------------ */
extern const char *const ow_pause_names[];
int ow_pause_count(void);
int ow_pause_row(int i, const char **help);   /* CL2 (C11): 1 = available; the row's help line */

void owfx_draw_pause_ex(int settled);
void owfx_draw_pause(void) { owfx_draw_pause_ex(0); }

/* settled = 1: the backdrop in the platform's held pages is already dimmed
 * and has the window's shadow and the title pill's shadow (P2/P3); only what
 * changes is repainted: the window, the pill, and shading inside the window */
void owfx_draw_pause_ex(int settled)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), style = hud_style();
    int big = sh >= 200, w = big ? 236 : 196, h = big ? 196 : 148;   /* C11: room for the help line */
    int x = (sw - w) / 2, y = (sh - h) / 2 + 4, i, bh = big ? 16 : 12, by;   /* CL4: 9 rows, 12 px apart at 240x160 */
    const DoomoResident *p = town_res(playas_slot());
    const UiStyle *st = ui_style(style);
    char buf[48];
    uint32_t t = doomo_frame_count();
    /* dim the world everywhere but under the opaque window (a full-screen
     * shade wasted ~70% of its pixels on ones the window then painted over) */
    if (settled) ui_shade_clip(x, y, w, h);
    else ui_dim_under_window_pop(x, y, w, h, ow.pause_t, 8);
    if (!ui_window_pop(x, y, w, h, style, ow.pause_t)) { ui_shade_clip_off(); return; }
    ui_title(sw / 2, y - 6, "Paused", style);
    /* you, waving */
    if (p) {
        const DoomoImage *fig = figure_image_res(p, p->status, ((t / 40) & 3) == 1 ? EXPR_HAPPY : EXPR_NEUTRAL);
        int fy = y + 12 + ui_wave((int)t, 60, 1);
        ui_fill_ellipse(x + 34, y + 12 + FIGURE_H - 1, 18, 4, st->fill_lo);
        if (fig) plat_image(x + 10, fy, fig, 1, 0, 0);
        ui_text_center(x + 34, y + FIGURE_H + 16, p->name, st->title);
    }
    by = y + h - (big ? 40 : 30);
    doomo_snprintf(buf, sizeof(buf), "Ch.%d", story_chapter() == STORY_CH_DONE ? 4 : story_chapter());
    if (!ow.visit) ui_text(x + 8, by, buf, st->text_dim);
    doomo_snprintf(buf, sizeof(buf), STR_ICON_COIN "H$%u", (unsigned)doomo_town.money);
    ui_text(x + 8, by + 9, buf, st->text);
    doomo_snprintf(buf, sizeof(buf), "Day %u", (unsigned)doomo_town.day + 1);
    ui_text(x + 8, by + 18, buf, st->text_dim);
    for (i = 0; i < ow_pause_count(); i++) {
        int bx = x + 72, bw = w - 80;
        const char *label = ow.visit && i == 8 ? "Back to City Map" :
                            ow.visit && i == 4 ? "City Map (Back)" :
                            ow_pause_names[i];
        if (ow_pause_row(i, NULL)) ui_button(bx, y + 8 + i * bh, bw, label, i == ow.pause_sel, style);
        else ui_button_off(bx, y + 8 + i * bh, bw, label, i == ow.pause_sel, style);
    }
    {
        /* C11: what the highlighted row does (or why it is greyed), under the rows */
        const char *help = "";
        int ok = ow_pause_row(ow.pause_sel, &help);
        if (help[0])
            ui_text_wrap(x + 74, y + 10 + ow_pause_count() * bh, w - 82, help, ok ? st->text : st->accent, 1);
    }
    if (!ow.visit && big) {
        int fr = story_friend_count(-1);
        doomo_snprintf(buf, sizeof(buf), fr == 1 ? STR_ICON_HEART "%d friend  " STR_ICON_STAR "%d/%d side quests"
                                                  : STR_ICON_HEART "%d friends  " STR_ICON_STAR "%d/%d side quests",
                       fr, story_side_done_count(), story_side_count());
        ui_text_center(sw / 2, y + h - 11, buf, st->text_dim);
    }
    ui_shade_clip_off();
}
