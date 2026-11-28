/* PS2's persistent population-wide Talk history; no footprint on other ports. */
#if defined(DOOMO_PLATFORM_PS2) && defined(DOOMO_HAS_TALK)
#include "doomo/talk_lifetime.h"
#include "doomo/town.h"
#include "doomo/life_contract.h"
#include "doomo/save_ext.h"
#include "doomo/save_budget.h"

DOOMO_STATIC_ASSERT(TALK_LIFETIME_PEOPLE == DOOMO_MAX_RESIDENTS + 1 + HOUSEHOLD_CAP_MAX, lifetime_ids_match);
DOOMO_STATIC_ASSERT(sizeof(TalkLifetimeLedger) <= 12256u, lifetime_ram_budget);
DOOMO_STATIC_ASSERT(TALK_LIFETIME_WIRE_MAX == SAVE_EXT_MAX_THST &&
                    TALK_LIFETIME_WIRE_MAX <= DOOMO_SAVE_EXT_MAX, lifetime_save_budget);
static TalkLifetimeLedger ledger;

void talk_lifetime_note(int id, uint32_t day) { tl_note(&ledger,id,day); }
void talk_lifetime_forget(int id) { tl_forget(&ledger,id); }
int talk_lifetime_get(int id, TalkLifetime *out) { return tl_get(&ledger,id,out); }
static void lifetime_reset(void) { tl_reset(&ledger); }
static uint32_t lifetime_size(void) { return tl_size(&ledger); }
static uint32_t lifetime_write(uint8_t *dst, uint32_t cap) { return tl_write(&ledger,dst,cap); }
static int lifetime_read(const uint8_t *src, uint32_t len, uint16_t version)
{
    if (!tl_read(&ledger,src,len,version)) return 0;
    /* A saved clock is authoritative. Do not retain a future meeting from
     * a damaged or mismatched archive. Reset if a record contradicts it. */
    {
        unsigned i;
        for (i=0;i<TALK_LIFETIME_PEOPLE;i++) {
            if (ledger.person[i].sessions && ledger.person[i].last_day > doomo_town.day) {
                lifetime_reset();
                return 0;
            }
        }
    }
    return 1;
}
static const DoomoSaveExt lifetime_ext = {
    SAVE_EXT_TAG_THST,1,lifetime_size,lifetime_write,lifetime_read,lifetime_reset,TALK_LIFETIME_WIRE_MAX
};
const DoomoSaveExt *const doomo_save_ext_thst = &lifetime_ext;
#endif
