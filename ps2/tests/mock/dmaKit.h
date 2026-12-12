#ifndef TEST_DMAKIT_H
#define TEST_DMAKIT_H
#include <gsKit.h>

enum { DMA_CHANNEL_GIF=2, DMA_CNT=1, DMA_REF=3, DMA_END=7,
       GS_GIF_BLOCKSIZE=32767, GSKIT_GIF_FLG_IMAGE=2, GSKIT_GIF_FLG_PACKED=0,
       GIF_AD=14, GS_BITBLTBUF=80, GS_TRXPOS, GS_TRXREG, GS_TRXDIR, GS_TEXFLUSH=63 };
#define DMA_TAG(n,p,i,q,a,s) ((u64)(n)|(u64)(p)<<26|(u64)(i)<<28|(u64)(q)<<31|(u64)(a)<<32|(u64)(s)<<63)
#define GIF_TAG(n,e,p,r,f,g) ((u64)(n)|(u64)(e)<<15|(u64)(p)<<46|(u64)(r)<<47|(u64)(f)<<58|(u64)(g)<<60)
#define GS_SETREG_BITBLTBUF(a,b,c,d,e,f) ((u64)(a)|(u64)(b)<<16|(u64)(c)<<24|(u64)(d)<<32|(u64)(e)<<48|(u64)(f)<<56)
#define GS_SETREG_TRXPOS(a,b,c,d,e) ((u64)(a)|(u64)(b)<<16|(u64)(c)<<32|(u64)(d)<<48|(u64)(e)<<59)
#define GS_SETREG_TRXREG(w,h) ((u64)(w)|(u64)(h)<<32)
#define GS_SETREG_TRXDIR(d) (d)
void SyncDCache(void *start,void *end);
void dmaKit_wait_fast(void);
void dmaKit_send_chain(u16 channel,void *data,u32 count);
#endif
