/* test_levels2.c - LV10 (owner: levels): the skeleton every new level's tests grow from. Today it
 * covers the 7 existing levels; a level added to the list (LV_COUNT, later the LV0 registry) is
 * covered by the same loops with no new line here.
 *   - the autopilot (LVF_DEMO, through the real SCENE_BREACH) finishes every level at Plushie in
 *     Hell Breach and Time Trial mode within a tick cap, and the demo records nothing.
 *   - LEVELS2_SWEEP=1 (not in the normal run: 84 runs of up to 12 game minutes) plays the whole
 *     plan matrix (4 modes x Plushie / Normal / Ultra-Hellvile) and prints it: the autopilot does not
 *     finish every cell yet (the two challenge modes need a weapon choice it lacks; the Ultra-Hellvile
 *     and Normal cells of some levels stall); docs/LEVELS.md keeps the measured matrix. When the
 *     autopilot gets there (LV6), move the cell into the asserted set below.
 *   - tools/breach_scripts.py refuses to run when its list and LV_OLD_COUNT differ, so a level cannot
 *     ship without its generated scripts.
 * Add a level-specific block below when a level brings a mechanic. */
#include <stdlib.h>
#include "test.h"
#include "../src/levels_int.h"

static void frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); }

#define DEMO_CAP (30 * 60 * 12)          /* ticks: the autopilot's cap per run (12 game minutes) */

/* the demo of one level in one mode: the ticks it took, or -1 when it was still playing at the cap */
static int demo_run(int lv, int mode, int diff)
{
    int i;
    opt_set(OPT_DIFFICULTY, diff);
    opt_set(OPT_CHEAT_GOD_MODE, 1);
    rng_seed(&doomo_rng, 11 + lv);
    scene_set(&SCENE_TITLE, 0);
    frame(0);
    scene_push(&SCENE_BREACH, LV_ARG(lv, mode) | LVF_DEMO);
    for (i = 0; i < DEMO_CAP && scene_top() == &SCENE_BREACH; i++) frame(0);
    opt_set(OPT_CHEAT_GOD_MODE, 0);
    return scene_top() == &SCENE_BREACH ? -1 : i;
}

TEST(levels2_autopilot_finishes_every_level_at_plushie)
{
    int lv, mode;
    for (lv = 0; lv < LV_OLD_COUNT; lv++)
        for (mode = LVM_NORMAL; mode <= LVM_TIME_TRIAL; mode++) {
            int ticks = demo_run(lv, mode, DIFF_PLUSHIE);
            CHECK_MSG(ticks >= 0, "%s, %s: the autopilot is still playing after %d ticks",
                      lv_info[lv].title, lv_mode_names[mode], DEMO_CAP);
            CHECK_MSG(scene_top() == &SCENE_TITLE, "%s, %s: the demo did not return to the scene below",
                      lv_info[lv].title, lv_mode_names[mode]);
            CHECK_EQ(lv_rank(lv), RANK_NONE);                  /* a demo records nothing */
        }
    opt_set(OPT_DIFFICULTY, DIFF_NORMAL);
}

/* the whole matrix, printed (env LEVELS2_SWEEP=1): ticks to the exit, "-" when the cap hit first */
TEST(levels2_sweep)
{
    static const uint8_t diffs[3] = { DIFF_PLUSHIE, DIFF_NORMAL, DIFF_ULTRA_HELLVILE };
    int lv, mode, d, done = 0, total = 0;
    if (!getenv("LEVELS2_SWEEP")) return;
    for (lv = 0; lv < LV_OLD_COUNT; lv++) {
        printf("      %-18s", lv_info[lv].title);
        for (mode = 0; mode < LVM_COUNT; mode++)
            for (d = 0; d < 3; d++) {
                int t = demo_run(lv, mode, diffs[d]);
                total++;
                done += t >= 0;
                if (t >= 0) printf(" %5d", t); else printf("     -");
            }
        printf("\n");
    }
    printf("      autopilot finished %d of %d cells (modes: Hell Breach, Time Trial, Cute-Only, Brutal-Only; "
           "each at Plushie, Normal, Ultra)\n", done, total);
    opt_set(OPT_DIFFICULTY, DIFF_NORMAL);
}

/* Start the real Breach scene, including its controls card. Jump between
 * rooms for the fixture cases; movement, aiming, and A go through doomo_frame. */
static void buffet_play(void)
{
    int i;
    opt_set(OPT_CHEAT_GOD_MODE, 1);
    scene_set(&SCENE_BREACH, LV_ARG(LV_HB13, LVM_NORMAL));
    for (i = 0; i < 18; i++) frame(0);
    frame(BTN_A);
    frame(0);
}

static void buffet_face(int x, int y, int south_offset, int angle)
{
    doomo_player.x = INT2FIX(x * CELLU + CELLU / 2);
    doomo_player.y = INT2FIX(y * CELLU + CELLU / 2 + south_offset);
    doomo_player.z = INT2FIX(cw_floor(x, y));
    doomo_player.angle = (int16_t)angle;
    combat_px.vx = combat_px.vy = 0;
}

TEST(buffet_use_requires_a_facing_nearby_visible_fixture)
{
    const int north = 3072;
    int i;
    DoomoCell *lamp, *ball_pit;
    buffet_play();
    ball_pit = &doomo_map.cells[26 * doomo_map.w + 6];
    lamp = &doomo_map.cells[3 * doomo_map.w + 11];
    buffet_face(2, 31, 64, north);
    frame(BTN_A);
    CHECK(combat_ctl.fire_pressed);                 /* ordinary shot outside reach */
    CHECK(ball_pit->light > 2);
    frame(0);
    buffet_face(2, 31, 36, 1024);                   /* facing away */
    frame(BTN_A);
    CHECK(combat_ctl.fire_pressed);
    CHECK(ball_pit->light > 2);
    frame(0);
    buffet_face(2, 31, 62, north);
    for (i = 0; i < 6; i++) frame(BTN_UP);         /* walking alone leaves it on */
    CHECK(ball_pit->light > 2);
    frame(BTN_A | BTN_UP);
    CHECK_EQ(ball_pit->light, 2);
    CHECK(!combat_ctl.fire && combat_ctl.move == 1);
    CHECK_STR(combat_px.msg, "Ball pit breaker off");
    frame(BTN_A);
    CHECK(!combat_ctl.fire);                        /* holding use does not fire */
    frame(0);
    frame(BTN_A);
    CHECK(combat_ctl.fire_pressed);                 /* already used: A is shoot again */
    frame(0);

    buffet_face(11, 3, 42, north);
    lamp->wall = TEX_WOOD_WALL;                     /* live geometry blocks line of sight */
    frame(BTN_A);
    CHECK(combat_ctl.fire_pressed);
    CHECK(lamp->light > 2);
    frame(0);
    lamp->wall = 0;
    frame(DOOMO_INPUT_SYNTH_XY | BTN_SELECT | BTN_A);
    CHECK(combat_ctl.roll);                         /* handheld Select+A still rolls */
    CHECK(lamp->light > 2);
    frame(0);
    buffet_face(11, 3, 42, north);
    frame(BTN_A);
    CHECK_EQ(lamp->light, 2);
    CHECK_STR(combat_px.msg, "Spotlights out: 1/3");
}

TEST(buffet_stage_lights_count_once_in_any_order_and_reset_on_replay)
{
    int i;
    const int xs[] = {17, 5, 11};
    DoomoCell *stage;
    buffet_play();
    stage = &doomo_map.cells[5 * doomo_map.w];
    for (i = 0; i < 3; i++) {
        buffet_face(xs[i], 3, 35, 3072);
        CHECK(stage[xs[i]].light > 2);
        frame(BTN_A);
        CHECK_EQ(stage[xs[i]].light, 2);
        CHECK_STR(combat_px.msg, i == 0 ? "Spotlights out: 1/3" :
                  i == 1 ? "Spotlights out: 2/3" : "All three spotlights out!");
        frame(0);
        frame(BTN_A);
        CHECK(combat_ctl.fire_pressed);
        frame(0);
    }
    CHECK_EQ(map_door_open(&doomo_map, 4, 2), 0);   /* the band's kill group still opens the exit */
    buffet_play();
    buffet_face(11, 3, 35, 3072);
    CHECK(stage[11].light > 2);
    frame(BTN_A);
    CHECK_STR(combat_px.msg, "Spotlights out: 1/3");
}

TEST(buffet_breakers_control_only_their_authored_rooms)
{
    int i, j;
    const int fixture_x[] = {2, 14, 25}, fixture_y[] = {31, 22, 29};
    const int room_x[] = {6, 3, 23}, room_y[] = {26, 19, 27};
    const int box_x = fixture_x[0] * CELLU + CELLU / 2, box_y = fixture_y[0] * CELLU + CELLU / 2;
    const char *const names[] = {"Ball pit breaker off", "Dining hall breaker off", "Arcade breaker off"};
    opt_set(OPT_DIFFICULTY, DIFF_PLUSHIE);
    buffet_play();
    /* From the authored spawn, strafe north beside the lobby wall and
     * walk west past the gift shop. Every move to the first box is pad input. */
    for (i = 0; i < 30 && FIX2INT(doomo_player.y) > box_y + 26; i++) frame(BTN_RIGHT);
    for (i = 0; i < 400 && FIX2INT(doomo_player.x) > box_x + 41; i++) frame(BTN_UP | BTN_A);
    CHECK_MSG(FIX2INT(doomo_player.x) < box_x + 45 && FIX2INT(doomo_player.y) < box_y + 29,
              "lobby approach stopped at (%d, %d), heading %d",
              FIX2INT(doomo_player.x), FIX2INT(doomo_player.y), doomo_player.angle);
    CHECK(map_cell(&doomo_map, 6, 26)->light > 2); /* held fire while approaching */
    for (i = 0; i < 3; i++) {
        if (i) {
            /* Stage the two distant rooms on walkable floor west of each box. */
            buffet_face(fixture_x[i], fixture_y[i], 0, 0);
            doomo_player.x -= INT2FIX(36);
        }
        frame(0);
        CHECK(lv_buffet_prompt() != NULL);
        CHECK_STR(lv_buffet_prompt(), STR_ICON_A " Throw breaker");
        frame(BTN_A);
        CHECK_STR(combat_px.msg, names[i]);
        for (j = 0; j < 3; j++) {
            const DoomoCell *room = map_cell(&doomo_map, room_x[j], room_y[j]);
            CHECK((room->light == 2) == (j <= i));
        }
        CHECK(map_cell(&doomo_map, 11, 5)->light > 2);
    }
}
