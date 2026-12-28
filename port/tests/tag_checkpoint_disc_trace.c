#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_disc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {TRACE_BYTES=32+9*TC_DISC_PACKET_BYTES};
static unsigned char raw[TRACE_BYTES],good[TRACE_BYTES];
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
extern int Port_CheckpointDiscTraceBegin(void),Port_CheckpointDiscTraceApply(unsigned,unsigned);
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
    TcDisc s;unsigned i;const uint32_t ages[9]={0x40800000,0x40a00000,0x40c00000,0x40e00000,0x41000000,0x41100000,0x41200000,0x41300000,0x41400000};
    assert(argc==2);memset(&s,0,sizeof(s));s.kind=1;s.resource=0x239;s.arg[17]=1u<<24;s.dynamic[31]=0x21;
    memcpy(raw,"TCDT0001",8);put32(raw+8,TRACE_BYTES);put32(raw+12,9);
    put32(raw+16,0x9abcdef0);put32(raw+20,0x12345678);put32(raw+24,0x239);
    for(i=0;i<9;i++){s.dynamic[28]=ages[i];assert(TcDisc_Encode(&s,raw+32+i*TC_DISC_PACKET_BYTES,TC_DISC_PACKET_BYTES));}
    memcpy(good,raw,sizeof(raw));env("BT3_CHECKPOINT_DISC_FLIGHT_TEST","1");env("BT3_CHECKPOINT_DISC_TRACE_OUT",NULL);
    env("BT3_CHECKPOINT_DISC_FRAME_TEST",NULL);
    env("BT3_CHECKPOINT_DISC_TRACE_IN",argv[1]);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscTraceBegin()==1);
    assert(!Port_CheckpointDiscTraceApply(1,0)); /* No valid binding: no memory access. */
    raw[16]^=1;writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscTraceBegin()<0);
    assert(!Port_CheckpointDiscTraceApply(1,0x239)); /* Failed load cannot reuse a previous trace. */
    memcpy(raw,good,sizeof(raw));writeFile(argv[1],sizeof(raw)-1,0);assert(Port_CheckpointDiscTraceBegin()<0);
    writeFile(argv[1],sizeof(raw),1);assert(Port_CheckpointDiscTraceBegin()<0);
    put32(raw+32+8*TC_DISC_PACKET_BYTES+332,0x7fc00000);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscTraceBegin()<0);
    memcpy(raw,good,sizeof(raw));put32(raw+32+8*TC_DISC_PACKET_BYTES+324,0x41300000);
    writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscTraceBegin()<0); /* Wrong age in final record. */
    memcpy(raw,good,sizeof(raw));writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscTraceBegin()==1);
    env("BT3_CHECKPOINT_DISC_FRAME_TEST","1");assert(Port_CheckpointDiscTraceBegin()<0);
    put32(raw+28,1);writeFile(argv[1],sizeof(raw),0);assert(Port_CheckpointDiscTraceBegin()==1);
    env("BT3_CHECKPOINT_DISC_FRAME_TEST",NULL);assert(Port_CheckpointDiscTraceBegin()<0);
    env("BT3_CHECKPOINT_DISC_TRACE_OUT",argv[1]);assert(Port_CheckpointDiscTraceBegin()<0);
    assert(!remove(argv[1]));
    puts("PASS bounded trace envelope: build/context/age checks, truncation/trailing bytes and malformed final packet rejected before apply; failed load clears previous import");
    return 0;
}
