/* Exercise the real disc transport with a synthetic immutable sector bank.
 * Explicit host-only transport hooks count calls regardless of libc redirects. */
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
static unsigned checks;
static unsigned reads,seeks,last_read_size;
static size_t read_cap;
static int fail_seek;
#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while (0)
ssize_t ps2_cache_test_read(int fd,void *p,size_t n) {
    reads++; last_read_size=(unsigned)n;
    if(read_cap && n>read_cap) n=read_cap;
    return read(fd,p,n);
}
off_t ps2_cache_test_seek(int fd,off_t off,int whence) {
    seeks++;
    if(fail_seek) { fail_seek=0; return (off_t)-1; }
    return lseek(fd,off,whence);
}
void ps2_talk_disc_init(void);
static int verify(uint32_t off,uint32_t n) {
    uint8_t dst[97];
    memset(dst,0xa5,sizeof dst);
    return n<sizeof dst && plat_talk_read(off,dst,n)==n && !memcmp(dst,bank+off,n) && dst[n]==0xa5;
}
int main(void) {
    char dir[]="/tmp/doomo-ps2-cache-XXXXXX";
    unsigned i,j,before,before_seeks;
    int fd;
    CHECK(mkdtemp(dir)!=NULL && chdir(dir)==0);
    for(i=0;i<SIZE;i++) bank[i]=(uint8_t)(i*73u+(i>>3)+i/BLOCK);
    memcpy(bank,"TALK",4);
    fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0600);
    CHECK(fd>=0 && write(fd,bank,sizeof bank)==(ssize_t)sizeof bank && close(fd)==0);
    ps2_talk_disc_init();
    CHECK(plat_talk_load("en")==SIZE);
    /* 64 distinct resident sectors; each set receives exactly four. */
    before=reads; before_seeks=seeks;
    for(i=0;i<64;i++) CHECK(verify(i*BLOCK+21,32));
    if(reads!=before+63) fprintf(stderr,"cold fill reads: %u, expected %u\n",reads-before,63u);
    CHECK(reads==before+63);
    CHECK(seeks==before_seeks); /* header left the disc cursor at block 1 */
    before=reads;
    for(j=0;j<12;j++) for(i=0;i<64;i++) CHECK(verify(((i*17u)&63u)*BLOCK+21,32));
    CHECK(reads==before);  /* old two-sector cache fails here */
    /* Establish known MRU order independently of the warm-read permutation.
     * For every set, touch the four resident blocks, then insert a fifth.
     * The second-oldest survives; exactly the oldest must be reloaded. */
    for(i=0;i<16;i++) {
        before=reads;
        CHECK(verify((i+16)*BLOCK+21,32));
        CHECK(verify((i+32)*BLOCK+21,32));
        CHECK(verify((i+48)*BLOCK+21,32));
        CHECK(verify(i*BLOCK+21,32));
        CHECK(reads==before);
        CHECK(verify((i+64)*BLOCK+21,32));
        CHECK(reads==before+1);
        CHECK(last_read_size==BLOCK);
        before=reads;
        CHECK(verify(i*BLOCK+21,32));
        CHECK(verify((i+32)*BLOCK+21,32));
        CHECK(verify((i+48)*BLOCK+21,32));
        CHECK(verify((i+64)*BLOCK+21,32));
        CHECK(reads==before);
        CHECK(verify((i+16)*BLOCK+21,32));
        if(reads!=before+1) fprintf(stderr,"set %u eviction: reads %u, expected %u\n",i,reads,before+1);
        CHECK(reads==before+1);
        CHECK(last_read_size==BLOCK);
    }
    CHECK(verify(SIZE-17,17));
    CHECK(!verify(SIZE-16,17));
    CHECK(verify(63*BLOCK-8,48));
    /* Force a failed seek on a cold block, then retry. Neither the failed
     * sector nor its cursor may be published. Exercise positive short reads
     * across a sector, then verify the complete sector is cached. */
    before=reads; before_seeks=seeks; fail_seek=1;
    CHECK(!verify(80*BLOCK+21,32));
    CHECK(reads==before && seeks==before_seeks+1);
    read_cap=256;
    CHECK(verify(80*BLOCK+21,32));
    CHECK(reads==before+8 && seeks==before_seeks+2);
    read_cap=0;
    before=reads; CHECK(verify(80*BLOCK+123,32) && reads==before);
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
