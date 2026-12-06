#ifndef DC_TEST_MAPLE_H
#define DC_TEST_MAPLE_H
#include <stdint.h>
/* Only the device identity is hosted. vmusave.c still owns the cache,
 * locks, VMS packaging and portable VMU filesystem operations. */
typedef struct { int port, unit; } maple_device_t;
enum { MAPLE_FUNC_MEMCARD = 0x02000000 };
typedef void (*maple_callback_t)(maple_device_t *, void *);
maple_device_t *maple_enum_type(int index, uint32_t function);
void maple_attach_callback(uint32_t function, maple_callback_t callback, void *user);
void maple_detach_callback(uint32_t function, maple_callback_t callback, void *user);
#endif
