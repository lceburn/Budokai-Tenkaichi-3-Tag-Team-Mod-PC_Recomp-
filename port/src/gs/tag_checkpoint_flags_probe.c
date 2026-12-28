/* Local, opt-in component round trip. No simulation during mutation/restore. */
#include "../../include/tag_checkpoint_flags.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Port_CheckpointFlagsProbe(unsigned actor,unsigned chara,unsigned costume,unsigned member,unsigned fighter) {
    TcFlagsBinding b;TcFlags saved,decoded;int ok;
    unsigned char original[TC_FLAGS_NATIVE_BYTES],packet[TC_FLAGS_PACKET_BYTES];
    if(!getenv("BT3_CHECKPOINT_FIGHTER_TEST") || !fighter)return 0;
    b.actor=actor;b.chara=chara;b.costume=costume;b.member=member;b.fighter=Port_Ptr(fighter);b.bytes=sizeof(original);
    if(!TcFlags_Capture(&b,&saved) || !TcFlags_Encode(&saved,packet,sizeof(packet)) || !TcFlags_Decode(packet,sizeof(packet),&decoded)) {
        fprintf(stderr,"checkpoint flags: actor=%u capture/codec rejected\n",actor);return 0;
    }
    memcpy(original,b.fighter,sizeof(original));
    memset(b.fighter+0x1084,0,TC_FLAGS_STATE_BYTES);memset(b.fighter+0x1538,0,8);b.fighter[0x1540]^=1;
    ok=TcFlags_Apply(&decoded,&b) && !memcmp(original,b.fighter,sizeof(original));
    memcpy(b.fighter,original,sizeof(original));
    fprintf(stderr,"checkpoint flags: actor=%u %s; flag histories/stages and frame/clash bits restored before simulation\n",actor,ok?"PASS":"FAIL");
    return ok;
}
