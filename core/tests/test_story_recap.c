/* test_story_recap.c - what just happened and why (SP3; core/src/story_recap.c,
 * docs/design/story/STORY_SPINE_PLAN.md):
 *
 *  - every goal of the main story has a reason (a WHY_* string of its episode's
 *    pack), and the reason fits both places it is shown in: the dialogue box
 *    after "Last time: " and two lines of the quest log after "Why: ";
 *  - every episode has a number and a name, in Spanish too;
 *  - a new episode's card rises once, after the talking; a debug jump shows none;
 *  - a loaded story opens with one "Last time" line, and only a loaded one does;
 *  - and nothing of the game before goes on in it (story_session_reset).
 */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/lang.h"
#include "doomo/story_vm.h"
#include "doomo/txt.h"
#include "../src/story_int.h"
#include "../src/story_ch12.h"
#include "../src/story_ch34.h"
#include "../src/overworld_int.h"
#include "../src/ui_internal.h"

static void frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); }
static void frames(int n, uint32_t b) { while (n-- > 0) frame(b); }
static void press(uint32_t b) { frame(b); frame(0); }

/* everything that is being said, clicked away */
static void hush(void)
{
    int n;
    for (n = 0; n < 1500 && scene_depth() && (scene_top() != &SCENE_STORY || story_talking()); n++)
        frame(n % 6 == 0 ? BTN_A : 0);
}

static void story_at(uint32_t seed, int beat)
{
    hush();                                      /* the last story's script must not talk on in this one */
    vm_stop();
    test_reset();
    town_new(TOWN_STORY, seed, TOWN_POP_PREMADE);
    sim_init();
    scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
    story_debug_jump(story_beat_chapter(beat), beat);
}

static const char *box_text(void)
{
    static UiDialogDebug d;
    if (scene_top() != &SCENE_DIALOG) return "";
    ui_dialog_debug(&d);
    return d.text ? d.text : "";
}

/* the narrowest screen (GBA: 240 pixels): a box without a face, and the quest log's Story tab */
#define BOX_W   (240 - 8 - 20)
#define LOG_W   (240 - 12 - 20 - 9)

/* What some goals hang on besides the beat and its step. */
static void set_case(int k)
{
    switch (k) {
    case 1: story_set_flag(SF_NEST0, 1); break;                             /* Ep 3.3: a street won, its Breach open */
    case 2: story_set_flag(SF_NEST0, 0); story_set_flag(SF_RIVET_UPGRADE, 0); story_stry()->nests = 3; break;
    case 3:                                                                 /* Ep 4.3: only the flowers are missing */
        story_set_flag(SF_C4_LADY_SMOG, 1);
        story_set_flag(SF_C4_RIVET_HOME, 1);
        inv_take(ITEM_FLOWERS, inv_count(ITEM_FLOWERS));
        break;
    case 4: story_stry()->knocks = 1; break;                                /* Interlude III */
    default: break;
    }
}

TEST(recap_every_goal_has_a_reason_that_fits)
{
    static uint16_t seen[80];
    int beat, round, i, n = 0;
    for (beat = BEAT_C1_ARRIVE; beat <= BEAT_E2; beat++) {
        if (beat == BEAT_COUNT) continue;
        story_at(4242, beat);
        strcpy(doomo_town.pet.name, "Wwwwwww");      /* the longest name a pet can have */
        for (round = 0; round < 5 * 32; round++) {
            char why[96], line[128];
            unsigned goal, w;
            int step = round & 31;
            if (!step) set_case(round >> 5);
            story_set_step(step);
            goal = story_goal();
            if (goal == TXT_NONE || goal == TXT_OE1_FREE) continue;      /* free play wants nothing */
            w = story_why_of(goal, step);
            CHECK_MSG(w != TXT_NONE, "beat %s step %d: the goal \"%s\" has no reason (story_recap.c whys[])",
                      story_beat_name(beat), step, story_objective());
            story_why_load();
            story_why(why, (int)sizeof(why));
            CHECK_MSG(strlen(why) > 20 && !strchr(why, '@') && !strchr(why, '/'), "\"%s\"", why);
            snprintf(line, sizeof(line), "Last time: %s", why);
            CHECK_MSG(ui_wrap_skip(line, BOX_W, 3) == (int)strlen(line), "over three lines of the box: \"%s\"", line);
            snprintf(line, sizeof(line), "Why: %s", why);
            CHECK_MSG(ui_text_wrap(0, 0, LOG_W, line, 0, 0) <= 2, "over two lines of the quest log: \"%s\"", line);
            for (i = 0; i < n && seen[i] != goal; i++) { }
            if (i == n && n < 80) seen[n++] = (uint16_t)goal;
        }
    }
    CHECK_MSG(n == 57, "%d goals were reached, not 57: a new goal needs its case here", n);
}

TEST(recap_every_episode_has_a_number_and_a_name)
{
    char a[40];
    int ep;
    for (ep = BEAT_EP1_1; ep <= BEAT_EP4_7; ep++) {
        const char *t = story_episode_title(ep);
        story_episode_heading(ep, 1, a, (int)sizeof(a));
        CHECK_MSG(t[0] && ui_text_width(t) + 18 <= 240, "%s: \"%s\"", a, t);
        CHECK_MSG(!strncmp(a, "Chapter ", 8) && strstr(a, " - Episode "), "\"%s\"", a);
        opt_set(OPT_LANGUAGE, LANG_ES);
        CHECK_MSG(ep == BEAT_EP4_7 || strcmp(lang_tr(t), t), "\"%s\" has no Spanish name (ui_story.tsv)", t);
        CHECK_MSG(ui_text_width(lang_tr(t)) + 18 <= 240, "\"%s\" is too wide", lang_tr(t));
        opt_set(OPT_LANGUAGE, LANG_EN);
    }
    story_episode_heading(BEAT_EP1_2, 1, a, (int)sizeof(a));
    CHECK_STR(a, "Chapter 1 - Episode 2");
    story_episode_heading(BEAT_EP4_7, 0, a, (int)sizeof(a));
    CHECK_STR(a, "Episode 7");
    story_episode_heading(BEAT_INT3, 1, a, (int)sizeof(a));
    CHECK_STR(a, "Interlude");
    CHECK(story_episode_title(BEAT_INT3)[0] && story_episode_title(BEAT_E1)[0]);
    /* the hidden scenes belong to the episode around them */
    story_at(7, BEAT_F3);
    CHECK_EQ(story_episode(), BEAT_EP3_4);
    story_at(7, BEAT_E2);
    CHECK_EQ(story_episode(), BEAT_E1);
    /* the nights at home are Ep 2.3, although the saved beat stays the one of Ep 2.2 */
    story_at(7, BEAT_C2_WEIRD);
    CHECK_EQ(story_episode(), BEAT_EP2_2);
    story_set_step(3);
    CHECK_EQ(story_episode(), BEAT_EP2_3);
}

TEST(recap_a_new_episodes_card_rises_once)
{
    int i, up = 0, cards = 0;
    story_at(4242, BEAT_C1_FRIENDS);
    hush();
    for (i = 0; i < 60; i++) { frame(0); CHECK_MSG(!ow.card, "a jump showed a card (frame %d)", i); }
    story_set_beat(BEAT_C1_CUPCAKE);
    for (i = 0; i < 400; i++) {
        int now = ow.card && ow.banner_t;
        if (now && !up) {
            char a[40];
            cards++;
            CHECK_STR(ow.banner, "Housewarming");
            story_card_heading(a, (int)sizeof(a));
            CHECK_STR(a, "Chapter 1 - Episode 5");
            CHECK(!story_talking());
        }
        up = now;
        frame(story_talking() && i % 6 == 0 ? BTN_A : 0);
    }
    CHECK_EQ(cards, 1);
    CHECK(!up);
}

/* walking into another part of town while the card is up leaves it alone; once it is gone the region's ribbon comes */
TEST(recap_the_card_is_not_replaced_by_a_region)
{
    static const uint32_t way[4] = { BTN_RIGHT, BTN_LEFT, BTN_DOWN, BTN_UP };
    int i;
    story_at(4242, BEAT_C1_CUPCAKE);
    hush();
    frames(120, 0);
    ow_card("Housewarming", 0);
    ow.region = "Nowhere";
    for (i = 0; i < 60; i++) {
        frame(way[(i / 15) & 3]);
        CHECK_MSG(ow.card == OW_CARD_EPISODE && !strcmp(ow.banner, "Housewarming"), "frame %d: \"%s\"", i, ow.banner);
    }
    CHECK_STR(ow.region, "Nowhere");
    frames(60, 0);
    CHECK(!ow.banner_t);
    for (i = 0; i < 60 && !ow.banner_t; i++) frame(way[(i / 15) & 3]);
    CHECK(ow.banner_t && !ow.card && strcmp(ow.region, "Nowhere"));
    CHECK_STR(ow.banner, ow.region);
}

TEST(recap_a_loaded_story_opens_with_last_time)
{
    static const int beats[] = { BEAT_C1_MAYOR, BEAT_C1_FRIENDS, BEAT_C2_WEIRD, BEAT_EP3_3, BEAT_INT3, BEAT_EP4_2, BEAT_EP4_7 };
    int k, i;
    for (k = 0; k < DOOMO_COUNTOF(beats); k++) {
        char want[128], why[96];
        int32_t px, py;
        story_at(4242 + (uint32_t)k, beats[k]);
        hush();
        CHECK(save_game(0));
        CHECK(load_game(0));
        scene_set(&SCENE_STORY, STORY_ARG_LOADED);
        px = ow.px;
        py = ow.py;
        for (i = 0; i < 24 && !box_text()[0]; i++) {          /* the picture fades in: the card is there, nothing moves */
            CHECK(ow.card == OW_CARD_WAIT && ow.banner_t == OW_CARD_HOLD);
            frame(BTN_LEFT);
        }
        CHECK_MSG(ow.px == px && ow.py == py, "beat %s: the hero walked before the line", story_beat_name(beats[k]));
        frames(2, 0);
        snprintf(want, sizeof(want), "Last time: %s", story_why(why, (int)sizeof(why)));
        CHECK_MSG(why[0] && !strcmp(box_text(), want), "beat %s: the box says \"%s\", not \"%s\"",
                  story_beat_name(beats[k]), box_text(), want);
        /* the card stands still as long as the box is open ... */
        frames(150, 0);
        CHECK_MSG(ow.card == OW_CARD_HELD && ow.banner_t == OW_CARD_HOLD, "beat %s: card %d, %d ticks left",
                  story_beat_name(beats[k]), ow.card, ow.banner_t);
        CHECK_STR(ow.banner, story_episode_title(story_episode()));
        /* ... and leaves after it, for good; one press closes the box */
        press(BTN_A);
        CHECK_MSG(strncmp(box_text(), "Last", 4), "beat %s: one press did not close it", story_beat_name(beats[k]));
        hush();
        for (i = 0; i < 200; i++) frame(0);
        CHECK_MSG(!ow.card || !ow.banner_t, "beat %s: the card is still up", story_beat_name(beats[k]));
    }
}

/* back from another screen, or the story is over: no line and no card */
TEST(recap_only_a_load_of_an_open_story_talks)
{
    int k;
    for (k = 0; k < 2; k++) {
        story_at(99, k ? BEAT_DONE : BEAT_C1_FRIENDS);
        hush();
        CHECK(save_game(0));
        CHECK(load_game(0));
        scene_set(&SCENE_STORY, k ? STORY_ARG_LOADED : STORY_ARG_CONTINUE);
        frames(20, 0);
        CHECK_MSG(strncmp(box_text(), "Last time", 9), "case %d says \"%s\"", k, box_text());
        CHECK_MSG(!ow.card, "case %d shows a card", k);
    }
}

/* Interlude III starts by itself, once. Whoever had seen it and loaded the save from before it stood at home and nothing
 * came (it was once per session); so did a second story played without switching the console off. */
TEST(recap_another_game_takes_nothing_from_the_last_one)
{
    int k, i, friends;
    story_at(7, BEAT_INT3);
    for (i = 0; i < 120 && !box_text()[0]; i++) frame(0);
    CHECK_MSG(!strncmp(box_text(), "Home.", 5), "Interlude III opens with \"%s\"", box_text());
    story_at(8, BEAT_C1_FRIENDS);
    hush();
    friends = story_friend_count(-1);
    CHECK(save_game(0));
    story_at(7, BEAT_INT3);
    CHECK(save_game(1));
    for (k = 0; k < 2; k++) {                                 /* the same save twice in one session */
        CHECK(load_game(1));
        scene_set(&SCENE_STORY, STORY_ARG_LOADED);
        for (i = 0; i < 600 && strncmp(box_text(), "Home.", 5); i++) frame(i % 6 == 0 ? BTN_A : 0);
        CHECK_MSG(!strncmp(box_text(), "Home.", 5), "load %d: nothing comes in Interlude III", k + 1);
    }
    /* a walk with a friend, a line half said, the friends of a finished story: not in the next save */
    story_at(9, BEAT_EP4_6);
    CHECK(story_friend_count(-1) != friends);
    story_verb_begin(VERB_ESCORT, ID_PIP, 30 | (30 << 8), 0);
    CHECK_EQ(story_verb_active(), VERB_ESCORT);
    CHECK(load_game(0));
    scene_set(&SCENE_STORY, STORY_ARG_LOADED);
    CHECK_EQ(story_verb_active(), -1);
    CHECK_EQ(story_friend_count(-1), friends);
    hush();
    CHECK(!story_talking());
}

/* From the bus to the epilogue, at a walking player's pace: each episode shows its card once, in the story's order.
 * Only Interlude III has none: it is one long quiet scene, and its night stays quiet. */
TEST(recap_a_whole_story_shows_every_card_once)
{
    int i, up = 0, n = 0, got[40];
    hush();
    vm_stop();
    test_reset();
    story_debug_autowin(1);
    town_new(TOWN_STORY, 4242, TOWN_POP_PREMADE);
    sim_init();
    scene_set(&SCENE_STORY, STORY_ARG_CONTINUE);
    for (i = 0; i < 60000 && (n == 0 || got[n - 1] != BEAT_E1); i++) {
        const DoomoScene *top = scene_top();
        int now = ow.card && ow.banner_t;
        if (now && !up && n < 40) {
            CHECK_STR(ow.banner, story_episode_title(story_episode()));
            got[n++] = story_episode();
        }
        up = now;
        if (top == &SCENE_STORY && (story_talking() || ow.fade)) { frame(0); continue; }
        if (top == &SCENE_STORY) {
            if (i % 5 == 0) story_debug_step();          /* a moment on the map between two steps */
            frame(0);
        } else if (top == &SCENE_CREDITS) { press(BTN_START); frames(40, 0); press(BTN_A); }
        else if (top == &SCENE_DIALOG || top == &SCENE_CUTSCENE || top == &SCENE_CONFIRM || top == &SCENE_CUTX) press(BTN_A);
        else { press(BTN_B); if (scene_top() == top) scene_pop(); }
    }
    story_debug_autowin(0);
    for (i = 0; i < n; i++) {
        int want = i <= BEAT_EP4_7 - BEAT_EP1_1 ? BEAT_EP1_1 + i : BEAT_E1;
        CHECK_MSG(got[i] == want, "card %d is \"%s\", not \"%s\"", i + 1, story_episode_title(got[i]),
                  story_episode_title(want));
    }
    CHECK_EQ(n, BEAT_EP4_7 - BEAT_EP1_1 + 2);
}
