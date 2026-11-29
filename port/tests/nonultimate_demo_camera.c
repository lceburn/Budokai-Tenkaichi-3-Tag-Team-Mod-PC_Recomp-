#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include DEMO_SOURCE
#include <assert.h>
#include <stdio.h>
static DemoCam camera;
DemoCam *gDemoCam=&camera;
static View active;
View *gBtlCamView=&active;
static BattleWork work;
static int blocked,applied,shakes;
static View *last;
static Mtx44 *lastViewMatrix;
BattleWork *Battle_GetWork(void){return &work;}
int Battle_CameraBlock(int id){assert(id==100);return blocked;}
int TagTeam_Active(void){return 1;}
int TagTeam_Count(void){return 2;}
int TagTeam_CinematicPaused(int actor){(void)actor;return 0;}
void View_Apply(View *v,int scissor){(void)scissor;last=v;gBtlCamView=v;applied++;}
void View_InitLayout(View *v,int layout){(void)v;(void)layout;}
void View_SetTransform(Mtx44 *a,Mtx44 *b,Vec4 *p,Vec4 *r){(void)a;(void)b;(void)p;(void)r;}
void View_UpdateMatrices(View *v,Vec4 *p){v->pos=*p;gBtlCamView=v;}
void Vec4_Copy(Vec4 *d,Vec4 *s){*d=*s;}
void Vec4_Set(Vec4 *d,float x,float y,float z,float w){*d=(Vec4){x,y,z,w};}
void Vec4_SetZeroW1(Vec4 *v){*v=(Vec4){0,0,0,1};}
void Mtx_StoreIdentity(Mtx44 *m){for(int i=0;i<4;i++)for(int j=0;j<4;j++)m->m[i][j]=i==j;}
void Mtx_Copy(Mtx44 *d,Mtx44 *s){*d=*s;}
void Mtx_Mul(Mtx44 *a,Mtx44 *b,Mtx44 *d){(void)b;*d=*a;}
void Mtx_InverseRT(Mtx44 *d,Mtx44 *s){*d=*s;}
void Mtx_RotateX(Mtx44 *d,Mtx44 *s,float a){(void)a;*d=*s;}
void Mtx_RotateY(Mtx44 *d,Mtx44 *s,float a){(void)a;*d=*s;}
void Mtx_RotateZ(Mtx44 *d,Mtx44 *s,float a){(void)a;*d=*s;}
void Vu0View_LoadMtx(Mtx44 *m){lastViewMatrix=m;}
void CamShake_Calc(CamShake *s,Vec4 *p,Vec4 *r){(void)s;*p=(Vec4){0};*r=(Vec4){0};}
void CamShake_Tick(CamShake *s){(void)s;shakes++;}
void *BtlCharApi_GetPlayer(void *id){return id;}
int BtlCharApi_HasMemberUnk70(void *p){(void)p;return 0;}
int BtlStage_IsReady(void){return 0;}
unsigned char *BtlObj_GetNode(void *obj,int idx){(void)idx;return obj;}
void BtlCharApi_GetCamUnk460(void *obj,Vec4 *v){(void)obj;*v=(Vec4){0};}
int BtlCam_TraceStage(Vec4 *p,Vec4 *e,Vec4 *t,float *f,int *obj){(void)p;(void)e;(void)t;(void)f;(void)obj;return 0;}
int main(void){
    unsigned char owner[0xA00]={0};*(int *)(owner+0x10)=100;
    DemoCamPose pose={0};DemoCamAnim anim={0};anim.defaults=&pose;anim.length=100;
    camera.anim=&anim;camera.chr=owner;camera.flags=DEMO_CAM_PLAYING|DEMO_CAM_AUTO;
    blocked=1;assert(!DemoCam_Update());assert(camera.time==2 && last==&active && shakes==1);
    assert(gBtlCamView==&active && lastViewMatrix==&active.world2view2);
    work.flags=BATTLE_FLAG_PAUSE;DemoCam_Update();assert(camera.time==2);work.flags=0;
    blocked=0;DemoCam_Update();assert(camera.time==4 && last==&camera.view);
    blocked=1;camera.fixed=1;gBtlCamView=&active;DemoCam_Update();assert(last==&active);
    camera.fixed=0;camera.chr=0;DemoCam_Update();assert(last==&camera.view);
    fighterDemo[0]=camera;fighterDemo[0].chr=owner;fighterDemo[0].time=0;
    fighterDemoTick[0]=-1;View view={0};view.pos.x=77;Vec4 eye={88,0,0,1};
    DemoCam_BeginFighterFrame();assert(!DemoCam_ApplyFighter(0,&view,&eye));
    assert(fighterDemo[0].time==2 && view.pos.x==77 && eye.x==88 && gDemoCam==&camera);
    assert(!DemoCam_ApplyFighter(0,&view,&eye));assert(fighterDemo[0].time==2);
    DemoCam_BeginFighterFrame();assert(!DemoCam_ApplyFighter(0,&view,&eye));assert(fighterDemo[0].time==4);
    blocked=0;DemoCam_BeginFighterFrame();assert(DemoCam_ApplyFighter(0,&view,&eye));
    puts("PASS actual demo camera: hidden animation advances once, pause preserved, display restored, ultimate/unowned shots unchanged, fighter output stays independent.");
}
