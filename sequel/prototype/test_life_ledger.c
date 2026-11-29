#include "life_ledger.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, failed;
#define C(x) do { ++checks; if (!(x)) { ++failed; fprintf(stderr,"line %d: %s\n",__LINE__,#x); } } while (0)
int main(void)
{
    HoofLedger s = {0}, loaded = {0};
    uint8_t wire[HOOF_WIRE], early[HOOF_WIRE], broken[HOOF_WIRE];
    unsigned i, j, reveals = 0;
    C(!hoof_new(&s, HOOF_NONE));
    C(hoof_new(&s, 1000)); C(s.left == 100 && !s.pending && hoof_visible(&s) == -1);
    C(!hoof_choose(&s, 10, 1)); C(!hoof_switch(&s, 7, 0));
    C(hoof_switch(&s, 123, 1)); C(s.left == 100 && s.actor == 123);
    C(hoof_death(&s, 1000, 1) == HOOF_IGNORED);
    C(hoof_death(&s, 123, 0) == HOOF_IGNORED);
    C(hoof_encode(&s, early, sizeof early));
    for (i = 1; i <= 100; ++i) {
        uint32_t old = s.actor, next = 2000u + i;
        HoofDeath result = hoof_death(&s, old, i);
        if (result == HOOF_REVEALED) ++reveals;
        C(result == (i == 90 ? HOOF_REVEALED : i == 100 ? HOOF_EXHAUSTED : HOOF_LOST));
        C(s.left == 100 - i && s.pending && s.actor == old);
        C(hoof_visible(&s) == (i < 90 ? -1 : (int)(100 - i)));
        C(hoof_death(&s, old, i) == HOOF_IGNORED && s.left == 100 - i);
        C(!hoof_switch(&s, next, 1)); C(!hoof_choose(&s, old, 1));
        C(!hoof_choose(&s, next, 0)); C(!hoof_choose(&s, HOOF_NONE, 1));
        C(hoof_encode(&s, wire, sizeof wire)); C(hoof_decode(&loaded, wire, sizeof wire));
        C(loaded.left == s.left && loaded.actor == s.actor && loaded.event == s.event && loaded.pending == s.pending);
        for (j = 0; j < HOOF_WIRE; ++j) {
            memcpy(broken, wire, sizeof wire); broken[j] ^= 1;
            C(!hoof_decode(&loaded, broken, sizeof broken));
            C(loaded.left == s.left && loaded.actor == s.actor && loaded.event == s.event && loaded.pending == s.pending);
        }
        C(!hoof_decode(&loaded, wire, sizeof wire - 1));
        C(hoof_choose(&s, next, 1) == (i < 100));
        if (i < 100) {
            C(!s.pending && s.actor == next);
            C(hoof_death(&s, next, i) == HOOF_IGNORED && s.left == 100 - i);
        }
    }
    C(reveals == 1); C(!hoof_choose(&s, 5, 1));
    C(hoof_death(&s, s.actor, 101) == HOOF_IGNORED && s.left == 0);
    C(hoof_decode(&s, early, sizeof early)); C(s.left == 100 && hoof_visible(&s) == -1);
    C(hoof_new(&s, 1)); C(s.actor == 1 && s.event == 0 && !s.pending && s.left == 100);
    s.left = 101; C(!hoof_encode(&s, wire, sizeof wire));
    printf("Hoof life ledger: %u checks, %u failures\n", checks, failed);
    return failed != 0;
}
