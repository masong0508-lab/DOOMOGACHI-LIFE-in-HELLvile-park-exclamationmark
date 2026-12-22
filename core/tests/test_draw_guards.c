/* test_draw_guards.c - the overworld's sprite list cannot flicker or overflow (docs: status/SPRITES.md,
 * "Flicker and overflow guards").
 *
 * The original game's crowded towns are replayed (plaza by day and night, the invaded map, the
 * chapter 4 park) with the player standing in the crowd and then walking and running through it.
 * After every drawn frame the billboard list the platforms draw (ow_bb) is checked:
 *   - headroom: the list never comes within OW_BB_HEADROOM of OW_BB_MAX, so nothing is ever dropped
 *     (the list's peak per scene is printed);
 *   - continuity: a resident or a prop that stays well inside the picture is in the list on every
 *     frame; one that is missing for one or two frames and back is a blink (the mark of a cap or a
 *     cull that churns near its limit);
 * The full list policy (a full list keeps actors and drops the farthest scenery) is tested at the end.
 */
#include "test.h"
#include "../src/overworld_int.h"
#include "doomo/playas.h"
#include "native.h"
#include <stdio.h>
#include <stdlib.h>

#define OW_BB_HEADROOM 16              /* free entries every replayed frame must keep */
#define GUARD_FRAMES   420

static void tick(uint32_t buttons)
{
    plat_begin_frame();
    doomo_frame(buttons);
    plat_end_frame();
}

static uint32_t walk_buttons(int t)
{
    if (t < 160) return 0;                              /* stand in the crowd */
    switch ((t - 160) / 26) {
    case 0: return BTN_DOWN;
    case 1: return BTN_LEFT;
    case 2: return BTN_UP;
    case 3: return BTN_RIGHT;
    case 4: return BTN_B | BTN_RIGHT;
    case 5: return BTN_B | BTN_UP;
    case 6: return BTN_B | BTN_LEFT;
    case 7: return BTN_B | BTN_DOWN;
    default: return (t & 32) ? BTN_LEFT : BTN_RIGHT;
    }
}

/* well inside the picture: the feet point at least a margin from every edge */
static int inside_view(int32_t x, int32_t y)
{
    int32_t hw = (int32_t)(plat_screen_w() / 2 - 24) * 4 * OWQ;
    int32_t up = (int32_t)(plat_screen_h() / 2 - 40) * 4 * OWQ, down = (int32_t)(plat_screen_h() / 2 - 8) * 4 * OWQ;
    return x > ow.camx - hw && x < ow.camx + hw && y > ow.camy - up && y < ow.camy + down;
}

static int has_bb_near(int32_t x, int32_t y)
{
    int i;
    fix16 fx = (fix16)(x * (FIX_ONE / OWQ)), fy = (fix16)(y * (FIX_ONE / OWQ));
    for (i = 0; i < ow_bb_count; i++) {
        fix16 dx = ow_bb[i].x - fx, dy = ow_bb[i].y - fy;
        if (dx >= -2 * FIX_ONE && dx <= 2 * FIX_ONE && dy >= -FIX_ONE && dy <= 9 * FIX_ONE) return 1;
    }
    return 0;
}

typedef struct { uint8_t seen[GUARD_FRAMES]; uint8_t in[GUARD_FRAMES]; } Track;

/* present (in view) -> absent (in view) for 1..2 frames -> present: a blink */
static int blinks(const Track *t, int frames, int *at)
{
    int f;
    for (f = 1; f + 1 < frames; f++) {
        int k;
        if (!t->in[f - 1] || !t->seen[f - 1] || t->seen[f]) continue;
        for (k = 1; k <= 2 && f + k < frames; k++) {
            if (!t->in[f + k - 1]) break;
            if (t->seen[f + k] && t->in[f + k]) { *at = f; return 1; }
        }
    }
    return 0;
}

static Track npc_track[OW_NPC_MAX], prop_track[OW_PROP_MAX];

static int replay(int arg, int *peak, int *checked)
{
    int i, t, fails = 0;
    test_reset();
    portrait_cache_reset();
    doomo_town.seed = 4242;
    nat_set_entropy(4242);
    scene_set(&SCENE_STORY, arg);
    for (i = 0; i < 400 && scene_top() != &SCENE_STORY; i++) tick(i & 1 ? BTN_A : 0);
    for (i = 0; i < 40; i++) tick(0);
    if (scene_top() != &SCENE_STORY) return -1;
    memset(npc_track, 0, sizeof npc_track);
    memset(prop_track, 0, sizeof prop_track);
    *peak = 0;
    *checked = 0;
    for (t = 0; t < GUARD_FRAMES; t++) {
        tick(walk_buttons(t));
        if (scene_top() != &SCENE_STORY || story_talking()) {
            /* a dialogue (a resident stopped the player): no comparison across it */
            memset(npc_track, 0, sizeof npc_track);
            memset(prop_track, 0, sizeof prop_track);
            while (story_talking() && t < GUARD_FRAMES) { tick(t & 1 ? BTN_A : 0); t++; }
            if (scene_top() != &SCENE_STORY) break;
            continue;
        }
        if (ow_bb_count > *peak) *peak = ow_bb_count;
        if (ow_bb_count > OW_BB_MAX - OW_BB_HEADROOM) {
            if (!fails++) fprintf(stderr, "draw_guards: scene %d frame %d: %d billboards, headroom under %d\n",
                                  arg, t, ow_bb_count, OW_BB_HEADROOM);
        }
        for (i = 0; i < ow_npc_count && i < OW_NPC_MAX; i++) {
            const OwNpc *n = &ow_npcs[i];
            npc_track[i].in[t] = (uint8_t)(n->kind == NK_RESIDENT && n->id != playas_avatar() &&
                                           town_res(n->id) && inside_view(n->x, n->y));
            npc_track[i].seen[t] = (uint8_t)has_bb_near(n->x, n->y);
        }
        for (i = 0; i < ow_prop_count && i < OW_PROP_MAX; i++) {
            const OwProp *p = &ow_props[i];
            int32_t x = (int32_t)p->x * OWQ, y = (int32_t)p->y * OWQ + 8 * OWQ;
            prop_track[i].in[t] = (uint8_t)(p->spr && inside_view(x, y));
            prop_track[i].seen[t] = (uint8_t)has_bb_near(x, y);
        }
        (*checked)++;
    }
    for (i = 0; i < OW_NPC_MAX; i++) {
        int at;
        if (blinks(&npc_track[i], GUARD_FRAMES, &at)) {
            if (!fails++ || fails < 4)
                fprintf(stderr, "draw_guards: scene %d: resident %d left the list at frame %d and came back\n",
                        arg, i, at);
        }
    }
    for (i = 0; i < OW_PROP_MAX; i++) {
        int at, f, steady = 1;
        if (blinks(&prop_track[i], GUARD_FRAMES, &at)) {
            if (!fails++ || fails < 4)
                fprintf(stderr, "draw_guards: scene %d: prop %d left the list at frame %d and came back\n",
                        arg, i, at);
        }
        /* a prop well inside a still view is drawn on every frame */
        for (f = 0; f < 160; f++)
            if (prop_track[i].in[f] && !prop_track[i].seen[f]) steady = 0;
        if (!steady) {
            if (!fails++ || fails < 4)
                fprintf(stderr, "draw_guards: scene %d: prop %d in view but not drawn\n", arg, i);
        }
    }
    return fails;
}

TEST(draw_guards_overworld_crowds)
{
    static const int scenes[] = { 101, 201, 119, 155, 255 };
    size_t s;
    for (s = 0; s < sizeof scenes / sizeof scenes[0]; s++) {
        int peak, checked, fails;
        fails = replay(scenes[s], &peak, &checked);
        CHECK_MSG(fails >= 0, "scene %d did not open", scenes[s]);
        CHECK_MSG(fails == 0, "scene %d: %d sprite list faults (see stderr)", scenes[s], fails);
        CHECK_MSG(checked > GUARD_FRAMES / 2, "scene %d: only %d frames checked", scenes[s], checked);
        if (getenv("DRAW_GUARDS_VERBOSE"))
            fprintf(stderr, "draw_guards: scene %d: peak %d of %d billboards over %d frames\n",
                    scenes[s], peak, OW_BB_MAX, checked);
    }
}

/* A full list: an actor or nearer scenery replaces the scenery farthest from the camera, whatever
 * the order the entries came in; farther scenery is turned away; every case counts. */
TEST(draw_guards_full_list_drops_farthest_scenery)
{
    const DoomoImage *img = sprite_image(SPR_PET, 0);
    int i, far_at = 37;
    uint16_t before;
    CHECK(img != NULL);
    ow_bb_focus(1000 * OWQ, 1000 * OWQ);
    ow_bb_count = 0;
    for (i = 0; i < OW_BB_MAX; ++i) {
        int32_t off = i == far_at ? 400 : i % 50;          /* one far prop in the middle of the list */
        ow_add_billboard((1000 + off) * OWQ, 1000 * OWQ, 0, img, 0, 0);
    }
    CHECK_EQ(ow_bb_count, OW_BB_MAX);
    before = ow_bb_overflows;
    /* scenery farther than the farthest entry: turned away */
    ow_add_billboard(1500 * OWQ, 1000 * OWQ, 0, img, 0, 0);
    CHECK_EQ(ow_bb_count, OW_BB_MAX);
    CHECK_EQ(ow_bb_overflows, (uint16_t)(before + 1));
    for (i = 0; i < OW_BB_MAX; ++i) CHECK(ow_bb[i].x != INT2FIX(1500));
    /* scenery right by the camera: the far prop (entry 37) makes room, the order of the rest stays */
    ow_add_billboard(1001 * OWQ, 1000 * OWQ, 0, img, 0, 0);
    CHECK_EQ(ow_bb_count, OW_BB_MAX);
    CHECK_EQ(ow_bb[OW_BB_MAX - 1].x, INT2FIX(1001));
    for (i = 0; i < OW_BB_MAX; ++i) CHECK(ow_bb[i].x != INT2FIX(1400));
    CHECK_EQ(ow_bb[far_at].x, INT2FIX(1000 + (far_at + 1) % 50));
    /* an actor far away still gets in (the farthest scenery, now 49 units out, makes room) */
    ow_add_billboard(1600 * OWQ, 1000 * OWQ, 0, img, BB_KEEP_VISIBLE, 0);
    CHECK_EQ(ow_bb[OW_BB_MAX - 1].x, INT2FIX(1600));
    CHECK_EQ(ow_bb[OW_BB_MAX - 1].flags & BB_KEEP_VISIBLE, BB_KEEP_VISIBLE);
    CHECK_EQ(ow_bb_overflows, (uint16_t)(before + 3));
    ow_bb_count = 0;
    ow_bb_focus(0, 0);
}

/* The blink finder itself: present, gone one or two frames, back (in view all along) is a blink;
 * leaving the view, or three frames away, is not. */
TEST(draw_guards_blink_finder)
{
    static Track t;
    int at = -1, f;
    memset(&t, 0, sizeof t);
    for (f = 0; f < 40; f++) { t.in[f] = 1; t.seen[f] = 1; }
    CHECK(!blinks(&t, 40, &at));
    t.seen[20] = 0;
    CHECK(blinks(&t, 40, &at));
    CHECK_EQ(at, 20);
    t.seen[21] = 0;
    CHECK(blinks(&t, 40, &at));
    t.seen[22] = 0;
    CHECK(!blinks(&t, 40, &at));
    for (f = 20; f < 23; f++) { t.seen[f] = 1; }
    t.seen[30] = 0;
    t.in[30] = 0;          /* left the view: not a blink */
    CHECK(!blinks(&t, 40, &at));
}
