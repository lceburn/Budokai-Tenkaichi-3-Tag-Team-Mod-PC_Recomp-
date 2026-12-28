/* Integrated ordinary-shot + queue reconstruction fixture, never normal play. */
#ifdef PORT
#include "battle/tag_checkpoint_disc_queue_native.h"
#include "battle/eft_ae.h"
#include <string.h>
extern s32 Port_CheckpointDiscGroupEnabled(void),Port_CheckpointDiscGroupBegin(void);
extern s32 Port_CheckpointDiscGroupQueue(u32,u32),Port_CheckpointDiscGroupApply(u32,u32);
extern s32 Port_CheckpointDiscGroupStep(u32,u32,u32,u32),Port_CheckpointDiscGroupFinish(void);
extern void Port_CheckpointDiscGroupReport(u32,u32);
extern void Port_CheckpointDiscGroupFailure(u32,u32);
extern void Port_CheckpointDiscGroupContact(u32,u32,u32);
extern s32 TagCheckpointDiscPool_Begin(s32),TagCheckpointDiscPool_Prepare(EftPTask **,s32);
extern s32 TagCheckpointDiscPool_Restore(void),TagCheckpointDiscPool_Step(u32),TagCheckpointDiscPool_Finish(void);
int TagCheckpointDiscGroup_Tick(unsigned tick) {
    static EftPTask *shot[4];static int failed;
    TcDiscQueue queue;EftDiscArg arg;EftDiscAtk atk;EftDiscMgr *mgr;
    unsigned i,j,seen,stage=0,counts[4]={0};int imported;BtlTaskList *list;BtlTask *task;
    if(tick<30 || tick>120)return -1;
    if(tick==30) {
        memset(shot,0,sizeof(shot));failed=0;
        stage=1;imported=Port_CheckpointDiscGroupBegin();if(imported<0)goto fail;
        if(!TagCheckpointDiscPool_Begin(imported))goto fail;
        for(i=0;i<4;i++) {
            /* Recipient construction deliberately reverses physical task and
               held-node allocation order. Logical IDs remain 0,1,2,3. */
            j=imported?3-i:i;
            stage=20+j;
            memset(&arg,0,sizeof(arg));arg.objId=j==3?1:0;arg.kind=j==1?1:0;
            /* This engine's +Y points down. Keep the directed flight above
               ground rather than immediately generating a stage contact. */
            arg.pos.x=j==3?145:100;arg.pos.y=-100;arg.pos.z=j==3?250:-250;arg.pos.w=1;
            arg.dir.z=1;arg.scale=1;arg.speed=2;arg.life=3;arg.fade=0.7f;
            shot[j]=EftDisc_Create(&arg);if(!shot[j] || !shot[j]->work)goto fail;
        }
        stage=3;if(!gEftDisc || !(mgr=gEftDisc->mgr))goto fail;
        if(!TagCheckpointDiscPool_Prepare(shot,imported))goto fail;
        if(imported) {
            stage=4;
            if(!Port_CheckpointDiscGroupQueue((u32)&queue,sizeof(queue)) ||
               !TagCheckpointDiscQueue_CanApply(&queue,mgr,shot,4) ||
               !Port_CheckpointDiscGroupApply((u32)shot,4) ||
               !TagCheckpointDiscQueue_Apply(&queue,mgr,shot,4))goto fail;
            if(!TagCheckpointDiscPool_Restore())goto fail;
        }
        stage=5;if(!TagCheckpointDiscQueue_Capture(mgr,shot,4,&queue) || !Port_CheckpointDiscGroupStep((u32)shot,4,(u32)&queue,0))goto fail;
        if(!TagCheckpointDiscPool_Step(0))goto fail;
        memset(&atk,0,sizeof(atk));atk.pos.z=1;atk.scale=1;atk.life=90;atk.speed=2;
        /* Native release must choose logical 0 then 2, skipping automatic 1. */
        stage=6;if(!EftDisc_Throw(&atk) || !(((EftDisc *)shot[0]->work)->flags&EFT_DISC_FLYING) ||
           (((EftDisc *)shot[2]->work)->flags&EFT_DISC_FLYING))goto fail;
        stage=7;if(!EftDisc_Throw(&atk) || !(((EftDisc *)shot[2]->work)->flags&EFT_DISC_FLYING) ||
           (((EftDisc *)shot[1]->work)->flags&EFT_DISC_FLYING))goto fail;
        atk.objId=1;
        stage=8;if(!EftDisc_Throw(&atk) || !(((EftDisc *)shot[3]->work)->flags&EFT_DISC_FLYING))goto fail;
        stage=9;if(!TagCheckpointDiscQueue_Capture(mgr,shot,4,&queue) || !Port_CheckpointDiscGroupStep((u32)shot,4,(u32)&queue,1))goto fail;
        if(!TagCheckpointDiscPool_Step(1))goto fail;
    }
    if(failed)return 0;
    if(!gEftDisc || !(mgr=gEftDisc->mgr) || !(list=mgr->list))goto fail;
    if(tick>=31 && tick<=38) {
        for(i=0;i<4;i++){
            stage=30+i;if(!shot[i] || !shot[i]->work || ((EftDisc *)shot[i]->work)->age!=tick-30)goto fail;
            if(shot[i]->result&0x3f)Port_CheckpointDiscGroupContact(tick,i,shot[i]->result);
        }
        stage=10;if(!TagCheckpointDiscQueue_Capture(mgr,shot,4,&queue) || !Port_CheckpointDiscGroupStep((u32)shot,4,(u32)&queue,tick-29))goto fail;
        if(!TagCheckpointDiscPool_Step(tick-29))goto fail;
        if(tick==38) {
            if(!TagCheckpointDiscPool_Finish() || !Port_CheckpointDiscGroupFinish())goto fail;
            Port_CheckpointDiscGroupReport(1,0);return 1;
        }
    }
    if(tick==120) {
        stage=12;
        seen=0;for(task=list->head;task;task=task->next) {
            if(++seen>EFT_DISC_CAPACITY)goto fail;
            for(i=0;i<4;i++)if((void *)task==(void *)shot[i])goto fail;
        }
        seen=0;for(task=list->free;task;task=task->nextFree) {
            if(++seen>EFT_DISC_CAPACITY)goto fail;
            for(i=0;i<4;i++)if((void *)task==(void *)shot[i])counts[i]++;
        }
        for(i=0;i<4;i++) {
            if(counts[i]!=1 || !shot[i]->work)goto fail;
            for(j=0;j<sizeof(EftDisc);j++)if(((unsigned char *)shot[i]->work)[j])goto fail;
            for(j=0;j<EFT_DISC_CAPACITY;j++)if(mgr->node[j].task==shot[i])goto fail;
        }
        if(mgr->head[0] || mgr->tail[0] || mgr->head[1] || mgr->tail[1])goto fail;
        memset(shot,0,sizeof(shot));Port_CheckpointDiscGroupReport(1,1);return 1;
    }
    return -1;
fail:
    Port_CheckpointDiscGroupFailure(tick,stage);
    failed=1;for(i=0;i<4;i++)if(shot[i]){EftDisc_Kill(shot[i]);shot[i]=NULL;}
    Port_CheckpointDiscGroupReport(0,tick>=120);return 0;
}
#endif
