#ifndef HOOF_CAMPAIGN_H
#define HOOF_CAMPAIGN_H
#include "life_ledger.h"
#include "research.h"
#include "successors.h"

/* Experimental portable checkpoint. The world owns the authoritative roster,
 * item inventory, task authorization and durable save journal. */
#define HOOF_CAMPAIGN_WIRE 68u
typedef struct {
    uint32_t serial;
    HoofLedger life;
    HoofResearch research;
    HoofLegacy skills;
} HoofCampaign;
int hoof_campaign_new(HoofCampaign *s, uint32_t founder, const HoofLegacy *skills);
HoofDeath hoof_campaign_death(HoofCampaign *s, uint32_t event, uint32_t actor, int authorized);
/* Candidate is a current, world-authorized roster record, not a cached UI row.
 * Only permanent succession transfers learned skills; switching does not. */
int hoof_campaign_choose(HoofCampaign *s, uint32_t event, const HoofCandidate *c, int authorized);
int hoof_campaign_switch(HoofCampaign *s, uint32_t event, const HoofCandidate *c, int authorized);
int hoof_campaign_supply(HoofCampaign *s, uint32_t event, uint32_t actor, unsigned amount, int authorized);
HoofWork hoof_campaign_work(HoofCampaign *s, uint32_t event, uint32_t actor, unsigned project, unsigned work, int authorized);
int hoof_campaign_encode(const HoofCampaign *s, uint8_t *out, size_t n);
int hoof_campaign_decode(HoofCampaign *s, const uint8_t *in, size_t n);
#endif
