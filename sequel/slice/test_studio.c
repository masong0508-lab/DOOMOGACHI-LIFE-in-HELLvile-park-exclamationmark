/* Drive the production desk with one controller sample per 30 Hz tick.
 * Capture the channels and labels normally sent to the console. */
#include "studio.h"
#include "controls.h"
#include "hoof_platform.h"
#include "doomo/font.h"
#include "doomo/input.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static HoofSlice game;
static HoofTone channels[4];
static const char *wanted_text;
static int saw_text;

void plat_tone(int channel, uint16_t hz, uint8_t vol, uint8_t wave)
{
    assert(channel >= 0 && channel < 4);
    channels[channel] = (HoofTone){hz, vol, wave};
}

void plat_text(int x, int y, const char *s, uint8_t color)
{
    (void)color;
    assert(x >= 0 && x + (int)strlen(s) * FONT_ADVANCE - 1 <= 240);
    assert(y >= 0 && y + 8 <= 160);
    if (strcmp(s, wanted_text) == 0) saw_text = 1;
}

void plat_clear(uint8_t color) { (void)color; }
void plat_rect(int x, int y, int w, int h, uint8_t color)
{
    (void)x; (void)y; (void)w; (void)h; (void)color;
}
void plat_image(int x, int y, const DoomoImage *img, int scale, int flags, uint8_t color)
{
    (void)x; (void)y; (void)img; (void)scale; (void)flags; (void)color;
}
void hoof_platform_log(const char *message) { (void)message; }
void hoof_platform_logf(const char *format, ...) { (void)format; }

static void expect_label(const char *label)
{
    const DoomoImage *portraits[2] = {NULL, NULL};
    wanted_text = label;
    saw_text = 0;
    hoof_studio_draw(&game, portraits, NULL);
    assert(saw_text);
}

static void tick(uint32_t button)
{
    assert(hoof_studio_input(&game, button));
}

static unsigned audible(void)
{
    unsigned mask = 0;
    for (unsigned i = 0; i < 4; i++)
        if (channels[i].vol) mask |= 1u << i;
    return mask;
}

static void duet_loop(void)
{
    hoof_slice_new(&game);
    game.score.cast[0] = 1;
    game.score.cast[1] = 0;
    HoofScore saved = game.score;
    hoof_studio_open(&game);
    expect_label("HOUSEHOLD STUDIO");
#if defined(PSN00BSDK) || defined(DOOMO_PLATFORM_PS2)
    expect_label("X Song    SELECT Loop line    O Back");
#endif
    tick(BTN_R);
    tick(BTN_SELECT);
    assert(audible() == 15 && channels[0].hz == 436 && channels[1].hz == 347);
    expect_label("LINE LOOP");

    tick(BTN_RIGHT);
    assert(audible() == 1 && channels[0].hz == 440 && channels[0].wave == WAVE_PULSE25);
    tick(BTN_RIGHT);
    assert(audible() == 2 && channels[1].hz == 349 && channels[1].wave == WAVE_PULSE50);
    /* One complete loop of the harmony. Listen past its breathing spaces:
     * neither the backing nor a lead note should leak through. */
    for (unsigned t = 3; t <= 60; t++) {
        tick(0);
        assert(audible() == (t % 15 < 13 ? 2u : 0u));
        if (t == 15) assert(channels[1].hz == 390);
        if (t == 30) assert(channels[1].hz == 438);
        if (t == 45 || t == 60) assert(channels[1].hz == 347);
    }
    tick(BTN_RIGHT);
    assert(audible() == 15 && channels[0].hz == 440 && channels[1].hz == 349);
    tick(BTN_LEFT);
    assert(audible() == 2);
    tick(BTN_A);
    assert(!audible());
    tick(BTN_SELECT); /* Same selected line, choir mix restored. */
    assert(audible() == 15 && channels[0].hz == 436 && channels[1].hz == 347);
    tick(BTN_A);
    tick(BTN_A); /* Normal play starts from line I and reaches the duet. */
    assert(audible() == 13 && channels[0].hz == 258);
    for (unsigned t = 0; t < 60; t++) tick(0);
    assert(audible() == 15 && channels[0].hz == 436 && channels[1].hz == 347);
    assert(!hoof_studio_input(&game, BTN_B) && !audible());
    assert(!memcmp(&saved, &game.score, sizeof saved));
}

static void rest_and_attendance(void)
{
    hoof_slice_new(&game);
    game.score.singers[0] = 0;
    hoof_studio_open(&game);
    tick(BTN_SELECT);
    assert(audible() == 12);
    expect_label("Vocal rest");
    tick(BTN_LEFT);
    assert(audible() == 12);
    tick(BTN_A);
    game.world.home.members[0].flags &= ~HOOF_HOME_PRESENT;
    tick(BTN_R); /* A duet with just Jules home. */
    tick(BTN_SELECT);
    assert(audible() == 14 && channels[1].hz == 436);
    expect_label("Away");
    tick(BTN_RIGHT);
    assert(audible() == 2 && channels[1].hz == 440);
    tick(BTN_RIGHT); /* Skip the absent singer. */
    assert(audible() == 14);
    hoof_studio_stop(); /* START/save also stops via this entry point. */
    assert(!audible());
    game.score.backing = 0;
    game.world.home.members[1].flags &= ~HOOF_HOME_PRESENT;
    tick(BTN_SELECT);
    tick(BTN_LEFT);
    assert(!audible());
    expect_label("Cast away");
    assert(!hoof_studio_input(&game, BTN_B));
}

static void single_cast_and_public_playback(void)
{
    hoof_slice_new(&game);
    hoof_studio_open(&game);
    tick(BTN_SELECT);
    tick(BTN_LEFT); /* Only Riley is cast for the first line. */
    assert(audible() == 1 && channels[0].hz == 262);
    tick(BTN_LEFT);
    assert(audible() == 13);
    tick(BTN_RIGHT);
    assert(audible() == 1);
    assert(!hoof_studio_input(&game, BTN_B));

    game.x = HOOF_BANDSTAND_X;
    game.y = HOOF_BANDSTAND_Y;
    game.world.home.members[0].flags &= ~HOOF_HOME_PRESENT;
    hoof_studio_open(&game);
    expect_label("PARK BANDSTAND");
    tick(BTN_SELECT);
    assert(!audible());
    tick(BTN_A);
    assert(audible() == 13);
    tick(BTN_RIGHT);
    assert(audible() == 13);
    for (unsigned t = 2; t <= 240; t++) tick(0);
    assert(!audible());
    expect_label("Performance complete");

    game.x += 96;
    game.people[1].age.reserve = 0;
    hoof_studio_open(&game);
    expect_label("PARK JUKEBOX");
    tick(BTN_A);
    for (unsigned t = 1; t <= 240; t++) {
        tick(t == 60 ? BTN_RIGHT : 0);
        if (t == 60) assert(audible() == 15 && channels[1].hz == 345);
    }
    assert(audible() == 13 && channels[0].hz == 260);
}

static void tracing_phrase(void)
{
    hoof_slice_new(&game);
    hoof_studio_open(&game);
    tick(BTN_DOWN); /* Words */
    tick(BTN_LEFT);
    assert(game.score.lyric[0] == 7);
    tick(BTN_RIGHT);
    assert(game.score.lyric[0] == 0);
    game.watch_signature = 2;
    tick(BTN_LEFT);
    assert(game.score.lyric[0] == 8);
    expect_label("West");
    tick(BTN_SELECT);
    const unsigned onsets[] = {260, 347, 292, 390}; /* C, F; D, G */
    const char *const lyric[] = {"West", "lifts", "east", "follows"};
    for (unsigned beat = 0; beat < 4; beat++) {
        assert(channels[0].hz == onsets[beat] && !channels[1].vol);
        assert(!strcmp(hoof_score_word(game.score.lyric[0], beat), lyric[beat]));
        for (unsigned t = 0; t < 15; t++) tick(0);
    }
    assert(channels[0].hz == onsets[0]);
    tick(BTN_A);
    tick(BTN_RIGHT);
    assert(game.score.lyric[0] == 0);
    tick(BTN_LEFT);
    tick(BTN_LEFT);
    assert(game.score.lyric[0] == 12);
    expect_label("Steps");
    tick(BTN_LEFT);
    expect_label("Porch");
    tick(BTN_LEFT);
    expect_label("Keep");
    tick(BTN_LEFT);
    expect_label("Cord");
    tick(BTN_RIGHT);
    tick(BTN_RIGHT);
    tick(BTN_RIGHT);
    tick(BTN_RIGHT);
    tick(BTN_RIGHT);
    assert(game.score.lyric[0] == 0);
}

static void drum_desk(void)
{
    hoof_slice_new(&game);
    hoof_studio_open(&game);
    for (unsigned i = 0; i < 4; ++i) tick(BTN_DOWN);
    tick(BTN_A);
    expect_label("DRUM KIT");
    tick(BTN_R); /* Write line II, leaving I at its factory rhythm. */
    tick(BTN_DOWN); /* Beat 1: kick to rest */
    assert(!audible());
    tick(BTN_RIGHT);
    tick(BTN_UP); /* Beat 2: snare to hi-hat */
    assert(audible() == 8 && channels[3].hz == 3800);
    tick(0);
    tick(0);
    assert(!audible()); /* A hi-hat is two ticks, even when auditioned. */
    game.score.backing = 0;
    tick(BTN_A);
    for (unsigned t = 0; t <= 60; ++t) {
        unsigned beat = t / 15 % 4, age = t % 15;
        if (t) tick(0);
        const unsigned pitch[] = {0, 3800, 160, 1850};
        const unsigned length[] = {0, 2, 3, 3};
        unsigned hit = age < length[beat] ? pitch[beat] : 0;
        assert(audible() == (hit ? 8u : 0u));
        assert(channels[3].hz == hit);
    }
    tick(BTN_A);
    assert(!audible());
    tick(BTN_B); /* Back to the Band row of the home studio. */
    expect_label("HOUSEHOLD STUDIO");
    tick(BTN_SELECT); /* A cappella still honors the band's mute. */
    assert(channels[0].vol && !channels[3].vol);
    tick(BTN_A);
    tick(BTN_RIGHT); tick(BTN_RIGHT); /* Bass + kit. */
    tick(BTN_SELECT); /* Line II begins with a rest on drums. */
    assert(channels[0].vol && channels[2].vol && !channels[3].vol);
    for (unsigned i = 0; i < 15; ++i) tick(0);
    assert(channels[3].hz == 3800);
    tick(BTN_A);
    tick(BTN_A); /* Return to the grid. */
    tick(BTN_L);
    tick(BTN_A);
    assert(audible() == 8 && channels[3].hz == 160);
    hoof_studio_stop(); /* START/save mutes the kit. */
    assert(!audible());
    tick(BTN_B);
    assert(!hoof_studio_input(&game, BTN_B));
}

/* Clap along at the bandstand: Up on each onset counts, a clap between
 * beats does not, a beat counts once, and the finish names the score. */
static void clap_along(void)
{
    hoof_slice_new(&game);
    game.x = HOOF_BANDSTAND_X;
    game.y = HOOF_BANDSTAND_Y;
    hoof_studio_open(&game);
    expect_label("Public concert / four passages");
    tick(BTN_A);
    expect_label(HOOF_A_KEY " Stop   Up Clap along   " HOOF_B_KEY " Back");
    tick(BTN_UP); /* the first onset, one tick in: on the beat */
    assert(channels[3].hz == hoof_score_drum_tone(HOOF_DRUM_SNARE, 0).hz);
    expect_label("CLAP!");
    tick(BTN_UP); /* the same beat again: does not count twice */
    for (unsigned t = 0; t < 4; t++) tick(0);
    tick(BTN_UP); /* mid-beat: off the beat */
    expect_label("clap");
    for (unsigned t = 0; t < 240; t++) tick(0);
    expect_label("On the beat: 1 of 16");

    hoof_studio_open(&game);
    tick(BTN_A); /* tick 1 of beat 1 */
    tick(BTN_UP);
    for (unsigned t = 2; t <= 240; t++) tick(t % 15 == 1 ? BTN_UP : 0);
    expect_label("Perfect time! 16 of 16");

    hoof_studio_open(&game);
    tick(BTN_A);
    for (unsigned t = 1; t <= 240; t++) tick(0);
    expect_label("Performance complete"); /* no claps: the usual finish */
}

int main(void)
{
    clap_along();
    drum_desk();
    duet_loop();
    rest_and_attendance();
    single_cast_and_public_playback();
    tracing_phrase();
    puts("Hoof Studio: drum editor, kit solo, line loop, isolated harmony, concert, clap along, jukebox and tracing song passed");
    return 0;
}
