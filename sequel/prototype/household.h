#ifndef HOOF_HOUSEHOLD_H
#define HOOF_HOUSEHOLD_H
#include "campaign.h"
#define HOOF_HOME_MAX 10u
#define HOOF_HOME_WIRE 252u
#define HOOF_HOME_FUNDS_MAX 1000000u
#define HOOF_HOME_FOOD_MAX 99u
#define HOOF_HOME_MATERIAL_MAX 4095u
enum { HOOF_HOME_PRESENT=1, HOOF_HOME_ADULT=2, HOOF_HOME_JOB=4 };
enum { HOOF_HOME_NONE, HOOF_HOME_AWAY, HOOF_HOME_EAT, HOOF_HOME_SHOP,
       HOOF_HOME_REST, HOOF_HOME_SOCIAL, HOOF_HOME_WORK, HOOF_HOME_RESEARCH,
       HOOF_HOME_WAIT_FOOD, HOOF_HOME_IDLE, HOOF_HOME_ACTIONS };
typedef struct {
    uint32_t id, peer;
    uint8_t flags, hunger, energy, social, health, action, wage_skill, reserved;
} HoofHomeMember;
typedef struct {
    uint32_t day, funds;
    uint16_t food, materials;
    uint8_t count;
    HoofHomeMember members[HOOF_HOME_MAX];
} HoofHome;
/* One featured activity per present member per day. A requested project may
 * use the active person's activity; HOOF_PROJECTS means no research request.
 * The authoritative world must supply a valid living roster and authorize the
 * request. Both snapshots change together or neither changes. */
int hoof_home_day(HoofHome *h, HoofCampaign *c, uint32_t day, unsigned project);
/* Shared plans replace the active adult's and a present adult housemate's
 * featured activities, using two food. Rejection is atomic. Supper needs
 * rested participants; care admits tired/unwell adults and records REST.
 * SHOP reserves only the capable active adult, costs 12 opening funds and
 * supplies two food before other members follow their normal needs. It
 * rejects a pantry above 97, never truncates a purchase or also pays wages
 * to its shopper. WORK_PRACTICE spends six opening funds and reserves the
 * employed active adult's study activity. It raises their existing job
 * proficiency by up to ten, bounded at 100; it pays no wage that day.
 * All plans use existing fields without a wire change. */
enum { HOOF_HOME_PLAN_ROUTINE, HOOF_HOME_PLAN_SUPPER, HOOF_HOME_PLAN_CARE, HOOF_HOME_PLAN_SHOP,
       HOOF_HOME_PLAN_WORK_PRACTICE, HOOF_HOME_PLAN_SHIFT, HOOF_HOME_PLAN_LEARN,
       HOOF_HOME_PLAN_PERSONAL_CARE, HOOF_HOME_PLAN_OUTING, HOOF_HOME_PLAN_BULK_SHOP,
       HOOF_HOME_PLAN_SOUP, HOOF_HOME_PLAN_TWO_SOUPS, HOOF_HOME_PLAN_STOCK,
       HOOF_HOME_PLAN_CATALOG, HOOF_HOME_PLAN_MAP, HOOF_HOME_PLAN_LEAD, HOOF_HOME_PLANS };
/* The shelter covers both bowls if the pantry is empty and the household
 * cannot cover the pair. Read opening resources before any wages arrive. */
static inline unsigned hoof_home_soup_price(const HoofHome *h)
{
    return !h->food&&h->funds<9u?0u:9u;
}
typedef struct { uint8_t minimum, ceiling, wage, energy, effort; } HoofLabJob;
extern const HoofLabJob hoof_lab_jobs[3]; /* Catalog, map and lead in plan order. */
/* Explicit shifts reserve the active employee and pay their current wage.
 * A work lesson reserves two adults: an employed tutor with skill >=40 and
 * greater than the learner teaches up to ten points, never above their own
 * skill. Personal care uses one food and only the active adult's activity.
 * An outing pairs two capable adults socially without consuming food.
 * Bulk shopping pays 30 opening funds for six actual servings. These plans
 * reuse WORK, RESEARCH, REST, SOCIAL and SHOP, preserving old save meanings. */
int hoof_home_day_plan(HoofHome *h, HoofCampaign *c, uint32_t day, unsigned project, unsigned plan);
/* Explicit transfer from shared household materials to institutional stock. */
int hoof_home_supply(HoofHome *h, HoofCampaign *c, uint32_t event, unsigned amount, int authorized);
/* A compact experiment for storing one household and its campaign together;
 * the actual console journal still needs to commit the record durably. */
int hoof_home_encode(const HoofHome *h, const HoofCampaign *c, uint8_t *out, size_t n);
int hoof_home_decode(HoofHome *h, HoofCampaign *c, const uint8_t *in, size_t n);
#endif
