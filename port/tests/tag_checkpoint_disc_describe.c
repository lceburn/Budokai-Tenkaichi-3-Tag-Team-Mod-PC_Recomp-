#include "battle/tag_checkpoint_disc_describe.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void *D_002C3B38[6];
static BtlTask tasks[150],savedTasks[150],*mapping[150],*active[150];
static EftDisc work[150],savedWork[150];
static BtlTaskList list,savedList;static EftDiscMgr mgr,savedMgr;
static TcDiscQueue queue;static TcTaskPool pool;static unsigned count;
static void init(unsigned n){
 unsigned i,slot,last[15];memset(&mgr,0,sizeof(mgr));memset(&list,0,sizeof(list));memset(tasks,0,sizeof(tasks));memset(work,0,sizeof(work));
 mgr.list=&list;mgr.cursor=147;list.tasks=tasks;list.work=work;
 for(i=0;i<15;i++)last[i]=150;
 for(i=0;i<150;i++){tasks[i].index=i;tasks[i].list=&list;tasks[i].work=work+i;tasks[i].cls=(BtlTaskCls *)D_002C3B38;mapping[i]=tasks+(i*7)%150;}
 list.head=n?mapping[0]:0;list.tail=n?mapping[n-1]:0;list.free=n<150?mapping[n]:0;
 for(i=0;i<n;i++){
  unsigned owner=i%15;slot=(i*7)%150;
  mapping[i]->prev=i?mapping[i-1]:0;mapping[i]->next=i+1<n?mapping[i+1]:0;work[slot].arg.objId=owner;
  mgr.node[i].flags=1;mgr.node[i].task=(EftPTask *)mapping[i];
  if(last[owner]==150)mgr.head[owner]=mgr.node+i;else mgr.node[last[owner]].next=mgr.node+i;
  mgr.tail[owner]=mgr.node+i;last[owner]=i;
 }
 for(i=n;i<150;i++)mapping[i]->nextFree=i+1<150?mapping[i+1]:0;
}
static void snapshot(void){savedList=list;savedMgr=mgr;memcpy(savedTasks,tasks,sizeof(tasks));memcpy(savedWork,work,sizeof(work));}
static void unchanged(void){assert(!memcmp(&list,&savedList,sizeof(list)) && !memcmp(&mgr,&savedMgr,sizeof(mgr)));assert(!memcmp(tasks,savedTasks,sizeof(tasks)) && !memcmp(work,savedWork,sizeof(work)));}
static void reject(void){BtlTask *before[150];TcDiscQueue q;TcTaskPool p;unsigned n;
 memset(active,0x5a,sizeof(active));memset(&queue,0xa5,sizeof(queue));memset(&pool,0x96,sizeof(pool));count=777;
 memcpy(before,active,sizeof(before));q=queue;p=pool;n=count;snapshot();
 assert(!TagCheckpointDiscs_Describe(&mgr,0,active,&count,&queue,&pool));
 assert(!memcmp(active,before,sizeof(before)) && !memcmp(&q,&queue,sizeof(q)) && !memcmp(&p,&pool,sizeof(p)) && count==n);unchanged();
}
int main(void){unsigned i,n,k;BtlTask *oldActive[150];TcDiscQueue oldQueue;
 assert(sizeof(BtlTask)==0x40 && sizeof(EftPTask)==0x40 && sizeof(EftDisc)==0x4c0);
 for(k=0;k<3;k++){
  n=k==0?0:k==1?3:150;init(n);snapshot();
  assert(TagCheckpointDiscs_Describe(&mgr,0,active,&count,&queue,&pool));assert(count==n && pool.active==n && queue.tasks==n && queue.cursor==147);
  for(i=0;i<150;i++){assert(pool.order[i]==(i*7)%150);assert(active[i]==(i<n?mapping[i]:0));if(i<n)assert(queue.node[i].task==i);}
  /* A sparse live chain (0,7,14) must address shots (0,1,2).
     A full permuted chain must not apply the permutation twice. */
  {TcTaskPool indexed=pool,bad,again;unsigned j;
   assert(TcTaskPool_IndexByTraversal(&indexed));
   for(i=0;i<n;i++)assert(indexed.order[i]==queue.node[i].task);
   for(i=n;i<150;i++){
    unsigned rank=n;
    for(j=n;j<150;j++)if(pool.order[j]<pool.order[i])rank++;
    assert(indexed.order[i]==rank);
   }
   again=indexed;assert(TcTaskPool_IndexByTraversal(&again) && !memcmp(&again,&indexed,sizeof(again)));
   bad=pool;bad.order[149]=bad.order[0];again=bad;
   assert(!TcTaskPool_IndexByTraversal(&bad) && !memcmp(&again,&bad,sizeof(bad)));
  }
  unchanged();memcpy(oldActive,active,sizeof(active));oldQueue=queue;
  assert(TagCheckpointDiscs_Describe(&mgr,mapping,active,&count,&queue,&pool));
  for(i=0;i<150;i++)assert(pool.order[i]==i);
  assert(!memcmp(oldActive,active,sizeof(active)) && !memcmp(&queue,&oldQueue,sizeof(queue)));unchanged();
 }
 init(3);tasks[7].prev=0;reject();init(3);tasks[14].next=tasks;reject();init(3);list.free=list.head;reject();
 init(3);tasks[7].index=149;reject();init(3);tasks[7].work=0;reject();init(3);tasks[7].child=&list;reject();
 init(3);tasks[7].cls=0;reject();init(3);mgr.node[1].task=(EftPTask *)(tasks+149);reject();
 init(3);mgr.node[1].next=mgr.node+1;reject();init(3);work[7].arg.objId=2;reject();
 init(3);mgr.cursor=150;reject();init(3);list.tail=0;reject();
 init(3);mapping[149]=mapping[148];snapshot();count=777;
 assert(!TagCheckpointDiscs_Describe(&mgr,mapping,active,&count,&queue,&pool) && count==777);unchanged();
 assert(!TagCheckpointDiscs_Describe(0,0,active,&count,&queue,&pool));
 puts("PASS production projectile collector: empty/mixed/full pool, physical/logical order, held queues, unchanged native state and atomic malformed-state rejection");return 0;
}
