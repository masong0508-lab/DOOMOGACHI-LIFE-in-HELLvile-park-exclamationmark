#include "vice.h"

/* Deliberately abstract, fictional simulation points. */
static uint8_t add(uint8_t value, unsigned delta)
{
    unsigned n=(unsigned)value+delta;
    return (uint8_t)(n>100u?100u:n);
}
static uint8_t sub(uint8_t value, unsigned delta)
{
    return (uint8_t)(value>delta?value-delta:0u);
}
static int valid(const HoofVice *s)
{
    return s && s->pressure<=100 && s->impairment<=100 &&
        s->dependent<=1 && s->incident<=1;
}
static uint32_t mix(uint32_t x)
{
    x^=x>>16; x*=UINT32_C(0x7feb352d);
    x^=x>>15; x*=UINT32_C(0x846ca68b); x^=x>>16;
    return x;
}
int hoof_vice_apply(HoofVice *s, uint32_t seed, uint32_t event, unsigned age,
                    unsigned kind, int authorized)
{
    if (!valid(s) || !authorized || !event || event<=s->last_event ||
        kind>HOOF_VICE_RECOVERY_DAY) return 0;
    if (age<21 && (kind==HOOF_VICE_CHOICE || kind==HOOF_VICE_INCIDENT)) return 0;
    switch (kind) {
    case HOOF_VICE_CHOICE:
        s->pressure=add(s->pressure,12);
        s->impairment=add(s->impairment,15);
        if (s->pressure==100 || (s->pressure>60 &&
            mix(seed^event)%100u<(unsigned)(s->pressure-60))) s->dependent=1;
        break;
    case HOOF_VICE_INCIDENT:
        /* An authored incident has already occurred: model care needs only. */
        s->incident=1;
        if (s->impairment<40) s->impairment=40;
        break;
    case HOOF_VICE_SUPPORT:
        s->incident=0; s->pressure=sub(s->pressure,30);
        s->impairment=sub(s->impairment,40);
        break;
    case HOOF_VICE_RECOVERY_DAY:
        s->pressure=sub(s->pressure,3);
        s->impairment=sub(s->impairment,10);
        break;
    default: return 0;
    }
    if (!s->pressure && !s->impairment) s->dependent=0;
    s->last_event=event;
    return 1;
}
unsigned hoof_vice_readiness_cost(const HoofVice *s)
{
    if (!valid(s)) return 0;
    return (unsigned)s->impairment/4u+8u*s->dependent+7u*s->incident;
}
