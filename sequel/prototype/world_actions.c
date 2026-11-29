#include "world_actions.h"
#include "control.h"
#include <string.h>

static int command(const HoofWorld *w, const HoofResident *r, size_t cap,
                    uint32_t event, int authorized)
{
    return authorized && w && event > w->campaign.serial && hoof_world_valid(w, r, cap);
}

static int home_index(const HoofHome *home, uint32_t id)
{
    unsigned i;
    for (i = 0; i < home->count; ++i)
        if (home->members[i].id == id) return (int)i;
    return -1;
}

/* Stage the same owners that HFW1 applies to saved resident records. */
static HoofResident current(const HoofWorld *w, const HoofResident *person)
{
    HoofResident result = *person;
    int index = home_index(&w->home, person->traits.id);
    if (index >= 0) {
        const HoofHomeMember *m = &w->home.members[index];
        result.hunger = m->hunger; result.energy = m->energy;
        result.social = m->social; result.health = m->health;
    }
    if (person->traits.id == w->campaign.life.actor) result.learned = w->campaign.skills;
    return result;
}

static void remove_member(HoofHome *home, uint32_t id)
{
    int index = home_index(home, id);
    unsigned i;
    if (index < 0) return;
    for (i = 0; i < home->count; ++i) {
        HoofHomeMember *m = &home->members[i];
        if (m->peer == id) {
            m->peer = HOOF_NONE;
            m->action = HOOF_HOME_IDLE;
        }
    }
    --home->count;
    memmove(&home->members[index], &home->members[index + 1],
            (home->count - (unsigned)index) * sizeof home->members[0]);
    memset(&home->members[home->count], 0, sizeof home->members[0]);
}

int hoof_world_select(HoofWorld *w, HoofResident *r, size_t cap,
                      uint32_t id, uint32_t event, unsigned relation,
                      unsigned transfer, unsigned travel, int authorized)
{
    const HoofResident *old, *next;
    HoofResident source, target;
    HoofCampaign campaign;
    HoofCandidate candidate;
    if (!command(w, r, cap, event, authorized) || id == w->campaign.life.actor) return 0;
    old = hoof_roster_find(r, w->count, w->campaign.life.actor);
    next = hoof_roster_find(r, w->count, id);
    if (!next) return 0; /* The validated world already guarantees its actor. */
    source = current(w, old); target = current(w, next);
    if (!hoof_control_candidate(&target, relation, transfer, travel, 1, &candidate)) return 0;
    campaign = w->campaign;
    if (campaign.life.pending) {
        if (!hoof_campaign_choose(&campaign, event, &candidate, 1)) return 0;
    } else if (!hoof_campaign_switch(&campaign, event, &candidate, 1)) return 0;
    target.learned = campaign.skills;
    r[old - r] = source; r[next - r] = target; w->campaign = campaign;
    return 1;
}
int hoof_world_death(HoofWorld *w, HoofResident *r, size_t cap,
                     uint32_t id, uint32_t event, int authorized)
{
    const HoofResident *person;
    HoofResident target;
    HoofCampaign campaign;
    HoofHome home;
    if (!command(w, r, cap, event, authorized) || w->campaign.life.pending) return 0;
    person = hoof_roster_find(r, w->count, id);
    if (!person || !person->age.reserve) return 0;
    target = current(w, person); campaign = w->campaign; home = w->home;
    if (id == campaign.life.actor) {
        if (hoof_campaign_death(&campaign, event, id, 1) == HOOF_IGNORED) return 0;
    } else campaign.serial = event;
    target.age.reserve = 0; target.health = 0;
    remove_member(&home, id);
    r[person - r] = target; w->campaign = campaign; w->home = home;
    return 1;
}
HoofAgeResult hoof_world_year(HoofWorld *w, HoofResident *r, size_t cap,
                              uint32_t id, uint32_t year, uint32_t event,
                              unsigned danger, unsigned medicine, unsigned rare,
                              int authorized)
{
    const HoofResident *person;
    HoofResident target;
    HoofCampaign campaign;
    HoofHome home;
    HoofAgeResult result;
    if (!command(w, r, cap, event, authorized) || w->campaign.life.pending) return HOOF_AGE_REJECTED;
    person = hoof_roster_find(r, w->count, id);
    if (!person) return HOOF_AGE_REJECTED;
    target = current(w, person); campaign = w->campaign; home = w->home;
    result = hoof_resident_year(&target, &campaign, year, event, danger, medicine, rare, 1);
    if (result == HOOF_AGE_REJECTED) return result;
    if (result == HOOF_AGE_PASSED) remove_member(&home, id);
    r[person - r] = target; w->campaign = campaign; w->home = home;
    return result;
}
int hoof_world_move(HoofWorld *w, HoofResident *r, size_t cap,
                    uint32_t id, uint32_t household, uint32_t event,
                    unsigned flags, unsigned wage_skill, int authorized)
{
    const HoofResident *person;
    HoofResident target;
    HoofHome home;
    if (!command(w, r, cap, event, authorized) || w->campaign.life.pending) return 0;
    person = hoof_roster_find(r, w->count, id);
    if (!person || !person->age.reserve || person->household == household) return 0;
    if (household == w->household_id) {
        if (w->home.count == HOOF_HOME_MAX || (flags & ~7u) || wage_skill > 100 ||
            ((flags & HOOF_HOME_JOB) && !(flags & HOOF_HOME_ADULT))) return 0;
    } else if (flags || wage_skill) return 0;
    target = current(w, person); home = w->home;
    remove_member(&home, id);
    if (household == w->household_id) {
        HoofHomeMember *m = &home.members[home.count++];
        memset(m, 0, sizeof *m);
        m->id = id; m->peer = HOOF_NONE; m->flags = (uint8_t)flags;
        m->wage_skill = (uint8_t)wage_skill;
        m->hunger = target.hunger; m->energy = target.energy;
        m->social = target.social; m->health = target.health;
    }
    target.household = household;
    r[person - r] = target; w->home = home; w->campaign.serial = event;
    return 1;
}

int hoof_world_presence(HoofWorld *w, HoofResident *r, size_t cap,
                        uint32_t id, uint32_t event, int present, int authorized)
{
    HoofHomeMember *member;
    int index;
    if ((present != 0 && present != 1) || !command(w, r, cap, event, authorized) ||
        w->campaign.life.pending) return 0;
    index = home_index(&w->home, id);
    if (index < 0) return 0; /* World validation guarantees a living resident. */
    member = &w->home.members[index];
    if (((member->flags & HOOF_HOME_PRESENT) != 0) == present) return 0;
    if (present) member->flags |= HOOF_HOME_PRESENT;
    else member->flags &= (uint8_t)~HOOF_HOME_PRESENT;
    w->campaign.serial = event;
    return 1;
}
