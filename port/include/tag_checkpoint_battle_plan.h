#ifndef TAG_CHECKPOINT_BATTLE_PLAN_H
#define TAG_CHECKPOINT_BATTLE_PLAN_H
#include "tag_checkpoint_effect_plan.h"
/* Experimental preflight only. No native apply, transport or room admission.
   Each slice must be captured under exclusive simulation access at the stamped
   post-update boundary. Stamps are caller metadata, not proof of capture.
   Legacy control payloads retain their internal anchor 30; the stamp is the
   actual simulation frame. Never relabel an earlier capture to make it fit. */
enum {TC_BP_PARTS=7,TC_BP_POST_UPDATE=1};
enum {TC_BP_DISCS=0,TC_BP_AURA=1,TC_BP_RIGID=2,TC_BP_OBJECTS=3,
      TC_BP_ROSTER=4,TC_BP_CONTROL=5,TC_BP_EFFECTS=6};
typedef struct TcBattleStamp {TcCombinedContext context;uint32_t phase;} TcBattleStamp;
typedef struct TcBattleSlice {TcCombinedPart part;TcBattleStamp stamp;} TcBattleSlice;
/* Borrowed immutable views remain valid only while all input buffers remain
   alive and unchanged. No plan or section is exposed after failed preflight. */
typedef struct TcBattlePlan {
 TcBattleStamp stamp;
 TcCombinedPart part[TC_BP_PARTS],effect[3];
} TcBattlePlan;
int TcBattlePlan_Preflight(const TcBattleSlice [TC_BP_PARTS],const TcBattleStamp *,TcBattlePlan *);
/* Pointer-free, canonical seven-section packet. The expected source stamp is
   supplied by the caller, not taken on trust from the packet. Inspect returns
   immutable borrowed views; keep the packet alive and unchanged. No admission. */
enum {TC_BP_PACKET_HEADER=128,TC_BP_PACKET_MAX=TC_COMBINED_MAX};
int TcBattlePacket_Encode(const TcBattleSlice [TC_BP_PARTS],const TcBattleStamp *,unsigned char *,size_t,size_t *);
int TcBattlePacket_Inspect(const unsigned char *,size_t,const TcBattleStamp *,TcBattlePlan *);
#endif
