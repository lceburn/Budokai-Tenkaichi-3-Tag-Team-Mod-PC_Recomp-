#ifndef TAG_CHECKPOINT_EMITTER_RESOURCES_NATIVE_H
#define TAG_CHECKPOINT_EMITTER_RESOURCES_NATIVE_H
#include "battle/eft_h.h"
#include "battle/eft_u.h"
#include "../../port/include/tag_checkpoint_emitter_resources.h"
typedef struct TcEmitterResourceContext {uint32_t actor,chara,costume,manager;EftSet *set;} TcEmitterResourceContext;
typedef struct TcEmitterLocalResource {EftUPtclRes *res;EftUPtclDef *def;EftUPtclDef2 *def2;} TcEmitterLocalResource;
/* Context/resources are caller-resolved LOCAL data, never peer addresses.
   Charging part identity requires the parent's handle table. Shared impact
   part identity requires a unique checked impact-table resource match. */
/* Attribution only. Generic-manager identity is validated by the local caller.
   This does not produce an admissible portable key. */
int TagCheckpointImpactEmitter_Identify(const EftUPtclWork *,TcEmitterResource *);
int TagCheckpointImpactEmitter_Context(unsigned,unsigned,TcEmitterResourceContext *);
int TagCheckpointOrbEmitter_Identify(const EftUPtclWork *,unsigned *,unsigned *);
int TagCheckpointEmitterResource_Matches(const TcEmitterResourceContext *,unsigned,const EftUPtclWork *);
int TagCheckpointEmitterResource_Capture(const TcEmitterResourceContext *,unsigned,const EftUPtclWork *,TcEmitterResource *);
int TagCheckpointEmitterResource_Resolve(const TcEmitterResourceContext *,const TcEmitterResource *,TcEmitterLocalResource *);
#endif
