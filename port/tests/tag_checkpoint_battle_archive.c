#include "../include/tag_checkpoint_battle_archive.h"
#include "../include/tag_checkpoint_charge_graph.h"
#include "../include/tag_checkpoint_control.h"
#include "../include/tag_checkpoint_emitter_bundle.h"
#include "../src/gs/tag_checkpoint_input.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t build;
unsigned long long TagNet_BuildIdentity(void){return build;}
extern int Port_CheckpointCombinedContext(unsigned,unsigned);
static uint32_t rd(const unsigned char *p){uint32_t x;memcpy(&x,p,4);return x;}
static uint64_t sum(const unsigned char *p,size_t n,int inner){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++)if(!inner || i<48 || i>=56){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static void wr(unsigned char *p,uint32_t x){memcpy(p,&x,4);}
static void wr64(unsigned char *p,uint64_t x){wr(p,x);wr(p+4,x>>32);}
static void refresh(unsigned char *p,unsigned part,int inner){unsigned char *d=p+64+24*part,*section=p+rd(d+8);size_t n=rd(d+4);if(inner)wr64(section+48,sum(section,n,1));wr64(d+16,sum(section,n,0));}
static void env(const char *name,const char *value){
#ifdef _WIN32
 assert(!_putenv_s(name,value));
#else
 assert(!(value[0]?setenv(name,value,1):unsetenv(name)));
#endif
}
static void reject(const unsigned char *p,size_t n,const TcCombinedContext *c){TcCombinedPart out[9],before[9];memset(out,0xa5,sizeof(out));memcpy(before,out,sizeof(out));assert(!TcBattleArchive_Inspect(p,n,c,out));assert(!memcmp(out,before,sizeof(out)));}
int main(int argc,char **argv){
 FILE *f;long length;unsigned char *p,*bad,*encoded,*buffer;size_t n,written=0;unsigned i;TcCombinedContext c,wrong;TcCombinedPart view[9],parts[5];TcCheckpointInput input;char badPath[2000];
 assert(argc>=2 && strlen(argv[1])<1900);f=fopen(argv[1],"rb");assert(f && !fseek(f,0,SEEK_END));length=ftell(f);assert(length>184 && length<=TC_COMBINED_MAX && !fseek(f,0,SEEK_SET));n=length;
 p=malloc(n+1);bad=malloc(n+1);encoded=malloc(n+1);buffer=malloc(n+1);assert(p && bad && encoded && buffer && fread(p,1,n,f)==n && !fclose(f));
 c=(TcCombinedContext){rd(p+16)|((uint64_t)rd(p+20)<<32),rd(p+24),rd(p+28),30};build=c.build;
 assert(TcBattleArchive_Inspect(p,n,&c,view));for(i=0;i<5;i++)parts[i]=(TcCombinedPart){p+rd(p+64+24*i+8),rd(p+64+24*i+4)};
 assert(TcBattleArchive_Encode(parts,&c,encoded,n,&written) && written==n && !memcmp(encoded,p,n));
 for(i=0;i<184;i++)reject(p,i,&c);reject(p,n-1,&c);p[n]=0;reject(p,n+1,&c);
 for(i=0;i<5;i++){size_t at=rd(p+64+24*i+8),bytes=rd(p+64+24*i+4);reject(p,at,&c);reject(p,at+bytes-1,&c);}
 wrong=c;wrong.build++;reject(p,n,&wrong);wrong=c;wrong.stage++;reject(p,n,&wrong);wrong=c;wrong.actors++;reject(p,n,&wrong);
 memcpy(bad,p,n);bad[n-1]^=1;reject(bad,n,&c);
 /* Late child identity remains individually valid, but conflicts with roster. */
 memcpy(bad,p,n);{size_t at=rd(bad+64+3*24+8);TcChargeGraph graph;TcChargeContext gc={{c.build,c.build>>32},c.stage,c.actors,{30,0}};
  wr(bad+at+80,rd(bad+at+80)^1);refresh(bad,3,1);assert(TcChargeGraph_Decode(bad+at,rd(bad+64+3*24+4),&gc,&graph));reject(bad,n,&c);}
 snprintf(badPath,sizeof(badPath),"%s.bad",argv[1]);f=fopen(badPath,"wb");assert(f && fwrite(bad,1,n,f)==n && !fclose(f));
 /* A valid RNG packet in the effect section must agree with the core frame. */
 memcpy(bad,p,n);{size_t at=rd(bad+64+2*24+8),bytes=rd(bad+64+2*24+4);TcEmitterBundle bundle;TcEmitterBundleContext ec={{c.build,c.build>>32},c.stage,c.actors,{30,0}};
  bad[at+bytes-2528+16]^=1;refresh(bad,2,1);assert(TcEmitterBundle_Decode(bad+at,bytes,&ec,&bundle));reject(bad,n,&c);}
 memcpy(bad,p,n);{size_t at=rd(bad+64+24+8);bad[at+64+20]^=1;refresh(bad,1,0);reject(bad,n,&c);}
 memcpy(bad,p,n);wr(bad+64+24,1);reject(bad,n,&c);
 memcpy(bad,p,n);wr(bad+64+24+8,rd(bad+64+8));reject(bad,n,&c);
 /* An individually valid control packet with a wrong member identity must
    still be rejected against the roster before any section is exposed. */
 memcpy(bad,p,n);{size_t at=rd(bad+64+4*24+8),bytes=rd(bad+64+4*24+4);TcControl control;
  wr(bad+at+64+12,(rd(bad+at+64+12)+1)%5);refresh(bad,4,1);assert(TcControl_Decode(bad+at,bytes,&c,&control));reject(bad,n,&c);}
 /* The actual file bridge exposes nothing after a rejected late section. */
 f=fopen(badPath,"wb");assert(f && fwrite(bad,1,n,f)==n && !fclose(f));
 env("BT3_CHECKPOINT_COMBINED_IN",badPath);env("BT3_CHECKPOINT_BATTLE_ARCHIVE","1");assert(!Port_CheckpointCombinedContext(c.stage,c.actors));
 for(i=1;i<=9;i++){const unsigned char *data=(const unsigned char *)1;size_t bytes=123;assert(!Port_CheckpointCombinedSection(i,&data,&bytes));assert(data==(const unsigned char *)1 && bytes==123);}
 env("BT3_CHECKPOINT_COMBINED_IN",argv[1]);assert(Port_CheckpointCombinedContext(c.stage,c.actors));
 for(i=1;i<=9;i++){const unsigned char *data;size_t bytes;assert(Port_CheckpointCombinedSection(i,&data,&bytes));assert(bytes==view[i-1].bytes && !memcmp(data,view[i-1].data,bytes));}
 assert(TcInput_Open(&input,argv[1],8) && !input.file);assert(TcInput_Read(buffer,n+1,&input)==view[7].bytes && !memcmp(buffer,view[7].data,view[7].bytes));assert(TcInput_Getc(&input)==EOF && !TcInput_Close(&input));
 assert(!TcInput_Open(&input,argv[1],10)); /* Existing file must NOT bypass missing section. */
 env("BT3_CHECKPOINT_BATTLE_ARCHIVE","");assert(TcInput_Open(&input,argv[1],8) && input.file);assert(!TcInput_Close(&input));
 if(argc>2){f=fopen(argv[2],"wb");assert(f && fwrite(encoded,1,n,f)==n && !fclose(f));}
 free(p);free(bad);free(encoded);free(buffer);puts("PASS single battle archive: all nine schemas, cross-section roster/resource/RNG checks, unchanged rejected views, file-bridge no exposure/retry, memory read semantics and no missing-section fallback");return 0;
}
