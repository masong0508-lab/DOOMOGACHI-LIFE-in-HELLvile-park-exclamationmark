#ifndef HOOF_VICE_H
#define HOOF_VICE_H
#include <stdint.h>
/* Fictional game points, not pharmacology. The world must authorize actions. */
typedef struct {
    uint32_t last_event;
    uint8_t pressure, impairment, dependent, incident;
} HoofVice;
enum { HOOF_VICE_CHOICE, HOOF_VICE_INCIDENT, HOOF_VICE_SUPPORT, HOOF_VICE_RECOVERY_DAY };
/* Incident denotes aftermath of an authored story event, never administration. */
int hoof_vice_apply(HoofVice *s, uint32_t seed, uint32_t event, unsigned age,
                    unsigned kind, int authorized);
unsigned hoof_vice_readiness_cost(const HoofVice *s);
#endif
