#include "../../include/tag_checkpoint_particles.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int Port_CheckpointParticlesEnabled(void){return getenv("BT3_CHECKPOINT_PARTICLE_POOL_TEST")!=NULL;}
int Port_CheckpointParticlesCodec(unsigned source,unsigned target,unsigned bytes){
    TcParticles s,decoded;unsigned char packet[TC_PARTICLES_PACKET_MAX];size_t written;
    if(!Port_CheckpointParticlesEnabled() || !source || !target || bytes!=sizeof(s))return 0;
    memcpy(&s,Port_Ptr(source),sizeof(s));
    if(!TcParticles_Encode(&s,packet,sizeof(packet),&written) || !TcParticles_Decode(packet,written,&decoded))return 0;
    memcpy(Port_Ptr(target),&decoded,sizeof(decoded));return 1;
}
void Port_CheckpointParticlesReport(unsigned ok,unsigned emitters,unsigned particles){
    fprintf(stderr,"checkpoint particle pool: %s emitters=%u particles=%u; local round trip only, original native bytes restored\n",ok?"PASS":"FAIL",emitters,particles);
}
