#ifndef TAG_CHECKPOINT_FIGHTER_H
#define TAG_CHECKPOINT_FIGHTER_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Experimental numeric core ONLY, not a complete fighter/battle snapshot.
   Animation objects, action scratch, flags, contacts and task references still
   need separate schemas. No live room accepts this component from the wire. */
enum { TC_FIGHTER_CORE_WORDS=335, TC_FIGHTER_CORE_BYTES=1372,
       TC_FIGHTER_NATIVE_BYTES=0x1600, TC_FIGHTER_GAUGE_BYTES=0x38 };
typedef struct TcFighterCore {
    uint32_t actor,chara,costume,member;
    uint32_t word[TC_FIGHTER_CORE_WORDS];
} TcFighterCore;
typedef struct TcFighterBinding {
    uint32_t actor,chara,costume,member;
    void *fighter,*gauge;
    size_t fighterBytes,gaugeBytes;
} TcFighterBinding;
int TcFighter_CaptureCore(const TcFighterBinding *,TcFighterCore *);
/* Applies only explicitly described numeric fields; never copies a native
   pointer, controller assignment, render camera, or opaque padding. Requires
   already prepared, matching resources and the same actor/member identity.
   This alone cannot resume a complete fighter or authorize admission. */
int TcFighter_ApplyCore(const TcFighterCore *,const TcFighterBinding *);
int TcFighter_EncodeCore(const TcFighterCore *,unsigned char *,size_t);
int TcFighter_DecodeCore(const unsigned char *,size_t,TcFighterCore *);
#ifdef __cplusplus
}
#endif
#endif
