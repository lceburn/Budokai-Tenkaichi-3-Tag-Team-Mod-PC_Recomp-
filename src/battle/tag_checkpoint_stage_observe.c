#ifdef PORT
#include "common.h"
#include "battle/stg_a.h"
#include "battle/stg_d.h"
extern void *gStgNav;extern s32 Battle_GetStage(void);
extern s32 Port_CheckpointStageContinuation(u32,u32,u32,u32,u32);
/* Read-only observation. Never calls fixture preparation or stage tick events. */
int TagCheckpointStage_Observe(unsigned tick){
 if(!gBtlStage || !gStgRigid)return 0;
 return Port_CheckpointStageContinuation(tick,(u32)gBtlStage,Battle_GetStage(),(u32)gStgNav,(u32)gStgRigid);
}
#endif
