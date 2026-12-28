#include "../../include/tag_checkpoint_animation.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','A','N','I','0','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static unsigned get16(const unsigned char *p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static void put32(unsigned char *p,uint32_t v){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static int finite_bits(uint32_t v){return (v&0x7f800000u)!=0x7f800000u;}
static int identity(uint32_t a,uint32_t c,uint32_t outfit){return a<15 && c<65536 && outfit<16;}
static int valid(const TcAnimation *s) {
    unsigned i,l;size_t used;
    if(!s || !identity(s->actor,s->chara,s->costume) || s->clock[0]>1 || s->clock[1]>2)return 0;
    for(i=2;i<TC_ANIM_CLOCKS;i++)if(!finite_bits(s->clock[i]))return 0;
    if(((s->hit[7]>>16)&255)>8)return 0;
    for(i=0;i<7;i++)if(i!=3 && !finite_bits(s->hit[i]))return 0;
    if(!finite_bits(s->hit[10]))return 0;
    for(l=0;l<2;l++) {
        const TcAnimLayer *layer=&s->layer[l];
        if(layer->present>1 || !finite_bits(layer->numeric[0]))return 0;
        if(!layer->present){if(layer->bytes)return 0;continue;}
        if(!TcMotion_Measure(layer->motion,layer->bytes,&used) || used!=layer->bytes)return 0;
        {float length=(float)get16(layer->motion+2);uint32_t bits;memcpy(&bits,&length,4);
         if(bits!=layer->numeric[0])return 0;}
        for(i=0;i<71;i++) {
            unsigned offset=get16(layer->motion+6+i*2)*4;
            unsigned cursor=(layer->numeric[(i+3)/2]>>(((i+3)%2)*16))&65535;
            if(offset && cursor>=get16(layer->motion+offset+2))return 0;
        }
    }
    return 1;
}
static int binding(const TcAnimBinding *b) {
    return b && identity(b->actor,b->chara,b->costume) && b->object && b->objectBytes>=TC_ANIM_OBJECT_BYTES;
}
int TcAnimation_Capture(const TcAnimBinding *b,TcAnimation *out) {
    TcAnimation s;unsigned l;size_t used;
    if(!out || !binding(b))return 0;
    memset(&s,0,sizeof(s));s.actor=b->actor;s.chara=b->chara;s.costume=b->costume;
    memcpy(s.clock,b->object+0xc70,sizeof(s.clock));memcpy(s.hit,b->object+0xc90,sizeof(s.hit));
    for(l=0;l<2;l++) {
        uint32_t address=get32(b->object+0xb40+l*0x98);
        memcpy(s.layer[l].numeric,b->object+0xb44+l*0x98,sizeof(s.layer[l].numeric));
        s.layer[l].present=address!=0;
        if(address) {
            if(address!=b->address[l] || !b->motion[l] ||
               !TcMotion_Measure(b->motion[l],b->motionBytes[l],&used))return 0;
            s.layer[l].bytes=(uint32_t)used;memcpy(s.layer[l].motion,b->motion[l],used);
        }
    }
    if(!valid(&s))return 0;
    *out=s;return 1;
}
int TcAnimation_Apply(const TcAnimation *s,const TcAnimBinding *b) {
    unsigned l;
    if(!binding(b) || !valid(s) || s->actor!=b->actor || s->chara!=b->chara || s->costume!=b->costume)return 0;
    for(l=0;l<2;l++)if(s->layer[l].present && (!b->address[l] || !b->motion[l] || b->motionBytes[l]<s->layer[l].bytes))return 0;
    for(l=0;l<2;l++) {
        if(s->layer[l].present)memcpy(b->motion[l],s->layer[l].motion,s->layer[l].bytes);
        put32(b->object+0xb40+l*0x98,s->layer[l].present?b->address[l]:0);
        memcpy(b->object+0xb44+l*0x98,s->layer[l].numeric,sizeof(s->layer[l].numeric));
    }
    memcpy(b->object+0xc70,s->clock,sizeof(s->clock));memcpy(b->object+0xc90,s->hit,sizeof(s->hit));return 1;
}
int TcAnimation_Encode(const TcAnimation *s,unsigned char *out,size_t capacity,size_t *written) {
    size_t bytes,at=32;unsigned i,l;
    if(!out || !written || !valid(s))return 0;
    bytes=520+(size_t)s->layer[0].bytes+s->layer[1].bytes;if(capacity<bytes)return 0;
    memcpy(out,magic,8);put32(out+8,(uint32_t)bytes);put32(out+12,0);
    put32(out+16,s->actor);put32(out+20,s->chara);put32(out+24,s->costume);put32(out+28,44);
    for(i=0;i<TC_ANIM_CLOCKS;i++,at+=4)put32(out+at,s->clock[i]);
    for(i=0;i<TC_ANIM_HIT;i++,at+=4)put32(out+at,s->hit[i]);
    for(l=0;l<2;l++) {
        put32(out+at,s->layer[l].present);put32(out+at+4,s->layer[l].bytes);at+=8;
        for(i=0;i<TC_ANIM_NUMERIC;i++,at+=4)put32(out+at,s->layer[l].numeric[i]);
        memcpy(out+at,s->layer[l].motion,s->layer[l].bytes);at+=s->layer[l].bytes;
    }
    *written=at;return 1;
}
int TcAnimation_Decode(const unsigned char *data,size_t bytes,TcAnimation *out) {
    TcAnimation s;unsigned i,l;size_t at=32;
    if(!data || !out || bytes<520 || bytes>TC_ANIM_PACKET_MAX || memcmp(data,magic,8) ||
       get32(data+8)!=bytes || get32(data+12) || get32(data+28)!=44)return 0;
    memset(&s,0,sizeof(s));s.actor=get32(data+16);s.chara=get32(data+20);s.costume=get32(data+24);
    for(i=0;i<TC_ANIM_CLOCKS;i++,at+=4)s.clock[i]=get32(data+at);
    for(i=0;i<TC_ANIM_HIT;i++,at+=4)s.hit[i]=get32(data+at);
    for(l=0;l<2;l++) {
        if(bytes-at<156)return 0;
        s.layer[l].present=get32(data+at);s.layer[l].bytes=get32(data+at+4);at+=8;
        for(i=0;i<TC_ANIM_NUMERIC;i++,at+=4)s.layer[l].numeric[i]=get32(data+at);
        if(s.layer[l].bytes>TC_MOTION_MAX || s.layer[l].bytes>bytes-at)return 0;
        memcpy(s.layer[l].motion,data+at,s.layer[l].bytes);at+=s.layer[l].bytes;
    }
    if(at!=bytes || !valid(&s))return 0;
    *out=s;return 1;
}
