#include "../../include/tag_checkpoint_snapshot.h"
#include "../../include/tag_checkpoint_rng.h"
#include <stdlib.h>
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t rd64(const unsigned char *p){return rd(p)|((uint64_t)rd(p+4)<<32);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static void wr64(unsigned char *p,uint64_t x){wr(p,x);wr(p+4,x>>32);}
static uint64_t sum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
int TcSnapshot_Legacy(const TcCombinedPart raw[9],const TcCombinedContext *c,unsigned char **out,size_t *written,TcCombinedPart views[9]){
 unsigned char *work[5]={0},*core=NULL,*outer=NULL;TcCombinedPart trace[5],parts[5],checked[9];size_t coreBytes=184,outerBytes,i,j,n,header,steps,at;int ok=0;
 if(!raw || !c || !out || !written || !views || c->tick!=30 || !c->actors || c->actors>15)return 0;
 for(i=0;i<9;i++)if(!raw[i].data || raw[i].bytes<32 || raw[i].bytes>TC_COMBINED_MAX)return 0;
 if(raw[0].bytes<TC_RNG_BYTES)return 0;
 for(i=0;i<5;i++){
  header=i==0?32:i==4?112:24;steps=i==0 || i==1?9:10;
  if(raw[i].bytes>(TC_COMBINED_MAX-header-(i==4?TC_RNG_BYTES:0))/steps)goto done;
  n=header+steps*raw[i].bytes+(i==4?TC_RNG_BYTES:0);if(n>TC_COMBINED_MAX-coreBytes)goto done;
  work[i]=calloc(n,1);if(!work[i])goto done;trace[i]=(TcCombinedPart){work[i],n};coreBytes+=n;
  memcpy(work[i],i==0?"TCDB0001":i==1?"TCAJ0002":i==2?"TCRJ0001":i==3?"TCSJ0001":"TCRF0002",8);wr64(work[i]+16,c->build);
  if(i==0){wr(work[i]+8,n);wr(work[i]+12,rd(raw[0].data+12));wr(work[i]+24,raw[i].bytes);wr(work[i]+28,steps);}
  else if(i==4){wr(work[i]+8,n);wr(work[i]+12,steps);wr(work[i]+24,header);for(j=0;j<steps;j++){wr(work[i]+32+8*j,header+j*raw[i].bytes);wr(work[i]+36+8*j,raw[i].bytes);}memcpy(work[i]+n-TC_RNG_BYTES,raw[0].data+raw[0].bytes-TC_RNG_BYTES,TC_RNG_BYTES);}
  else{wr(work[i]+8,raw[i].bytes);wr(work[i]+12,steps);}
  for(j=0;j<steps;j++)memcpy(work[i]+header+j*raw[i].bytes,raw[i].data,raw[i].bytes);
 }
 core=malloc(coreBytes);if(!core || !TcCombined_Encode(trace,c,core,coreBytes,&at) || at!=coreBytes)goto done;
 outerBytes=184+coreBytes;parts[0]=(TcCombinedPart){core,coreBytes};
 for(i=1;i<5;i++){parts[i]=raw[i+4];if(parts[i].bytes>TC_COMBINED_MAX-outerBytes)goto done;outerBytes+=parts[i].bytes;}
 outer=malloc(outerBytes);if(!outer || !TcBattleArchive_Encode(parts,c,outer,outerBytes,&at) || at!=outerBytes || !TcBattleArchive_Inspect(outer,outerBytes,c,checked))goto done;
 *out=outer;*written=outerBytes;memcpy(views,checked,sizeof(checked));outer=NULL;ok=1;
 done:for(i=0;i<5;i++)free(work[i]);free(core);free(outer);return ok;
}
static unsigned source_tick(const unsigned char *p,size_t bytes){
 unsigned version,tick;if(!p || bytes<280 || memcmp(p,"TCBND001",8) || rd(p+8)!=bytes)return 0;
 version=rd(p+40);tick=rd(p+44);
 return version==1 && !tick?30:version==2 && tick>=31 && tick<=900?tick:0;
}
unsigned TcSnapshot_SourceTick(const unsigned char *p,size_t bytes){TcCombinedContext c;TcCombinedPart raw[9];unsigned tick=source_tick(p,bytes);if(!tick)return 0;
 c=(TcCombinedContext){rd64(p+16),rd(p+24),rd(p+28),rd(p+32)};
 return TcSnapshot_Inspect(p,bytes,&c,raw)?tick:0;
}
static int valid(const TcCombinedPart raw[9],const TcCombinedContext *c){unsigned char *legacy=NULL;size_t bytes;TcCombinedPart views[9];int ok=TcSnapshot_Legacy(raw,c,&legacy,&bytes,views);free(legacy);return ok;}
int TcSnapshot_Inspect(const unsigned char *p,size_t bytes,const TcCombinedContext *c,TcCombinedPart out[9]){
 TcCombinedPart raw[9];size_t at=280;unsigned i;
 if(!p || !c || !out || bytes<at || bytes>TC_COMBINED_MAX || memcmp(p,"TCBND001",8) || rd(p+8)!=bytes || rd(p+12)!=9 || rd64(p+16)!=c->build || rd(p+24)!=c->stage || rd(p+28)!=c->actors || rd(p+32)!=c->tick || rd(p+36)!=511 || !source_tick(p,bytes))return 0;
 for(i=48;i<64;i++)if(p[i])return 0;
 for(i=0;i<9;i++){const unsigned char *d=p+64+24*i;size_t n=rd(d+4);if(rd(d)!=i+1 || rd(d+8)!=at || rd(d+12) || n>bytes-at || rd64(d+16)!=sum(p+at,n))return 0;raw[i]=(TcCombinedPart){p+at,n};at+=n;}
 if(at!=bytes || !valid(raw,c))return 0;memcpy(out,raw,sizeof(raw));return 1;
}
int TcSnapshot_Encode(const TcCombinedPart raw[9],const TcCombinedContext *c,unsigned char *p,size_t capacity,size_t *written){
 size_t at=280;unsigned i;
 if(!raw || !c || !p || !written || capacity<at || !valid(raw,c))return 0;
 for(i=0;i<9;i++){if(raw[i].bytes>TC_COMBINED_MAX-at || raw[i].bytes>capacity-at)return 0;at+=raw[i].bytes;}
 memset(p,0,280);memcpy(p,"TCBND001",8);wr(p+8,at);wr(p+12,9);wr64(p+16,c->build);wr(p+24,c->stage);wr(p+28,c->actors);wr(p+32,c->tick);wr(p+36,511);wr(p+40,1);at=280;
 for(i=0;i<9;i++){unsigned char *d=p+64+24*i;wr(d,i+1);wr(d+4,raw[i].bytes);wr(d+8,at);wr64(d+16,sum(raw[i].data,raw[i].bytes));memcpy(p+at,raw[i].data,raw[i].bytes);at+=raw[i].bytes;}
 *written=at;return 1;
}
int TcSnapshot_EncodeCurrent(const TcCombinedPart raw[9],const TcCombinedContext *c,unsigned tick,unsigned char *p,size_t capacity,size_t *written){
 if(tick<31 || tick>900)return 0;
 if(!TcSnapshot_Encode(raw,c,p,capacity,written))return 0;
 wr(p+40,2);wr(p+44,tick);return 1;
}
int TcSnapshot_FromArchive(const unsigned char *p,size_t bytes,const TcCombinedContext *c,unsigned char *out,size_t capacity,size_t *written){
 TcCombinedPart views[9],raw[9];unsigned i;if(!TcBattleArchive_Inspect(p,bytes,c,views))return 0;memcpy(raw,views,sizeof(raw));
 raw[0]=(TcCombinedPart){views[0].data+32,rd(views[0].data+24)};
 for(i=1;i<4;i++)raw[i]=(TcCombinedPart){views[i].data+24,rd(views[i].data+8)};
 raw[4]=(TcCombinedPart){views[4].data+rd(views[4].data+32),rd(views[4].data+36)};
 return TcSnapshot_Encode(raw,c,out,capacity,written);
}
