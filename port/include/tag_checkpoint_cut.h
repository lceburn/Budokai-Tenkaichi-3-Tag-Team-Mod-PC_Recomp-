#ifndef TAG_CHECKPOINT_CUT_H
#define TAG_CHECKPOINT_CUT_H
#include <stddef.h>
#include <stdint.h>
/* Scripted cut state drives combat priority flags; this is not the user's
   chosen view, distance preset, modern-camera options or input assignment. */
enum {TC_CUT_WORDS=39,TC_CUT_BYTES=188,TC_CUT_NATIVE_BYTES=0x1600};
typedef struct TcCut {uint32_t word[TC_CUT_WORDS];} TcCut;
typedef struct TcCutBinding {unsigned char *fighter;size_t bytes;} TcCutBinding;
int TcCut_Capture(const TcCutBinding *,TcCut *);
int TcCut_Apply(const TcCut *,const TcCutBinding *);
int TcCut_Encode(const TcCut *,unsigned char *,size_t);
int TcCut_Decode(const unsigned char *,size_t,TcCut *);
#endif
