#ifdef PORT
#include "battle/tag_checkpoint_emitter_native.h"
#include <string.h>
extern s32 Port_CheckpointEmitterEnabled(void),Port_CheckpointEmitterCodec(u32,u32,u32);
extern void Port_CheckpointEmitterReport(u32,u32,u32);
int TagCheckpointEmitter_Probe(const TcEmitterResourceContext *c,unsigned part,EftUPtclWork *w){
    TcEmitter saved,decoded,again;EftUPtclWork original;int ok;
    if(!Port_CheckpointEmitterEnabled())return 1;
    if(!TagCheckpointEmitter_Capture(c,part,w,&saved) || !Port_CheckpointEmitterCodec((u32)&saved,(u32)&decoded,sizeof(saved))){Port_CheckpointEmitterReport(0,c->actor,part);return 0;}
    memcpy(&original,w,sizeof(original));w->cur.interval=-99;w->life+=100;w->emitTimer=-99;w->startDelay+=10;
    ok=TagCheckpointEmitter_Apply(c,&decoded,w) && TagCheckpointEmitter_Capture(c,part,w,&again) && !memcmp(&saved,&again,sizeof(saved)) && !memcmp(&original,w,sizeof(original));
    memcpy(w,&original,sizeof(original));Port_CheckpointEmitterReport(ok,c->actor,part);return ok;
}
#endif
