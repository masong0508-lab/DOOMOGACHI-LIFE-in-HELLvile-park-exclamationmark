/* test_walk.c - the story on foot (SP4; walkbot.h).
 *
 * The scripted playthroughs go to every goal by hand. These tests get there the way a player does, and they found
 * what the others could not: nobody could walk past Ep 3.1 (Rivet stood behind Nana in a corner with one way in).
 *
 *  - every episode, in every town it can be played in: whoever has a part can be reached with room to spare, and
 *    nobody stands in a wall, in lava, in a tree or on somebody else;
 *  - the main story from the arrival to the credits;
 *  - every side mission, from the "?" to the thank-you.
 */
#include "walkbot.h"
#include "../src/home_int.h"

/* a CHECK that notes the failure and goes on: one run shows them all */
#define NOTE(cond, ...) do { if (!(cond)) { char m_[256]; snprintf(m_, sizeof(m_), __VA_ARGS__); \
        test_fail(__FILE__, __LINE__, m_); } } while (0)

static void town_at(int beat, int map, int everybody_asks)
{
    static const uint8_t thread[12] = { 7, 8, 21, 27, 34, 35, 37, 42, 57, 58, 96, 99 };
    int i;
    vm_stop();
    test_reset();
    town_new(TOWN_STORY, 4242, TOWN_POP_PREMADE);
    sim_init();
    story_new_game();
    scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
    story_debug_jump(story_beat_chapter(beat), beat);
    for (i = 0; i < 30; i++) {
        wb_frame(0);
        while (scene_depth() > 1) scene_pop();
    }
    if (map >= 0 && ow.map != map) story_goto(map, map == MAPID_HELLVILE ? 3 : map == MAPID_PARK_UNITED ? 16 : 53, map == MAPID_HAHALAND ? 30 : 27);
    if (everybody_asks) {
        for (i = 0; i < 12; i++) story_side2_set_state(thread[i], 3);
        ownpc_spawn_all();
    }
}

static const char *stands_on(const OwNpc *n)
{
    const DoomoCell *c = map_cell(&doomo_map, n->x / OW_CELL, n->y / OW_CELL);
    return c->wall ? "in a wall" : c->flags & CELL_LAVA ? "in lava" : c->flags & CELL_WATER ? "in water" :
           ow_prop_blocks(n->x, n->y, 1) ? "in a prop" : NULL;
}

/* everybody with a part, the passers-by gone (they walk on by themselves) */
static int survey(int beat, int asks)
{
    const char *all = asks ? ", all ask" : "";
    int k, i, look, parts = 0;
    for (k = 0; k < ow_npc_count; ) {
        if (ow_npcs[k].kind == NK_RESIDENT && !ow_npcs[k].flags) ow_npcs[k] = ow_npcs[--ow_npc_count];
        else k++;
    }
    wb_map = -1;
    wb_search(WB_SPARE);
    for (k = 0; k < ow_npc_count; k++) {
        const OwNpc *n = &ow_npcs[k];
        int x = n->x / OW_CELL, y = n->y / OW_CELL;
        if (n->kind != NK_RESIDENT) continue;
        parts++;
        wb_when = wb_frames;
        NOTE(wb_talk_place(k, &look) >= 0, "beat %d map %d%s: no way to %s (%d,%d)", beat, ow.map, all, town_res(n->id)->name, x, y);
        NOTE(!stands_on(n), "beat %d map %d%s: %s (%d,%d) stands %s", beat, ow.map, all, town_res(n->id)->name, x, y, stands_on(n));
        for (i = 0; i < k; i++)
            NOTE(ow_npcs[i].kind != NK_RESIDENT || ow_npcs[i].x / OW_CELL != x || ow_npcs[i].y / OW_CELL != y,
                 "beat %d map %d%s: %s and %s share (%d,%d)", beat, ow.map, all, town_res(n->id)->name, town_res(ow_npcs[i].id)->name, x, y);
    }
    return parts;
}

TEST(walk_everybody_can_be_reached)
{
    int b, asks, parts = 0;
    for (b = 0; b <= BEAT_E2; b++)
        for (asks = 0; asks < 2; asks++) {
            if (b == BEAT_COUNT) continue;
            town_at(b, -1, asks);
            parts += survey(b, asks);
            if (story_beat_chapter(b) < STORY_CH4) continue;
            town_at(b, MAPID_HELLVILE, asks);
            parts += survey(b, asks);
            town_at(b, MAPID_HAHALAND, asks);
            parts += survey(b, asks);
        }
    CHECK_MSG(parts > 1000, "only %d people looked at", parts);
}

/* ---- the ledges ---------------------------------------------------------------------------------------------- */
static int feet_fit(void)
{
    int k, fh = ow_floor_h(ow.px / OW_CELL, ow.py / OW_CELL);
    for (k = 0; k < 4; k++)
        if (!ow_walkable_cell((ow.px + ((k & 1) ? WB_FEET : -WB_FEET)) / OW_CELL, (ow.py + ((k & 2) ? WB_FEET / 2 : -WB_FEET)) / OW_CELL, fh)) return 0;
    return 1;
}

/* Down the stairs close to their side: one foot was still on the ledge, and from the floor below no step was allowed
 * any more. Every place like that, on every map, and every way to push. */
TEST(walk_nobody_is_stuck_on_a_ledge)
{
    static const uint8_t maps[4] = { MAPID_HAHALAND, MAPID_HAHALAND_INVADED, MAPID_HELLVILE, MAPID_PARK_UNITED };
    static const int8_t sx[4] = { -1, 1, 0, 0 }, sy[4] = { 0, 0, -1, 1 };
    int m, x, y, s, d, i, places = 0;
    for (m = 0; m < 4; m++) {
        town_at(BEAT_DONE, maps[m], 0);
        CHECK_EQ(ow.map, maps[m]);
        while (scene_top() != &SCENE_STORY || story_talking()) wb_frame(wb_frames % 6 == 0 ? BTN_A : 0);
        for (y = 1; y < doomo_map.h - 1; y++)
            for (x = 1; x < doomo_map.w - 1; x++)
                for (s = 0; s < 4; s++) {
                    const DoomoCell *c = map_cell(&doomo_map, x, y), *o = map_cell(&doomo_map, x + sx[s], y + sy[s]);
                    if (c->wall || o->wall || ((c->flags | o->flags) & (CELL_WATER | CELL_LAVA)) || abs(c->floor_h - o->floor_h) <= 3) continue;
                    places++;
                    for (d = 0; d < 4; d++) {
                        ow_npc_count = 0;                     /* nobody in the way */
                        ow.px = x * OW_CELL + OW_CELL / 2 + sx[s] * (OW_CELL / 2 - 40);   /* half a foot over the edge */
                        ow.py = y * OW_CELL + OW_CELL / 2 + sy[s] * (OW_CELL / 2 - 40);
                        if (ow_prop_blocks(ow.px, ow.py, 6)) continue;
                        for (i = 0; i < 8 && scene_top() == &SCENE_STORY && ow.map == maps[m]; i++) wb_frame(wb_dirs[d]);
                        CHECK_MSG(scene_top() == &SCENE_STORY && feet_fit(), "map %d: stuck in (%d,%d) at the edge of (%d,%d), pushing %d", maps[m], x, y,
                                  x + sx[s], y + sy[s], d);
                    }
                }
    }
    CHECK_MSG(places > 80, "only %d ledges", places);
}

/* ---- the main story ------------------------------------------------------------------------------------------ */
static int same_town(int a, int b)
{
    return a == b || (a <= MAPID_HAHALAND_INVADED && b <= MAPID_HAHALAND_INVADED);
}

/* There: into the door that is near (two cells), one side after another, then A. */
static void knock(void)
{
    static int push;
    int r, bt = story_beat(), st = story_step();
    push++;
    if (push % 5 == 0) { wb_frame(BTN_A); return; }
    for (r = 0; r < 45 && scene_top() == &SCENE_STORY && !story_talking() && story_beat() == bt && story_step() == st; r++)
        wb_frame(wb_dirs[4 - push % 5]);
}

/* One step to where the arrow points; the first question of a step gets the answer `pick`, the next one another.
 * 0: there is no way (wb_why) */
static int follow_the_arrow(int pick)
{
    static int was_beat, was_step;
    int id, map, x, y, r, bt = story_beat(), st = story_step();
    if (bt != was_beat || st != was_step) { was_beat = bt; was_step = st; wb_asked = 0; }
    wb_answer = pick + wb_asked;
    if (wb_scene()) return 1;
    id = story_target(&map, &x, &y);
    if (map < 0) { wb_frame(0); return 1; }
    if (!same_town(map, ow.map)) return wb_gate(map);
    if (id >= 0 && ownpc_find(id) >= 0) return wb_meet(id);
    r = wb_enter(x, y);
    if (r != 2) return r;
    knock();
    snprintf(wb_why, sizeof(wb_why), "nothing happens at the goal (%d,%d) on map %d", x, y, map);
    return 1;
}

static const char *name_of(int id)
{
    const DoomoResident *r = id >= 0 ? town_res(id) : NULL;
    return r ? r->name : "-";
}

/* WALK=1 prints the steps of the story; 2 also what the bot reads; 3 also where it is, once a second */
static void trace(int level)
{
    static char last[96];
    static long next;
    char now[96];
    UiDialogDebug d;
    if (level < 2) return;
    ui_dialog_debug(&d);
    snprintf(now, sizeof(now), "%s%s%.70s", scene_top()->name, d.text ? ": " : "", d.text ? d.text : "");
    if (strcmp(now, last)) printf("          %6ld  %s\n", wb_frames, now);
    strcpy(last, now);
    if (level > 2 && (wb_frames >= next || wb_frames < next - 30)) {
        int map, x, y, id = story_target(&map, &x, &y), near = ow.near_npc >= 0 && ow.near_npc < ow_npc_count ? ow_npcs[ow.near_npc].id : -1;
        next = wb_frames + 30;
        printf("          %6ld  at (%d,%d) %d,%d map %d, goal %s (%d,%d) map %d%s, A gives %s, talking %d, verb %d: %s\n", wb_frames,
               (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL), (int)ow.px, (int)ow.py, ow.map, name_of(id), x, y, map,
               id >= 0 && ownpc_find(id) >= 0 ? " (here)" : "", name_of(near), story_talking(), story_verb_active(), wb_why);
        id = story_verb_who(&x, &y);
        if (id >= 0 && ownpc_find(id) >= 0) {
            const OwNpc *n = &ow_npcs[ownpc_find(id)];
            printf("                    %s in (%d,%d), flags %02x, %s\n", name_of(id), (int)(n->x / OW_CELL), (int)(n->y / OW_CELL), n->flags,
                   ow_sees(n->x, n->y) ? "in view" : "out of view");
        }
    }
}

static void walk_the_story(uint32_t seed, int pick)
{
    int beat = -1, step = -1, no_way = 0, verbose = getenv("WALK") ? atoi(getenv("WALK")) : 0;
    long since = 0;
    vm_stop();
    test_reset();
    town_new(TOWN_STORY, seed, TOWN_POP_PREMADE);
    sim_init();
    story_new_game();
    scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
    story_debug_autowin(2);                                /* the fights and games win, the walking is ours */
    wb_frames = wb_when = 0;
    wb_map = -1;
    wb_closed = 0;
    while (story_beat() != BEAT_DONE) {
        if (story_beat() != beat || story_step() != step) {
            if (verbose) printf("  %6ld  beat %d step %d at (%d,%d) on map %d\n", wb_frames, story_beat(), story_step(), (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL), ow.map);
            beat = story_beat();
            step = story_step();
            since = wb_frames;
            no_way = 0;
        }
        trace(verbose);
        if (!follow_the_arrow(pick)) no_way++;
        if (no_way > 1800 || wb_frames - since > 12000) {  /* a minute without a way, or 400 s in one step */
            story_debug_autowin(0);
            CHECK_MSG(0, "answer %d: stuck in beat %d step %d at (%d,%d) on map %d after %ld frames: %s", pick, beat, step,
                      (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL), ow.map, wb_frames, wb_why);
        }
    }
    story_debug_autowin(0);
    CHECK_MSG(!wb_closed, "answer %d: %d scenes had to be closed: %s", pick, wb_closed, wb_why);
}

TEST(walk_the_main_story) { walk_the_story(4242, 0); }
TEST(walk_the_main_story_with_the_other_answers) { walk_the_story(7, 1); }

/* ---- the side missions --------------------------------------------------------------------------------------- */
/* to the gate of another town (the way through the gate is the main story's walk) */
static void other_town(int map)
{
    if (map == MAPID_HELLVILE) story_goto(map, 3, 27);
    else if (map == MAPID_PARK_UNITED) story_goto(map, 34, 24);
    else story_goto(story_chapter() == STORY_CH3 ? MAPID_HAHALAND_INVADED : MAPID_HAHALAND, 53, 30);
    wb_frame(0);
}

/* what the line at the top says: "Find it! (in Hellvile)" */
static int town_it_names(void)
{
    const char *s = story_verbs_objective();
    return !s ? -1 : strstr(s, map_title(MAPID_HELLVILE)) ? MAPID_HELLVILE :
           strstr(s, map_title(MAPID_PARK_UNITED)) ? MAPID_PARK_UNITED : strstr(s, map_title(MAPID_HAHALAND)) ? MAPID_HAHALAND : -1;
}

static int no_way(const char *what, int x, int y)
{
    snprintf(wb_why, sizeof(wb_why), "%s (%d,%d) on map %d, from (%d,%d)", what, x, y, ow.map, (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL));
    wb_frame(0);
    return 0;
}

/* the place itself, else the nearest beside it */
static int wb_near(int cx, int cy)
{
    int i, n, best = wb_cell(cx, cy);
    for (i = 1; i < 9 && wb_cell(cx, cy) < 0; i++) {
        n = wb_cell(cx + (i % 3 == 1 ? 1 : i % 3 == 2 ? -1 : 0), cy + (i / 3 == 1 ? 1 : i / 3 == 2 ? -1 : 0));
        if (n >= 0 && (best < 0 || wb_dist[n] < wb_dist[best])) best = n;
    }
    return best;
}

/* walk them there: on while they are close, back to them when they stand still */
static int walk_with(int who, int cx, int cy)
{
    static int32_t lx, ly;
    static int still;
    int k = ownpc_find(who), look, n, best;
    if (k < 0) return no_way("nobody follows to", cx, cy);
    still = ow_npcs[k].x == lx && ow_npcs[k].y == ly ? still + 1 : 0;
    lx = ow_npcs[k].x;
    ly = ow_npcs[k].y;
    if (abs((int)(lx / OW_CELL) - (int)(ow.px / OW_CELL)) > 2 || abs((int)(ly / OW_CELL) - (int)(ow.py / OW_CELL)) > 2) {
        if (still < 40) { wb_frame(0); return 1; }
        n = wb_talk_place(k, &look);
        if (n < 0) return no_way("no way back to the friend at", (int)(lx / OW_CELL), (int)(ly / OW_CELL));
        wb_go(n);
        return 1;
    }
    best = wb_near(cx, cy);
    if (best < 0) return no_way("no way to", cx, cy);
    if (wb_dist[best] <= 2) wb_frame(0); else wb_go(best);
    return 1;
}

/* to the place of the picture (they come there too), then two to five cells away, look at them, A */
static int take_a_picture(int who, int cx, int cy)
{
    static const int fx[4] = { 0, -1, 1, 0 }, fy[4] = { 1, 0, 0, -1 };
    int k = ownpc_find(who), x, y, d, i, n, best = -1, look = 0;
    if (k < 0) return no_way("nobody to photograph at", cx, cy);
    if ((cx | cy) && !story_verb_near_cell(k)) {
        n = wb_near(cx, cy);
        if (n < 0) return no_way("no way to the picture's place", cx, cy);
        if (wb_dist[n] > 2) { wb_go(n); return 1; }
        return no_way("they do not come to", cx, cy);
    }
    x = (int)(ow_npcs[k].x / OW_CELL);
    y = (int)(ow_npcs[k].y / OW_CELL);
    if (story_photo_judge((int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL), ow.dir, x, y)) { wb_frame(BTN_A); wb_frame(0); return 1; }
    for (d = 0; d < 4; d++)
        for (i = 2; i <= 5; i++) {
            n = wb_inside(x - fx[d] * i, y - fy[d] * i, 2);    /* turning round is a step: not at the edge */
            if (n >= 0 && (best < 0 || wb_dist[n] < wb_dist[best])) { best = n; look = d; }
        }
    if (best < 0) return no_way("no place for a picture of the one at", x, y);
    if (wb_dist[best] <= 2) wb_frame(wb_dirs[look]); else wb_go(best);
    return 1;
}

/* One step of a mission: what its verb asks for, or a talk with the giver. 0: no way (wb_why) */
static int mission_step(int sid)
{
    int x, y, v = story_verb_active(), who = story_verb_who(&x, &y), giver = doomo_side_rows[sid].giver, map, town = town_it_names();
    if (v >= 0 && town >= 0 && !same_town(town, ow.map)) { other_town(town); return 1; }
    switch (v) {
    case VERB_FIND: return wb_enter(x, y);
    case VERB_ESCORT: return walk_with(who, x, y);
    case VERB_PHOTO: return take_a_picture(who, x, y);
    case VERB_DELIVER: return wb_meet(who);
    default: break;
    }
    map = story_side2_giver_map(sid);
    if (!same_town(map, ow.map)) { other_town(map); return 1; }
    return wb_meet(giver);
}

/* the town at a beat, with this mission the only one on offer; 0: it is not */
static int only_mission(int sid, int beat)
{
    const StorySideRow *r = &doomo_side_rows[sid];
    int s, i;
    town_at(beat, -1, 0);
    for (s = 0; s < STORY_SIDE2_ROWS; s++)
        if (s != sid && (!r->chain || doomo_side_rows[s].chain != r->chain || doomo_side_rows[s].step < r->step)) story_side2_set_state(s, 3);
    for (s = 0; s < story_side_count(); s++) if (story_side_state(s) == SIDE_OFFERED) story_side_debug_finish(s);
    if (!story_side2_available(sid)) return 0;
    for (i = 1; i < ITEM_COUNT; i++) if (inv_count(i) < 5) inv_add(i, 5 - inv_count(i));       /* the shopping is done */
    doomo_town.money = DOOMO_MAX(doomo_town.money, 5000);
    if (home_state()) home_state()->cache[HC_STAMPS + HOME_ROOM_ANNEX] |= HOME_STAMP(HG_ETERNAL);   /* and the furnishing (S210) */
    ownpc_spawn_all();
    return 1;
}

static void play_mission(int sid, int beat, int level)
{
    static const char *const verb[] = { "escort", "find", "photo", "deliver" };
    int none = 0, talks = 0, was = 0, used = 0, v, state;
    long start, since;
    if (!only_mission(sid, beat)) return;
    story_debug_autowin(2);
    wb_frames = wb_when = start = since = 0;
    wb_map = -1;
    wb_closed = wb_asked = 0;
    state = story_side2_state(sid);
    while (story_side2_state(sid) != 3) {
        trace(level);
        wb_answer = wb_asked;
        if (story_side2_state(sid) != state) { state = story_side2_state(sid); since = wb_frames; talks = 0; }
        if (wb_scene()) { was = 1; continue; }
        if (was) { was = 0; if (++talks == 4) doomo_town.minute = 21 * 60 + 30; }              /* "come back after nine" */
        v = story_verb_active();
        if (v >= 0) used |= 1 << v;
        if (!mission_step(sid)) none++; else none = 0;
        if (none > 1800 || wb_frames - since > 9000) {             /* a passer-by may stand in a lane for a while */
            NOTE(0, "S%d \"%s\", beat %d, state %d, verb %s: stuck at (%d,%d) on map %d after %ld frames: %s", 100 + sid, story_side2_title(sid),
                 beat, state, v >= 0 ? verb[v] : "-", (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL), ow.map, wb_frames, wb_why);
            break;
        }
    }
    if (level) {
        printf("  S%d %-30s beat %2d: %5ld frames%s", 100 + sid, story_side2_title(sid), beat, wb_frames - start, story_side2_state(sid) == 3 ? "" : ", STUCK");
        for (v = 0; v < 4; v++) if (used >> v & 1) printf(", %s", verb[v]);
        printf("\n");
    }
    NOTE(!wb_closed, "S%d: %d scenes had to be closed: %s", 100 + sid, wb_closed, wb_why);
    story_verb_cancel();
    story_debug_autowin(0);
}

/* MISSION=108 plays only that one */
TEST(walk_every_side_mission)
{
    int level = getenv("WALK") ? atoi(getenv("WALK")) : 0, only = getenv("MISSION") ? atoi(getenv("MISSION")) - 100 : -1;
    int sid, b, i, played = 0, written = 0;
    static uint8_t at[STORY_SIDE2_ROWS];
    memset(at, 0, sizeof(at));
    for (b = BEAT_EP1_1; b <= BEAT_E2; b++) {                   /* the first beat each is on offer in */
        if (b == BEAT_COUNT) continue;
        town_at(b, -1, 0);
        for (sid = 0; sid < STORY_SIDE2_ROWS; sid++) {
            const StorySideRow *r = &doomo_side_rows[sid];
            uint8_t old[STORY_SIDE2_ROWS];
            if (at[sid] || !r->kind) continue;
            for (i = 0; i < STORY_SIDE2_ROWS; i++) {
                old[i] = (uint8_t)story_side2_state(i);
                if (r->chain && doomo_side_rows[i].chain == r->chain && doomo_side_rows[i].step < r->step) story_side2_set_state(i, 3);
            }
            if (story_side2_available(sid)) at[sid] = (uint8_t)b;
            for (i = 0; i < STORY_SIDE2_ROWS; i++) story_side2_set_state(i, old[i]);
        }
    }
    for (sid = 0; sid < STORY_SIDE2_ROWS; sid++) {
        if ((only >= 0 && sid != only) || sid == 86) continue;      /* S186, the Feast, has a row but no words yet */
        written += doomo_side_rows[sid].kind != SIDEROW_NONE;
        if (!at[sid]) { NOTE(doomo_side_rows[sid].kind == SIDEROW_NONE, "S%d is never on offer", 100 + sid); continue; }
        play_mission(sid, at[sid], level);
        played++;
    }
    if (level) printf("  %d of %d missions\n", played, written);
}

/* ---- the errands (the 49 older ones) ------------------------------------------------------------------------- */
/* One step of an errand. 0: no way (wb_why) */
static int errand_step(int q)
{
    int st = story_side_state(q), kind = story_side_kind(q), map, x, y, r;
    if (st == SIDE_ACTIVE && kind != SQ_FETCH && kind != SQ_HUNT) {
        story_side_target(q, &map, &x, &y);
        if (!same_town(map, ow.map)) { other_town(map); return 1; }
        if (kind == SQ_DELIVER || kind == SQ_MATCH || kind == SQ_RECONCILE || kind == SQ_EXORCISE) {
            return wb_meet(story_side_target_id(q));
        }
        r = wb_enter(x, y);
        if (r != 2) return r;
        if (kind == SQ_VISIT) knock(); else { wb_frame(BTN_A); wb_frame(0); }
        return 1;
    }
    story_side_where(q, &map, &x, &y);
    if (!same_town(map, ow.map)) { other_town(map); return 1; }
    return wb_meet(story_side_giver(q));
}

/* ERRAND=16 plays only that one */
TEST(walk_every_errand)
{
    static const char *const names[] = { "locked", "offered", "active", "ready", "done" };
    int level = getenv("WALK") ? atoi(getenv("WALK")) : 0, only = getenv("ERRAND") ? atoi(getenv("ERRAND")) : -1;
    int q, b, i, played = 0;
    static uint8_t at[STORY_SIDE_MAX];
    memset(at, 0, sizeof(at));
    for (b = BEAT_EP1_1; b <= BEAT_E2; b++) {                   /* the first beat each is on offer in */
        if (b == BEAT_COUNT) continue;
        town_at(b, -1, 0);
        for (q = 0; q < story_side_count(); q++) if (!at[q] && story_side_state(q) == SIDE_OFFERED) at[q] = (uint8_t)b;
    }
    for (q = 0; q < story_side_count(); q++) {
        int none = 0, was = 0, state;
        long since = 0;
        if (only >= 0 && q != only) continue;
        if (!at[q]) { NOTE(0, "Q%d is never on offer", q); continue; }
        town_at(at[q], -1, 0);
        for (i = 0; i < STORY_SIDE2_ROWS; i++) story_side2_set_state(i, 3);
        for (i = 0; i < story_side_count(); i++) if (i != q && story_side_state(i) == SIDE_OFFERED) story_side_debug_finish(i);
        for (i = 1; i < ITEM_COUNT; i++) if (inv_count(i) < 5) inv_add(i, 5 - inv_count(i));       /* the shopping is done */
        ownpc_spawn_all();
        story_debug_autowin(2);
        wb_frames = wb_when = 0;
        wb_map = -1;
        wb_closed = wb_asked = 0;
        wb_places = 1;                                                                /* the Library, the Fun Fair */
        state = story_side_state(q);
        while (story_side_state(q) != SIDE_DONE) {
            trace(level);
            wb_answer = wb_asked;
            if (story_side_state(q) != state) { state = story_side_state(q); since = wb_frames; }
            if (wb_scene()) { was = 1; continue; }
            if (was) { was = 0; continue; }
            if (!errand_step(q)) none++; else none = 0;
            if (none > 1800 || wb_frames - since > 9000) {
                NOTE(0, "Q%d \"%s\" (%s), beat %d, %s: stuck at (%d,%d) on map %d after %ld frames: %s", q, story_side_title(q),
                     story_side_kind_name(story_side_kind(q)), at[q], names[state], (int)(ow.px / OW_CELL), (int)(ow.py / OW_CELL), ow.map, wb_frames, wb_why);
                break;
            }
        }
        played++;
        if (level) printf("  Q%-2d %-30s %-12s beat %2d: %5ld frames%s\n", q, story_side_title(q), story_side_kind_name(story_side_kind(q)), at[q], wb_frames,
                          story_side_state(q) == SIDE_DONE ? "" : ", STUCK");
        NOTE(!wb_closed, "Q%d: %d scenes had to be closed: %s", q, wb_closed, wb_why);
        wb_places = 0;
        story_debug_autowin(0);
    }
    if (level) printf("  %d errands\n", played);
}
