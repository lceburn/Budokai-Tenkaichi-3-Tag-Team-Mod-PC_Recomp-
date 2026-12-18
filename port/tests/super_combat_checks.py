"""Production Blast 2 eligibility and stock-spending checks under sanitizers."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[2]
s=(root/'src/battle/btl_char_coll_b.c').read_text()
a=s.index('s32 BtlColl_TrySuperDeflect(');b=s.index('/* Asks the fighter whether it knocks a blast away',a)
body=s[a:b]
act=(root/"src/battle/btl_char_action.c").read_text();a=act.index("void TagCombat_BeginSuperCost(");b=act.index("/* Native game state",a);body+=act[a:b]
prefix=r'''#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include "battle/tag_options.h"
#include "battle/tag_combat_options.h"
typedef int s32;
typedef struct {int side,stocks;struct {int current;} act;int work[20];} BtlCollChr;
typedef BtlCollChr BtlActChr;
typedef struct {int health;} BtlCollGauge;
static BtlCollGauge gauge={100000};
BtlCollGauge *BtlMember_GetActiveGauge(BtlCollChr *c){(void)c;return &gauge;}
typedef struct {int slot;} Owner;
typedef struct {int type;Owner *owner;void *task;} BtlCollHit;
#define BTL_HIT_TECH 1
static BtlCollChr fighter={0,300000};
static int cancel_enabled=1,ki_spent=0,swats=0,impacts=0;
void TagCombat_SuperSwatImpact(int id){assert(id==0);impacts++;}
static int enabled=1,stance=0x67,flag=1,motion=0xF7,dead=0,free_state=1,back=0,supported=1,missing,spent,sounds;
int Port_TagCinemaTest(void){return 0;}
void Port_TagClashTrace(int a,int b,int c,int d,int e){(void)a;(void)b;(void)c;(void)d;(void)e;}
int Port_TagOption(int id){return (id==TAG_OPT_SUPER_DEFLECT && enabled) || (id==TAG_OPT_SUPER_GUARD_CANCEL && cancel_enabled);}
int TagCombat_SuperProjectileSupported(void *task){return task && supported;}
BtlCollChr *BtlChar_FindByObjId(int id){(void)id;return missing?NULL:&fighter;}
int BtlAct_GetCurrent(BtlCollChr *c){(void)c;return stance;}
int BtlAnim_GetId(BtlCollChr *c){(void)c;return motion;}
int BtlChar_IsDead(BtlCollChr *c){(void)c;return dead;}
int BtlChar_TestFlag(BtlCollChr *c,int n){(void)c;return n==0x52 && flag;}
int BtlChar_IsFree(BtlCollChr *c){(void)c;return free_state;}
int BtlColl_GetHitDir(BtlCollChr *c,BtlCollHit *h,void *p){(void)c;(void)h;(void)p;return 0;}
int BtlColl_IsFacing(BtlCollChr *c,int dir){(void)c;(void)dir;return back;}
int BtlMember_HasBlast(BtlCollChr *c,int n){return c->stocks>=n;}
void BtlMember_SubBlast(BtlCollChr *c,int n){spent+=n;c->stocks-=n;}
int BtlSuper_GetKiCost(BtlActChr *c,int slot){(void)c;return slot*123;}
void BtlMember_SpendKi(BtlActChr *c,int n,int force){(void)c;assert(force==1);ki_spent+=n;}
void BtlChar_SetFlag(BtlCollChr *c,int n){(void)c;assert(n==0x6B);swats++;}
void BtlCharSnd_PlayCommon(BtlCollChr *c,int n){(void)c;(void)n;sounds++;}
void BtlChar_PlayVoice(BtlCollChr *c,int n){(void)c;(void)n;}
void BtlChar_SetFxBit(BtlCollChr *c,int n){(void)c;(void)n;}
void BtlEvent_Raise(int side,int n){(void)side;(void)n;}
'''
main=r'''int main(void){
 int a,m;Owner owner={2};BtlCollHit h={1,&owner,&fighter};
 fighter.act.current=0x106;TagCombat_MarkSuperLaunched(0,3);assert(!fighter.work[0]);
 TagCombat_MarkSuperLaunched(0,2);assert(fighter.work[0]==TAG_SUPER_LAUNCHED);fighter.work[0]=0;
 fighter.act.current=0x108;TagCombat_MarkSuperLaunched(0,4);assert(!fighter.work[0]);
 fighter.act.current=0x11B;TagCombat_MarkSuperLaunched(0,2);assert(!fighter.work[0]);
 fighter.act.current=0x38;TagCombat_MarkSuperLaunched(0,2);assert(!fighter.work[0]);
 assert(tagOptionInfo[TAG_OPT_SUPER_GUARD_CANCEL].initial==0);
 assert(tagOptionInfo[TAG_OPT_SUPER_DEFLECT].initial==0);
 assert(!TagOption_IsPresentation(TAG_OPT_SUPER_DEFLECT));
 assert(!TagOption_IsPresentation(TAG_OPT_SUPER_GUARD_CANCEL));
 assert(TAG_OPT_SUPER_GUARD_CANCEL==TAG_OPT_TRANSFORM_BURST+1);
 assert(TAG_OPT_SUPER_DEFLECT==TAG_OPT_SUPER_GUARD_CANCEL+1);
 for(a=0;a<0x140;a++)for(m=0;m<0x200;m++){
  int ranged=a>=0x106 && a<=0x114 && (a-0x106)%3!=2;
  int base=0x105+((a-0x106)%3)*0x22;
  int startup=ranged && m>=base && m<base+21 && (m-base)%7<2;
  assert(TagCombat_CanCancelSuper(a,m,0)==startup);
  assert(!TagCombat_CanCancelSuper(a,m,TAG_SUPER_LAUNCHED));
 }
 assert(BtlColl_TrySuperDeflect(0,&h));assert(fighter.stocks==200000 && spent==100000);
 owner.slot=3;assert(BtlColl_TrySuperDeflect(0,&h));assert(fighter.stocks==100000);
 assert(BtlColl_TrySuperDeflect(0,&h));assert(fighter.stocks==0);
 assert(!BtlColl_TrySuperDeflect(0,&h));assert(spent==300000 && sounds==3);
 fighter.stocks=99999;assert(!BtlColl_TrySuperDeflect(0,&h));
 fighter.stocks=300000;
 for(owner.slot=0;owner.slot<6;owner.slot++)if(owner.slot!=2 && owner.slot!=3)assert(!BtlColl_TrySuperDeflect(0,&h));
 owner.slot=2;enabled=0;assert(!BtlColl_TrySuperDeflect(0,&h));enabled=1;
 stance=0x38;assert(!BtlColl_TrySuperDeflect(0,&h));stance=0x67;
 motion=0xEF;assert(!BtlColl_TrySuperDeflect(0,&h));motion=0xF7;
 stance=0x3C;assert(!BtlColl_TrySuperDeflect(0,&h));stance=0x67;
 dead=1;assert(!BtlColl_TrySuperDeflect(0,&h));dead=0;
 gauge.health=0;assert(!BtlColl_TrySuperDeflect(0,&h));gauge.health=100000;
 back=1;assert(!BtlColl_TrySuperDeflect(0,&h));back=0;
 supported=0;assert(!BtlColl_TrySuperDeflect(0,&h));supported=1;
 missing=1;assert(!BtlColl_TrySuperDeflect(0,&h));missing=0;
 h.type=0;assert(!BtlColl_TrySuperDeflect(0,&h));h.type=1;
 h.task=NULL;assert(!BtlColl_TrySuperDeflect(0,&h));
 assert(!BtlColl_TrySuperDeflect(0,NULL));h.owner=NULL;assert(!BtlColl_TrySuperDeflect(0,&h));
 assert(fighter.stocks==300000 && spent==300000 && sounds==3 && swats==3 && impacts==3);
 for(a=0x106;a<=0x114;a++) {
  int slot=(a-0x106)%3+2;fighter.act.current=a;
  fighter.work[0]=fighter.work[5]=ki_spent=0;
  TagCombat_BeginSuperCost(&fighter,slot);
  if(TagCombat_IsRangedBlast2(a)) {
   assert(!ki_spent && fighter.work[5]==slot*123 && (fighter.work[0]&TAG_SUPER_COST_PENDING));
   TagCombat_MarkSuperLaunched(0,slot==2?3:2);assert(!ki_spent);
   TagCombat_MarkSuperLaunched(0,slot);assert(ki_spent==slot*123 && !fighter.work[5]);
   TagCombat_MarkSuperLaunched(0,slot);assert(ki_spent==slot*123);
  } else assert(ki_spent==slot*123 && !(fighter.work[0]&TAG_SUPER_COST_PENDING));
  fighter.work[0]=fighter.work[5]=ki_spent=0;cancel_enabled=0;
  TagCombat_BeginSuperCost(&fighter,slot);assert(ki_spent==slot*123);
  TagCombat_MarkSuperLaunched(0,slot);assert(ki_spent==slot*123);cancel_enabled=1;
 }
 puts("PASS super startup/launch policy, option ownership, exact successful stock cost and rejected contact cases");
}
'''
with tempfile.TemporaryDirectory() as d:
 c=Path(d)/'super.c';out=Path(d)/'super';c.write_text(prefix+body+main)
 subprocess.run(['gcc','-std=gnu99','-fsanitize=address,undefined','-fno-omit-frame-pointer','-I'+str(root/'include'),str(c),'-o',str(out)],check=True)
 subprocess.run([str(out)],check=True)
