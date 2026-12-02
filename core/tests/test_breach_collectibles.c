/* Authored collectible IDs, live pickups, and the BRCH records used on replay. */
#include "test.h"
#include "../src/levels_int.h"

static void frame(uint32_t buttons)
{
    plat_begin_frame();
    doomo_frame(buttons);
    plat_end_frame();
}

TEST(breach_collectible_lobby_walk_save_and_replay)
{
    static uint8_t image[256 * 1024];
    int i, ammo;
    uint32_t n;
    scene_set(&SCENE_BREACH, LV_ARG(LV_HB8, LVM_NORMAL));
    for (i = 0; i < 18; i++) frame(0);
    frame(BTN_A);
    ammo = combat_ammo(AMMO_CANDY);
    for (i = 0; i < 90 && FIX2INT(doomo_player.x) / CELLU < 8; i++) frame(BTN_UP);
    CHECK_EQ(FIX2INT(doomo_player.x) / CELLU, 8);
    for (i = 0; i < 4; i++) frame(BTN_UP);
    CHECK_EQ(lv_rec_collect(LV_HB8), 1);
    CHECK_EQ(combat_ammo(AMMO_CANDY), ammo);
    CHECK(combat_px.msg && strcmp(combat_px.msg, "Rubber ducks 1/12") == 0);
    n = save_serialize(image, sizeof(image));
    CHECK(n > 0);
    test_reset();
    CHECK_EQ(lv_rec_collect(LV_HB8), 0);
    CHECK(save_deserialize(image, n));
    CHECK_EQ(lv_rec_collect(LV_HB8), 1);
    combat_start_at(MAPID_STEAM_ROOM_PANIC, CGOAL_EXIT, 8, 31, 0);
    combat_tick();
    CHECK_EQ(combat_stats()->items, 0);  /* a saved duck does not turn back into ammo */
}

TEST(breach_collectible_every_authored_set)
{
    static const struct { int level, count; const char *complete; } sets[] = {
        { LV_HB8, 12, "Rubber ducks 12/12" }, { LV_HB9, 7, "Prayer cards 7/7" },
        { LV_HB11, 8, "Unsent letters 8/8" }, { LV_HB12, 10, "Chalk tallies 10/10" },
        { LV_HB13, 9, "Bandstand tapes 9/9" }
    };
    int i, j;
    opt_set(OPT_CHEAT_GOD_MODE, 1);
    for (i = 0; i < DOOMO_COUNTOF(sets); i++) {
        int lv = sets[i].level, count = 0, scrap = inv_count(ITEM_SCRAP);
        unsigned seen = 0;
        const DoomoMapExt *x;
        combat_start(lv_info[lv].map);
        x = map_ext_of(doomo_map.def);
        CHECK(x && x->tflags2);
        for (j = doomo_map.def->thing_count - 1; j >= 0; j--) {
            const DoomoThing *t = &doomo_map.def->things[j];
            if (!(x->tflags2[j] & THF2_COLLECT)) continue;
            CHECK(t->arg >= 1 && t->arg <= 16);
            CHECK(!(seen & (1u << (t->arg - 1))));
            seen |= 1u << (t->arg - 1);
            doomo_player.x = INT2FIX(t->x * CELLU + CELLU / 2);
            doomo_player.y = INT2FIX(t->y * CELLU + CELLU / 2);
            doomo_player.z = INT2FIX(cw_floor(t->x, t->y));
            combat_tick();
            CHECK_MSG(lv_rec_collect(lv) == seen, "%s, collectible %d", lv_info[lv].title, t->arg);
            count++;
        }
        CHECK_EQ(count, sets[i].count);
        CHECK_EQ(inv_count(ITEM_SCRAP), scrap);
        CHECK(combat_px.msg && strcmp(combat_px.msg, sets[i].complete) == 0);
    }
}

TEST(breach_collectible_demo_keeps_the_players_record)
{
    int i;
    scene_set(&SCENE_BREACH, LV_ARG(LV_HB8, LVM_NORMAL) | LVF_DEMO);
    for (i = 0; i < 83; i++) frame(0);
    doomo_player.x = INT2FIX(8 * CELLU + CELLU / 2);
    doomo_player.y = INT2FIX(31 * CELLU + CELLU / 2);
    frame(0);
    CHECK(combat_stats()->items >= 1);
    CHECK(combat_px.msg && strcmp(combat_px.msg, "Rubber ducks 1/12") == 0);
    CHECK_EQ(lv_rec_collect(LV_HB8), 0);
}

TEST(breach_collectible_best_secrets_survive_a_worse_clear)
{
    DoomoCombatStats stats = {0};
    LvScore score;
    stats.secrets = stats.secrets_total = 3;
    lv_finish(LV_HB13, LVM_NORMAL, &stats, &score, NULL);
    CHECK_EQ(lv_rec_secrets(LV_HB13), 3);
    stats.secrets = 1;
    lv_finish(LV_HB13, LVM_TIME_TRIAL, &stats, &score, NULL);
    CHECK_EQ(lv_rec_secrets(LV_HB13), 3);
    CHECK_EQ(lv_rec_secrets(LV_HB12), 0);
}

TEST(breach_collectible_dynamic_pickup_totals_and_slot_reuse)
{
    int i, slot, total;
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 0);
    actors_clear();
    total = combat_stats()->items_total;
    for (i = 0; i < ACTOR_MAX - 1; i++) CHECK_EQ(actor_alloc(0), i);
    slot = combat_spawn(THING_KEY_RED, 16, 22, 0);
    CHECK_EQ(slot, ACTOR_MAX - 1);
    CHECK_EQ(combat_stats()->items_total, total + 1);
    combat_tick();
    CHECK_EQ(doomo_player.keys, 1);
    CHECK_EQ(combat_stats()->items, 1);
    CHECK_EQ(actor_fx(SPR_SPARKLE, doomo_player.x, doomo_player.y, doomo_player.z, 3), slot);
    combat_tick();
    CHECK_EQ(combat_stats()->items, 1);
    for (i = 0; i < 20; i++) combat_tick();
    CHECK_EQ(combat_spawn(THING_KEY_BLUE, 16, 22, 0), slot);
    combat_tick();
    CHECK_EQ(doomo_player.keys, 3);
    CHECK_EQ(combat_stats()->items, 2);
}

TEST(breach_collectible_full_pickup_index_survives_middle_slot_reuse)
{
    int i, middle = ACTOR_MAX / 2;
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 0);
    actors_clear();
    for (i = 0; i < ACTOR_MAX; i++) CHECK_EQ(combat_spawn(THING_KEY_RED, 16, 22, 0), i);
    CHECK_EQ(actor_pickups.count, ACTOR_MAX);
    CHECK_EQ(combat_spawn(THING_KEY_BLUE, 16, 22, 0), -1);

    doomo_actors[middle].flags = 0;
    CHECK_EQ(actor_fx(SPR_SPARKLE, doomo_player.x, doomo_player.y, doomo_player.z, 3), middle);
    CHECK_EQ(actor_pickups.count, ACTOR_MAX - 1);
    doomo_actors[middle].flags = 0;
    CHECK_EQ(combat_spawn(THING_KEY_BLUE, 16, 22, 0), middle);
    CHECK_EQ(actor_pickups.count, ACTOR_MAX);
    for (i = 0; i < ACTOR_MAX; i++) CHECK_EQ(actor_pickups.slots[i], i);
    combat_tick();
    CHECK_EQ(doomo_player.keys, 3);
    CHECK_EQ(combat_stats()->items, ACTOR_MAX);
    CHECK_EQ(actor_pickups.count, 0);
}

TEST(breach_collectible_pickup_index_matches_every_loaded_map)
{
    int difficulty, density, map, i, k, maps = 0, slots = 0, pickups = 0;
    for (difficulty = DIFF_PLUSHIE; difficulty <= DIFF_ULTRA_HELLVILE; difficulty++) {
        opt_set(OPT_DIFFICULTY, difficulty);
        for (density = 0; density <= 2; density++) {
            opt_set(OPT_DEMON_DENSITY, density);
            for (map = 0; map < MAPID_COUNT; map++) {
                if (!doomo_maps[map]) continue;
                combat_start(map);
                k = 0;
                for (i = 0; i < actor_slot_limit(); i++) {
                    if (!(doomo_actors[i].flags & AF_PICKUP)) continue;
                    CHECK(k < actor_pickups.count);
                    CHECK_EQ(actor_pickups.slots[k++], i);
                    pickups++;
                }
                CHECK_EQ(k, actor_pickups.count);
                slots += actor_slot_limit();
                maps++;
            }
        }
    }
    printf("      %d map starts: %d pickup slots / %d occupied-slot scan positions\n",
           maps, pickups, slots);
}

TEST(breach_collectible_arena_supplies_only_refill_missing_pickups)
{
    int total;
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 16, 0);
    total = combat_stats()->items_total;
    actor_resupply_pickups();
    CHECK_EQ(combat_stats()->items_total, total);
    combat_tick();
    CHECK_EQ(doomo_player.armor, 50);
    actor_resupply_pickups();
    CHECK_EQ(combat_stats()->items_total, total + 1);
    actor_resupply_pickups();
    CHECK_EQ(combat_stats()->items_total, total + 1);
    combat_tick();
    CHECK_EQ(doomo_player.armor, 100);

    /* A retired slot reused ahead of two live pickups must be unlinked first. */
    actors_clear();
    CHECK_EQ(combat_spawn(THING_CANDY, 16, 16, 0), 0);
    CHECK_EQ(combat_spawn(THING_KEY_BLUE, 16, 16, 0), 1);
    CHECK_EQ(combat_spawn(THING_KEY_RED, 16, 16, 0), 2);
    doomo_actors[0].flags = 0;
    CHECK_EQ(actor_fx(SPR_SPARKLE, doomo_player.x, doomo_player.y, doomo_player.z, 3), 0);
    CHECK_EQ(actor_pickups.count, 2);
    CHECK_EQ(actor_pickups.slots[0], 1);
    CHECK_EQ(actor_pickups.slots[1], 2);
    combat_tick();
    CHECK_EQ(doomo_player.keys, 3);
    CHECK_STR(combat_px.msg, "Got the RED heart key!");
    CHECK_EQ(actor_pickups.count, 0);
}

TEST(breach_collectible_select_displays_saved_progress_at_both_sizes)
{
    int large;
    uint8_t before[320 * 10];
    lv_rec_set_cleared(LV_HB8);
    lv_rec_add_collect(LV_HB8, 1u << 11);
    for (large = 0; large < 2; large++) {
        int y = large ? 211 : 135;
        uint8_t *row;
        nat_w = large ? 320 : 240;
        nat_h = large ? 240 : 160;
        scene_set(&SCENE_LEVEL_SELECT, (LV_HB8 + 1) << 4);
        frame(0);
        row = nat_fb + (y - 1) * nat_w;
        memcpy(before, row, (size_t)nat_w * 10);
        /* Painting the expected glyphs again must leave the card identical. */
        ui_text_outline(8, y, "Rubber ducks 1/12", PAL_WHITE, PAL_BLACK);
        CHECK_MSG(!memcmp(before, row, (size_t)nat_w * 10), "collection row at %dx%d", nat_w, nat_h);
    }
    nat_w = 240;
    nat_h = 160;
}
