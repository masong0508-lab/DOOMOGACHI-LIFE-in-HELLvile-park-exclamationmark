#ifndef HOOF_WORLD_H
#define HOOF_WORLD_H

#include "household.h"
#include "resident.h"

/* Prototype bound for host/storage measurements. The caller supplies the roster. */
#define HOOF_WORLD_MAX 1000u

typedef struct {
    uint32_t generation, household_id;
    HoofHome home;
    HoofCampaign campaign;
    size_t count;
} HoofWorld;

/* Zero means the requested population has no supported representation. */
size_t hoof_world_size(size_t count);

/* Validate the complete image and return metadata without allocating a roster. */
int hoof_world_inspect(HoofWorld *world, const uint8_t *in, size_t size);

/* Buffers, world and roster must be distinct and stable throughout the call.
 * Size must be exact. On rejection all caller-owned outputs are untouched.
 * Generation starts at one. HOOF_NONE is reserved for an unknown identity.
 * The campaign owns actor skills. The home owns its living members' needs.
 * Their resident copies are synchronized in the record at encode time. */
int hoof_world_encode(const HoofWorld *world, const HoofResident *roster, size_t capacity,
                      uint8_t *out, size_t size);
int hoof_world_decode(HoofWorld *world, HoofResident *roster, size_t capacity,
                      const uint8_t *in, size_t size);
#endif
