#ifndef TAG_CHECKPOINT_AURA_H
#define TAG_CHECKPOINT_AURA_H
#include <stddef.h>
#include <stdint.h>
/* Prepared local aura subsystem only. All native references stay in this
   binding; the packet contains numeric work and pool-slot IDs, never pointers,
   task callbacks, texture handles, resource data or padding. */
enum {TC_AURA_ACTORS=15,TC_AURA_WORK=0x4d0+8,
      TC_AURA_MAX=64+TC_AURA_ACTORS*(TC_AURA_WORK+50*196+18*164)};
typedef struct TcAuraBinding {
    unsigned count;
    unsigned char *manager,*flames,*sparks,*work[TC_AURA_ACTORS];
    uint32_t flameBase,sparkBase;
} TcAuraBinding;
size_t TcAura_Bytes(unsigned);
int TcAura_Validate(const unsigned char *,size_t);
int TcAura_Capture(const TcAuraBinding *,unsigned char *,size_t);
/* Read-only resource/task compatibility; numeric state may differ. */
int TcAura_Preflight(const TcAuraBinding *,const unsigned char *,size_t);
int TcAura_Apply(const TcAuraBinding *,const unsigned char *,size_t);
#endif
