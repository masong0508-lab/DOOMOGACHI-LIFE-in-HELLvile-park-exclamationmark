#include "studio.h"
#include "voice.h"
#include "controls.h"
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
typedef enum { STOPPED, SONG, LINE_LOOP, KIT_LOOP } Transport;
#ifdef DOOMO_PLATFORM_DC
#define LOOP_BUTTON (BTN_Y | BTN_SELECT)
#define LOOP_KEY "Y"
#else
#define LOOP_BUTTON BTN_SELECT
#define LOOP_KEY "SELECT"
#endif
static char names[2][6]={"Riley","Jules"};
static const HoofProfile *cast_profiles;
static const char *const notes[] = {"C", "D", "E", "F", "G", "A", "B"};
static const char *const tempos[] = {"90 BPM", "100 BPM", "120 BPM", "150 BPM"};
static const char *const backing[] = {"A cappella", "Harp", "Bass + kit", "Harp + kit"};
static const char *const sections[] = {"I", "II", "III", "IV"};
static const char *const titles[] = {"HOUSEHOLD STUDIO", "PARK BANDSTAND", "PARK JUKEBOX"};
static struct {
    HoofMusicPlace place;
    unsigned line, row, beat, tick, available, singing, pose;
    Transport transport;
    unsigned solo; /* 0 for the choir, 1 or 2 for a cast slot. */
    int finished;
    int kit_open;
    unsigned cursor, audition_tick, audition_hit;
    /* Clap along at the bandstand: claps and hits this concert, the beats
     * already counted (one bit per beat of the song) and a short flash. */
    unsigned claps, hits, claimed, clap_flash, clap_good;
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
    desk.transport = STOPPED;
    desk.solo = 0;
    desk.singing = 0;
    desk.audition_tick = 4;
}

void hoof_studio_open(const HoofSlice *s)
{
    cast_profiles=s->profile;
    for (unsigned i=0;i<2;++i) hoof_short_name(&s->profile[i],i,names[i]);
    desk.place = hoof_music_place(s);
    desk.row = desk.line = desk.beat = desk.tick = desk.finished = 0;
    desk.kit_open = 0;
    hoof_studio_stop();
    hoof_platform_logf("Hoof: music open %s", titles[desk.place]);
}

static void log_mix(const HoofScore *song)
{
    hoof_platform_logf("Hoof: line loop %u / %s", desk.line + 1,
                       desk.solo ? names[song->cast[desk.solo - 1]] : "Choir");
}

static void play(const HoofSlice *s, Transport transport)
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
    desk.transport = transport;
    desk.finished = desk.beat = desk.tick = 0;
    desk.claps = desk.hits = desk.claimed = desk.clap_flash = 0;
    if (transport == LINE_LOOP) log_mix(song);
    else desk.line = 0;
}

static void change_voice(const HoofScore *s, int delta)
{
    unsigned voices = desk.available & s->singers[desk.line];
    if (!voices) return;
    do {
        desk.solo = ((int)desk.solo + delta + 3) % 3;
    } while (desk.solo && !(voices & (1u << (desk.solo - 1))));
    log_mix(s);
}

static void sound(const HoofScore *s)
{
    /* Advance before emitting the next onset, so the HUD continues to name
     * the word it just played through the last tick of its beat. */
    if (desk.tick == hoof_score_beat_ticks(s)) {
        desk.tick = 0;
        if (++desk.beat == HOOF_BEATS) {
            desk.beat = 0;
            if (desk.transport == SONG && ++desk.line == HOOF_LINES) {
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
    if (desk.transport == KIT_LOOP) {
        HoofTone drum = hoof_score_drum_tone(hoof_score_drum(s, desk.line, desk.beat), desk.tick);
        plat_tone(3, drum.hz, drum.vol, drum.wave);
        ++desk.tick;
        return;
    }
    HoofChord chord;
    hoof_score_chord(s, desk.line, desk.beat, desk.tick, desk.available, &chord);
    /* Isolate the part after arranging the chord. Removing the lead before
     * arranging would promote the harmony singer to the melody. */
    if (desk.solo) {
        unsigned slot = desk.solo - 1;
        chord.singers &= 1u << slot;
        for (unsigned ch = 0; ch < 4; ch++)
            if (ch != slot) chord.tone[ch] = (HoofTone){0};
    }
    for (unsigned i=0;i<2;++i)
        chord.tone[i]=hoof_voice(&cast_profiles[s->cast[i]],chord.tone[i],desk.tick);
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

static void change(HoofSlice *game, int delta)
{
    HoofScore *s = &game->score;
    switch (desk.row) {
    case ROOT:    cycle(&s->root[desk.line], delta, 7); break;
    case PHRASE:  s->lyric[desk.line] = (uint8_t)hoof_score_cycle_phrase(s->lyric[desk.line], delta, game->watch_signature); break;
    case SINGERS: cycle(&s->singers[desk.line], delta, 4); break;
    case TEMPO:   cycle(&s->tempo, delta, 4); break;
    case BACKING: cycle(&s->backing, delta, 4); break;
    case LEAD:    s->cast[0] ^= 1; s->cast[1] ^= 1; break;
    }
}

static void kit_input(HoofScore *s, uint32_t pressed)
{
    if (pressed & BTN_B) {
        hoof_studio_stop();
        desk.kit_open = 0;
        return;
    }
    if (pressed & BTN_A) {
        if (desk.transport == KIT_LOOP) { hoof_studio_stop(); return; }
        desk.transport = KIT_LOOP;
        desk.beat = desk.tick = 0;
        hoof_platform_logf("Hoof: drum loop line=%u", desk.line + 1);
    } else if (pressed & (BTN_L | BTN_R)) {
        unsigned step = pressed & BTN_L ? HOOF_LINES - 1 : 1;
        desk.line = (desk.line + step) % HOOF_LINES;
        desk.beat = desk.tick = 0;
        if (desk.transport == STOPPED) hoof_studio_stop();
    } else if (pressed & (BTN_LEFT | BTN_RIGHT)) {
        unsigned step = pressed & BTN_LEFT ? HOOF_BEATS - 1 : 1;
        desk.cursor = (desk.cursor + step) % HOOF_BEATS;
    } else if (pressed & (BTN_UP | BTN_DOWN)) {
        unsigned hit = hoof_score_drum(s, desk.line, desk.cursor);
        hit = (hit + (pressed & BTN_UP ? 1u : 3u)) % 4u;
        hoof_score_set_drum(s, desk.line, desk.cursor, hit);
        if (desk.transport == STOPPED) {
            desk.audition_hit = hit;
            desk.audition_tick = 0;
        }
    }
    if (desk.transport == KIT_LOOP) {
        sound(s);
    } else if (desk.audition_tick <= 3) {
        HoofTone drum = hoof_score_drum_tone(desk.audition_hit, desk.audition_tick++);
        plat_tone(3, drum.hz, drum.vol, drum.wave);
    }
}

/* A clap counts when it lands within a quarter beat of an onset: just
 * after the beat that is playing, or just before the next one. Each beat
 * of the song counts once. Returns 1 on the beat. */
static int clap(const HoofScore *s)
{
    unsigned ticks = hoof_score_beat_ticks(s), window = ticks / 4 ? ticks / 4 : 1;
    unsigned at = desk.line * HOOF_BEATS + desk.beat;
    int good = 0;
    if (desk.tick <= window) good = 1;
    else if (desk.tick + window >= ticks && at + 1 < HOOF_LINES * HOOF_BEATS) { good = 1; ++at; }
    desk.claps++;
    if (good && !(desk.claimed & (1u << at))) {
        desk.claimed |= 1u << at;
        desk.hits++;
    } else good = 0;
    desk.clap_flash = 6;
    desk.clap_good = (unsigned)good;
    hoof_platform_logf("Hoof: clap %s %u/%u", good ? "on beat" : "off beat", desk.hits, desk.claps);
    return good;
}

int hoof_studio_input(HoofSlice *s, uint32_t pressed)
{
    int clapped = 0;
    if (desk.clap_flash) desk.clap_flash--;
    if (desk.kit_open) { kit_input(&s->score, pressed); return 1; }
    if (pressed & BTN_B) { hoof_studio_stop(); return 0; }
    if (pressed & BTN_A) {
        if (desk.transport != STOPPED) { hoof_studio_stop(); return 1; }
        if (desk.place == HOOF_STUDIO && desk.row == BACKING) {
            desk.kit_open = 1;
            desk.cursor = 0;
            hoof_platform_log("Hoof: drum kit open");
            return 1;
        }
        play(s, SONG);
    } else if (desk.transport == STOPPED && desk.place == HOOF_STUDIO && (pressed & LOOP_BUTTON)) {
        play(s, LINE_LOOP);
    } else if (desk.transport == LINE_LOOP) {
        if (pressed & BTN_LEFT) change_voice(&s->score, -1);
        else if (pressed & BTN_RIGHT) change_voice(&s->score, 1);
    } else if (desk.transport == SONG && desk.place == HOOF_BANDSTAND && (pressed & BTN_UP)) {
        clap(&s->score);
        clapped = 1;
    }
    if (desk.transport != STOPPED) {
        sound(&s->score);
        if (clapped && desk.transport != STOPPED) {
            /* A short snare on the drum channel; the next tick resumes the band. */
            HoofTone t = hoof_score_drum_tone(HOOF_DRUM_SNARE, 0);
            plat_tone(3, t.hz, t.vol, t.wave);
        }
        if (desk.finished && hoof_call_performance(s,desk.available))
            hoof_platform_log("Hoof: night call copied");
    }
    else if (desk.place == HOOF_STUDIO) {
        if (pressed & BTN_L) desk.line = (desk.line + HOOF_LINES - 1) % HOOF_LINES;
        else if (pressed & BTN_R) desk.line = (desk.line + 1) % HOOF_LINES;
        else if (pressed & BTN_UP) desk.row = (desk.row + ROWS - 1) % ROWS;
        else if (pressed & BTN_DOWN) desk.row = (desk.row + 1) % ROWS;
        else if (pressed & BTN_LEFT) change(s, -1);
        else if (pressed & BTN_RIGHT) change(s, 1);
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
        if (desk.transport == LINE_LOOP && !(desk.available & (1u << slot)))
            plat_text(cx-12,floor-24,"Away",MINT);
        else plat_image(cx-8,floor-24-rise,portraits[id],1,0,0);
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
        int active = desk.transport != STOPPED && b == desk.beat;
        plat_rect(x,117,55,15,active ? MINT : TEAL);
        plat_text(x+4,121,hoof_score_word(phrase,b),active ? INK : CREAM);
    }
}

static void drum_icon(int x, int y, unsigned hit, uint8_t ink)
{
    switch (hit) {
    case HOOF_DRUM_KICK:
        plat_rect(x-7,y-7,14,14,ink);
        plat_rect(x-10,y-4,20,8,ink);
        plat_rect(x-7,y+7,2,3,ink);
        plat_rect(x+5,y+7,2,3,ink);
        break;
    case HOOF_DRUM_SNARE:
        plat_rect(x-11,y-4,22,2,ink);
        plat_rect(x-9,y-1,18,6,ink);
        plat_rect(x-11,y+6,22,2,ink);
        break;
    case HOOF_DRUM_HAT:
        plat_rect(x-2,y-6,4,3,ink);
        plat_rect(x-8,y-3,16,2,ink);
        plat_rect(x-12,y,24,2,ink);
        plat_rect(x,y+2,1,7,ink);
        break;
    default:
        plat_rect(x-6,y,12,2,ink);
        break;
    }
}

static void kit_draw(const HoofScore *s, const char *notice)
{
    static const char *const numbers[] = {"1","2","3","4"};
    static const char *const hits[] = {"Rest","Kick","Snare","Hi-hat"};
    int playing = desk.transport == KIT_LOOP;
    plat_clear(INK);
    plat_rect(0,0,240,2,MINT);
    plat_text(7,8,"DRUM KIT",CREAM);
    plat_text(177,8,tempos[s->tempo],MINT);
    tabs();
    for (unsigned beat = 0; beat < HOOF_BEATS; ++beat) {
        int x = 6 + (int)beat*57, selected = desk.cursor == beat;
        uint8_t ink = selected ? INK : CREAM;
        unsigned hit = hoof_score_drum(s,desk.line,beat);
        plat_rect(x,43,55,59,selected ? CREAM : PLUM);
        plat_text(x+5,48,numbers[beat],ink);
        drum_icon(x+27,70,hit,ink);
        plat_text(x+7,87,hits[hit],ink);
        if (playing && desk.beat == beat) plat_rect(x,104,55,4,GOLD);
    }
    plat_text(7,115,s->backing >= 2 ? "Song backing" : "Kit muted in",MINT);
    plat_text(91,115,backing[s->backing],CREAM);
    plat_text(7,136,notice ? notice : "Left/right Beat   Up/down Hit",notice ? GOLD : MINT);
    plat_text(7,149,playing ? HOOF_A_KEY " Stop   " HOOF_LINE_KEYS " Line   " HOOF_B_KEY " Back" :
                              HOOF_A_KEY " Loop kit   " HOOF_LINE_KEYS " Line   " HOOF_B_KEY " Back",CREAM);
}

void hoof_studio_draw(const HoofSlice *game, const DoomoImage *const portraits[2], const char *notice)
{
    const HoofScore *s = &game->score;
    if (desk.kit_open) { kit_draw(s, notice); return; }
    int playing = desk.transport != STOPPED;
    int looping = desk.transport == LINE_LOOP;
    int editing = desk.place == HOOF_STUDIO && !playing;
    unsigned voices = desk.available & s->singers[desk.line];
    plat_clear(INK);
    plat_rect(0,0,240,2,MINT);
    plat_text(7,8,titles[desk.place],CREAM);
    const char *status = looping ? "LINE LOOP" : playing ? "ON AIR" : editing ? "START Save" : "FIELD SONG";
    plat_text(170,8,status,playing ? GOLD : MINT);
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
        const char *label = desk.finished ? "Encore?" : playing ? "Singing" : "Score";
        const char *value = cast_text(s);
        if (looping) {
            label = desk.solo ? "Solo" : "Choir";
            if (desk.solo) value = names[s->cast[desk.solo - 1]];
            else if (!voices) value = s->singers[desk.line] ? "Cast away" : "Vocal rest";
            else if (voices != 3) value = names[s->cast[voices == 2]];
        }
        plat_text(9,105,label,MINT);
        plat_text(63,105,value,CREAM);
        plat_text(162,105,tempos[s->tempo],GOLD);
    }
    lyrics(s);
    if (desk.place == HOOF_BANDSTAND && desk.clap_flash)
        plat_text(105,44,desk.clap_good ? "CLAP!" : "clap",desk.clap_good ? GOLD : MINT);
    char claps[32];
    const char *done = "Performance complete";
    if (desk.claps) {
        /* "On the beat: 9 of 16" without stdio, for every port. */
        static const char *const lead[] = {"On the beat: ", "Crowd claps along: ", "Perfect time! "};
        const unsigned total = HOOF_LINES * HOOF_BEATS;
        unsigned which = desk.hits == total ? 2 : desk.hits * 4 >= total * 3 ? 1 : 0, n = 0;
        for (const char *c = lead[which]; *c; ) claps[n++] = *c++;
        if (desk.hits >= 10) claps[n++] = (char)('0' + desk.hits / 10);
        claps[n++] = (char)('0' + desk.hits % 10);
        for (const char *c = " of 16"; *c; ) claps[n++] = *c++;
        claps[n] = 0;
        done = claps;
    }
    if (notice) plat_text(7,137,notice,GOLD);
    else if (editing) plat_text(7,137,"Up/down Row Left/right Edit " HOOF_LINE_KEYS " Line",MINT);
    else if (looping) {
        if (!voices) plat_text(7,137,s->backing ? "Backing only" : "Four silent beats",MINT);
    } else plat_text(7,137,desk.finished && game->call.stage == HOOF_CALL_REQUESTED ? "No sung line. Add a voice at home." :
                   desk.finished && game->call.stage == HOOF_CALL_SCORED ? "Call copied. Switch escort at home." :
                   desk.finished ? done :
                   desk.place == HOOF_BANDSTAND ? "Public concert / four passages" :
                   desk.place == HOOF_STUDIO ? "Rehearsal / looping" : "Songbook playback / looping",MINT);
    if (editing) plat_text(7,149,desk.row == BACKING ?
                           HOOF_A_KEY " Drum kit   " LOOP_KEY " Loop line   " HOOF_B_KEY " Back" :
                           HOOF_A_KEY " Song    " LOOP_KEY " Loop line    " HOOF_B_KEY " Back",CREAM);
    else if (looping && voices) plat_text(7,149,"Left/right Voice    " HOOF_A_KEY " Stop    " HOOF_B_KEY " Back",CREAM);
    else if (playing && desk.place == HOOF_BANDSTAND && !looping)
        plat_text(7,149,HOOF_A_KEY " Stop   Up Clap along   " HOOF_B_KEY " Back",CREAM);
    else plat_text(7,149,playing ? HOOF_A_KEY " Stop     " HOOF_B_KEY " Back" :
                                   HOOF_A_KEY " Play     " HOOF_B_KEY " Back",CREAM);
}
