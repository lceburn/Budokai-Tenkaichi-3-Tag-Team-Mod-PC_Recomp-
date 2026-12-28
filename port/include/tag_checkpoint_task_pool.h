#ifndef TAG_CHECKPOINT_TASK_POOL_H
#define TAG_CHECKPOINT_TASK_POOL_H
#include <stddef.h>
#include <stdint.h>
enum {TC_TP_CAPACITY=150,TC_TP_PACKET_MAX=32+4*TC_TP_CAPACITY};
/* Logical local-map IDs, partitioned into active order then free order.
   No pointers, callbacks, work data or child trees are represented here. */
typedef struct TcTaskPool {uint32_t count,active,order[TC_TP_CAPACITY];} TcTaskPool;
int TcTaskPool_Validate(const TcTaskPool *);
int TcTaskPool_IndexByTraversal(TcTaskPool *);
int TcTaskPool_Encode(const TcTaskPool *,unsigned char *,size_t,size_t *);
int TcTaskPool_Decode(const unsigned char *,size_t,TcTaskPool *);
#endif
