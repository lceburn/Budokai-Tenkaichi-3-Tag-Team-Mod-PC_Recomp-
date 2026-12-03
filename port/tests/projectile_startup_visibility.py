"""Exercise the production effect-visibility rule against its native policy."""
from pathlib import Path
import subprocess,tempfile

root=Path(__file__).resolve().parents[2]
source=(root/'src/battle/btl_scene.c').read_text()
start=source.index('s32 BtlScene_IsEffectHidden(')
body=source[start:source.index('\n#endif',source.index('    return result;',start))]
prefix=r'''
#include <assert.h>
#include <stdio.h>
typedef int s32;
#define BATTLE_FLAG_LOADING 0x2000
static int priority,hidden,frozen,changing,rush=-1,ready=1,fighting=1;
static struct {unsigned flags;} battle;
#define Battle_GetWork() (&battle)
static int BtlCharApi_IsHidden(int actor){(void)actor;return hidden;}
static int BtlCharApi_AnyFrozen(void){return frozen;}
static int BtlCharApi_IsFrozen(int actor){(void)actor;return frozen;}
static int BtlCharApi_IsInRushSequence(int actor){return actor==rush;}
static int BtlStage_IsReady(void){return ready;}
static int BtlCharApi_IsChanging(int actor){(void)actor;return changing;}
static int BtlCharApi_AnyCamPriority(void){return priority;}
static int BtlGame_IsFighting(void){return fighting;}
static int BtlCharApi_IsFighter(int actor){return actor>=0 && actor<15;}
'''
tests=r'''
int main(void){
    for(int actor=0;actor<15;actor++){
        priority=0;assert(!BtlScene_IsEffectHidden(actor,0));
        priority=1;assert(!BtlScene_IsEffectHidden(actor,0));
        assert(Native_IsEffectHidden(actor,0));
        priority=0;assert(!BtlScene_IsEffectHidden(actor,0));
    }
    unsigned cases=0;
    for(int actor=-1;actor<16;actor++)
    for(int kind=0;kind<7;kind++)
    for(hidden=0;hidden<2;hidden++)
    for(frozen=0;frozen<2;frozen++)
    for(changing=0;changing<2;changing++)
    for(rush=-1;rush<2;rush++)
    for(ready=0;ready<2;ready++)
    for(fighting=0;fighting<2;fighting++)
    for(int loading=0;loading<2;loading++){
        battle.flags=loading?BATTLE_FLAG_LOADING:0;
        priority=1;int original=Native_IsEffectHidden(actor,kind);
        int actual=BtlScene_IsEffectHidden(actor,kind);
        priority=0;int withoutCamera=Native_IsEffectHidden(actor,kind);
        int bypass=kind==0 && ready && fighting && !loading && BtlCharApi_IsFighter(actor);
        assert(actual==(bypass?withoutCamera:original));cases++;
    }
    printf("PASS: projectile startup visibility for 15 actors; %u policy cases retain owner hiding, rushes, stage transitions, intros and other effect kinds\n",cases);
}
'''
with tempfile.TemporaryDirectory(prefix='bt3-projectile-') as tmp:
    c=Path(tmp)/'visibility.c';exe=Path(tmp)/'visibility'
    c.write_text(prefix+'\n#define PORT 1\n'+body+'\n#undef PORT\n'+body.replace('BtlScene_IsEffectHidden','Native_IsEffectHidden')+tests)
    subprocess.run(['cc','-std=c99','-Wall','-Wextra','-fsanitize=address,undefined',str(c),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
