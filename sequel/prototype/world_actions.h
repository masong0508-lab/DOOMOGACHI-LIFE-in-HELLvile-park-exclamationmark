#ifndef HOOF_WORLD_ACTIONS_H
#define HOOF_WORLD_ACTIONS_H

#include "world.h"

/* World commands consume fresh authoritative policy, not cached menu choices.
 * World and roster must be distinct, stable buffers in an exclusive command.
 * Validate at event boundaries, not per frame. Rejection changes neither.
 * Successful commands preserve generation; the journal advances it on save. */
int hoof_world_select(HoofWorld *world, HoofResident *roster, size_t capacity,
                      uint32_t id, uint32_t event, unsigned relation,
                      unsigned transfer, unsigned travel, int authorized);
int hoof_world_death(HoofWorld *world, HoofResident *roster, size_t capacity,
                     uint32_t id, uint32_t event, int authorized);
HoofAgeResult hoof_world_year(HoofWorld *world, HoofResident *roster, size_t capacity,
                              uint32_t id, uint32_t year, uint32_t event,
                              unsigned danger, unsigned medicine, unsigned rare,
                              int authorized);
/* Moving into this home requires freshly authorized membership flags/wage.
 * Other destinations require flags=wage_skill=0 and update only the resident
 * reference: other households' resources/employment are not represented here.
 * HOOF_NONE means no current household. Moves do not transfer shared property. */
int hoof_world_move(HoofWorld *world, HoofResident *roster, size_t capacity,
                    uint32_t id, uint32_t household, uint32_t event,
                    unsigned flags, unsigned wage_skill, int authorized);
/* Authorized departure/return of an existing living home member. present is
 * exactly 0 or 1. Preserve residence, job, needs, control and the last daily
 * action/peer; the next household day replaces that historical activity. */
int hoof_world_presence(HoofWorld *world, HoofResident *roster, size_t capacity,
                        uint32_t id, uint32_t event, int present, int authorized);
#endif
