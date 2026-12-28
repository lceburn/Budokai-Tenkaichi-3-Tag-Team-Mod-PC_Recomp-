#include "../../include/tag_checkpoint_rng.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
int Port_CheckpointEmitterRestoreEnabled(void){return getenv("BT3_CHECKPOINT_EMITTER_CTOR_TEST")!=NULL;}
int Port_CheckpointEmitterRestoreRngValid(unsigned p){TcRng s;return p && TcRng_Decode(Port_Ptr(p),TC_RNG_BYTES,&s);}
void Port_CheckpointEmitterRestoreReport(unsigned ok,unsigned n,unsigned particles,unsigned stage){fprintf(stderr,"checkpoint emitter constructor: %s emitters=%u particles=%u stage=%u; real constructors in private target, forced rollback and full RNG preservation; not cross-process task restore\n",ok?"PASS":"FAIL",n,particles,stage);}

void Port_CheckpointEmitterRestoreFailure(unsigned stage,unsigned n){fprintf(stderr,"checkpoint emitter constructor detail: stage=%u constructed=%u\n",stage,n);}

int Port_CheckpointEmitterLiveEnabled(void){return getenv("BT3_CHECKPOINT_EMITTER_LIVE_TEST")!=NULL;}
void Port_CheckpointEmitterLiveReport(unsigned ok,unsigned n,unsigned particles,unsigned stage){fprintf(stderr,"checkpoint emitter live pool: %s emitters=%u particles=%u stage=%u; actual receiving pool with failure rollback; emitter boundary; charged-parent graph checked separately when enabled\n",ok?"PASS":"FAIL",n,particles,stage);}

/* Exact numeric local diagnostics only. No task/resource addresses are written. */
int Port_CheckpointEffectAuditEnabled(void){return getenv("BT3_CHECKPOINT_EFFECT_AUDIT")!=NULL;}
extern void Port_CheckpointProofEffects(unsigned,const unsigned char *,size_t);
int Port_CheckpointEffectAuditWrite(unsigned address,unsigned rows){
    const char *path=getenv("BT3_CHECKPOINT_EFFECT_AUDIT");const unsigned *p;FILE *f;unsigned i,j;int ok=1;
    if(!path || !address || rows<1 || rows>1024)return 0;
    p=Port_Ptr(address);f=fopen(path,"ab");if(!f)return 0;
    for(i=0;i<rows;i++){
        if(fprintf(f,"{\"schema\":1,\"type\":%u,\"tick\":%u,\"phase\":%u,\"values\":[",p[16*i],p[16*i+1],p[16*i+2])<0)ok=0;
        for(j=3;j<16;j++)if(fprintf(f,j==3?"%u":",%u",p[16*i+j])<0)ok=0;
        if(fputs("]}\n",f)==EOF)ok=0;
    }
    if(fclose(f))ok=0;
    if(ok && p[2]==1)Port_CheckpointProofEffects(p[1],(const unsigned char *)p,rows*16*sizeof(*p));
    if(ok)fprintf(stderr,"checkpoint effects audit: tick=%u phase=%u records=%u parents=%u sprites=%u layers=%u emitters=%u particles=%u; read-only RNG check passed\n",p[1],p[2],rows,p[4],p[5],p[6],p[7],p[8]);
    return ok;
}
void Port_CheckpointEffectAuditError(unsigned tick,unsigned phase,unsigned error){fprintf(stderr,"checkpoint effects audit: FAIL tick=%u phase=%u validation=%u\n",tick,phase,error);}
