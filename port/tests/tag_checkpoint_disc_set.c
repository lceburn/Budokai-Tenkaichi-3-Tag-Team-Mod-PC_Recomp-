#include "../include/tag_checkpoint_disc_set.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static TcDiscSet saved,decoded,before,bad;
static unsigned char packet[TC_DS_PACKET_MAX],again[TC_DS_PACKET_MAX];
static unsigned char tasks[TC_DQ_CAPACITY][TC_DISC_TASK_BYTES],works[TC_DQ_CAPACITY][TC_DISC_WORK_BYTES];
static unsigned char oldTasks[sizeof(tasks)],oldWorks[sizeof(works)];
static TcDiscBinding bindings[TC_DQ_CAPACITY];
static void init(unsigned count) {
    unsigned i,o;memset(&saved,0,sizeof(saved));saved.count=count;
    saved.queue.owners=TC_DQ_OWNERS;saved.queue.capacity=TC_DQ_CAPACITY;saved.queue.tasks=count;
    for(o=0;o<TC_DQ_OWNERS;o++)saved.queue.head[o]=saved.queue.tail[o]=TC_DQ_NONE;
    for(i=0;i<TC_DQ_CAPACITY;i++){saved.queue.node[i].task=saved.queue.node[i].next=TC_DQ_NONE;}
    memset(tasks,0,sizeof(tasks));memset(works,0,sizeof(works));
    for(i=0;i<count;i++) {
        unsigned slot=count-1-i;TcDisc *s=&saved.shot[i];TcDiscQueueNode *n=&saved.queue.node[i];
        o=i%TC_DQ_OWNERS;s->actor=o;s->kind=i==1?1:0;s->resource=0x239;
        s->arg[17]=(o<<16)|(s->kind<<24);s->dynamic[31]=1|8;
        n->task=i;n->flags=1|(s->kind==1?0x10:0);n->next=TC_DQ_NONE;
        if(saved.queue.tail[o]!=TC_DQ_NONE)saved.queue.node[saved.queue.tail[o]].next=i;
        else saved.queue.head[o]=i;
        saved.queue.tail[o]=i;
        works[slot][0x86]=(unsigned char)o;works[slot][0x87]=(unsigned char)s->kind;
        works[slot][0xe0]=0x5a;tasks[slot][2]=(unsigned char)slot;
        bindings[i]=(TcDiscBinding){o,s->kind,0x239,tasks[slot],works[slot],TC_DISC_TASK_BYTES,TC_DISC_WORK_BYTES};
    }
}
int main(void) {
    size_t bytes,n,second;unsigned i;TcDisc current;
    init(4);assert(TcDiscSet_Validate(&saved));assert(TcDiscSet_Encode(&saved,packet,sizeof(packet),&bytes));
    assert(TcDiscSet_Decode(packet,bytes,&decoded));assert(!memcmp(&saved,&decoded,sizeof(saved)));
    before=decoded;
    for(n=0;n<bytes;n++){assert(!TcDiscSet_Decode(packet,n,&decoded));assert(!memcmp(&decoded,&before,sizeof(decoded)));}
    packet[bytes]=0;assert(!TcDiscSet_Decode(packet,bytes+1,&decoded));
    memcpy(oldTasks,tasks,sizeof(tasks));memcpy(oldWorks,works,sizeof(works));
    bindings[3].resource++;assert(!TcDiscSet_ApplyShots(&saved,bindings,4));bindings[3].resource--;
    assert(!memcmp(oldTasks,tasks,sizeof(tasks)) && !memcmp(oldWorks,works,sizeof(works)));
    {TcDiscBinding b=bindings[3];bindings[3]=bindings[0];assert(!TcDiscSet_ApplyShots(&saved,bindings,4));bindings[3]=b;}
    assert(!memcmp(oldTasks,tasks,sizeof(tasks)) && !memcmp(oldWorks,works,sizeof(works)));
    bad=saved;bad.shot[3].dynamic[0]=0x7fc00000;assert(!TcDiscSet_ApplyShots(&bad,bindings,4));
    assert(!memcmp(oldTasks,tasks,sizeof(tasks)) && !memcmp(oldWorks,works,sizeof(works)));
    bad=saved;bad.shot[3].actor=2;bad.shot[3].arg[17]=2u<<16;assert(!TcDiscSet_Validate(&bad));
    bad=saved;bad.queue.node[1].flags=1;assert(!TcDiscSet_Validate(&bad));
    bad=saved;bad.queue.node[0].flags|=0x20;assert(!TcDiscSet_Validate(&bad));
    assert(TcDiscSet_ApplyShots(&saved,bindings,4));
    for(i=0;i<4;i++) {
        assert(TcDisc_Capture(&bindings[i],&current));assert(!memcmp(&current,&saved.shot[i],sizeof(current)));
        assert(bindings[i].work[0xe0]==0x5a && bindings[i].task[2]==3-i);
    }
    /* Late packet corruption must not replace an already decoded set. */
    packet[bytes-8]=0xff;packet[bytes-7]=0xff;packet[bytes-6]=0xff;packet[bytes-5]=0x7f;
    assert(!TcDiscSet_Decode(packet,bytes,&decoded));assert(!memcmp(&decoded,&before,sizeof(decoded)));
    /* Kind 3 is an ordinary node-thrown shot, but cannot occupy a held queue. */
    bad=saved;bad.shot[3].kind=3;bad.shot[3].arg[17]=(3u<<24)|(3u<<16);bad.shot[3].dynamic[31]=1|0x20;
    assert(!TcDiscSet_Validate(&bad));
    bad.queue.head[3]=bad.queue.tail[3]=TC_DQ_NONE;
    bad.queue.node[3]=(TcDiscQueueNode){0,TC_DQ_NONE,TC_DQ_NONE};
    assert(TcDiscSet_Validate(&bad));bindings[3].kind=3;bindings[3].work[0x87]=3;
    assert(TcDiscSet_ApplyShots(&bad,bindings,4));
    init(0);assert(TcDiscSet_Validate(&saved));assert(TcDiscSet_Encode(&saved,packet,sizeof(packet),&bytes));assert(bytes==32+TC_DQ_PACKET_MAX);
    assert(TcDiscSet_Decode(packet,bytes,&decoded) && !decoded.count);assert(TcDiscSet_ApplyShots(&decoded,NULL,0));
    assert(TcDiscSet_Capture(NULL,0,&decoded.queue,&before));assert(!memcmp(&decoded,&before,sizeof(before)));
    bad=saved;bad.queue.node[0]=(TcDiscQueueNode){1,0,TC_DQ_NONE};bad.queue.head[0]=bad.queue.tail[0]=0;assert(!TcDiscSet_Validate(&bad));
    init(TC_DQ_CAPACITY);assert(TcDiscSet_Encode(&saved,packet,sizeof(packet),&bytes));assert(bytes==TC_DS_PACKET_MAX);
    assert(TcDiscSet_Decode(packet,bytes,&decoded));assert(TcDiscSet_ApplyShots(&decoded,bindings,TC_DQ_CAPACITY));
    assert(TcDiscSet_Capture(bindings,TC_DQ_CAPACITY,&decoded.queue,&before));
    assert(TcDiscSet_Encode(&before,again,sizeof(again),&second));assert(bytes==second && !memcmp(packet,again,bytes));
    puts("PASS combined ordinary-shot section: queue/owner/kind consistency, reversed local bindings, full 150-shot codec capacity, truncation and atomic shot preflight; native task construction/queue application not tested here");
    return 0;
}
