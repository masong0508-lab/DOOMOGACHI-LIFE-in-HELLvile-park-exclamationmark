#ifndef HOOF_AGING_H
#define HOOF_AGING_H
#include "campaign.h"
#define HOOF_AGE_WIRE 24u
#define HOOF_AGE_MAX_RESERVE 15100u
/* Fictional aging points. Only an authoritative completed year can advance
 * the active person's clock; medical and rare-item flags are world inputs. */
typedef struct {
    uint32_t id, seed, year;
    uint16_t age, reserve;
} HoofAge;
typedef enum { HOOF_AGE_REJECTED, HOOF_AGE_LIVED, HOOF_AGE_PASSED } HoofAgeResult;
int hoof_age_init(HoofAge *a,uint32_t id,uint32_t seed,uint32_t year,unsigned age,unsigned resilience);
HoofAgeResult hoof_age_year(HoofAge *a,HoofCampaign *c,uint32_t year,uint32_t event,
                            unsigned health,unsigned danger,unsigned medicine,unsigned rare,int authorized);
/* Same burden for inactive residents; never decrements playable lives. */
HoofAgeResult hoof_age_npc_year(HoofAge *a,HoofCampaign *c,uint32_t year,uint32_t event,
                                unsigned health,unsigned danger,unsigned medicine,unsigned rare,int authorized);
int hoof_age_encode(const HoofAge *a,uint8_t *out,size_t n);
int hoof_age_decode(HoofAge *a,const uint8_t *in,size_t n);
#endif
