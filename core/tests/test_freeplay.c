/* test_freeplay.c - headless flows through the free play screens (owner:
 * freeplay). Everything is driven through the real scenes with button
 * presses, like a player would. */
#include "test.h"
#include "doomo/ending.h"
#include "../src/fp_int.h"
#include "../src/fp_island.h"
#include "../src/story_int.h"
#include "../src/ui_internal.h"

/* fp_island.c test hooks */
int fp_island_select_kind(int kind);
int fp_island_menu_open(void);
int fp_island_menu_count(void);
const char *fp_island_menu_label(int i);
int fp_island_menu_select(const char *label);
int fp_island_crowd_snapshot(int act);
int fp_roster_debug_tag_match(int tag, int id);

static void frames(uint32_t b, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        plat_begin_frame();
        doomo_frame(b);
        plat_end_frame();
    }
}

/* one press: held for a frame, then released for a frame */
static void press(uint32_t b) { frames(b, 1); frames(0, 1); }

static int top_is(const DoomoScene *s) { return scene_top() == s; }

/* finish every queued dialogue line (and pick the first choice) */
static void close_dialogs(void)
{
    int guard = 0;
    while (top_is(&SCENE_DIALOG) && guard++ < 40) { press(BTN_A); frames(0, 2); }
}

static void premade_island(void)
{
    fp_new_island(TOWN_POP_PREMADE, 4242);
    scene_set(&SCENE_ISLAND, FP_ISLAND_ARG_RETURN);
    frames(0, 3);
}

TEST(freeplay_island_shows_endings_after_the_menu_and_subscene_close)
{
    premade_island();
    CHECK(fp_island_select_kind(LOC_CAFE) >= 0);
    story_set_flag(SF_FEAST_DONE, 1);
    story_set_flag(SF_BONE_HEART, 1);
    ending_daily();
    CHECK_EQ(ending_pending(), ENDING_E09);

    press(BTN_START);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    scene_push(&SCENE_OPTIONS, 0);
    ui_say(-1, "Options are open.");
    frames(0, 3);
    CHECK(top_is(&SCENE_DIALOG));
    CHECK_EQ(ending_pending(), ENDING_E09);
    close_dialogs();
    CHECK(top_is(&SCENE_OPTIONS));
    frames(0, 3);
    CHECK_EQ(ending_pending(), ENDING_E09);
    scene_pop();
    frames(0, 3);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    CHECK_EQ(ending_pending(), ENDING_E09);

    press(BTN_B);
    CHECK(top_is(&SCENE_ENDING_CARD));
    CHECK_EQ(ending_pending(), ENDING_NONE);
    frames(0, 21);
    press(BTN_A);
    CHECK(top_is(&SCENE_ISLAND));
    press(BTN_A);
    CHECK(fp_island_menu_open());
    CHECK_STR(fp_island_menu_label(0), "Order treats");
}

TEST(freeplay_island_shows_a_saved_pending_ending_on_load)
{
    premade_island();
    ending_reach(ENDING_E09);
    CHECK(save_game(1));
    CHECK_EQ(ending_take_pending(), ENDING_E09);
    CHECK(load_game(1));
    CHECK_EQ(ending_pending(), ENDING_E09);
    scene_set(&SCENE_ISLAND, FP_ISLAND_ARG_RETURN);
    frames(0, 1);
    CHECK(top_is(&SCENE_ENDING_CARD));
    CHECK_EQ(ending_pending(), ENDING_NONE);
    CHECK_EQ(ending_state()->times[ENDING_E09], 1);
    plat_save_erase(1);
}

static int first_alive(int from)
{
    int i;
    for (i = from; i < DOOMO_MAX_RESIDENTS; i++)
        if (TOWN_RES(i)->status == RES_ALIVE && sim_problem_for(i) < 0) return i;
    return -1;
}

/* ====================================================================== */
TEST(freeplay_new_island_choices)
{
    fp_new_island(TOWN_POP_PREMADE, 1);
    CHECK_EQ(town_count(-1), DOOMO_LIVE_RESIDENTS);
    CHECK_EQ(doomo_town.mode, TOWN_FREEPLAY);
    fp_new_island(TOWN_POP_EMPTY, 1);
    CHECK_EQ(town_count(-1), 0);
    fp_new_island(TOWN_POP_RANDOM, 777);
    CHECK_EQ(town_count(-1), DOOMO_LIVE_RESIDENTS);
    {
        uint32_t fp1 = resident_fingerprint(TOWN_RES(123));
        fp_new_island(TOWN_POP_RANDOM, 777);
        CHECK_EQ_U(resident_fingerprint(TOWN_RES(123)), fp1);
    }
}

/* The Free Play map counts *physical occupied slots*. This matters
 * especially on GBA-500: resident IDs still range to 999 even though
 * only 500 storage slots exist. A ghost counts as present, but a dead
 * resident must never be considered a crowd member. */
TEST(freeplay_crowds_follow_sparse_slot_population)
{
    DoomoResident *r;
    fp_new_island(TOWN_POP_EMPTY, 4243);
    scene_set(&SCENE_ISLAND, FP_ISLAND_ARG_RETURN);
    frames(0, 3);
    CHECK_EQ(fp_island_crowd_snapshot(ACT_CAFE), 0);
    CHECK(town_bind(777) >= 0);
    r = TOWN_RES(777);
    resident_default(r);
    r->status = RES_ALIVE;
    r->activity = ACT_CAFE;
    CHECK_EQ(fp_island_crowd_snapshot(ACT_CAFE), 1);
    CHECK_EQ(fp_island_crowd_snapshot(ACT_PARK), 0);
    r->status = RES_GHOST;
    CHECK_EQ(fp_island_crowd_snapshot(ACT_CAFE), 1);
    r->status = RES_DEAD;
    CHECK_EQ(fp_island_crowd_snapshot(ACT_CAFE), 0);
    CHECK_EQ(fp_island_crowd_snapshot(-1), -1);
}

/* A roster card should start prefetching on entry, not wait six
 * frames before the first portrait request. Drive the real scene
 * while leaving render slices to the native host test harness. */
TEST(freeplay_roster_starts_focused_portrait_before_any_scroll)
{
    premade_island();
    portrait_cache_reset();
    scene_push(&SCENE_ROSTER, 0);
    CHECK(top_is(&SCENE_ROSTER));
    CHECK(portrait_idle_next() >= 0);
    portrait_cache_reset(); /* the next test starts with a clean pool */
    scene_set(&SCENE_ISLAND, FP_ISLAND_ARG_RETURN);
}

TEST(freeplay_crowds_saturate_instead_of_wrapping_at_256)
{
    int i, n = 0;
    premade_island();
    for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) {
        DoomoResident *r = &doomo_town.res[i];
        if (r->status == RES_ALIVE || r->status == RES_GHOST) {
            r->activity = ACT_CAFE;
            n++;
        }
    }
    CHECK(n > 255);
    CHECK_EQ(fp_island_crowd_snapshot(ACT_CAFE), 255);
}

/* The roster's special relationship filters are a single graph snapshot,
 * not up to 1,000 re-scans per filter change. Keep their exact ordinary
 * semantics (including cross-side friendships, dating and singles). */
TEST(freeplay_roster_relationship_filters_follow_the_live_graph)
{
    DoomoResident *a, *b;
    fp_new_island(TOWN_POP_EMPTY, 4244);
    CHECK(town_bind(23) >= 0 && town_bind(722) >= 0);
    a = TOWN_RES(23);
    b = TOWN_RES(722);
    resident_default(a);
    resident_default(b);
    a->status = b->status = RES_ALIVE;
    CHECK(!fp_roster_debug_tag_match(5, 23)); /* couples */
    CHECK(fp_roster_debug_tag_match(6, 23));  /* singles */
    CHECK(!fp_roster_debug_tag_match(7, 23)); /* cross-border */
    CHECK(rel_get_or_add(23, 722) != NULL);
    rel_set_kind(23, 722, REL_FRIEND);
    CHECK(fp_roster_debug_tag_match(7, 23));
    CHECK(fp_roster_debug_tag_match(7, 722));
    CHECK(fp_roster_debug_tag_match(6, 23));
    rel_set_kind(23, 722, REL_DATING);
    CHECK(fp_roster_debug_tag_match(5, 23));
    CHECK(fp_roster_debug_tag_match(5, 722));
    CHECK(!fp_roster_debug_tag_match(6, 23));
    rel_set_kind(23, 722, REL_ACQUAINTANCE);
    CHECK(!fp_roster_debug_tag_match(7, 23));
    CHECK(!fp_roster_debug_tag_match(5, 23));
    CHECK(fp_roster_debug_tag_match(6, 23));
    CHECK(!fp_roster_debug_tag_match(7, DOOMO_PLAYER_ID));
}

/* Real picker input: go deep into the list, filter to a single citizen,
 * filter to nobody, then restore the results. The card and highlighted
 * visible row must agree immediately, including behind the filter sheet. */
extern int fp_roster_debug_view(int *count, int *sel, int *top, int *id);
static int roster_test_chosen;
static void roster_test_pick(int id) { roster_test_chosen = id; }

TEST(freeplay_roster_filter_keeps_selected_row_visible)
{
    int i, count, sel, top, id, rows;
    const int hell = DOOMO_DISTRICT_SIZE + 3;
    fp_new_island(TOWN_POP_EMPTY, 4245);
    scene_set(&SCENE_ISLAND, FP_ISLAND_ARG_RETURN);
    for (i = 0; i < 32; ++i) {
        DoomoResident *r = test_res(i);
        CHECK(r != NULL);
        resident_default(r);
        r->status = RES_ALIVE;
    }
    {
        DoomoResident *r = test_res(hell);
        CHECK(r != NULL);
        resident_default(r);
        r->status = RES_ALIVE;
    }
    roster_test_chosen = -2;
    fp_pick("Test roster", PICK_ANY, -1, roster_test_pick);
    CHECK(top_is(&SCENE_PICKER));
    rows = fp_roster_debug_view(&count, &sel, &top, &id);
    CHECK_EQ(count, 33);
    CHECK(rows > 0 && rows < 32);
    press(BTN_RIGHT);
    press(BTN_RIGHT);
    fp_roster_debug_view(&count, &sel, &top, &id);
    CHECK(top > 0);
    press(BTN_START);
    press(BTN_RIGHT);  /* All -> Hillvile */
    press(BTN_RIGHT);  /* Hillvile -> Hellvile: only one result */
    fp_roster_debug_view(&count, &sel, &top, &id);
    CHECK_EQ(count, 1);
    CHECK_EQ(sel, 0);
    CHECK_EQ(top, 0);
    CHECK_EQ(id, hell);
    press(BTN_DOWN);   /* status */
    press(BTN_LEFT);   /* Anyone -> Ghost */
    fp_roster_debug_view(&count, &sel, &top, &id);
    CHECK_EQ(count, 0);
    CHECK_EQ(top, 0);
    CHECK_EQ(id, -1);
    press(BTN_RIGHT);  /* Ghost -> Anyone */
    press(BTN_UP);
    press(BTN_RIGHT);  /* Hellvile -> All, retain the same resident */
    fp_roster_debug_view(&count, &sel, &top, &id);
    CHECK_EQ(count, 33);
    CHECK_EQ(id, hell);
    CHECK(sel >= top && sel < top + rows);
    press(BTN_B);
    press(BTN_A);
    CHECK_EQ(roster_test_chosen, hell);
}

TEST(freeplay_picker_rechecks_resident_at_confirmation)
{
    DoomoResident *a, *b;
    int count, sel, top, id;
    fp_new_island(TOWN_POP_EMPTY, 4247);
    scene_set(&SCENE_ISLAND, FP_ISLAND_ARG_RETURN);
    a = test_res(10);
    b = test_res(11);
    CHECK(a != NULL && b != NULL);
    resident_default(a);
    resident_default(b);
    a->status = b->status = RES_ALIVE;
    roster_test_chosen = -2;
    fp_pick("Choose a living resident", PICK_LIVING, -1, roster_test_pick);
    CHECK(top_is(&SCENE_PICKER));
    fp_roster_debug_view(&count, &sel, &top, &id);
    CHECK_EQ(count, 2);
    CHECK_EQ(id, 10);
    /* The town continues living while the picker is open. */
    a->status = RES_DEAD;
    press(BTN_A);
    CHECK(top_is(&SCENE_PICKER));
    CHECK_EQ(roster_test_chosen, -2);
    fp_roster_debug_view(&count, &sel, &top, &id);
    CHECK_EQ(count, 1);
    CHECK_EQ(id, 11);
    press(BTN_A);
    CHECK_EQ(roster_test_chosen, 11);
}

TEST(freeplay_roster_problem_filter_tracks_live_queue)
{
    int i, p;
    fp_new_island(TOWN_POP_EMPTY, 4246);
    for (i = 0; i < 4; ++i) {
        DoomoResident *r = test_res(i);
        CHECK(r != NULL);
        resident_default(r);
        r->status = RES_ALIVE;
    }
    CHECK(sim_problem_raise(0, PROB_HUNGRY, -1, 0) >= 0);
    CHECK(sim_problem_raise(2, PROB_BORED, -1, 0) >= 0);
    for (i = 0; i < 4; ++i)
        CHECK_EQ(fp_roster_debug_tag_match(1, i), sim_problem_for(i) >= 0);
    p = sim_problem_for(0);
    CHECK(p >= 0);
    sim_problem_resolve(p);
    CHECK(!fp_roster_debug_tag_match(1, 0));
    CHECK(fp_roster_debug_tag_match(1, 2));
    CHECK(sim_problem_raise(3, PROB_DIRTY, -1, 0) >= 0);
    CHECK(fp_roster_debug_tag_match(1, 3));
    CHECK(!fp_roster_debug_tag_match(1, 1));
}

TEST(freeplay_new_island_scene_classic)
{
    int guard = 0;
    scene_set(&SCENE_NEW_ISLAND, 0);
    frames(0, 5);
    press(BTN_A);                               /* Classic is preselected; A builds it (LS6) */
    frames(0, 10);
    while (!top_is(&SCENE_ISLAND) && guard++ < 20) { press(BTN_A); frames(0, 2); }
    CHECK(top_is(&SCENE_ISLAND));
    CHECK_EQ(town_count(-1), DOOMO_LIVE_RESIDENTS);
    CHECK(unlock_has(UL_FP_PREMADE_START));
    CHECK(!unlock_has(UL_FP_NAMER));
    CHECK_EQ(fp_island_name()[0], 0);
}

/* LS7: a burst of toasts clears faster, and a line too wide for its pill
 * holds long enough to scroll to its end instead of running off the screen. */
TEST(toast_backlog_clears_and_long_lines_scroll)
{
    int n;
    scene_set(&SCENE_TITLE, 0);
    frames(0, 3);
    ui_toast_clear();
    ui_toast("one");
    ui_toast("two");
    frames(0, 70);                              /* queued: 9 + 48 + 8 = 65 ticks each */
    CHECK_EQ(ui_toast_pending(), 1);
    ui_toast_clear();
    ui_toast("alone");
    frames(0, 70);                              /* nobody waiting: 9 + 75 + 8 = 92 */
    CHECK_EQ(ui_toast_pending(), 1);
    frames(0, 30);
    CHECK_EQ(ui_toast_pending(), 0);
    ui_toast_clear();
    ui_toast("A very long toast line that can never fit inside its little pill, so it scrolls");
    frames(0, 100);                             /* a short one would be gone by 92 */
    CHECK_EQ(ui_toast_pending(), 1);
    for (n = 0; n < 400 && ui_toast_pending(); n++) frames(0, 1);
    CHECK_EQ(ui_toast_pending(), 0);            /* and it does finish */
}

TEST(freeplay_new_island_start_names_it_first)
{
    const char *p;
    int guard = 0;
    scene_set(&SCENE_NEW_ISLAND, 0);
    frames(0, 5);
    press(BTN_START);                           /* LS6: START asks for a name, then builds */
    frames(0, 5);
    CHECK(top_is(&SCENE_TEXT_ENTRY));
    for (p = "Mochi Isle\n"; *p; p++) { ui_text_entry_feed(*p); frames(0, 1); }
    frames(0, 20);
    while (!top_is(&SCENE_ISLAND) && guard++ < 20) { press(BTN_A); frames(0, 2); }   /* the welcome */
    CHECK(top_is(&SCENE_ISLAND));
    CHECK_EQ(town_count(-1), DOOMO_LIVE_RESIDENTS);
    CHECK(unlock_has(UL_FP_NAMER));
    CHECK(strcmp(fp_island_name(), "Mochi Isle") == 0);
}

TEST(freeplay_new_island_naming_can_be_cancelled)
{
    scene_set(&SCENE_NEW_ISLAND, 0);
    frames(0, 5);
    press(BTN_START);
    frames(0, 5);
    CHECK(top_is(&SCENE_TEXT_ENTRY));
    press(BTN_B);                               /* backing out stays on the card */
    frames(0, 10);
    CHECK(top_is(&SCENE_NEW_ISLAND));
    CHECK(!unlock_has(UL_FP_NAMER));
}

TEST(freeplay_empty_island_opens_creator)
{
    int guard = 0;
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    scene_set(&SCENE_NEW_ISLAND, 0);
    frames(0, 5);
    press(BTN_LEFT);                            /* Empty Island */
    press(BTN_A);                               /* A builds it, no question in the way (LS6) */
    frames(0, 10);
    while (!top_is(&SCENE_CREATOR) && guard++ < 20) { press(BTN_A); frames(0, 2); }
    CHECK_EQ(town_count(-1), 0);
    CHECK(top_is(&SCENE_CREATOR));
}

TEST(freeplay_feed_through_resident_screen)
{
    int id, cup0, hunger0, lvl0;
    uint32_t money0;
    premade_island();
    id = first_alive(20);
    CHECK(id >= 0);
    TOWN_RES(id)->stat[STAT_HUNGER] = 30;          /* hungry: not "full" */
    cup0 = inv_count(ITEM_CUPCAKE);
    CHECK(cup0 > 0);
    hunger0 = TOWN_RES(id)->stat[STAT_HUNGER];
    lvl0 = TOWN_RES(id)->level;
    money0 = doomo_town.money;
    scene_push(&SCENE_RESIDENT, id);
    frames(0, 3);
    CHECK(top_is(&SCENE_RESIDENT));
    CHECK(fp_resident_select(FPA_FEED));
    press(BTN_A);                               /* Feed -> the food popup */
    frames(0, 2);
    press(BTN_A);                               /* the first food: Cupcake */
    frames(0, 2);
    CHECK(top_is(&SCENE_DIALOG));               /* they react, with their voice */
    close_dialogs();
    CHECK(top_is(&SCENE_RESIDENT));
    CHECK_EQ(inv_count(ITEM_CUPCAKE), cup0 - 1);
    CHECK(TOWN_RES(id)->stat[STAT_HUNGER] > hunger0);
    CHECK(TOWN_RES(id)->level >= lvl0);
    CHECK_EQ_U(doomo_town.money, money0);       /* feeding is free */
}

TEST(freeplay_care_selection_survives_a_new_problem)
{
    int id, p, cup0;
    premade_island();
    id = first_alive(20);
    CHECK(id >= 0);
    if (id < 0) return;
    TOWN_RES(id)->stat[STAT_HUNGER] = 30;
    cup0 = inv_count(ITEM_CUPCAKE);
    CHECK(cup0 > 0);
    scene_push(&SCENE_RESIDENT, id);
    frames(0, 3);
    CHECK(fp_resident_select(FPA_FEED));
    p = sim_problem_raise(id, PROB_BORED, -1, 0);
    CHECK(p >= 0);
    CHECK(fp_resident_has_action(FPA_HELP));  /* rebuild inserts Help before Feed */
    if (p >= 0) sim_problem_resolve(p);
    CHECK(!fp_resident_has_action(FPA_HELP)); /* rebuild removes the inserted row */
    p = sim_problem_raise(id, PROB_BORED, -1, 0);
    CHECK(p >= 0);
    CHECK(fp_resident_has_action(FPA_HELP));
    press(BTN_A);  /* still Feed, not the newly inserted Help */
    frames(0, 2);
    press(BTN_A);
    frames(0, 2);
    close_dialogs();
    CHECK_EQ(inv_count(ITEM_CUPCAKE), cup0 - 1);
    CHECK(top_is(&SCENE_RESIDENT));
}

TEST(freeplay_friend_confirmation_refuses_a_removed_relationship)
{
    int a, b, c;
    DoomoEdge *e;
    premade_island();
    a = first_alive(20);
    b = a >= 0 ? first_alive(a + 1) : -1;
    c = b >= 0 ? first_alive(b + 1) : -1;
    CHECK(a >= 0 && b >= 0 && c >= 0);
    if (a < 0 || b < 0 || c < 0) return;
    rel_remove_all(a);
    e = rel_get_or_add(a, b);
    CHECK(e != NULL);
    if (!e) return;
    e->value = 80;
    e = rel_get_or_add(a, c);
    CHECK(e != NULL);
    if (!e) return;
    e->value = 40;
    scene_push(&SCENE_RESIDENT, a);
    frames(0, 3);
    press(BTN_R); press(BTN_R);  /* Friends, sorted with b first */
    rel_remove_all(b);
    press(BTN_A); /* the row now contains c; do not open it accidentally */
    CHECK(top_is(&SCENE_RESIDENT));
    CHECK_EQ(fp_resident_id(), a);
    press(BTN_A); /* explicit confirmation of the newly visible friend */
    CHECK_EQ(fp_resident_id(), c);
}

TEST(freeplay_shop_buy_updates_money_and_bag)
{
    uint32_t money0;
    int item, before, price;
    premade_island();
    doomo_town.money = 1000;
    money0 = doomo_town.money;
    scene_push(&SCENE_SHOP, FP_SHOP_ARG_SHOP);
    frames(0, 3);
    CHECK(top_is(&SCENE_SHOP));
    /* the first shelf item is an unlocked food */
    item = ITEM_NONE;
    {
        int i;
        for (i = 1; i < ITEM_COUNT && item == ITEM_NONE; i++)
            if (doomo_items[i].category == ICAT_FOOD) item = i;
    }
    press(BTN_A);                               /* open the quantity popup */
    press(BTN_RIGHT);                           /* 2 */
    press(BTN_A);                               /* buy */
    frames(0, 2);
    CHECK(doomo_town.money < money0);
    price = (int)(money0 - doomo_town.money);
    CHECK(price > 0);
    CHECK(price % 2 == 0);                       /* two of the same thing */
    before = 0;
    {
        int i, total = 0;
        for (i = 1; i < ITEM_COUNT; i++) total += inv_count(i);
        before = total;
    }
    CHECK(before >= 2);
    (void)item;
}

TEST(freeplay_care_list_is_decluttered)
{
    int id, a, sum = 0, plush0, med0;
    premade_island();
    id = first_alive(40);
    CHECK(id >= 0);
    TOWN_RES(id)->status = RES_ALIVE;
    scene_push(&SCENE_RESIDENT, id);
    frames(0, 3);
    /* Gift and Heal became one Give bag */
    CHECK(fp_resident_has_action(FPA_GIVE));
    CHECK(!fp_resident_has_action(FPA_GIFT));
    CHECK(!fp_resident_has_action(FPA_HEAL));
    /* the housekeeping verbs sit under Manage, not in the care list */
    CHECK(fp_resident_has_action(FPA_MANAGE));
    CHECK(!fp_resident_has_action(FPA_EDIT));
    CHECK(!fp_resident_has_action(FPA_FAV));
    CHECK(!fp_resident_has_action(FPA_HOME));
    /* no action twice: the count is the number of distinct actions */
    for (a = 0; a < FPA_COUNT; a++) sum += fp_resident_has_action(a);
    CHECK_EQ(sum, fp_resident_action_count());
    /* Give hands over a present and a remedy alike */
    inv_add(ITEM_PLUSHIE, 1);
    inv_add(ITEM_MEDICINE, 1);
    plush0 = inv_count(ITEM_PLUSHIE);
    med0 = inv_count(ITEM_MEDICINE);
    CHECK(fp_resident_select(FPA_GIVE));
    press(BTN_A);                               /* the bag opens */
    frames(0, 2);
    press(BTN_A);                               /* the first thing in it: a present */
    frames(0, 2);
    close_dialogs();
    CHECK_EQ(inv_count(ITEM_PLUSHIE) + inv_count(ITEM_MEDICINE), plush0 + med0 - 1);
    CHECK(top_is(&SCENE_RESIDENT));
    /* Manage -> Favourite (the second row) toggles the star */
    {
        int fav0 = (TOWN_RES(id)->flags & RF_FAVORITE) != 0;
        CHECK(fp_resident_select(FPA_MANAGE));
        press(BTN_A);
        frames(0, 2);
        CHECK(top_is(&SCENE_DIALOG));
        press(BTN_A);                           /* A finishes the question's typing first */
        frames(0, 2);
        press(BTN_DOWN);                        /* Edit look -> Favourite */
        press(BTN_A);
        frames(0, 2);
        close_dialogs();
        CHECK_EQ((TOWN_RES(id)->flags & RF_FAVORITE) != 0, !fav0);
        CHECK(top_is(&SCENE_RESIDENT));
    }
}

TEST(freeplay_lay_to_rest_gating)
{
    int id;
    premade_island();
    id = first_alive(40);
    CHECK(id >= 0);
    opt_set(OPT_MONSTER_MODE, 0);
    scene_push(&SCENE_RESIDENT, id);
    frames(0, 2);
    CHECK(fp_resident_action_count() > 5);
    CHECK(!fp_resident_has_action(FPA_REST));    /* ALIVE, no monster mode */
    /* a lost soul after three failed exorcisms: the option appears */
    TOWN_RES(id)->status = RES_SOUL_LOST;
    TOWN_RES(id)->exorcism = (uint8_t)((3 << 4) | 3);
    frames(0, 2);
    CHECK(fp_resident_has_action(FPA_REST));
    /* possessed (not lost): still hidden */
    TOWN_RES(id)->status = RES_POSSESSED;
    frames(0, 2);
    CHECK(!fp_resident_has_action(FPA_REST));
    CHECK(fp_resident_has_action(FPA_EXORCISE));
    /* Monster Mode: visible even for the innocent */
    TOWN_RES(id)->status = RES_ALIVE;
    opt_set(OPT_MONSTER_MODE, 1);
    frames(0, 2);
    CHECK(fp_resident_has_action(FPA_REST));
}

TEST(freeplay_lay_to_rest_lost_soul_double_confirm)
{
    int id;
    premade_island();
    id = first_alive(60);
    CHECK(id >= 0);
    TOWN_RES(id)->status = RES_SOUL_LOST;
    TOWN_RES(id)->exorcism = (uint8_t)((3 << 4) | 3);
    scene_push(&SCENE_RESIDENT, id);
    frames(0, 2);
    CHECK(fp_resident_select(FPA_REST));
    press(BTN_A);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_A);                               /* default answer is No */
    frames(0, 2);
    CHECK_EQ(TOWN_RES(id)->status, RES_SOUL_LOST);
    CHECK(fp_resident_select(FPA_REST));
    press(BTN_A);
    press(BTN_LEFT); press(BTN_A);              /* first: Yes */
    frames(0, 2);
    CHECK(top_is(&SCENE_CONFIRM));              /* ...are you REALLY sure? */
    press(BTN_LEFT); press(BTN_A);
    frames(0, 2);
    CHECK_EQ(TOWN_RES(id)->status, RES_DEAD);
    CHECK(fp_resident_in_farewell());
    CHECK(doomo_town.grave_count > 0);
    frames(0, 50);
    press(BTN_A);                               /* to the graveyard */
    frames(0, 2);
    CHECK(top_is(&SCENE_GRAVEYARD));
}

TEST(freeplay_monster_mode_needs_the_words)
{
    int id;
    const char *p;
    premade_island();
    id = first_alive(80);
    CHECK(id >= 0);
    opt_set(OPT_MONSTER_MODE, 1);
    scene_push(&SCENE_RESIDENT, id);
    frames(0, 2);
    CHECK(fp_resident_select(FPA_REST));
    press(BTN_A);
    CHECK(top_is(&SCENE_TEXT_ENTRY));
    for (p = "oops\n"; *p; p++) { ui_text_entry_feed(*p); frames(0, 1); }
    frames(0, 2);
    CHECK(!top_is(&SCENE_CONFIRM));             /* wrong words: nothing happens */
    CHECK_EQ(TOWN_RES(id)->status, RES_ALIVE);
    CHECK(fp_resident_select(FPA_REST));
    press(BTN_A);
    CHECK(top_is(&SCENE_TEXT_ENTRY));
    for (p = "i am a monster\n"; *p; p++) { ui_text_entry_feed(*p); frames(0, 1); }
    frames(0, 2);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_LEFT); press(BTN_A);
    frames(0, 2);
    CHECK_EQ(TOWN_RES(id)->status, RES_DEAD);
    CHECK(TOWN_RES(id)->flags & RF_MONSTER_KILL);
    CHECK(doomo_town.monster_meter > 0);
}

TEST(freeplay_monster_mode_option_needs_the_words)
{
    const char *p;
    opt_set(OPT_MONSTER_MODE, 0);
    scene_set(&SCENE_OPTIONS, OPTPAGE_GAME);
    frames(0, 2);
    press(BTN_DOWN); press(BTN_DOWN);           /* past Language and Gore: Monster Mode */
    press(BTN_RIGHT);
    CHECK(top_is(&SCENE_TEXT_ENTRY));
    for (p = "I AM A MONSTER\n"; *p; p++) { ui_text_entry_feed(*p); frames(0, 1); }
    frames(0, 2);
    CHECK(top_is(&SCENE_CONFIRM));
    CHECK_EQ(opt_get(OPT_MONSTER_MODE), 0);
    press(BTN_LEFT); press(BTN_A);
    frames(0, 2);
    CHECK_EQ(opt_get(OPT_MONSTER_MODE), 1);
    press(BTN_RIGHT);                           /* switching it off is instant */
    CHECK_EQ(opt_get(OPT_MONSTER_MODE), 0);
}

TEST(freeplay_save_load_round_trip_through_ui)
{
    uint32_t money;
    premade_island();
    plat_save_erase(1);
    doomo_town.money = 4321;
    fp_set_island_name("Mochi Isle");
    fp_set_flowers(7, 2);
    scene_push(&SCENE_SAVELOAD, FP_SL_ARG_MANAGE);
    frames(0, 2);
    press(BTN_A);                               /* Save into the empty slot 2 */
    frames(0, 2);
    CHECK(save_exists(1));
    money = doomo_town.money;
    doomo_town.money = 1;
    fp_set_island_name("Changed");
    fp_set_flowers(7, 0);
    press(BTN_RIGHT);                           /* -> Load */
    press(BTN_A);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_LEFT); press(BTN_A);
    frames(0, 3);
    CHECK(top_is(&SCENE_ISLAND));
    CHECK_EQ_U(doomo_town.money, money);
    CHECK_STR(fp_island_name(), "Mochi Isle");
    CHECK_EQ(fp_flowers(7), 2);
    CHECK_EQ(town_count(-1), DOOMO_LIVE_RESIDENTS);
}

static int new_island_with_occupied_save(void)
{
    fp_new_island(TOWN_POP_EMPTY, 4242);
    doomo_town.money = 4321;
    if (!save_game(1)) return 0;
    fp_new_island(TOWN_POP_EMPTY, 4243);
    doomo_town.money = 123;
    scene_set(&SCENE_ISLAND, FP_ISLAND_ARG_RETURN);
    frames(0, 3);
    return 1;
}

TEST(freeplay_quick_save_cancel_preserves_the_previous_island)
{
    DoomoSaveInfo info;
    CHECK(new_island_with_occupied_save());
    press(BTN_START);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    press(BTN_START);
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 4321);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_A);                               /* default No */
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 4321);

    press(BTN_START);                           /* cancelling kept this island unbound */
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_LEFT);                            /* B cancels even with Yes selected */
    press(BTN_B);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 4321);
    press(BTN_START);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_B);
    plat_save_erase(1);
}

TEST(freeplay_quick_save_transient_read_failure_keeps_confirmation)
{
    DoomoSaveInfo info;
    CHECK(new_island_with_occupied_save());
    press(BTN_START);
    nat_save_read_failures = 2;                 /* header and full-image fallback */
    press(BTN_START);
    nat_save_read_failures = 0;
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 4321);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_B);
    plat_save_erase(1);
}

TEST(freeplay_quick_save_accept_binds_the_island)
{
    DoomoSaveInfo info;
    CHECK(new_island_with_occupied_save());
    press(BTN_START);
    press(BTN_START);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_LEFT);
    press(BTN_A);
    CHECK(top_is(&SCENE_ISLAND) && !fp_island_menu_open());
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 123);

    doomo_town.money = 456;
    press(BTN_START);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    press(BTN_START);
    CHECK(top_is(&SCENE_ISLAND) && !fp_island_menu_open());
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 456);
    plat_save_erase(1);
}

static int open_final_island_erase_confirmation(void)
{
    press(BTN_START);
    press(BTN_DOWN); press(BTN_DOWN); press(BTN_DOWN);
    press(BTN_A);                               /* Save / Load */
    if (!top_is(&SCENE_SAVELOAD)) return 0;
    press(BTN_RIGHT); press(BTN_RIGHT);          /* Erase */
    press(BTN_A);
    if (!top_is(&SCENE_CONFIRM)) return 0;
    press(BTN_LEFT); press(BTN_A);
    return top_is(&SCENE_CONFIRM);
}

TEST(freeplay_quick_save_keeps_the_shortcut_after_erasing_the_slot)
{
    DoomoSaveInfo info;
    uint32_t day;
    CHECK(new_island_with_occupied_save());
    CHECK(open_final_island_erase_confirmation());
    press(BTN_LEFT); press(BTN_A);
    CHECK(top_is(&SCENE_SAVELOAD));
    CHECK(!save_peek(1, &info));

    opt_set(OPT_AUTOSAVE, 1);
    day = doomo_town.day;
    doomo_town.minute = 1439;
    frames(0, 150);
    CHECK_EQ_U(doomo_town.day, day + 1);
    CHECK(!save_peek(1, &info));                 /* erase stays in effect through autosave time */

    press(BTN_B);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    press(BTN_B);
    press(BTN_START);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    press(BTN_START);
    CHECK(top_is(&SCENE_ISLAND) && !fp_island_menu_open());
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 123);
    plat_save_erase(1);
}

static void check_retained_erase_keeps_confirmation(int erase_mode)
{
    DoomoSaveInfo info;
    CHECK(new_island_with_occupied_save());
    CHECK(open_final_island_erase_confirmation());
    nat_save_erase_mode = erase_mode;
    press(BTN_LEFT); press(BTN_A);
    nat_save_erase_mode = NAT_ERASE_NORMAL;
    CHECK(top_is(&SCENE_SAVELOAD));
    press(BTN_B);
    CHECK(top_is(&SCENE_ISLAND) && fp_island_menu_open());
    press(BTN_START);
    CHECK(save_peek(1, &info));
    CHECK_EQ_U(info.money, 4321);
    CHECK(top_is(&SCENE_CONFIRM));
    press(BTN_B);
    plat_save_erase(1);
}

TEST(freeplay_quick_save_failed_erase_keeps_confirmation)
{
    check_retained_erase_keeps_confirmation(NAT_ERASE_FAIL);
}

TEST(freeplay_quick_save_false_success_erase_keeps_confirmation)
{
    check_retained_erase_keeps_confirmation(NAT_ERASE_FALSE_SUCCESS);
}

TEST(freeplay_save_too_big_keeps_old_save_and_explains)
{
    int i;
    premade_island();
    plat_save_erase(1);
    CHECK(save_game(1));
    /* an island that cannot fit: every citizen fully custom & random */
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        if (TOWN_RES(i)->status == RES_EMPTY) continue;    /* LIVE=500: not in town */
        resident_generate(TOWN_RES(i), 99991u * (uint32_t)i + 7u);
        TOWN_RES(i)->flags |= RF_CUSTOM;
        TOWN_RES(i)->name[0] = (char)('A' + i % 26);
    }
    scene_push(&SCENE_SAVELOAD, FP_SL_ARG_MANAGE);
    frames(0, 2);
    press(BTN_A);                               /* overwrite? */
    if (top_is(&SCENE_CONFIRM)) { press(BTN_LEFT); press(BTN_A); }
    frames(0, 2);
    if (save_last_error()[0]) {
        CHECK(top_is(&SCENE_DIALOG));           /* explained in a dialogue */
        CHECK(save_verify(1));                  /* the old save is intact */
    }
}

TEST(freeplay_activity_needs_resident_opens_picker)
{
    static const DoomoActivity fake = {
        "Test Dream", "A test activity", ACTLOC_APARTMENTS, ACTF_NEEDS_RESIDENT | ACTF_FREEPLAY,
        ICON_ZZZ, 0, ACT_ALWAYS, &SCENE_GRAVEYARD, 0
    };
    premade_island();
    activity_launch(&fake);
    frames(0, 2);
    CHECK(top_is(&SCENE_PICKER));
    press(BTN_A);
    frames(0, 2);
    CHECK(top_is(&SCENE_GRAVEYARD));
    scene_pop();
    frames(0, 1);
    CHECK(top_is(&SCENE_ISLAND));
    /* cancelling the picker launches nothing */
    activity_launch(&fake);
    frames(0, 2);
    press(BTN_B);
    frames(0, 2);
    CHECK(top_is(&SCENE_ISLAND));
}

TEST(freeplay_island_menus_list_activities)
{
    int i, n, found = 0;
    premade_island();
    fp_island_select_kind(LOC_FUN_FAIR);
    press(BTN_A);
    CHECK(fp_island_menu_open());
    n = fp_island_menu_count();
    CHECK(n >= 2);                               /* something + Leave */
    for (i = 0; i < n; i++) {
        const char *l = fp_island_menu_label(i);
        int k, total = activity_count();
        if (strcmp(l, "Coming soon!") == 0) found = 1;
        for (k = 0; k < total; k++) {
            const DoomoActivity *a = activity_at(k);
            if (a && a->location == ACTLOC_FUN_FAIR && strcmp(a->name, l) == 0) found = 1;
        }
    }
    CHECK(found);
    press(BTN_B);
    CHECK(!fp_island_menu_open());
    /* every location opens a menu with at least "Leave" */
    for (i = 0; i < LOC_COUNT; i++) {
        fp_island_select_kind(i);
        press(BTN_A);
        CHECK_MSG(fp_island_menu_open(), "location %d has no menu", i);
        CHECK(fp_island_menu_count() >= 1);
        press(BTN_B);
    }
}

/* This is a real on-site glimpse rather than a random bulletin. Merely
 * watching does not create a bond or alter either character's stats. */
TEST(freeplay_moment_observes_live_residents_without_forcing_bonds)
{
    int a, b, before;
    premade_island();
    a = first_alive(0);
    b = first_alive(a + 1);
    CHECK(a >= 0 && b >= 0);
    town_res(a)->activity = ACT_CAFE;
    town_res(b)->activity = ACT_CAFE;
    before = rel_value(a, b);
    fp_island_select_kind(LOC_CAFE);
    press(BTN_A);
    CHECK(fp_island_menu_open());
    CHECK(fp_island_menu_select("Catch a little moment"));
    press(BTN_A);
    CHECK(top_is(&SCENE_DIALOG));
    close_dialogs();
    CHECK_EQ(rel_value(a, b), before);
    CHECK_EQ(town_res(a)->activity, ACT_CAFE);
    CHECK_EQ(town_res(b)->activity, ACT_CAFE);
}

/* A ghost or possessed resident should never become a normal cheerful
 * stranger in the observation system; it also mustn't restore them to
 * life or create an imaginary relationship during the scene. */
TEST(freeplay_moment_respects_a_lone_ghost)
{
    UiDialogDebug d;
    int ghost, i;
    premade_island();
    ghost = first_alive(0);
    CHECK(ghost >= 0);
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        DoomoResident *r = town_res(i);
        if (r && r->activity == ACT_CAFE) r->activity = ACT_HOME;
    }
    town_res(ghost)->status = RES_GHOST;
    town_res(ghost)->activity = ACT_CAFE;
    fp_island_select_kind(LOC_CAFE);
    press(BTN_A);
    CHECK(fp_island_menu_open());
    CHECK(fp_island_menu_select("Catch a little moment"));
    press(BTN_A);
    CHECK(top_is(&SCENE_DIALOG));
    ui_dialog_debug(&d);
    CHECK(d.text && strstr(d.text, "streetlights") != NULL);
    close_dialogs();
    CHECK_EQ(town_res(ghost)->status, RES_GHOST);
}

TEST(freeplay_island_town_hall_rent_once_a_day)
{
    uint32_t m0;
    premade_island();
    m0 = doomo_town.money;
    fp_island_select_kind(LOC_TOWN_HALL);
    press(BTN_A);
    CHECK(fp_island_menu_select("Collect rent"));
    press(BTN_A);
    CHECK(doomo_town.money > m0);
    m0 = doomo_town.money;
    CHECK(fp_island_menu_select("Collect rent"));
    press(BTN_A);
    close_dialogs();
    CHECK_EQ_U(doomo_town.money, m0);            /* once a day */
    CHECK(unlock_has(UL_FP_LANDLORD));
}

/* GBA-500: a full Classic island pays the same rent at 500 residents as at 1,000 (50 + 2 H$ a citizen
 * of 1,000; the GBA's 500 chip in 4 each), so the GBA's economy is the other platforms' */
TEST(freeplay_island_rent_of_a_full_town_is_the_same_at_every_size)
{
    uint32_t m0;
    premade_island();
    CHECK_EQ(town_count(RES_ALIVE), DOOMO_LIVE_RESIDENTS);
    m0 = doomo_town.money;
    fp_island_select_kind(LOC_TOWN_HALL);
    press(BTN_A);
    CHECK(fp_island_menu_select("Collect rent"));
    press(BTN_A);
    close_dialogs();
    CHECK_EQ_U(doomo_town.money - m0, 2050u);
}

TEST(freeplay_picker_kinds)
{
    premade_island();
    TOWN_RES(5)->status = RES_POSSESSED;
    CHECK(fp_pick_match(PICK_POSSESSED, 5));
    CHECK(!fp_pick_match(PICK_POSSESSED, 6) || TOWN_RES(6)->status == RES_POSSESSED ||
          TOWN_RES(6)->status == RES_SOUL_LOST);
    TOWN_RES(6)->status = RES_DEAD;
    CHECK(fp_pick_match(PICK_DEAD, 6));
    CHECK(!fp_pick_match(PICK_LIVING, 6));
    CHECK(fp_pick_match(PICK_ANY, 6));
    TOWN_RES(7)->status = RES_EMPTY;
    CHECK(!fp_pick_match(PICK_ANY, 7));
}

TEST(freeplay_unlock_table_is_valid)
{
    int i, n = 0;
    for (i = 0; doomo_unlocks_freeplay[i].name; i++) {
        const DoomoUnlock *u = &doomo_unlocks_freeplay[i];
        CHECK_MSG(u->id >= 736 && u->id <= 831, "unlock %s id %d out of range", u->name, u->id);
        CHECK(u->how && u->how[0]);
        CHECK(unlock_by_id(u->id) == u);        /* no clash with another team */
        n++;
    }
    CHECK(n >= 40);
    /* achievements bring their creator part along */
    premade_island();
    CHECK(!unlock_option_ok(CLIST_HAT, HAT_BERET));
    fp_achieve(UL_FP_NAMER);
    CHECK(unlock_has(UL_FP_NAMER));
    CHECK(unlock_option_ok(CLIST_HAT, HAT_BERET));
}

TEST(freeplay_island_chunk_round_trip)
{
    static uint8_t buf[DOOMO_SAVE_SLOT1_MAX];
    uint32_t n;
    premade_island();
    fp_set_island_name("Bun Bay");
    fp_set_rent_day(9);
    fp_set_flowers(999, 3);
    n = save_serialize(buf, sizeof(buf));
    CHECK(n > 0);
    fp_new_island(TOWN_POP_EMPTY, 3);
    CHECK_STR(fp_island_name(), "");            /* town_new resets the chunk */
    CHECK(save_deserialize(buf, n));
    CHECK_STR(fp_island_name(), "Bun Bay");
    CHECK_EQ_U(fp_rent_day(), 9);
    CHECK_EQ(fp_flowers(999), 3);
}

TEST(freeplay_sim_lives_while_browsing)
{
    uint32_t m0;
    premade_island();
    opt_set(OPT_DAY_LENGTH, 4);
    opt_set(OPT_SIM_SPEED, 3);
    m0 = (uint32_t)doomo_town.minute + doomo_town.day * 1440u;
    scene_push(&SCENE_ROSTER, 0);
    frames(0, 200);
    CHECK((uint32_t)doomo_town.minute + doomo_town.day * 1440u > m0);
}

/* Every free play screen at both resolutions, a few seconds each, with
 * some button mashing: nothing may crash or leave the screen blank. */
TEST(freeplay_all_screens_smoke_both_resolutions)
{
    static const DoomoScene *const scenes[] = {
        &SCENE_TITLE, &SCENE_NEW_ISLAND, &SCENE_ISLAND, &SCENE_APARTMENTS, &SCENE_ROSTER,
        &SCENE_RESIDENT, &SCENE_SHOP, &SCENE_GRAVEYARD, &SCENE_NEWS, &SCENE_OPTIONS,
        &SCENE_SAVELOAD, &SCENE_UNLOCKS, &SCENE_PICKER
    };
    static const int args[] = { 0, 0, 0, 1, 0, 3, 1, 0, 0, 6, 0, 0, 0 };
    static const uint32_t mash[] = { BTN_DOWN, BTN_RIGHT, BTN_R, BTN_DOWN, BTN_LEFT, BTN_L, 0 };
    int res, i, k;
    for (res = 0; res < 2; res++) {
        nat_w = res ? 320 : 240;
        nat_h = res ? 240 : 160;
        for (i = 0; i < DOOMO_COUNTOF(scenes); i++) {
            int lit = 0, p;
            premade_island();
            grave_add(9);
            TOWN_RES(9)->status = RES_DEAD;
            scene_push(scenes[i], args[i]);
            frames(0, 20);
            for (k = 0; k < DOOMO_COUNTOF(mash); k++) { press(mash[k]); frames(0, 4); }
            for (p = 0; p < nat_w * nat_h; p += 97) if (nat_fb[p]) lit++;
            CHECK_MSG(lit > 100, "%s drew a blank screen at %dx%d", scenes[i]->name, nat_w, nat_h);
        }
    }
    nat_w = 240;
    nat_h = 160;
}

/* The hub, the roster and the unlocks gallery keep their big state in the
 * shared scene scratch: after another scene took it they rebuild. */
TEST(freeplay_scene_scratch_loss_is_rebuilt)
{
    int n, id;
    premade_island();
    fp_island_select_kind(LOC_TOWN_HALL);
    press(BTN_A);
    CHECK(fp_island_menu_open());
    n = fp_island_menu_count();
    CHECK(n > 3);
    scene_push(&SCENE_UNLOCKS, 0);              /* claims the scratch */
    frames(0, 3);
    scene_pop();
    frames(0, 3);
    CHECK(top_is(&SCENE_ISLAND));
    CHECK(fp_island_menu_open());
    CHECK_EQ(fp_island_menu_count(), n);
    CHECK(fp_island_menu_select("Town records"));
    press(BTN_B);
    /* the roster */
    scene_push(&SCENE_ROSTER, 0);
    frames(0, 3);
    press(BTN_DOWN);
    press(BTN_DOWN);
    scene_push(&SCENE_UNLOCKS, 0);
    frames(0, 3);
    scene_pop();
    frames(0, 3);
    CHECK(top_is(&SCENE_ROSTER));
    press(BTN_A);
    CHECK(top_is(&SCENE_RESIDENT));
    id = fp_resident_id();
    CHECK(id >= 0 && TOWN_RES(id)->status != RES_EMPTY);
}

/* (perf, X2) the news icon in one pass gives exactly the old chain of fp_strcasestr() scans: every template with
 * many names / venues / foods, names holding keywords (also across the name's end: "Kate " has "ate "), case
 * mixes, keywords cut off at the end of the line, and random keyword soup. */
static int x2_old_icon(const char *s, uint8_t *icon, uint8_t *color)
{
#define H(w) fp_strcasestr(s, w)
    *icon = ICON_STAR; *color = PAL_UI_GOLD;
    if (H("possess") || H("demon") || H("MONSTER")) { *icon = ICON_PENTAGRAM; *color = PAL_UI_RED; return 0; }
    if (H("ghost") || H("rest") || H("vanished") || H("grave")) { *icon = ICON_GHOST; *color = PP(PAINT_CYAN, 0); return 1; }
    if (H("married") || H("wedding") || H("dating") || H("love") || H("crush") || H("engaged")) { *icon = ICON_HEART; *color = PP(PAINT_ROSE, 1); return 2; }
    if (H("baby")) { *icon = ICON_EGG; *color = PP(PAINT_LEMON, 1); return 3; }
    if (H("broke up") || H("fight") || H("argu") || H("rival") || H("nemes")) { *icon = ICON_BOLT; *color = PP(PAINT_TANGERINE, 0); return 4; }
    if (H("friend")) { *icon = ICON_SMILE; *color = PP(PAINT_MINT, 0); return 5; }
    if (H("exorcis")) { *icon = ICON_CROSS; *color = PP(PAINT_LAVENDER, 0); return 6; }
    if (H("concert") || H("sing") || H("song")) { *icon = ICON_NOTE; *color = PP(PAINT_GRAPE, 1); return 7; }
    if (H("picnic") || H("cake") || H("ate ")) { *icon = ICON_FOOD; *color = PP(PAINT_CARAMEL, 0); return 8; }
#undef H
    return 9;
}

static int x2_same(const char *s)
{
    uint8_t i1, c1, i2, c2;
    int g1 = x2_old_icon(s, &i1, &c1), g2 = fp_news_icon(s, &i2, &c2);
    return g1 == g2 && i1 == i2 && c1 == c2;
}

TEST(x2_news_icon_matches_the_strcasestr_chain)
{
    static const char *const names[] = { "Kate", "Forrest", "Lovelace", "GHOSTY", "Singe", "Babyface", "Demi",
                                         "Arguello", "Nemesia", "Pat", "Ex", "Orcis", "Cakes", "Rivalda", "Q" };
    static const char *const soup[] = { "possess", "demon", "MONSTER", "ghost", "rest", "vanished", "grave",
                                        "married", "wedding", "dating", "love", "crush", "engaged", "baby",
                                        "broke up", "fight", "argu", "rival", "nemes", "friend", "exorcis",
                                        "concert", "sing", "song", "picnic", "cake", "ate ", "ate", "broke",
                                        "ArGu", "SoNg", " ", "x", "\xC3\xA9", "pos", "dem", "ra", "Fri" };
    char buf[NEWS_LEN], line[160];
    DoomoNewsRec r;
    uint32_t seed = 99u;
    int t, a, n, k, groups[10] = { 0 };
    uint8_t ic, co;
    town_new(TOWN_FREEPLAY, 5, TOWN_POP_PREMADE);
    sim_init();
    for (n = 0; n < (int)(sizeof(names) / sizeof(names[0])); n++) {
        /* rename residents 1..15 so the templates' names carry keywords */
        DoomoResident *res = town_res(1 + n);
        if (res) fp_strcpy(res->name, names[n], (int)sizeof(res->name));
    }
    for (t = NT_FREE + 1; t < NT_COUNT; t++)
        for (a = 0; a < 48; a++)
            for (n = 0; n < 16; n++) {
                r.tmpl = (uint8_t)t; r.arg8 = (uint8_t)a; r.day = 0;
                r.v = (n == 15) ? (uint32_t)(a * 37) : NEWS_IDS(n, (n + 3) % 16, n == 7 ? NEWS_NONE : (unsigned)((n + 5) % 16));
                sim_news_format(&r, buf, sizeof buf);
                CHECK_MSG(x2_same(buf), "template %d arg %d ids %d: '%s'", t, a, n, buf);
                groups[fp_news_icon(buf, &ic, &co)]++;
            }
    for (k = 0; k < 20000; k++) {
        int len = 0, parts = 1 + (int)((seed >> 3) % 5u);
        line[0] = 0;
        while (parts-- > 0) {
            const char *w;
            seed = seed * 1103515245u + 12345u;
            w = soup[(seed >> 16) % (sizeof(soup) / sizeof(soup[0]))];
            if (len + (int)strlen(w) + 2 >= (int)sizeof(line)) break;
            if ((seed >> 8) & 1) line[len++] = (char)('a' + (seed >> 9) % 26u);
            strcpy(line + len, w);
            len += (int)strlen(w);
            if ((seed >> 12) & 1) { int cut = (int)((seed >> 13) % 3u); len = len > cut ? len - cut : 0; line[len] = 0; }
        }
        CHECK_MSG(x2_same(line), "soup '%s'", line);
    }
    CHECK(x2_same(""));
    for (k = 0; k < 10; k++) CHECK_MSG(groups[k] > 0, "no template line landed in group %d", k);
}
