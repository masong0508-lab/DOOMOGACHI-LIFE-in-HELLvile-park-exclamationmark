/* The Boneyard Buffet's six lighting circuits. The map script owns which room
 * dims and the spotlight count. Combat keeps ownership of movement and shots. */
#include "levels_int.h"

#if LV_HAS_NEW
enum { FIXTURES = 6, NO_FIXTURE = 255, USE_REACH = 48 };
static struct {
    LvVm vm;
    uint8_t thing[FIXTURES];  /* authored thing indexes still available to use */
    uint8_t target;           /* slot in reach for this tick's A prompt */
    uint8_t band_cleared;
} buffet;

static void buffet_host(void *ctx, int op, int a, int b)
{
    LvVm *vm = ctx;
    const char *msg = NULL;
    if (op == LVO_ZONE && a < vm->x->zone_count) {
        const DoomoZone *z = &vm->x->zones[a];
        int x, y;
        for (y = z->y0; y <= z->y1; y++)
            for (x = z->x0; x <= z->x1; x++)
                vm->map->cells[y * vm->map->w + x].light = (uint8_t)b;
        MAP_CELLS_CHANGED(z->x0, z->y0, z->x1, z->y1);
    } else if (op == LVO_BARK || op == LVO_CAPTION) {
        /* One-line combat toasts fit the handheld. Lamp identity is fixed
         * by the map, but the player can visit the lamps in any order. */
        switch (a) {
        case 1500: msg = "Dinner and a show!"; break;
        case 1504: msg = "Find the three stage spotlights"; break;
        case 1510: msg = "Ball pit breaker off"; break;
        case 1511: msg = "Dining hall breaker off"; break;
        case 1512: msg = "Arcade breaker off"; break;
        case 1520: case 1521: case 1522:
            if (vm->var[0] < 3)
                msg = vm->var[0] == 1 ? "Spotlights out: 1/3" : "Spotlights out: 2/3";
            break;
        case 1523: msg = "All three spotlights out!"; break;
        case 1530: msg = "Gary takes a bow. Exit open!"; break;
        case 1540: msg = "The ball pit is a \"play area\"."; break;
        }
        if (msg) combat_toast(msg);
    }
}

void lv_buffet_begin(void)
{
    const DoomoMapDef *d = doomo_map.def;
    const DoomoMapExt *ext = map_ext_of(d);
    int i, a, n = 0;
    memset(buffet.thing, NO_FIXTURE, sizeof(buffet.thing));
    buffet.target = NO_FIXTURE;
    buffet.band_cleared = 0;
    if (lv_vm_begin(&buffet.vm, &doomo_map, ext, buffet_host, &buffet.vm) != LVERR_OK || !ext) return;
    for (i = 0; i < d->thing_count && n < FIXTURES; i++) {
        const DoomoThing *t = &d->things[i];
        if (!(map_thing_flags2(ext, i) & THF2_USABLE)) continue;
        for (a = 0; a < actor_slot_limit(); a++) {
            DoomoActor *actor = &doomo_actors[a];
            if (!(actor->flags & AF_USED) || actor->type != t->type ||
                actor->x != INT2FIX(t->x * CELLU + CELLU / 2) ||
                actor->y != INT2FIX(t->y * CELLU + CELLU / 2)) continue;
            /* Breaker boxes reuse the barrel sprite. Keep the circuit
             * available when gunfire or a stray blast hits the housing. */
            actor->flags &= (uint8_t)~AF_SHOOTABLE;
            buffet.thing[n++] = (uint8_t)i;
            break;
        }
    }
}

static int in_reach(const DoomoThing *t)
{
    int x = t->x * CELLU + CELLU / 2, y = t->y * CELLU + CELLU / 2;
    int dx = x - FIX2INT(doomo_player.x), dy = y - FIX2INT(doomo_player.y);
    int fl, pz, cs, sn, front, side;
    if (dx < -USE_REACH || dx > USE_REACH || dy < -USE_REACH || dy > USE_REACH ||
        dx * dx + dy * dy > USE_REACH * USE_REACH) return 0;
    cs = fx_cos(doomo_player.angle);
    sn = fx_sin(doomo_player.angle);
    front = cs * dx + sn * dy;
    side = cs * dy - sn * dx;
    if (front <= 0 || side > front || side < -front) return 0;
    fl = cw_floor(t->x, t->y);
    pz = FIX2INT(doomo_player.z);
    if (pz > fl + USE_REACH || pz < fl - USE_REACH) return 0;
    return cw_los(doomo_player.x, doomo_player.y, pz + FIX2INT(combat_px.view_h),
                  INT2FIX(x), INT2FIX(y), fl + 28);
}

void lv_buffet_input(void)
{
    int i;
    buffet.target = NO_FIXTURE;
    if (!buffet.vm.x || doomo_player.hp <= 0 || combat_s.exit_t) return;
    for (i = 0; i < FIXTURES; i++) {
        int id = buffet.thing[i];
        if (id == NO_FIXTURE || !in_reach(&buffet.vm.x->def->things[id])) continue;
        if (btn_pressed(BTN_A)) {
            input_consume_press(BTN_A);
            lv_vm_event(&buffet.vm, LVE_USE, id);
            buffet.thing[i] = NO_FIXTURE;
            audio_sfx(SFX_SELECT);
        } else {
            buffet.target = (uint8_t)i;
        }
        break;
    }
}

const char *lv_buffet_prompt(void)
{
    const DoomoThing *t;
    if (buffet.target == NO_FIXTURE) return NULL;
    t = &buffet.vm.x->def->things[buffet.thing[buffet.target]];
    return t->type == THING_PROP_LAMP ? STR_ICON_A " Cut spotlight" : STR_ICON_A " Throw breaker";
}

void lv_buffet_tick(void)
{
    /* Group 20 opens the stage exit in combat_on_kill. Let that same
     * completed event deliver the band's authored exit line. */
    if (!buffet.band_cleared && (combat_s.fired[20 >> 3] & (1u << (20 & 7)))) {
        lv_vm_event(&buffet.vm, LVE_CLEAR, 20);
        buffet.band_cleared = 1;
    }
    lv_vm_tick(&buffet.vm, FIX2INT(doomo_player.x) / CELLU, FIX2INT(doomo_player.y) / CELLU);
}
#endif
