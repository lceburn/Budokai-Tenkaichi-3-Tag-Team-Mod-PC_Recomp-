#include "../../include/tag_checkpoint_flags.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','F','L','0','0','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
static int identity(uint32_t a,uint32_t c,uint32_t o,uint32_t m){return a<15 && c<65536 && o<16 && m<5;}
static int valid(const TcFlags *s) {
    unsigned i;
    if(!s || !identity(s->actor,s->chara,s->costume,s->member) || s->state[0]>12 || s->clashOnce>1)return 0;
    for(i=1+4*TC_FLAGS_ARRAY_BYTES;i<TC_FLAGS_STATE_BYTES;i++)if(s->state[i]>12)return 0;
    return 1;
}
static int binding(const TcFlagsBinding *b) {
    return b && identity(b->actor,b->chara,b->costume,b->member) && b->fighter && b->bytes>=TC_FLAGS_NATIVE_BYTES;
}
int TcFlags_Capture(const TcFlagsBinding *b,TcFlags *out) {
    TcFlags s;
    if(!out || !binding(b))return 0;
    memset(&s,0,sizeof(s));s.actor=b->actor;s.chara=b->chara;s.costume=b->costume;s.member=b->member;
    memcpy(s.state,b->fighter+0x1084,sizeof(s.state));memcpy(s.frame,b->fighter+0x1538,sizeof(s.frame));
    s.clashOnce=b->fighter[0x1540]&1;
    if(!valid(&s))return 0;
    *out=s;return 1;
}
int TcFlags_Apply(const TcFlags *s,const TcFlagsBinding *b) {
    if(!valid(s) || !binding(b) || s->actor!=b->actor || s->chara!=b->chara || s->costume!=b->costume || s->member!=b->member)return 0;
    memcpy(b->fighter+0x1084,s->state,sizeof(s->state));memcpy(b->fighter+0x1538,s->frame,sizeof(s->frame));
    b->fighter[0x1540]=(b->fighter[0x1540]&~1u)|s->clashOnce;return 1;
}
int TcFlags_Encode(const TcFlags *s,unsigned char *out,size_t bytes) {
    if(!out || bytes!=TC_FLAGS_PACKET_BYTES || !valid(s))return 0;
    memcpy(out,magic,8);put32(out+8,TC_FLAGS_PACKET_BYTES);put32(out+12,0);
    put32(out+16,s->actor);put32(out+20,s->chara);put32(out+24,s->costume);put32(out+28,s->member);
    memcpy(out+32,s->state,sizeof(s->state));memcpy(out+510,s->frame,sizeof(s->frame));out[518]=s->clashOnce;
    return 1;
}
int TcFlags_Decode(const unsigned char *data,size_t bytes,TcFlags *out) {
    TcFlags s;
    if(!data || !out || bytes!=TC_FLAGS_PACKET_BYTES || memcmp(data,magic,8) || get32(data+8)!=bytes || get32(data+12))return 0;
    memset(&s,0,sizeof(s));s.actor=get32(data+16);s.chara=get32(data+20);s.costume=get32(data+24);s.member=get32(data+28);
    memcpy(s.state,data+32,sizeof(s.state));memcpy(s.frame,data+510,sizeof(s.frame));s.clashOnce=data[518];
    if(!valid(&s))return 0;
    *out=s;return 1;
}
