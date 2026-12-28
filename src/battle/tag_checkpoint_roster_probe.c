#ifdef PORT
#include "common.h"
#include "battle/tag_team.h"
#include "battle/btl_char_mgr.h"
#include "battle/btl_char_move.h"
#include "battle/bobj_a.h"
#include <string.h>
extern BtlMgrChr *BtlChar_Get(s32);extern BtlMgrGauge *BtlMember_GetActiveGauge(BtlMgrChr *);
extern void *BtlChar_GetObj(BtlMgrChr *);extern u32 TagContact_CheckpointAddress(void);
extern s32 Port_CheckpointRosterStep(u32,u32,u32,u32),Port_CheckpointRosterEnabled(void),Port_CheckpointRosterImporting(void);
extern s32 Port_CheckpointRosterAttackHistory(void),Port_CheckpointRosterSourceAttack(void),Port_CheckpointRosterSourceAction(void);extern void BtlAct_Request(BtlMgrChr *,s32),BtlAct_ClearQueue(BtlMgrChr *),BtlAct_PrepareAttack(BtlMgrChr *,s32);
extern s32 Port_CheckpointRosterPrepareLayers(u32);
extern s32 Port_CheckpointCompanionAttack(void),Port_CheckpointCompanionAction(void);
extern s32 Port_CheckpointContinuationObserving(u32),Port_CheckpointRosterContinuation(u32,u32,u32,u32);
extern s32 Port_CheckpointCombinedContext(u32,u32),Battle_GetStage(void);
extern void BtlChar_Place(BtlMgrChr *,Vec4 *,Vec4 *,s32);extern s32 BtlStage_FindZoneNear(s32,Vec4 *);
extern void Port_CheckpointHistoryAudit(u32,u32,u32,u32);extern s32 BtlChar_TestFlag(BtlMgrChr *,s32);
static void historyAudit(unsigned tick,unsigned phase){
 u32 rows[15][5];s32 i,n=TagTeam_Count();if(n<1 || n>15 || (tick!=30 && tick!=31))return;
 for(i=0;i<n;i++){BtlMgrChr *c=BtlChar_Get(i);if(c->curMember<0 || c->curMember>=c->memberCount)return;rows[i][0]=i;rows[i][1]=TagTeam_Target(i);memcpy(&rows[i][2],(u8 *)&c->members[c->curMember]+0xa0,4);rows[i][3]=BtlChar_TestFlag(c,3);rows[i][4]=BtlChar_TestFlag(c,0xb1);}
 Port_CheckpointHistoryAudit(tick,phase,n,(u32)rows);
}
int TagCheckpointRoster_Context(void){return Port_CheckpointCombinedContext(Battle_GetStage(),TagTeam_Count());}
/* Read-only local bindings. No fixture preparation, action requests or capture/apply.
   Outputs are published together only after the entire active roster validates. */
int TagCheckpointRoster_Describe(u32 descriptors[15][8],unsigned *count){
 u32 staged[15][8];s32 i,n=TagTeam_Count();
 if(!descriptors || !count || n<1 || n>15)return 0;
 for(i=0;i<n;i++){
  BtlMgrChr *c=BtlChar_Get(i);s32 m;void *gauge,*object;
  if(!c || c->memberCount<1 || c->memberCount>BTL_CHR_MEMBER_MAX)return 0;
  m=c->curMember;if(m<0 || m>=c->memberCount)return 0;
  gauge=BtlMember_GetActiveGauge(c);object=BtlChar_GetObj(c);
  if(!gauge || !object)return 0;
  staged[i][0]=i;staged[i][1]=c->members[m].chara;staged[i][2]=c->members[m].costume;staged[i][3]=m;
  staged[i][4]=(u32)c;staged[i][5]=(u32)gauge;staged[i][6]=(u32)object;staged[i][7]=0;
 }
 memcpy(descriptors,staged,n*sizeof(staged[0]));*count=n;return 1;
}
int TagCheckpointRoster_Tick(unsigned tick){
 u32 descriptors[15][8];s32 i,n=TagTeam_Count();
 if(!Port_CheckpointRosterEnabled())return 1;
 /* Prepare local storage before the checkpoint boundary, never during apply. */
 if(tick==25 && Port_CheckpointRosterSourceAttack())for(i=0;i<n;i++)if(!Port_CheckpointRosterPrepareLayers((u32)BtlChar_GetObj(BtlChar_Get(i))))return 0;
 if(tick==26 && Port_CheckpointRosterImporting()){
  BtlMgrChr *c=BtlChar_Get(0);BtlMovePose *pose=(BtlMovePose *)&c->pose;Vec4 p=pose->pos,r=pose->rot;p.x+=120;p.z-=50;
  BtlChar_Place(c,&p,&r,BtlStage_FindZoneNear(-1,&p));
  if(Port_CheckpointRosterAttackHistory()){BtlAct_ClearQueue(c);BtlAct_PrepareAttack(c,0x70);BtlAct_Request(c,0x70);}
 }
 if(tick==26 && !Port_CheckpointRosterImporting() && Port_CheckpointRosterSourceAttack()){BtlMgrChr *c=BtlChar_Get(0);s32 action=Port_CheckpointRosterSourceAction();BtlAct_ClearQueue(c);if(action==0x70)BtlAct_PrepareAttack(c,action);BtlAct_Request(c,action);}
 if(tick==26 && !Port_CheckpointRosterImporting() && Port_CheckpointCompanionAttack()){
  BtlMgrChr *c;s32 action=Port_CheckpointCompanionAction();if(n<3)return 0;c=BtlChar_Get(2);BtlAct_ClearQueue(c);if(action==0x70)BtlAct_PrepareAttack(c,action);BtlAct_Request(c,action);
 }
 if(tick<30 || (tick>38 && tick!=120 && !Port_CheckpointContinuationObserving(tick)))return 1;
 if(tick==30 && !Port_CheckpointRosterImporting()){
  if(n<2)return 0;
  for(i=Port_CheckpointRosterSourceAttack()?1:0;i<2;i++){
   BobjObj *o=(BobjObj *)BtlChar_GetObj(BtlChar_Get(i));
   o->hit.x=o->hit.y=o->hit.z=0;o->hit.r0=4;o->hit.r1=3;o->hit.r2=2;o->hit.nodeMask=1;o->hit.hitIndex=0;o->hit.sphere=i==0;
   BtlObjHit_BuildVolumes(o);
   if(!o->work || (i==0?o->work->atkSphereCount!=1:o->work->atkObbCount!=1))return 0;
  }
 }

 {unsigned count;if(!TagCheckpointRoster_Describe(descriptors,&count) || count!=(unsigned)n)return 0;}
 if(Port_CheckpointContinuationObserving(tick))return Port_CheckpointRosterContinuation(tick,n,(u32)descriptors,TagContact_CheckpointAddress());
 {s32 ok;historyAudit(tick,0);ok=Port_CheckpointRosterStep(tick==120?9:tick-30,n,(u32)descriptors,TagContact_CheckpointAddress());historyAudit(tick,1);return ok;}
}
#endif
