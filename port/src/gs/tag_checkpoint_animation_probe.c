/* Local diagnostic: round-trip and rebind the player into different scratch
   buffers, verify every object byte, and put the original pointers back before
   any simulation step. This does NOT prove continuation from a whole frame. */
#include "../../include/tag_checkpoint_animation.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int PortGame_AnimationCapacity(void);
static TcAnimation stored,decoded;
static unsigned char packet[TC_ANIM_PACKET_MAX],again[TC_ANIM_PACKET_MAX];
static unsigned char localMotion[2][TC_MOTION_MAX];
static uint32_t read32(const unsigned char *p){uint32_t n;memcpy(&n,p,4);return n;}
int Port_CheckpointAnimationProbe(unsigned actor,unsigned chara,unsigned costume,unsigned object) {
    TcAnimBinding source,target;size_t written,rewritten;unsigned layer;int ok=0;
    unsigned char original[TC_ANIM_OBJECT_BYTES],expected[TC_ANIM_OBJECT_BYTES];
    if(!getenv("BT3_CHECKPOINT_FIGHTER_TEST") || !object)return 0;
    memset(&source,0,sizeof(source));source.actor=actor;source.chara=chara;source.costume=costume;
    source.object=Port_Ptr(object);source.objectBytes=sizeof(original);
    for(layer=0;layer<2;layer++) {
        source.address[layer]=read32(source.object+0xb40+layer*0x98);
        if(source.address[layer]) {
            unsigned id;memcpy(&id,source.object+0xb48+layer*0x98,4);id&=65535;
            /* Decoded normal clips have a known work-buffer bound. Embedded
               model clips need separate resource-bound resolution first. */
            if(id>=0x19e){fprintf(stderr,"checkpoint animation: actor=%u unsupported embedded-model clip\n",actor);return 0;}
            source.motion[layer]=Port_Ptr(source.address[layer]);
            source.motionBytes[layer]=(size_t)PortGame_AnimationCapacity();
        }
    }
    if(!TcAnimation_Capture(&source,&stored) || !TcAnimation_Encode(&stored,packet,sizeof(packet),&written) ||
       !TcAnimation_Decode(packet,written,&decoded)) {
        fprintf(stderr,"checkpoint animation: actor=%u capture/codec rejected\n",actor);return 0;
    }
    target=source;
    for(layer=0;layer<2;layer++) {
        target.address[layer]=Port_Addr(localMotion[layer]);target.motion[layer]=localMotion[layer];
        target.motionBytes[layer]=sizeof(localMotion[layer]);
        if(Port_Ptr(target.address[layer])!=target.motion[layer])return 0;
    }
    memcpy(original,source.object,sizeof(original));memcpy(expected,original,sizeof(expected));
    for(layer=0;layer<2;layer++) {
        uint32_t address=decoded.layer[layer].present?target.address[layer]:0;
        memcpy(expected+0xb40+layer*0x98,&address,4);
    }
    memset(source.object+0xb44,0,148);memset(source.object+0xbdc,0,148);
    memset(source.object+0xc70,0,0xb0);
    if(TcAnimation_Apply(&decoded,&target) && !memcmp(expected,source.object,sizeof(expected)) &&
       TcAnimation_Capture(&target,&stored) && TcAnimation_Encode(&stored,again,sizeof(again),&rewritten) &&
       rewritten==written && !memcmp(packet,again,written))ok=1;
    memcpy(source.object,original,sizeof(original));
    fprintf(stderr,"checkpoint animation: actor=%u %s; rebound local layers and restored original pointers before simulation\n",actor,ok?"PASS":"FAIL");
    return ok;
}
