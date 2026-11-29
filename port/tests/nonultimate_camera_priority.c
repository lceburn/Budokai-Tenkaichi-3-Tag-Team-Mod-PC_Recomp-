/* Real rendering selection must not alter the simulation's priority query. */
#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "../../src/battle/btl_cam.c"
#include <assert.h>
#include <stdio.h>
static BtlCam camera;
BtlCam *gBtlCam=&camera;
static int tag=1,block[4],priority[4],demo[4],share[4];
int TagTeam_Active(void){return tag;}
int TagTeam_Count(void){return 4;}
int Battle_CameraBlock(int obj){return block[obj-100];}
int BattleSide_GetObjId(int actor){return actor+100;}
int BtlClash_State(int actor){(void)actor;return 0;}
int BtlClash_Opponent(int actor){(void)actor;return -1;}
int BtlCharApi_HasCamPriority(int obj){return priority[obj-100];}
int DemoCam_FighterActive(int actor){return demo[actor];}
int TagTeam_ShareClashCamera(int actor){return share[actor];}
int Battle_GetMode(void){return 0;}
int BattleSide_GetControl(int side){(void)side;return 0;}
int BattleReplay_IsActive(void){return 0;}
int BtlCharApi_GetMgrUnk134(void){return 0;}
int D_002FF280[2];
int main(void){
    priority[0]=1;share[0]=1;block[0]=1;
    assert(BtlCam_GetPriorityView()==0 && BtlCam_PriorityView(1)==-1);
    demo[2]=1;share[2]=1;
    assert(BtlCam_GetPriorityView()==0 && BtlCam_PriorityView(1)==2);
    share[2]=0;assert(BtlCam_PriorityView(1)==-1);
    block[0]=0;assert(BtlCam_PriorityView(1)==0);
    tag=0;block[0]=1;camera.views[0].priority=2;camera.views[1].priority=0;
    assert(BtlCam_GetPriorityView()==0 && BtlCam_PriorityView(1)==-1);
    camera.views[1].priority=1;
    assert(BtlCam_GetPriorityView()==0 && BtlCam_PriorityView(1)==1);
    assert(camera.views[0].priority==2 && camera.views[1].priority==1);
    puts("PASS camera presentation: all participants filtered; concurrent ultimate still shared only when enabled; native simulation priorities unchanged.");
}
