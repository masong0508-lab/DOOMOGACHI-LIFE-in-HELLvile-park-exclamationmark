#ifndef HOOF_SUCCESSORS_H
#define HOOF_SUCCESSORS_H
#include <stddef.h>
#include <stdint.h>
#define HOOF_SKILLS 4u
#define HOOF_PAGE_MAX 16u
#define HOOF_NO_CURSOR SIZE_MAX
/* Eligibility/transfer permission come from the authoritative world roster. */
enum { HOOF_COMBAT, HOOF_RESEARCH, HOOF_ENGINEERING, HOOF_SOCIAL };
enum { HOOF_DESCENDANT, HOOF_HOUSEHOLD, HOOF_CITIZEN };
enum { HOOF_DEFENSE, HOOF_LAB, HOOF_EXPEDITION, HOOF_OBJECTIVES };
enum { HOOF_READY, HOOF_FIGHT, HOOF_SCIENCE, HOOF_HEALTH, HOOF_YOUNGEST, HOOF_FAMILY, HOOF_TRAVEL, HOOF_SORTS };
enum { HOOF_ALL, HOOF_ONLY_DESCENDANTS, HOOF_ONLY_HOUSEHOLD, HOOF_ONLY_CITIZENS, HOOF_FILTERS };
typedef struct {
    uint32_t id;
    uint16_t age;
    uint8_t eligible, relation, transfer_pct;
    uint8_t skills[HOOF_SKILLS], health, energy, resilience, travel;
} HoofCandidate;
typedef struct { uint8_t skills[HOOF_SKILLS]; } HoofLegacy;
typedef struct { uint8_t objective, sort, filter; } HoofQuery;
/* Preview learned skills only, never health, age or genes. transfer_pct is a
 * validated permission from the world (0..80); it is not granted by rank. */
int hoof_preview(const HoofCandidate *c, const HoofLegacy *legacy, uint8_t out[HOOF_SKILLS]);
int hoof_readiness(const HoofCandidate *c, const HoofLegacy *legacy, unsigned objective);
/* Immutable, unique-ID roster snapshot. Returns up to cap indices ordered
 * by query and ID, strictly after the prior page's last index, or from start.
 * Invalid arguments/cursor return 0. At most 16 results, no heap/sort of roster. */
size_t hoof_rank_page(const HoofCandidate *roster, size_t count, const HoofLegacy *legacy,
                      HoofQuery query, size_t after, size_t *out, size_t cap);
#endif
