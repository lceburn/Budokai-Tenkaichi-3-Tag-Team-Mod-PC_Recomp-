#include "../include/tag_checkpoint_stage_objects.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct Fixture {unsigned char obj[3][0x50],def[3][0x40],part[5][0x20],node[5][0x50],keys[5][64],nav[2][0x30];} Fixture;
static Fixture a,b,before;static TcStagePartBinding ar[5],br[5];static unsigned char packet[2048],copy[2048],bad[2048];
int Port_CheckpointCombinedSection(unsigned kind,const unsigned char **data,size_t *bytes){(void)kind;(void)data;(void)bytes;return 0;} /* standalone legacy-file path */
unsigned long long TagNet_BuildIdentity(void){return 0x123456789abcdef0ULL;}
static void put(unsigned char *p,unsigned n){memcpy(p,&n,4);}
static unsigned get(const unsigned char *p){unsigned n;memcpy(&n,p,4);return n;}
static TcStageObjectsBinding setup(Fixture *f,TcStagePartBinding *refs,unsigned pointer){
 unsigned i;static const unsigned owner[]={0,0,1,1,2},slot[]={0,1,6,7,6};TcStageObjectsBinding x={0};
 memset(f,0,sizeof(*f));x.stage=2;x.count=3;x.refs=5;x.navCount=2;x.objects=f->obj[0];x.definitions=f->def[0];x.nav=f->nav[0];x.part=refs;x.objectBytes=sizeof(f->obj);x.definitionBytes=sizeof(f->def);x.navBytes=sizeof(f->nav);x.activeBodies[0]=4;
 for(i=0;i<3;i++){
  put(f->obj[i]+8,100);put(f->obj[i]+0xc,pointer+i);put(f->obj[i]+0x34,7);put(f->obj[i]+0x38,UINT32_MAX);put(f->def[i],100);put(f->def[i]+4,7);put(f->def[i]+12,UINT32_MAX);
 }
 put(f->obj[0]+8,90);put(f->obj[1],1);put(f->obj[1]+8,0);put(f->obj[1]+0x24,2);put(f->obj[2],3);put(f->obj[2]+8,0);put(f->obj[2]+0x24,1);put(f->obj[2]+0x2c,148);put(f->obj[2]+0x30,10);
 for(i=0;i<5;i++){
  refs[i].object=owner[i];refs[i].slot=slot[i];refs[i].part=f->part[i];refs[i].node=f->node[i];refs[i].keys=f->keys[i];refs[i].keyBytes=64;
  f->part[i][2]=i&1;put(f->part[i]+4,pointer+i);put(f->part[i]+8,pointer+10+i);put(f->part[i]+12,0x3f800000);
  put(f->node[i],0x3f800000);put(f->node[i]+0x40,1);put(f->node[i]+0x44,pointer+20+i);put(f->node[i]+0x48,148);put(f->node[i]+0x4c,UINT32_MAX);
 }
 put(f->node[2]+0x4c,3);put(f->node[3]+0x40,2);put(f->node[3]+0x4c,0);
 /* Same local transform reached through two legitimate model references. */
 refs[4].node=f->node[2];refs[4].keys=f->keys[2];
 for(i=0;i<2;i++){put(f->nav[i]+0x10,3);put(f->nav[i]+0x14,i);}
 return x;
}
int main(void){
 TcStageObjectsBinding x=setup(&a,ar,0x11110000),y=setup(&b,br,0x77770000);size_t bytes,n;unsigned refs;
 assert(TcStageObjects_Capture(&x,packet,sizeof(packet),&bytes) && TcStageObjects_Validate(packet,bytes));
 put(b.obj[0]+8,5);put(b.obj[1],0);put(b.obj[1]+8,100);put(b.def[0]+0x1c,0x3f800000);put(b.nav[0]+0x10,1);put(b.node[2]+0x30,0x41200000);
 before=b;assert(TcStageObjects_Preflight(&y,packet,bytes) && !memcmp(&before,&b,sizeof(b)));
 assert(TcStageObjects_Apply(&y,packet,bytes));assert(get(b.obj[0]+8)==90 && get(b.obj[1])==1 && get(b.node[2]+0x4c)==3);
 assert(get(b.obj[0]+0xc)==0x77770000 && get(b.part[0]+4)==0x77770000 && get(b.node[0]+0x44)==0x77770014);
 assert(TcStageObjects_Capture(&y,copy,sizeof(copy),&n) && n==bytes && !memcmp(packet,copy,n));
 before=b;memcpy(bad,packet,bytes);refs=32+3*80;put(bad+refs+4*112+32,0x40000000);
 assert(TcStageObjects_Validate(bad,bytes));assert(!TcStageObjects_Apply(&y,bad,bytes) && !memcmp(&before,&b,sizeof(b)));
 y.activeBodies[0]=0;assert(!TcStageObjects_Apply(&y,packet,bytes));y.activeBodies[0]=4;
 memcpy(bad,packet,bytes);put(bad+bytes-12,999);assert(!TcStageObjects_Apply(&y,bad,bytes));
 memcpy(bad,packet,bytes);put(bad+refs+4*112+32,0x7fc00000);assert(!TcStageObjects_Apply(&y,bad,bytes));
 assert(!TcStageObjects_Apply(&y,packet,bytes-1) && !memcmp(&before,&b,sizeof(b)));
 put(b.keys[2],1);before=b;assert(!TcStageObjects_Apply(&y,packet,bytes) && !memcmp(&before,&b,sizeof(b)));
 puts("PASS stage object health/state/clocks, part visibility/transforms/body IDs and navigation flags; local resource pointers retained; rejected alias conflicts, missing physics, asset mismatch, late malformed data and truncation before writes");return 0;
}
