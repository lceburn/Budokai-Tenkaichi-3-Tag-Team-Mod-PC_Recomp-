#include "plat_game.h"
#include "plat_warriors.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
const char *Port_FileRoot(void){return getenv("BT3_DATA");}
void *Port_LowAlloc(size_t n){return malloc(n);}
int MenuLabels_MusicIds(const char *r,int *ids,int n){(void)r;(void)ids;(void)n;return 0;}
int main(int argc,char **argv){
    int i;assert(argc==2 && PortGame_IsBT4() && PortWarriors_Count()==3);
    for(i=0;i<3;i++){
        int c=PortGame_WarriorCharacter(i),expected=i==1?80:0;
        assert(PortGame_TableCharacter(c)==52); // Stats never follows artwork.
        assert(PortGame_ArtCharacter(c)==expected);
        assert(PortGame_MenuPortrait(c)==0x71c+expected); // Missing picture fallback.
        assert(PortGame_WarriorChip(c)==-1); // Selector uses visual donor fallback.
    }
    assert(PortGame_ArtCharacter(80)==80);
    assert(PortGame_WarriorFormTarget(PortGame_WarriorCharacter(0),0)==PortGame_WarriorCharacter(1));
    assert(PortGame_WarriorFormTarget(PortGame_WarriorCharacter(1),0)==PortGame_WarriorCharacter(0));
    assert(PortGame_WarriorFormField(PortGame_WarriorCharacter(1),0,0)==0);
    assert(PortGame_WarriorFormField(PortGame_WarriorCharacter(1),0,1)==1);
    assert(PortGame_WarriorFormField(PortGame_WarriorCharacter(1),0,2)==1);
    assert(!strcmp(PortWarriors_PortraitName(0),"Goku (End)"));
    assert(!strcmp(PortWarriors_PortraitName(1),"Vegeta (Scouter)"));
    assert(PortWarriors_PortraitName(-1)==NULL);
    puts("PASS: Body/default and explicit Portrait selection independent of Stats");return 0;
}
