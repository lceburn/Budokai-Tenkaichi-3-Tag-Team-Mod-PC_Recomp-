#include "../../include/tag_checkpoint_emitter_bundle.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static uint64_t hash(const unsigned char *p,size_t bytes){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<bytes;i++)if(i<48 || i>=56){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int context(const TcEmitterBundleContext *c){return c && (c->build[0] || c->build[1]) && c->actors && c->actors<=15;}
int TcEmitterBundle_Encode(const TcEmitterBundle *s,const TcEmitterBundleContext *c,unsigned char *p,size_t capacity,size_t *written){
    TcRng rng;size_t at=64,partBytes,total;uint64_t h;unsigned i;
    if(!s || !context(c) || !p || !written || s->count>60 || s->particles.emitters!=s->count || !TcParticles_Validate(&s->particles) || !TcRng_Decode(s->rng,TC_RNG_BYTES,&rng))return 0;
    total=64+s->count*TC_EMITTER_PACKET_BYTES+32+12*s->count+TC_PARTICLES_NODE_BYTES*TC_PARTICLES_CAPACITY+TC_RNG_BYTES;
    if(total>capacity)return 0;
    for(i=0;i<s->count;i++)if(!TcEmitter_Valid(s->emitter+i) || (s->emitter[i].word[110]&4) || s->emitter[i].resource.actor>=c->actors)return 0;
    memset(p,0,64);memcpy(p,"TCEBND01",8);wr(p+8,total);wr(p+12,s->count);wr(p+16,c->build[0]);wr(p+20,c->build[1]);wr(p+24,c->stage);wr(p+28,c->actors);wr(p+32,c->frame[0]);wr(p+36,c->frame[1]);wr(p+44,TC_RNG_BYTES);
    for(i=0;i<s->count;i++,at+=TC_EMITTER_PACKET_BYTES)if(!TcEmitter_Encode(s->emitter+i,p+at,TC_EMITTER_PACKET_BYTES))return 0;
    if(!TcParticles_Encode(&s->particles,p+at,capacity-at,&partBytes))return 0;wr(p+40,partBytes);at+=partBytes;
    memcpy(p+at,s->rng,TC_RNG_BYTES);h=hash(p,total);wr(p+48,(uint32_t)h);wr(p+52,(uint32_t)(h>>32));*written=total;return 1;
}
int TcEmitterBundle_Decode(const unsigned char *p,size_t bytes,const TcEmitterBundleContext *c,TcEmitterBundle *out){
    TcEmitterBundle s;TcRng rng;unsigned i,count;size_t at=64,partBytes;uint64_t h;
    if(!p || !out || !context(c) || bytes<64 || bytes>TC_EMITTER_BUNDLE_MAX || memcmp(p,"TCEBND01",8) || rd(p+8)!=bytes || (count=rd(p+12))>60 || rd(p+16)!=c->build[0] || rd(p+20)!=c->build[1] || rd(p+24)!=c->stage || rd(p+28)!=c->actors || rd(p+32)!=c->frame[0] || rd(p+36)!=c->frame[1] || rd(p+44)!=TC_RNG_BYTES || rd(p+56) || rd(p+60))return 0;
    partBytes=rd(p+40);if(partBytes<32 || partBytes>TC_PARTICLES_PACKET_MAX || bytes!=64+count*TC_EMITTER_PACKET_BYTES+partBytes+TC_RNG_BYTES)return 0;
    h=hash(p,bytes);if(rd(p+48)!=(uint32_t)h || rd(p+52)!=(uint32_t)(h>>32))return 0;
    memset(&s,0,sizeof(s));s.count=count;
    for(i=0;i<count;i++,at+=TC_EMITTER_PACKET_BYTES)if(!TcEmitter_Decode(p+at,TC_EMITTER_PACKET_BYTES,s.emitter+i) || (s.emitter[i].word[110]&4) || s.emitter[i].resource.actor>=c->actors)return 0;
    if(!TcParticles_Decode(p+at,partBytes,&s.particles) || s.particles.emitters!=count)return 0;at+=partBytes;
    if(!TcRng_Decode(p+at,TC_RNG_BYTES,&rng))return 0;
    memcpy(s.rng,p+at,TC_RNG_BYTES);*out=s;return 1;
}
