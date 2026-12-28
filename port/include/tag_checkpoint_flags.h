#ifndef TAG_CHECKPOINT_FLAGS_H
#define TAG_CHECKPOINT_FLAGS_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {TC_FLAGS_COUNT=317,TC_FLAGS_ARRAY_BYTES=40,TC_FLAGS_STATE_BYTES=478,
      TC_FLAGS_PACKET_BYTES=519,TC_FLAGS_NATIVE_BYTES=0x1600};
/* Stage + held/pulse/previous arrays + per-flag writer stamps. Also carries
   frame bits and the one known clash-once bit. No native pointers or opaque
   remainder of the once-bit storage. This is not a full actor checkpoint. */
typedef struct TcFlags {
    uint32_t actor,chara,costume,member;
    unsigned char state[TC_FLAGS_STATE_BYTES],frame[8],clashOnce;
} TcFlags;
typedef struct TcFlagsBinding {
    uint32_t actor,chara,costume,member;
    unsigned char *fighter;size_t bytes;
} TcFlagsBinding;
int TcFlags_Capture(const TcFlagsBinding *,TcFlags *);
int TcFlags_Apply(const TcFlags *,const TcFlagsBinding *);
int TcFlags_Encode(const TcFlags *,unsigned char *,size_t);
int TcFlags_Decode(const unsigned char *,size_t,TcFlags *);
#ifdef __cplusplus
}
#endif
#endif
