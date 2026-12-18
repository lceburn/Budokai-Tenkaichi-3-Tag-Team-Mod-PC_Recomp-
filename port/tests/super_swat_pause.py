"""Exercise the production swat scheduler and animation-only advance gate."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
s=(r/'src/battle/btl_char_mgr.c').read_text();a=s.index('static u8 superSwatTicks[');body=s[a:]
s=(r/'src/battle/btl_char_status_anim.c').read_text()
a=s.index('s32 BtlAnim_Advance(BtlStatChr *chr, s32 flags)');b=s.index('\n}',a)+2;body+='\n'+s[a:b]
a=s.index('void BtlAnim_SuperSwatContact(');body+='\n'+s[a:]
prefix=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int s32;typedef unsigned u32;typedef unsigned char u8;typedef float f32;
#define TAG_TEAM_CAPACITY 15
#define BTL_ANIM_FLAG_BLENDING 1
#define BTL_ANIM_FLAG_END 2
typedef struct {float frame,prevFrame,length,step,blend,blendStep;} BtlAnimObj;
typedef struct {BtlAnimObj anim;} BtlMgrObj;
typedef struct {int side,action,freeze,freezeNext,freezeDelay,id,prevStall,stall;BtlMgrObj obj;} BtlMgrChr;
typedef BtlMgrChr BtlStatChr;
static BtlMgrChr c[2];static int starts,samples;
BtlMgrChr *BtlChar_FindByObjId(int id){return id>=0 && id<2?c+id:0;}
BtlMgrObj *BtlChar_GetObj(BtlMgrChr *chr){return &chr->obj;}
int BtlAnim_GetId(BtlMgrChr *chr){return chr->id;}
void BtlObjAnim_SamplePose(void *p){(void)p;samples++;}
void BtlObjPose_CalcMatrices(void *p){(void)p;}
void BtlAnim_Play(BtlMgrChr *chr,int id,float blend){assert(blend==0);starts++;chr->id=id;chr->obj.anim=(BtlAnimObj){0,0,10,1,blend,1};}
void BtlChar_ClearFlag(void *p,int f){(void)p;(void)f;}
void BtlChar_SetHeldFlag(void *p,int f){(void)p;(void)f;}
float TagGiant_AnimationStep(void *p){(void)p;return 1;}
float TagBalance_Recovery(int side){(void)side;return 1;}
void BtlAnim_SuperSwatContact(void *);
'''
main=r'''
int main(void){
 int i;c[0].side=0;c[1].side=1;c[1].action=0x67;c[1].id=0xF7;
 c[0].obj.anim=(BtlAnimObj){0,0,100,1,0,1};
 c[1].freezeNext=7;c[1].freezeDelay=2;
 TagCombat_SuperSwatImpact(1);TagCombat_DrawSwat(&c[1]);
 assert(c[1].id==0xF9 && c[1].obj.anim.frame==4 && starts==1 && samples==1);
 assert(c[1].freeze==0 && c[1].freezeNext==7 && c[1].freezeDelay==2);
 c[1].action=0x3B;assert(TagCombat_SuperSwatEnter(&c[1]) && starts==1);
 for(i=0;i<15;i++){
  assert(!BtlAnim_Advance(&c[1],0));assert(c[1].obj.anim.frame==4);
  BtlAnim_Advance(&c[0],0);assert(c[0].obj.anim.frame==i+1);
 }
 BtlAnim_Advance(&c[1],0);assert(c[1].obj.anim.frame==5);
 TagCombat_SuperSwatImpact(1);TagCombat_DrawSwat(&c[1]);c[1].action=0xC0;
 BtlAnim_Advance(&c[1],0);assert(c[1].obj.anim.frame==5 && !TagCombat_SuperSwatEnter(&c[1]));
 TagCombat_SuperSwatImpact(-1);TagCombat_ResetSwat(-1);
 TagCombat_SuperSwatImpact(1);TagCombat_ResetSwat(1);assert(!TagCombat_SuperSwatEnter(&c[1]));
 puts("PASS production swat: same-frame contact pose, no second blend, 15 animation-only updates, other fighter advances, freeze timers unchanged, interrupts/reset clear hold");
}
'''
with tempfile.TemporaryDirectory() as d:
 c=Path(d)/'swat.c';exe=Path(d)/'swat';c.write_text(prefix+body+main)
 subprocess.run(['gcc','-std=gnu99','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(c),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
