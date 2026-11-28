#include <stdio.h>
#include <string.h>
#include "doomo/talk_mem_wire.h"
static uint8_t buf[PS2_TMW_MAX_BYTES+4];
static unsigned checks;
#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); return 1; } } while (0)
int main(void) {
    Ps2TalkWireHeader h;
    unsigned i;
    const uint32_t now=3360000u, n=PS2_TMW_HEADER+PS2_TMW_PEOPLE*PS2_TMW_ROW;
    memset(buf,0xa5,sizeof buf);
    CHECK(!tmw_write_header(buf,n-1,PS2_TMW_PEOPLE,now,0,0));
    CHECK(buf[0]==0xa5);
    CHECK(tmw_write_header(buf,n,PS2_TMW_PEOPLE,now,0,0));
    for(i=0;i<PS2_TMW_PEOPLE;i++) {
        Ps2TalkWireEntry e={.id=(uint16_t)i,.day=now-i,.topic_a=4095,.topic_b=(uint16_t)i,.flags=7,.likes_known=0xa5,.spare=0x1234};
        tmw_write_row(buf+PS2_TMW_HEADER+i*PS2_TMW_ROW,&e);
    }
    CHECK(tmw_read_header(buf,n,now,&h));
    CHECK(h.count==PS2_TMW_PEOPLE && h.day==now && !h.traits && !h.meets);
    for(i=0;i<PS2_TMW_PEOPLE;i++) {
        Ps2TalkWireEntry e;
        tmw_read_row(buf+PS2_TMW_HEADER+i*PS2_TMW_ROW,&e);
        CHECK(e.id==i && e.day==now-i && e.topic_a==4095 && e.topic_b==i && e.flags==7 && e.likes_known==0xa5 && e.spare==0x1234);
    }
    CHECK(buf[n]==0xa5);
    CHECK(!tmw_read_header(buf,n-1,now,&h));
    CHECK(!tmw_read_header(buf,n,now-1,&h));
    tmw_put16(buf+PS2_TMW_HEADER+PS2_TMW_ROW,0);
    CHECK(!tmw_read_header(buf,n,now,&h));
    tmw_put16(buf+PS2_TMW_HEADER+PS2_TMW_ROW,1);
    tmw_put32(buf+PS2_TMW_HEADER+2,now+1);
    CHECK(!tmw_read_header(buf,n,now,&h));
    tmw_put32(buf+PS2_TMW_HEADER+2,now);
    buf[1]=4;
    CHECK(!tmw_read_header(buf,n,now,&h));
    CHECK(tmw_write_header(buf,n+156,PS2_TMW_PEOPLE,UINT32_MAX,145,11));
    CHECK(tmw_read_header(buf,n+156,UINT32_MAX,&h));
    CHECK(h.traits==145 && h.meets==11 && h.day==UINT32_MAX);
    CHECK(!tmw_write_header(buf,sizeof buf,PS2_TMW_PEOPLE+1,now,0,0));
    printf("PS2 full Talk wire: %u checks, 0 failures; %u resident slots, %u bytes max\n",checks,PS2_TMW_PEOPLE,PS2_TMW_MAX_BYTES);
    return 0;
}
