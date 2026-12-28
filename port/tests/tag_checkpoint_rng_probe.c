#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned long long gPortRandNext;uint32_t gPortVu0R;
static uint32_t mt[624],index,scene,original[624];
static unsigned char packet[TC_RNG_BYTES],bad[TC_RNG_BYTES];
extern int Port_CheckpointRngWrite(unsigned,unsigned,unsigned,unsigned),Port_CheckpointRngRead(unsigned,unsigned,unsigned,unsigned);
#define ADDR(x) ((unsigned)(uintptr_t)(x))
int main(void) {
    unsigned i;TcRng decoded;
    assert((uintptr_t)mt<=UINT32_MAX && (uintptr_t)packet<=UINT32_MAX);
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_DISC_POOL_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_DISC_POOL_TEST","1",1));
#endif
    for(i=0;i<624;i++)mt[i]=i*1234567u;
    index=623;scene=100000;gPortRandNext=0x123456789abcdef0ULL;gPortVu0R=0x3f987654;
    memcpy(original,mt,sizeof(mt));assert(Port_CheckpointRngWrite(ADDR(mt),ADDR(&index),ADDR(&scene),ADDR(packet)));
    assert(TcRng_Decode(packet,sizeof(packet),&decoded));assert(decoded.libc==gPortRandNext && decoded.vu0==gPortVu0R);
    memset(mt,0xa5,sizeof(mt));index=42;scene=7;gPortRandNext=1;gPortVu0R=0x3f800001;
    memcpy(bad,packet,sizeof(bad));bad[12]=bad[13]=0xff;
    assert(!Port_CheckpointRngRead(ADDR(mt),ADDR(&index),ADDR(&scene),ADDR(bad)));
    assert(mt[0]==0xa5a5a5a5 && index==42 && scene==7 && gPortRandNext==1 && gPortVu0R==0x3f800001);
    assert(Port_CheckpointRngRead(ADDR(mt),ADDR(&index),ADDR(&scene),ADDR(packet)));
    assert(!memcmp(mt,original,sizeof(mt)) && index==623 && scene==100000 && gPortRandNext==decoded.libc && gPortVu0R==decoded.vu0);
    assert(!Port_CheckpointRngRead(0,ADDR(&index),ADDR(&scene),ADDR(packet)));
    puts("PASS diagnostic RNG bridge: restores MT/index, libc, VU0 and scene together; invalid packet/null bindings rejected before writes");return 0;
}
