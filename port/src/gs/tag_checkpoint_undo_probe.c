#include "../../include/tag_checkpoint_undo.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned injected;
int Port_CheckpointUndoBegin(void){
 if(!getenv("BT3_CHECKPOINT_BATTLE_UNDO"))return 1;
 if(!getenv("BT3_CHECKPOINT_BATTLE_ARCHIVE") || !getenv("BT3_CHECKPOINT_DISC_BUILD_IN"))return 0;
 return TcUndo_Begin(16u*1024u*1024u,8192);
}
int Port_CheckpointUndoRemember(unsigned address,unsigned bytes){return TcUndo_Remember(address?Port_Ptr(address):NULL,bytes);}
int Port_CheckpointUndoFault(unsigned stage){const char *p=getenv("BT3_CHECKPOINT_BATTLE_UNDO");return TcUndo_Active() && !injected && p && atoi(p)==stage?(injected=1):0;}
int Port_CheckpointUndoActive(void){return TcUndo_Active();}
int Port_CheckpointUndoEnd(unsigned commit){
 size_t bytes=TcUndo_Bytes();unsigned ranges=TcUndo_Ranges();int ok;
 if(!TcUndo_Active())return 1;ok=commit?TcUndo_Commit():TcUndo_Rollback();
 fprintf(stderr,"checkpoint undo: %s %s ranges=%u bytes=%u\n",commit?"COMMIT":"ROLLBACK",ok?"PASS":"FAIL",ranges,(unsigned)bytes);return ok;
}
