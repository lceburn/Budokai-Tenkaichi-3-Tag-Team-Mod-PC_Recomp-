#ifndef TAG_CHECKPOINT_PARTICLES_NATIVE_H
#define TAG_CHECKPOINT_PARTICLES_NATIVE_H
#include "battle/eft_u.h"
#include "../../port/include/tag_checkpoint_particles.h"
/* Map order is a logical emitter ID assigned by the enclosing task checkpoint.
   Pool indices retain native allocation order; all links are rebound locally. */
int TagCheckpointParticles_Capture(EftUPtclMgr *,EftUPtclWork *const *,unsigned,TcParticles *);
int TagCheckpointParticles_CanApply(const TcParticles *,EftUPtclMgr *,EftUPtclWork *const *,unsigned);
int TagCheckpointParticles_Apply(const TcParticles *,EftUPtclMgr *,EftUPtclWork *const *,unsigned);
#endif
