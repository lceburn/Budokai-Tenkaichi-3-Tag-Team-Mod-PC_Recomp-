#ifndef TAG_CHECKPOINT_PARTICLE_FIXTURE_H
#define TAG_CHECKPOINT_PARTICLE_FIXTURE_H
#include "battle/tag_checkpoint_particles_native.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
typedef struct Fixture {EftUPtclMgr mgr;EftUPtcl pool[TC_PARTICLES_CAPACITY];EftUPtclWork emitter[TC_PARTICLES_EMITTERS];} Fixture;
static Fixture source,target,before;
static EftUPtclWork *sm[TC_PARTICLES_EMITTERS],*tm[TC_PARTICLES_EMITTERS];
EftUPtclMgr *gEftPtcl;
/* The actual step routine is extracted verbatim. These vector services and a
   controlled random stream isolate its continuation and random-call schedule;
   they do not claim PS2 floating-point or renderer equivalence. */
static uint32_t randomState;static unsigned randomCalls;
static int ParticleRand(void){randomState=randomState*1103515245u+12345u;randomCalls++;return randomState>>1;}
static void Vec4_Copy(Vec4 *o,Vec4 *v){memcpy(o,v,16);}
static void Vec3_Add(Vec4 *o,Vec4 *a,Vec4 *b){o->x=a->x+b->x;o->y=a->y+b->y;o->z=a->z+b->z;}
static void Vec4_Add(Vec4 *o,Vec4 *a,Vec4 *b){o->x=a->x+b->x;o->y=a->y+b->y;o->z=a->z+b->z;o->w=a->w+b->w;}
static void Vec4_Scale(Vec4 *o,Vec4 *v,float k){o->x=v->x*k;o->y=v->y*k;o->z=v->z*k;o->w=v->w*k;}
static void Vec4_Clamp(Vec4 *o,Vec4 *v,float a,float b){unsigned i;float *x=(float *)o,*y=(float *)v;for(i=0;i<4;i++)x[i]=y[i]<a?a:y[i]>b?b:y[i];}
static void Vec3_ScaleAdd(Vec4 *o,Vec4 *v,Vec4 *b,float k){o->x=b->x+v->x*k;o->y=b->y+v->y*k;o->z=b->z+v->z*k;}
static void Vec3_Normalize(Vec4 *o,Vec4 *v){float n=sqrtf(v->x*v->x+v->y*v->y+v->z*v->z);assert(n>0);o->x=v->x/n;o->y=v->y/n;o->z=v->z/n;}
#define V(p) ((Vec4 *)(p))
#define RAND_MAX_F 2147483647.0f
#define rand ParticleRand
#include "tag_checkpoint_particles_engine.inc"
#undef rand
static TcParticles state,decoded,bad,prior,left,right;
static unsigned char packet[TC_PARTICLES_PACKET_MAX],again[TC_PARTICLES_PACKET_MAX];
static void put(unsigned char *p,uint32_t x){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(x>>(i*8));}
static void setup(Fixture *f,EftUPtclWork **map){
    unsigned i;memset(f,0,sizeof(*f));f->mgr.pool=f->pool;
    for(i=0;i<TC_PARTICLES_EMITTERS;i++)map[i]=f->emitter+i;
}
static unsigned alloc(Fixture *f,EftUPtclWork **map,unsigned owner){
    EftUPtcl *p;gEftPtcl=&f->mgr;p=EftPtcl_AllocPtcl(map[owner]);if(!p)return UINT32_MAX;
    p->flags=1;map[owner]->count++;return p-f->pool;
}
static void same(unsigned count){
    assert(TagCheckpointParticles_Capture(&source.mgr,sm,count,&left));
    assert(TagCheckpointParticles_Capture(&target.mgr,tm,count,&right));
    assert(!memcmp(&left,&right,sizeof(left)));
}
static void reject(unsigned count){
    before=target;assert(!TagCheckpointParticles_Apply(&bad,&target.mgr,tm,count));
    assert(!memcmp(&before,&target,sizeof(target)));
}
static void continuation(void){
    static EftUPtclDef sd[3],td[3];unsigned i,j,t,callsA=0,callsB=0;uint32_t rngA=7,rngB=7;
    setup(&source,sm);setup(&target,tm);memset(sd,0,sizeof(sd));
    for(i=0;i<3;i++){
        EftUPtclWork *w=sm[i];sd[i].flags=8|0x20|2;sd[i].shape=1;sd[i].cols=2;
        w->arg.def=sd+i;w->arg.size=1;w->arg.pos.x=i*4;w->flags=0x20|0x40|0x200;
        w->frames=4;w->animFrames=4;w->du=w->dv=0.5f;
        w->cur.spin2=0.03f;w->cur.spin2Range=0.1f;
        w->cur.widthPulseLo=w->cur.heightPulseLo=0.5f;w->cur.widthPulseRange=w->cur.heightPulseRange=0.5f;
        w->cur.widthPulseTime=w->cur.heightPulseTime=w->cur.pulseTime=3;
        for(j=0;j<3;j++){w->cur.pulseLo[j]=0.5f;w->cur.pulseRange[j]=0.5f;}
    }
    for(i=0;i<100;i++){
        EftUPtcl *p=source.pool+alloc(&source,sm,i%3);p->age=(i%4)*0.25f;p->life=8+i%7;p->split=3+(i%5)*0.5f;
        p->fadeIn=2;p->fadeOutAt=p->life-2;p->fadeOut=p->fadeOutT=2;p->axis.z=1;p->accel.x=0.001f;p->spin=0.02f;
        p->colorStart.x=p->colorStart.y=p->colorStart.z=100;p->colorStart.w=128;p->colorDelta.x=-50;
        for(j=0;j<3;j++){p->speedKey[j]=0.1f*(j+1);p->widthKey[j]=2+j;p->heightKey[j]=1+j;}
    }
    /* Capture already-moving particles, with random spin transitions still ahead. */
    randomState=rngA;randomCalls=0;gEftPtcl=&source.mgr;
    for(t=0;t<2;t++)for(i=0;i<3;i++)EftPtcl_StepPtcls(sm[i],sm[i]);
    assert(!randomCalls);rngA=rngB=randomState;
    memcpy(td,sd,sizeof(sd));
    for(i=0;i<3;i++){
        *tm[i]=*sm[i];tm[i]->head=tm[i]->tail=NULL;tm[i]->count=0;tm[i]->arg.def=td+i;
    }
    assert(TagCheckpointParticles_Capture(&source.mgr,sm,3,&state) && TagCheckpointParticles_Apply(&state,&target.mgr,tm,3));same(3);
    for(t=0;t<24;t++){
        for(i=0;i<3;i++){sm[i]->arg.pos.x+=0.1f;tm[i]->arg.pos.x=sm[i]->arg.pos.x;}
        randomState=rngA;randomCalls=0;gEftPtcl=&source.mgr;for(i=0;i<3;i++)EftPtcl_StepPtcls(sm[i],sm[i]);rngA=randomState;callsA+=randomCalls;
        randomState=rngB;randomCalls=0;gEftPtcl=&target.mgr;for(i=0;i<3;i++)EftPtcl_StepPtcls(tm[i],tm[i]);rngB=randomState;callsB+=randomCalls;
        assert(rngA==rngB && callsA==callsB);same(3);assert(tm[0]->arg.def==td);
    }
    assert(callsA==100 && !source.mgr.used && !target.mgr.used);
}

#endif
