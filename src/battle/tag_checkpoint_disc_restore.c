#ifdef PORT
#include "battle/tag_checkpoint_disc_restore.h"
#include "battle/btl_scene.h"
#include <string.h>
extern BtlScene *gBtlScene;extern u32 gRandState[624];extern s32 gRandIndex;
extern s32 Port_CheckpointDiscBuildEnabled(void),Port_CheckpointDiscRestorePreflight(u32,u32,u32,u32,u32,u32,u32,u32),Port_CheckpointDiscRestoreApply(u32,u32,u32);
extern s32 Port_CheckpointRngWrite(u32,u32,u32,u32),Port_CheckpointRngRead(u32,u32,u32,u32);
extern void BtlTask_Kill(BtlTask *);
static s32 testFailure=-1;
void TagCheckpointDiscRestore_TestFailure(s32 after){if(Port_CheckpointDiscBuildEnabled())testFailure=after;}
int TagCheckpointDiscRestore(const TcDiscSet *s,const TcTaskPool *pool,const unsigned char *rng,unsigned owners,BtlTask **out) {
    BtlTask *physical[150],*map[150];EftPTask *created[150];BtlTaskList *list,originalList;
    TcTaskPool originalPool;TcDiscQueue originalQueue;EftDiscMgr *mgr;EftDiscArg arg;
    unsigned char originalTasks[150*0x40],originalWork[150*0x4c0],originalRng[2528];
    unsigned i,j,n=0,freeId;EftPTexSet *a,*b;
    if(!Port_CheckpointDiscBuildEnabled() || !s || !pool || !rng || !out || !gBtlScene || !gEftDisc ||
       !(mgr=gEftDisc->mgr) || !(list=mgr->list) || list->head || list->tail || sizeof(BtlTask)!=0x40 || sizeof(EftDisc)!=0x4c0)return 0;
    a=(EftPTexSet *)mgr;b=(EftPTexSet *)((unsigned char *)mgr+0x208);
    if(a->count<0 || b->count<0 || !Port_CheckpointDiscRestorePreflight((u32)s,sizeof(*s),(u32)pool,sizeof(*pool),(u32)rng,owners,a->count,b->count))return 0;
    for(i=0;i<150;i++)physical[i]=&list->tasks[i];
    if(!TagCheckpointTaskPool_Capture(list,physical,150,&originalPool) || originalPool.active ||
       !TagCheckpointDiscQueue_Capture(mgr,NULL,0,&originalQueue) ||
       !Port_CheckpointRngWrite((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)originalRng))return 0;
    originalList=*list;memcpy(originalTasks,list->tasks,sizeof(originalTasks));memcpy(originalWork,list->work,sizeof(originalWork));
    for(i=0;i<s->count;i++) {
        if(testFailure==(s32)i)goto fail;
        memset(&arg,0,sizeof(arg));memcpy(&arg.dir,s->shot[i].arg,sizeof(s->shot[i].arg));
        created[n]=EftDisc_Create(&arg);if(!created[n])goto fail;
        map[n]=(BtlTask *)created[n];n++;
    }
    freeId=n;
    for(i=0;i<150;i++){
        for(j=0;j<n;j++)if(map[j]==physical[i])break;
        if(j==n)map[freeId++]=physical[i];
    }
    if(freeId!=150 || !TagCheckpointDiscQueue_CanApply(&s->queue,mgr,created,n) || !TagCheckpointTaskPool_CanApply(pool,list,map,150) ||
       !Port_CheckpointDiscRestoreApply((u32)s,sizeof(*s),(u32)map) || !TagCheckpointDiscQueue_Apply(&s->queue,mgr,created,n) ||
       !TagCheckpointTaskPool_Apply(pool,list,map,150) ||
       !Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)rng))goto fail;
    memcpy(out,map,sizeof(map));return 1;
fail:
    for(i=0;i<n;i++)BtlTask_Kill((BtlTask *)created[i]);
    /* Same-process rollback only. No sender's headers, pointers or opaque work
       are accepted here. Restore free-slot residual bytes on a failed attempt. */
    memcpy(list->tasks,originalTasks,sizeof(originalTasks));memcpy(list->work,originalWork,sizeof(originalWork));*list=originalList;
    TagCheckpointDiscQueue_Apply(&originalQueue,mgr,NULL,0);
    Port_CheckpointRngRead((u32)gRandState,(u32)&gRandIndex,(u32)&gBtlScene->randState,(u32)originalRng);
    return 0;
}
#endif
