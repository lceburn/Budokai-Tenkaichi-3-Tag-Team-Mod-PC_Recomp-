"""Run the production task-tree walker on bounded local tree fixtures."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
s=(r/'src/battle/tag_checkpoint_task_inventory.c').read_text();body=s[s.index('typedef struct InventoryWalk'):s.rindex('#endif')]
prefix=r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;typedef int s32;
typedef struct BtlTask BtlTask;typedef struct BtlTaskList BtlTaskList;
struct BtlTask {unsigned bits,index;void *cls;BtlTaskList *list,*child;BtlTask *prev,*next;};
struct BtlTaskList {BtlTask *parent,*head,*tail,*tasks;};
static struct {BtlTaskList *root;void *layer[5];u32 randState;} scene,*gBtlScene=&scene;
u32 gRandState[624];s32 gRandIndex;static int enabled=1,okResult,rngResult;static unsigned blockedResult;
unsigned char gEftTechEvtTaskClass[24],gEftRaysClass[24],gEftRayClass[24],gEftRibbonClass[24],gEftLinkClass[24],gEftFlashClass[24],gEftStruggleClass[24],gEftClashSparkClass[24],gEftPart10Class[24],gEftQuadClass[24],D_002C38E0[24],D_002C3E48[24],D_002C4168[24];
void Port_CheckpointGlobalTaskBlocked(u32 c,u32 n){blockedResult=n;}static unsigned seenRows,listResult,taskResult;
s32 Port_CheckpointInventoryBegin(void){seenRows=0;return enabled;}
void Port_CheckpointInventoryRow(u32 a,u32 b,u32 c,u32 d,u32 e,u32 f){seenRows++;}
void Port_CheckpointInventoryEnd(u32 a,u32 b,u32 c,u32 d,u32 e){blockedResult=e;okResult=a;listResult=b;taskResult=c;rngResult=d;}
"""
test=r"""
int main(void){BtlTask root[1]={0},group[2]={0},leaf[1]={0};BtlTaskList a={0},b={0},c={0};unsigned char saved[sizeof(root)+sizeof(group)+sizeof(leaf)];
 a.head=a.tail=a.tasks=root;b.head=b.tasks=group;b.tail=group+1;b.parent=root;c.head=c.tail=c.tasks=leaf;c.parent=group;
 root[0].list=&a;root[0].cls=(void *)1;root[0].child=&b;
 group[0].list=group[1].list=&b;group[0].cls=group[1].cls=(void *)2;group[0].next=group+1;group[1].prev=group;group[1].index=1;group[0].child=&c;
 leaf[0].list=&c;leaf[0].cls=(void *)3;scene.root=&a;scene.layer[0]=group;scene.layer[1]=group+1;scene.randState=17;gRandIndex=23;gRandState[600]=44;
 memcpy(saved,root,sizeof(root));memcpy(saved+sizeof(root),group,sizeof(group));memcpy(saved+sizeof(root)+sizeof(group),leaf,sizeof(leaf));
 TagCheckpointTaskInventory();assert(okResult && rngResult && listResult==3 && taskResult==4 && seenRows==4);
 assert(!memcmp(saved,root,sizeof(root)) && !memcmp(saved+sizeof(root),group,sizeof(group)) && !memcmp(saved+sizeof(root)+sizeof(group),leaf,sizeof(leaf)));
 assert(scene.randState==17 && gRandIndex==23 && gRandState[600]==44);
 assert(TagCheckpointGlobalTasksEligible());leaf[0].cls=gEftRayClass;
 TagCheckpointTaskInventory();assert(okResult && blockedResult==1 && rngResult);
 assert(!TagCheckpointGlobalTasksEligible() && blockedResult==1);leaf[0].cls=(void *)3;
 group[1].next=group;TagCheckpointTaskInventory();assert(!okResult && rngResult);group[1].next=0;
 c.parent=root;TagCheckpointTaskInventory();assert(!okResult);c.parent=group;
 leaf[0].index=8192;TagCheckpointTaskInventory();assert(!okResult);leaf[0].index=0;
 group[1].prev=0;TagCheckpointTaskInventory();assert(!okResult);group[1].prev=group;
 c.tail=0;TagCheckpointTaskInventory();assert(!okResult);c.tail=leaf;
 enabled=0;scene.root=0;TagCheckpointTaskInventory();assert(seenRows==0);
 puts("PASS production task inventory: valid hierarchy, unchanged tasks/RNG, cycle/owner/index/link/tail rejection and disabled path");return 0;}
"""
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'unit.c').write_text(prefix+body+test)
 subprocess.run(['gcc','-std=c11','-g','-Wno-pointer-to-int-cast','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'unit.c'),'-o',str(p/'unit')],check=True)
 subprocess.run([str(p/'unit')],check=True)

# Exercise the actual GS sampling policy with odd effect-update frame numbers.
source=(r/'port/src/gs/tag_net.c').read_text()
policy=source[source.index('typedef struct InventoryRow'):source.index('static int checkpoint_observer_apply(void){')]
prefix=r"""
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned frame,roundId=1;static int phase=4,resim;
"""
test=r"""
int main(void){unsigned i;setenv("BT3_CHECKPOINT_TASK_INVENTORY","1",1);
 assert(Port_CheckpointInventoryBegin());frame=1;assert(!Port_CheckpointInventoryBegin());
 frame=61;assert(Port_CheckpointInventoryBegin());resim=1;frame=121;assert(!Port_CheckpointInventoryBegin());
 resim=0;frame=123;assert(Port_CheckpointInventoryBegin());
 for(i=0;i<61;i++){frame+=60;assert(Port_CheckpointInventoryBegin());}
 frame+=60;assert(!Port_CheckpointInventoryBegin());roundId=2;frame=0;assert(Port_CheckpointInventoryBegin());
 unsetenv("BT3_CHECKPOINT_TASK_INVENTORY");frame=60;assert(!Port_CheckpointInventoryBegin());
 puts("PASS production inventory cadence: odd update frames, rollback skip, per-round budget/reset and disabled path");return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'unit.c').write_text(prefix+policy+test)
 subprocess.run(['gcc','-std=c11','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'unit.c'),'-o',str(p/'unit')],check=True)
 subprocess.run([str(p/'unit')],check=True)
