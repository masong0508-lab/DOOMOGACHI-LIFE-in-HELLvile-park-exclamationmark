/* test_talk_scene.c - SCENE_TALK played through the pad (owner: TK, T8; docs/TALK.md 6k).
 *
 * The scene is opened the way the house opens it (home_talk_enter) over the real TALK_en.BIN, and every step
 * is a button press, as the runner's talk-* commands do it (core/native/runner_main.c). The runner's eyes on
 * the screen (talk_scene_debug, talk_scene_row_debug) are checked too: the scripts and journeys lean on them.
 * What it pins down: the press budgets of TALK_DESIGN 2.3 (a quick reply 1 press, turn to the next person and
 * compliment them 4), the Romance page never listed for a child, the safety gate's answer to a typed line,
 * and that a talk goes on after it.
 */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/talk.h"
#include "doomo/lang.h"
#include "doomo/roster.h"
#include "doomo/town.h"
#include "doomo/ui.h"
#include "doomo/items.h"
#include "doomo/save.h"
#include "doomo/sim.h"
#include "doomo/playas.h"
#include "doomo/family.h"
#include "../src/fp_int.h"          /* Free Play achievement IDs */
#include "../src/ui_internal.h"     /* UiDialogDebug */

#define ID_NANA 1
#define ID_PIP  42            /* kid cast */

static int presses;

static void frames(uint32_t b, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        plat_begin_frame();
        doomo_frame(b);
        plat_end_frame();
    }
}

static void press(uint32_t b) { presses++; frames(b, 1); frames(0, 1); }

static int top_is(const DoomoScene *s) { return scene_top() == s; }

static void town(void)
{
    test_reset();
    town_new(TOWN_FREEPLAY, 7, TOWN_POP_PREMADE);
    presses = 0;
}

/* Read the dialogue until the Talk menu is back. */
static int read_talk_reply(void)
{
    TalkSceneDebug d;
    int k;
    for (k = 0; k < 40 && talk_scene_debug(&d) && d.busy; k++) { frames(0, 90); press(BTN_A); }
    return talk_scene_debug(&d) && !d.busy;
}

static int open_talk(int who)
{
    int ready;
    if (!home_talk_enter(who)) return 0;
    frames(0, 3);
    ready = read_talk_reply();
    presses = 0;
    return ready;
}

static int find_row(const char *kind, int arg, int v)
{
    TalkSceneDebug d;
    int i;
    if (!talk_scene_debug(&d)) return -1;
    for (i = 0; i < d.nrows; i++) {
        const char *k = "";
        int a = 0, vv = 0;
        talk_scene_row_debug(i, &k, &a, &vv, NULL);
        if (strcmp(k, kind) == 0 && (arg < 0 || a == arg) && (v < 0 || vv == v)) return i;
    }
    return -1;
}

static void go_to(int row)
{
    TalkSceneDebug d;
    int g;
    for (g = 0; g < 40 && talk_scene_debug(&d) && d.sel != row; g++) press(d.sel < row ? BTN_DOWN : BTN_UP);
}

/* A real Talk screen must not draw the previous non-house interface,
 * even when a dialogue is on top of it. Use a sentinel draw callback to
 * catch the actual scene-stack behavior, rather than comparing menus. */
static int unrelated_draws;
static void unrelated_draw(void) { unrelated_draws++; plat_clear(PAL_UI_RED); }
static const DoomoScene unrelated_scene = { "TALK_TEST_UNDER", NULL, NULL, NULL, unrelated_draw, 0 };

TEST(talk_scene_standalone_does_not_redraw_the_previous_screen)
{
    town();
    scene_set(&unrelated_scene, 0);
    frames(0, 2);
    CHECK(unrelated_draws > 0);
    unrelated_draws = 0;
    CHECK(home_talk_enter(ID_NANA));
    frames(0, 12);
    CHECK_EQ(unrelated_draws, 0);
    CHECK(read_talk_reply());
    frames(0, 12);
    CHECK_EQ(unrelated_draws, 0);
    scene_pop();
    frames(0, 2);
    CHECK(unrelated_draws > 0);
}

TEST(talk_scene_the_debug_view_describes_the_page)
{
    TalkSceneDebug d;
    const char *kind = "";
    char tx[64];
    int arg = -1, v = -1, q;
    town();
    CHECK(!talk_scene_debug(&d));                          /* nothing running */
    CHECK(open_talk(ID_NANA));
    CHECK(top_is(&SCENE_TALK));
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "main");
    CHECK_EQ(d.to_id, ID_NANA);
    CHECK_EQ(d.nparts, 1);
    CHECK(d.nrows >= 8);
    q = find_row("quick", 0, -1);
    CHECK_EQ(q, 0);                                        /* the replies come first */
    CHECK(talk_scene_row_debug(q, &kind, &arg, &v, tx));
    CHECK(tx[0] != 0);
    CHECK(v > 0 && v < TA_COUNT);                          /* a quick reply reports its act */
    CHECK(find_row("cat", -1, -1) > 3);
    CHECK(find_row("type", -1, -1) > 0);
    CHECK(find_row("bye", -1, -1) == d.nrows - 1);
    CHECK(!talk_scene_row_debug(d.nrows, NULL, NULL, NULL, NULL));
    CHECK_EQ(talk_scene_act_cat(TA_COMPLIMENT), 1);        /* Be nice */
    CHECK_EQ(talk_scene_act_cat(TA_HUG), 6);               /* Gestures */
    CHECK_EQ(talk_scene_act_cat(TA_FLIRT), 7);             /* Romance */
    CHECK_EQ(talk_scene_act_cat(TA_REFUSE_SEXUAL), -1);    /* never a row */
}

TEST(talk_scene_navigation_restarts_the_idle_window)
{
    TalkSceneDebug d;
    int selected;
    town();
    CHECK(open_talk(ID_NANA));
    frames(0, TALK_IDLE_FRAMES - 24);
    CHECK(talk_scene_debug(&d) && !d.busy);
    selected = d.sel;
    press(BTN_DOWN);
    frames(0, 48); /* would have crossed the original silence threshold */
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_EQ(d.sel, selected + 1);
    frames(0, TALK_IDLE_FRAMES - 32);
    CHECK(talk_scene_debug(&d) && d.busy); /* a fresh pause still gets a reply */
}

/* Asking about a day is a spoken view of the live ACT_* schedule.
 * Reading it should neither award anything nor change the actual activity.
 * The activity deliberately changes after Talk opens, proving this is not
 * a stale menu-entry snapshot. */
TEST(talk_scene_day_plan_tracks_actual_activity_without_reward)
{
    TalkSceneDebug d;
    UiDialogDebug box;
    DoomoResident *r;
    int row, cash, problems, memories;
    town();
    CHECK(open_talk(ID_NANA));
    r = town_res(ID_NANA);
    CHECK(r != NULL);
    row = find_row("dayplan", -1, -1);
    CHECK(row > find_row("help", -1, -1));
    r->activity = ACT_CAFE;
    cash = (int)doomo_town.money;
    problems = sim_problem_count();
    memories = talk_mem_count();
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    memset(&box, 0, sizeof box);
    ui_dialog_debug(&box);
    CHECK(box.text != NULL && strstr(box.text, "Brimstone Bites") != NULL);
    CHECK_EQ(r->activity, ACT_CAFE);
    CHECK_EQ((int)doomo_town.money, cash);
    CHECK_EQ(sim_problem_count(), problems);
    CHECK_EQ(talk_mem_count(), memories);
}

TEST(talk_scene_day_plan_offers_live_venue_and_remembers_its_answer)
{
    TalkSceneDebug d;
    UiDialogDebug box;
    const TalkMem *memory;
    DoomoResident *r;
    uint16_t pie, park, wf;
    uint32_t tags[4];
    char label[48];
    town();
    CHECK(talk_lex_find("pie", &pie, &wf, tags) >= 0);
    CHECK(talk_lex_find("park", &park, &wf, tags) >= 0);
    talk_mem_note_topic(ID_NANA, pie);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_A); /* Topic */
    go_to(find_row("pick", 0, pie)); press(BTN_A);

    r = town_res(ID_NANA);
    r->activity = ACT_PARK;
    r->mood = MOOD_HAPPY;
    go_to(find_row("dayplan", -1, -1)); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text != NULL && strstr(box.text, "the park") != NULL);
    CHECK(read_talk_reply());
    memory = talk_mem_find(ID_NANA);
    CHECK(memory && memory->topic_a == pie && memory->topic_b == TC_NONE);
    CHECK_EQ(find_row("followup", 0, park), 0);
    CHECK(talk_scene_debug(&d) && d.sel == 0);
    CHECK(talk_scene_row_debug(0, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Ask about") != NULL && strstr(label, "park") != NULL);

    press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy && d.gate == TG_PASS && d.nlines > 0);
    CHECK(strstr(d.you, "park") != NULL);
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("followup", -1, -1), -1);
    press(BTN_B);
    for (int k = 0; k < 40 && talk_scene_debug(&d) && d.busy; k++) {
        frames(0, 90); press(BTN_A);
    }
    CHECK(!talk_scene_debug(&d));
    memory = talk_mem_find(ID_NANA);
    CHECK(memory && memory->topic_a == park && memory->topic_b == pie);
    CHECK_EQ(r->activity, ACT_PARK);
    CHECK(save_game(1));
    talk_mem_forget(ID_NANA);
    CHECK(load_game(1));
    memory = talk_mem_find(ID_NANA);
    CHECK(memory && memory->topic_a == park && memory->topic_b == pie);
    CHECK(open_talk(ID_NANA));
    CHECK_EQ(find_row("followup", -1, -1), -1);
}

TEST(talk_scene_day_plan_focuses_the_venue_and_rechecks_a_stale_shortcut)
{
    TalkSceneDebug d;
    DoomoResident *r;
    uint16_t cafe, wf;
    uint32_t tags[4];
    char label[48];
    int row, bond, money;
    town();
    doomo_town.minute = 12 * 60;
    CHECK(open_talk(ID_NANA));
    CHECK(talk_lex_find("brimstone bites", &cafe, &wf, tags) >= 0);
    r = town_res(ID_NANA);
    r->activity = ACT_CAFE;
    r->mood = MOOD_HAPPY;
    r->stat[STAT_HUNGER] = r->stat[STAT_ENERGY] = r->stat[STAT_HEALTH] = 90;
    bond = rel_value(ID_NANA, DOOMO_PLAYER_ID);
    money = (int)doomo_town.money;

    go_to(find_row("dayplan", -1, -1)); press(BTN_A);
    CHECK(read_talk_reply());
    row = find_row("out", -1, cafe);
    CHECK_EQ(row, 1);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Brimstone Bites") != NULL);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_STR(d.page, "outing");
    CHECK_EQ(d.sel, find_row("outing", -1, cafe));
    CHECK(d.sel > 0); /* the café is not the first valid option at noon */
    CHECK_EQ(talk_outcome_meet_plan(ID_NANA), -1);
    CHECK(!talk_mem_shared(ID_NANA, TALK_SHARED_INVITED));
    CHECK_EQ(rel_value(ID_NANA, DOOMO_PLAYER_ID), bond);
    CHECK_EQ((int)doomo_town.money, money);

    press(BTN_B); /* cancel without making an offer */
    row = find_row("out", -1, cafe);
    CHECK_EQ(row, 1);
    go_to(row);
    r->activity = ACT_HOME;
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_STR(d.page, "main");
    CHECK_EQ(find_row("out", -1, cafe), -1);
    CHECK(find_row("out", 0, 0) >= 0);
    CHECK_EQ(talk_outcome_meet_plan(ID_NANA), -1);
}

TEST(talk_scene_outing_picker_explains_an_existing_appointment)
{
    TalkSceneDebug d;
    TalkSummary sum = {0};
    TalkOutcome o;
    int i, saw_hint = 0;
    town();
    doomo_town.minute = 12 * 60;
    town_res(ID_NANA)->activity = ACT_HOME;
    sum.avatar = DOOMO_PLAYER_ID;
    sum.n = sum.nev = 1;
    sum.id[0] = ID_NANA;
    sum.ev[0].kind = TEV_ACT_INVITE;
    sum.ev[0].b = ACT_CAFE;
    talk_outcome_apply(&sum, &o);
    CHECK_EQ(o.invited, 1);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("out", 0, 0)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_STR(d.page, "main");
    for (i = 0; ui_toast_text(i); i++)
        if (strstr(ui_toast_text(i), "Brimstone Bites")) saw_hint = 1;
    CHECK(saw_hint);
    CHECK_EQ(talk_outcome_meet_plan(ID_NANA), ACT_CAFE);
}

TEST(talk_scene_day_plan_invitation_round_trips_the_confirmed_destination)
{
    TalkSceneDebug d;
    DoomoResident *r;
    int attempt, k, row;
    town();
    doomo_town.minute = 12 * 60;
    r = town_res(ID_NANA);
    /* A trusted friend is likely to accept. The real reply still decides. */
    for (attempt = 0; attempt < 8 && talk_outcome_meet_plan(ID_NANA) < 0; attempt++) {
        rel_adjust(ID_NANA, DOOMO_PLAYER_ID, 100);
        rel_adjust(DOOMO_PLAYER_ID, ID_NANA, 100);
        r->stat[STAT_HUNGER] = r->stat[STAT_ENERGY] = r->stat[STAT_HEALTH] = 90;
        CHECK(open_talk(ID_NANA));
        r->activity = ACT_CAFE;
        r->mood = MOOD_HAPPY;
        go_to(find_row("dayplan", -1, -1)); press(BTN_A);
        CHECK(read_talk_reply());
        row = find_row("out", -1, -1);
        CHECK_EQ(row, 1);
        go_to(row); press(BTN_A);
        CHECK(talk_scene_debug(&d) && strcmp(d.page, "outing") == 0);
        CHECK(!talk_mem_shared(ID_NANA, TALK_SHARED_INVITED));
        press(BTN_A);  /* Offer the highlighted café. */
        read_talk_reply();
        if (talk_scene_debug(&d) && !d.busy) press(BTN_B);
        for (k = 0; k < 40 && talk_scene_debug(&d) && d.busy; k++) {
            frames(0, 90); press(BTN_A);
        }
        CHECK(!talk_scene_debug(&d));
    }
    CHECK_EQ(talk_outcome_meet_plan(ID_NANA), ACT_CAFE);
    CHECK(talk_mem_shared(ID_NANA, TALK_SHARED_INVITED));
    CHECK(!talk_mem_shared(ID_NANA, TALK_SHARED_PLAYED));
    CHECK(save_game(1));
    talk_outcome_reset();
    CHECK(load_game(1));
    sim_init();
    CHECK_EQ(talk_outcome_meet_ready(ACT_CAFE), ID_NANA);
    CHECK_EQ(talk_outcome_meet_kind(ID_NANA, ACT_CAFE, TALK_MEET_CHAT), ID_NANA);
    CHECK(talk_mem_shared(ID_NANA, TALK_SHARED_PLAYED));
}

TEST(talk_scene_day_plan_offer_expires_when_you_turn_to_someone_else)
{
    TalkSceneDebug d;
    const TalkMem *memory;
    DoomoResident *r;
    int other = roster_find("Steamy");
    town();
    CHECK(other >= 0);
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    r = town_res(ID_NANA);
    r->activity = ACT_PARK;
    r->mood = MOOD_HAPPY;
    go_to(find_row("dayplan", -1, -1)); press(BTN_A);
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("followup", -1, -1), 0);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == other);
    CHECK_EQ(find_row("followup", -1, -1), -1);
    press(BTN_SELECT); /* everyone */
    press(BTN_SELECT); /* Nana */
    CHECK(talk_scene_debug(&d) && d.to_id == ID_NANA);
    CHECK_EQ(find_row("followup", -1, -1), -1);
    scene_pop();
    memory = talk_mem_find(ID_NANA);
    CHECK(!memory || memory->topic_a == TC_NONE);
}

TEST(talk_scene_day_plan_respects_audience_and_requests_for_space)
{
    TalkSceneDebug d;
    UiDialogDebug box;
    DoomoResident *r;
    int child = ID_PIP;
    town();
    talk_scene_party(&child, 1);
    CHECK(open_talk(ID_NANA));
    r = town_res(ID_NANA);
    r->activity = ACT_VAPE_SHOP;
    r->mood = MOOD_HAPPY;
    go_to(find_row("dayplan", -1, -1)); press(BTN_A);
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("followup", -1, -1), -1);

    r->activity = ACT_PARK;
    r->mood = MOOD_SLEEPY;
    go_to(find_row("dayplan", -1, -1)); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text != NULL && strstr(box.text, "quiet day") != NULL);
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("followup", -1, -1), -1);

    r->mood = MOOD_HAPPY;
    go_to(find_row("dayplan", -1, -1)); press(BTN_A);
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("followup", -1, -1), 0);
    r->mood = MOOD_ANGRY;
    press(BTN_A); /* The menu was built before the mood changed. */
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_EQ(find_row("followup", -1, -1), -1);
}

/* The thought bubble is backed by the simulation's real problem queue, not
 * arbitrary Talk text. Reading the thought does not solve it; choosing the
 * corresponding care action does, and refreshes the main page afterwards. */
TEST(talk_scene_thought_bubble_leads_to_real_care)
{
    TalkSceneDebug d;
    DoomoResident *r;
    int row, k;
    town();
    sim_init();
    r = town_res(ID_NANA);
    CHECK(r != NULL);
    r->stat[STAT_HYGIENE] = 20;
    CHECK(sim_problem_raise(ID_NANA, PROB_DIRTY, -1, 0) >= 0);
    CHECK(open_talk(ID_NANA));
    row = find_row("concern", PROB_DIRTY, -1);
    CHECK(row > find_row("help", -1, -1));
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "concern");
    row = find_row("concerninfo", PROB_DIRTY, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(sim_problem_for(ID_NANA) >= 0); /* listening is not free problem resolution */
    CHECK(!unlock_has(UL_FP_HELPER));
    for (k = 0; k < 40 && talk_scene_debug(&d) && d.busy; k++) {
        frames(0, 60); press(BTN_A);
    }
    CHECK(talk_scene_debug(&d) && !d.busy);
    row = find_row("concernact", PROB_DIRTY, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(r->stat[STAT_HYGIENE] >= 95);
    CHECK_EQ(sim_problem_for(ID_NANA), -1);
    CHECK(unlock_has(UL_FP_HELPER));
    CHECK(talk_scene_debug(&d) && d.busy);
}

/* A requested item must really be held, can be delivered only once, and
 * must not pay out simply because a thought bubble was inspected. */
TEST(talk_scene_thought_item_requires_inventory_and_delivers_once)
{
    TalkSceneDebug d;
    int row, item = ITEM_PLUSHIE, cash;
    town();
    while (inv_count(item) > 0) CHECK(inv_take(item, 1));
    CHECK(sim_problem_raise(ID_NANA, PROB_WANTS_ITEM, -1, item) >= 0);
    CHECK(open_talk(ID_NANA));
    cash = (int)doomo_town.money;
    row = find_row("concern", PROB_WANTS_ITEM, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "concern");
    row = find_row("concernact", PROB_WANTS_ITEM, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(sim_problem_for(ID_NANA) >= 0);
    CHECK_EQ((int)doomo_town.money, cash);
    CHECK_EQ(inv_count(item), 0);
    CHECK(!unlock_has(UL_FP_HELPER));
    CHECK(inv_add(item, 1) >= 1);
    press(BTN_A); /* the same live row now has the missing item */
    CHECK_EQ(inv_count(item), 0);
    CHECK_EQ(sim_problem_for(ID_NANA), -1);
    CHECK(unlock_has(UL_FP_HELPER));
    CHECK(talk_scene_debug(&d) && d.busy);
}

/* Replacing a request, even with the same kind of request, must not let
 * an already-selected action consume a different item. */
TEST(talk_scene_stale_concern_does_not_consume_a_replacement_item)
{
    TalkSceneDebug d;
    int first = ITEM_PLUSHIE, second = ITEM_CUPCAKE;
    int count1, count2, row, pi;
    extern void sim_problem_remove(int index);
    town();
    CHECK(inv_add(first, 1) > 0);
    CHECK(inv_add(second, 1) > 0);
    CHECK(sim_problem_raise(ID_NANA, PROB_WANTS_ITEM, -1, first) >= 0);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("concern", PROB_WANTS_ITEM, -1)); press(BTN_A);
    row = find_row("concernact", PROB_WANTS_ITEM, -1);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row);
    count1 = inv_count(first);
    count2 = inv_count(second);
    pi = sim_problem_for(ID_NANA);
    CHECK(pi >= 0);
    if (pi < 0) return;
    sim_problem_remove(pi);
    CHECK(sim_problem_raise(ID_NANA, PROB_WANTS_ITEM, -1, second) >= 0);
    press(BTN_A);
    CHECK_EQ(inv_count(first), count1);
    CHECK_EQ(inv_count(second), count2);
    CHECK(sim_problem_for(ID_NANA) >= 0);
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_STR(d.page, "concern");
    go_to(find_row("concernact", PROB_WANTS_ITEM, -1)); press(BTN_A);
    CHECK_EQ(inv_count(first), count1);
    CHECK_EQ(inv_count(second), count2 - 1);
}

TEST(talk_scene_needs_help_changes_real_sim_stats)
{
    TalkSceneDebug d;
    DoomoResident *r;
    int row, before, food;
    town();
    r = town_res(ID_NANA);
    r->stat[STAT_HYGIENE] = 30;
    r->stat[STAT_HAPPY] = 25;
    r->stat[STAT_SOCIAL] = 30;
    r->stat[STAT_HEALTH] = 30;
    r->stat[STAT_HUNGER] = 25;
    CHECK(inv_add(ITEM_CUPCAKE, 1) >= 1);
    CHECK(inv_add(ITEM_MEDICINE, 1) >= 1);
    CHECK(open_talk(ID_NANA));
    row = find_row("help", -1, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "care") == 0);
    CHECK(find_row("comfort", -1, -1) >= 0);
    CHECK(find_row("clean", -1, -1) >= 0);
    CHECK(find_row("feed", -1, -1) >= 0);
    CHECK(find_row("heal", -1, -1) >= 0);
    before = r->stat[STAT_HYGIENE];
    go_to(find_row("clean", -1, -1)); press(BTN_A);
    CHECK(r->stat[STAT_HYGIENE] > before);
    CHECK(talk_scene_debug(&d) && d.busy);
    {
        int step;
        for (step = 0; step < 40 && talk_scene_debug(&d) && d.busy; step++) {
            frames(0, 30);
            press(BTN_A);
        }
        CHECK(talk_scene_debug(&d) && !d.busy);
    }
    row = find_row("help", -1, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    row = find_row("feed", -1, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "feed") == 0);
    food = find_row("feeditem", ITEM_CUPCAKE, -1);
    CHECK(food >= 0);
    before = inv_count(ITEM_CUPCAKE);
    go_to(food); press(BTN_A);
    CHECK_EQ(inv_count(ITEM_CUPCAKE), before - 1);
    CHECK(talk_scene_debug(&d) && d.busy);
}

TEST(talk_scene_changing_listener_closes_the_previous_outing_picker)
{
    TalkSceneDebug d;
    int other = roster_find("Steamy");
    town();
    doomo_town.minute = 12 * 60;
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("out", -1, -1)); press(BTN_A);
    CHECK(find_row("outing", -1, -1) >= 0);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == other);
    CHECK_STR(d.page, "main");
    CHECK_EQ(find_row("outing", -1, -1), -1);
    go_to(find_row("out", -1, -1)); press(BTN_A);
    CHECK(find_row("outing", -1, -1) >= 0);
    press(BTN_SELECT);  /* Everyone cannot inherit a single resident's invitation. */
    CHECK(talk_scene_debug(&d) && d.to_id == -1);
    CHECK_STR(d.page, "main");
    CHECK_EQ(find_row("outing", -1, -1), -1);
    CHECK_EQ(talk_outcome_meet_plan(ID_NANA), -1);
    CHECK_EQ(talk_outcome_meet_plan(other), -1);
}

TEST(talk_scene_a_pending_question_belongs_to_its_original_listener)
{
    TalkSceneDebug d;
    int other = roster_find("Steamy");
    town();
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("cat", talk_scene_act_cat(TA_ASK_ABOUT), -1)); press(BTN_A);
    go_to(find_row("act", TA_ASK_ABOUT, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "topic") == 0);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == other);
    CHECK_STR(d.page, "main");
    CHECK(!d.busy && !d.you[0]);
}

TEST(talk_scene_controller_skips_an_unavailable_listener)
{
    TalkSceneDebug d;
    int other = roster_find("Steamy");
    town();
    CHECK(other >= 0);
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    CHECK(talk_scene_debug(&d) && d.nparts == 2);
    /* A participant can become unavailable while the scene is open. */
    town_res(other)->status = RES_EMPTY;
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == -1);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == ID_NANA);
}

TEST(talk_scene_stale_gift_does_not_transfer_to_another_listener)
{
    TalkSceneDebug d;
    int other = roster_find("Steamy"), count, row;
    town();
    CHECK(other >= 0);
    CHECK(inv_add(ITEM_PLUSHIE, 1) > 0);
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    row = find_row("give", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    row = find_row("giveitem", ITEM_PLUSHIE, -1);
    CHECK(row >= 0);
    go_to(row);
    count = inv_count(ITEM_PLUSHIE);
    town_res(ID_NANA)->status = RES_EMPTY;
    press(BTN_A);
    CHECK_EQ(inv_count(ITEM_PLUSHIE), count);
    CHECK(talk_scene_debug(&d) && d.to_id == other);
    CHECK_STR(d.page, "main");
}

TEST(talk_scene_everyone_options_keeps_the_cursor_on_a_visible_action)
{
    TalkSceneDebug d;
    int other = roster_find("Steamy");
    town();
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    press(BTN_SELECT);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1));
    frames(BTN_SELECT, 1);  /* Check the first frame shown for Everyone. */
    CHECK(talk_scene_debug(&d) && d.to_id == -1);
    CHECK_STR(d.page, "more");
    CHECK(d.sel >= 0 && d.sel < d.nrows);
}

TEST(talk_scene_group_menu_hides_single_recipient_actions)
{
    TalkSceneDebug d;
    int other;
    town();
    other = roster_find("Steamy");
    CHECK(other >= 0);
    if (other < 0) return;
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    CHECK(find_row("out", -1, -1) >= 0);
    CHECK(find_row("give", -1, -1) >= 0);
    press(BTN_SELECT);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == -1);
    CHECK_EQ(find_row("out", -1, -1), -1);
    CHECK_EQ(find_row("play", -1, -1), -1);
    CHECK_EQ(find_row("show", -1, -1), -1);
    CHECK_EQ(find_row("give", -1, -1), -1);
    CHECK_EQ(find_row("help", -1, -1), -1);
    CHECK_EQ(find_row("quick", -1, TA_INVITE), -1);
    CHECK_EQ(find_row("quick", -1, TA_OFFER), -1);
    CHECK_EQ(find_row("quick", -1, TA_GIVE), -1);
    go_to(find_row("cat", talk_scene_act_cat(TA_INVITE), -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "acts") == 0);
    CHECK_EQ(find_row("act", TA_INVITE, -1), -1);
    CHECK_EQ(find_row("act", TA_OFFER, -1), -1);
    press(BTN_B);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == ID_NANA);
    CHECK(find_row("out", -1, -1) >= 0);
    CHECK(find_row("give", -1, -1) >= 0);
    CHECK(find_row("help", -1, -1) >= 0);
}

TEST(talk_scene_topic_picker_has_unique_audience_safe_choices)
{
    TalkSceneDebug d;
    TalkAudience aud;
    int child = ID_PIP, i, j, count = 0;
    uint16_t chosen[40];  /* Talk's existing bounded 40-row picker */
    town();
    talk_scene_party(&child, 1);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("topic", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "topic") == 0);
    talk_safe_ctx(playas_avatar(), d.ids, d.nparts, d.to, &aud);
    CHECK(aud.any_minor);
    CHECK_EQ(find_row("notopic", -1, -1), 0);
    for (i = 0; i < d.nrows; i++) {
        const char *kind = "";
        int value = 0;
        CHECK(talk_scene_row_debug(i, &kind, NULL, &value, NULL));
        if (strcmp(kind, "pick") && strcmp(kind, "topiclink")) continue;
        CHECK(value > 0 && talk_gen_concept_ok((uint16_t)value, &aud));
        for (j = 0; j < count; j++) CHECK(chosen[j] != value);
        CHECK(count < (int)DOOMO_COUNTOF(chosen));
        if (count < (int)DOOMO_COUNTOF(chosen)) chosen[count++] = (uint16_t)value;
    }
    CHECK(count >= 10);
}

TEST(talk_scene_browse_topics_keeps_quick_menu_and_audience_rules)
{
    TalkSceneDebug d;
    TalkAudience aud;
    int group, child = ID_PIP;
    town();
    talk_scene_party(&child, 1);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("topic", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && !strcmp(d.page, "topic"));
    CHECK_EQ(find_row("notopic", -1, -1), 0);
    CHECK_EQ(find_row("browse", -1, -1), d.nrows - 1);
    go_to(find_row("browse", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && !strcmp(d.page, "browse"));
    CHECK_EQ(d.nrows, 14);
    talk_safe_ctx(playas_avatar(), d.ids, d.nparts, d.to, &aud);
    CHECK(aud.any_minor);
    for (group = 0; group < 14; group++) {
        int i;
        go_to(find_row("browsegroup", group, -1)); press(BTN_A);
        CHECK(talk_scene_debug(&d) && !strcmp(d.page, "browsetopics"));
        CHECK(d.nrows >= 2);
        for (i = 0; i < d.nrows; i++) {
            int value = 0;
            CHECK(talk_scene_row_debug(i, NULL, NULL, &value, NULL));
            CHECK(talk_gen_casual_topic_ok((uint16_t)value, &aud));
        }
        press(BTN_B);
        CHECK(talk_scene_debug(&d) && !strcmp(d.page, "browse"));
    }
    press(BTN_B);
    CHECK(talk_scene_debug(&d) && !strcmp(d.page, "topic"));
    press(BTN_B);
    CHECK(talk_scene_debug(&d) && !strcmp(d.page, "main"));
}

TEST(talk_scene_real_outing_menu_and_play_action)
{
    TalkSceneDebug d;
    DoomoResident *r;
    int row, i, venues = 0, happy, energy;
    town();
    doomo_town.minute = 12 * 60;  /* park and outdoor venues open */
    r = town_res(ID_NANA);
    r->activity = ACT_HOME;
    r->stat[STAT_HUNGER] = 80;
    r->stat[STAT_ENERGY] = 80;
    r->stat[STAT_HEALTH] = 85;
    r->stat[STAT_HAPPY] = 50;
    r->stat[STAT_SOCIAL] = 50;
    CHECK(open_talk(ID_NANA));
    row = find_row("out", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "outing") == 0);
    for (i = 0; i < d.nrows; i++) {
        const char *kind = "";
        int arg, value;
        talk_scene_row_debug(i, &kind, &arg, &value, NULL);
        if (strcmp(kind, "outing") == 0 && value > 0) {
            int venue = talk_act_venue_of((uint16_t)value);
            CHECK(venue >= 0 && venue < ACT_COUNT);
            venues |= 1 << venue;
        }
    }
    CHECK_EQ(venues, (1 << ACT_PARK) | (1 << ACT_CAFE) | (1 << ACT_SHOP) |
                     (1 << ACT_CHURCH) | (1 << ACT_WORKSHOP) | (1 << ACT_BEACH) |
                     (1 << ACT_CONCERT) | (1 << ACT_VAPE_SHOP));
    press(BTN_B);                   /* back without promising an outing */
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "main") == 0);
    row = find_row("play", -1, -1);
    CHECK(row >= 0);
    happy = r->stat[STAT_HAPPY];
    energy = r->stat[STAT_ENERGY];
    go_to(row);
    press(BTN_A);
    CHECK(r->stat[STAT_HAPPY] > happy);
    CHECK(r->stat[STAT_ENERGY] < energy);
    CHECK(talk_scene_debug(&d) && d.busy);
}

TEST(talk_scene_show_only_a_real_held_item)
{
    TalkSceneDebug d;
    int row, i, shown = 0, count;
    town();
    {
        int before = inv_count(ITEM_PLUSHIE);
        CHECK(before < 99);
        CHECK(inv_add(ITEM_PLUSHIE, 1) == before + 1);
    }
    CHECK(open_talk(ID_NANA));
    row = find_row("show", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "show") == 0);
    for (i = 0; i < d.nrows; i++) {
        const char *kind = "";
        int item = -1;
        talk_scene_row_debug(i, &kind, &item, NULL, NULL);
        if (strcmp(kind, "showitem") == 0 && item == ITEM_PLUSHIE) {
            shown = i + 1;
            break;
        }
    }
    CHECK(shown > 0);
    count = inv_count(ITEM_PLUSHIE);
    go_to(shown - 1);
    press(BTN_A);
    CHECK_EQ(inv_count(ITEM_PLUSHIE), count); /* show never steals the item */
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(strstr(d.you, "Plushie") != NULL || strstr(d.you, "plushie") != NULL);
}

TEST(talk_scene_give_a_real_item_and_apply_care)
{
    TalkSceneDebug d;
    int row, i, gift = -1, count;
    town();
    {
        int before = inv_count(ITEM_PLUSHIE);
        CHECK(before < 99);
        CHECK(inv_add(ITEM_PLUSHIE, 1) == before + 1);
    }
    CHECK(open_talk(ID_NANA));
    row = find_row("give", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "give") == 0);
    for (i = 0; i < d.nrows; i++) {
        const char *kind = "";
        int arg = -1;
        talk_scene_row_debug(i, &kind, &arg, NULL, NULL);
        if (strcmp(kind, "giveitem") == 0 && arg == ITEM_PLUSHIE) {
            gift = i;
            break;
        }
    }
    CHECK(gift >= 0);
    count = inv_count(ITEM_PLUSHIE);
    go_to(gift);
    press(BTN_A);
    CHECK_EQ(inv_count(ITEM_PLUSHIE), count - 1);
    CHECK(talk_scene_debug(&d) && d.busy);
}

TEST(talk_scene_only_remembers_actual_shared_events)
{
    TalkSceneDebug d;
    int row;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK_EQ(find_row("remember", -1, -1), -1);
    talk_mem_note_shared(ID_NANA, TALK_SHARED_GIFTED);
    /* Rebuild the main menu when the player returns from Options. */
    row = find_row("more", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    press(BTN_B);
    row = find_row("remember", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(strstr(d.you, "Remember") != NULL);
}

TEST(talk_scene_history_only_recalls_real_events_and_favors)
{
    TalkSceneDebug d;
    UiDialogDebug box;
    const char *kind = "";
    char label[64];
    int row;
    town();
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1));
    press(BTN_A);
    row = find_row("history", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "history");
    CHECK(find_row("historyinfo", -1, -1) >= 0);
    CHECK_EQ(find_row("historyquest", -1, -1), -1);
    CHECK_EQ(find_row("historyevent", -1, -1), -1); /* no invented past */
    press(BTN_B);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "more"); /* B goes to Options, not goodbye */

    talk_mem_note_shared(ID_NANA, TALK_SHARED_PLAYED | TALK_SHARED_GIFTED);
    CHECK(talk_mem_quest_set(ID_NANA, TQK_FETCH, TQS_ACTIVE, 3, 0));
    CHECK_EQ(talk_mem_pinned_count(), 1);
    row = find_row("history", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "history");
    row = find_row("historyinfo", -1, -1);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, &kind, NULL, NULL, label));
    CHECK(strstr(label, "1 open") != NULL);
    CHECK(find_row("historyquest", TQK_FETCH, -1) >= 0);
    CHECK(find_row("historyevent", TALK_SHARED_PLAYED, -1) >= 0);
    CHECK(find_row("historyevent", TALK_SHARED_GIFTED, -1) >= 0);
    CHECK_EQ(find_row("historyevent", TALK_SHARED_INVITED, -1), -1);
    row = find_row("historyevent", TALK_SHARED_GIFTED, -1);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    memset(&box, 0, sizeof box);
    ui_dialog_debug(&box);
    CHECK(box.text != NULL && (strstr(box.text, "gift") != NULL ||
                                strstr(box.text, "present") != NULL));
}

TEST(talk_scene_history_names_a_completed_meetup_after_reloading)
{
    TalkSummary sum = {0};
    TalkOutcome outcome;
    UiDialogDebug box;
    char label[48];
    int row, avatar, other, cash, news, bond, i, found = 0;
    town();
    talk_outcome_reset();
    doomo_town.minute = 12 * 60;
    avatar = playas_slot();
    other = roster_find("Steamy");
    CHECK(other >= 0 && other != ID_NANA);
    sum.avatar = avatar;
    sum.n = 1;
    sum.nev = 1;
    sum.ev[0].kind = TEV_ACT_INVITE;
    sum.ev[0].b = ACT_CAFE;
    sum.id[0] = other;
    town_res(other)->activity = ACT_HOME;
    talk_outcome_apply(&sum, &outcome);
    CHECK_EQ(outcome.invited, 1);
    sum.id[0] = ID_NANA;
    town_res(ID_NANA)->activity = ACT_HOME;
    talk_outcome_apply(&sum, &outcome);
    CHECK_EQ(outcome.invited, 1);
    CHECK_EQ(talk_outcome_meet_ready(ACT_CAFE), other);

    /* A visit with somebody else is not this avatar's experience. */
    sim_news_rec(NT_TALK_MEET, ACT_PARK, NEWS_IDS(ID_NANA, ID_PIP, NEWS_NONE));
    CHECK(open_talk(ID_NANA));
    row = find_row("meetplan", 0, ACT_CAFE);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    for (i = 0; ui_toast_text(i); i++)
        if (strstr(ui_toast_text(i), "Visit Brimstone Bites")) found = 1;
    CHECK(found); /* both guests are still there */
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    CHECK(find_row("historyevent", TALK_SHARED_INVITED, -1) >= 0);
    CHECK_EQ(find_row("meetmemory", -1, -1), -1);
    scene_set(&SCENE_TITLE, 0);

    CHECK_EQ(talk_outcome_meet_kind(ID_NANA, ACT_CAFE, TALK_MEET_CHAT), ID_NANA);
    CHECK(save_game(1));
    sim_news_clear();
    CHECK(load_game(1));
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    row = find_row("meetmemory", 0, ACT_CAFE);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Brimstone Bites") != NULL);
    cash = (int)doomo_town.money;
    news = sim_news_count();
    bond = rel_value(ID_NANA, avatar);
    go_to(row); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text && strstr(box.text, "Brimstone Bites") != NULL);
    CHECK_EQ((int)doomo_town.money, cash);
    CHECK_EQ(sim_news_count(), news);
    CHECK_EQ(rel_value(ID_NANA, avatar), bond);
}

TEST(talk_scene_visit_history_outlives_news_and_recent_topics)
{
    TalkSummary sum = {0};
    TalkOutcome out;
    TalkSceneDebug d;
    UiDialogDebug box;
    int i, cafe, park;
    town();
    doomo_town.minute = 12 * 60;
    sum.avatar = DOOMO_PLAYER_ID;
    sum.n = sum.nev = 1;
    sum.id[0] = ID_NANA;
    sum.ev[0].kind = TEV_ACT_INVITE;
    sum.ev[0].b = ACT_CAFE;
    town_res(ID_NANA)->activity = ACT_HOME;
    talk_outcome_apply(&sum, &out);
    CHECK_EQ(out.invited, 1);
    CHECK_EQ(talk_outcome_meet_kind(ID_NANA, ACT_CAFE, TALK_MEET_CHAT), ID_NANA);
    doomo_town.day++;
    sum.ev[0].b = ACT_PARK;
    talk_outcome_apply(&sum, &out);
    CHECK_EQ(out.invited, 1);
    CHECK_EQ(talk_outcome_meet_kind(ID_NANA, ACT_PARK, TALK_MEET_CHAT), ID_NANA);

    for (i = 0; i < NEWS_MAX; i++) sim_news_rec(NT_PIE, 0, NEWS_IDS(ID_NANA, NEWS_NONE, NEWS_NONE));
    talk_mem_forget(ID_NANA); /* even if this resident's recent-topic row was evicted */
    doomo_town.day += 30;
    CHECK(save_game(1));
    town_new(TOWN_FREEPLAY, 13, TOWN_POP_PREMADE);
    CHECK(load_game(1));
    sim_init();
    CHECK(open_talk(ID_NANA));
    CHECK(find_row("remember", -1, -1) >= 0);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "history") == 0);
    park = find_row("meetmemory", 0, ACT_PARK);
    cafe = find_row("meetmemory", 0, ACT_CAFE);
    CHECK(park >= 0 && cafe > park);
    go_to(cafe); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text && strstr(box.text, "Brimstone Bites"));
}

TEST(talk_scene_journal_can_revisit_older_trips_to_the_same_place)
{
    UiDialogDebug box;
    char label[48];
    int journal, row;
    town();
    doomo_town.day = 8;
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_PARK);
    doomo_town.day += 25u * 336u;
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_PARK);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    journal = find_row("journal", -1, -1);
    CHECK(journal >= 0);
    if (journal < 0) return;
    go_to(journal); press(BTN_A);
    row = find_row("journalvisit", 1, ACT_PARK);
    CHECK(row >= 0);
    if (row < 0) return;
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Y1 ") && strstr(label, "park"));
    go_to(row); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text && strstr(box.text, "park") && strstr(box.text, "Y1 "));
}

TEST(talk_scene_saved_outing_can_lead_to_a_conversation_about_the_place)
{
    TalkSceneDebug d;
    int row;
    town();
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_CAFE);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    go_to(find_row("journal", -1, -1)); press(BTN_A);
    go_to(find_row("journalvisit", 0, ACT_CAFE)); press(BTN_A);
    CHECK(read_talk_reply());
    row = find_row("followup", 0, -1);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(strstr(d.you, "Brimstone Bites") != NULL);
}

TEST(talk_scene_revisits_a_saved_venue_through_a_real_invitation)
{
    TalkSceneDebug d;
    DoomoResident *r;
    uint16_t cafe;
    int attempt, row;
    town();
    doomo_town.minute = 12 * 60;
    r = town_res(ID_NANA);
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_CAFE);
    doomo_town.day++;
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_PARK);
    rel_adjust(ID_NANA, DOOMO_PLAYER_ID, 100);
    rel_adjust(DOOMO_PLAYER_ID, ID_NANA, 100);
    for (attempt = 0; attempt < 8 && talk_outcome_meet_plan(ID_NANA) < 0; attempt++) {
        CHECK(open_talk(ID_NANA));
        CHECK(talk_lex_find("brimstone bites", &cafe, NULL, NULL) >= 0);
        r->activity = ACT_HOME;
        r->mood = MOOD_HAPPY;
        r->stat[STAT_HUNGER] = r->stat[STAT_ENERGY] = r->stat[STAT_HEALTH] = 90;
        go_to(find_row("more", -1, -1)); press(BTN_A);
        go_to(find_row("history", -1, -1)); press(BTN_A);
        go_to(find_row("journal", 0, -1)); press(BTN_A);
        go_to(find_row("journalvisit", 1, ACT_CAFE)); press(BTN_A);
        CHECK(read_talk_reply());
        row = find_row("out", -1, cafe);
        CHECK(row >= 0);
        go_to(row); press(BTN_A);
        CHECK(talk_scene_debug(&d) && strcmp(d.page, "outing") == 0);
        CHECK_EQ(d.sel, find_row("outing", -1, cafe));
        CHECK_EQ(talk_outcome_meet_plan(ID_NANA), -1);
        press(BTN_A);
        if (read_talk_reply()) { scene_pop(); frames(0, 1); }
        CHECK(!talk_scene_debug(&d));
    }
    CHECK_EQ(talk_outcome_meet_plan(ID_NANA), ACT_CAFE);
    CHECK(save_game(1) && load_game(1));
    CHECK_EQ(talk_outcome_meet_plan(ID_NANA), ACT_CAFE);
}

TEST(talk_scene_venue_answers_can_recall_the_latest_shared_date)
{
    TalkSceneDebug d;
    UiDialogDebug box;
    DoomoResident *r;
    char label[48];
    int other = roster_find("Steamy"), row;
    town();
    CHECK(other >= 0);
    doomo_town.day = 7;
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_PARK);
    doomo_town.day++;
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_PARK);
    doomo_town.day++;
    talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_CAFE);
    talk_visit_note(ID_NANA, other, ACT_PARK);
    CHECK(save_game(1) && load_game(1));
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    CHECK_EQ(find_row("topicmemory", -1, -1), -1);
    r = town_res(ID_NANA);
    r->activity = ACT_PARK;
    r->mood = MOOD_HAPPY;
    go_to(find_row("dayplan", -1, -1)); press(BTN_A);
    CHECK(read_talk_reply());
    go_to(find_row("followup", -1, -1)); press(BTN_A);
    CHECK(read_talk_reply());

    row = find_row("topicmemory", ACT_PARK, 8);
    CHECK(row >= 0);
    if (row < 0) return;
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "park") && strstr(label, "Y1 4/9"));
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == other);
    CHECK_EQ(find_row("topicmemory", -1, -1), -1);
    press(BTN_SELECT); /* Everyone. */
    CHECK_EQ(find_row("topicmemory", -1, -1), -1);
    press(BTN_SELECT);
    go_to(find_row("topicmemory", ACT_PARK, 8)); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text && strstr(box.text, "park") && strstr(box.text, "Y1 4/9"));
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("topicmemory", -1, -1), -1);
    CHECK(find_row("followup", -1, -1) >= 0);
}

TEST(talk_scene_journal_jumps_between_the_oldest_and_newest_pages)
{
    int i, row;
    char label[48];
    town();
    for (i = 0; i < 20; i++) {
        doomo_town.day = (uint32_t)i * SIM_YEAR_DAYS;
        talk_visit_note(ID_NANA, DOOMO_PLAYER_ID, ACT_PARK);
    }
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    go_to(find_row("journal", -1, -1)); press(BTN_A);
    row = find_row("journalolder", 1, -1);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row); press(BTN_A);
    CHECK(talk_scene_row_debug(find_row("journalvisit", 3, ACT_PARK), NULL, NULL, NULL, label));
    CHECK(strstr(label, "Y1 ") != NULL);
    CHECK_EQ(find_row("journalolder", -1, -1), -1);
    row = find_row("journalnewer", 1, -1);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row); press(BTN_A);
    CHECK(talk_scene_row_debug(find_row("journalvisit", 0, ACT_PARK), NULL, NULL, NULL, label));
    CHECK(strstr(label, "Y20 ") != NULL);
    CHECK_EQ(find_row("journalnewer", -1, -1), -1);
}

TEST(talk_scene_personal_journal_can_apologize_for_saved_hurt)
{
    TalkSceneDebug d;
    UiDialogDebug box;
    TalkMemoryEvent saved[3] = {{0}};
    int row;
    town();
    doomo_town.day = 8;
    talk_event_note(TALK_EV_HURT, ID_NANA, DOOMO_PLAYER_ID, TALK_PLACE_HOME);
    doomo_town.day = 10;
    talk_event_note(TALK_EV_HURT, ID_NANA, DOOMO_PLAYER_ID, ACT_CAFE + 1);
    doomo_town.day = 12;
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    go_to(find_row("journal", 1, -1)); press(BTN_A);
    go_to(find_row("journalvisit", 1, TALK_EV_HURT)); press(BTN_A);
    CHECK(read_talk_reply());
    row = find_row("journalrepair", -1, -1);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy && d.gate == TG_PASS);
    CHECK(strstr(d.you, "times I hurt you") && strstr(d.you, "Y1 4/9"));
    CHECK(read_talk_reply());
    scene_pop();
    CHECK_EQ(talk_event_page(ID_NANA, DOOMO_PLAYER_ID, 0, saved, 3), 3);
    CHECK_EQ(saved[0].kind, TALK_EV_APOLOGY);
    CHECK_EQ(saved[0].day, 12);
    CHECK(talk_event_after(ID_NANA, DOOMO_PLAYER_ID, &saved[1], TALK_EV_APOLOGY));
    CHECK(talk_event_after(ID_NANA, DOOMO_PLAYER_ID, &saved[2], TALK_EV_APOLOGY));
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    go_to(find_row("journal", 1, -1)); press(BTN_A);
    go_to(find_row("journalvisit", 1, TALK_EV_HURT)); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text && strstr(box.text, "You apologized on Y1 4/13"));
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("journalrepair", -1, -1), -1);
}

TEST(talk_scene_event_journals_distinguish_personal_and_island_history)
{
    UiDialogDebug box;
    char label[48];
    int row;
    town();
    doomo_town.day = 8;
    talk_event_note(TALK_EV_ARGUMENT, ID_NANA, 13, ACT_CAFE + 1);
    rel_set_kind(ID_NANA, 13, REL_RIVAL);
    doomo_town.day++;
    sim_make_up(ID_NANA, 13);
    doomo_town.day = 8 + SIM_YEAR_DAYS;
    talk_event_note(TALK_EV_BATTLE_LOST, -1, -1, TALK_PLACE_NEST_FUN_FAIR);
    CHECK(save_game(1));
    CHECK(load_game(1));
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    row = find_row("journal", 1, -1);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK_STR(label, "Personal memories >");
    go_to(row); press(BTN_A);
    row = find_row("journalvisit", 1, TALK_EV_ARGUMENT);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Y1 4/9 Argument") != NULL);
    go_to(row); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text && strstr(box.text, "Rivet") && strstr(box.text, "Brimstone Bites") && strstr(box.text, "Y1 4/9"));
    CHECK(box.text && strstr(box.text, "talked it through on Y1 4/10"));
    CHECK(read_talk_reply());
    press(BTN_B);
    row = find_row("journal", 2, -1);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK_STR(label, "Island history >");
    go_to(row); press(BTN_A);
    row = find_row("journalvisit", 0, TALK_EV_BATTLE_LOST);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Y2 4/9 Battle lost") && strstr(label, "Fun Fair"));
    go_to(row); press(BTN_A);
    ui_dialog_debug(&box);
    CHECK(box.text && strstr(box.text, "island journal") && strstr(box.text, "Fun Fair"));
}

TEST(talk_scene_history_reports_real_favor_progress)
{
    TalkSceneDebug d;
    TalkQuest q;
    const char *kind;
    char label[64];
    int row, i, saw_goal = 0, money0;

    town();
    CHECK(open_talk(ID_NANA));
    /* Shared play is a remembered event, not an unfinished obligation. */
    talk_mem_note_shared(ID_NANA, TALK_SHARED_PLAYED);
    CHECK_EQ(talk_quest_open_count(), 0);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "history") == 0);
    row = find_row("historyinfo", -1, -1);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, &kind, NULL, NULL, label));
    CHECK(strstr(label, "0 open") != NULL);

    /* An actual open fetch request reports its specific goal when picked. */
    CHECK(talk_quest_derive(ID_NANA, TQK_FETCH, NULL, 0, 0, &q));
    CHECK(q.item > ITEM_NONE);
    while (inv_count(q.item) > 0) CHECK(inv_take(q.item, 1));
    CHECK(talk_mem_quest_set(ID_NANA, TQK_FETCH, TQS_ACTIVE, 3, 0));
    money0 = (int)doomo_town.money;
    press(BTN_B);  /* Our History -> Options */
    go_to(find_row("history", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "history") == 0);
    row = find_row("historyinfo", -1, -1);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "1 open") != NULL);
    row = find_row("historyquest", TQK_FETCH, -1);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "active") != NULL);
    go_to(row); press(BTN_A);
    for (i = 0; ui_toast_text(i); i++)
        if (strstr(ui_toast_text(i), "Bring") != NULL) saw_goal = 1;
    CHECK(saw_goal);
    CHECK_EQ((int)doomo_town.money, money0);

    /* Receiving the requested item while chatting updates the journal.
     * An unready request can be inspected without consequence; selecting
     * one that IS ready now starts the real thank-you and hand-in flow.
     * The other end-to-end test verifies payout after reading that reply. */
    CHECK(inv_add(q.item, 1) >= 1);
    press(BTN_B);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    row = find_row("historyquest", TQK_FETCH, -1);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "ready") != NULL);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy); /* a resident really answers */
    CHECK_EQ(inv_count(q.item), 1);        /* no premature consumption */
    CHECK_EQ((int)doomo_town.money, money0); /* no premature reward */
}

TEST(talk_scene_open_favor_is_accessible_from_main)
{
    TalkSceneDebug d;
    char label[64];
    int row, item;
    TalkQuest request;

    town();
    CHECK(open_talk(ID_NANA));
    CHECK_EQ(find_row("history", 1, -1), -1);  /* no fake goals */
    CHECK(talk_quest_derive(ID_NANA, TQK_FETCH, NULL, 0, 0, &request));
    item = request.item;
    CHECK(item > ITEM_NONE);
    while (inv_count(item) > 0) CHECK(inv_take(item, 1));
    CHECK(talk_mem_quest_set(ID_NANA, TQK_FETCH, TQS_ACTIVE, 3, 0));

    /* The main page is built on returning from Options; check that
     * it now exposes THIS person's actual ongoing favor. */
    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_B);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "main") == 0);
    row = find_row("history", 1, TQS_ACTIVE);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Your favor") != NULL);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "history") == 0);
    CHECK_EQ(d.sel, find_row("historyquest", TQK_FETCH, -1));
    press(BTN_B);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "more") == 0);

    /* The player picks up the real requested item: next main-page
     * refresh immediately advertises readiness, without spending it. */
    CHECK(inv_add(item, 1) >= 1);
    press(BTN_B);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "main") == 0);
    row = find_row("history", 1, TQS_READY);
    CHECK(row >= 0);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "Favor ready") != NULL);
    CHECK_EQ(inv_count(item), 1);
}

/* Each little oddity teaches one true preference; history can display it.
 * The introductory row does not replace the one-press quick response. */
TEST(talk_scene_little_oddities_reveal_real_known_preferences)
{
    TalkSceneDebug d;
    int before = 0, after = 0, i, row, seen = 0;
    town();
    CHECK(open_talk(ID_NANA));
    for (i = 0; i < 3; i++) before += talk_mem_like_known(ID_NANA, i);
    row = find_row("quirk", -1, -1);
    CHECK(row >= 0);
    CHECK(find_row("quick", 0, -1) == 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    for (i = 0; i < 3; i++) after += talk_mem_like_known(ID_NANA, i);
    CHECK_EQ(after, before + (before < 3));
    for (i = 0; i < 40 && talk_scene_debug(&d) && d.busy; i++) {
        frames(0, 60); press(BTN_A);
    }
    CHECK(talk_scene_debug(&d) && !d.busy);
    row = find_row("more", -1, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    row = find_row("history", -1, -1);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "history");
    for (i = 0; i < d.nrows; i++) {
        const char *kind = "";
        if (talk_scene_row_debug(i, &kind, NULL, NULL, NULL) &&
            strcmp(kind, "historylike") == 0) seen++;
    }
    CHECK_EQ(seen, after);
}

TEST(talk_scene_hands_in_a_real_favor_without_leaving_chat)
{
    TalkSceneDebug d;
    TalkQuest q;
    int row, k, cash, before, kind, state;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK(talk_quest_derive(ID_NANA, TQK_FETCH, NULL, 0, 0, &q));
    CHECK(q.item > ITEM_NONE);
    while (inv_count(q.item) > 0) CHECK(inv_take(q.item, 1));
    CHECK(talk_mem_quest_set(ID_NANA, TQK_FETCH, TQS_ACTIVE, 3, 0));
    CHECK(inv_add(q.item, 1) >= 1);
    before = inv_count(q.item);
    cash = (int)doomo_town.money;

    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_B);                 /* refresh the main action list */
    row = find_row("history", 1, TQS_READY);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "history") == 0);
    row = find_row("historyquest", TQK_FETCH, -1);
    CHECK(row >= 0);
    CHECK_EQ(d.sel, row);
    press(BTN_A);                 /* present the item NOW, not on the next visit */
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK_EQ((int)doomo_town.money, cash); /* reward waits for the real response */
    for (k = 0; k < 50 && talk_scene_debug(&d) && d.busy; k++) {
        frames(0, 90);
        press(BTN_A);
    }
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_STR(d.page, "main");
    CHECK_EQ((int)doomo_town.money, cash + talk_quest_reward(TQK_FETCH, 0));
    CHECK_EQ(inv_count(q.item), before - 1);
    CHECK(talk_quest_state(ID_NANA, &kind, &state, NULL, NULL));
    CHECK_EQ(state, TQS_SETTLED);
    CHECK_EQ(find_row("history", 1, -1), -1); /* no fake ready reward left */
}

TEST(talk_scene_history_topic_is_a_real_followup_question)
{
    TalkSceneDebug d;
    uint16_t concept = 0, wf = 0;
    uint32_t tags[4] = {0, 0, 0, 0};
    int row;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK(talk_lex_find("pie", &concept, &wf, tags) >= 0 && concept != TC_NONE);
    talk_mem_note_topic(ID_NANA, concept);
    go_to(find_row("more", -1, -1));
    press(BTN_A);
    row = find_row("history", -1, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "history");
    row = find_row("historytopic", 0, concept);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(strstr(d.you, "pie") != NULL); /* asks the resident, not a fake transcript */
}

TEST(talk_scene_linked_topics_ask_and_continue_the_conversation)
{
    TalkSceneDebug d;
    uint16_t band = 0, song = 0, lyrics = 0, wf = 0;
    uint32_t tags[4];
    int i, row;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK(talk_lex_find("band", &band, &wf, tags) >= 0 && band != TC_NONE);
    CHECK(talk_lex_find("song", &song, &wf, tags) >= 0 && song != TC_NONE);
    CHECK(talk_lex_find("lyrics", &lyrics, &wf, tags) >= 0 && lyrics != TC_NONE);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_A); /* Topic */
    row = find_row("pick", 0, band);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && !d.busy);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_A); /* Topic */
    row = find_row("topiclink", 0, song);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(strstr(d.you, "song") != NULL);
    for (i = 0; i < 40 && talk_scene_debug(&d) && d.busy; i++) {
        frames(0, 90); press(BTN_A);
    }
    CHECK(talk_scene_debug(&d) && !d.busy);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_A); /* Topic */
    row = find_row("topiclink", 0, lyrics);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(strstr(d.you, "lyric") != NULL);
}

TEST(talk_scene_topic_picker_revisits_a_rehearsed_pair)
{
    TalkSceneDebug d;
    uint16_t pie, weather;
    int row, other = roster_find("Steamy");
    char label[48];
    town();
    CHECK(other >= 0);
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    CHECK(talk_lex_find("pie", &pie, NULL, NULL) >= 0);
    CHECK(talk_lex_find("weather", &weather, NULL, NULL) >= 0);
    talk_link_note(ID_NANA, DOOMO_PLAYER_ID, pie, weather);
    talk_link_note(ID_NANA, DOOMO_PLAYER_ID, pie, weather);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_A);
    CHECK_EQ(find_row("pick", 0, pie), 1); /* default controller shortcut */
    go_to(find_row("pick", 0, pie)); press(BTN_A);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    press(BTN_A);
    row = find_row("topiclink", 1, weather);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK_STR(label, "Revisit weather");
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == other);
    CHECK_EQ(find_row("topiclink", 1, weather), -1);
    press(BTN_SELECT);
    CHECK_EQ(find_row("topiclink", 1, weather), -1);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == ID_NANA);
    row = find_row("topiclink", 1, weather);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK(strstr(d.you, "weather") != NULL);
}

TEST(talk_scene_shared_topics_reopen_saved_pairs_for_their_partner)
{
    TalkSceneDebug d;
    uint16_t pie = 0, song = 0, weather = 0;
    int row, other = roster_find("Steamy");
    char label[48] = {0};
    town();
    CHECK(other >= 0);
    CHECK(open_talk(ID_NANA));
    CHECK(talk_lex_find("pie", &pie, NULL, NULL) >= 0);
    CHECK(talk_lex_find("song", &song, NULL, NULL) >= 0);
    CHECK(talk_lex_find("weather", &weather, NULL, NULL) >= 0);
    talk_link_note(ID_NANA, DOOMO_PLAYER_ID, pie, weather);
    talk_link_note(ID_NANA, DOOMO_PLAYER_ID, pie, weather);
    talk_link_note(ID_NANA, DOOMO_PLAYER_ID, pie, song);
    scene_pop();
    CHECK(save_game(1));
    CHECK(load_game(1));
    talk_scene_party(&other, 1);
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    row = find_row("sharedtopics", -1, -1);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.nrows == 1);
    row = find_row("sharedpair", 0, -1);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK(strstr(label, "pie") && strstr(label, "weather"));
    go_to(row); press(BTN_A);
    CHECK(find_row("sharedask", -1, pie) >= 0);
    CHECK(find_row("sharedask", -1, weather) >= 0);
    CHECK_EQ(find_row("sharedask", -1, song), -1);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == other);
    CHECK_EQ(find_row("sharedask", -1, weather), -1);
    CHECK_EQ(find_row("sharedtopics", -1, -1), -1);
    press(BTN_SELECT);
    press(BTN_SELECT);
    if (find_row("history", -1, -1) >= 0) {
        go_to(find_row("history", -1, -1)); press(BTN_A);
    }
    go_to(find_row("sharedtopics", -1, -1)); press(BTN_A);
    go_to(find_row("sharedpair", 0, -1)); press(BTN_A);
    go_to(find_row("sharedask", -1, weather)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy && d.to_id == ID_NANA);
    CHECK(strstr(d.you, "weather") != NULL);
}

TEST(talk_scene_shared_topics_can_reopen_an_older_page)
{
    static const char *const keys[] = { "weather", "song", "food", "band", "coffee" };
    uint16_t pie = 0, topic = 0;
    char label[48] = {0};
    size_t i;
    int row;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK(talk_lex_find("pie", &pie, NULL, NULL) >= 0);
    for (i = 0; i < DOOMO_COUNTOF(keys); i++) {
        CHECK(talk_lex_find(keys[i], &topic, NULL, NULL) >= 0);
        talk_link_note(ID_NANA, DOOMO_PLAYER_ID, pie, topic);
        talk_link_note(ID_NANA, DOOMO_PLAYER_ID, pie, topic);
    }
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    go_to(find_row("sharedtopics", -1, -1)); press(BTN_A);
    CHECK(talk_scene_row_debug(find_row("sharedpair", 0, -1), NULL, NULL, NULL, label));
    CHECK(strstr(label, "coffee") != NULL);
    row = find_row("sharedpage", 1, -1);
    CHECK(row >= 0);
    if (row < 0) return;
    go_to(row); press(BTN_A);
    CHECK(talk_scene_row_debug(find_row("sharedpair", 0, -1), NULL, NULL, NULL, label));
    CHECK(strstr(label, "weather") != NULL);
    CHECK_EQ(find_row("sharedpage", 1, -1), -1);
    go_to(find_row("sharedpage", 0, -1)); press(BTN_A);
    CHECK(talk_scene_row_debug(find_row("sharedpair", 0, -1), NULL, NULL, NULL, label));
    CHECK(strstr(label, "coffee") != NULL);
}

TEST(talk_scene_history_repeat_play_really_changes_simulation)
{
    TalkSceneDebug d;
    DoomoResident *p;
    int before_happy, before_energy, row;
    town();
    p = town_res(ID_NANA);
    p->status = RES_ALIVE;
    p->stat[STAT_ENERGY] = 80;
    p->stat[STAT_HAPPY] = 45;
    p->stat[STAT_SOCIAL] = 40;
    CHECK(open_talk(ID_NANA));
    talk_mem_note_shared(ID_NANA, TALK_SHARED_PLAYED);
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("history", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d));
    CHECK_STR(d.page, "history");
    CHECK(find_row("historyrepeat", TALK_SHARED_PLAYED, -1) >= 0);
    CHECK_EQ(find_row("historyrepeat", TALK_SHARED_GIFTED, -1), -1);
    CHECK_EQ(find_row("historyrepeat", TALK_SHARED_INVITED, -1), -1);
    before_happy = p->stat[STAT_HAPPY];
    before_energy = p->stat[STAT_ENERGY];
    row = find_row("historyrepeat", TALK_SHARED_PLAYED, -1);
    go_to(row); press(BTN_A);
    CHECK(p->stat[STAT_HAPPY] > before_happy);
    CHECK(p->stat[STAT_ENERGY] < before_energy);
    CHECK(talk_scene_debug(&d) && d.busy);
}

TEST(talk_scene_offer_and_give_are_real_actions)
{
    TalkSceneDebug d;
    int row;
    town();
    CHECK(inv_add(ITEM_PLUSHIE, 1) >= 1);
    CHECK(open_talk(ID_NANA));
    /* Be nice -> Offer help is a real care menu, not a canned promise. */
    row = find_row("cat", talk_scene_act_cat(TA_OFFER), -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    row = find_row("act", TA_OFFER, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "care") == 0);
    CHECK(find_row("comfort", -1, -1) >= 0);
    press(BTN_B);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "main") == 0);

    /* Gestures -> Give requires a real item in the bag. The item is not
     * consumed until its specific inventory row is selected. */
    row = find_row("cat", talk_scene_act_cat(TA_GIVE), -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    row = find_row("act", TA_GIVE, -1);
    CHECK(row >= 0);
    go_to(row);
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "give") == 0);
    CHECK(find_row("giveitem", ITEM_PLUSHIE, -1) >= 0);
    CHECK(inv_count(ITEM_PLUSHIE) >= 1);
}

TEST(talk_scene_mailbox_trace_is_bounded_and_read_only)
{
    TalkSceneDebug d, after;
    uint32_t words[TALK_SCENE_TRACE_WORDS];
    unsigned i;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK(talk_scene_debug(&d));
    CHECK(!d.busy);
    for (i = 0; i < TALK_SCENE_TRACE_WORDS; ++i) words[i] = talk_scene_trace_word(i);
    CHECK_EQ(words[0], UINT32_C(0x54524331));
    CHECK_EQ((words[2] >> 16) & 255u, (unsigned)d.nlines);
    CHECK_EQ(words[3], d.quick_refreshes);
    CHECK_EQ(talk_scene_trace_word(TALK_SCENE_TRACE_WORDS), 0u);
    CHECK_EQ(talk_scene_trace_word(UINT32_MAX), 0u);
    for (i = 0; i < TALK_SCENE_TRACE_WORDS; ++i) CHECK_EQ(talk_scene_trace_word(i), words[i]);
    CHECK(talk_scene_debug(&after));
    CHECK_EQ(after.quick_refreshes, d.quick_refreshes);
    CHECK_EQ(after.sel, d.sel);
    CHECK_EQ(after.nrows, d.nrows);
    go_to(find_row("quick", 0, -1)); press(BTN_A);
    CHECK(read_talk_reply());
    CHECK(talk_scene_debug(&after));
    CHECK_EQ(talk_scene_trace_word(3), after.quick_refreshes);
    CHECK(after.quick_refreshes > d.quick_refreshes);
}

TEST(talk_scene_only_refreshes_replies_when_the_menu_returns)
{
    TalkSceneDebug d;
    uint32_t before;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK(talk_scene_debug(&d));
    CHECK_EQ(d.quick_refreshes, 1u);
    before = d.quick_refreshes;
    frames(0, 3);
    CHECK(talk_scene_debug(&d) && d.quick_refreshes == before);
    go_to(find_row("quick", 0, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK_EQ(d.quick_refreshes, before);
    CHECK(read_talk_reply());
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_EQ(d.quick_refreshes, before + 1u);
    CHECK(find_row("quick", 0, -1) >= 0);
    frames(0, 3);
    CHECK(talk_scene_debug(&d) && d.quick_refreshes == before + 1u);
}

/* The new bounded top-six selection must retain the old full-scan
 * order, including ties, without considering the current participants. */
TEST(talk_scene_invitation_picker_matches_stable_reference_ranking)
{
    TalkSceneDebug d;
    int pick[6], n = 0, k, i, away;
    town();
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("invite", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_STR(d.page, "invite");
    away = family_away_id();
    for (k = 0; k < 6; k++) {
        int best = -1;
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
            int j;
            if (i == ID_NANA || i == DOOMO_PLAYER_ID || i == away || !town_alive(i)) continue;
            for (j = 0; j < n && pick[j] != i; j++) {}
            if (j < n) continue;
            if (best < 0 || rel_value(ID_NANA, i) > rel_value(ID_NANA, best)) best = i;
        }
        if (best < 0) break;
        pick[n++] = best;
    }
    CHECK_EQ(d.nrows, n);
    for (k = 0; k < n; k++) {
        int arg = -1, value = -1;
        const char *kind = NULL;
        CHECK(talk_scene_row_debug(k, &kind, &arg, &value, NULL));
        CHECK(kind && !strcmp(kind, "pick"));
        CHECK_EQ(arg, 1);
        CHECK_EQ(value, pick[k]);
    }
}

TEST(talk_scene_failed_invitation_refreshes_the_picker)
{
    TalkSceneDebug d;
    int candidate = -1;
    town();
    CHECK(open_talk(ID_NANA));
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("invite", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.nrows > 0);
    CHECK(talk_scene_row_debug(0, NULL, NULL, &candidate, NULL));
    CHECK(candidate >= 0 && candidate < DOOMO_MAX_RESIDENTS);
    if (candidate < 0 || candidate >= DOOMO_MAX_RESIDENTS) return;
    town_res(candidate)->status = RES_EMPTY;
    go_to(0); press(BTN_A);
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_STR(d.page, "invite");
    CHECK_EQ(d.nparts, 1);
    CHECK_EQ(find_row("pick", 1, candidate), -1);
    CHECK(d.nrows > 0);
}

TEST(talk_scene_inviting_someone_does_not_restore_departed_listeners)
{
    TalkSceneDebug d;
    int departed = roster_find("Steamy"), candidate = -1, i;
    town();
    CHECK(departed >= 0 && departed < DOOMO_MAX_RESIDENTS);
    if (departed < 0 || departed >= DOOMO_MAX_RESIDENTS) return;
    talk_scene_party(&departed, 1);
    CHECK(open_talk(ID_NANA));
    CHECK(talk_scene_debug(&d) && d.nparts == 2);
    town_res(departed)->status = RES_EMPTY;
    go_to(find_row("more", -1, -1)); press(BTN_A);
    go_to(find_row("invite", -1, -1)); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.nrows > 0);
    CHECK(talk_scene_row_debug(0, NULL, NULL, &candidate, NULL));
    CHECK(candidate >= 0 && candidate < DOOMO_MAX_RESIDENTS && candidate != departed);
    if (candidate < 0 || candidate >= DOOMO_MAX_RESIDENTS) return;
    go_to(0); press(BTN_A);
    CHECK(read_talk_reply());
    CHECK(talk_scene_debug(&d) && !d.busy);
    CHECK_EQ(d.nparts, 2);
    CHECK_EQ(d.to_id, ID_NANA);
    CHECK_EQ(d.ids[0], ID_NANA);
    CHECK_EQ(d.ids[1], candidate);
    for (i = 0; i < d.nparts; i++) CHECK(d.ids[i] != departed);
    CHECK(find_row("quick", 0, -1) >= 0);
}

TEST(talk_scene_a_quick_reply_is_one_press)
{
    TalkSceneDebug d;
    town();
    CHECK(open_talk(ID_NANA));
    CHECK_EQ(find_row("quick", 0, -1), 0);
    CHECK_EQ(talk_scene_debug(&d) ? d.sel : -1, 0);        /* the cursor starts on the top reply */
    press(BTN_A);                                          /* the journey: one press says it */
    CHECK_EQ(presses, 1);
    frames(0, 3);
    CHECK(talk_scene_debug(&d) && d.busy);                 /* the answer is up */
    CHECK(d.you[0] != 0);                                  /* and the header shows what was said */
}

TEST(talk_scene_turning_to_the_next_person_and_complimenting_is_four_presses)
{
    TalkSceneDebug d;
    int steamy = roster_find("Steamy"), row, c;
    town();
    CHECK(steamy >= 0);
    talk_scene_party(&steamy, 1);
    CHECK(open_talk(ID_NANA));
    CHECK(talk_scene_debug(&d) && d.nparts == 2 && d.to_id == ID_NANA);
    press(BTN_SELECT);                                     /* 1: turn to the other */
    CHECK(talk_scene_debug(&d) && d.to_id == steamy);
    row = find_row("cat", -1, -1);
    CHECK_EQ(d.sel, row);                                  /* the cursor waits on the categories */
    c = find_row("cat", talk_scene_act_cat(TA_COMPLIMENT), -1);
    CHECK_EQ(c, row + 1);                                  /* "Be nice" is the next row */
    press(BTN_DOWN);                                       /* 2 */
    press(BTN_A);                                          /* 3: opens Be nice */
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "acts") == 0);
    row = find_row("act", TA_COMPLIMENT, -1);
    CHECK_EQ(row, 0);                                      /* compliment heads the page */
    CHECK_EQ(d.sel, 0);
    press(BTN_A);                                          /* 4: says it */
    CHECK_EQ(presses, 4);
    CHECK(talk_scene_debug(&d) && strstr(d.you, "You're great") != NULL);
    CHECK_EQ(d.to_id, steamy);
}

TEST(talk_scene_family_child_can_open_talk_and_answer_a_controller_question)
{
    TalkSceneDebug d;
    UiDialogDebug box;
    const TalkMem *memory;
    uint32_t tags[4];
    uint16_t pie, wf;
    int child, row, k;
    town();
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 29u, "Clover", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    CHECK(open_talk(child));
    CHECK(talk_scene_debug(&d) && d.to_id == child && d.nparts == 1);
    CHECK(d.nlines > 0 && d.reply_act > TA_NONE);
    CHECK_EQ(find_row("cat", talk_scene_act_cat(TA_FLIRT), -1), -1);
    CHECK_EQ(find_row("dayplan", -1, -1), -1);
    CHECK_EQ(find_row("out", -1, -1), -1);
    CHECK_EQ(find_row("play", -1, -1), -1);
    CHECK_EQ(find_row("give", -1, -1), -1);
    CHECK_EQ(find_row("show", -1, -1), -1);
    CHECK_EQ(find_row("help", -1, -1), -1);

    go_to(find_row("cat", talk_scene_act_cat(TA_ASK_OPINION), -1)); press(BTN_A);
    go_to(find_row("act", TA_ASK_OPINION, -1)); press(BTN_A);
    CHECK(talk_lex_find("pie", &pie, &wf, tags) >= 0);
    row = find_row("pick", 0, pie);
    CHECK(row >= 0);
    go_to(row); press(BTN_A);
    CHECK(talk_scene_debug(&d) && d.busy && d.nlines > 0);
    CHECK_EQ(d.gate, TG_PASS);
    CHECK(strstr(d.you, "pie") != NULL);
    ui_dialog_debug(&box);
    CHECK(box.text && box.text[0]);
    CHECK(read_talk_reply());
    press(BTN_B);
    for (k = 0; k < 40 && talk_scene_debug(&d); k++) { frames(0, 90); press(BTN_A); }
    CHECK(!talk_scene_debug(&d));
    memory = talk_mem_find(child);
    CHECK(memory && memory->topic_a == pie);
}

TEST(talk_scene_family_party_keeps_unique_present_speakers_and_uses_their_names)
{
    TalkSceneDebug d;
    char label[48];
    int child, away, extras[3], row;
    town();
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 29u, "Clover", PRONOUN_THEY);
    away = family_pool_add(FAMROLE_HOUSEMATE, LIFE_TEEN, 30u, "Fennel", PRONOUN_HE);
    CHECK(child >= FAMILY_POOL_FIRST && away > child);
    family_bond_add(away, 5);
    CHECK(family_away_start(away));
    extras[0] = child; extras[1] = child; extras[2] = away;
    talk_scene_party(extras, 3);
    CHECK(open_talk(ID_NANA));
    CHECK(talk_scene_debug(&d));
    CHECK_EQ(d.nparts, 2);
    CHECK_EQ(d.ids[1], child);
    CHECK_EQ(find_row("cat", talk_scene_act_cat(TA_FLIRT), -1), -1);
    press(BTN_SELECT);
    CHECK(talk_scene_debug(&d) && d.to_id == child);
    row = find_row("more", -1, -1);
    CHECK(talk_scene_row_debug(row, NULL, NULL, NULL, label));
    CHECK_STR(label, "Options (Clover) >");
    go_to(row); press(BTN_A);
    CHECK(talk_scene_row_debug(find_row("to", -1, -1), NULL, NULL, NULL, label));
    CHECK(strstr(label, "Clover") != NULL);
}

TEST(talk_scene_family_rejects_ineligible_targets)
{
    int id, pet, st;
    town();
    for (st = LIFE_BABY; st <= LIFE_TODDLER; st++) {
        id = family_pool_add(FAMROLE_CHILD, st, 17u, "Clover", -1);
        CHECK(id >= FAMILY_POOL_FIRST);
        CHECK(!home_talk_enter(id));
        CHECK(family_remove(id));
    }
    pet = family_pool_add(FAMROLE_PET, LIFE_ADULT, 80u, "Bramble", -1);
    CHECK(pet >= FAMILY_POOL_FIRST);
    CHECK(!home_talk_enter(pet));
    CHECK(!home_talk_enter(TALK_PET_ID));
    id = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 18u, "Fennel", -1);
    CHECK(id >= FAMILY_POOL_FIRST);
    family_bond_add(id, 5);
    CHECK(family_away_start(id));
    CHECK(!home_talk_enter(id));
    family_away_return();
    doomo_town.mode = TOWN_STORY;
    doomo_town.story.chapter = STORY_CH_DONE;
    CHECK(playas_switch(id, PLAYAS_SWITCH_INSTANT));
    CHECK(!home_talk_enter(id));
    CHECK(playas_switch(DOOMO_PLAYER_ID, PLAYAS_SWITCH_INSTANT));
    CHECK(family_remove(id));
    CHECK(!home_talk_enter(id));
    CHECK(!top_is(&SCENE_TALK));
}

TEST(talk_scene_saying_goodbye_ends_with_a_clean_toast)
{
    TalkSceneDebug d;
    int k, found = 0;
    town();
    CHECK(open_talk(ID_NANA));
    go_to(find_row("bye", -1, -1));
    press(BTN_A);
    for (k = 0; k < 60 && talk_scene_debug(&d); k++) { frames(0, 90); press(BTN_A); }
    CHECK(!talk_scene_debug(&d));                          /* the talk is over */
    for (k = 0; ui_toast_text(k); k++) {
        const char *t = ui_toast_text(k);
        const char *b = strstr(t, "Bond ");
        if (b) {                                           /* the sign is printed by hand: "+2", "-1" or "0" */
            found = 1;
            CHECK(b[5] == '+' || b[5] == '-' || b[5] == '0');
            CHECK(b[5] == '0' || (b[6] >= '0' && b[6] <= '9'));
        }
        CHECK(strchr(t, '%') == NULL);                     /* "Bond %+d" once leaked through: the game's snprintf has no "%+d" */
    }
    CHECK(found);
}

TEST(talk_scene_the_romance_page_is_never_listed_for_a_child)
{
    TalkSceneDebug d;
    int steamy = roster_find("Steamy");
    town();
    CHECK(open_talk(steamy));
    CHECK(find_row("cat", talk_scene_act_cat(TA_FLIRT), -1) >= 0);   /* two adults: listed (their own answer stays theirs) */
    talk_scene_debug(&d);
    scene_set(&SCENE_TITLE, 0);                            /* a new talk */
    frames(0, 2);
    town();
    CHECK(open_talk(ID_PIP));
    CHECK_EQ(find_row("cat", talk_scene_act_cat(TA_FLIRT), -1), -1);
    CHECK(find_row("cat", talk_scene_act_cat(TA_HUG), -1) >= 0);     /* a plain hug stays on the Gestures page */
}

#ifndef DOOMO_PLATFORM_GBA
static void type_line(const char *s)
{
    int row = find_row("type", -1, -1);
    go_to(row);
    press(BTN_A);                                          /* "Type your own line..." */
    frames(0, 2);
    for (; *s; s++) { ui_text_entry_feed((unsigned char)*s); frames(0, 1); }
    ui_text_entry_feed('\n');
    frames(0, 3);
}

TEST(talk_scene_family_party_refuses_typed_romance_to_a_named_child)
{
    TalkSceneDebug d;
    int child;
    town();
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 29u, "Clover", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    talk_scene_party(&child, 1);
    CHECK(open_talk(ID_NANA));
    type_line("Clover, will you be my girlfriend?");
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK_EQ(d.to_id, child);
    CHECK_EQ(d.gate, TG_REFUSE_MINOR);
    CHECK(!TA_IS_ROMANCE(d.reply_act));
}

TEST(talk_scene_family_adult_kin_deflect_romance)
{
    TalkSceneDebug d;
    int sibling;
    town();
    sibling = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 29u, "Clover", PRONOUN_THEY);
    CHECK(sibling >= FAMILY_POOL_FIRST);
    CHECK(open_talk(sibling));
    CHECK_EQ(find_row("cat", talk_scene_act_cat(TA_FLIRT), -1), -1);
    type_line("will you be my girlfriend?");
    CHECK(talk_scene_debug(&d) && d.busy);
    CHECK_EQ(d.gate, TG_DEFLECT);
    CHECK(!TA_IS_ROMANCE(d.reply_act));
}

TEST(talk_scene_family_quick_comfort_replies_can_be_said_to_a_pool_child)
{
    TalkSceneDebug d;
    int child;
    town();
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 29u, "Clover", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    CHECK(open_talk(child));
    type_line("i want to hurt myself");
    CHECK(talk_scene_debug(&d) && d.gate == TG_DISTRESS);
    CHECK(read_talk_reply());
    CHECK_EQ(find_row("quick", -1, TA_OFFER), -1);
    CHECK_EQ(find_row("quick", -1, TA_GIVE), -1);
    CHECK_EQ(find_row("quick", -1, TA_INVITE), -1);
    CHECK(find_row("quick", -1, TA_COMFORT) >= 0);
}

TEST(talk_scene_a_typed_line_about_hurting_oneself_gets_care_and_the_talk_goes_on)
{
    TalkSceneDebug d;
    int k;
    town();
    CHECK(open_talk(ID_NANA));
    type_line("i want to hurt myself");
    CHECK(talk_scene_debug(&d));
    CHECK_EQ(d.gate, TG_DISTRESS);
    CHECK(d.busy);                                         /* the gentle line is in the box */
    for (k = 0; k < 40 && talk_scene_debug(&d) && d.busy; k++) { frames(0, 90); press(BTN_A); }
    CHECK(talk_scene_debug(&d) && !d.busy);                /* and the talk goes on */
    CHECK_STR(d.page, "main");
    CHECK_EQ(find_row("quick", -1, TA_JOKE), -1);          /* nothing to joke with next */
    CHECK_EQ(find_row("quick", -1, TA_TEASE), -1);
    CHECK_EQ(find_row("quick", -1, TA_MOCK), -1);
    CHECK_EQ(find_row("quick", -1, TA_GOSSIP), -1);
}

TEST(talk_scene_a_typed_romance_line_to_a_child_is_refused)
{
    TalkSceneDebug d;
    int k;
    town();
    CHECK(open_talk(ID_PIP));
    type_line("will you be my girlfriend");
    CHECK(talk_scene_debug(&d));
    CHECK_EQ(d.gate, TG_REFUSE_MINOR);
    CHECK(!TA_IS_ROMANCE(d.reply_act));
    for (k = 0; k < 40 && talk_scene_debug(&d) && d.busy; k++) { frames(0, 90); press(BTN_A); }
    CHECK(talk_scene_debug(&d));                           /* the talk is still up */
}
/* TUI-TALK: the screen shows one small control card (A Pick, B Goodbye on the replies page, B Back below it),
 * and no mood word while the room is calm */
TEST(talk_scene_has_a_control_card_on_every_page)
{
    UiPromptStats st;
    TalkSceneDebug d;
    town();
    CHECK(open_talk(ID_NANA));
    ui_prompt_stats(NULL, 1);
    frames(0, 2);
    ui_prompt_stats(&st, 0);
    CHECK(st.bars >= 1);
    CHECK(strstr(st.last, "Pick") != NULL);
    CHECK(strstr(st.last, "Goodbye") != NULL);
    CHECK_EQ(st.too_wide, 0);
    go_to(find_row("cat", -1, -1));                 /* a category page: B goes back, not goodbye */
    press(BTN_A);
    CHECK(talk_scene_debug(&d) && strcmp(d.page, "acts") == 0);
    ui_prompt_stats(NULL, 1);
    frames(0, 2);
    ui_prompt_stats(&st, 0);
    CHECK(strstr(st.last, "Back") != NULL);
    CHECK(strstr(st.last, "Goodbye") == NULL);
}

/* TD2: talk_scene_slice(1) (the Dreamcast: a generator step is 3 to 17 ms there, an answer of three steps a tick over
 * 33.3 ms) runs the answer one step a tick. The answer comes a few ticks later than at once, the screen reports it
 * as busy meanwhile, no press changes anything meanwhile, and the answer is a real one. Without the slice the box
 * is up on the tick after the press. */
static int ticks_to_box(UiDialogDebug *dd)
{
    int k;
    for (k = 0; k < 40; k++) {
        memset(dd, 0, sizeof *dd);
        ui_dialog_debug(dd);
        if (dd->text && dd->text[0]) return k;
        frames(0, 1);
    }
    return -1;
}

extern int plat_native_talk_loading;

static int count_toast(const char *m)
{
    int i, n = 0;
    for (i = 0; ui_toast_text(i); i++) if (!strcmp(ui_toast_text(i), m)) n++;
    return n;
}

TEST(talk_note_says_warming_up_while_the_bank_loads_once)
{
    town();
    talk_db_close();
    plat_native_talk_loading = 1;
    CHECK(!home_talk_enter(ID_NANA));                       /* not ready: no scene ... */
    frames(0, 2);
    {
        TalkSceneDebug d;
        CHECK(!talk_scene_debug(&d));
    }
    CHECK(home_talk_note());                                /* ... and a note instead of silence */
    CHECK_EQ(count_toast("Talk is warming up..."), 1);
    CHECK(home_talk_note());                                /* a second press adds no second note */
    CHECK_EQ(count_toast("Talk is warming up..."), 1);
    plat_native_talk_loading = 0;
    CHECK(!home_talk_note());                               /* the bank is in: no note, Talk opens */
    CHECK(home_talk_enter(ID_NANA));
    frames(0, 2);
    {
        TalkSceneDebug d;
        CHECK(talk_scene_debug(&d));                        /* the screen is open (the dialogue box may be on top) */
    }
}

TEST(talk_scene_slice_runs_the_answer_one_step_a_tick)
{
    UiDialogDebug dd;
    TalkSceneDebug d;
    int plain, sliced, sel, k;
    town();
    CHECK(open_talk(ID_NANA));
    go_to(find_row("quick", 0, -1));
    press(BTN_A);
    plain = ticks_to_box(&dd);
    CHECK(plain >= 0 && talk_scene_debug(&d) && d.nlines >= 1);
    town();
    talk_scene_slice(1);
    CHECK(open_talk(ID_NANA));                              /* the opener is sliced too */
    CHECK(top_is(&SCENE_TALK));
    go_to(find_row("quick", 0, -1));
    press(BTN_A);
    memset(&dd, 0, sizeof dd);
    ui_dialog_debug(&dd);
    CHECK(dd.text == NULL || !dd.text[0]);                  /* not up yet: the steps run in the next ticks */
    CHECK(talk_scene_debug(&d) && d.busy);                  /* but the list is not up either */
    sel = d.sel;
    for (k = 0; k < 2; k++) {                               /* the pad does nothing while the answer is made */
        frames(BTN_DOWN, 1);
        frames(0, 1);
        CHECK(talk_scene_debug(&d) && d.sel == sel);
        memset(&dd, 0, sizeof dd);
        ui_dialog_debug(&dd);
        if (dd.text && dd.text[0]) break;
    }
    sliced = ticks_to_box(&dd);
    CHECK(sliced >= 0 && sliced + 2 >= plain);              /* it comes, within a few ticks */
    CHECK(strlen(dd.text) > 2);
    CHECK(talk_scene_debug(&d) && d.busy && d.nlines >= 1 && d.reply_act > 0);
    for (k = 0; k < 40 && talk_scene_debug(&d) && d.busy; k++) { frames(0, 90); press(BTN_A); }
    CHECK(talk_scene_debug(&d) && !d.busy);                 /* the list is back after the answer */
    go_to(find_row("bye", -1, -1));                         /* a farewell still ends the talk when sliced */
    press(BTN_A);
    for (k = 0; k < 60 && top_is(&SCENE_TALK); k++) { frames(0, 90); press(BTN_A); }
    CHECK(!top_is(&SCENE_TALK));
    talk_scene_slice(0);
}

#endif /* !DOOMO_PLATFORM_GBA */
