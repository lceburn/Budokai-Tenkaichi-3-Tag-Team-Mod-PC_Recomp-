#include "../include/tag_checkpoint_motion.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static unsigned char motion[TC_MOTION_MAX],out[TC_MOTION_MAX],packet[TC_MOTION_MAX+16],again[TC_MOTION_MAX+16];
static void put16(unsigned char *p,unsigned n){p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
int main(int argc,char **argv) {
    size_t used,written=999,decoded=999,i;uint32_t random=1234567;
    if(argc==2) {
        FILE *f=fopen(argv[1],"rb");assert(f);used=fread(motion,1,sizeof(motion),f);assert(fgetc(f)==EOF);fclose(f);
        if(!TcMotion_Measure(motion,used,&used)){fprintf(stderr,"Rejected captured decoded motion\n");return 1;}
    }else {
        assert(argc==1);put16(motion+2,30);motion[1]=2;
        put32(motion+148,1);put16(motion+158,58); /* hit begin, volume at 232 */
        put32(motion+164,2);put16(motion+172,30); /* hit end */
        put16(motion+6,45);put16(motion+182,2); /* full track at 180 */
        put32(motion+184+24+12,30); /* second key's frame */
        assert(TcMotion_Measure(motion,sizeof(motion),&used) && used==260);
    }
    assert(TcMotion_Encode(motion,used,packet,sizeof(packet),&written) && written==used+16);
    memset(out,0xa5,sizeof(out));assert(TcMotion_Decode(packet,written,out,sizeof(out),&decoded));
    assert(decoded==used && !memcmp(out,motion,used));
    assert(TcMotion_Encode(out,decoded,again,sizeof(again),&decoded) && decoded==written && !memcmp(packet,again,written));
    for(i=0;i<written;i++) {
        memset(out,0xa5,sizeof(out));decoded=999;
        assert(!TcMotion_Decode(packet,i,out,sizeof(out),&decoded) && decoded==999);
        for(size_t n=0;n<sizeof(out);n++)assert(out[n]==0xa5);
    }
    memcpy(again,packet,written);decoded=999;assert(TcMotion_Decode(again,written,again,sizeof(again),&decoded));
    assert(decoded==used && !memcmp(again,motion,used)); /* safe rebasing, including overlapping storage */
    /* Exercise bounded offset/key validation under ASan/UBSan. This is a
       deterministic malformed-data test, not production packet fuzz coverage. */
    for(i=0;i<20000;i++) {
        size_t n;
        memcpy(out,motion,used);random=random*1664525u+1013904223u;
        n=random%used;out[n]^=(unsigned char)(1+(random>>24));
        (void)TcMotion_Measure(out,used,&decoded);
    }
    if(argc==1) {
        memcpy(out,motion,used);put16(out+6,0xffff);assert(!TcMotion_Measure(out,used,&decoded));
        memcpy(out,motion,used);put16(out+182,0);assert(!TcMotion_Measure(out,used,&decoded));
        memcpy(out,motion,used);put32(out+184,0x7fc00000u);assert(!TcMotion_Measure(out,used,&decoded));
        memcpy(out,motion,used);put16(out+158,0xffff);assert(!TcMotion_Measure(out,used,&decoded));
        /* Rotation-only single-key tracks have no time array; multi-key
           tracks append u16 times after the packed quaternion array. */
        memset(out,0,sizeof(out));put16(out+6,37);put16(out+148,1);put16(out+150,1);
        assert(TcMotion_Measure(out,sizeof(out),&decoded) && decoded==160);
        put16(out+150,2);put16(out+170,30);
        assert(TcMotion_Measure(out,sizeof(out),&decoded) && decoded==172);
        put16(out+168,1);put16(out+170,0);
        assert(!TcMotion_Measure(out,sizeof(out),&decoded));
    }
    memset(out,0xa5,sizeof(out));decoded=999;
    assert(!TcMotion_Decode(packet,written,out,used-1,&decoded) && decoded==999);
    for(i=0;i<sizeof(out);i++)assert(out[i]==0xa5);
    printf("PASS pointer-free decoded motion: %zu bytes; rebased copy, invalid bounds/keys, truncation and failure atomicity\n",used);
    return 0;
}
