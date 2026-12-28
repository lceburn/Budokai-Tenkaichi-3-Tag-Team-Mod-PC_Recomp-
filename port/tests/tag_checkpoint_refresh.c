#include "../include/tag_checkpoint_refresh.h"
#include <assert.h>
#include <stdio.h>
int main(void){TcTransferInfo old={1,2,3,2,100,5,6,3,400,96+256*180,0},next=old,bad;
 next.serial=3;next.boundary=400;next.snapshotHash=7;
 assert(TcRefresh_Newer(&old,&next,200,700));assert(TcRefresh_Newer(&old,&next,657,700));assert(!TcRefresh_Newer(&old,&next,658,700));assert(!TcRefresh_Newer(&old,&next,200,656));
 bad=next;bad.epoch++;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.build++;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.data++;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.mask++;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.serial=2;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.boundary=100;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.tailBytes++;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.tailBytes=96;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.boundary=UINT64_MAX-5;assert(!TcRefresh_Newer(&old,&bad,200,700));assert(!TcRefresh_Newer(&old,&next,701,700));assert(!TcRefresh_Newer(&old,&next,1,900));
 assert(TcRefresh_TransferReady(&old,&next,600,700));assert(!TcRefresh_TransferReady(&old,&next,650,700));
 assert(TcRefresh_AdvancedReady(&old,&next,300,350,700));assert(!TcRefresh_AdvancedReady(&old,&next,401,402,700));assert(!TcRefresh_AdvancedReady(&old,&next,300,299,700));
 assert(TcRefresh_BridgedReady(&old,&next,401,402,700));assert(TcRefresh_BridgedReady(&old,&next,599,600,700));assert(!TcRefresh_BridgedReady(&old,&next,656,657,700));assert(!TcRefresh_BridgedReady(&old,&next,657,658,700));assert(!TcRefresh_BridgedReady(&old,&next,100,350,700));
 assert(TcRefresh_ForwardWorld(100,350,599,400));assert(TcRefresh_ForwardWorld(100,400,599,400));assert(!TcRefresh_ForwardWorld(100,401,599,400));assert(!TcRefresh_ForwardWorld(100,100,599,400));assert(!TcRefresh_ForwardWorld(100,350,350,400));
 old.sourceTick=87;next.sourceTick=237;assert(TcRefresh_Newer(&old,&next,200,700));bad=next;bad.sourceTick=236;assert(!TcRefresh_Newer(&old,&bad,200,700));bad=next;bad.sourceTick=0;assert(!TcRefresh_Newer(&old,&bad,200,700));
 puts("PASS checkpoint refresh policy: frozen tail bridges old-cache expiry; receiver monotonic world guard; strictly newer matching context, retained first missing input, frozen-tail bounds and overflow; no seat grant");return 0;}
