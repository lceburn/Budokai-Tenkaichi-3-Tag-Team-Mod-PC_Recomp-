#ifndef TAG_CHECKPOINT_BLINK_H
#define TAG_CHECKPOINT_BLINK_H
#include <stddef.h>
#include <stdint.h>
/* Blink consumes shared libc RNG. Mouth tracks/resources are a separate gap. */
enum {TC_BLINK_BYTES=48,TC_BLINK_OBJECT_BYTES=0x1670,TC_BLINK_FACE_BYTES=0x70};
typedef struct TcBlink {uint32_t present,flags,eyeMask,word[4];} TcBlink;
typedef struct TcBlinkBinding {unsigned char *object,*face;size_t objectBytes,faceBytes;} TcBlinkBinding;
int TcBlink_Capture(const TcBlinkBinding *,TcBlink *);
int TcBlink_Apply(const TcBlink *,const TcBlinkBinding *);
int TcBlink_Encode(const TcBlink *,unsigned char *,size_t);
int TcBlink_Decode(const unsigned char *,size_t,TcBlink *);
#endif
