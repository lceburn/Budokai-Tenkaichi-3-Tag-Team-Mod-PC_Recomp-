#ifndef TAG_CHECKPOINT_DISC_RESTORE_H
#define TAG_CHECKPOINT_DISC_RESTORE_H
#include "battle/tag_checkpoint_disc_queue_native.h"
#include "battle/tag_checkpoint_task_pool_native.h"
#include "../../port/include/tag_checkpoint_disc_set.h"
/* Experimental cold ordinary-disc restore. The destination pool must be empty;
   the entire description is preflighted before constructors run. On success
   map contains logical shot IDs followed by the remaining local free slots.
   Local failure backups never cross a process boundary. */
int TagCheckpointDiscRestore(const TcDiscSet *,const TcTaskPool *,const unsigned char *,unsigned,BtlTask **);
/* Explicit fixture fault injection; disabled by default and gated by build test. */
void TagCheckpointDiscRestore_TestFailure(s32);
#endif
