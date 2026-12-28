#ifndef TAG_CHECKPOINT_CONTROL_H
#define TAG_CHECKPOINT_CONTROL_H
#include "tag_checkpoint_combined.h"
enum {TC_CONTROL_MAX=15,TC_CONTROL_WORDS=16,TC_CONTROL_BYTES=64+15*64+8+15*20+15*15*8};
/* Actor/chara/costume/member, active member's neutral-exit count; then selected
   target, unlocked, target/unlock holds, stick latch/neutral/pending/R3 guard,
   press attacker, tap target and tap life. Logical integers, never addresses.
   Ownership, spectator choices and view configuration remain receiver-local. */
/* CPU policy uses a separate tick and xorshift sequence. Decision words are
   ready/changed/evaluate/reconsider/previous; threat words are tick/damage. */
typedef struct TcControl {uint32_t count,row[TC_CONTROL_MAX][TC_CONTROL_WORDS];uint32_t cpuTick,cpuRandom,decision[15][5],threat[15][15][2];uint32_t fighterFrame,fighterRandom,staggerCycles; /* two bits per fighter */} TcControl;
int TcControl_Valid(const TcControl *);
int TcControl_Encode(const TcControl *,const TcCombinedContext *,unsigned char *,size_t,size_t *);
int TcControl_Decode(const unsigned char *,size_t,const TcCombinedContext *,TcControl *);
#endif
