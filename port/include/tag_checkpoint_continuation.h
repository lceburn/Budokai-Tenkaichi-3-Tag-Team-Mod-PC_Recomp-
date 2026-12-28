#ifndef TAG_CHECKPOINT_CONTINUATION_H
#define TAG_CHECKPOINT_CONTINUATION_H
#include <stddef.h>
/* Trusted local observation stream only: never a restore/join input. */
int Port_CheckpointContinuationEnd(void);
int Port_CheckpointContinuationSample(unsigned);
int Port_CheckpointContinuationBegin(unsigned,unsigned);
int TcContinuation_Record(unsigned,unsigned,const unsigned char *,size_t);
#endif
