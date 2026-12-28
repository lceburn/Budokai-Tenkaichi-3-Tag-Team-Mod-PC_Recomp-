/* Native pointer adapter; all transport data consists of integer indices. */
#ifdef PORT
#include "battle/tag_checkpoint_disc_queue_native.h"
#include <string.h>
typedef char QueueOwnerCapacityMatches[(TC_DQ_OWNERS==EFT_DISC_OWNERS)?1:-1];
typedef char QueueNodeCapacityMatches[(TC_DQ_CAPACITY==EFT_DISC_CAPACITY)?1:-1];
static int nodeId(EftDiscMgr *m,EftDiscNode *p,uint32_t *out) {
    unsigned i;if(!p){*out=TC_DQ_NONE;return 1;}
    for(i=0;i<TC_DQ_CAPACITY;i++)if(p==&m->node[i]){*out=i;return 1;}
    return 0;
}
static int taskId(EftPTask *const *tasks,unsigned count,EftPTask *p,uint32_t *out) {
    unsigned i;if(!p){*out=TC_DQ_NONE;return 1;}
    for(i=0;i<count;i++)if(tasks[i]==p){*out=i;return 1;}
    return 0;
}
/* No codec calls here: native game and host codec have different call ABIs.
   Validate the complete graph locally before applying any native link. */
static int graph(const TcDiscQueue *s,EftPTask *const *tasks,unsigned count) {
    unsigned i,o,seenCount=0,used=0;unsigned char seen[TC_DQ_CAPACITY]={0},taskSeen[TC_DQ_CAPACITY]={0};
    if(!s || (!tasks && count) || count>TC_DQ_CAPACITY || s->owners!=TC_DQ_OWNERS ||
       s->capacity!=TC_DQ_CAPACITY || s->tasks!=count || s->cursor>=TC_DQ_CAPACITY)return 0;
    for(i=0;i<s->capacity;i++) {
        const TcDiscQueueNode *n=&s->node[i];
        if(!n->flags){if(n->task!=TC_DQ_NONE || n->next!=TC_DQ_NONE)return 0;continue;}
        if(!(n->flags&1) || (n->flags&~0x31u) || n->task>=count || taskSeen[n->task] || !tasks[n->task] ||
           !tasks[n->task]->work || (n->next!=TC_DQ_NONE && n->next>=s->capacity))return 0;
        /* Two IDs must not alias a single prepared local task. */
        {unsigned j;for(j=0;j<i;j++)if(s->node[j].flags && tasks[s->node[j].task]==tasks[n->task])return 0;}
        taskSeen[n->task]=1;used++;
    }
    for(o=0;o<s->owners;o++) {
        uint32_t at=s->head[o],last=TC_DQ_NONE;
        if((at==TC_DQ_NONE)!=(s->tail[o]==TC_DQ_NONE))return 0;
        while(at!=TC_DQ_NONE) {
            const TcDiscQueueNode *n;EftDisc *w;
            if(at>=s->capacity || seen[at])return 0;
            n=&s->node[at];if(!n->flags)return 0;
            w=tasks[n->task]->work;if(w->arg.objId!=o)return 0;
            seen[at]=1;seenCount++;last=at;at=n->next;
        }
        if(last!=s->tail[o])return 0;
    }
    return seenCount==used;
}
int TagCheckpointDiscQueue_Capture(EftDiscMgr *m,EftPTask *const *tasks,unsigned count,TcDiscQueue *out) {
    TcDiscQueue s;unsigned i;
    if(!m || (!tasks && count) || !out || count>TC_DQ_CAPACITY)return 0;
    memset(&s,0,sizeof(s));s.owners=TC_DQ_OWNERS;s.capacity=TC_DQ_CAPACITY;s.tasks=count;s.cursor=m->cursor;
    for(i=0;i<s.owners;i++)if(!nodeId(m,m->head[i],&s.head[i]) || !nodeId(m,m->tail[i],&s.tail[i]))return 0;
    for(i=0;i<s.capacity;i++) {
        s.node[i].flags=m->node[i].flags;
        if(!taskId(tasks,count,m->node[i].task,&s.node[i].task) || !nodeId(m,m->node[i].next,&s.node[i].next))return 0;
    }
    if(!graph(&s,tasks,count))return 0;
    *out=s;return 1;
}
int TagCheckpointDiscQueue_CanApply(const TcDiscQueue *s,EftDiscMgr *m,EftPTask *const *tasks,unsigned count) {
    return m && graph(s,tasks,count);
}
int TagCheckpointDiscQueue_Apply(const TcDiscQueue *s,EftDiscMgr *m,EftPTask *const *tasks,unsigned count) {
    unsigned i;
    if(!m || !graph(s,tasks,count))return 0;
    for(i=0;i<s->owners;i++) {
        m->head[i]=s->head[i]==TC_DQ_NONE?NULL:&m->node[s->head[i]];
        m->tail[i]=s->tail[i]==TC_DQ_NONE?NULL:&m->node[s->tail[i]];
    }
    for(i=0;i<s->capacity;i++) {
        m->node[i].flags=s->node[i].flags;
        m->node[i].task=s->node[i].task==TC_DQ_NONE?NULL:tasks[s->node[i].task];
        m->node[i].next=s->node[i].next==TC_DQ_NONE?NULL:&m->node[s->node[i].next];
    }
    m->cursor=(u8)s->cursor;return 1;
}
#endif
