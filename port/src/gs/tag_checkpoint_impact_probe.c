#include "../../include/tag_checkpoint_battle_audit.h"
#include "../../include/tag_checkpoint_impact.h"
#include "../../include/tag_checkpoint_impact_pool.h"
#include <stdlib.h>
#include "../port_addr.h"
#include <stdio.h>
#include <string.h>
int Port_CheckpointImpactInspect(unsigned task,unsigned work,unsigned actor,unsigned set,unsigned setAddress,unsigned cls,unsigned children,unsigned hash){
 TcImpactBinding b;TcImpact source,decoded;unsigned i,em=0,spr=0,bill=0;unsigned char packet[TC_IMPACT_PACKET];
 if(!task || !work || !children || !hash)return 0;
 memset(&b,0,sizeof(b));b.actor=actor;b.set=set;b.setAddress=setAddress;b.workAddress=work;b.classAddress=cls;b.task=Port_Ptr(task);b.work=Port_Ptr(work);b.taskBytes=0x40;b.workBytes=0x560;
 memcpy(b.child,Port_Ptr(children),sizeof(b.child));memcpy(b.hash,Port_Ptr(hash),8);
 if(!TcImpact_Capture(&b,&source))return 0;
 if(!TcImpact_Encode(&source,packet,sizeof(packet)) || !TcImpact_Decode(packet,sizeof(packet),&decoded) || memcmp(&source,&decoded,sizeof(source)))return 0;
 for(i=0;i<80;i++)if(source.handle[i]){if(source.handle[i]<=60)em++;else if(source.handle[i]<=92)spr++;else bill++;}
 fprintf(stderr,"checkpoint impact parent payload: actor=%u set=%u emitters=%u sprites=%u bills=%u; explicit local child IDs\n",source.actor,source.set,em,spr,bill);return 1;
}
void Port_CheckpointImpactReport(unsigned ok,unsigned stage,unsigned parents){fprintf(stderr,"checkpoint impact parents: %s stage=%u captured=%u; numeric/child codecs only, no apply/publication\n",ok?"PASS":"UNSUPPORTED",stage,parents);}

int Port_CheckpointImpactRestoreEnabled(void){return getenv("BT3_CHECKPOINT_IMPACT_RESTORE_TEST") || getenv("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST");}
static int bound(unsigned task,unsigned work,unsigned setAddress,unsigned cls,unsigned children,const TcImpact *s,TcImpactBinding *b){
 if(!task || !work || !children || !s)return 0;
 memset(b,0,sizeof(*b));b->actor=s->actor;b->set=s->set;b->setAddress=setAddress;b->workAddress=work;b->classAddress=cls;b->task=Port_Ptr(task);b->work=Port_Ptr(work);b->taskBytes=64;b->workBytes=0x560;
 memcpy(b->child,Port_Ptr(children),sizeof(b->child));memcpy(b->hash,s->hash,8);return 1;
}
int Port_CheckpointImpactCapture(unsigned task,unsigned work,unsigned actor,unsigned set,unsigned setAddress,unsigned cls,unsigned children,unsigned fingerprint,unsigned out){
 TcImpactBinding b;TcImpact meta;if(!out || !fingerprint)return 0;
 memset(&meta,0,sizeof(meta));meta.actor=actor;meta.set=set;memcpy(meta.hash,Port_Ptr(fingerprint),8);
 return bound(task,work,setAddress,cls,children,&meta,&b) && TcImpact_Capture(&b,Port_Ptr(out));
}
int Port_CheckpointImpactApply(unsigned state,unsigned task,unsigned work,unsigned setAddress,unsigned cls,unsigned children){
 TcImpactBinding b;const TcImpact *s=state?Port_Ptr(state):NULL;
 return Port_CheckpointImpactRestoreEnabled() && bound(task,work,setAddress,cls,children,s,&b) && TcImpact_Apply(s,&b);
}
int Port_CheckpointImpactPoolValid(unsigned address){
 return address && TcImpactPool_Valid(Port_Ptr(address));
}
int Port_CheckpointImpactPoolEqual(unsigned a,unsigned b){return a && b && !memcmp(Port_Ptr(a),Port_Ptr(b),sizeof(TcImpactPool));}
void Port_CheckpointImpactRestoreReport(unsigned ok,unsigned count,unsigned stage){
 fprintf(stderr,"checkpoint impact native pool: %s parents=%u stage=%u; native constructors, relocated slots, failure rollback; children already local, no combined apply\n",ok?"PASS":"FAIL",count,stage);
}

#include "../../include/tag_checkpoint_effect_plan.h"
extern unsigned long long TagNet_BuildIdentity(void);
extern unsigned Port_CheckpointEffectFrame(void);
int Port_CheckpointEffectPlanEnabled(void){return getenv("BT3_CHECKPOINT_EFFECT_PLAN_TEST")!=NULL;}
int Port_CheckpointEffectPlanInspect(unsigned graph,unsigned emitters,unsigned impacts,unsigned stage,unsigned actors,unsigned ids){
 TcEffectContext c;const unsigned *identities;unsigned i;unsigned char *p;size_t bytes;TcCombinedPart views[3];int ok;
 if(!Port_CheckpointEffectPlanEnabled() || !graph || !emitters || !impacts || !ids || !actors || actors>15)return 0;
 memset(&c,0,sizeof(c));c.core=(TcCombinedContext){TagNet_BuildIdentity(),stage,actors,Port_CheckpointEffectFrame()};
 identities=Port_Ptr(ids);for(i=0;i<actors;i++){c.chara[i]=identities[2*i];c.costume[i]=identities[2*i+1];}
 p=malloc(TC_EFFECT_PLAN_MAX);if(!p)return 0;
 ok=TcEffectPlan_Encode(Port_Ptr(graph),Port_Ptr(emitters),Port_Ptr(impacts),&c,p,TC_EFFECT_PLAN_MAX,&bytes) && TcEffectPlan_Inspect(p,bytes,&c,views);
 if(ok)fprintf(stderr,"checkpoint combined effects: PASS impacts=%u charging=%u emitters=%u frame=%u bytes=%u; one boundary, resource/ownership verified, no combined apply\n",((TcImpactPool *)Port_Ptr(impacts))->count,((TcChargeGraph *)Port_Ptr(graph))->parents,((TcEmitterBundle *)Port_Ptr(emitters))->count,c.core.tick,(unsigned)bytes);
 if(ok)ok=TcBattleAudit_Record(6,p,bytes);
 free(p);return ok;
}
void Port_CheckpointEffectPlanReport(unsigned ok,unsigned stage){if(!ok)fprintf(stderr,"checkpoint combined effects: UNSUPPORTED stage=%u; previous supported state retained\n",stage);}

int Port_CheckpointCombinedImpactEnabled(void){return getenv("BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST")!=NULL;}
int Port_CheckpointEffectPlanDecode(unsigned graph,unsigned emitters,unsigned impacts,unsigned stage,unsigned actors,unsigned ids,unsigned outGraph,unsigned outBundle,unsigned outPool){
 typedef struct Decoded {TcChargeGraph g;TcEmitterBundle e;TcImpactPool p;} Decoded;
 Decoded *d=NULL;unsigned char *packet=NULL;TcEffectContext c;TcChargeContext gc;TcEmitterBundleContext ec;
 TcCombinedPart views[3];const unsigned *id;unsigned i;size_t bytes;uint64_t mask;int ok=0;
 if(!Port_CheckpointCombinedImpactEnabled() || !graph || !emitters || !impacts || !ids || !outGraph || !outBundle || !outPool || !actors || actors>15)return 0;
 memset(&c,0,sizeof(c));c.core=(TcCombinedContext){TagNet_BuildIdentity(),stage,actors,Port_CheckpointEffectFrame()};id=Port_Ptr(ids);
 for(i=0;i<actors;i++){c.chara[i]=id[2*i];c.costume[i]=id[2*i+1];}
 d=malloc(sizeof(*d));packet=malloc(TC_EFFECT_PLAN_MAX);if(!d || !packet)goto done;
 gc=(TcChargeContext){{c.core.build,c.core.build>>32},stage,actors,{c.core.tick,0}};
 ec=(TcEmitterBundleContext){{c.core.build,c.core.build>>32},stage,actors,{c.core.tick,0}};
 if(!TcEffectPlan_Encode(Port_Ptr(graph),Port_Ptr(emitters),Port_Ptr(impacts),&c,packet,TC_EFFECT_PLAN_MAX,&bytes) ||
    !TcEffectPlan_Inspect(packet,bytes,&c,views) ||
    !TcChargeGraph_DecodeExternal(views[0].data,views[0].bytes,&gc,&d->g,&mask) ||
    !TcEmitterBundle_Decode(views[1].data,views[1].bytes,&ec,&d->e) ||
    !TcImpactPool_Decode(views[2].data,views[2].bytes,&d->p))goto done;
 memcpy(Port_Ptr(outGraph),&d->g,sizeof(d->g));memcpy(Port_Ptr(outBundle),&d->e,sizeof(d->e));memcpy(Port_Ptr(outPool),&d->p,sizeof(d->p));ok=1;
 done:free(packet);free(d);return ok;
}
int Port_CheckpointCombinedImpactValid(unsigned graph,unsigned bundle,unsigned pool){
 const TcChargeGraph *g=graph?Port_Ptr(graph):NULL;const TcEmitterBundle *e=bundle?Port_Ptr(bundle):NULL;const TcImpactPool *p=pool?Port_Ptr(pool):NULL;uint64_t mask=0;unsigned i,j;
 if(!Port_CheckpointCombinedImpactEnabled() || !g || !e || !p || g->parents || g->leaves || e->count>60 || g->emitters!=e->count || !TcImpactPool_Valid(p) || e->particles.emitters!=e->count || !TcParticles_Validate(&e->particles))return 0;
 for(i=0;i<p->count;i++)for(j=0;j<80;j++)if(p->parent[i].handle[j]){
  unsigned id=p->parent[i].handle[j]-1;
  if(id>=e->count || e->emitter[id].resource.actor!=p->parent[i].actor || e->emitter[id].resource.manager!=TC_EMITTER_IMPACT_BASE+p->parent[i].set)return 0;
  mask|=UINT64_C(1)<<id;
 }
 return mask==(e->count?((UINT64_C(1)<<e->count)-1):0) && TcChargeGraph_ValidExternal(g,mask);
}
int Port_CheckpointImpactEmitterEqual(unsigned a,unsigned b){return a && b && !memcmp(Port_Ptr(a),Port_Ptr(b),sizeof(TcEmitter));}
int Port_CheckpointImpactParticlesEqual(unsigned a,unsigned b){return a && b && !memcmp(Port_Ptr(a),Port_Ptr(b),sizeof(TcParticles));}
void Port_CheckpointCombinedImpactReport(unsigned ok,unsigned parents,unsigned emitters,unsigned particles,unsigned stage){
 fprintf(stderr,"checkpoint combined impact restore: %s parents=%u emitters=%u particles=%u stage=%u; decoded plan, fresh private native pools, transactional rollback; no TCP admission\n",ok?"PASS":"FAIL",parents,emitters,particles,stage);
}
