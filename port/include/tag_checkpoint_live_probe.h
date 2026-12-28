#ifndef TAG_CHECKPOINT_LIVE_PROBE_H
#define TAG_CHECKPOINT_LIVE_PROBE_H
#include "tag_checkpoint_feed.h"
enum {TC_LIVE_BYTES=128};
typedef struct TcLiveProbe {uint64_t nonce,sequence,oldest,head,frame,stamp,frequency;} TcLiveProbe;
/* SAME-HOST experimental observation only, not a network clock/admission packet.
   Performance-counter domain must match; freshness <= one second. */
int TcLiveProbe_Encode(const TcFeedContext *,const TcLiveProbe *,unsigned char *,size_t);
int TcLiveProbe_Read(const unsigned char *,size_t,const TcFeedContext *,uint64_t,uint64_t,uint64_t,TcLiveProbe *);
#endif
