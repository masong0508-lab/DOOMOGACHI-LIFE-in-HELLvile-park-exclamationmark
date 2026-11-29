#ifndef HOOF_LIFE_LEDGER_H
#define HOOF_LIFE_LEDGER_H
#include <stddef.h>
#include <stdint.h>
#define HOOF_LIVES 100u
#define HOOF_WARN 10u
#define HOOF_WIRE 20u
#define HOOF_NONE UINT32_MAX
/* actor is the deceased character while pending, otherwise the active one.
 * event is the last committed permanent-death event ID, not an RNG value. */
typedef struct { uint32_t actor, event; uint8_t left, pending; } HoofLedger;
typedef enum { HOOF_IGNORED, HOOF_LOST, HOOF_REVEALED, HOOF_EXHAUSTED } HoofDeath;
int hoof_new(HoofLedger *s, uint32_t founder);
int hoof_visible(const HoofLedger *s); /* -1 means hidden */
HoofDeath hoof_death(HoofLedger *s, uint32_t actor, uint32_t event);
int hoof_choose(HoofLedger *s, uint32_t actor, int eligible);
int hoof_switch(HoofLedger *s, uint32_t actor, int eligible);
int hoof_encode(const HoofLedger *s, uint8_t *out, size_t n);
int hoof_decode(HoofLedger *s, const uint8_t *in, size_t n);
#endif
