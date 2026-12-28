#include "../include/tag_checkpoint_action.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int32_t s32;typedef float f32;
typedef struct BtlTechBChr {unsigned char pad[0xdec];float kiBlastCharge;unsigned char tail[0x1600-0xdf0];} BtlTechBChr;
typedef struct BtlCapiChr {unsigned char pad[0xd78];float charge;unsigned char gap[0xdec-0xd7c];float blastCharge;unsigned char tail[0x1600-0xdf0];} BtlCapiChr;
static unsigned char source[0x1600],target[0x1600],wrong[0x1600];static int motion,bt4=1;
static struct {void *key,*data;} animationBuffers[64];static int animationBufferCount;
static int PortGame_IsBT4(void){return bt4;}
static s32 BtlAct_GetCurrent(BtlTechBChr *c){s32 v;memcpy(&v,(unsigned char *)c+0x948,4);return v;}
static s32 BtlAnim_GetId(BtlTechBChr *c){(void)c;return motion;}
static BtlCapiChr *BtlChar_FindByObjId(s32 id){return id==1?(BtlCapiChr *)source:id==2?(BtlCapiChr *)target:id==3?(BtlCapiChr *)wrong:NULL;}
#include "tag_checkpoint_ki_engine.inc"
static void put(unsigned char *p,uint32_t v){memcpy(p,&v,4);}
int main(void){
 static const float levels[]={0.1f,0.3f,0.5f,0.9f,1.0f};static const int clips[]={0x7d,0x86,0x89,0x8c,0x8f};
 TcAction state,decoded;unsigned char packet[TC_ACTION_PACKET_BYTES];unsigned i,j;int key,data;TcActionBinding a={0,3,0,0,source,sizeof(source)},b=a;b.fighter=target;
 for(i=0;i<5;i++)for(j=0;j<5;j++){
  memset(source,0,sizeof(source));put(source+0x948,0xaf);memcpy(source+0xdec,&levels[i],4);put(source+0xdf0,17);source[0xde8]=1;put(source+0xde0,37);put(source+0xdd0,0x3f000000);
  memcpy(target,source,sizeof(source));memcpy(wrong,source,sizeof(source));memset(target+0xdd0,0,36);memset(wrong+0xdd0,0,36);motion=clips[j];
  assert(TcAction_Capture(&a,&state) && TcAction_Encode(&state,packet,sizeof(packet)) && TcAction_Decode(packet,sizeof(packet),&decoded) && TcAction_Apply(&decoded,&b));
  assert(BtlKiBlast_GetCurrentKind((BtlTechBChr *)source)==BtlKiBlast_GetCurrentKind((BtlTechBChr *)target));
  assert(BtlCharApi_GetChargeRate(1)==BtlCharApi_GetChargeRate(2));
  if(levels[i]>=0.3f)assert(BtlKiBlast_GetCurrentKind((BtlTechBChr *)source)!=BtlKiBlast_GetCurrentKind((BtlTechBChr *)wrong));
  assert(BtlCharApi_GetChargeRate(1)!=BtlCharApi_GetChargeRate(3));assert(!memcmp(source+0xdd0,target+0xdd0,36));
 }
 assert(!PortGame_FindAnimationBuffer(&key) && animationBufferCount==0);
 animationBuffers[0].key=&key;animationBuffers[0].data=&data;animationBufferCount=1;
 assert(PortGame_FindAnimationBuffer(&key)==&data && !PortGame_FindAnimationBuffer(&data) && animationBufferCount==1);
 bt4=0;assert(PortGame_FindAnimationBuffer(&key)==&key && animationBufferCount==1);
 puts("PASS real ki kind/charge readers across five release clips and charge thresholds; unrestored controls differ; animation lookup never allocates");return 0;
}
