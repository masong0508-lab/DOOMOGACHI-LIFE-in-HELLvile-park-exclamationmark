#ifndef HOOF_PROFILE_H
#define HOOF_PROFILE_H
#include <stdint.h>

#define P(id,limit,label,kind) HP_##id,
enum {
#include "profile_fields.inc"
    HOOF_PROFILE_FIELDS
};
#undef P

enum { HOOF_RACES = 3, HOOF_NAME = 11 };
typedef struct {
    /* Empty given name uses the original actor and the quick wardrobe. */
    char name[HOOF_NAME+1];
    uint8_t v[HOOF_PROFILE_FIELDS];
    uint16_t best[HOOF_RACES];
} HoofProfile;

/* An earned trail is tied to a resident's permanent record, independent
 * of outfits. Auto wears the highest tier won. Explicit choices are stable
 * when a later play session opens a new tier. */
static inline unsigned hoof_goal(unsigned mode)
{
    static const uint16_t goals[HOOF_RACES]={800,1000,1600};
    return goals[mode];
}

static inline int hoof_trail_available(const HoofProfile *p,unsigned v)
{
    return v<2 || (v<5 && p->best[v-2]>=hoof_goal(v-2));
}

static inline int hoof_trail(const HoofProfile *p)
{
    if (p->v[HP_trail]) return p->v[HP_trail]-1;
    for (int i=HOOF_RACES;i>0;--i) if (hoof_trail_available(p,i+1)) return i;
    return 0;
}

static inline unsigned hoof_options(unsigned id)
{
#define P(id,limit,label,kind) limit,
    static const uint16_t limits[] = {
#include "profile_fields.inc"
    };
#undef P
    return id < HOOF_PROFILE_FIELDS ? limits[id] : 0;
}

static inline unsigned hoof_month_days(unsigned month)
{
    static const uint8_t days[] = {31,29,31,30,31,30,31,31,30,31,30,31};
    return month < 12 ? days[month] : 0;
}

static inline int hoof_letter(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '-' || c == ' ';
}

static inline void hoof_short_name(const HoofProfile *p, unsigned actor, char text[6])
{
    const char *s=p->name[0] ? p->name : actor ? "Jules" : "Riley";
    unsigned i=0;
    while (s[i] && i<5) { text[i]=s[i]; ++i; }
    text[i]=0;
}
#endif
