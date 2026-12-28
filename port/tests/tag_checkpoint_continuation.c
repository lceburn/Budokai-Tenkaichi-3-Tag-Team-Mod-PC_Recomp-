#include "../include/tag_checkpoint_continuation.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
unsigned long long TagNet_BuildIdentity(void){return 123;}
static void env(const char *k,const char *v){
#ifdef _WIN32
 assert(!_putenv_s(k,v));
#else
 assert(!(v[0]?setenv(k,v,1):unsetenv(k)));
#endif
}
int main(int argc,char **argv){
 unsigned tick,kind,samples=0;unsigned char data[16]={0};assert(argc==2);
 env("BT3_CHECKPOINT_DISC_BUILD_TEST","1");env("BT3_CHECKPOINT_CONTINUE_UNTIL","");assert(Port_CheckpointContinuationEnd()==120 && !Port_CheckpointContinuationSample(121));
 env("BT3_CHECKPOINT_CONTINUE_UNTIL","901");assert(Port_CheckpointContinuationEnd()==120);
 env("BT3_CHECKPOINT_CONTINUE_UNTIL","183");env("BT3_CHECKPOINT_CONTINUATION_OUT",argv[1]);assert(Port_CheckpointContinuationEnd()==183);
 assert(!Port_CheckpointContinuationBegin(2,0));assert(Port_CheckpointContinuationBegin(2,4));assert(Port_CheckpointContinuationBegin(2,4));assert(!Port_CheckpointContinuationBegin(2,5));
 assert(!TcContinuation_Record(2,121,data,16) && !TcContinuation_Record(1,120,data,16) && !TcContinuation_Record(1,121,NULL,16) && !TcContinuation_Record(1,121,data,4u*1024u*1024u+1));
 for(tick=121;tick<=183;tick++)if(Port_CheckpointContinuationSample(tick)){
  samples++;for(kind=1;kind<=7;kind++){
   assert(TcContinuation_Record(kind,tick,data,16));
   if(kind==1)assert(!TcContinuation_Record(2,tick+1,data,16));
  }
 }
 assert(samples==61 && !Port_CheckpointContinuationSample(184));
 puts("PASS continuation sink: bounded configuration, cadence, context, group ordering, invalid-record rejection and complete capture");return 0;
}
