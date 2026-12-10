/* Shared homes are saved relationships with a playable home, not a second
 * resident table. Exercise encounters, advice, persistence and real scenes. */
#include "test.h"
#include "doomo/family.h"
#include "doomo/playas.h"
#include "doomo/lang.h"
#include "doomo/unlock_ids.h"
#include "../src/sim_int.h"
#include "../src/home_int.h"
#include "../src/fp_int.h"
#include "../gen/furn_ids.h"

int test_home_room_actor_count(void);

static void pair(void)
{
    int id;
    town_new(TOWN_FREEPLAY, 123, TOWN_POP_EMPTY);
    for (id = 10; id <= 12; id++) {
        DoomoResident *r = test_res(id);
        resident_generate(r, 112u + (unsigned)id);
        r->status = RES_ALIVE;
        r->activity = ACT_CAFE;
        r->flags &= (uint8_t)~RF_TRAVELER;
        resident_set_stage(r, LIFE_ADULT);
    }
    memcpy(town_res(10)->name, "Moss", 5);
    memcpy(town_res(11)->name, "Pip", 4);
    rel_adjust(10, 11, 80);
    sim_init();
    town_res(10)->activity = town_res(11)->activity = ACT_CAFE;
}

static int make_home(void)
{
    int day;
    for (day = 1; day <= 300; day++) {
        doomo_town.day = (uint32_t)day;
        if (family_shared_encounter(10, 11)) return day;
    }
    return 0;
}

static void frame(uint32_t pad)
{
    plat_begin_frame(); doomo_frame(pad); plat_end_frame();
}
static void press(uint32_t pad) { frame(pad); frame(0); }
static void dialogs(void)
{
    int n = 0;
    while (scene_top() == &SCENE_DIALOG && n++ < 80) press(BTN_A);
}

TEST(shared_home_chance_forms_without_story_unlock_or_moving_people)
{
    DoomoResident before[2];
    uint16_t ids[2] = { 0xFFFFu, 0xFFFFu };
    DoomoRng rng;
    int day, news;
    pair();
    CHECK(!family_creation_unlocked());
    before[0] = *town_res(10); before[1] = *town_res(11);
    rng = doomo_rng;
    day = make_home();
    CHECK(day > 0);
    CHECK_EQ(family_shared_owner(11), 10);
    CHECK_EQ(family_shared_partner(10), 11);
    CHECK_EQ(family_shared_members(11, ids, 2), 2);
    CHECK_EQ(ids[0], 10); CHECK_EQ(ids[1], 11);
    CHECK(!memcmp(&before[0], town_res(10), sizeof before[0]));
    CHECK(!memcmp(&before[1], town_res(11), sizeof before[1]));
    CHECK(!memcmp(&rng, &doomo_rng, sizeof rng));
    CHECK_EQ(family_count(), 0);
    CHECK_EQ(sizeof(DoomoEdge), 6);
    news = sim_news_count();
    CHECK(news > 0);
    CHECK(strstr(sim_news(0), "Moss and Pip") != NULL);
    CHECK_EQ(family_shared_encounter(11, 10), 0);
    CHECK_EQ(family_shared_advise(11, 10, 1), FAMHOME_ALREADY);
    CHECK_EQ(sim_news_count(), news);
    CHECK(!family_creation_unlocked());
}

TEST(shared_home_requires_established_adults_in_a_real_venue)
{
    int day;
    pair();
    rel_find(10, 11)->value = 59;
    CHECK(!family_shared_eligible(10, 11));
    CHECK_EQ(family_shared_advise(10, 11, 1), FAMHOME_INELIGIBLE);
    rel_find(10, 11)->value = 80;
    resident_set_stage(town_res(11), LIFE_TEEN);
    CHECK(!family_shared_eligible(10, 11));
    resident_set_stage(town_res(11), LIFE_ADULT);
    CHECK(family_shared_eligible(10, 11));
    town_res(11)->activity = ACT_PARK;
    for (day = 0; day < 100; day++) {
        doomo_town.day = (uint32_t)day;
        CHECK_EQ(family_shared_encounter(10, 11), 0);
    }
    town_res(10)->activity = town_res(11)->activity = ACT_HOME;
    CHECK_EQ(family_shared_encounter(10, 11), 0);
    CHECK_EQ(family_shared_owner(11), 11);
    CHECK_EQ(family_shared_owner(-1), -1);
    CHECK_EQ(family_shared_members(DOOMO_PLAYER_ID, NULL, 0), 0);
    CHECK(family_add(10, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(!family_shared_eligible(10, 11));
}

TEST(shared_home_encounters_wait_for_travellers_to_return)
{
    int id, news;
    pair();
    CHECK(make_home() > 0);
    rel_find(10, 11)->kind &= (uint8_t)~REL_SHARED_HOME;
    news = sim_news_count();
    /* Reuse a consenting day: a matching activity is not a real meeting
     * while either resident is away. Their home plans can resume later. */
    for (id = 10; id <= 11; id++) {
        town_res(id)->flags |= RF_TRAVELER;
        CHECK_EQ(family_shared_encounter(10, 11), 0);
        CHECK_EQ(family_shared_encounter(11, 10), 0);
        CHECK_EQ(family_shared_partner(10), -1);
        CHECK_EQ(sim_news_count(), news);
        town_res(id)->flags &= (uint8_t)~RF_TRAVELER;
    }
    CHECK_EQ(family_shared_encounter(10, 11), 1);
    CHECK_EQ(family_shared_partner(10), 11);
}

TEST(shared_home_deliberate_advice_remains_available_while_away)
{
    pair();
    CHECK(make_home() > 0);
    rel_find(10, 11)->kind &= (uint8_t)~REL_SHARED_HOME;
    town_res(10)->flags |= RF_TRAVELER;
    town_res(11)->flags |= RF_TRAVELER;
    CHECK_EQ(family_shared_advise(10, 11, 0), FAMHOME_WAIT);
    CHECK(rel_find(10, 11)->kind & REL_HOME_WAIT);
    CHECK_EQ(family_shared_advise(11, 10, 1), FAMHOME_FORMED);
    CHECK_EQ(family_shared_partner(10), 11);
    CHECK(!(rel_find(10, 11)->kind & REL_HOME_WAIT));
}

TEST(shared_home_wait_and_daily_decision_survive_reload)
{
    int first, day, i;
    pair();
    CHECK_EQ(family_shared_advise(10, 11, 0), FAMHOME_WAIT);
    CHECK(rel_find(10, 11)->kind & REL_HOME_WAIT);
    CHECK(save_game(1));
    rel_find(10, 11)->kind &= (uint8_t)~REL_HOME_WAIT;
    CHECK(load_game(1));
    CHECK(rel_find(10, 11)->kind & REL_HOME_WAIT);
    for (day = 0; day < 100; day++) {
        doomo_town.day = (uint32_t)day;
        CHECK_EQ(family_shared_encounter(10, 11), 0);
    }
    /* Find a day when they want more time, then neither repeated advice
     * nor reloading may draw another result that same day. */
    for (day = 0; day < 100; day++) {
        doomo_town.day = (uint32_t)day;
        first = family_shared_advise(10, 11, 1);
        if (first == FAMHOME_THINKING) break;
        rel_find(10, 11)->kind &= (uint8_t)~REL_SHARED_HOME;
    }
    CHECK(day < 100);
    CHECK_EQ(first, FAMHOME_THINKING);
    CHECK(save_game(1));
    for (i = 0; i < 20; i++) CHECK_EQ(family_shared_advise(10, 11, 1), first);
    CHECK(load_game(1));
    CHECK_EQ(family_shared_advise(11, 10, 1), first);
    CHECK(!(rel_find(10, 11)->kind & REL_HOME_WAIT));
    plat_save_erase(1);
}

TEST(shared_home_saved_visit_has_both_members_and_one_generated_room)
{
    HomeRoom a, b;
    HomeVisit av, bv;
    int i;
    pair();
    CHECK(make_home() > 0);
    CHECK(save_game(1));
    rel_find(10, 11)->kind &= (uint8_t)~REL_SHARED_HOME;
    CHECK(load_game(1));
    CHECK_EQ(family_shared_partner(10), 11);
    memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
    CHECK(home_visit_gen(10, &a, &av));
    CHECK(home_visit_gen(11, &b, &bv));
    CHECK_EQ(av.id, 10); CHECK_EQ(bv.id, 10);
    CHECK(!memcmp(&a, &b, sizeof a));
    CHECK(!memcmp(&av, &bv, sizeof av));
    /* A cohabitant at the cafe keeps their actual schedule. */
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(11));
    for (i = 0; i < 24; i++) frame(0);
    CHECK_EQ(scene_top(), &SCENE_HOME);
    CHECK(home_visited(10));
    CHECK_EQ(test_home_room_actor_count(), 2);
    town_res(11)->activity = ACT_HOME;
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(11));
    for (i = 0; i < 24; i++) frame(0);
    CHECK_EQ(test_home_room_actor_count(), 3); /* avatar, owner, cohabitant */
    plat_save_erase(1);
}

static void played_home_member(int avatar)
{
    int door, i;
    pair();
    CHECK(make_home() > 0);
    town_res(10)->activity = town_res(11)->activity = ACT_HOME;
    if (avatar != PLAYAS_ID_HERO) {
        playas_new_life_arm();
        CHECK(playas_switch(avatar, PLAYAS_SWITCH_INSTANT));
    }
    for (door = 10; door <= 11; door++) {
        scene_set(&SCENE_HOME, HOME_ARG_VISIT(door));
        for (i = 0; i < 24; i++) frame(0);
        CHECK_EQ(scene_top(), &SCENE_HOME);
        /* Both doors share the room, but its owner or cohabitant must
         * appear only as the player when that resident is controlled. */
        CHECK_EQ(test_home_room_actor_count(), avatar == PLAYAS_ID_HERO ? 3 : 2);
        CHECK_EQ(family_shared_partner(10), 11);
        CHECK_EQ(home_visit_recent(0), 10);
    }
}

TEST(shared_home_play_as_owner_does_not_draw_a_second_host)
{
    played_home_member(10);
}

TEST(shared_home_play_as_cohabitant_does_not_draw_a_second_resident)
{
    played_home_member(11);
}

TEST(shared_home_visitor_still_sees_both_present_members)
{
    played_home_member(PLAYAS_ID_HERO);
}

TEST(shared_home_visits_preserve_away_and_dead_member_visibility)
{
    int i;
    pair();
    CHECK(make_home() > 0);
    town_res(10)->activity = town_res(11)->activity = ACT_HOME;
    town_res(10)->flags |= RF_TRAVELER;
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(11));
    for (i = 0; i < 24; i++) frame(0);
    CHECK_EQ(test_home_room_actor_count(), 2); /* visitor and cohabitant */
    town_res(11)->flags |= RF_TRAVELER;
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(10));
    for (i = 0; i < 24; i++) frame(0);
    CHECK_EQ(test_home_room_actor_count(), 1);
    town_res(10)->flags &= (uint8_t)~RF_TRAVELER;
    town_res(11)->status = RES_DEAD;
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(10));
    for (i = 0; i < 24; i++) frame(0);
    CHECK_EQ(test_home_room_actor_count(), 2); /* visitor and living resident */
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(11));
    for (i = 0; i < 24; i++) frame(0);
    CHECK_EQ(test_home_room_actor_count(), 1); /* the sealed room */
}

static int fitting_gift(const HomeRoom *room, int room_id, int *furn, int *x, int *y)
{
    int f, xx, yy;
    for (f = 1; f < FURN_MAX && f < 512; f++) {
        const DoomoFurn *def = home_furn(f);
        if (!def || (def->flags2 & (FF_PORTAL | FF_FIXED))) continue;
        for (yy = 1; yy < HR_D(room); yy++) for (xx = 1; xx < HR_W(room); xx++) {
            if (home_fit(room, room_id, f, xx, yy, 0, -1, NULL) != HPR_OK) continue;
            *furn = f; *x = xx; *y = yy;
            return 1;
        }
    }
    return 0;
}

static int wanted_gift(const HomeRoom *room, int room_id, int id, int *furn, int *x, int *y)
{
    uint8_t wants[3];
    int f, xx, yy;
    home_visit_wants(id, wants);
    for (f = 1; f < FURN_MAX && f < 512; f++) {
        const DoomoFurn *def = home_furn(f);
        if (!def || (def->flags2 & (FF_PORTAL | FF_FIXED)) || home_placed(f, NULL, -1)) continue;
        if (!home_visit_want_met(wants[0], town_res(id), f, -1) &&
            !home_visit_want_met(wants[1], town_res(id), f, -1) &&
            !home_visit_want_met(wants[2], town_res(id), f, -1)) continue;
        for (yy = 1; yy < HR_D(room); yy++) for (xx = 1; xx < HR_W(room); xx++) {
            if (home_fit(room, room_id, f, xx, yy, 0, -1, NULL) != HPR_OK) continue;
            *furn = f; *x = xx; *y = yy;
            return 1;
        }
    }
    return 0;
}

static void gift_through_shared_door(int id, int away, const char *name)
{
    HomeRoom room, other_room;
    HomeVisit visit, other_visit;
    uint8_t gifts[HOME_SZ_GIFTS];
    char path[600];
    const char *tag = name ? "-long" : away ? "-away" : "";
    int other = id == 10 ? 11 : 10, furn, x, y, cx, cy, i;
    pair();
    CHECK(make_home() > 0);
    home_reset();
    home_move_in();
    memset(home_state()->owned, 0, sizeof(home_state()->owned));
    town_res(10)->activity = town_res(11)->activity = ACT_HOME;
    town_res(10)->level = town_res(11)->level = 20;
    if (away) town_res(id)->flags |= RF_TRAVELER;
    if (name) {
        memcpy(town_res(id)->name, name, strlen(name) + 1);
        memcpy(town_res(other)->name, "Christopher", DOOMO_NAME_LEN);
        doomo_town.opt[OPT_LANGUAGE] = LANG_ES;
        doomo_town.opt[OPT_FONT_STYLE] = 1;
    }
    CHECK(home_visit_gen(id, &room, &visit));
    CHECK(home_visit_gen(other, &other_room, &other_visit));
    CHECK_EQ(visit.id, 10); CHECK_EQ(other_visit.id, 10);
    CHECK(!memcmp(&room, &other_room, sizeof(room)));
    CHECK(wanted_gift(&room, visit.room, id, &furn, &x, &y));
    CHECK(home_grant(furn));
    CHECK_EQ(home_owned(furn) - home_placed(furn, NULL, -1), 1);
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(id));
    for (i = 0; i < 96; i++) {
        frame(0);
        if (name && i == 56) {
            snprintf(path, sizeof(path), "%s/shared-gift-%d-long-entry-%dx%d.png", test_tmp_dir, id, nat_w, nat_h);
            CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 1));
        }
    }
    CHECK_EQ(test_home_room_actor_count(), away ? 2 : 3);
    press(BTN_START); press(BTN_A); /* Give a gift; only one spare item */
    snprintf(path, sizeof(path), "%s/shared-gift-%d%s-catalog-%dx%d.png", test_tmp_dir, id, tag, nat_w, nat_h);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 1));
    press(BTN_B); /* Reading the named recipient and cancelling spends nothing. */
    CHECK_EQ(home_visit_gift_count(id), 0);
    CHECK_EQ(home_visit_gift_count(other), 0);
    CHECK_EQ(home_owned(furn) - home_placed(furn, NULL, -1), 1);
    press(BTN_START); press(BTN_A);
    press(BTN_A);
    cx = HR_W(&room) / 2; cy = HR_D(&room) / 2;
    while (cx < x) { press(BTN_RIGHT); cx++; }
    while (cx > x) { press(BTN_LEFT); cx--; }
    while (cy < y) { press(BTN_DOWN); cy++; }
    while (cy > y) { press(BTN_UP); cy--; }
    snprintf(path, sizeof(path), "%s/shared-gift-%d%s-place-%dx%d.png", test_tmp_dir, id, tag, nat_w, nat_h);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 1));
    press(BTN_A);
    for (i = 0; i < 24; i++) frame(0);
    snprintf(path, sizeof(path), "%s/shared-gift-%d%s-thanks-%dx%d.png", test_tmp_dir, id, tag, nat_w, nat_h);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 1));
    CHECK_EQ(test_home_room_actor_count(), away ? 2 : 3);
    CHECK_EQ(home_visit_gift_count(id), 1);
    CHECK_EQ(home_visit_gift_count(other), 0);
    CHECK_EQ(town_res(id)->level, 28);
    CHECK_EQ(town_res(other)->level, 20);
    CHECK_EQ(home_owned(furn) - home_placed(furn, NULL, -1), 0);
    CHECK(!family_creation_unlocked());
    memcpy(gifts, home_state()->gifts, sizeof(gifts));
    CHECK(save_game(1));
    CHECK(load_game(1));
    CHECK(!memcmp(gifts, home_state()->gifts, sizeof(gifts)));
    CHECK_EQ(home_visit_gift_count(id), 1);
    CHECK_EQ(home_visit_gift_count(other), 0);
    CHECK_EQ(town_res(id)->level, 28);
    CHECK_EQ(town_res(other)->level, 20);
    CHECK(home_visit_gen(id, &room, &visit));
    CHECK(home_visit_gen(other, &other_room, &other_visit));
    CHECK(!memcmp(&room, &other_room, sizeof(room)));
    CHECK_EQ(visit.gifts, 1); CHECK_EQ(other_visit.gifts, 1);
    plat_save_erase(1);
}

TEST(shared_home_gift_visit_keeps_owner_recipient)
{
    gift_through_shared_door(10, 0, NULL);
}

TEST(shared_home_gift_visit_keeps_cohabitant_recipient)
{
    gift_through_shared_door(11, 0, NULL);
}

TEST(shared_home_gift_visit_keeps_cohabitant_recipient_at_320)
{
    int w = nat_w, h = nat_h;
    nat_w = 320; nat_h = 240;
    gift_through_shared_door(11, 0, NULL);
    nat_w = w; nat_h = h;
}

TEST(shared_home_gift_visit_leaves_present_for_away_cohabitant)
{
    gift_through_shared_door(11, 1, NULL);
}

TEST(shared_home_gift_visit_names_full_length_recipient_in_bold)
{
    int w = nat_w, h = nat_h;
    gift_through_shared_door(11, 0, "Maximillian");
    nat_w = 320; nat_h = 240;
    gift_through_shared_door(11, 0, "Maximillian");
    nat_w = w; nat_h = h;
}

TEST(shared_home_full_room_rejects_another_gift_without_spending_it)
{
    HomeRoom room;
    HomeVisit visit;
    uint8_t gifts[HOME_SZ_GIFTS];
    int n, furn, x, y, cx, cy, i;
    pair();
    CHECK(make_home() > 0);
    home_reset();
    home_move_in();
    memset(home_state()->owned, 0, sizeof(home_state()->owned));
    CHECK(home_visit_gen(10, &room, &visit));
    /* Build a legal room using real saved gifts. The room can fill before
     * the global gift ledger, while floor space remains for another item. */
    for (n = 0; n < HOME_GIFTS - 1 && room.nobj < HOME_OBJ_MAX; n++) {
        CHECK(fitting_gift(&room, visit.room, &furn, &x, &y));
        CHECK(home_grant(furn));
        CHECK(home_visit_gift(10, furn, x, y, 0, -1) >= 0);
        CHECK(home_visit_gen(10, &room, &visit));
    }
    CHECK_EQ(room.nobj, HOME_OBJ_MAX);
    CHECK(n < HOME_GIFTS);
    CHECK(fitting_gift(&room, visit.room, &furn, &x, &y));
    CHECK(home_grant(furn));
    CHECK_EQ(home_owned(furn) - home_placed(furn, NULL, -1), 1);
    memcpy(gifts, home_state()->gifts, sizeof(gifts));
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(10));
    for (i = 0; i < 24; i++) frame(0);
    press(BTN_START); press(BTN_A); press(BTN_A); /* Gift, then the only spare item */
    cx = HR_W(&room) / 2; cy = HR_D(&room) / 2;
    while (cx < x) { press(BTN_RIGHT); cx++; }
    while (cx > x) { press(BTN_LEFT); cx--; }
    while (cy < y) { press(BTN_DOWN); cy++; }
    while (cy > y) { press(BTN_UP); cy--; }
    press(BTN_A);
    CHECK_EQ(home_visit_gift_count(10), n);
    CHECK_EQ(home_owned(furn) - home_placed(furn, NULL, -1), 1);
    CHECK(!memcmp(gifts, home_state()->gifts, sizeof(gifts)));
}

TEST(shared_home_keeps_both_recipients_gifts_when_tiles_collide)
{
    HomeRoom a, b;
    HomeVisit av, bv;
    uint8_t saved[HOME_SZ_GIFTS], wants[3], after[3];
    int x, y, gx = -1, gy = -1, i, red = 0, mint = 0;
    pair();
    home_reset();
    home_move_in();
    CHECK(home_visit_gen(10, &a, &av));
    CHECK(home_visit_gen(11, &b, &bv));
    /* The pieces were in separate homes, so their original positions can
     * legitimately coincide when the owners decide to move together. */
    for (y = 1; y < 6 && gx < 0; y++) for (x = 1; x < 6 && gx < 0; x++)
        if (home_fit(&a, av.room, FURN_GARDEN_GNOME, x, y, 0, -1, NULL) == HPR_OK &&
            home_fit(&b, bv.room, FURN_GARDEN_GNOME, x, y, 0, -1, NULL) == HPR_OK) {
            gx = x; gy = y;
        }
    CHECK(gx >= 0);
    CHECK(home_grant(FURN_GARDEN_GNOME));
    CHECK(home_visit_gift(10, FURN_GARDEN_GNOME, gx, gy, 0, PAINT_CHERRY) >= 0);
    CHECK(home_grant(FURN_GARDEN_GNOME));
    CHECK(home_visit_gift(11, FURN_GARDEN_GNOME, gx, gy, 0, PAINT_MINT) >= 0);
    CHECK(home_visit_gen(10, &a, &av)); CHECK_EQ(av.gifts, 1);
    CHECK(home_visit_gen(11, &b, &bv)); CHECK_EQ(bv.gifts, 1);
    memcpy(saved, home_state()->gifts, sizeof(saved));
    CHECK(make_home() > 0);
    home_visit_wants(11, wants);
    CHECK(save_game(1));
    CHECK(load_game(1));
    CHECK(home_visit_gen(10, &a, &av));
    CHECK(home_visit_gen(11, &b, &bv));
    CHECK_EQ(av.gifts, 2); CHECK_EQ(bv.gifts, 2);
    CHECK(!memcmp(&a, &b, sizeof(a)));
    CHECK_EQ(home_visit_gift_count(10), 1);
    CHECK_EQ(home_visit_gift_count(11), 1);
    CHECK(!memcmp(saved, home_state()->gifts, sizeof(saved)));
    for (i = 0; i < a.nobj; i++) if (HO_FURN(&a.obj[i]) == FURN_GARDEN_GNOME) {
        red += (a.obj[i].pa & 31) == PAINT_CHERRY;
        mint += (a.obj[i].pa & 31) == PAINT_MINT;
    }
    CHECK_EQ(red, 1); CHECK_EQ(mint, 1);
    home_visit_wants(11, after);
    CHECK(!memcmp(wants, after, sizeof(wants)));
    /* Sharing changes the room, not who receives a gift's friendship. */
    town_res(10)->level = town_res(11)->level = 20;
    for (i = 1; i < FURN_MAX; i++)
        if (home_visit_want_met(wants[0], town_res(11), i, PAINT_BUBBLEGUM)) break;
    CHECK(i < FURN_MAX);
    CHECK(home_visit_thank(11, i, PAINT_BUBBLEGUM, NULL) != 0);
    CHECK_EQ(town_res(10)->level, 20);
    CHECK_EQ(town_res(11)->level, 28);
    plat_save_erase(1);
}

TEST(shared_home_visit_credits_each_resident_and_one_recent_home)
{
    pair();
    CHECK(make_home() > 0);
    CHECK(!home_visited(10)); CHECK(!home_visited(11));
    scene_set(&SCENE_HOME, HOME_ARG_VISIT(11));
    CHECK(home_visited(10)); CHECK(home_visited(11));
    CHECK(!home_visited(12));
    CHECK_EQ(home_visit_recent(0), 10);
    home_visit_log(11);
    CHECK_EQ(home_visit_recent(0), 10);
    CHECK_EQ(home_visit_recent(1), -1);
    /* A home formed before the first visit must not make the existing
     * all-residents achievement unreachable. */
    memset(home_state()->visited, 0, sizeof(home_state()->visited));
    for (int id = 0; id < DOOMO_LIVE_RESIDENTS; id++)
        home_state()->visited[id >> 3] |= (uint8_t)(1u << (id & 7));
    home_state()->visited[11 >> 3] &= (uint8_t)~(1u << (11 & 7));
    CHECK(!unlock_has(HUL_VISIT_1000));
    home_visit_log(10);
    CHECK(unlock_has(HUL_VISIT_1000));
}

TEST(shared_home_is_durable_under_eviction_and_casual_bond_changes)
{
    int a, b;
    pair();
    CHECK(make_home() > 0);
    rel_adjust(10, 11, -80);
    CHECK_EQ(rel_kind(10, 11), REL_ACQUAINTANCE);
    /* LIVE=500 requires real slots at both ends of each filler edge. */
    for (a = 20; a < 120; a++) {
        DoomoResident *r = test_res(a);
        CHECK(r);
        resident_generate(r, 500u + (unsigned)a);
        r->status = RES_ALIVE;
    }
    CHECK(test_res(800));
    CHECK(test_res(801));
    for (a = 20; a < 100 && doomo_town.edge_count < DOOMO_LIVE_EDGES; a++)
        for (b = a + 1; b < 120 && doomo_town.edge_count < DOOMO_LIVE_EDGES; b++)
            rel_get_or_add(a, b);
    CHECK_EQ(doomo_town.edge_count, DOOMO_LIVE_EDGES);
    CHECK(rel_get_or_add(800, 801) != NULL);
    CHECK_EQ(family_shared_partner(11), 10);
    rel_normalize();
    CHECK_EQ(family_shared_owner(11), 10);
    rel_adjust(10, 12, 90);
    CHECK(!family_shared_eligible(10, 12));
    CHECK(family_add(11, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK_EQ(family_shared_partner(10), -1);
    CHECK(rel_find(10, 11) != NULL); /* moving leaves the friendship intact */
}

TEST(shared_home_hourly_visit_builds_social_without_a_new_pass)
{
    pair();
    CHECK(make_home() > 0);
    town_res(10)->activity = town_res(11)->activity = ACT_HOME;
    town_res(10)->stat[STAT_SOCIAL] = town_res(11)->stat[STAT_SOCIAL] = 20;
    sim_s.edge_cursor = 0;
    sim_s.edge_credit = 60;
    sim_edges_step(1);
    CHECK_EQ(town_res(10)->stat[STAT_SOCIAL], 23);
    CHECK_EQ(town_res(11)->stat[STAT_SOCIAL], 23);
}

TEST(shared_home_hourly_care_waits_for_both_residents_to_return)
{
    int id;
    pair();
    CHECK(make_home() > 0);
    town_res(10)->activity = town_res(11)->activity = ACT_HOME;
    town_res(10)->stat[STAT_SOCIAL] = town_res(11)->stat[STAT_SOCIAL] = 20;
    for (id = 10; id <= 11; id++) {
        town_res(id)->flags |= RF_TRAVELER;
        sim_s.edge_cursor = 0;
        sim_s.edge_credit = 60;
        sim_edges_step(1);
        CHECK_EQ(town_res(10)->stat[STAT_SOCIAL], 20);
        CHECK_EQ(town_res(11)->stat[STAT_SOCIAL], 20);
        CHECK_EQ(family_shared_partner(10), 11);
        town_res(id)->flags &= (uint8_t)~RF_TRAVELER;
    }
    sim_s.edge_cursor = 0;
    sim_s.edge_credit = 60;
    sim_edges_step(1);
    CHECK_EQ(town_res(10)->stat[STAT_SOCIAL], 23);
    CHECK_EQ(town_res(11)->stat[STAT_SOCIAL], 23);
}

TEST(shared_home_friends_page_reaches_wait_advice_before_manual_unlock)
{
    int i;
    pair();
    opt_set(OPT_TEXT_SPEED, 3);
    scene_set(&SCENE_RESIDENT, 10);
    frame(0);
    press(BTN_R); press(BTN_R); /* Friends */
    press(BTN_SELECT);
    CHECK_EQ(scene_top(), &SCENE_DIALOG);
    for (i = 0; i < 30; i++) frame(0);
    press(BTN_DOWN);
    press(BTN_A);
    dialogs();
    CHECK(rel_find(10, 11)->kind & REL_HOME_WAIT);
    CHECK(!family_creation_unlocked());
}

TEST(shared_home_respects_free_will_off_and_silent_mode)
{
    int day, news;
    pair();
    family_freewill_set(FAMILY_WILL_OFF);
    CHECK_EQ(make_home(), 0);
    /* Advice is still a deliberate action while autonomy is off. */
    for (day = 1; day < 100; day++) {
        doomo_town.day = (uint32_t)day;
        if (family_shared_advise(10, 11, 1) == FAMHOME_FORMED) break;
    }
    CHECK(day < 100);
    pair();
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    news = sim_news_count();
    CHECK(make_home() > 0);
    CHECK_EQ(sim_news_count(), news);
}

TEST(shared_home_normalizes_overlap_and_an_age_edit_without_reassigning_ids)
{
    pair();
    rel_find(10, 11)->kind |= REL_SHARED_HOME;
    rel_adjust(11, 12, 80);
    rel_find(11, 12)->kind |= REL_SHARED_HOME;
    rel_normalize();
    CHECK_EQ(family_shared_partner(10), 11);
    CHECK_EQ(family_shared_partner(12), -1);
    resident_set_stage(town_res(11), LIFE_CHILD);
    CHECK_EQ(family_shared_partner(10), -1);
    sim_romance_sweep(11);
    CHECK(!(rel_find(10, 11)->kind & REL_SHARED_HOME));
    CHECK_EQ(town_count(-1), 3);
}

TEST(shared_home_player_household_membership_wins_after_import)
{
    DoomoResident before;
    int value;
    pair();
    CHECK(make_home() > 0);
    CHECK(family_add(10, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK_EQ(family_shared_partner(10), -1);
    value = rel_value(10, 11);
    before = *town_res(10);
    /* A stale/foreign edge must not give a member a second household. */
    rel_find(10, 11)->kind |= REL_SHARED_HOME;
    CHECK_EQ(family_shared_partner(10), -1);
    CHECK_EQ(family_shared_partner(11), -1);
    CHECK_EQ(family_shared_advise(10, 11, 1), FAMHOME_INELIGIBLE);
    CHECK(save_game(1));
    CHECK(load_game(1));
    CHECK(family_find(10) != NULL);
    CHECK_EQ(family_count(), 1);
    CHECK_EQ(family_shared_partner(10), -1);
    CHECK(!(rel_find(10, 11)->kind & REL_SHARED_HOME));
    CHECK_EQ(rel_value(10, 11), value);
    CHECK(!memcmp(&before, town_res(10), sizeof before));
    CHECK_EQ(town_count(-1), 3);
    plat_save_erase(1);
}

TEST(shared_home_rejected_move_keeps_both_neighbours_together)
{
    int i, value;
    pair();
    CHECK(make_home() > 0);
    value = rel_value(10, 11);
    CHECK_EQ(family_add(10, FAMROLE_PET, LIFE_ADULT), FAM_ERR_ROLE);
    CHECK_EQ(family_shared_partner(10), 11);
    for (i = 0; i < family_cap(); i++)
        CHECK(family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 70u + (unsigned)i, NULL, -1) >= 0);
    CHECK_EQ(family_add(10, FAMROLE_HOUSEMATE, LIFE_ADULT), FAM_ERR_FULL);
    CHECK_EQ(family_shared_partner(10), 11);
    CHECK_EQ(family_shared_partner(11), 10);
    CHECK_EQ(rel_value(10, 11), value);
}

TEST(shared_home_evening_still_processes_an_existing_proposal)
{
    int p;
    pair();
    CHECK(make_home() > 0);
    resident_set_romance(town_res(10), ROMANCE_ANY);
    resident_set_romance(town_res(11), ROMANCE_ANY);
    rel_set_kind(10, 11, REL_DATING);
    town_res(10)->activity = town_res(11)->activity = ACT_HOME;
    p = sim_problem_raise(10, PROB_PROPOSAL, 11, ITEM_RING);
    CHECK(p >= 0);
    sim_s.prob[p].age = 600;
    sim_s.edge_cursor = 0;
    sim_s.edge_credit = 60;
    sim_edges_step(1);
    CHECK_EQ(sim_s.stats.proposals, 1);
    CHECK_EQ(sim_problem_find(10, PROB_PROPOSAL), -1);
    CHECK_EQ(family_shared_partner(10), 11);
}
