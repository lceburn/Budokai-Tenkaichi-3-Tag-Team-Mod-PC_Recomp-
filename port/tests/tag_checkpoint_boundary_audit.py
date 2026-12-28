"""Production audit coordination and sampling policy; no checkpoint publication."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
native=(r/'src/battle/tag_checkpoint_boundary_audit.c').read_text()
body=native[native.index('void TagCheckpointBoundaryAudit('):native.rindex('#endif')]
prefix=r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uintptr_t u32;typedef int s32;typedef struct {int dummy;} BtlTask,TcDiscQueue,TcTaskPool;
static struct {u32 randState;} scene,*gBtlScene=&scene;
static void *gBtlStage=(void *)1,*gStgRigid=(void *)2,*gStgNav=(void *)3;
typedef struct {BtlTask *head;} BtlTaskList;
static BtlTaskList auditList={0};
static struct {typeof(auditList) *list;} auditMgr={&auditList};
static struct {typeof(auditMgr) *mgr;} root={&auditMgr},*gEftDisc=&root;
static u32 gRandState[624];static s32 gRandIndex;
static int enabled=1,rosterOk=1,discOk=1,stageOk=1,knownOk=1,mutate,calls;
static unsigned gotMask,gotActors,gotShots,gotRng,reports;
int Port_CheckpointFrameAuditBegin(unsigned active){return enabled;}
void Port_CheckpointFrameAuditEnd(u32 m,u32 a,u32 s,u32 rng){gotMask=m;gotActors=a;gotShots=s;gotRng=rng;reports++;}
int TagCheckpointRoster_Describe(u32 x[15][8],unsigned *n){calls++;if(rosterOk)*n=10;return rosterOk;}
int TagCheckpointDiscs_Describe(void *m,void *map,BtlTask **a,unsigned *n,TcDiscQueue *q,TcTaskPool *p){calls++;assert(m==root.mgr && !map);if(discOk)*n=3;return discOk;}
static int rosterPayload=1,discPayload=1;
u32 TagContact_CheckpointAddress(void){return 42;}
int Port_CheckpointRosterInspect(u32 n,u32 d,u32 c){assert(n==10 && d && c==42);return rosterPayload;}
int Port_CheckpointDiscsInspect(u32 n,u32 a,u32 q,u32 p,u32 owners){assert(n==3 && a && q && p && owners==10);return discPayload;}
int Battle_GetStage(void){return 8;}
int Port_CheckpointStageInspect(u32 a,u32 id,u32 n,u32 p){calls++;assert(a==(u32)gBtlStage && id==8 && n==(u32)gStgNav && p==(u32)gStgRigid);if(mutate)gRandState[37]++;return stageOk;}
static int effectsOk=1;int TagCheckpointInspectEffects(void){return effectsOk;}
void TagCheckpointImpactAudit(void){}
int TagCheckpointGlobalTasksEligible(void){calls++;return knownOk;}
"""
test=r"""
int main(void){unsigned old;gRandIndex=17;gRandState[37]=4;scene.randState=9;
 TagCheckpointBoundaryAudit();assert(gotMask==127 && gotActors==10 && gotShots==3 && gotRng && calls==4 && gRandIndex==17 && gRandState[37]==4 && scene.randState==9);
 knownOk=0;TagCheckpointBoundaryAudit();assert(gotMask==55 && gotRng);knownOk=1;
 rosterOk=0;TagCheckpointBoundaryAudit();assert(gotMask==78 && !gotActors);rosterOk=1;
 discOk=0;TagCheckpointBoundaryAudit();assert(gotMask==93 && !gotShots);discOk=1;
 stageOk=0;TagCheckpointBoundaryAudit();assert(gotMask==123);stageOk=1;
 rosterPayload=0;TagCheckpointBoundaryAudit();assert(gotMask==111);rosterPayload=1;
 discPayload=0;TagCheckpointBoundaryAudit();assert(gotMask==95);discPayload=1;
 effectsOk=0;TagCheckpointBoundaryAudit();assert(gotMask==63);effectsOk=1;
 mutate=1;TagCheckpointBoundaryAudit();assert(!gotRng);mutate=0;gRandState[37]=4;
 enabled=0;old=reports;calls=0;gBtlScene=0;TagCheckpointBoundaryAudit();assert(reports==old && !calls);
 enabled=1;TagCheckpointBoundaryAudit();assert(gotMask==0 && gotRng && !calls);
 puts("PASS production update-end audit: disabled no-op, independent reader outcomes, known-unsupported state and RNG mutation reporting");return 0;}
"""
policy=(r/'port/src/gs/tag_net.c').read_text();policy=policy[policy.index('static unsigned frameAuditLast'):policy.index('typedef struct InventoryRow')]
policyPrefix=r"""
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned frame,roundId=1;static int phase=4,resim;
"""
policyTest=r"""
int main(void){unsigned i;assert(!Port_CheckpointFrameAuditBegin(0));setenv("BT3_CHECKPOINT_FRAME_AUDIT","1",1);
 assert(Port_CheckpointFrameAuditBegin(0));frame=1;assert(!Port_CheckpointFrameAuditBegin(0));frame=61;assert(Port_CheckpointFrameAuditBegin(0));
 resim=1;frame=121;assert(!Port_CheckpointFrameAuditBegin(0));resim=0;frame=123;assert(Port_CheckpointFrameAuditBegin(0));
 for(i=0;i<61;i++){frame+=60;assert(Port_CheckpointFrameAuditBegin(0));}frame+=60;assert(!Port_CheckpointFrameAuditBegin(0));
 roundId=2;frame=0;assert(Port_CheckpointFrameAuditBegin(0));phase=3;frame=60;assert(!Port_CheckpointFrameAuditBegin(0));
 roundId=3;phase=4;frame=0;assert(Port_CheckpointFrameAuditBegin(0));
 frame=1;assert(Port_CheckpointFrameAuditBegin(1));frame=2;assert(!Port_CheckpointFrameAuditBegin(1));
 frame=3;assert(!Port_CheckpointFrameAuditBegin(0));resim=1;frame=4;assert(!Port_CheckpointFrameAuditBegin(1));
 resim=0;assert(Port_CheckpointFrameAuditBegin(1));
 for(i=0;i<100;i++){frame++;Port_CheckpointFrameAuditBegin(0);frame++;Port_CheckpointFrameAuditBegin(1);}
 frame++;Port_CheckpointFrameAuditBegin(0);frame++;assert(!Port_CheckpointFrameAuditBegin(1));
 puts("PASS production update-end audit cadence: odd frames, rollback skip, phase guard and per-round budget/reset");return 0;}
"""
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 for name,source in [('native',prefix+body+test),('policy',policyPrefix+policy+policyTest)]:
  (p/(name+'.c')).write_text(source)
  subprocess.run(['gcc','-std=gnu11','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/(name+'.c')),'-o',str(p/name)],check=True)
  subprocess.run([str(p/name)],check=True)
battle=(r/'src/battle/battle.c').read_text();a=battle.index('s32 Battle_Update(void)');end=battle.index('s32 Battle_Draw(void)',a);battle=battle[a:end]
assert battle.count('TagCheckpointBoundaryAudit();')==1
assert battle.index('BtlChars_EndFrame();')<battle.index('BtlObj_FinishVisibility(')<battle.index('BtlScene_SetSingleView(')<battle.index('TagCheckpointBoundaryAudit();')<battle.index('return singleView == 0;')
print('PASS audit hook is after the completed Battle_Update visibility/scene work, before return; no render hook')
