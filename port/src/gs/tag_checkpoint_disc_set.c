#include "../../include/tag_checkpoint_disc_set.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','D','M','0','0','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
int TcDiscSet_Validate(const TcDiscSet *s) {
    unsigned i,o;unsigned char packet[TC_DISC_PACKET_BYTES];
    if(!s || s->count>TC_DQ_CAPACITY || s->queue.tasks!=s->count ||
       s->queue.owners!=TC_DQ_OWNERS || s->queue.capacity!=TC_DQ_CAPACITY || !TcDiscQueue_Validate(&s->queue))return 0;
    for(i=0;i<s->count;i++)if(!TcDisc_Encode(&s->shot[i],packet,sizeof(packet)))return 0;
    for(o=0;o<TC_DQ_OWNERS;o++) {
        uint32_t at=s->queue.head[o];
        while(at!=TC_DQ_NONE) {
            const TcDiscQueueNode *n=&s->queue.node[at];const TcDisc *shot=&s->shot[n->task];
            if(shot->actor!=o || shot->kind>1 || !!(n->flags&0x10)!=(shot->kind==1))return 0;
            if((n->flags&0x20) && (!(shot->dynamic[31]&0x20) || (shot->dynamic[31]&8)))return 0;
            at=n->next;
        }
    }
    return 1;
}
int TcDiscSet_Capture(const TcDiscBinding *bindings,unsigned count,const TcDiscQueue *queue,TcDiscSet *out) {
    TcDiscSet s;unsigned i;
    if((!bindings && count) || !queue || !out || count>TC_DQ_CAPACITY)return 0;
    memset(&s,0,sizeof(s));s.count=count;s.queue=*queue;
    for(i=0;i<count;i++)if(!TcDisc_Capture(&bindings[i],&s.shot[i]))return 0;
    if(!TcDiscSet_Validate(&s))return 0;
    *out=s;return 1;
}
int TcDiscSet_Encode(const TcDiscSet *s,unsigned char *out,size_t capacity,size_t *written) {
    size_t bytes,queueBytes;unsigned i;
    if(!out || !written || !TcDiscSet_Validate(s))return 0;
    bytes=32+TC_DQ_PACKET_MAX+s->count*TC_DISC_PACKET_BYTES;if(capacity<bytes)return 0;
    memcpy(out,magic,8);put32(out+8,(uint32_t)bytes);put32(out+12,s->count);
    put32(out+16,TC_DQ_PACKET_MAX);put32(out+20,0);put32(out+24,0);put32(out+28,0);
    if(!TcDiscQueue_Encode(&s->queue,out+32,TC_DQ_PACKET_MAX,&queueBytes) || queueBytes!=TC_DQ_PACKET_MAX)return 0;
    for(i=0;i<s->count;i++)if(!TcDisc_Encode(&s->shot[i],out+32+queueBytes+i*TC_DISC_PACKET_BYTES,TC_DISC_PACKET_BYTES))return 0;
    *written=bytes;return 1;
}
int TcDiscSet_Decode(const unsigned char *data,size_t bytes,TcDiscSet *out) {
    TcDiscSet s;unsigned i;
    if(!data || !out || bytes<32 || bytes>TC_DS_PACKET_MAX || memcmp(data,magic,8) || get32(data+8)!=bytes ||
       get32(data+16)!=TC_DQ_PACKET_MAX || get32(data+20) || get32(data+24) || get32(data+28))return 0;
    memset(&s,0,sizeof(s));s.count=get32(data+12);
    if(s.count>TC_DQ_CAPACITY || bytes!=32+TC_DQ_PACKET_MAX+s.count*TC_DISC_PACKET_BYTES ||
       !TcDiscQueue_Decode(data+32,TC_DQ_PACKET_MAX,&s.queue))return 0;
    for(i=0;i<s.count;i++)if(!TcDisc_Decode(data+32+TC_DQ_PACKET_MAX+i*TC_DISC_PACKET_BYTES,TC_DISC_PACKET_BYTES,&s.shot[i]))return 0;
    if(!TcDiscSet_Validate(&s))return 0;
    *out=s;return 1;
}
static int overlap(const void *a,size_t an,const void *b,size_t bn) {
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x<=y?y-x<an:x-y<bn;
}
int TcDiscSet_ApplyShots(const TcDiscSet *s,const TcDiscBinding *bindings,unsigned count) {
    unsigned i,j;TcDisc current;
    if((!bindings && count) || !TcDiscSet_Validate(s) || count!=s->count)return 0;
    for(i=0;i<count;i++) {
        const TcDiscBinding *b=&bindings[i];const TcDisc *shot=&s->shot[i];
        if(!TcDisc_Capture(b,&current) || shot->actor!=b->actor || shot->kind!=b->kind || shot->resource!=b->resource ||
           overlap(b->task,TC_DISC_TASK_BYTES,b->work,TC_DISC_WORK_BYTES))return 0;
        for(j=0;j<i;j++) {
            const TcDiscBinding *other=&bindings[j];
            if(overlap(b->task,TC_DISC_TASK_BYTES,other->task,TC_DISC_TASK_BYTES) ||
               overlap(b->task,TC_DISC_TASK_BYTES,other->work,TC_DISC_WORK_BYTES) ||
               overlap(b->work,TC_DISC_WORK_BYTES,other->task,TC_DISC_TASK_BYTES) ||
               overlap(b->work,TC_DISC_WORK_BYTES,other->work,TC_DISC_WORK_BYTES))return 0;
        }
    }
    /* The validated, disjoint bindings cannot invalidate one another. */
    for(i=0;i<count;i++)if(!TcDisc_Apply(&s->shot[i],&bindings[i]))return 0;
    return 1;
}
