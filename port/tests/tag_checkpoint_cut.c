#include "../include/tag_checkpoint_cut.h"
#include "battle/btl_char_cam.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
_Static_assert(offsetof(ChrCamChr,cut)==0x4c0,"cut offset changed");
typedef struct Fixture {ChrCamChr chr;unsigned char flags[317];int view;} Fixture;
static Fixture source,target,before;static unsigned char packet[TC_CUT_BYTES],bad[TC_CUT_BYTES];
s32 BtlChar_TestFlag(ChrCamChr *c,s32 bit){return ((Fixture *)c)->flags[bit];}
void BtlChar_SetFlag(ChrCamChr *c,s32 bit){((Fixture *)c)->flags[bit]=1;}
#include "tag_checkpoint_cut_engine.inc"
int main(void){unsigned kind,i;TcCut state,decoded,untouched;TcCutBinding a={(unsigned char *)&source.chr,sizeof(source.chr)},b={(unsigned char *)&target.chr,sizeof(target.chr)};
 for(kind=0;kind<3;kind++){
  memset(&source,0,sizeof(source));memset(&target,0,sizeof(target));target.view=3;target.chr.cam.distMode=2;((unsigned char *)&target.chr)[0x4c8]=0xa5;
  target.chr.cut.timer=19;target.chr.cut.total=30;target.chr.cut.flags=CHRCUT_F_PRIORITY;
  if(kind){source.chr.cut.unk0=1;source.chr.cut.unk4=25;source.chr.cut.total=30;source.chr.cut.timer=kind==1?20:0;source.chr.cut.flags=CHRCUT_F_PRIORITY|CHRCUT_F_SNAP_END|CHRCUT_F_RATE_END|(kind==2?CHRCUT_F_HOLD:0);source.chr.cut.unk88=CHRCUT_NODE_OPP|3;source.chr.cut.unk8C=-1;}
  assert(ChrCam_IsCutActive(&target.chr));assert(TcCut_Capture(&a,&state) && TcCut_Encode(&state,packet,sizeof(packet)) && TcCut_Decode(packet,sizeof(packet),&decoded) && TcCut_Apply(&decoded,&b));
  assert(ChrCam_IsCutActive(&source.chr)==ChrCam_IsCutActive(&target.chr));assert(target.view==3 && target.chr.cam.distMode==2 && ((unsigned char *)&target.chr)[0x4c8]==0xa5);
  if(kind){ChrCam_EndCut(&source.chr);ChrCam_EndCut(&target.chr);assert(!ChrCam_IsCutActive(&target.chr));assert(!memcmp(source.flags,target.flags,sizeof(source.flags)) && target.flags[0xcd] && target.flags[0xd1]);}
  before=target;untouched=state;
  for(i=0;i<sizeof(packet);i++){decoded=untouched;assert(!TcCut_Decode(packet,i,&decoded) && !memcmp(&decoded,&untouched,sizeof(decoded)));}
  decoded=state;decoded.word[38]=0x200;assert(!TcCut_Apply(&decoded,&b) && !memcmp(&before,&target,sizeof(target)));
  decoded=state;decoded.word[2]=0x7fc00000;assert(!TcCut_Apply(&decoded,&b));
  decoded=state;decoded.word[32]=0x80000001;assert(!TcCut_Apply(&decoded,&b));
  decoded=state;decoded.word[36]=31;decoded.word[37]=30;assert(!TcCut_Apply(&decoded,&b));
  memcpy(bad,packet,sizeof(bad));bad[16]=1;assert(!TcCut_Decode(bad,sizeof(bad),&decoded));
 }
 puts("PASS native inactive/running/held cut ownership and end flags after restore; local view/preset and padding retained; invalid nodes/timers/flags/nonfinite fields/truncation rejected");return 0;}
