#include "../../include/tag_checkpoint_battle_archive.h"
#include "../../include/tag_checkpoint_emitter_bundle.h"
#include "../../include/tag_checkpoint_charge_graph.h"
#include "../../include/tag_checkpoint_control.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t rd64(const unsigned char *p){return rd(p)|((uint64_t)rd(p+4)<<32);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static void wr64(unsigned char *p,uint64_t x){wr(p,x);wr(p+4,x>>32);}
static uint64_t checksum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int nested(const TcCombinedPart *part,const TcCombinedContext *c,TcCombinedPart *view){
 TcEmitterResources keys;TcEmitterBundle bundle;TcChargeGraph graph;TcControl control;
 TcEmitterBundleContext ec={{(uint32_t)c->build,(uint32_t)(c->build>>32)},c->stage,c->actors,{c->tick,0}};
 TcChargeContext gc={{(uint32_t)c->build,(uint32_t)(c->build>>32)},c->stage,c->actors,{c->tick,0}};
 const unsigned char *p;uint32_t chara[15],costume[15],member[15];size_t at;unsigned i,j;
 if(!TcCombined_Inspect(part[0].data,part[0].bytes,c,view))return 0;
 p=part[1].data;
 if(!p || part[1].bytes<64 || memcmp(p,"TCERTR01",8) || rd(p+8)!=part[1].bytes || rd64(p+16)!=c->build || rd(p+24)!=c->stage || rd(p+28)!=c->actors || !TcEmitterResources_Decode(p+32,part[1].bytes-32,&keys) || keys.count!=rd(p+12))return 0;
 if(!TcEmitterBundle_Decode(part[2].data,part[2].bytes,&ec,&bundle) || !TcChargeGraph_Decode(part[3].data,part[3].bytes,&gc,&graph) || keys.count!=bundle.count || graph.emitters!=bundle.count)return 0;
 /* The core inspector has already validated every roster record and length.
    Build identities from its initial actor group, never native addresses. */
 p=view[4].data+rd(view[4].data+32);at=32;
 for(i=0;i<c->actors;i++){chara[i]=rd(p+at+4);costume[i]=rd(p+at+8);member[i]=rd(p+at+12);at+=rd(p+at+24);}
 if(!TcControl_Decode(part[4].data,part[4].bytes,c,&control))return 0;
 for(i=0;i<c->actors;i++)if(control.row[i][1]!=chara[i] || control.row[i][2]!=costume[i] || control.row[i][3]!=member[i])return 0;
 for(i=0;i<bundle.count;i++){
  const TcEmitterResource *k=&bundle.emitter[i].resource;
  if(k->manager!=3 || memcmp(keys.key+i,k,sizeof(*k)) || k->actor>=c->actors || k->chara!=chara[k->actor] || k->costume!=costume[k->actor])return 0;
 }
 for(i=0;i<graph.parents;i++){
  const TcChargeParent *parent=graph.parent+i;
  if(parent->actor>=c->actors || parent->chara!=chara[parent->actor] || parent->costume!=costume[parent->actor])return 0;
  for(j=0;j<80;j++)if(parent->handle[j] && parent->handle[j]<=60){
   const TcEmitterResource *k=&bundle.emitter[parent->handle[j]-1].resource;
   if(k->actor!=parent->actor || k->chara!=parent->chara || k->costume!=parent->costume)return 0;
  }
 }
 /* Constructors consume RNG; all initial sections must agree on the state
    that will be reinstated after local resource reconstruction. */
 p=view[0].data+32+rd(view[0].data+24)-TC_RNG_BYTES;
 if(memcmp(bundle.rng,p,TC_RNG_BYTES))return 0;
 for(i=0;i<3;i++)view[5+i]=part[1+i];view[8]=part[4];return 1;
}
int TcBattleArchive_Inspect(const unsigned char *p,size_t bytes,const TcCombinedContext *c,TcCombinedPart out[9]){
 TcCombinedPart parts[5],view[9];size_t at=184;unsigned i;
 if(!p || !c || !out || bytes<at || bytes>TC_COMBINED_MAX || memcmp(p,"TCBTTL02",8) || rd(p+8)!=bytes || rd(p+12)!=5 || rd64(p+16)!=c->build || rd(p+24)!=c->stage || rd(p+28)!=c->actors || rd(p+32)!=c->tick || rd(p+36)!=511 || rd(p+40)!=2 || !c->actors || c->actors>15 || c->tick!=30)return 0;
 for(i=44;i<64;i++)if(p[i])return 0;
 for(i=0;i<5;i++){
  const unsigned char *d=p+64+24*i;size_t n=rd(d+4);
  if(rd(d)!=i+1 || rd(d+8)!=at || rd(d+12) || n>bytes-at || rd64(d+16)!=checksum(p+at,n))return 0;
  parts[i]=(TcCombinedPart){p+at,n};at+=n;
 }
 if(at!=bytes || !nested(parts,c,view))return 0;memcpy(out,view,sizeof(view));return 1;
}
int TcBattleArchive_Encode(const TcCombinedPart parts[5],const TcCombinedContext *c,unsigned char *p,size_t capacity,size_t *written){
 size_t at=184;TcCombinedPart checked[9];unsigned i;
 if(!parts || !c || !p || !written || capacity<at)return 0;
 for(i=0;i<5;i++)if(!parts[i].data || parts[i].bytes>TC_COMBINED_MAX-at || (at+=parts[i].bytes)>capacity)return 0;
 memset(p,0,184);memcpy(p,"TCBTTL02",8);wr(p+8,at);wr(p+12,5);wr64(p+16,c->build);wr(p+24,c->stage);wr(p+28,c->actors);wr(p+32,c->tick);wr(p+36,511);wr(p+40,2);at=184;
 for(i=0;i<5;i++){unsigned char *d=p+64+24*i;wr(d,i+1);wr(d+4,parts[i].bytes);wr(d+8,at);wr64(d+16,checksum(parts[i].data,parts[i].bytes));memcpy(p+at,parts[i].data,parts[i].bytes);at+=parts[i].bytes;}
 if(!TcBattleArchive_Inspect(p,at,c,checked))return 0;*written=at;return 1;
}
