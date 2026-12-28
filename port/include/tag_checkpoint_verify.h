#ifndef TAG_CHECKPOINT_VERIFY_H
#define TAG_CHECKPOINT_VERIFY_H
#include "tag_checkpoint_feed.h"
enum {TC_VERIFY_BYTES=64,TC_VERIFY_REQUEST=0,TC_VERIFY_ACCEPT=1,TC_VERIFY_REJECT=2,TC_VERIFY_WAIT=3};
/* Connection-bound experimental state comparison, not authentication or a seat grant. */
static inline int TcVerify_Encode(const TcFeedContext *c,uint64_t at,uint64_t hash,unsigned status,unsigned char *p,size_t cap){unsigned i;
 if(!hash || status>TC_VERIFY_WAIT || !p || cap<TC_VERIFY_BYTES || !TcFeed_RequestEncode(c,at,1,p,48))return 0;
 for(i=0;i<8;i++)p[48+i]=hash>>(8*i);for(i=0;i<4;i++){p[56+i]=status>>(8*i);p[60+i]=0;}return 1;
}
static inline int TcVerify_Read(const unsigned char *p,size_t n,const TcFeedContext *c,uint64_t *at,uint64_t *hash,unsigned *status){unsigned i,count,s=0;uint64_t a,h=0;
 if(!p || !at || !hash || !status || n!=TC_VERIFY_BYTES || !TcFeed_RequestRead(p,48,c,&a,&count) || count!=1)return 0;
 for(i=0;i<8;i++)h|=(uint64_t)p[48+i]<<(8*i);for(i=0;i<4;i++){s|=(unsigned)p[56+i]<<(8*i);if(p[60+i])return 0;}
 if(!h || s>TC_VERIFY_WAIT)return 0;*at=a;*hash=h;*status=s;return 1;
}
#endif
