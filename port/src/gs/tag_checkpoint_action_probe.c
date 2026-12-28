/* Opt-in in-place component test, never a live checkpoint importer. */
#include "../../include/tag_checkpoint_action.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Port_CheckpointActionProbe(unsigned actor,unsigned chara,unsigned costume,unsigned member,unsigned fighter) {
    TcActionBinding b;TcAction s,decoded;unsigned a;int ok;
    unsigned char original[TC_ACTION_NATIVE_BYTES],packet[TC_ACTION_PACKET_BYTES];
    static const unsigned timers[TC_ACTION_TIMER_WORDS]={0xd48,0xd88,0xde4,0xe40,0xe50,
        0xfe0,0xfe4,0xfe8,0xff0,0xff8,0xffc,0x132c};
    if(!getenv("BT3_CHECKPOINT_FIGHTER_TEST") || !fighter)return 0;
    b.actor=actor;b.chara=chara;b.costume=costume;b.member=member;
    b.fighter=Port_Ptr(fighter);b.bytes=sizeof(original);
    if(!TcAction_Capture(&b,&s) || !TcAction_Encode(&s,packet,sizeof(packet)) || !TcAction_Decode(packet,sizeof(packet),&decoded)) {
        fprintf(stderr,"checkpoint attacks: actor=%u capture/codec rejected\n",actor);return 0;
    }
    memcpy(original,b.fighter,sizeof(original));
    memset(b.fighter+0x3d0,0,80);
    for(a=0;a<TC_ACTION_TIMER_WORDS;a++)memset(b.fighter+timers[a],0,4);
    memset(b.fighter+0x96c,0,8);memset(b.fighter+0xd90,0,4);
    for(a=0;a<2;a++) {
        memset(b.fighter+0xcf8+a*0x24,0,13);
        memset(b.fighter+0xd08+a*0x24,0,20);
    }
    ok=TcAction_Apply(&decoded,&b) && !memcmp(original,b.fighter,sizeof(original));
    memcpy(b.fighter,original,sizeof(original));
    fprintf(stderr,"checkpoint attacks: actor=%u %s; attack parameters, numeric scratch and timers restored before simulation\n",actor,ok?"PASS":"FAIL");
    return ok;
}
