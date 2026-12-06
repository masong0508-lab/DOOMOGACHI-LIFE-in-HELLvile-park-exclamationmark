#include "relief.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    unsigned checked = 0;
    for (unsigned stage=0; stage<7; ++stage)
    for (unsigned courier=0; courier<4; ++courier)
    for (unsigned filer=0; filer<4; ++filer)
    for (unsigned confirmed=0; confirmed<2; ++confirmed)
    for (unsigned actor=0; actor<4; ++actor)
    for (unsigned station=0; station<5; ++station) {
        HoofRelief r={(uint8_t)stage,(uint8_t)courier,(uint8_t)filer}, old=r;
        int valid=stage<5 && (!stage || confirmed) &&
            (stage<2 ? courier==0 : courier==1 || courier==2) &&
            (stage==4 ? filer==1 || filer==2 : filer==0);
        const unsigned destinations[]={HOOF_RELIEF_LAB,HOOF_RELIEF_HOME,HOOF_RELIEF_STAGE,HOOF_RELIEF_LAB};
        int allowed=valid && confirmed && actor<2 && stage<4 && station==destinations[stage] &&
            (stage!=2 || courier==actor+1);
        assert(hoof_relief_valid(&r,confirmed)==valid);
        assert(hoof_relief_step(&r,confirmed,actor,station)==allowed);
        if (!allowed) assert(!memcmp(&r,&old,sizeof r));
        else {
            assert(r.stage==old.stage+1 && hoof_relief_valid(&r,confirmed));
            assert(r.courier==(stage==1 ? actor+1 : courier));
            assert(r.filer==(stage==3 ? actor+1 : filer));
        }
        ++checked;
    }
    assert(!hoof_relief_step(NULL,1,0,HOOF_RELIEF_LAB));
    printf("Relief state machine: %u exhaustive cases passed\n",checked);
    return 0;
}
