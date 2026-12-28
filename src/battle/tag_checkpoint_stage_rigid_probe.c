#ifdef PORT
#include "common.h"
#include "battle/stg_d.h"
extern s32 Port_CheckpointRigidEnabled(void),Port_CheckpointRigidStep(u32,u32);
extern s32 Port_CheckpointStageObjectsMode(void);
extern s32 Port_CheckpointContinuationObserving(u32),Port_CheckpointRigidContinuation(u32,u32);
/* Uses the real native constructors, updates (through normal stage ticks),
   allocator and release functions. No debris-body behavior is replaced. */
int TagCheckpointStageRigid_Create(void){
    s32 i,id;Vec4 p={100,-100,200,1},push={3,-4,2,1},spin={.1f,.15f,-.05f,1};
    if(!Port_CheckpointRigidEnabled())return 1;
    if(Port_CheckpointStageObjectsMode()==3)return 1; /* real map destruction owns these bodies */
    if(!gStgRigid || gStgRigid->used || gStgRigid->active || gStgRigid->free)return 0;
    for(i=0;i<4;i++){p.x+=20;id=StgRigid_Create(&p,1+i*.25f,0);if(id!=i+1)return 0;StgRigid_Launch(id,&push,i%3);}
    StgRigid_Release(2);StgRigid_Release(4);return 1;
}
int TagCheckpointStageRigid_Tick(unsigned tick){
    s32 a,b;Vec4 p={80,-90,180,1};
    if(!Port_CheckpointRigidEnabled())return 1;
    if(!gStgRigid)return 0;
    if(Port_CheckpointContinuationObserving(tick))return Port_CheckpointRigidContinuation(tick,(u32)gStgRigid);
    if(tick>=30 && tick<=38)return Port_CheckpointRigidStep(tick-30,(u32)gStgRigid);
    if(tick==39){
        if(Port_CheckpointStageObjectsMode()==3)return Port_CheckpointRigidStep(9,(u32)gStgRigid);
        a=StgRigid_Create(&p,1,0);b=StgRigid_Create(&p,1.5f,0);
        if(a!=4 || b!=2 || !StgRigid_Find(1) || !StgRigid_Find(3))return 0;
        StgRigid_Release(3);StgRigid_Release(1);StgRigid_Release(a);StgRigid_Release(b);
        if(gStgRigid->active || !gStgRigid->free || gStgRigid->free->id!=2)return 0;
        return Port_CheckpointRigidStep(9,(u32)gStgRigid);
    }
    return 1;
}
#endif
