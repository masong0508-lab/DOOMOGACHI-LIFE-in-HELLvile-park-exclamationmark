/* The live procedural painter remains the fallback for every altered or
 * unsupported appearance. Exact premade poses only avoid recomposition;
 * they decode into the same protected cache entries as procedural bodies. */
#include "doomo/doomo.h"
#include "doomo/look_pool.h"
#include "doomo/options_store.h"
#include "body_poses_format.h"
#include "body_pose_shades_format.h"
#include "body_pose_shades.h"
#include "ow_int.h"

#if defined(GBA_BODY_POSES)
extern const uint8_t gba_body_poses[], gba_body_poses_end[];
extern const uint8_t gba_body_pose_shades[], gba_body_pose_shades_end[];
static uint8_t body_shades_state; /* immutable linked ROM: 0 unchecked, 1 valid, 2 invalid */

static uint32_t body_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int body_record_matches(const uint8_t *record, const DoomoResident *r)
{
    return record[48] == r->species && record[49] == r->status &&
           !memcmp(record, r->gene, sizeof r->gene);
}

__attribute__((noinline))
const uint8_t *gba_body_pose_find(const DoomoResident *r, int id, int dir, int frame)
{
    const uint8_t *record = NULL, *blob = gba_body_poses;
    uint32_t total = (uintptr_t)gba_body_poses_end - (uintptr_t)blob;
    uint32_t count, roster, offset;
    int run_length;
    if (!r || id < 0 || id > DOOMO_PLAYER_ID || r->status != RES_ALIVE ||
        opt2_get(OPT_SLIDER_RANGE) != 0 || doomo_colormap != doomo_art_colormap ||
        doomo_tintmap != doomo_art_tintmap || total < GBA_BODY_POSES_HEADER ||
        total > GBA_BODY_POSES_MAX_BYTES || body_u32(blob) != GBA_BODY_POSES_MAGIC ||
        body_u32(blob + 4) != total) return NULL;
    count = body_u32(blob + 8);
    roster = body_u32(blob + 12);
    if (roster != ROSTER_COUNT || count != roster + GBA_BODY_POSES_HEROES ||
        count > (total - GBA_BODY_POSES_HEADER) / GBA_BODY_POSES_RECORD) return NULL;
    if ((unsigned)id < roster) {
        const uint8_t *candidate = blob + GBA_BODY_POSES_HEADER + (unsigned)id * GBA_BODY_POSES_RECORD;
        if (body_record_matches(candidate, r)) record = candidate;
    }
    if (!record) {
        uint32_t hero;
        for (hero = roster; hero < count; hero++) {
            const uint8_t *candidate = blob + GBA_BODY_POSES_HEADER + hero * GBA_BODY_POSES_RECORD;
            if (body_record_matches(candidate, r)) { record = candidate; break; }
        }
    }
    if (!record) return NULL;
    /* A run can override a nonzero gene choice with zero. Reject the run
     * itself; a hash equal to zero does not prove that it is irrelevant. */
    if (look_pool_find(id, RUN_DEEP, &run_length)) return NULL;
    offset = body_u32(record + GBA_BODY_POSES_POSE_TABLE +
                      ((unsigned)(dir & 3) + (unsigned)(frame & 3) * 4u) * 4u);
    if (offset < GBA_BODY_POSES_HEADER + count * GBA_BODY_POSES_RECORD || offset > total - 4u)
        return NULL;
    return blob + offset;
}

/* Keep the established four-argument lookup ABI. Only the real cache
 * caller requests a hint, after the same eligibility checks succeeded. */
const uint8_t *gba_body_pose_find_hint(const DoomoResident *r, int id, int dir, int frame,
                                      uint16_t *hint)
{
    const uint8_t *pose = gba_body_pose_find(r, id, dir, frame);
    uint32_t index, count;
    if (hint) *hint = 0;
    if (!pose || !hint) return pose;
    count = body_u32(gba_body_poses + 8);
    index = (uint32_t)id;
    if (index >= ROSTER_COUNT ||
        !body_record_matches(gba_body_poses + GBA_BODY_POSES_HEADER +
                             index * GBA_BODY_POSES_RECORD, r)) {
        for (index = ROSTER_COUNT; index < count; index++)
            if (body_record_matches(gba_body_poses + GBA_BODY_POSES_HEADER +
                                    index * GBA_BODY_POSES_RECORD, r)) break;
    }
    if (index < count && index < 4095u)
        *hint = (uint16_t)(1u + index * 16u + (unsigned)(dir & 3) + (unsigned)(frame & 3) * 4u);
    return pose;
}

static int body_shades_valid(void)
{
    const uint8_t *blob = gba_body_pose_shades;
    uintptr_t total = (uintptr_t)gba_body_pose_shades_end - (uintptr_t)blob;
    uint32_t count;
    if (body_shades_state) return body_shades_state == 1;
    body_shades_state = 2;
    if (total < GBA_BODY_POSE_SHADES_HEADER + GBA_BODY_POSE_SHADES_TAIL ||
        body_u32(blob) != GBA_BODY_POSE_SHADES_MAGIC || body_u32(blob + 4) != total)
        return 0;
    count = body_u32(blob + 8);
    if (body_u32(blob + 12) != ROSTER_COUNT || count != ROSTER_COUNT + GBA_BODY_POSES_HEROES ||
        body_u32(blob + 16) != GBA_BODY_POSE_SHADES_PIXELS ||
        body_u32(blob + 20) != GBA_BODY_POSE_SHADES_POSE_MASK ||
        body_u32(blob + 24) != GBA_BODY_POSE_SHADES_LEVEL_MASK ||
        body_u32(blob + 28) != GBA_BODY_POSE_SHADES_RECORD ||
        count > (total - GBA_BODY_POSE_SHADES_HEADER - GBA_BODY_POSE_SHADES_TAIL) /
                GBA_BODY_POSE_SHADES_RECORD ||
        total != GBA_BODY_POSE_SHADES_HEADER + count * GBA_BODY_POSE_SHADES_RECORD +
                 GBA_BODY_POSE_SHADES_TAIL) return 0;
    body_shades_state = 1;
    return 1;
}

/* Uniform canonical levels have no screen-space dither. The raw pixels
 * and row bounds are tied to the protected cache allocation's exact pose;
 * an unsupported image or palette always retains the general mapper.
 * The linked ROM header is validated once; per-image ownership, palette,
 * lighting and bounds checks still run for every request. */
const uint8_t *gba_body_pose_shades_pixels(const DoomoImage *img, const uint8_t *cm,
                                          const uint8_t **bounds)
{
    const uint8_t *entry;
    uint32_t record, pose, hint, offset;
    if (bounds) *bounds = NULL;
    if (!bounds || doomo_colormap != doomo_art_colormap || doomo_tintmap != doomo_art_tintmap ||
        owf.night || owf.tint_level ||
        (cm != doomo_art_colormap[12] && cm != doomo_art_colormap[14])) return NULL;
    hint = bodyspr_pose_hint(img);
    if (!hint) return NULL;
    record = (hint - 1u) / 16u;
    pose = (hint - 1u) & 15u;
    if (record >= ROSTER_COUNT + GBA_BODY_POSES_HEROES ||
        (pose != 0 && pose != 2) || !body_shades_valid()) return NULL;
    offset = GBA_BODY_POSE_SHADES_HEADER + record * GBA_BODY_POSE_SHADES_RECORD +
             (pose == 2 ? GBA_BODY_POSE_SHADES_POSE : 0u);
    entry = gba_body_pose_shades + offset;
    *bounds = entry;
    return entry + GBA_BODY_POSE_SHADES_BOUNDS +
           (cm == doomo_art_colormap[14] ? GBA_BODY_POSE_SHADES_PIXELS : 0u);
}

int gba_body_pose_decode(const uint8_t *pose, uint8_t *out)
{
    uintptr_t address = (uintptr_t)pose, first = (uintptr_t)gba_body_poses;
    uintptr_t last = (uintptr_t)gba_body_poses_end;
    const uint8_t *end;
    unsigned length, n = 0;
    if (!out || address < first || address > last || last - address < 4u) return 0;
    length = (unsigned)pose[0] | (unsigned)pose[1] << 8;
    if (!length || length > GBA_BODY_POSES_MAX_PACKED || length > last - address - 4u ||
        ((unsigned)pose[2] | (unsigned)pose[3] << 8) != GBA_BODY_POSES_PIXELS) return 0;
    pose += 4;
    end = pose + length;
    while (pose < end && n < GBA_BODY_POSES_PIXELS) {
        unsigned command = *pose++, count;
        if (command < 128) {
            count = command + 1;
            if (count > (unsigned)(end - pose) || count > GBA_BODY_POSES_PIXELS - n) return 0;
            memcpy(out + n, pose, count);
            pose += count; n += count;
        } else {
            unsigned distance;
            if (end - pose < 2) return 0;
            distance = (unsigned)pose[0] | (unsigned)pose[1] << 8;
            pose += 2;
            count = (command & 127u) + 3u;
            if (!distance || distance > n || count > GBA_BODY_POSES_PIXELS - n) return 0;
            while (count--) { out[n] = out[n - distance]; n++; }
        }
    }
    return n == GBA_BODY_POSES_PIXELS && pose == end;
}
#endif
