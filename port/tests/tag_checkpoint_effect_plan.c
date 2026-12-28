#include "tag_checkpoint_effect_plan.h"
#include "tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static TcChargeGraph graph,decoded,prior;static TcEmitterBundle bundle;static TcImpactPool pool;
static unsigned char packet[TC_EFFECT_PLAN_MAX],cg[TC_CG_MAX];static TcCombinedPart views[3],oldViews[3];
int main(void){TcEffectContext c={{0x12345678,2,2,100},{3,3},{0,0}},wrong;TcRng rng={0};TcChargeContext gc={{0x12345678,0},2,2,{100,0}};unsigned i;size_t n,z;uint64_t mask=0;
 graph.parents=1;graph.emitters=2;graph.parent[0].chara=3;graph.parent[0].hash[0]=1;graph.parent[0].handle[0]=1;
 bundle.count=bundle.particles.emitters=2;for(i=0;i<60;i++)bundle.particles.head[i]=bundle.particles.tail[i]=TC_PARTICLES_NONE;
 for(i=0;i<500;i++)bundle.particles.particle[i].next=bundle.particles.particle[i].prev=TC_PARTICLES_NONE;
 rng.vu0=0x3f800000;assert(TcRng_Encode(&rng,bundle.rng,TC_RNG_BYTES));
 for(i=0;i<2;i++){bundle.emitter[i].resource.actor=i;bundle.emitter[i].resource.chara=3;bundle.emitter[i].resource.manager=i?TC_EMITTER_IMPACT_BASE+7:3;bundle.emitter[i].resource.hash[0]=1;bundle.emitter[i].word[110]=1;bundle.emitter[i].word[36]=0x3f800000;}
 pool.count=1;pool.group[1]=1;for(i=0;i<30;i++)pool.order[i]=i;
 pool.parent[0].actor=1;pool.parent[0].set=7;pool.parent[0].group=1;pool.parent[0].id=1;pool.parent[0].hash[0]=1;pool.parent[0].handle[0]=2;
 assert(TcEffectPlan_Validate(&graph,&bundle,&pool,&c,&mask) && mask==2);
 assert(!TcChargeGraph_Valid(&graph) && TcChargeGraph_ValidExternal(&graph,2));
 assert(TcChargeGraph_EncodeExternal(&graph,&gc,2,cg,sizeof(cg),&z));
 memset(&decoded,0xa5,sizeof(decoded));prior=decoded;
 assert(!TcChargeGraph_Decode(cg,z,&gc,&decoded) && !memcmp(&decoded,&prior,sizeof(decoded)));
 assert(TcChargeGraph_DecodeExternal(cg,z,&gc,&decoded,&mask) && mask==2 && !memcmp(&graph,&decoded,sizeof(graph)));
 assert(TcEffectPlan_Encode(&graph,&bundle,&pool,&c,packet,sizeof(packet),&n) && TcEffectPlan_Inspect(packet,n,&c,views));
 memcpy(oldViews,views,sizeof(views));for(i=0;i<136;i++){packet[i]^=1;assert(!TcEffectPlan_Inspect(packet,n,&c,views) && !memcmp(oldViews,views,sizeof(views)));packet[i]^=1;}
 packet[n-1]^=1;assert(!TcEffectPlan_Inspect(packet,n,&c,views));packet[n-1]^=1;
 wrong=c;wrong.core.build++;assert(!TcEffectPlan_Inspect(packet,n,&wrong,views));wrong=c;wrong.core.tick++;assert(!TcEffectPlan_Inspect(packet,n,&wrong,views));
 pool.parent[0].handle[0]=1;assert(!TcEffectPlan_Validate(&graph,&bundle,&pool,&c,&mask));pool.parent[0].handle[0]=0;assert(!TcEffectPlan_Validate(&graph,&bundle,&pool,&c,&mask));pool.parent[0].handle[0]=61;assert(!TcEffectPlan_Validate(&graph,&bundle,&pool,&c,&mask));pool.parent[0].handle[0]=2;
 bundle.emitter[1].resource.manager++;assert(!TcEffectPlan_Validate(&graph,&bundle,&pool,&c,&mask));bundle.emitter[1].resource.manager--;
 wrong=c;wrong.chara[1]++;assert(!TcEffectPlan_Validate(&graph,&bundle,&pool,&wrong,&mask));
 puts("PASS combined effect plan: mixed charge/impact ownership, shared pool, legacy graph rejection, context binding, duplicate/orphan/type/resource rejection and atomic view exposure");return 0;
}
