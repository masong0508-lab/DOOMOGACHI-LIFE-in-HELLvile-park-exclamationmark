#ifndef HOOF_CONTROL_H
#define HOOF_CONTROL_H
#include "resident.h"
/* Fresh policy values come from the world at the time of the action, not UI
 * cache. Relation, legal learned-skill transfer and travel are world inputs. */
int hoof_control_candidate(const HoofResident *r, unsigned relation, unsigned transfer,
                           unsigned travel, int eligible, HoofCandidate *out);
/* Pending ledger selects a successor; otherwise performs a voluntary switch.
 * Preserve old and new records and the campaign as one in-memory transaction. */
int hoof_control_select(HoofResident *r,size_t n,HoofCampaign *c,uint32_t id,uint32_t event,
                        unsigned relation,unsigned transfer,unsigned travel,int authorized);
/* Permanent non-aging death. NPC death advances the event but never spends a
 * life; recoverable incapacitation must not call this operation. */
int hoof_control_death(HoofResident *r,size_t n,HoofCampaign *c,uint32_t id,uint32_t event,int authorized);
#endif
