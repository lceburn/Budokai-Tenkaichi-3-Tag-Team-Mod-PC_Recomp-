#ifndef TAG_LIVE_HISTORY_H
#define TAG_LIVE_HISTORY_H
#include <stddef.h>
#include <stdint.h>
#include "tag_live_join.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental server-side input history. Not wired to existing room history.
   This is storage, not a wire structure or a complete checkpoint: membership
   events and verified assets must be coordinated by the eventual caller. */
enum { LH_PLAYERS=10, LH_PAD_BYTES=18, LH_FRAME_BYTES=LH_PLAYERS*LH_PAD_BYTES,
       LH_BATCH=16, LH_CAPACITY=LJ_MAX_GAP };
typedef struct LhHistory {
    uint64_t epoch,first,next;
    unsigned char input[LH_CAPACITY][LH_FRAME_BYTES];
} LhHistory;
/* Owned by one simulation thread. Init clears metadata; old bytes are never
   readable after a reset until explicitly appended in the new epoch. */
int Lh_Init(LhHistory *,uint64_t epoch,uint64_t first);
int Lh_Append(LhHistory *,uint64_t epoch,uint64_t frame,const unsigned char *,size_t);
/* Reads at most one bounded batch. Stale/out-of-window requests fail without
   changing output. The caller requests a newer checkpoint instead of waiting
   on current players or extending retention. */
int Lh_Copy(const LhHistory *,uint64_t epoch,uint64_t first,unsigned count,
            unsigned char *,size_t);
#ifdef __cplusplus
}
#endif
#endif
