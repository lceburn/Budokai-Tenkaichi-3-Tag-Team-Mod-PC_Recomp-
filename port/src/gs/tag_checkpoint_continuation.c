#include "../../include/tag_checkpoint_continuation.h"
#include "../../include/tag_checkpoint_rng.h"
#include "../../include/tag_checkpoint_current_capture.h"
#include "../port_addr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern unsigned long long TagNet_BuildIdentity(void);
static unsigned stage,actors,nextKind=1,groupTick,observerTick;static size_t total;static int begun;static char path[4096];
extern void TagNet_CheckpointProofRecord(unsigned long long);
static uint64_t proofHash;static int proofEffects;
static void proofAdd(unsigned kind,const unsigned char *p,size_t n){size_t i;uint64_t size=n;unsigned char label[12];unsigned j;for(j=0;j<4;j++)label[j]=kind>>(8*j);for(j=0;j<8;j++)label[4+j]=size>>(8*j);for(i=0;i<sizeof(label);i++){proofHash^=label[i];proofHash*=UINT64_C(1099511628211);}for(i=0;i<n;i++){proofHash^=p[i];proofHash*=UINT64_C(1099511628211);}}
void Port_CheckpointProofEffects(unsigned tick,const unsigned char *p,size_t n){if(getenv("BT3_CHECKPOINT_AUTO_VERIFY") && nextKind==7 && groupTick==tick && !proofEffects){proofAdd(8,p,n);proofEffects=1;}}
static void wr(unsigned char *p,unsigned x){unsigned i;for(i=0;i<4;i++)p[i]=x>>(8*i);}
void Port_CheckpointContinuationObserve(unsigned tick){observerTick=tick;}
int Port_CheckpointContinuationObserving(unsigned tick){return observerTick==tick && tick!=0;}
int Port_CheckpointContinuationEnd(void){const char *s=getenv("BT3_CHECKPOINT_CONTINUE_UNTIL");long n=s?strtol(s,NULL,10):120;return getenv("BT3_CHECKPOINT_DISC_BUILD_TEST") && n>=120 && (n<=1200 || (n==1800 && getenv("BT3_CHECKPOINT_LONG_RECOVERY_TEST")) || ((n==2100 || n==2400 || n==3000 || n==3600 || n==4800) && getenv("BT3_CHECKPOINT_STREAM_RECOVERY_TEST")))?(int)n:120;}
/* Keep canonical admission samples running after the diagnostic trace ends.
   Only the bounded network proof ring is needed by the standalone preview. */
static int live_preview(void){
 return getenv("BT3_PERSISTENT_FFA") && getenv("BT3_LOCAL_RELAY_DEMO") && getenv("BT3_CHECKPOINT_AUTO_VERIFY");
}
int Port_CheckpointContinuationSample(unsigned tick){unsigned end=Port_CheckpointContinuationEnd();
 if(live_preview())return tick>=31 && (tick<=90 || tick%30==0);
 return getenv("BT3_CHECKPOINT_BOUNDARY_ONLY")?tick>=31 && tick<=end && (tick<=90 || (end==4800 && ((tick>=3945 && tick<=3970) || (tick>=4043 && tick<=4055) || (tick>=4223 && tick<=4235) || (tick>=4125 && tick<=4150))) || tick%30==0 || tick==end):end>120 && tick>120 && tick<=end && (tick<=180 || tick%30==0 || tick==end);}
int Port_CheckpointContinuationBegin(unsigned map,unsigned count){
 const char *s=getenv("BT3_CHECKPOINT_CONTINUATION_OUT");FILE *f;if(Port_CheckpointContinuationEnd()==120 && !getenv("BT3_CHECKPOINT_BOUNDARY_ONLY"))return 1;
 if(!s || strlen(s)>=sizeof(path) || !count || count>15 || map>=65536)return 0;
 if(begun)return stage==map && actors==count && !strcmp(path,s);
 strcpy(path,s);stage=map;actors=count;total=0;nextKind=1;f=fopen(path,"wb");if(!f)return 0;if(fclose(f))return 0;begun=1;return 1;
}
int TcContinuation_Record(unsigned kind,unsigned tick,const unsigned char *p,size_t bytes){
 unsigned char h[40]={0};unsigned long long build=TagNet_BuildIdentity();FILE *f;int ok;
 if(!begun || !Port_CheckpointContinuationSample(tick) || kind!=nextKind || !p || !bytes || bytes>4u*1024u*1024u || total>(Port_CheckpointContinuationEnd()==4800?352u:Port_CheckpointContinuationEnd()==3600?192u:Port_CheckpointContinuationEnd()>=2100?160u:Port_CheckpointContinuationEnd()>1200?128u:96u)*1024u*1024u-(40+bytes))return 0;
 if(kind==1){groupTick=tick;proofHash=UINT64_C(14695981039346656037);proofEffects=0;}else if(groupTick!=tick)return 0;
 memcpy(h,"TCTAIL01",8);wr(h+8,40+bytes);wr(h+12,kind);wr(h+16,tick);wr(h+20,actors);wr(h+24,build);wr(h+28,build>>32);wr(h+32,stage);wr(h+36,getenv("BT3_CHECKPOINT_BOUNDARY_ONLY")?1:0);
 /* Optional bounded late-join trace, never enabled by the preview. */
 if(!live_preview() || (getenv("BT3_FFA_TRACE_JOIN") && tick>=4400 && tick<=9200 &&
    total+40+bytes<=64u*1024u*1024u)){f=fopen(path,"ab");if(!f)return 0;ok=fwrite(h,1,40,f)==40 && fwrite(p,1,bytes,f)==bytes;if(fclose(f))ok=0;if(!ok)return 0;total+=40+bytes;}
 if(getenv("BT3_CHECKPOINT_AUTO_VERIFY")){proofAdd(kind,p,bytes);if(kind==7 && proofEffects)TagNet_CheckpointProofRecord(proofHash);}
 TcCurrent_Record(kind,tick,p,bytes,stage,actors);nextKind=kind==7?1:kind+1;
 if(kind==7 && tick==(unsigned)Port_CheckpointContinuationEnd())fprintf(stderr,"checkpoint continuation: CAPTURE PASS through=%u; seven canonical groups; bytes=%u (offline comparison required)\n",tick,(unsigned)total);
 return 1;
}
int Port_CheckpointContinuationRng(unsigned tick,unsigned address){TcRng s;const unsigned char *p=address?Port_Ptr(address):NULL;return p && TcRng_Decode(p,TC_RNG_BYTES,&s) && TcContinuation_Record(7,tick,p,TC_RNG_BYTES);}
