from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2];s=(r/'src/battle/btl_char_mgr.c').read_text()
a=s.index('void BtlChars_UpdateFreeze(void)');b=s.index('\n}',a)+2;body=s[a:b]
a=s.index('void TagCombat_SuperSwatImpact(');body+='\n'+s[a:]
prefix=r'''
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef int s32;typedef unsigned char u8;
#define PORT_FIGHTER_CAPACITY 15
typedef struct {int freeze,freezeNext,freezeDelay;} BtlMgrChr;
static BtlMgrChr c[2];
BtlMgrChr *BtlChar_FindByObjId(int id){return id>=0 && id<2?c+id:0;}
BtlMgrChr *BtlChar_Get(int id){return c+id;}
int BtlChar_GetCount(void){return 2;}
int TagCombat_TransformBurstReady(void *p){(void)p;return 0;}
int BtlChar_TestFlag(void *p,int f){(void)p;(void)f;return 0;}
int TagTeam_Active(void){return 1;}
int BtlSeq_IsFighting(void){return 1;}
'''
main=r'''
int main(void){
 int i,held=0;TagCombat_SuperSwatImpact(1);
 assert(c[1].freezeNext==4 && c[1].freezeDelay==1 && !c[0].freezeNext);
 BtlChars_UpdateFreeze();assert(!c[1].freeze && !c[1].freezeDelay);
 for(i=0;i<6;i++){BtlChars_UpdateFreeze();held+=c[1].freeze>0;assert(!c[0].freeze);}
 assert(held==4 && !c[1].freeze && !c[1].freezeNext);
 c[1].freeze=7;TagCombat_SuperSwatImpact(1);assert(c[1].freeze==7 && !c[1].freezeNext);
 c[1].freeze=0;c[1].freezeNext=9;c[1].freezeDelay=2;
 TagCombat_SuperSwatImpact(1);assert(c[1].freezeNext==9 && c[1].freezeDelay==2);
 TagCombat_SuperSwatImpact(-1);
 puts("PASS actual swat scheduling/native freeze timers: one-frame entry delay, four local updates, no opponent stop and longer hit-stop preserved");
}
'''
with tempfile.TemporaryDirectory() as d:
 c=Path(d)/'swat.c';exe=Path(d)/'swat';c.write_text(prefix+body+main)
 subprocess.run(['gcc','-std=gnu99','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(c),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
