#ifndef TAG_CHECKPOINT_MOTION_H
#define TAG_CHECKPOINT_MOTION_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Decoded BobjAnim uses relative offsets and numeric keys/events, not native
   pointers. This experimental section validates/copies that little-endian
   format. It is not a whole animation player or an admission validator.
   Resource identity, layer binding, cursors and playback clocks remain separate. */
enum { TC_MOTION_MAX=65536, TC_MOTION_HEADER=16 };
int TcMotion_Measure(const unsigned char *,size_t,size_t *);
int TcMotion_Encode(const unsigned char *,size_t,unsigned char *,size_t,size_t *);
/* Invalid data/capacity leaves destination and written count unchanged. */
int TcMotion_Decode(const unsigned char *,size_t,unsigned char *,size_t,size_t *);
#ifdef __cplusplus
}
#endif
#endif
