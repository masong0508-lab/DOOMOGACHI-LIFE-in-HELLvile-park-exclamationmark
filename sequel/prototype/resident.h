#ifndef HOOF_RESIDENT_H
#define HOOF_RESIDENT_H
#include "traits.h"
#include "aging.h"
#include "vice.h"
#define HOOF_RESIDENT_WIRE 80u
/* 0 means depleted; the household ID is independent of biological lineage. */
typedef struct {
    HoofTraits traits;
    HoofAge age;
    HoofLegacy learned;
    HoofVice vice;
    uint32_t household;
    uint8_t hunger, energy, social, health;
} HoofResident;
int hoof_resident_encode(const HoofResident *r,uint8_t *out,size_t n);
int hoof_resident_decode(HoofResident *r,const uint8_t *in,size_t n);
/* Roster is sorted by strictly increasing, never-reused person ID; deceased
 * entries stay as ancestry records. Storage and capacity belong to the caller. */
const HoofResident *hoof_roster_find(const HoofResident *r,size_t n,uint32_t id);
int hoof_roster_valid(const HoofResident *r,size_t n);
int hoof_roster_add(HoofResident *r,size_t *n,size_t cap,uint32_t id,uint32_t seed,
                    uint32_t year,unsigned age,uint32_t household,uint32_t parent_a,
                    uint32_t parent_b,int authorized);
/* A completed annual step for the actual resident. Only the active actor's
 * permanent death can spend a life. Caller commits all other world effects. */
HoofAgeResult hoof_resident_year(HoofResident *r,HoofCampaign *c,uint32_t year,uint32_t event,
                                 unsigned danger,unsigned medicine,unsigned rare,int authorized);
#endif
