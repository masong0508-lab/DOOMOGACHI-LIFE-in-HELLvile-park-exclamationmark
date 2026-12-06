#ifndef DC_TEST_MAPLE_VMU_H
#define DC_TEST_MAPLE_VMU_H
#include <dc/maple.h>
int vmu_block_read(maple_device_t *device, uint16_t block, uint8_t *data);
int vmu_block_write(maple_device_t *device, uint16_t block, const uint8_t *data);
#endif
