#ifndef HOOF_TRAITS_H
#define HOOF_TRAITS_H
#include <stdint.h>
#include <stddef.h>
#define HOOF_TRAIT_NONE UINT32_MAX
#define HOOF_TRAIT_WIRE 28u
#define HOOF_TRAIT_COUNT 3u
enum { HOOF_RESILIENCE, HOOF_RECOVERY, HOOF_CURIOSITY };
typedef struct {
    uint32_t id, parent[2], seed;
    uint8_t value[HOOF_TRAIT_COUNT];
} HoofTraits;
/* Only call for an authorized new identity, never for a switch or load.
 * NULL parents mean unknown biological lineage; adoptive ties are separate. */
int hoof_traits_birth(HoofTraits *out, uint32_t id, uint32_t seed,
                      const HoofTraits *a, const HoofTraits *b, int authorized);
int hoof_traits_encode(const HoofTraits *t, uint8_t *out, size_t n);
int hoof_traits_decode(HoofTraits *t, const uint8_t *in, size_t n);
#endif
