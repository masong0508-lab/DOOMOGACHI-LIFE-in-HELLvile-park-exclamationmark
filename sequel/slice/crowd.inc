/* The residents on the town's streets (town.h, town_life.inc): who they
 * are, which of them are drawn, and their poses. Included by game.c.
 *
 * Anti-flicker rules (docs/sequel/OPEN_WORLD.md 7.2, crowd_pick.h):
 *  - the draw cap is crowd_pick.h's per port (GBA 6, PS1 10, Dreamcast 16
 *    but 8 atlas cells, PS2 16); the farthest drop first;
 *  - hysteresis and id tie-breaks (hoof_crowd_pick): two walkers at nearly
 *    the same distance never swap in and out on alternate frames;
 *  - a walker is drawn only once a pose of its own is ready (never a blank
 *    or another resident's), so nobody blinks in and out;
 *  - at most CROWD_PAINTS poses are painted (decoded on the GBA) a frame,
 *    nearest first;
 *  - the draw order is back to front by y, ties by id, every frame.
 * Poses are the original game's chibi bodies painted from the citizens'
 * own roster looks (the GBA decodes the cartridge's premade poses), in a
 * small fixed cache. */
#include "doomo/roster.h"
#include "doomo/resident_acc.h"
#include "park_light.h"
#include "crowd_pick.h"

#if defined(DOOMO_PLATFORM_GBA)
enum { CROWD_DRAW = 6, CROWD_SLOTS = 8, CROWD_PAINTS = 2, CROWD_FAR = 470 };
#elif defined(DOOMO_PLATFORM_DC)
enum { CROWD_DRAW = 8, CROWD_SLOTS = 28, CROWD_PAINTS = 1, CROWD_FAR = 760 };   /* field3d's 8 atlas cells */
#elif defined(DOOMO_PLATFORM_PS1) || defined(HOOF_PS1_SOFT_FILL)   /* the Hoof PS1 disc defines only the latter */
enum { CROWD_DRAW = 10, CROWD_SLOTS = 32, CROWD_PAINTS = 1, CROWD_FAR = 620 };
#else
enum { CROWD_DRAW = 16, CROWD_SLOTS = 48, CROWD_PAINTS = 2, CROWD_FAR = 860 };
#endif
typedef char crowd_cap_fits[(int)CROWD_DRAW <= (int)HOOF_CROWD_DRAWN && CROWD_DRAW <= HOOF_CROWD_CAP ? 1 : -1];

static struct {
    uint16_t id;          /* roster id + 1, 0 empty */
    uint8_t dir, frame, evening;
    uint32_t used;        /* the frame it was last asked for */
    DoomoImage image;
} crowd_slot[CROWD_SLOTS];
/* The pose pixels and the walkers' last places: on the GBA (EWRAM is
 * full) they live in the core's shared scene scratch (scene.h), claimed by
 * the field and rebuilt (cheaply: the poses decode from ROM) whenever
 * another scene took it; elsewhere a static block. */
typedef struct {
    uint8_t pixels[CROWD_SLOTS][BODYSPR_W * BODYSPR_H];
    HoofWalker seen[HOOF_LIFE_WALKERS];
    int16_t last_range[HOOF_LIFE_WALKERS];
    uint8_t walker_route[HOOF_LIFE_WALKERS];
    uint8_t fit[BODYSPR_W * BODYSPR_H];          /* park_view.c's shrink scratch (hoof_crowd_fit) */
} CrowdMem;
static CrowdMem *crowd_mem;
#define crowd_pixels (crowd_mem->pixels)
static void crowd_lost(void);
#if defined(DOOMO_PLATFORM_GBA)
#include "doomo/scene.h"
typedef char crowd_mem_fits[sizeof(CrowdMem) <= DOOMO_SCENE_SCRATCH / 2 ? 1 : -1];
enum { CROWD_TAG = ('H' << 24) | ('C' << 16) | ('R' << 8) | 'W' };
static void crowd_memory(void)
{
    if (crowd_mem && scene_scratch_mine(CROWD_TAG)) return;
    crowd_mem = (CrowdMem *)scene_scratch(CROWD_TAG, sizeof(CrowdMem));
    crowd_lost();
}
#else
static void crowd_memory(void)
{
    static CrowdMem mem;
    if (!crowd_mem) { crowd_mem = &mem; crowd_lost(); }
}
#endif
static HoofCrowdPick crowd_keep;
/* The GBA's cap follows the frame time: a field frame whose work passed
 * 29.5 ms lowers it by one (the farthest walker goes), and a second of
 * frames under 25 ms raises it again; never more than one change in
 * half a second, so nobody blinks in and out. */
static unsigned crowd_cap = CROWD_DRAW;
#ifdef DOOMO_PLATFORM_GBA
static unsigned crowd_calm, crowd_hold;
static void crowd_frame_time(uint32_t cycles)
{
    enum { HEAVY = 494000, LIGHT = 420000 };   /* 29.5 ms, 25 ms of 16.78 MHz */
    if (crowd_hold) { --crowd_hold; return; }
    if (cycles > HEAVY && crowd_cap > 2) { --crowd_cap; crowd_calm = 0; crowd_hold = 15; }
    else if (cycles < LIGHT) {
        if (++crowd_calm >= 30 && crowd_cap < CROWD_DRAW) { ++crowd_cap; crowd_calm = 0; crowd_hold = 15; }
    } else crowd_calm = 0;
}
#endif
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
    int reach = depth - depth / 8 + 64;               /* the lens's half width, and a margin */
    if (dx < -reach || dx > reach) return -1;
    return depth + (dx < 0 ? -dx : dx) / 2;
}

/* Fill hoof_crowd for this frame's view from the walker at (x, y). */
static uint32_t crowd_last_seen[HOOF_LIFE_MASK_WORDS];
/* The scratch was taken (or is new): no pose and no last place is kept. */
static void crowd_lost(void)
{
    for (int s = 0; s < CROWD_SLOTS; ++s) crowd_slot[s].id = 0;
    for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i) crowd_mem->walker_route[i] = (uint8_t)hoof_life_walker_route(i);
#ifdef DOOMO_PLATFORM_GBA
    hoof_crowd_fit = crowd_mem->fit;
#endif
    crowd_job = -1;
    memset(crowd_last_seen, 0, sizeof crowd_last_seen);
}

static void crowd_prepare(int x, int y, int evening)
{
#ifdef DOOMO_PLATFORM_GBA
    /* The GBA works the crowd out on every other frame (its steps at
     * 15 Hz) and draws the same list in between: the town's frames with
     * the terrain's hills have no room for it every frame. A scratch taken
     * meanwhile empties the list. */
    static unsigned half;
    if ((++half & 1u) && crowd_mem && scene_scratch_mine(CROWD_TAG)) return;
#endif
    crowd_memory();
    crowd_cast();
    ++crowd_frame;
    hoof_crowd_count = 0;
    /* The routes that meet the view's box (again only when the walker
     * crosses into another cell), then the walkers out on them. */
    const uint8_t *walker_route = crowd_mem->walker_route;
    static int box_c = -1, box_r = -1, box_free = -1;
    static uint32_t near[2];   /* routes in view, as bits (two words: no 64-bit shifts on the GBA) */
    int all_round = hoof_camera_free;
    if (x / 64 != box_c || y / 64 != box_r || all_round != box_free) {
        box_c = x / 64; box_r = y / 64; box_free = all_round;
        near[0] = near[1] = 0;
        for (unsigned r = 0; r < hoof_life_route_count() && r < 64; ++r)
            if (hoof_life_route_meets(r, x - CROWD_FAR - 128, y - CROWD_FAR - 96,
                                      x + CROWD_FAR + 128, all_round ? y + CROWD_FAR + 96 : y + 96)) near[r >> 5] |= 1u << (r & 31);
    }
    uint32_t out[HOOF_LIFE_MASK_WORDS];
    hoof_life_out_mask(out);
    /* The GBA moves walkers beyond 300 units every other frame (half a
     * pixel a tick there); the near ones every frame. */
    HoofWalker *seen = crowd_mem->seen;
    int16_t *last_range = crowd_mem->last_range;
#ifdef DOOMO_PLATFORM_GBA
    int stagger = crowd_frame & 1u;
#else
    int stagger = 0;
#endif
    uint32_t was[HOOF_LIFE_MASK_WORDS];
    memcpy(was, crowd_last_seen, sizeof was);
    memset(crowd_last_seen, 0, sizeof crowd_last_seen);
    HoofCrowdCand cand[HOOF_LIFE_WALKERS];
    int n = 0;
    for (unsigned i = 0; i < HOOF_LIFE_WALKERS; ++i) {
        int had = (was[i >> 5] >> (i & 31)) & 1u;
        if (!(out[i >> 5] >> (i & 31) & 1u) || !(near[walker_route[i] >> 5] >> (walker_route[i] & 31) & 1u)) continue;
        if (!(stagger && had && last_range[i] > 300) && !hoof_life_walker_out(i, &seen[i])) continue;
        crowd_last_seen[i >> 5] |= 1u << (i & 31);
        int range = crowd_range(&seen[i], x, y);
        last_range[i] = (int16_t)(range < 0 ? 9999 : range);
        if (range < 0) continue;
        cand[n++] = (HoofCrowdCand){(int16_t)i, seen[i].x, seen[i].y};
    }
    /* crowd_pick.h: nearest the lens first, with hysteresis, back to front. */
    uint8_t order[HOOF_CROWD_CAP];
    int lens_y = all_round ? y : y + 176;
    int m = hoof_crowd_pick(&crowd_keep, cand, n, x, lens_y, (int)crowd_cap, HOOF_CROWD_STAY, order);
    /* Poses: the nearest (the end of the list) get the paint budget first. */
    const DoomoImage *pose[HOOF_CROWD_CAP];
    uint8_t flip[HOOF_CROWD_CAP];
    if (m > HOOF_CROWD_DRAWN) m = HOOF_CROWD_DRAWN;
    int paints = CROWD_PAINTS, quarter = hoof_camera_quarter(hoof_camera.yaw);
    static const uint8_t heading[4] = {2, 3, 1, 0};  /* pose dir 0 S, 1 W, 2 E, 3 N -> N E S W */
    for (int k = m - 1; k >= 0; --k) {
        const HoofWalker *w = &seen[cand[order[k]].id];
        int id = hoof_life_cast[w->slot];
        int shown = walk_facing[(heading[w->dir] - quarter) & 3];
        flip[k] = (uint8_t)(shown == 2);
        pose[k] = crowd_pose(id, flip[k] ? 1 : shown, w->phase, evening, &paints);
        if (!pose[k]) pose[k] = crowd_any_pose(id, evening);
    }
    for (int k = 0; k < m && hoof_crowd_count < HOOF_CROWD_DRAWN; ++k) {
        const HoofWalker *w = &seen[cand[order[k]].id];
        if (!pose[k]) continue;
        hoof_crowd[hoof_crowd_count++] = (HoofCrowdFigure){w->x, w->y, pose[k], flip[k], w->kid, w->slot};
    }
}
