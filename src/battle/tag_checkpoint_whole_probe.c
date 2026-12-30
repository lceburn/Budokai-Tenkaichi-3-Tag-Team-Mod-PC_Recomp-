/* Explicitly enabled native prepared-target round-trip. Rolls back by default.
   The separate trusted-file receiver diagnostic retains only the final apply.
   Not a receiver admission hook and not arbitrary whole-world restoration. */
#ifdef PORT
#include "battle/btl_scene.h"
#include "battle/stg_a.h"
#include "battle/stg_d.h"
#include "battle/tag_checkpoint_disc_restore.h"
#include "battle/tag_checkpoint_disc_describe.h"
#include "battle/eft_v.h"
#include "battle/eft_ae.h"
#include "battle/tag_checkpoint_emitter_restore.h"
#include "../../port/include/tag_checkpoint_whole_native.h"
#include <string.h>
extern EftAeVram *gEftVram;extern void EftVram_Reset(void),Port_CheckpointWholeRenderReport(u32,u32);
extern EftUPtclMgr *gEftPtcl;extern BtlTaskList *gEftPtclList,*gEftImpactList;
extern EftImpactMgr *gEftImpact;extern void *gEftAuraPool,*gStgNav;
extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Battle_GetStage(void),Port_CheckpointWholeRead(u32,u32),Port_CheckpointWholeUndoBegin(void),Port_CheckpointWholeUndoRollback(void);
extern s32 Port_CheckpointWholeRoster(u32,u32,u32,u32),Port_CheckpointWholeStage(u32,u32,u32,u32,u32),Port_CheckpointWholeAura(u32,u32,u32);
extern s32 Port_CheckpointUndoRemember(u32,u32),Port_CheckpointImpactRngWrite(u32,u32,u32,u32),Port_CheckpointImpactRngRead(u32,u32,u32,u32);
extern s32 Port_CheckpointWholeExchange(void),Port_CheckpointWholeUndoCommit(void),Port_CheckpointWholeFx(u32,u32,u32);
extern s32 Port_CheckpointWholeFreshBind(void);
extern void Port_CheckpointBindingAbort(void);
extern void Port_CheckpointWholeRetainedReport(u32,u32);
extern s32 TagTeam_CheckpointControl(TcControl *,s32);
extern s32 TagCheckpointImpactEffectsPreflight(const TcChargeGraph *,const TcEmitterBundle *,const TcImpactPool *);
extern s32 TagCheckpointImpactEffectsApply(const TcChargeGraph *,const TcEmitterBundle *,const TcImpactPool *,BtlTask **,BtlTask **);
extern s32 TagCheckpointImpactEffectsVerify(const TcEmitterBundle *,const TcImpactPool *,BtlTask *const *);
extern s32 Port_CheckpointDiscRestorePreflight(u32,u32,u32,u32,u32,u32,u32,u32),Port_CheckpointWholeDiscsMatch(u32,u32,u32,u32);
extern void BtlTask_Kill(BtlTask *),Port_CheckpointWholeReport(u32,u32,u32,u32);
static int remember(const void *p,unsigned bytes){return Port_CheckpointUndoRemember((u32)p,bytes);}
static void clearImpacts(void){
 while(gEftImpactList->head){BtlTask *p=gEftImpactList->head;memset((u8 *)p->work+0x24,0,0x140);BtlTask_Kill(p);}
 while(gEftPtclList->head)BtlTask_Kill(gEftPtclList->head);
}
static u64 renderQueueHash(const EftAeVram *q){const u8 *p=(const u8 *)q->entry;unsigned i;u64 h=14695981039346656037ull;for(i=0;i<q->capacity*sizeof(*q->entry);i++){h^=p[i];h*=1099511628211ull;}return h;}
static int pools(void){
 BtlTaskList *d=gEftDisc->mgr->list,*e=gEftPtclList,*i=gEftImpactList;
 return remember(gRandState,sizeof(gRandState)) && remember(&gRandIndex,sizeof(gRandIndex)) && remember(&gBtlScene->randState,sizeof(gBtlScene->randState)) && remember(d,sizeof(*d)) && remember(d->tasks,150*sizeof(BtlTask)) && remember(d->work,150*sizeof(EftDisc)) &&
 remember(gEftDisc->mgr,sizeof(*gEftDisc->mgr)) &&
 remember(e,sizeof(*e)) && remember(e->tasks,60*sizeof(BtlTask)) && remember(e->work,60*sizeof(EftUPtclWork)) &&
 remember(gEftPtcl,sizeof(*gEftPtcl)) && remember(gEftPtcl->pool,500*sizeof(EftUPtcl)) &&
 remember(i,sizeof(*i)) && remember(i->tasks,30*sizeof(BtlTask)) && remember(i->work,30*sizeof(EftImpactWork)) &&
 remember(gEftImpact->count,sizeof(gEftImpact->count));
}
static int applyWhole(unsigned actors,unsigned descriptors,unsigned contacts,int exchange,BtlTask **out){
 EftAeVram drawBefore;u64 drawHash=0;TcWholeNative state;BtlTask *emitters[60],*parents[30],*shots[150];TcControl control;
 u8 before[2528],after[2528];unsigned attempt,fault,stage,n;TcDiscQueue queue;TcTaskPool pool;BtlTask *active[150];EftPTexSet *texA,*texB;int ok,injected,applied,rollback,bound;
 if(!Port_CheckpointWholeRead((u32)&state,sizeof(state)))return 0;
 if(exchange<0){exchange=Port_CheckpointWholeExchange();if(exchange<0)return 0;}
 if(exchange==2 && !Port_CheckpointWholeRead((u32)&state,sizeof(state))){Port_CheckpointWholeRetainedReport(0,actors);return 0;}
 if(!gBtlScene || !gEftDisc || !gEftDisc->mgr || !gEftDisc->mgr->list ||
 !gEftPtcl || !gEftPtclList || !gEftImpact || !gEftImpactList ||
 !TagCheckpointImpactEffectsPreflight(&state.graph,&state.emitters,&state.impacts) ||
 !Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)before))return 0;
 texA=(EftPTexSet *)gEftDisc->mgr;texB=(EftPTexSet *)((u8 *)gEftDisc->mgr+0x208);
 if(!Port_CheckpointDiscRestorePreflight((u32)&state.discs,sizeof(state.discs),(u32)&state.pool,sizeof(state.pool),(u32)state.rng,actors,texA->count,texB->count))return 0;
 if(exchange==3){if(!gEftVram || !gEftVram->entry || !gEftVram->capacity || gEftVram->capacity>4096 || gEftVram->count>gEftVram->capacity)return 0;drawBefore=*gEftVram;drawHash=renderQueueHash(gEftVram);}
 for(attempt=1;attempt<=(exchange==3?9:8);attempt++){
  fault=attempt==(exchange==3?9:8)?0:attempt;stage=0;injected=applied=bound=0;
  if(!Port_CheckpointWholeUndoBegin()){Port_CheckpointWholeReport(0,stage,fault,actors);return 0;}
  control=state.control;
  /* Upload entries point into outgoing effect work. Never retain them across
     world replacement; preserve the local list for every injected rollback. */
  stage=15;if(exchange==3){if(!remember(gEftVram,sizeof(*gEftVram)) || !remember(gEftVram->entry,gEftVram->capacity*sizeof(*gEftVram->entry)))goto undo;EftVram_Reset();}
  stage=10;if(!pools())goto undo;
  stage=11;if(!Port_CheckpointWholeRoster(actors,descriptors,contacts,exchange==3?4:0))goto undo;
  stage=12;if(!Port_CheckpointWholeStage((u32)gBtlStage,Battle_GetStage(),(u32)gStgNav,(u32)gStgRigid,exchange==3?4:0))goto undo;
  stage=13;if(!Port_CheckpointWholeAura((u32)gEftAuraPool,(u32)gEftGlow,exchange==3?4:0) || !Port_CheckpointWholeFx(actors,descriptors,exchange==3?4:0))goto undo;
  stage=14;if(!TagTeam_CheckpointControl(&control,3))goto undo;
  stage=1;if(!Port_CheckpointWholeRoster(actors,descriptors,contacts,2))goto undo;
  if(fault==stage){injected=1;goto undo;}
  stage=2;if(!Port_CheckpointWholeRoster(actors,descriptors,contacts,1))goto undo;
  if(fault==stage){injected=1;goto undo;}
  stage=3;if(!Port_CheckpointWholeStage((u32)gBtlStage,Battle_GetStage(),(u32)gStgNav,(u32)gStgRigid,1))goto undo;
  if(fault==stage){injected=1;goto undo;}
  stage=4;if(!Port_CheckpointWholeAura((u32)gEftAuraPool,(u32)gEftGlow,1) || !Port_CheckpointWholeFx(actors,descriptors,1))goto undo;
  if(fault==stage){injected=1;goto undo;}
  stage=5;if(!TagTeam_CheckpointControl(&control,1))goto undo;
  while(((BtlTaskList *)gEftDisc->mgr->list)->head)BtlTask_Kill(((BtlTaskList *)gEftDisc->mgr->list)->head);
  if(!TagCheckpointDiscRestore(&state.discs,&state.pool,state.rng,actors,shots) ||
  !TagCheckpointDiscs_Describe(gEftDisc->mgr,shots,active,&n,&queue,&pool) || n!=state.discs.count ||
  !Port_CheckpointWholeDiscsMatch((u32)&state,(u32)shots,(u32)&queue,(u32)&pool))goto undo;
  if(fault==stage){injected=1;goto undo;}
  stage=6;clearImpacts();
  if(!TagCheckpointImpactEffectsApply(&state.graph,&state.emitters,&state.impacts,emitters,parents) ||
  !TagCheckpointImpactEffectsVerify(&state.emitters,&state.impacts,emitters))goto undo;
  if(fault==stage){injected=1;goto undo;}
  stage=7;if(!Port_CheckpointWholeRoster(actors,descriptors,contacts,3) || !Port_CheckpointWholeFx(actors,descriptors,3) ||
  !TagTeam_CheckpointControl(&control,0) || memcmp(&control,&state.control,sizeof(control)) ||
  !Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)after) ||
  memcmp(after,state.rng,sizeof(after)))goto undo;
  if(exchange==3 && (gEftVram->entry!=drawBefore.entry || gEftVram->capacity!=drawBefore.capacity || gEftVram->count))goto undo;
  if(fault==stage){injected=1;goto undo;}
  if(exchange==3){stage=8;if(!Port_CheckpointWholeFreshBind())goto undo;bound=1;if(fault==stage){injected=1;goto undo;}}
  applied=1;
 undo:
  if((exchange==2 || exchange==3) && !fault && applied){
   if(Port_CheckpointWholeUndoCommit()){
    if(exchange==3)Port_CheckpointWholeRenderReport(1,drawBefore.count);
    if(out)memcpy(out,shots,sizeof(shots));Port_CheckpointWholeRetainedReport(1,actors);return 1;
   }
   applied=0;
   Port_CheckpointWholeRetainedReport(0,actors);
  }
  if(bound)Port_CheckpointBindingAbort();
  rollback=Port_CheckpointWholeUndoRollback();
  if(exchange==3)rollback=rollback && !memcmp(gEftVram,&drawBefore,sizeof(drawBefore)) && renderQueueHash(gEftVram)==drawHash;
  ok=Port_CheckpointImpactRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)before) &&
  Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)after) &&
  !memcmp(before,after,sizeof(before)) && rollback && (fault?injected:applied);
  Port_CheckpointWholeReport(ok,stage,fault,actors);if(!ok)return 0;
 }
 return 1;
}
void TagCheckpointWholeProbe(unsigned actors,unsigned descriptors,unsigned contacts){applyWhole(actors,descriptors,contacts,-1,NULL);}
extern s32 Port_CheckpointReceiverResourcesEnabled(void),Port_CheckpointReceiverResources(u32,u32);extern void Port_CheckpointReceiverResourcesReport(u32,u32);
int TagCheckpointWholeFreshApply(unsigned actors,unsigned descriptors,unsigned contacts,BtlTask **map){
 unsigned char before[2528],after[2528];int ok;
 if(!map)return 0;
 /* Only the fresh receiver's disposable warmup scene is touched here.
    Run native destructors before restoring the particle free lists. */
 {
  extern int TagNet_FfaWarmAura(void);
  extern void BtlTask_Kill(BtlTask *);
  int mask=TagNet_FfaWarmAura();
  if(mask>=0){
   unsigned i;
   if(!gEftAuraPool || actors>10 || *(u32 *)gEftAuraPool!=actors || ((unsigned)mask>>actors))return 0;
   BtlTask **tasks=*(BtlTask ***)((u8 *)gEftAuraPool+0x490);
   if(!tasks)return 0;
   /* Warmup may have initialized lightning against the placeholder model.
      Use native constructors and local model parameters. The ordinary
      preflight still checks each texture binding and parameter flag. */
   extern int Port_CheckpointWarmBolts(unsigned);
   extern void *gEftBoltPool;
   extern int EftBolt_Enable(s32);
   extern void EftAura_Setup(void *,s32);
   int bolts=Port_CheckpointWarmBolts(actors);
   if(bolts>=0){
    if(!gEftBoltPool || *(u32 *)gEftBoltPool!=actors || ((unsigned)bolts>>actors))return 0;
    BtlTask **light=*(BtlTask ***)((u8 *)gEftBoltPool+0x470);
    if(!light)return 0;
    for(i=0;i<actors;i++){
     if(light[i] && !(bolts&(1<<i)))BtlTask_Kill(light[i]);
     if(!light[i] && (bolts&(1<<i)) && !EftBolt_Enable(i))return 0;
    }
   }
   for(i=0;i<actors;i++)if(tasks[i] && (mask&(1<<i)))EftAura_Setup(tasks[i]->work,i);
   for(i=0;i<actors;i++)if(tasks[i] && !(mask&(1<<i))){
    BtlTask_Kill(tasks[i]);
    if(tasks[i])return 0;
   }
  }
 }
 if(Port_CheckpointReceiverResourcesEnabled()){
  ok=Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)before) &&
     Port_CheckpointReceiverResources(actors,descriptors) &&
     Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)after) && !memcmp(before,after,sizeof(before));
  Port_CheckpointReceiverResourcesReport(ok,actors);if(!ok)return 0;
 }
 return applyWhole(actors,descriptors,contacts,3,map);
}
#endif
