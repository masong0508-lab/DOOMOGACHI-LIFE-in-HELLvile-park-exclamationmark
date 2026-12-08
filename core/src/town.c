/* town.c - the data API of the saved world (owner: foundation).
 *
 * Relationship edges are kept SORTED by (a, b) with a < b, so rel_find()
 * is a binary search. When the graph is full, the weakest bond (smallest
 * |value|, special kinds protected) is evicted to make room.
 */
#include "doomo/playas.h"
#include "doomo/town.h"
#include "doomo/roster.h"
#include "doomo/rng.h"
#include "doomo/portrait.h"
#include "doomo/ui.h"
#include "doomo/look_pool.h"
#include "doomo/save_ext.h"
#include "doomo/plat_ext.h"          /* plat_busy (S2-10) */
#include "doomo/sim.h"                 /* sim_life_stage (LS0 migration) */
#include "doomo/res_live.h"            /* GBA-500: the 500 a new island moves in */
#include "doomo/save.h"                /* GBA-500: save_moved_away_forget */
#include "doomo/family.h"
#ifdef DOOMO_HAS_TALK
#include "doomo/talk.h"
#endif

DoomoTown doomo_town;

const char *const doomo_weekday_names[7] = {
    "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday",
    "Sunday"
};

const char *const doomo_rel_kind_names[REL_KIND_COUNT] = {
    "Acquaintance", "Friend", "Best Friend", "Dating", "Married", "Rival",
    "Nemesis", "Family", "Ex"
};

/* ====================================================================== */
/* residents                                                                */
DoomoResident *town_res(int id)
{
    if (id == DOOMO_PLAYER_ID) return &doomo_town.player;
    if (id < 0 || id >= DOOMO_MAX_RESIDENTS) return NULL;
    return TOWN_RES(id);
}

int town_alive(int id)
{
    DoomoResident *r = town_res(id);
    return r && r->status != RES_EMPTY && r->status != RES_DEAD;
}

#if DOOMO_RES_SLOTS
/* (GBA-500) the id -> slot table (town.h). A slot is free when its record is empty: an
 * id may hold an empty slot for a while (town_alloc gives one before the record is
 * written); the next town_bind of another id takes it over. */
DOOMO_RES_NONE_CONST DoomoResident doomo_res_none;

int town_bind(int id)
{
    int s, d, base, prev;
    if (id < 0 || id >= DOOMO_MAX_RESIDENTS) return -1;
    s = town_slot(id);
    if (s >= 0) return s;
    d = RES_DISTRICT(id);
    base = d ? DOOMO_LIVE_PER_DISTRICT : 0;
    /* a slot nobody holds first, then an empty one another id holds */
    for (s = base; s < base + DOOMO_LIVE_PER_DISTRICT; s++)
        if (!doomo_town.res_id[s]) break;
    if (s >= base + DOOMO_LIVE_PER_DISTRICT)
        for (s = base; s < base + DOOMO_LIVE_PER_DISTRICT; s++)
            if (doomo_town.res[s].status == RES_EMPTY) break;
    if (s >= base + DOOMO_LIVE_PER_DISTRICT) return -1;
    prev = town_slot_id(s);
    if (prev >= 0) doomo_town.res_slot[prev] = 0;
    memset(&doomo_town.res[s], 0, sizeof(DoomoResident));
    doomo_town.res_slot[id] = (uint8_t)(s - base + 1);
    doomo_town.res_id[s] = (uint16_t)(id + 1);
    return s;
}

void town_unbind(int id)
{
    int s;
    if (id < 0 || id >= DOOMO_MAX_RESIDENTS || (s = town_slot(id)) < 0) return;
    memset(&doomo_town.res[s], 0, sizeof(DoomoResident));
    doomo_town.res_slot[id] = 0;
    doomo_town.res_id[s] = 0;
}

int town_district_free(int district)
{
    int s, n = 0, base = district ? DOOMO_LIVE_PER_DISTRICT : 0;
    for (s = base; s < base + DOOMO_LIVE_PER_DISTRICT; s++)
        if (doomo_town.res[s].status == RES_EMPTY) n++;
    return n;
}

int town_alloc_peek(int district)
{
    int i, base = district ? DOOMO_DISTRICT_SIZE : 0;
    if (!town_district_free(district ? 1 : 0)) return -1;
    for (i = 0; i < DOOMO_DISTRICT_SIZE; i++)
        if (TOWN_RES(base + i)->status == RES_EMPTY) return base + i;
    return -1;
}

int town_alloc(int district)
{
    int id = town_alloc_peek(district);
    return id >= 0 && town_bind(id) >= 0 ? id : -1;
}

void town_free(int id)
{
    int i, n;
    if (id < 0 || id >= DOOMO_MAX_RESIDENTS) return;
#ifdef DOOMO_HAS_TALK
    talk_forget_departed(id);
#endif
    town_unbind(id);
    rel_remove_all(id);
    /* forget its graves too, so a new citizen in the slot is not mourned */
    for (i = 0, n = 0; i < doomo_town.grave_count; i++)
        if (doomo_town.graves[i].resident != id) doomo_town.graves[n++] = doomo_town.graves[i];
    doomo_town.grave_count = (uint16_t)n;
    portrait_invalidate(id);
#if LOOK_POOL_SAVED
    look_pool_drop(id);                         /* CR5: the deep parts of whoever was there */
#endif
}

int town_count(int status)
{
    int s, n = 0;
    for (s = 0; s < DOOMO_LIVE_RESIDENTS; s++) {
        int st = doomo_town.res[s].status;
        if (status < 0 ? st != RES_EMPTY : st == status) n++;
    }
    return n;
}

int town_count_district(int district, int status)
{
    int s, n = 0, base = district ? DOOMO_LIVE_PER_DISTRICT : 0;
    for (s = base; s < base + DOOMO_LIVE_PER_DISTRICT; s++) {
        int st = doomo_town.res[s].status;
        if (status < 0 ? st != RES_EMPTY : st == status) n++;
    }
    return n;
}
#else
int town_bind(int id) { return id >= 0 && id < DOOMO_MAX_RESIDENTS ? id : -1; }

void town_unbind(int id)
{
    if (id >= 0 && id < DOOMO_MAX_RESIDENTS) memset(&doomo_town.res[id], 0, sizeof(DoomoResident));
}

int town_district_free(int district) { return DOOMO_DISTRICT_SIZE - town_count_district(district, -1); }

int town_alloc(int district)
{
    int i, base = district ? DOOMO_DISTRICT_SIZE : 0;
    for (i = 0; i < DOOMO_DISTRICT_SIZE; i++)
        if (doomo_town.res[base + i].status == RES_EMPTY) return base + i;
    return -1;
}

void town_free(int id)
{
    int i, n;
    if (id < 0 || id >= DOOMO_MAX_RESIDENTS) return;
#ifdef DOOMO_HAS_TALK
    talk_forget_departed(id);
#endif
    memset(&doomo_town.res[id], 0, sizeof(DoomoResident));
    rel_remove_all(id);
    /* forget its graves too, so a new citizen in the slot is not mourned */
    for (i = 0, n = 0; i < doomo_town.grave_count; i++)
        if (doomo_town.graves[i].resident != id) doomo_town.graves[n++] = doomo_town.graves[i];
    doomo_town.grave_count = (uint16_t)n;
    portrait_invalidate(id);
#if LOOK_POOL_SAVED
    look_pool_drop(id);                         /* CR5: the deep parts of whoever was there */
#endif
}

int town_count(int status)
{
    int i, n = 0;
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        int s = doomo_town.res[i].status;
        if (status < 0 ? s != RES_EMPTY : s == status) n++;
    }
    return n;
}

int town_count_district(int district, int status)
{
    int i, n = 0, base = district ? DOOMO_DISTRICT_SIZE : 0;
    for (i = base; i < base + DOOMO_DISTRICT_SIZE; i++) {
        int s = doomo_town.res[i].status;
        if (status < 0 ? s != RES_EMPTY : s == status) n++;
    }
    return n;
}
#endif

static int lower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }

int town_find_by_name(const char *name)
{
    int i, j, pass;
    if (!name || !*name) return -1;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
            const DoomoResident *r = TOWN_RES(i);
            if (r->status == RES_EMPTY) continue;
            for (j = 0; j < DOOMO_NAME_LEN; j++) {
                int a = (unsigned char)r->name[j], b = (unsigned char)name[j];
                if (pass) { a = lower(a); b = lower(b); }
                if (a != b) break;
                if (a == 0) return i;
            }
        }
    }
    return -1;
}

void town_premade_record(int id, DoomoResident *out)
{
    const DoomoResident *p = (id >= 0 && id < DOOMO_MAX_RESIDENTS) ? roster_premade(id) : NULL;
    /* (LS0: the ROM record already carries its life stage, roster_build.py,
     * so an untouched premade costs 0 save bits) */
    if (p) { *out = *p; return; }
    if (id < DOOMO_DISTRICT_SIZE) resident_generate(out, 0xD00D0000u + (uint32_t)id);
    else resident_generate_hellborn(out, 0xD00D0000u + (uint32_t)id);
}

void town_random_record(uint32_t seed, int id, DoomoResident *out)
{
    uint32_t s = doomo_hash32(seed * 2654435761u + (uint32_t)id * 40503u + 0x51ED270Bu);
    if (id < DOOMO_DISTRICT_SIZE) resident_generate(out, s);
    else resident_generate_hellborn(out, s);
}

/* ====================================================================== */
/* life stage of old saves (LS0)                                            */
static int v1_newborn(const DoomoResident *r)
{
    /* sim_make_baby() before LS0: ROMANCE_NONE, tiny body, pyjamas, no
     * beard and never RF_CUSTOM (a creator edit sets it) */
    return !(r->flags & RF_CUSTOM) && RES_ROMANCE(r) == ROMANCE_NONE &&
           RES_LOOK(r, GF_BODY) == BODY_TINY && RES_LOOK(r, GF_TOP) == TOP_PAJAMAS &&
           RES_LOOK(r, GF_FACIAL_HAIR) == FHAIR_NONE;
}

int town_life_migrate_v1(void)
{
    int i, n = 0;
    for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
        DoomoResident *r = TOWN_RES(i);
        int stage;
        if (r->status == RES_EMPTY || RES_STAGE(r) != LIFE_ADULT) continue;
        stage = sim_life_stage(i);          /* the roster's, while they keep its name */
        if (stage == LIFE_ADULT && v1_newborn(r)) stage = LIFE_BABY;
        if (stage != LIFE_ADULT) { resident_set_stage(r, stage); n++; }
    }
    return n;
}

/* ====================================================================== */
/* relationship graph                                                       */
static uint32_t ekey(const DoomoEdge *e) { return ((uint32_t)e->a << 16) | e->b; }

#if DOOMO_RES_SLOTS
/* (GBA-500) an edge needs both ends in town: an id with no slot has none */
static int valid_id(int id) { return id == DOOMO_PLAYER_ID || (id >= 0 && id < DOOMO_MAX_RESIDENTS && town_slot(id) >= 0); }
#else
static int valid_id(int id) { return id >= 0 && id <= DOOMO_PLAYER_ID; }
#endif

/* index of the first edge with key >= k */
static int lower_bound(uint32_t k)
{
    int lo = 0, hi = doomo_town.edge_count;
    while (lo < hi) {
        int mid = (lo + hi) >> 1;
        if (ekey(&doomo_town.edges[mid]) < k) lo = mid + 1; else hi = mid;
    }
    return lo;
}

DoomoEdge *rel_find(int a, int b)
{
    int i;
    uint32_t k;
    if (a == b || !valid_id(a) || !valid_id(b)) return NULL;
    if (a > b) { int t = a; a = b; b = t; }
    k = ((uint32_t)a << 16) | (uint32_t)b;
    i = lower_bound(k);
    if (i < doomo_town.edge_count && ekey(&doomo_town.edges[i]) == k)
        return &doomo_town.edges[i];
    return NULL;
}

static int edge_strength(const DoomoEdge *e)
{
    int v = e->value < 0 ? -e->value : e->value;
    switch (e->kind & REL_KIND_MASK) {
    case REL_MARRIED: case REL_FAMILY: v += 400; break;
    case REL_DATING: v += 300; break;
    case REL_BEST_FRIEND: case REL_NEMESIS: v += 150; break;
    case REL_EX: v += 50; break;
    default: break;
    }
    if (e->kind & (REL_CRUSH_AB | REL_CRUSH_BA)) v += 60;
    if (e->kind & REL_SHARED_HOME) v += 600;
    if (e->a == playas_slot() || e->b == playas_slot()) v += 200;   /* PA7: the avatar */
    return v;
}

/* S3-1: open a gap at edge i of n edges (the edges i..n-1 move up by one). The GBA's libc memmove copies a block
 * that is only 2-byte aligned byte by byte (about 11 cycles a byte): a new bond among 1,500 edges moved ~4.6 KB,
 * 3-7 ms inside one tick, a 50 ms frame on a screen already near its budget. The edges are 6-byte records on
 * 2-byte boundaries: three halfwords each, four halfwords a round, from the top down. (A struct copy becomes a
 * memcpy call per edge, and a plain copy loop becomes the memmove call again: hence the halfword type that may
 * alias the records and the attribute.) The host tests build it too (core/Makefile). */
#if defined(DOOMO_PLATFORM_GBA) || defined(DOOMO_EDGE_GAP_LOOP)
typedef uint16_t __attribute__((may_alias)) EdgeHalf;
/* clang (Termux host build) has no 'optimize' attribute and -Werror makes the warning fatal; GCC keeps it */
#if defined(__clang__)
#define EDGE_NO_DISTRIBUTE
#else
#define EDGE_NO_DISTRIBUTE __attribute__((optimize("no-tree-loop-distribute-patterns")))
#endif
EDGE_NO_DISTRIBUTE
static void edges_open_gap(int i, int n)
{
    const EdgeHalf *s = (const EdgeHalf *)&doomo_town.edges[n];
    EdgeHalf *d = (EdgeHalf *)&doomo_town.edges[n + 1];
    int h = (n - i) * 3;
    for (; h >= 4; h -= 4) {
        s -= 4; d -= 4;
        d[3] = s[3]; d[2] = s[2]; d[1] = s[1]; d[0] = s[0];
    }
    while (h-- > 0) *--d = *--s;
}
/* and the other way: close the gap at edge i of n (the edges i+1..n-1 move down by one), from the bottom up */
EDGE_NO_DISTRIBUTE
static void edges_close_gap(int i, int n)
{
    EdgeHalf *d = (EdgeHalf *)&doomo_town.edges[i];
    const EdgeHalf *s = d + 3;
    int h = (n - i - 1) * 3;
    for (; h >= 4; h -= 4) {
        d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
        d += 4; s += 4;
    }
    while (h-- > 0) *d++ = *s++;
}
#else
#define edges_open_gap(i, n) \
    memmove(&doomo_town.edges[(i) + 1], &doomo_town.edges[(i)], (size_t)((n) - (i)) * sizeof(DoomoEdge))
#define edges_close_gap(i, n) \
    memmove(&doomo_town.edges[(i)], &doomo_town.edges[(i) + 1], (size_t)((n) - (i) - 1) * sizeof(DoomoEdge))
#endif

#if DOOMO_RES_SLOTS
int rel_edge_strength(const DoomoEdge *e) { return edge_strength(e); }   /* GBA-500: save.c */
#endif

void rel_remove_at(int i)
{
    int n = doomo_town.edge_count;
    if (i < 0 || i >= n) return;
    edges_close_gap(i, n);
    doomo_town.edge_count = (uint16_t)(n - 1);
}

DoomoEdge *rel_get_or_add(int a, int b)
{
    int i, n;
    uint32_t k;
    DoomoEdge *e = rel_find(a, b);
    if (e) return e;
    if (a == b || !valid_id(a) || !valid_id(b)) return NULL;
    if (a > b) { int t = a; a = b; b = t; }
    if (doomo_town.edge_count >= DOOMO_LIVE_EDGES) {
        int best = -1, bs = 0x7FFF;
        for (i = 0; i < doomo_town.edge_count; i++) {
            int s;
            if (doomo_town.edges[i].kind & REL_SHARED_HOME) continue;
            s = edge_strength(&doomo_town.edges[i]);
            if (s < bs) { bs = s; best = i; }
        }
        if (best < 0) return NULL;
        rel_remove_at(best);
    }
    k = ((uint32_t)a << 16) | (uint32_t)b;
    i = lower_bound(k);
    n = doomo_town.edge_count;
    edges_open_gap(i, n);
    e = &doomo_town.edges[i];
    e->a = (uint16_t)a;
    e->b = (uint16_t)b;
    e->value = 0;
    e->kind = REL_ACQUAINTANCE;
    doomo_town.edge_count = (uint16_t)(n + 1);
    return e;
}

int rel_value(int a, int b)
{
    DoomoEdge *e = rel_find(a, b);
    return e ? e->value : 0;
}

int rel_kind(int a, int b)
{
    DoomoEdge *e = rel_find(a, b);
    return e ? (e->kind & REL_KIND_MASK) : -1;
}

static int is_auto_kind(int k)
{
    return k == REL_ACQUAINTANCE || k == REL_FRIEND || k == REL_BEST_FRIEND ||
           k == REL_RIVAL || k == REL_NEMESIS;
}

/* Values drive the casual kinds; special bonds (dating, married, family,
 * ex) only change through rel_set_kind (the life sim). Becoming friends
 * counts PROG_FRIENDSHIPS (and PROG_CROSS_BORDER_FRIENDS across the wall),
 * so the sim must not count those again. */
void rel_adjust(int a, int b, int delta)
{
    DoomoEdge *e = rel_get_or_add(a, b);
    int v, k, nk;
    if (!e) return;
    v = e->value + delta;
    v = DOOMO_CLAMP(v, -100, 100);
    e->value = (int8_t)v;
    k = e->kind & REL_KIND_MASK;
    if (!is_auto_kind(k)) return;
    if (v >= 70) nk = REL_BEST_FRIEND;
    else if (v >= 25) nk = REL_FRIEND;
    else if (v <= -70) nk = REL_NEMESIS;
    else if (v <= -25) nk = REL_RIVAL;
    else nk = REL_ACQUAINTANCE;
    /* a little hysteresis: friends stay friends until they drop below 15 */
    if (k == REL_FRIEND && nk == REL_ACQUAINTANCE && v >= 15) nk = REL_FRIEND;
    if (k == REL_RIVAL && nk == REL_ACQUAINTANCE && v <= -15) nk = REL_RIVAL;
    /* ... and the two extremes hold too (best friends until below 60, nemeses
     * until above -60), so a bond hovering at 70 or -70 does not flip back and
     * forth and post its headline again each time it crosses */
    if (k == REL_BEST_FRIEND && nk == REL_FRIEND && v >= 60) nk = REL_BEST_FRIEND;
    if (k == REL_NEMESIS && nk == REL_RIVAL && v <= -60) nk = REL_NEMESIS;
    if (nk != k) {
        int ea = e->a, eb = e->b;
        e->kind = (uint8_t)((e->kind & ~REL_KIND_MASK) | nk);
        if ((nk == REL_FRIEND || nk == REL_BEST_FRIEND) &&
            k != REL_FRIEND && k != REL_BEST_FRIEND) {
            progress_add(PROG_FRIENDSHIPS, 1);
            if (ea < DOOMO_MAX_RESIDENTS && eb < DOOMO_MAX_RESIDENTS &&
                RES_DISTRICT(ea) != RES_DISTRICT(eb))
                progress_add(PROG_CROSS_BORDER_FRIENDS, 1);
        }
    }
}

void rel_set_kind(int a, int b, int kind)
{
    DoomoEdge *e;
    if (kind < 0 || kind >= REL_KIND_COUNT) return;
    e = rel_get_or_add(a, b);
    if (e) e->kind = (uint8_t)((e->kind & ~REL_KIND_MASK) | kind);
}

int rel_list(int a, uint16_t *out_ids, int max)
{
    static int8_t vals[256];
    int i, n = 0;
    if (max > 256) max = 256;
    if (max <= 0 || !out_ids) return 0;
    for (i = 0; i < doomo_town.edge_count; i++) {
        const DoomoEdge *e = &doomo_town.edges[i];
        int other, j;
        if (e->a == a) other = e->b;
        else if (e->b == a) other = e->a;
        else continue;
        /* insertion into the top-`max` list, sorted by value desc */
        j = n < max ? n : max - 1;
        if (n == max && e->value <= vals[max - 1]) continue;
        while (j > 0 && vals[j - 1] < e->value) {
            vals[j] = vals[j - 1];
            out_ids[j] = out_ids[j - 1];
            j--;
        }
        vals[j] = e->value;
        out_ids[j] = (uint16_t)other;
        if (n < max) n++;
    }
    return n;
}

void rel_remove_all(int a)
{
    int i, n = 0;
    for (i = 0; i < doomo_town.edge_count; i++) {
        const DoomoEdge *e = &doomo_town.edges[i];
        if (e->a == a || e->b == a) continue;
        doomo_town.edges[n++] = *e;
    }
    doomo_town.edge_count = (uint16_t)n;
}

int rel_has_crush(int from, int to)
{
    DoomoEdge *e = rel_find(from, to);
    if (!e) return 0;
    return (e->kind & (from < to ? REL_CRUSH_AB : REL_CRUSH_BA)) != 0;
}

void rel_set_crush(int from, int to, int on)
{
    DoomoEdge *e;
    uint8_t bit;
    if (on) e = rel_get_or_add(from, to);
    else e = rel_find(from, to);
    if (!e) return;
    bit = (uint8_t)(from < to ? REL_CRUSH_AB : REL_CRUSH_BA);
    if (on) e->kind |= bit; else e->kind &= (uint8_t)~bit;
}

void rel_normalize(void)
{
    static const int gaps[] = { 701, 301, 132, 57, 23, 10, 4, 1 };
    int i, n = 0, g;
    DoomoEdge *E = doomo_town.edges;
    int count = doomo_town.edge_count;
    if (count > DOOMO_LIVE_EDGES) count = DOOMO_LIVE_EDGES;
    /* fix up and drop junk */
    for (i = 0; i < count; i++) {
        DoomoEdge e = E[i];
        int k = e.kind & REL_KIND_MASK;
        if (e.a == e.b || !valid_id(e.a) || !valid_id(e.b)) continue;
        if (e.a > e.b) {
            uint16_t t = e.a; uint8_t c = e.kind;
            e.a = e.b; e.b = t;
            e.kind = (uint8_t)((c & ~(REL_CRUSH_AB | REL_CRUSH_BA)) |
                               ((c & REL_CRUSH_AB) ? REL_CRUSH_BA : 0) |
                               ((c & REL_CRUSH_BA) ? REL_CRUSH_AB : 0));
        }
        if (k >= REL_KIND_COUNT) k = REL_ACQUAINTANCE;
        e.kind = (uint8_t)((e.kind & (REL_SHARED_HOME | REL_HOME_WAIT | REL_CRUSH_AB | REL_CRUSH_BA)) | k);
        if (e.value < -100) e.value = -100;
        E[n++] = e;
    }
    /* shell sort by key */
    for (g = 0; g < DOOMO_COUNTOF(gaps); g++) {
        int gap = gaps[g];
        plat_busy_step(PLAT_BUSY_KEEP, 0);   /* S2-10: the sort of ~2,000 edges is 0.17 s on the GBA: a step a pass */
        for (i = gap; i < n; i++) {
            DoomoEdge t = E[i];
            uint32_t k = ekey(&t);
            int j = i;
            while (j >= gap && ekey(&E[j - gap]) > k) {
                E[j] = E[j - gap];
                j -= gap;
            }
            E[j] = t;
        }
    }
    /* dedupe (keep the first) */
    if (n > 1) {
        int w = 1;
        for (i = 1; i < n; i++)
            if (ekey(&E[i]) != ekey(&E[w - 1])) E[w++] = E[i];
        n = w;
    }
    doomo_town.edge_count = (uint16_t)n;
    family_shared_normalize();
}

/* ====================================================================== */
/* inventory, graves, clock                                                 */
int inv_count(int item)
{
    if (item <= ITEM_NONE || item >= ITEM_COUNT) return 0;
    return doomo_town.items[item];
}

int inv_add(int item, int n)
{
    int c;
    if (item <= ITEM_NONE || item >= ITEM_COUNT) return 0;
    c = doomo_town.items[item] + n;
    c = DOOMO_CLAMP(c, 0, 99);
    doomo_town.items[item] = (uint8_t)c;
    return c;
}

int inv_take(int item, int n)
{
    if (item <= ITEM_NONE || item >= ITEM_COUNT || n < 0) return 0;
    if (doomo_town.items[item] < n) return 0;
    doomo_town.items[item] = (uint8_t)(doomo_town.items[item] - n);
    return 1;
}

int inv_total(void)
{
    int i, t = 0;
    for (i = 1; i < ITEM_COUNT; i++) t += doomo_town.items[i];
    return t;
}

void grave_add(int resident_id)
{
    int i, n = doomo_town.grave_count;
    if (resident_id < 0 || resident_id >= DOOMO_MAX_RESIDENTS) return;
    for (i = 0; i < n; i++)
        if (doomo_town.graves[i].resident == resident_id) return;
    if (n >= DOOMO_MAX_GRAVES) {
        memmove(&doomo_town.graves[0], &doomo_town.graves[1],
                (DOOMO_MAX_GRAVES - 1) * sizeof(DoomoGrave));
        n = DOOMO_MAX_GRAVES - 1;
    }
    doomo_town.graves[n].resident = (uint16_t)resident_id;
    doomo_town.graves[n].day = (uint16_t)(doomo_town.day > 0xFFFF ? 0xFFFF : doomo_town.day);
    doomo_town.grave_count = (uint16_t)(n + 1);
}

int town_hour(void) { return (doomo_town.minute / 60) % 24; }

int town_is_night(void)
{
    int h = town_hour();
    return h >= 21 || h < 6;
}

void town_time_str(char *buf, int cap)
{
    int h = town_hour(), m = doomo_town.minute % 60;
    if (opt_get(OPT_CLOCK_24H)) doomo_snprintf(buf, cap, "%02d:%02d", h, m);
    else doomo_snprintf(buf, cap, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM");
}

/* ====================================================================== */
/* new islands                                                              */
static void random_edges(uint32_t seed)
{
    DoomoRng r;
    int i, j, n = 0;
    rng_seed(&r, seed ^ 0xED6E5EEDu);
    for (i = 0; i < DOOMO_MAX_RESIDENTS && n < DOOMO_LIVE_EDGES - 4; i++) {
        int links;
        if (DOOMO_RES_SLOTS && town_slot(i) < 0) continue;     /* GBA-500: not in town */
        links = rng_range(&r, 3);
        for (j = 0; j < links && n < DOOMO_LIVE_EDGES - 4; j++) {
            DoomoEdge *e = &doomo_town.edges[n];
            int other, roll = rng_range(&r, 100), kind, v;
#if DOOMO_RES_SLOTS
            /* GBA-500: someone who lives here (a slot, then its id) */
            if (rng_chance(&r, 75)) {
                int base = i < DOOMO_DISTRICT_SIZE ? 0 : DOOMO_LIVE_PER_DISTRICT;
                other = town_slot_id(base + rng_range(&r, DOOMO_LIVE_PER_DISTRICT));
            } else {
                other = town_slot_id(rng_range(&r, DOOMO_LIVE_RESIDENTS));
            }
            if (other < 0) continue;
#else
            if (rng_chance(&r, 75)) {
                int base = i < DOOMO_DISTRICT_SIZE ? 0 : DOOMO_DISTRICT_SIZE;
                other = base + rng_range(&r, DOOMO_DISTRICT_SIZE);
            } else {
                other = rng_range(&r, DOOMO_MAX_RESIDENTS);
            }
#endif
            if (other == i) continue;
            if (roll < 40)      { kind = REL_FRIEND; v = rng_between(&r, 25, 65); }
            else if (roll < 60) { kind = REL_ACQUAINTANCE; v = rng_between(&r, -10, 20); }
            else if (roll < 68) { kind = REL_BEST_FRIEND; v = rng_between(&r, 70, 100); }
            else if (roll < 78) { kind = REL_RIVAL; v = rng_between(&r, -60, -25); }
            else if (roll < 86) { kind = REL_FAMILY; v = rng_between(&r, 20, 90); }
            else if (roll < 92) { kind = REL_DATING; v = rng_between(&r, 50, 95); }
            else if (roll < 95) { kind = REL_MARRIED; v = rng_between(&r, 60, 100); }
            else if (roll < 97) { kind = REL_NEMESIS; v = rng_between(&r, -100, -70); }
            else                { kind = REL_EX; v = rng_between(&r, -40, 20); }
            e->a = (uint16_t)i;
            e->b = (uint16_t)other;
            e->value = (int8_t)v;
            e->kind = (uint8_t)kind;
            if (rng_chance(&r, 6)) e->kind |= REL_CRUSH_AB;
            n++;
        }
    }
    doomo_town.edge_count = (uint16_t)n;
    rel_normalize();
}

void town_new(int mode, uint32_t seed, int population)
{
    uint8_t opt[DOOMO_OPT_BYTES];
    uint8_t unl[DOOMO_UNLOCK_BITS / 8];
    int i;
    DoomoResident *p;

    plat_busy(PLAT_BUSY_BUILD); /* S2-10: a new town and the sim's start after it take 2 s on the GBA: a card */
    memcpy(opt, doomo_town.opt, sizeof(opt));
    memcpy(unl, doomo_town.unlocks, sizeof(unl));
    memset(&doomo_town, 0, sizeof(doomo_town));
    memcpy(doomo_town.opt, opt, sizeof(opt));
    memcpy(doomo_town.unlocks, unl, sizeof(unl));

    doomo_town.mode = (uint8_t)(mode == TOWN_STORY ? TOWN_STORY : TOWN_FREEPLAY);
    doomo_town.seed = seed;
    doomo_town.population = (uint8_t)DOOMO_CLAMP(population, TOWN_POP_EMPTY, TOWN_POP_RANDOM);
    doomo_town.minute = 8 * 60;
    doomo_town.money = DOOMO_START_MONEY;
    doomo_town.items[ITEM_CUPCAKE] = 3;
    doomo_town.items[ITEM_ONIGIRI] = 2;
    doomo_town.items[ITEM_MILK] = 2;
    doomo_town.items[ITEM_SOAP] = 2;
    doomo_town.items[ITEM_FLOWERS] = 1;
    doomo_town.items[ITEM_HOLY_WATER] = 1;
    doomo_town.story.hp = 100;

    p = &doomo_town.player;
    resident_default(p);
    memcpy(p->name, "You", 4);
    p->flags = RF_PLAYER | RF_CUSTOM;

#if DOOMO_RES_SLOTS
    save_moved_away_forget();   /* (GBA-500) an old save's "moved away" news is not this island's */
    /* (GBA-500) the island's 500: the default set (res_live.h), bound in id order */
    if (doomo_town.population != TOWN_POP_EMPTY)
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++)
            if (res_live_default(i)) town_bind(i);
#endif
    if (doomo_town.population == TOWN_POP_PREMADE) {
        int n = 0;
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
            if (DOOMO_RES_SLOTS && town_slot(i) < 0) { plat_busy_step(i, DOOMO_MAX_RESIDENTS); continue; }
            town_premade_record(i, TOWN_RES(i));
            resident_sanitize(TOWN_RES(i));
            plat_busy_step(i, DOOMO_MAX_RESIDENTS);
        }
        for (i = 0; i < doomo_roster_edge_count && n < DOOMO_LIVE_EDGES; i++) {
            if (DOOMO_RES_SLOTS && (!valid_id(doomo_roster_edges[i].a) || !valid_id(doomo_roster_edges[i].b)))
                continue;                   /* GBA-500: both ends must have moved in */
            doomo_town.edges[n++] = doomo_roster_edges[i];
        }
        doomo_town.edge_count = (uint16_t)n;
        rel_normalize();
    } else if (doomo_town.population == TOWN_POP_RANDOM) {
        for (i = 0; i < DOOMO_MAX_RESIDENTS; i++) {
            if (DOOMO_RES_SLOTS && town_slot(i) < 0) { plat_busy_step(i, DOOMO_MAX_RESIDENTS); continue; }
            town_random_record(seed, i, TOWN_RES(i));
            plat_busy_step(i, DOOMO_MAX_RESIDENTS);
        }
        random_edges(seed);
    }
    save_ext_reset_all();       /* save_ext.h: module data back to defaults */
}
