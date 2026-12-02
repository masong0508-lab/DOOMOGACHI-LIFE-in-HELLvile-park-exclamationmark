/* castdump.c - survey tool (cast design pass): ask the GAME'S OWN CODE what a character looks like.
 *
 * Host only. Links the core's native objects (the real renderer, generator, roster, catalog, pet), so
 * every answer is what the GBA, the PS1 and the Dreamcast would give (the renderer is integer-only and
 * bit-identical across platforms, docs/PORTRAIT.md "Performance").
 *
 *   castdump heroes                 the hero presets (hero_preset: Sunny, Marvin, Ember, Rook, Wick) as JSON
 *   castdump live                   the live count of every part list (part_live_count) as JSON
 *   castdump names                  every live value's name of every look list (part_name_of) as JSON
 *   castdump roster ID [ID ...]     the 48 look bytes of premade citizens, as the game unpacks them
 *   castdump render OUTDIR ZOOM     reads lines  label|stage|status|expr|<96 hex digits = 48 look bytes>
 *                                   and writes OUTDIR/<label>.png : bust, figure, fighter back / side /
 *                                   front, chibi down / left / right / up (look_for_stage applied)
 *   castdump pets OUTDIR ZOOM       pet_render(): the egg, the 16 forms and the ghost -> OUTDIR/pets.png
 *
 * Build (objects from  make -C core BUILD=<B> portrait-sheet):
 *   gcc -std=c99 -O2 -D_POSIX_C_SOURCE=200809L -Icore/include -Icore/native castdump.c \
 *       <B>/obj/src/*.o <B>/obj/gen/*.o <B>/obj/native/(all but runner_main).o -o castdump
 * It writes nothing but its OUTDIR and stdout.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "doomo/doomo.h"
#include "doomo/portrait.h"
#include "doomo/part_meta.h"
#include "doomo/look_fields.h"
#include "doomo/roster.h"
#include "doomo/playas.h"
#include "doomo/pet.h"
#include "doomo/gene.h"
#include "native.h"

static void hex48(const DoomoLook *l)
{
    const uint8_t *b = (const uint8_t *)l;
    int i;
    for (i = 0; i < 48; i++) printf("%02x", b[i]);
}

static const char *const gf_names[] = {
    "body", "height", "build", "skin", "head_shape", "head_size", "eye_style", "eye_color", "eye_size",
    "eye_spacing", "eye_height", "eye_tilt", "eye_count", "brow_style", "brow_height", "nose_style",
    "nose_size", "mouth_style", "mouth_size", "fangs", "hair_style", "hair_color", "hair_highlight",
    "facial_hair", "ears", "horns", "horn_color", "horn_size", "tail", "wings", "halo", "marking",
    "marking_color", "cheeks", "top", "top_color", "bottom", "bottom_color", "shoes", "shoes_color", "hat",
    "hat_color", "accessory", "accessory_color", "aura", "pattern", "pattern_color"
};

static void dump_resident(const char *key, const DoomoResident *r, const char *extra)
{
    DoomoLook l;
    int i;
    res_get_look(r, &l);
    printf(" {\"key\":\"%s\",\"name\":\"%s\",\"species\":%d,\"species_name\":\"%s\",\"look\":\"", key, r->name,
           RES_SPECIES(r), doomo_species_names[RES_SPECIES(r) % SPECIES_COUNT]);
    hex48(&l);
    printf("\",\"pronoun\":%d,\"stage\":%d,\"flags\":%d", RES_PRONOUN(r), RES_STAGE(r), r->flags);
    printf(",\"voice\":[");
    for (i = 0; i < VOICE_COUNT; i++) printf("%s%d", i ? "," : "", RES_VOICE(r, i));
    printf("],\"persona\":[");
    for (i = 0; i < PERS_COUNT; i++) printf("%s%d", i ? "," : "", RES_PERSONA(r, i));
    printf("],\"gene_new\":{");
    for (i = GF_PUPIL; i <= GF_HANDEDNESS; i++)
        printf("%s\"%d\":%d", i > GF_PUPIL ? "," : "", i, (int)gene_get(r->gene, i));
    printf("},\"persona_type\":\"%s\"%s}", doomo_persona_type_names[persona_type(r) & 15], extra ? extra : "");
}

static int cmd_heroes(void)
{
    static const struct { int kind; const char *key; } h[] = {
        { HERO_SUNNY, "sunny" }, { HERO_MARVIN, "marvin" }, { HERO_COOP_FIRST, "ember" },
        { HERO_COOP_FIRST + 1, "rook" }, { HERO_COOP_FIRST + 2, "wick" } };
    int i;
    printf("[\n");
    for (i = 0; i < 5; i++) {
        const DoomoResident *r = hero_preset(h[i].kind);
        char extra[256];
        const HeroCoopInfo *ci = hero_coop_info(h[i].kind);
        if (!r) { fprintf(stderr, "no preset for %s\n", h[i].key); return 1; }
        extra[0] = 0;
        if (ci) snprintf(extra, sizeof(extra), ",\"title\":\"%s\"", ci->title);
        dump_resident(h[i].key, r, extra);
        printf("%s\n", i < 4 ? "," : "");
    }
    printf("]\n");
    return 0;
}

static int cmd_live(void)
{
    int gf, first = 1;
    printf("{");
    for (gf = GF_BODY; gf <= GF_PATTERN_COLOR; gf++) {
        int n = part_live_count(gf);
        if (!n) continue;
        printf("%s\"%s\":{\"live\":%d,\"drawable\":%d}", first ? "" : ",", gf_names[gf], n, part_live_drawable(gf));
        first = 0;
    }
    {
        static const struct { int gf; const char *n; } g[] = {
            { GF_PUPIL, "pupil" }, { GF_SCLERA, "sclera" }, { GF_FUR_PATTERN, "fur_pattern" },
            { GF_GLASSES, "glasses" }, { GF_OUTER, "outer" }, { GF_LEGWEAR, "legwear" },
            { GF_BLUSH_STYLE, "blush_style" }, { GF_EAR_FOLD, "ear_fold" }, { GF_HOOD_UP, "hood_up" },
            { GF_HANDEDNESS, "handedness" } };
        unsigned i;
        for (i = 0; i < sizeof(g) / sizeof(g[0]); i++)
            printf(",\"%s\":{\"live\":%d,\"drawable\":%d}", g[i].n, part_live_count(g[i].gf), part_live_drawable(g[i].gf));
    }
    printf("}\n");
    return 0;
}

static int cmd_names(void)
{
    int gf, first = 1, v;
    printf("{");
    for (gf = GF_BODY; gf <= GF_PATTERN_COLOR; gf++) {
        int n = part_live_count(gf);
        if (!n) continue;
        printf("%s\"%s\":[", first ? "" : ",", gf_names[gf]);
        for (v = 0; v < n; v++) printf("%s\"%s\"", v ? "," : "", part_name_of(gf, v));
        printf("]");
        first = 0;
    }
    printf(",\"species\":[");
    for (v = 0; v < SPECIES_COUNT; v++) printf("%s\"%s\"", v ? "," : "", part_name_of(PL_SPECIES, v));
    printf("]}\n");
    return 0;
}

static int cmd_roster(int argc, char **argv)
{
    int i;
    for (i = 0; i < argc; i++) {
        DoomoResident r;
        DoomoLook l;
        int id = atoi(argv[i]);
        if (!roster_premade_record(id, &r)) { fprintf(stderr, "bad id %d\n", id); return 1; }
        res_get_look(&r, &l);
        printf("%d|%s|%d|", id, r.name, roster_stage(id));
        hex48(&l);
        printf("|%s|%s\n", roster_job(id), roster_bio(id));
    }
    return 0;
}

/* ---- pictures ------------------------------------------------------------------------- */
#define SW 206
#define SH 84
static uint8_t sheet[SW * SH];

static void blit(int x, int y, const uint8_t *pix, int w, int h)
{
    int i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            uint8_t c = pix[j * w + i];
            if (c && x + i < SW && y + j < SH) sheet[(y + j) * SW + x + i] = c;
        }
}

static int unhex(const char *s, uint8_t *out, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        unsigned v;
        if (sscanf(s + 2 * i, "%2x", &v) != 1) return 0;
        out[i] = (uint8_t)v;
    }
    return 1;
}

static int cmd_render(const char *outdir, int zoom)
{
    char line[512];
    int n = 0;
    while (fgets(line, sizeof(line), stdin)) {
        char label[64], hex[128], path[512];
        int stage, status, expr, v, d;
        DoomoLook in, l;
        static uint8_t bust[PORTRAIT_W * PORTRAIT_H], fig[FIGURE_W * FIGURE_H];
        static uint8_t fit[FIGHTER_W * FIGHTER_H], chi[BODYSPR_W * BODYSPR_H];
        if (line[0] == '#' || line[0] == '\n') continue;
        if (sscanf(line, "%63[^|]|%d|%d|%d|%127s", label, &stage, &status, &expr, hex) != 5 || strlen(hex) < 96) {
            fprintf(stderr, "bad line: %s", line);
            return 1;
        }
        if (!unhex(hex, (uint8_t *)&in, 48)) return 1;
        look_for_stage(&in, stage, &l);
        memset(sheet, PAL_UI_CREAM, sizeof(sheet));
        portrait_render(&l, status, expr, 0, bust);
        blit(1, 1, bust, PORTRAIT_W, PORTRAIT_H);
        figure_render(&l, status, expr, 0, fig);
        blit(51, 2, fig, FIGURE_W, FIGURE_H);
        for (v = 0; v < 3; v++) {                       /* fighter: 0 back, 2 side, 4 front */
            fighter_render(&l, status, v * 2, 0, -1, fit);
            blit(102 + v * 34, 1, fit, FIGHTER_W, FIGHTER_H);
        }
        for (d = 0; d < 4; d++) {                       /* chibi: 0 down, 1 left, 2 right, 3 up */
            bodyspr_render(&l, status, d, 0, chi);
            blit(104 + d * 20, 55, chi, BODYSPR_W, BODYSPR_H);
        }
        for (d = 0; d < 2; d++) {                       /* two walk frames, facing down */
            bodyspr_render(&l, status, 0, 1 + d * 2, chi);
            blit(184, 5 + d * 26, chi, BODYSPR_W, BODYSPR_H);
        }
        snprintf(path, sizeof(path), "%s/%s.png", outdir, label);
        if (!nat_png_write(path, sheet, SW, SH, zoom)) { fprintf(stderr, "cannot write %s\n", path); return 1; }
        n++;
    }
    fprintf(stderr, "castdump: %d sheets in %s\n", n, outdir);
    return 0;
}

static int cmd_pets(const char *outdir, int zoom)
{
    /* 18 cells of 32x32: the egg (form -1), forms 0..15, the ghost (form -2); two rows: idle and happy */
    enum { CW = 34, W = 18 * CW, H = 2 * CW };
    static uint8_t pix[W * H];
    static const uint8_t lcd[4] = { PAL_UI_LCD, PAL_BLACK, PAL_GRAY, PAL_UI_LCD };
    uint8_t spr[PET_SPR * PET_SPR];
    char path[512];
    int k, row, x, y;
    memset(pix, PAL_UI_LCD, sizeof(pix));
    for (row = 0; row < 2; row++)
        for (k = 0; k < 18; k++) {
            int form = k == 0 ? -1 : (k == 17 ? -2 : k - 1);
            pet_render(form, row ? PET_ANIM_HAPPY : PET_ANIM_IDLE0, spr);
            for (y = 0; y < PET_SPR; y++)
                for (x = 0; x < PET_SPR; x++)
                    pix[(row * CW + 1 + y) * W + k * CW + 1 + x] = lcd[spr[y * PET_SPR + x] & 3];
        }
    snprintf(path, sizeof(path), "%s/pets.png", outdir);
    if (!nat_png_write(path, pix, W, H, zoom)) return 1;
    for (k = 0; k < PET_FORM_COUNT; k++) printf("%d %s\n", k, doomo_pet_form_names[k]);
    return 0;
}

int main(int argc, char **argv)
{
    NatOptions o;
    memset(&o, 0, sizeof(o));
    o.w = 240; o.h = 160; o.quiet = 1; o.save_dir = ".";
    nat_init(&o);
    palette_init();
    if (argc >= 2 && !strcmp(argv[1], "heroes")) return cmd_heroes();
    if (argc >= 2 && !strcmp(argv[1], "live")) return cmd_live();
    if (argc >= 2 && !strcmp(argv[1], "names")) return cmd_names();
    if (argc >= 3 && !strcmp(argv[1], "roster")) return cmd_roster(argc - 2, argv + 2);
    if (argc >= 4 && !strcmp(argv[1], "render")) return cmd_render(argv[2], atoi(argv[3]));
    if (argc >= 4 && !strcmp(argv[1], "pets")) return cmd_pets(argv[2], atoi(argv[3]));
    fprintf(stderr, "usage: castdump heroes | live | names | roster ID... | render OUTDIR ZOOM | pets OUTDIR ZOOM\n");
    return 2;
}
