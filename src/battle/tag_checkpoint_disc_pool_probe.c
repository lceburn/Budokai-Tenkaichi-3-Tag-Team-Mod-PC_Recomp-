#ifdef PORT
#include "battle/tag_checkpoint_task_pool_native.h"
#include "battle/tag_checkpoint_disc_queue_native.h"
#include "battle/btl_scene.h"
#include <string.h>
extern BtlScene *gBtlScene;
extern u32 gRandState[624];extern s32 gRandIndex;
extern u32 Rand_Next(void);extern s32 rand(void),BtlScene_Rand(void);extern f32 Rand_Float01(void);
extern s32 Port_CheckpointDiscPoolEnabled(void),Port_CheckpointDiscPoolBegin(void),Port_CheckpointDiscPoolFinish(void);
extern s32 Port_CheckpointDiscPoolInitial(u32,u32,u32),Port_CheckpointDiscPoolStep(u32,u32,u32,u32),Port_CheckpointDiscPoolFuture(u32,u32,u32);
extern s32 Port_CheckpointRngWrite(u32,u32,u32,u32),Port_CheckpointRngRead(u32,u32,u32,u32);
extern void BtlTask_Kill(BtlTask *);
enum {RNG_BYTES=2528};
static BtlTask *map[150];static TcTaskPool initial;static unsigned char incomingRng[RNG_BYTES];
static int rngWrite(unsigned char *p){return gBtlScene && Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p);}
static int rngRead(unsigned char *p){return gBtlScene && Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)p);}
static void draws(u32 *out,unsigned count) {
    unsigned i;f32 f;for(i=0;i<count;i++){out[i*4]=Rand_Next();out[i*4+1]=rand();f=Rand_Float01();memcpy(&out[i*4+2],&f,4);out[i*4+3]=BtlScene_Rand();}
}
int TagCheckpointDiscPool_Begin(int imported) {
    u32 discarded[17*4];
    if(!Port_CheckpointDiscPoolEnabled())return 1;
    if(Port_CheckpointDiscPoolBegin()!=imported)return 0;
    /* Prove that restore repairs genuinely different incoming RNG state. */
    if(imported)draws(discarded,17);return 1;
}
int TagCheckpointDiscPool_Prepare(EftPTask **shots,int imported) {
    unsigned i,j,n=4;BtlTaskList *list;BtlTask *task,*next,*prev=NULL;
    if(!Port_CheckpointDiscPoolEnabled())return 1;
    if(!gEftDisc || !gEftDisc->mgr || !(list=gEftDisc->mgr->list) || sizeof(BtlTask)!=0x40)return 0;
    for(i=0;i<4;i++)map[i]=(BtlTask *)shots[i];
    for(i=0;i<150;i++) {
        task=&list->tasks[i];for(j=0;j<4;j++)if(map[j]==task)break;
        if(j==4)map[n++]=task;
    }
    if(n!=150)return 0;
    if(imported) {
        /* Deliberately disturb the free order too, before restoring it. */
        task=list->free;n=0;
        while(task){if(++n>150)return 0;next=task->nextFree;task->nextFree=prev;prev=task;task=next;}
        list->free=prev;
        if(!Port_CheckpointDiscPoolInitial((u32)&initial,sizeof(initial),(u32)incomingRng) || !TagCheckpointTaskPool_CanApply(&initial,list,map,150))return 0;
    }
    return 1;
}
int TagCheckpointDiscPool_Restore(void) {
    if(!Port_CheckpointDiscPoolEnabled())return 1;
    return TagCheckpointTaskPool_Apply(&initial,gEftDisc->mgr->list,map,150) && rngRead(incomingRng);
}
int TagCheckpointDiscPool_Step(unsigned index) {
    TcTaskPool pool;unsigned char rng[RNG_BYTES];
    if(!Port_CheckpointDiscPoolEnabled())return 1;
    return TagCheckpointTaskPool_Capture(gEftDisc->mgr->list,map,150,&pool) && rngWrite(rng) &&
        Port_CheckpointDiscPoolStep(index,(u32)&pool,sizeof(pool),(u32)rng);
}
int TagCheckpointDiscPool_Finish(void) {
    TcTaskPool pool,again;TcDiscQueue queue,qAgain;unsigned char before[RNG_BYTES],after[RNG_BYTES];
    EftDiscArg arg;EftPTask *probe=NULL;u32 sequence[64];unsigned i,logical=150;int ok=0;
    if(!Port_CheckpointDiscPoolEnabled())return 1;
    if(!rngWrite(before) || !TagCheckpointTaskPool_Capture(gEftDisc->mgr->list,map,150,&pool) ||
       !TagCheckpointDiscQueue_Capture(gEftDisc->mgr,(EftPTask *const *)map,4,&queue))return 0;
    memset(&arg,0,sizeof(arg));arg.kind=1;arg.dir.z=1;arg.scale=1;arg.life=3;arg.fade=0.7f;
    probe=EftDisc_Create(&arg);if(!probe)goto done;
    for(i=0;i<150;i++)if(map[i]==(BtlTask *)probe){logical=i;break;}
    if(logical!=pool.order[pool.active] || !rngWrite(after) || !memcmp(before+16,after+16,8))goto done;
    draws(sequence,16);
    ok=Port_CheckpointDiscPoolFuture(logical,(u32)sequence,sizeof(sequence));
done:
    if(probe)BtlTask_Kill((BtlTask *)probe);
    /* Undo the probe allocation, queue cursor and random draws before normal
       simulation continues, including when a diagnostic comparison fails. */
    if(!TagCheckpointDiscQueue_Apply(&queue,gEftDisc->mgr,(EftPTask *const *)map,4) ||
       !TagCheckpointTaskPool_Apply(&pool,gEftDisc->mgr->list,map,150) || !rngRead(before))return 0;
    if(!ok || !rngWrite(after) || memcmp(before,after,sizeof(before)) ||
       !TagCheckpointTaskPool_Capture(gEftDisc->mgr->list,map,150,&again) || memcmp(&pool,&again,sizeof(pool)) ||
       !TagCheckpointDiscQueue_Capture(gEftDisc->mgr,(EftPTask *const *)map,4,&qAgain) || memcmp(&queue,&qAgain,sizeof(queue)))return 0;
    return Port_CheckpointDiscPoolFinish();
}
#endif
