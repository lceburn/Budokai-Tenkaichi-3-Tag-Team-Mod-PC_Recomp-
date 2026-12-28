#ifndef TAG_CHECKPOINT_LIVE_CAPTURE_H
#define TAG_CHECKPOINT_LIVE_CAPTURE_H
#include <stddef.h>
#include <stdint.h>
/* Opt-in prepared boundary capture. Normal room paths are unchanged. */
int TcLiveCapture_Store(unsigned,const unsigned char *,size_t);
int Port_CheckpointLiveBoundary(unsigned,unsigned,unsigned);
void Port_CheckpointLiveInputHash(uint64_t);
#endif
