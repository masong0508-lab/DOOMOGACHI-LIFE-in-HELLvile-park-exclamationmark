/* family.c - the household table (owner: life; F1 part 1; family.h).
 *
 * Strong versions of life.h's family_count / family_member /
 * life_player_partner / life_family_count (weak "no family yet" defaults
 * live in weak_life.c). life_ending_facts stays LS5's.
 */
#include <string.h>
#include "doomo/doomo.h"
#include "doomo/family.h"
#include "doomo/playas.h"
#include "doomo/font.h"
#include "doomo/ui.h"
#include "doomo/audio.h"
#include "doomo/portrait.h"
#include "doomo/sim.h"
#include "doomo/items.h"
#include "doomo/part_meta.h"
#include "doomo/town.h"
#include "doomo/story.h"
#include "sim_int.h"
#ifdef DOOMO_HAS_TALK
#include "doomo/talk.h"
#endif

static uint8_t will_ = 2;   /* F7 free will level (FAMILY_WILL_NORMAL), saved in the family section's spare byte */
static FamilyMember fam_[FAMILY_MAX];
static uint16_t sq_a_, sq_b_;      /* F8 pending squabble */
static uint8_t sq_on_;
static uint8_t dis_kind_;          /* F10 pending disaster (not saved) */
static uint8_t dis_story_;         /* 1 = a story beat put it there (never random, Loss Off = rescue) */
static uint16_t dis_id_;
static uint8_t away_on_;           /* F9 a member is away helping until tomorrow (saved in family record) */
static uint16_t away_id_, away_stamp_;
#define BOND_DEFAULT 0x83u
static uint8_t bond_[FAMILY_MAX];   /* F7/F8: low nibble bond, high nibble mood, parallel to fam_ */
static uint8_t fam_n_;
/* A compact, process-local identity for delayed UI confirmations.
 * Keep this parallel to the roster, not in either saved record. */
static uint16_t member_stamp_[FAMILY_MAX], stamp_next_;
static uint16_t fresh_stamp_(void)
{
    if (++stamp_next_ == 0) ++stamp_next_;
    return stamp_next_;
}
static uint8_t neglect_grace_;   /* F6: skip the first neglect pass after a load */
static uint8_t loss_on_ = 1;     /* F6: the daily loss passes */
/* pool identities, by pool index (id - FAMILY_POOL_FIRST); a set bit = filled in */
static FamilyIdentity ident_[FAMILY_MAX];
static uint32_t ident_mask_;

/* ---- ids and the cap ------------------------------------------------------ */
int family_cap(void)
{
    int tier = family_tier();
#ifdef DOOMO_PLATFORM_GBA
    return HOUSEHOLD_CAP(1, tier);
#else
    return HOUSEHOLD_CAP(0, tier);
#endif
}

int family_creation_unlocked(void)
{
    return unlock_has(UL_STORY_CH1_DONE) ||
           (doomo_town.mode == TOWN_STORY &&
            doomo_town.story.chapter >= STORY_CH2 &&
            doomo_town.story.chapter <= STORY_CH_DONE);
}

const char *family_creation_hint(void)
{
    return "Finish Chapter 1: Welcome Home.";
}

int family_tier(void)
{
    /* Free play has no story to clear first: the full household room from day one. */
    if (doomo_town.mode == TOWN_FREEPLAY) return HOUSEHOLD_TIER_NGPLUS_DONE;
    return unlock_has(UL_LIFE_HOUSEHOLD_T2) ? HOUSEHOLD_TIER_NGPLUS_DONE
         : unlock_has(UL_LIFE_HOUSEHOLD_T1) ? HOUSEHOLD_TIER_GAME_DONE
         : HOUSEHOLD_TIER_START;
}

/* one toast for a new tier, with the cap this platform now has */
static void tier_toast_(void)
{
    char msg[64];
    doomo_snprintf(msg, sizeof(msg), STR_ICON_STAR " NEW UNLOCK! Household: room for %d", family_cap());
    ui_toast(msg);
    audio_sfx(SFX_SPARKLE);
}

int family_tier_story_done(void)
{
    int id = !unlock_has(UL_LIFE_HOUSEHOLD_T1) ? UL_LIFE_HOUSEHOLD_T1
           : !unlock_has(UL_LIFE_HOUSEHOLD_T2) ? UL_LIFE_HOUSEHOLD_T2 : -1;
    if (id < 0 || !unlock_grant_quiet(id)) return 0;
    if (id == UL_LIFE_HOUSEHOLD_T1) unlock_grant_quiet(UL_LIFE_PET_UPLIFT);   /* F5: the late-game uplift */
    tier_toast_();
    return id == UL_LIFE_HOUSEHOLD_T1 ? HOUSEHOLD_TIER_GAME_DONE : HOUSEHOLD_TIER_NGPLUS_DONE;
}

int family_tier_sync(int story_done)
{
    /* Loading an older Chapter 2+ story also records the already completed
     * welcome, so making a later free-play island keeps the creation gate. */
    if (doomo_town.mode == TOWN_STORY && doomo_town.story.chapter >= STORY_CH2 &&
        doomo_town.story.chapter <= STORY_CH_DONE) unlock_grant_quiet(UL_STORY_CH1_DONE);
    if (!story_done || !unlock_grant_quiet(UL_LIFE_HOUSEHOLD_T1)) return 0;
    unlock_grant_quiet(UL_LIFE_PET_UPLIFT);
    tier_toast_();
    return 1;
}

/* alive or a ghost (play-as.h: both can be played and may live in the house) */
static int res_lives_(const DoomoResident *r)
{
    return r && (r->status == RES_ALIVE || r->status == RES_GHOST);
}

static int is_pool(int id) { return id >= FAMILY_POOL_FIRST && id <= FAMILY_POOL_LAST; }

int family_id_ok(int id)
{
    return (id >= 0 && id < DOOMO_MAX_RESIDENTS) || is_pool(id);
}

static int find_slot(int id)
{
    int i;
    for (i = 0; i < fam_n_; i++)
        if (fam_[i].id == id) return i;
    return -1;
}

const FamilyMember *family_find(int id)
{
    int i = find_slot(id);
    return i < 0 ? NULL : &fam_[i];
}

uint16_t family_member_stamp(int id)
{
    int i = find_slot(id);
    return i < 0 ? 0 : member_stamp_[i];
}

int family_role(int id)
{
    int i = find_slot(id);
    return i < 0 ? FAMROLE_NONE : fam_[i].role;
}

int family_count_role(int role)
{
    int i, n = 0;
    for (i = 0; i < fam_n_; i++)
        if (fam_[i].role == role) n++;
    return n;
}

int family_pool_alloc(void)
{
    int id;
    for (id = FAMILY_POOL_FIRST; id <= FAMILY_POOL_LAST; id++)
        if (find_slot(id) < 0) return id;
    return -1;
}


/* ---- pool identities ---------------------------------------------------------- */
static int name_ok(const char *name)
{
    size_t i, n;
    if (!name) return 0;
    n = strlen(name);
    if (n < 1 || n > DOOMO_NAME_LEN - 1) return 0;
    for (i = 0; i < n; i++)
        if ((unsigned char)name[i] < 0x20 || (unsigned char)name[i] > 0x7E) return 0;
    return 1;
}

/* the identity of pool id from seed (the generated name / pronoun / romance),
 * with the caller's name and pronoun on top when given */
static void make_ident(int id, uint32_t seed, const char *name, int pronoun)
{
    DoomoResident r;
    FamilyIdentity *f = &ident_[id - FAMILY_POOL_FIRST];
    resident_generate(&r, seed);
    resident_sanitize(&r);
    memset(f, 0, sizeof(*f));
    f->seed = seed;
    memcpy(f->name, r.name, DOOMO_NAME_LEN);
    f->pronoun = RES_PRONOUN(&r);
    f->romance = (uint8_t)RES_ROMANCE(&r);
    if (name) {
        memset(f->name, 0, sizeof(f->name));
        memcpy(f->name, name, strlen(name));
    }
    if (pronoun >= 0 && pronoun < PRONOUN_COUNT) f->pronoun = (uint8_t)pronoun;
    ident_mask_ |= 1u << (id - FAMILY_POOL_FIRST);
}

/* the town's seed and the id: every household differs, a household is stable */
static uint32_t default_seed(int id)
{
    return doomo_town.seed ^ ((uint32_t)id * 0x9E3779B1u) ^ 0xFA11C0DEu;
}

static FamilyIdentity *ident_for(int id)
{
    if (!(ident_mask_ & (1u << (id - FAMILY_POOL_FIRST)))) make_ident(id, default_seed(id), NULL, -1);
    return &ident_[id - FAMILY_POOL_FIRST];
}

static void ident_drop(int id)
{
    if (!is_pool(id)) return;
    ident_mask_ &= ~(1u << (id - FAMILY_POOL_FIRST));
    memset(&ident_[id - FAMILY_POOL_FIRST], 0, sizeof(ident_[0]));
}

/* ---- the rules -------------------------------------------------------------- */
/* May `id` (with stage `stage`) hold `role`, ignoring the member's own current
 * role `self` (a slot or -1)? 0 or FAM_ERR_*. */
static int role_ok(int id, int stage, int role, int self)
{
    int i;
    if (role <= FAMROLE_NONE || role >= FAMROLE_COUNT) return FAM_ERR_ROLE;
    if ((role == FAMROLE_PET) != 0 && !is_pool(id)) return FAM_ERR_ROLE;   /* pets are pool members */
    if (role != FAMROLE_PARTNER) return 0;
    for (i = 0; i < fam_n_; i++)
        if (i != self && fam_[i].role == FAMROLE_PARTNER) return FAM_ERR_ROLE;   /* one partner */
    /* F5: a pet is never a partner, and neither is a pet that was uplifted: they are family */
    if (self >= 0 && (fam_[self].role == FAMROLE_PET || (is_pool(id) && ident_for(id)->spare[0]))) return FAM_ERR_GATE;
    /* LS0: adults only, both ways; a resident also passes the full gate */
    if (!LIFE_IS_ADULT(stage) || !LIFE_IS_ADULT(sim_life_stage(DOOMO_PLAYER_ID))) return FAM_ERR_GATE;
    if (id < DOOMO_MAX_RESIDENTS &&
        !(playas_romance_ok(DOOMO_PLAYER_ID, id) && playas_romance_ok(id, DOOMO_PLAYER_ID)))
        return FAM_ERR_GATE;
    return 0;
}

static int stage_of(int id, int stage)
{
    if (id < DOOMO_MAX_RESIDENTS) return sim_life_stage(id);
    return (stage >= 0 && stage < LIFE_COUNT) ? stage : LIFE_ADULT;
}

int family_add(int id, int role, int stage)
{
    FamilyMember *m;
    int st, r;
    if (!family_id_ok(id)) return FAM_ERR_ID;
    if (id < DOOMO_MAX_RESIDENTS && !res_lives_(town_res(id))) return FAM_ERR_ID;
    if (find_slot(id) >= 0) return FAM_ERR_DUP;
    if (fam_n_ >= FAMILY_MAX || fam_n_ >= family_cap()) return FAM_ERR_FULL;
    st = stage_of(id, stage);
    if ((r = role_ok(id, st, role, -1)) != 0) return r;
    if (id < DOOMO_MAX_RESIDENTS) {
        int other = family_shared_partner(id);
        DoomoEdge *e = other >= 0 ? rel_find(id, other) : NULL;
        /* An explicit move into the player's household changes their
         * address, while their friendship and its history remain. */
        if (e) e->kind &= (uint8_t)~REL_SHARED_HOME;
    }
    m = &fam_[fam_n_];
    memset(m, 0, sizeof(*m));
    m->id = (uint16_t)id;
    m->role = (uint8_t)role;
    m->stage = (uint8_t)st;
    m->since = (uint16_t)(doomo_town.day > 0xFFFFu ? 0xFFFFu : doomo_town.day);
    if (is_pool(id)) make_ident(id, default_seed(id), NULL, -1);   /* never a stale identity */
    bond_[fam_n_] = BOND_DEFAULT;
    member_stamp_[fam_n_] = fresh_stamp_();
    return fam_n_++;
}

int family_pool_add(int role, int stage, uint32_t seed, const char *name, int pronoun)
{
    int id = family_pool_alloc(), r;
    if (id < 0) return FAM_ERR_FULL;
    if (name && !name_ok(name)) return FAM_ERR_NAME;
    if ((r = family_add(id, role, stage)) < 0) return r;
    make_ident(id, seed, name, pronoun);
    return id;
}

const FamilyIdentity *family_identity(int id)
{
    return (is_pool(id) && find_slot(id) >= 0) ? ident_for(id) : NULL;
}

int family_set_name(int id, const char *name)
{
    FamilyIdentity *f;
    if (!is_pool(id) || find_slot(id) < 0) return FAM_ERR_ID;
    if (!name_ok(name)) return FAM_ERR_NAME;
    f = ident_for(id);
    memset(f->name, 0, sizeof(f->name));
    memcpy(f->name, name, strlen(name));
    return 0;
}

int family_resident(int id, DoomoResident *out)
{
    int i = find_slot(id);
    const FamilyIdentity *f;
    if (i < 0 || !out) return 0;
    if (id < DOOMO_MAX_RESIDENTS) {
        const DoomoResident *r = town_res(id);
        if (!r) return 0;
        *out = *r;
        return 1;
    }
    if (fam_[i].role == FAMROLE_PET) return 0;
    f = ident_for(id);
    resident_generate(out, f->seed);
    memset(out->name, 0, sizeof(out->name));
    memcpy(out->name, f->name, strlen(f->name));
    RES_SET_PRONOUN(out, f->pronoun);
    resident_set_romance(out, f->romance);
    resident_set_stage(out, fam_[i].stage);
    part_age_filter_resident(out, -1);   /* CR12: generated as an adult, worn at their stage */
    out->status = RES_ALIVE;
    resident_sanitize(out);
    return 1;
}

int family_set_role(int id, int role)
{
    int i = find_slot(id), r;
    if (i < 0) return FAM_ERR_ID;
    if ((r = role_ok(id, stage_of(id, fam_[i].stage), role, i)) != 0) return r;
    if (fam_[i].role != role) member_stamp_[i] = fresh_stamp_();
    fam_[i].role = (uint8_t)role;
    if (role == FAMROLE_PET && away_on_ && away_id_ == id) away_on_ = 0;
    return 0;
}

int family_remove(int id)
{
    int i = find_slot(id);
    if (i < 0) return 0;
    if (away_on_ && away_id_ == id) away_on_ = 0;  /* never transfer a trip to a reused pool ID */
    if (sq_on_ && (sq_a_ == id || sq_b_ == id)) sq_on_ = 0; /* nor a disagreement */
    if (dis_kind_ && dis_id_ == id) { dis_kind_ = 0; dis_story_ = 0; }
#ifdef DOOMO_HAS_TALK
    if (is_pool(id)) talk_forget_departed(id);
#endif
    ident_drop(id);
    memmove(&fam_[i], &fam_[i + 1], (size_t)(fam_n_ - i - 1) * sizeof(fam_[0]));
    memmove(&bond_[i], &bond_[i + 1], (size_t)(fam_n_ - i - 1));
    memmove(&member_stamp_[i], &member_stamp_[i + 1],
            (size_t)(fam_n_ - i - 1) * sizeof(member_stamp_[0]));
    member_stamp_[fam_n_ - 1] = 0;
    bond_[fam_n_ - 1] = BOND_DEFAULT;
    fam_n_--;
    memset(&fam_[fam_n_], 0, sizeof(fam_[0]));
    return 1;
}

void family_clear(void)
{
    neglect_grace_ = 0;
    sq_on_ = 0;
    dis_kind_ = 0;
    dis_story_ = 0;
    away_on_ = 0;
    will_ = FAMILY_WILL_NORMAL;
    memset(fam_, 0, sizeof(fam_));
    memset(bond_, BOND_DEFAULT, sizeof(bond_));
    memset(member_stamp_, 0, sizeof(member_stamp_));
    fam_n_ = 0;
    family_pool_reset();
}

/* ---- F4 part 1: the life cycle (family.h) ------------------------------------- */
static const uint8_t stage_days_[LIFE_COUNT] = {
    0,      /* ADULT: does not age here  */
    4,      /* BABY                      */
    6,      /* TODDLER                   */
    10,     /* CHILD                     */
    10,     /* TEEN                      */
    0       /* ELDER                     */
};
static uint16_t aged_id_[FAMILY_MAX];
static uint8_t  aged_st_[FAMILY_MAX];
static uint8_t  aged_n_;

int family_stage_days(int stage)
{
    return (unsigned)stage < LIFE_COUNT ? stage_days_[stage] : 0;
}

static void aged_note_(const FamilyMember *m)
{
    if (aged_n_ < FAMILY_MAX) {
        aged_id_[aged_n_] = m->id;
        aged_st_[aged_n_] = m->stage;
        aged_n_++;
    }
}

static const char *member_name_(int id)
{
    if (id < DOOMO_MAX_RESIDENTS) return town_res(id)->name;
    return is_pool(id) ? ident_for(id)->name : "";
}

/* "Mo grew up! Now: Toddler" */
static void aged_toast_(int n)
{
    char msg[64];
    doomo_snprintf(msg, sizeof(msg), STR_ICON_STAR " %s grew up! Now: %s",
                   member_name_(aged_id_[n]), doomo_life_stage_names[aged_st_[n]]);
    ui_toast(msg);
}

static void mood_add_(int i, int d);

/* F4: a birthday is a family event. The one who grew up beams (+4), everyone else who is
 * not a pet is proud (+2), and the news says so. Always on (it is not free will's). */
static void milestone_(int id, int stage)
{
    static const char *const lines[LIFE_COUNT] = {
        NULL, "%s took their first steps!", "%s started school. Backpack: huge.",
        "%s is a teenager now. Doors will slam.", "%s is all grown up!", "%s is a wise elder now."
    };
    char msg[NEWS_LEN];
    int i, me = find_slot(id);
    if (me < 0 || stage < 0 || stage >= LIFE_COUNT || !lines[stage]) return;
    doomo_snprintf(msg, sizeof(msg), lines[stage], member_name_(id));
    sim_news_push(msg);
    mood_add_(me, 4);
    for (i = 0; i < fam_n_; i++)
        if (i != me && fam_[i].role != FAMROLE_PET) mood_add_(i, 2);
}

/* Days until this member grows into the next stage: 0 for a pet, an adult, an elder, a resident
 * (the sim ages them) and a non-member. */
int family_stage_days_left(int id)
{
    int i = find_slot(id), days, left;
    if (i < 0 || fam_[i].role == FAMROLE_PET || !is_pool(id)) return 0;
    days = family_stage_days(fam_[i].stage);
    if (days <= 0) return 0;
    left = days - (int)(fam_[i].flags & FAMILY_FL_AGE);
    return left > 0 ? left : 1;
}

int family_age_daily(void)
{
    int i;
    aged_n_ = 0;
    for (i = 0; i < fam_n_; i++) {
        FamilyMember *m = &fam_[i];
        int days, p;
        if (m->role == FAMROLE_PET) continue;
        if (m->id < DOOMO_MAX_RESIDENTS) {              /* a resident: the sim owns the stage */
            int st = sim_life_stage(m->id);
            if (st != m->stage) {
                m->stage = (uint8_t)st;
                m->flags = (uint8_t)(m->flags & ~FAMILY_FL_AGE);
                aged_note_(m);
            }
            continue;
        }
        days = family_stage_days(m->stage);
        if (days <= 0) continue;
        p = (int)(m->flags & FAMILY_FL_AGE) + 1;
        if (p < days) {
            m->flags = (uint8_t)((m->flags & ~FAMILY_FL_AGE) | (unsigned)p);
            continue;
        }
        m->stage = (uint8_t)life_stage_next(m->stage);
        m->flags = (uint8_t)(m->flags & ~FAMILY_FL_AGE);
        aged_note_(m);
    }
    for (i = 0; i < aged_n_; i++) {
        aged_toast_(i);
        portrait_invalidate(aged_id_[i]);     /* their old face and body are stale */
        milestone_(aged_id_[i], aged_st_[i]);
    }
    return aged_n_;
}

static int child_arrives_(int stage, const char *name, int pronoun, int adoption)
{
    int i, id = family_pool_alloc(), r;
    char msg[64];
    const char *child_name;
    if (id < 0) return FAM_ERR_FULL;
    r = family_pool_add(FAMROLE_CHILD, stage,
                        default_seed(id) ^ ((uint32_t)doomo_town.day * 0x85EBCA6Bu), name, pronoun);
    if (r < 0) return r;
    child_name = family_identity(r)->name;
    doomo_snprintf(msg, sizeof(msg), adoption ? STR_ICON_HEART " Welcome home, %s!"
                                             : STR_ICON_HEART " It's a baby! Welcome, %s!", child_name);
    ui_toast(msg);
    for (i = 0; i < fam_n_; i++)
        if (fam_[i].id != r && fam_[i].role != FAMROLE_PET) mood_add_(i, 3);
    doomo_snprintf(msg, sizeof(msg), adoption ? "%s joined the family!"
                                             : "Baby %s has arrived! The whole house is glowing.", child_name);
    sim_news_push(msg);
    audio_sfx(SFX_SPARKLE);
    return r;
}

int family_birth(const char *name, int pronoun)
{
    if (family_count_role(FAMROLE_PARTNER) < 1) return FAM_ERR_NOPARTNER;
    if (!LIFE_IS_ADULT(sim_life_stage(DOOMO_PLAYER_ID))) return FAM_ERR_GATE;
    return child_arrives_(LIFE_BABY, name, pronoun, 0);
}

int family_adopt_guardian_ok(void)
{
    int id = playas_avatar(), stage;
    if (id <= DOOMO_PLAYER_ID) stage = sim_life_stage(id);
    else {
        const FamilyMember *m = family_find(id);
        if (!m || m->role == FAMROLE_PET) return 0;
        stage = m->stage;
    }
    return LIFE_IS_ADULT(stage);
}

int family_adopt(int stage, const char *name, int pronoun)
{
    if (stage < LIFE_BABY || stage > LIFE_TEEN) return FAM_ERR_STAGE;
    if (!family_adopt_guardian_ok()) return FAM_ERR_GUARDIAN;
    return child_arrives_(stage, name, pronoun, 1);
}

int family_aged_count(void) { return aged_n_; }
int family_aged_id(int n) { return (n >= 0 && n < aged_n_) ? (int)aged_id_[n] : -1; }
int family_aged_stage(int n) { return (n >= 0 && n < aged_n_) ? (int)aged_st_[n] : -1; }

int family_stage_progress(int id)
{
    int i = find_slot(id);
    return i < 0 ? 0 : (int)(fam_[i].flags & FAMILY_FL_AGE);
}

/* ---- life.h: the strong versions ------------------------------------------------ */
int family_count(void) { return fam_n_; }

int family_member(int i) { return (i >= 0 && i < fam_n_) ? (int)fam_[i].id : -1; }

int life_player_partner(void)
{
    int i;
    for (i = 0; i < fam_n_; i++)
        if (fam_[i].role == FAMROLE_PARTNER) return fam_[i].id;
    return -1;
}

int life_family_count(void) { return fam_n_ ? fam_n_ + 1 : 0; }

/* life.h: the facts the ending resolver reads (partner, household, kids). */
int life_kids_count(void)
{
    int i, kids = 0;
    for (i = 0; i < fam_n_; i++)
        if (fam_[i].role == FAMROLE_CHILD) kids++;
    return (uint8_t)kids;
}

void life_ending_facts(LifeEndingFacts *out)
{
    int i;
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->partner = (int16_t)life_player_partner();
    if (out->partner >= 0)
        out->partner_adult = (uint8_t)(LIFE_IS_ADULT(sim_life_stage(out->partner)) && LIFE_IS_ADULT(sim_life_stage(DOOMO_PLAYER_ID)));
    {   /* island happiness: the mean HAPPY of everyone alive */
        const DoomoResident *r = doomo_town.res;      /* by slot: the same people, no look-up of 1000 ids */
        int n = 0, sum = 0, k;
        for (k = 0; k < DOOMO_LIVE_RESIDENTS; k++, r++) {
            if (r->status == RES_ALIVE) { sum += r->stat[STAT_HAPPY]; n++; }
        }
        out->happiness = (uint8_t)(n ? DOOMO_CLAMP(sum / n, 0, 100) : 0);
    }
    out->household = (uint8_t)life_family_count();
    for (i = 0; i < fam_n_; i++)             /* housemates who have a closest housemate */
        if (family_close_id(fam_[i].id) >= 0 && out->best_friends < 255) out->best_friends++;
    out->kids = (uint8_t)life_kids_count();
    for (i = 0; i < family_memorial_count(); i++) {
        const FamilyMemorial *m = family_memorial(i);
        if (m && m->cause == FAMLOSS_NEGLECT && out->neglect_deaths < 255) out->neglect_deaths++;
    }
    {
        const DoomoSimStats *st = sim_stats();
        if (st) {
            out->couples = (uint8_t)(st->marriages > 255 ? 255 : st->marriages);
            out->exorcisms_won = (uint8_t)(st->exorcisms_auto > 255 ? 255 : st->exorcisms_auto);
        }
    }
}

/* ---- the LIFE chunk's section: [count u8][reserved u8] then 8 B per member ------ */
uint32_t family_save_size(void)
{
    return fam_n_ ? FAMILY_SEC_HEAD + 8u * fam_n_ : 0;
}

uint32_t family_save(uint8_t *dst, uint32_t cap)
{
    uint32_t o = FAMILY_SEC_HEAD;
    int i;
    if (!fam_n_ || cap < family_save_size()) return 0;
    dst[0] = fam_n_;
    dst[1] = will_ == FAMILY_WILL_NORMAL ? 0 : (uint8_t)(will_ + 1);   /* 0 = the default */
    for (i = 0; i < fam_n_; i++, o += 8) {
        dst[o] = (uint8_t)fam_[i].id;
        dst[o + 1] = (uint8_t)(fam_[i].id >> 8);
        dst[o + 2] = fam_[i].role;
        dst[o + 3] = fam_[i].stage;
        dst[o + 4] = fam_[i].flags;
        dst[o + 5] = (uint8_t)(away_on_ && fam_[i].id == away_id_);
        dst[o + 6] = (uint8_t)fam_[i].since;
        dst[o + 7] = (uint8_t)(fam_[i].since >> 8);
    }
    return o;
}

/* Rejects (and resets) a section that is cut short, too big for this
 * platform, repeats an id, has a bad id / role / stage, a pet that is not a
 * pool member or more than one partner. It does not re-apply the gate: a
 * saved partner was legal when chosen (sim_romance_sweep keeps the sim
 * safe) and the cap may have been higher on another platform. */
int family_load(const uint8_t *src, uint32_t len)
{
    FamilyMember tmp[FAMILY_MAX];
    int n, i, j, partners = 0, trip = -1, trip_marks = 0;
    if (len < FAMILY_SEC_HEAD) return 0;
    n = src[0];
    if (n < 1 || n > FAMILY_MAX || len != FAMILY_SEC_HEAD + 8u * (uint32_t)n) return 0;
    for (i = 0; i < n; i++) {
        const uint8_t *p = src + FAMILY_SEC_HEAD + 8 * i;
        tmp[i].id = (uint16_t)(p[0] | (p[1] << 8));
        tmp[i].role = p[2];
        tmp[i].stage = p[3];
        tmp[i].flags = p[4];
        tmp[i].spare = 0;
        tmp[i].since = (uint16_t)(p[6] | (p[7] << 8));
        if (!family_id_ok(tmp[i].id) || tmp[i].stage >= LIFE_COUNT) return 0;
        if (tmp[i].role <= FAMROLE_NONE || tmp[i].role >= FAMROLE_COUNT) return 0;
        if (tmp[i].role == FAMROLE_PET && !is_pool(tmp[i].id)) return 0;
        if (tmp[i].role == FAMROLE_PARTNER && ++partners > 1) return 0;
        if (p[5] == 1) {                 /* old saves used zero; ignore unknown reserved values */
            trip_marks++;
            if (tmp[i].role != FAMROLE_PET && (tmp[i].stage == LIFE_ADULT ||
                tmp[i].stage == LIFE_ELDER || tmp[i].stage == LIFE_TEEN)) trip = i;
        }
        for (j = 0; j < i; j++)
            if (tmp[j].id == tmp[i].id) return 0;
    }
    memset(fam_, 0, sizeof(fam_));
    memcpy(fam_, tmp, (size_t)n * sizeof(tmp[0]));
    memset(bond_, BOND_DEFAULT, sizeof(bond_));
    fam_n_ = (uint8_t)n;
    memset(member_stamp_, 0, sizeof(member_stamp_));
    for (i = 0; i < n; i++) member_stamp_[i] = fresh_stamp_();
    will_ = (uint8_t)((src[1] >= 1 && src[1] <= 5) ? src[1] - 1 : FAMILY_WILL_NORMAL);
    dis_kind_ = 0;
    dis_story_ = 0;
    /* Drop ambiguous or inappropriate optional trip markers, not the household. */
    away_on_ = (uint8_t)(trip_marks == 1 && trip >= 0);
    away_id_ = away_on_ ? tmp[trip].id : 0;
    away_stamp_ = away_on_ ? fresh_stamp_() : 0;
    sq_on_ = 0;
    neglect_grace_ = 1;                 /* F6: a load never costs a day of care */
    return 1;
}

/* ---- the POOL section: [count u8][reserved u8], then per pool member in table
 * order [id u16][seed u32][name 12][pronoun u8][romance u8][0][0] ---------------- */
static int pool_members(void)
{
    int i, n = 0;
    for (i = 0; i < fam_n_; i++)
        if (is_pool(fam_[i].id)) n++;
    return n;
}

uint32_t family_pool_save_size(void)
{
    int n = pool_members();
    return n ? FAMILY_SEC_HEAD + FAMILY_POOL_REC * (uint32_t)n : 0;
}

uint32_t family_pool_save(uint8_t *dst, uint32_t cap)
{
    uint32_t o = FAMILY_SEC_HEAD;
    int i;
    if (!pool_members() || cap < family_pool_save_size()) return 0;
    dst[0] = (uint8_t)pool_members();
    dst[1] = 0;
    for (i = 0; i < fam_n_; i++) {
        const FamilyIdentity *f;
        if (!is_pool(fam_[i].id)) continue;
        f = ident_for(fam_[i].id);
        dst[o] = (uint8_t)fam_[i].id;
        dst[o + 1] = (uint8_t)(fam_[i].id >> 8);
        dst[o + 2] = (uint8_t)f->seed;
        dst[o + 3] = (uint8_t)(f->seed >> 8);
        dst[o + 4] = (uint8_t)(f->seed >> 16);
        dst[o + 5] = (uint8_t)(f->seed >> 24);
        memcpy(dst + o + 6, f->name, DOOMO_NAME_LEN);
        dst[o + 18] = f->pronoun;
        dst[o + 19] = f->romance;
        dst[o + 20] = f->spare[0];          /* F5: kind + 1 of an uplifted pet, else 0 */
        dst[o + 21] = 0;
        o += FAMILY_POOL_REC;
    }
    return o;
}

void family_pool_reset(void)
{
    int i;
    for (i = 0; i < fam_n_; i++)
        if (is_pool(fam_[i].id)) member_stamp_[i] = fresh_stamp_();
    memset(ident_, 0, sizeof(ident_));
    ident_mask_ = 0;
}

/* Rejects a section that is cut short, has too many entries for this
 * platform, repeats an id, names an id outside the pool, or holds an
 * identity that is not valid (a name that is empty, not NUL padded or not
 * printable ASCII, a pronoun or romance out of range). The entries are kept
 * by id and need not be members yet: the family section may load after. */
int family_pool_load(const uint8_t *src, uint32_t len)
{
    FamilyIdentity tmp[FAMILY_MAX];
    uint32_t seen = 0, mask = 0;
    int n, i, j;
    if (len < FAMILY_SEC_HEAD) return 0;
    n = src[0];
    if (n < 1 || n > FAMILY_MAX || len != FAMILY_SEC_HEAD + FAMILY_POOL_REC * (uint32_t)n) return 0;
    memset(tmp, 0, sizeof(tmp));
    for (i = 0; i < n; i++) {
        const uint8_t *p = src + FAMILY_SEC_HEAD + FAMILY_POOL_REC * i;
        int id = p[0] | (p[1] << 8), k, len_name = 0;
        FamilyIdentity *f;
        if (!is_pool(id)) return 0;
        k = id - FAMILY_POOL_FIRST;
        if (seen & (1u << k)) return 0;
        seen |= 1u << k;
        f = &tmp[k];
        f->seed = (uint32_t)p[2] | ((uint32_t)p[3] << 8) | ((uint32_t)p[4] << 16) | ((uint32_t)p[5] << 24);
        memcpy(f->name, p + 6, DOOMO_NAME_LEN);
        f->pronoun = p[18];
        f->romance = p[19];
        while (len_name < DOOMO_NAME_LEN && f->name[len_name]) len_name++;
        if (len_name < 1 || len_name > DOOMO_NAME_LEN - 1) return 0;
        for (j = 0; j < len_name; j++)
            if ((unsigned char)f->name[j] < 0x20 || (unsigned char)f->name[j] > 0x7E) return 0;
        for (j = len_name; j < DOOMO_NAME_LEN; j++)
            if (f->name[j]) return 0;
        f->spare[0] = p[20];
        if (f->pronoun >= PRONOUN_COUNT || f->romance >= ROMANCE_COUNT || p[20] > FAMPET_COUNT || p[21]) return 0;
        mask |= 1u << k;
    }
    memcpy(ident_, tmp, sizeof(ident_));
    ident_mask_ = mask;
    for (i = 0; i < fam_n_; i++)
        if (is_pool(fam_[i].id)) member_stamp_[i] = fresh_stamp_();
    return 1;
}

typedef char family_worst_fits_[(LIFE_SEC_HDR + FAMILY_SZ_WORST <= LIFE_SZ_LS1_PLAN - LIFE_SEC_HDR - LIFE_SZ_NEWS) ? 1 : -1];
typedef char family_rec_is_8_[(sizeof(FamilyMember) == 8) ? 1 : -1];
typedef char family_pool_fits_[(LIFE_SEC_HDR + FAMILY_SZ_WORST + LIFE_SEC_HDR + FAMILY_POOL_SZ_WORST + LIFE_SEC_HDR + LIFE_SZ_NEWS + 8u <= LIFE_SZ_LS1_PLAN) ? 1 : -1];
typedef char family_ident_is_20_[(sizeof(FamilyIdentity) == 20) ? 1 : -1];

/* ---- F6: loss (family.h) --------------------------------------------------------- */
static FamilyMemorial mem_[FAMILY_MEMORIAL_MAX];   /* oldest first */
static uint8_t mem_n_;
/* The list is append-only with oldest-first eviction. A single serial
 * identifies every current row without an extra array or saved fields. */
static uint32_t mem_serial_;
static void memorial_advance_(unsigned count)
{
    mem_serial_ += count;
    if (mem_serial_ <= FAMILY_MEMORIAL_MAX)
        mem_serial_ = FAMILY_MEMORIAL_MAX + 1u;
}

void family_loss_set(int on) { loss_on_ = (uint8_t)(on != 0); }
int  family_loss_enabled(void) { return loss_on_; }

static int is_minor_member_(const FamilyMember *m)
{
    return m->role != FAMROLE_PET && LIFE_IS_MINOR(m->stage);
}

/* does the pool member keep the name its id would be generated with? */
static int default_name_(int id)
{
    DoomoResident r;
    const FamilyIdentity *f = ident_for(id);
    if (f->seed != default_seed(id)) return 0;
    resident_generate(&r, f->seed);
    resident_sanitize(&r);
    return strncmp(f->name, r.name, DOOMO_NAME_LEN) == 0;
}

static void memorial_add_(const FamilyMember *m, int cause)
{
    FamilyMemorial *e;
    if (mem_n_ >= FAMILY_MEMORIAL_MAX) {
        memmove(&mem_[0], &mem_[1], (size_t)(FAMILY_MEMORIAL_MAX - 1) * sizeof(mem_[0]));
        mem_n_ = FAMILY_MEMORIAL_MAX - 1;
    }
    e = &mem_[mem_n_++];
    memorial_advance_(1);
    memset(e, 0, sizeof(*e));
    e->id = m->id;
    e->day = (uint16_t)(doomo_town.day > 0xFFFFu ? 0xFFFFu : doomo_town.day);
    e->cause = (uint8_t)cause;
    e->bits = (uint8_t)((m->stage & 7) | ((m->role & 7) << 3));
    if (is_pool(m->id)) {
        e->bits |= FAMILY_MEM_POOL;
        if (default_name_(m->id)) e->bits |= FAMILY_MEM_DEFNAME;
    }
}

/* The one place a member leaves for good. `force` is for the sim's own verdict on a
 * resident (sim_lay_to_rest, an eviction): the minor rules below belong to the
 * household's passes, not to what the sim already decided. */
static int lose_(int id, int cause, int force)
{
    char msg[64], name[DOOMO_NAME_LEN + 1];
    int minor_gone;
    int i = find_slot(id);
    if (i < 0 || cause < FAMLOSS_AGE || cause >= FAMLOSS_COUNT) return 0;
    /* R5 (amended by the owner): a child can be lost to illness or Hell, only while Loss is on,
     * never to old age or neglect; always off-screen and gentle. */
    if (!force && is_minor_member_(&fam_[i]) && cause != FAMLOSS_GONE &&
        (!loss_on_ || (cause != FAMLOSS_ILLNESS && cause != FAMLOSS_DEMON))) return 0;
    if (fam_[i].role == FAMROLE_PARTNER && cause != FAMLOSS_GONE)
        sim_news_push("You are grieving. Your strength is down for a while.");
    minor_gone = is_minor_member_(&fam_[i]) && cause != FAMLOSS_GONE;
    memcpy(name, member_name_(id), DOOMO_NAME_LEN);
    name[DOOMO_NAME_LEN] = 0;
    memorial_add_(&fam_[i], cause);
    family_remove(id);
    if (minor_gone) {
        doomo_snprintf(msg, sizeof(msg), "%s has gone to rest. Always remembered.", name);
    } else switch (cause) {
    case FAMLOSS_AGE:      doomo_snprintf(msg, sizeof(msg), "%s passed peacefully. Rest well.", name); break;
    case FAMLOSS_NEGLECT:  doomo_snprintf(msg, sizeof(msg), "%s didn't make it. Look after the others.", name); break;
    case FAMLOSS_DEMON:    doomo_snprintf(msg, sizeof(msg), "%s was lost to Hell. They're missed.", name); break;
    case FAMLOSS_GONE:     doomo_snprintf(msg, sizeof(msg), "%s moved away. Visit soon!", name); break;
    default:               doomo_snprintf(msg, sizeof(msg), "%s passed away. They're missed.", name); break;
    }
    ui_toast(msg);
    return 1;
}

int family_lose(int id, int cause) { return lose_(id, cause, 0); }

/* F6: a resident member's death in the sim. The sim decides (sim_lay_to_rest, an eviction), the
 * household follows: a memorial, the grief for a partner, the toast. A kid is never shown dying
 * (R5): a minor resident only "moves away". Called from sim_lay_to_rest and swept daily, so a
 * death that came by any other road is caught too. 1 if a member was taken out. */
int family_resident_gone(int id)
{
    const DoomoResident *r;
    int cause;
    if (id < 0 || id >= DOOMO_MAX_RESIDENTS || find_slot(id) < 0) return 0;
    r = town_res(id);
    if (r && r->status != RES_DEAD && r->status != RES_EMPTY) return 0;   /* ghosts, the possessed and the soul-lost are still here */
    if (!r || r->status == RES_EMPTY || is_minor_member_(&fam_[find_slot(id)])) cause = FAMLOSS_GONE;
    else switch (r->death_cause) {
    case DEATH_LAID_TO_REST: case DEATH_OLD_AGE: cause = FAMLOSS_AGE; break;
    case DEATH_MONSTER: case DEATH_DEMON_ATTACK: cause = FAMLOSS_DEMON; break;
    case DEATH_NEGLECT: cause = FAMLOSS_NEGLECT; break;
    default: cause = FAMLOSS_ILLNESS; break;
    }
    return lose_(id, cause, 1);
}

void family_care(int id)
{
    int i = find_slot(id);
    if (i < 0) return;
    fam_[i].spare = 1;
    if ((bond_[i] & 15u) < FAMILY_BOND_MAX) bond_[i]++;
    if ((bond_[i] >> 4) < 15u) bond_[i] = (uint8_t)(bond_[i] + 0x10u);
    fam_[i].flags = (uint8_t)(fam_[i].flags & ~FAMILY_FL_NEGLECT);
}

/* ---- F5: pets (family.h) -------------------------------------------------------- */
static const char *const pet_kind_names_[FAMPET_COUNT] = {
    "Imp-cat", "Hellhound pup", "Bat", "Slug", "Crow", "Bone hamster"
};

const char *family_pet_kind_name(int kind)
{
    return (kind >= 0 && kind < FAMPET_COUNT) ? pet_kind_names_[kind] : "";
}

int family_pet_kind(int id)
{
    const FamilyMember *m = family_find(id);
    if (!m || m->role != FAMROLE_PET || !is_pool(id)) return -1;
    return (int)(ident_for(id)->seed % FAMPET_COUNT);
}

static int neglect_of_(const FamilyMember *m)
{
    return (int)((m->flags & FAMILY_FL_NEGLECT) >> FAMILY_NEGLECT_SHIFT);
}

int family_pet_fed(int id)
{
    const FamilyMember *m = family_find(id);
    if (!m || m->role != FAMROLE_PET) return 0;
    return DOOMO_MAX(0, 100 - 15 * neglect_of_(m));
}

int family_pet_hungry(int id)
{
    const FamilyMember *m = family_find(id);
    return m && m->role == FAMROLE_PET && neglect_of_(m) >= 2;
}

int family_pet_tend(int id, int what)
{
    const FamilyMember *m = family_find(id);
    if (!m || m->role != FAMROLE_PET || what < FAMPET_FEED || what > FAMPET_PLAY) return 0;
    family_care(id);
    family_mood_add(id, what == FAMPET_PLAY ? 3 : 2);
    return 1;
}

/* ---- F5 part 2: old age and the uplift (family.h) ------------------------------------ */
int family_pet_age_days(int id)
{
    const FamilyMember *m = family_find(id);
    int d;
    if (!m || m->role != FAMROLE_PET) return 0;
    d = (int)doomo_town.day - (int)m->since;
    return d < 0 ? 0 : d;
}

int family_pet_old(int id)
{
    return family_pet_age_days(id) >= FAMILY_PET_OLD_DAYS;
}

int family_pet_old_days_left(int id)
{
    const FamilyMember *m = family_find(id);
    int left;
    if (!m || m->role != FAMROLE_PET || !loss_on_ || !family_pet_old(id)) return 0;
    left = FAMILY_PET_OLD_PASS - (int)(m->flags & FAMILY_FL_AGE);
    return left > 0 ? left : 1;
}

static void pet_old_note_(int id)
{
    char msg[NEWS_LEN];
    doomo_snprintf(msg, sizeof(msg), STR_ICON_HEART " %s is getting old. Treasure them!", member_name_(id));
    ui_toast(msg);
    doomo_snprintf(msg, sizeof(msg), "%s has grey whiskers now.", member_name_(id));
    sim_news_push(msg);
}

static void pet_slow_note_(int id)
{
    char msg[64];
    doomo_snprintf(msg, sizeof(msg), STR_ICON_HEART " %s is slowing down. Spend time together.", member_name_(id));
    ui_toast(msg);
}

int family_uplift_unlocked(void)
{
    return unlock_has(UL_LIFE_PET_UPLIFT) || unlock_has(UL_LIFE_HOUSEHOLD_T1);
}

int family_uplift_check(int id)
{
    const FamilyMember *m = family_find(id);
    if (!m || m->role != FAMROLE_PET || !is_pool(id)) return FAMUP_NOT_PET;
    if (!family_uplift_unlocked()) return FAMUP_LOCKED;
    if (family_bond(id) < FAMILY_UPLIFT_BOND) return FAMUP_BOND;
    return FAMUP_OK;
}

int family_uplifted_kind(int id)
{
    const FamilyMember *m = family_find(id);
    int k;
    if (!m || m->role == FAMROLE_PET || !is_pool(id)) return -1;
    k = (int)ident_for(id)->spare[0] - 1;
    return (k >= 0 && k < FAMPET_COUNT) ? k : -1;
}

int family_uplift(int id)
{
    int r = family_uplift_check(id), i, k;
    FamilyIdentity *f;
    char msg[NEWS_LEN];
    if (r != FAMUP_OK) return r;
    i = find_slot(id);
    k = family_pet_kind(id);
    f = ident_for(id);
    f->spare[0] = (uint8_t)(k + 1);
    f->romance = (uint8_t)ROMANCE_NONE;         /* family, never a partner */
    fam_[i].role = FAMROLE_HOUSEMATE;
    member_stamp_[i] = fresh_stamp_();
    fam_[i].stage = LIFE_ADULT;
    fam_[i].flags = 0;                          /* no old days, no neglect: they start fresh */
    family_care(id);
    mood_add_(i, 6);
    for (r = 0; r < fam_n_; r++)
        if (r != i && fam_[r].role != FAMROLE_PET) mood_add_(r, 2);
    portrait_invalidate(id);
    doomo_snprintf(msg, sizeof(msg), STR_ICON_STAR " %s can talk now! Say hello.", member_name_(id));
    ui_toast(msg);
    doomo_snprintf(msg, sizeof(msg), "%s was uplifted and can talk now!", member_name_(id));
    sim_news_push(msg);
    audio_sfx(SFX_SPARKLE);
    return FAMUP_OK;
}

int family_loss_daily(void)
{
    int i, lost = 0;
    for (i = 0; i < fam_n_; ) {                 /* F6: a resident who died or left the island */
        if (fam_[i].id < DOOMO_MAX_RESIDENTS && family_resident_gone(fam_[i].id)) { lost++; continue; }
        i++;
    }
    if (neglect_grace_) {                       /* the day a save was loaded */
        neglect_grace_ = 0;
        for (i = 0; i < fam_n_; i++) fam_[i].spare = 0;
        return lost;
    }
    for (i = 0; i < fam_n_; ) {
        FamilyMember *m = &fam_[i];
        int lvl, cap;
        if (!is_pool(m->id)) { m->spare = 0; i++; continue; }   /* residents: the sim's */
        /* neglect: the count rises a day at a time unless someone cared */
        lvl = (int)((m->flags & FAMILY_FL_NEGLECT) >> FAMILY_NEGLECT_SHIFT);
        cap = is_minor_member_(m) ? FAMILY_NEGLECT_WARN + 2 : FAMILY_NEGLECT_LOSS;
        if (m->spare) lvl = 0;
        /* A dispatched helper is not available for at-home care. */
        else if (lvl < cap && !(away_on_ && m->id == away_id_)) lvl++;
        m->spare = 0;
        m->flags = (uint8_t)((m->flags & ~FAMILY_FL_NEGLECT) | ((unsigned)lvl << FAMILY_NEGLECT_SHIFT));
        if (loss_on_ && lvl >= FAMILY_NEGLECT_LOSS) {
            lost += family_lose(m->id, FAMLOSS_NEGLECT);   /* removes the slot: do not advance */
            continue;
        }
        if (loss_on_ && lvl == FAMILY_NEGLECT_WARN) {
            char msg[64];
            doomo_snprintf(msg, sizeof(msg), STR_ICON_HEART " %s needs you! Go and care for them.",
                           member_name_(m->id));
            ui_toast(msg);
        }
        /* F5: a pet that has lived FAMILY_PET_OLD_DAYS here is old; the low age bits then count the old days */
        if (m->role == FAMROLE_PET && family_pet_old(m->id)) {
            int p = (int)(m->flags & FAMILY_FL_AGE) + 1;
            if (p == 1) pet_old_note_(m->id);
            if (loss_on_ && p >= FAMILY_PET_OLD_PASS) {
                lost += family_lose(m->id, FAMLOSS_AGE);
                continue;
            }
            if (loss_on_ && p == FAMILY_PET_OLD_PASS - 4) pet_slow_note_(m->id);
            if (!loss_on_ && p > FAMILY_PET_OLD_PASS - 5) p = FAMILY_PET_OLD_PASS - 5;   /* a warning day always comes first */
            m->flags = (uint8_t)((m->flags & ~FAMILY_FL_AGE) | (unsigned)p);
        }
        /* old age: a pool ELDER (not a pet) spends FAMILY_ELDER_DAYS here */
        if (loss_on_ && m->role != FAMROLE_PET && m->stage == LIFE_ELDER) {
            int p = (int)(m->flags & FAMILY_FL_AGE) + 1;
            if (p >= FAMILY_ELDER_DAYS) {
                lost += family_lose(m->id, FAMLOSS_AGE);
                continue;
            }
            m->flags = (uint8_t)((m->flags & ~FAMILY_FL_AGE) | (unsigned)p);
        }
        i++;
    }
    return lost;
}

/* ---- F7/F8: bond and mood -------------------------------------------------------- */
int family_bond(int id) { int i = find_slot(id); return i < 0 ? 0 : bond_[i] & 15; }
int family_mood(int id) { int i = find_slot(id); return i < 0 ? 0 : bond_[i] >> 4; }

void family_bond_add(int id, int delta)
{
    int i = find_slot(id), b;
    if (i < 0) return;
    b = (bond_[i] & 15) + delta;
    b = b < 0 ? 0 : b > FAMILY_BOND_MAX ? FAMILY_BOND_MAX : b;
    bond_[i] = (uint8_t)((bond_[i] & 0xF0u) | (unsigned)b);
}

const char *family_bond_line(int id)
{
    int b = family_bond(id);
    if (!family_find(id) || id == playas_avatar()) return NULL;
    if (b >= 10) return "Close to you";
    if (b <= 1) return "Wants more time with you";
    return NULL;
}

/* F8: closest housemate. Real residents use their saved pair relationship;
 * the compact pool-only fallback still uses bonds (both 8+). Mixed pairs
 * have no stored pairwise bond, so do not invent one. Lower slot wins ties.
 * No new state, allocation or RNG. The current avatar is not a candidate. */
int family_close_id(int id)
{
    int i = find_slot(id), j, best = -1, score = 0, pool;
    if (i < 0 || id == playas_avatar()) return -1;
    pool = is_pool(id);
    if (pool ? (bond_[i] & 15) < 8 : !res_lives_(town_res(id))) return -1;
    for (j = 0; j < fam_n_; j++) {
        int s, other = fam_[j].id;
        if (j == i || other == playas_avatar() || is_pool(other) != pool) continue;
        if (pool) {
            if ((bond_[j] & 15) < 8) continue;
            s = (bond_[i] & 15) + (bond_[j] & 15);
        } else {
            if (!res_lives_(town_res(other))) continue;
            s = rel_value(id, other);
            if (s < 25) continue;
        }
        if (s > score) { score = s; best = other; }
    }
    return best;
}

const char *family_close_line(int id)
{
    static char line[DOOMO_NAME_LEN + 12];
    int o = family_close_id(id);
    if (o < 0) return NULL;
    doomo_snprintf(line, sizeof(line), "Close to %s", member_name_(o));
    return line;
}

uint32_t family_bond_save_size(void)
{
    int i;
    for (i = 0; i < fam_n_; i++) if (bond_[i] != BOND_DEFAULT) return (uint32_t)fam_n_;
    return 0;
}

uint32_t family_bond_save(uint8_t *dst, uint32_t cap)
{
    uint32_t n = family_bond_save_size();
    if (!n || cap < n) return 0;
    memcpy(dst, bond_, n);
    return n;
}

int family_bond_load(const uint8_t *src, uint32_t len)
{
    if (len != (uint32_t)fam_n_ || len == 0) return 0;     /* the family section comes first */
    memcpy(bond_, src, len);
    return 1;
}

void family_bond_clear(void) { memset(bond_, BOND_DEFAULT, sizeof(bond_)); }

/* A day nobody cared for a pool member wears the bond down a little. */
static void bond_daily_(void)
{
    int i;
    if (will_ == FAMILY_WILL_OFF) return;
    for (i = 0; i < fam_n_; i++) {
        if (!is_pool(fam_[i].id) || fam_[i].spare || fam_[i].id == playas_avatar() ||
            (away_on_ && fam_[i].id == away_id_)) continue;
        if ((bond_[i] & 15u) > 0 && sim_chance(25)) bond_[i]--;
    }
}

/* ---- grief (derived from the memorials: nothing saved) ---------------------- */
int family_grief_days_left(void)
{
    int n;
    for (n = 0; n < mem_n_; n++) {                 /* newest first */
        const FamilyMemorial *e = family_memorial(n);
        int days;
        if (!e || e->cause == FAMLOSS_GONE || family_memorial_role(n) != FAMROLE_PARTNER) continue;
        days = (int)doomo_town.day - (int)e->day;
        if (days < 0) days = 0;
        return days < FAMILY_GRIEF_DAYS ? FAMILY_GRIEF_DAYS - days : 0;   /* the newest one decides */
    }
    return 0;
}

int family_grief_damage_pct(void)
{
    int left = family_grief_days_left();
    return left ? 50 + 50 * (FAMILY_GRIEF_DAYS - left) / FAMILY_GRIEF_DAYS : 100;
}

int family_grief_hurt_pct(void)
{
    return 100 + (100 - family_grief_damage_pct()) / 2;
}

/* ---- F10: disasters ----------------------------------------------------------- */
static const char *const dis_warn_[FAMDIS_COUNT] = { "",
    "An illness is going around. %s looks unwell!", "A demon night is coming. %s is in danger!",
    "A storm is rolling in. %s is scared!", "Smoke! %s is near a fire!", "The power is out. %s is in the dark!" };

int family_disaster_pending(void) { return dis_kind_; }
int family_disaster_target(void) { return dis_kind_ ? (int)dis_id_ : -1; }

int family_disaster_start(int kind, int id)
{
    char msg[NEWS_LEN];
    if (dis_kind_ || kind <= FAMDIS_NONE || kind >= FAMDIS_COUNT || find_slot(id) < 0) return 0;
    dis_kind_ = (uint8_t)kind;
    dis_story_ = 0;
    dis_id_ = (uint16_t)id;
    doomo_snprintf(msg, sizeof(msg), dis_warn_[kind], member_name_(id));
    ui_toast(msg);
    sim_news_push(msg);
    return 1;
}

int family_story_danger(int kind, int id)
{
    if (id == playas_avatar() || !family_disaster_start(kind, id)) return 0;
    dis_story_ = 1;
    return 1;
}

int family_disaster_rescue(int id)
{
    char msg[NEWS_LEN];
    if (!dis_kind_ || dis_id_ != id) return 0;
    dis_kind_ = 0;
    dis_story_ = 0;
    doomo_snprintf(msg, sizeof(msg), "%s was rescued!", member_name_(id));
    sim_news_push(msg);
    return 1;
}

int family_disaster_is_story(void) { return dis_kind_ && dis_story_; }

int family_disaster_daily(void)
{
    int i, lost = 0;
    if (!loss_on_ && !(dis_kind_ && dis_story_)) { dis_kind_ = 0; return 0; }
    if (dis_kind_) {
        int kind = dis_kind_, id = dis_id_, story = dis_story_;
        char msg[NEWS_LEN];
        dis_kind_ = 0;
        dis_story_ = 0;
        i = find_slot(id);
        if (i < 0) return 0;
        if (!loss_on_) {                               /* a story danger with Loss off: a rescue */
            doomo_snprintf(msg, sizeof(msg), "%s was rescued in time!", member_name_(id));
            sim_news_push(msg);
            return 0;
        }
        if (fam_[i].spare) {                           /* cared for in time */
            doomo_snprintf(msg, sizeof(msg), "%s is safe. Good thing you were there!", member_name_(id));
            sim_news_push(msg);
            return 0;
        }
        if (kind == FAMDIS_ILLNESS || kind == FAMDIS_DEMON) {
            /* a story beat is written by hand: no dice, and a minor always pulls through */
            int lethal = story ? !is_minor_member_(&fam_[i]) : (!is_minor_member_(&fam_[i]) || sim_chance(33));
            if (lethal) {
                lost += family_lose(id, kind == FAMDIS_DEMON ? FAMLOSS_DEMON : FAMLOSS_ILLNESS);
                return lost;
            }
            doomo_snprintf(msg, sizeof(msg), "%s pulled through. Phew!", member_name_(id));
        } else {
            doomo_snprintf(msg, sizeof(msg), "%s got through it, but is shaken.", member_name_(id));
        }
        if ((bond_[i] >> 4) >= 3) bond_[i] = (uint8_t)(bond_[i] - 0x30u);   /* mood drops */
        sim_news_push(msg);
        return 0;
    }
    if (fam_n_ && sim_chance(4)) {
        int cands[FAMILY_MAX], nc = 0, avatar = playas_avatar(), away = family_away_id();
        for (i = 0; i < fam_n_; i++) {
            int id = fam_[i].id;
            if (id == avatar || id == away) continue;
            if (!is_pool(id)) {
                const DoomoResident *r = town_res(id);
                if (!res_lives_(r) || (r->flags & RF_TRAVELER)) continue;
            }
            cands[nc++] = i;
        }
        if (nc) family_disaster_start(FAMDIS_ILLNESS + sim_rand(FAMDIS_COUNT - 1), fam_[cands[sim_rand(nc)]].id);
    }
    return 0;
}

/* ---- F8: bond-gated events ---------------------------------------------------- */
static void mood_add_(int i, int d)
{
    int m = (bond_[i] >> 4) + d;
    m = m < 0 ? 0 : m > 15 ? 15 : m;
    bond_[i] = (uint8_t)((bond_[i] & 15u) | ((unsigned)m << 4));
}

/* LS3: the life event engine nudges moods and reads names through these. */
void family_mood_add(int id, int delta)
{
    int i = find_slot(id);
    if (i >= 0) mood_add_(i, delta);
}

const char *family_name(int id) { return member_name_(id); }

static void news2_(const char *fmt, int a, int b)
{
    char msg[NEWS_LEN], n1[DOOMO_NAME_LEN + 1], n2[DOOMO_NAME_LEN + 1];
    memcpy(n1, member_name_(a), DOOMO_NAME_LEN); n1[DOOMO_NAME_LEN] = 0;
    memcpy(n2, member_name_(b), DOOMO_NAME_LEN); n2[DOOMO_NAME_LEN] = 0;
    doomo_snprintf(msg, sizeof(msg), fmt, n1, n2);
    sim_news_push(msg);
}

/* Only existing non-pet members may participate in a social event.
 * A helping trip or ordinary travel postpones an in-person interaction. */
static int event_valid_(int i)
{
    if (i < 0 || i >= fam_n_ || fam_[i].role == FAMROLE_PET) return 0;
    return is_pool(fam_[i].id) || res_lives_(town_res(fam_[i].id));
}

static int event_present_(int i)
{
    int id;
    if (!event_valid_(i)) return 0;
    id = fam_[i].id;
    if (away_on_ && away_id_ == id) return 0;
    return is_pool(id) || !(town_res(id)->flags & RF_TRAVELER);
}

int family_squabble_pending(void) { return sq_on_; }

int family_squabble_start(int a, int b)
{
    int i = find_slot(a), j = find_slot(b);
    if (sq_on_ || a == b || !event_present_(i) || !event_present_(j)) return 0;
    sq_on_ = 1; sq_a_ = (uint16_t)a; sq_b_ = (uint16_t)b;
    mood_add_(i, -3); mood_add_(j, -3);
    if (will_ != FAMILY_WILL_SUBCONSCIOUS) news2_("%s and %s had a little squabble.", a, b);
    return 1;
}

/* A compact housemate has a mood record but no full needs or edge
 * record. Apply real social care only to full town residents. */
static void event_social_(int id, int amount)
{
    if (!is_pool(id)) {
        sim_stat_add(town_res(id), STAT_SOCIAL, amount);
        sim_mood_of(id);
    }
}

/* Close housemates sometimes spend the existing pair-event opportunity
 * together instead of arguing. Town residents use their actual saved
 * relationship. Compact pool members only gain mood (no invented edge);
 * a town resident still gets real social care from a compact housemate.
 * No extra random draw or saved field is needed. */
static int family_friendly_pair_(int a, int b)
{
    int ia = fam_[a].id, ib = fam_[b].id;
    /* A created relative and a town resident can also get along.
     * Use household bonds for eligibility; never invent a town
     * relationship for a compact identity. */
    if (is_pool(ia) || is_pool(ib)) {
        if ((bond_[a] & 15u) < 8 || (bond_[b] & 15u) < 8) return 0;
    } else {
        if (rel_value(ia, ib) < 40) return 0;
        rel_adjust(ia, ib, 1);
    }
    event_social_(ia, 3);
    event_social_(ib, 3);
    mood_add_(a, 2);
    mood_add_(b, 2);
    if (will_ != FAMILY_WILL_SUBCONSCIOUS)
        news2_("%s and %s enjoyed time together.", ia, ib);
    return 1;
}

int family_events_daily(void)
{
    static const uint8_t pct[5] = { 0, 5, 10, 16, 20 };
    int i, shown = 0;
    if (will_ == FAMILY_WILL_OFF) { sq_on_ = 0; return 0; }
    if (sq_on_) {                                           /* the day after: make up */
        int a = find_slot(sq_a_), b = find_slot(sq_b_);
        if (!event_valid_(a) || !event_valid_(b)) { sq_on_ = 0; return 0; }
        if (!event_present_(a) || !event_present_(b)) return 0; /* reunite before making up */
        sq_on_ = 0;
        {
            mood_add_(a, 5); mood_add_(b, 5);
            /* Reuniting is an actual social interaction, not merely
             * a headline. No relationship edge or consumable is created. */
            event_social_(sq_a_, 2); event_social_(sq_b_, 2);
            if (will_ != FAMILY_WILL_SUBCONSCIOUS) news2_("%s and %s made up. Hugs all round!", sq_a_, sq_b_);
            shown++;
        }
        return shown;
    }
    if (fam_n_ >= 1 && sim_chance(pct[will_])) {            /* a confidence from someone close */
        int cands[FAMILY_MAX], nc = 0;
        for (i = 0; i < fam_n_; i++)
            if (fam_[i].id != playas_avatar() && event_present_(i) && (bond_[i] & 15u) >= 10) cands[nc++] = i;
        if (nc) {
            i = cands[sim_rand(nc)];
            mood_add_(i, 3);
            if (will_ != FAMILY_WILL_SUBCONSCIOUS) {
                char msg[NEWS_LEN];
                doomo_snprintf(msg, sizeof(msg), "%s has a secret to tell you. They trust you!", member_name_(fam_[i].id));
                sim_news_push(msg);
            }
            return 1;
        }
    }
    if (fam_n_ >= 2 && sim_chance(pct[will_] / 2)) {        /* two housemates spend time together or squabble */
        int cands[FAMILY_MAX], nc = 0;
        for (i = 0; i < fam_n_; i++)
            if (fam_[i].id != playas_avatar() && event_present_(i)) cands[nc++] = i;
        if (nc >= 2) {
            int x = sim_rand(nc), y = sim_rand(nc - 1);
            if (y >= x) y++;
            if (family_friendly_pair_(cands[x], cands[y]) ||
                family_squabble_start(fam_[cands[x]].id, fam_[cands[y]].id)) shown++;
        }
    }
    return shown;
}

/* ---- F9: household helpers ------------------------------------------------------- */
/* One eligibility rule for candidate counts, picks, execution and returns. */
static int helper_ready_(int i)
{
    int id;
    const DoomoResident *r;
    if (i < 0 || i >= fam_n_ || fam_[i].role == FAMROLE_PET || (bond_[i] & 15u) < 5) return 0;
    id = fam_[i].id;
    if (id == playas_avatar() || (away_on_ && id == away_id_)) return 0;
    if (is_pool(id)) return 1;
    r = town_res(id);
    return res_lives_(r) && !(r->flags & RF_TRAVELER);
}

int family_help_do(int id)
{
    int i = find_slot(id), kind, stage;
    char msg[NEWS_LEN];
    if (!helper_ready_(i)) return 0;
    stage = stage_of(id, fam_[i].stage);
    if (stage == LIFE_BABY || stage == LIFE_TODDLER) {
        doomo_snprintf(msg, sizeof(msg), "%s gave you a big smile today.", member_name_(id));
        kind = 3;
    } else if (stage == LIFE_CHILD) {
        static const uint8_t gifts[3] = { ITEM_CUPCAKE, ITEM_FLOWERS, ITEM_PLUSHIE };
        inv_add(gifts[sim_rand(3)], 1);
        doomo_snprintf(msg, sizeof(msg), "%s left a little gift in your bag!", member_name_(id));
        kind = 2;
    } else {
        int h = 20 + sim_rand(41);
        doomo_town.money += (uint32_t)h;
        doomo_snprintf(msg, sizeof(msg), "%s helped out and brought home H$%d.", member_name_(id), h);
        kind = 1;
    }
    if (will_ != FAMILY_WILL_SUBCONSCIOUS) sim_news_push(msg);
    return kind;
}

/* F9 "away helping": an adult, elder or teen with bond 5+ spends a day away and comes home the next
 * town day with something: H$ (two days in three) or a small find. Children and babies never leave
 * (they give their gift or smile at once). A saved trip resumes on load. */
int family_away_id(void) { return away_on_ ? (int)away_id_ : -1; }
uint16_t family_away_stamp(void) { return away_on_ ? away_stamp_ : 0; }

static int away_can_(const FamilyMember *m)
{
    int stage = stage_of(m->id, m->stage);
    return m->role != FAMROLE_PET && m->id != playas_avatar() &&
           (stage == LIFE_ADULT || stage == LIFE_ELDER || stage == LIFE_TEEN);
}

/* Keep a warned member home for care. A trip already underway can still return. */
static int away_can_depart_(const FamilyMember *m)
{
    return m->id != family_disaster_target() && away_can_(m);
}

int family_away_ready(int id)
{
    int i = find_slot(id);
    return !away_on_ && helper_ready_(i) && away_can_depart_(&fam_[i]);
}

int family_away_start(int id)
{
    char msg[NEWS_LEN];
    if (!family_away_ready(id)) return 0;
    away_on_ = 1;
    away_id_ = (uint16_t)id;
    away_stamp_ = fresh_stamp_();
    if (will_ != FAMILY_WILL_SUBCONSCIOUS) {
        doomo_snprintf(msg, sizeof(msg), "%s headed out to lend a hand today.", member_name_(id));
        sim_news_push(msg);
    }
    return 1;
}

int family_away_cancel(int id)
{
    if (!away_on_ || away_id_ != id) return 0;
    away_on_ = 0;
    return 1;
}

int family_away_return(void)
{
    static const uint8_t finds[5] = { ITEM_SCRAP, ITEM_GEARS, ITEM_GLITTER, ITEM_FLOWERS, ITEM_BLOOD_ORANGE };
    int id = (int)away_id_, i, find;
    char msg[NEWS_LEN];
    if (!away_on_) return 0;
    away_on_ = 0;
    i = find_slot(id);
    if (!helper_ready_(i) || !away_can_(&fam_[i])) return 0;  /* no longer eligible */
    find = sim_rand(3) == 0;
    if (!find) return family_help_do(id) != 0;
    inv_add(finds[sim_rand(5)], 1);
    doomo_snprintf(msg, sizeof(msg), "%s is back and found something for you!", member_name_(id));
    if (will_ != FAMILY_WILL_SUBCONSCIOUS) sim_news_push(msg);
    return 1;
}

int family_helper_count(int away)
{
    int i, n = 0;
    for (i = 0; i < fam_n_; i++)
        if (helper_ready_(i) && (!away || away_can_depart_(&fam_[i]))) n++;
    return n;
}

int family_helper_pick(int away)
{
    int cands[FAMILY_MAX], nc = 0, i;
    for (i = 0; i < fam_n_; i++)
        if (helper_ready_(i) && (!away || away_can_depart_(&fam_[i]))) cands[nc++] = i;
    return nc ? (int)fam_[cands[sim_rand(nc)]].id : -1;
}

int family_help_call(int id)
{
    int i = find_slot(id);
    if (!helper_ready_(i)) return 0;
    if (!away_on_ && away_can_depart_(&fam_[i])) return family_away_start(id);
    return family_help_do(id) != 0;
}

int family_help_daily(void)
{
    static const uint8_t pct[5] = { 0, 3, 6, 10, 14 };
    int cands[FAMILY_MAX], nc = 0, i;
    if (will_ == FAMILY_WILL_OFF || !fam_n_) { away_on_ = 0; return 0; }
    /* a bonus once the story is cleared; free play has no story to wait for */
    if (doomo_town.mode == TOWN_STORY && story_chapter() != STORY_CH_DONE) { away_on_ = 0; return 0; }
    if (away_on_) return family_away_return();            /* home again: that is today's help */
    for (i = 0; i < fam_n_; i++)
        if (helper_ready_(i)) cands[nc++] = i;
    if (!nc || !sim_chance(pct[will_])) return 0;  /* no possible helper: no RNG draw */
    i = cands[sim_rand(nc)];
    if (away_can_depart_(&fam_[i])) { family_away_start(fam_[i].id); return 0; }   /* they come back tomorrow */
    return family_help_do(fam_[i].id) != 0;
}

/* ---- F7: free will -------------------------------------------------------------- */
int family_freewill_level(void) { return will_; }

void family_freewill_set(int level)
{
    will_ = (uint8_t)(level < 0 ? 0 : level > FAMILY_WILL_SUBCONSCIOUS ? FAMILY_WILL_SUBCONSCIOUS : level);
}

/* Daily household care uses the actual available participants. Corruption is
 * not a need (zero is good), and ordinary care never spends food or medicine
 * from the player's inventory. */
static int care_present_(const FamilyMember *m)
{
    const DoomoResident *r;
    if (m->id == family_away_id() || m->id == playas_avatar()) return 0;
    if (is_pool(m->id)) return 1;
    r = town_res(m->id);
    return res_lives_(r) && !(r->flags & RF_TRAVELER);
}

static int care_need_(const FamilyMember *m, int *value)
{
    static const uint8_t needs[] = { STAT_HYGIENE, STAT_ENERGY, STAT_SANITY, STAT_HAPPY, STAT_SOCIAL };
    const DoomoResident *r;
    int i, need = -1, best = 100;
    if (!care_present_(m)) return -1;
    if (is_pool(m->id)) {
        if (m->spare) return -1;
        *value = 100 - 15 * neglect_of_(m);
        return STAT_COUNT;                  /* pool members have a compact care record */
    }
    r = town_res(m->id);
    for (i = 0; i < (int)DOOMO_COUNTOF(needs); i++) {
        int s = needs[i];
        if (r->status == RES_GHOST && s == STAT_HYGIENE) continue;
        if (r->stat[s] < best) { best = r->stat[s]; need = s; }
    }
    *value = best;
    return need;
}

static int can_care_(const FamilyMember *m)
{
    const DoomoResident *r;
    int stage;
    if (!care_present_(m) || m->role == FAMROLE_PET || m->id == playas_avatar()) return 0;
    stage = stage_of(m->id, m->stage);
    if (stage != LIFE_ADULT && stage != LIFE_ELDER && stage != LIFE_TEEN) return 0;
    if (is_pool(m->id)) return 1;
    r = town_res(m->id);
    return r->status == RES_ALIVE && r->stat[STAT_HEALTH] >= 25 && r->stat[STAT_ENERGY] >= 15;
}

static const char *care_apply_(int who, int to, int need)
{
    FamilyMember *m = &fam_[to];
    const char *fmt = "%s looked after %s today.";
    if (!is_pool(m->id)) {
        DoomoResident *r = town_res(m->id);
        int delta = 10;
        switch (need) {
        case STAT_HYGIENE: delta = 15; fmt = "%s helped %s freshen up."; break;
        case STAT_ENERGY: delta = 12; fmt = "%s helped %s rest."; break;
        case STAT_SANITY: fmt = "%s reassured %s today."; break;
        case STAT_HAPPY: fmt = "%s cheered up %s today."; break;
        case STAT_SOCIAL: fmt = "%s kept %s company."; break;
        }
        sim_stat_add(r, need, delta);
        sim_mood_of(m->id);
        /* Credit the real caregiver, never the currently controlled avatar. */
        if (!is_pool(fam_[who].id)) rel_adjust(fam_[who].id, m->id, 1);
    }
    m->spare = 1;
    m->flags = (uint8_t)(m->flags & ~FAMILY_FL_NEGLECT);
    mood_add_(to, 1);
    return fmt;
}

int family_freewill_daily(void)
{
    static const uint8_t pct[5] = { 0, 25, 50, 80, 100 };
    uint32_t tended = 0;
    int lvl = will_, acts, done = 0, a;
    bond_daily_();
    if (lvl == FAMILY_WILL_OFF || fam_n_ < 2) return 0;
    acts = lvl >= FAMILY_WILL_HIGH ? 2 : 1;
    for (a = 0; a < acts; a++) {
        int cands[FAMILY_MAX], nc = 0, i, who, to = -1, worst = 101, need = -1;
        int best_dependent = 0;
        const char *fmt;
        if (!sim_chance(pct[lvl])) continue;
        for (i = 0; i < fam_n_; i++) if (can_care_(&fam_[i])) cands[nc++] = i;
        if (!nc) continue;
        /* A teen or adult may need help themselves. Only exclude the
         * sole caregiver up front. Keep one random draw for a group,
         * even when nobody needs care or only one helper remains. */
        int roll = nc > 1 ? sim_rand(65536) : 0;
        for (i = 0; i < fam_n_; i++) {
            int w, k, dependent;
            if ((nc == 1 && i == cands[0]) || (tended & (1u << i))) continue;
            k = care_need_(&fam_[i], &w);
            if (k < 0) continue;
            /* Town ages can change before the daily household roster sync.
             * Use the same live stage as caregiver eligibility. */
            dependent = fam_[i].role == FAMROLE_PET ||
                        LIFE_IS_MINOR(stage_of(fam_[i].id, fam_[i].stage));
            if (w < worst || (w == worst && dependent && !best_dependent)) {
                worst = w; to = i; need = k; best_dependent = dependent;
            }
        }
        if (to < 0) continue;
        for (i = 0; i < nc; i++) {
            if (cands[i] == to) { cands[i] = cands[--nc]; break; }
        }
        who = cands[(roll * nc) >> 16];
        fmt = care_apply_(who, to, need);
        tended |= 1u << to;
        done++;
        if (lvl != FAMILY_WILL_SUBCONSCIOUS) {
            char msg[NEWS_LEN];
            char n1[DOOMO_NAME_LEN + 1], n2[DOOMO_NAME_LEN + 1];
            memcpy(n1, member_name_(fam_[who].id), DOOMO_NAME_LEN); n1[DOOMO_NAME_LEN] = 0;
            memcpy(n2, member_name_(fam_[to].id), DOOMO_NAME_LEN); n2[DOOMO_NAME_LEN] = 0;
            doomo_snprintf(msg, sizeof(msg), fmt, n1, n2);
            sim_news_push(msg);
        }
    }
    return done;
}

int family_memorial_count(void) { return mem_n_; }
const FamilyMemorial *family_memorial(int n)
{
    return (n >= 0 && n < mem_n_) ? &mem_[mem_n_ - 1 - n] : NULL;
}
uint32_t family_memorial_stamp(int n)
{
    return n >= 0 && n < mem_n_ ? mem_serial_ - (uint32_t)n : 0;
}
int family_memorial_index(uint32_t stamp)
{
    if (!stamp || stamp > mem_serial_ || mem_serial_ - stamp >= mem_n_) return -1;
    return (int)(mem_serial_ - stamp);
}
int family_memorial_stage(int n) { const FamilyMemorial *e = family_memorial(n); return e ? (e->bits & 7) : -1; }
int family_memorial_role(int n)  { const FamilyMemorial *e = family_memorial(n); return e ? ((e->bits >> 3) & 7) : -1; }

/* F6: flowers left at a memorial (0..FAMILY_MEM_FLOWERS_MAX), kept in the record's first spare byte. */
int family_memorial_flowers(int n)
{
    const FamilyMemorial *e = family_memorial(n);
    return e ? DOOMO_MIN(e->spare[0], FAMILY_MEM_FLOWERS_MAX) : 0;
}

int family_memorial_leave_flowers(int n)
{
    const FamilyMemorial *e = family_memorial(n);
    int idx = mem_n_ - 1 - n;
    if (!e || idx < 0 || idx >= mem_n_ || mem_[idx].spare[0] >= FAMILY_MEM_FLOWERS_MAX) return 0;
    mem_[idx].spare[0]++;
    return 1;
}

int family_memorial_name(int n, char *out)
{
    const FamilyMemorial *e = family_memorial(n);
    DoomoResident r;
    if (!e || !out) return 0;
    memset(out, 0, DOOMO_NAME_LEN);
    if (e->id < DOOMO_MAX_RESIDENTS) {
        memcpy(out, town_res(e->id)->name, DOOMO_NAME_LEN);
        return out[0] != 0;
    }
    if (!(e->bits & FAMILY_MEM_DEFNAME)) return 0;
    resident_generate(&r, default_seed(e->id));
    resident_sanitize(&r);
    memcpy(out, r.name, DOOMO_NAME_LEN);
    return out[0] != 0;
}

/* LOSS section: [count u8][reserved u8], then per memorial, oldest first,
 * [id u16][day u16][cause u8][bits u8][0][0] */
uint32_t family_loss_save_size(void) { return mem_n_ ? 2u + 8u * mem_n_ : 0u; }

uint32_t family_loss_save(uint8_t *dst, uint32_t cap)
{
    uint32_t o = 2;
    int i;
    if (!mem_n_ || cap < family_loss_save_size()) return 0;
    dst[0] = mem_n_;
    dst[1] = 0;
    for (i = 0; i < mem_n_; i++, o += 8) {
        dst[o] = (uint8_t)mem_[i].id;
        dst[o + 1] = (uint8_t)(mem_[i].id >> 8);
        dst[o + 2] = (uint8_t)mem_[i].day;
        dst[o + 3] = (uint8_t)(mem_[i].day >> 8);
        dst[o + 4] = mem_[i].cause;
        dst[o + 5] = mem_[i].bits;
        dst[o + 6] = mem_[i].spare[0];      /* flowers left (0..3) */
        dst[o + 7] = 0;
    }
    return o;
}

int family_loss_load(const uint8_t *src, uint32_t len)
{
    FamilyMemorial tmp[FAMILY_MEMORIAL_MAX];
    int n, i;
    if (len < 2) return 0;
    n = src[0];
    if (n < 1 || n > FAMILY_MEMORIAL_MAX || len != 2u + 8u * (uint32_t)n) return 0;
    for (i = 0; i < n; i++) {
        const uint8_t *p = src + 2 + 8 * i;
        memset(&tmp[i], 0, sizeof(tmp[i]));
        tmp[i].id = (uint16_t)(p[0] | (p[1] << 8));
        tmp[i].day = (uint16_t)(p[2] | (p[3] << 8));
        tmp[i].cause = p[4];
        tmp[i].bits = p[5];
        tmp[i].spare[0] = (uint8_t)DOOMO_MIN(p[6], FAMILY_MEM_FLOWERS_MAX);
        if (!family_id_ok(tmp[i].id) || tmp[i].cause < FAMLOSS_AGE || tmp[i].cause >= FAMLOSS_COUNT) return 0;
        if ((tmp[i].bits & 7) >= LIFE_COUNT || ((tmp[i].bits >> 3) & 7) >= FAMROLE_COUNT) return 0;
    }
    memset(mem_, 0, sizeof(mem_));
    memcpy(mem_, tmp, (size_t)n * sizeof(tmp[0]));
    mem_n_ = (uint8_t)n;
    /* The records may be byte-identical, but this is a new load. */
    memorial_advance_(FAMILY_MEMORIAL_MAX + 1u);
    return 1;
}

void family_loss_clear(void)
{
    memset(mem_, 0, sizeof(mem_));
    mem_n_ = 0;
}

typedef char family_loss_fits_[(LIFE_SEC_HDR + FAMILY_LOSS_SZ_WORST <= LIFE_SZ_F6_LOSS) ? 1 : -1];
typedef char family_mem_8b_[(sizeof(FamilyMemorial) == 8) ? 1 : -1];
