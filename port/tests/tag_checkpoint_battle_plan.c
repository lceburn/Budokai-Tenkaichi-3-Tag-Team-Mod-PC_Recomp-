/* Captured-core integration fixture. The added impact is synthetic.
   Assigning matching stamps here tests preflight, not live capture timing. */
#include "tag_checkpoint_battle_plan.h"
#include "tag_checkpoint_snapshot.h"
#include "tag_checkpoint_control.h"
#include "tag_checkpoint_rng.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static TcEmitterBundle bundle;static TcChargeGraph graph;static TcImpactPool impact;
static unsigned char effectPacket[TC_EFFECT_PLAN_MAX],controlPacket[TC_CONTROL_BYTES];
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static TcBattlePlan plan,before;
static void reject(TcBattleSlice *s,TcBattleStamp *stamp){
 memset(&plan,0xa5,sizeof(plan));before=plan;assert(!TcBattlePlan_Preflight(s,stamp,&plan));assert(!memcmp(&plan,&before,sizeof(plan)));
}
static void packetReject(const unsigned char *p,size_t n,const TcBattleStamp *stamp){
 TcBattlePlan out,old;memset(&out,0xa5,sizeof(out));old=out;
 assert(!TcBattlePacket_Inspect(p,n,stamp,&out) && !memcmp(&out,&old,sizeof(out)));
}
static void packetTests(const TcBattleSlice *slice,const TcBattleStamp *stamp){
 unsigned char *p=malloc(TC_BP_PACKET_MAX),*copy=malloc(TC_BP_PACKET_MAX);size_t n=0,used,at;unsigned i;
 TcBattlePlan out;TcBattleStamp wrong;assert(p && copy);
 assert(TcBattlePacket_Encode(slice,stamp,p,TC_BP_PACKET_MAX,&n) && n>TC_BP_PACKET_HEADER);
 assert(TcBattlePacket_Inspect(p,n,stamp,&out));
 at=TC_BP_PACKET_HEADER;
 for(i=0;i<7;i++){
  assert(out.part[i].data==p+at && out.part[i].bytes==slice[i].part.bytes && !memcmp(out.part[i].data,slice[i].part.data,slice[i].part.bytes));
  at+=slice[i].part.bytes;
 }
 assert(at==n);memcpy(copy,p,n);used=123;
 assert(!TcBattlePacket_Encode(slice,stamp,p,n-1,&used) && used==123 && !memcmp(p,copy,n));
 assert(!TcBattlePacket_Encode(slice,stamp,(unsigned char *)slice[0].part.data,TC_BP_PACKET_MAX,&used) && used==123);
 assert(!TcBattlePacket_Encode(slice,stamp,p,TC_BP_PACKET_MAX,(size_t *)p) && !memcmp(p,copy,n));
 for(i=0;i<TC_BP_PACKET_HEADER;i++){p[i]^=1;packetReject(p,n,stamp);p[i]^=1;}
 for(i=0;i<TC_BP_PACKET_HEADER;i++)packetReject(p,i,stamp);
 packetReject(p,n-1,stamp);packetReject(p,n+1,stamp);
 at=TC_BP_PACKET_HEADER;
 for(i=0;i<7;i++){p[at]^=1;packetReject(p,n,stamp);p[at]^=1;at+=slice[i].part.bytes;}
 wrong=*stamp;wrong.context.build++;packetReject(p,n,&wrong);
 wrong=*stamp;wrong.context.tick++;packetReject(p,n,&wrong);
 wrong=*stamp;wrong.context.stage++;packetReject(p,n,&wrong);
 wrong=*stamp;wrong.context.actors++;packetReject(p,n,&wrong);
 wrong=*stamp;wrong.phase=0;packetReject(p,n,&wrong);
 assert(!TcBattlePacket_Inspect(p,n,stamp,(TcBattlePlan *)p) && !memcmp(p,copy,n));
 assert(TcBattlePacket_Inspect(p,n,stamp,&out));
 free(copy);free(p);
 puts("PASS portable whole-plan packet: detached views, canonical seven sections, context/schema/length corruption rejected without partial output; no native apply");
}
int main(int argc,char **argv){
 FILE *f;long size;unsigned char *packet;size_t n,at,written;unsigned i,slot;
 TcCombinedPart raw[9];TcCombinedContext anchor;TcBattleStamp stamp;TcBattleSlice slice[7],saved[7];
 TcEffectContext c;TcEmitterBundleContext ec;TcChargeContext gc;TcControl control;TcRng rng;
 assert(argc==2);f=fopen(argv[1],"rb");assert(f && !fseek(f,0,SEEK_END));size=ftell(f);assert(size>280 && size<TC_COMBINED_MAX && !fseek(f,0,SEEK_SET));
 packet=malloc(size);assert(packet && fread(packet,1,size,f)==(size_t)size && !fclose(f));
 anchor=(TcCombinedContext){rd(packet+16)|((uint64_t)rd(packet+20)<<32),rd(packet+24),rd(packet+28),30};
 assert(TcSnapshot_Inspect(packet,size,&anchor,raw));
 stamp=(TcBattleStamp){anchor,TC_BP_POST_UPDATE};stamp.context.tick=TcSnapshot_SourceTick(packet,size);assert(stamp.context.tick);
 memset(&c,0,sizeof(c));c.core=stamp.context;at=32;
 for(i=0;i<c.core.actors;i++){c.chara[i]=rd(raw[4].data+at+4);c.costume[i]=rd(raw[4].data+at+8);at+=rd(raw[4].data+at+24);}
 ec=(TcEmitterBundleContext){{anchor.build,anchor.build>>32},anchor.stage,anchor.actors,{30,0}};
 gc=(TcChargeContext){{anchor.build,anchor.build>>32},anchor.stage,anchor.actors,{30,0}};
 assert(TcEmitterBundle_Decode(raw[6].data,raw[6].bytes,&ec,&bundle));
 assert(TcChargeGraph_Decode(raw[7].data,raw[7].bytes,&gc,&graph));
 slot=bundle.count;assert(slot<60);bundle.count++;bundle.particles.emitters++;graph.emitters++;
 bundle.particles.head[slot]=bundle.particles.tail[slot]=TC_PARTICLES_NONE;
 memset(bundle.emitter+slot,0,sizeof(bundle.emitter[slot]));
 bundle.emitter[slot].resource.actor=0;bundle.emitter[slot].resource.chara=c.chara[0];bundle.emitter[slot].resource.costume=c.costume[0];
 bundle.emitter[slot].resource.manager=TC_EMITTER_IMPACT_BASE+7;bundle.emitter[slot].resource.hash[0]=1;
 bundle.emitter[slot].word[110]=1;bundle.emitter[slot].word[36]=0x3f800000;
 impact.count=1;impact.group[1]=1;for(i=0;i<30;i++)impact.order[i]=i;
 impact.parent[0].set=7;impact.parent[0].group=1;impact.parent[0].id=1;impact.parent[0].hash[0]=1;impact.parent[0].handle[0]=slot+1;
 assert(TcEffectPlan_Encode(&graph,&bundle,&impact,&c,effectPacket,sizeof(effectPacket),&n));
 for(i=0;i<5;i++)slice[i]=(TcBattleSlice){raw[i],stamp};
 slice[5]=(TcBattleSlice){raw[8],stamp};slice[6]=(TcBattleSlice){{effectPacket,n},stamp};memcpy(saved,slice,sizeof(saved));
 assert(TcBattlePlan_Preflight(slice,&stamp,&plan));assert(plan.effect[2].bytes>184);
 for(i=0;i<7;i++){
  slice[i].stamp.context.tick++;reject(slice,&stamp);memcpy(slice,saved,sizeof(saved));
  slice[i].stamp.phase=0;reject(slice,&stamp);memcpy(slice,saved,sizeof(saved));
  slice[i].stamp.context.build++;reject(slice,&stamp);memcpy(slice,saved,sizeof(saved));
  slice[i].stamp.context.stage++;reject(slice,&stamp);memcpy(slice,saved,sizeof(saved));
  slice[i].stamp.context.actors++;reject(slice,&stamp);memcpy(slice,saved,sizeof(saved));
  slice[i].part.bytes--;reject(slice,&stamp);memcpy(slice,saved,sizeof(saved));
 }
 stamp.phase=0;reject(slice,&stamp);stamp.phase=TC_BP_POST_UPDATE;
 /* Codec-valid RNG disagreement must reject before exposing ANY section. */
 assert(TcRng_Decode(bundle.rng,TC_RNG_BYTES,&rng));bundle.rng[16]^=1;
 assert(TcEffectPlan_Encode(&graph,&bundle,&impact,&c,effectPacket,sizeof(effectPacket),&n));
 reject(slice,&stamp);bundle.rng[16]^=1;
 /* Fully valid effect block with a different donor remains a roster conflict. */
 c.chara[0]++;
 for(i=0;i<bundle.count;i++)if(!bundle.emitter[i].resource.actor)bundle.emitter[i].resource.chara++;
 for(i=0;i<graph.parents;i++)if(!graph.parent[i].actor)graph.parent[i].chara++;
 assert(TcEffectPlan_Encode(&graph,&bundle,&impact,&c,effectPacket,sizeof(effectPacket),&n));reject(slice,&stamp);
 c.chara[0]--;
 for(i=0;i<bundle.count;i++)if(!bundle.emitter[i].resource.actor)bundle.emitter[i].resource.chara--;
 for(i=0;i<graph.parents;i++)if(!graph.parent[i].actor)graph.parent[i].chara--;
 assert(TcEffectPlan_Encode(&graph,&bundle,&impact,&c,effectPacket,sizeof(effectPacket),&n));
 /* Control member mismatch is also individually valid. */
 assert(TcControl_Decode(raw[8].data,raw[8].bytes,&anchor,&control));
 control.row[0][3]=(control.row[0][3]+1)%5;
 assert(TcControl_Encode(&control,&anchor,controlPacket,sizeof(controlPacket),&written));
 slice[5].part=(TcCombinedPart){controlPacket,written};reject(slice,&stamp);slice[5]=saved[5];
 assert(TcBattlePlan_Preflight(slice,&stamp,&plan));
 /* A failed null-input call and overlapping result cannot damage state. */
 before=plan;assert(!TcBattlePlan_Preflight(NULL,&stamp,&plan) && !memcmp(&before,&plan,sizeof(plan)));
 assert(!TcBattlePlan_Preflight(slice,&stamp,(TcBattlePlan *)raw[0].data));
 assert(TcSnapshot_Inspect(packet,size,&anchor,raw));
 packetTests(slice,&stamp);
#ifdef TC_WHOLE_SCOPE
 {extern void CheckWholeScope(const TcBattleSlice *,const TcBattleStamp *);CheckWholeScope(slice,&stamp);}
#endif
 free(packet);
 puts("PASS whole battle preflight: captured core plus impact block; boundary/phase/build/map/roster/RNG conflicts rejected atomically; validation only, no native apply");
 return 0;
}
