#ifndef TAG_CHECKPOINT_GLOW_H
#define TAG_CHECKPOINT_GLOW_H
#include <stddef.h>
#include <stdint.h>
/* Prepared local body-glow component. Wire data contains numeric emitter/quad
   state and pool slot IDs only. Task construction/order and atomic enclosing
   checkpoint integration remain the caller's responsibility. Apply requires an
   identical prebound task mask and equivalent local resource selection. */
enum { TC_GLOW_ACTORS=15, TC_GLOW_WORK=0x2a0, TC_GLOW_PART=0xb4,
       TC_GLOW_MAX=64+TC_GLOW_ACTORS*(TC_GLOW_WORK+70*TC_GLOW_PART),
       TC_GLOW_FRAME_MAX=32+86*TC_GLOW_ACTORS+TC_GLOW_MAX };
typedef struct TcGlowBinding {
 unsigned count;
 unsigned char *manager,*parts,*work[TC_GLOW_ACTORS];
 uint32_t partBase;
} TcGlowBinding;
size_t TcGlow_Bytes(unsigned);
size_t TcGlowFrame_Bytes(unsigned);
int TcGlowFrame_Validate(const unsigned char *,size_t);
int TcGlow_Validate(const unsigned char *,size_t);
int TcGlow_Capture(const TcGlowBinding *,unsigned char *,size_t);
/* Read-only resource/task compatibility; numeric state may differ. */
int TcGlow_Preflight(const TcGlowBinding *,const unsigned char *,size_t);
int TcGlow_Apply(const TcGlowBinding *,const unsigned char *,size_t);
#endif
