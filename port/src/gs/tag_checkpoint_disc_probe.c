#include "../../include/tag_checkpoint_disc.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
static int bind(unsigned task,unsigned resource,TcDiscBinding *b) {
    unsigned work;
    if(!task || !resource)return 0;
    b->task=Port_Ptr(task);work=get32(b->task+0x38);if(!work)return 0;
    b->work=Port_Ptr(work);b->actor=b->work[0x86];b->kind=b->work[0x87];b->resource=resource;
    b->taskBytes=TC_DISC_TASK_BYTES;b->workBytes=TC_DISC_WORK_BYTES;return 1;
}
int Port_CheckpointDiscFlightEnabled(void){return getenv("BT3_CHECKPOINT_DISC_FLIGHT_TEST")!=NULL;}
static unsigned frameTest(void){return getenv("BT3_CHECKPOINT_DISC_FRAME_TEST")!=NULL;}
void Port_CheckpointDiscExpiryReport(unsigned ok) {
    if(Port_CheckpointDiscFlightEnabled())fprintf(stderr,"checkpoint disc expiry: %s; age=90 native task freed, owner queue unlinked and work cleared\n",ok?"PASS":"FAIL");
}
void Port_CheckpointDiscFrameReport(unsigned ok,unsigned age,unsigned frames) {
    if(Port_CheckpointDiscFlightEnabled())fprintf(stderr,"checkpoint disc frames: %s; restored_age=%u continued_frames=%u native battle passes, ordinary-shot prototype only\n",ok?"PASS":"FAIL",age,frames);
}
int Port_CheckpointDiscClone(unsigned source,unsigned target,unsigned resource) {
    TcDiscBinding a,b;TcDisc saved,decoded;unsigned char packet[TC_DISC_PACKET_BYTES];
    if(!Port_CheckpointDiscFlightEnabled() || source==target || !bind(source,resource,&a) || !bind(target,resource,&b))return 0;
    return a.work!=b.work && TcDisc_Capture(&a,&saved) && TcDisc_Encode(&saved,packet,sizeof(packet)) &&
        TcDisc_Decode(packet,sizeof(packet),&decoded) && TcDisc_Apply(&decoded,&b);
}
int Port_CheckpointDiscEqual(unsigned source,unsigned target,unsigned resource) {
    TcDiscBinding a,b;TcDisc left,right;unsigned char first[TC_DISC_PACKET_BYTES],second[TC_DISC_PACKET_BYTES];
    if(!Port_CheckpointDiscFlightEnabled() || !bind(source,resource,&a) || !bind(target,resource,&b))return 0;
    return TcDisc_Capture(&a,&left) && TcDisc_Capture(&b,&right) && TcDisc_Encode(&left,first,sizeof(first)) &&
        TcDisc_Encode(&right,second,sizeof(second)) && !memcmp(first,second,sizeof(first));
}
void Port_CheckpointDiscFlightReport(unsigned ok,unsigned restoredAge,unsigned steps) {
    if(Port_CheckpointDiscFlightEnabled())fprintf(stderr,"checkpoint disc flight: %s; restored_age=%u continued_steps=%u distinct native tasks, ordinary-shot prototype only\n",ok?"PASS":"FAIL",restoredAge,steps);
}
/* Trusted local fixture exchange, not room transport or a production importer.
   All nine records are validated before any record can be applied. */
enum {TRACE_COUNT=9,TRACE_BYTES=32+TRACE_COUNT*TC_DISC_PACKET_BYTES};
static const unsigned char traceMagic[8]={'T','C','D','T','0','0','0','1'};
static unsigned char trace[TRACE_COUNT][TC_DISC_PACKET_BYTES];
static unsigned traceNext;
static int traceImport;
extern unsigned long long TagNet_BuildIdentity(void);
int Port_CheckpointDiscTraceBegin(void) {
    const char *input,*output;unsigned char raw[TRACE_BYTES];FILE *f;unsigned i;TcDisc state;
    unsigned long long identity;
    if(!Port_CheckpointDiscFlightEnabled())return -1;
    traceNext=0;traceImport=0;memset(trace,0,sizeof(trace));
    input=getenv("BT3_CHECKPOINT_DISC_TRACE_IN");output=getenv("BT3_CHECKPOINT_DISC_TRACE_OUT");
    if(input && output)return -1;
    if(!input)return 0;
    f=fopen(input,"rb");if(!f)return -1;
    i=fread(raw,1,sizeof(raw),f)==sizeof(raw) && fgetc(f)==EOF;fclose(f);if(!i)return -1;
    identity=TagNet_BuildIdentity();
    if(memcmp(raw,traceMagic,8) || get32(raw+8)!=TRACE_BYTES || get32(raw+12)!=TRACE_COUNT ||
       get32(raw+16)!=(uint32_t)identity || get32(raw+20)!=(uint32_t)(identity>>32) || get32(raw+24)!=0x239 || get32(raw+28)!=frameTest())return -1;
    for(i=0;i<TRACE_COUNT;i++) {
        static const uint32_t ages[TRACE_COUNT]={0x40800000,0x40a00000,0x40c00000,0x40e00000,0x41000000,0x41100000,0x41200000,0x41300000,0x41400000};
        const unsigned char *packet=raw+32+i*TC_DISC_PACKET_BYTES;
        if(!TcDisc_Decode(packet,TC_DISC_PACKET_BYTES,&state) || state.actor!=0 || state.kind!=1 || state.resource!=0x239 || state.dynamic[28]!=ages[i])return -1;
    }
    memcpy(trace,raw+32,sizeof(trace));traceImport=1;return 1;
}
int Port_CheckpointDiscTraceApply(unsigned target,unsigned resource) {
    TcDiscBinding b;TcDisc state;
    if(!Port_CheckpointDiscFlightEnabled() || !traceImport || (traceNext && !frameTest()) || !bind(target,resource,&b))return 0;
    traceNext=0; /* A frame-spanning diagnostic may rewind to its admission tick. */
    return TcDisc_Decode(trace[0],TC_DISC_PACKET_BYTES,&state) && TcDisc_Apply(&state,&b);
}
int Port_CheckpointDiscTraceStep(unsigned task,unsigned index,unsigned resource) {
    TcDiscBinding b;TcDisc state;unsigned char packet[TC_DISC_PACKET_BYTES];unsigned i;
    if(!Port_CheckpointDiscFlightEnabled() || (frameTest()?index>traceNext:index!=traceNext) || index>=TRACE_COUNT || !bind(task,resource,&b) ||
       !TcDisc_Capture(&b,&state) || !TcDisc_Encode(&state,packet,sizeof(packet)))return 0;
    if(traceImport) {
        if(memcmp(trace[index],packet,sizeof(packet))) {
            for(i=0;i<sizeof(packet);i++)if(trace[index][i]!=packet[i])break;
            fprintf(stderr,"checkpoint disc trace: FAIL import step=%u first differing byte=%u\n",index,i);return 0;
        }
    }else memcpy(trace[index],packet,sizeof(packet));
    traceNext=index+1;return 1;
}
int Port_CheckpointDiscTraceFinish(void) {
    const char *output;unsigned char header[32];unsigned long long identity;FILE *f;int ok;
    if(!Port_CheckpointDiscFlightEnabled() || traceNext!=TRACE_COUNT)return 0;
    if(traceImport){fprintf(stderr,"checkpoint disc trace: IMPORT PASS; snapshots=9 from another process fixture\n");return 1;}
    output=getenv("BT3_CHECKPOINT_DISC_TRACE_OUT");if(!output)return 1;
    identity=TagNet_BuildIdentity();memset(header,0,sizeof(header));memcpy(header,traceMagic,8);
    put32(header+8,TRACE_BYTES);put32(header+12,TRACE_COUNT);put32(header+16,(uint32_t)identity);put32(header+20,(uint32_t)(identity>>32));put32(header+24,0x239);put32(header+28,frameTest());
    f=fopen(output,"wb");if(!f)return 0;
    ok=fwrite(header,1,sizeof(header),f)==sizeof(header) && fwrite(trace,1,sizeof(trace),f)==sizeof(trace);
    if(fclose(f))ok=0;
    fprintf(stderr,"checkpoint disc trace: EXPORT %s; snapshots=9 trusted fixture only\n",ok?"PASS":"FAIL");return ok;
}
