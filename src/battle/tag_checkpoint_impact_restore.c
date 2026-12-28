/* Trusted-local empty-target reconstruction. Child tasks must already be local. */
#ifdef PORT
#include "battle/eft_ae.h"
#include "battle/btl_scene.h"
#include "battle/eft_v.h"
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "../../port/include/tag_checkpoint_impact_pool.h"
#include <string.h>
extern EftImpactMgr *gEftImpact;extern BtlTaskList *gEftImpactList;
extern void *gEftImpactClass[6];
extern EftVSet *EftImpact_GetSet(s32,u32);
extern BtlTask *BtlTaskList_AddTail(BtlTaskList *,BtlTaskCls *,void *);
extern void BtlTask_Kill(BtlTask *);
extern s32 Port_CheckpointImpactRestoreEnabled(void),Port_CheckpointImpactPoolValid(u32),Port_CheckpointImpactApply(u32,u32,u32,u32,u32,u32);
extern s32 Port_CheckpointImpactRngWrite(u32,u32,u32,u32),Port_CheckpointImpactRngRead(u32,u32,u32,u32);
extern u32 gRandState[624];extern s32 gRandIndex;extern BtlScene *gBtlScene;
static u64 hashBytes(u64 h,const void *v,unsigned bytes){const u8 *p=v;unsigned i;for(i=0;i<bytes;i++){h^=p[i];h*=1099511628211ull;}return h;}
int TagCheckpointImpactResource(unsigned actor,unsigned set,TcEmitterResourceContext *c,u32 hash[2]){
 u64 h;if(!TagCheckpointImpactEmitter_Context(actor,TC_EMITTER_IMPACT_BASE+set,c))return 0;
 h=hashBytes(14695981039346656037ull,c->set->head,sizeof(*c->set->head));
 h=hashBytes(h,c->set->parts,c->set->head->nParts*sizeof(*c->set->parts));hash[0]=h;hash[1]=h>>32;return 1;
}
int TagCheckpointImpactRestore(const TcImpactPool *s,const u32 children[152],BtlTask **out,int fault){
 BtlTaskList oldList,*list=gEftImpactList;BtlTask *made[30],*map[30];EftImpactInit arg;
 u8 oldTasks[30*0x40],oldWork[30*0x560],rng[2528];s32 counts[2];unsigned i,j,n=0,freeId;TcEmitterResourceContext c;u32 hash[2];
 if(!Port_CheckpointImpactRestoreEnabled() || !s || !children || !out || !gEftImpact || !list || !list->tasks || !list->work || list->head || list->tail ||
    gEftImpact->count[0] || gEftImpact->count[1] || !gBtlScene || sizeof(BtlTask)!=64 || sizeof(EftImpactWork)!=0x560 || !Port_CheckpointImpactPoolValid((u32)s))return 0;
 for(i=0;i<152;i++)if(children[i])for(j=0;j<i;j++)if(children[i]==children[j])return 0;
 for(i=0;i<s->count;i++){
  const TcImpact *p=s->parent+i;
  if(!TagCheckpointImpactResource(p->actor,p->set,&c,hash) || memcmp(hash,p->hash,8) || (void *)EftImpact_GetSet(p->group,p->id)!=(void *)c.set)return 0;
  for(j=0;j<80;j++)if(p->handle[j] && !children[p->handle[j]-1])return 0;
 }
 /* Validate every free slot and complete free chain before allocating. */
 {BtlTask *p;unsigned seen[30]={0},total=0;
  for(i=0;i<30;i++)if(list->tasks[i].index!=i || list->tasks[i].list!=list || list->tasks[i].work!=(u8 *)list->work+i*0x560 || list->tasks[i].child)return 0;
  for(p=list->free;p;p=p->nextFree){for(i=0;i<30;i++)if(p==list->tasks+i)break;if(i==30 || seen[i]++ || ++total>30)return 0;}
  if(total!=30)return 0;
 }
 if(!Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)rng))return 0;
 oldList=*list;memcpy(oldTasks,list->tasks,sizeof(oldTasks));memcpy(oldWork,list->work,sizeof(oldWork));memcpy(counts,gEftImpact->count,8);
 for(i=0;i<s->count;i++){
  const TcImpact *p=s->parent+i;if(fault==(int)n)goto fail;
  memset(&arg,0,sizeof(arg));arg.group=p->group;arg.scale=1.0f;arg.arg.id=p->id;arg.arg.objId=p->actor;
  memcpy(&arg.arg.dir,p->vector,16);memcpy(&arg.arg.pos,p->vector+4,16);
  made[n]=BtlTaskList_AddTail(list,(BtlTaskCls *)gEftImpactClass,&arg);if(!made[n])goto fail;n++;
 }
 if(fault==(int)n)goto fail;
 for(i=0;i<n;i++){
  EftImpactWork *w=made[i]->work;const TcImpact *p=s->parent+i;
  if(!TagCheckpointImpactResource(p->actor,p->set,&c,hash) || (void *)w->set!=(void *)c.set ||
     !Port_CheckpointImpactApply((u32)p,(u32)made[i],(u32)w,(u32)c.set,(u32)gEftImpactClass,(u32)children))goto fail;
  if(fault==100+(int)i)goto fail;
  map[i]=made[i];
 }
 freeId=n;
 for(i=0;i<30;i++){for(j=0;j<n;j++)if(made[j]==list->tasks+i)break;if(j==n)map[freeId++]=list->tasks+i;}
 if(freeId!=30 || gEftImpact->count[0]!=(s32)s->group[0] || gEftImpact->count[1]!=(s32)s->group[1])goto fail;
 for(i=0;i<n;i++){BtlTask *t=map[i];t->prev=i?map[i-1]:NULL;t->next=i+1<n?map[i+1]:NULL;t->nextFree=NULL;}
 for(i=n;i<30;i++)map[s->order[i]]->nextFree=i+1<30?map[s->order[i+1]]:NULL;
 list->head=n?map[0]:NULL;list->tail=n?map[n-1]:NULL;list->free=n<30?map[s->order[n]]:NULL;
 if(!Port_CheckpointImpactRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)rng))goto fail;
 memcpy(out,map,sizeof(map));return 1;
fail:
 for(i=0;i<n;i++){memset((u8 *)made[i]->work+0x24,0,0x140);BtlTask_Kill(made[i]);}
 memcpy(list->tasks,oldTasks,sizeof(oldTasks));memcpy(list->work,oldWork,sizeof(oldWork));*list=oldList;memcpy(gEftImpact->count,counts,8);
 Port_CheckpointImpactRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)rng);return 0;
}
#endif
