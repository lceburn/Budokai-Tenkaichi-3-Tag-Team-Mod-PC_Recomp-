#include "../../include/tag_checkpoint_feed.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t r64(const unsigned char *p){return rd(p)|((uint64_t)rd(p+4)<<32);}
static void wr(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=n>>(8*i);}
static void w64(unsigned char *p,uint64_t n){wr(p,n);wr(p+4,n>>32);}
static uint64_t sum(const unsigned char *p,size_t n,size_t skip){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++)if(i<skip || i>=skip+8){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int context(const TcFeedContext *c){return c && c->build && c->data && c->epoch && c->serial && c->snapshot && c->mask && !(c->mask>>LH_PLAYERS) && c->boundary<UINT64_MAX-LH_BATCH;}
static int request(const TcFeedContext *c,uint64_t first,unsigned count){return context(c) && first>c->boundary && count && count<=LH_BATCH && first<=UINT64_MAX-count;}
static int window(const TcFeedContext *c,uint64_t oldest,uint64_t head){return context(c) && oldest>c->boundary && oldest<=head && head-oldest<=LH_CAPACITY;}
int TcFeed_RequestEncode(const TcFeedContext *c,uint64_t first,unsigned count,unsigned char *p,size_t cap){
 if(!p || cap<TC_FEED_REQUEST || !request(c,first,count))return 0;
 memcpy(p,"TCFREQ01",8);w64(p+8,c->serial);w64(p+16,c->epoch);w64(p+24,c->snapshot);w64(p+32,first);wr(p+40,count);wr(p+44,0);return 1;
}
int TcFeed_RequestRead(const unsigned char *p,size_t bytes,const TcFeedContext *c,uint64_t *first,unsigned *count){uint64_t at;unsigned n;
 if(!p || !first || !count || bytes!=TC_FEED_REQUEST || !context(c) || memcmp(p,"TCFREQ01",8) || r64(p+8)!=c->serial || r64(p+16)!=c->epoch || r64(p+24)!=c->snapshot || rd(p+44))return 0;
 at=r64(p+32);n=rd(p+40);if(!request(c,at,n))return 0;*first=at;*count=n;return 1;
}
int TcFeed_Encode(const LhHistory *h,const TcFeedContext *c,uint64_t first,unsigned count,unsigned char *p,size_t cap,size_t *written){unsigned char rows[LH_BATCH*LH_FRAME_BYTES];uint64_t oldest;size_t bytes=TC_FEED_HEADER+(size_t)count*LH_FRAME_BYTES;
 if(!h || !p || !written || !request(c,first,count) || cap<bytes || h->epoch!=c->epoch || h->first>h->next || h->next-h->first>LH_CAPACITY)return 0;
 oldest=h->first>c->boundary?h->first:c->boundary+1;
 if(!window(c,oldest,h->next) || !Lh_Copy(h,c->epoch,first,count,rows,sizeof(rows)))return 0;
 memset(p,0,TC_FEED_HEADER);memcpy(p,"TCFEED01",8);wr(p+8,bytes);wr(p+12,count);w64(p+16,c->build);w64(p+24,c->data);w64(p+32,c->epoch);w64(p+40,c->serial);w64(p+48,c->snapshot);w64(p+56,c->boundary);w64(p+64,first);w64(p+72,oldest);w64(p+80,h->next);wr(p+88,c->mask);wr(p+92,LH_FRAME_BYTES);memcpy(p+TC_FEED_HEADER,rows,(size_t)count*LH_FRAME_BYTES);w64(p+96,sum(p,bytes,96));*written=bytes;return 1;
}
int TcFeed_Read(const unsigned char *p,size_t bytes,const TcFeedContext *c,uint64_t first,unsigned requested,unsigned char *rows,size_t cap,TcFeedRange *out){TcFeedRange a;
 if(!p || !rows || !out || bytes<TC_FEED_HEADER || bytes>TC_FEED_MAX || !request(c,first,requested) || memcmp(p,"TCFEED01",8) || rd(p+8)!=bytes || r64(p+16)!=c->build || r64(p+24)!=c->data || r64(p+32)!=c->epoch || r64(p+40)!=c->serial || r64(p+48)!=c->snapshot || r64(p+56)!=c->boundary || rd(p+88)!=c->mask || rd(p+92)!=LH_FRAME_BYTES || r64(p+104))return 0;
 a=(TcFeedRange){r64(p+64),r64(p+72),r64(p+80),rd(p+12)};
 if(!request(c,a.first,a.count) || a.count>requested || a.first!=first || !window(c,a.oldest,a.head) || a.first<a.oldest || a.first>a.head || a.count>a.head-a.first || bytes!=TC_FEED_HEADER+(size_t)a.count*LH_FRAME_BYTES || cap<(size_t)a.count*LH_FRAME_BYTES || r64(p+96)!=sum(p,bytes,96))return 0;
 memcpy(rows,p+TC_FEED_HEADER,(size_t)a.count*LH_FRAME_BYTES);*out=a;return 1;
}
int TcFeed_StatusEncode(const TcFeedContext *c,uint64_t first,uint64_t oldest,uint64_t head,unsigned char *p,size_t cap){unsigned status;
 if(!p || cap<TC_FEED_STATUS || !request(c,first,1) || oldest>head || head-oldest>LH_CAPACITY)return 0;
 if(oldest<=c->boundary)oldest=c->boundary+1;
 if(!window(c,oldest,head))return 0;
 status=first<oldest?TC_FEED_STALE:first>=head?TC_FEED_WAIT:TC_FEED_BUSY;
 memset(p,0,TC_FEED_STATUS);memcpy(p,"TCFSTAT1",8);wr(p+8,TC_FEED_STATUS);wr(p+12,status);w64(p+16,c->serial);w64(p+24,c->epoch);w64(p+32,c->snapshot);w64(p+40,first);w64(p+48,oldest);w64(p+56,head);w64(p+64,sum(p,64,64));return 1;
}
int TcFeed_StatusRead(const unsigned char *p,size_t bytes,const TcFeedContext *c,uint64_t first,TcFeedRange *out){TcFeedRange a;unsigned status;
 if(!p || !out || bytes!=TC_FEED_STATUS || !request(c,first,1) || memcmp(p,"TCFSTAT1",8) || rd(p+8)!=TC_FEED_STATUS || r64(p+16)!=c->serial || r64(p+24)!=c->epoch || r64(p+32)!=c->snapshot || r64(p+40)!=first || r64(p+64)!=sum(p,64,64))return 0;
 a=(TcFeedRange){first,r64(p+48),r64(p+56),0};status=rd(p+12);
 if(!window(c,a.oldest,a.head) || !((status==TC_FEED_STALE && first<a.oldest) || (status==TC_FEED_WAIT && first>=a.head && first>=a.oldest) || (status==TC_FEED_BUSY && first>=a.oldest && first<a.head)))return 0;
 *out=a;return (int)status;
}
