#ifndef HOOF_JOURNAL_SELECT_H
#define HOOF_JOURNAL_SELECT_H
#include <stdint.h>

/* A present invalid record has neither a generation nor the missing flag.
 * A transport error must abort before selection. */
typedef struct { uint32_t generation; int missing; } HoofBankInfo;
enum { HOOF_BANK_ERROR = -2, HOOF_BANK_EMPTY = -1, HOOF_BANK_COMPARE = 2 };

static inline int hoof_newest_bank(HoofBankInfo a, HoofBankInfo b)
{
    if (a.generation && a.generation == b.generation) return HOOF_BANK_COMPARE;
    if (a.generation > b.generation) return 0;
    if (b.generation > a.generation) return 1;
    return a.missing && b.missing ? HOOF_BANK_EMPTY : HOOF_BANK_ERROR;
}
#endif
