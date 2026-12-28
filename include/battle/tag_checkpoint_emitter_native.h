#ifndef TAG_CHECKPOINT_EMITTER_NATIVE_H
#define TAG_CHECKPOINT_EMITTER_NATIVE_H
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "../../port/include/tag_checkpoint_emitter.h"
/* Destination must have matching local resource/texture bindings prepared.
   Does not allocate a task, call its constructor, or restore its particle list. */
int TagCheckpointEmitter_Capture(const TcEmitterResourceContext *,unsigned,const EftUPtclWork *,TcEmitter *);
int TagCheckpointEmitter_CanApply(const TcEmitterResourceContext *,const TcEmitter *,const EftUPtclWork *);
int TagCheckpointEmitter_Apply(const TcEmitterResourceContext *,const TcEmitter *,EftUPtclWork *);
#endif
