#include "studio.h"
#include "score.h"
#include "hoof_platform.h"
#include "../prototype/rehearsal.h"
#include "doomo/input.h"
#include "doomo/palette.h"

#define INK PAL_RAMP(RAMP_SKY, 1)
#define CREAM PAL_UI_CREAM
#define MINT PAL_RAMP(RAMP_MINT, 6)
#define TEAL PAL_RAMP(RAMP_MINT, 2)
#define DEEP PAL_RAMP(RAMP_VAPE, 1)
#define PLUM PAL_RAMP(RAMP_VAPE, 3)
#define PINK PAL_RAMP(RAMP_PASTEL_PINK, 5)
#define GOLD PAL_RAMP(RAMP_CANDY, 6)

enum { ROOT, PHRASE, SINGERS, TEMPO, BACKING, LEAD, ROWS };
static const char *const names[] = {"Riley", "Jules"};
static const char *const notes[] = {"C", "D", "E", "F", "G", "A", "B"};
static const char *const tempos[] = {"90 BPM", "100 BPM", "120 BPM", "150 BPM"};
static const char *const backing[] = {"A cappella", "Harp", "Bass + kit", "Harp + kit"};
static const char *const sections[] = {"I", "II", "III", "IV"};
static const char *const titles[] = {"HOUSEHOLD STUDIO", "PARK BANDSTAND", "PARK JUKEBOX"};
static struct {
    HoofMusicPlace place;
    unsigned line, row, beat, tick, available, singing, pose;
    int playing, finished;
} desk;

HoofMusicPlace hoof_music_place(const HoofSlice *s)
{
    if (hoof_slice_near(s) == HOOF_PLACE_HOME) return HOOF_STUDIO;
    int dx = (int)s->x - HOOF_BANDSTAND_X;
    int dy = (int)s->y - HOOF_BANDSTAND_Y;
    if (dx >= -48 && dx <= 48 && dy >= -40 && dy <= 40) return HOOF_BANDSTAND;
    return HOOF_JUKEBOX;
}

void hoof_studio_stop(void)
{
    for (unsigned ch = 0; ch < 4; ch++) plat_tone(ch, 0, 0, 0);
    desk.playing = 0;
    desk.singing = 0;
}

void hoof_studio_open(const HoofSlice *s)
{
    desk.place = hoof_music_place(s);
    desk.row = desk.line = desk.beat = desk.tick = desk.finished = 0;
    hoof_studio_stop();
    hoof_platform_logf("Hoof: music open %s", titles[desk.place]);
}

static void play(const HoofSlice *s)
{
    const HoofScore *song = &s->score;
    const uint32_t cast[] = {s->people[song->cast[0]].traits.id, s->people[song->cast[1]].traits.id};
    uint32_t present = 0;
    if (desk.place == HOOF_STUDIO) {
        (void)hoof_home_rehearsal(&s->world, s->people, HOOF_SLICE_PEOPLE, cast, 2, 3, &present);
    } else {
        /* The jukebox plays the stored arrangement. The bandstand invites the
         * two living residents into their assigned roles for the performance. */
        for (unsigned i = 0; i < 2; i++)
            if (desk.place == HOOF_JUKEBOX || s->people[song->cast[i]].age.reserve)
                present |= 1u << i;
    }
    desk.available = present;
    desk.playing = 1;
    desk.finished = desk.line = desk.beat = desk.tick = 0;
}

static void sound(const HoofScore *s)
{
    /* Advance before emitting the next onset, so the HUD continues to name
     * the word it just played through the last tick of its beat. */
    if (desk.tick == hoof_score_beat_ticks(s)) {
        desk.tick = 0;
        if (++desk.beat == HOOF_BEATS) {
            desk.beat = 0;
            if (++desk.line == HOOF_LINES) {
                desk.line = 0;
                if (desk.place == HOOF_BANDSTAND) {
                    hoof_studio_stop();
                    desk.finished = 1;
                    hoof_platform_log("Hoof: bandstand performance complete");
                    return;
                }
            }
        }
    }
    HoofChord chord;
    hoof_score_chord(s, desk.line, desk.beat, desk.tick, desk.available, &chord);
    desk.singing = chord.singers;
    desk.pose = desk.tick < hoof_score_beat_ticks(s) / 2;
    for (unsigned ch = 0; ch < 4; ch++)
        plat_tone(ch, chord.tone[ch].hz, chord.tone[ch].vol, chord.tone[ch].wave);
    if (!desk.tick && !desk.beat)
        hoof_platform_logf("Hoof: music line=%u singers=%u notes=%u,%u", desk.line + 1,
                           desk.singing, chord.tone[0].hz, chord.tone[1].hz);
    desk.tick++;
}

static void cycle(uint8_t *value, int delta, int count)
{
    *value = (uint8_t)((*value + delta + count) % count);
}

static void change(HoofScore *s, int delta)
{
    switch (desk.row) {
    case ROOT:    cycle(&s->root[desk.line], delta, 7); break;
    case PHRASE:  cycle(&s->lyric[desk.line], delta, HOOF_PHRASES); break;
    case SINGERS: cycle(&s->singers[desk.line], delta, 4); break;
    case TEMPO:   cycle(&s->tempo, delta, 4); break;
    case BACKING: cycle(&s->backing, delta, 4); break;
    case LEAD:    s->cast[0] ^= 1; s->cast[1] ^= 1; break;
    }
}

int hoof_studio_input(HoofSlice *s, uint32_t pressed)
{
    if (pressed & BTN_B) { hoof_studio_stop(); return 0; }
    if (pressed & BTN_A) {
        if (desk.playing) { hoof_studio_stop(); return 1; }
        play(s);
    }
    if (desk.playing) sound(&s->score);
    else if (desk.place == HOOF_STUDIO) {
        if (pressed & BTN_L) desk.line = (desk.line + HOOF_LINES - 1) % HOOF_LINES;
        else if (pressed & BTN_R) desk.line = (desk.line + 1) % HOOF_LINES;
        else if (pressed & BTN_UP) desk.row = (desk.row + ROWS - 1) % ROWS;
        else if (pressed & BTN_DOWN) desk.row = (desk.row + 1) % ROWS;
        else if (pressed & BTN_LEFT) change(&s->score, -1);
        else if (pressed & BTN_RIGHT) change(&s->score, 1);
    }
    return 1;
}

static void note(int x, int y, uint8_t color)
{
    plat_rect(x+3,y,1,6,color);
    plat_rect(x+4,y,3,2,color);
    plat_rect(x,y+5,4,3,color);
}

static void tabs(void)
{
    for (unsigned i = 0; i < HOOF_LINES; i++) {
        int x = 6 + (int)i * 57;
        plat_rect(x,22,55,13,i == desk.line ? GOLD : TEAL);
        plat_text(x+3,25,"LINE",i == desk.line ? INK : CREAM);
        plat_text(x+35,25,sections[i],i == desk.line ? INK : CREAM);
    }
}

static const char *cast_text(const HoofScore *s)
{
    switch (s->singers[desk.line]) {
    case 0: return "Rest";
    case 1: return names[s->cast[0]];
    case 2: return names[s->cast[1]];
    default: return "Duet";
    }
}

static void performers(const HoofScore *s, const DoomoImage *const portraits[2], int x, int w,
                       int top, int floor)
{
    plat_rect(x,top,w,floor-top+17,DEEP);
    plat_rect(x,top,w,3,PINK);
    plat_rect(x,top+3,4,floor-top-3,PLUM);
    plat_rect(x+w-4,top+3,4,floor-top-3,PLUM);
    for (int i=0; i<4; i++) plat_rect(x+w*(i*2+1)/8-2,top+4,4,2,GOLD);
    plat_rect(x,floor,w,2,GOLD);
    plat_rect(x,floor+2,w,15,PLUM);
    for (unsigned slot=0; slot<2; slot++) {
        int cx = x + w * (int)(slot * 2 + 1) / 4;
        unsigned id = s->cast[slot];
        int voiced = (desk.singing & (1u << slot)) != 0;
        int rise = voiced && desk.pose ? 2 : 0;
        plat_rect(cx-8,floor-2,16,2,INK);
        plat_image(cx-8,floor-24-rise,portraits[id],1,0,0);
        plat_rect(cx+9,floor-13,1,12,MINT);
        plat_rect(cx+7,floor-14,4,3,CREAM);
        if (voiced) note(cx+9,floor-29-rise,GOLD);
        plat_text(cx-15,floor+5,names[id],voiced ? GOLD : CREAM);
    }
}

static void lyrics(const HoofScore *s)
{
    unsigned phrase = s->lyric[desk.line];
    for (unsigned b=0; b<HOOF_BEATS; b++) {
        int x = 6 + (int)b*57;
        int active = desk.playing && b == desk.beat;
        plat_rect(x,117,55,15,active ? MINT : TEAL);
        plat_text(x+4,121,hoof_score_word(phrase,b),active ? INK : CREAM);
    }
}

void hoof_studio_draw(const HoofSlice *game, const DoomoImage *const portraits[2], const char *notice)
{
    const HoofScore *s = &game->score;
    int editing = desk.place == HOOF_STUDIO && !desk.playing;
    plat_clear(INK);
    plat_rect(0,0,240,2,MINT);
    plat_text(7,8,titles[desk.place],CREAM);
    plat_text(170,8,desk.playing ? "ON AIR" : "FIELD SONG",desk.playing ? GOLD : MINT);
    tabs();
    if (editing) {
        const char *values[ROWS] = {notes[s->root[desk.line]], hoof_score_word(s->lyric[desk.line],0),
                                     cast_text(s), tempos[s->tempo], backing[s->backing], names[s->cast[0]]};
        static const char *const labels[] = {"Root","Words","Choir","Tempo","Band","Lead"};
        for (unsigned i=0; i<ROWS; i++) {
            int y = 39 + (int)i*12, selected = i == desk.row;
            plat_rect(6,y,128,12,selected ? CREAM : DEEP);
            plat_text(9,y+2,labels[i],selected ? TEAL : MINT);
            plat_text(49,y+2,values[i],selected ? INK : CREAM);
        }
        performers(s,portraits,139,95,40,93);
    } else {
        performers(s,portraits,6,226,39,83);
        plat_text(9,105,desk.finished ? "Encore?" : desk.playing ? "Singing" : "Score",MINT);
        plat_text(63,105,cast_text(s),CREAM);
        plat_text(162,105,tempos[s->tempo],GOLD);
    }
    lyrics(s);
    if (notice) plat_text(7,137,notice,GOLD);
    else if (editing) plat_text(7,137,"Up/down Row   Left/right Change",MINT);
    else plat_text(7,137,desk.finished ? "Performance complete" :
                   desk.place == HOOF_BANDSTAND ? "Public concert / four passages" :
                   desk.place == HOOF_STUDIO ? "Rehearsal / looping" : "Songbook playback / looping",MINT);
    if (editing) plat_text(7,149,"L/R Line  A Play  B Back  START Save",CREAM);
    else plat_text(7,149,desk.playing ? "A Stop     B Back" : "A Play     B Back",CREAM);
}
