#include "../include/tag_checkpoint_replay.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static LhHistory source;static TcReplay replay,before;static unsigned char tail[TC_TAIL_MAX],packet[TC_FEED_MAX],row[LH_FRAME_BYTES],got[LH_FRAME_BYTES];
static void pattern(uint64_t frame){unsigned i;for(i=0;i<sizeof(row);i++)row[i]=(unsigned char)(frame*13+i*29);for(i=0;i<8;i++)row[i]=(unsigned char)(frame>>(8*i));}
static void append(uint64_t frame){pattern(frame);assert(Lh_Append(&source,3,frame,row,sizeof(row)));}
int main(void){TcFeedContext c={1,2,3,4,400,5,3},wrong;TcTailContext t={1,2,3,400,5,3};size_t bytes,tailBytes;unsigned i,n;uint64_t cursor;
 assert(Lh_Init(&source,3,401));for(i=401;i<657;i++)append(i);
 assert(TcTail_Encode(&source,&t,256,tail,sizeof(tail),&tailBytes));
 memset(&replay,0xa5,sizeof(replay));before=replay;wrong=c;wrong.snapshot++;assert(!TcReplay_Init(&replay,&wrong,tail,tailBytes) && !memcmp(&replay,&before,sizeof(replay)));
 assert(TcReplay_Init(&replay,&c,tail,tailBytes));assert(TcReplay_Init(&replay,&replay.context,tail,tailBytes));
 /* An eager producer cannot evict any unconsumed initial row. */
 for(i=657;i<1100;i++)append(i);
 while(replay.history.next+16<=1001){assert(TcFeed_Encode(&source,&c,replay.history.next,16,packet,sizeof(packet),&bytes));assert(TcReplay_Accept(&replay,packet,bytes));}
 assert(TcFeed_Encode(&source,&c,replay.history.next,16,packet,sizeof(packet),&bytes));before=replay;assert(!TcReplay_Accept(&replay,packet,bytes) && !memcmp(&replay,&before,sizeof(replay)));
 /* Consume lazily from the tail through 2,000 further frames. The producer
    window advances, old cache slots wrap, and recent rollback reads match. */
 for(cursor=401;cursor<2401;cursor++){
  while(source.next<cursor+40)append(source.next);
  while(replay.history.next<=cursor){n=(unsigned)(source.next-replay.history.next);if(n>16)n=16;assert(TcFeed_Encode(&source,&c,replay.history.next,n,packet,sizeof(packet),&bytes));assert(TcReplay_Accept(&replay,packet,bytes));}
  assert(TcReplay_Read(&replay,cursor,got,sizeof(got)));pattern(cursor);assert(!memcmp(row,got,sizeof(row)));
  if(cursor>432){assert(TcReplay_Read(&replay,cursor-12,got,sizeof(got)));pattern(cursor-12);assert(!memcmp(row,got,sizeof(row)));}
 }
 assert(replay.accepted>1700 && replay.history.first>1500 && replay.history.next-replay.history.first==600);
 before=replay;assert(!TcReplay_Accept(&replay,packet,bytes) && !memcmp(&replay,&before,sizeof(replay)));memset(got,0xa5,sizeof(got));assert(!TcReplay_Read(&replay,401,got,sizeof(got)) && !memcmp(&replay,&before,sizeof(replay)));for(i=0;i<sizeof(got);i++)assert(got[i]==0xa5);
 assert(TcFeed_Encode(&source,&c,replay.history.next,16,packet,sizeof(packet),&bytes));packet[bytes-1]^=1;assert(!TcReplay_Accept(&replay,packet,bytes) && !memcmp(&replay,&before,sizeof(replay)));
 puts("PASS bounded replay cache: validated initial tail, demand-driven streamed input, repeated ring wrap, recent rollback, unconsumed-row backpressure and atomic corruption/expiry rejection");return 0;
}
