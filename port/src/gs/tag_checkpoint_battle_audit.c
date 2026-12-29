#include "../../include/tag_checkpoint_battle_audit.h"
#include "../../include/tag_checkpoint_battle_plan.h"
#include "../../include/tag_checkpoint_control.h"
#include "../../include/tag_checkpoint_rng.h"
#include "../port_addr.h"
#include "../../include/tag_checkpoint_whole_native.h"
#include "../../include/tag_checkpoint_undo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern unsigned Port_CheckpointEffectFrame(void);
extern unsigned long long TagNet_BuildIdentity(void);
extern int TagNet_CheckpointWholeCaptureReady(void);
static TcBattleStamp stamp;
static TcBattleSlice slices[TC_BP_PARTS];
static unsigned char *owned[TC_BP_PARTS],*imported,rng[TC_RNG_BYTES];
static unsigned leaseFrame,freshSourceTick;static uint64_t freshHash;static int freshPlan;
extern unsigned long long gPortRandNext;extern uint32_t gPortVu0R;
static int wholeExchanged;
void Port_CheckpointWholeRetry(void){if(getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST"))wholeExchanged=0;}
static int active,bad,ready,ownsUndo;static TcBattlePlan validated;
int Port_CheckpointBattlePlanEnabled(void){return getenv("BT3_CHECKPOINT_BATTLE_PLAN_TEST")!=NULL;}
static void clear(void){unsigned i;if(ownsUndo){TcUndo_Rollback();ownsUndo=0;}for(i=0;i<TC_BP_PARTS;i++){free(owned[i]);owned[i]=NULL;}free(imported);imported=NULL;memset(slices,0,sizeof(slices));active=bad=ready=0;leaseFrame=freshSourceTick=0;freshHash=0;freshPlan=0;}
int Port_CheckpointBattlePlanBegin(unsigned stage,unsigned actors,unsigned random){
 TcRng decoded;clear();
 if(!Port_CheckpointBattlePlanEnabled() || !random || !actors || actors>15 || stage>=65536 || !TcRng_Decode(Port_Ptr(random),TC_RNG_BYTES,&decoded))return 0;
 memcpy(rng,Port_Ptr(random),sizeof(rng));
 stamp=(TcBattleStamp){{TagNet_BuildIdentity(),stage,actors,Port_CheckpointEffectFrame()},TC_BP_POST_UPDATE};leaseFrame=stamp.context.tick;active=1;return 1;
}
int TcBattleAudit_Record(unsigned kind,const unsigned char *p,size_t n){
 size_t extra=kind==TC_BP_DISCS?TC_RNG_BYTES:0;unsigned char *q;
 if(!active)return 1;
 if(imported || bad || kind>=TC_BP_PARTS || owned[kind] || !p || !n || n>TC_COMBINED_MAX-extra || Port_CheckpointEffectFrame()!=stamp.context.tick){bad=1;return 0;}
 q=malloc(n+extra);if(!q){bad=1;return 0;}memcpy(q,p,n);if(extra)memcpy(q+n,rng,extra);
 owned[kind]=q;slices[kind]=(TcBattleSlice){{q,n+extra},stamp};return 1;
}
int Port_CheckpointBattlePlanControl(unsigned address,unsigned bytes){
 TcControl *s=address?Port_Ptr(address):NULL;unsigned char p[TC_CONTROL_BYTES];size_t n;TcCombinedContext c=stamp.context;
 if(!active)return 1;c.tick=30;
 return s && bytes==sizeof(*s) && TcControl_Encode(s,&c,p,sizeof(p),&n) && TcBattleAudit_Record(TC_BP_CONTROL,p,n);
}
int Port_CheckpointWholeApplyEnabled(void){return Port_CheckpointBattlePlanEnabled() && getenv("BT3_CHECKPOINT_WHOLE_APPLY_TEST") && getenv("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST");}
int Port_CheckpointBattlePlanFinish(unsigned eligible){
 TcBattlePlan plan;unsigned present=0,i;int ok;TcImpactPool pool;
 if(!active)return 0;
 for(i=0;i<TC_BP_PARTS;i++)if(owned[i])present|=1u<<i;
 ok=eligible && !bad && Port_CheckpointEffectFrame()==stamp.context.tick && TcBattlePlan_Preflight(slices,&stamp,&plan);
 if(ok)ok=TcImpactPool_Decode(plan.effect[2].data,plan.effect[2].bytes,&pool);
 /* A fresh persistent FFA receiver constructs one aura task per fighter.
    Combat may temporarily remove one on the host. A local round trip can
    restore such a frame, but TcAura_Preflight correctly rejects it on a
    new receiver. Leave the last confirmed generation pinned and retry. */
 if(ok && getenv("BT3_PERSISTENT_FFA") && getenv("BT3_CHECKPOINT_WHOLE_OUT")){
  const unsigned char *aura=plan.part[1].data;
  unsigned required=(1u<<stamp.context.actors)-1;
  if(plan.part[1].bytes<64 || memcmp(aura,"TCAU0001",8))ok=0;
  else{
   unsigned tasks=aura[56]|((unsigned)aura[57]<<8);
   if(tasks!=required){
    fprintf(stderr,"FFA capture deferred frame=%u aura_tasks=%x required=%x\n",stamp.context.tick,tasks,required);
    ok=0;
   }
  }
 }
 fprintf(stderr,"checkpoint whole battle preflight: %s frame=%u actors=%u sections=%u impacts=%u; same post-update boundary, no native apply or TCP admission\n",
 ok?"PASS":"UNSUPPORTED",stamp.context.tick,stamp.context.actors,present,ok?pool.count:0);
 /* A receiving observer does not publish snapshots. Keep preflight and
    the real fresh restore, but omit repeated synthetic failure injection
    on its own local audit samples when measuring catch-up. */
 if(ok && getenv("BT3_CHECKPOINT_LEAN_RECEIVER_TEST") && getenv("BT3_CHECKPOINT_ADAPTIVE_TEST") &&
    getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN") && !getenv("BT3_CHECKPOINT_WHOLE_OUT") && !getenv("BT3_CHECKPOINT_WHOLE_IN")){
  clear();return 0;
 }
 if(ok && Port_CheckpointWholeApplyEnabled()){validated=plan;ready=1;return 1;}
 clear();return 0;
}

int TcBattleAudit_View(unsigned kind,const unsigned char **p,size_t *n){
 if(!ready || !active || bad || !p || !n || kind>=TC_BP_PARTS || Port_CheckpointEffectFrame()!=leaseFrame)return 0;
 *p=validated.part[kind].data;*n=validated.part[kind].bytes;return 1;
}
void Port_CheckpointWholeRelease(void){clear();}
int Port_CheckpointWholeRead(unsigned address,unsigned bytes){
 TcWholeNative *s;const unsigned char *p;size_t n,discBytes;uint64_t mask;int ok=0;
 TcChargeContext gc={{stamp.context.build,stamp.context.build>>32},stamp.context.stage,stamp.context.actors,{stamp.context.tick,0}};
 TcEmitterBundleContext ec={{stamp.context.build,stamp.context.build>>32},stamp.context.stage,stamp.context.actors,{stamp.context.tick,0}};
 TcCombinedContext anchor=stamp.context;anchor.tick=30;
 if(!Port_CheckpointWholeApplyEnabled() || !address || bytes!=sizeof(*s) || !TcBattleAudit_View(0,&p,&n))return 0;
 if(getenv("BT3_CHECKPOINT_WHOLE_OUT") && getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST") && !TagNet_CheckpointWholeCaptureReady())return 0;
 s=calloc(1,sizeof(*s));if(!s)return 0;
 p=validated.part[0].data;n=validated.part[0].bytes;
 /* The enclosing preflight validated this exact disc/queue/pool framing. */
 discBytes=n-TC_TP_PACKET_MAX-TC_RNG_BYTES;
 if(!TcDiscSet_Decode(p,discBytes,&s->discs) ||
 !TcTaskPool_Decode(p+discBytes,TC_TP_PACKET_MAX,&s->pool) ||
 !TcControl_Decode(validated.part[5].data,validated.part[5].bytes,&anchor,&s->control) ||
 !TcChargeGraph_DecodeExternal(validated.effect[0].data,validated.effect[0].bytes,&gc,&s->graph,&mask) ||
 !TcEmitterBundle_Decode(validated.effect[1].data,validated.effect[1].bytes,&ec,&s->emitters) ||
 !TcImpactPool_Decode(validated.effect[2].data,validated.effect[2].bytes,&s->impacts) ||
 s->graph.parents || s->graph.leaves || (!s->impacts.count && !getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST")))goto done;
 memcpy(s->rng,p+n-TC_RNG_BYTES,TC_RNG_BYTES);memcpy(Port_Ptr(address),s,sizeof(*s));ok=1;
 done:free(s);return ok;
}
int Port_CheckpointWholeUndoBegin(void){
 const unsigned char *p;size_t n;
 if(!Port_CheckpointWholeApplyEnabled() || ownsUndo || TcUndo_Active() || !TcBattleAudit_View(0,&p,&n) || !TcUndo_Begin(16u*1024u*1024u,8192))return 0;
 ownsUndo=1;
 if(!TcUndo_Remember(&gPortRandNext,sizeof(gPortRandNext)) || !TcUndo_Remember(&gPortVu0R,sizeof(gPortVu0R))){TcUndo_Rollback();ownsUndo=0;return 0;}
 return 1;
}
extern int TagNet_CheckpointBindingUndoCheck(void);
int Port_CheckpointWholeUndoRollback(void){if(!ownsUndo || !TcUndo_Active())return 0;ownsUndo=0;return TcUndo_Rollback() && TagNet_CheckpointBindingUndoCheck();}
void Port_CheckpointWholeReport(unsigned ok,unsigned stage,unsigned fault,unsigned actors){
 fprintf(stderr,"checkpoint whole native roundtrip: %s stage=%u fault=%u actors=%u frame=%u; restricted same-process prepared target, always rollback, no TCP admission\n",
 ok?"PASS":"FAIL",stage,fault,actors,stamp.context.tick);
}

int Port_CheckpointWholeDiscsMatch(unsigned state,unsigned map,unsigned queue,unsigned pool){
 const TcWholeNative *s=Port_Ptr(state);const unsigned *ids=Port_Ptr(map);TcDiscSet check;TcDiscBinding b[150];unsigned i,task,work;
 if(!ready || !state || !map || !queue || !pool || s->discs.count>150)return 0;
 for(i=0;i<s->discs.count;i++){
  task=ids[i];if(!task)return 0;memset(b+i,0,sizeof(b[i]));b[i].task=Port_Ptr(task);memcpy(&work,b[i].task+0x38,4);if(!work)return 0;
  b[i].work=Port_Ptr(work);b[i].actor=b[i].work[0x86];b[i].kind=b[i].work[0x87];b[i].resource=b[i].kind==3?0x23b:0x239;
  b[i].taskBytes=0x40;b[i].workBytes=0x4c0;
 }
 return TcDiscSet_Capture(b,s->discs.count,Port_Ptr(queue),&check) && !memcmp(&check,&s->discs,sizeof(check)) && !memcmp(Port_Ptr(pool),&s->pool,sizeof(s->pool));
}

int Port_CheckpointWholeExport(unsigned address,unsigned capacity,unsigned written){
 TcBattleSlice parts[TC_BP_PARTS];const unsigned char *p;size_t n,bytes;unsigned i;uintptr_t a,b;
 if(!Port_CheckpointWholeApplyEnabled() || !address || !written || !TcBattleAudit_View(0,&p,&n))return 0;
 a=(uintptr_t)Port_Ptr(address);b=(uintptr_t)Port_Ptr(written);
 if(a<=b?b-a<capacity:a-b<4)return 0;
 for(i=0;i<TC_BP_PARTS;i++)parts[i]=(TcBattleSlice){validated.part[i],stamp};
 /* The bridge length is a native 32-bit word, not a host size_t. */
 if(!TcBattlePacket_Encode(parts,&stamp,Port_Ptr(address),capacity,&bytes))return 0;
 memcpy(Port_Ptr(written),&(uint32_t){bytes},4);return 1;
}
int Port_CheckpointWholeImport(unsigned address,unsigned bytes,unsigned context,unsigned contextBytes){
 const TcBattleStamp *expected;TcBattlePlan plan;unsigned char *q;
 if(!Port_CheckpointWholeApplyEnabled() || active || ready || ownsUndo || TcUndo_Active() || !address ||
 !context || contextBytes!=sizeof(*expected) || bytes<TC_BP_PACKET_HEADER || bytes>TC_BP_PACKET_MAX)return 0;
 expected=Port_Ptr(context);if(expected->context.build!=TagNet_BuildIdentity())return 0;
 q=malloc(bytes);if(!q)return 0;memcpy(q,Port_Ptr(address),bytes);
 if(!TcBattlePacket_Inspect(q,bytes,expected,&plan)){free(q);return 0;}
 imported=q;validated=plan;stamp=plan.stamp;leaseFrame=Port_CheckpointEffectFrame();active=ready=1;bad=0;return 1;
}
int Port_CheckpointWholeUndoCommit(void){
 const unsigned char *p;size_t n;
 if(!ownsUndo || !TcUndo_Active() || !TcBattleAudit_View(0,&p,&n) || !TcUndo_Commit())return 0;
 ownsUndo=0;return 1;
}

/* Trusted diagnostic files only. The receiver's prepared local stamp is the
   expectation; packet metadata can never choose a different map/frame/roster.
   Returns 1 for export, 2 for imported retained-apply, 0 when inactive. */
extern int TagNet_CheckpointWholeCandidate(const char *,const char *,unsigned long long);
extern int TagNet_CheckpointReceived(const unsigned char **,size_t *);extern unsigned TagNet_CheckpointWholeBoundary(void),TagNet_CheckpointWholeSourceTick(void);
extern uint64_t SDL_GetTicks(void);extern void SDL_Delay(uint32_t);
int Port_CheckpointWholeExchange(void){
 const char *out=getenv("BT3_CHECKPOINT_WHOLE_OUT"),*in=getenv("BT3_CHECKPOINT_WHOLE_IN");
 TcBattleStamp expected;TcBattlePlan plan;TcBattleSlice parts[TC_BP_PARTS];
 const unsigned char *view;size_t viewBytes,n;unsigned i;unsigned char *q=NULL;char temporary[4096];FILE *f=NULL;long length;uint64_t until;int ok=0,mode=in?2:1;
 if(!out && !in)return 0;
 if(!Port_CheckpointWholeApplyEnabled() || (out && in) || ownsUndo || TcUndo_Active() || !TcBattleAudit_View(0,&view,&viewBytes))goto done;
 if(wholeExchanged)return 0;expected=stamp;
 if(out){
  if(!*out || snprintf(temporary,sizeof(temporary),"%s.part",out)>=(int)sizeof(temporary))goto done;
  f=fopen(out,"rb");if(f){if(!getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST"))goto done;fclose(f);f=NULL;}
  q=malloc(TC_BP_PACKET_MAX);if(!q)goto done;
  for(i=0;i<TC_BP_PARTS;i++)parts[i]=(TcBattleSlice){validated.part[i],stamp};
  if(!TcBattlePacket_Encode(parts,&stamp,q,TC_BP_PACKET_MAX,&n))goto done;
  f=fopen(temporary,"wb");if(!f)goto done;
  ok=fwrite(q,1,n,f)==n;if(fclose(f))ok=0;f=NULL;
  if(ok && getenv("BT3_CHECKPOINT_WHOLE_LIVE_TEST")){
   uint64_t hash=UINT64_C(14695981039346656037);size_t at;
   for(at=0;at<n;at++){hash^=q[at];hash*=UINT64_C(1099511628211);}
   ok=TagNet_CheckpointWholeCandidate(temporary,out,hash);if(!ok)remove(temporary);
  }else if(!ok || rename(temporary,out)){remove(temporary);ok=0;goto done;}
 }else{
  if(!*in)goto done;
  until=SDL_GetTicks()+2000;
  do{f=fopen(in,"rb");if(f)break;SDL_Delay(1);}while(SDL_GetTicks()<until);
  if(!f || fseek(f,0,SEEK_END) || (length=ftell(f))<TC_BP_PACKET_HEADER || length>TC_BP_PACKET_MAX || fseek(f,0,SEEK_SET))goto done;
  n=(size_t)length;q=malloc(n);if(!q || fread(q,1,n,f)!=n)goto done;
  if(fclose(f)){f=NULL;goto done;}f=NULL;
  if(!TcBattlePacket_Inspect(q,n,&expected,&plan))goto done;
  /* Only now replace the local capture scope; failures leave it untouched. */
  clear();imported=q;q=NULL;validated=plan;stamp=expected;leaseFrame=Port_CheckpointEffectFrame();active=ready=1;bad=0;ok=1;
 }
 done:if(f)fclose(f);free(q);
 if(ok)wholeExchanged=1;
 fprintf(stderr,"checkpoint whole transfer: %s role=%s frame=%u; trusted local file, same-frame prepared target, no admission\n",ok?"PASS":"FAIL",in?"receiver":"sender",stamp.context.tick);
 return ok?mode:-1;
}
void Port_CheckpointWholeRetainedReport(unsigned ok,unsigned actors){
 fprintf(stderr,"checkpoint whole retained: %s actors=%u frame=%u; imported %s prepared target committed, continuation still requires comparison\n",ok?"PASS":"FAIL",actors,stamp.context.tick,freshPlan?"fresh":"same-frame");
}

int Port_CheckpointWholeFreshEnabled(void){return Port_CheckpointWholeApplyEnabled() && getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN")!=NULL;}
static unsigned freshNumber(const char *key,unsigned max){const char *s=getenv(key);char *end;unsigned long n;if(!s || !*s)return 0;n=strtoul(s,&end,10);return !*end && n && n<=max?(unsigned)n:0;}
int Port_CheckpointWholeFreshLoad(unsigned stage,unsigned actors){
 TcBattleStamp expected;TcBattlePlan plan;unsigned char *q=NULL;const char *path=getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN");FILE *f=NULL;long length;unsigned tick,frame;size_t n,i;uint64_t hash=UINT64_C(14695981039346656037);int ok=0;
 if(!Port_CheckpointWholeFreshEnabled() || active || ready || ownsUndo || TcUndo_Active() || !path || !*path ||
 !(frame=(!strcmp(path,"@tcp")?TagNet_CheckpointWholeBoundary():freshNumber("BT3_CHECKPOINT_WHOLE_SOURCE_FRAME",UINT32_MAX-4096))) || !(tick=(!strcmp(path,"@tcp") && getenv("BT3_CHECKPOINT_WHOLE_REFRESH_TEST")?TagNet_CheckpointWholeSourceTick():freshNumber("BT3_CHECKPOINT_WHOLE_SOURCE_TICK",900))) || tick<31)goto done;
 expected=(TcBattleStamp){{TagNet_BuildIdentity(),stage,actors,frame},TC_BP_POST_UPDATE};
 if(!strcmp(path,"@tcp")){
  const unsigned char *wire;if(!TagNet_CheckpointReceived(&wire,&n) || n<TC_BP_PACKET_HEADER || n>TC_BP_PACKET_MAX || !(q=malloc(n)))goto done;memcpy(q,wire,n);
 }else{
  f=fopen(path,"rb");if(!f || fseek(f,0,SEEK_END) || (length=ftell(f))<TC_BP_PACKET_HEADER || length>TC_BP_PACKET_MAX || fseek(f,0,SEEK_SET))goto done;
  n=(size_t)length;q=malloc(n);if(!q || fread(q,1,n,f)!=n || fgetc(f)!=EOF)goto done;
  if(fclose(f)){f=NULL;goto done;}f=NULL;
 }
 if(!TcBattlePacket_Inspect(q,n,&expected,&plan))goto done;
 for(i=0;i<n;i++){hash^=q[i];hash*=UINT64_C(1099511628211);}
 imported=q;q=NULL;validated=plan;stamp=expected;leaseFrame=Port_CheckpointEffectFrame();active=ready=freshPlan=1;bad=0;freshSourceTick=tick;freshHash=hash;ok=1;
 done:if(f)fclose(f);free(q);
 fprintf(stderr,"checkpoint whole fresh load: %s source_frame=%u local_frame=%u; trusted prepared receiver, no admission\n",ok?"PASS":"FAIL",ok?stamp.context.tick:0,Port_CheckpointEffectFrame());return ok;
}
extern int Port_CheckpointBindingRemember(void),Port_CheckpointSetWholeSourceTick(unsigned),Port_CheckpointLaterCommit(void);
extern int TagNet_CheckpointTailReplay(unsigned long long);extern void Port_CheckpointBindingAbort(void);
int Port_CheckpointWholeFreshBind(void){
 const unsigned char *p;size_t n;unsigned frame=getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN") && !strcmp(getenv("BT3_CHECKPOINT_WHOLE_FRESH_IN"),"@tcp")?TagNet_CheckpointWholeBoundary():freshNumber("BT3_CHECKPOINT_TAIL_BOUNDARY",UINT32_MAX-4096);
 if(!freshPlan || !freshHash || !ownsUndo || !TcUndo_Active() || !TcBattleAudit_View(0,&p,&n) || frame!=stamp.context.tick)return 0;
 /* Refusal before registration must never close a prior replay stream. */
 if(!Port_CheckpointBindingRemember())return 0;
 if(!Port_CheckpointSetWholeSourceTick(freshSourceTick) || !TagNet_CheckpointTailReplay(freshHash) || !Port_CheckpointLaterCommit()){
  Port_CheckpointBindingAbort();return 0;
 }
 fprintf(stderr,"checkpoint whole fresh bind: PASS source_tick=%u source_frame=%u local_frame=%u; confirmed artifact input replay, not live admission\n",freshSourceTick,stamp.context.tick,Port_CheckpointEffectFrame());return 1;
}

void Port_CheckpointWholeRenderReport(unsigned ok,unsigned discarded){fprintf(stderr,"checkpoint whole render queue: %s discarded=%u; receiver-local upload list replaced, queue undo checks passed\n",ok?"PASS":"FAIL",discarded);}
