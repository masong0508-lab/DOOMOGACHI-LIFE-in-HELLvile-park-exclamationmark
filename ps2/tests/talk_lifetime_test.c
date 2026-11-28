#include <stdio.h>
#include <stdlib.h>
#include "doomo/talk_lifetime.h"
static TalkLifetimeLedger a,b;
static uint8_t buf[TALK_LIFETIME_WIRE_MAX+8];
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(void)
{
    unsigned i;
    TalkLifetime p;
    uint32_t n;
    tl_reset(&a); tl_reset(&b);
    CHECK(tl_size(&a)==0);
    tl_note(&a,-1,0); tl_note(&a,1021,0);
    CHECK(a.count==0);
    for(i=0;i<TALK_LIFETIME_PEOPLE;i++) {
        tl_note(&a,(int)i,i); tl_note(&a,(int)i,336000u+i);
        tl_note(&a,(int)i,65535u); /* out of order must not overwrite */
    }
    CHECK(a.count==TALK_LIFETIME_PEOPLE);
    CHECK(tl_size(&a)==TALK_LIFETIME_WIRE_MAX);
    memset(buf,0xA5,sizeof buf);
    CHECK(tl_write(&a,buf,TALK_LIFETIME_WIRE_MAX-1)==0);
    CHECK(buf[0]==0xA5);
    n=tl_write(&a,buf,TALK_LIFETIME_WIRE_MAX);
    CHECK(n==TALK_LIFETIME_WIRE_MAX);
    for(i=n;i<sizeof buf;i++) CHECK(buf[i]==0xA5);
    CHECK(tl_read(&b,buf,n,1));
    CHECK(b.count==TALK_LIFETIME_PEOPLE);
    for(i=0;i<TALK_LIFETIME_PEOPLE;i++) {
        CHECK(tl_get(&b,(int)i,&p));
        CHECK(p.first_day==i && p.last_day==336000u+i && p.sessions==2);
    }
    /* Day zero is a real date; UINT32_MAX is also representable. */
    tl_note(&b,0,UINT32_MAX);
    CHECK(tl_get(&b,0,&p) && p.first_day==0 && p.last_day==UINT32_MAX && p.sessions==3);
    b.person[0].sessions=UINT32_MAX;
    tl_note(&b,0,UINT32_MAX);
    CHECK(b.person[0].sessions==UINT32_MAX);
    tl_forget(&b,999); tl_forget(&b,999);
    CHECK(!tl_get(&b,999,NULL) && b.count==TALK_LIFETIME_PEOPLE-1);
    tl_note(&b,999,700000u);
    CHECK(tl_get(&b,999,&p) && p.first_day==700000u && p.sessions==1);
    CHECK(!tl_read(&b,buf,n-1,1) && b.count==0);
    CHECK(!tl_read(&b,buf,n,2) && b.count==0);
    /* Duplicate ID, reversed dates and zero count must fail atomically. */
    buf[2+TALK_LIFETIME_ROW]=0; buf[3+TALK_LIFETIME_ROW]=0;
    CHECK(!tl_read(&b,buf,n,1) && b.count==0);
    CHECK(tl_write(&a,buf,n)==n);
    tl_put32(buf+2+6,0); tl_put32(buf+2+2,1);
    CHECK(!tl_read(&b,buf,n,1) && b.count==0);
    CHECK(tl_write(&a,buf,n)==n);
    tl_put32(buf+2+10,0);
    CHECK(!tl_read(&b,buf,n,1) && b.count==0);
    CHECK(tl_read(&b,NULL,0,1) && b.count==0);
    printf("PS2 lifetime ledger: %u checks, 0 failures; %u people, %u bytes wire\n",checks,TALK_LIFETIME_PEOPLE,TALK_LIFETIME_WIRE_MAX);
    return 0;
}
