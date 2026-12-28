#include "../include/tag_checkpoint_ground.h"
#include "battle/btl_char_coll.h"
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
_Static_assert(offsetof(BtlCollObjWork,ground)==0x18030,"ground layout changed");
typedef struct Fixture {BtlCollChr chr;BtlCollObj obj;BtlCollObjWork work;unsigned char flags[256],raised[256];Vec4 delta;int damage,ring,waterOn;float water;} Fixture;
static Fixture source,target,wrong;static unsigned char packet[TC_GROUND_BYTES],bad[TC_GROUND_BYTES];
static Fixture *fixture(BtlCollChr *c){return (Fixture *)c;}
BtlCollObj *BtlChar_GetObj(BtlCollChr *c){return &fixture(c)->obj;}
BtlCollPose *BtlChar_GetPos(BtlCollChr *c){return &c->pose;}
void BtlChar_GetSnapDelta(BtlCollChr *c,Vec4 *v,s32 a,s32 b){assert(a==0 && b==1);*v=fixture(c)->delta;}
f32 BtlUtil_LengthXZ(Vec4 *v){return sqrtf(v->x*v->x+v->z*v->z);}
s32 BtlChar_TestFlag(BtlCollChr *c,s32 bit){return fixture(c)->flags[bit];}
void BtlChar_SetFlag(BtlCollChr *c,s32 bit){fixture(c)->flags[bit]=1;}
void BtlChar_ClearFlag(BtlCollChr *c,s32 bit){fixture(c)->flags[bit]=0;}
void BtlChar_SetHeldFlag(BtlCollChr *c,s32 bit){Fixture *f=fixture(c);f->raised[bit]=!f->flags[bit];f->flags[bit]=1;}
s32 BtlChar_IsFlagRaised(BtlCollChr *c,s32 bit){return fixture(c)->raised[bit];}
static Fixture *active;
s32 BtlChar_IsStage4Or27(void){return active->ring;}
s32 BtlStage_GetWaterLevel(f32 *v){*v=active->water;return active->waterOn;}
f32 BtlCharApi_GetHeight(s32 id){(void)id;return 40;}
void BtlMember_Damage(BtlCollChr *c,s32 amount,s32 mode){assert(mode==0);fixture(c)->damage+=amount;}
/* Generated verbatim by tag_checkpoint_ground_engine.py. */
#include "tag_checkpoint_ground_engine.inc"
static TcGroundBinding bind(Fixture *f){TcGroundBinding b={(unsigned char *)&f->work+0x18020,TC_GROUND_NATIVE_BYTES};return b;}
static void setup(Fixture *f,unsigned kind){
 memset(f,0,sizeof(*f));f->obj.work=&f->work;f->chr.pose.pos.y=5;f->chr.pose.unk20.y=2;f->chr.pose.velY=10;f->delta.y=2;f->work.ground.nrm.y=-1;
 if(kind==1){f->work.hitFlags=0x3e0;f->flags[0xa]=1;f->work.ground.pos.y=20;}
 if(kind==2){f->work.ground.pos.y=100;f->chr.pose.pos.y=60;f->waterOn=1;f->water=10;}
 if(kind==3){f->ring=1;f->work.ground.pos.y=0;f->work.ground.flags=0;}
}
static void run(Fixture *f){active=f;BtlColl_UpdateGround(&f->chr);}
int main(void){
 unsigned kind,i;TcGround state,decoded;TcGroundBinding a,b;unsigned char before[TC_GROUND_NATIVE_BYTES];
 for(kind=0;kind<4;kind++){
  setup(&source,kind);setup(&target,kind);a=bind(&source);b=bind(&target);
  ((unsigned char *)&source.work)[0x18064]=0xa5;((unsigned char *)&target.work)[0x18064]=0x5a;
  assert(TcGround_Capture(&a,&state) && TcGround_Encode(&state,packet,sizeof(packet)) && TcGround_Decode(packet,sizeof(packet),&decoded));
  target.work.ground.pos.y=kind==2?-5000:5000;target.work.ground.flags=0xc0;target.work.hitFlags=0;
  wrong=target;wrong.obj.work=&wrong.work;
  assert(TcGround_Apply(&decoded,&b));assert(target.obj.work==&target.work && ((unsigned char *)&target.work)[0x18064]==0x5a);
  run(&source);run(&target);run(&wrong);
  assert(!memcmp(&source.chr.pose,&target.chr.pose,sizeof(source.chr.pose)) && !memcmp(source.flags,target.flags,256) && !memcmp(source.raised,target.raised,256) && source.damage==target.damage);
  assert(memcmp(&source.chr.pose,&wrong.chr.pose,sizeof(source.chr.pose)) || memcmp(source.flags,wrong.flags,256) || source.damage!=wrong.damage);
  if(kind==0)assert(source.chr.pose.pos.y==-2 && source.chr.pose.velY==0 && source.flags[0xf]);
  if(kind==1)assert(source.damage==1800 && source.flags[0x20] && source.flags[0x1f]);
  if(kind==2)assert(source.chr.pose.velY==5 && source.flags[0x11]);
  if(kind==3)assert(source.flags[7]);
  memcpy(before,b.tail,sizeof(before));for(i=0;i<TC_GROUND_BYTES;i++)assert(!TcGround_Decode(packet,i,&decoded));
  memcpy(bad,packet,sizeof(bad));bad[16]=1;assert(!TcGround_Decode(bad,sizeof(bad),&decoded));
  decoded=state;decoded.word[3]=0x7fc00000;assert(!TcGround_Apply(&decoded,&b) && !memcmp(before,b.tail,sizeof(before)));
 }
 state.word[3]=0x7f7fffff;assert(TcGround_Apply(&state,&b)); /* native no-ground FLT_MAX sentinel */
 puts("PASS restored native landing, break damage, water entry and ring-out decisions; unrestored controls differ; unknown bytes/local work links retained; malformed data rejected");return 0;
}
