#include "../include/tag_checkpoint_pose.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static TcPose saved,decoded,before;
static TcPoseBinding source,target;
static unsigned char src[3][TC_POSE_NATIVE_BYTES],dst[3][TC_POSE_NATIVE_BYTES],expected[3][TC_POSE_NATIVE_BYTES];
static unsigned char packet[TC_POSE_PACKET_MAX],again[TC_POSE_PACKET_MAX];
static void put32(unsigned char *p,uint32_t value){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(value>>(i*8));}
int main(void) {
    unsigned n,w;size_t bytes,other;uint32_t ids[3]={0,70,168};
    source.actor=target.actor=1;source.chara=target.chara=512;source.count=target.count=3;
    for(n=0;n<3;n++) {
        memset(src[n],0x11,sizeof(src[n]));memset(dst[n],0xa5,sizeof(dst[n]));
        put32(src[n]+8,ids[n]);put32(dst[n]+8,ids[n]);
        for(w=0;w<TC_POSE_WORDS;w++)put32(src[n]+0x10+w*4,0x3f800000u+n*100+w);
        source.node[n]=(TcPoseLocalNode){ids[n],src[n],sizeof(src[n])};
        target.node[n]=(TcPoseLocalNode){ids[n],dst[n],sizeof(dst[n])};
        memcpy(expected[n],dst[n],16);memcpy(expected[n]+16,src[n]+16,sizeof(src[n])-16);
    }
    assert(TcPose_Capture(&source,&saved));assert(TcPose_Encode(&saved,packet,sizeof(packet),&bytes));
    assert(TcPose_Decode(packet,bytes,&decoded));assert(TcPose_Apply(&decoded,&target));
    assert(!memcmp(dst,expected,sizeof(dst))); /* receiver links/visibility remain 0xA5 */
    assert(TcPose_Capture(&target,&decoded));assert(TcPose_Encode(&decoded,again,sizeof(again),&other));
    assert(bytes==other && !memcmp(packet,again,bytes));
    before=decoded;
    for(n=0;n<bytes;n++) {
        assert(!TcPose_Decode(packet,n,&decoded));assert(!memcmp(&decoded,&before,sizeof(before)));
    }
    target.node[2].bytes=16;dst[0][16]^=255;
    assert(!TcPose_Apply(&saved,&target));assert(dst[0][16]==(unsigned char)(expected[0][16]^255));
    dst[0][16]=expected[0][16];target.node[2].bytes=TC_POSE_NATIVE_BYTES;
    target.node[2].id=167;put32(dst[2]+8,167);
    assert(!TcPose_Apply(&saved,&target));assert(!memcmp(dst[0],expected[0],sizeof(dst[0])));
    target.node[2].id=168;put32(dst[2]+8,168);
    decoded=saved;decoded.node[1].id=0;assert(!TcPose_Apply(&decoded,&target));
    decoded=saved;decoded.node[1].word[40]=0x7fc00000u;assert(!TcPose_Apply(&decoded,&target));
    assert(!memcmp(dst,expected,sizeof(dst)));
    puts("PASS numeric node/blend poses: ID binding at different addresses, receiver links/visibility preserved, topology/NaN/truncation rejection and no partial application");
    return 0;
}
