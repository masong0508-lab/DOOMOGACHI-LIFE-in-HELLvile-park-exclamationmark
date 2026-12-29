/* The hero's pictures that a fight's start card draws ahead (core/src/portrait.c portrait_fight_ahead), in the real
 * cartridge: which ones they are, that the fight then finds every one of them ready, and that each is the same
 * picture, pixel for pixel, as the one the fight would have drawn itself.
 *
 * test_hero_ahead GAME.gba GAME.nm
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/internal/arm/arm.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RETURN_PC 0x03007b00u
#define STACK RETURN_PC
#define STACK_LOW (STACK - 5632u)
#define GUARD 32u
#define HERO 1000u                      /* DOOMO_PLAYER_ID */
#define RES_BYTES 76u                   /* sizeof(DoomoResident) */
#define BLOCKS 72u                      /* portrait.c PC_BLOCKS, CacheEnt */
enum { ENT_BYTES = 36, ENT_PIX = 4, ENT_KEY = 12, ENT_RID = 28, ENT_KIND = 30, ENT_BUSY = 33 };
enum { KIND_PORTRAIT = 1, FIGHT = 6 /* PORTRAIT_HOLD_FIGHT */, OVL_3D = 1 };
enum { NEUTRAL = 0, HAPPY = 1, ANGRY = 3, SHOCK = 5, FACES = 4 };
enum { FACE_BYTES = 48 * 56, POSE_BYTES = 32 * 48, FIRE = 4, HURT = 6, POSES = 6 };
static const uint32_t poses[POSES] = { 0, 1, 2, 3, FIRE, HURT }, faces[FACES] = { NEUTRAL, ANGRY, HAPPY, SHOCK };

static struct mCore *core;
static const char *nm;
static unsigned failures, pictures, entered_job, entered_pose;
static uint32_t fn_ahead, fn_next, fn_run, fn_hold, fn_face, fn_pose, fn_job, fn_draw, fn_res, fn_sane, fn_preset, fn_premade;
static uint32_t at_ready, at_ent, at_frames, at_base, hero;
static char what[96];

static void quiet_log(struct mLogger *logger, int category, enum mLogLevel level, const char *format, va_list args)
{ (void)logger; (void)category; (void)level; (void)format; (void)args; }

static void check(int ok, const char *msg)
{
    if (ok) return;
    if (failures++ < 20) fprintf(stderr, "hero ahead: %s: %s\n", what, msg);
}

/* a symbol's address; ram: the one in EWRAM (two files have a `frames`) */
static uint32_t symbol(const char *name, int ram)
{
    FILE *f = fopen(nm, "r");
    char line[512], label[256], kind;
    unsigned address;
    if (!f) { perror(nm); exit(2); }
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%x %c %255s", &address, &kind, label) == 3 && !strcmp(label, name) &&
            (address >> 24 == 2) == ram) { fclose(f); return address; }
    fclose(f);
    fprintf(stderr, "missing symbol %s in %s\n", name, nm);
    exit(2);
}

static uint32_t rd8(uint32_t a) { return core->busRead8(core, a); }
static uint32_t rd32(uint32_t a) { return core->busRead32(core, a); }

static void reg_write(const char *name, uint32_t value)
{
    if (!core->writeRegister(core, name, &value)) { fprintf(stderr, "cannot write register %s\n", name); exit(2); }
}

static uint32_t call(uint32_t fn, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    struct ARMCore *cpu = core->cpu;
    unsigned steps, r;
    for (r = 0; r < GUARD; ++r) core->busWrite8(core, STACK_LOW + r, 0xd7);
    reg_write("cpsr", 0xffu);
    reg_write("sp", STACK);
    reg_write("lr", RETURN_PC);
    cpu->gprs[0] = (int32_t)a; cpu->gprs[1] = (int32_t)b; cpu->gprs[2] = (int32_t)c; cpu->gprs[3] = (int32_t)d;
    cpu->halted = 0;
    reg_write("pc", fn);
    for (steps = 0; steps < 4000000u; ++steps) {
        uint32_t pc = (uint32_t)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2u : 4u);
        if (pc == RETURN_PC) break;
        entered_job += pc == fn_job;
        entered_pose += pc == fn_draw;
        core->step(core);
    }
    if (steps == 4000000u || (uint32_t)cpu->gprs[13] != STACK) { fprintf(stderr, "a call did not return\n"); exit(2); }
    for (r = 0; r < GUARD; ++r)
        if (rd8(STACK_LOW + r) != 0xd7) { fprintf(stderr, "stack guard changed\n"); exit(2); }
    return (uint32_t)cpu->gprs[0];
}

static void tick(uint32_t t) { core->busWrite32(core, at_frames, t); }
/* the last frame's work (gba/src/pslice.c): with `BUSY` a frame has no room for a slice that is not forced */
#define BUSY (3u * 280896u - 61000u)
static void frame_work(uint32_t cycles) { core->busWrite32(core, at_base, cycles); }
static void empty_cache(void) { core->busWrite8(core, at_ready, 0); }

static void pixels(uint32_t img, uint8_t *out, unsigned n)
{
    uint32_t pix = rd32(img + ENT_PIX), i;
    for (i = 0; i < n; ++i) out[i] = (uint8_t)rd8(pix + i);
}

/* the picture that the fight draws itself: nothing is cached, so it is drawn whole in the call */
static void pose_now(uint32_t pose, uint32_t weapon, uint8_t *out)
{
    uint32_t img;
    empty_cache();
    entered_pose = 0;
    img = call(fn_pose, HERO, 0, pose, weapon);
    check(img && entered_pose == 1, "the reference pose was not drawn whole");
    if (img) pixels(img, out, POSE_BYTES);
}

/* a tick on which the hero blinks (or not) and their effects, if any, show frame `fx` (portrait.c phase_of); `still`:
 * and nothing else moves, breath and ears; 0 when there is none */
static uint32_t face_tick(uint32_t blink, uint32_t fx, unsigned has_fx, int still)
{
    uint32_t off = ((HERO + 1u) * 53u) & 1023u, t;
    for (t = 4000; t < 40000; ++t)
        if ((((t + off) % 110u) >= 106u) == blink && (!has_fx || ((t >> 4) & 3u) == fx) &&
            (!still || (!(((t + off) >> 5) & 1u) && ((t + off * 3u) % 270u) < 262u))) return t;
    return 0;
}

/* a face's reference: drawn whole outside a fight (no hold), where a face also breathes and twitches: on a tick
 * without either. 0: no such tick */
static int face_now(uint32_t expr, uint32_t blink, uint32_t fx, unsigned has_fx, uint8_t *out)
{
    uint32_t img, t = face_tick(blink, fx, has_fx, 1);
    if (!t) return 0;
    empty_cache();
    call(fn_hold, 0, 0, 0, 0);
    tick(t);
    img = call(fn_face, HERO, expr, 0, 0);
    check(img != 0, "the reference face was not drawn");
    if (img) pixels(img, out, FACE_BYTES);
    call(fn_hold, FIGHT, 0, 0, 0);
    return 1;
}

/* all of the card's idle time; returns the pictures begun */
static unsigned card(uint32_t weapon)
{
    unsigned n;
    entered_job = 0;
    call(fn_ahead, HERO, weapon, 0, 0);
    for (n = 0; n < 2000 && (int32_t)call(fn_next, 0, 0, 0, 0) >= 0; ++n) call(fn_run, 0, 0, 0, 0);
    check(n < 2000, "the list never ends");
    return entered_job;
}

/* (a hero with effect frames has no room for the shocked face: it is drawn when they are hit hard) */
static unsigned face_frames(uint32_t i, unsigned has_fx)
{
    return faces[i] == NEUTRAL ? has_fx ? 4u : 2u : faces[i] == SHOCK && has_fx ? 0 : 1u;
}

/* no picture twice in the cache, and none of it unfinished; returns the hero's */
static unsigned hero_pictures(void)
{
    uint32_t e, f, n = 0;
    for (e = 0; e < BLOCKS; ++e) {
        uint32_t at = at_ent + e * ENT_BYTES;
        if (!rd8(at + ENT_KIND)) continue;
        check(!rd8(at + ENT_BUSY), "a picture was left unfinished");
        n += (rd32(at + ENT_RID) & 0xffffu) == HERO;
        for (f = 0; f < e; ++f) {
            uint32_t o = at_ent + f * ENT_BYTES;
            check(rd8(o + ENT_KIND) != rd8(at + ENT_KIND) || rd32(o + ENT_KEY) != rd32(at + ENT_KEY) ||
                  ((rd32(o + ENT_RID) ^ rd32(at + ENT_RID)) & 0xffffu), "a picture is there twice");
        }
    }
    return n;
}

static void one_hero(uint32_t weapon)
{
    static uint8_t pose_want[POSES][POSE_BYTES], face_want[FACES][4][FACE_BYTES], got[FACE_BYTES];
    uint32_t t = 9000, img, i, e, frame;
    unsigned n, has_fx = 0, all;
    empty_cache();
    frame_work(0);
    call(fn_hold, FIGHT, 0, 0, 0);
    tick(t);
    n = card(weapon);
    for (e = 0; e < BLOCKS; ++e) {
        uint32_t at = at_ent + e * ENT_BYTES;
        if (rd8(at + ENT_KIND) == KIND_PORTRAIT && (rd32(at + ENT_KEY) >> 3 & 3u)) has_fx = 1;
    }
    all = has_fx ? 12 : 11;
    check(n == all && hero_pictures() == all, "not every picture was drawn ahead");
    check(card(weapon) == 0, "a second look at the list drew again");

    /* the fight: every picture is there ... */
    for (i = 0; i < POSES; ++i) {
        entered_job = entered_pose = 0;
        img = call(fn_pose, HERO, 0, poses[i], weapon);
        check(img && !entered_job && !entered_pose, "the fight drew a pose again");
        if (img) pixels(img, pose_want[i], POSE_BYTES);
    }
    for (i = 0; i < FACES; ++i)
        for (frame = 0; frame < face_frames(i, has_fx); ++frame) {
            tick(face_tick(has_fx ? 0 : frame, has_fx ? frame : 0, has_fx, 0));
            entered_job = 0;
            img = call(fn_face, HERO, faces[i], 0, 0);
            check(img && !entered_job, "the fight drew a face again");
            if (img) pixels(img, face_want[i][frame], FACE_BYTES);
        }
    /* ... and it is the one that the fight draws without the card */
    for (i = 0; i < POSES; ++i, ++pictures) {
        pose_now(poses[i], weapon, got);
        if (!memcmp(pose_want[i], got, POSE_BYTES)) continue;
        check(0, "a pose drawn ahead has other pixels");
        fprintf(stderr, "  pose %u\n", (unsigned)poses[i]);
    }
    for (i = 0; i < FACES; ++i)
        for (frame = 0; frame < face_frames(i, has_fx); ++frame) {
            if (!face_now(faces[i], has_fx ? 0 : frame, has_fx ? frame : 0, has_fx, got)) continue;
            ++pictures;
            if (!memcmp(face_want[i][frame], got, FACE_BYTES)) continue;
            check(0, "a face drawn ahead has other pixels");
            fprintf(stderr, "  expression %u, frame %u\n", (unsigned)faces[i], (unsigned)frame);
        }

    /* the card is gone: nothing new is begun */
    empty_cache();
    tick(t);
    call(fn_ahead, HERO, weapon, 0, 0);
    tick(++t);
    check((int32_t)call(fn_next, 0, 0, 0, 0) < 0, "work goes on after the card");
    /* the player leaves the card while the first face is half drawn: the fight finishes that one, in 4 ticks */
    empty_cache();
    tick(t = face_tick(0, 0, has_fx, 1));
    call(fn_ahead, HERO, weapon, 0, 0);
    for (n = 0; n < 6; ++n) { call(fn_next, 0, 0, 0, 0); call(fn_run, 0, 0, 0, 0); }
    entered_job = 0;
    frame_work(BUSY);
    for (i = 0; i <= 4 && !(img = call(fn_face, HERO, NEUTRAL, 0, 0)); ++i) tick(++t);
    check(img != 0, "the face under way did not get a deadline");
    check(entered_job <= 1, "the face under way was thrown away");      /* (1: its own next frame, ahead) */
    if (img) {
        pixels(img, got, FACE_BYTES);
        check(!memcmp(face_want[0][0], got, FACE_BYTES), "the face finished in the fight has other pixels");
    }
    /* ... and a pose that is half drawn is not shown: the fight draws its own */
    empty_cache();
    tick(t);
    call(fn_ahead, HERO, weapon, 0, 0);
    for (n = entered_job = 0; n < 400 && entered_job < 4; ++n) {        /* (the first pose is the fourth picture) */
        call(fn_next, 0, 0, 0, 0);
        if (entered_job < 4) call(fn_run, 0, 0, 0, 0);
    }
    for (n = 0; n < 5; ++n) call(fn_run, 0, 0, 0, 0);
    img = call(fn_pose, HERO, 0, 0, weapon);
    check(img != 0, "a pose half drawn ahead stopped the fight's own");
    if (img) {
        pixels(img, got, POSE_BYTES);
        check(!memcmp(pose_want[0], got, POSE_BYTES), "a pose half drawn ahead was shown");
    }
    card(weapon);
    check(hero_pictures() == all, "a pose half drawn ahead was drawn on beside the fight's own");

    /* a card that comes up while the cache is full of the town's faces, a few slices a tick */
    empty_cache();
    call(fn_hold, 0, 0, 0, 0);
    frame_work(0);
    tick(t);
    for (i = 0; i < 12; ++i) call(fn_face, i * 7u, NEUTRAL, 0, 0);
    call(fn_hold, FIGHT, 0, 0, 0);
    for (e = 0; e < 200; ++e) {
        tick(++t);
        call(fn_ahead, HERO, weapon, 0, 0);
        for (n = 0; n < 5 && (int32_t)call(fn_next, 0, 0, 0, 0) >= 0; ++n) call(fn_run, 0, 0, 0, 0);
        if (e > 4 && !n) break;
    }
    check(e < 90 && hero_pictures() == all, "a full cache kept the hero's pictures out");
}

static void boot(const char *rom)
{
    unsigned i;
    core = mCoreFind(rom);
    if (!core || !core->init(core)) { fprintf(stderr, "cannot initialize %s\n", rom); exit(2); }
    mCoreInitConfig(core, NULL);
    mCoreConfigSetDefaultIntValue(&core->config, "skipBios", 1);
    mCoreConfigSetDefaultValue(&core->config, "idleOptimization", "ignore");
    mCoreLoadConfig(core);
    core->setVideoBuffer(core, calloc(240 * 160, sizeof(color_t)), 240);
    if (!mCoreLoadFile(core, rom)) { fprintf(stderr, "cannot load %s\n", rom); exit(2); }
    core->reset(core);
    for (i = 0; i < 90; ++i) core->runFrame(core);
    core->busWrite16(core, 0x04000208, 0);              /* no interrupts, timers, DMA: only the calls run */
    for (i = 0; i < 4; ++i) {
        core->busWrite16(core, 0x040000ba + i * 12, 0);
        core->busWrite16(core, 0x04000102 + i * 4, 0);
    }
}

int main(int argc, char **argv)
{
    static const unsigned premade[] = { 0, 17, 72, 137, 249, 311, 499, 640, 818, 999 };
    struct mLogger logger = { .log = quiet_log };
    uint32_t src, i, n = 0;
    if (argc != 3) { fprintf(stderr, "usage: test_hero_ahead GAME.gba GAME.nm\n"); return 2; }
    mLogSetDefaultLogger(&logger);
    nm = argv[2];
    fn_ahead = symbol("portrait_fight_ahead", 0);
    fn_next = symbol("portrait_idle_next", 0);
    fn_run = symbol("portrait_idle_run", 0);
    fn_hold = symbol("portrait_hold", 0);
    fn_face = symbol("portrait_image", 0);
    fn_pose = symbol("fighter_image", 0);
    fn_job = symbol("job_begin", 0);
    fn_draw = symbol("render_fighter_ctx", 0);
    fn_res = symbol("town_res", 0);
    fn_sane = symbol("resident_sanitize", 0);
    fn_preset = symbol("hero_preset", 0);
    fn_premade = symbol("town_premade_record", 0);
    at_ready = symbol("cache_ready", 1);
    at_ent = symbol("ent", 1);
    at_frames = symbol("frames", 1);
    at_base = symbol("base_last", 1);
    if (symbol("__iwram_bss_end", 0) > STACK_LOW) { fprintf(stderr, "insufficient test stack\n"); return 2; }
    boot(argv[1]);
    call(symbol("iwram_ovl_use", 0), OVL_3D, 0, 0, 0);          /* as in a fight */
    hero = call(fn_res, HERO, 0, 0, 0);
    if (hero >> 24 != 2) { fprintf(stderr, "no hero record\n"); return 2; }
    for (i = 1; i <= 5; ++i) {                                  /* Sunny, Marvin and the co-op heroes */
        src = call(fn_preset, i, 0, 0, 0);
        if (!src) { fprintf(stderr, "no hero preset %u\n", (unsigned)i); return 2; }
        for (n = 0; n < RES_BYTES; ++n) core->busWrite8(core, hero + n, (uint8_t)rd8(src + n));
        call(fn_sane, hero, 0, 0, 0);
        snprintf(what, sizeof what, "hero preset %u", (unsigned)i);
        one_hero(i * 3u);
    }
    for (i = 0; i < sizeof premade / sizeof *premade; ++i) {    /* any resident can be the hero (the creator) */
        call(fn_premade, premade[i], hero, 0, 0);
        call(fn_sane, hero, 0, 0, 0);
        snprintf(what, sizeof what, "resident %u", premade[i]);
        one_hero(i);
    }
    if (failures) { fprintf(stderr, "hero ahead: %u failures\n", failures); return 1; }
    printf("hero ahead: 15 heroes, %u pictures drawn on the card are those of the fight, pixel for pixel\n", pictures);
    return 0;
}
