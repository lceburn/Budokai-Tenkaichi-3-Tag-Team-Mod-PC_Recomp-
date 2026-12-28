#include "../include/tag_checkpoint_blink.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int32_t s32;typedef uint32_t u32;
typedef struct EyeTable {u32 count;} EyeTable;
/* Minimal service views for the verbatim routine. Native binding/layout is
   separately exercised in the paired game test. */
typedef struct BobjMdl {EyeTable *eyeTex;} BobjMdl;
typedef struct BobjObj {BobjMdl mdl;unsigned char pad[0xa40-sizeof(BobjMdl)];u32 flags;unsigned char rest[0x1670-0xa44];} BobjObj;
typedef struct BobjFace {u32 link,flags;s32 blinkWait,blinkTime,eye;u32 eyeForced;unsigned char rest[0x70-24];} BobjFace;
_Static_assert(offsetof(BobjObj,flags)==0xa40 && offsetof(BobjFace,blinkWait)==8,"fixture binding layout changed");
typedef struct Fixture {BobjObj obj;BobjFace face;uint32_t rng;unsigned draws;} Fixture;
static Fixture source,target,wrong,before,*active;static EyeTable eyes={4};static unsigned char packet[TC_BLINK_BYTES],bad[TC_BLINK_BYTES];
int rand(void){active->draws++;active->rng=active->rng*1103515245u+12345u;return (active->rng>>16)&32767;}
#include "tag_checkpoint_blink_engine.inc"
static TcBlinkBinding binding(Fixture *f){TcBlinkBinding b={(unsigned char *)&f->obj,(unsigned char *)&f->face,sizeof(f->obj),sizeof(f->face)};return b;}
static void setup(Fixture *f,unsigned wait,unsigned flags){memset(f,0,sizeof(*f));f->obj.mdl.eyeTex=&eyes;f->obj.flags=flags;f->face.flags=3;f->face.blinkWait=wait;f->face.blinkTime=2;f->face.eyeForced=2;f->rng=1234;}
static void run(Fixture *f){active=f;BtlObjFace_StepBlink(&f->obj,&f->face);}
int main(void){unsigned kind,i,differed;TcBlink state,decoded;TcBlinkBinding a,b;
 for(kind=0;kind<3;kind++){
  setup(&source,3,kind==1?0x4000000:kind==2?0x8000000:0);setup(&target,47,0x40000);wrong=target;source.face.link=0x11111111;target.face.link=0x22222222;
  memset(source.face.rest,0xa5,sizeof(source.face.rest));memset(target.face.rest,0x5a,sizeof(target.face.rest));a=binding(&source);b=binding(&target);
  assert(TcBlink_Capture(&a,&state) && TcBlink_Encode(&state,packet,sizeof(packet)) && TcBlink_Decode(packet,sizeof(packet),&decoded) && TcBlink_Apply(&decoded,&b));
  differed=0;for(i=0;i<240;i++){
   if(i==17){source.obj.flags&=~0xc000000u;target.obj.flags&=~0xc000000u;}
   run(&source);run(&target);run(&wrong);
   assert(source.rng==target.rng && source.draws==target.draws && !memcmp(&source.face.blinkWait,&target.face.blinkWait,16));
   if(source.rng!=wrong.rng || source.draws!=wrong.draws || source.face.eye!=wrong.face.eye)differed=1;
  }
  assert(differed && target.face.link==0x22222222 && target.face.rest[0]==0x5a && (target.obj.flags&0x40000));
  before=target;decoded=state;decoded.word[1]=6;assert(!TcBlink_Apply(&decoded,&b) && !memcmp(&before,&target,sizeof(target)));
  decoded=state;decoded.eyeMask=1;assert(!TcBlink_Apply(&decoded,&b));decoded=state;decoded.flags=1;assert(!TcBlink_Apply(&decoded,&b));
  for(i=0;i<TC_BLINK_BYTES;i++)assert(!TcBlink_Decode(packet,i,&decoded));memcpy(bad,packet,sizeof(bad));bad[28]=1;assert(!TcBlink_Decode(bad,sizeof(bad),&decoded));
 }
 puts("PASS native blink/forced-eye continuation for 240 updates with identical RNG calls; unrestored controls diverge; resource links/mouth bytes/other object flags retained; malformed state rejected");return 0;}
