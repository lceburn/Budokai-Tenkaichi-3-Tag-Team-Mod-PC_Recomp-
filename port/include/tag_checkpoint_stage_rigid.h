#ifndef TAG_CHECKPOINT_STAGE_RIGID_H
#define TAG_CHECKPOINT_STAGE_RIGID_H
#include <stddef.h>
#include <stdint.h>
/* Prepared stage-debris pool, user/contact-buffer pointers must be zero.
   Does not restore destructible objects, their model nodes or stage loading. */
enum {TC_RIGID_CAPACITY=128,TC_RIGID_NODE_BYTES=376,
      TC_RIGID_PACKET_MAX=32+127*TC_RIGID_NODE_BYTES,TC_RIGID_NATIVE_BYTES=0x12010};
typedef struct TcRigidBinding {unsigned char *pool;size_t bytes;uint32_t address;} TcRigidBinding;
int TcRigid_Validate(const unsigned char *,size_t);
int TcRigid_Capture(const TcRigidBinding *,unsigned char *,size_t,size_t *);
/* Preflight precedes writes; native list pointers are rebuilt locally. */
int TcRigid_Preflight(const TcRigidBinding *,const unsigned char *,size_t);
int TcRigid_Apply(const TcRigidBinding *,const unsigned char *,size_t);
#endif
