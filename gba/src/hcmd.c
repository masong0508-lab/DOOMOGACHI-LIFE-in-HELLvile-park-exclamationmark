/* hcmd.c - commands the test harness posts in the mailbox (owner: gba).
 *
 * gba/harness writes gba_mailbox.arg, then .cmd; the game ROM runs the
 * command at the top of its loop (between two logic ticks), stores the
 * result and the cycles it took, and clears .cmd. This drives the core's
 * save / load from harness scripts (save N, load N, expect-save N), like
 * the native runner and the PS1 harness do, and builds test towns:
 *   GBA_HC_TOWN_FILL seed  a free-play island of fully random custom
 *                          citizens + relationships: the codec's worst case
 *                          (GBA-500: 500 + 1024, ~31 KB; it was 1000 + 2048,
 *                          ~58 KB); seed | 0x80000000: a typical story island
 *                          (the premade citizens, lived in)
 *   GBA_HC_TOWN_CRC        CRC-32 of everything a save stores
 * and the story / house runner commands (SPEC R20, hcmd.h):
 *   GBA_HC_SEED seed       doomo_town.seed = seed, doomo_rng reseeded and
 *                          plat_entropy() pinned to seed from now on (the
 *                          next town_new() is reproducible, as on native)
 *   GBA_HC_FLAG f          story_flag(f)
 *   GBA_HC_TEXT_ARM        name = needle (<= 19 chars): plat_text calls are
 *                          searched for it from now on
 *   GBA_HC_TEXT_HIT        1 once the needle was drawn (disarms on a hit)
 *   GBA_HC_STORY_FP        story_fingerprint()
 * and the house renderer's (H2, room_int.h):
 *   GBA_HC_ROOM_PARITY a   FNV-1a of the parity room frame (view a & 3,
 *                          night a & 0x10, path a >> 8); must equal the
 *                          room_ref golden (core/tests/golden/room_ref.txt)
 *   GBA_HC_ROOM_TEST m     SCENE_HOME draws test layout m (ROOM_TEST_*)
 * and the overworld sprite blit's (G2, owtest.c):
 *   GBA_HC_OW_SPRITE_TEST set << 16 | n
 *                          n random sprites (random set `set`) drawn by
 *                          ow_sprite and by the G1 baseline's per-pixel blit
 *                          must leave the same back buffer; logs the count
 *                          of mismatches
 * and the options' (SP8):
 *   GBA_HC_OPT id << 8 | v opt_set(id, v) -> opt_get(id) (the harness's
 *                          "opt", e.g. Combat detail: scripts/view3d.txt)
 * and the tick hold of the harness's "sync on" (G1, gba_harness_hold).
 */
#include "gba_plat.h"
#include "hcmd.h"
#include "room_int.h"
#include "doomo/doomo.h"
#include "doomo/plat_ext.h"
#include "doomo/look_fields.h"
#include "doomo/look_pool.h"

/* (CL4) the harness's test flags (gba_plat.h GbaMailbox.test_flags): the
 * first-time tip cards stay off in scripted runs unless a script asks */
uint32_t plat_test_flags(void) { return gba_mailbox.test_flags; }
#include "doomo/story_vm.h"

/* 28 B of .bss (H2 budget <= 64 B) */
uint8_t  gba_entropy_pinned;
uint32_t gba_entropy_pin;
uint8_t  gba_text_armed;
static uint8_t text_hit;
static char text_needle[sizeof(gba_mailbox.name)];

void gba_text_probe(const char *s)
{
    const char *a, *b;
    for (; *s; s++) {
        for (a = s, b = text_needle; *b && *a == *b; a++, b++) {}
        if (!*b) { text_hit = 1; gba_text_armed = 0; return; }
    }
}

static void mailbox_name(char *nm)
{
    int i;
    for (i = 0; i < (int)sizeof(gba_mailbox.name) - 1 && gba_mailbox.name[i]; i++)
        nm[i] = gba_mailbox.name[i];
    nm[i] = 0;
}

static void town_fill(uint32_t seed)
{
    DoomoRng r;
    int i;
    if (seed & 0x80000000u) {
        town_new(TOWN_STORY, seed & 0xFFFFu, TOWN_POP_PREMADE);
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {        /* GBA-500: the ids in town */
            DoomoResident *t = TOWN_RES(i);
            if (t->status == RES_EMPTY) continue;
            t->stat[STAT_HAPPY] = (uint8_t)(i % 101);
            t->stat[STAT_ENERGY] = (uint8_t)((i * 7) % 101);
            t->mood = (uint8_t)(i % MOOD_COUNT);
        }
        doomo_town.day = 40;
        resident_sanitize(&doomo_town.player);
        rel_normalize();
        return;
    }
    town_new(TOWN_FREEPLAY, seed, TOWN_POP_EMPTY);
    rng_seed(&r, seed);
    doomo_town.money = rng_next(&r);
    doomo_town.day = (uint32_t)rng_range(&r, 5000);
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        DoomoCitizen c;
        size_t k;
        /* Fully random v1 bytes, then res_pack (clamps + sanitizes): the same
         * worst case as the native test (core/tests/test_save.c). Saves still
         * use the 96 B v1 wire image, so only what v1 can carry may be random:
         * randomising the 76 B DoomoResident directly also fills the gene bits
         * v1 has no field for (look_seed ..), which a save/load cannot bring
         * back, so town_crc() of the loaded town would never match. */
        for (k = 0; k < sizeof(c); k++) ((uint8_t *)&c)[k] = (uint8_t)rng_next(&r);
        c.status = RES_ALIVE;
        if (town_bind(i) < 0) continue;        /* GBA-500: the first 250 ids of each district */
        res_pack(&c, TOWN_RES(i));
    }
    while (doomo_town.edge_count < DOOMO_LIVE_EDGES) {
        DoomoEdge *e = rel_get_or_add(rng_range(&r, 1001), rng_range(&r, 1001));
        if (e) { e->value = (int8_t)rng_between(&r, -100, 100); e->kind = (uint8_t)rng_range(&r, 9); }
    }
    resident_sanitize(&doomo_town.player);
    rel_normalize();
    /* CR5: the worst case includes a full look pool (10 deep choices for as many citizens as fit),
     * saved in the creator's chunk and checked by town_crc */
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        uint8_t run[2 * DF_POOL_N];
        int k;
        if (TOWN_RES(i)->status == RES_EMPTY) continue;    /* GBA-500: the citizens in town */
        for (k = 0; k < DF_POOL_N; k++) { run[2 * k] = (uint8_t)(DF_POOL_FIRST + k); run[2 * k + 1] = (uint8_t)(1 + rng_range(&r, 3)); }
        if (!look_pool_put(i, RUN_DEEP, run, (int)sizeof(run))) break;
    }
}

static uint32_t crc_more(uint32_t crc, const void *p, uint32_t n)
{
    /* chain: CRC of (previous CRC bytes ++ data) */
    uint8_t tmp[4];
    uint32_t c = save_crc32((const uint8_t *)p, n);
    tmp[0] = (uint8_t)crc; tmp[1] = (uint8_t)(crc >> 8);
    tmp[2] = (uint8_t)(crc >> 16); tmp[3] = (uint8_t)(crc >> 24);
    return save_crc32(tmp, 4) ^ c;
}

static uint32_t town_crc(void)
{
    const DoomoTown *t = &doomo_town;
    uint32_t c = 0;
    {   /* GBA-500: by id, so the slot order of the records does not matter */
        int i;
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) c = crc_more(c, TOWN_RES(i), sizeof(DoomoResident));
    }
    c = crc_more(c, &t->player, sizeof(t->player));
    c = crc_more(c, t->edges, t->edge_count * sizeof(DoomoEdge));
    c = crc_more(c, t->graves, t->grave_count * sizeof(DoomoGrave));
    c = crc_more(c, &t->money, sizeof(t->money));
    c = crc_more(c, &t->day, sizeof(t->day));
    c = crc_more(c, t->items, sizeof(t->items));
    c = crc_more(c, t->weapons, sizeof(t->weapons));
    c = crc_more(c, &t->pet, sizeof(t->pet));
    c = crc_more(c, &t->story, sizeof(t->story));
    c = crc_more(c, t->opt, sizeof(t->opt));
    c = crc_more(c, t->unlocks, sizeof(t->unlocks));
    c = crc_more(c, t->progress, sizeof(t->progress));
    {                                                    /* CR5: the look pool, run by run */
        int id, len;
        for (id = 0; id < 1024; id++) {
            const uint8_t *run = look_pool_find(id, RUN_DEEP, &len);
            if (run) { c = crc_more(c, &id, sizeof(id)); c = crc_more(c, run, (uint32_t)len); }
        }
    }
    return c;
}

/* G1: "sync on" scripts hold the loop at an exact tick boundary (before
 * the pad is read) and post their commands there; the harness releases
 * the hold by moving hold_at to the next stop */
void gba_harness_hold(void)
{
    if (gba_mailbox.hold_at == gba_frames || gba_mailbox.cmd) gba_flip_settle();
    while (gba_mailbox.hold_at == gba_frames) {
        if (gba_mailbox.cmd) gba_harness_cmd();
    }
}

void gba_harness_cmd(void)
{
    uint32_t cmd = gba_mailbox.cmd, arg = gba_mailbox.arg, r = 0, c0 = gba_cycles();
    switch (cmd) {
    case GBA_HC_SAVE:
        r = (uint32_t)save_game((int)arg);
        gba_logf("hcmd: save %u -> %u (%u bytes) %s", arg, r, save_last_size(), save_last_error());
        break;
    case GBA_HC_LOAD:
        r = (uint32_t)load_game((int)arg);
        /* GBA-500: how many live here now, and how many an old save's load sent away */
        gba_logf("hcmd: load %u -> %u (%d residents, %d moved away) %s", arg, r, town_count(-1),
                 save_moved_away(), save_last_error());
        break;
    case GBA_HC_EXISTS:
        r = (uint32_t)save_exists((int)arg);
        break;
    case GBA_HC_VERIFY:
        r = (uint32_t)save_verify((int)arg);
        break;
    case GBA_HC_TOWN_FILL:
        town_fill(arg);
        r = 1;
        break;
    case GBA_HC_SCENE:
    case GBA_HC_PUSH: {
        /* scene NAME [ARG] / push NAME [ARG], like the native runner's */
        char nm[sizeof(gba_mailbox.name)];
        const DoomoScene *s;
        mailbox_name(nm);
        s = scene_by_name(nm);
        if (s) {
            if (cmd == GBA_HC_SCENE) scene_set(s, (int)arg);
            else scene_push(s, (int)arg);
            r = 1;
        } else {
            gba_logf("hcmd: unknown scene %s", nm);
        }
        break; }
    case GBA_HC_TOWN_CRC:
        r = town_crc();
        gba_logf("hcmd: town crc %x", r);
        break;
    case GBA_HC_SEED:
        doomo_town.seed = arg;
        rng_seed(&doomo_rng, arg);
        gba_entropy_pin = arg;
        gba_entropy_pinned = 1;
        r = 1;
        gba_logf("hcmd: seed %u", arg);
        break;
    case GBA_HC_FLAG:
        r = (uint32_t)story_flag((int)arg);
        break;
    case GBA_HC_WELCOME_HOME:
        unlock_grant_quiet(UL_STORY_CH1_DONE);
        r = 1;
        break;
    case GBA_HC_TEXT_ARM:
        mailbox_name(text_needle);
        text_hit = 0;
        gba_text_armed = text_needle[0] != 0;
        r = gba_text_armed;
        break;
    case GBA_HC_TEXT_HIT:
        r = text_hit;
        if (r) { text_hit = 0; gba_text_armed = 0; }
        break;
    case GBA_HC_STORY_FP:
        r = story_fingerprint();
        gba_logf("hcmd: story-fp %x", r);
        break;
    /* --- H2: the house renderer (room.c) --- */
    case GBA_HC_ROOM_PARITY:
        r = room_hc_parity(arg);
        break;
    case GBA_HC_ROOM_TEST:
        room_hc_test(arg);
        r = 1;
        break;
    /* --- end H2 --- */
    case GBA_HC_OW_SPRITE_TEST:            /* G2: owtest.c */
        r = ow_sprite_selftest(arg);
        break;
    case GBA_HC_OPT:                       /* SP8: harness "opt ID VALUE" */
        opt_set((int)((arg >> 8) & 0xFF), (int)(arg & 0xFF));
        r = (uint32_t)opt_get((int)((arg >> 8) & 0xFF));
        gba_logf("hcmd: opt %u = %u", (unsigned)((arg >> 8) & 0xFF), (unsigned)r);
        break;
    case GBA_HC_BREACH_VIEW: {
        int x = arg & 255, y = (arg >> 8) & 255, degrees = arg >> 16;
        if (scene_top() != &SCENE_BREACH || degrees >= 360 ||
            x >= doomo_map.w || y >= doomo_map.h || map_cell(&doomo_map, x, y)->wall) break;
        doomo_player.x = INT2FIX(x * DOOMO_CELL_UNITS + DOOMO_CELL_UNITS / 2);
        doomo_player.y = INT2FIX(y * DOOMO_CELL_UNITS + DOOMO_CELL_UNITS / 2);
        doomo_player.z = INT2FIX(map_floor_z(&doomo_map, x, y));
        doomo_player.vz = 0;
        doomo_player.angle = (int16_t)(degrees * 4096 / 360);
        doomo_player.pitch = 0;
        r = 1;
        break;
    }
    default:
        break;
    }
    gba_mailbox.cycles = gba_cycles() - c0;
    gba_mailbox.result = r;
    gba_mailbox.cmd = 0;
    gba_pacing_reset();
}
