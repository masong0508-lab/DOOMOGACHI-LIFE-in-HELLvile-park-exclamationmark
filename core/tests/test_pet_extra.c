/* test_pet_extra.c - what the pet does on one console only (core/src/pet_extra.inc).
 * The host builds all four; the hooks below stand in for the consoles' parts. Set
 * PET_EXTRA_SHOTS to a directory to keep the pictures. */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/plat_ext.h"
#include <stdlib.h>

extern int pet_extra_kind, pet_peek_view;
enum { KIND_NONE, KIND_NAP, KIND_SNIFF, KIND_CLOCK, KIND_PEEK };

static int naps, nap_works, sniffs, vmu, clock_works;
static int card_n;
static const char *card[4];
static PlatClock clk;
int plat_pocket_nap(void) { naps++; return nap_works; }
int plat_card_sniff(char (*names)[21], int cap)
{
    int i;
    sniffs++;
    for (i = 0; i < card_n && i < cap; i++) { memset(names[i], 0, 21); memcpy(names[i], card[i], strlen(card[i])); }
    return card_n;
}
int plat_wall_clock(PlatClock *out) { if (clock_works) *out = clk; return clock_works; }
int plat_lcd48(const uint8_t *bits) { (void)bits; return vmu; }

static void frame(uint32_t b) { plat_begin_frame(); doomo_frame(b); plat_end_frame(); }
static void idle(int n) { while (n-- > 0) frame(0); }
static void press(uint32_t b) { frame(b); frame(0); }

static void shot(const char *name)
{
    const char *dir = getenv("PET_EXTRA_SHOTS");
    char path[256];
    if (!dir) return;
    snprintf(path, sizeof(path), "%s/%s_%d.png", dir, name, nat_w);
    CHECK(nat_png_write(path, nat_fb, nat_w, nat_h, 2));
}

/* A hatched, awake, contented pet on its own screen, at the GBA's or the consoles' size. */
static void open_pet(int kind, int w)
{
    NatOptions o;
    memset(&o, 0, sizeof(o));
    o.w = w; o.h = w == 240 ? 160 : 240; o.seed = 1; o.quiet = 1; o.save_dir = test_tmp_dir;
    nat_init(&o);
    doomo_init();
    town_new(TOWN_FREEPLAY, 1234, TOWN_POP_EMPTY);
    pet_new("Mochi");
    doomo_town.pet.stage = PET_STAGE_CHILD;
    doomo_town.pet.form = PET_FORM(PET_LINE_CUTE, PET_STAGE_CHILD);
    doomo_town.pet.hunger = doomo_town.pet.joy = 2;
    doomo_town.pet.asleep = 0;
    doomo_town.pet.stage_timer = 5000;                  /* it does not grow up mid-test */
    doomo_town.minute = 12 * 60;
    pet_extra_kind = kind;
    scene_set(&SCENE_PET, 0);
    idle(4);
}

static void done(void) { pet_extra_kind = 0; test_reset(); }

TEST(pet_extra_nap_sleeps_and_dreams)
{
    int w;
    for (w = 240; w <= 320; w += 80) {
        DoomoPet before;
        naps = 0; nap_works = 1;
        open_pet(KIND_NAP, w);
        shot("nap_main");
        before = doomo_town.pet;
        press(BTN_L); idle(4); shot("nap_ask");
        CHECK_EQ(naps, 0);
        press(BTN_B); idle(2);
        CHECK(scene_top() == &SCENE_PET);
        press(BTN_L); idle(2); press(BTN_A);
        idle(60);
        CHECK_EQ(naps, 1);
        shot("nap_dream");
        idle(220);                                      /* back on the main screen by itself */
        press(BTN_L); idle(2); press(BTN_B); idle(2);
        CHECK_EQ(naps, 1);
        nap_works = 0;                                  /* a busy tick: it asks again, then gives up */
        press(BTN_L); idle(2); press(BTN_A); idle(50);
        CHECK(naps > 2);
        nap_works = 1; idle(2); nap_works = 0;
        CHECK(naps > 3); idle(210);
        press(BTN_L); idle(2); press(BTN_A); idle(100);
        naps = 0; idle(40);
        CHECK_EQ(naps, 0);
        CHECK_EQ(doomo_town.pet.form, before.form);
        press(BTN_B); idle(2);
        CHECK(scene_top() != &SCENE_PET);
    }
    done();
}

TEST(pet_extra_sniffs_the_card)
{
    sniffs = 0;
    card[0] = "BASLUS-DOOMO0"; card[1] = "BASLUS-00594SAVE\x01"; card[2] = "BASLUS-HOOFA"; card[3] = "X";
    card_n = 4;
    open_pet(KIND_SNIFF, 320);
    shot("sniff_main");
    press(BTN_L); idle(10); shot("sniff_wait");
    CHECK_EQ(sniffs, 0);
    idle(40);
    CHECK_EQ(sniffs, 1);
    shot("sniff_0");
    press(BTN_RIGHT); idle(25); shot("sniff_1");
    press(BTN_RIGHT); idle(2); shot("sniff_2");
    press(BTN_RIGHT); idle(2); press(BTN_RIGHT); idle(2);        /* round again */
    press(BTN_LEFT); idle(2); shot("sniff_3");
    press(BTN_A); idle(5); shot("sniff_best");
    press(BTN_B); idle(2);
    CHECK(scene_top() == &SCENE_PET);
    card_n = -1;                                        /* no card */
    press(BTN_L); idle(60); shot("sniff_empty");
    press(BTN_RIGHT); press(BTN_A); idle(2);
    press(BTN_START); idle(2);
    CHECK(scene_top() != &SCENE_PET);
    done();
}

TEST(pet_extra_tells_the_time)
{
    clock_works = 0;
    open_pet(KIND_CLOCK, 320);
    press(BTN_L); idle(2);                              /* no clock: L does nothing */
    press(BTN_SELECT); idle(20); press(BTN_B); idle(2);
    clock_works = 1;
    clk = (PlatClock){ 2026, 12, 25, 9, 41, 8 };
    idle(40);
    shot("clock_main");
    press(BTN_L); idle(20); shot("clock_day");
    clk = (PlatClock){ 2026, 11, 3, 23, 59, 58 };
    idle(20); shot("clock_night");
    press(BTN_A); idle(2);
    nat_sample_calls = 0;
    idle(60);
    CHECK_EQ(nat_sample_calls, 0);
    clk = (PlatClock){ 2026, 11, 4, 0, 0, 1 };
    idle(110); shot("clock_hour");
    CHECK(nat_sample_calls > 0);
    nat_sample_calls = 0;
    idle(120);                                          /* once an hour */
    CHECK_EQ(nat_sample_calls, 0);
    press(BTN_B); idle(2); press(BTN_B); idle(2);
    CHECK(scene_top() != &SCENE_PET);
    done();
}

TEST(pet_extra_peek_needs_the_vmu_and_pays_like_play)
{
    int round, joy;
    vmu = 0;
    open_pet(KIND_PEEK, 320);
    press(BTN_L); idle(80);
    CHECK_EQ(pet_peek_view, 0);                         /* no VMU: no game */
    vmu = 1;
    idle(40);
    shot("peek_main");
    joy = doomo_town.pet.joy;
    press(BTN_L);
    for (round = 0; round < 5; round++) {
        int cup = pet_peek_view - 1, t;
        CHECK(cup >= 0 && cup < 3);
        if (!round) { idle(12); shot("peek_hide"); }
        for (t = 0; t < 400 && pet_peek_view != 4; t++) frame(0);
        CHECK_EQ(pet_peek_view, 4);
        if (!round) { idle(8); shot("peek_swap"); }
        idle(16 * 9);                                   /* every swap is over */
        if (!round) shot("peek_pick");
        press(BTN_LEFT); press(BTN_LEFT);
        /* the test cannot see the cup either: lift the left one */
        press(BTN_A);
        CHECK_EQ(pet_peek_view, 0);
        if (!round) { idle(6); shot("peek_show"); }
        for (t = 0; t < 60 && !pet_peek_view && round < 4; t++) frame(0);
    }
    idle(60); shot("peek_end");
    CHECK(doomo_town.pet.joy == joy || doomo_town.pet.joy == joy + 1);
    idle(100);
    press(BTN_L); idle(5);
    CHECK(pet_peek_view > 0);
    press(BTN_START); idle(2);                          /* leaving takes the pet off the VMU's cups */
    CHECK_EQ(pet_peek_view, 0);
    CHECK(scene_top() != &SCENE_PET);
    vmu = 0;
    done();
}

TEST(pet_extra_is_off_on_other_builds)
{
    vmu = clock_works = nap_works = 1;
    naps = sniffs = 0;
    open_pet(KIND_NONE, 320);
    press(BTN_L); idle(120);
    CHECK_EQ(naps, 0);
    CHECK_EQ(sniffs, 0);
    CHECK_EQ(pet_peek_view, 0);
    vmu = clock_works = nap_works = 0;
    done();
}
