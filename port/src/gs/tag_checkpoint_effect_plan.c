#include "../../include/tag_checkpoint_effect_plan.h"
#include "../../include/tag_checkpoint_rng.h"
#include <stdlib.h>
#include <string.h>
static uint32_t rd(const unsigned char *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint64_t rd64(const unsigned char *p){return rd(p)|((uint64_t)rd(p+4)<<32);}
static void wr(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=x>>(8*i);}
static void wr64(unsigned char *p,uint64_t x){wr(p,x);wr(p+4,x>>32);}
static uint64_t sum(const unsigned char *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);size_t i;for(i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static int context(const TcEffectContext *c){return c && c->core.build && c->core.actors && c->core.actors<=15 && c->core.stage<65536;}
int TcEffectPlan_Validate(const TcChargeGraph *g,const TcEmitterBundle *e,const TcImpactPool *pool,const TcEffectContext *c,uint64_t *mask){
 uint64_t external=0;unsigned i,j;TcRng rng;
 if(!g || !e || !mask || !context(c) || !TcImpactPool_Valid(pool) || e->count>60 || e->particles.emitters!=e->count || g->emitters!=e->count || !TcParticles_Validate(&e->particles) || !TcRng_Decode(e->rng,TC_RNG_BYTES,&rng))return 0;
 for(i=0;i<e->count;i++){const TcEmitterResource *k=&e->emitter[i].resource;if(!TcEmitter_Valid(e->emitter+i) || (e->emitter[i].word[110]&4) || k->actor>=c->core.actors || k->chara!=c->chara[k->actor] || k->costume!=c->costume[k->actor])return 0;}
 for(i=0;i<pool->count;i++){
  const TcImpact *p=pool->parent+i;if(p->actor>=c->core.actors)return 0;
  for(j=0;j<80;j++)if(p->handle[j]){
   unsigned id=p->handle[j]-1;const TcEmitterResource *k;
   /* Sprite/bill transfer ownership is not integrated yet. Never drop it. */
   if(id>=e->count)return 0;k=&e->emitter[id].resource;
   if(k->actor!=p->actor || k->manager!=TC_EMITTER_IMPACT_BASE+p->set)return 0;
   external|=UINT64_C(1)<<id;
  }
 }
 if(!TcChargeGraph_ValidExternal(g,external))return 0;
 for(i=0;i<g->parents;i++){
  const TcChargeParent *p=g->parent+i;if(p->actor>=c->core.actors || p->chara!=c->chara[p->actor] || p->costume!=c->costume[p->actor])return 0;
  for(j=0;j<80;j++)if(p->handle[j] && p->handle[j]<=60){
   const TcEmitterResource *k=&e->emitter[p->handle[j]-1].resource;if(k->manager!=3 || k->actor!=p->actor)return 0;
  }
 }
 *mask=external;return 1;
}
int TcEffectPlan_Encode(const TcChargeGraph *g,const TcEmitterBundle *e,const TcImpactPool *pool,const TcEffectContext *c,unsigned char *out,size_t capacity,size_t *written){
 unsigned char *p;size_t sizes[3],at=136;uint64_t mask;unsigned i;TcChargeContext gc;TcEmitterBundleContext ec;
 if(!out || !written || !TcEffectPlan_Validate(g,e,pool,c,&mask))return 0;
 p=malloc(TC_EFFECT_PLAN_MAX);if(!p)return 0;memset(p,0,136);
 gc=(TcChargeContext){{c->core.build,c->core.build>>32},c->core.stage,c->core.actors,{c->core.tick,0}};
 ec=(TcEmitterBundleContext){{c->core.build,c->core.build>>32},c->core.stage,c->core.actors,{c->core.tick,0}};
 if(!TcChargeGraph_EncodeExternal(g,&gc,mask,p+at,TC_CG_MAX,&sizes[0]))goto fail;at+=sizes[0];
 if(!TcEmitterBundle_Encode(e,&ec,p+at,TC_EMITTER_BUNDLE_MAX,&sizes[1]))goto fail;at+=sizes[1];
 if(!TcImpactPool_Encode(pool,p+at,TC_IMPACT_POOL_MAX,&sizes[2]))goto fail;at+=sizes[2];if(at>capacity)goto fail;
 memcpy(p,"TCEFFP01",8);wr(p+8,at);wr(p+12,3);wr64(p+16,c->core.build);wr(p+24,c->core.stage);wr(p+28,c->core.actors);wr(p+32,c->core.tick);wr(p+36,1);
 at=136;for(i=0;i<3;i++){unsigned char *d=p+64+24*i;wr(d,i+1);wr(d+4,sizes[i]);wr(d+8,at);wr64(d+16,sum(p+at,sizes[i]));at+=sizes[i];}
 memcpy(out,p,at);*written=at;free(p);return 1;
 fail:free(p);return 0;
}
int TcEffectPlan_Inspect(const unsigned char *p,size_t bytes,const TcEffectContext *c,TcCombinedPart out[3]){
 TcCombinedPart part[3];TcChargeGraph g;TcEmitterBundle e;TcImpactPool pool;TcChargeContext gc;TcEmitterBundleContext ec;uint64_t stored,mask;unsigned i;size_t at=136,n;
 if(!p || !out || !context(c) || bytes<136 || bytes>TC_EFFECT_PLAN_MAX || memcmp(p,"TCEFFP01",8) || rd(p+8)!=bytes || rd(p+12)!=3 || rd64(p+16)!=c->core.build || rd(p+24)!=c->core.stage || rd(p+28)!=c->core.actors || rd(p+32)!=c->core.tick || rd(p+36)!=1)return 0;
 for(i=40;i<64;i++)if(p[i])return 0;
 for(i=0;i<3;i++){const unsigned char *d=p+64+24*i;n=rd(d+4);if(rd(d)!=i+1 || rd(d+8)!=at || rd(d+12) || n>bytes-at || rd64(d+16)!=sum(p+at,n))return 0;part[i]=(TcCombinedPart){p+at,n};at+=n;}
 if(at!=bytes)return 0;
 gc=(TcChargeContext){{c->core.build,c->core.build>>32},c->core.stage,c->core.actors,{c->core.tick,0}};
 ec=(TcEmitterBundleContext){{c->core.build,c->core.build>>32},c->core.stage,c->core.actors,{c->core.tick,0}};
 if(!TcChargeGraph_DecodeExternal(part[0].data,part[0].bytes,&gc,&g,&stored) || !TcEmitterBundle_Decode(part[1].data,part[1].bytes,&ec,&e) || !TcImpactPool_Decode(part[2].data,part[2].bytes,&pool) || !TcEffectPlan_Validate(&g,&e,&pool,c,&mask) || mask!=stored)return 0;
 memcpy(out,part,sizeof(part));return 1;
}
