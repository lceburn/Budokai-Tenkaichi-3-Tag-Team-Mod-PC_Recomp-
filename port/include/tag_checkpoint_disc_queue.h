#ifndef TAG_CHECKPOINT_DISC_QUEUE_H
#define TAG_CHECKPOINT_DISC_QUEUE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {TC_DQ_OWNERS=15,TC_DQ_CAPACITY=150,
      TC_DQ_PACKET_MAX=32+8*TC_DQ_OWNERS+12*TC_DQ_CAPACITY};
#define TC_DQ_NONE UINT32_MAX
typedef struct TcDiscQueueNode {uint32_t flags,task,next;} TcDiscQueueNode;
/* Task IDs resolve through a prepared local task map, never native addresses.
   The enclosing projectile checkpoint must verify roster and task identities. */
typedef struct TcDiscQueue {
    uint32_t owners,capacity,tasks,cursor;
    uint32_t head[TC_DQ_OWNERS],tail[TC_DQ_OWNERS];
    TcDiscQueueNode node[TC_DQ_CAPACITY];
} TcDiscQueue;
int TcDiscQueue_Validate(const TcDiscQueue *);
int TcDiscQueue_Encode(const TcDiscQueue *,unsigned char *,size_t,size_t *);
int TcDiscQueue_Decode(const unsigned char *,size_t,TcDiscQueue *);
#ifdef __cplusplus
}
#endif
#endif
