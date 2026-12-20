/* Real button edges through the shooter, independent of the pad driver. */
#include "test.h"
#include "../src/combat_int.h"

static void begin_response(void)
{
    combat_bot_fn = NULL;
    input_update(0);
    weld_default(&doomo_town.weapons[0], WFRAME_PISTOL, WSTYLE_CUTE);
    doomo_town.weapons[0].flags = WF_VALID;
    doomo_town.story.equipped = 0;
    combat_refill_ammo(100);
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 0);
    actors_clear();
    combat_px.raise = 0;
    doomo_player.on_ground = 1;
}

static void step_response(uint32_t keys)
{
    input_update(keys);
    combat_tick();
}

TEST(combat_response_roll_is_buffered_once_with_its_direction)
{
    int i;
    begin_response();
    combat_px.roll_cool = 4;
    step_response(BTN_X | BTN_DOWN);
    CHECK(!doomo_player.roll_timer);
    for (i = 0; i < 3; ++i) step_response(0);
    CHECK_EQ(doomo_player.roll_timer, 11);
    CHECK(combat_px.roll_dx < 0);
    for (i = 0; i < 30; ++i) step_response(0);
    CHECK(!doomo_player.roll_timer);
    combat_px.roll_cool = 9;
    step_response(BTN_X);
    for (i = 0; i < 9; ++i) step_response(0);
    CHECK(!doomo_player.roll_timer);
}

TEST(combat_response_hitstop_keeps_trigger_and_dodge)
{
    int i;
    begin_response();
    combat_px.hitstop = 2;
    step_response(BTN_X | BTN_A);
    step_response(0);
    CHECK(!doomo_player.roll_timer && combat_st.shots == 0);
    step_response(0);
    CHECK(doomo_player.roll_timer);
    CHECK_EQ(combat_st.shots, 1);
    for (i = 0; i < 12; ++i) step_response(0);
    CHECK_EQ(combat_st.shots, 1);
}

TEST(combat_response_partial_reload_cancels_without_spending_reserves)
{
    int reserve;
    begin_response();
    reserve = combat_ammo(combat_ws.ammo_type);
    combat_px.mag[0] = 3;
    combat_px.stand_still = 75;
    step_response(0);
    CHECK(combat_px.reload_t > 0);
    step_response(BTN_A);
    CHECK_EQ(combat_st.shots, 1);
    CHECK_EQ(combat_px.mag[0], 2);
    CHECK_EQ(combat_ammo(combat_ws.ammo_type), reserve);
    CHECK_EQ(combat_px.reload_t, 0);
    step_response(0);
    CHECK_EQ(combat_px.reload_t, 0);
}

TEST(combat_response_fast_reload_needs_a_fresh_press_and_conserves_ammo)
{
    int reserve, i;
    begin_response();
    reserve = combat_ammo(combat_ws.ammo_type);
    combat_px.mag[0] = 0;
    step_response(0);
    CHECK(combat_px.reload_t > 8);
    step_response(BTN_A);
    CHECK(!combat_st.shots && combat_px.reload_t);
    for (i = 0; i < combat_ws.reload && combat_px.reload_t > 4; ++i) step_response(BTN_A);
    CHECK_EQ(combat_px.reload_t, 4);
    CHECK_EQ(combat_st.shots, 0);
    CHECK_EQ(combat_ammo(combat_ws.ammo_type), reserve);
    step_response(0);
    step_response(BTN_A);
    CHECK_EQ(combat_px.reload_t, 0);
    CHECK_EQ(combat_st.shots, 1);
    CHECK_EQ(combat_ammo(combat_ws.ammo_type) + combat_px.mag[0], reserve - 1);
    for (i = 0; i < 12; ++i) step_response(0);
    CHECK_EQ(combat_st.shots, 1);
}

TEST(combat_response_reload_window_tracks_modified_weapons)
{
    int i;
    const int lengths[] = { 8, 29, 36, 200 };
    for (i = 0; i < 4; ++i) {
        int window;
        begin_response();
        combat_ws.reload = (uint8_t)lengths[i];
        window = combat_reload_window();
        CHECK(window >= 3 && window <= 12);
        combat_px.mag[0] = 0;
        combat_px.reload_t = window + 1;
        step_response(BTN_A);
        CHECK_EQ(combat_px.reload_t, window);
        CHECK_EQ(combat_st.shots, 0);
        step_response(0);
        step_response(BTN_A);
        CHECK_EQ(combat_px.reload_t, 0);
        CHECK_EQ(combat_st.shots, 1);
    }
}

TEST(combat_response_quick_reload_respects_a_charge_weapon)
{
    begin_response();
    combat_ws.charge = 12;
    combat_px.mag[0] = 0;
    combat_px.reload_t = combat_reload_window();
    step_response(BTN_A);
    CHECK_EQ(combat_px.reload_t, 0);
    CHECK_EQ(combat_px.charge_t, 1);
    CHECK_EQ(combat_st.shots, 0);
    step_response(0);
    CHECK_EQ(combat_st.shots, 1);
}
