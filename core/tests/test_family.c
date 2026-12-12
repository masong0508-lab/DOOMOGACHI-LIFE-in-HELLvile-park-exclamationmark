/* test_family.c - F1 part 1: the household table (family.h): the cap by tier,
 * who may join and in what role, the partner's life stage gate, the LIFE
 * chunk's family section and the strong life.h functions. Owner: life. */
#include "test.h"
#include "doomo/doomo.h"
#include "doomo/unlocks.h"
#include "doomo/unlock_ids.h"
#include "doomo/family.h"
#include "doomo/part_meta.h"
#include "doomo/playas.h"
#include "doomo/roster.h"
#include "doomo/save_budget.h"
#include "doomo/ui.h"
#include "doomo/story.h"
#include "doomo/ending.h"
#include "../src/sim_int.h"
#include "../src/story_int.h"

static void fresh(void)
{
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);      /* resets the LIFE chunk: no household */
    sim_init();                                      /* (story: the tiers follow the unlocks) */
}

/* an alive resident of this stage who is open to romance with anyone, so the
 * gate's answer depends on stages alone; resident ids from `from` up */
static int adult_open(int from)
{
    int id;
    for (id = from; id < DOOMO_MAX_RESIDENTS; id++) {
        DoomoResident *r = town_res(id);
        if (r && r->status == RES_ALIVE && roster_stage(id) == LIFE_ADULT) {
            resident_set_stage(r, LIFE_ADULT);
            resident_set_romance(r, ROMANCE_ANY);
            return id;
        }
    }
    return -1;
}

/* town_new keeps the unlocks, so tests of the tiers start from "neither tier" */
static void clear_tiers(void)
{
    doomo_town.unlocks[UL_LIFE_HOUSEHOLD_T1 >> 3] &= (uint8_t)~(1u << (UL_LIFE_HOUSEHOLD_T1 & 7));
    doomo_town.unlocks[UL_LIFE_HOUSEHOLD_T2 >> 3] &= (uint8_t)~(1u << (UL_LIFE_HOUSEHOLD_T2 & 7));
}

TEST(family_creation_requires_welcome_home_and_preserves_existing_people)
{
    int id;
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    doomo_town.unlocks[UL_STORY_CH1_DONE >> 3] &=
        (uint8_t)~(1u << (UL_STORY_CH1_DONE & 7));
    CHECK(!family_creation_unlocked());
    CHECK(strstr(family_creation_hint(), "Chapter 1") != NULL);
    /* Low-level joins remain available to story rewards, autonomous
     * encounters and legacy save loads; only manual entry points gate. */
    id = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 77, "Mochi", PRONOUN_THEY);
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK(!family_creation_unlocked());
    CHECK_EQ(family_set_name(id, "Moss"), 0);
    CHECK_EQ(family_count(), 1);
    CHECK(unlock_grant_quiet(UL_STORY_CH1_DONE));
    CHECK(family_creation_unlocked());
    town_new(TOWN_FREEPLAY, 72, TOWN_POP_EMPTY);
    CHECK(family_creation_unlocked());
}

TEST(family_creation_recognizes_later_legacy_story_without_changing_save)
{
    uint8_t before[sizeof doomo_town.unlocks];
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);
    doomo_town.unlocks[UL_STORY_CH1_DONE >> 3] &=
        (uint8_t)~(1u << (UL_STORY_CH1_DONE & 7));
    doomo_town.story.chapter = STORY_CH1;
    CHECK(!family_creation_unlocked());
    doomo_town.story.chapter = STORY_CH2;
    memcpy(before, doomo_town.unlocks, sizeof before);
    CHECK(family_creation_unlocked());
    CHECK(!memcmp(before, doomo_town.unlocks, sizeof before));
    CHECK_EQ(family_count(), 0);
    CHECK_EQ_U(family_save_size(), 0);
    CHECK_EQ(family_tier_sync(0), 0);
    CHECK(unlock_has(UL_STORY_CH1_DONE));
    town_new(TOWN_FREEPLAY, 32, TOWN_POP_EMPTY);
    CHECK(family_creation_unlocked());
}

TEST(family_tiers_follow_the_story_finishes)
{
    fresh();
    clear_tiers();
    CHECK_EQ(family_tier(), HOUSEHOLD_TIER_START);
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T0);
    /* the first finish: 3 -> 10, with one toast and no table entry */
    ui_toast_clear();
    CHECK_EQ(family_tier_story_done(), HOUSEHOLD_TIER_GAME_DONE);
    CHECK(unlock_has(UL_LIFE_HOUSEHOLD_T1) && !unlock_has(UL_LIFE_HOUSEHOLD_T2));
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T1);
    CHECK(ui_toast_pending());
    ui_toast_clear();
    /* a new story keeps the unlocks; finishing it again: 10 -> 20 */
    town_new(TOWN_STORY, 77, TOWN_POP_PREMADE);
    CHECK_EQ(family_tier(), HOUSEHOLD_TIER_GAME_DONE);
    CHECK_EQ(family_tier_story_done(), HOUSEHOLD_TIER_NGPLUS_DONE);
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T2);
    CHECK(ui_toast_pending());
    ui_toast_clear();
    /* nothing above 20, and nothing to say about it */
    CHECK_EQ(family_tier_story_done(), 0);
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T2);
    CHECK(!ui_toast_pending());
    CHECK(unlock_by_id(UL_LIFE_HOUSEHOLD_T1) == NULL);     /* K0: no table entry */
    clear_tiers();
}

TEST(family_tier_sync_is_a_catch_up_for_tier_one_only)
{
    fresh();
    clear_tiers();
    ui_toast_clear();
    CHECK_EQ(family_tier_sync(0), 0);                      /* an unfinished story: nothing */
    CHECK_EQ(family_tier(), HOUSEHOLD_TIER_START);
    CHECK(!ui_toast_pending());
    CHECK_EQ(family_tier_sync(1), 1);                      /* finished before the tiers */
    CHECK_EQ(family_tier(), HOUSEHOLD_TIER_GAME_DONE);
    CHECK(ui_toast_pending());
    ui_toast_clear();
    CHECK_EQ(family_tier_sync(1), 0);                      /* once, and never tier 2 */
    CHECK_EQ(family_tier(), HOUSEHOLD_TIER_GAME_DONE);
    CHECK(!ui_toast_pending());
    clear_tiers();
}

TEST(family_empty_household_is_silent)
{
    fresh();
    CHECK_EQ(family_count(), 0);
    CHECK_EQ(family_member(0), -1);
    CHECK_EQ(life_player_partner(), -1);
    CHECK_EQ(life_family_count(), 0);
    CHECK_EQ_U(family_save_size(), 0u);          /* nothing written: saves stay byte-identical */
    CHECK_EQ_U(family_pool_save_size(), 0u);
    CHECK_EQ(family_role(5), FAMROLE_NONE);
    CHECK(family_find(5) == NULL);
}

TEST(family_cap_follows_the_tier_unlocks)
{
    int i, id;
    fresh();
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T0);
    for (i = 0; i < 3; i++)
        CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + i, FAMROLE_HOUSEMATE, LIFE_ADULT), i);
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + 3, FAMROLE_HOUSEMATE, LIFE_ADULT), FAM_ERR_FULL);
    unlock_grant(UL_LIFE_HOUSEHOLD_T1);
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T1);
    for (; i < HOUSEHOLD_CAP_FULL_T1; i++)
        CHECK(family_add(PLAYAS_ID_FAMILY_FIRST + i, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + i, FAMROLE_HOUSEMATE, LIFE_ADULT), FAM_ERR_FULL);
    unlock_grant(UL_LIFE_HOUSEHOLD_T2);
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T2);
    for (; i < HOUSEHOLD_CAP_FULL_T2; i++)
        CHECK(family_add(PLAYAS_ID_FAMILY_FIRST + i, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK_EQ(family_count(), 20);
    CHECK_EQ(family_pool_alloc(), -1);           /* all 20 pool ids are used */
    CHECK_EQ(life_family_count(), 21);           /* the player counts here */
    id = family_member(19);
    CHECK_EQ(id, PLAYAS_ID_FAMILY_LAST);
    /* removing frees a slot and the pool id comes back */
    CHECK(family_remove(PLAYAS_ID_FAMILY_FIRST + 4));
    CHECK(!family_remove(PLAYAS_ID_FAMILY_FIRST + 4));
    CHECK_EQ(family_count(), 19);
    CHECK_EQ(family_pool_alloc(), PLAYAS_ID_FAMILY_FIRST + 4);
}

TEST(family_ids_duplicates_and_roles)
{
    int a;
    fresh();
    CHECK_EQ(family_add(-1, FAMROLE_CHILD, LIFE_CHILD), FAM_ERR_ID);
    CHECK_EQ(family_add(DOOMO_PLAYER_ID, FAMROLE_CHILD, LIFE_CHILD), FAM_ERR_ID);   /* the hero is not a member */
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_LAST + 1, FAMROLE_CHILD, LIFE_CHILD), FAM_ERR_ID);
    a = adult_open(0);
    CHECK(a >= 0);
    CHECK_EQ(family_add(a, FAMROLE_NONE, 0), FAM_ERR_ROLE);
    CHECK_EQ(family_add(a, FAMROLE_COUNT, 0), FAM_ERR_ROLE);
    CHECK_EQ(family_add(a, FAMROLE_PET, 0), FAM_ERR_ROLE);          /* pets are pool members */
    CHECK_EQ(family_add(a, FAMROLE_SIBLING, 0), 0);
    CHECK_EQ(family_add(a, FAMROLE_PARENT, 0), FAM_ERR_DUP);
    CHECK_EQ(family_role(a), FAMROLE_SIBLING);
    CHECK_EQ(family_set_role(a, FAMROLE_PARENT), 0);                 /* roles are the player's choice */
    CHECK_EQ(family_role(a), FAMROLE_PARENT);
    CHECK_EQ(family_set_role(a, FAMROLE_PET), FAM_ERR_ROLE);
    CHECK_EQ(family_set_role(999, FAMROLE_CHILD), FAM_ERR_ID);
    /* a resident's stage comes from the sim, not the argument */
    CHECK_EQ(family_find(a)->stage, sim_life_stage(a));
    /* a pet in the pool; it counts toward the cap */
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST, FAMROLE_PET, LIFE_ADULT), 1);
    CHECK_EQ(family_count_role(FAMROLE_PET), 1);
    /* a dead resident cannot join */
    {
        int b = adult_open(a + 1);
        CHECK(b >= 0);
        town_res(b)->status = RES_DEAD;
        CHECK_EQ(family_add(b, FAMROLE_HOUSEMATE, 0), FAM_ERR_ID);
    }
}

TEST(family_partner_passes_the_life_stage_gate)
{
    int a, b, kid;
    fresh();
    a = adult_open(0);
    b = adult_open(a + 1);
    kid = adult_open(b + 1);
    CHECK(a >= 0 && b >= 0 && kid >= 0);
    resident_set_stage(town_res(kid), LIFE_TEEN);
    CHECK_EQ(family_add(kid, FAMROLE_PARTNER, 0), FAM_ERR_GATE);     /* a teen is never a partner */
    resident_set_stage(town_res(kid), LIFE_CHILD);
    CHECK_EQ(family_add(kid, FAMROLE_PARTNER, 0), FAM_ERR_GATE);
    /* a minor in the pool, and an adult in the pool, by stage alone */
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST, FAMROLE_PARTNER, LIFE_TEEN), FAM_ERR_GATE);
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST, FAMROLE_PARTNER, LIFE_BABY), FAM_ERR_GATE);
    CHECK_EQ(family_count(), 0);
    /* a resident who is not open to the player is not a partner either */
    resident_set_romance(town_res(a), ROMANCE_NONE);
    CHECK_EQ(family_add(a, FAMROLE_PARTNER, 0), FAM_ERR_GATE);
    CHECK_EQ(family_add(a, FAMROLE_HOUSEMATE, 0), 0);                 /* but may live there */
    CHECK_EQ(family_set_role(a, FAMROLE_PARTNER), FAM_ERR_GATE);
    resident_set_romance(town_res(a), ROMANCE_ANY);
    CHECK_EQ(family_set_role(a, FAMROLE_PARTNER), 0);
    CHECK_EQ(life_player_partner(), a);
    /* only one partner */
    CHECK_EQ(family_add(b, FAMROLE_PARTNER, 0), FAM_ERR_ROLE);
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST, FAMROLE_PARTNER, LIFE_ADULT), FAM_ERR_ROLE);
    CHECK_EQ(family_set_role(a, FAMROLE_PARTNER), 0);                 /* itself again is fine */
    /* an elder counts as an adult */
    CHECK(family_remove(a));
    CHECK_EQ(life_player_partner(), -1);
    CHECK(family_add(PLAYAS_ID_FAMILY_FIRST, FAMROLE_PARTNER, LIFE_ELDER) >= 0);
    CHECK_EQ(life_player_partner(), PLAYAS_ID_FAMILY_FIRST);
}

TEST(family_section_round_trips_through_the_life_chunk)
{
    static uint8_t buf[SAVE_EXT_MAX_LIFE];
    const DoomoSaveExt *life = doomo_save_ext_life;
    uint32_t n;
    int a;
    fresh();
    n = life->size();                                  /* the news alone */
    a = adult_open(0);
    CHECK_EQ(family_add(a, FAMROLE_SIBLING, 0), 0);
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + 2, FAMROLE_CHILD, LIFE_TODDLER), 1);
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + 7, FAMROLE_PET, LIFE_ADULT), 2);
    CHECK_EQ_U(life->size(), n + LIFE_SEC_HDR + FAMILY_SEC_HEAD + 3u * 8u +
                             LIFE_SEC_HDR + FAMILY_SEC_HEAD + 2u * FAMILY_POOL_REC);
    CHECK(life->size() <= life->max_size);
    CHECK_EQ_U(life->write(buf, sizeof(buf)), life->size());
    n = life->size();
    life->reset();                                     /* a new town */
    CHECK_EQ(family_count(), 0);
    CHECK(life->read(buf, n, LIFE_CHUNK_VERSION));
    CHECK_EQ(family_count(), 3);
    CHECK_EQ(family_member(0), a);
    CHECK_EQ(family_role(a), FAMROLE_SIBLING);
    CHECK_EQ(family_role(PLAYAS_ID_FAMILY_FIRST + 2), FAMROLE_CHILD);
    CHECK_EQ(family_find(PLAYAS_ID_FAMILY_FIRST + 2)->stage, LIFE_TODDLER);
    CHECK_EQ(family_role(PLAYAS_ID_FAMILY_FIRST + 7), FAMROLE_PET);
    /* a save from before F1 (no family section) loads as no household */
    life->reset();
    CHECK_EQ(family_count(), 0);
    CHECK(life->read(buf, 0, LIFE_CHUNK_VERSION));
    CHECK_EQ(family_count(), 0);
}

TEST(family_load_rejects_bad_sections)
{
    uint8_t s[FAMILY_SZ_WORST + 8];
    uint32_t n;
    int a;
    fresh();
    a = adult_open(0);
    family_add(a, FAMROLE_SIBLING, 0);
    family_add(PLAYAS_ID_FAMILY_FIRST, FAMROLE_CHILD, LIFE_CHILD);
    n = family_save(s, sizeof(s));
    CHECK_EQ_U(n, FAMILY_SEC_HEAD + 16u);
    CHECK(family_load(s, n));                          /* the good one */
    CHECK_EQ(family_count(), 2);
    {   /* each corruption is refused and leaves the household as it was */
        uint8_t t[sizeof(s)];
        memcpy(t, s, n); t[0] = 3;                     CHECK(!family_load(t, n));           /* count vs length */
        memcpy(t, s, n); t[0] = 0;                     CHECK(!family_load(t, FAMILY_SEC_HEAD));
        memcpy(t, s, n); t[0] = FAMILY_MAX + 1;        CHECK(!family_load(t, n));
        memcpy(t, s, n);                               CHECK(!family_load(t, n - 1));       /* cut short */
        memcpy(t, s, n); t[2 + 8] = t[2]; t[2 + 9] = t[3]; CHECK(!family_load(t, n));      /* a duplicate id */
        memcpy(t, s, n); t[2 + 2] = FAMROLE_COUNT;     CHECK(!family_load(t, n));           /* bad role */
        memcpy(t, s, n); t[2 + 3] = LIFE_COUNT;        CHECK(!family_load(t, n));           /* bad stage */
        memcpy(t, s, n); t[2] = 0xFF; t[3] = 0xFF;     CHECK(!family_load(t, n));           /* bad id */
        memcpy(t, s, n); t[2 + 2] = FAMROLE_PET;       CHECK(!family_load(t, n));           /* a resident pet */
        memcpy(t, s, n); t[2 + 2] = t[2 + 10] = FAMROLE_PARTNER; CHECK(!family_load(t, n)); /* two partners */
    }
    CHECK_EQ(family_count(), 2);                       /* untouched by every refusal */
    CHECK_EQ(family_member(0), a);
}

/* ---- part 2: pool members' identities ------------------------------------- */
static int name_is_clean(const char *n)
{
    int i, len = (int)strlen(n);
    if (len < 1 || len > DOOMO_NAME_LEN - 1) return 0;
    for (i = 0; i < len; i++)
        if ((unsigned char)n[i] < 0x20 || (unsigned char)n[i] > 0x7E) return 0;
    for (i = len; i < DOOMO_NAME_LEN; i++)
        if (n[i]) return 0;
    return 1;
}

TEST(family_pool_identity_is_default_stable_and_town_specific)
{
    const FamilyIdentity *a, *b;
    uint32_t seed_a, seed_a2;
    char name_a[DOOMO_NAME_LEN];
    int i;
    fresh();
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + 3, FAMROLE_CHILD, LIFE_CHILD), 0);
    CHECK(family_identity(PLAYAS_ID_FAMILY_FIRST + 3) != NULL);
    CHECK(family_identity(PLAYAS_ID_FAMILY_FIRST + 4) == NULL);      /* not a member */
    CHECK(family_identity(5) == NULL);                                /* residents have their own */
    a = family_identity(PLAYAS_ID_FAMILY_FIRST + 3);
    CHECK(name_is_clean(a->name));
    CHECK(a->pronoun < PRONOUN_COUNT && a->romance < ROMANCE_COUNT);
    seed_a = a->seed;
    memcpy(name_a, a->name, sizeof(name_a));
    /* the same town and id give the same person after a remove and a re-add */
    CHECK(family_remove(PLAYAS_ID_FAMILY_FIRST + 3));
    CHECK(family_identity(PLAYAS_ID_FAMILY_FIRST + 3) == NULL);
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + 3, FAMROLE_CHILD, LIFE_CHILD), 0);
    b = family_identity(PLAYAS_ID_FAMILY_FIRST + 3);
    CHECK_EQ_U(b->seed, seed_a);
    CHECK_STR(b->name, name_a);
    /* another town has other people in the same slot */
    town_new(TOWN_FREEPLAY, 32, TOWN_POP_PREMADE);
    sim_init();
    CHECK_EQ(family_add(PLAYAS_ID_FAMILY_FIRST + 3, FAMROLE_CHILD, LIFE_CHILD), 0);
    seed_a2 = family_identity(PLAYAS_ID_FAMILY_FIRST + 3)->seed;
    CHECK(seed_a2 != seed_a);
    /* different ids in one town differ too, and every default name is clean */
    fresh();
    unlock_grant(UL_LIFE_HOUSEHOLD_T1);                              /* cap 10 */
    for (i = 0; i < 10; i++)
        CHECK(family_add(PLAYAS_ID_FAMILY_FIRST + i, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    for (i = 1; i < 10; i++) {
        CHECK(family_identity(PLAYAS_ID_FAMILY_FIRST + i)->seed != family_identity(PLAYAS_ID_FAMILY_FIRST)->seed);
        CHECK(name_is_clean(family_identity(PLAYAS_ID_FAMILY_FIRST + i)->name));
    }
}

TEST(family_pool_add_sets_identity_and_changes_nothing_on_error)
{
    int id, i;
    const FamilyIdentity *f;
    fresh();
    id = family_pool_add(FAMROLE_CHILD, LIFE_TODDLER, 0xC0FFEEu, "Pip", PRONOUN_XE);
    CHECK_EQ(id, PLAYAS_ID_FAMILY_FIRST);                            /* the first free pool id */
    f = family_identity(id);
    CHECK_EQ_U(f->seed, 0xC0FFEEu);
    CHECK_STR(f->name, "Pip");
    CHECK_EQ(f->pronoun, PRONOUN_XE);
    CHECK_EQ(family_find(id)->stage, LIFE_TODDLER);
    /* NULL name / -1 pronoun keep the generated ones of that seed */
    {
        DoomoResident g;
        id = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 777u, NULL, -1);
        CHECK_EQ(id, PLAYAS_ID_FAMILY_FIRST + 1);
        resident_generate(&g, 777u);
        resident_sanitize(&g);
        CHECK_STR(family_identity(id)->name, g.name);
        CHECK_EQ(family_identity(id)->pronoun, RES_PRONOUN(&g));
    }
    /* bad names: nothing added */
    CHECK_EQ(family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 1u, "", -1), FAM_ERR_NAME);
    CHECK_EQ(family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 1u, "TwelveLetter", -1), FAM_ERR_NAME);
    CHECK_EQ(family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 1u, "Zo\xE9", -1), FAM_ERR_NAME);
    CHECK_EQ(family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 1u, "Tab\tbed", -1), FAM_ERR_NAME);
    CHECK_EQ(family_count(), 2);
    /* a minor partner: refused by the gate, the pool id stays free */
    CHECK_EQ(family_pool_add(FAMROLE_PARTNER, LIFE_TEEN, 5u, "Kit", -1), FAM_ERR_GATE);
    CHECK_EQ(family_count(), 2);
    CHECK_EQ(family_pool_alloc(), PLAYAS_ID_FAMILY_FIRST + 2);
    /* full: three members at the start (cap 3) */
    CHECK(family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 6u, "Moe", -1) >= 0);
    CHECK_EQ(family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 7u, "Joe", -1), FAM_ERR_FULL);
    CHECK_EQ(family_count(), 3);
    /* removing and re-adding the same id never shows the old person */
    id = PLAYAS_ID_FAMILY_FIRST;
    CHECK(family_remove(id));
    CHECK_EQ(family_add(id, FAMROLE_CHILD, LIFE_CHILD), 2);          /* appended */
    CHECK(family_identity(id)->seed != 0xC0FFEEu);
    for (i = 0; i < family_count(); i++) CHECK(family_identity(family_member(i)) != NULL);
}

TEST(family_set_name_checks_the_name_and_the_member)
{
    int id;
    fresh();
    id = family_pool_add(FAMROLE_PARENT, LIFE_ELDER, 3u, "Gran", -1);
    CHECK(id >= 0);
    CHECK_EQ(family_set_name(id, "Granny Jo"), 0);
    CHECK_STR(family_identity(id)->name, "Granny Jo");
    CHECK_EQ(family_set_name(id, "Granny Josephine"), FAM_ERR_NAME);
    CHECK_EQ(family_set_name(id, ""), FAM_ERR_NAME);
    CHECK_EQ(family_set_name(id, NULL), FAM_ERR_NAME);
    CHECK_STR(family_identity(id)->name, "Granny Jo");               /* refusals change nothing */
    CHECK_EQ(family_set_name(id + 1, "Nobody"), FAM_ERR_ID);         /* not a member */
    CHECK_EQ(family_set_name(5, "Nobody"), FAM_ERR_ID);              /* residents are renamed elsewhere */
}

TEST(family_resident_builds_the_person_from_the_identity)
{
    DoomoResident r, g;
    int id, a;
    fresh();
    id = family_pool_add(FAMROLE_CHILD, LIFE_TODDLER, 4242u, "Pip", PRONOUN_SHE);
    CHECK(id >= 0);
    CHECK(family_resident(id, &r));
    resident_generate(&g, 4242u);
    CHECK(memcmp(RES_LOOK_VIEW(&r), RES_LOOK_VIEW(&g), sizeof(DoomoLook)) == 0);            /* the seed is the look */
    CHECK_STR(r.name, "Pip");
    CHECK_EQ(RES_PRONOUN(&r), PRONOUN_SHE);
    CHECK_EQ(r.status, RES_ALIVE);
    CHECK_EQ(RES_STAGE(&r), LIFE_TODDLER);
    CHECK_EQ(RES_ROMANCE(&r), family_identity(id)->romance);
    CHECK_EQ(resident_sanitize(&r), 0);                              /* already valid */
    CHECK_EQ(sim_life_stage(DOOMO_PLAYER_ID) , sim_life_stage(DOOMO_PLAYER_ID));
    /* the same twice: no hidden state */
    {
        DoomoResident r2;
        CHECK(family_resident(id, &r2));
        CHECK(memcmp(&r, &r2, sizeof(r)) == 0);
    }
    /* a moved-in resident is a copy of the town's */
    a = adult_open(0);
    CHECK_EQ(family_add(a, FAMROLE_HOUSEMATE, 0), 1);
    CHECK(family_resident(a, &r));
    CHECK(memcmp(&r, town_res(a), sizeof(r)) == 0);
    /* a pet is not drawn as a person (F5), a stranger is nobody, NULL is safe */
    CHECK(family_add(PLAYAS_ID_FAMILY_FIRST + 5, FAMROLE_PET, LIFE_ADULT) >= 0);
    CHECK(!family_resident(PLAYAS_ID_FAMILY_FIRST + 5, &r));
    CHECK(!family_resident(PLAYAS_ID_FAMILY_FIRST + 9, &r));
    CHECK(!family_resident(a + 1, &r));
    CHECK(!family_resident(id, NULL));
}

TEST(family_resident_never_dresses_a_minor_above_their_stage)
{
    /* CR12: the identity's look is generated at the default (adult) stage, then the stage is
     * set; the adult-only hat the seed rolled must not survive onto the toddler */
    DoomoResident r, g;
    uint32_t seed = 5000u;
    int id, hat, i, bad = 0;
    fresh();
    do resident_generate(&g, ++seed); while (RES_LOOK(&g, GF_HAT) == HAT_NONE);
    hat = RES_LOOK(&g, GF_HAT);
    part_age_test_set(GF_HAT, hat, PAGE_ADULT);
    id = family_pool_add(FAMROLE_CHILD, LIFE_TODDLER, seed, "Pip", PRONOUN_SHE);
    CHECK(id >= 0);
    CHECK(family_resident(id, &r));
    CHECK_EQ(RES_LOOK(&r, GF_HAT), HAT_NONE);
    CHECK_EQ(RES_LOOK(&r, GF_TOP), RES_LOOK(&g, GF_TOP));           /* only the gated part goes */
    for (i = 0; i < 400; i++) {                                      /* a re-rolled look is gated too */
        resident_randomize_look(&r, 0x5EED0000u + (uint32_t)i);
        bad += RES_LOOK(&r, GF_HAT) == hat;
    }
    part_age_test_set(GF_HAT, hat, -1);
    CHECK_EQ(bad, 0);
    CHECK(family_resident(id, &r));
    CHECK_EQ(RES_LOOK(&r, GF_HAT), hat);                             /* ungated: as rolled */
}

TEST(family_pool_section_round_trips_in_either_order)
{
    static uint8_t fsec[FAMILY_SZ_WORST], psec[FAMILY_POOL_SZ_WORST];
    FamilyIdentity before[2];
    uint32_t fn, pn;
    int x, y;
    fresh();
    x = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 99u, "Pip", PRONOUN_HE);
    y = family_pool_add(FAMROLE_PET, LIFE_ADULT, 100u, "Rex", PRONOUN_IT);
    CHECK(x >= 0 && y >= 0);
    before[0] = *family_identity(x);
    before[1] = *family_identity(y);
    fn = family_save(fsec, sizeof(fsec));
    pn = family_pool_save(psec, sizeof(psec));
    CHECK_EQ_U(pn, FAMILY_SEC_HEAD + 2u * FAMILY_POOL_REC);
    /* family first, then the identities (the writer's order) */
    family_clear();
    CHECK(family_load(fsec, fn));
    CHECK(family_pool_load(psec, pn));
    CHECK_STR(family_identity(x)->name, "Pip");
    CHECK_EQ_U(family_identity(y)->seed, before[1].seed);
    CHECK(memcmp(family_identity(x), &before[0], sizeof(before[0])) == 0);
    /* identities first, then the family: nothing is lost */
    family_clear();
    CHECK(family_pool_load(psec, pn));
    CHECK(family_load(fsec, fn));
    CHECK(memcmp(family_identity(x), &before[0], sizeof(before[0])) == 0);
    CHECK(memcmp(family_identity(y), &before[1], sizeof(before[1])) == 0);
    /* a save from part 1 (family, no identities) gives the default people */
    family_clear();
    CHECK(family_load(fsec, fn));
    CHECK(family_identity(x) != NULL && name_is_clean(family_identity(x)->name));
    /* a rejected identity section resets to the defaults, the family stays */
    {
        uint8_t bad[sizeof(psec)];
        memcpy(bad, psec, pn);
        bad[2 + 2 + 6] = 0x01;                                       /* name starts with a control char */
        CHECK(!family_pool_load(bad, pn));
        family_pool_reset();
        CHECK_EQ(family_count(), 2);
        CHECK(family_identity(x) != NULL);
    }
}

TEST(family_pool_load_rejects_bad_sections)
{
    static uint8_t good[FAMILY_POOL_SZ_WORST];
    uint8_t t[sizeof(good)];
    uint32_t n;
    int x;
    fresh();
    x = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 99u, "Pip", PRONOUN_HE);
    family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 100u, "Sam", PRONOUN_THEY);
    n = family_pool_save(good, sizeof(good));
    CHECK_EQ_U(n, FAMILY_SEC_HEAD + 2u * FAMILY_POOL_REC);
    CHECK(family_pool_load(good, n));
    {
        uint32_t e1 = FAMILY_SEC_HEAD, e2 = FAMILY_SEC_HEAD + FAMILY_POOL_REC;   /* the entries */
        memcpy(t, good, n); t[0] = 3;                      CHECK(!family_pool_load(t, n));      /* count vs length */
        memcpy(t, good, n); t[0] = 0;                      CHECK(!family_pool_load(t, FAMILY_SEC_HEAD));
        memcpy(t, good, n);                                CHECK(!family_pool_load(t, n - 1));
        memcpy(t, good, n); t[e2] = t[e1]; t[e2 + 1] = t[e1 + 1]; CHECK(!family_pool_load(t, n)); /* duplicate id */
        memcpy(t, good, n); t[e1] = 5; t[e1 + 1] = 0;      CHECK(!family_pool_load(t, n));      /* not a pool id */
        memcpy(t, good, n); t[e1] = (uint8_t)(FAMILY_POOL_LAST + 1); t[e1 + 1] = (uint8_t)((FAMILY_POOL_LAST + 1) >> 8);
                                                           CHECK(!family_pool_load(t, n));      /* past the pool */
        memcpy(t, good, n); t[e1 + 6] = 0;                 CHECK(!family_pool_load(t, n));      /* empty name */
        memcpy(t, good, n); t[e1 + 6 + 11] = 'x';          CHECK(!family_pool_load(t, n));      /* 12 chars, no NUL */
        memcpy(t, good, n); t[e1 + 6 + 7] = 'z';           CHECK(!family_pool_load(t, n));      /* junk after the NUL */
        memcpy(t, good, n); t[e1 + 6] = 0xE9;              CHECK(!family_pool_load(t, n));      /* not ASCII */
        memcpy(t, good, n); t[e1 + 18] = PRONOUN_COUNT;    CHECK(!family_pool_load(t, n));
        memcpy(t, good, n); t[e1 + 19] = ROMANCE_COUNT;    CHECK(!family_pool_load(t, n));
        memcpy(t, good, n); t[e1 + 20] = FAMPET_COUNT + 1; CHECK(!family_pool_load(t, n));      /* F5: the first spare byte is 0 or kind + 1 */
        memcpy(t, good, n); t[e1 + 21] = 1;                CHECK(!family_pool_load(t, n));      /* the second is 0 */
    }
    CHECK_STR(family_identity(x)->name, "Pip");                      /* every refusal left it alone */
}

/* ---- owner amendments: kids can be lost (gently), grief, free will ---------- */
TEST(family_minor_loss_rules)
{
    int kid;
    fresh();
    family_loss_set(1);
    kid = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 99u, "Pip", PRONOUN_HE);
    CHECK(kid >= 0);
    CHECK(!family_lose(kid, FAMLOSS_AGE));          /* never old age */
    CHECK(!family_lose(kid, FAMLOSS_NEGLECT));      /* never neglect */
    family_loss_set(0);
    CHECK(!family_lose(kid, FAMLOSS_ILLNESS));      /* Loss off: safe */
    CHECK(!family_lose(kid, FAMLOSS_DEMON));
    family_loss_set(1);
    CHECK(family_lose(kid, FAMLOSS_ILLNESS));       /* Loss on: illness or Hell only */
    CHECK_EQ(family_memorial_count(), 1);
    CHECK_EQ(family_count(), 0);
    kid = family_pool_add(FAMROLE_CHILD, LIFE_BABY, 98u, "Bo", PRONOUN_THEY);
    CHECK(family_lose(kid, FAMLOSS_GONE));          /* moving away always works */
}

TEST(family_grief_after_partner_loss)
{
    int p;
    fresh();
    family_loss_set(1);
    CHECK_EQ(family_grief_days_left(), 0);
    CHECK_EQ(family_grief_damage_pct(), 100);
    CHECK_EQ(family_grief_hurt_pct(), 100);
    p = family_pool_add(FAMROLE_PARTNER, LIFE_ADULT, 77u, "Sol", PRONOUN_THEY);
    if (p < 0) return;                              /* gate closed in this setup */
    CHECK(family_lose(p, FAMLOSS_ILLNESS));
    CHECK_EQ(family_grief_days_left(), FAMILY_GRIEF_DAYS);
    CHECK_EQ(family_grief_damage_pct(), 50);
    CHECK_EQ(family_grief_hurt_pct(), 125);
    doomo_town.day += 7;
    CHECK(family_grief_damage_pct() > 50 && family_grief_damage_pct() < 100);
    doomo_town.day += FAMILY_GRIEF_DAYS;
    CHECK_EQ(family_grief_days_left(), 0);
    CHECK_EQ(family_grief_damage_pct(), 100);
}

TEST(family_freewill_default_save_and_off)
{
    uint8_t sec[FAMILY_SEC_HEAD + 8 * FAMILY_MAX];
    uint32_t n;
    int a, b;
    fresh();
    CHECK_EQ(family_freewill_level(), FAMILY_WILL_NORMAL);          /* default Normal */
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    CHECK(a >= 0 && b >= 0);
    n = family_save(sec, sizeof(sec));
    CHECK_EQ(sec[1], 0);                                            /* the default costs nothing */
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    n = family_save(sec, sizeof(sec));
    CHECK_EQ(sec[1], FAMILY_WILL_SUBCONSCIOUS + 1);
    family_freewill_set(FAMILY_WILL_OFF);
    CHECK(family_load(sec, n));
    CHECK_EQ(family_freewill_level(), FAMILY_WILL_SUBCONSCIOUS);
    family_freewill_set(FAMILY_WILL_OFF);
    CHECK_EQ(family_freewill_daily(), 0);                           /* Off = today's behaviour */
    family_freewill_set(99);
    CHECK_EQ(family_freewill_level(), FAMILY_WILL_SUBCONSCIOUS);    /* clamped */
}

TEST(family_bond_care_decay_and_save)
{
    uint8_t buf[FAMILY_BOND_SZ_WORST + 8];
    uint32_t n;
    int a, b;
    fresh();
    CHECK_EQ(family_bond_save_size(), 0u);                           /* all default: nothing saved */
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    CHECK(a >= 0 && b >= 0);
    CHECK_EQ(family_bond(b), 3);
    family_care(b);
    CHECK_EQ(family_bond(b), 4);
    family_bond_add(b, 100);
    CHECK_EQ(family_bond(b), FAMILY_BOND_MAX);
    CHECK(family_bond_line(b) != NULL);
    n = family_bond_save(buf, sizeof(buf));
    CHECK_EQ_U(n, (uint32_t)family_count());
    family_bond_add(b, -100);
    CHECK(family_bond_load(buf, n));
    CHECK_EQ(family_bond(b), FAMILY_BOND_MAX);
    CHECK(!family_bond_load(buf, n + 1));                            /* wrong length rejected */
    family_remove(a);                                                /* bond follows its member */
    CHECK_EQ(family_bond(b), FAMILY_BOND_MAX);
}

TEST(family_disasters)
{
    int a, k;
    fresh();
    family_loss_set(1);
    CHECK_EQ(family_disaster_pending(), FAMDIS_NONE);
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    CHECK(a >= 0 && k >= 0);
    /* a warning, then an unprevented illness takes an adult the next day */
    CHECK(family_disaster_start(FAMDIS_ILLNESS, a));
    CHECK(!family_disaster_start(FAMDIS_FIRE, k));                   /* one at a time */
    CHECK_EQ(family_disaster_target(), a);
    CHECK_EQ(family_memorial_count(), 0);
    CHECK_EQ(family_disaster_daily(), 1);
    CHECK_EQ(family_memorial_count(), 1);
    /* care in between saves a member */
    CHECK(family_disaster_start(FAMDIS_DEMON, k));
    family_care(k);
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_count(), 1);
    /* a storm only frightens: nobody is lost */
    CHECK(family_disaster_start(FAMDIS_STORM, k));
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_count(), 1);
    CHECK_EQ(family_disaster_pending(), FAMDIS_NONE);
    /* Loss off: nothing happens, the pending one is dropped */
    CHECK(family_disaster_start(FAMDIS_ILLNESS, k));
    family_loss_set(0);
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_count(), 1);
    CHECK_EQ(family_disaster_pending(), FAMDIS_NONE);
    family_loss_set(1);
}

/* F10 story hooks: a hand-written danger has no dice; Loss Off turns it into a rescue. */
TEST(family_story_danger_rules)
{
    int a, k, i;
    fresh();
    family_loss_set(1);
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    CHECK(a >= 0 && k >= 0);
    CHECK(!family_story_danger(FAMDIS_ILLNESS, playas_avatar()));        /* never the avatar */
    CHECK(!family_story_danger(FAMDIS_ILLNESS, 31999));                  /* nobody there */
    CHECK(!family_story_danger(FAMDIS_NONE, a));
    /* a minor in story danger pulls through, every time (no 1-in-3 roll) */
    for (i = 0; i < 12; i++) {
        CHECK(family_story_danger(FAMDIS_DEMON, k));
        CHECK(family_disaster_is_story());
        CHECK_EQ(family_disaster_daily(), 0);
        CHECK_EQ(family_count(), 2);
    }
    CHECK(!family_disaster_is_story());
    /* care in the warning day saves an adult */
    CHECK(family_story_danger(FAMDIS_ILLNESS, a));
    family_care(a);
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_count(), 2);
    /* nobody cared (a different adult, no care today): lost, off-screen, with a memorial */
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 8u, "Cal", PRONOUN_HE);
    CHECK(a >= 0);
    CHECK_EQ(family_count(), 3);
    CHECK(family_story_danger(FAMDIS_DEMON, a));
    CHECK_EQ(family_memorial_count(), 0);
    CHECK_EQ(family_disaster_daily(), 1);
    CHECK_EQ(family_memorial_count(), 1);
    CHECK_EQ(family_count(), 2);
    /* a scene can save them before the day ends */
    CHECK(family_story_danger(FAMDIS_ILLNESS, k));
    CHECK(!family_disaster_rescue(a));                                   /* not their danger */
    CHECK(family_disaster_rescue(k));
    CHECK_EQ(family_disaster_pending(), FAMDIS_NONE);
    CHECK_EQ(family_disaster_target(), -1);
    CHECK(!family_disaster_rescue(k));
    /* Loss off: the story danger still plays, as a rescue; a random one is still dropped */
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 9u, "Ben", PRONOUN_HE);
    CHECK(a >= 0);
    family_loss_set(0);
    CHECK(family_story_danger(FAMDIS_ILLNESS, a));
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_disaster_pending(), FAMDIS_NONE);
    CHECK_EQ(family_count(), 3);
    CHECK_EQ(family_memorial_count(), 1);                                /* nobody new lost */
    CHECK(family_disaster_start(FAMDIS_DEMON, a));                       /* random: dropped quietly */
    CHECK(!family_disaster_is_story());
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_count(), 3);
    family_loss_set(1);
}

TEST(family_story_danger_callbacks)
{
    int a;
    fresh();
    family_loss_set(1);
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    CHECK(a >= 0);
    side_callback(CB_FAM_DANGER_KIND, 0);
    CHECK_EQ(vm_var(0), FAMDIS_NONE);
    side_callback(CB_FAM_DANGER_TARGET, 0);
    CHECK_EQ(vm_var(0), -1);
    side_callback(CB_FAM_DANGER, 0);                                     /* an empty ARG is harmless */
    CHECK_EQ(vm_var(0), 0);
    side_callback(CB_FAM_DANGER, FAMDIS_FIRE | (a << 4));
    CHECK_EQ(vm_var(0), 1);
    side_callback(CB_FAM_DANGER_KIND, 0);
    CHECK_EQ(vm_var(0), FAMDIS_FIRE);
    side_callback(CB_FAM_DANGER_TARGET, 0);
    CHECK_EQ(vm_var(0), a);
    side_callback(CB_FAM_DANGER, FAMDIS_STORM | (a << 4));               /* one at a time */
    CHECK_EQ(vm_var(0), 0);
    side_callback(CB_FAM_RESCUE, a + 1);
    CHECK_EQ(vm_var(0), 0);
    side_callback(CB_FAM_RESCUE, a);
    CHECK_EQ(vm_var(0), 1);
    side_callback(CB_FAM_DANGER_KIND, 0);
    CHECK_EQ(vm_var(0), FAMDIS_NONE);
}

TEST(family_help_callback)
{
    int a;
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    CHECK(a >= 0);
    side_callback(CB_LIFE_HELP, a);                                  /* bond 3: they decline */
    CHECK_EQ(vm_var(0), 0);
    family_bond_add(a, 3);
    side_callback(CB_LIFE_HELP, a);
    CHECK_EQ(vm_var(0), 1);
    CHECK_EQ(family_away_id(), a);
    side_callback(CB_LIFE_HELP, 0);                                  /* an empty ARG is harmless */
    CHECK_EQ(vm_var(0), 0);
}

TEST(family_bond_events)
{
    int a, b, pet, m0;
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    pet = family_pool_add(FAMROLE_PET, LIFE_ADULT, 7u, "Rex", PRONOUN_IT);
    CHECK(a >= 0 && b >= 0 && pet >= 0);
    CHECK(!family_squabble_start(a, pet));                          /* pets do not squabble */
    CHECK(!family_squabble_start(a, a));
    m0 = family_mood(b);
    CHECK(family_squabble_start(a, b));
    CHECK(family_squabble_pending());
    CHECK(!family_squabble_start(a, b));                            /* one at a time */
    CHECK(family_mood(b) < m0);
    family_freewill_set(FAMILY_WILL_NORMAL);
    CHECK_EQ(family_events_daily(), 1);                             /* the day after: they make up */
    CHECK(!family_squabble_pending());
    CHECK(family_mood(b) > m0 - 3);
    family_freewill_set(FAMILY_WILL_OFF);
    CHECK(family_squabble_start(a, b));
    CHECK_EQ(family_events_daily(), 0);                             /* Off: no events, pending dropped */
    CHECK(!family_squabble_pending());
}

TEST(family_helpers)
{
    int a, k, b;
    uint32_t m0;
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    b = family_pool_add(FAMROLE_CHILD, LIFE_BABY, 8u, "Bo", PRONOUN_THEY);
    CHECK(a >= 0 && k >= 0 && b >= 0);
    CHECK_EQ(family_help_do(a), 0);                                 /* bond 3: not yet */
    family_bond_add(a, 2); family_bond_add(k, 2); family_bond_add(b, 2);
    m0 = doomo_town.money;
    CHECK_EQ(family_help_do(a), 1);
    CHECK(doomo_town.money > m0);                                   /* an adult earns */
    CHECK_EQ(family_help_do(k), 2);                                 /* a child leaves a gift */
    CHECK_EQ(family_help_do(b), 3);                                 /* a baby smiles, nothing else */
    family_freewill_set(FAMILY_WILL_OFF);
    CHECK_EQ(family_help_daily(), 0);
}

TEST(family_away_helping)
{
    int a, k, i, back = 0;
    uint32_t m0;
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    CHECK(a >= 0 && k >= 0);
    CHECK_EQ(family_away_id(), -1);
    CHECK(!family_away_start(a));                                   /* bond 3: not yet */
    family_bond_add(a, 4); family_bond_add(k, 4);
    CHECK(!family_away_start(k));                                   /* a child never leaves */
    CHECK(family_away_start(a));
    CHECK_EQ(family_away_id(), a);
    CHECK(!family_away_start(a));                                   /* one trip at a time */
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    m0 = doomo_town.money;
    for (i = 0; i < 40 && !back; i++) { back = family_away_return(); family_away_start(a); if (back) break; }
    CHECK(back || doomo_town.money > m0 || family_away_id() == a);
    /* the daily pass: leave one day, home the next */
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    family_bond_add(a, 12);
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    doomo_town.mode = TOWN_FREEPLAY;                                 /* no story wait */
    for (i = 0; i < 400 && family_away_id() < 0; i++) family_help_daily();
    CHECK_EQ(family_away_id(), a);
    CHECK_EQ(family_help_daily(), 1);                               /* the next day: home with something */
    CHECK_EQ(family_away_id(), -1);
    /* a trip does not survive Off, and a lost member brings nothing */
    CHECK(family_away_start(a));
    family_freewill_set(FAMILY_WILL_OFF);
    CHECK_EQ(family_help_daily(), 0);
    CHECK_EQ(family_away_id(), -1);
    family_freewill_set(FAMILY_WILL_NORMAL);
    CHECK(family_away_start(a));
    family_lose(a, FAMLOSS_ILLNESS);
    CHECK_EQ(family_away_return(), 0);
}

TEST(family_helping_trip_does_not_decay_bond_or_neglect)
{
    int a, i, neglect;
    const FamilyMember *m;
    fresh();
    doomo_town.mode = TOWN_FREEPLAY;
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    CHECK(a >= FAMILY_POOL_FIRST);
    if (a < FAMILY_POOL_FIRST) return;
    family_bond_add(a, 2);
    CHECK_EQ(family_bond(a), 5);
    for (i = 0; i < 2; i++) family_loss_daily();
    m = family_find(a);
    CHECK(m != NULL);
    if (!m) return;
    neglect = m->flags & FAMILY_FL_NEGLECT;
    CHECK(family_away_start(a));
    family_freewill_set(FAMILY_WILL_NORMAL);
    sim_s.rng.s = 2; /* would decay bond at home */
    family_freewill_daily();
    CHECK_EQ(family_bond(a), 5);
    CHECK_EQ(family_loss_daily(), 0);
    m = family_find(a);
    CHECK(m != NULL);
    if (!m) return;
    CHECK_EQ(m->flags & FAMILY_FL_NEGLECT, neglect);
    CHECK(family_away_return());
    CHECK_EQ(family_away_id(), -1);
    sim_s.rng.s = 2;
    family_freewill_daily();
    CHECK_EQ(family_bond(a), 4); /* ordinary at-home decay resumes */
}

TEST(family_away_trip_survives_life_chunk_and_cannot_follow_reused_id)
{
    static uint8_t wire[SAVE_EXT_MAX_LIFE];
    uint8_t section[FAMILY_SZ_WORST];
    const DoomoSaveExt *life = doomo_save_ext_life;
    uint32_t n;
    int a, k, fresh_id;
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    CHECK(a >= FAMILY_POOL_FIRST && k >= FAMILY_POOL_FIRST);
    if (a < FAMILY_POOL_FIRST || k < FAMILY_POOL_FIRST) return;
    family_bond_add(a, 12);
    CHECK(family_away_start(a));
    n = family_save(section, sizeof section);
    CHECK_EQ_U(n, FAMILY_SEC_HEAD + 16u);
    CHECK_EQ(section[FAMILY_SEC_HEAD + 5], 1);
    CHECK_EQ(section[FAMILY_SEC_HEAD + 13], 0);
    n = life->write(wire, sizeof wire);
    CHECK(n > 0);
    life->reset();
    CHECK_EQ(family_away_id(), -1);
    CHECK(life->read(wire, n, LIFE_CHUNK_VERSION));
    CHECK_EQ(family_away_id(), a);
    CHECK(family_bond(a) >= 5);
    CHECK(!family_help_do(a));
    CHECK(family_away_return());
    CHECK(!family_away_return());
    CHECK_EQ(family_away_id(), -1);
    CHECK(family_away_start(a));
    CHECK(family_remove(a));
    CHECK_EQ(family_away_id(), -1);
    fresh_id = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 7u, "Rin", PRONOUN_THEY);
    CHECK_EQ(fresh_id, a);
    CHECK(!family_away_return());

    /* A malformed optional trip marker must not discard the family. */
    CHECK(family_load(section, FAMILY_SEC_HEAD + 16u));
    CHECK_EQ(family_away_id(), a);
    section[FAMILY_SEC_HEAD + 13] = 1;
    CHECK(family_load(section, FAMILY_SEC_HEAD + 16u));
    CHECK_EQ(family_away_id(), -1);
    CHECK_EQ(family_count(), 2);
    section[FAMILY_SEC_HEAD + 5] = 0;
    CHECK(family_load(section, FAMILY_SEC_HEAD + 16u)); /* child cannot leave */
    CHECK_EQ(family_away_id(), -1);
    section[FAMILY_SEC_HEAD + 13] = 0;
    CHECK(family_load(section, FAMILY_SEC_HEAD + 16u)); /* legacy zero bytes */
    CHECK_EQ(family_away_id(), -1);
}

TEST(family_helpers_wait_for_the_story)
{
    int a, i, n = 0;
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    CHECK(a >= 0);
    family_bond_add(a, 12);
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    doomo_town.mode = TOWN_STORY;                                    /* the story is not cleared */
    for (i = 0; i < 300; i++) n += family_help_daily();
    CHECK_EQ(n, 0);
    doomo_town.mode = TOWN_FREEPLAY;                                 /* free play: no wait */
    for (i = 0; i < 300; i++) n += family_help_daily();
    CHECK(n > 0);
}

TEST(family_close_to_housemate)
{
    int a, k, b;
    fresh();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    b = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 8u, "Bo", PRONOUN_THEY);
    CHECK(a >= 0 && k >= 0 && b >= 0);
    CHECK_EQ(family_close_id(a), -1);                               /* bond 3: nobody yet */
    CHECK(family_close_line(a) == NULL);
    family_bond_add(a, 6); family_bond_add(k, 6);                   /* both 9 */
    CHECK_EQ(family_close_id(a), k);
    CHECK_EQ(family_close_id(k), a);
    CHECK_EQ(family_close_id(b), -1);                               /* b is still a stranger */
    CHECK(strcmp(family_close_line(a), "Close to Pip") == 0);
    family_bond_add(b, 10);                                         /* b at 13 */
    CHECK_EQ(family_close_id(a), b);                                /* higher combined bond wins */
    CHECK_EQ(family_close_id(-5), -1);
    family_bond_clear();                                            /* nothing saved: a reload starts fresh */
    CHECK_EQ(family_close_id(a), -1);
}

TEST(family_free_play_has_the_full_household_and_play_as_from_day_one)
{
    int i;
    fresh();
    clear_tiers();
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    CHECK_EQ(family_tier(), HOUSEHOLD_TIER_NGPLUS_DONE);
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T2);
    for (i = 0; i < HOUSEHOLD_CAP_FULL_T2; i++)
        CHECK(family_add(PLAYAS_ID_FAMILY_FIRST + i, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(!playas_available());                        /* FREE: not before an ending ... */
    unlock_grant_quiet(UL_STORY_END(0));
    CHECK(playas_available());                         /* ... and open once one is reached */
    CHECK(playas_can_be(PLAYAS_ID_FAMILY_FIRST));
    town_new(TOWN_STORY, 31, TOWN_POP_PREMADE);        /* a story island still earns it */
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T0);
    CHECK(!playas_available());
}

/* ---- F5 pets, F6 a resident's death and the memorial's flowers (2026-11-04) --------- */
static int first_free_play_adult(void)
{
    int id;
    for (id = 0; id < DOOMO_MAX_RESIDENTS; id++) {
        DoomoResident *r = town_res(id);
        if (r && r->status == RES_ALIVE && !(r->flags & RF_STORY_NPC) && roster_stage(id) == LIFE_ADULT) return id;
    }
    return -1;
}

static void fresh_free_play(void)
{
    town_new(TOWN_FREEPLAY, 31, TOWN_POP_PREMADE);
    sim_init();
    family_clear();
    family_loss_clear();
    family_loss_set(1);
}

static int add_adult_helper(void)
{
    int id = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    family_bond_add(id, 2);
    return id;
}

TEST(family_close_pool_members_choose_friendly_time_together)
{
    int a, b, ma, mb;
    fresh_free_play();
    a = add_adult_helper();
    b = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 6u, "Ben", PRONOUN_HE);
    CHECK(a >= FAMILY_POOL_FIRST && b >= FAMILY_POOL_FIRST);
    if (a < FAMILY_POOL_FIRST || b < FAMILY_POOL_FIRST) return;
    family_bond_add(a, 5);
    family_bond_add(b, 5);
    ma = family_mood(a); mb = family_mood(b);
    family_freewill_set(FAMILY_WILL_NORMAL);
    sim_s.rng.s = 3224; /* 20% then 1%: a pair event, not a confidence */
    CHECK_EQ(family_events_daily(), 1);
    CHECK(!family_squabble_pending());
    CHECK_EQ(family_mood(a), ma + 2);
    CHECK_EQ(family_mood(b), mb + 2);
    family_bond_add(a, -15);
    sim_s.rng.s = 3224;
    CHECK_EQ(family_events_daily(), 1);
    CHECK(family_squabble_pending());
}

TEST(family_mixed_housemates_can_enjoy_time_together)
{
    int a, b, ma, mb, edges, social;
    fresh_free_play();
    a = adult_open(0);
    b = add_adult_helper();
    CHECK(a >= 0 && b >= FAMILY_POOL_FIRST);
    if (a < 0 || b < FAMILY_POOL_FIRST) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    family_bond_add(a, 5);
    family_bond_add(b, 3);
    ma = family_mood(a); mb = family_mood(b);
    edges = doomo_town.edge_count;
    town_res(a)->stat[STAT_SOCIAL] = 50;
    social = town_res(a)->stat[STAT_SOCIAL];
    family_freewill_set(FAMILY_WILL_NORMAL);
    sim_s.rng.s = 3224;
    CHECK_EQ(family_events_daily(), 1);
    CHECK(!family_squabble_pending());
    CHECK_EQ(family_mood(a), ma + 2);
    CHECK_EQ(family_mood(b), mb + 2);
    CHECK_EQ(doomo_town.edge_count, edges);
    CHECK_EQ(town_res(a)->stat[STAT_SOCIAL], social + 3);
}

TEST(family_friendly_town_event_uses_actual_relationship)
{
    int a, b, ma, mb;
    DoomoEdge *edge;
    fresh_free_play();
    a = adult_open(0);
    b = a < 0 ? -1 : adult_open(a + 1);
    CHECK(a >= 0 && b >= 0);
    if (a < 0 || b < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    edge = rel_get_or_add(a, b);
    CHECK(edge != NULL);
    if (!edge) return;
    edge->value = 60;
    town_res(a)->stat[STAT_SOCIAL] = town_res(b)->stat[STAT_SOCIAL] = 50;
    ma = family_mood(a); mb = family_mood(b);
    family_freewill_set(FAMILY_WILL_NORMAL);
    sim_s.rng.s = 3224;
    CHECK_EQ(family_events_daily(), 1);
    CHECK(!family_squabble_pending());
    CHECK_EQ(rel_value(a, b), 61);
    CHECK_EQ(town_res(a)->stat[STAT_SOCIAL], 53);
    CHECK_EQ(town_res(b)->stat[STAT_SOCIAL], 53);
    CHECK_EQ(family_mood(a), ma + 2);
    CHECK_EQ(family_mood(b), mb + 2);
}

TEST(family_social_events_wait_for_members_and_do_not_follow_reused_ids)
{
    int a, b, replacement, mood;
    fresh_free_play();
    a = add_adult_helper();
    b = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 6u, "Ben", PRONOUN_HE);
    CHECK(a >= FAMILY_POOL_FIRST && b >= FAMILY_POOL_FIRST);
    if (a < FAMILY_POOL_FIRST || b < FAMILY_POOL_FIRST) return;
    CHECK(family_away_start(a));
    CHECK(!family_squabble_start(a, b));
    CHECK(family_away_cancel(a));
    CHECK(family_squabble_start(a, b));
    CHECK(family_away_start(a));
    mood = family_mood(b);
    CHECK_EQ(family_events_daily(), 0);
    CHECK(family_squabble_pending());
    CHECK_EQ(family_mood(b), mood);
    CHECK(family_away_cancel(a));
    CHECK_EQ(family_events_daily(), 1);
    CHECK(!family_squabble_pending());
    CHECK(family_mood(b) > mood);
    CHECK(family_squabble_start(a, b));
    CHECK(family_remove(a));
    CHECK(!family_squabble_pending());
    replacement = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 9u, "New", PRONOUN_THEY);
    CHECK_EQ(replacement, a);
    CHECK(!family_squabble_pending());
}

TEST(family_social_events_refuse_absent_town_residents)
{
    int a, b;
    fresh_free_play();
    a = adult_open(0);
    b = a < 0 ? -1 : adult_open(a + 1);
    CHECK(a >= 0 && b >= 0);
    if (a < 0 || b < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    town_res(a)->flags |= RF_TRAVELER;
    CHECK(!family_squabble_start(a, b));
    town_res(a)->flags &= ~RF_TRAVELER;
    CHECK(family_squabble_start(a, b));
    town_res(a)->flags |= RF_TRAVELER;
    CHECK_EQ(family_events_daily(), 0);
    CHECK(family_squabble_pending());
    town_res(a)->flags &= ~RF_TRAVELER;
    CHECK_EQ(family_events_daily(), 1);
    CHECK(!family_squabble_pending());
}

TEST(family_reconciliation_restores_social_needs_only_when_present)
{
    int a, b, edges;
    fresh_free_play();
    a = adult_open(0);
    b = a < 0 ? -1 : adult_open(a + 1);
    CHECK(a >= 0 && b >= 0);
    if (a < 0 || b < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    town_res(a)->flags &= (uint8_t)~RF_TRAVELER;
    town_res(b)->flags &= (uint8_t)~RF_TRAVELER;
    town_res(a)->stat[STAT_SOCIAL] = 40;
    town_res(b)->stat[STAT_SOCIAL] = 60;
    edges = doomo_town.edge_count;
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    CHECK(family_squabble_start(a, b));
    town_res(b)->flags |= RF_TRAVELER;
    CHECK_EQ(family_events_daily(), 0);
    CHECK_EQ(town_res(a)->stat[STAT_SOCIAL], 40);
    CHECK_EQ(town_res(b)->stat[STAT_SOCIAL], 60);
    town_res(b)->flags &= (uint8_t)~RF_TRAVELER;
    CHECK_EQ(family_events_daily(), 1);
    CHECK_EQ(town_res(a)->stat[STAT_SOCIAL], 42);
    CHECK_EQ(town_res(b)->stat[STAT_SOCIAL], 62);
    CHECK_EQ(doomo_town.edge_count, edges);
    CHECK(!family_squabble_pending());
}

TEST(family_random_disaster_skips_away_helper)
{
    int away, home;
    fresh_free_play();
    away = add_adult_helper();
    CHECK(away >= FAMILY_POOL_FIRST);
    CHECK(family_away_start(away));
    sim_s.rng.s = 2;                         /* a warning roll, followed by candidate index zero */
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_disaster_pending(), FAMDIS_NONE);
    home = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 6u, "Ben", PRONOUN_HE);
    CHECK(home >= FAMILY_POOL_FIRST);
    sim_s.rng.s = 2;
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_disaster_target(), home);
    CHECK_EQ(family_away_id(), away);
}

TEST(family_disaster_does_not_transfer_to_reused_member)
{
    int id, replacement;
    fresh_free_play();
    id = add_adult_helper();
    CHECK(id >= FAMILY_POOL_FIRST);
    if (id < FAMILY_POOL_FIRST) return;
    CHECK(family_story_danger(FAMDIS_ILLNESS, id));
    CHECK(family_remove(id));
    CHECK_EQ(family_disaster_target(), -1);
    CHECK(!family_disaster_is_story());
    replacement = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 9u, "New", PRONOUN_THEY);
    CHECK_EQ(replacement, id);
    CHECK(!family_disaster_rescue(replacement));
    CHECK(family_find(replacement) != NULL);
}

TEST(family_random_disaster_skips_travelling_resident)
{
    int id, home;
    fresh_free_play();
    id = adult_open(0);
    CHECK(id >= 0);
    if (id < 0) return;
    CHECK(family_add(id, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    town_res(id)->flags |= RF_TRAVELER;
    sim_s.rng.s = 2;
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_disaster_target(), -1);
    home = add_adult_helper();
    CHECK(home >= FAMILY_POOL_FIRST);
    sim_s.rng.s = 2;
    CHECK_EQ(family_disaster_daily(), 0);
    CHECK_EQ(family_disaster_target(), home);
}

TEST(family_warning_blocks_trip_until_rescued)
{
    int id;
    fresh_free_play();
    id = add_adult_helper();
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK(family_disaster_start(FAMDIS_ILLNESS, id));
    CHECK(!family_away_start(id));
    CHECK_EQ(family_away_id(), -1);
    CHECK(!family_disaster_rescue(id + 1));
    CHECK_EQ(family_disaster_target(), id);
    CHECK(family_disaster_rescue(id));
    CHECK_EQ(family_disaster_target(), -1);
    CHECK(family_away_start(id));
}

TEST(family_warning_excludes_departures_from_helper_count)
{
    int id;
    fresh_free_play();
    id = add_adult_helper();
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK(family_disaster_start(FAMDIS_ILLNESS, id));
    CHECK_EQ(family_helper_count(1), 0);
    CHECK_EQ(family_helper_count(0), 1);
}

TEST(family_warning_excludes_departures_from_helper_pick)
{
    int id;
    fresh_free_play();
    id = add_adult_helper();
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK(family_disaster_start(FAMDIS_ILLNESS, id));
    CHECK_EQ(family_helper_pick(1), -1);
    CHECK_EQ(family_helper_pick(0), id);
}

TEST(family_warning_turns_called_trip_into_immediate_help)
{
    int id;
    uint32_t money;
    fresh_free_play();
    id = add_adult_helper();
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK(family_story_danger(FAMDIS_ILLNESS, id));
    money = doomo_town.money;
    CHECK(family_help_call(id));
    CHECK_EQ(family_away_id(), -1);
    CHECK(doomo_town.money > money);
    CHECK_EQ(family_disaster_target(), id);
}

TEST(family_warning_turns_daily_trip_into_immediate_help)
{
    int id;
    uint32_t money;
    fresh_free_play();
    id = add_adult_helper();
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK(family_disaster_start(FAMDIS_ILLNESS, id));
    sim_s.rng.s = 2;                         /* the daily help roll succeeds */
    money = doomo_town.money;
    CHECK(family_help_daily());
    CHECK_EQ(family_away_id(), -1);
    CHECK(doomo_town.money > money);
    CHECK_EQ(family_disaster_target(), id);
}

TEST(family_existing_trip_pays_out_with_story_warning)
{
    static uint8_t wire[SAVE_EXT_MAX_LIFE];
    const DoomoSaveExt *life = doomo_save_ext_life;
    uint32_t size, money;
    int id;
    fresh_free_play();
    id = add_adult_helper();
    CHECK(id >= FAMILY_POOL_FIRST);
    CHECK(family_away_start(id));
    size = life->write(wire, sizeof wire);
    CHECK(size > 0);
    life->reset();
    CHECK(life->read(wire, size, LIFE_CHUNK_VERSION));
    CHECK_EQ(family_away_id(), id);
    CHECK(family_story_danger(FAMDIS_FIRE, id));
    CHECK(family_disaster_is_story());
    sim_s.rng.s = 12345;                     /* this return pays Hell-Bucks */
    money = doomo_town.money;
    CHECK(family_help_daily());
    CHECK_EQ(family_away_id(), -1);
    CHECK(doomo_town.money > money);
    CHECK_EQ(family_disaster_target(), id);
    CHECK(!family_away_return());
    CHECK(family_disaster_rescue(id));
}

TEST(family_closeness_uses_real_resident_relationships)
{
    int a, b, c, pool;
    DoomoEdge *edge;
    fresh_free_play();
    a = adult_open(0);
    b = a < 0 ? -1 : adult_open(a + 1);
    c = b < 0 ? -1 : adult_open(b + 1);
    CHECK(a >= 0 && b >= 0 && c >= 0);
    if (a < 0 || b < 0 || c < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(c, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    if (!family_find(a) || !family_find(b) || !family_find(c)) return;
    family_bond_add(a, 12); family_bond_add(b, 12); family_bond_add(c, 12);
    edge = rel_get_or_add(a, b); CHECK(edge != NULL); if (!edge) return; edge->value = -80;
    edge = rel_get_or_add(a, c); CHECK(edge != NULL); if (!edge) return; edge->value = 10;
    CHECK_EQ(family_close_id(a), -1);
    edge->value = 70;
    family_bond_add(a, -15); family_bond_add(c, -15);
    CHECK_EQ(family_close_id(a), c);
    CHECK_EQ(family_close_id(c), a);
    edge = rel_get_or_add(a, b); CHECK(edge != NULL); if (!edge) return; edge->value = 90;
    CHECK_EQ(family_close_id(a), b);
    town_res(b)->status = RES_DEAD;
    CHECK_EQ(family_close_id(a), c);
    CHECK_EQ(family_close_id(b), -1);
    town_res(c)->status = RES_GHOST;
    CHECK_EQ(family_close_id(a), c);
    pool = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 7u, "Poppy", PRONOUN_THEY);
    CHECK(pool >= FAMILY_POOL_FIRST);
    if (pool >= FAMILY_POOL_FIRST) {
        family_bond_add(pool, 12);
        CHECK_EQ(family_close_id(pool), -1);
        CHECK_EQ(family_close_id(a), c);
    }
}

TEST(family_helpers_recheck_availability_at_every_entry)
{
    int a, b, k, items;
    uint32_t money;
    fresh_free_play();
    a = adult_open(0);
    b = a < 0 ? -1 : adult_open(a + 1);
    CHECK(a >= 0 && b >= 0);
    if (a < 0 || b < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    CHECK(k >= FAMILY_POOL_FIRST);
    if (k < FAMILY_POOL_FIRST || !family_find(a) || !family_find(b)) return;
    family_bond_add(a, 12); family_bond_add(b, 12); family_bond_add(k, 12);
    town_res(b)->status = RES_POSSESSED;
    CHECK_EQ(family_helper_count(0), 2);
    CHECK_EQ(family_helper_count(1), 1);
    CHECK(!family_help_do(b)); CHECK(!family_away_start(b));
    CHECK(family_away_start(a));
    CHECK_EQ(family_helper_count(0), 1);
    CHECK_EQ(family_helper_count(1), 0);
    CHECK_EQ(family_helper_pick(0), k);
    money = doomo_town.money; items = inv_total();
    CHECK(!family_help_call(a)); CHECK(!family_help_do(a));
    CHECK_EQ(doomo_town.money, money); CHECK_EQ(inv_total(), items);
    town_res(a)->status = RES_DEAD;
    CHECK(!family_away_return()); CHECK_EQ(family_away_id(), -1);
    CHECK_EQ(doomo_town.money, money); CHECK_EQ(inv_total(), items);
    town_res(a)->status = RES_GHOST;
    CHECK(family_away_start(a)); CHECK(family_away_return());
    CHECK_EQ(family_away_id(), -1);
    CHECK_EQ(family_help_do(k), 2);
}

TEST(family_autonomy_shares_care_and_respects_away)
{
    int a, k, p, kb, pb;
    fresh_free_play();
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    k = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_HE);
    p = family_pool_add(FAMROLE_PET, LIFE_ADULT, 7u, "Rex", PRONOUN_IT);
    CHECK(a >= 0 && k >= 0 && p >= 0);
    if (a < 0 || k < 0 || p < 0) return;
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    kb = family_bond(k); pb = family_bond(p);
    CHECK_EQ(family_freewill_daily(), 2);
    CHECK_EQ(family_find(k)->spare, 1);
    CHECK_EQ(family_find(p)->spare, 1);
    CHECK(family_bond(k) <= kb && family_bond(p) <= pb);
    family_loss_daily();
    family_bond_add(a, 12);
    CHECK(family_away_start(a));
    CHECK_EQ(family_freewill_daily(), 0);
    CHECK_EQ(family_find(k)->spare, 0);
    CHECK_EQ(family_find(p)->spare, 0);
    CHECK_EQ(family_away_id(), a);
}

TEST(family_autonomy_matches_actual_need_and_caregiver)
{
    int a, b, dead, s, avatar_bond;
    DoomoEdge *edge;
    fresh_free_play();
    a = adult_open(0);
    b = a < 0 ? -1 : adult_open(a + 1);
    dead = b < 0 ? -1 : adult_open(b + 1);
    CHECK(a >= 0 && b >= 0 && dead >= 0);
    if (a < 0 || b < 0 || dead < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    CHECK(family_add(dead, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    if (!family_find(a) || !family_find(b) || !family_find(dead)) return;
    for (s = 0; s < STAT_COUNT; s++) {
        town_res(a)->stat[s] = 100;
        town_res(b)->stat[s] = 100;
        town_res(dead)->stat[s] = 0;
    }
    town_res(a)->stat[STAT_CORRUPTION] = 0;
    town_res(b)->stat[STAT_CORRUPTION] = 0;
    town_res(b)->stat[STAT_HYGIENE] = 1;
    town_res(b)->stat[STAT_ENERGY] = 10;
    town_res(dead)->status = RES_DEAD;
    edge = rel_get_or_add(a, b);
    CHECK(edge != NULL);
    if (!edge) return;
    edge->value = 0;
    avatar_bond = rel_value(b, playas_slot());
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    CHECK_EQ(family_freewill_daily(), 1);
    CHECK_EQ(town_res(b)->stat[STAT_HYGIENE], 16);
    CHECK_EQ(town_res(b)->stat[STAT_ENERGY], 10);
    CHECK_EQ(town_res(b)->stat[STAT_SOCIAL], 100);
    CHECK_EQ(town_res(a)->stat[STAT_CORRUPTION], 0);
    CHECK_EQ(family_find(dead)->spare, 0);
    CHECK_EQ(rel_value(a, b), 1);
    CHECK_EQ(rel_value(b, playas_slot()), avatar_bond);
}

TEST(family_autonomy_can_help_both_capable_adults_on_the_same_day)
{
    int a, b, i;
    fresh_free_play();
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 6u, "Pip", PRONOUN_HE);
    CHECK(a >= 0 && b >= 0);
    if (a < 0 || b < 0) return;
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    for (i = 0; i < 8; i++) {
        /* Both are eligible to help. A repeated random pick of the
         * same caregiver must not block the other person's turn. */
        CHECK_EQ(family_freewill_daily(), 2);
        CHECK_EQ(family_find(a)->spare, 1);
        CHECK_EQ(family_find(b)->spare, 1);
        family_loss_daily();
    }
    family_care(b);
    CHECK_EQ(family_freewill_daily(), 1);
    CHECK_EQ(family_find(a)->spare, 1);
}

TEST(family_autonomy_prioritizes_live_child_age_on_tied_needs)
{
    int a, b, child, i, s, ids[3];
    fresh_free_play();
    a = adult_open(0);
    b = a < 0 ? -1 : adult_open(a + 1);
    child = b < 0 ? -1 : adult_open(b + 1);
    CHECK(a >= 0 && b >= 0 && child >= 0);
    if (a < 0 || b < 0 || child < 0) return;
    ids[0] = a; ids[1] = b; ids[2] = child;
    for (i = 0; i < 3; i++) {
        CHECK(family_add(ids[i], FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
        if (!family_find(ids[i])) return;
        for (s = 0; s < STAT_COUNT; s++) town_res(ids[i])->stat[s] = 100;
        town_res(ids[i])->stat[STAT_CORRUPTION] = 0;
        town_res(ids[i])->stat[STAT_SOCIAL] = 10;
        town_res(ids[i])->flags &= (uint8_t)~RF_TRAVELER;
    }
    resident_set_stage(town_res(child), LIFE_CHILD);
    CHECK_EQ(family_find(child)->stage, LIFE_ADULT);
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    CHECK_EQ(family_freewill_daily(), 2);
    CHECK_EQ(town_res(child)->stat[STAT_SOCIAL], 20);
    CHECK_EQ(town_res(a)->stat[STAT_SOCIAL], 20);
    CHECK_EQ(town_res(b)->stat[STAT_SOCIAL], 10);
}

TEST(family_autonomy_never_fakes_consumable_or_ghost_care)
{
    int a, b, s;
    fresh_free_play();
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = adult_open(0);
    CHECK(a >= 0 && b >= 0);
    if (a < 0 || b < 0) return;
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    if (!family_find(b)) return;
    for (s = 0; s < STAT_COUNT; s++) town_res(b)->stat[s] = 100;
    town_res(b)->stat[STAT_HUNGER] = 1;
    town_res(b)->stat[STAT_HEALTH] = 1;
    town_res(b)->stat[STAT_CORRUPTION] = 0;
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    CHECK_EQ(family_freewill_daily(), 0);
    CHECK_EQ(town_res(b)->stat[STAT_HUNGER], 1);
    CHECK_EQ(town_res(b)->stat[STAT_HEALTH], 1);
    town_res(b)->status = RES_GHOST;
    town_res(b)->stat[STAT_HYGIENE] = 1;
    CHECK_EQ(family_freewill_daily(), 0);
    CHECK_EQ(town_res(b)->stat[STAT_HYGIENE], 1);
}

TEST(family_autonomy_waits_for_travellers_and_the_controlled_member)
{
    int a, b, s;
    fresh_free_play();
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = adult_open(0);
    CHECK(a >= 0 && b >= 0);
    if (a < 0 || b < 0) return;
    CHECK(family_add(b, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    for (s = 0; s < STAT_COUNT; s++) town_res(b)->stat[s] = 100;
    town_res(b)->stat[STAT_CORRUPTION] = 0;
    town_res(b)->stat[STAT_SOCIAL] = 1;
    town_res(b)->flags |= RF_TRAVELER;
    family_care(a);                 /* only the resident needs care */
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    CHECK_EQ(family_freewill_daily(), 0);
    CHECK_EQ(town_res(b)->stat[STAT_SOCIAL], 1);
    CHECK_EQ(family_find(b)->spare, 0);
    town_res(b)->flags &= (uint8_t)~RF_TRAVELER;
    CHECK_EQ(family_freewill_daily(), 1);
    CHECK_EQ(town_res(b)->stat[STAT_SOCIAL], 11);

    fresh_free_play();
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_THEY);
    CHECK(a >= FAMILY_POOL_FIRST && b >= FAMILY_POOL_FIRST);
    family_care(a);
    playas_new_life_arm();
    CHECK(playas_switch(b, PLAYAS_SWITCH_INSTANT));
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    CHECK_EQ(family_freewill_daily(), 0);
    CHECK_EQ(family_find(b)->spare, 0);
}

TEST(family_helpers_do_not_reward_or_dispatch_travellers)
{
    int a, items;
    uint32_t money;
    DoomoRng rng;
    fresh_free_play();
    a = adult_open(0);
    CHECK(a >= 0);
    if (a < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    family_bond_add(a, 12);
    town_res(a)->flags |= RF_TRAVELER;
    money = doomo_town.money; items = inv_total(); rng = doomo_rng;
    CHECK_EQ(family_helper_count(0), 0);
    CHECK_EQ(family_helper_count(1), 0);
    CHECK_EQ(family_helper_pick(1), -1);
    CHECK(!family_help_do(a));
    CHECK(!family_away_start(a));
    CHECK_EQ(family_away_id(), -1);
    CHECK_EQ(doomo_town.money, money);
    CHECK_EQ(inv_total(), items);
    CHECK(!memcmp(&rng, &doomo_rng, sizeof rng));
    town_res(a)->flags &= (uint8_t)~RF_TRAVELER;
    CHECK_EQ(family_helper_count(1), 1);
    CHECK(family_away_start(a));
}

TEST(family_away_cancellation_is_a_saved_nonrewarding_action)
{
    uint8_t before[FAMILY_SZ_WORST], after[FAMILY_SZ_WORST];
    int a, b, items;
    uint32_t money, day, n;
    DoomoRng rng;
    fresh_free_play();
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_THEY);
    CHECK(a >= FAMILY_POOL_FIRST && b >= FAMILY_POOL_FIRST);
    family_bond_add(a, 12);
    CHECK(family_away_ready(a));
    CHECK(!family_away_ready(b));
    CHECK(family_away_start(a));
    CHECK(!family_away_ready(a));
    n = family_save(before, sizeof before);
    CHECK_EQ_U(n, FAMILY_SEC_HEAD + 16u);
    CHECK_EQ(before[FAMILY_SEC_HEAD + 5], 1);
    money = doomo_town.money; items = inv_total(); day = doomo_town.day; rng = doomo_rng;
    CHECK(!family_away_cancel(b));
    CHECK_EQ(family_away_id(), a);
    CHECK(family_away_cancel(a));
    CHECK(!family_away_cancel(a));
    CHECK_EQ(family_away_id(), -1);
    CHECK(!family_away_return());
    CHECK_EQ(doomo_town.money, money);
    CHECK_EQ(inv_total(), items);
    CHECK_EQ(doomo_town.day, day);
    CHECK(!memcmp(&rng, &doomo_rng, sizeof rng));
    CHECK_EQ_U(family_save(after, sizeof after), n);
    CHECK_EQ(after[FAMILY_SEC_HEAD + 5], 0);
    before[FAMILY_SEC_HEAD + 5] = 0;
    CHECK(!memcmp(before, after, n));
    CHECK(family_load(after, n));
    CHECK_EQ(family_away_id(), -1);
    CHECK_EQ(family_count(), 2);
    CHECK_EQ(family_member(0), a);
    CHECK_EQ(family_member(1), b);
}

TEST(family_helper_and_caregiver_age_follow_the_live_resident)
{
    int a, child, items;
    uint32_t money;
    fresh_free_play();
    a = adult_open(0);
    CHECK(a >= 0);
    if (a < 0) return;
    CHECK(family_add(a, FAMROLE_HOUSEMATE, LIFE_ADULT) >= 0);
    child = family_pool_add(FAMROLE_CHILD, LIFE_CHILD, 6u, "Pip", PRONOUN_THEY);
    CHECK(child >= FAMILY_POOL_FIRST);
    family_bond_add(a, 12);
    town_res(a)->flags &= (uint8_t)~RF_TRAVELER;
    resident_set_stage(town_res(a), LIFE_CHILD);
    CHECK_EQ(family_find(a)->stage, LIFE_ADULT); /* the daily roster refresh has not run */
    CHECK(!family_away_ready(a));
    CHECK_EQ(family_helper_count(1), 0);
    CHECK(!family_away_start(a));
    money = doomo_town.money; items = inv_total();
    CHECK_EQ(family_help_do(a), 2);              /* a child's small gift, never an adult wage */
    CHECK_EQ(doomo_town.money, money);
    CHECK_EQ(inv_total(), items + 1);
    family_freewill_set(FAMILY_WILL_SUBCONSCIOUS);
    CHECK_EQ(family_freewill_daily(), 0);
    CHECK_EQ(family_find(child)->spare, 0);
    resident_set_stage(town_res(a), LIFE_ADULT);
    CHECK(family_away_start(a));
    resident_set_stage(town_res(a), LIFE_CHILD);
    items = inv_total();
    CHECK(!family_away_return());
    CHECK_EQ(family_away_id(), -1);
    CHECK_EQ(doomo_town.money, money);
    CHECK_EQ(inv_total(), items);
}

TEST(family_pets_are_real_members_with_needs)
{
    int a, b, p, d, kind;
    fresh_free_play();
    p = family_pool_add(FAMROLE_PET, LIFE_ADULT, 12345u, "Bun", -1);
    CHECK(p >= 0);
    kind = family_pet_kind(p);
    CHECK(kind >= 0 && kind < FAMPET_COUNT);
    CHECK(family_pet_kind_name(kind)[0] != 0);
    CHECK_EQ(family_pet_kind(p), kind);                     /* the same pet, the same kind */
    CHECK_EQ(family_pet_kind(DOOMO_PLAYER_ID), -1);         /* not a member */
    CHECK_STR(family_pet_kind_name(-1), "");
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    CHECK(a >= 0);
    CHECK_EQ(family_pet_kind(a), -1);                       /* a person is no pet */
    CHECK_EQ(family_pet_fed(a), 0);
    CHECK(!family_pet_hungry(a));
    CHECK(!family_pet_tend(a, FAMPET_FEED));                /* feeding a person does nothing */
    CHECK(!family_pet_tend(p, 0) && !family_pet_tend(p, 9));
    /* pets count toward the cap */
    b = family_count();
    CHECK_EQ(b, 2);
    while (family_count() < family_cap()) CHECK(family_pool_add(FAMROLE_PET, LIFE_ADULT, 70u + family_count(), NULL, -1) >= 0);
    CHECK_EQ(family_pool_add(FAMROLE_PET, LIFE_ADULT, 999u, NULL, -1), FAM_ERR_FULL);
    CHECK(family_resident(p, &(DoomoResident){0}) == 0);   /* a pet is not a resident */
    /* its needs: fed 100, hungry from the second untended day, feeding resets it */
    CHECK_EQ(family_pet_fed(p), 100);
    CHECK(!family_pet_hungry(p));
    family_loss_daily();
    CHECK(!family_pet_hungry(p));
    CHECK_EQ(family_pet_fed(p), 85);
    family_loss_daily();
    CHECK(family_pet_hungry(p));
    CHECK_EQ(family_pet_fed(p), 70);
    d = family_bond(p);
    CHECK(family_pet_tend(p, FAMPET_FEED));
    CHECK(!family_pet_hungry(p));
    CHECK_EQ(family_pet_fed(p), 100);
    CHECK(family_bond(p) > d);
    d = family_mood(p);
    CHECK(family_pet_tend(p, FAMPET_PLAY));
    CHECK(family_mood(p) >= d);
}

TEST(family_pet_untended_for_a_week_is_lost_and_remembered)
{
    int p, i;
    fresh_free_play();
    p = family_pool_add(FAMROLE_PET, LIFE_ADULT, 4242u, "Rex", -1);
    CHECK(p >= 0);
    for (i = 0; i < FAMILY_NEGLECT_LOSS - 1; i++) { family_loss_daily(); CHECK(family_find(p) != NULL); }
    CHECK_EQ(family_pet_fed(p), 10);
    family_loss_daily();
    CHECK(family_find(p) == NULL);
    CHECK_EQ(family_memorial_count(), 1);
    CHECK_EQ(family_memorial(0)->cause, FAMLOSS_NEGLECT);
    CHECK_EQ(family_memorial_role(0), FAMROLE_PET);
    /* with Loss off a pet is only ever sad */
    p = family_pool_add(FAMROLE_PET, LIFE_ADULT, 4243u, "Rex", -1);
    CHECK(p >= 0);
    family_loss_set(0);
    for (i = 0; i < 12; i++) family_loss_daily();
    CHECK(family_find(p) != NULL);
    CHECK(family_pet_hungry(p));
    family_loss_set(1);
}

TEST(family_resident_death_in_the_sim_is_remembered)
{
    int id, kid, n;
    fresh_free_play();
    id = first_free_play_adult();
    CHECK(id >= 0);
    if (id < 0) return;
    CHECK(family_add(id, FAMROLE_HOUSEMATE, 0) >= 0);
    CHECK(!family_resident_gone(id));                        /* alive: nothing happens */
    CHECK_EQ(family_count(), 1);
    sim_lay_to_rest(id, DEATH_OLD_AGE);                      /* the sim decides ... */
    CHECK_EQ(town_res(id)->status, RES_DEAD);
    CHECK_EQ(family_count(), 0);                             /* ... the household follows */
    CHECK_EQ(family_memorial_count(), 1);
    CHECK_EQ(family_memorial(0)->id, id);
    CHECK_EQ(family_memorial(0)->cause, FAMLOSS_AGE);
    CHECK_EQ(family_memorial_role(0), FAMROLE_HOUSEMATE);
    {
        char nm[DOOMO_NAME_LEN];
        CHECK(family_memorial_name(0, nm));
        CHECK(strncmp(nm, town_res(id)->name, DOOMO_NAME_LEN) == 0);
    }
    /* a ghost is still home; a death the sim never reported is caught by the daily pass */
    n = id;
    for (id = n + 1; id < DOOMO_MAX_RESIDENTS; id++) {
        DoomoResident *r = town_res(id);
        if (r && r->status == RES_ALIVE && !(r->flags & RF_STORY_NPC) && roster_stage(id) == LIFE_ADULT) break;
    }
    CHECK(id < DOOMO_MAX_RESIDENTS);
    if (id >= DOOMO_MAX_RESIDENTS) return;
    CHECK(family_add(id, FAMROLE_HOUSEMATE, 0) >= 0);
    town_res(id)->status = RES_GHOST;
    CHECK(!family_resident_gone(id));
    CHECK_EQ(family_loss_daily(), 0);
    CHECK_EQ(family_count(), 1);
    town_res(id)->status = RES_DEAD;
    town_res(id)->death_cause = DEATH_MONSTER;
    CHECK_EQ(family_loss_daily(), 1);
    CHECK_EQ(family_count(), 0);
    CHECK_EQ(family_memorial(0)->cause, FAMLOSS_DEMON);
    /* a resident who left the island only "moved away" */
    for (n = id + 1; n < DOOMO_MAX_RESIDENTS; n++) {
        DoomoResident *r = town_res(n);
        if (r && r->status == RES_ALIVE && !(r->flags & RF_STORY_NPC) && roster_stage(n) == LIFE_ADULT) break;
    }
    if (n < DOOMO_MAX_RESIDENTS) {
        CHECK(family_add(n, FAMROLE_SIBLING, 0) >= 0);
        town_res(n)->status = RES_EMPTY;
        CHECK_EQ(family_loss_daily(), 1);
        CHECK_EQ(family_memorial(0)->cause, FAMLOSS_GONE);
    }
    /* a minor resident is never shown dying (R5): the sim's death reads as moving away */
    kid = -1;
    for (n = 0; n < DOOMO_MAX_RESIDENTS; n++) {
        DoomoResident *r = town_res(n);
        if (r && r->status == RES_ALIVE && !(r->flags & RF_STORY_NPC) && n != DOOMO_PLAYER_ID &&
            family_find(n) == NULL) { kid = n; break; }
    }
    CHECK(kid >= 0);
    if (kid >= 0) {
        resident_set_stage(town_res(kid), LIFE_CHILD);
        CHECK(family_add(kid, FAMROLE_CHILD, 0) >= 0);
        town_res(kid)->status = RES_DEAD;
        town_res(kid)->death_cause = DEATH_MONSTER;
        CHECK_EQ(family_loss_daily(), 1);
        CHECK_EQ(family_memorial(0)->cause, FAMLOSS_GONE);
    }
}

TEST(family_memorial_flowers_save_and_old_saves_read_zero)
{
    int a, b, k;
    uint8_t sec[FAMILY_LOSS_SZ_WORST], old[FAMILY_LOSS_SZ_WORST];
    uint32_t len;
    fresh_free_play();
    a = family_pool_add(FAMROLE_SIBLING, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    b = family_pool_add(FAMROLE_PET, LIFE_ADULT, 6u, "Bun", -1);
    CHECK(a >= 0 && b >= 0);
    CHECK(family_lose(a, FAMLOSS_ILLNESS));
    CHECK(family_lose(b, FAMLOSS_ILLNESS));                  /* memorial 0 = Bun (newest), 1 = Ann */
    CHECK_EQ(family_memorial_flowers(0), 0);
    CHECK_EQ(family_memorial_flowers(7), 0);                 /* a bad index is 0, not a crash */
    CHECK(!family_memorial_leave_flowers(7));
    for (k = 0; k < FAMILY_MEM_FLOWERS_MAX; k++) CHECK(family_memorial_leave_flowers(1));
    CHECK(!family_memorial_leave_flowers(1));                /* covered already */
    CHECK_EQ(family_memorial_flowers(1), FAMILY_MEM_FLOWERS_MAX);
    CHECK_EQ(family_memorial_flowers(0), 0);                 /* the other is untouched */
    CHECK(family_memorial_leave_flowers(0));
    len = family_loss_save(sec, sizeof(sec));
    CHECK(len > 0);
    family_loss_clear();
    CHECK(family_loss_load(sec, len));
    CHECK_EQ(family_memorial_count(), 2);
    CHECK_EQ(family_memorial_flowers(0), 1);
    CHECK_EQ(family_memorial_flowers(1), FAMILY_MEM_FLOWERS_MAX);
    /* a save from before the flowers has zeros there; garbage there is clamped */
    memcpy(old, sec, len);
    old[2 + 6] = 0; old[2 + 8 + 6] = 0;
    CHECK(family_loss_load(old, len));
    CHECK_EQ(family_memorial_flowers(0), 0);
    CHECK_EQ(family_memorial_flowers(1), 0);
    old[2 + 6] = 200;
    CHECK(family_loss_load(old, len));
    CHECK_EQ(family_memorial_flowers(1), FAMILY_MEM_FLOWERS_MAX);
}

/* ---- F4: family events: birthdays, the welcome party, the growing-up countdown --------- */
TEST(family_growing_up_is_a_family_event)
{
    int a, kid, pet, n0, mood_a, mood_kid;
    fresh_free_play();
    a = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    kid = family_pool_add(FAMROLE_CHILD, LIFE_BABY, 6u, "Bo", PRONOUN_THEY);
    pet = family_pool_add(FAMROLE_PET, LIFE_ADULT, 7u, "Bun", -1);
    CHECK(a >= 0 && kid >= 0 && pet >= 0);
    CHECK_EQ(family_stage_days_left(kid), family_stage_days(LIFE_BABY));
    CHECK_EQ(family_stage_days_left(a), 0);                 /* adults do not grow */
    CHECK_EQ(family_stage_days_left(pet), 0);
    CHECK_EQ(family_stage_days_left(DOOMO_PLAYER_ID), 0);   /* not a member */
    mood_a = family_mood(a);
    mood_kid = family_mood(kid);
    n0 = sim_news_count();
    family_age_daily();
    CHECK_EQ(family_stage_days_left(kid), family_stage_days(LIFE_BABY) - 1);
    CHECK_EQ(family_mood(a), mood_a);                       /* nothing yet */
    while (family_stage_days_left(kid) > 1) family_age_daily();
    CHECK_EQ(family_stage_days_left(kid), 1);
    CHECK_EQ(sim_news_count(), n0);
    CHECK_EQ(family_age_daily(), 1);                        /* the birthday */
    CHECK(family_find(kid)->stage == LIFE_TODDLER);
    CHECK_EQ(family_mood(kid), mood_kid + 4);               /* they beam */
    CHECK_EQ(family_mood(a), mood_a + 2);                   /* the family is proud */
    CHECK_EQ(family_mood(pet), 8);                          /* a pet has no party */
    CHECK(sim_news_count() > n0);
    CHECK_EQ(family_stage_days_left(kid), family_stage_days(LIFE_TODDLER));
}

TEST(family_birth_throws_a_welcome_party)
{
    int a, p, baby, mood_a, mood_p, n0;
    fresh_free_play();
    resident_set_stage(&doomo_town.player, LIFE_ADULT);
    a = first_free_play_adult();
    CHECK(a >= 0);
    p = family_pool_add(FAMROLE_PARTNER, LIFE_ADULT, 11u, "Sol", PRONOUN_THEY);
    CHECK(p >= 0);
    family_add(a, FAMROLE_HOUSEMATE, 0);                    /* a second grown-up, if the cap allows */
    mood_p = family_mood(p);
    mood_a = family_find(a) ? family_mood(a) : 0;
    n0 = sim_news_count();
    baby = family_birth("Wee", PRONOUN_THEY);
    CHECK(baby >= 0);
    CHECK_EQ(family_mood(p), mood_p + 3);
    if (family_find(a)) CHECK_EQ(family_mood(a), mood_a + 3);
    CHECK_EQ(family_mood(baby), 8);
    CHECK(sim_news_count() > n0);
    CHECK_EQ(family_stage_days_left(baby), family_stage_days(LIFE_BABY));
}

TEST(family_adopt_uses_existing_room_and_welcomes_a_child)
{
    int adult, pet, child;
    fresh();
    clear_tiers();
    resident_set_stage(&doomo_town.player, LIFE_ADULT);
    adult = family_pool_add(FAMROLE_HOUSEMATE, LIFE_ADULT, 5u, "Ann", PRONOUN_SHE);
    pet = family_pool_add(FAMROLE_PET, LIFE_ADULT, 7u, "Bun", -1);
    CHECK(adult >= 0 && pet >= 0);
    ui_toast_clear();
    sim_news_clear();
    CHECK_EQ(family_birth("Pip", PRONOUN_XE), FAM_ERR_NOPARTNER);
    CHECK_EQ(family_adopt(LIFE_ADULT, "Pip", PRONOUN_XE), FAM_ERR_STAGE);
    CHECK_EQ(family_adopt(LIFE_COUNT, "Pip", PRONOUN_XE), FAM_ERR_STAGE);
    CHECK_EQ(family_adopt(LIFE_BABY, "", PRONOUN_XE), FAM_ERR_NAME);
    CHECK_EQ(family_count(), 2);
    CHECK_EQ(sim_news_count(), 0);
    CHECK(!ui_toast_pending());

    child = family_adopt(LIFE_TODDLER, "Pip", PRONOUN_XE);
    CHECK(child >= FAMILY_POOL_FIRST);
    CHECK_EQ(family_find(child)->role, FAMROLE_CHILD);
    CHECK_EQ(family_find(child)->stage, LIFE_TODDLER);
    CHECK_EQ(family_identity(child)->pronoun, PRONOUN_XE);
    CHECK_STR(family_identity(child)->name, "Pip");
    CHECK_EQ(family_mood(adult), 11);
    CHECK_EQ(family_mood(pet), 8);
    CHECK_EQ(family_mood(child), 8);
    CHECK(ui_toast_pending());
    CHECK_EQ(sim_news_count(), 1);
    CHECK(strstr(sim_news(0), "Pip") != NULL);

    ui_toast_clear();
    CHECK_EQ(family_adopt(LIFE_BABY, "Dot", PRONOUN_THEY), FAM_ERR_FULL);
    CHECK_EQ(family_count(), 3);
    CHECK_EQ(family_mood(adult), 11);
    CHECK_EQ(sim_news_count(), 1);
    CHECK(!ui_toast_pending());
}

TEST(family_adopt_requires_the_current_avatar_to_be_an_adult)
{
    int teen, elder, adopted;
    fresh();
    clear_tiers();
    resident_set_stage(&doomo_town.player, LIFE_TEEN);
    CHECK_EQ(family_adopt(LIFE_BABY, "Kit", PRONOUN_THEY), FAM_ERR_GUARDIAN);
    CHECK_EQ(family_count(), 0);

    teen = family_pool_add(FAMROLE_CHILD, LIFE_TEEN, 5u, "Pip", PRONOUN_THEY);
    elder = family_pool_add(FAMROLE_PARENT, LIFE_ELDER, 7u, "Gran", PRONOUN_SHE);
    CHECK(teen >= 0 && elder >= 0);
    doomo_town.story.chapter = STORY_CH_DONE;
    resident_set_stage(&doomo_town.player, LIFE_ADULT);
    CHECK(playas_switch(teen, PLAYAS_SWITCH_INSTANT));
    CHECK_EQ(family_adopt(LIFE_CHILD, "Kit", PRONOUN_THEY), FAM_ERR_GUARDIAN);
    CHECK_EQ(family_count(), 2);

    resident_set_stage(&doomo_town.player, LIFE_TEEN);
    CHECK(playas_switch(elder, PLAYAS_SWITCH_INSTANT));
    adopted = family_adopt(LIFE_TEEN, "Kit", PRONOUN_THEY);
    CHECK(adopted >= FAMILY_POOL_FIRST);
    CHECK_EQ(family_find(adopted)->stage, LIFE_TEEN);
}

/* ---- S-HOUSE: New Game+ restarts the story and reaches household tier 2 -------------- */
TEST(new_game_plus_carries_endings_and_reaches_tier_two)
{
    DoomoEnds *e;
    fresh();
    clear_tiers();
    e = ending_state();
    CHECK(e != NULL);
    if (!e) return;
    CHECK(!story_ng_plus_ready());                      /* not finished, not unlocked */
    CHECK(!story_ng_plus_arm());
    /* the first run finishes: credits unlock the mode, tier 1 is granted */
    story_new_game();
    doomo_town.story.chapter = STORY_CH_DONE;
    CHECK(!story_ng_plus_ready());                      /* finished but the mode is not unlocked yet */
    unlock_grant(USTORY_NEW_GAME_PLUS);
    CHECK(story_ng_plus_ready());
    CHECK_EQ(family_tier_story_done(), HOUSEHOLD_TIER_GAME_DONE);
    e->seen = (uint16_t)(e->seen | 1u << 2);
    e->times[2] = 3;
    CHECK(story_ng_plus_arm());
    /* what story_begin() does, without the scene: a fresh town, then the creator closes */
    town_new(TOWN_STORY, 77, TOWN_POP_PREMADE);
    sim_init();
    CHECK(!story_flag(SF_NGPLUS));                      /* nothing applies before the new game */
    story_new_game();
    CHECK(story_flag(SF_NGPLUS));
    CHECK_EQ(story_stry()->ngplus & 3, 1);
    CHECK(ending_seen(2));
    CHECK_EQ(ending_state()->times[2], 3);
    CHECK(ending_state()->flags & ENDF_NGPLUS_KEPT);
    CHECK_EQ(doomo_town.story.chapter, STORY_CH1);      /* the story itself starts over */
    /* the second finish: 10 -> 20 */
    CHECK_EQ(family_tier(), HOUSEHOLD_TIER_GAME_DONE);
    CHECK_EQ(family_tier_story_done(), HOUSEHOLD_TIER_NGPLUS_DONE);
    CHECK_EQ(family_cap(), HOUSEHOLD_CAP_FULL_T2);
    /* arming is spent: the next new story is a plain one */
    town_new(TOWN_STORY, 78, TOWN_POP_PREMADE);
    sim_init();
    story_new_game();
    CHECK(!story_flag(SF_NGPLUS));
    CHECK_EQ(story_stry()->ngplus & 3, 0);
    CHECK(!ending_seen(2));
}
