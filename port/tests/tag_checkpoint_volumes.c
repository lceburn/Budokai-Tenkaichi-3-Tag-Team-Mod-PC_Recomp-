#include "../include/tag_checkpoint_volumes.h"
#include "battle/col_b.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
void Vec4_Sub(CpVec *o,CpVec *a,CpVec *b){o->x=a->x-b->x;o->y=a->y-b->y;o->z=a->z-b->z;o->w=a->w-b->w;}
void Vec4_Copy(CpVec *o,CpVec *a){*o=*a;}
f32 Vec3_LengthSq(CpVec *v){return v->x*v->x+v->y*v->y+v->z*v->z;}
#include "tag_checkpoint_volumes_engine.inc"
typedef struct Fixture {unsigned char object[TC_VOL_OBJECT_BYTES] __attribute__((aligned(16)));unsigned char work[TC_VOL_WORK_BYTES] __attribute__((aligned(16)));unsigned char part[TC_VOL_PARTS][TC_VOL_PART_BYTES] __attribute__((aligned(16)));} Fixture;
static Fixture source,target,before;static TcVolumeBinding sb,tb;static TcVolumes state,decoded;static unsigned char packet[TC_VOL_PACKET_MAX],again[TC_VOL_PACKET_MAX],bad[TC_VOL_PACKET_MAX];
static void put(unsigned char *p,unsigned x){memcpy(p,&x,4);}static unsigned get(const unsigned char *p){unsigned x;memcpy(&x,p,4);return x;}
static void shape(unsigned char *s,unsigned char *obb,float x){CpSphere *sp=(CpSphere *)s;CpObb *box=(CpObb *)obb;sp->pos.x=x;sp->pos.w=1;sp->radius=3;sp->radiusSq=9;box->center.x=x;box->half.x=box->half.y=box->half.z=3;box->axis[0].x=box->axis[1].y=box->axis[2].z=1;put(obb+12,0x7fc00000);}
static void setup(Fixture *f,TcVolumeBinding *b,unsigned n,unsigned spheres,unsigned boxes,float x,unsigned address){unsigned i;memset(f,0,sizeof(*f));memset(b,0,sizeof(*b));b->object=f->object;b->work=f->work;b->objectBytes=sizeof(f->object);b->workBytes=sizeof(f->work);b->count=n;
 for(i=0;i<n;i++){unsigned flags=i+1==n;put(f->part[i],flags);put(f->part[i]+4,i);put(f->part[i]+8,address+i*16);put(f->part[i]+12,address+0x10000+i*16);shape(f->part[i]+0x20,f->part[i]+0x40,x);b->part[i]=(TcVolumeLocalPart){i,flags,f->part[i],sizeof(f->part[i])};}
 for(i=0;i<spheres;i++)shape(f->work+0x20+i*32,f->work+0x280,x);for(i=0;i<boxes;i++)shape(f->work+0x20,f->work+0x280+i*0x190,x);
 put(f->work+0x2030,spheres);put(f->work+0x2034,boxes);put(f->work+0x18,0xaabbccdd);}
int main(void){unsigned n,k,i;size_t bytes,other;CpSphere probe={0};CpVec normal={0},point={0};float depth=0;probe.pos.x=100;probe.pos.w=1;probe.radius=1;
 for(k=0;k<4;k++){n=k==0?0:k==1?1:k==2?7:169;setup(&source,&sb,n,k==2?19:1,k==3?19:0,100,0x11000000);if(k==3)put(source.work+0x2030,0);if(k==0)put(source.work+0x2030,0);
  setup(&target,&tb,n,1,1,400,0x22000000);assert(TcVolumes_Capture(&sb,&state) && TcVolumes_Encode(&state,packet,sizeof(packet),&bytes) && TcVolumes_Decode(packet,bytes,&decoded));
  if(k==3)assert(bytes==TC_VOL_PACKET_MAX);
  if(n){assert(!ColSphere_TestSphere(&probe,(CpSphere *)(target.part[0]+0x20)));assert(!ColSphere_ContactObb(&probe,(CpObb *)(target.part[0]+0x40),&normal,&point,&depth));}
  assert(TcVolumes_Apply(&decoded,&tb));assert(TcVolumes_Capture(&tb,&state) && TcVolumes_Encode(&state,again,sizeof(again),&other) && other==bytes && !memcmp(packet,again,bytes));
  if(n){assert(get(target.part[0]+8)==0x22000000 && get(target.part[0]+12)==0x22010000);assert(ColSphere_TestSphere(&probe,(CpSphere *)(target.part[0]+0x20)));assert(ColSphere_ContactObb(&probe,(CpObb *)(target.part[0]+0x40),&normal,&point,&depth));assert(get(target.part[0]+0x40+12)==0x7fc00000);}
  if(state.spheres)assert(ColSphere_TestSphere(&probe,(CpSphere *)(target.work+0x20)));if(state.boxes)assert(ColSphere_ContactObb(&probe,(CpObb *)(target.work+0x280),&normal,&point,&depth));
  if(!state.spheres)assert(get(target.work+0x20)==0x43c80000);if(!state.boxes)assert(get(target.work+0x280)==0x43c80000);assert(get(target.work+0x18)==0xaabbccdd);
  before=target;for(i=0;i<bytes;i++)assert(!TcVolumes_Decode(packet,i,&decoded));
  memcpy(bad,packet,bytes);put(bad+16,20);assert(!TcVolumes_Decode(bad,bytes,&decoded));
  if(n){decoded=state;decoded.part[n-1].obb[94]=0x7fc00000;assert(!TcVolumes_Apply(&decoded,&tb) && !memcmp(&before,&target,sizeof(target)));tb.part[n-1].node^=1;assert(!TcVolumes_Apply(&state,&tb) && !memcmp(&before,&target,sizeof(target)));tb.part[n-1].node^=1;}
 }
 puts("PASS 0/1/7/169 model parts and full active-volume capacity; restored native sphere/OBB hit queries; receiver links/padding/inactive slots retained; malformed late geometry rejected before writes");return 0;}
