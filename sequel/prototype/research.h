#ifndef HOOF_RESEARCH_H
#define HOOF_RESEARCH_H
#include <stddef.h>
#include <stdint.h>
/* Provisional gameplay units, not real chemistry or real-world work hours. */
enum { HOOF_SURVEY, HOOF_ARCHIVE, HOOF_IMAGING, HOOF_PROBE, HOOF_CODE,
       HOOF_COORDINATES, HOOF_PROJECT_ENGINEERING, HOOF_PARKSHIP, HOOF_PROJECTS };
#define HOOF_RESEARCH_WIRE 32u
#define HOOF_RESEARCH_STOCK 4095u
#define HOOF_RESEARCH_TASK 20u
typedef struct {
    uint32_t event;
    uint16_t stock, work[HOOF_PROJECTS];
} HoofResearch;
typedef enum { HOOF_WORK_REJECTED, HOOF_WORK_PROGRESS, HOOF_WORK_COMPLETE } HoofWork;
unsigned hoof_research_goal(unsigned project);
int hoof_research_done(const HoofResearch *s, unsigned project);
int hoof_research_available(const HoofResearch *s, unsigned project);
/* The world must authorize a completed activity or transfer and allocate a
 * monotonically increasing event ID. Rejection changes nothing. */
int hoof_research_supply(HoofResearch *s, uint32_t event, unsigned amount, int authorized);
HoofWork hoof_research_work(HoofResearch *s, uint32_t event, unsigned project,
                            unsigned work, int authorized);
int hoof_research_encode(const HoofResearch *s, uint8_t *out, size_t n);
int hoof_research_decode(HoofResearch *s, const uint8_t *in, size_t n);
#endif
