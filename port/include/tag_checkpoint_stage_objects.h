#ifndef TAG_CHECKPOINT_STAGE_OBJECTS_H
#define TAG_CHECKPOINT_STAGE_OBJECTS_H
#include <stddef.h>
#include <stdint.h>
enum {TC_STG_OBJECTS=1024,TC_STG_REFS=8192,TC_STG_NAV=4096,
 TC_STG_OBJ_BYTES=80,TC_STG_REF_BYTES=112,TC_STG_NAV_BYTES=16,
 TC_STG_PACKET_MAX=32+TC_STG_OBJECTS*80+TC_STG_REFS*112+TC_STG_NAV*16};
/* All references in a binding are RECEIVER-LOCAL. Packet references are
   object/part-slot indices and resource signatures, never native addresses. */
typedef struct TcStagePartBinding {
 uint32_t object,slot;unsigned char *part,*node,*keys;size_t keyBytes;
} TcStagePartBinding;
typedef struct TcStageObjectsBinding {
 uint32_t stage,count,refs,navCount,activeBodies[4];
 unsigned char *objects,*definitions,*nav;TcStagePartBinding *part;
 size_t objectBytes,definitionBytes,navBytes;
} TcStageObjectsBinding;
/* Trusted process-local bindings only, never addresses received over the wire.
   Caller owns parts scratch (which may change on failure); out stays unchanged
   on rejection. Read-only: no stage reset, destruction, allocation or apply. */
int TcStageObjects_BindLocal(TcStageObjectsBinding *,unsigned,unsigned,unsigned,unsigned,TcStagePartBinding *,size_t);
int TcStageObjects_Validate(const unsigned char *,size_t);
int TcStageObjects_Capture(const TcStageObjectsBinding *,unsigned char *,size_t,size_t *);
/* Requires matching prepared resources and pre-restored debris physics.
   Full preflight before writes; does not replay destruction side effects. */
int TcStageObjects_Preflight(const TcStageObjectsBinding *,const unsigned char *,size_t);
int TcStageObjects_Apply(const TcStageObjectsBinding *,const unsigned char *,size_t);
#endif
