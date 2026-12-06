#ifndef HOOF_RELIEF_H
#define HOOF_RELIEF_H
#include <stdint.h>

/* A donated linen bundle belongs to the relief order, not lab stock. */
enum { HOOF_RELIEF_AVAILABLE, HOOF_RELIEF_ACCEPTED, HOOF_RELIEF_CARRYING,
       HOOF_RELIEF_DELIVERED, HOOF_RELIEF_FILED };
enum { HOOF_RELIEF_LAB, HOOF_RELIEF_HOME, HOOF_RELIEF_STAGE, HOOF_RELIEF_NOWHERE };
enum { HOOF_RELIEF_REWARD = 20 };
typedef struct { uint8_t stage, courier, filer; } HoofRelief;

static inline int hoof_relief_valid(const HoofRelief *r, int confirmed)
{
    return r && r->stage <= HOOF_RELIEF_FILED && (!r->stage || confirmed) &&
        (r->stage >= HOOF_RELIEF_CARRYING ? r->courier >= 1 && r->courier <= 2 : !r->courier) &&
        (r->stage == HOOF_RELIEF_FILED ? r->filer >= 1 && r->filer <= 2 : !r->filer);
}

static inline unsigned hoof_relief_destination(const HoofRelief *r)
{
    switch (r->stage) {
    case HOOF_RELIEF_AVAILABLE: case HOOF_RELIEF_DELIVERED: return HOOF_RELIEF_LAB;
    case HOOF_RELIEF_ACCEPTED: return HOOF_RELIEF_HOME;
    case HOOF_RELIEF_CARRYING: return HOOF_RELIEF_STAGE;
    default: return HOOF_RELIEF_NOWHERE;
    }
}

/* Advance exactly one stage. Credits are one-based roster indexes. */
static inline int hoof_relief_step(HoofRelief *r, int confirmed, unsigned actor, unsigned station)
{
    if (!confirmed || !hoof_relief_valid(r, confirmed) || actor >= 2 ||
        r->stage == HOOF_RELIEF_FILED || station != hoof_relief_destination(r) ||
        (r->stage == HOOF_RELIEF_CARRYING && r->courier != actor + 1u)) return 0;
    ++r->stage;
    if (r->stage == HOOF_RELIEF_CARRYING) r->courier = (uint8_t)(actor + 1u);
    if (r->stage == HOOF_RELIEF_FILED) r->filer = (uint8_t)(actor + 1u);
    return 1;
}
#endif
