/* Opt-in trusted file fixture. This is not a room checkpoint importer. */
#include "../../include/tag_checkpoint_disc_set.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {GROUP_SHOTS=4,GROUP_STEPS=10,GROUP_PACKET=32+TC_DQ_PACKET_MAX+GROUP_SHOTS*TC_DISC_PACKET_BYTES,
      GROUP_BYTES=32+GROUP_STEPS*GROUP_PACKET};
static unsigned char trace[GROUP_STEPS][GROUP_PACKET];
static unsigned nextStep;
static int importing;
static const unsigned char magic[8]={'T','C','G','T','0','0','0','1'};
extern unsigned long long TagNet_BuildIdentity(void);
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
int Port_CheckpointDiscGroupEnabled(void){return getenv("BT3_CHECKPOINT_DISC_GROUP_TEST")!=NULL;}
static int context(const TcDiscSet *s) {
    unsigned i;static const unsigned owners[4]={0,0,0,1},kinds[4]={0,1,0,0};
    if(s->count!=GROUP_SHOTS)return 0;
    for(i=0;i<GROUP_SHOTS;i++)if(s->shot[i].actor!=owners[i] || s->shot[i].kind!=kinds[i] || s->shot[i].resource!=0x239)return 0;
    return 1;
}
static int bindings(unsigned map,unsigned count,TcDiscBinding *out) {
    unsigned i,task,work;const unsigned char *p;
    if(!map || count!=GROUP_SHOTS)return 0;
    p=Port_Ptr(map);
    for(i=0;i<count;i++) {
        task=get32(p+i*4);if(!task)return 0;
        out[i].task=Port_Ptr(task);work=get32(out[i].task+0x38);if(!work)return 0;
        out[i].work=Port_Ptr(work);out[i].actor=out[i].work[0x86];out[i].kind=out[i].work[0x87];
        out[i].resource=0x239;out[i].taskBytes=TC_DISC_TASK_BYTES;out[i].workBytes=TC_DISC_WORK_BYTES;
    }
    return 1;
}
int Port_CheckpointDiscGroupBegin(void) {
    unsigned char raw[GROUP_BYTES];const char *input,*output;FILE *f;unsigned i;TcDiscSet s;unsigned long long identity;
    nextStep=0;importing=0;memset(trace,0,sizeof(trace));
    if(!Port_CheckpointDiscGroupEnabled())return -1;
    input=getenv("BT3_CHECKPOINT_DISC_GROUP_IN");output=getenv("BT3_CHECKPOINT_DISC_GROUP_OUT");
    if(input && output)return -1;
    if(!input)return 0;
    f=fopen(input,"rb");if(!f)return -1;
    i=fread(raw,1,sizeof(raw),f)==sizeof(raw) && fgetc(f)==EOF;fclose(f);if(!i)return -1;
    identity=TagNet_BuildIdentity();
    if(memcmp(raw,magic,8) || get32(raw+8)!=GROUP_BYTES || get32(raw+12)!=GROUP_STEPS ||
       get32(raw+16)!=(uint32_t)identity || get32(raw+20)!=(uint32_t)(identity>>32) ||
       get32(raw+24)!=GROUP_SHOTS || get32(raw+28)!=GROUP_PACKET)return -1;
    for(i=0;i<GROUP_STEPS;i++)if(!TcDiscSet_Decode(raw+32+i*GROUP_PACKET,GROUP_PACKET,&s) || !context(&s))return -1;
    memcpy(trace,raw+32,sizeof(trace));importing=1;return 1;
}
int Port_CheckpointDiscGroupQueue(unsigned out,unsigned bytes) {
    TcDiscSet s;
    if(!Port_CheckpointDiscGroupEnabled() || !importing || !out || bytes!=sizeof(TcDiscQueue) ||
       !TcDiscSet_Decode(trace[0],GROUP_PACKET,&s))return 0;
    memcpy(Port_Ptr(out),&s.queue,sizeof(s.queue));return 1;
}
int Port_CheckpointDiscGroupApply(unsigned map,unsigned count) {
    TcDiscSet s;TcDiscBinding local[GROUP_SHOTS];
    if(!Port_CheckpointDiscGroupEnabled() || !importing || !bindings(map,count,local) || !TcDiscSet_Decode(trace[0],GROUP_PACKET,&s))return 0;
    if(!TcDiscSet_ApplyShots(&s,local,count))return 0;
    nextStep=0;return 1;
}
int Port_CheckpointDiscGroupStep(unsigned map,unsigned count,unsigned queue,unsigned index) {
    TcDiscSet s;TcDiscBinding local[GROUP_SHOTS];unsigned char packet[GROUP_PACKET];size_t bytes;unsigned i;
    if(!Port_CheckpointDiscGroupEnabled() || !queue || index>=GROUP_STEPS || index>nextStep || !bindings(map,count,local) ||
       !TcDiscSet_Capture(local,count,Port_Ptr(queue),&s) || !context(&s) ||
       !TcDiscSet_Encode(&s,packet,sizeof(packet),&bytes) || bytes!=GROUP_PACKET)return 0;
    if(importing) {
        if(memcmp(packet,trace[index],bytes)) {
            for(i=0;i<bytes;i++)if(packet[i]!=trace[index][i])break;
            fprintf(stderr,"checkpoint disc group: FAIL step=%u differing byte=%u\n",index,i);return 0;
        }
    }else memcpy(trace[index],packet,bytes);
    nextStep=index+1;return 1;
}
int Port_CheckpointDiscGroupFinish(void) {
    unsigned char header[32];const char *output;FILE *f;int ok;unsigned long long identity;
    if(!Port_CheckpointDiscGroupEnabled() || nextStep!=GROUP_STEPS)return 0;
    if(importing){fprintf(stderr,"checkpoint disc group: IMPORT PASS; shots=4 snapshots=10 queue and numeric state match\n");return 1;}
    output=getenv("BT3_CHECKPOINT_DISC_GROUP_OUT");if(!output)return 1;
    memset(header,0,sizeof(header));memcpy(header,magic,8);identity=TagNet_BuildIdentity();
    put32(header+8,GROUP_BYTES);put32(header+12,GROUP_STEPS);put32(header+16,(uint32_t)identity);put32(header+20,(uint32_t)(identity>>32));
    put32(header+24,GROUP_SHOTS);put32(header+28,GROUP_PACKET);
    f=fopen(output,"wb");if(!f)return 0;
    ok=fwrite(header,1,sizeof(header),f)==sizeof(header) && fwrite(trace,1,sizeof(trace),f)==sizeof(trace);if(fclose(f))ok=0;
    fprintf(stderr,"checkpoint disc group: EXPORT %s; shots=4 snapshots=10 queue and numeric state\n",ok?"PASS":"FAIL");return ok;
}
void Port_CheckpointDiscGroupReport(unsigned ok,unsigned phase) {
    if(Port_CheckpointDiscGroupEnabled())fprintf(stderr,"checkpoint disc group %s: %s; four ordinary shots, fixture only\n",phase?"expiry":"release",ok?"PASS":"FAIL");
}
void Port_CheckpointDiscGroupFailure(unsigned tick,unsigned stage) {
    if(Port_CheckpointDiscGroupEnabled())fprintf(stderr,"checkpoint disc group: FAIL tick=%u stage=%u\n",tick,stage);
}
void Port_CheckpointDiscGroupContact(unsigned tick,unsigned shot,unsigned flags) {
    if(Port_CheckpointDiscGroupEnabled())fprintf(stderr,"checkpoint disc group contact: tick=%u shot=%u flags=%x\n",tick,shot,flags);
}
