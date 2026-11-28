/* Exercise the real disc transport with a synthetic immutable sector bank.
 * GNU linker wrapping counts actual reads, not cache lookups. */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "doomo/plat_ext.h"
#define BLOCK 2048u
#define SECTORS 81u
#define SIZE (SECTORS*BLOCK+17u)
static const char path[]="cdrom0:\\TALK_EN.BIN;1";
static uint8_t bank[SIZE];
static unsigned checks,reads;
#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while (0)
ssize_t __real_read(int fd,void *p,size_t n);
ssize_t __wrap_read(int fd,void *p,size_t n) { reads++; return __real_read(fd,p,n); }
void ps2_talk_disc_init(void);
static int verify(uint32_t off,uint32_t n) {
    uint8_t dst[97];
    memset(dst,0xa5,sizeof dst);
    return n<sizeof dst && plat_talk_read(off,dst,n)==n && !memcmp(dst,bank+off,n) && dst[n]==0xa5;
}
int main(void) {
    char dir[]="/tmp/doomo-ps2-cache-XXXXXX";
    unsigned i,j,before;
    int fd;
    CHECK(mkdtemp(dir)!=NULL && chdir(dir)==0);
    for(i=0;i<SIZE;i++) bank[i]=(uint8_t)(i*73u+(i>>3)+i/BLOCK);
    memcpy(bank,"TALK",4);
    fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0600);
    CHECK(fd>=0 && write(fd,bank,sizeof bank)==(ssize_t)sizeof bank && close(fd)==0);
    ps2_talk_disc_init();
    CHECK(plat_talk_load("en")==SIZE);
    /* 64 distinct resident sectors; each set receives exactly four. */
    for(i=0;i<64;i++) CHECK(verify(i*BLOCK+21,32));
    before=reads;
    for(j=0;j<12;j++) for(i=0;i<64;i++) CHECK(verify(((i*17u)&63u)*BLOCK+21,32));
    CHECK(reads==before);  /* old two-sector cache fails here */
    CHECK(verify(0,17));   /* refresh block zero, then evict oldest block 16 */
    CHECK(verify(64*BLOCK+21,32));
    before=reads;
    CHECK(verify(0,17) && reads==before);
    CHECK(verify(16*BLOCK+21,32) && reads==before+1);
    CHECK(verify(SIZE-17,17));
    CHECK(!verify(SIZE-16,17));
    CHECK(verify(63*BLOCK-8,48));
    /* Failed short reads may not publish stale cache contents. */
    fd=open(path,O_WRONLY); CHECK(fd>=0 && ftruncate(fd,80*BLOCK+8)==0 && close(fd)==0);
    ps2_talk_disc_init();
    CHECK(plat_talk_load("en")==80*BLOCK+8);
    CHECK(verify(80*BLOCK,8));
    CHECK(!verify(80*BLOCK,9));
    fd=open(path,O_WRONLY|O_TRUNC); CHECK(fd>=0 && write(fd,bank,sizeof bank)==(ssize_t)sizeof bank && close(fd)==0);
    ps2_talk_disc_init();
    fd=open(path,O_WRONLY); CHECK(fd>=0 && ftruncate(fd,80*BLOCK+8)==0 && close(fd)==0);
    CHECK(!verify(80*BLOCK,16));
    before=reads; CHECK(!verify(80*BLOCK,16) && reads>before);
    CHECK(unlink(path)==0 && chdir("/tmp")==0 && rmdir(dir)==0);
    printf("PS2 Talk sector cache: %u checks, 0 failures; 768 warm reads, zero disc reads\n",checks);
    return 0;
}
