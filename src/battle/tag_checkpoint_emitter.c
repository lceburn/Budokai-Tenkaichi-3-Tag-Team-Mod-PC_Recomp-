#ifdef PORT
#include "battle/tag_checkpoint_emitter_native.h"
#include <string.h>
static void captureWords(const EftUPtclWork *w,uint32_t *p){
    memcpy(p,&w->arg.pos,32);p[8]=w->arg.texIdx;memcpy(p+9,&w->arg.life,8);
    memcpy(p+11,&w->cur,75*4);memcpy(p+86,&w->mtx,16*4);memcpy(p+102,&w->ang,8*4);
    p[110]=w->flags;p[111]=w->type;p[112]=w->frames;memcpy(p+113,&w->du,8);memcpy(p+115,&w->animFrames,10*4);memcpy(p+125,&w->pitch,12);
}
int TagCheckpointEmitter_Capture(const TcEmitterResourceContext *c,unsigned part,const EftUPtclWork *w,TcEmitter *out){
    TcEmitter s;if(!out || !TagCheckpointEmitterResource_Capture(c,part,w,&s.resource))return 0;
    captureWords(w,s.word);if(!TcEmitter_Valid(&s))return 0;*out=s;return 1;
}
int TagCheckpointEmitter_CanApply(const TcEmitterResourceContext *c,const TcEmitter *s,const EftUPtclWork *w){
    TcEmitterLocalResource r;uintptr_t a=(uintptr_t)s,b=(uintptr_t)w;
    if(!w || !TcEmitter_Valid(s) || a>UINTPTR_MAX-sizeof(*s) || b>UINTPTR_MAX-sizeof(*w) || (a<b+sizeof(*w) && b<a+sizeof(*s)) || !TagCheckpointEmitterResource_Resolve(c,&s->resource,&r))return 0;
    return w->arg.objId==(s32)s->resource.actor && w->arg.res==r.res && w->arg.def==r.def && w->arg.def2==r.def2 && w->arg.texIdx==(s32)s->word[8];
}
int TagCheckpointEmitter_Apply(const TcEmitterResourceContext *c,const TcEmitter *s,EftUPtclWork *w){
    const uint32_t *p;if(!TagCheckpointEmitter_CanApply(c,s,w))return 0;p=s->word;
    memcpy(&w->arg.pos,p,32);memcpy(&w->arg.life,p+9,8);memcpy(&w->cur,p+11,75*4);
    memcpy(&w->mtx,p+86,16*4);memcpy(&w->ang,p+102,8*4);w->flags=p[110];w->type=p[111];w->frames=p[112];
    memcpy(&w->du,p+113,8);memcpy(&w->animFrames,p+115,10*4);memcpy(&w->pitch,p+125,12);return 1;
}
#endif
