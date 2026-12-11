/* test_job_venues.c - the generated job classifications preserve the old
 * ASCII substring precedence and the lazy simulation's budget and cache. */
#include "test.h"
#include "../src/sim_int.h"

/* Independent original classifier: do not consume the generator's rule file. */
static int reference_job(const char *job)
{
    static const struct { const char *w; uint8_t act; } words[] = {
        { "bak", ACT_CAFE }, { "cafe", ACT_CAFE }, { "chef", ACT_CAFE },
        { "cook", ACT_CAFE }, { "barista", ACT_CAFE }, { "waiter", ACT_CAFE },
        { "priest", ACT_CHURCH }, { "nun", ACT_CHURCH }, { "choir", ACT_CHURCH },
        { "church", ACT_CHURCH }, { "deacon", ACT_CHURCH },
        { "weld", ACT_WORKSHOP }, { "mechanic", ACT_WORKSHOP },
        { "smith", ACT_WORKSHOP }, { "tinker", ACT_WORKSHOP },
        { "engineer", ACT_WORKSHOP }, { "carpenter", ACT_WORKSHOP },
        { "doctor", ACT_HOSPITAL }, { "nurse", ACT_HOSPITAL }, { "medic", ACT_HOSPITAL },
        { "vape", ACT_VAPE_SHOP }, { "cloud", ACT_VAPE_SHOP },
        { "shop", ACT_SHOP }, { "clerk", ACT_SHOP }, { "merchant", ACT_SHOP },
        { "tailor", ACT_SHOP }, { "florist", ACT_SHOP }, { "seller", ACT_SHOP },
        { "lifeguard", ACT_BEACH }, { "surf", ACT_BEACH }, { "fisher", ACT_BEACH },
        { "sailor", ACT_BEACH },
        { "dj", ACT_CONCERT }, { "singer", ACT_CONCERT }, { "band", ACT_CONCERT },
        { "drummer", ACT_CONCERT }, { "musician", ACT_CONCERT }, { "idol", ACT_CONCERT },
        { "garden", ACT_PARK }, { "ranger", ACT_PARK }, { "park", ACT_PARK },
        { "mail", ACT_WANDERING }, { "courier", ACT_WANDERING }, { "guard", ACT_WANDERING },
        { "patrol", ACT_WANDERING }, { "detective", ACT_WANDERING }
    };
    int i, p, q;
    for (i = 0; i < DOOMO_COUNTOF(words); i++) {
        for (p = 0; job[p]; p++) {
            for (q = 0; words[i].w[q]; q++) {
                int c = (unsigned char)job[p + q];
                if (c >= 'A' && c <= 'Z') c += 32;
                if (c != words[i].w[q]) break;
            }
            if (!words[i].w[q]) return words[i].act;
        }
    }
    return 0xFF;
}

TEST(job_venues_match_every_authored_title)
{
    int id, known = 0;
    CHECK_EQ(roster_job_venue(-1), 0xFF);
    CHECK_EQ(roster_job_venue(ROSTER_COUNT), 0xFF);
    for (id = 0; id < ROSTER_COUNT; id++) {
        int want = reference_job(roster_job(id));
        CHECK_MSG(roster_job_venue(id) == want, "%d (%s): got %d, original %d",
                  id, roster_job(id), roster_job_venue(id), want);
        known += want != 0xFF;
    }
    CHECK(known > 0 && known < ROSTER_COUNT);
    printf("    job venues: %d authored titles, %d work venues, %d without one\n",
           ROSTER_COUNT, known, ROSTER_COUNT - known);
}

static void workday(void)
{
    int id;
    town_new(TOWN_FREEPLAY, 4242, TOWN_POP_PREMADE);
    doomo_town.minute = 14 * 60;
    doomo_town.weekday = 1;
    sim_init();
    for (id = 0; id < DOOMO_MAX_RESIDENTS; id++) {
        DoomoResident *r = TOWN_RES(id);
        if (r->status != RES_ALIVE) continue;
        memset(r->stat, 80, sizeof(r->stat));
    }
}

/* Visit exactly one existing resident, crossing an hour so the work choice
 * runs. The surrounding tick uses its regular budget/RNG/needs path. */
static int visit_job(int id)
{
    int ix = SIM_IX(id);
    if (ix < 0) return -1;
    opt_set(OPT_DAY_LENGTH, 2);
    opt_set(OPT_SIM_SPEED, 1);
    sim_s.cursor = (uint16_t)ix;
    /* One slot becomes due on the next Normal, one-hour-day tick.
     * Credit is now normalized to the fixed 7200-unit clock. */
    sim_s.pass_credit = SIM_PASS_DEN * SIM_CLOCK_MINUTE - SIM_PASS_NUM * 96;
    sim_s.acc = 0;
    sim_s.stamp[ix] = (uint16_t)(sim_now() - 60);
    sim_tick();
    return sim_s.job[ix];
}

TEST(job_venues_keep_unknown_budget_and_cached_answers)
{
    int i, id, known = 0, first = -1, second = -1, third = -1;
    workday();
    for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) CHECK_EQ(sim_s.job[i], 0);
    /* A large earned batch still learns no more than the original two jobs. */
    for (i = 0; i < DOOMO_LIVE_RESIDENTS; i++) sim_s.stamp[i] = (uint16_t)(sim_now() - 60);
    sim_s.cursor = 0;
    opt_set(OPT_DAY_LENGTH, 4);
    opt_set(OPT_SIM_SPEED, 3);
    /* Inject a bounded backlog plus a turbo tick to visit many slots;
     * do not overflow the 16-bit normalized credit field. */
    sim_s.pass_credit = 3 * SIM_PASS_DEN * SIM_CLOCK_MINUTE - 1;
    sim_tick();
    for (id = 0; id < DOOMO_MAX_RESIDENTS; id++) {
        int ix = SIM_IX(id), j;
        if (ix < 0 || !sim_s.job[ix]) continue;
        j = reference_job(roster_job(id));
        CHECK_EQ(sim_s.job[ix], j == 0xFF ? 0xFF : j + 1);
        if (first < 0) first = id; else if (second < 0) second = id;
        known++;
    }
    CHECK_EQ(known, 2);
    CHECK_EQ(sim_s.job_budget, 0);
    for (id = second + 1; id < DOOMO_MAX_RESIDENTS; id++) {
        const DoomoResident *r = TOWN_RES(id);
        if (r->status == RES_ALIVE && !(sim_traits(id) & (ROSTER_T_KID | ROSTER_T_ELDER)) &&
            RES_STAGE(r) == LIFE_ADULT) { third = id; break; }
    }
    CHECK(third >= 0);
    CHECK_EQ(sim_s.job[SIM_IX(third)], 0);
    CHECK(visit_job(third) != 0);
    CHECK_EQ(sim_s.job_budget, 1);
    /* A warm entry uses no new budget, even if that person is edited. */
    {
        int ix = SIM_IX(first), cached;
        CHECK(ix >= 0 && ix < DOOMO_LIVE_RESIDENTS);
        cached = sim_s.job[ix];
        TOWN_RES(first)->flags |= RF_CUSTOM;
        CHECK_EQ(visit_job(first), cached);
        CHECK_EQ(sim_s.job_budget, 2);
    }
}

TEST(job_venues_preserve_renamed_custom_and_nonpremade_paths)
{
    int id, chosen = -1, ix;
    workday();
    for (id = 0; id < DOOMO_MAX_RESIDENTS; id++) {
        const DoomoResident *r = TOWN_RES(id);
        if (r->status == RES_ALIVE && RES_STAGE(r) == LIFE_ADULT &&
            !(sim_traits(id) & (ROSTER_T_KID | ROSTER_T_ELDER)) && reference_job(roster_job(id)) != 0xFF) {
            chosen = id; break;
        }
    }
    CHECK(chosen >= 0);
    ix = SIM_IX(chosen);
    CHECK(ix >= 0 && ix < DOOMO_LIVE_RESIDENTS);
    /* Renaming changes sim_traits, but the legacy job title still belongs to
     * this roster id. This path must keep the original scanner's answer. */
    strcpy(TOWN_RES(chosen)->name, "Edited");
    CHECK_EQ(visit_job(chosen), reference_job(roster_job(chosen)) + 1);
    CHECK_EQ(sim_s.job_budget, 1);
    sim_s.job[ix] = 0;
    TOWN_RES(chosen)->flags |= RF_CUSTOM;
    CHECK_EQ(visit_job(chosen), 0xFF);
    CHECK_EQ(sim_s.job_budget, 1);
    TOWN_RES(chosen)->flags &= (uint8_t)~RF_CUSTOM;
    doomo_town.population = TOWN_POP_EMPTY;
    sim_init();
    CHECK_EQ(visit_job(chosen), 0xFF);
    CHECK_EQ(sim_s.job_budget, 1);
}
