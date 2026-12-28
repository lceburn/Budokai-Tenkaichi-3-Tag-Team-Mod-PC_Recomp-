/* Checked constructors in empty targets; live application is an opt-in local diagnostic. */
#ifdef PORT
#include "battle/tag_checkpoint_emitter_restore.h"
#include "battle/btl_scene.h"
#include "battle/tag_team.h"
#include "../../port/include/tag_checkpoint_emitter_bundle.h"
#include <string.h>
extern EftUPtclMgr *gEftPtcl;extern BtlTaskList *gEftPtclList;
extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Port_CheckpointEmitterRestoreEnabled(void),Port_CheckpointEmitterRestoreRngValid(u32);
extern s32 Port_CheckpointRngWrite(u32,u32,u32,u32),Port_CheckpointRngRead(u32,u32,u32,u32);
extern void Port_CheckpointEmitterRestoreReport(u32,u32,u32,u32),BtlTask_Kill(BtlTask *);
extern void Port_CheckpointEmitterRestoreFailure(u32,u32);
static void failure(void *user,unsigned stage,unsigned n){unsigned *observed=user;observed[0]=stage;observed[1]=n;Port_CheckpointEmitterRestoreFailure(stage,n);}
extern s32 TagCheckpointEmitterResourceForTask(BtlTask *,TcEmitterResource *,TcEmitterResourceContext *);
typedef struct Target {BtlTaskList list;BtlTask task[60];EftUPtclWork work[60];EftUPtclMgr manager;EftUPtcl particle[500];} Target;
static int validate(void *user,const unsigned char *p){(void)user;return Port_CheckpointEmitterRestoreRngValid((u32)p);}
static int save(void *user,unsigned char *p){(void)user;return gBtlScene && Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p);}
static int load(void *user,const unsigned char *p){(void)user;return gBtlScene && Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p);}
extern s32 Port_CheckpointEmitterBundleMode(void),Port_CheckpointEmitterResourcesMode(void);
extern s32 Port_CheckpointEmitterBundleTransfer(u32,u32,u32,u32),Battle_GetStage(void);
extern void Port_CheckpointEmitterBundleReport(u32,u32,u32,u32);
extern s32 TagCheckpointEmitterContext(unsigned,TcEmitterResourceContext *);
extern s32 TagCheckpointChargeGraph_Export(BtlTask *const *,unsigned),TagCheckpointChargeGraph_Restore(BtlTask *const *,unsigned,const u8 *);
/* Opt-in diagnostic only: reconstruct into the actual empty receiving pool.
   Parent charge tasks and sprite animation are deliberately not claimed here. */
extern s32 Port_CheckpointEmitterLiveEnabled(void);
extern s32 Port_CheckpointUndoRemember(u32,u32);
extern void Port_CheckpointEmitterLiveReport(u32,u32,u32,u32);
static int livePool(const TcEmitterBundle *bundle,const TcEmitterResourceContext *context){
    BtlTaskList *list=gEftPtclList,oldList;EftUPtclMgr *mgr=gEftPtcl,oldManager;
    BtlTask tasks[60],*made[60],*oldOut[60];EftUPtclWork work[60],*map[60];EftUPtcl particles[500];
    TcEmitter againEmitter;TcParticles again;unsigned char rng[2528],check[2528];
    unsigned observed[2]={0,0},i,stage=0;int ok=0,changed=0;
    TcEmitterRngOps ops={observed,validate,save,load,failure};
    if(!list || !mgr || !mgr->pool || list->head || list->tail || mgr->used || !save(NULL,rng))return 0;
    if(!Port_CheckpointUndoRemember((u32)list,sizeof(*list)) || !Port_CheckpointUndoRemember((u32)mgr,sizeof(*mgr)) || !Port_CheckpointUndoRemember((u32)list->tasks,sizeof(tasks)) || !Port_CheckpointUndoRemember((u32)list->work,sizeof(work)) || !Port_CheckpointUndoRemember((u32)mgr->pool,sizeof(particles)))return 0;
    oldList=*list;oldManager=*mgr;memcpy(tasks,list->tasks,sizeof(tasks));memcpy(work,list->work,sizeof(work));memcpy(particles,mgr->pool,sizeof(particles));
    for(i=0;i<60;i++)made[i]=(BtlTask *)1;memcpy(oldOut,made,sizeof(made));
    if(bundle->count){
    stage=1;if(TagCheckpointEmitterRestore(bundle->emitter,context,bundle->count,&bundle->particles,bundle->rng,&ops,made,1))goto done;
    stage=2;if(observed[1]!=1 || memcmp(&oldList,list,sizeof(oldList)) || memcmp(&oldManager,mgr,sizeof(oldManager)) || memcmp(tasks,list->tasks,sizeof(tasks)) || memcmp(work,list->work,sizeof(work)) || memcmp(particles,mgr->pool,sizeof(particles)) || memcmp(oldOut,made,sizeof(made)) || !save(NULL,check) || memcmp(rng,check,sizeof(rng)))goto done;
    }
    stage=3;if(!TagCheckpointEmitterRestore(bundle->emitter,context,bundle->count,&bundle->particles,bundle->rng,&ops,made,-1))goto done;changed=1;
    stage=4;for(i=0;i<bundle->count;i++){
        map[i]=made[i]->work;
        if(made[i]->list!=list || !TagCheckpointEmitter_Capture(context+i,bundle->emitter[i].resource.part,map[i],&againEmitter) || memcmp(bundle->emitter+i,&againEmitter,sizeof(againEmitter)))goto done;
    }
    stage=5;if(!TagCheckpointParticles_Capture(mgr,map,bundle->count,&again) || memcmp(&bundle->particles,&again,sizeof(again)) || !save(NULL,check) || memcmp(bundle->rng,check,sizeof(check)))goto done;
    stage=6;if(!TagCheckpointChargeGraph_Restore(made,bundle->count,bundle->rng))goto done;
    ok=1;
done:
    if(!ok){
        if(changed)for(i=0;i<bundle->count;i++)BtlTask_Kill(made[i]);
        memcpy(oldManager.pool,particles,sizeof(particles));*mgr=oldManager;
        memcpy(oldList.tasks,tasks,sizeof(tasks));memcpy(oldList.work,work,sizeof(work));*list=oldList;
        if(!load(NULL,rng))ok=0;
    }
    Port_CheckpointEmitterLiveReport(ok,bundle->count,bundle->particles.used,stage);return ok;
}
extern s32 TagCheckpointEmitterResourceReadOnly(BtlTask *,TcEmitterResource *,TcEmitterResourceContext *),TagCheckpointCurrentGraph(BtlTask *const *,unsigned);
extern s32 Port_CheckpointCurrentEmitters(u32,u32,u32,u32,u32,u32);
extern s32 TagCheckpointGlobalTasksEligible(void),TagCheckpointInspectGraph(BtlTask *const *,unsigned);
extern s32 Port_CheckpointInspectEmitters(u32,u32,u32,u32,u32,u32),Port_CheckpointRngInspect(u32,u32,u32,u32);
extern void Port_CheckpointEffectInspectReport(u32,u32,u32);
static int currentEffects(int inspect){
 TcEmitterBundle b;TcEmitterResources keys;TcEmitterResourceContext c[60];
 BtlTask *tasks[60],*p,*prev=NULL;EftUPtclWork *map[60];unsigned n=0,stage=0;int ok=0;
 if(!gEftPtclList || !gEftPtcl || !TagCheckpointGlobalTasksEligible())goto done;
 memset(&b,0,sizeof(b));memset(&keys,0,sizeof(keys));stage=1;
 for(p=gEftPtclList->head;p;prev=p,p=p->next){
  if(n>=60 || p->prev!=prev || p->list!=gEftPtclList ||
     !TagCheckpointEmitterResourceReadOnly(p,keys.key+n,c+n) ||
     !TagCheckpointEmitter_Capture(c+n,keys.key[n].part,p->work,b.emitter+n))goto done;
  tasks[n]=p;map[n++]=p->work;
 }
 stage=2;if(prev!=gEftPtclList->tail)goto done;b.count=keys.count=n;
 stage=3;if(!TagCheckpointParticles_Capture(gEftPtcl,map,n,&b.particles))goto done;
 stage=4;if(!(inspect?(gBtlScene && Port_CheckpointRngInspect((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)b.rng)):save(NULL,b.rng)))goto done;
 stage=5;if(!(inspect?TagCheckpointInspectGraph(tasks,n):TagCheckpointCurrentGraph(tasks,n)))goto done;
 stage=6;ok=inspect?Port_CheckpointInspectEmitters((u32)&keys,sizeof(keys),(u32)&b,sizeof(b),Battle_GetStage(),TagTeam_Count()):Port_CheckpointCurrentEmitters((u32)&keys,sizeof(keys),(u32)&b,sizeof(b),Battle_GetStage(),TagTeam_Count());
 done:if(inspect)Port_CheckpointEffectInspectReport(ok,stage,n);return ok;
}
int TagCheckpointCurrentEffects(void){return currentEffects(0);}
int TagCheckpointInspectEffects(void){return currentEffects(1);}
int TagCheckpointEmitterRestore_Probe(void){
    Target target,before;TcEmitterBundle bundle;TcEmitter againEm;TcEmitterResourceContext context[60];TcParticles again;
    EftUPtclWork *sourceMap[60],*map[60];BtlTask *p,*sourceTask[60],*made[60],*oldOut[60];
    BtlTaskList *originalList=gEftPtclList;EftUPtclMgr *originalManager=gEftPtcl;
    unsigned observed[2]={0,0};TcEmitterRngOps ops={observed,validate,save,load,failure};
    unsigned char originalRng[2528],checkRng[2528];unsigned n=0,i,stage=0;int ok=0,changed=0,mode=Port_CheckpointEmitterBundleMode();
    if(mode<0)return 0;
    if(!mode && (!Port_CheckpointEmitterRestoreEnabled() || Port_CheckpointEmitterResourcesMode()!=1))return 1;
    if(mode && mode!=Port_CheckpointEmitterResourcesMode())return 0;
    if(!originalList || !originalManager || sizeof(BtlTask)!=0x40 || sizeof(EftUPtclWork)!=0x250 || !save(NULL,originalRng))return 0;
    memset(&bundle,0,sizeof(bundle));
    if(mode==2){
        if(originalList->head || !Port_CheckpointEmitterBundleTransfer((u32)&bundle,sizeof(bundle),Battle_GetStage(),TagTeam_Count()))return 0;
        n=bundle.count;
        for(i=0;i<n;i++)if(!TagCheckpointEmitterContext(bundle.emitter[i].resource.actor,context+i))return 0;
    }else{
        for(p=originalList->head;p;p=p->next){
            TcEmitterResource key;if(n>=60 || !TagCheckpointEmitterResourceForTask(p,&key,context+n) || !TagCheckpointEmitter_Capture(context+n,key.part,p->work,bundle.emitter+n))return 0;
            sourceTask[n]=p;sourceMap[n++]=p->work;
        }
        bundle.count=n;
        if(!TagCheckpointParticles_Capture(originalManager,sourceMap,n,&bundle.particles) || !save(NULL,bundle.rng))return 0;
        if(mode && !Port_CheckpointEmitterBundleTransfer((u32)&bundle,sizeof(bundle),Battle_GetStage(),TagTeam_Count()))return 0;
        if(!TagCheckpointChargeGraph_Export(sourceTask,n))return 0;
    }
    if(mode==2 && Port_CheckpointEmitterLiveEnabled()){
        ok=livePool(&bundle,context);
        Port_CheckpointEmitterBundleReport(ok,mode,n,bundle.particles.used);return ok;
    }
    if(n<2)return 0;
    memset(&target,0,sizeof(target));memset(target.work,0xa5,sizeof(target.work));target.manager.pool=target.particle;target.manager.identity=originalManager->identity;target.manager.next=499;
    target.list.tasks=target.task;target.list.work=target.work;target.list.free=target.task+17;
    for(i=0;i<60;i++){
        unsigned slot=(17+7*i)%60;target.task[slot].index=slot;target.task[slot].list=&target.list;target.task[slot].work=target.work+slot;
        /* Separate assignments keep both pointer stores native four-byte wide. */
        target.task[slot].nextFree=NULL;
        if(i<59)target.task[slot].nextFree=target.task+(17+7*(i+1))%60;
    }
    for(i=0;i<60;i++)made[i]=(BtlTask *)1;memcpy(oldOut,made,sizeof(made));memcpy(&before,&target,sizeof(target));
    gEftPtcl=&target.manager;gEftPtclList=&target.list;
    stage=1;if(TagCheckpointEmitterRestore(bundle.emitter,context,n,&bundle.particles,bundle.rng,&ops,made,1))goto done;
    stage=2;if(observed[1]!=1 || memcmp(&before,&target,sizeof(target)))goto done;
    stage=3;if(memcmp(oldOut,made,sizeof(made)))goto done;
    stage=4;if(!save(NULL,checkRng) || memcmp(originalRng,checkRng,sizeof(originalRng)))goto done;
    stage=5;if(!TagCheckpointEmitterRestore(bundle.emitter,context,n,&bundle.particles,bundle.rng,&ops,made,-1))goto done;changed=1;
    stage=6;for(i=0;i<n;i++){
        map[i]=made[i]->work;
        if(!TagCheckpointEmitter_Capture(context+i,bundle.emitter[i].resource.part,map[i],&againEm) || memcmp(bundle.emitter+i,&againEm,sizeof(againEm)))goto done;
    }
    stage=7;if(!TagCheckpointParticles_Capture(&target.manager,map,n,&again) || memcmp(&bundle.particles,&again,sizeof(again)) || !save(NULL,checkRng) || memcmp(bundle.rng,checkRng,sizeof(bundle.rng)))goto done;
    ok=1;
done:
    if(changed)for(i=0;i<n;i++)BtlTask_Kill(made[i]);
    gEftPtcl=originalManager;gEftPtclList=originalList;
    if(!load(NULL,originalRng))ok=0;
    Port_CheckpointEmitterRestoreReport(ok,n,bundle.particles.used,stage);
    if(mode)Port_CheckpointEmitterBundleReport(ok,mode,n,bundle.particles.used);
    return ok;
}
#endif
