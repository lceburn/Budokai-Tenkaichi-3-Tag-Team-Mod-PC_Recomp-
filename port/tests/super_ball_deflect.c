#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "../../src/battle/eft_o_b.c"
#include <assert.h>
#include <stdio.h>
static int defender=-1,turns;
void TagCombat_GetSuperDeflectDir(int id,void *incoming,void *output){(void)incoming;defender=id;turns++;*(EftOVec *)output=(EftOVec){0,1,0,0};}
void Vec3_Scale(void *d,void *s,float f){EftOVec *a=d,*b=s;*a=(EftOVec){b->x*f,b->y*f,b->z*f,0};}
void Vec3_Copy(void *d,void *s){*(EftOVec *)d=*(EftOVec *)s;}
void Vec4_Copy(void *d,void *s){*(EftOVec *)d=*(EftOVec *)s;}
int BtlScene_IsCharStopped(int id){(void)id;return 0;}
int EftEmit_UpdateAlive(EftOSet *s,void *e){(void)s;(void)e;return 0;}
void BtlCharApi_GetNodePos(int id,int node,void *out){assert(id>=7 && node==0x30);*(EftOVec *)out=(EftOVec){10,20,30,1};}
int main(void){
 EftBlastObj w={0};EftOSrc src={0};EftOTask task={0};
 src.objId=0;w.src=&src;w.speed=20;task.work=&w;task.pos=(Vec4){1,2,3,1};
 task.flags=0x40;task.result=0;BtlEffect_RecordDeflector(&task,9);
 EftBlastObj_PostUpdate(&task);
 assert(defender==9 && turns==1 && (w.flags&TAG_SUPER_DEFLECTED));
 assert(!(w.flags&EFT_BLASTOBJ_NO_HIT) && !(w.flags&EFT_BLASTOBJ_TIMED));
 assert(w.pose.vel.x==0 && w.pose.vel.y==20 && w.pose.vel.z==0);
 assert(w.pose.pos.x==10 && w.pose.pos.y==20 && w.pose.pos.z==30);
 assert(!((unsigned char *)&task)[11] && w.deflector==9 && !(task.flags&0x40));
 EftBlastObj_PostUpdate(&task);assert(turns==1);
 task.flags|=0x40|0x200|0x8000;task.result=5;BtlEffect_RecordDeflector(&task,8);
 EftBlastObj_PostUpdate(&task);
 assert(w.deflector==8 && turns==2 && task.result==0 && !(task.flags&(0x40|0x200|0x8000)));
 task.result=5;EftBlastObj_PostUpdate(&task);assert(w.flags&EFT_BLASTOBJ_STOP);
 puts("PASS actual ball post-update redirects once from contact and keeps collision enabled and separates persistent ownership from the hit counter");
}
