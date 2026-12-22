/* One field toy per console (Dec 22): something to play with on the walk
 * that needs that console's own hardware. Included by game.c.
 *
 *   GBA        the pocket loupe: the screen's own scaling hardware zooms
 *              into the live view; five star grains only show through it
 *   PS1        the echo: a call-and-answer game on the four shape buttons,
 *              sung through the sound chip's reverb
 *   PS2        the thumb throw: skipping stones by how hard L1 is squeezed
 *              (the DualShock 2's pressure buttons; see stone_* in game.c)
 *   Dreamcast  the finder: six keepsakes buried in the park, shown only on
 *              the VMU's screen, with the Jump Pack beating as you near one
 *
 * Nothing here is saved, moves the walker or spends anything: finds and
 * bests last until the console is switched off. A console without the
 * needed part (no VMU, a digital pad) keeps the field exactly as it was.
 * Host builds compile all of them and pick one with hoof_toy_kind. */
#include "field_toys.h"
#include "doomo/lcd48.h"
#include "doomo/plat_ext.h"

#if defined(HOOF_HOST_TESTS)            /* `make test`, with any console's button names */
#define TOY_HOST 1
int hoof_toy_kind;
#define TOY_KIND hoof_toy_kind
#elif defined(DOOMO_PLATFORM_GBA)
#define TOY_KIND HOOF_TOY_LOUPE
#elif defined(PSN00BSDK) || defined(DOOMO_PLATFORM_PS1)
#define TOY_KIND HOOF_TOY_ECHO
#elif defined(DOOMO_PLATFORM_PS2)
#define TOY_KIND HOOF_TOY_THUMB
#elif defined(DOOMO_PLATFORM_DC)
#define TOY_KIND HOOF_TOY_FINDER
#else
#define TOY_HOST 1
int hoof_toy_kind;
#define TOY_KIND hoof_toy_kind
#endif

#if defined(TOY_HOST) || defined(DOOMO_PLATFORM_GBA)
#define TOY_HAS_LOUPE 1
#endif
#if defined(TOY_HOST) || defined(PSN00BSDK) || defined(DOOMO_PLATFORM_PS1)
#define TOY_HAS_ECHO 1
#endif
#if defined(TOY_HOST) || defined(DOOMO_PLATFORM_DC)
#define TOY_HAS_FINDER 1
#endif

/* The pressure of L1 (0..255) and whether this pad has shown a graded one
 * (between nothing and full): an emulator's keyboard never does, and then
 * the stones keep their timing bar. The PS2 port sets both every tick. */
int hoof_press_l, hoof_press_graded;

static struct {
    uint8_t open, zoom, near, near_ticks;    /* loupe */
    uint8_t phase, ticks, at, len, answered; /* echo */
    uint8_t reverb;
    uint8_t shown, beat;                     /* finder */
    uint8_t found;                           /* a bit a grain or keepsake */
    int8_t best;
    int16_t px, py;
    uint32_t seed;
    uint8_t phrase[8];
} toy;
#ifndef DOOMO_PLATFORM_PS2          /* (the thumb throw lives with the stones) */
static char toy_text[36];
#endif

#if defined(TOY_HAS_LOUPE) || defined(TOY_HAS_ECHO)
/* "<head><n><tail>" without stdio. */
static const char *toy_count(const char *head, unsigned n, const char *tail)
{
    char *o = toy_text, *end = toy_text + sizeof toy_text - 1;
    while (*head && o < end) *o++ = *head++;
    if (o < end) *o++ = (char)('0' + n % 10u);
    while (*tail && o < end) *o++ = *tail++;
    *o = 0;
    return toy_text;
}
#endif

#if defined(TOY_HAS_LOUPE) || defined(TOY_HAS_FINDER)
static unsigned toy_finds(void)
{
    unsigned n = 0;
    for (unsigned b = toy.found; b; b &= b - 1u) ++n;
    return n;
}
#endif

#ifdef TOY_HAS_LOUPE
/* ---- the pocket loupe (GBA) ---------------------------------------------
 * The walk's picture keeps drawing as always; BG2's scale registers show
 * 1/zoom of it, so looking closer costs no drawing time. */
enum { GRAINS = 5 };
static const uint16_t grains[GRAINS][2] = {
    {352, 780}, {352, 232}, {800, 656}, {1290, 500}, {768, 1040}
};
#ifdef TOY_HOST
__attribute__((weak)) void plat_post_scale(int sx_q8, int sy_q8, int cx, int cy)
{
    (void)sx_q8; (void)sy_q8; (void)cx; (void)cy;
}
#endif

/* The view stays inside the field's rows (15..123), off the HUD bars. */
static void loupe_clamp(void)
{
    int hw = 120 / toy.zoom, hh = 80 / toy.zoom;
    toy.px = (int16_t)DOOMO_CLAMP(toy.px, hw, 240 - hw);
    toy.py = (int16_t)DOOMO_CLAMP(toy.py, 15 + hh, 124 - hh);
}

static void loupe_input(uint32_t pressed, uint32_t held)
{
    if (pressed & (BTN_L | BTN_B)) {
        toy.open = 0;
        plat_tone(0, 0, 0, 0);
        if (toy_finds() == GRAINS) tell("All five star grains, from a pocket!");
        return;
    }
    if (pressed & BTN_R) toy.zoom = (uint8_t)(toy.zoom >= 4 ? 2 : toy.zoom + 1);
    if (held & BTN_LEFT) toy.px -= 2;
    if (held & BTN_RIGHT) toy.px += 2;
    if (held & BTN_UP) toy.py -= 2;
    if (held & BTN_DOWN) toy.py += 2;
    loupe_clamp();
    if (toy.ticks && !--toy.ticks) plat_tone(0, 0, 0, 0);
    /* A grain under the middle of a close view for half a second. */
    int hit = -1;
    for (int i = 0; i < GRAINS; ++i) {
        int sx, sy;
        if ((toy.found >> i) & 1) continue;
        if (!hoof_park_point(grains[i][0], grains[i][1], &sx, &sy)) continue;
        int dx = sx - toy.px, dy = sy - toy.py;
        if (dx >= -8 && dx <= 8 && dy >= -8 && dy <= 8) hit = i;
    }
    toy.near = (uint8_t)(hit + 1);
    if (hit >= 0 && toy.zoom >= 3) {
        if (++toy.near_ticks >= 15) {
            toy.found |= (uint8_t)(1u << hit);
            toy.near = toy.near_ticks = 0;
            toy.at = 60;
            toy.ticks = 10;
            plat_tone(0, 1568, 11, WAVE_TRIANGLE);
            hoof_platform_logf("Hoof: loupe grain=%d found=%u", hit, toy_finds());
        }
    } else toy.near_ticks = 0;
    if (toy.at) --toy.at;
}

static void loupe_draw(void)
{
    int hw = 120 / toy.zoom, hh = 80 / toy.zoom, x = toy.px, y = toy.py;
    unsigned t = hoof_platform_ticks() / 6u;
    for (unsigned i = 0; i < GRAINS; ++i) {
        int sx, sy;
        if ((toy.found >> i) & 1) continue;
        if (!hoof_park_point(grains[i][0], grains[i][1], &sx, &sy)) continue;
        if (sx < 1 || sx > 238 || sy < 16 || sy > 122) continue;
        plat_rect(sx, sy, 1, 1, PAL_RAMP(RAMP_BONE, 7));
        if ((t + i) & 1) {
            plat_rect(sx - 1, sy, 1, 1, GOLD); plat_rect(sx + 1, sy, 1, 1, GOLD);
            plat_rect(sx, sy - 1, 1, 1, GOLD); plat_rect(sx, sy + 1, 1, 1, GOLD);
        }
    }
    for (int s = -1; s <= 1; s += 2) {           /* four ticks round the middle */
        plat_rect(x + s * 6 - (s < 0), y, 2, 1, PAPER);
        plat_rect(x, y + s * 6 - (s < 0), 1, 2, PAPER);
    }
    const char *line = toy.at ? toy_count("Grain ", toy_finds(), "/5") :
        toy.near ? (toy.zoom < 3 ? "A glint! R zoom" : "A glint!") :
        toy.zoom < 3 ? "R zoom  L out" : "L out";
    int w = (int)strlen(line) * 6 + 2;
    plat_rect(x - hw, y + hh - 10, w, 10, INK);
    plat_text(x - hw + 1, y + hh - 9, line, toy.at || toy.near ? GOLD : PAPER);
    /* The pixel (cx, cy) keeps its place when the picture grows round it. */
    int z = toy.zoom - 1;
    plat_post_scale(toy.zoom * 256, toy.zoom * 256,
                    DOOMO_CLAMP((x * toy.zoom - 120) / z, 0, 240),
                    DOOMO_CLAMP((y * toy.zoom - 80) / z, 0, 160));
}
#endif

#ifdef TOY_HAS_ECHO
/* ---- the echo (PS1) -------------------------------------------------------
 * The hill sings a phrase on the pad's four shapes, you sing it back, and
 * each phrase is one note longer. The notes ring in the SPU's hall reverb. */
enum { HILL_LISTEN, HILL_ANSWER, HILL_NEXT, HILL_OVER, HILL_MAX = 8 };
__attribute__((weak)) void plat_reverb(int mode) { (void)mode; }
static const uint32_t hill_button[4] = {BTN_A, BTN_B, BTN_X, BTN_Y};     /* cross circle square triangle */
static const uint16_t hill_hz[4] = {392, 523, 659, 784};
static const uint8_t hill_shape[4][7] = {
    {0x41, 0x22, 0x14, 0x08, 0x14, 0x22, 0x41}, {0x1C, 0x22, 0x41, 0x41, 0x41, 0x22, 0x1C},
    {0x7F, 0x41, 0x41, 0x41, 0x41, 0x41, 0x7F}, {0x08, 0x08, 0x14, 0x14, 0x22, 0x22, 0x7F}
};

static void hill_phrase(void)
{
    /* The phrase keeps its start and grows by a note. */
    while (toy.at < toy.len) {
        toy.seed = toy.seed * 1103515245u + 12345u + hoof_platform_ticks();
        toy.phrase[toy.at++] = (uint8_t)((toy.seed >> 16) & 3u);
    }
    unsigned digits = 0;                  /* 1 cross, 2 circle, 3 square, 4 triangle */
    for (int i = 0; i < toy.len; ++i) digits = digits * 10u + toy.phrase[i] + 1u;
    hoof_platform_logf("Hoof: echo phrase=%u", digits);
    toy.at = 0;
    toy.phase = HILL_LISTEN;
    toy.ticks = 0;
}

static void hill_open(void)
{
    toy.len = 3;
    toy.at = toy.answered = 0;
    toy.reverb = 1;
    plat_reverb(PLAT_REVERB_HALL);
    hill_phrase();
    hoof_platform_log("Hoof: echo opened");
}

static void hill_close(void)
{
    toy.open = 0;
    toy.reverb = 60;                      /* let the last note ring out */
    plat_tone(0, 0, 0, 0);
    int best = toy.answered > toy.best;
    if (best) toy.best = (int8_t)toy.answered;
    if (toy.len > HILL_MAX) tell("Eight notes! The hill has no more.");
    else if (!toy.answered) tell("The echo fades away.");
    else tell(toy_count("Calls answered: ", toy.answered, best ? ". Best yet!" : "."));
    hoof_platform_logf("Hoof: echo answered=%u best=%d", (unsigned)toy.answered, toy.best);
}

/* Half a second that swallows the rest of a mashed answer, so Circle
 * does not open the notebook and Cross does not jump. */
static void hill_miss(void)
{
    toy.phase = HILL_OVER;
    toy.ticks = 0;
    plat_tone(0, 165, 9, WAVE_TRIANGLE);
}

static void hill_input(uint32_t pressed)
{
    if (pressed & BTN_L) { hill_close(); return; }
    ++toy.ticks;
    if (toy.phase == HILL_OVER) {
        if (toy.ticks >= 16) hill_close();
        return;
    }
    if (toy.phase == HILL_LISTEN) {
        unsigned step = (unsigned)toy.ticks - 1u;
        if (step % 16u == 0) plat_tone(0, hill_hz[toy.phrase[step / 16u]], 11, WAVE_TRIANGLE);
        else if (step % 16u == 11u) plat_tone(0, 0, 0, 0);
        toy.at = (uint8_t)(step / 16u + 1u);
        if (toy.ticks >= toy.len * 16u) { toy.phase = HILL_ANSWER; toy.ticks = toy.at = 0; }
    } else if (toy.phase == HILL_ANSWER) {
        if (toy.ticks == 9 && toy.at) plat_tone(0, 0, 0, 0);
        int shape = -1;
        for (int i = 0; i < 4; ++i) if (pressed & hill_button[i]) { shape = i; break; }
        if (shape < 0) {
            if (toy.ticks > 150) hill_miss();
            return;
        }
        if (shape != toy.phrase[toy.at]) {
            hoof_platform_log("Hoof: echo missed");
            hill_miss();
            return;
        }
        plat_tone(0, hill_hz[shape], 12, WAVE_PULSE50);
        toy.ticks = 0;
        if (++toy.at == toy.len) {
            ++toy.answered;
            toy.phase = HILL_NEXT;
            hoof_platform_logf("Hoof: echo call=%u", (unsigned)toy.answered);
        }
    } else {
        if (toy.ticks == 9) plat_tone(0, 0, 0, 0);
        if (toy.ticks >= 30) {
            toy.at = toy.len++;
            if (toy.len > HILL_MAX) hill_close();
            else hill_phrase();
        }
    }
}

static void hill_draw(void)
{
    static const uint8_t color[4] = {PAL_RAMP(RAMP_SKY, 6), PAL_RAMP(RAMP_CANDY, 4),
                                     PAL_RAMP(RAMP_PASTEL_PINK, 5), PAL_RAMP(RAMP_MINT, 6)};
    plat_text(5, 140, toy.phase == HILL_LISTEN ? "Listen" : toy.phase == HILL_ANSWER ? "Answer" :
              toy.phase == HILL_OVER ? "Missed" : "Again!",
              toy.phase == HILL_NEXT ? GOLD : MINT);
    for (int i = 0; i < toy.len; ++i) {
        int x = 52 + i * 13, y = 140;
        if (i >= toy.at) { plat_rect(x + 2, y + 3, 3, 2, TEAL); continue; }
        const uint8_t *rows = hill_shape[toy.phrase[i]];
        for (int r = 0; r < 7; ++r)
            for (int c = 0, end; c < 7; c = end) {
                int on = (rows[r] >> (6 - c)) & 1;
                for (end = c + 1; end < 7 && ((rows[r] >> (6 - end)) & 1) == on; ++end) { }
                if (on) plat_rect(x + c, y + r, end - c, 1, color[toy.phrase[i]]);
            }
    }
    plat_text(186, 140, HOOF_L_KEY " Leave", PAPER);
}
#endif

#ifdef TOY_HAS_FINDER
/* ---- the finder (Dreamcast) ------------------------------------------------
 * The TV never shows where the keepsakes are. The VMU's screen has a needle
 * that turns with the camera and bars that fill as you near one. */
enum { KEEPSAKES = 6, DIG_REACH = 40, FINDER_RANGE = 520 };
static const uint16_t keepsake_at[KEEPSAKES][2] = {
    {160, 440}, {544, 160}, {928, 220}, {1376, 640}, {1152, 1000}, {320, 1000}
};
static const char *const keepsake[KEEPSAKES] = {
    "a tin whistle", "a brass button", "a lost marble", "a cart bell", "a blue bead", "an old ferry token"
};
/* Host tests link no core weak file. The disc's are dc/src/vmulcd.c, rumble.c. */
__attribute__((weak)) int plat_lcd48(const uint8_t *bits) { (void)bits; return 0; }
__attribute__((weak)) void plat_rumble(int strength, int ticks) { (void)strength; (void)ticks; }

/* The nearest keepsake still buried: its index, or -1 when all are found. */
static int finder_target(int *dx, int *dy, int *dist)
{
    int best = -1, reach = 1 << 30;
    for (int i = 0; i < KEEPSAKES; ++i) {
        if ((toy.found >> i) & 1) continue;
        int x = keepsake_at[i][0] - (int)game.x, y = keepsake_at[i][1] - (int)game.y;
        int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y, d = ax > ay ? ax + ay / 2 : ay + ax / 2;
        if (d < reach) { reach = d; best = i; *dx = x; *dy = y; *dist = d; }
    }
    return best;
}

/* Which of eight ways (0 ahead, 2 right, 4 behind) as the camera sees it. */
static int finder_way(int dx, int dy)
{
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, way;
    if (ax * 5 < ay * 2) way = dy < 0 ? 0 : 4;
    else if (ay * 5 < ax * 2) way = dx > 0 ? 2 : 6;
    else way = dy < 0 ? (dx > 0 ? 1 : 7) : (dx > 0 ? 3 : 5);
    return (way - ((hoof_camera.yaw + HOOF_CAM_TURN / 16) & (HOOF_CAM_TURN - 1)) / (HOOF_CAM_TURN / 8)) & 7;
}

static int finder_bars(int dist)
{
    int bars = 8 - dist * 8 / FINDER_RANGE;
    return bars < 0 ? 0 : bars;
}

static void finder_picture(uint8_t *p)
{
    static const int8_t tip[8][2] = {{0,-11},{8,-8},{11,0},{8,8},{0,11},{-8,8},{-11,0},{-8,-8}};
    static const uint8_t star[9] = {0x08, 0x08, 0x1C, 0x7F, 0x3E, 0x1C, 0x3E, 0x36, 0x22};
    int dx = 0, dy = 0, dist = 0, target = finder_target(&dx, &dy, &dist);
    memset(p, 0, LCD48_BYTES);
    if (target < 0) {
        for (int i = 0; i < 5; ++i) lcd48_bits(p, 2 + i * 9, i & 1 ? 4 : 10, star, 9, 7);
        lcd48_digit(p, 18, 24, KEEPSAKES); lcd48_digit(p, 22, 24, 10); lcd48_digit(p, 26, 24, KEEPSAKES);
        return;
    }
    /* A ring with the four corners cut, and the needle inside it. */
    lcd48_line(p, 9, 0, 21, 0); lcd48_line(p, 9, 30, 21, 30);
    lcd48_line(p, 0, 9, 0, 21); lcd48_line(p, 30, 9, 30, 21);
    lcd48_line(p, 1, 8, 8, 1); lcd48_line(p, 22, 1, 29, 8);
    lcd48_line(p, 1, 22, 8, 29); lcd48_line(p, 22, 29, 29, 22);
    if (dist <= DIG_REACH) {
        lcd48_rect(p, 11, 11, 9, 9, 1);       /* here: a solid X marks it */
        lcd48_rect(p, 14, 14, 3, 3, 0);
    } else {
        int w = finder_way(dx, dy), x = 15 + tip[w][0], y = 15 + tip[w][1];
        lcd48_line(p, 15 - tip[w][0] / 2, 15 - tip[w][1] / 2, x, y);
        for (int s = -1; s <= 1; s += 2) {
            const int8_t *b = tip[(w + 4 + s) & 7];
            lcd48_line(p, x, y, x + b[0] / 2, y + b[1] / 2);
        }
    }
    int bars = finder_bars(dist);
    for (int i = 0; i < 8; ++i)
        if (i < bars) lcd48_rect(p, 34, 21 - i * 3, 5 + i, 2, 1);
        else lcd48_dot(p, 34, 22 - i * 3, 1);
    lcd48_digit(p, 34, 26, (int)toy_finds()); lcd48_digit(p, 38, 26, 10); lcd48_digit(p, 42, 26, KEEPSAKES);
}

static void finder_tick(int walking)
{
    static uint8_t shown[LCD48_BYTES];
    uint8_t now[LCD48_BYTES];
    int dx = 0, dy = 0, dist = 0;
    if (toy.ticks && !--toy.ticks) plat_tone(0, 0, 0, 0);
    if (++toy.at & 3u) return;
    finder_picture(now);
    if (!toy.shown || memcmp(now, shown, sizeof now)) {
        int drawn = plat_lcd48(now);
        toy.shown = drawn != 0;
        if (drawn > 0) memcpy(shown, now, sizeof now);     /* < 0: the bus is busy, again next time */
        else shown[0] ^= 0xFFu;
    } else toy.shown = plat_lcd48(NULL) != 0;
    /* The Jump Pack beats faster and harder on the way in. */
    if (toy.beat) { --toy.beat; return; }
    if (walking && toy.shown && finder_target(&dx, &dy, &dist) >= 0 && dist < 240) {
        plat_rumble(220 - dist / 2, 3);
        toy.beat = (uint8_t)(2 + dist / 24);     /* times four ticks */
    }
}

static void finder_dig(void)
{
    int dx = 0, dy = 0, dist = 0, i = finder_target(&dx, &dy, &dist);
    if (i < 0) { tell("Every keepsake is home."); return; }
    if (dist > DIG_REACH) {
        tell(finder_bars(dist) >= 7 ? "Only roots. It's very close." : "Just dirt. Follow the VMU needle.");
        return;
    }
    toy.found |= (uint8_t)(1u << i);
    plat_rumble(255, 8);
    plat_tone(0, 1175, 11, WAVE_TRIANGLE);
    toy.ticks = 8;
    char *o = toy_text, *end = toy_text + sizeof toy_text - 1;
    for (const char *s = "Dug up "; *s; ) *o++ = *s++;
    for (const char *s = keepsake[i]; *s && o < end; ) *o++ = *s++;
    if (o < end) *o++ = '!';
    *o = 0;
    tell(toy_text);
    hoof_platform_logf("Hoof: finder keepsake=%d found=%u", i, toy_finds());
}
#endif

/* ---- what game.c calls ------------------------------------------------------ */
/* L is free here: no station, stage, stop, pond or map. */
static int toy_ready(HoofSlicePlace p)
{
    if (p != HOOF_PLACE_NONE || at_bandstand(p) || overview || field_air ||
        hoof_case_here(&game, hoof_case_step(&game)) || hoof_slice_relief_here(&game)) return 0;
#ifdef TOY_HAS_FINDER
    if (TOY_KIND == HOOF_TOY_FINDER) return toy.shown && hoof_town_district(game.x, game.y) == 0;
#endif
    return TOY_KIND == HOOF_TOY_LOUPE || TOY_KIND == HOOF_TOY_ECHO;
}

/* The toy holds the whole pad (the loupe and the echo). */
static int toy_open(void) { return toy.open; }

static const char *toy_prompt(void)
{
    return TOY_KIND == HOOF_TOY_LOUPE ? HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk  " HOOF_L_KEY " Loupe" :
           TOY_KIND == HOOF_TOY_ECHO ? HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk  " HOOF_L_KEY " Echo" :
                                       HOOF_A_KEY " Jump  " HOOF_R_KEY " Dash  D-pad Walk  " HOOF_L_KEY " Dig";
}

static void toy_begin(void)
{
#ifdef TOY_HAS_LOUPE
    if (TOY_KIND == HOOF_TOY_LOUPE) {
        toy.open = 1;
        toy.zoom = 2;
        toy.px = 120; toy.py = 70;
        toy.near = toy.near_ticks = toy.at = toy.ticks = 0;
        hoof_platform_log("Hoof: loupe opened");
    }
#endif
#ifdef TOY_HAS_ECHO
    if (TOY_KIND == HOOF_TOY_ECHO) { toy.open = 1; hill_open(); }
#endif
#ifdef TOY_HAS_FINDER
    if (TOY_KIND == HOOF_TOY_FINDER) finder_dig();
#endif
}

static void toy_input(uint32_t pressed, uint32_t held)
{
    (void)pressed; (void)held;
#ifdef TOY_HAS_LOUPE
    if (TOY_KIND == HOOF_TOY_LOUPE) loupe_input(pressed, held);
#endif
#ifdef TOY_HAS_ECHO
    if (TOY_KIND == HOOF_TOY_ECHO) hill_input(pressed);
#endif
}

/* Every tick, whatever the page. */
static void toy_tick(int in_field)
{
    (void)in_field;
#ifdef TOY_HOST
    static int kind;
    if (kind != TOY_KIND) { memset(&toy, 0, sizeof toy); kind = TOY_KIND; }
#endif
#ifdef TOY_HAS_ECHO
    if (TOY_KIND == HOOF_TOY_ECHO && !toy.open && toy.reverb && !--toy.reverb) plat_reverb(PLAT_REVERB_OFF);
#endif
#ifdef TOY_HAS_FINDER
    if (TOY_KIND == HOOF_TOY_FINDER && in_field) finder_tick(step_x || step_y);
#endif
}

/* Over the finished field picture. */
static void toy_draw(void)
{
#ifdef TOY_HAS_LOUPE
    if (TOY_KIND == HOOF_TOY_LOUPE) loupe_draw();
#endif
#ifdef TOY_HAS_ECHO
    if (TOY_KIND == HOOF_TOY_ECHO) hill_draw();
#endif
}
