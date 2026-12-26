/* plat_weak_ext.c - weak defaults for every hook in plat_ext.h (owner: K0
 * contract, LIFESIM_PLAN R3). A port overrides a hook with a strong
 * definition in its own tree; nobody edits this file to implement one.
 *
 * Every default means "not supported here" and is silent (no STUB log):
 * these hooks are called on normal paths (boot, opt_set, pause) where the
 * answer "no" is correct, not a missing module. With --gc-sections an
 * overridden or unused default costs nothing.
 */
#include "doomo/plat_ext.h"

#define WEAK __attribute__((weak))

WEAK uint32_t plat_features(void) { return 0; }
WEAK int plat_overworld_edge_follow(void) { return 0; }

WEAK int plat_config_read(uint8_t *dst, uint32_t cap)
{
    (void)dst; (void)cap;
    return 0;
}

WEAK int plat_config_write(const uint8_t *src, uint32_t len)
{
    (void)src; (void)len;
    return 0;
}

WEAK void plat_option_changed(int opt, int value) { (void)opt; (void)value; }

WEAK void plat_rumble(int strength, int ticks) { (void)strength; (void)ticks; }

WEAK uint32_t plat_test_flags(void) { return 0; }

WEAK int plat_hold_frame(int on) { (void)on; return 0; }

WEAK int plat_build_frame(int op) { (void)op; return 0; }

WEAK int plat_dots(int x, int y, int s, const uint8_t *dots, int dw, int dh,
                   const uint8_t fill[8], const uint8_t edge[8])
{
    (void)x; (void)y; (void)s; (void)dots; (void)dw; (void)dh; (void)fill; (void)edge;
    return 0;
}

WEAK int plat_hshapes(const DoomoHShape *s, int n) { (void)s; (void)n; return 0; }

WEAK int plat_lcd48(const uint8_t *bits) { (void)bits; return 0; }
WEAK int plat_pocket_nap(void) { return 0; }
WEAK int plat_card_sniff(char (*names)[21], int cap) { (void)names; (void)cap; return -1; }
WEAK int plat_wall_clock(PlatClock *out) { (void)out; return 0; }

WEAK int plat_strip(int op, int y, int h) { (void)op; (void)y; (void)h; return 0; }

WEAK void *plat_scene_scratch(uint32_t bytes, uint32_t *gen)
{
    (void)bytes;
    if (gen) *gen = 0;
    return 0;
}

WEAK void plat_loading(void) {}
WEAK void plat_busy(int kind) { (void)kind; }
WEAK void plat_busy_step(int done, int total) { (void)done; (void)total; }

WEAK int plat_view_hold(int op, uint32_t key) { (void)op; (void)key; return 0; }

WEAK int plat_hold_band(int op, const PlatBand *band)
{
    (void)band;
    return op == PLAT_BAND_SAVE ? -1 : 0;
}

WEAK uint8_t *plat_mslot_buf(uint32_t *cap)
{
    if (cap) *cap = 0;
    return 0;
}

WEAK uint8_t *plat_mslot_script_buf(uint32_t *cap)
{
    if (cap) *cap = 0;
    return 0;
}

WEAK const uint8_t *plat_pack_blob(uint32_t *size)
{
    if (size) *size = 0;
    return 0;
}

WEAK uint32_t plat_pack_read(uint32_t off, void *dst, uint32_t len)
{
    (void)off; (void)dst; (void)len;
    return 0;
}

WEAK int plat_ui_loops(void) { return 0; }

WEAK int plat_beam(int ax, int ay, int tx, int ty, int hw0, int hw1, uint8_t color)
{
    (void)ax; (void)ay; (void)tx; (void)ty; (void)hw0; (void)hw1; (void)color;
    return 0;
}

WEAK int plat_tile_rows(int y, int h, int x0, int tw, uint8_t ca, uint8_t cb)
{
    (void)y; (void)h; (void)x0; (void)tw; (void)ca; (void)cb;
    return 0;
}

#if !defined(DOOMO_PLATFORM_PS1)
WEAK int plat_word_rows(int x, int y, const uint8_t *head, const uint32_t *px, int rows)
{
    (void)x; (void)y; (void)head; (void)px; (void)rows;
    return 0;
}
WEAK int plat_frame_age(void) { return 0; }
WEAK int plat_mask_rows(int x, int y, const uint16_t *mask, int rows, uint8_t color)
{
    (void)x; (void)y; (void)mask; (void)rows; (void)color;
    return 0;
}
WEAK int plat_row_copies(int y, int h, const uint32_t *line)
{
    (void)y; (void)h; (void)line;
    return 0;
}
#endif

#if !defined(DOOMO_PLATFORM_PS1)   /* (G2-CO) the PS1 never calls them: no resident bytes there */
WEAK int plat_beam_rows(int ax, int ay, int tx, int ty, int hw0, int hw1, uint8_t color, int y0, int y1)
{
    (void)ax; (void)ay; (void)tx; (void)ty; (void)hw0; (void)hw1; (void)color; (void)y0; (void)y1;
    return 0;
}

#if !defined(DOOMO_PLATFORM_PS1)
WEAK int plat_rows_down(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; return 0; }
#endif
WEAK int plat_keep_rows(int op, int rows)
{
    (void)op; (void)rows;
    return 0;
}
#endif

WEAK void plat_tone_pan(int channel, int pan) { (void)channel; (void)pan; }
WEAK const char *plat_tone_name(uint8_t wave) { (void)wave; return NULL; }
WEAK void plat_reverb(int mode) { (void)mode; }
