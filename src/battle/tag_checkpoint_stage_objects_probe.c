#ifdef PORT
#include "common.h"
#include "battle/stg_a.h"
#include "battle/stg_d.h"
extern void *gStgNav;
extern s32 Battle_GetStage(void),Port_CheckpointStageObjectsMode(void);
extern s32 Port_CheckpointStageObjectsSource(void);extern void Port_CheckpointStageObjectsCleanup(void);
extern s32 Port_CheckpointStageObjectsStep(u32,u32,u32,u32,u32);
extern void StgNav_UnblockObj(s32);
extern s32 Port_CheckpointContinuationObserving(u32),Port_CheckpointObjectsContinuation(u32,u32,u32,u32,u32);
extern void *memset(void *,s32,u32);
static s32 target(void){
 u32 i;if(!gBtlStage || !gBtlStage->objCount)return -1;
 for(i=0;i<gBtlStage->objCount;i++)if(gBtlStage->data->objDefs[i].hp>4 && (gBtlStage->objs[i].parts[0] || gBtlStage->objs[i].parts[2] || gBtlStage->objs[i].parts[4]))return i;
 return -1;
}
static s32 fallingTarget(void){
 u32 i,j;if(!gBtlStage)return -1;
 for(i=0;i<gBtlStage->objCount;i++){
  StgObj *o=&gBtlStage->objs[i];
  if(!o->parts[0] || o->parent!=-1 || o->pieceCount<2 || o->pieceCount>32 || (o->type&STG_OBJ_SPLASH) || (o->animEnd && o->animEnd<100))continue;
  for(j=0;j<o->pieceCount;j++)if(!o->pieces[j] || !o->pieces[j]->node || o->pieces[j]->node->keyCount!=1)break;
  if(j==o->pieceCount)return i;
 }
 return -1;
}
int TagCheckpointStageObjects_Early(unsigned tick){
 s32 id;StgBreakInfo info;Vec4 hit={3,-4,2,1};
 if(tick!=1 || Port_CheckpointStageObjectsMode()!=3 || !Port_CheckpointStageObjectsSource())return 1;
 id=fallingTarget();if(id<0 || !gStgRigid || gStgRigid->used)return 0;
 memset(&info,0,sizeof(info));StgNav_UnblockObj(id);return BtlStage_BreakObj(id,&hit,&info) && info.count>0;
}
int TagCheckpointStageObjects_Create(void){
 s32 mode=Port_CheckpointStageObjectsMode(),id,hp;if(!mode)return 1;if(!gBtlStage || !gBtlStage->objCount)return 0;
 if(mode==3)return 1;
 if(mode==2){BtlStage_ResetObjs(1);StgNav_UnblockObj(-1);return 1;}
 id=target();if(id<0)return 0;hp=gBtlStage->objs[id].hp;
 return hp>4 && !BtlStage_DamageObj(id,1) && gBtlStage->objs[id].hp==hp-1;
}
int TagCheckpointStageObjects_Tick(unsigned tick){
 s32 mode=Port_CheckpointStageObjectsMode(),id,hp;u32 i;if(!mode)return 1;
 if(Port_CheckpointContinuationObserving(tick))return Port_CheckpointObjectsContinuation(tick,(u32)gBtlStage,Battle_GetStage(),(u32)gStgNav,(u32)gStgRigid);
 if(tick==39){
  if(mode==3){
   StgObj *o;id=fallingTarget();if(id<0)return 0;o=&gBtlStage->objs[id];
   if(!(o->state&STG_OBJ_FALLING) || !BtlStage_IsObjBroken(id) || BtlStage_DamageObj(id,1) || o->hp)return 0;
   for(i=0;i<o->pieceCount;i++)if(o->pieces[i]->node->body<=0 || !StgRigid_Find(o->pieces[i]->node->body))return 0;
  }else if(mode==2){for(i=0;i<gBtlStage->objCount;i++)if(!BtlStage_IsObjBroken(i) || BtlStage_DamageObj(i,1) || gBtlStage->objs[i].hp)return 0;}
  else{id=target();if(id<0)return 0;hp=gBtlStage->objs[id].hp;if(hp<=1 || BtlStage_IsObjBroken(id) || BtlStage_DamageObj(id,1) || gBtlStage->objs[id].hp!=hp-1)return 0;}
 }
 if(tick==120 && mode==3){
  StgObj *o;id=fallingTarget();if(id<0)return 0;o=&gBtlStage->objs[id];if(o->state!=STG_OBJ_BROKEN || o->frame)return 0;
  for(i=0;i<o->pieceCount;i++)if(StgRigid_Find(o->pieces[i]->node->body))return 0;
  Port_CheckpointStageObjectsCleanup();
 }
 if(tick>=30 && tick<=39)return Port_CheckpointStageObjectsStep(tick-30,(u32)gBtlStage,Battle_GetStage(),(u32)gStgNav,(u32)gStgRigid);
 return 1;
}
#endif
