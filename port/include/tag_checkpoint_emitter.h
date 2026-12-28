#ifndef TAG_CHECKPOINT_EMITTER_H
#define TAG_CHECKPOINT_EMITTER_H
#include "tag_checkpoint_emitter_resources.h"
enum {TC_EMITTER_WORDS=128,TC_EMITTER_PACKET_BYTES=32+28+4*128};
/* Numeric runtime only. Task ownership/order and particle links/count are
   separate components. Texture uploads/caches remain receiver-local. */
typedef struct TcEmitter {TcEmitterResource resource;uint32_t word[TC_EMITTER_WORDS];} TcEmitter;
static int TcEmitter_Valid(const TcEmitter *s){
    unsigned i;uint32_t f;
    if(!s || !TcEmitterResource_Valid(&s->resource) || s->word[8]>=16)return 0;
    f=s->word[110];if(!(f&1) || (f&~0x3ffu) || s->word[111]>255 || s->word[112]>65536 || ((f&0x20) && !s->word[112]))return 0;
    for(i=0;i<TC_EMITTER_WORDS;i++)if(i!=8 && i!=110 && i!=111 && i!=112 && (s->word[i]&0x7f800000u)==0x7f800000u)return 0;
    /* Bound the native emission loop even for an empty/fractional count.
       Zero-interval burst definitions need separate supported-loop handling. */
    if((s->word[36]&0x80000000u) || s->word[36]<0x3a800000u || ((s->word[117]&0x80000000u) && (s->word[117]&0x7fffffffu)>0x3f800000u))return 0;
    return 1;
}
int TcEmitter_Encode(const TcEmitter *,unsigned char *,size_t);
int TcEmitter_Decode(const unsigned char *,size_t,TcEmitter *);
#endif
