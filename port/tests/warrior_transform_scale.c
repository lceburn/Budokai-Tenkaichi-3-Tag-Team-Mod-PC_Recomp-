#include "plat_game.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
const char *Port_FileRoot(void){return ".";}
void *Port_LowAlloc(size_t n){return malloc(n);}
int PortWarriors_SessionActive(void){return 0;}
static void put(unsigned char *p,unsigned v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;}
static void scalar(unsigned char *p,float v){memcpy(p,&v,4);}
static float get(unsigned char *p){float v;memcpy(&v,p,4);return v;}
int main(void) {
    unsigned char model[2048]={0},animation[176]={0},original[176];
    setenv("BT3_WARRIOR_MODELS","1",1);put(model,253);
    for(unsigned i=1;i<=254;i++)put(model+i*4,i==1?1024:i==253?1536:i==254?1792:1280);
    unsigned char *table=model+1536;memcpy(table,"BT4WARRI",8);scalar(table+8,1.5f);
    put(table+12,1);put(table+16,420|(1u<<16));scalar(table+20,2.f);
    animation[6]=37;animation[150]=1;scalar(animation+152,1.f);scalar(animation+156,-5.f);scalar(animation+160,3.f);
    memcpy(original,animation,sizeof(animation));
    assert(PortGame_AdjustWarriorAnimation(model,sizeof(model),420,animation,sizeof(animation))==1);
    assert(get(animation+156)==-10.f);
    memcpy(animation,original,sizeof(animation));
    assert(PortGame_AdjustWarriorAnimation(model,sizeof(model),0,animation,sizeof(animation))==1 && get(animation+156)==-7.5f);
    memcpy(animation,original,sizeof(animation));
    assert(PortGame_AdjustWarriorAnimation(model,sizeof(model),440,animation,sizeof(animation))==0 && !memcmp(animation,original,sizeof(animation)));
    put(table+16,439|(2u<<16));
    assert(PortGame_AdjustWarriorAnimation(model,sizeof(model),420,animation,sizeof(animation))==-1 && !memcmp(animation,original,sizeof(animation)));
    memcpy(table,"BT3WARRI",8);put(table+16,420|(1u<<16));
    assert(PortGame_AdjustWarriorAnimation(model,sizeof(model),0,animation,sizeof(animation))==-1);
    puts("PASS BT4 transformation motion 420 scales independently, default motions retain their ratio, out-of-range rows reject atomically and BT3 bounds remain intact");
}
