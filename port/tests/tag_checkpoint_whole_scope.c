/* Low-address trusted-local bridge lifecycle test. Captured core plus a
   synthetic empty ordinary-shot pool and impact effect. No native apply. */
#include "tag_checkpoint_whole_native.h"
#include "tag_checkpoint_rng.h"
#define TC_WHOLE_SCOPE 1
#define main BattlePlanFixtureMain
#include "tag_checkpoint_battle_plan.c"
#undef main
#include "tag_checkpoint_battle_audit.h"
#include "tag_checkpoint_undo.h"
unsigned long long gPortRandNext;uint32_t gPortVu0R;
uint64_t SDL_GetTicks(void){static uint64_t tick;return tick++;}
void SDL_Delay(uint32_t ms){(void)ms;}
int TagNet_CheckpointBindingUndoCheck(void){return 1;}
int TagNet_CheckpointWholeCaptureReady(void){return 0;}
int TagNet_CheckpointWholeCandidate(const char *a,const char *b,unsigned long long h){(void)a;(void)b;(void)h;return 0;}
int TagNet_CheckpointReceived(const unsigned char **p,size_t *n){(void)p;(void)n;return 0;}
unsigned TagNet_CheckpointWholeBoundary(void){return 0;}
unsigned TagNet_CheckpointWholeSourceTick(void){return 0;}
static unsigned cell,wireBytes,bindMode,bindAborts;
int Port_CheckpointBindingRemember(void){return bindMode!=0;}
int Port_CheckpointSetWholeSourceTick(unsigned tick){assert(tick==87);return bindMode!=2;}
int TagNet_CheckpointTailReplay(unsigned long long hash){assert(hash);return bindMode!=3;}
int Port_CheckpointLaterCommit(void){return bindMode!=4;}
void Port_CheckpointBindingAbort(void){bindAborts++;}
static unsigned char wire[TC_BP_PACKET_MAX];static TcBattleStamp importContext;
extern int Port_CheckpointWholeUndoBegin(void),Port_CheckpointWholeUndoRollback(void);
static uint64_t identity;static unsigned currentFrame;
unsigned long long TagNet_BuildIdentity(void){return identity;}
unsigned Port_CheckpointEffectFrame(void){return currentFrame;}
extern int Port_CheckpointBattlePlanBegin(unsigned,unsigned,unsigned),Port_CheckpointBattlePlanFinish(unsigned),Port_CheckpointWholeRead(unsigned,unsigned);
extern void Port_CheckpointWholeRelease(void);
static TcWholeNative result,oldResult;
static TcDiscSet empty;
static TcTaskPool freePool;
static unsigned char rawDiscs[5144],localEffects[TC_EFFECT_PLAN_MAX];
static TcEmitterBundle localBundle;
static TcChargeGraph localGraph;
static TcImpactPool localImpact,idleImpact;
static TcEmitterBundle idleBundle;static TcChargeGraph idleGraph;static unsigned char idleEffects[TC_EFFECT_PLAN_MAX];
static unsigned address(const void *p){assert((uintptr_t)p<=UINT32_MAX);return (unsigned)(uintptr_t)p;}
static void configure(const char *name,const char *v){assert(!(v?setenv(name,v,1):unsetenv(name)));}
static void recordAll(const TcBattleSlice *s,const TcBattleStamp *stamp){
 unsigned i;assert(Port_CheckpointBattlePlanBegin(stamp->context.stage,stamp->context.actors,address(localBundle.rng)));
 for(i=0;i<7;i++)assert(TcBattleAudit_Record(i,s[i].part.data,s[i].part.bytes-(i==0?TC_RNG_BYTES:0)));
}
void CheckWholeScope(const TcBattleSlice *source,const TcBattleStamp *stamp){
 TcBattleSlice slices[7];TcEffectContext c;size_t n,pn;unsigned i;const unsigned char *p=(const unsigned char *)1;size_t bytes=123;
 memcpy(slices,source,sizeof(slices));identity=stamp->context.build;currentFrame=stamp->context.tick;
 memset(&c,0,sizeof(c));c.core=stamp->context;n=32;
 for(i=0;i<c.core.actors;i++){c.chara[i]=rd(source[4].part.data+n+4);c.costume[i]=rd(source[4].part.data+n+8);n+=rd(source[4].part.data+n+24);}
 empty.queue.owners=15;empty.queue.capacity=150;
 for(i=0;i<15;i++)empty.queue.head[i]=empty.queue.tail[i]=TC_DQ_NONE;
 for(i=0;i<150;i++){empty.queue.node[i].task=empty.queue.node[i].next=TC_DQ_NONE;freePool.order[i]=i;}
 freePool.count=150;
 assert(TcDiscSet_Encode(&empty,rawDiscs,sizeof(rawDiscs),&n));
 assert(TcTaskPool_Encode(&freePool,rawDiscs+n,sizeof(rawDiscs)-n,&pn));
 memcpy(localBundle.rng,source[0].part.data+source[0].part.bytes-TC_RNG_BYTES,TC_RNG_BYTES);
 memcpy(rawDiscs+n+pn,localBundle.rng,TC_RNG_BYTES);slices[0].part=(TcCombinedPart){rawDiscs,n+pn+TC_RNG_BYTES};
 localBundle.count=localBundle.particles.emitters=localGraph.emitters=1;
 for(i=0;i<60;i++)localBundle.particles.head[i]=localBundle.particles.tail[i]=TC_PARTICLES_NONE;
 for(i=0;i<500;i++)localBundle.particles.particle[i].next=localBundle.particles.particle[i].prev=TC_PARTICLES_NONE;
 localBundle.emitter[0].resource.chara=c.chara[0];localBundle.emitter[0].resource.costume=c.costume[0];
 localBundle.emitter[0].resource.manager=TC_EMITTER_IMPACT_BASE+7;localBundle.emitter[0].resource.hash[0]=1;
 localBundle.emitter[0].word[110]=1;localBundle.emitter[0].word[36]=0x3f800000;
 localImpact.count=1;localImpact.group[1]=1;for(i=0;i<30;i++)localImpact.order[i]=i;
 localImpact.parent[0].set=7;localImpact.parent[0].group=1;localImpact.parent[0].id=1;localImpact.parent[0].hash[0]=1;localImpact.parent[0].handle[0]=1;
 assert(TcEffectPlan_Encode(&localGraph,&localBundle,&localImpact,&c,localEffects,sizeof(localEffects),&n));slices[6].part=(TcCombinedPart){localEffects,n};
 configure("BT3_CHECKPOINT_BATTLE_PLAN_TEST","1");configure("BT3_CHECKPOINT_WHOLE_APPLY_TEST","1");configure("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST","1");
 recordAll(slices,stamp);
 assert(!TcBattleAudit_View(0,&p,&bytes) && p==(const unsigned char *)1 && bytes==123);
 assert(Port_CheckpointBattlePlanFinish(1));
 memset(&result,0xa5,sizeof(result));oldResult=result;
 assert(!Port_CheckpointWholeRead(address(&result),sizeof(result)-1) && !memcmp(&result,&oldResult,sizeof(result)));
 assert(Port_CheckpointWholeRead(address(&result),sizeof(result)) && result.impacts.count==1 && !result.discs.count && result.emitters.count==1);
 assert(TcBattleAudit_View(0,&p,&bytes) && bytes==sizeof(rawDiscs) && !memcmp(p,rawDiscs,bytes));
 configure("BT3_CHECKPOINT_WHOLE_OUT","inactive-fixture-only");configure("BT3_CHECKPOINT_WHOLE_LIVE_TEST","1");oldResult=result;
 assert(!Port_CheckpointWholeRead(address(&result),sizeof(result)) && !memcmp(&result,&oldResult,sizeof(result)));
 configure("BT3_CHECKPOINT_WHOLE_LIVE_TEST",NULL);configure("BT3_CHECKPOINT_WHOLE_OUT",NULL);

 /* Newer idle checkpoints must be decodable without fabricating an effect. */
 {TcBattleSlice idle[7];size_t idleBytes;memcpy(idle,slices,sizeof(idle));memcpy(idleBundle.rng,localBundle.rng,TC_RNG_BYTES);
 for(i=0;i<60;i++)idleBundle.particles.head[i]=idleBundle.particles.tail[i]=TC_PARTICLES_NONE;
 for(i=0;i<500;i++)idleBundle.particles.particle[i].next=idleBundle.particles.particle[i].prev=TC_PARTICLES_NONE;
 for(i=0;i<30;i++)idleImpact.order[i]=i;
 assert(TcEffectPlan_Encode(&idleGraph,&idleBundle,&idleImpact,&c,idleEffects,sizeof(idleEffects),&idleBytes));idle[6].part=(TcCombinedPart){idleEffects,idleBytes};
 Port_CheckpointWholeRelease();recordAll(idle,stamp);assert(Port_CheckpointBattlePlanFinish(1));
 assert(!Port_CheckpointWholeRead(address(&result),sizeof(result)));
 configure("BT3_CHECKPOINT_WHOLE_REFRESH_TEST","1");assert(Port_CheckpointWholeRead(address(&result),sizeof(result)) && !result.impacts.count && !result.emitters.count && !result.discs.count);
 configure("BT3_CHECKPOINT_WHOLE_REFRESH_TEST",NULL);Port_CheckpointWholeRelease();recordAll(slices,stamp);assert(Port_CheckpointBattlePlanFinish(1));
 assert(Port_CheckpointWholeRead(address(&result),sizeof(result)) && result.impacts.count==1);
 }

 currentFrame++;oldResult=result;assert(!TcBattleAudit_View(0,&p,&bytes));assert(!Port_CheckpointWholeRead(address(&result),sizeof(result)) && !memcmp(&result,&oldResult,sizeof(result)));currentFrame--;
 Port_CheckpointWholeRelease();oldResult=result;
 assert(!Port_CheckpointWholeRead(address(&result),sizeof(result)) && !memcmp(&result,&oldResult,sizeof(result)));
 /* Export owns no source pointers; import owns a private copy and a local lease. */
 recordAll(slices,stamp);assert(Port_CheckpointBattlePlanFinish(1));wireBytes=123;
 memset(wire,0xa5,128);
 assert(!Port_CheckpointWholeExport(address(wire),127,address(&wireBytes)) && wireBytes==123 && wire[0]==0xa5);
 assert(!Port_CheckpointWholeExport(address(wire),sizeof(wire),address(wire)) && wire[0]==0xa5);
 assert(Port_CheckpointWholeExport(address(wire),sizeof(wire),address(&wireBytes)) && wireBytes>128);
 if(getenv("TC_WHOLE_PACKET_OUT")){
  configure("BT3_CHECKPOINT_WHOLE_OUT",getenv("TC_WHOLE_PACKET_OUT"));
  assert(Port_CheckpointWholeExchange()==1);
  configure("BT3_CHECKPOINT_WHOLE_OUT",NULL);
  printf("PACKET_STAMP %llu %u %u %u\n",(unsigned long long)stamp->context.build,stamp->context.stage,stamp->context.actors,stamp->context.tick);
 }

 assert(!Port_CheckpointWholeImport(address(wire),wireBytes,address(&importContext),sizeof(importContext)));
 Port_CheckpointWholeRelease();
 currentFrame=stamp->context.tick+23;importContext=*stamp;
 wire[0]^=1;assert(!Port_CheckpointWholeImport(address(wire),wireBytes,address(&importContext),sizeof(importContext)));wire[0]^=1;
 importContext.context.build++;assert(!Port_CheckpointWholeImport(address(wire),wireBytes,address(&importContext),sizeof(importContext)));importContext=*stamp;
 assert(Port_CheckpointWholeImport(address(wire),wireBytes,address(&importContext),sizeof(importContext)));
 wire[0]^=1;assert(Port_CheckpointWholeRead(address(&result),sizeof(result)) && result.impacts.count==1);wire[0]^=1;
 assert(!Port_CheckpointWholeImport(address(wire),wireBytes,address(&importContext),sizeof(importContext)) && Port_CheckpointWholeRead(address(&result),sizeof(result)));
 currentFrame++;oldResult=result;assert(!Port_CheckpointWholeRead(address(&result),sizeof(result)) && !memcmp(&result,&oldResult,sizeof(result)));Port_CheckpointWholeRelease();
 assert(Port_CheckpointWholeImport(address(wire),wireBytes,address(&importContext),sizeof(importContext)));
 cell=10;gPortRandNext=20;gPortVu0R=30;
 assert(Port_CheckpointWholeUndoBegin() && TcUndo_Remember(&cell,sizeof(cell)));cell=40;gPortRandNext=50;gPortVu0R=60;
 assert(Port_CheckpointWholeUndoCommit() && !TcUndo_Active());Port_CheckpointWholeRelease();
 assert(cell==40 && gPortRandNext==50 && gPortVu0R==60);
 assert(Port_CheckpointWholeImport(address(wire),wireBytes,address(&importContext),sizeof(importContext)));
 assert(!TcBattleAudit_Record(1,slices[1].part.data,slices[1].part.bytes) && !Port_CheckpointWholeRead(address(&result),sizeof(result)));Port_CheckpointWholeRelease();
 currentFrame=stamp->context.tick;
 puts("PASS independent whole-plan import scope: copied bytes survive sender mutation, source stamp differs from local lease, stale/reentrant/capture mutation rejected, owned commit retained; no native receiver continuation");
 /* A repeated section poisons the scope until the next begin. */
 recordAll(slices,stamp);assert(!TcBattleAudit_Record(1,slices[1].part.data,slices[1].part.bytes));
 assert(!Port_CheckpointBattlePlanFinish(1) && !TcBattleAudit_View(0,&p,&bytes));
 recordAll(slices,stamp);assert(!Port_CheckpointBattlePlanFinish(0));
 recordAll(slices,stamp);assert(Port_CheckpointBattlePlanFinish(1));
 oldResult=result;assert(!TcBattleAudit_Record(1,slices[1].part.data,slices[1].part.bytes));
 assert(!Port_CheckpointWholeRead(address(&result),sizeof(result)) && !memcmp(&result,&oldResult,sizeof(result)) && !Port_CheckpointWholeUndoBegin());Port_CheckpointWholeRelease();
 /* Release aborts only its own transaction and restores registered state/RNG. */
 recordAll(slices,stamp);assert(Port_CheckpointBattlePlanFinish(1));cell=10;gPortRandNext=20;gPortVu0R=30;
 assert(Port_CheckpointWholeUndoBegin() && TcUndo_Remember(&cell,sizeof(cell)));cell=40;gPortRandNext=50;gPortVu0R=60;
 Port_CheckpointWholeRelease();assert(cell==10 && gPortRandNext==20 && gPortVu0R==30 && !TcUndo_Active());
 assert(TcUndo_Begin(1024,10));assert(!Port_CheckpointWholeUndoRollback());Port_CheckpointWholeRelease();assert(TcUndo_Active());assert(TcUndo_Rollback());
 recordAll(slices,stamp);assert(Port_CheckpointBattlePlanFinish(1));currentFrame++;assert(!Port_CheckpointWholeUndoBegin());currentFrame--;Port_CheckpointWholeRelease();
 configure("BT3_CHECKPOINT_WHOLE_APPLY_TEST",NULL);recordAll(slices,stamp);assert(!Port_CheckpointBattlePlanFinish(1));
 puts("PASS whole-plan scope: native decoded output staging, disabled/released/stale view rejection, sticky duplicate rejection, failed eligibility and clean scope reuse; no native apply");
}
int main(int argc,char **argv){
 if(argc==7 && !strcmp(argv[1],"--receive")){
  FILE *f;long length;unsigned i;const unsigned char *p;size_t n;
  identity=strtoull(argv[3],NULL,10);
  importContext=(TcBattleStamp){{identity,(unsigned)strtoul(argv[4],NULL,10),(unsigned)strtoul(argv[5],NULL,10),(unsigned)strtoul(argv[6],NULL,10)},TC_BP_POST_UPDATE};
  currentFrame=importContext.context.tick+101;
  configure("BT3_CHECKPOINT_BATTLE_PLAN_TEST","1");configure("BT3_CHECKPOINT_WHOLE_APPLY_TEST","1");configure("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST","1");
  f=fopen(argv[2],"rb");assert(f && !fseek(f,0,SEEK_END));length=ftell(f);
  assert(length>=TC_BP_PACKET_HEADER && length<=sizeof(wire) && !fseek(f,0,SEEK_SET));
  assert(fread(wire,1,length,f)==length && !fclose(f));
  assert(Port_CheckpointWholeImport(address(wire),(unsigned)length,address(&importContext),sizeof(importContext)));
  configure("BT3_CHECKPOINT_WHOLE_IN",argv[2]);
  wire[0]^=1;f=fopen(argv[2],"wb");assert(f && fwrite(wire,1,length,f)==length && !fclose(f));
  assert(Port_CheckpointWholeExchange()==-1 && Port_CheckpointWholeRead(address(&result),sizeof(result)));
  wire[0]^=1;f=fopen(argv[2],"wb");assert(f && fwrite(wire,1,length,f)==length && !fclose(f));
  assert(Port_CheckpointWholeExchange()==2);
  configure("BT3_CHECKPOINT_WHOLE_IN",NULL);
  Port_CheckpointWholeRelease();
  {char value[32];
   configure("BT3_CHECKPOINT_WHOLE_FRESH_IN",argv[2]);configure("BT3_CHECKPOINT_WHOLE_SOURCE_TICK","87");
   configure("BT3_CHECKPOINT_WHOLE_SOURCE_FRAME","1");
   assert(!Port_CheckpointWholeFreshLoad(importContext.context.stage,importContext.context.actors));
   snprintf(value,sizeof(value),"%u",importContext.context.tick);configure("BT3_CHECKPOINT_WHOLE_SOURCE_FRAME",value);
   assert(Port_CheckpointWholeFreshLoad(importContext.context.stage,importContext.context.actors));
   assert(!Port_CheckpointWholeFreshLoad(importContext.context.stage,importContext.context.actors));
  }
  memset(wire,0,(size_t)length);
  for(i=0;i<TC_BP_PARTS;i++)assert(TcBattleAudit_View(i,&p,&n) && n>=32);
  assert(Port_CheckpointWholeRead(address(&result),sizeof(result)) && result.impacts.count==1 && result.emitters.count==1 && !result.discs.count);
  assert(Port_CheckpointWholeUndoBegin() && TcUndo_Remember(&cell,sizeof(cell)));cell=73;
  assert(!Port_CheckpointWholeFreshBind() && !bindAborts);
  {char value[32];snprintf(value,sizeof(value),"%u",importContext.context.tick);configure("BT3_CHECKPOINT_TAIL_BOUNDARY",value);}
  bindMode=0;assert(!Port_CheckpointWholeFreshBind() && !bindAborts);
  bindMode=2;assert(!Port_CheckpointWholeFreshBind() && bindAborts==1);
  bindMode=3;assert(!Port_CheckpointWholeFreshBind() && bindAborts==2);
  bindMode=4;assert(!Port_CheckpointWholeFreshBind() && bindAborts==3);
  bindMode=5;assert(Port_CheckpointWholeFreshBind() && bindAborts==3);
  assert(Port_CheckpointWholeUndoCommit());Port_CheckpointWholeRelease();assert(cell==73 && !TcUndo_Active());
  puts("PASS separate-process whole-plan import: all seven sections decoded and owned after sender exit; synthetic impact, no native battle continuation");return 0;
 }
 return BattlePlanFixtureMain(argc,argv);
}
