#include "../../include/tag_checkpoint_task_pool.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','T','P','0','0','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
int TcTaskPool_Validate(const TcTaskPool *s) {
    unsigned i;unsigned char seen[TC_TP_CAPACITY]={0};
    if(!s || !s->count || s->count>TC_TP_CAPACITY || s->active>s->count)return 0;
    for(i=0;i<s->count;i++){if(s->order[i]>=s->count || seen[s->order[i]])return 0;seen[s->order[i]]=1;}
    return 1;
}
/* The shot array and held queues use traversal indices. Rebase the pool
   to that same namespace, ranking unused IDs in their original ID order
   so the free chain retains its allocation order. Only use on a copy. */
int TcTaskPool_IndexByTraversal(TcTaskPool *s) {
    unsigned id[TC_TP_CAPACITY]={0},i,next;
    if(!TcTaskPool_Validate(s))return 0;
    for(i=0;i<s->active;i++)id[s->order[i]]=i+1;
    next=s->active;
    for(i=0;i<s->count;i++)if(!id[i])id[i]=++next;
    for(i=0;i<s->count;i++)s->order[i]=id[s->order[i]]-1;
    return 1;
}
int TcTaskPool_Encode(const TcTaskPool *s,unsigned char *out,size_t capacity,size_t *written) {
    unsigned i;size_t bytes;
    if(!out || !written || !TcTaskPool_Validate(s))return 0;
    bytes=32+4*s->count;if(capacity<bytes)return 0;
    memcpy(out,magic,8);put32(out+8,(uint32_t)bytes);put32(out+12,s->count);put32(out+16,s->active);
    put32(out+20,0);put32(out+24,0);put32(out+28,0);
    for(i=0;i<s->count;i++)put32(out+32+i*4,s->order[i]);
    *written=bytes;return 1;
}
int TcTaskPool_Decode(const unsigned char *data,size_t bytes,TcTaskPool *out) {
    TcTaskPool s;unsigned i;
    if(!data || !out || bytes<32 || bytes>TC_TP_PACKET_MAX || memcmp(data,magic,8) || get32(data+8)!=bytes ||
       get32(data+20) || get32(data+24) || get32(data+28))return 0;
    memset(&s,0,sizeof(s));s.count=get32(data+12);s.active=get32(data+16);
    if(!s.count || s.count>TC_TP_CAPACITY || bytes!=32+4*s.count)return 0;
    for(i=0;i<s.count;i++)s.order[i]=get32(data+32+i*4);
    if(!TcTaskPool_Validate(&s))return 0;
    *out=s;return 1;
}
