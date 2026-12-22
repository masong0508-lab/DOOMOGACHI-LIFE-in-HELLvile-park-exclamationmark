/* pet_extra.inc - what the pet can do on one console only (Dec 22; owner: life).
 * Included by pet_scene.c. L on the pet's main screen opens it:
 *
 *   GBA        a pocket nap: the console really sleeps (STOP); hold L and R
 *              to wake it, and the pet tells you what it dreamed
 *   PS1        card sniffing: the pet smells the other games' saves on your
 *              memory card (it only reads their names) and picks a favourite
 *   PS2        the pet's clock: the console's own clock on the LCD, a
 *              greeting for the hour and the holidays, a chime on the hour
 *   Dreamcast  peek: the pet hides under a cup, and only the VMU's screen
 *              shows which; follow the cups on the TV
 *
 * A console that lacks the part (no VMU) offers nothing. Nothing new is
 * saved. Peek pays like the Play icon's game (pet_play_result). Host builds
 * compile all four; a test picks one with pet_extra_kind. The Saturn builds
 * the core in its PS1 configuration but has no card sniffing. */
enum { PX_NONE, PX_NAP, PX_SNIFF, PX_CLOCK, PX_PEEK };
#if defined(DOOMO_PLATFORM_GBA)
#define PX_KIND PX_NAP
#define PX_HAS_NAP 1
#elif defined(DOOMO_PLATFORM_SATURN)
#define PX_KIND PX_NONE
#elif defined(DOOMO_PLATFORM_PS1)
#define PX_KIND PX_SNIFF
#define PX_HAS_SNIFF 1
#elif defined(DOOMO_PLATFORM_PS2)
#define PX_KIND PX_CLOCK
#define PX_HAS_CLOCK 1
#elif defined(DOOMO_PLATFORM_DC)
#define PX_KIND PX_PEEK
#define PX_HAS_PEEK 1
#else
int pet_extra_kind;
#define PX_KIND pet_extra_kind
#define PX_HAS_NAP 1
#define PX_HAS_SNIFF 1
#define PX_HAS_CLOCK 1
#define PX_HAS_PEEK 1
#endif
#if defined(PX_HAS_NAP) || defined(PX_HAS_SNIFF) || defined(PX_HAS_CLOCK) || defined(PX_HAS_PEEK)
#define PX_HAS_ANY 1
#endif

/* Dreamcast: what the VMU shows (dc/src/vmupet.c). 0 the living pet, 1..3
 * the pet going under that cup, 4 a question mark. */
int pet_peek_view;

#define SNIFF_MAX 15                    /* a card has 15 blocks */
static struct {
    uint8_t ready, step, page, n;
    int16_t t;
#ifdef PX_HAS_SNIFF
    char name[SNIFF_MAX][21];
    int8_t fav;
#endif
#ifdef PX_HAS_CLOCK
    PlatClock now;
    uint8_t chime, rang;
#endif
#ifdef PX_HAS_PEEK
    uint8_t cup, a, b, swaps, pick, round, score;
#endif
} X;

#ifdef PX_HAS_CLOCK
static void px_text2(int x, int y, const char *s, int v)       /* twice the size */
{
    for (; *s; s++, x += 12) {
        int c = (unsigned char)*s, col, row;
        if (c < FONT_FIRST || c > FONT_LAST) continue;
        for (col = 0; col < 5; col++)
            for (row = 0; row < 8; row++)
                if (doomo_font[c - FONT_FIRST][col] & (1 << row)) lcd_rect(x + col * 2, y + row * 2, 2, 2, v);
    }
}
#endif

#ifdef PX_HAS_ANY
static void px_pet(int x, int y, int frame, int flip)
{
    render_cached(pet_form_now(), frame);
    lcd_sprite(x, y, spr, flip, 0);
}
#endif

/* Is the console's part there? Asked when the scene opens and once a second. */
static void px_check(void)
{
    X.ready = 0;
#ifdef PX_HAS_NAP
    if (PX_KIND == PX_NAP) X.ready = 1;
#endif
#ifdef PX_HAS_SNIFF
    if (PX_KIND == PX_SNIFF) X.ready = 1;
#endif
#ifdef PX_HAS_CLOCK
    if (PX_KIND == PX_CLOCK) X.ready = (uint8_t)(plat_wall_clock(&X.now) != 0);
#endif
#ifdef PX_HAS_PEEK
    if (PX_KIND == PX_PEEK) X.ready = (uint8_t)(plat_lcd48(NULL) != 0);
#endif
}

static const char *px_verb(void)
{
#ifdef PX_HAS_NAP
    if (PX_KIND == PX_NAP) return "Pocket nap";
#endif
#ifdef PX_HAS_SNIFF
    if (PX_KIND == PX_SNIFF) return "Sniff card";
#endif
#ifdef PX_HAS_CLOCK
    if (PX_KIND == PX_CLOCK) return "Clock";
#endif
#ifdef PX_HAS_PEEK
    if (PX_KIND == PX_PEEK) return "Peek";
#endif
    return "";
}

#ifdef PX_HAS_ANY
static void px_step(int step) { X.step = (uint8_t)step; X.t = 0; }
#endif

#ifdef PX_HAS_NAP
/* ---- the pocket nap (GBA) ---- */
enum { NAP_ASK, NAP_DOZE, NAP_DREAM, DREAMS = 6 };
static const struct { const uint8_t *art; uint8_t h, w; const char *line; } dreams[DREAMS] = {
    { snack_bits, 6, 8, "Dreamed of endless cupcakes" },
    { meal_bits, 6, 8, "Dreamed of a rice bowl sofa" },
    { duck_big, 7, 8, "Dreamed of a duck parade" },
    { heart_bits, 6, 7, "Dreamed that you were the pet" },
    { skull_bits, 6, 7, "Dreamed of a polite demon" },
    { poop_bits, 7, 8, "Won't talk about that dream" }
};

static void nap_update(void)
{
    if (X.step == NAP_ASK) {
        if (btn_pressed(BTN_B)) { press_fx(2); set_mode(M_MAIN); }
        else if (btn_pressed(BTN_A)) { press_fx(1); px_step(NAP_DOZE); }
    } else if (X.step == NAP_DOZE) {
        if (X.t < 45) return;
        if (!plat_pocket_nap()) {                       /* a skipped tick: again on the next */
            if (X.t > 75) set_mode(M_MAIN);
            return;
        }
        X.page = (uint8_t)(doomo_hash32(plat_ticks() + X.n * 977u) % DREAMS);
        X.n++;
        px_step(NAP_DREAM);
        audio_sfx(SFX_HAPPY);
    } else if (X.t > 200 || (X.t > 20 && btn_pressed(BTN_A | BTN_B))) set_mode(M_MAIN);
}

static void nap_draw(uint32_t t)
{
    int doze = X.step == NAP_DOZE;
    lcd_background(doze && X.t > 25);
    if (X.step == NAP_DREAM) {
        px_pet(2, 12, X.t < 40 ? PET_ANIM_HAPPY : (X.t / 16) & 1 ? PET_ANIM_IDLE0 : PET_ANIM_HAPPY, 0);
        lcd_rect(40, 4, 18, 13, 1);                     /* the thought bubble */
        lcd_rect(41, 5, 16, 11, 3);
        lcd_rect(36, 18, 3, 3, 1);
        lcd_dot(33, 22, 1);
        lcd_bits(45, 7, dreams[X.page].art, dreams[X.page].h, dreams[X.page].w, 1);
        return;
    }
    if (doze && X.t > 25) { lcd_text_center(18, "z z z", 2); return; }
    px_pet(LW / 2 - PET_SPR / 2, 10, doze ? PET_ANIM_SLEEP : (t / 24) & 1 ? PET_ANIM_IDLE1 : PET_ANIM_IDLE0, 0);
    lcd_text_center(1, doze ? "Zzz" : "NAP?", 1);
}
#endif

#ifdef PX_HAS_SNIFF
/* ---- card sniffing (PS1) ---- */
static const char *const smells[12] = {
    "Smells like burnt rubber", "Smells like a wet dungeon", "Smells like old crystals",
    "Smells like a long cutscene", "Smells like loading screens", "Smells like a crate. A good crate",
    "Smells like victory and crumbs", "Smells like a save at 3 AM", "Smells like 99 unused potions",
    "Smells like fog. So much fog", "Smells like the very last boss", "Smells like somebody's sibling"
};
enum { SNIFF_WAIT, SNIFF_LIST };

static uint32_t sniff_hash(int i)
{
    uint32_t h = 5381;
    const char *s = X.name[i];
    while (*s) h = h * 33u ^ (uint8_t)*s++;
    return doomo_hash32(h);
}

static int sniff_ours(int i)                    /* 1 this game's file, 2 the sequel's */
{
    return !strncmp(X.name[i], "BASLUS-DOOMO", 12) ? 1 : !strncmp(X.name[i], "BASLUS-HOOF", 11) ? 2 : 0;
}

static void sniff_update(void)
{
    int i;
    if (btn_pressed(BTN_B)) { press_fx(2); set_mode(M_MAIN); return; }
    if (X.step == SNIFF_WAIT) {
        if (X.t != 40) return;
        i = plat_card_sniff(X.name, SNIFF_MAX);
        X.n = (uint8_t)DOOMO_CLAMP(i, 0, SNIFF_MAX);
        X.page = 0;
        X.fav = -1;
        px_step(SNIFF_LIST);
        audio_sfx(X.n ? SFX_HAPPY : SFX_SAD);
        return;
    }
    if (!X.n) return;
    if (btn_repeat(BTN_RIGHT)) { X.page = (uint8_t)((X.page + 1) % X.n); press_fx(0); }
    if (btn_repeat(BTN_LEFT)) { X.page = (uint8_t)((X.page + X.n - 1) % X.n); press_fx(0); }
    if (btn_pressed(BTN_A) && X.fav < 0) {      /* the same card always has the same favourite */
        X.fav = 0;
        for (i = 1; i < X.n; i++) if (sniff_hash(i) > sniff_hash(X.fav)) X.fav = (int8_t)i;
        X.page = (uint8_t)X.fav;
        X.t = 0;
        press_fx(1);
        audio_sfx(SFX_HAPPY);
    }
}

static const char *sniff_line(void)
{
    int ours;
    if (X.step == SNIFF_WAIT) return "Sniffing the MEMORY CARD...";
    if (!X.n) return "No other games in there";
    if (X.fav == (int)X.page) return "The favourite smell of all";
    ours = sniff_ours(X.page);
    return ours == 1 ? "Smells like home. It's us!" : ours == 2 ? "Smells like Park pegs and song" :
           smells[sniff_hash(X.page) % 12u];
}

static void sniff_draw(uint32_t t)
{
    char b[12];
    int i;
    const char *s;
    lcd_background(0);
    if (X.step == SNIFF_WAIT) {
        px_pet(6 + ((X.t / 4) & 1) * 2 + X.t / 6, 10, (X.t / 8) & 1 ? PET_ANIM_EAT : PET_ANIM_IDLE0, 0);
        lcd_text(2, 1, "SNIFF", (t / 8) & 1 ? 1 : 2);
        lcd_rect(LW - 15, 24, 12, 14, 1);               /* the card */
        lcd_rect(LW - 13, 26, 8, 5, 3);
        return;
    }
    if (!X.n) {
        px_pet(LW / 2 - PET_SPR / 2, 10, PET_ANIM_SAD, 0);
        lcd_text_center(1, "EMPTY", 1);
        return;
    }
    s = X.name[X.page];
    if (sniff_ours(X.page) == 1) s = "OUR SAVE";
    else if (sniff_ours(X.page) == 2) s = "HOOF";
    else if (strlen(s) > 2) s += 2;                     /* BASLUS-00000NAME: skip the maker's two letters */
    for (i = 0; i < 10 && s[i]; i++) b[i] = s[i] >= ' ' && s[i] <= '~' ? s[i] : '-';
    b[i] = 0;
    lcd_text_center(1, b, 1);
    px_pet(0, 11, X.fav == (int)X.page || X.t < 20 ? PET_ANIM_HAPPY : (t / 16) & 1 ? PET_ANIM_EAT : PET_ANIM_IDLE0, 0);
    doomo_snprintf(b, sizeof(b), "%d/%d", X.page + 1, X.n);
    lcd_text(LW - 1 - (int)strlen(b) * 6, 34, b, 2);
    if (X.fav == (int)X.page) lcd_bits(44, 15 - (int)((t / 10) & 1), heart_bits, 6, 7, 1);
}
#endif

#ifdef PX_HAS_CLOCK
/* ---- the clock (PS2) ---- */
static const char *clock_line(void)
{
    int h = X.now.hour, md = X.now.month * 100 + X.now.day;
    if (md == 101) return "Happy New Year!";
    if (md == 214) return "Will you be my Boreagotchi?";
    if (md == 1031) return "Boo! Happy Halloween!";
    if (md == 1224 || md == 1225) return "Happy holidays from Hellvile!";
    if (md == 1231) return "One more year, same egg";
    return h < 5 ? "It's late. One more minute?" : h < 11 ? "Good morning! Breakfast?" :
           h < 14 ? "It's lunch o'clock" : h < 18 ? "Afternoon. Snack weather" :
           h < 22 ? "Good evening! Stay a while" : "Nearly bedtime. Nearly";
}

static void clock_update(void)
{
    if (X.t % 15 == 0) plat_wall_clock(&X.now);
    if (btn_pressed(BTN_B)) { press_fx(2); set_mode(M_MAIN); return; }
    if (btn_pressed(BTN_A)) { X.chime ^= 1; press_fx(1); }
    if (X.now.minute) X.rang = 0;
    else if (!X.rang && X.now.second < 20) {            /* on the hour, once */
        X.rang = 1;
        px_step(0);
        X.page = 90;                                    /* three seconds of dancing */
    }
    if (X.page) {
        X.page--;
        if (X.chime && X.page % 20 == 10) audio_sfx(SFX_BELL);
    }
}

static void clock_draw(uint32_t t)
{
    static const char mon[12][4] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
    char b[8];
    int night = X.now.hour < 5 || X.now.hour >= 22;
    lcd_background(0);
    doomo_snprintf(b, sizeof(b), "%02d%c%02d", X.now.hour, X.now.second & 1 ? ' ' : ':', X.now.minute);
    px_text2(3, 1, b, 1);
    px_pet(X.page ? 1 + ((X.page / 6) & 1) * 3 : 1, 14,
           X.page ? PET_ANIM_HAPPY : night ? PET_ANIM_SLEEP : (t % 120) < 8 ? PET_ANIM_IDLE1 : PET_ANIM_IDLE0,
           X.page && ((X.page / 12) & 1));
    lcd_text(38, 19, mon[DOOMO_CLAMP(X.now.month - 1, 0, 11)], 1);
    doomo_snprintf(b, sizeof(b), "%d", X.now.day);
    lcd_text(41, 28, b, 1);
    if (X.chime) lcd_text(LW - 7, 36, STR_ICON_NOTE, 1);
}
#endif

#ifdef PX_HAS_PEEK
/* ---- peek (Dreamcast) ---- */
enum { PEEK_HIDE, PEEK_SWAP, PEEK_PICK, PEEK_SHOW, PEEK_END, PEEK_ROUNDS = 5 };

static void peek_hide(void)
{
    X.cup = (uint8_t)rng_range(&doomo_rng, 3);
    X.swaps = (uint8_t)(3 + X.round);
    X.pick = 1;
    pet_peek_view = 1 + X.cup;
    px_step(PEEK_HIDE);
}

static int peek_swap_ticks(void) { return 16 - X.round * 2; }

static void peek_swap(void)
{
    static const uint8_t pair[3][2] = { { 0, 1 }, { 1, 2 }, { 0, 2 } };
    int k = rng_range(&doomo_rng, 3);
    X.a = pair[k][0];
    X.b = pair[k][1];
    px_step(PEEK_SWAP);
    audio_sfx(SFX_BLIP);
}

static void peek_update(void)
{
    if (btn_pressed(BTN_B)) { press_fx(2); set_mode(M_MAIN); return; }
    switch (X.step) {
    case PEEK_HIDE:
        if (X.t < 60) break;
        pet_peek_view = 4;
        peek_swap();
        break;
    case PEEK_SWAP:
        if (X.t < peek_swap_ticks()) break;
        if (X.cup == X.a) X.cup = X.b;
        else if (X.cup == X.b) X.cup = X.a;
        if (--X.swaps) peek_swap();
        else px_step(PEEK_PICK);
        break;
    case PEEK_PICK:
        if (btn_repeat(BTN_LEFT) && X.pick > 0) { X.pick--; press_fx(0); }
        if (btn_repeat(BTN_RIGHT) && X.pick < 2) { X.pick++; press_fx(0); }
        if (btn_pressed(BTN_A)) {
            press_fx(1);
            if (X.pick == X.cup) X.score++;
            audio_sfx(X.pick == X.cup ? SFX_HAPPY : SFX_SAD);
            pet_peek_view = 0;
            px_step(PEEK_SHOW);
        }
        break;
    case PEEK_SHOW:
        if (X.t < 45) break;
        if (++X.round < PEEK_ROUNDS) { peek_hide(); break; }
        pet_play_result(X.score >= 3);
        audio_sfx(X.score >= 3 ? SFX_HAPPY : SFX_SAD);
        px_step(PEEK_END);
        break;
    default:
        if (X.t > 90 || (X.t > 10 && btn_pressed(BTN_A))) set_mode(M_MAIN);
        break;
    }
}

static void peek_cup(int x, int y)
{
    int i;
    for (i = 0; i < 12; i++) lcd_rect(x - 5 - i / 4, y + i, 11 + i / 4 * 2, 1, 1);
    lcd_rect(x - 3, y + 2, 2, 7, 3);                    /* a shine */
}

static void peek_draw(uint32_t t)
{
    char b[8];
    int i;
    lcd_background(0);
    if (X.step == PEEK_END) {
        px_pet(LW / 2 - PET_SPR / 2, 10, X.score >= 3 ? PET_ANIM_HAPPY : PET_ANIM_SAD, 0);
        doomo_snprintf(b, sizeof(b), "%d/5", X.score);
        lcd_text_center(1, b, 1);
        return;
    }
    if (X.step == PEEK_SHOW) px_pet(10 + X.cup * 22 - PET_SPR / 2, 10, X.pick == X.cup ? PET_ANIM_HAPPY : PET_ANIM_IDLE1, 0);
    for (i = 0; i < 3; i++) {
        int x = 10 + i * 22, y = 24;
        if (X.step == PEEK_SWAP && (i == X.a || i == X.b)) {
            int n = peek_swap_ticks(), to = i == X.a ? X.b : X.a, k = X.t < n ? X.t : n;
            int arc = k * (n - k) * 4 * 9 / (n * n);
            x += (to - i) * 22 * k / n;
            y += i == X.a ? -arc : arc / 2;
        }
        if (X.step == PEEK_SHOW && i == X.cup) continue;
        peek_cup(x, y);
        if (X.step == PEEK_PICK && i == X.pick) lcd_text(x - 2, 14 + (int)((t / 8) & 1), STR_ICON_ARROW_D, 1);
    }
    if (X.step == PEEK_HIDE && ((X.t / 8) & 1)) lcd_text_center(4, "LOOK DOWN", 1);
    doomo_snprintf(b, sizeof(b), "%d", X.round + 1);
    if (X.step == PEEK_PICK) lcd_text(1, 1, b, 2);
}
#endif

/* ---- what pet_scene.c calls ---- */
static int px_can_open(void)
{
    if (!X.ready || !pet_exists()) return 0;
    /* an egg can nap, sniff and tell the time; it cannot hide under a cup */
    return PX_KIND != PX_PEEK || (pet()->stage != PET_STAGE_EGG && !asleep());
}

static void px_open(void)
{
    set_mode(M_EXTRA);
    X.step = X.page = 0;
    X.t = 0;
#ifdef PX_HAS_PEEK
    if (PX_KIND == PX_PEEK) { X.round = X.score = 0; peek_hide(); }
#endif
}

static void px_update(void)
{
    if (X.t < 0x7000) X.t++;
#ifdef PX_HAS_NAP
    if (PX_KIND == PX_NAP) nap_update();
#endif
#ifdef PX_HAS_SNIFF
    if (PX_KIND == PX_SNIFF) sniff_update();
#endif
#ifdef PX_HAS_CLOCK
    if (PX_KIND == PX_CLOCK) clock_update();
#endif
#ifdef PX_HAS_PEEK
    if (PX_KIND == PX_PEEK) peek_update();
#endif
}

static void px_draw(uint32_t t)
{
    (void)t;
#ifdef PX_HAS_NAP
    if (PX_KIND == PX_NAP) nap_draw(t);
#endif
#ifdef PX_HAS_SNIFF
    if (PX_KIND == PX_SNIFF) sniff_draw(t);
#endif
#ifdef PX_HAS_CLOCK
    if (PX_KIND == PX_CLOCK) clock_draw(t);
#endif
#ifdef PX_HAS_PEEK
    if (PX_KIND == PX_PEEK) peek_draw(t);
#endif
}

/* The prompt bar's rows; returns the new count. */
static int px_prompts(UiPrompt *p)
{
    int n = 0;
    (void)p;
#define PR(b, pr, v) do { p[n].btn = (uint16_t)(b); p[n].prio = (uint8_t)(pr); p[n].verb = (v); n++; } while (0)
#ifdef PX_HAS_NAP
    if (PX_KIND == PX_NAP) {
        if (X.step == NAP_ASK) {
            PR(BTN_A, 0, "Sleep");
            PR(BTN_L | BTN_R, 0, "Wakes it");
            PR(BTN_B, 1, "Back");
        } else if (X.step == NAP_DREAM) PR(0, 0, dreams[X.page].line);
        else PR(0, 0, "Good night, pocket");
    }
#endif
#ifdef PX_HAS_SNIFF
    if (PX_KIND == PX_SNIFF) {
        PR(0, 0, sniff_line());
        if (X.step == SNIFF_LIST && X.n) {
            PR(BTN_LEFT | BTN_RIGHT, 2, "Next");
            if (X.fav < 0) PR(BTN_A, 1, "Best?");
        }
        PR(BTN_B, 3, "Back");
    }
#endif
#ifdef PX_HAS_CLOCK
    if (PX_KIND == PX_CLOCK) {
        PR(0, 0, clock_line());
        PR(BTN_A, 1, X.chime ? "Chime off" : "Chime on");
        PR(BTN_B, 2, "Back");
    }
#endif
#ifdef PX_HAS_PEEK
    if (PX_KIND == PX_PEEK) {
        if (X.step == PEEK_HIDE) PR(0, 0, "Look at your VMU!");
        else if (X.step == PEEK_SWAP) PR(0, 0, "Follow the cup");
        else if (X.step == PEEK_PICK) { PR(BTN_LEFT | BTN_RIGHT, 1, "Cup"); PR(BTN_A, 0, "Lift it"); }
        else if (X.step == PEEK_SHOW) PR(0, 0, X.pick == X.cup ? "Found you!" : "Over here!");
        else PR(BTN_A, 0, "OK");
        if (X.step != PEEK_END) PR(BTN_B, 2, "Back");
    }
#endif
#undef PR
    return n;
}
