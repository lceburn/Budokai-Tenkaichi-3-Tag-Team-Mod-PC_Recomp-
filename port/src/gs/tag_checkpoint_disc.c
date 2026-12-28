#include "../../include/tag_checkpoint_disc.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','D','S','0','0','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
static int finite32(uint32_t n){return (n&0x7f800000u)!=0x7f800000u;}
static int identity(uint32_t actor,uint32_t kind,uint32_t resource){return actor<15 && (kind==0 || kind==1 || kind==3) && resource;}
static int valid(const TcDisc *s) {
    unsigned i;uint32_t packed;
    if(!s || !identity(s->actor,s->kind,s->resource) || (s->task[0]&~0xff03u) || s->attack[16]>65535)return 0;
    packed=s->arg[17];
    if((packed&255)>=32 || ((packed>>8)&255)>=32 || ((packed>>16)&255)!=s->actor || (packed>>24)!=s->kind || s->arg[19]>1 || (s->dynamic[31]&0x80))return 0;
    for(i=4;i<8;i++)if(!finite32(s->task[i]))return 0;
    for(i=0;i<17;i++)if(!finite32(s->arg[i]))return 0;
    for(i=0;i<4;i++)if(!finite32(s->attack[i]))return 0;
    for(i=8;i<12;i++)if(!finite32(s->attack[i]))return 0;
    for(i=0;i<31;i++)if(!finite32(s->dynamic[i]))return 0;
    return 1;
}
static int binding(const TcDiscBinding *b) {
    return b && identity(b->actor,b->kind,b->resource) && b->task && b->work &&
        b->taskBytes>=TC_DISC_TASK_BYTES && b->workBytes>=TC_DISC_WORK_BYTES &&
        !get32(b->work+0x30) && !get32(b->work+0x34) &&
        b->work[0x86]==b->actor && b->work[0x87]==b->kind && !(get32(b->work+0x4bc)&0x80);
}
int TcDisc_Capture(const TcDiscBinding *b,TcDisc *out) {
    TcDisc s;unsigned i;
    if(!out || !binding(b))return 0;
    memset(&s,0,sizeof(s));s.actor=b->actor;s.kind=b->kind;s.resource=b->resource;
    s.task[0]=(b->task[0]&3)|((uint32_t)b->task[1]<<8);
    for(i=1;i<8;i++)s.task[i]=get32(b->task+i*4);
    for(i=0;i<20;i++)s.arg[i]=get32(b->work+0x40+i*4);
    for(i=0;i<16;i++)s.attack[i]=get32(b->work+0x90+i*4);
    s.attack[16]=b->work[0xd0]|((uint32_t)b->work[0xd1]<<8);
    for(i=0;i<32;i++)s.dynamic[i]=get32(b->work+0x440+i*4);
    if(!valid(&s))return 0;
    *out=s;return 1;
}
int TcDisc_Apply(const TcDisc *s,const TcDiscBinding *b) {
    unsigned i;
    if(!valid(s) || !binding(b) || s->actor!=b->actor || s->kind!=b->kind || s->resource!=b->resource)return 0;
    b->task[0]=(b->task[0]&~3u)|(s->task[0]&3);b->task[1]=(unsigned char)(s->task[0]>>8);
    for(i=1;i<8;i++)put32(b->task+i*4,s->task[i]);
    for(i=0;i<20;i++)put32(b->work+0x40+i*4,s->arg[i]);
    for(i=0;i<16;i++)put32(b->work+0x90+i*4,s->attack[i]);
    b->work[0xd0]=(unsigned char)s->attack[16];b->work[0xd1]=(unsigned char)(s->attack[16]>>8);
    for(i=0;i<32;i++)put32(b->work+0x440+i*4,s->dynamic[i]);
    return 1;
}
int TcDisc_Encode(const TcDisc *s,unsigned char *out,size_t bytes) {
    unsigned i;size_t at=32;
    if(!out || bytes!=TC_DISC_PACKET_BYTES || !valid(s))return 0;
    memcpy(out,magic,8);put32(out+8,TC_DISC_PACKET_BYTES);put32(out+12,0);
    put32(out+16,s->actor);put32(out+20,s->kind);put32(out+24,s->resource);put32(out+28,0);
    for(i=0;i<8;i++,at+=4)put32(out+at,s->task[i]);
    for(i=0;i<20;i++,at+=4)put32(out+at,s->arg[i]);
    for(i=0;i<17;i++,at+=4)put32(out+at,s->attack[i]);
    for(i=0;i<32;i++,at+=4)put32(out+at,s->dynamic[i]);
    return 1;
}
int TcDisc_Decode(const unsigned char *data,size_t bytes,TcDisc *out) {
    TcDisc s;unsigned i;size_t at=32;
    if(!data || !out || bytes!=TC_DISC_PACKET_BYTES || memcmp(data,magic,8) || get32(data+8)!=bytes || get32(data+12) || get32(data+28))return 0;
    memset(&s,0,sizeof(s));s.actor=get32(data+16);s.kind=get32(data+20);s.resource=get32(data+24);
    for(i=0;i<8;i++,at+=4)s.task[i]=get32(data+at);
    for(i=0;i<20;i++,at+=4)s.arg[i]=get32(data+at);
    for(i=0;i<17;i++,at+=4)s.attack[i]=get32(data+at);
    for(i=0;i<32;i++,at+=4)s.dynamic[i]=get32(data+at);
    if(!valid(&s))return 0;
    *out=s;return 1;
}
