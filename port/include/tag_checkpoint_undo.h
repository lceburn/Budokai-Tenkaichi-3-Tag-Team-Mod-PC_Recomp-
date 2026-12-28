#ifndef TAG_CHECKPOINT_UNDO_H
#define TAG_CHECKPOINT_UNDO_H
#include <stddef.h>
/* Receiver-local undo only. Pointers and saved bytes never enter a checkpoint.
   Exclusive simulation access and stable registered allocations are required. */
int TcUndo_Begin(size_t,unsigned);
int TcUndo_Active(void);
int TcUndo_Remember(void *,size_t);
int TcUndo_Commit(void);
int TcUndo_Rollback(void);
size_t TcUndo_Bytes(void);
unsigned TcUndo_Ranges(void);
#endif
