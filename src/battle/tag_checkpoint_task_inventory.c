/* Opt-in local diagnostics during ordinary effect updates. No restore or wire data. */
#ifdef PORT
#include "battle/btl_scene.h"
#include "battle/eft_ae.h"
#include <string.h>
extern s32 Port_CheckpointInventoryBegin(void);
extern void Port_CheckpointInventoryRow(u32,u32,u32,u32,u32,u32);
extern void Port_CheckpointInventoryEnd(u32,u32,u32,u32,u32);
extern u32 gRandState[624];extern s32 gRandIndex;
extern unsigned char gEftTechEvtTaskClass[],gEftRaysClass[],gEftRayClass[],gEftRibbonClass[],gEftLinkClass[],gEftFlashClass[],gEftStruggleClass[],gEftClashSparkClass[],gEftPart10Class[],gEftQuadClass[],D_002C38E0[],D_002C3E48[],D_002C4168[];
/* Per-character shots are distinct from the restored global disc pool. */
extern unsigned char gEftKiBlastClass[],gEftKiBombClass[];
extern void Port_CheckpointGlobalTaskBlocked(u32,u32);
typedef struct InventoryWalk {BtlTaskList *visited[512];unsigned lists,tasks,collect,blocked,firstBlocked;} InventoryWalk;
static int unsupportedClass(const void *c){return c==(const void *)gEftKiBlastClass || c==(const void *)gEftKiBombClass || c==(const void *)gEftTechEvtTaskClass || c==(const void *)gEftRaysClass || c==(const void *)gEftRayClass || c==(const void *)gEftRibbonClass || c==(const void *)gEftLinkClass || c==(const void *)gEftFlashClass || c==(const void *)gEftStruggleClass || c==(const void *)gEftClashSparkClass || c==(const void *)gEftPart10Class || c==(const void *)gEftQuadClass || c==(const void *)D_002C38E0 || c==(const void *)D_002C3E48 || c==(const void *)D_002C4168;}
static int walk(InventoryWalk *state,BtlTaskList *l,BtlTask *parent,unsigned depth,unsigned layer){
 BtlTask *p,*previous=NULL;unsigned i,n=0;
 if(!l || depth>16 || state->lists>=512 || l->parent!=parent || !l->tasks)return 0;
 for(i=0;i<state->lists;i++)if(state->visited[i]==l)return 0;
 state->visited[state->lists++]=l;
 for(p=l->head;p;previous=p,p=p->next){
  if(++n>8192 || ++state->tasks>8192 || p->index>=8192 || p!=l->tasks+p->index || p->list!=l || p->prev!=previous || !p->cls)return 0;
  if(depth==1)for(i=0;i<5;i++)if(gBtlScene->layer[i]==p)layer=i;
  if(unsupportedClass(p->cls)){if(!state->blocked)state->firstBlocked=(u32)p->cls;state->blocked++;}
  if(state->collect)Port_CheckpointInventoryRow(layer,depth,(u32)p->cls,parent?(u32)parent->cls:0,p->child!=NULL,p->bits);
  if(p->child && !walk(state,p->child,p,depth+1,layer))return 0;
 }
 return previous==l->tail;
}
void TagCheckpointTaskInventory(void){InventoryWalk state;u32 before[624],scene;int index,ok;
 if(!Port_CheckpointInventoryBegin())return;
 if(!gBtlScene){Port_CheckpointInventoryEnd(0,0,0,0,0);return;}
 memcpy(before,gRandState,sizeof(before));index=gRandIndex;scene=gBtlScene->randState;
 memset(&state,0,sizeof(state));state.collect=1;ok=walk(&state,gBtlScene->root,NULL,0,5);
 Port_CheckpointInventoryEnd(ok,state.lists,state.tasks,index==gRandIndex && scene==gBtlScene->randState && !memcmp(before,gRandState,sizeof(before)),state.blocked);
}
int TagCheckpointGlobalTasksEligible(void){InventoryWalk state;int ok;
 if(!gBtlScene)return 0;memset(&state,0,sizeof(state));ok=walk(&state,gBtlScene->root,NULL,0,5);
 if(state.blocked)Port_CheckpointGlobalTaskBlocked(state.firstBlocked,state.blocked);
 return ok && !state.blocked;
}
#endif
