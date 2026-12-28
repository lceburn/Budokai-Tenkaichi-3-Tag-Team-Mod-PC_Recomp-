#ifndef TAG_CHECKPOINT_EMITTER_RESOURCES_H
#define TAG_CHECKPOINT_EMITTER_RESOURCES_H
#include <stddef.h>
#include <stdint.h>
enum {TC_EMITTER_RESOURCE_MAX=60,TC_EMITTER_RESOURCE_BYTES=28,
      TC_EMITTER_RESOURCES_PACKET_MAX=32+28*60};
/* Type-5 resource keys. Manager 3 is charged ki. 0x100..0x10d are
   shared impact sets: six hit sets followed by eight blast sets. Older
   validators reject these manager values. A resource key does not capture
   its owning task/handles. Fingerprints exclude texture upload caches.
   Context/build/data authentication belongs to the enclosing checkpoint. */
enum {TC_EMITTER_IMPACT_BASE=0x100,TC_EMITTER_IMPACT_SETS=14};
static int TcEmitterImpactManager(uint32_t m){return m>=TC_EMITTER_IMPACT_BASE && m<TC_EMITTER_IMPACT_BASE+TC_EMITTER_IMPACT_SETS;}
typedef struct TcEmitterResource {uint32_t actor,chara,costume,manager,part,hash[2];} TcEmitterResource;
typedef struct TcEmitterResources {uint32_t count;TcEmitterResource key[TC_EMITTER_RESOURCE_MAX];} TcEmitterResources;
static int TcEmitterResource_Valid(const TcEmitterResource *k){return k && k->actor<15 && k->chara<65536 && k->costume<16 && (k->manager==3 || TcEmitterImpactManager(k->manager)) && k->part<40 && (k->hash[0] || k->hash[1]);}
int TcEmitterResources_Encode(const TcEmitterResources *,unsigned char *,size_t,size_t *);
int TcEmitterResources_Decode(const unsigned char *,size_t,TcEmitterResources *);
#endif
