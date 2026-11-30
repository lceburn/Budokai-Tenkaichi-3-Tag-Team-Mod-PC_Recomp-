/* Real ribbon allocation plus real task-list operations at the shared limit. */
#define PORT 1
#include "battle/eft_ab.h"
#include "battle/eft_ae.h"
#include "battle/effect_diag.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
BtlTaskList *BtlTaskList_Create(BtlTask *,unsigned,unsigned);
BtlTask *BtlTaskList_AddTail(BtlTaskList *,BtlTaskCls *,void *);
void BtlTask_Kill(BtlTask *);
void EftRibbonMgr_Init(void *);
static int full_nodes_allocated;
int BtlPool_GetCurrent(void){return 0;}
void *BtlPool_Alloc(int pool,int bytes){(void)pool;void *p=calloc(1,bytes);assert(p);if(bytes==EFT_RBN_NODES*sizeof(EftRbnNode))full_nodes_allocated=1;return p;}
void BtlPool_Free(int pool,void *p){(void)pool;free(p);}
void Vec4_Copy(Vec4 *dst,Vec4 *src){*dst=*src;}
int EDiag_Enabled(void){return 0;}
void EDiag_Event(const char *s,void *t,void *l,int a,int b,unsigned long long v){}
void EDiag_List(void *l,void *t,unsigned n,unsigned s,void *w,unsigned b,int p,void *a){}
void EDiag_ListGone(void *l){}
void EDiag_Task(void *t,void *l,void *c){}
void EDiag_Kill(void *t,const char *s,unsigned long long a){}
static BtlTaskCls cls={0};
int main(void) {
    assert(EFT_SHARED_VISUAL_TASKS==60 && EFT_RBN_NODES==750);
    BtlTaskList *list=BtlTaskList_Create(NULL,EFT_SHARED_VISUAL_TASKS,32);
    BtlTask *tasks[60];
    for(int pass=0;pass<20;pass++) {
        for(int i=0;i<60;i++){tasks[i]=BtlTaskList_AddTail(list,&cls,NULL);assert(tasks[i]);}
        assert(!BtlTaskList_AddTail(list,&cls,NULL));
        for(int i=0;i<60;i++)BtlTask_Kill(tasks[i]);
        assert(!list->head && !list->tail && list->free);
    }
    BtlTask owner={0};EftRibbonMgr_Init(&owner);
    assert(full_nodes_allocated && gEftRibbonMgr && owner.child);
    EftRbnMgr *manager=gEftRibbonMgr;
    for(int pass=0;pass<20;pass++) {
        EftRbn ribbons[60]={0};
        for(int n=0;n<750;n++) {
            EftRbnNode *node=EftRibbon_AllocNode(&ribbons[n%60]);assert(node);node->flags=1;
        }
        assert(!EftRibbon_AllocNode(&ribbons[0]));
        for(int i=0;i<60;i++)EftRibbon_FreeNodes(&ribbons[i]);
        for(int i=0;i<750;i++)assert(!manager->nodes[i].flags);
    }
    free(manager->nodes);
    puts("PASS 60 visual tasks and 750 ribbon nodes: exact capacity, safe exhaustion, wrap, cleanup and 20 reuse cycles");
}
