/* credits.c - SCENE_CREDITS: the parade of all 1000 citizens through the
 * united Hellvile Park (owner: story).
 *
 * The citizens march in pairs along the Parade Road, one Hillvile citizen
 * and one Hellvile citizen side by side (ids n and 500 + n), led by you
 * and your Boreagotchi. The story cast cheers from the roadside, confetti
 * falls, fireworks pop, the names of every pair scroll by in a ticker at
 * the bottom and the team credits fade in and out at the top. Citizens
 * who passed away march too, translucent, in loving memory. Hold A to fast
 * forward, START skips to the end card.
 */
#include "overworld_int.h"
#include "story_ch34.h"   /* S3: the parade's Chapter 3-4 touches (story_sprites.c) */
#if defined(DOOMO_PLATFORM_GBA)
#include "overworld_wave.h"
#endif

#define RANKS DOOMO_LIVE_PER_DISTRICT /* 500 ranks of two (GBA-500: 250 on the GBA)  */
/* the marcher of rank r on side d: id d * 500 + r; (GBA-500) the side's r-th slot, -1 if free */
#if DOOMO_RES_SLOTS
#define CR_ID(d, r) town_slot_id((d) * DOOMO_LIVE_PER_DISTRICT + (r))
#else
#define CR_ID(d, r) ((d) * DOOMO_DISTRICT_SIZE + (r))
#endif
#define RANK_TICKS 11                 /* a new pair every 11 ticks          */
#define MARCH_SPEED 6                 /* world units per tick               */
#define ROAD_Y (47 * DOOMO_CELL_UNITS + 40)
#define START_X (2 * DOOMO_CELL_UNITS)
#define END_X (62 * DOOMO_CELL_UNITS)
#define CR_BB OW_BB_MAX

static uint32_t ct;                   /* parade ticks                      */
static uint32_t draw_t;
static uint8_t ended, end_t, empty_parade;
/* the overworld's billboard array is free while the parade runs */
#define bb ow_bb
#define nbb ow_bb_count
static int16_t ticker_rank, ticker_text_rank;
static char ticker_names[48], ticker_count[12];

typedef struct { const char *head; const char *lines; } CreditCard;
static const CreditCard cards[] = {
    { "BOREagotchi TIME!", "in HELLVILE PARK..." },
    { "A Dippinn Productions game", "Made with love, plush stuffing\nand an alarming amount of vapor" },
    { "Starring", "@P\nand @E the Boreagotchi" },
    { "Mayor Gigglesworth", "Mayor Giggs\nwho laughed at every speech" },
    { "Nana Pudding", "Head Baker, keeper of keys\nand muffins" },
    { "Father Fuzz", "Stuffed with love\nand a little buckwheat" },
    { "Rivet", "Head Welder, runaway imp\nand very good daughter" },
    { "Pip & Mr. Flops", "Bravest kid in HaHaland\n(and their bunny)" },
    { "Mother Nox", "High Priestess of Hellvile\nand potluck legend" },
    { "Vex", "Former vape tycoon\nnow selling plain water" },
    { "Lord Vapula", "Duke of the Ninth Cloud\n(now pocket-sized)" },
    { "Game Design & Story", "The Boreagotchi Team" },
    { "Music & Sound", "30 Hz chiptunes:\ncute, then METAL, then cute" },
    { "Shooter & Welding", "Every gun you could weld\nand a bubble wand" },
    { "Citizens", DOOMO_RES_SLOTS ? "250 from Hillvile\n250 from Hellvile\nall of them marching"     /* GBA-500 */
                                  : "500 from Hillvile\n500 from Hellvile\nall of them marching" },
    { "Real hardware", "Game Boy Advance cartridge\nPlayStation disc" },
    { "Special thanks", "Everyone who ever\ntore down a wall" },
    { "And you", "Thank you for playing!" },
};
#define NCARDS ((int)(sizeof(cards) / sizeof(cards[0])))

static uint32_t total_ticks(void)
{
    return (uint32_t)(RANKS + 2) * RANK_TICKS + (END_X - START_X) / MARCH_SPEED;
}

static void cr_enter(int arg)
{
    (void)arg;
    ct = 0;
    draw_t = 0;
    ended = 0;
    end_t = 0;
    empty_parade = (uint8_t)ch34_empty_parade();
    ticker_rank = ticker_text_rank = -1;
    map_load(MAPID_PARK_UNITED);
    audio_music(empty_parade ? SONG_SAD : SONG_CREDITS);
    bodyspr_still(1);                         /* nobody's look changes while the parade runs */
}

static void cr_leave(void)
{
    bodyspr_still(0);
}

static void finish(void)
{
    if (scene_depth() > 1) scene_pop();
    else scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
}

static void cr_update(void)
{
    int steps = btn_down(BTN_A) ? 6 : 1, i;
    if (ended) {
        end_t++;
        if ((end_t > 30 && (btn_pressed(BTN_A) || btn_pressed(BTN_START))) || end_t > 240) finish();
        return;
    }
    if (btn_pressed(BTN_START)) { ended = 1; audio_music_once(empty_parade ? SONG_SAD : SONG_VICTORY); return; }
    for (i = 0; i < steps; i++) {
        ct++;
        if (!empty_parade && (ct % 300) == 150) audio_sfx(SFX_CONFETTI);
    }
    if (ct >= total_ticks()) { ended = 1; audio_music_once(empty_parade ? SONG_SAD : SONG_VICTORY); }
}

/* World x of rank r's marchers right now (rank -1 is you). */
static int32_t rank_x(int r)
{
    int32_t start = (int32_t)(r + 1) * RANK_TICKS;
    if ((int32_t)ct < start) return -1;
    return START_X + ((int32_t)ct - start) * MARCH_SPEED;
}

static void add(int32_t x, int32_t y, int z, const DoomoImage *img, int flags)
{
    DoomoBillboard *b;
    if (!img || nbb >= CR_BB) return;
    b = &bb[nbb++];
    b->x = INT2FIX(x);
    b->y = INT2FIX(y);
    b->z = INT2FIX(z);
    b->img = img;
    b->scale = 256;
    b->flags = (uint8_t)flags;
    b->light = 1;
}

static int32_t camera_x(void)
{
    int32_t lead = rank_x(-1), cx;
    int32_t hw = plat_screen_w() * 2;
    cx = DOOMO_CLAMP(lead - hw / 2, START_X + hw, 34 * DOOMO_CELL_UNITS);
    return cx;
}

/* S2-7 (docs/GBA.md "Speed wave 2: S2-7"): every marcher shows ONE pose (the side view, frame 0) and marches by
 * its hop. With the four walk frames the ~34 marchers on screen needed ~140 bodies, three times the portrait
 * cache's 48, so the cache re-drew 8-10 bodies a tick (GBA 5-7 fps, PS1 1.5-2 fps, the Dreamcast's texture cache
 * thrashing). One pose each fits the port's body cache. Draw visible first
 * appearances immediately, with the sliced mode reserved for the upcoming
 * rank. A fast-forward or cold cache must not leave empty spaces in the cast. */
#define CR_POSE 0

static void marcher(int id, int32_t x, int32_t y, uint32_t t)
{
    const DoomoResident *r = town_res(id);
    int fl = BB_SHADOW, hop;
    if (!r || r->status == RES_EMPTY) return;
    if (r->status == RES_DEAD || r->status == RES_GHOST || r->status == RES_SOUL_LOST) fl |= BB_TRANSLUCENT;
    hop = (int)((t + (uint32_t)id * 7u) % 16u);
    hop = hop < 8 ? hop : 16 - hop;
    add(x, y, hop, bodyspr_image(id, 2, CR_POSE), fl);
}

/* S2-7: the world x range whose marchers can be on screen. The GBA's overworld is flat, 4 units a pixel, centred on
 * the camera; the PS1's and the Dreamcast's is a 3D view (tan(hfov / 2) = 0.45 at ~1,060-1,080 units from the road:
 * ~485 units either side) whose centre runs up to ~72 units ahead of the camera while it moves. 32 units more each
 * side for half a billboard (8 more on the right: a rank's second marcher walks 8 units behind it). */
static void view_range(int32_t camx, int32_t *x0, int32_t *x1)
{
#if defined(DOOMO_PLATFORM_PS1) || defined(DOOMO_PLATFORM_DC)
    *x0 = camx - 485 - 32;
    *x1 = camx + 72 + 485 + 40;
#else
    *x0 = camx - plat_screen_w() * 2 - 32;
    *x1 = camx + plat_screen_w() * 2 + 40;
#endif
}

static void build(void)
{
    int32_t camx = camera_x(), vx0, vx1;
    int r, first, last, i;
    nbb = 0;
    view_range(camx, &vx0, &vx1);
    bodyspr_lazy(2);                          /* visible bodies must be complete */
    /* you + your pet lead the parade */
    {
        int32_t x = rank_x(-1);
        if (x >= vx0 && x <= vx1 && x <= END_X) {
            marcher(DOOMO_PLAYER_ID, x, ROAD_Y, ct);
            if (pet_exists()) {
                int hop = (int)((ct / 3) & 3) * 2;
                const DoomoImage *pet = sprite_image(SPR_PET, (int)(ct / 6) & 3);
                add(x + 26, ROAD_Y + 10, hop, pet, BB_SHADOW);
                /* --- S3: the pet marches horned (Ep 3.7), haloed if it stayed pacifist --- */
                if (pet && story_flag(SF_PET_HORNS))
                    add(x + 26, ROAD_Y + 9, hop + pet->h - 2, ss_image(SS_IMG_HORNS), 0);
                if (pet && story_flag(SF_PET_HALO))
                    add(x + 26, ROAD_Y + 9, hop + pet->h + 4, ss_image(SS_IMG_HALO), BB_FULLBRIGHT);
                /* --- end S3 --- */
            }
        }
    }
    /* An empty road keeps the player and pet, but has no marchers, cheering
     * cast or ahead-of-view body work. The regular credits are untouched. */
    if (empty_parade) { bodyspr_lazy(0); return; }
    /* only the ranks on screen */
    first = (int)(((int32_t)ct - (vx1 - START_X) / MARCH_SPEED) / RANK_TICKS) - 2;
    last = (int)(((int32_t)ct - (vx0 - START_X) / MARCH_SPEED) / RANK_TICKS) + 1;
    if (first < 0) first = 0;
    if (last >= RANKS) last = RANKS - 1;
    for (r = first; r <= last; r++) {
        int32_t x = rank_x(r);
        if (x < 0 || x > END_X || x < vx0 || x > vx1) continue;
        marcher(CR_ID(0, r), x, ROAD_Y - 14, ct);
        marcher(CR_ID(1, r), x - 8, ROAD_Y + 14, ct);
    }
    /* the cast cheers from the roadside */
    {
        /* --- S3: Wisp, in a body (Ep 4.4); Grumbleguts at the roadside, unless the Feast
         * took him (SF_GRUMBLE_DEAD); Vex holds the jar --- */
        static const int16_t fans[12] = { ID_MAYOR, ID_MOTHER_NOX, ID_NANA, ID_FUZZ, ID_RIVET,
                                          ID_ANVIL, ID_PIP, ID_SOOTKIN, ID_VEX, ID_TALLYWORN,
                                          ID_WISP, ROSTER_ID_GRUMBLEGUTS };
        int nf = story_grumble_dead() ? 11 : 12;
        for (i = 0; i < nf; i++) {
            int32_t x = camx - plat_screen_w() * 2 + 40 + i * (plat_screen_w() * 4 - 80) / (nf - 1);
            int jump = (int)(((ct + (uint32_t)i * 9) / 3) % 12);
            jump = jump < 6 ? jump * 3 : (12 - jump) * 3;
            {
                const DoomoResident *f = town_res(fans[i]);
                if (f && f->status != RES_EMPTY && f->status != RES_DEAD) {
                    add(x, ROAD_Y - 92 - (i & 1) * 20, jump, bodyspr_image(fans[i], 0, 0), BB_SHADOW);
                    if (fans[i] == ID_VEX)
                        add(x + 14, ROAD_Y - 90 - (i & 1) * 20, jump + 8, ss_image(SS_IMG_JAR), 0);
                }
            }
        }
        /* --- end S3 --- */
    }
    /* S2-7: render ahead: the rank that comes on next (the left of the range: marchers walk in from the left; they
     * start at START_X, which is on screen while the camera waits there). Asked only while the job slot is free, so
     * the bodies on screen go first; not drawn. */
    bodyspr_lazy(3);                          /* only offscreen prefetch may defer */
    for (r = DOOMO_MAX(first, 0); r < RANKS && r <= last + 2; r++) {
        int32_t x = rank_x(r);
        if (x >= vx0) continue;                         /* in the range (asked above) or past it */
        {
            const DoomoResident *a = town_res(CR_ID(0, r)), *b = town_res(CR_ID(1, r));
            if (a && a->status != RES_EMPTY && !bodyspr_image(CR_ID(0, r), 2, CR_POSE)) break;
            if (b && b->status != RES_EMPTY && !bodyspr_image(CR_ID(1, r), 2, CR_POSE)) break;
        }
        break;                                          /* one rank ahead */
    }
    bodyspr_lazy(0);
}

static void ticker_body(int sw, int y);

static void draw_ticker(int sw, int sh)
{
    int y = sh - 15, r;
    int32_t mid = camera_x();
    /* the rank closest to the middle of the screen */
    r = (int)(((int32_t)ct - (mid - START_X) / MARCH_SPEED) / RANK_TICKS) - 1;
    if (r >= 0 && r < RANKS) ticker_rank = (int16_t)r;
    if (!empty_parade && ticker_rank >= 0 && ticker_text_rank != ticker_rank) {
        const DoomoResident *a = town_res(CR_ID(0, ticker_rank)), *b = town_res(CR_ID(1, ticker_rank));
        doomo_snprintf(ticker_names, sizeof(ticker_names), "%s " STR_ICON_HEART " %s",
                       (a && a->status != RES_EMPTY) ? a->name : "...",
                       (b && b->status != RES_EMPTY) ? b->name : "...");
        doomo_snprintf(ticker_count, sizeof(ticker_count), "%d/%d", (ticker_rank + 1) * 2, RANKS * 2);
        ticker_text_rank = ticker_rank;
    }
#if UI_PANELS
    /* The bar is still between ranks while the parade marches under it: a
     * retained panel (the overworld HUD's prompt id: that HUD is not up). */
    {
        uint32_t key = ui_key_int(ui_panel_key() ^ 0x5449434Bu, empty_parade ? 2 : ticker_rank < 0 ? 1 : 0);
        if (!empty_parade && ticker_rank >= 0)
            key = ui_key_str(ui_key_str(key, ticker_names), ticker_count);
        if (!plat_panel_begin(PANEL_OW_PROMPT, 4, y - 2, sw - 8, 14, key)) {
            plat_panel_end();
            return;
        }
        ticker_body(sw, y);
        plat_panel_end();
    }
#else
    ticker_body(sw, y);
#endif
}

static void ticker_body(int sw, int y)
{
    int x;
    ui_round_rect(4, y - 2, sw - 8, 14, 4, PAL_RAMP(RAMP_PASTEL_PINK, 1));
    ui_round_rect(5, y - 1, sw - 10, 12, 3, PAL_UI_CREAM);
    if (empty_parade) {
        ui_text_center(sw / 2, y + 1, "The parade road is quiet.", PAL_RAMP(RAMP_PASTEL_PINK, 1));
        return;
    }
    if (ticker_rank < 0) {
        ui_text_center(sw / 2, y + 1, "Here comes the parade!", PAL_RAMP(RAMP_PASTEL_PINK, 1));
        return;
    }
    x = 10;
    plat_text(x, y + 1, STR_ICON_STAR, PAL_UI_GOLD);
    ui_text(x + 10, y + 1, ticker_names, PAL_RAMP(RAMP_PASTEL_PINK, 1));
    ui_text(sw - 10 - ui_text_width(ticker_count), y + 1, ticker_count, PAL_GRAY_D);
}

#if defined(DOOMO_PLATFORM_GBA)
/* The first heading replays hundreds of tiny rectangles. Bake that same
 * raster once into the existing shared image pool, after the world has
 * consumed its borrowed bodies. Only the painted letters are opaque;
 * the parade still moves through every gap around and inside them. */
#if defined(__arm__)
__attribute__((noinline, noclone))
#endif
static int draw_big_title_cached(int x, int y, const char *text)
{
    const char *translated, *p;
    const DoomoImage *img;
    uint32_t key;
    int len = 0, w, h = 20, fresh;
    extern void (*ur_tap)(int, int, int, int, uint8_t);
    if (!text) return 0;
    translated = lang_tr(text);
    if (ur_tap || !translated || !PAL_WHITE || !PAL_UI_PINK_D ||
        !ui_lighter(PAL_WHITE) || !ui_darker(PAL_UI_PINK_D)) return 0;
    for (p = translated; *p; p++) {
        if (*p == '\n' || ++len > 24) return 0;
    }
    if (!len) return 0;
    w = len * FONT_ADVANCE * 2 + 3;
    /* Keep the row raster's normal screen clipping. A clipped or larger
     * localized heading simply takes the existing rectangle path. */
    if (x < 1 || y < 1 || x - 1 + w > plat_screen_w() || y - 1 + h > plat_screen_h() ||
        w * h > PORTRAIT_POOL_BIG_MAX) return 0;
    key = ui_key_str(ui_panel_key() ^ 0x43524249u, translated);
    img = portrait_pool_big(key, w, h, &fresh);
    if (!img) return 0;
    if (fresh) {
        uint8_t *pixels = (uint8_t *)img->pix;
        memset(pixels, 0, (size_t)w * h);
        ui_raster_target(pixels, x - 1, y - 1, w, h);
        ui_text_big(x, y, text, 2, PAL_WHITE, PAL_UI_PINK_D);
        ui_raster_target_off();
    }
    plat_image(x - 1, y - 1, img, 1, 0, 0);
    return 1;
}
#endif

static void draw_card(int sw)
{
    uint32_t per = total_ticks() / NCARDS, k = ct / per, local = ct % per;
    char head[64], lines[160];
    int y = 6, s;
    if (k >= (uint32_t)NCARDS) k = NCARDS - 1;
    if (local > per - 20 || local < 12) return;            /* gaps between cards */
    story_fmt(head, sizeof(head), cards[k].head);
    story_fmt(lines, sizeof(lines), empty_parade && strcmp(cards[k].head, "Citizens") == 0 ?
              "Hillvile and Hellvile\nTheir names still matter." : cards[k].lines);
    s = (k == 0 && ui_text_big_width(head, 2) < sw - 8) ? 2 : 1;
#if defined(DOOMO_PLATFORM_GBA)
    if (s == 2) {
        if (!draw_big_title_cached((sw - ui_text_big_width(head, 2)) / 2, y, head))
            ui_text_big((sw - ui_text_big_width(head, 2)) / 2, y, head, 2, PAL_WHITE, PAL_UI_PINK_D);
    }
#else
    if (s == 2) ui_text_big((sw - ui_text_big_width(head, 2)) / 2, y, head, 2, PAL_WHITE, PAL_UI_PINK_D);
#endif
    else ui_title(sw / 2, y + 2, head, WIN_CUTE);
    {
        const char *p = lines;
        int ly = y + (s == 2 ? 22 : 18);
        char one[48];
        while (*p) {
            int n = 0;
            while (p[n] && p[n] != '\n' && n < 47) { one[n] = p[n]; n++; }
            one[n] = 0;
            ui_text_shadow((sw - ui_text_width(one)) / 2, ly, one, PAL_WHITE, PAL_BLACK);
            ly += FONT_LINE;
            p += n;
            if (*p == '\n') p++;
        }
    }
}

static void cr_draw(void)
{
    DoomoOverworldView v;
    int sw = plat_screen_w(), sh = plat_screen_h(), i;
    draw_t++;
    if (plat_draw_skipped()) return;
    if (ended) {
        int s = sh >= 200 ? 3 : 2;
        ui_backdrop(WIN_CUTE, draw_t);
        plat_checker(sw / 2, 0, sw - sw / 2, sh, PAL_RAMP(RAMP_VAPE, 3));
        ui_text_big((sw - ui_text_big_width("THE END", s)) / 2, sh / 2 - 30, "THE END", s, PAL_WHITE, PAL_UI_PINK_D);
        ui_round_rect(4, sh / 2 - 1, sw - 8, 16, 4, PAL_UI_PINK_D);
        ui_text_center(sw / 2, sh / 2 + 4, empty_parade ?
                       "The road is open. The chairs are empty." :
                       "Everyone is together in Hellvile Park.", PAL_UI_CREAM);
        for (i = 0; i < 8; i++)
            ui_heart(20 + i * (sw - 40) / 7, sh - 30 + ui_wave((int)draw_t + i * 9, 40, 4), 4, PAL_PAINT((i * 5) & 31, 2));
        if (end_t > 30 && ((draw_t / 16) & 1)) ui_text_center(sw / 2, sh - 14, STR_ICON_A " Continue", PAL_WHITE);
        return;
    }
    bodyspr_batch_begin();
    build();
    memset(&v, 0, sizeof(v));
    v.map = &doomo_map;
    v.cx = INT2FIX(camera_x());
    v.cy = INT2FIX(ROAD_Y - 60);
    v.vw = (int16_t)sw;
    v.vh = (int16_t)sh;
    v.sprites = bb;
    v.sprite_count = nbb;
    v.daylight = (uint8_t)(ct < total_ticks() / 2 ? 13 : 9);
    v.time = (uint16_t)draw_t;
    plat_overworld(&v);
    bodyspr_batch_end();
#if defined(DOOMO_PLATFORM_GBA)
    /* Every third piece shares an x velocity and every fourth a y velocity.
     * Advance each sequence by its wrapped spacing inside the frame. */
    if (!empty_parade) {
        int xs[3], ys[4], ix = 0, iy = 0;
        int xstep = 159 % sw, ystep = 116 % sh;
        for (i = 0; i < 3; i++)
            xs[i] = (int)((53u * (uint32_t)i + draw_t * (1u + (uint32_t)i)) % (uint32_t)sw);
        for (i = 0; i < 4; i++)
            ys[i] = (int)((29u * (uint32_t)i + draw_t * (2u + (uint32_t)i)) % (uint32_t)sh);
        for (i = 0; i < 30; i++) {
            int x = xs[ix], y = ys[iy];
            int sway = owfx_wave40_3((int)draw_t + i * 11);
            plat_rect(x + sway, y, (draw_t + (uint32_t)i) & 8 ? 2 : 1, 2, PAL_PAINT((i * 7) & 31, 2));
            xs[ix] = x + xstep;
            ys[iy] = y + ystep;
            if (xs[ix] >= sw) xs[ix] -= sw;
            if (ys[iy] >= sh) ys[iy] -= sh;
            if (++ix == 3) ix = 0;
            iy = (iy + 1) & 3;
        }
    }
#else
    /* confetti */
    for (i = 0; i < (empty_parade ? 0 : 30); i++) {
        int x = (int)(((uint32_t)i * 53u + draw_t * (1u + (uint32_t)i % 3u)) % (uint32_t)sw);
        int y = (int)(((uint32_t)i * 29u + draw_t * (2u + (uint32_t)i % 4u)) % (uint32_t)sh);
        plat_rect(x + ui_wave((int)draw_t + i * 11, 40, 3), y, (draw_t + (uint32_t)i) & 8 ? 2 : 1, 2, PAL_PAINT((i * 7) & 31, 2));
    }
#endif
    /* fireworks */
    for (i = 0; i < (empty_parade ? 0 : 2); i++) {
        uint32_t t2 = (draw_t + (uint32_t)i * 40) % 80, k;
        int fx = (int)((((draw_t + (uint32_t)i * 40) / 80) * 97u + (uint32_t)i * 61u) % (uint32_t)(sw - 40)) + 20;
        int fy = 34 + i * 16;
        if (t2 < 40)
            for (k = 0; k < 12; k++) {
                int a = (int)k * 341;
                plat_rect(fx + FIX2INT(fx_cos(a) * (int)t2), fy + FIX2INT(fx_sin(a) * (int)t2) + (int)t2 / 8, 2, 2,
                          PAL_PAINT((int)(k + (uint32_t)i * 9) & 31, t2 > 28 ? 0 : 2));
            }
    }
    draw_card(sw);
    draw_ticker(sw, sh);
}

const DoomoScene SCENE_CREDITS = {
    "CREDITS", cr_enter, cr_leave, cr_update, cr_draw, 0
};
