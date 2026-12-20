/* Rescue choices in the actual story VM. Exercise the care scene with
 * button input and the real deadline, including both assisted branches. */
#include "test.h"
#include "../src/story_int.h"
#include "../src/story_ch34.h"
#include "../src/overworld_int.h"
#include "../src/ui_internal.h"

static void frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); }
static void press(uint32_t b) { frame(b); frame(0); }

static void start(int beat)
{
    test_reset();
    story_debug_autowin(0);
    town_new(TOWN_STORY, 5288, TOWN_POP_PREMADE);
    sim_init();
    scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
    story_debug_jump(0, beat);
    frame(0);
}

static void second(void)
{
    int i;
    for (i = 0; i < 110; i++) frame(0);       /* let the question finish */
    press(BTN_DOWN);
    press(BTN_A);
}

TEST(story_rescue_lost_bunny_routes_survive_reload_and_return_at_the_factory)
{
    int route;
    for (route = 0; route < 3; route++) {  /* win, missed pulls, follow pet */
        int n, option = 0, miss = 0, pet = 0, fished = 0, reply = 0, factory = 0, before;
        start(BEAT_C1_BUNNY);
        story_debug_autowin(route == 0);
        before = town_res(ID_PIP)->level;
        story_trigger_ow(STORY_TAG_EVENT_BEACH);
        for (n = 0; n < 1500 && story_talking(); n++) {
            UiDialogDebug d;
            ui_dialog_debug(&d);
            if (scene_top() == &SCENE_STORY_MG) fished = 1;
            if (d.text && strstr(d.text, "How do you get") && route == 2 && !option) {
                second();
                option = 1;
                continue;
            }
            if (d.text && strstr(d.text, "surprised sock")) miss = 1;
            if (d.text && strstr(d.text, "shipwrecks")) pet = 1;
            press(BTN_A);                     /* early pulls lose the loop */
        }
        CHECK_EQ(fished, route == 1);
        CHECK_EQ(miss, route == 1);
        CHECK_EQ(pet, route != 0);
        CHECK_EQ(story_beat(), BEAT_C1_BUNNY_RETURN);
        CHECK_EQ(inv_count(ITEM_LOST_BUNNY), 1);
        CHECK(story_flag(SF_BUNNY_FOUND));
        ow_sync_to_save();
        CHECK(save_game(0));
        story_set_flag(SF_FLOPS_REELED, route != 0);
        CHECK(load_game(0));
        scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
        frame(0);
        CHECK_EQ(story_flag(SF_FLOPS_REELED), route == 0);
        story_interact_npc(ID_PIP);
        for (n = 0; n < 1000 && story_talking(); n++) {
            UiDialogDebug d;
            ui_dialog_debug(&d);
            if (d.text && strstr(d.text, route ? "Patrol report" : "keep the line")) reply = 1;
            press(BTN_A);
        }
        CHECK(reply);
        CHECK_EQ(story_beat(), BEAT_C1_FRIENDS);
        CHECK_EQ(inv_count(ITEM_LOST_BUNNY), 0);
        CHECK_EQ(town_res(ID_PIP)->level, before + 4 + (route == 0));
        story_debug_jump(0, BEAT_C3_NESTS);
        story_set_step(1);
        story_conv(SCR_S33_BEACH, 0);
        for (n = 0; n < 1000 && story_talking(); n++) {
            UiDialogDebug d;
            ui_dialog_debug(&d);
            if (d.text && strstr(d.text, route ? "promotion" : "snapped")) factory = 1;
            press(BTN_A);
        }
        CHECK(factory);
    }
    story_debug_autowin(0);
}

/* Step under each deterministic throw before it arrives, with one release
 * frame between moves. Answer care requests after the beep. */
static uint32_t shield(int tick, int *lane)
{
    int throw_tick = tick - (tick % 40) + 10;
    int target = (int)(doomo_hash32((uint32_t)throw_tick * 2654435761u) % 3u);
    uint32_t b = tick % 90 == 50 ? BTN_A : 0;
    if (tick % 40 == 16 || tick % 40 == 19) {
        if (*lane < target) { (*lane)++; b |= BTN_RIGHT; }
        else if (*lane > target) { (*lane)--; b |= BTN_LEFT; }
    }
    return b;
}

TEST(story_rescue_underbelly_boss_calm_and_assists_both_save_the_pet)
{
    int route;
    for (route = 0; route < 5; route++) {
        int win = route == 0, held = route > 2, alternate = route == 2 || route == 4;
        int n, ticks = 0, lane = 1, picked = 0, response = 0, before, admission = 0;
        static const char *const reply[] = { "PLAYER CARE", "Two paws", "One little", "four spoons", "Nana laughs" };
        start(BEAT_EP4_5);
        story_set_step(2);                     /* Underbelly already cleared */
        story_set_flag(SF_HOUSE_HELD, held);
        before = town_res(ID_MAYOR)->level;
        story_interact_npc(ROSTER_ID_GRUMBLEGUTS);
        for (n = 0; n < 3500 && !story_episode_done(BEAT_EP4_5); n++) {
            UiDialogDebug d;
            if (scene_top() == &SCENE_PET) {
                ticks++;
                frame(win ? shield(ticks, &lane) : 0);
                continue;
            }
            ui_dialog_debug(&d);
            if (d.text && strstr(d.text, reply[route])) response = 1;
            if (d.text && strstr(d.text, "That's mine.")) admission = 1;
            if (d.text && alternate && !picked && strstr(d.text, held ? "leaves a gap" : "braces the pipe")) {
                second();
                picked = 1;
                continue;
            }
            press(BTN_A);
        }
        CHECK_MSG(ticks > 0 && (win ? ticks < 900 : ticks >= 900), "route %d: %d pet ticks", route, ticks);
        CHECK_EQ(pet_rescue_calm(), win);
        CHECK_EQ(picked, alternate);
        CHECK_MSG(response && admission, "route %d: rescue %d, Mayor %d", route, response, admission);
        CHECK_EQ(town_res(ID_MAYOR)->level, before + win);
        CHECK_EQ(ch34_episode(), BEAT_F4);
        CHECK(pet_exists() && story_flag(SF_PET_HORNS));
        scene_push(&SCENE_PET, 0);
        CHECK_EQ(pet_rescue_calm(), 0);
        scene_pop();
    }
}
