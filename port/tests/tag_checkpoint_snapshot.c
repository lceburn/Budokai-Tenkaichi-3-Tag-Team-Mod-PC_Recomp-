#include "../include/tag_checkpoint_snapshot.h"
#include "../src/gs/tag_checkpoint_input.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned rd(const unsigned char *p){unsigned x;memcpy(&x,p,4);return x;}
static uint64_t sum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static void wr(unsigned char *p,unsigned x){memcpy(p,&x,4);}static void wr64(unsigned char *p,uint64_t x){wr(p,x);wr(p+4,x>>32);}
static uint64_t activeBuild;
unsigned long long TagNet_BuildIdentity(void){return activeBuild;}
#ifdef TC_SNAPSHOT_BRIDGE
int TagNet_CheckpointAwaitSnapshot(const char *path){return path!=NULL;}
int TagNet_CheckpointReceived(const unsigned char **p,size_t *n){(void)p;(void)n;return 0;}
#endif
#ifndef TC_SNAPSHOT_BRIDGE
int Port_CheckpointBoundaryOnly(void){return 0;}
int Port_CheckpointCombinedSection(unsigned k,const unsigned char **p,size_t *n){(void)k;(void)p;(void)n;return 0;}
#endif
static void reject(const unsigned char *p,size_t n,const TcCombinedContext *c){TcCombinedPart out[9],before[9];memset(out,0xa5,sizeof(out));memcpy(before,out,sizeof(out));assert(!TcSnapshot_Inspect(p,n,c,out));assert(!memcmp(out,before,sizeof(out)));}
int main(int argc,char **argv){
 FILE *f;long length;unsigned char *p,*snapshot,*copy,*bad,*legacy=NULL;size_t n,bytes=0,again=0,legacyBytes=0,i;TcCombinedContext c,wrong;TcCombinedPart source[9],view[9],expanded[9];
 assert(argc>=2);f=fopen(argv[1],"rb");assert(f && !fseek(f,0,SEEK_END));length=ftell(f);assert(length>280 && length<=TC_COMBINED_MAX && !fseek(f,0,SEEK_SET));n=length;
 p=malloc(n);snapshot=malloc(n+280);copy=malloc(n+280);bad=malloc(n+280);assert(p && snapshot && copy && bad && fread(p,1,n,f)==n && fgetc(f)==EOF && !fclose(f));
 c=(TcCombinedContext){rd(p+16)|((uint64_t)rd(p+20)<<32),rd(p+24),rd(p+28),rd(p+32)};
 activeBuild=c.build;assert(TcBattleArchive_Inspect(p,n,&c,source));assert(TcSnapshot_FromArchive(p,n,&c,snapshot,n+280,&bytes));assert(bytes<n && !memcmp(snapshot,"TCBND001",8));
 assert(TcSnapshot_Inspect(snapshot,bytes,&c,view));
 assert(view[0].bytes==rd(source[0].data+24) && !memcmp(view[0].data,source[0].data+32,view[0].bytes));
 for(i=1;i<4;i++)assert(view[i].bytes==rd(source[i].data+8) && !memcmp(view[i].data,source[i].data+24,view[i].bytes));
 assert(view[4].bytes==rd(source[4].data+36) && !memcmp(view[4].data,source[4].data+rd(source[4].data+32),view[4].bytes));
 for(i=5;i<9;i++)assert(view[i].bytes==source[i].bytes && !memcmp(view[i].data,source[i].data,view[i].bytes));
 assert(TcSnapshot_Encode(view,&c,copy,n+280,&again) && again==bytes && !memcmp(snapshot,copy,bytes));
 assert(TcSnapshot_SourceTick(snapshot,bytes)==30);
 assert(TcSnapshot_EncodeCurrent(view,&c,35,copy,n+280,&again) && again==bytes && TcSnapshot_SourceTick(copy,again)==35 && TcSnapshot_Inspect(copy,again,&c,expanded));
 assert(TcSnapshot_EncodeCurrent(view,&c,900,copy,n+280,&again) && TcSnapshot_SourceTick(copy,again)==900);
 assert(!TcSnapshot_EncodeCurrent(view,&c,30,copy,n+280,&again) && !TcSnapshot_EncodeCurrent(view,&c,901,copy,n+280,&again));
 memcpy(bad,snapshot,bytes);wr(bad+44,35);reject(bad,bytes,&c);assert(!TcSnapshot_SourceTick(bad,bytes));
 memcpy(bad,snapshot,bytes);wr(bad+40,2);reject(bad,bytes,&c);
 wr(bad+44,901);reject(bad,bytes,&c);wr(bad+44,35);bad[48]=1;reject(bad,bytes,&c);
 assert(TcSnapshot_Legacy(view,&c,&legacy,&legacyBytes,expanded));
 /* The migration decoder sees only local repeats of the same boundary;
    the wire payload carries no future sample or late RNG expectation. */
 for(i=1;i<9;i++)assert(!memcmp(expanded[0].data+32,expanded[0].data+32+i*view[0].bytes,view[0].bytes));
 assert(!memcmp(expanded[4].data+expanded[4].bytes-2528,view[0].data+view[0].bytes-2528,2528));
 wrong=c;wrong.build^=1;reject(snapshot,bytes,&wrong);reject(snapshot,bytes-1,&c);
 memcpy(bad,snapshot,bytes);wr(bad+64+24,1);reject(bad,bytes,&c);
 memcpy(bad,snapshot,bytes);wr(bad+64+24+8,280);reject(bad,bytes,&c);
 memcpy(bad,snapshot,bytes);bad[bytes-1]^=1;reject(bad,bytes,&c);
 memcpy(bad,snapshot,bytes);{unsigned d=64+8*24,at=rd(bad+d+8),len=rd(bad+d+4);bad[at]^=1;wr64(bad+d+16,sum(bad+at,len));reject(bad,bytes,&c);}
 assert(!TcSnapshot_Encode(view,&c,copy,bytes-1,&again));
 if(argc>2){f=fopen(argv[2],"wb");assert(f && fwrite(snapshot,1,bytes,f)==bytes && !fclose(f));}
#ifdef TC_SNAPSHOT_BRIDGE
 {extern int Port_CheckpointCombinedContext(unsigned,unsigned);TcCheckpointInput input;assert(argc>2);
#ifdef _WIN32
#define ENV(k,v) assert(!_putenv_s(k,v))
#else
#define ENV(k,v) assert(!setenv(k,v,1))
#endif
  ENV("BT3_CHECKPOINT_COMBINED_IN",argv[2]);ENV("BT3_CHECKPOINT_BATTLE_ARCHIVE","1");
  assert(!Port_CheckpointBoundaryOnly());assert(!Port_CheckpointCombinedContext(c.stage,c.actors));assert(!Port_CheckpointBoundaryOnly());
  ENV("BT3_CHECKPOINT_BOUNDARY_ONLY","1");
  assert(TcSnapshot_EncodeCurrent(view,&c,35,copy,n+280,&again));
  f=fopen(argv[2],"wb");assert(f && fwrite(copy,1,again,f)==again && !fclose(f));
  assert(!Port_CheckpointCombinedContext(c.stage,c.actors) && !Port_CheckpointBoundaryOnly());
  ENV("BT3_CHECKPOINT_LATER_RESTORE","1");assert(Port_CheckpointCombinedContext(c.stage,c.actors));assert(Port_CheckpointBoundaryOnly());
  {extern unsigned Port_CheckpointSourceTick(void);assert(Port_CheckpointSourceTick()==35);}
  for(i=1;i<=9;i++){const unsigned char *data;size_t size;assert(Port_CheckpointCombinedSection(i,&data,&size));assert(size==expanded[i-1].bytes && !memcmp(data,expanded[i-1].data,size));}
  assert(TcInput_Open(&input,argv[2],1) && !input.file && TcInput_Read(copy,32,&input)==32 && !memcmp(copy,"TCDB0001",8) && !TcInput_Close(&input));
  assert(!TcInput_Open(&input,argv[2],10));
  puts("PASS boundary-only input bridge: explicit format opt-in, no exposure on wrong format, verified initial-decoder views, no sidecar fallback");
 }
#endif
 printf("PASS boundary-only snapshot: trace=%zu boundary=%zu actors=%u; one initial state per component, no future oracle; native references absent, initial-decoder adapter and malformed/cross-section rejection verified\n",n,bytes,c.actors);
 free(p);free(snapshot);free(copy);free(bad);free(legacy);return 0;
}
