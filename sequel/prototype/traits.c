#include "traits.h"
#include <string.h>
static uint32_t mix(uint32_t x)
{
    x^=x>>16; x*=UINT32_C(0x7feb352d); x^=x>>15;
    x*=UINT32_C(0x846ca68b); return x^(x>>16);
}
static int valid(const HoofTraits *t)
{
    unsigned i;
    if(!t||t->id==HOOF_TRAIT_NONE||t->parent[0]==t->id||t->parent[1]==t->id||
       t->parent[0]>t->parent[1]||(t->parent[0]==t->parent[1]&&t->parent[0]!=HOOF_TRAIT_NONE))return 0;
    for(i=0;i<HOOF_TRAIT_COUNT;i++)if(t->value[i]>100)return 0;
    return 1;
}
int hoof_traits_birth(HoofTraits *out,uint32_t id,uint32_t seed,
                      const HoofTraits *a,const HoofTraits *b,int authorized)
{
    HoofTraits t={0}; unsigned i;
    if(!authorized||!out||id==HOOF_TRAIT_NONE||(a&&(!valid(a)||a->id==id))||
       (b&&(!valid(b)||b->id==id))||(a&&b&&a->id==b->id))return 0;
    t.id=id;t.seed=seed;t.parent[0]=a?a->id:HOOF_TRAIT_NONE;t.parent[1]=b?b->id:HOOF_TRAIT_NONE;
    if(t.parent[0]>t.parent[1]){uint32_t p=t.parent[0];t.parent[0]=t.parent[1];t.parent[1]=p;}
    for(i=0;i<HOOF_TRAIT_COUNT;i++){
        uint32_t h=mix(seed^mix(id)^mix(i+1u));
        int x=a?a->value[i]:50, y=b?b->value[i]:50;
        int v=(!a&&!b)?(int)(30u+h%41u):(x+y)/2+(int)(h%21u)-10;
        t.value[i]=(uint8_t)(v<0?0:v>100?100:v);
    }
    *out=t;return 1;
}
static void put32(uint8_t *p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(uint8_t)(v>>(8u*i));}
static uint32_t get32(const uint8_t *p){unsigned i;uint32_t v=0;for(i=0;i<4;i++)v|=(uint32_t)p[i]<<(8u*i);return v;}
static uint32_t crc(const uint8_t *p,size_t n)
{
    uint32_t v=UINT32_MAX;unsigned i;
    while(n--){v^=*p++;for(i=0;i<8;i++)v=(v>>1)^((v&1u)?UINT32_C(0xedb88320):0);}
    return ~v;
}
int hoof_traits_encode(const HoofTraits *t,uint8_t *out,size_t n)
{
    if(!valid(t)||!out||n!=HOOF_TRAIT_WIRE)return 0;
    memcpy(out,"HFT1",4);put32(out+4,t->id);put32(out+8,t->parent[0]);
    put32(out+12,t->parent[1]);put32(out+16,t->seed);memcpy(out+20,t->value,3);out[23]=0;
    put32(out+24,crc(out,24));return 1;
}
int hoof_traits_decode(HoofTraits *t,const uint8_t *in,size_t n)
{
    HoofTraits tmp={0};
    if(!t||!in||n!=HOOF_TRAIT_WIRE||memcmp(in,"HFT1",4)||in[23]||get32(in+24)!=crc(in,24))return 0;
    tmp.id=get32(in+4);tmp.parent[0]=get32(in+8);tmp.parent[1]=get32(in+12);tmp.seed=get32(in+16);
    memcpy(tmp.value,in+20,3);if(!valid(&tmp))return 0;
    *t=tmp;return 1;
}
