/* Explicit test mode only. Resource/task constructors are used solely by the
   directed fixture, which runs in the simulation tick (including resimulation).
   The regular probe itself restores all original local links before returning. */
#ifdef PORT
#include "battle/tag_checkpoint_disc_queue_native.h"
#include "battle/eft_ae.h"
#include <stddef.h>
#include <string.h>
extern s32 Port_CheckpointDiscQueueEnabled(void);
extern s32 Port_CheckpointDiscQueueCodec(u32,u32,u32);
extern void Port_CheckpointDiscQueueReport(u32,u32),Port_CheckpointDiscQueueFixtureReport(u32,u32);
extern void *D_002C3B38[];
int TagCheckpointDiscQueue_Probe(void) {
    EftPTask *map[TC_DQ_CAPACITY]={0};BtlTaskList *list;BtlTask *task,*prev=NULL;
    EftDiscMgr *mgr;TcDiscQueue saved,decoded,again;unsigned i,visited=0,queued=0;int ok=0;
    unsigned char original[offsetof(EftDiscMgr,cursor)+1- offsetof(EftDiscMgr,head)];
    /* The port rewrites pointer-containing types to the game's 32-bit layout;
       check after that rewrite rather than in a pre-rewrite array typedef. */
    if(sizeof(BtlTask)!=0x40 || sizeof(EftDisc)!=0x4c0)return 0;
    if(!Port_CheckpointDiscQueueEnabled() || !gEftDisc || !gEftDisc->mgr || !gEftDisc->mgr->list)return 0;
    mgr=gEftDisc->mgr;list=mgr->list;
    /* Only currently linked tasks of the expected class may resolve IDs. */
    for(task=list->head;task;prev=task,task=task->next) {
        if(++visited>TC_DQ_CAPACITY)return 0;
        for(i=0;i<TC_DQ_CAPACITY;i++)if(task==&list->tasks[i])break;
        if(i==TC_DQ_CAPACITY || map[i] || task->list!=list || task->prev!=prev ||
           (void *)task->cls!=(void *)D_002C3B38 || task->index!=i ||
           task->work!=(unsigned char *)list->work+i*sizeof(EftDisc))return 0;
        map[i]=(EftPTask *)task;
    }
    if(prev!=list->tail || !TagCheckpointDiscQueue_Capture(mgr,map,TC_DQ_CAPACITY,&saved))return 0;
    for(i=0;i<TC_DQ_CAPACITY;i++)if(saved.node[i].flags)queued++;
    if(!Port_CheckpointDiscQueueCodec((u32)&saved,(u32)&decoded,sizeof(saved)))return 0;
    memcpy(original,(unsigned char *)mgr+offsetof(EftDiscMgr,head),sizeof(original));
    memset((unsigned char *)mgr+offsetof(EftDiscMgr,head),0,sizeof(original));
    if(TagCheckpointDiscQueue_Apply(&decoded,mgr,map,TC_DQ_CAPACITY) &&
       TagCheckpointDiscQueue_Capture(mgr,map,TC_DQ_CAPACITY,&again) && !memcmp(&saved,&again,sizeof(saved)) &&
       !memcmp(original,(unsigned char *)mgr+offsetof(EftDiscMgr,head),sizeof(original)))ok=1;
    memcpy((unsigned char *)mgr+offsetof(EftDiscMgr,head),original,sizeof(original));
    Port_CheckpointDiscQueueReport(ok,queued);return ok;
}
/* Called only by directed case 99's deterministic simulation tick. The fixture
   creates nonempty native queues; it is not a checkpoint admission path. */
int TagCheckpointDiscQueue_Fixture(void) {
    EftPTask *created[4]={0};EftDiscArg arg;unsigned i,count=0;int ok=0;
    if(!Port_CheckpointDiscQueueEnabled())return 0;
    memset(&arg,0,sizeof(arg));arg.dir.z=1;arg.scale=1;arg.speed=1;arg.life=2;arg.grow=1;arg.fade=0.7f;
    for(i=0;i<4;i++) {
        arg.objId=i==3?1:0;arg.kind=i==1?1:0;
        created[i]=EftDisc_Create(&arg);if(!created[i])break;count++;
    }
    if(count==4)ok=TagCheckpointDiscQueue_Probe();
    /* Mark fixture shots to die through their normal task update/term path. */
    for(i=0;i<count;i++)EftDisc_Kill(created[i]);
    Port_CheckpointDiscQueueFixtureReport(ok,count);return ok;
}
#endif
