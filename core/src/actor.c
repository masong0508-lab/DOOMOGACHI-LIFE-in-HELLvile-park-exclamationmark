/* actor.c - everything that lives in a combat map except the player
 * (owner: action): demons and their AI, projectiles, effects, gibs,
 * pickups and props, plus the world queries the shooter uses (fits,
 * line of sight, ray traces) and the damage / death / gore rules.
 *
 * Demon AI (per type, see combat_demon_info):
 *   CHASER    walks at you, claws in melee
 *   SKIRMISH  approaches while strafing left/right, shoots often
 *   FLYER     hovers at eye height (uses z), circles, ranged volleys
 *   CHARGER   sprints and lunges (hellhound pups)
 *   DIVER     flies high and dive-bombs (gargoyles)
 *   SNIPER    keeps its distance, flanks, fires bursts (cyber piggy)
 *   TANK      slow, heavy melee + lobbed globs
 *   BOSS      Lord Vapula, three phases
 * Everyone: wakes on sight / noise, pain chance, infighting (a demon hurt
 * by another demon's shot turns on it), charm (fights for you), freeze /
 * dazzle (slowed, can't attack), burning, death with CUTE or BRUTAL gore.
 * AI thinks are staggered so the per-tick cost stays bounded.
 */
#include "combat_int.h"

DoomoActor doomo_actors[ACTOR_MAX];

static uint8_t  ai_move[ACTOR_MAX];     /* ticks to commit to an obstacle detour */
static int16_t  ai_dir[ACTOR_MAX];      /* detour heading (angle)                */
static uint8_t  ai_flash[ACTOR_MAX];    /* hit flash ticks                     */
static uint8_t  ai_los[ACTOR_MAX];      /* cached line of sight to the target  */
static int16_t  corpse_count;
static uint16_t actor_end;       /* one past the highest possibly used slot */

/* Demons, projectiles, effects and gibs have a turn in every tick: a bit for each such slot (one that has been freed
 * since is dropped when its turn comes). Pickups and props only show the next picture of their animation, and most of
 * a level's slots are theirs: one clock serves them all, theirs is a->anim + still_clock (actor_image). */
static uint32_t actor_turns[(ACTOR_MAX + 31) / 32];
static uint16_t still_clock;
static uint8_t  turn_slot = ACTOR_MAX;  /* whose turn it is in actors_tick, or ACTOR_MAX */
DOOMO_STATIC_ASSERT(ACTOR_MAX <= 255, turn_slot_fits_byte);
#ifdef DOOMO_HITCHECK
unsigned actor_still_hits, actor_still_bad;  /* clocks compared with a walk over all slots; the ones that differ */
static uint16_t still_anim[ACTOR_MAX];
#endif

static void actor_has_turns(int slot) { actor_turns[slot >> 5] |= 1u << (slot & 31); }

/* what a pickup or a prop starts from: one dropped during a tick, in a slot after the one whose turn it is, has still
 * its own first tick to come in it */
static void actor_stands_still(int slot, int anim)
{
    doomo_actors[slot].anim = (uint16_t)(anim - still_clock + (slot > turn_slot));
#ifdef DOOMO_HITCHECK
    still_anim[slot] = (uint16_t)anim;
#endif
}

/* Low-bit index via a multiply on ARM7TDMI, which has no CLZ. */
static const uint8_t bit_index[32] = {
     0, 1,28, 2,29,14,24, 3,30,22,20,15,25,17, 4, 8,
    31,27,13,23,21,19,16, 7,26,12,18, 6,11, 5,10, 9
};
#define LOW_BIT_INDEX(low) bit_index[((low) * 0x077CB531u) >> 27]

#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
/* One bit per solid or shootable body in each of its X and Y stripes.
 * Intersect the candidate sets, then run the exact body and height
 * checks in original slot order. */
#include "actor_stripes.h"
DOOMO_STATIC_ASSERT(ACTOR_MAX < 256, stripe_radius_counts_fit);
static ActorStripes solid_index;
static uint8_t solid_dirty = 1;
#ifdef DOOMO_HITCHECK
static unsigned solid_rebuild_count;
unsigned actor_solid_rebuilds(void) { return solid_rebuild_count; }
#endif

/* A walker standing still on a floor that cannot move (idle, dormant or dead) finds the same floor every tick.
 * rest_at[] remembers the whole-unit spot it was found at (13 bits each) under the map version (6 bits, never 0),
 * rest_floor[] that floor: demon_rests() skips the search while both still hold. */
static uint32_t rest_at[ACTOR_MAX];
static int16_t rest_floor[ACTOR_MAX];
static uint8_t rest_version = 1;
#ifdef DOOMO_HITCHECK
unsigned actor_rest_hits, actor_rest_bad;    /* shortcuts taken; the ones demon_think disagreed with */
static void demon_think(int idx);
#endif

/* map.h MAP_CELLS_CHANGED: a live cell's floor, wall or flags may be different now */
void actor_floors_changed(void)
{
    if (++rest_version < 64) return;
    rest_version = 1;
    memset(rest_at, 0, sizeof(rest_at));
}

#define REST_KEY(px, py) ((uint32_t)(px) | (uint32_t)(py) << 13 | (uint32_t)rest_version << 26)

static void solid_refresh(unsigned i)
{
    const DoomoActor *a = &doomo_actors[i];
    if (solid_dirty) return; /* one lazy rebuild at level entry */
    if ((a->flags & AF_USED) && (a->flags & (AF_SOLID | AF_SHOOTABLE)))
        actor_stripes_set(&solid_index, i, FIX2INT(a->x), FIX2INT(a->y), a->radius);
    else
        actor_stripes_remove(&solid_index, i);
}

void actor_solid_bounds_changed(const DoomoActor *a)
{
    /* External boss moves and radius changes identify their live slot. */
    rest_at[a - doomo_actors] = 0;
    solid_refresh((unsigned)(a - doomo_actors));
}

static void solid_rebuild(void)
{
    unsigned i;
#ifdef DOOMO_HITCHECK
    ++solid_rebuild_count;
#endif
    actor_stripes_reset(&solid_index);
    solid_dirty = 0;
    for (i = 0; i < actor_end; ++i) solid_refresh(i);
}

int actor_solid_candidates(uint8_t *near, fix16 x, fix16 y, int radius, int omit)
{
    int wx = FIX2INT(x), wy = FIX2INT(y), xlo, xhi, ylo, yhi, word, n = 0;
    if (solid_dirty) solid_rebuild();
    radius += (int)solid_index.largest;
    xlo = actor_stripe_coord(wx - radius);
    xhi = actor_stripe_coord(wx + radius);
    ylo = actor_stripe_coord(wy - radius);
    yhi = actor_stripe_coord(wy + radius);
    /* Only words containing a possibly live actor can contribute.
     * Cleared slots above actor_end are ignored by every exact caller. */
    for (word = 0; word < (actor_end + 31) / 32; word++) {
        int lane;
        uint32_t bits = solid_index.bits[0][xlo][word];
        uint32_t ybits;
        for (lane = xlo + 1; lane <= xhi; lane++) bits |= solid_index.bits[0][lane][word];
        if (!bits) continue;
        ybits = solid_index.bits[1][ylo][word];
        for (lane = ylo + 1; lane <= yhi; lane++) ybits |= solid_index.bits[1][lane][word];
        bits &= ybits;
        if ((omit >> 5) == word) bits &= ~(1u << (omit & 31));
        while (bits) {
            uint32_t low = bits & (0u - bits);
            near[n++] = (uint8_t)(word * 32 + LOW_BIT_INDEX(low));
            bits ^= low;
        }
    }
    return n;
}
#endif

#define GRAVITY_FX   ((fix16)75366)          /* 1.15 world units / tick^2 */

int actor_slot_limit(void) { return actor_end; }

/* ---- tables --------------------------------------------------------------- */
const DemonInfo combat_demon_info[THING_LORD_VAPULA - THING_IMPLING + 1] = {
    /* name, blurb, spr, hp, r, h, scale, speed, ai, pain, mdmg, mrange, pk, sdmg, sspd, scool, burst, mass, score, sight */
    /* The three compact town sprites retain their established combat world
     * size here. Their smaller source canvas must not leave a hit region
     * above/beside the visible fighter or change doorway collision rules. */
    { "Impling", "A plush little devil who throws hot fireballs and hugs with claws.",
      SPR_IMPLING, 60, 16, 50, 388, 24, AI_SKIRMISH, 200, 9, 56, PK_FIREBALL, 10, 14, 45, 1, 50, 10, 20 },
    { "Vape Wraith", "A ghost made of Brimstone Blast flavour. Floats, spits vape bolts.",
      SPR_VAPE_WRAITH, 110, 18, 56, 402, 32, AI_FLYER, 140, 12, 56, PK_VAPE_BOLT, 10, 16, 50, 3, 40, 25, 22 },
    { "Puff Demon", "A floating cyclops puffball. Slow, sturdy, bites hard.",
      SPR_PUFF_DEMON, 200, 26, 50, 420, 19, AI_FLYER, 128, 15, 64, PK_VAPE_BOLT, 16, 13, 55, 1, 120, 40, 22 },
    { "Hellhound Pup", "Too fast, too floofy. Sprints and lunges.",
      SPR_HELLHOUND_PUP, 100, 18, 44, 300, 44, AI_CHARGER, 180, 12, 56, PK_NONE, 0, 0, 40, 1, 90, 20, 20 },
    { "Bone Jester", "Juggles homing orbs and dodges like it rehearsed.",
      SPR_BONE_JESTER, 180, 16, 64, 310, 32, AI_SKIRMISH, 100, 20, 60, PK_ORB, 18, 12, 60, 1, 100, 50, 24 },
    { "Slime Belcher", "Burps arcing slime globs. Squishy, smelly, persistent.",
      SPR_SLIME_BELCHER, 150, 20, 50, 310, 16, AI_TANK, 120, 12, 60, PK_SLIME, 20, 13, 50, 1, 140, 35, 18 },
    { "Gargoyle", "A stone bat that wakes up grumpy and dives from above.",
      SPR_GARGOYLE, 140, 20, 56, 330, 40, AI_DIVER, 140, 18, 60, PK_NONE, 0, 0, 50, 1, 100, 40, 24 },
    { "Cyber Piggy", "Oink with an arm cannon. Keeps its distance, fires bursts.",
      SPR_CYBER_PIGGY, 220, 20, 58, 330, 20, AI_SNIPER, 90, 15, 60, PK_FIREBALL, 10, 16, 70, 4, 160, 60, 28 },
    { "Brute", "A wall of angry muscle. Punches, throws acid, never skips leg day.",
      SPR_BRUTE, 400, 24, 88, 384, 24, AI_TANK, 50, 35, 72, PK_SLIME, 25, 15, 60, 1, 250, 100, 24 },
    { "Cloud Spider", "Eight legs, one fluffy cloud. Scuttles and sprays vape.",
      SPR_CLOUD_SPIDER, 250, 26, 46, 330, 28, AI_SKIRMISH, 80, 15, 64, PK_VAPE_BOLT, 8, 18, 40, 5, 180, 80, 24 },
    { "Lord Vapula", "Duke of the Ninth Cloud. Three phases of vapour and spite.",
      SPR_LORD_VAPULA, 3000, 36, 130, 460, 20, AI_BOSS, 20, 40, 96, PK_VAPE_BOLT, 15, 15, 30, 3, 255, 250, 40 },
};

const ProjInfo combat_proj_info[PK_COUNT] = {
    /* spr, scale, gravity x16, radius, bounces, fullbright, impact, trail */
    { SPR_SPARKLE, 256, 0, 4, 0, 1, SPR_PUFF, 0 },                 /* NONE */
    { SPR_FIREBALL, 320, 0, 8, 0, 1, SPR_EXPLOSION, 0 },           /* FIREBALL */
    { SPR_VAPE_BOLT, 300, 0, 8, 0, 1, SPR_PUFF, 0 },               /* VAPE_BOLT */
    { SPR_VAPE_BOLT, 400, 0, 10, 0, 1, SPR_EXPLOSION, SPR_SPARKLE },/* ORB */
    { ART_BASE + ART_SLIME, 380, 12, 8, 0, 0, ART_BASE + ART_SPLAT_GREEN, 0 }, /* SLIME */
    { SPR_PLASMA, 280, 0, 8, 0, 1, SPR_SPARKLE, 0 },               /* PLASMA */
    { SPR_ROCKET, 300, 0, 8, 0, 1, SPR_EXPLOSION, SPR_PUFF },      /* ROCKET */
    { SPR_ROCKET, 220, 16, 6, 3, 1, SPR_EXPLOSION, 0 },            /* GRENADE */
    { ART_BASE + ART_NAIL, 300, 0, 4, 0, 0, SPR_SPARKLE, 0 },      /* NAIL */
    { ART_BASE + ART_DART, 300, 2, 4, 0, 0, SPR_SPARKLE, 0 },      /* ARROW */
    { SPR_BUBBLE, 420, 0, 10, 0, 0, SPR_HOLY_SPLASH, 0 },          /* BUBBLE */
    { ART_BASE + ART_PLUSH, 380, 14, 8, 3, 0, SPR_STUFFING, 0 },   /* PLUSH */
    { SPR_HEARTS, 160, 0, 8, 0, 1, SPR_HEARTS, 0 },                /* HEART */
    { SPR_GLITTER_SHOT, 220, 0, 8, 0, 1, SPR_SPARKLE, 0 },         /* GLITTER */
    { ART_BASE + ART_WATER, 300, 4, 6, 0, 0, SPR_HOLY_SPLASH, 0 }, /* WATER */
    { ART_BASE + ART_STICKER, 300, 0, 6, 0, 0, SPR_CONFETTI, 0 },  /* STICKER */
    { ART_BASE + ART_YARN, 340, 2, 8, 0, 0, SPR_STUFFING, 0 },     /* YARN */
    { ART_BASE + ART_SAW, 380, 0, 8, 3, 0, SPR_SPARKLE, 0 },       /* SAW */
    { SPR_FIREBALL, 220, 0, 10, 0, 1, SPR_PUFF, 0 },               /* FLAME */
    { SPR_PLASMA, 900, 0, 16, 0, 1, SPR_EXPLOSION, SPR_SPARKLE },  /* BFG */
    { SPR_CANDY, 220, 0, 6, 0, 0, SPR_SPARKLE, 0 },                /* CANDY */
    { ART_BASE + ART_WATER, 340, 6, 8, 0, 1, SPR_HOLY_SPLASH, 0 }, /* HOLY */
    { SPR_CONFETTI, 160, 0, 8, 0, 1, SPR_CONFETTI, 0 },            /* CONFETTI */
    { ART_BASE + ART_ICE, 300, 0, 6, 0, 1, SPR_SPARKLE, 0 },       /* ICE */
};

/* ---- world queries ----------------------------------------------------------- */
int cw_floor(int cx, int cy) { return map_floor_z(&doomo_map, cx, cy); }

int cw_ceil(int cx, int cy)
{
    const DoomoCell *c = map_cell_safe(&doomo_map, cx, cy);
    if (c->ceil_tex == DOOMO_TEX_SKY && !c->wall) return SKY_CEIL;
    return map_ceil_z(&doomo_map, cx, cy);
}

int cw_solid(int cx, int cy) { return map_cell_safe(&doomo_map, cx, cy)->wall != 0; }

/* Callers that already looked up a cell can read its static heights
 * directly. Animated doors and lifts still use their exact mover height. */
static inline int cell_floor(const DoomoCell *cell, int cx, int cy)
{
    if (cell->flags & CELL_LIFT) return cw_floor(cx, cy);
    return cell->floor_h * DOOMO_HEIGHT_STEP;
}

static inline int cell_ceil(const DoomoCell *cell, int cx, int cy)
{
    if (cell->ceil_tex == DOOMO_TEX_SKY && !cell->wall) return SKY_CEIL;
    if (cell->flags & CELL_DOOR) return map_ceil_z(&doomo_map, cx, cy);
    return cell->ceil_h * DOOMO_HEIGHT_STEP;
}

/* Gravity-only counterpart to cw_fits. Its former caller used
 * z=30000, step=30000, h=0, and discarded fit and ceiling. All cell
 * floors (including moving lifts) are far below that step limit.
 * Keep the center floor on any wall/out-of-map rejection, just as
 * cw_fits left its output untouched. No headroom or door-ceiling
 * queries are needed to determine support height.
 * Called only with a nonnegative footprint and at a tile boundary. */
static int walker_support_floor(int px, int py, int radius, int center_floor)
{
    const DoomoMap *map = &doomo_map;
    unsigned x0 = (unsigned)(px - radius) / CELLU;
    unsigned x1 = (unsigned)(px + radius) / CELLU;
    unsigned y0 = (unsigned)(py - radius) / CELLU;
    unsigned y1 = (unsigned)(py + radius) / CELLU;
    unsigned cx, cy;
    int maxf = -30000;
    if (x1 >= (unsigned)map->w || y1 >= (unsigned)map->h) return center_floor;
    for (cy = y0; cy <= y1; cy++) {
        const DoomoCell *cell = &map->cells[cy * map->w + x0];
        for (cx = x0; cx <= x1; cx++, cell++) {
            int f;
            if (cell->wall) return center_floor;
            f = cell_floor(cell, (int)cx, (int)cy);
            if (f > maxf) maxf = f;
        }
    }
    return maxf;
}

/* The checked footprint is shared by the ordinary fit query and the
 * one-walk retry cache. Keep wall, mover, floor and headroom semantics
 * in one body, including the caller-visible floor/ceiling outputs. */
static inline int cw_fit_tiles(int x0, int x1, int y0, int y1,
                               int z, int h, int step, int *fl, int *ce)
{
    int cx, cy, maxf = -30000, minc = SKY_CEIL, limit = z + step;
    const DoomoMap *map = &doomo_map;
    /* Most standing/walking actors fit inside one 64-unit tile.
     * Avoid loop setup, repeated min/max and per-cell branch work
     * for that common case. Dynamic doors/lifts use the same live
     * cell_floor/cell_ceil helpers as the general footprint scan. */
    if (x0 == x1 && y0 == y1) {
        const DoomoCell *cell = &map->cells[y0 * map->w + x0];
        int f, c;
        if (cell->wall) return 0;
        f = cell_floor(cell, x0, y0);
        if (f > limit) return 0;
        c = cell_ceil(cell, x0, y0);
        if (fl) *fl = f;
        if (ce) *ce = c;
        return c - DOOMO_MAX(f, z) >= h;
    }
    for (cy = y0; cy <= y1; cy++) {
        const DoomoCell *cell = &map->cells[cy * map->w + x0];
        for (cx = x0; cx <= x1; cx++, cell++) {
            int f, c;
            if (cell->wall) return 0;
            f = cell_floor(cell, cx, cy);
            if (f > limit) return 0;
            c = cell_ceil(cell, cx, cy);
            if (f > maxf) maxf = f;
            if (c < minc) minc = c;
        }
    }
    if (fl) *fl = maxf;
    if (ce) *ce = minc;
    return minc - DOOMO_MAX(maxf, z) >= h;
}

int cw_fits(fix16 x, fix16 y, int r, int z, int h, int step, int *fl, int *ce)
{
    int x0, x1, y0, y1, px, py;
    const DoomoMap *map = &doomo_map;
    /* Radii are nonnegative. Reject low edges before unsigned shifts. */
    if (x < INT2FIX(r) || y < INT2FIX(r)) return 0;
    px = FIX2INT(x); py = FIX2INT(y);
    x0 = (unsigned)(px - r) / CELLU; x1 = (unsigned)(px + r) / CELLU;
    y0 = (unsigned)(py - r) / CELLU; y1 = (unsigned)(py + r) / CELLU;
    if (x1 >= map->w || y1 >= map->h) return 0;
    return cw_fit_tiles(x0, x1, y0, y1, z, h, step, fl, ce);
}

#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
DOOMO_STATIC_ASSERT(DOOMO_MAP_MAX_W <= 64 && DOOMO_MAP_MAX_H <= 64,
                    walk_fit_key_span);

/* Cache only during one demon_walk. Failed probes change neither the
 * actor's altitude nor map geometry. The caller discards this cache on
 * success or return; no reused state across actors, ticks, or movers.
 * A failed probe's output is deliberately unused by movement. */
int actor_walk_fits(ActorWalkFit *cache, fix16 x, fix16 y, int r,
                    int z, int h, int step, int *fl)
{
    int x0, x1, y0, y1, px, py, slot, fit, floor = 0;
    uint32_t key;
    const DoomoMap *map = &doomo_map;
    if (x < INT2FIX(r) || y < INT2FIX(r)) return 0;
    px = FIX2INT(x); py = FIX2INT(y);
    x0 = (unsigned)(px - r) / CELLU; x1 = (unsigned)(px + r) / CELLU;
    y0 = (unsigned)(py - r) / CELLU; y1 = (unsigned)(py + r) / CELLU;
    if (x1 >= map->w || y1 >= map->h) return 0;
    if (!cache) return cw_fit_tiles(x0, x1, y0, y1, z, h, step, fl, NULL);
    key = 1u + ((uint32_t)x0 | ((uint32_t)x1 << 6) |
                ((uint32_t)y0 << 12) | ((uint32_t)y1 << 18));
    if (cache->key[0] == key) slot = 0;
    else if (cache->key[1] == key) slot = 1;
    else {
        slot = cache->next;
        cache->next ^= 1u;
        fit = cw_fit_tiles(x0, x1, y0, y1, z, h, step, &floor, NULL);
        cache->key[slot] = key;
        cache->fits[slot] = (uint8_t)fit;
        cache->floor[slot] = floor;
    }
    if (cache->fits[slot] && fl) *fl = cache->floor[slot];
    return cache->fits[slot];
}
#endif

/* Exact bounded DDA for the GBA. The native hit-check build also
 * compiles both variants so real-map tests can compare them. */
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
#define TRACE_LINKAGE static
#define TRACE_NAME cw_trace_bounded
#define TRACE_NARROW 1

#define TRACE_AXIS_CAP 0x7fffffffu
DOOMO_STATIC_ASSERT(CELLU == 64, trace_axis_span);

#if defined(DOOMO_PLATFORM_GBA) && defined(__arm__)
/* Call the resident signed long-divide helper explicitly. The positive
 * operands also fit its optimized 64-by-32 path; avoid a compiler
 * silently selecting the generic unsigned libgcc implementation. */
extern int64_t trace_pos_div64(int64_t n, int64_t d) __asm__("__aeabi_ldivmod");
#else
static int64_t trace_pos_div64(int64_t n, int64_t d) { return n / d; }
#endif

static uint32_t trace_cap(int64_t n)
{
    return n >= TRACE_AXIS_CAP ? TRACE_AXIS_CAP : (uint32_t)n;
}

static void trace_axis32(int32_t origin, int32_t direction, uint32_t *delta, uint32_t *side)
{
    const uint32_t span = (uint32_t)CELLU << 16;
    const uint32_t a = direction < 0 ? 0u - (uint32_t)direction : (uint32_t)direction;
    uint32_t f = (uint32_t)origin & (span - 1u);
    uint32_t q, s;
    if (direction >= 0) f = span - f;
    if (!a) { *delta = *side = TRACE_AXIS_CAP; return; }
    if (a <= 128u) {
        *delta = TRACE_AXIS_CAP;
        *side = trace_cap(trace_pos_div64((int64_t)f << 16, a));
        return;
    }
    /* q = floor((span << 16)/a). Since 0 <= f <= span,
     * floor(f*q/span) underestimates floor((f << 16)/a) by at most
     * one. Correct that one exactly: one division instead of two. */
    q = (uint32_t)trace_pos_div64((int64_t)CELLU << 32, a);
    /* Exact cell-edge origins need neither wide multiplication.
     * At f=0 the side distance is zero; at f=span it is delta. */
    if (!f) s = 0;
    else if (f == span) s = q;
    else {
        s = (uint32_t)(((uint64_t)f * q) >> 22);
        if ((uint64_t)(s + 1u) * a <= ((uint64_t)f << 16)) ++s;
    }
    *delta = q;
    *side = s;
}

#include "actor_trace.inc"
#undef TRACE_LINKAGE
#undef TRACE_NAME
#undef TRACE_NARROW
#undef TRACE_AXIS_CAP

/* Saturation proof: a selected axis is stepped only when dnext < maxd,
 * with maxd <= INT32_MAX. Every delta is <= INT32_MAX; one addition
 * therefore fits uint32_t. Anything truncated to INT32_MAX cannot be
 * visited before the limit. Plane hits at or beyond the cutoff still
 * clamp to maxd, so the result and all visited cells are unchanged. */
#if defined(DOOMO_HITCHECK)
#define TRACE_LINKAGE
#else
#define TRACE_LINKAGE static
#endif
#define TRACE_NAME cw_trace_reference
#define TRACE_NARROW 0
#include "actor_trace.inc"
#undef TRACE_LINKAGE
#undef TRACE_NAME
#undef TRACE_NARROW

fix16 cw_trace(fix16 x0, fix16 y0, fix16 z0, fix16 dx, fix16 dy, fix16 slope,
               fix16 maxd, fix16 *hx, fix16 *hy, fix16 *hz)
{
    if (x0 >= 0 && y0 >= 0 && maxd >= 0)
        return cw_trace_bounded(x0, y0, z0, dx, dy, slope, maxd, hx, hy, hz);
    return cw_trace_reference(x0, y0, z0, dx, dy, slope, maxd, hx, hy, hz);
}
#else
/* Other production ports retain one wide implementation, not two
 * copies or a new target-specific dependency. */
#define TRACE_LINKAGE
#define TRACE_NAME cw_trace
#define TRACE_NARROW 0
#include "actor_trace.inc"
#undef TRACE_LINKAGE
#undef TRACE_NAME
#undef TRACE_NARROW
#endif

/* Reuse the GBA's existing resident two-square ARM routine for AI
 * range decisions as well as billboard sorting. No extra IWRAM or
 * approximation, and keep the unsigned sum (even at INT32_MIN). */
#if defined(DOOMO_PLATFORM_GBA) && defined(__arm__)
extern uint64_t gba_bb_sq(fix16 dx, fix16 dy);
#endif
static inline uint64_t actor_range_sq(fix16 dx, fix16 dy)
{
#if defined(DOOMO_PLATFORM_GBA) && defined(__arm__)
    return gba_bb_sq(dx, dy);
#else
    return (uint64_t)((int64_t)dx * dx) + (uint64_t)((int64_t)dy * dy);
#endif
}

/* The supplied distance is the same saturated floor root as fx_dist. */
static int cw_los_dist(fix16 x0, fix16 y0, int z0, fix16 ddx, fix16 ddy,
                       int z1, fix16 dist)
{
    fix16 d, dirx, diry, slope;
    if (dist < INT2FIX(4)) return 1;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    /* A short sight ray can bypass its three normalizing divides
     * and DDA when the entire padded endpoint box is clear. The
     * existing camera clearance helper rejects walls, movers, map
     * edges and floor/ceiling contacts, with a full unit of slack
     * for normalization and grid-crossing rounding. Bound the box
     * to two cells of ray length so a failed proof stays cheap.
     * Long, obstructed and dynamic rays retain the original trace. */
    if (dist <= INT2FIX(2 * CELLU) &&
        cw_camera_open_box(x0, y0, INT2FIX(z0),
                           x0 + ddx, y0 + ddy, INT2FIX(z1))) return 1;
#endif
    dirx = FIXDIV(ddx, dist);
    diry = FIXDIV(ddy, dist);
    slope = FIXDIV(INT2FIX(z1 - z0), dist);
    d = cw_trace(x0, y0, INT2FIX(z0), dirx, diry, slope, dist, NULL, NULL, NULL);
    return d >= dist - INT2FIX(2);
}

#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
/* A sample proves occlusion only inside a wall the DDA must enter.
 * Normalizing the ray truncates each component by less than 1/65536.
 * Before 6000 units this displaces either coordinate by < 0.1 units.
 * Rounding the first crossing and every subsequent DDA step advances
 * an axis by at most 160/65536 units of ray distance. One full world
 * unit inside both tile edges covers both errors and sample rounding.
 * The initial tile is special: cw_trace only checks walls on entry. */
static int sight_sample_wall(fix16 x, fix16 y, unsigned start_x, unsigned start_y)
{
    unsigned wx = (unsigned)x >> 16, wy = (unsigned)y >> 16;
    unsigned cx = wx / CELLU, cy = wy / CELLU;
    if (cx >= doomo_map.w || cy >= doomo_map.h ||
        (cx == start_x && cy == start_y)) return 0;
    if (((wx - 1u) & (CELLU - 1)) >= CELLU - 2 ||
        ((wy - 1u) & (CELLU - 1)) >= CELLU - 2)
        return 0;
    return doomo_map.cells[cy * doomo_map.w + cx].wall;
}

/* Called only for the same 16..6000 unit distance band as the old
 * squared-distance LOS path. Preserve the conservative wall probes. */
static inline int sight_blocked(fix16 x0, fix16 y0, fix16 ddx, fix16 ddy)
{
    unsigned sx, sy;
    fix16 mx, my, qx, qy;
    if (x0 < 0 || y0 < 0) return 0;
    sx = (unsigned)FIX2INT(x0) / CELLU;
    sy = (unsigned)FIX2INT(y0) / CELLU;
    mx = x0 + (ddx >> 1); my = y0 + (ddy >> 1);
    qx = ddx >> 2; qy = ddy >> 2;
    return sight_sample_wall(mx, my, sx, sy) ||
           sight_sample_wall(x0 + qx, y0 + qy, sx, sy) ||
           sight_sample_wall(mx + qx, my + qy, sx, sy);
}

static int cw_los_squared(fix16 x0, fix16 y0, int z0, fix16 ddx, fix16 ddy,
                          int z1, uint64_t square)
{
    uint32_t range_sq = (uint32_t)(square >> 32);
    /* Even the three-quarter sample is at least four units from the
     * target. A wall there precedes the two-unit LOS tolerance. */
    if (range_sq >= 16u * 16u && range_sq < 6000u * 6000u &&
        sight_blocked(x0, y0, ddx, ddy)) return 0;
    return cw_los_dist(x0, y0, z0, ddx, ddy, z1, fx_dist_from_sq(square));
}

/* Aim selection already computed the exact floored distance. Reuse it
 * for the LOS ray instead of repeating the squared sum and root.
 * For integer range boundaries, d >= 16 and d < 6000 are equivalent
 * to the squared tests above. Keep the same wall sample fast reject. */
int cw_los_known_distance(fix16 x0, fix16 y0, int z0,
                          fix16 x1, fix16 y1, int z1, fix16 d)
{
    fix16 dx = x1 - x0, dy = y1 - y0;
    if (d >= INT2FIX(16) && d < INT2FIX(6000) &&
        sight_blocked(x0, y0, dx, dy)) return 0;
    return cw_los_dist(x0, y0, z0, dx, dy, z1, d);
}

/* Strictly nearer visible candidate. Do not take a square root for an
 * out-of-range or wall-rejected actor, and never compute it twice.
 * The best floored distance is updated only for a visible winner. */
int cw_los_nearer(fix16 x0, fix16 y0, int z0,
                  fix16 x1, fix16 y1, int z1, fix16 *best)
{
    fix16 dx = x1 - x0, dy = y1 - y0, limit = *best, d;
    uint64_t square;
    uint32_t high;
    if (limit <= 0 || dx >= limit || dx <= -limit ||
        dy >= limit || dy <= -limit) return 0;
    square = actor_range_sq(dx, dy);
    if (square >= actor_range_sq(limit, 0)) return 0;
    high = (uint32_t)(square >> 32);
    if (high >= 16u * 16u && high < 6000u * 6000u &&
        sight_blocked(x0, y0, dx, dy)) return 0;
    d = fx_dist_from_sq(square);
    if (!cw_los_dist(x0, y0, z0, dx, dy, z1, d)) return 0;
    *best = d;
    return 1;
}
#endif

int cw_los(fix16 x0, fix16 y0, int z0, fix16 x1, fix16 y1, int z1)
{
    fix16 ddx = x1 - x0, ddy = y1 - y0;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    return cw_los_squared(x0, y0, z0, ddx, ddy, z1, actor_range_sq(ddx, ddy));
#else
    return cw_los_dist(x0, y0, z0, ddx, ddy, z1, fx_dist(ddx, ddy));
#endif
}

/* The player visits a contiguous list of slot ids in the same order as the
 * old full actor scan. Only spawns and removals move entries in the list. */
ActorPickups actor_pickups;
DOOMO_STATIC_ASSERT(ACTOR_MAX < 255, pickup_count_fits_byte);

static int pickup_position(int slot)
{
    int pos = actor_pickups.count;
    while (pos > 0 && actor_pickups.slots[pos - 1] >= slot) pos--;
    return pos;
}

void actor_remove_pickup(int slot)
{
    int pos = pickup_position(slot);
    if (pos < actor_pickups.count && actor_pickups.slots[pos] == slot) {
        actor_pickups.count--;
        memmove(&actor_pickups.slots[pos], &actor_pickups.slots[pos + 1], actor_pickups.count - pos);
    }
    doomo_actors[slot].flags = 0;
    doomo_actors[slot].frame = 0;
}

/* ---- allocation --------------------------------------------------------------- */
void actors_clear(void)
{
    memset(doomo_actors, 0, sizeof(doomo_actors));
    memset(ai_move, 0, sizeof(ai_move));
    memset(ai_flash, 0, sizeof(ai_flash));
    memset(ai_los, 0, sizeof(ai_los));
    corpse_count = 0;
    actor_end = 0;
    doomo_player.lock_target = -1;
    actor_pickups.count = 0;
    actor_pickups.clear = 0;
    memset(actor_turns, 0, sizeof(actor_turns));
#ifdef DOOMO_HITCHECK
    solid_rebuild_count = 0;
#endif
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    solid_dirty = 1;
    memset(rest_at, 0, sizeof(rest_at));
#endif
}

/* While a level is set up slots are only taken, so the next free one is
 * never below the last, and once the table is full it stays full: a big
 * map's 200 props would otherwise walk all the slots up to three times each. */
static uint8_t bulk_on, bulk_from, bulk_full;
void actor_bulk(int on)
{
    bulk_on = (uint8_t)on;
    bulk_from = bulk_full = 0;
}

int actor_alloc(int effect)
{
    int i, oldest = -1, oldest_t = -1;
    if (bulk_full) return -1;
    for (i = bulk_from; i < ACTOR_MAX; i++)
        if (!(doomo_actors[i].flags & AF_USED)) {
            /* A caller can retire a slot directly by clearing its flags. */
            if (doomo_actors[i].type >= THING_HEALTH_SMALL && doomo_actors[i].type <= THING_CANDY &&
                doomo_actors[i].frame) actor_remove_pickup(i);
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
            if (!solid_dirty) actor_stripes_remove(&solid_index, (unsigned)i);
#endif
            memset(&doomo_actors[i], 0, sizeof(DoomoActor));
            doomo_actors[i].flags = AF_USED;
            doomo_actors[i].target = NO_TARGET;
            actor_turns[i >> 5] &= ~(1u << (i & 31));
            ai_move[i] = 0;
            ai_flash[i] = 0;
            ai_los[i] = 0;
            if (doomo_player.lock_target == i) doomo_player.lock_target = -1;
            if (i == actor_end) actor_end++;
            if (bulk_on) bulk_from = (uint8_t)(i + 1);
            return i;
        }
    /* full: recycle the oldest effect / gib (never for important actors
     * unless the caller is one: then recycle an effect anyway) */
    for (i = 0; i < ACTOR_MAX; i++) {
        DoomoActor *a = &doomo_actors[i];
        if ((a->type == AK_EFFECT || a->type == AK_GIB) && a->timer > oldest_t) {
            oldest = i;
            oldest_t = a->timer;
        }
    }
    if (oldest < 0 && !effect) {
        /* last resort: the oldest corpse */
        for (i = 0; i < ACTOR_MAX; i++)
            if (doomo_actors[i].flags & AF_CORPSE) { oldest = i; corpse_count--; break; }
        if (oldest < 0) bulk_full = bulk_on;
    }
    if (oldest < 0) return -1;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    if (!solid_dirty) actor_stripes_remove(&solid_index, (unsigned)oldest);
#endif
    memset(&doomo_actors[oldest], 0, sizeof(DoomoActor));
    doomo_actors[oldest].flags = AF_USED;
    doomo_actors[oldest].target = NO_TARGET;
    actor_turns[oldest >> 5] &= ~(1u << (oldest & 31));
    ai_move[oldest] = 0;
    ai_flash[oldest] = 0;
    ai_los[oldest] = 0;
    if (doomo_player.lock_target == oldest) doomo_player.lock_target = -1;
    return oldest;
}

static int cell_center(int c) { return c * CELLU + CELLU / 2; }

int actor_fx(int spr, fix16 x, fix16 y, fix16 z, int speed_ticks)
{
    int i = actor_alloc(1);
    DoomoActor *a;
    if (i < 0) return -1;
    a = &doomo_actors[i];
    a->type = AK_EFFECT;
    actor_has_turns(i);
    a->spr = (uint8_t)spr;
    a->x = x; a->y = y; a->z = z;
    a->cooldown = (uint8_t)(speed_ticks > 0 ? speed_ticks : 3);
    a->hp = 0;
    return i;
}

int actor_gib(int spr, fix16 x, fix16 y, fix16 z, int vx, int vy, int vz)
{
    static uint8_t thin;
    int low = opt_get(OPT_EFFECTS) == 0, i;
    DoomoActor *a;
    if (low && (++thin & 1)) return -1;             /* Effects detail: Low = half the gibs */
    i = actor_alloc(1);
    if (i < 0) return -1;
    a = &doomo_actors[i];
    a->type = AK_GIB;
    actor_has_turns(i);
    a->spr = (uint8_t)spr;
    a->x = x; a->y = y; a->z = z;
    a->vx = vx; a->vy = vy; a->vz = vz;
    a->hp = low ? 120 : 240;                        /* lifetime ticks */
    a->strafe = (int8_t)(rng_range(&doomo_rng, 4));
    return i;
}

static int difficulty_skip(int tflags)
{
    int d = combat_difficulty();
    if ((tflags & THF_NOT_EASY) && d == DIFF_PLUSHIE) return 1;
    if ((tflags & THF_HARD) && d < DIFF_NIGHTMARE) return 1;
    return 0;
}

int actor_spawn_demon(int type, fix16 x, fix16 y, int appear, int tflags, int arg)
{
    const DemonInfo *di;
    DoomoActor *a;
    int i, fl;
    if (!IS_DEMON(type)) return -1;
    i = actor_alloc(0);
    if (i < 0) return -1;
    di = DEMON(type);
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    rest_at[i] = 0;
#endif
    a = &doomo_actors[i];
    a->type = (uint8_t)type;
    actor_has_turns(i);
    a->x = x; a->y = y;
    fl = cw_floor(FIX2INT(x) / CELLU, FIX2INT(y) / CELLU);
    a->z = INT2FIX(fl);
    if (di->ai == AI_FLYER || di->ai == AI_DIVER || di->ai == AI_BOSS) {
        a->flags |= AF_FLYING;
        a->z = INT2FIX(fl + 24);
    }
    a->hp = (int16_t)di->hp;
    if (tflags & THF_BOSS) {
        a->flags |= AF_BOSS;
        if (type != THING_LORD_VAPULA) a->hp = (int16_t)(di->hp * 4);
    }
    if (combat_difficulty() == DIFF_PLUSHIE) a->hp = (int16_t)(a->hp * 3 / 4);
    if (combat_difficulty() == DIFF_ULTRA_HELLVILE) a->hp = (int16_t)(a->hp * 5 / 4);
    a->radius = di->radius;
    a->height = di->height;
    if (opt_get(OPT_CHEAT_TINY_DEMONS)) {
        a->radius = (uint8_t)(a->radius * 3 / 5);
        a->height = (uint8_t)(a->height * 3 / 5);
    }
    a->flags |= AF_SOLID | AF_SHOOTABLE | AF_COUNTKILL;
    a->spr = di->spr;
    a->tflags = (uint8_t)tflags;
    a->arg = (uint8_t)arg;
    a->strafe = (int8_t)(rng_range(&doomo_rng, 2) ? 1 : -1);
    a->cooldown = (uint8_t)(20 + rng_range(&doomo_rng, 30));
    a->angle = (int16_t)rng_range(&doomo_rng, 4096);
    a->anim = (uint16_t)rng_range(&doomo_rng, 64);
    a->target = NO_TARGET;
    combat_st.kills_total++;
    if (tflags & THF_DORMANT) {
        a->state = AST_DORMANT;
        a->flags &= (uint8_t)~(AF_SOLID | AF_SHOOTABLE);
    } else if (appear) {
        a->state = AST_APPEAR;
        a->flags &= (uint8_t)~(AF_SOLID | AF_SHOOTABLE);
        a->target = TARGET_PLAYER;
        actor_fx(SPR_PUFF, a->x, a->y, a->z + INT2FIX(a->height / 3), 3);
    } else {
        a->state = AST_IDLE;
    }
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    solid_refresh((unsigned)i);
#endif
    return i;
}

static int pickup_spr(int type)
{
    switch (type) {
    case THING_HEALTH_SMALL: return SPR_HEALTH_SMALL;
    case THING_HEALTH_BIG: return SPR_HEALTH_BIG;
    case THING_ARMOR: return SPR_ARMOR;
    case THING_AMMO_BULLETS: return SPR_AMMO_BULLETS;
    case THING_AMMO_SHELLS: return SPR_AMMO_SHELLS;
    case THING_AMMO_CELLS: return SPR_AMMO_CELLS;
    case THING_AMMO_ROCKETS: return SPR_AMMO_ROCKETS;
    case THING_KEY_RED: return SPR_KEY_RED;
    case THING_KEY_BLUE: return SPR_KEY_BLUE;
    case THING_SCRAP: return SPR_SCRAP;
    case THING_SOUL_ORB: return SPR_SOUL_ORB;
    case THING_CANDY: return SPR_CANDY;
    default: return 0;
    }
}

static int prop_spr(int type, int *solid, int *radius)
{
    *solid = 1;
    *radius = 12;
    switch (type) {
    case THING_PROP_TREE: *radius = 18; return SPR_TREE;
    case THING_PROP_LAMP: *radius = 8; return SPR_LAMP;
    case THING_PROP_BENCH: *radius = 14; return SPR_BENCH;
    case THING_PROP_FOUNTAIN: *radius = 24; return SPR_FOUNTAIN;
    case THING_PROP_BARREL: *radius = 10; return SPR_BARREL;
    case THING_PROP_SKULLS: *radius = 12; return SPR_SKULL_PILE;
    case THING_PROP_TORCH: *radius = 6; return SPR_TORCH;
    case THING_PROP_SIGN: *radius = 8; return SPR_SIGN;
    case THING_PROP_FLOWERS: *solid = 0; return SPR_FLOWER_BED;
    case THING_PROP_MAILBOX: *radius = 8; return SPR_MAILBOX;
    case THING_VAPE_PORTAL: *solid = 0; return SPR_VAPE_PORTAL;
    default: *solid = 0; return 0;
    }
}

int actor_spawn_thing(const DoomoThing *t, int appear)
{
    fix16 x = INT2FIX(cell_center(t->x)), y = INT2FIX(cell_center(t->y));
    int i, spr, solid, radius;
    DoomoActor *a;
    if (difficulty_skip(t->flags)) return -1;
    if (IS_DEMON(t->type)) {
        i = actor_spawn_demon(t->type, x, y, appear, t->flags, t->arg);
        if (i >= 0) doomo_actors[i].angle = (int16_t)(t->angle * 16);
        return i;
    }
    spr = pickup_spr(t->type);
    if (spr) {
        int pos;
        i = actor_alloc(0);
        if (i < 0) return -1;
        a = &doomo_actors[i];
        a->type = t->type;
        a->x = x; a->y = y;
        a->z = INT2FIX(cw_floor(t->x, t->y));
        a->spr = (uint8_t)spr;
        a->flags |= AF_PICKUP;
        a->tflags = t->flags;
        a->arg = t->arg;
        a->radius = 16;
        actor_stands_still(i, t->x * 7 + t->y * 13);
        pos = pickup_position(i);
        memmove(&actor_pickups.slots[pos + 1], &actor_pickups.slots[pos], actor_pickups.count - pos);
        actor_pickups.slots[pos] = (uint8_t)i;
        actor_pickups.count++;
        actor_pickups.clear = 0;
        a->frame = 1;  /* registered, including if a caller clears its flags directly */
        combat_st.items_total++;
        if (t->flags & THF_SECRET) combat_st.secrets_total++;
        return i;
    }
    spr = prop_spr(t->type, &solid, &radius);
    if (!spr) return -1;
    i = actor_alloc(0);
    if (i < 0) return -1;
    a = &doomo_actors[i];
    a->type = t->type;
    a->x = x; a->y = y;
    a->z = INT2FIX(cw_floor(t->x, t->y));
    a->spr = (uint8_t)spr;
    a->radius = (uint8_t)radius;
    a->height = 48;
    if (solid) a->flags |= AF_SOLID;
    if (t->type == THING_PROP_BARREL) { a->flags |= AF_SHOOTABLE; a->hp = 20; a->height = 32; }
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    solid_refresh((unsigned)i);
#endif
    actor_stands_still(i, t->x * 5 + t->y * 3);
    return i;
}

/* Restore each missing arena supply at its authored cell between waves. */
void actor_resupply_pickups(void)
{
    const DoomoMapDef *d = doomo_map.def;
    int i, k;
    if (!d || !d->things) return;
    for (i = 0; i < d->thing_count; i++) {
        const DoomoThing *t = &d->things[i];
        if (t->type < THING_HEALTH_SMALL || t->type > THING_CANDY) continue;
        for (k = 0; k < actor_pickups.count; k++) {
            const DoomoActor *a = &doomo_actors[actor_pickups.slots[k]];
            if ((a->flags & AF_PICKUP) && a->type == t->type &&
                FIX2INT(a->x) / CELLU == t->x && FIX2INT(a->y) / CELLU == t->y) break;
        }
        if (k < actor_pickups.count) continue;
        k = actor_spawn_thing(t, 0);
        if (k >= 0) actor_fx(SPR_SPARKLE, doomo_actors[k].x, doomo_actors[k].y,
                             doomo_actors[k].z + INT2FIX(12), 3);
    }
}

/* ---- helpers ------------------------------------------------------------------- */
static void target_pos(const DoomoActor *a, fix16 *x, fix16 *y, int *z)
{
    if (a->target >= 0 && a->target < ACTOR_MAX && (doomo_actors[a->target].flags & AF_USED)) {
        const DoomoActor *t = &doomo_actors[a->target];
        *x = t->x; *y = t->y; *z = FIX2INT(t->z) + t->height / 2;
    } else {
        int pz;
        combat_player_eye(x, y, &pz);
        *z = pz - 8;
    }
}

static int target_alive(const DoomoActor *a)
{
    if (a->target == TARGET_PLAYER) return doomo_player.hp > 0;
    if (a->target >= 0 && a->target < ACTOR_MAX) {
        const DoomoActor *t = &doomo_actors[a->target];
        return (t->flags & AF_USED) && IS_DEMON(t->type) && t->hp > 0 && t->state != AST_DYING &&
               t->state != AST_DEAD && t->state != AST_DORMANT;
    }
    return 0;
}

static int nearest_enemy_demon(int self)
{
    int i, best = -1;
    fix16 bd = INT2FIX(30000);
    const DoomoActor *s = &doomo_actors[self];
    for (i = 0; i < actor_end; i++) {
        const DoomoActor *o = &doomo_actors[i];
        fix16 d, rx, ry;
        if (i == self || !(o->flags & AF_USED) || !IS_DEMON(o->type) || o->hp <= 0) continue;
        if (o->state >= AST_DYING || (o->status_fx & ST_CHARMED)) continue;
        rx = o->x - s->x; ry = o->y - s->y;
        /* Strictly closer only: retain the first slot on floored-distance ties. */
        if (rx >= bd || rx <= -bd || ry >= bd || ry <= -bd) continue;
        d = fx_dist(rx, ry);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

static int demon_speed(const DoomoActor *a)
{
    const DemonInfo *di = DEMON(a->type);
    int s = di->speed;                                  /* x8 */
    if (combat_difficulty() >= DIFF_ULTRA_HELLVILE) s = s * 5 / 4;
    if (a->status_fx & (ST_FROZEN | ST_DAZZLED)) s /= 2;
    if ((a->flags & AF_BOSS) && a->type == THING_LORD_VAPULA && a->owner >= 2) s = s * 3 / 2;
    return s;
}

#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
/* Called only when the proposed center is strictly within the combined
 * collision radius. A move may escape an overlap only if its floored
 * distance strictly increases. Use the resident exact ARM square helper
 * twice, rather than signed software-wide products of the displacement.
 * If both squares lie within one integer-root bin, their difference is
 * at most 2*k, with k < radius. A large difference proves escape;
 * resolve the narrow tie band with one root and its next boundary. */
int actor_overlap_escape(fix16 ox, fix16 oy, fix16 nx, fix16 ny, fix16 radius)
{
    uint64_t old = actor_range_sq(ox, oy);
    uint64_t next = actor_range_sq(nx, ny);
    fix16 d;
    if (old >= next) return 0;
    if (next - old >= (uint64_t)(uint32_t)radius * 2u) return 1;
    d = fx_dist_from_sq(old);
    return next >= actor_range_sq(d + 1, 0);
}
#endif

/* The optional near list is a conservative broad phase for demon_walk's
 * repeated failed directions. The exact overlap, z and map checks below
 * remain untouched; a null list retains the original all-actor search. */
static int demon_try_move_filtered(int idx, fix16 dx, fix16 dy,
                                   const uint8_t *near, int nnear,
                                   ActorWalkFit *fit)
{
    DoomoActor *a = &doomo_actors[idx];
    fix16 nx = a->x + dx, ny = a->y + dy;
    int fl, z = FIX2INT(a->z), i, j;
    int flying = (a->flags & AF_FLYING) != 0;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    int fitted = 0;
    /* A preceding retry already found a map obstruction. Prefer the
     * walk-local map-fit cache for later probes, before scanning a crowd
     * of bodies. Failed probes cannot change the actor's altitude, map
     * cells or mover heights; a successful move discards the cache. */
    if (fit && ((fit->key[0] && !fit->fits[0]) ||
                (fit->key[1] && !fit->fits[1]))) {
        if (!actor_walk_fits(fit, nx, ny, a->radius, z, a->height,
                             flying ? 255 : DOOMO_STEP_UP, &fl)) return 0;
        fitted = 1;
    }
#endif
    /* Check nearby blocking bodies before scanning tile heights. A crowded
     * doorway rejects most candidate steps here, saving 1-4 collision
     * cell and mover queries per rejected step without changing outcomes. */
    /* The living player is a single cheap collision candidate. Test it
     * before scanning every actor: a rush of demons against the player
     * rejects many moves without the O(actor_end) body walk. The two
     * checks only return 0 and have no side effects, so their order is
     * immaterial to the result, including airborne/corpse cases. */
    /* the player */
    {
        fix16 ddx = doomo_player.x - nx, ddy = doomo_player.y - ny;
        fix16 rr = INT2FIX(PLAYER_RADIUS + a->radius - 2);
        int pz = FIX2INT(doomo_player.z);
        if (doomo_player.hp > 0 && ddx < rr && ddx > -rr && ddy < rr && ddy > -rr &&
            !(pz >= z + a->height || pz + DOOMO_PLAYER_HEIGHT <= z) &&
            fx_dist_lt(ddx, ddy, rr))
            return 0;
    }
    /* other solid bodies: compare in original slot order for parity. */
    for (j = 0; j < (near ? nnear : actor_end); j++) {
        const DoomoActor *o;
        i = near ? near[j] : j;
        o = &doomo_actors[i];
        fix16 ddx, ddy, rr;
        if (i == idx || (o->flags & (AF_USED | AF_SOLID)) != (AF_USED | AF_SOLID)) continue;
        ddx = o->x - nx; ddy = o->y - ny;
        rr = INT2FIX(o->radius + a->radius - 4);
        if (ddx > rr || ddx < -rr || ddy > rr || ddy < -rr) continue;
        if (FIX2INT(o->z) >= z + a->height || FIX2INT(o->z) + o->height <= z) continue;
        if (fx_dist_lt(ddx, ddy, rr)) {
            /* Moving away from an overlap is fine, except where both
             * distances round down to the same fixed-point value.
             * Compare squared distances first, avoiding two roots when
             * moving toward the blocker or clearly away from it. */
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
            if (!actor_overlap_escape(o->x - a->x, o->y - a->y,
                                      ddx, ddy, rr)) return 0;
#else
            int64_t change = (int64_t)dx * (2 * (int64_t)ddx + dx) +
                             (int64_t)dy * (2 * (int64_t)ddy + dy);
            if (change >= 0) return 0;
            if (change > -2 * (int64_t)rr &&
                fx_dist(o->x - a->x, o->y - a->y) >= fx_dist(ddx, ddy)) return 0;
#endif
        }
    }
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    if (!fitted && !actor_walk_fits(fit, nx, ny, a->radius, z, a->height,
                                    flying ? 255 : DOOMO_STEP_UP, &fl)) return 0;
#else
    (void)fit;
    if (!cw_fits(nx, ny, a->radius, z, a->height,
                 flying ? 255 : DOOMO_STEP_UP, &fl, NULL)) return 0;
#endif
    if (flying) {
        if (z < fl) return 0;
    } else {
        /* walkers avoid lava and big drops unless chasing hard */
        {
            const DoomoCell *c = map_cell_safe(&doomo_map, FIX2INT(nx) / CELLU, FIX2INT(ny) / CELLU);
            if ((c->flags & CELL_LAVA) && !(map_cell_safe(&doomo_map, FIX2INT(a->x) / CELLU,
                                                           FIX2INT(a->y) / CELLU)->flags & CELL_LAVA))
                return 0;
            if (fl < z - 64) return 0;
        }
    }
    a->x = nx;
    a->y = ny;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    if (a->flags & (AF_SOLID | AF_SHOOTABLE)) solid_refresh((unsigned)idx);
#endif
    if (!flying) {
        if (fl > z) a->z = INT2FIX(fl);                  /* step up */
    }
    return 1;
}

/* Direct knockback/charge paths still use the original complete search. */
static int demon_try_move(int idx, fix16 dx, fix16 dy)
{
#if defined(DOOMO_PLATFORM_GBA)
    uint8_t near[ACTOR_MAX];
    const DoomoActor *a = &doomo_actors[idx];
    int count = actor_solid_candidates(near, a->x + dx, a->y + dy, a->radius, idx);
    return demon_try_move_filtered(idx, dx, dy, near, count, NULL);
#else
    return demon_try_move_filtered(idx, dx, dy, 0, 0, NULL);
#endif
}

static int walk_heading(int angle, int target)
{
    int turn = ((target - angle + 2048) & DOOMO_ANG_MASK) - 2048;
    return (angle + DOOMO_CLAMP(turn, -256, 256)) & DOOMO_ANG_MASK;
}

static void demon_walk(int idx, int want_angle)
{
    DoomoActor *a = &doomo_actors[idx];
    int sp = demon_speed(a);
    fix16 step = INT2FIX(sp) / 8;
    static const int16_t tries[6] = { 0, 512, -512, 1024, -1024, 1536 };
    /* All collision probes fit within one step of the starting position. */
    uint8_t near[ACTOR_MAX];
    const uint8_t *candidates = NULL;
    int nnear = 0, k, heading, side = a->strafe > 0 ? 1 : -1;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    ActorWalkFit cache = {0};
    ActorWalkFit *fit = &cache;
#else
    ActorWalkFit *fit = NULL;
#endif
    if (ai_move[idx] > 0) {
        ai_move[idx]--;
        want_angle = ai_dir[idx];
    }
    heading = walk_heading(a->angle, want_angle);
#if defined(DOOMO_PLATFORM_GBA)
    nnear = actor_solid_candidates(near, a->x, a->y, a->radius + FIX2INT(step) + 1, idx);
    candidates = near;
#endif
    for (k = 0; k < 6; k++) {
        int ang = (heading + side * tries[k]) & DOOMO_ANG_MASK;
        /* speed is in eighths of a world unit; the fallback stride
         * is half that. Cancel the fixed-point scaling exactly. */
        unsigned shift = k ? 4u : 3u;
        fix16 dx, dy;
        int moved;
        actor_stride_xy(ang, sp, shift, &dx, &dy);
#if defined(DOOMO_PLATFORM_GBA)
        if (k == 1 && nnear > 1) {
            int j, keep = 0, wx = FIX2INT(a->x), wy = FIX2INT(a->y);
            /* Only the half-stride retries remain after the full-stride
             * probe and its axis slides. One unit covers rounding. */
            int z = FIX2INT(a->z), slack = FIX2INT(step / 2) + 1;
            /* All failed probes leave both bodies unchanged. The broad
             * phase's 128-unit stripes can include distant or vertically
             * disjoint actors. Trim once for the remaining directions;
             * a whole-unit envelope with rounding slack is conservative. */
            for (j = 0; j < nnear; ++j) {
                const DoomoActor *o = &doomo_actors[near[j]];
                int rr = o->radius + a->radius - 4 + slack;
                int ox = FIX2INT(o->x) - wx, oy = FIX2INT(o->y) - wy;
                int oz = FIX2INT(o->z);
                if ((o->flags & (AF_USED | AF_SOLID)) != (AF_USED | AF_SOLID) ||
                    rr < 0 || ox < -rr || ox > rr || oy < -rr || oy > rr ||
                    oz >= z + a->height || oz + o->height <= z) continue;
                near[keep++] = near[j];
            }
            nnear = keep;
        }
#else
        if (k == 1 && actor_end > 12) {
            int j;
            /* Allow a full world unit of rounding slack around the maximum
             * step. All six angles have |dx|, |dy| <= step + 1 world unit. */
            /* Preserve the original 64-bit envelope on other ports. */
            const int64_t slack = (int64_t)step + INT2FIX(1);
            for (j = 0; j < actor_end; j++) {
                const DoomoActor *o = &doomo_actors[j];
                int64_t rr;
                if (j == idx || (o->flags & (AF_USED | AF_SOLID)) !=
                                (AF_USED | AF_SOLID)) continue;
                rr = (int64_t)(o->radius + a->radius - 4) * 65536 + slack;
                if (rr < 0 || (int64_t)o->x - a->x > rr ||
                    (int64_t)o->x - a->x < -rr ||
                    (int64_t)o->y - a->y > rr ||
                    (int64_t)o->y - a->y < -rr) continue;
                near[nnear++] = (uint8_t)j;
            }
            candidates = near;
        }
#endif
        moved = (dx || dy) && demon_try_move_filtered(idx, dx, dy, candidates, nnear, fit);
        if (!moved && k == 0 && dx && dy) {
            /* A slide keeps the unblocked component of the step. At
             * cardinal headings there is no distinct nonzero axis step. */
            if (demon_try_move_filtered(idx, dx, 0, candidates, nnear, fit)) {
                ang = dx > 0 ? 0 : 2048;
                moved = 1;
            } else if (demon_try_move_filtered(idx, 0, dy, candidates, nnear, fit)) {
                ang = dy > 0 ? 1024 : 3072;
                moved = 1;
            }
        }
        if (moved) {
            if (ang != heading) {
                ai_dir[idx] = (int16_t)ang;
                ai_move[idx] = 6;
            }
            a->angle = (int16_t)(ang == heading ? heading : walk_heading(a->angle, ang));
            return;
        }
    }
    /* If none of the steps fits, commit to turning to the same side and
     * try again next tick. This also lets a demon turn in a narrow corner. */
    ai_dir[idx] = (int16_t)((heading + side * 1024) & DOOMO_ANG_MASK);
    ai_move[idx] = 6;
    a->angle = (int16_t)walk_heading(a->angle, ai_dir[idx]);
}

static void demon_fire(int idx, int pk, int dmg, int speed, int spread)
{
    DoomoActor *a = &doomo_actors[idx];
    fix16 tx, ty;
    int tz, ang, z0 = FIX2INT(a->z) + a->height * 2 / 3;
    fix16 dist, slope;
    target_pos(a, &tx, &ty, &tz);
    ang = fx_atan2(ty - a->y, tx - a->x);
    ang += spread ? rng_between(&doomo_rng, -spread, spread) : 0;
    dist = fx_dist(tx - a->x, ty - a->y);
    if (dist < INT2FIX(8)) dist = INT2FIX(8);
    slope = FIXDIV(INT2FIX(tz - z0), dist);
    if (pk == PK_SLIME || pk == PK_GRENADE) {
        /* lob: aim the arc so it lands near the target */
        fix16 t = FIXDIV(dist, INT2FIX(speed));
        fix16 g = GRAVITY_FX * combat_proj_info[pk].gravity / 16;
        slope = FIXDIV(INT2FIX(tz - z0), dist) + FIXMUL(t, g) / (2 * speed);
    }
    if (combat_difficulty() >= DIFF_NIGHTMARE) speed = speed * 6 / 5;
    actor_projectile(pk, idx, a->x + FIXMUL(fx_cos(ang), INT2FIX(a->radius)),
                     a->y + FIXMUL(fx_sin(ang), INT2FIX(a->radius)), INT2FIX(z0), ang, slope,
                     speed, dmg, 0, pk == PK_SLIME ? 20 : 0,
                     pk == PK_ORB ? a->target : NO_TARGET);
}

static void demon_melee(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    const DemonInfo *di = DEMON(a->type);
    fix16 tx, ty;
    int tz;
    target_pos(a, &tx, &ty, &tz);
    if (fx_dist_gt(tx - a->x, ty - a->y, INT2FIX(di->melee_range + a->radius))) return;
    if (a->target == TARGET_PLAYER) {
        int ang = fx_atan2(doomo_player.y - a->y, doomo_player.x - a->x);
        combat_hurt_player(di->melee_dmg, (ang + 2048) & DOOMO_ANG_MASK, di->mass / 16 + 4, idx);
    } else if (a->target >= 0) {
        actor_damage(a->target, di->melee_dmg, idx, fx_atan2(ty - a->y, tx - a->x), 6, 0, 0);
    }
    audio_sfx(SFX_SPLAT);
}

/* ---- Lord Vapula ------------------------------------------------------------------ */
static void boss_think(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    int max = DEMON(a->type)->hp;
    int phase = a->hp > max * 2 / 3 ? 0 : a->hp > max / 3 ? 1 : 2;
    if (phase > a->owner) {
        int k;
        a->owner = (uint8_t)phase;
        a->state = AST_PHASE;
        a->timer = 0;
        audio_sfx(SFX_DEMON_ROAR);
        combat_shake(12);
        combat_toast(phase == 1 ? "Vapula: \"You dare?! Breathe deep!\"" :
                                  "Vapula: \"ENOUGH! THE NINTH CLOUD RISES!\"");
        /* the cloud coughs up supplies (a fair fight) */
        for (k = 0; k < 4; k++) {
            static const uint8_t drops[4] = { THING_AMMO_BULLETS, THING_AMMO_SHELLS, THING_CANDY, THING_HEALTH_BIG };
            int ang = k * 1024 + 512 + a->anim * 13;
            fix16 sx = a->x + FIXMUL(fx_cos(ang), INT2FIX(200));
            fix16 sy = a->y + FIXMUL(fx_sin(ang), INT2FIX(200));
            DoomoThing t;
            int p;
            memset(&t, 0, sizeof(t));
            t.x = (uint8_t)(FIX2INT(sx) / CELLU);
            t.y = (uint8_t)(FIX2INT(sy) / CELLU);
            t.type = drops[k];
            if (cw_solid(t.x, t.y) || (map_cell_safe(&doomo_map, t.x, t.y)->flags & CELL_LAVA)) continue;
            p = actor_spawn_thing(&t, 0);
            if (p >= 0) actor_fx(SPR_SPARKLE, doomo_actors[p].x, doomo_actors[p].y, doomo_actors[p].z + INT2FIX(12), 3);
        }
        /* summon helpers around the arena */
        for (k = 0; k < 2 + phase; k++) {
            int ang = k * 4096 / (2 + phase) + a->anim * 8;
            fix16 sx = a->x + FIXMUL(fx_cos(ang), INT2FIX(160));
            fix16 sy = a->y + FIXMUL(fx_sin(ang), INT2FIX(160));
            int type = phase == 1 ? THING_IMPLING : (k & 1 ? THING_PUFF_DEMON : THING_HELLHOUND_PUP);
            int fl, ce;
            if (cw_fits(sx, sy, 20, cw_floor(FIX2INT(sx) / CELLU, FIX2INT(sy) / CELLU), 56, 64, &fl, &ce))
                actor_spawn_demon(type, sx, sy, 1, 0, 0);
        }
    }
}

static void boss_attack(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    int k, phase = a->owner;
    switch ((a->anim / 40 + phase) % 3) {
    case 0:   /* fan of vape bolts */
        for (k = -2 - phase; k <= 2 + phase; k++) {
            fix16 tx, ty; int tz, ang;
            target_pos(a, &tx, &ty, &tz);
            ang = fx_atan2(ty - a->y, tx - a->x) + k * 110;
            actor_projectile(PK_VAPE_BOLT, idx, a->x, a->y, a->z + INT2FIX(a->height * 2 / 3), ang,
                             FIXDIV(INT2FIX(tz - FIX2INT(a->z) - a->height * 2 / 3),
                                    DOOMO_MAX(fx_dist(tx - a->x, ty - a->y), INT2FIX(16))),
                             15, 15, 0, 0, NO_TARGET);
        }
        break;
    case 1:   /* homing orbs */
        demon_fire(idx, PK_ORB, 22, 11, 200);
        if (phase >= 1) demon_fire(idx, PK_ORB, 22, 11, 200);
        break;
    default:  /* fireball rain (phase 2 also slime) */
        demon_fire(idx, PK_FIREBALL, 18, 17, 60);
        demon_fire(idx, PK_FIREBALL, 18, 17, 60);
        if (phase == 2) demon_fire(idx, PK_SLIME, 25, 14, 80);
        break;
    }
    audio_sfx(SFX_PLASMA);
}

/* ---- demon thinking -------------------------------------------------------------- */
/* Compare the same floored 16.16 distance as fx_dist(). The thresholds
 * are whole world units, so a strict '<' needs only the high word. */
static int range_lt(uint64_t squared, int units)
{
    return units > 0 && (squared >> 32) < (uint32_t)units * (uint32_t)units;
}

static int range_gt(uint64_t squared, unsigned units)
{
    uint32_t high = (uint32_t)(squared >> 32);
    uint32_t limit = units * units;
    /* First out-of-range fixed-point distance is (units * 65536 + 1). */
    return high > limit || (high == limit && (uint32_t)squared >= (units << 17) + 1);
}

static int can_see_target(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    fix16 tx, ty;
    int tz;
    target_pos(a, &tx, &ty, &tz);
    return cw_los(a->x, a->y, FIX2INT(a->z) + a->height * 3 / 4, tx, ty, tz);
}

static int looks_for_player(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    const DemonInfo *di = DEMON(a->type);
    fix16 px, py, dx, dy, reach;
    int pz, ang, diff;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    uint64_t square;
#endif
    if (doomo_player.hp <= 0) return 0;
    combat_player_eye(&px, &py, &pz);
    dx = px - a->x;
    dy = py - a->y;
    reach = INT2FIX(di->sight * CELLU);
    if (dx > reach || dx < -reach || dy > reach || dy < -reach) return 0;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    square = actor_range_sq(dx, dy);
    if (range_gt(square, (unsigned)(di->sight * CELLU))) return 0;
#else
    if (fx_dist_gt(dx, dy, reach)) return 0;
#endif
    if (a->tflags & THF_AMBUSH) {
        ang = fx_atan2(dy, dx);
        diff = ((ang - a->angle + 2048) & DOOMO_ANG_MASK) - 2048;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
        if ((diff < -1100 || diff > 1100) && range_gt(square, 96)) return 0;
#else
        if ((diff < -1100 || diff > 1100) && fx_dist_gt(dx, dy, INT2FIX(96))) return 0;
#endif
    }
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    return cw_los_squared(a->x, a->y, FIX2INT(a->z) + a->height * 3 / 4,
                       dx, dy, pz, square);
#else
    return cw_los(a->x, a->y, FIX2INT(a->z) + a->height * 3 / 4, px, py, pz);
#endif
}

static void demon_wake(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    if (a->state != AST_IDLE) return;
    a->state = AST_CHASE;
    a->timer = 0;
    a->target = TARGET_PLAYER;
    if ((idx & 3) == 0 || (a->flags & AF_BOSS)) audio_sfx(SFX_DEMON_ROAR);
}

void actor_wake_all(int ncx, int ncy, int radius_cells)
{
    int i;
    for (i = 0; i < actor_end; i++) {
        DoomoActor *a = &doomo_actors[i];
        int dx, dy;
        if (!(a->flags & AF_USED) || !IS_DEMON(a->type) || a->state != AST_IDLE) continue;
        if (a->tflags & THF_AMBUSH) continue;
        dx = FIX2INT(a->x) / CELLU - ncx;
        dy = FIX2INT(a->y) / CELLU - ncy;
        if (dx * dx + dy * dy <= radius_cells * radius_cells) demon_wake(i);
    }
}

static void demon_status_tick(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    if (a->status_fx && (a->anim & 7) == 0) {
        if (a->aux > 0) a->aux--;
        if (a->aux == 0) a->status_fx &= (uint8_t)~(ST_BURN | ST_FROZEN | ST_CHARMED | ST_DAZZLED);
    }
    if ((a->status_fx & ST_BURN) && (a->anim % 10) == 0) {
        actor_damage(idx, 3, -1, a->angle, 0, 0, 0);
        actor_fx(SPR_FIREBALL, a->x, a->y, a->z + INT2FIX(a->height / 2), 3);
    }
    if ((a->status_fx & ST_CHARMED) && (a->anim % 24) == 0)
        actor_fx(SPR_HEARTS, a->x, a->y, a->z + INT2FIX(a->height), 4);
    if ((a->status_fx & (ST_FROZEN | ST_DAZZLED)) && (a->anim % 20) == 0)
        actor_fx(SPR_SPARKLE, a->x, a->y, a->z + INT2FIX(a->height * 3 / 4), 3);
}

#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
/* demon_think has just put this walker, not moving, on floor fl: remember the spot, unless part of what it
 * stands on is a lift, or the middle is lava (which burns on a clock). */
static void demon_settle(int idx, const DoomoActor *a, const DoomoCell *mid, int px, int py, int radius, int fl)
{
    const DoomoMap *map = &doomo_map;
    int cx, cy, x0 = DOOMO_MAX(px - radius, 0) / CELLU, y0 = DOOMO_MAX(py - radius, 0) / CELLU;
    int x1 = DOOMO_MIN((px + radius) / CELLU, map->w - 1), y1 = DOOMO_MIN((py + radius) / CELLU, map->h - 1);
    if (a->type == THING_LORD_VAPULA || (mid->flags & (CELL_LAVA | CELL_LIFT)) ||
        (unsigned)px >= 1u << 13 || (unsigned)py >= 1u << 13) return;
    for (cy = y0; cy <= y1; cy++)
        for (cx = x0; cx <= x1; cx++)
            if (map->cells[cy * map->w + cx].flags & CELL_LIFT) return;
    rest_floor[idx] = (int16_t)fl;
    rest_at[idx] = REST_KEY(px, py);
}

/* demon_think for a settled walker or a flyer that hangs still: the same clocks, and the same look around when idle */
static inline void demon_rest_tick(int idx, DoomoActor *a)
{
    int think = ((a->anim + idx) & 3) == 0;
    a->anim++;
    if (ai_flash[idx]) ai_flash[idx]--;
    a->timer++;
    if (a->state != AST_IDLE) return;
    if (a->cooldown) a->cooldown--;
    if (think && looks_for_player(idx)) demon_wake(idx);
}

/* 1 = the demon was at rest and has had its tick, 0 = it must think in full */
static int demon_rests(int idx, DoomoActor *a)
{
    int state = a->state;
    if (state != AST_IDLE && state != AST_DORMANT && state != AST_DEAD) return 0;
    if ((a->vx | a->vy) || a->status_fx) return 0;
    if (!(a->flags & AF_FLYING) || state >= AST_DYING) {
        if (rest_at[idx] != REST_KEY(FIX2INT(a->x), FIX2INT(a->y)) || a->z != INT2FIX(rest_floor[idx]) || a->vz)
            return 0;
    } else if (a->type == THING_LORD_VAPULA) return 0;   /* (an idle flyer hangs where it is) */
#ifdef DOOMO_HITCHECK
    {
        /* the tests' build thinks in full as well, and keeps the shortcut's result only if it is the same */
        const DoomoActor was = *a;
        const DoomoRng dice = doomo_rng;
        const uint8_t flash = ai_flash[idx];
        DoomoActor full;
        DoomoRng full_dice;
        uint8_t full_flash;
        demon_think(idx);
        full = *a; full_dice = doomo_rng; full_flash = ai_flash[idx];
        *a = was; doomo_rng = dice; ai_flash[idx] = flash;
        demon_rest_tick(idx, a);
        actor_rest_hits++;
        if (memcmp(&full, a, sizeof(full)) || memcmp(&full_dice, &doomo_rng, sizeof(full_dice)) ||
            full_flash != ai_flash[idx]) actor_rest_bad++;
        return 1;
    }
#else
    demon_rest_tick(idx, a);
    return 1;
#endif
}
#endif

#if defined(DOOMO_PLATFORM_GBA)
__attribute__((noinline))      /* its frame would slow the walk over the props in actors_tick */
#endif
static void demon_think(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    const DemonInfo *di = DEMON(a->type);
    fix16 tx, ty, dx, dy;
    uint64_t distance_sq;
    int tz, z = FIX2INT(a->z);
    int think = ((a->anim + idx) & 3) == 0;
    a->anim++;
    if (ai_flash[idx]) ai_flash[idx]--;
    a->timer++;
    /* knockback velocity */
    if (a->vx || a->vy) {
        if (!demon_try_move(idx, a->vx, 0)) a->vx = 0;
        if (!demon_try_move(idx, 0, a->vy)) a->vy = 0;
        a->vx = a->vx * 3 / 4;
        a->vy = a->vy * 3 / 4;
        if (a->vx > -FIX_HALF / 4 && a->vx < FIX_HALF / 4) a->vx = 0;
        if (a->vy > -FIX_HALF / 4 && a->vy < FIX_HALF / 4) a->vy = 0;
    }
    /* gravity for walkers */
    if (!(a->flags & AF_FLYING) || a->state >= AST_DYING) {
        int px = FIX2INT(a->x), py = FIX2INT(a->y);
        int cx = px / CELLU, cy = py / CELLU, radius = a->radius;
        const DoomoMap *map = &doomo_map;
        const DoomoCell *cell = (unsigned)cx < (unsigned)map->w &&
                               (unsigned)cy < (unsigned)map->h
                               ? &map->cells[cy * map->w + cx]
                               : map_cell_safe(map, cx, cy);
        int fl = cell_floor(cell, cx, cy);
        /* With a nonnegative footprint, endpoints in the same 64-unit
         * tile differ only in their low six bits. Skip the general
         * collision/headroom test, and retain the original center
         * fallback for a footprint extending past the map edge. */
        if (px >= radius && py >= radius &&
            (((unsigned)(px - radius) ^ (unsigned)(px + radius)) |
             ((unsigned)(py - radius) ^ (unsigned)(py + radius))) >= CELLU)
            fl = walker_support_floor(px, py, radius, fl);
        if (a->z > INT2FIX(fl)) {
            a->vz -= GRAVITY_FX;
            a->z += a->vz;
            if (a->z <= INT2FIX(fl)) { a->z = INT2FIX(fl); a->vz = 0; }
        } else {
            a->z = INT2FIX(fl);
            a->vz = 0;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
            if (!(a->vx | a->vy) && (a->state == AST_IDLE || a->state == AST_DORMANT || a->state == AST_DEAD))
                demon_settle(idx, a, cell, px, py, radius, fl);
#endif
        }
        z = FIX2INT(a->z);
        if (a->state < AST_DYING && (cell->flags & CELL_LAVA) &&
            (a->anim & 15) == 0 && a->type != THING_LORD_VAPULA)
            actor_damage(idx, 5, -1, 0, 0, 0, 0);
    }
    switch (a->state) {
    case AST_DORMANT:
        return;
    case AST_APPEAR:
        if (a->timer >= 14) {
            a->state = AST_CHASE;
            a->timer = 0;
            a->flags |= AF_SOLID | AF_SHOOTABLE;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
            solid_refresh((unsigned)idx);
#endif
            a->target = TARGET_PLAYER;
        }
        return;
    case AST_DYING:
        if (a->timer >= 20) {
            a->state = AST_DEAD;
            a->flags |= AF_CORPSE;
            corpse_count++;
            if (corpse_count > 28) {
                int k;
                for (k = 0; k < actor_end; k++)
                    if (k != idx && (doomo_actors[k].flags & AF_CORPSE)) {
                        doomo_actors[k].flags = 0;
                        corpse_count--;
                        break;
                    }
            }
        }
        return;
    case AST_DEAD:
        return;
    default:
        break;
    }
    if (a->status_fx) {
        demon_status_tick(idx);
        /* Burn can kill during this tick. Leave the death animation and
         * kill event intact instead of entering melee or a boss phase. */
        if (a->state == AST_DYING) return;
    }
    if (a->type == THING_LORD_VAPULA) boss_think(idx);
    if (a->cooldown) a->cooldown--;
    if (a->state == AST_IDLE) {
        if (think && looks_for_player(idx)) demon_wake(idx);
        return;
    }
    if (a->state == AST_PHASE) {
        a->z += (a->owner >= 1 && z < cw_floor(FIX2INT(a->x) / CELLU, FIX2INT(a->y) / CELLU) + 40) ? INT2FIX(2) : 0;
        if (a->timer >= 40) { a->state = AST_CHASE; a->timer = 0; }
        return;
    }
    if (a->state == AST_PAIN) {
        if (a->timer >= 8) { a->state = AST_CHASE; a->timer = 0; }
        return;
    }
    /* targets: charm makes it fight other demons, infighting sticks */
    if (a->status_fx & ST_CHARMED) {
        if (!target_alive(a) || a->target == TARGET_PLAYER) {
            int t = nearest_enemy_demon(idx);
            a->target = (int16_t)(t >= 0 ? t : NO_TARGET);
        }
        if (a->target == NO_TARGET) return;     /* nothing to fight: waits happily */
    } else if (!target_alive(a)) {
        a->target = TARGET_PLAYER;
        a->status_fx &= (uint8_t)~ST_ANGRY;
    }
    if (a->target == TARGET_PLAYER && doomo_player.hp <= 0) {
        demon_walk(idx, a->angle);
        return;
    }
    target_pos(a, &tx, &ty, &tz);
    dx = tx - a->x;
    dy = ty - a->y;
    /* Windup and melee only need a heading. Charges and pursuit use
     * the squared range for attack decisions. */
    distance_sq = (a->state == AST_WINDUP || a->state == AST_MELEE) ? 0 : actor_range_sq(dx, dy);

    switch (a->state) {
    case AST_WINDUP:
        a->angle = (int16_t)fx_atan2(dy, dx);
        if (a->timer == 10 || (di->burst > 1 && a->timer > 10 && (a->timer - 10) % 5 == 0 &&
                               (a->timer - 10) / 5 < di->burst)) {
            if (a->type == THING_LORD_VAPULA) boss_attack(idx);
            else demon_fire(idx, di->pk, di->shot_dmg, di->shot_speed, di->burst > 1 ? 40 : 16);
        }
        if (a->timer >= 12 + (di->burst - 1) * 5) {
            a->state = AST_CHASE;
            a->timer = 0;
            a->cooldown = (uint8_t)(di->shot_cool + rng_range(&doomo_rng, di->shot_cool / 2 + 1));
            if (combat_difficulty() == DIFF_PLUSHIE) a->cooldown = (uint8_t)(a->cooldown * 3 / 2);
        }
        return;
    case AST_MELEE:
        a->angle = (int16_t)fx_atan2(dy, dx);
        if (a->timer == 8) demon_melee(idx);
        if (a->timer >= 16) { a->state = AST_CHASE; a->timer = 0; a->cooldown = 20; }
        return;
    case AST_CHARGE: {
        /* lunge (pups) or dive (gargoyles) */
        int sp = demon_speed(a);
        int hit = 0;
        if (a->flags & AF_FLYING) {
            int want = tz - a->height / 2;
            if (z > want) a->z -= INT2FIX(3); else if (z < want) a->z += INT2FIX(2);
        }
        {
            fix16 mx, my;
            actor_stride_xy(a->angle, sp, 2, &mx, &my);
            if (!demon_try_move(idx, mx, my)) hit = 1;
        }
        if (range_lt(distance_sq, di->melee_range / 2 + a->radius + 8)) {
            demon_melee(idx);
            hit = 1;
        }
        if (hit || a->timer > 24) {
            a->state = AST_CHASE;
            a->timer = 0;
            a->cooldown = (uint8_t)(40 + rng_range(&doomo_rng, 30));
        }
        return;
    }
    default:
        break;
    }

    /* ---- AST_CHASE ---- */
    if (a->flags & AF_FLYING) {
        /* hover around the target's eye height (divers stay high) */
        /* A wall or map edge can reject the footprint before cw_fits
         * returns heights. Hold the current altitude until it clears. */
        int fl = z, ce = z + a->height, want = tz - a->height / 2;
        if (di->ai == AI_DIVER) want = tz + 40;
        if (a->type == THING_LORD_VAPULA) want = cw_floor(FIX2INT(a->x) / CELLU, FIX2INT(a->y) / CELLU) +
                                                 (a->owner >= 1 ? 32 + ui_wave(a->anim, 90, 12) : 4);
        want += ui_wave(a->anim + idx * 7, 64, 6);
        cw_fits(a->x, a->y, a->radius, 30000, 0, 30000, &fl, &ce);
        if (want < fl) want = fl;
        if (ce < SKY_CEIL && want + a->height > ce) want = ce - a->height;
        if (z < want) a->z += INT2FIX(z < want - 4 ? 2 : 1);
        else if (z > want) a->z -= INT2FIX(z > want + 4 ? 2 : 1);
    }
    {
        int frozen = (a->status_fx & (ST_FROZEN | ST_DAZZLED)) != 0;
        int in_melee = range_lt(distance_sq, di->melee_range + a->radius);
        int los;
        if (think) {
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
            /* The only mutation between target_pos above and here is
             * this actor's altitude. A self-target needs the old fresh
             * target query; all other targets retain the same xyz. */
            if (a->target == idx) ai_los[idx] = (uint8_t)can_see_target(idx);
            else ai_los[idx] = (uint8_t)cw_los_squared(
                a->x, a->y, FIX2INT(a->z) + a->height * 3 / 4,
                dx, dy, tz, distance_sq);
#else
            ai_los[idx] = (uint8_t)can_see_target(idx);
#endif
        }
        los = ai_los[idx];
        if (!frozen && a->cooldown == 0) {
            if (in_melee && di->melee_dmg && (range_lt(distance_sq, di->melee_range + a->radius - 4) || !di->pk)) {
                a->state = AST_MELEE;
                a->timer = 0;
                return;
            }
            if (di->ai == AI_CHARGER && los && range_lt(distance_sq, 5 * CELLU) && range_gt(distance_sq, 80)) {
                a->state = AST_CHARGE; a->timer = 0; a->angle = (int16_t)fx_atan2(dy, dx);
                audio_sfx(SFX_DEMON_ROAR);
                return;
            }
            if (di->ai == AI_DIVER && los && range_lt(distance_sq, 6 * CELLU) && rng_chance(&doomo_rng, 6)) {
                a->state = AST_CHARGE; a->timer = 0; a->angle = (int16_t)fx_atan2(dy, dx);
                return;
            }
            if (di->pk && los && think) {
                int chance = di->ai == AI_SKIRMISH ? 30 : di->ai == AI_SNIPER ? 40 : di->ai == AI_BOSS ? 60 : 22;
                if (range_gt(distance_sq, di->sight * CELLU)) chance = 0;
                if (rng_chance(&doomo_rng, chance)) {
                    a->state = AST_WINDUP;
                    a->timer = 0;
                    return;
                }
            }
        }
        /* movement */
        {
            int hold = in_melee && !(a->flags & AF_FLYING) && di->ai != AI_SNIPER;
            /* demon_walk uses ai_dir instead while a detour is active. */
            int ang = (hold || ai_move[idx]) ? 0 : fx_atan2(dy, dx);
            int want = ang;
            switch (di->ai) {
            case AI_SKIRMISH:
                if ((a->anim % 45) == 0 && rng_chance(&doomo_rng, 50)) a->strafe = (int8_t)-a->strafe;
                if (los && range_lt(distance_sq, 6 * CELLU)) want = ang + a->strafe * 900;
                else if (los) want = ang + a->strafe * 300;
                break;
            case AI_SNIPER:
                if (los && range_lt(distance_sq, 4 * CELLU)) want = ang + 2048 + a->strafe * 400;   /* back off */
                else if (los && range_lt(distance_sq, 8 * CELLU)) want = ang + a->strafe * 1024;    /* flank */
                if ((a->anim % 60) == 0) a->strafe = (int8_t)-a->strafe;
                break;
            case AI_FLYER:
            case AI_BOSS:
                if (los && range_lt(distance_sq, 4 * CELLU)) want = ang + a->strafe * 1100;
                if ((a->anim % 70) == 0) a->strafe = (int8_t)-a->strafe;
                break;
            case AI_DIVER:
                if (los && range_lt(distance_sq, 3 * CELLU)) want = ang + a->strafe * 1300;
                break;
            case AI_TANK:
            case AI_CHASER:
            case AI_CHARGER:
            default:
                if (los && (a->anim % 50) < 12) want = ang + a->strafe * 500;   /* sidestep */
                break;
            }
            if (!hold) demon_walk(idx, want & DOOMO_ANG_MASK);
        }
    }
}

/* ---- projectiles ---------------------------------------------------------------------- */
int actor_projectile(int pk, int owner, fix16 x, fix16 y, fix16 z, int angle, fix16 slope,
                     int speed, int damage, int fx, int splash, int target)
{
    int i = actor_alloc(0);
    DoomoActor *a;
    const ProjInfo *pi;
    fix16 sp;
    if (i < 0) return -1;
    if (pk <= PK_NONE || pk >= PK_COUNT) pk = PK_CANDY;
    pi = &combat_proj_info[pk];
    a = &doomo_actors[i];
    a->type = AK_PROJECTILE;
    actor_has_turns(i);
    a->aux = (uint8_t)pk;
    a->spr = pi->spr;
    a->owner = (uint8_t)owner;
    a->x = x; a->y = y; a->z = z;
    sp = INT2FIX(speed);
    a->vx = FIXMUL(fx_cos(angle), sp);
    a->vy = FIXMUL(fx_sin(angle), sp);
    if (slope > INT2FIX(3)) slope = INT2FIX(3);
    if (slope < -INT2FIX(3)) slope = -INT2FIX(3);
    a->vz = FIXMUL(slope, sp);
    a->angle = (int16_t)angle;
    a->hp = (int16_t)damage;
    a->status_fx = (uint8_t)fx;
    a->arg = (uint8_t)DOOMO_CLAMP(splash, 0, 255);
    a->strafe = (int8_t)(pi->bounces + ((fx & WFX_BOUNCE) ? 2 : 0));
    a->radius = pi->radius;
    a->target = (int16_t)target;
    a->frame = 0;
    a->tflags = (uint8_t)(owner == PLAYER_OWNER ? combat_ws.gore : WSTYLE_BRUTAL);
    a->cooldown = (uint8_t)(owner == PLAYER_OWNER ? combat_ws.knockback : 6);
    a->anim = (uint16_t)rng_range(&doomo_rng, 8);
    return i;
}

static void projectile_explode(int idx, int direct)
{
    DoomoActor *a = &doomo_actors[idx];
    const ProjInfo *pi = &combat_proj_info[a->aux];
    int z = FIX2INT(a->z);
    int src = a->owner == PLAYER_OWNER ? PLAYER_OWNER : a->owner;
    int impact = pi->impact;
    if (a->tflags == WSTYLE_CUTE && a->owner == PLAYER_OWNER && impact == SPR_EXPLOSION &&
        combat_gore_style() == WSTYLE_CUTE)
        impact = SPR_CONFETTI;
    if (a->arg) {
        actor_splash(a->x, a->y, z, a->arg * 2, a->hp, src, a->status_fx);
        if (a->aux == PK_BFG) {
            /* BFG tracers: hit every demon in sight nearby */
            int k;
            for (k = 0; k < actor_end; k++) {
                DoomoActor *o = &doomo_actors[k];
                fix16 rx, ry;
                const fix16 reach = INT2FIX(6 * CELLU);
                if (!(o->flags & AF_SHOOTABLE) || !IS_DEMON(o->type) || o->hp <= 0) continue;
                rx = o->x - a->x; ry = o->y - a->y;
                if (rx > reach || rx < -reach || ry > reach || ry < -reach) continue;
                if (fx_dist_gt(rx, ry, reach)) continue;
                if (!cw_los(a->x, a->y, z, o->x, o->y, FIX2INT(o->z) + o->height / 2)) continue;
                actor_damage(k, a->hp / 3, src, a->angle, 10, a->status_fx, 0);
                actor_fx(SPR_PLASMA, o->x, o->y, o->z + INT2FIX(o->height / 2), 3);
            }
        }
        combat_shake(a->aux == PK_BFG ? 14 : 6);
        audio_sfx(SFX_EXPLODE);
    } else if (!direct && a->aux == PK_STICKER) {
        actor_splash(a->x, a->y, z, 24, a->hp, src, a->status_fx);
    }
    if (impact) actor_fx(impact, a->x, a->y, a->z, a->arg ? 3 : 2);
    if (a->aux == PK_SLIME) actor_fx(ART_BASE + ART_SPLAT_GREEN, a->x, a->y, a->z, 3);
    a->flags = 0;
}

static int projectile_hits_actor(int idx, fix16 nx, fix16 ny, int nz)
{
    DoomoActor *p = &doomo_actors[idx];
    int k;
#if defined(DOOMO_PLATFORM_GBA)
    /* Check only nearby bodies, retaining slot order for piercing and
     * same-tick impacts on overlapping actors. */
    uint8_t near[ACTOR_MAX];
    int j, count = actor_solid_candidates(near, nx, ny, p->radius, idx);
    for (j = 0; j < count; j++) {
        k = near[j];
#else
    for (k = 0; k < actor_end; k++) {
#endif
        DoomoActor *o = &doomo_actors[k];
        fix16 rr, ddx, ddy;
        int oz;
        if (k == idx || !(o->flags & AF_SHOOTABLE) || o->hp <= 0) continue;
        if (p->owner != PLAYER_OWNER && (k == p->owner ||
            (p->owner < ACTOR_MAX && doomo_actors[p->owner].type == o->type))) continue;
        if (p->frame == k + 1) continue;                    /* just pierced it */
        rr = INT2FIX(o->radius + p->radius);
        ddx = o->x - nx; ddy = o->y - ny;
        if (ddx > rr || ddx < -rr || ddy > rr || ddy < -rr) continue;
        oz = FIX2INT(o->z);
        /* Stacked floors and flying actors often overlap on the map.
         * Reject a vertical miss before the exact radial test. */
        if (nz < oz - p->radius || nz > oz + o->height + p->radius) continue;
        if (fx_dist_gt(ddx, ddy, rr)) continue;
        return k;
    }
    return -1;
}

static void projectile_tick(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    const ProjInfo *pi = &combat_proj_info[a->aux];
    fix16 nx, ny, nz;
    int cx, cy, fl, ce, hit;
    a->anim++;
    a->timer++;
    if (a->timer > 140 || (a->aux == PK_FLAME && a->timer > 14) ||
        (a->aux == PK_GRENADE && a->timer > 60) ||
        ((a->aux == PK_GLITTER || a->aux == PK_WATER) && a->owner == PLAYER_OWNER &&
         combat_ws.behaviour == WB_STREAM && a->timer > 16)) {
        if (a->aux == PK_BUBBLE || a->aux == PK_STICKER || a->arg) projectile_explode(idx, 0);
        else a->flags = 0;
        return;
    }
    /* homing (orbs, homing mod) */
    if (a->target >= 0 || (a->status_fx & WFX_HOMING)) {
        fix16 tx = 0, ty = 0;
        int tz = 0, have = 0;
        if (a->target == TARGET_PLAYER || (a->owner != PLAYER_OWNER && a->target == NO_TARGET)) {
            combat_player_eye(&tx, &ty, &tz); tz -= 12; have = 1;
        } else if (a->target >= 0 && a->target < ACTOR_MAX &&
                   (doomo_actors[a->target].flags & AF_SHOOTABLE)) {
            DoomoActor *t = &doomo_actors[a->target];
            tx = t->x; ty = t->y; tz = FIX2INT(t->z) + t->height / 2; have = 1;
        } else if (a->owner == PLAYER_OWNER && (a->anim & 7) == 0) {
            /* pick the nearest demon ahead */
            int k, best = -1;
            fix16 bd = INT2FIX(8 * CELLU);
            for (k = 0; k < actor_end; k++) {
                DoomoActor *o = &doomo_actors[k];
                fix16 d, rx, ry;
                if (!(o->flags & AF_SHOOTABLE) || !IS_DEMON(o->type) || o->hp <= 0) continue;
                rx = o->x - a->x; ry = o->y - a->y;
                /* Far actors cannot beat the current best, even after rounding. */
                if (rx >= bd || rx <= -bd || ry >= bd || ry <= -bd) continue;
                d = fx_dist(rx, ry);
                if (d < bd && (FIXMUL(rx, a->vx) + FIXMUL(ry, a->vy)) > 0) { bd = d; best = k; }
            }
            if (best >= 0) a->target = (int16_t)best;
        }
        if (have && a->timer > 4) {
            int cur = fx_atan2(a->vy, a->vx), want = fx_atan2(ty - a->y, tx - a->x);
            int diff = ((want - cur + 2048) & DOOMO_ANG_MASK) - 2048;
            fix16 sp = fx_dist(a->vx, a->vy);
            int turn = a->aux == PK_ORB ? 40 : 60;
            cur += DOOMO_CLAMP(diff, -turn, turn);
            a->vx = FIXMUL(fx_cos(cur), sp);
            a->vy = FIXMUL(fx_sin(cur), sp);
            a->angle = (int16_t)cur;
            if (FIX2INT(a->z) < tz) a->vz += INT2FIX(1) / 4; else a->vz -= INT2FIX(1) / 4;
            a->vz = DOOMO_CLAMP(a->vz, -INT2FIX(4), INT2FIX(4));
        }
    }
    /* floaty bubbles slow down and drift up */
    if (a->aux == PK_BUBBLE) {
        a->vx = a->vx * 15 / 16;
        a->vy = a->vy * 15 / 16;
        a->vz = INT2FIX(1) / 3 + (fx_sin(a->anim * 120) >> 2);
    }
    if (pi->gravity) a->vz -= GRAVITY_FX * pi->gravity / 16;
    nx = a->x + a->vx;
    ny = a->y + a->vy;
    nz = a->z + a->vz;
    cx = FIX2INT(nx) / CELLU;
    cy = FIX2INT(ny) / CELLU;
    /* actors */
    hit = projectile_hits_actor(idx, nx, ny, FIX2INT(nz));
    if (hit >= 0) {
        DoomoActor *o = &doomo_actors[hit];
        int src = a->owner == PLAYER_OWNER ? PLAYER_OWNER : a->owner;
        int head = a->owner == PLAYER_OWNER && FIX2INT(nz) > FIX2INT(o->z) + o->height * 3 / 4;
        a->x = nx; a->y = ny; a->z = nz;
        actor_damage(hit, a->hp, src, a->angle, a->cooldown, a->status_fx, head);
        if (a->status_fx & WFX_PIERCE && a->strafe-- > -2) {
            a->frame = (uint8_t)(hit + 1);
            actor_fx(pi->impact, nx, ny, nz, 2);
            return;
        }
        if (a->aux == PK_PLUSH && a->strafe > 0) {      /* plushies bounce off demons */
            a->strafe--;
            a->vx = -a->vx / 2; a->vy = -a->vy / 2; a->vz = INT2FIX(5);
            a->frame = (uint8_t)(hit + 1);
            audio_sfx(SFX_SQUEAK);
            return;
        }
        projectile_explode(idx, 1);
        return;
    }
    /* the player */
    if (a->owner != PLAYER_OWNER && doomo_player.hp > 0) {
        fix16 ddx = doomo_player.x - nx, ddy = doomo_player.y - ny;
        fix16 rr = INT2FIX(PLAYER_RADIUS + a->radius);
        int pz = FIX2INT(doomo_player.z), z = FIX2INT(nz);
        if (ddx < rr && ddx > -rr && ddy < rr && ddy > -rr && fx_dist_lt(ddx, ddy, rr) &&
            z >= pz - a->radius && z <= pz + DOOMO_PLAYER_HEIGHT + a->radius) {
            int from = fx_atan2(-a->vy, -a->vx);
            combat_hurt_player(a->hp, from, a->aux == PK_SLIME ? 6 : 4, a->owner);
            a->x = nx; a->y = ny; a->z = nz;
            if (a->arg) { a->arg = (uint8_t)(a->arg / 2); a->hp = (int16_t)(a->hp / 3); }
            projectile_explode(idx, 1);
            return;
        }
    }
    /* world */
    fl = cw_floor(cx, cy);
    ce = cw_ceil(cx, cy);
    if (cw_solid(cx, cy) || FIX2INT(nz) < fl || FIX2INT(nz) > ce) {
        if (a->strafe > 0 && a->aux != PK_STICKER) {
            /* bounce: find which component crossed */
            int ocx = FIX2INT(a->x) / CELLU, ocy = FIX2INT(a->y) / CELLU;
            a->strafe--;
            if (FIX2INT(nz) < fl && !cw_solid(cx, cy) && ocx == cx && ocy == cy) {
                a->vz = -a->vz / 2;
                a->vx = a->vx * 3 / 4; a->vy = a->vy * 3 / 4;
                a->z = INT2FIX(fl + 1);
            } else {
                if (cx != ocx && (cw_solid(cx, ocy) || cw_floor(cx, ocy) > FIX2INT(nz))) a->vx = -a->vx;
                if (cy != ocy && (cw_solid(ocx, cy) || cw_floor(ocx, cy) > FIX2INT(nz))) a->vy = -a->vy;
                if (cx != ocx && cy != ocy && !cw_solid(cx, ocy) && !cw_solid(ocx, cy)) { a->vx = -a->vx; a->vy = -a->vy; }
                if (FIX2INT(nz) > ce) a->vz = -a->vz / 2;
            }
            a->frame = 0;
            if (a->aux == PK_PLUSH) audio_sfx(SFX_SQUEAK);
            return;
        }
        if (a->aux == PK_STICKER && a->state == 0) {
            /* stick to the wall, pop a moment later */
            a->state = 1;
            a->vx = a->vy = a->vz = 0;
            a->timer = 120;
            return;
        }
        if (a->aux == PK_GRENADE && FIX2INT(nz) < fl && !cw_solid(cx, cy)) {
            a->vz = 0; a->vx = 0; a->vy = 0; a->z = INT2FIX(fl);
            return;
        }
        projectile_explode(idx, 0);
        return;
    }
    a->x = nx; a->y = ny; a->z = nz;
    if (pi->trail && (a->anim & 3) == 0) actor_fx(pi->trail, a->x - a->vx, a->y - a->vy, a->z, 3);
}

/* ---- effects ----------------------------------------------------------------------- */
static void effect_tick(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    int frames;
    a->timer++;
    a->x += a->vx; a->y += a->vy; a->z += a->vz;
    if (a->spr >= ART_BASE) frames = actor_art_frames(a->spr - ART_BASE) * 4;
    else frames = sprite_frames(a->spr);
    if (frames <= 0) frames = 1;
    if (a->timer >= frames * a->cooldown + (a->hp > 0 ? a->hp : 0)) a->flags = 0;
}

static void gib_tick(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    int fl;
    a->timer++;
    if (--a->hp <= 0) { a->flags = 0; return; }
    if (a->vx || a->vy || a->vz || a->z > INT2FIX(cw_floor(FIX2INT(a->x) / CELLU, FIX2INT(a->y) / CELLU))) {
        fix16 nx = a->x + a->vx, ny = a->y + a->vy;
        if (cw_solid(FIX2INT(nx) / CELLU, FIX2INT(ny) / CELLU)) { a->vx = -a->vx / 2; a->vy = -a->vy / 2; }
        else { a->x = nx; a->y = ny; }
        a->vz -= GRAVITY_FX;
        a->z += a->vz;
        fl = cw_floor(FIX2INT(a->x) / CELLU, FIX2INT(a->y) / CELLU);
        if (a->z <= INT2FIX(fl)) {
            a->z = INT2FIX(fl);
            if (a->vz < -INT2FIX(3)) { a->vz = -a->vz / 3; a->vx /= 2; a->vy /= 2; }
            else { a->vz = 0; a->vx = 0; a->vy = 0; }
        }
    }
}

/* ---- damage, death, gore ----------------------------------------------------------- */
int combat_gore_style(void)
{
    int g = opt_get(OPT_GORE);
    if (opt_get(OPT_CHEAT_CONFETTI) || opt_get(OPT_CHEAT_CUTE_DEMONS)) return WSTYLE_CUTE;
    if (opt_get(OPT_BLOOD_COLOR) >= 2) return WSTYLE_CUTE;            /* rainbow / confetti */
    if (g == GORE_MIXED) return WSTYLE_BRUTAL;               /* + the cute fx, see combat_gore_mixed() */
    if (combat_feel() > 1) return WSTYLE_BRUTAL;            /* Brutal combat feel = brutal gore */
    if (g == GORE_CUTE) return WSTYLE_CUTE;
    if (g == GORE_BRUTAL) return WSTYLE_BRUTAL;
    return combat_ws.gore;
}

/* "Cute + Gore": every kill / hit throws the cute confetti AND the blood. */
int combat_gore_mixed(void)
{
    return opt_get(OPT_GORE) == GORE_MIXED && combat_gore_style() != WSTYLE_CUTE;
}

void actor_gore(int idx, int overkill)
{
    DoomoActor *a = &doomo_actors[idx];
    int style = combat_gore_style();
    int amount = 1 + opt_get(OPT_CONFETTI_AMOUNT);       /* 1..3 */
    fix16 cz = a->z + INT2FIX(a->height / 2);
    int k, n;
    int mixed = combat_gore_mixed();
    if (style == WSTYLE_CUTE || mixed) {
        actor_fx(SPR_CONFETTI, a->x, a->y, cz, 3);
        actor_fx(SPR_HEARTS, a->x, a->y, a->z + INT2FIX(a->height * 3 / 4), 4);
        n = (overkill ? 4 : 2) * amount;
        if (mixed) n = n / 2 + 1;                           /* share the effect pool with the gibs */
        for (k = 0; k < n; k++) {
            int ang = rng_range(&doomo_rng, 4096);
            int sp = 1 + rng_range(&doomo_rng, 3);
            actor_gib(k & 1 ? SPR_STUFFING : SPR_CONFETTI, a->x, a->y, cz,
                      FIXMUL(fx_cos(ang), INT2FIX(sp)), FIXMUL(fx_sin(ang), INT2FIX(sp)),
                      INT2FIX(4 + rng_range(&doomo_rng, 5)));
        }
        if (amount >= 3) actor_fx(SPR_SPARKLE, a->x, a->y, cz + INT2FIX(8), 3);
        audio_sfx(SFX_CONFETTI);
        if (overkill && !mixed) {
            a->spr = SPR_CORPSE_CUTE;
            audio_sfx(SFX_SQUEAK);
        }
    }
    if (style != WSTYLE_CUTE) {
        int green = opt_get(OPT_BLOOD_COLOR) == 1;
        actor_fx(green ? ART_BASE + ART_SPLAT_GREEN : SPR_BLOOD_SPRAY, a->x, a->y, cz, 3);
        n = overkill ? 7 : 3;
        if (combat_feel() > 1) { n = overkill ? 12 : 5; combat_shake(overkill ? 5 : 2); }
        for (k = 0; k < n; k++) {
            int ang = rng_range(&doomo_rng, 4096);
            int sp = 1 + rng_range(&doomo_rng, overkill ? 5 : 3);
            actor_gib(green ? ART_BASE + ART_SLIME : SPR_GIBS, a->x, a->y, cz,
                      FIXMUL(fx_cos(ang), INT2FIX(sp)), FIXMUL(fx_sin(ang), INT2FIX(sp)),
                      INT2FIX(4 + rng_range(&doomo_rng, 6)));
        }
        if (overkill) {
            actor_fx(SPR_GIBS, a->x, a->y, cz, 3);
            a->spr = SPR_CORPSE_BRUTAL;
            unlock_grant(562);
        }
        audio_sfx(SFX_SPLAT);
    }
}

static void barrel_explode(int idx)
{
    DoomoActor *a = &doomo_actors[idx];
    int z = FIX2INT(a->z) + 16;
    a->flags = 0;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    solid_refresh((unsigned)idx);
#endif
    actor_fx(combat_gore_style() == WSTYLE_CUTE ? SPR_CONFETTI : SPR_EXPLOSION, a->x, a->y,
             INT2FIX(z), 3);
    actor_fx(ART_BASE + ART_SPLAT_GREEN, a->x, a->y, a->z, 4);
    actor_splash(a->x, a->y, z, 96, 60, -1, WFX_BURN);
    combat_shake(8);
    audio_sfx(SFX_EXPLODE);
}

int actor_damage(int idx, int dmg, int src, int angle, int knock, int fx, int headshot)
{
    DoomoActor *a;
    const DemonInfo *di;
    int overkill, mass;
    if (idx < 0 || idx >= ACTOR_MAX) return 0;
    a = &doomo_actors[idx];
    if (!(a->flags & AF_SHOOTABLE) || a->hp <= 0) return 0;
    if (a->type == THING_PROP_BARREL) {
        a->hp = (int16_t)(a->hp - dmg);
        if (a->hp <= 0) barrel_explode(idx);
        return a->hp <= 0;
    }
    if (!IS_DEMON(a->type)) return 0;
    di = DEMON(a->type);
    if (a->state == AST_PHASE || a->state == AST_APPEAR) return 0;    /* invulnerable moments */
    /* holy and charm effects */
    if (fx & WFX_HOLY) {
        int mul = src == PLAYER_OWNER ? combat_ws.holy : 24;
        dmg = dmg * DOOMO_MAX(mul, 24) / 16;
        if ((a->anim & 3) == 0) actor_fx(SPR_HOLY_SPLASH, a->x, a->y, a->z + INT2FIX(a->height / 2), 2);
    }
    if (headshot) dmg = dmg * (src == PLAYER_OWNER ? combat_ws.crit : 24) / 16;
    if ((fx & WFX_CHARM) && !(a->flags & AF_BOSS) && rng_chance(&doomo_rng, 35)) {
        a->status_fx |= ST_CHARMED;
        a->aux = 30;                                    /* ~240 ticks */
        a->target = NO_TARGET;
    }
    if (fx & WFX_FREEZE) { a->status_fx |= ST_FROZEN; if (a->aux < 12) a->aux = 12; }
    if (fx & WFX_BURN) { a->status_fx |= ST_BURN; if (a->aux < 10) a->aux = 10; }
    a->hp = (int16_t)(a->hp - dmg);
    ai_flash[idx] = 3;
    /* knockback */
    mass = di->mass ? di->mass : 100;
    if (knock && !(a->flags & AF_BOSS)) {
        fix16 k = INT2FIX(knock) * 8 / mass;
        if (k > INT2FIX(12)) k = INT2FIX(12);
        a->vx += FIXMUL(fx_cos(angle), k);
        a->vy += FIXMUL(fx_sin(angle), k);
    }
    if (a->state == AST_IDLE) demon_wake(idx);
    /* infighting: hurt by another demon -> go after it */
    if (src >= 0 && src < ACTOR_MAX && src != idx && IS_DEMON(doomo_actors[src].type) &&
        doomo_actors[src].type != a->type && !(a->status_fx & ST_CHARMED)) {
        a->target = (int16_t)src;
        a->status_fx |= ST_ANGRY;
    }
    if (a->hp <= 0) {
        overkill = -a->hp >= (combat_feel() > 1 ? di->hp / 3 : di->hp / 2 + 10) || dmg >= 120;
        a->state = AST_DYING;
        a->timer = 0;
        a->flags &= (uint8_t)~(AF_SOLID | AF_SHOOTABLE);
        /* Hitstop can delay the next player tick. Retire the target now
         * so neither the HUD nor a recycled slot keeps the old lock. */
        if (doomo_player.lock_target == idx) doomo_player.lock_target = -1;
        a->vz = INT2FIX(3);
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
        solid_refresh((unsigned)idx);
#endif
        actor_gore(idx, overkill);
        audio_sfx(SFX_DEMON_DIE);
        combat_on_kill(idx, src == PLAYER_OWNER, headshot);
        return 1;
    }
    if (rng_range(&doomo_rng, 256) < di->pain && a->state != AST_CHARGE && a->state != AST_WINDUP) {
        a->state = AST_PAIN;
        a->timer = 0;
        if ((a->anim & 1) == 0) audio_sfx(SFX_DEMON_PAIN);
    }
    return 0;
}

void actor_splash(fix16 x, fix16 y, int z, int radius, int dmg, int src, int fx)
{
    int k;
    if (radius <= 0) return;
    for (k = 0; k < actor_end; k++) {
        DoomoActor *o = &doomo_actors[k];
        fix16 d, rx, ry;
        int dd, ax, ay, reach;
        if (!(o->flags & AF_SHOOTABLE) || o->hp <= 0) continue;
        if (z > FIX2INT(o->z) + o->height + radius || z < FIX2INT(o->z) - radius) continue;
        rx = o->x - x; ry = o->y - y;
        reach = radius + o->radius;
        ax = FIX2INT(rx); ay = FIX2INT(ry);
        /* Splash uses whole-world distance, not a strict fixed radius.
         * Retain the fractional fringe, including the extra negative
         * floor unit, before the unchanged exact falloff calculation. */
        if (ax > reach || ax < -reach - 1 || ay > reach || ay < -reach - 1) continue;
        d = fx_dist(rx, ry);
        dd = FIX2INT(d) - o->radius;
        if (dd < 0) dd = 0;
        if (dd > radius) continue;
        actor_damage(k, dmg * (radius - dd * 3 / 4) / radius, src, fx_atan2(o->y - y, o->x - x),
                     dmg / 4, fx, 0);
    }
    /* the player takes reduced splash from their own explosions */
    if (doomo_player.hp > 0) {
        fix16 d = fx_dist(doomo_player.x - x, doomo_player.y - y);
        int dd = FIX2INT(d) - PLAYER_RADIUS, pz = FIX2INT(doomo_player.z);
        if (dd < 0) dd = 0;
        if (dd <= radius && z <= pz + DOOMO_PLAYER_HEIGHT + radius && z >= pz - radius) {
            int pd = dmg * (radius - dd * 3 / 4) / radius;
            if (src == PLAYER_OWNER) pd = pd / 3;
            if (pd > 0) combat_hurt_player(pd, fx_atan2(y - doomo_player.y, x - doomo_player.x),
                                           dmg / 6 + 2, src == PLAYER_OWNER ? -1 : src);
        }
    }
}

void actor_event(int tag)
{
    int i;
    for (i = 0; i < actor_end; i++) {
        DoomoActor *a = &doomo_actors[i];
        if (!(a->flags & AF_USED) || a->state != AST_DORMANT || a->arg != tag) continue;
        a->state = AST_APPEAR;
        a->timer = 0;
        a->target = TARGET_PLAYER;
        actor_fx(SPR_PUFF, a->x, a->y, a->z + INT2FIX(a->height / 3), 3);
        actor_fx(SPR_SPARKLE, a->x, a->y, a->z + INT2FIX(a->height), 3);
    }
}

int actor_demons_alive(int limit)
{
    int i, n = 0;
    for (i = 0; i < actor_end; i++) {
        const DoomoActor *a = &doomo_actors[i];
        /* appearing and phase-changing demons count; dormant ones wait */
        if ((a->flags & AF_USED) && IS_DEMON(a->type) && a->hp > 0 && a->state != AST_DYING &&
            a->state != AST_DEAD && a->state != AST_DORMANT && ++n == limit)
            break;
    }
    return n;
}

int actor_kill_group_alive(int arg)
{
    int i, n = 0;
    for (i = 0; i < actor_end; i++) {
        const DoomoActor *a = &doomo_actors[i];
        if ((a->flags & AF_USED) && IS_DEMON(a->type) && (a->tflags & THF_KILL_EVENT) &&
            a->arg == arg && a->hp > 0 && a->state != AST_DYING && a->state != AST_DEAD)
            n++;
    }
    return n;
}

/* ---- per-tick update ------------------------------------------------------------------- */
#ifdef DOOMO_HITCHECK
/* the tests' build walks over the slots without a turn as well */
static void still_walk(int from, int to)
{
    for (; from < to; from++) {
        const DoomoActor *a = &doomo_actors[from];
        if (!(a->flags & AF_USED)) continue;
        if (IS_DEMON(a->type) || a->type == AK_PROJECTILE || a->type == AK_EFFECT || a->type == AK_GIB) actor_still_bad++;
        still_anim[from]++;
    }
}

static void still_check(void)
{
    int i;
    for (i = 0; i < actor_end; i++) {
        const DoomoActor *a = &doomo_actors[i];
        if (!(a->flags & AF_USED) || IS_DEMON(a->type) || a->type == AK_PROJECTILE || a->type == AK_EFFECT ||
            a->type == AK_GIB) continue;
        actor_still_hits++;
        if ((uint16_t)(a->anim + still_clock) != still_anim[i]) actor_still_bad++;
    }
}
#endif

void actors_tick(void)
{
    unsigned word;
#ifdef DOOMO_HITCHECK
    int walked = 0;
#endif
    while (actor_end && !(doomo_actors[actor_end - 1].flags & AF_USED)) actor_end--;
    still_clock++;
    for (word = 0; word < (ACTOR_MAX + 31) / 32; word++) {
        uint32_t ahead = 0xFFFFFFFFu, bits;
        /* Reload the bits after each turn. A projectile or demon spawned
         * into a later slot still gets its own in this same tick. */
        while ((bits = actor_turns[word] & ahead) != 0) {
            const uint32_t low = bits & (0u - bits);
            const int i = (int)word * 32 + LOW_BIT_INDEX(low);
            DoomoActor *a = &doomo_actors[i];
            ahead = ~(low | (low - 1u));
            turn_slot = (uint8_t)i;
#ifdef DOOMO_HITCHECK
            still_walk(walked, i);
            walked = i + 1;
#endif
            if (!(a->flags & AF_USED)) { actor_turns[word] &= ~low; continue; }
            if (IS_DEMON(a->type)) {
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
                if (demon_rests(i, a)) continue;
#endif
                demon_think(i);
            } else if (a->type == AK_PROJECTILE) projectile_tick(i);
            else if (a->type == AK_EFFECT) effect_tick(i);
            else gib_tick(i);
        }
    }
    turn_slot = ACTOR_MAX;
#ifdef DOOMO_HITCHECK
    still_walk(walked, actor_end);
    still_check();
#endif
}

/* ---- images for billboards ------------------------------------------------------------- */
int actor_demon_frame(const DoomoActor *a)
{
    switch (a->state) {
    case AST_WINDUP: case AST_MELEE: return DFRAME_ATTACK;
    case AST_PAIN: case AST_PHASE: return DFRAME_PAIN;
    case AST_CHARGE: return (a->anim / 3) & 1 ? DFRAME_ATTACK : DFRAME_WALK1;
    case AST_DYING: return DFRAME_DEATH0 + DOOMO_MIN(a->timer / 5, 3);
    case AST_DEAD: return DFRAME_DEATH3;
    case AST_IDLE: return (a->anim / 16) & 1 ? DFRAME_WALK0 : DFRAME_WALK1;
    default: return (a->anim / 7) & 1 ? DFRAME_WALK1 : DFRAME_WALK0;
    }
}

const DoomoImage *actor_image(const DoomoActor *a, int *flags, int *scale, int *zoff)
{
    const DoomoImage *img;
    int sflags = 0, frames, f, anim;
    *flags = 0;
    *zoff = 0;
    *scale = 256;
    if (IS_DEMON(a->type)) {
        const DemonInfo *di = DEMON(a->type);
        int idx = (int)(a - doomo_actors);
        if (a->state == AST_DORMANT) return NULL;
        if (a->spr == SPR_CORPSE_CUTE || a->spr == SPR_CORPSE_BRUTAL) {
            if (a->state == AST_DYING && a->timer < 6) img = sprite_image(di->spr, DFRAME_DEATH0);
            else img = sprite_image(a->spr, 0);
            *scale = 300;
            *flags = BB_SHADOW;
            return img;
        }
        img = sprite_image(di->spr, actor_demon_frame(a));
        *scale = di->scale;
        if (opt_get(OPT_CHEAT_TINY_DEMONS)) *scale = *scale * 3 / 5;
        sflags = sprite_flags(di->spr);
        if (sflags & SPRF_TRANSLUCENT) *flags |= BB_TRANSLUCENT;
        if (a->state < AST_DYING) *flags |= BB_SHADOW;
        if (a->state == AST_APPEAR) *flags |= (a->timer & 2) ? BB_TRANSLUCENT : 0;
        if (idx >= 0 && idx < ACTOR_MAX && ai_flash[idx]) *flags |= BB_FULLBRIGHT;
        if (a->state == AST_WINDUP && a->timer >= 8) *flags |= BB_FULLBRIGHT;
        return img;
    }
    if (a->type == AK_PROJECTILE) {
        const ProjInfo *pi = &combat_proj_info[a->aux];
        if (a->spr >= ART_BASE) {
            img = actor_art_image(a->spr - ART_BASE, a->anim / 3);
        } else {
            frames = sprite_frames(a->spr);
            img = sprite_image(a->spr, frames > 0 ? (a->anim / 3) % frames : 0);
        }
        *scale = pi->scale;
        if (a->aux == PK_FLAME) *scale = pi->scale + a->timer * 30;
        if (a->aux == PK_GLITTER || a->aux == PK_WATER) *scale = pi->scale + a->timer * 14;
        if (pi->fullbright) *flags |= BB_FULLBRIGHT;
        if (a->aux == PK_BUBBLE) *flags |= BB_TRANSLUCENT;
        *zoff = -(img->h * *scale / 512);
        return img;
    }
    if (a->type == AK_EFFECT || a->type == AK_GIB) {
        if (a->spr >= ART_BASE) {
            img = actor_art_image(a->spr - ART_BASE, a->timer / 4);
            *scale = 300;
        } else {
            sflags = sprite_flags(a->spr);
            frames = sprite_frames(a->spr);
            if (a->type == AK_GIB) f = a->strafe % (frames > 0 ? frames : 1);
            else f = frames > 0 ? DOOMO_MIN(a->timer / (a->cooldown ? a->cooldown : 1), frames - 1) : 0;
            img = sprite_image(a->spr, f);
            *scale = a->type == AK_GIB ? 160 : 300;
            if (sflags & SPRF_FULLBRIGHT) *flags |= BB_FULLBRIGHT;
            if (a->spr == SPR_PUFF) *flags |= BB_TRANSLUCENT;
        }
        if (a->type == AK_EFFECT) {
            *zoff = -(img->h * *scale / 512);
            /* All renderers need to distinguish transient impact art from
             * projectiles and ordinary actors when bounding near effects. */
            *flags |= BB_EFFECT;
        }
        return img;
    }
    if (!a->spr) return NULL;
    sflags = sprite_flags(a->spr);
    frames = sprite_frames(a->spr);
    anim = (uint16_t)(a->anim + still_clock);
    f = (sflags & SPRF_LOOP) && frames > 1 ? (anim / 8) % frames : 0;
    img = sprite_image(a->spr, f);
    if (a->flags & AF_PICKUP) {
        *scale = 300;
        *zoff = 4 + ui_wave(anim, 48, 3);
        *flags = BB_SHADOW;
        if (sflags & SPRF_FULLBRIGHT) *flags |= BB_FULLBRIGHT;
        if (a->type == THING_SOUL_ORB || a->type == THING_KEY_RED || a->type == THING_KEY_BLUE)
            *flags |= BB_FULLBRIGHT;
        return img;
    }
    switch (a->type) {
    case THING_PROP_TREE: *scale = 640; break;
    case THING_PROP_LAMP: *scale = 520; break;
    case THING_PROP_FOUNTAIN: *scale = 420; break;
    case THING_PROP_BARREL: *scale = 380; break;
    case THING_PROP_TORCH: *scale = 380; break;
    case THING_VAPE_PORTAL: *scale = 430; break;
    case THING_PROP_SKULLS: *scale = 360; break;
    default: *scale = 380; break;
    }
    *flags = BB_SHADOW;
    if (sflags & SPRF_FULLBRIGHT) *flags |= BB_FULLBRIGHT;
    return img;
}

/* ---- names for galleries ------------------------------------------------------------------ */
const char *combat_demon_name(int thing_type)
{
    return IS_DEMON(thing_type) ? DEMON(thing_type)->name : "";
}

const char *combat_demon_blurb(int thing_type)
{
    return IS_DEMON(thing_type) ? DEMON(thing_type)->blurb : "";
}
