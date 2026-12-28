#ifdef PORT
#include "battle/tag_checkpoint_emitter_resources_native.h"
#include <string.h>
typedef char ResourceDefinitionsArePointerFreeFixedBlocks[(sizeof(EftSetDef)==0x40 && sizeof(EftUPtclDef)==0x2b0 && sizeof(EftUPtclDef2)==0x114)?1:-1];
static int resource(const TcEmitterResourceContext *c,unsigned part,TcEmitterLocalResource *out,EftSetDef **definition){
    EftSet *s;EftSetGroup *g;EftSetDef *d;unsigned pair,texture;
    if(!c || c->actor>=15 || c->chara>=65536 || c->costume>=16 || (c->manager!=3 && !TcEmitterImpactManager(c->manager)) || !(s=c->set) || !s->head || !(s->head->mask&(1u<<5)) || s->head->nParts>40 || !s->parts || !s->array[1] || s->count[1]<1 || s->count[1]>32)return 0;
    g=s->group+5;
    if(!g->entry || g->entry->kind!=5 || g->cat!=1 || !g->entry->nParts || g->entry->nParts>40 || part>=g->entry->nParts || (unsigned)g->firstPart+g->entry->nParts>s->head->nParts || (unsigned)g->firstPair+g->entry->nParts>40)return 0;
    d=s->parts+g->firstPart+part;pair=g->firstPair+part;texture=g->catFirst+d->res;
    if(d->res>=g->entry->nRes || texture>=(unsigned)s->count[1] || !s->pair[pair].a || !s->pair[pair].b)return 0;
    out->res=(EftUPtclRes *)(s->array[1]+texture*0x108);out->def=(EftUPtclDef *)s->pair[pair].a;out->def2=(EftUPtclDef2 *)s->pair[pair].b;*definition=d;return 1;
}
static uint64_t hashBytes(uint64_t h,const void *data,size_t bytes){const unsigned char *p=data;size_t i;for(i=0;i<bytes;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
static uint64_t fingerprint(const TcEmitterLocalResource *r,const EftSetDef *d){
    uint64_t h=UINT64_C(14695981039346656037);h=hashBytes(h,d,sizeof(*d));h=hashBytes(h,r->def,sizeof(*r->def));return hashBytes(h,r->def2,sizeof(*r->def2));
}
int TagCheckpointEmitterResource_Matches(const TcEmitterResourceContext *c,unsigned part,const EftUPtclWork *w){
 TcEmitterResourceContext local;TcEmitterLocalResource r;EftSetDef *d;
 if(!c || !w || (c->manager!=0 && c->manager!=1 && c->manager!=2 && c->manager!=3 && c->manager!=5 && c->manager!=7))return 0;
 local=*c;local.manager=3;
 return resource(&local,part,&r,&d) && w->arg.objId==(s32)c->actor && w->arg.res==r.res && w->arg.def==r.def && w->arg.def2==r.def2;
}
int TagCheckpointEmitterResource_Capture(const TcEmitterResourceContext *c,unsigned part,const EftUPtclWork *w,TcEmitterResource *out){
    TcEmitterLocalResource r;EftSetDef *d;TcEmitterResource k;uint64_t h;
    if(!w || !out || !resource(c,part,&r,&d) || w->arg.objId!=(s32)c->actor || w->arg.res!=r.res || w->arg.def!=r.def || w->arg.def2!=r.def2)return 0;
    h=fingerprint(&r,d);k.actor=c->actor;k.chara=c->chara;k.costume=c->costume;k.manager=c->manager;k.part=part;k.hash[0]=(uint32_t)h;k.hash[1]=(uint32_t)(h>>32);
    if(!TcEmitterResource_Valid(&k))return 0;*out=k;return 1;
}
int TagCheckpointEmitterResource_Resolve(const TcEmitterResourceContext *c,const TcEmitterResource *k,TcEmitterLocalResource *out){
    TcEmitterLocalResource r;EftSetDef *d;uint64_t h;
    if(!c || !out || !TcEmitterResource_Valid(k) || k->actor!=c->actor || k->chara!=c->chara || k->costume!=c->costume || k->manager!=c->manager || !resource(c,k->part,&r,&d))return 0;
    h=fingerprint(&r,d);if((uint32_t)h!=k->hash[0] || (uint32_t)(h>>32)!=k->hash[1])return 0;
    *out=r;return 1;
}
#endif
