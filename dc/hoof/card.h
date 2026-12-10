#ifndef DC_HOOF_CARD_H
#define DC_HOOF_CARD_H

/* Metadata reuse is opt-in. Its owner must hold the filesystem lock and
 * forget on media changes; callers without lifecycle hooks stay uncached.
 * Bank contents and written checkpoints are always read and validated. */
void dc_hoof_cache_enable(int enabled);
void dc_hoof_cache_forget(void);

/* Install the console's Maple lifecycle hooks before the first load. */
void dc_hoof_card_init(void);

#endif
