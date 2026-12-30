/* Local opt-in inspection at the end of Battle_Update, not a join entry point. */
#ifdef PORT
#include "battle/btl_scene.h"
#include "battle/eft_m.h"
#include "battle/stg_a.h"
#include "battle/stg_d.h"
#include "battle/tag_checkpoint_disc_describe.h"
#include <string.h>
#include "../../port/include/tag_checkpoint_control.h"
extern s32 Port_CheckpointFrameAuditBegin(u32);
extern void Port_CheckpointFrameAuditEnd(u32,u32,u32,u32);
extern s32 TagCheckpointRoster_Describe(u32 [15][8],unsigned *),TagCheckpointGlobalTasksEligible(void);
extern s32 Port_CheckpointStageInspect(u32,u32,u32,u32),Battle_GetStage(void);
extern u32 TagContact_CheckpointAddress(void);
extern s32 TagCheckpointInspectEffects(void);
extern void TagCheckpointImpactAudit(void);
extern s32 Port_CheckpointRosterInspect(u32,u32,u32),Port_CheckpointDiscsInspect(u32,u32,u32,u32,u32);
extern void *gStgNav;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Port_CheckpointBattlePlanEnabled(void),Port_CheckpointBattlePlanBegin(u32,u32,u32),Port_CheckpointBattlePlanControl(u32,u32);
extern s32 Port_CheckpointBattlePlanFinish(u32);
extern void Port_CheckpointWholeRelease(void),TagCheckpointWholeProbe(u32,u32,u32);
extern s32 Port_CheckpointRngInspect(u32,u32,u32,u32),TagTeam_CheckpointControl(TcControl *,s32),TagCheckpointGlowForBattleAudit(u32);
extern s32 TagCheckpointDiscBuild_FreshEnd(void);
void TagCheckpointBoundaryAudit(void){
 u32 roster[15][8],before[624],scene;unsigned actors=0,shots=0,mask=0;int index,audit=0,ancillary=0,unchanged;u8 random[2528];TcControl control;
 BtlTask *active[150];TcDiscQueue queue;TcTaskPool pool;
 extern int Port_CheckpointJoinWindow(void);
 extern int TagNet_PersistentFfa(void);
 if(!TagCheckpointDiscBuild_FreshEnd())return;
 /* The portable snapshot does not carry the speed-line lists. A live
    trail consumes one simulation rand() on every StepTrail. Keep the
    previous generation until these short-lived effects have drained. */
 if(TagNet_PersistentFfa() && gEftSpdLine &&
    (gEftSpdLine->trailCount || gEftSpdLine->streakCount ||
     gEftSpdLine->trailHead || gEftSpdLine->streakHead))return;
 /* The five-fighter preview creates all five aura tasks during warmup.
    A KO may briefly remove a task. Don't publish that transient roster. */
 extern int TagNet_FfaPostKo(void);
 if(TagNet_FfaPostKo() && gEftAuraPool && *(u32 *)gEftAuraPool==5){
  void **tasks=*(void ***)((u8 *)gEftAuraPool+0x490);
  if(!tasks)return;
  for(index=0;index<5;index++)if(!tasks[index])return;
 }
 if(Port_CheckpointJoinWindow() && !TagCheckpointGlobalTasksEligible())return;
 if(!Port_CheckpointFrameAuditBegin(gEftDisc && gEftDisc->mgr && gEftDisc->mgr->list && ((BtlTaskList *)gEftDisc->mgr->list)->head))return;
 if(!gBtlScene){Port_CheckpointFrameAuditEnd(0,0,0,1);return;}
 memcpy(before,gRandState,sizeof(before));index=gRandIndex;scene=gBtlScene->randState;
 if(TagCheckpointRoster_Describe(roster,&actors))mask|=1;
 if(gEftDisc && TagCheckpointDiscs_Describe(gEftDisc->mgr,NULL,active,&shots,&queue,&pool))mask|=2;
 if(Port_CheckpointBattlePlanEnabled() && (mask&1) &&
 Port_CheckpointRngInspect((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)random))
 audit=Port_CheckpointBattlePlanBegin(Battle_GetStage(),actors,(u32)random);
 if(audit)ancillary=TagTeam_CheckpointControl(&control,0) && Port_CheckpointBattlePlanControl((u32)&control,sizeof(control)) && TagCheckpointGlowForBattleAudit((u32)gEftAuraPool);
 /* Describing addresses alone does not establish payload support. */
 if((mask&1) && Port_CheckpointRosterInspect(actors,(u32)roster,TagContact_CheckpointAddress()))mask|=16;
 if((mask&3)==3 && Port_CheckpointDiscsInspect(shots,(u32)active,(u32)&queue,(u32)&pool,actors))mask|=32;
 if(gBtlStage && gStgRigid && Port_CheckpointStageInspect((u32)gBtlStage,Battle_GetStage(),(u32)gStgNav,(u32)gStgRigid))mask|=4;
 if(TagCheckpointGlobalTasksEligible())mask|=8;
 if((mask&8) && TagCheckpointInspectEffects())mask|=64;
 TagCheckpointImpactAudit();
 unchanged=index==gRandIndex && scene==gBtlScene->randState && !memcmp(before,gRandState,sizeof(before));
 if(audit && Port_CheckpointBattlePlanFinish(ancillary && unchanged && (mask&63)==63)){TagCheckpointWholeProbe(actors,(u32)roster,TagContact_CheckpointAddress());Port_CheckpointWholeRelease();}
 unchanged=index==gRandIndex && scene==gBtlScene->randState && !memcmp(before,gRandState,sizeof(before));
 Port_CheckpointFrameAuditEnd(mask,actors,shots,unchanged);
}
#endif
