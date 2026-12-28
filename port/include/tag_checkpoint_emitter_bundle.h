#ifndef TAG_CHECKPOINT_EMITTER_BUNDLE_H
#define TAG_CHECKPOINT_EMITTER_BUNDLE_H
#include "tag_checkpoint_emitter.h"
#include "tag_checkpoint_particles.h"
#include "tag_checkpoint_rng.h"
enum { TC_EMITTER_BUNDLE_MAX=64+60*TC_EMITTER_PACKET_BYTES+TC_PARTICLES_PACKET_MAX+TC_RNG_BYTES };
/* Trusted local experiment context. No addresses, task headers or parent state.
   The frame is a fixture boundary, not yet an authoritative room frame. */
typedef struct TcEmitterBundleContext {uint32_t build[2],stage,actors,frame[2];} TcEmitterBundleContext;
typedef struct TcEmitterBundle {
    uint32_t count;
    TcEmitter emitter[60];
    TcParticles particles;
    unsigned char rng[TC_RNG_BYTES];
} TcEmitterBundle;
int TcEmitterBundle_Encode(const TcEmitterBundle *,const TcEmitterBundleContext *,unsigned char *,size_t,size_t *);
int TcEmitterBundle_Decode(const unsigned char *,size_t,const TcEmitterBundleContext *,TcEmitterBundle *);
#endif
