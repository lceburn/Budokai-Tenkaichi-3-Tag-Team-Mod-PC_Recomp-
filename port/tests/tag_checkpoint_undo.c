#include "../include/tag_checkpoint_undo.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void){
 unsigned char state[128],original[128],other[8];unsigned i;
 for(i=0;i<sizeof(state);i++)state[i]=i;memcpy(original,state,sizeof(state));
 assert(TcUndo_Remember(NULL,0));assert(!TcUndo_Commit() && !TcUndo_Rollback());
 assert(!TcUndo_Begin(0,1) && !TcUndo_Begin(1,0));
 assert(TcUndo_Begin(128,8));assert(!TcUndo_Begin(128,8));
 assert(TcUndo_Remember(state,64));memset(state,0xff,64);
 /* Repeated and contained registration must retain the ORIGINAL baseline. */
 assert(TcUndo_Remember(state,64) && TcUndo_Remember(state+8,16));
 assert(TcUndo_Remember(state+64,64));memset(state+64,0xfe,64);
 assert(TcUndo_Bytes()==128 && TcUndo_Ranges()==2);
 assert(TcUndo_Rollback() && !memcmp(state,original,128));
 /* A failed registration poisons commit, but every earlier write rolls back. */
 assert(TcUndo_Begin(64,2) && TcUndo_Remember(state,64));memset(state,0,64);
 assert(!TcUndo_Remember(other,sizeof(other)) && !TcUndo_Commit());
 assert(TcUndo_Rollback() && !memcmp(state,original,128));
 assert(TcUndo_Begin(128,1) && TcUndo_Remember(state,64));state[0]=0xee;
 assert(!TcUndo_Remember(state+64,1) && !TcUndo_Commit());assert(TcUndo_Rollback() && !memcmp(state,original,128));
 assert(TcUndo_Begin(128,8) && TcUndo_Remember(state,64));state[0]=0xee;
 assert(!TcUndo_Remember(state+32,64) && !TcUndo_Commit());assert(TcUndo_Rollback() && !memcmp(state,original,128));
 assert(TcUndo_Begin(128,8));assert(!TcUndo_Remember(NULL,1));assert(TcUndo_Rollback());
 assert(TcUndo_Begin(128,8));assert(!TcUndo_Remember((void *)(UINTPTR_MAX-1),4));assert(TcUndo_Rollback());
 assert(TcUndo_Begin(128,8) && TcUndo_Remember(state,128));memset(state,0xbb,128);assert(TcUndo_Commit());
 for(i=0;i<128;i++)assert(state[i]==0xbb);
 assert(TcUndo_Begin(128,8) && TcUndo_Remember(state,128));memset(state,0,128);assert(TcUndo_Rollback());
 for(i=0;i<128;i++)assert(state[i]==0xbb);
 puts("PASS receiver-local undo: original baseline, reverse restore, bounded exhaustion, poisoned commit, overlap rejection and retry");return 0;
}
