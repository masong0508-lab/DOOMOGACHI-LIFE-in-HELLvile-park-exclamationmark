#ifndef HOOF_PLATFORM_H
#define HOOF_PLATFORM_H

#include "slice_save.h"
#include "doomo/map.h"
#include "doomo/platform.h"

#ifdef DOOMO_PLATFORM_GBA
#include "gba_plat.h"
#define hoof_platform_ticks() ((uint32_t)gba_frames)
#define hoof_platform_log gba_log
#define hoof_platform_logf gba_logf
#define hoof_platform_load hoof_gba_load
#define hoof_platform_save hoof_gba_save
#define hoof_ground_draw plat_overworld
#define hoof_platform_stack(stage) gba_logf("Hoof: after %s stack high-water %u bytes", stage, gba_stack_used())
#else
uint32_t hoof_platform_ticks(void);
void hoof_platform_log(const char *message);
void hoof_platform_logf(const char *format, ...);
int hoof_platform_load(HoofSlice *slice);
int hoof_platform_save(HoofSlice *slice);
void hoof_ground_draw(const DoomoOverworldView *view);
#define hoof_platform_stack(stage) ((void)0)
#endif

#endif
