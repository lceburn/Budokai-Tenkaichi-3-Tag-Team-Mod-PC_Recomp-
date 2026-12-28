/* General-boundary local inspection only. No allocation, mutation or publication. */
#ifdef PORT
#include "battle/btl_scene.h"
#include "battle/eft_ae.h"
#include "battle/eft_aa.h"
#include "battle/eft_z.h"
#include "battle/eft_v.h"
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include <string.h>
extern EftImpactMgr *gEftImpact;
extern BtlTaskList *gEftImpactList,*gEftPtclList,*gEftAnimPartList;
extern void *gEftImpactClass[6],*gEftPtclClass[6],*gEftAnimPartClass[6],*D_002C40F0[6];
extern s32 Port_CheckpointImpactInspect(u32,u32,u32,u32,u32,u32,u32,u32);
extern void Port_CheckpointImpactReport(u32,u32,u32);
extern void TagCheckpointImpactPoolProbe(const u32 *),TagCheckpointEffectsCombinedAudit(const u32 *);
extern s32 Port_CheckpointEffectPlanEnabled(void);
static int children(BtlTaskList *l,const void *cls,unsigned cap,unsigned stride,u32 *map){
 BtlTask *p,*prev=NULL;unsigned n=0,j;
 if(!l || !l->tasks || !l->work)return 0;
 for(p=l->head;p;prev=p,p=p->next){
  if(n>=cap || p->list!=l || p->prev!=prev || (void *)p->cls!=cls || p->child)return 0;
  for(j=0;j<cap;j++)if(p==l->tasks+j)break;
  if(j==cap || p->index!=j || p->work!=(u8 *)l->work+j*stride)return 0;
  map[n++]=(u32)p;
 }
 return prev==l->tail;
}
static u64 hashBytes(u64 h,const void *data,unsigned size){const u8 *p=data;unsigned i;for(i=0;i<size;i++){h^=p[i];h*=1099511628211ull;}return h;}
void TagCheckpointImpactAudit(void){
 BtlTask *p,*prev=NULL;u32 map[152]={0},fingerprint[2];unsigned n=0,j,i,group[2]={0,0},stage=0;int ok=0;
 if(sizeof(BtlTask)!=0x40 || sizeof(EftImpactWork)!=0x560 || !gEftImpact || !gEftImpactList || !gEftImpactList->tasks || !gEftImpactList->work)goto done;
 stage=1;if(!children(gEftPtclList,gEftPtclClass,60,sizeof(EftUPtclWork),map) ||
  !children(gEftAnimPartList,gEftAnimPartClass,32,sizeof(EftAnimPart),map+60) ||
  !children(gEftBillList,D_002C40F0,60,sizeof(EftBill),map+92))goto done;
 for(p=gEftImpactList->head;p;prev=p,p=p->next){
  EftImpactWork *w;TcEmitterResourceContext c;u64 h;
  stage=2;if(n>=30 || p->list!=gEftImpactList || p->prev!=prev || (void *)p->cls!=gEftImpactClass)goto done;
  for(j=0;j<30;j++)if(p==gEftImpactList->tasks+j)break;
  if(j==30 || p->index!=j || p->work!=(u8 *)gEftImpactList->work+j*0x560)goto done;
  w=p->work;if(w->group>1)goto done;
  stage=3;for(i=0;i<14;i++)if(TagCheckpointImpactEmitter_Context(w->objId,TC_EMITTER_IMPACT_BASE+i,&c) && (void *)c.set==(void *)w->set)break;
  if(i==14)goto done;
  h=hashBytes(14695981039346656037ull,c.set->head,sizeof(*c.set->head));
  h=hashBytes(h,c.set->parts,c.set->head->nParts*sizeof(*c.set->parts));fingerprint[0]=h;fingerprint[1]=h>>32;
  stage=4;if(!Port_CheckpointImpactInspect((u32)p,(u32)w,w->objId,i,(u32)c.set,(u32)gEftImpactClass,(u32)map,(u32)fingerprint))goto done;
  group[w->group]++;n++;
 }
 stage=5;if(prev!=gEftImpactList->tail || gEftImpact->count[0]!=(s32)group[0] || gEftImpact->count[1]!=(s32)group[1])goto done;ok=1;
 done:Port_CheckpointImpactReport(ok,stage,n);if(ok && n)TagCheckpointImpactPoolProbe(map);if(ok && Port_CheckpointEffectPlanEnabled())TagCheckpointEffectsCombinedAudit(map);
}
#endif
