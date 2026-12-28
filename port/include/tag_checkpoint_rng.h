#ifndef TAG_CHECKPOINT_RNG_H
#define TAG_CHECKPOINT_RNG_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental portable RNG section, not a complete battle checkpoint.
   Explicit little-endian integers only: no native structs/pointers on the wire.
   Not connected to any live room or automatic game-state restore. */
enum { TC_RNG_WORDS=624, TC_RNG_BYTES=2528 };
typedef struct TcRng {
    uint32_t mt[TC_RNG_WORDS], index, vu0, scene;
    uint64_t libc;
} TcRng;
int TcRng_Encode(const TcRng *,unsigned char *,size_t);
/* Invalid sections leave the destination unchanged. The eventual enclosing
   checkpoint must also verify schema, assets, epoch, frame and admission. */
int TcRng_Decode(const unsigned char *,size_t,TcRng *);
#ifdef __cplusplus
}
#endif
#endif
