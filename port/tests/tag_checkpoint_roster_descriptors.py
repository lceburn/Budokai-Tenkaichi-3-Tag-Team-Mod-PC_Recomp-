"""Exercise the production read-only roster descriptor collector under sanitizers."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[2]
s=(r/'src/battle/tag_checkpoint_roster_probe.c').read_text()
body=s[s.index('int TagCheckpointRoster_Describe('):s.index('int TagCheckpointRoster_Tick(')]
prefix=r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uintptr_t u32;typedef int s32;
#define BTL_CHR_MEMBER_MAX 5
typedef struct {int curMember,memberCount;struct {unsigned chara,costume;} members[5];} BtlMgrChr;
static BtlMgrChr fighters[15];static int size=10,missing=-1,missingGauge=-1,missingObject=-1;
static unsigned gauges[15],objects[15];
int TagTeam_Count(void){return size;}
BtlMgrChr *BtlChar_Get(int i){return i==missing?0:fighters+i;}
void *BtlMember_GetActiveGauge(BtlMgrChr *c){int i=c-fighters;return i==missingGauge?0:gauges+i;}
void *BtlChar_GetObj(BtlMgrChr *c){int i=c-fighters;return i==missingObject?0:objects+i;}
"""
test=r"""
static void rejected(void){u32 out[15][8],before[15][8];unsigned n=77;memset(out,0xa5,sizeof(out));memcpy(before,out,sizeof(out));assert(!TagCheckpointRoster_Describe(out,&n));assert(n==77 && !memcmp(out,before,sizeof(out)));}
int main(void){u32 out[15][8];unsigned n,i;BtlMgrChr saved[15];
 for(i=0;i<15;i++){fighters[i].memberCount=3;fighters[i].curMember=i%3;fighters[i].members[i%3].chara=40+i;fighters[i].members[i%3].costume=2+i;}
 memcpy(saved,fighters,sizeof(saved));assert(TagCheckpointRoster_Describe(out,&n) && n==10);
 for(i=0;i<n;i++){assert(out[i][0]==i && out[i][1]==40+i && out[i][2]==2+i && out[i][3]==i%3);assert(out[i][4]==(u32)(fighters+i) && out[i][5]==(u32)(gauges+i) && out[i][6]==(u32)(objects+i) && !out[i][7]);}
 assert(!memcmp(saved,fighters,sizeof(saved)));size=15;assert(TagCheckpointRoster_Describe(out,&n) && n==15);
 size=0;rejected();size=16;rejected();size=10;missing=9;rejected();missing=-1;
 fighters[9].curMember=-1;rejected();fighters[9].curMember=3;rejected();fighters[9]=saved[9];
 fighters[9].memberCount=0;rejected();fighters[9].memberCount=6;rejected();fighters[9]=saved[9];
 missingGauge=9;rejected();missingGauge=-1;missingObject=9;rejected();missingObject=-1;
 assert(!TagCheckpointRoster_Describe(0,&n) && !TagCheckpointRoster_Describe(out,0));
 assert(!memcmp(saved,fighters,sizeof(saved)));
 puts("PASS production roster descriptors: current forms, 10/15 fighters, unchanged native state, bounded members, missing bindings and atomic output rejection");return 0;}
"""
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'unit.c').write_text(prefix+body+test)
 subprocess.run(['gcc','-std=c11','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'unit.c'),'-o',str(p/'unit')],check=True)
 subprocess.run([str(p/'unit')],check=True)
