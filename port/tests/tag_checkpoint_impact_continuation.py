"""Real impact Update/PostUpdate with child spawning mocked; not a full pool restore."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
fixture=(r/'port/tests/tag_checkpoint_impact.c').read_text().replace('int main(void)','int codec_main(void)')
s=(r/'src/battle/eft_v_b.c').read_text()
update=s[s.index('void EftImpact_Update('):s.index('/* Task post-update:')]
post=s[s.index('void EftImpact_PostUpdate('):s.index('/* Task reset:')]
prefix=r'''
typedef int s32;
typedef struct {float x,y,z,w;} EftVVec;
typedef struct {EftVVec dir,pos;unsigned set;unsigned char state[0x2cc],nodes[0x250];int flags;unsigned char mask,group,id,objId;float scale,rise,time,endFrames;unsigned char pad[8];} EftImpactWork;
typedef struct {void *work;unsigned char *header;} EftVTask;
#define EFT_IMPACT_ENDING 1
#define EFT_IMPACT_DEAD 2
#define EFT_IMPACT_KILL 4
#define EFT_IMPACT_STARTED 16
static unsigned frozen,alive=1,spawned;
static int BtlScene_IsEffectStopped(unsigned actor,unsigned kind){return frozen;}
static int BtlScene_IsTimeStopped(void){return frozen;}
static void EftEmit_SetNodePos(void *nodes,int slot,const EftVVec *p){memcpy((unsigned char *)nodes+0x20+slot*64,p,16);}
static void EftImpact_SpawnParts(unsigned actor,EftVTask *task,unsigned set){spawned++;}
static int EftEmit_UpdateAlive(unsigned set,void *state){return alive;}
static void BtlTask_SetDead(EftVTask *task){task->header[0]|=1;}
'''
main=r'''
int main(void){unsigned i;EftVTask left={wa,ta},right={wb,tb};
 codec_main();setup(&a,ta,wa,0x10000);setup(&b,tb,wb,0x90000);
 assert(sizeof(EftImpactWork)==0x560);
 wr(wa+0x24,a.child[0]);wr(wa+0x28,a.child[60]);wr(wa+0x548,0x3f800000);wr(wa+0x54c,0x3e800000);wr(wa+0x554,0x42c80000);
 assert(TcImpact_Capture(&a,&s) && TcImpact_Apply(&s,&b));
 for(i=0;i<8;i++){
  frozen=i==3;alive=i<2;
  EftImpact_Update(&left);EftImpact_PostUpdate(&left);
  EftImpact_Update(&right);EftImpact_PostUpdate(&right);
  assert(TcImpact_Capture(&a,&s) && TcImpact_Capture(&b,&again) && !memcmp(&s,&again,sizeof(s)));
  assert(rd(wa+0x24)==a.child[0] && rd(wb+0x24)==b.child[0]);
 }
 assert(spawned==14 && ((EftImpactWork *)wa)->pos.y==-1.75f && ((EftImpactWork *)wa)->time==4.0f);
 frozen=0;alive=0;((EftImpactWork *)wa)->endFrames=((EftImpactWork *)wb)->endFrames=0;
 for(i=0;i<2;i++){EftImpact_Update(&left);EftImpact_PostUpdate(&left);EftImpact_Update(&right);EftImpact_PostUpdate(&right);}
 assert((ta[0]&1) && (tb[0]&1) && !TcImpact_Capture(&a,&s) && !TcImpact_Capture(&b,&again));
 puts("PASS restored impact continuation: real Update/PostUpdate, movement, freeze, ending timer and death; part spawning mocked, no fresh native pool construction");return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(fixture+prefix+update+post+main)
 subprocess.run(['gcc','-std=gnu11','-g','-Iport/include','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'test.c'),'port/src/gs/tag_checkpoint_impact.c','-o',str(p/'impact')],cwd=r,check=True)
 subprocess.run([str(p/'impact')],check=True)
