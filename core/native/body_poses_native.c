/* Build the GBA's exact canonical body poses with the procedural painter.
 * This is a host asset baker; every edited look still has the live painter.
 * Output order and deduplication are deterministic. No image or save format
 * used by the simulation changes. */
#include "native.h"
#include "doomo/look_fields.h"
#include "doomo/playas.h"
#include "../../gba/src/body_poses_format.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BODY_HASH_BUCKETS = 32768 };
typedef struct BodyEntry {
    uint32_t hash, offset, next;
    uint8_t pixels[GBA_BODY_POSES_PIXELS];
} BodyEntry;

DOOMO_STATIC_ASSERT(BODYSPR_W * BODYSPR_H == GBA_BODY_POSES_PIXELS, baked_body_size);
DOOMO_STATIC_ASSERT(3 + HERO_COOP_FILLED == GBA_BODY_POSES_HEROES, baked_hero_count);

static void body_put32(uint8_t *dst, uint32_t value)
{
    dst[0] = (uint8_t)value; dst[1] = (uint8_t)(value >> 8);
    dst[2] = (uint8_t)(value >> 16); dst[3] = (uint8_t)(value >> 24);
}

/* The existing save/part-script codec: literals 1..128, or a 3..130 byte
 * back-reference with a 16-bit distance. Search all of this small image;
 * prefer the first longest match, so compiler/hash order cannot affect it. */
static unsigned body_pack(const uint8_t *raw, uint8_t *out)
{
    unsigned i = 0, o = 0, literals = 0;
    while (i < GBA_BODY_POSES_PIXELS) {
        unsigned j, best = 0, distance = 0;
        for (j = 0; j < i; j++) {
            unsigned k = 0;
            while (i + k < GBA_BODY_POSES_PIXELS && k < 130 && raw[j + k] == raw[i + k]) k++;
            if (k > best) { best = k; distance = i - j; }
        }
        if (best >= 4) {
            if (literals) {
                out[o++] = (uint8_t)(literals - 1);
                memcpy(out + o, raw + i - literals, literals);
                o += literals; literals = 0;
            }
            out[o++] = (uint8_t)(0x80u | (best - 3));
            out[o++] = (uint8_t)distance; out[o++] = (uint8_t)(distance >> 8);
            i += best;
        } else {
            literals++; i++;
            if (literals == 128) {
                out[o++] = 127;
                memcpy(out + o, raw + i - literals, literals);
                o += literals; literals = 0;
            }
        }
    }
    if (literals) {
        out[o++] = (uint8_t)(literals - 1);
        memcpy(out + o, raw + i - literals, literals);
        o += literals;
    }
    return o;
}

/* Independently replay every encoded command before accepting the asset. */
static int body_pack_check(const uint8_t *src, unsigned length, const uint8_t *expected)
{
    uint8_t out[GBA_BODY_POSES_PIXELS];
    unsigned i = 0, o = 0;
    while (i < length && o < sizeof out) {
        unsigned c = src[i++], n;
        if (c < 128) {
            n = c + 1;
            if (n > length - i || n > sizeof out - o) return 0;
            memcpy(out + o, src + i, n); i += n; o += n;
        } else {
            unsigned distance;
            if (length - i < 2) return 0;
            distance = src[i] | ((unsigned)src[i + 1] << 8); i += 2;
            n = (c & 127u) + 3;
            if (!distance || distance > o || n > sizeof out - o) return 0;
            while (n--) { out[o] = out[o - distance]; o++; }
        }
    }
    return i == length && o == sizeof out && !memcmp(out, expected, sizeof out);
}

int nat_bake_body_poses(const char *path)
{
    const unsigned count = ROSTER_COUNT + GBA_BODY_POSES_HEROES;
    const unsigned maximum_entries = count * GBA_BODY_POSES_PHASES;
    uint8_t *blob = calloc(GBA_BODY_POSES_MAX_BYTES, 1);
    BodyEntry *entries = malloc((size_t)maximum_entries * sizeof(*entries));
    uint32_t *heads = malloc(BODY_HASH_BUCKETS * sizeof(*heads));
    uint32_t used = GBA_BODY_POSES_HEADER + count * GBA_BODY_POSES_RECORD;
    unsigned id, unique = 0;
    FILE *file = NULL;
    int ok = 0;
    if (!blob || !entries || !heads) goto done;
    memset(heads, 0xff, BODY_HASH_BUCKETS * sizeof(*heads));
    for (id = 0; id < count; id++) {
        DoomoResident resident;
        DoomoLook raw, aged;
        DoomoDeep deep = doomo_deep_zero;
        uint8_t *record = blob + GBA_BODY_POSES_HEADER + id * GBA_BODY_POSES_RECORD;
        unsigned pose;
        if (id < ROSTER_COUNT) town_premade_record((int)id, &resident);
        else if (id == ROSTER_COUNT) resident_default(&resident);
        else {
            unsigned hero = id - ROSTER_COUNT - 1;
            int kind = hero < 2 ? (hero ? HERO_MARVIN : HERO_SUNNY) : HERO_COOP_FIRST + (int)hero - 2;
            const DoomoResident *preset = hero_preset(kind);
            if (!preset) goto done;
            resident = *preset;
        }
        resident_sanitize(&resident);
        if (resident.status != RES_ALIVE) goto done;
        memcpy(record, resident.gene, sizeof resident.gene);
        record[48] = resident.species;
        record[49] = resident.status;
        res_get_look(&resident, &raw);
        look_for_stage(&raw, RES_STAGE(&resident), &aged);
        look_gene_deep(&resident, LV_CHIBI, &deep);
        for (pose = 0; pose < GBA_BODY_POSES_PHASES; pose++) {
            uint8_t pixels[GBA_BODY_POSES_PIXELS], packed[GBA_BODY_POSES_MAX_PACKED];
            uint32_t hash = 2166136261u, bucket, index, offset;
            unsigned k, length;
            bodyspr_render_deep(&aged, &deep, resident.status, (int)(pose & 3u), (int)(pose >> 2), pixels);
            for (k = 0; k < sizeof pixels; k++) hash = (hash ^ pixels[k]) * 16777619u;
            bucket = hash & (BODY_HASH_BUCKETS - 1u);
            for (index = heads[bucket]; index != UINT32_MAX; index = entries[index].next)
                if (entries[index].hash == hash && !memcmp(entries[index].pixels, pixels, sizeof pixels)) break;
            if (index != UINT32_MAX) offset = entries[index].offset;
            else {
                length = body_pack(pixels, packed);
                if (!length || length > sizeof packed || !body_pack_check(packed, length, pixels)) goto done;
                offset = used;
                used = (used + 4u + length + 3u) & ~3u;
                if (used > GBA_BODY_POSES_MAX_BYTES || unique >= maximum_entries) goto done;
                blob[offset] = (uint8_t)length; blob[offset + 1] = (uint8_t)(length >> 8);
                blob[offset + 2] = (uint8_t)sizeof pixels; blob[offset + 3] = (uint8_t)(sizeof pixels >> 8);
                memcpy(blob + offset + 4, packed, length);
                entries[unique].hash = hash;
                entries[unique].offset = offset;
                entries[unique].next = heads[bucket];
                memcpy(entries[unique].pixels, pixels, sizeof pixels);
                heads[bucket] = unique++;
            }
            body_put32(record + GBA_BODY_POSES_POSE_TABLE + pose * 4u, offset);
        }
    }
    body_put32(blob, GBA_BODY_POSES_MAGIC);
    body_put32(blob + 4, used);
    body_put32(blob + 8, count);
    body_put32(blob + 12, ROSTER_COUNT);
    file = fopen(path, "wb");
    if (!file) goto done;
    ok = fwrite(blob, 1, used, file) == used;
    if (fclose(file)) ok = 0;
    file = NULL;
    if (ok) printf("body poses: %u records, %u poses, %u unique buffers, %u bytes\n",
                   count, count * GBA_BODY_POSES_PHASES, unique, used);
done:
    if (file) fclose(file);
    if (!ok) fprintf(stderr, "body poses: generation failed; output is not usable\n");
    free(heads); free(entries); free(blob);
    return ok;
}
