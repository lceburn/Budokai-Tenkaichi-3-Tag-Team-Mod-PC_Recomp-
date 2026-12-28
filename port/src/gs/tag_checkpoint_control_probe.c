#include "../../include/tag_checkpoint_control.h"
#include "../port_addr.h"
#include "tag_checkpoint_input.h"
#include "../../include/tag_checkpoint_continuation.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void);
int Port_CheckpointControlMode(void){return !getenv("BT3_CHECKPOINT_CONTROL_TEST") || !getenv("BT3_CHECKPOINT_DISC_BUILD_TEST")?0:getenv("BT3_CHECKPOINT_DISC_BUILD_IN")?2:1;}
int Port_CheckpointControlTransfer(unsigned address,unsigned bytes,unsigned stage,unsigned actors){
 TcControl s;unsigned char p[TC_CONTROL_BYTES+1];size_t n;char path[4096];FILE *f;TcCheckpointInput input;int ok,mode=Port_CheckpointControlMode();const char *base=getenv(mode==2?"BT3_CHECKPOINT_DISC_BUILD_IN":"BT3_CHECKPOINT_DISC_BUILD_OUT");TcCombinedContext c={TagNet_BuildIdentity(),stage,actors,30};
 if(!mode || !address || bytes!=sizeof(s) || !base || snprintf(path,sizeof(path),"%s.control",base)>=(int)sizeof(path))return 0;
 if(mode==1){memcpy(&s,Port_Ptr(address),sizeof(s));if(!TcControl_Encode(&s,&c,p,sizeof(p),&n))return 0;f=fopen(path,"wb");if(!f)return 0;ok=fwrite(p,1,n,f)==n;if(fclose(f))ok=0;return ok;}
 if(!TcInput_Open(&input,path,9))return 0;n=TcInput_Read(p,sizeof(p),&input);ok=!TcInput_Close(&input);if(!ok || !TcControl_Decode(p,n,&c,&s))return 0;memcpy(Port_Ptr(address),&s,sizeof(s));return 1;
}
void Port_CheckpointControlReport(unsigned mode,unsigned ok,unsigned actors){fprintf(stderr,"checkpoint control: %s %s actors=%u; member counter, targeting and CPU policy runtime\n",mode==1?"EXPORT":"IMPORT",ok?"PASS":"FAIL",actors);}

int Port_CheckpointControlAudit(unsigned address,unsigned bytes,unsigned tick){
 TcControl s;uint64_t h=UINT64_C(14695981039346656037);size_t i;const unsigned char *p=(const unsigned char *)&s;
 if(!address || bytes!=sizeof(s))return 0;memcpy(&s,Port_Ptr(address),sizeof(s));if(!TcControl_Valid(&s))return 0;
 for(i=0;i<sizeof(s);i++){h^=p[i];h*=UINT64_C(1099511628211);}
 fprintf(stderr,"checkpoint control audit: tick=%u hash=%016llx\n",tick,(unsigned long long)h);return 1;
}

int Port_CheckpointControlContinuation(unsigned tick,unsigned address,unsigned bytes,unsigned stage,unsigned actors){
 TcControl s;unsigned char packet[TC_CONTROL_BYTES];size_t n;TcCombinedContext c={TagNet_BuildIdentity(),stage,actors,30};
 if(!address || bytes!=sizeof(s))return 0;memcpy(&s,Port_Ptr(address),sizeof(s));return TcControl_Encode(&s,&c,packet,sizeof(packet),&n) && TcContinuation_Record(2,tick,packet,n);
}
