/* Collaborators for the actual production visibility update. */
#include <assert.h>
#include <stdio.h>
static BtlMgrChr fighters[2];static BtlMgrObj models[2];
static int tag,fighting=1,blocked[2],flags[2][0x140];
int BtlChar_GetCount(void){return 2;}
BtlMgrChr *BtlChar_Get(int i){return &fighters[i];}
BtlMgrObj *BtlChar_GetObj(BtlMgrChr *c){return &models[c-fighters];}
int TagTeam_Active(void){return tag;}
int BtlSeq_IsFighting(void){return fighting;}
int BtlChar_TestFlag(BtlMgrChr *c,int f){return flags[c-fighters][f];}
int Battle_CameraBlock(int obj){return blocked[obj-100];}
