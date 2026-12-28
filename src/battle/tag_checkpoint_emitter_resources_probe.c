/* Read-only resource-key experiment. No emitter constructor or restore. */
#ifdef PORT
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "battle/eft_ae.h"
#include "battle/eft_r.h"
#include "battle/tag_team.h"
#include <string.h>
extern BtlTaskList *gEftPtclList;extern void *gEftPtclClass[6];extern EftRClass gEftBlastChargeClass;
extern void *EftChar_GetList(s32,s32);
extern s32 BtlCharApi_GetChara(s32),BtlCharApi_GetCostume(s32),Battle_GetStage(void);
extern s32 Port_CheckpointEmitterResourcesMode(void),Port_CheckpointEmitterResourcesTransfer(u32,u32,u32,u32);
extern void Port_CheckpointEmitterResourcesReport(u32,u32,u32,u32);
extern s32 TagCheckpointEmitter_Probe(const TcEmitterResourceContext *,unsigned,EftUPtclWork *);
static int context(unsigned actor,TcEmitterResourceContext *c,BtlTaskList **list){
    BtlTaskList *l;EftRMgr *m;
    if(actor>=15 || !(l=EftChar_GetList(actor,3)) || !l->parent || !(m=l->parent->work) || !m->set)return 0;
    c->actor=actor;c->chara=BtlCharApi_GetChara(actor);c->costume=BtlCharApi_GetCostume(actor);c->manager=3;c->set=(EftSet *)m->set;*list=l;return 1;
}
extern void Port_CheckpointEmitterOwnership(u32,u32,u32,u32,u32),Port_CheckpointEmitterCandidate(u32,u32,u32,u32);
extern void *gEftCharKindClass[11];
extern void Port_CheckpointOrbEmitterCandidate(u32,u32,u32);
extern EftHMgr *gEftShot;
extern s32 Port_CheckpointEmitterOriginEnabled(void);
extern void Port_CheckpointEmitterOrigin(u32,u32,u32,u32,u32);
void TagCheckpointEmitterOrigin(void *task,EftSet *set,unsigned actor,unsigned part){
 unsigned i,slot=~0u;
 if(!Port_CheckpointEmitterOriginEnabled() || !task || !set || actor>=15)return;
 if(gEftShot && gEftShot->chars)for(i=0;i<6;i++)
  if(set->owner==&gEftShot->chars[actor].slot[i]){slot=i;break;}
 Port_CheckpointEmitterOrigin((u32)task,(u32)set,actor,part,slot);
}
static void diagnoseResource(EftUPtclWork *w){
 unsigned slot,color;TcEmitterResource impact;
 if(TagCheckpointImpactEmitter_Identify(w,&impact)){extern void Port_CheckpointImpactEmitterKey(u32,u32,u32,u32,u32);Port_CheckpointImpactEmitterKey(impact.actor,impact.manager,impact.part,impact.hash[0],impact.hash[1]);}
 if(TagCheckpointOrbEmitter_Identify(w,&slot,&color))Port_CheckpointOrbEmitterCandidate(w->arg.objId,slot,color);
 static const unsigned kinds[]={0,1,2,3,5,7};unsigned k,i,n,part=0;TcEmitterResourceContext c;
 for(k=0;k<sizeof(kinds)/sizeof(kinds[0]);k++){
  BtlTaskList *l=EftChar_GetList(w->arg.objId,kinds[k]);EftRMgr *m;
  if(!l || !l->parent || (void *)l->parent->cls!=gEftCharKindClass[kinds[k]] || !(m=l->parent->work) || !m->set)continue;
  c.actor=w->arg.objId;c.chara=BtlCharApi_GetChara(c.actor);c.costume=BtlCharApi_GetCostume(c.actor);c.manager=kinds[k];c.set=(EftSet *)m->set;n=0;
  for(i=0;i<40;i++)if(TagCheckpointEmitterResource_Matches(&c,i,w)){n++;part=i;}
  Port_CheckpointEmitterCandidate(c.actor,c.manager,n,part);
 }
}
static int capture(BtlTask *child,TcEmitterResource *out,int probe){
    EftUPtclWork *w=child->work;TcEmitterResourceContext c;BtlTaskList *list;BtlTask *p,*prev=NULL;
    TcEmitterResource key;unsigned visited=0,matches=0,i,j,resourceMatches=0;
    if(!w || !context(w->arg.objId,&c,&list) || !list->tasks || !list->work)return 0;
    if(!probe)for(i=0;i<40;i++)if(TagCheckpointEmitterResource_Capture(&c,i,w,&key))resourceMatches++;
    for(p=list->head;p;prev=p,p=p->next){
        EftBlastCharge *b;EftSetState *s;
        if(++visited>10)return 0;for(j=0;j<10;j++)if(p==list->tasks+j)break;
        if(j==10 || p->index!=j || p->prev!=prev || p->list!=list || (void *)p->cls!=(void *)&gEftBlastChargeClass || p->work!=(unsigned char *)list->work+j*sizeof(EftBlastCharge))return 0;
        b=p->work;s=(EftSetState *)&b->state;
        if(b->set!=(EftRSet *)c.set || b->arg.objId!=(s32)c.actor)return 0;
        for(i=0;i<40;i++)if(TagCheckpointEmitterResource_Capture(&c,i,w,&key)){
            unsigned n=c.set->group[5].firstPart+i;
            if(s->handle[0][n]==child){*out=key;matches++;}
            if(s->handle[1][n]==child){*out=key;matches++;}
        }
    }
    if(!probe && matches!=1){extern void Port_CheckpointEmitterUnmapped(u32);Port_CheckpointEmitterUnmapped((u32)child);Port_CheckpointEmitterOwnership(c.actor,visited,resourceMatches,matches,w->flags);if(!resourceMatches)diagnoseResource(w);}
    return prev==list->tail && matches==1 && (!probe || TagCheckpointEmitter_Probe(&c,out->part,w));
}
int TagCheckpointEmitterResourceForTask(BtlTask *task,TcEmitterResource *key,TcEmitterResourceContext *c){BtlTaskList *list;return capture(task,key,1) && context(key->actor,c,&list);}
int TagCheckpointEmitterResourceReadOnly(BtlTask *task,TcEmitterResource *key,TcEmitterResourceContext *c){BtlTaskList *list;return capture(task,key,0) && context(key->actor,c,&list);}
int TagCheckpointEmitterContext(unsigned actor,TcEmitterResourceContext *c){BtlTaskList *list;return context(actor,c,&list);}
extern s32 TagCheckpointEmitterRestore_Probe(void);
int TagCheckpointEmitterResources_Probe(void){
    TcEmitterResources keys;BtlTask *p,*prev=NULL;unsigned local=0,i,j;int mode=Port_CheckpointEmitterResourcesMode();
    if(!mode)return 1;if(mode<0 || !gEftPtclList || !gEftPtclList->tasks || !gEftPtclList->work)return 0;
    memset(&keys,0,sizeof(keys));
    for(p=gEftPtclList->head;p;prev=p,p=p->next){
        if(local>=60)return 0;for(j=0;j<60;j++)if(p==gEftPtclList->tasks+j)break;
        if(j==60 || p->index!=j || p->prev!=prev || p->list!=gEftPtclList || (void *)p->cls!=(void *)gEftPtclClass || p->work!=(unsigned char *)gEftPtclList->work+j*sizeof(EftUPtclWork))return 0;
        if(mode==1 && !capture(p,keys.key+local,1))return 0;local++;
    }
    if(prev!=gEftPtclList->tail)return 0;keys.count=local;
    if(!Port_CheckpointEmitterResourcesTransfer((u32)&keys,sizeof(keys),Battle_GetStage(),TagTeam_Count()))return 0;
    for(i=0;i<keys.count;i++){
        TcEmitterResourceContext c;TcEmitterLocalResource r;BtlTaskList *list;
        if(!context(keys.key[i].actor,&c,&list) || !TagCheckpointEmitterResource_Resolve(&c,keys.key+i,&r))return 0;
    }
    Port_CheckpointEmitterResourcesReport(1,mode,keys.count,local);return TagCheckpointEmitterRestore_Probe();
}
#endif
