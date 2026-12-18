/* Opt-in native dispatcher / live transformation regressions. No normal-play
   calls; cinema cases 29/30 or socket cases 14/15 select these fixtures. */
#include "common.h"
#include "battle/tag_team.h"
#include "battle/tag_options.h"
#include "battle/tag_combat_options.h"
#include "battle/btl_char_action.h"
#include "battle/btl_char_mgr.h"
#include "battle/btl_char_move.h"
#include "battle/btl_input.h"
#include "battle/btl_act_j.h"
#include "battle/stg_a.h"
#include "battle/btl_scene.h"
#include "battle/eft_ae.h"
#include "battle/eft_j.h"
#include "battle/eft_o.h"
#include "battle/eft_i.h"
extern BtlMgrChr *BtlChar_Get(s32);
extern BtlMgrGauge *BtlMember_GetActiveGauge(BtlMgrChr *);
extern BtlMgrMember *BtlMember_GetActive(BtlMgrChr *);
extern void Port_TagTestCheck(s32,s32);
extern s32 BtlAnim_GetId(BtlMgrChr *),BtlChar_TestFlag(BtlMgrChr *,s32);
extern s32 BtlCharApi_IsChargingKiBlast(s32),BtlCharApi_IsChanging(s32);
extern s32 BtlChars_IsTimeStopped(void);
extern void BtlAnim_Play(BtlMgrChr *,s32,f32);
extern void BtlChar_Place(BtlMgrChr *,Vec4 *,Vec4 *,s32);
extern s32 BtlStage_FindZoneNear(s32,Vec4 *);
extern void *EftCharSlot_Get1(s32);
extern void BtlChar_SetHeldFlag(BtlMgrChr *,s32);
extern void Port_TagClashTrace(s32,s32,s32,s32,s32);
extern void Port_TagSpecialTrace(s32,s32,s32,s32,s32),Port_TagTestPositions(u32,u32);
extern s32 BtlAtk_GetId(BtlMgrChr *),BtlAtk_GetFlags(BtlMgrChr *);
extern void BtlCharApi_GetNodePos(s32,s32,Vec4 *);
extern f32 BtlCharApi_GetHeight(s32);
extern void *BtlChar_GetPos(BtlMgrChr *);
extern s32 BtlDecide_Attack(BtlActChr *,s32);

static const s32 charges[][2]={
    {0x47,0x50},{0x48,0x53},{0x49,0x56},{0x4A,0x59},{0x4B,0x4A},{0x4C,0x4D},
    {0x53,0x65},{0x54,0x68},{0x55,0x5F},{0x56,0x62},{0x57,0x5C},{0x58,0x6B},
    {0x5E,0x41},{0x5F,0x44},{0x60,0x47},{0x61,0x90},{0x62,0x90},
    {0x64,0x56},{0x65,0x59},{0x66,0x199},
    {0xAF,0x7B},{0xB1,0x84},{0xB1,0x87},{0xB1,0x8A},{0xB3,0x8D}
};
static void guard_test(s32 tick) {
    s32 n=(tick-30)/20,step=(tick-30)%20,action,motion;
    BtlMgrChr *a=BtlChar_Get(0);
    BtlActChr *act=(BtlActChr *)a;
    BtlInputChr *in=(BtlInputChr *)a;
    if(tick<30)return;
    if(n>=(s32)(sizeof(charges)/sizeof(charges[0]))) {
        if(step==0)Port_TagTestCheck(1,99);
        return;
    }
    action=charges[n][0];motion=charges[n][1];
    /* Native enter creates charge resources. Drive mapped gameplay commands
       through the real dispatcher; do not request guard in the fixture. */
    if(step==0 || step==5 || step==10 || step==15) {
        Port_TagOptionSet(TAG_OPT_CHARGE_GUARD_CANCEL,step!=0);
        in->input.cmdPressed=0;
        in->input.cmdHeld=BTLC_RUSH_H;in->input.held=BTLB_RUSH|BTLB_BLAST;
        /* Keep this isolated dispatcher test airborne; the usual per-frame
           ground probe does not run between the directed dispatch calls. */
        BtlChar_SetHeldFlag(a,0xE);
        BtlAct_ClearQueue(act);BtlAct_Request(act,0xB);BtlAct_Update(act);
        in->input.cmdHeld=BTLC_RUSH_H;in->input.held=BTLB_RUSH|BTLB_BLAST;
        BtlChar_SetHeldFlag(a,0xE);
        if(action>=0x47 && action<=0x4C) {
            static const u32 directions[]={BTLC_DIR_UP,BTLC_DIR_DOWN,BTLC_DIR_LEFT,BTLC_DIR_RIGHT,0,0};
            if(step==10) {
                BtlAct_Request(act,0x44);BtlAct_Update(act);
                Port_TagTestCheck(act->act.current==0x44,3210+n);
            }
            /* Real six-frame Square-hold command, admitted by the native
               attack selector from both idle and a running rush combo. */
            act->unkD60=action==0x4C?5:0;
            in->input.cmdPressed=BTLC_RUSH_HOLD6;
            in->input.cmdHeld=BTLC_RUSH_H|directions[action-0x47];
            in->input.held=BTLB_RUSH;
            Port_TagTestCheck(BtlDecide_Attack(act,2)>0 && BtlAct_GetQueued(act)==action,3250+n);
            BtlChar_SetHeldFlag(a,0xE);
            BtlAct_Request(act,BtlAct_GetQueued(act));BtlAct_Update(act);
        } else {BtlAct_Request(act,action);BtlAct_Update(act);}
        Port_TagClashTrace(tick,action,step,-1,act->act.current);
        Port_TagTestCheck(act->act.current==action,3150+n);
        if(action>=0x47 && action<=0x4C) {
            /* Do not mask entry-routing mistakes by replacing the native
               wind-up with the test's own expected animation. */
            Port_TagTestCheck(BtlAnim_GetId(a)==motion,3200+n);
            if(step==10 || step==15)BtlAnim_Play(a,motion+(step==10?1:2),0);
        } else BtlAnim_Play(a,motion+(step==10?1:step==15?2:0),0);
        act->act.request=-1;
        in->input.cmdPressed=0;
        in->input.cmdHeld=BTLC_GUARD_H|BTLC_RUSH_H;
        in->input.held=BTLB_GUARD|BTLB_RUSH|BTLB_BLAST;
        BtlChar_SetHeldFlag(a,0xE);
        BtlAct_Update(act);
        Port_TagClashTrace(tick,action,step,Port_TagOption(TAG_OPT_CHARGE_GUARD_CANCEL),act->act.current);
        Port_TagTestCheck(!Port_TagOption(TAG_OPT_CHARGE_GUARD_CANCEL) || step==15 ? act->act.current!=0x38 && act->act.current!=0x3A :
                          act->act.current==0x38 || act->act.current==0x3A,2900+n*4+step/5);
    }
    if((step==9 || step==14) && Port_TagOption(TAG_OPT_CHARGE_GUARD_CANCEL)) {
        Port_TagTestCheck(!BtlCharApi_IsChargingKiBlast(a->objId),3010+n);
        if(action>=0xAF)Port_TagTestCheck(EftCharSlot_Get1(a->objId)==0,3050+n);
    }
}

static void transform_test(s32 tick) {
    static s32 original,target,phase,settled,seen,enemyReact,allyReact,farReact,near,ally,far,enabled;
    static s32 burstEdges,wasBurst,earlyReaction;
    BtlMgrChr *a=BtlChar_Get(0);
    BtlActChr *act=(BtlActChr *)a;
    BtlMgrGauge *g=BtlMember_GetActiveGauge(a);
    s32 i,current=BtlMember_GetActive(a)->chara;
    if(tick==30) {
        original=current;target=PortGame_WarriorFormTarget(current,0);
        Port_TagTestCheck(PortGame_IsCustomCharacter(original) && target!=0xFF,3100);
        Port_TagOptionSet(TAG_OPT_MELEE_CONTACT,0); /* Bubble is not a melee option. */
        enabled=Port_TagOption(TAG_OPT_TRANSFORM_BURST);
        burstEdges=wasBurst=earlyReaction=0;
        near=ally=far=-1;
        for(i=1;i<TagTeam_Count();i++) {
            if(TagTeam_IsEnemy(0,i)) {if(near<0)near=i;else far=i;}
            else ally=i;
        }
        Port_TagTestCheck(near>=0 && far>=0 && ally>=0,3110);
        for(i=0;i<TagTeam_Count();i++) {
            BtlMgrChr *c=BtlChar_Get(i);StgGroundHit floor;
            Vec4 p={i==far?500.0f:0,0,i==0?0:i==ally?-10.0f:10.0f,1},r={0,i==0?0:3.14159265f,0,0};
            p.y=BtlStage_GetTop()+1;BtlStage_ProbeGround(-1,&p,&floor);p.y=floor.y;
            BtlAct_ClearQueue((BtlActChr *)c);BtlAct_Request((BtlActChr *)c,0xB);
            BtlChar_Place(c,&p,&r,BtlStage_FindZoneNear(-1,&p));
            c->freeze=c->freezeNext=0;
            BtlMember_GetActiveGauge(c)->health=100000;
        }
        while(TagTeam_Target(0)!=far)TagTeam_CycleTarget(0);
    }
    if(tick==60) {
        g->blast=g->blastMax;
        Port_TagTestCheck(BtlAct_QueueTransform((BtlActJChr *)a,0),3101);
        BtlAct_Request(act,BtlAct_GetQueued(act));phase=1;
    }
    if(phase==1) {
        if(TagCombat_TransformBurstActive(a)) {
            Vec4 pa,pb;
            if(!wasBurst) {
                burstEdges++;
                Port_TagTestCheck(current==target && a->action!=0xB,3111);
                Port_TagTestCheck(!BtlChars_IsTimeStopped(),3112);
                Port_TagTestCheck(!TagTeam_CinematicPaused(near),3113);
            }
            seen++;
            Port_TagSpecialTrace(tick,BtlChar_TestFlag(a,0x4A),TagTeam_CinematicPaused(near),TagTeam_CanContact(0,near),BtlAtk_GetId(a));
            Port_TagClashTrace(tick,near,BtlChar_TestFlag(BtlChar_Get(near),0x42),BtlAtk_GetFlags(a),BtlChar_Get(near)->action);
            BtlCharApi_GetNodePos(a->objId,3,&pa);
            BtlCharApi_GetNodePos(BtlChar_Get(near)->objId,3,&pb);
            Port_TagTestPositions((u32)&pa,(u32)&pb);
            Port_TagClashTrace(tick,(s32)(BtlCharApi_GetHeight(a->objId)*1000),0,0,0);
        }
        wasBurst=TagCombat_TransformBurstActive(a);
        if(BtlChar_Get(near)->action>=0xC0 && BtlChar_Get(near)->action<=0xDE)enemyReact++;
        if(a->action!=0xB && BtlChar_Get(near)->action>=0xC0 &&
           BtlChar_Get(near)->action<=0xDE)earlyReaction++;
        if(BtlChar_Get(ally)->action>=0xC0 && BtlChar_Get(ally)->action<=0xDE)allyReact++;
        if(BtlChar_Get(far)->action>=0xC0 && BtlChar_Get(far)->action<=0xDE)farReact++;
    }
    if(phase==2)Port_TagTestCheck(!TagCombat_TransformBurstActive(a),3102);
    if(phase && current==(phase==1?target:original) && a->action==0xB &&
       !BtlCharApi_IsChanging(a->objId))settled++;
    else settled=0;
    if(settled==30) {
        Port_TagTestCheck(BtlMember_GetActiveGauge(BtlChar_Get(ally))->health==100000,3103);
        Port_TagTestCheck(BtlMember_GetActiveGauge(BtlChar_Get(far))->health==100000,3104);
        if(phase==2){Port_TagTestCheck(1,99);phase=0;return;}
        Port_TagTestCheck((seen>0)==enabled,3105);
        Port_TagTestCheck(burstEdges==enabled,3114);
        Port_TagTestCheck((earlyReaction>0)==enabled,3115);
        /* A nearby non-target enemy must receive the native burst reaction. */
        Port_TagClashTrace(tick,enemyReact,allyReact,farReact,0);
        Port_TagTestCheck((enemyReact>0)==enabled && !allyReact && !farReact,3106);
        Port_TagTestCheck(PortGame_WarriorFormField(current,0,1)==1,3107);
        g->blast=g->blastMax;
        Port_TagTestCheck(BtlAct_QueueTransform((BtlActJChr *)a,0),3108);
        BtlAct_Request(act,BtlAct_GetQueued(act));phase=2;settled=0;
    }
    if(tick==1400)Port_TagTestCheck(0,3109);
}
extern s32 Port_TagSuperLifetimeTest(void);
extern BtlScene *gBtlScene;
static s32 super_flight(BtlTaskList *list,Vec4 *head,Vec4 *velocity) {
    BtlTask *t;
    extern void EftBlast_Update(void *);
    for(t=list?list->head:NULL;t;t=t->next) {
        if((void *)t->cls->update==(void *)EftBlast_Update) {
            EftBlast *w=t->work;
            if((w->flags&TAG_SUPER_DEFLECTED) && !(w->flags&1)) {
                *head=*(Vec4 *)&w->head;*velocity=*(Vec4 *)&w->vel;return 1;
            }
        } else if((void *)t->cls->update==(void *)EftBlastObj_Update) {
            EftBlastObj *w=t->work;
            if((w->flags&TAG_SUPER_DEFLECTED) && !(w->flags&EFT_BLASTOBJ_STOP)) {
                *head=*(Vec4 *)&w->pose.pos;*velocity=*(Vec4 *)&w->pose.vel;return 1;
            }
        }
        if(t->child && super_flight(t->child,head,velocity))return 1;
    }
    return 0;
}
/* The held attack must follow the defender, then launch without retained rays. */
static s32 super_swat_phase(BtlTaskList *list,s32 defender,s32 released) {
    BtlTask *t;extern void EftBlast_Update(void *);
    for(t=list?list->head:NULL;t;t=t->next) {
        Vec4 pos,hand;EftEmitSet *set=NULL;EftEmitState *state=NULL;s32 age=0,i;
        if((void *)t->cls->update==(void *)EftBlast_Update) {
            EftBlast *w=t->work;
            if(w->flags&TAG_SUPER_DEFLECTED) {
                pos=*(Vec4 *)&w->head;set=(EftEmitSet *)w->set;state=(EftEmitState *)w->emit;age=w->swatAge;
            }
        } else if((void *)t->cls->update==(void *)EftBlastObj_Update) {
            EftBlastObj *w=t->work;
            if(w->flags&TAG_SUPER_DEFLECTED) {
                pos=*(Vec4 *)&w->pose.pos;set=(EftEmitSet *)w->set;state=(EftEmitState *)w->state;age=w->swatAge;
            }
        }
        if(set) {
            f32 dx,dy,dz;
            BtlCharApi_GetNodePos(defender,0x30,&hand);
            dx=pos.x-hand.x;dy=pos.y-hand.y;dz=pos.z-hand.z;
            if(!released)return age<15 && dx*dx+dy*dy+dz*dz<4;
            if(age<16 || dx*dx+dy*dy+dz*dz<4)return 0;
            if(set->hdr->mask&(1<<2)) {
                EftEmitGroup *g=&set->grp[2];
                for(i=0;i<g->def->count;i++)
                    if(state->handle[0].h[g->first+i] || state->handle[1].h[g->first+i])return 0;
            }
            return 1;
        }
        if(t->child && super_swat_phase(t->child,defender,released))return 1;
    }
    return 0;
}
/* Directed ground-contact fixture: only opt-in tests alter the flight. */
static s32 super_ground(BtlTaskList *list,s32 aim) {
    BtlTask *t;extern void EftBlast_Update(void *);
    for(t=list?list->head:NULL;t;t=t->next) {
        if(TagCombat_SuperDeflectedBy(t)>=0) {
            if(!aim)return (t->tag&4)!=0;
            if((void *)t->cls->update==(void *)EftBlast_Update) {
                EftBlast *w=t->work;w->dir=(EftJVec){0,1,0,0};
                w->vel=(EftJVec){0,w->speed>1?w->speed:10,0,0};
            } else {EftBlastObj *w=t->work;w->dir=(EftOVec){0,1,0,0};
                w->pose.vel=(Vec4){0,w->speed>1?w->speed:10,0,0};}
            return 1;
        }
        if(t->child && super_ground(t->child,aim))return 1;
    }
    return 0;
}
static void super_test(s32 tick,s32 enabled) {
    static const s32 actions[]={0x106,0x107,0x109,0x10A,0x10C,0x10D,0x10F,0x110,0x112,0x113};
    static s32 hp,stocks,lastStocks,deflectTick,stockSpends,finished,swatSeen,pausedFrames,thirdHit,thirdHp;
    static Vec4 thirdPos;
    static f32 swatContactFrame;
    static s32 groundHit;
    s32 ground=Port_TagSuperLifetimeTest()==2;
    BtlMgrChr *a=BtlChar_Get(0),*b=BtlChar_Get(1);
    BtlActChr *act=(BtlActChr *)a;
    BtlInputChr *in=(BtlInputChr *)a,*def=(BtlInputChr *)b;
    s32 n=(tick-30)/20,step=(tick-30)%20;
    if(tick<30)return;
    if(tick==30)finished=0;
    if(finished)return;
    if(tick==30) {
        s32 i;
        extern s32 TagNet_Active(void);
        if(TagNet_Active())Port_TagTestCheck(Port_TagOption(TAG_OPT_SUPER_GUARD_CANCEL)==enabled &&
                                           Port_TagOption(TAG_OPT_SUPER_DEFLECT)==enabled,3560);
        /* Repeat handlers spend health. Keep unrelated fighters outside the
           directed dispatcher matrix so a stray hit/KO cannot mask a cancel. */
        for(i=1;i<TagTeam_Count();i++) {
            Vec4 p={800.0f+i*100,300,800,1},r={0,0,0,0};
            BtlChar_Place(BtlChar_Get(i),&p,&r,BtlStage_FindZoneNear(-1,&p));
        }
    }
    if(n<10) {
        s32 action=actions[n],base=0x105+((action-0x106)%3)*0x22;
        BtlMember_GetActiveGauge(a)->health=500000;
        if(step==0 || step==5 || step==10 || step==15) {
            s32 startKi,cost,paidKi;
            extern s32 BtlSuper_GetKiCost(BtlActChr *,s32);
            Port_TagOptionSet(TAG_OPT_CHARGE_GUARD_CANCEL,step==0);
            Port_TagOptionSet(TAG_OPT_SUPER_GUARD_CANCEL,step!=0);
            BtlMember_GetActiveGauge(a)->ki=BtlMember_GetActiveGauge(a)->kiMax;
            in->input.cmdPressed=in->input.cmdHeld=in->input.held=0;
            BtlAct_ClearQueue(act);BtlChar_SetHeldFlag(a,0xE);
            BtlAct_Request(act,0xB);BtlAct_Update(act);
            startKi=BtlMember_GetActiveGauge(a)->ki;
            cost=BtlSuper_GetKiCost(act,(action-0x106)%3+2);
            BtlAct_Request(act,action);BtlAct_Update(act);
            Port_TagTestCheck(Port_TagOption(TAG_OPT_SUPER_GUARD_CANCEL)?
                BtlMember_GetActiveGauge(a)->ki==startKi && !!(act->work[0]&TAG_SUPER_COST_PENDING):
                !(act->work[0]&TAG_SUPER_COST_PENDING),3600+n*4+step/5);
            BtlAnim_Play(a,base+(step==10?1:step==15?2:0),0);
            if(step==15) {
                act->act.request=-1;BtlAct_Update(act);
                Port_TagTestCheck(!!(act->work[0]&TAG_SUPER_LAUNCHED),3440+n);
                /* The authored effect FIRE event pays once, even if it repeats. */
                paidKi=BtlMember_GetActiveGauge(a)->ki;
                TagCombat_MarkSuperLaunched(a->objId,(action-0x106)%3+2);
                Port_TagTestCheck(BtlMember_GetActiveGauge(a)->ki==
                    (Port_TagOption(TAG_OPT_SUPER_GUARD_CANCEL)?paidKi-cost:paidKi),3650+n);
                paidKi=BtlMember_GetActiveGauge(a)->ki;
                TagCombat_MarkSuperLaunched(a->objId,(action-0x106)%3+2);
                Port_TagTestCheck(BtlMember_GetActiveGauge(a)->ki==paidKi &&
                    !(act->work[0]&TAG_SUPER_COST_PENDING),3670+n);
                /* Returning a repeat to its startup cannot reopen cancellation. */
                BtlAnim_Play(a,base,0);
            }
            act->act.request=-1;
            in->input.cmdHeld=BTLC_GUARD_H;in->input.held=BTLB_GUARD;
            BtlAct_Update(act);
            Port_TagTestCheck((act->act.current==0x38 || act->act.current==0x3A)==
                             (Port_TagOption(TAG_OPT_SUPER_GUARD_CANCEL) && step!=15),3300+n*4+step/5);
            if(Port_TagOption(TAG_OPT_SUPER_GUARD_CANCEL) && step!=15)
                Port_TagTestCheck(BtlMember_GetActiveGauge(a)->ki==startKi &&
                    !(act->work[0]&TAG_SUPER_COST_PENDING),3700+n*4+step/5);
        }
        return;
    }
    if(tick==350) {
        s32 i;
        Port_TagOptionSet(TAG_OPT_SUPER_DEFLECT,enabled);
        Port_TagOptionSet(TAG_OPT_CINEMATIC_PAUSE,2);
        Port_TagOptionSet(TAG_OPT_KEEP_NONULT_CAMERA,1);
        for(i=0;i<TagTeam_Count();i++) {
            extern void BtlScene_ResetCharacter(s32);
            BtlMgrChr *c=BtlChar_Get(i);
            Vec4 p={i==0 || i==1?0:500.0f,0,i==1?75.0f:0,1},r={0,i==1?3.14159265f:0,0,0};
            StgGroundHit floor;
            /* Remove projectiles emitted by earlier dispatcher cases, using
               the same owner-reset path as native character changes. */
            BtlScene_ResetCharacter(c->objId);
            p.y=BtlStage_GetTop()+1;BtlStage_ProbeGround(-1,&p,&floor);p.y=floor.y;
            BtlAct_ClearQueue((BtlActChr *)c);BtlAct_Request((BtlActChr *)c,0xB);
            BtlChar_Place(c,&p,&r,BtlStage_FindZoneNear(-1,&p));
            BtlMember_GetActiveGauge(c)->health=100000;
            BtlMember_GetActiveGauge(c)->ki=BtlMember_GetActiveGauge(c)->kiMax;
            c->freeze=c->freezeNext=0;
        }
        Port_TagTestCheck(TagTeam_IsEnemy(0,1),3499);
        hp=BtlMember_GetActiveGauge(b)->health;
        lastStocks=stocks=BtlMember_GetActiveGauge(b)->blast=300000;
        deflectTick=stockSpends=swatSeen=pausedFrames=thirdHit=groundHit=0;
    }
    if(tick>=351 && tick<360) {
        s32 i;
        in->input.cmdHeld=in->input.cmdPressed=in->input.held=0;
        if(a->action!=0xB)BtlAct_Request(act,0xB);
        /* A prior technique can still own camera priority until the next
           update. Never spin waiting for an action-dependent target switch. */
        for(i=0;i<TagTeam_Count() && TagTeam_Target(0)!=1;i++)TagTeam_CycleTarget(0);
        for(i=0;i<TagTeam_Count() && TagTeam_Target(1)!=0;i++)TagTeam_CycleTarget(1);
    }
    if(tick>=351 && tick<520) {
        s32 current=BtlMember_GetActiveGauge(b)->blast;
        if(BtlAnim_GetId(b)==0xF9 || BtlAnim_GetId(b)==0xFA)swatSeen++;
        if(lastStocks-current>=90000) {
            stockSpends++;
            if(!deflectTick) {
                deflectTick=tick;
                Port_TagClashTrace(tick,3504,b->action,BtlMember_GetActiveGauge(b)->health,current);
                Port_TagTestCheck(BtlMember_GetActiveGauge(b)->health==hp,3500);
                Port_TagTestCheck(lastStocks-current<=100000,3501);
                if(Port_TagSuperLifetimeTest() && TagTeam_Count()>=3) {
                    Vec4 head,vel,root,node;
                    BtlMgrChr *third=BtlChar_Get(2);
                    Port_TagTestCheck(super_flight(gBtlScene->root,&head,&vel),3581);
                    BtlCharApi_GetNodePos(third->objId,0x11,&node);
                    root=*(Vec4 *)BtlChar_GetPos(third);
                    thirdPos=(Vec4){head.x+vel.x*24-(node.x-root.x),
                        head.y+vel.y*24-(node.y-root.y),head.z+vel.z*24-(node.z-root.z),1};
                    thirdHp=BtlMember_GetActiveGauge(third)->health=100000;
                    Port_TagTestCheck(TagTeam_IsEnemy(1,2),3582);
                    if(ground)Port_TagTestCheck(super_ground(gBtlScene->root,1),3587);
                }
            }
        }
        lastStocks=current;
        if(!enabled && !deflectTick && BtlMember_GetActiveGauge(b)->health<hp) {
            deflectTick=tick;
            Port_TagTestCheck(stockSpends==0,3550);
            Port_TagTestCheck(current>=stocks,3551);
        }
        def->input.cmdHeld=BTLC_GUARD_H;def->input.held=BTLB_GUARD;def->input.pressed=0;
        if(tick<356 && b->action!=0x38)BtlAct_Request((BtlActChr *)b,0x38);
        if(tick==356) {
            def->input.held|=BTLB_BLAST|BTLB_BLAST2;
            def->input.pressed=BTLB_BLAST|BTLB_BLAST2;
            Port_TagTestCheck(BtlDecide_Attack((BtlActChr *)b,0x400)>0 &&
                             BtlAct_GetQueued((BtlActChr *)b)==0x67,3496);
            BtlAct_Request((BtlActChr *)b,0x67);
        }
        if(tick==357)Port_TagTestCheck(b->action==0x67 && BtlAnim_GetId(b)==0xF7,3497);
        if(deflectTick && Port_TagSuperLifetimeTest()) {
            Vec4 head,vel,r={0,0,0,0};BtlMgrChr *third=BtlChar_Get(2);
            BtlInputChr *input=(BtlInputChr *)third;
            input->input.held=input->input.cmdHeld=input->input.cmdPressed=input->input.pressed=0;
            if(BtlAnim_GetId(b)==0xF9 || BtlAnim_GetId(b)==0xFA) {
                extern f32 BtlAnim_GetFrame(void *);
                f32 frame=BtlAnim_GetFrame(b);
                if(tick==deflectTick)swatContactFrame=frame;
                if(frame==swatContactFrame && b->freeze==0)pausedFrames++;
            }
            if(BtlMember_GetActiveGauge(third)->health<thirdHp)thirdHit=1;
            if(!thirdHit && !ground) {
                BtlAct_Request((BtlActChr *)third,0xB);
                BtlChar_Place(third,&thirdPos,&r,BtlStage_FindZoneNear(-1,&thirdPos));
            }
            if(ground)groundHit|=super_ground(gBtlScene->root,0);
            if(tick==deflectTick+7)Port_TagTestCheck(super_swat_phase(gBtlScene->root,b->objId,0),3590);
            if(!ground && tick==deflectTick+18)Port_TagTestCheck(super_swat_phase(gBtlScene->root,b->objId,1),3591);
            if(!ground && tick==deflectTick+14)Port_TagTestCheck(super_flight(gBtlScene->root,&head,&vel),3583);
            if(tick==deflectTick+75) {
                if(ground)Port_TagTestCheck(groundHit && !super_flight(gBtlScene->root,&head,&vel),3588);
                else Port_TagTestCheck(thirdHit,3584);
                Port_TagTestCheck(pausedFrames>=15 && pausedFrames<=16,3585);
                Port_TagTestCheck(BtlMember_GetActiveGauge(b)->health==hp && stockSpends==1,3586);
            }
        }
        if(deflectTick) {
            /* Keep subsequent AI melee outside this projectile-contact test.
               The redirected effect must finish even after its caster leaves. */
            in->input.cmdHeld=BTLC_GUARD_H;in->input.cmdPressed=0;in->input.held=BTLB_GUARD;
            if(a->action!=0x38)BtlAct_Request(act,0x38);
            if(tick>=deflectTick+(Port_TagSuperLifetimeTest()?80:20)) {
                if(enabled) {
                    Port_TagTestCheck(BtlMember_GetActiveGauge(b)->health==hp,3502);
                    Port_TagTestCheck(stockSpends==1,3503);
                    Port_TagTestCheck(swatSeen>0,3580);
                } else Port_TagTestCheck(stockSpends==0 && BtlMember_GetActiveGauge(b)->blast>=stocks,3552);
                Port_TagTestCheck(1,99);finished=1;
            }
        }
    }
    if(tick==360) {
        Port_TagTestCheck(TagTeam_Target(0)==1,3498);
        /* The projectile experiment begins AFTER the preceding tests have
           left their actions and both actors have entered their guard poses. */
        Port_TagClashTrace(tick,3507,a->action,b->action,BtlMember_GetActiveGauge(b)->health);
        hp=BtlMember_GetActiveGauge(b)->health=100000;
        lastStocks=stocks=BtlMember_GetActiveGauge(b)->blast=300000;
        deflectTick=stockSpends=swatSeen=pausedFrames=thirdHit=groundHit=0;
        in->input.cmdHeld=in->input.cmdPressed=in->input.held=0;
        BtlAct_Request(act,BtlAct_GetTechniqueAction((BtlActJChr *)a,2));
    }
    if(tick==520) {
        Port_TagClashTrace(tick,a->action,b->action,BtlMember_GetActiveGauge(b)->health,BtlMember_GetActiveGauge(b)->blast);
        Port_TagTestCheck(0,3505); /* No successful contact reached the fixture. */
    }
}
void TagCombat_TestTick(s32 tick,s32 kind) {
    if(kind==29)guard_test(tick);
    else if(kind==31 || kind==32)super_test(tick,kind==31);
    else transform_test(tick);
}
