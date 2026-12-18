#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "../../src/battle/eft_j.c"
#include <assert.h>
#include <stdio.h>
static int defender=-1,ended;
void TagCombat_GetSuperDeflectDir(int id,void *incoming,void *output){(void)incoming;defender=id;*(EftJVec *)output=(EftJVec){0,1,0,0};}
void Vec3_Scale(void *d,void *s,float f){EftJVec *a=d,*b=s;*a=(EftJVec){b->x*f,b->y*f,b->z*f,0};}
void Vec3_Add(void *d,void *a,void *b){EftJVec x=*(EftJVec *)a,y=*(EftJVec *)b;*(EftJVec *)d=(EftJVec){x.x+y.x,x.y+y.y,x.z+y.z,1};}
void Vec3_Sub(void *d,void *a,void *b){EftJVec x=*(EftJVec *)a,y=*(EftJVec *)b;*(EftJVec *)d=(EftJVec){x.x-y.x,x.y-y.y,x.z-y.z,0};}
void Vec3_Copy(void *d,void *s){*(EftJVec *)d=*(EftJVec *)s;}
int EftShot_TestBits(int id,int mask){(void)id;(void)mask;return 0;}
int BtlScene_IsCharStopped(int id){(void)id;return 0;}
void EftShot_SetHeldFlagA8(int id){(void)id;ended++;}
void EftEmit_UpdateAlive(EftJSet *s,void *e){(void)s;(void)e;}
void EftEmit_MarkKind6(EftJSet *s,void *e){(void)s;(void)e;}
void Port_TagBeamTrace(int a,int b,int c,int d,void *e,void *f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;}
void BtlCharApi_GetNodePos(int id,int node,void *out){assert(id>=7 && node==0x30);*(EftJVec *)out=(EftJVec){10,20,30,1};}
int main(void){
 EftBlast w={0};EftJSrc src={0};EftJDef def={0};EftJTask task={0};
 src.def=&def;src.objId=0;w.src=&src;w.speed=20;task.work=&w;task.pos=(Vec4){1,2,3,1};
 /* Tag bits at +4, not the derived result at +8. */
 task.unk4=0x40;task.hit=0;BtlEffect_RecordDeflector(&task,7);
 EftBlast_PostUpdate(&task);
 assert(defender==7 && ended==1 && w.flags&TAG_SUPER_DEFLECTED);
 assert(w.vel.x==0 && w.vel.y==20 && w.vel.z==0 && w.timer==0);
 assert(w.head.x==10 && w.head.y==20 && w.head.z==30 && w.muzzle.y==20 && w.swatLength==20);
 assert(!((unsigned char *)&task)[11] && w.deflector==7 && !(task.unk4&0x40));
 EftBlast_PostUpdate(&task);assert(ended==1);
 /* Another fighter may swat this live attack again, without ending a new
    action on the original caster or keeping stale multi-hit feedback. */
 task.unk4|=0x40|0x200|0x8000;task.hit=5;BtlEffect_RecordDeflector(&task,8);
 EftBlast_PostUpdate(&task);
 assert(w.deflector==8 && ended==1 && task.hit==0 && !(task.unk4&(0x40|0x200|0x8000)));
 task.hit=5;EftBlast_PostUpdate(&task);assert(w.flags&1);
 puts("PASS actual beam post-update consumes deflection tag once, uses the actual defender and anchors the outgoing beam at contact");
}
