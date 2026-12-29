/* portrait.h - procedural pixel art for residents (owner: portrait).
 *
 * ART DIRECTION: premium, lively, vaguely furry plush critter-folk -
 * tamagotchi / Tomodachi Life charm at late-GBA quality. Huge heads, tiny
 * round plush bodies, fluffy fur tufts, expressive animal ears and tails,
 * little muzzles and button noses, paw hands, big glossy two-highlight
 * eyes, blush, soft 3-4 tone hue-shifted shading with coloured selective
 * outlines. Demonic parts (horns, wings, fangs) are drawn *adorable*. Only
 * POSSESSED / SOUL_LOST residents look properly creepy (hollow red eyes,
 * veins, drippy black tears, glitch + smoke aura, drained colour) - that
 * contrast is the whole joke. GHOST residents are pale translucent cyan
 * with a wispy tail; DEAD ones get X eyes.
 *
 * Every catalog option of every list visibly changes the result (the
 * portrait test checks it). Everything is drawn at runtime from the look:
 * integer-only, no allocation, bounded cost (a bust is ~5-9k shaded pixel
 * spans/visits, about 0.8M cycles on the GBA; the caches below hide it).
 * See docs/PORTRAIT.md.
 */
#ifndef DOOMO_PORTRAIT_H
#define DOOMO_PORTRAIT_H

#include "types.h"
#include "resident.h"
#include "look_fields.h"

#define PORTRAIT_W 48
#define PORTRAIT_H 56
#define BODYSPR_W  16    /* overworld chibi sprite */
#define BODYSPR_H  24

enum { EXPR_NEUTRAL, EXPR_HAPPY, EXPR_SAD, EXPR_ANGRY, EXPR_LOVE,
       EXPR_SHOCK, EXPR_SLEEPY, EXPR_SICK, EXPR_POSSESSED, EXPR_DEAD,
       EXPR_TALK, EXPR_COUNT };

/* Render a bust portrait (head + shoulders + accessories + aura) into
 * out[PORTRAIT_W*PORTRAIT_H]. `status` (RES_*) switches possessed/ghost
 * looks. `anim` is a tick counter for blinking / aura animation (blink,
 * breathing, ear twitch, tail wag, particles; EXPR_TALK flaps the mouth). */
void portrait_render(const DoomoLook *l, int status, int expr, int anim,
                     uint8_t *out);
/* Full-body chibi for the overworld/apartments: dir 0=down,1=left,2=right,
 * 3=up; frame 0..3 walk cycle. out[BODYSPR_W*BODYSPR_H]. */
void bodyspr_render(const DoomoLook *l, int status, int dir, int frame,
                    uint8_t *out);
/* Full-body large figure for the creator preview (whole outfit, tail,
 * wings): out[FIGURE_W*FIGURE_H]. */
#define FIGURE_W 48
#define FIGURE_H 80
void figure_render(const DoomoLook *l, int status, int expr, int anim,
                   uint8_t *out);

/* Cached DoomoImages for residents (keeps uid stable until the look,
 * status, expression or animation phase changes - i.e. until the pixels
 * change). Small LRU cache: 18 KB on PS1/DC, 27 KB on GBA/PS2, 36 KB native; shared by all four kinds
 * (portrait 7 blocks, figure 10, fighter 4, chibi 1 block of 384 bytes);
 * pointers stay valid until a later call evicts them. It holds at least 6
 * portraits, 12 fighters or 48 chibis at once. Draw an image immediately,
 * or use the body-batch API below when retaining a list of chibis.
 * The cached portrait / figure animate by themselves
 * (blink, breathing, ear twitch, tail wag, aura, mouth flaps) from
 * doomo_frame_count(), staggered per resident. A new look / expression /
 * status is drawn at once; a new animation phase is re-drawn in slices
 * (on the GBA one layer group, <= ~0.23M cycles, per tick, and a few ticks
 * ahead of time) while the last phase stays on screen, so animating
 * portraits never stall a frame. An empty slot gives a lavender "?"
 * silhouette. */
const DoomoImage *portrait_image(int resident_id, int expr);
/* Selected portrait, not for a grid: cache hit returns at once; otherwise
 * compose in 26 slices with a ~12-tick deadline, without another buffer. */
const DoomoImage *portrait_image_focused(int resident_id, int expr);
#if defined(DOOMO_PLATFORM_GBA)
/* Held roster navigation: matching ready bust or idle-only current job.
 * No foreground composition; focused requests can promote the job. */
const DoomoImage *portrait_image_scrolling(int resident_id, int expr);
#endif
const DoomoImage *bodyspr_image(int resident_id, int dir, int frame);
/* Deferred body lists: retain at least 48 distinct body images until end.
 * GBA/PS2 have 72 slots; native has 96 for wider reference viewports.
 * Begin before assembling a list and end only after the platform draws it.
 * A hidden portrait job may be discarded to preserve visible bodies. */
void bodyspr_batch_begin(void);
void bodyspr_batch_end(void);
#if defined(GBA_BODY_POSES)
/* Private GBA ROM-pose identity of this exact, complete cache allocation.
 * Zero means live/custom/foreign pixels and requires the ordinary mapper. */
unsigned bodyspr_pose_hint(const DoomoImage *img);
#endif
/* Request the controlled character before background residents. Its new
 * facing takes priority and completes within the body-job deadline. */
const DoomoImage *bodyspr_image_player(int resident_id, int dir, int frame);
#if defined(DOOMO_PLATFORM_GBA)
/* After a completed overworld draw: prepare missing controlled-body
 * facings with spare blocks and idle slices only. */
void bodyspr_warm_turns(int resident_id, int dir);
#endif
/* Modes 1/2 use sliced body jobs on GBA (synchronous elsewhere). Mode 1
 * may defer a first appearance; mode 2 renders it immediately. Both keep
 * complete stand-ins, prefer the requested facing, and give new jobs a
 * four-tick deadline. Mode 3 applies mode 1 on all ports for offscreen prefetch. */
void bodyspr_lazy(int on);
/* bodyspr_still(1) while no look, status or deep run can change (the credits parade), (0) after: a body asked for
 * again, already found in the cache this spell and still there, skips the look work. The same pictures. */
void bodyspr_still(int on);
const DoomoImage *figure_image(const DoomoLook *l, int status, int expr);
/* The five pictures of a figure at the microphone (the concert's lead on the GBA, concert_int.h CLITE_SING), so
 * that all of them can be made once and kept: bit 0 the mouth (with EXPR_TALK), bit 1 the slow move (a tail or wings
 * wag; a body without them breathes; an aura steps), FIGURE_SING_BLINK the eyes shut. *exact: 1 when the picture
 * returned is that one, 0 when it stands in while that one is drawn in slices (ask again). */
enum { FIGURE_SING_TALK = 1, FIGURE_SING_SLOW = 2, FIGURE_SING_BLINK = 4, FIGURE_SING_N = 5 };
const DoomoImage *figure_image_sing(const DoomoResident *r, int status, int expr, int phase, int *exact);
int figure_wags(const DoomoResident *r);      /* has a tail or wings: the slow move is theirs */
/* portrait_hold(1): until portrait_hold(0), a brand-new expression of a
 * look shown last tick is drawn as a sliced job over a few ticks while the
 * old image stays up, instead of a ~45 ms render at once (GBA title).
 * portrait_hold(2): likewise for a look not shown last tick, but
 * figure_image returns NULL until it is ready (the caller shows something
 * else meanwhile). While on, figures hold one still pose (no blink,
 * breathing or aura frames).
 * portrait_hold(3) (SP2): animates as usual; new content of a look with an
 * image cached stands in behind that image (as by default on the GBA and the
 * PS1), and content with nothing cached is drawn by a job finished within 4
 * ticks while portrait_image / figure_image return NULL (the dialogue's
 * first face: an empty frame instead of a 45-80 ms render in one tick).
 * PORTRAIT_HOLD_FIGHT: as 3, with fewer pictures on the GBA (portrait.c
 * phase_of): the combat HUD's face, all of whose pictures stay cached. */
#define PORTRAIT_HOLD_FIGHT 6
void portrait_hold(int on);
#if defined(DOOMO_PLATFORM_GBA)
/* On every tick that a fight's start card waits: the hero's pictures that the fight will ask for (the display's faces,
 * the body from behind with this weapon) are drawn in the card's idle time, one after the other, and not in the
 * fight's first seconds, which have none to spare. */
void portrait_fight_ahead(int resident_id, int weapon_frame);
#endif
/* SP2 x CR9: while on, a portrait_hold(1 / 2) job is not due after 4 ticks (forced slices): it runs in the
 * platform's room, the idle time after frames and portrait_pump() (the creator: the figure catches up when the
 * input rests, a held direction keeps its frame rate). Off by default and after portrait_cache_reset(). */
void portrait_hold_patient(int on);
/* CR9: the bust of any look, cached like figure_image (the creator's draft; portrait_hold applies). */
const DoomoImage *portrait_image_look(const DoomoLook *l, int status, int expr);
/* ---- CR3: the gene's new core fields (pupil, sclera, glasses, outer layer, legwear, blush, fur
 * pattern, ear fold, hood, handedness) have no DoomoLook byte: they ride in the resolved set
 * (look_fields.h DoomoDeep, look_gene_deep). portrait_image / bodyspr_image / fighter_image resolve a
 * resident's own; for a look you hold, pass the set (NULL = none) or the record. */
struct DoomoDeep;
#if DOOMO_GENE_EXT
const DoomoImage *figure_image_d(const DoomoLook *l, const struct DoomoDeep *d, int status, int expr);
const DoomoImage *portrait_image_look_d(const DoomoLook *l, const struct DoomoDeep *d, int status, int expr);
void fighter_render_d(const DoomoLook *l, const struct DoomoDeep *d, int status, int view, int anim,
                      int weapon_frame, uint8_t *out);
#else
/* the PS1 has no gene fields (look_fields.h): the _d calls are the plain ones, no extra resident code */
#define figure_image_d(l, d, s, e) figure_image((l), (s), (e))
#define portrait_image_look_d(l, d, s, e) portrait_image_look((l), (s), (e))
#define fighter_render_d(l, d, s, v, a, w, o) fighter_render((l), (s), (v), (a), (w), (o))
#endif
const DoomoImage *figure_image_res(const DoomoResident *r, int status, int expr);
#if DOOMO_GENE_EXT
void figure_render_deep(const DoomoLook *l, const struct DoomoDeep *d, int status, int expr, int anim,
                        uint8_t *out);
void bodyspr_render_deep(const DoomoLook *l, const struct DoomoDeep *d, int status, int dir, int frame,
                         uint8_t *out);
#endif
#if (defined(DOOMO_PLATFORM_GBA) && defined(DOOMO_HOOF_SLICE)) || defined(DOOMO_TEST_PREVIEW)
/* One in-flight workshop image. The painter owns the look snapshot. The
 * caller keeps out alive and hidden until the last band has finished. */
enum { PREVIEW_FIGURE, PREVIEW_FACE, PREVIEW_BODY };
void portrait_preview_begin(const DoomoLook *l, const struct DoomoDeep *d, int kind,
                            int expr, int anim, int dir, int frame, uint8_t *out);
int portrait_preview_step(void);
#endif
/* CR9: run more layer groups of a portrait_hold() job this tick while the frame's work so far is
 * under `ms` milliseconds (GBA: a new look is ready in a few ticks instead of one group a tick).
 * Elsewhere it does nothing (a job there finishes within a tick or two anyway). */
void portrait_pump(int ms);
#if !defined(DOOMO_PLATFORM_PS1)
/* S2-1: 1 while a portrait / figure job is under way (a held modal waits for it: a stand-in may still change) */
int  portrait_job_on(void);
#endif
/* SP2 (X1, docs/PORTRAIT.md "Idle time and stand-ins"): render-ahead and idle-time slices.
 * portrait_prefetch / figure_prefetch: this content will be asked for soon (the next dialogue line, the title's
 * next expression): draw it in the idle time after frames (or in slices the platform lets into a frame) once the
 * job slot is free; one request is kept (the newest), for about 1.5 s. Nothing is drawn on the call. They return
 * 1 when the content is cached already (in any animation phase) and nothing was queued, so a caller with several
 * coming images asks for them in order and stops at the first 0.
 * portrait_idle_next(): the class (0 .. PORTRAIT_SLICE_CLASSES-1) of the slice the cache would run next, or
 * -1 when there is none; portrait_idle_run() runs it. The platform calls them between frames while the slice's
 * measured cost fits before the next vblank (gba/src/pslice.c, ps1/src/gfx.c). */
int  portrait_prefetch(int resident_id, int expr);      /* 1: cached already (or being drawn): nothing queued */
int  figure_prefetch(const DoomoLook *l, int status, int expr);
/* S3-2: portrait_image / figure_image_res / bodyspr_image for a UI preview: no whole image inside a drawn frame.
 * With nothing cached to stand in, a job draws it in idle time and the room the frames leave and NULL comes back
 * meanwhile (hold 3 / bodyspr_lazy 3 without their 4-tick deadline; a caller already holding keeps its mode).
 * Ready at once where stand-ins are off. */
const DoomoImage *portrait_ui_image(int kind, int id, const void *p, int a, int b);   /* (one function, four macros) */
#define portrait_image_ui(id, expr) portrait_ui_image(0, (id), 0, 0, (expr))
#define figure_image_ui(look, status, expr) portrait_ui_image(1, 0, (look), (status), (expr))
#define figure_image_res_ui(res, status, expr) portrait_ui_image(2, 0, (res), (status), (expr))
#define bodyspr_image_ui(id, dir, frame) portrait_ui_image(3, (id), 0, (dir), (frame))
#define PORTRAIT_SLICE_CLASSES 78      /* slice classes: 3 kinds (portrait, figure, chibi) x 26 slices */
int  portrait_idle_next(void);
void portrait_idle_run(void);
/* Platform hooks (weak defaults in portrait.c: always yes / nothing): may one more slice of class `cls` run inside
 * this frame (`waited` = ticks since the job's last slice; -1: it runs anyway, the call only marks its start),
 * and a slice of class `cls` has just run (the platform may time it). */
int  plat_portrait_slice_ok(int cls, int waited);
void plat_portrait_slice_done(int cls);
/* Third-person shooter body: the resident's full look (outfit, hair,
 * horns, wings, tail) holding a weapon, seen from `view` (0 back,
 * 1 back-left, 2 left, 3 front-left, 4 front, mirrored for right side via
 * BB_FLIPX), anim 0..3 run cycle, 4 = fire, 5 = roll, 6 = hurt.
 * weapon_frame is the WFRAME_* of the held weapon (shape in hand). */
#define FIGHTER_W 32
#define FIGHTER_H 48
const DoomoImage *fighter_image(int resident_id, int view, int anim,
                                int weapon_frame);
void portrait_invalidate(int resident_id);   /* after editing a look */

/* ---- portrait additions (tools, tests, previews) ----------------------- */
/* Uncached fighter render (same as fighter_image's pixels). */
void fighter_render(const DoomoLook *l, int status, int view, int anim,
                    int weapon_frame, uint8_t *out);
/* Pixel visits of the last render (cost check in tests / tools). */
uint32_t portrait_last_ops(void);
/* Animation phases a look needs (LAM_*): effect frames, talking. Shared by the cache and the
 * creator's draft bust, so a new animated look field is listed in one place. */
enum { LAM_FX = 1, LAM_TALK = 2 };
uint32_t look_anim_mask(const DoomoLook *l, int status, int expr);
/* ... plus the deep fields of resident (or draft) `rid`: a DFF_ANIM field asks for effect frames. */
uint32_t look_anim_mask_rid(const DoomoLook *l, int rid, int status, int expr);
/* The cache key of resident `rid`'s look (SPEC 4.5): the gene (+ the deep-look run bytes, once a
 * pool holds any). Equal keys, equal pictures; 0 for an id with no record. */
uint32_t look_key(int rid);
/* Test-build check (DOOMO_HITCHECK, host builds): every exact cache hit of portrait_image /
 * figure_image is re-rendered from scratch and compared with the cached image (equal keys must give
 * equal pictures, SPEC 4.5). These count the hits checked and the ones that differed; both are 0 in
 * builds without the check. */
uint32_t portrait_hitcheck_count(void);
uint32_t portrait_hitcheck_fails(void);
/* Drop every cached image and return to the real clock (tests). */
void portrait_cache_reset(void);
/* Tests / tools: run the cache on a fake clock `tick` (instead of
 * doomo_frame_count) with `steps` layer groups of phase re-rendering per
 * tick (0 = the platform default; the GBA uses 1). */
void portrait_cache_clock(uint32_t tick, int steps);
/* Tests (SP2): stand-ins for new content, `ticks` at most (0: off, new content is drawn at once; the default is
 * 4 on the GBA and the PS1, 0 elsewhere). portrait_cache_reset() restores the default. */
void portrait_cache_standin(int ticks);

/* (integration, memory budget) Small images of other modules kept in the
 * portrait cache's block pool (LRU with the portraits) instead of a RAM
 * cache of their own - e.g. the weld icons (24x16, one block each).
 * Returns the image for `key` (any hash of what the pixels show), at most
 * PORTRAIT_POOL_IMAGE_MAX bytes; *fresh = 1 when it was (re)allocated and
 * the caller must draw its pixels now (cast away the const). Valid until
 * the pool reuses it: draw it in the same frame. */
#define PORTRAIT_POOL_IMAGE_MAX (PORTRAIT_W * PORTRAIT_H)
const DoomoImage *portrait_pool_image(uint32_t key, int w, int h, int *fresh);
/* (S2-9) The same for one bigger picture: at most PORTRAIT_POOL_BIG_MAX bytes (a 96x64 weapon view of the
 * GBA's workshop, weld_slice.c: 16 of the pool's 48 blocks). With fresh == NULL it only looks: NULL when the
 * pool does not hold `key` (nothing is allocated, nothing is thrown out). */
#define PORTRAIT_POOL_BIG_MAX (96 * 64)
const DoomoImage *portrait_pool_big(uint32_t key, int w, int h, int *fresh);


/* ---- body and face forms by life stage (portrait_age.c, F4) ---------------
 * The look to DRAW for a life stage (LIFE_*, resident.h): the saved look
 * with the proportion fields moved (baby: tiny, round, big head and eyes;
 * toddler, child, teen: growing; adult: as saved; elder: silver hair, a
 * little shorter, a bigger nose). portrait_image / bodyspr_image /
 * fighter_image apply it to a resident by their own stage; for a look you
 * hold yourself (a family pool member, the creator preview) call this, or
 * figure_image_stage(). in and out may be the same struct. */
void look_for_stage(const DoomoLook *in, int stage, DoomoLook *out);
const DoomoImage *figure_image_stage(const DoomoLook *l, int stage, int status, int expr);

/* ---- CR-SLIDERX: the cheat "Slider range x1 / x2 / x3 / x4" (OPT_SLIDER_RANGE) ------------------------
 * The saved look never changes (its sliders stay 0..15, so a look made at x3 is the same look at x1). The
 * cheat acts on the look to DRAW, for grown-ups only (look_for_stage, and the creator's preview of a draft):
 * each of the 11 build sliders (look_sliders[], same table as creator_data.c CR_SLIDERS) goes
 * def + (value - def) * m, then is clamped to the range its renderers draw safely, which is wider than 0..15
 * (the DoomoLook fields are signed for it). m = 1 changes nothing, bit for bit. Minors are never scaled.
 * look_slider_range_changed drops the memoised body hashes when m changes (the cache keys carry the look as drawn). */
void look_slider_range_changed(void);            /* options_store.c: the option changed (the m is the option's value + 1) */
#define look_slider_range(l) look_sliders_fix((l), 1)     /* in place; l's sliders are the saved 0..15 */
void look_sliders_fix(DoomoLook *l, int scale);  /* scale 0: the renderer's clamp (portrait.c sanitize) */
typedef struct LookSlider { uint8_t off; int8_t def, lo, hi; } LookSlider;   /* DoomoLook byte, default, safe range */
extern const LookSlider look_sliders[];
#define LOOK_SLIDERS 11

#endif
