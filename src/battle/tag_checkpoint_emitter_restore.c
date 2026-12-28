#ifdef PORT
#include "battle/tag_checkpoint_emitter_restore.h"
#include "../../port/include/tag_checkpoint_particles_graph.h"
#include <string.h>
extern EftUPtclMgr *gEftPtcl;extern BtlTaskList *gEftPtclList;extern void *gEftPtclClass[6];
extern void *EftPtcl_Create(EftUPtclArg *);extern void BtlTask_Kill(BtlTask *),EftEmit_TagTask(void *,s32,s32);
typedef struct RestoreSpan {uintptr_t a,z;} RestoreSpan;
static int span(RestoreSpan *s,unsigned *n,const void *p,size_t bytes){
    uintptr_t a=(uintptr_t)p;unsigned i;if(!p || bytes>UINTPTR_MAX-a)return 0;
    for(i=0;i<*n;i++)if(a<s[i].z && s[i].a<a+bytes)return 0;s[*n].a=a;s[*n].z=a+bytes;(*n)++;return 1;
}
static int reject(const TcEmitterRngOps *ops,unsigned stage,unsigned n){if(ops && ops->failure)ops->failure(ops->user,stage,n);return 0;}
static int empty(BtlTaskList *l){
    BtlTask *t;unsigned i,n=0;unsigned char seen[60]={0};
    if(!l || l->head || l->tail || !l->tasks || !l->work)return -1;
    for(i=0;i<60;i++){
        if(l->tasks[i].index!=i)return -100-(int)i;
        if(l->tasks[i].list!=l)return -200-(int)i;
        if(l->tasks[i].child)return -300-(int)i;
        if(l->tasks[i].work!=(unsigned char *)l->work+i*sizeof(EftUPtclWork))return -400-(int)i;
    }
    for(t=l->free;t;t=t->nextFree){for(i=0;i<60;i++)if(t==l->tasks+i)break;if(i==60)return -500;if(seen[i] || ++n>60)return -600;seen[i]=1;}
    return n==60?1:-700;
}
int TagCheckpointEmitterRestore(const TcEmitter *s,const TcEmitterResourceContext *context,unsigned count,const TcParticles *particles,const unsigned char *rng,const TcEmitterRngOps *ops,BtlTask **out,int failAfter){
    BtlTaskList *list=gEftPtclList,oldList;EftUPtclMgr *mgr=gEftPtcl,oldManager;
    BtlTask oldTasks[60],*made[60];EftUPtclWork oldWork[60],*map[60];EftUPtcl oldParticles[500];
    TcEmitterLocalResource resources[60];unsigned char oldRng[2528];RestoreSpan ranges[12];unsigned i,n=0,rangesCount=0,stage=0;int ready;TcParticles check;
    if(count>60 || (count && (!s || !context || !out)) || !particles || !rng || !ops || !ops->validate || !ops->capture || !ops->restore || !mgr || !mgr->pool)return reject(ops,1,0);
    ready=empty(list);if(ready!=1)return reject(ops,1000-ready,0);
    if(mgr->used)return reject(ops,20,mgr->used);
    if(particles->emitters!=count || !TcParticles_Graph(particles))return reject(ops,21,particles->emitters);
    if(!span(ranges,&rangesCount,list,sizeof(*list)) || !span(ranges,&rangesCount,list->tasks,sizeof(oldTasks)) || !span(ranges,&rangesCount,list->work,sizeof(oldWork)) || !span(ranges,&rangesCount,mgr,sizeof(*mgr)) || !span(ranges,&rangesCount,mgr->pool,sizeof(oldParticles)) || !span(ranges,&rangesCount,particles,sizeof(*particles)) || !span(ranges,&rangesCount,rng,2528) || !span(ranges,&rangesCount,ops,sizeof(*ops)))return reject(ops,2,0);
    if(count && (!span(ranges,&rangesCount,s,count*sizeof(*s)) || !span(ranges,&rangesCount,context,count*sizeof(*context)) || !span(ranges,&rangesCount,out,count*sizeof(*out))))return reject(ops,3,0);
    if(!ops->validate(ops->user,rng))return reject(ops,4,0);
    if(!TagCheckpointParticles_Capture(mgr,NULL,0,&check))return reject(ops,5,0);
    for(i=0;i<count;i++){
        if(!TcEmitter_Valid(s+i) || (s[i].word[110]&4))return reject(ops,6,i);
        if(!TagCheckpointEmitterResource_Resolve(context+i,&s[i].resource,resources+i))return reject(ops,7,i);
    }
    if(!ops->capture(ops->user,oldRng))return reject(ops,8,0);
    oldList=*list;oldManager=*mgr;memcpy(oldTasks,list->tasks,sizeof(oldTasks));memcpy(oldWork,list->work,sizeof(oldWork));memcpy(oldParticles,mgr->pool,sizeof(oldParticles));
    for(i=0;i<count;i++){
        EftUPtclArg arg;BtlTask *t;
        if(failAfter==(int)i)goto fail;
        memset(&arg,0,sizeof(arg));memcpy(&arg.pos,s[i].word,32);arg.objId=s[i].resource.actor;arg.texIdx=s[i].word[8];memcpy(&arg.life,s[i].word+9,8);
        arg.res=resources[i].res;arg.def=resources[i].def;arg.def2=resources[i].def2;
        stage=10;t=EftPtcl_Create(&arg);if(!t)goto fail;made[n++]=t;
        stage=11;if(t->list!=list || t->child || (void *)t->cls!=(void *)gEftPtclClass)goto fail;
        stage=12;map[i]=t->work;if(!TagCheckpointEmitter_CanApply(context+i,s+i,map[i]))goto fail;
    }
    stage=13;if(!TagCheckpointParticles_CanApply(particles,mgr,map,count))goto fail;
    for(i=0;i<count;i++){
        stage=14;if(!TagCheckpointEmitter_Apply(context+i,s+i,map[i]))goto fail;
        EftEmit_TagTask(made[i],s[i].resource.actor,s[i].word[111]);
    }
    stage=15;if(!TagCheckpointParticles_Apply(particles,mgr,map,count) || !ops->restore(ops->user,rng))goto fail;
    for(i=0;i<count;i++)out[i]=made[i];return 1;
fail:
    for(i=0;i<n;i++)BtlTask_Kill(made[i]);
    /* Local transaction backups only; never sender memory or opaque wire data. */
    memcpy(oldManager.pool,oldParticles,sizeof(oldParticles));*mgr=oldManager;
    memcpy(oldList.tasks,oldTasks,sizeof(oldTasks));memcpy(oldList.work,oldWork,sizeof(oldWork));*list=oldList;
    ops->restore(ops->user,oldRng);if(ops->failure)ops->failure(ops->user,stage,n);return 0;
}
#endif
