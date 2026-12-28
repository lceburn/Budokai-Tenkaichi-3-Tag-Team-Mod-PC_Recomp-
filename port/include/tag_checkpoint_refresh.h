#ifndef TAG_CHECKPOINT_REFRESH_H
#define TAG_CHECKPOINT_REFRESH_H
#include "tag_checkpoint_transfer.h"
#include "tag_checkpoint_input_tail.h"
#include "tag_live_join.h"
/* Frozen tail permits starting before oldest, but its first missing input must
   still be retained. A refresh must advance both generation and world boundary. */
static inline int TcRefresh_Newer(const TcTransferInfo *old,const TcTransferInfo *next,uint64_t oldest,uint64_t head){uint64_t first;unsigned n;
 if(!old || !next || (old->sourceTick && !TcTransfer_ClockMatches(old->sourceTick,old->boundary,next->sourceTick,next->boundary)) || next->build!=old->build || next->data!=old->data || next->epoch!=old->epoch || next->mask!=old->mask || !next->snapshotHash || next->serial<=old->serial || next->boundary<=old->boundary || next->tailBytes<TC_TAIL_HEADER || (next->tailBytes-TC_TAIL_HEADER)%LH_FRAME_BYTES || oldest>head || head-oldest>LH_CAPACITY)return 0;
 n=(next->tailBytes-TC_TAIL_HEADER)/LH_FRAME_BYTES;
 if(!n || n>LH_CAPACITY || next->boundary>UINT64_MAX-n-1)return 0;first=next->boundary+1+n;
 return first>=oldest && first<=head;
}
/* Four <=3 KiB chunks per 16 ms on this test transport. Reserve two input
   frames per send budget plus 32 for scheduling/queueing before selecting it. */
static inline int TcRefresh_TransferReady(const TcTransferInfo *old,const TcTransferInfo *next,uint64_t oldest,uint64_t head){uint64_t first,budgets,margin;
 if(!TcRefresh_Newer(old,next,oldest,head) || !next->snapshotBytes || next->snapshotBytes>TC_WIRE_SNAPSHOT_MAX || next->tailBytes>TC_WIRE_TAIL_MAX)return 0;
 first=next->boundary+1+(next->tailBytes-TC_TAIL_HEADER)/LH_FRAME_BYTES;
 budgets=((uint64_t)next->snapshotBytes+next->tailBytes+4*TC_WIRE_PAYLOAD-1)/(4*TC_WIRE_PAYLOAD);margin=2*budgets+32;
 return first-oldest>=margin;
}
static inline int TcRefresh_BridgedReady(const TcTransferInfo *old,const TcTransferInfo *next,uint64_t missing,uint64_t oldest,uint64_t head){
 uint64_t first;
 if(missing>=oldest || !TcRefresh_TransferReady(old,next,oldest,head) || missing<=old->boundary)return 0;
 first=next->boundary+1+(next->tailBytes-TC_TAIL_HEADER)/LH_FRAME_BYTES;
 /* A frozen tail can bridge an expired old-cache row. Requiring the snapshot
    itself to follow that row incorrectly excludes a valid snapshot+tail. */
 return missing<first;
}
/* Preserve the earlier strict selection outside repeated-recovery tests. */
static inline int TcRefresh_AdvancedReady(const TcTransferInfo *old,const TcTransferInfo *next,uint64_t missing,uint64_t oldest,uint64_t head){return missing<oldest && TcRefresh_TransferReady(old,next,oldest,head) && next->boundary>=missing;}
/* Receiver also prevents rewinding the native world already simulated. */
static inline int TcRefresh_ForwardWorld(uint64_t oldBoundary,uint64_t read,uint64_t missing,uint64_t boundary){return read>oldBoundary && read<missing && boundary>=read;}
typedef struct TcRefreshPressure {uint64_t boundary,read,first,next,oldest,head,ageMs;} TcRefreshPressure;
/* Decide at a native post-update point. Eight cached inputs protect reaching
   the next restore boundary; one live lead window remains as pressure margin. */
static inline int TcRefresh_Pressure(const TcRefreshPressure *s){uint64_t next;
 if(!s || s->read<=s->boundary || s->read==UINT64_MAX || s->first<=s->boundary || s->first>s->next || s->next-s->first>LH_CAPACITY || s->oldest<=s->boundary || s->oldest>s->head || s->head-s->oldest>LH_CAPACITY || s->next>s->head || s->ageMs>1000)return 0;
 next=s->read+1;
 return next>=s->first && next<s->next && s->next-next>=8 && s->head>next && s->head-next>=LH_CAPACITY-LJ_MAX_LEAD;
}
/* Rearm only after native input consumption reaches a fresh live lead window.
   Unlike pressure detection, a recent snapshot may precede the retained oldest. */
static inline int TcRefresh_CaughtUp(const TcRefreshPressure *s){uint64_t next;
 if(!s || s->read<=s->boundary || s->read==UINT64_MAX || s->first<=s->boundary || s->first>s->next || s->next-s->first>LH_CAPACITY || s->oldest>s->head || s->head-s->oldest>LH_CAPACITY || s->next>s->head || s->ageMs>1000)return 0;
 next=s->read+1;
 return s->first<=next && s->next>=next && s->head>=next && s->head-next<8;
}

#endif
