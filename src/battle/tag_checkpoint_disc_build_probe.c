#ifdef PORT
extern int TagTeam_Count(void);
#include "battle/tag_checkpoint_disc_restore.h"
#include "battle/tag_checkpoint_disc_describe.h"
#include "battle/btl_scene.h"
#include "battle/eft_q.h"
#include "battle/stg_a.h"
#include "battle/stg_d.h"
#include "battle/eft_v.h"
#include "battle/eft_u.h"
#include "battle/eft_ae.h"
#include <string.h>
extern s32 Port_CheckpointCaptureBlockerTick(u32),TagCheckpointGlobalTasksEligible(void);extern void Port_CheckpointCaptureBlockerReport(u32,u32);
extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern u32 Rand_Next(void);extern s32 rand(void),BtlScene_Rand(void);extern f32 Rand_Float01(void);
extern void BtlTask_Kill(BtlTask *);
extern void EftDisc_Update(EftPTask *);
extern s32 Port_CheckpointDiscBuildBegin(void),Port_CheckpointDiscBuildInitial(u32,u32,u32,u32,u32),Port_CheckpointDiscBuildStep(u32,u32,u32,u32,u32),Port_CheckpointDiscBuildFinish(void);
extern u32 Port_CheckpointDiscBuildCount(void);extern void Port_CheckpointDiscBuildReport(u32,u32,u32);
extern s32 Port_CheckpointRngWrite(u32,u32,u32,u32);
extern s32 Port_CheckpointRngRead(u32,u32,u32,u32),Port_CheckpointDiscBuildPreroll(void);extern void Port_CheckpointDiscBuildView(void);
extern s32 Port_CheckpointDiscBuildFaultEnabled(void);extern void Port_CheckpointDiscBuildRollbackReport(u32,u32);
extern s32 Port_CheckpointAuraStep(u32,u32);extern void *gEftAuraPool,*gEftSpdLine;extern void Port_CheckpointGlowAudit(u32,u32);extern void Port_CheckpointSpeedAudit(u32,u32);
extern s32 TagCheckpointStageRigid_Create(void),TagCheckpointStageRigid_Tick(u32);
extern s32 TagCheckpointStageObjects_Create(void),TagCheckpointStageObjects_Tick(u32);
extern s32 TagCheckpointStageObjects_Early(u32);
extern s32 Port_CheckpointRosterFinalRng(u32),Port_CheckpointRosterTrace(void);
extern s32 TagCheckpointRoster_Context(void),TagCheckpointRoster_Tick(u32);
extern s32 TagCheckpointParticles_Probe(void);
extern s32 TagCheckpointControl_Tick(u32);
extern s32 TagCheckpointEmitterResources_Probe(void);
extern s32 TagCheckpointEffectsAudit(unsigned,unsigned);
extern s32 Port_CheckpointUndoBegin(void),Port_CheckpointUndoRemember(u32,u32),Port_CheckpointUndoFault(u32),Port_CheckpointUndoActive(void),Port_CheckpointUndoEnd(u32);
static unsigned char undoRng[2528];
static BtlTask *map[150];static int laterApplied,wholePending;static unsigned wholeClock;
/* This clock marker is native game state, so rollback restores it with the
   world. Host replay buffers remain monotonic and can serve the same rows. */
unsigned TagCheckpointWholeClock(void){return wholeClock;}
extern unsigned Port_CheckpointSourceTick(void),TagOnline_CheckpointRawTick(void);
extern s32 Port_CheckpointWholeAnchorSet(u32),TagNet_CheckpointMidWanted(u32),TagNet_CheckpointMidPrepare(void);
extern void TagNet_CheckpointMidFinish(u32);
extern s32 Battle_GetStage(void);
extern s32 Port_CheckpointWholeFreshEnabled(void),Port_CheckpointWholeFreshLoad(u32,u32),TagCheckpointWholeFreshApply(u32,u32,u32,BtlTask **);
extern void Port_CheckpointWholeRelease(void),TagNet_TestCheck(s32,s32);
extern s32 TagCheckpointRoster_Describe(u32 [15][8],unsigned *);extern u32 TagContact_CheckpointAddress(void);
int TagCheckpointDiscBuild_FreshEnd(void){
 u32 roster[15][8];unsigned actors,anchor;int ok,mid;
 if(!wholePending)return 1;mid=wholePending==2;anchor=TagOnline_CheckpointRawTick();
 if(mid && !TagNet_CheckpointMidPrepare()){wholePending=0;TagNet_CheckpointMidFinish(0);return 0;}
 ok=Port_CheckpointWholeAnchorSet(anchor) && TagCheckpointRoster_Describe(roster,&actors) && Port_CheckpointWholeFreshLoad(Battle_GetStage(),actors) && TagCheckpointWholeFreshApply(actors,(u32)roster,TagContact_CheckpointAddress(),map);
 Port_CheckpointWholeRelease();wholePending=0;if(ok){laterApplied=1;wholeClock=Port_CheckpointSourceTick()-anchor;}if(mid)TagNet_CheckpointMidFinish(ok);TagNet_TestCheck(ok,7340);return ok;
}
extern s32 Port_CheckpointBindingRemember(void);extern void Port_CheckpointBindingAbort(void);
static int abortBoundary(void){Port_CheckpointBindingAbort();return Port_CheckpointUndoEnd(0) && Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)undoRng);}
static int rngWrite(unsigned char *p){return gBtlScene && Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p);}
static int makeMap(BtlTaskList *list,BtlTask **map,unsigned count) {
    unsigned i,j,n=count;for(i=0;i<150;i++){for(j=0;j<count;j++)if(map[j]==&list->tasks[i])break;if(j==count)map[n++]=&list->tasks[i];}return n==150;
}
static int rollbackProbe(const TcDiscSet *s,const TcTaskPool *pool,const unsigned char *rng,BtlTask **out) {
    BtlTask tasks[150],*oldOut[150];EftDisc work[150];BtlTaskList list;EftDiscMgr manager;
    unsigned char before[2528],after[2528];unsigned at=s->count>2?2:0;int accepted;
    if(!s->count || !Port_CheckpointDiscBuildFaultEnabled())return 1;
    list=*(BtlTaskList *)gEftDisc->mgr->list;manager=*gEftDisc->mgr;
    memcpy(tasks,list.tasks,sizeof(tasks));memcpy(work,list.work,sizeof(work));memcpy(oldOut,out,sizeof(oldOut));
    if(!rngWrite(before))return 0;
    TagCheckpointDiscRestore_TestFailure(at);accepted=TagCheckpointDiscRestore(s,pool,rng,TagTeam_Count(),out);TagCheckpointDiscRestore_TestFailure(-1);
    if(accepted || memcmp(&list,gEftDisc->mgr->list,sizeof(list)) || memcmp(&manager,gEftDisc->mgr,sizeof(manager)) ||
       memcmp(tasks,list.tasks,sizeof(tasks)) || memcmp(work,list.work,sizeof(work)) || memcmp(oldOut,out,sizeof(oldOut)) ||
       !rngWrite(after) || memcmp(before,after,sizeof(before)))return 0;
    Port_CheckpointDiscBuildRollbackReport(s->count,at);return 1;
}
extern s32 Port_CheckpointContinuationEnd(void),Port_CheckpointContinuationBegin(u32,u32),Port_CheckpointContinuationSample(u32),Port_CheckpointContinuationRng(u32,u32),Port_CheckpointAuraContinuation(u32,u32),Port_CheckpointDiscsContinuation(u32,u32,u32,u32,u32);
extern s32 Battle_GetStage(void),TagCheckpointGlow_Tick(unsigned);
extern void Port_CheckpointContinuationObserve(unsigned);
extern s32 Port_CheckpointCurrentWanted(u32),TagCheckpointCurrentEffects(void);
extern s32 Port_CheckpointLiveBoundary(u32,u32,u32);
extern unsigned Port_CheckpointSourceTick(void);extern s32 Port_CheckpointLaterCommit(void);
extern s32 Port_CheckpointRigidEnabled(void),Port_CheckpointStageObjectsMode(void),TagCheckpointStage_Observe(u32);
static int observeStage(unsigned tick){
 if(Port_CheckpointRigidEnabled() && Port_CheckpointStageObjectsMode())return TagCheckpointStage_Observe(tick);
 return TagCheckpointStageRigid_Tick(tick) && TagCheckpointStageObjects_Tick(tick);
}
static int continuation(unsigned tick,BtlTask *const *map){
 BtlTask *active[150];TcDiscQueue queue;TcTaskPool pool;unsigned n;int ok=0;unsigned char before[2528],after[2528];
 if(!Port_CheckpointContinuationSample(tick))return 1;
 if(!gEftDisc || !gEftDisc->mgr || !rngWrite(before))return 0;
 Port_CheckpointContinuationObserve(tick);
 /* The first record can be unavailable during a model transition. No
    proof has started in that case. Leave admission waiting for a complete
    sample and keep the existing match moving. Never skip a partial group. */
 if(!TagCheckpointRoster_Tick(tick)){
  extern int TagNet_PersistentFfa(void);
  if(TagNet_PersistentFfa() && rngWrite(after) && !memcmp(before,after,sizeof(before)))ok=1;
  goto done;
 }
 if(!TagCheckpointControl_Tick(tick) || !observeStage(tick) || !TagCheckpointGlow_Tick(tick) || !Port_CheckpointAuraContinuation(tick,(u32)gEftAuraPool))goto done;
 if(!TagCheckpointDiscs_Describe(gEftDisc->mgr,map,active,&n,&queue,&pool) || !Port_CheckpointDiscsContinuation(tick,n,(u32)active,(u32)&queue,(u32)&pool) || !TagCheckpointEffectsAudit(tick,1) || !rngWrite(after) || memcmp(before,after,sizeof(before)))goto done;
 if(Port_CheckpointCurrentWanted(tick)){TagCheckpointCurrentEffects();if(!rngWrite(after) || memcmp(before,after,sizeof(before)))goto done;}
 if(!Port_CheckpointContinuationRng(tick,(u32)after))goto done;
 ok=1;
 done:Port_CheckpointContinuationObserve(0);return ok;
}
extern s32 Port_CheckpointDirectBattleEnabled(void),Port_CheckpointDirectProducerEnabled(void),TagNet_CheckpointProducerBegin(u32);
extern s32 Port_CheckpointMinimalSceneEnabled(void),Port_CheckpointReceiverRosterReady(u32,u32,u32),Port_CheckpointReceiverStageReady(u32,u32,u32,u32);
extern void Port_CheckpointMinimalSceneReport(u32,u32,u32,u32,u32,u32);
extern void *gStgNav;extern EftAeVram *gEftVram;extern EftUPtclMgr *gEftPtcl;extern BtlTaskList *gEftPtclList,*gEftImpactList;extern EftImpactMgr *gEftImpact;
/* Read local loading readiness only. Never creates fixture bodies, changes
   stage HP/navigation, requests an action or applies a received section. */
static int minimalSceneReady(unsigned tick){
 u32 roster[15][8];unsigned actors,i,changed=0;unsigned char before[2528],after[2528];int ready;
 if(!gBtlScene || !gBtlStage || !gStgRigid || !gStgNav || !gEftDisc || !gEftDisc->mgr || !gEftDisc->mgr->list || !gEftAuraPool || !gEftGlow || !gEftPtcl || !gEftPtclList || !gEftImpact || !gEftImpactList || !gEftVram || !gEftVram->entry || !gEftVram->capacity)return 0;
 if(!rngWrite(before))return -1;
 ready=TagCheckpointRoster_Describe(roster,&actors) && Port_CheckpointReceiverRosterReady(actors,(u32)roster,TagContact_CheckpointAddress()) && Port_CheckpointReceiverStageReady((u32)gBtlStage,Battle_GetStage(),(u32)gStgNav,(u32)gStgRigid) && TagCheckpointGlobalTasksEligible();
 if(!rngWrite(after) || memcmp(before,after,sizeof(before)))return -1;
 if(!ready)return 0;
 for(i=0;i<gBtlStage->objCount;i++)if(gBtlStage->objs[i].state || gBtlStage->objs[i].hp!=gBtlStage->data->objDefs[i].hp)changed++;
 Port_CheckpointMinimalSceneReport(tick,gStgRigid->used,gStgRigid->count,changed,gBtlStage->objCount,1);return 1;
}
int TagCheckpointDiscBuild_Tick(unsigned tick) {
    static unsigned count;static int importing,failed;
    TcDiscSet state;TcTaskPool pool;TcDiscQueue queue;unsigned char rng[2528];EftDiscArg arg;EftDiscAtk atk;
    EftPTask *dummy[2]={NULL,NULL},*shot;EftDisc *w;BtlTaskList *list;BtlTask *at;
    unsigned i,j,stage=0,seen,freeSeen[150]={0};s32 preroll=Port_CheckpointDiscBuildPreroll();unsigned start=preroll?26:30;
    if(tick==1){Port_CheckpointDiscBuildView();if(!TagCheckpointRoster_Context() || !Port_CheckpointContinuationBegin(Battle_GetStage(),TagTeam_Count()))return 0;}
    if(Port_CheckpointMinimalSceneEnabled() && !laterApplied){
     int ready=minimalSceneReady(tick);if(ready<0 || tick>120)goto fail;
     if(!ready)return -1;
     list=gEftDisc->mgr->list;memset(map,0,sizeof(map));if(!makeMap(list,map,0))goto fail;
     wholePending=1;return -1;
    }
    if(Port_CheckpointDirectProducerEnabled()){
     /* Observe an ordinary loaded battle. No archive, fixture constructors,
        source action requests, stage edits or directed history warmup. */
     if(tick==1){if(!gEftDisc || !gEftDisc->mgr || !TagNet_CheckpointProducerBegin(tick))goto fail;memset(map,0,sizeof(map));if(!makeMap(gEftDisc->mgr->list,map,0))goto fail;}
     if(!continuation(tick,map))goto fail;
     if(tick==(unsigned)Port_CheckpointContinuationEnd()){if(!Port_CheckpointLiveBoundary(tick,Battle_GetStage(),TagTeam_Count()))goto fail;return 1;}return -1;
    }
    if(Port_CheckpointCaptureBlockerTick(tick)){
     EftFlashArg flash={{255.0f,255.0f,255.0f,0.0f},1.0f/30.0f,2.0f,1.0f/30.0f,-1,0};
     EftQTask *task=EftFlash_Start(&flash);int ok=task && EftFlash_GetPhase(task)==1 && !TagCheckpointGlobalTasksEligible();
     Port_CheckpointCaptureBlockerReport(tick,ok);if(!ok)goto fail;
    }
    if(!Port_CheckpointDirectBattleEnabled() && !TagCheckpointStageObjects_Early(tick)){Port_CheckpointDiscBuildReport(0,tick,6);return 0;}
    /* Prepare receiver-local layer storage before the preroll starts. */
    if(tick==25 && !TagCheckpointRoster_Tick(tick))goto fail;
    if(laterApplied && TagNet_CheckpointMidWanted(tick)){wholePending=2;return -1;}
    if(laterApplied){/* Replay the same directed fixture events on the source timeline. */if(!Port_CheckpointDirectBattleEnabled() && tick==39 && (!TagCheckpointStageRigid_Tick(tick) || !TagCheckpointStageObjects_Tick(tick)))goto fail;if(!Port_CheckpointDirectBattleEnabled() && tick==120 && !TagCheckpointStageObjects_Tick(tick))goto fail;if(failed || !continuation(tick,map))goto fail;if(tick==(unsigned)Port_CheckpointContinuationEnd()){if(!Port_CheckpointLiveBoundary(tick,Battle_GetStage(),TagTeam_Count()))goto fail;return 1;}return -1;}
    if(tick>120){if(failed)return 0;if(!continuation(tick,map)){failed=1;Port_CheckpointDiscBuildReport(0,tick,9);return 0;}if(tick==(unsigned)Port_CheckpointContinuationEnd() && !Port_CheckpointLiveBoundary(tick,Battle_GetStage(),TagTeam_Count())){failed=1;Port_CheckpointDiscBuildReport(0,tick,9);return 0;}return tick==(unsigned)Port_CheckpointContinuationEnd() && tick>120?1:-1;}
    if(tick<start)return -1;
    if(!gEftDisc || !gEftDisc->mgr || !(list=gEftDisc->mgr->list))goto fail;
    if(tick==start) {
        failed=0;memset(map,0,sizeof(map));stage=1;importing=Port_CheckpointDiscBuildBegin();if(importing<0)goto fail;
        count=Port_CheckpointDiscBuildCount();if(count>150)goto fail;
        if(!importing) {
            /* Advance only these shots at the shared checkpoint boundary.
               Advancing the source's entire battle earlier also changes world
               state that this ordinary-shot section does not restore. */
            if(preroll && !rngWrite(rng))goto fail;
            for(i=0;i<count;i++) {
                memset(&arg,0,sizeof(arg));arg.objId=i%4;arg.kind=i%3==0?1:i%3==1?3:0;
                arg.dir.z=1;arg.pos.x=100+(i%4)*45+(i/4)*25;arg.pos.y=-100;arg.pos.z=(i%2)?250:-250;arg.pos.w=1;
                arg.scale=1;arg.speed=2;arg.life=3;arg.fade=0.7f;
                shot=EftDisc_Create(&arg);if(!shot)goto fail;map[i]=(BtlTask *)shot;
                memset(&atk,0,sizeof(atk));atk.objId=i%4;atk.pos.z=1;atk.life=90;atk.speed=2;atk.scale=1;atk.level=1;
                if(preroll!=1 || arg.kind==0)EftDisc_SetHeldAtk(shot,&atk);
                if(arg.kind==0) {
                    if(!EftDisc_Throw(&atk))goto fail;
                    w=shot->work;w->grown=1;w->color.w=127;w->flags|=EFT_DISC_GROWN;
                }
                if(!preroll)for(j=0;j<4;j++)EftDisc_Update(shot);
            }
            if(!makeMap(list,map,count))goto fail;
            if(!TagCheckpointStageRigid_Create())goto fail;
            if(!TagCheckpointStageObjects_Create())goto fail;
            if(preroll && !Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)rng))goto fail;
        }
    }
    if(failed)return 0;
    if(tick==26 && !TagCheckpointRoster_Tick(tick))goto fail;
    if(tick==30 && Port_CheckpointWholeFreshEnabled()){wholePending=1;return -1;}
retryBoundary:
    if(tick==30 && importing){
        if(!rngWrite(undoRng) || !Port_CheckpointUndoBegin() || !Port_CheckpointBindingRemember())goto fail;
        if(!Port_CheckpointUndoRemember((u32)map,sizeof(map)) || !Port_CheckpointUndoRemember((u32)list,sizeof(*list)) || !Port_CheckpointUndoRemember((u32)gEftDisc->mgr,sizeof(*gEftDisc->mgr)) || !Port_CheckpointUndoRemember((u32)list->tasks,150*sizeof(BtlTask)) || !Port_CheckpointUndoRemember((u32)list->work,150*sizeof(EftDisc)))goto fail;
    }
    if(tick==30 && !TagCheckpointControl_Tick(tick))goto fail;
    if(tick==30 && !TagCheckpointEffectsAudit(tick,0))goto fail;
    if(tick==30 && !TagCheckpointParticles_Probe())goto fail;
    if(tick==30 && !TagCheckpointEmitterResources_Probe())goto fail;
        if(tick==30 && importing && Port_CheckpointUndoFault(1)){if(!abortBoundary())goto fail;goto retryBoundary;}
    if(tick==30 && importing) {
        stage=2;
        /* Perturb immediately before restore, without advancing the rest of
           the world under those deliberately different random states. */
        for(i=0;i<17;i++){Rand_Next();rand();Rand_Float01();BtlScene_Rand();}
        memset(&arg,0,sizeof(arg));arg.kind=1;arg.dir.z=1;arg.scale=1;arg.life=3;arg.fade=0.7f;
        for(i=0;i<2;i++){dummy[i]=EftDisc_Create(&arg);if(!dummy[i])goto fail;}
        for(i=0;i<2;i++)BtlTask_Kill((BtlTask *)dummy[i]);
        if(!Port_CheckpointDiscBuildInitial((u32)&state,sizeof(state),(u32)&pool,sizeof(pool),(u32)rng) ||
           !rollbackProbe(&state,&pool,rng,map) ||
           !TagCheckpointDiscRestore(&state,&pool,rng,TagTeam_Count(),map))goto fail;
        if(tick==30 && importing && Port_CheckpointUndoFault(2)){if(!abortBoundary())goto fail;goto retryBoundary;}
    }
    if(tick>=30 && tick<=38) {
        stage=3;
        if(!TagCheckpointRoster_Tick(tick))goto fail;
        if(tick==30 && importing && Port_CheckpointUndoFault(3)){if(!abortBoundary())goto fail;goto retryBoundary;}
        if(!TagCheckpointStageRigid_Tick(tick))goto fail;
        if(tick==30 && importing && Port_CheckpointUndoFault(4)){if(!abortBoundary())goto fail;goto retryBoundary;}
        if(!TagCheckpointStageObjects_Tick(tick))goto fail;
        if(tick==30 && importing && Port_CheckpointUndoFault(5)){if(!abortBoundary())goto fail;goto retryBoundary;}
        Port_CheckpointSpeedAudit(tick,(u32)gEftSpdLine);
        Port_CheckpointGlowAudit(tick,(u32)gEftGlow);
        if(!TagCheckpointGlow_Tick(tick) || !Port_CheckpointAuraStep(tick-30,(u32)gEftAuraPool))goto fail;
        if(tick==30 && importing && Port_CheckpointUndoFault(6)){if(!abortBoundary())goto fail;goto retryBoundary;}
        if(tick==30 && importing && Port_CheckpointSourceTick()>30){
            unsigned sourceTick=Port_CheckpointSourceTick();
            if(!TagCheckpointDiscQueue_Capture(gEftDisc->mgr,(EftPTask *const *)map,count,&queue) ||
               !TagCheckpointTaskPool_Capture(list,map,150,&pool) || !rngWrite(rng) ||
               !Port_CheckpointDiscBuildStep(0,(u32)map,(u32)&queue,(u32)&pool,(u32)rng) ||
               !Port_CheckpointLiveBoundary(30,Battle_GetStage(),TagTeam_Count()))goto fail;
            if(Port_CheckpointUndoFault(7)){if(!abortBoundary())goto fail;goto retryBoundary;}
            if(!Port_CheckpointLaterCommit())goto fail;
            if(Port_CheckpointUndoFault(8)){if(!abortBoundary())goto fail;goto retryBoundary;}
            if(!continuation(sourceTick,map) || !Port_CheckpointUndoEnd(1))goto fail;
            laterApplied=1;
            return -1;
        }
        if(tick<=32 && !TagCheckpointEffectsAudit(tick,1))goto fail;
        for(i=0;i<count;i++)if(!map[i] || !map[i]->work || ((EftDisc *)map[i]->work)->age!=tick-26)goto fail;
        if(!TagCheckpointDiscQueue_Capture(gEftDisc->mgr,(EftPTask *const *)map,count,&queue) ||
           !TagCheckpointTaskPool_Capture(list,map,150,&pool) || !rngWrite(rng) ||
           !Port_CheckpointDiscBuildStep(tick-30,(u32)map,(u32)&queue,(u32)&pool,(u32)rng))goto fail;
        if(tick==30 && !Port_CheckpointLiveBoundary(tick,Battle_GetStage(),TagTeam_Count()))goto fail;
        if(tick==30 && importing){
            if(Port_CheckpointUndoFault(7)){if(!abortBoundary())goto fail;goto retryBoundary;}
            if(!Port_CheckpointUndoEnd(1))goto fail;
        }
        if(tick==38){if(!Port_CheckpointDiscBuildFinish() || !continuation(tick,map))goto fail;return 1;}
    }
    if(tick==39){stage=5;if(!TagCheckpointStageRigid_Tick(tick) || !TagCheckpointStageObjects_Tick(tick))goto fail;}
    if(tick==60 && !Port_CheckpointRosterTrace())goto fail;
    if(tick==120) {
        if(!TagCheckpointControl_Tick(tick))goto fail;
        if(!rngWrite(rng) || !Port_CheckpointRosterFinalRng((u32)rng))goto fail;
        if(!TagCheckpointRoster_Tick(tick))goto fail;
        if(!TagCheckpointStageObjects_Tick(tick))goto fail;
        stage=4;if(list->head || list->tail || !TagCheckpointTaskPool_Capture(list,map,150,&pool) || pool.active ||
           !TagCheckpointDiscQueue_Capture(gEftDisc->mgr,NULL,0,&queue))goto fail;
        for(i=0;i<count;i++)if(pool.order[i]!=count-1-i)goto fail;
        for(i=count;i<150;i++)if(pool.order[i]!=i)goto fail;
        seen=0;for(at=list->free;at;at=at->nextFree){if(++seen>150)goto fail;for(j=0;j<count;j++)if(at==map[j])freeSeen[j]++;}
        for(i=0;i<count;i++){
            if(freeSeen[i]!=1)goto fail;
            for(j=0;j<0x4c0;j++)if(((unsigned char *)map[i]->work)[j])goto fail;
        }
        if(!continuation(tick,map) || !Port_CheckpointLiveBoundary(tick,Battle_GetStage(),TagTeam_Count()))goto fail;Port_CheckpointDiscBuildReport(1,tick,stage);return 1;
    }
    if(!continuation(tick,map))goto fail;
    return -1;
fail:
    if(Port_CheckpointUndoActive() && !abortBoundary())Port_CheckpointDiscBuildReport(0,tick,8);
    failed=1;Port_CheckpointDiscBuildReport(0,tick,stage);return 0;
}
#endif
