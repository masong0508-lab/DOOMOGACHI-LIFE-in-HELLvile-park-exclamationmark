#include "world.h"
#include <string.h>

/* HFW1, generation, household ID, count (three LE32 fields), HFH1, HFP1s, CRC32. */
enum { HEADER = 16, RESIDENTS = HEADER + HOOF_HOME_WIRE, OVERHEAD = RESIDENTS + 4 };

size_t hoof_world_size(size_t count)
{
    if (!count || count > HOOF_WORLD_MAX || count > (SIZE_MAX - OVERHEAD) / HOOF_RESIDENT_WIRE)
        return 0;
    return OVERHEAD + count * HOOF_RESIDENT_WIRE;
}

static uint32_t get32(const uint8_t *p)
{
    unsigned i;
    uint32_t value = 0;
    for (i = 0; i < 4; ++i) value |= (uint32_t)p[i] << (8u * i);
    return value;
}

static void put32(uint8_t *p, uint32_t value)
{
    unsigned i;
    for (i = 0; i < 4; ++i) p[i] = (uint8_t)(value >> (8u * i));
}

static uint32_t crc32(const uint8_t *p, size_t size)
{
    uint32_t value = UINT32_MAX;
    unsigned bit;
    while (size--) {
        value ^= *p++;
        for (bit = 0; bit < 8; ++bit)
            value = (value >> 1) ^ ((value & 1u) ? UINT32_C(0xedb88320) : 0);
    }
    return ~value;
}

static const HoofHomeMember *member(const HoofHome *home, uint32_t id)
{
    unsigned i;
    for (i = 0; i < home->count; ++i)
        if (home->members[i].id == id) return &home->members[i];
    return NULL;
}

typedef struct {
    unsigned members, dead;
    int actor_seen;
} WorldLinks;

static int check_links(const HoofWorld *world, const HoofResident *r,
                       const HoofHomeMember *m, WorldLinks *links)
{
    int alive = r->age.reserve != 0;
    if ((m != NULL) != (alive && r->household == world->household_id)) return 0;
    if (m) ++links->members;
    if (!alive) ++links->dead;
    if (world->campaign.life.actor == r->traits.id) {
        if (alive == world->campaign.life.pending) return 0;
        links->actor_seen = 1;
    }
    return 1;
}

static int complete(const HoofWorld *world, const WorldLinks *links)
{
    /* NPC deaths are additional to the deaths recorded by the playable-life ledger. */
    return links->actor_seen && links->members == world->home.count &&
           links->dead >= HOOF_LIVES - world->campaign.life.left;
}

static int validate(const HoofWorld *world, const HoofResident *roster, size_t capacity,
                     uint8_t home[HOOF_HOME_WIRE])
{
    WorldLinks links = {0};
    size_t i;
    if (!world || !roster || world->count > capacity || !hoof_world_size(world->count) ||
        world->household_id == HOOF_NONE ||
        !hoof_home_encode(&world->home, &world->campaign, home, HOOF_HOME_WIRE) ||
        !hoof_roster_valid(roster, world->count)) return 0;
    for (i = 0; i < world->count; ++i) {
        const HoofHomeMember *m = member(&world->home, roster[i].traits.id);
        if (!check_links(world, &roster[i], m, &links)) return 0;
    }
    return complete(world, &links);
}

int hoof_world_valid(const HoofWorld *world, const HoofResident *roster, size_t capacity)
{
    uint8_t home[HOOF_HOME_WIRE];
    return validate(world, roster, capacity, home);
}

static void apply_owners(const HoofWorld *world, HoofResident *r, const HoofHomeMember *m)
{
    if (world->campaign.life.actor == r->traits.id) r->learned = world->campaign.skills;
    if (m) {
        r->hunger = m->hunger;
        r->energy = m->energy;
        r->social = m->social;
        r->health = m->health;
    }
}

int hoof_world_encode(const HoofWorld *world, const HoofResident *roster, size_t capacity,
                      uint8_t *out, size_t size)
{
    uint8_t home[HOOF_HOME_WIRE];
    size_t i;
    if (!world || !out || !size || size != hoof_world_size(world->count) ||
        !world->generation || !validate(world, roster, capacity, home)) return 0;

    memcpy(out, "HFW1", 4);
    put32(out + 4, world->generation);
    put32(out + 8, world->household_id);
    put32(out + 12, (uint32_t)world->count);
    memcpy(out + HEADER, home, sizeof home);
    for (i = 0; i < world->count; ++i) {
        HoofResident saved = roster[i];
        apply_owners(world, &saved, member(&world->home, saved.traits.id));
        /* The source roster and owners passed validation. Only living members receive needs. */
        (void)hoof_resident_encode(&saved, out + RESIDENTS + i * HOOF_RESIDENT_WIRE, HOOF_RESIDENT_WIRE);
    }
    put32(out + size - 4, crc32(out, size - 4));
    return 1;
}

/* Binary-search only the already decoded, validated prefix. HFP1 embeds HFT1
 * at byte 4; its little-endian person ID follows that four-byte magic. */
static int parent_present(const uint8_t *records, size_t count, uint32_t id)
{
    size_t low = 0, high = count;
    if (id == HOOF_NONE) return 1;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        uint32_t found = get32(records + mid * HOOF_RESIDENT_WIRE + 8);
        if (found == id) return 1;
        if (found < id) low = mid + 1;
        else high = mid;
    }
    return 0;
}

static int validate_records(const HoofWorld *world, const uint8_t *records)
{
    HoofResident r;
    WorldLinks links = {0};
    uint32_t previous = 0;
    size_t i;
    for (i = 0; i < world->count; ++i) {
        const HoofHomeMember *m;
        if (!hoof_resident_decode(&r, records + i * HOOF_RESIDENT_WIRE, HOOF_RESIDENT_WIRE) ||
            (i && r.traits.id <= previous) ||
            !parent_present(records, i, r.traits.parent[0]) ||
            !parent_present(records, i, r.traits.parent[1])) return 0;
        previous = r.traits.id;
        m = member(&world->home, r.traits.id);
        if (!check_links(world, &r, m, &links)) return 0;
        if (m && (r.hunger != m->hunger || r.energy != m->energy ||
                  r.social != m->social || r.health != m->health)) return 0;
        if (world->campaign.life.actor == r.traits.id &&
            memcmp(r.learned.skills, world->campaign.skills.skills, HOOF_SKILLS)) return 0;
    }
    return complete(world, &links);
}

int hoof_world_inspect(HoofWorld *world, const uint8_t *in, size_t size)
{
    HoofWorld saved = {0};
    uint32_t count;
    if (!world || !in || size < OVERHEAD || memcmp(in, "HFW1", 4)) return 0;
    count = get32(in + 12);
    if (count > HOOF_WORLD_MAX || size != hoof_world_size((size_t)count)) return 0;
    saved.count = (size_t)count;
    saved.generation = get32(in + 4);
    saved.household_id = get32(in + 8);
    if (!saved.generation || saved.household_id == HOOF_NONE || get32(in + size - 4) != crc32(in, size - 4) ||
        !hoof_home_decode(&saved.home, &saved.campaign, in + HEADER, HOOF_HOME_WIRE) ||
        !validate_records(&saved, in + RESIDENTS)) return 0;
    *world = saved;
    return 1;
}

int hoof_world_decode(HoofWorld *world, HoofResident *roster, size_t capacity,
                      const uint8_t *in, size_t size)
{
    HoofWorld saved;
    size_t i;
    if (!world || !roster || !hoof_world_inspect(&saved, in, size) || saved.count > capacity) return 0;
    /* All records and joins passed. Stable input makes this second decode infallible. */
    for (i = 0; i < saved.count; ++i)
        (void)hoof_resident_decode(&roster[i], in + RESIDENTS + i * HOOF_RESIDENT_WIRE, HOOF_RESIDENT_WIRE);
    *world = saved;
    return 1;
}
