#include "battle/btl_input.h"
#include "../include/tag_checkpoint_fighter.h"
#include "battle/btl_char_mgr.h"
#include "battle/btl_char_move.h"
#include "battle/btl_char_action.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
_Static_assert(offsetof(BtlMgrChr,pose)==0x10,"pose layout changed");
_Static_assert(offsetof(BtlMgrChr,prevPose)==0x100,"previous pose layout changed");
_Static_assert(offsetof(BtlActChr,camYaw)==0x4a0,"gameplay camera yaw layout changed");
_Static_assert(offsetof(BtlActChr,act)==0x948,"action layout changed");
_Static_assert(sizeof(BtlActState)==28,"action queue layout changed");
_Static_assert(offsetof(BtlMgrChr,freeze)==0x1320,"freeze layout changed");
_Static_assert(sizeof(BtlMgrGauge)==TC_FIGHTER_GAUGE_BYTES,"gauge layout changed");
_Static_assert(BTLACT_COUNT==0x13c,"action IDs changed");
_Static_assert(offsetof(BtlInputChr,input.recCount)==0x5fc,"record counters moved");
_Static_assert(offsetof(BtlInputChr,input.stick)==0x75c,"stick history moved");
_Static_assert(offsetof(BtlInputChr,input.cmdCount)+sizeof(BtlInputCounters)==0x8c0,"command counters moved");
_Static_assert(offsetof(BtlInputChr,input.rec.buttons)==0x940,"record buttons moved");
_Static_assert(offsetof(BtlInputChr,input.rec.commands)==0x944,"record commands moved");
static unsigned char fighter[TC_FIGHTER_NATIVE_BYTES],original[TC_FIGHTER_NATIVE_BYTES];
static unsigned char gauge[TC_FIGHTER_GAUGE_BYTES],originalGauge[TC_FIGHTER_GAUGE_BYTES];
static void word(unsigned offset,uint32_t value){memcpy(fighter+offset,&value,4);}
int main(int argc,char **argv) {
    TcFighterBinding b={0,3,0,0,fighter,gauge,sizeof(fighter),sizeof(gauge)},badBinding;
    TcFighterCore saved,decoded,before,bad;
    unsigned char packet[TC_FIGHTER_CORE_BYTES],again[TC_FIGHTER_CORE_BYTES];unsigned i;
    if(argc==2 || argc==3) {
        uint32_t member,chara,costume;FILE *file=fopen(argv[1],"rb");assert(file);
        assert(fread(fighter,1,sizeof(fighter),file)==sizeof(fighter));assert(fgetc(file)==EOF);fclose(file);
        memcpy(&member,fighter+0x994,4);assert(member<5);
        memcpy(&chara,fighter+0x9a4+member*0xa4,4);memcpy(&costume,fighter+0x9a8+member*0xa4,4);
        b.member=member;b.chara=chara;b.costume=costume;memcpy(&b.actor,fighter+8,4);
        memcpy(gauge,fighter+0x9e4+member*0xa4,sizeof(gauge));
    }else {
        assert(argc==1);memset(fighter,0x11,sizeof(fighter));memset(gauge,0x22,sizeof(gauge));
        word(0x978,0x26);word(0x984,0x3e4ccccd);
        for(i=0;i<7;i++)word(0x948+i*4,(i==1 || i>=3)?UINT32_MAX:11);
    }
    memcpy(original,fighter,sizeof(fighter));memcpy(originalGauge,gauge,sizeof(gauge));
    assert(TcFighter_CaptureCore(&b,&saved));
    assert(TcFighter_EncodeCore(&saved,packet,sizeof(packet)));
    if(argc==3) {
        FILE *file=fopen(argv[2],"wb");assert(file);
        assert(fwrite(packet,1,sizeof(packet),file)==sizeof(packet));assert(!fclose(file));
    }
    assert(TcFighter_DecodeCore(packet,sizeof(packet),&decoded));
    assert(!memcmp(&saved,&decoded,sizeof(saved)));
    /* Mutate movement, timing, queue, freeze and gauges, then restore the core.
       Native resource pointers and a visual camera field retain local edits. */
    word(0x10,0);word(0x4a0,0);word(0x948,0);word(0x954,1);word(0x964,999);
    word(0xd7c,0);word(0x1068,999);word(0x1320,999);memset(gauge,0,sizeof(gauge));
    memset(fighter+0x15e8,0xa5,12);memset(original+0x15e8,0xa5,12);
    word(0x4a8,0x3f000000u);memcpy(original+0x4a8,fighter+0x4a8,4);
    word(0x978,UINT32_MAX);word(0x984,0);
    fighter[0x5fc]^=1;fighter[0x73c]^=1;fighter[0x75c]^=1;fighter[0x940]^=1;
    assert(TcFighter_ApplyCore(&decoded,&b));
    assert(!memcmp(original,fighter,sizeof(fighter)));assert(!memcmp(originalGauge,gauge,sizeof(gauge)));
    assert(TcFighter_CaptureCore(&b,&decoded));assert(TcFighter_EncodeCore(&decoded,again,sizeof(again)));
    assert(!memcmp(packet,again,sizeof(packet)));
    before=decoded;
    for(i=0;i<TC_FIGHTER_CORE_BYTES;i++) {
        assert(!TcFighter_DecodeCore(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));
    }
    badBinding=b;badBinding.chara++;
    assert(!TcFighter_ApplyCore(&saved,&badBinding));assert(!memcmp(original,fighter,sizeof(fighter)));
    bad=saved;bad.word[115]=BTLACT_COUNT;
    assert(!TcFighter_ApplyCore(&bad,&b));assert(!memcmp(original,fighter,sizeof(fighter)));
    bad=saved;bad.word[0]=0x7fc00000u;
    assert(!TcFighter_ApplyCore(&bad,&b));assert(!memcmp(original,fighter,sizeof(fighter)));
    bad=saved;bad.word[333]=0x19e;
    assert(!TcFighter_ApplyCore(&bad,&b));assert(!memcmp(original,fighter,sizeof(fighter)));
    bad=saved;bad.word[334]=0x7fc00000u;
    assert(!TcFighter_ApplyCore(&bad,&b));assert(!memcmp(original,fighter,sizeof(fighter)));
    bad=saved;bad.word[242]=0x7fc00000u;
    assert(!TcFighter_ApplyCore(&bad,&b));assert(!memcmp(original,fighter,sizeof(fighter)));
    if(argc==1) {
        /* A fresh receiver must see the release even when its own pad was neutral.
           BtlInput_Update computes released as held & ~nextButtons. */
        static BtlInputChr receiver;
        uint32_t nextButtons=0;
        word(0x73c,BTLB_TRIANGLE);word(0x940,BTLB_TRIANGLE);
        assert(TcFighter_CaptureCore(&b,&saved));
        assert(TcFighter_EncodeCore(&saved,packet,sizeof(packet)));
        assert(TcFighter_DecodeCore(packet,sizeof(packet),&decoded));
        receiver.pad=7;b.fighter=&receiver;b.fighterBytes=sizeof(receiver);
        assert(TcFighter_ApplyCore(&decoded,&b));
        assert((receiver.input.held & ~nextButtons)==BTLB_TRIANGLE);
        assert(receiver.input.rec.buttons==BTLB_TRIANGLE && receiver.pad==7);
    }
    puts("PASS partial fighter-core restore: input history, movement, action queue/timing, gauges, gameplay yaw; local pointers/cut camera preserved; invalid input rejected atomically");
    return 0;
}
