#include "../../include/tag_checkpoint_battle_audit.h"
/* Trusted local reconstruction fixture; never room transport/admission. */
#include "../../include/tag_checkpoint_disc_set.h"
#include "../../include/tag_checkpoint_task_pool.h"
#include "../../include/tag_checkpoint_rng.h"
#include "../port_addr.h"
#include "../net_diag.h"
#include "tag_checkpoint_input.h"
#include "../../include/tag_checkpoint_continuation.h"
#include "../../include/tag_checkpoint_clock_anchor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {STEPS=9,BASE=32+TC_DQ_PACKET_MAX,EXTRA=TC_TP_PACKET_MAX+TC_RNG_BYTES,MAX_RECORD=TC_DS_PACKET_MAX+EXTRA};
static unsigned char trace[STEPS][MAX_RECORD];static unsigned count,next;static int importing;
extern unsigned long long TagNet_BuildIdentity(void);
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static int enabled(void){return getenv("BT3_CHECKPOINT_DISC_BUILD_TEST")!=NULL;}
int Port_CheckpointDiscBuildPreroll(void) {
    const char *s=getenv("BT3_CHECKPOINT_DISC_BUILD_PREROLL");return enabled() && s?atoi(s):0;
}
/* Keeps archive-relative ticks unchanged while the real battle runs longer.
   This directed history fixture is not a live join or general checkpoint clock. */
int Port_CheckpointHistoryFrames(void){
 const char *p=getenv("BT3_CHECKPOINT_HISTORY_FRAMES");long n=p?strtol(p,NULL,10):0;
 return enabled() && !getenv("BT3_CHECKPOINT_DIRECT_PRODUCER_TEST") && n>=0 && n<=3600?(int)n:0;
}
extern unsigned Port_CheckpointSourceTick(void);
static unsigned laterOffset,wholeAnchor=31;
unsigned Port_CheckpointWholeAnchor(void){return wholeAnchor;}
extern int Port_CheckpointReceiverResourcesEnabled(void);
/* Private producer probe: retain the engine's real spawn pose and action.
   Importers and observers cannot opt into this source-only bypass. */
int Port_CheckpointDirectBattleEnabled(void){return enabled() && getenv("BT3_CHECKPOINT_BOUNDARY_ONLY") && getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") && getenv("BT3_CHECKPOINT_WIRE_CLOCK_TEST") && getenv("BT3_CHECKPOINT_DIRECT_PRODUCER_TEST");}
int Port_CheckpointDirectProducerEnabled(void){return Port_CheckpointDirectBattleEnabled() && !getenv("BT3_CHECKPOINT_OBSERVER") && !getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN") && !getenv("BT3_CHECKPOINT_DISC_BUILD_IN");}
int Port_CheckpointNaturalProducerEnabled(void){return enabled() && getenv("BT3_CHECKPOINT_BOUNDARY_ONLY") && getenv("BT3_CHECKPOINT_NATURAL_PRODUCER_TEST") && !getenv("BT3_CHECKPOINT_DISC_BUILD_IN") && !getenv("BT3_CHECKPOINT_OBSERVER") && !getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN");}
void Port_CheckpointNaturalProducerReport(unsigned actors,unsigned different){fprintf(stderr,"checkpoint natural producer: SPAWN actors=%u differs_from_fixture=%u placement_calls=0 action_requests=0; native starting poses retained\n",actors,different);}
int Port_CheckpointMinimalSceneEnabled(void){return getenv("BT3_CHECKPOINT_MINIMAL_SCENE_TEST") && Port_CheckpointReceiverResourcesEnabled();}
int Port_CheckpointWholeAnchorSet(unsigned anchor){unsigned offset;int minimal=Port_CheckpointMinimalSceneEnabled();if(!(minimal?TcClockAnchor_ReadyOffset(31,anchor,&offset):getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?TcClockAnchor_StreamOffset(31,anchor,&offset):TcClockAnchor_Offset(31,anchor,&offset)) || (anchor!=31 && !getenv("BT3_CHECKPOINT_MID_REAPPLY_TEST") && !minimal))return 0;wholeAnchor=anchor;return 1;}
void Port_CheckpointMinimalSceneReport(unsigned tick,unsigned used,unsigned active,unsigned changed,unsigned objects,unsigned unchanged){fprintf(stderr,"checkpoint minimal scene: READY tick=%u rigid_used=%u rigid_active=%u changed_objects=%u objects=%u rng_unchanged=%u; no scripted pose, damage, debris or shot preparation\n",tick,used,active,changed,objects,unchanged);}

#include "../../include/tag_checkpoint_undo.h"
extern int TagNet_CheckpointBindingRemember(void);
extern void TagNet_CheckpointBindingAbort(void);
int Port_CheckpointBindingRemember(void){return (!TcUndo_Active() || TcUndo_Remember(&laterOffset,sizeof(laterOffset))) && TagNet_CheckpointBindingRemember();}
void Port_CheckpointBindingAbort(void){TagNet_CheckpointBindingAbort();}
int Port_CheckpointLaterCommit(void){unsigned tick=Port_CheckpointSourceTick();if(!enabled() || !getenv("BT3_CHECKPOINT_LATER_RESTORE") || tick<31 || tick>(getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")?UINT32_MAX-4096:getenv("BT3_CHECKPOINT_LONG_RECOVERY_TEST")?1200:900))return 0;laterOffset=tick-(getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN")?wholeAnchor:30);fprintf(stderr,"checkpoint later restore: APPLIED source_tick=%u local_anchor=%u; source clock bound after complete restore\n",tick,getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN")?wholeAnchor:30);return 1;}
int Port_CheckpointHistoryTick(unsigned tick){
 unsigned wait=Port_CheckpointHistoryFrames(),offset=laterOffset;if(tick<=wait)return 0;
 if(getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN")){extern unsigned TagCheckpointWholeClock(void);unsigned at=TagCheckpointWholeClock();offset=at;}
 if(tick==wait+1)fprintf(stderr,"checkpoint history: battleTick=%u boundaryBattleTick=%u logicalTick=1\n",tick,wait+30);
 return tick-wait+offset;
}
void Port_CheckpointDiscBuildView(void) {
    const char *s=getenv("BT3_CHECKPOINT_DISC_BUILD_VIEW");int mode=s?atoi(s):0;
    extern void PortSpectator_SetMode(int);extern int PortSpectator_Mode(void);
    if(!enabled() || !s || mode<0 || mode>3)return;
    PortSpectator_SetMode(mode);
    fprintf(stderr,"checkpoint camera: selected mode=%d\n",PortSpectator_Mode());
}
int Port_CheckpointDiscBuildFaultEnabled(void){return enabled() && getenv("BT3_CHECKPOINT_DISC_BUILD_FAILURE_TEST")!=NULL;}
void Port_CheckpointDiscBuildRollbackReport(unsigned count,unsigned after) {
    fprintf(stderr,"checkpoint disc build rollback: PASS; shots=%u constructed_before_failure=%u task/work/list/queue/RNG/output preserved\n",count,after);
}
static unsigned setBytes(void){return BASE+count*TC_DISC_PACKET_BYTES;}
static unsigned recordBytes(void){return setBytes()+EXTRA;}
static int context(const TcDiscSet *s,const TcTaskPool *p) {
    unsigned i;if(s->count!=count || p->count!=150 || p->active!=count)return 0;
    for(i=0;i<count;i++)if(p->order[i]>=count || s->shot[i].actor>=4 || s->shot[i].resource!=(s->shot[i].kind==3?0x23bu:0x239u))return 0;
    return 1;
}
int Port_CheckpointDiscBuildBegin(void) {
    unsigned char header[32];const char *input,*setting;unsigned long long identity;unsigned i,bytes;TcCheckpointInput f;TcDiscSet s;TcTaskPool p;TcRng r;
    importing=0;next=0;count=0;memset(trace,0,sizeof(trace));
    if(!enabled())return -1;
    input=getenv("BT3_CHECKPOINT_DISC_BUILD_IN");
    if(!input) {
        setting=getenv("BT3_CHECKPOINT_DISC_BUILD_COUNT");count=setting?(unsigned)strtoul(setting,NULL,10):7;
        return count<=12?0:-1;
    }
    if(getenv("BT3_CHECKPOINT_DISC_BUILD_OUT"))return -1;
    if(!TcInput_Open(&f,input,1))return -1;
    if(TcInput_Read(header,sizeof(header),&f)!=sizeof(header)){TcInput_Close(&f);return -1;}
    identity=TagNet_BuildIdentity();count=get32(header+12);
    if(count>150 || memcmp(header,"TCDB0001",8) || get32(header+8)!=32+STEPS*recordBytes() ||
       get32(header+16)!=(uint32_t)identity || get32(header+20)!=(uint32_t)(identity>>32) ||
       get32(header+24)!=recordBytes() || get32(header+28)!=STEPS){TcInput_Close(&f);return -1;}
    bytes=recordBytes();
    for(i=0;i<STEPS;i++) {
        if(TcInput_Read(trace[i],bytes,&f)!=bytes || !TcDiscSet_Decode(trace[i],setBytes(),&s) ||
           !TcTaskPool_Decode(trace[i]+setBytes(),TC_TP_PACKET_MAX,&p) || !context(&s,&p) ||
           !TcRng_Decode(trace[i]+setBytes()+TC_TP_PACKET_MAX,TC_RNG_BYTES,&r)){TcInput_Close(&f);return -1;}
    }
    i=TcInput_Getc(&f)==EOF;TcInput_Close(&f);if(!i)return -1;
    importing=1;return 1;
}
unsigned Port_CheckpointDiscBuildCount(void){return count;}
int Port_CheckpointDiscBuildInitial(unsigned state,unsigned stateBytes,unsigned pool,unsigned poolBytes,unsigned rng) {
    TcDiscSet s;TcTaskPool p;
    if(!enabled() || !importing || !state || stateBytes!=sizeof(s) || !pool || poolBytes!=sizeof(p) || !rng ||
       !TcDiscSet_Decode(trace[0],setBytes(),&s) || !TcTaskPool_Decode(trace[0]+setBytes(),TC_TP_PACKET_MAX,&p))return 0;
    memcpy(Port_Ptr(state),&s,sizeof(s));memcpy(Port_Ptr(pool),&p,sizeof(p));
    memcpy(Port_Ptr(rng),trace[0]+setBytes()+TC_TP_PACKET_MAX,TC_RNG_BYTES);return 1;
}
int Port_CheckpointDiscBuildStep(unsigned index,unsigned map,unsigned queue,unsigned pool,unsigned rng) {
    TcDiscSet s;TcDiscBinding binding[150];TcTaskPool p;TcRng r;unsigned char raw[MAX_RECORD];unsigned i,task,work;size_t bytes;
    if(!enabled() || index>=STEPS || index>next || !map || !queue || !pool || !rng)return 0;
    for(i=0;i<count;i++) {
        task=get32((unsigned char *)Port_Ptr(map)+i*4);if(!task)return 0;
        binding[i].task=Port_Ptr(task);work=get32(binding[i].task+0x38);if(!work)return 0;
        binding[i].work=Port_Ptr(work);binding[i].actor=binding[i].work[0x86];binding[i].kind=binding[i].work[0x87];
        binding[i].resource=binding[i].kind==3?0x23b:0x239;binding[i].taskBytes=0x40;binding[i].workBytes=0x4c0;
    }
    memcpy(&p,Port_Ptr(pool),sizeof(p));
    if(!TcDiscSet_Capture(count?binding:NULL,count,Port_Ptr(queue),&s) || !context(&s,&p) ||
       !TcDiscSet_Encode(&s,raw,setBytes(),&bytes) || bytes!=setBytes() ||
       !TcTaskPool_Encode(&p,raw+setBytes(),TC_TP_PACKET_MAX,&bytes) || bytes!=TC_TP_PACKET_MAX ||
       !TcRng_Decode(Port_Ptr(rng),TC_RNG_BYTES,&r))return 0;
    memcpy(raw+setBytes()+TC_TP_PACKET_MAX,Port_Ptr(rng),TC_RNG_BYTES);
    if(index==2 && !getenv("BT3_CHECKPOINT_RNG_LATE_TRACE")){
        const char *path=getenv("BT3_CHECKPOINT_DISC_RNG_TRACE");char localPath[4096];
        if(path && (snprintf(localPath,sizeof(localPath),"%s",path)>=(int)sizeof(localPath) || !ND_CheckpointDump(localPath)))return 0;
    }
    if(importing && (!Port_CheckpointBoundaryOnly() || index==0) && memcmp(raw,trace[index],recordBytes())) {
        for(i=0;i<recordBytes();i++)if(raw[i]!=trace[index][i])break;
        fprintf(stderr,"checkpoint disc build: FAIL step=%u differing byte=%u\n",index,i);
        {const char *path=getenv("BT3_CHECKPOINT_DISC_RNG_TRACE");if(path)ND_CheckpointDump(path);}
        return 0;
    }
    if(!importing){memcpy(trace[index],raw,recordBytes());if(index==0 && !TcLiveCapture_Store(1,raw,recordBytes()))return 0;}
    next=index+1;return 1;
}
int Port_CheckpointDiscBuildFinish(void) {
    const char *output;FILE *f;unsigned char header[32];unsigned i;int ok;unsigned long long identity;
    if(!enabled() || next!=STEPS)return 0;
    if(!importing) {
        output=getenv("BT3_CHECKPOINT_DISC_BUILD_OUT");if(!output)return 0;
        memset(header,0,sizeof(header));memcpy(header,"TCDB0001",8);identity=TagNet_BuildIdentity();
        put32(header+8,32+STEPS*recordBytes());put32(header+12,count);put32(header+16,(uint32_t)identity);put32(header+20,(uint32_t)(identity>>32));put32(header+24,recordBytes());put32(header+28,STEPS);
        f=fopen(output,"wb");if(!f)return 0;ok=fwrite(header,1,sizeof(header),f)==sizeof(header);
        for(i=0;i<STEPS && ok;i++)ok=fwrite(trace[i],1,recordBytes(),f)==recordBytes();
        if(fclose(f))ok=0;
        if(!ok)return 0;
    }
    fprintf(stderr,"checkpoint disc build: %s PASS; shots=%u snapshots=9 descriptors, queue, pool and RNG locally valid\n",importing?(Port_CheckpointBoundaryOnly()?"IMPORT OBSERVED":"IMPORT"):"EXPORT",count);return 1;
}
void Port_CheckpointDiscBuildReport(unsigned ok,unsigned tick,unsigned stage) {
    fprintf(stderr,"checkpoint disc build %s: %s; shots=%u tick=%u stage=%u\n",tick>=120?"cleanup":"fixture",ok?"PASS":"FAIL",count,tick,stage);
}

static int discPayload(unsigned tick,unsigned active,unsigned map,unsigned queue,unsigned pool,unsigned owners,int inspect){
 TcDiscSet s;TcDiscBinding b[150];TcTaskPool p;unsigned char raw[TC_DS_PACKET_MAX+TC_TP_PACKET_MAX+32];unsigned i,task,work;size_t setBytes,poolBytes,n;
 if(!owners || owners>15 || active>150 || !map || !queue || !pool)return 0;
 for(i=0;i<active;i++){task=get32((unsigned char *)Port_Ptr(map)+i*4);if(!task)return 0;b[i].task=Port_Ptr(task);work=get32(b[i].task+0x38);if(!work)return 0;b[i].work=Port_Ptr(work);b[i].actor=b[i].work[0x86];if(b[i].actor>=owners)return 0; b[i].kind=b[i].work[0x87];b[i].resource=b[i].kind==3?0x23b:0x239;b[i].taskBytes=0x40;b[i].workBytes=0x4c0;}
 memcpy(&p,Port_Ptr(pool),sizeof(p));if(p.count!=150 || p.active!=active || !TcTaskPool_IndexByTraversal(&p) || !TcDiscSet_Capture(active?b:NULL,active,Port_Ptr(queue),&s) || !TcDiscSet_Encode(&s,raw+32,TC_DS_PACKET_MAX,&setBytes) || !TcTaskPool_Encode(&p,raw+32+setBytes,TC_TP_PACKET_MAX,&poolBytes))return 0;
 if(inspect)return TcDiscSet_Decode(raw+32,setBytes,&s) &&
     TcTaskPool_Decode(raw+32+setBytes,poolBytes,&p) && p.active==s.count &&
     TcBattleAudit_Record(0,raw+32,setBytes+poolBytes);
 n=32+setBytes+poolBytes;memset(raw,0,32);memcpy(raw,"TCTDISC1",8);put32(raw+8,n);put32(raw+12,active);put32(raw+16,setBytes);put32(raw+20,poolBytes);return TcContinuation_Record(6,tick,raw,n);
}

int Port_CheckpointDiscsContinuation(unsigned tick,unsigned active,unsigned map,unsigned queue,unsigned pool){
 return discPayload(tick,active,map,queue,pool,TC_DQ_OWNERS,0);
}
int Port_CheckpointDiscsInspect(unsigned active,unsigned map,unsigned queue,unsigned pool,unsigned owners){
 return discPayload(0,active,map,queue,pool,owners,1);
}
