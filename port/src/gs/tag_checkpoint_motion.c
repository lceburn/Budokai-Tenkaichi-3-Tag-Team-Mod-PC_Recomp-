#include "../../include/tag_checkpoint_motion.h"
#include <stdint.h>
#include <string.h>
static const unsigned char magic[8]={'T','C','M','O','T','0','0','1'};
static unsigned u16(const unsigned char *p){return (unsigned)p[0]|((unsigned)p[1]<<8);}
static uint32_t u32(const unsigned char *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static void put32(unsigned char *p,uint32_t n) {
    unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));
}
static int finite_word(const unsigned char *p){return (u32(p)&0x7f800000u)!=0x7f800000u;}
int TcMotion_Measure(const unsigned char *data,size_t bytes,size_t *used) {
    size_t header,end;unsigned node,event;
    if(!data || !used || bytes<148 || bytes>TC_MOTION_MAX)return 0;
    header=148+16u*data[1];if(header>bytes)return 0;end=header;
    for(node=0;node<71;node++) {
        size_t offset=(size_t)u16(data+6+node*2)*4,extent;unsigned count,rotation,key;
        uint32_t previous=0;
        if(!offset)continue;
        if(offset<header || offset>bytes-4)return 0;
        rotation=u16(data+offset)&1;count=u16(data+offset+2);
        if(!count)return 0;
        extent=4+(size_t)count*(rotation?8:24)+(rotation && count>1?(size_t)count*2:0);
        if(extent>bytes-offset)return 0;
        for(key=0;key<count;key++) {
            const unsigned char *at=data+offset+4+(size_t)key*(rotation?8:24);
            uint32_t frame=0;
            if((at[(rotation?0:16)+7]>>4)>3)return 0;
            if(!rotation) {
                if(!finite_word(at) || !finite_word(at+4) || !finite_word(at+8))return 0;
                frame=u32(at+12);
            }else if(count>1)frame=u16(data+offset+4+(size_t)count*8+key*2);
            if(key && frame<previous)return 0;
            previous=frame;
        }
        if(offset+extent>end)end=offset+extent;
    }
    for(event=0;event<data[1];event++) {
        const unsigned char *at=data+148+event*16;
        if(u32(at)&1u) { /* hit-begin's volume is dereferenced at the matching hit-end */
            size_t shape=(size_t)u16(at+10)*4;unsigned n;
            if(shape<header || shape>bytes || 28>bytes-shape)return 0;
            for(n=0;n<7;n++)if(n!=3 && !finite_word(data+shape+n*4))return 0;
            if(shape+28>end)end=shape+28;
        }
    }
    end=(end+3)&~(size_t)3;if(end>bytes)return 0;
    *used=end;return 1;
}
int TcMotion_Encode(const unsigned char *motion,size_t bytes,unsigned char *out,size_t capacity,size_t *written) {
    size_t used;
    if(!out || !written || !TcMotion_Measure(motion,bytes,&used) || capacity<TC_MOTION_HEADER+used)return 0;
    memmove(out+TC_MOTION_HEADER,motion,used);
    memcpy(out,magic,8);put32(out+8,(uint32_t)used);put32(out+12,0);
    *written=TC_MOTION_HEADER+used;return 1;
}
int TcMotion_Decode(const unsigned char *data,size_t bytes,unsigned char *out,size_t capacity,size_t *written) {
    size_t used,expected;
    if(!data || !out || !written || bytes<TC_MOTION_HEADER || memcmp(data,magic,8) || u32(data+12))return 0;
    expected=u32(data+8);
    if(expected>TC_MOTION_MAX || expected>capacity || bytes!=TC_MOTION_HEADER+expected ||
       !TcMotion_Measure(data+TC_MOTION_HEADER,expected,&used) || used!=expected)return 0;
    memmove(out,data+TC_MOTION_HEADER,used);*written=used;return 1;
}
