#ifndef HOOF_JOURNAL_H
#define HOOF_JOURNAL_H
#include "household.h"
#define HOOF_JOURNAL_WIRE (HOOF_HOME_WIRE+12u)
enum { HOOF_IO_ERROR=-1, HOOF_IO_MISSING=0, HOOF_IO_OK=1 };
enum { HOOF_JOURNAL_ERROR=-1, HOOF_JOURNAL_EMPTY=0, HOOF_JOURNAL_OK=1 };
/* Reads must distinguish absence from a transport failure. A successful
 * write must flush durable data and may modify only the requested bank. */
typedef struct {
    void *ctx;
    int (*read)(void *ctx,unsigned bank,uint8_t *out,size_t cap,size_t *len);
    int (*write)(void *ctx,unsigned bank,const uint8_t *data,size_t len);
} HoofJournalIO;
int hoof_journal_load(const HoofJournalIO *io,HoofHome *h,HoofCampaign *c,uint32_t *generation);
int hoof_journal_save(const HoofJournalIO *io,const HoofHome *h,const HoofCampaign *c,uint32_t *generation);
#endif
