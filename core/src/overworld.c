/* overworld.c - SCENE_STORY: the open-world overworld of Story Mode
 * (owner: story). Rendered by plat_overworld() (GBA/native: top-down
 * tiles; PS1: real 3D terrain), with every citizen, prop, marker and the
 * player as billboards, then particles and the HUD in 2D on top.
 *
 * The player walks (D-pad, hold B to run) with box collision against
 * walls, water, lava, ledges taller than DOOMO_STEP_UP (stairs and ramps
 * are fine), props and citizens. A talks to the citizen in front of you,
 * reads signs, picks flowers, snaps photos; walking into a door (a wall
 * cell tagged STORY_TAG_DOOR + PLACE_*) enters the place; walking onto a
 * CELL_TRIGGER cell fires story_trigger(tag). START opens the pause panel,
 * SELECT toggles the mini-map.
 */
#include "overworld_int.h"
#include "audio_int.h"
#include "doomo/camfx.h"
#include "doomo/txt.h"
#include "doomo/family.h"
#include "doomo/playas.h"
#include "doomo/plat_ext.h"
#include "doomo/ow_contact.h"
#include "doomo/ending.h"
#include "doomo/library.h"            /* CL4: SCENE_LIB_HELP */

OwState ow;
int ow_bb_count;                        /* ow_bb = the shared doomo_frame_bb */

/* ---- the overworld's part of the scene scratch (overworld_int.h) ---------------------- */
#define OW_SCRATCH_TAG SAVE_EXT_TAG('O', 'W', 'L', 'D')
OwScratch *ow_scr;

int ow_scratch_mine(void)
{
    return ow_scr && scene_scratch_mine(OW_SCRATCH_TAG);
}

int ow_scratch_claim(void)
{
    if (ow_scratch_mine()) return 0;
    ow_scr = (OwScratch *)scene_scratch(OW_SCRATCH_TAG, (uint32_t)sizeof(OwScratch));
    memset(ow_scr, 0, sizeof(*ow_scr));
    ow_npc_count = 0;
    ow_prop_count = 0;
    owfx_scratch_lost();
    ownpc_acts_reset();                     /* --- S1 M5: script slots, camera, spawner --- */
    ow_scr->cam.mode = CAM_FOLLOW;
    tw_spring_init(&ow_scr->cam.brake, TW_BRAKE, 0);
    ow_spawn_reset();
    return 1;
}

/* May the overworld write its scratch now? Only while it is the scene
 * running (or drawing), or when the scratch is still its own: story
 * callbacks can run under other scenes, whose scratch must stay intact. */
static int ow_scratch_usable(void)
{
    if (ow_scratch_mine()) return 1;
    if (scene_top() != &SCENE_STORY) return 0;
    ow_scratch_claim();
    return 1;
}

/* Back from a scene that took the scratch: props + cast again. */
static void ow_scratch_ensure(void)
{
    if (ow_scratch_claim() && ow.started && map_current_id() == ow.map) {
        ownpc_load_props();
        ownpc_spawn_all();
    }
}

/* R17: the script extension area (Feast guests, the Say It walk). */
void *ow_scratch_ext(void) { return ow_scratch_mine() ? ow_scr->ext : NULL; }

static const int8_t dir_dx[4] = { 0, -1, 1, 0 };
static const int8_t dir_dy[4] = { 1, 0, 0, -1 };

#define PR (9 * OWQ)                    /* player half-width (feet box)     */
#define WALK_SPEED (4 * OWQ + 8)
#define RUN_SPEED (8 * OWQ)

uint32_t ow_time(void) { return ow.t; }
int ow_active(void) { return ow.started && !ow.visit; }
void ow_shake(int t) { ow.shake = (uint8_t)DOOMO_MAX(ow.shake, t); }
void ow_flash(int color, int t) { ow.flash = (uint8_t)t; ow.flash_col = (uint8_t)color; }
void ow_banner(const char *text) { ow.banner = text; ow.banner_t = 100; ow.card = OW_CARD_NONE; }
void ow_card(const char *name, int held)
{
    ow_banner(name);
    ow.card = held ? OW_CARD_WAIT : OW_CARD_EPISODE;
    if (held) ow.banner_t = OW_CARD_HOLD;          /* the picture fades in with the card already up */
}

void ow_player_cell(int *cx, int *cy)
{
    *cx = ow.px / OW_CELL;
    *cy = ow.py / OW_CELL;
}

void ow_sync_to_save(void)
{
    DoomoStoryState *s = &doomo_town.story;
    if (ow.visit || !ow.started) return;
    s->map = ow.map;
    s->x = (int16_t)(ow.px / OWQ);
    s->y = (int16_t)(ow.py / OWQ);
    s->facing = ow.dir;
}

/* ---- map queries --------------------------------------------------------------- */
int ow_floor_h(int cx, int cy)
{
    return map_cell_safe(&doomo_map, cx, cy)->floor_h;
}

int ow_walkable_cell(int cx, int cy, int from_fh)
{
    const DoomoCell *c;
    if (cx < 0 || cy < 0 || cx >= doomo_map.w || cy >= doomo_map.h) return 0;
    c = map_cell(&doomo_map, cx, cy);
    if (c->wall) return 0;
    if (c->flags & (CELL_WATER | CELL_LAVA)) return 0;
    if (c->floor_h - from_fh > 3 || from_fh - c->floor_h > 3) return 0;
    return 1;
}

/* The props that can matter near a point. A map has up to 256 props and
 * its users want a handful, so each keeps the short list of props
 * in its box plus a margin and scans the whole map again only when the box
 * has moved by the margin (or the props were loaded again). The users
 * still test every listed prop exactly, in the map's order. */
#define OW_NEAR_MARGIN 128               /* world units: two cells */
typedef struct OwNearHead {
    int16_t x, y;                        /* the box centre when it was listed (world units) */
    int16_t hx, up, dn;                  /* the box: x +- hx, y - up .. y + dn */
    int16_t props;                       /* ow_prop_count then */
    uint8_t gen, n, ok;                  /* ow_prop_gen then; listed; 0: too many, scan them all */
} OwNearHead;

/* the list's length; -1: use every prop */
static int ow_near_props(OwNearHead *h, uint8_t *list, int cap, int x, int y, int hx, int up, int dn)
{
    int i, n = 0;
    if (h->gen == ow_prop_gen && h->props == ow_prop_count && h->hx == hx && h->up == up && h->dn == dn &&
        (unsigned)(x - h->x + OW_NEAR_MARGIN) <= 2u * OW_NEAR_MARGIN &&
        (unsigned)(y - h->y + OW_NEAR_MARGIN) <= 2u * OW_NEAR_MARGIN)
        return h->ok ? h->n : -1;
    {
        const int x0 = x - hx - OW_NEAR_MARGIN, y0 = y - up - OW_NEAR_MARGIN;
        const unsigned w = (unsigned)(2 * (hx + OW_NEAR_MARGIN)), ht = (unsigned)(up + dn + 2 * OW_NEAR_MARGIN);
        const OwProp *p = ow_props;
        for (i = 0; i < ow_prop_count; i++, p++) {
            if ((unsigned)(p->x - x0) > w || (unsigned)(p->y - y0) > ht) continue;
            if (n == cap) { n = -1; break; }
            list[n++] = (uint8_t)i;
        }
    }
    h->x = (int16_t)x; h->y = (int16_t)y;
    h->hx = (int16_t)hx; h->up = (int16_t)up; h->dn = (int16_t)dn;
    h->props = (int16_t)ow_prop_count;
    h->gen = ow_prop_gen;
    h->ok = n >= 0;
    h->n = (uint8_t)(n < 0 ? 0 : n);
    return n;
}
DOOMO_STATIC_ASSERT(OW_PROP_MAX <= 256, ow_near_index_is_a_byte);

/* the props round the player: what they bump into, what A would read */
static OwNearHead player_near_h;
static uint8_t player_near_l[24];
#define PLAYER_NEAR 82                    /* reaches both (64 and 80 units, and the rounding) */
static int player_near(int32_t x, int32_t y)
{
    return ow_near_props(&player_near_h, player_near_l, (int)sizeof player_near_l, x / OWQ, y / OWQ,
                         PLAYER_NEAR, PLAYER_NEAR, PLAYER_NEAR);
}

static int prop_blocks_at(const OwProp *p, int32_t ux, int32_t uy, int r)
{
    int32_t dx, dy, rr;
    if (!p->r) return 0;
    dx = ux - p->x;
    dy = uy - p->y;
    if (dx > 64 || dx < -64 || dy > 64 || dy < -64) return 0;
    rr = p->r + r;
    return dx * dx + dy * dy * 2 < rr * rr;                 /* squashed: feet */
}

int ow_prop_blocks(int32_t x, int32_t y, int r)
{
    int i;
    int32_t ux = x / OWQ, uy = y / OWQ;
    for (i = 0; i < ow_prop_count; i++)
        if (prop_blocks_at(&ow_props[i], ux, uy, r)) return 1;
    return 0;
}

/* the same answer for a step of the player's */
static int player_prop_blocks(int32_t x, int32_t y, int r)
{
    int k, n = player_near(x, y);
    int32_t ux = x / OWQ, uy = y / OWQ;
    if (n < 0) return ow_prop_blocks(x, y, r);
    for (k = 0; k < n; k++)
        if (prop_blocks_at(&ow_props[player_near_l[k]], ux, uy, r)) return 1;
    return 0;
}

static int can_stand(int32_t x, int32_t y, int from_fh)
{
    int k;
    for (k = 0; k < 4; k++) {
        int32_t qx = x + ((k & 1) ? PR : -PR);
        int32_t qy = y + ((k & 2) ? PR / 2 : -PR);
        if (qx < 0 || qy < 0) return 0;
        if (!ow_walkable_cell(qx / OW_CELL, qy / OW_CELL, from_fh)) return 0;
    }
    if (player_prop_blocks(x, y, 6)) return 0;
    if (ownpc_blocks(x, y, -1)) return 0;
    return 1;
}

/* ---- music ------------------------------------------------------------------------ */
int ow_music_for_map(int map)
{
    int b = story_beat();
    switch (map) {
    case MAPID_HAHALAND_INVADED: return SONG_INVASION;
    case MAPID_HELLVILE: return SONG_HELLVILE;
    case MAPID_PARK_UNITED: return SONG_FESTIVAL;
    default:
        if (!ow.visit && (b == BEAT_C2_SCREAM || b == BEAT_C2_FUZZ || b == BEAT_C2_EXORCISE)) return SONG_OMINOUS;
        if (!ow.visit && b == BEAT_C1_WALL) return SONG_OMINOUS;
        return town_is_night() ? SONG_HAHALAND_NIGHT : SONG_HAHALAND_DAY;
    }
}

static void restore_style(void)
{
    ui_dialog_style(ow.map == MAPID_HAHALAND_INVADED ? WIN_HELL :
                    ow.map == MAPID_HELLVILE ? WIN_DARK : WIN_CUTE);
}

/* ---- entering a map ---------------------------------------------------------------- */
static int find_open_near(int *cx, int *cy)
{
    int r, dx, dy, fh = ow_floor_h(*cx, *cy);
    if (ow_walkable_cell(*cx, *cy, fh)) return 1;
    for (r = 1; r < 6; r++)
        for (dy = -r; dy <= r; dy++)
            for (dx = -r; dx <= r; dx++) {
                int x = *cx + dx, y = *cy + dy;
                if (x < 0 || y < 0 || x >= doomo_map.w || y >= doomo_map.h) continue;
                if (ow_walkable_cell(x, y, ow_floor_h(x, y))) { *cx = x; *cy = y; return 1; }
            }
    return 0;
}

static void place_player(int32_t x, int32_t y)
{
    int i;
    ow.px = x;
    ow.py = y;
    ow.camx = x;
    ow.camy = y;
    ow.petx = x - OW_CELL / 2;
    ow.pety = y;
    for (i = 0; i < 16; i++) { ow.trail_x[i] = x; ow.trail_y[i] = y; }
    ow.last_cx = (int8_t)(x / OW_CELL);
    ow.last_cy = (int8_t)(y / OW_CELL);
}

/* (roofs, test runners) stand the player on a cell's centre: the native
 * runner's "warp CX CY", to shoot a building from where it is seen */
void ow_debug_place(int cx, int cy)
{
    place_player((int32_t)cx * OW_CELL + OW_CELL / 2, (int32_t)cy * OW_CELL + OW_CELL / 2);
}

static void load_map_only(int map_id)
{
    plat_loading();                                /* SP5 G-LD: a map load can take a while */
    if (map_id < 0 || map_id >= MAPID_COUNT) map_id = MAPID_HAHALAND;
    ow.map = (uint8_t)map_id;
    map_load(map_id);
    if (ow_scratch_usable()) ownpc_load_props();   /* else when we resume */
}

/* --- S1 M5: the border record scratch (CT sec.6.3): Hillvile -> Hellvile is a
 * tape-stop (5 f), 14 frames of silence, then the Hellvile theme on the
 * downbeat, with the camera braking. --- */
static uint8_t border_t;                 /* frames until the theme comes in */

static int side_of(int map)
{
    return map == MAPID_HELLVILE ? 2 : (map == MAPID_HAHALAND || map == MAPID_HAHALAND_INVADED) ? 1 : 0;
}

void ow_enter_map(int map_id, int cx, int cy)
{
    int crossing = ow.started && side_of(ow.map) == 1 && side_of(map_id) == 2;
    load_map_only(map_id);
    if (!find_open_near(&cx, &cy)) { cx = doomo_map.w / 2; cy = doomo_map.h / 2; }
    place_player((int32_t)cx * OW_CELL + OW_CELL / 2, (int32_t)cy * OW_CELL + OW_CELL / 2);
    ow.fade = 12;
    ow.region = NULL;
    if (ow_scratch_usable()) ownpc_spawn_all();
    if (crossing) {
        audio_sfx_synth(SFX_SCRATCH);
        audio_tapestop(5);
        border_t = 5 + 14;
        ow_cam(CAM_BRAKE, 8);
        ow_spawn_quiet(300);
    } else {
        border_t = 0;
        audio_music(ow_music_for_map(ow.map));
    }
    restore_style();
    if (!ow.visit) {
        doomo_town.story.map = (uint8_t)ow.map;
        ow_sync_to_save();
    }
    {
        const char *t = map_title(ow.map);
        if (t && t[0]) ow_banner(t);
    }
}

void ow_refresh_cast(void)
{
    if (ow.started && map_current_id() == ow.map && ow_scratch_usable()) ownpc_recast();
}

static void continue_on_saved_map(void)
{
    DoomoStoryState *s = &doomo_town.story;
    int map = s->map < MAPID_COUNT ? s->map : MAPID_HAHALAND;
    int cx, cy;
    if (map == MAPID_VAPE_CELLAR || map == MAPID_CLOUD_NINE_SPIRE || map == MAPID_ARENA)
        map = story_chapter() == STORY_CH3 ? MAPID_HAHALAND_INVADED : MAPID_HAHALAND;
    load_map_only(map);
    cx = s->x / DOOMO_CELL_UNITS;
    cy = s->y / DOOMO_CELL_UNITS;
    if (s->x <= 0 && s->y <= 0) { cx = 34; cy = 26; }
    if (find_open_near(&cx, &cy) && cx == s->x / DOOMO_CELL_UNITS && cy == s->y / DOOMO_CELL_UNITS)
        place_player((int32_t)s->x * OWQ, (int32_t)s->y * OWQ);
    else
        place_player((int32_t)cx * OW_CELL + OW_CELL / 2, (int32_t)cy * OW_CELL + OW_CELL / 2);
    ow.dir = s->facing & 3;
    ow.fade = 15;
    if (ow_scratch_usable()) ownpc_spawn_all();
    audio_music(ow_music_for_map(ow.map));
    restore_style();
}

/* ---- scene ---------------------------------------------------------------------------- */
static void start_story(void)
{
    story_new_game();
    ow.started = 1;
    ow_enter_map(MAPID_HAHALAND, 34, 26);
    ow.dir = 3;
}

static void dh_off(void);

static void story_enter(int arg)
{
    dh_off();                                      /* SP5 */
    memset(&ow, 0, sizeof(ow));
    camfx_reset();                                 /* --- S1 M5 --- */
    story_text_prefetch();                         /* S2: the text packs (PS1: TEXT.BIN) */
    border_t = 0;
    ow_scratch_claim();
    ow.near_npc = -1;
    ow.near_prop = -1;
    ow.near_spot = -1;
    owfx_init();
    if (arg >= STORY_ARG_VISIT_HAHALAND && arg <= STORY_ARG_VISIT_HELL_HOMES) {
        /* These locations are the actual entrance path cells opposite the
         * apartments' doors: HaHaland's (41,7) and Hellvile's (19,8).
         * The hub's house symbols now lead to the matching 3D blocks. */
        static const uint8_t maps[5] = {
            MAPID_HAHALAND, MAPID_HELLVILE, MAPID_PARK_UNITED,
            MAPID_HAHALAND, MAPID_HELLVILE
        };
        static const uint8_t sx[5] = { 34, 3, 16, 41, 19 };
        static const uint8_t sy[5] = { 26, 27, 26, 9, 10 };
        int k = arg - STORY_ARG_VISIT_HAHALAND;
        ow.visit = 1;
        ow.started = 1;
        ow_enter_map(maps[k], sx[k], sy[k]);
        return;
    }
    if (arg >= STORY_ARG_DEBUG_BEAT && arg < STORY_ARG_DEBUG_NIGHT + BEAT_ALL_COUNT &&   /* S2: + the new ids */
        (arg - STORY_ARG_DEBUG_BEAT) % 100 < BEAT_ALL_COUNT) {
        int beat = (arg - STORY_ARG_DEBUG_BEAT) % 100;
        town_new(TOWN_STORY, 0xD0D0u + (uint32_t)beat, TOWN_POP_PREMADE);
        sim_init();
        start_story();
        story_set_flag(SF_TITLE_CH1, 1);
        story_debug_jump(story_beat_chapter(beat), beat);
        if (arg >= STORY_ARG_DEBUG_NIGHT) doomo_town.minute = 21 * 60 + 30;
        else doomo_town.minute = 10 * 60;
        audio_music(ow_music_for_map(ow.map));
        return;
    }
    if (arg == STORY_ARG_NEW) {
        const DoomoResident *p;
        if (doomo_town.mode != TOWN_STORY) {
            town_new(TOWN_STORY, doomo_hash32(plat_entropy() + 0x5107u), TOWN_POP_PREMADE);
            sim_init();
        }
        p = town_res(DOOMO_PLAYER_ID);
        load_map_only(MAPID_HAHALAND);
        place_player(34 * OW_CELL + OW_CELL / 2, 26 * OW_CELL + OW_CELL / 2);
        if (!p || p->status == RES_EMPTY) {
            story_push_scene(&SCENE_CREATOR, -3, PEND_CREATOR, CTX_BEAT, 0);
            return;
        }
        start_story();
        /* C2: town_new() calls the hero "You" until they are chosen (a preset
         * hero kind already became SUNNY / MARVIN in story_new_game); the cards
         * come right after the arrival's "And now, You!" (ch12_resume) */
        p = town_res(DOOMO_PLAYER_ID);
        ow.hero_offer = (uint8_t)(p && (!p->name[0] || strcmp(p->name, "You") == 0));
        return;
    }
    if (doomo_town.story.chapter == STORY_CH_NONE) {
        if (doomo_town.mode != TOWN_STORY) {
            town_new(TOWN_STORY, doomo_hash32(plat_entropy() + 0x5107u), TOWN_POP_PREMADE);
            sim_init();
        }
        start_story();
        return;
    }
    sim_init();
    ow.started = 1;
    if (arg == STORY_ARG_LOADED) story_session_reset();
    family_tier_sync(story_chapter() == STORY_CH_DONE);   /* a story finished before the tiers */
    story_rearm_possessors();                      /* S2: a load re-arms the authored possessors */
    continue_on_saved_map();
    if (arg == STORY_ARG_LOADED) story_recap_loaded();   /* SP3 */
}

int ow_take_hero_offer(void)
{
    int on = ow.hero_offer;
    ow.hero_offer = 0;
    return on;
}

static void story_leave(void)
{
    dh_off();                                      /* SP5 */
    ow_sync_to_save();
}

/* Back on top after a pushed scene. */
static void after_subscene(void)
{
    if (map_current_id() != ow.map) {
        int32_t x = ow.px, y = ow.py;
        load_map_only(ow.map);
        ow.px = x;
        ow.py = y;
    }
    if (ow_scratch_usable()) ownpc_spawn_all();
    audio_music(ow_music_for_map(ow.map));
    restore_style();
    ow.fade = 8;
    input_eat();
}

/* Plot moments that start by themselves. Returns 1 if one started. */
static int auto_events(void)
{
    int b = story_beat();
    if (!playas_is_hero()) return 0;     /* PA4: plot offers itself only to the hero */
    if (b == BEAT_DONE && !story_talking()) ending_check_suitcase();
    if (ending_pending() != ENDING_NONE) {   /* E1: an ending was reached; show its card now */
        scene_push(&SCENE_ENDING_CARD, ending_take_pending());
        return 1;
    }
    {   int m = ending_take_mslot();            /* E4: a route scene or an adult ending's slot */
        if (m >= 0) { scene_push(&SCENE_MSLOT, m); return 1; }
    }
    if (b == BEAT_C1_ARRIVE) {
        if (!story_flag(SF_TITLE_CH1)) {
            story_set_flag(SF_TITLE_CH1, 1);
            story_push_cutscene(CUT_CHAPTER1, CTX_BEAT, BEAT_C1_ARRIVE);
            return 1;
        }
        story_set_beat(BEAT_C1_MAYOR);
        return 1;
    }
    if (b == BEAT_C3_ERUPTION && ow.map != MAPID_HAHALAND_INVADED) {
        ow_enter_map(MAPID_HAHALAND_INVADED, ow.px / OW_CELL, ow.py / OW_CELL);
        return 0;
    }
    if (b == BEAT_C1_MAYOR && !story_flag(SF_MAP_HINT) && ow.t > 20) {
        story_set_flag(SF_MAP_HINT, 1);
        /* CL1 (clarity C1): the controls hint goes to the bottom prompt slot once the region banner has gone
         * (overworld_fx.c draw_prompt), not into a toast over the objective */
        ow.hint_t = OW_HINT_TICKS;
        return 0;
    }
    if (b >= BEAT_C1_PIP && b <= BEAT_C1_FRIENDS && pet_exists() && !story_flag(SF_PET_HINT)) {
        char buf[48];
        story_set_flag(SF_PET_HINT, 1);
        story_fmt(buf, sizeof(buf), STR_ICON_HEART " @E follows you around!");
        ui_toast(buf);
        return 0;
    }
    if (b == BEAT_C3_NESTS && !story_flag(SF_INVASION_HINT) && ow.t > 30) {
        story_set_flag(SF_INVASION_HINT, 1);
        ui_toast_kind(STR_ICON_SKULL " Walk into a nest to fight!", UI_TOAST_HINT);
        return 0;
    }
    return 0;
}

/* ---- player ---------------------------------------------------------------------- */
static void enter_door(int place)
{
    ow.push_t = 0;
    if (ow.visit) story_place_menu(place);
    else story_enter_place(place);
}

static int door_in_front(void)
{
    int32_t fx = ow.px + dir_dx[ow.dir] * (PR + 10 * OWQ);
    int32_t fy = ow.py + dir_dy[ow.dir] * (PR + 10 * OWQ) - (ow.dir == 3 ? 4 * OWQ : 0);
    const DoomoCell *c;
    if (fx < 0 || fy < 0) return 0;
    c = map_cell_safe(&doomo_map, fx / OW_CELL, fy / OW_CELL);
    if (c->wall && c->tag >= STORY_TAG_DOOR && c->tag < STORY_TAG_DOOR + PLACE_COUNT)
        return c->tag - STORY_TAG_DOOR;
    return 0;
}

static void on_new_cell(int cx, int cy)
{
    const DoomoCell *c = map_cell_safe(&doomo_map, cx, cy);
    const char *rg = story_region_name(ow.map, cx, cy);
    if (rg && rg[0] && rg != ow.region && !(ow.card && ow.banner_t)) {   /* SP3: an episode card is read in peace */
        /* Crossing a region border back and forth used to restart the banner's rise on every cell,
         * so it jumped down and back each time (tools/flicker_suite.py). A banner that is already up
         * changes its words in place and stays up; only a gone or sinking one rises again. */
        if (ow.region && ow.banner_t >= 10) {
            ow.banner = rg;
            if (ow.banner_t < 60) ow.banner_t = 60;
        } else if (ow.region) ow_banner(rg);
        ow.region = rg;
    }
    if (ow.visit) return;
    if ((c->flags & CELL_TRIGGER) && c->tag) story_trigger_ow(c->tag);
    story_verbs_cell(cx, cy);                      /* S2: the find verb */
    if (!story_talking()) side_trigger_spot(ow.map, cx, cy, 0);
}

/* (ST1) the left stick's walking speed in 1/256 of WALK_SPEED for a dead-zoned push of mag
 * (1..256): a small push creeps (1/4), walking at most of the travel, running at the rim; B
 * held runs at every push */
int ow_stick_speed_q8(int mag, int run)
{
    int runq = RUN_SPEED * 256 / WALK_SPEED;
    if (mag <= 0) return 0;
    if (run) return DOOMO_MAX(128, runq * mag / 256);
    if (mag >= 232) return runq;
    return 64 + mag * 192 / 232;
}

/* A foot still on the ledge beside the stairs the last step came from: from this floor no step passes can_stand()
 * any more, and before this a walking player stood there for good. Slip off it, towards the middle of the cell. */
static int slip_off_ledge(int fh)
{
    int k, cx = ow.px / OW_CELL, cy = ow.py / OW_CELL;
    int32_t mx = cx * OW_CELL + OW_CELL / 2 - ow.px, my = cy * OW_CELL + OW_CELL / 2 - ow.py;
    mx = DOOMO_CLAMP(mx, -WALK_SPEED, WALK_SPEED);
    my = DOOMO_CLAMP(my, -WALK_SPEED, WALK_SPEED);
    for (k = 0; k < 4; k++) {
        int qx = (ow.px + ((k & 1) ? PR : -PR)) / OW_CELL, qy = (ow.py + ((k & 2) ? PR / 2 : -PR)) / OW_CELL;
        if (ow_walkable_cell(qx, qy, fh)) continue;
        if (qx != cx && !player_prop_blocks(ow.px + mx, ow.py, 6)) { ow.px += mx; return 1; }
        if (qy != cy && !player_prop_blocks(ow.px, ow.py + my, 6)) { ow.py += my; return 1; }
    }
    return 0;
}

static void player_update(void)
{
    int dx = 0, dy = 0, speed, moved = 0, fh, sx = 0, sy = 0, mag;
    int32_t nx, ny, vx, vy;
    uint32_t dp;
    /* (ST1) the left stick walks with analog speed, any direction; the D-pad as before (the
     * D-pad bits the pad driver mirrors from the stick are the stick's) */
    mag = DOOMO_STICKS ? input_lstick(&sx, &sy) : 0;
    dp = mag ? ~input_stick_mask() : ~0u;
    dx = (btn_down(BTN_RIGHT & dp) != 0) - (btn_down(BTN_LEFT & dp) != 0);
    dy = (btn_down(BTN_DOWN & dp) != 0) - (btn_down(BTN_UP & dp) != 0);
    ow.running = btn_down(BTN_B) ? 1 : 0;
    speed = ow.running ? RUN_SPEED : WALK_SPEED;
    if (dx && dy) speed = speed * 181 / 256;
    vx = dx * speed;
    vy = dy * speed;
    if (mag && (!dx || !dy)) {
        int q = ow_stick_speed_q8(mag, ow.running);      /* creep .. walk .. run */
        int u = q * WALK_SPEED / mag;                    /* per stick unit, 1/256 */
        if (!dx) vx = sx * u / 256;
        if (!dy) vy = sy * u / 256;
        if ((dx || dy) && vx && vy) {
            /* A D-pad axis can combine with the other stick axis, with
             * the same speed limit as its faster input. */
            int limit = DOOMO_MAX(speed, q * WALK_SPEED / 256);
            int length = FIX2INT(fx_dist(INT2FIX(vx), INT2FIX(vy)));
            if (length > limit) {
                vx = vx * limit / length;
                vy = vy * limit / length;
            }
            ow.running = (uint8_t)(limit > WALK_SPEED);
        } else if (!dx && !dy) {
            ow.running = (uint8_t)(q > 256);
        }
        if (vx || vy)
            ow.dir = (uint8_t)(vx * vx >= vy * vy ? (vx < 0 ? 1 : 2) : (vy < 0 ? 3 : 0));
        dx = vx || vy;                                   /* walking (a door push) */
    } else if (dx) {
        ow.dir = dx < 0 ? 1 : 2;
    } else if (dy) {
        ow.dir = dy < 0 ? 3 : 0;
    }
    if (!ow.visit) {                                     /* S2: carrying a delivery */
        vx = vx * story_verbs_walk_q8() / 256;
        vy = vy * story_verbs_walk_q8() / 256;
    }
    fh = ow_floor_h(ow.px / OW_CELL, ow.py / OW_CELL);
    if (vx) {
        nx = ow.px + vx;
        if (can_stand(nx, ow.py, fh)) { ow.px = nx; moved = 1; }
    }
    if (vy) {
        ny = ow.py + vy;
        if (can_stand(ow.px, ny, fh)) { ow.py = ny; moved = 1; }
    }
    if ((vx || vy) && !moved) moved = slip_off_ledge(fh);
    ow.moving = (uint8_t)moved;
    ow.anim = ow_stride_step(ow.anim, moved, ow.running);
    /* pushing into a door opens it */
    if ((dx || dy) && !moved) {
        int place = door_in_front();
        if (place) {
            if (++ow.push_t >= 6) { enter_door(place); return; }
        } else {
            ow.push_t = 0;
        }
    } else {
        ow.push_t = 0;
    }
    /* trail for the pet */
    if (moved && (ow.t & 1)) {
        ow.trail_i = (uint8_t)((ow.trail_i + 1) & 15);
        ow.trail_x[ow.trail_i] = ow.px;
        ow.trail_y[ow.trail_i] = ow.py;
    }
    {
        int cx = ow.px / OW_CELL, cy = ow.py / OW_CELL;
        if (cx != ow.last_cx || cy != ow.last_cy) {
            ow.last_cx = (int8_t)cx;
            ow.last_cy = (int8_t)cy;
            on_new_cell(cx, cy);
        }
    }
}

/* What A would do right now (also drives the HUD prompt). */
static void find_interactables(void)
{
    int i, best = -1;
    int32_t bestd = (int32_t)(46 * OWQ) * (46 * OWQ);
    ow.near_npc = -1;
    ow.near_prop = -1;
    ow.near_spot = -1;
    ow.near_door = (int16_t)door_in_front();
    for (i = 0; i < ow_npc_count; i++) {
        const OwNpc *n = &ow_npcs[i];
        int32_t ddx = n->x - ow.px, ddy = n->y - ow.py, d;
        if (n->kind != NK_RESIDENT || n->id == playas_avatar()) continue;
        if (ddx > 64 * OWQ || ddx < -64 * OWQ || ddy > 64 * OWQ || ddy < -64 * OWQ) continue;
        d = ddx * ddx + ddy * ddy;
        /* prefer whoever is in front */
        if (ddx * dir_dx[ow.dir] + ddy * dir_dy[ow.dir] < -4 * OWQ) d = d * 3;
        if (d < bestd) { bestd = d; best = i; }
    }
    ow.near_npc = (int16_t)best;
    if (best < 0) {
        int32_t pd = (int32_t)(40 * OWQ) * (40 * OWQ);
        int k, near_n = player_near(ow.px, ow.py);
        for (k = 0; k < (near_n < 0 ? ow_prop_count : near_n); k++) {
            const OwProp *p = &ow_props[i = near_n < 0 ? k : player_near_l[k]];
            int32_t ddx, ddy, d;
            if (p->type != THING_PROP_SIGN && p->type != THING_PROP_FLOWERS &&
                p->type != THING_PROP_MAILBOX && p->type != THING_PROP_FOUNTAIN) continue;
            ddx = (int32_t)p->x * OWQ - ow.px;
            ddy = (int32_t)p->y * OWQ - ow.py;
            if (ddx > 80 * OWQ || ddx < -80 * OWQ || ddy > 80 * OWQ || ddy < -80 * OWQ) continue;
            d = ddx * ddx + ddy * ddy;
            if (p->type == THING_PROP_FOUNTAIN) d /= 3;
            if (d < pd) { pd = d; ow.near_prop = (int16_t)i; }
        }
    }
    if (!ow.visit) {
        SideSpot sp[8];
        int n = side_spots(ow.map, sp, 8), cx = ow.px / OW_CELL, cy = ow.py / OW_CELL;
        for (i = 0; i < n; i++) {
            int ddx = cx - sp[i].x, ddy = cy - sp[i].y;
            if (ddx >= -1 && ddx <= 1 && ddy >= -1 && ddy <= 1) { ow.near_spot = (int16_t)i; break; }
        }
        /* SP4: at the spot of a photo errand A takes the picture. Whoever stands about with nothing to ask had the A for
         * themselves: at the Vapor shop's cloud it was always Ribbonetta. */
        if (ow.near_spot >= 0 && best >= 0 && sp[ow.near_spot].kind == SQ_PHOTO &&
            !(ow_npcs[best].flags & (NPCF_MAIN | NPCF_SIDE | NPCF_READY))) ow.near_npc = -1;
    }
}

/* Dec 20: the fountain takes a wish coin (H$1) and answers in turn, and now
 * and then pays a coin back with a friend. The first wish of a session reads
 * as it always did. The count lives only until the game is switched off. */
static uint8_t fountain_wishes;
static void fountain_wish(void)
{
    static const char *const answers[] = {
        "The fountain giggles. You toss in a coin and make a wish. It giggles harder.",
        "Your coin skips twice and plinks in. The water sparkles. Wish heard!",
        "A bubble shaped like a heart floats up and pops. Aww.",
        "A frog pops up, takes your coin and bows. Wish granted, probably.",
        "The fountain hums your favourite song back at you. Spooky. Lovely.",
    };
    uint32_t h = (doomo_town.seed ^ ((uint32_t)fountain_wishes * 2654435761u)) >> 7;
    if (doomo_town.money < 1) {
        story_say(-1, "Your pockets are empty. The fountain giggles anyway.");
        return;
    }
    doomo_town.money -= 1;
    if (fountain_wishes && h % 8u == 0) {
        doomo_town.money += 6;
        audio_sfx(SFX_SPARKLE);
        story_say(-1, "The fountain spits your coin back with a friend! +H$5");
    } else {
        int k = fountain_wishes ? (int)(h % 5u) : 0;
        if (k) audio_sfx(k == 2 ? SFX_LOVE : SFX_SPARKLE);
        story_say(-1, answers[k]);
    }
    if (fountain_wishes < 255) fountain_wishes++;
}

static void interact_prop(int i)
{
    const OwProp *p = &ow_props[i];
    int cx = p->x / DOOMO_CELL_UNITS, cy = p->y / DOOMO_CELL_UNITS;
    switch (p->type) {
    case THING_PROP_SIGN: {
        const char *t = place_sign_text(ow.map, cx, cy);
        story_say(-1, (t && t[0]) ? t : "A cute little sign. Somebody drew a heart on it.");
        break; }
    case THING_PROP_FLOWERS:
        story_pick_flowers(ow.map, cx, cy);
        break;
    case THING_PROP_MAILBOX:
        story_say(-1, ow.map == MAPID_HAHALAND && cx == 5 && cy == 7 ?
                  "Your mailbox! A letter: \"Welcome, neighbour! Love, everyone.\" Aww." :
                  "Somebody else's mail. Snooping is not cute. (It's a catalogue for hats.)");
        break;
    case THING_PROP_FOUNTAIN:
        audio_sfx(SFX_SPLASH);
        if (ow.map == MAPID_HAHALAND_INVADED) story_say(-1, "The fountain bubbles red and growls at you.");
        else fountain_wish();
        break;
    default: break;
    }
}

int ow_player_facing(void) { return ow.dir; }      /* S2: the photo verb */

static void press_a(void)
{
    if (!ow.visit && playas_is_hero() && story_verbs_press_a()) return; /* S2: the photo verb */
    if (ow.near_npc >= 0) {
        OwNpc *n = &ow_npcs[ow.near_npc];
        ownpc_face_player(ow.near_npc);
        n->state = NS_TALK;
        n->timer = 60;
        audio_sfx(SFX_BLIP);
        if (ow.visit || !playas_is_hero()) talk_ambient(n->id);   /* PA4: no plot for an avatar */
        else {
            const DoomoResident *r = town_res(n->id);
            if (r && r->status == RES_POSSESSED && !story_debug_autowin_on()) {
                /* the main plot / side quests may want this one */
                int b = story_beat();
                story_interact_npc(n->id);
                if (!story_talking() && story_beat() == b) talk_ambient(n->id);
            } else {
                story_interact_npc(n->id);
            }
        }
        return;
    }
    if (ow.near_spot >= 0 && !ow.visit && playas_is_hero()) {
        side_trigger_spot(ow.map, ow.px / OW_CELL, ow.py / OW_CELL, 1);
        return;
    }
    if (ow.near_door) { enter_door(ow.near_door); return; }
    if (ow.near_prop >= 0) { interact_prop(ow.near_prop); return; }
}

/* ---- S1 M5: the camera field (pan, creep, brake; zoom through camfx) ---- */
void ow_cam(int mode, int arg)
{
    OwCam *c;
    if (!ow_scratch_mine()) return;
    c = &ow_scr->cam;
    switch (mode) {
    case CAM_PAN_TO:
        c->mode = CAM_PAN_TO;
        c->pan_t = 0;
        c->fx = ow.camx; c->fy = ow.camy;
        c->tx = (int32_t)(arg & 0xFF) * OW_CELL + OW_CELL / 2;
        c->ty = (int32_t)((arg >> 8) & 0xFF) * OW_CELL + OW_CELL / 2;
        break;
    case CAM_FOLLOW:
        c->mode = CAM_FOLLOW;
        c->creep_q8 = 0;
        c->creep = 0;
        break;
    case CAM_BRAKE:
        camfx_shake(SHK_BRAKE);
        tw_spring_punch(&c->brake, (int32_t)(arg ? arg : 6) * 16);
        break;
    case CAM_CREEP: c->creep_q8 = (int16_t)arg; break;
    case CAM_ZOOM:
        if (arg == 256 || arg <= 0) camfx_zoom_snap(256, 0);
        else { camfx_zoom_snap(arg, RUNG_R13); camfx_flash(PAL_WHITE, 10, 2); audio_sfx_synth(SFX_WHOOSH); }
        break;
    case CAM_RESET:
    default:
        c->mode = CAM_FOLLOW;
        c->creep_q8 = 0;
        c->creep = 0;
        tw_spring_init(&c->brake, TW_BRAKE, 0);
        camfx_zoom_snap(256, 0);
        break;
    }
}

void ow_cam_offset(int32_t *dx, int32_t *dy)
{
    *dx = *dy = 0;
    if (!ow_scratch_mine()) return;
    *dx = ow_scr->cam.brake.e * (OWQ / 16) + (ow_scr->cam.creep >> 8) * OWQ;
}

static void camera_update(void)
{
    int32_t tx = ow.px, ty = ow.py - 8 * OWQ;
    if (ow_scratch_mine()) {
        OwCam *c = &ow_scr->cam;
        tw_spring_step(&c->brake);
        c->creep += c->creep_q8;
        if (c->mode == CAM_PAN_TO) {
            /* a comic camera sits, then moves quickly: 12 frames of smoothstep */
            fix16 k;
            if (c->pan_t < 12) c->pan_t++;
            k = tw_smooth(tw_t(c->pan_t, 12));
            ow.camx = tw_lerp(c->fx, c->tx, k);
            ow.camy = tw_lerp(c->fy, c->ty, k);
            return;
        }
    }
    ow.camx += (tx - ow.camx) / 4;
    ow.camy += (ty - ow.camy) / 4;
    if (plat_overworld_edge_follow()) return;
    int32_t maxx = (int32_t)doomo_map.w * OW_CELL, maxy = (int32_t)doomo_map.h * OW_CELL;
    int32_t hw = (int32_t)plat_screen_w() * 4 * OWQ / 2, hh = (int32_t)plat_screen_h() * 4 * OWQ / 2;
    if (maxx > hw * 2) ow.camx = DOOMO_CLAMP(ow.camx, hw, maxx - hw);
    if (maxy > hh * 2) ow.camy = DOOMO_CLAMP(ow.camy, hh, maxy - hh);
}

static void pet_update(void)
{
    int k = (ow.trail_i + 16 - 6) & 15;
    int32_t tx = ow.trail_x[k], ty = ow.trail_y[k];
    ow.petx += (tx - ow.petx) / 5;
    ow.pety += (ty - ow.pety) / 5;
}

/* ---- pause panel ------------------------------------------------------------------- */
enum { PM_RESUME, PM_LOG, PM_PET, PM_ARMORY, PM_MAP, PM_OPTIONS, PM_SAVE, PM_HELP, PM_TITLE, PM_COUNT };
const char *const ow_pause_names[PM_COUNT] = {
    "Resume", "Quest Log", "Boreagotchi", "Armory", "Map", "Options", "Save", "Help", "Title Screen"
};                                       /* CL4: Help opens the Field Guide (library.h) */
int ow_pause_count(void) { return PM_COUNT; }

/* CL2 (C11): every row says what it does on the panel's help line. A row
 * that cannot be used yet (the pet before it hatches, the Armory before
 * Rivet's first weapon) is drawn greyed and its help line gives the reason;
 * A on it only buzzes. Returns 1 when row i is available. */
int ow_pause_row(int i, const char **help)
{
    const char *h = "";
    int ok = 1;
    switch (i) {
    case PM_RESUME: h = "Back to the game. START saves first."; break;
    case PM_LOG: h = "Quests, items, friends and trophies."; break;
    case PM_PET:
        ok = pet_exists();
        h = ok ? "Feed and play with your pet." :
            story_chapter() <= 1 ? "Not yet: your pet hatches soon, in Chapter 1." : "You have no pet right now.";
        break;
    case PM_ARMORY:
        ok = story_flag(SF_WEAPON_CHOSEN) != 0;
        h = ok ? "Your weapons. Rivet welds new ones." :
            story_chapter() <= 2 ? "Not yet: Rivet welds you a weapon in Chapter 2." : "Rivet hasn't welded you anything yet.";
        break;
    case PM_MAP: h = ow.visit ? "Return from the 3D streets to the illustrated City Map." :
                             "Where you are and where to go next."; break;
    case PM_OPTIONS: h = "Sound, text, controls and language."; break;
    case PM_SAVE: h = ow.visit ? "Strolls aren't saved." : "Save your story (START does it too)."; break;
    case PM_HELP: h = "The Field Guide: every rule, button and word, explained."; break;   /* CL4 */
    case PM_TITLE: h = ow.visit ? "Leave the 3D visit and return to the City Map." :
                               "Quit to the title screen."; break;
    default: break;
    }
    if (help) *help = h;
    return ok;
}

static void city_visit_back(void)
{
    /* Visits were pushed from the illustrated Free Play hub; pop instead
     * of setting TITLE (which lost the caller and looked like a lockout).
     * Standalone visits also have a deterministic hub fallback. */
    if (!ow.visit) return;
    ow.pause = 0;
    if (scene_depth() > 1) scene_pop();
    else scene_set(&SCENE_ISLAND, 0);
}

static void title_yes(int yes)
{
    if (!yes) return;
    if (ow.visit) city_visit_back();
    else { ow_sync_to_save(); scene_set(&SCENE_TITLE, 0); }
}

/* U3b: START inside the pause panel saves the story and closes the panel (J6: START, START = 2
 * presses, was 9). The Save row still works and does the same; a stroll (visit) is not saved, so
 * there START still just closes the panel. Returns 1 when the game was saved. */
static int pause_save(void)
{
    ow_sync_to_save();
    if (ow.visit) { ui_toast("Strolls aren't saved"); return 0; }
    if (save_game(0)) { ui_toast_kind(STR_ICON_HEART " Game saved!", UI_TOAST_SYSTEM); audio_sfx(SFX_SELECT); return 1; }
    ui_toast_kind(save_last_error()[0] ? save_last_error() : "Couldn't save", UI_TOAST_SYSTEM);
    audio_sfx(SFX_ERROR);
    return 0;
}

/* U4: the pause menu asks the platform to keep the frame it just showed as the
 * backdrop, so the 3D world is not redrawn every paused frame. A platform that
 * cannot answers 0 and the world is redrawn as before. */
/* pause_held: 0 none, 1 held from the open (the platform restores the backdrop
 * every frame), 2 held once the pop-in ended (GBA, P2/P3: both pages carry the
 * settled dimmed frame; only the window and title pill repaint) */
static uint8_t pause_held, pause_full_ok, pause_gaveup;
#define PAUSE_OFF() do { ow.pause = 0; if (pause_held) { plat_hold_frame(0); pause_held = 0; } } while (0)

static void pause_activate(int sel)
{
    switch (sel) {
    case PM_RESUME: PAUSE_OFF(); break;
    case PM_LOG: PAUSE_OFF(); story_push_scene(&SCENE_QUESTLOG, 0, PEND_OTHER, CTX_FREE, 0); break;
    case PM_PET:
        if (!ow_pause_row(PM_PET, NULL)) { audio_sfx(SFX_ERROR); break; }   /* C11: the help line says why */
        PAUSE_OFF();
        story_push_scene(&SCENE_PET, 0, PEND_OTHER, CTX_FREE, 0);
        break;
    case PM_ARMORY:
        if (!ow_pause_row(PM_ARMORY, NULL)) { audio_sfx(SFX_ERROR); break; }
        PAUSE_OFF();
        story_push_scene(&SCENE_WORKSHOP, 0, PEND_OTHER, CTX_FREE, 0);
        break;
    case PM_MAP:
        PAUSE_OFF();
        if (ow.visit) city_visit_back();
        else story_push_scene(&SCENE_QUESTLOG, 3, PEND_OTHER, CTX_FREE, 0);
        break;
    case PM_OPTIONS: PAUSE_OFF(); story_push_scene(&SCENE_OPTIONS, 0, PEND_OTHER, CTX_FREE, 0); break;
    case PM_SAVE:
        if (pause_save()) PAUSE_OFF();
        break;
    case PM_HELP: PAUSE_OFF(); story_push_scene(&SCENE_LIB_HELP, 0, PEND_OTHER, CTX_FREE, 0); break;
    case PM_TITLE:
        if (ow.visit) { PAUSE_OFF(); city_visit_back(); }
        else ui_confirm("Return to the title? Unsaved progress is lost.", title_yes);
        break;
    default: break;
    }
}

static void pause_update(void)
{
    ow.pause_t++;
    /* P2: the frame with the pop-in over was drawn in full and shown: keep it */
    if (!pause_held && pause_full_ok && !pause_gaveup && plat_hold_frame(2)) pause_held = 2;
    if (btn_pressed(BTN_START) && !ow.visit) { if (pause_save()) PAUSE_OFF(); return; }   /* U3b */
    if (btn_pressed(BTN_B) || btn_pressed(BTN_START)) { PAUSE_OFF(); audio_sfx(SFX_CANCEL); return; }
    if (btn_repeat(BTN_UP)) { ow.pause_sel = (uint8_t)((ow.pause_sel + PM_COUNT - 1) % PM_COUNT); audio_sfx(SFX_CURSOR); }
    if (btn_repeat(BTN_DOWN)) { ow.pause_sel = (uint8_t)((ow.pause_sel + 1) % PM_COUNT); audio_sfx(SFX_CURSOR); }
    if (btn_pressed(BTN_A)) {
        if (ow_pause_row(ow.pause_sel, NULL)) audio_sfx(SFX_SELECT);
        pause_activate(ow.pause_sel);
    }
}

/* ---- update / draw ------------------------------------------------------------------ */
static int music_tick;

/* ---- PA4: the play-as handoff (docs/PLAYAS.md) -------------------------------
 * Whoever switches the avatar (the L/R ring below, SCENE_PLAYAS, the family
 * screen), the overworld notices the change on its next frame: the hero is
 * left standing where the switch happened (playas_set_hero_pos, saved in the
 * PLAY chunk) and drawn as a stand-in; switching back walks the hero in from
 * there with the camera panning. No state of its own is saved. */
static int16_t pa_seen = -2;           /* the avatar last handled; -2 = none yet */
static PlayasPos pa_hero;              /* a copy: playas_hero_pos() is 0 once the hero is back */
static uint8_t pa_hero_ok;

static const char *pa_name(int id)
{
    const FamilyIdentity *fi = family_identity(id);
    const DoomoResident *r = town_res(id);
    return fi ? fi->name : (r && r->name[0]) ? r->name : "?";
}

static void pa_update(void)
{
    int a = playas_avatar();
    if (!ow.started || ow.visit) return;
    if (pa_seen == -2) pa_seen = (int16_t)a;
    if (a != pa_seen) {
        if (pa_seen == PLAYAS_ID_HERO) {
            playas_set_hero_pos(ow.px / OWQ, ow.py / OWQ, ow.map, ow.dir);     /* the hero stays here */
        } else if (a == PLAYAS_ID_HERO && pa_hero_ok && pa_hero.map == ow.map) {
            int32_t cx = ow.camx, cy = ow.camy;
            place_player((int32_t)pa_hero.x * OWQ, (int32_t)pa_hero.y * OWQ);
            ow.camx = cx;                                                       /* the camera pans over */
            ow.camy = cy;
            ow.dir = (uint8_t)(pa_hero.dir & 3);
        }
        if (a == PLAYAS_ID_HERO) pa_hero_ok = 0;
        pa_seen = (int16_t)a;
        ow_flash(PAL_WHITE, 6);
        audio_sfx(SFX_SELECT);
    }
    if (a != PLAYAS_ID_HERO) pa_hero_ok = (uint8_t)playas_hero_pos(&pa_hero);
}

/* L = back to who you played before (or the hero), R = the switcher */
static int pa_ring(void)
{
    int id;
    if (ow.visit || !playas_available() || story_talking()) return 0;
    if (btn_pressed(BTN_R)) {
        audio_sfx(SFX_SELECT);
        scene_push(&SCENE_PLAYAS, 0);
        return 1;
    }
    if (btn_pressed(BTN_L)) {
        id = playas_recent(0);
        if (id == PLAYAS_ID_NONE && !playas_is_hero()) id = PLAYAS_ID_HERO;
        if (id != PLAYAS_ID_NONE && playas_switch(id, PLAYAS_SWITCH_TAGIN)) {
            ow_banner(pa_name(playas_avatar()));
            return 1;
        }
        audio_sfx(SFX_CANCEL);
    }
    return 0;
}

static void story_update(void)
{
    ow.t++;
    camfx_tick();                                  /* --- S1 M5 --- */
    ow_scratch_ensure();
    if (story_pending.kind == PEND_CREATOR && !ow.started) {   /* the creator before a new story */
        const DoomoResident *p = town_res(DOOMO_PLAYER_ID);
        memset(&story_pending, 0, sizeof(story_pending));
        if (!p || p->status == RES_EMPTY || !p->name[0]) { scene_set(&SCENE_TITLE, 0); return; }
        start_story();
        return;
    }
    if (!ow.started) { pa_seen = -2; pa_hero_ok = 0; return; }
    if (OW_CARD_STILL() && story_recap_tick()) return;   /* SP3: "Last time" comes before anything else */
    if (story_pending.kind != PEND_NONE) {
        after_subscene();
        story_resume();
        return;
    }
    if (map_current_id() != ow.map) after_subscene();
    story_vm_pump();                               /* the story VM (S2; SPEC C6 host) */
    story_coop_tick();                             /* MP1: a co-op hero's side quest */
    story_vm_minute();
    story_poll_callbacks();                        /* conversation callbacks by id */
    story_trigger_poll();
    story_verbs_tick();                            /* S2: escort / delivery */
    story_objective_refresh();                     /* S2: the HUD's resident copy */
    if (scene_top() != &SCENE_STORY) return;
    sim_tick();
    owfx_update();
    if (border_t && --border_t == 0) audio_music(ow_music_for_map(ow.map));   /* on the downbeat */
    if (++music_tick >= 90 && !border_t && !audio_fx_music_gated()) {
        music_tick = 0;
        if (audio_music_current() != ow_music_for_map(ow.map)) audio_music(ow_music_for_map(ow.map));
    }
    if (ow_beat_live()) ow_beat_step();            /* --- S1 M5: the overworld hosts a beat --- */
    if (!ow.visit && auto_events()) return;
    if (ow.pause) { pause_update(); return; }
    if (!ow.visit) story_card_tick();              /* SP3: a new episode's name */
    /* A one-press return route on all consoles. B normally means Run;
     * only SELECT+B exits a Free Play visit, never an actual Story game. */
    /* GBA's input driver maps SELECT+B to synthetic BTN_Y and masks B.
     * Other ports report the physical SELECT+B chord. Accept both so
     * the city's emergency return works on actual GBA hardware. */
    if (ow.visit && ((input_pad() == PAD_GBA && btn_pressed(BTN_Y)) ||
                     (btn_down(BTN_SELECT) && btn_pressed(BTN_B)))) {
        audio_sfx(SFX_CANCEL);
        city_visit_back();
        return;
    }
    story_coop_ability_tick();                     /* MP1: a co-op hero's passive and Y ability */
    if (btn_pressed(BTN_START)) {
        ow.pause = 1;
        pause_held = (uint8_t)(plat_hold_frame(1) != 0);   /* U4 */
        pause_full_ok = pause_gaveup = 0;
        ow.pause_t = 0;
        ow.pause_sel = 0;
        audio_sfx(SFX_SELECT);
        return;
    }
    if (btn_pressed(BTN_SELECT)) { ow.minimap ^= 1; audio_sfx(SFX_CURSOR); }
    pa_update();
    if (pa_ring()) return;
    player_update();
    if (scene_top() != &SCENE_STORY) return;       /* a door opened a scene */
    pet_update();
    ownpc_update();
    ownpc_acts_update();                           /* --- S1 M5 --- */
    ownpc_cast_tick();                             /* SP4 */
    camera_update();
    /* V6 (docs/INVADED_SPEED.md): on the invaded map the A-prompt search runs every second tick. It only
     * drives the HUD prompt, so it may trail the player by one tick; a press of A, a stale NPC index or the
     * first ticks of a map always search fresh, so what A does is unchanged. */
    if (!(ow.map == MAPID_HAHALAND_INVADED && (ow.t & 1) && ow.t > 2 &&
          ow.near_npc < ow_npc_count && !btn_pressed(BTN_A)))
        find_interactables();
    if (!ow.visit) {
        ownpc_double_take_check();
        ow_spawn_update();
    }
    /* CL1: the controls hint's time runs once the banner is gone (it is drawn from then on) */
    if (ow.hint_t && !ow.banner_t && !story_talking()) ow.hint_t--;
    if (btn_pressed(BTN_A)) { press_a(); return; }
    /* chapter 3: walking into a demon nest */
    if (!ow.visit && playas_is_hero() && ow.map == MAPID_HAHALAND_INVADED && story_beat() == BEAT_C3_NESTS && !story_talking()) {
        int nest = ownpc_nest_near(ow.px, ow.py);
        if (nest >= 0) {
            ow_shake(8);
            ow_flash(PAL_UI_RED, 4);
            script_nest_encounter(nest);
        }
    }
}

static int32_t view_shake(int k)
{
    if (!ow.shake) return 0;
    return (int32_t)(((ow.t * (k ? 7 : 13)) % 7) - 3) * OWQ * 2;
}

/* The list's focus (the camera, q4) for a full list; ow_bb_focus(). */
static int32_t bb_focus_x, bb_focus_y;
uint16_t ow_bb_overflows;                /* scenery entries a full list turned away (tests, harnesses) */

void ow_bb_focus(int32_t x, int32_t y)
{
    bb_focus_x = x;
    bb_focus_y = y;
}

/* How far a billboard (fix16 world units) is from the focus, in whole world units (Chebyshev). */
static int32_t bb_far(fix16 bx, fix16 by)
{
    int32_t dx = (bx >> 16) - bb_focus_x / OWQ, dy = (by >> 16) - bb_focus_y / OWQ;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    return dx > dy ? dx : dy;
}

static void add_bb(int32_t x, int32_t y, int z, const DoomoImage *img, int flags, int light)
{
    DoomoBillboard *b;
    if (!img) return;
    if (ow_bb_count >= OW_BB_MAX) {
        /* A full list (it never fills in the replayed towns: core/tests/test_draw_guards.c keeps
         * OW_BB_HEADROOM free). Actors and story indicators (BB_KEEP_VISIBLE) cannot disappear
         * behind scenery: they, or scenery nearer the camera than the farthest scenery entry, take
         * the place of the scenery entry farthest from the camera (the first one on a tie). The
         * choice depends only on positions, never on which entries arrived first, so a resident
         * walking in or out of the prefetch box far away cannot make a prop near the player blink.
         * The other entries keep their submission order (the platforms' depth sorts break ties by
         * it). Every refused or evicted entry counts in ow_bb_overflows. */
        int i, far_i = -1;
        int32_t far_d = -1, d = bb_far((fix16)(x * (FIX_ONE / OWQ)), (fix16)(y * (FIX_ONE / OWQ)));
        for (i = 0; i < OW_BB_MAX; ++i) {
            int32_t e;
            if (ow_bb[i].flags & BB_KEEP_VISIBLE) continue;
            e = bb_far(ow_bb[i].x, ow_bb[i].y);
            if (e > far_d) { far_d = e; far_i = i; }
        }
        if (ow_bb_overflows < 0xFFFF) ow_bb_overflows++;
        if (far_i < 0) return;
        if (!(flags & BB_KEEP_VISIBLE) && d >= far_d) return;
        memmove(&ow_bb[far_i], &ow_bb[far_i + 1],
                (size_t)(OW_BB_MAX - 1 - far_i) * sizeof(ow_bb[0]));
        --ow_bb_count;
    }
    b = &ow_bb[ow_bb_count++];
    b->x = (fix16)(x * (FIX_ONE / OWQ));
    b->y = (fix16)(y * (FIX_ONE / OWQ));
    b->z = INT2FIX(z);
    b->img = img;
    b->scale = 256;
    b->flags = (uint8_t)flags;
    b->light = (uint8_t)light;
}

void ow_add_billboard(int32_t x, int32_t y, int z, const DoomoImage *img, int flags, int light)
{
    add_bb(x, y, z, img, flags, light);
}

#ifdef DOOMO_PLATFORM_GBA
/* The broad story box also admits citizens beyond the GBA's picture. Do
 * not compose their procedural body until either it or its ground shadow
 * can reach the screen. Markers and emotes have their own taller bounds
 * and are still collected separately. These scroll values are refreshed
 * once per billboard batch, including scripted camera offsets and shake. */
static int32_t ow_body_scroll_x, ow_body_scroll_y;

static int ow_rect_in_view(int32_t x, int32_t y, int z, int w, int h, int flags)
{
    /* add_bb makes Q16 from Q4; the renderer first arithmetic-shifts to
     * whole world units, then divides by four toward zero. In particular,
     * negative fractional positions must not be shortened to x / 64. */
    int cx = (x >> 4) / 4 - ow_body_scroll_x;
    int fy = (y >> 4) / 4 - ow_body_scroll_y;
    int bx = cx - w / 2, by, half = w / 3 + 1;
    DoomoOwContact contact;
    /* Cheap horizontal rejection before the terrain lookup. The maximum
     * shadow width encloses its actual altitude-dependent footprint. */
    if ((bx >= 240 || bx + w <= 0) &&
        (!(flags & BB_SHADOW) || cx - half >= 240 || cx + half + 1 <= 0)) return 0;
    contact = ow_contact_at(&doomo_map, x >> 4, y >> 4);
    by = fy - h - ow_contact_feet(contact, z);
    if (bx < 240 && bx + w > 0 && by < 160 && by + h > 0) return 1;
    if (!(flags & BB_SHADOW)) return 0;
    fy -= contact.surface_px;
    half = ow_contact_radius(half, z - contact.floor_z);
    return cx - half < 240 && cx + half + 1 > 0 && fy - 1 < 160 && fy + 1 > 0;
}

int ow_body_in_view(int32_t x, int32_t y, int z)
{
    return ow_rect_in_view(x, y, z, BODYSPR_W, BODYSPR_H, BB_SHADOW);
}

int ow_image_in_view(int32_t x, int32_t y, int z, const DoomoImage *img, int flags)
{
    return img && img->pix && img->w && img->h &&
           ow_rect_in_view(x, y, z, img->w, img->h, flags);
}
#endif

/* (SP4) Could somebody standing here be on screen? The rectangle build_billboards() draws from, around the camera. */
int ow_sees(int32_t x, int32_t y)
{
    int32_t w = 640, up = 700, down = 520;
#if !defined(DOOMO_PLATFORM_GBA) && (!defined(DOOMO_PLATFORM_PS1) || defined(DOOMO_PLATFORM_SATURN)) && \
    !defined(DOOMO_PLATFORM_DC)
    w = DOOMO_MAX(w, plat_screen_w() * 2 + 160);
    up = DOOMO_MAX(up, plat_screen_h() * 2 + 380);
    down = DOOMO_MAX(down, plat_screen_h() * 2 + 200);
#endif
    x -= ow.camx;
    y -= ow.camy;
    return x >= -w * OWQ && x <= w * OWQ && y >= -up * OWQ && y <= down * OWQ;
}

static void build_billboards(void)
{
    int32_t draw_x, draw_y, vx0, vx1, vy0, vy1;
    int i, k, cx, cy, z, frame, near_n;
    static OwNearHead near_h;
    static uint8_t near_l[80];
    const DoomoImage *player_img;
    /* Keep prop animation on the overworld's simulation clock. A dialogue
     * pauses story_update(), but doomo_frame_count() continues: using the
     * global tick here can pick a different sprite frame on the console and
     * host reference when their dialogue captures land a tick apart. */
    uint32_t t = ow.t, t5 = t / 5;
    ow_bb_count = 0;
    /* Match ow_view_fill: the broad prefilter must follow the rendered
     * camera, not the unshifted follow target during a scripted creep or shake. */
    ow_cam_offset(&draw_x, &draw_y);
    draw_x += ow.camx + view_shake(0);
    draw_y += ow.camy + view_shake(1);
    ow_bb_focus(draw_x, draw_y);
    vx0 = draw_x - 640 * OWQ; vx1 = draw_x + 640 * OWQ;
    vy0 = draw_y - 700 * OWQ; vy1 = draw_y + 520 * OWQ;
#if !defined(DOOMO_PLATFORM_GBA) && (!defined(DOOMO_PLATFORM_PS1) || defined(DOOMO_PLATFORM_SATURN)) && \
    !defined(DOOMO_PLATFORM_DC)
    /* Native, PS2 and the Saturn (which builds the core in its PS1 setup
     * but draws the native top-down town) use four world units per pixel,
     * including their wider views. Keep the same generous margins beyond
     * the viewport: with the PS1's, a tree or lamp standing just below the
     * Saturn's screen lost the top that reaches into it. */
    vx0 = draw_x - DOOMO_MAX(640, plat_screen_w() * 2 + 160) * OWQ;
    vx1 = draw_x + DOOMO_MAX(640, plat_screen_w() * 2 + 160) * OWQ;
    vy0 = draw_y - DOOMO_MAX(700, plat_screen_h() * 2 + 380) * OWQ;
    vy1 = draw_y + DOOMO_MAX(520, plat_screen_h() * 2 + 200) * OWQ;
#endif
#ifdef DOOMO_PLATFORM_GBA
    ow_body_scroll_x = ((draw_x / OWQ) / 4 - 120) & ~1;
    ow_body_scroll_y = (draw_y / OWQ) / 4 - 80;
#endif
    frame = ow.moving ? ow_stride_frame(ow.anim) : 0;
    player_img = bodyspr_image_player(playas_avatar(), ow.dir, frame);
    /* props (V13: their cell, sprite, flags and frame count are in the prop,
     * set when it was loaded; the floor and the frame are still read here) */
    near_n = ow_near_props(&near_h, near_l, (int)sizeof near_l, draw_x / OWQ, draw_y / OWQ,
                           (vx1 - draw_x) / OWQ + 1, (draw_y - vy0) / OWQ + 1, (vy1 - draw_y) / OWQ + 1);
    for (k = 0; k < (near_n < 0 ? ow_prop_count : near_n); k++) {
        const OwProp *p = &ow_props[i = near_n < 0 ? k : near_l[k]];
        const DoomoImage *img;
        int flags;
        int32_t x = (int32_t)p->x * OWQ, y = (int32_t)p->y * OWQ;
        if (!p->spr || x < vx0 || x > vx1 || y < vy0 || y > vy1) continue;
        z = ow_floor_h(p->x / DOOMO_CELL_UNITS, p->y / DOOMO_CELL_UNITS) * DOOMO_HEIGHT_STEP;
        frame = OWP_NFR(p) > 1 ? (int)((t5 + (uint32_t)i) % (uint32_t)OWP_NFR(p)) : 0;
        img = sprite_image(p->spr, frame);
        flags = OWP_FL(p) | (p->type == THING_PROP_FOUNTAIN ? BB_KEEP_VISIBLE : 0);
#ifdef DOOMO_PLATFORM_GBA
        /* Do not let an entirely clipped prop consume space in the
         * deferred list while a visible resident waits behind it. */
        if (!ow_image_in_view(x, y + 8 * OWQ, z, img, flags)) continue;
#endif
        add_bb(x, y + 8 * OWQ, z, img, flags, 0);
    }
#ifdef DOOMO_PLATFORM_GBA
    /* In a free stroll the camera has no scripted cut or shake offset.
     * A 240x160 view covers +/-480x320 world units; leave room for
     * chibi width, shadows, hops and overhead markers. Avoid rendering
     * dozens of off-screen bodies from the oversized story prefetch box. */
    if (ow.visit)
        ownpc_add_billboards(draw_x - 544 * OWQ, draw_y - 368 * OWQ,
                             draw_x + 544 * OWQ, vy1);
    else
#endif
        ownpc_add_billboards(vx0, vy0, vx1, vy1);
    /* side quest spots (the hero's) */
    if (!ow.visit && playas_is_hero()) {
        SideSpot sp[8];
        int n = side_spots(ow.map, sp, 8);
        for (i = 0; i < n; i++) {
            int32_t x = (int32_t)sp[i].x * OW_CELL + OW_CELL / 2, y = (int32_t)sp[i].y * OW_CELL + OW_CELL / 2;
            z = ow_floor_h(sp[i].x, sp[i].y) * DOOMO_HEIGHT_STEP + 8 + (int)(ui_wave((int)t, 30, 6));
            add_bb(x, y, z, sprite_image(SPR_SPARKLE, (int)(t / 3) & 3), BB_FULLBRIGHT, 4);
            add_bb(x, y, z + 40, owfx_marker(NPCF_SIDE, (int)t), BB_FULLBRIGHT | BB_KEEP_VISIBLE, 2);
        }
    }
    /* the pet */
    if (!ow.visit) {
        const DoomoImage *pimg = NULL;
        if (pet_exists()) pimg = sprite_image(SPR_PET, (int)(t / 6) & 3);
        else if (inv_count(ITEM_DOOMOGACHI_EGG)) pimg = sprite_image(SPR_EGG, (int)(t / 12) & 1);
        if (pimg) {
            cx = ow.petx / OW_CELL;
            cy = ow.pety / OW_CELL;
            z = ow_floor_h(cx, cy) * DOOMO_HEIGHT_STEP;
            if (ow.moving) z += (int)(((t * 2) & 7) < 4 ? ((t * 2) & 7) : 8 - ((t * 2) & 7)) * 3;
            add_bb(ow.petx, ow.pety + 2 * OWQ, z, pimg, BB_SHADOW | BB_KEEP_VISIBLE | (ow.petx > ow.px ? BB_FLIPX : 0), 0);
        }
    }
    /* the player */
    {
        cx = ow.px / OW_CELL;
        cy = ow.py / OW_CELL;
        z = ow_floor_h(cx, cy) * DOOMO_HEIGHT_STEP;
        if (!ow.moving && ((t / 20) & 1)) z += 2;        /* breathing */
        add_bb(ow.px, ow.py, z, player_img, BB_SHADOW | BB_KEEP_VISIBLE, 1);
    }
    /* PA4: the hero, left where you switched away */
    if (!ow.visit && !playas_is_hero() && pa_hero_ok && pa_hero.map == ow.map) {
        int32_t hx = (int32_t)pa_hero.x * OWQ, hy = (int32_t)pa_hero.y * OWQ;
        z = ow_floor_h(hx / OW_CELL, hy / OW_CELL) * DOOMO_HEIGHT_STEP;
#ifdef DOOMO_PLATFORM_GBA
        if (ow_body_in_view(hx, hy, z))
#endif
        add_bb(hx, hy, z, bodyspr_image(DOOMO_PLAYER_ID, pa_hero.dir & 3, 0), BB_SHADOW | BB_KEEP_VISIBLE, 1);
    }
}

void ow_view_fill(DoomoOverworldView *v)
{
    int b = story_beat(), lvl = 0, tint = TINT_NONE;
    memset(v, 0, sizeof(*v));
    v->map = &doomo_map;
    {
        int32_t ox, oy;
        ow_cam_offset(&ox, &oy);                   /* --- S1 M5: brake + creep --- */
        v->cx = INT2FIX((ow.camx + ox + view_shake(0)) / OWQ);
        v->cy = INT2FIX((ow.camy + oy + view_shake(1)) / OWQ);
    }
    v->vx = 0;
    v->vy = 0;
    v->vw = (int16_t)plat_screen_w();
    v->vh = (int16_t)plat_screen_h();
    v->sprites = ow_bb;
    v->sprite_count = ow_bb_count;
    v->daylight = (uint8_t)owfx_daylight();
    /* The map remains static while DIALOG is above STORY. Use the map's
     * own tick for animated water/lava/slime, not the still-running global
     * frame count. This makes the terrain phase deterministic across the
     * Flycast and software-PVR screenshot capture paths without changing
     * the textures, draw distance, lighting or comparison threshold. */
    v->time = (uint16_t)ow.t;
    if (ow.map == MAPID_HAHALAND_INVADED) {
        tint = TINT_RED;
        lvl = 2 + (ui_wave((int)doomo_frame_count(), 90, 2) + 2) / 3;
    } else if (ow.map == MAPID_HELLVILE) {
        tint = TINT_PURPLE;
        lvl = 4;
    } else if (ow.map == MAPID_HAHALAND && !ow.visit) {
        /* the purple fog leaks over the Wall in chapters 1-2 */
        int cx = ow.px / OW_CELL;
        if (b < BEAT_C3_ERUPTION && cx >= 44) { tint = TINT_PURPLE; lvl = (cx - 42) / 2 + (b >= BEAT_C2_VAPOR ? 1 : 0); }
        else if (b >= BEAT_C2_VAPOR && b < BEAT_C3_ERUPTION) { tint = TINT_PURPLE; lvl = 1; }
    }
    v->tint = (uint8_t)tint;
    v->tint_level = (uint8_t)DOOMO_CLAMP(lvl, 0, 8);
}

/* ---- SP5 (G-D1): the held dialogue backdrop (docs/GBA.md "D") ----------------------------------------------------
 * Under a dialogue box the story's update does not run (SCENE_DIALOG is on top): the world stands still, and only
 * its clock-driven idle animations (props, the pet's bob, sparkles, the invaded tint pulse) and the HUD's would
 * move. So once the box has slid in and nothing else on screen moves, the world is drawn one last time, the
 * platform keeps a clean copy of the band the box draws in (plat_hold_band), and the next frames keep that picture
 * (plat_hold_frame(2): both pages carry it), put the band back and draw only the dialogue on it. The idle
 * animations pause while a box is up: a pixel change (SPEED DEFAULTS 2026-11-08). Anything that moves (a flash,
 * fade, shake or banner, a toast, a camera effect, the pet's "beep.", a gag, the pause, a scene over the dialogue,
 * a choice window taller than the band, the box sliding in) is drawn in full as before; the hold starts again when
 * it settles. A platform without the hooks (the defaults) always draws in full. */
static uint8_t dh;                     /* 0 off, 1 the band was kept on the frame just drawn, 2 held */
static int16_t dh_top;                 /* the band's top row as kept */
static PlatBand dh_band;
static uint32_t dh_frame;              /* doomo_frame_count() of the story's last draw call */

static int dh_still(PlatBand *b)
{
    int y, x0, y0, x1, y1;
    if (ow.pause || ow.fade || ow.flash || ow.shake || (ow.banner_t && !OW_CARD_STILL())) return 0;
    if (!ui_dialog_active() || scene_drawn_above() != &SCENE_DIALOG || ui_toast_pending()) return 0;
    if (!camfx_idle() || (!ow.visit && !ow_spawn_idle())) return 0;
    if (!ui_dialog_band(&y, &x0, &y0, &x1, &y1)) return 0;
    memset(b, 0, sizeof(*b));
    b->y_need = (int16_t)y;
    b->y_want = (int16_t)DOOMO_MAX(0, y - 12);     /* room for a 3-option choice window */
    b->cx0 = (int16_t)x0;
    b->cy0 = (int16_t)y0;
    b->cx1 = (int16_t)x1;
    b->cy1 = (int16_t)y1;
    return 1;
}

static void dh_off(void)
{
    if (dh == 2) plat_hold_frame(0);
    if (dh) plat_hold_band(PLAT_BAND_DROP, NULL);
    dh = 0;
}

/* 1: this frame is held (the band is back, the dialogue draws on it); 0: draw in full */
static int dh_held(void)
{
    PlatBand b;
    int ok;
    if (!dh) return 0;
    ok = dh_still(&b) && b.y_need >= dh_top && b.cx0 == dh_band.cx0 && b.cy0 == dh_band.cy0 &&
         b.cx1 == dh_band.cx1 && b.cy1 == dh_band.cy1;
    if (ok) ok = dh == 1 ? plat_hold_frame(2) : plat_hold_frame(4);
    if (ok && plat_hold_band(PLAT_BAND_RESTORE, &dh_band)) {
        dh = 2;
        return 1;
    }
    dh_off();
    return 0;
}

static void story_draw(void)
{
    DoomoOverworldView v;
    int sw = plat_screen_w(), sh = plat_screen_h();
    {
        uint32_t f = doomo_frame_count();
        if (dh && dh_frame + 1 != f) dh_off();     /* the story was not drawn on the last tick: a scene covered it */
        if (dh && !ui_dialog_active() && !ow.pause) dh_off();   /* the box closed (also on a skipped tick) */
        dh_frame = f;
    }
    if (!ow.started) { dh_off(); plat_clear(PAL_UI_PINK); return; }
    /* a scene popped this tick may have taken the scratch (before the
     * draw-skip test, so every platform rebuilds on the same tick) */
    ow_scratch_ensure();
    /* timers run with the picture, also under dialogue boxes */
    if (ow.fade) ow.fade--;
    if (ow.flash) ow.flash--;
    if (ow.shake) ow.shake--;
    if (ow.banner_t && !OW_CARD_STILL()) ow.banner_t--;
    if (!ow.visit && ui_dialog_active()) ow_spawn_under_dialog();   /* --- S1 M5: "beep." --- */
    if (plat_draw_skipped()) return;
    if (ow.pause && pause_held == 2) {
        /* P2/P3: anything else on screen (toast, dialogue, a modal over us, a
         * flash) or a platform that lost the hold: back to the full redraw */
        if (scene_top() == &SCENE_STORY && !ui_toast_pending() && !ui_dialog_active() &&
            !ow.flash && !ow.fade && plat_hold_frame(4)) {
            owfx_draw_pause_ex(1);
            return;
        }
        plat_hold_frame(0);
        pause_held = 0;
        pause_gaveup = 1;
    }
    if (ow.pause && pause_held) { owfx_draw_pause(); return; }   /* U4: the world is the held frame */
    if (dh_held()) return;                         /* SP5: the world is the held frame, the band is back */
    bodyspr_batch_begin();
    build_billboards();
    ow_view_fill(&v);
    plat_overworld(&v);
    bodyspr_batch_end();
    owfx_draw_world();
    if (!ow.visit) ow_spawn_draw();                /* --- S1 M5 --- */
    camfx_apply();                                 /* --- S1 M5: the world shakes, the HUD does not (PS1) --- */
    owfx_draw_hud();
    if (ow.pause) {
        owfx_draw_pause();
        if (ow.pause_t >= 12 && !ow.flash && !ow.fade) pause_full_ok = 1;   /* a settled frame was drawn in full */
    }
    if (ow.flash) plat_checker(0, 0, sw, sh, ow.flash_col);
    if (ow.fade) plat_shade_rect(0, 0, sw, sh, DOOMO_CLAMP(15 - ow.fade, 0, 15));
    if (!dh) {                                     /* SP5: a still world under a settled box: keep its band */
        PlatBand b;
        if (dh_still(&b)) {
            int top = plat_hold_band(PLAT_BAND_SAVE, &b);
            if (top >= 0) { dh = 1; dh_top = (int16_t)top; dh_band = b; }
        }
    }
#ifdef DOOMO_PLATFORM_GBA
    if (!ow.pause && !ui_dialog_active() && scene_top() == &SCENE_STORY)
        bodyspr_warm_turns(playas_avatar(), ow.dir);
#endif
}

const DoomoScene SCENE_STORY = {
    "STORY", story_enter, story_leave, story_update, story_draw, 0
};

/* ---- S1 M5: the overworld as a beat host (SPEC C6). The scheduler is
 * resident; the host kinds come back here: NPC / ACT acts, CAM moves, the
 * SAY / CAPTION lines (decoded from the packs into the dialogue queue) and
 * the iris around the player. ------------------------------------------------ */
static uint8_t ow_beat_on;

void ow_run_beat(const BeatScript *s)
{
    beat_start(s);
    ow_beat_on = beat_running() ? 1 : 0;
    ow_spawn_quiet(150);
}

int ow_beat_live(void) { return ow_beat_on; }

static void ow_beat_event(const BeatEv *e)
{
    char line[200];
    switch (e->op) {
    case BOP_NPC: ownpc_act(e->a, e->b & 0xFF, (e->b >> 8) & 0xFF); break;
    case BOP_ACT: ownpc_act(e->a, e->b, 0); break;
    case BOP_CAM: ow_cam(e->a, e->b); break;
    case BOP_SAY: case BOP_CAPTION:
        if (txt_get((uint16_t)e->b, line, (int)sizeof(line)) >= 0)
            ui_say_ex(e->op == BOP_SAY ? e->a : -1, EXPR_NEUTRAL, 0, line);
        break;
    case BOP_IRIS_OUT: case BOP_IRIS_IN: {
        int sx, sy;
        owfx_world_to_screen(ow.px, ow.py, &sx, &sy);
        if (e->op == BOP_IRIS_OUT) camfx_iris_out(sx, sy - 12, 18 + ((e->b >> 7) & 63) * 2, (e->b >> 6) & 1, e->b & 63);
        else camfx_iris_in(sx, sy - 12, 18, (e->b >> 6) & 1, e->b & 63);
        break; }
    case BOP_EXPR: case BOP_POP: case BOP_SHOT: case BOP_CUT: case BOP_INSERT: case BOP_TWITCH:
    case BOP_TINT: case BOP_HEADTURN:
        if (e->op == BOP_HEADTURN) ownpc_act(e->a, NACT_HEAD_TURN, e->b);
        if (e->op == BOP_TWITCH) ownpc_act(e->a, e->b ? NACT_TWITCH : NACT_THAW, 0);
        break;
    default: break;
    }
}

void ow_beat_step(void)
{
    int r, guard = 32;
    if (btn_pressed(BTN_A)) beat_press_a();
    do {
        r = beat_tick();
        if (r == BT_EXT) ow_beat_event(beat_ext_event());
    } while (r == BT_EXT && guard-- > 0);
    if (r == BT_DONE) { ow_beat_on = 0; ow_spawn_quiet(300); }
}
