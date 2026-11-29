#ifndef HOOF_REHEARSAL_H
#define HOOF_REHEARSAL_H

#include "world.h"

/* Preview one band lineup or choir line at the saved household. Each bit
 * addresses the same slot in the caller's cast; HOOF_NONE is an empty slot.
 * Supply a validated world/registry and already resolved 32-bit person IDs.
 * Present means a living household member is physically home. The caller
 * handles invitations, content eligibility and playback. No simulation step. */
int hoof_home_rehearsal(const HoofWorld *world, const HoofResident *roster, size_t capacity,
                        const uint32_t *cast, size_t slots, uint32_t assigned, uint32_t *present);
#endif
