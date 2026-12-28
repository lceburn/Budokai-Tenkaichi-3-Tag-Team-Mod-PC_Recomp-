#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_stage_rigid.h"
#include "../include/port_compat.h" /* the game's PS2 long is 64-bit on Windows too */
#include "sys/rigid.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
_Static_assert(sizeof(RigidBody)==0x220 && offsetof(RigidBody,user)==0xe4 && offsetof(RigidBody,sphere)==0x1f0,"native rigid layout changed");
static unsigned char a[TC_RIGID_NATIVE_BYTES],b[TC_RIGID_NATIVE_BYTES],before[TC_RIGID_NATIVE_BYTES];
static unsigned char packet[TC_RIGID_PACKET_MAX],again[TC_RIGID_PACKET_MAX],bad[TC_RIGID_PACKET_MAX];
int Port_CheckpointCombinedSection(unsigned kind,const unsigned char **data,size_t *bytes){(void)kind;(void)data;(void)bytes;return 0;} /* standalone legacy-file path */
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
static void put(unsigned char *p,unsigned x){memcpy(p,&x,4);}
static unsigned get(const unsigned char *p){unsigned x;memcpy(&x,p,4);return x;}
extern int Port_CheckpointRigidStep(unsigned,unsigned);
static void env(const char *key,const char *value){
#ifdef _WIN32
    char text[4096];assert(snprintf(text,sizeof(text),"%s=%s",key,value?value:"")<(int)sizeof(text));assert(!_putenv(text));
#else
    assert(value?!setenv(key,value,1):!unsetenv(key));
#endif
}
static void badFile(const char *path,unsigned kind){
    unsigned char h[24]={0};unsigned i;FILE *f=fopen(path,"wb");assert(f);
    memcpy(h,"TCRJ0001",8);put(h+8,32);put(h+12,10);put(h+16,0x9abcdef0);put(h+20,0x12345678);
    if(kind==3)h[16]^=1;if(kind==4)put(h+8,TC_RIGID_PACKET_MAX+1);
    assert(fwrite(h,1,24,f)==24);
    for(i=0;i<10;i++){
        unsigned char p[32];memcpy(p,packet,32);if(kind==0 && i==9)p[0]^=1;
        assert(fwrite(p,1,kind==1 && i==9?31:32,f)==(kind==1 && i==9?31:32));
    }
    if(kind==2)assert(fputc(1,f)!=EOF);assert(!fclose(f));
}
static void init(unsigned char *p,unsigned base,unsigned count){
    unsigned i;memset(p,0,TC_RIGID_NATIVE_BYTES);for(i=0;i<128;i++)put(p+i*0x240+12,i+1);
    put(p+0x12008,count);put(p+0x1200c,count);put(p+0x12004,count?base:0);
    for(i=0;i<count;i++){
        unsigned char *n=p+i*0x240,*body=n+16;
        put(n,i?base+(i-1)*0x240:0);put(n+4,i+1<count?base+(i+1)*0x240:0);put(n+8,0x3ac49ba6);
        put(body,1);put(body+8,0x3f800000);put(body+0x10,0x3f800000);put(body+0x14,0x3f800000);put(body+0x18,0x3f800000);
        put(body+0x1e0,0x3f800000);put(body+0x200,0x3f800000);
    }
}
int main(int argc,char **argv){
    TcRigidBinding x={a,sizeof(a),0x100000},y={b,sizeof(b),0x900000};unsigned i;size_t bytes,n;
    for(i=0;i<3;i++){
        unsigned count=i==0?0:i==1?4:127;init(a,x.address,count);init(b,y.address,count);memset(b+0x234,0x5a,12);
        assert(TcRigid_Capture(&x,packet,sizeof(packet),&bytes) && TcRigid_Validate(packet,bytes));assert(TcRigid_Apply(&y,packet,bytes));
        assert(TcRigid_Capture(&y,again,sizeof(again),&n) && n==bytes && !memcmp(packet,again,n));
        if(count){assert(get(b+4)==y.address+0x240);assert(get(b+0x240)==y.address);}
        assert(b[0x234]==0x5a);
    }
    init(a,x.address,4);init(b,y.address,4);
    /* active 0->2, free 3->1; the previous link of a free node is not a list. */
    put(a+4,x.address+2*0x240);put(a+2*0x240,x.address);put(a+2*0x240+4,0);put(a+0x12000,x.address+3*0x240);put(a+3*0x240+4,x.address+0x240);put(a+0x240+4,0);put(a+0x1200c,2);
    assert(TcRigid_Capture(&x,packet,sizeof(packet),&bytes) && TcRigid_Apply(&y,packet,bytes));
    before[0]=0;memcpy(before,b,sizeof(b));memcpy(bad,packet,bytes);put(bad+32+2*TC_RIGID_NODE_BYTES+4,2);
    assert(!TcRigid_Apply(&y,bad,bytes) && !memcmp(before,b,sizeof(b)));
    memcpy(bad,packet,bytes);put(bad+32+3*TC_RIGID_NODE_BYTES+24,0x7fc00000);assert(!TcRigid_Apply(&y,bad,bytes));
    assert(!TcRigid_Apply(&y,packet,bytes-1) && !memcmp(before,b,sizeof(b)));
    put(b+16+0xe4,0x12345678);memcpy(before,b,sizeof(b));assert(!TcRigid_Apply(&y,packet,bytes) && !memcmp(before,b,sizeof(b)));
    put(a+16+0xe4,1);n=123;assert(!TcRigid_Capture(&x,packet,sizeof(packet),&n) && n==123);
    if(argc==2){
        char path[4096];unsigned kind;assert(snprintf(path,sizeof(path),"%s.rigid",argv[1])<(int)sizeof(path));
        env("BT3_CHECKPOINT_DISC_BUILD_TEST",NULL);env("BT3_CHECKPOINT_STAGE_RIGID",NULL);assert(Port_CheckpointRigidStep(99,0));
        env("BT3_CHECKPOINT_DISC_BUILD_TEST","1");env("BT3_CHECKPOINT_STAGE_RIGID","1");env("BT3_CHECKPOINT_DISC_BUILD_IN",argv[1]);
        init(a,x.address,0);assert(TcRigid_Capture(&x,packet,sizeof(packet),&bytes) && bytes==32);
        for(kind=0;kind<5;kind++){badFile(path,kind);assert(!Port_CheckpointRigidStep(0,1));} /* invalid local address must never be reached */
        assert(!Port_CheckpointRigidStep(10,1));assert(!remove(path));
        puts("PASS complete-file preflight rejects bad final record, truncation, trailing bytes, build identity and record length before accessing the local destination");
    }
    puts("PASS rigid empty/full native capacity, numeric continuation data, local pointer rebinding, mixed active/free lists, protected tail padding, rejected user pointers/cycles/late NaN/truncation before writes");return 0;
}
