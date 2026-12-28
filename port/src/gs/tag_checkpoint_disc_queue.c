#include "../../include/tag_checkpoint_disc_queue.h"
#include <string.h>
static const unsigned char magic[8]={'T','C','D','Q','0','0','0','1'};
static uint32_t get32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put32(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(8*i));}
int TcDiscQueue_Validate(const TcDiscQueue *s) {
    unsigned owner,n,used=0,walked=0;unsigned char seen[TC_DQ_CAPACITY]={0},tasks[TC_DQ_CAPACITY]={0};
    if(!s || !s->owners || s->owners>TC_DQ_OWNERS || !s->capacity || s->capacity>TC_DQ_CAPACITY ||
       s->tasks>TC_DQ_CAPACITY || s->cursor>=s->capacity)return 0;
    for(n=0;n<s->capacity;n++) {
        const TcDiscQueueNode *p=&s->node[n];
        if(!p->flags) {if(p->task!=TC_DQ_NONE || p->next!=TC_DQ_NONE)return 0;continue;}
        if(!(p->flags&1) || (p->flags&~0x31u) || p->task>=s->tasks || tasks[p->task] ||
           (p->next!=TC_DQ_NONE && p->next>=s->capacity))return 0;
        tasks[p->task]=1;used++;
    }
    for(owner=0;owner<s->owners;owner++) {
        uint32_t at=s->head[owner],last=TC_DQ_NONE;
        if((at==TC_DQ_NONE)!=(s->tail[owner]==TC_DQ_NONE))return 0;
        while(at!=TC_DQ_NONE) {
            if(at>=s->capacity || seen[at] || !s->node[at].flags)return 0;
            seen[at]=1;walked++;last=at;at=s->node[at].next;
        }
        if(last!=s->tail[owner])return 0;
    }
    return used==walked;
}
int TcDiscQueue_Encode(const TcDiscQueue *s,unsigned char *out,size_t capacity,size_t *written) {
    unsigned i;size_t bytes,at=32;
    if(!out || !written || !TcDiscQueue_Validate(s))return 0;
    bytes=32+s->owners*8u+s->capacity*12u;if(bytes>capacity)return 0;
    memcpy(out,magic,8);put32(out+8,(uint32_t)bytes);put32(out+12,0);
    put32(out+16,s->owners);put32(out+20,s->capacity);put32(out+24,s->tasks);put32(out+28,s->cursor);
    for(i=0;i<s->owners;i++){put32(out+at,s->head[i]);put32(out+at+4,s->tail[i]);at+=8;}
    for(i=0;i<s->capacity;i++){put32(out+at,s->node[i].flags);put32(out+at+4,s->node[i].task);put32(out+at+8,s->node[i].next);at+=12;}
    *written=bytes;return 1;
}
int TcDiscQueue_Decode(const unsigned char *data,size_t bytes,TcDiscQueue *out) {
    TcDiscQueue s;unsigned i;size_t at=32;
    if(!data || !out || bytes<32 || bytes>TC_DQ_PACKET_MAX || memcmp(data,magic,8) || get32(data+8)!=bytes || get32(data+12))return 0;
    memset(&s,0,sizeof(s));s.owners=get32(data+16);s.capacity=get32(data+20);s.tasks=get32(data+24);s.cursor=get32(data+28);
    if(!s.owners || s.owners>TC_DQ_OWNERS || !s.capacity || s.capacity>TC_DQ_CAPACITY ||
       s.tasks>TC_DQ_CAPACITY || bytes!=32+s.owners*8u+s.capacity*12u)return 0;
    for(i=0;i<s.owners;i++){s.head[i]=get32(data+at);s.tail[i]=get32(data+at+4);at+=8;}
    for(i=0;i<s.capacity;i++){s.node[i].flags=get32(data+at);s.node[i].task=get32(data+at+4);s.node[i].next=get32(data+at+8);at+=12;}
    if(!TcDiscQueue_Validate(&s))return 0;
    *out=s;return 1;
}
