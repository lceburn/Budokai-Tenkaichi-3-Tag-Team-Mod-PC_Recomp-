#include "../../include/tag_checkpoint_emitter.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
int TcEmitter_Encode(const TcEmitter *s,unsigned char *p,size_t bytes){
    unsigned i;uint32_t k[7];if(!p || bytes!=TC_EMITTER_PACKET_BYTES || !TcEmitter_Valid(s))return 0;
    memset(p,0,32);memcpy(p,"TCEMIT01",8);wr(p+8,bytes);wr(p+12,TC_EMITTER_WORDS);
    k[0]=s->resource.actor;k[1]=s->resource.chara;k[2]=s->resource.costume;k[3]=s->resource.manager;k[4]=s->resource.part;k[5]=s->resource.hash[0];k[6]=s->resource.hash[1];
    for(i=0;i<7;i++)wr(p+32+i*4,k[i]);for(i=0;i<TC_EMITTER_WORDS;i++)wr(p+60+i*4,s->word[i]);return 1;
}
int TcEmitter_Decode(const unsigned char *p,size_t bytes,TcEmitter *out){
    TcEmitter s;unsigned i;if(!p || !out || bytes!=TC_EMITTER_PACKET_BYTES || memcmp(p,"TCEMIT01",8) || rd(p+8)!=bytes || rd(p+12)!=TC_EMITTER_WORDS)return 0;
    for(i=16;i<32;i++)if(p[i])return 0;
    s.resource.actor=rd(p+32);s.resource.chara=rd(p+36);s.resource.costume=rd(p+40);s.resource.manager=rd(p+44);s.resource.part=rd(p+48);s.resource.hash[0]=rd(p+52);s.resource.hash[1]=rd(p+56);
    for(i=0;i<TC_EMITTER_WORDS;i++)s.word[i]=rd(p+60+i*4);
    if(!TcEmitter_Valid(&s))return 0;*out=s;return 1;
}
