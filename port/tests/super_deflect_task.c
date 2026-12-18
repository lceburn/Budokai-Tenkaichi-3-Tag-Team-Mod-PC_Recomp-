#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "../../src/battle/eft_det_a.c"
#include <assert.h>
#include <stdio.h>
void EftBlast_Update(void *p){(void)p;}
void EftBlastObj_Update(EftOTask *p){(void)p;}
static void rush(BtlTask *p){(void)p;}
int main(void){
 BtlTask task={0};BtlTaskCls cls={0};EftBlast work={0};
 task.cls=&cls;task.work=&work;
 cls.update=(void (*)(BtlTask *))EftBlast_Update;assert(TagCombat_SuperProjectileSupported(&task));
 cls.update=(void (*)(BtlTask *))EftBlastObj_Update;assert(TagCombat_SuperProjectileSupported(&task));
 cls.update=rush;assert(!TagCombat_SuperProjectileSupported(&task));
 cls.update=(void (*)(BtlTask *))EftBlast_Update;task.bits=1;assert(!TagCombat_SuperProjectileSupported(&task));
 task.bits=0;task.work=0;assert(!TagCombat_SuperProjectileSupported(&task));
 task.work=&work;task.cls=0;assert(!TagCombat_SuperProjectileSupported(&task));
 assert(!TagCombat_SuperProjectileSupported(0));
 cls.update=(void (*)(BtlTask *))EftBlast_Update;task.cls=&cls;task.work=&work;work.flags=TAG_SUPER_DEFLECTED;work.deflector=4;task.unkB=2;assert(TagCombat_SuperDeflectedBy(&task)==4 && task.unkB==2);work.flags=0;assert(TagCombat_SuperDeflectedBy(&task)==-1);
 puts("PASS actual projectile-class gate accepts beams/balls and rejects rush, dead, missing-class and missing-work tasks");
}
