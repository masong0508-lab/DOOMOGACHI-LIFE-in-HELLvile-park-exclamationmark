/* saturn/src/views.c - the top-down town view: the native platform's reference software renderer
 * (core/native/overworld.c: plat_overworld), drawing into the same 320x240 frame, with the Saturn's options: the ground
 * on the VDP2's NBG1 (ground.c), lit tiles kept between frames, and the raised blocks and residents drawn by both CPUs
 * (the top rows by the master, the bottom rows by the slave: the same pixels). The first-person view is the Saturn's
 * own (view3d_jo.c: Jo Engine's 3D on the VDP1). */
#include <jo/jo.h>
#include "sat.h"
/* packed art: decoded on demand (artcache.c); while both CPUs draw, only read (decoded before by the master) */
static volatile int ow_split_on;
#define NAT_PIX(p) (ow_split_on ? sat_art_peek(p) : sat_art_pix(p))
#define NAT_OW_TILE_CACHE 1                    /* lit tiles and block fronts kept between frames (low work RAM) */
#define TC_N 48
#define NAT_OW_TILE_CACHE_SECTION __attribute__((section(".sat_lwbss.ow_tiles")))
#define NAT_OW_PROF(o, k) (!(o)->main ? (void)0 : (k) < 0 ? SAT_PROF_END : SAT_PROF((k) == 3 ? PF_OWT : (k) == 2 ? PF_OWB : (k) ? PF_OWS : PF_OWG))
#define NAT_OW_GROUND_LAYER 1                  /* the ground on NBG1 (ground.c) */
#define NAT_OW_GROUND_BEGIN(ox, oy, ow, oh, sx, sy) sat_ground_view(ox, oy, ow, oh, sx, sy)
#define NAT_OW_GROUND_SLOT(tx, ty, ka, kb) sat_ground_slot(tx, ty, ka, kb)
#define NAT_OW_GROUND_PUT(tx, ty) sat_ground_put(tx, ty)
#define NAT_OW_UNDER(p, x, y) (*(p) ? *(p) : sat_ground_under_xy(x, y))
#define NAT_OW_SPLIT sat_ow_split
#define plat_overworld nat_overworld
#include "../../core/native/overworld.c"
#undef plat_overworld
#undef OV
#undef ox
#undef oy
#undef ow
#undef oh
#undef scrollx
#undef scrolly
#undef day_level
#undef order
#undef tex_memo
#undef tex_memo_at
#undef tex_memo_now
#undef tc
#undef tc_age
#undef tc_zero
#undef tc_now

/* ---- the two CPUs (jo_core_split_rows(): the master takes the first rows, the slave the others, the split moved at
 * each frame to give both the same time) ---- */
static jo_core_split ow_split;
static struct { const DoomoOverworldView *v; int y0, ground; NatOw *slave; uint32_t mt, st; } ow_job;
static unsigned ow_slave_ms10, ow_checks, ow_mismatch, ow_wait_ms10;

/* The slave's NatOw and its TC_N tiles, in the 3D view's quad buffer (filled again at each 3D frame, unused between):
 * cleared when the 3D view has drawn since (its epoch moved) */
typedef struct { NatOw o; NatOwTile t[TC_N]; } SlaveOw;
unsigned sat_ow_slave_bytes(void) { return (unsigned)((sizeof(SlaveOw) + 15u) & ~15u); }   /* (the draw list: after it) */

static NatOw *slave_ow(void)
{
    static unsigned seen_epoch = ~0u;
    unsigned bytes, epoch;
    SlaveOw *s = (SlaveOw *)sat_view3d_scratch(&bytes, &epoch);
    if (bytes < sizeof(SlaveOw) || ((uintptr_t)s & 3)) return NULL;
    if (epoch != seen_epoch) {
        memset(s, 0, sizeof *s);
        s->o.tc = s->t;
        seen_epoch = epoch;
    }
    return &s->o;
}

/* each texture of a raised cell in view and each resident's frame, decoded now by the master (the bands then only read
 * the art cache); 0 when the art cache was dropped meanwhile twice (more art than it holds: one CPU draws all) */
static int ow_decode_all(NatOw *o, const DoomoOverworldView *v)
{
    static uint8_t seen[256];
    int pass, i, t[4], tx, ty;
    if (!nat_ow_view(o, v, t)) return 0;
    for (pass = 0; pass < 2; pass++) {
        uint32_t d0, dr0, d1, dr1;
        sat_art_stats(&d0, &dr0);
        memset(seen, 0, sizeof seen);
        for (ty = t[1]; ty <= t[3]; ty++)
            for (tx = t[0]; tx <= t[2]; tx++) {
                const DoomoCell *c = map_cell_safe(v->map, tx, ty);
                int k, tex[3] = { 0, 0, 0 };          /* (the ground's too: a band draws it at a night or a tint) */
                if (c->wall) { tex[0] = c->wall; tex[1] = c->floor_tex ? c->floor_tex : c->wall;
                               tex[2] = c->floor_tex ? c->floor_tex : TEX_GRASS; }
                else tex[0] = c->floor_tex;
                for (k = 0; k < 3; k++)
                    if (tex[k] > 0 && tex[k] < 255 && !seen[tex[k]]) {
                        seen[tex[k]] = 1;
                        sat_art_pix(texture_pixels(tex[k], v->time));
                    }
            }
        for (i = 0; v->sprites && i < DOOMO_MIN(v->sprite_count, 256); i++) {
            const DoomoImage *img = v->sprites[i].img;
            if (img && img->pix) sat_art_pix(img->pix);
        }
        sat_art_stats(&d1, &dr1);
        if (dr1 == dr0) return 1;
    }
    return 0;
}

/* A CPU's time in ticks of its free running timer (1.19 us) that does not wrap at 65536 (78 ms), as Jo Engine's split
 * measures do: the VBLANKs (counted by the master, read through the cache) give the wraps. A slow first frame (empty
 * tile caches) that wrapped once read as fast, and the split then gave the slave nine rows in ten for good. */
typedef struct { unsigned frc, vb; } OwClock;
static OwClock ow_clock(void)
{
    OwClock c;
    c.vb = JO_SHARED(__jo_core_vblank_count);
    c.frc = (unsigned)jo_time_get_frc() & 0xFFFFu;
    return c;
}
static uint32_t ow_ticks_since(OwClock a)
{
    OwClock b = ow_clock();
    uint32_t d = (b.frc - a.frc) & 0xFFFFu, near = (b.vb - a.vb) * 14015u;   /* a field: 16.68 ms */
    if (near > d) d += ((near - d + 32768u) >> 16) << 16;
    return d;
}

static void ow_rows(const int first, const int end, void *data)
{
    OwClock c;
    (void)data;
    if (first >= end) return;
    c = ow_clock();
    nat_ow_band(first == 0 ? &ow_main_ctx : ow_job.slave, ow_job.v, ow_job.y0 + first, ow_job.y0 + end, ow_job.ground);
    if (first == 0) ow_job.mt = ow_ticks_since(c);
    else JO_SHARED(ow_job.st) = ow_ticks_since(c);
}

/* the next split from this frame's times (Jo Engine's own rule, with the times above): the same time on both CPUs,
 * half of the way at each frame */
static void ow_balance(unsigned prev, int rows)
{
    int mrows = (int)(((unsigned)rows * prev + 32768u) >> 16);
    uint32_t mc, sc, share;
    mrows = DOOMO_MAX(1, DOOMO_MIN(rows - 1, mrows));
    mc = ((ow_job.mt + 1u) << 4) / (unsigned)mrows;
    sc = ((JO_SHARED(ow_job.st) + 1u) << 4) / (unsigned)(rows - mrows);
    while ((mc | sc) >= 65536u) { mc >>= 1; sc >>= 1; }
    share = (sc << 16) / (mc + sc + 1u);
    ow_split.master_share = DOOMO_MAX(1u, DOOMO_MIN(65535u, (prev + share) >> 1));
}

static void ow_split_rows(int rows)
{
    unsigned prev = ow_split.master_share && ow_split.master_share < 65536u ? ow_split.master_share : 32768u;
    ow_job.mt = 0;
    JO_SHARED(ow_job.st) = 0;
    ow_split_on = 1;
    jo_core_split_rows(&ow_split, ow_rows, NULL, rows);
    ow_split_on = 0;
    ow_balance(prev, rows);
    ow_slave_ms10 = JO_SHARED(ow_job.st) * 119u / 10000u;
    ow_wait_ms10 = ow_job.mt * 119u / 10000u;            /* (shown as "wait": the master's own rows) */
}

static void sat_ow_split(NatOw *o, const DoomoOverworldView *v, int ground)
{
    int y0 = o->oy, rows = o->oh;
    NatOw *s = slave_ow();
    if (!s || rows < 16 || !ow_decode_all(o, v)) {
        nat_ow_band(o, v, y0, y0 + rows, ground);
        ow_slave_ms10 = 0;
        return;
    }
    s->main = 0;
    ow_job.v = v;
    ow_job.y0 = y0;
    ow_job.ground = ground;
    ow_job.slave = s;
#if defined(SAT_SHOW_FPS) && defined(SAT_SPLIT_CHECK)
    /* (a test build) 48 rows a frame, in turn, drawn again by the master alone over the same start: they must match */
    {
        static int r0;
        enum { CR = 48 };
        uint8_t *keep = (uint8_t *)(void *)((SlaveOw *)(void *)s + 1);
        int y, n = DOOMO_MIN(CR, rows), a;
        uint32_t sum1 = 0, sum2 = 0;
        unsigned bytes, epoch;
        sat_view3d_scratch(&bytes, &epoch);
        if (r0 + n > rows) r0 = 0;
        a = y0 + r0;
        if (sizeof(SlaveOw) + (unsigned)(CR * nat_w) <= bytes) {
            for (y = 0; y < n; y++) memcpy(keep + y * nat_w, &nat_fb[(a + y) * nat_w], (size_t)nat_w);
            ow_split_rows(rows);
            for (y = 0; y < n * nat_w; y++) sum1 = sum1 * 31u + nat_fb[a * nat_w + y];
            for (y = 0; y < n; y++) memcpy(&nat_fb[(a + y) * nat_w], keep + y * nat_w, (size_t)nat_w);
            nat_ow_band(o, v, a, a + n, ground);
            for (y = 0; y < n * nat_w; y++) sum2 = sum2 * 31u + nat_fb[a * nat_w + y];
            ow_checks++;
            if (sum1 != sum2) ow_mismatch++;
            r0 += CR;
            return;
        }
    }
#endif
    ow_split_rows(rows);
}

/* for the frame rate line (SAT_FPS): the slave's last band in 0.1 ms, the master's share of the rows in %, and the
 * test build's checks of the two CPUs' rows against the master's alone (and how many differed) */
void sat_ow_split_stats(unsigned *slave_ms10, unsigned *master_pct, unsigned *checks, unsigned *mismatches)
{
    *checks = ow_checks;
    *mismatches = ow_mismatch;
    *checks |= (ow_wait_ms10 & 0xFFFFu) << 16;     /* (the master's wait for the slave, 0.1 ms, in the top half) */
    *slave_ms10 = ow_slave_ms10;
    *master_pct = ow_split.master_share * 100u / 65536u;
}

void plat_overworld(const DoomoOverworldView *v)
{
    sat_dl_hold(1);                                 /* (the town draws straight into the frame) */
    SAT_PROF(PF_OW);
    nat_overworld(v);
    SAT_PROF_END;
    sat_dl_hold(0);
}
