#include "../../include/tag_checkpoint_disc_queue.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Port_CheckpointDiscQueueEnabled(void){return getenv("BT3_CHECKPOINT_DISC_QUEUE_TEST")!=NULL;}
int Port_CheckpointDiscQueueCodec(unsigned source,unsigned target,unsigned size) {
    TcDiscQueue saved,decoded;unsigned char packet[TC_DQ_PACKET_MAX];size_t bytes;
    if(!Port_CheckpointDiscQueueEnabled() || !source || !target || size!=sizeof(TcDiscQueue))return 0;
    memcpy(&saved,Port_Ptr(source),sizeof(saved));
    if(!TcDiscQueue_Encode(&saved,packet,sizeof(packet),&bytes) || !TcDiscQueue_Decode(packet,bytes,&decoded))return 0;
    memcpy(Port_Ptr(target),&decoded,sizeof(decoded));return 1;
}
void Port_CheckpointDiscQueueReport(unsigned ok,unsigned queued) {
    if(Port_CheckpointDiscQueueEnabled())fprintf(stderr,"checkpoint disc queue: %s; queued=%u links rebuilt from local task IDs\n",ok?"PASS":"FAIL",queued);
}
void Port_CheckpointDiscQueueFixtureReport(unsigned ok,unsigned created) {
    if(Port_CheckpointDiscQueueEnabled())fprintf(stderr,"checkpoint disc fixture: %s; created=%u native held projectiles, queue round trip only\n",ok?"PASS":"FAIL",created);
}
