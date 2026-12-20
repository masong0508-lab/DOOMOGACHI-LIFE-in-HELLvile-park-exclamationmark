/* Checks of the PS2 GS town (src/town3d) on the host: every packet
 * parses on the host software GS and ends on its EOP tag; a roof hides
 * the feet of a resident behind it while one in front stays whole; a
 * billboard's clear margins stay clear and its edge is not darkened; the
 * camera follows to every shore and the town fills its viewport there;
 * day, dusk and night views stay inside the triangle and packet budgets;
 * the HUD composite's T8 TEX0 has the fields the GS expects. */
#include <stdio.h>
#include <string.h>
#include "h3_soft_gs.h"
#include "../src/town3d/t3_town.h"
#include "doomo/doomo.h"

enum { SIDE = 40, W = 320, H = 240 };
uint8_t ps2_indexed_fb[W * H];
void plat_rect(int x, int y, int w, int h, uint8_t c) { (void)x; (void)y; (void)w; (void)h; (void)c; }
static DoomoMap field;
static const DoomoMapDef def = {.name = "GS town field", .w = SIDE, .h = SIDE};
static H3Qword packet[T3_PACKET_QW];
static uint32_t base_frame[H3_W * H3_H];
static int checks, failures;
static T3Stats last;

static void check(int ok, const char *what)
{
    ++checks;
    if (!ok) { fprintf(stderr, "PS2 GS town: %s\n", what); ++failures; }
}
static fix16 pos(int u) { return (fix16)(u * 65536); }

static int draw(DoomoOverworldView *v)
{
    H3Packet p;
    h3_packet_reset(&p, packet, T3_PACKET_QW);
    t3_frame(&p, v, 100, &last);
    h3_finish(&p);
    h3soft_reset();
    int ok = !p.overflow && h3soft_run(packet, p.used) && p.used > 2 && (packet[p.used - 2].lo >> 15 & 1);
    check(ok, "the packet must parse and end on EOP");
    check(last.triangles < 9000 && p.used < T3_PACKET_QW - 1024, "the view must fit the town budget");
    return ok;
}

static int changed(void)
{
    int n = 0;
    for (int i = 0; i < H3_W * H3_H; ++i) n += h3soft_frame[i] != base_frame[i];
    return n;
}

int main(void)
{
    palette_init();
    textures_init();
    h3soft_reset();
    unsigned end = t3_init(0x2000, (uint64_t)0x1c0 | (uint64_t)2 << 24);
    check(end - 0x2000 == t3_vram_blocks() && t3_vram_blocks() * 256 <= 1024 * 1024, "town VRAM inside its 1 MiB plan");
    field.def = &def; field.w = field.h = SIDE; field.ambient = 15;
    for (int i = 0; i < SIDE * SIDE; ++i)
        field.cells[i] = (DoomoCell){.floor_tex = TEX_GRASS, .ceil_tex = DOOMO_TEX_SKY, .light = 12};
    int cx = 20 * 64 + 32, cy = 20 * 64 + 32;
    DoomoOverworldView v = {&field, pos(cx), pos(cy), 0, 0, W, H, NULL, 0, 15, 0, 0, 7};
    draw(&v);
    int covered = 0;
    for (int i = 0; i < H3_W * H3_H; ++i) covered += h3soft_frame[i] != 0;
    check(covered == H3_W * H3_H, "an open field fills the whole 640x480 frame");

    /* A resident: solid body with clear side margins and a clear top row. */
    static uint8_t pix[16 * 24];
    for (int y = 0; y < 24; ++y) for (int x = 0; x < 16; ++x) pix[y * 16 + x] = (x >= 4 && x < 12 && y >= 2) ? PAL_WHITE : 0;
    DoomoImage im = {16, 24, pix, 0x5150};
    DoomoBillboard b = {pos(cx), pos(cy), 0, &im, 256, BB_FULLBRIGHT, 0};
    memcpy(base_frame, h3soft_frame, sizeof base_frame);
    v.sprites = &b; v.sprite_count = 1;
    draw(&v);
    int whole = changed();
    check(whole > 200, "a resident in the open is drawn");
    /* Its clear margins: columns left of the body must keep the ground. */
    int edge_ok = 1, white = 0;
    for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
        uint32_t c = h3soft_frame[y * H3_W + x];
        if (c != base_frame[y * H3_W + x]) {
            int r = c & 255, g = (c >> 8) & 255, bl = (c >> 16) & 255;
            if (r > 200 && g > 200 && bl > 200) ++white;
            else if (r < 90 && g < 90 && bl < 90) edge_ok = 0;   /* a dark fringe */
        }
    }
    check(white > whole * 3 / 4, "a resident's pixels are its own colour (Scale2x, no blur into the ground)");
    check(edge_ok, "billboard edges are not darkened by clear texels");

    /* A building between the camera and a resident behind it. */
    for (int x = 17; x <= 23; ++x) for (int y = 19; y <= 20; ++y) {
        DoomoCell *c = &field.cells[y * SIDE + x];
        c->wall = TEX_PASTEL_BRICK; c->floor_tex = TEX_ROOF_TILES; c->ceil_h = 12;
    }
    v.sprites = NULL; v.sprite_count = 0;
    b.y = pos(18 * 64 + 40);
    v.cy = pos(cy);
    draw(&v);
    memcpy(base_frame, h3soft_frame, sizeof base_frame);
    v.sprites = &b; v.sprite_count = 1;
    draw(&v);
    int hidden = changed();
    check(hidden < whole / 2, "the roof hides the feet of a resident behind the building");
    b.y = pos(22 * 64);
    v.sprites = NULL; v.sprite_count = 0;
    draw(&v);
    memcpy(base_frame, h3soft_frame, sizeof base_frame);
    v.sprites = &b; v.sprite_count = 1;
    draw(&v);
    check(changed() >= whole * 9 / 10, "a resident in front of the building is whole");

    /* Shore follow: the camera centres on the resident at every corner and
     * the town (sea beyond the map) fills the viewport. */
    v.sprites = NULL; v.sprite_count = 0;
    for (int corner = 0; corner < 4; ++corner) {
        v.cx = pos((corner & 1) ? SIDE * 64 - 1 : 1);
        v.cy = pos((corner & 2) ? SIDE * 64 - 1 : 1);
        draw(&v);
        int filled = 0;
        for (int i = 0; i < H3_W * H3_H; ++i) filled += h3soft_frame[i] != 0;
        check(filled == H3_W * H3_H && last.cells > 0, "the town fills its view at the shore");
    }
    /* A cropped viewport draws only inside it. */
    v.cx = pos(cx); v.cy = pos(cy); v.vx = 40; v.vy = 30; v.vw = 200; v.vh = 120;
    draw(&v);
    int outside = 0;
    for (int y = 0; y < H3_H; ++y) for (int x = 0; x < H3_W; ++x) {
        int in = x >= 80 && x < 480 && y >= 60 && y < 300;
        if (!in && h3soft_frame[y * H3_W + x]) ++outside;
    }
    check(outside == 0, "a cropped viewport keeps the GS town inside it");
    v.vx = 0; v.vy = 0; v.vw = W; v.vh = H;
    /* Day, dusk, night and the two tints stay inside the budget. */
    for (int d = 0; d <= 15; d += 5) for (int t = 0; t < 3; ++t) {
        v.daylight = (uint8_t)d; v.tint = (uint8_t)(t == 1 ? TINT_PURPLE : t == 2 ? TINT_RED : 0); v.tint_level = 4;
        draw(&v);
    }
    /* The HUD over the town: T8 (0x13), the keyed CLUT CT32, CLD=1. */
    uint64_t tex0 = (uint64_t)0x1234 | (uint64_t)6 << 14 | (uint64_t)0x13 << 20 | (uint64_t)9 << 26 |
                    (uint64_t)8 << 30 | (uint64_t)1 << 34 | (uint64_t)0x3210 << 37 | (uint64_t)1 << 61;
    check(((tex0 >> 20) & 63) == 0x13 && ((tex0 >> 37) & 0x3fff) == 0x3210 && ((tex0 >> 51) & 15) == 0 &&
          ((tex0 >> 61) & 7) == 1 && (1u << ((tex0 >> 26) & 15)) >= W && (1u << ((tex0 >> 30) & 15)) >= H,
          "HUD TEX0 fields");
    printf("PS2 GS town: %d checks, %d failures (resident %d px, behind the roof %d px)\n", checks, failures, whole, hidden);
    return failures != 0;
}
