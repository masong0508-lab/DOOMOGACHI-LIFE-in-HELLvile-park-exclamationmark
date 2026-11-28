#include "journal.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define C(x) do {++checks;if(!(x)){++failures;fprintf(stderr,"line %d: %s\n",__LINE__,#x);}} while(0)
typedef struct { uint8_t bank[2][HOOF_JOURNAL_WIRE]; size_t len[2],tear; int read_error,write_error,corrupt; unsigned writes; } Disk;
static int rd(void *ctx,unsigned bank,uint8_t *out,size_t cap,size_t *len)
{
    Disk *d=ctx;
    if((int)bank==d->read_error)return HOOF_IO_ERROR;
    *len=d->len[bank];
    if(!*len)return HOOF_IO_MISSING;
    if(*len>cap)return HOOF_IO_ERROR;
    memcpy(out,d->bank[bank],*len);return HOOF_IO_OK;
}
static int wr(void *ctx,unsigned bank,const uint8_t *data,size_t len)
{
    Disk *d=ctx; size_t n=d->tear<len?d->tear:len;
    ++d->writes;memcpy(d->bank[bank],data,n);d->len[bank]=n;
    if(d->corrupt&&n)d->bank[bank][n-1]^=1;
    return d->write_error||n<len?HOOF_IO_ERROR:HOOF_IO_OK;
}
static int same(const HoofHome *a,const HoofCampaign *ac,const HoofHome *b,const HoofCampaign *bc)
{
    uint8_t x[HOOF_HOME_WIRE],y[HOOF_HOME_WIRE];
    return hoof_home_encode(a,ac,x,sizeof x)&&hoof_home_encode(b,bc,y,sizeof y)&&!memcmp(x,y,sizeof x);
}
int main(void)
{
    Disk d={0},base;HoofJournalIO io={&d,rd,wr};
    HoofHome h={0},next,loaded={0};HoofCampaign c={0},nc,lc={0};
    HoofLegacy skills={{40,70,60,50}};uint32_t g=0;unsigned i;
    d.read_error=-1;d.tear=HOOF_JOURNAL_WIRE;
    C(hoof_campaign_new(&c,1,&skills));h.funds=20;h.food=2;h.count=1;
    h.members[0].id=1;h.members[0].peer=HOOF_NONE;h.members[0].flags=HOOF_HOME_PRESENT|HOOF_HOME_ADULT|HOOF_HOME_JOB;
    h.members[0].health=h.members[0].energy=h.members[0].hunger=h.members[0].social=80;
    C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_EMPTY);
    C(hoof_journal_save(&io,&h,&c,&g)==HOOF_JOURNAL_OK&&g==1);
    C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_OK&&g==1);C(same(&h,&c,&loaded,&lc));
    next=h;nc=c;C(hoof_home_day(&next,&nc,1,HOOF_PROJECTS));
    C(hoof_journal_save(&io,&next,&nc,&g)==HOOF_JOURNAL_OK&&g==2);
    C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_OK&&g==2);C(same(&next,&nc,&loaded,&lc));
    base=d;h=next;c=nc;C(hoof_home_day(&next,&nc,2,HOOF_PROJECTS));
    for(i=0;i<HOOF_JOURNAL_WIRE;i++){
        d=base;d.tear=i;g=77;
        C(hoof_journal_save(&io,&next,&nc,&g)==HOOF_JOURNAL_ERROR&&g==77);
        C(d.len[1]==base.len[1]&&!memcmp(d.bank[1],base.bank[1],base.len[1]));
        C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_OK&&g==2);
        C(same(&h,&c,&loaded,&lc));
    }
    d=base;d.corrupt=1;C(hoof_journal_save(&io,&next,&nc,&g)==HOOF_JOURNAL_ERROR);
    C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_OK&&g==2);C(same(&h,&c,&loaded,&lc));
    d=base;d.read_error=1;g=91;C(hoof_journal_save(&io,&next,&nc,&g)==HOOF_JOURNAL_ERROR&&g==91);
    C(d.writes==base.writes);C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_ERROR&&g==91);C(same(&h,&c,&loaded,&lc));
    d=base;d.bank[1][10]^=1;C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_OK&&g==1);
    C(loaded.day==0);C(hoof_journal_save(&io,&next,&nc,&g)==HOOF_JOURNAL_OK&&g==2);
    C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_OK&&g==2);C(same(&next,&nc,&loaded,&lc));
    d=base;next.members[0].health=101;C(hoof_journal_save(&io,&next,&nc,&g)==HOOF_JOURNAL_ERROR);C(d.writes==base.writes);
    next.members[0].health=80;
    d=base;d.bank[0][0]^=1;d.bank[1][0]^=1;g=42;C(hoof_journal_load(&io,&loaded,&lc,&g)==HOOF_JOURNAL_ERROR&&g==42);
    C(d.writes==base.writes);
    C(hoof_journal_save(&io,&next,&nc,&g)==HOOF_JOURNAL_ERROR&&g==42);C(d.writes==base.writes);
    printf("Hoof two-bank journal: %u checks, %u failures\n",checks,failures);return failures!=0;
}
