#ifndef TAG_CHECKPOINT_LOOK_H
#define TAG_CHECKPOINT_LOOK_H
#include <stddef.h>
#include <stdint.h>
/* Head/neck tracking feeds model matrices and collision boxes, not only draw. */
enum {TC_LOOK_WORDS=26,TC_LOOK_BYTES=136,TC_LOOK_FIGHTER_BYTES=0x1600,TC_LOOK_OBJECT_BYTES=0x1670};
typedef struct TcLook {uint32_t word[TC_LOOK_WORDS];} TcLook;
typedef struct TcLookBinding {unsigned char *fighter,*object;size_t fighterBytes,objectBytes;} TcLookBinding;
int TcLook_Capture(const TcLookBinding *,TcLook *);
int TcLook_Apply(const TcLook *,const TcLookBinding *);
int TcLook_Encode(const TcLook *,unsigned char *,size_t);
int TcLook_Decode(const unsigned char *,size_t,TcLook *);
#endif
