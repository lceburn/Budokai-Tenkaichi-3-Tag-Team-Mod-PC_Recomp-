#include "../../include/tag_checkpoint_input_tail.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t r64(const unsigned char *p){return rd(p)|((uint64_t)rd(p+4)<<32);}
static void wr(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=n>>(8*i);}
static void w64(unsigned char *p,uint64_t n){wr(p,n);wr(p+4,n>>32);}
static uint64_t sum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++)if(i<80 || i>=88){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int context(const TcTailContext *c,unsigned n){return c && c->build && c->data && c->epoch && c->snapshot && c->mask && !(c->mask>>LH_PLAYERS) && n && n<=LH_CAPACITY && c->boundary<=UINT64_MAX-1-n;}
int TcTail_Inspect(const unsigned char *p,size_t bytes,const TcTailContext *c,unsigned *count){
 unsigned n;if(!p || !count || bytes<TC_TAIL_HEADER || bytes>TC_TAIL_MAX || memcmp(p,"TCLTAIL1",8))return 0;n=rd(p+12);
 if(!context(c,n) || rd(p+8)!=bytes || bytes!=TC_TAIL_HEADER+(size_t)n*LH_FRAME_BYTES || r64(p+16)!=c->build || r64(p+24)!=c->data || r64(p+32)!=c->epoch || r64(p+40)!=c->boundary || r64(p+48)!=c->snapshot || rd(p+56)!=c->mask || rd(p+60)!=LH_FRAME_BYTES || r64(p+64)!=c->boundary+1 || r64(p+72)!=c->boundary+1+n || r64(p+88) || r64(p+80)!=sum(p,bytes))return 0;
 *count=n;return 1;
}
int TcTail_Encode(const LhHistory *h,const TcTailContext *c,unsigned count,unsigned char *p,size_t capacity,size_t *written){
 unsigned i,n;size_t bytes=TC_TAIL_HEADER+(size_t)count*LH_FRAME_BYTES;
 if(!h || !p || !written || !context(c,count) || capacity<bytes || h->epoch!=c->epoch || c->boundary+1<h->first || c->boundary+1+count>h->next)return 0;
 memset(p,0,TC_TAIL_HEADER);memcpy(p,"TCLTAIL1",8);wr(p+8,bytes);wr(p+12,count);w64(p+16,c->build);w64(p+24,c->data);w64(p+32,c->epoch);w64(p+40,c->boundary);w64(p+48,c->snapshot);wr(p+56,c->mask);wr(p+60,LH_FRAME_BYTES);w64(p+64,c->boundary+1);w64(p+72,c->boundary+1+count);
 for(i=0;i<count;i+=n){n=count-i>LH_BATCH?LH_BATCH:count-i;if(!Lh_Copy(h,c->epoch,c->boundary+1+i,n,p+TC_TAIL_HEADER+(size_t)i*LH_FRAME_BYTES,capacity-TC_TAIL_HEADER-(size_t)i*LH_FRAME_BYTES))return 0;}
 w64(p+80,sum(p,bytes));*written=bytes;return 1;
}
int TcTail_Read(const unsigned char *p,size_t bytes,const TcTailContext *c,uint64_t frame,unsigned char *out,size_t capacity){
 unsigned count;if(!out || capacity<LH_FRAME_BYTES || !TcTail_Inspect(p,bytes,c,&count) || frame<=c->boundary || frame-c->boundary-1>=count)return 0;
 memcpy(out,p+TC_TAIL_HEADER+(size_t)(frame-c->boundary-1)*LH_FRAME_BYTES,LH_FRAME_BYTES);return 1;
}
