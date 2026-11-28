/* save_ext.h - optional extension chunks appended to save files
 * (owner: foundation; registry pattern like activities/unlocks).
 *
 * Modules that need to persist extra data (e.g. the Music Studio's song
 * book) register a DoomoSaveExt. save.c writes every registered chunk after
 * the core town data as [tag u32][version u16][len u32][bytes], inside the
 * same compression + CRC. On load, known tags are handed to read(); unknown
 * tags are skipped (forward compatible); registered chunks that are missing
 * from an old save get reset(). Chunks count toward the slot size limits.
 */
#ifndef DOOMO_SAVE_EXT_H
#define DOOMO_SAVE_EXT_H

#include "types.h"

#define SAVE_EXT_TAG(a, b, c, d) \
    ((uint32_t)(a) | ((uint32_t)(b) << 8) | ((uint32_t)(c) << 16) | ((uint32_t)(d) << 24))

typedef struct DoomoSaveExt {
    uint32_t tag;                                   /* SAVE_EXT_TAG('S','O','N','G') */
    uint16_t version;
    uint32_t (*size)(void);                         /* exact bytes write() emits */
    uint32_t (*write)(uint8_t *dst, uint32_t cap);  /* returns bytes written */
    int      (*read)(const uint8_t *src, uint32_t len, uint16_t version); /* 1 ok */
    void     (*reset)(void);                        /* defaults (new town / missing) */
    /* (S0, SPEC R14) the chunk's worst-case size() in bytes, for budgets and
     * the joint worst-case test (save_budget.h); 0 = not declared (size()
     * is then its own bound). Never above DOOMO_SAVE_EXT_MAX. */
    uint32_t max_size;
} DoomoSaveExt;

/* Registry: weak NULL defaults in save_ext.c; modules define strong ones. */
extern const DoomoSaveExt *const doomo_save_ext_studio;
extern const DoomoSaveExt *const doomo_save_ext_extra;
/* (freeplay, additive) the free play island's own chunk 'FPLY' (island
 * name, rent day, graveyard flowers; core/src/fp_common.c) */
extern const DoomoSaveExt *const doomo_save_ext_freeplay;
/* (fishcook, additive) Fishdex records, the cooler, recipe grades, today's
 * customers: chunk 'FISH' (core/src/fishcook.c) */
extern const DoomoSaveExt *const doomo_save_ext_fishcook;
/* (foundation) a slot for core/tests only - never define it in a module */
extern const DoomoSaveExt *const doomo_save_ext_test;
/* --- S0: story + house chunks (docs/design/story/SPEC.md R14) --- */
/* (H1) the dream house: chunk 'HOME' v2, worst case HOME_CHUNK_WORST
 * (3,432 B; home.h), core/src/home.c */
extern const DoomoSaveExt *const doomo_save_ext_home;
/* (S2) the story's second chunk 'STRY' v1, exactly 96 B (DoomoStry,
 * story.h), core/src/stry_save.c. Old saves have no STRY: its reset() runs
 * after the town body is decoded (save.c reads the chunks after the town
 * data and resets the missing ones last), so it can derive the episode
 * from doomo_town.story.quest (SPEC C19). */
extern const DoomoSaveExt *const doomo_save_ext_story2;
/* --- end S0 --- */
/* --- K0: the life sim / play-as / endings / settings / player profile
 * chunks (LIFESIM_PLAN R1 + section 6). Registered once here so no later
 * package edits this registry; each is a weak NULL in save_ext.c (no chunk
 * written, a save stream stays byte-identical) until its owner defines the
 * strong descriptor. Their worst cases are declared in save_budget.h
 * (SAVE_EXT_MAX_*), and a strong descriptor's max_size stays within them.
 * Later systems (a content pack's state, ...) add sections inside LIFE,
 * ENDS or PROF; the one exception is T0's 'TALK' below (its own reason). --- */
#define SAVE_EXT_TAG_LIFE SAVE_EXT_TAG('L', 'I', 'F', 'E')
#define SAVE_EXT_TAG_PLAY SAVE_EXT_TAG('P', 'L', 'A', 'Y')
#define SAVE_EXT_TAG_ENDS SAVE_EXT_TAG('E', 'N', 'D', 'S')
#define SAVE_EXT_TAG_OPT2 SAVE_EXT_TAG('O', 'P', 'T', '2')
#define SAVE_EXT_TAG_PROF SAVE_EXT_TAG('P', 'R', 'O', 'F')
/* (LS1) 'LIFE': news ring, life events, the family (core/src/life.c) */
extern const DoomoSaveExt *const doomo_save_ext_life;
/* (PA1) 'PLAY': the avatar and play-as state (core/src/playas.c) */
extern const DoomoSaveExt *const doomo_save_ext_playas;
/* (E1) 'ENDS': endings seen, routes (core/src/ending.c) */
extern const DoomoSaveExt *const doomo_save_ext_endings;
/* (U0) 'OPT2': the options with ids 64 and up (core/src/options_store.c) */
extern const DoomoSaveExt *const doomo_save_ext_opt2;
/* (MP0) 'PROF': the extra player profiles of a shared world save (the
 * guests who move in, Animal Crossing style; life_contract.h PROF_SZ_*),
 * core/src/profiles.c */
extern const DoomoSaveExt *const doomo_save_ext_profiles;
/* --- end K0 --- */
/* --- T0 (docs/TALK.md 6.8): 'TALK', the talk memory (the last topics,
 * compliments, promises and "refused today" per resident; T6 writes it,
 * core/src/talk_save.c). The one chunk after K0's twelve: the LIFE chunk's
 * spare bytes are used up (LIFE_SZ_SPARE: F7 / F8), and the talk memory is
 * a PS1 / Dreamcast / native feature the GBA never registers, so it is not
 * a section of a shared chunk. Weak NULL until T6; worst case
 * SAVE_EXT_MAX_TALK (save_budget.h). --- */
#define SAVE_EXT_TAG_TALK SAVE_EXT_TAG('T', 'A', 'L', 'K')
extern const DoomoSaveExt *const doomo_save_ext_talk;
/* --- end T0 --- */
/* --- LV0 (levels plan 8.5): 'BRCH', the records of the 24 newer Hell
 * Breach levels (4 B each) and the New Game+ "Arrears" arc state (48 B):
 * core/src/levels_rec.c. A 14th slot: no registered chunk has the room
 * (the PROG counters and unlock bits are full, LIFE's spare bytes are used
 * up), and a build without the levels module never registers it. Worst
 * case SAVE_EXT_MAX_BRCH (save_budget.h); empty until something is
 * recorded. --- */
#define SAVE_EXT_TAG_BRCH SAVE_EXT_TAG('B', 'R', 'C', 'H')
extern const DoomoSaveExt *const doomo_save_ext_breach;
/* --- end LV0 --- */
#define SAVE_EXT_TAG_TVIS SAVE_EXT_TAG('T', 'V', 'I', 'S')
extern const DoomoSaveExt *const doomo_save_ext_tvis;
#define SAVE_EXT_TAG_TEVT SAVE_EXT_TAG('T', 'E', 'V', 'T')
extern const DoomoSaveExt *const doomo_save_ext_tevt;
#define SAVE_EXT_TAG_TLNK SAVE_EXT_TAG('T', 'L', 'N', 'K')
extern const DoomoSaveExt *const doomo_save_ext_tlnk;
#if defined(DOOMO_PLATFORM_PS2)
#define SAVE_EXT_TAG_THST SAVE_EXT_TAG('T', 'H', 'S', 'T')
extern const DoomoSaveExt *const doomo_save_ext_thst;
#define SAVE_EXT_SLOTS 18
#else
#define SAVE_EXT_SLOTS 17
#endif
int save_ext_count(void);
const DoomoSaveExt *save_ext_at(int i);
void save_ext_reset_all(void);   /* called by town_new() */

#endif
