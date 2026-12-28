#ifndef TAG_CHECKPOINT_FEED_H
#define TAG_CHECKPOINT_FEED_H
#include "tag_live_history.h"
enum {TC_FEED_REQUEST=48,TC_FEED_HEADER=112,TC_FEED_MAX=112+LH_BATCH*LH_FRAME_BYTES,
 TC_FEED_STATUS=72,TC_FEED_WAIT=1,TC_FEED_STALE=2,TC_FEED_BUSY=3};
typedef struct TcFeedContext {uint64_t build,data,epoch,serial,boundary,snapshot;unsigned mask;} TcFeedContext;
typedef struct TcFeedRange {uint64_t first,oldest,head;unsigned count;} TcFeedRange;
/* Experimental confirmed-input DELIVERY only. Head is exclusive, never a promise
   that a joining simulation has caught up or passed a gameplay-state digest.
   Epoch/serial/snapshot binding applies to every request, batch and status.
   Oldest is clipped to boundary+1 when a newer checkpoint reuses shared history.
   Failed decoding leaves all output arguments and buffers unchanged. */
int TcFeed_RequestEncode(const TcFeedContext *,uint64_t,unsigned,unsigned char *,size_t);
int TcFeed_RequestRead(const unsigned char *,size_t,const TcFeedContext *,uint64_t *,unsigned *);
int TcFeed_Encode(const LhHistory *,const TcFeedContext *,uint64_t,unsigned,unsigned char *,size_t,size_t *);
int TcFeed_Read(const unsigned char *,size_t,const TcFeedContext *,uint64_t,unsigned,unsigned char *,size_t,TcFeedRange *);
int TcFeed_StatusEncode(const TcFeedContext *,uint64_t,uint64_t,uint64_t,unsigned char *,size_t);
int TcFeed_StatusRead(const unsigned char *,size_t,const TcFeedContext *,uint64_t,TcFeedRange *);
#endif
