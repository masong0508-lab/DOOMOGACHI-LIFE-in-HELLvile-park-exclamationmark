/* walkbot.h - a player for tests who really walks the town (owner: story).
 *
 * The scripted playthroughs (story_debug_step, autowin 1) go to every goal by hand, so they never saw a goal nobody
 * can walk to. This one gets there with the D-pad: a search over a grid of eight steps to a cell (64 units) with the
 * player's own feet box (can_stand() in overworld.c) and the space people keep, then the buttons, one frame at a time.
 */
#ifndef DOOMO_WALKBOT_H
#define DOOMO_WALKBOT_H

#include <stdlib.h>
#include "test.h"
#include "doomo/story_vm.h"
#include "doomo/tips.h"
#include "../src/story_int.h"
#include "../src/overworld_int.h"
#include "../src/ui_internal.h"

extern const DoomoScene SCENE_CUTX;                       /* story_ch34.h */

#define WB_CELL 8                                         /* grid nodes along a cell's side */
#define WB_STEP (OW_CELL / WB_CELL)
#define WB_N    (64 * WB_CELL)                            /* nodes along a map's side */
#define WB_FEET (9 * OWQ)                                 /* overworld.c PR */
#define WB_GAP  36                                        /* units people keep (overworld_npc.c crowds_resident) */
#define WB_SPARE 3                                        /* and room to spare: a step is 4.5 */
#define WB_TALK 44                                        /* A reaches 46 */

/* wb_shut: 0 free ground; 1 the room to spare at a prop; 2..252 the space of a person, more the nearer they are;
 * WB_HARD nobody goes there. Out of 1..252 the player may go (they stood there already), never further in. */
#define WB_HARD 255

static long wb_frames;                                    /* frames played */
static uint8_t wb_solid[WB_N * WB_N], wb_shut[WB_N * WB_N], wb_from[WB_N * WB_N];
static uint16_t wb_dist[WB_N * WB_N];                     /* steps from the player, 0 = no way */
static int wb_map = -1, wb_margin;
static long wb_when;
static char wb_why[160];                                  /* what is in the way */
static int wb_answer;                                     /* the answer to the next question, 0 the first */

static void wb_frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); wb_frames++; }

static int wb_node(int32_t x, int32_t y) { return (int)((y / WB_STEP) * WB_N + x / WB_STEP); }
static int32_t wb_x(int n) { return (int32_t)(n % WB_N) * WB_STEP + WB_STEP / 2; }
static int32_t wb_y(int n) { return (int32_t)(n / WB_N) * WB_STEP + WB_STEP / 2; }

/* walls, water, lava and props under the feet box; heights are the search's business */
static void wb_scan_map(void)
{
    int n, k;
    for (n = 0; n < WB_N * WB_N; n++) {
        int32_t x = wb_x(n), y = wb_y(n);
        wb_solid[n] = 0;
        for (k = 0; k < 4 && !wb_solid[n]; k++) {
            int32_t qx = x + ((k & 1) ? WB_FEET : -WB_FEET), qy = y + ((k & 2) ? WB_FEET / 2 : -WB_FEET);
            if (qx < 0 || qy < 0 || !ow_walkable_cell(qx / OW_CELL, qy / OW_CELL, map_cell_safe(&doomo_map, qx / OW_CELL, qy / OW_CELL)->floor_h))
                wb_solid[n] = WB_HARD;
        }
        if (!wb_solid[n] && ow_prop_blocks(wb_x(n), wb_y(n), 6 + WB_SPARE))            /* the player's 6 */
            wb_solid[n] = ow_prop_blocks(wb_x(n), wb_y(n), 6) ? WB_HARD : 1;
    }
    wb_map = ow.map;
}

/* no step up or down under the feet box that is too high (fh: the floor the player comes from) */
static int wb_fits(int n, int fh)
{
    int k, ix = n % WB_N % WB_CELL, iy = n / WB_N % WB_CELL;
    int32_t x = wb_x(n), y = wb_y(n);
    if (ix > 0 && ix < WB_CELL - 1 && iy > 0 && iy < WB_CELL - 1) return 1;            /* all of it in one cell */
    for (k = 0; k < 4; k++)
        if (!ow_walkable_cell((x + ((k & 1) ? WB_FEET : -WB_FEET)) / OW_CELL, (y + ((k & 2) ? WB_FEET / 2 : -WB_FEET)) / OW_CELL, fh)) return 0;
    return 1;
}

/* everywhere the player can walk to from here; margin: units more than people keep (a way wide enough to find) */
static void wb_search(int margin)
{
    static int queue[WB_N * WB_N];
    int qh = 0, qt = 0, i, n, here = wb_node(ow.px, ow.py);
    if (wb_map != ow.map) wb_scan_map();
    memcpy(wb_shut, wb_solid, sizeof(wb_shut));
    for (i = 0; i < ow_npc_count; i++) {
        const OwNpc *p = &ow_npcs[i];
        int cx = p->x / WB_STEP, cy = p->y / WB_STEP, dx, dy, r = (WB_GAP + margin) * OWQ / WB_STEP + 1;
        int32_t gap = (WB_GAP + margin) * OWQ;
        if (p->kind != NK_RESIDENT) continue;
        for (dy = -r; dy <= r; dy++)
            for (dx = -r; dx <= r; dx++) {
                int nx = cx + dx, ny = cy + dy;
                int32_t ex, ey;
                if (nx < 0 || ny < 0 || nx >= WB_N || ny >= WB_N) continue;
                ex = nx * WB_STEP + WB_STEP / 2 - p->x;
                ey = ny * WB_STEP + WB_STEP / 2 - p->y;
                ex = (gap * gap - ex * ex - ey * ey) / (gap * gap / 250 + 1) + 2;
                if (ex > wb_shut[ny * WB_N + nx]) wb_shut[ny * WB_N + nx] = (uint8_t)ex;
            }
    }
    memset(wb_dist, 0, sizeof(wb_dist));
    wb_dist[here] = 1;
    queue[qt++] = here;
    while (qh < qt) {
        static const int go[4] = { WB_N, -1, 1, -WB_N };                               /* down left right up */
        int fh;
        n = queue[qh++];
        fh = map_cell(&doomo_map, wb_x(n) / OW_CELL, wb_y(n) / OW_CELL)->floor_h;
        for (i = 0; i < 4; i++) {
            int m = n + go[i];
            if (m < 0 || m >= WB_N * WB_N || wb_dist[m]) continue;
            if (wb_shut[m] && wb_shut[m] >= wb_shut[n] + (wb_shut[m] == 1)) continue;
            if (!wb_fits(m, fh)) continue;
            wb_dist[m] = (uint16_t)DOOMO_MIN(wb_dist[n] + 1, 65535);
            wb_from[m] = (uint8_t)i;
            queue[qt++] = m;
        }
    }
    wb_when = wb_frames;
    wb_margin = margin;
}

static void wb_refresh(void)
{
    if (wb_map != ow.map || wb_frames - wb_when >= 12 || wb_frames < wb_when) wb_search(WB_SPARE);
}

/* The next buttons on the way to node n. The path is walked run by run: straight on to its next corner, at a run
 * (B) while that is far. */
static uint32_t wb_button(int n)
{
    static const int back[4] = { -WB_N, 1, -1, WB_N };
    static const uint32_t b[4] = { BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_UP };
    const int32_t off = 2 * OWQ, near = 8 * OWQ, far = 40 * OWQ;
    int here = wb_node(ow.px, ow.py), corner = n, d = -1;
    uint32_t run;
    int32_t ex, ey;
    while (wb_dist[n] > 1 && n != here) {                                              /* back to the first run's end */
        if (wb_from[n] != d) { corner = n; d = wb_from[n]; }
        n += back[wb_from[n]];
    }
    if (d < 0) return 0;
    ex = wb_x(corner) - ow.px;
    ey = wb_y(corner) - ow.py;
    run = ex > far || ex < -far || ey > far || ey < -far ? BTN_B : 0;
    if (d == 1 || d == 2) {                                                            /* first onto the run's line */
        if (ey > off && (ex > near || ex < -near)) return b[d] | BTN_DOWN;
        if (ey < -off && (ex > near || ex < -near)) return b[d] | BTN_UP;
    } else {
        if (ex > off && (ey > near || ey < -near)) return b[d] | BTN_RIGHT;
        if (ex < -off && (ey > near || ey < -near)) return b[d] | BTN_LEFT;
    }
    return b[d] | run;
}

/* walk one frame towards node n */
static void wb_go(int n)
{
    static int32_t x, y;
    static int still;
    uint32_t b = wb_button(n);
    wb_frame(b);
    still = b && ow.px == x && ow.py == y ? still + 1 : 0;
    x = ow.px;
    y = ow.py;
    if (still > 3 && still % 4 == 3) wb_frame(0);                                      /* let go: held since a scene closed */
    if (still > 6 && still % 8 == 7) wb_when = -1000;                                  /* look again */
}

/* the nearest node in the cell (cx, cy) the player can get to, `in` nodes from its sides; -1 none */
static int wb_inside(int cx, int cy, int in)
{
    int x, y, best = -1, k = WB_CELL;
    if (cx < 0 || cy < 0 || cx >= WB_N / k || cy >= WB_N / k) return -1;
    wb_refresh();
    for (y = cy * k + in; y < cy * k + k - in; y++)
        for (x = cx * k + in; x < cx * k + k - in; x++) {
            int n = y * WB_N + x;
            if (wb_dist[n] && (best < 0 || wb_dist[n] < wb_dist[best])) best = n;
        }
    return best;
}
static int wb_cell(int cx, int cy) { return wb_inside(cx, cy, 0); }

/* whom A talks to from (px, py), looking in dir (overworld.c find_interactables) */
static int wb_nearest(int32_t px, int32_t py, int dir)
{
    static const int fx[4] = { 0, -1, 1, 0 }, fy[4] = { 1, 0, 0, -1 };
    int i, best = -1;
    int32_t bd = (int32_t)(WB_TALK * OWQ) * (WB_TALK * OWQ);
    for (i = 0; i < ow_npc_count; i++) {
        int32_t dx = ow_npcs[i].x - px, dy = ow_npcs[i].y - py, d;
        if (ow_npcs[i].kind != NK_RESIDENT || dx > 64 * OWQ || dx < -64 * OWQ || dy > 64 * OWQ || dy < -64 * OWQ) continue;
        d = dx * dx + dy * dy;
        if (dx * fx[dir] + dy * fy[dir] < -4 * OWQ) d *= 3;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

/* the nearest place from which A talks to ow_npcs[k], and the way to look there; -1 none */
static int wb_talk_place(int k, int *look)
{
    const int r = WB_TALK * OWQ / WB_STEP + 1;
    int cx = ow_npcs[k].x / WB_STEP, cy = ow_npcs[k].y / WB_STEP, dx, dy, d, best = -1;
    wb_refresh();
    for (dy = -r; dy <= r; dy++)
        for (dx = -r; dx <= r; dx++) {
            int x = cx + dx, y = cy + dy, n = y * WB_N + x;
            if (x < 0 || y < 0 || x >= WB_N || y >= WB_N || !wb_dist[n]) continue;
            if (best >= 0 && wb_dist[n] >= wb_dist[best]) continue;
            for (d = 0; d < 4; d++)
                if (wb_nearest(wb_x(n), wb_y(n), d) == k) { best = n; *look = d; break; }
        }
    return best;
}

static const uint32_t wb_dirs[4] = { BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_UP };

/* one frame on the way to a resident of this map, then A. 0: they are not here, or there is no way (wb_why) */
__attribute__((unused)) static int wb_meet(int id)
{
    int k = ownpc_find(id), look = 0, n;
    if (k < 0) {
        snprintf(wb_why, sizeof(wb_why), "%s is not here", town_res(id)->name);
        wb_frame(0);
        return 0;
    }
    if (ow.near_npc == k) { wb_frame(BTN_A); wb_frame(0); return 1; }
    n = wb_talk_place(k, &look);
    if (n < 0) {
        snprintf(wb_why, sizeof(wb_why), "no way to %s (%d,%d) from (%d,%d)", town_res(id)->name, (int)(ow_npcs[k].x / OW_CELL),
                 (int)(ow_npcs[k].y / OW_CELL), (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL));
        wb_frame(0);
        return 0;
    }
    if (wb_dist[n] <= 2) wb_frame(wb_dirs[look]); else wb_go(n);
    return 1;
}

/* one frame on the way into a cell. 0: no way; 2: there */
static int wb_enter(int cx, int cy)
{
    int n;
    if (ow.px / OW_CELL == cx && ow.py / OW_CELL == cy) return 2;
    n = wb_cell(cx, cy);
    if (n < 0) {
        snprintf(wb_why, sizeof(wb_why), "no way to (%d,%d) on map %d from (%d,%d)", cx, cy, ow.map, (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL));
        wb_frame(0);
        return 0;
    }
    wb_go(n);
    return 1;
}

/* to another town: one frame on the way to the gate in the Wall, then into it ("Where to?": wb_answer) */
__attribute__((unused)) static int wb_gate(int map)
{
    int x, y, want = STORY_TAG_DOOR + PLACE_WALL_GATE, r = 0;
    wb_answer = map == MAPID_PARK_UNITED || (map == MAPID_HELLVILE && ow.map == MAPID_PARK_UNITED);
    for (y = 0; y < doomo_map.h; y++)
        for (x = 0; x < doomo_map.w; x++) {
            static const int8_t sx[4] = { 0, 1, -1, 0 }, sy[4] = { -1, 0, 0, 1 };      /* stand there to push d l r u */
            int d;
            if (map_cell(&doomo_map, x, y)->tag != want || !map_cell(&doomo_map, x, y)->wall) continue;
            for (d = 0; d < 4; d++) {
                if (wb_cell(x + sx[d], y + sy[d]) < 0) continue;
                r = wb_enter(x + sx[d], y + sy[d]);
                if (r == 2) wb_frame(wb_dirs[d]);
                return r;
            }
        }
    snprintf(wb_why, sizeof(wb_why), "no gate on map %d", ow.map);
    wb_frame(0);
    return 0;
}

/* Whatever lies over the town, one step on: talk is clicked away, a question gets wb_answer, the credits are skipped,
 * and a scene that stays open is closed (wb_closed counts those). 0 when the town is on top and nobody talks. */
static int wb_closed, wb_asked;                           /* scenes closed by hand; questions answered */
static int wb_places;                                     /* 1: a place's own scene is left again after a second */
__attribute__((unused)) static int wb_scene(void)
{
    static const DoomoScene *was;
    static int held, question;
    const DoomoScene *t = scene_top();
    UiDialogDebug d;
    ui_dialog_debug(&d);
    if (t != was) { was = t; held = 0; }
    if (question && (t != &SCENE_DIALOG || !d.nopts)) wb_asked++;
    question = t == &SCENE_DIALOG && d.nopts;
    if (tip_active()) { wb_frame(BTN_A); wb_frame(0); return 1; }                       /* a help card */
    if (t == &SCENE_STORY) {
        if (!story_talking()) return 0;
        wb_frame(0);                                                                   /* no A: it would talk again */
        return 1;
    }
    if (question && d.sel != wb_answer % d.nopts) { wb_frame(BTN_DOWN); wb_frame(0); return 1; }
    if ((t == &SCENE_CREATOR || wb_places) && t != &SCENE_DIALOG && t != &SCENE_CUTSCENE && t != &SCENE_CUTX) {
        wb_frame(0);                                                                   /* a look, and out: they have their own tests */
        if (++held > 30) { held = 0; scene_pop(); }
        return 1;
    }
    wb_frame(held % 3 ? 0 : t == &SCENE_CREDITS && held % 60 == 0 ? BTN_START : BTN_A);
    if (++held > 900 && t != &SCENE_DIALOG && t != &SCENE_CUTSCENE && t != &SCENE_CUTX) {
        held = 0;
        wb_closed++;
        snprintf(wb_why, sizeof(wb_why), "%s stays open", t->name ? t->name : "?");
        if (getenv("WALK")) printf("          %6ld  %s\n", wb_frames, wb_why);
        scene_pop();
    }
    return 1;
}

#endif /* DOOMO_WALKBOT_H */
