/* combat_scene.c - SCENE_COMBAT (arg = map id, | COMBAT_ARG_CARD from the
 * story): a Hell Breach level or an invasion encounter (owner: action). The
 * control card on the story's first fight after power-on (clarity C10),
 * the intro title, the shooter, a
 * pause menu (resume, weapon select with icons, camera, shoulder,
 * controls, aim assist, crosshair, HUD layout, quit), the level-complete
 * tally (kills, secrets, items, time, rewards) and the death screen with
 * retry. When the scene closes, combat_last_result() tells the caller how
 * it went (1 cleared, -1 died, -2 quit).
 */
#include "combat_int.h"
#include "doomo/tips.h"

enum { CS_PLAY, CS_PAUSE, CS_WEAPONS, CS_DONE, CS_DEAD, CS_CARD };

static int cs_state, cs_map, cs_t, cs_sel, cs_wsel, cs_top;
static uint32_t cs_rewarded;
static int16_t cs_encounter_x, cs_encounter_y;
static int8_t cs_encounter_pack;
static uint8_t cs_encounter_next;        /* the next entry is an encounter */
/* (clarity C10) the story's first fight after power-on waits on the control card; the fights after it start
 * at once, as before (the nests come four in a row). Not saved: a new session explains it again. */
static uint8_t cs_card_shown;
void combat_scene_card_reset(void) { cs_card_shown = 0; }

static int style_now(void) { return combat_s.hell >= 128 ? WIN_HELL : WIN_CUTE; }

/* Demons that make up a chapter-3 nest / an ambush. */
static const uint8_t nest_demons[][4] = {
    { THING_IMPLING, THING_IMPLING, THING_PUFF_DEMON, THING_IMPLING },          /* plaza     */
    { THING_HELLHOUND_PUP, THING_SLIME_BELCHER, THING_HELLHOUND_PUP, 0 },       /* beach     */
    { THING_BONE_JESTER, THING_IMPLING, THING_CYBER_PIGGY, THING_IMPLING },     /* park      */
    { THING_VAPE_WRAITH, THING_GARGOYLE, THING_VAPE_WRAITH, 0 },               /* graveyard */
    { THING_BRUTE, THING_IMPLING, THING_IMPLING, 0 },                           /* hunt      */
    { THING_CLOUD_SPIDER, THING_PUFF_DEMON, THING_GARGOYLE, THING_IMPLING }     /* hunt 2    */
};

static int spot_open(int cx, int cy)
{
    const DoomoCell *c = map_cell_safe(&doomo_map, cx, cy);
    return !c->wall && !(c->flags & (CELL_WATER | CELL_LAVA));
}

/* The overworld maps are dressed with more props (trees, lamps, benches)
 * than the combat actor pool holds, which would leave no room for the
 * encounter's demons and their effects. Keep the props nearest the fight
 * and drop the far ones (out in the fog anyway). Bounded: one pass of at
 * most ACTOR_MAX x ACTOR_MAX steps, once per encounter. */
#define STORY_KEEP_PROPS 72
static void make_room_for_demons(int cx, int cy)
{
    int16_t dist[ACTOR_MAX];
    int i, n = 0;
    for (i = 0; i < ACTOR_MAX; i++) {
        const DoomoActor *a = &doomo_actors[i];
        if ((a->flags & AF_USED) && a->type >= THING_PROP_TREE && a->type <= THING_VAPE_PORTAL) n++;
    }
    if (n <= STORY_KEEP_PROPS) return;
    for (i = 0; i < ACTOR_MAX; i++) {               /* cells squared (a map is 64 x 64), -1: not a prop */
        const DoomoActor *a = &doomo_actors[i];
        int32_t dx, dy;
        dist[i] = -1;
        if (!(a->flags & AF_USED) || a->type < THING_PROP_TREE || a->type > THING_VAPE_PORTAL) continue;
        dx = FIX2INT(a->x) / DOOMO_CELL_UNITS - cx;
        dy = FIX2INT(a->y) / DOOMO_CELL_UNITS - cy;
        dist[i] = (int16_t)(dx * dx + dy * dy);
    }
    for (; n > STORY_KEEP_PROPS; n--) {
        int far = 0, fd = dist[0];
        for (i = 1; i < ACTOR_MAX; i++)
            if (dist[i] > fd) { fd = dist[i]; far = i; }
        doomo_actors[far].flags = 0;
        dist[far] = -1;
    }
}

static void restart_encounter(void)
{
    int cx = cs_encounter_x, cy = cs_encounter_y, nest = cs_encounter_pack;
    int i, k = 0;
    static const int8_t off[8][2] = { { 0, -3 }, { 2, -3 }, { -2, -3 }, { 3, -1 },
                                      { -3, -1 }, { 1, -4 }, { -1, -4 }, { 0, -5 } };
    combat_start_at(cs_map, CGOAL_KILL_ALL, cx, cy, 3072);
    make_room_for_demons(cx, cy);
    if (nest < 0 || nest >= (int)DOOMO_COUNTOF(nest_demons)) return;
    for (i = 0; i < 4; i++) {
        int t = nest_demons[nest][i], tries;
        if (!t) continue;
        for (tries = 0; tries < 8; tries++, k++) {
            int x = cx + off[k & 7][0], y = cy + off[k & 7][1];
            if (spot_open(x, y)) { combat_spawn(t, x, y, 1); k++; break; }
        }
    }
}

void combat_scene_encounter(int cx, int cy, int pack)
{
    cs_encounter_x = (int16_t)cx;
    cs_encounter_y = (int16_t)cy;
    cs_encounter_pack = (int8_t)pack;
    cs_encounter_next = 1;
}

static void combat_enter(int arg)
{
    int card = arg >= 0 && (arg & COMBAT_ARG_CARD);
    if (arg >= 0) arg &= ~COMBAT_ARG_CARD;
    cs_map = (arg >= 0 && arg < MAPID_COUNT) ? arg : MAPID_VAPE_CELLAR;
    if (cs_encounter_next) restart_encounter();
    else {
        cs_encounter_x = -1;
        combat_start(cs_map);
    }
    cs_encounter_next = 0;
    cs_state = card && !cs_card_shown && !combat_autopilot_on() ? CS_CARD : CS_PLAY;
    cs_t = 0;
    cs_sel = 0;
    cs_rewarded = 0;
}

static void combat_leave(void)
{
    combat_s.active = 0;
    combat_set_result_quit();          /* left without finishing = quit */
}

static void leave_scene(void)
{
    if (scene_depth() > 1) scene_pop();
    else scene_set(&SCENE_TITLE, 0);
}

/* Cut a string to `maxw` pixels (ends with ".." when cut). */
static void fit_text(char *s, int maxw)
{
    int n = (int)strlen(s);
    if (n < 3 || ui_text_width(s) <= maxw) return;
    n -= 2;
    for (;;) {
        int k = n;
        while (k > 0 && s[k - 1] == ' ') k--;
        s[k] = '.';
        s[k + 1] = '.';
        s[k + 2] = 0;
        if (ui_text_width(s) <= maxw || n == 0) return;
        n--;
    }
}

/* ---- pause menu --------------------------------------------------------- */
/* Settings live in Options (the paged screen, pushed on top: the fight
 * stays frozen underneath and B comes back here). */
enum { PM_RESUME, PM_MUSIC, PM_WEAPON, PM_CAMERA, PM_OPTIONS, PM_QUIT, PM_COUNT };

static void pause_update(void)
{
    if (btn_pressed(BTN_START) || btn_pressed(BTN_B)) { cs_state = CS_PLAY; audio_sfx(SFX_CANCEL); return; }
    pause_menu_nav(&cs_sel, PM_COUNT);
    if (cs_sel == PM_CAMERA && btn_pressed(BTN_LEFT | BTN_RIGHT)) { combat_toggle_camera(); audio_sfx(SFX_CURSOR); }
    if (cs_sel == PM_MUSIC && btn_pressed(BTN_LEFT | BTN_RIGHT)) pause_music_nudge(btn_pressed(BTN_LEFT) ? -1 : 1);
    if (!btn_pressed(BTN_A)) return;
    switch (cs_sel) {
    case PM_RESUME: cs_state = CS_PLAY; break;
    case PM_MUSIC: break;
    case PM_WEAPON: cs_state = CS_WEAPONS; cs_wsel = doomo_player.weapon_slot; cs_top = 0; break;
    case PM_CAMERA: combat_toggle_camera(); break;
    case PM_OPTIONS: options_open(OPTPAGE_CONTROLS); return;
    default: combat_set_result_quit(); leave_scene(); return;
    }
    audio_sfx(SFX_SELECT);
}

static void pause_draw(void)
{
    char wb[40], wl[48], mb[24];
    const char *labels[PM_COUNT];
    weld_name(combat_weapon(), wb, sizeof(wb));
    doomo_snprintf(wl, sizeof(wl), "Weapons: %s", wb);
    labels[PM_RESUME] = "Resume";
    labels[PM_MUSIC] = pause_music_label(mb, sizeof mb);
    labels[PM_WEAPON] = wl;
    labels[PM_CAMERA] = doomo_player.camera == CAM_FIRST_PERSON ? "Camera: 1st person" : "Camera: 3rd person";
    labels[PM_OPTIONS] = "Options";
    labels[PM_QUIT] = "Quit level";
    pause_menu_draw(labels, PM_COUNT, cs_sel, (1u << PM_CAMERA) | (1u << PM_MUSIC), cs_t, style_now());
}

/* ---- weapon select ----------------------------------------------------- */
static int weapon_slots(int *slots)
{
    int i, n = 0;
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++)
        if ((doomo_town.weapons[i].flags & WF_VALID) && doomo_town.weapons[i].frame < WFRAME_COUNT)
            slots[n++] = i;
    return n;
}

static void weapons_update(void)
{
    int slots[DOOMO_MAX_WEAPONS], n = weapon_slots(slots), cur = 0, i;
    if (btn_pressed(BTN_B) || btn_pressed(BTN_START)) { cs_state = CS_PAUSE; audio_sfx(SFX_CANCEL); return; }
    if (n == 0) return;
    for (i = 0; i < n; i++) if (slots[i] == cs_wsel) cur = i;
    if (btn_repeat(BTN_UP)) { cur = (cur + n - 1) % n; audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_DOWN)) { cur = (cur + 1) % n; audio_sfx(SFX_CURSOR); }
    cs_wsel = slots[cur];
    if (btn_pressed(BTN_L) || btn_pressed(BTN_R)) {
        doomo_town.weapons[cs_wsel].flags ^= WF_FAVORITE;
        audio_sfx(SFX_BLIP);
    }
    if (btn_pressed(BTN_A)) {
        combat_select_weapon(cs_wsel);
        cs_state = CS_PLAY;
        audio_sfx(SFX_SELECT);
    }
}

static void weapons_draw(void)
{
    int slots[DOOMO_MAX_WEAPONS], n = weapon_slots(slots);
    int sw = plat_screen_w(), sh = plat_screen_h(), style = style_now();
    int rows = sh > 200 ? 10 : 6, w = sw - 24, h = rows * 18 + 26, x = 12, y = (sh - h) / 2 - 4;
    int i, cur = 0, top;
    char buf[40];
    ui_dim_under_window_pop(x, y, w, h, cs_t, 7);   /* S2-2: not under the window (same pixels, fewer shaded) */
    if (!ui_window_pop(x, y, w, h, style, cs_t)) return;
    ui_title(sw / 2, y - 6, "ARMORY", style);
    for (i = 0; i < n; i++) if (slots[i] == cs_wsel) cur = i;
    top = cur - rows + 1 > 0 ? cur - rows + 1 : 0;
    for (i = 0; i < rows && top + i < n; i++) {
        const DoomoWeapon *wp = &doomo_town.weapons[slots[top + i]];
        DoomoWeaponStats st;
        int ry = y + 12 + i * 18, sel = top + i == cur;
        weld_stats(wp, &st);
        if (sel) {
            ui_round_rect(x + 6, ry - 1, w - 12, 17, 4, ui_style(style)->accent_d);
            ui_cursor(x + 4, ry + 8);
        }
        plat_image(x + 16, ry, weld_icon_image(wp), 1, 0, 0);
        weld_name(wp, buf, sizeof(buf));
        fit_text(buf, w - 44 - 12);
        ui_text(x + 44, ry + 1, buf, sel ? PAL_WHITE : ui_style_text(style));
        doomo_snprintf(buf, sizeof(buf), "%s %s%s", doomo_wclass_names[st.wclass],
                       st.ammo_type == 0xFF ? "melee" : doomo_ammo_names[st.ammo_type],
                       (wp->flags & WF_FAVORITE) ? " " STR_ICON_HEART : "");
        ui_text(x + 44, ry + 9, buf, sel ? ui_lighter(ui_style(style)->accent) : ui_style(style)->text_dim);
    }
    ui_scroll_arrows(x + w - 8, y + 8, y + h - 10, top > 0, top + rows < n);
    ui_hint(STR_ICON_A " Equip  L/R " STR_ICON_HEART " Favourite  " STR_ICON_B " Back", style);
}

/* ---- results ---------------------------------------------------------------- */
static void tally_row(int x, int y, int w, const char *label, int a, int b, int show_b, int t, int delay)
{
    char buf[24];
    int shown = t < delay ? 0 : DOOMO_MIN(a, (t - delay) * (a / 12 + 1));
    if (show_b) doomo_snprintf(buf, sizeof(buf), "%d / %d", shown, b);
    else doomo_snprintf(buf, sizeof(buf), "%d", shown);
    ui_value_row(x, y, w, label, t < delay ? "" : buf, 0);
}

static void done_draw(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), style = style_now();
    int w = sw > 260 ? 240 : 208, h = sh > 200 ? 170 : 132, x = sw / 2 - w / 2, y = sh / 2 - h / 2 + 4;
    const DoomoCombatStats *s = combat_stats();
    char buf[40];
    int secs = (int)(s->ticks / DOOMO_TICK_HZ);
    ui_dim_under_window_pop(x, y, w, h, cs_t, 6);   /* S2-2: not under the window (same pixels, fewer shaded) */
    if (!ui_window_pop(x, y, w, h, style, cs_t)) return;
    ui_text_big(sw / 2 - ui_text_big_width("CLEARED!", 2) / 2, y - 18 + ui_wave(cs_t, 30, 2), "CLEARED!", 2,
                style == WIN_HELL ? PAL_RAMP(RAMP_LAVA, 7) : PAL_UI_GOLD,
                style == WIN_HELL ? PAL_RAMP(RAMP_BLOOD, 0) : PAL_UI_PINK_D);
    ui_text_center(sw / 2, y + 6, map_title(cs_map), ui_style(style)->title);
    tally_row(x + 8, y + 18, w - 16, "Demons", s->kills, s->kills_total, 1, cs_t, 12);
    tally_row(x + 8, y + 29, w - 16, "Secrets", s->secrets, s->secrets_total, 1, cs_t, 22);
    tally_row(x + 8, y + 40, w - 16, "Items", s->items, s->items_total, 1, cs_t, 32);
    tally_row(x + 8, y + 51, w - 16, "Headshots", s->headshots, 0, 0, cs_t, 40);
    tally_row(x + 8, y + 62, w - 16, "Best combo", s->best_combo, 0, 0, cs_t, 46);
    if (cs_t > 52) {
        doomo_snprintf(buf, sizeof(buf), "%d:%02d", secs / 60, secs % 60);
        ui_value_row(x + 8, y + 73, w - 16, "Time", buf, 0);
    }
    if (cs_t > 60) {
        doomo_snprintf(buf, sizeof(buf), "+%d H$  + scrap", s->money);
        ui_value_row(x + 8, y + 86, w - 16, STR_ICON_COIN " Reward", buf, 1);
    }
    if (cs_t > 70 && sh > 200) {
        int k;
        for (k = 0; k < 5; k++) ui_sparkle(x + 20 + k * (w - 40) / 4, y + h - 30 + ui_wave(cs_t + k * 9, 24, 3), (cs_t + k * 3) & 15, PAL_UI_GOLD);
    }
    if (cs_t > 70) ui_hint(STR_ICON_A " Continue", style);
}

static void dead_draw(void)
{
    int sw = plat_screen_w(), sh = plat_screen_h(), style = WIN_HELL;
    int w = 180, h = 64, x = sw / 2 - w / 2, y = sh / 2 - 10;
    const char *title = combat_gore_style() == WSTYLE_CUTE ? "CUDDLED TO DEATH" : "YOU DIED";
    int sc = sw > 260 ? 2 : 2;
    ui_dim_under_window_pop(x, y, w, h, cs_t, 5);   /* S2-2: not under the window (same pixels, fewer shaded) */
    ui_text_big(sw / 2 - ui_text_big_width(title, sc) / 2, y - 36 + ui_wave(cs_t, 40, 2), title, sc,
                PAL_UI_RED, PAL_RAMP(RAMP_BLOOD, 0));
    if (!ui_window_pop(x, y, w, h, style, cs_t)) return;
    ui_button(x + 12, y + 12, w - 24, "Try again", cs_sel == 0, style);
    ui_button(x + 12, y + 34, w - 24, "Give up", cs_sel == 1, style);
    ui_hint(STR_ICON_A " Select", style);
}

/* ---- scene ------------------------------------------------------------------ */
static void combat_update(void)
{
    cs_t++;
    switch (cs_state) {
    case CS_CARD:                                  /* C10: the fight waits (frozen) until A */
        combat_hero_ahead();
        if (cs_t > 4) tip_once(TIP_SHOOTER);       /* CL4: Rivet's tip, once, over the card (as the arena / levels) */
        if (tip_active()) break;
        if (cs_t > 12 && btn_pressed(BTN_A | BTN_START)) {
            cs_card_shown = 1;
            cs_state = CS_PLAY;
            cs_t = 0;
            audio_sfx(SFX_SELECT);
        }
        break;
    case CS_PLAY:
        if (!combat_autopilot_on() && cs_t > 4) tip_once(TIP_SHOOTER);   /* CL4: the controls, once */
        if (tip_active()) break;                                      /* the fight waits for it */
        if (combat_ctl.pause || (btn_pressed(BTN_START) && !combat_autopilot_on())) {
            cs_state = CS_PAUSE;
            cs_t = 0;
            cs_sel = 0;
            audio_sfx(SFX_SELECT);
            combat_ctl.pause = 0;
            return;
        }
        combat_tick();
        if (combat_finished() == 1) { cs_state = CS_DONE; cs_t = 0; audio_music(SONG_VICTORY); }
        else if (combat_finished() == -1) { cs_state = CS_DEAD; cs_t = 0; cs_sel = 0; audio_music(SONG_SAD); }
        break;
    case CS_PAUSE: pause_update(); break;
    case CS_WEAPONS: weapons_update(); break;
    case CS_DONE:
        if (cs_t > 70 && btn_pressed(BTN_A)) { audio_sfx(SFX_SELECT); leave_scene(); }
        break;
    case CS_DEAD:
        if (cs_t < 20) break;
        if (btn_pressed(BTN_UP) || btn_pressed(BTN_DOWN)) { cs_sel ^= 1; audio_sfx(SFX_CURSOR); }
        if (btn_pressed(BTN_A)) {
            audio_sfx(SFX_SELECT);
            if (cs_sel == 0) {
                if (cs_encounter_x >= 0) restart_encounter();
                else combat_start(cs_map);
                cs_state = CS_PLAY;
                cs_t = 0;
            } else leave_scene();
        }
        break;
    default: break;
    }
}

static void intro_card(int shaded)
{
    int sw = plat_screen_w(), sh = plat_screen_h();
    const char *title = map_title(cs_map);
    const char *sub = cs_map == MAPID_VAPE_CELLAR ? "HELL BREACH 1" :
                      cs_map == MAPID_CLOUD_NINE_SPIRE ? "HELL BREACH 2" :
                      cs_map == MAPID_ARENA ? "FREE PLAY" : "INVASION!";
    int t = (int)combat_stats()->ticks, card = cs_state == CS_CARD;
    int y = card ? (sh >= 200 ? sh / 4 : 30) : sh / 3, s = ui_pop_scale(t), sc = s > 270 ? 3 : 2;
    if (card) {
        /* C10: the control card (goal, the current scheme's controls, the HUD legend), title above it */
        int w = sh >= 200 ? 300 : 230;
        if (!shaded) plat_shade_rect(0, 0, sw, sh, 4);      /* (S2-2: else the held view came back dimmed) */
        sc = 2;
        ccard_draw_above(sw / 2, sh - 17, w, style_now(), ccard_goal(combat_s.goal), NULL);
        if (cs_t > 12) ui_hint(STR_ICON_A " Start", style_now());
    } else {
        if (t > 60 || cs_state != CS_PLAY) return;
        if (t > 50 && (t & 1)) return;
    }
    ui_text_outline(sw / 2 - ui_text_width(sub) / 2, y - 12, sub,
                    combat_s.hell >= 128 ? PAL_RAMP(RAMP_LAVA, 6) : PAL_UI_GOLD, PAL_RAMP(RAMP_BLOOD, 0));
    ui_text_big(sw / 2 - ui_text_big_width(title, sc) / 2, y, title, sc,
                combat_s.hell >= 128 ? PAL_RAMP(RAMP_BONE, 7) : PAL_WHITE,
                combat_s.hell >= 128 ? PAL_RAMP(RAMP_BLOOD, 0) : PAL_UI_PINK_D);
}

/* (SP8) Options "Combat detail" (OPT3D_*, town.h): what is drawn, never what happens. Smooth keeps
 * only the player's drop shadow: every other shadow darkens an ellipse of floor column by column on
 * every platform. The list is combat.c's per-frame billboards (doomo_frame_bb), so it may be edited
 * here, after combat_build_view() and before the platform reads it. */
static void combat_view_detail(DoomoView3D *v)
{
    DoomoBillboard *bb = (DoomoBillboard *)(uintptr_t)v->sprites;
    int i;
    if (!bb || opt_get(OPT_3D_FAST) != OPT3D_SMOOTH) return;
    for (i = 0; i < v->sprite_count; i++)
        if (i != v->player_sprite) bb[i].flags = (uint8_t)(bb[i].flags & ~BB_SHADOW);
}

/* (S2-2) what changes the picture around the pause window: the camera, the HUD's weapon, the hint line */
static uint32_t cs_pause_sig(void)
{
    return (uint32_t)((((1u << PM_CAMERA) | (1u << PM_MUSIC)) >> cs_sel) & 1) | (uint32_t)(doomo_player.camera & 1) << 1 |
           (uint32_t)(doomo_player.weapon_slot & 15) << 2;
}

static void combat_draw(void)
{
    DoomoView3D v;
    int shaded;
    /* S2-2: the pause menu over the held picture (S2-1's modal hold): only its window repaints */
    if (combat_pause_hold(0, cs_state == CS_PAUSE, PM_COUNT, cs_t, cs_pause_sig())) {
        pause_draw();
        ui_modal_hold_end();
        return;
    }
    combat_build_view(&v);
    combat_view_detail(&v);
#if defined(DOOMO_PLATFORM_GBA)
    if (cs_state == CS_PLAY) combat_hud_cover(&v);
#endif
    /* S2-2: still under cards and menus (the control card's dim folded into the held view) */
    shaded = combat_view_draw(&v, cs_state != CS_PLAY, combat_stats()->ticks, cs_state == CS_CARD ? 4 : -1) == 2;
    if (cs_state != CS_CARD) combat_draw_hud();   /* C10: the control card owns the screen */
    intro_card(shaded);
    switch (cs_state) {
    case CS_PAUSE: pause_draw(); break;
    case CS_WEAPONS: weapons_draw(); break;
    case CS_DONE: done_draw(); break;
    case CS_DEAD: if (cs_t > 10) dead_draw(); break;
    default: break;
    }
    combat_pause_hold(1, cs_state == CS_PAUSE, PM_COUNT, cs_t, cs_pause_sig());
}

const DoomoScene SCENE_COMBAT = { "COMBAT", combat_enter, combat_leave, combat_update, combat_draw, 0 };
