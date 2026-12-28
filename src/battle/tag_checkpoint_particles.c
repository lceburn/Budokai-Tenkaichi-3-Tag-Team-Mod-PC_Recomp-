#ifdef PORT
#include "battle/tag_checkpoint_particles_native.h"
#include "../../port/include/tag_checkpoint_particles_graph.h"
#include <string.h>
typedef struct ParticleSpan {uintptr_t begin,end;} ParticleSpan;
typedef char ParticleNumericPrefix[(offsetof(EftUPtcl,flags)==0xa0 && offsetof(EftUPtcl,colorPulseT)==0x118 && sizeof(f32)==4)?1:-1];
static int span(ParticleSpan *s,unsigned *n,const void *p,size_t bytes){
    uintptr_t a=(uintptr_t)p;unsigned i;if(!p || bytes>UINTPTR_MAX-a)return 0;
    for(i=0;i<*n;i++)if(a<s[i].end && s[i].begin<a+bytes)return 0;
    s[*n].begin=a;s[*n].end=a+bytes;(*n)++;return 1;
}
static int bindings(EftUPtclMgr *m,EftUPtclWork *const *w,unsigned count,const TcParticles *s){
    ParticleSpan ranges[TC_PARTICLES_EMITTERS+4];unsigned n=0,i;
    if(!m || !m->pool || count>TC_PARTICLES_EMITTERS || (!w && count) ||
       !span(ranges,&n,s,sizeof(*s)) || !span(ranges,&n,m,sizeof(*m)) || !span(ranges,&n,m->pool,TC_PARTICLES_CAPACITY*sizeof(*m->pool)))return 0;
    if(count && !span(ranges,&n,w,count*sizeof(*w)))return 0;
    for(i=0;i<count;i++)if(!span(ranges,&n,w[i],sizeof(*w[i])))return 0;
    return 1;
}
static int id(EftUPtclMgr *m,EftUPtcl *p,uint32_t *out){
    unsigned i;if(!p){*out=TC_PARTICLES_NONE;return 1;}
    for(i=0;i<TC_PARTICLES_CAPACITY;i++)if(p==m->pool+i){*out=i;return 1;}return 0;
}
int TagCheckpointParticles_Capture(EftUPtclMgr *m,EftUPtclWork *const *w,unsigned count,TcParticles *out){
    TcParticles s;unsigned i;if(!out || !bindings(m,w,count,out))return 0;
    memset(&s,0,sizeof(s));s.emitters=count;s.cursor=m->next;s.used=m->used;
    for(i=0;i<TC_PARTICLES_EMITTERS;i++)s.head[i]=s.tail[i]=TC_PARTICLES_NONE;
    for(i=0;i<count;i++){
        if(!id(m,w[i]->head,&s.head[i]) || !id(m,w[i]->tail,&s.tail[i]))return 0;s.count[i]=w[i]->count;
    }
    for(i=0;i<TC_PARTICLES_CAPACITY;i++){
        EftUPtcl *p=m->pool+i;TcParticle *q=s.particle+i;q->next=q->prev=TC_PARTICLES_NONE;
        if(p->flags){memcpy(q->word,p,TC_PARTICLES_WORDS*4);if(!id(m,p->next,&q->next) || !id(m,p->prev,&q->prev))return 0;}
    }
    if(!TcParticles_Graph(&s))return 0;*out=s;return 1;
}
int TagCheckpointParticles_CanApply(const TcParticles *s,EftUPtclMgr *m,EftUPtclWork *const *w,unsigned count){
    return TcParticles_Graph(s) && s->emitters==count && bindings(m,w,count,s);
}
int TagCheckpointParticles_Apply(const TcParticles *s,EftUPtclMgr *m,EftUPtclWork *const *w,unsigned count){
    unsigned i;if(!TagCheckpointParticles_CanApply(s,m,w,count))return 0;
    for(i=0;i<TC_PARTICLES_CAPACITY;i++){
        const TcParticle *q=s->particle+i;EftUPtcl *p=m->pool+i;
        if(q->word[40])memcpy(p,q->word,TC_PARTICLES_WORDS*4);else p->flags=0;
        p->next=q->next==TC_PARTICLES_NONE?NULL:m->pool+q->next;p->prev=q->prev==TC_PARTICLES_NONE?NULL:m->pool+q->prev;
    }
    for(i=0;i<count;i++){w[i]->head=s->head[i]==TC_PARTICLES_NONE?NULL:m->pool+s->head[i];w[i]->tail=s->tail[i]==TC_PARTICLES_NONE?NULL:m->pool+s->tail[i];w[i]->count=s->count[i];}
    m->next=s->cursor;m->used=s->used;return 1;
}
#endif
