#include "../../include/tag_checkpoint_battle_plan.h"
#include "../../include/tag_checkpoint_disc_set.h"
#include "../../include/tag_checkpoint_task_pool.h"
#include "../../include/tag_checkpoint_rng.h"
#include "../../include/tag_checkpoint_aura.h"
#include "../../include/tag_checkpoint_glow.h"
#include "../../include/tag_checkpoint_stage_rigid.h"
#include "../../include/tag_checkpoint_stage_objects.h"
#include "../../include/tag_checkpoint_roster.h"
#include "../../include/tag_checkpoint_control.h"
#include <string.h>
static uint32_t rd(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int same(const TcBattleStamp *a,const TcBattleStamp *b){
 return a->phase==b->phase && a->context.build==b->context.build &&
 a->context.stage==b->context.stage && a->context.actors==b->context.actors && a->context.tick==b->context.tick;
}
static int overlap(const void *a,size_t an,const void *b,size_t bn){
 uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;return x<=y?y-x<an:x-y<bn;
}
static int discs(const TcCombinedPart *p,unsigned actors,const unsigned char **rngBytes){
 TcDiscSet s;TcTaskPool pool;TcRng rng;size_t bytes;unsigned count,i;
 if(p->bytes<32)return 0;count=rd(p->data+12);if(count>150)return 0;
 bytes=32+TC_DQ_PACKET_MAX+count*TC_DISC_PACKET_BYTES;
 if(p->bytes!=bytes+TC_TP_PACKET_MAX+TC_RNG_BYTES ||
 !TcDiscSet_Decode(p->data,bytes,&s) ||
 !TcTaskPool_Decode(p->data+bytes,TC_TP_PACKET_MAX,&pool) ||
 pool.count!=150 || pool.active!=count ||
 !TcRng_Decode(p->data+bytes+TC_TP_PACKET_MAX,TC_RNG_BYTES,&rng))return 0;
 for(i=0;i<count;i++)if(s.shot[i].actor>=actors ||
 (s.shot[i].kind!=0 && s.shot[i].kind!=1 && s.shot[i].kind!=3) ||
 s.shot[i].resource!=(s.shot[i].kind==3?0x23bu:0x239u) || pool.order[i]>=count)return 0;
 *rngBytes=p->data+bytes+TC_TP_PACKET_MAX;return 1;
}
int TcBattlePlan_Preflight(const TcBattleSlice slice[TC_BP_PARTS],const TcBattleStamp *stamp,TcBattlePlan *out){
 TcBattlePlan plan;TcEffectContext effect;TcControl control;TcCombinedContext anchor;
 TcEmitterBundle bundle;TcEmitterBundleContext ec;const unsigned char *rng,*p;size_t at,a,g;unsigned i;
 if(!slice || !stamp || !out || stamp->phase!=TC_BP_POST_UPDATE ||
 !stamp->context.build || !stamp->context.actors || stamp->context.actors>15 || stamp->context.stage>=65536 ||
 overlap(out,sizeof(*out),slice,TC_BP_PARTS*sizeof(*slice)) || overlap(out,sizeof(*out),stamp,sizeof(*stamp)))return 0;
 memset(&plan,0,sizeof(plan));plan.stamp=*stamp;
 for(i=0;i<TC_BP_PARTS;i++){
  const TcCombinedPart *part=&slice[i].part;
  if(!same(&slice[i].stamp,stamp) || !part->data || part->bytes<32 || part->bytes>TC_COMBINED_MAX ||
   overlap(out,sizeof(*out),part->data,part->bytes))return 0;
  plan.part[i]=*part;
 }
 if(!discs(plan.part+TC_BP_DISCS,stamp->context.actors,&rng))return 0;
 p=plan.part[TC_BP_AURA].data;a=TcAura_Bytes(stamp->context.actors);g=TcGlowFrame_Bytes(stamp->context.actors);
 if(plan.part[TC_BP_AURA].bytes!=a+g || !TcAura_Validate(p,a) || rd(p+12)!=stamp->context.actors ||
 !TcGlowFrame_Validate(p+a,g) || rd(p+a+12)!=stamp->context.actors)return 0;
 if(!TcRigid_Validate(plan.part[TC_BP_RIGID].data,plan.part[TC_BP_RIGID].bytes) ||
 !TcStageObjects_Validate(plan.part[TC_BP_OBJECTS].data,plan.part[TC_BP_OBJECTS].bytes) ||
 rd(plan.part[TC_BP_OBJECTS].data+12)!=stamp->context.stage)return 0;
 p=plan.part[TC_BP_ROSTER].data;
 if(!TcRoster_Validate(p,plan.part[TC_BP_ROSTER].bytes) || rd(p+12)!=stamp->context.actors)return 0;
 memset(&effect,0,sizeof(effect));effect.core=stamp->context;
 anchor=stamp->context;anchor.tick=30;
 if(!TcControl_Decode(plan.part[TC_BP_CONTROL].data,plan.part[TC_BP_CONTROL].bytes,&anchor,&control))return 0;
 at=32;for(i=0;i<stamp->context.actors;i++){
  effect.chara[i]=rd(p+at+4);effect.costume[i]=rd(p+at+8);
  if(control.row[i][1]!=effect.chara[i] || control.row[i][2]!=effect.costume[i] || control.row[i][3]!=rd(p+at+12))return 0;
  at+=rd(p+at+24);
 }
 if(!TcEffectPlan_Inspect(plan.part[TC_BP_EFFECTS].data,plan.part[TC_BP_EFFECTS].bytes,&effect,plan.effect))return 0;
 ec=(TcEmitterBundleContext){{effect.core.build,effect.core.build>>32},effect.core.stage,effect.core.actors,{effect.core.tick,0}};
 if(!TcEmitterBundle_Decode(plan.effect[1].data,plan.effect[1].bytes,&ec,&bundle) || memcmp(bundle.rng,rng,TC_RNG_BYTES))return 0;
 *out=plan;return 1;
}

/* Canonical framing; no pointers, platform padding, optional fields or sidecars. */
static void packetWr(unsigned char *p,uint32_t n){p[0]=n;p[1]=n>>8;p[2]=n>>16;p[3]=n>>24;}
int TcBattlePacket_Encode(const TcBattleSlice slice[TC_BP_PARTS],const TcBattleStamp *stamp,unsigned char *out,size_t capacity,size_t *written){
 TcBattlePlan plan;size_t total=TC_BP_PACKET_HEADER,at;unsigned i;unsigned char header[TC_BP_PACKET_HEADER]={0};
 if(!out || !written || !TcBattlePlan_Preflight(slice,stamp,&plan))return 0;
 for(i=0;i<TC_BP_PARTS;i++){
  if(plan.part[i].bytes>TC_BP_PACKET_MAX-total)return 0;
  total+=plan.part[i].bytes;
 }
 if(capacity<total || overlap(out,total,slice,TC_BP_PARTS*sizeof(*slice)) ||
 overlap(out,total,stamp,sizeof(*stamp)) || overlap(out,total,written,sizeof(*written)) ||
 overlap(written,sizeof(*written),slice,TC_BP_PARTS*sizeof(*slice)) || overlap(written,sizeof(*written),stamp,sizeof(*stamp)))return 0;
 for(i=0;i<TC_BP_PARTS;i++)if(overlap(out,total,plan.part[i].data,plan.part[i].bytes) ||
 overlap(written,sizeof(*written),plan.part[i].data,plan.part[i].bytes))return 0;
 memcpy(header,"TCBP0001",8);packetWr(header+8,total);packetWr(header+12,TC_BP_PACKET_HEADER);
 packetWr(header+16,stamp->context.build);packetWr(header+20,stamp->context.build>>32);
 packetWr(header+24,stamp->context.stage);packetWr(header+28,stamp->context.actors);
 packetWr(header+32,stamp->context.tick);packetWr(header+36,stamp->phase);packetWr(header+40,TC_BP_PARTS);
 for(i=0;i<TC_BP_PARTS;i++){packetWr(header+48+i*8,i);packetWr(header+52+i*8,plan.part[i].bytes);}
 memcpy(out,header,sizeof(header));at=sizeof(header);
 for(i=0;i<TC_BP_PARTS;i++){memcpy(out+at,plan.part[i].data,plan.part[i].bytes);at+=plan.part[i].bytes;}
 *written=total;return 1;
}
int TcBattlePacket_Inspect(const unsigned char *p,size_t bytes,const TcBattleStamp *expected,TcBattlePlan *out){
 TcBattleStamp stamp;TcBattleSlice slice[TC_BP_PARTS];size_t at=TC_BP_PACKET_HEADER,n;unsigned i;
 if(!p || !expected || !out || bytes<TC_BP_PACKET_HEADER || bytes>TC_BP_PACKET_MAX ||
 overlap(out,sizeof(*out),p,bytes) || overlap(out,sizeof(*out),expected,sizeof(*expected)) ||
 memcmp(p,"TCBP0001",8) || rd(p+8)!=bytes || rd(p+12)!=TC_BP_PACKET_HEADER ||
 rd(p+40)!=TC_BP_PARTS || rd(p+44))return 0;
 for(i=104;i<TC_BP_PACKET_HEADER;i++)if(p[i])return 0;
 stamp=(TcBattleStamp){{rd(p+16)|((uint64_t)rd(p+20)<<32),rd(p+24),rd(p+28),rd(p+32)},rd(p+36)};
 if(!same(&stamp,expected))return 0;
 for(i=0;i<TC_BP_PARTS;i++){
  n=rd(p+52+i*8);
  if(rd(p+48+i*8)!=i || n<32 || n>bytes-at)return 0;
  slice[i]=(TcBattleSlice){{p+at,n},stamp};at+=n;
 }
 if(at!=bytes)return 0;
 return TcBattlePlan_Preflight(slice,&stamp,out);
}
