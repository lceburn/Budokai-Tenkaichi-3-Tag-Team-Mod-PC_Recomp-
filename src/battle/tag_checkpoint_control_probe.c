#ifdef PORT
#include "common.h"
#include "battle/tag_team.h"
#include "../../port/include/tag_checkpoint_control.h"
#include <string.h>
extern s32 Port_CheckpointControlMode(void),Port_CheckpointControlTransfer(u32,u32,u32,u32),TagTeam_CheckpointControl(TcControl *,s32),Battle_GetStage(void);
extern s32 Port_CheckpointControlContinuation(u32,u32,u32,u32,u32),Port_CheckpointContinuationObserving(u32);
extern s32 Port_CheckpointControlAudit(u32,u32,u32);
extern void Port_CheckpointControlReport(u32,u32,u32);
int TagCheckpointControl_Tick(unsigned tick){
 TcControl s,again;s32 mode=Port_CheckpointControlMode(),ok=0;if(!mode || (tick!=30 && tick!=120 && !Port_CheckpointContinuationObserving(tick)))return 1;
 if(Port_CheckpointContinuationObserving(tick))return TagTeam_CheckpointControl(&s,0) && Port_CheckpointControlContinuation(tick,(u32)&s,sizeof(s),Battle_GetStage(),TagTeam_Count());
 if(tick==120)return TagTeam_CheckpointControl(&s,0) && Port_CheckpointControlAudit((u32)&s,sizeof(s),tick);
 if(mode==1){if(!TagTeam_CheckpointControl(&s,0))goto done;}
 if(!Port_CheckpointControlTransfer((u32)&s,sizeof(s),Battle_GetStage(),TagTeam_Count()))goto done;
 if(mode==2 && (!TagTeam_CheckpointControl(&s,1) || !TagTeam_CheckpointControl(&again,0) || memcmp(&s,&again,sizeof(s))))goto done;ok=Port_CheckpointControlAudit((u32)&s,sizeof(s),tick);
 done:Port_CheckpointControlReport(mode,ok,TagTeam_Count());return ok;
}
#endif
