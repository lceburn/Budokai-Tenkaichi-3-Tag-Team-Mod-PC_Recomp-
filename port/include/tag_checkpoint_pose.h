#ifndef TAG_CHECKPOINT_POSE_H
#define TAG_CHECKPOINT_POSE_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Numeric node/blend poses only. Native pool links, object node tables,
   visibility flags and active bytes remain receiver-local. Prepared model
   identity must additionally be verified by the enclosing checkpoint. */
enum { TC_POSE_NODES=0xa9, TC_POSE_WORDS=52, TC_POSE_NATIVE_BYTES=0xe0,
       TC_POSE_PACKET_MAX=32+TC_POSE_NODES*(4+4*TC_POSE_WORDS) };
typedef struct TcPoseNode {uint32_t id,word[TC_POSE_WORDS];} TcPoseNode;
typedef struct TcPose {uint32_t actor,chara,costume,count;TcPoseNode node[TC_POSE_NODES];} TcPose;
typedef struct TcPoseLocalNode {uint32_t id;unsigned char *data;size_t bytes;} TcPoseLocalNode;
typedef struct TcPoseBinding {
    uint32_t actor,chara,costume,count;
    /* Complete prepared model node set, sorted by node ID, not pool address. */
    TcPoseLocalNode node[TC_POSE_NODES];
} TcPoseBinding;
int TcPose_Capture(const TcPoseBinding *,TcPose *);
/* All identities, topology and numeric data are validated before any write.
   This component alone cannot resume an actor or authorize a live join. */
int TcPose_Apply(const TcPose *,const TcPoseBinding *);
int TcPose_Encode(const TcPose *,unsigned char *,size_t,size_t *);
int TcPose_Decode(const unsigned char *,size_t,TcPose *);
#ifdef __cplusplus
}
#endif
#endif
