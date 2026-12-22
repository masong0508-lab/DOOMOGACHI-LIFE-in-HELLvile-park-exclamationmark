/* saturn/src/lang_sat.c - the Saturn's language hooks (core/include/doomo/lang.h; the PS1's way: ps1/src/lang_ps1.c).
 *
 * The full UI tables (core/gen/lang_tab_*.c, about 126 KB each) are not linked (saturn/Makefile): their RAM is
 * needed to run without the RAM cartridge. Each language's resident table (core/gen/lang_res_<id>.c, the short strings
 * of ui_main.tsv and ui_creator.tsv) is linked instead, as on the PS1.
 *
 * Constant strings: the whole program (high work RAM, LOW.BIN and DATA.BIN; not the overlay slot, whose strings change with the group) is loaded once and never swapped, so
 * every string in its .text / .rodata ranges stays put and can be cached by address (saturn.ld's symbols). */
#include <stdint.h>
#include "doomo/lang.h"

extern const char __Start[], _sat_hw_rodata_end[];   /* (saturn.ld's ___Start, __sat_*: sh-elf adds a '_') */
extern const char _sat_low_start[], _sat_low_end[], _sat_data_start[], _sat_data_end[];

const uint32_t *plat_lang_table(int lang)
{
    return lang >= 0 && lang < LANG_COUNT ? doomo_lang_res_tables[lang] : 0;
}

static int in(const void *p, const char *a, const char *b)
{
    return (uintptr_t)p - (uintptr_t)a < (uintptr_t)(b - a);
}

int plat_text_is_const(const void *p)
{
    return in(p, __Start, _sat_hw_rodata_end) || in(p, _sat_low_start, _sat_low_end) ||
           in(p, _sat_data_start, _sat_data_end);
}
