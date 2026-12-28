#define _POSIX_C_SOURCE 200809L
#include "../include/tag_checkpoint_flags.h"
#include "battle/btl_char_flag.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
_Static_assert(BTL_FLAG_COUNT==TC_FLAGS_COUNT,"flag count changed");
_Static_assert(BTL_FLAG_BYTES==TC_FLAGS_ARRAY_BYTES,"flag array changed");
_Static_assert(offsetof(BtlFlagChr,stage)==0x1084,"stage layout changed");
_Static_assert(offsetof(BtlFlagChr,stamp)+BTL_FLAG_COUNT==0x1084+TC_FLAGS_STATE_BYTES,"stamp layout changed");
_Static_assert(offsetof(BtlFlagChr,bits)==0x1538,"frame bits layout changed");
_Static_assert(sizeof(BtlFlagChr)==TC_FLAGS_NATIVE_BYTES,"fighter size changed");
extern int Port_CheckpointFlagsProbe(unsigned,unsigned,unsigned,unsigned,unsigned);
static BtlFlagChr src,dst,expected;
static unsigned char *raw(BtlFlagChr *c){return (unsigned char *)c;}
int main(int argc,char **argv) {
    TcFlagsBinding b={1,3,0,0,(unsigned char *)&src,sizeof(src)},target;
    TcFlags saved,decoded,before,bad;unsigned char packet[TC_FLAGS_PACKET_BYTES],again[TC_FLAGS_PACKET_BYTES];unsigned i,n;
    const unsigned char stages[]={5,12,1,2,3,4,5};
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST="));
#else
    assert(!unsetenv("BT3_CHECKPOINT_FIGHTER_TEST"));
#endif
    assert(!Port_CheckpointFlagsProbe(0,3,0,0,1));
#ifdef _WIN32
    assert(!_putenv("BT3_CHECKPOINT_FIGHTER_TEST=1"));
#else
    assert(!setenv("BT3_CHECKPOINT_FIGHTER_TEST","1",1));
#endif
    assert(!Port_CheckpointFlagsProbe(0,3,0,0,0));
    if(argc==2) {
        FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(&src,1,sizeof(src),f)==sizeof(src));assert(fgetc(f)==EOF);fclose(f);
    }else {
        assert(argc==1);memset(&src,0,sizeof(src));
        BtlChar_SetStage(&src,4);BtlChar_SetHeldFlag(&src,5);BtlChar_SetFlag(&src,0x98);
        src.bits.frame=0x123456789abcdef0ULL;src.bits.once[0]=1;
    }
    assert(TcFlags_Capture(&b,&saved));assert(TcFlags_Encode(&saved,packet,sizeof(packet)));
    assert(TcFlags_Decode(packet,sizeof(packet),&decoded));assert(!memcmp(&saved,&decoded,sizeof(saved)));
    dst=src;memset(raw(&dst)+0x1084,0,TC_FLAGS_STATE_BYTES);memset(raw(&dst)+0x1538,0,8);
    memset(raw(&dst)+0x1540,0xa4,8);memset(raw(&dst)+0x15e8,0xa5,12);
    expected=src;memset(raw(&expected)+0x1540,0xa4,8);raw(&expected)[0x1540]|=saved.clashOnce;
    memset(raw(&expected)+0x15e8,0xa5,12);
    target=b;target.fighter=raw(&dst);
    assert(TcFlags_Apply(&decoded,&target));assert(!memcmp(&dst,&expected,sizeof(dst)));
    assert(TcFlags_Capture(&target,&decoded));assert(TcFlags_Encode(&decoded,again,sizeof(again)));
    assert(!memcmp(packet,again,sizeof(packet)));
    before=decoded;
    for(i=0;i<sizeof(packet);i++){assert(!TcFlags_Decode(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));}
    bad=saved;bad.state[TC_FLAGS_STATE_BYTES-1]=13;assert(!TcFlags_Apply(&bad,&target));
    bad=saved;bad.clashOnce=2;assert(!TcFlags_Apply(&bad,&target));
    target.member++;assert(!TcFlags_Apply(&saved,&target));target.member--;
    assert(!memcmp(&dst,&expected,sizeof(dst)));
    /* Continue the real engine's promotion/flag operations after restoration,
       comparing each flag's current, previous and rising-edge semantics. */
    for(i=0;i<sizeof(stages);i++) {
        BtlChar_SetStage(&dst,stages[i]);BtlChar_SetStage(&expected,stages[i]);
        if(i==1){BtlChar_SetFlag(&dst,0x70);BtlChar_SetFlag(&expected,0x70);}
        if(i==3){BtlChar_ClearFlag(&dst,5);BtlChar_ClearFlag(&expected,5);}
        for(n=0;n<BTL_FLAG_COUNT;n++) {
            assert(BtlChar_TestFlag(&dst,n)==BtlChar_TestFlag(&expected,n));
            assert(BtlChar_TestPrevFlag(&dst,n)==BtlChar_TestPrevFlag(&expected,n));
            assert(BtlChar_IsFlagRaised(&dst,n)==BtlChar_IsFlagRaised(&expected,n));
        }
        assert(!memcmp(&dst,&expected,sizeof(dst)));
    }
    puts("PASS combat flags: portable restore, local once remainder/links preserved, malformed packets atomic, real engine stage/pulse/history continuation matches");
    return 0;
}
