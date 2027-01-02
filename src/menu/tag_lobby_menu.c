/* Native-font practice overlay. Input/cursor state lives outside rollback;
   drawing it does not stop the simulation or allocate battle resources. */
#include "common.h"
#include "menu/port_screen.h"
#include "sys/pad.h"
#include "battle/tag_options.h"
#include "../../port/src/gs/tag_net.h"

static int selectedGuest=-1;
int TagLobbyRoster_Input(void) {
    TagLobbyRoster r;int i,row=-1;
    TagNet_Roster((u32)&r);
    for(i=1;i<r.count;i++)if(r.member[i]==selectedGuest)row=i;
    if(gPad[0].gamePressed&PADG_R3){selectedGuest=row>=0?-1:r.count>1?r.member[1]:-1;return 1;}
    if(row<0){selectedGuest=-1;return 0;}
    if(gPad[0].gamePressed&PADG_TRIANGLE){selectedGuest=-1;return 1;}
    if(gPad[0].gameRepeat&PADG_UP)row=row<=1?r.count-1:row-1;
    if(gPad[0].gameRepeat&PADG_DOWN)row=row+1>=r.count?1:row+1;
    selectedGuest=r.member[row];
    if(gPad[0].gamePressed&PADG_SQUARE){TagNet_Kick(selectedGuest);selectedGuest=-1;}
    return 1;
}
void TagLobbyRoster_Draw(int hostMenu) {
    TagLobbyRoster r;int i;char line[64];float y=hostMenu?48:142;
    if(!hostMenu && (Port_TagOption(TAG_OPT_HIDE_ALL_HUD) || !Port_TagOption(TAG_OPT_PRACTICE_ROSTER)))return;
    TagNet_Roster((u32)&r);
    Ps_PageSet();Ps_SetShift(0);Ps_Align(1);
    Ps_Text(422,y,hostMenu?"CONNECTED":"PLAYERS / PING TO HOST",hostMenu?.60f:.49f,156,1);
    for(i=0;i<r.count;i++) {
        if(!r.member[i])sprintf(line,Port_TagText("P1  -  Host"));
        else if(r.ping[i]<0)sprintf(line,"P%d  -  ...",r.member[i]+1);
        else sprintf(line,"P%d  -  %d ms",r.member[i]+1,r.ping[i]);
        Ps_Text(422,y+16+i*14,line,.59f,156,r.member[i]==r.role || (hostMenu && r.member[i]==selectedGuest)?1:3);
    }
    if(hostMenu)Ps_Text(422,y+20+r.count*14,selectedGuest>=0?"SQUARE - REMOVE / TRIANGLE - BACK":"R3 - MANAGE PLAYERS",.45f,156,3);
}

void TagLobbyMenu_Draw(void) {
    TagPracticeUi ui;int i,row=0;char label[128];
    static char guest[][24]={"Return to Practice","Change Fighter","Leave Lobby"};
    extern int TagNet_PersistentFfa(void);
    extern int TagNet_RoundMenu(int);
    int dedicated=TagNet_PersistentFfa();
    int teams=dedicated?TagNet_RoundMenu(0):0;
    if(!dedicated && !TagNet_IsPractice())return;
    TagNet_PracticeUi((u32)&ui);
    if(dedicated && !ui.visible)return;
    if(!ui.visible) {
        if(Port_TagOption(TAG_OPT_HIDE_ALL_HUD))return;
        TagLobbyRoster_Draw(0);
        extern const char *TagLobby_Prompt(void);const char *s=TagLobby_Prompt();
        if(s && *s){Ps_PageSet();Ps_SetShift(0);Ps_Align(1);Ps_Text(256,396,(char *)s,.65f,470,3);}
        return;
    }
    Ps_PageSet();Ps_SetShift(0);Ps_Align(1);
    Ps_Rect(0,0,512,448,Ps_Rgba(26,13,44,128),Ps_Rgba(69,35,82,128));
    Ps_Heading(256,18,dedicated?"DEDICATED SERVER":"PRACTICE LOBBY",1.45f,478,128);
    Ps_Text(256,58,dedicated?"The battle continues while this menu is open.":"The practice map keeps running while this menu is open.",.64f,478,3);
    static char serverItems[][24]={"Resume","Leave Server","Add bot","Remove bot","All bots idle","All bots normal","Change map","Bot difficulty","Restart map","Frag limit","Bot team","Change team"};
    for(i=0;i<(dedicated?(ui.host?(teams?12:10):(teams && !TagNet_RoundMenu(2)?3:2)):3);i++) {
        float y=90+i*(dedicated&&ui.host?25:42);u32 a=ui.choice==i?Ps_Rgba(255,235,158,128):Ps_Rgba(181,211,233,120);
        u32 b=ui.choice==i?Ps_Rgba(237,161,43,128):Ps_Rgba(103,120,169,120);
        float h=dedicated&&ui.host?23:34;
        Ps_Quad(28,y,278,y,22,y+h,272,y+h,a,a,b,b);
        Ps_Text(150,y+3,dedicated?serverItems[!ui.host && i==2?11:i]:guest[i],dedicated&&ui.host?.61f:.77f,231,ui.choice==i?1:0);
    }
    if(dedicated){
        extern int TagNet_AdminPick(int);
        if(teams && ui.choice==(ui.host?11:2)){
            sprintf(label,"Team %d of %d",TagNet_AdminPick(11),teams);
            Ps_Text(392,174,label,.78f,205,1);
            Ps_Text(392,215,"Left / Right to choose",.58f,207,3);
            Ps_Text(392,244,"Confirm to request",.58f,207,3);
            return;
        }
        if(ui.host){
            if(ui.choice==8){
                Ps_Text(392,175,"Reset scores and restart",.55f,208,1);
                Ps_Text(392,212,"Players reconnect",.59f,207,3);
                return;
            }
            if(ui.choice==9){
                int limit=TagNet_RoundMenu(1);
                if(limit)sprintf(label,"%d kills",limit);else sprintf(label,"Unlimited");
                Ps_Text(392,174,label,.78f,205,1);
                Ps_Text(392,215,"Left / Right: 1",.57f,207,3);
                Ps_Text(392,246,"L1 / R1: 5",.57f,207,3);
                return;
            }
            if(ui.choice==10){
                int slot=TagNet_AdminPick(10);
                if(slot>=0)sprintf(label,"Bot %d   /   Team %d",slot+1,TagNet_AdminPick(12));
                else sprintf(label,"No bots");
                Ps_Text(392,174,label,.68f,205,1);
                Ps_Text(392,215,"Left / Right: bot",.57f,207,3);
                Ps_Text(392,246,"L1 / R1: team",.57f,207,3);
                return;
            }
            extern int TagNet_AdminPick(int);
            extern void TagNet_MenuName(s32,s32,u32,s32);
            int id=TagNet_AdminPick(ui.choice);
            if((ui.choice==3 || ui.choice==7) && id>=0){
                int fighter=TagNet_AdminPick(8);
                sprintf(label,"Slot %d",id+1);
                Ps_Text(392,135,label,.7f,205,1);
                id=fighter==255?(id%2?31:3):fighter;
            }
            if(ui.choice==2 || ui.choice==3 || ui.choice==6 || ui.choice==7){
                if(id>=0)TagNet_MenuName(ui.choice==6,id,(u32)label,sizeof(label));
                else sprintf(label,"%s",(ui.choice==3 || ui.choice==7)?"No bots":"Default");
                Ps_Text(392,174,label,.68f,205,1);
                if(ui.choice==7 && id>=0){
                    static char levels[][16]={"Easy","Normal","Hard","Very Hard","Z Hard","Idle"};
                    int level=TagNet_AdminPick(9);
                    if((unsigned)level<6)Ps_Text(392,218,levels[level],.82f,205,1);
                    Ps_Text(392,263,"Left / Right: bot",.56f,199,3);
                    Ps_Text(392,288,"L1 / R1: difficulty",.56f,199,3);
                    Ps_Text(392,313,"Confirm to apply",.56f,199,3);
                }else if(ui.choice!=7)Ps_Text(392,215,"Left / Right to choose",.58f,207,3);
                if(ui.choice==6)
                    Ps_Text(256,400,"Confirm restarts the match and resets scores. Players reconnect.",.59f,476,3);
            }
        }
        return;
    }
    Ps_Text(395,94,"PVP LEADERBOARD",.72f,202,1);
    Ps_Text(395,117,"Player          W / L / D",.58f,202,3);
    for(i=1;i<TL_MEMBERS;i++)if(ui.lobby.members[i].present) {
        TlMember *m=&ui.lobby.members[i];sprintf(label,"P%d           %d / %d / %d",i+1,m->wins,m->losses,m->draws);
        Ps_Text(395,142+row++*24,label,.65f,202,ui.choice==100+i?1:3);
    }
    Ps_Text(256,414,"Cross - Select     Triangle / Start - Resume",.65f,478,3);
}
