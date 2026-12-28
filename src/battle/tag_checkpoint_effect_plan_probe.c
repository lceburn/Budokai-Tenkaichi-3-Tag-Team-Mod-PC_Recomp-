/* Same-boundary combined effect capture. No native combined apply or transport. */
#ifdef PORT
#include "battle/eft_ae.h"
#include "battle/btl_scene.h"
#include "battle/tag_team.h"
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "battle/tag_checkpoint_emitter_native.h"
#include "battle/tag_checkpoint_particles_native.h"
#include "../../port/include/tag_checkpoint_effect_plan.h"
#include <string.h>
extern EftUPtclMgr *gEftPtcl;extern BtlTaskList *gEftPtclList;extern BtlScene *gBtlScene;
extern u32 gRandState[624];extern s32 gRandIndex;
extern int TagCheckpointImpactPoolCollect(const u32 *,TcImpactPool *);
extern int TagCheckpointEffectPlanGraph(BtlTask *const *,unsigned,u64,TcChargeGraph *);
extern int TagCheckpointEmitterResourceReadOnly(BtlTask *,TcEmitterResource *,TcEmitterResourceContext *);
extern s32 TagCheckpointGlobalTasksEligible(void),Port_CheckpointRngInspect(u32,u32,u32,u32);
extern s32 BtlCharApi_GetChara(s32),BtlCharApi_GetCostume(s32),Battle_GetStage(void);
extern s32 Port_CheckpointEffectPlanInspect(u32,u32,u32,u32,u32,u32);
extern void Port_CheckpointEffectPlanReport(u32,u32);
extern s32 Port_CheckpointCombinedImpactEnabled(void),Port_CheckpointEffectPlanDecode(u32,u32,u32,u32,u32,u32,u32,u32,u32);
extern void TagCheckpointCombinedImpactProbe(const TcChargeGraph *,const TcEmitterBundle *,const TcImpactPool *);
void TagCheckpointEffectsCombinedAudit(const u32 children[152]){
 TcImpactPool pool;TcEmitterBundle bundle;TcChargeGraph graph;BtlTask *tasks[60],*p,*previous=NULL;
 EftUPtclWork *work[60];TcEmitterResource key;TcEmitterResourceContext c;u32 identities[15][2];u64 external=0;unsigned n=0,i,j,stage=0;int ok=0;
 memset(&bundle,0,sizeof(bundle));
 if(!gEftPtclList || !gEftPtcl || !gBtlScene || !TagCheckpointGlobalTasksEligible())goto done;
 stage=1;if(!TagCheckpointImpactPoolCollect(children,&pool))goto done;
 for(i=0;i<pool.count;i++)for(j=0;j<80;j++)if(pool.parent[i].handle[j]){
  if(pool.parent[i].handle[j]>60)goto done;external|=1ull<<(pool.parent[i].handle[j]-1);
 }
 stage=2;for(p=gEftPtclList->head;p;previous=p,p=p->next){
  if(n>=60 || p->prev!=previous || (u32)p!=children[n])goto done;
  if(!TagCheckpointEmitterResourceReadOnly(p,&key,&c)){
   if(!TagCheckpointImpactEmitter_Identify(p->work,&key) || !TagCheckpointImpactEmitter_Context(key.actor,key.manager,&c))goto done;
  }
  stage=3;if(!TagCheckpointEmitter_Capture(&c,key.part,p->work,bundle.emitter+n))goto done;
  tasks[n]=p;work[n]=p->work;n++;
 }
 if(previous!=gEftPtclList->tail)goto done;bundle.count=n;
 stage=4;if(!TagCheckpointParticles_Capture(gEftPtcl,work,n,&bundle.particles))goto done;
 stage=5;if(!Port_CheckpointRngInspect((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)bundle.rng))goto done;
 stage=6;if(!TagCheckpointEffectPlanGraph(tasks,n,external,&graph))goto done;
 for(i=0;i<(unsigned)TagTeam_Count();i++){identities[i][0]=BtlCharApi_GetChara(i);identities[i][1]=BtlCharApi_GetCostume(i);}
 stage=7;ok=Port_CheckpointEffectPlanInspect((u32)&graph,(u32)&bundle,(u32)&pool,Battle_GetStage(),TagTeam_Count(),(u32)identities);
 if(ok && pool.count && Port_CheckpointCombinedImpactEnabled()){
  TcChargeGraph decodedGraph;TcEmitterBundle decodedBundle;TcImpactPool decodedPool;
  stage=8;ok=Port_CheckpointEffectPlanDecode((u32)&graph,(u32)&bundle,(u32)&pool,Battle_GetStage(),TagTeam_Count(),(u32)identities,(u32)&decodedGraph,(u32)&decodedBundle,(u32)&decodedPool);
  if(ok)TagCheckpointCombinedImpactProbe(&decodedGraph,&decodedBundle,&decodedPool);
 }
 done:Port_CheckpointEffectPlanReport(ok,stage);
}
#endif
