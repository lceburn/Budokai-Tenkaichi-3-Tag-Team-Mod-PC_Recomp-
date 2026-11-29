/* Included after the production ChrCam_Update body by the test runner. */
#include <assert.h>
#include <stdio.h>
static int blocked,cut,hold,previousHold,carriedHold,cutSteps,freeSteps,lockSteps,fixedSteps,shakeSteps,locked;
int Battle_CameraBlock(int id){(void)id;return blocked;}
static int TagCamera_FreeLook(ChrCamChr *c){(void)c;return 0;}
int BtlChar_TestFlag(ChrCamChr *c,int f){(void)c;return f==0xCC?hold:f==5?locked:f==0xDC?1:0;}
int BtlChar_TestPrevFlag(ChrCamChr *c,int f){(void)c;return f==0xD3?previousHold:0;}
void BtlChar_SetFlag(ChrCamChr *c,int f){(void)c;if(f==0xD3)carriedHold++;}
int ChrCam_IsCutActive(ChrCamChr *c){(void)c;return cut;}
void ChrCam_CalcCut(ChrCamChr *c,Vec4 *e,Vec4 *r,Vec4 *t){(void)c;cutSteps++;*e=(Vec4){500,0,0,1};*r=(Vec4){0};*t=(Vec4){0};}
void ChrCam_CalcFree(ChrCamChr *c,Vec4 *e,Vec4 *r,Vec4 *t){(void)c;freeSteps++;*e=(Vec4){10,0,0,1};*r=(Vec4){0};*t=(Vec4){0};}
void ChrCam_CalcLockOn(ChrCamChr *c,Vec4 *e,Vec4 *r,Vec4 *t){lockSteps++;ChrCam_CalcFree(c,e,r,t);}
void ChrCam_CalcFixed(ChrCamChr *c,Vec4 *e,Vec4 *r,Vec4 *t){fixedSteps++;ChrCam_CalcFree(c,e,r,t);}
void CamShake_Calc(CamShake *s,Vec4 *p,Vec4 *r){(void)s;*p=(Vec4){0};*r=(Vec4){0};}
void CamShake_Tick(CamShake *s){(void)s;shakeSteps++;}
float BtlStage_GetRadius(void){return 10000;}
float BtlUtil_LengthXZ(Vec4 *v){(void)v;return 0;}
float ChrCam_GetRate(ChrCamChr *c,Vec4 *e,Vec4 *t){(void)c;(void)e;(void)t;return 1;}
float ChrCam_CalcRate(ChrCamChr *c,Vec4 *e,Vec4 *t){return ChrCam_GetRate(c,e,t);}
void ChrCam_KeepBehindHead(ChrCamChr *c,Vec4 *e,Vec4 *r){(void)c;(void)e;(void)r;}
int BtlCam_TraceStage(Vec4 *p,Vec4 *e,Vec4 *t,float *f,int *obj){(void)t;(void)f;(void)obj;*p=*e;return 0;}
void ChrCam_TurnToOpponent(ChrCamChr *c,Vec4 *r){(void)c;(void)r;}
void Vec4_Copy(Vec4 *d,Vec4 *s){*d=*s;}
void Vec4_Add(Vec4 *d,Vec4 *a,Vec4 *b){for(int i=0;i<4;i++)((float *)d)[i]=((float *)a)[i]+((float *)b)[i];}
void Vec4_Sub(Vec4 *d,Vec4 *a,Vec4 *b){for(int i=0;i<4;i++)((float *)d)[i]=((float *)a)[i]-((float *)b)[i];}
void Vec4_Scale(Vec4 *d,Vec4 *s,float f){for(int i=0;i<4;i++)((float *)d)[i]=((float *)s)[i]*f;}
void Vec4_Lerp(Vec4 *d,Vec4 *a,Vec4 *b,float f){for(int i=0;i<4;i++)((float *)d)[i]=((float *)a)[i]*f+((float *)b)[i]*(1-f);}
void BtlUtil_WrapAngles(Vec4 *d,Vec4 *s){*d=*s;}
int main(void){
    ChrCamChr c={0};cut=1;blocked=1;
    ChrCam_Update(&c);assert(cutSteps==1 && freeSteps==1 && c.cam.pos.x==10 && shakeSteps==1);
    locked=1;ChrCam_Update(&c);assert(cutSteps==2 && lockSteps==1 && c.cam.pos.x==10);
    hold=1;previousHold=1;ChrCam_Update(&c);
    assert(cutSteps==2 && carriedHold==1 && lockSteps==2 && shakeSteps==3);
    hold=0;blocked=0;ChrCam_Update(&c);
    assert(cutSteps==3 && c.cam.pos.x==500 && lockSteps==2);
    cut=0;ChrCam_Update(&c);assert(fixedSteps==1);
    blocked=1;ChrCam_Update(&c);assert(fixedSteps==1 && lockSteps==3);
    puts("PASS actual ChrCam_Update: follow views replace cuts/fixed shots, cut clock and hold flags preserved, shake once, default/ultimate path intact.");
}
