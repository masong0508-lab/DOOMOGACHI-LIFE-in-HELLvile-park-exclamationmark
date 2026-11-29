#include "vice.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, fails;
#define C(x) do { ++checks; if (!(x)) { ++fails; fprintf(stderr,"%d: %s\n",__LINE__,#x); } } while (0)
int main(void)
{
    HoofVice s={0}, t={0}, before;
    unsigned i, deps=0;
    C(!hoof_vice_apply(&s,1,1,20,HOOF_VICE_CHOICE,1));
    C(!hoof_vice_apply(&s,1,1,30,HOOF_VICE_CHOICE,0));
    C(s.last_event==0 && !s.pressure && !s.impairment);
    C(hoof_vice_apply(&s,1,1,30,HOOF_VICE_CHOICE,1));
    C(s.pressure && s.impairment && hoof_vice_readiness_cost(&s)>0);
    before=s; C(!hoof_vice_apply(&s,1,1,30,HOOF_VICE_CHOICE,1));
    C(!memcmp(&before,&s,sizeof s));
    for(i=2;i<=30;i++) C(hoof_vice_apply(&s,1,i,30,HOOF_VICE_CHOICE,1));
    C(s.pressure==100 && s.dependent && s.impairment==100);
    C(hoof_vice_readiness_cost(&s)<=40);
    for(i=1;i<=30;i++) C(hoof_vice_apply(&t,1,i,30,HOOF_VICE_CHOICE,1));
    C(!memcmp(&s,&t,sizeof s));
    C(!hoof_vice_apply(&s,1,31,20,HOOF_VICE_INCIDENT,1));
    C(hoof_vice_apply(&s,1,31,30,HOOF_VICE_INCIDENT,1)); C(s.incident);
    C(hoof_vice_apply(&s,1,32,30,HOOF_VICE_SUPPORT,1)); C(!s.incident);
    for(i=33;i<90;i++) C(hoof_vice_apply(&s,1,i,30,HOOF_VICE_RECOVERY_DAY,1));
    C(!s.dependent && !s.pressure && !s.impairment && !hoof_vice_readiness_cost(&s));
    memset(&s,0,sizeof s);
    C(hoof_vice_apply(&s,1,1,30,HOOF_VICE_INCIDENT,1));
    C(s.incident && s.impairment && !s.pressure && !s.dependent);
    C(hoof_vice_apply(&s,1,2,30,HOOF_VICE_SUPPORT,1)); C(!s.incident);
    for(i=0;i<256;i++) {
        memset(&s,0,sizeof s); memset(&t,0,sizeof t);
        for(unsigned e=1;e<=8;e++) {
            C(hoof_vice_apply(&s,i,e,30,HOOF_VICE_CHOICE,1));
            C(hoof_vice_apply(&t,i,e,30,HOOF_VICE_CHOICE,1));
        }
        C(!memcmp(&s,&t,sizeof s)); deps+=s.dependent;
    }
    C(deps>0 && deps<256);
    s.pressure=101; before=s;
    C(!hoof_vice_apply(&s,1,100,30,HOOF_VICE_SUPPORT,1)); C(!memcmp(&s,&before,sizeof s));
    C(!hoof_vice_apply(NULL,1,1,30,HOOF_VICE_SUPPORT,1));
    printf("Fictional vice/aftermath: %u checks, %u failures\n",checks,fails);
    return fails!=0;
}
