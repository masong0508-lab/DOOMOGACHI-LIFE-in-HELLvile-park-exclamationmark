/* test_side_thread.c - the thread missions first (SP4; core/src/story_side.c,
 * overworld_npc.c, docs/design/story/STORY_SPINE_PLAN.md sec. 14):
 *
 *  - twelve side missions carry the town's mystery (@mission thread=1), and
 *    whoever has one to give stands in town with a purple "?";
 *  - while one of them waits, Chapters 1 and 2 show at most three others; what
 *    you take makes room for the next, so everybody gets their turn;
 *  - who you work for is always in town; the quest log lists what the town shows;
 *  - when the cast changes nobody vanishes, pops up or jumps in view: they walk
 *    on, or wait until nobody looks; a follower stays at your side.
 */
#include "test.h"
#include "doomo/story_vm.h"
#include "../src/story_int.h"
#include "../src/overworld_int.h"

void ow_debug_place(int cx, int cy);                      /* overworld.c */

static void frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); }

/* run on; whatever wants to open over the town is closed again */
static void calm(int n)
{
    while (n-- > 0) {
        frame(0);
        while (scene_depth() > 1) scene_pop();
    }
}

static void story_at(int beat)
{
    vm_stop();
    test_reset();
    scene_set(&SCENE_STORY, STORY_ARG_DEBUG_BEAT + beat);
    calm(40);
}

static int is_thread(int sid) { return doomo_side_rows[sid].kind == SIDEROW_THREAD; }
static int errands(void) { return story_side_count(); }

/* one number for both lists: an errand 0..48, then S100.. */
static int offers(int e)
{
    return e < errands() ? story_side_state(e) == SIDE_OFFERED :
           story_side2_available(e - errands()) && doomo_side_rows[e - errands()].spot;
}
static int giver(int e) { return e < errands() ? story_side_giver(e) : (int)doomo_side_rows[e - errands()].giver; }
static void take(int e) { if (e < errands()) story_side_debug_accept(e); else { story_side2_set_state(e - errands(), 2); ow_refresh_cast(); } }
static void finish(int e) { if (e < errands()) story_side_debug_finish(e); else { story_side2_set_state(e - errands(), 3); ow_refresh_cast(); } }
static void giver_cell(int e, int *x, int *y)
{
    int map;
    if (e < errands()) story_side_where(e, &map, x, y);
    else {
        const uint8_t *s = doomo_side_spots[doomo_side_rows[e - errands()].spot - 1];
        *x = s[0];
        *y = s[1];
    }
}

static int in_town(int id, int marks)
{
    int k = ownpc_find(id);
    return k >= 0 && (ow_npcs[k].flags & marks) == marks;
}

TEST(thread_twelve_missions_carry_it)
{
    static const uint8_t want[12] = { 7, 8, 21, 27, 34, 35, 37, 42, 57, 58, 96, 99 };
    int sid, i, n = 0;
    for (sid = 0; sid < STORY_SIDE2_ROWS; sid++) {
        int in = 0;
        for (i = 0; i < 12; i++) in |= want[i] == sid;
        CHECK_MSG(is_thread(sid) == in, "S%d", 100 + sid);
        n += in;
        /* they lead into Chapter 3: each can begin before it */
        if (in) CHECK_MSG(doomo_side_rows[sid].ch_lo <= STORY_CH2, "S%d begins in Chapter %d", 100 + sid, doomo_side_rows[sid].ch_lo);
    }
    CHECK_EQ(n, 12);
    CHECK(owfx_marker(NPCF_SIDE | NPCF_THREAD, 0) != owfx_marker(NPCF_SIDE, 0));
}

TEST(thread_givers_stand_in_town_and_three_others)
{
    int b, sid, e, k, asked = 0;
    for (b = BEAT_EP1_1; b <= BEAT_EP3_7; b++) {
        int waits = 0, others = 0, open = 0;
        story_at(b);
        for (sid = 0; sid < STORY_SIDE2_ROWS; sid++) {
            if (!is_thread(sid) || !story_side2_available(sid)) continue;
            waits++;
            if (story_side2_giver_map(sid) != ow.map) continue;
            CHECK_MSG(in_town(doomo_side_rows[sid].giver, NPCF_SIDE | NPCF_THREAD), "%s: S%d's giver is not in town",
                      story_episode_title(b), 100 + sid);
            asked++;
        }
        for (k = 0; k < ow_npc_count; k++) others += (ow_npcs[k].flags & (NPCF_SIDE | NPCF_THREAD)) == NPCF_SIDE;
        for (e = 0; e < errands() + STORY_SIDE2_ROWS; e++) open += offers(e);
        if (waits && story_chapter() <= STORY_CH2)
            CHECK_MSG(others <= SIDE_OTHERS_MAX && (others == SIDE_OTHERS_MAX || open - waits < 2 * SIDE_OTHERS_MAX),
                      "%s: %d others ask (%d open)", story_episode_title(b), others, open - waits);
    }
    CHECK_MSG(asked > 60, "%d thread offers seen", asked);          /* so the loop looked at something */
}

TEST(thread_none_waits_then_everybody_asks)
{
    int sid, e, k, n = 0, shown = 0, who[STORY_SIDE_MAX + STORY_SIDE2_ROWS];
    story_at(BEAT_EP2_7);
    for (sid = 0; sid < STORY_SIDE2_ROWS; sid++) if (is_thread(sid)) story_side2_set_state(sid, 3);
    ownpc_spawn_all();
    for (e = 0; e < errands() + STORY_SIDE2_ROWS; e++) {
        int map, x, y;
        if (!offers(e)) continue;
        if (e < errands()) story_side_where(e, &map, &x, &y); else map = story_side2_giver_map(e - errands());
        for (k = 0; k < n; k++) if (who[k] == giver(e)) break;
        if (map != ow.map || k < n) continue;
        who[n++] = giver(e);
        shown += in_town(giver(e), NPCF_SIDE);
    }
    CHECK_MSG(n > 12, "only %d people have something to offer", n);
    CHECK_MSG(shown == (n < 24 ? n : 24), "%d of %d ask", shown, n);          /* the town has 24 places for them */
}

/* take and finish whatever is shown: sooner or later everything has been shown, and the log shows the same */
TEST(thread_what_you_take_makes_room)
{
    static uint8_t shown[STORY_SIDE_MAX + STORY_SIDE2_ROWS], open[STORY_SIDE_MAX + STORY_SIDE2_ROWS];
    int e, round, left = 1;
    story_at(BEAT_EP2_7);
    memset(shown, 0, sizeof(shown));
    memset(open, 0, sizeof(open));
    for (e = 0; e < errands() + STORY_SIDE2_ROWS; e++) open[e] = (uint8_t)offers(e);
    for (round = 0; round < 60 && left; round++) {
        SideAskers a;
        const uint8_t *rows;
        int i, n, log = 0;
        side_askers(&a);
        scene_push(&SCENE_QUESTLOG, 1);
        n = story_questlog_rows(&rows);
        for (e = left = 0; e < errands() + STORY_SIDE2_ROWS; e++) {
            int row = e < errands() ? e : 64 + e - errands(), in = 0, asks = offers(e) && side_asks(&a, giver(e));
            for (i = 0; i < n; i++) in |= rows[i] == row && (e < errands() ? story_side_state(e) == SIDE_OFFERED :
                                                                             story_side2_state(e - errands()) < 2);
            CHECK_MSG(in == asks, "round %d: %d asks %d, in the log %d", round, e, asks, in);
            log += in;
            shown[e] |= (uint8_t)asks;
            left += offers(e);
        }
        /* the thread's offers are listed before the others */
        for (i = 1; i < n; i++)
            if (rows[i] >= 64 && is_thread(rows[i] - 64) && story_side2_state(rows[i] - 64) < 2)
                CHECK_MSG(rows[i - 1] >= 64 && (is_thread(rows[i - 1] - 64) || story_side2_state(rows[i - 1] - 64) == 2),
                          "row %d of the log", i);
        scene_pop();
        CHECK_MSG(!left || log, "round %d: %d open, nobody asks", round, left);
        for (e = 0; e < errands() + STORY_SIDE2_ROWS; e++) if (offers(e) && side_asks(&a, giver(e))) { finish(e); break; }
    }
    CHECK_EQ(left, 0);
    for (e = 0; e < errands() + STORY_SIDE2_ROWS; e++) CHECK_MSG(!open[e] || shown[e], "%d was never shown", e);
}

/* Lou has an errand and a thread mission: the mystery first, whosever turn it is; "maybe later" gives the errand its turn */
TEST(thread_goes_before_an_errand)
{
    int turn, lou = 97, s121 = 21, q, errand = -1;
    for (turn = 0; turn < 2; turn++) {
        story_at(BEAT_EP1_4);
        for (q = 0; q < errands(); q++) if (story_side_giver(q) == lou && story_side_state(q) == SIDE_OFFERED) errand = q;
        CHECK(errand >= 0 && story_side2_available(s121) && (int)doomo_side_rows[s121].giver == lou);
        if (turn) {                               /* somebody else's double offer has used up a turn */
            int e;
            for (e = 0; e < STORY_SIDE2_ROWS; e++)
                if (story_side2_available(e) && !is_thread(e)) {
                    story_interact_npc(doomo_side_rows[e].giver);
                    vm_stop();
                    while (scene_depth() > 1) scene_pop();
                    break;
                }
            calm(4);
        }
        story_interact_npc(lou);
        CHECK(story_talking());
        for (q = 0; q < 3000 && story_talking() && story_side2_state(s121) == 0; q++) frame(q % 6 == 0 ? BTN_A : 0);
        CHECK_MSG(story_side2_state(s121) != 0, "turn %d: Lou began with something else", turn);
        CHECK_EQ(story_side_state(errand), SIDE_OFFERED);
        vm_stop();
        while (scene_depth() > 1) scene_pop();
    }
}

TEST(thread_who_you_work_for_is_in_town)
{
    int b, q, e, n;
    for (b = BEAT_EP1_5; b <= BEAT_EP2_7; b += 3) {
        int jobs[24];
        story_at(b);
        for (e = n = 0; e < errands() + STORY_SIDE2_ROWS && n < 8; e++) if (offers(e) && !(e % 3)) jobs[n++] = e;
        for (q = 0; q < n; q++) take(jobs[q]);
        ownpc_spawn_all();
        for (q = 0; q < n; q++) {
            int map, x, y;
            if (jobs[q] >= errands() && story_side2_giver_map(jobs[q] - errands()) != ow.map) continue;
            CHECK_MSG(ownpc_find(giver(jobs[q])) >= 0, "%s: giver of %d is gone", story_episode_title(b), jobs[q]);
            if (jobs[q] < errands() && story_side_state(jobs[q]) == SIDE_ACTIVE && story_side_target(jobs[q], &map, &x, &y) &&
                (story_side_kind(jobs[q]) == SQ_DELIVER || story_side_kind(jobs[q]) == SQ_MATCH) && map == ow.map) {
                int k, there = 0;
                for (k = 0; k < ow_npc_count; k++) there |= ow_npcs[k].x / OW_CELL == x && ow_npcs[k].y / OW_CELL == y;
                CHECK_MSG(there, "%s: nobody at the target of %d", story_episode_title(b), jobs[q]);
            }
        }
    }
}

/* ---- before the player's eyes ------------------------------------------------------- */
static OwNpc before[OW_NPC_MAX];
static int nbefore;
static void look(void) { memcpy(before, ow_npcs, sizeof(before)); nbefore = ow_npc_count; }

/* everybody who can be seen is where they were, and nobody new is there; the plot's people may come and go */
static int same_picture(char *why, int cap)
{
    int i, k;
    for (i = 0; i < nbefore; i++) {
        const OwNpc *o = &before[i];
        if (o->kind != NK_RESIDENT || (o->flags & NPCF_PLOT)) continue;
        k = ownpc_find(o->id);
        if (k >= 0 && (ow_npcs[k].flags & NPCF_PLOT)) continue;
        if (!ow_sees(o->x, o->y)) {
            if (k >= 0 && ow_sees(ow_npcs[k].x, ow_npcs[k].y)) { snprintf(why, (size_t)cap, "%s comes from nowhere", town_res(o->id)->name); return 0; }
            continue;
        }
        if (k < 0) { snprintf(why, (size_t)cap, "%s vanishes", town_res(o->id)->name); return 0; }
        if (ow_npcs[k].x != o->x || ow_npcs[k].y != o->y) { snprintf(why, (size_t)cap, "%s jumps", town_res(o->id)->name); return 0; }
    }
    for (k = 0; k < ow_npc_count; k++) {
        if (ow_npcs[k].kind != NK_RESIDENT || (ow_npcs[k].flags & NPCF_PLOT) || !ow_sees(ow_npcs[k].x, ow_npcs[k].y)) continue;
        for (i = 0; i < nbefore; i++) if (before[i].id == ow_npcs[k].id) break;
        if (i == nbefore) { snprintf(why, (size_t)cap, "%s pops up", town_res(ow_npcs[k].id)->name); return 0; }
    }
    return 1;
}

TEST(cast_changes_without_a_jump)
{
    int e, n = 0;
    char why[80];
    for (e = 0; e < errands() + STORY_SIDE2_ROWS; e++) {
        int x, y;
        if (!e || !offers(e)) { story_at(BEAT_EP2_2); }
        if (!offers(e) || !in_town(giver(e), NPCF_SIDE)) continue;
        giver_cell(e, &x, &y);
        story_goto(ow.map, x, y + 1);
        calm(30);
        look();
        take(e);
        CHECK_MSG(same_picture(why, sizeof(why)), "%d taken: %s", e, why);
        CHECK(ownpc_find(giver(e)) >= 0);
        calm(10);
        look();
        finish(e);
        CHECK_MSG(same_picture(why, sizeof(why)), "%d finished: %s", e, why);
        CHECK_MSG(ownpc_find(giver(e)) >= 0, "%d: the giver walks on", e);
        n++;
        story_at(BEAT_EP2_2);
    }
    CHECK_MSG(n >= 10, "%d missions tried", n);
}

/* the next one who asks waits while you look at their spot, and stands there once you are gone */
TEST(cast_a_new_asker_comes_unseen)
{
    StoryNpcSpot sp[24], next = { -1, 0, 0, 0, 0 };
    int i, k, n, first = -1, job = -1, e, old[24], nold;
    story_at(BEAT_EP2_2);
    nold = side_cast(ow.map, sp, 24);
    for (i = 0; i < nold; i++) {
        old[i] = sp[i].id;
        if (first < 0 && !(sp[i].flags & NPCF_THREAD)) first = sp[i].id;
    }
    CHECK(first >= 0);
    for (e = 0; e < errands(); e++) if (offers(e) && giver(e) == first) job = e;
    for (e = errands(); job < 0 && e < errands() + STORY_SIDE2_ROWS; e++) if (offers(e) && giver(e) == first) job = e;
    CHECK(job >= 0);
    finish(job);                                          /* who comes then, and where? */
    n = side_cast(ow.map, sp, 24);
    for (i = 0; i < n; i++) {
        for (k = 0; k < nold; k++) if (old[k] == sp[i].id) break;
        if (k == nold) next = sp[i];
    }
    CHECK_MSG(next.id >= 0, "nobody took the place");
    story_at(BEAT_EP2_2);
    story_goto(ow.map, next.x, next.y + 2);
    calm(30);
    CHECK(!in_town(next.id, NPCF_SIDE));
    finish(job);
    CHECK_MSG(!in_town(next.id, NPCF_SIDE), "%s asks before your eyes", town_res(next.id)->name);
    CHECK(ownpc_cast_waiting() >= 1);
    calm(80);
    CHECK_MSG(!in_town(next.id, NPCF_SIDE), "%s came while you looked", town_res(next.id)->name);
    ow_debug_place(next.x < 32 ? 54 : 8, 48);
    calm(80);
    CHECK_MSG(in_town(next.id, NPCF_SIDE), "%s never came", town_res(next.id)->name);
    k = ownpc_find(next.id);
    CHECK(ow_npcs[k].x / OW_CELL == next.x && ow_npcs[k].y / OW_CELL == next.y);
}

/* met by chance somewhere in the street, taken at once: they stay with you, and go to their spot later */
TEST(cast_a_giver_met_by_chance_stays)
{
    int k, i, x, y, sid = 21, id;
    story_at(BEAT_EP2_2);
    id = (int)doomo_side_rows[sid].giver;
    giver_cell(errands() + sid, &x, &y);
    ow_debug_place(x < 32 ? 50 : 12, 47);
    k = ownpc_find(id);
    CHECK(k >= 0);
    ow_npcs[k].flags = 0;                                 /* just a passer-by, next to you */
    ow_npcs[k].x = ow_npcs[k].hx = ow_npcs[k].tx = ow.px + OW_CELL;
    ow_npcs[k].y = ow_npcs[k].hy = ow_npcs[k].ty = ow.py;
    story_side2_set_state(sid, 2);
    ow_refresh_cast();
    k = ownpc_find(id);
    CHECK(k >= 0 && ow_npcs[k].x == ow.px + OW_CELL && ow_npcs[k].flags);
    ow_debug_place(34, 26);
    if (ow_sees((int32_t)x * OW_CELL, (int32_t)y * OW_CELL)) ow_debug_place(34, 54);
    for (i = 0; i < 80; i++) calm(1);
    k = ownpc_find(id);
    CHECK_MSG(k >= 0 && ow_npcs[k].x / OW_CELL == x && ow_npcs[k].y / OW_CELL == y, "not at (%d,%d)", x, y);
}

TEST(cast_a_follower_stays_at_your_side)
{
    int k, id;
    int32_t x, y;
    story_at(BEAT_EP2_2);
    for (id = test_live_id(300); ownpc_find(id) >= 0; id = test_live_id(id + 1)) {}
    ow_debug_place(2, 22);                                /* west of the church: a wall on your right, a hedge on your left */
    story_verb_begin(VERB_ESCORT, id, 5 | (47 << 8), 0);
    CHECK_EQ(story_verb_active(), VERB_ESCORT);
    k = ownpc_find(id);
    CHECK_MSG(k >= 0, "nobody follows");
    CHECK(k >= 0 && ow_npcs[k].x / OW_CELL == 2 && ow_npcs[k].y / OW_CELL == 23);
    calm(4);                                              /* (they are "lost" when nobody is there) */
    CHECK_EQ(story_verb_active(), VERB_ESCORT);
    k = ownpc_find(id);
    ow_npcs[k].x += OW_CELL / 2;                          /* on their way behind you */
    x = ow_npcs[k].x;
    y = ow_npcs[k].y;
    ow_refresh_cast();
    k = ownpc_find(id);
    CHECK(k >= 0 && ow_npcs[k].x == x && ow_npcs[k].y == y);
    story_verb_cancel();
    ow_refresh_cast();                                    /* it is over: they walk on */
    k = ownpc_find(id);
    CHECK(k >= 0 && ow_npcs[k].flags == 0 && ow_npcs[k].x == x);
}

/* Chapter 3 with everything open: every nest has its demons, and nobody stands inside somebody else */
TEST(cast_the_nests_come_before_the_side_missions)
{
    static const uint8_t done[] = { 34, 42, 57 };
    int i, k, nest[STORY_NESTS] = { 0 };
    story_at(BEAT_EP3_3);
    for (i = 0; i < (int)sizeof(done); i++) story_side2_set_state(done[i], 3);
    ownpc_spawn_all();
    CHECK_EQ(story_beat(), BEAT_C3_NESTS);
    for (i = 0; i < ow_npc_count; i++) if (ow_npcs[i].kind == NK_DEMON) nest[ow_npcs[i].nest]++;
    for (i = 0; i < STORY_NESTS; i++) CHECK_MSG(nest[i] == 3, "nest %d has %d demons", i, nest[i]);
    for (i = 0; i < STORY_SIDE2_ROWS; i++)
        if (is_thread(i) && story_side2_available(i) && story_side2_giver_map(i) == ow.map)
            CHECK_MSG(in_town(doomo_side_rows[i].giver, NPCF_THREAD), "S%d's giver", 100 + i);
    for (i = 0; i < ow_npc_count; i++)
        for (k = 0; k < i; k++)
            CHECK_MSG(ow_npcs[i].kind == NK_DEMON || ow_npcs[k].kind == NK_DEMON || ow_npcs[i].hx != ow_npcs[k].hx ||
                      ow_npcs[i].hy != ow_npcs[k].hy, "%s and %s at (%d,%d)", town_res(ow_npcs[i].id)->name,
                      town_res(ow_npcs[k].id)->name, (int)(ow_npcs[i].hx / OW_CELL), (int)(ow_npcs[i].hy / OW_CELL));
    story_set_flag(SF_NEST0 + 1, 1);                      /* one street won: its demons go, the others stay */
    ow_refresh_cast();
    memset(nest, 0, sizeof(nest));
    for (i = 0; i < ow_npc_count; i++) if (ow_npcs[i].kind == NK_DEMON) nest[ow_npcs[i].nest]++;
    for (i = 0; i < STORY_NESTS; i++) CHECK_MSG(nest[i] == (i == 1 ? 0 : 3), "nest %d has %d demons", i, nest[i]);
}
