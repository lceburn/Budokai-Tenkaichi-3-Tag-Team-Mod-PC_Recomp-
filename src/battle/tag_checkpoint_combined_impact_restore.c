/* Quarantined combined-effect factory. Initially impact-only graphs.
   No room entry point, camera switch, admission or source-world replacement. */
#ifdef PORT
#include "battle/tag_checkpoint_emitter_restore.h"
#include "battle/btl_scene.h"
#include "battle/eft_v.h"
#include "../../port/include/tag_checkpoint_effect_plan.h"
#include <string.h>
extern EftUPtclMgr *gEftPtcl;extern BtlTaskList *gEftPtclList,*gEftImpactList;
extern EftImpactMgr *gEftImpact;extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern int TagCheckpointImpactRestore(const TcImpactPool *,const u32 *,BtlTask **,int);
extern int TagCheckpointImpactPoolCollect(const u32 *,TcImpactPool *);
extern int TagCheckpointImpactResource(unsigned,unsigned,TcEmitterResourceContext *,u32 *);
extern EftVSet *EftImpact_GetSet(s32,u32);
extern s32 Port_CheckpointCombinedImpactValid(u32,u32,u32),Port_CheckpointEmitterRestoreRngValid(u32);
extern s32 Port_CheckpointImpactRngWrite(u32,u32,u32,u32),Port_CheckpointImpactRngRead(u32,u32,u32,u32);
extern s32 Port_CheckpointImpactEmitterEqual(u32,u32),Port_CheckpointImpactParticlesEqual(u32,u32),Port_CheckpointImpactPoolEqual(u32,u32);
extern void Port_CheckpointCombinedImpactReport(u32,u32,u32,u32,u32);
extern void BtlTask_Kill(BtlTask *);
static int valid(void *u,const unsigned char *p){return Port_CheckpointEmitterRestoreRngValid((u32)p);}
static int save(void *u,unsigned char *p){return gBtlScene && Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p);}
static int load(void *u,const unsigned char *p){return gBtlScene && Port_CheckpointImpactRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p);}
typedef struct EBackup {EftUPtclMgr manager;BtlTaskList list;BtlTask tasks[60];EftUPtclWork work[60];EftUPtcl particles[500];} EBackup;
typedef struct IBackup {s32 count[2];BtlTaskList list;BtlTask tasks[30];EftImpactWork work[30];} IBackup;
static int apply(const TcChargeGraph *graph,const TcEmitterBundle *e,const TcImpactPool *pool,BtlTask **outE,BtlTask **outI,int fault){
 EBackup eb;IBackup ib;TcEmitterResourceContext contexts[60],c;TcEmitterLocalResource resource;
 TcEmitterRngOps ops={NULL,valid,save,load,NULL};BtlTask *madeE[60],*madeI[30];u32 children[152]={0},hash[2];u8 rng[2528];unsigned i;
 if(!outE || !outI || !Port_CheckpointCombinedImpactValid((u32)graph,(u32)e,(u32)pool) ||
    !gEftPtcl || !gEftPtcl->pool || !gEftPtclList || !gEftPtclList->tasks || !gEftPtclList->work || gEftPtclList->head || gEftPtclList->tail || gEftPtcl->used ||
    !gEftImpact || !gEftImpactList || !gEftImpactList->tasks || !gEftImpactList->work || gEftImpactList->head || gEftImpactList->tail || gEftImpact->count[0] || gEftImpact->count[1])return 0;
 for(i=0;i<e->count;i++)if(!TagCheckpointImpactEmitter_Context(e->emitter[i].resource.actor,e->emitter[i].resource.manager,contexts+i) ||
    !TagCheckpointEmitterResource_Resolve(contexts+i,&e->emitter[i].resource,&resource))return 0;
 for(i=0;i<pool->count;i++){const TcImpact *p=pool->parent+i;if(!TagCheckpointImpactResource(p->actor,p->set,&c,hash) ||
   memcmp(hash,p->hash,8) || (void *)EftImpact_GetSet(p->group,p->id)!=(void *)c.set)return 0;}
 if(!save(NULL,rng))return 0;
 eb.manager=*gEftPtcl;eb.list=*gEftPtclList;memcpy(eb.tasks,eb.list.tasks,sizeof(eb.tasks));memcpy(eb.work,eb.list.work,sizeof(eb.work));memcpy(eb.particles,eb.manager.pool,sizeof(eb.particles));
 memcpy(ib.count,gEftImpact->count,8);ib.list=*gEftImpactList;memcpy(ib.tasks,ib.list.tasks,sizeof(ib.tasks));memcpy(ib.work,ib.list.work,sizeof(ib.work));
 if(!TagCheckpointEmitterRestore(e->emitter,contexts,e->count,&e->particles,e->rng,&ops,madeE,-1))goto fail;
 if(fault==1)goto fail;
 for(i=0;i<e->count;i++)children[i]=(u32)madeE[i];
 if(!TagCheckpointImpactRestore(pool,children,madeI,-1) || fault==2)goto fail;
 if(!load(NULL,e->rng))goto fail;
 for(i=0;i<e->count;i++)outE[i]=madeE[i];memcpy(outI,madeI,sizeof(madeI));return 1;
 fail:
 while(gEftImpactList->head){BtlTask *p=gEftImpactList->head;memset((u8 *)p->work+0x24,0,0x140);BtlTask_Kill(p);}
 while(gEftPtclList->head)BtlTask_Kill(gEftPtclList->head);
 memcpy(eb.manager.pool,eb.particles,sizeof(eb.particles));*gEftPtcl=eb.manager;memcpy(eb.list.tasks,eb.tasks,sizeof(eb.tasks));memcpy(eb.list.work,eb.work,sizeof(eb.work));*gEftPtclList=eb.list;
 memcpy(gEftImpact->count,ib.count,8);memcpy(ib.list.tasks,ib.tasks,sizeof(ib.tasks));memcpy(ib.list.work,ib.work,sizeof(ib.work));*gEftImpactList=ib.list;load(NULL,rng);return 0;
}
/* Trusted local resource preflight, before the whole-plan transaction writes. */
int TagCheckpointImpactEffectsPreflight(const TcChargeGraph *g,const TcEmitterBundle *e,const TcImpactPool *p){
 TcEmitterResourceContext c;TcEmitterLocalResource r;u32 h[2];unsigned i;
 if(!Port_CheckpointCombinedImpactValid((u32)g,(u32)e,(u32)p))return 0;
 for(i=0;i<e->count;i++)if(!TagCheckpointImpactEmitter_Context(e->emitter[i].resource.actor,e->emitter[i].resource.manager,&c) ||
 !TagCheckpointEmitterResource_Resolve(&c,&e->emitter[i].resource,&r))return 0;
 for(i=0;i<p->count;i++)if(!TagCheckpointImpactResource(p->parent[i].actor,p->parent[i].set,&c,h) ||
 memcmp(h,p->parent[i].hash,8) || (void *)EftImpact_GetSet(p->parent[i].group,p->parent[i].id)!=(void *)c.set)return 0;
 return 1;
}
int TagCheckpointImpactEffectsApply(const TcChargeGraph *g,const TcEmitterBundle *e,const TcImpactPool *p,BtlTask **emitters,BtlTask **parents){
 return apply(g,e,p,emitters,parents,-1);
}
int TagCheckpointImpactEffectsVerify(const TcEmitterBundle *e,const TcImpactPool *pool,BtlTask *const *map){
 EftUPtclWork *work[60];TcEmitterResourceContext c;TcEmitter emitter;TcParticles particles;TcImpactPool parents;u32 children[152]={0};unsigned i;
 for(i=0;i<e->count;i++){
  if(!map[i] || !TagCheckpointImpactEmitter_Context(e->emitter[i].resource.actor,e->emitter[i].resource.manager,&c) ||
  !TagCheckpointEmitter_Capture(&c,e->emitter[i].resource.part,map[i]->work,&emitter) ||
  !Port_CheckpointImpactEmitterEqual((u32)&emitter,(u32)&e->emitter[i]))return 0;
  work[i]=map[i]->work;children[i]=(u32)map[i];
 }
 return TagCheckpointParticles_Capture(gEftPtcl,work,e->count,&particles) &&
 Port_CheckpointImpactParticlesEqual((u32)&particles,(u32)&e->particles) &&
 TagCheckpointImpactPoolCollect(children,&parents) && Port_CheckpointImpactPoolEqual((u32)&parents,(u32)pool);
}
typedef struct Target {EftUPtclMgr em;BtlTaskList el;BtlTask et[60];EftUPtclWork ew[60];EftUPtcl particles[500];EftImpactMgr im;BtlTaskList il;BtlTask it[30];EftImpactWork iw[30];} Target;
static u64 hashBytes(u64 h,const void *p,unsigned bytes){const u8 *s=p;unsigned i;for(i=0;i<bytes;i++){h^=s[i];h*=1099511628211ull;}return h;}
static u64 sourceHash(BtlTaskList *e,BtlTaskList *i,EftUPtclMgr *m,EftImpactMgr *im){
 u64 h=14695981039346656037ull;
 h=hashBytes(h,e,sizeof(*e));h=hashBytes(h,e->tasks,60*64);h=hashBytes(h,e->work,60*sizeof(EftUPtclWork));
 h=hashBytes(h,i,sizeof(*i));h=hashBytes(h,i->tasks,30*64);h=hashBytes(h,i->work,30*sizeof(EftImpactWork));
 h=hashBytes(h,m,sizeof(*m));h=hashBytes(h,m->pool,500*sizeof(EftUPtcl));return hashBytes(h,im,sizeof(*im));
}
void TagCheckpointCombinedImpactProbe(const TcChargeGraph *graph,const TcEmitterBundle *e,const TcImpactPool *pool){
 Target target,before;EftUPtclMgr *oldE=gEftPtcl;EftImpactMgr *oldI=gEftImpact;BtlTaskList *oldEL=gEftPtclList,*oldIL=gEftImpactList;
 BtlTask *madeE[60],*madeI[30],*priorE[60],*priorI[30];EftUPtclWork *emitterMap[60];TcEmitterResourceContext c;TcEmitter againEmitter;TcParticles againParticles;TcImpactPool againPool;
 u32 children[152]={0};u8 rng[2528],after[2528];u64 original;unsigned i,slot,stage=0;int ok=0,swapped=0;
 if(!oldE || !oldI || !oldEL || !oldIL || !oldE->pool || !Port_CheckpointCombinedImpactValid((u32)graph,(u32)e,(u32)pool) || !pool->count)return;
 original=sourceHash(oldEL,oldIL,oldE,oldI);
 if(!save(NULL,rng))goto done;
 memset(&target,0,sizeof(target));target.em.pool=target.particles;target.em.identity=oldE->identity;target.em.next=499;
 memcpy(&target.im,oldI,sizeof(target.im));target.im.count[0]=target.im.count[1]=0;
 memset(target.ew,0xa5,sizeof(target.ew));memset(target.iw,0xa5,sizeof(target.iw));
 target.el.tasks=target.et;target.el.work=target.ew;target.el.free=target.et+17;
 for(i=0;i<60;i++){slot=(17+7*i)%60;target.et[slot].index=slot;target.et[slot].list=&target.el;target.et[slot].work=target.ew+slot;target.et[slot].nextFree=NULL;if(i<59)target.et[slot].nextFree=target.et+(17+7*(i+1))%60;}
 target.il.tasks=target.it;target.il.work=target.iw;target.il.free=target.it+17;
 for(i=0;i<30;i++){slot=(17+7*i)%30;target.it[slot].index=slot;target.it[slot].list=&target.il;target.it[slot].work=target.iw+slot;target.it[slot].nextFree=NULL;if(i<29)target.it[slot].nextFree=target.it+(17+7*(i+1))%30;}
 for(i=0;i<60;i++)madeE[i]=(BtlTask *)1;for(i=0;i<30;i++)madeI[i]=(BtlTask *)1;
 memcpy(priorE,madeE,sizeof(madeE));memcpy(priorI,madeI,sizeof(madeI));memcpy(&before,&target,sizeof(target));
 gEftPtcl=&target.em;gEftPtclList=&target.el;gEftImpact=&target.im;gEftImpactList=&target.il;swapped=1;
 stage=1;if(apply(graph,e,pool,madeE,madeI,1) || memcmp(&before,&target,sizeof(target)) || memcmp(priorE,madeE,sizeof(madeE)) || memcmp(priorI,madeI,sizeof(madeI)))goto done;
 stage=2;if(apply(graph,e,pool,madeE,madeI,2) || memcmp(&before,&target,sizeof(target)) || memcmp(priorE,madeE,sizeof(madeE)) || memcmp(priorI,madeI,sizeof(madeI)))goto done;
 stage=3;if(!apply(graph,e,pool,madeE,madeI,-1))goto done;
 stage=4;for(i=0;i<e->count;i++){
  if(madeE[i]==oldEL->tasks+madeE[i]->index)goto done;
  if(!TagCheckpointImpactEmitter_Context(e->emitter[i].resource.actor,e->emitter[i].resource.manager,&c) ||
    !TagCheckpointEmitter_Capture(&c,e->emitter[i].resource.part,madeE[i]->work,&againEmitter) ||
    !Port_CheckpointImpactEmitterEqual((u32)&againEmitter,(u32)&e->emitter[i]))goto done;
  emitterMap[i]=madeE[i]->work;children[i]=(u32)madeE[i];
 }
 stage=5;if(!TagCheckpointParticles_Capture(gEftPtcl,emitterMap,e->count,&againParticles) ||
  !Port_CheckpointImpactParticlesEqual((u32)&againParticles,(u32)&e->particles) ||
  !TagCheckpointImpactPoolCollect(children,&againPool) ||
  !Port_CheckpointImpactPoolEqual((u32)&againPool,(u32)pool))goto done;
 stage=6;if(!save(NULL,after) || memcmp(after,e->rng,sizeof(after)))goto done;ok=1;
 done:
 if(swapped){
  while(gEftImpactList->head){BtlTask *p=gEftImpactList->head;memset((u8 *)p->work+0x24,0,0x140);BtlTask_Kill(p);}
  while(gEftPtclList->head)BtlTask_Kill(gEftPtclList->head);
 }
 gEftPtcl=oldE;gEftPtclList=oldEL;gEftImpact=oldI;gEftImpactList=oldIL;
 if(stage && !load(NULL,rng))ok=0;
 if(sourceHash(oldEL,oldIL,oldE,oldI)!=original)ok=0;
 Port_CheckpointCombinedImpactReport(ok,pool->count,e->count,e->particles.used,stage);
}
#endif
