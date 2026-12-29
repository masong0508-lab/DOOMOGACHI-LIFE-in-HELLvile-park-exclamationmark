/* levels_play.c - SCENE_BREACH: play one Hell Breach level from the level
 * select (owner: levels). arg = level | mode << 8 | LVF_DEMO (levels_int.h).
 *
 * A combat session like SCENE_COMBAT's, plus: an intro card (tag, title,
 * tagline, par time, the mode), the levels runtime (mini-boss variants,
 * conveyors, music that turns hellish), the Time Trial clock, the
 * Cute-Only / Brutal-Only rules (weapons of the other style are put away
 * and the gore follows the style), a pause menu with restart, the
 * results tally that grades the run S/A/B/C with a rank stamp, and the
 * death screen with retry. LVF_DEMO lets the autopilot play (attract /
 * "Watch demo"; any button stops it; nothing is recorded).
 */
#include "levels_int.h"
#include "doomo/tips.h"

enum { BR_INTRO, BR_PLAY, BR_PAUSE, BR_DONE, BR_DEAD, BR_NOTE };   /* BR_NOTE: (LV11) the first visit's content note page, before BR_INTRO */
/* the intro card and the note page both stand over the dimmed, held world */
#if LV_HAS_NEW
#define br_introish() (br.state == BR_INTRO || br.state == BR_NOTE)
#else
#define br_introish() (br.state == BR_INTRO)
#endif
enum { BP_RESUME, BP_MUSIC, BP_WEAPON, BP_CAMERA, BP_OPTIONS, BP_RESTART, BP_QUIT, BP_COUNT };

static struct {
    uint8_t  level, mode, demo, state, sel, news;
    uint8_t  gore_forced, old_gore, deaths, card_seen;
    uint16_t t, warn_t;
    int16_t  bonus;
    LvScore  sc;
    /* A watch-demo is not a real sortie: retain the user's exact ammo. */
    uint16_t demo_ammo[AMMO_COUNT];
} br;

static int br_style_wanted(void) { return br.mode == LVM_CUTE_ONLY ? WSTYLE_CUTE : WSTYLE_BRUTAL; }
static int br_challenge(void) { return br.mode == LVM_CUTE_ONLY || br.mode == LVM_BRUTAL_ONLY; }

static int weapon_ok(int slot)
{
    const DoomoWeapon *w = &doomo_town.weapons[slot];
    return (w->flags & WF_VALID) && w->frame < WFRAME_COUNT;
}

/* a weapon of the wanted style: one from the armory, else Rivet lends one */
static int find_style_weapon(int style)
{
    int i;
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++)
        if (weapon_ok(i) && doomo_town.weapons[i].style == style) return i;
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++)
        if (!weapon_ok(i)) {
            DoomoWeapon *w = &doomo_town.weapons[i];
            weld_default(w, style == WSTYLE_CUTE ? WFRAME_BUBBLE_WAND : WFRAME_PUMP_SHOTGUN, style);
            w->flags = WF_VALID | WF_STARTER;
            ui_toast(style == WSTYLE_CUTE ? "Rivet lends you a Bubble Wand!" : "Rivet lends you a pump shotgun!");
            return i;
        }
    return -1;
}

static void setup_challenge(void)
{
    int slot;
    if (!br_challenge()) return;
    if (!br.gore_forced) {
        br.old_gore = (uint8_t)opt_get(OPT_GORE);
        br.gore_forced = 1;
    }
    opt_set(OPT_GORE, br.mode == LVM_CUTE_ONLY ? GORE_CUTE : GORE_BRUTAL);
    slot = find_style_weapon(br_style_wanted());
    if (slot >= 0) {
        doomo_player.weapon_slot = (uint8_t)slot;
        combat_select_weapon(slot);
    }
}

/* weapons of the other style are put away again */
static void enforce_challenge(void)
{
    int i;
    if (br.warn_t) br.warn_t--;
    if (combat_weapon()->style == br_style_wanted() || combat_px.switch_to >= 0) return;
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++)
        if (weapon_ok(i) && doomo_town.weapons[i].style == br_style_wanted()) {
            combat_select_weapon(i);
            break;
        }
    if (!br.warn_t) {
        combat_toast(br.mode == LVM_CUTE_ONLY ? "Cute weapons only! " STR_ICON_HEART
                                              : "Brutal weapons only! " STR_ICON_SKULL);
        audio_sfx(SFX_ERROR);
        br.warn_t = 90;
    }
}

static void br_start(void)
{
    combat_start(lv_info[br.level].map);
    /* Ammo is carried forward from the last 3D mission, not refilled
     * for free on every Breach. A first-ever armory gets its starter
     * allotment inside combat_start(). */
    lv_runtime_begin(br.level);
#if LV_HAS_NEW
    combat_s.collect_demo = br.demo;
    if (br.level == LV_HB13) lv_buffet_begin();
#endif
    setup_challenge();
    if (br.demo) {
        /* The demo needs munitions for its long scripted gauntlets;
         * the player never receives these free refills. */
        combat_prepare_demo_ammo();
        combat_autopilot(1);
    }
    br.state = BR_INTRO;
    br.t = 0;
    br.sel = 0;
    br.warn_t = 0;
}

static void br_enter(int arg)
{
    memset(&br, 0, sizeof(br));
    br.level = (uint8_t)lv_startable(arg & 0xFF);
    br.mode = (uint8_t)(((arg >> 8) & 0xF) < LVM_COUNT ? (arg >> 8) & 0xF : LVM_NORMAL);
    br.demo = (uint8_t)((arg & LVF_DEMO) != 0);
    if (br.demo) {
        int t;
        for (t = 0; t < AMMO_COUNT; t++) br.demo_ammo[t] = doomo_town.story.ammo[t];
    }
    br_start();
    /* LV11 (plan 6.3): a dark level's first visit opens on its content note and waits for A; B goes back. A demo
     * and the autopilot skip it and leave the flag alone. */
    if (lv_note(br.level) && !lv_note_seen(br.level) && !br.demo && !combat_autopilot_on()) br.state = BR_NOTE;
}

static void br_leave(void)
{
    combat_s.active = 0;
    combat_set_result_quit();
    if (br.demo) {
        int t;
        combat_autopilot(0);
        /* Restore live inventory after the show, including ammo loaded
         * in magazines. Demo rounds are never stored into a real save. */
        for (t = 0; t < AMMO_COUNT; t++) doomo_town.story.ammo[t] = br.demo_ammo[t];
    }
    if (br.gore_forced) {
        opt_set(OPT_GORE, br.old_gore);
        br.gore_forced = 0;
    }
}

static void leave_scene(void)
{
    if (scene_depth() > 1) scene_pop();
    else scene_set(&SCENE_TITLE, 0);
}

/* ---- update ----------------------------------------------------------------- */
static void play_tick(void)
{
    int fin;
    /* Demos receive their classic temporary loadout at start;
     * regular levels only use their real carried ammo. */
    lv_runtime_pre();
    if (br_challenge()) enforce_challenge();
#if LV_HAS_NEW
    if (br.level == LV_HB13 && !combat_autopilot_on()) lv_buffet_input();
#endif
    combat_tick();
    lv_runtime_post();
#if LV_HAS_NEW
    if (br.level == LV_HB13) lv_buffet_tick();
#endif
    fin = combat_finished();
    if (fin == 1) {
        br.state = BR_DONE;
        br.t = 0;
        if (br.demo) lv_score(br.level, combat_stats(), &br.sc);
        else {
            int bonus = 0;
            br.news = (uint8_t)lv_finish(br.level, br.mode, combat_stats(), &br.sc, &bonus);
            br.bonus = (int16_t)bonus;
        }
        audio_music(SONG_VICTORY);
    } else if (fin == -1) {
        br.state = BR_DEAD;
        br.t = 0;
        br.sel = 0;
        br.deaths++;
        audio_music(SONG_SAD);
    }
}

static void pause_update(void)
{
    if (btn_pressed(BTN_START) || btn_pressed(BTN_B)) { br.state = BR_PLAY; audio_sfx(SFX_CANCEL); return; }
    { int sel = br.sel; pause_menu_nav(&sel, BP_COUNT); br.sel = (uint8_t)sel; }
    if (btn_pressed(BTN_LEFT) || btn_pressed(BTN_RIGHT)) {
        int dir = btn_down(BTN_LEFT) ? -1 : 1;
        if (br.sel == BP_MUSIC) pause_music_nudge(dir);
        else if (br.sel == BP_WEAPON) combat_next_weapon(dir);
        else if (br.sel == BP_CAMERA) { combat_toggle_camera(); audio_sfx(SFX_CURSOR); }
    }
    if (!btn_pressed(BTN_A)) return;
    audio_sfx(SFX_SELECT);
    switch (br.sel) {
    case BP_RESUME: br.state = BR_PLAY; break;
    case BP_MUSIC: break;
    case BP_WEAPON: combat_next_weapon(1); break;
    case BP_CAMERA: combat_toggle_camera(); break;
    case BP_OPTIONS: options_open(OPTPAGE_CONTROLS); break;
    case BP_RESTART: br_start(); break;
    default: combat_set_result_quit(); leave_scene(); break;
    }
}

static void br_update(void)
{
    br.t++;
    if (br_introish()) combat_hero_ahead();
    switch (br.state) {
#if LV_HAS_NEW
    case BR_NOTE:
        if (br.t > 12 && btn_pressed(BTN_A | BTN_START)) {
            lv_note_set_seen(br.level);
            br.state = BR_INTRO;
            br.t = 0;
            audio_sfx(SFX_SELECT);
        } else if (btn_pressed(BTN_B)) {
            audio_sfx(SFX_CANCEL);
            leave_scene();
        }
        break;
#endif
    case BR_INTRO:
        if (!br.demo && br.t > 4) tip_once(TIP_SHOOTER);           /* CL4: the controls, once */
        if (tip_active()) { br.t = DOOMO_MIN(br.t, 40); break; }   /* the level waits for it */
        /* C10: the first card of a visit waits for the player (it shows the controls); a demo, a restart and
         * a retry start by themselves after 80 ticks, as before */
        if ((br.t > 80 && (br.demo || br.card_seen || combat_autopilot_on())) ||
            (br.t > 12 && !br.demo && btn_pressed(BTN_A | BTN_START))) {
            br.card_seen = 1;
            br.state = BR_PLAY;
            br.t = 0;
            audio_sfx(SFX_DEMON_ROAR);
        }
        break;
    case BR_PLAY:
        if (br.demo) {
            if (br.t > 15 && btn_pressed(BTN_A | BTN_B | BTN_START)) { audio_sfx(SFX_CANCEL); leave_scene(); return; }
        } else if (combat_ctl.pause || btn_pressed(BTN_START)) {
            combat_ctl.pause = 0;
            br.state = BR_PAUSE;
            br.sel = 0;
            br.t = 0;
            audio_sfx(SFX_SELECT);
            return;
        }
        play_tick();
        break;
    case BR_PAUSE:
        pause_update();
        break;
    case BR_DONE:
        if (br.t == 83) audio_sfx(br.sc.rank == RANK_S ? SFX_EVOLVE : SFX_EXPLODE);
        if ((br.t > 150 && btn_pressed(BTN_A)) || (br.demo && br.t > 240)) { audio_sfx(SFX_SELECT); leave_scene(); }
        break;
    case BR_DEAD:
        if (br.demo && br.t > 90) { leave_scene(); return; }
        if (br.t < 20) break;
        if (btn_pressed(BTN_UP) || btn_pressed(BTN_DOWN)) { br.sel ^= 1; audio_sfx(SFX_CURSOR); }
        if (btn_pressed(BTN_A)) {
            audio_sfx(SFX_SELECT);
            if (br.sel == 0) br_start();
            else leave_scene();
        }
        break;
    default:
        break;
    }
}

/* ---- drawing ------------------------------------------------------------------ */
static int style_now(void) { return combat_s.hell >= 128 ? WIN_HELL : WIN_CUTE; }

/* C10: the card's goal and rule lines for this run */
static const char *intro_goal(void) { return ccard_goal(combat_s.goal); }

static const char *intro_rule(void)
{
    return ccard_mode_rule(br.mode == LVM_CUTE_ONLY ? CCARD_RULE_CUTE : br.mode == LVM_BRUTAL_ONLY ? CCARD_RULE_BRUTAL :
                           br.mode == LVM_TIME_TRIAL ? CCARD_RULE_TIME : CCARD_RULE_NONE);
}

/* the card's dim: it fades in over the first ticks */
static int intro_shade(void) { return br.t < 8 ? 8 - br.t / 2 : 4; }

/* the banner's centre row: C10, it moves up for the control card */
static int intro_cy(void) { return lvd_big() ? plat_screen_h() / 4 : 30; }

/* (S2-2) once everything on the card is in (the dim, the slide, the pill, the par time, the control card, the
 * hint: t >= 26), the card holds still but for the banner's title and sparkles, which stay inside its band: S2-1's
 * modal hold keeps the card and repaints only the band */
static int intro_hold(int mode)
{
    int y, h;
    lvd_banner_band(intro_cy(), &y, &h);
    /* (LV11: the note page is as still as the card once the dim is in (t >= 12); it is another card of the scene) */
    return combat_modal_hold(mode, (br.state == BR_INTRO && br.t >= 26) || (br.state == BR_NOTE && br.t >= 12),
                             0, y, plat_screen_w(), h, br.state == BR_INTRO ? 64 : 65);
}

static void intro_draw(int shaded)
{
    const LevelInfo *L = &lv_info[br.level];
    int sw = plat_screen_w(), sh = plat_screen_h(), t = br.t, hell = L->theme == WIN_HELL || L->theme == WIN_DARK;
    int big = lvd_big(), cy = intro_cy();
    char buf[48], tb[12];
    if (!shaded) plat_shade_rect(0, 0, sw, sh, intro_shade());   /* (S2-2: else the held view came back dimmed) */
    lvd_banner(cy, L->tag, L->title, t, hell);
#if LV_HAS_NEW
    if (br.state == BR_NOTE) {       /* LV11: the first visit's content note, before the controls */
        int w = big ? 300 : 230, top = cy + (big ? 30 : 24), h = ccard_note_page_h(w, lv_note(br.level));
        ccard_note_page(sw / 2, top + (sh - 20 - top - h) / 2, w, hell ? WIN_HELL : WIN_CUTE, lv_note(br.level));
        ui_hint(STR_ICON_A " Continue  " STR_ICON_B " Back", hell ? WIN_HELL : WIN_CUTE);
        return;
    }
#endif
    if (t > 14) {
        int w = ui_text_width(L->flavor) + 16, x = sw / 2 - w / 2, y = cy + (big ? 26 : 20);
        ui_round_rect(x + 1, y + 2, w, 13, 6, PAL_BLACK);
        ui_round_rect(x, y, w, 13, 6, PAL_UI_CREAM);
        ui_text(x + 8, y + 3, L->flavor, PAL_UI_PINK_D);
    }
    if (t > 24) {
        int y = cy + (big ? 46 : 38);
        lvd_time(tb, sizeof(tb), br.mode == LVM_TIME_TRIAL ? L->dev : L->par);
        doomo_snprintf(buf, sizeof(buf), br.mode == LVM_TIME_TRIAL ? STR_ICON_BOLT " Gold time %s" : STR_ICON_STAR " Par time %s", tb);
        if (br.mode != LVM_NORMAL) {
            char mb[64];
            doomo_snprintf(mb, sizeof(mb), "%s  - %s -", buf, lv_mode_names[br.mode]);
            doomo_snprintf(buf, sizeof(buf), "%s", mb);
        }
        ui_text_outline(sw / 2 - ui_text_width(buf) / 2, y, buf, br.mode == LVM_BRUTAL_ONLY ? PAL_UI_RED : PAL_UI_GOLD, PAL_BLACK);
        if (!br.demo && !combat_autopilot_on()) {
            /* C10: how to play, on every difficulty and in every mode (Brutal Only included) */
            int w = big ? 300 : 230;
#if LV_HAS_NEW      /* LV11: a later visit to a dark level: its note as one line above the goal (Options: Every time) */
            /* (a mode rule line takes the room the note's line needs at 240x160: the first visit's page has shown it) */
            ccard_draw_above_note(sw / 2, sh - 17, w, hell ? WIN_HELL : WIN_CUTE,
                                  opt_get(OPT_NOTES) || intro_rule() ? NULL : lv_note_short(br.level), intro_goal(), intro_rule());
#else
            ccard_draw_above(sw / 2, sh - 17, w, hell ? WIN_HELL : WIN_CUTE, intro_goal(), intro_rule());
#endif
        }
        if (lv_info[br.level].boss != LB_NONE && big && (br.demo || combat_autopilot_on())) {
            /* the mini-boss waiting at the end, in the corner */
            int boss = lv_info[br.level].boss;
            const LevelBoss *b = &lv_boss[boss];
            const DoomoImage *img = sprite_image(b->spr, 0);
            int h = boss == LB_GRUMBLEGUTS ? 66 : img ? img->h : 40, x = sw - 44;
            lvd_boss_figure(boss, x, sh - 18, t, 1, 1);
            ui_text_outline(x - ui_text_width("waiting:") / 2, sh - 30 - h, "waiting:", PAL_GRAY_L, PAL_BLACK);
        }
    }
    if (br.demo) ui_hint("DEMO  " STR_ICON_A " Stop", WIN_DARK);
    else if (t > 12) ui_hint(STR_ICON_A " GO!", hell ? WIN_HELL : WIN_CUTE);
}

/* The clock's left edge: the middle of the screen. The GBA's stands between the health and the ammo panel, clear of
 * both: text over a panel has it drawn again on every frame. */
static int clock_x(int sw, const char *time)
{
    int x = sw / 2 - ui_text_width(time) / 2;
#if defined(DOOMO_PLATFORM_GBA)
    x = DOOMO_MAX(x, 112);
#endif
    return x;
}

static void hud_extras(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h();
    char buf[24];
    int secs = (int)(combat_stats()->ticks / DOOMO_TICK_HZ);
#if LV_HAS_NEW
    if (br.level == LV_HB13 && br.state == BR_PLAY && !combat_autopilot_on()) {
        const char *hint = lv_buffet_prompt();
        if (hint) ui_text_outline((sw - ui_text_width(hint)) / 2, sh / 2 + 12, hint, PAL_WHITE, PAL_BLACK);
    }
#endif
    if (br.mode == LVM_TIME_TRIAL) {
        const LevelInfo *L = &lv_info[br.level];
        int sc = 2, w;
        uint8_t col = secs <= L->dev ? PAL_UI_GOLD : secs <= L->par ? PAL_WHITE : PAL_UI_RED;
        int cs = (int)(combat_stats()->ticks % DOOMO_TICK_HZ) * 10 / DOOMO_TICK_HZ;
        /* under the boss bar, or beside / below the map title while it shows */
        int y = lv_run.bar >= 0 ? lvd_bar_y() + 11 : (!lvd_big() && combat_stats()->ticks < 150) ? 24 : 6;
        doomo_snprintf(buf, sizeof(buf), "%d:%02d.%d", secs / 60, secs % 60, cs);
        w = ui_text_big_width(buf, sc);
        ui_text_big(sw / 2 - w / 2, y, buf, sc, col, PAL_BLACK);
        if (secs <= L->dev) ui_text_outline(sw / 2 - ui_text_width("GOLD PACE") / 2, y + 18,
                                            "GOLD PACE", (br.t & 8) ? PAL_UI_GOLD : PAL_WHITE, PAL_BLACK);
    } else if (!br.demo) {
        lvd_time(buf, sizeof(buf), secs);
        ui_text_outline(clock_x(sw, buf), sh - 12, buf, secs <= lv_info[br.level].par ? PAL_WHITE : PAL_GRAY_L, PAL_BLACK);
    }
    if (br_challenge()) {
        uint8_t c = br.mode == LVM_CUTE_ONLY ? PAL_UI_PINK : PAL_UI_RED_D;
        const char *icon = br.mode == LVM_CUTE_ONLY ? STR_ICON_HEART : STR_ICON_SKULL;
        if (lvd_big()) {
            const char *s = br.mode == LVM_CUTE_ONLY ? STR_ICON_HEART " CUTE ONLY" : STR_ICON_SKULL " BRUTAL ONLY";
            int w = ui_text_width(s) + 10, x = sw / 2 - w / 2, y = sh - 26;
            ui_round_rect(x, y, w, 11, 5, c);
            ui_text(x + 5, y + 2, s, PAL_WHITE);
        } else {
            /* the HUD badges leave no room here: a round rule badge by the clock (the GBA: above it) */
            int x, y = sh - 9 + ui_wave(br.t, 30, 1);
            lvd_time(buf, sizeof(buf), secs);
            x = clock_x(sw, buf) - 9;
#if defined(DOOMO_PLATFORM_GBA)
            x += 9 + ui_text_width(buf) / 2;
            y -= 12;
#endif
            ui_fill_circle(x, y, 6, PAL_BLACK);
            ui_fill_circle(x, y, 5, c);
            ui_text(x - ui_text_width(icon) / 2, y - 3, icon, PAL_WHITE);
        }
    }
    if (br.demo && (br.t & 16)) {
        int y = lvd_big() ? sh - 26 : (lv_run.bar >= 0 ? 24 : 26);      /* clear of the HUD badges */
        ui_round_rect(sw / 2 - 30, y, 60, 12, 5, PAL_BLACK);
        ui_text(sw / 2 - ui_text_width("DEMO") / 2, y + 2, "DEMO", PAL_UI_GOLD);
    }
}

static void pause_draw(void)
{
    char wb[40], mb[24];
    const char *labels[BP_COUNT];
    weld_name(combat_weapon(), wb, sizeof(wb));
    labels[BP_RESUME] = "Resume";
    labels[BP_MUSIC] = pause_music_label(mb, sizeof mb);
    labels[BP_WEAPON] = wb;
    labels[BP_CAMERA] = doomo_player.camera == CAM_FIRST_PERSON ? "Camera: 1st person" : "Camera: 3rd person";
    labels[BP_OPTIONS] = "Options";
    labels[BP_RESTART] = "Restart level";
    labels[BP_QUIT] = "Quit level";
    pause_menu_draw(labels, BP_COUNT, br.sel, (1u << BP_MUSIC) | (1u << BP_WEAPON) | (1u << BP_CAMERA), br.t, style_now());
}

/* one tally row: label, value text, points (counting up) */
static void tally(int x, int y, int w, const char *label, const char *value, int pts, int max_pts, int t, int delay)
{
    char buf[40];
    int shown;
    if (t < delay) return;
    shown = DOOMO_MIN(pts, (t - delay) * 2);
    doomo_snprintf(buf, sizeof(buf), "%s  +%d", value, shown);
    ui_value_row(x, y, w, label, buf, 0);
    ui_bar(x + 4, y + 10, w - 8, 2, shown, max_pts, shown == max_pts ? PAL_UI_GOLD : PAL_UI_MINT);
}

static void done_draw(void)
{
    const DoomoCombatStats *s = combat_stats();
    const LevelInfo *L = &lv_info[br.level];
    int sw = plat_screen_w(), sh = plat_screen_h(), big = lvd_big(), style = style_now();
    int w = big ? 280 : 228, h = big ? 176 : 132, x = sw / 2 - w / 2, y = sh / 2 - h / 2 + (big ? 8 : 6);
    int secs = (int)(s->ticks / DOOMO_TICK_HZ), t = br.t, row = big ? 15 : 13, rx = x + 6, rw = w - (big ? 84 : 66);
    char v[32], tb[12], pb[12];
    ui_dim_under_window_pop(x, y, w, h, t, 6);   /* S2-2: not under the window (same pixels, fewer shaded) */
    ui_text_big(sw / 2 - ui_text_big_width("CLEARED!", 2) / 2, y - 20 + ui_wave(t, 30, 2), "CLEARED!", 2,
                style == WIN_HELL ? PAL_RAMP(RAMP_LAVA, 7) : PAL_UI_GOLD, style == WIN_HELL ? PAL_RAMP(RAMP_BLOOD, 0) : PAL_UI_PINK_D);
    if (!ui_window_pop(x, y, w, h, style, t)) return;
    ui_text_center(sw / 2, y + 5, L->title, ui_style(style)->text);
    plat_rect(x + 12, y + 14, w - 24, 1, ui_style(style)->fill_lo);
    lvd_time(tb, sizeof(tb), secs);
    lvd_time(pb, sizeof(pb), br.mode == LVM_TIME_TRIAL ? L->dev : L->par);
    doomo_snprintf(v, sizeof(v), "%s / %s", tb, pb);
    tally(rx, y + 17, rw, "Time", v, br.sc.time_pts, 40, t, 10);
    doomo_snprintf(v, sizeof(v), "%d/%d", s->kills, s->kills_total);
    tally(rx, y + 17 + row, rw, "Demons", v, br.sc.kill_pts, 35, t, 30);
    doomo_snprintf(v, sizeof(v), "%d/%d", s->secrets, s->secrets_total);
    tally(rx, y + 17 + row * 2, rw, "Secrets", v, br.sc.secret_pts, 25, t, 50);
    if (t > 70) {
        doomo_snprintf(v, sizeof(v), "%d / 100", br.sc.total);
        ui_value_row(rx, y + 17 + row * 3, rw, "Score", v, 1);
    }
    /* the stamp slams in */
    if (t > 82) {
        int cx = x + w - (big ? 40 : 31), cy = y + (big ? 58 : 50);
        ui_text_center(cx, cy - (big ? 38 : 33), "RANK", ui_style(style)->text_dim);
        lvd_rank_stamp(cx, cy, br.sc.rank, t - 82, 1);
        if ((br.news & LVR_NEW_RANK) && t > 96 && !(br.news & LVR_FIRST_CLEAR))
            ui_text_center(cx, cy + (big ? 28 : 25), "NEW BEST!", (t & 8) ? PAL_UI_GOLD : PAL_WHITE);
    }
    if (t > 100) {
        const char *msg = br.demo ? "Demo run - nothing recorded" :
                          (br.news & LVR_GOLD) ? STR_ICON_STAR " GOLD MEDAL! " STR_ICON_STAR :
                          (br.news & LVR_CHALLENGE) ? STR_ICON_HEART " CHALLENGE CLEARED!" :
                          (br.news & LVR_FIRST_CLEAR) ? STR_ICON_STAR " FIRST CLEAR!" :
                          br.mode == LVM_TIME_TRIAL ? "So close to gold!" : "";
        int my = y + h - (big ? 40 : 30);
        if (msg[0]) ui_text_center(sw / 2, my, msg, (t & 8) ? PAL_UI_GOLD : ui_style(style)->text);
        if (!br.demo) {
            doomo_snprintf(v, sizeof(v), STR_ICON_COIN " +%d H$ bonus  +%d H$ loot", br.bonus, s->money);
            ui_text_center(sw / 2, my + 11, v, ui_style(style)->text_dim);
        }
    }
    if (t > 110 && big) {
        int k;
        for (k = 0; k < 4; k++)
            ui_sparkle(x + 14 + k * (w - 28) / 3, y + h - 6 + ui_wave(t + k * 9, 24, 2), (t + k * 4) & 15, PAL_UI_GOLD);
    }
    if (t > 150) ui_hint(STR_ICON_A " Continue", style);
}

static void dead_draw(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), style = WIN_HELL;
    int w = 180, h = 60, x = sw / 2 - w / 2, y = sh / 2 - 6;
    const char *title = combat_gore_style() == WSTYLE_CUTE ? "CUDDLED TO DEATH" : "YOU DIED";
    char buf[40];
    if (br.t < 10) plat_shade_rect(0, 0, sw, sh, 5);
    else ui_dim_under_window_pop(x, y, w, h, br.t - 10, 5);   /* S2-2: not under the window (same pixels) */
    ui_text_big(sw / 2 - ui_text_big_width(title, 2) / 2, y - 40 + ui_wave(br.t, 40, 2), title, 2, PAL_UI_RED, PAL_RAMP(RAMP_BLOOD, 0));
    doomo_snprintf(buf, sizeof(buf), "%s - %d demons down", lv_info[br.level].title, combat_stats()->kills);
    ui_text_outline(sw / 2 - ui_text_width(buf) / 2, y - 18, buf, PAL_GRAY_L, PAL_BLACK);
    if (br.t < 10 || !ui_window_pop(x, y, w, h, style, br.t - 10)) return;
    ui_button(x + 14, y + 10, w - 28, "Try again", br.sel == 0, style);
    ui_button(x + 14, y + 32, w - 28, "Give up", br.sel == 1, style);
    ui_hint(STR_ICON_A " Select", style);
}

/* (S2-2) what changes the picture around the pause window: the camera, the HUD's weapon, the hint line */
static uint32_t pause_sig(void)
{
    unsigned lr = (1u << BP_MUSIC) | (1u << BP_WEAPON) | (1u << BP_CAMERA);
    return (uint32_t)((lr >> br.sel) & 1) | (uint32_t)(doomo_player.camera & 1) << 1 |
           (uint32_t)(doomo_player.weapon_slot & 15) << 2;
}

#if defined(DOOMO_PLATFORM_GBA)
static unsigned br_collect_view(DoomoView3D *v, fix16 opaque_depth)
{
    unsigned culled = combat_collect_sprites(v, opaque_depth);
    lv_runtime_view(v);
    return culled;
}
#endif

static void br_draw(void)
{
    DoomoView3D v;
    int shaded;
    /* S2-2: S2-1's modal hold, one per frame: the pause menu over the held picture (only its window repaints), or
     * the settled intro card (only the banner's band repaints) */
    if (br_introish() ? intro_hold(0) : combat_pause_hold(0, br.state == BR_PAUSE, BP_COUNT, br.t, pause_sig())) {
        if (br_introish()) {
            const LevelInfo *L = &lv_info[br.level];
            lvd_banner(intro_cy(), L->tag, L->title, br.t, L->theme == WIN_HELL || L->theme == WIN_DARK);
        } else {
            pause_draw();
        }
        ui_modal_hold_end();
        return;
    }
#if defined(DOOMO_PLATFORM_GBA)
    if (br.state == BR_PLAY)
        combat_build_deferred_view(&v, br_collect_view);     /* (combat_near_sprites leaves out what lv_runtime_view changes) */
    else
#endif
        combat_build_view(&v);
#if defined(DOOMO_PLATFORM_GBA)
    if (!v.collect_sprites)
#endif
        lv_runtime_view(&v);
#if defined(DOOMO_PLATFORM_GBA)
    if (br.state == BR_PLAY && !lv_runtime_letterbox()) combat_hud_cover(&v);
#endif
    /* S2-2: the world stands still under the intro card, the pause menu, the results and the death screen */
    shaded = combat_view_draw(&v, br.state != BR_PLAY, combat_stats()->ticks,
                              br_introish() ? intro_shade() : -1) == 2;
    if (plat_draw_skipped()) return;
    if (br_introish()) {
        intro_draw(shaded);
        intro_hold(1);
        return;
    }
    lv_runtime_hud();
    if (br.state == BR_PLAY || br.state == BR_PAUSE) hud_extras();
    switch (br.state) {
    case BR_PAUSE: pause_draw(); break;
    case BR_DONE: done_draw(); break;
    case BR_DEAD: if (br.t > 10) dead_draw(); break;
    default: break;
    }
    combat_pause_hold(1, br.state == BR_PAUSE, BP_COUNT, br.t, pause_sig());
}

const DoomoScene SCENE_BREACH = { "BREACH", br_enter, br_leave, br_update, br_draw, 0 };
