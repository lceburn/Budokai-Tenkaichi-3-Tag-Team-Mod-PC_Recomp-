#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif
extern int Port_CheckpointPoseProbe(unsigned,unsigned,unsigned,unsigned);
static void put32(unsigned char *p,uint32_t n){memcpy(p,&n,4);}
int main(void) {
    unsigned char *object,*node[3],before[0x2000];unsigned i,w;
    const unsigned ids[3]={64,0,111};
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST="));
#else
    assert(!unsetenv("BT3_CHECKPOINT_FIGHTER_TEST"));
#endif
    assert(!Port_CheckpointPoseProbe(0,3,0,1));
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_FIGHTER_TEST","1",1));
#endif
    assert(!Port_CheckpointPoseProbe(0,3,0,0));
    puts("PASS pose diagnostic guards: disabled and absent-object paths do not access game memory");
#ifdef _WIN32
    object=VirtualAlloc((void *)(uintptr_t)0x10000000,0x2000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(object);
#else
    object=mmap(NULL,0x2000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);
    assert(object!=MAP_FAILED);
#endif
    assert((uintptr_t)object+0x2000<=UINT32_MAX);
    memset(object,0,0x2000);
    for(i=0;i<3;i++)node[i]=object+0x1700+i*0xe0;
    put32(object+0xd60,(uint32_t)(uintptr_t)node[0]);
    put32(object+0xd64,(uint32_t)(uintptr_t)node[2]);put32(object+0xd68,3);
    for(i=0;i<3;i++) {
        put32(node[i],i<2?(uint32_t)(uintptr_t)node[i+1]:0);
        put32(node[i]+4,0x12340000+i);put32(node[i]+8,ids[i]);put32(node[i]+12,1);
        for(w=4;w<56;w++)put32(node[i]+w*4,0x3f800000+i*100+w);
        put32(object+0xd6c+ids[i]*4,(uint32_t)(uintptr_t)node[i]);
    }
    /* The provisional table extent includes non-node fields. Never visit this. */
    put32(object+0xd6c+121*4,1);
    memcpy(before,object,sizeof(before));
    assert(Port_CheckpointPoseProbe(0,3,0,(uint32_t)(uintptr_t)object));
    assert(!memcmp(before,object,sizeof(before)));
    put32(node[2]+8,64);memcpy(before,object,sizeof(before));
    assert(!Port_CheckpointPoseProbe(0,3,0,(uint32_t)(uintptr_t)object));
    assert(!memcmp(before,object,sizeof(before)));
    put32(node[2]+8,111);put32(node[2],(uint32_t)(uintptr_t)node[0]);
    memcpy(before,object,sizeof(before));
    assert(!Port_CheckpointPoseProbe(0,3,0,(uint32_t)(uintptr_t)object));
    assert(!memcmp(before,object,sizeof(before)));
#ifdef _WIN32
    assert(VirtualFree(object,0,MEM_RELEASE));
#else
    assert(!munmap(object,0x2000));
#endif
    puts("PASS local pose bridge: unsorted linked nodes, non-node table tail, duplicate/cycle rejection and exact restoration");
    return 0;
}
