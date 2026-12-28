#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
extern int Port_CheckpointReceiverResources(unsigned,unsigned),Port_CheckpointRosterPrepareLayers(unsigned),Port_CheckpointRosterSourceAttack(void);
static struct {void *key,*data;} cache[64];static unsigned used,allocations;
void *PortGame_FindAnimationBuffer(void *key){unsigned i;for(i=0;i<used;i++)if(cache[i].key==key)return cache[i].data;return NULL;}
void *PortGame_AnimationBuffer(void *key){void *p=PortGame_FindAnimationBuffer(key);if(p)return p;assert(used<64);p=calloc(32,1);assert(p);cache[used].key=key;cache[used++].data=p;allocations++;return p;}
static unsigned address(void *p){assert((uintptr_t)p<=UINT32_MAX);return (unsigned)(uintptr_t)p;}
static void word(unsigned char *p,unsigned value){memcpy(p,&value,4);}
int main(void){size_t bytes=4*1024*1024;unsigned i;unsigned char *memory=mmap(NULL,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0),*copy;
 assert(memory!=MAP_FAILED && (uintptr_t)memory+bytes<UINT32_MAX);copy=malloc(bytes);assert(copy);
 setenv("BT3_CHECKPOINT_DISC_BUILD_TEST","1",1);setenv("BT3_CHECKPOINT_ROSTER","1",1);setenv("BT3_CHECKPOINT_WHOLE_FRESH_IN","@tcp",1);setenv("BT3_CHECKPOINT_SOURCE_ATTACK","175",1);setenv("BT3_CHECKPOINT_SELF_PREPARE_TEST","1",1);
 assert(!Port_CheckpointRosterSourceAttack());
 for(i=0;i<15;i++){unsigned char *object=memory+0x10000+i*0x2000;word(memory+i*32,i);word(memory+i*32+24,address(object));word(object+0x1660,address(memory+0x100000+i*0x20000));}
 assert(!Port_CheckpointReceiverResources(0,address(memory)) && !Port_CheckpointReceiverResources(16,address(memory)) && !Port_CheckpointReceiverResources(15,0));
 word(memory+14*32,99);assert(!Port_CheckpointReceiverResources(15,address(memory)) && !allocations);word(memory+14*32,14);
 word(memory+14*32+28,1);assert(!Port_CheckpointReceiverResources(15,address(memory)) && !allocations);word(memory+14*32+28,0);
 word(memory+14*32+24,0);assert(!Port_CheckpointReceiverResources(15,address(memory)) && !allocations);word(memory+14*32+24,address(memory+0x10000+14*0x2000));
 word(memory+0x10000+14*0x2000+0x1660,UINT32_MAX-1);assert(!Port_CheckpointReceiverResources(15,address(memory)) && !allocations);word(memory+0x10000+14*0x2000+0x1660,address(memory+0x100000+14*0x20000));
 memcpy(copy,memory,bytes);assert(Port_CheckpointReceiverResources(15,address(memory)) && allocations==30 && !memcmp(copy,memory,bytes));
 assert(Port_CheckpointReceiverResources(15,address(memory)) && allocations==30 && !memcmp(copy,memory,bytes));
 assert(!Port_CheckpointRosterPrepareLayers(address(memory+0x10000)));assert(!Port_CheckpointReceiverResources(15,address(memory)) && allocations==30 && !memcmp(copy,memory,bytes));
 unsetenv("BT3_CHECKPOINT_SELF_PREPARE_TEST");assert(Port_CheckpointRosterSourceAttack());assert(Port_CheckpointReceiverResources(0,0));assert(Port_CheckpointRosterPrepareLayers(address(memory+0x10000)) && allocations==30);
 for(i=0;i<used;i++)free(cache[i].data);free(copy);assert(!munmap(memory,bytes));
 puts("PASS actual receiver resource preparation: 15 local actors, cold allocation, idempotent reuse, source-action isolation, bad late descriptor/allocation-before-validation refusal, native bytes unchanged");return 0;}
