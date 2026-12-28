/* Explicit shared impact resource identities. No task constructors or parent restore. */
#ifdef PORT
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include "battle/eft_v.h"
extern EftImpactMgr *gEftImpact;
extern s32 BtlCharApi_GetChara(s32),BtlCharApi_GetCostume(s32);
int TagCheckpointImpactEmitter_Context(unsigned actor,unsigned manager,TcEmitterResourceContext *out){
 TcEmitterResourceContext c;unsigned index;
 if(sizeof(EftVSet)!=0x320 || !out || actor>=15 || !TcEmitterImpactManager(manager) || !gEftImpact)return 0;
 index=manager-TC_EMITTER_IMPACT_BASE;c.actor=actor;c.chara=BtlCharApi_GetChara(actor);c.costume=BtlCharApi_GetCostume(actor);c.manager=manager;
 c.set=(EftSet *)(index<6?(void *)&gEftImpact->hit[index]:(void *)&gEftImpact->blast[index-6]);
 if(!c.set->head || !c.set->parts || c.set->head->nParts>40)return 0;
 *out=c;return 1;
}
int TagCheckpointImpactEmitter_Identify(const EftUPtclWork *w,TcEmitterResource *out){
 TcEmitterResourceContext c;TcEmitterResource key,chosen;unsigned i,j,n=0;
 if(!w || !out || (unsigned)w->arg.objId>=15)return 0;
 for(i=0;i<TC_EMITTER_IMPACT_SETS;i++){
  if(!TagCheckpointImpactEmitter_Context(w->arg.objId,TC_EMITTER_IMPACT_BASE+i,&c))continue;
  for(j=0;j<40;j++)if(TagCheckpointEmitterResource_Capture(&c,j,w,&key)){chosen=key;n++;}
 }
 if(n!=1)return 0;*out=chosen;return 1;
}
#endif
