#include "../include/tag_checkpoint_action.h"
#include "battle/btl_char_action.h"
#include "battle/btl_act_c.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
_Static_assert(offsetof(BtlActCChr,unkDD0)==0xdd0 && offsetof(BtlActCChr,unkDE0)==0xde0 && offsetof(BtlActCChr,unkDE8)==0xde8 && offsetof(BtlActCChr,unkDEC)==0xdec && offsetof(BtlActCChr,unkDF0)==0xdf0,"ki runtime layout changed");
_Static_assert(offsetof(BtlActChr,pitch)==0x96c,"pitch layout changed");
_Static_assert(offsetof(BtlActChr,work)==0x3d0 && sizeof(((BtlActChr *)0)->work)==80,"scratch layout changed");
_Static_assert(offsetof(BtlActChr,holdAction)==0x970,"hold layout changed");
_Static_assert(offsetof(BtlActChr,attack)==0xcf8,"attack layout changed");
_Static_assert(offsetof(BtlActChr,nextAttack)==0xd1c,"queued attack layout changed");
_Static_assert(offsetof(BtlActChr,attackId)==0xd90,"attack ID layout changed");
_Static_assert(offsetof(BtlActChr,unkD48)==0xd48 && offsetof(BtlActChr,unkD88)==0xd88,"attack counter layout changed");
_Static_assert(offsetof(BtlActChr,unkDE4)==0xde4 && offsetof(BtlActChr,unkE40)==0xe40 && offsetof(BtlActChr,unkE50)==0xe50,"countdown layout changed");
_Static_assert(offsetof(BtlActChr,unkFE0)==0xfe0 && offsetof(BtlActChr,unkFE4)==0xfe4 && offsetof(BtlActChr,unkFE8)==0xfe8,"recovery layout changed");
_Static_assert(offsetof(BtlActChr,unkFF0)==0xff0 && offsetof(BtlActChr,unkFF8)==0xff8 && offsetof(BtlActChr,unkFFC)==0xffc,"timer layout changed");
_Static_assert(offsetof(BtlActChr,secTimer)==0x132c,"second timer layout changed");
_Static_assert(sizeof(BtlActAttack)==0x24,"attack size changed");
_Static_assert(offsetof(BtlActAttack,padD)==13,"attack padding changed");
_Static_assert(offsetof(BtlActAttack,unk10)==16,"attack float layout changed");
static unsigned char src[TC_ACTION_NATIVE_BYTES],dst[TC_ACTION_NATIVE_BYTES],expected[TC_ACTION_NATIVE_BYTES];
static const unsigned ki[TC_ACTION_KI_WORDS]={0xdd0,0xdd4,0xdd8,0xddc,0xde0,0xde8,0xdec,0xdf0};
static const unsigned timers[TC_ACTION_TIMER_WORDS]={0xd48,0xd88,0xde4,0xe40,0xe50,0xfe0,0xfe4,0xfe8,0xff0,0xff8,0xffc,0x132c};
static void put32(unsigned char *p,uint32_t n){memcpy(p,&n,4);}
static void mutate(unsigned char *p) {
    unsigned a;for(a=0;a<TC_ACTION_KI_WORDS;a++)memset(p+ki[a],0,4);memset(p+0x3d0,0,80);memset(p+0x96c,0,8);memset(p+0xd90,0,4);
    for(a=0;a<TC_ACTION_TIMER_WORDS;a++)memset(p+timers[a],0,4);
    for(a=0;a<2;a++){memset(p+0xcf8+a*36,0,13);memset(p+0xd08+a*36,0,20);}
}
int main(int argc,char **argv) {
    TcActionBinding b={1,3,0,0,src,sizeof(src)},target;TcAction saved,decoded,before,bad;
    unsigned char packet[TC_ACTION_PACKET_BYTES],again[TC_ACTION_PACKET_BYTES];unsigned a,w,i;
    if(argc==2) {
        FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(src,1,sizeof(src),f)==sizeof(src));assert(fgetc(f)==EOF);fclose(f);
    }else {
        assert(argc==1);memset(src,0x11,sizeof(src));put32(src+0x948,0x70);
        memset(src+0x3d0,0,80);
        for(w=0;w<5;w++)put32(src+0x3d0+w*4,100+w);
        put32(src+0x3d0+6*4,0x3f800000);
        for(w=12;w<20;w++)put32(src+0x3d0+w*4,0x40000000+w);
        for(w=0;w<TC_ACTION_TIMER_WORDS;w++)put32(src+timers[w],w==TC_ACTION_TIMER_WORDS-1?29:100+w);
        for(w=0;w<TC_ACTION_KI_WORDS;w++)put32(src+ki[w],w<4?0x3f000000:w==4?37:w==5?1:w==6?0x3f400000:17);
        put32(src+0x96c,0x3f000000);put32(src+0x970,1);put32(src+0xd90,0x70);
        for(a=0;a<2;a++)for(w=0;w<4;w++)put32(src+0xd08+a*36+w*4,0x3f800000+a*100+w);
    }
    assert(TcAction_Capture(&b,&saved));assert(TcAction_Encode(&saved,packet,sizeof(packet)));
    assert(TcAction_Decode(packet,sizeof(packet),&decoded));assert(!memcmp(&saved,&decoded,sizeof(saved)));
    memcpy(dst,src,sizeof(dst));mutate(dst);
    /* Receiver-local links, visual camera and attack padding stay local. */
    memset(dst+0x15e8,0xa5,12);memset(dst+0x4a8,0xa5,4);
    for(a=0;a<2;a++)memset(dst+0xd05+a*36,0xa5,3);
    memcpy(expected,src,sizeof(expected));
    memcpy(expected+0x15e8,dst+0x15e8,12);memcpy(expected+0x4a8,dst+0x4a8,4);
    for(a=0;a<2;a++)memcpy(expected+0xd05+a*36,dst+0xd05+a*36,3);
    target=b;target.fighter=dst;assert(TcAction_Apply(&decoded,&target));assert(!memcmp(dst,expected,sizeof(dst)));
    assert(TcAction_Capture(&target,&decoded));assert(TcAction_Encode(&decoded,again,sizeof(again)));
    assert(!memcmp(packet,again,sizeof(packet))); /* padding excluded from canonical packet */
    before=decoded;
    for(i=0;i<sizeof(packet);i++){assert(!TcAction_Decode(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));}
    target.chara++;assert(!TcAction_Apply(&saved,&target));target=b;target.fighter=dst;
    bad=saved;bad.current=(bad.current+1)%BTLACT_COUNT;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.attack[1][7]=0x7fc00000;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.attack[1][3]=256;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.scratch[13]=0x7f800000;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.timer[TC_ACTION_TIMER_WORDS-1]=30;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.ki[0]=0x7fc00000;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.ki[5]=2;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.ki[6]=0x7f800000;assert(!TcAction_Apply(&bad,&target));
    bad=saved;bad.ki[7]=169;assert(!TcAction_Apply(&bad,&target));
    assert(!memcmp(dst,expected,sizeof(dst)));
    before=decoded;put32(src+0x3d0+11*4,1);
    assert(!TcAction_Capture(&b,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));
    put32(src+0x3d0+11*4,0);
    memcpy(again,packet,sizeof(packet));put32(again+48+72+4*TC_ACTION_SCRATCH_WORDS+4*(TC_ACTION_TIMER_WORDS-1),30);
    assert(!TcAction_Decode(again,sizeof(again),&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));
    packet[119]=0xff; /* numeric counter accepts arbitrary bits */
    assert(TcAction_Decode(packet,sizeof(packet),&decoded));
    packet[12]=1;before=decoded;assert(!TcAction_Decode(packet,sizeof(packet),&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));
    puts("PASS attack-runtime component: attack parameters, numeric scratch and timers at different addresses, reserved scratch/invalid timer rejection, local fields preserved, failures atomic");
    return 0;
}
