#include "../../include/tag_checkpoint_emitter_resources.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
int TcEmitterResources_Encode(const TcEmitterResources *s,unsigned char *p,size_t cap,size_t *written){
    unsigned i,j;size_t bytes;if(!s || !p || !written || s->count>TC_EMITTER_RESOURCE_MAX)return 0;
    for(i=0;i<s->count;i++)if(!TcEmitterResource_Valid(s->key+i))return 0;
    bytes=32+s->count*TC_EMITTER_RESOURCE_BYTES;if(cap<bytes)return 0;
    memset(p,0,32);memcpy(p,"TCEMRS01",8);wr(p+8,bytes);wr(p+12,s->count);
    for(i=0;i<s->count;i++){const uint32_t values[]={s->key[i].actor,s->key[i].chara,s->key[i].costume,s->key[i].manager,s->key[i].part,s->key[i].hash[0],s->key[i].hash[1]};for(j=0;j<7;j++)wr(p+32+i*28+j*4,values[j]);}
    *written=bytes;return 1;
}
int TcEmitterResources_Decode(const unsigned char *p,size_t bytes,TcEmitterResources *out){
    TcEmitterResources s;unsigned i;
    if(!p || !out || bytes<32 || bytes>TC_EMITTER_RESOURCES_PACKET_MAX || memcmp(p,"TCEMRS01",8) || rd(p+8)!=bytes || rd(p+12)>TC_EMITTER_RESOURCE_MAX || bytes!=32+rd(p+12)*28)return 0;
    for(i=16;i<32;i++)if(p[i])return 0;
    memset(&s,0,sizeof(s));s.count=rd(p+12);
    for(i=0;i<s.count;i++){
        const unsigned char *q=p+32+i*28;TcEmitterResource *k=s.key+i;
        k->actor=rd(q);k->chara=rd(q+4);k->costume=rd(q+8);k->manager=rd(q+12);k->part=rd(q+16);k->hash[0]=rd(q+20);k->hash[1]=rd(q+24);
        if(!TcEmitterResource_Valid(k))return 0;
    }
    *out=s;return 1;
}
