#include "../../include/tag_checkpoint_action.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','A','C','0','0','0','4'};
/* Numeric countdowns/counters updated by btl_char_action.c, not opaque ranges. */
static const unsigned timerLane[TC_ACTION_TIMER_WORDS]={0xd48,0xd88,0xde4,0xe40,0xe50,
    0xfe0,0xfe4,0xfe8,0xff0,0xff8,0xffc,0x132c};
static const unsigned kiLane[TC_ACTION_KI_WORDS]={0xdd0,0xdd4,0xdd8,0xddc,0xde0,0xde8,0xdec,0xdf0};
static const unsigned scratchLane[TC_ACTION_SCRATCH_WORDS]={0,1,2,3,4,6,12,13,14,15,16,17,18,19};
/* btl_act_a/c/d/e/f/h_b use these integer/float/vector aliases; action
   transitions zero all 20 words. Reject any unclassified nonzero lane instead
   of importing opaque data. port/src/bt3_bombardment.c also uses integer [2]. */
static const unsigned scratchReserved[6]={5,7,8,9,10,11};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
static int finite32(uint32_t n){return (n&0x7f800000u)!=0x7f800000u;}
static int identity(uint32_t a,uint32_t c,uint32_t o,uint32_t m){return a<15 && c<65536 && o<16 && m<5;}
static int valid(const TcAction *s) {
    unsigned a,w;
    if(!s || !identity(s->actor,s->chara,s->costume,s->member) || s->current>=0x13c || !finite32(s->pitch))return 0;
    for(a=0;a<2;a++) {
        if(s->attack[a][3]>255)return 0;
        for(w=4;w<8;w++)if(!finite32(s->attack[a][w]))return 0;
    }
    for(w=5;w<TC_ACTION_SCRATCH_WORDS;w++)if(!finite32(s->scratch[w]))return 0;
    if(s->timer[TC_ACTION_TIMER_WORDS-1]>=30)return 0;
    for(w=0;w<4;w++)if(!finite32(s->ki[w]))return 0;
    if(s->ki[5]>1 || !finite32(s->ki[6]) || (s->ki[7]>=169 && s->ki[7]!=UINT32_MAX))return 0;
    return 1;
}
static int binding(const TcActionBinding *b) {
    return b && identity(b->actor,b->chara,b->costume,b->member) && b->fighter && b->bytes>=TC_ACTION_NATIVE_BYTES;
}
int TcAction_Capture(const TcActionBinding *b,TcAction *out) {
    TcAction s;unsigned a,w;
    if(!out || !binding(b))return 0;
    memset(&s,0,sizeof(s));s.actor=b->actor;s.chara=b->chara;s.costume=b->costume;s.member=b->member;
    s.current=get32(b->fighter+0x948);s.pitch=get32(b->fighter+0x96c);
    s.hold=get32(b->fighter+0x970);s.attackId=get32(b->fighter+0xd90);
    for(w=0;w<6;w++)if(get32(b->fighter+0x3d0+scratchReserved[w]*4))return 0;
    for(w=0;w<TC_ACTION_SCRATCH_WORDS;w++)s.scratch[w]=get32(b->fighter+0x3d0+scratchLane[w]*4);
    for(w=0;w<TC_ACTION_TIMER_WORDS;w++)s.timer[w]=get32(b->fighter+timerLane[w]);
    for(w=0;w<TC_ACTION_KI_WORDS;w++)s.ki[w]=get32(b->fighter+kiLane[w]);
    for(a=0;a<2;a++) {
        const unsigned char *p=b->fighter+0xcf8+a*0x24;
        for(w=0;w<3;w++)s.attack[a][w]=get32(p+w*4);
        s.attack[a][3]=p[12];
        for(w=4;w<9;w++)s.attack[a][w]=get32(p+w*4);
    }
    if(!valid(&s))return 0;
    *out=s;return 1;
}
int TcAction_Apply(const TcAction *s,const TcActionBinding *b) {
    unsigned a,w;
    if(!valid(s) || !binding(b) || s->actor!=b->actor || s->chara!=b->chara ||
       s->costume!=b->costume || s->member!=b->member || s->current!=get32(b->fighter+0x948))return 0;
    put32(b->fighter+0x96c,s->pitch);put32(b->fighter+0x970,s->hold);put32(b->fighter+0xd90,s->attackId);
    memset(b->fighter+0x3d0,0,80);
    for(w=0;w<TC_ACTION_SCRATCH_WORDS;w++)put32(b->fighter+0x3d0+scratchLane[w]*4,s->scratch[w]);
    for(w=0;w<TC_ACTION_TIMER_WORDS;w++)put32(b->fighter+timerLane[w],s->timer[w]);
    for(w=0;w<TC_ACTION_KI_WORDS;w++)put32(b->fighter+kiLane[w],s->ki[w]);
    for(a=0;a<2;a++) {
        unsigned char *p=b->fighter+0xcf8+a*0x24;
        for(w=0;w<3;w++)put32(p+w*4,s->attack[a][w]);
        p[12]=(unsigned char)s->attack[a][3];
        for(w=4;w<9;w++)put32(p+w*4,s->attack[a][w]);
    }
    return 1;
}
int TcAction_Encode(const TcAction *s,unsigned char *out,size_t bytes) {
    unsigned a,w;size_t at=48;
    if(!out || bytes!=TC_ACTION_PACKET_BYTES || !valid(s))return 0;
    memcpy(out,magic,8);put32(out+8,TC_ACTION_PACKET_BYTES);put32(out+12,0);
    put32(out+16,s->actor);put32(out+20,s->chara);put32(out+24,s->costume);put32(out+28,s->member);
    put32(out+32,s->current);put32(out+36,s->pitch);put32(out+40,s->hold);put32(out+44,s->attackId);
    for(a=0;a<2;a++)for(w=0;w<9;w++,at+=4)put32(out+at,s->attack[a][w]);
    for(w=0;w<TC_ACTION_SCRATCH_WORDS;w++,at+=4)put32(out+at,s->scratch[w]);
    for(w=0;w<TC_ACTION_TIMER_WORDS;w++,at+=4)put32(out+at,s->timer[w]);
    for(w=0;w<TC_ACTION_KI_WORDS;w++,at+=4)put32(out+at,s->ki[w]);
    return 1;
}
int TcAction_Decode(const unsigned char *data,size_t bytes,TcAction *out) {
    TcAction s;unsigned a,w;size_t at=48;
    if(!data || !out || bytes!=TC_ACTION_PACKET_BYTES || memcmp(data,magic,8) || get32(data+8)!=bytes || get32(data+12))return 0;
    memset(&s,0,sizeof(s));s.actor=get32(data+16);s.chara=get32(data+20);s.costume=get32(data+24);s.member=get32(data+28);
    s.current=get32(data+32);s.pitch=get32(data+36);s.hold=get32(data+40);s.attackId=get32(data+44);
    for(a=0;a<2;a++)for(w=0;w<9;w++,at+=4)s.attack[a][w]=get32(data+at);
    for(w=0;w<TC_ACTION_SCRATCH_WORDS;w++,at+=4)s.scratch[w]=get32(data+at);
    for(w=0;w<TC_ACTION_TIMER_WORDS;w++,at+=4)s.timer[w]=get32(data+at);
    for(w=0;w<TC_ACTION_KI_WORDS;w++,at+=4)s.ki[w]=get32(data+at);
    if(!valid(&s))return 0;
    *out=s;return 1;
}
