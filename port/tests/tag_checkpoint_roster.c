#include "../include/tag_checkpoint_roster.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct NativeActor {unsigned char fighter[0x1600],gauge[0x38],object[TC_ANIM_OBJECT_BYTES],face[TC_BLINK_FACE_BYTES],ground[TC_GROUND_NATIVE_BYTES],volumeWork[TC_VOL_WORK_BYTES],volumeParts[2][TC_VOL_PART_BYTES],motion[2][TC_MOTION_MAX],node[2][TC_POSE_NATIVE_BYTES];} NativeActor;
typedef struct Fixture {NativeActor actor[15];unsigned char contacts[60];} Fixture;
static Fixture source,target,before;static TcRosterActorBinding sb[15],tb[15];
static unsigned char packet[TC_ROSTER_PACKET_MAX],again[TC_ROSTER_PACKET_MAX],bad[TC_ROSTER_PACKET_MAX];
static void put(unsigned char *p,unsigned n){memcpy(p,&n,4);}static unsigned get(const unsigned char *p){unsigned n;memcpy(&n,p,4);return n;}
static void put16(unsigned char *p,unsigned n){p[0]=n;p[1]=n>>8;}
static TcRosterBinding setup(Fixture *f,TcRosterActorBinding *a,unsigned count,unsigned address){
 unsigned i,j;TcRosterBinding b={count,a,{15,f->contacts,sizeof(f->contacts)}};memset(f,0,sizeof(*f));memset(a,0,15*sizeof(*a));
 for(i=0;i<count;i++){
  NativeActor *n=&f->actor[i];TcRosterActorBinding *r=&a[i];r->core=(TcFighterBinding){i,3+i,0,0,n->fighter,n->gauge,sizeof(n->fighter),sizeof(n->gauge)};
  put(n->fighter+0x948,11);put(n->fighter+0x10,0x3f800000);put(n->gauge,100);
  r->blink=(TcBlinkBinding){n->object,n->face,sizeof(n->object),sizeof(n->face)};put(n->face+4,3);put(n->face+8,60);put(n->face+0x20,address);
  r->ground=(TcGroundBinding){n->ground,sizeof(n->ground)};put(n->ground,0x20000060);put(n->ground+4,0x40);put(n->ground+0x14,0x41a00000);put(n->ground+0x24,0xbf800000);put(n->ground+0x40,0x80);put(n->ground+0x54,0xbf800000);n->ground[0x44]=0xa5;
  r->volumes.object=n->object;r->volumes.objectBytes=sizeof(n->object);r->volumes.work=n->volumeWork;r->volumes.workBytes=sizeof(n->volumeWork);r->volumes.count=2;
  for(j=0;j<2;j++){put(n->volumeParts[j],j);put(n->volumeParts[j]+4,j?168:0);put(n->volumeParts[j]+8,address+0x900000);put(n->volumeParts[j]+0x20,0x42c80000);r->volumes.part[j]=(TcVolumeLocalPart){j?168:0,j,n->volumeParts[j],sizeof(n->volumeParts[j])};}
  put(n->volumeWork+0x2030,1);put(n->volumeWork+0x20,0x42c80000);
  r->objectAddress=address+i*0x10000;
  put(n->object+0xf50,address+0x800000);put(n->object+0xfa0,r->objectAddress+0xf60);put(n->object+0xfa4,r->objectAddress+0xf80);
  put(n->object+0x1410,2);put(n->object+0x1620,1);
  put(n->object+0x1030,0x00000201);put(n->object+0x1070,0x01000302);put(n->object+0x1074,r->objectAddress+0x1010);
  put(n->object+0x1440,0x00000201);put(n->object+0x1010,0x3f800000);put(n->object+0x1038,0x3f000000);
  put(n->object+0x1654,0x3f000000);
  put(n->object+0x950,0x42c80000);put(n->object+0xf60,0x42c80000);put(n->object+0xf80,0x42b40000);
  r->animation.actor=i;r->animation.chara=3+i;r->animation.object=n->object;r->animation.objectBytes=sizeof(n->object);
  r->animation.address[0]=address+i*0x10000;r->animation.motion[0]=n->motion[0];r->animation.motionBytes[0]=sizeof(n->motion[0]);
  put(n->object+0xb40,r->animation.address[0]);put(n->object+0xb44,0x41f00000);put16(n->object+0xb48,5);put16(n->object+0xb4a,1);
  put16(n->motion[0]+2,30);put16(n->motion[0]+6,37);put16(n->motion[0]+148,1);put16(n->motion[0]+150,2);put16(n->motion[0]+170,30);
  r->pose.actor=i;r->pose.chara=3+i;r->pose.count=2;
  for(j=0;j<2;j++){unsigned id=j?168:0;put(n->node[j]+8,id);put(n->node[j]+16,0x3f800000);r->pose.node[j]=(TcPoseLocalNode){id,n->node[j],sizeof(n->node[j])};}
 }
 put(f->contacts,1);return b;
}
int main(void){
 static const unsigned counts[]={1,4,10,15};unsigned c,i;size_t bytes,n,at,last;
 for(c=0;c<4;c++){
  TcRosterBinding a=setup(&source,sb,counts[c],0x11000000),b=setup(&target,tb,counts[c],0x22000000);
  assert(TcRoster_Capture(&a,packet,sizeof(packet),&bytes));assert(TcRoster_Validate(packet,bytes));
  for(i=0;i<b.count;i++){put(target.actor[i].fighter+0xdec,0x3f400000);put(target.actor[i].fighter+0xdf0,17);put(target.actor[i].fighter+0x15a0,0x42c80000);put(target.actor[i].object+0xd30,0x3f000000);put(target.actor[i].face+8,20);put(target.actor[i].object+0xa40,0x04000000);put(target.actor[i].volumeParts[0]+0x20,0x44000000);put(target.actor[i].volumeWork+0x20,0x44000000);put(target.actor[i].fighter+0x49c,2);put(target.actor[i].fighter+0x558,10);put(target.actor[i].fighter+0x55c,20);put(target.actor[i].fighter+0x560,0x40);put(target.actor[i].ground,0);put(target.actor[i].ground+0x14,0x44000000);target.actor[i].ground[0x44]=0x5a;put(target.actor[i].object+0x1010,0x40000000);put(target.actor[i].object+0x1038,0x41000000);put(target.actor[i].object+0x1654,0x3e800000);put(target.actor[i].object+0x950,0x44000000);put(target.actor[i].object+0xf60,0x44000000);put(target.actor[i].object+0xfa0,tb[i].objectAddress+0xf80);put(target.actor[i].object+0xfa4,tb[i].objectAddress+0xf60);put(target.actor[i].object+0xfa8,1);put(target.actor[i].fighter+0x948,0);put(target.actor[i].gauge,1);put(target.actor[i].object+0xc78,0x40000000);target.actor[i].node[0][0]=0xa5;put(target.actor[i].node[0]+16,0x40000000);}
  assert(TcRoster_Preflight(&b,packet,bytes));assert(TcRoster_Apply(&b,packet,bytes));
  assert(TcRoster_Capture(&b,again,sizeof(again),&n) && n==bytes && !memcmp(packet,again,n));
  assert(get(target.actor[0].object+0xfa0)==tb[0].objectAddress+0xf60 && get(target.actor[0].object+0xfa4)==tb[0].objectAddress+0xf80);
  assert(get(target.actor[0].object+0xf50)==0x22800000 && get(target.actor[0].object+0x950)==0x42c80000);
  assert(get(target.actor[0].object+0x1074)==tb[0].objectAddress+0x1010 && get(target.actor[0].object+0x1654)==0x3f000000);
  assert(get(target.actor[0].ground)==0x20000060 && get(target.actor[0].ground+0x14)==0x41a00000 && target.actor[0].ground[0x44]==0x5a);
  assert(get(target.actor[0].volumeParts[0]+8)==0x22900000 && get(target.actor[0].volumeParts[0]+0x20)==0x42c80000 && get(target.actor[0].volumeWork+0x20)==0x42c80000);
  assert(get(target.actor[0].face+8)==60 && get(target.actor[0].face+0x20)==0x22000000);
  assert(target.actor[0].node[0][0]==0xa5 && get(target.actor[0].object+0xb40)==0x22000000);
  /* A missing binding in the LAST actor must not partly restore actor zero. */
  put(target.actor[0].gauge,17);before=target;tb[b.count-1].pose.node[1].bytes=8;
  assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));tb[b.count-1].pose.node[1].bytes=TC_POSE_NATIVE_BYTES;
  at=32;last=at;for(i=0;i<b.count;i++){last=at;at+=get(packet+at+24);}
  memcpy(bad,packet,bytes);put(bad+last+get(bad+last+24)-4,0x7fc00000);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  memcpy(bad,packet,bytes);put(bad+get(bad+16)+16,0x80000000); /* malformed final contact row */
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  /* Malformed late object/sphere selectors must not partly write actor zero. */
  memcpy(bad,packet,bytes);
  put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+16,3);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  /* Secondary-motion parent cycles, topology mismatches and nonfinite phases
     are rejected before actor zero is touched. */
  memcpy(bad,packet,bytes);
  put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+32+4*(TC_BODY_WORDS+2+16+1),1);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  put(target.actor[b.count-1].object+0x1074,0x1234);before=target;
  assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));
  put(target.actor[b.count-1].object+0x1074,tb[b.count-1].objectAddress+0x1010);before=target;
  memcpy(bad,packet,bytes);
  put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+32+4*(TC_BODY_WORDS+395),0x7fc00000);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  /* Invalid late ground normal and missing/aliased ground bindings fail
     before any actor or contact writes. */
  memcpy(bad,packet,bytes);put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_BODY_BYTES+32+7*4,0x7fc00000);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  tb[b.count-1].ground.bytes=0;assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));tb[b.count-1].ground.bytes=TC_GROUND_NATIVE_BYTES;
  if(b.count>1){unsigned char *saved=tb[1].ground.tail;tb[1].ground.tail=tb[0].ground.tail;assert(!TcRoster_Apply(&b,packet,bytes));tb[1].ground.tail=saved;}
  memcpy(bad,packet,bytes);put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_BODY_BYTES+TC_GROUND_BYTES+104+412+8,0x7fc00000);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  tb[b.count-1].volumes.part[1].bytes=0;assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));tb[b.count-1].volumes.part[1].bytes=TC_VOL_PART_BYTES;
  if(b.count>1){unsigned char *saved=tb[b.count-1].volumes.part[0].data;tb[b.count-1].volumes.part[0].data=tb[0].volumes.part[0].data;assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));tb[b.count-1].volumes.part[0].data=saved;
   saved=tb[b.count-1].volumes.work;tb[b.count-1].volumes.work=tb[0].volumes.work;assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));tb[b.count-1].volumes.work=saved;}
  memcpy(bad,packet,bytes);put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_BODY_BYTES+TC_GROUND_BYTES+get(packet+last+28)+32+38*4,0x200);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  assert(get(target.actor[0].fighter+0x49c)==2);
  memcpy(bad,packet,bytes);put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_BODY_BYTES+TC_GROUND_BYTES+get(packet+last+28)+TC_CUT_BYTES+32+4,6);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  if(b.count>1){unsigned char *saved=tb[b.count-1].blink.face;tb[b.count-1].blink.face=tb[0].blink.face;assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));tb[b.count-1].blink.face=saved;}
  /* Late invalid alternate-hand state must reject the whole actor group. */
  memcpy(bad,packet,bytes);put(bad+last+32+TC_FIGHTER_CORE_BYTES+224+5*4,2);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  memcpy(bad,packet,bytes);put(bad+last+32+TC_FIGHTER_CORE_BYTES+TC_ACTION_PACKET_BYTES+TC_FLAGS_PACKET_BYTES+TC_BODY_BYTES+TC_GROUND_BYTES+get(packet+last+28)+TC_CUT_BYTES+TC_BLINK_BYTES+32,0x7fc00000);
  assert(!TcRoster_Apply(&b,bad,bytes) && !memcmp(&before,&target,sizeof(target)));
  /* A foreign sphere link in the LAST actor must fail before any write. */
  put(target.actor[b.count-1].object+0xfa0,0x1234);before=target;
  assert(!TcRoster_Apply(&b,packet,bytes) && !memcmp(&before,&target,sizeof(target)));
  put(target.actor[b.count-1].object+0xfa0,tb[b.count-1].objectAddress+0xf60);before=target;
  if(b.count>1){void *saved=tb[1].core.fighter;tb[1].core.fighter=tb[0].core.fighter;assert(!TcRoster_Apply(&b,packet,bytes));tb[1].core.fighter=saved;}
  assert(!TcRoster_Apply(&b,packet,bytes-1) && !memcmp(&before,&target,sizeof(target)));
 }
 puts("PASS composite 1/4/10/15-fighter restore; action dependency staged; motion/node/body links local; object and sweep state restored; late actor/contact failures and overlapping live buffers rejected before writes");return 0;
}
