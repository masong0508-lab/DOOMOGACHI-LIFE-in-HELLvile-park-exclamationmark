/* test_fp_family.c - SCENE_FAMILY (F2, owner: freeplay): the strong scene
 * replaces K0's placeholder, and it draws every row kind (people, a pet, a
 * resident, the two action rows, a memorial) at both screen classes. */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/family.h"
#include "doomo/items.h"
#include "doomo/playas.h"
#include "doomo/save.h"
#include "doomo/scenes.h"
#include "doomo/talk.h"
#include "doomo/unlocks.h"
#include "doomo/unlock_ids.h"
#include "../src/ui_internal.h"

TEST(fp_family_scene_is_strong_and_draws_a_household)
{
    int i, pet, kid, r;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK(!scene_is_reserved_stub(&SCENE_FAMILY));
    CHECK(!scene_is_stub(&SCENE_FAMILY));
    scene_set(&SCENE_TITLE, 0);
    kid = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 5u, "Pip", PRONOUN_THEY);
    pet = family_pool_add(FAMROLE_PET, LIFE_ADULT, 6u, "Biscuit", -1);
    CHECK(kid >= FAMILY_POOL_FIRST);
    CHECK(pet >= FAMILY_POOL_FIRST);
    for (r = 0; r < DOOMO_MAX_RESIDENTS; r++)
        if (town_res(r)->status == RES_ALIVE && family_add(r, FAMROLE_HOUSEMATE, 0) >= 0) break;
    CHECK(family_count() >= 3);
    /* a hungry member gets the need marker; a neglected pet is drawn too */
    for (i = 0; i < family_count(); i++) {
        DoomoResident *m = town_res(family_member(i));
        if (m && m->status == RES_ALIVE) m->stat[STAT_HUNGER] = 5;
    }
    scene_push(&SCENE_FAMILY, 0);
    CHECK(scene_top() == &SCENE_FAMILY);
    for (i = 0; i < 3; i++) {
        plat_begin_frame();
        scene_draw();
        plat_end_frame();
        scene_update();
    }
    CHECK(scene_top() == &SCENE_FAMILY);
    /* a loss leaves a memorial, and the screen still draws with it */
    CHECK(family_lose(pet, FAMLOSS_AGE));
    CHECK_EQ(family_memorial_count(), 1);
    for (i = 0; i < 3; i++) {
        plat_begin_frame();
        scene_draw();
        plat_end_frame();
        scene_update();
    }
    CHECK(scene_top() == &SCENE_FAMILY);
}

/* ---- F5 part 2: the Uplift row in a pet's menu (drives the real screen) -------------- */
static void fam_frames(uint32_t b, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        plat_begin_frame();
        doomo_frame(b);
        plat_end_frame();
    }
}

/* one press, then enough idle frames for a menu to finish opening or closing */
static void fam_press(uint32_t b) { fam_frames(b, 1); fam_frames(0, 30); }

static void family_shot(const char *name)
{
    char path[512];
    snprintf(path, sizeof path, "%s/family-%s-%dx%d.png", test_tmp_dir, name, nat_w, nat_h);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 1));
}

static void open_care_option(int option)
{
    int i;
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    for (i = 0; i < family_count(); i++) fam_press(BTN_DOWN);
    fam_press(BTN_A);
    for (i = 0; i < option; i++) fam_press(BTN_DOWN);
    fam_press(BTN_A);
}

static void spend_time_together(void)
{
    opt_set(OPT_TEXT_SPEED, 3);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_A);                    /* first household member */
    fam_press(BTN_A);                    /* Spend time together */
}

static void expect_spend_time_refused(int id)
{
    const DoomoResident *r = id < DOOMO_MAX_RESIDENTS ? town_res(id) : NULL;
    int bond = family_bond(id), social = r ? r->stat[STAT_SOCIAL] : 0;
    int neglect = family_find(id)->flags & FAMILY_FL_NEGLECT;
    UiDialogDebug dlg;
    CHECK_EQ(family_find(id)->spare, 0);
    spend_time_together();
    CHECK_EQ(family_bond(id), bond);
    if (r) CHECK_EQ(r->stat[STAT_SOCIAL], social);
    CHECK_EQ(family_find(id)->flags & FAMILY_FL_NEGLECT, neglect);
    CHECK_EQ(family_find(id)->spare, 0);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && dlg.text[0]);
    CHECK_EQ(dlg.shown, strlen(dlg.text));  /* feedback fits on one page */
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_FAMILY);
}

static void check_spend_time_resident_unavailable(int activity, int avatar)
{
    const int id = 1;
    test_reset();
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK(family_add(id, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    if (avatar) {
        playas_new_life_arm();
        CHECK(playas_switch(id, PLAYAS_SWITCH_TAGIN));
    }
    town_res(id)->activity = activity;
    town_res(id)->stat[STAT_SOCIAL] = 15;
    expect_spend_time_refused(id);
}

static void check_spend_time_resident_refusal_sizes(int activity, int avatar)
{
    int w = nat_w, h = nat_h, wide;
    for (wide = 0; wide < 2; wide++) {
        nat_w = wide ? 320 : 240;
        nat_h = wide ? 240 : 160;
        check_spend_time_resident_unavailable(activity, avatar);
    }
    nat_w = w;
    nat_h = h;
}

TEST(fp_family_spend_time_refuses_resident_at_beach)
{
    check_spend_time_resident_refusal_sizes(ACT_BEACH, 0);
}

TEST(fp_family_spend_time_refuses_sleeping_resident)
{
    check_spend_time_resident_refusal_sizes(ACT_SLEEPING, 0);
}

TEST(fp_family_spend_time_refuses_active_avatar)
{
    check_spend_time_resident_refusal_sizes(ACT_HOME, 1);
}

TEST(fp_family_spend_time_refuses_traveller_with_home_activity)
{
    const int id = 1;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK(family_add(id, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    town_res(id)->activity = ACT_HOME;
    town_res(id)->flags |= RF_TRAVELER;
    town_res(id)->stat[STAT_SOCIAL] = 15;
    expect_spend_time_refused(id);
}

TEST(fp_family_spend_time_refuses_away_helper)
{
    int id;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    id = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Mochi", PRONOUN_THEY);
    CHECK(id >= FAMILY_POOL_FIRST);
    family_bond_add(id, 2);
    /* Seed neglect while home, then verify that a trip neither adds
     * neglect nor allows the unavailable member's care to erase it. */
    CHECK_EQ(family_loss_daily(), 0);
    CHECK_EQ(family_loss_daily(), 0);
    {
        int neglect = family_find(id)->flags & FAMILY_FL_NEGLECT;
        CHECK(neglect != 0);
        CHECK(family_away_start(id));
        CHECK_EQ(family_loss_daily(), 0);
        CHECK_EQ(family_find(id)->flags & FAMILY_FL_NEGLECT, neglect);
        expect_spend_time_refused(id);
    }
}

static void check_spend_time_resident_at_home(int status)
{
    const int id = 1;
    int bond;
    UiDialogDebug dlg;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK(family_add(id, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    town_res(id)->status = status;
    town_res(id)->activity = ACT_HOME;
    town_res(id)->stat[STAT_SOCIAL] = 15;
    bond = family_bond(id);
    spend_time_together();
    CHECK_EQ(family_bond(id), bond + 1);
    CHECK_EQ(town_res(id)->stat[STAT_SOCIAL], 21);
    CHECK_EQ(family_find(id)->spare, 1);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && dlg.text[0]);
    if (status == RES_GHOST) CHECK(strstr(dlg.text, "Being dead is chill"));
}

TEST(fp_family_spend_time_cares_for_resident_at_home)
{
    check_spend_time_resident_at_home(RES_ALIVE);
}

TEST(fp_family_spend_time_cares_for_ghost_at_home)
{
    check_spend_time_resident_at_home(RES_GHOST);
}

TEST(fp_family_spend_time_cares_for_pool_member_at_home)
{
    int id, bond;
    const char *toast;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    id = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Mochi", PRONOUN_THEY);
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK_EQ(family_loss_daily(), 0);
    CHECK(family_find(id)->flags & FAMILY_FL_NEGLECT);
    bond = family_bond(id);
    spend_time_together();
    CHECK_EQ(family_bond(id), bond + 1);
    CHECK_EQ(family_find(id)->flags & FAMILY_FL_NEGLECT, 0);
    CHECK_EQ(family_find(id)->spare, 1);
    toast = ui_toast_text(0);
    CHECK(toast && strstr(toast, "A little love goes a long way."));
}

static void open_family_time(void)
{
    UiDialogDebug dlg;
    fam_press(BTN_UP);
    fam_press(BTN_A);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "Family time"));
}

TEST(fp_family_meals_use_a_serving_per_guest_before_feeding_anyone)
{
    const int host = 1, out = 13;
    DoomoResident *home, *away;
    UiDialogDebug dlg;
    int child, bond, item;
    uint32_t meals;
    test_reset();
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    home = town_res(host); away = town_res(out);
    CHECK(family_add(host, FAMROLE_HOUSEMATE, 0) >= 0);
    CHECK(family_add(out, FAMROLE_SIBLING, 0) >= 0);
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 5u, "Mochi", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    home->activity = ACT_HOME; away->activity = ACT_BEACH;
    home->stat[STAT_HUNGER] = away->stat[STAT_HUNGER] = 20;
    bond = family_bond(child);
    meals = progress_get(PROG_MEALS_SERVED);
    for (item = ITEM_NONE + 1; item < ITEM_COUNT; item++)
        if (doomo_items[item].category == ICAT_FOOD) inv_take(item, inv_count(item));
    inv_add(ITEM_PUDDING, 1);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    open_family_time();
    fam_press(BTN_A);                    /* Share a meal opens the pantry */
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "2 at the table"));
    fam_frames(0, 30);                  /* include the pantry choices after the prompt */
    family_shot("servings");
    fam_press(BTN_A);                    /* one Pudding for two guests */
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "need 2 servings"));
    CHECK_EQ(inv_count(ITEM_PUDDING), 1);
    CHECK_EQ(home->stat[STAT_HUNGER], 20);
    CHECK_EQ(family_bond(child), bond);
    CHECK_EQ(progress_get(PROG_MEALS_SERVED), meals);
    fam_frames(0, 90);
    fam_press(BTN_A);                    /* dismiss the shortage message */
    CHECK(scene_top() == &SCENE_FAMILY);
    inv_add(ITEM_PUDDING, 1);
    fam_press(BTN_A);                    /* the dashboard cursor is still on Family time */
    fam_press(BTN_A);
    fam_press(BTN_A);
    CHECK_EQ(inv_count(ITEM_PUDDING), 0);
    CHECK(home->stat[STAT_HUNGER] > 20);
    CHECK_EQ(away->stat[STAT_HUNGER], 20);
    CHECK(family_bond(child) > bond);
    CHECK_EQ(progress_get(PROG_MEALS_SERVED), meals + 2);
    CHECK(save_game(1));
    CHECK(load_game(1));
    CHECK_EQ(inv_count(ITEM_PUDDING), 0);
    CHECK(town_res(host)->stat[STAT_HUNGER] > 20);
    CHECK(family_bond(child) > bond);
    CHECK_EQ(progress_get(PROG_MEALS_SERVED), meals + 2);
}

TEST(fp_family_quick_care_respects_presence_and_social_need)
{
    const int home_id = 1, away_id = 13;
    DoomoResident *home, *away;
    int child, bond, i;
    test_reset();
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK(family_add(home_id, FAMROLE_HOUSEMATE, 0) >= 0);
    CHECK(family_add(away_id, FAMROLE_SIBLING, 0) >= 0);
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 5u, "Mochi", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    if (child < FAMILY_POOL_FIRST) return;
    home = town_res(home_id); away = town_res(away_id);
    home->activity = ACT_HOME; away->activity = ACT_BEACH;
    for (i = 0; i < STAT_COUNT; i++) home->stat[i] = away->stat[i] = 100;
    home->stat[STAT_CORRUPTION] = away->stat[STAT_CORRUPTION] = 0;
    home->stat[STAT_HYGIENE] = 25; home->stat[STAT_SOCIAL] = 5;
    away->stat[STAT_HYGIENE] = 5; away->stat[STAT_SOCIAL] = 5;
    bond = family_bond(away_id);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    for (i = 0; i < family_count(); i++) fam_press(BTN_DOWN);
    fam_press(BTN_A);                    /* Care for everyone */
    fam_press(BTN_A);                    /* Quick care */
    CHECK(home->stat[STAT_SOCIAL] > 5);
    CHECK_EQ(home->stat[STAT_HYGIENE], 25);
    CHECK_EQ(away->stat[STAT_HYGIENE], 5);
    CHECK_EQ(away->stat[STAT_SOCIAL], 5);
    CHECK_EQ(family_bond(away_id), bond);
    CHECK(family_find(child)->spare);
}

TEST(fp_family_quick_care_helps_actionable_needs_and_explains_remaining_food)
{
    const int id = 1;
    DoomoResident *r;
    UiDialogDebug dlg;
    int i, items;
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    opt_set(OPT_TEXT_SPEED, 3);
    CHECK(family_add(id, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    r = town_res(id);
    r->activity = ACT_HOME;
    r->flags &= (uint8_t)~RF_TRAVELER;
    for (i = 0; i < STAT_COUNT; i++) r->stat[i] = 100;
    r->stat[STAT_CORRUPTION] = 0;
    r->stat[STAT_HUNGER] = 1;
    r->stat[STAT_HYGIENE] = 5;
    items = inv_total();
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_DOWN); fam_press(BTN_A); fam_press(BTN_A);
    CHECK_EQ(r->stat[STAT_HYGIENE], 100);
    CHECK_EQ(r->stat[STAT_HUNGER], 1);
    CHECK_EQ(inv_total(), items);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "food"));
}

TEST(fp_family_availability_and_care_feedback_fit_both_layouts)
{
    int w = nat_w, h = nat_h, wide, i;
    for (wide = 0; wide < 2; wide++) {
        UiDialogDebug dlg;
        nat_w = wide ? 320 : 240; nat_h = wide ? 240 : 160;
        test_reset();
        town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
        sim_init();
        opt_set(OPT_TEXT_SPEED, 3);
        for (i = 1; i <= 3; i++) {
            DoomoResident *r = town_res(i);
            CHECK(family_add(i, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
            r->flags &= (uint8_t)~RF_TRAVELER;
            r->activity = ACT_HOME;
            memcpy(r->name, "ABCDEFGHIJK", DOOMO_NAME_LEN);
        }
        town_res(1)->flags |= RF_TRAVELER;
        town_res(2)->activity = ACT_SLEEPING;
        for (i = 0; i < STAT_COUNT; i++) town_res(3)->stat[i] = 100;
        town_res(3)->stat[STAT_CORRUPTION] = 0;
        town_res(3)->stat[STAT_HUNGER] = 1;
        town_res(3)->stat[STAT_HYGIENE] = 5;
        scene_set(&SCENE_TITLE, 0); scene_push(&SCENE_FAMILY, 0);
        fam_frames(0, 3);
        family_shot("availability");
        open_care_option(0);
        CHECK_EQ(town_res(3)->stat[STAT_HYGIENE], 100);
        CHECK_EQ(town_res(3)->stat[STAT_HUNGER], 1);
        ui_dialog_debug(&dlg);
        CHECK(dlg.text && strstr(dlg.text, "food"));
        CHECK_EQ(dlg.shown, strlen(dlg.text));
        family_shot("quick-care");
        open_care_option(2);
        ui_dialog_debug(&dlg);
        CHECK(dlg.text && strstr(dlg.text, "Share a meal."));
        CHECK_EQ(dlg.shown, strlen(dlg.text));
        family_shot("care-report");
    }
    nat_w = w; nat_h = h;
}

TEST(fp_family_group_activities_leave_travellers_and_the_pantry_untouched)
{
    const int id = 1;
    DoomoResident before;
    int activity, items, bond;
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    opt_set(OPT_TEXT_SPEED, 3);
    CHECK(family_add(id, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    town_res(id)->activity = ACT_HOME;
    town_res(id)->flags |= RF_TRAVELER;
    town_res(id)->stat[STAT_HUNGER] = town_res(id)->stat[STAT_SOCIAL] = 5;
    inv_add(ITEM_CUPCAKE, 3);
    before = *town_res(id); items = inv_total(); bond = family_bond(id);
    open_care_option(0);
    CHECK(!memcmp(&before, town_res(id), sizeof before));
    for (activity = 0; activity < 4; activity++) {
        int i;
        scene_set(&SCENE_TITLE, 0); scene_push(&SCENE_FAMILY, 0);
        fam_frames(0, 3);
        open_family_time();
        for (i = 0; i < activity; i++) fam_press(BTN_DOWN);
        fam_press(BTN_A);
        CHECK(!memcmp(&before, town_res(id), sizeof before));
        CHECK_EQ(inv_total(), items);
        CHECK_EQ(family_bond(id), bond);
        CHECK_EQ(family_find(id)->spare, 0);
    }
}

TEST(fp_family_helping_trips_confirm_cancel_and_restore_without_rewards)
{
    int w = nat_w, h = nat_h, wide;
    for (wide = 0; wide < 2; wide++) {
        UiDialogDebug dlg;
        DoomoRng rng;
        uint32_t money, day;
        int id, items;
        nat_w = wide ? 320 : 240; nat_h = wide ? 240 : 160;
        test_reset();
        town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
        sim_init();
        doomo_town.story.chapter = STORY_CH_DONE;
        opt_set(OPT_TEXT_SPEED, 3);
        id = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "ABCDEFGHIJK", PRONOUN_SHE);
        CHECK(id >= FAMILY_POOL_FIRST);
        family_bond_add(id, 2);
        money = doomo_town.money; items = inv_total(); day = doomo_town.day; rng = doomo_rng;
        open_care_option(4);
        ui_dialog_debug(&dlg);
        CHECK(dlg.text && strstr(dlg.text, "until tomorrow"));
        CHECK_EQ(family_away_id(), -1);
        family_shot("helper-choice");
        fam_press(BTN_A);
        CHECK(scene_top() == &SCENE_CONFIRM);
        family_shot("helper-confirm");
        fam_press(BTN_A);                  /* No is selected by default. */
        CHECK_EQ(family_away_id(), -1);
        open_care_option(4); fam_press(BTN_A); fam_press(BTN_LEFT);
        fam_frames(BTN_A, 20); fam_frames(0, 30); /* a held confirmation sends only once */
        CHECK_EQ(family_away_id(), id);
        CHECK_EQ(doomo_town.money, money); CHECK_EQ(inv_total(), items);
        CHECK_EQ(doomo_town.day, day);
        CHECK(!memcmp(&rng, &doomo_rng, sizeof rng));
        CHECK(save_game(1));
        CHECK(family_away_cancel(id));
        CHECK(load_game(1));
        CHECK_EQ(family_away_id(), id);
        open_care_option(4);
        ui_dialog_debug(&dlg);
        CHECK(dlg.text && strstr(dlg.text, "ABCDEFGHIJK is helping today."));
        family_shot("helper-away");
        fam_press(BTN_B);                  /* Reading or dismissing keeps the trip. */
        CHECK_EQ(family_away_id(), id);
        open_care_option(4); fam_press(BTN_A);
        CHECK(scene_top() == &SCENE_CONFIRM);
        family_shot("helper-cancel");
        fam_press(BTN_A);                  /* Declining recall also keeps the trip. */
        CHECK_EQ(family_away_id(), id);
        open_care_option(4); fam_press(BTN_A); fam_press(BTN_LEFT); fam_press(BTN_A);
        CHECK_EQ(family_away_id(), -1);
        CHECK_EQ(doomo_town.money, money); CHECK_EQ(inv_total(), items);
        CHECK_EQ(doomo_town.day, day);
        CHECK(!family_away_return());
        CHECK(save_game(1)); CHECK(load_game(1));
        CHECK_EQ(family_away_id(), -1);
        CHECK_EQ(family_count(), 1);
        CHECK_STR(family_identity(id)->name, "ABCDEFGHIJK");
        plat_save_erase(1);
    }
    nat_w = w; nat_h = h;
}

TEST(fp_family_helping_rechecks_presence_after_confirmation)
{
    const int id = 1;
    UiDialogDebug dlg;
    uint32_t money;
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    doomo_town.story.chapter = STORY_CH_DONE;
    opt_set(OPT_TEXT_SPEED, 3);
    resident_set_stage(town_res(id), LIFE_ADULT);
    CHECK(family_add(id, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    family_bond_add(id, 12);
    town_res(id)->activity = ACT_HOME;
    town_res(id)->flags &= (uint8_t)~RF_TRAVELER;
    money = doomo_town.money;
    open_care_option(4); fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_CONFIRM);
    town_res(id)->flags |= RF_TRAVELER;
    fam_press(BTN_LEFT); fam_press(BTN_A);
    CHECK_EQ(family_away_id(), -1);
    CHECK_EQ(doomo_town.money, money);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "can't leave"));
}

TEST(fp_family_helping_refuses_a_replaced_member_in_choice_or_confirmation)
{
    int id, phase;
    for (phase = 0; phase < 2; phase++) {
        uint16_t stamp;
        test_reset();
        town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
        sim_init();
        family_clear();
        opt_set(OPT_TEXT_SPEED, 3);
        id = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
        CHECK(id >= FAMILY_POOL_FIRST);
        if (id < FAMILY_POOL_FIRST) return;
        family_bond_add(id, 2);
        stamp = family_member_stamp(id);
        open_care_option(4);
        CHECK(scene_top() == &SCENE_DIALOG);
        if (phase) {
            fam_press(BTN_A);
            CHECK(scene_top() == &SCENE_CONFIRM);
        }
        CHECK(family_remove(id));
        CHECK_EQ(family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Pip", PRONOUN_IT), id);
        family_bond_add(id, 2);
        CHECK(family_member_stamp(id) != stamp);
        CHECK(family_away_ready(id));
        if (phase) fam_press(BTN_LEFT);
        fam_press(BTN_A);
        CHECK_EQ(family_away_id(), -1);
        CHECK(scene_top() == &SCENE_FAMILY);
    }
}

TEST(fp_family_recall_refuses_a_new_trip_by_the_same_helper)
{
    int id;
    uint16_t stamp;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    opt_set(OPT_TEXT_SPEED, 3);
    id = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
    CHECK(id >= FAMILY_POOL_FIRST);
    if (id < FAMILY_POOL_FIRST) return;
    family_bond_add(id, 2);
    CHECK(family_away_start(id));
    stamp = family_away_stamp();
    CHECK(stamp != 0);
    open_care_option(4);
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_CONFIRM);
    CHECK(family_away_cancel(id));
    CHECK_EQ(family_away_stamp(), 0);
    CHECK(family_away_start(id));
    CHECK(family_away_stamp() != stamp);
    fam_press(BTN_LEFT);
    fam_press(BTN_A);
    CHECK_EQ(family_away_id(), id);
    CHECK(scene_top() == &SCENE_FAMILY);
}

TEST(fp_family_helping_keeps_story_and_freewill_gates_and_supports_larger_households)
{
    UiDialogDebug dlg;
    int id[6], i;
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    opt_set(OPT_TEXT_SPEED, 3);
    unlock_grant_quiet(UL_LIFE_HOUSEHOLD_T1);
    for (i = 0; i < 6; i++) {
        id[i] = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u + (unsigned)i, NULL, -1);
        CHECK(id[i] >= FAMILY_POOL_FIRST);
        family_bond_add(id[i], 2);
    }
    open_care_option(4);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "finish the story"));
    CHECK_EQ(family_away_id(), -1);
    doomo_town.story.chapter = STORY_CH_DONE;
    family_freewill_set(FAMILY_WILL_OFF);
    open_care_option(4);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "Turn on Family free will"));
    family_freewill_set(FAMILY_WILL_NORMAL);
    open_care_option(4);
    for (i = 0; i < 4; i++) fam_press(BTN_DOWN);
    fam_press(BTN_A);                 /* More members... */
    fam_press(BTN_A);                 /* the fifth household member */
    CHECK(scene_top() == &SCENE_CONFIRM);
    fam_press(BTN_LEFT); fam_press(BTN_A);
    CHECK_EQ(family_away_id(), id[4]);
    open_care_option(3);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "Family free will: Normal"));
    fam_press(BTN_B);
    CHECK(scene_top() == &SCENE_FAMILY);
    CHECK_EQ(family_freewill_level(), FAMILY_WILL_NORMAL);
    CHECK_EQ(family_away_id(), id[4]);
    open_care_option(3); fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_CONFIRM);
    family_shot("free-will-recall");
    fam_press(BTN_A);                       /* Default No. Keep both settings and trip. */
    CHECK_EQ(family_freewill_level(), FAMILY_WILL_NORMAL);
    CHECK_EQ(family_away_id(), id[4]);
    open_care_option(3); fam_press(BTN_A);
    fam_press(BTN_LEFT); fam_press(BTN_A);  /* Explicitly end the trip. */
    CHECK_EQ(family_freewill_level(), FAMILY_WILL_OFF);
    CHECK_EQ(family_away_id(), -1);
}

static int picked_option;
static void track_pick(int c) { picked_option = c; }

TEST(fp_family_optional_back_skips_callback_and_keeps_queued_story_choice)
{
    static const char *const choices[] = { "First", "Second" };
    picked_option = -1;
    opt_set(OPT_TEXT_SPEED, 0);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    ui_menu_choice(-1, "A long optional menu question, still appearing.", choices, 2, track_pick);
    ui_choice(-1, "Required", choices, 2, track_pick);
    fam_frames(0, 1);
    fam_frames(BTN_A | BTN_B, 8);
    fam_frames(0, 30);
    CHECK_EQ(picked_option, -1);
    CHECK(scene_top() == &SCENE_DIALOG);
    fam_press(BTN_B);
    CHECK_EQ(picked_option, -1);
    CHECK(scene_top() == &SCENE_DIALOG);
    fam_press(BTN_DOWN); fam_press(BTN_A);
    CHECK_EQ(picked_option, 1);
    CHECK(scene_top() == &SCENE_FAMILY);
}

TEST(fp_family_stories_care_for_babies_and_game_night_uses_energy)
{
    const int host = 1;
    DoomoResident *r;
    int baby, bond;
    test_reset();
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK(family_add(host, FAMROLE_HOUSEMATE, 0) >= 0);
    baby = family_pool_add(FAMROLE_CHILD, LIFE_BABY, 5u, "Mochi", PRONOUN_THEY);
    CHECK(baby >= FAMILY_POOL_FIRST);
    bond = family_bond(baby);
    r = town_res(host);
    r->activity = ACT_HOME;
    r->stat[STAT_ENERGY] = 60;
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    open_family_time();
    fam_press(BTN_DOWN); fam_press(BTN_A);     /* Game night */
    CHECK(r->stat[STAT_ENERGY] < 60);
    CHECK_EQ(family_bond(baby), bond);
    CHECK(scene_top() == &SCENE_FAMILY);
    fam_press(BTN_A);
    fam_press(BTN_DOWN); fam_press(BTN_DOWN); fam_press(BTN_A);   /* Story time */
    CHECK(family_bond(baby) > bond);
}

TEST(fp_family_story_time_rotates_compact_stories_for_each_audience)
{
    char stories[16][112];
    int audience, i, j;
    for (audience = 0; audience < 2; audience++) {
        UiDialogDebug dlg;
        test_reset();
        town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
        sim_init();
        opt_set(OPT_TEXT_SPEED, 3);
        CHECK(family_pool_add(FAMROLE_CHILD, audience ? LIFE_CHILD : LIFE_TEEN,
                              5u, "Mochi", PRONOUN_THEY) >= FAMILY_POOL_FIRST);
        scene_set(&SCENE_TITLE, 0);
        scene_push(&SCENE_FAMILY, 0);
        fam_frames(0, 3);
        open_family_time();
        for (i = 8 * audience; i < 8 * (audience + 1); i++) {
            fam_press(BTN_DOWN); fam_press(BTN_DOWN); fam_press(BTN_A);
            ui_dialog_debug(&dlg);
            CHECK(dlg.text && dlg.text[0]);
            if (!dlg.text) return;
            CHECK_EQ(dlg.shown, strlen(dlg.text));  /* fits the 240px box on one page */
            doomo_snprintf(stories[i], sizeof stories[i], "%s", dlg.text);
            for (j = 0; j < i; j++) CHECK_MSG(strcmp(stories[i], stories[j]) != 0, "story %d repeats %d", i, j);
            fam_press(BTN_A);
            CHECK(scene_top() == &SCENE_FAMILY);
            if (i + 1 < 8 * (audience + 1)) fam_press(BTN_A);
        }
    }
}

TEST(fp_family_game_night_includes_an_adult_housemate)
{
    int guest, bond;
    test_reset();
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    guest = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Mochi", PRONOUN_THEY);
    CHECK(guest >= FAMILY_POOL_FIRST);
    bond = family_bond(guest);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    open_family_time();
    fam_press(BTN_DOWN); fam_press(BTN_A);
    CHECK(family_bond(guest) > bond);
}

TEST(fp_family_member_menu_opens_talk_with_a_named_pool_child)
{
    TalkSceneDebug talk;
    int child;
    test_reset();
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 5u, "Mochi", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_A);                     /* Mochi's menu */
    fam_press(BTN_UP);                    /* Never mind must still be reachable */
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_FAMILY);
    if (scene_top() != &SCENE_FAMILY) return;
    fam_press(BTN_A);
    fam_press(BTN_DOWN);                  /* Spend time together -> Talk to them */
    fam_press(BTN_A);
    CHECK(talk_scene_debug(&talk));
    CHECK_EQ(talk.to_id, child);
}

TEST(fp_family_group_chat_starts_with_the_people_at_home)
{
    const int present = 1, away = 13;
    TalkSceneDebug talk;
    int child;
    test_reset();
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK(family_add(present, FAMROLE_HOUSEMATE, 0) >= 0);
    CHECK(family_add(away, FAMROLE_SIBLING, 0) >= 0);
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 5u, "Mochi", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    resident_set_stage(town_res(present), LIFE_ADULT);
    town_res(present)->activity = ACT_HOME;
    town_res(away)->activity = ACT_BEACH;
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    open_family_time();
    fam_press(BTN_DOWN); fam_press(BTN_DOWN); fam_press(BTN_DOWN);
    fam_press(BTN_A);
    CHECK(talk_scene_debug(&talk));
    CHECK_EQ(talk.to_id, present);
    CHECK_EQ(talk.nparts, 2);
    CHECK_EQ(talk.ids[1], child);
}

static void pet_preview(void)
{
    /* The dashboard is on Add a member. */
    fam_press(BTN_A);
    fam_press(BTN_DOWN); fam_press(BTN_DOWN);
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_FAMILY);
}

TEST(fp_family_pet_preview_is_cancellable_and_saves_each_chosen_species)
{
    int kind, i, id;
    for (kind = 0; kind < FAMPET_COUNT; kind++) {
        test_reset();
        town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
        unlock_grant_quiet(UL_STORY_CH1_DONE);
        sim_init();
        opt_set(OPT_TEXT_SPEED, 3);
        scene_set(&SCENE_TITLE, 0);
        scene_push(&SCENE_FAMILY, 0);
        fam_frames(0, 3);
        fam_press(BTN_DOWN);
        pet_preview();
        if (!kind) {
            fam_press(BTN_UP); fam_press(BTN_LEFT); /* preview last kind */
            fam_press(BTN_B);
            CHECK_EQ(family_count(), 0);
            CHECK(scene_top() == &SCENE_FAMILY);
            pet_preview();                         /* first kind again */
        }
        for (i = 0; i < kind / 2; i++) fam_press(BTN_DOWN);
        if (kind % 2) fam_press(BTN_RIGHT);
        if (kind == FAMPET_HOUND) family_shot("pet-preview");
        fam_press(BTN_A);
        CHECK(scene_top() == &SCENE_TEXT_ENTRY);
        fam_press(BTN_A); fam_press(BTN_START);
        CHECK(scene_top() == &SCENE_DIALOG);
        CHECK_EQ(family_count(), 0);
        fam_press(BTN_DOWN); fam_press(BTN_A);
        CHECK_EQ(family_count(), 1);
        id = family_member(0);
        CHECK_EQ(family_pet_kind(id), kind);
        if (!family_identity(id)) return;
        CHECK_STR(family_identity(id)->name, "A");
        CHECK_EQ(family_identity(id)->pronoun, PRONOUN_SHE);
        CHECK(save_game(1));
        CHECK(load_game(1));
        CHECK_EQ(family_pet_kind(id), kind);
    }
}

TEST(fp_family_pet_care_shows_live_status_and_quick_play_counts_once)
{
    int w = nat_w, h = nat_h, wide;
    for (wide = 0; wide < 2; wide++) {
        int pet, mood, bond;
        UiDialogDebug dlg;
        nat_w = wide ? 320 : 240; nat_h = wide ? 240 : 160;
        test_reset();
        town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
        sim_init();
        opt_set(OPT_TEXT_SPEED, 3);
        unlock_grant_quiet(UL_LIFE_PET_UPLIFT);
        pet = family_pool_add(FAMROLE_PET, LIFE_ADULT, 1u, "ABCDEFGHIJK", PRONOUN_IT);
        CHECK(pet >= FAMILY_POOL_FIRST);
        doomo_town.day += 2;
        family_loss_daily(); family_loss_daily();
        CHECK(family_pet_hungry(pet));
        mood = family_mood(pet); bond = family_bond(pet);
        scene_set(&SCENE_TITLE, 0);
        scene_push(&SCENE_FAMILY, 0);
        fam_frames(0, 3);
        fam_press(BTN_A);
        ui_dialog_debug(&dlg);
        CHECK(dlg.text && strstr(dlg.text, "Fed 70%") && strstr(dlg.text, "Bond 3/15"));
        family_shot("pet-status");
        fam_press(BTN_UP); fam_press(BTN_A); /* Never mind */
        CHECK_EQ(family_bond(pet), bond);
        CHECK(family_pet_hungry(pet));
        open_care_option(0);
        CHECK_EQ(family_pet_fed(pet), 100);
        CHECK_EQ(family_bond(pet), bond + 1);
        CHECK_EQ(family_mood(pet), mood + 4); /* care +1 and Play +3 */
    }
    nat_w = w; nat_h = h;
}

TEST(fp_family_keeps_the_selected_housemate_and_care_row)
{
    int a, b, c;
    UiDialogDebug dlg;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    opt_set(OPT_TEXT_SPEED, 3);
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 6u, "Ben", PRONOUN_HE);
    CHECK(a >= FAMILY_POOL_FIRST && b >= FAMILY_POOL_FIRST);
    if (a < FAMILY_POOL_FIRST || b < FAMILY_POOL_FIRST) return;
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_DOWN); /* Ben */
    CHECK(family_remove(a)); /* Ann's row disappears before input */
    fam_press(BTN_A);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "Ben"));
    fam_press(BTN_UP);
    fam_press(BTN_A); /* Never mind */
    CHECK(scene_top() == &SCENE_FAMILY);
    fam_press(BTN_DOWN); /* Care for everyone */
    c = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 7u, "Cat", PRONOUN_THEY);
    CHECK(c >= FAMILY_POOL_FIRST);
    fam_press(BTN_A);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "Care for everyone"));
}

TEST(fp_family_dashboard_refuses_a_reused_slot_before_opening_a_menu)
{
    int id;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    opt_set(OPT_TEXT_SPEED, 3);
    id = family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
    CHECK(id >= FAMILY_POOL_FIRST);
    if (id < FAMILY_POOL_FIRST) return;
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    CHECK(family_remove(id));
    CHECK_EQ(family_pool_add(FAMROLE_PET, LIFE_ADULT, 6u, "Bud", PRONOUN_IT), id);
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_FAMILY);
    fam_press(BTN_A); /* replacement row now visible and explicitly selected */
    CHECK(scene_top() == &SCENE_DIALOG);
}

TEST(fp_family_member_confirmation_refuses_reused_slot)
{
    int old, replacement, bond;
    uint16_t stamp;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    opt_set(OPT_TEXT_SPEED, 3);
    old = family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
    CHECK(old >= FAMILY_POOL_FIRST);
    if (old < FAMILY_POOL_FIRST) return;
    stamp = family_member_stamp(old);
    CHECK(stamp != 0);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_DIALOG);
    CHECK(family_remove(old));
    CHECK_EQ(family_member_stamp(old), 0);
    /* Even a recreated pet with identical seed and name is a new entry. */
    replacement = family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
    CHECK_EQ(replacement, old);
    CHECK(family_member_stamp(replacement) != stamp);
    bond = family_bond(replacement);
    fam_press(BTN_A); /* stale Feed choice */
    CHECK_EQ(family_bond(replacement), bond);
    CHECK(scene_top() == &SCENE_FAMILY);
    fam_press(BTN_A); /* open the new pet's menu */
    fam_press(BTN_A); /* fresh Feed choice */
    CHECK_EQ(family_bond(replacement), bond + 1);
}

TEST(fp_family_member_confirmation_survives_unrelated_departure)
{
    int a, b, bond;
    uint16_t stamp;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    opt_set(OPT_TEXT_SPEED, 3);
    a = family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
    b = family_pool_add(FAMROLE_PET, LIFE_ADULT, 6u, "Bud", PRONOUN_IT);
    CHECK(a >= FAMILY_POOL_FIRST && b >= FAMILY_POOL_FIRST);
    if (a < FAMILY_POOL_FIRST || b < FAMILY_POOL_FIRST) return;
    stamp = family_member_stamp(b);
    bond = family_bond(b);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_DOWN);
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_DIALOG);
    CHECK(family_remove(a));
    CHECK_EQ(family_member_stamp(b), stamp);
    fam_press(BTN_A);
    CHECK_EQ(family_bond(b), bond + 1);
}

TEST(fp_family_memorial_flower_follows_the_open_record)
{
    int a, b, flowers;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    family_loss_clear();
    family_loss_set(1);
    opt_set(OPT_TEXT_SPEED, 3);
    a = family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Ann", PRONOUN_IT);
    b = family_pool_add(FAMROLE_PET, LIFE_ADULT, 6u, "Ben", PRONOUN_IT);
    CHECK(a >= FAMILY_POOL_FIRST && b >= FAMILY_POOL_FIRST);
    if (a < FAMILY_POOL_FIRST || b < FAMILY_POOL_FIRST) return;
    inv_add(ITEM_FLOWERS, 1);
    flowers = inv_count(ITEM_FLOWERS);
    CHECK(family_lose(a, FAMLOSS_AGE));
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_R);
    fam_press(BTN_A); /* open the first memorial */
    CHECK(scene_top() == &SCENE_DIALOG);
    if (scene_top() != &SCENE_DIALOG) return;
    CHECK(family_lose(b, FAMLOSS_AGE)); /* a newer record shifts the index */
    CHECK_EQ(family_memorial_count(), 2);
    fam_press(BTN_A);
    CHECK_EQ(family_memorial(0)->id, b);
    CHECK_EQ(family_memorial(1)->id, a);
    CHECK_EQ(family_memorial_flowers(0), 0);
    CHECK_EQ(family_memorial_flowers(1), 1);
    CHECK_EQ(inv_count(ITEM_FLOWERS), flowers - 1);
}

TEST(fp_family_memorial_focus_distinguishes_identical_same_day_records)
{
    int id, flowers;
    uint32_t stamp;
    FamilyMemorial first;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    family_loss_clear();
    family_loss_set(1);
    opt_set(OPT_TEXT_SPEED, 3);
    id = family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
    CHECK(id >= FAMILY_POOL_FIRST);
    if (id < FAMILY_POOL_FIRST) return;
    CHECK(family_lose(id, FAMLOSS_AGE));
    if (!family_memorial_count()) return;
    first = *family_memorial(0);
    stamp = family_memorial_stamp(0);
    inv_add(ITEM_FLOWERS, 1);
    flowers = inv_count(ITEM_FLOWERS);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_R); /* highlight original memorial */
    CHECK_EQ(family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT), id);
    CHECK(family_lose(id, FAMLOSS_AGE)); /* same compact record bytes */
    CHECK_EQ(family_memorial_count(), 2);
    CHECK_EQ(memcmp(&first, family_memorial(0), sizeof first), 0);
    CHECK_EQ(family_memorial_index(stamp), 1);
    fam_press(BTN_A); /* keep the original selected record */
    CHECK(scene_top() == &SCENE_DIALOG);
    fam_press(BTN_A);
    CHECK_EQ(family_memorial_flowers(0), 0);
    CHECK_EQ(family_memorial_flowers(1), 1);
    CHECK_EQ(inv_count(ITEM_FLOWERS), flowers - 1);
}

TEST(fp_family_memorial_stamp_expires_at_eviction_and_load)
{
    int i, id;
    uint32_t first, newest, size;
    uint8_t before[FAMILY_LOSS_SZ_WORST], after[FAMILY_LOSS_SZ_WORST];
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    family_loss_clear();
    family_loss_set(1);
    id = family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT);
    CHECK(id >= FAMILY_POOL_FIRST);
    if (id < FAMILY_POOL_FIRST) return;
    CHECK(family_lose(id, FAMLOSS_AGE));
    first = family_memorial_stamp(0);
    CHECK(first != 0);
    for (i = 1; i <= FAMILY_MEMORIAL_MAX; ++i) {
        CHECK_EQ(family_pool_add(FAMROLE_PET, LIFE_ADULT, 5u, "Pip", PRONOUN_IT), id);
        CHECK(family_lose(id, FAMLOSS_AGE));
        CHECK_EQ(family_memorial_index(first), i < FAMILY_MEMORIAL_MAX ? i : -1);
    }
    CHECK_EQ(family_memorial_count(), FAMILY_MEMORIAL_MAX);
    newest = family_memorial_stamp(0);
    size = family_loss_save(before, sizeof before);
    CHECK_EQ_U(size, FAMILY_LOSS_SZ_WORST);
    CHECK(family_loss_load(before, size));
    CHECK_EQ(family_memorial_index(newest), -1);
    CHECK_EQ_U(family_loss_save(after, sizeof after), size);
    CHECK_EQ(memcmp(before, after, size), 0);
}

TEST(fp_family_page_jump_reaches_activities_and_returns_to_the_first_pet)
{
    int i;
    UiDialogDebug dlg;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    opt_set(OPT_TEXT_SPEED, 3);
    for (i = 0; i < 3; i++)
        CHECK(family_pool_add(FAMROLE_PET, LIFE_ADULT, (uint32_t)i, i ? "Bat" : "Dee", -1) >= FAMILY_POOL_FIRST);
    family_bond_add(family_member(0), 7);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_RIGHT); fam_press(BTN_RIGHT); /* last row of six on 240x160 */
    fam_press(BTN_A);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "Family time"));
    fam_press(BTN_UP); fam_press(BTN_A); /* Never mind */
    fam_press(BTN_LEFT); fam_press(BTN_LEFT);
    fam_press(BTN_A);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "Bond 10/15"));
}

TEST(fp_family_pet_menu_offers_the_uplift_only_once_unlocked)
{
    int pet, i;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    doomo_town.unlocks[UL_LIFE_HOUSEHOLD_T1 >> 3] &= (uint8_t)~(1u << (UL_LIFE_HOUSEHOLD_T1 & 7));
    doomo_town.unlocks[UL_LIFE_PET_UPLIFT >> 3] &= (uint8_t)~(1u << (UL_LIFE_PET_UPLIFT & 7));
    pet = family_pool_add(FAMROLE_PET, LIFE_ADULT, 6u, "Biscuit", -1);
    CHECK(pet >= FAMILY_POOL_FIRST);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    CHECK(scene_top() == &SCENE_FAMILY);
    /* locked: Feed, Play, Rename, Move out, Never mind (no Uplift row); UP wraps to "Never mind" */
    fam_press(BTN_A);                                    /* open the pet's menu */
    CHECK(scene_top() == &SCENE_DIALOG);
    fam_press(BTN_UP);
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_FAMILY);
    CHECK(family_role(pet) == FAMROLE_PET);
    /* unlocked and close: the menu has Uplift third; confirm it and the pet becomes a housemate */
    CHECK(family_tier_story_done() == HOUSEHOLD_TIER_GAME_DONE);
    family_bond_add(pet, 8);
    CHECK_EQ(family_uplift_check(pet), FAMUP_OK);
    fam_frames(0, 20);
    fam_press(BTN_A);                                    /* the pet's menu */
    CHECK(scene_top() == &SCENE_DIALOG);
    fam_press(BTN_DOWN); fam_press(BTN_DOWN);            /* Feed -> Play -> Uplift */
    fam_press(BTN_A);                                    /* "Uplift them?" */
    CHECK(scene_top() == &SCENE_CONFIRM);
    CHECK_EQ(family_role(pet), FAMROLE_PET);             /* nothing happens until Yes */
    fam_press(BTN_LEFT);                                 /* the default is No: move to Yes */
    fam_press(BTN_A);
    CHECK_EQ(family_role(pet), FAMROLE_HOUSEMATE);
    CHECK(family_uplifted_kind(pet) >= 0);
    for (i = 0; i < 3; i++) fam_frames(0, 30);           /* the toast runs out; the screen still draws */
    CHECK(scene_top() == &SCENE_FAMILY || scene_top() == &SCENE_DIALOG);
}

TEST(fp_family_adopt_wizard_names_a_child_without_a_partner)
{
    int id;
    UiDialogDebug dlg;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    sim_init();
    resident_set_stage(&doomo_town.player, LIFE_ADULT);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_FAMILY, 0);
    fam_frames(0, 3);
    fam_press(BTN_DOWN);                                 /* Add a member */
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_DIALOG);
    fam_press(BTN_UP); fam_press(BTN_UP);                  /* Never mind -> Adopt a child */
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_DIALOG);                  /* choose an age */
    fam_press(BTN_UP); fam_press(BTN_A);                  /* Never mind */
    CHECK(scene_top() == &SCENE_FAMILY);
    CHECK_EQ(family_count(), 0);

    fam_press(BTN_A);                                    /* open Add a member again */
    fam_press(BTN_UP); fam_press(BTN_UP); fam_press(BTN_A);
    fam_press(BTN_DOWN); fam_press(BTN_DOWN); fam_press(BTN_A); /* Baby -> Toddler -> Child */
    CHECK(scene_top() == &SCENE_TEXT_ENTRY);
    fam_press(BTN_A);                                    /* keyboard starts on A */
    fam_press(BTN_START);                                /* accept the name */
    CHECK(scene_top() == &SCENE_DIALOG);
    fam_press(BTN_DOWN); fam_press(BTN_A);                /* she/her */
    CHECK(scene_top() == &SCENE_FAMILY);
    CHECK_EQ(family_count(), 1);
    CHECK_EQ(family_count_role(FAMROLE_PARTNER), 0);
    id = family_member(0);
    CHECK_EQ(family_role(id), FAMROLE_CHILD);
    CHECK_EQ(family_find(id)->stage, LIFE_CHILD);
    CHECK_STR(family_identity(id)->name, "A");
    CHECK_EQ(family_identity(id)->pronoun, PRONOUN_SHE);
    /* The established post-add journey is UP, A to the newcomer.
     * Do not follow the displaced Add row after successful creation. */
    fam_press(BTN_UP);
    fam_press(BTN_A);
    CHECK(scene_top() == &SCENE_DIALOG);
    ui_dialog_debug(&dlg);
    CHECK(dlg.text && strstr(dlg.text, "A (Child)"));
}
