/* Exercise the real GBA panel state machine with two host VRAM pages.
 * Only hardware routing/copy boundaries are replaced. No alternate panel
 * implementation is used. The independent pixel oracle includes odd edges,
 * changing backgrounds, shadows and a dynamic hole between page flips. */
#include "doomo/platform.h"
#include <stdio.h>
#include <string.h>

#define GBA_PLAT_H
#define GBA_CANVAS_INT_H
#define SCREEN_W 240
#define SCREEN_H 160
#define IWRAM_CALL
#define GBA_NODRAW_CANVAS 2
#define GBA_NODRAW_MEASURE 3
#define GBA_NODRAW_FIRST 4
#define GBA_NODRAW_PANEL 5
#define GBA_NODRAW_TRACK 6
#define GBA_NODRAW_CLIP 7
enum { PN_OP_OTHER, PN_OP_RECT, PN_OP_SHADE, PN_OP_TEXT };
static uint16_t pages[2][SCREEN_W * SCREEN_H / 2];
#define VRAM_PAGE0 pages[0]
#define VRAM_PAGE1 pages[1]
static uint16_t *gba_back;
static uint8_t gba_nodraw;
uint8_t gba_text_armed;
static unsigned notes, tracks;
static int vid_route(int x0, int y0, int x1, int y1);
static void cv_note(int x0, int y0, int x1, int y1);
static void stage_note(int x0, int y0, int x1, int y1);

#include "../src/panel.c"

static unsigned checks, failures, masks;
static unsigned long pixels, copied;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    if (failures <= 16) fprintf(stderr, "line %d: %s\n", __LINE__, #x); } } while (0)

/* the two corners of the fight display (ui_raster.c rg_len, rg_in) */
int ui_corner_bands(int r, const uint8_t **len, const uint8_t **in)
{
    static const uint8_t len4[] = { 1, 1, 2 }, in4[] = { 4, 2, 1 };
    static const uint8_t len8[] = { 1, 1, 2, 3, 1 }, in8[] = { 5, 3, 2, 1, 0 };
    if (r != 4 && r != 8) return -1;
    *len = r == 4 ? len4 : len8;
    *in = r == 4 ? in4 : in8;
    return r == 4 ? 3 : 5;
}
static void cv_note(int x0, int y0, int x1, int y1)
{ (void)x0; (void)y0; (void)x1; (void)y1; ++notes; }
static void stage_note(int x0, int y0, int x1, int y1)
{ (void)x0; (void)y0; (void)x1; (void)y1; ++tracks; }
static int vid_route(int x0, int y0, int x1, int y1)
{
    /* Same dispatch as canvas.c; ordinary/first draws must not conceal a
     * panel registration bug by routing merely because pn_active() is true. */
    switch (gba_nodraw) {
    case 0: case GBA_NODRAW_CLIP: return 1;
    case GBA_NODRAW_FIRST: gba_nodraw = 0; return 1;
    case GBA_NODRAW_PANEL: pn_route(x0, y0, x1, y1); return 1;
    case GBA_NODRAW_MEASURE: cv_note(x0, y0, x1, y1); break;
    case GBA_NODRAW_TRACK: stage_note(x0, y0, x1, y1); break;
    default: return 0; /* Skipped/tile draws do not touch these host pages. */
    }
    if (pn_active()) pn_route(x0, y0, x1, y1);
    return 1;
}
void pn_rows(volatile uint16_t *d, const volatile uint16_t *s, int x0, int x1, int rows)
{
    int row, x;
    for (row = 0; row < rows; ++row, d += SCREEN_W / 2, s += SCREEN_W / 2) {
        for (x = x0; x < x1; ++x) {
            unsigned shift = (unsigned)(x & 1) * 8u, mask = 255u << shift;
            d[x / 2] = (uint16_t)((d[x / 2] & ~mask) | (s[x / 2] & mask));
            ++copied;
        }
    }
}

static void reset(void)
{
    memset(pn, 0, sizeof pn); memset(pool, 0, sizeof pool);
    memset(pages, 0, sizeof pages); memset(pn_box, 0, sizeof pn_box);
    pool_n = 0; cap = put = shown_page = -1; nest = suspended = 0;
    shown = flips = stays = 0; pn_op = PN_OP_OTHER; pn_around = NULL;
    gba_back = pages[0]; gba_nodraw = gba_text_armed = 0; notes = tracks = 0;
}
static void begin_frame(unsigned page, uint8_t background)
{
    gba_back = pages[page]; memset(gba_back, background, sizeof pages[page]);
    gba_nodraw = 0; pn_frame_begin();
}
static void paint(unsigned kind, int x, int y, int w, int h, uint8_t value)
{
    int x0 = clipx(x), y0 = clipy(y), x1 = clipx(x + w), y1 = clipy(y + h), row;
    uint8_t *back = (uint8_t *)gba_back;
    if (x0 >= x1 || y0 >= y1) return;
    pn_op = (uint8_t)kind;
    if (vid_route(x0, y0, x1, y1))
        for (row = y0; row < y1; ++row) memset(back + row * SCREEN_W + x0, value, (size_t)(x1 - x0));
    pn_op = PN_OP_OTHER;
}
static int inside(int x, int y, int x0, int y0, int x1, int y1)
{ return x >= x0 && x < x1 && y >= y0 && y < y1; }
static void scene_pixels(uint8_t background, uint8_t hole)
{
    const uint8_t *back = (const uint8_t *)gba_back;
    int x, y; unsigned mismatches = 0;
    for (y = 0; y < SCREEN_H; ++y) for (x = 0; x < SCREEN_W; ++x) {
        uint8_t want = background;
        if (inside(x, y, 4, 4, 22, 10)) want = (uint8_t)(background + 1);
        if (inside(x, y, 3, 3, 21, 9)) want = 40;
        if (inside(x, y, 31, 17, 62, 36)) want = 60;
        if (inside(x, y, 38, 23, 45, 30)) want = hole;
        ++pixels;
        if (back[y * SCREEN_W + x] != want) ++mismatches;
    }
    CHECK(mismatches == 0);
}
static void scene(unsigned page, uint8_t background, uint8_t hole, int capture)
{
    int drawn;
    begin_frame(page, background);
    drawn = plat_panel_begin(PANEL_TALK_PEOPLE, 3, 3, 18, 6, 100);
    CHECK(drawn == capture);
    paint(PN_OP_SHADE, 4, 4, 18, 6, (uint8_t)(background + 1));
    if (drawn) { paint(PN_OP_RECT, 3, 3, 18, 6, 40); plat_panel_solid(); }
    plat_panel_end();
    drawn = plat_panel_begin(PANEL_DIALOG, 31, 17, 31, 19, 200);
    CHECK(drawn == capture);
    if (drawn) {
        plat_panel_hole(38, 23, 7, 7);
        paint(PN_OP_RECT, 31, 17, 31, 19, 60);
        plat_panel_solid();
    }
    plat_panel_end();
    if (!drawn) CHECK(((uint8_t *)gba_back)[23 * SCREEN_W + 38] == background);
    paint(PN_OP_TEXT, 38, 23, 7, 7, hole);
    CHECK(!(pn[PANEL_DIALOG].flags & PN_SPOILED));
    scene_pixels(background, hole);
}

static void bit_order(void)
{
    unsigned mask;
    /* Independent linear oracle includes every possible 16-bit mask, even
     * the two currently unused bits. Those bits never index the real table. */
    for (mask = 1; mask <= 65535u; ++mask) {
        unsigned remaining = mask, id;
        for (id = 0; id < 16; ++id) if (mask & (1u << id)) {
            CHECK(first_shown(remaining) == id);
            remaining &= ~(1u << id);
        }
        ++masks;
    }
}
static void frame_lifecycle(void)
{
    unsigned i;
    reset();
    for (i = 0; i < 4; ++i) {
        scene(i & 1u, (uint8_t)(10 + i), (uint8_t)(80 + i), i == 0);
        CHECK(pn_box[0] == 3 && pn_box[1] == 3 && pn_box[2] == 62 && pn_box[3] == 36);
        pn_flipped((int)(i & 1u));
    }
    /* Serial rollover still refers to the immediately preceding front page. */
    reset(); flips = 65535u;
    scene(0, 10, 80, 1); pn_flipped(0);
    scene(1, 11, 81, 0);
}
static void overlaps(void)
{
    unsigned kind;
    reset(); scene(0, 10, 80, 1);
    paint(PN_OP_RECT, 21, 3, 1, 1, 9); /* Exclusive edge, outside people. */
    CHECK(!(pn[PANEL_TALK_PEOPLE].flags & PN_SPOILED));
    paint(PN_OP_RECT, 38, 23, 7, 7, 9); /* Exactly the hole. */
    CHECK(!(pn[PANEL_DIALOG].flags & PN_SPOILED));
    paint(PN_OP_RECT, 37, 23, 8, 7, 9); /* One pixel outside the hole. */
    CHECK(pn[PANEL_DIALOG].flags & PN_SPOILED);
    CHECK(pn_box[0] == 3 && pn_box[1] == 3 && pn_box[2] == 21 && pn_box[3] == 9);
    paint(PN_OP_RECT, 0, 0, SCREEN_W, SCREEN_H, 9);
    CHECK(pn[PANEL_TALK_PEOPLE].flags & PN_SPOILED);
    CHECK(gba_nodraw == 0 && pn_box[0] == 0 && pn_box[2] == 0);
    for (kind = PN_OP_SHADE; kind <= PN_OP_TEXT; ++kind) {
        reset(); scene(0, 10, 80, 1);
        CHECK(plat_panel_begin(PANEL_TOAST, 100, 50, 12, 12, 300));
        paint(kind, 20, 3, 1, 1, 9);
        CHECK(pn[PANEL_TALK_PEOPLE].flags & PN_SPOILED);
        CHECK(pn[PANEL_TOAST].flags & PN_KEEP); /* Exempt for capture, not earlier panels. */
        plat_panel_end(); pn_flipped(0); begin_frame(1, 11);
        CHECK(plat_panel_begin(PANEL_TALK_PEOPLE, 3, 3, 18, 6, 100));
        paint(PN_OP_RECT, 3, 3, 18, 6, 40); plat_panel_end();
    }
}
static void covered_bands(void)
{
    Pn *p = &pn[PANEL_COMBAT_AMMO];
    reset();
    CHECK(plat_panel_begin(PANEL_COMBAT_AMMO, 0, 0, 20, 15, 42));
    paint(PN_OP_RECT, 3, 2, 14, 3, 30);
    paint(PN_OP_RECT, 1, 5, 18, 4, 31);
    paint(PN_OP_RECT, 4, 4, 11, 3, 32);  /* both bands already cover it */
    CHECK(p->nr == 2);
    paint(PN_OP_RECT, 2, 4, 13, 3, 33);  /* one pixel outside the top band */
    CHECK(p->nr == 3);
    paint(PN_OP_RECT, 3, 10, 14, 2, 34);
    paint(PN_OP_RECT, 4, 8, 11, 3, 35);  /* one row between the bands */
    CHECK(p->nr == 5);
    plat_panel_end(); pn_flipped(0); begin_frame(1, 7);
    CHECK(!plat_panel_begin(PANEL_COMBAT_AMMO, 0, 0, 20, 15, 42));
    plat_panel_end();
    CHECK(((uint8_t *)gba_back)[4 * SCREEN_W + 1] == 7);
    CHECK(((uint8_t *)gba_back)[4 * SCREEN_W + 2] == 33);
    CHECK(((uint8_t *)gba_back)[9 * SCREEN_W + 4] == 35);
}
static void every_panel(void)
{
    unsigned id;
    reset();
    for (id = 0; id < PANEL_COUNT; ++id) {
        int x = 3 + (int)id * 12;
        CHECK(plat_panel_begin((int)id, x, 40, 9, 5, id + 1));
        paint(PN_OP_RECT, x, 40, 9, 5, (uint8_t)(id + 1));
        plat_panel_end();
    }
    CHECK(shown == (1u << PANEL_COUNT) - 1u);
    /* Only the highest panel is overwritten. Other real IDs still keep. */
    paint(PN_OP_RECT, 3 + (PANEL_COUNT - 1) * 12, 40, 9, 5, 99);
    CHECK(pn[PANEL_COUNT - 1].flags & PN_SPOILED);
    CHECK(pn_box[2] == 3 + (PANEL_COUNT - 2) * 12 + 9);
    pn_flipped(0); begin_frame(1, 7);
    for (id = 0; id < PANEL_COUNT; ++id) {
        int x = 3 + (int)id * 12;
        int drawn = plat_panel_begin((int)id, x, 40, 9, 5, id + 1);
        CHECK(drawn == (id == PANEL_COUNT - 1));
        if (drawn) paint(PN_OP_RECT, x, 40, 9, 5, (uint8_t)(id + 1));
        plat_panel_end();
        CHECK(((uint8_t *)gba_back)[40 * SCREEN_W + x] == id + 1);
    }
}
static void clipping_and_modes(void)
{
    unsigned frame, mode;
    reset();
    for (frame = 0; frame < 2; ++frame) {
        int drawn, x, y; unsigned mismatches = 0;
        begin_frame(frame, (uint8_t)(7 + frame));
        drawn = plat_panel_begin(PANEL_TALK_MENU, -3, -2, 10, 7, 400);
        CHECK(drawn == (frame == 0));
        if (drawn) { paint(PN_OP_RECT, -3, -2, 10, 7, 41); plat_panel_solid(); }
        plat_panel_end();
        CHECK(pn_box[0] == 0 && pn_box[1] == 0 && pn_box[2] == 7 && pn_box[3] == 5);
        for (y = 0; y < SCREEN_H; ++y) for (x = 0; x < SCREEN_W; ++x) {
            uint8_t want = inside(x, y, 0, 0, 7, 5) ? 41 : (uint8_t)(7 + frame);
            if (((uint8_t *)gba_back)[y * SCREEN_W + x] != want) ++mismatches;
            ++pixels;
        }
        CHECK(!mismatches); pn_flipped((int)frame);
    }
    for (mode = GBA_NODRAW_MEASURE; mode <= GBA_NODRAW_TRACK; ++mode) {
        reset(); gba_nodraw = (uint8_t)mode;
        CHECK(plat_panel_begin(PANEL_TALK_PEOPLE, 5, 5, 10, 10, 1));
        paint(PN_OP_RECT, 5, 5, 10, 10, 3); plat_panel_end(); pn_flipped(0);
        begin_frame(1, 7); gba_nodraw = (uint8_t)mode;
        CHECK(!plat_panel_begin(PANEL_TALK_PEOPLE, 5, 5, 10, 10, 1));
        plat_panel_end();
        CHECK(((uint8_t *)gba_back)[5 * SCREEN_W + 5] == 3);
        if (mode == GBA_NODRAW_MEASURE) CHECK(notes >= 2);
        if (mode == GBA_NODRAW_TRACK) CHECK(tracks >= 2);
    }
    reset(); gba_nodraw = GBA_NODRAW_CANVAS;
    CHECK(plat_panel_begin(PANEL_TALK_MENU, 0, 0, 10, 10, 1));
    plat_panel_end(); CHECK(!pn_active());
    reset(); gba_nodraw = 1;
    CHECK(!plat_panel_begin(PANEL_TALK_MENU, 0, 0, 10, 10, 1));
    plat_panel_end(); CHECK(!pn_active());
    reset(); pn_suspend(1);
    CHECK(plat_panel_begin(PANEL_TALK_MENU, 0, 0, 10, 10, 1));
    plat_panel_end(); pn_suspend(0); CHECK(!pn_active());
    reset();
    CHECK(plat_panel_begin(PANEL_TALK_PEOPLE, 0, 0, 20, 20, 1));
    CHECK(plat_panel_begin(PANEL_DIALOG, 2, 2, 10, 10, 2));
    paint(PN_OP_RECT, 2, 2, 10, 10, 4); plat_panel_end();
    CHECK(cap == PANEL_TALK_PEOPLE && nest == 0); plat_panel_end();
    CHECK(shown == (1u << PANEL_TALK_PEOPLE));
}

/* ---- plat_panel_body and the panels that stay in their page ----------------------------------------------------- */
static uint8_t cover[SCREEN_W / 4][2];
/* the columns a corner of radius r takes from row i of a panel h high */
static int corner(int r, int h, int i)
{
    const uint8_t *len, *in;
    int k, n = ui_corner_bands(r, &len, &in), row = i < h - 1 - i ? i : h - 1 - i;
    for (k = 0; k < n; row -= len[k++]) if (row < len[k]) return in[k];
    return 0;
}
static void rounded(int x, int y, int w, int h, int r, uint8_t c)
{
    int i;
    for (i = 0; i < h; ++i) paint(PN_OP_RECT, x + corner(r, h, i), y + i, w - 2 * corner(r, h, i), 1, c);
}
static int in_rounded(int px, int py, int x, int y, int w, int h, int r)
{
    int in;
    if (!inside(px, py, x, y, x + w, y + h)) return 0;
    in = corner(r, h, py - y);
    return px >= x + in && px < x + w - in;
}
static void named_bodies(void)
{
    Pn *p = &pn[PANEL_COMBAT_HEALTH];
    int x, y, frame; unsigned bad = 0;
    reset();
    for (frame = 0; frame < 2; ++frame) {
        begin_frame((unsigned)frame, (uint8_t)(10 + frame));
        CHECK(plat_panel_begin(PANEL_COMBAT_HEALTH, 40, 50, 30, 20, 7) == !frame);
        if (!frame) {
            CHECK(gba_nodraw == GBA_NODRAW_PANEL);
            plat_panel_body(40, 50, 30, 20, 4);
            CHECK(p->nr == 7 && gba_nodraw == 0);       /* nothing else is up: what follows goes straight to the page */
            rounded(40, 50, 30, 20, 4, 60);
            CHECK(p->nr == 7);
            plat_panel_body(0, 0, 0, 0, 0);             /* the promise taken back: watched again */
            CHECK(gba_nodraw == GBA_NODRAW_PANEL);
            paint(PN_OP_RECT, 40, 50, 2, 1, 61);        /* in the corner, on no band yet */
            CHECK(p->nr == 8);
            plat_panel_body(69, 50, 1, 1, 0);           /* one pixel of the other corner, by name */
            CHECK(p->nr == 9 && gba_nodraw == 0);
            paint(PN_OP_RECT, 69, 50, 1, 1, 62);
        }
        plat_panel_end();
        CHECK(gba_nodraw == GBA_NODRAW_PANEL && pn_box[0] == 40 && pn_box[2] == 70);
        if (!frame) pn_flipped(0);
    }
    for (y = 0; y < SCREEN_H; ++y) for (x = 0; x < SCREEN_W; ++x) {
        uint8_t want = in_rounded(x, y, 40, 50, 30, 20, 4) ? 60 : 11;
        if (inside(x, y, 40, 50, 42, 51)) want = 61;
        if (x == 69 && y == 50) want = 62;
        ++pixels;
        if (((uint8_t *)gba_back)[y * SCREEN_W + x] != want) ++bad;
    }
    CHECK(!bad);
    /* a panel already up is still looked after, but only if the new one reaches it */
    reset();
    CHECK(plat_panel_begin(PANEL_COMBAT_FACE, 0, 100, 40, 40, 1));
    plat_panel_body(0, 100, 40, 40, 8);
    CHECK(pn[PANEL_COMBAT_FACE].nr == 9);
    plat_panel_end();
    CHECK(plat_panel_begin(PANEL_COMBAT_HEALTH, 40, 110, 30, 30, 1));
    plat_panel_body(40, 110, 30, 30, 4);
    CHECK(gba_nodraw == 0);                             /* side by side */
    plat_panel_end();
    CHECK(plat_panel_begin(PANEL_COMBAT_AMMO, 38, 100, 30, 8, 1));
    plat_panel_body(38, 100, 30, 8, 0);
    CHECK(gba_nodraw == GBA_NODRAW_PANEL && pn_box[0] == 0 && pn_box[2] == 40);
    paint(PN_OP_RECT, 38, 100, 30, 8, 9);
    CHECK(pn[PANEL_COMBAT_FACE].flags & PN_SPOILED);
    CHECK(!(pn[PANEL_COMBAT_HEALTH].flags & PN_SPOILED));
    plat_panel_end();
    /* the square corners of a panel on the screen's edge lie below the screen */
    reset();
    CHECK(plat_panel_begin(PANEL_COMBAT_FACE, 4, 120, 52, 40, 1));
    plat_panel_body(4, 120, 52, 48, 8);
    CHECK(p->nr == 0 && pn[PANEL_COMBAT_FACE].nr == 5 && pool[4].y1 == SCREEN_H && pool[4].x0 == 4 && pool[4].x1 == 56);
    plat_panel_end();
    /* a corner out of the tables, a shape out of the screen: no promise, all is watched as before */
    reset();
    CHECK(plat_panel_begin(PANEL_COMBAT_FACE, 0, 0, 40, 40, 1));
    plat_panel_body(0, 0, 40, 40, 5);
    plat_panel_body(-4, 0, 40, 40, 4);
    CHECK(gba_nodraw == GBA_NODRAW_PANEL && pn[PANEL_COMBAT_FACE].nr == 0);
    plat_panel_end();
}

/* One picture of a fight: the view goes round the face and the ammo panel (r3d.c), something may be drawn between
 * (over: at column x), then the panels. Everything on the page is compared with an independent picture. */
enum { FACE_X = 4, FACE_Y = 120, AMMO_X = 140, AMMO_Y = 130 };
static void cover_rows(void)
{
    int c;
    memset(cover, 255, sizeof cover);
    for (c = 0; c < SCREEN_W / 4; ++c) {
        int x = c * 4;
        if (x >= FACE_X && x + 4 <= FACE_X + 52) { cover[c][0] = FACE_Y + 7; cover[c][1] = SCREEN_H; }
        if (x >= AMMO_X && x + 4 <= AMMO_X + 96) { cover[c][0] = AMMO_Y + 4; cover[c][1] = SCREEN_H; }
    }
}
static unsigned long fight(int page, uint8_t bg, uint8_t spark, uint32_t key, int around, int keep, int over)
{
    int x, y, drawn; unsigned bad = 0;
    unsigned long before = copied;
    uint8_t *back = (uint8_t *)(gba_back = pages[page]);
    gba_nodraw = 0; pn_frame_begin();
    for (y = 0; y < SCREEN_H; ++y) for (x = 0; x < SCREEN_W; ++x)
        if (!around || y < cover[x / 4][0] || y >= cover[x / 4][1]) back[y * SCREEN_W + x] = bg;
    if (around) pn_view_around((const uint8_t (*)[2])cover, keep);
    if (over >= 0) paint(PN_OP_RECT, over, 125, 9, 20, 5);
    drawn = plat_panel_begin(PANEL_COMBAT_FACE, FACE_X, FACE_Y, 52, 40, key);
    if (drawn) {
        plat_panel_body(FACE_X, FACE_Y, 52, 48, 8);
        rounded(FACE_X, FACE_Y, 52, 48, 8, (uint8_t)(40 + key));
        plat_panel_hole(44, 124, 7, 7);
    }
    plat_panel_end();
    paint(PN_OP_RECT, 44, 124, 7, 7, spark);
    if (plat_panel_begin(PANEL_COMBAT_AMMO, AMMO_X, AMMO_Y, 96, 30, 3)) {
        plat_panel_body(AMMO_X, AMMO_Y, 96, 34, 4);
        rounded(AMMO_X, AMMO_Y, 96, 34, 4, 70);
    }
    plat_panel_end();
    for (y = 0; y < SCREEN_H; ++y) for (x = 0; x < SCREEN_W; ++x) {
        uint8_t want = over >= 0 && inside(x, y, over, 125, over + 9, 145) ? 5 : bg;
        if (in_rounded(x, y, FACE_X, FACE_Y, 52, 48, 8)) want = (uint8_t)(40 + key);
        if (inside(x, y, 44, 124, 51, 131)) want = spark;
        if (in_rounded(x, y, AMMO_X, AMMO_Y, 96, 34, 4)) want = 70;
        ++pixels;
        if (back[y * SCREEN_W + x] != want) ++bad;
    }
    CHECK(!bad);
    pn_flipped(page);
    return copied - before;
}
static void staying(void)
{
    /* the rounded rows of both: 7 rows of the face less the hole's, 4 of the ammo panel */
    enum { WHOLE = 4000, CORNERS = 800 };
    int i;
    reset(); cover_rows();
    CHECK(fight(0, 1, 90, 0, 1, 1, -1) == 0);                    /* drawn */
    CHECK(fight(1, 2, 91, 0, 1, 1, -1) > WHOLE);                 /* the other page: copied whole */
    for (i = 0; i < 6; ++i) {
        unsigned long n = fight(i & 1, (uint8_t)(3 + i), (uint8_t)(92 + i), 0, 1, 1, -1);
        CHECK(n > 0 && n < CORNERS);                             /* from now on only the corners' rows */
    }
    /* something drawn over a panel that stays: whole again, once in that page */
    CHECK(fight(0, 20, 90, 0, 1, 1, 100) < CORNERS);             /* (between the two: over none) */
    CHECK(fight(1, 21, 90, 0, 1, 1, 50) > 1500);
    CHECK(fight(0, 22, 90, 0, 1, 1, -1) < CORNERS);
    CHECK(fight(1, 23, 90, 0, 1, 1, 136) > 2500);
    CHECK(fight(0, 24, 90, 0, 1, 1, -1) < CORNERS);
    /* the face changes: drawn, copied to the other page, then it stays again */
    fight(1, 25, 90, 1, 1, 1, -1);
    CHECK(fight(0, 26, 90, 1, 1, 1, -1) > 1500);
    CHECK(fight(1, 27, 90, 1, 1, 1, -1) < CORNERS);
    /* a view over the whole screen, and one into a page nobody vouches for */
    CHECK(fight(0, 28, 90, 1, 0, 1, -1) > WHOLE);
    CHECK(fight(1, 29, 90, 1, 1, 1, -1) < CORNERS);
    CHECK(fight(0, 30, 90, 1, 1, 0, -1) > WHOLE);
    CHECK(fight(1, 31, 90, 1, 1, 1, -1) < CORNERS);
    /* a tile frame between: neither page is known, all is drawn again */
    pn_flipped(-1);
    CHECK(fight(0, 32, 90, 1, 1, 1, -1) == 0);
    CHECK(fight(1, 33, 90, 1, 1, 1, -1) > WHOLE);
    CHECK(fight(0, 34, 90, 1, 1, 1, -1) < CORNERS);
    /* pn_under: the gun may be cut at the cover only before the first panel is up */
    pn_frame_begin(); CHECK(!pn_under());
    pn_view_around((const uint8_t (*)[2])cover, 1); CHECK(pn_under());
    plat_panel_begin(PANEL_COMBAT_FACE, FACE_X, FACE_Y, 52, 40, 1); CHECK(!pn_under());
    plat_panel_end(); CHECK(!pn_under());
}
int main(void)
{
    bit_order(); frame_lifecycle(); overlaps(); covered_bands(); every_panel(); clipping_and_modes();
    named_bodies(); staying();
    printf("GBA panels: %u checks, %u masks, %lu pixel comparisons, %u failures\n",
           checks, masks, pixels, failures);
    return failures != 0;
}
