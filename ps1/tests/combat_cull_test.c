/* Exercise the actual PS1 collector, including its static sorter. Build with
 * function/data sections and GC so unrelated game systems need no substitutes.
 * --transcript serializes renderer inputs for old/new source comparisons;
 * distance-call totals go to stderr and are not part of that transcript. */
#include <stdio.h>
#include <stdlib.h>

#ifndef DOOMO_PLATFORM_PS1
#error This fixture must select the production PS1 branch.
#endif
#ifndef COMBAT_SOURCE
#define COMBAT_SOURCE "../../core/src/combat.c"
#endif
#include COMBAT_SOURCE

DoomoActor doomo_actors[ACTOR_MAX];
static int actor_end;
int actor_slot_limit(void) { return actor_end; }
DoomoTown doomo_town;
static DoomoBillboard storage[DOOMO_FRAME_BB_MAX];
DoomoBillboard *const doomo_frame_bb = storage;
extern const DoomoMapDef map_def_bone_cathedral, map_def_graveyard_shift;

static const uint8_t pixel[] = { 1 };
static DoomoImage images[ACTOR_MAX];
static const DoomoImage body = { 1, 1, pixel, 1 };
static unsigned calls, image_count, fighter_count, checks, failures, frames;
static unsigned long total_calls;
static int image_order[ACTOR_MAX], fighter_args[4], transcript;

#define CHECK(p) do { ++checks; if (!(p)) { ++failures; \
    fprintf(stderr, "FAIL %d: %s\n", __LINE__, #p); } } while (0)

fix16 __real_fx_dist(fix16 dx, fix16 dy);
fix16 __wrap_fx_dist(fix16 dx, fix16 dy)
{
    ++calls;
    return __real_fx_dist(dx, dy);
}

const DoomoImage *actor_image(const DoomoActor *actor, int *flags, int *scale, int *zoff)
{
    int slot = (int)(actor - doomo_actors);
    image_order[image_count++] = slot;
    *flags = BB_SHADOW | (slot & 1 ? BB_FLIPX : 0);
    *scale = 200 + slot;
    *zoff = slot % 7;
    return actor->aux || (IS_DEMON(actor->type) && actor->state == AST_DORMANT) ? NULL : &images[slot];
}

const DoomoImage *fighter_image(int resident, int view, int anim, int weapon)
{
    ++fighter_count;
    fighter_args[0] = resident; fighter_args[1] = view;
    fighter_args[2] = anim; fighter_args[3] = weapon;
    return &body;
}

static void reset(DoomoView3D *v)
{
    int i;
    memset(v, 0, sizeof *v);
    memset(doomo_actors, 0, sizeof doomo_actors);
    actor_end = 0;
    memset(&doomo_player, 0, sizeof doomo_player);
    memset(&combat_px, 0, sizeof combat_px);
    memset(&combat_st, 0, sizeof combat_st);
    memset(&doomo_town, 0, sizeof doomo_town);
    memset(storage, 0, sizeof storage);
    doomo_player.hp = 100;
    doomo_player.resident_id = 7;
    doomo_town.weapons[0].flags = WF_VALID;
    doomo_town.weapons[0].frame = WFRAME_FISTS;
    doomo_town.weapons[0].sight = WSIGHT_THERMAL;
    v->player_sprite = -1;
    for (i = 0; i < ACTOR_MAX; ++i) {
        images[i].w = images[i].h = 1;
        images[i].pix = pixel;
    }
}

static void actor(int slot, fix16 x, fix16 y)
{
    DoomoActor *a = &doomo_actors[slot];
    a->flags = AF_USED;
    if (slot >= actor_end) actor_end = slot + 1;
    a->x = x; a->y = y; a->z = INT2FIX(slot % 5);
    a->type = slot & 1 ? THING_PROP_BARREL : THING_IMPLING;
}

static int image_id(const DoomoImage *img)
{
    return img == &body ? ACTOR_MAX : (int)(img - images);
}

static void render(DoomoView3D *v, const char *name)
{
    unsigned j;
    int i;
    calls = image_count = fighter_count = 0;
    memset(fighter_args, 0, sizeof fighter_args);
    combat_view_sprites(v);
    total_calls += calls;
    ++frames;
    CHECK(v->sprites == storage && v->sprite_count <= BB_MAX);
    if (!transcript) return;
    printf("%u %s %d %d images", frames, name, v->sprite_count, v->player_sprite);
    for (j = 0; j < image_count; ++j) printf(" %d", image_order[j]);
    printf(" fighter %u %d %d %d %d\n", fighter_count,
           fighter_args[0], fighter_args[1], fighter_args[2], fighter_args[3]);
    for (i = 0; i < v->sprite_count; ++i) {
        const DoomoBillboard *b = &v->sprites[i];
        printf("%d %d %d %d %u %u %u\n", image_id(b->img),
               b->x, b->y, b->z, b->scale, b->flags, b->light);
    }
}

static void boundaries(void)
{
    const fix16 r = INT2FIX(30 * CELLU);
    const struct { fix16 x, y; unsigned distance_calls; int visible; } cases[] = {
        { r - 1, 0, 1, 1 }, { r, 0, 1, 1 }, { r + 1, 0, 0, 0 },
        { r, 1, 1, 1 }, { r, 15863, 1, 1 }, { r, 15864, 1, 0 },
        { INT2FIX(40 * CELLU), 0, 0, 0 },
        { 0, r, 1, 1 }, { 0, r + 1, 0, 0 },
        { -INT2FIX(48), 0, 1, 1 }, { -INT2FIX(48) - 1, 0, 0, 0 },
        { -r - 1, 0, 0, 0 }
    };
    unsigned i;
    int turn;
    for (turn = 0; turn < 4; ++turn) for (i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        DoomoView3D v;
        fix16 x = cases[i].x, y = cases[i].y, t;
        int j;
        reset(&v);
        v.x = INT2FIX(20 * CELLU); v.y = INT2FIX(20 * CELLU);
        v.angle = (int16_t)(turn * 1024);
        for (j = 0; j < turn; ++j) { t = x; x = -y; y = t; }
        actor(0, v.x + x, v.y + y);
        render(&v, "boundary");
        CHECK(v.sprite_count == cases[i].visible);
        CHECK(image_count == (unsigned)cases[i].visible);
        CHECK(fighter_count == 0 && v.player_sprite == -1);
        if (!transcript) CHECK(calls == cases[i].distance_calls);
    }
}

static void ordering_and_body(void)
{
    DoomoView3D v;
    int i;
    reset(&v);
    actor(0, 100000, 2); actor(1, 100000, 1); actor(2, 99999, 0);
    actor(3, -INT2FIX(49), 0);
    combat_px.flash = 1; combat_px.zoom_t = 200;
    render(&v, "rounded-ties");
    CHECK(v.sprite_count == 3 && image_count == 3);
    CHECK(image_order[0] == 2 && image_order[1] == 0 && image_order[2] == 1);
    CHECK(v.sprites[0].light == 4 && v.sprites[2].light == 4);
    CHECK((v.sprites[0].flags & BB_FULLBRIGHT) && !(v.sprites[2].flags & BB_FULLBRIGHT));

    reset(&v);
    for (i = 0; i < ACTOR_MAX; ++i) actor(i, INT2FIX(i + 1), 0);
    for (i = 0; i < 3; ++i) doomo_actors[i].aux = 1;
    doomo_player.camera = v.camera = CAM_THIRD_PERSON;
    doomo_player.x = INT2FIX(20); doomo_player.y = INT2FIX(10);
    doomo_player.crouch = 1; doomo_player.angle = 300;
    combat_px.flash = 1; combat_px.invuln = 1; combat_st.ticks = 1;
    render(&v, "null-images-cap-body");
    CHECK(v.sprite_count == BB_MAX - 1 && v.player_sprite == BB_MAX - 2);
    CHECK(image_count == BB_MAX + 1 && image_order[image_count - 1] == BB_MAX);
    CHECK(image_id(v.sprites[0].img) == 3 && image_id(v.sprites[BB_MAX - 3].img) == BB_MAX);
    CHECK(fighter_count == 1 && fighter_args[0] == 7 && fighter_args[2] == 4);
    CHECK(v.sprites[v.player_sprite].img == &body && v.sprites[v.player_sprite].scale == 240);
    CHECK(v.sprites[v.player_sprite].light == 3 && (v.sprites[v.player_sprite].flags & BB_TRANSLUCENT));
}

static void dormant_and_sparse(void)
{
    DoomoView3D v;
    reset(&v);
    actor(0, INT2FIX(32), 0);
    doomo_actors[0].state = AST_DORMANT;
    actor(ACTOR_MAX - 1, INT2FIX(64), 0);
    render(&v, "dormant-sparse");
    CHECK(v.sprite_count == 1);
    CHECK(image_id(v.sprites[0].img) == ACTOR_MAX - 1);
    if (!transcript) CHECK(calls == 1 && image_count == 1);
    doomo_actors[0].state = AST_CHASE;
    render(&v, "awakened-sparse");
    CHECK(v.sprite_count == 2);
    CHECK(image_id(v.sprites[0].img) == 0);
    CHECK(image_id(v.sprites[1].img) == ACTOR_MAX - 1);
    doomo_actors[ACTOR_MAX - 1].flags = 0;
    actor_end = 1;
    render(&v, "trimmed-sparse");
    CHECK(v.sprite_count == 1);
    CHECK(image_id(v.sprites[0].img) == 0);
}

static uint32_t random_state = UINT32_C(0x584ca107);
static uint32_t next_random(void)
{
    random_state = random_state * UINT32_C(1664525) + UINT32_C(1013904223);
    return random_state;
}

static void seeded_layouts(void)
{
    int frame, i;
    for (frame = 0; frame < 256; ++frame) {
        DoomoView3D v;
        reset(&v);
        v.x = INT2FIX((int)(next_random() % 4096));
        v.y = INT2FIX((int)(next_random() % 4096));
        v.angle = (int16_t)(next_random() & 4095);
        doomo_player.x = v.x + INT2FIX(32); doomo_player.y = v.y - INT2FIX(32);
        doomo_player.angle = (int16_t)(next_random() & 4095);
        doomo_player.camera = v.camera = (uint8_t)(frame & 1);
        doomo_player.hp = frame % 3 ? 100 : 0;
        doomo_player.roll_timer = (uint8_t)(frame % 5 == 0);
        combat_px.flash = (uint8_t)(frame & 2);
        combat_px.zoom_t = (uint8_t)(frame & 4 ? 200 : 0);
        combat_px.invuln = 1; combat_st.ticks = (uint32_t)frame;
        for (i = 0; i < ACTOR_MAX; ++i) {
            fix16 x = INT2FIX((int)(next_random() % 8193) - 4096);
            fix16 y = INT2FIX((int)(next_random() % 8193) - 4096);
            actor(i, v.x + x, v.y + y);
            doomo_actors[i].aux = (uint8_t)(next_random() % 7 == 0);
            if (next_random() % 9 == 0) doomo_actors[i].flags = 0;
        }
        render(&v, "seeded");
    }
}

static void map_layout(const DoomoMapDef *map)
{
    DoomoView3D v;
    unsigned i;
    int slot = 0;
    reset(&v);
    for (i = 0; i < map->thing_count; ++i) {
        const DoomoThing *t = &map->things[i];
        fix16 x = INT2FIX(t->x * CELLU + CELLU / 2);
        fix16 y = INT2FIX(t->y * CELLU + CELLU / 2);
        if (t->type == THING_PLAYER_START) { v.x = x; v.y = y; v.angle = (int16_t)(t->angle * 16); }
        else if (t->type != THING_NPC && slot < ACTOR_MAX) {
            actor(slot, x, y); doomo_actors[slot++].type = t->type;
        }
    }
    render(&v, map->name);
    fprintf(stderr, "%s initial-placement fixture: %u distance calls, %d billboards\n",
            map->name, calls, v.sprite_count);
}

int main(int argc, char **argv)
{
    transcript = argc == 2 && !strcmp(argv[1], "--transcript");
    if (argc > 1 && !transcript) return EXIT_FAILURE;
    boundaries();
    ordering_and_body();
    if (!transcript) dormant_and_sparse(); /* new fixture, not part of legacy comparison */
    seeded_layouts();
    map_layout(&map_def_bone_cathedral);
    map_layout(&map_def_graveyard_shift);
    fprintf(stderr, "PS1 collector: %u frames, %u checks, %u failures, %lu distance calls\n",
            frames, checks, failures, total_calls);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
