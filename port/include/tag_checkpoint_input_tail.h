#ifndef TAG_CHECKPOINT_INPUT_TAIL_H
#define TAG_CHECKPOINT_INPUT_TAIL_H
#include "tag_live_history.h"
enum {TC_TAIL_HEADER=96,TC_TAIL_MAX=TC_TAIL_HEADER+LH_CAPACITY*LH_FRAME_BYTES};
typedef struct TcTailContext {uint64_t build,data,epoch,boundary,snapshot;unsigned mask;} TcTailContext;
/* Experimental trusted-local confirmed input tail, not a network protocol.
   Boundary is the last included network frame; payload begins at boundary+1. */
int TcTail_Encode(const LhHistory *,const TcTailContext *,unsigned,unsigned char *,size_t,size_t *);
int TcTail_Inspect(const unsigned char *,size_t,const TcTailContext *,unsigned *);
int TcTail_Read(const unsigned char *,size_t,const TcTailContext *,uint64_t,unsigned char *,size_t);
#endif
