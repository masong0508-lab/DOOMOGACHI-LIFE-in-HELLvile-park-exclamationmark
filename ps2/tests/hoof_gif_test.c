#include <assert.h>
#include <stdio.h>
#include "h3_soft_gs.h"

int main(void)
{
    H3Qword q[20];
    H3Packet p;
    const H3Vert a = {.x=50,.y=60,.q=1,.r=210,.a=128,.fog=255};
    const H3Vert b = {.x=50,.y=140,.q=1,.r=210,.a=128,.fog=255};
    const H3Vert c = {.x=135,.y=60,.q=1,.r=210,.a=128,.fog=255};
    h3soft_reset();
    h3_packet_reset(&p,q,20);
    /* A driver sprite (previous HUD) already selected its primitive. */
    h3_ad(&p,H3_PRIM,H3_SPRITE);
    h3_begin(&p,H3_TRI|H3_IIP);
    h3_vert(&p,&a);
    h3_vert(&p,&b);
    h3_vert(&p,&c);
    h3_finish(&p);
    assert(!p.overflow && h3soft_run(q,p.used));
    assert(h3soft_frame[70*H3_W+60] != 0);
    assert(h3soft_frame[135*H3_W+130] == 0);
    assert(h3soft_tris == 1);
    assert(h3soft_pixels > 3000 && h3soft_pixels < 3500);
    assert((q[2].hi & 15u)==14u && q[3].hi==H3_PRIM);
    assert(q[3].lo==(H3_TRI|H3_IIP));
    assert(((q[4].lo>>46)&1)==0 && ((q[4].lo>>58)&3)==1);
    static H3Qword long_q[64018];
    h3_packet_reset(&p,long_q,sizeof long_q/sizeof long_q[0]);
    h3_begin(&p,H3_TRI);
    for (unsigned i=0;i<32001;++i) h3_vert(&p,&a);
    h3_finish(&p);
    assert(!p.overflow);
    unsigned edge=3+31998*2;
    assert((long_q[2].lo&0x7fff)==31998);
    assert(long_q[edge+1].hi==H3_PRIM && long_q[edge+1].lo==H3_TRI);
    assert((long_q[edge+2].lo&0x7fff)==3);
    puts("Hoof GS: explicit PRIM after driver sprite; REGLIST splits on a complete primitive");
    return 0;
}
