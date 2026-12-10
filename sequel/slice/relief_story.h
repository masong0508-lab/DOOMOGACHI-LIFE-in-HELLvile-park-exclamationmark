#ifndef HOOF_RELIEF_STORY_H
#define HOOF_RELIEF_STORY_H

#include "relief.h"

enum { HOOF_SCENE_WAIT, HOOF_SCENE_PAGE, HOOF_SCENE_COMMIT, HOOF_SCENE_CLOSE };
/* A reading session is transient. The delivery itself remains exclusively
 * in HoofRelief and is committed by the caller after the final input. */
typedef struct { uint8_t stage, actor, page, open; } HoofReliefScene;
typedef struct {
    const char *title;
    const char *line[3];
    const char *reply[2];
} HoofReliefPage;

static inline int hoof_relief_scene_begin(HoofReliefScene *scene,
                                         const HoofRelief *order,
                                         int confirmed, unsigned actor)
{
    if (scene) scene->open = 0;
    if (!scene || !confirmed || !hoof_relief_valid(order, confirmed) || actor >= 2 ||
        (order->stage == HOOF_RELIEF_CARRYING && order->courier != actor + 1u)) return 0;
    *scene = (HoofReliefScene){order->stage, (uint8_t)actor, 0, 1};
    return 1;
}

static inline int hoof_relief_scene_next(HoofReliefScene *scene,
                                        const HoofRelief *order, unsigned actor)
{
    if (!scene || !scene->open) return HOOF_SCENE_WAIT;
    if (!hoof_relief_valid(order, 1) || scene->stage != order->stage ||
        scene->actor != actor || actor >= 2 || scene->page >= 2 ||
        (order->stage == HOOF_RELIEF_CARRYING && order->courier != actor + 1u)) {
        scene->open = 0;
        return HOOF_SCENE_CLOSE;
    }
    if (!scene->page) {
        scene->page = 1;
        return HOOF_SCENE_PAGE;
    }
    scene->open = 0;
    return scene->stage == HOOF_RELIEF_FILED ? HOOF_SCENE_CLOSE : HOOF_SCENE_COMMIT;
}

static inline void hoof_relief_scene_leave(HoofReliefScene *scene)
{
    if (scene) scene->open = 0;
}

static inline const HoofReliefPage *hoof_relief_scene_content(const HoofReliefScene *scene)
{
    static const HoofReliefPage pages[5][2] = {
        {
            {"TWO WITNESSES",
             {"Both names are on the tracing.", "West lifted first. Then east.",
              "The fill order stays on hold."},
             {"Shovel stays on its hook.", "We signed what we each saw."}},
            {"THE BANDSTAND SHELTER",
             {"Peg crews lost their rest spot.", "Move cots under the stage roof.",
              "File a receipt here: 20 funds."},
             {"I'll bring sheets from home.", "We've got clean sheets at home."}}
        },
        {
            {"FOR THE SHELTER",
             {"A bundle waits beside the door.", "The clean sheets are folded.",
              "Twine is tucked under the band."},
             {"That knot looks manageable.", "The label says BANDSTAND."}},
            {"PACK THE BUNDLE",
             {"Wrap the loose fold inside.", "Keep the clean cloth off the path.",
              "Carry it until the shelter signs."},
             {"Mind the door. I've got this.", "Label out. Knot underneath."}}
        },
        {
            {"A CLEAR TABLE",
             {"A resident clears a table.", "'Here, please. We can sort them.'",
              "A pen rests beside the receipt."},
             {"My elbows are glad to hear it.", "The label is facing you."}},
            {"HAND OVER THE SHEETS",
             {"The covered space is ready.", "Pass the bundle across the table.",
              "Take the receipt back to Park Lab."},
             {"I'll keep the paper dry too.", "I'll wait for your signature."}}
        },
        {
            {"A SIGNED RECEIPT",
             {"The shelter signed the receipt.", "The bundle is in the right hands.",
              "The courier's name stays on it."},
             {"We brought the paper back too.", "Every handover has a name."}},
            {"FILE THE DELIVERY",
             {"Parks can close the supply order.", "Parks pays 20 household funds.",
              "Ask at the lab about the rim path."},
             {"I like a form with an ending.", "Delivered. Ready to file."}}
        },
        {
            {"CLEAN SHEETS",
             {"Clean sheets wait under the roof.", "A resident folds the wrapping.",
              "A book keeps the receipt flat."},
             {"They fold better than I do.", "Everything has found a place."}},
            {"THE WORK STAYS SIGNED",
             {"The footprint is still a question.", "Courier", "Receipt filed"},
             {"Still room for a quiet song.", "Let's ask what they'd like."}}
        }
    };
    if (!scene || !scene->open || scene->stage > HOOF_RELIEF_FILED ||
        scene->page >= 2 || scene->actor >= 2) return 0;
    return &pages[scene->stage][scene->page];
}

#endif
