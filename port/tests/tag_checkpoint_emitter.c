#include "tag_checkpoint_particle_fixture.h"
#include "battle/tag_checkpoint_emitter_native.h"
typedef struct EmitterTestTask {EftUPtclWork *work;int dead;} EmitterTestTask;
static int stopped;static unsigned uploadCalls,zeroEmissions;
static int BtlScene_IsEffectStopped(s32 actor,s32 type){assert(actor==0 && type==2);return stopped;}
static void BtlTask_SetDead(EmitterTestTask *t){t->dead=1;}
/* This fixture tests existing particles and the emitter's scheduling/lifetime.
   Its zero emission count deliberately avoids claiming new-particle spawning. */
s32 EftPtcl_Spawn(EftUPtclWork *w,EftUPtclWork *w2,s32 n){(void)w;(void)w2;assert(n==0);zeroEmissions++;return 1;}
void EftPtcl_UploadTexture(EftUPtclWork *w,EftUPtclWork *w2){(void)w;(void)w2;uploadCalls++;}
void EftPtcl_BlendKeys(EftUPtclWork *w){(void)w;assert(0);}
void EftPtcl_SetKey(EftUPtclCur *c,EftUPtclWork *w,s32 k){(void)c;(void)w;(void)k;assert(0);}
#define EftPtclWork EftUPtclWork
#define EftPtclCur EftUPtclCur
#define EftPtclDef EftUPtclDef
#define EftVTask EmitterTestTask
#define EFT_PTCL_MAX 500
#define EFT_PTCL_STOPPING 2
#define EFT_PTCL_DEAD 4
#define EFT_PTCL_ENDLESS 8
#define EFT_PTCL_LINGER 0x100
#define EFTV_RAND01() ((f32)ParticleRand()/RAND_MAX_F)
#include "tag_checkpoint_emitter_engine.inc"
#undef EftVTask
typedef struct Resources {EftSet set;EftSetHead head;EftSetGroupDef group;EftSetDef part[40];EftUPtclDef def;EftUPtclDef2 def2;unsigned char texture[0x108];} Resources;
static Resources sr,tr;
static TcEmitter emitter,unpacked,checkA,checkB,badEmitter,previous;
static unsigned char emitterPacket[TC_EMITTER_PACKET_BYTES];
static TcEmitterResourceContext resources(Resources *r,EftUPtclWork *w){
    TcEmitterResourceContext c={0,3,0,3,&r->set};memset(r,0,sizeof(*r));
    r->head.mask=1u<<5;r->head.nParts=1;r->set.head=&r->head;r->set.parts=r->part;r->set.array[1]=r->texture;r->set.count[1]=1;
    r->group.kind=5;r->group.nParts=r->group.nRes=1;r->set.group[5].entry=&r->group;r->set.group[5].cat=1;
    r->set.pair[0].a=(s32 *)&r->def;r->set.pair[0].b=(s32 *)&r->def2;r->def.flags=8|0x20|2;r->def.shape=1;r->def.cols=2;
    w->arg.objId=0;w->arg.texIdx=0;w->arg.res=(EftUPtclRes *)r->texture;w->arg.def=&r->def;w->arg.def2=&r->def2;return c;
}
int main(void){
    TcEmitterResourceContext a,b;EmitterTestTask taskA,taskB;EftUPtclWork *w,*v,snapshot;unsigned i,j,t,callsA=0,callsB=0;uint32_t rngA=7,rngB=7;
    setup(&source,sm);setup(&target,tm);w=sm[0];v=tm[0];a=resources(&sr,w);b=resources(&tr,v);
    w->arg.size=1;w->arg.life=2;w->flags=1|0x20|0x40|0x200;w->type=2;w->frames=4;w->animFrames=4;w->du=w->dv=0.5f;
    w->life=10;w->startDelay=1;w->stopDelay=2;w->cur.interval=1.5f;
    w->cur.spin2=0.03f;w->cur.spin2Range=0.1f;w->cur.widthPulseLo=w->cur.heightPulseLo=0.5f;
    w->cur.widthPulseRange=w->cur.heightPulseRange=0.5f;w->cur.widthPulseTime=w->cur.heightPulseTime=w->cur.pulseTime=3;
    for(i=0;i<3;i++){w->cur.pulseLo[i]=0.5f;w->cur.pulseRange[i]=0.5f;}
    for(i=0;i<100;i++){
        EftUPtcl *p=source.pool+alloc(&source,sm,0);p->age=(i%4)*0.25f;p->life=8+i%7;p->split=3+(i%5)*0.5f;
        p->fadeIn=2;p->fadeOutAt=p->life-2;p->fadeOut=p->fadeOutT=2;p->axis.z=1;p->accel.x=0.001f;p->spin=0.02f;
        p->colorStart.x=p->colorStart.y=p->colorStart.z=100;p->colorStart.w=128;p->colorDelta.x=-50;
        for(j=0;j<3;j++){p->speedKey[j]=0.1f*(j+1);p->widthKey[j]=2+j;p->heightKey[j]=1+j;}
    }
    randomState=rngA;randomCalls=0;gEftPtcl=&source.mgr;for(t=0;t<2;t++)EftPtcl_StepPtcls(w,w);assert(!randomCalls);rngA=rngB=randomState;
    v->cur.interval=-99;v->arg.pad3C=0x1234;v->cur.pad12C=42;v->unk1EC=43;v->unk218=44;v->unk1DF=0xa5;v->tex0=12345;
    assert(TagCheckpointEmitter_Capture(&a,0,w,&emitter) && TcEmitter_Encode(&emitter,emitterPacket,sizeof(emitterPacket)) && TcEmitter_Decode(emitterPacket,sizeof(emitterPacket),&unpacked));
    assert(TagCheckpointEmitter_Apply(&b,&unpacked,v));
    assert(v->arg.res==(EftUPtclRes *)tr.texture && v->arg.def==&tr.def && v->arg.def2==&tr.def2 && v->tex0==12345);
    assert(v->arg.pad3C==0x1234 && v->cur.pad12C==42 && v->unk1EC==43 && v->unk218==44 && v->unk1DF==0xa5);
    snapshot=*v;badEmitter=emitter;badEmitter.word[127]=0x7fc00000;assert(!TagCheckpointEmitter_Apply(&b,&badEmitter,v) && !memcmp(v,&snapshot,sizeof(snapshot)));
    badEmitter=emitter;badEmitter.word[36]=0;assert(!TagCheckpointEmitter_Apply(&b,&badEmitter,v));
    badEmitter=emitter;badEmitter.word[117]=0xc0000000;assert(!TagCheckpointEmitter_Apply(&b,&badEmitter,v));
    badEmitter=emitter;badEmitter.word[110]|=0x400;assert(!TagCheckpointEmitter_Apply(&b,&badEmitter,v));
    badEmitter=emitter;badEmitter.word[8]=1;assert(!TagCheckpointEmitter_Apply(&b,&badEmitter,v) && !memcmp(v,&snapshot,sizeof(snapshot)));
    previous=unpacked;for(i=0;i<TC_EMITTER_PACKET_BYTES;i++)assert(!TcEmitter_Decode(emitterPacket,i,&unpacked));
    emitterPacket[16]=1;assert(!TcEmitter_Decode(emitterPacket,sizeof(emitterPacket),&unpacked) && !memcmp(&previous,&unpacked,sizeof(previous)));emitterPacket[16]=0;
    assert(TagCheckpointParticles_Capture(&source.mgr,sm,1,&state) && TagCheckpointParticles_Apply(&state,&target.mgr,tm,1));same(1);
    taskA.work=w;taskA.dead=0;taskB.work=v;taskB.dead=0;
    for(t=0;t<40;t++){
        stopped=t==5 || t==6;w->arg.pos.x+=0.1f;v->arg.pos.x=w->arg.pos.x;
        randomState=rngA;randomCalls=0;gEftPtcl=&source.mgr;if(!taskA.dead)EftPtcl_Update(&taskA);rngA=randomState;callsA+=randomCalls;
        randomState=rngB;randomCalls=0;gEftPtcl=&target.mgr;if(!taskB.dead)EftPtcl_Update(&taskB);rngB=randomState;callsB+=randomCalls;
        assert(rngA==rngB && callsA==callsB && taskA.dead==taskB.dead);same(1);
        assert(TagCheckpointEmitter_Capture(&a,0,w,&checkA) && TagCheckpointEmitter_Capture(&b,0,v,&checkB) && !memcmp(&checkA,&checkB,sizeof(checkA)));
    }
    assert(callsA==100 && !source.mgr.used && !target.mgr.used && taskA.dead && taskB.dead && zeroEmissions>0 && uploadCalls>0 && v->tex0==12345);
    puts("PASS emitter runtime plus particle pool at different addresses: 40 real emitter updates, emission scheduling with zero births, pause/delays/lifetime/death request, 100 controlled spin draws; local resources/textures/padding retained. Constructors, new particle births, task teardown and full battle restore remain unproven.");return 0;
}
