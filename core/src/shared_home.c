/* shared_home.c - friends make homes through the existing venue encounters.
 * No extra residents, clocks, queues, random stream or save payload. A
 * pair's daily decision is keyed by town seed/day and their stable ids:
 * reopening a menu or reloading a save cannot reroll it. */
#include "doomo/doomo.h"
#include "doomo/family.h"
#include "doomo/playas.h"

static int present(int id)
{
    return id >= 0 && id < DOOMO_MAX_RESIDENTS && town_alive(id);
}

static int shared_pair(int a, int b)
{
    return a != b && present(a) && present(b) &&
           !family_find(a) && !family_find(b) &&
           LIFE_IS_ADULT(sim_life_stage(a)) && LIFE_IS_ADULT(sim_life_stage(b));
}

int family_shared_partner(int id)
{
    int i;
    if (!present(id)) return -1;
    for (i = 0; i < doomo_town.edge_count; i++) {
        const DoomoEdge *e = &doomo_town.edges[i];
        int other;
        if (!(e->kind & REL_SHARED_HOME)) continue;
        if (e->a == id) other = e->b;
        else if (e->b == id) other = e->a;
        else continue;
        if (shared_pair(id, other)) return other;
    }
    return -1;
}

int family_shared_owner(int id)
{
    int other;
    if (!present(id)) return -1;
    other = family_shared_partner(id);
    return other >= 0 && other < id ? other : id;
}

int family_shared_members(int id, uint16_t *out, int cap)
{
    int other, owner;
    if (!present(id)) return 0;
    other = family_shared_partner(id);
    owner = other >= 0 && other < id ? other : id;
    if (out && cap > 0) out[0] = (uint16_t)owner;
    if (other < 0) return 1;
    if (out && cap > 1) out[1] = (uint16_t)(owner == id ? other : id);
    return 2;
}

/* Cheap checks before the rare graph scans, especially in the sim. */
static const char *pair_reason(int a, int b)
{
    const DoomoResident *ra = town_res(a), *rb = town_res(b);
    const DoomoEdge *e;
    int k;
    if (a == b || a < 0 || b < 0 || a >= DOOMO_MAX_RESIDENTS || b >= DOOMO_MAX_RESIDENTS ||
        !ra || !rb || ra->status != RES_ALIVE || rb->status != RES_ALIVE)
        return "Two living neighbours can make these plans.";
    if (!LIFE_IS_ADULT(sim_life_stage(a)) || !LIFE_IS_ADULT(sim_life_stage(b)))
        return "These home plans are for grown-up neighbours.";
    if (a == playas_avatar() || b == playas_avatar() || family_find(a) || family_find(b))
        return "They already have a place in your household.";
    e = rel_find(a, b);
    k = e ? e->kind & REL_KIND_MASK : -1;
    if (!e || e->value < 60 ||
        (k != REL_FRIEND && k != REL_BEST_FRIEND && k != REL_DATING && k != REL_MARRIED))
        return "Let their friendship grow to a bond of 60 first.";
    return NULL;
}

const char *family_shared_reason(int a, int b)
{
    const char *why = pair_reason(a, b);
    if (why) return why;
    if (family_shared_partner(a) >= 0 || family_shared_partner(b) >= 0)
        return "They already share a home. Visit them there!";
    return NULL;
}

int family_shared_eligible(int a, int b)
{
    return family_shared_reason(a, b) == NULL;
}

static int daily_yes(int a, int b, int encouraged)
{
    const DoomoEdge *e = rel_find(a, b);
    uint32_t key;
    int k = e ? e->kind & REL_KIND_MASK : -1;
    int chance = (k == REL_MARRIED || k == REL_DATING ? 10 : 5) + (encouraged ? 35 : 0);
    if (!encouraged) {
        int will = family_freewill_level();
        if (will == FAMILY_WILL_MIN) chance = (chance + 1) / 2;
        else if (will >= FAMILY_WILL_HIGH) chance += 5;
    }
    if (a > b) { int t = a; a = b; b = t; }
    key = doomo_town.seed ^ (uint32_t)a * 0x9E3779B1u ^
          (uint32_t)b * 0x85EBCA77u ^ doomo_town.day * 0xC2B2AE3Du ^ 0x484F4D45u;
    return doomo_hash32(key) % 100u < (unsigned)chance;
}

static int form(int a, int b)
{
    DoomoEdge *e = rel_find(a, b);
    char news[64];
    if (!e || !family_shared_eligible(a, b)) return 0;
    e->kind = (uint8_t)((e->kind | REL_SHARED_HOME) & ~REL_HOME_WAIT);
    doomo_snprintf(news, sizeof(news), "%s and %s made a home together!",
                   town_res(a)->name, town_res(b)->name);
    if (family_freewill_level() != FAMILY_WILL_SUBCONSCIOUS) sim_news_push(news);
    return 1;
}

int family_shared_encounter(int a, int b)
{
    const DoomoEdge *e = rel_find(a, b);
    const DoomoResident *ra, *rb;
    if (family_freewill_level() == FAMILY_WILL_OFF || !e ||
        (e->kind & (REL_SHARED_HOME | REL_HOME_WAIT)) || pair_reason(a, b)) return 0;
    ra = town_res(a); rb = town_res(b);
    /* This is called only after a real chat; an away resident's saved
     * activity does not put them there. The fixed daily roll precedes
     * both graph scans. */
    if (((ra->flags | rb->flags) & RF_TRAVELER) ||
        ra->activity != rb->activity || ra->activity < ACT_PARK || ra->activity > ACT_VAPE_SHOP ||
        !daily_yes(a, b, 0)) return 0;
    return form(a, b);
}

int family_shared_advise(int a, int b, int encourage)
{
    DoomoEdge *e = rel_find(a, b);
    if (e && (e->kind & REL_SHARED_HOME) && family_shared_partner(a) == b) return FAMHOME_ALREADY;
    if (!family_shared_eligible(a, b)) return FAMHOME_INELIGIBLE;
    if (!encourage) {
        e->kind |= REL_HOME_WAIT;
        return FAMHOME_WAIT;
    }
    e->kind &= (uint8_t)~REL_HOME_WAIT;
    return daily_yes(a, b, 1) && form(a, b) ? FAMHOME_FORMED : FAMHOME_THINKING;
}

void family_shared_normalize(void)
{
    uint8_t seen[(DOOMO_MAX_RESIDENTS + 7) / 8];
    int i;
    memset(seen, 0, sizeof(seen));
    for (i = 0; i < doomo_town.edge_count; i++) {
        DoomoEdge *e = &doomo_town.edges[i];
        if (!(e->kind & REL_SHARED_HOME)) continue;
        if (!shared_pair(e->a, e->b) ||
            ((seen[e->a >> 3] >> (e->a & 7)) & 1) || ((seen[e->b >> 3] >> (e->b & 7)) & 1)) {
            e->kind &= (uint8_t)~REL_SHARED_HOME;
            continue;
        }
        seen[e->a >> 3] |= (uint8_t)(1u << (e->a & 7));
        seen[e->b >> 3] |= (uint8_t)(1u << (e->b & 7));
        e->kind &= (uint8_t)~REL_HOME_WAIT;
    }
}
