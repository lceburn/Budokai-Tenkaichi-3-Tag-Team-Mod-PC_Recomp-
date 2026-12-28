#ifndef TAG_CHECKPOINT_DISC_QUEUE_NATIVE_H
#define TAG_CHECKPOINT_DISC_QUEUE_NATIVE_H
#include "battle/eft_p.h"
#include "../../port/include/tag_checkpoint_disc_queue.h"
/* Prepared local tasks may live at different addresses/physical pool slots.
   This adapter never accepts an address from the serialized queue. */
int TagCheckpointDiscQueue_Capture(EftDiscMgr *,EftPTask *const *,unsigned,TcDiscQueue *);
int TagCheckpointDiscQueue_CanApply(const TcDiscQueue *,EftDiscMgr *,EftPTask *const *,unsigned);
int TagCheckpointDiscQueue_Apply(const TcDiscQueue *,EftDiscMgr *,EftPTask *const *,unsigned);
#endif
