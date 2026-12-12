/* combat_bot.c - the debug autopilot (owner: action). It plays a level by
 * itself for tests (core/tests/test_combat.c) and attract modes: a BFS
 * over the cell grid (step-up, drops, crouch height, doors and keys,
 * lifts, avoiding lava) picks the next cell toward the goal - the exit,
 * else a key, else the nearest demon (to clear kill-events), else an
 * unfired trigger - and it turns to and shoots any demon it can see.
 * Fills the same CombatCtl the pad does, so it exercises the real code.
 * Only linked into a build that calls combat_autopilot().
 *
 * (H10) The BFS's scratch area holds data only inside one plan() call,
 * which runs in an update (combat_tick). On the GBA, where every byte of
 * .bss is EWRAM, it is not a static: it is the raycaster's clip
 * checkpoints in the arena (gba/src/bigbuf.c gba_bot_work), which hold
 * data only inside plat_view3d(), a draw; plan() claims them first.
 * Elsewhere it is three statics, as before (the PS1's ps1/tools/
 * ovl_plan.py BORROW lends their sections to the house group by name).
 */
#include "combat_int.h"
#include "combat_bot_grid.h"
#include "combat_bot_byte.h"
#include <string.h>

#define BOT_Q          768
#define BOT_CELL_BYTES (DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H)
#define BOT_DIR_BYTES  (BOT_CELL_BYTES / 2)   /* native/PS1 reference nibbles */
#define BOT_BITS_BYTES (BOT_CELL_BYTES / 8)   /* reference/reach bitmap */
/* Full bytes + original ring queue fit the EXISTING 6720-byte
 * renderer clip area. No change to its allocation or to EWRAM use. */
DOOMO_STATIC_ASSERT(BOT_CELL_BYTES + BOT_Q * 2 == 5632, bot_work_is_5632);

#if defined(DOOMO_PLATFORM_GBA)
extern uint8_t gba_bot_work[];                         /* gba/src/bigbuf.c */
void gba_bot_claim(void);
#define BOT_CELLS gba_bot_work
#define BOT_QUEUE ((uint16_t *)(void *)(gba_bot_work + BOT_CELL_BYTES))
#else
static uint8_t  first_dir[BOT_DIR_BYTES];
static uint8_t  target_bits[BOT_BITS_BYTES];
static uint16_t queue[BOT_Q];
#define BOT_DIR   first_dir
#define BOT_BITS  target_bits
#define BOT_QUEUE queue
#if defined(DOOMO_HITCHECK)
static uint8_t bot_test_cells[BOT_CELL_BYTES];
#define BOT_CELLS bot_test_cells
#endif
#endif

static int      bot_on;
static int      way_x = -1, way_y = -1, replan_t, stuck_t, unstick_t, strafe_dir = 1;
static fix16    last_x, last_y;
static int      wait_lift;

static const int8_t ddx[4] = { 1, 0, -1, 0 };
static const int8_t ddy[4] = { 0, 1, 0, -1 };

static int goal_get(int i)
{
#if defined(DOOMO_PLATFORM_GBA)
    return BOT_CELLS[i] & 7;
#else
    return (BOT_DIR[i >> 1] >> ((i & 1) * 4)) & 15;
#endif
}
static void goal_set(int i, int v)
{
#if defined(DOOMO_PLATFORM_GBA)
    BOT_CELLS[i] = (uint8_t)v;
#else
    BOT_DIR[i >> 1] = (uint8_t)((BOT_DIR[i >> 1] & ~(15 << ((i & 1) * 4))) | (v << ((i & 1) * 4)));
#endif
}
#if defined(DOOMO_HITCHECK) && !defined(DOOMO_PLATFORM_GBA)
static void expand_test_goals(void)
{
    unsigned i;
    for (i = 0; i < BOT_CELL_BYTES; ++i)
        BOT_CELLS[i] = (uint8_t)goal_get((int)i);
}
#endif

static void floor_range(int cx, int cy, int *lo, int *hi)
{
    if (!map_lift_range(&doomo_map, cx, cy, lo, hi)) *lo = *hi = cw_floor(cx, cy);
}

/* Only the BFS calls this, after bounds checking both tile coordinates.
 * Passing direct live-map cells avoids two safe-lookup calls per edge and
 * lets the caller reuse the source cell across all four neighbours. */
static int passable(int cx, int cy, int nx, int ny,
                    const DoomoCell *cur, const DoomoCell *n, int allow_lava)
{
    int f0lo, f0hi, f1lo, f1hi, ceil;
    if (n->wall) return 0;
    if ((n->flags & CELL_LAVA) && !allow_lava) return 0;
    if (n->flags & CELL_DOOR) {
        int open = map_door_open(&doomo_map, nx, ny);
        if (n->tag >= DOOMO_DOOR_TAG_REMOTE && open < 200) return 0;
        if (n->tag == DOOMO_DOOR_TAG_RED && !(doomo_player.keys & 1) && open < 200) return 0;
        if (n->tag == DOOMO_DOOR_TAG_BLUE && !(doomo_player.keys & 2) && open < 200) return 0;
        /* the door's open height (map.c's door mover; the definition's
         * cells are not readable on every platform, map.h) */
        ceil = map_door_top(&doomo_map, nx, ny);
        if (!ceil) ceil = cw_ceil(nx, ny);
    } else {
        /* Static map cells (most of the level) don't have animated
         * height. Their packed 8-byte cell already contains the same
         * height cw_ceil would calculate; avoid a second map lookup. */
        ceil = n->ceil_tex == DOOMO_TEX_SKY ? SKY_CEIL
                                             : n->ceil_h * DOOMO_HEIGHT_STEP;
    }
    /* The old path called map_lift_range() twice for every BFS edge;
     * even a normal tile made that function inspect the whole mover
     * table before consulting cw_floor(). On huge dungeon maps that
     * dominated GBA autopilot CPU time. Only actual lifts need it.
     * Keep the exact dynamic floor range for moving lifts and the
     * ordinary cell height for every other tile. No cached map data. */
    if (cur->flags & CELL_LIFT) floor_range(cx, cy, &f0lo, &f0hi);
    else f0lo = f0hi = cur->floor_h * DOOMO_HEIGHT_STEP;
    if (n->flags & CELL_LIFT) floor_range(nx, ny, &f1lo, &f1hi);
    else f1lo = f1hi = n->floor_h * DOOMO_HEIGHT_STEP;
    if (f1lo - f0hi > DOOMO_STEP_UP) return 0;
    if (ceil - DOOMO_MAX(f1lo, f0lo) < DOOMO_CROUCH_HEIGHT) return 0;
    return 1;
}

#if defined(DOOMO_PLATFORM_GBA)
/* A complete lava-permitted flood encloses every route from any cell
 * it reached. This remains true after live edits as long as none of the
 * edges leading out of that set are passable. Store the outside cell and
 * its four possible inside neighbours together in one 16-bit entry. */
enum { BOT_FRINGE = 512 };
DOOMO_STATIC_ASSERT(DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H <= 4096, bot_fringe_cell_fits);
static struct {
    const DoomoMapDef *def;
    int w, h, count, valid;
    uint8_t bits[BOT_BITS_BYTES];
    uint16_t fringe[BOT_FRINGE];
} reach;
static int use_reach, frontier_full;

static int reached(int i)
{
    return (reach.bits[i >> 3] >> (i & 7)) & 1;
}

static void remember_reach(int allow_lava)
{
    int w = doomo_map.w, h = doomo_map.h, i = 0, x, y, count = 0;
    reach.valid = 0;
    /* Materialize the reach bitmap only for a complete enclosed flood. */
    for (i = 0; i < (w * h + 7) / 8; ++i)
        reach.bits[i] = bot_bytes_pack(BOT_CELLS + i * 8, bot_seen_bit(allow_lava));
    i = 0;
    for (y = 0; y < h; ++y) {
        for (x = 0; x < w; ++x, ++i) {
            int inside = 0;
            if (reached(i)) continue;
            if (x && reached(i - 1)) inside |= 1;
            if (y && reached(i - w)) inside |= 2;
            if (x + 1 < w && reached(i + 1)) inside |= 4;
            if (y + 1 < h && reached(i + w)) inside |= 8;
            if (!inside) continue;
            if (count == BOT_FRINGE) return;
            reach.fringe[count++] = (uint16_t)(i | (inside << 12));
        }
    }
    reach.count = count;
    reach.w = w;
    reach.h = h;
    reach.def = doomo_map.def;
    reach.valid = 1;
}

static int still_enclosed(int x, int y)
{
    int i, w = doomo_map.w;
    if (!reach.valid || reach.def != doomo_map.def || reach.w != w || reach.h != doomo_map.h)
        return 0;
    if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)reach.h || !reached(y * w + x))
        return 0;
    for (i = 0; i < reach.count; ++i) {
        unsigned entry = reach.fringe[i];
        int cell = entry & 4095;
        const DoomoCell *to = &doomo_map.cells[cell];
        int nx, ny;
        if (to->wall) continue;
        ny = cell / w;
        nx = cell - ny * w;
        if (((entry & 0x1000u) && passable(nx - 1, ny, nx, ny, to - 1, to, 1)) ||
            ((entry & 0x2000u) && passable(nx, ny - 1, nx, ny, to - w, to, 1)) ||
            ((entry & 0x4000u) && passable(nx + 1, ny, nx, ny, to + 1, to, 1)) ||
            ((entry & 0x8000u) && passable(nx, ny + 1, nx, ny, to + w, to, 1))) return 0;
    }
    return 1;
}
#endif

/* One prioritized BFS for ALL goals. Previously plan() ran a BFS for
 * health, exit, keys, demons, triggers and pickups separately (and retried
 * each across lava). A far-away or unreachable high-priority target thus
 * caused several complete map scans before choosing a waypoint.
 *
 * The GBA uses 5632 bytes of its existing 6720-byte clip arena:
 *   BOT_CELLS: byte priority (0 none, 1 health .. 6 pickup), bits 7/6 visited by safe/lava searches
 *   BOT_QUEUE: packed x(6) y(6) first-step(2), one 16-bit entry each.
 * Native/PS1 reference storage retains the old 4 KB layout.
 * One scan can find the shortest reachable path for each goal priority;
 * a second pass across lava is only needed if it can improve the priority.
 * This is *only* debug/demo autopilot routing, not enemy AI or the player's
 * collision/physics. The priority order and safe-before-lava preference
 * match the old planner. The GBA also retains the last complete flood's
 * boundary to check unreachable goals before the next search. */
static void mark1(int cx, int cy, int priority, int *earliest_priority)
{
    int i, old;
    if (cx < 0 || cy < 0 || cx >= doomo_map.w || cy >= doomo_map.h) return;
    i = cy * doomo_map.w + cx;
#if defined(DOOMO_PLATFORM_GBA)
    if (use_reach && !(reach.bits[i >> 3] & (1u << (i & 7)))) return;
#endif
    old = goal_get(i);
    if (!old || priority < old) goal_set(i, priority);
    if (priority < *earliest_priority) *earliest_priority = priority;
}

/* Pickups / demons over lava are targeted through safe adjacent tiles. */
static void mark(int cx, int cy, int priority, int *earliest_priority)
{
    int k;
    if (!(map_cell_safe(&doomo_map, cx, cy)->flags & CELL_LAVA)) {
        mark1(cx, cy, priority, earliest_priority);
        return;
    }
    for (k = 0; k < 8; k++) {
        static const int8_t ox[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
        static const int8_t oy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
        int nx = cx + ox[k], ny = cy + oy[k];
        const DoomoCell *c = map_cell_safe(&doomo_map, nx, ny);
        if (!c->wall && !(c->flags & CELL_LAVA)) mark1(nx, ny, priority, earliest_priority);
    }
}

/* Returns best reachable goal priority and its first move direction.
 * BFS order is identical to the old four-neighbour traversal, so the
 * chosen path for a given priority and lava rule remains shortest. */
#if !defined(DOOMO_PLATFORM_GBA)
static int bfs_priority_reference(int allow_lava, int *first_out, int earliest_priority,
                                  int *lava_frontier)
{
    int w = doomo_map.w, h = doomo_map.h;
    int px = FIX2INT(doomo_player.x) / CELLU, py = FIX2INT(doomo_player.y) / CELLU;
    int head = 0, tail = 0, start = py * w + px;
    int best_priority = 7, best_dir = -1;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
    /* The four grid neighbours differ from the current linear index
     * by fixed offsets. Preserve E,S,W,N visitation and queue order. */
    const int offset[4] = { 1, w, -1, -w };
#endif
#if defined(DOOMO_PLATFORM_GBA)
    frontier_full = 0;
#endif
    if (lava_frontier) *lava_frontier = 0;
    memset(BOT_BITS, 0, BOT_BITS_BYTES);
    BOT_BITS[start >> 3] |= (uint8_t)(1u << (start & 7));
    BOT_QUEUE[tail++] = (uint16_t)(px | (py << 6));
    while (head != tail) {
        int packed = BOT_QUEUE[head], cx = packed & 63, cy = (packed >> 6) & 63;
        int dir = (packed >> 12) & 3, c = cy * w + cx, k;
        const DoomoCell *cur = &doomo_map.cells[c];
        int priority = goal_get(c);
        if (++head == BOT_Q) head = 0;
        if (c != start && priority && priority < best_priority) {
            best_priority = priority;
            best_dir = dir;
            if (priority == earliest_priority) break; /* optimal priority found */
        }
        for (k = 0; k < 4; k++) {
            int nx = cx + ddx[k], ny = cy + ddy[k], ni, pass;
            int next = tail + 1;
            if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
            ni = c + offset[k];
#else
            ni = ny * w + nx;
#endif
            if (BOT_BITS[ni >> 3] & (1u << (ni & 7))) continue;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
            /* Most grid edges are static, so avoid a general call
             * with four coordinates and several mover checks. */
            pass = bot_static_edge(cur, &doomo_map.cells[ni], allow_lava);
            if (pass < 0)
#endif
                pass = passable(cx, cy, nx, ny, cur, &doomo_map.cells[ni], allow_lava);
            if (!pass) {
                /* A second, lava-permitted search cannot differ unless
                 * this search actually meets a non-wall lava neighbour.
                 * Record conservatively, even when its height/door also
                 * blocks entry. No cost on accepted ordinary edges. */
                if (lava_frontier && !doomo_map.cells[ni].wall &&
                    (doomo_map.cells[ni].flags & CELL_LAVA)) *lava_frontier = 1;
                continue;
            }
            if (next == BOT_Q) next = 0;
            if (next == head) {
#if defined(DOOMO_PLATFORM_GBA)
                frontier_full = 1;
#endif
                continue;
            }
            BOT_BITS[ni >> 3] |= (uint8_t)(1u << (ni & 7));
            BOT_QUEUE[tail] = (uint16_t)(nx | (ny << 6) | ((c == start ? k : dir) << 12));
            tail = next;
        }
    }
    *first_out = best_dir;
    return best_priority;
}
#endif

#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
/* Full-byte state removes the packed nibble shifts and masks from
 * every neighbour check. Keep the measured ARM traversal, E/S/W/N
 * ordering, exact dynamic passability and original ring capacity. */
#if defined(DOOMO_PLATFORM_GBA)
__attribute__((target("arm"), noinline))
#endif
static int bfs_priority(int allow_lava, int *first_out, int earliest_priority,
                        int *lava_frontier)
{
    int w = doomo_map.w, h = doomo_map.h;
    int px = FIX2INT(doomo_player.x) / CELLU, py = FIX2INT(doomo_player.y) / CELLU;
    int head = 0, tail = 0, start = py * w + px;
    int best_priority = 7, best_dir = -1;
#if defined(DOOMO_PLATFORM_GBA)
    frontier_full = 0;
#endif
    if (lava_frontier) *lava_frontier = 0;
    /* A separate bit per policy lets the lava retry start empty
     * without clearing any of the safe-search visit flags. */
    const unsigned seen = bot_seen_bit(allow_lava);
    BOT_CELLS[start] |= (uint8_t)seen;
    BOT_QUEUE[tail++] = (uint16_t)(px | (py << 6));
    while (head != tail) {
        unsigned packed = BOT_QUEUE[head];
        int cx = (int)(packed & 63u), cy = (int)((packed >> 6) & 63u);
        int dir = (int)((packed >> 12) & 3u), c = cy * w + cx;
        const DoomoCell *cur = &doomo_map.cells[c];
        int priority = BOT_CELLS[c] & 7;
        if (++head == BOT_Q) head = 0;
        if (c != start && priority && priority < best_priority) {
            best_priority = priority;
            best_dir = dir;
            if (priority == earliest_priority) break;
        }
#define BOT_EDGE(ok, dx, dy, offset, first) do { \
            int ni, pass, next; \
            uint8_t *slot; \
            unsigned state; \
            const DoomoCell *n; \
            if (!(ok)) break; \
            ni = c + (offset); \
            slot = BOT_CELLS + ni; \
            state = *slot; \
            if (state & seen) break; \
            n = cur + (offset); \
            pass = bot_static_edge(cur, n, allow_lava); \
            if (pass < 0) pass = passable(cx, cy, cx + (dx), cy + (dy), cur, n, allow_lava); \
            if (!pass) { \
                if (lava_frontier && !n->wall && (n->flags & CELL_LAVA)) *lava_frontier = 1; \
                break; \
            } \
            next = tail + 1; \
            if (next == BOT_Q) next = 0; \
            if (next == head) { BOT_FULL(); break; } \
            *slot = (uint8_t)(state | seen); \
            BOT_QUEUE[tail] = (uint16_t)((cx + (dx)) | ((cy + (dy)) << 6) | \
                                     ((c == start ? (first) : dir) << 12)); \
            tail = next; \
        } while (0)
#if defined(DOOMO_PLATFORM_GBA)
#define BOT_FULL() (frontier_full = 1)
#else
#define BOT_FULL() ((void)0)
#endif
        BOT_EDGE(cx + 1 < w, 1, 0, 1, 0);
        BOT_EDGE(cy + 1 < h, 0, 1, w, 1);
        BOT_EDGE(cx > 0, -1, 0, -1, 2);
        BOT_EDGE(cy > 0, 0, -1, -w, 3);
#undef BOT_EDGE
#undef BOT_FULL
    }
    *first_out = best_dir;
    return best_priority;
}
#else
#define bfs_priority bfs_priority_reference
#endif

#if defined(DOOMO_HITCHECK) && !defined(DOOMO_PLATFORM_GBA)
/* Independent old bitmap vs new byte search on the live map. Check
 * not just the chosen direction but the complete visited prefix,
 * including an early goal hit and the optional lava retry. */
int combat_bot_packed_search_parity(const uint8_t *priorities, int earliest,
                                    int allow_lava)
{
    uint8_t visited[BOT_BITS_BYTES];
    int a, b, ad, bd, al, bl, i;
    memcpy(BOT_DIR, priorities, BOT_DIR_BYTES);
    a = bfs_priority_reference(allow_lava, &ad, earliest, &al);
    memcpy(visited, BOT_BITS, sizeof visited);
    expand_test_goals();
    if (allow_lava) {
        int ignored;
        /* Exercise the actual safe-then-lava retry without clearing. */
        (void)bfs_priority(0, &ignored, earliest, NULL);
    }
    b = bfs_priority(allow_lava, &bd, earliest, &bl);
    if (a != b || ad != bd || al != bl) return 0;
    for (i = 0; i < BOT_BITS_BYTES; ++i)
        if (visited[i] != bot_bytes_pack(BOT_CELLS + i * 8, bot_seen_bit(allow_lava))) return 0;
    for (i = 0; i < BOT_CELL_BYTES; ++i)
        if ((BOT_CELLS[i] & 7) != ((priorities[i >> 1] >> ((i & 1) * 4)) & 7)) return 0;
    return 1;
}
#endif

static int plan(void)
{
    int i, x, y, safe_rank, lava_rank;
    int safe_dir, lava_dir, px, py, result_dir, earliest_priority = 7;
    int lava_frontier, limit = actor_slot_limit();
#if defined(DOOMO_PLATFORM_GBA)
    use_reach = still_enclosed(FIX2INT(doomo_player.x) / CELLU, FIX2INT(doomo_player.y) / CELLU);
    if (!use_reach) reach.valid = 0;
    gba_bot_claim();   /* BFS queue, priorities and visited bits borrow the clips. */
#endif
#if defined(DOOMO_PLATFORM_GBA)
    memset(BOT_CELLS, 0, BOT_CELL_BYTES);
#else
    memset(BOT_DIR, 0, BOT_DIR_BYTES);
#endif
    /* Scan only once for stationary exits/triggers. Coordinates advance
     * naturally by row instead of dividing by the map width for every
     * tile (ARM7TDMI has no integer divide instruction). */
    for (y = 0, i = 0; y < doomo_map.h; y++) {
        for (x = 0; x < doomo_map.w; x++, i++) {
            uint8_t flags = doomo_map.cells[i].flags;
            if ((flags & CELL_EXIT) && combat_s.goal == CGOAL_EXIT)
                mark(x, y, 2, &earliest_priority);
            if (flags & CELL_TRIGGER)
                mark(x, y, 5, &earliest_priority);
        }
    }
    for (i = 0; i < limit; i++) {
        const DoomoActor *a = &doomo_actors[i];
        int x, y;
        if (!(a->flags & (AF_PICKUP | AF_SHOOTABLE))) continue;
        x = FIX2INT(a->x) / CELLU; y = FIX2INT(a->y) / CELLU;
        if (a->flags & AF_PICKUP) {
            mark(x, y, 6, &earliest_priority);
            if (a->type == THING_KEY_RED || a->type == THING_KEY_BLUE) {
                mark(x, y, 3, &earliest_priority);
            }
            if (doomo_player.hp < 50 &&
                (a->type == THING_HEALTH_SMALL || a->type == THING_HEALTH_BIG ||
                 a->type == THING_SOUL_ORB || a->type == THING_ARMOR)) {
                mark(x, y, 1, &earliest_priority);
            }
        }
        if ((a->flags & AF_SHOOTABLE) && IS_DEMON(a->type) && a->hp > 0) {
            mark(x, y, 4, &earliest_priority);
        }
    }
    if (earliest_priority == 7) return 0;
#if defined(DOOMO_HITCHECK) && !defined(DOOMO_PLATFORM_GBA)
    expand_test_goals();
#endif
    safe_rank = bfs_priority(0, &safe_dir, earliest_priority, &lava_frontier);
    if (safe_rank > earliest_priority) {
        if (lava_frontier) {
             lava_rank = bfs_priority(1, &lava_dir, earliest_priority, NULL);
        } else {
            /* Identical queue, visited set and first direction; even
             * the GBA reach-cache capture below can use this flood. */
            lava_rank = safe_rank;
            lava_dir = safe_dir;
        }
#if defined(DOOMO_PLATFORM_GBA)
        /* A higher rank means the flood exhausted its queue without
         * finding the earliest target. A full queue can omit neighbours. */
        if (!use_reach && lava_rank > earliest_priority && !frontier_full)
            remember_reach(lava_frontier != 0);
#endif
        /* A higher-priority goal reachable through lava wins, as it did
         * when the original planner retried each category across lava. */
        if (lava_rank < safe_rank) {
            safe_rank = lava_rank;
            safe_dir = lava_dir;
        }
    }
    if (safe_rank == 7 || safe_dir < 0) return 0;
    result_dir = safe_dir;
    px = FIX2INT(doomo_player.x) / CELLU;
    py = FIX2INT(doomo_player.y) / CELLU;
    way_x = px + ddx[result_dir];
    way_y = py + ddy[result_dir];
    return 1;
}

static int visible_demon(fix16 *dist_out)
{
    int i, best = -1, limit = actor_slot_limit();
    fix16 bd = INT2FIX(14 * CELLU);
    fix16 ex, ey;
    int ez;
    combat_player_eye(&ex, &ey, &ez);
    for (i = 0; i < limit; i++) {
        const DoomoActor *a = &doomo_actors[i];
        if (!(a->flags & AF_SHOOTABLE) || !IS_DEMON(a->type) || a->hp <= 0) continue;
        if (a->state == AST_DORMANT || (a->status_fx & ST_CHARMED)) continue;
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_HITCHECK)
        if (!cw_los_nearer(ex, ey, ez, a->x, a->y,
                           FIX2INT(a->z) + a->height / 2, &bd)) continue;
#else
        {
            fix16 d = fx_dist(a->x - ex, a->y - ey);
            if (d >= bd) continue;
            if (!cw_los(ex, ey, ez, a->x, a->y, FIX2INT(a->z) + a->height / 2)) continue;
            bd = d;
        }
#endif
        best = i;
    }
    if (dist_out) *dist_out = bd;
    return best;
}

/* is it safe to sidestep that way (no lava, no big drop, no wall)? */
static int safe_side(int dir)
{
    int ang = (doomo_player.angle + (dir > 0 ? 1024 : 3072)) & DOOMO_ANG_MASK;
    fix16 x = doomo_player.x + FIXMUL(fx_cos(ang), INT2FIX(44));
    fix16 y = doomo_player.y + FIXMUL(fx_sin(ang), INT2FIX(44));
    int cx = FIX2INT(x) / CELLU, cy = FIX2INT(y) / CELLU;
    const DoomoCell *c = map_cell_safe(&doomo_map, cx, cy);
    if (c->wall || (c->flags & CELL_LAVA)) return 0;
    if (cw_floor(cx, cy) < FIX2INT(doomo_player.z) - DOOMO_STEP_UP) return 0;
    return 1;
}

static int turn_to(int want)
{
    int diff = ((want - doomo_player.angle + 2048) & DOOMO_ANG_MASK) - 2048;
    combat_ctl.turn = (int16_t)DOOMO_CLAMP(diff, -110, 110);
    return diff < 0 ? -diff : diff;
}

/* the best weapon for the situation: shotguns / melee up close, the
 * highest damage-per-second otherwise, never an empty one */
static void choose_weapon(CombatCtl *c, int foe, fix16 dist)
{
    int i, best = -1, best_score = -1;
    static int cool;
    if (cool > 0) { cool--; return; }
    if (combat_px.switch_to >= 0 || combat_px.reload_t) return;
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++) {
        const DoomoWeapon *w = &doomo_town.weapons[i];
        DoomoWeaponStats s;
        int score, have;
        if (!(w->flags & WF_VALID) || w->frame >= WFRAME_COUNT) continue;
        weld_stats(w, &s);
        have = s.ammo_type == 0xFF ? 1 : (combat_px.mag[i] >= s.ammo_use || combat_ammo(s.ammo_type) >= s.ammo_use);
        if (!have) continue;
        score = weld_dps(&s);
        if (s.behaviour == WB_MELEE) score = (foe >= 0 && dist < INT2FIX(90)) ? score : 1;
        if (s.wclass == WCLASS_SHOTGUN && foe >= 0 && dist > INT2FIX(5 * CELLU)) score /= 3;
        if (s.splash && foe >= 0 && dist < INT2FIX(2 * CELLU)) score /= 4;
        if (s.charge) score /= 2;
        if (score > best_score) { best_score = score; best = i; }
    }
    if (best >= 0 && best != doomo_player.weapon_slot) {
        combat_select_weapon(best);
        cool = 45;
    }
    (void)c;
}

static void bot_fill(CombatCtl *c)
{
    int cx = FIX2INT(doomo_player.x) / CELLU, cy = FIX2INT(doomo_player.y) / CELLU;
    fix16 dd;
    int foe;
    memset(c, 0, sizeof(*c));
    if (doomo_player.hp <= 0) return;
    if (--replan_t <= 0 || cx != (int)(last_x >> 22) || way_x < 0) {
        if (!plan()) { way_x = -1; way_y = -1; }
        replan_t = 12;
    }
    foe = visible_demon(&dd);
    choose_weapon(c, foe, dd);
    if (foe >= 0) {
        const DoomoActor *a = &doomo_actors[foe];
        int want = fx_atan2(a->y - doomo_player.y, a->x - doomo_player.x);
        int err = turn_to(want);
        if (err < 90) {
            c->fire = 1;
            c->fire_pressed = (uint8_t)((combat_st.ticks & 1) == 0);
            c->fire_released = (uint8_t)!c->fire_pressed;
        }
        if (combat_ws.charge) { c->fire = (uint8_t)((combat_st.ticks % (combat_ws.charge + 4)) < combat_ws.charge); }
        /* always keep moving sideways while fighting (dodges fireballs);
         * flip direction now and then or when blocked */
        if ((combat_st.ticks % 28) == 0 || fx_dist_lt(doomo_player.x - last_x, doomo_player.y - last_y, FIX_ONE / 2))
            if ((combat_st.ticks & 3) == 0) strafe_dir = -strafe_dir;
        if (!safe_side(strafe_dir)) strafe_dir = -strafe_dir;
        if (dd < INT2FIX(5 * CELLU)) {
            c->strafe = (int8_t)(safe_side(strafe_dir) ? strafe_dir : 0);
            if (dd < INT2FIX(2 * CELLU) + INT2FIX(a->radius)) c->move = -1;
            last_x = doomo_player.x;
            last_y = doomo_player.y;
            return;
        }
    }
    /* standing in lava: jump out */
    if ((map_cell_safe(&doomo_map, cx, cy)->flags & CELL_LAVA) && doomo_player.on_ground) c->jump = 1;
    if (way_x < 0) return;
    {
        fix16 tx = INT2FIX(way_x * CELLU + CELLU / 2), ty = INT2FIX(way_y * CELLU + CELLU / 2);
        int want = fx_atan2(ty - doomo_player.y, tx - doomo_player.x);
        int lo, hi, nf = cw_floor(way_x, way_y);
        /* lifts: stand still until the lift has carried us high enough */
        wait_lift = 0;
        if (map_lift_range(&doomo_map, cx, cy, &lo, &hi) && nf - FIX2INT(doomo_player.z) > DOOMO_STEP_UP) {
            fix16 mx = INT2FIX(cx * CELLU + CELLU / 2), my = INT2FIX(cy * CELLU + CELLU / 2);
            wait_lift = 1;
            if (fx_dist_gt(mx - doomo_player.x, my - doomo_player.y, INT2FIX(10))) {
                turn_to(fx_atan2(my - doomo_player.y, mx - doomo_player.x));
                c->move = 1;
            }
            return;
        }
        if (foe < 0) {
            int err = turn_to(want);
            c->move = (int8_t)(err < 600 ? 1 : 0);
        } else {
            /* keep walking while shooting: move along the path relative to our aim */
            int rel = ((want - doomo_player.angle) & DOOMO_ANG_MASK);
            if (rel < 700 || rel > 4096 - 700) c->move = 1;
            else if (rel > 2048 - 700 && rel < 2048 + 700) c->move = -1;
            else c->strafe = (int8_t)(rel < 2048 ? 1 : -1);
            if (!c->strafe && safe_side(strafe_dir)) c->strafe = (int8_t)strafe_dir;
        }
    }
    /* stuck? jump and wiggle */
    if (unstick_t > 0) {
        unstick_t--;
        c->strafe = (int8_t)strafe_dir;
        if (unstick_t == 10) c->jump = 1;
    } else if (!wait_lift) {
        if (fx_dist_lt(doomo_player.x - last_x, doomo_player.y - last_y, INT2FIX(2))) {
            if (++stuck_t > 40) { stuck_t = 0; unstick_t = 16; strafe_dir = -strafe_dir; replan_t = 0; }
        } else {
            stuck_t = 0;
        }
    }
    last_x = doomo_player.x;
    last_y = doomo_player.y;
}

void combat_autopilot(int on)
{
#if defined(DOOMO_PLATFORM_GBA)
    reach.valid = 0;
#endif
    bot_on = on ? 1 : 0;
    combat_bot_fn = bot_on ? bot_fill : NULL;
    way_x = way_y = -1;
    replan_t = 0;
    stuck_t = unstick_t = 0;
    wait_lift = 0;
}

int combat_autopilot_on(void) { return bot_on; }
