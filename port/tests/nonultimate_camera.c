/* Production presentation policy: native/tag modes and rush ownership. */
#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "../../src/battle/btl_camera_policy.c"
#include <assert.h>
#include <stdio.h>
static BtlCollChr fighters[4];
static BattleWork work;
static int enabled,fighting=1,tag,changing[4],rush[4],classes[4];
BtlSeq *gBtlSeq=(BtlSeq *)1;
int Port_TagOption(int id){assert(id==TAG_OPT_KEEP_NONULT_CAMERA);return enabled;}
int BtlSeq_IsFighting(void){return fighting;}
BattleWork *Battle_GetWork(void){return &work;}
int BtlChar_GetCount(void){return 4;}
BtlMgrChr *BtlChar_Get(int n){return (BtlMgrChr *)&fighters[n];}
BtlMgrChr *BtlChar_FindByObjId(int id){return id>=100 && id<104?BtlChar_Get(id-100):0;}
static int index_of(BtlMgrChr *c){for(int i=0;i<4;i++)if(c==BtlChar_Get(i))return i;assert(0);return 0;}
int BtlAct_GetCurrentClass(BtlMgrChr *c){return classes[index_of(c)];}
int BtlCharApi_IsChanging(int id){return changing[id-100];}
int BtlCharApi_IsInRushSequence(int id){return rush[id-100];}
int BtlCharApi_HasAuthoredCamera(int id){(void)id;return 1;}
int BattleSide_GetObjId(int actor){return 100+actor;}
int TagTeam_Active(void){return tag;}
int TagTeam_CameraActor(int actor){(void)actor;return 3;}
int main(void){
    assert(!Battle_CameraBlock(100));
    assert(Battle_CameraHasAuthored(100));
    enabled=1;
    for(tag=0;tag<=1;tag++) {
        for(int slot=-1;slot<=4;slot++) {
            classes[0]=slot;
            assert(Battle_CameraBlock(100)==(slot!=4));
            assert(Battle_CameraHasAuthored(100)==(slot==4));
        }
        classes[0]=4;changing[0]=1;
        assert(Battle_CameraBlock(100));changing[0]=0;
        classes[0]=4;classes[1]=-1;rush[1]=1;fighters[1].thr.atkSide=0;
        assert(!Battle_CameraBlock(100) && !Battle_CameraBlock(101));
        classes[0]=3;assert(Battle_CameraBlock(101));
        fighters[1].thr.atkSide=99;assert(Battle_CameraBlock(101));rush[1]=0;
        assert(Battle_CameraViewActor(1)==1);
        assert(!Battle_CameraBlock(999));
        fighting=0;assert(!Battle_CameraBlock(100));fighting=1;
        work.flags=BATTLE_FLAG_LOADING;assert(!Battle_CameraBlock(100));work.flags=0;
        gBtlSeq=0;assert(!Battle_CameraBlock(100));gBtlSeq=(BtlSeq *)1;
    }
    tag=1;classes[3]=4;
    /* An ultimate owner may also own a supporting participant's camera. */
    assert(Battle_CameraViewActor(1)==3);
    enabled=0;assert(Battle_CameraViewActor(1)==3);
    puts("PASS non-ultimate camera: default off, all modes/participants, transformation, ultimate/rush victim exceptions, intro/loading, render ownership.");
}
