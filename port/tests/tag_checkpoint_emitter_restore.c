#include "tag_checkpoint_particle_fixture.h"
#include "battle/tag_checkpoint_emitter_restore.h"
static BtlTask tasks[60],*output[60];static BtlTaskList list;
BtlTaskList *gEftPtclList;void *gEftPtclClass[6];
static unsigned constructors,kills;static uint64_t rngState;static int rejectSourceOnce;
static void BtlTaskList_KillAll(BtlTaskList *l){(void)l;assert(0);}
static void BtlTaskList_Destroy(BtlTaskList *l){(void)l;assert(0);}
#define ED(...)
#include "tag_checkpoint_emitter_tasks_engine.inc"
/* Observe the constructor boundary and random consumption. The in-game
   diagnostic separately exercises the actual EftPtcl_Create/Init callbacks. */
static void init(BtlTask *t,void *p){
    EftUPtclArg *a=p;EftUPtclWork *w=t->work;unsigned i;constructors++;
    for(i=0;i<7;i++)rngState=rngState*UINT64_C(6364136223846793005)+1;
    memset(w,0,sizeof(*w));w->arg=*a;w->flags=1;w->cur.interval=1;w->tex0=12345;
}
static void term(BtlTask *t){EftUPtclWork *w=t->work;kills++;w->flags=0;EftPtcl_FreePtcls(w);}
void *EftPtcl_Create(EftUPtclArg *a){return BtlTaskList_AddTail(gEftPtclList,(BtlTaskCls *)gEftPtclClass,a);}
void EftEmit_TagTask(void *p,s32 actor,s32 type){BtlTask *t=p;if(type!=2 && type!=5)t->tag=0x800u<<actor;}
static int valid(void *u,const unsigned char *p){(void)u;uint32_t magic;memcpy(&magic,p,4);return magic==0x12345678;}
static int save(void *u,unsigned char *p){uint32_t magic=0x12345678;(void)u;memset(p,0,2528);memcpy(p,&magic,4);memcpy(p+8,&rngState,8);return 1;}
static int load(void *u,const unsigned char *p){(void)u;if(!valid(u,p))return 0;memcpy(&rngState,p+8,8);if(rejectSourceOnce && rngState==77){rejectSourceOnce=0;rngState=999;return 0;}return 1;}
typedef struct Resources {EftSet set;EftSetHead head;EftSetGroupDef group;EftSetDef part[40];EftUPtclDef a;EftUPtclDef2 b;unsigned char tex[0x108];} Resources;
static Resources rs,rt;static TcEmitter em[2],badEm[2],againEm;static TcEmitterResourceContext context[2];static TcParticles pc;
static unsigned char wanted[2528];static TcEmitterRngOps ops={NULL,valid,save,load,NULL};
static TcEmitterResourceContext resource(Resources *r,EftUPtclWork *w){
    TcEmitterResourceContext c={0,3,0,3,&r->set};memset(r,0,sizeof(*r));r->head.mask=1u<<5;r->head.nParts=1;r->set.head=&r->head;r->set.parts=r->part;r->set.array[1]=r->tex;r->set.count[1]=1;
    r->group.kind=5;r->group.nParts=r->group.nRes=1;r->set.group[5].entry=&r->group;r->set.group[5].cat=1;r->set.pair[0].a=(s32 *)&r->a;r->set.pair[0].b=(s32 *)&r->b;
    w->arg.res=(EftUPtclRes *)r->tex;w->arg.def=&r->a;w->arg.def2=&r->b;return c;
}
static void prepare(void){
    unsigned i;setup(&target,tm);memset(&list,0,sizeof(list));memset(tasks,0,sizeof(tasks));memset(target.emitter,0xa5,sizeof(target.emitter));
    for(i=0;i<60;i++){tasks[i].index=i;tasks[i].list=&list;tasks[i].work=target.emitter+i;tasks[i].nextFree=i<59?tasks+(17+7*(i+1))%60:NULL;}
    /* Explicit nontrivial free order, independent from physical slot IDs. */
    for(i=0;i<60;i++)tasks[(17+7*i)%60].nextFree=i<59?tasks+(17+7*(i+1))%60:NULL;
    list.tasks=tasks;list.work=target.emitter;list.free=tasks+17;gEftPtclList=&list;gEftPtcl=&target.mgr;rngState=31;constructors=kills=0;
    for(i=0;i<60;i++)output[i]=(BtlTask *)(uintptr_t)0xdeadbeef;
}
static void failed(const TcEmitter *e,const TcParticles *p,const unsigned char *rng,int after){
    BtlTaskList oldList=list;static BtlTask oldTasks[60];static Fixture oldTarget;unsigned i;uint64_t oldRng=rngState;
    memcpy(oldTasks,tasks,sizeof(tasks));oldTarget=target;
    assert(!TagCheckpointEmitterRestore(e,context,2,p,rng,&ops,output,after));
    assert(!memcmp(&oldList,&list,sizeof(list)) && !memcmp(oldTasks,tasks,sizeof(tasks)) && !memcmp(&oldTarget,&target,sizeof(target)) && rngState==oldRng);
    for(i=0;i<60;i++)assert(output[i]==(BtlTask *)(uintptr_t)0xdeadbeef);
}
int main(void){
    TcEmitterResourceContext c;unsigned i;setup(&source,sm);c=resource(&rs,sm[0]);
    for(i=0;i<2;i++){sm[i]->arg=sm[0]->arg;sm[i]->arg.pos.x=i*10;sm[i]->arg.size=1;sm[i]->arg.life=2;sm[i]->flags=1;sm[i]->cur.interval=1.5f;sm[i]->life=5;assert(TagCheckpointEmitter_Capture(&c,0,sm[i],em+i));}
    for(i=0;i<7;i++){EftUPtcl *p=source.pool+alloc(&source,sm,i%2);p->age=0.5f;p->life=10;}
    assert(TagCheckpointParticles_Capture(&source.mgr,sm,2,&pc));
    prepare();context[0]=resource(&rt,tm[0]);context[1]=context[0];/* resource() only prepares the asset table here */
    rngState=77;assert(save(NULL,wanted));rngState=31;gEftPtclClass[1]=(void *)init;gEftPtclClass[2]=(void *)term;
    /* All early rejects must leave the target and output untouched. */
    tasks[17].child=&list;failed(em,&pc,wanted,-1);assert(!constructors);tasks[17].child=NULL;
    pc.emitters=3;failed(em,&pc,wanted,-1);assert(!constructors);pc.emitters=2;
    pc.used++;failed(em,&pc,wanted,-1);assert(!constructors);pc.used--;
    /* Source/output alias must be rejected before writing either. */
    assert(!TagCheckpointEmitterRestore(em,context,2,&pc,wanted,&ops,(BtlTask **)em,-1));assert(!constructors);
    failed(em,&pc,wanted,0);assert(!constructors);
    failed(em,&pc,wanted,1);assert(constructors==1 && kills==1);
    memcpy(badEm,em,sizeof(em));badEm[1].resource.hash[0]^=1;constructors=0;failed(badEm,&pc,wanted,-1);assert(!constructors);
    wanted[0]^=1;failed(em,&pc,wanted,-1);assert(!constructors);wanted[0]^=1;
    rejectSourceOnce=1;constructors=kills=0;failed(em,&pc,wanted,-1);assert(constructors==2 && kills==2);
    constructors=kills=0;
    assert(TagCheckpointEmitterRestore(em,context,2,&pc,wanted,&ops,output,-1));
    assert(constructors==2 && !kills && rngState==77 && output[0]==tasks+17 && output[1]==tasks+24 && list.head==output[0] && list.tail==output[1]);
    for(i=0;i<2;i++){
        tm[i]=output[i]->work;assert(TagCheckpointEmitter_Capture(context+i,0,tm[i],&againEm) && !memcmp(em+i,&againEm,sizeof(againEm)));
        assert(tm[i]->arg.res==(EftUPtclRes *)rt.tex && tm[i]->arg.def==&rt.a && tm[i]->tex0==12345 && output[i]->tag==0x800);
    }
    same(2);assert(output[2]==(BtlTask *)(uintptr_t)0xdeadbeef);
    /* Empty restoration still restores numeric allocator/RNG state and must
       roll back after a late RNG failure without invoking any constructors. */
    {
      TcParticles emptyPool;BtlTaskList savedList;static BtlTask savedTasks[60];static Fixture savedTarget;
      setup(&source,sm);source.mgr.next=431;
      assert(TagCheckpointParticles_Capture(&source.mgr,NULL,0,&emptyPool));
      prepare();savedList=list;memcpy(savedTasks,tasks,sizeof(tasks));savedTarget=target;
      rejectSourceOnce=1;
      assert(!TagCheckpointEmitterRestore(NULL,NULL,0,&emptyPool,wanted,&ops,NULL,-1));
      assert(!constructors && !kills && rngState==31 && !memcmp(&savedList,&list,sizeof(list)) && !memcmp(savedTasks,tasks,sizeof(tasks)) && !memcmp(&savedTarget,&target,sizeof(target)));
      assert(TagCheckpointEmitterRestore(NULL,NULL,0,&emptyPool,wanted,&ops,NULL,-1));
      assert(!constructors && !kills && rngState==77 && target.mgr.next==431);
      memset(target.emitter,0,sizeof(target.emitter));
      assert(alloc(&source,sm,0)==431 && alloc(&target,tm,0)==431);same(1);
      puts("PASS empty emitter restore: no constructors, allocator cursor/RNG restored, late failure atomic, next particle allocation agrees");
    }
    puts("PASS partial cold emitter factory: real task insertion/removal, observed constructors on different local slots/resources, runtime plus seven particles restored; RNG replacement and failure rollback preserve list/task/work/pool/output state. Actual emitter constructor and source task-history restoration require live checks.");return 0;
}
