#ifndef TAG_CHECKPOINT_COMBINED_H
#define TAG_CHECKPOINT_COMBINED_H
#include <stdint.h>
#include <stddef.h>
enum {TC_COMBINED_PARTS=5,TC_COMBINED_MAX=48*1024*1024};
enum {TC_COMBINED_DISCS=1,TC_COMBINED_AURA=2,TC_COMBINED_RIGID=3,TC_COMBINED_OBJECTS=4,TC_COMBINED_ROSTER=5};
typedef struct TcCombinedPart {const unsigned char *data;size_t bytes;} TcCombinedPart;
typedef struct TcCombinedContext {uint64_t build;uint32_t stage,actors,tick;} TcCombinedContext;
/* Experimental archive of the supported component traces, not a complete
   battle schema or a live-room/admission message. Validate ALL records before
   exposing any section to the native reconstruction fixtures. */
int TcCombined_Inspect(const unsigned char *,size_t,const TcCombinedContext *,TcCombinedPart [TC_COMBINED_PARTS]);
int TcCombined_Encode(const TcCombinedPart [TC_COMBINED_PARTS],const TcCombinedContext *,unsigned char *,size_t,size_t *);
#endif
