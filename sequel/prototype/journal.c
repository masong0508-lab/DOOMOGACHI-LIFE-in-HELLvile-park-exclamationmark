#include "journal.h"
#include <string.h>

enum { BANK_ERROR=-1, BANK_MISSING=0, BANK_BAD=1, BANK_VALID=2 };
typedef struct { uint8_t wire[HOOF_JOURNAL_WIRE]; uint32_t generation; int state; } Bank;
static void put32(uint8_t *p,uint32_t v)
{
    unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8u*i));
}
static uint32_t get32(const uint8_t *p)
{
    unsigned i;uint32_t v=0;for(i=0;i<4;i++)v|=(uint32_t)p[i]<<(8u*i);return v;
}
static uint32_t crc(const uint8_t *p,size_t n)
{
    uint32_t v=UINT32_MAX;unsigned i;
    while(n--){v^=*p++;for(i=0;i<8;i++)v=(v>>1)^((v&1u)?UINT32_C(0xedb88320):0);}
    return ~v;
}
static int inspect(const HoofJournalIO *io,unsigned index,Bank *b)
{
    HoofHome h;HoofCampaign c;size_t len=0;
    int status=io->read(io->ctx,index,b->wire,sizeof b->wire,&len);
    b->generation=0;
    if(status==HOOF_IO_MISSING){b->state=BANK_MISSING;return 1;}
    if(status!=HOOF_IO_OK){b->state=BANK_ERROR;return 0;}
    b->state=BANK_BAD;
    if(len!=sizeof b->wire||memcmp(b->wire,"HFJ1",4)||
       !get32(b->wire+4)||get32(b->wire+HOOF_JOURNAL_WIRE-4u)!=crc(b->wire,HOOF_JOURNAL_WIRE-4u)||
       !hoof_home_decode(&h,&c,b->wire+8,HOOF_HOME_WIRE))return 1;
    b->generation=get32(b->wire+4);b->state=BANK_VALID;return 1;
}
/* -2: ambiguous/unreadable/corrupt-only media; -1: genuinely empty. */
static int newest(const HoofJournalIO *io,Bank b[2])
{
    if(!io||!io->read||!inspect(io,0,&b[0])||!inspect(io,1,&b[1]))return -2;
    if(b[0].state==BANK_VALID&&b[1].state==BANK_VALID){
        if(b[0].generation==b[1].generation){
            if(memcmp(b[0].wire,b[1].wire,sizeof b[0].wire))return -2;
            return 0;
        }
        return b[0].generation>b[1].generation?0:1;
    }
    if(b[0].state==BANK_VALID)return 0;
    if(b[1].state==BANK_VALID)return 1;
    return b[0].state==BANK_MISSING&&b[1].state==BANK_MISSING?-1:-2;
}
int hoof_journal_load(const HoofJournalIO *io,HoofHome *h,HoofCampaign *c,uint32_t *generation)
{
    Bank b[2];int current;
    if(!h||!c||!generation)return HOOF_JOURNAL_ERROR;
    current=newest(io,b);
    if(current<0)return current==-1?HOOF_JOURNAL_EMPTY:HOOF_JOURNAL_ERROR;
    if(!hoof_home_decode(h,c,b[current].wire+8,HOOF_HOME_WIRE))return HOOF_JOURNAL_ERROR;
    *generation=b[current].generation;return HOOF_JOURNAL_OK;
}
int hoof_journal_save(const HoofJournalIO *io,const HoofHome *h,const HoofCampaign *c,uint32_t *generation)
{
    Bank b[2];uint8_t wire[HOOF_JOURNAL_WIRE];uint32_t next;int current;unsigned target;
    if(!io||!io->write||!generation||!hoof_home_encode(h,c,wire+8,HOOF_HOME_WIRE))return HOOF_JOURNAL_ERROR;
    current=newest(io,b);
    if(current==-2||(current>=0&&b[current].generation==UINT32_MAX))return HOOF_JOURNAL_ERROR;
    target=current<0?0u:(unsigned)(1-current);next=current<0?1u:b[current].generation+1u;
    memcpy(wire,"HFJ1",4);put32(wire+4,next);put32(wire+HOOF_JOURNAL_WIRE-4u,crc(wire,HOOF_JOURNAL_WIRE-4u));
    if(io->write(io->ctx,target,wire,sizeof wire)!=HOOF_IO_OK||!inspect(io,target,&b[target])||
       b[target].state!=BANK_VALID||memcmp(b[target].wire,wire,sizeof wire))return HOOF_JOURNAL_ERROR;
    *generation=next;return HOOF_JOURNAL_OK;
}
