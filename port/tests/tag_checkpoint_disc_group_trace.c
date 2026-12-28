#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_disc_set.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {PACKET=32+TC_DQ_PACKET_MAX+4*TC_DISC_PACKET_BYTES,BYTES=32+10*PACKET};
static unsigned char raw[BYTES],good[BYTES];static TcDiscSet state;
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
extern int Port_CheckpointDiscGroupBegin(void),Port_CheckpointDiscGroupApply(unsigned,unsigned);
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
static void env(const char *name,const char *value) {
#ifdef _WIN32
    char text[4096];assert(snprintf(text,sizeof(text),"%s=%s",name,value?value:"")<(int)sizeof(text));assert(!_putenv(text));
#else
    assert(!(value?setenv(name,value,1):unsetenv(name)));
#endif
}
static void writeFile(const char *path,size_t bytes,int extra) {
    FILE *f=fopen(path,"wb");assert(f);assert(fwrite(raw,1,bytes,f)==bytes);
    if(extra)assert(fputc(0,f)!=EOF);
    assert(!fclose(f));
}
int main(int argc,char **argv) {
    unsigned i;size_t bytes;assert(argc==2);
    state.count=state.queue.tasks=4;state.queue.owners=15;state.queue.capacity=150;state.queue.cursor=4;
    for(i=0;i<15;i++)state.queue.head[i]=state.queue.tail[i]=TC_DQ_NONE;
    for(i=0;i<150;i++)state.queue.node[i].task=state.queue.node[i].next=TC_DQ_NONE;
    state.queue.head[0]=0;state.queue.tail[0]=2;state.queue.head[1]=state.queue.tail[1]=3;
    for(i=0;i<4;i++) {
        TcDisc *s=&state.shot[i];s->actor=i==3?1:0;s->kind=i==1?1:0;s->resource=0x239;
        s->arg[17]=(s->actor<<16)|(s->kind<<24);s->dynamic[31]=1|8;
        state.queue.node[i]=(TcDiscQueueNode){1|(i==1?0x10:0),i,i<2?i+1:TC_DQ_NONE};
    }
    memcpy(raw,"TCGT0001",8);put32(raw+8,BYTES);put32(raw+12,10);put32(raw+16,0x9abcdef0);put32(raw+20,0x12345678);
    put32(raw+24,4);put32(raw+28,PACKET);
    for(i=0;i<10;i++){assert(TcDiscSet_Encode(&state,raw+32+i*PACKET,PACKET,&bytes));assert(bytes==PACKET);}
    memcpy(good,raw,sizeof(raw));env("BT3_CHECKPOINT_DISC_GROUP_TEST","1");env("BT3_CHECKPOINT_DISC_GROUP_OUT",NULL);
    env("BT3_CHECKPOINT_DISC_GROUP_IN",argv[1]);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscGroupBegin()==1);
    raw[16]^=1;writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscGroupBegin()<0);
    assert(!Port_CheckpointDiscGroupApply(1,4)); /* Failed load cannot reuse old state. */
    memcpy(raw,good,sizeof(raw));writeFile(argv[1],sizeof(raw)-1,0);assert(Port_CheckpointDiscGroupBegin()<0);
    writeFile(argv[1],sizeof(raw),1);assert(Port_CheckpointDiscGroupBegin()<0);
    /* Last shot of last snapshot: a nonfinite dynamic scalar. */
    put32(raw+sizeof(raw)-8,0x7fc00000);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscGroupBegin()<0);
    memcpy(raw,good,sizeof(raw));put32(raw+28,PACKET-1);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscGroupBegin()<0);
    memcpy(raw,good,sizeof(raw));writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscGroupBegin()==1);
    env("BT3_CHECKPOINT_DISC_GROUP_OUT",argv[1]);assert(Port_CheckpointDiscGroupBegin()<0);assert(!Port_CheckpointDiscGroupApply(1,4));
    assert(!remove(argv[1]));puts("PASS four-shot trace validates every record before construction/application; malformed last shot, build/size/truncation/trailing data and stale reuse rejected");return 0;
}
