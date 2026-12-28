#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_task_pool.h"
#include "../include/tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {RECORD=632+2528,BYTES=32+10*RECORD+260};
static unsigned char raw[BYTES],good[BYTES];
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
extern int Port_CheckpointDiscPoolBegin(void),Port_CheckpointDiscPoolInitial(unsigned,unsigned,unsigned);
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static void env(const char *key,const char *value) {
#ifdef _WIN32
    char s[4096];assert(snprintf(s,sizeof(s),"%s=%s",key,value?value:"")<(int)sizeof(s));assert(!_putenv(s));
#else
    assert(!(value?setenv(key,value,1):unsetenv(key)));
#endif
}
static void writeFile(const char *p,size_t n,int extra){
    FILE *f=fopen(p,"wb");assert(f);assert(fwrite(raw,1,n,f)==n);
    if(extra)assert(fputc(0,f)!=EOF);
    assert(!fclose(f));
}
int main(int argc,char **argv) {
    TcTaskPool pool={0};TcRng rng={0};unsigned i;size_t bytes;char path[4096];
    assert(argc==2);assert(snprintf(path,sizeof(path),"%s.pool",argv[1])<(int)sizeof(path));
    pool.count=150;pool.active=4;for(i=0;i<150;i++)pool.order[i]=i;
    rng.index=624;rng.vu0=0x3f923456;rng.scene=1234;rng.libc=123;
    memcpy(raw,"TCPR0001",8);put32(raw+8,BYTES);put32(raw+12,10);put32(raw+16,0x9abcdef0);put32(raw+20,0x12345678);put32(raw+24,RECORD);put32(raw+28,30);
    for(i=0;i<10;i++){
        assert(TcTaskPool_Encode(&pool,raw+32+i*RECORD,632,&bytes));assert(bytes==632);
        assert(TcRng_Encode(&rng,raw+32+i*RECORD+632,2528));
    }
    put32(raw+32+10*RECORD,4);memcpy(good,raw,sizeof(raw));
    env("BT3_CHECKPOINT_DISC_POOL_TEST","1");env("BT3_CHECKPOINT_DISC_GROUP_IN",argv[1]);writeFile(path,sizeof(raw),0);assert(Port_CheckpointDiscPoolBegin()==1);
    raw[16]^=1;writeFile(path,sizeof(raw),0);assert(Port_CheckpointDiscPoolBegin()<0);assert(!Port_CheckpointDiscPoolInitial(1,sizeof(pool),1));
    memcpy(raw,good,sizeof(raw));writeFile(path,sizeof(raw)-1,0);assert(Port_CheckpointDiscPoolBegin()<0);
    writeFile(path,sizeof(raw),1);assert(Port_CheckpointDiscPoolBegin()<0);
    put32(raw+32+9*RECORD+632+12,65535);writeFile(path,sizeof(raw),0);assert(Port_CheckpointDiscPoolBegin()<0);
    memcpy(raw,good,sizeof(raw));put32(raw+32+9*RECORD+32+149*4,148);writeFile(path,sizeof(raw),0);assert(Port_CheckpointDiscPoolBegin()<0);
    memcpy(raw,good,sizeof(raw));put32(raw+32+10*RECORD,150);writeFile(path,sizeof(raw),0);assert(Port_CheckpointDiscPoolBegin()<0);
    assert(!remove(path));puts("PASS companion validates all pool/RNG snapshots and future allocation context before constructor/import; stale reuse and malformed final records rejected");return 0;
}
