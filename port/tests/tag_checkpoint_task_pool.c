#include "battle/tag_checkpoint_task_pool_native.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void *D_002C3B38[6];
static BtlTaskList left,right;
static BtlTask a[150],b[150],*am[150],*bm[150];
static unsigned char aw[150][0x4c0],bw[150][0x4c0];
static TcTaskPool saved,decoded,before,bad,again;
static unsigned char packet[TC_TP_PACKET_MAX];
static void init(BtlTaskList *list,BtlTask *tasks,unsigned char work[150][0x4c0],BtlTask **map,int permute) {
    unsigned i;memset(list,0,sizeof(*list));memset(tasks,0,150*sizeof(*tasks));list->tasks=tasks;list->work=work;
    for(i=0;i<150;i++){tasks[i].index=i;tasks[i].list=list;tasks[i].work=work[i];tasks[i].cls=(BtlTaskCls *)D_002C3B38;map[i]=&tasks[permute?(i*7)%150:i];}
    list->head=map[0];list->tail=map[3];list->free=map[4];
    for(i=0;i<4;i++){map[i]->prev=i?map[i-1]:NULL;map[i]->next=i<3?map[i+1]:NULL;}
    for(i=4;i<150;i++)map[i]->nextFree=i<149?map[i+1]:NULL;
}
int main(void) {
    unsigned i;size_t bytes;BtlTaskList oldList;BtlTask oldTasks[150];
    init(&left,a,aw,am,0);init(&right,b,bw,bm,1);
    assert(TagCheckpointTaskPool_Capture(&left,am,150,&saved));assert(TcTaskPool_Encode(&saved,packet,sizeof(packet),&bytes));
    assert(TcTaskPool_Decode(packet,bytes,&decoded));assert(!memcmp(&saved,&decoded,sizeof(saved)));before=decoded;
    for(i=0;i<bytes;i++){assert(!TcTaskPool_Decode(packet,i,&decoded));assert(!memcmp(&before,&decoded,sizeof(before)));}
    /* Change both current orders while preserving the active membership. */
    right.head=bm[3];right.tail=bm[0];
    for(i=0;i<4;i++){bm[i]->prev=i<3?bm[i+1]:NULL;bm[i]->next=i?bm[i-1]:NULL;}
    right.free=bm[149];for(i=4;i<150;i++)bm[i]->nextFree=i>4?bm[i-1]:NULL;
    oldList=right;memcpy(oldTasks,b,sizeof(b));bad=saved;bad.order[149]=bad.order[148];
    assert(!TagCheckpointTaskPool_Apply(&bad,&right,bm,150));assert(!memcmp(&right,&oldList,sizeof(right)) && !memcmp(b,oldTasks,sizeof(b)));
    bad=saved;bad.order[0]=4;bad.order[4]=0;assert(!TagCheckpointTaskPool_Apply(&bad,&right,bm,150));
    assert(!memcmp(&right,&oldList,sizeof(right)) && !memcmp(b,oldTasks,sizeof(b)));
    bm[1]->child=(BtlTaskList *)1;assert(!TagCheckpointTaskPool_CanApply(&saved,&right,bm,150));bm[1]->child=NULL;
    assert(TagCheckpointTaskPool_CanApply(&saved,&right,bm,150));assert(!memcmp(&right,&oldList,sizeof(right)) && !memcmp(b,oldTasks,sizeof(b)));
    assert(TagCheckpointTaskPool_Apply(&saved,&right,bm,150));assert(TagCheckpointTaskPool_Capture(&right,bm,150,&again));assert(!memcmp(&saved,&again,sizeof(saved)));
    assert(right.free==bm[4]);
    for(i=0;i<150;i++)assert(b[i].index==i && b[i].work==bw[i] && b[i].list==&right);
    /* Empty/full partitions are valid topology, with no fabricated tasks. */
    bad=saved;bad.active=0;assert(TcTaskPool_Encode(&bad,packet,sizeof(packet),&bytes));assert(TcTaskPool_Decode(packet,bytes,&decoded));
    bad.active=150;assert(TcTaskPool_Encode(&bad,packet,sizeof(packet),&bytes));assert(TcTaskPool_Decode(packet,bytes,&decoded));
    bm[149]->nextFree=bm[149]; /* currently the last free node: reject a cycle */
    assert(!TagCheckpointTaskPool_Capture(&right,bm,150,&again));
    init(&right,b,bw,bm,1);right.head=right.tail=NULL;right.free=bm[0];
    for(i=0;i<150;i++)bm[i]->nextFree=i<149?bm[i+1]:NULL;
    assert(TagCheckpointTaskPool_Capture(&right,bm,150,&again) && !again.active);
    bad=again;for(i=0;i<150;i++)bad.order[i]=149-i;
    assert(TagCheckpointTaskPool_Apply(&bad,&right,bm,150));assert(!right.head && !right.tail && right.free==bm[149]);
    right.head=bm[0];right.tail=bm[149];right.free=NULL;
    for(i=0;i<150;i++){bm[i]->prev=i?bm[i-1]:NULL;bm[i]->next=i<149?bm[i+1]:NULL;bm[i]->nextFree=NULL;}
    assert(TagCheckpointTaskPool_Capture(&right,bm,150,&again) && again.active==150);
    bad=again;for(i=0;i<150;i++)bad.order[i]=149-i;
    assert(TagCheckpointTaskPool_Apply(&bad,&right,bm,150));assert(!right.free && right.head==bm[149] && right.tail==bm[0]);
    puts("PASS flat disc-pool topology: active/free order rebound across physical slots; next free ID preserved; local work/index/class bindings retained; duplicate, wrong membership, child and cycle inputs rejected before writes");return 0;
}
