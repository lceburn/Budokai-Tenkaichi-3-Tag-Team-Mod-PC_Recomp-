#ifndef TAG_CHECKPOINT_DISC_SET_H
#define TAG_CHECKPOINT_DISC_SET_H
#include "tag_checkpoint_disc.h"
#include "tag_checkpoint_disc_queue.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Ordinary shot IDs are array indices shared with the held-shot queue. This
   section requires prepared local tasks; it does not recreate a task tree. */
enum {TC_DS_PACKET_MAX=32+TC_DQ_PACKET_MAX+TC_DQ_CAPACITY*TC_DISC_PACKET_BYTES};
typedef struct TcDiscSet {
    uint32_t count;
    TcDiscQueue queue;
    TcDisc shot[TC_DQ_CAPACITY];
} TcDiscSet;
int TcDiscSet_Validate(const TcDiscSet *);
int TcDiscSet_Capture(const TcDiscBinding *,unsigned,const TcDiscQueue *,TcDiscSet *);
int TcDiscSet_Encode(const TcDiscSet *,unsigned char *,size_t,size_t *);
int TcDiscSet_Decode(const unsigned char *,size_t,TcDiscSet *);
/* Validate all shots/bindings before any shot is written. Native queue links
   need their own preflight/application using the same prepared task map. */
int TcDiscSet_ApplyShots(const TcDiscSet *,const TcDiscBinding *,unsigned);
#ifdef __cplusplus
}
#endif
#endif
