#ifndef TAG_CHECKPOINT_BATTLE_AUDIT_H
#define TAG_CHECKPOINT_BATTLE_AUDIT_H
#include <stddef.h>
int TcBattleAudit_View(unsigned,const unsigned char **,size_t *);
/* Local synchronous diagnostic scope only. Record copies bytes; inactive is a
   no-op. No candidate publication, network input or native reconstruction. */
int TcBattleAudit_Record(unsigned,const unsigned char *,size_t);
int Port_CheckpointBattlePlanEnabled(void);
/* Explicit-test, trusted local bridge. Copies a validated portable packet into
   an independent read-only scope. Not a normal-room packet handler. */
int Port_CheckpointWholeExport(unsigned,unsigned,unsigned);
int Port_CheckpointWholeImport(unsigned,unsigned,unsigned,unsigned);
int Port_CheckpointWholeUndoCommit(void);
/* Optional same-frame native handoff diagnostic; never used by normal rooms. */
int Port_CheckpointWholeExchange(void);
void Port_CheckpointWholeRetainedReport(unsigned,unsigned);
int Port_CheckpointWholeFreshEnabled(void);
int Port_CheckpointWholeFreshLoad(unsigned,unsigned);
int Port_CheckpointWholeFreshBind(void);
#endif
