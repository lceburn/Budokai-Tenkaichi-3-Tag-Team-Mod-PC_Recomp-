#ifndef TAG_CHECKPOINT_ACTION_H
#define TAG_CHECKPOINT_ACTION_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Partial action runtime: latched/queued attack parameters, pitch, hold,
   selected attack ID and explicitly audited numeric scratch lanes.
   No task references or complete fighter/world state.
   Prepared resources and actor identity must be verified by the enclosing
   checkpoint; this component does not authorize admission or resume a battle. */
enum {TC_ACTION_SCRATCH_WORDS=14,TC_ACTION_TIMER_WORDS=12,
      TC_ACTION_KI_WORDS=8, TC_ACTION_PACKET_BYTES=256,TC_ACTION_NATIVE_BYTES=0x1600};
typedef struct TcAction {
    uint32_t actor,chara,costume,member,current,pitch,hold,attackId;
    /* flags; packed motions; parts/attribute/cut/follow0; follow1;
       four float bit patterns; final numeric counter. No padding bytes. */
    uint32_t attack[2][9];
    /* work[0..4], float work[6], Vec4 work[12..15], Vec4 work[16..19].
       Other scratch words must be zero; they are not opaque wire payload. */
    uint32_t scratch[TC_ACTION_SCRATCH_WORDS];
    /* Explicit integer lanes from BtlActChr; final lane is secTimer (0..29). */
    uint32_t timer[TC_ACTION_TIMER_WORDS];
    /* aim Vec4, shot count, alternate hand, charge progress, emission node ID. */
    uint32_t ki[TC_ACTION_KI_WORDS];
} TcAction;
typedef struct TcActionBinding {
    uint32_t actor,chara,costume,member;
    unsigned char *fighter;size_t bytes;
} TcActionBinding;
int TcAction_Capture(const TcActionBinding *,TcAction *);
/* Requires the numeric core's current action already restored. Validates
   everything before writing, preserving local padding and other fields. */
int TcAction_Apply(const TcAction *,const TcActionBinding *);
int TcAction_Encode(const TcAction *,unsigned char *,size_t);
int TcAction_Decode(const unsigned char *,size_t,TcAction *);
#ifdef __cplusplus
}
#endif
#endif
