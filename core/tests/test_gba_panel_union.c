#include "test.h"
#include "../../gba/src/panel_union.h"

/* Independent captured rectangles from the actual hudshade ARM cartridge.
 * Expected coverage and band count came from an integer-pixel bitmap oracle. */
static const PnRect objective_capture[] = {
    {7,4,167,5}, {5,5,169,6}, {4,6,170,8}, {3,8,171,22},
    {7,25,167,26}, {5,24,169,25}, {4,22,170,24},
    {7,3,167,4}, {5,4,169,5}, {4,5,170,7}, {3,7,171,21}
};
static const PnRect clock_day_capture[] = {
    {178,4,233,5}, {176,5,235,6}, {175,6,236,8}, {174,8,237,22},
    {178,25,233,26}, {176,24,235,25}, {175,22,236,24},
    {178,3,233,4}, {176,4,235,5}, {175,5,236,7}, {174,7,237,21}
};
static const PnRect clock_night_capture[] = {
    {184,4,233,5}, {182,5,235,6}, {181,6,236,8}, {180,8,237,22},
    {184,25,233,26}, {182,24,235,25}, {181,22,236,24},
    {184,3,233,4}, {182,4,235,5}, {181,5,236,7}, {180,7,237,21}
};

static int covered(const PnRect *r, unsigned n, int x, int y)
{
    unsigned i;
    int hits = 0;
    for (i = 0; i < n; i++)
        hits += x >= r[i].x0 && x < r[i].x1 && y >= r[i].y0 && y < r[i].y1;
    return hits;
}

static void exact_union(const PnRect *in, unsigned n, int want_n, int want_area,
                        const PnRect *hole)
{
    struct { uint32_t before; PnRect r[PN_UNION_MAX]; uint32_t after; } out;
    PnRect original[PN_UNION_MAX];
    int nr, x, y, area = 0;
    memcpy(original, in, n * sizeof(*in));
    out.before = 0xdead4a91u; out.after = 0x17144eabu;
    memset(out.r, 0xa5, sizeof(out.r));
    nr = pn_rect_union(in, n, out.r);
    CHECK_EQ_U(out.before, 0xdead4a91u); CHECK_EQ_U(out.after, 0x17144eabu);
    CHECK_EQ(memcmp(original, in, n * sizeof(*in)), 0);
    if (want_n >= 0) CHECK_EQ(nr, want_n);
    if (!nr) return;                    /* caller retains the unchanged input */
    CHECK((unsigned)nr <= n);
    for (y = 0; y < 160; y++) for (x = 0; x < 240; x++) {
        int a = covered(in, n, x, y), b = covered(out.r, (unsigned)nr, x, y);
        CHECK_EQ(a != 0, b != 0);
        CHECK(b <= 1);
        if (b && (!hole || !covered(hole, 1, x, y))) area++;
    }
    if (want_area >= 0) CHECK_EQ(area, want_area);
}

TEST(gba_panel_union_preserves_captured_hud_and_hole)
{
    const PnRect hole = {7,4,16,15};
    exact_union(objective_capture, 11, 7, 3733, &hole);
    exact_union(clock_day_capture, 11, 7, 1417, NULL);
    exact_union(clock_night_capture, 11, 7, 1279, NULL);
}

TEST(gba_panel_union_handles_overlap_gaps_and_capacity_fallback)
{
    uint32_t rng = 0x51716a31u;
    unsigned test;
    for (test = 0; test < 400; test++) {
        PnRect in[PN_UNION_MAX];
        unsigned i, n = 1 + test % PN_UNION_MAX;
        for (i = 0; i < n; i++) {
            unsigned x, y, w, h;
            rng = rng * 1664525u + 1013904223u; x = (rng >> 16) % 220;
            rng = rng * 1664525u + 1013904223u; y = (rng >> 16) % 140;
            rng = rng * 1664525u + 1013904223u; w = 1 + (rng >> 16) % 20;
            rng = rng * 1664525u + 1013904223u; h = 1 + (rng >> 16) % 20;
            in[i] = (PnRect){(uint8_t)x, (uint8_t)y, (uint8_t)(x + w), (uint8_t)(y + h)};
        }
        exact_union(in, n, -1, -1, NULL);
        if (test_failed_now()) return;
    }
    {
        const PnRect cross[] = {{10,0,20,30}, {0,10,30,20}};
        PnRect out[2];
        /* This plus needs three disjoint rectangles: retain its two
         * original calls instead of overflowing the bounded output. */
        CHECK_EQ(pn_rect_union(cross, 2, out), 0);
    }
}
