#include "relief_story.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned cases;

static void text_fits(const char *text, size_t columns)
{
    assert(text && text[0] && strlen(text) <= columns);
    for (const char *p = text; *p; ++p) assert(*p >= 32 && *p <= 126);
}

static HoofRelief order_at(unsigned stage, unsigned actor)
{
    HoofRelief order = {(uint8_t)stage, 0, 0};
    if (stage >= HOOF_RELIEF_CARRYING) order.courier = (uint8_t)(actor + 1);
    if (stage == HOOF_RELIEF_FILED) order.filer = (uint8_t)(2 - actor);
    return order;
}

int main(void)
{
    /* Reading and cancelling must never advance a delivery or grant its
     * reward. Only the last separate input can request one model action. */
    for (unsigned actor = 0; actor < 2; ++actor) {
        for (unsigned stage = 0; stage <= HOOF_RELIEF_FILED; ++stage) {
            HoofRelief order = order_at(stage, actor), before = order;
            HoofReliefScene scene = {0};
            assert(hoof_relief_scene_begin(&scene, &order, 1, actor));
            assert(scene.open && scene.page == 0 && scene.actor == actor);
            for (unsigned page = 0; page < 2; ++page) {
                const HoofReliefPage *content = hoof_relief_scene_content(&scene);
                assert(content);
                text_fits(content->title, 34);
                for (unsigned line = 0; line < 3; ++line) text_fits(content->line[line], 34);
                for (unsigned who = 0; who < 2; ++who) text_fits(content->reply[who], 31);
                assert(!memcmp(&order, &before, sizeof order));
                int next = hoof_relief_scene_next(&scene, &order, actor);
                assert(next == (page == 0 ? HOOF_SCENE_PAGE :
                    stage == HOOF_RELIEF_FILED ? HOOF_SCENE_CLOSE : HOOF_SCENE_COMMIT));
            }
            assert(!scene.open && !hoof_relief_scene_content(&scene));
            assert(hoof_relief_scene_next(&scene, &order, actor) == HOOF_SCENE_WAIT);
            assert(!memcmp(&order, &before, sizeof order));
            ++cases;

            for (unsigned page = 0; page < 2; ++page) {
                assert(hoof_relief_scene_begin(&scene, &order, 1, actor));
                if (page) assert(hoof_relief_scene_next(&scene, &order, actor) == HOOF_SCENE_PAGE);
                hoof_relief_scene_leave(&scene);
                assert(hoof_relief_scene_next(&scene, &order, actor) == HOOF_SCENE_WAIT);
                assert(!memcmp(&order, &before, sizeof order));
                assert(hoof_relief_scene_begin(&scene, &order, 1, actor) && scene.page == 0);
                ++cases;
            }
            /* Both the reading page and final confirmation must reject a
             * different resident or stage without emitting a late commit. */
            for (unsigned page = 0; page < 2; ++page) {
                assert(hoof_relief_scene_begin(&scene, &order, 1, actor));
                if (page) assert(hoof_relief_scene_next(&scene, &order, actor) == HOOF_SCENE_PAGE);
                assert(hoof_relief_scene_next(&scene, &order, 1u-actor) == HOOF_SCENE_CLOSE);
                assert(!scene.open && hoof_relief_scene_next(&scene, &order, actor) == HOOF_SCENE_WAIT);
                assert(hoof_relief_scene_begin(&scene, &order, 1, actor));
                if (page) assert(hoof_relief_scene_next(&scene, &order, actor) == HOOF_SCENE_PAGE);
                HoofRelief other = order_at((stage + 1) % 5, actor);
                assert(hoof_relief_scene_next(&scene, &other, actor) == HOOF_SCENE_CLOSE);
                assert(!scene.open && hoof_relief_scene_next(&scene, &order, actor) == HOOF_SCENE_WAIT);
                assert(!memcmp(&order, &before, sizeof order));
                ++cases;
            }
        }
    }

    HoofReliefScene scene = {0};
    HoofRelief order = {0};
    assert(!hoof_relief_scene_begin(&scene, &order, 0, 0));
    assert(!hoof_relief_scene_begin(&scene, &order, 1, 2));
    assert(!hoof_relief_scene_begin(&scene, 0, 1, 0));
    assert(!hoof_relief_scene_begin(0, &order, 1, 0));
    assert(!hoof_relief_scene_content(0));
    assert(hoof_relief_scene_next(0, &order, 0) == HOOF_SCENE_WAIT);
    hoof_relief_scene_leave(0);
    order = order_at(HOOF_RELIEF_CARRYING, 0);
    assert(!hoof_relief_scene_begin(&scene, &order, 1, 1));
    assert(hoof_relief_scene_begin(&scene, &order, 1, 0));
    scene.page = 2;
    assert(!hoof_relief_scene_content(&scene));
    assert(hoof_relief_scene_next(&scene, &order, 0) == HOOF_SCENE_CLOSE);
    printf("Hoof relief story: %u reading, cancellation and stale-scene cases passed\n", cases);
    return 0;
}
