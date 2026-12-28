/* Directed simulation fixture, never a normal-play or admission hook. */
#ifdef PORT
#include "battle/eft_p.h"
#include "battle/eft_ae.h"
#include <string.h>
extern s32 Port_CheckpointDiscFlightEnabled(void);
extern s32 Port_CheckpointDiscClone(u32,u32,u32),Port_CheckpointDiscEqual(u32,u32,u32);
extern void Port_CheckpointDiscFlightReport(u32,u32,u32);
extern s32 Port_CheckpointDiscTraceBegin(void),Port_CheckpointDiscTraceApply(u32,u32);
extern s32 Port_CheckpointDiscTraceStep(u32,u32,u32),Port_CheckpointDiscTraceFinish(void);
/* Same native task layout; eft_o.h and eft_p.h use different partial views. */
extern void EftDisc_Update(EftPTask *);
int TagCheckpointDiscFlight_Fixture(void) {
    EftDiscArg arg;EftPTask *a=NULL,*b=NULL;EftDisc *work;unsigned i,steps=0,restoredAge=0;int ok=0,imported;
    if(!Port_CheckpointDiscFlightEnabled())return 0;
    imported=Port_CheckpointDiscTraceBegin();if(imported<0)goto done;
    memset(&arg,0,sizeof(arg));arg.dir.z=1;arg.scale=1;arg.speed=2;arg.life=3;arg.fade=0.7f;arg.kind=1;
    a=EftDisc_Create(&arg);if(!a || !a->work)goto done;
    for(i=0;i<4;i++)EftDisc_Update(a);
    work=a->work;if(!work || work->age!=4 || !(work->flags&EFT_DISC_ALIVE))goto done;
    b=EftDisc_Create(&arg);if(!b || a==b || a->work==b->work)goto done;
    /* Both constructors independently bind common model/texture resource
       0x239. The codec restores numeric state, never sender resource pointers. */
    if(imported) {
        if(!Port_CheckpointDiscTraceApply((u32)b,0x239))goto done;
    }else if(!Port_CheckpointDiscClone((u32)a,(u32)b,0x239) || !Port_CheckpointDiscEqual((u32)a,(u32)b,0x239))goto done;
    if(!Port_CheckpointDiscTraceStep((u32)(imported?b:a),0,0x239))goto done;
    restoredAge=4;
    for(i=0;i<8;i++) {
        EftDisc_Update(a);EftDisc_Update(b);
        if(!imported && !Port_CheckpointDiscEqual((u32)a,(u32)b,0x239))goto done;
        if(!Port_CheckpointDiscTraceStep((u32)(imported?b:a),i+1,0x239))goto done;
        steps++;
    }
    if(((EftDisc *)a->work)->age!=12 || ((EftDisc *)b->work)->age!=12)goto done;
    if(!Port_CheckpointDiscTraceFinish())goto done;
    ok=1;
done:
    if(a)EftDisc_Kill(a);
    if(b)EftDisc_Kill(b);
    Port_CheckpointDiscFlightReport(ok,restoredAge,steps);return ok;
}
/* Case 101 uses the actual task scheduler between snapshots. These globals
   belong to native rollback memory; host-side trace bookkeeping tolerates
   re-execution of an earlier step. No normal battle calls this fixture. */
int TagCheckpointDiscFrame_Tick(unsigned tick) {
    static EftPTask *shot;
    static int imported,failed;
    EftDiscArg arg;unsigned step,i,visited,found;BtlTaskList *list;BtlTask *at;
    extern void Port_CheckpointDiscFrameReport(u32,u32,u32);
    extern void Port_CheckpointDiscExpiryReport(u32);
    if(tick<26 || tick>116)return -1;
    if(tick==26) {
        shot=NULL;failed=0;imported=Port_CheckpointDiscTraceBegin();
        if(imported<0)goto fail;
    }
    if(failed)return 0;
    if((tick==26 && !imported) || (tick==30 && imported)) {
        memset(&arg,0,sizeof(arg));arg.dir.z=1;arg.scale=1;arg.speed=2;arg.life=3;arg.fade=0.7f;arg.kind=1;
        shot=EftDisc_Create(&arg);if(!shot || !shot->work)goto fail;
        if(imported && !Port_CheckpointDiscTraceApply((u32)shot,0x239))goto fail;
    }
    if(tick>=30 && tick<=38) {
        step=tick-30;
        if(!shot || !shot->work || ((EftDisc *)shot->work)->age!=4+step ||
           !(((EftDisc *)shot->work)->flags&EFT_DISC_ALIVE) ||
           !Port_CheckpointDiscTraceStep((u32)shot,step,0x239))goto fail;
        if(tick==38) {
            if(!Port_CheckpointDiscTraceFinish())goto fail;
            Port_CheckpointDiscFrameReport(1,4,8);return 1;
        }
    }
    if(tick>=39) {
        if(!shot || !gEftDisc || !gEftDisc->mgr || !gEftDisc->mgr->list)goto fail;
        list=gEftDisc->mgr->list;found=0;visited=0;
        for(at=list->head;at;at=at->next) {
            if(++visited>EFT_DISC_CAPACITY)goto fail;
            if((void *)at==(void *)shot)found++;
        }
        if(tick<116) {
            /* Do not dereference a task until its active membership is known. */
            if(found!=1 || !shot->work || ((EftDisc *)shot->work)->age!=tick-26)goto fail;
        }else {
            if(found)goto fail;
            for(i=0;i<EFT_DISC_CAPACITY;i++)if(gEftDisc->mgr->node[i].task==shot)goto fail;
            if(gEftDisc->mgr->head[0] || gEftDisc->mgr->tail[0])goto fail;
            found=0;visited=0;
            for(at=list->free;at;at=at->nextFree) {
                if(++visited>EFT_DISC_CAPACITY)goto fail;
                if((void *)at==(void *)shot)found++;
            }
            if(found!=1)goto fail;
            /* The normal Term callback clears this task's fixed pool work. */
            for(i=0;i<sizeof(EftDisc);i++)if(((unsigned char *)shot->work)[i])goto fail;
            shot=NULL;Port_CheckpointDiscExpiryReport(1);return 1;
        }
    }
    return -1;
fail:
    failed=1;if(shot){EftDisc_Kill(shot);shot=NULL;}
    Port_CheckpointDiscFrameReport(0,0,0);return 0;
}
#endif
