#include "rehearsal.h"
#include "control.h"
#include "concert_int.h"
#include <stdio.h>
#include <string.h>

static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
    if (failures <= 12) fprintf(stderr, "line %d: %s\n", __LINE__, #x); } } while (0)

int main(void)
{
    HoofWorld w = {0}, loaded = {0};
    HoofResident r[5] = {0}, restored[5] = {0};
    HoofLegacy skills = {{12, 34, 56, 78}};
    uint8_t wire[672], after[672];
    DoomoSong song;
    uint32_t cast[32], present = 0, assigned;
    /* Lead, guitar, bass, drums and keys in Concert Hall order. */
    const uint32_t band[1 + BAND_COUNT] = {
        [0] = 0, [1 + BAND_GUITAR] = 70000, [1 + BAND_BASS] = 21,
        [1 + BAND_DRUMS] = 65536, [1 + BAND_KEYS] = 90000
    };
    const uint32_t people[] = {0, 21, 65536, 70000, 90000};
    size_t i;
    w.household_id = 17; w.generation = 3;
    CHECK(hoof_campaign_new(&w.campaign, 0, &skills));
    for (i = 0; i < 5; ++i) {
        HoofHomeMember *m = &w.home.members[i];
        CHECK(hoof_roster_add(r, &w.count, 5, people[i], 8, 5, 30, 17, HOOF_NONE, HOOF_NONE, 1));
        m->id = people[i]; m->peer = HOOF_NONE;
        m->flags = HOOF_HOME_ADULT | HOOF_HOME_PRESENT;
        m->health = 100; m->energy = m->hunger = m->social = 80;
    }
    w.home.count = 5;
    w.home.members[1].flags &= (uint8_t)~HOOF_HOME_PRESENT; /* Bass is away. */
    CHECK(hoof_world_encode(&w, r, 5, wire, sizeof wire));
    CHECK(hoof_world_decode(&loaded, restored, 5, wire, sizeof wire));
    CHECK(hoof_home_rehearsal(&loaded, restored, 5, band, 5, 0x1f, &present) && present == 0x1b);

    /* The original Studio score has holes and assigns a duet to slots 2 and 5.
     * Score IDs occupy the first game's namespace; casting supplies independent
     * sequel IDs. The line-mask implementation is the actual first-game code. */
    song_clear(&song);
    song.singer[0] = 10; song.singer[2] = 15; song.singer[5] = 99;
    song.line_singers[1] = (1u << 2) | (1u << 5);
    for (i = 0; i < 32; ++i) cast[i] = HOOF_NONE;
    cast[0] = 0; cast[2] = 21; cast[5] = 70000;
    assigned = song_line_mask(&song, 1);
    CHECK(assigned == 0x24u);
    CHECK(hoof_home_rehearsal(&loaded, restored, 5, cast, SONG_SINGERS, assigned, &present) && present == 0x20);
    CHECK(hoof_home_rehearsal(&loaded, restored, 5, cast, SONG_SINGERS, song_line_mask(&song, 0), &present) &&
          present == 1); /* Default solo on slot zero. */
    CHECK(hoof_world_encode(&loaded, restored, 5, after, sizeof after) && !memcmp(wire, after, sizeof wire));

    /* Switching actors does not recast a saved line. Returning home completes the duet. */
    CHECK(hoof_control_select(restored, 5, &loaded.campaign, 90000, 1, HOOF_HOUSEHOLD, 0, 80, 1));
    loaded.home.members[1].flags |= HOOF_HOME_PRESENT;
    CHECK(hoof_home_rehearsal(&loaded, restored, 5, cast, SONG_SINGERS, assigned, &present) && present == 0x24);
    CHECK(hoof_home_rehearsal(&loaded, restored, 5, band, 5, 0x1f, &present) && present == 0x1f);
    CHECK(hoof_control_death(restored, 5, &loaded.campaign, 70000, 2, 1));
    loaded.home.members[3] = loaded.home.members[4]; --loaded.home.count;
    CHECK(hoof_world_encode(&loaded, restored, 5, after, sizeof after));
    CHECK(hoof_world_decode(&w, r, 5, after, sizeof after));
    CHECK(hoof_home_rehearsal(&w, r, 5, cast, SONG_SINGERS, assigned, &present) && present == 0x04);
    CHECK(hoof_home_rehearsal(&w, r, 5, band, 5, 0x1f, &present) && present == 0x1d);
    CHECK(w.campaign.life.left == 100 && w.campaign.life.actor == 90000 && w.campaign.serial == 2);

    cast[31] = 90000;
    CHECK(hoof_home_rehearsal(&w, r, 5, cast, 32, UINT32_C(1) << 31, &present) && present == UINT32_C(1) << 31);
    cast[31] = 131072; /* Missing ID may never resolve through its low bits. */
    CHECK(hoof_home_rehearsal(&w, r, 5, cast, 32, UINT32_C(1) << 31, &present) && !present);
    present = 9;
    CHECK(!hoof_home_rehearsal(&w, r, 4, band, 5, 1, &present) && present == 9);
    CHECK(!hoof_home_rehearsal(&w, r, 5, band, 5, 0x20, &present) && present == 9);
    CHECK(!hoof_home_rehearsal(&w, r, 5, cast, 33, 1, &present) && present == 9);
    CHECK(hoof_home_rehearsal(&w, r, 5, band, 5, 0, &present) && !present);
    printf("Household rehearsal: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
