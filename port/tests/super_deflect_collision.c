#define PORT 1
#define PORT_FIGHTER_CAPACITY 15
#include "../../src/battle/eft_a.c"
#include <assert.h>
#include <stdio.h>
int main(void){
 EftHitRec rec={0};EftHitTask task={0};EftHitSrc src={0};EftHitDef def={0};int mode;
 rec.task=&task;rec.src=&src;src.def=&def;def.cls=1;rec.type=EFT_HIT_TECH;
 for(mode=0;mode<3;mode++)assert(EftHit_CanHit(&rec,mode));
 task.flags=EFT_TASK_DEFLECTED;
 for(mode=0;mode<3;mode++)assert(!EftHit_CanHit(&rec,mode));
 rec.type=EFT_HIT_BLAST;
 for(mode=0;mode<3;mode++)assert(!EftHit_CanHit(&rec,mode));
 task.flags=0;
 for(mode=0;mode<3;mode++)assert(EftHit_CanHit(&rec,mode));
 rec.task=0;assert(!EftHit_CanHit(&rec,1));
 puts("PASS actual collision-pass gating prevents repeated contact/charge/clash after a super deflection and preserves normal ki eligibility");
}
