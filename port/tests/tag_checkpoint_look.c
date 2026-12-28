#include "../include/tag_checkpoint_look.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int32_t s32;typedef struct Vec4 {float x,y,z,w;} Vec4;
typedef struct Look {Vec4 offset,dir;float height;s32 enabled,tracking,snap;} Look;typedef Look BtlCtlLook;
/* Minimal views for the extracted routine. The native game fixture checks the
   complete head/neck matrix and collision geometry continuation separately. */
typedef struct BtlCtlChr {unsigned char pad[0x15a0];Look look;unsigned char tail[0x1600-0x15d0];} BtlCtlChr;
typedef struct BtlCtlObj {unsigned char pad[0x970];Vec4 outPos;unsigned char rest[0x1670-0x980];} BtlCtlObj;
typedef struct BtlCtlNode {unsigned char pad[0x40];Vec4 unk40;} BtlCtlNode;
typedef struct Fixture {BtlCtlChr chr;BtlCtlObj obj;BtlCtlNode node;} Fixture;
static Fixture source,target,wrong,before;static unsigned char packet[TC_LOOK_BYTES],again[TC_LOOK_BYTES],bad[TC_LOOK_BYTES];
_Static_assert(offsetof(BtlCtlChr,look)==0x15a0 && offsetof(BtlCtlObj,outPos)==0x970,"fixture layout changed");
BtlCtlObj *BtlChar_GetObj(BtlCtlChr *c){return &((Fixture *)c)->obj;}
BtlCtlNode *BtlObj_GetNode(BtlCtlObj *o,s32 id){assert(id==0x2f);return &((Fixture *)((unsigned char *)o-sizeof(BtlCtlChr)))->node;}
s32 BtlChars_IsTimeStopped(void){return 0;}
void BtlChar_ResetLook(BtlCtlChr *c){(void)c;assert(0);}
void Vec4_Sub(Vec4 *o,Vec4 *a,Vec4 *b){o->x=a->x-b->x;o->y=a->y-b->y;o->z=a->z-b->z;o->w=a->w-b->w;}
void Vec4_Scale(Vec4 *o,Vec4 *a,float k){o->x=a->x*k;o->y=a->y*k;o->z=a->z*k;o->w=a->w*k;}
void Vec4_Add(Vec4 *o,Vec4 *a,Vec4 *b){o->x=a->x+b->x;o->y=a->y+b->y;o->z=a->z+b->z;o->w=a->w+b->w;}
#include "tag_checkpoint_look_engine.inc"
static void put(unsigned char *p,unsigned n){memcpy(p,&n,4);}static unsigned get(const unsigned char *p){unsigned n;memcpy(&n,p,4);return n;}
static TcLookBinding binding(Fixture *f){TcLookBinding b={(unsigned char *)&f->chr,(unsigned char *)&f->obj,sizeof(f->chr),sizeof(f->obj)};return b;}
int main(void){TcLook state,decoded;TcLookBinding a=binding(&source),b=binding(&target);unsigned i,differed=0;
 memset(&source,0,sizeof(source));source.chr.look.offset=(Vec4){2,3,4,0};source.chr.look.dir=(Vec4){0.3f,0.4f,0.5f,0};source.chr.look.height=12;source.chr.look.enabled=source.chr.look.tracking=1;
 for(i=0;i<14;i++){float v=(i+1)*0.03f;memcpy((unsigned char *)&source.obj+0xd20+i*4,&v,4);}
 target=source;target.chr.look.offset=(Vec4){100,200,300,0};target.chr.look.height=400;put((unsigned char *)&target.obj+0xd30,0);put((unsigned char *)&target.obj+0x940,0x22222222);put((unsigned char *)&target.chr+0x49c,2);wrong=target;
 assert(TcLook_Capture(&a,&state) && TcLook_Encode(&state,packet,sizeof(packet)) && TcLook_Decode(packet,sizeof(packet),&decoded) && TcLook_Apply(&decoded,&b));
 assert(TcLook_Capture(&b,&decoded) && TcLook_Encode(&decoded,again,sizeof(again)) && !memcmp(packet,again,sizeof(packet)));
 for(i=0;i<120;i++){
  source.obj.outPos=target.obj.outPos=wrong.obj.outPos=(Vec4){i*0.07f,10,20,1};source.node.unk40=target.node.unk40=wrong.node.unk40=(Vec4){2,3+i*0.01f,4,1};
  BtlChar_UpdateLookOffset(&source.chr);BtlChar_UpdateLookOffset(&target.chr);BtlChar_UpdateLookOffset(&wrong.chr);
  assert(!memcmp(&source.chr.look,&target.chr.look,sizeof(Look)));if(memcmp(&source.chr.look,&wrong.chr.look,sizeof(Look)))differed=1;
 }
 assert(differed && get((unsigned char *)&target.obj+0x940)==0x22222222 && get((unsigned char *)&target.chr+0x49c)==2);before=target;
 decoded=state;decoded.word[0]=0x7fc00000;assert(!TcLook_Apply(&decoded,&b) && !memcmp(&before,&target,sizeof(target)));
 decoded=state;decoded.word[9]=2;assert(!TcLook_Apply(&decoded,&b));decoded=state;decoded.word[25]=0x7f800000;assert(!TcLook_Apply(&decoded,&b));
 for(i=0;i<TC_LOOK_BYTES;i++)assert(!TcLook_Decode(packet,i,&decoded));memcpy(bad,packet,sizeof(bad));bad[16]=1;assert(!TcLook_Decode(bad,sizeof(bad),&decoded));
 puts("PASS native head-offset smoothing for 120 updates after restore; head/neck quaternion/weight bits match; unrestored control differs; resource/view fields retained; malformed data rejected");return 0;}
