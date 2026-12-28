#include "../include/tag_checkpoint_feed.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static LhHistory history;
static unsigned char packet[TC_FEED_MAX],bad[TC_FEED_MAX],row[LH_FRAME_BYTES],rows[LH_BATCH*LH_FRAME_BYTES];
static void pattern(uint64_t frame){unsigned i;for(i=0;i<sizeof(row);i++)row[i]=(unsigned char)(frame*17+i*31);}
static void append(uint64_t at){pattern(at);assert(Lh_Append(&history,3,at,row,sizeof(row)));}
static void put(unsigned char *p,uint64_t x,unsigned n){unsigned i;for(i=0;i<n;i++)p[i]=(unsigned char)(x>>(i*8));}
static uint64_t hash(const unsigned char *p,size_t bytes,unsigned skip){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<bytes;i++)if(i<skip || i>=skip+8){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static void reject(const unsigned char *p,size_t n,const TcFeedContext *c,uint64_t first){TcFeedRange a,b;memset(&a,0xa5,sizeof(a));b=a;memset(rows,0xa5,sizeof(rows));assert(!TcFeed_Read(p,n,c,first,16,rows,sizeof(rows),&a));assert(!memcmp(&a,&b,sizeof(a)));for(n=0;n<sizeof(rows);n++)assert(rows[n]==0xa5);}
int main(void){TcFeedContext c={1,2,3,4,400,5,3},wrong;TcFeedRange range;size_t bytes;uint64_t first=0,consumer;unsigned count=0,i,j,caught=0;
 assert(Lh_Init(&history,3,401));for(i=401;i<=1000;i++)append(i);
 assert(TcFeed_RequestEncode(&c,401,16,packet,sizeof(packet)));assert(TcFeed_RequestRead(packet,48,&c,&first,&count) && first==401 && count==16);
 for(i=0;i<48;i++){first=99;count=99;assert(!TcFeed_RequestRead(packet,i,&c,&first,&count) && first==99 && count==99);}
 memcpy(bad,packet,48);bad[44]=1;assert(!TcFeed_RequestRead(bad,48,&c,&first,&count));wrong=c;wrong.serial++;assert(!TcFeed_RequestRead(packet,48,&wrong,&first,&count));
 assert(!TcFeed_RequestEncode(&c,UINT64_MAX-2,16,packet,sizeof(packet)));assert(!TcFeed_RequestEncode(&c,400,1,packet,sizeof(packet)));
 assert(TcFeed_Encode(&history,&c,401,16,packet,sizeof(packet),&bytes));assert(TcFeed_Read(packet,bytes,&c,401,16,rows,sizeof(rows),&range));assert(range.head==1001 && range.oldest==401 && range.count==16);
 for(i=0;i<16;i++){pattern(401+i);assert(!memcmp(rows+i*LH_FRAME_BYTES,row,sizeof(row)));}
 for(i=0;i<bytes;i++)reject(packet,i,&c,401);reject(packet,bytes,&c,402);
 wrong=c;wrong.build++;reject(packet,bytes,&wrong,401);wrong=c;wrong.data++;reject(packet,bytes,&wrong,401);wrong=c;wrong.epoch++;reject(packet,bytes,&wrong,401);wrong=c;wrong.serial++;reject(packet,bytes,&wrong,401);wrong=c;wrong.snapshot++;reject(packet,bytes,&wrong,401);wrong=c;wrong.mask++;reject(packet,bytes,&wrong,401);
 memcpy(bad,packet,bytes);bad[bytes-1]^=1;reject(bad,bytes,&c,401);
 {unsigned at[]={12,64,72,80,88,92,104};uint64_t value[]={17,402,402,2000,1024,179,1};unsigned width[]={4,8,8,8,4,4,8};for(i=0;i<7;i++){memcpy(bad,packet,bytes);put(bad+at[i],value[i],width[i]);put(bad+96,hash(bad,bytes,96),8);reject(bad,bytes,&c,401);}}
 append(1001);assert(history.first==402);memset(packet,0xa5,sizeof(packet));bytes=77;assert(!TcFeed_Encode(&history,&c,401,16,packet,sizeof(packet),&bytes) && bytes==77);for(i=0;i<sizeof(packet);i++)assert(packet[i]==0xa5);
 assert(TcFeed_StatusEncode(&c,401,history.first,history.next,packet,sizeof(packet)));assert(TcFeed_StatusRead(packet,72,&c,401,&range)==TC_FEED_STALE);assert(!TcFeed_StatusRead(packet,72,&c,402,&range));
 assert(TcFeed_StatusEncode(&c,history.next,history.first,history.next,packet,sizeof(packet)));assert(TcFeed_StatusRead(packet,72,&c,history.next,&range)==TC_FEED_WAIT);
 memcpy(bad,packet,72);put(bad+12,TC_FEED_STALE,4);put(bad+64,hash(bad,64,64),8);assert(!TcFeed_StatusRead(bad,72,&c,history.next,&range));
 assert(TcFeed_StatusEncode(&c,500,history.first,history.next,packet,sizeof(packet)));assert(TcFeed_StatusRead(packet,72,&c,500,&range)==TC_FEED_BUSY);
 /* Producer advances while consumer drains bounded batches, repeatedly wrapping
    the 600-frame ring. Exact rows survive; stale consumers cannot be served. */
 consumer=history.next-200;for(i=0;i<1500;i++){for(j=0;j<3;j++)append(history.next);count=(unsigned)(history.next-consumer);if(count>16)count=16;assert(TcFeed_Encode(&history,&c,consumer,count,packet,sizeof(packet),&bytes));assert(TcFeed_Read(packet,bytes,&c,consumer,count,rows,sizeof(rows),&range));for(j=0;j<count;j++){pattern(consumer+j);assert(!memcmp(row,rows+j*LH_FRAME_BYTES,sizeof(row)));}consumer+=count;if(consumer==range.head)caught++;}
 assert(caught>100 && history.first>4000 && history.next-history.first==LH_CAPACITY);
 for(i=0;i<601;i++)append(history.next);assert(!TcFeed_Encode(&history,&c,consumer,1,packet,sizeof(packet),&bytes));assert(TcFeed_StatusEncode(&c,consumer,history.first,history.next,packet,sizeof(packet)));assert(TcFeed_StatusRead(packet,72,&c,consumer,&range)==TC_FEED_STALE);
 /* Retry with a NEW checkpoint inside the existing shared history. Its usable
    window must clip pre-checkpoint rows instead of rejecting that history. */
 {TcFeedContext newer=c;newer.serial++;newer.snapshot++;newer.boundary=history.next-32;
  assert(TcFeed_Encode(&history,&newer,newer.boundary+1,16,packet,sizeof(packet),&bytes));
  assert(TcFeed_Read(packet,bytes,&newer,newer.boundary+1,16,rows,sizeof(rows),&range) && range.oldest==newer.boundary+1);
  reject(packet,bytes,&c,newer.boundary+1);
  assert(TcFeed_StatusEncode(&newer,history.next,history.first,history.next,packet,sizeof(packet)));
  assert(TcFeed_StatusRead(packet,72,&newer,history.next,&range)==TC_FEED_WAIT && range.oldest==newer.boundary+1);
 }
 puts("PASS rolling confirmed feed: moving head, repeated ring wrap, exact ten-row delivery, stale/wait statuses, context/serial binding, valid-checksum malformed metadata, atomic rejection");return 0;
}
