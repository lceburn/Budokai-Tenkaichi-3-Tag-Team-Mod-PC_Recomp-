#include "../include/tag_checkpoint_animation.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static TcAnimation saved,decoded,before;
static unsigned char source[TC_ANIM_OBJECT_BYTES],target[TC_ANIM_OBJECT_BYTES],expected[TC_ANIM_OBJECT_BYTES];
static unsigned char sourceMotion[2][TC_MOTION_MAX],targetMotion[2][TC_MOTION_MAX];
static unsigned char packet[TC_ANIM_PACKET_MAX],again[TC_ANIM_PACKET_MAX];
static void put16(unsigned char *p,unsigned n){p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int main(int argc,char **argv) {
    TcAnimBinding src={0},dst;unsigned l,i;size_t written,other;
    src.actor=0;src.chara=3;src.object=source;src.objectBytes=sizeof(source);
    if(argc==2) {
        char path[1600];FILE *f;
        assert(snprintf(path,sizeof(path),"%s.object",argv[1])<(int)sizeof(path));
        f=fopen(path,"rb");assert(f);assert(fread(source,1,sizeof(source),f)==sizeof(source));fclose(f);
        src.chara=get32(source+0xc);
        for(l=0;l<2;l++) {
            src.address[l]=get32(source+0xb40+l*0x98);
            if(src.address[l]) {
                assert(snprintf(path,sizeof(path),"%s-layer%u.motion",argv[1],l)<(int)sizeof(path));
                f=fopen(path,"rb");assert(f);
                src.motionBytes[l]=fread(sourceMotion[l],1,sizeof(sourceMotion[l]),f);fclose(f);
                src.motion[l]=sourceMotion[l];
            }
        }
    }else {
        assert(argc==1);memset(source,0x11,sizeof(source));
        memset(source+0xb40,0,0x1e0);
        put32(source+0xc70,1);put32(source+0xc74,2);put32(source+0xc78,0x40a00000);
        put32(source+0xc7c,0x40800000);put32(source+0xc80,0x3f800000);put32(source+0xcb8,0x3f800000);
        for(l=0;l<2;l++) {
            src.address[l]=0x13000000+l*0x10000;src.motion[l]=sourceMotion[l];src.motionBytes[l]=TC_MOTION_MAX;
            put32(source+0xb40+l*0x98,src.address[l]);put32(source+0xb44+l*0x98,0x41f00000);
            put16(source+0xb48+l*0x98,5+l);put16(source+0xb4a+l*0x98,1);
            put16(sourceMotion[l]+2,30);put16(sourceMotion[l]+6,37);
            put16(sourceMotion[l]+148,1);put16(sourceMotion[l]+150,2);put16(sourceMotion[l]+170,30);
        }
    }
    assert(TcAnimation_Capture(&src,&saved));
    assert(TcAnimation_Encode(&saved,packet,sizeof(packet),&written));
    assert(TcAnimation_Decode(packet,written,&decoded));
    assert(TcAnimation_Encode(&decoded,again,sizeof(again),&other) && other==written && !memcmp(packet,again,written));
    dst=src;dst.object=target;memcpy(target,source,sizeof(target));memcpy(expected,source,sizeof(expected));
    memset(targetMotion,0xa5,sizeof(targetMotion));
    for(l=0;l<2;l++) {
        dst.motion[l]=targetMotion[l];dst.motionBytes[l]=TC_MOTION_MAX;
        dst.address[l]=0x15000000+l*0x10000;
        put32(expected+0xb40+l*0x98,decoded.layer[l].present?dst.address[l]:0);
    }
    /* Both destination layers start inactive; prepared local storage is sufficient. */
    put32(target+0xb40,0);put32(target+0xbd8,0);
    memset(target+0xb44,0,148);memset(target+0xbdc,0,148);memset(target+0xc70,0,0xb0);
    assert(TcAnimation_Apply(&decoded,&dst));assert(!memcmp(target,expected,sizeof(target)));
    for(l=0;l<2;l++)assert(!memcmp(targetMotion[l],decoded.layer[l].motion,decoded.layer[l].bytes));
    assert(TcAnimation_Capture(&dst,&before));
    assert(TcAnimation_Encode(&before,again,sizeof(again),&other) && other==written && !memcmp(packet,again,written));
    /* A different receiver binding does not authorize a different model. */
    dst.chara++;assert(!TcAnimation_Apply(&saved,&dst));assert(!memcmp(target,expected,sizeof(target)));dst.chara--;
    dst.motionBytes[0]=0;assert(!TcAnimation_Apply(&saved,&dst));assert(!memcmp(target,expected,sizeof(target)));dst.motionBytes[0]=TC_MOTION_MAX;
    if(saved.layer[1].present) {
        unsigned char prior=targetMotion[0][0];targetMotion[0][0]^=255;
        dst.motionBytes[1]=0;assert(!TcAnimation_Apply(&saved,&dst));
        assert(targetMotion[0][0]==(unsigned char)(prior^255));
        targetMotion[0][0]=prior;dst.motionBytes[1]=TC_MOTION_MAX;
    }
    before=decoded;
    decoded.clock[1]=3;assert(!TcAnimation_Apply(&decoded,&dst));assert(!memcmp(target,expected,sizeof(target)));decoded=before;
    decoded.layer[0].numeric[1]|=0xffff0000u;
    assert(!TcAnimation_Apply(&decoded,&dst));assert(!memcmp(target,expected,sizeof(target)));decoded=before;
    for(i=0;i<written;i++) {
        assert(!TcAnimation_Decode(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));
    }
    memcpy(again,packet,written);again[12]=1;assert(!TcAnimation_Decode(again,written,&decoded));
    assert(!memcmp(&before,&decoded,sizeof(before)));
    printf("PASS animation-player component: %zu-byte packet; two local layer bindings, clocks/cursors/events and atomic rejection; not full fighter restore\n",written);
    return 0;
}
