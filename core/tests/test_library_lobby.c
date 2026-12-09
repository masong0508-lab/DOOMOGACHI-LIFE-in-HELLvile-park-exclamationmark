/* The Library's retained paragraph must leave the complete animated lobby
 * identical to drawing every frame. The native cache checks the GBA panel
 * rules, including translated glyphs and the one-pixel font shadow. */
#include "test.h"
#include "../src/lib_int.h"

enum { LOBBY_FRAMES=1120, QUILLBY=123 };
typedef struct {
    unsigned lobby_frames, paragraph_hits, stale_hits;
    NatPanelStats panels;
} LobbyRun;

static uint32_t picture(void)
{
    uint32_t hash=2166136261u;
    for (int i=0;i<nat_w*nat_h;i++) hash=(hash^nat_fb[i])*16777619u;
    return hash;
}

static void set_res(int w,int h)
{
    NatOptions o={0};
    o.w=w; o.h=h; o.seed=0x5EED1234u; o.quiet=1; o.save_dir=test_tmp_dir;
    nat_init(&o);
}

static void setup(int font,int language)
{
    doomo_init();
    test_reset();
    portrait_cache_reset();
    memset(&lib_b,0,sizeof lib_b);
    town_new(TOWN_FREEPLAY,4242,TOWN_POP_PREMADE);
    sim_init();
    doomo_town.minute=12*60;
    opt_set(OPT_FONT_STYLE,font);
    opt_set(OPT_LANGUAGE,language);
    scene_set(&SCENE_LIBRARY,0);
    ui_toast_clear();
}

static uint32_t itinerary(int f,int font,int language)
{
    /* Every shelf selection. Both gated books are actually rejected, so
     * their temporary unlock advice and later blurb must invalidate text. */
    if (f==20 || f==45 || f==70 || f==95 || f==120 || f==230 || f==340)
        return BTN_RIGHT;
    if (f==125 || f==235 || f==365 || f==385) return BTN_A;
    if (f==390) {
        /* Pop the real Field Guide with its detail page still opening.
         * The wing's detail/turn counters remain stale in the lobby. */
        if (scene_top()!=&SCENE_LIB_HELP || !lib_b.detail || lib_b.dt>=12)
            test_fail(__FILE__,__LINE__,"Field Guide did not leave an opening detail page");
        scene_pop();
    }
    if (f==420) opt_set(OPT_FONT_STYLE,(font+1)%3);
    if (f==450) opt_set(OPT_LANGUAGE,lang_next(language,1));
    if (f==480) opt_set(OPT_FONT_STYLE,(font+2)%3);
    if (f==510) doomo_town.minute=21*60;
    if (f==670) test_res(QUILLBY)->status=RES_POSSESSED;
    if (f==830) test_res(QUILLBY)->status=RES_SOUL_LOST;
    if (f==990) test_res(QUILLBY)->status=RES_DEAD;
    if (f==1070) {
        test_res(QUILLBY)->status=RES_ALIVE;
        doomo_town.minute=12*60;
    }
    return 0;
}

static LobbyRun run(int cache,int font,int language,int frames,uint32_t *out)
{
    LobbyRun result={0};
    nat_panel_cache=cache;
    nat_panel_reset();
    setup(font,language);
    for (int f=0;f<frames;f++) {
        unsigned kept=nat_panel_stats.kept;
        uint32_t buttons=itinerary(f,font,language);
        plat_begin_frame(); doomo_frame(buttons); plat_end_frame();
        out[f]=picture();
        if ((f==125 && library_wing_open(LIB_WING_JUKEBOX)) ||
            (f==235 && library_wing_open(LIB_WING_GALLERY)) ||
            ((f==125 || f==235) && scene_top()!=&SCENE_LIBRARY))
            test_fail(__FILE__,__LINE__,"locked-book fixture did not reject entry");
        if (scene_top()==&SCENE_LIBRARY) {
            ++result.lobby_frames;
            /* The lobby has only its paragraph and the separate hint
             * panel. Two keeps in one frame prove paragraph retention;
             * the pre-existing hint alone must not satisfy this check. */
            if (nat_panel_stats.kept-kept>=2) {
                ++result.paragraph_hits;
                if (f>=392 && f<410) ++result.stale_hits;
            }
        }
    }
    result.panels=nat_panel_stats;
    nat_panel_cache=0;
    opt_set(OPT_LANGUAGE,LANG_EN);
    return result;
}

static int compare(int w,int h,int font,int language)
{
    static uint32_t off[LOBBY_FRAMES],on[LOBBY_FRAMES];
    LobbyRun kept;
    char message[400];
    set_res(w,h);
    run(0,font,language,LOBBY_FRAMES,off); /* warm scene-local art/text caches */
    run(0,font,language,LOBBY_FRAMES,off);
    kept=run(1,font,language,LOBBY_FRAMES,on);
    for (int f=0;f<LOBBY_FRAMES;f++) {
        if (off[f]!=on[f]) {
            static uint8_t expected[NAT_MAX_W*NAT_MAX_H];
            char path[600];
            int pixels=0,x0=w,y0=h,x1=-1,y1=-1;
            run(0,font,language,f+1,off);
            memcpy(expected,nat_fb,(size_t)(w*h));
            snprintf(path,sizeof path,"%s/library_lobby_%d_font%d_%s_off.png",
                     test_tmp_dir,w,font,doomo_lang_info[language].code);
            nat_png_write(path,nat_fb,w,h,2);
            run(1,font,language,f+1,on);
            snprintf(path,sizeof path,"%s/library_lobby_%d_font%d_%s_on.png",
                     test_tmp_dir,w,font,doomo_lang_info[language].code);
            nat_png_write(path,nat_fb,w,h,2);
            for (int i=0;i<w*h;i++) if (expected[i]!=nat_fb[i]) {
                ++pixels;
                x0=DOOMO_MIN(x0,i%w); y0=DOOMO_MIN(y0,i/w);
                x1=DOOMO_MAX(x1,i%w); y1=DOOMO_MAX(y1,i/w);
            }
            snprintf(message,sizeof message,"Library %dx%d font%d %s: frame%d differs "
                     "(%d pixels at %d,%d..%d,%d)",w,h,font,doomo_lang_info[language].code,
                     f,pixels,x0,y0,x1,y1);
            test_fail(__FILE__,__LINE__,message);
            return 0;
        }
    }
    if (kept.panels.rule || kept.paragraph_hits<=kept.lobby_frames/2 || kept.stale_hits<8) {
        snprintf(message,sizeof message,"Library %dx%d font%d %s: %u paragraph keeps/%u lobby frames, "
                 "%u after stale detail, %u panel rules (%s)",w,h,font,doomo_lang_info[language].code,
                 kept.paragraph_hits,kept.lobby_frames,kept.stale_hits,kept.panels.rule,
                 kept.panels.first_rule ? kept.panels.first_rule : "none");
        test_fail(__FILE__,__LINE__,message);
        return 0;
    }
    printf("      Library %dx%d font%d %s: %d full-frame matches, %u paragraph keeps, "
           "%u after stale detail, zero panel rules\n",w,h,font,doomo_lang_info[language].code,
           LOBBY_FRAMES,kept.paragraph_hits,kept.stale_hits);
    return !test_failed_now();
}

TEST(library_lobby_retained_paragraph_240x160)
{
    for (int language=0;language<LANG_COUNT;language++) {
        if (!doomo_lang_info[language].ready) continue;
        for (int font=0;font<3;font++) CHECK(compare(240,160,font,language));
    }
    set_res(240,160);
}

TEST(library_lobby_retained_paragraph_320x240)
{
    for (int language=0;language<LANG_COUNT;language++) {
        if (!doomo_lang_info[language].ready) continue;
        for (int font=0;font<3;font++) CHECK(compare(320,240,font,language));
    }
    set_res(240,160);
}
