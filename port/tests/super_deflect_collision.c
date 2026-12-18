#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "../../src/battle/eft_a.c"
#include <assert.h>
#include <stdio.h>
static int allegiance=-1,impactCount,lastImpact,lastOwner;static float lastScale;
static EftHitList records;
EftHitList *gEftHitList=&records;
int TagCombat_SuperDeflectedBy(void *task){(void)task;return allegiance;}
int BtlScene_IsTimeStopped(void){return 0;}
void Vec4_Sub(EftVec *d,EftVec *a,EftVec *b){*d=(EftVec){a->x-b->x,a->y-b->y,a->z-b->z,0};}
void Vec3_Normalize(EftVec *d,EftVec *s){(void)s;*d=(EftVec){0,0,1,0};}
void Vec4_Copy(EftVec *d,EftVec *s){*d=*s;}
int BtlCharApi_TestFlagA4(int id){(void)id;return 0;}
int BtlStage_HasFeature(int id){(void)id;return 1;}
int BtlCharApi_GetOpponentObjId(int id){return id^1;}
void BtlCharApi_GetNodePos(int id,int node,EftVec *out){(void)id;(void)node;*out=(EftVec){0,0,0,1};}
#undef EftImpact_SpawnBlast
int EftImpact_SpawnBlast(EftImpactArg *arg,float scale,float extra){(void)extra;impactCount++;lastImpact=arg->id;lastOwner=arg->objId;lastScale=scale;return 1;}
int main(void){
 EftHitRec rec={0};EftHitTask task={0};EftHitSrc src={0};EftHitDef def={0};int mode;
 rec.task=&task;rec.src=&src;src.def=&def;def.cls=1;rec.type=EFT_HIT_TECH;
 for(mode=0;mode<3;mode++)assert(EftHit_CanHit(&rec,mode));
 task.flags=EFT_TASK_DEFLECTED;
 for(mode=0;mode<3;mode++)assert(!EftHit_CanHit(&rec,mode));
 rec.type=EFT_HIT_BLAST;
 for(mode=0;mode<3;mode++)assert(!EftHit_CanHit(&rec,mode));
 task.flags=0;
 for(mode=0;mode<3;mode++)assert(EftHit_CanHit(&rec,mode));
 rec.task=0;assert(!EftHit_CanHit(&rec,1));rec.task=&task;rec.type=EFT_HIT_TECH;
 /* Re-armed contact is still an original super, with new collision allegiance. */
 src.objId=0;def.scale=1;def.impactFx=5;def.groundFx=7;def.impactScale=2;def.groundScale=3;
 allegiance=1;task.flags=0;EftHit_Add(&rec);
 assert(records.count==1 && records.rec[0].objId==1 && src.objId==0 && records.rec[0].src==&src);
 task.flags=EFT_TASK_HIT_STAGE;assert(EftHit_CalcResult(&rec)==5);
 EftHit_SpawnTechImpact(&records.rec[0]);assert(impactCount==1 && lastImpact==7 && lastScale==3 && lastOwner==1);
 task.flags=EFT_TASK_HIT_CHAR;EftHit_SpawnTechImpact(&records.rec[0]);
 assert(impactCount==2 && lastImpact==5 && lastScale==2);
 allegiance=-1;task.flags=0;EftHit_Add(&rec);assert(records.rec[1].objId==0);
 puts("PASS actual collision-pass gating prevents repeated contact/charge/clash after a super deflection and preserves normal ki eligibility");
}
