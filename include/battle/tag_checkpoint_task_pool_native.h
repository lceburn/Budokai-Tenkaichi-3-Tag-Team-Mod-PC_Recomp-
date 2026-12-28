#ifndef TAG_CHECKPOINT_TASK_POOL_NATIVE_H
#define TAG_CHECKPOINT_TASK_POOL_NATIVE_H
#include "battle/eft_ae.h"
#include "../../port/include/tag_checkpoint_task_pool.h"
/* Only a prepared, flat ordinary-disc pool is supported. Binding preserves
   local arrays, work pointers, physical indices and class/resource objects. */
int TagCheckpointTaskPool_Capture(BtlTaskList *,BtlTask *const *,unsigned,TcTaskPool *);
int TagCheckpointTaskPool_CanApply(const TcTaskPool *,BtlTaskList *,BtlTask *const *,unsigned);
int TagCheckpointTaskPool_Apply(const TcTaskPool *,BtlTaskList *,BtlTask *const *,unsigned);
#endif
