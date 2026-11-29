#include "world.h"
#include "control.h"
#include "world_actions.h"
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    if (failures <= 12) fprintf(stderr, "line %d: %s\n", __LINE__, #x); } } while (0)

/* HFW1 header and HFH1, then three HFP1 records and the outer CRC. */
enum { HEADER = 16, RECORDS = HEADER + HOOF_HOME_WIRE, SMALL = RECORDS + 3 * HOOF_RESIDENT_WIRE + 4 };
static void fixture(HoofWorld *w, HoofResident *r)
{
    HoofLegacy skills = {{80, 40, 10, 5}};
    HoofHomeMember first = {10, HOOF_NONE, HOOF_HOME_PRESENT | HOOF_HOME_ADULT, 80, 80, 80, 100, 0, 0, 0};
    unsigned i;
    memset(w, 0, sizeof *w);
    w->generation = 7;
    w->household_id = 0;
    CHECK(hoof_roster_add(r, &w->count, 3, 10, 9, 5, 35, 0, HOOF_NONE, HOOF_NONE, 1));
    CHECK(hoof_roster_add(r, &w->count, 3, 20, 8, 5, 27, 0, HOOF_NONE, HOOF_NONE, 1));
    CHECK(hoof_roster_add(r, &w->count, 3, 30, 7, 5, 0, 15, 10, 20, 1));
    r[1].learned.skills[0] = 15;
    r[2].vice.last_event = 250;
    CHECK(hoof_campaign_new(&w->campaign, 10, &skills));
    w->home.count = 2;
    for (i = 0; i < w->home.count; ++i) {
        w->home.members[i] = first;
        w->home.members[i].id = r[i].traits.id;
    }
    w->home.materials = 30;
    CHECK(hoof_home_supply(&w->home, &w->campaign, 1, 30, 1));
    CHECK(hoof_home_day(&w->home, &w->campaign, 1, HOOF_SURVEY));
}

static void reload(HoofWorld *w, HoofResident *r)
{
    uint8_t wire[SMALL] = {0};
    CHECK(hoof_world_encode(w, r, 3, wire, sizeof wire));
    CHECK(hoof_world_decode(w, r, 3, wire, sizeof wire));
}

static void handoffs(void)
{
    HoofWorld w = {0}, loaded = {0};
    HoofResident r[3] = {0}, saved[3] = {0};
    uint8_t wire[SMALL] = {0}, again[SMALL];
    fixture(&w, r);
    CHECK(hoof_world_encode(&w, r, 3, wire, sizeof wire));
    CHECK(r[0].learned.skills[0] == 0 && r[0].energy == 80);
    if (!hoof_world_decode(&loaded, saved, 3, wire, sizeof wire)) { CHECK(0); return; }
    CHECK(loaded.generation == 7 && loaded.household_id == 0 && loaded.count == 3);
    CHECK(saved[0].energy == 58 && saved[0].social == 72 && saved[0].hunger == 68);
    CHECK(saved[0].learned.skills[0] == 80 && loaded.campaign.research.work[HOOF_SURVEY] == 9);
    CHECK(saved[2].traits.parent[0] == 10 && saved[2].traits.parent[1] == 20 && saved[2].vice.last_event == 250);
    CHECK(hoof_world_encode(&loaded, saved, 3, again, sizeof again) && !memcmp(wire, again, sizeof wire));
    CHECK(hoof_world_select(&loaded, saved, 3, 20, 3, HOOF_HOUSEHOLD, 80, 90, 1));
    reload(&loaded, saved);
    CHECK(loaded.campaign.life.left == 100 && loaded.campaign.life.actor == 20 && saved[1].learned.skills[0] == 15);
    CHECK(hoof_world_death(&loaded, saved, 3, 20, 4, 1));
    reload(&loaded, saved);
    CHECK(loaded.campaign.life.pending && loaded.campaign.life.left == 99 && !saved[1].age.reserve);
    CHECK(saved[2].traits.parent[1] == 20 && saved[1].household == 0);
    CHECK(!hoof_home_day(&loaded.home, &loaded.campaign, 2, HOOF_SURVEY));
    CHECK(hoof_world_select(&loaded, saved, 3, 10, 5, HOOF_HOUSEHOLD, 80, 90, 1));
    CHECK(hoof_home_day(&loaded.home, &loaded.campaign, 2, HOOF_SURVEY));
    reload(&loaded, saved);
    CHECK(loaded.campaign.life.actor == 10 && !loaded.campaign.life.pending && loaded.campaign.life.left == 99);
    CHECK(loaded.campaign.research.work[HOOF_SURVEY] == 18 && loaded.campaign.research.stock == 28);
    /* Zero health can result from hunger, even before a resident's permanent death. */
    loaded.home.members[0].hunger = 0;
    loaded.home.members[0].health = 4;
    CHECK(hoof_home_day(&loaded.home, &loaded.campaign, 3, HOOF_PROJECTS));
    reload(&loaded, saved);
    CHECK(saved[0].health == 0 && saved[0].age.reserve && !loaded.campaign.life.pending);
}

static void put32(uint8_t *out, uint32_t v)
{
    unsigned i;
    for (i = 0; i < 4; ++i) out[i] = (uint8_t)(v >> (8u * i));
}
static void sign_record(uint8_t *bytes, size_t size)
{
    uint32_t crc = UINT32_MAX;
    size_t i;
    unsigned bit;
    for (i = 0; i < size - 4; ++i) {
        crc ^= bytes[i];
        for (bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1u) ? UINT32_C(0xedb88320) : 0);
    }
    put32(bytes + size - 4, ~crc);
}
static void rejected_load(const uint8_t *wire, size_t size, size_t capacity)
{
    HoofWorld w;
    HoofResident r[3];
    uint8_t before_w[sizeof w], before_r[sizeof r];
    memset(&w, 0x45, sizeof w);
    memset(r, 0xba, sizeof r);
    memcpy(before_w, &w, sizeof w);
    memcpy(before_r, r, sizeof r);
    CHECK(!hoof_world_decode(&w, r, capacity, wire, size));
    CHECK(!memcmp(before_w, &w, sizeof w) && !memcmp(before_r, r, sizeof r));
}
static void rejected_save(HoofWorld *w, HoofResident *r, size_t cap, size_t size)
{
    uint8_t wire[SMALL], before[SMALL];
    memset(before, 0xab, sizeof before);
    memcpy(wire, before, sizeof wire);
    CHECK(!hoof_world_encode(w, r, cap, wire, size));
    CHECK(!memcmp(wire, before, sizeof wire));
}
/* Rewrap a valid individual component under a fresh outer checksum. */
static void bad_resident(const uint8_t *wire, size_t slot, const HoofResident *r)
{
    uint8_t changed[SMALL];
    memcpy(changed, wire, sizeof changed);
    CHECK(hoof_resident_encode(r, changed + RECORDS + slot * HOOF_RESIDENT_WIRE, HOOF_RESIDENT_WIRE));
    sign_record(changed, sizeof changed);
    rejected_load(changed, sizeof changed, 3);
}
static void bad_home(const uint8_t *wire, const HoofWorld *w)
{
    uint8_t changed[SMALL];
    memcpy(changed, wire, sizeof changed);
    CHECK(hoof_home_encode(&w->home, &w->campaign, changed + HEADER, HOOF_HOME_WIRE));
    sign_record(changed, sizeof changed);
    rejected_load(changed, sizeof changed, 3);
}
static void bad_field(const uint8_t *wire, size_t offset, uint32_t value)
{
    uint8_t changed[SMALL];
    memcpy(changed, wire, sizeof changed);
    put32(changed + offset, value);
    sign_record(changed, sizeof changed);
    rejected_load(changed, sizeof changed, 3);
}
static void invalid(void)
{
    HoofWorld w = {0}, bad;
    HoofResident r[3] = {0}, saved[3] = {0}, changed;
    uint8_t wire[SMALL + 1] = {0}, corrupt[SMALL];
    size_t i;
    fixture(&w, r);
    CHECK(hoof_world_encode(&w, r, 3, wire, SMALL));
    for (i = 0; i < SMALL; ++i) rejected_load(wire, i, 3);
    rejected_load(wire, SMALL + 1, 3);
    rejected_load(wire, SMALL, 2);
    rejected_save(&w, r, 2, SMALL);
    rejected_save(&w, r, 3, SMALL - 1);
    bad = w; bad.count = SIZE_MAX;
    rejected_save(&bad, r, SIZE_MAX, SMALL);
    bad = w; bad.home.members[1].id = 30;
    rejected_save(&bad, r, 3, SMALL);
    bad = w; bad.campaign.life.actor = 99;
    rejected_save(&bad, r, 3, SMALL);
    bad = w; bad.household_id = HOOF_NONE;
    rejected_save(&bad, r, 3, SMALL);
    bad = w; bad.generation = 0;
    rejected_save(&bad, r, 3, SMALL);
    r[2].traits.parent[1] = 19;
    rejected_save(&w, r, 3, SMALL);
    r[2].traits.parent[1] = 20;

    for (i = 0; i < SMALL; ++i) {
        wire[i] ^= 1;
        rejected_load(wire, SMALL, 3);
        wire[i] ^= 1;
    }
    CHECK(hoof_world_decode(&bad, saved, 3, wire, SMALL));
    changed = saved[2]; changed.traits.parent[1] = 19;
    bad_resident(wire, 2, &changed); /* Missing biological parent. */
    changed = saved[2]; changed.household = 0;
    bad_resident(wire, 2, &changed); /* Living member missing from HFH1. */
    changed = saved[2]; changed.traits.id = changed.age.id = 15; changed.traits.parent[1] = HOOF_NONE;
    bad_resident(wire, 2, &changed); /* Out of order, all parent IDs still lower. */
    bad_resident(wire, 1, &saved[0]); /* Duplicate resident. */
    changed = saved[0]; ++changed.learned.skills[0];
    bad_resident(wire, 0, &changed);
    changed = saved[0]; --changed.health;
    bad_resident(wire, 0, &changed);
    changed = saved[1]; --changed.energy;
    bad_resident(wire, 1, &changed);
    changed = saved[1]; --changed.social;
    bad_resident(wire, 1, &changed);
    changed = saved[1]; --changed.hunger;
    bad_resident(wire, 1, &changed);

    bad = w; bad.home.members[1].id = 98;
    bad_home(wire, &bad); /* Unknown member. */
    bad.home.members[1].id = 30;
    bad_home(wire, &bad); /* Member belongs to another home. */
    bad = w; bad.campaign.life.actor = 99;
    bad_home(wire, &bad);
    bad = w; CHECK(hoof_campaign_death(&bad.campaign, 3, 10, 1) == HOOF_LOST);
    bad_home(wire, &bad); /* Ledger pending with a living actor. */
    bad = w; bad.campaign.life.left = 99; bad.campaign.life.event = 1;
    bad_home(wire, &bad); /* No retained death to account for the spent life. */

    /* Deliberately bypass world commands to prove malformed joins still reject. */
    bad = w; CHECK(hoof_control_death(r, 3, &bad.campaign, 20, 3, 1));
    rejected_save(&bad, r, 3, SMALL); /* NPC still appears in the living list. */
    --bad.home.count;
    CHECK(hoof_world_encode(&bad, r, 3, corrupt, sizeof corrupt));
    CHECK(hoof_world_decode(&bad, saved, 3, corrupt, sizeof corrupt));
    CHECK(!saved[1].age.reserve && !bad.campaign.life.pending && bad.campaign.life.left == 100);
    bad.campaign.life.actor = 20;
    bad.campaign.skills = saved[1].learned;
    bad_home(corrupt, &bad); /* Active actor is dead, even though the household is valid. */
    bad_field(wire, 0, 0); /* Unsupported magic. */
    bad_field(wire, 4, 0); /* Generation zero. */
    bad_field(wire, 8, HOOF_NONE);
    bad_field(wire, 12, UINT32_MAX);
    bad_field(wire, 12, 0);
    memcpy(corrupt, wire, sizeof corrupt);
    corrupt[SMALL - 5] ^= 1; /* Invalid final HFP1 checksum inside valid HFW1. */
    sign_record(corrupt, sizeof corrupt);
    rejected_load(corrupt, sizeof corrupt, 3);

}

static void populations(void)
{
    static HoofResident residents[1000], restored[1000];
    static uint8_t wire[80272];
    HoofWorld w = {0}, loaded = {0};
    HoofLegacy skills = {{0, 0, 0, 0}};
    size_t i, n, size;
    CHECK(hoof_world_size(0) == 0 && hoof_world_size(1001) == 0 && hoof_world_size(SIZE_MAX) == 0);
    CHECK(hoof_world_size(1) == 352);
    w.generation = 1;
    w.household_id = 42; /* Empty home, actor from the wider registry. */
    CHECK(hoof_campaign_new(&w.campaign, 0, &skills));
    for (i = 0; i < 1000; ++i) {
        n = 0;
        CHECK(hoof_roster_add(&residents[i], &n, 1, (uint32_t)i, 7, 200, 32, 5, HOOF_NONE, HOOF_NONE, 1));
    }
    for (n = 500; n <= 1000; n += 500) {
        w.count = n;
        size = hoof_world_size(n);
        CHECK(size == (n == 500 ? 40272u : 80272u));
        CHECK(hoof_world_encode(&w, residents, n, wire, size));
        CHECK(hoof_world_decode(&loaded, restored, n, wire, size));
        CHECK(loaded.count == n && restored[n-1].traits.id == n-1);
    }
    w.count = 101;
    for (i = 0; i < 100; ++i) {
        CHECK(hoof_control_death(residents, w.count, &w.campaign, (uint32_t)i, w.campaign.serial + 1, 1));
        if (i != 99) CHECK(hoof_control_select(residents, w.count, &w.campaign, (uint32_t)i+1,
                                               w.campaign.serial + 1, HOOF_CITIZEN, 0, 50, 1));
        if (i >= 98) {
            size = hoof_world_size(w.count);
            CHECK(hoof_world_encode(&w, residents, w.count, wire, size));
            CHECK(hoof_world_decode(&loaded, restored, w.count, wire, size));
            CHECK(loaded.campaign.life.left == 99-i && loaded.campaign.life.pending == (i == 99));
        }
    }
    /* A living eligible citizen cannot become a 101st playable life. */
    CHECK(!hoof_world_select(&loaded, restored, loaded.count, 100, 201, HOOF_CITIZEN, 0, 50, 1));
}
int main(void)
{
    handoffs();
    invalid();
    populations();
    printf("World checkpoint: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
