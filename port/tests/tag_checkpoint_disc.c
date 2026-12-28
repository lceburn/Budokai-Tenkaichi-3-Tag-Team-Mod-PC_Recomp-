#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_disc.h"
#include "battle/btl_char_fx.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
_Static_assert(sizeof(FxHitArg2)==0x50,"ki attack parameter size changed");
_Static_assert(offsetof(FxHitArg2,unk2C)==0x2c && offsetof(FxHitArg2,unk40)==0x40 && offsetof(FxHitArg2,unk41)==0x41,"ki attack numeric lanes changed");
static unsigned char sourceTask[TC_DISC_TASK_BYTES],targetTask[TC_DISC_TASK_BYTES],expectedTask[TC_DISC_TASK_BYTES];
static unsigned char sourceWork[TC_DISC_WORK_BYTES],targetWork[TC_DISC_WORK_BYTES],expectedWork[TC_DISC_WORK_BYTES];
static void put32(unsigned char *p,uint32_t n){memcpy(p,&n,4);}
extern int Port_CheckpointDiscClone(unsigned,unsigned,unsigned),Port_CheckpointDiscEqual(unsigned,unsigned,unsigned);
/* Standalone fixture identity; native game tests use the real build identity. */
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
int main(void) {
    TcDiscBinding source={2,1,0x239,sourceTask,sourceWork,sizeof(sourceTask),sizeof(sourceWork)},target;
    TcDisc saved,decoded,before,bad;unsigned i;unsigned char packet[TC_DISC_PACKET_BYTES],again[TC_DISC_PACKET_BYTES];
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_DISC_FLIGHT_TEST="));
#else
    assert(!unsetenv("BT3_CHECKPOINT_DISC_FLIGHT_TEST"));
#endif
    assert(!Port_CheckpointDiscClone(1,2,0x239));
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_DISC_FLIGHT_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_DISC_FLIGHT_TEST","1",1));
#endif
    assert(!Port_CheckpointDiscClone(0,0,0x239));assert(!Port_CheckpointDiscEqual(0,0,0x239));
    memset(sourceTask,0,sizeof(sourceTask));memset(sourceWork,0,sizeof(sourceWork));
    sourceTask[0]=0xfe;sourceTask[2]=0x12;sourceTask[3]=0x34;put32(sourceTask+4,0x1000);put32(sourceTask+0x1c,0x3f800000);
    put32(sourceTask+0x38,0x12000000); /* This native address never enters the packet. */
    put32(sourceWork+0x48,0x3f800000);put32(sourceWork+0x50,0x41200000);
    put32(sourceWork+0x60,0x3f800000);put32(sourceWork+0x64,0x40000000);put32(sourceWork+0x68,0x40000000);
    put32(sourceWork+0x70,0x3f333333);sourceWork[0x85]=1;sourceWork[0x86]=2;sourceWork[0x87]=1;
    put32(sourceWork+0x98,0x3f800000);put32(sourceWork+0xb0,0x40000000);
    put32(sourceWork+0xb8,0x3f800000);sourceWork[0xd1]=2;
    for(i=0;i<31;i++)put32(sourceWork+0x440+i*4,0x3f800000+i);
    put32(sourceWork+0x4bc,0x3861);
    assert(TcDisc_Capture(&source,&saved));assert(TcDisc_Encode(&saved,packet,sizeof(packet)));
    assert(TcDisc_Decode(packet,sizeof(packet),&decoded));assert(!memcmp(&saved,&decoded,sizeof(saved)));
    memset(targetTask,0xa5,sizeof(targetTask));memset(targetWork,0xa5,sizeof(targetWork));
    memset(targetWork+0x30,0,8);targetWork[0x86]=2;targetWork[0x87]=1;put32(targetWork+0x4bc,1);
    target=source;target.task=targetTask;target.work=targetWork;
    memcpy(expectedTask,targetTask,sizeof(targetTask));memcpy(expectedWork,targetWork,sizeof(targetWork));
    expectedTask[0]=(expectedTask[0]&~3u)|(sourceTask[0]&3);expectedTask[1]=sourceTask[1];
    memcpy(expectedTask+4,sourceTask+4,28);
    memcpy(expectedWork+0x40,sourceWork+0x40,80);memcpy(expectedWork+0x90,sourceWork+0x90,66);
    memcpy(expectedWork+0x440,sourceWork+0x440,128);
    assert(TcDisc_Apply(&decoded,&target));assert(!memcmp(targetTask,expectedTask,sizeof(targetTask)));
    assert(!memcmp(targetWork,expectedWork,sizeof(targetWork)));
    assert(TcDisc_Capture(&target,&decoded));assert(TcDisc_Encode(&decoded,again,sizeof(again)));
    assert(!memcmp(packet,again,sizeof(packet)));before=decoded;
    for(i=0;i<sizeof(packet);i++){assert(!TcDisc_Decode(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));}
    target.resource++;assert(!TcDisc_Apply(&saved,&target));target.resource--;
    target.workBytes--;assert(!TcDisc_Apply(&saved,&target));target.workBytes++;
    bad=saved;bad.dynamic[30]=0x7fc00000;assert(!TcDisc_Apply(&bad,&target));
    bad=saved;bad.dynamic[31]|=0x80;assert(!TcDisc_Apply(&bad,&target));
    bad=saved;bad.attack[16]=65536;assert(!TcDisc_Apply(&bad,&target));
    assert(!memcmp(targetTask,expectedTask,sizeof(targetTask)));assert(!memcmp(targetWork,expectedWork,sizeof(targetWork)));
    put32(sourceWork+0x30,0x12345678);assert(!TcDisc_Capture(&source,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));
    put32(sourceWork+0x30,0);
    for(i=0;i<2;i++) {
        unsigned kind=i?3:0;
        source.kind=target.kind=kind;source.resource=target.resource=kind==3?0x23b:0x239;
        sourceWork[0x87]=targetWork[0x87]=(unsigned char)kind;
        put32(sourceWork+0x4bc,kind==3?0x2861:9);
        assert(TcDisc_Capture(&source,&saved));assert(TcDisc_Encode(&saved,packet,sizeof(packet)));
        assert(TcDisc_Decode(packet,sizeof(packet),&decoded));assert(TcDisc_Apply(&decoded,&target));
        assert(TcDisc_Capture(&target,&decoded));assert(TcDisc_Encode(&decoded,again,sizeof(again)));
        assert(!memcmp(packet,again,sizeof(packet)));
    }
    puts("PASS ordinary disc numeric state: different-address restore preserves task identity, pointers, model/texture resources and padding; unsupported pieces/resources/NaN/truncation fail atomically");
    return 0;
}
