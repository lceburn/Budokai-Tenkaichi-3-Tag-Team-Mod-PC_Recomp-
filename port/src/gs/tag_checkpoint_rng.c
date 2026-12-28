#include "../../include/tag_checkpoint_rng.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','R','N','G','0','0','1'};
static int valid(const TcRng *s) {
    return s && s->index<=625 && (s->vu0&UINT32_C(0xff800000))==UINT32_C(0x3f800000)
           && s->scene<150889;
}
static void put32(unsigned char *p,uint32_t value) {
    unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(value>>(i*8));
}
static uint32_t get32(const unsigned char *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
int TcRng_Encode(const TcRng *state,unsigned char *out,size_t size) {
    unsigned i;
    if(!out || size!=TC_RNG_BYTES || !valid(state))return 0;
    memcpy(out,magic,8);put32(out+8,0);put32(out+12,state->index);
    put32(out+16,(uint32_t)state->libc);put32(out+20,(uint32_t)(state->libc>>32));
    put32(out+24,state->scene);put32(out+28,state->vu0);
    for(i=0;i<TC_RNG_WORDS;i++)put32(out+32+i*4,state->mt[i]);
    return 1;
}
int TcRng_Decode(const unsigned char *data,size_t size,TcRng *out) {
    TcRng state;unsigned i;
    if(!data || !out || size!=TC_RNG_BYTES || memcmp(data,magic,8) || get32(data+8))return 0;
    memset(&state,0,sizeof(state));state.index=get32(data+12);
    state.libc=(uint64_t)get32(data+16)|((uint64_t)get32(data+20)<<32);
    state.scene=get32(data+24);state.vu0=get32(data+28);
    for(i=0;i<TC_RNG_WORDS;i++)state.mt[i]=get32(data+32+i*4);
    if(!valid(&state))return 0;
    *out=state;return 1;
}
