#include "test.h"
#include "doomo/family.h"
#include "doomo/res_live.h"

static int read_home_fixture(const char *name)
{
    static uint8_t image[DOOMO_SAVE_SLOT1_MAX];
    char path[600];
    FILE *f;
    size_t n;
    snprintf(path,sizeof path,"%s/../fixtures/%s",test_golden_dir,name);
    f=fopen(path,"rb");
    if(!f) return 0;
    n=fread(image,1,sizeof image,f);
    fclose(f);
    return n>0&&save_deserialize(image,(uint32_t)n);
}

TEST(shared_home_migration_keeps_both_people_and_the_saved_advice)
{
    static const int pairs[][2]={{304,305},{307,807},{308,309}};
    static uint8_t image[DOOMO_SAVE_SLOT1_MAX];
    uint32_t n;
    int i;
    CHECK(read_home_fixture("shared_home_1000_unshared.dmoo"));
    if(DOOMO_RES_SLOTS) {
        /* Without the shared-home bits these low-priority citizens leave;
         * the fixture therefore exercises grouping, not lucky selection. */
        CHECK(town_alive(304)&&town_alive(307)&&town_alive(308));
        CHECK(!town_alive(305)&&!town_alive(807)&&!town_alive(309));
    }
    CHECK(read_home_fixture("shared_home_1000.dmoo"));
    CHECK_EQ(town_count(-1),DOOMO_LIVE_RESIDENTS);
    CHECK_EQ(town_count_district(0,-1),DOOMO_LIVE_PER_DISTRICT);
    CHECK_EQ(town_count_district(1,-1),DOOMO_LIVE_PER_DISTRICT);
    CHECK_EQ(save_moved_away(),DOOMO_MAX_RESIDENTS-DOOMO_LIVE_RESIDENTS);
    CHECK_EQ(doomo_town.edge_count,DOOMO_LIVE_EDGES);
    for(i=0;i<(int)DOOMO_COUNTOF(pairs);i++) {
        int a=pairs[i][0],b=pairs[i][1];
        CHECK(town_alive(a)&&town_alive(b));
        CHECK_EQ(family_shared_partner(a),b);
        CHECK_EQ(family_shared_owner(b),a);
    }
    CHECK(rel_find(304,305));
    CHECK(rel_find(304,305)->kind&REL_CRUSH_AB);
    CHECK_EQ(rel_kind(308,309),REL_ACQUAINTANCE);
    CHECK_EQ(rel_value(308,309),0);
    CHECK(town_alive(310)&&town_alive(312));
    CHECK(rel_find(310,312));
    CHECK(rel_find(310,312)->kind&REL_HOME_WAIT);
    CHECK_EQ(family_shared_partner(310),-1);
    CHECK_EQ(town_alive(313),town_alive(314)); /* lower-priority pair stays/goes together */
    for(i=0;i<DOOMO_MAX_RESIDENTS;i++) if(res_live_must(i)) CHECK(town_alive(i));
    n=save_serialize(image,sizeof image);
    CHECK(n>0);
    CHECK(save_deserialize(image,n));
    CHECK_EQ(save_moved_away(),0);
    for(i=0;i<(int)DOOMO_COUNTOF(pairs);i++)
        CHECK_EQ(family_shared_partner(pairs[i][0]),pairs[i][1]);
    CHECK(rel_find(310,312));
    CHECK(rel_find(310,312)->kind&REL_HOME_WAIT);
}

TEST(shared_home_migration_keeps_a_pair_inside_an_oversized_family_graph)
{
    static uint8_t image[DOOMO_SAVE_SLOT1_MAX];
    uint32_t n;
    int id;
    CHECK(read_home_fixture("shared_home_1000_large_family.dmoo"));
    CHECK_EQ(town_count(-1),DOOMO_LIVE_RESIDENTS);
    CHECK_EQ(save_moved_away(),DOOMO_MAX_RESIDENTS-DOOMO_LIVE_RESIDENTS);
    CHECK(town_alive(304));
    CHECK(town_alive(305));
    CHECK_EQ(family_shared_partner(304),305);
    CHECK_EQ(family_shared_owner(305),304);
    CHECK_STR(town_res(304)->name,"Home 304");
    CHECK_STR(town_res(305)->name,"Home 305");
    for(id=0;id<DOOMO_MAX_RESIDENTS;id++)
        if(res_live_must(id)) CHECK(town_alive(id));
    n=save_serialize(image,sizeof image);
    CHECK(n>0);
    CHECK(save_deserialize(image,n));
    CHECK_EQ(save_moved_away(),0);
    CHECK_EQ(family_shared_partner(304),305);
}
