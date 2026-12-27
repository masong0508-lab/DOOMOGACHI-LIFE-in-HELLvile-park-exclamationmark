/* test_combat.c - the shooter (owner: action): the debug autopilot plays
 * the Vape Cellar to the exit, every weapon frame kills a demon, demons
 * gib per the gore option, infight and get charmed, the player can die,
 * doors / lifts / secrets / pickups / keys work in a live session, Lord
 * Vapula's death opens the summit exit, the third-person camera never sits
 * in a wall, and the COMBAT / WORKSHOP / WELD_GAME / ARENA scenes run
 * through their menus. Screens land in the test tmp dir. */
#include "test.h"
#include "../src/combat_int.h"
#include "../src/actor_stripes.h"
#include "../src/combat_bot_grid.h"
#include "../src/weld_int.h"

static void frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); }
static void tick(uint32_t b) { input_update(b); combat_tick(); }

static void open_combat_floor(void)
{
    int i;
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 10, 10, 0);
    actors_clear();
    for (i = 0; i < doomo_map.w * doomo_map.h; i++) {
        DoomoCell *cell = &doomo_map.cells[i];
        memset(cell, 0, sizeof(*cell));
        cell->ceil_tex = DOOMO_TEX_SKY;
    }
    doomo_player.z = 0;
}

static DoomoActor *pursuing_demon(int x, int y, int angle)
{
    int slot = combat_spawn(THING_BONE_JESTER, x, y, angle);
    DoomoActor *demon = &doomo_actors[slot];
    demon->state = AST_CHASE;
    demon->target = TARGET_PLAYER;
    demon->cooldown = 255;
    return demon;
}

static int solid_contains(fix16 x, fix16 y, int slot)
{
    uint8_t near[ACTOR_MAX];
    int i, n = actor_solid_candidates(near, x, y, 0, ACTOR_MAX);
    for (i = 0; i < n; i++) if (near[i] == slot) return 1;
    return 0;
}

TEST(combat_collision_index_updates_lifecycle_without_rebuilding)
{
    int first, second, late, recycled;
    fix16 x0 = INT2FIX(160), x1 = INT2FIX(672), y = INT2FIX(160);
    open_combat_floor();
    first = actor_spawn_demon(THING_BONE_JESTER, x0, y, 0, 0, 0);
    CHECK(first >= 0);
    if (first < 0) return;
    CHECK(solid_contains(x0, y, first));
    CHECK_EQ(actor_solid_rebuilds(), 1);

    second = actor_spawn_demon(THING_IMPLING, x1, y, 0, 0, 0);
    CHECK(second >= 0);
    if (second < 0) return;
    CHECK(solid_contains(x1, y, second));
    CHECK(!solid_contains(x0, y, second));
    CHECK_EQ(actor_solid_rebuilds(), 1);
    CHECK(actor_damage(first, doomo_actors[first].hp, PLAYER_OWNER, 0, 0, 0, 0));
    CHECK(!solid_contains(x0, y, first));
    CHECK_EQ(actor_solid_rebuilds(), 1);

    /* Explicitly retiring a slot is legal in the existing allocator.
     * It must not leave the recycled demon at its old indexed position. */
    doomo_actors[second].flags = 0;
    recycled = actor_spawn_demon(THING_IMPLING, x0, y, 0, 0, 0);
    CHECK_EQ(recycled, second);
    CHECK(solid_contains(x0, y, recycled));
    CHECK(!solid_contains(x1, y, recycled));
    CHECK_EQ(actor_solid_rebuilds(), 1);

    late = actor_spawn_demon(THING_IMPLING, x1, y, 1, 0, 0);
    CHECK(late >= 0);
    if (late < 0) return;
    CHECK(!solid_contains(x1, y, late));
    doomo_actors[late].timer = 13;
    actors_tick();
    CHECK(doomo_actors[late].flags & AF_SHOOTABLE);
    CHECK(solid_contains(x1, y, late));
    CHECK_EQ(actor_solid_rebuilds(), 1);

    /* A scripted move updates the recorded slot without a full rebuild. */
    doomo_actors[late].x = x0;
    actor_solid_bounds_changed(&doomo_actors[late]);
    CHECK(solid_contains(x0, y, late));
    CHECK(!solid_contains(x1, y, late));
    CHECK_EQ(actor_solid_rebuilds(), 1);

    /* A retired slot's old position might already have been replaced
     * by a script. Remove the recorded placement before slot reuse. */
    doomo_actors[late].flags = 0;
    doomo_actors[late].x = x1;
    recycled = actor_spawn_demon(THING_IMPLING, x1, y, 0, 0, 0);
    CHECK_EQ(recycled, late);
    CHECK(solid_contains(x1, y, recycled));
    CHECK(!solid_contains(x0, y, recycled));
    CHECK_EQ(actor_solid_rebuilds(), 1);
}

TEST(combat_live_view_keeps_awakened_demons)
{
    DoomoView3D v;
    int i, found, slot;
    open_combat_floor();
    doomo_player.camera = CAM_FIRST_PERSON;
    slot = combat_spawn(THING_BONE_JESTER, 11, 10, 0);
    CHECK(slot >= 0);
    if (slot < 0) return;
    doomo_actors[slot].state = AST_DORMANT;
    combat_build_view(&v);
    found = 0;
    for (i = 0; i < v.sprite_count; i++)
        if (v.sprites[i].x == doomo_actors[slot].x && v.sprites[i].y == doomo_actors[slot].y) found++;
    CHECK_EQ(found, 0);
    doomo_actors[slot].state = AST_CHASE;
    combat_build_view(&v);
    found = 0;
    for (i = 0; i < v.sprite_count; i++)
        if (v.sprites[i].x == doomo_actors[slot].x && v.sprites[i].y == doomo_actors[slot].y) found++;
    CHECK_EQ(found, 1);
}

TEST(combat_lock_retires_on_death_and_slot_reuse)
{
    int slot, replacement;
    open_combat_floor();
    slot = combat_spawn(THING_BONE_JESTER, 11, 10, 0);
    CHECK(slot >= 0);
    if (slot < 0) return;
    doomo_actors[slot].state = AST_CHASE;
    doomo_player.lock_target = (int16_t)slot;
    CHECK_EQ(actor_damage(slot, doomo_actors[slot].hp, PLAYER_OWNER, 0, 0, 0, 0), 1);
    CHECK_EQ(doomo_player.lock_target, -1); /* before any player tick/hitstop */

    actors_clear();
    slot = combat_spawn(THING_BONE_JESTER, 11, 10, 0);
    CHECK(slot >= 0);
    if (slot < 0) return;
    doomo_player.lock_target = (int16_t)slot;
    doomo_actors[slot].flags = 0;
    replacement = combat_spawn(THING_IMPLING, 12, 10, 0);
    CHECK_EQ(replacement, slot);
    CHECK_EQ(doomo_player.lock_target, -1);
}

TEST(combat_splash_preserves_fractional_fringe_and_height)
{
    static const int dx[] = { 80, -80, 81, -81, 60, 56, 0 };
    static const int dy[] = { 0, 0, 0, 0, 60, 56, 0 };
    int slots[7], hp[7], i;
    fix16 x = INT2FIX(12 * CELLU + 32), y = INT2FIX(10 * CELLU + 32);
    open_combat_floor();
    for (i = 0; i < 7; i++) {
        fix16 rx = dx[i] < 0 ? -INT2FIX(-dx[i]) : INT2FIX(dx[i]);
        DoomoActor *o;
        if (i == 0) rx += 65535;
        if (i == 1) rx -= 65535;
        slots[i] = actor_spawn_demon(THING_BRUTE, x + rx, y + INT2FIX(dy[i]), 0, 0, 0);
        CHECK(slots[i] >= 0);
        if (slots[i] < 0) return;
        o = &doomo_actors[slots[i]];
        o->state = AST_CHASE;
        o->radius = 16;
        o->z = i == 6 ? INT2FIX(65) : 0;
        hp[i] = o->hp;
    }
    actor_splash(x, y, 0, 64, 40, PLAYER_OWNER, 0);
    for (i = 0; i < 7; i++) {
        DoomoActor *o = &doomo_actors[slots[i]];
        int dd = DOOMO_MAX(0, FIX2INT(fx_dist(o->x - x, o->y - y)) - 16);
        int damage = dd <= 64 && i != 6 ? 40 * (64 - dd * 3 / 4) / 64 : 0;
        CHECK_EQ(o->hp, hp[i] - damage);
    }
    CHECK(doomo_actors[slots[0]].hp < hp[0]);
    CHECK(doomo_actors[slots[1]].hp < hp[1]);
    CHECK_EQ(doomo_actors[slots[2]].hp, hp[2]);
    CHECK_EQ(doomo_actors[slots[3]].hp, hp[3]);
}

TEST(combat_projectile_skips_a_vertically_separated_first_slot)
{
    int p, a, b, ha, hb;
    fix16 x = INT2FIX(12 * CELLU + 32), y = INT2FIX(10 * CELLU + 32);
    open_combat_floor();
    p = actor_projectile(PK_CANDY, PLAYER_OWNER, x, y, INT2FIX(20),
                         0, 0, 0, 10, 0, 0, NO_TARGET);
    a = actor_spawn_demon(THING_BRUTE, x, y, 0, 0, 0);
    b = actor_spawn_demon(THING_BRUTE, x, y, 0, 0, 0);
    CHECK(p >= 0 && a > p && b > a);
    if (p < 0 || a <= p || b <= a) return;
    doomo_actors[a].z = INT2FIX(100);
    doomo_actors[b].z = 0;
    doomo_actors[a].state = doomo_actors[b].state = AST_CHASE;
    doomo_actors[a].cooldown = doomo_actors[b].cooldown = 255;
    ha = doomo_actors[a].hp; hb = doomo_actors[b].hp;
    actors_tick();
    CHECK_EQ(doomo_actors[a].hp, ha);
    CHECK_EQ(doomo_actors[b].hp, hb - 10);
}

static void fire_once_ctl(CombatCtl *ctl)
{
    memset(ctl, 0, sizeof(*ctl));
    ctl->fire = ctl->fire_pressed = 1;
}

TEST(combat_rail_retains_six_nearest_in_a_crowded_line)
{
    int i, slots[7], hp[7], assist = opt_get(OPT_AIM_ASSIST);
    void (*old_bot)(CombatCtl *) = combat_bot_fn;
    open_combat_floor();
    doomo_player.camera = CAM_FIRST_PERSON;
    opt_set(OPT_AIM_ASSIST, 0);
    for (i = 0; i < 7; i++) {
        slots[i] = combat_spawn(THING_BONE_JESTER, 11 + i, 10, 0);
        CHECK(slots[i] >= 0);
        if (slots[i] < 0) { opt_set(OPT_AIM_ASSIST, assist); return; }
        doomo_actors[slots[i]].state = AST_CHASE;
        doomo_actors[slots[i]].cooldown = 255;
        hp[i] = doomo_actors[slots[i]].hp;
    }
    /* One deterministic rail shot through seven aligned targets. */
    memset(&combat_ws, 0, sizeof combat_ws);
    combat_ws.behaviour = WB_RAIL;
    combat_ws.ammo_type = 0xff;
    combat_ws.damage = 8;
    combat_ws.range = 16;
    combat_ws.quiet = 1;
    combat_px.raise = 0;
    combat_bot_fn = fire_once_ctl;
    combat_tick();
    combat_bot_fn = old_bot;
    opt_set(OPT_AIM_ASSIST, assist);
    CHECK_EQ(combat_st.shots, 1);
    CHECK_EQ(combat_st.hits, 6);
    for (i = 0; i < 6; i++) CHECK(doomo_actors[slots[i]].hp < hp[i]);
    CHECK_EQ(doomo_actors[slots[6]].hp, hp[6]);
}

TEST(combat_impact_billboard_flag_reaches_renderer)
{
    DoomoView3D v;
    int i, slot, found = 0, flags, scale, zoff;
    DoomoActor gib = {0};
    open_combat_floor();
    doomo_player.camera = CAM_FIRST_PERSON;
    slot = actor_fx(SPR_PUFF, doomo_player.x + INT2FIX(32),
                    doomo_player.y, doomo_player.z + INT2FIX(24), 3);
    CHECK(slot >= 0);
    CHECK(actor_image(&doomo_actors[slot], &flags, &scale, &zoff) != NULL);
    CHECK(flags & BB_EFFECT);
    CHECK(zoff < 0);
    combat_build_view(&v);
    for (i = 0; i < v.sprite_count; ++i)
        if (v.sprites[i].x == doomo_actors[slot].x && v.sprites[i].y == doomo_actors[slot].y &&
            (v.sprites[i].flags & BB_EFFECT)) found++;
    CHECK_EQ(found, 1);

    /* Similar art used as a physical fragment must remain unbounded. */
    gib.type = AK_GIB;
    gib.spr = SPR_PUFF;
    CHECK(actor_image(&gib, &flags, &scale, &zoff) != NULL);
    CHECK_EQ(flags & BB_EFFECT, 0);
    CHECK_EQ(zoff, 0);
}

TEST(combat_fatal_burn_cannot_restart_a_melee_attack_or_a_boss_phase)
{
    const int types[] = { THING_BONE_JESTER, THING_LORD_VAPULA };
    for (int n = 0; n < 2; n++) {
        open_combat_floor();
        int slot = combat_spawn(types[n], 10, 10, 0);
        CHECK(slot >= 0);
        DoomoActor *a = &doomo_actors[slot];
        a->x = doomo_player.x;
        a->y = doomo_player.y;
        a->state = AST_CHASE;
        a->target = TARGET_PLAYER;
        a->hp = 1;
        a->anim = 9;
        a->aux = 8;
        a->cooldown = 0;
        a->status_fx = ST_BURN;
        int health = doomo_player.hp;
        actors_tick();
        CHECK(a->hp <= 0);
        CHECK_EQ(a->state, AST_DYING);
        CHECK_EQ(a->flags & AF_SHOOTABLE, 0);
        for (int t = 0; t < 24; t++) actors_tick();
        CHECK_EQ(a->state, AST_DEAD);
        CHECK_EQ(doomo_player.hp, health);
    }
}

TEST(combat_wedged_flyer_holds_altitude_until_its_footprint_is_clear)
{
    open_combat_floor();
    int slot = combat_spawn(THING_VAPE_WRAITH, 12, 10, 0);
    CHECK(slot >= 0);
    DoomoActor *a = &doomo_actors[slot];
    a->state = AST_CHASE;
    a->target = TARGET_PLAYER;
    a->cooldown = 255;
    a->x = INT2FIX(12 * CELLU + 1);
    a->z = INT2FIX(96);
    doomo_map.cells[10 * doomo_map.w + 11].wall = TEX_RUST_METAL;
    actors_tick();
    CHECK_EQ(a->z, INT2FIX(96));
    doomo_map.cells[10 * doomo_map.w + 11].wall = 0;
    a->x = INT2FIX(12 * CELLU + CELLU / 2);
    actors_tick();
    CHECK(a->z < INT2FIX(96));
}

TEST(combat_stride_components_match_fixed_multiply)
{
    int speed, angle, sh;
    /* All authored speeds fit 0..477 after difficulty/boss boosts.
     * Exercise all angles at actual demon speed bounds and sample
     * every supported speed, with all three movement magnitudes. */
    for (speed = 0; speed <= 477; ++speed) {
        int step = (speed == 0 || speed == 477 || speed == 44) ? 1 : 73;
        for (angle = 0; angle < 4096; angle += step)
            for (sh = 2; sh <= 4; ++sh) {
                fix16 stride = INT2FIX(speed) >> sh;
                fix16 dx, dy;
                actor_stride_xy(angle, speed, (unsigned)sh, &dx, &dy);
                CHECK_EQ(actor_stride_component(fx_cos(angle), speed, (unsigned)sh),
                         FIXMUL(fx_cos(angle), stride));
                CHECK_EQ(actor_stride_component(fx_sin(angle), speed, (unsigned)sh),
                         FIXMUL(fx_sin(angle), stride));
                CHECK_EQ(dx, FIXMUL(fx_cos(angle), stride));
                CHECK_EQ(dy, FIXMUL(fx_sin(angle), stride));
                if (sh == 4) {
                    int slack = (speed >> 4) + 1;
                    CHECK(dx >= -INT2FIX(slack) && dx <= INT2FIX(slack));
                    CHECK(dy >= -INT2FIX(slack) && dy <= INT2FIX(slack));
                }
            }
    }
}

TEST(combat_pursuit_turns_through_an_arc)
{
    DoomoActor *demon;
    fix16 start;
    int t;
    open_combat_floor();
    demon = pursuing_demon(13, 10, 0);
    start = demon->x;
    actors_tick();
    CHECK(demon->x > start);           /* a target behind it cannot reverse its step instantly */
    for (t = 0; t < 75; t++) {
        int before = demon->angle;
        int turn;
        actors_tick();
        turn = ((demon->angle - before + 2048) & DOOMO_ANG_MASK) - 2048;
        CHECK(turn >= -256 && turn <= 256);
    }
    CHECK(demon->x < start - INT2FIX(32));
}

TEST(combat_pursuit_moves_around_a_wall_head_on)
{
    DoomoActor *demon;
    int t, crossed = 0;
    open_combat_floor();
    doomo_map.cells[10 * doomo_map.w + 12].wall = TEX_BONE_WALL;
    demon = pursuing_demon(13, 10, 2048);
    for (t = 0; t < 160; t++) {
        actors_tick();
        CHECK(cw_fits(demon->x, demon->y, demon->radius, FIX2INT(demon->z),
                      demon->height, DOOMO_STEP_UP, NULL, NULL));
        if (demon->x < INT2FIX(12 * CELLU)) { crossed = 1; break; }
    }
    CHECK(crossed);
}

TEST(combat_controls_turn_the_new_way_on_reversal)
{
    int t, angle;
    open_combat_floor();
    opt_set(OPT_CONTROL_SCHEME, CONTROLS_MODERN);
    opt_set(OPT_TURN_SWAP, 0);
    input_set_feel(1);
    for (t = 0; t < 12; t++) tick(BTN_R);
    angle = doomo_player.angle;
    tick(BTN_L);
    input_set_feel(0);
    CHECK(((doomo_player.angle - angle + 2048) & DOOMO_ANG_MASK) - 2048 < 0);
}

TEST(combat_controls_keep_digital_forward_with_analog_strafe)
{
    int t;
    fix16 x, y;
    open_combat_floor();
    opt_set(OPT_CONTROL_SCHEME, CONTROLS_MODERN);
    input_set_analog(1, 100, 0, 0, 0, 0);
    x = doomo_player.x;
    y = doomo_player.y;
    for (t = 0; t < 8; t++) tick(BTN_UP);
    input_set_analog(0, 0, 0, 0, 0, 0);
    CHECK(doomo_player.x > x + INT2FIX(4));
    CHECK(doomo_player.y > y + INT2FIX(4));
}

/* Render the current combat frame (view + HUD); returns how many view
 * pixels the renderer left unpainted (the frame is cleared to red first). */
static int render_combat(const char *name)
{
    DoomoView3D v;
    char path[512];
    int i, holes = 0;
    combat_build_view(&v);
    plat_clear(PAL_UI_RED);
    plat_view3d(&v);
    if (!v.tint_level)
        for (i = 0; i < nat_w * nat_h; i++) holes += nat_fb[i] == PAL_UI_RED;
    combat_draw_hud();
    if (name) {
        snprintf(path, sizeof(path), "%s/combat_%s.png", test_tmp_dir, name);
        nat_png_write(path, nat_fb, nat_w, nat_h, 2);
    }
    return holes;
}

static void shot(const char *name)
{
    char path[512];
    plat_begin_frame();
    scene_draw();
    plat_end_frame();
    snprintf(path, sizeof(path), "%s/scene_%s.png", test_tmp_dir, name);
    nat_png_write(path, nat_fb, nat_w, nat_h, 2);
}

static int count_gibs(int spr)
{
    int i, n = 0;
    for (i = 0; i < ACTOR_MAX; i++)
        if ((doomo_actors[i].flags & AF_USED) && doomo_actors[i].type == AK_GIB && doomo_actors[i].spr == spr) n++;
    return n;
}

static int find_actor(int type)
{
    int i;
    for (i = 0; i < ACTOR_MAX; i++)
        if ((doomo_actors[i].flags & AF_USED) && doomo_actors[i].type == type && doomo_actors[i].hp > 0) return i;
    return -1;
}

static int cell_of(fix16 v) { return FIX2INT(v) / DOOMO_CELL_UNITS; }

/* first cell of the current map with all of `flags` (and tag if >= 0) */
static int find_cell(int flags, int tag, int *cx, int *cy)
{
    int i;
    for (i = 0; i < doomo_map.w * doomo_map.h; i++) {
        const DoomoCell *c = &doomo_map.cells[i];
        if ((c->flags & flags) == flags && !c->wall && (tag < 0 || c->tag == tag)) {
            *cx = i % doomo_map.w;
            *cy = i / doomo_map.w;
            return 1;
        }
    }
    return 0;
}

/* Reference footprint scan for the shared collision fast-path. Exercise
 * its one-tile and boundary paths across the four heavy Breach maps plus
 * the tutorial, including animated door/lift cells. Keep out-parameters
 * identical even when the requested fit fails. */
static int ref_cw_fits(fix16 x, fix16 y, int r, int z, int h, int step, int *fl, int *ce)
{
    int x0 = (FIX2INT(x) - r) / CELLU, x1 = (FIX2INT(x) + r) / CELLU;
    int y0 = (FIX2INT(y) - r) / CELLU, y1 = (FIX2INT(y) + r) / CELLU;
    int cx, cy, maxf = -30000, minc = SKY_CEIL;
    if (x < INT2FIX(r) || y < INT2FIX(r)) return 0;
    for (cy = y0; cy <= y1; cy++)
        for (cx = x0; cx <= x1; cx++) {
            int f, c;
            if (cw_solid(cx, cy)) return 0;
            f = cw_floor(cx, cy);
            c = cw_ceil(cx, cy);
            if (f > z + step) return 0;
            if (f > maxf) maxf = f;
            if (c < minc) minc = c;
        }
    if (fl) *fl = maxf;
    if (ce) *ce = minc;
    return minc - DOOMO_MAX(maxf, z) >= h;
}

/* Fixed parameters and live geometry during each retry sequence.
 * The old full fit query is the oracle; moving doors/lifts update only
 * between sequences, as they do between actual actor ticks. */
TEST(combat_walk_retry_cache_matches_live_footprints)
{
    static const int ids[] = { MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS,
        MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL };
    uint32_t state = 0x892b413du;
    unsigned m, i, hits = 0;
    for (m = 0; m < sizeof(ids)/sizeof(ids[0]); ++m) {
        int cx, cy;
        map_load_def(doomo_maps[ids[m]]);
        for (cy = 0; cy < doomo_map.h; ++cy)
            for (cx = 0; cx < doomo_map.w; ++cx)
                if (doomo_map.cells[cy * doomo_map.w + cx].flags & (CELL_LIFT | CELL_DOOR))
                    map_use(&doomo_map, cx, cy);
        for (i = 0; i < 2048; ++i) {
            ActorWalkFit cache = {0};
            int px, py, radius, z, height, step, j;
            state = state * 1664525u + 1013904223u;
            px = (int)(state % (doomo_map.w * CELLU + 64u)) - 32;
            state = state * 1664525u + 1013904223u;
            py = (int)(state % (doomo_map.h * CELLU + 64u)) - 32;
            radius = (int)(i % 37);
            z = cw_floor(px / CELLU, py / CELLU) + (int)(i % 17) - 8;
            height = 1 + (int)(i % 132);
            step = i & 1 ? DOOMO_STEP_UP : 255;
            if ((i & 15u) == 0) map_tick(&doomo_map);
            for (j = 0; j < 8; ++j) {
                fix16 x, y;
                int f0 = -9999, c0 = -9999, f1 = -9999, a, b;
                uint8_t next = cache.next;
                state = state * 1664525u + 1013904223u;
                x = INT2FIX(px + (int)(state % 13) - 6) + (fix16)(state & 65535u);
                state = state * 1664525u + 1013904223u;
                y = INT2FIX(py + (int)(state % 13) - 6) + (fix16)(state & 65535u);
                a = ref_cw_fits(x, y, radius, z, height, step, &f0, &c0);
                b = actor_walk_fits(&cache, x, y, radius, z, height, step, &f1);
                CHECK_MSG(a == b && (!a || f0 == f1), "retry fit map %d seq %u probe %d", ids[m], i, j);
                if (test_failed_now()) return;
                if (j && next == cache.next && cache.key[0] &&
                    x >= INT2FIX(radius) && y >= INT2FIX(radius) &&
                    FIX2INT(x) + radius < doomo_map.w * CELLU &&
                    FIX2INT(y) + radius < doomo_map.h * CELLU) hits++;
            }
        }
    }
    CHECK(hits > 10000);
}

TEST(combat_collision_single_tile_parity)
{
    static const uint8_t maps[] = { MAPID_VAPE_CELLAR, MAPID_CLOUD_NINE_SPIRE,
        MAPID_PLUSHIE_FACTORY, MAPID_GRAVEYARD_SHIFT, MAPID_HELLVILE_UNDERBELLY,
        MAPID_SUGAR_RUSH_SEWERS, MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL };
    static const int8_t offsets[] = { 0, -22, 22, 31 };
    static const uint8_t radii[] = { 0, 4, 14, 28, 36 };
    int m, cy, cx, oi, ri, checked = 0;
    for (m = 0; m < (int)(sizeof(maps) / sizeof(maps[0])); m++) {
        map_load_def(doomo_maps[maps[m]]);
        for (cy = 0; cy < doomo_map.h; cy += 2)
            for (cx = 0; cx < doomo_map.w; cx += 2)
                for (oi = 0; oi < (int)(sizeof(offsets) / sizeof(offsets[0])); oi++)
                    for (ri = 0; ri < (int)(sizeof(radii) / sizeof(radii[0])); ri++) {
                        fix16 x = INT2FIX(cx * CELLU + 32 + offsets[oi]);
                        fix16 y = INT2FIX(cy * CELLU + 32 - offsets[oi]);
                        int floor = cw_floor(cx, cy), f0 = -9999, c0 = -9999, f1 = -9999, c1 = -9999;
                        int z = floor + (oi == 3 ? 64 : 0);
                        int h = ri == 0 ? 0 : (ri == 1 ? 40 : 56);
                        int step = ri == 2 ? 255 : DOOMO_STEP_UP;
                        int expected = ref_cw_fits(x, y, radii[ri], z, h, step, &f0, &c0);
                        int got = cw_fits(x, y, radii[ri], z, h, step, &f1, &c1);
                        CHECK_EQ(got, expected);
                        CHECK_EQ(f1, f0);
                        CHECK_EQ(c1, c0);
                        checked++;
                    }
    }
    CHECK(checked > 1000);
}

/* Observe the actual actor update, but keep a dormant walker out of
 * AI, movement and attacks. The reference is the former full fit
 * query, including its untouched output on a wall or edge rejection. */
static void check_walker_support_at(DoomoActor *a, fix16 x, fix16 y, int radius)
{
    int px = FIX2INT(x), py = FIX2INT(y);
    int cx = px / CELLU, cy = py / CELLU, ce = 0;
    int floor = cw_floor(cx, cy);
    fix16 fz;
    if (px < radius || py < radius ||
        (px - radius) / CELLU != cx || (px + radius) / CELLU != cx ||
        (py - radius) / CELLU != cy || (py + radius) / CELLU != cy)
        ref_cw_fits(x, y, radius, 30000, 0, 30000, &floor, &ce);
    fz = INT2FIX(floor);
    a->x = x; a->y = y; a->radius = (uint8_t)radius;
    a->vx = a->vy = 0;
    a->state = AST_DORMANT;
    a->anim = a->timer = 0;
    a->z = fz - FIX_HALF;
    a->vz = FIX_HALF;
    actors_tick();
    CHECK_EQ(a->z, fz);
    CHECK_EQ(a->vz, 0);
    CHECK_EQ(a->state, AST_DORMANT);
    CHECK_EQ(a->anim, 1);
    CHECK_EQ(a->timer, 1);
    /* Still falling: keep the exact gravity step and don't snap early. */
    a->anim = a->timer = 0;
    a->z = fz + INT2FIX(8);
    a->vz = 0;
    actors_tick();
    CHECK_EQ(a->z, fz + INT2FIX(8) - 75366);
    CHECK_EQ(a->vz, -75366);
}

TEST(combat_walker_support_floor_parity)
{
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL,
        MAPID_SUGAR_RUSH_SEWERS, MAPID_PLUSHIE_FACTORY, MAPID_GRAVEYARD_SHIFT };
    static const int offsets[] = { 0, 15, 31, 63 };
    static const int radii[] = { 0, 14, 28, 36 };
    int m, cx, cy, o, r, checked = 0, lift_checks = 0;
    for (m = 0; m < (int)(sizeof(ids) / sizeof(ids[0])); m++) {
        DoomoActor *a;
        int slot;
        map_load_def(doomo_maps[ids[m]]);
        actors_clear();
        slot = actor_spawn_demon(THING_IMPLING, INT2FIX(CELLU), INT2FIX(CELLU),
                                 0, THF_DORMANT, 99);
        CHECK(slot >= 0);
        if (slot < 0) return;
        a = &doomo_actors[slot];
        a->flags &= (uint8_t)~AF_FLYING;
        for (cy = -1; cy <= doomo_map.h; cy += 5)
            for (cx = -1; cx <= doomo_map.w; cx += 5)
                for (o = 0; o < 4; o++)
                    for (r = 0; r < 4; r++) {
                        check_walker_support_at(a,
                            INT2FIX(cx * CELLU + offsets[o]) + FIX_HALF,
                            INT2FIX(cy * CELLU + 63 - offsets[o]),
                            radii[r]);
                        checked++;
                    }
        check_walker_support_at(a, INT2FIX(-1), INT2FIX(32), 14);
        check_walker_support_at(a, INT2FIX(doomo_map.w * CELLU - 1), INT2FIX(32), 14);
        check_walker_support_at(a, INT2FIX(32), INT2FIX(doomo_map.h * CELLU - 1), 14);
        /* Exercise live floor heights after explicitly using each lift. */
        for (cy = 0; cy < doomo_map.h; cy++)
            for (cx = 0; cx < doomo_map.w; cx++) {
                int lo, hi, j;
                if (!map_lift_range(&doomo_map, cx, cy, &lo, &hi) || lo == hi) continue;
                map_use(&doomo_map, cx, cy);
                for (j = 0; j < 6; j++) {
                    map_tick(&doomo_map);
                    check_walker_support_at(a, INT2FIX(cx * CELLU + 32),
                        INT2FIX(cy * CELLU + 32), 14);
                    check_walker_support_at(a, INT2FIX(cx * CELLU + 60),
                        INT2FIX(cy * CELLU + 32), 14);
                    lift_checks += 2;
                }
            }
    }
    actors_clear();
    CHECK(checked > 1000);
    CHECK(lift_checks > 0);
}

/* Native core is built with DOOMO_HITCHECK, which exposes the old wide
 * ray implementation for exact comparisons against the GBA fast path. */
extern fix16 cw_trace_reference(fix16 x0, fix16 y0, fix16 z0,
    fix16 dx, fix16 dy, fix16 slope, fix16 maxd,
    fix16 *hx, fix16 *hy, fix16 *hz);

static uint32_t trace_test_next(uint32_t *s)
{
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s;
}

TEST(combat_bounded_trace_matches_wide_on_priority_maps)
{
    static const int ids[] = { MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS,
        MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL };
    uint32_t seed = 0x57a31e29u;
    unsigned m, i;
    for (m = 0; m < sizeof(ids)/sizeof(ids[0]); ++m) {
        int cx, cy;
        map_load_def(doomo_maps[ids[m]]);
        /* Include live movers, not just authored floor and ceiling values. */
        for (cy = 0; cy < doomo_map.h; ++cy)
            for (cx = 0; cx < doomo_map.w; ++cx)
                if (doomo_map.cells[cy * doomo_map.w + cx].flags & (CELL_LIFT | CELL_DOOR))
                    map_use(&doomo_map, cx, cy);
        for (i = 0; i < 4096; ++i) {
            fix16 x, y, z, dx, dy, slope, limit;
            fix16 a, b, ax, ay, az, bx, by, bz;
            int fl;
            if ((i & 31u) == 0) map_tick(&doomo_map);
            cx = (int)(trace_test_next(&seed) % doomo_map.w);
            cy = (int)(trace_test_next(&seed) % doomo_map.h);
            x = INT2FIX(cx * CELLU) + (fix16)(trace_test_next(&seed) & 0x3fffffu);
            y = INT2FIX(cy * CELLU) + (fix16)(trace_test_next(&seed) & 0x3fffffu);
            fl = cw_floor(cx, cy);
            z = INT2FIX(fl + (int)(trace_test_next(&seed) % 97u) - 16);
            dx = (fix16)(trace_test_next(&seed) % 131073u) - 65536;
            dy = (fix16)(trace_test_next(&seed) % 131073u) - 65536;
            slope = (fix16)(trace_test_next(&seed) % 65537u) - 32768;
            limit = (fix16)(trace_test_next(&seed) % (40u * CELLU * 65536u + 1u));
            if (i % 7u == 0) dx = 0;
            if (i % 11u == 0) dy = 0;
            if (i % 13u == 0) slope = 0;
            if (i % 17u == 0) dx = (fix16)(trace_test_next(&seed) % 257u) - 128;
            if (i % 19u == 0) dy = (fix16)(trace_test_next(&seed) % 257u) - 128;
            if (i % 23u == 0) { x = INT2FIX(cx * CELLU); y = INT2FIX(cy * CELLU); }
            if (i % 29u == 0) limit = 0;
            a = cw_trace_reference(x,y,z,dx,dy,slope,limit,&ax,&ay,&az);
            b = cw_trace(x,y,z,dx,dy,slope,limit,&bx,&by,&bz);
            CHECK_MSG(a == b && ax == bx && ay == by && az == bz,
                      "trace parity map %d case %u", ids[m], i);
            if (test_failed_now()) return;
        }
    }
}

TEST(combat_horizontal_trace_preserves_fractional_contacts)
{
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL,
                              MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS };
    uint32_t seed = 0x62461f3du;
    unsigned m, i;
    for (m = 0; m < sizeof ids / sizeof ids[0]; ++m) {
        int cx, cy;
        map_load_def(doomo_maps[ids[m]]);
        for (cy = 0; cy < doomo_map.h; ++cy)
            for (cx = 0; cx < doomo_map.w; ++cx)
                if (doomo_map.cells[cy * doomo_map.w + cx].flags & (CELL_DOOR | CELL_LIFT))
                    map_use(&doomo_map, cx, cy);
        for (i = 0; i < 8192; ++i) {
            fix16 x, y, z, dx, dy, limit, a, b, ax, ay, az, bx, by, bz;
            int height;
            if ((i & 31u) == 0) map_tick(&doomo_map);
            cx = (int)(trace_test_next(&seed) % doomo_map.w);
            cy = (int)(trace_test_next(&seed) % doomo_map.h);
            x = INT2FIX(cx * CELLU) + (fix16)(trace_test_next(&seed) & 0x3fffffu);
            y = INT2FIX(cy * CELLU) + (fix16)(trace_test_next(&seed) & 0x3fffffu);
            if (i & 1u) height = cw_floor(cx, cy);
            else height = cw_ceil(cx, cy);
            z = INT2FIX(height) + (fix16)(i % 3u) - 1;
            if (i % 5u == 0) z = INT2FIX(cw_floor(cx,cy) + 32) + FIX_HALF;
            if (i % 17u == 0) z = INT32_MIN;
            if (i % 19u == 0) z = INT32_MAX;
            dx = (fix16)(trace_test_next(&seed) % 131073u) - 65536;
            dy = (fix16)(trace_test_next(&seed) % 131073u) - 65536;
            limit = (fix16)(trace_test_next(&seed) % (40u * CELLU * 65536u + 1u));
            if (i % 7u == 0) dx = 0;
            if (i % 11u == 0) dy = 0;
            if (i % 13u == 0) dx = dy;
            if (i % 23u == 0) { x = INT2FIX(cx * CELLU); y = INT2FIX(cy * CELLU); }
            if (i % 29u == 0) limit = 0;
            a = cw_trace_reference(x,y,z,dx,dy,0,limit,&ax,&ay,&az);
            b = cw_trace(x,y,z,dx,dy,0,limit,&bx,&by,&bz);
            CHECK_MSG(a == b && ax == bx && ay == by && az == bz,
                      "horizontal trace parity map %d case %u", ids[m], i);
            if (test_failed_now()) return;
        }
    }
}

TEST(combat_sloped_trace_skips_unreachable_plane_divisions)
{
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL,
                              MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS };
    static const fix16 slopes[] = { -65536, -32768, -8192, -257, -1,
                                    1, 257, 8192, 32768, 65536 };
    uint32_t seed = 0xd2bc8ad1u;
    unsigned m, i;
    for (m = 0; m < sizeof ids / sizeof ids[0]; ++m) {
        int cx, cy;
        map_load_def(doomo_maps[ids[m]]);
        for (cy = 0; cy < doomo_map.h; ++cy)
            for (cx = 0; cx < doomo_map.w; ++cx)
                if (doomo_map.cells[cy * doomo_map.w + cx].flags & (CELL_DOOR | CELL_LIFT))
                    map_use(&doomo_map, cx, cy);
        for (i = 0; i < 8192; ++i) {
            fix16 x, y, z, dx, dy, slope, limit, a, b, ax, ay, az, bx, by, bz;
            int plane;
            if ((i & 31u) == 0) map_tick(&doomo_map);
            cx = (int)(trace_test_next(&seed) % doomo_map.w);
            cy = (int)(trace_test_next(&seed) % doomo_map.h);
            x = INT2FIX(cx * CELLU) + (fix16)(trace_test_next(&seed) & 0x3fffffu);
            y = INT2FIX(cy * CELLU) + (fix16)(trace_test_next(&seed) & 0x3fffffu);
            slope = slopes[i % (sizeof slopes / sizeof slopes[0])];
            plane = slope < 0 ? cw_floor(cx,cy) : cw_ceil(cx,cy);
            z = INT2FIX(plane) + (fix16)(i % 3u) - 1;
            if (i & 4u) z = INT2FIX(cw_floor(cx,cy) + 32) + FIX_HALF;
            dx = (fix16)(trace_test_next(&seed) % 131073u) - 65536;
            dy = (fix16)(trace_test_next(&seed) % 131073u) - 65536;
            limit = (fix16)(trace_test_next(&seed) % (40u * CELLU * 65536u + 1u));
            if (i % 7u == 0) dx = 0;
            if (i % 11u == 0) dy = 0;
            if (i % 13u == 0) dx = dy;
            if (i % 23u == 0) { x = INT2FIX(cx * CELLU); y = INT2FIX(cy * CELLU); }
            if (i % 29u == 0) limit = 0;
            a = cw_trace_reference(x,y,z,dx,dy,slope,limit,&ax,&ay,&az);
            b = cw_trace(x,y,z,dx,dy,slope,limit,&bx,&by,&bz);
            CHECK_MSG(a == b && ax == bx && ay == by && az == bz,
                      "sloped trace parity map %d case %u", ids[m], i);
            if (test_failed_now()) return;
        }
    }
}

static int reference_los(fix16 x0, fix16 y0, int z0, fix16 x1, fix16 y1, int z1)
{
    fix16 dx = x1 - x0, dy = y1 - y0, dist = fx_dist(dx, dy);
    if (dist < INT2FIX(4)) return 1;
    return cw_trace_reference(x0, y0, INT2FIX(z0), FIXDIV(dx, dist), FIXDIV(dy, dist),
                              FIXDIV(INT2FIX(z1 - z0), dist), dist, NULL, NULL, NULL)
               >= dist - INT2FIX(2);
}

TEST(combat_open_camera_arms_match_full_trace)
{
    static const int maps[] = { MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS,
                                MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL };
    uint32_t seed = 0xfb831e5u;
    for (unsigned m = 0; m < sizeof(maps)/sizeof(maps[0]); ++m) {
        unsigned clear = 0;
        map_load_def(doomo_maps[maps[m]]);
        for (int i = 0; i < 8192; ++i) {
            int cx = trace_test_next(&seed) % doomo_map.w, cy = trace_test_next(&seed) % doomo_map.h;
            fix16 x = INT2FIX(cx * CELLU) + (fix16)(trace_test_next(&seed) % INT2FIX(CELLU));
            fix16 y = INT2FIX(cy * CELLU) + (fix16)(trace_test_next(&seed) % INT2FIX(CELLU));
            fix16 z = INT2FIX(cw_floor(cx, cy) + (int)(trace_test_next(&seed) % 96));
            int angle = trace_test_next(&seed) & DOOMO_ANG_MASK;
            int arm = 1 + (int)(trace_test_next(&seed) % 192);
            fix16 dx = fx_cos(angle) * arm, dy = fx_sin(angle) * arm;
            fix16 dz = INT2FIX((int)(trace_test_next(&seed) % 128) - 64) + 17;
            if (!cw_camera_open_box(x, y, z, x+dx, y+dy, z+dz)) continue;
            fix16 d = DOOMO_MAX(fx_dist(dx, dy), INT2FIX(1));
            CHECK_EQ(cw_trace_reference(x, y, z, FIXDIV(dx,d), FIXDIV(dy,d),
                                        FIXDIV(dz,d), d, NULL, NULL, NULL), d);
            CHECK(cw_los(x,y,FIX2INT(z),x+dx,y+dy,FIX2INT(z+dz)));
            ++clear;
        }
        CHECK(clear > 50);
    }
    /* A blocked or moving cell in the box always goes through the precise ray.
     * A boundary touching the floor is also a possible first contact. */
    {
        fix16 x = INT2FIX(2 * CELLU + 24), y = INT2FIX(2 * CELLU + 24);
        DoomoCell *cell = &doomo_map.cells[2 * doomo_map.w + 2];
        DoomoCell original = *cell;
        *cell = (DoomoCell){ .floor_h = -1, .ceil_h = 9 };
        CHECK(cw_camera_open_box(x, y, 0, x + INT2FIX(8), y, INT2FIX(16)));
        CHECK(!cw_camera_open_box(x, y, -INT2FIX(DOOMO_HEIGHT_STEP), x, y, 0));
        cell->flags = CELL_LIFT;
        CHECK(!cw_camera_open_box(x, y, 0, x, y, INT2FIX(16)));
        cell->flags = CELL_DOOR;
        CHECK(!cw_camera_open_box(x, y, 0, x, y, INT2FIX(16)));
        cell->flags = 0;
        cell->wall = 1;
        CHECK(!cw_camera_open_box(x, y, 0, x, y, INT2FIX(16)));
        *cell = original;
    }
}

TEST(combat_short_clear_los_matches_reference)
{
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL,
        MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS };
    uint32_t seed = 0x63bdea19u;
    unsigned m, i, clear = 0, blocked = 0;
    for (m = 0; m < sizeof ids / sizeof ids[0]; ++m) {
        int cx, cy;
        map_load_def(doomo_maps[ids[m]]);
        for (cy = 0; cy < doomo_map.h; ++cy)
            for (cx = 0; cx < doomo_map.w; ++cx)
                if (doomo_map.cells[cy * doomo_map.w + cx].flags & (CELL_DOOR | CELL_LIFT))
                    map_use(&doomo_map, cx, cy);
        for (i = 0; i < 8192; ++i) {
            fix16 x0 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.w * CELLU));
            fix16 y0 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.h * CELLU));
            int angle = (int)(trace_test_next(&seed) & DOOMO_ANG_MASK);
            int length = 4 + (int)(trace_test_next(&seed) % 125u);
            fix16 x1 = x0 + fx_cos(angle) * length;
            fix16 y1 = y0 + fx_sin(angle) * length;
            int z0, z1, want;
            if ((i & 31u) == 0) map_tick(&doomo_map);
            if ((i & 7u) == 0) {
                x0 = (x0 & -INT2FIX(CELLU)) + ((i & 8u) ? 1 : -1);
                x1 = x0 + fx_cos(angle) * length;
            }
            z0 = cw_floor(FIX2INT(x0) / CELLU, FIX2INT(y0) / CELLU) +
                 (int)(trace_test_next(&seed) % 81u) - 8;
            z1 = z0 + (int)(trace_test_next(&seed) % 65u) - 32;
            want = reference_los(x0, y0, z0, x1, y1, z1);
            CHECK_MSG(cw_los(x0, y0, z0, x1, y1, z1) == want,
                      "short LOS map %d case %u", ids[m], i);
            if (want) ++clear; else ++blocked;
            if (test_failed_now()) return;
        }
    }
    CHECK(clear > 100);
    CHECK(blocked > 100);
}

/* Native hit-check core compiles both planner implementations. */
extern int combat_bot_packed_search_parity(const uint8_t *priorities,
                                           int earliest, int allow_lava);
TEST(combat_bot_packed_visit_matches_original_search)
{
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL,
                               MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS };
    uint8_t targets[DOOMO_MAP_MAX_W * DOOMO_MAP_MAX_H / 2];
    uint32_t seed = 0x73cae10du;
    unsigned m, i;
    for (m = 0; m < sizeof ids / sizeof ids[0]; ++m) {
        int cx, cy;
        map_load_def(doomo_maps[ids[m]]);
        for (cy = 0; cy < doomo_map.h; ++cy)
            for (cx = 0; cx < doomo_map.w; ++cx)
                if (doomo_map.cells[cy * doomo_map.w + cx].flags & (CELL_DOOR | CELL_LIFT))
                    map_use(&doomo_map, cx, cy);
        for (i = 0; i < 256; ++i) {
            int k, earliest = 7, n = doomo_map.w * doomo_map.h;
            if ((i & 3u) == 0) map_tick(&doomo_map);
            doomo_player.keys = (uint8_t)(i & 3u);
            cx = (int)(trace_test_next(&seed) % doomo_map.w);
            cy = (int)(trace_test_next(&seed) % doomo_map.h);
            doomo_player.x = INT2FIX(cx * CELLU + CELLU / 2);
            doomo_player.y = INT2FIX(cy * CELLU + CELLU / 2);
            memset(targets, 0, sizeof targets);
            for (k = 0; k < 1 + (int)(i % 32u); ++k) {
                unsigned cell = trace_test_next(&seed) % (unsigned)n;
                unsigned shift = (cell & 1u) * 4u;
                unsigned rank = 1u + trace_test_next(&seed) % 6u;
                unsigned old = (targets[cell >> 1] >> shift) & 7u;
                if (!old || rank < old)
                    targets[cell >> 1] = (uint8_t)((targets[cell >> 1] & ~(15u << shift)) | (rank << shift));
                if ((int)rank < earliest) earliest = (int)rank;
            }
            CHECK_MSG(combat_bot_packed_search_parity(targets, earliest, 0),
                      "safe packed flood map %d case %u", ids[m], i);
            CHECK_MSG(combat_bot_packed_search_parity(targets, earliest, 1),
                      "lava packed flood map %d case %u", ids[m], i);
            if (test_failed_now()) return;
        }
    }
}

TEST(combat_bot_static_grid_matches_height_contract)
{
    uint32_t seed = 0x1d83ace7u;
    unsigned i;
    for (i = 0; i < 100000; ++i) {
        DoomoCell cur = {0}, n = {0};
        int allow = (int)(i & 1u), from, to, ceiling, expected;
        cur.floor_h = (int8_t)trace_test_next(&seed);
        n.floor_h = (int8_t)trace_test_next(&seed);
        n.ceil_h = (int8_t)trace_test_next(&seed);
        n.ceil_tex = i % 5u == 0 ? DOOMO_TEX_SKY : TEX_BONE_WALL;
        cur.flags = (uint8_t)trace_test_next(&seed);
        n.flags = (uint8_t)trace_test_next(&seed);
        n.wall = i % 11u == 0;
        from = cur.floor_h * DOOMO_HEIGHT_STEP;
        to = n.floor_h * DOOMO_HEIGHT_STEP;
        ceiling = n.ceil_tex == DOOMO_TEX_SKY ? SKY_CEIL :
                  n.ceil_h * DOOMO_HEIGHT_STEP;
        if (n.wall || ((n.flags & CELL_LAVA) && !allow)) expected = 0;
        else if ((cur.flags & CELL_LIFT) || (n.flags & (CELL_LIFT | CELL_DOOR))) expected = -1;
        else expected = to - from <= DOOMO_STEP_UP &&
                        ceiling - (from > to ? from : to) >= DOOMO_CROUCH_HEIGHT;
        CHECK_EQ(bot_static_edge(&cur, &n, allow), expected);
        if (test_failed_now()) return;
    }
}

TEST(combat_sight_wall_samples_match_complete_ray)
{
    static const int maps[] = { MAPID_VAPE_CELLAR, MAPID_GRAVEYARD_SHIFT, MAPID_HELLVILE_UNDERBELLY };
    uint32_t seed = 0xda7a1051u;
    unsigned m;
    for (m = 0; m < sizeof(maps) / sizeof(maps[0]); m++) {
        int i, visible = 0;
        map_load_def(doomo_maps[maps[m]]);
        for (i = 0; i < 8192; i++) {
            fix16 x0 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.w * CELLU));
            fix16 y0 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.h * CELLU));
            fix16 x1 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.w * CELLU));
            fix16 y1 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.h * CELLU));
            int z0 = (int)(trace_test_next(&seed) % 160u) - 16;
            int z1 = (int)(trace_test_next(&seed) % 160u) - 16;
            int want;
            /* Graze a tile edge within a single 16.16 LSB in both directions. */
            if ((i & 7) == 0) y0 = y1 = (y0 & -INT2FIX(CELLU)) + ((i & 8) ? 1 : -1);
            if ((i & 7) == 1) x0 = x1 = (x0 & -INT2FIX(CELLU)) + ((i & 8) ? 1 : -1);
            want = reference_los(x0, y0, z0, x1, y1, z1);
            visible += want;
            CHECK_MSG(cw_los(x0, y0, z0, x1, y1, z1) == want, "LOS map %d ray %d", maps[m], i);
        }
        CHECK(visible > 0 && visible < 8192);
    }
    /* The DDA starts inside a cell without checking its wall, and a hit
     * within two units of the endpoint still has line of sight. */
    open_combat_floor();
    doomo_map.cells[doomo_map.w + 1].wall = 1;
    CHECK(cw_los(INT2FIX(68), INT2FIX(96), 0, INT2FIX(118), INT2FIX(96), 0));
    CHECK(cw_los(INT2FIX(59), INT2FIX(96), 0, INT2FIX(65), INT2FIX(96), 0));
    CHECK(!cw_los(INT2FIX(59), INT2FIX(96), 0, INT2FIX(67), INT2FIX(96), 0));
}

TEST(combat_cathedral_distance_reuse_matches_los_and_strict_order)
{
    static const int maps[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL,
                               MAPID_GRAVEYARD_SHIFT, MAPID_SUGAR_RUSH_SEWERS };
    uint32_t seed = 0x51ca7ed1u;
    unsigned m, i;
    for (m = 0; m < sizeof maps / sizeof maps[0]; ++m) {
        int cx, cy;
        map_load_def(doomo_maps[maps[m]]);
        for (cy = 0; cy < doomo_map.h; ++cy)
            for (cx = 0; cx < doomo_map.w; ++cx)
                if (doomo_map.cells[cy * doomo_map.w + cx].flags & (CELL_LIFT | CELL_DOOR))
                    map_use(&doomo_map, cx, cy);
        for (i = 0; i < 4096; ++i) {
            fix16 x0 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.w * CELLU));
            fix16 y0 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.h * CELLU));
            fix16 x1 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.w * CELLU));
            fix16 y1 = (fix16)(trace_test_next(&seed) % INT2FIX(doomo_map.h * CELLU));
            int z0 = (int)(trace_test_next(&seed) % 160u) - 16;
            int z1 = (int)(trace_test_next(&seed) % 160u) - 16;
            fix16 d, limit, got;
            int visible, want;
            if ((i & 31u) == 0) map_tick(&doomo_map);
            if ((i & 15u) == 0) { x1 = x0; y1 = y0; }
            if ((i & 15u) == 1) { x1 = x0 + INT2FIX(16); y1 = y0; }
            d = fx_dist(x1 - x0, y1 - y0);
            visible = cw_los(x0, y0, z0, x1, y1, z1);
            CHECK_EQ(cw_los_known_distance(x0, y0, z0, x1, y1, z1, d), visible);
            switch (i & 3u) {
            case 0: limit = d; break;
            case 1: limit = d + 1; break;
            case 2: limit = d ? d - 1 : 0; break;
            default: limit = INT2FIX(14 * CELLU); break;
            }
            got = limit;
            want = visible && d < limit;
            CHECK_EQ(cw_los_nearer(x0, y0, z0, x1, y1, z1, &got), want);
            CHECK_EQ(got, want ? d : limit);
            if (test_failed_now()) return;
        }
    }
}

TEST(combat_incremental_stripes_match_rebuild)
{
    ActorStripes live = {0}, ref;
    int x[ACTOR_MAX] = {0}, y[ACTOR_MAX] = {0};
    uint8_t radius[ACTOR_MAX] = {0}, used[ACTOR_MAX] = {0};
    uint32_t seed = 0x37bf81cdu;
    unsigned i, k;
    for (i = 0; i < 12000; ++i) {
        unsigned slot = trace_test_next(&seed) % ACTOR_MAX;
        if (i % 3u == 0) {
            used[slot] = 0;
            actor_stripes_remove(&live, slot);
        } else {
            used[slot] = 1;
            x[slot] = (int)(trace_test_next(&seed) % 4352u) - 128;
            y[slot] = (int)(trace_test_next(&seed) % 4352u) - 128;
            radius[slot] = (uint8_t)(trace_test_next(&seed) % 64u);
            actor_stripes_set(&live, slot, x[slot], y[slot], radius[slot]);
        }
        actor_stripes_reset(&ref);
        for (k = 0; k < ACTOR_MAX; ++k) if (used[k])
            actor_stripes_set(&ref, k, x[k], y[k], radius[k]);
        CHECK_EQ(live.largest, ref.largest);
        CHECK(!memcmp(live.bits, ref.bits, sizeof live.bits));
        CHECK(!memcmp(live.place, ref.place, sizeof live.place));
        CHECK(!memcmp(live.count, ref.count, sizeof live.count));
        if (test_failed_now()) return;
    }
}

TEST(combat_overlap_escape_keeps_exact_fixed_point_ties)
{
    uint32_t seed = 0x6eb1f571u;
    unsigned i, checked = 0, ties = 0;
    for (i = 0; i < 100000; ++i) {
        fix16 r = INT2FIX(1 + (int)(trace_test_next(&seed) % 128u));
        fix16 nx = (fix16)(trace_test_next(&seed) % (2u * (uint32_t)r)) - r;
        fix16 ny = (fix16)(trace_test_next(&seed) % (2u * (uint32_t)r)) - r;
        fix16 ox, oy, before, after;
        if (i & 1u) {
            /* Very small deltas exercise same-floored-distance ties. */
            ox = nx + (fix16)(trace_test_next(&seed) % 5u) - 2;
            oy = ny + (fix16)(trace_test_next(&seed) % 5u) - 2;
        } else {
            ox = nx + (fix16)(trace_test_next(&seed) % INT2FIX(32)) - INT2FIX(16);
            oy = ny + (fix16)(trace_test_next(&seed) % INT2FIX(32)) - INT2FIX(16);
        }
        after = fx_dist(nx, ny);
        if (after >= r) continue;
        before = fx_dist(ox, oy);
        CHECK_EQ(actor_overlap_escape(ox, oy, nx, ny, r), before < after);
        if (before == after) ++ties;
        ++checked;
        if (test_failed_now()) return;
    }
    CHECK(checked > 50000);
    CHECK(ties > 1000);
    CHECK(!actor_overlap_escape(0, 1, 1, 1, INT2FIX(1)));
    CHECK(actor_overlap_escape(0, 0, 1, 0, INT2FIX(1)));
}

TEST(combat_trace_reuses_exact_boundary_height)
{
    fix16 x = INT2FIX(10 * CELLU + CELLU / 2);
    fix16 y = INT2FIX(10 * CELLU + CELLU / 2);
    fix16 z = INT2FIX(5 * DOOMO_HEIGHT_STEP), hx, hy, hz, d;
    int i;
    open_combat_floor();
    /* Downward floor hit after crossing a cell edge. */
    d = cw_trace(x, y, z, INT2FIX(1), 0, -FIX_HALF,
                 INT2FIX(4 * CELLU), &hx, &hy, &hz);
    CHECK_EQ(d, INT2FIX(10 * DOOMO_HEIGHT_STEP));
    CHECK_EQ(hx, x + d); CHECK_EQ(hy, y); CHECK_EQ(hz, 0);
    /* The same cached boundary height for upward and reverse rays. */
    for (i = 0; i < doomo_map.w * doomo_map.h; ++i) {
        doomo_map.cells[i].ceil_tex = TEX_BONE_WALL;
        doomo_map.cells[i].ceil_h = 8;
    }
    d = cw_trace(x, y, z, -INT2FIX(1), 0, FIX_HALF,
                 INT2FIX(4 * CELLU), &hx, &hy, &hz);
    CHECK_EQ(d, INT2FIX(6 * DOOMO_HEIGHT_STEP));
    CHECK_EQ(hx, x - d); CHECK_EQ(hy, y);
    CHECK_EQ(hz, INT2FIX(8 * DOOMO_HEIGHT_STEP));
    /* A raised neighbouring floor blocks at the boundary, not inside it. */
    doomo_map.cells[10 * doomo_map.w + 11].floor_h = 5;
    d = cw_trace(x, y, z, INT2FIX(1), 0, -FIX_HALF,
                 INT2FIX(4 * CELLU), &hx, &hy, &hz);
    CHECK_EQ(d, INT2FIX(CELLU / 2));
    CHECK_EQ(hx, x + d); CHECK_EQ(hz, z - d / 2);
    /* Horizontal rays still hit a wall at the same boundary. */
    doomo_map.cells[10 * doomo_map.w + 11].wall = TEX_BONE_WALL;
    d = cw_trace(x, y, z, INT2FIX(1), 0, 0,
                 INT2FIX(4 * CELLU), &hx, &hy, &hz);
    CHECK_EQ(d, INT2FIX(CELLU / 2)); CHECK_EQ(hz, z);
    /* A short maximum range still wins over an unobstructed plane. */
    d = cw_trace(x, y, z, 0, INT2FIX(1), FIX_HALF,
                 INT2FIX(8), &hx, &hy, &hz);
    CHECK_EQ(d, INT2FIX(8)); CHECK_EQ(hx, x);
    CHECK_EQ(hy, y + d); CHECK_EQ(hz, z + d / 2);
}

/* ---- the autopilot plays the tutorial dungeon -------------------------- */
TEST(combat_bot_clears_vape_cellar)
{
    const DoomoCombatStats *s;
    uint32_t killed0 = progress_get(PROG_DEMONS_KILLED);
    int t, hell_seen = 0;
    opt_set(OPT_DIFFICULTY, DIFF_PLUSHIE);
    rng_seed(&doomo_rng, 7);
    combat_start(MAPID_VAPE_CELLAR);
    s = combat_stats();
    CHECK_EQ(combat_finished(), 0);
    CHECK(s->kills_total >= 8);
    CHECK(s->secrets_total >= 1);
    CHECK(combat_weapon() != NULL);
    CHECK(combat_hud_style() < 64);                   /* starts cute */
    combat_autopilot(1);
    CHECK(combat_autopilot_on());
    for (t = 0; t < 30 * 60 * 15 && !combat_finished(); t++) {
        tick(0);
        if (combat_hud_style() > 192) hell_seen = 1;
        if (t % 2400 == 1200) render_combat(t == 3600 ? "bot_cellar" : NULL);
    }
    render_combat("bot_cellar_end");
    combat_autopilot(0);
    CHECK_MSG(combat_finished() == 1, "autopilot stuck: t %d finished %d hp %d cell %d,%d kills %d/%d",
              t, combat_finished(), doomo_player.hp, cell_of(doomo_player.x), cell_of(doomo_player.y),
              s->kills, s->kills_total);
    CHECK_EQ(combat_last_result(), 1);
    CHECK(doomo_player.hp > 0);
    CHECK_MSG(s->kills == s->kills_total, "kills %d/%d", s->kills, s->kills_total);
    CHECK(s->shots > 0 && s->hits > 0 && s->hits <= s->shots * 12);
    CHECK(s->score > 0 && s->ticks > 0);
    CHECK(hell_seen);                                  /* the cellar turns hellish */
    CHECK(progress_get(PROG_DEMONS_KILLED) >= killed0 + s->kills);
    CHECK(unlock_has(530));                            /* the arena opens */
    CHECK(unlock_has(540));                            /* impling in the gallery */
}

/* ---- the player can die ------------------------------------------------ */
TEST(combat_player_can_die)
{
    int t, k;
    opt_set(OPT_DIFFICULTY, DIFF_NORMAL);
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 3072);
    for (k = 0; k < 4; k++) CHECK(combat_spawn(k & 1 ? THING_HELLHOUND_PUP : THING_IMPLING, 14 + k, 19, 0) >= 0);
    CHECK_EQ(combat_demons_alive(), 4);
    for (t = 0; t < 30 * 90 && !combat_finished(); t++) tick(0);
    CHECK_MSG(combat_finished() == -1, "still alive after %d ticks: hp %d", t, doomo_player.hp);
    CHECK_EQ(combat_last_result(), -1);
    CHECK(doomo_player.hp <= 0);
    CHECK(combat_stats()->damage_taken >= 100);
    for (k = 0; k < 40; k++) tick(0);                  /* the death cam keeps running */
    render_combat("dead");
}

/* ---- every weapon frame kills an impling -------------------------------- */
static int fight_with(int frame, int style, char *why, int cap)
{
    DoomoWeapon w;
    DoomoWeaponStats st;
    int t, d, slot;
    weld_default(&w, frame, style);
    memset(doomo_town.weapons, 0, sizeof(doomo_town.weapons));
    doomo_town.weapons[0] = w;
    doomo_town.story.equipped = 0;
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 8, 22, 0);
    combat_select_weapon(0);
    combat_refill_ammo(100);
    slot = doomo_player.weapon_slot;
    weld_stats(combat_weapon(), &st);
    d = combat_spawn(THING_IMPLING, 12, 22, 0);
    if (d < 0) { snprintf(why, (size_t)cap, "spawn failed"); return 0; }
    for (t = 0; t < 1800; t++) {
        DoomoActor *a = &doomo_actors[d];
        uint32_t b = 0;
        int dist;
        if (a->hp <= 0) break;
        doomo_player.angle = (int16_t)fx_atan2(a->y - doomo_player.y, a->x - doomo_player.x);
        dist = FIX2INT(fx_dist(a->x - doomo_player.x, a->y - doomo_player.y));
        if (st.behaviour == WB_MELEE && dist > 72) b |= BTN_UP;
        if (st.behaviour == WB_LOB && dist < 150) b |= BTN_DOWN;          /* lobbers like room */
        if (st.charge) { if (t % (st.charge + 8) < st.charge + 4) b |= BTN_A; }
        else if (st.auto_fire || st.spin_up) b |= BTN_A;
        else if (t % 6 < 3) b |= BTN_A;
        tick(b);
        if (doomo_player.weapon_slot != slot) { snprintf(why, (size_t)cap, "switched weapon"); return 0; }
    }
    if (doomo_actors[d].hp > 0) {
        snprintf(why, (size_t)cap, "impling survived %d ticks with %d hp (shots %d hits %d)", t,
                 doomo_actors[d].hp, combat_stats()->shots, combat_stats()->hits);
        return 0;
    }
    if (combat_stats()->kills != 1) { snprintf(why, (size_t)cap, "kill not counted"); return 0; }
    return 1;
}

TEST(combat_every_weapon_frame_kills)
{
    char why[160];
    int f;
    opt_set(OPT_DIFFICULTY, DIFF_NORMAL);
    opt_set(OPT_CHEAT_GOD_MODE, 1);
    for (f = 0; f < WFRAME_COUNT; f++) {
        CHECK_MSG(fight_with(f, f & 1, why, sizeof(why)), "%s: %s", doomo_wframe_names[f], why);
        if (f == WFRAME_SUPER_SHOTGUN) CHECK(render_combat("fight_shotgun") < nat_w);
        if (f == WFRAME_BUBBLE_WAND) CHECK(render_combat("fight_bubbles") < nat_w);
    }
    opt_set(OPT_CHEAT_GOD_MODE, 0);
}

/* ---- gore follows the option ---------------------------------------------- */
TEST(combat_gore_cute_and_brutal)
{
    int style, d, t;
    for (style = 0; style < 2; style++) {
        opt_set(OPT_GORE, style ? GORE_BRUTAL : GORE_CUTE);
        combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 3072);
        d = combat_spawn(THING_IMPLING, 16, 18, 0);
        CHECK(d >= 0);
        CHECK_EQ(actor_damage(d, 500, PLAYER_OWNER, 3072, 0, 0, 0), 1);
        if (style == 0) {
            CHECK(count_gibs(SPR_STUFFING) + count_gibs(SPR_CONFETTI) > 0);
            CHECK_EQ(count_gibs(SPR_GIBS), 0);
            CHECK_EQ(doomo_actors[d].spr, SPR_CORPSE_CUTE);     /* overkill = plush corpse */
        } else {
            CHECK(count_gibs(SPR_GIBS) > 0);
            CHECK_EQ(count_gibs(SPR_CONFETTI) + count_gibs(SPR_STUFFING), 0);
            CHECK_EQ(doomo_actors[d].spr, SPR_CORPSE_BRUTAL);
        }
        for (t = 0; t < 10; t++) tick(0);
        render_combat(style ? "gore_brutal" : "gore_cute");
        for (t = 0; t < 200; t++) tick(0);
        CHECK_EQ(combat_demons_alive(), 0);
        CHECK_EQ(combat_stats()->kills, 1);
    }
    /* a plain kill is not an overkill */
    opt_set(OPT_GORE, GORE_CUTE);
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 3072);
    d = combat_spawn(THING_IMPLING, 16, 18, 0);
    CHECK_EQ(actor_damage(d, doomo_actors[d].hp, PLAYER_OWNER, 3072, 0, 0, 0), 1);
    CHECK(doomo_actors[d].spr != SPR_CORPSE_CUTE);
}

/* ---- demons fight each other and can be charmed --------------------------- */
TEST(combat_infighting_and_charm)
{
    int a, b, k, charmed = 0;
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 3072);
    a = combat_spawn(THING_IMPLING, 10, 10, 0);
    b = combat_spawn(THING_BONE_JESTER, 22, 10, 0);
    CHECK(a >= 0 && b >= 0);
    actor_damage(a, 5, b, 0, 0, 0, 0);
    CHECK_EQ(doomo_actors[a].target, b);               /* goes after the jester */
    /* same species do not hold grudges */
    k = combat_spawn(THING_IMPLING, 12, 10, 0);
    doomo_actors[k].target = TARGET_PLAYER;
    actor_damage(k, 5, a, 0, 0, 0, 0);
    CHECK(doomo_actors[k].target != a);
    for (k = 0; k < 40 && !charmed; k++) {
        doomo_actors[b].hp = 500;
        actor_damage(b, 1, PLAYER_OWNER, 0, 0, WFX_CHARM, 0);
        charmed = (doomo_actors[b].status_fx & ST_CHARMED) != 0;
    }
    CHECK(charmed);
    /* a charmed jester turns on the other demons */
    for (k = 0; k < 300 && doomo_actors[a].hp > 0; k++) tick(0);
    CHECK(doomo_actors[a].hp < 60 || doomo_actors[b].target == a);
}

/* ---- a level's setup and a street fight's --------------------------------- */
/* actor_bulk only saves time: every map's things land in the same slots, and an encounter pushed as a scene is the
 * map set up at the fight's cell with room made for its demons */
TEST(combat_bulk_setup_fills_the_same_slots)
{
    static DoomoActor want[ACTOR_MAX];
    static const uint8_t maps[] = { MAPID_HAHALAND, MAPID_HAHALAND_INVADED, MAPID_HELLVILE, MAPID_PARK_UNITED,
                                    MAPID_VAPE_CELLAR, MAPID_ARENA };
    int m, i, on, full = 0;
    for (m = 0; m < (int)sizeof(maps); m++) {
        const DoomoMapDef *d = doomo_maps[maps[m]];
        for (on = 0; on < 2; on++) {
            map_load(maps[m]);
            actors_clear();
            rng_seed(&doomo_rng, 99u + (uint32_t)m);
            actor_bulk(on);
            for (i = 0; i < d->thing_count; i++)
                if (d->things[i].type != THING_PLAYER_START) actor_spawn_thing(&d->things[i], 0);
            i = actor_alloc(0);
            actor_bulk(0);
            full += i < 0;
            if (!on) memcpy(want, doomo_actors, sizeof(want));
        }
        CHECK_MSG(memcmp(want, doomo_actors, sizeof(want)) == 0, "map %d", maps[m]);
    }
    CHECK(full > 0);                                   /* at least one map holds more than the table */
}

TEST(combat_encounter_sets_the_map_up_once)
{
    int i, demons = 0, props = 0;
    town_new(TOWN_STORY, 5, TOWN_POP_PREMADE);
    combat_scene_encounter(34, 26, 0);
    scene_push(&SCENE_COMBAT, MAPID_HAHALAND_INVADED);
    CHECK_EQ(cell_of(doomo_player.x), 34);
    CHECK_EQ(cell_of(doomo_player.y), 26);
    for (i = 0; i < ACTOR_MAX; i++) {
        const DoomoActor *a = &doomo_actors[i];
        if (!(a->flags & AF_USED)) continue;
        if (a->type >= THING_PROP_TREE && a->type <= THING_VAPE_PORTAL) props++;
        else if (a->flags & AF_COUNTKILL) demons++;
    }
    CHECK_EQ(demons, 4);
    CHECK(props > 0 && props <= 72);
    scene_pop();
    /* the encounter was for that scene only */
    scene_push(&SCENE_COMBAT, MAPID_ARENA);
    CHECK_EQ(map_current_id(), MAPID_ARENA);
    scene_pop();
}

/* ---- doors, lifts, secrets, pickups and keys in a live session ---------- */
TEST(combat_doors_lifts_secrets_pickups)
{
    int cx, cy, t, z0, hp;
    opt_set(OPT_DIFFICULTY, DIFF_PLUSHIE);
    /* a plain door opens when walked into */
    combat_start(MAPID_VAPE_CELLAR);
    CHECK(find_cell(CELL_DOOR, 0, &cx, &cy));
    {
        static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        static const int ang[4] = { 2048, 0, 3072, 1024 };   /* face back to the door */
        int k, sx = -1, sy = -1, sa = 0;
        for (k = 0; k < 4 && sx < 0; k++) {
            const DoomoCell *c = &doomo_map.cells[(cy + dy[k]) * doomo_map.w + cx + dx[k]];
            if (!c->wall && !(c->flags & CELL_DOOR)) { sx = cx + dx[k]; sy = cy + dy[k]; sa = ang[k]; }
        }
        CHECK(sx >= 0);
        combat_start_at(MAPID_VAPE_CELLAR, CGOAL_EXIT, sx, sy, sa);
        CHECK_EQ(map_door_open(&doomo_map, cx, cy), 0);
        for (t = 0; t < 90; t++) tick(BTN_UP);
        CHECK(map_door_open(&doomo_map, cx, cy) > 0);
        CHECK(cell_of(doomo_player.x) != sx || cell_of(doomo_player.y) != sy);    /* walked through */
    }
    /* a lift carries the player */
    combat_start(MAPID_VAPE_CELLAR);
    CHECK(find_cell(CELL_LIFT, -1, &cx, &cy));
    combat_start_at(MAPID_VAPE_CELLAR, CGOAL_EXIT, cx, cy, 0);
    z0 = FIX2INT(doomo_player.z);
    for (t = 0; t < 120; t++) tick(0);
    CHECK_MSG(FIX2INT(doomo_player.z) != z0, "lift at %d,%d did not move (z %d)", cx, cy, z0);
    /* a secret is counted once */
    combat_start(MAPID_VAPE_CELLAR);
    CHECK(find_cell(CELL_SECRET, -1, &cx, &cy));
    combat_start_at(MAPID_VAPE_CELLAR, CGOAL_EXIT, cx, cy, 0);
    for (t = 0; t < 10; t++) tick(0);
    CHECK_EQ(combat_stats()->secrets, 1);
    /* pickups */
    combat_start_at(MAPID_ARENA, CGOAL_ENDLESS, 16, 22, 3072);
    doomo_player.hp = 40;
    hp = doomo_player.hp;
    CHECK(combat_spawn(THING_HEALTH_BIG, 16, 22, 0) >= 0);
    CHECK(combat_spawn(THING_KEY_RED, 16, 21, 0) >= 0);
    CHECK(combat_spawn(THING_ARMOR, 16, 20, 0) >= 0);
    tick(0); tick(0);
    CHECK(doomo_player.hp > hp);
    for (t = 0; t < 60; t++) tick(BTN_UP);
    CHECK(doomo_player.keys & 1);
    CHECK(doomo_player.armor > 0);
    CHECK(combat_stats()->items >= 2);
    /* a red door needs the red key */
    combat_start(MAPID_VAPE_CELLAR);
    if (find_cell(CELL_DOOR, DOOMO_DOOR_TAG_RED, &cx, &cy)) {
        CHECK_EQ(map_door_bump(&doomo_map, cx, cy, 0), 0);
        CHECK_EQ(map_door_bump(&doomo_map, cx, cy, 1), 1);
    }
    /* lava hurts */
    combat_start_at(MAPID_CLOUD_NINE_SPIRE, CGOAL_EXIT, 8, 30, 0);
    CHECK(doomo_map.cells[30 * doomo_map.w + 8].flags & CELL_LAVA);
    for (t = 0; t < 60; t++) tick(0);
    CHECK(doomo_player.hp < 100);
}

TEST(combat_underbelly_bridge_and_secret_spur)
{
    int t;
    opt_set(OPT_DIFFICULTY, DIFF_PLUSHIE);
    combat_start_at(MAPID_HELLVILE_UNDERBELLY, CGOAL_EXIT, 36, 25, 1024);
    for (t = 0; t < 180 && cell_of(doomo_player.y) < 31; t++) {
        tick(BTN_UP);
        CHECK(!(map_cell(&doomo_map, cell_of(doomo_player.x), cell_of(doomo_player.y))->flags & CELL_LAVA));
        CHECK_EQ(doomo_player.crouch, 0);
    }
    CHECK_EQ(cell_of(doomo_player.y), 31);
    for (t = 0; t < 180 && cell_of(doomo_player.y) > 25; t++) tick(BTN_DOWN);
    CHECK_EQ(cell_of(doomo_player.y), 25);

    combat_start_at(MAPID_HELLVILE_UNDERBELLY, CGOAL_EXIT, 40, 26, 1024);
    for (t = 0; t < 90 && !doomo_player.armor; t++) tick(BTN_UP);
    CHECK_EQ(cell_of(doomo_player.y), 28);
    CHECK_EQ(combat_stats()->secrets, 1);
    CHECK(doomo_player.armor > 0);
}

/* Actual cell triggers, the normal secret counter, and real pickups. */
TEST(combat_bone_wing_encounters_and_relics)
{
    static const int ids[] = { MAPID_BONE_CATHEDRAL, MAPID_BONE_CAPITAL };
    static const int pts[][5] = { {10,15,5,2,3072}, {37,39,52,52,1024} };
    int i, j;
    opt_set(OPT_DIFFICULTY, DIFF_NORMAL);
    opt_set(OPT_DEMON_DENSITY, 1);
    for (i = 0; i < 2; ++i) {
        const int *p = pts[i];
        int dormant = 0, awake = 0, idx[2];
        DoomoView3D v;
        combat_start_at(ids[i], CGOAL_EXIT, p[0], p[1], p[4]);
        doomo_player.camera = CAM_FIRST_PERSON;
        for (j = 0; j < ACTOR_MAX; ++j) {
            const DoomoActor *a = &doomo_actors[j];
            if ((a->flags & AF_USED) && IS_DEMON(a->type) && a->arg == 34) {
                CHECK(a->state == AST_DORMANT);
                if (dormant < 2) idx[dormant] = j;
                dormant++;
            }
        }
        CHECK_EQ(dormant, 2);
        if (dormant != 2) return;
        combat_build_view(&v);
        for (j = 0; j < v.sprite_count; ++j) {
            int k;
            for (k = 0; k < 2; ++k) {
                const DoomoActor *a = &doomo_actors[idx[k]];
                CHECK(v.sprites[j].x != a->x || v.sprites[j].y != a->y);
            }
        }
        tick(0);
        CHECK(!(doomo_map.cells[p[1] * doomo_map.w + p[0]].flags & CELL_TRIGGER));
        for (j = 0; j < 2; ++j) {
            const DoomoActor *a = &doomo_actors[idx[j]];
            if (a->state == AST_APPEAR || a->state == AST_CHASE) awake++;
        }
        CHECK_EQ(awake, 2);
        combat_start_at(ids[i], CGOAL_EXIT, p[2], p[3], 0);
        doomo_player.hp = 20;
        tick(0); tick(0);
        CHECK_EQ(combat_stats()->secrets, 1);
        CHECK(combat_stats()->items >= 1);
        CHECK(doomo_player.hp >= 70);
        for (j = 0; j < 5; ++j) tick(0);
        CHECK_EQ(combat_stats()->secrets, 1);
    }
}

/* Trigger the actual pressure plate through a normal combat tick.
 * It must open its remote gate permanently, without opening by bump/key. */
TEST(combat_new_workshops_switches_and_treasures)
{
    static const int ids[] = { MAPID_SUGAR_RUSH_SEWERS, MAPID_PLUSHIE_FACTORY };
    static const int pts[][8] = {
        {36,32,27,38,44,35,46,35},
        {13,28,4,27,7,38,7,42}
    };
    int i, j;
    opt_set(OPT_DIFFICULTY, DIFF_NORMAL);
    opt_set(OPT_DEMON_DENSITY, 1);
    for (i = 0; i < 2; ++i) {
        const int *p = pts[i];
        int dormant = 0, awake = 0;
        combat_start_at(ids[i], CGOAL_EXIT, p[0], p[1], 0);
        for (j = 0; j < ACTOR_MAX; ++j) {
            const DoomoActor *a = &doomo_actors[j];
            if ((a->flags & AF_USED) && IS_DEMON(a->type) && a->arg == 34 &&
                a->state == AST_DORMANT) dormant++;
        }
        CHECK_EQ(dormant, 2);
        tick(0);
        for (j = 0; j < ACTOR_MAX; ++j) {
            const DoomoActor *a = &doomo_actors[j];
            if ((a->flags & AF_USED) && IS_DEMON(a->type) && a->arg == 34 &&
                (a->state == AST_APPEAR || a->state == AST_CHASE)) awake++;
        }
        CHECK_EQ(awake, 2);
        combat_start_at(ids[i], CGOAL_EXIT, p[2], p[3], 0);
        CHECK_EQ(map_door_open(&doomo_map, p[4], p[5]), 0);
        CHECK_EQ(map_door_bump(&doomo_map, p[4], p[5], 3), 0);
        tick(0);
        CHECK(!(doomo_map.cells[p[3] * doomo_map.w + p[2]].flags & CELL_TRIGGER));
        for (j = 0; j < 240; ++j) map_tick(&doomo_map);
        CHECK_EQ(map_door_open(&doomo_map, p[4], p[5]), 256);
        CHECK_EQ(map_door_bump(&doomo_map, p[4], p[5], 0), 1);
        combat_start_at(ids[i], CGOAL_EXIT, p[6], p[7], 0);
        doomo_player.hp = 20;
        tick(0); tick(0);
        CHECK_EQ(combat_stats()->secrets, 1);
        CHECK(combat_stats()->items >= 1);
        CHECK(doomo_player.hp >= 70);
        tick(0);
        CHECK_EQ(combat_stats()->secrets, 1);
    }
}

/* ---- the boss fight opens the way out ----------------------------------- */
TEST(combat_vapula_phases_and_exit)
{
    int boss, t, phases = 0, last_state = -1, ex, ey;
    opt_set(OPT_DIFFICULTY, DIFF_NORMAL);
    opt_set(OPT_CHEAT_GOD_MODE, 1);
    combat_start_at(MAPID_CLOUD_NINE_SPIRE, CGOAL_EXIT, 28, 30, 3072);
    boss = find_actor(THING_LORD_VAPULA);
    CHECK(boss >= 0);
    CHECK(doomo_actors[boss].flags & AF_BOSS);
    CHECK(find_cell(CELL_DOOR, 50, &ex, &ey));
    CHECK_EQ(map_door_open(&doomo_map, ex, ey), 0);
    for (t = 0; t < 30 * 120 && doomo_actors[boss].hp > 0; t++) {
        DoomoActor *b = &doomo_actors[boss];
        if (b->state == AST_PHASE && last_state != AST_PHASE) phases++;
        last_state = b->state;
        if (t % 10 == 0) actor_damage(boss, 60, PLAYER_OWNER, 0, 0, 0, 0);
        doomo_player.angle = (int16_t)fx_atan2(b->y - doomo_player.y, b->x - doomo_player.x);
        tick(0);
        if (t == 300) CHECK(render_combat("vapula") < nat_w);   /* open sky, map edge */
    }
    CHECK_MSG(doomo_actors[boss].hp <= 0, "Vapula survived with %d hp", doomo_actors[boss].hp);
    CHECK_MSG(phases >= 2, "only %d phase changes", phases);
    for (t = 0; t < 200; t++) tick(0);
    CHECK(map_door_open(&doomo_map, ex, ey) > 0);
    CHECK(unlock_has(436));                            /* the BFG blueprint */
    CHECK_EQ(combat_finished(), 0);
    /* walk out */
    CHECK(find_cell(CELL_EXIT, -1, &ex, &ey));
    doomo_player.x = INT2FIX(ex * DOOMO_CELL_UNITS + DOOMO_CELL_UNITS / 2);
    doomo_player.y = INT2FIX(ey * DOOMO_CELL_UNITS + DOOMO_CELL_UNITS / 2);
    doomo_player.z = INT2FIX(cw_floor(ex, ey));
    for (t = 0; t < 40 && !combat_finished(); t++) tick(0);     /* the exit fanfare */
    CHECK_EQ(combat_finished(), 1);
    opt_set(OPT_CHEAT_GOD_MODE, 0);
}

/* ---- cameras ---------------------------------------------------------------- */
TEST(combat_cameras)
{
    DoomoView3D v;
    int t, k, px, py;
    combat_start(MAPID_VAPE_CELLAR);
    doomo_player.camera = CAM_FIRST_PERSON;
    tick(0);
    combat_build_view(&v);
    CHECK_EQ(v.camera, CAM_FIRST_PERSON);
    CHECK_EQ(v.player_sprite, -1);
    CHECK(fx_dist(v.x - doomo_player.x, v.y - doomo_player.y) < INT2FIX(4));
    CHECK(v.map == &doomo_map && v.sprite_count >= 0);
    CHECK(render_combat("cellar_fp") < nat_w);
    combat_toggle_camera();
    CHECK_EQ(doomo_player.camera, CAM_THIRD_PERSON);
    for (t = 0; t < 40; t++) tick(0);
    combat_build_view(&v);
    CHECK_EQ(v.camera, CAM_THIRD_PERSON);
    CHECK(v.player_sprite >= 0 && v.player_sprite < v.sprite_count);
    CHECK(v.sprites[v.player_sprite].img != NULL);
    CHECK(!cw_solid(cell_of(v.x), cell_of(v.y)));
    CHECK(fx_dist(v.x - doomo_player.x, v.y - doomo_player.y) > INT2FIX(24));
    CHECK(render_combat("cellar_tp") < nat_w);
    /* walk around: the camera never ends up inside a wall */
    for (t = 0; t < 600; t++) {
        uint32_t b = (t / 40) % 3 == 0 ? BTN_UP : (t / 40) % 3 == 1 ? BTN_UP | BTN_RIGHT : BTN_DOWN | BTN_LEFT;
        tick(b);
        combat_build_view(&v);
        px = cell_of(v.x); py = cell_of(v.y);
        CHECK_MSG(!cw_solid(px, py), "camera in a wall at %d,%d (tick %d)", px, py, t);
        CHECK(v.z > INT2FIX(cw_floor(px, py)));
    }
    /* shoulder swap moves the camera */
    {
        fix16 x0, y0;
        combat_build_view(&v);
        x0 = v.x; y0 = v.y;
        doomo_player.shoulder ^= 1;
        for (t = 0; t < 30; t++) tick(0);
        combat_build_view(&v);
        CHECK(v.x != x0 || v.y != y0);
    }
    /* back against a wall: the camera pulls in */
    for (k = 0; k < doomo_map.w * doomo_map.h; k++) {
        int x = k % doomo_map.w, y = k / doomo_map.w;
        if (x < 1 || y < 1 || x >= doomo_map.w - 1 || y >= doomo_map.h - 1) continue;
        if (!cw_solid(x, y) && cw_solid(x - 1, y) && !cw_solid(x + 1, y) && !cw_solid(x + 2, y) &&
            !(doomo_map.cells[k].flags & (CELL_DOOR | CELL_LIFT))) {
            combat_start_at(MAPID_VAPE_CELLAR, CGOAL_EXIT, x, y, 0);    /* facing east, wall behind */
            doomo_player.camera = CAM_THIRD_PERSON;
            for (t = 0; t < 30; t++) tick(0);
            combat_build_view(&v);
            CHECK(!cw_solid(cell_of(v.x), cell_of(v.y)));
            CHECK(fx_dist(v.x - doomo_player.x, v.y - doomo_player.y) < INT2FIX(64));
            render_combat("tp_wall");
            break;
        }
    }
    CHECK(k < doomo_map.w * doomo_map.h);
}

TEST(combat_chase_camera_open_ground_exact_for_every_angle)
{
    DoomoView3D v;
    open_combat_floor();
    doomo_player.camera = CAM_THIRD_PERSON;
    input_set_feel(0);
    doomo_player.pitch = 55;
    combat_px.view_h = INT2FIX(24);
    for (int angle = 0; angle <= DOOMO_ANG_MASK; ++angle) {
        int side = (angle & 1) ? -1 : 1;
        int dist = (angle & 2) ? 136 : 124;
        int32_t c = fx_cos(angle), s = fx_sin(angle);
        doomo_player.angle = angle;
        doomo_player.shoulder = side < 0;
        doomo_player.sprint = dist == 136;
        combat_px.cam_ok = 0;
        combat_build_view(&v);
        CHECK_EQ(v.x, doomo_player.x - FIXMUL(c, INT2FIX(dist)) - FIXMUL(s * side, INT2FIX(22)));
        CHECK_EQ(v.y, doomo_player.y - FIXMUL(s, INT2FIX(dist)) + FIXMUL(c * side, INT2FIX(22)));
        CHECK_EQ(v.z, INT2FIX(42) - FIXMUL(55 * 215, INT2FIX(dist)) / 2);
    }
}

TEST(combat_chase_camera_never_crosses_immediate_wall)
{
    DoomoView3D v;
    int cellx, celly;
    open_combat_floor();
    doomo_player.camera = CAM_THIRD_PERSON;
    doomo_player.angle = 0;
    combat_px.view_h = INT2FIX(24); /* a crouched character backing into cover */
    cellx = cell_of(doomo_player.x);
    celly = cell_of(doomo_player.y);
    doomo_player.x = INT2FIX(cellx * CELLU + 3);
    doomo_map.cells[celly * doomo_map.w + cellx - 1].wall = 1;
    combat_build_view(&v);
    CHECK_MSG(!cw_solid(cell_of(v.x), cell_of(v.y)),
              "chase camera moved through its first contact");
    CHECK(v.x <= doomo_player.x);

    /* Clearing the obstruction must restore the preferred chase camera;
     * collisions must not silently change the camera/shoulder setting. */
    doomo_map.cells[celly * doomo_map.w + cellx - 1].wall = 0;
    for (int i = 0; i < 10; ++i) combat_build_view(&v);
    CHECK_EQ(doomo_player.camera, CAM_THIRD_PERSON);
    CHECK(fx_dist(v.x - doomo_player.x, v.y - doomo_player.y) > INT2FIX(116));
}

TEST(combat_chase_camera_never_eases_inside_a_corner)
{
    DoomoView3D v;
    fix16 want_x, want_y, want_z;
    open_combat_floor();
    doomo_player.camera = CAM_THIRD_PERSON;
    doomo_player.angle = 0;
    input_set_feel(0);
    combat_px.view_h = INT2FIX(24);
    combat_build_view(&v);
    want_x = v.x; want_y = v.y; want_z = v.z;
    /* The target arm clears the corner. A stale spring point from a
     * 90-degree turn lies just north of it, so its midpoint lands
     * 1/4 unit inside a wall. Combat LOS permits that final skin. */
    int corner_y = cell_of(want_y) + 1;
    int corner_x = cell_of(want_x);
    doomo_map.cells[corner_y * doomo_map.w + corner_x].wall = 1;
    combat_px.cam_x = want_x;
    combat_px.cam_y = 2 * INT2FIX(corner_y * CELLU) + FIX_HALF - want_y;
    combat_px.cam_z = want_z;
    combat_build_view(&v);
    CHECK_MSG(!cw_solid(cell_of(v.x), cell_of(v.y)),
              "camera accepted a near-contact point inside a solid corner");
    CHECK_EQ(v.x, want_x);
    CHECK_EQ(v.y, want_y);

    /* Easing in empty space is still gradual, not an unconditional snap. */
    doomo_map.cells[corner_y * doomo_map.w + corner_x].wall = 0;
    combat_px.cam_y = want_y + INT2FIX(16);
    combat_build_view(&v);
    CHECK_EQ(v.y, want_y + INT2FIX(8));
}

TEST(combat_chase_camera_fits_inside_crush_gap)
{
    DoomoView3D v;
    int floor, ceiling;
    open_combat_floor();
    doomo_player.camera = CAM_THIRD_PERSON;
    /* A nearly shut door/mover can leave an eight-unit-high slice.
     * A fixed six units of padding on both sides has no solution. */
    for (int i = 0; i < doomo_map.w * doomo_map.h; ++i) {
        doomo_map.cells[i].ceil_tex = TEX_TILE_FLOOR;
        doomo_map.cells[i].ceil_h = 1;
    }
    combat_build_view(&v);
    floor = cw_floor(cell_of(v.x), cell_of(v.y));
    ceiling = cw_ceil(cell_of(v.x), cell_of(v.y));
    CHECK_EQ(v.z, INT2FIX((floor + ceiling) / 2));
}

TEST(combat_live_hit_feedback_leaves_terrain_visible)
{
    DoomoView3D v;
    int peak = 0;
    open_combat_floor();
    doomo_player.hp = 70;
    opt_set(OPT_REDUCE_FLASH, 0);
    for (int t = 18; t >= 1; --t) {
        doomo_player.hurt_flash = t;
        combat_build_view(&v);
        CHECK_EQ(v.tint, TINT_RED);
        CHECK(v.tint_level >= 1 && v.tint_level <= 8);
        if (t < 18) CHECK(v.tint_level <= peak);
        peak = v.tint_level;
    }
    CHECK(peak < 5);
    opt_set(OPT_REDUCE_FLASH, 1);
    doomo_player.hurt_flash = 18;
    combat_build_view(&v);
    CHECK_EQ(v.tint, TINT_RED);
    CHECK(v.tint_level > 0 && v.tint_level <= 3);
    doomo_player.hurt_flash = 0;
    combat_build_view(&v);
    CHECK_EQ(v.tint_level, 0);
}

TEST(combat_pickup_fade_reveals_portal_light_without_a_dim_frame)
{
    DoomoView3D v;
    open_combat_floor();
    doomo_map.cells[cell_of(doomo_player.y) * doomo_map.w +
                    cell_of(doomo_player.x)].flags |= CELL_PORTAL;
    opt_set(OPT_REDUCE_FLASH, 0);
    doomo_player.pickup_flash = 8;
    combat_build_view(&v);
    CHECK_EQ(v.tint, TINT_GOLD);
    CHECK_EQ(v.tint_level, 6);
    doomo_player.pickup_flash = 3;
    combat_build_view(&v);
    CHECK_EQ(v.tint, TINT_PURPLE);
    CHECK_EQ(v.tint_level, 4);
}

/* ---- the scenes ----------------------------------------------------------------- */
TEST(combat_scene_pause_finish_and_death)
{
    uint32_t t0;
    int i, cam, ex, ey;
    uint32_t money0;
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_COMBAT, MAPID_VAPE_CELLAR);
    CHECK(scene_top() == &SCENE_COMBAT);
    for (i = 0; i < 40; i++) frame(i > 20 && i < 30 ? BTN_UP : 0);
    shot("combat_play");
    t0 = combat_stats()->ticks;
    CHECK(t0 > 0);
    frame(BTN_START); frame(0);
    for (i = 0; i < 10; i++) frame(0);
    CHECK_EQ(combat_stats()->ticks, t0);              /* paused */
    shot("combat_pause");
    cam = doomo_player.camera;
    frame(BTN_DOWN); frame(0); frame(BTN_DOWN); frame(0); frame(BTN_DOWN); frame(0);   /* Music, Weapons -> Camera */
    frame(BTN_A); frame(0);
    CHECK(doomo_player.camera != cam);
    frame(BTN_UP); frame(0);                                    /* -> Weapons */
    frame(BTN_A); frame(0);
    shot("combat_weapons");
    frame(BTN_B); frame(0);
    frame(BTN_START); frame(0);
    for (i = 0; i < 5; i++) frame(0);
    CHECK(combat_stats()->ticks > t0);                 /* resumed */
    /* die -> retry */
    combat_hurt_player(999, 0, 0, -1);
    for (i = 0; i < 80; i++) frame(0);                          /* the death cam */
    CHECK_EQ(combat_finished(), -1);
    shot("combat_dead");
    frame(BTN_A); frame(0);
    CHECK_EQ(combat_finished(), 0);
    CHECK_EQ(doomo_player.hp, 100);
    CHECK(scene_top() == &SCENE_COMBAT);
    /* reach the exit -> tally -> leave */
    money0 = doomo_town.money;
    CHECK(find_cell(CELL_EXIT, -1, &ex, &ey));
    doomo_player.x = INT2FIX(ex * DOOMO_CELL_UNITS + DOOMO_CELL_UNITS / 2);
    doomo_player.y = INT2FIX(ey * DOOMO_CELL_UNITS + DOOMO_CELL_UNITS / 2);
    doomo_player.z = INT2FIX(cw_floor(ex, ey));
    for (i = 0; i < 90; i++) frame(0);
    CHECK_EQ(combat_finished(), 1);
    shot("combat_done");
    CHECK(doomo_town.money > money0);
    frame(BTN_A); frame(0);
    CHECK(scene_top() != &SCENE_COMBAT);
    CHECK_EQ(combat_last_result(), 1);
    /* quitting from the pause menu */
    scene_push(&SCENE_COMBAT, MAPID_CLOUD_NINE_SPIRE);
    for (i = 0; i < 10; i++) frame(0);
    shot("spire_play");
    frame(BTN_START); frame(0);
    frame(BTN_UP); frame(0);                                    /* wraps to Quit level */
    frame(BTN_A); frame(0);
    for (i = 0; i < 4 && scene_top() != &SCENE_COMBAT; i++) { frame(BTN_LEFT); frame(0); frame(BTN_A); frame(0); }
    CHECK(scene_top() != &SCENE_COMBAT);
    CHECK_EQ(combat_last_result(), -2);
}

TEST(combat_scene_workshop_and_weld_game)
{
    int i, before = 0, after = 0, frame_before;
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_WORKSHOP, 0);
    for (i = 0; i < 10; i++) frame(0);
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++) before += (doomo_town.weapons[i].flags & WF_VALID) != 0;
    CHECK(before >= 1);
    shot("workshop");
    frame_before = weld_pending.frame;
    frame(BTN_RIGHT); frame(0);
    CHECK(weld_pending.frame != frame_before);
    frame(BTN_X); frame(0);                                      /* surprise me */
    for (i = 0; i < 6; i++) frame(0);
    shot("workshop_random");
    weld_default(&weld_pending, WFRAME_PISTOL, WSTYLE_CUTE);     /* affordable */
    frame(BTN_A); frame(0);                                      /* jump to WELD! */
    frame(BTN_A); frame(0);                                      /* confirm modal */
    frame(BTN_LEFT); frame(0);
    frame(BTN_A); frame(0);                                      /* yes */
    CHECK(scene_top() == &SCENE_WELD_GAME);
    for (i = 0; i < 30; i++) frame(0);
    shot("weld_intro");
    /* weld: hold the torch on, steer roughly along the seam */
    for (i = 0; i < 30 * 40 && scene_top() == &SCENE_WELD_GAME; i++) {
        uint32_t b = (i % 5) ? BTN_A : 0;
        if (i == 400) shot("weld_game");
        frame(b);
    }
    for (i = 0; i < 300 && scene_top() == &SCENE_WELD_GAME; i++) frame(i % 2 ? BTN_A : 0);
    CHECK(scene_top() == &SCENE_WORKSHOP);
    for (i = 0; i < 4; i++) frame(0);
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++) after += (doomo_town.weapons[i].flags & WF_VALID) != 0;
    CHECK_EQ(after, before + 1);
    CHECK(progress_get(PROG_WEAPONS_WELDED) >= 1);
    shot("workshop_armory");
    /* practice from the weld game itself never welds */
    scene_push(&SCENE_WELD_GAME, 1);
    for (i = 0; i < 30 * 50 && scene_top() == &SCENE_WELD_GAME; i++) frame(i % 3 ? BTN_A : 0);
    CHECK(scene_top() == &SCENE_WORKSHOP);
    for (i = 0; i < 4; i++) frame(0);
    after = 0;
    for (i = 0; i < DOOMO_MAX_WEAPONS; i++) after += (doomo_town.weapons[i].flags & WF_VALID) != 0;
    CHECK_EQ(after, before + 1);
    frame(BTN_B); frame(0);
    CHECK(scene_top() != &SCENE_WORKSHOP);
}

TEST(combat_scene_arena_waves)
{
    int i;
    uint32_t money0 = doomo_town.money, kills;
    opt_set(OPT_CHEAT_GOD_MODE, 1);
    scene_set(&SCENE_TITLE, 0);
    scene_push(&SCENE_ARENA, 0);
    combat_autopilot(1);
    for (i = 0; i < 30 * 150; i++) {
        frame(0);
        if (i == 400) shot("arena");
    }
    kills = combat_stats()->kills;
    CHECK_MSG(kills >= 8, "only %u arena kills", (unsigned)kills);
    combat_autopilot(0);
    opt_set(OPT_CHEAT_GOD_MODE, 0);
    frame(BTN_START); frame(0);
    shot("arena_pause");
    frame(BTN_DOWN); frame(0); frame(BTN_DOWN); frame(0);
    frame(BTN_A); frame(0);                                      /* give up */
    for (i = 0; i < 70; i++) frame(0);
    shot("arena_over");
    CHECK(doomo_town.money > money0);
    CHECK(progress_get(PROG_ARENA_WAVES) >= 1);
    frame(BTN_A); frame(0);
    CHECK(scene_top() != &SCENE_ARENA);
}

/* ---- misc API ----------------------------------------------------------------- */
TEST(combat_api_misc)
{
    int t;
    CHECK(combat_demon_name(THING_LORD_VAPULA)[0]);
    CHECK(combat_demon_blurb(THING_IMPLING)[0]);
    CHECK(combat_give_starter_weapons() >= 0);
    combat_start_ex(MAPID_ARENA, CGOAL_KILL_ALL);
    for (t = 0; t < 40; t++) tick(0);
    CHECK_EQ(combat_finished(), 1);                    /* nothing to kill */
    combat_start_ex(MAPID_ARENA, CGOAL_KILL_ALL);
    CHECK(combat_spawn(THING_PUFF_DEMON, 16, 16, 1) >= 0);
    tick(0);
    CHECK_EQ(combat_finished(), 0);
    CHECK_EQ(combat_demons_alive(), 1);
    combat_refill_ammo(100);
    for (t = 0; t < AMMO_COUNT; t++) CHECK(combat_ammo(t) > 0 && combat_ammo(t) <= combat_ammo_max(t));
    CHECK_EQ(combat_ammo(AMMO_COUNT), 0);
    combat_next_weapon(1);
    combat_next_weapon(-1);
    CHECK(combat_weapon() != NULL);
    /* an empty map id falls back to a playable room */
    combat_start(MAPID_COUNT + 3);
    for (t = 0; t < 30; t++) tick(BTN_UP);
    CHECK(doomo_player.hp == 100);
}

/* U3a: the pause shell's Music row changes the volume on the spot, clamps, and never leaves the fight */
TEST(u3a_pause_music_row_changes_the_volume_in_place)
{
    int i, v;
    scene_set(&SCENE_TITLE, 0);
    opt_set(OPT_MUSIC_VOL, 7);
    scene_push(&SCENE_COMBAT, MAPID_VAPE_CELLAR);
    for (i = 0; i < 40; i++) frame(0);
    frame(BTN_START); frame(0);
    frame(BTN_DOWN); frame(0);                        /* Resume -> Music */
    frame(BTN_LEFT); frame(0);
    CHECK_EQ(opt_get(OPT_MUSIC_VOL), 6);
    frame(BTN_RIGHT); frame(0); frame(BTN_RIGHT); frame(0);
    CHECK_EQ(opt_get(OPT_MUSIC_VOL), 8);
    frame(BTN_A); frame(0);                           /* A on the row does nothing (no quit) */
    CHECK(scene_top() == &SCENE_COMBAT);
    CHECK_EQ(opt_get(OPT_MUSIC_VOL), 8);
    for (i = 0; i < 15; i++) { frame(BTN_RIGHT); frame(0); }
    v = opt_get(OPT_MUSIC_VOL);
    CHECK_EQ(v, doomo_option_info[OPT_MUSIC_VOL].count - 1);       /* clamped at the top */
    for (i = 0; i < 15; i++) { frame(BTN_LEFT); frame(0); }
    CHECK_EQ(opt_get(OPT_MUSIC_VOL), 0);                           /* and at off */
    {
        char b[24];
        CHECK_STR(pause_music_label(b, sizeof b), "Music: off");
    }
    frame(BTN_B); frame(0);                           /* back in the fight */
    CHECK(scene_top() == &SCENE_COMBAT);
    opt_set(OPT_MUSIC_VOL, 7);
}

/* (perf, X5) combat_bb_sort (the billboard pass without a root per actor) gives exactly the order, count and near
 * test of the old fx_dist() insertion sort: random layouts at every scale, exact ties, near-ties one fix16 step
 * apart, actors on the cull ring and behind the eye. */
static int ref_bb_sort(fix16 ex, fix16 ey, fix16 fx, fix16 fy, int16_t *order, int32_t *dist)
{
    int i, k, cnt = 0;
    for (i = 0; i < ACTOR_MAX; i++) {
        const DoomoActor *a = &doomo_actors[i];
        fix16 rx, ry, depth, dd;
        if (!(a->flags & AF_USED)) continue;
        rx = a->x - ex; ry = a->y - ey;
        depth = FIXMUL(rx, fx) + FIXMUL(ry, fy);
        if (depth < -INT2FIX(48)) continue;
        dd = fx_dist(rx, ry);
        if (dd > INT2FIX(30 * CELLU)) continue;
        for (k = cnt; k > 0 && dist[k - 1] > dd; k--) { dist[k] = dist[k - 1]; order[k] = order[k - 1]; }
        dist[k] = dd;
        order[k] = (int16_t)i;
        cnt++;
    }
    return cnt;
}

TEST(x5_billboard_sort_matches_the_fx_dist_sort)
{
    static int16_t o1[ACTOR_MAX], o2[ACTOR_MAX];
    static int32_t d1[ACTOR_MAX];
    static uint32_t k2[ACTOR_MAX];
    static DoomoActor saved[ACTOR_MAX];
    uint32_t r = 12345u;
    int round, i, k;
    memcpy(saved, doomo_actors, sizeof(saved));
    for (round = 0; round < 4000; round++) {
        fix16 ex, ey, fx, fy, base;
        int n1, n2, ang, layout = round % 5;
#define RND() (r ^= r << 13, r ^= r >> 17, r ^= r << 5, r)
        memset(doomo_actors, 0, sizeof(doomo_actors));
        ex = (fix16)(RND() % (64u * 65536u * 40u)) - INT2FIX(64 * 20);
        ey = (fix16)(RND() % (64u * 65536u * 40u)) - INT2FIX(64 * 20);
        ang = (int)(RND() & DOOMO_ANG_MASK);
        fx = fx_cos(ang); fy = fx_sin(ang);
        base = (fix16)(RND() % (uint32_t)INT2FIX(30 * CELLU + 8));
        for (i = 0; i < ACTOR_MAX; i++) {
            DoomoActor *a = &doomo_actors[i];
            uint32_t pick = RND();
            if ((pick & 7) == 0) continue;               /* some slots unused */
            a->flags = AF_USED;
            switch (layout) {
            case 0:                                      /* anywhere within ~35 cells */
                a->x = ex + (fix16)(RND() % (uint32_t)INT2FIX(70 * CELLU)) - INT2FIX(35 * CELLU);
                a->y = ey + (fix16)(RND() % (uint32_t)INT2FIX(70 * CELLU)) - INT2FIX(35 * CELLU);
                break;
            case 1: {                                    /* on one ring: equal and near-equal distances */
                int an = (int)(RND() & DOOMO_ANG_MASK);
                fix16 rad = base + (fix16)(RND() % 5u) - 2;
                a->x = ex + FIXMUL(fx_cos(an), rad);
                a->y = ey + FIXMUL(fx_sin(an), rad);
                break;
            }
            case 2: {                                    /* mirrored pairs: exact ties */
                fix16 dx = (fix16)(RND() % (uint32_t)INT2FIX(20 * CELLU)), dy = (fix16)(RND() % 4096u);
                if (pick & 8) dx = -dx;
                if (pick & 16) { fix16 t = dx; dx = dy; dy = t; }
                a->x = ex + dx;
                a->y = ey + ((pick & 32) ? -dy : dy);
                break;
            }
            case 3: {                                    /* close in: 0..3 cells, many tiny steps */
                a->x = ex + (fix16)(RND() % (uint32_t)INT2FIX(6 * CELLU)) - INT2FIX(3 * CELLU);
                a->y = ey + (fix16)(RND() % 64u) - 32;
                break;
            }
            default: {                                   /* the 30-cell cull ring, +- a few steps */
                int an = (int)(RND() & DOOMO_ANG_MASK);
                fix16 rad = INT2FIX(30 * CELLU) + (fix16)(RND() % 4u) - 2;
                if (pick & 64) rad = INT2FIX(3 * CELLU) + (fix16)(RND() % 4u) - 2;   /* or the flash ring */
                a->x = ex + FIXMUL(fx_cos(an), rad) + (fix16)(RND() % 3u) - 1;
                a->y = ey + FIXMUL(fx_sin(an), rad) + (fix16)(RND() % 3u) - 1;
                break;
            }
            }
        }
#undef RND
        n1 = ref_bb_sort(ex, ey, fx, fy, o1, d1);
        n2 = combat_bb_sort(ex, ey, fx, fy, o2, k2);
        CHECK_EQ(n2, n1);
        for (k = 0; k < n1; k++) {
            CHECK_EQ(o2[k], o1[k]);
            CHECK_EQ(k2[k] < (uint32_t)((((uint64_t)INT2FIX(3 * CELLU)) * (uint64_t)INT2FIX(3 * CELLU)) >> BB_KEY_SHIFT),
                     d1[k] < INT2FIX(3 * CELLU));
        }
    }
    memcpy(doomo_actors, saved, sizeof(saved));
}

/* The GBA asks the raycaster whether an actor is hidden before it has its picture (combat_bb_collect): the widths it
 * asks with must hold every picture, or a monster would blink out at the edge of the view. */
TEST(combat_actor_half_width_holds_every_picture)
{
    int type, state, t, seen = 0;
    open_combat_floor();
    for (type = 1; type < THING_COUNT; type++) {
        int slot, half = 0, big = 0, flags, scale, zoff;
        DoomoActor keep;
        slot = combat_spawn(type, 11, 10, 0);
        if (slot < 0) continue;
        keep = doomo_actors[slot];
        for (state = AST_IDLE; state <= AST_PHASE; state++) {
            for (t = 0; t < 64; t++) {
                DoomoActor *a = &doomo_actors[slot];
                const DoomoImage *img;
                *a = keep;
                if (IS_DEMON(type)) { a->state = (uint8_t)state; a->timer = (uint16_t)t; }
                a->anim = (uint16_t)(t * 4);
                img = actor_image(a, &flags, &scale, &zoff);
                if (!img) continue;
                half = DOOMO_MAX(half, (img->w * scale + 511) / 512);
                big = DOOMO_MAX(big, (img->w * 2000 + 511) / 512);
            }
            if (!IS_DEMON(type)) break;
        }
        doomo_actors[slot] = keep;
        doomo_actors[slot].flags = 0;
        seen += half > 0;
        CHECK(half <= ACTOR_HALF_WIDTH(type));
        if (IS_DEMON(type)) CHECK(big <= ACTOR_HALF_ENLARGED);
    }
    CHECK(seen > 25);
    for (t = 1; t < SPR_COUNT; t++) {                        /* effects and gibs: any sprite, scale 300 at most */
        int f;
        if (t == SPR_LORD_VAPULA) continue;
        for (f = 0; f < sprite_frames(t); f++) CHECK(sprite_image(t, f)->w * 300 / 512 <= ACTOR_HALF_WIDTH(AK_EFFECT));
    }
    for (t = 0; t < ART_COUNT; t++) CHECK(actor_art_image(t, 0)->w * 300 / 512 <= ACTOR_HALF_WIDTH(AK_EFFECT));
}

/* The GBA's HUD puts baked digits down instead of drawing them from the font (combat_hud.c num_big): in each of its
 * colour sets they must be the pixels ui_text_big draws. */
#include "../gen/bone_digits.inc"
TEST(combat_baked_digits_are_the_font)
{
    static const uint8_t baked[4][10][12 * 20] = {
        BONE_DIGITS(PAL_WHITE, PAL_RAMP(RAMP_BONE, 7), PAL_RAMP(RAMP_BLOOD, 0)),
        BONE_DIGITS(PAL_RAMP(RAMP_LAVA, 7), PAL_RAMP(RAMP_LAVA, 6), PAL_RAMP(RAMP_BLOOD, 0)),
        BONE_DIGITS(PAL_WHITE, PAL_WHITE, PAL_RAMP(RAMP_PASTEL_PINK, 0)),
        BONE_DIGITS(PAL_PAINT(PAINT_CHERRY, 2), PAL_PAINT(PAINT_CHERRY, 1), PAL_RAMP(RAMP_PASTEL_PINK, 0)),
    };
    static const uint8_t ink[4][2] = {
        { PAL_RAMP(RAMP_BONE, 7), PAL_RAMP(RAMP_BLOOD, 0) },
        { PAL_RAMP(RAMP_LAVA, 6), PAL_RAMP(RAMP_BLOOD, 0) },
        { PAL_WHITE, PAL_RAMP(RAMP_PASTEL_PINK, 0) },
        { PAL_PAINT(PAINT_CHERRY, 1), PAL_RAMP(RAMP_PASTEL_PINK, 0) },
    };
    int set, d;
    for (set = 0; set < 4; set++)
        for (d = 0; d < 10; d++) {
            uint8_t px[12 * 20];
            char s[2] = { (char)('0' + d), 0 };
            memset(px, 0, sizeof px);
            ui_raster_target(px, 0, 0, 12, 20);
            ui_text_big(1, 1, s, 2, ink[set][0], ink[set][1]);
            ui_raster_target_off();
            CHECK(memcmp(px, baked[set][d], sizeof px) == 0);
        }
}

/* A monster at rest skips the search for its floor (actor.c demon_rests) until the map or its spot changes. */
extern unsigned actor_rest_hits, actor_rest_bad;
void actor_floors_changed(void);         /* map.h MAP_CELLS_CHANGED calls it in the core of this build */
TEST(combat_monster_at_rest_follows_its_floor)
{
    int slot, i;
    DoomoActor *a;
    unsigned hits;
    open_combat_floor();
    opt_set(OPT_CHEAT_GOD_MODE, 1);
    slot = actor_spawn_demon(THING_BONE_JESTER, INT2FIX(20 * 64 + 32), INT2FIX(20 * 64 + 32), 0, THF_DORMANT, 0);
    CHECK(slot >= 0);
    if (slot < 0) return;
    a = &doomo_actors[slot];
    a->state = AST_DORMANT;
    a->z = 0;
    actor_rest_bad = 0;
    for (i = 0; i < 4; i++) actors_tick();
    hits = actor_rest_hits;
    for (i = 0; i < 4; i++) actors_tick();
    CHECK_EQ(actor_rest_hits, hits + 4);
    /* the floor rises under it, then drops away */
    doomo_map.cells[20 * doomo_map.w + 20].floor_h = 2;
    actor_floors_changed();
    actors_tick();
    CHECK_EQ(a->z, INT2FIX(2 * DOOMO_HEIGHT_STEP));
    actors_tick();
    doomo_map.cells[20 * doomo_map.w + 20].floor_h = 0;
    actor_floors_changed();
    actors_tick();
    CHECK(a->z < INT2FIX(2 * DOOMO_HEIGHT_STEP));
    for (i = 0; i < 60; i++) actors_tick();
    CHECK_EQ(a->z, 0);
    /* moved from outside: found again where it is now */
    doomo_map.cells[20 * doomo_map.w + 22].floor_h = 1;
    actor_floors_changed();
    actors_tick(); actors_tick();
    a->x += INT2FIX(128);
    actors_tick();
    CHECK_EQ(a->z, INT2FIX(DOOMO_HEIGHT_STEP));
    /* the same spot after many map changes: the version number has come round */
    a->x -= INT2FIX(128);
    a->z = 0;
    for (i = 0; i < 200; i++) { actor_floors_changed(); if (i % 63 == 0) actors_tick(); }
    CHECK_EQ(a->z, 0);
    CHECK_EQ(actor_rest_bad, 0);
    opt_set(OPT_CHEAT_GOD_MODE, 0);
}
