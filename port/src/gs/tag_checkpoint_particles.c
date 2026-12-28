#include "../../include/tag_checkpoint_particles_graph.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(i*8));}
int TcParticles_Validate(const TcParticles *s){return TcParticles_Graph(s);}
int TcParticles_Encode(const TcParticles *s,unsigned char *p,size_t capacity,size_t *written){
    unsigned i,j;size_t at=32,bytes;if(!p || !written || !TcParticles_Graph(s))return 0;
    bytes=32+12*s->emitters+TC_PARTICLES_NODE_BYTES*TC_PARTICLES_CAPACITY;if(bytes>capacity)return 0;
    memcpy(p,"TCPART01",8);wr(p+8,bytes);wr(p+12,0);wr(p+16,s->emitters);wr(p+20,s->cursor);wr(p+24,s->used);wr(p+28,TC_PARTICLES_CAPACITY);
    for(i=0;i<s->emitters;i++,at+=12){wr(p+at,s->head[i]);wr(p+at+4,s->tail[i]);wr(p+at+8,s->count[i]);}
    for(i=0;i<TC_PARTICLES_CAPACITY;i++){
        wr(p+at,s->particle[i].next);wr(p+at+4,s->particle[i].prev);at+=8;
        for(j=0;j<TC_PARTICLES_WORDS;j++,at+=4)wr(p+at,s->particle[i].word[j]);
    }
    *written=bytes;return 1;
}
int TcParticles_Decode(const unsigned char *p,size_t bytes,TcParticles *out){
    TcParticles s;unsigned i,j;size_t at=32;
    if(!p || !out || bytes<32 || bytes>TC_PARTICLES_PACKET_MAX || memcmp(p,"TCPART01",8) || rd(p+8)!=bytes || rd(p+12) || rd(p+16)>TC_PARTICLES_EMITTERS || rd(p+28)!=TC_PARTICLES_CAPACITY || bytes!=32+12*rd(p+16)+TC_PARTICLES_NODE_BYTES*TC_PARTICLES_CAPACITY)return 0;
    memset(&s,0,sizeof(s));s.emitters=rd(p+16);s.cursor=rd(p+20);s.used=rd(p+24);
    for(i=0;i<TC_PARTICLES_EMITTERS;i++)s.head[i]=s.tail[i]=TC_PARTICLES_NONE;
    for(i=0;i<s.emitters;i++,at+=12){s.head[i]=rd(p+at);s.tail[i]=rd(p+at+4);s.count[i]=rd(p+at+8);}
    for(i=0;i<TC_PARTICLES_CAPACITY;i++){
        s.particle[i].next=rd(p+at);s.particle[i].prev=rd(p+at+4);at+=8;
        for(j=0;j<TC_PARTICLES_WORDS;j++,at+=4)s.particle[i].word[j]=rd(p+at);
    }
    if(!TcParticles_Graph(&s))return 0;*out=s;return 1;
}
