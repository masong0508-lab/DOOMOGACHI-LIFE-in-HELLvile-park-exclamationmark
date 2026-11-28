#include "traits.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, fails;
#define CHECK(x) do { ++checks; if (!(x)) { ++fails; if(fails<=5) fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while(0)
int main(void)
{
    HoofTraits a={0},b={0},c={0},d={0},before={0};
    uint8_t w[HOOF_TRAIT_WIRE],v[HOOF_TRAIT_WIRE];
    unsigned i,j,k,variation=0; uint8_t first=0;
    CHECK(hoof_traits_birth(&a,1,123,NULL,NULL,1));
    CHECK(hoof_traits_birth(&b,2,456,NULL,NULL,1));
    CHECK(a.parent[0]==HOOF_TRAIT_NONE && a.parent[1]==HOOF_TRAIT_NONE);
    for(i=0;i<HOOF_TRAIT_COUNT;i++){ a.value[i]=20; b.value[i]=80; }
    for(i=0;i<256;i++){
        CHECK(hoof_traits_birth(&c,3,i,&a,&b,1));
        CHECK(hoof_traits_birth(&d,3,i,&b,&a,1));
        CHECK(c.id==3 && c.parent[0]==1 && c.parent[1]==2 && c.seed==i);
        CHECK(hoof_traits_encode(&c,w,sizeof w));
        CHECK(hoof_traits_encode(&d,v,sizeof v));
        CHECK(!memcmp(w,v,sizeof w));
        for(j=0;j<HOOF_TRAIT_COUNT;j++)CHECK(c.value[j]>=40 && c.value[j]<=60);
        if(!i)first=c.value[0];else if(c.value[0]!=first)variation=1;
        CHECK(hoof_traits_decode(&d,w,sizeof w));
        CHECK(hoof_traits_encode(&d,v,sizeof v) && !memcmp(w,v,sizeof w));
    }
    CHECK(variation);
    before=c;
    CHECK(!hoof_traits_birth(&c,3,0,&a,&b,0));
    CHECK(!hoof_traits_birth(&c,1,0,&a,&b,1));
    CHECK(!hoof_traits_birth(&c,3,0,&a,&a,1));
    CHECK(!hoof_traits_birth(&c,HOOF_TRAIT_NONE,0,&a,&b,1));
    CHECK(!memcmp(&c,&before,sizeof c));
    CHECK(hoof_traits_birth(&d,4,9,NULL,&b,1));
    CHECK(d.parent[0]==2 && d.parent[1]==HOOF_TRAIT_NONE);
    CHECK(hoof_traits_encode(&c,w,sizeof w));
    for(i=0;i<sizeof w;i++)for(k=0;k<8;k++){
        memcpy(v,w,sizeof w);v[i]^=(uint8_t)(1u<<k);d=before;
        CHECK(!hoof_traits_decode(&d,v,sizeof v));
        CHECK(!memcmp(&d,&before,sizeof d));
    }
    CHECK(!hoof_traits_decode(&d,w,sizeof w-1));
    a.value[0]=101;
    CHECK(!hoof_traits_birth(&c,3,0,&a,&b,1));
    CHECK(!hoof_traits_encode(&a,v,sizeof v));
    printf("Traits: %u checks, %u failures\n",checks,fails);
    return fails!=0;
}
