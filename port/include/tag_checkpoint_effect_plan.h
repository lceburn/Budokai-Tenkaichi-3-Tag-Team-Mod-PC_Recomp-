#ifndef TAG_CHECKPOINT_EFFECT_PLAN_H
#define TAG_CHECKPOINT_EFFECT_PLAN_H
#include "tag_checkpoint_combined.h"
#include "tag_checkpoint_charge_graph.h"
#include "tag_checkpoint_emitter_bundle.h"
#include "tag_checkpoint_impact_pool.h"
/* Context identities come from the validated core at the SAME boundary.
   This format is not enabled on room transport or live battle application.
   Native combined reconstruction is quarantined and currently impact-only. */
typedef struct TcEffectContext {TcCombinedContext core;uint32_t chara[15],costume[15];} TcEffectContext;
enum {TC_EFFECT_PLAN_MAX=136+TC_CG_MAX+TC_EMITTER_BUNDLE_MAX+TC_IMPACT_POOL_MAX};
int TcEffectPlan_Validate(const TcChargeGraph *,const TcEmitterBundle *,const TcImpactPool *,const TcEffectContext *,uint64_t *);
int TcEffectPlan_Encode(const TcChargeGraph *,const TcEmitterBundle *,const TcImpactPool *,const TcEffectContext *,unsigned char *,size_t,size_t *);
int TcEffectPlan_Inspect(const unsigned char *,size_t,const TcEffectContext *,TcCombinedPart [3]);
#endif
