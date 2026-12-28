#include "../../include/tag_checkpoint_live_capture.h"
#include "../../include/tag_checkpoint_snapshot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void),TagNet_CheckpointClock(void);
extern int TagNet_CheckpointTailCandidate(const char *,const char *,unsigned long long);
extern int TagNet_CheckpointTailReplay(unsigned long long);
extern int TagNet_CheckpointTailFinish(void),Port_CheckpointContinuationEnd(void);
static unsigned char *core[5];static size_t lengths[5];static uint64_t incomingHash;
static uint64_t hash(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
void Port_CheckpointLiveInputHash(uint64_t h){incomingHash=h;}
int TcLiveCapture_Store(unsigned kind,const unsigned char *p,size_t n){
 unsigned char *copy;if(!getenv("BT3_CHECKPOINT_CAPTURE_OUT") || getenv("BT3_CHECKPOINT_DISC_BUILD_IN"))return 1;
 if(!kind || kind>5 || !p || !n || n>TC_COMBINED_MAX)return 0;copy=malloc(n);if(!copy)return 0;memcpy(copy,p,n);free(core[kind-1]);core[kind-1]=copy;lengths[kind-1]=n;return 1;
}
static unsigned char *read(const char *path,size_t *bytes){FILE *f;long n;unsigned char *p;if(!path || !(f=fopen(path,"rb")))return NULL;if(fseek(f,0,SEEK_END) || (n=ftell(f))<32 || n>TC_COMBINED_MAX || fseek(f,0,SEEK_SET)){fclose(f);return NULL;}p=malloc(n);if(!p){fclose(f);return NULL;}if(fread(p,1,n,f)!=(size_t)n || fgetc(f)!=EOF){free(p);fclose(f);return NULL;}if(fclose(f)){free(p);return NULL;}*bytes=n;return p;}
int Port_CheckpointLiveBoundary(unsigned tick,unsigned stage,unsigned actors){
 static const char *key[4]={"BT3_CHECKPOINT_EMITTER_RES_OUT","BT3_CHECKPOINT_EMITTER_BUNDLE_OUT","BT3_CHECKPOINT_CHARGE_GRAPH_OUT","BT3_CHECKPOINT_DISC_BUILD_OUT"};
 const char *out=getenv("BT3_CHECKPOINT_CAPTURE_OUT");TcCombinedPart raw[9];TcCombinedContext c={TagNet_BuildIdentity(),stage,actors,30};unsigned char *extra[4]={0},*packet=NULL;size_t bytes=0,capacity=280,i;char path[4096],control[4096];FILE *f;int ok=0;unsigned long long started;
 if(getenv("BT3_CHECKPOINT_APPLY_FEED")){
  if(tick==(unsigned)Port_CheckpointContinuationEnd())return TagNet_CheckpointTailFinish();
  if(tick==120)return 1;
 }else if(tick==120)return TagNet_CheckpointTailFinish();
 if(tick!=30)return 1;
 if(getenv("BT3_CHECKPOINT_TAIL_IN"))return incomingHash && TagNet_CheckpointTailReplay(incomingHash);
 if(!out)return 1;
 started=TagNet_CheckpointClock();
 for(i=0;i<5;i++){if(!core[i] || lengths[i]>TC_COMBINED_MAX-capacity)goto done;raw[i]=(TcCombinedPart){core[i],lengths[i]};capacity+=lengths[i];}
 for(i=0;i<4;i++){
  const char *source=getenv(key[i]);if(i==3){if(!source || snprintf(control,sizeof(control),"%s.control",source)>=(int)sizeof(control))goto done;source=control;}
  extra[i]=read(source,&raw[i+5].bytes);raw[i+5].data=extra[i];if(!extra[i] || raw[i+5].bytes>TC_COMBINED_MAX-capacity)goto done;capacity+=raw[i+5].bytes;
 }
 packet=malloc(capacity);if(!packet || !TcSnapshot_Encode(raw,&c,packet,capacity,&bytes) || bytes!=capacity || snprintf(path,sizeof(path),"%s.part",out)>=(int)sizeof(path))goto done;
 f=fopen(path,"wb");if(!f)goto done;ok=fwrite(packet,1,bytes,f)==bytes;if(fclose(f))ok=0;if(!ok)goto done;
 ok=TagNet_CheckpointTailCandidate(path,out,hash(packet,bytes));
 if(ok)fprintf(stderr,"checkpoint live capture: candidate bytes=%u at logical tick=30; capture_us=%u; future oracles not used\n",(unsigned)bytes,(unsigned)((TagNet_CheckpointClock()-started)/1000));
 done:for(i=0;i<4;i++)free(extra[i]);free(packet);return ok;
}
