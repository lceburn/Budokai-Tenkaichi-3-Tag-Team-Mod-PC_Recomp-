#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_disc_set.h"
#include "../include/tag_checkpoint_task_pool.h"
#include "../include/tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {RECORD=5144,BYTES=32+9*RECORD};
static unsigned char raw[BYTES],good[BYTES];static TcDiscSet state;static TcTaskPool pool;static TcRng rng;
int Port_CheckpointCombinedSection(unsigned kind,const unsigned char **data,size_t *bytes){(void)kind;(void)data;(void)bytes;return 0;} /* standalone legacy-file path */
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
int ND_CheckpointDump(const char *path){(void)path;return 0;}
void PortSpectator_SetMode(int mode){(void)mode;}
int PortSpectator_Mode(void){return 0;}
extern int Port_CheckpointDiscBuildBegin(void),Port_CheckpointDiscBuildInitial(unsigned,unsigned,unsigned,unsigned,unsigned);
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static void env(const char *key,const char *value) {
#ifdef _WIN32
    char s[4096];assert(snprintf(s,sizeof(s),"%s=%s",key,value?value:"")<(int)sizeof(s));assert(!_putenv(s));
#else
    assert(!(value?setenv(key,value,1):unsetenv(key)));
#endif
}
static void writeFile(const char *p,size_t n,int extra) {
    FILE *f=fopen(p,"wb");assert(f);assert(fwrite(raw,1,n,f)==n);
    if(extra)assert(fputc(0,f)!=EOF);
    assert(!fclose(f));
}
int main(int argc,char **argv) {
    unsigned i;size_t bytes;assert(argc==2);
    state.queue.owners=15;state.queue.capacity=150;
    for(i=0;i<15;i++)state.queue.head[i]=state.queue.tail[i]=TC_DQ_NONE;
    for(i=0;i<150;i++)state.queue.node[i].task=state.queue.node[i].next=TC_DQ_NONE;
    pool.count=150;for(i=0;i<150;i++)pool.order[i]=i;
    rng.index=624;rng.scene=1;rng.vu0=0x3f800001;
    memcpy(raw,"TCDB0001",8);put32(raw+8,BYTES);put32(raw+16,0x9abcdef0);put32(raw+20,0x12345678);put32(raw+24,RECORD);put32(raw+28,9);
    for(i=0;i<9;i++) {
        assert(TcDiscSet_Encode(&state,raw+32+i*RECORD,1984,&bytes) && bytes==1984);
        assert(TcTaskPool_Encode(&pool,raw+32+i*RECORD+1984,632,&bytes) && bytes==632);
        assert(TcRng_Encode(&rng,raw+32+i*RECORD+1984+632,2528));
    }
    memcpy(good,raw,sizeof(raw));env("BT3_CHECKPOINT_DISC_BUILD_TEST","1");env("BT3_CHECKPOINT_DISC_BUILD_OUT",NULL);env("BT3_CHECKPOINT_DISC_BUILD_IN",argv[1]);
    writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscBuildBegin()==1);
    raw[16]^=1;writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscBuildBegin()<0);
    assert(!Port_CheckpointDiscBuildInitial(1,sizeof(state),1,sizeof(pool),1));
    memcpy(raw,good,sizeof(raw));writeFile(argv[1],sizeof(raw)-1,0);assert(Port_CheckpointDiscBuildBegin()<0);
    writeFile(argv[1],sizeof(raw),1);assert(Port_CheckpointDiscBuildBegin()<0);
    put32(raw+32+8*RECORD+1984+632+12,65535);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscBuildBegin()<0);
    memcpy(raw,good,sizeof(raw));put32(raw+12,151);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscBuildBegin()<0);
    memcpy(raw,good,sizeof(raw));put32(raw+32+8*RECORD+1984+16,1);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscBuildBegin()<0);
    assert(!remove(argv[1]));puts("PASS variable-count trace: empty checkpoint accepted; malformed final record, count/context/build mismatch, truncation/trailing bytes and stale import rejected before construction");return 0;
}
