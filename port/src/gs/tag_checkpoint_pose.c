#include "../../include/tag_checkpoint_pose.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','P','O','S','E','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static int identity(uint32_t actor,uint32_t chara,uint32_t outfit,uint32_t count) {
    return actor<15 && chara<65536 && outfit<16 && count && count<=TC_POSE_NODES;
}
static int valid(const TcPose *s) {
    unsigned n,w;
    if(!s || !identity(s->actor,s->chara,s->costume,s->count))return 0;
    for(n=0;n<s->count;n++) {
        if(s->node[n].id>=TC_POSE_NODES || (n && s->node[n-1].id>=s->node[n].id))return 0;
        for(w=0;w<TC_POSE_WORDS;w++)if((s->node[n].word[w]&0x7f800000u)==0x7f800000u)return 0;
    }
    return 1;
}
static int binding(const TcPoseBinding *b) {
    unsigned n;
    if(!b || !identity(b->actor,b->chara,b->costume,b->count))return 0;
    for(n=0;n<b->count;n++) {
        const TcPoseLocalNode *node=&b->node[n];
        if(!node->data || node->bytes<TC_POSE_NATIVE_BYTES || node->id>=TC_POSE_NODES ||
           (n && b->node[n-1].id>=node->id) || get32(node->data+8)!=node->id)return 0;
    }
    return 1;
}
int TcPose_Capture(const TcPoseBinding *b,TcPose *out) {
    TcPose s;unsigned n;
    if(!out || !binding(b))return 0;
    memset(&s,0,sizeof(s));s.actor=b->actor;s.chara=b->chara;s.costume=b->costume;s.count=b->count;
    for(n=0;n<s.count;n++) {
        s.node[n].id=b->node[n].id;
        memcpy(s.node[n].word,b->node[n].data+0x10,sizeof(s.node[n].word));
    }
    if(!valid(&s))return 0;
    *out=s;return 1;
}
int TcPose_Apply(const TcPose *s,const TcPoseBinding *b) {
    unsigned n;
    if(!valid(s) || !binding(b) || s->actor!=b->actor || s->chara!=b->chara ||
       s->costume!=b->costume || s->count!=b->count)return 0;
    for(n=0;n<s->count;n++)if(s->node[n].id!=b->node[n].id)return 0;
    for(n=0;n<s->count;n++)memcpy(b->node[n].data+0x10,s->node[n].word,sizeof(s->node[n].word));
    return 1;
}
int TcPose_Encode(const TcPose *s,unsigned char *out,size_t capacity,size_t *written) {
    unsigned n,w;size_t at=32,bytes;
    if(!out || !written || !valid(s))return 0;
    bytes=32+(size_t)s->count*212;if(bytes>capacity)return 0;
    memcpy(out,magic,8);put32(out+8,(uint32_t)bytes);put32(out+12,0);
    put32(out+16,s->actor);put32(out+20,s->chara);put32(out+24,s->costume);put32(out+28,s->count);
    for(n=0;n<s->count;n++) {
        put32(out+at,s->node[n].id);at+=4;
        for(w=0;w<TC_POSE_WORDS;w++,at+=4)put32(out+at,s->node[n].word[w]);
    }
    *written=at;return 1;
}
int TcPose_Decode(const unsigned char *data,size_t bytes,TcPose *out) {
    TcPose s;unsigned n,w;size_t at=32;
    if(!data || !out || bytes<32 || bytes>TC_POSE_PACKET_MAX || memcmp(data,magic,8) ||
       get32(data+8)!=bytes || get32(data+12))return 0;
    memset(&s,0,sizeof(s));s.actor=get32(data+16);s.chara=get32(data+20);
    s.costume=get32(data+24);s.count=get32(data+28);
    if(!identity(s.actor,s.chara,s.costume,s.count) || bytes!=32+(size_t)s.count*212)return 0;
    for(n=0;n<s.count;n++) {
        s.node[n].id=get32(data+at);at+=4;
        for(w=0;w<TC_POSE_WORDS;w++,at+=4)s.node[n].word[w]=get32(data+at);
    }
    if(!valid(&s))return 0;
    *out=s;return 1;
}
