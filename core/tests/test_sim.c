/* test_sim.c - the life simulation (owner: life).
 *
 * 60 simulated days with all 1000 premade citizens: invariants (stats in
 * range, edges valid, possession bounded), that social life actually
 * happens (friendships, crushes, couples, news), determinism with a
 * seeded RNG, the per-tick cost budget, care reactions, possession and
 * lay-to-rest gating.
 */
#include <time.h>
#include "test.h"
#include "doomo/family.h"
#include "../src/sim_int.h"  /* world-AI read-only social venue predictor */

static void fast_clock(void)
{
    opt_set(OPT_DAY_LENGTH, 4);          /* 15 minutes per day           */
    opt_set(OPT_SIM_SPEED, 3);           /* turbo                        */
}

/* Run the sim until `days` more game days have passed. */
static void run_days(int days)
{
    uint32_t end = doomo_town.day + (uint32_t)days;
    while (doomo_town.day < end) sim_tick();
}

static int check_invariants(char *why, int cap)
{
    int i, s;
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        const DoomoResident *r = TOWN_RES(i);
        if (r->status > RES_GHOST) { snprintf(why, cap, "res %d bad status %d", i, r->status); return 0; }
        if (r->status == RES_EMPTY) continue;
        for (s = 0; s < STAT_COUNT; s++)
            if (r->stat[s] > 100) { snprintf(why, cap, "res %d stat %d = %d", i, s, r->stat[s]); return 0; }
        if (r->mood >= MOOD_COUNT) { snprintf(why, cap, "res %d mood %d", i, r->mood); return 0; }
        if (r->activity >= ACT_COUNT) { snprintf(why, cap, "res %d act %d", i, r->activity); return 0; }
        if (r->status == RES_POSSESSED && r->stat[STAT_CORRUPTION] != 100) {
            snprintf(why, cap, "res %d possessed at corruption %d", i, r->stat[STAT_CORRUPTION]);
            return 0;
        }
    }
    if (doomo_town.edge_count > DOOMO_LIVE_EDGES) { snprintf(why, cap, "edge_count %d", doomo_town.edge_count); return 0; }
    for (i = 0; i < doomo_town.edge_count; i++) {
        const DoomoEdge *e = &doomo_town.edges[i];
        if (e->a >= e->b || e->b > DOOMO_PLAYER_ID) { snprintf(why, cap, "edge %d ids %d,%d", i, e->a, e->b); return 0; }
        if ((e->kind & REL_KIND_MASK) >= REL_KIND_COUNT) { snprintf(why, cap, "edge %d kind", i); return 0; }
        if (e->value < -100 || e->value > 100) { snprintf(why, cap, "edge %d value", i); return 0; }
        if (i > 0) {
            const DoomoEdge *p = &doomo_town.edges[i - 1];
            if (((uint32_t)p->a << 16 | p->b) >= ((uint32_t)e->a << 16 | e->b)) {
                snprintf(why, cap, "edges unsorted at %d", i); return 0;
            }
        }
    }
    for (i = 0; i < sim_problem_count(); i++) {
        const DoomoProblem *p = sim_problem(i);
        if (!p || p->kind <= PROB_NONE || p->kind >= PROB_COUNT || p->resident >= DOOMO_MAX_RESIDENTS) {
            snprintf(why, cap, "problem %d bad", i); return 0;
        }
    }
    for (i = 0; i < sim_news_count(); i++)
        if (strlen(sim_news(i)) >= NEWS_LEN || !sim_news(i)[0]) { snprintf(why, cap, "news %d", i); return 0; }
    return 1;
}

static int count_kind(int kind)
{
    int i, n = 0;
    for (i = 0; i < doomo_town.edge_count; i++)
        if ((doomo_town.edges[i].kind & REL_KIND_MASK) == kind) n++;
    return n;
}

TEST(sim_sixty_days_premade)
{
    char why[160];
    int day, friends0, married0, dating0, maxposs = 0;
    uint32_t prog_days0;
    clock_t t0;
    const DoomoSimStats *st;
    town_new(TOWN_FREEPLAY, 4242, TOWN_POP_PREMADE);
    fast_clock();
    sim_init();
    sim_seed(777);
    friends0 = count_kind(REL_FRIEND) + count_kind(REL_BEST_FRIEND);
    married0 = count_kind(REL_MARRIED);
    dating0 = count_kind(REL_DATING);
    prog_days0 = progress_get(PROG_DAYS_LIVED);
    t0 = clock();
    for (day = 0; day < 60; day++) {
        run_days(1);
        CHECK_MSG(check_invariants(why, sizeof(why)), "day %d: %s", day, why);
        if (sim_possessed_count() > maxposs) maxposs = sim_possessed_count();
        CHECK_MSG(sim_possessed_count() <= sim_possession_cap(),
                  "day %d: %d possessed > cap %d", day, sim_possessed_count(), sim_possession_cap());
        CHECK_EQ(sim_possessed_count(), town_count(RES_POSSESSED));
    }
    st = sim_stats();
    {
        int hist[11] = { 0 }, i, hap = 0, n = 0, act[ACT_COUNT] = { 0 }, avg[STAT_COUNT] = { 0 }, k;
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
            const DoomoResident *r = TOWN_RES(i);
            if (r->status != RES_ALIVE) continue;
            hist[r->stat[STAT_CORRUPTION] / 10]++;
            hap += r->stat[STAT_HAPPY]; n++;
            act[r->activity]++;
            for (k = 0; k < STAT_COUNT; k++) avg[k] += r->stat[k];
        }
        printf("    avg stats:");
        for (k = 0; k < STAT_COUNT; k++) printf(" %d", n ? avg[k] / n : 0);
        printf("\n");
        printf("    corruption histogram:");
        for (i = 0; i < 11; i++) printf(" %d", hist[i]);
        printf("  avg happy %d  acts:", n ? hap / n : 0);
        for (i = 0; i < ACT_COUNT; i++) printf(" %d", act[i]);
        printf("\n");
    }
    printf("    60 days in %.2fs: chats %u meetings %u forgotten %u args %u crushes %u confess %u dates %u rej %u "
           "proposals %u weddings %u breakups %u babies %u possessions %u nightmares %u "
           "auto-exorcisms %u news %u problems %u\n",
           (double)(clock() - t0) / CLOCKS_PER_SEC,
           st->chats, st->meetings, st->forgotten, st->arguments, st->crushes, st->confessions, st->dates, st->rejections,
           st->proposals, st->marriages, st->breakups, st->babies, st->possessions,
           st->nightmares, st->exorcisms_auto, st->news, st->problems);
    printf("    edges %d (friends %d->%d, dating %d->%d, married %d->%d, rivals %d, nemeses %d, exes %d)"
           " possessed now %d max %d cap %d, residents %d, max ops/tick %u\n",
           doomo_town.edge_count, friends0, count_kind(REL_FRIEND) + count_kind(REL_BEST_FRIEND),
           dating0, count_kind(REL_DATING), married0, count_kind(REL_MARRIED),
           count_kind(REL_RIVAL), count_kind(REL_NEMESIS), count_kind(REL_EX),
           sim_possessed_count(), maxposs, sim_possession_cap(), town_count(-1), sim_max_tick_ops());
    CHECK_EQ(progress_get(PROG_DAYS_LIVED) - prog_days0, 60);
    CHECK(st->meetings > 100);
    CHECK(st->crushes > 5);
    CHECK(st->dates > 2);
    CHECK(st->news > 50);
    CHECK(st->problems > 20);
    CHECK(progress_get(PROG_FRIENDSHIPS) > 10);
    CHECK(sim_news_count() == NEWS_MAX);
    CHECK(sim_max_tick_ops() <= SIM_BATCH * 2 + SIM_EDGE_BATCH * 2);
}

/* FNV-1a over everything the sim changes (residents, edges, clock). */
static uint32_t town_hash(void)
{
    uint32_t h = 2166136261u;
    const uint8_t *p;
    size_t i, n;
    p = (const uint8_t *)doomo_town.res;
    n = sizeof(doomo_town.res);
    for (i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    p = (const uint8_t *)doomo_town.edges;
    n = (size_t)doomo_town.edge_count * sizeof(DoomoEdge);
    for (i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    h = (h ^ doomo_town.day) * 16777619u;
    h = (h ^ doomo_town.minute) * 16777619u;
    return h;
}

static uint32_t run_seeded(uint32_t seed, int days)
{
    town_new(TOWN_FREEPLAY, 2024, TOWN_POP_PREMADE);
    fast_clock();
    sim_init();
    sim_seed(seed);
    run_days(days);
    return town_hash() ^ (uint32_t)sim_news_count() ^ (uint32_t)sim_problem_count() * 31u;
}

TEST(sim_deterministic_with_seed)
{
    uint32_t a = run_seeded(55, 4), b = run_seeded(55, 4), c = run_seeded(56, 4);
    CHECK_EQ_U(a, b);
    CHECK(a != c);
}

TEST(sim_clock_follows_options)
{
    int i;
    town_new(TOWN_FREEPLAY, 1, TOWN_POP_EMPTY);
    sim_init();
    doomo_town.minute = 600;
    /* 1 hour per day at normal speed: one game minute every 75 ticks */
    opt_set(OPT_DAY_LENGTH, 2);
    opt_set(OPT_SIM_SPEED, 1);
    for (i = 0; i < 750; i++) sim_tick();
    CHECK_EQ(doomo_town.minute, 610);
    /* turbo, 15 minute days: 16x faster */
    opt_set(OPT_DAY_LENGTH, 4);
    opt_set(OPT_SIM_SPEED, 3);
    for (i = 0; i < 750; i++) sim_tick();
    CHECK(doomo_town.minute >= 610 + 158 && doomo_town.minute <= 610 + 161);
    /* fast-forward over midnight */
    doomo_town.minute = 1430;
    i = (int)doomo_town.day;
    sim_advance_minutes(20);
    CHECK_EQ(doomo_town.minute, 10);
    CHECK_EQ(doomo_town.day, (uint32_t)i + 1);
    CHECK(town_is_night());
    {
        int m, d;
        doomo_town.day = 0;
        sim_date(&m, &d);
        CHECK_EQ(m, 3);                              /* April */
        CHECK_EQ(d, 1);
        doomo_town.day = 28 * 9 + 4;
        sim_date(&m, &d);
        CHECK_EQ(m, 0);
        CHECK_EQ(d, 5);
    }
}

/* Changing clock settings must preserve partial minutes and the resident
 * scheduling cursor. Check both directions and all twenty settings. */
TEST(sim_clock_switch_preserves_fraction)
{
    static const uint16_t scale[] = { 1, 12, 24, 48, 96 };
    uint32_t elapsed = 0;
    int i, d, s;
    town_new(TOWN_FREEPLAY, 314, TOWN_POP_EMPTY);
    sim_init();
    doomo_town.minute = 600;
    opt_set(OPT_DAY_LENGTH, 0);
    opt_set(OPT_SIM_SPEED, 1);
    for (i = 0; i < 900; i++) sim_tick();
    elapsed = 3600u;
    CHECK_EQ(doomo_town.minute, 600);
    opt_set(OPT_DAY_LENGTH, 4);
    opt_set(OPT_SIM_SPEED, 3);
    for (i = 0; i < 3; i++) {
        sim_tick();
        elapsed += 1536u;
        CHECK_EQ(doomo_town.minute, 600 + elapsed / 7200u);
        CHECK_EQ_U(sim_s.cursor, (elapsed * SIM_PASS_NUM / 21600u) % DOOMO_LIVE_RESIDENTS);
    }
    CHECK_EQ(doomo_town.minute, 601);
    opt_set(OPT_DAY_LENGTH, 0);
    opt_set(OPT_SIM_SPEED, 1);
    for (i = 0; i < 1547; i++) sim_tick();
    elapsed += 1547u * 4u;
    CHECK_EQ(doomo_town.minute, 601);
    sim_tick();
    elapsed += 4u;
    CHECK_EQ(doomo_town.minute, 602);
    for (s = 0; s < 4; s++) {
        for (d = 4; d >= 0; d--) {
            opt_set(OPT_DAY_LENGTH, d);
            opt_set(OPT_SIM_SPEED, s);
            for (i = 0; i < 17 + d * 7 + s; i++) {
                sim_tick();
                elapsed += (uint32_t)scale[d] * (2u << s);
                CHECK_EQ(doomo_town.minute, 600 + elapsed / 7200u);
                CHECK_EQ_U(sim_s.cursor, (elapsed * SIM_PASS_NUM / 21600u) % DOOMO_LIVE_RESIDENTS);
            }
        }
    }
}

TEST(sim_empty_island_ticks)
{
    int i;
    town_new(TOWN_FREEPLAY, 77, TOWN_POP_EMPTY);
    fast_clock();
    sim_init();
    for (i = 0; i < 3000; i++) sim_tick();
    run_days(1);
    CHECK_EQ(town_count(-1), 0);
    CHECK_EQ(sim_possessed_count(), 0);
    CHECK(sim_news_count() > 0);                     /* the ticker still chats */
}

TEST(sim_random_island_ten_days)
{
    char why[160];
    town_new(TOWN_FREEPLAY, 31337, TOWN_POP_RANDOM);
    fast_clock();
    sim_init();
    run_days(10);
    CHECK_MSG(check_invariants(why, sizeof(why)), "%s", why);
    CHECK(sim_stats()->chats > 1000);
    CHECK(sim_possessed_count() <= sim_possession_cap());
}

TEST(sim_possession_rate_off_means_none)
{
    town_new(TOWN_FREEPLAY, 4242, TOWN_POP_PREMADE);
    fast_clock();
    opt_set(OPT_POSSESSION_RATE, 0);
    sim_init();
    run_days(10);
    CHECK_EQ(sim_possession_cap(), 0);
    CHECK_EQ(town_count(RES_POSSESSED), 0);
    CHECK_EQ(sim_stats()->possessions, 0);
    /* story chapter 1 is possession-free too */
    town_new(TOWN_STORY, 4242, TOWN_POP_PREMADE);
    doomo_town.story.chapter = 1;
    opt_set(OPT_POSSESSION_RATE, 3);
    sim_init();
    run_days(5);
    CHECK_EQ(town_count(RES_POSSESSED), 0);
}

TEST(sim_care_reactions_depend_on_taste)
{
    DoomoResident *r;
    const char *s;
    char fav[96], hate[96];
    int fav_item, hate_item, h0;
    town_new(TOWN_FREEPLAY, 9, TOWN_POP_PREMADE);
    sim_init();
    r = town_res(10);
    RES_SET_LIKE_FOOD(r, 0);                                /* Cupcakes */
    RES_SET_HATE_FOOD(r, 6);                                /* Hell Peppers */
    fav_item = ITEM_CUPCAKE;
    hate_item = ITEM_HELL_PEPPERS;
    r->stat[STAT_HUNGER] = 40;
    r->stat[STAT_HAPPY] = 50;
    inv_add(fav_item, 2);
    inv_add(hate_item, 1);
    s = sim_feed(10, fav_item);
    snprintf(fav, sizeof(fav), "%s", s);
    CHECK(strstr(fav, "Cupcake") != NULL);
    CHECK_EQ(r->mood, MOOD_ECSTATIC);
    CHECK(r->stat[STAT_HAPPY] >= 80);
    h0 = r->stat[STAT_HAPPY];
    r->stat[STAT_HUNGER] = 40;
    s = sim_feed(10, hate_item);
    snprintf(hate, sizeof(hate), "%s", s);
    CHECK(strcmp(fav, hate) != 0);
    CHECK(r->stat[STAT_HAPPY] < h0);
    CHECK_EQ(inv_count(hate_item), 0);
    s = sim_feed(10, hate_item);                     /* none left */
    CHECK(strstr(s, "don't have") != NULL);
    s = sim_feed(10, ITEM_SOAP);
    CHECK(strstr(s, "can't eat") != NULL);
    CHECK(progress_get(PROG_MEALS_SERVED) >= 2);
    /* everything answers with something sensible */
    CHECK(sim_clean(10)[0]);
    CHECK(sim_play(10)[0]);
    CHECK(sim_talk(10)[0]);
    CHECK(sim_comfort(10)[0]);
    inv_add(ITEM_MEDICINE, 1);
    CHECK(sim_heal(10, ITEM_MEDICINE)[0]);
    inv_add(ITEM_FLOWERS, 1);
    CHECK(sim_gift(10, ITEM_FLOWERS)[0]);
    CHECK(progress_get(PROG_GIFTS_GIVEN) >= 1);
    CHECK(r->level > 0);
    /* the dead don't eat */
    town_res(11)->status = RES_DEAD;
    CHECK(strstr(sim_feed(11, ITEM_CUPCAKE), "silence") != NULL);
    /* the possessed answer with the demon's voice */
    sim_corrupt(12, 100);
    CHECK(sim_talk(12)[0] == '"' || sim_talk(12)[0] == '*');
}

/* The compact presence filter may have cross-ID false positives,
 * but must never hide a real pending problem after insertion, removal
 * or replacement. No relationship or save semantics change. */
TEST(sim_problem_presence_filter_never_loses_a_thought_bubble)
{
    int a = 32, b = 63, c = 33, old;
    town_new(TOWN_FREEPLAY, 307, TOWN_POP_PREMADE);
    sim_init();
    town_res(a)->status = RES_ALIVE;
    town_res(b)->status = RES_ALIVE;
    town_res(c)->status = RES_ALIVE;
    sim_problem_drop_for(a);
    sim_problem_drop_for(b);
    sim_problem_drop_for(c);
    CHECK_EQ(sim_problem_for(c), -1);
    CHECK(sim_problem_raise(a, PROB_BORED, -1, 0) >= 0);
    CHECK(sim_problem_raise(b, PROB_HUNGRY, -1, 0) >= 0);
    CHECK(sim_problem_for(a) >= 0);
    CHECK(sim_problem_for(b) >= 0);
    CHECK_EQ(sim_problem_for(c), -1); /* shares a 32-resident group */
    old = sim_problem_for(a);
    CHECK(old >= 0);
    sim_problem_remove(old);             /* compacts and rebuilds the filter */
    CHECK_EQ(sim_problem_for(a), -1);
    CHECK(sim_problem_for(b) >= 0);
    CHECK(sim_problem_raise(a, PROB_DIRTY, -1, 0) >= 0);
    CHECK(sim_problem_for(a) >= 0);
    sim_problem_drop_for(a);
    sim_problem_drop_for(b);
    CHECK_EQ(sim_problem_for(a), -1);
    CHECK_EQ(sim_problem_for(b), -1);
}

TEST(sim_problems_resolve_and_pay)
{
    int idx;
    uint32_t money;
    DoomoResident *r;
    char buf[64];
    town_new(TOWN_FREEPLAY, 9, TOWN_POP_PREMADE);
    sim_init();
    r = town_res(20);
    r->stat[STAT_HUNGER] = 10;
    idx = sim_problem_raise(20, PROB_HUNGRY, -1, 0);
    CHECK(idx >= 0);
    CHECK_EQ(sim_problem_for(20), idx);
    CHECK(strstr(sim_problem_text(idx, buf, sizeof(buf)), "starving") != NULL);
    CHECK(sim_problem_raise(20, PROB_DIRTY, -1, 0) < 0);   /* one at a time */
    money = doomo_town.money;
    sim_problem_resolve(idx);
    CHECK(r->stat[STAT_HUNGER] >= 50);
    CHECK(doomo_town.money > money);
    CHECK(sim_problem_for(20) < 0);
    /* wanting an item you don't own stays open */
    idx = sim_problem_raise(21, PROB_WANTS_ITEM, -1, ITEM_VIDEO_GAME);
    sim_problem_resolve(idx);
    CHECK(sim_problem_for(21) >= 0);
    inv_add(ITEM_VIDEO_GAME, 1);
    sim_problem_resolve(sim_problem_for(21));
    CHECK(sim_problem_for(21) < 0);
    CHECK_EQ(inv_count(ITEM_VIDEO_GAME), 0);
    /* a fight the player patches up */
    rel_adjust(22, 23, -40);
    idx = sim_problem_raise(22, PROB_FIGHT, 23, 0);
    sim_problem_resolve(idx);
    CHECK(rel_value(22, 23) > -40);
    /* problems expire with a small sting */
    idx = sim_problem_raise(24, PROB_BORED, -1, 0);
    CHECK(idx >= 0);
    sim_advance_minutes(721);
    CHECK(sim_problem_for(24) < 0 || sim_problem(sim_problem_for(24))->kind != PROB_BORED);
}

TEST(sim_romance_rules)
{
    DoomoResident *a, *b;
    town_new(TOWN_FREEPLAY, 1, TOWN_POP_RANDOM);
    sim_init();
    a = town_res(1);
    b = town_res(2);
    a->status = b->status = RES_ALIVE;
    resident_set_romance(a, ROMANCE_ANY);
    RES_SET_PRONOUN(b, PRONOUN_SHE);
    CHECK(sim_romance_ok(1, 2));
    resident_set_romance(a, ROMANCE_HE);
    CHECK(!sim_romance_ok(1, 2));
    RES_SET_PRONOUN(b, PRONOUN_HE);
    CHECK(sim_romance_ok(1, 2));
    resident_set_romance(a, ROMANCE_THEY);
    RES_SET_PRONOUN(b, PRONOUN_XE);
    CHECK(sim_romance_ok(1, 2));
    resident_set_romance(a, ROMANCE_NONE);
    CHECK(!sim_romance_ok(1, 2));
    resident_set_romance(a, ROMANCE_ANY);
    rel_set_kind(1, 2, REL_FAMILY);
    CHECK(!sim_romance_ok(1, 2));                    /* never family */
    /* kids never, teens only with teens (premade traits) */
    town_new(TOWN_FREEPLAY, 1, TOWN_POP_PREMADE);
    sim_init();
    {
        int kid = -1, adult = -1, i;
        for (i = 0; i < DOOMO_DISTRICT_SIZE && (kid < 0 || adult < 0); i++) {
            int t = roster_traits(i);
            if ((t & ROSTER_T_KID) && kid < 0) kid = i;
            if (!(t & (ROSTER_T_KID | ROSTER_T_TEEN)) && adult < 0 && RES_ROMANCE(town_res(i)) == ROMANCE_ANY) adult = i;
        }
        if (kid >= 0 && adult >= 0) {
            CHECK(!sim_romance_ok(adult, kid));
            CHECK(!sim_romance_ok(kid, adult));
        }
    }
}

TEST(sim_confession_dating_wedding)
{
    DoomoResident *a, *b;
    int ok = 0, tries;
    town_new(TOWN_FREEPLAY, 3, TOWN_POP_RANDOM);
    sim_init();
    a = town_res(30);
    b = town_res(31);
    rel_remove_all(30);
    rel_remove_all(31);
    sim_init();
    resident_set_romance(a, ROMANCE_ANY);
    resident_set_romance(b, ROMANCE_ANY);
    rel_adjust(30, 31, 90);
    rel_set_crush(31, 30, 1);
    for (tries = 0; tries < 20 && !ok; tries++) ok = sim_confess(30, 31, 40);
    CHECK(ok);
    CHECK_EQ(rel_kind(30, 31), REL_DATING);
    CHECK_EQ(sim_partner_of(30), 31);
    CHECK_EQ(sim_partner_of(31), 30);
    CHECK(sim_stats()->dates >= 1);
    rel_adjust(30, 31, 100);
    for (tries = 0, ok = 0; tries < 20 && !ok && rel_kind(30, 31) == REL_DATING; tries++)
        ok = sim_propose(30, 31, 40);
    CHECK(ok);
    CHECK_EQ(rel_kind(30, 31), REL_MARRIED);
    CHECK(progress_get(PROG_MARRIAGES) >= 1);
    CHECK(unlock_has(341));                          /* Heart Eyes */
    /* and a breakup makes exes */
    sim_breakup(30, 31, 0);
    CHECK_EQ(rel_kind(30, 31), REL_EX);
    CHECK_EQ(sim_partner_of(30), -1);
    /* player advice: discouraging a crush ends it */
    rel_adjust(32, 33, 60);
    rel_set_crush(32, 33, 1);
    sim_advise_confess(32, 33, 0);
    CHECK(!rel_has_crush(32, 33));
}

TEST(sim_babies_blend_their_parents)
{
    int baby, i;
    DoomoResident *a, *b, *k;
    town_new(TOWN_FREEPLAY, 11, TOWN_POP_RANDOM);
    sim_init();
    /* make room: a free slot in Hillvile (LIVE=500: one of the 500's; the baby takes the
     * lowest free id) */
    town_free(test_live_id(400));
    for (i = 0; TOWN_RES(i)->status != RES_EMPTY; i++) {}
    a = town_res(40);
    b = town_res(41);
    rel_set_kind(40, 41, REL_MARRIED);
    rel_adjust(40, 41, 90);
    baby = sim_make_baby(40, 41);
    CHECK_EQ(baby, i);
    CHECK(DOOMO_RES_SLOTS || baby == 400);
    k = town_res(baby);
    CHECK_EQ(k->status, RES_ALIVE);
    CHECK(RES_SPECIES(k) == RES_SPECIES(a) || RES_SPECIES(k) == RES_SPECIES(b));
    CHECK(RES_LOOK(k, GF_SKIN) == RES_LOOK(a, GF_SKIN) || RES_LOOK(k, GF_SKIN) == RES_LOOK(b, GF_SKIN));
    CHECK_EQ(RES_LOOK(k, GF_BODY), BODY_TINY);
    CHECK_EQ(RES_ROMANCE(k), ROMANCE_NONE);
    CHECK_EQ(RES_STAGE(k), LIFE_BABY);               /* LS0 */
    CHECK_EQ(rel_kind(40, baby), REL_FAMILY);
    CHECK_EQ(rel_kind(41, baby), REL_FAMILY);
    CHECK_EQ(progress_get(PROG_BABIES), 1);
    CHECK(strstr(sim_news(0), k->name) != NULL);
    CHECK_EQ(resident_sanitize(k), 0);
    /* a full island has no room for babies */
    town_new(TOWN_FREEPLAY, 11, TOWN_POP_RANDOM);
    sim_init();
    CHECK_EQ(sim_make_baby(40, 41), -1);
    /* across the wall the more devilish parent picks the district */
    town_free(test_live_id(600));       /* (LIVE=500: ids of the 500; the baby takes the lowest free id) */
    for (i = DOOMO_DISTRICT_SIZE; TOWN_RES(i)->status != RES_EMPTY; i++) {}
    town_res(5)->stat[STAT_CORRUPTION] = 0;
    town_res(5)->flags &= (uint8_t)~RF_HELLBORN;
    town_res(test_live_id(700))->stat[STAT_CORRUPTION] = 60;
    baby = sim_make_baby(5, test_live_id(700));
    CHECK_EQ(baby, i);
    CHECK(DOOMO_RES_SLOTS || baby == 600);
    CHECK(town_res(baby)->flags & RF_HELLBORN);
}

/* World-AI uses only actual witnesses at a destination and actual
 * relationship edges. No fabricated co-location, no save table and no
 * broad full-town search during the 30-FPS clock. */
TEST(sim_world_social_goals_follow_real_bonds_and_presence)
{
    DoomoResident *me, *friend;
    DoomoEdge *edge;
    int ix, sc;
    town_new(TOWN_FREEPLAY, 4242, TOWN_POP_PREMADE);
    sim_init();
    me = town_res(1);
    friend = town_res(13);
    CHECK(me != NULL && friend != NULL);
    CHECK(me->status == RES_ALIVE && friend->status == RES_ALIVE);
    me->stat[STAT_SOCIAL] = 20;
    me->mood = MOOD_LONELY;
    friend->activity = ACT_CAFE;

    /* Ring stores the two most recent witnesses; empty slots are 0xffff.
     * Relationship alone is insufficient when the other person is absent. */
    CHECK_EQ(sim_venue_social_bias(1, ACT_CAFE), 0);
    sim_s.ring[ACT_CAFE][SIM_RING - 1] = 13;
    CHECK_EQ(sim_venue_social_bias(1, ACT_CAFE), 0);
    edge = rel_get_or_add(1, 13);
    CHECK(edge != NULL);
    edge->kind = REL_BEST_FRIEND;
    edge->value = 80;
    sc = sim_venue_social_bias(1, ACT_CAFE);
    CHECK(sc >= 15);
    CHECK_EQ(sim_venue_social_bias(1, ACT_PARK), 0);
    friend->activity = ACT_HOME;
    CHECK_EQ(sim_venue_social_bias(1, ACT_CAFE), 0);
    friend->activity = ACT_CAFE;

    /* A living rival at the same cafe discourages a visit. */
    edge->kind = REL_NEMESIS;
    edge->value = -80;
    CHECK(sim_venue_social_bias(1, ACT_CAFE) < 0);

    /* Satisfied residents follow their regular hobbies/work instead. */
    me->stat[STAT_SOCIAL] = 100;
    me->mood = MOOD_OK;
    CHECK_EQ(sim_venue_social_bias(1, ACT_CAFE), 0);
    me->stat[STAT_SOCIAL] = 20;
    me->mood = MOOD_LONELY;

    ix = SIM_RING - 2;
    sim_s.ring[ACT_CAFE][ix] = 13; /* the same person twice isn't two rivals */
    CHECK_EQ(sim_venue_social_bias(1, ACT_CAFE), -17);
    CHECK_EQ(sim_venue_social_bias(1, ACT_SLEEPING), 0);
    CHECK_EQ(sim_venue_social_bias(-1, ACT_CAFE), 0);
}

TEST(sim_per_tick_budget)
{
    int i;
    clock_t t0;
    double us;
    town_new(TOWN_FREEPLAY, 4242, TOWN_POP_PREMADE);
    fast_clock();
    sim_init();
    t0 = clock();
    for (i = 0; i < 20000; i++) sim_tick();
    us = (double)(clock() - t0) * 1e6 / CLOCKS_PER_SEC / 20000.0;
    printf("    sim_tick: %.2f us/tick native, max %u ops/tick (budget %d residents + %d edges)\n",
           us, sim_max_tick_ops(), SIM_BATCH, SIM_EDGE_BATCH);
    CHECK(sim_max_tick_ops() <= SIM_BATCH + SIM_EDGE_BATCH + 40);
    CHECK(us < 200.0);
}

TEST(sim_unlock_table_is_well_formed)
{
    int i, n = 0;
    for (i = 0; doomo_unlocks_life[i].name; i++, n++) {
        const DoomoUnlock *u = &doomo_unlocks_life[i];
        CHECK_MSG(u->id >= 320 && u->id <= 415, "life unlock %s has id %d", u->name, u->id);
        CHECK(u->how && u->how[0]);
        if (u->cat == UL_CAT_PET) CHECK(u->index < PET_FORM_COUNT);
        CHECK(unlock_by_id(u->id) == u);
    }
    CHECK(n >= 50);
    /* days lived unlock the party hat */
    progress_set(PROG_DAYS_LIVED, 2);
    CHECK(unlock_has(345));
}

/* ---- LS1: news as 8 B records formatted at draw time ------------------ */

static uint32_t fnv_str(uint32_t h, const char *s)
{
    for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
    return (h ^ '\n') * 16777619u;
}

/* The headline stream of a seeded 3-day run, as the ticker prints it
 * (oldest first), hashed. */
static uint32_t news_stream(uint32_t h, uint32_t seed, int pop, int days, int will,
                            uint32_t *bytes, uint32_t *home_news)
{
    char hdr[48];
    uint32_t last, end, now;
    int i, k;
    town_new(TOWN_FREEPLAY, 2024 + seed, pop);
    fast_clock();
    sim_init();
    family_freewill_set(will);
    sim_seed(seed);
    snprintf(hdr, sizeof hdr, "== seed %u pop %d", (unsigned)seed, pop);
    h = fnv_str(h, hdr);
    *bytes += (uint32_t)strlen(hdr) + 1;
    for (i = sim_news_count() - 1; i >= 0; i--) {
        h = fnv_str(h, sim_news(i));
        *bytes += (uint32_t)strlen(sim_news(i)) + 1;
    }
    last = sim_stats()->news;
    end = doomo_town.day + (uint32_t)days;
    while (doomo_town.day < end) {
        sim_tick();
        now = sim_stats()->news;
        for (k = (int)(now - last), i = k - 1; i >= 0; i--) {
            const char *line = sim_news(i);
            h = fnv_str(h, line);
            *bytes += (uint32_t)strlen(line) + 1;
            if (strstr(line, " made a home together!")) (*home_news)++;
        }
        last = now;
    }
    return h;
}

/* The records print exactly what the old 64 B strings held: the stream of
 * three seeded 3-day runs (two premade islands, one random) hashes to the
 * value measured on the tree before LS1 (16,859 bytes of headlines). A
 * deliberate text change updates the constant. Re-measured when the edge pass
 * stopped stepping over an edge it had just dropped and best friends / nemeses
 * gained hysteresis (the seeded run takes a different, equally valid path: 16,575
 * bytes) and again by S3-1 (the resident pass is spread over the 15 game minutes instead of
 * running all 1,000 residents in 32 ticks: the same rates, another order of the updates and
 * so another seeded path, 16,629 bytes; test_sim_pass.c holds the new behaviour).
 * The social-destination update on main (215868f through 707a060) chooses
 * visited venues using actual live friends and rivals; this deliberately
 * alters some resident schedules and their subsequent seeded news. Both
 * untouched main CI and the new Talk branch produced 16,761 bytes and
 * hash 2e97204b. The independent per-event and social-goal tests retain
 * their invariants. Since shared homes, the empty-household fixture sets
 * Family free will Off: the exact old stream remains the control for this
 * record-format contract. Normal behavior is exercised separately below. */
TEST(sim_news_records_print_the_old_headlines)
{
    uint32_t h = 2166136261u, bytes = 0, home_news = 0;
    h = news_stream(h, 55, TOWN_POP_PREMADE, 3, FAMILY_WILL_OFF, &bytes, &home_news);
    h = news_stream(h, 7, TOWN_POP_PREMADE, 3, FAMILY_WILL_OFF, &bytes, &home_news);
    h = news_stream(h, 9, TOWN_POP_RANDOM, 3, FAMILY_WILL_OFF, &bytes, &home_news);
    printf("    news stream: %u bytes, hash %08x\n", (unsigned)bytes, (unsigned)h);
    CHECK_EQ_U(home_news, 0);
    if (DOOMO_RES_SLOTS) return;        /* LIVE=500: another town, other headlines */
    CHECK_EQ_U(bytes, 16761u);
    CHECK_EQ_U(h, 0x2e97204bu);
}

TEST(sim_news_shared_homes_have_seeded_announcements)
{
    uint32_t h = 2166136261u, bytes = 0, home_news = 0;
    h = news_stream(h, 55, TOWN_POP_PREMADE, 3, FAMILY_WILL_NORMAL, &bytes, &home_news);
    h = news_stream(h, 7, TOWN_POP_PREMADE, 3, FAMILY_WILL_NORMAL, &bytes, &home_news);
    h = news_stream(h, 9, TOWN_POP_RANDOM, 3, FAMILY_WILL_NORMAL, &bytes, &home_news);
    CHECK(home_news > 0);
    if (DOOMO_RES_SLOTS) return;
    /* Normal adds announcements for 12 + 8 + 3 homes, and their daily life
     * changes subsequent news. The Off run above proves the old stream is
     * intact; saved advice and duplicate announcements have causal tests in
     * test_shared_home.c. */
    CHECK_EQ_U(home_news, 23);
    CHECK_EQ_U(bytes, 17556u);
    CHECK_EQ_U(h, 0xbf51dcafu);
}

TEST(sim_news_records_and_free_lines)
{
    char buf[NEWS_LEN];
    const char *p0, *p1;
    DoomoNewsRec r;
    int t;
    CHECK_EQ((int)sizeof(DoomoNewsRec), 8);
    town_new(TOWN_FREEPLAY, 5, TOWN_POP_PREMADE);
    sim_init();
    CHECK_EQ(sim_news_count(), 1);                         /* the welcome */
    /* every template formats to a line with no format codes left */
    for (t = NT_FREE + 1; t < NT_COUNT; t++) {
        r.tmpl = (uint8_t)t; r.arg8 = 1; r.day = 0; r.v = NEWS_IDS(3, 4, 5);
        sim_news_format(&r, buf, sizeof buf);
        CHECK_MSG(buf[0] && !strstr(buf, "%s"), "template %d: '%s'", t, buf);
    }
    /* names are read at draw time: a rename shows in old headlines */
    sim_news_rec(NT_BFF, 0, NEWS_IDS(3, 4, NEWS_NONE));
    memcpy(town_res(3)->name, "Zed", 4);
    p0 = sim_news(0);
    CHECK(strncmp(p0, "Zed and ", 8) == 0);
    CHECK_EQ(sim_news_record(0)->tmpl, NT_BFF);
    CHECK_EQ(sim_news_record(0)->day, (int)doomo_town.day);
    /* two rotating buffers: the previous pointer survives one more call */
    p0 = sim_news(0);
    p1 = sim_news(1);
    CHECK(p0 != p1);
    CHECK(strstr(p0, "BEST FRIENDS") != NULL);
    CHECK(strstr(p1, "Welcome") != NULL);
    /* free text: NEWS_FREE lines at once; a third drops the oldest */
    sim_news_push("line one");
    sim_news_push("line two");
    CHECK_STR(sim_news(0), "line two");
    CHECK_STR(sim_news(1), "line one");
    sim_news_push("line three");
    CHECK_EQ(sim_news_count(), 4);                   /* welcome, bff, two, three */
    CHECK_STR(sim_news(0), "line three");
    CHECK_STR(sim_news(1), "line two");
    CHECK(strstr(sim_news(2), "BEST FRIENDS") != NULL);
    /* the feed survives sim_init (a move-in) and gets no second welcome */
    sim_init();
    CHECK_EQ(sim_news_count(), 4);
    /* a full feed keeps NEWS_MAX, newest first */
    for (t = 0; t < NEWS_MAX + 5; t++) sim_news_rec(NT_PIE, 0, NEWS_IDS(t, NEWS_NONE, NEWS_NONE));
    CHECK_EQ(sim_news_count(), NEWS_MAX);
    CHECK_EQ(sim_news_record(0)->v & 0x3FFu, NEWS_MAX + 4);
    /* a new town clears it */
    town_new(TOWN_FREEPLAY, 6, TOWN_POP_EMPTY);
    CHECK(sim_news_record(0) == NULL);
}
