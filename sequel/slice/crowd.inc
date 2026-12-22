/* The residents on the town's streets (town.h, town_life.inc): who they
 * are, which of them are drawn, and their poses. Included by game.c.
 *
 * Anti-flicker rules (docs/sequel/OPEN_WORLD.md 7.2):
 *  - a fixed draw cap per port; the farthest walkers drop first;
 *  - hysteresis: a drawn walker keeps its place while it stays in range,
 *    and a newcomer only displaces one that is clearly farther;
 *  - a walker is drawn only once a pose of its own is ready (never a
 *    blank or another resident's), so nobody blinks in and out;
 *  - at most CROWD_PAINTS poses are painted a frame, nearest first;
 *  - the draw order is the world's (row order, then walker index).
 * Poses are the original game's chibi bodies (bodyspr_render) painted
 * from the citizens' own roster looks, in a small fixed cache. */
#include "doomo/roster.h"
#include "doomo/resident_acc.h"
#include "park_light.h"

#if defined(DOOMO_PLATFORM_GBA)
enum { CROWD_DRAW = 6, CROWD_SLOTS = 16, CROWD_PAINTS = 2, CROWD_FAR = 560 };
#elif defined(DOOMO_PLATFORM_DC)
enum { CROWD_DRAW = 8, CROWD_SLOTS = 28, CROWD_PAINTS = 2, CROWD_FAR = 760 };
#elif defined(DOOMO_PLATFORM_PS1)
enum { CROWD_DRAW = 8, CROWD_SLOTS = 28, CROWD_PAINTS = 2, CROWD_FAR = 620 };
#else
enum { CROWD_DRAW = HOOF_CROWD_MAX, CROWD_SLOTS = 40, CROWD_PAINTS = 2, CROWD_FAR = 860 };
#endif
typedef char crowd_cap_fits[(int)CROWD_DRAW <= (int)HOOF_CROWD_MAX ? 1 : -1];

static struct {
    uint16_t id;          /* roster id + 1, 0 empty */
    uint8_t dir, frame, evening;
    uint32_t used;        /* the frame it was last asked for */
    DoomoImage image;
} crowd_slot[CROWD_SLOTS];
static uint8_t crowd_pixels[CROWD_SLOTS][BODYSPR_W * BODYSPR_H];
static uint8_t crowd_drawn[CROWD_DRAW], crowd_drawn_n;
static uint32_t crowd_frame;
static int crowd_cast_ready;

/* Grown-up slots take grown-up citizens, kid slots children, from both
 * sides of the park; never the fixed story cast. Picked once. */
static void crowd_cast(void)
{
    if (crowd_cast_ready) return;
    crowd_cast_ready = 1;
    uint32_t pick = 0x48F0u;
    for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i) {
        int kid = hoof_life_walker_is_kid(i);
        for (int tries = 0; tries < 400; ++tries) {
            pick = pick * 1103515245u + 12345u;
            int id = (int)((pick >> 8) % ROSTER_COUNT);
            const DoomoResident *r = roster_premade(id);
            if (!r || (r->flags & RF_STORY_NPC)) continue;
            int stage = RES_STAGE(r);
            if (kid ? stage != LIFE_CHILD : !LIFE_IS_ADULT(stage)) continue;
            int dup = 0;
            for (unsigned j = 0; j < i; ++j) dup |= hoof_life_cast[j] == id;
            if (dup) continue;
            hoof_life_cast[i] = (uint16_t)id;
            break;
        }
    }
}

/* A cached pose, or NULL while it is being painted. The GBA paints a
 * pose in slices (portrait.c's preview painter, one band at a time) in
 * the room a frame leaves after the field is drawn (crowd_paint_slices);
 * the other ports paint CROWD_PAINTS whole poses a frame. */
static int crowd_job = -1;
#ifdef DOOMO_PLATFORM_GBA
static int crowd_job_wait;
#endif
static void crowd_finish(int s)
{
    uint8_t *px = crowd_pixels[s];
    if (crowd_slot[s].evening) for (int i = 0; i < BODYSPR_W * BODYSPR_H; ++i) px[i] = park_evening_ink(px[i]);
    crowd_slot[s].image = (DoomoImage){BODYSPR_W, BODYSPR_H, px, doomo_image_new_uid()};
}

#ifdef DOOMO_PLATFORM_GBA
/* The original cartridge's premade poses (gba/src/body_poses_format.h:
 * every roster citizen's 16 chibi poses, painted by the same core
 * renderer at build time, each packed on its own). Decoding one costs a
 * few hundred bytes of copying, so the GBA crowd never paints while
 * walking. Without the blob (or for a gene it does not hold) the sliced
 * painter below is the fallback. */
extern const uint8_t gba_body_poses[] __attribute__((weak));
extern const uint8_t gba_body_poses_end[] __attribute__((weak));
static uint32_t crowd_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static int crowd_rom_pose(int id, const DoomoResident *r, int dir, int frame, uint8_t *out)
{
    enum { MAGIC = 0x31594442u, HEADER = 16, RECORD = 116, TABLE = 52, PIXELS = 384, PACKED = 388 };
    const uint8_t *blob = gba_body_poses;
    if (!blob || !gba_body_poses_end) return 0;
    uint32_t total = (uint32_t)(gba_body_poses_end - blob);
    if (total < HEADER || crowd_u32(blob) != MAGIC || crowd_u32(blob + 4) != total ||
        crowd_u32(blob + 12) != ROSTER_COUNT || (unsigned)id >= ROSTER_COUNT) return 0;
    const uint8_t *rec = blob + HEADER + (unsigned)id * RECORD;
    if (rec[48] != r->species || rec[49] != RES_ALIVE || memcmp(rec, r->gene, sizeof r->gene)) return 0;
    uint32_t at = crowd_u32(rec + TABLE + ((unsigned)(dir & 3) + (unsigned)(frame & 3) * 4u) * 4u);
    if (at < HEADER || at + 4 > total) return 0;
    const uint8_t *p = blob + at;
    unsigned length = (unsigned)p[0] | (unsigned)p[1] << 8, n = 0;
    if (!length || length > PACKED || at + 4 + length > total || ((unsigned)p[2] | (unsigned)p[3] << 8) != PIXELS)
        return 0;
    p += 4;
    const uint8_t *end = p + length;
    while (p < end && n < PIXELS) {
        unsigned command = *p++, count;
        if (command < 128) {
            count = command + 1;
            if (count > (unsigned)(end - p) || count > PIXELS - n) return 0;
            memcpy(out + n, p, count);
            p += count; n += count;
        } else {
            if (end - p < 2) return 0;
            unsigned distance = (unsigned)p[0] | (unsigned)p[1] << 8;
            p += 2;
            count = (command & 127u) + 3u;
            if (!distance || distance > n || count > PIXELS - n) return 0;
            while (count--) { out[n] = out[n - distance]; n++; }
        }
    }
    return n == PIXELS && p == end;
}
#endif

static const DoomoImage *crowd_pose(int id, int dir, int frame, int evening, int *paints)
{
    int free_slot = -1;
    for (int s = 0; s < CROWD_SLOTS; ++s) {
        if (crowd_slot[s].id == id + 1 && crowd_slot[s].dir == dir && crowd_slot[s].frame == frame &&
            crowd_slot[s].evening == evening) {
            crowd_slot[s].used = crowd_frame;
            return s == crowd_job ? NULL : &crowd_slot[s].image;
        }
        /* The least recently used slot not needed this frame. */
        if (s != crowd_job && crowd_slot[s].used != crowd_frame &&
            (free_slot < 0 || crowd_slot[s].used < crowd_slot[free_slot].used)) free_slot = s;
    }
    if (*paints <= 0 || free_slot < 0 || crowd_job >= 0) return NULL;
    --*paints;
    DoomoResident rec;
    if (!roster_premade_record(id, &rec)) return NULL;
    DoomoLook look;
    res_look(&rec, &look);
    crowd_slot[free_slot].id = (uint16_t)(id + 1);
    crowd_slot[free_slot].dir = (uint8_t)dir;
    crowd_slot[free_slot].frame = (uint8_t)frame;
    crowd_slot[free_slot].evening = (uint8_t)evening;
    crowd_slot[free_slot].used = crowd_frame;
#ifdef DOOMO_PLATFORM_GBA
    if (crowd_rom_pose(id, &rec, dir, frame, crowd_pixels[free_slot])) {
        crowd_finish(free_slot);
        return &crowd_slot[free_slot].image;
    }
    static const DoomoDeep plain;
    portrait_preview_begin(&look, &plain, PREVIEW_BODY, 0, 0, dir, frame, crowd_pixels[free_slot]);
    crowd_job = free_slot;
    crowd_job_wait = 0;
    return NULL;
#else
    bodyspr_render(&look, RES_ALIVE, dir, frame, crowd_pixels[free_slot]);
    crowd_finish(free_slot);
    return &crowd_slot[free_slot].image;
#endif
}

#ifdef DOOMO_PLATFORM_GBA
/* After the field and its HUD: paint slices while the frame still has
 * room before its second vblank (33.4 ms); a job that waited 12 ticks
 * gets one slice anyway, so a newcomer is never held for long. */
static void crowd_paint_slices(void)
{
    extern uint32_t gba_work_now(void);
    enum { ROOM = 440000 };   /* ~26 ms of the 33.4 ms frame */
    if (crowd_job < 0) return;
    int forced = ++crowd_job_wait > 12;
    while (forced || gba_work_now() < ROOM) {
        forced = 0;
        if (portrait_preview_step()) { crowd_finish(crowd_job); crowd_job = -1; return; }
    }
}
#endif

/* Any pose of this resident already painted (a stand-in while the right
 * one waits for its turn). */
static const DoomoImage *crowd_any_pose(int id, int evening)
{
    for (int s = 0; s < CROWD_SLOTS; ++s)
        if (crowd_slot[s].id == id + 1 && crowd_slot[s].evening == evening && s != crowd_job) {
            crowd_slot[s].used = crowd_frame;
            return &crowd_slot[s].image;
        }
    return NULL;
}

/* How far a walker is from the lens, or -1 when out of the view. */
static int crowd_range(const HoofWalker *w, int x, int y)
{
    int dx = w->x - x, dy = w->y - y;
    if (hoof_camera_free) {                          /* an orbiting lens: all round */
        int d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        return d > 24 && d < CROWD_FAR ? d : -1;
    }
    int depth = -dy;                                 /* ahead of the walker, north */
    if (depth < 8 || depth > CROWD_FAR) return -1;   /* behind: hidden by the lens */
    int reach = depth + 140;
    if (dx < -reach || dx > reach) return -1;
    return depth + (dx < 0 ? -dx : dx) / 2;
}

/* Fill hoof_crowd for this frame's view from the walker at (x, y). */
static void crowd_prepare(int x, int y, int evening)
{
    crowd_cast();
    ++crowd_frame;
    hoof_crowd_count = 0;
    struct { uint8_t i; int16_t range; HoofWalker w; } cand[HOOF_LIFE_WALKERS];
    unsigned n = 0;
    /* The routes that meet the view's box, then their walkers. */
    static uint8_t walker_route[HOOF_LIFE_WALKERS];
    static int routes_ready;
    if (!routes_ready) {
        routes_ready = 1;
        for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i) walker_route[i] = (uint8_t)hoof_life_walker_route(i);
    }
    uint32_t near = 0;
    int all_round = hoof_camera_free;
    for (unsigned r = 0; r < hoof_life_route_count() && r < 32; ++r)
        if (hoof_life_route_meets(r, x - CROWD_FAR - 160, y - CROWD_FAR - 32,
                                  x + CROWD_FAR + 160, all_round ? y + CROWD_FAR + 32 : y + 32)) near |= 1u << r;
    for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i) {
        HoofWalker w;
        if (!(near >> walker_route[i] & 1u) || !hoof_life_walker(i, &w)) continue;
        int range = crowd_range(&w, x, y);
        if (range < 0) continue;
        cand[n].i = (uint8_t)i; cand[n].range = (int16_t)range; cand[n].w = w;
        ++n;
    }
    /* Keep last frame's walkers that are still in view (hysteresis). */
    uint8_t keep[CROWD_DRAW];
    unsigned kept = 0;
    for (unsigned d = 0; d < crowd_drawn_n; ++d)
        for (unsigned c = 0; c < n; ++c)
            if (cand[c].i == crowd_drawn[d]) { keep[kept++] = cand[c].i; cand[c].range = (int16_t)-cand[c].range - 1; break; }
    /* Newcomers nearest first; a full list swaps its farthest walker only
     * for one at least 160 units nearer. */
    for (;;) {
        int best = -1;
        for (unsigned c = 0; c < n; ++c)
            if (cand[c].range >= 0 && (best < 0 || cand[c].range < cand[best].range)) best = (int)c;
        if (best < 0) break;
        if (kept < CROWD_DRAW) { keep[kept++] = cand[best].i; cand[best].range = (int16_t)-cand[best].range - 1; continue; }
        int far = -1, far_range = -1;
        for (unsigned k = 0; k < kept; ++k)
            for (unsigned c = 0; c < n; ++c)
                if (cand[c].i == keep[k] && -cand[c].range - 1 > far_range) { far = (int)k; far_range = -cand[c].range - 1; }
        if (far < 0 || cand[best].range + 160 > far_range) break;
        for (unsigned c = 0; c < n; ++c)
            if (cand[c].i == keep[far]) cand[c].range = (int16_t)(far_range);   /* back to a plain candidate */
        keep[far] = cand[best].i;
        cand[best].range = (int16_t)-cand[best].range - 1;
    }
    /* Poses: nearest first gets the paint budget. Order by range. */
    for (unsigned a = 1; a < kept; ++a)
        for (unsigned b = a; b > 0; --b) {
            int ra = 0, rb = 0;
            for (unsigned c = 0; c < n; ++c) {
                if (cand[c].i == keep[b]) ra = -cand[c].range - 1;
                if (cand[c].i == keep[b-1]) rb = -cand[c].range - 1;
            }
            if (rb <= ra) break;
            uint8_t t = keep[b]; keep[b] = keep[b-1]; keep[b-1] = t;
        }
    int paints = CROWD_PAINTS, quarter = hoof_camera_quarter(hoof_camera.yaw);
    static const uint8_t heading[4] = {2, 3, 1, 0};  /* pose dir 0 S, 1 W, 2 E, 3 N -> N E S W */
    crowd_drawn_n = 0;
    for (unsigned k = 0; k < kept; ++k) {
        const HoofWalker *w = NULL;
        for (unsigned c = 0; c < n; ++c) if (cand[c].i == keep[k]) w = &cand[c].w;
        if (!w) continue;
        int id = hoof_life_cast[w->slot];
        int shown = walk_facing[(heading[w->dir] - quarter) & 3];
        int flip = shown == 2, dir = flip ? 1 : shown;
        int frame = w->phase;
        const DoomoImage *pose = crowd_pose(id, dir, frame, evening, &paints);
        if (!pose) pose = crowd_any_pose(id, evening);
        crowd_drawn[crowd_drawn_n++] = keep[k];      /* placed, even while its pose waits */
        if (!pose) continue;
        hoof_crowd[hoof_crowd_count++] = (HoofCrowdFigure){w->x, w->y, pose, (uint8_t)flip, w->kid, w->slot};
    }
}
