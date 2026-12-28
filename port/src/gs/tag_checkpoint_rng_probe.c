/* Explicit diagnostic bridge. Native addresses come only from local callers. */
#include "../../include/tag_checkpoint_rng.h"
#include "../port_addr.h"
#include <stdlib.h>
#include <string.h>
extern unsigned long long gPortRandNext;
extern uint32_t gPortVu0R;
static int enabled(void){return getenv("BT3_CHECKPOINT_DISC_POOL_TEST")!=NULL;}
static int capture(unsigned mt,unsigned index,unsigned scene,unsigned packet) {
    TcRng s;
    if(!mt || !index || !scene || !packet)return 0;
    memset(&s,0,sizeof(s));memcpy(s.mt,Port_Ptr(mt),sizeof(s.mt));memcpy(&s.index,Port_Ptr(index),4);memcpy(&s.scene,Port_Ptr(scene),4);
    s.libc=gPortRandNext;s.vu0=gPortVu0R;return TcRng_Encode(&s,Port_Ptr(packet),TC_RNG_BYTES);
}
int Port_CheckpointRngWrite(unsigned mt,unsigned index,unsigned scene,unsigned packet){return enabled() && capture(mt,index,scene,packet);}
int Port_CheckpointRngInspect(unsigned mt,unsigned index,unsigned scene,unsigned packet){return getenv("BT3_CHECKPOINT_FRAME_AUDIT") && capture(mt,index,scene,packet);}
static int restore(unsigned mt,unsigned index,unsigned scene,unsigned packet) {
    TcRng s;
    if(!mt || !index || !scene || !packet || !TcRng_Decode(Port_Ptr(packet),TC_RNG_BYTES,&s))return 0;
    memcpy(Port_Ptr(mt),s.mt,sizeof(s.mt));memcpy(Port_Ptr(index),&s.index,4);memcpy(Port_Ptr(scene),&s.scene,4);
    gPortRandNext=s.libc;gPortVu0R=s.vu0;return 1;
}

int Port_CheckpointRngRead(unsigned mt,unsigned index,unsigned scene,unsigned packet){return enabled() && restore(mt,index,scene,packet);}
static int impactEnabled(void){return getenv("BT3_CHECKPOINT_IMPACT_RESTORE_TEST") || getenv("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST");}
int Port_CheckpointImpactRngWrite(unsigned mt,unsigned index,unsigned scene,unsigned packet){return impactEnabled() && capture(mt,index,scene,packet);}
int Port_CheckpointImpactRngRead(unsigned mt,unsigned index,unsigned scene,unsigned packet){return impactEnabled() && restore(mt,index,scene,packet);}
