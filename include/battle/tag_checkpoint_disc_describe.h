#ifndef TAG_CHECKPOINT_DISC_DESCRIBE_H
#define TAG_CHECKPOINT_DISC_DESCRIBE_H
#include "battle/tag_checkpoint_disc_queue_native.h"
#include "battle/tag_checkpoint_task_pool_native.h"
/* Read-only process-local bindings, not wire addresses. logicalMap is either
   NULL (physical-slot identity) or a complete stable 150-slot mapping. Outputs
   must be distinct buffers; they are published together only after validation.
   Does not create, advance, release or restore any shot, or certify flight data. */
int TagCheckpointDiscs_Describe(EftDiscMgr *,BtlTask *const *,BtlTask **,
                              unsigned *,TcDiscQueue *,TcTaskPool *);
#endif
