#ifndef TAG_CHECKPOINT_CURRENT_CAPTURE_H
#define TAG_CHECKPOINT_CURRENT_CAPTURE_H
#include <stddef.h>
int Port_CheckpointCurrentWanted(unsigned);
void TcCurrent_Record(unsigned,unsigned,const unsigned char *,size_t,unsigned,unsigned);
#endif
