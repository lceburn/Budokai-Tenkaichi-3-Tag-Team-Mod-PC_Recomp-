#ifndef TAG_CHECKPOINT_ANIMATION_H
#define TAG_CHECKPOINT_ANIMATION_H
#include <stddef.h>
#include <stdint.h>
#include "tag_checkpoint_motion.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental animation-player component, not a full object/fighter restore.
   Binding pointers/addresses are RECEIVER-LOCAL and never appear in packets.
   The enclosing restore must prepare matching model resources and restore
   node/blend poses, actor flags, contacts and all other gameplay state. */
enum { TC_ANIM_NUMERIC=37, TC_ANIM_CLOCKS=8, TC_ANIM_HIT=36,
       TC_ANIM_OBJECT_BYTES=0x1670, TC_ANIM_PACKET_MAX=520+2*TC_MOTION_MAX };
typedef struct TcAnimLayer {
    uint32_t present,bytes,numeric[TC_ANIM_NUMERIC];
    unsigned char motion[TC_MOTION_MAX];
} TcAnimLayer;
typedef struct TcAnimation {
    uint32_t actor,chara,costume,clock[TC_ANIM_CLOCKS],hit[TC_ANIM_HIT];
    TcAnimLayer layer[2];
} TcAnimation;
typedef struct TcAnimBinding {
    uint32_t actor,chara,costume,address[2];
    unsigned char *object,*motion[2];
    size_t objectBytes,motionBytes[2];
} TcAnimBinding;
/* Caller resolves local game addresses and supplies actual accessible bounds.
   Source bindings must identify the object's current decoded layer buffers. */
int TcAnimation_Capture(const TcAnimBinding *,TcAnimation *);
/* Validates both layers before changing any local destination. Requires
   separate caller-owned state and target buffers. No live-room entry point. */
int TcAnimation_Apply(const TcAnimation *,const TcAnimBinding *);
int TcAnimation_Encode(const TcAnimation *,unsigned char *,size_t,size_t *);
int TcAnimation_Decode(const unsigned char *,size_t,TcAnimation *);
#ifdef __cplusplus
}
#endif
#endif
