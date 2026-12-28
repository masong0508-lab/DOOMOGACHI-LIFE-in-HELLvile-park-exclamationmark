#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "r3d_quality.h"
#include "r3d_bounds.h"
#include "r3d_projection.h"
static unsigned checks, fails;
#define CHECK(x) do { ++checks; if (!(x)) { if (++fails <= 8) fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)
static unsigned oracle(const uint8_t *counts, R3DClip clips[][R3D_MAXCP], int ncol, uint16_t bins[WALL_BIN_N])
{
    unsigned far = 0;
    int c;
    memset(bins, 0, WALL_BIN_N * sizeof(*bins));
    for (c = 0; c < ncol; c++) {
        int bin = c >> WALL_BIN_SHIFT;
        int n = counts[c];
        unsigned depth = UINT16_MAX;
        if (bins[bin] == UINT16_MAX) continue;
        if (n) {
            const R3DClip *end = &clips[c][n - 1];
            if (end->top >= end->bot) depth = end->d8;
        }
        if (depth > bins[bin]) bins[bin] = (uint16_t)depth;
        if (depth > far) far = depth;
    }
    return far;
}
static uint32_t rng = 7;
static uint32_t next(void) { rng = rng * UINT32_C(1664525) + UINT32_C(1013904223); return rng >> 8; }
static int span_oracle(const uint8_t *counts, R3DClip clips[][R3D_MAXCP],
                       int ncol,
                       int32_t x0, int32_t x1, unsigned depth)
{
    int c, seen = 0, hidden = 1;
    int start = (x0 - 1) >> 13, end = (x1 + 0x17FF) >> 13;
    /* Independent per-ray oracle, including the existing padded span. */
    for (c = 0; c < ncol; ++c) {
        if (c < start || c >= end) continue;
        int n = counts[c];
        seen++;
        if (!n || clips[c][n - 1].top < clips[c][n - 1].bot ||
            clips[c][n - 1].d8 == UINT16_MAX || clips[c][n - 1].d8 > depth)
            hidden = 0;
    }
    return seen && hidden;
}
/* Compare the packed, destructive suffix scan against the previous
 * scalar traversal and an untrimmed reference over far-to-near draws. */
static void clip_take_parity(void)
{
    unsigned trial;
    for (trial = 0; trial < 20000; ++trial) {
        R3DClip cp[R3D_MAXCP] __attribute__((aligned(4)));
        uint8_t count = (uint8_t)(next() % (R3D_MAXCP + 1)), live = count;
        unsigned depth = 0;
        int i, k, height = 80 + (int)(next() % 81);
        for (i = 0; i < count; ++i) {
            depth += next() % 2000u;
            cp[i].d8 = (uint16_t)depth;
            cp[i].top = (uint8_t)(next() % (height + 1));
            cp[i].bot = (uint8_t)(next() % (height + 1));
        }
        depth = UINT16_MAX;
        for (k = 0; k < 18; ++k) {
            int n = count, top, bot, expected_top, expected_bot;
            if (k == 1 && count) depth = cp[count - 1].d8; /* equality */
            else if (k > 1) {
                unsigned step = next() % 6000u;
                depth = depth > step ? depth - step : 0;
            }
            while (n && cp[n - 1].d8 > depth) --n;
            expected_top = n ? cp[n - 1].top : 0;
            expected_bot = n ? cp[n - 1].bot : height;
            r3d_clip_take(cp, &live, depth, height, &top, &bot);
            CHECK(live == n);
            CHECK(top == expected_top && bot == expected_bot);
        }
    }
}

static int order_after(const R3DSpriteProjection *a, int ia, const R3DSpriteProjection *b, int ib, int32_t middle)
{
    int64_t da = (int64_t)a->center - middle, db = (int64_t)b->center - middle;
    if (a->depth != b->depth) return a->depth < b->depth;
    da *= da; db *= db;
    return da != db ? da > db : ia > ib;
}

static void sprite_order_parity(void)
{
    unsigned trial;
    for (trial = 0; trial < 20000; trial++) {
        R3DSpriteProjection p[128];
        uint8_t a[128], b[128];
        int32_t middle = (int32_t)(next() % 240u) * 4096;
        int n = 0, i;
        for (i = 127; i >= 0; --i) {
            if ((next() & 7) == 0) continue;
            switch (trial % 5) {
            case 0: p[i].depth = i * 65536; break;
            case 1: p[i].depth = (127 - i) * 65536; break;
            case 2: p[i].depth = 65536; break;
            case 3: p[i].depth = (int32_t)(next() % 8u) * 65536; break;
            default: p[i].depth = (int32_t)next(); break;
            }
            p[i].center = middle + (int32_t)(next() % 64u - 32u) * ((trial & 1) ? 4096 : 1);
            a[n] = b[n] = (uint8_t)i;
            n++;
        }
        for (i = 1; i < n; ++i) {
            int idx = b[i], j = i;
            /* far to near; at one depth from the middle outwards, then by slot */
            while (j > 0 && order_after(&p[b[j - 1]], b[j - 1], &p[idx], idx, middle)) {
                b[j] = b[j - 1];
                j--;
            }
            b[j] = (uint8_t)idx;
        }
        r3d_sprite_order(a, p, middle, n);
        CHECK(!memcmp(a, b, (size_t)n));
    }
}

static void offscreen_parity(void)
{
    int vh, edge, delta, h, sy, hh;
    /* Test exact half-pixel boundaries, subpixel sprites and tall
     * sprites spanning both edges, for every supported view height. */
    for (vh = 8; vh <= 160; ++vh) {
        for (edge = 0; edge <= 1; ++edge)
            for (delta = -4097; delta <= 4097; delta += 17)
                for (h = 1; h <= (160 << 12); h = h * 3 + 1) {
                    int top12 = (edge ? vh << 12 : -h) + delta;
                    int r0 = (top12 + 0x800) >> 12;
                    int r1 = (top12 + h + 0x800) >> 12;
                    if (r0 < 0) r0 = 0;
                    if (r1 > vh) r1 = vh;
                    CHECK(!r3d_body_offscreen(top12, h, vh) || r1 <= r0);
                }
        for (hh = 1; hh <= 12; ++hh)
            for (sy = -13; sy <= vh + 13; ++sy) {
                int a = sy - hh, b = sy + hh;
                if (a < 0) a = 0;
                if (b > vh) b = vh;
                CHECK(r3d_shadow_offscreen(sy, hh, vh) == (b <= a));
            }
        CHECK(r3d_body_offscreen(0x7ff - 4096, 4096, vh));
        CHECK(!r3d_body_offscreen(0x800 - 4096, 4096, vh));
        CHECK(!r3d_body_offscreen((vh << 12) - 0x801, 4096, vh));
        CHECK(r3d_body_offscreen((vh << 12) - 0x800, 4096, vh));
    }
}

/* Signed division truncates toward zero; explicitly round negative
 * remainders down to model ARM arithmetic shift without sharing the
 * optimized expression's shift. Exercise all signed product bits. */
static int32_t projection_oracle(int64_t value, unsigned shift)
{
    int64_t den = INT64_C(1) << shift;
    int64_t q = value / den;
    return (int32_t)(uint32_t)(q - (value % den < 0));
}

static void projection_parity(void)
{
    unsigned i;
    for (i = 0; i < 500000; ++i) {
        int32_t x = (int32_t)((next() << 8) | (next() & 255u));
        int32_t y = (int32_t)((next() << 8) | (next() & 255u));
        int32_t k = (int32_t)((next() << 8) | (next() & 255u));
        int32_t fx = (int32_t)(next() % 131073u) - 65536;
        int32_t fy = (int32_t)(next() % 131073u) - 65536;
        if (i % 7 == 0) x = INT32_MIN;
        if (i % 11 == 0) y = INT32_MAX;
        if (i % 13 == 0) k = 0;
        if (i % 17 == 0) fx = -65536;
        CHECK(R3D_PROJ_MUL12(x,k) == projection_oracle((int64_t)x*k, 12));
        CHECK(R3D_PROJ_DOT16(x,fx,y,fy) ==
              projection_oracle((int64_t)x*fx + (int64_t)y*fy, 16));
    }
}

static void sprite_vertical_parity(void)
{
    unsigned trial;
    for (trial = 0; trial < 100000; ++trial) {
        int vh = 8 + (int)(next() % 153u), r0, r1, first, last;
        int32_t y = (int32_t)(next() % 8388608u) - 4194304;
        int32_t h = (int32_t)(next() % 4194304u);
        int sy = (int)(next() % 2048u) - 1024;
        int hh = 1 + (int)(next() % 12u);
        int top = (int)(next() % (unsigned)(vh + 1));
        int bot = (int)(next() % (unsigned)(vh + 1));
        int visible, old_visible;
        if (trial % 4u == 0) y = -h + (int32_t)(trial & 4095u) - 2048;
        if (trial % 4u == 1) y = vh * 4096 + (int32_t)(trial & 4095u) - 2048;
        r0 = (y + 0x800) >> 12;
        r1 = (y + h + 0x800) >> 12;
        if (r0 < 0) r0 = 0;
        if (r1 > vh) r1 = vh;
        visible = r3d_body_rows(y, h, vh, &first, &last);
        CHECK(first == r0 && last == r1 && visible == (r1 > r0));
        /* Every actual shadow band has half-height <= hh and is
         * clipped against a window inside [0,vh]. The broad reject
         * may keep extra columns but may not lose any visible row. */
        old_visible = 0;
        for (int band = 1; band <= 4; ++band) {
            int hc = (hh * band + 2) >> 2;
            int a, b;
            if (hc < 1) hc = 1;
            a = sy - hc; b = sy + hc;
            if (a < top) a = top;
            if (b > bot) b = bot;
            if (a < b) old_visible = 1;
        }
        CHECK(!old_visible || !r3d_shadow_offscreen(sy, hh, vh));
    }
}

int main(void)
{
    int q, smooth, i, c, j;
    static R3DClip clips[R3D_MAXCOLS][R3D_MAXCP];
    uint8_t counts[R3D_MAXCOLS];
    uint16_t a[WALL_BIN_N], b[WALL_BIN_N];
    /* Smooth: always sharp. Otherwise the governor's wish, unless the view's
     * edges do not fall on whole sharp rays (then full). Nothing else exists. */
    for (q = 0; q <= 5; ++q) for (smooth = 0; smooth <= 1; ++smooth) {
        CHECK(r3d_quality_tier(q, smooth, 1) == (smooth || q));
        CHECK(r3d_quality_tier(q, smooth, 0) == 0);
    }
    CHECK(r3d_quality_observation(60, 160) == 5u);
    CHECK(r3d_quality_observation(120, 160) == 17u);
    /* any picture that would have to be enlarged is a violation (bit 1) */
    CHECK(r3d_quality_observation(60, 80) == 3u);
    CHECK(r3d_quality_observation(80, 108) == 3u);
    CHECK(r3d_quality_observation(48, 64) == 3u);
    CHECK(r3d_quality_observation(120, 159) == 3u);
    {
        /* Ray 3 is closed at depth 100. The rest of the same wall bin
         * is open. Extending the sprite into ray 4 must keep it visible. */
        int32_t x0 = (3 << 13) + 1, x1 = (4 << 13) - 0x17ff;
        const R3DClip (*cp)[R3D_MAXCP] = (const R3DClip (*)[R3D_MAXCP])clips;
        memset(counts, 0, sizeof counts);
        counts[3] = 1;
        clips[3][0] = (R3DClip){ 100, 50, 50 };
        r3d_wall_bounds(counts, cp, 8, b);
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, 99));
        CHECK(r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, 100));
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 8, x0, x1 + (1 << 13), 100));
    }
    {
        /* Covered rays 1..6 are closed. Only the unrelated edge rays
         * 0 and 7 keep this entire bin open. The old wide-span shortcut
         * submits a sprite even though no covered ray can draw it. */
        int32_t x0 = (1 << 13) + 1, x1 = (7 << 13) - 0x17ff;
        const R3DClip (*cp)[R3D_MAXCP] = (const R3DClip (*)[R3D_MAXCP])clips;
        memset(counts, 0, sizeof counts);
        for (c = 1; c < 7; ++c) {
            counts[c] = 1;
            clips[c][0] = (R3DClip){ 100, 50, 50 };
        }
        r3d_wall_bounds(counts, cp, 8, b);
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, 99));
        CHECK(r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, 100));
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 8, x0, x1 + (1 << 13), 100));
        /* Unknown depth is never evidence of occlusion, even when a
         * caller supplies the largest representable depth. */
        clips[3][0].d8 = UINT16_MAX;
        r3d_wall_bounds(counts, cp, 8, b);
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, UINT16_MAX));
    }
    {
        /* Two partial bins around a fully closed middle bin. */
        int32_t x0 = (5 << 13) + 1, x1 = (19 << 13) - 0x17ff;
        const R3DClip (*cp)[R3D_MAXCP] = (const R3DClip (*)[R3D_MAXCP])clips;
        memset(counts, 0, sizeof counts);
        for (c = 5; c < 19; ++c) {
            counts[c] = 1;
            clips[c][0] = (R3DClip){ 200, 50, 50 };
        }
        r3d_wall_bounds(counts, cp, 23, b);
        CHECK(r3d_wall_span_hidden(b, counts, cp, 23, x0, x1, 200));
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 23, x0, x1, 199));
        counts[12] = 0;
        r3d_wall_bounds(counts, cp, 23, b);
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 23, x0, x1, 200));
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 23, x0, x1, UINT16_MAX));
    }
    for (i = 0; i < 20000; ++i) {
        int ncol = i % (R3D_MAXCOLS + 1);
        for (c = 0; c < ncol; ++c) {
            counts[c] = (uint8_t)(next() % (R3D_MAXCP + 1));
            for (j = 0; j < counts[c]; ++j) {
                clips[c][j].d8 = (uint16_t)next();
                clips[c][j].top = (uint8_t)(next() % 161);
                clips[c][j].bot = (uint8_t)(next() % 161);
            }
            if (i % 4 == 0 && counts[c]) { clips[c][counts[c]-1].top = 160; clips[c][counts[c]-1].bot = 0; }
            if (i % 5 == 0) counts[c] = 0;
        }
        CHECK(oracle(counts, clips, ncol, a) == r3d_wall_bounds(counts, (const R3DClip (*)[R3D_MAXCP])clips, ncol, b));
        CHECK(!memcmp(a, b, sizeof a));
        {
            int32_t x0 = ((int32_t)(next() % 3000u) - 1000) * 4096;
            int32_t x1 = x0 + (int32_t)(next() % (2000u * 4096u));
            unsigned depth = next() % 65536u;
            if (i & 1) {
                x0 = ((int32_t)(next() % (R3D_MAXCOLS + 4)) - 2) * 8192;
                x1 = x0 + (int32_t)(next() % (5u * 8192u));
            }
            CHECK(r3d_wall_span_hidden(b, counts, (const R3DClip (*)[R3D_MAXCP])clips,
                                       ncol, x0, x1, depth) == span_oracle(counts, clips, ncol, x0, x1, depth));
        }
    }
    /* Exercise the new narrow-span whole-bin shortcut with a
     * containing bin known closed, equality, and a reopened ray. */
    {
        int32_t x0 = (2 << 13) + 1, x1 = (4 << 13) - 0x17ff;
        const R3DClip (*cp)[R3D_MAXCP] = (const R3DClip (*)[R3D_MAXCP])clips;
        memset(counts, 0, sizeof counts);
        for (c = 0; c < 8; ++c) {
            counts[c] = 1;
            clips[c][0] = (R3DClip){ 100, 50, 50 };
            CHECK(r3d_closed_depth(clips[c], 1) == 100);
        }
        r3d_wall_bounds(counts, cp, 8, b);
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, 99));
        CHECK(r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, 100));
        clips[2][0].bot = 51;
        r3d_wall_bounds(counts, cp, 8, b);
        CHECK(r3d_closed_depth(clips[2], 1) == UINT16_MAX);
        CHECK(!r3d_wall_span_hidden(b, counts, cp, 8, x0, x1, 100));
        clips[2][0] = (R3DClip){ UINT16_MAX, 50, 50 };
        CHECK(r3d_closed_depth(clips[2], 1) == UINT16_MAX);
        CHECK(r3d_closed_depth(clips[2], 0) == UINT16_MAX);
    }
    clip_take_parity();
    sprite_order_parity();
    sprite_vertical_parity();
    offscreen_parity();
    projection_parity();
    printf("3D quality, wall-bin span, checkpoint, projection and sprite order parity: %u checks, %u failures\n",checks,fails);
    return fails != 0;
}
