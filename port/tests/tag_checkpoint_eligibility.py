"""Exercise the production character-task gate, including invisible owners."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
s=(r/'src/battle/tag_checkpoint_charge_graph_probe.c').read_text()
body=s[s.index('static int currentManagers(void)'):s.index('int TagCheckpointCurrentGraph(')]
prefix=r"""
#include <assert.h>
#include <stdio.h>
typedef struct BtlTaskList {void *head,*tail;} BtlTaskList;
static BtlTaskList lists[15][10];static int exists[15][10];
static unsigned actors=15,lastActor,lastManager,reports;
unsigned TagTeam_Count(void){return actors;}
void *EftChar_GetList(unsigned a,unsigned k){return exists[a][k]?&lists[a][k]:0;}
void Port_CheckpointUnsupportedManager(unsigned a,unsigned k){lastActor=a;lastManager=k;reports++;}
"""
test=r"""
int main(void){unsigned a,k;
 assert(currentManagers() && reports==0);
 for(a=0;a<15;a++)for(k=0;k<10;k++){
  exists[a][k]=1;lists[a][k].head=(void *)1;lists[a][k].tail=(void *)1;
  if(k==3){assert(currentManagers());}
  else {unsigned n=reports;assert(!currentManagers() && reports==n+1 && lastActor==a && lastManager==k);}
  lists[a][k].head=0;lists[a][k].tail=0;assert(currentManagers());
 }
 lists[14][2].tail=(void *)1;assert(!currentManagers() && lastActor==14 && lastManager==2);
 puts("PASS production eligibility gate: all actors/managers, invisible live owners, empty/missing lists and tail-only invalid lists");return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'unit.c').write_text(prefix+body+test)
 subprocess.run(['gcc','-std=c11','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'unit.c'),'-o',str(p/'unit')],check=True)
 subprocess.run([str(p/'unit')],check=True)
