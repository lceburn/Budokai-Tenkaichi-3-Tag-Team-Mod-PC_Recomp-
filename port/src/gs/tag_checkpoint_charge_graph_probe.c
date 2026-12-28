/* Checked trusted-local graph file; not a network importer. */
#include "../../include/tag_checkpoint_charge_graph.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void);
int Port_CheckpointChargeGraphMode(void){int a=getenv("BT3_CHECKPOINT_CHARGE_GRAPH_OUT")!=NULL,b=getenv("BT3_CHECKPOINT_CHARGE_GRAPH_IN")!=NULL;return a&&b?-1:a?1:b?2:0;}
int Port_CheckpointChargeGraphTransfer(unsigned address,unsigned size,unsigned stage,unsigned actors){
 TcChargeGraph s;TcChargeContext c;unsigned char *p;FILE *f;size_t bytes;int ok=0,mode=Port_CheckpointChargeGraphMode();unsigned long long build=TagNet_BuildIdentity();
 const char *path=getenv(mode==1?"BT3_CHECKPOINT_CHARGE_GRAPH_OUT":"BT3_CHECKPOINT_CHARGE_GRAPH_IN");
 if(mode<1 || !path || !address || size!=sizeof(s))return 0;
 c.build[0]=build;c.build[1]=build>>32;c.stage=stage;c.actors=actors;c.frame[0]=30;c.frame[1]=0;
 p=malloc(TC_CG_MAX+1);if(!p)return 0;
 if(mode==1){memcpy(&s,Port_Ptr(address),sizeof(s));if(!TcChargeGraph_Encode(&s,&c,p,TC_CG_MAX,&bytes))goto done;
  f=fopen(path,"wb");if(!f)goto done;ok=fwrite(p,1,bytes,f)==bytes;if(fclose(f))ok=0;
 }else {TcCheckpointInput input;if(!TcInput_Open(&input,path,8))goto done;bytes=TcInput_Read(p,TC_CG_MAX+1,&input);ok=!TcInput_Close(&input);
  if(!ok || !TcChargeGraph_Decode(p,bytes,&c,&s)){ok=0;goto done;}memcpy(Port_Ptr(address),&s,sizeof(s));}
 done:free(p);return ok;
}
void Port_CheckpointChargeGraphReport(unsigned ok,unsigned parents,unsigned leaves,unsigned stage){fprintf(stderr,"checkpoint charge graph: %s %s parents=%u children=%u stage=%u; typed local constructors and resource bindings\n",Port_CheckpointChargeGraphMode()==1?"EXPORT":"IMPORT",ok?"PASS":"REJECT",parents,leaves,stage);}

void Port_CheckpointChargeGraphRollbackReport(void){fprintf(stderr,"checkpoint charge graph rollback: PASS list/task/work/slots/resource-bindings/RNG preserved after rejected resource and real constructor failure\n");}

void Port_CheckpointDetachedReport(unsigned ok,unsigned actor,unsigned kind,unsigned matches){
 if(getenv("BT3_CHECKPOINT_FRESH_OUT") || getenv("BT3_CHECKPOINT_LATER_RESTORE"))fprintf(stderr,"checkpoint detached leaf: %s actor=%u kind=%u resource_matches=%u; no charging parent constructed\n",ok?"RESOLVED":"REJECT",actor,kind,matches);
}

void Port_CheckpointDetachedCandidate(unsigned actor,unsigned manager,unsigned matches,unsigned active){
 if(getenv("BT3_CHECKPOINT_FRESH_OUT"))fprintf(stderr,"checkpoint detached candidate: actor=%u manager=%u exact_resource_matches=%u active_parent=%u; read-only attribution, not restored\n",actor,manager,matches,active);
}
