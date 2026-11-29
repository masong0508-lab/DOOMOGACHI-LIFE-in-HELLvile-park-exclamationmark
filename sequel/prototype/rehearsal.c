#include "rehearsal.h"

int hoof_home_rehearsal(const HoofWorld *world, const HoofResident *roster, size_t capacity,
                        const uint32_t *cast, size_t slots, uint32_t assigned, uint32_t *present)
{
    uint32_t attendance = 0;
    size_t i, slot;
    if (!world || !roster || !cast || !present || !world->count || world->count > capacity ||
        world->home.count > HOOF_HOME_MAX || slots > 32 ||
        (slots < 32 && (assigned >> slots))) return 0;

    for (i = 0; i < world->home.count; ++i) {
        const HoofHomeMember *member = &world->home.members[i];
        const HoofResident *person;
        if (!(member->flags & HOOF_HOME_PRESENT)) continue;
        person = hoof_roster_find(roster, world->count, member->id);
        if (!person || !person->age.reserve || person->household != world->household_id) continue;
        for (slot = 0; slot < slots; ++slot) {
            uint32_t bit = UINT32_C(1) << slot;
            if ((assigned & bit) && cast[slot] == member->id) attendance |= bit;
        }
    }
    *present = attendance;
    return 1;
}
