/* Festival continuity through the real VM, overworld renderer, save and
 * credits scene. The failed rite stays failed; an empty parade has no crowd. */
#include "test.h"
#include "../src/story_int.h"
#include "../src/story_ch34.h"
#include "../src/overworld_int.h"
#include "../src/ui_internal.h"
#include "doomo/ending.h"
#include <stdlib.h>

static void frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); }
static void frames(int n) { while (n-- > 0) frame(0); }
static void press(uint32_t b) { frame(b); frame(0); }

static void capture(const char *name)
{
    const char *dir = getenv("DOOMO_FESTIVAL_SHOTS");
    char path[512];
    if (!dir || !*dir) return;
    frames(90);                          /* let the current line finish typing */
    doomo_snprintf(path, sizeof(path), "%s/%s.png", dir, name);
    if (!nat_png_write(path, nat_fb, nat_w, nat_h, 1))
        test_fail(__FILE__, __LINE__, "festival screenshot could not be written");
}

static void festival(int empty, int lost)
{
    int i;
    test_reset();
    /* Earlier renderer tests can leave the cache on their fake clock. */
    portrait_cache_reset();
    story_debug_autowin(1);
    town_new(TOWN_STORY, 4706, TOWN_POP_PREMADE);
    sim_init();
    scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
    /* The episode alias also covers C4_STAGE; use the festival entry beat
     * so all four playable stalls are still ahead of the player. */
    story_debug_jump(4, BEAT_C4_FESTIVAL);
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        DoomoResident *r = town_res(i);
        if (r) r->stat[STAT_HAPPY] = (uint8_t)(empty ? 15 : 75);
    }
    story_set_flag(SF_HATTIE_LOST, lost);
    town_res(ID_HATTIE)->status = (uint8_t)(lost ? RES_SOUL_LOST : RES_ALIVE);
    ow_refresh_cast();
    frames(3);
}

/* Keep the actual lines the player sees, once per dialog. */
static int dialogue(char *trace, size_t cap)
{
    char last[320] = "";
    int i;
    if (trace && cap) trace[0] = 0;
    for (i = 0; i < 6000; i++) {
        UiDialogDebug d;
        if (scene_top() == &SCENE_CREDITS) return 1;
        if (scene_top() == &SCENE_STORY && !story_talking()) return 1;
        ui_dialog_debug(&d);
        if (trace && d.text && strcmp(d.text, last) != 0) {
            size_t used = strlen(trace);
            doomo_snprintf(last, sizeof(last), "%s", d.text);
            if (used < cap) doomo_snprintf(trace + used, cap - used, "%s\n", d.text);
            if (strstr(d.text, "Hattie's ghost")) capture("hattie-ghost");
            if (strstr(d.text, "ghostwritten")) capture("hattie-punchline");
            if (strstr(d.text, "No one waits")) capture("empty-parade-intro");
        }
        if (scene_top() == &SCENE_DIALOG || scene_top() == &SCENE_CUTSCENE ||
            scene_top() == &SCENE_CUTX || scene_top() == &SCENE_CONFIRM || scene_top() == &SCENE_STORY)
            press(BTN_A);
        else {
            const DoomoScene *top = scene_top();
            press(BTN_B);
            if (scene_top() == top) scene_pop();
        }
    }
    return 0;
}

static int reload_before_festival(void)
{
    ow_sync_to_save();
    if (!save_game(0)) return 0;
    story_set_beat(BEAT_C1_KEY);
    story_set_flag(SF_HATTIE_LOST, 0);
    if (!load_game(0)) return 0;
    scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
    frames(3);
    return dialogue(NULL, 0);
}

TEST(story_festival_hattie_keeps_her_ghost_and_punchline_after_reload)
{
    int lost, resumed;
    char trace[5000];
    for (lost = 0; lost <= 1; lost++) for (resumed = 0; resumed <= 1; resumed++) {
        festival(0, lost);
        CHECK(dialogue(NULL, 0));
        if (resumed) CHECK(reload_before_festival());
        story_interact_npc(ID_HATTIE);
        CHECK(dialogue(trace, sizeof(trace)));
        CHECK_MSG((strstr(trace, "Hattie's ghost") != NULL) == lost, "%.900s", trace);
        CHECK_MSG(strstr(trace, "STANDING") != NULL, "lost=%d resumed=%d beat=%d ep=%d step=%d: %.800s",
                  lost, resumed, story_beat(), ch34_episode(), story_step(), trace);
        CHECK_MSG((strstr(trace, "writes it down") != NULL) == lost, "%.900s", trace);
        CHECK_MSG((strstr(trace, "writes that down") != NULL) == !lost, "%.900s", trace);
        CHECK_EQ(story_flag(SF_HATTIE_LOST), lost);
        CHECK_EQ(town_res(ID_HATTIE)->status, lost ? RES_SOUL_LOST : RES_ALIVE);
        CHECK(story_step() & (1 << C34_ST_JOKE));
        story_debug_autowin(0);
    }
}

TEST(story_festival_lost_hattie_is_drawn_as_a_ghost_without_resurrection)
{
    int lost;
    for (lost = 0; lost <= 1; lost++) {
        int at, i, seen = 0;
        const DoomoImage *body;
        uint32_t uid;
        festival(0, lost);
        at = ownpc_find(ID_HATTIE);
        CHECK(at >= 0);
        bodyspr_lazy(0);
        body = bodyspr_image(ID_HATTIE, ow_npcs[at].dir, 0);
        CHECK(body != NULL);
        uid = body->uid;
        ow_bb_count = 0;
        ownpc_add_billboards(ow_npcs[at].x - 1, ow_npcs[at].y - 1,
                            ow_npcs[at].x + 1, ow_npcs[at].y + 1);
        for (i = 0; i < ow_bb_count; i++) if (ow_bb[i].img && ow_bb[i].img->uid == uid) {
            seen++;
            CHECK_EQ(!!(ow_bb[i].flags & BB_TRANSLUCENT), lost);
        }
        CHECK_EQ(seen, 1);
        CHECK_EQ(town_res(ID_HATTIE)->status, lost ? RES_SOUL_LOST : RES_ALIVE);
        story_debug_autowin(0);
    }
}

TEST(story_festival_empty_parade_matches_stage_credits_and_resumed_save)
{
    static const int hosts[4] = { ID_NANA, ID_WHEEZLE, ID_SHUTTERBUG, ID_HATTIE };
    int empty, resumed;
    char trace[5000];
    for (empty = 0; empty <= 1; empty++) for (resumed = 0; resumed <= 1; resumed++) {
        int i;
        festival(empty, 0);
        CHECK(dialogue(NULL, 0));
        CHECK_EQ(ending_resolve_finale(), empty ? ENDING_E06 : ENDING_E01);
        if (resumed) CHECK(reload_before_festival());
        for (i = 0; i < 4; i++) {
            CHECK(ownpc_find(hosts[i]) >= 0);
            story_interact_npc(hosts[i]);
            CHECK(dialogue(NULL, 0));
        }
        CHECK_EQ(story_beat(), BEAT_C4_STAGE);
        CHECK(ownpc_find(ID_MAYOR) >= 0);
        CHECK_MSG(empty ? ow_npc_count == 1 : ow_npc_count > 5,
                  "empty=%d resumed=%d left %d citizens at the stage", empty, resumed, ow_npc_count);
        story_interact_npc(ID_MAYOR);
        CHECK(dialogue(trace, sizeof(trace)));
        CHECK_MSG((strstr(trace, "No one waits") != NULL) == empty, "%.900s", trace);
        CHECK(scene_top() == &SCENE_CREDITS);
        frames(150);
        capture(empty ? "empty-parade" : "full-parade");
        CHECK_MSG(empty ? ow_bb_count <= 4 : ow_bb_count > 4,
                  "empty=%d credits drew %d billboards", empty, ow_bb_count);
        press(BTN_START);
        frames(35);
        capture(empty ? "empty-parade-end" : "full-parade-end");
        press(BTN_A);
        for (i = 0; i < 4000 && !ending_seen(empty ? ENDING_E06 : ENDING_E01); i++) {
            if (scene_top() == &SCENE_STORY && !story_talking()) story_debug_step();
            press(BTN_A);
        }
        CHECK(ending_seen(empty ? ENDING_E06 : ENDING_E01));
        CHECK(!ending_seen(empty ? ENDING_E01 : ENDING_E06));
        if (empty) {
            CHECK_EQ(story_beat(), BEAT_DONE);
            CHECK(!ch34_empty_parade());
            scene_set(&SCENE_STORY, STORY_ARG_VISIT_PARK);
            frames(3);
            CHECK(ow_npc_count > 5);
        }
        story_debug_autowin(0);
    }
}

TEST(story_festival_secret_ending_keeps_its_parade_and_free_roam_keeps_citizens)
{
    festival(1, 0);
    story_set_flag(SF_NGPLUS, 1);
    story_set_flag(SF_BOTTLE_SEEN, 1);
    story_set_flag(SF_SUITCASE_OPEN, 1);
    story_set_beat(BEAT_C4_STAGE);
    ow_refresh_cast();
    CHECK_EQ(ending_resolve_finale(), ENDING_E11);
    CHECK(ow_npc_count > 5);
    scene_push(&SCENE_CREDITS, 0);
    frames(150);
    CHECK(ow_bb_count > 4);
    scene_set(&SCENE_STORY, STORY_ARG_VISIT_PARK);
    frames(3);
    CHECK(ow_npc_count > 5);
    story_debug_autowin(0);
}

TEST(story_festival_attendance_refreshes_when_the_finale_speech_begins)
{
    int empty;
    for (empty = 0; empty <= 1; empty++) {
        int i;
        festival(!empty, 0);
        CHECK(dialogue(NULL, 0));
        story_set_beat(BEAT_C4_STAGE);
        ow_refresh_cast();
        CHECK(empty ? ow_npc_count > 5 : ow_npc_count == 1);
        /* Town care/simulation can change the ending after the stalls close. */
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
            DoomoResident *r = town_res(i);
            if (r) r->stat[STAT_HAPPY] = (uint8_t)(empty ? 15 : 75);
        }
        story_interact_npc(ID_MAYOR);
        for (i = 0; i < 60 && scene_top() != &SCENE_DIALOG; i++) frame(0);
        CHECK_MSG(scene_top() == &SCENE_DIALOG, "empty=%d top=%s beat=%d step=%d talking=%d",
                  empty, scene_top()->name, story_beat(), story_step(), story_talking());
        CHECK_MSG(empty ? ow_npc_count == 1 : ow_npc_count > 5,
                  "empty=%d finale=%d citizens=%d", empty, ending_resolve_finale(), ow_npc_count);
        CHECK(dialogue(NULL, 0));              /* consume the VM callback before the next town */
        CHECK(!story_talking());
        story_debug_autowin(0);
    }
}

TEST(story_festival_the_fish_can_escape_without_blocking_the_finale)
{
    int win;
    for (win = 0; win <= 1; win++) {
        int i, played = 0, line = 0, before;
        festival(0, 0);
        CHECK(dialogue(NULL, 0));
        before = town_res(ID_WHEEZLE)->level;
        story_debug_autowin(win);
        story_interact_npc(ID_WHEEZLE);
        for (i = 0; i < 1000 && story_talking(); i++) {
            UiDialogDebug d;
            if (scene_top() == &SCENE_STORY_MG) played++;
            ui_dialog_debug(&d);
            if (d.text && strstr(d.text, win ? "reel in Gerald" : "steals the bait")) line = 1;
            press(BTN_A);                    /* early pulls spook Gerald */
        }
        CHECK(i < 1000 && line);
        CHECK_EQ(played > 0, !win);
        CHECK(story_step() & (1 << C34_ST_FISH));
        CHECK_EQ(town_res(ID_WHEEZLE)->level, before + 2 * win);
        story_interact_npc(ID_WHEEZLE);      /* the completed stall pays only once */
        CHECK(dialogue(NULL, 0));
        CHECK_EQ(town_res(ID_WHEEZLE)->level, before + 2 * win);
        story_debug_autowin(0);
    }
}

TEST(story_festival_photographer_can_join_both_versions_of_the_group)
{
    int home;
    for (home = 0; home <= 1; home++) {
        int before;
        char trace[2400];
        festival(0, 0);
        CHECK(dialogue(NULL, 0));
        before = town_res(ID_SHUTTERBUG)->level;
        story_side2_set_state(33, home ? 3 : 0);
        story_interact_npc(ID_SHUTTERBUG);
        CHECK(dialogue(trace, sizeof(trace)));
        CHECK_MSG(strstr(trace, "IN this one"), "%.700s", trace);
        CHECK_MSG(strstr(trace, home ? "heart balloon" : "little soul"), "%.700s", trace);
        CHECK_EQ(town_res(ID_SHUTTERBUG)->level, before + 2);
        CHECK(story_step() & (1 << C34_ST_PHOTO));
        scene_push(&SCENE_QUESTLOG, 0);
        frames(20);
        capture("stall-list");
        press(BTN_B);
        story_debug_autowin(0);
    }
}
