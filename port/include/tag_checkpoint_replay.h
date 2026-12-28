#ifndef TAG_CHECKPOINT_REPLAY_H
#define TAG_CHECKPOINT_REPLAY_H
#include "tag_checkpoint_feed.h"
#include "tag_checkpoint_input_tail.h"
enum {TC_REPLAY_KEEP=32};
typedef struct TcReplay {
 LhHistory history;TcFeedContext context;
 uint64_t readMax,head,oldest,accepted,reads;int ready;
} TcReplay;
/* Receiver-owned, 600-frame cache. Initial tail and subsequent validated feed
   are the ONLY input sources. No future gameplay state/oracles, raw pointers or
   automatic admission. Caller loads batches on demand and keeps rollback rows.
   Invalid init/accept/read leaves the target state and output unchanged. */
int TcReplay_Init(TcReplay *,const TcFeedContext *,const unsigned char *,size_t);
int TcReplay_Accept(TcReplay *,const unsigned char *,size_t);
int TcReplay_Read(TcReplay *,uint64_t,unsigned char *,size_t);
#endif
