#ifdef PORT
#include "battle/tag_checkpoint_task_pool_native.h"
#include <string.h>
extern void *D_002C3B38[];
static int ids(BtlTaskList *list,BtlTask *const *map,unsigned count) {
    unsigned i,j,slot;unsigned char seen[TC_TP_CAPACITY]={0};
    if(!list || !map || count!=TC_TP_CAPACITY || !list->tasks || !list->work)return 0;
    for(i=0;i<count;i++) {
        for(slot=0;slot<count;slot++)if(map[i]==&list->tasks[slot])break;
        if(slot==count || seen[slot])return 0;
        seen[slot]=1;
        if(map[i]->index!=slot || map[i]->list!=list || map[i]->child ||
           map[i]->work!=(unsigned char *)list->work+slot*0x4c0)return 0;
        for(j=0;j<i;j++)if(map[j]==map[i])return 0;
    }
    return 1;
}
static int id(BtlTask *const *map,unsigned count,BtlTask *task) {
    unsigned i;for(i=0;i<count;i++)if(map[i]==task)return (int)i;return -1;
}
int TagCheckpointTaskPool_Capture(BtlTaskList *list,BtlTask *const *map,unsigned count,TcTaskPool *out) {
    TcTaskPool s;BtlTask *task,*prev=NULL;unsigned char seen[TC_TP_CAPACITY]={0};unsigned n=0;int at;
    if(!out || !ids(list,map,count))return 0;
    memset(&s,0,sizeof(s));s.count=count;
    for(task=list->head;task;prev=task,task=task->next) {
        at=id(map,count,task);if(at<0 || n>=count || seen[at] || task->prev!=prev || task->nextFree ||
           (void *)task->cls!=(void *)D_002C3B38)return 0;
        seen[at]=1;s.order[n++]=(unsigned)at;
    }
    if(prev!=list->tail)return 0;
    s.active=n;
    for(task=list->free;task;task=task->nextFree) {
        at=id(map,count,task);if(at<0 || n>=count || seen[at])return 0;
        seen[at]=1;s.order[n++]=(unsigned)at;
    }
    if(n!=count)return 0;
    *out=s;return 1;
}
int TagCheckpointTaskPool_CanApply(const TcTaskPool *s,BtlTaskList *list,BtlTask *const *map,unsigned count) {
    TcTaskPool current;unsigned i;unsigned char want[TC_TP_CAPACITY]={0},have[TC_TP_CAPACITY]={0};
    if(!s || s->count!=count || s->active>count || !TagCheckpointTaskPool_Capture(list,map,count,&current) || current.active!=s->active)return 0;
    for(i=0;i<count;i++){if(s->order[i]>=count || want[s->order[i]])return 0;want[s->order[i]]=1;}
    memset(want,0,sizeof(want));
    for(i=0;i<s->active;i++){want[s->order[i]]=1;have[current.order[i]]=1;}
    return !memcmp(want,have,sizeof(want));
}
int TagCheckpointTaskPool_Apply(const TcTaskPool *s,BtlTaskList *list,BtlTask *const *map,unsigned count) {
    unsigned i;BtlTask *task;
    if(!TagCheckpointTaskPool_CanApply(s,list,map,count))return 0;
    for(i=0;i<s->active;i++) {
        task=map[s->order[i]];task->prev=i?map[s->order[i-1]]:NULL;
        task->next=i+1<s->active?map[s->order[i+1]]:NULL;task->nextFree=NULL;
    }
    for(i=s->active;i<count;i++)map[s->order[i]]->nextFree=i+1<count?map[s->order[i+1]]:NULL;
    list->head=s->active?map[s->order[0]]:NULL;list->tail=s->active?map[s->order[s->active-1]]:NULL;
    list->free=s->active<count?map[s->order[s->active]]:NULL;return 1;
}
#endif
