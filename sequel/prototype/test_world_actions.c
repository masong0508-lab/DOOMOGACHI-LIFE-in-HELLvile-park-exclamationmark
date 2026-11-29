#include "world_actions.h"
#include "world_journal.h"
#include "rehearsal.h"
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    if (failures <= 20) fprintf(stderr, "line %d: %s\n", __LINE__, #x); } } while (0)
enum { CAP = 12, WIRE = 272 + CAP * HOOF_RESIDENT_WIRE };
static const uint32_t ids[] = {0, 20, 70000, 90000};

static void fixture(HoofWorld *w, HoofResident *r)
{
    HoofLegacy skills = {{80, 50, 40, 30}};
    unsigned i;
    memset(w, 0, sizeof *w); memset(r, 0, CAP * sizeof *r);
    w->household_id = 7;
    for (i = 0; i < 4; ++i) {
        CHECK(hoof_roster_add(r, &w->count, CAP, ids[i], 19 + i, 5,
                              40 - 5 * i, i < 3 ? 7 : 9, HOOF_NONE, HOOF_NONE, 1));
        r[i].learned.skills[0] = (uint8_t)(10 + i);
        r[i].vice.last_event = 90 + i;
        r[i].vice.pressure = (uint8_t)(7 + i);
        if (i < 3) {
            HoofHomeMember *m = &w->home.members[i];
            m->id = ids[i]; m->peer = HOOF_NONE;
            m->flags = HOOF_HOME_PRESENT | HOOF_HOME_ADULT | HOOF_HOME_JOB;
            m->hunger = 67; m->energy = 58; m->social = 64; m->health = 91;
            m->wage_skill = 40; m->action = HOOF_HOME_WORK;
        }
    }
    r[2].traits.parent[0] = 0; r[2].traits.parent[1] = 20;
    w->home.count = 3; w->home.day = 6;
    w->home.funds = 75; w->home.food = 8; w->home.materials = 9;
    w->home.members[0].action = w->home.members[1].action = HOOF_HOME_SOCIAL;
    w->home.members[0].peer = 20; w->home.members[1].peer = 0;
    CHECK(hoof_campaign_new(&w->campaign, 0, &skills));
    CHECK(hoof_campaign_supply(&w->campaign, 9, 0, 12, 1));
    CHECK(hoof_campaign_work(&w->campaign, 10, 0, HOOF_SURVEY, 7, 1) != HOOF_WORK_REJECTED);
}

static void unchanged(const HoofWorld *w, const HoofResident *r,
                       const HoofWorld *before, const HoofResident *people)
{
    CHECK(!memcmp(w, before, sizeof *w));
    CHECK(!memcmp(r, people, CAP * sizeof *r));
}

/* A command must produce a valid checkpoint without caller-side roster repairs. */
static void checkpoint(const HoofWorld *w, const HoofResident *r)
{
    HoofWorld saved = *w, loaded = {0};
    HoofResident people[CAP] = {0};
    uint8_t wire[WIRE], again[WIRE];
    size_t size = hoof_world_size(w->count);
    CHECK(hoof_world_valid(w, r, CAP));
    if (!saved.generation) saved.generation = 1;
    if (!hoof_world_encode(&saved, r, CAP, wire, size)) { CHECK(0); return; }
    CHECK(hoof_world_decode(&loaded, people, CAP, wire, size));
    CHECK(hoof_world_encode(&loaded, people, CAP, again, size) && !memcmp(wire, again, size));
}

static void selection(void)
{
    HoofWorld w, before; HoofResident r[CAP], people[CAP];
    HoofAge age; HoofVice vice; HoofTraits traits;
    fixture(&w, r);
    CHECK(hoof_world_valid(&w, r, CAP)); /* Generation zero must work before first save. */
    w.home.members[1].health = 0;
    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_select(&w, r, CAP, 20, 11, HOOF_HOUSEHOLD, 80, 90, 1));
    unchanged(&w, r, &before, people); /* Cached resident health is still 100. */
    checkpoint(&w, r); /* Incapacity is not death. */
    w.home.members[1].health = 65; r[1].health = 0;
    w.home.members[1].flags &= (uint8_t)~HOOF_HOME_PRESENT;
    age = r[1].age; vice = r[1].vice; traits = r[1].traits;
    CHECK(hoof_world_select(&w, r, CAP, 20, 11, HOOF_HOUSEHOLD, 80, 90, 1));
    CHECK(w.campaign.life.actor == 20 && w.campaign.life.left == 100 && w.campaign.serial == 11);
    CHECK(w.campaign.skills.skills[0] == 11 && r[0].learned.skills[0] == 80);
    CHECK(r[1].health == 65 && r[1].energy == 58 && r[0].hunger == 67);
    CHECK(!memcmp(&age, &r[1].age, sizeof age) && !memcmp(&vice, &r[1].vice, sizeof vice));
    CHECK(!memcmp(&traits, &r[1].traits, sizeof traits) && r[1].household == 7);
    CHECK(!(w.home.members[1].flags & HOOF_HOME_PRESENT) && w.generation == 0);
    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_select(&w, r, CAP, 70000, 11, HOOF_HOUSEHOLD, 0, 90, 1));
    unchanged(&w, r, &before, people);
    CHECK(hoof_world_select(&w, r, CAP, 90000, 12, HOOF_CITIZEN, 80, 90, 1));
    CHECK(w.home.count == 3 && r[3].household == 9 && w.campaign.skills.skills[0] == 13);
    checkpoint(&w, r);
}

static void mortality(void)
{
    HoofWorld w, before; HoofResident r[CAP], people[CAP];
    HoofResearch research; HoofHome home; uint32_t present = 0;
    const uint32_t cast[] = {0, 20, 70000};
    fixture(&w, r); research = w.campaign.research;
    w.home.members[1].flags &= (uint8_t)~HOOF_HOME_PRESENT;
    CHECK(hoof_world_death(&w, r, CAP, 20, 11, 1));
    CHECK(w.home.count == 2 && w.home.members[0].id == 0 && w.home.members[1].id == 70000);
    CHECK(w.home.members[0].peer == HOOF_NONE && w.home.members[0].action == HOOF_HOME_IDLE);
    CHECK(w.home.members[0].social == 64 && w.home.members[1].action == HOOF_HOME_WORK);
    CHECK(w.home.members[2].id == 0 && w.home.members[2].flags == 0);
    CHECK(r[1].age.reserve == 0 && r[1].health == 0 && r[1].household == 7 && r[1].energy == 58);
    CHECK(r[2].traits.parent[1] == 20 && w.campaign.life.left == 100 && w.campaign.life.actor == 0);
    CHECK(w.campaign.serial == 11 && !memcmp(&research, &w.campaign.research, sizeof research));
    CHECK(hoof_home_rehearsal(&w, r, CAP, cast, 3, 7, &present) && present == 5);
    checkpoint(&w, r);
    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_death(&w, r, CAP, 20, 12, 1));
    unchanged(&w, r, &before, people);
    home = w.home;
    CHECK(hoof_world_death(&w, r, CAP, 90000, 12, 1));
    CHECK(!memcmp(&home, &w.home, sizeof home) && w.campaign.life.left == 100);
    CHECK(hoof_world_death(&w, r, CAP, 0, 13, 1));
    CHECK(w.campaign.life.left == 99 && w.campaign.life.pending && w.home.count == 1);
    CHECK(r[0].learned.skills[0] == 80 && r[0].household == 7 && r[2].traits.parent[0] == 0);
    CHECK(w.home.funds == 75 && w.home.food == 8 && w.home.materials == 9 && w.home.day == 6);
    checkpoint(&w, r);
    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_death(&w, r, CAP, 70000, 14, 1));
    CHECK(!hoof_world_move(&w, r, CAP, 70000, 9, 14, 0, 0, 1));
    CHECK(!hoof_world_presence(&w, r, CAP, 70000, 14, 0, 1));
    CHECK(hoof_world_year(&w, r, CAP, 70000, 6, 14, 0, 0, 0, 1) == HOOF_AGE_REJECTED);
    unchanged(&w, r, &before, people);
    CHECK(hoof_world_select(&w, r, CAP, 70000, 14, HOOF_DESCENDANT, 50, 90, 1));
    CHECK(!w.campaign.life.pending && w.campaign.life.left == 99);
    CHECK(w.campaign.skills.skills[0] == 40 && r[2].learned.skills[0] == 40);
    CHECK(!memcmp(&research, &w.campaign.research, sizeof research));
    checkpoint(&w, r);
}

static void annual(void)
{
    HoofWorld w, saved, loaded; HoofResident r[CAP], people[CAP], after[CAP];
    uint8_t wire[WIRE]; uint16_t healthy, unhealthy;
    fixture(&w, r);
    w.home.members[1].health = 100;
    CHECK(hoof_world_year(&w, r, CAP, 20, 6, 11, 0, 0, 0, 1) == HOOF_AGE_LIVED);
    healthy = r[1].age.reserve;
    fixture(&w, r);
    w.home.members[1].health = 0;
    saved = w; saved.generation = 1;
    CHECK(hoof_world_encode(&saved, r, CAP, wire, hoof_world_size(w.count)));
    CHECK(hoof_world_decode(&loaded, after, CAP, wire, hoof_world_size(w.count)));
    CHECK(hoof_world_year(&w, r, CAP, 20, 6, 11, 0, 0, 0, 1) == HOOF_AGE_LIVED);
    unhealthy = r[1].age.reserve;
    CHECK(healthy - unhealthy == 50 && r[1].health == 0 && w.home.count == 3);
    CHECK(hoof_world_year(&loaded, after, CAP, 20, 6, 11, 0, 0, 0, 1) == HOOF_AGE_LIVED);
    CHECK(after[1].age.reserve == unhealthy && loaded.campaign.serial == w.campaign.serial);
    saved = w; memcpy(people, r, sizeof r);
    CHECK(hoof_world_year(&w, r, CAP, 20, 6, 12, 0, 0, 0, 1) == HOOF_AGE_REJECTED);
    unchanged(&w, r, &saved, people);
    checkpoint(&w, r);
    fixture(&w, r);
    r[1].age.reserve = 1;
    CHECK(hoof_world_year(&w, r, CAP, 20, 6, 11, 0, 0, 0, 1) == HOOF_AGE_PASSED);
    CHECK(w.home.count == 2 && w.campaign.life.left == 100 && r[1].age.age == 36);
    CHECK(w.home.members[0].peer == HOOF_NONE && r[2].traits.parent[1] == 20);
    r[0].age.reserve = 1;
    CHECK(hoof_world_year(&w, r, CAP, 0, 6, 12, 0, 0, 0, 1) == HOOF_AGE_PASSED);
    CHECK(w.home.count == 1 && w.campaign.life.left == 99 && w.campaign.life.pending);
    CHECK(r[0].learned.skills[0] == 80 && r[0].age.age == 41);
    checkpoint(&w, r);
}

static void membership(void)
{
    HoofWorld w, before; HoofResident r[CAP], people[CAP];
    uint32_t present = 0; const uint32_t cast[] = {0, 20, 70000, 90000};
    fixture(&w, r);
    CHECK(hoof_world_move(&w, r, CAP, 20, HOOF_NONE, 11, 0, 0, 1));
    CHECK(r[1].household == HOOF_NONE && r[1].health == 91 && r[1].hunger == 67 && r[1].energy == 58);
    CHECK(w.home.count == 2 && w.home.members[1].id == 70000 && w.home.members[0].peer == HOOF_NONE);
    CHECK(w.home.members[0].social == 64 && w.home.members[0].action == HOOF_HOME_IDLE);
    CHECK(hoof_home_rehearsal(&w, r, CAP, cast, 4, 15, &present) && present == 5);
    r[1].health = 53; r[1].hunger = 21;
    CHECK(hoof_world_move(&w, r, CAP, 20, 7, 12, HOOF_HOME_ADULT, 17, 1));
    CHECK(w.home.count == 3 && w.home.members[2].id == 20 && w.home.members[2].health == 53);
    CHECK(w.home.members[2].hunger == 21 && w.home.members[2].energy == 58);
    CHECK(w.home.members[2].flags == HOOF_HOME_ADULT && w.home.members[2].wage_skill == 17);
    CHECK(w.home.members[2].peer == HOOF_NONE && w.home.members[2].action == HOOF_HOME_NONE);
    CHECK(hoof_home_rehearsal(&w, r, CAP, cast, 4, 15, &present) && present == 5);
    CHECK(hoof_world_move(&w, r, CAP, 0, 9, 13, 0, 0, 1));
    CHECK(r[0].learned.skills[0] == 80 && w.campaign.life.actor == 0 && w.campaign.life.left == 100);
    CHECK(hoof_world_move(&w, r, CAP, 90000, 8, 14, 0, 0, 1));
    CHECK(w.home.count == 2 && r[3].household == 8);
    CHECK(w.home.day == 6 && w.home.funds == 75 && w.home.food == 8 && w.home.materials == 9);
    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_move(&w, r, CAP, 90000, 8, 15, 0, 0, 1));
    unchanged(&w, r, &before, people);
    checkpoint(&w, r);
    CHECK(hoof_world_move(&w, r, CAP, 20, 9, 15, 0, 0, 1));
    CHECK(hoof_world_move(&w, r, CAP, 70000, 9, 16, 0, 0, 1));
    CHECK(w.home.count == 0 && w.campaign.life.actor == 0);
    checkpoint(&w, r);
}

static void presence(void)
{
    HoofWorld w, before, expected, loaded = {0};
    HoofResident r[CAP], people[CAP], restored[CAP] = {0};
    uint8_t wire[WIRE];
    uint32_t present = 0;
    const uint32_t cast[] = {0, 20, 70000};
    fixture(&w, r); w.generation = 7;
    before = w; memcpy(people, r, sizeof r);
    CHECK(hoof_world_presence(&w, r, CAP, 20, 11, 0, 1));
    expected = before;
    expected.home.members[1].flags = HOOF_HOME_ADULT | HOOF_HOME_JOB;
    expected.campaign.serial = 11;
    unchanged(&w, r, &expected, people);
    /* The completed social activity remains history, including both peers. */
    CHECK(w.home.members[0].peer == 20 && w.home.members[1].peer == 0);
    CHECK(w.home.members[1].action == HOOF_HOME_SOCIAL && r[1].household == 7);
    CHECK(hoof_home_rehearsal(&w, r, CAP, cast, 3, 7, &present) && present == 5);
    CHECK(hoof_world_encode(&w, r, CAP, wire, hoof_world_size(w.count)));
    CHECK(hoof_world_decode(&loaded, restored, CAP, wire, hoof_world_size(w.count)));
    CHECK(loaded.home.members[1].flags == (HOOF_HOME_ADULT | HOOF_HOME_JOB));
    CHECK(loaded.campaign.serial == 11 && loaded.generation == 7);
    CHECK(hoof_home_day(&loaded.home, &loaded.campaign, 7, HOOF_PROJECTS));
    CHECK(loaded.home.members[1].action == HOOF_HOME_AWAY);
    CHECK(loaded.home.members[1].hunger == 67 && loaded.home.members[1].energy == 58);
    CHECK(loaded.home.members[1].social == 64 && loaded.home.members[1].health == 91);
    CHECK(loaded.home.members[0].peer == HOOF_NONE && loaded.home.members[1].peer == HOOF_NONE);
    CHECK(hoof_world_presence(&loaded, restored, CAP, 20, 12, 1, 1));
    CHECK(loaded.home.members[1].action == HOOF_HOME_AWAY); /* Yesterday's history. */
    CHECK(hoof_home_rehearsal(&loaded, restored, CAP, cast, 3, 7, &present) && present == 7);
    CHECK(hoof_home_day(&loaded.home, &loaded.campaign, 8, HOOF_PROJECTS));
    CHECK(loaded.home.members[1].action == HOOF_HOME_WORK);
    CHECK(loaded.home.members[1].hunger == 55 && loaded.home.members[1].energy == 30);
    CHECK(loaded.home.members[1].social == 56 && loaded.home.members[1].health == 91);
    CHECK(loaded.home.members[1].wage_skill == 40 && restored[1].household == 7);
    CHECK(loaded.campaign.life.actor == 0 && loaded.campaign.life.left == 100 && loaded.generation == 7);
    checkpoint(&loaded, restored);

    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_presence(&w, r, CAP, 20, 11, 1, 1)); /* Replayed event. */
    CHECK(!hoof_world_presence(&w, r, CAP, 20, 12, 0, 1)); /* Already away. */
    unchanged(&w, r, &before, people);
    CHECK(hoof_world_presence(&w, r, CAP, 20, 12, 1, 1));
    expected = before; expected.campaign.serial = 12;
    expected.home.members[1].flags = HOOF_HOME_PRESENT | HOOF_HOME_ADULT | HOOF_HOME_JOB;
    unchanged(&w, r, &expected, people);
    checkpoint(&w, r);

    /* Presence is not eligibility for player control: zero health is alive,
     * and ID zero and a dependent still have ordinary authorized transitions. */
    fixture(&w, r); w.home.members[0].health = 0;
    w.home.members[0].flags = HOOF_HOME_PRESENT;
    CHECK(hoof_world_presence(&w, r, CAP, 0, 11, 0, 1));
    CHECK(hoof_world_presence(&w, r, CAP, 0, UINT32_MAX, 1, 1));
    CHECK(w.home.members[0].flags == HOOF_HOME_PRESENT && w.home.members[0].health == 0);
    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_presence(&w, r, CAP, 0, 0, 0, 1)); /* Serial cannot wrap. */
    unchanged(&w, r, &before, people);
    checkpoint(&w, r);
}

static void rejects(void)
{
    HoofWorld w, before; HoofResident r[CAP], people[CAP];
    unsigned kind;
    for (kind = 0; kind < 10; ++kind) {
        fixture(&w, r);
        if (kind == 0) w.home.members[1].id = 25;
        if (kind == 1) w.home.members[0].peer = 70000;
        if (kind == 2) w.campaign.life.actor = 25;
        if (kind == 3) r[2].traits.parent[0] = 19;
        if (kind == 4) r[2].household = 9;
        if (kind == 5) { r[3].age.reserve = 0; r[3].health = 0; }
        if (kind == 6) w.count = HOOF_WORLD_MAX + 1u;
        before = w; memcpy(people, r, sizeof r);
        {
            size_t capacity = kind == 7 ? 3 : CAP;
            uint32_t event = kind == 8 ? 10 : 11;
            int allowed = kind != 9;
            uint32_t id = kind == 5 ? 90000 : 20;
            CHECK(!hoof_world_select(&w, r, capacity, id, event, HOOF_HOUSEHOLD, 0, 90, allowed));
            CHECK(!hoof_world_death(&w, r, capacity, id, event, allowed));
            CHECK(!hoof_world_move(&w, r, capacity, id, 8, event, 0, 0, allowed));
            CHECK(!hoof_world_presence(&w, r, capacity, id, event, 0, allowed));
            CHECK(hoof_world_year(&w, r, capacity, id, 6, event, 0, 0, 0, allowed) == HOOF_AGE_REJECTED);
        }
        unchanged(&w, r, &before, people);
    }
    fixture(&w, r); before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_valid(NULL, r, CAP) && !hoof_world_valid(&w, NULL, CAP));
    CHECK(!hoof_world_select(NULL, r, CAP, 20, 11, 0, 0, 0, 1));
    CHECK(!hoof_world_death(&w, NULL, CAP, 20, 11, 1));
    CHECK(!hoof_world_move(&w, r, CAP, 90000, 7, 11, HOOF_HOME_JOB, 30, 1));
    CHECK(!hoof_world_move(&w, r, CAP, 90000, 7, 11, 8, 0, 1));
    CHECK(!hoof_world_move(&w, r, CAP, 90000, 7, 11, HOOF_HOME_ADULT, 101, 1));
    CHECK(!hoof_world_move(&w, r, CAP, 20, 9, 11, HOOF_HOME_ADULT, 0, 1));
    CHECK(!hoof_world_select(&w, r, CAP, 20, 11, HOOF_CITIZEN + 1u, 0, 0, 1));
    CHECK(!hoof_world_select(&w, r, CAP, 20, 11, 0, 81, 0, 1));
    CHECK(!hoof_world_select(&w, r, CAP, 20, 11, 0, 0, 101, 1));
    CHECK(!hoof_world_select(&w, r, CAP, 0, 11, 0, 0, 0, 1));
    CHECK(hoof_world_year(&w, r, CAP, 20, 6, 11, 101, 0, 0, 1) == HOOF_AGE_REJECTED);
    CHECK(hoof_world_year(&w, r, CAP, 20, 6, 11, 0, 4, 0, 1) == HOOF_AGE_REJECTED);
    CHECK(hoof_world_year(&w, r, CAP, 20, 6, 11, 0, 0, 2, 1) == HOOF_AGE_REJECTED);
    CHECK(!hoof_world_death(&w, r, CAP, HOOF_NONE, 11, 1));
    CHECK(!hoof_world_move(&w, r, CAP, 17, 7, 11, 0, 0, 1));
    CHECK(!hoof_world_presence(NULL, r, CAP, 20, 11, 0, 1));
    CHECK(!hoof_world_presence(&w, NULL, CAP, 20, 11, 0, 1));
    CHECK(!hoof_world_presence(&w, r, CAP, 20, 11, -1, 1));
    CHECK(!hoof_world_presence(&w, r, CAP, 20, 11, 2, 1));
    CHECK(!hoof_world_presence(&w, r, CAP, 20, 11, 1, 1)); /* Already home. */
    CHECK(!hoof_world_presence(&w, r, CAP, 90000, 11, 0, 1)); /* Other home. */
    CHECK(!hoof_world_presence(&w, r, CAP, HOOF_NONE, 11, 0, 1));
    CHECK(!hoof_world_presence(&w, r, CAP, 65556, 11, 0, 1)); /* Low bits match 20. */
    unchanged(&w, r, &before, people);
    while (w.home.count < HOOF_HOME_MAX) {
        uint32_t id = 100000 + w.home.count;
        CHECK(hoof_roster_add(r, &w.count, CAP, id, 44, 5, 30, 7, HOOF_NONE, HOOF_NONE, 1));
        w.home.members[w.home.count] = w.home.members[2];
        w.home.members[w.home.count].id = id;
        ++w.home.count;
    }
    before = w; memcpy(people, r, sizeof r);
    CHECK(!hoof_world_move(&w, r, CAP, 90000, 7, 11, HOOF_HOME_ADULT, 20, 1));
    unchanged(&w, r, &before, people);
    checkpoint(&w, r);
}

typedef struct { uint8_t bank[2][WIRE]; size_t len[2], cut; } Disk;
static int disk_length(void *ctx, unsigned bank, size_t *size)
{
    Disk *d = ctx; *size = d->len[bank];
    return *size ? HOOF_IO_OK : HOOF_IO_MISSING;
}
static int disk_read(void *ctx, unsigned bank, size_t offset, uint8_t *out, size_t size)
{
    Disk *d = ctx;
    if (offset > d->len[bank] || size > d->len[bank] - offset) return HOOF_IO_ERROR;
    memcpy(out, d->bank[bank] + offset, size); return HOOF_IO_OK;
}
static int disk_write(void *ctx, unsigned bank, const uint8_t *data, size_t size)
{
    Disk *d = ctx; size_t written = size < d->cut ? size : d->cut;
    if (size > WIRE) return HOOF_IO_ERROR;
    memcpy(d->bank[bank], data, written); d->len[bank] = written;
    return written == size ? HOOF_IO_OK : HOOF_IO_ERROR;
}
static void recovery(void)
{
    Disk disk = {{{0}}, {0}, SIZE_MAX};
    HoofWorldStorage io = {&disk, disk_length, disk_read, disk_write};
    HoofWorld w, loaded, before; HoofResident r[CAP], people[CAP], prior[CAP];
    uint8_t scratch[WIRE]; unsigned i;
    const size_t cuts[] = {0, 17, 268, 591};
    fixture(&w, r);
    CHECK(hoof_world_journal_save(&io, &w, r, CAP, scratch, sizeof scratch) == HOOF_JOURNAL_OK);
    CHECK(w.generation == 1);
    CHECK(hoof_world_death(&w, r, CAP, 0, 11, 1));
    for (i = 0; i < sizeof cuts / sizeof cuts[0]; ++i) {
        disk.cut = cuts[i];
        CHECK(hoof_world_journal_save(&io, &w, r, CAP, scratch, sizeof scratch) == HOOF_JOURNAL_ERROR);
        CHECK(hoof_world_journal_load(&io, &loaded, people, CAP, scratch, sizeof scratch) == HOOF_JOURNAL_OK);
        CHECK(loaded.generation == 1 && loaded.home.count == 3 && loaded.campaign.life.left == 100);
        CHECK(people[0].age.reserve && !loaded.campaign.life.pending && loaded.campaign.serial == 10);
    }
    disk.cut = SIZE_MAX;
    CHECK(hoof_world_journal_save(&io, &w, r, CAP, scratch, sizeof scratch) == HOOF_JOURNAL_OK);
    CHECK(hoof_world_journal_load(&io, &loaded, people, CAP, scratch, sizeof scratch) == HOOF_JOURNAL_OK);
    CHECK(loaded.generation == 2 && loaded.home.count == 2 && loaded.campaign.life.left == 99);
    CHECK(!people[0].age.reserve && loaded.campaign.life.pending && loaded.home.members[0].peer == HOOF_NONE);
    before = loaded; memcpy(prior, people, sizeof people);
    CHECK(!hoof_world_death(&loaded, people, CAP, 0, 11, 1));
    unchanged(&loaded, people, &before, prior);
    CHECK(hoof_world_select(&loaded, people, CAP, 20, 12, HOOF_HOUSEHOLD, 50, 90, 1));
    CHECK(hoof_home_day(&loaded.home, &loaded.campaign, 7, HOOF_SURVEY));
    CHECK(loaded.campaign.research.work[HOOF_SURVEY] > 7 && loaded.campaign.life.left == 99);
    checkpoint(&loaded, people);
}

static void exhausted(void)
{
    HoofWorld w = {0}, before; HoofResident r[100] = {0}, prior[100];
    HoofLegacy skills = {{0}}; uint8_t wire[8272]; size_t i; uint32_t event = 1;
    w.household_id = 0;
    CHECK(hoof_campaign_new(&w.campaign, 0, &skills));
    for (i = 0; i < 100; ++i)
        CHECK(hoof_roster_add(r, &w.count, 100, (uint32_t)i, 4, 0, 30, 9, HOOF_NONE, HOOF_NONE, 1));
    for (i = 0; i < 100; ++i) {
        CHECK(hoof_world_death(&w, r, 100, (uint32_t)i, event++, 1));
        CHECK(w.campaign.life.left == 99 - i);
        if (i < 99) CHECK(hoof_world_select(&w, r, 100, (uint32_t)i + 1u,
                                           event++, HOOF_CITIZEN, 0, 0, 1));
    }
    CHECK(w.campaign.life.left == 0 && w.campaign.life.pending && w.home.count == 0);
    w.generation = 1;
    CHECK(hoof_world_encode(&w, r, 100, wire, sizeof wire));
    before = w; memcpy(prior, r, sizeof r);
    CHECK(!hoof_world_select(&w, r, 100, 0, event, HOOF_CITIZEN, 0, 0, 1));
    CHECK(!hoof_world_death(&w, r, 100, 0, event, 1));
    CHECK(!hoof_world_move(&w, r, 100, 0, 0, event, 0, 0, 1));
    CHECK(!hoof_world_presence(&w, r, 100, 0, event, 1, 1));
    CHECK(hoof_world_year(&w, r, 100, 0, 1, event, 0, 0, 0, 1) == HOOF_AGE_REJECTED);
    CHECK(!memcmp(&before, &w, sizeof w) && !memcmp(prior, r, sizeof r));
}

int main(void)
{
    selection(); mortality(); annual(); membership(); presence(); rejects(); recovery(); exhausted();
    printf("World household commands: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
