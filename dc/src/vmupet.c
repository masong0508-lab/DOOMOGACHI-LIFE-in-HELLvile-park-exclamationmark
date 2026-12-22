/* vmupet.c - the Boreagotchi lives on the VMU's screen (owner: dreamcast).
 *
 * Whatever the TV shows, the pet is in your hands: it idles, sleeps, is
 * sick or sulks as it really is, with its hunger and joy hearts beside it
 * and a blinking ! when it calls. In the pet's Peek game
 * (core/src/pet_extra.inc) the screen shows which cup it hides under,
 * which the TV never does.
 *
 * The picture is made and sent only when something in it changed, at most
 * every fourth tick; a busy card is tried again. Portable: the console's
 * part is plat_lcd48() (vmulcd.c). Not in Hoof's disc, whose finder has
 * the screen there.
 */
#ifndef DOOMO_HOOF_SLICE
#include <string.h>
#include "doomo/lcd48.h"
#include "doomo/pet.h"
#include "doomo/plat_ext.h"
#include "doomo/town.h"
#include "vmupet.h"

extern int pet_peek_view;                       /* 0 the pet, 1..3 that cup, 4 a question mark */

/* The pet at (x, y), whole or at half size. Dark dots are ink; the mid tone is a checkerboard. */
static void draw_pet(uint8_t *p, int x, int y, int form, int frame, int half)
{
    static uint8_t art[PET_SPR * PET_SPR];
    int i, j;
    pet_render(form, frame, art);
    if (!half) {
        for (j = 0; j < PET_SPR; j++)
            for (i = 0; i < PET_SPR; i++) {
                int v = art[j * PET_SPR + i];
                if (v == 1 || (v == 2 && ((i + j) & 1))) lcd48_dot(p, x + i, y + j, 1);
            }
        return;
    }
    for (j = 0; j < PET_SPR; j += 2)            /* half: a dot is dark when any of its four is ink */
        for (i = 0; i < PET_SPR; i += 2) {
            const uint8_t *a = art + j * PET_SPR + i;
            if (a[0] == 1 || a[1] == 1 || a[PET_SPR] == 1 || a[PET_SPR + 1] == 1) lcd48_dot(p, x + i / 2, y + j / 2, 1);
        }
}

static void draw_cup(uint8_t *p, int x, int y)
{
    int i;
    for (i = 0; i < 10; i++) lcd48_rect(p, x - 4 - i / 4, y + i, 9 + i / 4 * 2, 1, 1);
    lcd48_rect(p, x - 2, y + 2, 1, 6, 0);
}

static void draw_peek(uint8_t *p, int view, int bob, int form)
{
    static const uint8_t ask[14] = { 0x3C, 0x7E, 0xE7, 0xC3, 0x03, 0x07, 0x0E, 0x1C, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00 };
    int i;
    if (view == 4) {
        for (i = 0; i < 14 * 16; i++)           /* twice the size */
            if (ask[i / 16] & (0x80 >> (i % 16 / 2))) lcd48_rect(p, 16 + i % 16, 3 + i / 16 * 2, 1, 2, 1);
        return;
    }
    for (i = 0; i < 3; i++) draw_cup(p, 8 + i * 16, 22);
    draw_pet(p, (view - 1) * 16, 3 + bob * 2, form, PET_ANIM_HAPPY, 1);
}

static int frame_now(const DoomoPet *p, uint32_t t)
{
    if (p->stage == PET_STAGE_EGG) return (int)((t / 16) & 1);
    if (p->stage == PET_STAGE_DEAD) return (int)((t / 20) & 1);
    if (pet_is_asleep()) return PET_ANIM_SLEEP;
    if (pet_is_sick()) return (t / 20) & 1 ? PET_ANIM_SICK : PET_ANIM_IDLE0;
    if (pet_call_is_tantrum()) return (t / 12) & 1 ? PET_ANIM_ANGRY : PET_ANIM_IDLE0;
    if (!p->hunger || !p->joy) return (t / 24) & 1 ? PET_ANIM_SAD : PET_ANIM_IDLE0;
    if (t % 120 < 8) return PET_ANIM_IDLE1;
    return t % 300 >= 260 ? PET_ANIM_HAPPY : PET_ANIM_IDLE0;
}

/* All that the picture depends on, so an unchanged one is never made again. */
static uint32_t key_now(uint32_t t)
{
    const DoomoPet *p = &doomo_town.pet;
    uint32_t bob = (t / 16) & 1;
    if (!pet_exists()) return 1;
    if (pet_peek_view) return 2u | (uint32_t)pet_peek_view << 8 | (pet_peek_view < 4 ? bob : 0) << 4 | (uint32_t)p->form << 16;
    return 3u | bob << 4 | (uint32_t)frame_now(p, t) << 5 | (uint32_t)p->stage << 9 | (uint32_t)p->form << 12 |
           (uint32_t)(p->hunger & 7) << 20 | (uint32_t)(p->joy & 7) << 23 |
           (uint32_t)(pet_calling() ? 1 + ((t / 8) & 1) : 0) << 26 | (uint32_t)(pet_is_asleep() != 0) << 28;
}

void dc_vmupet_draw(uint8_t *bits, uint32_t t)
{
    static const uint8_t heart[5] = { 0x1B, 0x1F, 0x1F, 0x0E, 0x04 };
    static const uint8_t zed[5] = { 0x1F, 0x02, 0x04, 0x08, 0x1F };
    const DoomoPet *p = &doomo_town.pet;
    int i, bob = (int)((t / 16) & 1), form;
    memset(bits, 0, LCD48_BYTES);
    if (!pet_exists()) return;
    form = p->stage == PET_STAGE_EGG ? -1 : p->stage == PET_STAGE_DEAD ? -2 : p->form;
    if (pet_peek_view) { draw_peek(bits, pet_peek_view, bob, form); return; }
    if (p->stage == PET_STAGE_EGG || p->stage == PET_STAGE_DEAD) {
        draw_pet(bits, 8, 0, form, frame_now(p, t), 0);
        return;
    }
    draw_pet(bits, pet_is_asleep() ? 0 : bob, 0, form, frame_now(p, t), 0);
    for (i = 0; i < PET_HEARTS && i < p->hunger; i++) lcd48_bits(bits, 35, 26 - i * 6, heart, 5, 5);   /* fed */
    for (i = 0; i < PET_HEARTS && i < p->joy; i++) lcd48_bits(bits, 42, 26 - i * 6, heart, 5, 5);      /* glad */
    if (pet_calling()) {
        if ((t / 8) & 1) { lcd48_rect(bits, 40, 0, 2, 5, 1); lcd48_rect(bits, 40, 6, 2, 1, 1); }
    } else if (pet_is_asleep()) lcd48_bits(bits, 38 + bob * 3, 1, zed, 5, 5);
}

void dc_vmupet_poll(uint32_t t)
{
    static uint8_t bits[LCD48_BYTES];
    static uint32_t shown, sent_at;             /* the key on the screen; 0: none */
    uint32_t key;
    int r;
    if (t & 3) return;
    key = key_now(t);
    if (key == shown && t - sent_at < 300) return;      /* every ten seconds anyway: a card may be new */
    if (!shown && key == 1) return;                     /* no pet yet: leave the VMU's own picture */
    if (plat_lcd48(NULL) <= 0) { shown = 0; return; }
    dc_vmupet_draw(bits, t);
    r = plat_lcd48(bits);
    if (r > 0) { shown = key; sent_at = t; }
    else if (!r) shown = 0;
}
#endif
