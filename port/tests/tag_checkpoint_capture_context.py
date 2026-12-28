"""Exercise production candidate confirmation against real temporary files."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[2]
s=(root/'port/src/gs/tag_net.c').read_text()
body=s[s.index('static char freshCandidate'):s.index('static TcFeedContext bootstrapContext')]
prefix=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned frame=100,roundId=7,checked=100,mask=3,limit=100;
static int phase=4,resim;
static uint64_t identity=123,dataIdentity=456;
static unsigned input_mask(void){return mask;}
static unsigned confirmed(void){return limit;}
'''
test=r'''
static void file(void){FILE *f=fopen("candidate","wb");assert(f);fputs("snapshot",f);assert(!fclose(f));}
static int exists(const char *p){FILE *f=fopen(p,"rb");if(!f)return 0;fclose(f);return 1;}
static void reset(void){
 remove("candidate");remove("published");remove("published.meta");
 freshPending=freshSaved=freshTailState=0;phase=4;roundId=7;mask=3;
 identity=123;dataIdentity=456;frame=100;checked=limit=100;resim=0;
}
int main(void){unsigned i;
 reset();file();assert(TagNet_CheckpointFreshCandidate("candidate","published",99,35));
 frame=101;assert(!TagNet_CheckpointFreshCandidate("other","published",88,36));
 assert(freshFrame==100 && freshHash==99 && freshPending);
 checkpoint_fresh_confirmed();assert(!freshSaved && exists("candidate"));
 checked=101;checkpoint_fresh_confirmed();assert(!freshSaved);
 checked=100;limit=101;checkpoint_fresh_confirmed();assert(!freshSaved);
 checked=101;resim=1;checkpoint_fresh_confirmed();assert(!freshSaved);
 resim=0;checkpoint_fresh_confirmed();assert(freshSaved && !freshPending && exists("published") && exists("published.meta"));
 for(i=0;i<5;i++){
  reset();file();assert(TagNet_CheckpointFreshCandidate("candidate","published",99,35));
  if(i==0)roundId++;if(i==1)mask=1;if(i==2)identity++;if(i==3)dataIdentity++;if(i==4)phase=3;
  checked=limit=101;checkpoint_fresh_confirmed();
  assert(!freshPending && !freshSaved && !exists("candidate") && !exists("published"));
 }
 reset();file();assert(TagNet_CheckpointFreshCandidate("candidate","published",99,35));
 checkpoint_fresh_rollback(101);assert(freshPending);
 checkpoint_fresh_rollback(100);assert(!freshPending && !exists("candidate"));
 /* Corrected resimulation may recapture, but cannot publish until checked. */
 file();resim=1;assert(TagNet_CheckpointFreshCandidate("candidate","published",100,35));
 checked=limit=101;checkpoint_fresh_confirmed();assert(!freshSaved);
 resim=0;checkpoint_fresh_confirmed();assert(freshSaved);
 reset();phase=3;assert(!TagNet_CheckpointFreshCandidate("candidate","published",99,35));
 reset();mask=0;assert(!TagNet_CheckpointFreshCandidate("candidate","published",99,35));
 reset();identity=0;assert(!TagNet_CheckpointFreshCandidate("candidate","published",99,35));
 reset();dataIdentity=0;assert(!TagNet_CheckpointFreshCandidate("candidate","published",99,35));
 reset();file();assert(TagNet_CheckpointFreshCandidate("candidate","published",99,35));
 TagNet_CheckpointFreshInvalidate();assert(!freshPending && !exists("candidate"));
 reset();puts("PASS production capture context: confirmation fence, rollback recapture, epoch/mask/build/data/phase changes, pending protection and cancellation");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.c').write_text(prefix+body+test)
 subprocess.run(['gcc','-std=gnu11','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all',str(p/'test.c'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],cwd=p,check=True)
