/* Run the public PS1 erase entry point against a simulated BIOS directory.
 * Unused read/write routines are discarded at link time (see ci.yml). */
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "doomo/save.h"

struct DIRENTRY { int size; };
static struct DIRENTRY *firstfile(const char *path, struct DIRENTRY *entry);
static int erase(const char *path);
extern struct DIRENTRY *nextfile(struct DIRENTRY *entry);
extern void InitCARD(int), StartPAD(void), StartCARD(void), ChangeClearPAD(int), _bu_init(void);
extern int VSync(int), ovl_borrow_take(uint32_t *);
extern void gfx_loading_screen(const char *, const char *, int, int), dbg(const char *, ...);
extern uint32_t g_busy_v;

static void gfx_busy_banner(const char *msg) { (void)msg; }
static void gfx_busy_end(void) {}
static void audio_hw_hush(int on) { (void)on; }
static void DrawSync(int mode) { (void)mode; }

#define DOOMO_PS1_MEMCARD_HOST_TEST
#include "../src/memcard.c"

enum { STORY = 1, STORY_ALT = 2, ISLAND = 4, ISLAND_ALT = 8 };
static unsigned present, reject, keep_after_ack, skip_lookup;

static unsigned file_bit(const char *path)
{
    static const char *const paths[] = {
        "bu00:BASLUS-DOOMO0", "bu00:BASLUS-DOOMO0B",
        "bu00:BASLUS-DOOMO1", "bu00:BASLUS-DOOMO1B"
    };
    for (unsigned i = 0; i < sizeof paths / sizeof paths[0]; ++i)
        if (strcmp(paths[i], path) == 0) return 1u << i;
    assert(0 && "unexpected card path");
    return 0;
}

static struct DIRENTRY *firstfile(const char *path, struct DIRENTRY *entry)
{
    unsigned file = file_bit(path);
    if (skip_lookup == file) {
        skip_lookup = 0;
        return NULL;
    }
    entry->size = 8192;
    return present & file ? entry : NULL;
}

static int erase(const char *path)
{
    unsigned file = file_bit(path);
    assert(present & file);
    if (file == reject) {
        skip_lookup = file; /* the next verification lookup also fails */
        return 0;
    }
    if (file != keep_after_ack) present &= ~file;
    return 1;
}

int main(void)
{
    s_card_ok = 1;
    present = STORY | ISLAND | ISLAND_ALT;
    reject = ISLAND_ALT;
    assert(!plat_save_erase(1)); /* primary deleted, alternate erase failed */
    assert(present == (STORY | ISLAND_ALT));

    reject = skip_lookup = 0;
    assert(plat_save_erase(1)); /* retry with only the alternate left */
    assert(present == STORY);
    assert(!plat_save_erase(1)); /* neither name exists */

    keep_after_ack = STORY; /* a successful BIOS reply, but the directory still shows the file */
    assert(!plat_save_erase(0));
    assert(present == STORY);

    keep_after_ack = 0;
    present |= STORY_ALT;
    assert(plat_save_erase(0));
    assert(present == 0);
    puts("PS1 memory-card erase acknowledgements and both save names PASS");
    return 0;
}
