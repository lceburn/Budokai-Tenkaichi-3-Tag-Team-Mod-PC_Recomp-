/* Collaborators for the actual BtlCam_UpdateOverride dispatch body. */
#include <assert.h>
#include <stdio.h>
static BtlCam camera;
BtlCam *gBtlCam=&camera;
static int tag,split,net,replay,priority=-1,local=-1,visible=4,demo,blocked,updates,selected=-1;
static int nativeSharedActor=-1;
static int BtlCam_PriorityView(int presentation){assert(presentation);return priority;}
int TagTeam_Active(void){return tag;}
int Battle_IsSplitScreen(void){return split;}
int BattleReplay_IsActive(void){return replay;}
int TagNet_Active(void){return net;}
int TagTeam_VisibleViews(void){return visible;}
int TagTeam_ViewActor(int view){return view;}
int Battle_CameraViewActor(int actor){return actor;}
int BattleSide_GetObjId(int actor){return actor+100;}
void BtlCharApi_GetCamPose(int obj,Vec4 *pos,Vec4 *rot){(void)obj;(void)pos;(void)rot;}
void BtlCam_SelectView(int actor){selected=actor;gBtlCam->cur=&camera.views[actor];}
void BtlCam_SetLayout(int layout,int apply){(void)layout;(void)apply;}
void BtlCam_ApplyView(int apply){(void)apply;}
int BtlCam_GetDefaultView(void){return 0;}
int Port_NetView(void){return local;}
int DemoCam_IsActive(void){return demo;}
int DemoCam_CameraBlocked(void){return blocked;}
int DemoCam_Update(void){updates++;return 0;}
int DemoCam_ApplyFighter(int actor,View *view,Vec4 *eye){(void)actor;(void)view;(void)eye;return !blocked;}
int TagBeam_ShowcaseCamera(void){return 0;}
int TagLobby_TestCamera(void){return 0;}
void TagModeRush_CheckCameras(int shared){(void)shared;}
