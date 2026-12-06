#ifndef DC_TEST_VMUFS_H
#define DC_TEST_VMUFS_H
#include <stdint.h>
typedef struct { uint8_t timestamp[8]; } vmu_dir_t;
void vmufs_mutex_lock(void);
void vmufs_mutex_unlock(void);
void vmufs_dir_fill_time(vmu_dir_t *entry);
#endif
