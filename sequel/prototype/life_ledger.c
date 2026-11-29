#include "life_ledger.h"
#include <string.h>

static int valid(const HoofLedger *s)
{
    return s && s->actor != HOOF_NONE && s->left <= HOOF_LIVES && s->pending <= 1 &&
        (s->left || s->pending) && (s->left < HOOF_LIVES || (!s->pending && !s->event)) &&
        s->event >= HOOF_LIVES - s->left;
}
int hoof_new(HoofLedger *s, uint32_t founder)
{
    if (!s || founder == HOOF_NONE) return 0;
    s->actor = founder; s->event = 0; s->left = HOOF_LIVES; s->pending = 0;
    return 1;
}
int hoof_visible(const HoofLedger *s)
{
    return valid(s) && s->left <= HOOF_WARN ? (int)s->left : -1;
}
HoofDeath hoof_death(HoofLedger *s, uint32_t actor, uint32_t event)
{
    if (!valid(s) || s->pending || !s->left || actor != s->actor || event <= s->event)
        return HOOF_IGNORED;
    s->event = event; --s->left; s->pending = 1;
    return !s->left ? HOOF_EXHAUSTED : s->left == HOOF_WARN ? HOOF_REVEALED : HOOF_LOST;
}
int hoof_choose(HoofLedger *s, uint32_t actor, int eligible)
{
    if (!valid(s) || !s->pending || !s->left || !eligible || actor == HOOF_NONE || actor == s->actor)
        return 0;
    s->actor = actor; s->pending = 0; return 1;
}
int hoof_switch(HoofLedger *s, uint32_t actor, int eligible)
{
    if (!valid(s) || s->pending || !eligible || actor == HOOF_NONE) return 0;
    s->actor = actor; return 1;
}
static void put32(uint8_t *p, uint32_t x)
{
    unsigned i; for (i = 0; i < 4; ++i) p[i] = (uint8_t)(x >> (8u * i));
}
static uint32_t get32(const uint8_t *p)
{
    unsigned i; uint32_t x = 0; for (i = 0; i < 4; ++i) x |= (uint32_t)p[i] << (8u * i); return x;
}
static uint32_t crc(const uint8_t *p, size_t n)
{
    uint32_t x = UINT32_MAX; unsigned i;
    while (n--) { x ^= *p++; for (i = 0; i < 8; ++i) x = (x >> 1) ^ ((x & 1u) ? UINT32_C(0xedb88320) : 0); }
    return ~x;
}
int hoof_encode(const HoofLedger *s, uint8_t *out, size_t n)
{
    if (!valid(s) || !out || n != HOOF_WIRE) return 0;
    memcpy(out, "HFL1", 4); out[4] = s->left; out[5] = s->pending; out[6] = out[7] = 0;
    put32(out + 8, s->actor); put32(out + 12, s->event); put32(out + 16, crc(out, 16)); return 1;
}
int hoof_decode(HoofLedger *s, const uint8_t *in, size_t n)
{
    HoofLedger tmp = {0};
    if (!s || !in || n != HOOF_WIRE || memcmp(in, "HFL1", 4) || in[6] || in[7] ||
        get32(in + 16) != crc(in, 16)) return 0;
    tmp.left = in[4]; tmp.pending = in[5]; tmp.actor = get32(in + 8); tmp.event = get32(in + 12);
    if (!valid(&tmp)) return 0;
    *s = tmp; return 1;
}
