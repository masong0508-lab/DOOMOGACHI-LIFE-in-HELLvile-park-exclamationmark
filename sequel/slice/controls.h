#ifndef HOOF_CONTROLS_H
#define HOOF_CONTROLS_H

/* The standalone PS1 disc is compiled by PSn00bSDK. Both PlayStation
 * ports map Cross/Circle to A/B and L1/R1 to L/R. */
#if defined(PSN00BSDK) || defined(DOOMO_PLATFORM_PS1) || defined(DOOMO_PLATFORM_PS2)
#define HOOF_A_KEY "X"
#define HOOF_B_KEY "O"
#define HOOF_L_KEY "L1"
#define HOOF_R_KEY "R1"
#else
#define HOOF_A_KEY "A"
#define HOOF_B_KEY "B"
#define HOOF_L_KEY "L"
#define HOOF_R_KEY "R"
#endif
#define HOOF_LINE_KEYS HOOF_L_KEY "/" HOOF_R_KEY

#ifdef DOOMO_PLATFORM_DC
#define HOOF_VIEW_KEY "Y"
#define HOOF_VIEW_BUTTON (BTN_Y | BTN_SELECT)
#else
#define HOOF_VIEW_KEY "SEL"
#define HOOF_VIEW_BUTTON BTN_SELECT
#endif

#endif
