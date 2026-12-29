/* harness.c - headless libmgba test harness for the BOREagotchi GBA ROM
 * (owner: gba).
 *
 *   gba/build/harness ROM.gba [--script FILE] [--shots DIR] [--save FILE]
 *                     [--frames N] [--scale S] [--fail-on-stub] [--quiet]
 *                     [--nm NMFILE]   (arm-none-eabi-nm -n output, for profile; a
 *                                      NAME.ovl next to NAME.nm names the IWRAM
 *                                      overlay slot by group, see load_nm)
 *                     [--no-fps-gates] (expect-fps reports, never fails)
 *                     [--record-rgb FILE] (240x160 RGB24, every hardware
 *                                         refresh at 16777216/280896 Hz)
 *                     [--sync-keys] (with --nm: clear the VBlank key latch
 *                                    at sync-on tick boundaries for parity)
 *                     [--require-vblank-flips] (vhash-seq rejects frames
 *                                               published during scanout)
 *                     [--check-tears] (fails when a picture changes while it
 *                                      is on screen; see tear_frame)
 *                     [--check-mix] (with --nm: every byte of mixed sound
 *                                    against a plain mixer; see mix_check)
 *
 * Runs the ROM in mGBA (no BIOS needed: HLE), feeds scripted input, prints
 * the ROM's mGBA debug log (plat_log) to stdout and writes PNG screenshots.
 *
 * Script format (same as the core native runner, one command per line,
 * '#' comments). Times are LOGIC TICKS (30 Hz doomo_frame calls): the
 * harness reads the ROM's tick counter from the mailbox at 0x02000000, so
 * scripts behave the same however fast the ROM renders.
 *   wait N              run N ticks
 *   wait-boot N MAX     run N ticks with an explicit 3600..7200-frame
 *                       no-tick boot limit; normal runtime limit unchanged
 *   press BTN [BTN..]   press and release (held until the ROM sampled it)
 *   hold BTN [BTN..] N  hold for N ticks, then release
 *   down BTN [BTN..]    press and keep held       (GBA harness extension)
 *   release [BTN..]     release (all if no button given)
 *   breach-view X Y DEG place the player in a Breach for a repeatable shot
 *   shot NAME           write SHOTS/NAME.png
 *   log TEXT            echo TEXT
 *   frames N            run N raw 60 Hz video frames  (extension)
 *   expect-log TEXT     fail unless TEXT appeared in the debug log so far
 *   expect-scene NAME   checked against "scene: NAME" log lines if the core
 *                       prints them; otherwise only a warning
 *   type "..."          not supported on GBA (warning)
 *   story-welcome-home  fixture: grant the saved Chapter 1 creation milestone
 *   tips on|off         (CL4) let the first-time tip cards show in this run
 *                       (off by default: the mailbox's test_flags)
 *   audio-reset         start a new audio measurement      (extension)
 *   audio [X LABEL]     print the audio peak-to-peak since audio-reset
 *   expect-audio MIN [LABEL]  fail unless peak-to-peak >= MIN (16-bit)
 *   fps [LABEL]         print logic ticks/s and drawn frames/s since the
 *                       previous "fps", and the average / worst CPU work
 *                       of a drawn tick in ms (extension); LABEL (and
 *                       log's TEXT) is the whole rest of the line; then
 *                       (SA2) "harness: gaps LABEL: ..." the presented
 *                       frames by vblanks taken (2 = 30 fps, 3 = 50 ms)
 *   expect-fps MIN [LABEL]  fps that fails below MIN drawn frames/s
 *   expect-logic MIN [LABEL]  (SP8) fail unless the window the last fps /
 *                       expect-fps line measured ran >= MIN logic ticks/s
 *   expect-2x2 X Y W H MIN MAX [LABEL]  (SP8) count the 2x2 pixel blocks
 *                       (even X, Y) of the rect on screen that are not one
 *                       colour; fail unless MIN <= count <= MAX (an
 *                       enlarged picture: 0)
 *   expect-gap MS       (Refresh) fail when a presented frame of the last
 *                       "fps" window took over MS ms (--no-fps-gates: reports)
 *   record off|on       pause / resume --record-rgb (tools/flicker_check.py)
 *   vhash [LABEL]       print the FNV-1a of the emulator's output frame
 *                       (240x160 as BGR555; display-mode independent).
 *                       The last frame presented, which depends on the
 *                       ROM's speed (catch-up ticks): for parity between
 *                       ROMs use vhash-seq
 *   vhash-seq N [LABEL] hash the frames of the next N logic ticks (the ROM
 *                       draws every tick meanwhile): a sequence digest plus
 *                       "TICK:HASH" per frame, TICK = the logic tick that
 *                       drew it (gba/tools/speedtable.py --compare); fails
 *                       unless every tick of the window gave one frame
 *   draw-all on | off  keep every logic tick drawn across commands (game
 *                       ROM). For exact replays, including scene loads;
 *                       not an ordinary FPS run. Default off. vhash-seq
 *                       restores this requested state after its window.
 *   sync on [TICK] | off  tick-exact waits (game ROM): the ROM holds at
 *                       the end of every wait, so keys and commands land on
 *                       the same tick in any ROM, however fast it draws;
 *                       the first hold is at absolute tick TICK (default:
 *                       the next tick)
 *   profile N           sample the PC over N instructions and print the
 *                       hottest functions (needs --nm, see below)
 *   opt ID VALUE        (SP8) game ROM: opt_set(ID, VALUE) (mailbox); fails
 *                       unless opt_get(ID) then reads VALUE
 *   save N / load N / expect-save N / verify N / save-must-fail N
 *                       the core's save_game / load_game / save_exists /
 *                       save_verify run inside the game ROM (mailbox
 *                       command, src/hcmd.c), like the native runner's
 *   town-fill SEED      game ROM: a worst-case free-play island (1000
 *                       random custom citizens, 2048 relationships)
 *   town-crc            game ROM: log + remember a CRC of the saved state
 *   expect-town-crc     fail unless the state's CRC equals the remembered
 *   scene NAME [ARG] / push NAME [ARG]
 *                       game ROM: scene_set / scene_push by name (mailbox)
 *   seed N              game ROM: doomo_town.seed = N, doomo_rng reseeded,
 *                       plat_entropy() pinned to N (the next town_new() is
 *                       reproducible, like the native runner's)
 *   expect-flag F [V]   fail unless story_flag(F) == V (default 1)
 *   expect-text TEXT    fail unless TEXT (<= 19 chars) is drawn by plat_text
 *                       within the next 90 ticks (stops at the first hit)
 *   story-fp [HEX]      print story_fingerprint(); with HEX, fail unless equal
 *   post CMD ARG        post mailbox command CMD (hcmd.c numbers) without
 *                       waiting, e.g. to "profile" a save while it runs
 *   latency BTN [MAX] [LABEL]  (M0) press-to-picture latency: press BTN
 *                       (held 2 ticks, like press) and count the video
 *                       frames until the output frame first differs from
 *                       the same ROM's frames without the press (a save
 *                       state replays the run unpressed first); prints
 *                       frames, ms and logic ticks, fails if nothing
 *                       changed within MAX video frames (default 120)
 * Buttons: A B L R START SELECT UP DOWN LEFT RIGHT, X (=SELECT+A),
 * Y (=SELECT+B).
 *
 * Exit status: 0 ok, 1 crash / hang / failed expectation / stub (with
 * --fail-on-stub), 2 usage or load error.
 * With --save FILE the 128 KB flash is backed by FILE (created if missing,
 * kept in sync while the ROM programs it, like a frontend's .sav), so
 * persistence can be tested across runs.
 */
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/config.h>
#include <mgba/core/interface.h>
#include <mgba-util/vfs.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/savedata.h>
#include <mgba/core/blip_buf.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include "png.h"

#define SCR_W 240
#define SCR_H 160
#define MAILBOX_ADDR 0x02000000u
#define MAILBOX_MAGIC 0x42474D44u   /* "DMGB" */

static struct mCore *core;
static color_t *video;
static int quiet;
static int fail_on_stub;
static int failed;
static int scale = 1;
static const char *shots_dir = ".";
/* env HARNESS_VHASH_SHOTS=1: vhash-seq also writes each hashed frame as
 * SHOTS/vh_TICK.png (to see which pixels differ between two ROMs) */
static int vhash_shots;
/* Optional raw RGB recording of actual scanouts, including repeated
 * frames. mGBA's video callback also covers runLoop/profile execution;
 * no game tick, frame skipping, or emulated timing is changed. */
static FILE *record_rgb;
static uint32_t record_frames;
static int record_paused;            /* script "record off" / "record on" */
/* --check-tears: the ROM draws into the page that is still on screen, above the beam (main.c gba_flip_race). Every
 * picture stays for two refreshes or more. One that lasts a single refresh was changed while it was shown if its last
 * rows are still those of the picture before it (drawn over too early), or if it is made of nothing but pixels of the
 * picture before it and of the one after it (pages changed too late). A fade has colours of its own everywhere. */
static int check_tears;
static uint32_t tear_pictures, tear_bad;
static color_t tear_page[3][SCR_W * SCR_H];
static uint32_t ticks(void);
static void tear_frame(const color_t *buffer, size_t stride)
{
    enum { LAST = SCR_W * (SCR_H - 16) };
    static int now, before = -1, run, spare = 2;
    int y, i, torn = run == 1 && before >= 0 && ticks();
    color_t *next = tear_page[spare];
    for (y = 0; y < SCR_H; y++) memcpy(next + y * SCR_W, buffer + (size_t)y * stride, SCR_W * sizeof(*next));
    if (tear_pictures && !memcmp(next, tear_page[now], sizeof(tear_page[0]))) { run++; return; }
    if (torn && memcmp(tear_page[now] + LAST, tear_page[before] + LAST, (SCR_W * SCR_H - LAST) * sizeof(*next)))
        for (i = 0; i < SCR_W * SCR_H && torn; i++)
            torn = tear_page[now][i] == tear_page[before][i] || tear_page[now][i] == next[i];
    if (torn && tear_bad++ < 12) fprintf(stderr, "harness: tick %u: a torn picture\n", (unsigned)ticks());
    tear_pictures++;
    i = before < 0 ? 1 : before;
    before = now;
    now = spare;
    spare = i;
    run = 1;
}

static void record_frame(struct mAVStream *stream, const color_t *buffer, size_t stride)
{
    uint8_t rgb[SCR_W * 3];
    int x, y;
    (void)stream;
    if (check_tears) tear_frame(buffer, stride);
    if (!record_rgb || record_paused || failed) return;
    for (y = 0; y < SCR_H; y++) {
        for (x = 0; x < SCR_W; x++) {
            uint32_t c = (uint32_t)buffer[y * stride + (size_t)x];
            uint8_t r = (uint8_t)c, g = (uint8_t)(c >> 8), b = (uint8_t)(c >> 16);
            rgb[x * 3] = r | (r >> 5);
            rgb[x * 3 + 1] = g | (g >> 5);
            rgb[x * 3 + 2] = b | (b >> 5);
        }
        if (fwrite(rgb, 1, sizeof rgb, record_rgb) != sizeof rgb) {
            fprintf(stderr, "harness: RGB recording write failed\n");
            failed = 1;
            return;
        }
    }
    record_frames++;
}
static struct mAVStream record_stream = { .postVideoFrame = record_frame };
static char *logbuf;
static size_t log_len, log_cap;
static char last_scene[64];
/* M0: set while latency() loads its save state back: mGBA replays the DMA
 * registers before their source addresses and logs "Invalid DMA source
 * address 0", which is not the ROM's doing (a replay from the state gives
 * the very same frames) */
static int state_loading;
#define SCENE_STACK_MAX 8
static char scene_stack[SCENE_STACK_MAX][64];   /* [0] is the scene underneath all pushes */
static int scene_depth;

/* ---------------------------------------------------------------------- */
static void log_append(const char *s)
{
    size_t n = strlen(s);
    if (log_len + n + 2 > log_cap) {
        log_cap = (log_len + n + 2) * 2 + 4096;
        logbuf = realloc(logbuf, log_cap);
        if (!logbuf) { perror("realloc"); exit(2); }
    }
    memcpy(logbuf + log_len, s, n);
    log_len += n;
    logbuf[log_len++] = '\n';
    logbuf[log_len] = 0;
}

static int scene_changed;       /* cover_check(): another scene's pages now */

static void on_log(struct mLogger *logger, int category, enum mLogLevel level,
                   const char *format, va_list args)
{
    char msg[1024];
    const char *cat = mLogCategoryName(category);
    (void)logger;
    vsnprintf(msg, sizeof(msg), format, args);
    if (cat && strcmp(cat, "GBA Debug") == 0) {
        log_append(msg);
        if (!quiet) printf("%s\n", msg);
        if (strncmp(msg, "scene: ", 7) == 0) {
            scene_changed = 1;
            /* "scene: set NAME" / "scene: push NAME" / "scene: pop NAME"
             * (scene.c): a small mirror of the core's scene stack, so
             * expect-scene sees the scene underneath after a pop */
            const char *p = msg + 7;
            size_t n;
            if (!strncmp(p, "set ", 4)) { p += 4; scene_depth = 0; }
            else if (!strncmp(p, "push ", 5)) p += 5;
            else if (!strncmp(p, "pop ", 4)) {
                if (scene_depth > 0) scene_depth--;
                strcpy(last_scene, scene_stack[scene_depth]);
                return;
            }
            n = strcspn(p, " \r\n");
            if (n >= sizeof(last_scene)) n = sizeof(last_scene) - 1;
            memcpy(last_scene, p, n);
            last_scene[n] = 0;
            if (scene_depth + 1 < SCENE_STACK_MAX) scene_depth++;
            strcpy(scene_stack[scene_depth], last_scene);
        }
        if (fail_on_stub && strncmp(msg, "STUB:", 5) == 0) {
            fprintf(stderr, "harness: stub ran: %s\n", msg);
            failed = 1;
        }
        if (strncmp(msg, "FATAL", 5) == 0) failed = 1;
        return;
    }
    if (state_loading && !(level & mLOG_FATAL)) return;   /* M0: latency's state reload */
    if (level & (mLOG_FATAL | mLOG_GAME_ERROR)) {
        fprintf(stderr, "harness: mGBA %s: %s\n", cat ? cat : "?", msg);
        if (strstr(msg, "invalid") || strstr(msg, "Invalid") ||
            strstr(msg, "illegal") || strstr(msg, "Illegal") ||
            (level & mLOG_FATAL)) {
            failed = 1;
        }
    } else if ((level & (mLOG_ERROR | mLOG_WARN)) && !quiet) {
        fprintf(stderr, "harness: mGBA %s: %s\n", cat ? cat : "?", msg);
    }
}

static struct mLogger logger = { .log = on_log, .filter = NULL };

/* ---------------------------------------------------------------------- */
static uint32_t ticks(void)
{
    if (core->busRead32(core, MAILBOX_ADDR) != MAILBOX_MAGIC) return 0;
    return core->busRead32(core, MAILBOX_ADDR + 4);
}

static uint32_t drawn(void)
{
    if (core->busRead32(core, MAILBOX_ADDR) != MAILBOX_MAGIC) return 0;
    return core->busRead32(core, MAILBOX_ADDR + 8);
}

/* video frames since reset, from mGBA's own counter (the harness may stop
 * inside a frame, see "sync") */
static uint32_t vframe_base;
static uint32_t vframes(void)
{
    return ((struct GBA *)core->board)->video.frameCounter - vframe_base;
}

static uint32_t keys;
/* (CL4) the ROM's test flags (mailbox +72, GbaMailbox.test_flags): every run
 * keeps the first-time tip cards off (PLAT_TEST_NO_TIPS) so scripts keep their
 * presses, unless the script says "tips on" */
#define MAILBOX_TEST_FLAGS (MAILBOX_ADDR + 72)
#define TEST_NO_TIPS 2u                 /* doomo/plat_ext.h PLAT_TEST_NO_TIPS */
static uint32_t test_flags = TEST_NO_TIPS;
static void tflags_sync(void)
{
    if (core->busRead32(core, MAILBOX_ADDR) == MAILBOX_MAGIC &&
        core->busRead32(core, MAILBOX_TEST_FLAGS) != test_flags)
        core->busWrite32(core, MAILBOX_TEST_FLAGS, test_flags);
}
static void run_frame(void);
static void wl_check(void);
static void gap_check(void);
static int worklog;             /* --worklog: one line per drawn frame (tick, CPU work ms) */

/* ---- "sync on" (G1): tick-exact scripts. The game ROM's loop waits at its
 * top while the mailbox's hold_at (+64) equals its tick count, running
 * posted commands (gba/src/hcmd.c gba_harness_hold); the harness moves
 * hold_at to the end of each wait and runs the CPU an event slice (under a
 * scanline) at a time until the ROM got there. Keys and commands then land
 * on the same tick in every ROM, however fast it draws, so two ROMs' frames
 * compare tick for tick (vhash-seq). Without sync, waits end on a video
 * frame and may overrun by a tick. */
#define MAILBOX_HOLD_AT (MAILBOX_ADDR + 64)
#define HOLD_NONE 0xFFFFFFFFu
static int sync_mode;
static int sync_keys;
static int draw_all_hold;       /* explicit replay state between hash windows */
static uint32_t key_latch_addr;
static uint32_t sync_tick;      /* the tick boundary the ROM is held at */
static int no_fps_gates;        /* --no-fps-gates: expect-fps only reports */
static int require_3d_floor;
static int require_vblank_flips;
static unsigned watched_flip_line, checked_flips, flip_line_min = 228u, flip_line_max;
static uint32_t floor_status_addr;
static int check_cover;         /* --check-cover: see cover_check() */
static uint32_t cover_addr;
static unsigned cover_frames, cover_bad, cover_holes;
static uint32_t r3d_stats_addr;
static uint32_t stay_test_addr; /* pn_stay_test: --check-panels */
static int check_panels;
static int check_mix;           /* --check-mix: see mix_check() */
static uint32_t mixer_addr;     /* gba_mixer (gba/src/audio_int.h) */
static double last_lps;         /* (SP8) logic ticks/s of the last fps window (expect-logic) */

/* mailbox command (game ROM, gba/src/hcmd.c): post, run frames until the
 * ROM clears it; 0 if it never answered */
#define HC_SAVE 1
#define HC_LOAD 2
#define HC_EXISTS 3
#define HC_TOWN_FILL 4
#define HC_TOWN_CRC 5
#define HC_VERIFY 6
#define HC_SCENE 7
#define HC_PUSH 8
/* gba/src/hcmd.h (story / house runner commands, SPEC R20) */
#define HC_SEED 9
#define HC_FLAG 10
#define HC_TEXT_ARM 11
#define HC_TEXT_HIT 12
#define HC_STORY_FP 13
/* --- H2: the house renderer (gba/src/room_int.h) --- */
#define HC_ROOM_PARITY 14
#define HC_ROOM_TEST 15
/* (SP8) "opt ID VALUE": opt_set(ID, VALUE) in the game ROM (hcmd.c) */
#define HC_OPT 17
#define HC_BREACH_VIEW 18
#define HC_WELCOME_HOME 19
static const char *golden_path;            /* --golden FILE (room-parity) */

/* "N HASH" line N of the room_ref golden; 0 if missing */
static int golden_hash(int index, uint32_t *out)
{
    FILE *f = golden_path ? fopen(golden_path, "r") : NULL;
    char line[128];
    int found = 0;
    if (!f) return 0;
    while (!found && fgets(line, sizeof(line), f)) {
        int i;
        unsigned v;
        if (line[0] != '#' && sscanf(line, "%d %x", &i, &v) == 2 && i == index) { *out = v; found = 1; }
    }
    fclose(f);
    return found;
}
/* --- end H2 --- */
/* the mailbox's 20-byte name argument (scene / push / expect-text) */
static void mailbox_name(const char *s)
{
    int i, n = (int)strlen(s);
    for (i = 0; i < 20; i++)
        core->busWrite8(core, MAILBOX_ADDR + 44 + (uint32_t)i, (uint8_t)(i < 19 && i < n ? s[i] : 0));
}

static int hcmd_silent;   /* expect-text's per-tick polls print nothing */
static int hcmd(uint32_t cmd, uint32_t arg, uint32_t *result)
{
    int n;
    if (core->busRead32(core, MAILBOX_ADDR) != MAILBOX_MAGIC) return 0;
    core->busWrite32(core, MAILBOX_ADDR + 20, arg);
    core->busWrite32(core, MAILBOX_ADDR + 16, cmd);
    for (n = 0; n < 60 * 60 && !failed; n++) {
        run_frame();
        if (core->busRead32(core, MAILBOX_ADDR + 16) == 0) {
            uint32_t cyc = core->busRead32(core, MAILBOX_ADDR + 28);
            *result = core->busRead32(core, MAILBOX_ADDR + 24);
            if (!hcmd_silent) printf("harness: command %u(%u) -> 0x%x in %.1f ms\n", (unsigned)cmd, (unsigned)arg,
                   (unsigned)*result, cyc / 16777.216);
            return 1;
        }
    }
    fprintf(stderr, "harness: command %u not answered (not the game ROM?)\n", (unsigned)cmd);
    return 0;
}

/* audio: drained every frame; peak-to-peak since "audio-reset" (the
 * output has a DC offset, silence is a flat line) */
static int aud_min = 32767, aud_max = -32768;
static uint32_t aud_samples;

static void drain_audio(void)
{
    static short buf[2 * 1024];
    blip_t *l = core->getAudioChannel(core, 0), *r = core->getAudioChannel(core, 1);
    int n, i;
    if (!l || !r) return;
    while ((n = blip_samples_avail(l)) > 0) {
        if (n > 1024) n = 1024;
        blip_read_samples(l, buf, n, 1);
        blip_read_samples(r, buf + 1, n, 1);
        for (i = 0; i < 2 * n; i++) {
            if (buf[i] < aud_min) aud_min = buf[i];
            if (buf[i] > aud_max) aud_max = buf[i];
        }
        aud_samples += (uint32_t)n;
    }
}

/* The sound effects' mixer (gba/src/mix.s). What the voices hold when a
 * refresh ends is what the VBlank interrupt mixes right after. With
 * --check-mix it is worked out here too, one sample at a time, and compared
 * with the ROM's bytes when the next refresh ends. */
#define MIX_SAMPLES 176
#define MIX_VOICES 4
#define MIX_BUF (MIX_VOICES * 24 + MIX_SAMPLES * 2)     /* GbaMixer: voice, sum, buf, playing */
#define MIX_PLAYING (MIX_BUF + 2 * MIX_SAMPLES)
static unsigned mix_frames, mix_loud, mix_most, mix_limit, mix_bad;

static void mix_check(void)
{
    static int want[MIX_SAMPLES];
    static uint32_t pos[MIX_VOICES], half, at_frame;    /* half: which was playing, 0 = nothing worked out */
    uint32_t playing, out, v;
    unsigned i, voices = 0;
    if (!check_mix) return;
    playing = core->busRead32(core, mixer_addr + MIX_PLAYING);
    if (half && playing == (half ^ 3u) && vframes() == at_frame + 1) {     /* (a profile runs on without us) */
        out = mixer_addr + MIX_BUF + (playing == 2 ? 0u : MIX_SAMPLES);
        for (i = 0; i < MIX_SAMPLES && (int8_t)core->busRead8(core, out + i) == want[i]; i++) ;
        for (v = 0; v < MIX_VOICES; v++) {
            uint32_t at = core->busRead32(core, mixer_addr + v * 24 + 4);
            if (at && at != pos[v]) i = 1000 + v;       /* (0: another sound since) */
        }
        mix_frames++;
        if (i != MIX_SAMPLES && mix_bad++ < 12)
            fprintf(stderr, "harness: tick %u: the mixer is wrong at %s %u\n", (unsigned)ticks(),
                    i >= 1000 ? "voice" : "sample", i % 1000);
    }
    /* interrupts off (IME): the refresh ended while a sound was being put into a voice, half of it is there */
    half = core->busRead16(core, 0x04000208u) & 1 ? playing : 0;
    at_frame = vframes();
    if (!half) return;
    memset(want, 0, sizeof want);
    for (v = 0; v < MIX_VOICES; v++) {
        uint32_t m = mixer_addr + v * 24, pcm = core->busRead32(core, m), step = core->busRead32(core, m + 8);
        uint32_t len = core->busRead32(core, m + 12);
        pos[v] = core->busRead32(core, m + 4);
        if (!core->busRead8(core, m + 21)) continue;
        voices++;
        for (i = 0; i < MIX_SAMPLES && pos[v] < len; i++, pos[v] += step)
            want[i] += (int8_t)core->busRead8(core, pcm + (pos[v] >> 12)) * (int)core->busRead8(core, m + 20);
    }
    for (i = 0; i < MIX_SAMPLES; i++) {
        want[i] >>= 4;
        if (want[i] > 127 || want[i] < -128) { want[i] = want[i] < 0 ? -128 : 127; mix_limit++; }
    }
    mix_loud += voices != 0;
    if (voices > mix_most) mix_most = voices;
}

/* to the end of the current video frame (vblank start), from wherever the
 * CPU is */
/* The fight view leaves out the pixels that the display's panels hide, and
 * those of walls and floors behind a character that stands right before the
 * eye. With --check-cover the ROM paints both in colour 0, which nothing
 * else in such a picture has: a page on the screen must have none of it. */
static void cover_check(void)
{
    uint32_t page;
    unsigned c, y, x, bad = 0, seen = 0, x0 = 0, row = 0;
    if (!check_cover) return;
    if (scene_changed) core->busWrite8(core, floor_status_addr, (uint8_t)(core->busRead8(core, floor_status_addr) & ~0x60u));
    scene_changed = 0;
    core->busWrite8(core, floor_status_addr, (uint8_t)(core->busRead8(core, floor_status_addr) | 0x80u));
    if ((core->busRead16(core, 0x04000000u) & 7u) != 4u) return;
    page = (core->busRead16(core, 0x04000000u) & 16u) ? 0xA000u : 0u;
    if (!(core->busRead8(core, floor_status_addr) & (page ? 64u : 32u))) return;
    page += 0x06000000u;
    for (c = 0; c < SCR_W / 4; c++)
        if (core->busRead8(core, cover_addr + c * 2) < core->busRead8(core, cover_addr + c * 2 + 1)) seen++;
    for (y = 0; y < SCR_H; y++)
        for (x = 0; x < SCR_W; x++)
            if (!core->busRead8(core, page + y * SCR_W + x) && !bad++) { x0 = x; row = y; }
    cover_frames += seen != 0;
    cover_holes += core->busRead16(core, r3d_stats_addr + 16) != 0;     /* R3DStats.holes */
    if (bad && cover_bad++ < 12)
        fprintf(stderr, "harness: tick %u: %u hidden pixels show, the first at %u,%u\n", (unsigned)ticks(), bad, x0, row);
}

static void run_frame(void)
{
    core->setKeys(core, keys);
    core->runFrame(core);
    tflags_sync();
    wl_check();
    gap_check();
    cover_check();
    mix_check();
    /* --check-panels: the ROM compares each panel it leaves in the page with the shown one (panel.c stay_check) */
    if (check_panels) core->busWrite32(core, stay_test_addr, 1);
    drain_audio();
}

/* First complete scanout after the loading window is removed. The top of
 * the district must already show scenery, even when logic takes several
 * refreshes to finish its next frame. Sample above the card and dialogue. */
static int map_revealed(void)
{
    int saw_card = 0, i, x, y;
    for (i = 0; i < 900; ++i) {
        run_frame();
        if (core->busRead16(core, 0x04000000u) & 0x2000u) {
            saw_card = 1;
        } else if (saw_card) {
            color_t first = video[32 * SCR_W + 16];
            int varied = 0, lit = 0;
            for (y = 32; y < 60; y += 2) {
                for (x = 16; x < SCR_W - 16; x += 2) {
                    uint32_t pixel = (uint32_t)video[y * SCR_W + x];
                    varied |= pixel != first;
                    /* The daylight island's rooftops have bright pixels. */
                    lit |= (pixel & 0x00808080u) != 0;
                }
            }
            if (varied && lit) return 1;
            fprintf(stderr, "harness: playfield is blank or dark on first scanout after loading\n");
            return 0;
        }
    }
    fprintf(stderr, "harness: loading card did not appear and clear in 900 refreshes\n");
    return 0;
}

/* one event slice (under a scanline) of CPU and video */
/* --worklog: the ROM's per-frame CPU work (mailbox sum / count), so the spike frames behind the
 * "max" of an fps line can be found: "harness: work TICK MS" */
static void wl_check(void)
{
    static uint32_t ws0, wn0;
    uint32_t ws, wn;
    if (!worklog) return;
    ws = core->busRead32(core, MAILBOX_ADDR + 32);
    wn = core->busRead32(core, MAILBOX_ADDR + 36);
    if (wn != wn0) {
        if (wn0) printf("harness: work %u %.1f\n", (unsigned)ticks(), (ws - ws0) / 16777.216);
        ws0 = ws;
        wn0 = wn;
    }
}

/* SA2: the vblanks each presented frame took (the mailbox's drawn count moves once video_flip() has
 * shown a frame) since the latest "fps": 2 = 30 fps, 3 = a 50 ms frame, 4+ = a visible hitch. The work
 * per tick does not tell this alone: a tick of 34-38 ms can still flip on its second vblank when it ends
 * inside the vblank lines. Printed after each fps line as "harness: gaps LABEL: ..." */
#define GAP_MAX 16
static uint32_t gap_h[GAP_MAX + 1], gap_v0, gap_d0, gap_worst, gap_worst_tick;
static int gap_on;
static double gap_last_ms;   /* Refresh: the worst frame of the last "fps" window, for expect-gap */
static void gap_check(void)
{
    uint32_t d = drawn(), v;
    if (d == gap_d0) return;
    v = vframes();
    if (gap_on && d == gap_d0 + 1) {
        uint32_t g = v - gap_v0;
        gap_h[g > GAP_MAX ? GAP_MAX : g]++;
        if (g > gap_worst) { gap_worst = g; gap_worst_tick = ticks(); }
    }
    gap_d0 = d;
    gap_v0 = v;
    gap_on = 1;
}
static void gap_reset(void)
{
    memset(gap_h, 0, sizeof(gap_h));
    gap_worst = gap_worst_tick = 0;
}

static void run_slice(void)
{
    uint32_t fc = vframes();
    core->setKeys(core, keys);
    core->runLoop(core);
    tflags_sync();
    wl_check();
    gap_check();
    if (vframes() != fc) { cover_check(); mix_check(); drain_audio(); }
}

static void sync_release(uint32_t target)
{
    /* A real tap must survive VBlank in the game's latch. A tick-exact
     * parity script instead supplies the input for the NEXT logic tick:
     * a held key from before this boundary must not leak through release.
     * Otherwise a different draw cost can add a movement tick. */
    if (sync_keys) core->busWrite32(core, key_latch_addr, 0);
    core->busWrite32(core, MAILBOX_HOLD_AT, target);
}

/* sync mode: release the hold and run until the ROM holds again after
 * `target` ticks (hang detection: 20 s) */
static void run_until_tick(uint32_t target)
{
    uint32_t last = ticks(), f0 = vframes();
    sync_release(target);
    while (!failed && (int32_t)(ticks() - target) < 0) {
        run_slice();
        if (ticks() != last) {
            last = ticks();
            f0 = vframes();
        } else if (vframes() - f0 > 1200u) {
            fprintf(stderr, "harness: HANG - no logic tick for 20 s (tick %u, sync)\n",
                    (unsigned)ticks());
            failed = 1;
        }
    }
    sync_tick = target;
}

/* run until the tick counter advanced by n (hang detection: 20 s) */
static void run_ticks_with_boot_limit(uint32_t n, uint32_t boot_limit)
{
    uint32_t start = ticks(), guard = 0;
    if (sync_mode) {
        run_until_tick(sync_tick + n);
        return;
    }
    while (ticks() - start < n) {
        uint32_t before = ticks();
        run_frame();
        if (ticks() == before) {
            if (++guard > (ticks() ? 1200u : boot_limit)) {
                fprintf(stderr, "harness: HANG - no logic tick for %u video frames "
                        "(tick %u)\n", (unsigned)(ticks() ? 1200u : boot_limit), (unsigned)ticks());
                failed = 1;
                return;
            }
        } else {
            guard = 0;
        }
        if (failed) return;
    }
}

static void run_ticks(uint32_t n)
{
    run_ticks_with_boot_limit(n, 3600u);
}

/* ---- profiler: "profile N" steps N instructions and charges the emulated
 * cycles each one took (bus wait states, halt time) to the function its PC
 * lies in, then prints the hottest functions (needs --nm FILE with the
 * output of `arm-none-eabi-nm -n ROM.elf`). Halted time shows up in the
 * function that waits for vblank. */
typedef struct Sym { uint32_t addr; char name[64]; uint64_t hits; uint8_t grp; } Sym;
static Sym *syms;
static int nsyms;

/* (SP1, T1) The IWRAM code overlay (gba/src/iwram_ovl.c): the 3D, 2D and room groups all link at the same slot
 * addresses, so a PC there has up to three nm names. NAME.ovl next to NAME.nm (gba/Makefile NM_SYMS: "addr
 * .ovl_<group> name" per symbol of an overlay section) tags each such symbol with its group; the profile then
 * reads which group is loaded (the ROM's `ovl_cur`, OVL_* of iwram_ovl.h) and charges the PC to that group's
 * symbol. Without the .ovl file (or `ovl_cur`) names fall back to the nearest symbol of any group, as before. */
static uint32_t ovl_cur_addr;      /* the ROM's iwram_ovl.c ovl_cur, 0 = unknown */
static uint32_t ovl_lo, ovl_hi;    /* the slot: lowest .. highest tagged symbol */

static int ovl_group_of(const char *sec)
{
    if (!strcmp(sec, ".ovl_3d")) return 1;          /* OVL_3D   */
    if (!strcmp(sec, ".ovl_2d")) return 2;          /* OVL_2D   */
    if (!strcmp(sec, ".ovl_room")) return 3;        /* OVL_ROOM */
    if (!strcmp(sec, ".ovl_ui")) return 4;          /* OVL_UI (S2-5: blit2.c, dots.c were "outside known symbols") */
    if (!strcmp(sec, ".ovl_ow")) return 5;          /* OVL_OW: complete Mode 4 overworld */
    return 0;
}

static void load_ovl(const char *nm_path)
{
    char path[1024], line[256];
    size_t n = strlen(nm_path);
    FILE *f;
    int tagged = 0, k;
    if (n < 3 || strcmp(nm_path + n - 3, ".nm") || n + 2 > sizeof(path)) return;
    memcpy(path, nm_path, n - 3);
    strcpy(path + n - 3, ".ovl");
    if (!(f = fopen(path, "r"))) return;
    while (fgets(line, sizeof(line), f)) {
        unsigned long a;
        char sec[64], name[128];
        int g;
        if (sscanf(line, "%lx %63s %127s", &a, sec, name) != 3 || !(g = ovl_group_of(sec))) continue;
        name[sizeof(syms[0].name) - 1] = 0;
        for (k = 0; k < nsyms; k++)
            if (syms[k].addr == (uint32_t)a && !strcmp(syms[k].name, name)) {
                syms[k].grp = (uint8_t)g;
                if (!tagged++ || a < ovl_lo) ovl_lo = (uint32_t)a;
                if (a > ovl_hi) ovl_hi = (uint32_t)a;
            }
    }
    fclose(f);
    if (!tagged || !ovl_cur_addr) ovl_lo = ovl_hi = 0;
    else printf("harness: profile names %d overlay symbols by the loaded group (%s)\n", tagged, path);
}

static void load_nm(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    if (!f) { fprintf(stderr, "harness: cannot open %s\n", path); return; }
    while (fgets(line, sizeof(line), f)) {
        unsigned long a;
        char t, name[128];
        if (sscanf(line, "%lx %c %127s", &a, &t, name) != 3) continue;
        if ((t == 'b' || t == 'B' || t == 'd' || t == 'D') && !strcmp(name, "ovl_cur")) ovl_cur_addr = (uint32_t)a;
        if ((t == 'b' || t == 'B' || t == 'd' || t == 'D') && !strcmp(name, "gba_r3d_floor_status"))
            floor_status_addr = (uint32_t)a;
        if ((t == 'b' || t == 'B' || t == 'd' || t == 'D') && !strcmp(name, "combat_cover_rows"))
            cover_addr = (uint32_t)a;
        if ((t == 'b' || t == 'B' || t == 'd' || t == 'D') && !strcmp(name, "r3d_stats"))
            r3d_stats_addr = (uint32_t)a;
        if ((t == 'b' || t == 'B' || t == 'd' || t == 'D') && !strcmp(name, "pn_stay_test"))
            stay_test_addr = (uint32_t)a;
        if ((t == 'b' || t == 'B' || t == 'd' || t == 'D') && !strcmp(name, "gba_mixer"))
            mixer_addr = (uint32_t)a;
        if ((t == 'b' || t == 'B' || t == 'd' || t == 'D') && !strcmp(name, "gba_key_latch"))
            key_latch_addr = (uint32_t)a;
        if (t != 'T' && t != 't' && t != 'W' && t != 'w') continue;
        syms = realloc(syms, sizeof(Sym) * (size_t)(nsyms + 1));
        syms[nsyms].addr = (uint32_t)a;
        name[sizeof(syms[nsyms].name) - 1] = 0;
        memcpy(syms[nsyms].name, name, sizeof(syms[nsyms].name));
        syms[nsyms].hits = 0;
        syms[nsyms].grp = 0;
        nsyms++;
    }
    fclose(f);
    load_ovl(path);
}

/* the symbol a PC is charged to: the nearest one at or below it, but in the overlay slot only among the loaded
 * group's symbols (-1: none) */
static int sym_at(uint32_t pc)
{
    int lo = 0, hi = nsyms - 1, best = -1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (syms[mid].addr <= pc) { best = mid; lo = mid + 1; }
        else hi = mid - 1;
    }
    if (best >= 0 && syms[best].grp && ovl_hi) {
        int cur = core->busRead8(core, ovl_cur_addr);
        while (best >= 0 && syms[best].addr >= ovl_lo && syms[best].grp != cur) best--;
        if (best >= 0 && syms[best].addr < ovl_lo) best = -1;   /* nothing of that group below the PC */
    }
    if (best >= 0 && pc - syms[best].addr >= 0x10000) best = -1;
    return best;
}

static int sym_cmp_hits(const void *a, const void *b)
{
    const Sym *x = a, *y = b;
    return x->hits < y->hits ? 1 : x->hits > y->hits ? -1 : 0;
}

/* --worklog also makes `profile` split its samples into the frames whose CPU work went over the
 * 33.3 ms of a 30 fps frame ("slow") and the rest, and print which functions cost MORE in the slow
 * ones: the spike frames are not in the plain top list, they are a few percent of it.
 * env HARNESS_SLOW_MS=45 moves that line, so only the worst frames count as "slow" (make profile-sung does
 * this: the 50.8 ms PERFORM tick was found that way). */
#define SLOW_MS_DEFAULT 33.3
static double slow_ms_cfg(void) { const char *e = getenv("HARNESS_SLOW_MS"); return e ? atof(e) : SLOW_MS_DEFAULT; }
#define SLOW_MS slow_ms_cfg()
static uint32_t *fr_hits;          /* cycles per symbol in the frame being sampled */
static uint64_t *slow_h, *fast_h;  /* cycles per symbol summed over slow / normal frames */

static uint32_t *pc_hist;          /* per-PC samples inside `focus` */
static uint32_t focus_lo, focus_hi;

static void profile(uint32_t steps, const char *focus)
{
    struct ARMCore *cpu = core->cpu;
    struct mTiming *timing = &((struct GBA *)core->board)->timing;
    uint32_t i;
    uint64_t total = 0, unknown = 0;
    uint32_t wws0 = 0, wwn0 = 0, nslow = 0, nfast = 0, nlist = 0;
    double worst = 0;
    int k;
    focus_lo = focus_hi = 0;
    if (focus) {
        for (k = 0; k < nsyms; k++)
            if (!strcmp(syms[k].name, focus)) {
                focus_lo = syms[k].addr;
                focus_hi = k + 1 < nsyms ? syms[k + 1].addr : focus_lo + 0x1000;
            }
        free(pc_hist);
        pc_hist = calloc((focus_hi - focus_lo) / 2 + 1, sizeof(uint32_t));
    }
    for (k = 0; k < nsyms; k++) syms[k].hits = 0;
    if (worklog && nsyms) {
        free(fr_hits); free(slow_h); free(fast_h);
        fr_hits = calloc((size_t)nsyms, sizeof(uint32_t));
        slow_h = calloc((size_t)nsyms, sizeof(uint64_t));
        fast_h = calloc((size_t)nsyms, sizeof(uint64_t));
        wws0 = core->busRead32(core, MAILBOX_ADDR + 32);
        wwn0 = core->busRead32(core, MAILBOX_ADDR + 36);
    }
    core->setKeys(core, keys);
    for (i = 0; i < steps; i++) {
        /* mGBA: gprs[15] is the executing instruction + 4 (ARM) / + 2 (THUMB)
         * before the step advances the pipeline */
        uint32_t pc = (uint32_t)cpu->gprs[15] - (cpu->executionMode == MODE_THUMB ? 2 : 4);
        int32_t t0 = mTimingCurrentTime(timing), dt;
        int best = sym_at(pc);
        core->step(core);
        dt = mTimingCurrentTime(timing) - t0;
        if (dt < 0 || dt > 300000) dt = 1;       /* frame counter wrapped */
        if (pc_hist && pc >= focus_lo && pc < focus_hi)
            pc_hist[(pc - focus_lo) / 2] += (uint32_t)dt;
        if (best >= 0) {
            syms[best].hits += (uint64_t)dt;
            if (fr_hits) fr_hits[best] += (uint32_t)dt;
        } else unknown += (uint64_t)dt;
        total += (uint64_t)dt;
        if (fr_hits && (i & 31) == 0) {
            uint32_t wn = core->busRead32(core, MAILBOX_ADDR + 36);
            if (wn != wwn0) {              /* a drawn frame ended: its work, and its samples */
                uint32_t ws = core->busRead32(core, MAILBOX_ADDR + 32);
                double ms = (ws - wws0) / 16777.216;
                int slow = ms > SLOW_MS;
                if (slow) {
                    nslow++;
                    if (ms > worst) worst = ms;
                    if (nlist++ < 40) printf("harness: slow frame tick %u work %.1f ms\n", (unsigned)ticks(), ms);
                } else nfast++;
                for (k = 0; k < nsyms; k++) {
                    if (slow) slow_h[k] += fr_hits[k]; else fast_h[k] += fr_hits[k];
                    fr_hits[k] = 0;
                }
                wws0 = ws;
                wwn0 = wn;
            }
        }
    }
    {
        Sym *copy = malloc(sizeof(Sym) * (size_t)(nsyms ? nsyms : 1));
        memcpy(copy, syms, sizeof(Sym) * (size_t)nsyms);
        qsort(copy, (size_t)nsyms, sizeof(Sym), sym_cmp_hits);
        printf("harness: profile of %u instructions, %llu cycles (%.1f video frames), "
               "%.1f%% outside known symbols\n", steps, (unsigned long long)total,
               total / 280896.0, 100.0 * unknown / (total ? total : 1));
        for (k = 0; k < nsyms && k < 25 && copy[k].hits; k++)
            printf("harness:   %5.1f%%  %s\n", 100.0 * copy[k].hits / (total ? total : 1),
                   copy[k].name);
        free(copy);
    }
    if (fr_hits) {
        /* per symbol: ms per slow frame minus ms per normal frame, biggest first */
        int r, top[12] = {0}, nt = 0;
        printf("harness: slow frames: %u of %u over %.1f ms (worst %.1f ms)\n", nslow, nslow + nfast, SLOW_MS, worst);
        if (nslow && nfast) {
            for (k = 0; k < nsyms; k++) {
                double d = slow_h[k] / (double)nslow - fast_h[k] / (double)nfast;
                if (d <= 0) continue;
                for (r = 0; r < nt && r < 12; r++)
                    if (d > slow_h[top[r]] / (double)nslow - fast_h[top[r]] / (double)nfast) break;
                if (r < 12) {
                    int q;
                    for (q = (nt < 12 ? nt : 11); q > r; q--) top[q] = top[q - 1];
                    top[r] = k;
                    if (nt < 12) nt++;
                }
            }
            for (r = 0; r < nt; r++) {
                k = top[r];
                printf("harness: slow+ %6.2f ms/frame  %s (slow frame %.2f ms, normal frame %.2f ms)\n",
                       (slow_h[k] / (double)nslow - fast_h[k] / (double)nfast) / 16777.216, syms[k].name,
                       slow_h[k] / (double)nslow / 16777.216, fast_h[k] / (double)nfast / 16777.216);
            }
        }
    }
    if (pc_hist && focus_hi > focus_lo) {
        /* hottest instructions of the focus function (cycles) */
        uint32_t n = (focus_hi - focus_lo) / 2, j, best;
        int r;
        printf("harness: hottest addresses in %s:\n", focus);
        for (r = 0; r < 400; r++) {
            best = 0;
            for (j = 0; j < n; j++) if (pc_hist[j] > pc_hist[best]) best = j;
            if (!pc_hist[best]) break;
            printf("harness:   0x%08x %u\n", focus_lo + best * 2, pc_hist[best]);
            pc_hist[best] = 0;
        }
    }
}

static void shot(const char *name)
{
    char path[1024];
    uint8_t *rgb = malloc((size_t)SCR_W * SCR_H * 3 * scale * scale);
    int x, y, sx, sy, w = SCR_W * scale;
    if (!rgb) return;
    for (y = 0; y < SCR_H; y++) {
        for (x = 0; x < SCR_W; x++) {
            uint32_t c = (uint32_t)video[y * SCR_W + x];
            uint8_t r = (uint8_t)(c & 0xFF), g = (uint8_t)((c >> 8) & 0xFF),
                    b = (uint8_t)((c >> 16) & 0xFF);
            /* mGBA expands 5 -> 8 bit by shifting; restore full range */
            r |= r >> 5; g |= g >> 5; b |= b >> 5;
            for (sy = 0; sy < scale; sy++) {
                for (sx = 0; sx < scale; sx++) {
                    uint8_t *p = rgb + ((size_t)(y * scale + sy) * w + x * scale + sx) * 3;
                    p[0] = r; p[1] = g; p[2] = b;
                }
            }
        }
    }
    snprintf(path, sizeof(path), "%s/%s.png", shots_dir, name);
    if (!png_write_rgb(path, rgb, SCR_W * scale, SCR_H * scale)) {
        fprintf(stderr, "harness: cannot write %s\n", path);
        failed = 1;
    } else if (!quiet) {
        printf("harness: shot %s (tick %u)\n", path, (unsigned)ticks());
    }
    free(rgb);
}

/* ---- output-frame hashes (G1): FNV-1a of the 240x160 frame mGBA put out
 * (the video buffer, after BG/OBJ composition, blending and the affine
 * scale), as BGR555 halfwords, low byte first. Unlike a CRC of a Mode 4
 * VRAM page this is the same thing in every display mode, so it compares
 * two ROMs that draw the same picture differently (bitmap vs tiles + OBJs). */
/* (SP8) expect-2x2: aligned 2x2 blocks of the rect that are not one colour
 * (an enlarged picture has none) */
static int frame_blocks(int x, int y, int w, int h)
{
    int bx, by, n = 0;
    x &= ~1; y &= ~1;
    for (by = y; by + 1 < y + h && by + 1 < SCR_H; by += 2)
        for (bx = x; bx + 1 < x + w && bx + 1 < SCR_W; bx += 2) {
            const color_t *p = video + by * SCR_W + bx;
            if (p[1] != p[0] || p[SCR_W] != p[0] || p[SCR_W + 1] != p[0]) n++;
        }
    return n;
}

static uint32_t frame_fnv(void)
{
    uint32_t h = 2166136261u;
    int i;
    for (i = 0; i < SCR_W * SCR_H; i++) {
        uint32_t c = (uint32_t)video[i];
        uint32_t v = ((c & 0xFFu) >> 3) | ((((c >> 8) & 0xFFu) >> 3) << 5) |
                     ((((c >> 16) & 0xFFu) >> 3) << 10);
        h = (h ^ (v & 0xFFu)) * 16777619u;
        h = (h ^ (v >> 8)) * 16777619u;
    }
    return h;
}

/* one video frame (vblank start to vblank start, like runFrame), run an
 * event slice at a time so the moment the ROM presents a frame is seen:
 * returns 1 when `drawn` advanced, with *tick = the logic tick that drew it.
 * The ROM flips pages inside the vblank (video_flip), which opens the
 * interval, so the picture finished at the end of the interval is the new
 * frame; the tick count is read within one event slice (< 1 scanline) of
 * the flip, long before the next tick can end. */
static int run_frame_watch(uint32_t *tick)
{
    struct GBA *gba = core->board;
    uint32_t fc = gba->video.frameCounter, d0 = drawn();
    int seen = 0;
    core->setKeys(core, keys);
    while (gba->video.frameCounter == fc) {
        core->runLoop(core);
        tflags_sync();
        if (!seen && drawn() != d0) {
            seen = 1;
            *tick = ticks();
            watched_flip_line = core->busRead16(core, 0x04000006u);
        }
    }
    drain_audio();
    return seen;
}

static uint32_t fnv_word(uint32_t h, uint32_t w)
{
    int i;
    for (i = 0; i < 4; i++) h = (h ^ ((w >> (8 * i)) & 0xFFu)) * 16777619u;
    return h;
}

/* vhash-seq N [LABEL]: hash the frames of the next N logic ticks. The
 * ROM draws every one of them meanwhile (mailbox draw_all: no catch-up
 * ticks; the logic may fall behind real time, which only these frames
 * see), so N ticks give N frames whatever the ROM's speed, and every ROM
 * leaves on the same tick. Prints the sequence digest (FNV over every
 * frame's tick and hash) and the per-frame list "TICK:HASH ..." (TICK =
 * the logic tick that drew it), which gba/tools/speedtable.py --compare
 * matches tick by tick; with "sync on" equal ticks are equal game states.
 * Fails unless exactly the ticks START+1 .. START+N each presented one
 * frame (a short or gapped sequence would compare only part of the
 * window), and on a ROM without draw_all (built before G1). */
#define MAILBOX_DRAW_ALL (MAILBOX_ADDR + 68)
static void vhash_seq(int n, const char *label, const char *path, int lineno)
{
    size_t cap = (size_t)(n > 0 ? n : 1) * 20 + 1, len = 0;
    char *list;
    uint32_t seq = 2166136261u, first = 0, last = 0, idle = 0, held = 0;
    uint32_t start, end, prev;
    int got = 0, gapped = 0;
    /* a ROM from before G1 has neither the hold nor draw_all: without
     * draw_all it skips catch-up ticks, so its frames would not cover the
     * window (and +64/+68 are not the mailbox's there) */
    if (!sync_mode && (core->busRead32(core, MAILBOX_ADDR) != MAILBOX_MAGIC ||
                       core->busRead32(core, MAILBOX_HOLD_AT) != HOLD_NONE)) {
        fprintf(stderr, "harness: %s:%d vhash-seq %s: the ROM has no draw_all "
                "(not the game ROM, or built before it)\n", path, lineno, label);
        failed = 1;
        return;
    }
    if (n <= 0) {
        fprintf(stderr, "harness: %s:%d vhash-seq: N must be > 0\n", path, lineno);
        failed = 1;
        return;
    }
    list = malloc(cap);
    if (!list) return;
    list[0] = 0;
    core->busWrite32(core, MAILBOX_DRAW_ALL, 1);
    /* sync: the ROM is held (or flipping the held tick's frame), so every
     * tick of the window starts after draw_all; without sync a tick that
     * already began may be a catch-up tick, so the window starts after
     * the next tick ends */
    if (!sync_mode) run_ticks(1);
    start = sync_mode ? sync_tick : ticks();
    end = start + (uint32_t)n;
    prev = start;
    if (sync_mode) sync_release(end);
    while (!failed && got < n) {
        uint32_t tick = 0;
        /* (a frame of tick `start` itself may still be waiting for its
         * vblank: the window is ticks start+1 .. end) */
        if (run_frame_watch(&tick) && (int32_t)(tick - start) > 0) {
            uint32_t h = frame_fnv();
            if (require_vblank_flips) {
                ++checked_flips;
                if (watched_flip_line < flip_line_min) flip_line_min = watched_flip_line;
                if (watched_flip_line > flip_line_max) flip_line_max = watched_flip_line;
                if (watched_flip_line < 160u || watched_flip_line > 227u) {
                    fprintf(stderr, "harness: tick %u published during visible scanline %u\n",
                            (unsigned)tick, watched_flip_line);
                    failed = 1;
                }
            }
            idle = 0;
            if (!got) first = tick;
            if (tick != prev + 1) gapped = 1;
            if (vhash_shots) {                 /* HARNESS_VHASH_SHOTS: every hashed frame */
                char nm[64];
                snprintf(nm, sizeof(nm), "vh_%u", (unsigned)tick);
                shot(nm);
            }
            prev = last = tick;
            seq = fnv_word(fnv_word(seq, tick), h);
            len += (size_t)snprintf(list + len, cap - len, "%s%u:%08x", got ? " " : "",
                                    (unsigned)tick, (unsigned)h);
            got++;
        } else if (++idle > 1200) {
            fprintf(stderr, "harness: %s:%d vhash-seq %s: no frame presented for 20 s "
                    "(%d of %d)\n", path, lineno, label, got, n);
            failed = 1;
        } else if (sync_mode && (int32_t)(ticks() - end) >= 0 && ++held > 4) {
            break;   /* all N ticks ran and the ROM holds, but fewer frames came */
        }
    }
    if (!sync_mode) while (!failed && (int32_t)(ticks() - end) < 0) run_frame();
    core->busWrite32(core, MAILBOX_DRAW_ALL, (uint32_t)draw_all_hold);
    if (sync_mode) sync_tick = end;
    printf("harness: vhash-seq %s: %d of %d frames, ticks %u-%u, seq %08x\n", label, got, n,
           (unsigned)first, (unsigned)last, (unsigned)seq);
    printf("harness: vhash-frames %s: %s\n", label, list);
    if (!failed && (got != n || gapped || first != start + 1 || last != end)) {
        fprintf(stderr, "harness: %s:%d vhash-seq %s: %d frames from ticks %u-%u, "
                "expected one from each tick %u-%u\n", path, lineno, label, got,
                (unsigned)first, (unsigned)last, (unsigned)(start + 1), (unsigned)end);
        failed = 1;
    }
    free(list);
}

/* ---------------------------------------------------------------------- */
static uint32_t button_bits(const char *name)
{
    static const struct { const char *n; uint32_t b; } map[] = {
        { "A", 1u << 0 }, { "B", 1u << 1 }, { "SELECT", 1u << 2 },
        { "START", 1u << 3 }, { "RIGHT", 1u << 4 }, { "LEFT", 1u << 5 },
        { "UP", 1u << 6 }, { "DOWN", 1u << 7 }, { "R", 1u << 8 },
        { "L", 1u << 9 },
        { "X", (1u << 2) | (1u << 0) }, { "Y", (1u << 2) | (1u << 1) },
    };
    size_t i;
    char up[16];
    for (i = 0; name[i] && i < sizeof(up) - 1; i++) up[i] = (char)toupper((unsigned char)name[i]);
    up[i] = 0;
    for (i = 0; i < sizeof(map) / sizeof(map[0]); i++)
        if (strcmp(up, map[i].n) == 0) return map[i].b;
    return 0;
}

/* the untokenised text of a script line from its argument K on, trailing
 * blanks dropped: labels (fps, expect-fps, vhash, log) are the whole rest
 * of the line, not just the first word */
static const char *line_rest(const char *raw, char *const *argv, int argc,
                             const char *tok_base, int k, char *out, size_t cap)
{
    size_t n;
    out[0] = 0;
    if (k >= argc) return out;
    snprintf(out, cap, "%s", raw + (argv[k] - tok_base));
    n = strlen(out);
    while (n > 0 && isspace((unsigned char)out[n - 1])) out[--n] = 0;
    return out;
}

/* ---- M0: "latency BTN [MAX] [LABEL]". The scene may animate on its own,
 * so a changed frame alone says nothing: the run is first played MAX video
 * frames without the press from a save state (the reference), then again
 * from the same state with BTN held for 2 logic ticks; the latency is the
 * first video frame whose output differs from the reference. The pressed
 * run is the one that goes on. Video frames are 16.74 ms (59.73 Hz). */
#define LAT_MAX 600
static int latency(uint32_t bits, int max, const char *label)
{
    static uint32_t ref[LAT_MAX];
    size_t sz = core->stateSize(core);
    void *st = malloc(sz);
    uint32_t t0, k0 = keys;
    int i, hit = -1, held = 1;
    if (!st || max < 1) { free(st); return -1; }
    if (max > LAT_MAX) max = LAT_MAX;
    if (sync_mode) sync_release(HOLD_NONE);
    if (!core->saveState(core, st)) { free(st); return -1; }
    for (i = 0; i < max; i++) { run_frame(); ref[i] = frame_fnv(); }
    state_loading = 1;              /* mGBA logs DMA errors while it restores */
    core->loadState(core, st);
    state_loading = 0;
    free(st);
    t0 = ticks();
    keys = k0 | bits;
    for (i = 0; i < max; i++) {
        run_frame();
        if (held && ticks() - t0 >= 2) { keys = k0; held = 0; }
        if (hit < 0 && frame_fnv() != ref[i]) { hit = i + 1; break; }
    }
    keys = k0;
    if (hit < 0) printf("harness: latency %s: nothing changed within %d video frames\n", label, max);
    else printf("harness: latency %s: %d video frames, %.1f ms, %u logic ticks\n", label, hit,
                hit * 1000.0 / 59.7275, (unsigned)(ticks() - t0));
    if (sync_mode) run_until_tick(ticks() + 1);
    return hit;
}

static int run_script(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[1024], raw[1024], rest_buf[1024];
    int lineno = 0;
    if (!f) { fprintf(stderr, "harness: cannot open script %s\n", path); return 2; }
    while (fgets(line, sizeof(line), f) && !failed) {
        char *argv[16];
        int argc = 0;
        char *p = line, *rest;
        lineno++;
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p || *p == '#') continue;
        p[strcspn(p, "\r\n")] = 0;
        memcpy(raw, line, strlen(line) + 1);   /* the tokenizer cuts `line` */
        while (*p && argc < 16) {
            while (*p && isspace((unsigned char)*p)) p++;
            if (!*p) break;
            argv[argc++] = p;
            while (*p && !isspace((unsigned char)*p)) p++;
            if (*p) *p++ = 0;
        }
        if (argc == 0) continue;
        /* everything after the command word */
        rest = argc >= 2 ? (char *)line_rest(raw, argv, argc, line, 1, rest_buf, sizeof(rest_buf))
                         : NULL;
        if (!strcmp(argv[0], "wait") && argc >= 2) {
            run_ticks((uint32_t)atoi(argv[1]));
        } else if (!strcmp(argv[0], "wait-boot")) {
            char *end_n, *end_limit;
            unsigned long n = 0, limit = 0;
            if (argc == 3) {
                n = strtoul(argv[1], &end_n, 10);
                limit = strtoul(argv[2], &end_limit, 10);
            }
            if (argc != 3 || *end_n || *end_limit || !n || n > 120 ||
                limit < 3600 || limit > 7200 || sync_mode) {
                fprintf(stderr, "harness: %s:%d invalid wait-boot N MAX\n", path, lineno);
                failed = 1;
            } else {
                printf("harness: bounded boot wait: %lu video frames; runtime limit unchanged\n", limit);
                run_ticks_with_boot_limit((uint32_t)n, (uint32_t)limit);
            }
        } else if (!strcmp(argv[0], "expect-map-reveal")) {
            if (sync_mode || !map_revealed()) failed = 1;
        } else if (!strcmp(argv[0], "frames") && argc >= 2) {
            int n = atoi(argv[1]);
            while (n-- > 0 && !failed) run_frame();
        } else if (!strcmp(argv[0], "press") || !strcmp(argv[0], "down") ||
                   !strcmp(argv[0], "hold")) {
            uint32_t bits = 0, n = 0;
            int i;
            for (i = 1; i < argc; i++) {
                uint32_t b = button_bits(argv[i]);
                if (b) bits |= b;
                else if (isdigit((unsigned char)argv[i][0])) n = (uint32_t)atoi(argv[i]);
                else fprintf(stderr, "harness: %s:%d unknown button %s\n", path, lineno, argv[i]);
            }
            keys |= bits;
            if (!strcmp(argv[0], "press")) {
                run_ticks(2);
                keys &= ~bits;
                run_ticks(2);
            } else if (!strcmp(argv[0], "hold")) {
                run_ticks(n ? n : 1);
                keys &= ~bits;
                run_ticks(1);
            }
        } else if (!strcmp(argv[0], "release")) {
            int i;
            if (argc == 1) keys = 0;
            for (i = 1; i < argc; i++) keys &= ~button_bits(argv[i]);
        } else if (!strcmp(argv[0], "audio-reset")) {
            aud_min = 32767; aud_max = -32768; aud_samples = 0;
        } else if (!strcmp(argv[0], "audio") || !strcmp(argv[0], "expect-audio")) {
            /* expect-audio MIN [LABEL]: fail unless the output swung by at
             * least MIN (peak to peak, 16-bit) since audio-reset */
            int p2p = aud_samples ? aud_max - aud_min : 0;
            int want = argc >= 2 ? atoi(argv[1]) : 1;
            printf("harness: audio%s%s: peak-to-peak %d over %u samples\n",
                   argc >= 3 ? " " : "", argc >= 3 ? argv[2] : "", p2p, (unsigned)aud_samples);
            if (!strcmp(argv[0], "expect-audio") && p2p < want) {
                fprintf(stderr, "harness: %s:%d expected audio (peak-to-peak >= %d), got %d\n",
                        path, lineno, want, p2p);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "expect-logic") && argc >= 2) {
            /* (SP8) the logic ticks a second of the window the last fps /
             * expect-fps line measured: fail under MIN (the game itself
             * slowed down) */
            char label_buf[1024];
            const char *label = line_rest(raw, argv, argc, line, 2, label_buf, sizeof(label_buf));
            printf("harness: logic %s%s%.1f ticks/s (want >= %s)\n", label, label[0] ? ": " : "",
                   last_lps, argv[1]);
            if (last_lps < atof(argv[1])) {
                if (no_fps_gates)
                    fprintf(stderr, "harness: %s:%d %s: %.1f logic ticks/s, under the "
                            "floor %s (gates off)\n", path, lineno, label, last_lps, argv[1]);
                else {
                    fprintf(stderr, "harness: %s:%d %s: %.1f logic ticks/s, expected >= %s\n",
                            path, lineno, label, last_lps, argv[1]);
                    failed = 1;
                }
            }
        } else if (!strcmp(argv[0], "fps") || (!strcmp(argv[0], "expect-fps") && argc >= 2)) {
            /* logic ticks and presented frames per second since the last
             * "fps" (or the start); expect-fps MIN [LABEL] (H2) also fails
             * when fewer than MIN frames a second were drawn */
            static uint32_t t0, v0, d0;
            uint32_t t = ticks(), v = vframes(), d = drawn();
            uint32_t ws = core->busRead32(core, MAILBOX_ADDR + 32);
            uint32_t wn = core->busRead32(core, MAILBOX_ADDR + 36);
            uint32_t wm = core->busRead32(core, MAILBOX_ADDR + 40);
            static uint32_t ws0, wn0;
            char label_buf[1024];
            int expect = argv[0][0] == 'e';
            const char *label = expect ? line_rest(raw, argv, argc, line, 2, label_buf, sizeof(label_buf))
                                       : (rest ? rest : "");
            double dfps = v > v0 ? (d - d0) * 60.0 / (v - v0) : 0.0;
            last_lps = v > v0 ? (t - t0) * 60.0 / (v - v0) : 0.0;
            if (v > v0)
                printf("harness: fps %s%s%.1f logic ticks/s, %.1f drawn frames/s, "
                       "work avg %.1f ms max %.1f ms (%u ticks, %u video frames)\n",
                       label, label[0] ? ": " : "",
                       (t - t0) * 60.0 / (v - v0), dfps,
                       wn > wn0 ? (ws - ws0) / 16777.216 / (wn - wn0) : 0.0, wm / 16777.216,
                       (unsigned)(t - t0), (unsigned)(v - v0));
            if (expect && dfps < atof(argv[1])) {
                if (no_fps_gates)   /* --no-fps-gates: report, go on */
                    fprintf(stderr, "harness: %s:%d %s: %.1f drawn frames/s, under the "
                            "floor %s (gates off)\n", path, lineno, label, dfps, argv[1]);
                else {
                    fprintf(stderr, "harness: %s:%d %s: %.1f drawn frames/s, expected >= %s\n",
                            path, lineno, label, dfps, argv[1]);
                    failed = 1;
                }
            }
            if (v > v0) {
                /* SA2: the presented frames of the window by vblanks taken (see gap_check) */
                int g;
                printf("harness: gaps %s%svblanks-per-frame histogram", label, label[0] ? ": " : "");
                for (g = 1; g <= GAP_MAX; g++)
                    if (gap_h[g]) printf(" %d%s:%u", g, g == GAP_MAX ? "+" : "", (unsigned)gap_h[g]);
                printf(" max %u (%.1f ms) at tick %u\n", (unsigned)gap_worst, gap_worst * 1000.0 / 59.7275,
                       (unsigned)gap_worst_tick);
                gap_last_ms = gap_worst * 1000.0 / 59.7275;
            }
            if (require_3d_floor) {
                unsigned status = core->busRead8(core, floor_status_addr);
                if (v > v0 && strcmp(label, "start"))
                    printf("harness: render tiers %s: %s%s%s\n", label,
                           status & 4u ? "sharp " : "",
                           status & 16u ? "full " : "",
                           status & 20u ? "" : "(no full-screen 3D draw)");
                /* Clear window-specific observations only; a violation
                 * remains sticky until the end of the entire test run. */
                core->busWrite8(core, floor_status_addr, (uint8_t)(status & 0xE3u));
            }
            gap_reset();
            t0 = t; v0 = v; d0 = d;
            core->busWrite32(core, MAILBOX_ADDR + 40, 0);
            ws0 = ws; wn0 = wn;
        } else if (!strcmp(argv[0], "expect-gap") && argc >= 2) {
            /* Refresh: expect-gap MS fails when a frame of the last "fps" window took over MS ms */
            if (gap_last_ms > atof(argv[1])) {
                if (no_fps_gates)   /* --no-fps-gates: report, go on (the report-only speed2 runs) */
                    fprintf(stderr, "harness: %s:%d a frame took %.1f ms, over %s (gates off)\n",
                            path, lineno, gap_last_ms, argv[1]);
                else {
                    fprintf(stderr, "harness: %s:%d a frame took %.1f ms, expected <= %s\n",
                            path, lineno, gap_last_ms, argv[1]);
                    failed = 1;
                }
            }
        } else if (!strcmp(argv[0], "latency") && argc >= 2) {
            /* --- M0: press-to-picture latency (see latency()) --- */
            uint32_t b = button_bits(argv[1]);
            int max = argc >= 3 && isdigit((unsigned char)argv[2][0]) ? atoi(argv[2]) : 120;
            char label_buf[1024];
            const char *label = argc >= 4 ? line_rest(raw, argv, argc, line, 3, label_buf, sizeof(label_buf))
                                          : argv[1];
            if (!b) fprintf(stderr, "harness: %s:%d unknown button %s\n", path, lineno, argv[1]);
            if (!b || latency(b, max, label) < 0) failed = 1;
        } else if (!strcmp(argv[0], "profile") && argc >= 2) {
            if (!nsyms) fprintf(stderr, "harness: profile needs --nm FILE\n");
            else {
                /* sync: profile the running game, not the hold; the script
                 * then holds again on the next tick (its ticks move on by
                 * however many the profile took) */
                if (sync_mode) sync_release(HOLD_NONE);
                profile((uint32_t)atoi(argv[1]), argc >= 3 ? argv[2] : NULL);
                if (sync_mode) run_until_tick(ticks() + 1);
            }
        } else if (!strcmp(argv[0], "tips") && argc >= 2) {
            /* (CL4) tips on | off: let the first-time tip cards show in this run */
            test_flags = !strcmp(argv[1], "on") ? 0u : TEST_NO_TIPS;
            tflags_sync();
        } else if (!strcmp(argv[0], "sync") && argc >= 2) {
            /* sync on [TICK] | off: tick-exact waits (see run_until_tick).
             * The hold starts at absolute tick TICK (default: the next
             * one), so scripts that start syncing after an unsynced wait
             * (which may overrun by a tick, differently in a faster ROM)
             * still reach the same tick in every ROM */
            if (!strcmp(argv[1], "on") && !sync_mode) {
                uint32_t at = argc >= 3 ? (uint32_t)strtoul(argv[2], NULL, 10) : ticks() + 1;
                if (core->busRead32(core, MAILBOX_ADDR) != MAILBOX_MAGIC ||
                    core->busRead32(core, MAILBOX_HOLD_AT) != HOLD_NONE) {
                    fprintf(stderr, "harness: %s:%d sync: the ROM has no tick hold "
                            "(not the game ROM, or built before it)\n", path, lineno);
                    failed = 1;
                } else if ((int32_t)(at - ticks()) <= 0) {
                    fprintf(stderr, "harness: %s:%d sync on %u: the ROM is already at "
                            "tick %u\n", path, lineno, (unsigned)at, (unsigned)ticks());
                    failed = 1;
                } else {
                    sync_mode = 1;
                    run_until_tick(at);
                }
            } else if (!strcmp(argv[1], "off") && sync_mode) {
                sync_release(HOLD_NONE);
                sync_mode = 0;
            }
        } else if (!strcmp(argv[0], "draw-all")) {
            if (argc != 2 || (strcmp(argv[1], "on") && strcmp(argv[1], "off"))) {
                fprintf(stderr, "harness: %s:%d draw-all expects on or off\n", path, lineno);
                failed = 1;
            } else if (core->busRead32(core, MAILBOX_ADDR) != MAILBOX_MAGIC ||
                       core->busRead32(core, MAILBOX_HOLD_AT) != (sync_mode ? sync_tick : HOLD_NONE)) {
                fprintf(stderr, "harness: %s:%d draw-all: the ROM has no ready tick/draw mailbox\n",
                        path, lineno);
                failed = 1;
            } else {
                draw_all_hold = !strcmp(argv[1], "on");
                core->busWrite32(core, MAILBOX_DRAW_ALL, (uint32_t)draw_all_hold);
            }
        } else if (!strcmp(argv[0], "record") && argc >= 2) {
            /* record off|on: pause or resume --record-rgb (leave out boot and loads) */
            record_paused = strcmp(argv[1], "on") != 0;
        } else if (!strcmp(argv[0], "shot") && argc >= 2) {
            if (sync_mode) run_frame();     /* a whole frame, not one cut at the hold */
            shot(argv[1]);
        } else if (!strcmp(argv[0], "vhash")) {
            /* vhash [LABEL]: the frame on screen now (the last video frame) */
            if (sync_mode) run_frame();
            printf("harness: vhash %s: fnv %08x (tick %u)\n", rest ? rest : "-",
                   (unsigned)frame_fnv(), (unsigned)ticks());
        } else if (!strcmp(argv[0], "expect-2x2") && argc >= 7) {   /* SP8 */
            char label_buf[1024];
            const char *label = line_rest(raw, argv, argc, line, 7, label_buf, sizeof(label_buf));
            int n, lo = atoi(argv[5]), hi = atoi(argv[6]);
            if (sync_mode) run_frame();
            n = frame_blocks(atoi(argv[1]), atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
            printf("harness: 2x2 %s: %d blocks not one colour (want %d..%d)\n",
                   label[0] ? label : "-", n, lo, hi);
            if (n < lo || n > hi) {
                fprintf(stderr, "harness: %s:%d expect-2x2 %s: %d not in %d..%d\n", path, lineno,
                        label[0] ? label : "-", n, lo, hi);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "vhash-seq") && argc >= 2) {
            char label_buf[1024];
            const char *label = line_rest(raw, argv, argc, line, 2, label_buf, sizeof(label_buf));
            vhash_seq(atoi(argv[1]), label[0] ? label : "-", path, lineno);
        } else if (!strcmp(argv[0], "log")) {
            printf("harness: %s\n", rest ? rest : "");
        } else if (!strcmp(argv[0], "expect-log") && rest) {
            /* rest was split by the tokenizer: rebuild from argv */
            char want[512] = "";
            int i;
            for (i = 1; i < argc; i++) {
                if (i > 1) strncat(want, " ", sizeof(want) - strlen(want) - 1);
                strncat(want, argv[i], sizeof(want) - strlen(want) - 1);
            }
            if (!logbuf || !strstr(logbuf, want)) {
                fprintf(stderr, "harness: %s:%d expected log line containing '%s'\n",
                        path, lineno, want);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "expect-scene") && argc >= 2) {
            if (!last_scene[0]) {
                fprintf(stderr, "harness: %s:%d expect-scene %s: ROM prints no "
                        "scene names (skipped)\n", path, lineno, argv[1]);
            } else if (strcmp(last_scene, argv[1]) != 0) {
                const char *s = argv[1];
                if (!strncmp(s, "SCENE_", 6)) s += 6;
                if (strcmp(last_scene, s) != 0) {
                    fprintf(stderr, "harness: %s:%d expected scene %s, got %s\n",
                            path, lineno, argv[1], last_scene);
                    failed = 1;
                }
            }
        } else if ((!strcmp(argv[0], "save") || !strcmp(argv[0], "load") ||
                    !strcmp(argv[0], "expect-save") || !strcmp(argv[0], "verify") ||
                    !strcmp(argv[0], "save-must-fail")) && argc >= 2) {
            static uint32_t r;
            uint32_t c = !strcmp(argv[0], "load") ? HC_LOAD
                       : !strcmp(argv[0], "expect-save") ? HC_EXISTS
                       : !strcmp(argv[0], "verify") ? HC_VERIFY : HC_SAVE;
            int want = strcmp(argv[0], "save-must-fail") != 0;
            if (!hcmd(c, (uint32_t)atoi(argv[1]), &r)) failed = 1;
            else if ((r != 0) != want) {
                fprintf(stderr, "harness: %s:%d %s %s %s\n", path, lineno, argv[0], argv[1],
                        want ? "failed" : "succeeded");
                failed = 1;
            }
        } else if ((!strcmp(argv[0], "scene") || !strcmp(argv[0], "push")) && argc >= 2) {
            /* game ROM: scene_set / scene_push by name, like the native runner */
            uint32_t r = 0;
            mailbox_name(argv[1]);
            if (!hcmd(argv[0][0] == 's' ? HC_SCENE : HC_PUSH,
                      argc >= 3 ? (uint32_t)atoi(argv[2]) : 0, &r) || !r) {
                fprintf(stderr, "harness: %s:%d %s %s failed\n", path, lineno, argv[0], argv[1]);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "seed") && argc >= 2) {
            uint32_t r;
            if (!hcmd(HC_SEED, (uint32_t)strtoul(argv[1], NULL, 0), &r)) failed = 1;
        } else if (!strcmp(argv[0], "story-welcome-home")) {
            uint32_t r;
            if (!hcmd(HC_WELCOME_HOME, 0, &r) || r != 1) failed = 1;
        } else if (!strcmp(argv[0], "expect-flag") && argc >= 2) {
            uint32_t r, f = (uint32_t)strtoul(argv[1], NULL, 0);
            uint32_t want = argc >= 3 ? (uint32_t)strtoul(argv[2], NULL, 0) : 1;
            if (!hcmd(HC_FLAG, f, &r)) failed = 1;
            else if ((r != 0) != (want != 0)) {
                fprintf(stderr, "harness: %s:%d story flag %u is %u, expected %u\n", path,
                        lineno, (unsigned)f, (unsigned)r, (unsigned)want);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "expect-text") && argc >= 2) {
            /* the needle is the rest of the line, rebuilt from argv */
            char want[64] = "";
            uint32_t r = 0;
            int i;
            for (i = 1; i < argc; i++) {
                if (i > 1) strncat(want, " ", sizeof(want) - strlen(want) - 1);
                strncat(want, argv[i], sizeof(want) - strlen(want) - 1);
            }
            if (strlen(want) > 19)
                fprintf(stderr, "harness: %s:%d expect-text: only the first 19 chars are "
                        "matched\n", path, lineno);
            mailbox_name(want);
            if (!hcmd(HC_TEXT_ARM, 0, &r) || !r) failed = 1;
            hcmd_silent = 1;
            for (i = 0; i < 90 && !failed; i++) {
                run_ticks(1);
                if (!hcmd(HC_TEXT_HIT, 0, &r)) failed = 1;
                else if (r) break;
            }
            hcmd_silent = 0;
            if (!failed && !r) {
                fprintf(stderr, "harness: %s:%d expected text '%s' on screen\n", path, lineno,
                        want);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "story-fp")) {
            uint32_t r;
            if (!hcmd(HC_STORY_FP, 0, &r)) failed = 1;
            else {
                printf("harness: story-fp 0x%08x\n", (unsigned)r);
                if (argc >= 2 && r != (uint32_t)strtoul(argv[1], NULL, 16)) {
                    fprintf(stderr, "harness: %s:%d story fingerprint 0x%08x, expected %s\n",
                            path, lineno, (unsigned)r, argv[1]);
                    failed = 1;
                }
            }
        /* --- H2: the house renderer --- */
        } else if (!strcmp(argv[0], "room-parity") && argc >= 2) {
            /* room-parity ARG [INDEX [xfail]]: the parity frame's FNV against
             * line INDEX of the room_ref golden (--golden FILE). ARG: bits
             * 12-19 the golden line of a shell frame (core/tests/room_shells.h,
             * 5..), else the classic layout in view ARG & 3 (night: ARG &
             * 0x10); bits 8-11 the path (0 full, 1 dirty rects, 2 UI restore, 3 (S2-11)
             * a view turn built over several ticks, which must take 2 slice ticks at least, 4 the golden
             * line's room drawn right after the line before's (the shell tables kept by key), 5 one input of the
             * room changed with every cache kept: INDEX `ok` expects the ROM's own check (0x600D600D)).
             * `xfail`: the GBA does not draw this frame yet (H2): a mismatch
             * is reported, not failed, and a match fails (drop the xfail). */
            uint32_t r, want;
            int xfail = argc >= 4 && !strcmp(argv[3], "xfail");
            if (!hcmd(HC_ROOM_PARITY, (uint32_t)strtoul(argv[1], NULL, 0), &r)) failed = 1;
            else {
                printf("harness: room-parity %s: fnv %08x\n", argv[1], (unsigned)r);
                if (argc >= 3 && !strcmp(argv[2], "ok")) {
                    /* (S2-11) a self-checking line (path 5): the ROM answers 0x600D600D when it holds */
                    if (r != 0x600D600Du) {
                        fprintf(stderr, "harness: %s:%d room-parity %s: %08x, expected the ROM's 600d600d\n",
                                path, lineno, argv[1], (unsigned)r);
                        failed = 1;
                    }
                } else if (argc >= 3) {
                    if (!golden_hash(atoi(argv[2]), &want)) {
                        fprintf(stderr, "harness: %s:%d no golden line %s (--golden %s)\n", path,
                                lineno, argv[2], golden_path ? golden_path : "missing");
                        failed = 1;
                    } else if (xfail) {
                        if (r == want) {
                            fprintf(stderr, "harness: %s:%d room-parity %s: matches golden line %s "
                                    "but is marked xfail (make it required)\n", path, lineno, argv[1],
                                    argv[2]);
                            failed = 1;
                        } else {
                            printf("harness: room-parity %s: xfail (%08x, golden %08x)\n", argv[1],
                                   (unsigned)r, (unsigned)want);
                        }
                    } else if (r != want) {
                        fprintf(stderr, "harness: %s:%d room-parity %s: %08x, golden %08x\n",
                                path, lineno, argv[1], (unsigned)r, (unsigned)want);
                        failed = 1;
                    }
                }
            }
        } else if (!strcmp(argv[0], "room-test") && argc >= 2) {
            uint32_t r;
            if (!hcmd(HC_ROOM_TEST, (uint32_t)strtoul(argv[1], NULL, 0), &r)) failed = 1;
        /* --- end H2 --- */
        } else if (!strcmp(argv[0], "breach-view")) {
            unsigned bounds[] = {255, 255, 359};
            uint32_t arg = 0, result;
            int i;
            for (i = 0; argc == 4 && i < 3; ++i) {
                char *end;
                unsigned long value = strtoul(argv[i + 1], &end, 10);
                if (end == argv[i + 1] || *end || value > bounds[i]) break;
                arg |= (uint32_t)value << (8 * i);
            }
            if (i != 3 || !hcmd(HC_BREACH_VIEW, arg, &result) || result != 1) {
                fprintf(stderr, "harness: breach-view needs an open Breach cell and a heading in degrees\n");
                failed = 1;
            }
        } else if (!strcmp(argv[0], "opt") && argc >= 3) {          /* SP8 */
            uint32_t r, id = (uint32_t)strtoul(argv[1], NULL, 0), v = (uint32_t)strtoul(argv[2], NULL, 0);
            if (!hcmd(HC_OPT, (id & 0xFF) << 8 | (v & 0xFF), &r)) failed = 1;
            else if (r != v) {
                fprintf(stderr, "harness: %s:%d opt %u reads %u, not %u\n", path, lineno,
                        (unsigned)id, (unsigned)r, (unsigned)v);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "post") && argc >= 3) {
            core->busWrite32(core, MAILBOX_ADDR + 20, (uint32_t)atoi(argv[2]));
            core->busWrite32(core, MAILBOX_ADDR + 16, (uint32_t)atoi(argv[1]));
        } else if (!strcmp(argv[0], "town-fill") && argc >= 2) {
            uint32_t r;
            if (!hcmd(HC_TOWN_FILL, (uint32_t)strtoul(argv[1], NULL, 0), &r)) failed = 1;
        } else if (!strcmp(argv[0], "town-crc") || !strcmp(argv[0], "expect-town-crc")) {
            static uint32_t remembered;
            uint32_t r;
            if (!hcmd(HC_TOWN_CRC, 0, &r)) failed = 1;
            else if (!strcmp(argv[0], "town-crc")) remembered = r;
            else if (r != remembered) {
                fprintf(stderr, "harness: %s:%d town crc 0x%x, expected 0x%x\n", path, lineno,
                        (unsigned)r, (unsigned)remembered);
                failed = 1;
            }
        } else if (!strcmp(argv[0], "type")) {
            fprintf(stderr, "harness: %s:%d 'type' is not supported on GBA (skipped)\n",
                    path, lineno);
        } else {
            fprintf(stderr, "harness: %s:%d unknown command '%s'\n", path, lineno, argv[0]);
        }
    }
    fclose(f);
    return failed ? 1 : 0;
}

/* ---------------------------------------------------------------------- */
/* --save FILE: the flash is backed by FILE (created if missing, sized to
 * 128 KB by mGBA, written through a shared mapping as the game programs
 * it), exactly like a frontend's .sav file */
static int open_save(const char *path)
{
    if (!mCoreLoadSaveFile(core, path, false)) {
        fprintf(stderr, "harness: cannot open save file %s\n", path);
        return 0;
    }
    if (!quiet) printf("harness: save file %s\n", path);
    return 1;
}

static void report_save(const char *path)
{
    struct stat st;
    if (!quiet && !stat(path, &st))
        printf("harness: save file %s is %ld bytes\n", path, (long)st.st_size);
}

int main(int argc, char **argv)
{
    const char *rom = NULL, *script = NULL, *save = NULL, *record_path = NULL;
    int frames = 0, i, rc = 0;
    unsigned w = SCR_W, h = SCR_H;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--script") && i + 1 < argc) script = argv[++i];
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) shots_dir = argv[++i];
        else if (!strcmp(argv[i], "--save") && i + 1 < argc) save = argv[++i];
        else if (!strcmp(argv[i], "--record-rgb") && i + 1 < argc) record_path = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--fail-on-stub")) fail_on_stub = 1;
        else if (!strcmp(argv[i], "--quiet")) quiet = 1;
        else if (!strcmp(argv[i], "--worklog")) worklog = 1;
        else if (!strcmp(argv[i], "--no-fps-gates")) no_fps_gates = 1;          /* G1 */
        else if (!strcmp(argv[i], "--sync-keys")) sync_keys = 1;
        else if (!strcmp(argv[i], "--require-3d-floor")) require_3d_floor = 1;
        else if (!strcmp(argv[i], "--check-cover")) check_cover = 1;
        else if (!strcmp(argv[i], "--check-panels")) check_panels = 1;
        else if (!strcmp(argv[i], "--check-tears")) check_tears = 1;
        else if (!strcmp(argv[i], "--check-mix")) check_mix = 1;
        else if (!strcmp(argv[i], "--require-vblank-flips")) require_vblank_flips = 1;
        else if (!strcmp(argv[i], "--nm") && i + 1 < argc) load_nm(argv[++i]);
        else if (!strcmp(argv[i], "--golden") && i + 1 < argc) golden_path = argv[++i];   /* H2 */
        else if (argv[i][0] != '-' && !rom) rom = argv[i];
        else { fprintf(stderr, "harness: bad argument %s\n", argv[i]); return 2; }
    }
    if (scale < 1) scale = 1;
    if (scale > 4) scale = 4;
    if (!rom) {
        fprintf(stderr, "usage: harness ROM.gba [--script F] [--shots DIR] "
                "[--save F] [--record-rgb F] [--frames N] [--scale S] [--fail-on-stub] [--quiet] "
                "[--no-fps-gates] [--sync-keys --nm FILE] [--require-3d-floor --nm FILE] "
                "[--require-vblank-flips] [--check-cover --nm FILE] [--check-panels --nm FILE] [--check-tears] "
                "[--check-mix --nm FILE]\n");
        return 2;
    }
    if (sync_keys && !key_latch_addr) {
        fprintf(stderr, "harness: --sync-keys needs the matching ROM's gba_key_latch in --nm FILE\n");
        return 2;
    }
    if (check_cover && (!floor_status_addr || !cover_addr || !r3d_stats_addr)) {
        fprintf(stderr, "harness: --check-cover needs the matching ROM nm symbols\n");
        return 2;
    }
    if (check_panels && !stay_test_addr) {
        fprintf(stderr, "harness: --check-panels needs the matching ROM nm symbol\n");
        return 2;
    }
    if (check_mix && !mixer_addr) {
        fprintf(stderr, "harness: --check-mix needs the matching ROM nm symbol\n");
        return 2;
    }
    if (require_3d_floor && !floor_status_addr) {
        fprintf(stderr, "harness: --require-3d-floor needs the matching ROM nm symbol\n");
        return 2;
    }
    mkdir(shots_dir, 0755);
    vhash_shots = getenv("HARNESS_VHASH_SHOTS") != NULL;
    /* whole lines even when stdout and stderr go to one file (test-speed) */
    setvbuf(stdout, NULL, _IOLBF, 0);
    mLogSetDefaultLogger(&logger);
    core = mCoreFind(rom);
    if (!core || !core->init(core)) { fprintf(stderr, "harness: no core for %s\n", rom); return 2; }
    mCoreInitConfig(core, NULL);
    mCoreConfigSetDefaultValue(&core->config, "idleOptimization", "ignore");
    mCoreConfigSetDefaultIntValue(&core->config, "skipBios", 1);
    mCoreConfigSetDefaultIntValue(&core->config, "volume", 0x100);   /* else muted */
    mCoreConfigSetDefaultIntValue(&core->config, "mute", 0);
    mCoreLoadConfig(core);
    core->desiredVideoDimensions(core, &w, &h);
    if (w != SCR_W || h != SCR_H) {
        fprintf(stderr, "harness: unexpected video size %ux%u\n", w, h);
    }
    video = calloc((size_t)SCR_W * SCR_H, sizeof(color_t));
    core->setVideoBuffer(core, video, SCR_W);
    if (!mCoreLoadFile(core, rom)) { fprintf(stderr, "harness: cannot load %s\n", rom); return 2; }
    if (save && !open_save(save)) return 2;
    core->reset(core);
    if (record_path) {
        record_rgb = fopen(record_path, "wb");
        if (!record_rgb) { perror(record_path); core->deinit(core); free(video); return 2; }
    }
    if (record_path || check_tears) core->setAVStream(core, &record_stream);
    vframe_base = ((struct GBA *)core->board)->video.frameCounter;
    /* the cartridge has a 128 KB FLASH (FLASH1M_V103): tell mGBA up front
     * instead of letting it guess on first use, so the save can be
     * restored / exported (--save) */
    if (core->platform(core) == mPLATFORM_GBA)
        GBASavedataForceType(&((struct GBA *)core->board)->memory.savedata, SAVEDATA_FLASH1M);

    if (script) rc = run_script(script);
    for (i = 0; i < frames && !failed; i++) run_frame();
    if (!script && !frames) run_ticks(60);

    if (require_3d_floor) {
        unsigned status = core->busRead8(core, floor_status_addr);
        if ((status & 3u) != 1u) {
            fprintf(stderr, "harness: 3D readability floor FAIL (sticky status %u)\n", status);
            failed = 1;
        } else printf("harness: full-screen 3D views all 240x160, no violations\n");
    }
    if (check_cover) {
        if (!cover_frames || !cover_holes || cover_bad) {
            fprintf(stderr, "harness: hidden pixels FAIL (%u of %u frames, %u with characters before walls)\n",
                    cover_bad, cover_frames, cover_holes);
            failed = 1;
        } else printf("harness: hidden pixels: none shown in %u frames, %u with characters before walls\n",
                      cover_frames, cover_holes);
    }
    if (check_panels) {
        unsigned kept = core->busRead32(core, stay_test_addr + 4), wrong = core->busRead32(core, stay_test_addr + 8);
        if (!kept || wrong) {
            fprintf(stderr, "harness: panels left in the page FAIL (%u of %u differ)\n", wrong, kept);
            failed = 1;
        } else printf("harness: panels left in the page: %u, all as shown\n", kept);
    }
    if (check_tears) {
        if (tear_pictures < 100 || tear_bad) {
            fprintf(stderr, "harness: torn pictures FAIL (%u of %u)\n", tear_bad, tear_pictures);
            failed = 1;
        } else printf("harness: torn pictures: none of %u\n", tear_pictures);
    }
    if (check_mix) {
        if (mix_loud < 100 || mix_bad) {
            fprintf(stderr, "harness: mixed sound FAIL (%u of %u refreshes wrong, %u with sound)\n",
                    mix_bad, mix_frames, mix_loud);
            failed = 1;
        } else printf("harness: mixed sound: %u refreshes right, %u with sound, up to %u voices, %u samples at the limit\n",
                      mix_frames, mix_loud, mix_most, mix_limit);
    }
    if (require_vblank_flips) {
        if (!checked_flips) {
            fprintf(stderr, "harness: --require-vblank-flips needs a vhash-seq window\n");
            failed = 1;
        } else printf("harness: VBlank publication: %u hashed frames, scanlines %u..%u\n",
                      checked_flips, flip_line_min, flip_line_max);
    }
    if (record_path || check_tears) core->setAVStream(core, NULL);
    if (record_rgb) {
        if (fclose(record_rgb)) { perror(record_path); failed = 1; }
        record_rgb = NULL;
        if (!quiet) printf("harness: recorded %u RGB24 frames, 240x160, rate 16777216/280896 Hz: %s\n",
                           (unsigned)record_frames, record_path);
    }
    if (failed) rc = 1;
    if (!quiet) printf("harness: done after %u video frames, %u ticks: %s\n",
                       (unsigned)vframes(), (unsigned)ticks(), rc ? "FAIL" : "OK");
    core->deinit(core);
    if (save) report_save(save);
    free(video);
    free(logbuf);
    return rc;
}
