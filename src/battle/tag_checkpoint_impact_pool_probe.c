#ifdef PORT
#include "battle/eft_ae.h"
#include "battle/btl_scene.h"
#include "battle/eft_v.h"
#include "battle/eft_aa.h"
#include "battle/eft_z.h"
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "../../port/include/tag_checkpoint_impact_pool.h"
#include <string.h>
extern EftImpactMgr *gEftImpact;extern BtlTaskList *gEftImpactList,*gEftPtclList,*gEftAnimPartList;
extern void *gEftImpactClass[6];extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Port_CheckpointImpactRestoreEnabled(void),Port_CheckpointImpactCapture(u32,u32,u32,u32,u32,u32,u32,u32,u32),Port_CheckpointImpactPoolValid(u32),Port_CheckpointImpactPoolEqual(u32,u32);
extern s32 Port_CheckpointImpactRngWrite(u32,u32,u32,u32);
extern void Port_CheckpointImpactRestoreReport(u32,u32,u32);
extern int TagCheckpointImpactResource(unsigned,unsigned,TcEmitterResourceContext *,u32 *);
extern int TagCheckpointImpactRestore(const TcImpactPool *,const u32 *,BtlTask **,int);
typedef struct Target {EftImpactMgr manager;BtlTaskList list;BtlTask tasks[30];EftImpactWork work[30];} Target;
int TagCheckpointImpactPoolCollect(const u32 *children,TcImpactPool *out){
 TcImpactPool s;BtlTask *logical[30],*p,*prev=NULL;BtlTaskList *l=gEftImpactList;unsigned i,j,n=0,freeId;u32 hash[2];TcEmitterResourceContext c;
 if(!out || !l || !l->tasks || !l->work || !gEftImpact)return 0;memset(&s,0,sizeof(s));
 for(i=0;i<30;i++)if(l->tasks[i].index!=i || l->tasks[i].list!=l || l->tasks[i].work!=(u8 *)l->work+i*0x560 || l->tasks[i].child)return 0;
 for(p=l->head;p;prev=p,p=p->next){
  EftImpactWork *w=p->work;
  if(n>=30 || p->prev!=prev || p->list!=l || p->nextFree || (void *)p->cls!=gEftImpactClass)return 0;
  for(j=0;j<30;j++)if(p==l->tasks+j)break;if(j==30)return 0;
  for(i=0;i<14;i++)if(TagCheckpointImpactResource(w->objId,i,&c,hash) && (void *)c.set==(void *)w->set)break;
  if(i==14 || !Port_CheckpointImpactCapture((u32)p,(u32)w,w->objId,i,(u32)c.set,(u32)gEftImpactClass,(u32)children,(u32)hash,(u32)&s.parent[n]))return 0;
  logical[n]=p;s.order[n]=n;s.group[s.parent[n].group]++;n++;
 }
 if(prev!=l->tail)return 0;s.count=n;freeId=n;
 for(i=0;i<30;i++){for(j=0;j<n;j++)if(logical[j]==l->tasks+i)break;if(j==n)logical[freeId++]=l->tasks+i;}
 if(freeId!=30)return 0;
 for(p=l->free;p;p=p->nextFree){for(i=s.count;i<30;i++)if(logical[i]==p)break;if(i==30 || n>=30)return 0;s.order[n++]=i;}
 if(n!=30 || gEftImpact->count[0]!=(s32)s.group[0] || gEftImpact->count[1]!=(s32)s.group[1] || !Port_CheckpointImpactPoolValid((u32)&s))return 0;
 *out=s;return 1;
}
static u64 hashBytes(u64 h,const void *p,unsigned n){const u8 *s=p;unsigned i;for(i=0;i<n;i++){h^=s[i];h*=1099511628211ull;}return h;}
static u64 childHash(void){
 BtlTaskList *list[3]={gEftPtclList,gEftAnimPartList,gEftBillList};unsigned stride[3]={sizeof(EftUPtclWork),sizeof(EftAnimPart),sizeof(EftBill)},k;BtlTask *p;u64 h=14695981039346656037ull;
 for(k=0;k<3;k++)for(p=list[k]->head;p;p=p->next){h=hashBytes(h,p,64);h=hashBytes(h,p->work,stride[k]);}return h;
}
void TagCheckpointImpactPoolProbe(const u32 children[152]){
 Target target,before;TcImpactPool source,again;EftImpactMgr *originalManager=gEftImpact;BtlTaskList *originalList=gEftImpactList;
 BtlTask *made[30],*oldOut[30];u8 rng[2528],after[2528];u64 childrenBefore;unsigned i,slot,stage=0;int ok=0,changed=0;
 if(!Port_CheckpointImpactRestoreEnabled() || !TagCheckpointImpactPoolCollect(children,&source) || !source.count)return;
 childrenBefore=childHash();
 if(!gBtlScene || !Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)rng))goto done;
 memset(&target,0,sizeof(target));memcpy(&target.manager,originalManager,sizeof(target.manager));target.manager.count[0]=target.manager.count[1]=0;
 memset(target.work,0xa5,sizeof(target.work));target.list.tasks=target.tasks;target.list.work=target.work;target.list.free=target.tasks+17;
 for(i=0;i<30;i++){slot=(17+7*i)%30;target.tasks[slot].index=slot;target.tasks[slot].list=&target.list;target.tasks[slot].work=target.work+slot;
  target.tasks[slot].nextFree=NULL;if(i<29)target.tasks[slot].nextFree=target.tasks+(17+7*(i+1))%30;}
 for(i=0;i<30;i++)made[i]=(BtlTask *)1;memcpy(oldOut,made,sizeof(made));memcpy(&before,&target,sizeof(target));
 gEftImpact=&target.manager;gEftImpactList=&target.list;
 stage=1;if(TagCheckpointImpactRestore(&source,children,made,1) || memcmp(&before,&target,sizeof(target)) || memcmp(oldOut,made,sizeof(made)))goto done;
 stage=2;if(TagCheckpointImpactRestore(&source,children,made,100) || memcmp(&before,&target,sizeof(target)) || memcmp(oldOut,made,sizeof(made)))goto done;
 stage=3;if(!TagCheckpointImpactRestore(&source,children,made,-1))goto done;changed=1;
 stage=4;if(!TagCheckpointImpactPoolCollect(children,&again) || !Port_CheckpointImpactPoolEqual((u32)&source,(u32)&again))goto done;
 stage=5;if(!Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)after) || memcmp(rng,after,sizeof(rng)) || childHash()!=childrenBefore)goto done;
 ok=1;
 done:if(changed)for(i=0;i<source.count;i++){memset((u8 *)made[i]->work+0x24,0,0x140);BtlTask_Kill(made[i]);}
 gEftImpact=originalManager;gEftImpactList=originalList;
 if(childHash()!=childrenBefore)ok=0;
 if(ok && (!Port_CheckpointImpactRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)after) || memcmp(rng,after,sizeof(rng))))ok=0;
 Port_CheckpointImpactRestoreReport(ok,source.count,stage);
}
#endif
