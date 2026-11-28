/* Disc-backed Talk through the SDK filesystem, with 64 aligned sector slots.
 * The raw CDVD read could fail after a successful lookup in Play!.
 * Both physical CD/DVD and emulator boots use the ISO file path here. */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "doomo/plat_ext.h"
#include "talk_path.h"

/* Test-only hooks count the transport calls before libc can redirect them
 * (fortified read, large-file lseek). Native PS2 uses the SDK directly. */
#ifdef DOOMO_PS2_CACHE_TEST
extern ssize_t ps2_cache_test_read(int fd, void *dst, size_t size);
extern off_t ps2_cache_test_seek(int fd, off_t offset, int whence);
#define cache_read ps2_cache_test_read
#define cache_seek ps2_cache_test_seek
#else
#define cache_read read
#define cache_seek lseek
#endif

#define BLOCK_BYTES 2048u
#define TALK_DISC_LIMIT (4u * 1024u * 1024u)
/* A 128 KiB cache: sixteen sets, four ways per set. A small exact
 * MRU order per set avoids a timestamp wrap and makes hit cost bounded. */
#define CACHE_SETS 16u
#define CACHE_WAYS 4u
#define CACHE_EMPTY UINT32_MAX
static uint8_t block_data[CACHE_SETS][CACHE_WAYS][BLOCK_BYTES] __attribute__((aligned(64)));
static uint32_t cached_block[CACHE_SETS][CACHE_WAYS];
static uint8_t order[CACHE_SETS][CACHE_WAYS];
static uint32_t bank_size, bank_pos = UINT32_MAX;
static int bank_fd = -1, english_present;
static char active_code[8];

static void close_language(void)
{
    unsigned set, way;
    if (bank_fd >= 0) close(bank_fd);
    bank_fd = -1;
    for (set = 0; set < CACHE_SETS; set++) {
        for (way = 0; way < CACHE_WAYS; way++) {
            cached_block[set][way] = CACHE_EMPTY;
            order[set][way] = (uint8_t)way;
        }
    }
    bank_size = 0;
    bank_pos = UINT32_MAX;
    active_code[0] = 0;
}

/* Promote one way to MRU. Call only after a complete successful fill
 * or a valid hit. The invalidated LRU stays invalid after any short read. */
static void cache_touch(unsigned set, unsigned pos)
{
    uint8_t way = order[set][pos];
    while (pos) {
        order[set][pos] = order[set][pos - 1];
        pos--;
    }
    order[set][0] = way;
}

static const uint8_t *read_block(uint32_t block)
{
    uint32_t start = block * BLOCK_BYTES;
    uint32_t bytes, at = 0;
    unsigned set = block & (CACHE_SETS - 1u), pos, way;
    if (start >= bank_size) return NULL;
    bytes = bank_size - start;
    for (pos = 0; pos < CACHE_WAYS; pos++) {
        way = order[set][pos];
        if (cached_block[set][way] == block) {
            cache_touch(set, pos);
            return block_data[set][way];
        }
    }
    pos = CACHE_WAYS - 1u;
    way = order[set][pos];
    if (bytes > BLOCK_BYTES) bytes = BLOCK_BYTES;
    cached_block[set][way] = CACHE_EMPTY;
    /* Consecutive cold sectors can use the current file cursor. On any
     * failed I/O forget the cursor; the next miss must seek explicitly. */
    if (bank_pos != start) {
        bank_pos = UINT32_MAX;
        if (cache_seek(bank_fd, (off_t)start, SEEK_SET) != (off_t)start) return NULL;
        bank_pos = start;
    }
    while (at < bytes) {
        ssize_t got = cache_read(bank_fd, block_data[set][way] + at, bytes - at);
        if (got <= 0) {
            bank_pos = UINT32_MAX;
            return NULL;
        }
        at += (uint32_t)got;
        bank_pos += (uint32_t)got;
    }
    cached_block[set][way] = block;
    cache_touch(set, pos);
    return block_data[set][way];
}

static int open_language(const char *code)
{
    static const char prefix[] = "cdrom0:";
    char path[sizeof prefix - 1 + 24];
    off_t size;
    const uint8_t *header;
    close_language();
    memcpy(path, prefix, sizeof prefix - 1);
    if (!ps2_talk_path(path + sizeof prefix - 1, code)) return 0;
    bank_fd = open(path, O_RDONLY);
    if (bank_fd < 0) return 0;
    size = cache_seek(bank_fd, 0, SEEK_END);
    if (size < 20 || size > (off_t)TALK_DISC_LIMIT) {
        close_language();
        return 0;
    }
    bank_size = (uint32_t)size;
    bank_pos = bank_size; /* SEEK_END positioned this private descriptor. */
    header = read_block(0);
    if (!header || memcmp(header, "TALK", 4) != 0) {
        close_language();
        return 0;
    }
    strcpy(active_code, code); /* ps2_talk_path verified length <= 6 */
    return 1;
}

void ps2_talk_disc_init(void)
{
    english_present = open_language("en");
    if (!english_present)
        printf("PS2 Talk: no readable TALK_EN.BIN disc bank; conversations disabled\n");
    else
        printf("PS2 Talk: disc bank TALK_EN.BIN, %lu bytes\n", (unsigned long)bank_size);
}

uint32_t plat_talk_load(const char *code)
{
    if (!code) return 0;
    if (bank_size && strcmp(active_code, code) == 0) return bank_size;
    return open_language(code) ? bank_size : 0;
}

uint32_t plat_talk_read(uint32_t off, void *dst, uint32_t len)
{
    uint8_t *out = dst;
    uint32_t at = 0;
    if (!dst || !bank_size || off > bank_size || len > bank_size - off) return 0;
    while (at < len) {
        uint32_t pos = off + at;
        uint32_t block = pos / BLOCK_BYTES;
        uint32_t in = pos % BLOCK_BYTES;
        uint32_t n = BLOCK_BYTES - in;
        const uint8_t *data;
        if (n > len - at) n = len - at;
        data = read_block(block);
        if (!data) return 0;
        memcpy(out + at, data + in, n);
        at += n;
    }
    return len;
}

uint32_t plat_features(void)
{
    return (english_present ? PLATF_TALK : 0u) | PLATF_3D_QUALITY;
}
