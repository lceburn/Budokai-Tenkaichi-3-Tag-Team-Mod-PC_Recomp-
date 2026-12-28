#include "../../include/tag_checkpoint_disc_set.h"
#include "../../include/tag_checkpoint_task_pool.h"
#include "../../include/tag_checkpoint_rng.h"
#include "../port_addr.h"
#include <stdlib.h>
#include <string.h>
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int Port_CheckpointDiscBuildEnabled(void){return getenv("BT3_CHECKPOINT_DISC_BUILD_TEST")!=NULL;}
int Port_CheckpointDiscRestorePreflight(unsigned state,unsigned bytes,unsigned pool,unsigned poolBytes,unsigned rng,unsigned owners,unsigned texA,unsigned texB) {
    const TcDiscSet *s;const TcTaskPool *p;TcRng r;unsigned i;
    if(!Port_CheckpointDiscBuildEnabled() || !state || bytes!=sizeof(*s) || !pool || poolBytes!=sizeof(*p) || !rng ||
       !owners || owners>15 || texA>32 || texB>32)return 0;
    s=Port_Ptr(state);p=Port_Ptr(pool);
    if(!TcDiscSet_Validate(s) || !TcTaskPool_Validate(p) || p->count!=150 || p->active!=s->count ||
       !TcRng_Decode(Port_Ptr(rng),TC_RNG_BYTES,&r))return 0;
    for(i=0;i<p->active;i++)if(p->order[i]>=s->count)return 0;
    for(i=0;i<s->count;i++) {
        const TcDisc *shot=&s->shot[i];float arg[17];unsigned limit=shot->kind==3?texB:texA;
        memcpy(arg,shot->arg,sizeof(arg));
        if(shot->actor>=owners || shot->resource!=(shot->kind==3?0x23bu:0x239u) ||
           (shot->arg[17]&255)>=limit || ((shot->arg[17]>>8)&255)>=limit ||
           !(shot->dynamic[31]&1) || (shot->dynamic[31]&4) || (shot->task[0]&1) ||
           !(arg[8]>0 && arg[8]<=100) || !(arg[9]>=0 && arg[9]<=1000) ||
           !(arg[10]>0 && arg[10]<=3600) || !(arg[11]>=0 && arg[11]<=3600) ||
           !(arg[12]>=0 && arg[12]<=1) || !(arg[13]>=0 && arg[13]<=6.283186f) ||
           !(arg[14]>=0 && arg[14]<=100) || !(arg[16]>=-1 && arg[16]<=3600) ||
           !(arg[0]*arg[0]+arg[1]*arg[1]+arg[2]*arg[2]>0.000001f) ||
           !(arg[0]*arg[0]+arg[1]*arg[1]+arg[2]*arg[2]<=4))return 0;
    }
    return 1;
}
int Port_CheckpointDiscRestoreApply(unsigned state,unsigned bytes,unsigned map) {
    const TcDiscSet *s;TcDiscBinding bindings[150];unsigned i,task,work;const unsigned char *ids;
    if(!Port_CheckpointDiscBuildEnabled() || !state || bytes!=sizeof(*s) || !map)return 0;
    s=Port_Ptr(state);ids=Port_Ptr(map);if(!TcDiscSet_Validate(s))return 0;
    for(i=0;i<s->count;i++) {
        task=get32(ids+i*4);if(!task)return 0;
        bindings[i].task=Port_Ptr(task);work=get32(bindings[i].task+0x38);if(!work)return 0;
        bindings[i].work=Port_Ptr(work);bindings[i].actor=bindings[i].work[0x86];bindings[i].kind=bindings[i].work[0x87];
        bindings[i].resource=bindings[i].kind==3?0x23b:0x239;bindings[i].taskBytes=0x40;bindings[i].workBytes=0x4c0;
    }
    return TcDiscSet_ApplyShots(s,s->count?bindings:NULL,s->count);
}
