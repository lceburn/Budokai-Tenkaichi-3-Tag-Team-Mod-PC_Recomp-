"""Exercise production burst eligibility and native freeze policy under sanitizers.

The native game fixtures cover actual model swaps, contacts and rollback. This
small harness isolates the ordinary-duel freeze path and overlapping starters.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
action = (root / "src/battle/btl_char_action.c").read_text()
helpers = action[action.index("static u8 transformBurstTicks["):action.index("void BtlAct_Update(BtlActChr *chr) {")]
manager = (root / "src/battle/btl_char_mgr.c").read_text()
freeze = manager[manager.index("void BtlChars_UpdateFreeze(void) {"):manager.index("/* Sets bit 1 of every fighter object's flags:")]
prefix = r'''
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "battle/tag_combat_options.h"
typedef int s32;
typedef unsigned int u32;
typedef unsigned char u8;
#define TAG_TEAM_CAPACITY 15
#define PORT_FIGHTER_CAPACITY 15
#define TAG_OPT_TRANSFORM_BURST 1
typedef struct {
    int player;
    struct {int current;} act;
    struct {int unk0;} form;
    int motion,flag125,flag126,flag127,freeze,freezeNext,freezeDelay;
} BtlActChr;
typedef BtlActChr BtlMgrChr;
static BtlMgrChr fighters[3];
static int enabled,stopped,tag;
static int Port_TagOption(int id){(void)id;return enabled;}
static int BtlChars_IsTimeStopped(void){return stopped;}
static int BtlAnim_GetId(BtlActChr *c){return c->motion;}
static int BtlChar_GetCount(void){return 3;}
static BtlMgrChr *BtlChar_Get(int i){return &fighters[i];}
static int TagTeam_Active(void){return tag;}
static int BtlSeq_IsFighting(void){return 1;}
static int BtlChar_TestFlag(BtlMgrChr *c,int flag){
    return flag==0x125?c->flag125:flag==0x126?c->flag126:c->flag127;
}
'''
main = r'''
static void setup(void){
    int i;memset(fighters,0,sizeof(fighters));
    for(i=0;i<3;i++){fighters[i].player=i;TagCombat_Reset(i);}
    fighters[0].act.current=0xEC;fighters[0].motion=0x179;
    fighters[0].flag125=1;enabled=1;stopped=tag=0;
}
int main(void){
    int action,motion;
    setup();assert(TagCombat_TransformBurstReady(&fighters[0]));
    BtlChars_UpdateFreeze();assert(fighters[1].freeze==0);
    setup();enabled=0;BtlChars_UpdateFreeze();assert(fighters[1].freeze==1);
    setup();stopped=1;assert(!TagCombat_TransformBurstReady(&fighters[0]));
    BtlChars_UpdateFreeze();assert(fighters[1].freeze==1 && stopped==1);
    setup();fighters[2].flag125=1;BtlChars_UpdateFreeze();
    assert(fighters[0].freeze==1 && fighters[1].freeze==1 && fighters[2].freeze==0);
    setup();fighters[1].freeze=5;BtlChars_UpdateFreeze();
    assert(fighters[1].freeze==4); /* Real impact hit-stop still counts down. */
    setup();fighters[0].act.current=0xED;fighters[0].motion=0x191;
    BtlChars_UpdateFreeze();assert(fighters[1].freeze==1);
    setup();tag=1;enabled=0;BtlChars_UpdateFreeze();
    assert(fighters[1].freeze==0); /* Tag cinematic policy still owns its pauses. */
    setup();
    for(action=0;action<0x140;action++)for(motion=0;motion<0x200;motion++){
        int expected=motion==0x179 && (action==0xEC || action==0xEE || action==0xEF || action==0xF0);
        fighters[0].act.current=action;fighters[0].motion=motion;
        assert(TagCombat_TransformBurstReady(&fighters[0])==expected);
    }
    setup();transformBurstTicks[0]=18;transformBurstPhase[0]=2;
    assert(TagCombat_TransformBurstActive(&fighters[0]));
    stopped=1;assert(!TagCombat_TransformBurstActive(&fighters[0]));stopped=0;
    fighters[0].act.current=0xB;assert(TagCombat_TransformBurstActive(&fighters[0]));
    fighters[0].act.current=0x70;assert(!TagCombat_TransformBurstActive(&fighters[0]));
    TagCombat_Reset(0);assert(!transformBurstTicks[0] && !transformBurstPhase[0]);
    puts("PASS: post-swap eligibility, native pauses, overlapping starters and real hit-stop");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / "burst.c"
    exe = Path(directory) / "burst"
    source.write_text(prefix + helpers + freeze + main)
    subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-Werror", "-g",
                    "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                    "-I" + str(root / "include"), str(source), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
