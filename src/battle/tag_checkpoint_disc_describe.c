#ifdef PORT
#include "battle/tag_checkpoint_disc_describe.h"
#include <string.h>
int TagCheckpointDiscs_Describe(EftDiscMgr *manager,BtlTask *const *logicalMap,
 BtlTask **active,unsigned *count,TcDiscQueue *queue,TcTaskPool *pool){
 BtlTaskList *list;BtlTask *physical[TC_TP_CAPACITY],*staged[TC_TP_CAPACITY];
 TcTaskPool p;TcDiscQueue q;unsigned i;
 if(!manager || !active || !count || !queue || !pool ||
    !(list=manager->list) || !list->tasks)return 0;
 if(!logicalMap){for(i=0;i<TC_TP_CAPACITY;i++)physical[i]=list->tasks+i;logicalMap=physical;}
 /* Validate both active and free chains before following any active pointer. */
 if(!TagCheckpointTaskPool_Capture(list,logicalMap,TC_TP_CAPACITY,&p))return 0;
 memset(staged,0,sizeof(staged));
 for(i=0;i<p.active;i++)staged[i]=logicalMap[p.order[i]];
 if(!TagCheckpointDiscQueue_Capture(manager,(EftPTask *const *)staged,p.active,&q))return 0;
 memcpy(active,staged,sizeof(staged));*queue=q;*pool=p;*count=p.active;return 1;
}
#endif
