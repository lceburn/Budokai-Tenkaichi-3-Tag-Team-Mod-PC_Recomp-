#ifndef TAG_CHECKPOINT_PARTICLES_H
#define TAG_CHECKPOINT_PARTICLES_H
#include <stddef.h>
#include <stdint.h>
/* Partial general-particle state. The enclosing checkpoint must prepare and
   identify emitter tasks and restore their runtime/resources separately. */
enum {TC_PARTICLES_CAPACITY=500,TC_PARTICLES_EMITTERS=60,
      TC_PARTICLES_WORDS=71,TC_PARTICLES_NODE_BYTES=292,
      TC_PARTICLES_PACKET_MAX=32+12*60+292*500};
#define TC_PARTICLES_NONE UINT32_MAX
typedef struct TcParticle {uint32_t next,prev,word[TC_PARTICLES_WORDS];} TcParticle;
typedef struct TcParticles {
    uint32_t emitters,cursor,used;
    uint32_t head[TC_PARTICLES_EMITTERS],tail[TC_PARTICLES_EMITTERS],count[TC_PARTICLES_EMITTERS];
    TcParticle particle[TC_PARTICLES_CAPACITY];
} TcParticles;
int TcParticles_Validate(const TcParticles *);
int TcParticles_Encode(const TcParticles *,unsigned char *,size_t,size_t *);
int TcParticles_Decode(const unsigned char *,size_t,TcParticles *);
#endif
