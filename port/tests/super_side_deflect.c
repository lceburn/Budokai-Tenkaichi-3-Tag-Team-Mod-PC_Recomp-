#include "../../src/battle/btl_capi_a.c"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static BtlCapiChr fighter;
static BtlCapiPose pose;
static float rolls[2];static int draws,missing;
BtlCapiChr *BtlChar_FindByObjId(int id){assert(id==7);return missing?NULL:&fighter;}
BtlCapiPose *BtlChar_GetPos(BtlCapiChr *chr){assert(chr==&fighter);return &pose;}
float BtlChar_RandF(void){assert(draws<2);return rolls[draws++];}
float Mathf_Sin(float x){return sinf(x);}
float Mathf_Cos(float x){return cosf(x);}
void Vec4_SetZero(Vec4 *out){*out=(Vec4){0,0,0,0};}
void Vec3_Normalize(Vec4 *out,Vec4 *in){float n=sqrtf(in->x*in->x+in->y*in->y+in->z*in->z);*out=(Vec4){in->x/n,in->y/n,in->z/n,0};}
int main(void){
 int yaw,pitch,sample,left=0,right=0;
 for(yaw=0;yaw<16;yaw++)for(pitch=-4;pitch<=4;pitch++)for(sample=0;sample<100;sample++) {
  float a=yaw*0.39269908f,p=pitch*0.35f;Vec4 in={sinf(a)*cosf(p),sinf(p),cosf(a)*cosf(p),0},out=in;
  draws=0;rolls[0]=sample/100.f;rolls[1]=(sample*17%100)/100.f;
  TagCombat_GetSuperDeflectDir(7,&out,&out);
  assert(draws==2 && out.w==0 && out.y>0);
  assert(fabsf(out.x*out.x+out.y*out.y+out.z*out.z-1)<0.00001f);
  assert(fabsf(in.x*out.x+in.y*out.y+in.z*out.z)<0.6f);
  assert(fabsf((in.x*out.x+in.z*out.z)/cosf(p))<0.27f);
  if(in.z*out.x-in.x*out.z>0)right++;else left++;
 }
 assert(left>0 && right>0);
 {Vec4 in={0,-1,0,0},out;pose.rot.y=1.0f;draws=0;TagCombat_GetSuperDeflectDir(7,&in,&out);assert(draws==2 && isfinite(out.x) && isfinite(out.y) && isfinite(out.z));
  in=(Vec4){0,0,0,0};draws=0;TagCombat_GetSuperDeflectDir(7,&in,&out);assert(draws==2 && isfinite(out.x));
  missing=1;draws=0;TagCombat_GetSuperDeflectDir(7,&in,&out);assert(!draws && out.x==0 && out.y==0 && out.z==0);}
 puts("PASS production sideways deflection: varied left/right angles, bounded away from reverse, unit vectors, aliased input/output, vertical fallback and exactly two RNG draws");
}
