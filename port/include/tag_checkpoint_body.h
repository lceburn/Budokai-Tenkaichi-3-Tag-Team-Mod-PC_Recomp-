#ifndef TAG_CHECKPOINT_BODY_H
#define TAG_CHECKPOINT_BODY_H
#include <stddef.h>
#include <stdint.h>
/* Prepared object transform, sweep spheres and secondary motion. Part boxes, ground
   contact work and other object systems still require separate coverage. */
enum {TC_BODY_WORDS=75,TC_BODY_CHAIN_WORDS=397,TC_BODY_BYTES=32+4*(TC_BODY_WORDS+TC_BODY_CHAIN_WORDS),TC_BODY_NATIVE_BYTES=0x1670};
typedef struct TcBody {uint32_t present,cur,prev,word[TC_BODY_WORDS],chain[TC_BODY_CHAIN_WORDS];} TcBody;
typedef struct TcBodyBinding {unsigned char *object;size_t bytes;uint32_t address;} TcBodyBinding;
int TcBody_Capture(const TcBodyBinding *,TcBody *);
int TcBody_Apply(const TcBody *,const TcBodyBinding *);
int TcBody_Encode(const TcBody *,unsigned char *,size_t);
int TcBody_Decode(const unsigned char *,size_t,TcBody *);
#endif
