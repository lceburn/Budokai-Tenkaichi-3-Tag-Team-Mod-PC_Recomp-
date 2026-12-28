/* Local diagnostic only: restore numeric poses before the next simulation
   step. Pool links, visibility flags and node tables never cross the wire. */
#include "../../include/tag_checkpoint_pose.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static TcPose saved,decoded;
static unsigned char packet[TC_POSE_PACKET_MAX];
static unsigned char original[TC_POSE_NODES][TC_POSE_NATIVE_BYTES];
static uint32_t read32(const unsigned char *p){uint32_t n;memcpy(&n,p,4);return n;}
int Port_CheckpointPoseProbe(unsigned actor,unsigned chara,unsigned costume,unsigned object) {
    TcPoseBinding local;unsigned id,n,count;size_t bytes;int ok=1;
    uint32_t address,last=0;unsigned char *byId[TC_POSE_NODES]={0};
    const unsigned char *obj;
    if(!getenv("BT3_CHECKPOINT_FIGHTER_TEST") || !object)return 0;
    obj=Port_Ptr(object);memset(&local,0,sizeof(local));
    local.actor=actor;local.chara=chara;local.costume=costume;
    /* The partial BObj header only bounds its lookup array by the next known
       field; that range includes other data. Enumerate the real SList, never
       reinterpret every intervening word as a node pointer. */
    count=read32(obj+0xd68);address=read32(obj+0xd60);
    if(!count || count>TC_POSE_NODES)return 0;
    for(n=0;n<count;n++) {
        unsigned char *node;
        if(!address)return 0;
        node=Port_Ptr(address);id=read32(node+8);
        if(id>=TC_POSE_NODES || byId[id] || read32(obj+0xd6c+id*4)!=address)return 0;
        byId[id]=node;last=address;address=read32(node);
    }
    if(address || last!=read32(obj+0xd64))return 0;
    for(id=0;id<TC_POSE_NODES;id++) {
        if(byId[id]) {
            TcPoseLocalNode *node=&local.node[local.count++];
            node->id=id;node->data=byId[id];node->bytes=TC_POSE_NATIVE_BYTES;
        }
    }
    if(!TcPose_Capture(&local,&saved) || !TcPose_Encode(&saved,packet,sizeof(packet),&bytes) ||
       !TcPose_Decode(packet,bytes,&decoded)) {
        fprintf(stderr,"checkpoint poses: actor=%u capture/codec rejected\n",actor);return 0;
    }
    for(n=0;n<local.count;n++) {
        memcpy(original[n],local.node[n].data,TC_POSE_NATIVE_BYTES);
        memset(local.node[n].data+0x10,0,TC_POSE_NATIVE_BYTES-0x10);
    }
    if(!TcPose_Apply(&decoded,&local))ok=0;
    for(n=0;n<local.count;n++) {
        if(memcmp(original[n],local.node[n].data,TC_POSE_NATIVE_BYTES))ok=0;
        memcpy(local.node[n].data,original[n],TC_POSE_NATIVE_BYTES);
    }
    fprintf(stderr,"checkpoint poses: actor=%u %s; nodes=%u numeric poses restored with local links/visibility intact\n",actor,ok?"PASS":"FAIL",local.count);
    return ok;
}
