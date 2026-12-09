/* Creator navigation and story-lock regressions use the real scene/input path. */
#include "test.h"
#include "../src/creator_int.h"
#include "../src/fp_int.h"
#include "../src/ui_internal.h"
#include "doomo/family.h"
#include "doomo/lang.h"
#include "doomo/unlock_ids.h"

static const DoomoScene review_base = { "REVIEWBASE", NULL, NULL, NULL, NULL, 0 };
int fp_resident_id(void);

static void review_frames(int n, uint32_t buttons)
{
    while (n-- > 0) { plat_begin_frame(); doomo_frame(buttons); plat_end_frame(); }
}

static void review_press(uint32_t buttons)
{
    review_frames(1, buttons);
    review_frames(1, 0);
}

static void review_open(int arg)
{
    scene_set(&review_base, 0);
    scene_push(&SCENE_CREATOR, arg);
    review_frames(3, 0);
}

TEST(creator_polish_direct_new_home_requires_story_progress)
{
    static DoomoTown before;
    int args[] = { -1, -2, 0, DOOMO_DISTRICT_SIZE };
    unsigned i;
    CHECK(!family_creation_unlocked());
    before = doomo_town;
    for (i = 0; i < DOOMO_COUNTOF(args); ++i) {
        review_open(args[i]);
        CHECK(scene_top() == &SCENE_CREATOR);
        CHECK_EQ(cr.phase, CRP_LOCKED);
        review_press(BTN_RIGHT);
        review_press(BTN_DOWN);
        review_press(BTN_B);
        CHECK(scene_top() == &review_base);
        CHECK_EQ(creator_last_result(), -1);
        CHECK(memcmp(&before, &doomo_town, sizeof(before)) == 0);
    }
}

TEST(creator_polish_review_preserves_draft_and_back_path)
{
    DoomoResident before;
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_open(-1);
    review_press(BTN_RIGHT);
    before = cr.draft;
    review_press(BTN_START);
    CHECK_EQ(cr.phase, CRP_MENU);
    review_press(BTN_SELECT);
    CHECK_EQ(cr.phase, CRP_REVIEW);
    CHECK(memcmp(&before, &cr.draft, sizeof(before)) == 0);
    CHECK_EQ(town_count(-1), 0);
    review_press(BTN_B);
    CHECK_EQ(cr.phase, CRP_MENU);
    review_press(BTN_B);
    CHECK_EQ(cr.phase, CRP_MAIN);
    CHECK(memcmp(&before, &cr.draft, sizeof(before)) == 0);
}

TEST(creator_polish_locked_creation_keeps_makeovers_and_story_hero)
{
    DoomoResident *resident = test_res(0);
    CHECK(resident != NULL);
    resident_generate(resident, 77);
    CHECK(!family_creation_unlocked());
    review_open(0);
    CHECK_EQ(cr.mode, CR_EDIT);
    CHECK_EQ(cr.phase, CRP_MAIN);
    review_press(BTN_B);
    CHECK(scene_top() == &review_base);
    review_open(-3);
    CHECK_EQ(cr.mode, CR_PLAYER);
    CHECK_EQ(cr.phase, CRP_HERO);
    review_press(BTN_B);
    CHECK(scene_top() == &review_base);
}

TEST(creator_polish_review_shortcuts_keep_draft_and_undo)
{
    static const int tabs[] = { CR_TAB_BODY, CR_TAB_VOICE, CR_TAB_PERSONA, CR_TAB_PROFILE, CR_TAB_HOME };
    DoomoResident before;
    int i, n, undo;
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_open(-1);
    review_press(BTN_RIGHT);
    before = cr.draft;
    undo = cr_undo_count();
    for (i = 0; i < CRV_DONE; ++i) {
        review_press(BTN_START);
        review_press(BTN_SELECT);
        CHECK_EQ(cr.review_sel, CRV_DONE);
        for (n = 0; n <= i; ++n) review_press(BTN_DOWN);
        CHECK_EQ(cr.review_sel, i);
        review_press(BTN_A);
        CHECK_EQ(cr.phase, CRP_MAIN);
        CHECK_EQ(cr.tab, tabs[i]);
        CHECK(memcmp(&before, &cr.draft, sizeof(before)) == 0);
        CHECK_EQ(cr_undo_count(), undo);
        CHECK_EQ(town_count(-1), 0);
    }
}

TEST(creator_polish_review_finishes_through_normal_naming)
{
    const char *name = "Moss\n";
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_open(-1);
    review_press(BTN_START);
    review_press(BTN_SELECT);
    review_press(BTN_A);
    CHECK(scene_top() == &SCENE_TEXT_ENTRY);
    CHECK_EQ(town_count(-1), 0);
    while (*name) ui_text_entry_feed(*name++);
    CHECK_EQ(cr.phase, CRP_MOVEIN);
    CHECK_EQ(creator_last_result(), 0);
    CHECK_STR(TOWN_RES(0)->name, "Moss");
    CHECK_EQ(town_count(-1), 1);
}

TEST(creator_polish_pending_name_callback_cannot_bypass_lock)
{
    static DoomoTown before;
    const char *name = "Gated\n";
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_open(-1);
    review_press(BTN_START);
    review_press(BTN_A);
    CHECK(scene_top() == &SCENE_TEXT_ENTRY);
    /* Model loading earlier progress while a callback still owns a draft. */
    doomo_town.unlocks[UL_STORY_CH1_DONE >> 3] &= (uint8_t)~(1u << (UL_STORY_CH1_DONE & 7));
    CHECK(!family_creation_unlocked());
    before = doomo_town;
    while (*name) ui_text_entry_feed(*name++);
    CHECK(scene_top() == &SCENE_CREATOR);
    CHECK_EQ(cr.phase, CRP_LOCKED);
    CHECK_EQ(creator_last_result(), -1);
    CHECK(memcmp(&before, &doomo_town, sizeof(before)) == 0);
    review_press(BTN_B);
    CHECK(scene_top() == &review_base);
}

TEST(creator_polish_shared_home_makeover_keeps_resident_identity)
{
    DoomoResident before;
    int id;
    for (id = 0; id < 2; ++id) {
        DoomoResident *r = test_res(id);
        CHECK(r != NULL);
        resident_generate(r, 45u + (unsigned)id);
        r->status = RES_ALIVE;
        resident_set_stage(r, LIFE_ADULT);
    }
    rel_adjust(0, 1, 80);
    rel_find(0, 1)->kind |= REL_SHARED_HOME;
    sim_init(); /* Real towns initialize needs/activity before a makeover. */
    before = *TOWN_RES(0);
    CHECK(!family_creation_unlocked());
    review_open(1);
    CHECK_EQ(cr.mode, CR_EDIT);
    CHECK_EQ(cr.home_id, 0);
    CHECK_EQ(cr.target, 1);
    review_press(BTN_RIGHT);
    review_press(BTN_START);
    review_press(BTN_A);
    CHECK_EQ(cr.phase, CRP_MOVEIN);
    CHECK_EQ(creator_last_result(), 1);
    CHECK_EQ(family_shared_owner(1), 0);
    CHECK_EQ(cr.home_id, 0);
    for (id = 0; id < (int)sizeof(before); ++id) {
        const uint8_t *a = (const uint8_t *)&before, *b = (const uint8_t *)TOWN_RES(0);
        CHECK_MSG(a[id] == b[id], "unedited resident byte %d changed %u -> %u", id, a[id], b[id]);
    }
    CHECK(memcmp(&before, TOWN_RES(0), sizeof(before)) == 0);
}

static uint32_t review_hash(void)
{
    uint32_t hash = 2166136261u;
    int i;
    for (i = 0; i < nat_w * nat_h; ++i) hash = (hash ^ nat_fb[i]) * 16777619u;
    return hash;
}

static void review_set_resolution(int w, int h)
{
    NatOptions options;
    memset(&options, 0, sizeof(options));
    options.w = w; options.h = h;
    options.seed = 1; options.quiet = 1; options.save_dir = test_tmp_dir;
    nat_init(&options);
}

static void review_check_section_tip(int w, int h)
{
    static const int pads[] = { PAD_DC, PAD_GBA, PAD_PS1 };
    UiPromptStats prompts;
    int p, language;
    review_set_resolution(w, h);
    doomo_init();
    test_reset();
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_open(-1);
    for (p = 0; p < (int)DOOMO_COUNTOF(pads); ++p)
        for (language = LANG_EN; language <= LANG_ES; ++language) {
            input_set_pad(pads[p]);
            doomo_town.opt[OPT_LANGUAGE] = (uint8_t)language;
            cr.t = 360; /* The editor's periodic section-navigation tip. */
            ui_prompt_stats(NULL, 1);
            review_frames(1, 0);
            ui_prompt_stats(&prompts, 0);
            CHECK(prompts.bars > 0);
            CHECK_EQ(prompts.too_wide, 0);
            CHECK_EQ(prompts.wrong_pad, 0);
            CHECK(strstr(prompts.last, btn_name(BTN_SELECT)) != NULL);
            CHECK(strstr(prompts.last, STR_ICON_ARROW_U STR_ICON_ARROW_D) != NULL);
            CHECK(strstr(prompts.last, lang_tr("Section")) != NULL);
            CHECK(ui_text_width(prompts.last) <= ui_prompts_maxw());
            if (pads[p] == PAD_DC && language == LANG_EN) {
                char path[256];
                doomo_snprintf(path, sizeof(path), "%s/creator-section-%dx%d.png", test_tmp_dir, w, h);
                CHECK(nat_png_write(path, nat_fb, w, h, 2));
            }
        }
}

TEST(creator_polish_section_tip_names_mapped_buttons_at_both_sizes)
{
    review_check_section_tip(240, 160);
    if (!test_failed_now()) review_check_section_tip(320, 240);
    input_set_pad(-1);
    doomo_town.opt[OPT_LANGUAGE] = LANG_EN;
    review_set_resolution(240, 160);
}

/* The route to the tools/finish menu must survive idle tips and localization.
 * Check the controls the scene actually draws,
 * then use those controls without changing or committing the draft. */
static void review_check_editor_actions(int w, int h)
{
    static const int pads[] = { PAD_DC, PAD_GBA, PAD_PS1 };
    DoomoResident before;
    UiPromptStats prompts;
    int p, language, tip;
    review_set_resolution(w, h);
    doomo_init();
    test_reset();
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_open(-1);
    before = cr.draft;
    for (p = 0; p < (int)DOOMO_COUNTOF(pads); ++p)
        for (language = LANG_EN; language <= LANG_ES; ++language) {
            input_set_pad(pads[p]);
            doomo_town.opt[OPT_LANGUAGE] = (uint8_t)language;
            doomo_town.opt[OPT_FONT_STYLE] = language == LANG_ES ? 1 : 0;
            for (tip = 0; tip < 4; ++tip) {
                cr.t = (uint32_t)(tip * 120);
                ui_prompt_stats(NULL, 1);
                review_frames(1, 0);
                ui_prompt_stats(&prompts, 0);
                CHECK(prompts.bars > 0);
                CHECK_EQ(prompts.too_wide, 0);
                CHECK_EQ(prompts.wrong_pad, 0);
                CHECK_MSG(strstr(prompts.last, STR_ICON_A) != NULL,
                          "primary action missing at tip %d: %s", tip, prompts.last);
                CHECK_MSG(strstr(prompts.last, lang_tr("Menu")) != NULL,
                          "menu route missing at tip %d: %s", tip, prompts.last);
                CHECK(strstr(prompts.last, btn_name(BTN_START)) != NULL);
                if (pads[p] == PAD_GBA && language == LANG_ES && (tip == 0 || tip == 3)) {
                    char path[256];
                    doomo_snprintf(path, sizeof(path), "%s/creator-es-bold-%d-%dx%d.png", test_tmp_dir, tip, w, h);
                    CHECK(nat_png_write(path, nat_fb, w, h, 2));
                }
                review_press(BTN_START);
                CHECK_EQ(cr.phase, CRP_MENU);
                review_press(BTN_B);
                CHECK_EQ(cr.phase, CRP_MAIN);
                CHECK(memcmp(&before, &cr.draft, sizeof(before)) == 0);
                CHECK_EQ(town_count(-1), 0);
            }
        }
}

TEST(creator_polish_primary_actions_stay_visible_during_idle_tips)
{
    review_check_editor_actions(240, 160);
    if (!test_failed_now()) review_check_editor_actions(320, 240);
    input_set_pad(-1);
    doomo_town.opt[OPT_LANGUAGE] = LANG_EN;
    doomo_town.opt[OPT_FONT_STYLE] = 0;
    review_set_resolution(240, 160);
}

TEST(creator_polish_scrolling_help_reaches_the_complete_ending)
{
    const char *help, *shown;
    char text[48];
    int f, ending_seen = 0;
    review_set_resolution(240, 160);
    doomo_init();
    test_reset();
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_open(-1);
    review_press(BTN_DOWN);
    help = cr_row_help(cr_cur_row());
    CHECK(strstr(help, "keep it") != NULL);
    CHECK(ui_text_width(help) > crl.lw - 14);
    for (f = 0; f < 350; ++f) {
        cr.t = (uint32_t)f;
        shown = cr_marquee(help, crl.lw - 14, text);
        CHECK(ui_width_raw(shown) <= crl.lw - 14);
        if (f == 0) CHECK(strncmp(shown, help, strlen(shown)) == 0);
        if (strstr(shown, "keep it")) ending_seen = 1;
    }
    CHECK(ending_seen);
}

static void review_compare_idle_help(int w, int h)
{
    uint32_t hashes[350];
    DoomoResident before;
    int cached, f;
    for (cached = 0; cached < 2; ++cached) {
        review_set_resolution(w, h);
        doomo_init();
        test_reset();
        cr_calm = 1;
        nat_panel_cache = cached;
        nat_panel_reset();
        unlock_grant_quiet(UL_STORY_CH1_DONE);
        review_open(-1);
        review_press(BTN_DOWN); /* The preset's long try/apply explanation. */
        CHECK_EQ(cr_cur_row()->kind, RK_ACTION);
        before = cr.draft;
        for (f = 0; f < (int)DOOMO_COUNTOF(hashes); ++f) {
            review_frames(1, f == 300 ? BTN_RIGHT : f == 320 ? BTN_B : 0);
            if (!cached) hashes[f] = review_hash();
            else CHECK_EQ_U(review_hash(), hashes[f]);
            CHECK_EQ(cr.phase, CRP_MAIN);
            CHECK(memcmp(&before, &cr.draft, sizeof(before)) == 0);
            if (cached && (f == 140 || f == 280 || f == 302)) {
                char path[256];
                doomo_snprintf(path, sizeof(path), "%s/creator-help-%d-%dx%d.png", test_tmp_dir, f, w, h);
                CHECK(nat_png_write(path, nat_fb, w, h, 2));
            }
        }
        CHECK_EQ(nat_panel_stats.rule, 0);
        if (cached) CHECK(nat_panel_stats.kept > 0);
    }
}

TEST(creator_polish_idle_help_and_browse_match_full_redraw)
{
    review_compare_idle_help(240, 160);
    if (!test_failed_now()) review_compare_idle_help(320, 240);
    cr_calm = 0;
    nat_panel_cache = 0;
    review_set_resolution(240, 160);
}

static void review_compare_panels(int w, int h)
{
    uint32_t hashes[100];
    int cached, f;
    for (cached = 0; cached < 2; ++cached) {
        review_set_resolution(w, h);
        doomo_init();
        test_reset();
        cr_calm = 1;
        nat_panel_cache = cached;
        nat_panel_reset();
        unlock_grant_quiet(UL_STORY_CH1_DONE);
        review_open(-1);
        review_press(BTN_START);
        review_press(BTN_SELECT);
        for (f = 0; f < 100; ++f) {
            uint32_t pad = f == 25 || f == 42 ? BTN_DOWN : f == 60 ? BTN_B : f == 78 ? BTN_SELECT : 0;
            review_frames(1, pad);
            if (!cached) hashes[f] = review_hash();
            else CHECK_EQ_U(review_hash(), hashes[f]);
        }
        CHECK_EQ(nat_panel_stats.rule, 0);
        if (cached) {
            char path[256];
            CHECK(nat_panel_stats.kept > 0);
            doomo_snprintf(path, sizeof(path), "%s/creator-review-%dx%d.png", test_tmp_dir, nat_w, nat_h);
            CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 2));
        }
    }
}

TEST(creator_polish_review_panels_match_full_redraw_at_both_sizes)
{
    review_compare_panels(240, 160);
    if (!test_failed_now()) review_compare_panels(320, 240);
    /* Restore globals even when the helper's assertion returns early. */
    cr_calm = 0;
    nat_panel_cache = 0;
    review_set_resolution(240, 160);
}

static void review_capture_locked(int w, int h)
{
    char path[256];
    review_set_resolution(w, h);
    doomo_init();
    test_reset();
    review_open(-1);
    CHECK_EQ(cr.phase, CRP_LOCKED);
    review_frames(20, 0);
    doomo_snprintf(path, sizeof(path), "%s/creator-lock-%dx%d.png", test_tmp_dir, nat_w, nat_h);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 2));
    review_press(BTN_A);
    CHECK(scene_top() == &review_base);
}

TEST(creator_polish_locked_card_draws_at_both_sizes)
{
    review_capture_locked(240, 160);
    if (!test_failed_now()) review_capture_locked(320, 240);
    review_set_resolution(240, 160);
}

static void review_dialogs(void)
{
    int guard = 0;
    while (scene_top() == &SCENE_DIALOG && guard++ < 80) {
        review_press(BTN_A);
        review_frames(2, 0);
    }
}

TEST(creator_polish_empty_island_lock_preserves_existing_town)
{
    static DoomoTown before;
    UiDialogDebug dialog;
    DoomoResident *r = test_res(7);
    CHECK(r != NULL);
    resident_generate(r, 701);
    sim_init();
    opt_set(OPT_TEXT_SPEED, 3);
    before = doomo_town;
    scene_set(&SCENE_NEW_ISLAND, 0);
    review_frames(5, 0);
    review_press(BTN_LEFT);
    review_press(BTN_A);
    CHECK(scene_top() == &SCENE_DIALOG);
    ui_dialog_debug(&dialog);
    CHECK(dialog.text && strstr(dialog.text, "Welcome Home"));
    CHECK(memcmp(&before, &doomo_town, sizeof(before)) == 0);
    review_dialogs();
    CHECK(scene_top() == &SCENE_NEW_ISLAND);
    review_press(BTN_START);
    CHECK(scene_top() == &SCENE_DIALOG);
    review_dialogs();
    CHECK(scene_top() == &SCENE_NEW_ISLAND);
    CHECK(memcmp(&before, &doomo_town, sizeof(before)) == 0);
    review_press(BTN_B);
    CHECK(scene_top() == &SCENE_TITLE);
}

TEST(creator_polish_empty_island_name_callback_rechecks_story_lock)
{
    static DoomoTown before;
    const char *name = "Locked\n";
    unlock_grant_quiet(UL_STORY_CH1_DONE);
    scene_set(&SCENE_NEW_ISLAND, 0);
    review_frames(5, 0);
    review_press(BTN_LEFT);
    review_press(BTN_START);
    CHECK(scene_top() == &SCENE_TEXT_ENTRY);
    doomo_town.unlocks[UL_STORY_CH1_DONE >> 3] &= (uint8_t)~(1u << (UL_STORY_CH1_DONE & 7));
    before = doomo_town;
    while (*name) ui_text_entry_feed(*name++);
    CHECK(scene_top() == &SCENE_DIALOG);
    CHECK(memcmp(&before, &doomo_town, sizeof(before)) == 0);
    review_dialogs();
    CHECK(scene_top() == &SCENE_NEW_ISLAND);
}

TEST(creator_polish_empty_island_keeps_earned_and_legacy_unlock)
{
    int legacy, guard;
    for (legacy = 0; legacy < 2; ++legacy) {
        test_reset();
        if (legacy) {
            doomo_town.mode = TOWN_STORY;
            doomo_town.story.chapter = STORY_CH2;
            CHECK(!unlock_has(UL_STORY_CH1_DONE));
        } else unlock_grant_quiet(UL_STORY_CH1_DONE);
        CHECK(family_creation_unlocked());
        opt_set(OPT_TEXT_SPEED, 3);
        scene_set(&SCENE_NEW_ISLAND, 0);
        review_frames(5, 0);
        review_press(BTN_LEFT);
        review_press(BTN_A);
        for (guard = 0; guard < 80 && scene_top() != &SCENE_CREATOR; ++guard) {
            review_press(BTN_A);
            review_frames(2, 0);
        }
        CHECK(scene_top() == &SCENE_CREATOR);
        CHECK_EQ(cr.mode, CR_NEW);
        CHECK_EQ(cr.phase, CRP_MAIN);
        CHECK(unlock_has(UL_STORY_CH1_DONE));
        CHECK_EQ(town_count(-1), 0);
    }
}

TEST(creator_polish_apartment_lock_and_pending_choice_are_safe)
{
    UiDialogDebug dialog;
    opt_set(OPT_TEXT_SPEED, 3);
    scene_set(&SCENE_APARTMENTS, 0);
    review_frames(5, 0);
    review_press(BTN_A);
    CHECK(scene_top() == &SCENE_DIALOG);
    ui_dialog_debug(&dialog);
    CHECK(dialog.text && strstr(dialog.text, "Welcome Home"));
    review_dialogs();
    CHECK(scene_top() == &SCENE_APARTMENTS);
    CHECK_EQ(town_count(-1), 0);

    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_press(BTN_A);
    review_frames(20, 0);
    CHECK(scene_top() == &SCENE_DIALOG);
    ui_dialog_debug(&dialog);
    CHECK(dialog.text && strstr(dialog.text, "Plan this home"));
    doomo_town.unlocks[UL_STORY_CH1_DONE >> 3] &= (uint8_t)~(1u << (UL_STORY_CH1_DONE & 7));
    review_dialogs(); /* A accepts the stale choice, then closes its lock help. */
    CHECK(scene_top() == &SCENE_APARTMENTS);
    CHECK_EQ(town_count(-1), 0);
    CHECK(!family_creation_unlocked());

    unlock_grant_quiet(UL_STORY_CH1_DONE);
    review_press(BTN_A);
    review_frames(20, 0);
    review_press(BTN_DOWN);
    review_press(BTN_DOWN);
    review_press(BTN_A); /* explicit Back row leaves the home vacant */
    CHECK(scene_top() == &SCENE_APARTMENTS);
    CHECK_EQ(town_count(-1), 0);

    review_press(BTN_A);
    review_frames(20, 0);
    review_press(BTN_DOWN); /* create one resident */
    review_press(BTN_A);
    CHECK(scene_top() == &SCENE_CREATOR);
    CHECK_EQ(cr.phase, CRP_MAIN);
    CHECK_EQ(cr.mode, CR_NEW);
    review_press(BTN_B);
    CHECK(scene_top() == &SCENE_APARTMENTS);
    CHECK_EQ(town_count(-1), 0);
}

static void review_capture_entry_screens(int w, int h)
{
    char path[256];
    UiPromptStats prompts;
    int id;
    review_set_resolution(w, h);
    doomo_init();
    test_reset();
    scene_set(&SCENE_NEW_ISLAND, 0);
    review_frames(5, 0);
    review_press(BTN_LEFT);
    ui_prompt_stats(&prompts, 1);
    review_frames(20, 0);
    ui_prompt_stats(&prompts, 0);
    CHECK_EQ(prompts.too_wide, 0);
    CHECK_EQ(prompts.wrong_pad, 0);
    doomo_snprintf(path, sizeof(path), "%s/creator-empty-island-%dx%d.png", test_tmp_dir, w, h);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 2));

    test_reset();
    for (id = 0; id < 2; ++id) {
        DoomoResident *r = test_res(id);
        CHECK(r != NULL);
        resident_generate(r, 45u + (unsigned)id);
        r->status = RES_ALIVE;
        resident_set_stage(r, LIFE_ADULT);
    }
    strcpy(town_res(0)->name, "Moss");
    strcpy(town_res(1)->name, "Pip");
    rel_adjust(0, 1, 80);
    rel_find(0, 1)->kind |= REL_SHARED_HOME;
    sim_init();
    town_res(0)->activity = town_res(1)->activity = ACT_HOME;
    scene_set(&SCENE_APARTMENTS, 3); /* select Pip's door; home belongs to Moss */
    review_frames(20, 0);
    doomo_snprintf(path, sizeof(path), "%s/creator-shared-apartment-%dx%d.png", test_tmp_dir, w, h);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 2));
    CHECK_EQ(family_shared_owner(1), 0);
    review_press(BTN_A);
    CHECK(scene_top() == &SCENE_RESIDENT);
    CHECK_EQ(fp_resident_id(), 1); /* care/edit continues to target the chosen person */
}

TEST(creator_polish_entry_screens_and_shared_door_work_at_both_sizes)
{
    review_capture_entry_screens(240, 160);
    if (!test_failed_now()) review_capture_entry_screens(320, 240);
    review_set_resolution(240, 160);
}
