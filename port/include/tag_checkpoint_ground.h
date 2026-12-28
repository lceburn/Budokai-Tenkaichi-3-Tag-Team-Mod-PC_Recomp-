#ifndef TAG_CHECKPOINT_GROUND_H
#define TAG_CHECKPOINT_GROUND_H
#include <stddef.h>
#include <stdint.h>
/* Known numeric ground/contact lanes in work+0x18020..0x18080. Opaque
   polygon fields, decoded animation layers and attack volumes are excluded. */
enum {TC_GROUND_WORDS=16,TC_GROUND_BYTES=96,TC_GROUND_NATIVE_BYTES=96};
typedef struct TcGround {uint32_t word[TC_GROUND_WORDS];} TcGround;
typedef struct TcGroundBinding {unsigned char *tail;size_t bytes;} TcGroundBinding;
int TcGround_Capture(const TcGroundBinding *,TcGround *);
int TcGround_Apply(const TcGround *,const TcGroundBinding *);
int TcGround_Encode(const TcGround *,unsigned char *,size_t);
int TcGround_Decode(const unsigned char *,size_t,TcGround *);
#endif
