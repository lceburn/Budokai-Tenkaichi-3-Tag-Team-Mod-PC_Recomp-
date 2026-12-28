#include "../../include/tag_checkpoint_emitter.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Port_CheckpointEmitterEnabled(void){return getenv("BT3_CHECKPOINT_EMITTER_RUNTIME_TEST")!=NULL;}
int Port_CheckpointEmitterCodec(unsigned source,unsigned target,unsigned bytes){
    TcEmitter s,decoded;unsigned char packet[TC_EMITTER_PACKET_BYTES];
    if(!Port_CheckpointEmitterEnabled() || !source || !target || bytes!=sizeof(s))return 0;
    memcpy(&s,Port_Ptr(source),sizeof(s));if(!TcEmitter_Encode(&s,packet,sizeof(packet)) || !TcEmitter_Decode(packet,sizeof(packet),&decoded))return 0;
    memcpy(Port_Ptr(target),&decoded,sizeof(decoded));return 1;
}
void Port_CheckpointEmitterReport(unsigned ok,unsigned actor,unsigned part){fprintf(stderr,"checkpoint emitter runtime: %s actor=%u part=%u; prepared local round trip only, original native bytes restored\n",ok?"PASS":"FAIL",actor,part);}
