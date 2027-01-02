#include "common.h"
#include "battle/tag_lobby.h"
#include "battle/battle_setup.h"
#include "battle/tag_stage.h"
#include "battle/tag_team.h"
#include "battle/tag_position.h"
#include "battle/btl_char_mgr.h"
#include "sys/common.h"
#include "battle/btl_char_move.h"
#include "battle/btl_char_member.h"
#include "battle/btl_obj.h"
#include "battle/btl_seq.h"
#include "battle/btl_cam.h"
#include "battle/stg_a.h"
#include "menu/port_screen.h"
#include "sys/pad.h"
#include "sys/gfxm_e.h"
#include "sys/job.h"
#include "battle/battle_work.h"
#include "battle/tag_fusion.h"
#include "../../port/src/gs/tag_net.h"

extern BtlMgrChr *BtlChar_Get(s32);
extern s32 Port_TagLobbyTest(void),CpuLevel_FromSetting(u32);
extern void BtlChar_Place(BtlMgrChr *,Vec4 *,Vec4 *,s32),BtlChar_PoseToObj(BtlMgrChr *,s32);
extern void BtlChar_ClearFlag(BtlMgrChr *,s32),BtlAct_ClearQueue(BtlMgrChr *),BtlAct_Request(BtlMgrChr *,s32);
extern void BtlPartner_Release(BtlMgrChr *),BtlAiMgr_ResetSide(s32);
extern s32 BtlChar_TestFlag(BtlMgrChr *,s32);
extern void Port_TagTestCheck(s32,s32);

static int practice,positioned,testTicks;
static TlRoom room;
static TlPractice world;
static Vec4 homes[TL_ACTORS],rotations[TL_ACTORS];
static BtlMgrGauge fresh[TL_ACTORS];
static unsigned appliedEvent;
static int editor=-1,reloading=-1,pickDone;
static unsigned editRequests,rejoinReloads;
static int silentReload,editDenied[TL_MEMBERS];
static TlLoadout replacement;
static Vec4 editPosition,editRotation;
extern void TeamSel_PracticeStart(TlLoadout *),TeamSel_PracticeDraw(s32),TeamSel_PracticeEnd(void);
extern s32 TeamSel_PracticeUpdate(s32,TlLoadout *);
int TagLobby_Practice(void) {return practice;}
int TagLobby_IsSelecting(int member) {return practice && editor==member && !silentReload;}
void TagLobby_EnterPractice(const TlRoom *r) {room=*r;practice=1;positioned=testTicks=0;appliedEvent=0;editor=reloading=-1;pickDone=0;editRequests=rejoinReloads=0;silentReload=0;memset(editDenied,0,sizeof(editDenied));}
void TagLobby_LeavePractice(void) {if(editor>=0)TeamSel_PracticeEnd();editor=reloading=-1;practice=0;positioned=0;}
int TagLobby_Editing(int i) {return practice && (unsigned)i<TL_ACTORS && world.actors[i].editing;}
int TagLobby_LocalMenu(void) {
    TagPracticeUi ui;if(!TagNet_IsPractice())return 0;
    TagNet_PracticeUi((u32)&ui);return ui.visible || editor==TagNet_Role();
}
const char *TagLobby_Prompt(void) {
    static char text[112];int p=TagNet_Role(),a=p-1,i;
    if(!practice || p<1 || p>=TL_MEMBERS || editor==p || !positioned)return "";
    if(world.actors[a].recovering && !Port_TagOption(TAG_OPT_PRACTICE_RECOVERY_TEXT))return "";
    if(!world.actors[a].recovering && !Port_TagOption(TAG_OPT_PRACTICE_PROMPTS))return "";
    if(editDenied[p])return "Finish your challenge before changing fighters.";
    if(editRequests&(1u<<p))return "Waiting for the character selector...";
    if(world.actors[a].recovering){sprintf(text,Port_TagText("Back on your feet in %d"),(world.actors[a].recovering+29)/30);return text;}
    if(world.actors[a].opponent>=0)return "Start - Practice menu";
    for(i=0;i<9;i++)if(i!=a && world.actors[i].enabled) {
        Vec4 x=((BtlMovePose *)&BtlChar_Get(a)->pose)->pos,y=((BtlMovePose *)&BtlChar_Get(i)->pose)->pos;
        float dx=x.x-y.x,dy=x.y-y.y,dz=x.z-y.z;
        if(dx*dx+dy*dy+dz*dz<3600) {
            sprintf(text,world.actors[i].request==a?Port_TagText("P%d challenges you - Square to accept"):world.actors[a].request==i?Port_TagText("Waiting for P%d to accept"):Port_TagText("Square - Challenge P%d"),i+2);return text;
        }
    }
    return "Start - Practice menu";
}
static BtlMgrGauge *gauge(int i) {return (BtlMgrGauge *)BtlMember_GetActiveGauge((BtlMemberChr *)BtlChar_Get(i));}
static unsigned ffaVacant;
static int ffaBoundKey[TL_ACTORS],ffaLoadingKey;
static unsigned ffaFallen,ffaVapor,ffaCelebrating,defeatSpoken;
static void ffa_recover(int i);
void TagLobby_FfaVaporized(int i){if((unsigned)i<TN_PLAYERS)ffaVapor|=1u<<i;}
static int off_field(int i){return (unsigned)i<10 && (ffaVacant&(1u<<i));}
/* Untargetable from the KO, still rendered during the fall. */
int TagLobby_Vacant(int i){return off_field(i) || ((unsigned)i<10 && (ffaFallen&(1u<<i)));}
/* Aura, glow and lightning tasks can outlive the active fighter. Filter
   only rendering so vacancy cannot change effect updates or battle RNG. */
s32 TagLobby_VacantObject(s32 objId) {
    if(ffaVacant) {
        for(s32 side=0;side<TagTeam_Count();++side)
            if(off_field(side) && BattleSide_GetObjId(side)==objId)return 1;
    }
    return 0;
}
int TagLobby_Hidden(int i) {return off_field(i) || (!practice && reloading>=0 && reloading==i) || (practice && ((unsigned)i>=TL_ACTORS || !world.actors[i].enabled || reloading==i || (rejoinReloads&(1u<<i))));}
int TagLobby_CanContact(int a,int b) {
    if(ffaFallen && (((unsigned)a<TN_PLAYERS && (ffaFallen&(1u<<a))) ||
                     ((unsigned)b<TN_PLAYERS && (ffaFallen&(1u<<b)))))return 0;
    return !off_field(a) && !off_field(b) && (!practice || TlPractice_CanHit(&world,a,b));}
void TagLobby_Contact(int a,int b) {if(practice)TlPractice_Contact(&world,a,b);}
int TagLobby_CpuActive(int a) {return !practice || TlPractice_CpuActive(&world,a);}
const char *TagLobby_Label(int a) {
    extern const char *CpuLevel_SettingName(s32);
    if(!practice || a<TL_MEMBERS-1 || a>=TL_ACTORS)return "";
    return a==TL_MEMBERS-1?"Training Dummy":CpuLevel_SettingName(a-TL_MEMBERS);
}
int TagLobby_Enemy(int a,int b) {
    if(!practice || a==b || (unsigned)a>=TL_ACTORS || (unsigned)b>=TL_ACTORS)return 0;
    if(!world.actors[a].enabled || !world.actors[b].enabled)return 0;
    return world.actors[a].opponent==b || (world.actors[a].member>0 && world.actors[b].member<0 && world.actors[b].opponent<0);
}
void TagLobby_Reset(void) {
    memset(ffaBoundKey,0,sizeof(ffaBoundKey));ffaLoadingKey=0;ffaVacant=ffaFallen=ffaVapor=ffaCelebrating=defeatSpoken=0;
    if(!practice)return;
    TlPractice_Init(&world,&room,40000);positioned=testTicks=0;
}
int TagLobby_BuildSides(BattleSide *sides,int *teams,int *nativeSides,int *assignment) {
    int i,dummy=PortGame_IsBT4()?-1:79;
    if(!practice)return 0;
    Battle_GetSetup()->rule.stage=PortGame_IsBT4()?24:5;
    Battle_GetSetup()->rule.timeLimit=0;
    for(i=0;dummy<0 && i<PortGame_CharacterCount();i++) {
        const char *name=PortGame_CharacterName(i);
        if(name && (!strcmp(name,"Saibamen") || !strcmp(name,"Saibaman"))){dummy=i;break;}
    }
    if(dummy<0){extern void Port_TagTeamFatal(const char *);Port_TagTeamFatal("The practice dummy was not found in this disc profile.");}
    for(i=0;i<TL_ACTORS;i++) {
        BattleSide *dst=&sides[i];TlLoadout *f=i<9?&room.members[i+1].loadout:NULL;
        BattleItemSet items;int k;
        *dst=Battle_GetSetup()->sides[i&1];memset(dst->members,0,sizeof(dst->members));
        for(k=0;k<8;k++)items.id[k]=f?f->items[k]:0;
        BtlMember_Init(&dst->members[0],f?f->chara:dummy,f?f->costume:0,0,CpuLevel_FromSetting(i<10?0:i-10),100.0f,&items);
        dst->memberCount=1;dst->lead=0;
        dst->startForm.chara=dst->members[0].chara;dst->startForm.costume=dst->members[0].costume;dst->startForm.variant=0;
        dst->form=dst->startForm;dst->objId=dst->modelSlot=-1;
        dst->control=i<9?BTL_CONTROL_PAD:BTL_CONTROL_CPU;dst->pad=i<9?i+1:0;
        teams[i]=i;nativeSides[i]=i&1;assignment[i]=i<9?i+1:-1;
    }
    return TL_ACTORS;
}
static void reset_actor(int i) {
    BtlMgrChr *c=BtlChar_Get(i);
    BtlPartner_Release(c);
    /* Clear queued damage as well as HP: a delayed projectile from the last
       challenge must not immediately knock the newly recovered actor down. */
    memset(&((BtlMemberChr *)c)->queue,0,sizeof(((BtlMemberChr *)c)->queue));
    *gauge(i)=fresh[i];gauge(i)->lowHealth=gauge(i)->lowHealthIdle=0;
    BtlChar_ClearFlag(c,7);BtlChar_ClearFlag(c,0x137);BtlChar_ClearFlag(c,0x96);BtlChar_ClearFlag(c,0xE7);
    c->freeze=c->freezeNext=c->freezeDelay=0;
    BtlAct_ClearQueue(c);BtlAct_Request(c,0xB);
    /* Dummies always return to their labelled station. Players recover where
       they fell unless the terrain changed or their position became unsafe. */
    if(world.actors[i].member<0)BtlChar_Place(c,&homes[i],&rotations[i],BtlStage_FindZoneNear(-1,&homes[i]));
    else {
        Vec4 p=((BtlMovePose *)&c->pose)->pos,r=((BtlMovePose *)&c->pose)->rot;
        if(!TagPosition_SafeSpot(i,&p))p=homes[i];
        BtlChar_Place(c,&p,&r,BtlStage_FindZoneNear(-1,&p));
    }
    BtlChar_PoseToObj(c,1);BtlAiMgr_ResetSide(i);
}
static void finish_editor(void) {
    if(editor<0)return;
    if(!silentReload)TeamSel_PracticeEnd();TlPractice_Edit(&world,editor-1,0);editor=-1;pickDone=0;silentReload=0;
}
static void load_fighter(int damaged) {
    int actor=editor-1,k;BattleSide *s=TagTeam_Side(actor);BattleMember *m=&s->members[0];
    void *a=m->buf[0],*b=m->buf[1];BattleItemSet items;BtlJob *job;
    extern void BtlScene_FreeChar(s32);
    editPosition=((BtlMovePose *)&BtlChar_Get(actor)->pose)->pos;editRotation=((BtlMovePose *)&BtlChar_Get(actor)->pose)->rot;
    for(k=0;k<8;k++)items.id[k]=replacement.items[k];
    BtlPartner_Release(BtlChar_Get(actor));TagFusion_Remove(actor);BtlScene_FreeChar(actor);
    BtlMember_Init(m,replacement.chara,replacement.costume,0,CpuLevel_FromSetting(0),100,&items);
    m->buf[0]=a;m->buf[1]=b;m->data=b;
    s->form.chara=replacement.chara;s->form.costume=replacement.costume;s->form.variant=damaged;s->startForm=s->form;
    job=BtlJob_Alloc();memset(job,0,sizeof(*job));job->step=BtlLoad_StepChara;job->kind=BTL_JOB_KIND_RESTART;
    job->side=actor;job->chara=job->animChara=job->unk1C=job->voiceChara=replacement.chara;
    job->variant=damaged;job->costume=replacement.costume;job->initial=1;Job_Push((Job *)job);reloading=actor;
}
static void update_editor(void) {
    TagPracticeEvent e;TlLoadout f;int result,i;
    while(TagNet_PracticeEvent(appliedEvent,(u32)&e)) {
        appliedEvent++;
        if(e.kind==1 && editor!=e.member)editRequests|=1u<<e.member;
        else if(e.kind==2 && editor==e.member && pickDone==1) {replacement=e.fighter;pickDone=2;}
    }
    for(i=1;i<TL_MEMBERS;i++)if(editDenied[i]>0)editDenied[i]--;
    if(editor<0 && BtlJob_GetFreeCount()==BTL_JOB_COUNT) {
        for(i=0;i<9;i++)if(rejoinReloads&(1u<<i)) {
            rejoinReloads&=~(1u<<i);if(!room.members[i+1].present)continue;
            editor=i+1;silentReload=1;pickDone=2;world.actors[i].editing=1;replacement=room.members[editor].loadout;break;
        }
        if(editor<0)for(i=1;i<TL_MEMBERS;i++)if(editRequests&(1u<<i)) {
            int k;editRequests&=~(1u<<i);if(!room.members[i].present)continue;
            if(TlPractice_Edit(&world,i-1,1)!=TL_OK){editDenied[i]=150;continue;}
            memset(&f,0,sizeof(f));f.chara=TagTeam_Side(i-1)->form.chara;f.costume=TagTeam_Side(i-1)->form.costume;
            for(k=0;k<8;k++)f.items[k]=TagTeam_Side(i-1)->members[0].items.id[k];
            editor=i;silentReload=0;pickDone=0;TeamSel_PracticeStart(&f);break;
        }
    }
    if(editor<0)return;
    if(reloading>=0) {
        if(BtlJob_GetFreeCount()!=BTL_JOB_COUNT)return;
        {
            extern void BtlChar_BindObject(BtlMgrChr *),BtlChar_Reset(BtlMgrChr *);
            BtlMgrChr *c=BtlChar_Get(reloading);int actor=reloading;
            memset(c,0,sizeof(*c));c->side=c->index=actor;c->pad=actor+1;BtlChar_BindObject(c);BtlChar_Reset(c);
            fresh[actor]=*gauge(actor);world.actors[actor].hp=gauge(actor)->health;world.actors[actor].maxHp=gauge(actor)->healthMax;
            reloading=-1;reset_actor(actor);
            if(!TagPosition_SafeSpot(actor,&editPosition))editPosition=homes[actor];
            BtlChar_Place(c,&editPosition,&editRotation,BtlStage_FindZoneNear(-1,&editPosition));BtlChar_PoseToObj(c,1);
            BtlObj_Get(BattleSide_GetObjId(actor))->active=1;
            {extern void TagNet_TestCheck(s32,s32),Port_TagMenuTrace(s32,s32,s32,s32,s32,s32);Port_TagMenuTrace(96,2,editor,replacement.chara,replacement.costume,0);if(TagNet_TestCase()==10)TagNet_TestCheck(gauge(actor)->health==gauge(actor)->healthMax,2510);}
            finish_editor();
        }
        return;
    }
    if(!room.members[editor].present){finish_editor();return;}
    if(pickDone==2 && BtlJob_GetFreeCount()==BTL_JOB_COUNT){load_fighter(0);return;}
    if(pickDone)return;
    result=TeamSel_PracticeUpdate(editor,&f);
    if(result<0){if(TagNet_TestCase()==12)TagNet_TestCheck(1,2512);finish_editor();return;}
    if(result>0) {
        replacement=f;
        pickDone=1;TagNet_PracticeLoadout(editor,(u32)&replacement);
    }
}
/* Private server experiment. Reuse the native one-member reload job
   only in a scripted independent seat, outside the practice editor. */
static void server_reload(int next,int actor){
    extern int TagNet_FfaDamagePending(void);
    extern void TagNet_FfaDamageReady(int);
    int damaged;
    BtlMgrChr *c;
    if(actor<0 || actor>=TagTeam_Count() || actor>=TL_ACTORS)return;
    damaged=(TagNet_FfaDamagePending()>>actor)&1;
    c=BtlChar_Get(actor);
    if(reloading<0){
        if((!damaged && ffaBoundKey[actor]==next) || BtlJob_GetFreeCount()!=BTL_JOB_COUNT)return;
        ffaLoadingKey=next;
        /* Stock-only rooms have no session rows in the original gauge
           table. Rebuild from the common file as in BtlChar initialization
           before any new member can index its session character ID. */
        {
            extern void *PortGame_GaugeTable(void *);
            u32 *common=(u32 *)gCommonRes->data[0];
            gBtlChars->tbl[4]=PortGame_GaugeTable(common+common[8]/4);
        }
        memset(&replacement,0,sizeof(replacement));replacement.chara=next;editor=actor+1;
        {extern void TagNet_FfaLoadout(int,unsigned);TagNet_FfaLoadout(next,(u32)&replacement);}
        if(damaged){
            int k;replacement.costume=TagTeam_Side(actor)->startForm.costume;
            for(k=0;k<8;k++)replacement.items[k]=TagTeam_Side(actor)->members[0].items.id[k];
        }
        {extern int TagNet_FfaWarmModel(int,unsigned);
         if(!TagNet_FfaWarmModel(actor,(u32)&replacement)){editor=-1;return;}}
        load_fighter(damaged);editor=-1;
        BtlObj_Get(BattleSide_GetObjId(actor))->active=0;
    }else if(reloading==actor && BtlJob_GetFreeCount()==BTL_JOB_COUNT){
        extern void BtlChar_BindObject(BtlMgrChr *),BtlChar_Reset(BtlMgrChr *);
        memset(c,0,sizeof(*c));c->side=c->index=actor;c->pad=BattleSide_GetPad(actor);
        BtlChar_BindObject(c);BtlChar_Reset(c);
        BtlAct_ClearQueue(c);BtlAct_Request(c,0xB);BtlChar_ClearFlag(c,7);
        if(damaged){gauge(actor)->unk20=1;TagNet_FfaDamageReady(actor);}
        {extern void TagNet_FfaBound(s32,s32);ffaBoundKey[actor]=ffaLoadingKey;
         TagNet_FfaBound(ffaLoadingKey,c->pad);}
        reloading=-1;
        BtlChar_Place(c,&editPosition,&editRotation,BtlStage_FindZoneNear(-1,&editPosition));
        BtlChar_PoseToObj(c,1);BtlAiMgr_ResetSide(actor);
        BtlObj_Get(BattleSide_GetObjId(actor))->active=!off_field(actor);
    }
}
extern int TagTeam_ServerWinner(void);
extern void Voice_PlayChara(s32,s32,s32);
void TagLobby_Update(void) {
    int i;
    if(TagNet_PersistentFfa()){
        extern int TagNet_FfaVacant(int);
        int winner=TagTeam_ServerWinner()-1;
        if(winner>=0){
            /* Preserve the last field membership. No respawns during results. */
            if(!ffaCelebrating){
                extern void BtlCtrl_StartWinPose(int),BtlCtrl_StartLosePose(int);
                for(i=0;i<TagTeam_Count();i++){
                    BtlMgrChr *actor=BtlChar_Get(i);
                    if(off_field(i) && i!=winner)continue;
                    if(i==winner){
                        ffaVacant&=~(1u<<i);
                        BtlObj_Get(BattleSide_GetObjId(i))->active=1;
                        if(gauge(i)->health<=0)ffa_recover(i);
                    }
                    if(gauge(i)->health<=0)continue;
                    BtlPartner_Release(actor);
                    BtlAct_ClearQueue(actor);
                    actor->freeze=actor->freezeNext=actor->freezeDelay=0;
                    if(TagTeam_Team(i)==TagTeam_Team(winner))BtlCtrl_StartWinPose(i);
                    else BtlCtrl_StartLosePose(i);
                }
                if(!TagNet_Resim() && !TagNet_CheckpointCatchup())
                    Voice_PlayChara(winner,BtlObj_Get(BattleSide_GetObjId(winner))->chara,3);
                ffaCelebrating=1;
            }
            return;
        }
        extern void TagNet_FfaFieldReport(unsigned);
        unsigned next=0;
        /* Reconstruct the no-contact mask from restored HP on each tick.
           A receiver may have started from a checkpoint halfway through a fall. */
        extern int TagNet_DefeatCue(int);
        extern void TagNet_DefeatTrace(int,int,int);
        extern s32 Voice_GetStat(s32);
        ffaFallen=0;
        for(i=0;i<TagTeam_Count();i++)if(gauge(i)->health<=0)ffaFallen|=1u<<i;
        for(i=0;i<TagTeam_Count();i++){
            int actor=TagTeam_ControlActor(i);
            /* Presentation only. Allow the hit cry to finish, skip replay,
               and consume the recorded cue once on the audible client. */
            if((unsigned)actor<10){
                unsigned bit=1u<<actor;
                int fall=TagNet_DefeatCue(i);
                /* Native action transitions can clamp HP back above zero.
                   The confirmed fall owns targeting until the vacant phase. */
                if(fall)ffaFallen|=bit;
                if(!fall)defeatSpoken&=~bit;
                else if(fall==2 && !(defeatSpoken&bit) && !TagNet_Resim() && !TagNet_CheckpointCatchup()){
                    int id=BtlObj_Get(BattleSide_GetObjId(actor))->chara;
                    Voice_PlayChara(actor,id,0x2A);
                    TagNet_DefeatTrace(actor,id,Voice_GetStat(actor));
                    defeatSpoken|=bit;
                }
            }
            if((unsigned)actor<10 && TagNet_FfaVacant(i))next|=1u<<actor;
            else if((unsigned)actor<TL_ACTORS){
                extern void TagNet_FfaLabel(int,int);
                TagNet_FfaLabel(actor,ffaBoundKey[actor]);
            }
        }
        for(i=0;i<TagTeam_Count();i++){
            unsigned bit=1u<<i;
            if(next&bit){
                if(!(ffaVacant&bit)){
                    if(gauge(i)->health<=0)ffa_recover(i);
                    ffaFallen&=~bit;
                    extern void BtlScene_ResetCharacter(s32);
                    BtlScene_ResetCharacter(BattleSide_GetObjId(i));
                }
                BtlObj_Get(BattleSide_GetObjId(i))->active=0;
            }
            else if((ffaVacant&bit) && reloading!=i)BtlObj_Get(BattleSide_GetObjId(i))->active=1;
        }
        ffaVacant=next;TagNet_FfaFieldReport(next);
    }else ffaVacant=ffaFallen=0;
    if(!practice){
        extern s32 TagNet_FfaReplacement(s32);
        extern int TagNet_FfaDamagePending(void);
        int mask=TagNet_FfaDamagePending();
        for(i=0;i<10 && i<TagTeam_Count();i++){
            s32 next=TagNet_FfaReplacement(i),actor=TagTeam_ControlActor(i);
            if(reloading==actor && actor>=0)next=ffaLoadingKey;
            if(next)server_reload(next,actor);
            if(actor>=0 && actor<15 && next)mask&=~(1<<actor);
        }
        for(i=0;mask && i<TagTeam_Count();i++){
            if(mask&(1<<i))server_reload(TagTeam_Side(i)->startForm.chara,i);
        }
        return;
    }
    if(!BtlSeq_IsFighting())return;
    if(TagNet_PracticeEnding() && BtlJob_GetFreeCount()==BTL_JOB_COUNT){finish_editor();BattleResult_Set(BTL_RESULT_ABORT,0);return;}
    if(TagNet_IsPractice()) {
        TlRoom updated;unsigned newcomers=0;TagNet_PracticeState((u32)&updated);
        for(i=1;i<TL_MEMBERS;i++)if(updated.members[i].present && (!room.members[i].present || updated.members[i].generation!=room.members[i].generation))newcomers|=1u<<(i-1);
        room=updated;TlPractice_Refresh(&world,&room,40000);
        for(i=0;i<TL_MEMBERS-1;i++)if((newcomers&(1u<<i)) && positioned) {
            BattleSide *side=TagTeam_Side(i);TlLoadout *f=&room.members[i+1].loadout;int k,changed=side->form.chara!=f->chara || side->form.costume!=f->costume;
            for(k=0;k<8;k++)if(side->members[0].items.id[k]!=f->items[k])changed=1;
            world.wins[i+1]=room.members[i+1].wins;world.losses[i+1]=room.members[i+1].losses;world.draws[i+1]=room.members[i+1].draws;
            if(changed)rejoinReloads|=1u<<i;
            BtlObj_Get(BattleSide_GetObjId(i))->active=1;reset_actor(i);
        }
        update_editor();
    }
    for(i=0;i<TL_ACTORS;i++)if(TagLobby_Hidden(i))BtlObj_Get(BattleSide_GetObjId(i))->active=0;
    if(!positioned) {
        for(i=0;i<TL_ACTORS;i++) {
            BtlMovePose *p=(BtlMovePose *)&BtlChar_Get(i)->pose;
            homes[i]=p->pos;rotations[i]=p->rot;fresh[i]=*gauge(i);
            world.actors[i].hp=gauge(i)->health;world.actors[i].maxHp=gauge(i)->healthMax;
        }
        positioned=1;
    }
    for(i=0;i<TL_ACTORS;i++) {
        int p=TagTeam_InputPlayer(i),j,best=-1;float nearest=60*60;
        if(p<0 || !(gPad[p].pressed&PAD_SQUARE) || world.actors[i].member<1)continue;
        for(j=0;j<9;j++)if(i!=j && world.actors[j].enabled) {
            Vec4 a=((BtlMovePose *)&BtlChar_Get(i)->pose)->pos,b=((BtlMovePose *)&BtlChar_Get(j)->pose)->pos;
            float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z,d=x*x+y*y+z*z;
            if(d<nearest){nearest=d;best=j;}
        }
        if(best>=0)TlPractice_Challenge(&world,i,best,1);
    }
}
extern int TagNet_PersistentFfa(void),TagNet_FfaProbe(void);
extern void TagNet_FfaKo(int,int,int,int,int);
extern int TagTeam_ServerTeams(void);
extern int TagNet_FfaBotPad(int);
static int fatalOwner[TN_PLAYERS];
void TagLobby_FfaDamage(s32 victim,s32 source){
    if(TagNet_PersistentFfa() && (u32)victim<(u32)TagTeam_Count() && gauge(victim)->health<=0)
        fatalOwner[victim]=source+1;
}
static void ffa_recover(int i){
    BtlMgrChr *c=BtlChar_Get(i);
    BtlMovePose *pose=(BtlMovePose *)&c->pose;
    Vec4 pos=pose->pos,rot=pose->rot;
    int n,j;
    unsigned seed=gBtlChars->frame*2654435761u+i*7919u;
    /* Vary safe landing points without advancing battle RNG. */
    for(n=0;n<24;n++){
        Vec4 p=pos;
        seed=seed*1664525u+1013904223u;p.x=(int)(seed>>23)-256;
        seed=seed*1664525u+1013904223u;p.z=(int)(seed>>23)-256;
        if(!TagPosition_SafeSpot(i,&p))continue;
        for(j=0;j<TagTeam_Count();j++)if(i!=j){
            Vec4 other=((BtlMovePose *)&BtlChar_Get(j)->pose)->pos;
            float x=p.x-other.x,z=p.z-other.z;
            if(x*x+z*z<6400)break;
        }
        if(j==TagTeam_Count()){pos=p;break;}
    }
    BtlPartner_Release(c);
    memset(&((BtlMemberChr *)c)->queue,0,sizeof(((BtlMemberChr *)c)->queue));
    gauge(i)->health=gauge(i)->healthMax;
    gauge(i)->lowHealth=gauge(i)->lowHealthIdle=0;
    BtlChar_ClearFlag(c,7);BtlChar_ClearFlag(c,0x137);BtlChar_ClearFlag(c,0x96);BtlChar_ClearFlag(c,0xE7);
    c->freeze=c->freezeNext=c->freezeDelay=0;
    BtlAct_ClearQueue(c);BtlAct_Request(c,0xB);
    BtlChar_Place(c,&pos,&rot,BtlStage_FindZoneNear(-1,&pos));
    BtlChar_PoseToObj(c,1);BtlAiMgr_ResetSide(i);
}
void TagLobby_AfterUpdate(void) {
    if(TagNet_PersistentFfa() && BtlSeq_IsFighting()){
        int v=TagTeam_ControlActor(3),k=TagTeam_ControlActor(2),a;
        if(TagTeam_ServerWinner()){
            extern void TagNet_RoundPose(int,int,int);
            int w=TagTeam_ServerWinner()-1,poses=0;
            if(ffaCelebrating && ffaCelebrating<20 && ++ffaCelebrating==20){
                for(a=0;a<TagTeam_Count();a++)if(!off_field(a) && BtlChar_Get(a)->action==2)poses|=1<<a;
                TagNet_RoundPose(w,BtlChar_Get(w)->action,poses);
            }
            return;
        }
        extern int TagNet_FfaBeamProbe(void);
        int phase=TagNet_FfaBeamProbe();
        if(phase && v>=0 && k>=0){
            extern s32 BtlAct_GetTechniqueAction(BtlMgrChr *,s32);
            if(phase==1){
                for(a=0;a<2;a++){
                    int side=a?v:k,j;
                    BtlMgrChr *c=BtlChar_Get(side);
                    Vec4 pos={0,100,a?60:-60,1},rot={0,a?3.14159265f:0,0,0};
                    BtlAct_ClearQueue(c);BtlAct_Request(c,0xB);
                    BtlChar_Place(c,&pos,&rot,BtlStage_FindZoneNear(-1,&pos));
                    for(j=0;j<TagTeam_Count() && TagTeam_Target(side)!=(a?k:v);j++)TagTeam_CycleTarget(side);
                }
                gauge(v)->health=1;gauge(k)->ki=gauge(k)->kiMax;
            }else BtlAct_Request(BtlChar_Get(k),BtlAct_GetTechniqueAction(BtlChar_Get(k),2));
        }
        if(TagNet_FfaProbe() && v>=0 && k>=0){
            extern s32 TagBalance_Damage(void *,s32,s32,s32);
            TagBalance_Damage(BtlChar_Get(v),gauge(v)->health+1000,0x1C3,k);
        }
        for(a=0;a<TagTeam_Count();a++){
            if(off_field(a))BtlObj_Get(BattleSide_GetObjId(a))->active=0;
            else if(gauge(a)->health<=0){
                unsigned bit=1u<<a;
                int slot=0,linger;
                while(slot<TagTeam_Count() && TagTeam_ControlActor(slot)!=a)slot++;
                if(slot==TagTeam_Count())slot=-1;
                linger=!(ffaVapor&bit);
                if(!(ffaFallen&bit)){
                    int killer=fatalOwner[a]-1;
                    int credit=TagTeam_ServerTeams() && (unsigned)killer<(unsigned)TagTeam_Count() &&
                        TagTeam_IsEnemy(a,killer)?TagTeam_Team(killer)+1:0;
                    TagNet_FfaKo(a,killer,slot,linger,credit);
                }
                ffaFallen|=bit;
            }
            else if(ffaBoundKey[a] && reloading!=a){
                extern void TagNet_FfaFormReport(int,int,int,int,int);
                BtlMgrChr *c=BtlChar_Get(a);
                extern int TagNet_FfaCheckForm(void);
                if(a==2 && TagNet_FfaCheckForm()){
                    extern int BtlParam_GetUnkAC(void *),BtlParam_GetSlotId(void *,int),BtlParam_GetSlotCost(void *,int),BtlParam_GetSlotA4(void *,int),BtlStage_HasMoon(void);
                    extern void TagNet_FfaFormEligibility(int,int,int,int,int,int,int);
                    int slot=BtlParam_GetUnkAC(c),k=(unsigned)slot<4?slot:0;
                    TagNet_FfaFormEligibility(slot,BtlParam_GetSlotId(c,k),BtlParam_GetSlotCost(c,k),BtlParam_GetSlotA4(c,k),BtlStage_HasMoon(),gauge(a)->ki,gauge(a)->blast);
                }
                TagNet_FfaFormReport(a,ffaBoundKey[a],BtlMember_GetActive((BtlMemberChr *)c)->chara,c->action,gauge(a)->blast);
            }
        }
        if(TagNet_FfaProbe() && v>=0 && k>=0){
            extern void TagNet_FfaProbeReport(int,int,int,int,int,int);
            Vec4 p=((BtlMovePose *)&BtlChar_Get(v)->pose)->pos;
            TagNet_FfaProbeReport(k,v,TagTeam_IsEnemy(k,v),gauge(v)->health,(int)p.x,(int)p.z);
        }
        ffaVapor=0;
        memset(fatalOwner,0,sizeof(fatalOwner));
        return;
    }
    int i;unsigned resets;
    if(!practice || !positioned || !BtlSeq_IsFighting())return;
    for(i=0;i<TL_ACTORS;i++)world.actors[i].hp=gauge(i)->health;
    resets=TlPractice_Tick(&world);
    for(i=0;i<TL_ACTORS;i++)if(resets&(1u<<i))reset_actor(i);
    if(TagNet_IsPractice())TagNet_PracticeScores((u32)&world);
}
void TagLobby_Draw(void) {
    if(practice && editor>=0 && !silentReload){Ps_PageSet();Ps_SetShift(0);TeamSel_PracticeDraw(TagNet_Role()==editor);}
}
unsigned long long TagLobby_Digest(void) {
    const unsigned char *p=(const unsigned char *)&world;unsigned i;
    unsigned long long h=14695981039346656037ull;
    if(!practice)return 0;
    for(i=0;i<sizeof(world);i++)h=(h^p[i])*1099511628211ull;
    return h;
}
void TagLobby_TestSetup(void) {
    TlRoom r;TlLoadout f={0,0,{0}};int i;
    if(!Port_TagLobbyTest())return;
    TlRoom_Init(&r,&f);for(i=1;i<10;i++)TlRoom_Join(&r,&f);
    TagLobby_EnterPractice(&r);
    Battle_GetSetup()->rule.timeLimit=0;
}
void TagLobby_TestTick(void) {
    int i;
    if(!Port_TagLobbyTest() || !positioned || !BtlSeq_IsFighting())return;
    ++testTicks;
    if(testTicks==5) {
        extern s32 Battle_GetStage(void);
        Port_TagTestCheck(TagTeam_Count()==15,2400);
        Port_TagTestCheck(TagTeam_ControlActor(0)==-1,2401);
        Port_TagTestCheck(Battle_GetStage()==(PortGame_IsBT4()?24:5) && TagStage_Scale()==2.0f,2414);
        for(i=0;i<TL_ACTORS;i++) {
            Vec4 p=((BtlMovePose *)&BtlChar_Get(i)->pose)->pos;
            int j;
            Port_TagTestCheck(gauge(i)->health==gauge(i)->healthMax && gauge(i)->health>=10000,2415);
            Port_TagTestCheck(((ObjMdlObj *)BtlObj_Get(BattleSide_GetObjId(i)))->shadow!=NULL,2416);
            Port_TagTestCheck(TagPosition_SafeSpot(i,&p),2417);
            for(j=0;j<i;j++) {
                Vec4 q=((BtlMovePose *)&BtlChar_Get(j)->pose)->pos;
                float x=p.x-q.x,z=p.z-q.z;
                Port_TagTestCheck(x*x+z*z>45*45,2418);
            }
        }
        for(i=9;i<15;i++) {
            Vec4 p={0},r={0};
            const char *labels3[]={"Training Dummy","Very Weak","Weak","Normal","Strong","Very Strong"};
            const char *labels4[]={"Training Dummy","Easy","Normal","Hard","Very Hard","Z Hard"};
            const char *name=PortGame_CharacterName(TagTeam_Side(i)->form.chara);
            Port_TagTestCheck(PortGame_IsBT4()?(name && (!strcmp(name,"Saibamen")||!strcmp(name,"Saibaman"))):TagTeam_Side(i)->form.chara==79,2402);
            Port_TagTestCheck(!TagLobby_CpuActive(i),2403);
            Port_TagTestCheck(!strcmp(TagLobby_Label(i),(PortGame_IsBT4()?labels4:labels3)[i-9]),2419);
            Port_TagTestCheck(TagPosition_FreeForAllStart(i,&p,&r),2420);
            if(i>9) {
                Vec4 first=homes[9],step=homes[10];
                float dx=step.x-first.x,dz=step.z-first.z;
                float x=homes[i].x-first.x-dx*(i-9),z=homes[i].z-first.z-dz*(i-9);
                Port_TagTestCheck(x*x+z*z<1 && __builtin_fabsf(dx*dx+dz*dz-10000)<2 &&
                    __builtin_fabsf(homes[i].y-first.y)<=8 && __builtin_fabsf(rotations[i].y-rotations[9].y)<.01f,2421);
            }
        }
        Port_TagTestCheck(!TagTeam_CanContact(0,1),2404);
        Port_TagTestCheck(TlPractice_Challenge(&world,0,1,1)==TL_OK,2405);
        Port_TagTestCheck(TlPractice_Challenge(&world,1,0,1)==TL_OK && TagTeam_CanContact(0,1),2406);
        gauge(1)->health=0;
    }
    if(testTicks==10) {
        Port_TagTestCheck(world.wins[1]==1 && world.losses[2]==1,2407);
        Port_TagTestCheck(!TagTeam_CanContact(0,1) && gauge(1)->health==0,2408);
    }
    if(testTicks==100) {
        Port_TagTestCheck(gauge(1)->health==gauge(1)->healthMax && BtlChar_Get(1)->action!=0x36,2409);
        Port_TagTestCheck(!TagTeam_CheckEnd(0),2410);
        Port_TagTestCheck(TlPractice_Contact(&world,0,14) && TagLobby_CpuActive(14),2411);
    }
    if(testTicks==110)gauge(14)->health=0;
    if(testTicks==210) {
        Vec4 p=((BtlMovePose *)&BtlChar_Get(14)->pose)->pos;
        float x=p.x-homes[14].x,z=p.z-homes[14].z;
        Port_TagTestCheck(gauge(14)->health==gauge(14)->healthMax && !TagLobby_CpuActive(14),2412);
        Port_TagTestCheck(world.wins[1]==1,2413);
        Port_TagTestCheck(x*x+z*z<1,2422);
        Port_TagTestCheck(1,99);
    }
}

/* Frame the entire row for the opt-in runtime capture. Never changes a real
   guest's follow camera or any normal match camera. */
s32 TagLobby_TestCamera(void) {
    extern f32 sqrtf(f32),atan2f(f32,f32);
    BtlCamView *v;Vec4 look,eye;float dx,dz,len,x,y,z;
    if(!Port_TagLobbyTest() || !practice || !positioned)return 0;
    look=homes[9];look.x=(look.x+homes[14].x)*.5f;look.z=(look.z+homes[14].z)*.5f;look.y-=12;
    dx=homes[14].x-homes[9].x;dz=homes[14].z-homes[9].z;len=sqrtf(dx*dx+dz*dz);
    if(len<1)return 0;
    if(look.x*dz-look.z*dx<0){dx=-dx;dz=-dz;}
    eye=look;eye.x+=dz/len*460;eye.z-=dx/len*460;eye.y-=75;
    if(Port_TagLobbyTest()==2) {
        look=homes[11];look.y-=6;
        eye=look;eye.x+=dz/len*25;eye.z-=dx/len*25;eye.y-=3;
    }
    BtlCam_SelectView(0);BtlCam_SetLayout(0,0);v=BtlCam_GetNativeView(0);
    x=look.x-eye.x;y=look.y-eye.y;z=look.z-eye.z;
    v->pos=eye;v->rot=(Vec4){-atan2f(y,sqrtf(x*x+z*z)),atan2f(x,z),0,0};
    BtlCam_BuildView(v,1);return 1;
}
