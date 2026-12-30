/* Exact update traces before the local crowd-input reuse in overworld_npc.c.
 * The golden includes every NPC field after each of 1,200 updates on each
 * real map. It detects changed movement, facing, timers, emotes and RNG order;
 * this is not a check of only the final screenshot or the visible citizens.
 * Goldens were recorded at 6603069, before the optimization. */
#include "test.h"
#include "../src/overworld_int.h"

static uint32_t trace_bytes(uint32_t h, const void *data, size_t size)
{
    const uint8_t *p = data;
    while (size--) { h ^= *p++; h *= 16777619u; }
    return h;
}

static void tick_frame(uint32_t buttons)
{
    plat_begin_frame();
    doomo_frame(buttons);
    plat_end_frame();
}

TEST(ow_npc_cached_inputs_refresh_on_the_next_update)
{
    int i;
    ow_scratch_claim();
    ow_npc_count = 3;
    ow.map = MAPID_HAHALAND;
    ow.px = ow.py = 1000 * OWQ;
    for (i = 0; i < ow_npc_count; i++) {
        OwNpc *n = &ow_npcs[i];
        DoomoResident *r = test_res(i);
        CHECK(r != NULL);
        r->status = RES_ALIVE;
        r->mood = MOOD_OK;
        memset(n, 0, sizeof(*n));
        n->id = (int16_t)i;
        n->state = NS_TALK;
        n->timer = 8;
        n->flags = NPCF_FIXED;
    }
    CHECK(!story_talking());
    ownpc_update();
    for (i = 0; i < ow_npc_count; i++) CHECK_EQ(ow_npcs[i].timer, 7);
    ui_say(-1, "The conversation holds the whole crowd's timers.");
    CHECK(story_talking());
    ownpc_update();
    for (i = 0; i < ow_npc_count; i++) CHECK_EQ(ow_npcs[i].timer, 7);
    scene_pop();
    CHECK(!story_talking());
    ownpc_update();
    for (i = 0; i < ow_npc_count; i++) {
        CHECK_EQ(ow_npcs[i].timer, 6);
        ow_npcs[i].state = NS_IDLE;
    }
    doomo_town.minute = 12 * 60;
    ownpc_update();
    for (i = 0; i < ow_npc_count; i++) CHECK_EQ(ow_npcs[i].emote, EMO_NONE);
    doomo_town.minute = 21 * 60;
    ownpc_update();
    for (i = 0; i < ow_npc_count; i++) CHECK_EQ(ow_npcs[i].emote, EMO_ZZZ);
    doomo_town.minute = 6 * 60;
    ownpc_update();
    for (i = 0; i < ow_npc_count; i++) CHECK_EQ(ow_npcs[i].emote, EMO_NONE);
    ow_npc_count = 0;
}

TEST(ow_npc_demon_wave_all_phases)
{
    static const uint32_t extra_times[] = { 1000003u, 0x80000400u, 0xfffffc00u };
    OwNpc *n;
    int phase, t;
    ow_scratch_claim();
    ow_npc_count = 1;
    n = &ow_npcs[0];
    memset(n, 0, sizeof(*n));
    n->kind = NK_DEMON;
    n->hx = 64 * OWQ;
    n->hy = 96 * OWQ;
    for (phase = 0; phase < 256; phase++) {
        n->phase = (uint8_t)phase;
        for (t = 0; t < 223; t++) {
            int32_t x, y;
            ow.t = t < 220 ? (uint32_t)t : extra_times[t - 220];
            /* Independent unchanged animation API, using the original
             * remainder expressions. Includes jumps and negative int times. */
            x = n->hx + ui_wave((int)ow.t + phase * 3, 70 + phase % 30, 10) * OWQ;
            y = n->hy + ui_wave((int)ow.t + phase * 5, 90 + phase % 20, 6) * OWQ;
            ownpc_update();
            CHECK_EQ(n->x, x);
            CHECK_EQ(n->y, y);
            CHECK_EQ(n->dir, ((ow.t + phase) / 60) & 1 ? 1 : 2);
        }
    }
    ow_npc_count = 0;
}

TEST(ow_npc_draw_clock_tracks_world)
{
    OwNpc n;
    memset(&n, 0, sizeof n);
    ow.t = 123;
    CHECK_EQ(ownpc_clock(&n), 123);
    n.sflags = BCLK_DOUBLE;
    CHECK_EQ(ownpc_clock(&n), 246);
    n.sflags = BCLK_FROZEN;
    CHECK_EQ(ownpc_clock(&n), 0);
    n.sflags = BCLK_STILL;
    CHECK_EQ(ownpc_clock(&n), 0);
    n.sflags = 0;
    ow.t++;
    CHECK_EQ(ownpc_clock(&n), 124);
}

TEST(ow_npc_rejected_emote_does_not_resize_body)
{
    OwNpc *n;
    DoomoResident *r;
    test_reset();
    map_load(MAPID_HAHALAND);
    ow_scratch_claim();
    ow.visit = 1;   /* no secret markers */
    ow.t = 120;
    ow_npc_count = 1;
    n = &ow_npcs[0];
    memset(n, 0, sizeof *n);
    n->id = 0;
    n->x = n->y = 16 * OW_CELL;
    n->emote = EMO_BANG;
    n->emote_t = 59;
    r = test_res(n->id);
    CHECK(r != NULL);
    r->status = RES_ALIVE;

    /* Only the resident fits. A failed emote append must leave its scale. */
    ow_bb_count = OW_BB_MAX - 1;
    bodyspr_batch_begin();
    ownpc_add_billboards(0, 0, 64 * OW_CELL, 64 * OW_CELL);
    bodyspr_batch_end();
    CHECK_EQ(ow_bb_count, OW_BB_MAX);
    CHECK_EQ(ow_bb[OW_BB_MAX - 1].scale, 256);

    /* An invalid emote has no image and must not resize a body either. */
    n->emote = 255;
    ow_bb_count = 0;
    bodyspr_batch_begin();
    ownpc_add_billboards(0, 0, 64 * OW_CELL, 64 * OW_CELL);
    bodyspr_batch_end();
    CHECK_EQ(ow_bb_count, 1);
    CHECK_EQ(ow_bb[0].scale, 256);

    /* With room for a valid bubble, only its own scale follows the tween. */
    n->emote = EMO_BANG;
    ow_bb_count = 0;
    bodyspr_batch_begin();
    ownpc_add_billboards(0, 0, 64 * OW_CELL, 64 * OW_CELL);
    bodyspr_batch_end();
    CHECK_EQ(ow_bb_count, 2);
    CHECK_EQ(ow_bb[0].scale, 256);
    CHECK_EQ(ow_bb[1].scale, tw_tab(&TW_POP_BUBBLE, 0));
    ow_npc_count = ow_bb_count = 0;
    ow.visit = 0;
}

TEST(ow_stride_phase_does_not_jump_at_speed_switches)
{
    unsigned elapsed = 0;
    uint16_t phase = 0;
    int i;
    for (i = 0; i < 20000; ++i) {
        int moving = i % 79 != 0;
        int running = (i / 7) & 1;
        elapsed = moving ? elapsed + (running ? 5u : 3u) : 0;
        phase = ow_stride_step(phase, moving, running);
        CHECK_EQ(phase, elapsed % 60u);
        CHECK_EQ(ow_stride_frame(phase), (elapsed / 15u) & 3u);
    }
}

TEST(ow_billboard_negative_fractional_position)
{
    const DoomoImage *img = sprite_image(SPR_PET, 0);
    int i;
    CHECK(img != NULL);
    ow_bb_count = 0;
    for (i = -31; i <= 31; ++i)
        ow_add_billboard(i, -i, 0, img, 0, 0);
    CHECK_EQ(ow_bb_count, 63);
    for (i = -31; i <= 31; ++i) {
        CHECK_EQ(ow_bb[i + 31].x, (int32_t)i * 4096);
        CHECK_EQ(ow_bb[i + 31].y, (int32_t)-i * 4096);
    }
    ow_bb_count = 0;
}

TEST(ow_full_billboard_list_prioritizes_actors)
{
    const DoomoImage *img = sprite_image(SPR_PET, 0);
    int i;
    CHECK(img != NULL);
    ow_bb_focus(0, 0);
    ow_bb_count = 0;
    for (i = 0; i < OW_BB_MAX; ++i)
        ow_add_billboard(i * OWQ, OWQ, 0, img, i == OW_BB_MAX - 1 ? BB_KEEP_VISIBLE : 0, 0);
    CHECK_EQ(ow_bb_count, OW_BB_MAX);
    ow_add_billboard(500 * OWQ, OWQ, 0, img, 0, 0);
    CHECK_EQ(ow_bb[OW_BB_MAX - 1].x, INT2FIX(OW_BB_MAX - 1));
    ow_add_billboard(500 * OWQ, OWQ, 0, img, BB_KEEP_VISIBLE, 0);
    CHECK_EQ(ow_bb_count, OW_BB_MAX);
    CHECK_EQ(ow_bb[OW_BB_MAX - 1].x, INT2FIX(500));
    CHECK_EQ(ow_bb[OW_BB_MAX - 2].x, INT2FIX(OW_BB_MAX - 1));
    for (i = 0; i < OW_BB_MAX - 2; ++i)
        CHECK_EQ(ow_bb[i].x, INT2FIX(i));
    ow_bb_count = 0;
}

TEST(ow_npc_update_exact_trace)
{
    static const int beats[] = { BEAT_C1_FRIENDS, BEAT_C3_NESTS, BEAT_C4_FESTIVAL };
    /* Taken again when the cast of a beat changes (SP4: fewer people ask, more walk about), with ownpc_update()
     * itself unchanged; before SP4: dad7c676 f741a769 9855337d. */
    static const uint32_t goldens[] = { 0x9da1df48u, 0xcdbef30eu, 0x06598cbdu };
    static const int minutes[] = { 12 * 60, 22 * 60, 5 * 60 + 59, 6 * 60, 21 * 60 };
    int route;
    for (route = 0; route < 3; route++) {
        uint32_t hash = 2166136261u;
        int i, t, moved = 0, turned = 0, demons = 0;
        OwNpc before[OW_NPC_MAX];
        test_reset();
        portrait_cache_reset();
        scene_set(&SCENE_STORY, STORY_ARG_DEBUG_BEAT + beats[route]);
        for (i = 0; i < 400 && scene_top() != &SCENE_STORY; i++) tick_frame(i & 1 ? BTN_A : 0);
        for (i = 0; i < 10; i++) tick_frame(0);
        CHECK(scene_top() == &SCENE_STORY);
        CHECK(!story_talking());
        CHECK(ow_npc_count > 4 && ow_npc_count <= OW_NPC_MAX);
        for (i = 0; i < ow_npc_count; i++) demons += ow_npcs[i].kind == NK_DEMON;
        if (route == 1) CHECK_EQ(demons, 12);
        for (t = 0; t < 1200; t++) {
            /* Local time and nearby-player direction change while the map,
             * residents and natural wander RNG stay live. Do not run the sim
             * or renderer: the trace isolates this update's result. */
            ow.t = (uint32_t)(route * 10000 + t);
            doomo_town.minute = (uint16_t)minutes[t / 240];
            ow.px = ow_npcs[0].hx + ((t % 400) - 200) * OWQ;
            ow.py = ow_npcs[0].hy + (((t + 100) % 400) - 200) * OWQ;
            for (i = 0; i < ow_npc_count; i++) {
                OwNpc *n = &ow_npcs[i];
                DoomoResident *r;
                if (n->kind == NK_DEMON) {
                    n->phase = (uint8_t)(i * 19 + t / 4); /* all byte phases */
                    continue;
                }
                r = town_res(n->id);
                CHECK(r != NULL);
                r->status = (uint8_t)((i + t / 200) % 5 == 0 ? RES_POSSESSED : RES_ALIVE);
                r->mood = (uint8_t)((i + t / 150) % MOOD_COUNT);
                if ((t + i * 11) % 137 == 0) {
                    n->emote_t = 68;
                    n->emote_f = EMO_BANG;
                    n->sflags = (uint8_t)(i & 1 ? BCLK_STILL : NSF_SCRIPTED);
                } else if ((t + i * 11) % 137 == 17) n->sflags = 0;
                if ((t + i * 7) % 90 == 0) { n->state = NS_TALK; n->timer = 3; }
            }
            memcpy(before, ow_npcs, (size_t)ow_npc_count * sizeof(*before));
            ownpc_update();
            for (i = 0; i < ow_npc_count; i++) {
                moved += before[i].x != ow_npcs[i].x || before[i].y != ow_npcs[i].y;
                turned += before[i].dir != ow_npcs[i].dir;
            }
            hash = trace_bytes(hash, ow_npcs, (size_t)ow_npc_count * sizeof(*ow_npcs));
        }
        CHECK(moved > 100);
        CHECK(turned > 30);
        printf("NPC trace route %d: %d actors, %d demons, %d moves, %d turns, %08x\n",
               route, ow_npc_count, demons, moved, turned, (unsigned)hash);
        /* The saved roster/ambient choice differs in the 500-slot build.
         * Its causal checks above still run; these byte goldens use 1,000. */
        if (!DOOMO_RES_SLOTS && hash != goldens[route])
            test_fail(__FILE__, __LINE__, "NPC update bytes differ from the preoptimization trace");
    }
}
