#ifndef TAG_CHECKPOINT_CLOCK_ANCHOR_H
#define TAG_CHECKPOINT_CLOCK_ANCHOR_H
#include <stdint.h>
/* Unsigned offset deliberately represents either direction modulo 2^32.
   Only the bounded fixture clock is mapped, never an absolute network frame. */
static inline int TcClockAnchor_Offset(unsigned source,unsigned local,unsigned *offset){
 if(!offset || source<31 || source>900 || local<31 || local>1200)return 0;
 *offset=(uint32_t)source-(uint32_t)local;return 1;
}
/* Opt-in streaming clock: retain explicit overflow headroom, not fixture ticks. */
static inline int TcClockAnchor_StreamOffset(unsigned source,unsigned local,unsigned *offset){
 if(!offset || source<31 || source>UINT32_MAX-4096 || local<31 || local>UINT32_MAX-4096)return 0;
 *offset=(uint32_t)source-(uint32_t)local;return 1;
}
/* Readiness-based receiver may bind before the old diagnostic warmup tick. */
static inline int TcClockAnchor_ReadyOffset(unsigned source,unsigned local,unsigned *offset){
 if(!offset || source<31 || source>UINT32_MAX-4096 || !local || local>UINT32_MAX-4096)return 0;
 *offset=(uint32_t)source-(uint32_t)local;return 1;
}
#endif
